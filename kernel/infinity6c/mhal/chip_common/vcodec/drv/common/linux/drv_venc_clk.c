#include "cam_os_wrapper.h"
#include "../../../hal/i6c/fwVPU_if.h"
#include "../../../hal/i6c/mhve_ios.h"
#include "../../../hal/common/inc/mhve_def.h"
#include "../../../hal/common/inc/hal_vcodec_common.h"
#include "../../sstar_v2/vdi/vdi.h"
#include "../../sstar_v2/inc/drv_codec40_common.h"
#include "../inc/drv_venc_module.h"
#include "../inc/drv_vcodec_common.h"
#include "../inc/drv_venc_clk.h"
#include <linux/clk.h>
#include <linux/clk-provider.h>
#include "cam_clkgen.h"

#define VEN_ERR(fmt, args...) CamOsPrintf("[ven-e][%s] " fmt, g_stVenLogFilters[ven_log_tag].tagStr, ##args)

#define VENPLL_BIT_SHIFT(dev_id, clk_type) ((dev_id)*E_VENC_CLK_TYPE_MAX_NUM + (clk_type))

int DrvVencClkRate(venc_clk_type_e eType, struct venc_device *pstDev, int s32Rate);
int DrvVencClkCheckVenpllBusy(struct venc_device *pstDev, MhalVcodecAttr *pstVcodecAttr, venc_clk_type_e eType,
                              unsigned int u32Clk);
int DrvVencClkGetResourceClock(venc_clk_type_e eType, unsigned int *pu32VencClk);
int DrvVencClkSetResourceClock(venc_clk_type_e eType, struct venc_device *pstDev, unsigned int u32ClkRate);

static const ven_tag_e ven_log_tag = VEN_LOG_TAG_SYS;

inline int DrvVencClkGetVenpllIndex(venc_clk_type_e eType)
{
    return 0;
}

inline int DrvVencClkVenPll(unsigned int u32ClkRate)
{
    return 0;
}

int DrvVencClkRate(venc_clk_type_e eType, struct venc_device *pstDev, int s32Rate)
{
    int i = 0, s32Best = 0, s32BestIdx = 0;
    struct clk *pstClock;
    struct clk *pstClk;
    struct clk_hw *pstClkHw;
    struct clk_hw *pstParent;

    pstClock = pstDev->clocks[eType];

    pstClkHw = __CamClkGetHw(pstClock);
    if (pstClkHw == NULL)
        return -1;

    for (i = 0;; i++)
    {
        int r;

        pstParent = CamClkGetParentByIndex(pstClkHw, i);
        if (pstParent == NULL)
            break;

        pstClk = pstParent->clk;
        if (pstClk == NULL)
            break;

        r = CamClkGetRate(pstClk);

        if (DrvVcodecClockSpecialSourceDisable(r))
            continue;

        if (s32Best < s32Rate && s32Best < r)
        {
            s32Best = r;
            s32BestIdx = i + 1;
        }

        if (s32Best > s32Rate && r >= s32Rate && r < s32Best)
        {
            s32Best = r;
            s32BestIdx = i + 1;
        }
    }

    pstDev->clkIdx[eType] = s32BestIdx;

    return s32Best;
}

inline int DrvVencClkOn(struct venc_device *pstDev, int s32On)
{
    int i;
    venc_clk_type_e eClkType;
    struct clk *pstClk;
    struct clk *pstParent;

    if (pstDev->clocks[0] == NULL)
    {
        VEN_ERR("invalid clk handle!\n");
        return -1;
    }

    if (!s32On)
    {
        if (!pstDev->clkEnabled)
            return 0;

        for (i = 0; i < E_VENC_CLK_TYPE_MAX_NUM; i++)
        {
            pstClk = pstDev->clocks[i];
            if (pstClk == NULL)
                break;

            pstParent = CamClkGetParentByIndex(__CamClkGetHw(pstClk), 0)->clk;
            CamClkSetParent(pstClk, pstParent);
            CamClkDisableUnprepare(pstClk);
        }

        pstDev->clkEnabled = 0;
    }
    else
    {
        if (pstDev->clkEnabled == 1)
            return 0;

        for (eClkType = E_VENC_CLK_TYPE_HW; eClkType < E_VENC_CLK_TYPE_MAX_NUM; eClkType++)
        {
            pstClk = pstDev->clocks[eClkType];
            CamClkSetRate(pstClk, pstDev->clkRate[eClkType]);
            CamClkPrepareEnable(pstClk);
        }

        pstDev->clkEnabled = 1;
    }

    return 0;
}

int DrvVencClkInit(venc_clk_type_e eType, struct venc_device *pstDev, int u32ClkRate)
{
    uint32 u32InternalCodec3DevId = pstDev->u32InternalCodec3DevId;
    codec3_info_t *pstCodec3Device = DrvVcodecVdiGetDeviceInfo(u32InternalCodec3DevId);
    MhalVcodecAttr *pstVcodecAttr = DrvVcodec40GetMhalVcodecAttr();
    struct clk *pstClk;

    if (eType >= E_VENC_CLK_TYPE_MAX_NUM)
    {
        VEN_ERR("choose wrong clk type[%u]\n", eType);
        return -1;
    }

    pstClk = pstDev->clocks[eType];
    if (pstClk == NULL)
        return -1;

    CamOsMutexLock(&pstVcodecAttr->vcodecNodeMutex);

    pstDev->clkIdx[eType] = -1;

    u32ClkRate = DrvVencClkRate(eType, pstDev, u32ClkRate);
    CamClkSetRate(pstClk, u32ClkRate);
    pstDev->clkRate[eType] = u32ClkRate;

    if (eType == E_VENC_CLK_TYPE_2NDPU)
        pstCodec3Device->u32VencClock2ndpu = u32ClkRate;

    if (pstDev->venpllSupport)
    {
        uint32 u32BitShift = VENPLL_BIT_SHIFT(pstDev->u32InternalCodec3DevId, eType);

        pstVcodecAttr->u32VenpllUsed &= ~(1 << u32BitShift);
    }

    CamOsMutexUnlock(&pstVcodecAttr->vcodecNodeMutex);

    return 0;
}

int DrvVencClkDeinit(struct venc_device *pstDev)
{
    struct clk *pstClk = pstDev->clocks[0];
    MhalVcodecAttr *pstVcodecAttr = DrvVcodec40GetMhalVcodecAttr();
    venc_clk_type_e eClkType;
    uint32 u32BitShift = VENPLL_BIT_SHIFT(pstDev->u32InternalCodec3DevId, 0);

    if (pstClk == NULL)
        return -1;

    if (pstDev->clkEnabled)
        DrvVencClkOn(pstDev, 0);

    for (eClkType = E_VENC_CLK_TYPE_HW; eClkType < E_VENC_CLK_TYPE_MAX_NUM; eClkType++)
    {
        pstDev->clkIdx[eClkType] = -1;
        pstVcodecAttr->u32VenpllUsed &= ~(1 << (u32BitShift + eClkType));
    }

    return 0;
}

uint32 DrvVencGetMaxClk(venc_clk_type_e e_type)
{
    switch (e_type)
    {
        case E_VENC_CLK_TYPE_HW:
            return CODEC_CLKGEN_384MHZ;
        case E_VENC_CLK_TYPE_2NDPU:
            return CODEC_CLKGEN_320MHZ;
        case E_VENC_CLK_TYPE_AXI:
            return CODEC_CLKGEN_320MHZ;
        case E_VENC_CLK_TYPE_SCDN:
            return CODEC_CLKGEN_480MHZ;
        default:
            return 0;
    }
}

int DrvVencClkCheckVenpllBusy(struct venc_device *pstDev, MhalVcodecAttr *pstVcodecAttr, venc_clk_type_e eType,
                              unsigned int u32Clk)
{
    uint32 u32BitShift = VENPLL_BIT_SHIFT(pstDev->u32InternalCodec3DevId, eType);

    if (pstVcodecAttr->u32VenpllUsed && pstVcodecAttr->u32VenpllClk != u32Clk
        && pstVcodecAttr->u32VenpllUsed != (1 << u32BitShift))
        return 1;

    return 0;
}

int DrvVencClkGetResourceClock(venc_clk_type_e eType, unsigned int *pu32VencClk)
{
    return 0;
}

int DrvVencClkSetResourceClock(venc_clk_type_e eType, struct venc_device *pstDev, unsigned int u32ClkRate)
{
    return 0;
}
