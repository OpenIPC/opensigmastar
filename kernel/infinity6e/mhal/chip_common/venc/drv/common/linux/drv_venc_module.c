#include <linux/module.h>
#include <linux/interrupt.h>
#include <linux/of.h>
#include <linux/clk.h>
#include <linux/err.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <linux/string.h>
#include "../inc/drv_venc_module.h"
#include "../inc/drv_codec_module.h"
#include "../../pub/mhal_venc.h"
#include "cam_os_wrapper.h"
#include "../../../hal/i6e/fwVPU_if.h"
#include "../inc/drv_venc_sys.h"
#include "../../../hal/i6e/common/inc/mhve_def.h"
#include "../../sstar_v2/vdi/vdi.h"
#include "../../sstar_v2/vpuapi/vpuapi.h"
#include "../../../hal/i6e/mhve_ios.h"
#include "../../sstar_v2/inc/drv_venc_wrapper.h"
#include "../inc/drv_venc_clk.h"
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

static int venc_open(struct inode *inode, struct file *file);
static int venc_release(struct inode *inode, struct file *file);
static long int venc_ioctl(struct file *file, unsigned int cmd, long unsigned int arg);
int venc_probe(struct platform_device *pdev);
int venc_remove(struct platform_device *pdev);
int venc_dev_init(void *dev, int mhe);
int venc_dev_deinit(void *dev);

static const ven_tag_e ven_log_tag = VEN_LOG_TAG_SYS;

unsigned int g_venc_clock = CODEC_CLKGEN_384MHZ;
unsigned int g_venc_clock_2ndpu = 0x1312D000;


unsigned int g_hw_uart_enable = 0;
unsigned int g_mheMinqpScaling = 0;
unsigned int g_mfeMinqpScaling = 0;
bool g_disable_mhe;

static struct file_operations venc_ops = {NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, venc_ioctl, NULL, NULL, venc_open, NULL, venc_release};
uint8 g_disable_mfe = 0;
extern struct file_operations venc_ops;

static int venc_open(struct inode *inode, struct file *file)
{
    if (-1 < ven_log_filters[2].log_level)
    {
        CamOsPrintf("[ven-e][%s] venc_open not support please enable MACRO MHAL_VENC_UT_ENABLE in sdk/mhal/chip_common/venc/config.mk  or venc/Makefile\n" ,ven_log_filters[2].tag_str);
    }
    return -0xe;
}

static int venc_release(struct inode *inode, struct file *file)
{
    if (-1 < ven_log_filters[2].log_level)
    {
        CamOsPrintf("[ven-e][%s] venc_release not support please enable MACRO MHAL_VENC_UT_ENABLE in sdk/mhal/chip_common/venc/config.mk or venc/Makefile\n" ,ven_log_filters[2].tag_str);
    }
    return -0xe;
}

static long int venc_ioctl(struct file *file, unsigned int cmd, long unsigned int arg)
{
    if (-1 < ven_log_filters[2].log_level)
    {
        CamOsPrintf("[ven-e][%s] venc_ioctl not support please enable MACRO MHAL_VENC_UT_ENABLE in sdk/mhal/chip_common/venc/config.mk or venc/Makefile\n" ,ven_log_filters[2].tag_str);
    }
    return -0xe;
}

int venc_probe(struct platform_device *pdev)
{
    int iVar1;
    MhalVencDev *pMVar2;
    struct venc_device *dev;
    u8 *puVar3;
    int iVar5;
    int *piVar6;
    struct clk *pcVar7;
    struct device *pdVar8;
    void **ppvVar9;
    int iVar10;
    struct clk **ppcVar11;
    int local_2c;

    iVar10 = 0;
    local_2c = 0;
    g_disable_mhe = (*(volatile u16 *)0xfd203148 >> 7) & 1;
    g_disable_mfe = (*(volatile u16 *)0xfd203148 >> 7) & 1;
    iVar1 = of_device_is_available((pdev->dev).of_node);
    if (iVar1 == 0)
    {
        CamOsPrintf("\0013venc hardware device is unavailable\n");
        return -0x13;
    }
    pMVar2 = MHAL_VENC_Get_GDev();
    if (pMVar2 == NULL)
    {
        CamOsPrintf("\0013%s:%d g_mhal_dev is null.\n", __FUNCTION__, 0x2ac);
    }
    else
    {
        dev = (struct venc_device *)CamDevmKmalloc((&pdev->dev),0x188,0x24080c0);
        if (dev != NULL)
        {
            memset(dev,0,0x188);
            (pdev->dev).driver_data = dev;
            cdev_init((&dev->char_dev),&venc_ops);
            (dev->char_dev).kobj.parent = &(pdev->dev).kobj;
            (dev->char_dev).owner = NULL;
            iVar1 = alloc_chrdev_region(&local_2c,0,0x11,"venc");
            if (iVar1 < 0)
            {
                puVar3 = "\0013venc device alloc chrdev region failed\n";
            LAB_0005dffa:
                CamOsPrintf(puVar3);
            }
            else
            {
                iVar1 = cdev_add((&dev->char_dev),local_2c,1);
                if (iVar1 < 0)
                {
                    puVar3 = "\0013venc device add chrdev failed\n";
                    goto LAB_0005dffa;
                }
                pdVar8 = (struct device *)CamDeviceCreate(msys_get_sysfs_class(),(&pdev->dev),local_2c,0,"venc");
                dev->dev = pdVar8;
                if (pdVar8 == NULL)
                {
                    puVar3 = "\0013venc device get sysfs class failed\n";
                    goto LAB_0005dffa;
                }
                iVar5 = CamPlatformGetIrqByname(pdev,"mhe-irq");
                dev->mhe_irq = iVar5;
                if (-1 < iVar5)
                {
                    ppvVar9 = (dev->reg_banks).base;
                    while (piVar6 = (int *)CamPlatformGetResource(pdev,0x200,iVar10), piVar6 != NULL)
                    {
                        iVar10 = iVar10 + 1;
                        *ppvVar9 = (void *)*piVar6;
                        ppvVar9[6] = (void *)((piVar6[1] + 1) - *piVar6);
                        ppvVar9 = ppvVar9 + 1;
                    }
                    ppcVar11 = dev->clocks;
                    for (iVar1 = 0; iVar1 < 0x10; iVar1++)
                    {
                        pcVar7 = (struct clk *)of_clk_get((pdev->dev).of_node,iVar1);
                        if ((struct clk *)0xfffff000 < pcVar7)
                            break;
                        *ppcVar11 = pcVar7;
                        ppcVar11 = ppcVar11 + 1;
                    }
                    dev->venpll_support = 1;
                    dev->clk_rate = 0;
                    dev->clk_max = 480000000;
                    dev->clk_2ndpu_max = 384000000;
                    pMVar2->venc_dev = dev;
                    venc_sys_init(dev,"ven");
                    CamOsMutexInit(&dev->mutex);
                    CamOsTsemInit(&dev->sema,0);
                    CamOsTsemInit(&dev->tGetBitsSem,1);
                    CamOsAtomicSet(&dev->tPendingFrmCnt,0);
                    CamOsPrintf("\0016%s:%d venc driver is probed.\n", __FUNCTION__, 0x350);
                    return 0;
                }
                iVar1 = -0x16;
                CamOsPrintf("\0013venc device get source irq failed. mhe_irq:%d\n", iVar5);
            }
            pdVar8 = dev->dev;
            if (pdVar8 != NULL)
                CamDeviceDestroy(pdVar8->class,pdVar8->devt);
            cdev_del((&dev->char_dev));
            if (local_2c != 0)
                unregister_chrdev_region(local_2c,0x11);
            venc_clock_deinit(dev);
            CamDevmKfree((&pdev->dev),dev);
            CamOsPrintf("\0013venc driver probe failed\n");
            return iVar1;
        }
        CamOsPrintf("\0013alloc mem for venc device failed\n");
    }
    iVar1 = -0xc;
    CamOsPrintf("\0013venc driver probe failed\n");
    return iVar1;
}

int venc_remove(struct platform_device *pdev)
{
    struct clk *p0_00;
    struct venc_device *dev;
    struct clk **ppcVar2;
    struct clk **ppcVar3;

    dev = (pdev->dev).driver_data;
    if (dev != NULL)
    {
        if (dev->dev != NULL)
        {
            CamDeviceDestroy(dev->dev->class,dev->dev->devt);
            if (dev->dev->devt != 0)
                unregister_chrdev_region(dev->dev->devt,0x11);
        }
        cdev_del(&dev->char_dev);
        venc_clock_deinit(dev);
        ppcVar2 = dev->clocks;
        do
        {
            ppcVar3 = ppcVar2 + 1;
            p0_00 = *ppcVar2;
            if ((struct clk *)0xfffff000 < p0_00)
                break;
            if (p0_00 == NULL)
                break;
            clk_put(p0_00);
            ppcVar2 = ppcVar3;
        } while ((struct clk **)&dev->inst_cnt != ppcVar3);
        venc_sys_deinit(dev,"ven");
        CamOsMutexDestroy(&dev->mutex);
        CamOsTsemDeinit(&dev->sema);
        CamOsTsemDeinit(&dev->tGetBitsSem);
        MHAL_VENC_Release_GDev();
        CamDevmKfree(&pdev->dev,dev);
    }
    CamOsPrintf("\0016%s:%d venc driver is removed.\n", __FUNCTION__, 0x391);
    return 0;
}

int venc_dev_init(void *dev, int mhe)
{
    struct venc_device *dev_00;

    if (dev != NULL)
    {
        dev_00 = *(struct venc_device **)((int)dev + 0x4c);
        if ((venc_clock_init(E_VENC_CLK_TYPE_HW,dev_00,g_venc_clock) != 0) && (0 < ven_log_filters[2].log_level))
            CamOsPrintf("[ven-w][%s] venc device clock init failed\n", ven_log_filters[2].tag_str);
        if (((dev_00 != NULL) && (dev_00->venpll_support != 0)) && venc_clock_check_valid(g_venc_clock,g_venc_clock_2ndpu) == 0)
        {
            if (-1 < ven_log_filters[2].log_level)
            {
                dev = (void *)0x1312d000;
                CamOsPrintf("[ven-e][%s] both vce:%d and vcpu:%d clk are venpll but with different value, force vcpu to default:%d\n", ven_log_filters[2].tag_str, g_venc_clock, g_venc_clock_2ndpu, 320000000);
            }
            g_venc_clock_2ndpu = 320000000;
        }
        if ((venc_clock_init(E_VENC_CLK_TYPE_2NDPU,dev_00,g_venc_clock_2ndpu) != 0) && (0 < ven_log_filters[2].log_level))
            CamOsPrintf("[ven-w][%s] venc device clock_2ndPU init failed\n", ven_log_filters[2].tag_str);
        if (dev_00->clk_enabled == 0)
            venc_clock_on(dev_00,1);
    }
    else if (-1 < ven_log_filters[2].log_level)
        CamOsPrintf("[ven-e][%s] venc_dev_init with NULL ptr\n", ven_log_filters[2].tag_str);
    return 0;
}

extern void ramlog_release_mem(void);

int venc_dev_deinit(void *dev)
{
    venc_clock_deinit(*(struct venc_device **)((int)dev + 0x4c));
    ramlog_release_mem();
    return 0;
}

