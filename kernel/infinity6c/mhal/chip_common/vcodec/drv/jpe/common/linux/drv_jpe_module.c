#include "../inc/drv_jpe_module.h"
#include "cam_os_wrapper.h"
#include "../../../common/inc/drv_venc_sys.h"
#include "../../../../hal/common/inc/mhve_def.h"
#include "../../../pub/mhal_venc.h"
#include <linux/module.h>
#include <linux/of.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <linux/string.h>
#include "cam_sysfs.h"
#include "ms_msys.h"

#define VEN_ERR(fmt, args...) CamOsPrintf("[ven-e][%s] " fmt, g_stVenLogFilters[ven_log_tag].tagStr, ##args)
#define VEN_MSG(fmt, args...) CamOsPrintf("[ven-m][%s] " fmt, g_stVenLogFilters[ven_log_tag].tagStr, ##args)

#define JPE_MAX_DEVICE_NUM 1
#define JPE_CHRDEV_NUM     64
#define JPE_IO_BUS_OFFSET  0x22000000

extern CamOsMutex_t g_stJpeProcInitMutex;
extern CamOsMutex_t g_stJpeProcMutex;

MS_S32 MHAL_JPE_CreateDevice(MS_U32 u32DevId, MHAL_VENC_DEV_HANDLE *pDev);
MS_S32 MHAL_JPE_DestroyDevice(MHAL_VENC_DEV_HANDLE hDev);

static uint8 _DrvJpeCheckSpecDisable(void);

static const ven_tag_e ven_log_tag = VEN_LOG_TAG_JPE_DEFAULT;

struct JpeDeviceNode *g_pstJpeDeviceNode;

struct JpeDeviceNode *DrvJpeGetGlobalDeviceNode(void)
{
    return g_pstJpeDeviceNode;
}

JpeDev_t *DrvJpeGetDeviceHandle(u32 u32DevId)
{
    if (u32DevId >= JPE_MAX_DEVICE_NUM)
    {
        VEN_ERR("uDevId = %d, get jpe device error\n", u32DevId);
        return NULL;
    }

    return g_pstJpeDeviceNode->pstJpeDev[u32DevId];
}

void DrvJpeSetDeviceHandle(u32 u32DevId, JpeDev_t *pstJpeDev)
{
    if (u32DevId >= JPE_MAX_DEVICE_NUM)
    {
        VEN_ERR("u32DevId = %d, get jpe device error\n", u32DevId);
        return;
    }

    g_pstJpeDeviceNode->pstJpeDev[u32DevId] = pstJpeDev;
}

int DrvJpeProbe(void *pstPlatformDevice)
{
    struct platform_device *pstPdev = (struct platform_device *)pstPlatformDevice;
    struct JpeDeviceNode *  pstJpeDeviceNode;
    dev_t                   pstChrdev = 0;
    int                     s32Err;
    u32                     u32DevId;
    u8                      u8Buffer[64];

    if (pstPdev == NULL)
    {
        VEN_ERR("%s:%d input platform dev is null.\n", __FUNCTION__, 93);
        return -1;
    }

    if (!of_device_is_available(pstPdev->dev.of_node))
    {
        VEN_ERR("jpe hardware device is unavailable\n");
        return -ENODEV;
    }

    pstJpeDeviceNode = CamDevmKmalloc(&pstPdev->dev, sizeof(struct JpeDeviceNode), GFP_KERNEL | __GFP_ZERO);
    if (pstJpeDeviceNode == NULL)
    {
        VEN_ERR("alloc mem for jpe device failed\n");
        s32Err = -ENOMEM;
        goto probe_fail;
    }

    g_pstJpeDeviceNode = pstJpeDeviceNode;
    memset(pstJpeDeviceNode, 0, sizeof(struct JpeDeviceNode));
    platform_set_drvdata(pstPdev, pstJpeDeviceNode);

    cdev_init(&pstJpeDeviceNode->charDev, NULL);
    pstJpeDeviceNode->charDev.owner       = NULL;
    pstJpeDeviceNode->charDev.kobj.parent = &pstPdev->dev.kobj;
    pstJpeDeviceNode->pstPlatformDevice   = pstPdev;

    s32Err = alloc_chrdev_region(&pstChrdev, 0, JPE_CHRDEV_NUM, "jpe");
    if (s32Err < 0)
    {
        VEN_ERR("jpe device alloc chrdev region failed\n");
        goto probe_fail;
    }

    s32Err = cdev_add(&pstJpeDeviceNode->charDev, pstChrdev, 1);
    if (s32Err < 0)
    {
        VEN_ERR("jpe device add chrdev failed\n");
        goto probe_fail;
    }

    CamOsMutexInit(&g_stJpeProcInitMutex);
    CamOsMutexInit(&g_stJpeProcMutex);

    pstJpeDeviceNode->dev = CamDeviceCreate(msys_get_sysfs_class(), NULL, pstChrdev, NULL, "jpe");
    if (pstJpeDeviceNode->dev == NULL)
    {
        VEN_ERR("jpe device get sysfs class failed\n");
        goto probe_fail;
    }

    pstJpeDeviceNode->dev->platform_data = pstJpeDeviceNode;

    for (u32DevId = 0; u32DevId < JPE_MAX_DEVICE_NUM; u32DevId++)
    {
        JpeDev_t *       pstJpeDev;
        struct resource *pstRegs;
        JpeRegIndex_t    pstRegIndex;

        if (MHAL_JPE_CreateDevice(u32DevId, (MHAL_VENC_DEV_HANDLE *)&pstJpeDeviceNode->pstJpeDev[u32DevId]))
        {
            VEN_ERR("create jpe device failed\n");
            goto probe_fail;
        }

        pstJpeDev                  = pstJpeDeviceNode->pstJpeDev[u32DevId];
        pstJpeDev->u32DevId        = u32DevId;
        pstJpeDev->u8SpecCheckNeed = _DrvJpeCheckSpecDisable();

        pstRegs = CamPlatformGetResource(pstPdev, IORESOURCE_MEM, u32DevId);
        if (pstRegs == NULL)
        {
            VEN_ERR("pstJpeDeviceNode get source bank failed\n");
            goto probe_fail;
        }

        pstRegIndex.s32Id = u32DevId;
        pstRegIndex.base  = (void *)(pstRegs->start - JPE_IO_BUS_OFFSET);
        pstRegIndex.size  = pstRegs->end - pstRegs->start;
        if (DrvJpeDevSetBank(pstJpeDev, &pstRegIndex))
        {
            VEN_ERR("pstJpeDeviceNode set source bank failed\n");
            goto probe_fail;
        }

        memset(u8Buffer, 0, sizeof(u8Buffer));
        CamOsSnprintf(u8Buffer, sizeof(u8Buffer), "jpe-irq%d", u32DevId);
        pstJpeDev->uIrqNum = CamPlatformGetIrqByname(pstPdev, u8Buffer);
    }

    DrvJpeSysInit(pstJpeDeviceNode, "jpe");
    VEN_MSG("jpe driver probed\n");

    return 0;

probe_fail:
    DrvJpeRemove(pstPdev);
    VEN_ERR("jpe driver probe failed\n");

    return s32Err;
}

static uint8 _DrvJpeCheckSpecDisable(void)
{
    return 0;
}

int DrvJpeRemove(void *pstPlatformDevice)
{
    struct platform_device *pstPdev          = (struct platform_device *)pstPlatformDevice;
    struct JpeDeviceNode *  pstJpeDeviceNode = platform_get_drvdata(pstPdev);
    u32                     u32DevId;

    if (pstPdev == NULL)
    {
        VEN_ERR("%s:%d input platform dev is null.\n", __FUNCTION__, 211);
        return -1;
    }

    if (pstJpeDeviceNode)
    {
        DrvJpeSysDeinit(pstJpeDeviceNode, "jpe");

        if (pstJpeDeviceNode->dev)
        {
            CamDeviceDestroy(pstJpeDeviceNode->dev->class, pstJpeDeviceNode->dev->devt);
            if (pstJpeDeviceNode->dev->devt)
                unregister_chrdev_region(pstJpeDeviceNode->dev->devt, JPE_CHRDEV_NUM);
        }

        cdev_del(&pstJpeDeviceNode->charDev);

        for (u32DevId = 0; u32DevId < JPE_MAX_DEVICE_NUM; u32DevId++)
        {
            if (pstJpeDeviceNode->pstJpeDev[u32DevId])
                MHAL_JPE_DestroyDevice(pstJpeDeviceNode->pstJpeDev[u32DevId]);
        }

        CamOsMutexDestroy(&g_stJpeProcInitMutex);
        CamOsMutexDestroy(&g_stJpeProcMutex);
        CamDevmKfree(&pstPdev->dev, pstJpeDeviceNode);
        g_pstJpeDeviceNode = NULL;
    }

    VEN_MSG("jpe driver removed\n");

    return 0;
}
