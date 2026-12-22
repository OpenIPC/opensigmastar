#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/moduleparam.h>
#include <linux/init.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <linux/device.h>
#include <linux/of.h>
#include <linux/platform_device.h>
#include "ms_msys.h"
#include "cam_sysfs.h"
#include "../../../../hal/common/inc/hal_scl_common_all.h"
#include "../../../../hal/mercury6/scl/inc/hal_scl_capability.h"
#include "../../inc/linux/drv_scl_os.h"
#include "../../inc/scl_dbg.h"
#include "cam_os_wrapper.h"
#include "../../inc/scl_sysfs.h"

u16 gbHistints = 1;
module_param(gbHistints, ushort, S_IRUGO | S_IWUSR);
u16 gbHvspLpfSetting = 0;
module_param(gbHvspLpfSetting, ushort, S_IRUGO);

#define DRV_SCL_DEVICE_COUNT 1
#define DRV_SCL_DEVICE_NAME  "mscl"

#define SCL_DBG(dbglv, _fmt, _args...)                                          \
    do                                                                          \
    {                                                                           \
        if (dbglv)                                                              \
        {                                                                       \
            CamOsPrintf(gbDbgMessageLv[6] ? KERN_WARNING _fmt : KERN_DEBUG _fmt, \
                        ##_args);                                               \
        }                                                                       \
    } while (0)

#ifndef TRUE
#define TRUE 1
#endif
#ifndef FALSE
#define FALSE 0
#endif

#define SCL_ERR(_fmt, _args...) CamOsPrintf(KERN_WARNING "\033[1;31m" _fmt "\033[m", ##_args)

unsigned int DrvSclDebugGetDefaultFclk1Clock(unsigned int u32IsOD, unsigned int *pu32DefClkIdx);
unsigned int DrvSclDebugGetSupportFclk1ClockNum(void);

typedef struct
{
    dev_t tDevNumber;
    unsigned int refCnt;
    struct cdev cdev;
    struct file_operations fops;
    struct device *devicenode;
} DrvSclModuleDevice_t;

unsigned char DrvSclVpeModule_Env_Get(unsigned int *pu32TempSclClk);
inline void _DrvSclVpeModuleInit(void);
inline void _DrvSclVpeModuleDeInit(void);
static int DrvSclModuleProbe(struct platform_device *pdev);
static int DrvSclModuleRemove(struct platform_device *pdev);
static int DrvSclModuleSuspend(struct platform_device *dev, pm_message_t state);
static int DrvSclModuleResume(struct platform_device *dev);
void DrvSclModuleClkInit(void);
void DrvSclModuleClkDeInit(void);
void DrvSclModulePreSetClkRate(unsigned int u32ClockRate);
void DrvSclModulePreSetClkIdx(int s32ClockIdx);
void DrvSclModuleSetClk(unsigned int u32Clock);
unsigned int DrvSclModuleGetClk(void);
static inline int _DrvSclModuleInit(void);
static void _DrvSclModuleExit(void);

static DrvSclModuleDevice_t m_stSclDevice = {
    .refCnt = 0,
    .cdev =
        {
            .kobj =
                {
                    .name = DRV_SCL_DEVICE_NAME,
                },
        },
};

static struct class *m_pstSclClass = NULL;

static const struct of_device_id m_stSclMatchTable[] = {{.compatible = "sigmastar,vpe"}, {}};

static struct platform_driver m_stSclPlatformDriver = {
    .probe   = DrvSclModuleProbe,
    .remove  = DrvSclModuleRemove,
    .suspend = DrvSclModuleSuspend,
    .resume  = DrvSclModuleResume,
    .driver =
        {
            .name           = DRV_SCL_DEVICE_NAME,
            .of_match_table = of_match_ptr(m_stSclMatchTable),
        },
};

static long long unsigned int gu64SclDmaMask = 0xffffffffUL;

static struct platform_device m_stDrvSclPlatformDevice = {
    .name = DRV_SCL_DEVICE_NAME,
    .id   = 0,
    .dev =
        {
            .of_node           = NULL,
            .dma_mask          = &gu64SclDmaMask,
            .coherent_dma_mask = 0xffffffffUL,
        },
};

unsigned int m_u32IsODLevel = 0;
unsigned int m_u32PreSetClkRate = 0;
int m_s32PreSetClkIdx = -1;
module_param(m_u32IsODLevel, uint, S_IRUGO | S_IWUSR);
module_param(m_u32PreSetClkRate, uint, S_IRUGO | S_IWUSR);
module_param(m_s32PreSetClkIdx, int, S_IRUGO | S_IWUSR);

unsigned char DrvSclVpeModule_Env_Get(unsigned int *pu32TempSclClk)
{
    return TRUE;
}

inline void _DrvSclVpeModuleInit(void)
{
    unsigned int s32Ret;
    unsigned int u32IrqId;

    if (m_stSclDevice.refCnt == 0)
    {
        m_stSclDevice.refCnt++;
        SCL_ERR("[%s] [%s @ %d]\n", "DRV_SCL_MODULE", __FUNCTION__, 144);

        s32Ret = alloc_chrdev_region(&m_stSclDevice.tDevNumber, 0, DRV_SCL_DEVICE_COUNT, DRV_SCL_DEVICE_NAME);

        if (!m_pstSclClass)
        {
            m_pstSclClass = msys_get_sysfs_class();
        }

        if (IS_ERR(m_pstSclClass))
        {
            SCL_ERR("[%s] [%s @ %d] class_create() fail. Please exec [mknod] before operate the device\n", "DRV_SCL_MODULE",
                    __FUNCTION__, 163);
        }
        else
        {
            cdev_init(&m_stSclDevice.cdev, &m_stSclDevice.fops);

            if (0 != (s32Ret = cdev_add(&m_stSclDevice.cdev, m_stSclDevice.tDevNumber, DRV_SCL_DEVICE_COUNT)))
            {
                SCL_ERR("[%s] [%s @ %d] cdev_add() fail\n", "DRV_SCL_MODULE", __FUNCTION__, 174);
            }
        }

        if (m_stSclDevice.devicenode == NULL && m_pstSclClass)
        {
            m_stSclDevice.devicenode =
                CamDeviceCreate(m_pstSclClass, NULL, m_stSclDevice.tDevNumber, NULL, DRV_SCL_DEVICE_NAME);

            if (NULL == m_stSclDevice.devicenode)
            {
                SCL_ERR("[%s] [%s @ %d] device_create() fail\n", "DRV_SCL_MODULE", __FUNCTION__, 185);
            }

            DrvSclSysfsInit(m_stSclDevice.devicenode);
        }

        if (m_stDrvSclPlatformDevice.dev.of_node == NULL)
        {
            m_stDrvSclPlatformDevice.dev.of_node = of_find_compatible_node(NULL, NULL, "sigmastar,vpe");

            if (m_stDrvSclPlatformDevice.dev.of_node == NULL)
            {
                SCL_ERR("[%s] [%s @ %d] Get device node fail\n", "DRV_SCL_MODULE", __FUNCTION__, 199);
            }
        }

        for (u32IrqId = 0; u32IrqId < E_HAL_SCLIRQ_SCTOP_NUM; u32IrqId++)
        {
            DrvSclOsSetSclIrqIDFormSys(&m_stDrvSclPlatformDevice, u32IrqId, u32IrqId);
        }

        genScinit = E_SCLOS_INIT_BY_PROBE;
    }
    else
    {
        m_stSclDevice.refCnt++;
    }
}

inline void _DrvSclVpeModuleDeInit(void)
{
    if (m_stSclDevice.refCnt)
    {
        m_stSclDevice.refCnt--;
    }

    if (m_stSclDevice.refCnt == 0)
    {
        SCL_ERR("[%s] [%s @ %d]\n", "DRV_SCL_MODULE", __FUNCTION__, 225);

        if (m_stSclDevice.cdev.count)
        {
            cdev_del(&m_stSclDevice.cdev);
        }

        unregister_chrdev_region(m_stSclDevice.tDevNumber, DRV_SCL_DEVICE_COUNT);

        if (m_stSclDevice.devicenode)
        {
            CamDeviceUnregister(m_stSclDevice.devicenode);
            m_stSclDevice.devicenode = NULL;
        }

        m_stDrvSclPlatformDevice.dev.of_node = NULL;

        m_pstSclClass = NULL;

        m_u32IsODLevel     = 0;
        m_u32PreSetClkRate = 0;
        m_s32PreSetClkIdx  = -1;
    }
}

static int DrvSclModuleProbe(struct platform_device *pdev)
{
    unsigned char i;

    SCL_DBG(gbDbgMessageLv[0], "[%s] [%s @ %d]\n", "DRV_SCL_MODULE", __FUNCTION__, 251);

    m_pstSclClass = msys_get_sysfs_class();

    if (IS_ERR(m_pstSclClass))
    {
        SCL_ERR("[%s] [%s @ %d] class_create() fail. Please exec [mknod] before operate the device\n", "DRV_SCL_MODULE",
                __FUNCTION__, 257);
    }

    m_stDrvSclPlatformDevice.dev.of_node = pdev->dev.of_node;

    for (i = 0; i < 9; i++)
    {
        gbDbgMessageLv[i] = 0;
    }

    _DrvSclVpeModuleInit();

    return 0;
}

static int DrvSclModuleRemove(struct platform_device *pdev)
{
    SCL_DBG(gbDbgMessageLv[0], "[%s] [%s @ %d]\n", "DRV_SCL_MODULE", __FUNCTION__, 273);

    _DrvSclVpeModuleDeInit();

    return 0;
}

static int DrvSclModuleSuspend(struct platform_device *dev, pm_message_t state)
{
    return 0;
}

static int DrvSclModuleResume(struct platform_device *dev)
{
    return 0;
}

void DrvSclModuleClkInit(void)
{
    unsigned int u32DefClkIdx  = 0;
    unsigned int u32DefClkRate = 0;

    DrvSclOsInitFclk1(&m_stDrvSclPlatformDevice, DrvSclDebugGetSupportFclk1ClockNum());

    if (m_u32PreSetClkRate == 0 && m_s32PreSetClkIdx == -1)
    {
        u32DefClkRate = DrvSclDebugGetDefaultFclk1Clock(m_u32IsODLevel, &u32DefClkIdx);
    }

    if (m_u32PreSetClkRate)
    {
        SCL_ERR("[%s] [%s @ %d] Use Preset Rate [%d]\n", "DRV_SCL_MODULE", __FUNCTION__, 309, m_u32PreSetClkRate);
        u32DefClkRate = m_u32PreSetClkRate;
    }
    else if (m_s32PreSetClkIdx != -1)
    {
        SCL_ERR("[%s] [%s @ %d] Use Preset Idx [%d]\n", "DRV_SCL_MODULE", __FUNCTION__, 314, m_s32PreSetClkIdx);
        DrvSclOsSetFclk1ByIndex(&m_stDrvSclPlatformDevice, m_s32PreSetClkIdx);
        return;
    }
    else
    {
        SCL_ERR("[%s] [%s @ %d] Use Default Clk [%d]\n", "DRV_SCL_MODULE", __FUNCTION__, 319, u32DefClkRate);
    }
    DrvSclOsSetFclk1(&m_stDrvSclPlatformDevice, u32DefClkRate);
}

void DrvSclModuleClkDeInit(void)
{
    DrvSclOsCloseFclk1(&m_stDrvSclPlatformDevice);
    DrvSclOsDeInitFclk1(&m_stDrvSclPlatformDevice);
}

void DrvSclModulePreSetClkRate(unsigned int u32ClockRate)
{
    m_u32PreSetClkRate = u32ClockRate;
}

void DrvSclModulePreSetClkIdx(int s32ClockIdx)
{
    m_s32PreSetClkIdx = s32ClockIdx;
}

void DrvSclModuleSetClk(unsigned int u32Clock)
{
    DrvSclOsSetFclk1(&m_stDrvSclPlatformDevice, u32Clock);
}

unsigned int DrvSclModuleGetClk(void)
{
    unsigned int u32DefClkIdx = 0;

    if (m_u32PreSetClkRate == 0 && m_s32PreSetClkIdx == -1)
    {
        return DrvSclDebugGetDefaultFclk1Clock(m_u32IsODLevel, &u32DefClkIdx);
    }
    else if (genScinit != E_SCLOS_INIT_BY_CREATE)
    {
        return m_u32PreSetClkRate;
    }
    else
    {
        return DrvSclOsGetFclk1Rate();
    }
}

static inline int _DrvSclModuleInit(void)
{
    unsigned int iRet = 0;

    SCL_DBG(gbDbgMessageLv[0], "[%s] [%s @ %d]\n", "DRV_SCL_MODULE", __FUNCTION__, 369);

    iRet = CamPlatformDriverRegister(&m_stSclPlatformDriver);

    if (!iRet)
    {
        SCL_DBG(gbDbgMessageLv[0], "[%s] CamPlatformDriverRegister() success\n", "DRV_SCL_MODULE");
    }
    else
    {
        SCL_ERR("[%s] [%s @ %d] CamPlatformDriverRegister() fail\n", "DRV_SCL_MODULE", __FUNCTION__, 380);
        CamPlatformDriverUnregister(&m_stSclPlatformDriver);
    }

    return iRet;
}

static void _DrvSclModuleExit(void)
{
    SCL_DBG(gbDbgMessageLv[0], "[%s] [%s @ %d]\n", "DRV_SCL_MODULE", __FUNCTION__, 389);
    CamPlatformDriverUnregister(&m_stSclPlatformDriver);
}

#ifndef MODULE
module_init(_DrvSclModuleInit);
module_exit(_DrvSclModuleExit);
#else
static initcall_t __initcall__DrvSclModuleInit6 __used __attribute__((__section__(".initcall6.init"))) = _DrvSclModuleInit;
static exitcall_t __exitcall__DrvSclModuleExit __used __attribute__((__section__(".exitcall.exit"))) = _DrvSclModuleExit;
#endif
