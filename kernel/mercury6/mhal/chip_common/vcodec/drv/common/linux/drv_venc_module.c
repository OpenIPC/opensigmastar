#include "../inc/drv_venc_module.h"
#include "cam_os_wrapper.h"
#include "../../../hal/m6/mhve_ios.h"
#include "../inc/drv_venc_sys.h"
#include "../../../hal/m6/common/inc/mhve_def.h"
#include "../../../hal/m6/fwVPU_if.h"
#include "../../sstar_v2/inc/drv_codec40_common.h"
#include "../inc/drv_vcodec_common.h"
#include "../inc/drv_venc_clk.h"
#include "../inc/drv_codec_module.h"
#include <linux/module.h>
#include <linux/interrupt.h>
#include <linux/of.h>
#include <linux/clk.h>
#include <linux/err.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <linux/string.h>
#include "cam_sysfs.h"
#include "ms_msys.h"

#define VEN_LOG_LEVEL ven_log_filters[ven_log_tag].log_level
#define VEN_LOG_TAG   ven_log_filters[ven_log_tag].tag_str

#define VEN_ERR(fmt, args...)                                     \
    do                                                            \
    {                                                             \
        if (VEN_LOG_LEVEL >= 0)                                   \
            CamOsPrintf("[ven-e][%s] " fmt, VEN_LOG_TAG, ##args); \
    } while (0)

#define VEN_WRN(fmt, args...)                                     \
    do                                                            \
    {                                                             \
        if (VEN_LOG_LEVEL > 0)                                    \
            CamOsPrintf("[ven-w][%s] " fmt, VEN_LOG_TAG, ##args); \
    } while (0)

#define VENC_CLOCK_NUM 16

static irqreturn_t codec_isr(int irq, void *priv);
int venc_probe(struct platform_device *pdev);
int venc_remove(struct platform_device *pdev);
int venc_dev_init(void *dev, int mhe);
int venc_dev_deinit(void *dev);
inline int32 drv_codec_init(void);
int32 drv_codec_deinit(void);

static const ven_tag_e ven_log_tag = VEN_LOG_TAG_SYS;

unsigned int g_venc_clock = CODEC_CLKGEN_384MHZ;
unsigned int g_venc_clock_2ndpu = CODEC_CLKGEN_384MHZ;

unsigned int g_venc_clock_axi = CODEC_CLKGEN_384MHZ;

unsigned int g_hw_uart_enable = 0;
unsigned int g_mheMinqpScaling = 0;
unsigned int g_mfeMinqpScaling = 0;
uint8 g_disable_mhe = 0;
uint8 g_disable_mfe = 0;
extern struct file_operations venc_ops;

static irqreturn_t codec_isr(int irq, void *priv)
{
    if (codec_isr_process(irq, priv) < 0)
        return IRQ_NONE;

    return IRQ_HANDLED;
}

int venc_probe(struct platform_device *pdev)
{
    struct venc_device *venc_dev;
    dev_t devt = 0;
    int err;
    struct MhalCodecDev_t *g_mhal_dev;
    struct MhalCodecDev_t *g_mhal_dec_dev;

    g_disable_mhe = Get_Mhe_Disable();
    g_disable_mfe = Get_Mfe_Disable();

    if (!of_device_is_available(pdev->dev.of_node))
    {
        CamOsPrintf(KERN_ERR "venc hardware device is unavailable\n");
        return -ENODEV;
    }

    {
        int idx;
        struct resource *regs;

        g_mhal_dev = MHAL_VENC_Alloc_GDev();
        if (g_mhal_dev == NULL)
        {
            CamOsPrintf(KERN_ERR "%s:%d g_mhal_dev is null.\n", __FUNCTION__, 93);
            err = -ENOMEM;
            goto _probe_fail;
        }

        g_mhal_dev->u8SpecCheckNeed = _DrvVencCheckSpecDisable();

        g_mhal_dec_dev = MHAL_VDEC_Alloc_GDev();
        if (g_mhal_dec_dev == NULL)
        {
            CamOsPrintf(KERN_ERR "%s:%d g_mhal_dec_dev is null.\n", __FUNCTION__, 101);
            err = -ENOMEM;
            goto _probe_fail;
        }

        venc_dev = CamDevmKmalloc(&pdev->dev, sizeof(struct venc_device), GFP_KERNEL | __GFP_ZERO);
        if (venc_dev == NULL)
        {
            CamOsPrintf(KERN_ERR "alloc mem for venc device failed\n");
            err = -ENOMEM;
            goto _probe_fail;
        }

        memset(venc_dev, 0, sizeof(struct venc_device));

        platform_set_drvdata(pdev, venc_dev);
        cdev_init(&venc_dev->char_dev, &venc_ops);
        venc_dev->char_dev.owner = THIS_MODULE;
        venc_dev->char_dev.kobj.parent = &pdev->dev.kobj;

        err = alloc_chrdev_region(&devt, 0, 33, "venc");
        if (err < 0)
        {
            CamOsPrintf(KERN_ERR "venc device alloc chrdev region failed\n");
            goto _dev_fail;
        }

        err = cdev_add(&venc_dev->char_dev, devt, 1);
        if (err < 0)
        {
            CamOsPrintf(KERN_ERR "venc device add chrdev failed\n");
            goto _dev_fail;
        }

        venc_dev->dev = CamDeviceCreate(msys_get_sysfs_class(), &pdev->dev, devt, NULL, "venc");
        if (venc_dev->dev == NULL)
        {
            CamOsPrintf(KERN_ERR "venc device get sysfs class failed\n");
            goto _dev_fail;
        }

        venc_dev->mhe_irq = CamPlatformGetIrqByname(pdev, "mhe-irq");
        if (venc_dev->mhe_irq < 0)
        {
            CamOsPrintf(KERN_ERR "venc device get source irq failed. mhe_irq:%d\n", venc_dev->mhe_irq);
            err = -EINVAL;
            goto _dev_fail;
        }

        if (0 != request_irq(venc_dev->mhe_irq, codec_isr, 0, "codec_isr", venc_dev))
        {
            CamOsPrintf(KERN_ERR "func:%s line:%d request_irq FAIL mhe_irq:%d\n", __FUNCTION__, 144, venc_dev->mhe_irq);
            goto _dev_fail;
        }

        idx = 0;
        while (1)
        {
            regs = CamPlatformGetResource(pdev, IORESOURCE_MEM, idx);
            if (regs == NULL)
                break;
            venc_dev->reg_banks.base[idx] = (void *)(unsigned long)regs->start;
            venc_dev->reg_banks.size[idx] = regs->end + 1 - regs->start;
            idx++;
        }

        for (idx = 0; idx < VENC_CLOCK_NUM; idx++)
        {
            struct clk *clock = of_clk_get(pdev->dev.of_node, idx);

            if (IS_ERR(clock))
                break;
            venc_dev->clocks[idx] = clock;
        }

        vcodec_init_device(venc_dev);

        g_mhal_dev->venc_dev = venc_dev;

        g_mhal_dec_dev->venc_dev = venc_dev;

        venc_sys_init(venc_dev, "ven");
        CamOsMutexInit(&venc_dev->mutex);
        CamOsTsemInit(&venc_dev->sema, 0);
        CamOsTsemInit(&venc_dev->tGetBitsSem, 1);
        CamOsAtomicSet(&venc_dev->tPendingFrmCnt, 0);
        CamOsAtomicSet(&venc_dev->tPreReset, 0);
        CamOsAtomicSet(&venc_dev->tIsrHandling, 0);
    }

    codec_attr_parameters_init();
    CamOsPrintf(KERN_INFO "%s:%d vcodec prob sucess.\n", __FUNCTION__, 189);
    return 0;

_dev_fail:
    if (venc_dev->dev)
        CamDeviceDestroy(venc_dev->dev->class, venc_dev->dev->devt);
    cdev_del(&venc_dev->char_dev);
    if (devt)
        unregister_chrdev_region(devt, 33);
    venc_clock_deinit(venc_dev);
    CamDevmKfree(&pdev->dev, venc_dev);
_probe_fail:
    CamOsPrintf(KERN_ERR "venc driver probe failed\n");
    return err;
}

int venc_remove(struct platform_device *pdev)
{
    struct venc_device *venc_dev = platform_get_drvdata(pdev);
    int idx;

    if (venc_dev)
    {
        if (venc_dev->dev)
        {
            CamDeviceDestroy(venc_dev->dev->class, venc_dev->dev->devt);
            if (venc_dev->dev->devt)
                unregister_chrdev_region(venc_dev->dev->devt, 33);
        }

        cdev_del(&venc_dev->char_dev);
        venc_clock_deinit(venc_dev);

        for (idx = 0; idx < VENC_CLOCK_NUM; idx++)
        {
            struct clk *clock = venc_dev->clocks[idx];

            if (IS_ERR(clock) || clock == NULL)
                break;
            clk_put(clock);
        }

        if (venc_dev->mhe_irq)
        {
            free_irq(venc_dev->mhe_irq, venc_dev);
            venc_dev->mhe_irq = 0;
        }

        venc_sys_deinit(venc_dev, "ven");
        CamOsMutexDestroy(&venc_dev->mutex);
        CamOsTsemDeinit(&venc_dev->sema);
        CamOsTsemDeinit(&venc_dev->tGetBitsSem);

        MHAL_VENC_Release_GDev();

        MHAL_VDEC_Release_GDev();

        codec_attr_parameters_deinit();
        CamDevmKfree(&pdev->dev, venc_dev);
    }

    CamOsPrintf(KERN_INFO "%s:%d venc driver is removed.\n", __FUNCTION__, 256);

    return 0;
}

int venc_dev_init(void *dev, int mhe)
{
    struct venc_device *venc_dev;
    MhalCodecDev *venc_global_dev = (MhalCodecDev *)dev;

    if (venc_global_dev == NULL)
    {
        VEN_ERR("venc_dev_init with NULL ptr\n");
        return 0;
    }

    venc_dev = venc_global_dev->venc_dev;
    if (venc_dev == NULL)
    {
        VEN_ERR("venc_dev_init with NULL ptr\n");
        return 0;
    }

    if (venc_clock_init(E_VENC_CLK_TYPE_HW, venc_dev, g_venc_clock))
        VEN_WRN("venc device clock init failed\n");

    if (venc_dev && venc_dev->venpll_support && !venc_clock_check_valid(g_venc_clock, g_venc_clock_2ndpu))
    {
        VEN_ERR("both vce:%d and vcpu:%d clk are venpll but with different value, force vcpu to default:%d\n",
                g_venc_clock, g_venc_clock_2ndpu, CODEC_CLKGEN_384MHZ);
        g_venc_clock_2ndpu = CODEC_CLKGEN_384MHZ;
    }

    if (venc_clock_init(E_VENC_CLK_TYPE_2NDPU, venc_dev, g_venc_clock_2ndpu))
        VEN_WRN("venc device clock_2ndPU init failed\n");

    if (venc_dev && venc_dev->venpll_support
        && (!venc_clock_check_valid(g_venc_clock, g_venc_clock_axi)
            || !venc_clock_check_valid(g_venc_clock_2ndpu, g_venc_clock_axi)))
    {
        VEN_ERR("(vce:%d or vcpu:%d) is different venpll clk from axi:%d, force axi to default:%d\n", g_venc_clock,
                g_venc_clock_2ndpu, g_venc_clock_axi, CODEC_CLKGEN_384MHZ);
        g_venc_clock_axi = CODEC_CLKGEN_384MHZ;
    }

    if (venc_clock_init(E_VENC_CLK_TYPE_AXI, venc_dev, g_venc_clock_axi))
        VEN_WRN("venc device clock_AXI init failed\n");

    if (!venc_dev->clk_enabled)
        venc_clock_on(venc_dev, 1);

    return 0;
}

extern void ramlog_release_mem(void);

int venc_dev_deinit(void *dev)
{
    MhalCodecDev *mdev = (MhalCodecDev *)dev;

    venc_clock_deinit(mdev->venc_dev);
    ramlog_release_mem();

    return 0;
}

inline int32 drv_codec_init(void)
{
    return -1;
}

int32 drv_codec_deinit(void)
{
    return -1;
}
