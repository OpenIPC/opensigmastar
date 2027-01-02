#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/moduleparam.h>
#include <linux/init.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <linux/device.h>
#include <linux/of.h>
#include <linux/platform_device.h>
#include "../../../../hal/common/inc/hal_scl_common_all.h"
#include "../../inc/linux/drv_scl_os.h"
#include "../../inc/scl_dbg.h"
#include "cam_os_wrapper.h"
#include "../../inc/scl_sysfs.h"
#include "ms_msys.h"
#include "cam_sysfs.h"

typedef struct
{
    dev_t tDevNumber;
    int refCnt;
    struct cdev cdev;
    struct file_operations fops;
    struct device *devicenode;
} DrvSclModuleDevice_t;

u16 gbHistints = 1;
module_param(gbHistints, ushort, S_IRUGO | S_IWUSR);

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

unsigned char DrvSclVpeModule_Env_Get(long unsigned int *pu32TempSclClk);
void _DrvSclVpeModuleInit(void);
void _DrvSclVpeModuleDeInit(void);
static int DrvSclModuleProbe(struct platform_device *pdev);
static int DrvSclModuleRemove(struct platform_device *pdev);
static int DrvSclModuleSuspend(struct platform_device *dev, pm_message_t state);
static int DrvSclModuleResume(struct platform_device *dev);
void DrvSclModuleClkInit(void);
void DrvSclModuleClkDeInit(void);
void DrvSclModulePreSetClkRate(long unsigned int u32ClockRate);
void DrvSclModulePreSetClkIdx(long int s32ClockIdx);
void DrvSclModuleSetClk(long unsigned int u32Clock);
long unsigned int DrvSclModuleGetClk(void);
static int _DrvSclModuleInit(void);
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

static struct class *m_pstSclClass;

static const const struct of_device_id m_stSclMatchTable[2] = {{"", "", "sigmastar,vpe"}};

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

long unsigned int m_u32IsODLevel;
long unsigned int m_u32PreSetClkRate;
long int m_s32PreSetClkIdx = -1;
module_param(m_u32IsODLevel, ulong, S_IRUGO | S_IWUSR);
module_param(m_u32PreSetClkRate, ulong, S_IRUGO | S_IWUSR);
module_param(m_s32PreSetClkIdx, long, S_IRUGO | S_IWUSR);

unsigned char DrvSclVpeModule_Env_Get(long unsigned int *pu32TempSclClk)
{
    return TRUE;
}

static struct device_node *m_pstSclFoundNode;

void _DrvSclVpeModuleInit(void)
{
    u8 *puVar2;
    u32 uVar3;

    if (m_stSclDevice.refCnt != 0)
    {
        m_stSclDevice.refCnt = m_stSclDevice.refCnt + 1;
        return;
    }
    m_stSclDevice.refCnt = 1;
    CamOsPrintf("\0014\033[1;31m[%s] [%s @ %d]\n\033[m", "DRV_SCL_MODULE", __FUNCTION__, 0x8e);
    if (alloc_chrdev_region(&m_stSclDevice.tDevNumber,0,1,"mscl") < 0)
        CamOsPrintf("\0014\033[1;31m[%s] [%s @ %d] major number alloc fail\r\n\033[m", "DRV_SCL_MODULE", __FUNCTION__, 0x92);
    if (m_pstSclClass == NULL)
        m_pstSclClass = msys_get_sysfs_class();
    if (m_pstSclClass < (struct class *)0xfffff001)
    {
        cdev_init(&m_stSclDevice.cdev,&m_stSclDevice.fops);
        if (cdev_add(&m_stSclDevice.cdev,m_stSclDevice.tDevNumber,1) == 0)
            goto LAB_00018efe;
        uVar3 = 0xac;
        puVar2 = "\0014\033[1;31m[%s] [%s @ %d] cdev_add() fail\n\033[m";
    }
    else
    {
        uVar3 = 0xa1;
        puVar2 = "\0014\033[1;31m[%s] [%s @ %d] class_create() fail. Please exec [mknod] before operate the device\n\033[m";
    }
    CamOsPrintf(puVar2,"DRV_SCL_MODULE",__FUNCTION__,uVar3);
LAB_00018efe:
    if ((m_stSclDevice.devicenode == NULL) && (m_pstSclClass != NULL))
    {
        m_stSclDevice.devicenode = (struct device *)CamDeviceCreate(m_pstSclClass,0,m_stSclDevice.tDevNumber,0,"mscl");
        if (m_stSclDevice.devicenode == NULL)
            CamOsPrintf("\0014\033[1;31m[%s] [%s @ %d] device_create() fail\n\033[m", "DRV_SCL_MODULE", __FUNCTION__, 0xb7);
        DrvSclSysfsInit(m_stSclDevice.devicenode);
    }
    if ((m_stDrvSclPlatformDevice.dev.of_node == NULL) && (m_stDrvSclPlatformDevice.dev.of_node = m_pstSclFoundNode = of_find_compatible_node(NULL,NULL,"sigmastar,vpe"), m_stDrvSclPlatformDevice.dev.of_node == NULL))
        CamOsPrintf("\0014\033[1;31m[%s] [%s @ %d] Get device node fail\n\033[m", "DRV_SCL_MODULE", __FUNCTION__, 0xc5);
    DrvSclOsSetSclIrqIDFormSys(&m_stDrvSclPlatformDevice,0,E_DRV_SCLOS_SCLIRQ_SC0);
    DrvSclOsSetSclIrqIDFormSys(&m_stDrvSclPlatformDevice,1,E_DRV_SCLOS_SCLIRQ_SC1);
    DrvSclOsSetSclIrqIDFormSys(&m_stDrvSclPlatformDevice,2,E_DRV_SCLOS_SCLIRQ_SC2);
    genScinit = E_SCLOS_INIT_BY_PROBE;
}

void _DrvSclVpeModuleDeInit(void)
{
    if (m_stSclDevice.refCnt)
        m_stSclDevice.refCnt--;
    if (m_stSclDevice.refCnt == 0)
    {
        SCL_ERR("[%s] [%s @ %d]\n", "DRV_SCL_MODULE", __FUNCTION__, 222);
        if (m_stSclDevice.cdev.count)
            cdev_del(&m_stSclDevice.cdev);
        unregister_chrdev_region(m_stSclDevice.tDevNumber, DRV_SCL_DEVICE_COUNT);
        m_stDrvSclPlatformDevice.dev.of_node = NULL;
        of_node_put(m_pstSclFoundNode);
        m_pstSclFoundNode = NULL;
        m_pstSclClass = NULL;
        m_u32IsODLevel     = 0;
        m_u32PreSetClkRate = 0;
        m_s32PreSetClkIdx  = -1;
    }
}

static int DrvSclModuleProbe(struct platform_device *pdev)
{
    unsigned char i;

    SCL_DBG(gbDbgMessageLv[0], "[%s] [%s @ %d]\n", "DRV_SCL_MODULE", __FUNCTION__, 248);
    m_pstSclClass = msys_get_sysfs_class();
    if (IS_ERR(m_pstSclClass))
        SCL_ERR("[%s] [%s @ %d] class_create() fail. Please exec [mknod] before operate the device\n", "DRV_SCL_MODULE", __FUNCTION__, 254);
    m_stDrvSclPlatformDevice.dev.of_node = pdev->dev.of_node;
    for (i = 0; i < 9; i++)
        gbDbgMessageLv[i] = 0;
    _DrvSclVpeModuleInit();
    return 0;
}

static int DrvSclModuleRemove(struct platform_device *pdev)
{
    SCL_DBG(gbDbgMessageLv[0], "[%s] [%s @ %d]\n", "DRV_SCL_MODULE", __FUNCTION__, 270);
    _DrvSclVpeModuleDeInit();
    CamDeviceUnregister(m_stSclDevice.devicenode);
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
    unsigned long uVar1;
    unsigned long local_1c;

    local_1c = 0;
    uVar1 = DrvSclDebugGetSupportFclk1ClockNum();
    DrvSclOsInitFclk1(&m_stDrvSclPlatformDevice,uVar1);
    if (m_u32PreSetClkRate == 0)
    {
        uVar1 = m_u32PreSetClkRate;
        if (m_s32PreSetClkIdx == -1)
            uVar1 = DrvSclDebugGetDefaultFclk1Clock(m_u32IsODLevel,(unsigned int *)&local_1c);
    }
    else
        uVar1 = 0;
    if (m_u32PreSetClkRate != 0)
    {
        CamOsPrintf("\0014\x1b[1;31m[%s] [%s @ %d] Use Preset Rate [%ld]\n\x1b[m", "DRV_SCL_MODULE", __FUNCTION__, 0x132, m_u32PreSetClkRate);
        uVar1 = m_u32PreSetClkRate;
    }
    else
    {
        if (m_s32PreSetClkIdx != -1)
        {
            CamOsPrintf("\0014\x1b[1;31m[%s] [%s @ %d] Use Preset Idx [%ld]\n\x1b[m", "DRV_SCL_MODULE", __FUNCTION__, 0x137, m_s32PreSetClkIdx);
            DrvSclOsSetFclk1ByIndex(&m_stDrvSclPlatformDevice,m_s32PreSetClkIdx);
            return;
        }
        CamOsPrintf("\0014\x1b[1;31m[%s] [%s @ %d] Use Default Clk [%ld]\n\x1b[m", "DRV_SCL_MODULE", __FUNCTION__, 0x13c, uVar1);
    }
    DrvSclOsSetFclk1(&m_stDrvSclPlatformDevice,uVar1);
}

void DrvSclModuleClkDeInit(void)
{
    DrvSclOsCloseFclk1(&m_stDrvSclPlatformDevice);
    DrvSclOsDeInitFclk1(&m_stDrvSclPlatformDevice);
}

void DrvSclModulePreSetClkRate(long unsigned int u32ClockRate)
{
    m_u32PreSetClkRate = u32ClockRate;
}

void DrvSclModulePreSetClkIdx(long int s32ClockIdx)
{
    m_s32PreSetClkIdx = s32ClockIdx;
}

void DrvSclModuleSetClk(long unsigned int u32Clock)
{
    DrvSclOsSetFclk1(&m_stDrvSclPlatformDevice, u32Clock);
}

long unsigned int DrvSclModuleGetClk(void)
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

static int _DrvSclModuleInit(void)
{
    unsigned int iRet = 0;

    SCL_DBG(gbDbgMessageLv[0], "[%s] [%s @ %d]\n", "DRV_SCL_MODULE", __FUNCTION__, 366);
    iRet = CamPlatformDriverRegister(&m_stSclPlatformDriver);
    if (!iRet)
    {
        SCL_DBG(gbDbgMessageLv[0], "[%s] CamPlatformDriverRegister() success\n", "DRV_SCL_MODULE");
    }
    else
    {
        SCL_ERR("[%s] [%s @ %d] CamPlatformDriverRegister() fail\n", "DRV_SCL_MODULE", __FUNCTION__, 377);
        CamPlatformDriverUnregister(&m_stSclPlatformDriver);
    }
    return iRet;
}

static void _DrvSclModuleExit(void)
{
    SCL_DBG(gbDbgMessageLv[0], "[%s] [%s @ %d]\n", "DRV_SCL_MODULE", __FUNCTION__, 386);
    CamPlatformDriverUnregister(&m_stSclPlatformDriver);
}

#ifndef MODULE
module_init(_DrvSclModuleInit);
module_exit(_DrvSclModuleExit);
#else
static initcall_t __initcall__DrvSclModuleInit6 __used __attribute__((__section__(".initcall6.init"))) = _DrvSclModuleInit;
static exitcall_t __exitcall__DrvSclModuleExit __used __attribute__((__section__(".exitcall.exit"))) = _DrvSclModuleExit;
#endif
