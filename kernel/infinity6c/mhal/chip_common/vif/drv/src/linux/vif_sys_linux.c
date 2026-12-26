#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/fs.h>
#include <linux/miscdevice.h>
#include <linux/platform_device.h>
#include <linux/interrupt.h>
#include <linux/uaccess.h>
#include <linux/vmalloc.h>
#include <linux/io.h>
#include <linux/of.h>
#include <linux/of_platform.h>
#include <linux/device.h>
#include "ms_msys.h"
#include "cam_sysfs.h"
#include "cam_os_wrapper.h"
#include "../../inc/vif_common.h"
#include "../../../hal/infinity6c/pub/vif_datatype.h"
#include "../../../hal/infinity6c/pub/hal_vif_reg.h"
#include "../../inc/drv_vif.h"
#include "../../../hal/infinity6c/pub/hal_vif.h"
#include "../../inc/drv_vif_isr.h"
#include "../../inc/drv_vif_frame_handler.h"
#include "../../pub/drv_isp_vif.h"

extern VifPadConfig_t g_astVifSnrPadMode[20];
extern DualSNR_PWMConfig_t g_asDualSnrPWMConfig[5];
extern u32 g_au32VifDaulSNRBindSelect[2];
extern u32 g_au32SnrGpioPuse[1];
void MHal_Vif_DrvProbe(void);
void MHal_Vif_DrvRemove(void);

struct DrvVifDevData_s
{
    u8 inited;
    u8 irq_ok;
    u8 misc_ok;
    int irq_vif[1];
};

static irqreturn_t _DrvVifIsr(int irq, void *priv);
void DrvVifVerify(const char *pCmdStr);
static inline int _VifOpen(struct inode *inode, struct file *fp);
static int _VifRelease(struct inode *inode, struct file *fp);
static ssize_t _VifFRead(struct file *fp, char *buf, size_t size, loff_t *ppos);
static ssize_t _VifFWrite(struct file *fp, const char *buf, size_t size, loff_t *ppos);
static long int _VifIoctl(struct file *fp, unsigned int cmd, long unsigned int arg);
static int _DrvVifInitCommon(struct platform_device *pdev);
static int _SstarVifProbe(struct platform_device *pdev);
s32 DrvVifInit(void);
static inline int _DrvVifDeinitCommon(struct platform_device *pdev);
static int _SstarVifRemove(struct platform_device *pdev);
s32 DrvVifDeinit(void);
static ssize_t _DrvVifIntsShow(struct device *dev, struct device_attribute *attr, char *buf);
static ssize_t _DrvvifInfoShow(struct device *dev, struct device_attribute *attr, char *buf);
static inline int _VifCreateAttrFile(struct device *dev);
static inline void _VifRemoveBinFile(struct device *dev);
int SstarVifInitDriver(void);
void SstarVifExitDriver(void);

static const struct of_device_id g_SstarVifOfMatch[] = {
    {.compatible = "sstar,vif"},
    {},
};

static struct platform_driver g_stSstarVifDriver = {
    .probe = _SstarVifProbe,
    .remove = _SstarVifRemove,
    .driver =
        {
            .name = "sstar,vif",
            .of_match_table = of_match_ptr(g_SstarVifOfMatch),
        },
};

struct miscdevice g_stVifDev;

struct device *g_pstSysFsDev[1];

struct file_operations g_stVifFOps = {
    .owner = THIS_MODULE,
    .read = _VifFRead,
    .write = _VifFWrite,
    .unlocked_ioctl = _VifIoctl,
    .open = _VifOpen,
    .release = _VifRelease,
};

struct DrvVifDevData_s g_stVifDevCtx;

CamOsSpinlock_t g_stSelSpinLock;

static irqreturn_t _DrvVifIsr(int irq, void *priv)
{
    int ch = 0;

    DrvVifItuTdmIsr(ch, NULL);

    return IRQ_HANDLED;
}

u32 g_u32VifPadMode;

void DrvVifVerify(const char *pCmdStr)
{
}

static inline int _VifOpen(struct inode *inode, struct file *fp)
{
    return 0;
}

static int _VifRelease(struct inode *inode, struct file *fp)
{
    return 0;
}

static ssize_t _VifFRead(struct file *fp, char *buf, size_t size, loff_t *ppos)
{
    return 0;
}

static ssize_t _VifFWrite(struct file *fp, const char *buf, size_t size, loff_t *ppos)
{
    char cmd[32];
    char *pcKBuf;

    pcKBuf = vzalloc(size + 1);
    if (!pcKBuf)
    {
        return -ENOMEM;
    }

    if (copy_from_user(pcKBuf, buf, size) == 0)
    {
        sscanf(pcKBuf, "%31s", cmd);
    }

    vfree(pcKBuf);

    return size;
}

static long int _VifIoctl(struct file *fp, unsigned int cmd, long unsigned int arg)
{
    return 0;
}

static dev_t g_stDevNo[1];

static dev_t g_dev[1];

static int _DrvVifInitCommon(struct platform_device *pdev)
{
    int proval = 0;
    int ch;
    static u8 inited = 0;
    void *pHandle;
    u32 nHandleID, nPadModeID, nPWMConfigID;
    char acBufName[32];
    u32 nSnrCnt;
    u32 nGPIOCnt;
    u8 u8CoreCnt;

    if (g_stVifDevCtx.inited)
    {
        return 0;
    }

    DrvVifResetIntStats();

    for (nHandleID = 0; nHandleID < E_VIF_HANDLE_ID_MAX; nHandleID++)
    {
        if (HalVifGetHandleBasePa(nHandleID))
        {
            pHandle = ioremap(HalVifGetHandleBasePa(nHandleID), HalVifGetHandleSize(nHandleID));
            if (pHandle)
            {
                HalVifSetHandle(nHandleID, (uintptr_t)pHandle);
            }
        }
    }

    if (!inited)
    {
        DrvVifDev2SnrPadCtxInit();
    }

    DrvVifSetChnBaseAddr();

    for (nPadModeID = 0; nPadModeID < 20; nPadModeID++)
    {
        if (CamofPropertyReadU32(pdev->dev.of_node, g_astVifSnrPadMode[nPadModeID].nPadConfigName, &proval) == 0)
        {
            HalVifSetVifSnrPadMode(nPadModeID, proval);
        }
    }

    for (nSnrCnt = 0; nSnrCnt < 3; nSnrCnt++)
    {
        sprintf(acBufName, "vif_sr%d_mclk_37p125", nSnrCnt);
        if (CamofPropertyReadU32(pdev->dev.of_node, acBufName, &proval) == 0)
        {
            HalVifSetMclkSupport(nSnrCnt, 37125, proval);
        }
    }

    for (nGPIOCnt = 0; nGPIOCnt < 1; nGPIOCnt++)
    {
        sprintf(acBufName, "vif_sr_gpio_puse_%d", nGPIOCnt);
        if (CamofPropertyReadU32(pdev->dev.of_node, acBufName, &proval) == 0)
        {
            g_au32SnrGpioPuse[nGPIOCnt] = proval;
        }
    }

    for (u8CoreCnt = 0; u8CoreCnt < 1; u8CoreCnt++)
    {
        g_stVifDevCtx.irq_vif[u8CoreCnt] = CamIrqOfParseAndMap(pdev->dev.of_node, u8CoreCnt);
    }

    CamOfPropertyReadU32Array(pdev->dev.of_node, "vif_ds_rt_snr_pad", g_au32VifDaulSNRBindSelect,
                              ARRAY_SIZE(g_au32VifDaulSNRBindSelect));

    for (nPWMConfigID = 0; nPWMConfigID < E_VIF_DUAL_SNR_RT_MAX; nPWMConfigID++)
    {
        if (CamofPropertyReadU32(pdev->dev.of_node, g_asDualSnrPWMConfig[nPWMConfigID].nDualSNR_PWMName, &proval) == 0)
        {
            g_asDualSnrPWMConfig[nPWMConfigID].nDualSNR_PWMConfig = proval;
        }
    }

    g_stVifDevCtx.irq_ok = request_irq(g_stVifDevCtx.irq_vif[0], _DrvVifIsr, 0, "vif0 interrupt", &g_stVifDevCtx) == 0;
    if (!g_stVifDevCtx.irq_ok)
    {
        CamOsPrintf("[VIF] request irq %d fail\n", g_stVifDevCtx.irq_vif[0]);
    }

    g_stVifDev.minor = MISC_DYNAMIC_MINOR;
    g_stVifDev.name = "vif";
    g_stVifDev.fops = &g_stVifFOps;
    g_stVifDev.parent = &pdev->dev;
    g_stVifDevCtx.misc_ok = misc_register(&g_stVifDev) == 0;
    if (!g_stVifDevCtx.misc_ok)
    {
        CamOsPrintf("[VIF] misc register fail\n");
    }

    for (u8CoreCnt = 0; u8CoreCnt < 1; u8CoreCnt++)
    {
        char DevName[16];
        uintptr_t pCoreCnt = u8CoreCnt;

        sprintf(DevName, "vif%d", u8CoreCnt);
        if (alloc_chrdev_region(&g_stDevNo[u8CoreCnt], 0, 1, DevName) == 0)
        {
            s32 s32Major = MAJOR(g_stDevNo[u8CoreCnt]);

            g_dev[u8CoreCnt] = MKDEV(s32Major, 0);
            g_pstSysFsDev[u8CoreCnt] = CamDeviceCreate(msys_get_sysfs_class(), NULL, g_dev[u8CoreCnt], (void *)pCoreCnt, "%s", DevName);
            if (IS_ERR(g_pstSysFsDev[u8CoreCnt]))
            {
                CamOsPrintf("[VIF] create %s fail\n", DevName);
                g_pstSysFsDev[u8CoreCnt] = NULL;
            }
        }

        _VifCreateAttrFile(g_pstSysFsDev[u8CoreCnt]);
    }

    DrvVifFrameHandlerInit();
    DrvVifSetDefaultIntsMask();
    DrvVifCtxInit();
    DrvVifIspOpen();
    DrvVifSharedInputMaskInit();

    for (ch = 0; ch < 12; ch++)
    {
        DrvVifInputMask(ch, 1, E_VIF_INPUT_MASK_CLIENT_MI);
        DrvVifIspAfifoClkEnable(DrvVifIspGetHandle(), ch, 1);
    }

    inited = 1;
    g_stVifDevCtx.inited = 1;

    return 0;
}

static int _SstarVifProbe(struct platform_device *pdev)
{
    int ret;

    ret = _DrvVifInitCommon(pdev);
    MHal_Vif_DrvProbe();

    return ret;
}

s32 DrvVifInit(void)
{
    int ret;
    struct device_node *pstDevNode;
    struct platform_device *pdev;

    pstDevNode = of_find_compatible_node(NULL, NULL, "sstar,vif");
    if (!pstDevNode)
    {
        return -ENODEV;
    }

    pdev = of_find_device_by_node(pstDevNode);
    if (!pdev)
    {
        return -ENODEV;
    }

    ret = _DrvVifInitCommon(pdev);
    MHal_Vif_DrvProbe();
    if (ret)
    {
        ret = -1;
    }

    CamOsSpinInit(&g_stSelSpinLock);
    printk("g_stSelSpinLock init.\n");

    return ret;
}
EXPORT_SYMBOL(DrvVifInit);

static inline int _DrvVifDeinitCommon(struct platform_device *pdev)
{
    u32 nHandleID;
    u32 i;
    u8 u8CoreCnt;

    for (nHandleID = 0; nHandleID < E_VIF_HANDLE_ID_MAX; nHandleID++)
    {
        if (HalVifGetHandle(nHandleID))
        {
            iounmap((void *)HalVifGetHandle(nHandleID));
        }
    }

    for (i = 0; i < 1 && g_stVifDevCtx.irq_ok; i++)
    {
        free_irq(g_stVifDevCtx.irq_vif[i], &g_stVifDevCtx);
    }

    for (u8CoreCnt = 0; u8CoreCnt < 1; u8CoreCnt++)
    {
        _VifRemoveBinFile(g_pstSysFsDev[u8CoreCnt]);
    }

    if (g_stVifDevCtx.misc_ok)
    {
        misc_deregister(&g_stVifDev);
    }

    for (u8CoreCnt = 0; u8CoreCnt < 1; u8CoreCnt++)
    {
        CamDeviceDestroy(msys_get_sysfs_class(), g_dev[u8CoreCnt]);
        unregister_chrdev_region(g_stDevNo[u8CoreCnt], 1);
    }

    DrvVifIspClose(DrvVifIspGetHandle());
    DrvVifSharedInputMaskRelease();
    g_stVifDevCtx.inited = 0;

    return 0;
}

static int _SstarVifRemove(struct platform_device *pdev)
{
    int ret;

    ret = _DrvVifDeinitCommon(pdev);
    MHal_Vif_DrvRemove();

    return ret;
}

s32 DrvVifDeinit(void)
{
    int ret;
    struct device_node *pstDevNode;
    struct platform_device *pdev;

    pstDevNode = of_find_compatible_node(NULL, NULL, "sstar,vif");
    if (!pstDevNode)
    {
        return -ENODEV;
    }

    pdev = of_find_device_by_node(pstDevNode);
    if (!pdev)
    {
        return -ENODEV;
    }

    ret = _DrvVifDeinitCommon(pdev);
    if (ret)
    {
        ret = -1;
    }

    CamOsSpinDeinit(&g_stSelSpinLock);
    MHal_Vif_DrvRemove();

    return ret;
}
EXPORT_SYMBOL(DrvVifDeinit);

static ssize_t _DrvVifIntsShow(struct device *dev, struct device_attribute *attr, char *buf)
{
    u32 u32DevId;
    char *str = buf;
    char *end = buf + PAGE_SIZE;
    u64 u64CoreId = (uintptr_t)dev_get_drvdata(dev);

    for (u32DevId = u64CoreId * 12; u32DevId < (u64CoreId + 1) * 12; u32DevId++)
    {
        if (DrvVifGetPhyChnStatus(u32DevId))
        {
            str += scnprintf(str, end - str, "== VIF DEV-%d ==\n", u32DevId);
            str += DrvVifIntShow(u32DevId, str, end - str);
            str += CamOsSnprintf(str, end - str, "\n");
        }
    }

    return (str - buf);
}

DEVICE_ATTR(vif_ints, 0444, _DrvVifIntsShow, NULL);

static ssize_t _DrvvifInfoShow(struct device *dev, struct device_attribute *attr, char *buf)
{
    u32 u32DevId;
    char *str = buf;
    char *end = buf + PAGE_SIZE;
    u64 u64CoreId = (uintptr_t)dev_get_drvdata(dev);

    for (u32DevId = u64CoreId * 12; u32DevId < (u64CoreId + 1) * 12; u32DevId++)
    {
        if (DrvVifGetPhyChnStatus(u32DevId))
        {
            str += scnprintf(str, end - str, "== VIF DEV-%d ==\n", u32DevId);
            str += DrvVifShowInfo(u32DevId, str, end - str);
            str += HalVifShowInfo(u32DevId, str, end - str);
            str += CamOsSnprintf(str, end - str, "\n");
        }
    }

    return (str - buf);
}

DEVICE_ATTR(vif_info, 0444, _DrvvifInfoShow, NULL);

static inline int _VifCreateAttrFile(struct device *dev)
{
    int error = 0;

    if (dev)
    {
        error = CamDeviceCreateFile(dev, &dev_attr_vif_ints);
        error = CamDeviceCreateFile(dev, &dev_attr_vif_info);
    }

    return error;
}

static inline void _VifRemoveBinFile(struct device *dev)
{
    CamDeviceRemoveFile(dev, &dev_attr_vif_ints);
    CamDeviceRemoveFile(dev, &dev_attr_vif_info);
}

int __init SstarVifInitDriver(void)
{
    return CamPlatformDriverRegister(&g_stSstarVifDriver);
}

void __exit SstarVifExitDriver(void)
{
    CamPlatformDriverUnregister(&g_stSstarVifDriver);
}
