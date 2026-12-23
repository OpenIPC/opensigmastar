#include "../inc/drv_venc_module.h"
#include "cam_os_wrapper.h"
#include "../../../hal/i6c/mhve_ios.h"
#include "../../../hal/common/inc/mhve_def.h"
#include "../../sstar_v2/inc/drv_codec40_common.h"
#include "../inc/drv_vcodec_common.h"
#include "../inc/drv_venc_clk.h"
#include "../inc/drv_codec_module.h"
#include "../inc/drv_venc_sys.h"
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

#define VEN_ERR(fmt, args...) CamOsPrintf("[ven-e][%s] " fmt, g_stVenLogFilters[ven_log_tag].tagStr, ##args)
#define VEN_MSG(fmt, args...) CamOsPrintf("[ven-m][%s] " fmt, g_stVenLogFilters[ven_log_tag].tagStr, ##args)

#define VEN_INREG16(x)     (*(volatile unsigned short *)(x))
#define VEN_OUTREG16(x, y) (*(volatile unsigned short *)(x) = (y))

#define VENC_AXI_CLK_CTRL_REG 0xFD2CA964

static irqreturn_t _DrvVcodecIsr(int s32Irq, void *pPriv);
static uint8 _DrvVencCheckMheDisable(void);
static uint8 _DrvVencCheckMfeDisable(void);
static uint8 _DrvVencCheckDevice1Disable(uint8 u8IsVdec);

static const ven_tag_e ven_log_tag = VEN_LOG_TAG_SYS;

unsigned int g_u32MheMinqpScaling[E_VCODEC_VENC_DEVICE_ID_MAX] = {0};
unsigned int g_u32MfeMinqpScaling[E_VCODEC_VENC_DEVICE_ID_MAX] = {0};

uint8 g_bDisableMhe = 0;
uint8 g_bDisableMfe = 0;
uint8 g_bDisableDeviceVenc1 = 0;
uint8 g_bDisableDeviceVdec1 = 0;

static irqreturn_t _DrvVcodecIsr(int s32Irq, void *pPriv)
{
    if (DrvVcodecIsrProcess(s32Irq, pPriv) < 0)
        return IRQ_NONE;

    return IRQ_HANDLED;
}

int DrvVencProbe(void *pstPlatformDevice)
{
    struct platform_device *pstDev = (struct platform_device *)pstPlatformDevice;
    struct venc_device_node *pstVencDevNode;
    dev_t devt = 0;
    int s32Err;
    uint32 u32InternalCodec3DevId;
    uint8 au8IrqName[64] = {0};

    if (pstDev == NULL)
    {
        VEN_ERR("%s:%d input platform dev is null.\n", __FUNCTION__, 81);
        return -1;
    }

    g_bDisableMhe = _DrvVencCheckMheDisable();
    g_bDisableMfe = _DrvVencCheckMfeDisable();
    g_bDisableDeviceVenc1 = _DrvVencCheckDevice1Disable(0);
    g_bDisableDeviceVdec1 = _DrvVencCheckDevice1Disable(1);

    if (!of_device_is_available(pstDev->dev.of_node))
    {
        VEN_ERR("venc hardware device is unavailable\n");
        return -ENODEV;
    }

    {
        int s32Idx;
        struct resource *pstRegs;

        pstVencDevNode = CamDevmKmalloc(&pstDev->dev, sizeof(struct venc_device_node), GFP_KERNEL | __GFP_ZERO);
        if (pstVencDevNode == NULL)
        {
            VEN_ERR("alloc mem for venc device node failed\n");
            s32Err = -ENOMEM;
            goto _probe_fail;
        }

        memset(pstVencDevNode, 0, sizeof(struct venc_device_node));
        platform_set_drvdata(pstDev, pstVencDevNode);
        pstVencDevNode->pstPlatformDevice = pstDev;

        cdev_init(&pstVencDevNode->charDev, NULL);
        pstVencDevNode->charDev.owner = NULL;
        pstVencDevNode->charDev.kobj.parent = &pstDev->dev.kobj;

        s32Err = alloc_chrdev_region(&devt, 0, E_VCODEC_VENC_DEVICE_ID_MAX, "venc");
        if (s32Err < 0)
        {
            VEN_ERR("venc device alloc chrdev region failed\n");
            goto _probe_fail;
        }

        s32Err = cdev_add(&pstVencDevNode->charDev, devt, 1);
        if (s32Err < 0)
        {
            VEN_ERR("venc device add chrdev failed\n");
            goto _probe_fail;
        }

        pstVencDevNode->dev = CamDeviceCreate(msys_get_sysfs_class(), NULL, devt, NULL, "venc");
        if (pstVencDevNode->dev == NULL)
        {
            VEN_ERR("venc device get sysfs class failed\n");
            goto _probe_fail;
        }

        pstVencDevNode->dev->platform_data = pstVencDevNode;

        for (u32InternalCodec3DevId = 0; u32InternalCodec3DevId < E_VCODEC_VENC_DEVICE_ID_MAX; u32InternalCodec3DevId++)
        {
            struct venc_device *pstVencDev = &pstVencDevNode->stVcodecDev[u32InternalCodec3DevId];

            memset(au8IrqName, 0, sizeof(au8IrqName));
            CamOsSnprintf(au8IrqName, sizeof(au8IrqName), "mhe-irq");

            pstVencDev->mheIrq = CamPlatformGetIrqByname(pstDev, au8IrqName);
            if (pstVencDev->mheIrq < 0)
            {
                VEN_ERR("venc device[%d] get source irq failed. mheIrq:%d\n", u32InternalCodec3DevId,
                        pstVencDev->mheIrq);
                s32Err = -EINVAL;
                goto _probe_fail;
            }

            if (0 != request_irq(pstVencDev->mheIrq, _DrvVcodecIsr, 0, "codec_isr", pstVencDev))
            {
                VEN_ERR("func:%s line:%d dev[%d] request_irq FAIL mheIrq:%d\n", __FUNCTION__, 164,
                        u32InternalCodec3DevId, pstVencDev->mheIrq);
                goto _probe_fail;
            }

            for (s32Idx = 0; s32Idx < E_DTS_REG_IDX_MAX; s32Idx++)
            {
                pstRegs = CamPlatformGetResource(pstDev, IORESOURCE_MEM, s32Idx);
                if (pstRegs == NULL)
                    goto _probe_fail;

                pstVencDev->regBanks.base[s32Idx] = (void *)(unsigned long)pstRegs->start;
                pstVencDev->regBanks.size[s32Idx] = pstRegs->end + 1 - pstRegs->start;
            }

            for (s32Idx = 0; s32Idx < E_VENC_CLK_TYPE_MAX_NUM; s32Idx++)
            {
                struct clk *clock = of_clk_get(pstDev->dev.of_node, s32Idx);

                if (IS_ERR(clock))
                    goto _probe_fail;

                pstVencDev->clocks[s32Idx] = clock;
            }

            DrvVcodecInitDev(pstVencDev, u32InternalCodec3DevId);

            CamOsMutexInit(&pstVencDev->stDeviceMutex);
            CamOsAtomicSet(&pstVencDev->tPreReset, 0);
            CamOsAtomicSet(&pstVencDev->tFwReset, 0);
            CamOsAtomicSet(&pstVencDev->tIsrHandling, 0);

            DrvVcodec40InitMhalCodecDev(0, u32InternalCodec3DevId, pstVencDev);
        }
    }

    VEN_OUTREG16(VENC_AXI_CLK_CTRL_REG, VEN_INREG16(VENC_AXI_CLK_CTRL_REG) & 0x3FFF);

    DrvVcodec40CodecAttrParametersInit();
    DrvVcodecSysInit(pstVencDevNode, "ven");

    VEN_MSG("%s:%d vcodec prob sucess.\n", __FUNCTION__, 228);

    return 0;

_probe_fail:
    DrvVencRemove(pstDev);
    VEN_ERR("venc driver probe failed\n");

    return s32Err;
}

static uint8 _DrvVencCheckMheDisable(void)
{
    return 0;
}

static uint8 _DrvVencCheckMfeDisable(void)
{
    return 0;
}

static uint8 _DrvVencCheckDevice1Disable(uint8 u8IsVdec)
{
    return 0;
}

int DrvVencRemove(void *pstPlatformDevice)
{
    struct platform_device *pstDev = (struct platform_device *)pstPlatformDevice;
    struct venc_device_node *pstVencDevNode;
    int s32Idx;
    uint32 u32InternalCodec3DevId;

    if (pstDev == NULL)
    {
        VEN_ERR("%s:%d input platform dev is null.\n", __FUNCTION__, 246);
        return -1;
    }

    pstVencDevNode = platform_get_drvdata(pstDev);
    if (pstVencDevNode)
    {
        for (u32InternalCodec3DevId = 0; u32InternalCodec3DevId < E_VCODEC_VENC_DEVICE_ID_MAX; u32InternalCodec3DevId++)
        {
            struct venc_device *pstVencDev = &pstVencDevNode->stVcodecDev[u32InternalCodec3DevId];

            if (pstVencDev == NULL)
            {
                VEN_ERR("%s:%d u32DevId=%d, pstVencDev is null.\n", __FUNCTION__, 258, u32InternalCodec3DevId);
                continue;
            }

            DrvVencClkDeinit(pstVencDev);

            for (s32Idx = 0; s32Idx < E_VENC_CLK_TYPE_MAX_NUM; s32Idx++)
            {
                struct clk *clock = pstVencDev->clocks[s32Idx];

                if (IS_ERR(clock) || clock == NULL)
                    break;

                clk_put(clock);
            }

            if (pstVencDev->mheIrq)
            {
                free_irq(pstVencDev->mheIrq, pstVencDev);
                pstVencDev->mheIrq = 0;
            }

            CamOsMutexDestroy(&pstVencDev->stDeviceMutex);
            CamOsAtomicSet(&pstVencDev->tPreReset, 0);
            CamOsAtomicSet(&pstVencDev->tFwReset, 0);
            CamOsAtomicSet(&pstVencDev->tIsrHandling, 0);

            DrvVcodecReleaseVencDev(DrvVcodec40CodecDevId2MhalDevId(u32InternalCodec3DevId, 0));
        }

        DrvVcodecSysDeinit(pstVencDevNode, "ven");
        DrvVcodec40CodecAttrParametersDeinit();

        if (pstVencDevNode->dev)
        {
            CamDeviceDestroy(pstVencDevNode->dev->class, pstVencDevNode->dev->devt);
            if (pstVencDevNode->dev->devt)
                unregister_chrdev_region(pstVencDevNode->dev->devt, E_VCODEC_VENC_DEVICE_ID_MAX);
        }

        cdev_del(&pstVencDevNode->charDev);
        CamDevmKfree(&pstDev->dev, pstVencDevNode);
    }

    VEN_MSG("%s:%d venc driver is removed.\n", __FUNCTION__, 324);

    return 0;
}

int DrvVencDevInit(struct venc_device *pstVencDev)
{
    venc_clk_type_e eClkType;

    if (pstVencDev == NULL)
    {
        VEN_ERR("DrvVencDevInit with NULL ptr\n");
        return 0;
    }

    for (eClkType = E_VENC_CLK_TYPE_HW; eClkType < E_VENC_CLK_TYPE_MAX_NUM; eClkType++)
    {
        if (pstVencDev->clkRate[eClkType] == 0)
            DrvVencClkInit(eClkType, pstVencDev, pstVencDev->clkDefault[eClkType]);
    }

    if (!pstVencDev->clkEnabled)
        DrvVencClkOn(pstVencDev, 1);

    return 0;
}

int DrvVencDevDeinit(struct venc_device *pstVencDev)
{
    DrvVencClkDeinit(pstVencDev);
    DrvVcodecResetMiu(2);

    return 0;
}
