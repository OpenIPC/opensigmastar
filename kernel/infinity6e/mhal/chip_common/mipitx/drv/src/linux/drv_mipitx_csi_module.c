#include <linux/module.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <linux/of.h>
#include <linux/platform_device.h>
#include "../../../hal/infinity6e/pub/mipitx_csi_debug.h"
#include "cam_os_wrapper.h"
#include "../../inc/linux/drv_mipitx_csi_os.h"
#include "ms_msys.h"
#include "cam_sysfs.h"

#define DRV_MIPITX_CSI_DEVICE_COUNT 1
#define DRV_MIPITX_CSI_DEVICE_NAME  "mmipitx"

typedef struct
{
    dev_t                  tDevNumber;
    int                    refCnt;
    struct cdev            cdev;
    struct file_operations fops;
    struct device *        devicenode;
} DrvMipiTxCsiModuleDevice_t;

void _DrvMipiTxCsiModuleInit(void);
void _DrvMipiTxCsiModuleDeInit(void);
static int DrvMipiTxCsiModuleProbe(struct platform_device *pdev);
static int DrvMipiTxCsiModuleSuspend(struct platform_device *dev, pm_message_t state);
static int DrvMipiTxCsiModuleResume(struct platform_device *dev);
static int DrvMipiTxCsiModuleRemove(struct platform_device *pdev);
int DrvMipiTxCsiModuleInit(void);
void DrvMipiTxCsiModuleExit(void);

static DrvMipiTxCsiModuleDevice_t m_stMipiTxCsiDevice = {
    .tDevNumber = 0,
    .refCnt     = 0,
    .cdev =
        {
            .kobj =
                {
                    .name = DRV_MIPITX_CSI_DEVICE_NAME,
                },
            .owner = THIS_MODULE,
        },
    .fops =
        {
            .owner = THIS_MODULE,
        },
};

static struct class *m_pstMipiTxCsiClass;

struct of_device_id m_stMipiTxCsiMatchTable[] = {{.compatible = "sstar,mipitx"}, {}};

static struct platform_driver m_stMipiTxCsiPlatformDriver = {
    .probe   = DrvMipiTxCsiModuleProbe,
    .remove  = DrvMipiTxCsiModuleRemove,
    .suspend = DrvMipiTxCsiModuleSuspend,
    .resume  = DrvMipiTxCsiModuleResume,
    .driver =
        {
            .of_match_table = of_match_ptr(m_stMipiTxCsiMatchTable),
            .name           = DRV_MIPITX_CSI_DEVICE_NAME,
            .owner          = THIS_MODULE,
        },
};

static long long unsigned int gu64MipiTxCsiDmaMask = 4294967295ULL;

struct platform_device m_stDrvMipiTxCsiPlatformDevice = {
    .name = DRV_MIPITX_CSI_DEVICE_NAME,
    .id   = 0,
    .dev =
        {
            .of_node           = NULL,
            .dma_mask          = &gu64MipiTxCsiDmaMask,
            .coherent_dma_mask = 0xffffffffUL,
        },
};

void _DrvMipiTxCsiModuleInit(void)
{
    if (m_stMipiTxCsiDevice.refCnt == 0)
    {
        m_stMipiTxCsiDevice.refCnt = 1;
        alloc_chrdev_region(&m_stMipiTxCsiDevice.tDevNumber,0,1,"mmipitx");
        if (m_pstMipiTxCsiClass == NULL)
        {
            m_pstMipiTxCsiClass = msys_get_sysfs_class();
        }
        else
        {
            cdev_init(&m_stMipiTxCsiDevice.cdev,&m_stMipiTxCsiDevice.fops);
            if (cdev_add(&m_stMipiTxCsiDevice.cdev,m_stMipiTxCsiDevice.tDevNumber,1) != 0)
                CamOsPrintf("\x1b[1;31m[MIPITX_CSI_MODULE] %s %d, Unable add a character device\n\x1b[m", __FUNCTION__, 0x8c);
        }
        if ((m_stMipiTxCsiDevice.devicenode == NULL) && (m_pstMipiTxCsiClass != NULL))
        {
            m_stMipiTxCsiDevice.devicenode = (struct device *) CamDeviceCreate(m_pstMipiTxCsiClass,0,m_stMipiTxCsiDevice.tDevNumber,0,"mmipitx");
            if (m_stMipiTxCsiDevice.devicenode == NULL)
                CamOsPrintf("\x1b[1;31m[MIPITX_CSI_MODULE] %s %d, device_create() fail\n\x1b[m", __FUNCTION__, 0x95);
        }
        if (m_stDrvMipiTxCsiPlatformDevice.dev.of_node == NULL)
        {
            m_stDrvMipiTxCsiPlatformDevice.dev.of_node = of_find_compatible_node(NULL,NULL,"sstar,mipitx");
            if (m_stDrvMipiTxCsiPlatformDevice.dev.of_node == NULL)
                CamOsPrintf("\x1b[1;31m[MIPITX_CSI_MODULE] %s %d, Get Device mode Fail!!\n\x1b[m", __FUNCTION__, 0xa1);
        }
    }
    DrvMipiTxCsiOsSetIrqID(&m_stDrvMipiTxCsiPlatformDevice,0);
}

void _DrvMipiTxCsiModuleDeInit(void)
{
    if (m_stMipiTxCsiDevice.refCnt)
    {
        m_stMipiTxCsiDevice.refCnt--;
    }

    if (m_stMipiTxCsiDevice.refCnt == 0)
    {
        if (m_stMipiTxCsiDevice.cdev.count)
        {
            cdev_del(&m_stMipiTxCsiDevice.cdev);
        }

        unregister_chrdev_region(m_stMipiTxCsiDevice.tDevNumber, DRV_MIPITX_CSI_DEVICE_COUNT);

        m_stDrvMipiTxCsiPlatformDevice.dev.of_node = NULL;
        m_pstMipiTxCsiClass                        = NULL;
    }
}

static int DrvMipiTxCsiModuleProbe(struct platform_device *pdev)
{
    m_pstMipiTxCsiClass = msys_get_sysfs_class();
    if (IS_ERR(m_pstMipiTxCsiClass))
        MIPITX_CSI_ERR( "[MIPITX_CSI_MODULE] %s %d, class_create() fail. Please exec [mknod] before operate the device\n", __FUNCTION__, 201);
    m_stDrvMipiTxCsiPlatformDevice.dev.of_node = pdev->dev.of_node;
    _DrvMipiTxCsiModuleInit();
    return 0;
}

static int DrvMipiTxCsiModuleSuspend(struct platform_device *dev, pm_message_t state)
{
    int ret = 0;

    return ret;
}

static int DrvMipiTxCsiModuleResume(struct platform_device *dev)
{
    if (_gu32MipiTxCsiDbgLevel & 0x4)
        CamOsPrintf("[MIPITX_CSI_MODULE] %s %d\n", __FUNCTION__, 0xdd);
    return 0;
}

static int DrvMipiTxCsiModuleRemove(struct platform_device *pdev)
{
    MIPITX_CSI_DBG(MIPITX_CSI_DBG_LEVEL_MODULE, "[MIPITX_CSI_MODULE] %s %d\n", __FUNCTION__, 227);
    _DrvMipiTxCsiModuleDeInit();
    CamDeviceUnregister(m_stMipiTxCsiDevice.devicenode);
    return 0;
}

int DrvMipiTxCsiModuleInit(void)
{
    u32 uVar1;

    if (_gu32MipiTxCsiDbgLevel & 0x4)
        CamOsPrintf("[MIPITX_CSI_MODULE] %s %d\n", __FUNCTION__, 0xee);
    uVar1 = CamPlatformDriverRegister(&m_stMipiTxCsiPlatformDriver);
    if (uVar1 == 0)
    {
        if (_gu32MipiTxCsiDbgLevel & 0x4)
            CamOsPrintf("[MIPITX_CSI_MODULE] %s %d, CamPlatformDriverRegister success\n", __FUNCTION__, 0xf4);
    }
    else
    {
        CamOsPrintf("\x1b[1;31m[MIPITX_CSI_MODULE] %s %d, CamPlatformDriverRegister failed\n\x1b[m", __FUNCTION__, 0xf8);
        CamPlatformDriverUnregister(&m_stMipiTxCsiPlatformDriver);
    }
    return uVar1;
}

void DrvMipiTxCsiModuleExit(void)
{
    if (_gu32MipiTxCsiDbgLevel & 0x4)
        CamOsPrintf("[MIPITX_CSI_MODULE] %s %d\n", __FUNCTION__, 0x101);
    CamPlatformDriverUnregister(&m_stMipiTxCsiPlatformDriver);
}

module_init(DrvMipiTxCsiModuleInit);
module_exit(DrvMipiTxCsiModuleExit);
