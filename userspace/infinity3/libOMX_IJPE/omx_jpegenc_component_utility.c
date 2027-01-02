#include <dlfcn.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <unistd.h>
#include "omx_base_component.h"
#include "omx_jpegenc_component.h"
#include "omx_jpegenc_component_utility.h"
#include "mdrv_msys_io_st.h"
#include "mdrv_msys_io.h"

#define MSYS_VERSION 0x4D530100
#define CHIP_ID_OFFSET 0x3C00
#define CHIP_ID_I1 0x50
#define CHIP_ID_I3 0xAE
#define CHIP_ID_I5 0xC2

static struct
{
    void *pHandle;
    int nRefCount;
    OMX_JPEGENCODERTYPE *(*pfLoad)();
    void (*pfRelease)(OMX_JPEGENCODERTYPE *);
} g_SoHandle;

static unsigned int omx_jpegenc_component_utility_GetChipID(void)
{
    unsigned char *map_addr;
    int mem_fd, msys_fd;
    unsigned short id = 0;
    MSYS_MMIO_INFO minfo;

    mem_fd = open("/dev/mem", O_RDWR | O_SYNC);
    if (mem_fd < 0)
    {
        DEBUG(IJPE_MESSAGES | DEB_LEV_ERR, "%s: could not open: %s\n", __func__, "/dev/mem");
        return 0;
    }
    msys_fd = open("/dev/msys", O_RDWR | O_SYNC);
    if (msys_fd < 0)
    {
        DEBUG(IJPE_MESSAGES | DEB_LEV_ERR, "%s: could not open: %s\n", __func__, "/dev/msys");
        close(mem_fd);
        return 0;
    }
    minfo.VerChk_Version = MSYS_VERSION;
    minfo.VerChk_Size = sizeof(MSYS_MMIO_INFO);
    if (ioctl(msys_fd, IOCTL_MSYS_GET_RIU_MAP, &minfo))
    {
        DEBUG(IJPE_MESSAGES | DEB_LEV_ERR, "%s: MIOMAP_IOC_GET_RIU_MAP failed!!\n", __func__);
        close(msys_fd);
        close(mem_fd);
        return 0;
    }
    DEBUG(IJPE_MESSAGES | DEB_LEV_SIMPLE_SEQ, "%s: MIOMAP_IOC_SET_MAP success!! START=0x%08X, LENGTH=0x%08X\n", __func__, (unsigned int)minfo.addr, minfo.size);
    map_addr = mmap(0, minfo.size, PROT_READ | PROT_WRITE, MAP_SHARED, mem_fd, minfo.addr);
    if (map_addr == MAP_FAILED)
    {
        DEBUG(IJPE_MESSAGES | DEB_LEV_ERR, "In %s mmap failed!!\n", __func__);
        close(mem_fd);
        close(msys_fd);
        return 0;
    }
    id = *(volatile unsigned short *)(map_addr + CHIP_ID_OFFSET);
    DEBUG(IJPE_MESSAGES | DEB_LEV_SIMPLE_SEQ, "%s: chip ID=0x%X\n", __func__, id);
    if (munmap(map_addr, minfo.size))
    {
        DEBUG(IJPE_MESSAGES | DEB_LEV_ERR, "%s: mumap %p is error(%s)\n", __func__, map_addr, strerror(errno));
    }
    close(msys_fd);
    close(mem_fd);
    return id;
}

static const char *omx_jpegenc_component_utility_GetEncoderPath(void)
{
    unsigned int id = omx_jpegenc_component_utility_GetChipID();

    switch (id)
    {
    case CHIP_ID_I3:
    case CHIP_ID_I5:
        return "libOMX_IJPE_ENC_HW.so";
    case CHIP_ID_I1:
        return "libOMX_IJPE_ENC_SW.so";
    default:
        DEBUG(IJPE_MESSAGES | DEB_LEV_ERR, "%s, Unexpected ID of chip (0x%X) is detected!!\n", __func__, id);
        return NULL;
    }
}

OMX_BOOL omx_jpegenc_component_utility_EncoderLoad(OMX_COMPONENTTYPE *pOmxStandComp)
{
    char pOMXLibPath[128];
    char *pOMXLibFolder;
    const char *pOMXLibName = omx_jpegenc_component_utility_GetEncoderPath();
    omx_jpegenc_component_PrivateType *pPrivateComp;

    if (pOMXLibName == NULL)
    {
        DEBUG(IJPE_MESSAGES | DEB_LEV_ERR, "In %s, could not get correct so path\n", __func__);
        return OMX_FALSE;
    }
    pPrivateComp = pOmxStandComp->pComponentPrivate;
    memset(pOMXLibPath, 0, sizeof(pOMXLibPath));
    pOMXLibFolder = getenv("OMX_LIB_PATH");
    if (pOMXLibFolder)
    {
        sprintf(pOMXLibPath, "%s/%s", pOMXLibFolder, pOMXLibName);
    }
    else
    {
        sprintf(pOMXLibPath, "/lib/%s", pOMXLibName);
    }

    if (g_SoHandle.pHandle == NULL)
    {
        g_SoHandle.pHandle = dlopen(pOMXLibPath, RTLD_NOW);
        if (g_SoHandle.pHandle == NULL)
        {
            DEBUG(IJPE_MESSAGES | DEB_LEV_ERR, "OMXLibPath=%s Open Fail \n", pOMXLibPath);
            sprintf(pOMXLibPath, "/lib/%s", pOMXLibName);
            g_SoHandle.pHandle = dlopen(pOMXLibPath, RTLD_NOW);
            if (g_SoHandle.pHandle == NULL)
            {
                DEBUG(IJPE_MESSAGES | DEB_LEV_ERR, "In %s could not open: %s\n", __func__, dlerror());
                return OMX_FALSE;
            }
        }
        g_SoHandle.pfLoad = dlsym(g_SoHandle.pHandle, "omx_jpeg_encoder_Load");
        if (g_SoHandle.pfLoad == NULL)
        {
            dlclose(g_SoHandle.pHandle);
            memset(&g_SoHandle, 0, sizeof(g_SoHandle));
            DEBUG(IJPE_MESSAGES | DEB_LEV_ERR, "In %s can't get setup function pointer: %s\n", __func__, dlerror());
            return OMX_FALSE;
        }
        g_SoHandle.pfRelease = dlsym(g_SoHandle.pHandle, "omx_jpeg_encoder_Release");
        if (g_SoHandle.pfRelease == NULL)
        {
            dlclose(g_SoHandle.pHandle);
            memset(&g_SoHandle, 0, sizeof(g_SoHandle));
            DEBUG(IJPE_MESSAGES | DEB_LEV_ERR, "Out %s can't get release function pointer: %s\n", __func__, dlerror());
            return OMX_FALSE;
        }
    }
    g_SoHandle.nRefCount++;

    pPrivateComp->pEncoder = g_SoHandle.pfLoad();
    if (pPrivateComp->pEncoder == NULL)
    {
        DEBUG(IJPE_MESSAGES | DEB_LEV_ERR, "Out %s can't establish encoder class\n", __func__);
        goto RELEASE;
    }
    if (pPrivateComp->pEncoder->pfInit(pOmxStandComp) != OMX_ErrorNone)
    {
        DEBUG(IJPE_MESSAGES | DEB_LEV_ERR, "Out %s: encoder init return error\n", __func__);
        goto RELEASE;
    }
    return OMX_TRUE;

RELEASE:
    omx_jpegenc_component_utility_EncoderRelease(pOmxStandComp);
    return OMX_FALSE;
}

void omx_jpegenc_component_utility_EncoderRelease(OMX_COMPONENTTYPE *pOmxStandComp)
{
    omx_jpegenc_component_PrivateType *pPrivateComp = pOmxStandComp->pComponentPrivate;

    if (pPrivateComp->pEncoder)
    {
        if (pPrivateComp->pEncoder->pfDeinit(pOmxStandComp) != OMX_ErrorNone)
        {
            DEBUG(IJPE_MESSAGES | DEB_LEV_ERR, "Out %s: encoder deinit return error\n", __func__);
        }
        g_SoHandle.pfRelease(pPrivateComp->pEncoder);
    }

    g_SoHandle.nRefCount--;
    if (g_SoHandle.nRefCount <= 0)
    {
        dlclose(g_SoHandle.pHandle);
        memset(&g_SoHandle, 0, sizeof(g_SoHandle));
    }
}

int omx_jpegenc_component_utility_Quality2Scaling(int quality)
{
    int scaling;

    if (quality < 50)
    {
        scaling = 5000 / quality;
    }
    else
    {
        scaling = 200 - quality * 2;
    }
    return scaling;
}

int omx_jpegenc_component_utility_Scaling2Quality(int scaling)
{
    int quality;

    if (scaling > 100)
    {
        quality = 5000 / scaling;
    }
    else
    {
        quality = (200 - scaling) / 2;
    }
    return quality;
}
