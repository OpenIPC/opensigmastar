#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_disp_datatype.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "cam_os_wrapper.h"
#include "sys/mi_sys_internal_rel.h"
#include "sys/mi_sys_internal.h"
#include "disp/mi_disp_impl_datatype.h"
#include "../../hal_linux/drv_disp_os_header.h"
#include "../disp_debug.h"
#include "hal_disp_chip.h"
#include "hal_disp_util.h"
#include "../hal_disp_st.h"
#include "../hal_disp_irq.h"
#include "hal_disp_color.h"
#include "hal_disp.h"
#include "hal_disp_picture.h"
#include "../drv_disp_ctx.h"
#include "../drv_disp_if.h"
#include "hal_disp_clk.h"
#include "../drv_disp_os.h"

#define HAL_DISP_CMDQ_CNT_ADD(cnt) (((cnt) + 1) >= 0xFFFF ? 1 : ((cnt) + 1))

#define MHAL_DISP_INTF_BT1120     (0x01L << 20)
#define MHAL_DISP_INTF_BT656      (0x01L << 18)
#define DISP_DBG_LEVEL_HAL          0x00000002
#define MHAL_DISP_INTF_SRGB       (0x01L << 22)
#define MHAL_DISP_INTF_TTL        (0x01L << 16)
#define HAL_DISP_INPUTPORT_MAX 1
#define HAL_DISP_DEVICE_MAX    1

void HAL_DISP_IF_SetUnifiedLpllConfig(void *pCtx);
static HAL_DISP_ST_QueryRet_e _HAL_DISP_IF_GetInfoVidLayerAttr(void *pCtx, void *pCfg);
static HAL_DISP_ST_QueryRet_e _HAL_DISP_IF_GetInfoVidLayerPriority(void *pCtx, void *pCfg);
static HAL_DISP_ST_QueryRet_e _HAL_DISP_IF_GetInfoInputPortInit(void *pCtx, void *pCfg);
static HAL_DISP_ST_QueryRet_e _HAL_DISP_IF_GetInfoDrvTurningGet(void *pCtx, void *pCfg);
static HAL_DISP_ST_QueryRet_e _HAL_DISP_IF_GetInfoClkInit(void *pCtx, void *pCfg);
static HAL_DISP_ST_QueryRet_e _HAL_DISP_IF_GetInfoDmaCapabilityGet(void *pCtx, void *pCfg);
static HAL_DISP_ST_QueryRet_e _HAL_DISP_IF_GetInfoSuspend(void *pCtx, void *pCfg);
static void _HAL_DISP_IF_SetSuspend(void *pCtx, void *pCfg);
static HAL_DISP_ST_QueryRet_e _HAL_DISP_IF_GetInfoResume(void *pCtx, void *pCfg);




MI_U8 g_bDispHwIfInit;


HAL_DISP_QueryCallBackFunc_t g_pDispCbTbl[69];


MI_DISP_IMPL_MhalDeviceConfig_t g_stInterCfg[1];


MI_S16 g_stVideoColorCorrectionMatrix[32] = {
    1024, 0, 0, 0, 1024, 0, 0, 0, 1024, -843, 406, -1675, 969, -1081, 50, -4, -2030, 1255, 1995, -1219, 1028,
    571, -574, 469, -2097, 256, -258, 257, -257
};


MI_U16 g_u16LpllLoopGainDsi[7] = {16, 8, 4, 2, 1, 1, 1};


MI_U16 g_u16LpllLoopDivDsi[7] = {1, 1, 1, 1, 1, 1, 1};


MI_U16 g_u16LpllLoopGain[7] = {16, 8, 4, 2, 16, 16, 16};


MI_U16 g_u16LpllLoopDiv[7] = {8, 8, 8, 8, 130, 260, 300};

static MI_U8 _HAL_DISP_IF_GetPnlLpllIdx(MI_U64 u64Dclk, MI_U16 *pu16Idx, MI_BOOL bDsi)
{
    MI_U16 MVar1;
    int iVar2;
    MI_BOOL bVar3;
    u32 local_60;
    int local_5c;
    u32 local_58;
    int local_54;
    u32 local_50;
    int local_4c;
    u32 local_48;
    int local_44;
    u32 local_40;
    int local_3c;
    u32 local_38;
    int local_34;
    u32 local_30;
    int local_2c;

    iVar2 = (int)(u64Dclk >> 0x20);
    if (bDsi == 0)
    {
        local_60 = (u32)(u64Dclk - 2800000);
        local_5c = (int)((u64Dclk - 2800000) >> 0x20);
        bVar3 = local_5c == 0;
        if (local_5c == 0)
            bVar3 = local_60 < 0x34a490;
        if (bVar3)
        {
            MVar1 = 6;
            goto LAB_60012654;
        }
        local_58 = (u32)(u64Dclk - 0x5f5e10);
        local_54 = (int)((u64Dclk - 0x5f5e10) >> 0x20);
        bVar3 = local_54 == 0;
        if (local_54 == 0)
            bVar3 = local_58 < 250000;
        if (bVar3)
        {
            MVar1 = 5;
            goto LAB_60012654;
        }
        local_50 = (u32)(u64Dclk - 6500000);
        local_4c = (int)((u64Dclk - 6500000) >> 0x20);
        bVar3 = local_4c == 0;
        if (local_4c == 0)
            bVar3 = local_50 < 6000000;
        if (bVar3)
        {
            MVar1 = 4;
            goto LAB_60012654;
        }
        local_48 = (u32)(u64Dclk - 12500000);
        local_44 = (int)((u64Dclk - 12500000) >> 0x20);
        bVar3 = local_44 == 0;
        if (local_44 == 0)
            bVar3 = local_48 < 0xbebc21;
        if (!bVar3)
        {
            local_40 = (u32)(u64Dclk - 0x17d7841);
            local_3c = (int)((u64Dclk - 0x17d7841) >> 0x20);
            bVar3 = local_3c == 0;
            if (local_3c == 0)
                bVar3 = local_40 < 25000000;
            if (!bVar3)
            {
                local_38 = (u32)(u64Dclk - 0x2faf081);
                local_34 = (int)((u64Dclk - 0x2faf081) >> 0x20);
                bVar3 = local_34 == 0;
                if (local_34 == 0)
                    bVar3 = local_38 < 50000000;
                if (bVar3)
                    goto LAB_6001268e;
                local_30 = (u32)(u64Dclk - 0x5f5e101);
                local_2c = (int)((u64Dclk - 0x5f5e101) >> 0x20);
                bVar3 = local_2c == 0;
                if (local_2c == 0)
                    bVar3 = local_30 < 87500000;
                goto LAB_600126ac;
            }
            goto LAB_60012674;
        }
    }
    else
    {
        bVar3 = iVar2 == 0;
        if (iVar2 == 0)
            bVar3 = (u32)u64Dclk < 0x5f5e101;
        if (bVar3)
            goto LAB_6001262c;
        iVar2 = (int)((u64Dclk - 0x5f5e101) >> 0x20);
        bVar3 = iVar2 == 0;
        if (iVar2 == 0)
            bVar3 = (u32)(u64Dclk - 0x5f5e101) < 100000000;
        if (!bVar3)
        {
            iVar2 = (int)((u64Dclk - 0xbebc201) >> 0x20);
            bVar3 = iVar2 == 0;
            if (iVar2 == 0)
                bVar3 = (u32)(u64Dclk - 0xbebc201) < 200000000;
            if (!bVar3)
            {
                iVar2 = (int)((u64Dclk - 0x17d78401) >> 0x20);
                bVar3 = iVar2 == 0;
                if (iVar2 == 0)
                    bVar3 = (u32)(u64Dclk - 0x17d78401) < 400000000;
                if (bVar3)
                {
                LAB_6001268e:
                    *pu16Idx = 1;
                    return 1;
                }
                iVar2 = (int)((u64Dclk - 0x2faf0801) >> 0x20);
                bVar3 = iVar2 == 0;
                if (iVar2 == 0)
                    bVar3 = (u32)(u64Dclk - 0x2faf0801) < 700000000;
            LAB_600126ac:
                if (!bVar3)
                {
                LAB_6001262c:
                    *pu16Idx = 7;
                    return 0;
                }
                MVar1 = 0;
                goto LAB_60012654;
            }
        LAB_60012674:
            MVar1 = 2;
            goto LAB_60012654;
        }
    }
    MVar1 = 3;
LAB_60012654:
    *pu16Idx = MVar1;
    return 1;
}

static MI_U16 _HAL_DISP_IF_GetPnlLpllGain(MI_U16 u16Idx, MI_BOOL bDsi)
{
    MI_U16 MVar1;
    MI_U16 *pMVar2;

    pMVar2 = g_u16LpllLoopGainDsi;
    if (bDsi == 0)
        pMVar2 = g_u16LpllLoopGain;
    if (u16Idx < 7)
    {
        MVar1 = pMVar2[u16Idx];
    }
    else
        MVar1 = 1;
    return MVar1;
}

static MI_U16 _HAL_DISP_IF_GetPnlLpllDiv(MI_U16 u16Idx, MI_BOOL bDsi)
{
    MI_U16 MVar1;
    MI_U16 *pMVar2;

    pMVar2 = g_u16LpllLoopDivDsi;
    if (bDsi == 0)
        pMVar2 = g_u16LpllLoopDiv;
    if (u16Idx < 7)
    {
        MVar1 = pMVar2[u16Idx];
    }
    else
        MVar1 = 1;
    return MVar1;
}

void HAL_DISP_IF_SetUnifiedLpllConfig(void *pCtx)
{
    s64 lVar1;
    MI_U16 u16Idx;
    MI_U8 MVar2;
    u8 uVar3;
    MI_U16 MVar4;
    MI_U16 MVar5;
    u32 uVar6;
    MI_DISP_IMPL_MhalPnlMipiDsiFormat_e MVar7;
    MI_DISP_IMPL_MhalPnlMipiDsiLaneMode_e MVar8;
    DRV_DISP_CTX_DeviceContain_t *pDVar9;
    MI_DISP_IMPL_MhalPnlMipiDsiLaneMode_e MVar10;
    MI_BOOL bDsi;
    u64 uVar11;
    MI_U16 u16LpllIdx = 0;
    DRV_DISP_CTX_Config_t *pstDispCtxCfg = pCtx;

    pDVar9 = pstDispCtxCfg->pstCtxContain->pstDevContain[pstDispCtxCfg->u32ContainIdx];
    if (pDVar9->u32Interface == 0x20000)
    {
        MVar8 = pDVar9->stPnlUdParamCfg.stMpdInfo.enLaneNum;
        if ((MVar8 != E_MI_DISP_MHALPNL_MIPI_DSI_LANE_4) && (MVar8 != E_MI_DISP_MHALPNL_MIPI_DSI_LANE_3) )
        {
            if (MVar8 == E_MI_DISP_MHALPNL_MIPI_DSI_LANE_2)
            {
                MVar8 = E_MI_DISP_MHALPNL_MIPI_DSI_LANE_2;
            }
            else
                MVar8 = E_MI_DISP_MHALPNL_MIPI_DSI_LANE_1;
        }
        MVar7 = pDVar9->stPnlUdParamCfg.stMpdInfo.enFormat;
        if (MVar7 == E_MI_DISP_MHALPNL_MIPI_DSI_RGB888)
        {
            MVar10 = 0x18;
        }
        else if (MVar7 == E_MI_DISP_MHALPNL_MIPI_DSI_RGB565)
        {
            MVar10 = 0x10;
        }
        else
            MVar10 = 0x12;
        uVar6 = (u32)(u16)(pDVar9->stPnlUdParamCfg.stMpdInfo.u16Hpw + pDVar9->stPnlUdParamCfg.stMpdInfo.u16Hbp + pDVar9->stPnlUdParamCfg.stMpdInfo.u16Hfp + pDVar9->stPnlUdParamCfg.stMpdInfo.u16Hactive) * (u32)(u16)(pDVar9->stPnlUdParamCfg.stMpdInfo.u16Vpw + pDVar9->stPnlUdParamCfg.stMpdInfo.u16Vbp + pDVar9->stPnlUdParamCfg.stMpdInfo.u16Vfp + pDVar9->stPnlUdParamCfg.stMpdInfo.u16Vactive) * (u32)pDVar9->stPnlUdParamCfg.stMpdInfo.u16Fps;
    }
    else
    {
        MVar8 = E_MI_DISP_MHALPNL_MIPI_DSI_LANE_1;
        uVar6 = pDVar9->stPnlUdParamCfg.stTgnTimingInfo.u32Dclk;
        MVar10 = MVar8;
    }
    bDsi = pDVar9->u32Interface == 0x20000;
    uVar11 = ((u64)((u64)MVar10 * (u64)uVar6) / (u64)((u64)MVar8));
    MVar2 = _HAL_DISP_IF_GetPnlLpllIdx(uVar11,&u16LpllIdx,bDsi);
    if (((MVar2 != 0) && (u16LpllIdx != 7)) && (uVar3 = DRV_DISP_OS_SetLpllClkConfig(uVar11,bDsi), uVar3 == 0))
    {
        u16Idx = u16LpllIdx;
        MVar4 = _HAL_DISP_IF_GetPnlLpllDiv(u16LpllIdx,bDsi);
        MVar5 = _HAL_DISP_IF_GetPnlLpllGain(u16Idx,bDsi);
        lVar1 = (u64)(u32)MVar4 * (uVar11 & 0xffffffff);
        uVar11 = ((u64)((((u64)(u32)((u32)MVar4 * (int)(uVar11 >> 0x20) + (int)((u64)lVar1 >> 0x20)) << 32) | (u32)((int)lVar1))) / (u64)(1000000));
        uVar6 = ((u32)((u32)MVar5 * 0xd800000) / (u32)((u32)uVar11));
        HAL_DISP_LpllSetTbl(u16Idx,uVar6,bDsi);
    }
    return;
}

static void _HAL_DISP_IF_SetTgenResetSt(DRV_DISP_CTX_Config_t *pstDispCtxCfg)
{
    MI_U16 MVar1;
    DRV_DISP_CTX_DeviceContain_t *pDVar2;

    pDVar2 = pstDispCtxCfg->pstCtxContain->pstDevContain[pstDispCtxCfg->u32ContainIdx];
    MVar1 = HAL_DISP_GetDeviceTimeGenStart(pstDispCtxCfg,pDVar2->u32DevId);
    if (MVar1 != 0)
    {
        HAL_DISP_SetSwReset(1,pstDispCtxCfg,pDVar2->u32DevId);
        return;
    }
}

static void _HAL_DISP_IF_SetTgenResetEnd(DRV_DISP_CTX_Config_t *pstDispCtxCfg)
{
    MI_U16 MVar1;
    DRV_DISP_CTX_DeviceContain_t *pDVar2;
    HAL_DISP_UTILITY_CmdqContext_t *pCmdqCtx;

    pCmdqCtx = NULL;
    pDVar2 = pstDispCtxCfg->pstCtxContain->pstDevContain[pstDispCtxCfg->u32ContainIdx];
    MVar1 = HAL_DISP_GetDeviceTimeGenStart(pstDispCtxCfg,pDVar2->u32DevId);
    HAL_DISP_GetCmdqByCtx(pstDispCtxCfg,(void **)&pCmdqCtx);
    if (MVar1 != 0)
        HAL_DISP_SetSwReset(0,pstDispCtxCfg,pDVar2->u32DevId);
}

static void _HAL_DISP_IF_SetTgenFwVtt(DRV_DISP_CTX_Config_t *pstDispCtxCfg)
{
    HAL_DISP_SetTgenFwVtt(1,pstDispCtxCfg);
}

static void _HAL_DISP_IF_SetRegFlipPreAct(DRV_DISP_CTX_Config_t *pstDispCtxCfg)
{
    u32 uVar1;
    DRV_DISP_CTX_DeviceContain_t *pDVar2;
    HAL_DISP_UTILITY_CmdqContext_t *pstCmdqCtx;

    pstCmdqCtx = NULL;
    pDVar2 = pstDispCtxCfg->pstCtxContain->pstDevContain[pstDispCtxCfg->u32ContainIdx];
    HAL_DISP_GetCmdqByCtx(pstDispCtxCfg,(void **)&pstCmdqCtx);
    HAL_DISP_UTILITY_R2BYTEMaskDirect(0x123c50,0x8000);
    HAL_DISP_GetDeviceTimeGenStart(pstDispCtxCfg,pDVar2->u32DevId);
    uVar1 = pstCmdqCtx->u16RegFlipCnt + 1;
    if (uVar1 < 0xffff)
    {
        uVar1 = uVar1 & 0xffff;
    }
    else
        uVar1 = 1;
    pstCmdqCtx->u16RegFlipCnt = (MI_U16)uVar1;
    HAL_DISP_UTILITY_W2BYTEMSK(0x123c50,((u16)(uVar1 << 1) & 0xffe) | 0x8000,0x8ffe,pstCmdqCtx);
    return;
}

static void _HAL_DISP_IF_SetRegFlipPostAct(DRV_DISP_CTX_Config_t *pstDispCtxCfg)
{
    HAL_DISP_UTILITY_CmdqContext_t *pstCmdqCtx;

    pstCmdqCtx = NULL;
    HAL_DISP_GetCmdqByCtx(pstDispCtxCfg,(void **)&pstCmdqCtx);
    HAL_DISP_UTILITY_W2BYTEMSKDirectCmdqWrite(pstCmdqCtx);
}

static void _HAL_DISP_IF_SetWaitDonePreAct(DRV_DISP_CTX_Config_t *pstDispCtxCfg)
{
    HAL_DISP_UTILITY_CmdqContext_t *pstCmdqCtx;

    pstCmdqCtx = NULL;
    HAL_DISP_GetCmdqByCtx(pstDispCtxCfg,(void **)&pstCmdqCtx);
    HAL_DISP_SetCmdqIntClear(0x20,pstDispCtxCfg);
    HAL_DISP_SetCmdqIntMask(0xffdf,pstDispCtxCfg);
    HAL_DISP_UTILITY_W2BYTEMSKDirectCmdqWrite(pstCmdqCtx);
}

static void _HAL_DISP_IF_SetWaitDonePostAct(DRV_DISP_CTX_Config_t *pstDispCtxCfg)
{
    MI_U16 u16Val;
    u32 uVar1;
    HAL_DISP_UTILITY_CmdqContext_t *pstCmdqCtx;

    pstCmdqCtx = NULL;
    HAL_DISP_GetCmdqByCtx(pstDispCtxCfg,(void **)&pstCmdqCtx);
    HAL_DISP_SetCmdqIntClear(0x20,pstDispCtxCfg);
    uVar1 = pstCmdqCtx->u16WaitDoneCnt + 1;
    if (uVar1 < 0xffff)
    {
        u16Val = (MI_U16)uVar1;
    }
    else
        u16Val = 1;
    pstCmdqCtx->u16WaitDoneCnt = u16Val;
    HAL_DISP_UTILITY_W2BYTEMSK(0x123cb0,u16Val,0xffff,pstCmdqCtx);
    HAL_DISP_UTILITY_W2BYTEMSK(0x123c50,0,0x8000,pstCmdqCtx);
    HAL_DISP_UTILITY_W2BYTEMSKDirectCmdqWrite(pstCmdqCtx);
    return;
}

static void _HAL_DISP_IF_SetTgenConfig(DRV_DISP_CTX_Config_t *pstDispCtxCfg)
{
    DRV_DISP_CTX_DeviceContain_t *pstDevContain = pstDispCtxCfg->pstCtxContain->pstDevContain[pstDispCtxCfg->u32ContainIdx];
    HAL_DISP_ST_DeviceTimingConfig_t *pstDeviceTimingCfg = &pstDevContain->stDevTimingCfg;
    MI_U16 u16HsyncSt, u16VsyncSt;
    MI_U16 u16HdeSt, u16VdeSt;

    u16HdeSt = pstDeviceTimingCfg->u16Hstart;
    u16VdeSt = pstDeviceTimingCfg->u16Vstart;
    u16HsyncSt = u16HdeSt ? u16HdeSt - pstDeviceTimingCfg->u16HsyncWidth - pstDeviceTimingCfg->u16HsyncBackPorch
                          : pstDeviceTimingCfg->u16Htotal - pstDeviceTimingCfg->u16HsyncWidth - pstDeviceTimingCfg->u16HsyncBackPorch;
    u16VsyncSt = u16VdeSt ? u16VdeSt - pstDeviceTimingCfg->u16VsyncWidth - pstDeviceTimingCfg->u16VsyncBackPorch
                          : pstDeviceTimingCfg->u16Vtotal - pstDeviceTimingCfg->u16VsyncWidth - pstDeviceTimingCfg->u16VsyncBackPorch;
    HAL_DISP_SetTgenVsyncSt(u16VsyncSt, pstDispCtxCfg);
    HAL_DISP_SetTgenVsyncEnd(u16VsyncSt + pstDeviceTimingCfg->u16VsyncWidth - 1, pstDispCtxCfg);
    HAL_DISP_SetTgenVfdeSt(u16VdeSt, pstDispCtxCfg);
    HAL_DISP_SetTgenVfdeEnd(u16VdeSt + pstDeviceTimingCfg->u16Vactive - 1, pstDispCtxCfg);
    HAL_DISP_SetTgenVdeSt(u16VdeSt, pstDispCtxCfg);
    HAL_DISP_SetTgenVdeEnd(u16VdeSt + pstDeviceTimingCfg->u16Vactive - 1, pstDispCtxCfg);
    HAL_DISP_SetTgenVtt(pstDeviceTimingCfg->u16Vtotal - 1, pstDispCtxCfg);
    if (pstDevContain->u32Interface == MHAL_DISP_INTF_BT656 || pstDevContain->u32Interface == MHAL_DISP_INTF_BT1120)
    {
        HAL_DISP_SetTgenHsyncSt(0, pstDispCtxCfg);
        HAL_DISP_SetTgenHsyncEnd(pstDeviceTimingCfg->u16Htotal - pstDeviceTimingCfg->u16Hactive - 1, pstDispCtxCfg);
        HAL_DISP_SetTgenHfdeSt(pstDeviceTimingCfg->u16Htotal - pstDeviceTimingCfg->u16Hactive, pstDispCtxCfg);
        HAL_DISP_SetTgenHfdeEnd(pstDeviceTimingCfg->u16Htotal - 1, pstDispCtxCfg);
        HAL_DISP_SetTgenHdeSt(pstDeviceTimingCfg->u16Htotal - pstDeviceTimingCfg->u16Hactive, pstDispCtxCfg);
        HAL_DISP_SetTgenHdeEnd(pstDeviceTimingCfg->u16Htotal - 1, pstDispCtxCfg);
    }
    else
    {
        HAL_DISP_SetTgenHsyncSt(u16HsyncSt, pstDispCtxCfg);
        HAL_DISP_SetTgenHsyncEnd(u16HsyncSt + pstDeviceTimingCfg->u16HsyncWidth - 1, pstDispCtxCfg);
        HAL_DISP_SetTgenHfdeSt(u16HdeSt, pstDispCtxCfg);
        HAL_DISP_SetTgenHfdeEnd(u16HdeSt + pstDeviceTimingCfg->u16Hactive - 1, pstDispCtxCfg);
        HAL_DISP_SetTgenHdeSt(u16HdeSt, pstDispCtxCfg);
        HAL_DISP_SetTgenHdeEnd(u16HdeSt + pstDeviceTimingCfg->u16Hactive - 1, pstDispCtxCfg);
    }
    HAL_DISP_SetTgenHtt(pstDeviceTimingCfg->u16Htotal - 1, pstDispCtxCfg);
}

static void _HAL_DISP_IF_SetRdmaPatTg(DRV_DISP_CTX_Config_t *pstDispCtxCfg)
{
    DRV_DISP_CTX_DeviceContain_t *pstDevContain = pstDispCtxCfg->pstCtxContain->pstDevContain[pstDispCtxCfg->u32ContainIdx];
    HAL_DISP_ST_DeviceTimingConfig_t *pstDeviceTimingCfg = &pstDevContain->stDevTimingCfg;
    MI_U16 u16HsyncSt, u16VsyncSt;
    MI_U16 u16HdeSt, u16VdeSt;

    u16HdeSt = pstDeviceTimingCfg->u16Hstart;
    u16VdeSt = pstDeviceTimingCfg->u16Vstart - 1;
    u16HsyncSt = u16HdeSt ? u16HdeSt - pstDeviceTimingCfg->u16HsyncWidth - pstDeviceTimingCfg->u16HsyncBackPorch
                          : pstDeviceTimingCfg->u16Htotal - pstDeviceTimingCfg->u16HsyncWidth - pstDeviceTimingCfg->u16HsyncBackPorch;
    u16VsyncSt = u16VdeSt ? pstDeviceTimingCfg->u16Vstart - pstDeviceTimingCfg->u16VsyncWidth - pstDeviceTimingCfg->u16VsyncBackPorch
                          : pstDeviceTimingCfg->u16Vtotal - pstDeviceTimingCfg->u16VsyncWidth - pstDeviceTimingCfg->u16VsyncBackPorch;
    HAL_DISP_SetRdmaPatTgVsyncSt(u16VsyncSt, pstDispCtxCfg);
    HAL_DISP_SetRdmaPatTgVsyncEnd(u16VsyncSt + pstDeviceTimingCfg->u16VsyncWidth - 1, pstDispCtxCfg);
    HAL_DISP_SetRdmaPatTgVfdeSt(u16VdeSt, pstDispCtxCfg);
    HAL_DISP_SetRdmaPatTgVfdeEnd(u16VdeSt + pstDeviceTimingCfg->u16Vactive - 1, pstDispCtxCfg);
    HAL_DISP_SetRdmaPatTgVdeSt(u16VdeSt, pstDispCtxCfg);
    HAL_DISP_SetRdmaPatTgVdeEnd(u16VdeSt + pstDeviceTimingCfg->u16Vactive - 1, pstDispCtxCfg);
    HAL_DISP_SetRdmaPatTgVtt(pstDeviceTimingCfg->u16Vtotal - 1, pstDispCtxCfg);
    HAL_DISP_SetRdmaPatTgHsyncSt(u16HsyncSt, pstDispCtxCfg);
    HAL_DISP_SetRdmaPatTgHsyncEnd(u16HsyncSt + pstDeviceTimingCfg->u16HsyncWidth - 1, pstDispCtxCfg);
    HAL_DISP_SetRdmaPatTgHfdeSt(u16HdeSt, pstDispCtxCfg);
    HAL_DISP_SetRdmaPatTgHfdeEnd(u16HdeSt + pstDeviceTimingCfg->u16Hactive - 1, pstDispCtxCfg);
    HAL_DISP_SetRdmaPatTgHdeSt(u16HdeSt, pstDispCtxCfg);
    HAL_DISP_SetRdmaPatTgHdeEnd(u16HdeSt + pstDeviceTimingCfg->u16Hactive - 1, pstDispCtxCfg);
    HAL_DISP_SetRdmaPatTgHtt(pstDeviceTimingCfg->u16Htotal * 2 - 1, pstDispCtxCfg);
}

static void _HAL_DISP_IF_SetInitWithoutCmdq(DRV_DISP_CTX_Config_t *pstDispCtx)
{
    MI_U8 MVar1;
    MI_U32 u32Mode;
    DRV_DISP_CTX_DeviceContain_t *pDVar2;
    MI_S32 s32UtilityId;

    pDVar2 = pstDispCtx->pstCtxContain->pstDevContain[pstDispCtx->u32ContainIdx];
    s32UtilityId = (MI_S32)pstDispCtx;
    MVar1 = HAL_DISP_GetUtilityIdByDevId(pDVar2->u32DevId,&s32UtilityId);
    if ((MVar1 != 0) && (s32UtilityId == 0))
    {
        u32Mode = HAL_DISP_UTILITY_GetRegAccessMode(0);
        HAL_DISP_UTILITY_SetRegAccessMode(s32UtilityId,0);
        HAL_DISP_SetCmdqIntMask(0xffdf,pstDispCtx);
        HAL_DISP_IRQ_SetDevIntClr(pDVar2->u32DevId,0xfc00);
        HAL_DISP_SetTimeGenStartFlag(0,NULL,pDVar2->u32DevId);
        HAL_DISP_UTILITY_SetRegAccessMode(s32UtilityId,u32Mode);
        g_stInterCfg[pDVar2->u32DevId].bDispPat = 0;
        g_stInterCfg[pDVar2->u32DevId].bRstDisp = 1;
        g_stDispIrqHist.stWorkingStatus.stDevStatus[pDVar2->u32DevId].u8Deviceused = 0;
    }
}

static void _HAL_DISP_IF_SetCscToDefualt(void *pCtx)
{
    HAL_DISP_COLOR_SeletYuvToRgbMatrix(0,E_HAL_DISP_COLOR_YUV_2_RGB_MATRIX_BYPASS,NULL,pCtx);
    HAL_DISP_COLOR_AdjustVideoRGB(0,0x80,0x80,0x80,pCtx);
    HAL_DISP_COLOR_AdjustHCS(0,'2',0x80,0x80,pCtx);
    HAL_DISP_COLOR_AdjustBrightness(0,0x80,0x80,0x80,pCtx);
}

static void _HAL_DISP_IF_SetCscToInit(MI_U32 u32ColorId, MI_DISP_Csc_t *pstCsc, void *pCtx)
{
    MI_U8 u8Id;
    HAL_DISP_PICTURE_Config_t stPictureCfg;

    u8Id = (MI_U8)u32ColorId;
    HAL_DISP_COLOR_SeletYuvToRgbMatrix(u8Id,E_HAL_DISP_COLOR_YUV_2_RGB_MATRIX_HDTV,NULL,pCtx) ;
    HAL_DISP_PICTURE_TransNonLinear(pCtx,pstCsc,NULL,&stPictureCfg);
    HAL_DISP_COLOR_AdjustHCS(u8Id,(MI_U8)stPictureCfg.u16Hue,(MI_U8)stPictureCfg.u16Saturation, (MI_U8)stPictureCfg.u16Contrast,pCtx);
    HAL_DISP_COLOR_AdjustBrightness(u8Id,(MI_U8)stPictureCfg.u16BrightnessR,(MI_U8)stPictureCfg.u16BrightnessG, (MI_U8)stPictureCfg.u16BrightnessB,pCtx);
}

static void _HAL_DISP_IF_SetInterfaceCsc(void *pCtx, MI_U32 u32DevId, MI_DISP_CscMatrix_e enMatrix)
{
    DRV_DISP_CTX_Contain_t *pDVar1;
    DRV_DISP_CTX_DeviceContain_t *pDVar2;
    DRV_DISP_CTX_Config_t *pstDispCtxCfg;

    pstDispCtxCfg = pCtx;
    if ((pCtx == NULL) || (*(int *)((int)pCtx + 0x10) == 0))
        DRV_DISP_CTX_GetDeviceCurCtx(u32DevId,&pstDispCtxCfg);
    if ((((pstDispCtxCfg != NULL) && (pDVar1 = pstDispCtxCfg->pstCtxContain, pDVar1 != NULL)) && (pDVar1->bDevContainUsed[pstDispCtxCfg->u32ContainIdx] != 0)) && ((pDVar2 = pDVar1->pstDevContain[pstDispCtxCfg->u32ContainIdx], pDVar2 != NULL && ((pDVar2->u32Interface & 0x50000) != 0))))
        pDVar2->stDeviceParam.stCsc.eCscMatrix = enMatrix;
}

static void _HAL_DISP_IF_ClkGet(HAL_DISP_CLK_Type_e enType, HAL_DISP_ST_ClkConfig_t *pstClkCfg)
{
    MI_U32 MVar1;
    MI_U8 u8ClkMuxAttr[3] = {1, 1, 0};

    if ((pstClkCfg != NULL) && (HAL_DISP_CLK_GetBasicClkgen(enType,pstClkCfg->bEn + enType,pstClkCfg->u32Rate + enType), u8ClkMuxAttr[enType] == 0))
    {
        MVar1 = HAL_DISP_CLK_MapBasicClkgenToRate(enType,pstClkCfg->u32Rate[enType]);
        pstClkCfg->u32Rate[enType] = MVar1;
    }
}

static void _HAL_DISP_IF_ClkSet(HAL_DISP_CLK_Type_e enType, HAL_DISP_ST_ClkConfig_t *pstClkCfg)
{
    MI_U32 u32ClkRate;
    MI_U8 bEn;
    MI_U8 u8ClkMuxAttr[3] = {1, 1, 0};

    if (pstClkCfg == NULL)
    {
        u32ClkRate = 0;
        bEn = 0;
    }
    else
    {
        bEn = pstClkCfg->bEn[enType];
        u32ClkRate = pstClkCfg->u32Rate[enType];
        if (u8ClkMuxAttr[enType] == 0)
            u32ClkRate = HAL_DISP_CLK_MapBasicClkgenToIdx(enType,u32ClkRate);
    }
    HAL_DISP_CLK_SetBasicClkgen(enType,bEn,u32ClkRate);
}

static void _HAL_DISP_IF_EnsureCmdqIdle(void *pCtx, MI_U32 u32DevId)
{
    MI_BOOL bVar1;
    MI_U8 MVar2;
    MHAL_CMDQ_CmdqInterface_t *pCfg;
    HAL_DISP_UTILITY_CmdqContext_t *pstCmdqCtx;
    DRV_DISP_CTX_Config_t *pstDispCtxCfg = pCtx;

    bVar1 = 0;
    pstCmdqCtx = NULL;
    HAL_DISP_GetCmdqByCtx(pstDispCtxCfg,(void **)&pstCmdqCtx);
    if ((pstCmdqCtx != NULL) && (pCfg = pstCmdqCtx->pvCmdqInf, pCfg != NULL))
    {
        while (MVar2 = HAL_DISP_UTILITY_CheckCmdqIdle((MHAL_CMDQ_CmdqInterface_t *)pstDispCtxCfg), MVar2 == 0)
        {
            MVar2 = HAL_DISP_UTILITY_CheckCmdqIdle(pCfg);
            if (MVar2 == 0)
            {
                HAL_DISP_WaitDeviceVdeStm(NULL,u32DevId,1);
                if (bVar1)
                {
                    HAL_DISP_ClearCmdq(pstDispCtxCfg,E_MI_DISP_REG_ACCESS_CPU);
                    break;
                }
                bVar1 = 1;
            }
            else
                HAL_DISP_UTILITY_W2BYTEMSKByType(0x123c50,0,0x8000,pstCmdqCtx,E_MI_DISP_REG_ACCESS_CPU);
        }
    }
    return;
}

static void _HAL_DISP_IF_DeviceResume(DRV_DISP_CTX_Config_t *pstDispCtxCfg)
{
    DRV_DISP_CTX_DeviceContain_t *pstDeviceContain;
    HAL_DISP_ST_DeviceTimingInfo_t stTime;
    MI_U32 u32ConId;
    MI_U8 u8DevEn = 0;

    for (u32ConId = 0; u32ConId < HAL_DISP_DEVICE_MAX; u32ConId++)
    {
        pstDispCtxCfg->enCtxType = E_DRV_DISP_CTX_TYPE_DEVICE;
        pstDispCtxCfg->u32ContainIdx = u32ConId;
        if (pstDispCtxCfg->pstCtxContain->bDevContainUsed[u32ConId])
        {
            pstDeviceContain = pstDispCtxCfg->pstCtxContain->pstDevContain[u32ConId];
            g_pDispCbTbl[E_HAL_DISP_ST_QUERY_DEVICE_INIT].pSetFunc(pstDispCtxCfg, NULL);
            g_pDispCbTbl[E_HAL_DISP_ST_QUERY_DEVICE_BACKGROUND_COLOR].pSetFunc(pstDispCtxCfg, &pstDeviceContain->u32BgColor);
            if (pstDeviceContain->stGammaParam.bEn)
            {
                g_pDispCbTbl[E_HAL_DISP_ST_QUERY_DEVICE_GAMMA_PARAM].pSetFunc(pstDispCtxCfg, &pstDeviceContain->stGammaParam);
            }
            if (pstDeviceContain->u32Interface)
            {
                g_pDispCbTbl[E_HAL_DISP_ST_QUERY_DEVICE_INTERFACE].pSetFunc(pstDispCtxCfg, &pstDeviceContain->u32Interface);
                stTime.eTimeType = pstDeviceContain->eTimeType;
                CamOsMemcpy(&stTime.stDeviceTimingCfg, &pstDeviceContain->stDevTimingCfg, sizeof(HAL_DISP_ST_DeviceTimingConfig_t));
                g_pDispCbTbl[E_HAL_DISP_ST_QUERY_DEVICE_OUTPUTTIMING].pSetFunc(pstDispCtxCfg, &stTime);
                u8DevEn = pstDeviceContain->bEnable;
                g_pDispCbTbl[E_HAL_DISP_ST_QUERY_DEVICE_ENABLE].pSetFunc(pstDispCtxCfg, &u8DevEn);
                g_pDispCbTbl[E_HAL_DISP_ST_QUERY_PNL_UNIFIED_PARAM_SET].pSetFunc(pstDispCtxCfg, &pstDeviceContain->stPnlUdParamCfg);
            }
            g_pDispCbTbl[E_HAL_DISP_ST_QUERY_DEVICE_PARAM].pSetFunc(pstDispCtxCfg, &pstDeviceContain->stDeviceParam);
        }
    }
}

static HAL_DISP_ST_QueryRet_e _HAL_DISP_IF_GetInfoDeviceInit(void *pCtx, void *pCfg)
{
    HAL_DISP_ST_QueryRet_e enRet = E_HAL_DISP_ST_QUERY_RET_OK;
    DRV_DISP_CTX_Config_t *pstDispCtxCfg = (DRV_DISP_CTX_Config_t *)pCtx;
    DRV_DISP_CTX_DeviceContain_t *pstDevContain;
    void *pvCmdqCtx = NULL;
    MI_U32 u32UtilityId;

    pstDevContain = pstDispCtxCfg->pstCtxContain->pstDevContain[pstDispCtxCfg->u32ContainIdx];
    if (HAL_DISP_GetUtilityIdByDevId(pstDevContain->u32DevId, (MI_S32 *)&u32UtilityId) == 0)
    {
        return enRet;
    }
    if (HAL_DISP_UTILITY_Init(u32UtilityId) == 0)
    {
        return E_HAL_DISP_ST_QUERY_RET_CFGERR;
    }
    if (HAL_DISP_UTILITY_GetCmdqContext(&pvCmdqCtx, u32UtilityId) == 0)
    {
        return E_HAL_DISP_ST_QUERY_RET_CFGERR;
    }
    if (pvCmdqCtx)
    {
        pstDispCtxCfg->pstCtxContain->pstHalHwContain->pvCmdqCtx[u32UtilityId] = pvCmdqCtx;
        pstDevContain->stDeviceParam.u32Gain = 50;
        pstDevContain->stDeviceParam.stCsc.u32Contrast = 50;
        pstDevContain->stDeviceParam.stCsc.u32Hue = 50;
        pstDevContain->stDeviceParam.stCsc.u32Saturation = 50;
        pstDevContain->stDeviceParam.stCsc.u32Luma = 50;
        pstDevContain->stDeviceParam.stCsc.eCscMatrix = E_MI_DISP_CSC_MATRIX_BT709_TO_RGB_PC;
        pstDevContain->stDeviceParam.u32Sharpness = 50;
        pstDevContain->u32BgColor = 0;
        HAL_DISP_CLK_InitGpCtrlCfg(pstDispCtxCfg);
        enRet = E_HAL_DISP_ST_QUERY_RET_OK;
    }
    else
    {
        enRet = E_HAL_DISP_ST_QUERY_RET_CFGERR;
    }
    return enRet;
}

static void _HAL_DISP_IF_SetDeviceInit(void *pCtx, void *pCfg)
{
    MI_U8 MVar1;
    DRV_DISP_CTX_DeviceContain_t *pDVar2;
    HAL_DISP_UTILITY_CmdqContext_t *pstCmdqCtx;
    DRV_DISP_CTX_Config_t *pstDispCtx = pCtx;

    pstCmdqCtx = NULL;
    pDVar2 = pstDispCtx->pstCtxContain->pstDevContain[pstDispCtx->u32ContainIdx];
    HAL_DISP_GetCmdqByCtx(pstDispCtx,(void **)&pstCmdqCtx);
    if (pstCmdqCtx != NULL)
    {
        _HAL_DISP_IF_SetInitWithoutCmdq(pstDispCtx);
        HAL_DISP_SetDispMux(pstDispCtx);
        HAL_DISP_SetFrameColor(0,0,0,pstDispCtx);
        HAL_DISP_COLOR_InitVar(pstDispCtx);
        HAL_DISP_COLOR_SetColorCorrectMatrix(0,g_stVideoColorCorrectionMatrix,pstDispCtx);
        _HAL_DISP_IF_SetCscToDefualt(pstDispCtx);
        g_stInterCfg[pDVar2->u32DevId].bCscEn = 1;
        g_stInterCfg[pDVar2->u32DevId].u8CscMd = 1;
        MVar1 = HAL_DISP_PICTURE_IsPqUpdate(pDVar2->u32DevId);
        if (MVar1 == 0)
        {
            _HAL_DISP_IF_SetCscToInit((u32)g_stInterCfg[pDVar2->u32DevId].u8ColorId,&pDVar2->stDeviceParam.stCsc,pstDispCtx) ;
        }
        else
            HAL_DISP_PICTURE_ApplyPqConfig(pstDispCtx);
        HAL_DISP_SetFixedCsc(pstDispCtx);
    }
}

static HAL_DISP_ST_QueryRet_e _HAL_DISP_IF_GetInfoDeviceDeInit(void *pCtx, void *pCfg)
{
    HAL_DISP_ST_QueryRet_e enRet;
    DRV_DISP_CTX_Config_t *pstDispCtxCfg = (DRV_DISP_CTX_Config_t *)pCtx;
    DRV_DISP_CTX_DeviceContain_t *pstDevContain;
    MI_U32 u32UtilityId;

    pstDevContain = pstDispCtxCfg->pstCtxContain->pstDevContain[pstDispCtxCfg->u32ContainIdx];
    HAL_DISP_CLK_DeInitGpCtrlCfg(pstDispCtxCfg);
    if (HAL_DISP_GetUtilityIdByDevId(pstDevContain->u32DevId, (MI_S32 *)&u32UtilityId))
    {
        if (HAL_DISP_UTILITY_DeInit(u32UtilityId) == 0)
        {
            enRet = E_HAL_DISP_ST_QUERY_RET_CFGERR;
        }
        else
        {
            enRet = E_HAL_DISP_ST_QUERY_RET_OK;
            pstDispCtxCfg->pstCtxContain->pstHalHwContain->pvCmdqCtx[u32UtilityId] = NULL;
        }
    }
    else
    {
        enRet = E_HAL_DISP_ST_QUERY_RET_OK;
    }
    return enRet;
}

static void _HAL_DISP_IF_SetDeviceDeInit(void *pCtx, void *pCfg)
{
    if (g_stDispIrqHist.stWorkingStatus.stDevStatus[0].u8Deviceused != 0)
    {
        HAL_DISP_SetSwReset(1,NULL,0);
        g_stDispIrqHist.stWorkingStatus.stDevStatus[0].u8Deviceused = 0;
    }
}

static HAL_DISP_ST_QueryRet_e _HAL_DISP_IF_GetInfoDeviceEnable(void *pCtx, void *pCfg)
{
    *(u8 *)(*(int *)(*(int *)((int)pCtx + 0x10) + *(int *)((int)pCtx + 4) * 4 + 4) + 4) = *(u8 *)pCfg;
    return E_HAL_DISP_ST_QUERY_RET_OK;
}

static void _HAL_DISP_IF_SetDeviceEnable(void *pCtx, void *pCfg)
{
    MI_U8 MVar1;
    DRV_DISP_CTX_DeviceContain_t *pDVar2;
    MI_BOOL u8Val;
    DRV_DISP_CTX_Config_t *pstDispCtx = pCtx;

    MVar1 = *(MI_U8 *)pCfg;
    u8Val = MVar1 == 0;
    pDVar2 = pstDispCtx->pstCtxContain->pstDevContain[pstDispCtx->u32ContainIdx];
    g_stInterCfg[pDVar2->u32DevId].bRstDisp = u8Val;
    g_stDispIrqHist.stWorkingStatus.stDevStatus[pDVar2->u32DevId].u8Deviceused = MVar1;
    if (u8Val)
        HAL_DISP_SetTimeGenStartFlag(0,pstDispCtx,pDVar2->u32DevId);
    HAL_DISP_SetTgenModeEn();
    HAL_DISP_SetSwReset(1,pstDispCtx,pDVar2->u32DevId);
    HAL_DISP_SetSwReset(u8Val,pstDispCtx,pDVar2->u32DevId);
}

static HAL_DISP_ST_QueryRet_e _HAL_DISP_IF_GetInfoDeviceBackGroundColor(void *pCtx, void *pCfg)
{
    *(u32 *)(*(int *)(*(int *)((int)pCtx + 0x10) + *(int *)((int)pCtx + 4) * 4 + 4) + 8) = *(u32 *)pCfg;
    return E_HAL_DISP_ST_QUERY_RET_OK;
}

static void _HAL_DISP_IF_SetDeviceBackGroundColor(void *pCtx, void *pCfg)
{
    u32 uVar1;

    uVar1 = *(u32 *)pCfg;
    HAL_DISP_SetFrameColor((MI_U8)uVar1,(MI_U8)((u32)uVar1 >> 8),(MI_U8)((u32)uVar1 >> 0x10),pCtx);
    HAL_DISP_SetFrameColorForce(*(s8 *)(*(int *)((int)pCtx + 0x10) + 0x20) != 0,pCtx);
}

static HAL_DISP_ST_QueryRet_e _HAL_DISP_IF_GetInfoDeviceInterface(void *pCtx, void *pCfg)
{
    HAL_DISP_ST_QueryRet_e enRet = E_HAL_DISP_ST_QUERY_RET_OK;
    DRV_DISP_CTX_Config_t *pstDispCtxCfg = (DRV_DISP_CTX_Config_t *)pCtx;
    MI_U32 *pu32Interface = (MI_U32 *)pCfg;
    DRV_DISP_CTX_DeviceContain_t *pstDevContain;

    pstDevContain = pstDispCtxCfg->pstCtxContain->pstDevContain[pstDispCtxCfg->u32ContainIdx];
    if (*pu32Interface & HAL_DISP_INTF_NOT_SUPPORT)
    {
        enRet = E_HAL_DISP_ST_QUERY_RET_CFGERR;
    }
    else
    {
        MI_U8 i, u8Cnt = 0;

        for (i = 0; i < 32; i++)
        {
            if (*pu32Interface & (1 << i))
            {
                u8Cnt++;
            }
        }
        if (u8Cnt > 1)
        {
            enRet = E_HAL_DISP_ST_QUERY_RET_CFGERR;
        }
        else
        {
            pstDevContain->u32Interface = *pu32Interface;
        }
    }
    return enRet;
}

static void _HAL_DISP_IF_SetDeviceInterface(void *pCtx, void *pCfg)
{
    DRV_DISP_CTX_DeviceContain_t *pDVar1;
    MI_U32 MVar2;
    u32 uVar3;
    u8 *puVar4;
    DRV_DISP_CTX_Config_t *pstDispCtxCfg = pCtx;

    pDVar1 = pstDispCtxCfg->pstCtxContain->pstDevContain[pstDispCtxCfg->u32ContainIdx];
    MVar2 = pDVar1->u32Interface;
    puVar4 = pstDispCtxCfg->pstCtxContain->pstHalHwContain->pvClkGpCtrl[pDVar1->u32DevId];
    if ((MVar2 == 0x10000) || (MVar2 == 0x40000))
    {
        *puVar4 = 1;
        uVar3 = 2;
    }
    else
    {
        uVar3 = 0;
        *puVar4 = 0;
    }
    *(u32 *)(puVar4 + 4) = uVar3;
    HAL_DISP_CLK_SetGpCtrlCfg(pstDispCtxCfg);
}

static HAL_DISP_ST_QueryRet_e _HAL_DISP_IF_GetInfoDeviceOutputTiming(void *pCtx, void *pCfg)
{
    HAL_DISP_ST_QueryRet_e enRet = E_HAL_DISP_ST_QUERY_RET_OK;
    DRV_DISP_CTX_Config_t *pstDispCtxCfg = (DRV_DISP_CTX_Config_t *)pCtx;
    HAL_DISP_ST_DeviceTimingInfo_t *pstDeviceTimingInfo = (HAL_DISP_ST_DeviceTimingInfo_t *)pCfg;
    DRV_DISP_CTX_DeviceContain_t *pstDevContain;

    pstDevContain = pstDispCtxCfg->pstCtxContain->pstDevContain[pstDispCtxCfg->u32ContainIdx];
    pstDevContain->eTimeType = pstDeviceTimingInfo->eTimeType;
    CamOsMemcpy(&pstDevContain->stDevTimingCfg, &pstDeviceTimingInfo->stDeviceTimingCfg, sizeof(HAL_DISP_ST_DeviceTimingConfig_t));
    return enRet;
}

static void _HAL_DISP_IF_SetDeviceOutputTiming(void *pCtx, void *pCfg)
{
    DRV_DISP_CTX_Config_t *pstDispCtxCfg = pCtx;

    _HAL_DISP_IF_SetTgenResetSt(pstDispCtxCfg);
    _HAL_DISP_IF_SetTgenConfig(pstDispCtxCfg);
    _HAL_DISP_IF_SetRdmaPatTg(pstDispCtxCfg);
    _HAL_DISP_IF_SetTgenResetEnd(pstDispCtxCfg);
    _HAL_DISP_IF_SetTgenFwVtt(pstDispCtxCfg);
}

static HAL_DISP_ST_QueryRet_e _HAL_DISP_IF_GetInfoDeviceParam(void *pCtx, void *pCfg)
{
    HAL_DISP_ST_QueryRet_e HVar1;
    MI_DISP_CscMatrix_e MVar2;
    DRV_DISP_CTX_DeviceContain_t *pDVar3;
    DRV_DISP_CTX_Config_t *pstDispCtxCfg = pCtx;
    HAL_DISP_ST_DeviceParam_t *pstDevParm = pCfg;

    MVar2 = pstDevParm->stCsc.eCscMatrix;
    if ((MVar2 == E_MI_DISP_CSC_MATRIX_BYPASS) || (MVar2 - E_MI_DISP_CSC_MATRIX_BT601_TO_RGB_PC < 2))
    {
        pDVar3 = pstDispCtxCfg->pstCtxContain->pstDevContain[pstDispCtxCfg->u32ContainIdx];
        CamOsMemcpy(&pDVar3->stDeviceParam.stCsc,&pstDevParm->stCsc,0x14);
        HVar1 = E_HAL_DISP_ST_QUERY_RET_OK;
        pDVar3->stDeviceParam.u32Sharpness = pstDevParm->u32Sharpness;
    }
    else
        HVar1 = E_HAL_DISP_ST_QUERY_RET_CFGERR;
    return HVar1;
}

static void _HAL_DISP_IF_SetDeviceParam(void *pCtx, void *pCfg)
{
    HAL_DISP_ST_DeviceParam_t *pstDevParm = (HAL_DISP_ST_DeviceParam_t *)pCfg;
    HAL_DISP_PICTURE_Config_t stPictureCfg;

    if (HAL_DISP_PICTURE_TransNonLinear(pCtx, &pstDevParm->stCsc, &pstDevParm->u32Sharpness, &stPictureCfg))
    {
        HAL_DISP_PICTURE_SetConfig(pstDevParm->stCsc.eCscMatrix, &stPictureCfg, pCtx);
    }
    else
    {
    }
}

static HAL_DISP_ST_QueryRet_e _HAL_DISP_IF_GetInfoDevicDisplayInfo(void *pCtx, void *pCfg)
{
    HAL_DISP_ST_QueryRet_e enRet = E_HAL_DISP_ST_QUERY_RET_OK;
    DRV_DISP_CTX_Config_t *pstDispCtxCfg = (DRV_DISP_CTX_Config_t *)pCtx;
    DRV_DISP_CTX_DeviceContain_t *pstDevContain;
    HAL_DISP_ST_DeviceTimingConfig_t *pstDevTimingCfg;
    MHAL_DISP_DisplayInfo_t *pstDisplayInfo = (MHAL_DISP_DisplayInfo_t *)pCfg;

    pstDevContain = pstDispCtxCfg->pstCtxContain->pstDevContain[pstDispCtxCfg->u32ContainIdx];
    pstDevTimingCfg = &pstDevContain->stDevTimingCfg;
    pstDisplayInfo->u16Htotal = pstDevTimingCfg->u16Htotal;
    pstDisplayInfo->u16Vtotal = pstDevTimingCfg->u16Vtotal;
    pstDisplayInfo->u16HdeStart = pstDevTimingCfg->u16Hstart;
    pstDisplayInfo->u16VdeStart = pstDevTimingCfg->u16Vstart;
    pstDisplayInfo->u16Width = pstDevTimingCfg->u16Hactive;
    pstDisplayInfo->u16Height = pstDevTimingCfg->u16Vactive;
    pstDisplayInfo->bInterlaceMode = 0;
    pstDisplayInfo->bYuvOutput = 0;
    return enRet;
}

static void _HAL_DISP_IF_SetDeviceDisplayInfo(void *pCtx, void *pCfg)
{
}

static void _HAL_DISP_IF_VidLayerResume(void *pCtx)
{
    DRV_DISP_CTX_VideoLayerContain_t *pDVar1;
    MI_U8 bEnable;
    DRV_DISP_CTX_Config_t *pstDispCtxCfg = pCtx;

    pstDispCtxCfg->enCtxType = E_DRV_DISP_CTX_TYPE_VIDLAYER;
    pstDispCtxCfg->u32ContainIdx = 0;
    if ((pstDispCtxCfg->pstCtxContain->bVidLayerContainUsed[0] != 0) && (pDVar1 = pstDispCtxCfg->pstCtxContain->pstVidLayerContain[0], pDVar1->pstDevCtx != NULL))
    {
        (*g_pDispCbTbl[0x10].pSetFunc)(pstDispCtxCfg,NULL);
        if (pDVar1->stAttr.stVidLayerDispWin.u16Width != 0)
            (*g_pDispCbTbl[0x12].pSetFunc)(pstDispCtxCfg,&pDVar1->stAttr);
        (*g_pDispCbTbl[0xf].pSetFunc)(pstDispCtxCfg,&bEnable);
    }
}

static HAL_DISP_ST_QueryRet_e _HAL_DISP_IF_GetInfoVidLayerInit(void *pCtx, void *pCfg)
{
    return E_HAL_DISP_ST_QUERY_RET_OK;
}

static void _HAL_DISP_IF_SetVidLayerInit(void *pCtx, void *pCfg)
{
}

static HAL_DISP_ST_QueryRet_e _HAL_DISP_IF_GetInfoVidLayerEnable(void *pCtx, void *pCfg)
{
    return E_HAL_DISP_ST_QUERY_RET_NONEED;
}

static void _HAL_DISP_IF_SetVidLayerEnable(void *pCtx, void *pCfg)
{
}

static HAL_DISP_ST_QueryRet_e _HAL_DISP_IF_GetInfoVidLayerBind(void *pCtx, void *pCfg)
{
    HAL_DISP_ST_QueryRet_e HVar1;
    DRV_DISP_CTX_VideoLayerContain_t *pDVar2;
    DRV_DISP_CTX_DeviceContain_t *pDVar3;
    DRV_DISP_CTX_Config_t *pstDispVideoLayerCtx = pCtx;
    DRV_DISP_CTX_Config_t *pstDispDevCtx = pCfg;

    if ((pstDispDevCtx->enCtxType == E_DRV_DISP_CTX_TYPE_DEVICE) && (pstDispVideoLayerCtx->enCtxType == E_DRV_DISP_CTX_TYPE_VIDLAYER))
    {
        pDVar2 = pstDispVideoLayerCtx->pstCtxContain->pstVidLayerContain[pstDispVideoLayerCtx->u32ContainIdx];
        HVar1 = E_HAL_DISP_ST_QUERY_RET_CFGERR;
        if (pDVar2->pstDevCtx == NULL)
        {
            pDVar3 = pstDispDevCtx->pstCtxContain->pstDevContain[pstDispDevCtx->u32ContainIdx];
            if ((pDVar3->u32DevId != 0) || (pDVar2->eVidLayerType == E_MI_DISP_VIDEOLAYER_SINGLEWIN))
            {
                pDVar2->pstDevCtx = pDVar3;
                HVar1 = E_HAL_DISP_ST_QUERY_RET_OK;
                pDVar3->pstVidLayeCtx[pDVar2->eVidLayerType] = pDVar2;
                pDVar3->eBindVideoLayer = pDVar3->eBindVideoLayer | 1 << (pDVar2->eVidLayerType & 0xff);
            }
        }
    }
    else
        HVar1 = E_HAL_DISP_ST_QUERY_RET_CFGERR;
    return HVar1;
}

static void _HAL_DISP_IF_SetVidLayerBind(void *pCtx, void *pCfg)
{
}

static HAL_DISP_ST_QueryRet_e _HAL_DISP_IF_GetInfoVidLayerUnBind(void *pCtx, void *pCfg)
{
    HAL_DISP_ST_QueryRet_e enRet = E_HAL_DISP_ST_QUERY_RET_OK;
    DRV_DISP_CTX_Config_t *pstDispVideoLayerCtx = (DRV_DISP_CTX_Config_t *)pCtx;
    DRV_DISP_CTX_Config_t *pstDispDevCtx = (DRV_DISP_CTX_Config_t *)pCfg;
    DRV_DISP_CTX_DeviceContain_t *pstDevContain;
    DRV_DISP_CTX_VideoLayerContain_t *pstVidLayerContain;

    pstDevContain = pstDispDevCtx->pstCtxContain->pstDevContain[pstDispDevCtx->u32ContainIdx];
    pstVidLayerContain = pstDispVideoLayerCtx->pstCtxContain->pstVidLayerContain[pstDispVideoLayerCtx->u32ContainIdx];
    if (pstDispDevCtx->enCtxType == E_DRV_DISP_CTX_TYPE_DEVICE && pstDispVideoLayerCtx->enCtxType == E_DRV_DISP_CTX_TYPE_VIDLAYER)
    {
        if (pstVidLayerContain->pstDevCtx == pstDevContain)
        {
            pstDevContain->eBindVideoLayer &= ~(1 << pstVidLayerContain->eVidLayerType);
        }
        else
        {
            enRet = E_HAL_DISP_ST_QUERY_RET_CFGERR;
        }
    }
    else
    {
        enRet = E_HAL_DISP_ST_QUERY_RET_CFGERR;
    }
    return enRet;
}

static void _HAL_DISP_IF_SetVidLayerUnBind(void *pCtx, void *pCfg)
{
    DRV_DISP_CTX_Config_t *pstDispVideoLayerCtx = (DRV_DISP_CTX_Config_t *)pCtx;
    DRV_DISP_CTX_Config_t *pstDispDevCtx = (DRV_DISP_CTX_Config_t *)pCfg;
    DRV_DISP_CTX_DeviceContain_t *pstDevContain;
    DRV_DISP_CTX_VideoLayerContain_t *pstVidLayerContain;

    pstDevContain = pstDispDevCtx->pstCtxContain->pstDevContain[pstDispDevCtx->u32ContainIdx];
    pstVidLayerContain = pstDispVideoLayerCtx->pstCtxContain->pstVidLayerContain[pstDispVideoLayerCtx->u32ContainIdx];
    pstVidLayerContain->pstDevCtx = NULL;
    pstDevContain->pstVidLayeCtx[pstVidLayerContain->eVidLayerType] = NULL;
}

static HAL_DISP_ST_QueryRet_e _HAL_DISP_IF_GetInfoVidLayerAttr(void *pCtx, void *pCfg)
{
    return _HAL_DISP_IF_GetInfoVidLayerEnable(pCtx, pCfg);
}


static void _HAL_DISP_IF_SetVidLayerAttr(void *pCtx, void *pCfg)
{
}

static HAL_DISP_ST_QueryRet_e _HAL_DISP_IF_GetInfoVidLayerPriority(void *pCtx, void *pCfg)
{
    return _HAL_DISP_IF_GetInfoVidLayerEnable(pCtx, pCfg);
}


static void _HAL_DISP_IF_SetVidLayerPriority(void *pCtx, void *pCfg)
{
}

static void _HAL_DISP_IF_InportResume(void *pCtx)
{
    DRV_DISP_CTX_InputPortContain_t *pDVar1;
    DRV_DISP_CTX_Config_t *pstDispCtxCfg = pCtx;

    pstDispCtxCfg->enCtxType = E_DRV_DISP_CTX_TYPE_INPUTPORT;
    pstDispCtxCfg->u32ContainIdx = 0;
    if ((pstDispCtxCfg->pstCtxContain->bInputPortContainUsed[0] != 0) && (pDVar1 = pstDispCtxCfg->pstCtxContain->pstInputPortContain[0], pDVar1->stAttr.u16SrcWidth != 0))
    {
        (*g_pDispCbTbl[0x19].pSetFunc)(pstDispCtxCfg,&pDVar1->stAttr);
        return;
    }
}

static HAL_DISP_ST_QueryRet_e _HAL_DISP_IF_GetInfoInputPortInit(void *pCtx, void *pCfg)
{
    return _HAL_DISP_IF_GetInfoVidLayerInit(pCtx, pCfg);
}


static void _HAL_DISP_IF_SetInputPortInit(void *pCtx, void *pCfg)
{
}

static HAL_DISP_ST_QueryRet_e _HAL_DISP_IF_GetInfoInputPortEnable(void *pCtx, void *pCfg)
{
    HAL_DISP_ST_QueryRet_e enRet = E_HAL_DISP_ST_QUERY_RET_OK;
    DRV_DISP_CTX_Config_t *pstDispCtxCfg = (DRV_DISP_CTX_Config_t *)pCtx;
    MI_U8 *pbEnable = (MI_U8 *)pCfg;
    DRV_DISP_CTX_InputPortContain_t *pstInputPortContain;
    DRV_DISP_CTX_VideoLayerContain_t *pstVidLayerContain;

    pstInputPortContain = pstDispCtxCfg->pstCtxContain->pstInputPortContain[pstDispCtxCfg->u32ContainIdx];
    pstVidLayerContain = (DRV_DISP_CTX_VideoLayerContain_t *)pstInputPortContain->pstVidLayerContain;
    if (pstInputPortContain->bEnInPort == 0 && *pbEnable == 1)
    {
        pstInputPortContain->u16FlipFrontPorchCnt = 0;
    }
    pstInputPortContain->bEnInPort = *pbEnable;
    if (pstInputPortContain->u32PortId > HAL_DISP_INPUTPORT_MAX)
    {
        enRet = E_HAL_DISP_ST_QUERY_RET_NOTSUPPORT;
    }
    return enRet;
}

static void _HAL_DISP_IF_SetInputPortEnable(void *pCtx, void *pCfg)
{
    HAL_DISP_SetSgRdmaEn(pCtx,pCfg);
}

static HAL_DISP_ST_QueryRet_e _HAL_DISP_IF_GetInfoInputPortAttr(void *pCtx, void *pCfg)
{
    HAL_DISP_ST_QueryRet_e enRet = E_HAL_DISP_ST_QUERY_RET_OK;
    DRV_DISP_CTX_Config_t *pstDispCtxCfg = (DRV_DISP_CTX_Config_t *)pCtx;
    MI_DISP_InputPortAttr_t *pstHalInputPortCfg = (MI_DISP_InputPortAttr_t *)pCfg;
    DRV_DISP_CTX_InputPortContain_t *pstInputPortContain;
    DRV_DISP_CTX_VideoLayerContain_t *pstVidLayerContain;

    pstInputPortContain = pstDispCtxCfg->pstCtxContain->pstInputPortContain[pstDispCtxCfg->u32ContainIdx];
    pstVidLayerContain = (DRV_DISP_CTX_VideoLayerContain_t *)pstInputPortContain->pstVidLayerContain;
    CamOsMemcpy(&pstInputPortContain->stAttr, pstHalInputPortCfg, sizeof(MI_DISP_InputPortAttr_t));
    if (pstInputPortContain->u32PortId > HAL_DISP_INPUTPORT_MAX)
    {
        enRet = E_HAL_DISP_ST_QUERY_RET_NOTSUPPORT;
    }
    return enRet;
}

static void _HAL_DISP_IF_SetInputPortAttr(void *pCtx, void *pCfg)
{
    DRV_DISP_CTX_DeviceContain_t *pDVar1;
    MI_U16 MVar2;
    MI_U16 u16Val;
    DRV_DISP_CTX_Config_t *pstDispCtxCfg = pCtx;
    MI_DISP_InputPortAttr_t *pstHalInputPortCfg = pCfg;

    pDVar1 = pstDispCtxCfg->pstCtxContain->pstDevContain[pstDispCtxCfg->u32ContainIdx];
    if (pDVar1->u32Interface == 0x40000)
    {
        MVar2 = pDVar1->stDevTimingCfg.u16Htotal - pDVar1->stDevTimingCfg.u16Hactive;
    }
    else
        MVar2 = pDVar1->stDevTimingCfg.u16Hstart;
    MVar2 = MVar2 + pstHalInputPortCfg->stDispWin.u16X;
    u16Val = pDVar1->stDevTimingCfg.u16Vstart + pstHalInputPortCfg->stDispWin.u16Y;
    HAL_DISP_SetTgenVdeSt(u16Val,pstDispCtxCfg);
    HAL_DISP_SetTgenVdeEnd((u16Val + pstHalInputPortCfg->stDispWin.u16Height) - 1,pstDispCtxCfg);
    HAL_DISP_SetTgenHdeSt(MVar2,pstDispCtxCfg);
    HAL_DISP_SetTgenHdeEnd((MVar2 + pstHalInputPortCfg->stDispWin.u16Width) - 1,pstDispCtxCfg);
}

static HAL_DISP_ST_QueryRet_e _HAL_DISP_IF_GetInfoInputPortFlip(void *pCtx, void *pCfg)
{
    HAL_DISP_ST_QueryRet_e HVar1;
    MI_U32 *pMVar2;
    MI_SYS_PixelFormat_e MVar3;
    MI_U32 MVar4;
    MI_PHY *pMVar5;
    int iVar7;
    DRV_DISP_CTX_InputPortContain_t *pDVar8;
    MI_PHY *pMVar6;
    DRV_DISP_CTX_Config_t *pstDispCtxCfg = pCtx;
    MI_DISP_IMPL_MhalVideoFrameData_t *pstFramedata = pCfg;

    pDVar8 = pstDispCtxCfg->pstCtxContain->pstInputPortContain[pstDispCtxCfg->u32ContainIdx];
    CamOsMemcpy(&pDVar8->stFrameData,pstFramedata,0x38);
    HVar1 = E_HAL_DISP_ST_QUERY_RET_OK;
    pMVar2 = pDVar8->stFrameData.au32Stride;
    pMVar5 = pDVar8->stFrameData.aPhyAddr;
    do
    {
        pMVar6 = pMVar5 + 1;
        if ((*pMVar5 & 0xf) != 0)
            HVar1 = E_HAL_DISP_ST_QUERY_RET_CFGERR;
        pMVar5 = pMVar6;
    } while (pMVar6 != (MI_PHY *)pMVar2);
    iVar7 = 0;
    do
    {
        if (iVar7 == 0)
        {
            MVar3 = pstFramedata->ePixelFormat;
            if ((MVar3 == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV) || (MVar3 - E_MI_SYS_PIXEL_FRAME_YUV422_UYVY < 3))
            {
                MVar4 = pDVar8->stFrameData.au32Stride[0] >> 1;
            }
            else
            {
                if (2 < MVar3 - E_MI_SYS_PIXEL_FRAME_ARGB8888)
                    goto LAB_60012c38;
                MVar4 = pDVar8->stFrameData.au32Stride[0] >> 2;
            }
            pDVar8->stFrameData.au32Stride[0] = MVar4;
        }
    LAB_60012c38:
        if ((pstFramedata->ePixelFormat - E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR < 2) && (iVar7 != 0))
            pMVar2[iVar7] = pMVar2[iVar7] << 1;
        iVar7 = iVar7 + 1;
        if (iVar7 == 3)
            return HVar1;
    } while ( 1 );
}

static void _HAL_DISP_IF_SetInputPortFlip(void *pCtx, void *pCfg)
{
    HAL_DISP_SetInputPortCrop(pCtx);
    HAL_DISP_SetSgRdmaCfg(*(MI_SYS_PixelFormat_e *)pCfg,pCtx);
    HAL_DISP_SetSgRdmaSize(*(MI_SYS_PixelFormat_e *)pCfg,pCtx);
    HAL_DISP_SetSgRdmaBufConfig(pCtx);
    HAL_DISP_SetSgRdmaFifoPush(pCtx);
}

static HAL_DISP_ST_QueryRet_e _HAL_DISP_IF_GetInfoInputPortCrop(void *pCtx, void *pCfg)
{
    HAL_DISP_ST_QueryRet_e enRet = E_HAL_DISP_ST_QUERY_RET_OK;
    DRV_DISP_CTX_Config_t *pstDispCtxCfg = (DRV_DISP_CTX_Config_t *)pCtx;
    MI_DISP_VidWinRect_t *pstHalInputPortCfg = (MI_DISP_VidWinRect_t *)pCfg;
    DRV_DISP_CTX_InputPortContain_t *pstInputPortContain;

    pstInputPortContain = pstDispCtxCfg->pstCtxContain->pstInputPortContain[pstDispCtxCfg->u32ContainIdx];
    if (pstHalInputPortCfg->u16Width != pstInputPortContain->stAttr.stDispWin.u16Width
        || pstHalInputPortCfg->u16Height != pstInputPortContain->stAttr.stDispWin.u16Height)
    {
        enRet = E_HAL_DISP_ST_QUERY_RET_CFGERR;
    }
    else
    {
        CamOsMemcpy(&pstInputPortContain->stCrop, pstHalInputPortCfg, sizeof(MI_DISP_VidWinRect_t));
    }
    return enRet;
}

static void _HAL_DISP_IF_SetInputPortCrop(void *pCtx, void *pCfg)
{
}

static HAL_DISP_ST_QueryRet_e _HAL_DISP_IF_GetInfoClkGet(void *pCtx, void *pCfg)
{
    *(u32 *)((int)pCfg + 0x10) = 3;
    _HAL_DISP_IF_ClkGet(E_HAL_DISP_CLK_FCLK,pCfg);
    _HAL_DISP_IF_ClkGet(E_HAL_DISP_CLK_DISP_PIXEL_0,pCfg);
    _HAL_DISP_IF_ClkGet(E_HAL_DISP_CLK_DISPPLL_CLK,pCfg);
    return E_HAL_DISP_ST_QUERY_RET_OK;
}

static void _HAL_DISP_IF_SetClkGet(void *pCtx, void *pCfg)
{
}

static HAL_DISP_ST_QueryRet_e _HAL_DISP_IF_GetInfoDrvTurningSet(void *pCtx, void *pCfg)
{
    return E_HAL_DISP_ST_QUERY_RET_NOTSUPPORT;
}

static void _HAL_DISP_IF_SetDrvTurningSet(void *pCtx, void *pCfg)
{
}

static HAL_DISP_ST_QueryRet_e _HAL_DISP_IF_GetInfoDrvTurningGet(void *pCtx, void *pCfg)
{
    return _HAL_DISP_IF_GetInfoDrvTurningSet(pCtx, pCfg);
}


static void _HAL_DISP_IF_SetDrvTurningGet(void *pCtx, void *pCfg)
{
}

static HAL_DISP_ST_QueryRet_e _HAL_DISP_IF_GetInfoDbgmgGet(void *pCtx, void *pCfg)
{
    HAL_DISP_UTILITY_CmdqContext_t *pstCmdqCtx;

    pstCmdqCtx = NULL;
    HAL_DISP_GetCmdqByCtx(pCtx,(void **)&pstCmdqCtx);
    CamProcSeqPrintf(*(void **)((int)pCfg + 4),"Cmdq_%d:: WaitCnt:%d, FlipCnt:%d\n", pstCmdqCtx->s32UtilityId,(u32)pstCmdqCtx->u16WaitDoneCnt, (u32)pstCmdqCtx->u16RegFlipCnt);
    return E_HAL_DISP_ST_QUERY_RET_OK;
}

static void _HAL_DISP_IF_SetDbgmgGet(void *pCtx, void *pCfg)
{
}

static HAL_DISP_ST_QueryRet_e _HAL_DISP_IF_GetInfoClkSet(void *pCtx, void *pCfg)
{
    return (u32)(*(int *)((int)pCfg + 0x10) != 3);
}

static void _HAL_DISP_IF_SetClkSet(void *pCtx, void *pCfg)
{
    _HAL_DISP_IF_ClkSet(E_HAL_DISP_CLK_FCLK,pCfg);
    _HAL_DISP_IF_ClkSet(E_HAL_DISP_CLK_DISP_PIXEL_0,pCfg);
    _HAL_DISP_IF_ClkSet(E_HAL_DISP_CLK_DISPPLL_CLK,pCfg);
}

static HAL_DISP_ST_QueryRet_e _HAL_DISP_IF_GetInfoRegAccess(void *pCtx, void *pCfg)
{
    HAL_DISP_ST_QueryRet_e enRet = E_HAL_DISP_ST_QUERY_RET_OK;
    DRV_DISP_CTX_Config_t *pstDispCtxCfg = (DRV_DISP_CTX_Config_t *)pCtx;
    void *pstCmdqCtx = NULL;

    if (HAL_DISP_GetCmdqByCtx(pstDispCtxCfg, &pstCmdqCtx))
    {
    }
    else
    {
        enRet = E_HAL_DISP_ST_QUERY_RET_CFGERR;
    }
    return enRet;
}

static void _HAL_DISP_IF_SetRegAccess(void *pCtx, void *pCfg)
{
    HAL_DISP_UTILITY_CmdqContext_t *pstCmdqCtx;

    pstCmdqCtx = NULL;
    HAL_DISP_GetCmdqByCtx(pCtx,(void **)&pstCmdqCtx);
}

static HAL_DISP_ST_QueryRet_e _HAL_DISP_IF_GetInfoRegFlip(void *pCtx, void *pCfg)
{
    HAL_DISP_ST_QueryRet_e enRet = E_HAL_DISP_ST_QUERY_RET_OK;
    DRV_DISP_CTX_Config_t *pstDispCtxCfg = (DRV_DISP_CTX_Config_t *)pCtx;
    HAL_DISP_UTILITY_CmdqContext_t *pstCmdqCtx = NULL;
    MI_DISP_IMPL_MhalRegFlipConfig_t *pstRegFlipCfg = (MI_DISP_IMPL_MhalRegFlipConfig_t *)pCfg;

    if (HAL_DISP_GetCmdqByCtx(pCtx, (void **)&pstCmdqCtx))
    {
        if (pstCmdqCtx)
        {
            HAL_DISP_UTILITY_SetCmdqInf(pstRegFlipCfg->pCmdqInf, pstCmdqCtx->s32UtilityId);
            if (HAL_DISP_UTILITY_GetRegAccessMode(pstCmdqCtx->s32UtilityId) == E_MI_DISP_REG_ACCESS_CPU || pstRegFlipCfg->pCmdqInf == NULL)
            {
            }
            else
            {
            }
        }
        else
        {
            enRet = E_HAL_DISP_ST_QUERY_RET_CFGERR;
        }
    }
    else
    {
        enRet = E_HAL_DISP_ST_QUERY_RET_CFGERR;
    }
    return enRet;
}

static void _HAL_DISP_IF_SetRegFlip(void *pCtx, void *pCfg)
{
    void *pstCmdqCtx;

    pstCmdqCtx = NULL;
    if (((*(int *)pCtx == 0) && (HAL_DISP_GetCmdqByCtx(pCtx,&pstCmdqCtx), *(char *)pCfg != 0)) && (pstCmdqCtx != NULL))
    {
        _HAL_DISP_IF_SetRegFlipPreAct(pCtx);
        HAL_DISP_UTILITY_W2BYTEMSKDirectCmdqWrite(pstCmdqCtx);
        _HAL_DISP_IF_SetRegFlipPostAct(pCtx);
    }
}

static HAL_DISP_ST_QueryRet_e _HAL_DISP_IF_GetInfoRegWaitDone(void *pCtx, void *pCfg)
{
    HAL_DISP_ST_QueryRet_e enRet = E_HAL_DISP_ST_QUERY_RET_OK;
    DRV_DISP_CTX_Config_t *pstDispCtxCfg = (DRV_DISP_CTX_Config_t *)pCtx;
    HAL_DISP_UTILITY_CmdqContext_t *pstCmdqCtx = NULL;
    MI_DISP_IMPL_MhalRegWaitDoneConfig_t *pstRegWaitDoneCfg = (MI_DISP_IMPL_MhalRegWaitDoneConfig_t *)pCfg;

    if (HAL_DISP_GetCmdqByCtx(pCtx, (void **)&pstCmdqCtx))
    {
        if (pstCmdqCtx)
        {
            HAL_DISP_UTILITY_SetCmdqInf(pstRegWaitDoneCfg->pCmdqInf, pstCmdqCtx->s32UtilityId);
            if (HAL_DISP_UTILITY_GetRegAccessMode(pstCmdqCtx->s32UtilityId) == E_MI_DISP_REG_ACCESS_CPU || pstRegWaitDoneCfg->pCmdqInf == NULL)
            {
            }
            else
            {
            }
        }
        else
        {
            enRet = E_HAL_DISP_ST_QUERY_RET_CFGERR;
        }
    }
    else
    {
        enRet = E_HAL_DISP_ST_QUERY_RET_CFGERR;
    }
    return enRet;
}

static void _HAL_DISP_IF_SetRegWaitDone(void *pCtx, void *pCfg)
{
    HAL_DISP_UTILITY_CmdqContext_t *pstCmdqCtx;

    pstCmdqCtx = NULL;
    if (*(int *)pCtx == 0)
    {
        HAL_DISP_GetCmdqByCtx(pCtx,(void **)&pstCmdqCtx);
        if (*(void **)((int)pCfg + 4) != NULL)
            HAL_DISP_UTILITY_SetCmdqInf(*(void **)((int)pCfg + 4),pstCmdqCtx->s32UtilityId);
        _HAL_DISP_IF_SetWaitDonePreAct(pCtx);
        HAL_DISP_UTILITY_AddWaitCmd(pstCmdqCtx);
        _HAL_DISP_IF_SetWaitDonePostAct(pCtx);
    }
}

static HAL_DISP_ST_QueryRet_e _HAL_DISP_IF_GetInfoHwInfoConfig(void *pCtx, void *pCfg)
{
    HAL_DISP_ST_QueryRet_e enRet = E_HAL_DISP_ST_QUERY_RET_OK;
    HAL_DISP_ST_HwInfoConfig_t *pstHwInfoCfg = (HAL_DISP_ST_HwInfoConfig_t *)pCfg;

    if (pstHwInfoCfg->eType == E_HAL_DISP_ST_HW_INFO_DEVICE)
    {
        pstHwInfoCfg->u32Count = HAL_DISP_DEVICE_MAX;
    }
    else if (pstHwInfoCfg->eType == E_HAL_DISP_ST_HW_INFO_VIDEOLAYER)
    {
        pstHwInfoCfg->u32Count = HAL_DISP_VIDLAYER_MAX;
    }
    else if (pstHwInfoCfg->eType == E_HAL_DISP_ST_HW_INFO_INPUTPORT)
    {
        if (pstHwInfoCfg->u32Id < HAL_DISP_VIDLAYER_MAX)
        {
            pstHwInfoCfg->u32Count = HAL_DISP_INPUTPORT_MAX;
        }
        else
        {
            enRet = E_HAL_DISP_ST_QUERY_RET_CFGERR;
        }
    }
    else if (pstHwInfoCfg->eType == E_HAL_DISP_ST_HW_INFO_DMA)
    {
        pstHwInfoCfg->u32Count = HAL_DISP_DMA_MAX;
    }
    else
    {
        enRet = E_HAL_DISP_ST_QUERY_RET_CFGERR;
    }
    return enRet;
}

static void _HAL_DISP_IF_SetHwInfoConfig(void *pCtx, void *pCfg)
{
}

static HAL_DISP_ST_QueryRet_e _HAL_DISP_IF_GetInfoClkInit(void *pCtx, void *pCfg)
{
    return _HAL_DISP_IF_GetInfoVidLayerInit(pCtx, pCfg);
}


static void _HAL_DISP_IF_SetClkInit(void *pCtx, void *pCfg)
{
    HAL_DISP_CLK_Init(*(MI_U8 *)pCfg);
}

static HAL_DISP_ST_QueryRet_e _HAL_DISP_IF_GetInfoInterCfgSet(void *pCtx, void *pCfg)
{
    HAL_DISP_ST_QueryRet_e HVar1;
    MI_U8 MVar2;
    MI_U8 MVar3;
    MI_DISP_IMPL_MhalDeviceConfigType_e MVar4;
    MI_U32 MVar5;
    DRV_DISP_CTX_Config_t *pstDispCtx = pCtx;
    MI_DISP_IMPL_MhalDeviceConfig_t *pstInterCfg = pCfg;

    MVar5 = pstDispCtx->u32ContainIdx;
    if ((pstDispCtx->pstCtxContain != NULL) && (pstDispCtx->pstCtxContain->bDevContainUsed[MVar5] != 0))
        MVar5 = HAL_DISP_GetDeviceId((DRV_DISP_CTX_DeviceContain_t *)pstDispCtx,0);
    if ((int)(pstInterCfg->eType << 0x1f) < 0)
        g_stInterCfg[MVar5].bBootlogoEn = pstInterCfg->bBootlogoEn;
    if ((int)(pstInterCfg->eType << 0x13) < 0)
    {
        MVar3 = pstInterCfg->bCscEn;
        g_stInterCfg[MVar5].bCscEn = MVar3;
        MVar2 = 0;
        if (MVar3 != 0)
            MVar2 = g_stInterCfg[MVar5].u8CscMd;
        pstInterCfg->u8CscMd = MVar2;
    }
    HVar1 = E_HAL_DISP_ST_QUERY_RET_OK;
    if ((pstInterCfg->eType & E_MI_DISP_DEV_CFG_COLORID) != E_MI_DISP_DEV_CFG_NONE)
    {
        if (pstInterCfg->u8ColorId == 0)
        {
            g_stInterCfg[MVar5].u8ColorId = 0;
            HVar1 = E_HAL_DISP_ST_QUERY_RET_OK;
        }
        else
            HVar1 = E_HAL_DISP_ST_QUERY_RET_CFGERR;
    }
    if ((pstInterCfg->eType & E_MI_DISP_DEV_CFG_GOPBLENDID) != E_MI_DISP_DEV_CFG_NONE)
        HVar1 = E_HAL_DISP_ST_QUERY_RET_CFGERR;
    if ((int)(pstInterCfg->eType << 0x1c) < 0)
    {
        g_stInterCfg[MVar5].bDispPat = pstInterCfg->bDispPat;
        g_stInterCfg[MVar5].u8CscMd = pstInterCfg->u8PatMd;
        g_stInterCfg[MVar5].bMute = pstInterCfg->bMute;
        if (pstInterCfg->bDispPat == 0)
        {
            MVar3 = g_stInterCfg[MVar5].bCscEn;
        }
        else
            MVar3 = 0;
        pstInterCfg->bCscEn = MVar3;
    }
    if ((int)(pstInterCfg->eType << 0x1b) < 0)
        g_stInterCfg[MVar5].bRstMop = pstInterCfg->bRstMop;
    if ((int)(pstInterCfg->eType << 0x1a) < 0)
        g_stInterCfg[MVar5].bRstDisp = pstInterCfg->bRstDisp;
    if ((pstInterCfg->eType & E_MI_DISP_DEV_CFG_RST_DAC) != E_MI_DISP_DEV_CFG_NONE)
        HVar1 = E_HAL_DISP_ST_QUERY_RET_NOTSUPPORT;
    if ((int)(pstInterCfg->eType << 0x18) < 0)
        g_stInterCfg[MVar5].bRstHdmitx = pstInterCfg->bRstHdmitx;
    if ((int)(pstInterCfg->eType << 0x17) < 0)
        g_stInterCfg[MVar5].bRstLcd = pstInterCfg->bRstLcd;
    MVar4 = pstInterCfg->eType;
    if ((MVar4 & E_MI_DISP_DEV_CFG_RST_DACAFF) != E_MI_DISP_DEV_CFG_NONE)
        HVar1 = E_HAL_DISP_ST_QUERY_RET_NOTSUPPORT;
    if ((MVar4 & E_MI_DISP_DEV_CFG_RST_DACSYN) != E_MI_DISP_DEV_CFG_NONE)
        HVar1 = E_HAL_DISP_ST_QUERY_RET_NOTSUPPORT;
    if ((int)(MVar4 << 0x14) < 0)
        g_stInterCfg[MVar5].bRstFpll = pstInterCfg->bRstFpll;
    if ((int)(pstInterCfg->eType << 0x11) < 0)
        g_stInterCfg[MVar5].u8MopYThrd = pstInterCfg->u8MopYThrd;
    if ((int)(pstInterCfg->eType << 0x10) < 0)
        g_stInterCfg[MVar5].u8MopCThrd = pstInterCfg->u8MopCThrd;
    if (HVar1 == E_HAL_DISP_ST_QUERY_RET_OK)
        g_stInterCfg[MVar5].eType = g_stInterCfg[MVar5].eType | pstInterCfg->eType;
    return HVar1;
}

static void _HAL_DISP_IF_SetInterCfgSet(void *pCtx, void *pCfg)
{
    MI_U8 MVar1;
    MI_DISP_CscMatrix_e enMatrix;
    MI_U32 u32DevId;
    HAL_DISP_UTILITY_CmdqContext_t *pstCmdqCtx;
    DRV_DISP_CTX_Config_t *pstDispCtx = pCtx;
    MI_DISP_IMPL_MhalDeviceConfig_t *pstInterCfg = pCfg;

    u32DevId = pstDispCtx->u32ContainIdx;
    pstCmdqCtx = NULL;
    if ((pstDispCtx->pstCtxContain != NULL) && (pstDispCtx->pstCtxContain->bDevContainUsed[u32DevId] != 0))
    {
        u32DevId = HAL_DISP_GetDeviceId((DRV_DISP_CTX_DeviceContain_t *)pstDispCtx,0);
        HAL_DISP_GetCmdqByCtx(pstDispCtx,(void **)&pstCmdqCtx);
    }
    if (((int)(pstInterCfg->eType << 0x1c) < 0) && (HAL_DISP_SetInterCfgDispPat(pstInterCfg->bDispPat,pstInterCfg->u8PatMd,pstDispCtx), pstCmdqCtx != NULL))
    {
        HAL_DISP_UTILITY_W2BYTEMSKDirectCmdqWrite(pstCmdqCtx);
        HAL_DISP_UTILITY_KickoffCmdq(pstCmdqCtx);
    }
    if ((int)(pstInterCfg->eType << 0x13) < 0)
    {
        HAL_DISP_COLOR_SetColorMatrixEn(g_stInterCfg[u32DevId].u8ColorId,pstInterCfg->bCscEn,u32DevId,pstDispCtx);
        HAL_DISP_COLOR_SetColorMatrixMd(g_stInterCfg[u32DevId].u8ColorId,(u32)pstInterCfg->u8CscMd,u32DevId,pstDispCtx);
        MVar1 = pstInterCfg->u8CscMd;
        enMatrix = E_MI_DISP_CSC_MATRIX_BYPASS;
        if (MVar1 != 0)
        {
            if (MVar1 == 2)
            {
                enMatrix = E_MI_DISP_CSC_MATRIX_BT601_TO_RGB_PC;
            }
            else if (MVar1 == 1)
            {
                enMatrix = E_MI_DISP_CSC_MATRIX_BT709_TO_RGB_PC;
            }
            else
                enMatrix = E_MI_DISP_CSC_MATRIX_NUM;
        }
        _HAL_DISP_IF_SetInterfaceCsc(pstDispCtx,u32DevId,enMatrix);
    }
    if ((int)(pstInterCfg->eType << 0x1a) < 0)
        HAL_DISP_SetSwReset(pstInterCfg->bRstDisp,NULL,u32DevId);
    return;
}

static HAL_DISP_ST_QueryRet_e _HAL_DISP_IF_GetInfoInterCfgGet(void *pCtx, void *pCfg)
{
    DRV_DISP_CTX_Config_t *pstDispCtxCfg = (DRV_DISP_CTX_Config_t *)pCtx;
    MI_DISP_IMPL_MhalDeviceConfig_t *pstInterCfg = (MI_DISP_IMPL_MhalDeviceConfig_t *)pCfg;
    HAL_DISP_ST_QueryRet_e enRet = E_HAL_DISP_ST_QUERY_RET_OK;

    if (pstDispCtxCfg->u32ContainIdx >= HAL_DISP_DEVICE_MAX)
    {
        enRet = E_HAL_DISP_ST_QUERY_RET_CFGERR;
    }
    else
    {
        CamOsMemcpy(pstInterCfg, &g_stInterCfg[pstDispCtxCfg->u32ContainIdx], sizeof(MI_DISP_IMPL_MhalDeviceConfig_t));
    }
    return enRet;
}

static void _HAL_DISP_IF_SetInterCfgGet(void *pCtx, void *pCfg)
{
}

static HAL_DISP_ST_QueryRet_e _HAL_DISP_IF_GetInfoDeviceParamGet(void *pCtx, void *pCfg)
{
    DRV_DISP_CTX_Config_t *pstDispCtxCfg = pCtx;
    HAL_DISP_ST_DeviceParam_t *pstDevParm = pCfg;

    CamOsMemcpy(pstDevParm,&pstDispCtxCfg->pstCtxContain->pstDevContain[pstDispCtxCfg->u32ContainIdx]->stDeviceParam,0x20);
    return E_HAL_DISP_ST_QUERY_RET_OK;
}

static void _HAL_DISP_IF_SetDeviceParamGet(void *pCtx, void *pCfg)
{
}

static HAL_DISP_ST_QueryRet_e _HAL_DISP_IF_GetInfoDeviceCapabilityGet(void *pCtx, void *pCfg)
{
    if (*(int *)pCfg == 0)
    {
        *(u32 *)((int)pCfg + 4) = 0;
        *(u8 *)((int)pCfg + 8) = 0;
        *(u32 *)((int)pCfg + 0xc) = 1;
        *(u32 *)((int)pCfg + 0x10) = 0;
        return E_HAL_DISP_ST_QUERY_RET_OK;
    }
    return E_HAL_DISP_ST_QUERY_RET_CFGERR;
}

static void _HAL_DISP_IF_SetDeviceCapabilityGet(void *pCtx, void *pCfg)
{
}

static HAL_DISP_ST_QueryRet_e _HAL_DISP_IF_GetInfoVidLayerCapabilityGet(void *pCtx, void *pCfg)
{
    if (*(u32 *)pCfg != 0)
        return (u32)(4 < *(u32 *)pCfg);
    *(u8 *)((int)pCfg + 5) = 0;
    *(u8 *)((int)pCfg + 0xc) = 0;
    *(u32 *)((int)pCfg + 8) = 1;
    *(u32 *)((int)pCfg + 0x10) = 0x10;
    *(u32 *)((int)pCfg + 0x14) = 0x20;
    *(u32 *)((int)pCfg + 0x1c) = 1;
    return E_HAL_DISP_ST_QUERY_RET_OK;
}

static void _HAL_DISP_IF_SetVidLayerCapabilityGet(void *pCtx, void *pCfg)
{
}

static HAL_DISP_ST_QueryRet_e _HAL_DISP_IF_GetInfoDeviceInterfaceCapabilityGet(void *pCtx, void *pCfg)
{
    if ((*(u32 *)pCfg & 0x1aa001f) == 0)
    {
        *(u32 *)((int)pCfg + 4) = 1;
        CamOsMemset((void *)((int)pCfg + 8),0,0x3b);
        *(u8 *)((int)pCfg + 0x3c) = 1;
    }
    else
    {
        *(u32 *)((int)pCfg + 4) = 0;
        CamOsMemset((void *)((int)pCfg + 8),0,0x3b);
    }
    return E_HAL_DISP_ST_QUERY_RET_OK;
}

static void _HAL_DISP_IF_SetDeviceInterfaceCapabilityGet(void *pCtx, void *pCfg)
{
}

static HAL_DISP_ST_QueryRet_e _HAL_DISP_IF_GetInfoDmaCapabilityGet(void *pCtx, void *pCfg)
{
    return _HAL_DISP_IF_GetInfoVidLayerInit(pCtx, pCfg);
}


static void _HAL_DISP_IF_SetDmaCapabilityGet(void *pCtx, void *pCfg)
{
}

static HAL_DISP_ST_QueryRet_e _HAL_DISP_IF_GetInfoPnlUnifiedParamSet(void *pCtx, void *pCfg)
{
    int iVar1;
    HAL_DISP_ST_QueryRet_e HVar2;
    int iVar3;

    iVar1 = *(int *)(*(int *)((int)pCtx + 0x10) + *(int *)((int)pCtx + 4) * 4 + 4);
    iVar3 = *(int *)(iVar1 + 0xc);
    if ((iVar3 == 0x10000) || (iVar3 == 0x40000))
    {
        CamOsMemcpy((void *)(iVar1 + 0x1ec),pCfg,0x1a8);
        HVar2 = E_HAL_DISP_ST_QUERY_RET_OK;
    }
    else
        HVar2 = E_HAL_DISP_ST_QUERY_RET_CFGERR;
    return HVar2;
}

static void _HAL_DISP_IF_SetPnlUnifiedParamSet(void *pCtx, void *pCfg)
{
    MI_DISP_IMPL_MhalPnlUnifiedParamConfig_t *pstUfdParamCfg = pCfg;

    HAL_DISP_LcdSetUnifiedPrototypeConfig(pCtx);
    if (pstUfdParamCfg->u8TgnTimingFlag != 0)
        HAL_DISP_IF_SetUnifiedLpllConfig(pCtx);
    if (pstUfdParamCfg->u8TgnPolarityFlag != 0)
        HAL_DISP_LcdSetUnifiedPolarityConfig(pCtx);
    if (pstUfdParamCfg->u8TgnRgbSwapFlag != 0)
        HAL_DISP_LcdSetUnifiedSwapChnConfig(pCtx);
    if (pstUfdParamCfg->u8TgnSscFlag == 0)
    {
        HAL_DISP_LpllSetSscEn(0);
    }
    else
    {
        HAL_DISP_LpllSetSscEn(1);
        HAL_DISP_LpllSetSscConfigEx(&pstUfdParamCfg->stTgnSscInfo);
    }
    if (pstUfdParamCfg->u8TgnPadMuxFlag != 0)
    {
        HAL_DISP_LcdSetPadMux(pCtx);
        return;
    }
}

static HAL_DISP_ST_QueryRet_e _HAL_DISP_IF_GetInfoSuspend(void *pCtx, void *pCfg)
{
    return _HAL_DISP_IF_GetInfoVidLayerInit(pCtx, pCfg);
}


static void _HAL_DISP_IF_SetSuspend(void *pCtx, void *pCfg)
{
    MI_U8 MVar1;
    MI_DISP_IMPL_MhalPreSuspendType_e MVar2;
    DRV_DISP_CTX_DeviceContain_t *pDVar3;
    MI_U8 u8bEn = 0;
    MI_S32 s32UtilityId;
    DRV_DISP_CTX_Config_t *pstDispCtxCfg = pCtx;
    HAL_DISP_ST_StrConfig_t *pstStr = pCfg;

    s32UtilityId = 0;
    pstDispCtxCfg->enCtxType = E_DRV_DISP_CTX_TYPE_DEVICE;
    pstDispCtxCfg->u32ContainIdx = 0;
    if (pstDispCtxCfg->pstCtxContain->bDevContainUsed[0] != 0)
    {
        pDVar3 = pstDispCtxCfg->pstCtxContain->pstDevContain[0];
        MVar1 = HAL_DISP_GetUtilityIdByDevId(pDVar3->u32DevId,&s32UtilityId);
        if (MVar1 != 0)
        {
            MVar2 = pstStr->enPreSuspendType;
            HAL_DISP_UTILITY_SetRegAccessMode(s32UtilityId,0);
            if (pDVar3->bEnable != 0)
            {
                if (pstStr->enPreSuspendType == E_MI_DISP_PRESUSPEND_GOING)
                    _HAL_DISP_IF_EnsureCmdqIdle(pstDispCtxCfg,pDVar3->u32DevId);
                u8bEn = pstStr->enPreSuspendType == E_MI_DISP_PRESUSPEND_REPENT;
                (*g_pDispCbTbl[2].pSetFunc)(pstDispCtxCfg,&u8bEn);
            }
            (*g_pDispCbTbl[1].pSetFunc)(pstDispCtxCfg,NULL);
            HAL_DISP_UTILITY_SetRegAccessMode(s32UtilityId,(u32)(MVar2 == E_MI_DISP_PRESUSPEND_REPENT));
        }
    }
}

static HAL_DISP_ST_QueryRet_e _HAL_DISP_IF_GetInfoResume(void *pCtx, void *pCfg)
{
    return _HAL_DISP_IF_GetInfoVidLayerInit(pCtx, pCfg);
}


static void _HAL_DISP_IF_SetResume(void *pCtx, void *pCfg)
{
    MI_U8 MVar1;
    MI_S32 s32UtilityId;

    s32UtilityId = 0;
    _HAL_DISP_IF_DeviceResume(pCtx);
    _HAL_DISP_IF_VidLayerResume(pCtx);
    _HAL_DISP_IF_InportResume(pCtx);
    *(u32 *)pCtx = 0;
    *(u32 *)((int)pCtx + 4) = 0;
    if ((**(char **)((int)pCtx + 0x10) != 0) && (MVar1 = HAL_DISP_GetUtilityIdByDevId (**(MI_U32 **)(*(char **)((int)pCtx + 0x10) + 4),&s32UtilityId), MVar1 != 0))
        HAL_DISP_UTILITY_SetRegAccessMode(s32UtilityId,1);
}

static MI_U8 _HAL_DISP_IF_GetCallBack(DRV_DISP_CTX_Config_t *pstDispCfg, HAL_DISP_ST_QueryConfig_t *pstQueryCfg)
{
    HAL_DISP_ST_QueryType_e HVar1;
    void (*p_Var2)(void *, void *);
    HAL_DISP_ST_QueryRet_e HVar3;

    CamOsMemset(&pstQueryCfg->stOutCfg,0,8);
    HVar1 = pstQueryCfg->stInCfg.enQueryType;
    if (pstQueryCfg->stInCfg.u32CfgSize == (u32)g_pDispCbTbl[HVar1].u16CfgSize)
    {
        p_Var2 = g_pDispCbTbl[HVar1].pSetFunc;
        pstQueryCfg->stOutCfg.pSetFunc = p_Var2;
        if (p_Var2 != NULL)
        {
            HVar3 = (*g_pDispCbTbl[HVar1].pGetInfoFunc)(pstDispCfg,pstQueryCfg->stInCfg.pInCfg);
            pstQueryCfg->stOutCfg.enQueryRet = HVar3;
            return 1;
        }
        HVar3 = E_HAL_DISP_ST_QUERY_RET_NOTSUPPORT;
    }
    else
        HVar3 = E_HAL_DISP_ST_QUERY_RET_CFGERR;
    pstQueryCfg->stOutCfg.enQueryRet = HVar3;
    return 1;
}

MI_U8 HAL_DISP_IF_Init(void)
{
    if (g_bDispHwIfInit == 0)
    {
        CamOsMemset(g_pDispCbTbl,0,0x33c);
        g_pDispCbTbl[6].pGetInfoFunc = _HAL_DISP_IF_GetInfoDeviceInterface;
        g_pDispCbTbl[0].pGetInfoFunc = _HAL_DISP_IF_GetInfoDeviceInit;
        g_pDispCbTbl[6].pSetFunc = _HAL_DISP_IF_SetDeviceInterface;
        g_pDispCbTbl[0].pSetFunc = _HAL_DISP_IF_SetDeviceInit;
        g_pDispCbTbl[7].pGetInfoFunc = _HAL_DISP_IF_GetInfoDeviceOutputTiming;
        g_pDispCbTbl[1].pGetInfoFunc = _HAL_DISP_IF_GetInfoDeviceDeInit;
        g_pDispCbTbl[7].pSetFunc = _HAL_DISP_IF_SetDeviceOutputTiming;
        g_pDispCbTbl[7].u16CfgSize = 0x34;
        g_pDispCbTbl[1].pSetFunc = _HAL_DISP_IF_SetDeviceDeInit;
        g_pDispCbTbl[8].pGetInfoFunc = _HAL_DISP_IF_GetInfoDeviceParam;
        g_pDispCbTbl[2].pGetInfoFunc = _HAL_DISP_IF_GetInfoDeviceEnable;
        g_pDispCbTbl[5].pGetInfoFunc = _HAL_DISP_IF_GetInfoDeviceBackGroundColor;
        g_pDispCbTbl[8].pSetFunc = _HAL_DISP_IF_SetDeviceParam;
        g_pDispCbTbl[0xc].pGetInfoFunc = _HAL_DISP_IF_GetInfoDevicDisplayInfo;
        g_pDispCbTbl[2].pSetFunc = _HAL_DISP_IF_SetDeviceEnable;
        g_pDispCbTbl[5].pSetFunc = _HAL_DISP_IF_SetDeviceBackGroundColor;
        g_pDispCbTbl[0xc].pSetFunc = _HAL_DISP_IF_SetDeviceDisplayInfo;
        g_pDispCbTbl[0xc].u16CfgSize = 0xe;
        g_pDispCbTbl[5].u16CfgSize = 4;
        g_pDispCbTbl[6].u16CfgSize = 4;
        g_pDispCbTbl[0xe].pGetInfoFunc = _HAL_DISP_IF_GetInfoVidLayerInit;
        g_pDispCbTbl[0].u16CfgSize = 0;
        g_pDispCbTbl[0xe].pSetFunc = _HAL_DISP_IF_SetVidLayerInit;
        g_pDispCbTbl[2].u16CfgSize = 1;
        g_pDispCbTbl[8].u16CfgSize = 0x20;
        g_pDispCbTbl[0xf].pGetInfoFunc = _HAL_DISP_IF_GetInfoVidLayerEnable;
        g_pDispCbTbl[0xe].u16CfgSize = 0;
        g_pDispCbTbl[0xf].u16CfgSize = 1;
        g_pDispCbTbl[0xf].pSetFunc = _HAL_DISP_IF_SetVidLayerEnable;
        g_pDispCbTbl[0x10].pGetInfoFunc = _HAL_DISP_IF_GetInfoVidLayerBind;
        g_pDispCbTbl[0x10].pSetFunc = _HAL_DISP_IF_SetVidLayerBind;
        g_pDispCbTbl[0x10].u16CfgSize = 4;
        g_pDispCbTbl[0x11].u16CfgSize = 4;
        g_pDispCbTbl[0x14].u16CfgSize = 4;
        g_pDispCbTbl[0x12].u16CfgSize = 0x14;
        g_pDispCbTbl[0x17].pGetInfoFunc = _HAL_DISP_IF_GetInfoInputPortInit;
        g_pDispCbTbl[0x11].pGetInfoFunc = _HAL_DISP_IF_GetInfoVidLayerUnBind;
        g_pDispCbTbl[0x17].pSetFunc = _HAL_DISP_IF_SetInputPortInit;
        g_pDispCbTbl[0x11].pSetFunc = _HAL_DISP_IF_SetVidLayerUnBind;
        g_pDispCbTbl[0x18].pGetInfoFunc = _HAL_DISP_IF_GetInfoInputPortEnable;
        g_pDispCbTbl[0x12].pGetInfoFunc = _HAL_DISP_IF_GetInfoVidLayerAttr;
        g_pDispCbTbl[0x18].pSetFunc = _HAL_DISP_IF_SetInputPortEnable;
        g_pDispCbTbl[0x12].pSetFunc = _HAL_DISP_IF_SetVidLayerAttr;
        g_pDispCbTbl[0x19].pGetInfoFunc = _HAL_DISP_IF_GetInfoInputPortAttr;
        g_pDispCbTbl[0x14].pGetInfoFunc = _HAL_DISP_IF_GetInfoVidLayerPriority;
        g_pDispCbTbl[0x19].pSetFunc = _HAL_DISP_IF_SetInputPortAttr;
        g_pDispCbTbl[0x19].u16CfgSize = 0x10;
        g_pDispCbTbl[0x14].pSetFunc = _HAL_DISP_IF_SetVidLayerPriority;
        g_pDispCbTbl[0x1e].pGetInfoFunc = _HAL_DISP_IF_GetInfoInputPortFlip;
        g_pDispCbTbl[0x20].u16CfgSize = 8;
        g_pDispCbTbl[0x18].u16CfgSize = 1;
        g_pDispCbTbl[0x1e].pSetFunc = _HAL_DISP_IF_SetInputPortFlip;
        g_pDispCbTbl[0x1e].u16CfgSize = 0x38;
        g_pDispCbTbl[0x23].u16CfgSize = 0x14;
        g_pDispCbTbl[0x24].u16CfgSize = 0x14;
        g_pDispCbTbl[0x20].pGetInfoFunc = _HAL_DISP_IF_GetInfoInputPortCrop;
        g_pDispCbTbl[0x20].pSetFunc = _HAL_DISP_IF_SetInputPortCrop;
        g_pDispCbTbl[0x23].pGetInfoFunc = _HAL_DISP_IF_GetInfoClkSet;
        g_pDispCbTbl[0x23].pSetFunc = _HAL_DISP_IF_SetClkSet;
        g_pDispCbTbl[0x24].pGetInfoFunc = _HAL_DISP_IF_GetInfoClkGet;
        g_pDispCbTbl[0x24].pSetFunc = _HAL_DISP_IF_SetClkGet;
        g_pDispCbTbl[0x27].pGetInfoFunc = _HAL_DISP_IF_GetInfoDrvTurningSet;
        g_pDispCbTbl[0x27].pSetFunc = _HAL_DISP_IF_SetDrvTurningSet;
        g_pDispCbTbl[0x27].u16CfgSize = 0xc;
        g_pDispCbTbl[0x28].pGetInfoFunc = _HAL_DISP_IF_GetInfoDrvTurningGet;
        g_pDispCbTbl[0x29].u16CfgSize = 8;
        g_pDispCbTbl[0x2a].u16CfgSize = 8;
        g_pDispCbTbl[0x2b].u16CfgSize = 8;
        g_pDispCbTbl[0x2c].u16CfgSize = 8;
        g_pDispCbTbl[0x28].pSetFunc = _HAL_DISP_IF_SetDrvTurningGet;
        g_pDispCbTbl[0x33].pGetInfoFunc = _HAL_DISP_IF_GetInfoHwInfoConfig;
        g_pDispCbTbl[0x29].pGetInfoFunc = _HAL_DISP_IF_GetInfoDbgmgGet;
        g_pDispCbTbl[0x33].pSetFunc = _HAL_DISP_IF_SetHwInfoConfig;
        g_pDispCbTbl[0x29].pSetFunc = _HAL_DISP_IF_SetDbgmgGet;
        g_pDispCbTbl[0x34].pGetInfoFunc = _HAL_DISP_IF_GetInfoClkInit;
        g_pDispCbTbl[0x2a].pGetInfoFunc = _HAL_DISP_IF_GetInfoRegAccess;
        g_pDispCbTbl[0x34].pSetFunc = _HAL_DISP_IF_SetClkInit;
        g_pDispCbTbl[0x2a].pSetFunc = _HAL_DISP_IF_SetRegAccess;
        g_pDispCbTbl[0x36].pGetInfoFunc = _HAL_DISP_IF_GetInfoInterCfgSet;
        g_pDispCbTbl[0x2b].pGetInfoFunc = _HAL_DISP_IF_GetInfoRegFlip;
        g_pDispCbTbl[0x36].pSetFunc = _HAL_DISP_IF_SetInterCfgSet;
        g_pDispCbTbl[0x36].u16CfgSize = 0x1c;
        g_pDispCbTbl[0x37].u16CfgSize = 0x1c;
        g_pDispCbTbl[0x2b].pSetFunc = _HAL_DISP_IF_SetRegFlip;
        g_pDispCbTbl[0x38].pGetInfoFunc = _HAL_DISP_IF_GetInfoDeviceParamGet;
        g_pDispCbTbl[0x2c].pGetInfoFunc = _HAL_DISP_IF_GetInfoRegWaitDone;
        g_pDispCbTbl[0x38].pSetFunc = _HAL_DISP_IF_SetDeviceParamGet;
        g_pDispCbTbl[0x2c].pSetFunc = _HAL_DISP_IF_SetRegWaitDone;
        g_pDispCbTbl[0x39].pGetInfoFunc = _HAL_DISP_IF_GetInfoDeviceCapabilityGet;
        g_pDispCbTbl[0x37].pGetInfoFunc = _HAL_DISP_IF_GetInfoInterCfgGet;
        g_pDispCbTbl[0x39].pSetFunc = _HAL_DISP_IF_SetDeviceCapabilityGet;
        g_pDispCbTbl[0x28].u16CfgSize = 0xc;
        g_pDispCbTbl[0x33].u16CfgSize = 0xc;
        g_pDispCbTbl[0x34].u16CfgSize = 1;
        g_pDispCbTbl[0x37].pSetFunc = _HAL_DISP_IF_SetInterCfgGet;
        g_pDispCbTbl[0x38].u16CfgSize = 0x20;
        g_pDispCbTbl[0x39].u16CfgSize = 0x14;
        g_pDispCbTbl[0x3a].pGetInfoFunc = _HAL_DISP_IF_GetInfoVidLayerCapabilityGet;
        g_pDispCbTbl[0x3a].u16CfgSize = 0x20;
        g_pDispCbTbl[0x3a].pSetFunc = _HAL_DISP_IF_SetVidLayerCapabilityGet;
        g_pDispCbTbl[0x3d].u16CfgSize = 0xc;
        g_pDispCbTbl[0x3e].u16CfgSize = 0xc;
        g_pDispCbTbl[0x3b].pGetInfoFunc = _HAL_DISP_IF_GetInfoDeviceInterfaceCapabilityGet;
        g_bDispHwIfInit = 1;
        g_pDispCbTbl[0x3b].pSetFunc = _HAL_DISP_IF_SetDeviceInterfaceCapabilityGet;
        g_pDispCbTbl[0x3b].u16CfgSize = 0x44;
        g_pDispCbTbl[0x3c].pGetInfoFunc = _HAL_DISP_IF_GetInfoDmaCapabilityGet;
        g_pDispCbTbl[0x3c].pSetFunc = _HAL_DISP_IF_SetDmaCapabilityGet;
        g_pDispCbTbl[0x3c].u16CfgSize = 0x6c;
        g_pDispCbTbl[0x3f].pGetInfoFunc = _HAL_DISP_IF_GetInfoPnlUnifiedParamSet;
        g_pDispCbTbl[0x3f].pSetFunc = _HAL_DISP_IF_SetPnlUnifiedParamSet;
        g_pDispCbTbl[0x3f].u16CfgSize = 0x1a8;
        g_pDispCbTbl[0x40].u16CfgSize = 0x1a8;
        g_pDispCbTbl[0x3d].pGetInfoFunc = _HAL_DISP_IF_GetInfoSuspend;
        g_pDispCbTbl[0x3d].pSetFunc = _HAL_DISP_IF_SetSuspend;
        g_pDispCbTbl[0x3e].pGetInfoFunc = _HAL_DISP_IF_GetInfoResume;
        g_pDispCbTbl[0x3e].pSetFunc = _HAL_DISP_IF_SetResume;
        g_pDispCbTbl[0x40].pGetInfoFunc = NULL;
        g_pDispCbTbl[0x40].pSetFunc = NULL;
        g_pDispCbTbl[1].u16CfgSize = g_pDispCbTbl[0].u16CfgSize;
        g_pDispCbTbl[0x17].u16CfgSize = g_pDispCbTbl[0xe].u16CfgSize;
    }
    return 1;
}

MI_U8 HAL_DISP_IF_DeInit(void)
{
    if (g_bDispHwIfInit == 0)
    {
        return 0;
    }
    g_bDispHwIfInit = 0;
    CamOsMemset(g_pDispCbTbl, 0, sizeof(g_pDispCbTbl));
    return 1;
}

MI_U8 HAL_DISP_IF_Query(void *pCtx, void *pCfg)
{
    MI_U8 MVar1;

    if ((pCtx != NULL) && (pCfg != NULL))
    {
        MVar1 = _HAL_DISP_IF_GetCallBack(pCtx,pCfg);
        return MVar1;
    }
    return 0;
}

MI_U8 HAL_DISP_IF_ParseFunc(MI_U8 *ps8FuncType, MI_DISP_IMPL_MhalDeviceConfig_t *pstCfg, MI_U8 u8Val)
{
    MI_U8 MVar1;
    MI_S32 MVar2;

    MVar2 = DRV_DISP_OS_StrCmp(ps8FuncType,"bootlogo");
    if (MVar2 == 0)
    {
        pstCfg->bBootlogoEn = u8Val;
        pstCfg->eType = E_MI_DISP_DEV_CFG_BOOTLOGO;
        MVar1 = 0;
    }
    else
    {
        MVar2 = DRV_DISP_OS_StrCmp(ps8FuncType,"colorid");
        if (MVar2 == 0)
        {
            pstCfg->u8ColorId = u8Val;
            pstCfg->eType = E_MI_DISP_DEV_CFG_COLORID;
            MVar1 = 0;
        }
        else
        {
            MVar2 = DRV_DISP_OS_StrCmp(ps8FuncType,"gopblendid");
            if (MVar2 == 0)
            {
                pstCfg->u8GopBlendId = u8Val;
                pstCfg->eType = E_MI_DISP_DEV_CFG_GOPBLENDID;
                MVar1 = 0;
            }
            else
            {
                MVar2 = DRV_DISP_OS_StrCmp(ps8FuncType,"disppatctx");
                if (MVar2 == 0)
                {
                    pstCfg->eType = E_MI_DISP_DEV_CFG_DISP_PAT;
                    pstCfg->bDispPat = u8Val != 0;
                    if (u8Val == 1)
                        u8Val = '\a';
                    pstCfg->bCtx = 1;
                    pstCfg->u8PatMd = u8Val;
                    MVar1 = 0;
                }
                else
                {
                    MVar2 = DRV_DISP_OS_StrCmp(ps8FuncType,"rstmop");
                    if (MVar2 == 0)
                    {
                        pstCfg->bRstMop = u8Val;
                        pstCfg->eType = E_MI_DISP_DEV_CFG_RST_MOP;
                        MVar1 = 0;
                    }
                    else
                    {
                        MVar2 = DRV_DISP_OS_StrCmp(ps8FuncType,"rstdisp");
                        if (MVar2 == 0)
                        {
                            pstCfg->bRstDisp = u8Val;
                            pstCfg->eType = E_MI_DISP_DEV_CFG_RST_DISP;
                            MVar1 = 0;
                        }
                        else
                        {
                            MVar2 = DRV_DISP_OS_StrCmp(ps8FuncType,"rstdac");
                            if (MVar2 == 0)
                            {
                                pstCfg->bRstDac = u8Val;
                                pstCfg->eType = E_MI_DISP_DEV_CFG_RST_DAC;
                                MVar1 = 0;
                            }
                            else
                            {
                                MVar2 = DRV_DISP_OS_StrCmp(ps8FuncType,"rsthdmitx");
                                if (MVar2 == 0)
                                {
                                    pstCfg->bRstHdmitx = u8Val;
                                    pstCfg->eType = E_MI_DISP_DEV_CFG_RST_HDMITX;
                                    MVar1 = 0;
                                }
                                else
                                {
                                    MVar2 = DRV_DISP_OS_StrCmp(ps8FuncType,"rstlcd");
                                    if (MVar2 == 0)
                                    {
                                        pstCfg->bRstLcd = u8Val;
                                        pstCfg->eType = E_MI_DISP_DEV_CFG_RST_LCD;
                                        MVar1 = 0;
                                    }
                                    else
                                    {
                                        MVar2 = DRV_DISP_OS_StrCmp(ps8FuncType,"rstdacaff");
                                        if (MVar2 == 0)
                                        {
                                            pstCfg->bRstDacAff = u8Val;
                                            pstCfg->eType = E_MI_DISP_DEV_CFG_RST_DACAFF;
                                            MVar1 = 0;
                                        }
                                        else
                                        {
                                            MVar2 = DRV_DISP_OS_StrCmp(ps8FuncType,"rstdacsyn");
                                            if (MVar2 == 0)
                                            {
                                                pstCfg->bRstDacSyn = u8Val;
                                                pstCfg->eType = E_MI_DISP_DEV_CFG_RST_DACSYN;
                                                MVar1 = 0;
                                            }
                                            else
                                            {
                                                MVar2 = DRV_DISP_OS_StrCmp(ps8FuncType,"rstfpll");
                                                if (MVar2 == 0)
                                                {
                                                    pstCfg->bRstFpll = u8Val;
                                                    pstCfg->eType = E_MI_DISP_DEV_CFG_RST_FPLL;
                                                    MVar1 = 0;
                                                }
                                                else
                                                {
                                                    MVar2 = DRV_DISP_OS_StrCmp(ps8FuncType,"rstdma");
                                                    if ((MVar2 == 0) || (MVar2 = DRV_DISP_OS_StrCmp(ps8FuncType,"crc16md"), MVar2 == 0))
                                                    {
                                                        pstCfg->eType = E_MI_DISP_DEV_CFG_NONE;
                                                    }
                                                    else
                                                    {
                                                        MVar2 = DRV_DISP_OS_StrCmp(ps8FuncType,"cscen");
                                                        if (MVar2 == 0)
                                                        {
                                                            pstCfg->bCscEn = u8Val;
                                                            pstCfg->eType = E_MI_DISP_DEV_CFG_CSC_EN;
                                                            return 0;
                                                        }
                                                        MVar2 = DRV_DISP_OS_StrCmp(ps8FuncType,"mopythrd");
                                                        if (MVar2 == 0)
                                                        {
                                                            pstCfg->u8MopYThrd = u8Val;
                                                            pstCfg->eType = E_MI_DISP_DEV_CFG_MOP_Y_THRD;
                                                            return 0;
                                                        }
                                                        MVar2 = DRV_DISP_OS_StrCmp(ps8FuncType,"mopcthrd");
                                                        if (MVar2 == 0)
                                                        {
                                                            pstCfg->u8MopCThrd = u8Val;
                                                            pstCfg->eType = E_MI_DISP_DEV_CFG_MOP_C_THRD;
                                                            return 0;
                                                        }
                                                    }
                                                    MVar1 = 1;
                                                }
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    return MVar1;
}
