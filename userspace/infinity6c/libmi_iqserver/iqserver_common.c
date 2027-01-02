#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/types.h>

#include "iqserver_type.h"
#include "iqserver_common.h"
#include "iqserver_mi_api.h"

#define ISP_UART_CFG_FILE "/tmp/isp_uart"
#ifdef CHIP_IFORD
#define VIF_DEV_MAX_NUM 8
#else
#define VIF_DEV_MAX_NUM 9
#endif

#ifdef CHIP_IFORD
#define IQSERVER_ERR_NULL_PATH MI_ERR_IQSERVER_NULL_PTR
#define IQSERVER_ERR_NO_PATH MI_ERR_IQSERVER_INVALID_IQPATH
#else
#define IQSERVER_ERR_NULL_PATH -1
#define IQSERVER_ERR_NO_PATH -1
#endif

IQSERVER_LOCAL_BEGIN

MI_S32 g_ispDev = 0;
MI_S32 g_ispChn = 0;
MI_S32 g_vencChn = 0;
MI_U32 g_sensorPad = 0;
MI_U32 g_expMode = 0;
MI_U32 g_rawCount = 0;
MI_U32 g_rawCompress = 0;
MI_U32 g_protocolType = E_MI_IQSERVER_PROTOCOL_NETWORK;
MI_U8 gUartIQDebug = 0;
MI_U8 g_rawPutExit = 0;
MI_IQSERVER_ModInfo_t g_SclInfo;
MI_IQSERVER_RawDataInfo_t g_rawInfo;
MI_IQSERVER_ImageInfo_t g_CapturePictureInfo;
#ifdef CHIP_IFORD
MI_U32 g_UsbBufSize = 150 * 1024;
#endif
char iqserver_data_path[32] = "/config/iqfile/";

IQSERVER_LOCAL_END

MI_U8 MI_IQSERVER_GetUartDebugEnable(void)
{
    MI_U8 ret = 0;
    FILE *fd = NULL;
    char buf[256] = {0};
    char section[128] = {0};
    char value[64] = {0};

    fd = fopen(ISP_UART_CFG_FILE, "r");
    if (fd == NULL)
        return 0;

    if (fgets(buf, sizeof(buf), fd))
    {
        ret = sscanf(buf, "%[^=]=%s\n", section, value);
        if (ret == 2)
        {
            if (!strcmp(section, "nIspUartEnable") && !strcmp(value, "1"))
                ret = 1;
        }
        else
        {
            ret = 0;
        }
    }
    fclose(fd);

    return ret;
}

MI_S32 MI_IQSERVER_GetFileSize(char *filename)
{
    struct stat statbuf;
    MI_S32 size = 0;

    if (filename == NULL)
        return -1;

    if (stat(filename, &statbuf) != 0)
        return -1;

    size = statbuf.st_size;

    return size;
}

MI_S32 MI_IQSERVER_GetOneFrame(MI_S32 fd, char *pData, MI_U32 u32Size)
{
    off_t current = lseek(fd, 0, SEEK_CUR);
    off_t end = lseek(fd, 0, SEEK_END);

#ifdef CHIP_IFORD
    if (current == -1 || end == -1)
        return 0;

#endif
    if (current == end || end - current < u32Size)
    {
        lseek(fd, 0, SEEK_SET);
        current = lseek(fd, 0, SEEK_CUR);
    }
#ifdef CHIP_IFORD
    if (current == -1 || lseek(fd, current, SEEK_SET) == -1)
        return 0;
#else
    lseek(fd, current, SEEK_SET);
#endif

    if (read(fd, pData, u32Size) == u32Size)
        return 1;

    return 0;
}

void MI_IQSERVER_SetUartDebugEnable(MI_U8 u8Enable)
{
    gUartIQDebug = u8Enable;
}

char *MI_IQSERVER_GetIQDataPath(void)
{
    return iqserver_data_path;
}

MI_S32 MI_IQSERVER_SetIQDataPath(char *path)
{
    if (path == NULL)
        return IQSERVER_ERR_NULL_PATH;

    if (strlen(path) + 2 > sizeof(iqserver_data_path))
    {
        IQSERVER_ERR("setDataPath failed, path:%s\n", path);
        return -1;
    }

    sprintf(iqserver_data_path, "%s/", path);
    if (access(iqserver_data_path, R_OK) != 0)
    {
        IQSERVER_ERR("setDataPath failed, path:%s\n", iqserver_data_path);
        return IQSERVER_ERR_NO_PATH;
    }

    return 0;
}

MI_U32 MI_IQSERVER_GetIspDevice(void)
{
    return g_ispDev;
}

MI_U32 MI_IQSERVER_GetIspChannel(void)
{
    return g_ispChn;
}

void MI_IQSERVER_SetIspDevice(MI_U32 u32Dev)
{
    g_ispDev = u32Dev;
}

void MI_IQSERVER_SetIspChannel(MI_U32 u32Chn)
{
    g_ispChn = u32Chn;
}

MI_U32 MI_IQSERVER_GetSensorPad(void)
{
    return g_sensorPad;
}

void MI_IQSERVER_SetSensorPad(MI_U32 u32SensorPad)
{
    g_sensorPad = u32SensorPad;
}

MI_U32 MI_IQSERVER_GetVencChannel(void)
{
    return g_vencChn;
}

void MI_IQSERVER_SetVencChannel(MI_U32 u32VencChn)
{
    g_vencChn = u32VencChn;
}

MI_U32 MI_IQSERVER_GetExposureMode(void)
{
    return g_expMode;
}

void MI_IQSERVER_SetExposureMode(MI_U32 u32Mode)
{
    g_expMode = u32Mode;
}

MI_U32 MI_IQSERVER_GetProtocolType(void)
{
    return g_protocolType;
}

void MI_IQSERVER_SetProtocolType(MI_U32 u32Type)
{
    g_protocolType = u32Type;
}

MI_U32 MI_IQSERVER_GetRawCount(void)
{
    return g_rawCount;
}

void MI_IQSERVER_SetRawCount(MI_U32 u32Count)
{
    g_rawCount = u32Count;
}

MI_U32 MI_IQSERVER_GetRawComprocess(void)
{
    return g_rawCompress;
}

void MI_IQSERVER_SetRawComprocess(MI_U32 u32Compress)
{
    g_rawCompress = u32Compress;
}

MI_U8 MI_IQSERVER_GetRawInputExitFlag(void)
{
    return g_rawPutExit;
}

void MI_IQSERVER_SetRawInputExitFlag(MI_U8 u8ExitFlag)
{
    g_rawPutExit = u8ExitFlag;
}

void MI_IQSERVER_GetRawInfo(MI_IQSERVER_RawDataInfo_t *pRawInfo)
{
    if (pRawInfo)
    {
        pRawInfo->u32PicWidth = g_rawInfo.u32PicWidth;
        pRawInfo->u32PicHeight = g_rawInfo.u32PicHeight;
        pRawInfo->u32PixelFormat = g_rawInfo.u32PixelFormat;
    }
}

void MI_IQSERVER_GetSclModInfo(MI_IQSERVER_ModInfo_t *pModInfo)
{
    if (pModInfo)
    {
        pModInfo->u32Dev = g_SclInfo.u32Dev;
        pModInfo->u32Chn = g_SclInfo.u32Chn;
        pModInfo->u32Port = g_SclInfo.u32Port;
    }
}

void MI_IQSERVER_GetCapturePictureInfo(MI_IQSERVER_ImageInfo_t *pImageInfo)
{
    if (pImageInfo)
    {
        pImageInfo->u32Width = g_CapturePictureInfo.u32Width;
        pImageInfo->u32Height = g_CapturePictureInfo.u32Height;
        pImageInfo->u32Count = g_CapturePictureInfo.u32Count;
        pImageInfo->u32HdrMode = g_CapturePictureInfo.u32HdrMode;
        pImageInfo->u32CompressType = g_CapturePictureInfo.u32CompressType;
        pImageInfo->u32ImageType = g_CapturePictureInfo.u32ImageType;
        pImageInfo->u32BindType = g_CapturePictureInfo.u32BindType;
        pImageInfo->u32PixelPrecision = g_CapturePictureInfo.u32PixelPrecision;
#ifdef CHIP_IFORD
        pImageInfo->u32HDRExposureMask = g_CapturePictureInfo.u32HDRExposureMask;
#endif
    }
}

void MI_IQSERVER_SetRawInfo(MI_U32 u32Width, MI_U32 u32Height, MI_U32 u32PixelFormat)
{
    g_rawInfo.u32PicWidth = u32Width;
    g_rawInfo.u32PicHeight = u32Height;
    g_rawInfo.u32PixelFormat = u32PixelFormat;
}

void MI_IQSERVER_SetSclModInfo(MI_U32 u32Dev, MI_U32 u32Chn, MI_U32 u32Port)
{
    g_SclInfo.u32Dev = u32Dev;
    g_SclInfo.u32Chn = u32Chn;
    g_SclInfo.u32Port = u32Port;
}

void MI_IQSERVER_SetCapturePictureInfo(MI_IQSERVER_ImageInfo_t *pImageInfo)
{
    if (pImageInfo)
    {
        g_CapturePictureInfo.u32Width = pImageInfo->u32Width;
        g_CapturePictureInfo.u32Height = pImageInfo->u32Height;
        g_CapturePictureInfo.u32Count = pImageInfo->u32Count;
        g_CapturePictureInfo.u32HdrMode = pImageInfo->u32HdrMode;
        g_CapturePictureInfo.u32CompressType = pImageInfo->u32CompressType;
        g_CapturePictureInfo.u32ImageType = pImageInfo->u32ImageType;
        g_CapturePictureInfo.u32BindType = pImageInfo->u32BindType;
        g_CapturePictureInfo.u32PixelPrecision = pImageInfo->u32PixelPrecision;
#ifdef CHIP_IFORD
        g_CapturePictureInfo.u32HDRExposureMask = pImageInfo->u32HDRExposureMask;
#endif
    }
}

void MI_IQSERVER_GetDepth(MI_BOOL hdrMode, MI_U32 *pUserDepth, MI_U32 *pSysDepth)
{
    MI_U32 nUserDepth = 10;
    MI_U32 nSysDepth = 10;

    if (g_rawCount)
    {
        if (hdrMode)
        {
            nUserDepth = g_rawCount / 2;
            if (g_rawCount % 2)
                nUserDepth++;
            nSysDepth = nUserDepth + 3;
        }
        else
        {
            nUserDepth = g_rawCount;
            nSysDepth = nUserDepth + 3;
        }
    }

    *pUserDepth = nUserDepth;
    *pSysDepth = nSysDepth;
}

MI_S32 MI_IQSERVER_GetVifBySensorPadID(MI_U32 nSensorPad, MI_U32 *vifDevId, MI_U32 *vifGroupId)
{
    MI_U8 i = 0;
    MI_S32 ret = -1;
    MI_VIF_DevStatus_t stVifDev[VIF_DEV_MAX_NUM];

    memset(stVifDev, 0, sizeof(stVifDev));

    for (i = 0; i < VIF_DEV_MAX_NUM; i++)
        MI_VIF_GetDevStatus(i, &stVifDev[i]);

    for (i = 0; i < VIF_DEV_MAX_NUM; i++)
    {
        if (stVifDev[i].bDevEn == TRUE && stVifDev[i].eSensorPadID == nSensorPad)
        {
            if (vifDevId)
                *vifDevId = i;
            if (vifGroupId)
                *vifGroupId = stVifDev[i].GroupId;
            IQSERVER_INFO("vif dev is %d, enable is %d, sensorpad is %d, groupid is %d\n", i, stVifDev[i].bDevEn,
                          stVifDev[i].eSensorPadID, stVifDev[i].GroupId);
            ret = 0;
            break;
        }
    }

    return ret;
}

#ifdef CHIP_IFORD
MI_U32 MI_IQSERVER_GetHdrMode(MI_U8 *pu8ExposureMask)
#else
MI_U32 MI_IQSERVER_GetHdrMode(void)
#endif
{
    MI_U32 u32VifGroupId = 0;
    MI_U32 hdrType = 0;
    MI_VIF_GroupAttr_t stGroupAttr;

    memset(&stGroupAttr, 0, sizeof(stGroupAttr));

    if (MI_IQSERVER_GetVifBySensorPadID(g_sensorPad, NULL, &u32VifGroupId) != 0)
    {
        IQSERVER_ERR("vif device not enable \n");
        return 0;
    }

    if (MI_VIF_GetDevGroupAttr(u32VifGroupId, &stGroupAttr) != 0)
    {
        IQSERVER_ERR("vif group attr fail.\n");
        return 0;
    }

    hdrType = stGroupAttr.eHDRType;
#ifdef CHIP_IFORD
    *pu8ExposureMask = stGroupAttr.u8HDRExposureMask;
#endif

    return hdrType;
}

MI_S32 MI_IQSERVER_GetBayerIdAndPixPrecision(MI_U32 pixel_format, MI_U32 *pBayerid, MI_U32 *pDataPrecision)
{
    MI_U32 i = 0;
    MI_U32 j = 0;
    MI_S32 ret = -1;
    MI_U32 value = 0;

    if (pBayerid == NULL || pDataPrecision == NULL)
        return -1;

    if (pixel_format < E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE || pixel_format > E_MI_SYS_PIXEL_FRAME_RGB_BAYER_NUM)
    {
        *pDataPrecision = E_MI_SYS_DATA_PRECISION_16BPP;
        return 0;
    }

    for (i = 0; i < E_MI_SYS_DATA_PRECISION_MAX; i++)
    {
        for (j = 0; j < E_MI_SYS_PIXEL_BAYERID_MAX; j++)
        {
            value = RGB_BAYER_PIXEL(i, j);
            if (value == pixel_format)
            {
                *pBayerid = j;
                *pDataPrecision = i;
                ret = 0;
                break;
            }
        }
    }

    return ret;
}

MI_S32 MI_IQSERVER_GetPictureMemType(MI_U32 size)
{
    FILE *fd = NULL;
    char buf[256] = {0};
    MI_U64 nMemFree = 0;
    MI_U32 mem_type = E_MI_IQSERVER_MEM_SYS;
    const char pMemFreeItem[] = "MemFree:";

    fd = fopen("/proc/meminfo", "r");
    if (fd == NULL)
        return -1;

    while (fscanf(fd, "%s", buf) != EOF)
    {
        if (!strncmp(buf, pMemFreeItem, sizeof(pMemFreeItem)))
        {
            if (fscanf(fd, "%s", buf) != EOF)
            {
                nMemFree = atoi(buf);
                nMemFree = nMemFree * 1024;
                IQSERVER_INFO("free memory[%llu]\n", nMemFree);
                break;
            }
        }
    }
    fclose(fd);

    if (nMemFree < size)
        mem_type = E_MI_IQSERVER_MEM_MMA;

    IQSERVER_INFO("get picture use memory type is %d\n", mem_type);

    return mem_type;
}

MI_S32 MI_IQSERVER_CheckBuffSize(MI_IQSERVER_BuffArray_t *pbuff, MI_U32 data_size)
{
    if (pbuff == NULL)
        return -1;

    if ((pbuff->u32BuffSize != 0 || pbuff->u32ContentSize != 0) && pbuff->pBufAddr == NULL)
    {
        IQSERVER_ERR("buff addr is null, reset size:(%d,%d) to 0\n", pbuff->u32ContentSize, pbuff->u32BuffSize);
        memset(pbuff, 0, sizeof(MI_IQSERVER_BuffArray_t));
    }

    if (pbuff->u32BuffSize < data_size)
    {
        if (pbuff->pBufAddr)
        {
            free(pbuff->pBufAddr);
            pbuff->pBufAddr = NULL;
        }

        pbuff->pBufAddr = malloc(data_size);
        if (pbuff->pBufAddr == NULL)
        {
            IQSERVER_ERR("malloc buff failed, size:%d\n", data_size);
            return -1;
        }
        pbuff->u32BuffSize = data_size;
#ifdef CHIP_IFORD
        g_UsbBufSize = data_size;
#endif
    }

    return 0;
}

MI_S32 MI_IQSERVER_FreeDmaBuffer(MI_PHY u64MiuAddr, void *pVirtAddr, MI_U32 u32FreeSize)
{
    MI_SYS_Munmap(pVirtAddr, u32FreeSize);
    MI_SYS_MMA_Free(0, u64MiuAddr);
    IQSERVER_INFO("size:%d, miu addr = 0x%llx, vir addr=%p\n", u32FreeSize, u64MiuAddr, pVirtAddr);

    return 0;
}

void *MI_IQSERVER_pAllocDmaBuffer(MI_U32 nReqSize, MI_PHY *pPhysAddr, MI_PHY *pMiuAddr, MI_U8 bCache)
{
    MI_U64 u64PhyAddr = 0;
    void *pVirtAddr = NULL;

    if (MI_SYS_MMA_Alloc(0, NULL, nReqSize, &u64PhyAddr) != 0)
    {
        IQSERVER_ERR("MI_SYS_MMA_Alloc failed\n");
        return NULL;
    }

    *pMiuAddr = u64PhyAddr;
    *pPhysAddr = u64PhyAddr;

    if (MI_SYS_Mmap(u64PhyAddr, nReqSize, &pVirtAddr, bCache) != 0)
    {
        MI_SYS_MMA_Free(0, u64PhyAddr);
        IQSERVER_ERR("MI_SYS_Mmap failed\n");
        return NULL;
    }

    IQSERVER_INFO("size:%d, cached:%d, miu addr = 0x%llX, vir addr=0x%p\n", nReqSize, bCache, *pMiuAddr, pVirtAddr);

    return pVirtAddr;
}
