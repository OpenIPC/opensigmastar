#include <linux/module.h>
#include <linux/interrupt.h>
#include <linux/of.h>
#include <linux/clk.h>
#include <linux/err.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <linux/string.h>
#include "../inc/drv_codec_module.h"
#include "../../pub/mhal_venc.h"
#include "cam_os_wrapper.h"
#include "../../../hal/i6b0/fwVPU_if.h"
#include "../../../hal/i6b0/common/inc/mhve_def.h"
#include "../../sstar_v2/vdi/vdi.h"
#include "../../sstar_v2/vpuapi/vpuapi.h"
#include "../../../hal/i6b0/mhve_ios.h"
#include "../../sstar_v2/inc/drv_venc_wrapper.h"
#include "../inc/drv_venc_module.h"
#include "../inc/drv_venc_clk.h"
#include "../inc/drv_venc_sys.h"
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

static inline int venc_open(struct inode *inode, struct file *file);
static inline int venc_release(struct inode *inode, struct file *file);
static inline long int venc_ioctl(struct file *file, unsigned int cmd, long unsigned int arg);
int venc_probe(struct platform_device *pdev);
int venc_remove(struct platform_device *pdev);
int venc_dev_init(void *dev, int mhe);
int venc_dev_deinit(void *dev);

static const ven_tag_e ven_log_tag = VEN_LOG_TAG_SYS;

unsigned int g_venc_clock = 0x112A8800;
unsigned int g_venc_clock_2ndpu = 0x112A8800;

unsigned int g_hw_uart_enable;
unsigned int g_mheMinqpScaling;
unsigned int g_mfeMinqpScaling;
bool g_disable_mhe;

static struct file_operations venc_ops = {NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, venc_ioctl, NULL, NULL, venc_open, NULL, venc_release};
extern struct file_operations venc_ops;

static inline int venc_open(struct inode *inode, struct file *file)
{
    if (-1 < ven_log_filters[2].log_level)
    {
        CamOsPrintf("[ven-e][%s] venc_open not support please enable MACRO MHAL_VENC_UT_ENABLE in sdk/mhal/chip_common/venc/config.mk  or venc/Makefile\n" ,ven_log_filters[2].tag_str);
    }
    return -0xe;
}

static inline int venc_release(struct inode *inode, struct file *file)
{
    if (-1 < ven_log_filters[2].log_level)
    {
        CamOsPrintf("[ven-e][%s] venc_release not support please enable MACRO MHAL_VENC_UT_ENABLE in sdk/mhal/chip_common/venc/config.mk or venc/Makefile\n" ,ven_log_filters[2].tag_str);
    }
    return -0xe;
}

static inline long int venc_ioctl(struct file *file, unsigned int cmd, long unsigned int arg)
{
    if (-1 < ven_log_filters[2].log_level)
    {
        CamOsPrintf("[ven-e][%s] venc_ioctl not support please enable MACRO MHAL_VENC_UT_ENABLE in sdk/mhal/chip_common/venc/config.mk or venc/Makefile\n" ,ven_log_filters[2].tag_str);
    }
    return -0xe;
}

int venc_probe(struct platform_device *pdev)
{
    u8 uVar1;
    struct MhalVencDev_t *pMVar2;
    struct venc_device *dev;
    char *a0;
    u32 uVar3;
    u32 a1;
    int *piVar4;
    void *pvVar5;
    struct device *pdVar6;
    mhve_reg *pmVar7;
    u32 uVar8;
    u32 uVar9;
    u32 *puVar10;
    struct device *p0;
    struct cdev *p0_00;
    dev_t devt;

    uVar9 = 0;
    devt = 0;
    g_disable_mhe = false;
    uVar1 = of_device_is_available((pdev->dev).of_node);
    if (uVar1 == 0)
    {
        CamOsPrintf("\0013venc hardware device is unavailable\n");
        return -0x13;
    }
    pMVar2 = MHAL_VENC_Get_GDev();
    if (pMVar2 == NULL)
    {
        CamOsPrintf("\0013%s:%d g_mhal_dev is null.\n",__FUNCTION__,0x2d6);
    }
    else
    {
        p0 = &pdev->dev;
        dev = CamDevmKmalloc(p0,0x188,0x24080c0);
        if (dev != NULL)
        {
            p0_00 = &dev->char_dev;
            __memzero(dev,0x188);
            (pdev->dev).driver_data = dev;
            cdev_init(p0_00,&venc_ops);
            (dev->char_dev).owner = NULL;
            (dev->char_dev).kobj.parent = &(pdev->dev).kobj;
            uVar8 = alloc_chrdev_region(&devt,0,0x11,"venc");
            if ((int)uVar8 < 0)
            {
                a0 = "\0013venc device alloc chrdev region failed\n";
                override_prt_54804_1caeecd2: CamOsPrintf(a0);
            }
            else
            {
                uVar8 = cdev_add(p0_00,devt,1);
                if ((int)uVar8 < 0)
                {
                    a0 = "\0013venc device add chrdev failed\n";
                    goto override_prt_54804_1caeecd2;
                }
                uVar3 = msys_get_sysfs_class();
                pdVar6 = (struct device *)CamDeviceCreate(uVar3,p0,devt,0,"venc");
                dev->dev = pdVar6;
                if (pdVar6 == NULL)
                {
                    a0 = "\0013venc device get sysfs class failed\n";
                    goto override_prt_54804_1caeecd2;
                }
                a1 = CamPlatformGetIrqByname(pdev,"mhe-irq");
                dev->mhe_irq = a1;
                if (-1 < (int)a1)
                {
                    pmVar7 = &dev->reg_banks;
                    while (piVar4 = CamPlatformGetResource(pdev,0x200,uVar9), piVar4 != NULL)
                    {
                        uVar9 = uVar9 + 1;
                        pmVar7->base[0] = (void *)*piVar4;
                        pmVar7->size[0] = (piVar4[1] + 1) - *piVar4;
                        pmVar7 = (mhve_reg *)pmVar7->base;
                    }
                    puVar10 = &(dev->char_dev).count;
                    uVar9 = 0;
                    do
                    {
                        pvVar5 = of_clk_get((pdev->dev).of_node,uVar9);
                        if ((void *)0xfffff000 < pvVar5) break;
                        uVar9 = uVar9 + 1;
                        puVar10 = puVar10 + 1;
                        *puVar10 = (u32)pvVar5;
                    } while (uVar9 != 0x10);
                    dev->clk_rate = 0;
                    dev->venpll_support = 0;
                    dev->clk_max = 384000000;
                    dev->clk_2ndpu_max = 384000000;
                    pMVar2->venc_dev = dev;
                    venc_sys_init(dev,"ven");
                    CamOsMutexInit(&dev->mutex);
                    CamOsTsemInit(&dev->sema,0);
                    CamOsTsemInit(&dev->tGetBitsSem,1);
                    CamOsAtomicSet(&dev->tPendingFrmCnt,0);
                    CamOsPrintf("\0016%s:%d venc driver is probed.\n",__FUNCTION__,0x37a);
                    return 0;
                }
                uVar8 = 0xffffffea;
                CamOsPrintf("\0013venc device get source irq failed. mhe_irq:%d\n",a1);
            }
            pdVar6 = dev->dev;
            if (pdVar6 != NULL)
            {
                CamDeviceDestroy(pdVar6->class,pdVar6->devt);
            }
            cdev_del(p0_00);
            if (devt != 0)
            {
                unregister_chrdev_region(devt,0x11);
            }
            venc_clock_deinit(dev);
            CamDevmKfree(p0,dev);
            goto LAB_000548f2;
        }
        CamOsPrintf("\0013alloc mem for venc device failed\n");
    }
    uVar8 = 0xfffffff4;
LAB_000548f2:
    CamOsPrintf("\0013venc driver probe failed\n");
    return uVar8;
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
    CamOsPrintf("\0016%s:%d venc driver is removed.\n", __FUNCTION__, 0x3bb);
    return 0;
}

int venc_dev_init(void *dev, int mhe)
{
    int iVar1;
    struct venc_device *dev_00;

    if (dev == NULL)
    {
        if (-1 < ven_log_filters[2].log_level)
        {
            CamOsPrintf("[ven-e][%s] venc_dev_init with NULL ptr\n",ven_log_filters[2].tag_str);
        }
    }
    else
    {
        dev_00 = *(struct venc_device **)((int)dev + 0x4c);
        iVar1 = venc_clock_init(E_VENC_CLK_TYPE_HW,dev_00,g_venc_clock);
        if ((iVar1 != 0) && (0 < ven_log_filters[2].log_level))
        {
            CamOsPrintf("[ven-w][%s] venc device clock init failed\n",ven_log_filters[2].tag_str);
        }
        if (((dev_00 != NULL) && (dev_00->venpll_support != 0)) && (iVar1 = venc_clock_check_valid(g_venc_clock,g_venc_clock_2ndpu), iVar1 == 0))
        {
            if (-1 < ven_log_filters[2].log_level)
            {
                CamOsPrintf("[ven-e][%s] both vce:%d and vcpu:%d clk are venpll but with different value, force vcpu to default:%d\n" ,ven_log_filters[2].tag_str,g_venc_clock,g_venc_clock_2ndpu,288000000);
            }
            g_venc_clock_2ndpu = 288000000;
        }
        iVar1 = venc_clock_init(E_VENC_CLK_TYPE_2NDPU,dev_00,g_venc_clock_2ndpu);
        if ((iVar1 != 0) && (0 < ven_log_filters[2].log_level))
        {
            CamOsPrintf("[ven-w][%s] venc device clock_2ndPU init failed\n",ven_log_filters[2].tag_str);
        }
        if (dev_00->clk_enabled == 0)
        {
            venc_clock_on(dev_00,1);
        }
    }
    return 0;
}

extern void ramlog_release_mem(void);

int venc_dev_deinit(void *dev)
{
    venc_clock_deinit(*(struct venc_device **)((int)dev + 0x4c));
    ramlog_release_mem();
    return 0;
}

