#include <linux/module.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <linux/of.h>
#include <linux/platform_device.h>
#include "ms_msys.h"
#include "cam_sysfs.h"
#include "../../../hal/common/mipitx_csi_debug.h"
#include "cam_os_wrapper.h"
#include "../../inc/linux/drv_mipitx_csi_os.h"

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

void        _DrvMipiTxCsiModuleInit(void);
void        _DrvMipiTxCsiModuleDeInit(void);
static int  DrvMipiTxCsiModuleProbe(struct platform_device *pdev);
static int  DrvMipiTxCsiModuleSuspend(struct platform_device *dev, pm_message_t state);
static int  DrvMipiTxCsiModuleResume(struct platform_device *dev);
static int  DrvMipiTxCsiModuleRemove(struct platform_device *pdev);
int         DrvMipiTxCsiModuleInit(void);
void        DrvMipiTxCsiModuleExit(void);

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

static struct class *m_pstMipiTxCsiClass = NULL;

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

static u64 gu64MipiTxCsiDmaMask = 0xffffffffUL;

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
    int s32Ret;

    if (m_stMipiTxCsiDevice.refCnt == 0)
    {
        m_stMipiTxCsiDevice.refCnt++;

        s32Ret = alloc_chrdev_region(&m_stMipiTxCsiDevice.tDevNumber, 0, DRV_MIPITX_CSI_DEVICE_COUNT, DRV_MIPITX_CSI_DEVICE_NAME);

        if (!m_pstMipiTxCsiClass)
        {
            m_pstMipiTxCsiClass = msys_get_sysfs_class();
        }
        else
        {
            cdev_init(&m_stMipiTxCsiDevice.cdev, &m_stMipiTxCsiDevice.fops);

            s32Ret = cdev_add(&m_stMipiTxCsiDevice.cdev, m_stMipiTxCsiDevice.tDevNumber, DRV_MIPITX_CSI_DEVICE_COUNT);
            if (s32Ret != 0)
            {
                MIPITX_CSI_ERR("[MIPITX_CSI_MODULE] %s %d, Unable add a character device\n", __FUNCTION__, 141);
            }
        }

        if (m_stMipiTxCsiDevice.devicenode == NULL && m_pstMipiTxCsiClass)
        {
            m_stMipiTxCsiDevice.devicenode =
                CamDeviceCreate(m_pstMipiTxCsiClass, NULL, m_stMipiTxCsiDevice.tDevNumber, NULL, DRV_MIPITX_CSI_DEVICE_NAME);
            if (m_stMipiTxCsiDevice.devicenode == NULL)
            {
                MIPITX_CSI_ERR("[MIPITX_CSI_MODULE] %s %d, device_create() fail\n", __FUNCTION__, 150);
            }

            DrvMipiTxCsiSysfsInit(m_stMipiTxCsiDevice.devicenode);
        }

        if (m_stDrvMipiTxCsiPlatformDevice.dev.of_node == NULL)
        {
            m_stDrvMipiTxCsiPlatformDevice.dev.of_node = of_find_compatible_node(NULL, NULL, "sstar,mipitx");

            if (m_stDrvMipiTxCsiPlatformDevice.dev.of_node == NULL)
            {
                MIPITX_CSI_ERR("[MIPITX_CSI_MODULE] %s %d, Get Device mode Fail!!\n", __FUNCTION__, 162);
            }
        }
    }

    DrvMipiTxCsiOsSetIrqID(&m_stDrvMipiTxCsiPlatformDevice, 0);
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

        if (m_stMipiTxCsiDevice.devicenode)
        {
            CamDeviceUnregister(m_stMipiTxCsiDevice.devicenode);
            m_stMipiTxCsiDevice.devicenode = NULL;
        }

        m_stDrvMipiTxCsiPlatformDevice.dev.of_node = NULL;
        m_pstMipiTxCsiClass                        = NULL;
    }
}

static int DrvMipiTxCsiModuleProbe(struct platform_device *pdev)
{
    m_pstMipiTxCsiClass = msys_get_sysfs_class();

    if (IS_ERR(m_pstMipiTxCsiClass))
    {
        MIPITX_CSI_ERR(
            "[MIPITX_CSI_MODULE] %s %d, class_create() fail. Please exec [mknod] before operate the device\n",
            __FUNCTION__, 202);
    }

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
    int ret = 0;

    MIPITX_CSI_DBG(MIPITX_CSI_DBG_LEVEL_MODULE, "[MIPITX_CSI_MODULE] %s %d\n", __FUNCTION__, 222);

    return ret;
}

static int DrvMipiTxCsiModuleRemove(struct platform_device *pdev)
{
    MIPITX_CSI_DBG(MIPITX_CSI_DBG_LEVEL_MODULE, "[MIPITX_CSI_MODULE] %s %d\n", __FUNCTION__, 228);

    _DrvMipiTxCsiModuleDeInit();

    return 0;
}

int DrvMipiTxCsiModuleInit(void)
{
    int ret = 0;

    MIPITX_CSI_DBG(MIPITX_CSI_DBG_LEVEL_MODULE, "[MIPITX_CSI_MODULE] %s %d\n", __FUNCTION__, 239);

    ret = CamPlatformDriverRegister(&m_stMipiTxCsiPlatformDriver);
    if (!ret)
    {
        MIPITX_CSI_DBG(MIPITX_CSI_DBG_LEVEL_MODULE, "[MIPITX_CSI_MODULE] %s %d, CamPlatformDriverRegister success\n",
                       __FUNCTION__, 245);
    }
    else
    {
        MIPITX_CSI_ERR("[MIPITX_CSI_MODULE] %s %d, CamPlatformDriverRegister failed\n", __FUNCTION__, 249);
        CamPlatformDriverUnregister(&m_stMipiTxCsiPlatformDriver);
    }

    return ret;
}

void DrvMipiTxCsiModuleExit(void)
{
    MIPITX_CSI_DBG(MIPITX_CSI_DBG_LEVEL_MODULE, "[MIPITX_CSI_MODULE] %s %d\n", __FUNCTION__, 258);
    CamPlatformDriverUnregister(&m_stMipiTxCsiPlatformDriver);
}

module_init(DrvMipiTxCsiModuleInit);
module_exit(DrvMipiTxCsiModuleExit);
