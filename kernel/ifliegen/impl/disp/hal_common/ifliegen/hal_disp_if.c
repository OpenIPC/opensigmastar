#include "hal_disp_if.h"
#include "disp_macros.h"
#include "drv_disp_ctx.h"
#include "drv_disp_if.h"
#include "drv_disp_os.h"
#include "hal_disp.h"
#include "hal_disp_clk.h"
#include "hal_disp_color.h"
#include "hal_disp_irq.h"
#include "hal_disp_outpath_if.h"
#include "hal_disp_picture_if.h"
#include "hal_disp_st.h"
#include "hal_disp_utility.h"

#define HAL_DISP_CMDQ_CNT_ADD(cnt) (((cnt) + 1) >= 0xFFFF ? 1 : ((cnt) + 1))

MI_U8 g_bDispHwIfInit = 0;
MI_U32 g_u32McuDoneCnt = 0;
MI_U32 g_u32FlmCnt = 0;
HAL_DISP_QueryCallBackFunc_t g_pDispCbTbl[E_HAL_DISP_ST_QUERY_MAX];
MI_DISP_IMPL_MhalDeviceConfig_t g_stInterCfg[HAL_DISP_DEVICE_MAX];

MI_S16 g_stVideoColorCorrectionMatrix[32] = {
    0x0800, 0x0000, 0x0000, 0x0000, 0x0800, 0x0000, 0x0000, 0x0000, 0x0800, -0x034B, 0x0196,
    -0x068B, 0x03C9, -0x0439, 0x0032, -0x0004, -0x07EE, 0x04E7, 0x07CB, -0x04C3, 0x0404, 0x023B,
    -0x023E, 0x01D5, -0x0831, 0x0100, -0x0102, 0x0101, -0x0101, 0x0000, 0x0000, 0x0000,
};

MI_U16 g_a16VgaDacTrimDefault[3] = {0, 0, 0};
HAL_DISP_ST_DrvTurningConfig_t g_stVgaDacTrimCfg;

static void _HAL_DISP_IF_CheckTimingChange(DRV_DISP_CTX_Config_t *pstDispCtxCfg, HAL_DISP_ST_DeviceTimingInfo_t *pstDeviceTimingCfg)
{
    DRV_DISP_CTX_DeviceContain_t *pstDevContain = pstDispCtxCfg->pstCtxContain->pstDevContain[pstDispCtxCfg->u32ContainIdx];
    MI_U8 u8Ret = 0;

    DISP_DBG(65, DISP_DBG_LEVEL_HAL, ", TimegenStart:%d InterfaceChange:%d htt:%hd htt:%hd vtt:%hd vtt:%hd\n",
             pstDevContain->stDevChangeTimingCfg.u8bTimegenStart, pstDevContain->stDevChangeTimingCfg.u8bInterfaceChange,
             pstDevContain->stDevChangeTimingCfg.u16Htotal, pstDeviceTimingCfg->stDeviceTimingCfg.u16Htotal,
             pstDevContain->stDevChangeTimingCfg.u16Vtotal, pstDeviceTimingCfg->stDeviceTimingCfg.u16Vtotal);
    if (pstDispCtxCfg->pstCtxContain->stStr.u8bSuspendEn)
    {
        u8Ret = 1;
    }
    if (pstDevContain->stDevChangeTimingCfg.u8bTimegenStart == 0)
    {
        u8Ret = 1;
    }
    if (pstDevContain->stDevChangeTimingCfg.u16Htotal != pstDeviceTimingCfg->stDeviceTimingCfg.u16Htotal)
    {
        pstDevContain->stDevChangeTimingCfg.u16Htotal = pstDeviceTimingCfg->stDeviceTimingCfg.u16Htotal;
        u8Ret = 1;
    }
    if (pstDevContain->stDevChangeTimingCfg.u16Vtotal != pstDeviceTimingCfg->stDeviceTimingCfg.u16Vtotal)
    {
        pstDevContain->stDevChangeTimingCfg.u16Vtotal = pstDeviceTimingCfg->stDeviceTimingCfg.u16Vtotal;
        u8Ret = 1;
    }
    if (pstDevContain->stDevChangeTimingCfg.u16Fps != pstDeviceTimingCfg->stDeviceTimingCfg.u16Fps)
    {
        pstDevContain->stDevChangeTimingCfg.u16Fps = pstDeviceTimingCfg->stDeviceTimingCfg.u16Fps;
        if (pstDevContain->stDevChangeTimingCfg.u8bBootInit == 0)
        {
            u8Ret = 1;
        }
    }
    if (pstDevContain->stDevChangeTimingCfg.u32Dclk != pstDeviceTimingCfg->stDeviceTimingCfg.u32Dclk)
    {
        pstDevContain->stDevChangeTimingCfg.u32Dclk = pstDeviceTimingCfg->stDeviceTimingCfg.u32Dclk;
        if (pstDevContain->stDevChangeTimingCfg.u8bBootInit == 0)
        {
            u8Ret = 1;
        }
    }
    pstDevContain->stDevChangeTimingCfg.u8bTimegenChange = u8Ret;
    DISP_DBG(105, DISP_DBG_LEVEL_HAL, ", TimegenChange:%d\n", pstDevContain->stDevChangeTimingCfg.u8bTimegenChange);
}

static void _HAL_DISP_IF_GetCurrentTimingCfg(DRV_DISP_CTX_Config_t *pstDispCtx)
{
    DRV_DISP_CTX_DeviceContain_t *pstDevContain;
    MI_U16 u16TimeGenStart;
    MI_U32 u32UtilityId;
    void *pCmdqCtx = NULL;

    HAL_DISP_GetCmdqByCtx(pstDispCtx, &pCmdqCtx);
    pstDevContain = pstDispCtx->pstCtxContain->pstDevContain[pstDispCtx->u32ContainIdx];
    if (HAL_DISP_GetUtilityIdByDevId(pstDevContain->u32DevId, &u32UtilityId) && u32UtilityId < HAL_DISP_DEVICE_MAX)
    {
        u16TimeGenStart = HAL_DISP_UTILITY_R2BYTEMaskDirect(0x123C50, 0x4000);
        if (u16TimeGenStart)
        {
            pstDevContain->stDevChangeTimingCfg.u8bTimegenStart = 1;
            pstDevContain->stDevChangeTimingCfg.u8bBootInit = 1;
            g_stInterCfg[pstDispCtx->u32ContainIdx].bBootlogoEn = 1;
            pstDevContain->stDevChangeTimingCfg.u32Interface = 0;
            HAL_DISP_SetTimeGenStartFlag(u16TimeGenStart, pstDispCtx, pstDevContain->u32DevId);
            pstDevContain->stDevChangeTimingCfg.u16Htotal = HAL_DISP_GetTgenHtt(pstDispCtx);
            pstDevContain->stDevChangeTimingCfg.u16Vtotal = HAL_DISP_GetTgenVtt(pstDispCtx);
        }
    }
    else
    {
        DISP_ERR(135, ", GetUtilityIdByDevId Fail\n");
    }
}

static void _HAL_DISP_IF_SetTgenResetSt(DRV_DISP_CTX_Config_t *pstDispCtxCfg, HAL_DISP_ST_DeviceTimingInfo_t *pstDeviceTimingInfo)
{
    DRV_DISP_CTX_DeviceContain_t *pstDevContain = pstDispCtxCfg->pstCtxContain->pstDevContain[pstDispCtxCfg->u32ContainIdx];
    MI_U16 u16TimeGenStart;

    if (pstDevContain->stDevChangeTimingCfg.u8bTimegenChange)
    {
        u16TimeGenStart = HAL_DISP_GetDeviceTimeGenStart(pstDispCtxCfg, pstDevContain->u32DevId);
        if (u16TimeGenStart)
        {
            HAL_DISP_SetSwReset(1, pstDispCtxCfg, pstDevContain->u32DevId);
        }
    }
}

static void _HAL_DISP_IF_SetTgenResetEnd(DRV_DISP_CTX_Config_t *pstDispCtxCfg, HAL_DISP_ST_DeviceTimingInfo_t *pstDeviceTimingInfo)
{
    HAL_DISP_UTILITY_CmdqContext_t *pCmdqCtx = NULL;
    DRV_DISP_CTX_DeviceContain_t *pstDevContain = pstDispCtxCfg->pstCtxContain->pstDevContain[pstDispCtxCfg->u32ContainIdx];
    MI_U16 u16TimeGenStart;

    if (pstDevContain->stDevChangeTimingCfg.u8bTimegenChange)
    {
        u16TimeGenStart = HAL_DISP_GetDeviceTimeGenStart(pstDispCtxCfg, pstDevContain->u32DevId);
        HAL_DISP_GetCmdqByCtx(pstDispCtxCfg, (void **)&pCmdqCtx);
        DISP_DBG(175, DISP_DBG_LEVEL_HAL, ", ContainId:%d, DevId:%d, Interface:%s(%x)\n", pstDispCtxCfg->u32ContainIdx,
                 pstDevContain->u32DevId, PARSING_INTERFACE_TYPE(pstDevContain->u32Interface), pstDevContain->u32Interface);
        g_stDispIrqHist.stWorkingHist.stDevHist[pstDevContain->u32DevId].u64ChangeTimingCnt++;
        g_stDispIrqHist.stWorkingHist.stDevHist[pstDevContain->u32DevId].u64ChangeTimingTimeStamp = DRV_DISP_OS_GetSystemTimeStamp();
        if (u16TimeGenStart)
        {
            HAL_DISP_SetSwReset(0, pstDispCtxCfg, pstDevContain->u32DevId);
        }
    }
}

static void _HAL_DISP_IF_SetRegFlipPreAct(DRV_DISP_CTX_Config_t *pstDispCtxCfg)
{
    HAL_DISP_UTILITY_CmdqContext_t *pstCmdqCtx = NULL;
    DRV_DISP_CTX_DeviceContain_t *pstDevContain = pstDispCtxCfg->pstCtxContain->pstDevContain[pstDispCtxCfg->u32ContainIdx];
    MI_U16 u16CmdqInProcess;
    MI_U16 u16TimeGenStart;

    HAL_DISP_GetCmdqByCtx(pstDispCtxCfg, (void **)&pstCmdqCtx);
    u16CmdqInProcess = HAL_DISP_UTILITY_R2BYTEMaskDirect(0x123C50, 0x8000);
    u16TimeGenStart = HAL_DISP_GetDeviceTimeGenStart(pstDispCtxCfg, pstDevContain->u32DevId);
    pstCmdqCtx->u16RegFlipCnt = HAL_DISP_CMDQ_CNT_ADD(pstCmdqCtx->u16RegFlipCnt);
    HAL_DISP_UTILITY_W2BYTEMSK(0x123C50, 0x8000 | ((pstCmdqCtx->u16RegFlipCnt << 1) & 0x0FFE), 0x8FFE, pstCmdqCtx);
    if (u16CmdqInProcess == 0 && u16TimeGenStart)
    {
        HAL_DISP_UTILITY_PollWait(pstCmdqCtx->pvCmdqInf, 0x123CCC, 0x0008, 0x0008, 2000000000, 1);
    }
}

static void _HAL_DISP_IF_SetRegFlipPostAct(DRV_DISP_CTX_Config_t *pstDispCtxCfg)
{
    HAL_DISP_UTILITY_CmdqContext_t *pstCmdqCtx = NULL;

    HAL_DISP_GetCmdqByCtx(pstDispCtxCfg, (void **)&pstCmdqCtx);
    HAL_DISP_UTILITY_W2BYTEMSKDirectCmdqWrite(pstCmdqCtx);
}

static void _HAL_DISP_IF_SetWaitDonePreAct(DRV_DISP_CTX_Config_t *pstDispCtxCfg)
{
    HAL_DISP_UTILITY_CmdqContext_t *pstCmdqCtx = NULL;

    HAL_DISP_GetCmdqByCtx(pstDispCtxCfg, (void **)&pstCmdqCtx);
    HAL_DISP_SetCmdqIntClear(0x0004, pstDispCtxCfg);
    HAL_DISP_SetCmdqIntMask(0xFFFB, pstDispCtxCfg);
    HAL_DISP_UTILITY_W2BYTEMSKDirectCmdqWrite(pstCmdqCtx);
}

static void _HAL_DISP_IF_SetWaitDonePostAct(DRV_DISP_CTX_Config_t *pstDispCtxCfg)
{
    HAL_DISP_UTILITY_CmdqContext_t *pstCmdqCtx = NULL;

    HAL_DISP_GetCmdqByCtx(pstDispCtxCfg, (void **)&pstCmdqCtx);
    HAL_DISP_SetCmdqIntClear(0x0004, pstDispCtxCfg);
    if (pstCmdqCtx->u16WaitDoneCnt == 0)
    {
        HAL_DISP_SetFrameColorForce(0, pstDispCtxCfg);
    }
    pstCmdqCtx->u16WaitDoneCnt = HAL_DISP_CMDQ_CNT_ADD(pstCmdqCtx->u16WaitDoneCnt);
    HAL_DISP_UTILITY_W2BYTEMSK(0x123E80, pstCmdqCtx->u16WaitDoneCnt << 8, 0xFF00, pstCmdqCtx);
    HAL_DISP_UTILITY_W2BYTEMSK(0x123C50, 0, 0x8000, pstCmdqCtx);
    HAL_DISP_UTILITY_W2BYTEMSKDirectCmdqWrite(pstCmdqCtx);
}

static void _HAL_DISP_IF_SetWaitDeActivePreAct(DRV_DISP_CTX_Config_t *pstDispCtxCfg)
{
    HAL_DISP_UTILITY_CmdqContext_t *pstCmdqCtx = NULL;

    HAL_DISP_GetCmdqByCtx(pstDispCtxCfg, (void **)&pstCmdqCtx);
    HAL_DISP_SetCmdqIntClear(0x0008, pstDispCtxCfg);
    HAL_DISP_SetCmdqIntMask(0xFFF7, pstDispCtxCfg);
    HAL_DISP_UTILITY_W2BYTEMSKDirectCmdqWrite(pstCmdqCtx);
}

static void _HAL_DISP_IF_SetWaitDeActivePostAct(DRV_DISP_CTX_Config_t *pstDispCtxCfg)
{
    HAL_DISP_UTILITY_CmdqContext_t *pstCmdqCtx = NULL;

    HAL_DISP_GetCmdqByCtx(pstDispCtxCfg, (void **)&pstCmdqCtx);
    HAL_DISP_SetCmdqIntClear(0x0008, pstDispCtxCfg);
    HAL_DISP_UTILITY_W2BYTEMSKDirectCmdqWrite(pstCmdqCtx);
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
    DISP_DBG(339, DISP_DBG_LEVEL_HAL,
             ", Hsync(%d %d), Vsync(%d %d) SyncStart(%d %d), DeStart(%d, %d) Size(%d %d), Total(%d %d)\n",
             pstDeviceTimingCfg->u16HsyncWidth, pstDeviceTimingCfg->u16HsyncBackPorch, pstDeviceTimingCfg->u16VsyncWidth,
             pstDeviceTimingCfg->u16VsyncBackPorch, u16HsyncSt, u16VsyncSt, u16HdeSt, u16VdeSt, pstDeviceTimingCfg->u16Hactive,
             pstDeviceTimingCfg->u16Vactive, pstDeviceTimingCfg->u16Htotal, pstDeviceTimingCfg->u16Vtotal);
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

static void _HAL_DISP_IF_SetTgenFwVtt(DRV_DISP_CTX_Config_t *pstDispCtxCfg)
{
    HAL_DISP_SetTgenFwVtt(1, pstDispCtxCfg);
}

static void _HAL_DISP_IF_SetInitWithoutCmdq(DRV_DISP_CTX_Config_t *pstDispCtx)
{
    DRV_DISP_CTX_DeviceContain_t *pstDevContain = pstDispCtx->pstCtxContain->pstDevContain[pstDispCtx->u32ContainIdx];
    MI_U32 u32OrigAccessMode;
    MI_U32 u32UtilityId;

    if (HAL_DISP_GetUtilityIdByDevId(pstDevContain->u32DevId, &u32UtilityId) && u32UtilityId < HAL_DISP_DEVICE_MAX)
    {
        u32OrigAccessMode = HAL_DISP_UTILITY_GetRegAccessMode(u32UtilityId);
        HAL_DISP_UTILITY_SetRegAccessMode(u32UtilityId, E_DISP_UTILITY_REG_ACCESS_CPU);
        HAL_DISP_SetCmdqIntMask(0xFFFB, pstDispCtx);
        HAL_DISP_SetSwReset(1, NULL, pstDevContain->u32DevId);
        HAL_DISP_IRQ_SetDevIntClr(pstDevContain->u32DevId, 0xFC00);
        HAL_DISP_SetTimeGenStartFlag(0, NULL, pstDevContain->u32DevId);
        HAL_DISP_SetFrameColorForce(1, NULL);
        HAL_DISP_UTILITY_SetRegAccessMode(u32UtilityId, u32OrigAccessMode);
        g_stInterCfg[pstDevContain->u32DevId].bDispPat = 0;
        g_stInterCfg[pstDevContain->u32DevId].bRstDisp = 1;
        g_stDispIrqHist.stWorkingStatus.stDevStatus[pstDevContain->u32DevId].u8Deviceused = 0;
    }
    else
    {
        DISP_ERR(456, ", GetCmdqIdByDevId Fail\n");
    }
}

static void _HAL_DISP_IF_SetCscToDefualt(MI_U32 u32ColorId, void *pCtx)
{
    HAL_DISP_COLOR_SeletYuvToRgbMatrix(u32ColorId, E_HAL_DISP_COLOR_YUV_2_RGB_MATRIX_HDTV, NULL, pCtx);
    HAL_DISP_COLOR_AdjustVideoRGB(u32ColorId, 0x80, 0x80, 0x80, pCtx);
    HAL_DISP_COLOR_AdjustHCS(u32ColorId, 50, 0x80, 0x80, pCtx);
    HAL_DISP_COLOR_AdjustBrightness(u32ColorId, 0x80, 0x80, 0x80, pCtx);
}

static void _HAL_DISP_IF_SetCscToInit(MI_U32 u32ColorId, MI_DISP_Csc_t *pstCsc, void *pCtx)
{
    HAL_DISP_PICTURE_Config_t stPictureCfg;

    HAL_DISP_COLOR_SeletYuvToRgbMatrix(u32ColorId, E_HAL_DISP_COLOR_YUV_2_RGB_MATRIX_HDTV, NULL, pCtx);
    HAL_DISP_PICTURE_TransNonLinear(pCtx, pstCsc, NULL, &stPictureCfg);
    HAL_DISP_COLOR_AdjustHCS(u32ColorId, stPictureCfg.u16Hue, stPictureCfg.u16Saturation, stPictureCfg.u16Contrast, pCtx);
    HAL_DISP_COLOR_AdjustBrightness(u32ColorId, stPictureCfg.u16BrightnessR, stPictureCfg.u16BrightnessG, stPictureCfg.u16BrightnessB,
                                    pCtx);
}

static void _HAL_DISP_IF_SetInterfaceCsc(void *pCtx, MI_U32 u32DevId, MI_DISP_CscMatrix_e enMatrix)
{
    DRV_DISP_CTX_Config_t *pstDispCtxCfg = (DRV_DISP_CTX_Config_t *)pCtx;
    DRV_DISP_CTX_DeviceContain_t *pstDevContain;

    DRV_DISP_OS_Printf(DISP_DBG_LEVEL_COLOR, "\001" "7%s,Dev:%d pCtx:%px Matrix:%d ", __FUNCTION__, u32DevId, pCtx, enMatrix);
    if (pstDispCtxCfg == NULL || pstDispCtxCfg->pstCtxContain == NULL)
    {
        DRV_DISP_CTX_GetDeviceCurCtx(u32DevId, &pstDispCtxCfg);
    }
    if (pstDispCtxCfg && pstDispCtxCfg->pstCtxContain && pstDispCtxCfg->pstCtxContain->bDevContainUsed[pstDispCtxCfg->u32ContainIdx])
    {
        pstDevContain = pstDispCtxCfg->pstCtxContain->pstDevContain[pstDispCtxCfg->u32ContainIdx];
        if (pstDevContain)
        {
            DRV_DISP_OS_Printf(DISP_DBG_LEVEL_COLOR, "\001" "7%s,Dev:%d Interface:%d Matrix:%d ", __FUNCTION__, u32DevId,
                               pstDevContain->u32Interface, enMatrix);
            if (pstDevContain->u32Interface
                & (MHAL_DISP_INTF_TTL | MHAL_DISP_INTF_MIPIDSI | MHAL_DISP_INTF_BT656 | MHAL_DISP_INTF_BT1120))
            {
                pstDevContain->stDeviceParam.stCsc.eCscMatrix = enMatrix;
            }
        }
    }
}

static void _HAL_DISP_IF_ClkGet(HAL_DISP_CLK_Type_e enType, HAL_DISP_ST_ClkConfig_t *pstClkCfg)
{
    MI_U8 *p8En = &pstClkCfg->bEn[enType];
    MI_U32 *p32Rate = &pstClkCfg->u32Rate[enType];
    MI_U8 u8ClkMuxAttr[E_HAL_DISP_CLK_NUM] = {1, 1, 1};

    if (pstClkCfg == NULL)
    {
        DISP_ERR(565, ", pstClkCfg is NULL ,enType:%d\n", enType);
    }
    else
    {
        HAL_DISP_CLK_GetBasicClkgen(enType, p8En, p32Rate);
        if (u8ClkMuxAttr[enType] == 0)
        {
            *p32Rate = HAL_DISP_CLK_MapBasicClkgenToRate(enType, *p32Rate);
        }
    }
}

static void _HAL_DISP_IF_ClkSet(HAL_DISP_CLK_Type_e enType, HAL_DISP_ST_ClkConfig_t *pstClkCfg)
{
    MI_U8 u8ClkMuxAttr[E_HAL_DISP_CLK_NUM] = {1, 1, 1};
    MI_U32 u32ClkIdx = 0;
    MI_U8 u8En = 0;

    if (pstClkCfg)
    {
        u8En = pstClkCfg->bEn[enType];
        u32ClkIdx = u8ClkMuxAttr[enType] ? pstClkCfg->u32Rate[enType] : HAL_DISP_CLK_MapBasicClkgenToIdx(enType, pstClkCfg->u32Rate[enType]);
    }
    HAL_DISP_CLK_SetBasicClkgen(enType, u8En, u32ClkIdx);
}

static void _HAL_DISP_IF_EnsureCmdqIdle(void *pCtx, MI_U32 u32DevId, MI_DISP_IMPL_MhalRegAccessType_e enRiuMode)
{
    DRV_DISP_CTX_Config_t *pstDispCtxCfg = (DRV_DISP_CTX_Config_t *)pCtx;
    HAL_DISP_UTILITY_CmdqContext_t *pstCmdqCtx = NULL;
    void *pstCmdqInf;
    MI_U8 u8Cnt = 0;

    HAL_DISP_GetCmdqByCtx(pstDispCtxCfg, (void **)&pstCmdqCtx);
    if (pstCmdqCtx == NULL || pstCmdqCtx->pvCmdqInf == NULL)
    {
        DISP_DBG(602, DISP_DBG_LEVEL_IO, ", WO  CMDQ Ctx Id:%d\n", u32DevId);
        return;
    }
    pstCmdqInf = pstCmdqCtx->pvCmdqInf;
    while (!HAL_DISP_UTILITY_CheckCmdqIdle(pCtx))
    {
        DISP_DBG(607, DISP_DBG_LEVEL_IO, ",   CMDQ Wait Id:%d\n", u32DevId);
        if (HAL_DISP_UTILITY_CheckCmdqIdle(pstCmdqInf))
        {
            DISP_DBG(611, DISP_DBG_LEVEL_IO, ",   CMDQ Wait Id:%d, But CMDQ is Idle\n", u32DevId);
            HAL_DISP_UTILITY_W2BYTEMSKByType(0x123C50, 0, 0x8000, pstCmdqCtx, (HAL_DISP_UTILITY_RegAccessMode_e)enRiuMode);
        }
        else
        {
            HAL_DISP_WaitDeviceVdeStm(NULL, u32DevId, 1);
            if (u8Cnt++)
            {
                HAL_DISP_ClearCmdq(pCtx, enRiuMode);
                break;
            }
        }
    }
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
            DISP_DBG(666, DISP_DBG_LEVEL_HAL, ", STR:Ok Id:%d \n", u32ConId);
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
    if (HAL_DISP_GetUtilityIdByDevId(pstDevContain->u32DevId, &u32UtilityId) == 0)
    {
        DISP_ERR(686, ", UnSupport Cmdq Id\n");
        return enRet;
    }
    if (HAL_DISP_UTILITY_Init(u32UtilityId) == 0)
    {
        DISP_ERR(693, ", ContainId:%d, DevId:%d, Utility Init Fail\n", pstDispCtxCfg->u32ContainIdx, pstDevContain->u32DevId);
        return E_HAL_DISP_ST_QUERY_RET_CFGERR;
    }
    DISP_DBG(698, DISP_DBG_LEVEL_HAL, ", ContainId:%d, DevId:%d\n", pstDispCtxCfg->u32ContainIdx, pstDevContain->u32DevId);
    if (HAL_DISP_UTILITY_GetCmdqContext(&pvCmdqCtx, u32UtilityId) == 0)
    {
        DISP_ERR(704, ", Get CmdqContext Fail\n");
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
        DISP_ERR(726, ", Get CmdqContext Fail\n");
    }
    return enRet;
}

static void _HAL_DISP_IF_SetDeviceInit(void *pCtx, void *pCfg)
{
    DRV_DISP_CTX_Config_t *pstDispCtx = (DRV_DISP_CTX_Config_t *)pCtx;
    DRV_DISP_CTX_DeviceContain_t *pstDevContain;
    HAL_DISP_UTILITY_CmdqContext_t *pstCmdqCtx = NULL;

    pstDevContain = pstDispCtx->pstCtxContain->pstDevContain[pstDispCtx->u32ContainIdx];
    HAL_DISP_GetCmdqByCtx(pCtx, (void **)&pstCmdqCtx);
    if (pstCmdqCtx)
    {
        DISP_DBG(751, DISP_DBG_LEVEL_HAL, ", Dev:%d, ConId:%d\n", pstDevContain->u32DevId, pstDispCtx->u32ContainIdx);
        _HAL_DISP_IF_GetCurrentTimingCfg(pstDispCtx);
        if (pstDevContain->stDevChangeTimingCfg.u8bBootInit == 0)
        {
            _HAL_DISP_IF_SetInitWithoutCmdq(pstDispCtx);
        }
        HAL_DISP_SetDispMux(pCtx);
        HAL_DISP_SetFrameColor(0, 0, 0, pCtx);
        HAL_DISP_COLOR_InitVar(pCtx);
        HAL_DISP_COLOR_SetColorCorrectMatrix(0, g_stVideoColorCorrectionMatrix, pCtx);
        _HAL_DISP_IF_SetCscToDefualt(0, pCtx);
        g_stInterCfg[pstDevContain->u32DevId].bCscEn = 1;
        g_stInterCfg[pstDevContain->u32DevId].u8CscMd = E_HAL_DISP_COLOR_YUV_2_RGB_MATRIX_HDTV;
        if (HAL_DISP_PICTURE_IsPqUpdate(pstDevContain->u32DevId))
        {
            HAL_DISP_PICTURE_ApplyPqConfig(pCtx);
        }
        else
        {
            _HAL_DISP_IF_SetCscToInit(g_stInterCfg[pstDevContain->u32DevId].u8ColorId, &pstDevContain->stDeviceParam.stCsc, pCtx);
        }
    }
    else
    {
        DISP_ERR(779, ", Null Cmdq Ctx\n");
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
    if (HAL_DISP_GetUtilityIdByDevId(pstDevContain->u32DevId, &u32UtilityId))
    {
        if (HAL_DISP_UTILITY_DeInit(u32UtilityId) == 0)
        {
            enRet = E_HAL_DISP_ST_QUERY_RET_CFGERR;
            DISP_ERR(803, ", ContainId:%d, DevId:%d, Utility DeInit Fail\n", pstDispCtxCfg->u32ContainIdx, pstDevContain->u32DevId);
        }
        else
        {
            enRet = E_HAL_DISP_ST_QUERY_RET_OK;
            DISP_DBG(808, DISP_DBG_LEVEL_HAL, ", ContainId:%d, DevId:%d\n", pstDispCtxCfg->u32ContainIdx, pstDevContain->u32DevId);
            pstDispCtxCfg->pstCtxContain->pstHalHwContain->pvCmdqCtx[u32UtilityId] = NULL;
        }
    }
    else
    {
        enRet = E_HAL_DISP_ST_QUERY_RET_OK;
        DISP_ERR(816, ", Get Cmdq Id Fail\n");
    }
    return enRet;
}

static void _HAL_DISP_IF_SetDeviceDeInit(void *pCtx, void *pCfg)
{
    MI_U32 u32DevId;

    DISP_DBG(828, DISP_DBG_LEVEL_HAL, "\n");
    HAL_DISP_OUTPATH_SetOutputInterfaceDeInit(pCtx);
    HAL_DISP_OUTPATH_SetOutputInterfacePowerDown(pCtx);
    for (u32DevId = 0; u32DevId < HAL_DISP_DEVICE_MAX; u32DevId++)
    {
        if (g_stDispIrqHist.stWorkingStatus.stDevStatus[u32DevId].u8Deviceused)
        {
            HAL_DISP_SetSwReset(1, NULL, u32DevId);
            g_stDispIrqHist.stWorkingStatus.stDevStatus[u32DevId].u8Deviceused = 0;
        }
    }
    HAL_DISP_OUTPATH_ClrFrameSync();
}

static HAL_DISP_ST_QueryRet_e _HAL_DISP_IF_GetInfoDeviceEnable(void *pCtx, void *pCfg)
{
    HAL_DISP_ST_QueryRet_e enRet = E_HAL_DISP_ST_QUERY_RET_OK;
    DRV_DISP_CTX_Config_t *pstDispCtxCfg = (DRV_DISP_CTX_Config_t *)pCtx;
    MI_U8 *pbEn = (MI_U8 *)pCfg;
    DRV_DISP_CTX_DeviceContain_t *pstDevContain;

    pstDevContain = pstDispCtxCfg->pstCtxContain->pstDevContain[pstDispCtxCfg->u32ContainIdx];
    pstDevContain->bEnable = *pbEn;
    DISP_DBG(856, DISP_DBG_LEVEL_HAL, ", ContainId:%d, DevId:%d, Enable:%x\n", pstDispCtxCfg->u32ContainIdx, pstDevContain->u32DevId,
             pstDevContain->bEnable);
    return enRet;
}

static void _HAL_DISP_IF_SetDeviceEnable(void *pCtx, void *pCfg)
{
    MI_U8 bEn = *((MI_U8 *)pCfg);
    DRV_DISP_CTX_Config_t *pstDispCtx = (DRV_DISP_CTX_Config_t *)pCtx;
    DRV_DISP_CTX_DeviceContain_t *pstDevContain;

    pstDevContain = pstDispCtx->pstCtxContain->pstDevContain[pstDispCtx->u32ContainIdx];
    g_stInterCfg[pstDevContain->u32DevId].bRstDisp = bEn ? 0 : 1;
    g_stDispIrqHist.stWorkingStatus.stDevStatus[pstDevContain->u32DevId].u8Deviceused = bEn;
    HAL_DISP_OUTPATH_SetTgenModeEn(bEn);
    HAL_DISP_SetTimeGenStartFlag(bEn, pCtx, pstDevContain->u32DevId);
    HAL_DISP_SetSwReset(bEn ? 0 : 1, pCtx, pstDevContain->u32DevId);
}

static HAL_DISP_ST_QueryRet_e _HAL_DISP_IF_GetInfoDeviceAttach(void *pCtx, void *pCfg)
{
    HAL_DISP_ST_QueryRet_e enRet = E_HAL_DISP_ST_QUERY_RET_OK;
    DRV_DISP_CTX_Config_t *pstDispCtxCfgDst = (DRV_DISP_CTX_Config_t *)pCfg;
    DRV_DISP_CTX_Config_t *pstDispCtxCfgSrc = (DRV_DISP_CTX_Config_t *)pCtx;

    if (pstDispCtxCfgSrc && pstDispCtxCfgDst)
    {
        pstDispCtxCfgDst->pstCtxContain->pstDevContain[pstDispCtxCfgDst->u32ContainIdx]->pstDevAttachSrc =
            pstDispCtxCfgSrc->pstCtxContain->pstDevContain[pstDispCtxCfgSrc->u32ContainIdx];
        DISP_DBG(899, DISP_DBG_LEVEL_HAL, ", SRC(ContainId:%d, DevId:%d), DST(ContainId:%d, DevId:%d)\n",
                 pstDispCtxCfgSrc->u32ContainIdx, HAL_DISP_GetDeviceId(pstDispCtxCfgSrc, 0), pstDispCtxCfgDst->u32ContainIdx,
                 HAL_DISP_GetDeviceId(pstDispCtxCfgDst, 0));
    }
    else
    {
        enRet = E_HAL_DISP_ST_QUERY_RET_CFGERR;
        DISP_ERR(906, ", SrcCtx:%px, DstCtx:%px\n", pstDispCtxCfgSrc, pstDispCtxCfgDst);
    }
    return enRet;
}

static void _HAL_DISP_IF_SetDeviceAttach(void *pCtx, void *pCfg)
{
}

static HAL_DISP_ST_QueryRet_e _HAL_DISP_IF_GetInfoDeviceDetach(void *pCtx, void *pCfg)
{
    HAL_DISP_ST_QueryRet_e enRet = E_HAL_DISP_ST_QUERY_RET_NOTSUPPORT;

    return enRet;
}

static void _HAL_DISP_IF_SetDeviceDetach(void *pCtx, void *pCfg)
{
}

static HAL_DISP_ST_QueryRet_e _HAL_DISP_IF_GetInfoDeviceBackGroundColor(void *pCtx, void *pCfg)
{
    HAL_DISP_ST_QueryRet_e enRet = E_HAL_DISP_ST_QUERY_RET_OK;
    DRV_DISP_CTX_Config_t *pstDispCtxCfg = (DRV_DISP_CTX_Config_t *)pCtx;
    MI_U32 *pu32BgColor = (MI_U32 *)pCfg;
    DRV_DISP_CTX_DeviceContain_t *pstDevContain;

    pstDevContain = pstDispCtxCfg->pstCtxContain->pstDevContain[pstDispCtxCfg->u32ContainIdx];
    pstDevContain->u32BgColor = *pu32BgColor;
    DISP_DBG(937, DISP_DBG_LEVEL_HAL, ", ContainId:%d, DevId:%d, BgColor:%x\n", pstDispCtxCfg->u32ContainIdx, pstDevContain->u32DevId,
             pstDevContain->u32BgColor);
    return enRet;
}

static void _HAL_DISP_IF_SetDeviceBackGroundColor(void *pCtx, void *pCfg)
{
    MI_U32 *pu32BgColor = (MI_U32 *)pCfg;
    MI_U8 u8R, u8G, u8B;

    u8R = (MI_U8)(*pu32BgColor & 0xFF);
    u8G = (MI_U8)((*pu32BgColor >> 8) & 0xFF);
    u8B = (MI_U8)((*pu32BgColor >> 16) & 0xFF);
    HAL_DISP_SetFrameColor(u8R, u8G, u8B, pCtx);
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
        DISP_ERR(970, ", ContainId:%d, DevId:%d, In Intf:%s(%x) Not Supported\n", pstDispCtxCfg->u32ContainIdx,
                 pstDevContain->u32DevId, PARSING_INTERFACE_TYPE(*pu32Interface), *pu32Interface);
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
            DISP_ERR(987, ", ContainId:%d, DevId:%d, In Intf:%s(%x) Not Supported\n", pstDispCtxCfg->u32ContainIdx,
                     pstDevContain->u32DevId, PARSING_INTERFACE_TYPE(*pu32Interface), *pu32Interface);
        }
        else
        {
            pstDevContain->u32Interface = *pu32Interface;
            DISP_DBG(994, DISP_DBG_LEVEL_HAL, ", ContainId:%d, DevId:%d, In Intf:%s(%x), Contain Intf:%s(%x)\n",
                     pstDispCtxCfg->u32ContainIdx, pstDevContain->u32DevId, PARSING_INTERFACE_TYPE(*pu32Interface), *pu32Interface,
                     PARSING_INTERFACE_TYPE(pstDevContain->u32Interface), pstDevContain->u32Interface);
        }
    }
    return enRet;
}

static void _HAL_DISP_IF_SetDeviceInterface(void *pCtx, void *pCfg)
{
    DRV_DISP_CTX_Config_t *pstDispCtxCfg = (DRV_DISP_CTX_Config_t *)pCtx;
    DRV_DISP_CTX_DeviceContain_t *pstDevContain;
    HAL_DISP_CLK_GpCtrlConfig_t *pstClkGpCtrlCfg;

    pstDevContain = pstDispCtxCfg->pstCtxContain->pstDevContain[pstDispCtxCfg->u32ContainIdx];
    pstClkGpCtrlCfg = (HAL_DISP_CLK_GpCtrlConfig_t *)pstDispCtxCfg->pstCtxContain->pstHalHwContain->pvClkGpCtrl[pstDevContain->u32DevId];
    DISP_DBG(1018, DISP_DBG_LEVEL_HAL, ", Dev:%d, ConId:%d If:%s\n", pstDevContain->u32DevId, pstDispCtxCfg->u32ContainIdx,
             PARSING_INTERFACE_TYPE(pstDevContain->u32Interface));
    if (pstDevContain->u32Interface == MHAL_DISP_INTF_TTL || pstDevContain->u32Interface == MHAL_DISP_INTF_BT656
        || pstDevContain->u32Interface == MHAL_DISP_INTF_BT1120 || pstDevContain->u32Interface == MHAL_DISP_INTF_SRGB)
    {
        HAL_DISP_CLK_SetClkDispPixel0(pstDevContain->u32DevId, 1, 3);
        pstClkGpCtrlCfg->bEn = 1;
        pstClkGpCtrlCfg->eType = E_HAL_DISP_CLK_GP_CTRL_LCD;
    }
    else
    {
        g_stDispIrqHist.stWorkingStatus.stLcdStatus.u8Lcdused = 0;
        g_stDispIrqHist.stWorkingStatus.stVgaStatus.u8Vgaused = 0;
        g_stDispIrqHist.stWorkingStatus.stCvbsStatus.u8Cvsbused = 0;
        pstClkGpCtrlCfg->bEn = 0;
        pstClkGpCtrlCfg->eType = E_HAL_DISP_CLK_GP_CTRL_NONE;
    }
    HAL_DISP_CLK_SetGpCtrlCfg(pCtx);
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
    DISP_DBG(1054, DISP_DBG_LEVEL_HAL,
             ", ContainId:%d, DevId:%d, H(%d %d %d %d %d) V(%d %d %d %d %d) Fps:%d, Ssc(%x %x), Peroid(%d %d %d %d)\n",
             pstDispCtxCfg->u32ContainIdx, pstDevContain->u32DevId, pstDevContain->stDevTimingCfg.u16HsyncWidth,
             pstDevContain->stDevTimingCfg.u16HsyncBackPorch, pstDevContain->stDevTimingCfg.u16Hstart,
             pstDevContain->stDevTimingCfg.u16Hactive, pstDevContain->stDevTimingCfg.u16Htotal,
             pstDevContain->stDevTimingCfg.u16VsyncWidth, pstDevContain->stDevTimingCfg.u16VsyncBackPorch,
             pstDevContain->stDevTimingCfg.u16Vstart, pstDevContain->stDevTimingCfg.u16Vactive,
             pstDevContain->stDevTimingCfg.u16Vtotal, pstDevContain->stDevTimingCfg.u16Fps, pstDevContain->stDevTimingCfg.u16SscStep,
             pstDevContain->stDevTimingCfg.u16SscSpan, pstDevContain->stDevTimingCfg.u32VSyncPeriod,
             pstDevContain->stDevTimingCfg.u32VBackPorchPeriod, pstDevContain->stDevTimingCfg.u32VActivePeriod,
             pstDevContain->stDevTimingCfg.u32VFrontPorchPeriod);
    return enRet;
}

static void _HAL_DISP_IF_SetDeviceOutputTiming(void *pCtx, void *pCfg)
{
    DRV_DISP_CTX_Config_t *pstDispCtxCfg = (DRV_DISP_CTX_Config_t *)pCtx;
    HAL_DISP_ST_DeviceTimingInfo_t *pstDeviceTimingInfo = (HAL_DISP_ST_DeviceTimingInfo_t *)pCfg;
    DRV_DISP_CTX_DeviceContain_t *pstDevContain;

    pstDevContain = pstDispCtxCfg->pstCtxContain->pstDevContain[pstDispCtxCfg->u32ContainIdx];
    DISP_DBG(1083, DISP_DBG_LEVEL_HAL, ", ConId:%d DevId:%d, Interface:%s, TimingId:%s\n", pstDispCtxCfg->u32ContainIdx,
             pstDevContain->u32DevId, PARSING_INTERFACE_TYPE(pstDevContain->u32Interface),
             PARSING_OUTPUT_TIMING(pstDeviceTimingInfo->eTimeType));
    _HAL_DISP_IF_CheckTimingChange(pstDispCtxCfg, pstDeviceTimingInfo);
    _HAL_DISP_IF_SetTgenResetSt(pstDispCtxCfg, pstDeviceTimingInfo);
    _HAL_DISP_IF_SetTgenConfig(pstDispCtxCfg);
    _HAL_DISP_IF_SetRdmaPatTg(pstDispCtxCfg);
    _HAL_DISP_IF_SetTgenResetEnd(pstDispCtxCfg, pstDeviceTimingInfo);
    _HAL_DISP_IF_SetTgenFwVtt(pstDispCtxCfg);
}

static HAL_DISP_ST_QueryRet_e _HAL_DISP_IF_GetInfoDeviceParam(void *pCtx, void *pCfg)
{
    HAL_DISP_ST_QueryRet_e enRet = E_HAL_DISP_ST_QUERY_RET_OK;
    DRV_DISP_CTX_Config_t *pstDispCtxCfg = (DRV_DISP_CTX_Config_t *)pCtx;
    DRV_DISP_CTX_DeviceContain_t *pstDevContain;
    HAL_DISP_ST_DeviceParam_t *pstDevParm = (HAL_DISP_ST_DeviceParam_t *)pCfg;

    if (pstDevParm->stCsc.eCscMatrix == E_MI_DISP_CSC_MATRIX_BYPASS || pstDevParm->stCsc.eCscMatrix == E_MI_DISP_CSC_MATRIX_BT601_TO_RGB_PC
        || pstDevParm->stCsc.eCscMatrix == E_MI_DISP_CSC_MATRIX_BT709_TO_RGB_PC)
    {
        pstDevContain = pstDispCtxCfg->pstCtxContain->pstDevContain[pstDispCtxCfg->u32ContainIdx];
        CamOsMemcpy(&pstDevContain->stDeviceParam.stCsc, &pstDevParm->stCsc, sizeof(MI_DISP_Csc_t));
        pstDevContain->stDeviceParam.u32Sharpness = pstDevParm->u32Sharpness;
        pstDevContain->stDeviceParam.u32Gain = pstDevParm->u32Gain;
        pstDevContain->stDeviceParam.bEnable = pstDevParm->bEnable;
        DISP_DBG(1117, DISP_DBG_LEVEL_HAL,
                 ", ContainId:%d, DevId:%d, Matrix:%s, Luma:%d, Contrast:%d, Hue:%d, Sat:%d, Gain:%d Sharp:%d En:%d\n",
                 pstDispCtxCfg->u32ContainIdx, pstDevContain->u32DevId, PARSING_CSC_MATRIX(pstDevParm->stCsc.eCscMatrix),
                 pstDevParm->stCsc.u32Luma, pstDevParm->stCsc.u32Contrast, pstDevParm->stCsc.u32Hue, pstDevParm->stCsc.u32Saturation,
                 pstDevParm->u32Gain, pstDevParm->u32Sharpness, pstDevParm->bEnable);
    }
    else
    {
        enRet = E_HAL_DISP_ST_QUERY_RET_CFGERR;
        DISP_ERR(1128, ", Not Support %s\n", PARSING_CSC_MATRIX(pstDevParm->stCsc.eCscMatrix));
    }
    return enRet;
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
        DISP_ERR(1148, ", Trans NonLiear Fail\n");
    }
}

static HAL_DISP_ST_QueryRet_e _HAL_DISP_IF_GetInfoDeviceColorTemp(void *pCtx, void *pCfg)
{
    HAL_DISP_ST_QueryRet_e enRet = E_HAL_DISP_ST_QUERY_RET_OK;
    DRV_DISP_CTX_Config_t *pstDispCtxCfg = (DRV_DISP_CTX_Config_t *)pCtx;
    DRV_DISP_CTX_DeviceContain_t *pstDevContain;
    MI_DISP_ColorTemperature_t *pstColorTemp = (MI_DISP_ColorTemperature_t *)pCfg;

    pstDevContain = pstDispCtxCfg->pstCtxContain->pstDevContain[pstDispCtxCfg->u32ContainIdx];
    CamOsMemcpy(&pstDevContain->stColorTemp, pstColorTemp, sizeof(MI_DISP_ColorTemperature_t));
    DISP_DBG(1165, DISP_DBG_LEVEL_COLOR, ", ContainId:%d, DevId:%d, Offset(%x %x %x) Color(%x %x %x]\n", pstDispCtxCfg->u32ContainIdx,
             pstDevContain->u32DevId, pstDevContain->stColorTemp.u16RedOffset, pstDevContain->stColorTemp.u16GreenOffset,
             pstDevContain->stColorTemp.u16BlueOffset, pstDevContain->stColorTemp.u16RedColor, pstDevContain->stColorTemp.u16GreenColor,
             pstDevContain->stColorTemp.u16BlueColor);
    return enRet;
}

static void _HAL_DISP_IF_SetDeviceColorTemp(void *pCtx, void *pCfg)
{
    MI_DISP_ColorTemperature_t *pstColorTemp = (MI_DISP_ColorTemperature_t *)pCfg;
    DRV_DISP_CTX_Config_t *pstDispCtx = (DRV_DISP_CTX_Config_t *)pCtx;
    DRV_DISP_CTX_DeviceContain_t *pstDevContain;

    pstDevContain = pstDispCtx->pstCtxContain->pstDevContain[pstDispCtx->u32ContainIdx];
    HAL_DISP_COLOR_AdjustVideoRGB(g_stInterCfg[pstDevContain->u32DevId].u8ColorId, pstColorTemp->u16RedColor, pstColorTemp->u16GreenColor,
                                  pstColorTemp->u16BlueColor, pCtx);
}

static HAL_DISP_ST_QueryRet_e _HAL_DISP_IF_GetInfoDevicTimeZone(void *pCtx, void *pCfg)
{
    HAL_DISP_ST_QueryRet_e enRet = E_HAL_DISP_ST_QUERY_RET_NOTSUPPORT;

    return enRet;
}

static void _HAL_DISP_IF_SetDeviceTimeZone(void *pCtx, void *pCfg)
{
}

static HAL_DISP_ST_QueryRet_e _HAL_DISP_IF_GetInfoDevicTimeZoneConfig(void *pCtx, void *pCfg)
{
    HAL_DISP_ST_QueryRet_e enRet = E_HAL_DISP_ST_QUERY_RET_NOTSUPPORT;

    return enRet;
}

static void _HAL_DISP_IF_SetDeviceTimeZoneConfig(void *pCtx, void *pCfg)
{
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
    DISP_DBG(1234, DISP_DBG_LEVEL_HAL,
             ", ContainId:%d, DevId:%d, Total(%d %d) DeSt(%d %d), Size(%d %d), Interlace:%d, Yuv:%d\n",
             pstDispCtxCfg->u32ContainIdx, pstDevContain->u32DevId, pstDisplayInfo->u16Htotal, pstDisplayInfo->u16Vtotal,
             pstDisplayInfo->u16HdeStart, pstDisplayInfo->u16VdeStart, pstDisplayInfo->u16Width, pstDisplayInfo->u16Height,
             pstDisplayInfo->bInterlaceMode, pstDisplayInfo->bYuvOutput);
    return enRet;
}

static void _HAL_DISP_IF_SetDeviceDisplayInfo(void *pCtx, void *pCfg)
{
}

static void _HAL_DISP_IF_VidLayerResume(void *pCtx, void *pCfg)
{
    DRV_DISP_CTX_VideoLayerContain_t *pstVidContain;
    HAL_DISP_QueryCallBackFunc_t *pDispCbTbl = g_pDispCbTbl;
    DRV_DISP_CTX_Config_t *pstDispCtxCfg = (DRV_DISP_CTX_Config_t *)pCtx;
    MI_U32 u32ConId;
    MI_U8 bEnable = 1;

    for (u32ConId = 0; u32ConId < HAL_DISP_VIDLAYER_MAX; u32ConId++)
    {
        pstDispCtxCfg->enCtxType = E_DRV_DISP_CTX_TYPE_VIDLAYER;
        pstDispCtxCfg->u32ContainIdx = u32ConId;
        if (pstDispCtxCfg->pstCtxContain->bVidLayerContainUsed[u32ConId])
        {
            pstVidContain = pstDispCtxCfg->pstCtxContain->pstVidLayerContain[u32ConId];
            if (pstVidContain->pstDevCtx)
            {
                pDispCbTbl[E_HAL_DISP_ST_QUERY_VIDEOLAYER_BIND].pSetFunc(pstDispCtxCfg, NULL);
                if (pstVidContain->stAttr.stVidLayerDispWin.u16Width)
                {
                    pDispCbTbl[E_HAL_DISP_ST_QUERY_VIDEOLAYER_ATTR].pSetFunc(pstDispCtxCfg, &pstVidContain->stAttr);
                }
                pDispCbTbl[E_HAL_DISP_ST_QUERY_VIDEOLAYER_ENABLE].pSetFunc(pstDispCtxCfg, &bEnable);
                DISP_DBG(1275, DISP_DBG_LEVEL_HAL, ", STR:OK Id:%d\n", u32ConId);
            }
        }
    }
}

static HAL_DISP_ST_QueryRet_e _HAL_DISP_IF_GetInfoVidLayerInit(void *pCtx, void *pCfg)
{
    HAL_DISP_ST_QueryRet_e enRet = E_HAL_DISP_ST_QUERY_RET_OK;

    return enRet;
}

static void _HAL_DISP_IF_SetVidLayerInit(void *pCtx, void *pCfg)
{
}

static HAL_DISP_ST_QueryRet_e _HAL_DISP_IF_GetInfoVidLayerEnable(void *pCtx, void *pCfg)
{
    HAL_DISP_ST_QueryRet_e enRet = E_HAL_DISP_ST_QUERY_RET_NONEED;

    return enRet;
}

static void _HAL_DISP_IF_SetVidLayerEnable(void *pCtx, void *pCfg)
{
}

static HAL_DISP_ST_QueryRet_e _HAL_DISP_IF_GetInfoVidLayerBind(void *pCtx, void *pCfg)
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
        if (pstVidLayerContain->pstDevCtx)
        {
            enRet = E_HAL_DISP_ST_QUERY_RET_CFGERR;
            DISP_ERR(1324, ", VidLayerContainId:%d, VidLayerType:%d,  Arelady Bind The Device\n", pstDispVideoLayerCtx->u32ContainIdx,
                     pstVidLayerContain->eVidLayerType);
        }
        else
        {
            DISP_DBG(1329, DISP_DBG_LEVEL_HAL, ", DevContainId:%d, DevId:%d, VidLayerContainId:%d, VidLayerType:%d\n",
                     pstDispDevCtx->u32ContainIdx, pstDevContain->u32DevId, pstDispVideoLayerCtx->u32ContainIdx,
                     pstVidLayerContain->eVidLayerType);
            pstVidLayerContain->pstDevCtx = pstDevContain;
            pstDevContain->pstVidLayeCtx[pstVidLayerContain->eVidLayerType] = pstVidLayerContain;
            pstDevContain->eBindVideoLayer |= 1 << pstVidLayerContain->eVidLayerType;
        }
    }
    else
    {
        enRet = E_HAL_DISP_ST_QUERY_RET_CFGERR;
        DISP_ERR(1341, ", DevContainId:%d, DevId:%d(%s), VidLayerContainId:%d, VidLayerType:%d(%s)\n", pstDispDevCtx->u32ContainIdx,
                 pstDevContain->u32DevId, PARSING_CTX_TYPE(pstDispDevCtx->enCtxType), pstDispVideoLayerCtx->u32ContainIdx,
                 pstVidLayerContain->eVidLayerType, PARSING_CTX_TYPE(pstDispVideoLayerCtx->enCtxType));
    }
    return enRet;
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
            DISP_DBG(1372, DISP_DBG_LEVEL_HAL, ", DevContainId:%d, DevId:%d, VidLayerContainId:%d, VidLayrId:%d\n",
                     pstDispDevCtx->u32ContainIdx, pstDevContain->u32DevId, pstDispVideoLayerCtx->u32ContainIdx,
                     pstDevContain->eBindVideoLayer);
        }
        else
        {
            enRet = E_HAL_DISP_ST_QUERY_RET_CFGERR;
            DISP_ERR(1379, ", DevContainId:%d, DevId:%d,(%px) != VidLayerContainId:%d, VidLayerType:%d(%px)\n",
                     pstDispDevCtx->u32ContainIdx, pstDevContain->u32DevId, pstDevContain, pstDispVideoLayerCtx->u32ContainIdx,
                     pstVidLayerContain->eVidLayerType, pstVidLayerContain->pstDevCtx);
        }
    }
    else
    {
        enRet = E_HAL_DISP_ST_QUERY_RET_CFGERR;
        DISP_ERR(1388, ", DevContainId:%d, DevId:%d(%s), VidLayerContainId:%d, VidLayerType:%d(%s)\n", pstDispDevCtx->u32ContainIdx,
                 pstDevContain->u32DevId, PARSING_CTX_TYPE(pstDispDevCtx->enCtxType), pstDispVideoLayerCtx->u32ContainIdx,
                 pstVidLayerContain->eVidLayerType, PARSING_CTX_TYPE(pstDispVideoLayerCtx->enCtxType));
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
    HAL_DISP_ST_QueryRet_e enRet = E_HAL_DISP_ST_QUERY_RET_NONEED;

    return enRet;
}

static void _HAL_DISP_IF_SetVidLayerAttr(void *pCtx, void *pCfg)
{
}

static HAL_DISP_ST_QueryRet_e _HAL_DISP_IF_GetInfoImiStartAddr(void *pCtx, void *pCfg)
{
    HAL_DISP_ST_QueryRet_e enRet = E_HAL_DISP_ST_QUERY_RET_NOTSUPPORT;

    return enRet;
}

static void _HAL_DISP_IF_SetImiStartAddr(void *pCtx, void *pCfg)
{
}

static HAL_DISP_ST_QueryRet_e _HAL_DISP_IF_GetInfoVidLayerCompress(void *pCtx, void *pCfg)
{
    HAL_DISP_ST_QueryRet_e enRet = E_HAL_DISP_ST_QUERY_RET_NOTSUPPORT;

    return enRet;
}

static void _HAL_DISP_IF_SetVidLayerComporess(void *pCtx, void *pCfg)
{
}

static HAL_DISP_ST_QueryRet_e _HAL_DISP_IF_GetInfoVidLayerPriority(void *pCtx, void *pCfg)
{
    HAL_DISP_ST_QueryRet_e enRet = E_HAL_DISP_ST_QUERY_RET_NONEED;

    return enRet;
}

static void _HAL_DISP_IF_SetVidLayerPriority(void *pCtx, void *pCfg)
{
}

static HAL_DISP_ST_QueryRet_e _HAL_DISP_IF_GetInfoVidLayerBufferFire(void *pCtx, void *pCfg)
{
    HAL_DISP_ST_QueryRet_e enRet = E_HAL_DISP_ST_QUERY_RET_NOTSUPPORT;

    return enRet;
}

static void _HAL_DISP_IF_SetVidLayerBufferFire(void *pCtx, void *pCfg)
{
}

static HAL_DISP_ST_QueryRet_e _HAL_DISP_IF_GetInfoVidLayerCheckFire(void *pCtx, void *pCfg)
{
    HAL_DISP_ST_QueryRet_e enRet = E_HAL_DISP_ST_QUERY_RET_NOTSUPPORT;

    return enRet;
}

static void _HAL_DISP_IF_SetVidLayerCheckFire(void *pCtx, void *pCfg)
{
}

static void _HAL_DISP_IF_InportResume(void *pCtx, void *pCfg)
{
    DRV_DISP_CTX_InputPortContain_t *pstInportContain;
    HAL_DISP_QueryCallBackFunc_t *pDispCbTbl = g_pDispCbTbl;
    DRV_DISP_CTX_Config_t *pstDispCtxCfg = (DRV_DISP_CTX_Config_t *)pCtx;
    MI_U32 u32ConId;

    for (u32ConId = 0; u32ConId < HAL_DISP_INPUTPORT_MAX; u32ConId++)
    {
        pstDispCtxCfg->enCtxType = E_DRV_DISP_CTX_TYPE_INPUTPORT;
        pstDispCtxCfg->u32ContainIdx = u32ConId;
        if (pstDispCtxCfg->pstCtxContain->bInputPortContainUsed[u32ConId])
        {
            pstInportContain = pstDispCtxCfg->pstCtxContain->pstInputPortContain[u32ConId];
            if (pstInportContain->stAttr.u16SrcWidth)
            {
                pDispCbTbl[E_HAL_DISP_ST_QUERY_INPUTPORT_ATTR].pSetFunc(pstDispCtxCfg, &pstInportContain->stAttr);
            }
            DISP_DBG(1513, DISP_DBG_LEVEL_HAL, ", STR:OK Id:%d\n", u32ConId);
        }
    }
}

static HAL_DISP_ST_QueryRet_e _HAL_DISP_IF_GetInfoInputPortInit(void *pCtx, void *pCfg)
{
    HAL_DISP_ST_QueryRet_e enRet = E_HAL_DISP_ST_QUERY_RET_OK;

    return enRet;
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
    MI_U32 u32VidLayerId;

    pstInputPortContain = pstDispCtxCfg->pstCtxContain->pstInputPortContain[pstDispCtxCfg->u32ContainIdx];
    pstVidLayerContain = (DRV_DISP_CTX_VideoLayerContain_t *)pstInputPortContain->pstVidLayerContain;
    u32VidLayerId = pstVidLayerContain->eVidLayerType;
    if (pstInputPortContain->bEnInPort == 0 && *pbEnable == 1)
    {
        pstInputPortContain->u16FlipFrontPorchCnt = 0;
    }
    pstInputPortContain->bEnInPort = *pbEnable;
    DISP_DBG(1552, DISP_DBG_LEVEL_HAL, ", video_id=%d, Port_id:%d En:%d\n", u32VidLayerId, pstInputPortContain->u32PortId,
             pstInputPortContain->bEnInPort);
    DISP_DBG(1555, DISP_DBG_LEVEL_HAL, ", En:%d\n", *pbEnable);
    if (pstInputPortContain->u32PortId > HAL_DISP_INPUTPORT_MAX)
    {
        DISP_ERR(1560, ", Port_id:%d is not support\n", pstInputPortContain->u32PortId);
        enRet = E_HAL_DISP_ST_QUERY_RET_NOTSUPPORT;
    }
    return enRet;
}

static void _HAL_DISP_IF_SetInputPortEnable(void *pCtx, void *pCfg)
{
    DRV_DISP_CTX_Config_t *pstDispCtxCfg = (DRV_DISP_CTX_Config_t *)pCtx;
    HAL_DISP_UTILITY_CmdqContext_t *pstCmdqCtx = NULL;
    MI_U8 *pbEnable = (MI_U8 *)pCfg;
    MI_U16 bMute;

    if (HAL_DISP_UTILITY_R2BYTEMaskDirect(0x1210F4, 0x0001) == 0)
    {
        HAL_DISP_SetSgRdmaEn(pstDispCtxCfg, pCfg);
    }
    else
    {
        DISP_ERR(1587, ", RDMA is used by SCL!\n");
    }
    HAL_DISP_GetCmdqByCtx(pstDispCtxCfg, (void **)&pstCmdqCtx);
    bMute = *pbEnable ? 0 : 1;
    if (bMute || pstCmdqCtx->u16WaitDoneCnt)
    {
        HAL_DISP_SetFrameColorForce(bMute, pstDispCtxCfg);
    }
}

static HAL_DISP_ST_QueryRet_e _HAL_DISP_IF_GetInfoInputPortAttr(void *pCtx, void *pCfg)
{
    HAL_DISP_ST_QueryRet_e enRet = E_HAL_DISP_ST_QUERY_RET_OK;
    DRV_DISP_CTX_Config_t *pstDispCtxCfg = (DRV_DISP_CTX_Config_t *)pCtx;
    MI_DISP_InputPortAttr_t *pstHalInputPortCfg = (MI_DISP_InputPortAttr_t *)pCfg;
    DRV_DISP_CTX_InputPortContain_t *pstInputPortContain;
    DRV_DISP_CTX_VideoLayerContain_t *pstVidLayerContain;
    MI_U32 u32VidLayerId;

    pstInputPortContain = pstDispCtxCfg->pstCtxContain->pstInputPortContain[pstDispCtxCfg->u32ContainIdx];
    pstVidLayerContain = (DRV_DISP_CTX_VideoLayerContain_t *)pstInputPortContain->pstVidLayerContain;
    u32VidLayerId = pstVidLayerContain->eVidLayerType;
    CamOsMemcpy(&pstInputPortContain->stAttr, pstHalInputPortCfg, sizeof(MI_DISP_InputPortAttr_t));
    DISP_DBG(1614, DISP_DBG_LEVEL_HAL, ", video_id=%d, The settings of Port_id:%d\n", u32VidLayerId, pstInputPortContain->u32PortId);
    DISP_DBG(1617, DISP_DBG_LEVEL_HAL, ", Disp(%d %d %d %d) Src(%d %d)\n", pstHalInputPortCfg->stDispWin.u16X,
             pstHalInputPortCfg->stDispWin.u16Y, pstHalInputPortCfg->stDispWin.u16Width, pstHalInputPortCfg->stDispWin.u16Height,
             pstHalInputPortCfg->u16SrcWidth, pstHalInputPortCfg->u16SrcHeight);
    if (pstInputPortContain->u32PortId > HAL_DISP_INPUTPORT_MAX)
    {
        DISP_ERR(1625, ", Port_id:%d does not support\n", pstInputPortContain->u32PortId);
        enRet = E_HAL_DISP_ST_QUERY_RET_NOTSUPPORT;
    }
    return enRet;
}

static void _HAL_DISP_IF_SetInputPortAttr(void *pCtx, void *pCfg)
{
    DRV_DISP_CTX_Config_t *pstDispCtxCfg = (DRV_DISP_CTX_Config_t *)pCtx;
    MI_DISP_InputPortAttr_t *pstHalInputPortCfg = (MI_DISP_InputPortAttr_t *)pCfg;
    DRV_DISP_CTX_DeviceContain_t *pstDevContain = pstDispCtxCfg->pstCtxContain->pstDevContain[pstDispCtxCfg->u32ContainIdx];
    HAL_DISP_ST_DeviceTimingConfig_t *pstDeviceTimingCfg = &pstDevContain->stDevTimingCfg;
    MI_U16 u16HdeSt, u16VdeSt;

    if (pstDevContain->u32Interface == MHAL_DISP_INTF_BT656 || pstDevContain->u32Interface == MHAL_DISP_INTF_BT1120)
    {
        u16HdeSt = pstDeviceTimingCfg->u16Htotal - pstDeviceTimingCfg->u16Hactive + pstHalInputPortCfg->stDispWin.u16X;
    }
    else
    {
        u16HdeSt = pstDeviceTimingCfg->u16Hstart + pstHalInputPortCfg->stDispWin.u16X;
    }
    u16VdeSt = pstDeviceTimingCfg->u16Vstart + pstHalInputPortCfg->stDispWin.u16Y;
    HAL_DISP_SetTgenVdeSt(u16VdeSt, pstDispCtxCfg);
    HAL_DISP_SetTgenVdeEnd(u16VdeSt + pstHalInputPortCfg->stDispWin.u16Height - 1, pstDispCtxCfg);
    HAL_DISP_SetTgenHdeSt(u16HdeSt, pstDispCtxCfg);
    HAL_DISP_SetTgenHdeEnd(u16HdeSt + pstHalInputPortCfg->stDispWin.u16Width - 1, pstDispCtxCfg);
}

static HAL_DISP_ST_QueryRet_e _HAL_DISP_IF_GetInfoInputPortShow(void *pCtx, void *pCfg)
{
    HAL_DISP_ST_QueryRet_e enRet = E_HAL_DISP_ST_QUERY_RET_NOTSUPPORT;

    return enRet;
}

static void _HAL_DISP_IF_SetInputPortShow(void *pCtx, void *pCfg)
{
}

static HAL_DISP_ST_QueryRet_e _HAL_DISP_IF_GetInfoInputPortHide(void *pCtx, void *pCfg)
{
    HAL_DISP_ST_QueryRet_e enRet = E_HAL_DISP_ST_QUERY_RET_NOTSUPPORT;

    return enRet;
}

static void _HAL_DISP_IF_SetInputPortHide(void *pCtx, void *pCfg)
{
}

static HAL_DISP_ST_QueryRet_e _HAL_DISP_IF_GetInfoInputPortBegin(void *pCtx, void *pCfg)
{
    HAL_DISP_ST_QueryRet_e enRet = E_HAL_DISP_ST_QUERY_RET_NOTSUPPORT;

    return enRet;
}

static void _HAL_DISP_IF_SetInputPortBegin(void *pCtx, void *pCfg)
{
}

static HAL_DISP_ST_QueryRet_e _HAL_DISP_IF_GetInfoInputPortEnd(void *pCtx, void *pCfg)
{
    HAL_DISP_ST_QueryRet_e enRet = E_HAL_DISP_ST_QUERY_RET_NOTSUPPORT;

    return enRet;
}

static void _HAL_DISP_IF_SetInputPortEnd(void *pCtx, void *pCfg)
{
}

static HAL_DISP_ST_QueryRet_e _HAL_DISP_IF_GetInfoInputPortFlip(void *pCtx, void *pCfg)
{
    MI_U16 i;
    HAL_DISP_ST_QueryRet_e enRet = E_HAL_DISP_ST_QUERY_RET_OK;
    DRV_DISP_CTX_Config_t *pstDispCtxCfg = (DRV_DISP_CTX_Config_t *)pCtx;
    MI_DISP_IMPL_MhalVideoFrameData_t *pstFramedata = (MI_DISP_IMPL_MhalVideoFrameData_t *)pCfg;
    DRV_DISP_CTX_InputPortContain_t *pstInputPortContain;

    pstInputPortContain = pstDispCtxCfg->pstCtxContain->pstInputPortContain[pstDispCtxCfg->u32ContainIdx];
    CamOsMemcpy(&pstInputPortContain->stFrameData, pstFramedata, sizeof(MI_DISP_IMPL_MhalVideoFrameData_t));
    for (i = 0; i < 3; i++)
    {
        if (pstInputPortContain->stFrameData.aPhyAddr[i] & 0xF)
        {
            enRet = E_HAL_DISP_ST_QUERY_RET_CFGERR;
            DISP_ERR(1734, ", PHY_ADDR should be 16 align, addr[%d](%08llx)\n", i, pstInputPortContain->stFrameData.aPhyAddr[i]);
        }
    }
    for (i = 0; i < 3; i++)
    {
        if ((pstFramedata->ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV || pstFramedata->ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YVYU
             || pstFramedata->ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_UYVY
             || pstFramedata->ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_VYUY)
            && i == 0)
        {
            pstInputPortContain->stFrameData.au32Stride[i] = pstInputPortContain->stFrameData.au32Stride[i] >> 1;
        }
        else if ((pstFramedata->ePixelFormat == E_MI_SYS_PIXEL_FRAME_ARGB8888 || pstFramedata->ePixelFormat == E_MI_SYS_PIXEL_FRAME_ABGR8888
                  || pstFramedata->ePixelFormat == E_MI_SYS_PIXEL_FRAME_BGRA8888)
                 && i == 0)
        {
            pstInputPortContain->stFrameData.au32Stride[i] = pstInputPortContain->stFrameData.au32Stride[i] >> 2;
        }
        if ((pstFramedata->ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR || pstFramedata->ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR)
            && i != 0)
        {
            pstInputPortContain->stFrameData.au32Stride[i] = pstInputPortContain->stFrameData.au32Stride[i] << 1;
        }
    }
    DISP_DBG(1763, DISP_DBG_LEVEL_HAL, ", Fmt:%s, PhyAddr(%08llx, %08llx, %08llx), Stride(%d %d %d)\n",
             PARSING_PIXEL_FORMAT(pstInputPortContain->stFrameData.ePixelFormat), pstInputPortContain->stFrameData.aPhyAddr[0],
             pstInputPortContain->stFrameData.aPhyAddr[1], pstInputPortContain->stFrameData.aPhyAddr[2],
             pstInputPortContain->stFrameData.au32Stride[0], pstInputPortContain->stFrameData.au32Stride[1],
             pstInputPortContain->stFrameData.au32Stride[2]);
    return enRet;
}

static void _HAL_DISP_IF_SetInputPortFlip(void *pCtx, void *pCfg)
{
    DRV_DISP_CTX_Config_t *pstDispCtxCfg = (DRV_DISP_CTX_Config_t *)pCtx;
    MI_DISP_IMPL_MhalVideoFrameData_t *pstFramedata = (MI_DISP_IMPL_MhalVideoFrameData_t *)pCfg;

    HAL_DISP_SetInputPortCrop(pstDispCtxCfg);
    HAL_DISP_SetSgRdmaCfg(pstFramedata->ePixelFormat, pstDispCtxCfg);
    HAL_DISP_SetSgRdmaSize(pstFramedata->ePixelFormat, pstDispCtxCfg);
    HAL_DISP_SetSgRdmaBufConfig(pstDispCtxCfg);
    HAL_DISP_SetSgRdmaFifoPush(pstDispCtxCfg);
}

static HAL_DISP_ST_QueryRet_e _HAL_DISP_IF_GetInfoInputPortRotate(void *pCtx, void *pCfg)
{
    HAL_DISP_ST_QueryRet_e enRet = E_HAL_DISP_ST_QUERY_RET_NOTSUPPORT;

    return enRet;
}

static void _HAL_DISP_IF_SetInputPortRotate(void *pCtx, void *pCfg)
{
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
        DISP_ERR(1817, ", Crop size(%d, %d) need to be equal to disp win size(%d, %d)\n", pstHalInputPortCfg->u16Width,
                 pstHalInputPortCfg->u16Height, pstInputPortContain->stAttr.stDispWin.u16Width,
                 pstInputPortContain->stAttr.stDispWin.u16Height);
        enRet = E_HAL_DISP_ST_QUERY_RET_CFGERR;
    }
    else
    {
        CamOsMemcpy(&pstInputPortContain->stCrop, pstHalInputPortCfg, sizeof(MI_DISP_VidWinRect_t));
        DISP_DBG(1825, DISP_DBG_LEVEL_HAL, ", Crop(%d %d %d %d)\n", pstHalInputPortCfg->u16X, pstHalInputPortCfg->u16Y,
                 pstHalInputPortCfg->u16Width, pstHalInputPortCfg->u16Height);
    }
    return enRet;
}

static void _HAL_DISP_IF_SetInputPortCrop(void *pCtx, void *pCfg)
{
}

static HAL_DISP_ST_QueryRet_e _HAL_DISP_IF_GetInfoInputPortRingBuffAttr(void *pCtx, void *pCfg)
{
    HAL_DISP_ST_QueryRet_e enRet = E_HAL_DISP_ST_QUERY_RET_NOTSUPPORT;

    return enRet;
}

static void _HAL_DISP_IF_SetInputPortRingBuffAttr(void *pCtx, void *pCfg)
{
}

static HAL_DISP_ST_QueryRet_e _HAL_DISP_IF_GetInfoClkGet(void *pCtx, void *pCfg)
{
    HAL_DISP_ST_QueryRet_e enRet = E_HAL_DISP_ST_QUERY_RET_OK;
    HAL_DISP_ST_ClkConfig_t *pstClkCfg = (HAL_DISP_ST_ClkConfig_t *)pCfg;
    MI_U8 u8ClkName[E_HAL_DISP_CLK_NUM][20] = {"fclk", "disp_pixel_0", "disppll"};
    MI_U32 i;

    pstClkCfg->u32Num = E_HAL_DISP_CLK_NUM;
    for (i = 0; i < E_HAL_DISP_CLK_NUM; i++)
    {
        _HAL_DISP_IF_ClkGet((HAL_DISP_CLK_Type_e)i, pstClkCfg);
        DISP_DBG(1861, DISP_DBG_LEVEL_CLK, ", CLK_%-10s: En:%d, Rate:%d\n", u8ClkName[i], pstClkCfg->bEn[i], pstClkCfg->u32Rate[i]);
    }
    return enRet;
}

static void _HAL_DISP_IF_SetClkGet(void *pCtx, void *pCfg)
{
}

static HAL_DISP_ST_QueryRet_e _HAL_DISP_IF_GetInfoClkSet(void *pCtx, void *pCfg)
{
    HAL_DISP_ST_QueryRet_e enRet = E_HAL_DISP_ST_QUERY_RET_OK;
    HAL_DISP_ST_ClkConfig_t *pstClkCfg = (HAL_DISP_ST_ClkConfig_t *)pCfg;

    if (pstClkCfg->u32Num != E_HAL_DISP_CLK_NUM)
    {
        enRet = E_HAL_DISP_ST_QUERY_RET_CFGERR;
        DISP_ERR(1883, ", Clk Num (%d) is not match %d\n", pstClkCfg->u32Num, E_HAL_DISP_CLK_NUM);
    }
    else
    {
        MI_U32 i;
        MI_U8 au8ClkName[E_HAL_DISP_CLK_NUM][20] = {"fclk", "disp_pixel_0", "disppll"};

        for (i = 0; i < E_HAL_DISP_CLK_NUM; i++)
        {
            DISP_DBG(1893, DISP_DBG_LEVEL_CLK, ", CLK_%s: En:%d, Rate:%d\n", au8ClkName[i], pstClkCfg->bEn[i], pstClkCfg->u32Rate[i]);
        }
    }
    return enRet;
}

static void _HAL_DISP_IF_SetClkSet(void *pCtx, void *pCfg)
{
    HAL_DISP_ST_ClkConfig_t *pstClkCfg = (HAL_DISP_ST_ClkConfig_t *)pCfg;
    MI_U32 i;

    for (i = 0; i < E_HAL_DISP_CLK_NUM; i++)
    {
        _HAL_DISP_IF_ClkSet((HAL_DISP_CLK_Type_e)i, pstClkCfg);
    }
}

static HAL_DISP_ST_QueryRet_e _HAL_DISP_IF_GetInfoPqSet(void *pCtx, void *pCfg)
{
    HAL_DISP_ST_QueryRet_e enRet = E_HAL_DISP_ST_QUERY_RET_NOTSUPPORT;

    return enRet;
}

static void _HAL_DISP_IF_SetPqSet(void *pCtx, void *pCfg)
{
}

static HAL_DISP_ST_QueryRet_e _HAL_DISP_IF_GetInfoPqGet(void *pCtx, void *pCfg)
{
    HAL_DISP_ST_QueryRet_e enRet = E_HAL_DISP_ST_QUERY_RET_NOTSUPPORT;

    return enRet;
}

static void _HAL_DISP_IF_SetPqGet(void *pCtx, void *pCfg)
{
}

static HAL_DISP_ST_QueryRet_e _HAL_DISP_IF_GetInfoDrvTurningSet(void *pCtx, void *pCfg)
{
    HAL_DISP_ST_QueryRet_e enRet = E_HAL_DISP_ST_QUERY_RET_NOTSUPPORT;

    return enRet;
}

static void _HAL_DISP_IF_SetDrvTurningSet(void *pCtx, void *pCfg)
{
}

static HAL_DISP_ST_QueryRet_e _HAL_DISP_IF_GetInfoDrvTurningGet(void *pCtx, void *pCfg)
{
    HAL_DISP_ST_QueryRet_e enRet = E_HAL_DISP_ST_QUERY_RET_NOTSUPPORT;

    return enRet;
}

static void _HAL_DISP_IF_SetDrvTurningGet(void *pCtx, void *pCfg)
{
}

static HAL_DISP_ST_QueryRet_e _HAL_DISP_IF_GetInfoDbgmgGet(void *pCtx, void *pCfg)
{
    HAL_DISP_ST_QueryRet_e enRet = E_HAL_DISP_ST_QUERY_RET_OK;
    HAL_DISP_UTILITY_CmdqContext_t *pstCmdqCtx = NULL;
    HAL_DISP_ST_DbgmgConfig_t *pstDbgmgCfg = (HAL_DISP_ST_DbgmgConfig_t *)pCfg;

    HAL_DISP_GetCmdqByCtx(pCtx, (void **)&pstCmdqCtx);
    CamProcSeqPrintf(pstDbgmgCfg->pData, "Cmdq_%d::  WaitCnt:%d, FlipCnt:%d\n", pstCmdqCtx->s32UtilityId, pstCmdqCtx->u16WaitDoneCnt,
                     pstCmdqCtx->u16RegFlipCnt);
    return enRet;
}

static void _HAL_DISP_IF_SetDbgmgGet(void *pCtx, void *pCfg)
{
}

static HAL_DISP_ST_QueryRet_e _HAL_DISP_IF_GetInfoRegAccess(void *pCtx, void *pCfg)
{
    HAL_DISP_ST_QueryRet_e enRet = E_HAL_DISP_ST_QUERY_RET_OK;
    DRV_DISP_CTX_Config_t *pstDispCtxCfg = (DRV_DISP_CTX_Config_t *)pCtx;
    void *pstCmdqCtx = NULL;

    if (HAL_DISP_GetCmdqByCtx(pstDispCtxCfg, &pstCmdqCtx))
    {
        DISP_DBG(1993, DISP_DBG_LEVEL_UTILITY, ", AccessMode:%s, CmdqHandler:%px\n",
                 PARSING_REG_ACCESS_MODE(((HAL_DISP_UTILITY_CmdqContext_t *)pstCmdqCtx)->s32UtilityId), pstCmdqCtx);
    }
    else
    {
        enRet = E_HAL_DISP_ST_QUERY_RET_CFGERR;
        DISP_ERR(2000, ", Unknow CTX Type:%d\n", pstDispCtxCfg->enCtxType);
    }
    return enRet;
}

static void _HAL_DISP_IF_SetRegAccess(void *pCtx, void *pCfg)
{
    HAL_DISP_UTILITY_CmdqContext_t *pstCmdqCtx = NULL;

    HAL_DISP_GetCmdqByCtx(pCtx, (void **)&pstCmdqCtx);
    if (pstCmdqCtx)
    {
        DISP_DBG(2017, DISP_DBG_LEVEL_UTILITY, ", Id:%s Change AccessMode Not support:, CmdqHandler:%px\n",
                 PARSING_REG_ACCESS_MODE(pstCmdqCtx->s32UtilityId), pstCmdqCtx);
    }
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
                DISP_DBG(2044, DISP_DBG_LEVEL_CMDQ, ", CtxType:%s, CmdqId:%d, RIU MODE\n", PARSING_CTX_TYPE(pstDispCtxCfg->enCtxType),
                         pstCmdqCtx->s32UtilityId);
            }
            else
            {
                DISP_DBG(2049, DISP_DBG_LEVEL_CMDQ, ", CtxType:%s, CmdqId:%d, CMDQ MODE\n", PARSING_CTX_TYPE(pstDispCtxCfg->enCtxType),
                         pstCmdqCtx->s32UtilityId);
            }
        }
        else
        {
            enRet = E_HAL_DISP_ST_QUERY_RET_CFGERR;
            DISP_ERR(2056, ", CtxType:%s, CmdqId:%d, CmdqCtx:%px, CmdqHander:%px \n", PARSING_CTX_TYPE(pstDispCtxCfg->enCtxType),
                     pstCmdqCtx->s32UtilityId, pstCmdqCtx, pstRegFlipCfg->pCmdqInf);
        }
    }
    else
    {
        enRet = E_HAL_DISP_ST_QUERY_RET_CFGERR;
        DISP_ERR(2064, ", Get Cmdq Ctx Fail, CtxType:%s\n", PARSING_CTX_TYPE(pstDispCtxCfg->enCtxType));
    }
    return enRet;
}

static void _HAL_DISP_IF_SetRegFlip(void *pCtx, void *pCfg)
{
    DRV_DISP_CTX_Config_t *pstDispCtxCfg = (DRV_DISP_CTX_Config_t *)pCtx;
    void *pstCmdqCtx = NULL;
    MI_DISP_IMPL_MhalRegFlipConfig_t *pstRegFlipCfg = (MI_DISP_IMPL_MhalRegFlipConfig_t *)pCfg;

    if (pstDispCtxCfg->enCtxType == E_DRV_DISP_CTX_TYPE_DEVICE)
    {
        HAL_DISP_GetCmdqByCtx(pCtx, &pstCmdqCtx);
        DISP_DBG(2083, DISP_DBG_LEVEL_CMDQ, ", CmdqCtx:%px, bEnFlip:%hhd, Dev MODE\n", pstCmdqCtx, pstRegFlipCfg->bEnable);
        if (pstRegFlipCfg->bEnable && pstCmdqCtx)
        {
            _HAL_DISP_IF_SetRegFlipPreAct(pstDispCtxCfg);
            HAL_DISP_UTILITY_W2BYTEMSKDirectCmdqWrite(pstCmdqCtx);
            _HAL_DISP_IF_SetRegFlipPostAct(pstDispCtxCfg);
        }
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
                DISP_DBG(2118, DISP_DBG_LEVEL_CMDQ, ", CtxType:%s, CmdqId:%d, RIU MODE\n", PARSING_CTX_TYPE(pstDispCtxCfg->enCtxType),
                         pstCmdqCtx->s32UtilityId);
            }
            else
            {
                DISP_DBG(2123, DISP_DBG_LEVEL_CMDQ, ", CtxType:%s, CmdqId:%d, CMDQ MODE\n", PARSING_CTX_TYPE(pstDispCtxCfg->enCtxType),
                         pstCmdqCtx->s32UtilityId);
            }
        }
        else
        {
            enRet = E_HAL_DISP_ST_QUERY_RET_CFGERR;
            DISP_ERR(2130, ", CtxType:%s, CmdqId:%d, CmdqCtx:%px, CmdqHander:%px \n", PARSING_CTX_TYPE(pstDispCtxCfg->enCtxType),
                     pstCmdqCtx->s32UtilityId, pstCmdqCtx, pstRegWaitDoneCfg->pCmdqInf);
        }
    }
    else
    {
        enRet = E_HAL_DISP_ST_QUERY_RET_CFGERR;
        DISP_ERR(2138, ", Get Cmdq Ctx Fail, CtxType%s\n", PARSING_CTX_TYPE(pstDispCtxCfg->enCtxType));
    }
    return enRet;
}

static void _HAL_DISP_IF_SetRegWaitDone(void *pCtx, void *pCfg)
{
    DRV_DISP_CTX_Config_t *pstDispCtxCfg = (DRV_DISP_CTX_Config_t *)pCtx;
    MI_DISP_IMPL_MhalRegWaitDoneConfig_t *pstRegWaitDoneCfg = (MI_DISP_IMPL_MhalRegWaitDoneConfig_t *)pCfg;
    HAL_DISP_UTILITY_CmdqContext_t *pstCmdqCtx = NULL;

    if (pstDispCtxCfg->enCtxType == E_DRV_DISP_CTX_TYPE_DEVICE)
    {
        HAL_DISP_GetCmdqByCtx(pCtx, (void **)&pstCmdqCtx);
        if (pstRegWaitDoneCfg->pCmdqInf)
        {
            HAL_DISP_UTILITY_SetCmdqInf(pstRegWaitDoneCfg->pCmdqInf, pstCmdqCtx->s32UtilityId);
        }
        if (!(pstDispCtxCfg->pstCtxContain->pstDevContain[pstDispCtxCfg->u32ContainIdx]->u32Interface
              & (MHAL_DISP_INTF_MCU | MHAL_DISP_INTF_MCU_NOFLM)))
        {
            _HAL_DISP_IF_SetWaitDonePreAct(pstDispCtxCfg);
            HAL_DISP_UTILITY_AddWaitCmd(pstCmdqCtx);
            _HAL_DISP_IF_SetWaitDonePostAct(pstDispCtxCfg);
            if (pstDispCtxCfg->pstCtxContain->pstDevContain[pstDispCtxCfg->u32ContainIdx]->u32Interface
                & (MHAL_DISP_INTF_TTL | MHAL_DISP_INTF_BT656 | MHAL_DISP_INTF_BT601 | MHAL_DISP_INTF_BT1120 | MHAL_DISP_INTF_MCU
                   | MHAL_DISP_INTF_SRGB | MHAL_DISP_INTF_MCU_NOFLM | MHAL_DISP_INTF_BT1120_DDR))
            {
                HAL_DISP_UTILITY_AddW2BYTEMSK(0x123E46, 0, 0x0010, pstCmdqCtx);
            }
        }
    }
}

static HAL_DISP_ST_QueryRet_e _HAL_DISP_IF_GetInfoRegDeActive(void *pCtx, void *pCfg)
{
    HAL_DISP_ST_QueryRet_e enRet = E_HAL_DISP_ST_QUERY_RET_OK;
    DRV_DISP_CTX_Config_t *pstDispCtxCfg = (DRV_DISP_CTX_Config_t *)pCtx;
    HAL_DISP_UTILITY_CmdqContext_t *pstCmdqCtx = NULL;
    MI_DISP_IMPL_MhalCmdqInfConfig_t *pstRegDeActiveCfg = (MI_DISP_IMPL_MhalCmdqInfConfig_t *)pCfg;

    if (HAL_DISP_GetCmdqByCtx(pCtx, (void **)&pstCmdqCtx))
    {
        if (pstCmdqCtx)
        {
            HAL_DISP_UTILITY_SetCmdqInf(pstRegDeActiveCfg->pCmdqInf, pstCmdqCtx->s32UtilityId);
            if (HAL_DISP_UTILITY_GetRegAccessMode(pstCmdqCtx->s32UtilityId) == E_MI_DISP_REG_ACCESS_CPU || pstRegDeActiveCfg->pCmdqInf == NULL)
            {
                DISP_DBG(2200, DISP_DBG_LEVEL_CMDQ, ", CtxType:%s, CmdqId:%d, RIU MODE\n", PARSING_CTX_TYPE(pstDispCtxCfg->enCtxType),
                         pstCmdqCtx->s32UtilityId);
            }
            else
            {
                DISP_DBG(2205, DISP_DBG_LEVEL_CMDQ, ", CtxType:%s, CmdqId:%d, CMDQ MODE\n", PARSING_CTX_TYPE(pstDispCtxCfg->enCtxType),
                         pstCmdqCtx->s32UtilityId);
            }
        }
        else
        {
            enRet = E_HAL_DISP_ST_QUERY_RET_CFGERR;
            DISP_ERR(2211, "\n");
            DISP_ERR(2213, ", CtxType:%s, CmdqId:%d, CmdqCtx:%px, CmdqHander:%px \n", PARSING_CTX_TYPE(pstDispCtxCfg->enCtxType),
                     pstCmdqCtx->s32UtilityId, pstCmdqCtx, pstRegDeActiveCfg->pCmdqInf);
        }
    }
    else
    {
        enRet = E_HAL_DISP_ST_QUERY_RET_CFGERR;
        DISP_ERR(2221, ", Get Cmdq Ctx Fail, CtxType:%s\n", PARSING_CTX_TYPE(pstDispCtxCfg->enCtxType));
    }
    return enRet;
}

static void _HAL_DISP_IF_SetRegDeActive(void *pCtx, void *pCfg)
{
    DRV_DISP_CTX_Config_t *pstDispCtxCfg = (DRV_DISP_CTX_Config_t *)pCtx;
    MI_DISP_IMPL_MhalCmdqInfConfig_t *pstRegDeActiveCfg = (MI_DISP_IMPL_MhalCmdqInfConfig_t *)pCfg;
    HAL_DISP_UTILITY_CmdqContext_t *pstCmdqCtx = NULL;

    if (pstDispCtxCfg->enCtxType == E_DRV_DISP_CTX_TYPE_DEVICE)
    {
        HAL_DISP_GetCmdqByCtx(pCtx, (void **)&pstCmdqCtx);
        if (pstRegDeActiveCfg->pCmdqInf)
        {
            HAL_DISP_UTILITY_SetCmdqInf(pstRegDeActiveCfg->pCmdqInf, pstCmdqCtx->s32UtilityId);
        }
        if (!(pstDispCtxCfg->pstCtxContain->pstDevContain[pstDispCtxCfg->u32ContainIdx]->u32Interface
              & (MHAL_DISP_INTF_MCU | MHAL_DISP_INTF_MCU_NOFLM)))
        {
            _HAL_DISP_IF_SetWaitDeActivePreAct(pstDispCtxCfg);
            HAL_DISP_UTILITY_AddWaitCmd(pstCmdqCtx);
            _HAL_DISP_IF_SetWaitDeActivePostAct(pstDispCtxCfg);
        }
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
            DISP_ERR(2277, ", VidLayerId:%d, is out of range\n", pstHwInfoCfg->u32Id);
            enRet = E_HAL_DISP_ST_QUERY_RET_CFGERR;
        }
    }
    else if (pstHwInfoCfg->eType == E_HAL_DISP_ST_HW_INFO_DMA)
    {
        pstHwInfoCfg->u32Count = HAL_DISP_DMA_MAX;
    }
    else
    {
        DISP_ERR(2299, ", Unknown Type:%d\n", pstHwInfoCfg->eType);
        enRet = E_HAL_DISP_ST_QUERY_RET_CFGERR;
    }
    return enRet;
}

static void _HAL_DISP_IF_SetHwInfoConfig(void *pCtx, void *pCfg)
{
}

static HAL_DISP_ST_QueryRet_e _HAL_DISP_IF_GetInfoClkInit(void *pCtx, void *pCfg)
{
    HAL_DISP_ST_QueryRet_e enRet = E_HAL_DISP_ST_QUERY_RET_OK;
    HAL_DISP_ST_ClkInitConfig_t *pstClkInitCfg = (HAL_DISP_ST_ClkInitConfig_t *)pCfg;

    DISP_DBG(2314, DISP_DBG_LEVEL_HAL, ", ClkInit:%d\n", pstClkInitCfg->bEn);
    return enRet;
}

static void _HAL_DISP_IF_SetClkInit(void *pCtx, void *pCfg)
{
    HAL_DISP_ST_ClkInitConfig_t *pstClkInitCfg = (HAL_DISP_ST_ClkInitConfig_t *)pCfg;

    HAL_DISP_CLK_Init(pstClkInitCfg->bEn);
}

static HAL_DISP_ST_QueryRet_e _HAL_DISP_IF_GetInfoCmdqInf(void *pCtx, void *pCfg)
{
    HAL_DISP_ST_QueryRet_e enRet = E_HAL_DISP_ST_QUERY_RET_OK;
    HAL_DISP_ST_CmdqInfConfig_t *pstCmdqInfCfg = (HAL_DISP_ST_CmdqInfConfig_t *)pCfg;

    DISP_DBG(2337, DISP_DBG_LEVEL_HAL, ", DevId:%d, CmdqInf:%px\n", pstCmdqInfCfg->u32DevId, pstCmdqInfCfg->pCmdqInf);
    return enRet;
}

static void _HAL_DISP_IF_SetCmdqInf(void *pCtx, void *pCfg)
{
    HAL_DISP_ST_CmdqInfConfig_t *pstCmdqInfCfg = (HAL_DISP_ST_CmdqInfConfig_t *)pCfg;

    if (pstCmdqInfCfg->pCmdqInf)
    {
        HAL_DISP_UTILITY_SetCmdqInf(pstCmdqInfCfg->pCmdqInf, pstCmdqInfCfg->u32DevId);
    }
}

static HAL_DISP_ST_QueryRet_e _HAL_DISP_IF_GetInfoInterCfgSet(void *pCtx, void *pCfg)
{
    HAL_DISP_ST_QueryRet_e enRet = E_HAL_DISP_ST_QUERY_RET_OK;
    MI_DISP_IMPL_MhalDeviceConfig_t *pstInterCfg = (MI_DISP_IMPL_MhalDeviceConfig_t *)pCfg;
    DRV_DISP_CTX_Config_t *pstDispCtx = (DRV_DISP_CTX_Config_t *)pCtx;
    MI_U32 u32Dev = pstDispCtx->u32ContainIdx;

    if (u32Dev >= HAL_DISP_DEVICE_MAX)
    {
        DISP_ERR(__LINE__, ", DevId is not support(%d)\n", u32Dev);
        return E_HAL_DISP_ST_QUERY_RET_CFGERR;
    }
    if (pstDispCtx->pstCtxContain && pstDispCtx->pstCtxContain->bDevContainUsed[pstDispCtx->u32ContainIdx])
    {
        u32Dev = HAL_DISP_GetDeviceId(pstDispCtx, 0);
    }
    if (pstInterCfg->eType & E_MI_DISP_DEV_CFG_BOOTLOGO)
    {
        g_stInterCfg[u32Dev].bBootlogoEn = pstInterCfg->bBootlogoEn;
        DISP_DBG(2377, DISP_DBG_LEVEL_HAL, ", DevId:%d BootLogo En:%d\n", u32Dev, g_stInterCfg[u32Dev].bBootlogoEn);
    }
    if (pstInterCfg->eType & E_MI_DISP_DEV_CFG_CSC_EN)
    {
        g_stInterCfg[u32Dev].bCscEn = pstInterCfg->bCscEn;
        pstInterCfg->u8CscMd = pstInterCfg->bCscEn ? g_stInterCfg[u32Dev].u8CscMd : E_HAL_DISP_COLOR_YUV_2_RGB_MATRIX_BYPASS;
        DISP_DBG(2385, DISP_DBG_LEVEL_HAL, ", DevId:%d, ColorCscEn:%hhd\n", u32Dev, pstInterCfg->bCscEn);
    }
    if (pstInterCfg->eType & E_MI_DISP_DEV_CFG_COLORID)
    {
        if (pstInterCfg->u8ColorId < 1)
        {
            g_stInterCfg[u32Dev].u8ColorId = pstInterCfg->u8ColorId;
            DISP_DBG(2394, DISP_DBG_LEVEL_HAL, ", DevId:%d, ColorID:%d\n", u32Dev, g_stInterCfg[u32Dev].u8ColorId);
        }
        else
        {
            enRet = E_HAL_DISP_ST_QUERY_RET_CFGERR;
            DISP_ERR(2400, ", Not Support Color ID_%d\n", pstInterCfg->u8ColorId);
        }
    }
    if (pstInterCfg->eType & E_MI_DISP_DEV_CFG_GOPBLENDID)
    {
        enRet = E_HAL_DISP_ST_QUERY_RET_CFGERR;
        DISP_ERR(2407, ", Not Support GOP Blend ID\n");
    }
    if (pstInterCfg->eType & E_MI_DISP_DEV_CFG_DISP_PAT)
    {
        g_stInterCfg[u32Dev].bDispPat = pstInterCfg->bDispPat;
        g_stInterCfg[u32Dev].u8PatMd = pstInterCfg->u8PatMd;
        g_stInterCfg[u32Dev].bMute = pstInterCfg->bMute;
        pstInterCfg->bCscEn = pstInterCfg->bDispPat ? 0 : g_stInterCfg[u32Dev].bCscEn;
        DISP_DBG(2416, DISP_DBG_LEVEL_HAL, ", DevId:%d, bDispTestCb:%hhu bDispGray:%hhu bFrameColor:%hhu\n", u32Dev,
                 g_stInterCfg[u32Dev].bDispPat, pstInterCfg->u8PatMd, pstInterCfg->bMute);
    }
    if (pstInterCfg->eType & E_MI_DISP_DEV_CFG_RST_MOP)
    {
        g_stInterCfg[u32Dev].bRstMop = pstInterCfg->bRstMop;
        DISP_DBG(2424, DISP_DBG_LEVEL_HAL, ", DevId:%d, bRstMop:%d\n", u32Dev, g_stInterCfg[u32Dev].bRstMop);
    }
    if (pstInterCfg->eType & E_MI_DISP_DEV_CFG_RST_DISP)
    {
        g_stInterCfg[u32Dev].bRstDisp = pstInterCfg->bRstDisp;
        DISP_DBG(2431, DISP_DBG_LEVEL_HAL, ", DevId:%d, bRstDisp:%d\n", u32Dev, g_stInterCfg[u32Dev].bRstDisp);
    }
    if (pstInterCfg->eType & E_MI_DISP_DEV_CFG_RST_DAC)
    {
        enRet = E_HAL_DISP_ST_QUERY_RET_NOTSUPPORT;
        DISP_ERR(2438, ", DevId:%d, bRstDac:%d\n", u32Dev, g_stInterCfg[u32Dev].bRstDac);
    }
    if (pstInterCfg->eType & E_MI_DISP_DEV_CFG_RST_HDMITX)
    {
        g_stInterCfg[u32Dev].bRstHdmitx = pstInterCfg->bRstHdmitx;
        DISP_DBG(2444, DISP_DBG_LEVEL_HAL, ", DevId:%d, bRstHdmitx:%d\n", u32Dev, g_stInterCfg[u32Dev].bRstHdmitx);
    }
    if (pstInterCfg->eType & E_MI_DISP_DEV_CFG_RST_LCD)
    {
        g_stInterCfg[u32Dev].bRstLcd = pstInterCfg->bRstLcd;
        DISP_DBG(2451, DISP_DBG_LEVEL_HAL, ", DevId:%d, bRstLcd:%d\n", u32Dev, g_stInterCfg[u32Dev].bRstLcd);
    }
    if (pstInterCfg->eType & E_MI_DISP_DEV_CFG_RST_DACAFF)
    {
        enRet = E_HAL_DISP_ST_QUERY_RET_NOTSUPPORT;
        DISP_ERR(2457, ", DevId:%d, bRstDacAff:%d\n", u32Dev, g_stInterCfg[u32Dev].bRstDacAff);
    }
    if (pstInterCfg->eType & E_MI_DISP_DEV_CFG_RST_DACSYN)
    {
        enRet = E_HAL_DISP_ST_QUERY_RET_NOTSUPPORT;
        DISP_ERR(2463, ", DevId:%d, bRstDacSyn:%d\n", u32Dev, g_stInterCfg[u32Dev].bRstDacSyn);
    }
    if (pstInterCfg->eType & E_MI_DISP_DEV_CFG_RST_FPLL)
    {
        g_stInterCfg[u32Dev].bRstFpll = pstInterCfg->bRstFpll;
        DISP_DBG(2469, DISP_DBG_LEVEL_HAL, ", DevId:%d, bRstFpll:%d\n", u32Dev, g_stInterCfg[u32Dev].bRstFpll);
    }
    if (pstInterCfg->eType & E_MI_DISP_DEV_CFG_MOP_Y_THRD)
    {
        g_stInterCfg[u32Dev].u8MopYThrd = pstInterCfg->u8MopYThrd;
        DISP_DBG(2476, DISP_DBG_LEVEL_HAL, ", DevId:%d, MopYThrd:%x\n", u32Dev, g_stInterCfg[u32Dev].u8MopYThrd);
    }
    if (pstInterCfg->eType & E_MI_DISP_DEV_CFG_MOP_C_THRD)
    {
        g_stInterCfg[u32Dev].u8MopCThrd = pstInterCfg->u8MopCThrd;
        DISP_DBG(2483, DISP_DBG_LEVEL_HAL, ", DevId:%d, MopCThrd:%x\n", u32Dev, g_stInterCfg[u32Dev].u8MopCThrd);
    }
    if (enRet == E_HAL_DISP_ST_QUERY_RET_OK)
    {
        g_stInterCfg[u32Dev].eType |= pstInterCfg->eType;
    }
    return enRet;
}

static void _HAL_DISP_IF_SetInterCfgSet(void *pCtx, void *pCfg)
{
    MI_DISP_IMPL_MhalDeviceConfig_t *pstInterCfg = (MI_DISP_IMPL_MhalDeviceConfig_t *)pCfg;
    DRV_DISP_CTX_Config_t *pstDispCtx = (DRV_DISP_CTX_Config_t *)pCtx;
    HAL_DISP_UTILITY_CmdqContext_t *pstCmdqCtx = NULL;
    MI_U32 u32Dev = pstDispCtx->u32ContainIdx;

    if (pstDispCtx->pstCtxContain && pstDispCtx->pstCtxContain->bDevContainUsed[pstDispCtx->u32ContainIdx])
    {
        u32Dev = HAL_DISP_GetDeviceId(pstDispCtx, 0);
        HAL_DISP_GetCmdqByCtx(pstDispCtx, (void **)&pstCmdqCtx);
    }
    DISP_DBG(2514, DISP_DBG_LEVEL_HAL, ", Dev:%d, eType:%x\n", u32Dev, pstInterCfg->eType);
    if (pstInterCfg->eType & E_MI_DISP_DEV_CFG_DISP_PAT)
    {
        HAL_DISP_SetInterCfgDispTestCb(pstInterCfg->bDispPat, pstInterCfg->u8PatMd, pCtx);
        HAL_DISP_SetFrameColorForce(0, pCtx);
        if (pstCmdqCtx)
        {
            HAL_DISP_UTILITY_W2BYTEMSKDirectCmdqWrite(pstCmdqCtx);
            HAL_DISP_UTILITY_KickoffCmdq(pstCmdqCtx);
        }
    }
    if (pstInterCfg->eType & E_MI_DISP_DEV_CFG_CSC_EN)
    {
        HAL_DISP_COLOR_SetColorMatrixEn(g_stInterCfg[u32Dev].u8ColorId, pstInterCfg->bCscEn, u32Dev, pCtx);
        HAL_DISP_COLOR_SetColorMatrixMd(g_stInterCfg[u32Dev].u8ColorId, pstInterCfg->u8CscMd, u32Dev, pCtx);
        _HAL_DISP_IF_SetInterfaceCsc(pCtx, u32Dev,
                                     pstInterCfg->u8CscMd == E_HAL_DISP_COLOR_YUV_2_RGB_MATRIX_BYPASS ? E_MI_DISP_CSC_MATRIX_BYPASS
                                     : pstInterCfg->u8CscMd == E_HAL_DISP_COLOR_YUV_2_RGB_MATRIX_SDTV ? E_MI_DISP_CSC_MATRIX_BT601_TO_RGB_PC
                                     : pstInterCfg->u8CscMd == E_HAL_DISP_COLOR_YUV_2_RGB_MATRIX_HDTV ? E_MI_DISP_CSC_MATRIX_BT709_TO_RGB_PC
                                     : pstInterCfg->u8CscMd == E_HAL_DISP_COLOR_YUV_2_RGB_MATRIX_USER ? E_MI_DISP_CSC_MATRIX_USER
                                                                                                    : E_MI_DISP_CSC_MATRIX_NUM);
    }
    if (pstInterCfg->eType & E_MI_DISP_DEV_CFG_RST_DISP)
    {
        HAL_DISP_SetSwReset(pstInterCfg->bRstDisp, NULL, u32Dev);
    }
    if (pstInterCfg->eType & E_MI_DISP_DEV_CFG_RST_LCD)
    {
        HAL_DISP_SetInterCfgRstLcd(pstInterCfg->bRstLcd);
    }
}

static HAL_DISP_ST_QueryRet_e _HAL_DISP_IF_GetInfoInterCfgGet(void *pCtx, void *pCfg)
{
    DRV_DISP_CTX_Config_t *pstDispCtxCfg = (DRV_DISP_CTX_Config_t *)pCtx;
    MI_DISP_IMPL_MhalDeviceConfig_t *pstInterCfg = (MI_DISP_IMPL_MhalDeviceConfig_t *)pCfg;
    HAL_DISP_ST_QueryRet_e enRet = E_HAL_DISP_ST_QUERY_RET_OK;

    if (pstDispCtxCfg->u32ContainIdx >= HAL_DISP_DEVICE_MAX)
    {
        enRet = E_HAL_DISP_ST_QUERY_RET_CFGERR;
        DISP_ERR(2577, ", DevId is not support(%d)\n", pstDispCtxCfg->u32ContainIdx);
    }
    else
    {
        CamOsMemcpy(pstInterCfg, &g_stInterCfg[pstDispCtxCfg->u32ContainIdx], sizeof(MI_DISP_IMPL_MhalDeviceConfig_t));
    }
    DISP_DBG(2584, DISP_DBG_LEVEL_HAL, ", DevId:%d, Type:%x, BootLogo:%d, ColorID:%d, DispTestCb:%d, DispGray:%d, FrameColor:%d\n",
             pstDispCtxCfg->u32ContainIdx, pstInterCfg->eType, pstInterCfg->bBootlogoEn, pstInterCfg->u8ColorId, pstInterCfg->bDispPat,
             pstInterCfg->u8PatMd, pstInterCfg->bMute);
    return enRet;
}

static void _HAL_DISP_IF_SetInterCfgGet(void *pCtx, void *pCfg)
{
}

static HAL_DISP_ST_QueryRet_e _HAL_DISP_IF_GetInfoDeviceParamGet(void *pCtx, void *pCfg)
{
    HAL_DISP_ST_QueryRet_e enRet = E_HAL_DISP_ST_QUERY_RET_OK;
    DRV_DISP_CTX_Config_t *pstDispCtxCfg = (DRV_DISP_CTX_Config_t *)pCtx;
    DRV_DISP_CTX_DeviceContain_t *pstDeviceContain;
    HAL_DISP_ST_DeviceParam_t *pstDevParm = (HAL_DISP_ST_DeviceParam_t *)pCfg;

    pstDeviceContain = pstDispCtxCfg->pstCtxContain->pstDevContain[pstDispCtxCfg->u32ContainIdx];
    CamOsMemcpy(pstDevParm, &pstDeviceContain->stDeviceParam, sizeof(HAL_DISP_ST_DeviceParam_t));
    DISP_DBG(2606, DISP_DBG_LEVEL_HAL, ", Matrix:%s, Luma:%d, Contrast:%d, Hue:%d, Sat:%d, Gain:%d Sharp:%d\n",
             PARSING_CSC_MATRIX(pstDevParm->stCsc.eCscMatrix), pstDevParm->stCsc.u32Luma, pstDevParm->stCsc.u32Contrast,
             pstDevParm->stCsc.u32Hue, pstDevParm->stCsc.u32Saturation, pstDevParm->u32Gain, pstDevParm->u32Sharpness);
    return enRet;
}

static void _HAL_DISP_IF_SetDeviceParamGet(void *pCtx, void *pCfg)
{
}

static HAL_DISP_ST_QueryRet_e _HAL_DISP_IF_GetInfoDeviceCapabilityGet(void *pCtx, void *pCfg)
{
    HAL_DISP_ST_QueryRet_e enRet = E_HAL_DISP_ST_QUERY_RET_OK;
    HAL_DISP_ST_DeviceCapabilityConfig_t *pstDevCapCfg = (HAL_DISP_ST_DeviceCapabilityConfig_t *)pCfg;

    if (pstDevCapCfg->u32DevId < HAL_DISP_DEVICE_MAX)
    {
        pstDevCapCfg->stDevCapCfg.ePqType = E_MI_DISP_DEV_PQ_MACE;
        pstDevCapCfg->stDevCapCfg.u32VideoLayerHwCnt = HAL_DISP_VIDLAYER_MAX;
        pstDevCapCfg->stDevCapCfg.bWdmaSupport = 0;
        pstDevCapCfg->stDevCapCfg.u32VideoLayerStartOffset = 0;
        DISP_DBG(2642, DISP_DBG_LEVEL_HAL, ", DevId:%d, Pq:%s, WdmaSupport:%d, VideLayerCnt:%x\n", pstDevCapCfg->u32DevId,
                 PARSING_PQ_TYPE(pstDevCapCfg->stDevCapCfg.ePqType), pstDevCapCfg->stDevCapCfg.bWdmaSupport,
                 pstDevCapCfg->stDevCapCfg.u32VideoLayerHwCnt);
    }
    else
    {
        enRet = E_HAL_DISP_ST_QUERY_RET_CFGERR;
        DISP_ERR(2649, ", DevId is not support(%d)\n", pstDevCapCfg->u32DevId);
    }
    return enRet;
}

static void _HAL_DISP_IF_SetDeviceCapabilityGet(void *pCtx, void *pCfg)
{
}

static HAL_DISP_ST_QueryRet_e _HAL_DISP_IF_GetInfoVidLayerCapabilityGet(void *pCtx, void *pCfg)
{
    HAL_DISP_ST_QueryRet_e enRet = E_HAL_DISP_ST_QUERY_RET_OK;
    HAL_DISP_ST_VideoLayerCapabilityConfig_t *pstVidLayerCapCfg = (HAL_DISP_ST_VideoLayerCapabilityConfig_t *)pCfg;

    if (pstVidLayerCapCfg->eVidLayerType == E_MI_DISP_VIDEOLAYER_SINGLEWIN)
    {
        pstVidLayerCapCfg->stVidLayerCapCfg.bRotateSupport = 0;
        pstVidLayerCapCfg->stVidLayerCapCfg.bCompressFmtSupport = 0;
        pstVidLayerCapCfg->stVidLayerCapCfg.u32InputPortHwCnt = HAL_DISP_INPUTPORT_MAX;
        pstVidLayerCapCfg->stVidLayerCapCfg.u32InputPortPitchAlignment = 16;
        pstVidLayerCapCfg->stVidLayerCapCfg.u32RotateHeightAlighment = 32;
        pstVidLayerCapCfg->stVidLayerCapCfg.u32LayerTypeHwCnt = 1;
    }
    else if (pstVidLayerCapCfg->eVidLayerType > E_MI_DISP_VIDEOLAYER_LOWLATENCY)
    {
        enRet = E_HAL_DISP_ST_QUERY_RET_CFGERR;
        DISP_ERR(2680, ", UnSupport VidLayerType:%x \n", pstVidLayerCapCfg->eVidLayerType);
    }
    if (enRet == E_HAL_DISP_ST_QUERY_RET_OK)
    {
        DISP_DBG(2685, DISP_DBG_LEVEL_HAL,
                 ", VidLayerType:%x, Rotate:%d, InputPorHwCnt:%d, LayerTypeHwCnt:%d, PitchAlight:%d, RotateHeightAlign:%d\n",
                 pstVidLayerCapCfg->eVidLayerType, pstVidLayerCapCfg->stVidLayerCapCfg.bRotateSupport,
                 pstVidLayerCapCfg->stVidLayerCapCfg.u32InputPortHwCnt, pstVidLayerCapCfg->stVidLayerCapCfg.u32LayerTypeHwCnt,
                 pstVidLayerCapCfg->stVidLayerCapCfg.u32InputPortPitchAlignment, pstVidLayerCapCfg->stVidLayerCapCfg.u32RotateHeightAlighment);
    }
    return enRet;
}

static void _HAL_DISP_IF_SetVidLayerCapabilityGet(void *pCtx, void *pCfg)
{
}

static HAL_DISP_ST_QueryRet_e _HAL_DISP_IF_GetInfoDeviceInterfaceCapabilityGet(void *pCtx, void *pCfg)
{
    HAL_DISP_ST_QueryRet_e enRet = E_HAL_DISP_ST_QUERY_RET_OK;
    HAL_DISP_ST_InterfaceCapabilityConfig_t *pstInterfaceCapCfg = (HAL_DISP_ST_InterfaceCapabilityConfig_t *)pCfg;

    if (pstInterfaceCapCfg->u32Interface & HAL_DISP_INTF_NOT_SUPPORT)
    {
        pstInterfaceCapCfg->stInterfaceCapCfg.u32HwCount = 0;
        CamOsMemset(pstInterfaceCapCfg->stInterfaceCapCfg.bSupportTiming, 0, sizeof(pstInterfaceCapCfg->stInterfaceCapCfg.bSupportTiming));
    }
    else
    {
        pstInterfaceCapCfg->stInterfaceCapCfg.u32HwCount = 1;
        CamOsMemset(pstInterfaceCapCfg->stInterfaceCapCfg.bSupportTiming, 0, sizeof(pstInterfaceCapCfg->stInterfaceCapCfg.bSupportTiming));
        pstInterfaceCapCfg->stInterfaceCapCfg.bSupportTiming[E_MI_DISP_OUTPUT_USER] = 1;
    }
    return enRet;
}

static void _HAL_DISP_IF_SetDeviceInterfaceCapabilityGet(void *pCtx, void *pCfg)
{
}

static HAL_DISP_ST_QueryRet_e _HAL_DISP_IF_GetInfoDmaCapabilityGet(void *pCtx, void *pCfg)
{
    HAL_DISP_ST_QueryRet_e enRet = E_HAL_DISP_ST_QUERY_RET_OK;

    return enRet;
}

static void _HAL_DISP_IF_SetDmaCapabilityGet(void *pCtx, void *pCfg)
{
}

static HAL_DISP_ST_QueryRet_e _HAL_DISP_IF_GetInfoPnlUnifiedParamSet(void *pCtx, void *pCfg)
{
    HAL_DISP_ST_QueryRet_e enRet = E_HAL_DISP_ST_QUERY_RET_OK;
    DRV_DISP_CTX_Config_t *pstDispCtxCfg = (DRV_DISP_CTX_Config_t *)pCtx;
    MI_DISP_IMPL_MhalPnlUnifiedParamConfig_t *pstPnlUdParamCfg = (MI_DISP_IMPL_MhalPnlUnifiedParamConfig_t *)pCfg;
    DRV_DISP_CTX_DeviceContain_t *pstDevContain;

    pstDevContain = pstDispCtxCfg->pstCtxContain->pstDevContain[pstDispCtxCfg->u32ContainIdx];
    if (pstDevContain->u32Interface == MHAL_DISP_INTF_TTL || pstDevContain->u32Interface == MHAL_DISP_INTF_BT656
        || pstDevContain->u32Interface == MHAL_DISP_INTF_SRGB || pstDevContain->u32Interface == MHAL_DISP_INTF_BT1120)
    {
        CamOsMemcpy(&pstDevContain->stPnlUdParamCfg, pstPnlUdParamCfg, sizeof(MI_DISP_IMPL_MhalPnlUnifiedParamConfig_t));
    }
    else
    {
        DISP_ERR(2758, ", Not support LinkType: %s\n", PARSING_INTERFACE_TYPE(pstDevContain->u32Interface));
        enRet = E_HAL_DISP_ST_QUERY_RET_CFGERR;
    }
    return enRet;
}

static void _HAL_DISP_IF_SetPnlUnifiedParamSet(void *pCtx, void *pCfg)
{
    DRV_DISP_CTX_Config_t *pstDispCtxCfg = (DRV_DISP_CTX_Config_t *)pCtx;
    MI_DISP_IMPL_MhalPnlUnifiedParamConfig_t *pstUfdParamCfg = (MI_DISP_IMPL_MhalPnlUnifiedParamConfig_t *)pCfg;
    DRV_DISP_CTX_DeviceContain_t *pstDevContain;

    pstDevContain = pstDispCtxCfg->pstCtxContain->pstDevContain[pstDispCtxCfg->u32ContainIdx];
    if (pstDevContain->stDevChangeTimingCfg.u8bTimegenChange)
    {
        HAL_DISP_OUTPATH_LcdSetUnifiedPrototypeConfig(pstDispCtxCfg);
        if (pstUfdParamCfg->u8TgnTimingFlag)
        {
            HAL_DISP_OUTPATH_LcdSetUnifiedTimeGenConfig(pstDispCtxCfg);
            HAL_DISP_OUTPATH_OpSetUnifiedLpllConfig(pstDispCtxCfg);
        }
        if (pstUfdParamCfg->u8TgnPolarityFlag)
        {
            HAL_DISP_OUTPATH_LcdSetUnifiedPolarityConfig(pstDispCtxCfg);
        }
        if (pstUfdParamCfg->u8TgnRgbSwapFlag)
        {
            HAL_DISP_OUTPATH_LcdSetUnifiedSwapChnConfig(pstDispCtxCfg);
        }
        if (pstUfdParamCfg->u8RgbDeltaMdFlag)
        {
            HAL_DISP_OUTPATH_LcdSetUnifiedRgbDeltaMode(pstDispCtxCfg);
        }
        pstDevContain->stDevChangeTimingCfg.u8bTimegenChange = 0;
        g_stInterCfg[pstDispCtxCfg->u32ContainIdx].bBootlogoEn = 0;
    }
    pstDevContain->stDevChangeTimingCfg.u8bBootInit = 0;
    if (pstUfdParamCfg->u8TgnSscFlag)
    {
        HAL_DISP_OUTPATH_LpllSetSscConfigEx(&pstUfdParamCfg->stTgnSscInfo);
    }
    else
    {
        HAL_DISP_OUTPATH_LpllSetSscEn(0);
    }
    if (pstUfdParamCfg->u8PadDrvngFlag)
    {
        if (pstUfdParamCfg->u8PadDrvngPadMdFlag)
        {
            HAL_DISP_OUTPATH_SetPadDrivingLvl(pstUfdParamCfg->stPadDrvngInfo.u32PadMode, pstUfdParamCfg->stPadDrvngInfo.u8PadDrvngLvl);
        }
        else
        {
            MI_U32 u32PadMode;

            if (DRV_DISP_OS_PadMuxGetMode(pstDevContain->u32Interface, &u32PadMode))
            {
                HAL_DISP_OUTPATH_SetPadDrivingLvl(u32PadMode, pstUfdParamCfg->stPadDrvngInfo.u8PadDrvngLvl);
            }
        }
    }
}

static HAL_DISP_ST_QueryRet_e _HAL_DISP_IF_GetInfoPnlUnifiedParamGet(void *pCtx, void *pCfg)
{
    HAL_DISP_ST_QueryRet_e enRet = E_HAL_DISP_ST_QUERY_RET_OK;
    DRV_DISP_CTX_Config_t *pstDispCtxCfg = (DRV_DISP_CTX_Config_t *)pCtx;
    MI_DISP_IMPL_MhalPnlUnifiedParamConfig_t *pstPnlUdParamCfg = (MI_DISP_IMPL_MhalPnlUnifiedParamConfig_t *)pCfg;
    DRV_DISP_CTX_DeviceContain_t *pstDevContain;

    pstDevContain = pstDispCtxCfg->pstCtxContain->pstDevContain[pstDispCtxCfg->u32ContainIdx];
    if (pstDevContain->u32Interface == MHAL_DISP_INTF_TTL || pstDevContain->u32Interface == MHAL_DISP_INTF_BT656
        || pstDevContain->u32Interface == MHAL_DISP_INTF_SRGB || pstDevContain->u32Interface == MHAL_DISP_INTF_BT1120)
    {
        CamOsMemcpy(pstPnlUdParamCfg, &pstDevContain->stPnlUdParamCfg, sizeof(MI_DISP_IMPL_MhalPnlUnifiedParamConfig_t));
    }
    else
    {
        DISP_ERR(2858, ", Not support LinkType: %s\n", PARSING_INTERFACE_TYPE(pstDevContain->u32Interface));
        enRet = E_HAL_DISP_ST_QUERY_RET_CFGERR;
    }
    return enRet;
}

static void _HAL_DISP_IF_SetPnlUnifiedParamGet(void *pCtx, void *pCfg)
{
}

static HAL_DISP_ST_QueryRet_e _HAL_DISP_IF_GetFpllLockStatusGet(void *pCtx, void *pCfg)
{
    HAL_DISP_ST_QueryRet_e enRet = E_HAL_DISP_ST_QUERY_RET_OK;
    MI_U8 *pu8LockStatus = (MI_U8 *)pCfg;

    HAL_DISP_OUTPATH_GetFrameSyncStatus(pu8LockStatus);
    return enRet;
}

static void _HAL_DISP_IF_SetFpllLockStatusGet(void *pCtx, void *pCfg)
{
}

static HAL_DISP_ST_QueryRet_e _HAL_DISP_IF_GetInfoPnlPowerConfig(void *pCtx, void *pCfg)
{
    HAL_DISP_ST_QueryRet_e enRet = E_HAL_DISP_ST_QUERY_RET_NOTSUPPORT;
    DRV_DISP_CTX_Config_t *pstDispCtxCfg = (DRV_DISP_CTX_Config_t *)pCtx;
    DRV_DISP_CTX_DeviceContain_t *pstDevContain;

    pstDevContain = pstDispCtxCfg->pstCtxContain->pstDevContain[pstDispCtxCfg->u32ContainIdx];
    DISP_ERR(2897, ", Not support LinkType: %s\n", PARSING_INTERFACE_TYPE(pstDevContain->u32Interface));
    return enRet;
}

static void _HAL_DISP_IF_SetPnlPowerConfig(void *pCtx, void *pCfg)
{
}

static HAL_DISP_ST_QueryRet_e _HAL_DISP_IF_GetInfoSuspend(void *pCtx, void *pCfg)
{
    HAL_DISP_ST_QueryRet_e enRet = E_HAL_DISP_ST_QUERY_RET_OK;

    return enRet;
}

static void _HAL_DISP_IF_SetSuspend(void *pCtx, void *pCfg)
{
    HAL_DISP_ST_StrConfig_t *pstStr = (HAL_DISP_ST_StrConfig_t *)pCfg;
    DRV_DISP_CTX_Config_t *pstDispCtxCfg = (DRV_DISP_CTX_Config_t *)pCtx;
    DRV_DISP_CTX_DeviceContain_t *pstDeviceContain;
    MI_DISP_IMPL_MhalRegAccessType_e enRegType;
    MI_U32 u32ConId;
    MI_U32 u32UtilityId = 0;
    MI_U8 u8bEn = 0;

    for (u32ConId = 0; u32ConId < HAL_DISP_DEVICE_MAX; u32ConId++)
    {
        pstDispCtxCfg->enCtxType = E_DRV_DISP_CTX_TYPE_DEVICE;
        pstDispCtxCfg->u32ContainIdx = u32ConId;
        DISP_DBG(2938, DISP_DBG_LEVEL_IO, ",   STRId:%d En:%d\n", u32ConId, pstDispCtxCfg->pstCtxContain->bDevContainUsed[u32ConId]);
        if (pstDispCtxCfg->pstCtxContain->bDevContainUsed[u32ConId])
        {
            pstDeviceContain = pstDispCtxCfg->pstCtxContain->pstDevContain[u32ConId];
            if (HAL_DISP_GetUtilityIdByDevId(pstDeviceContain->u32DevId, &u32UtilityId))
            {
                enRegType = pstStr->enPreSuspendType == E_MI_DISP_PRESUSPEND_REPENT ? E_MI_DISP_REG_ACCESS_CMDQ : E_MI_DISP_REG_ACCESS_CPU;
                HAL_DISP_UTILITY_SetRegAccessMode(u32UtilityId, E_MI_DISP_REG_ACCESS_CPU);
                if (pstDeviceContain->bEnable)
                {
                    if (pstStr->enPreSuspendType == E_MI_DISP_PRESUSPEND_GOING)
                    {
                        _HAL_DISP_IF_EnsureCmdqIdle(pstDispCtxCfg, pstDeviceContain->u32DevId, E_MI_DISP_REG_ACCESS_CPU);
                    }
                    u8bEn = pstStr->enPreSuspendType == E_MI_DISP_PRESUSPEND_REPENT ? 1 : 0;
                    g_pDispCbTbl[E_HAL_DISP_ST_QUERY_DEVICE_ENABLE].pSetFunc(pstDispCtxCfg, &u8bEn);
                }
                g_pDispCbTbl[E_HAL_DISP_ST_QUERY_DEVICE_DEINIT].pSetFunc(pstDispCtxCfg, NULL);
                HAL_DISP_UTILITY_SetRegAccessMode(u32UtilityId, enRegType);
            }
            else
            {
                DISP_ERR(2966, ", GetCmdqIdByDevId Fail\n");
            }
        }
    }
}

static HAL_DISP_ST_QueryRet_e _HAL_DISP_IF_GetInfoResume(void *pCtx, void *pCfg)
{
    HAL_DISP_ST_QueryRet_e enRet = E_HAL_DISP_ST_QUERY_RET_OK;

    return enRet;
}

static void _HAL_DISP_IF_SetResume(void *pCtx, void *pCfg)
{
    DRV_DISP_CTX_Config_t *pstDispCtxCfg = (DRV_DISP_CTX_Config_t *)pCtx;
    DRV_DISP_CTX_DeviceContain_t *pstDeviceContain;
    MI_U32 u32ConId;
    MI_U32 u32UtilityId = 0;

    _HAL_DISP_IF_DeviceResume(pstDispCtxCfg);
    _HAL_DISP_IF_VidLayerResume(pstDispCtxCfg, NULL);
    _HAL_DISP_IF_InportResume(pstDispCtxCfg, NULL);
    for (u32ConId = 0; u32ConId < HAL_DISP_DEVICE_MAX; u32ConId++)
    {
        pstDispCtxCfg->enCtxType = E_DRV_DISP_CTX_TYPE_DEVICE;
        pstDispCtxCfg->u32ContainIdx = u32ConId;
        if (pstDispCtxCfg->pstCtxContain->bDevContainUsed[u32ConId])
        {
            pstDeviceContain = pstDispCtxCfg->pstCtxContain->pstDevContain[u32ConId];
            if (HAL_DISP_GetUtilityIdByDevId(pstDeviceContain->u32DevId, &u32UtilityId))
            {
                HAL_DISP_UTILITY_SetRegAccessMode(u32UtilityId, E_MI_DISP_REG_ACCESS_CMDQ);
            }
            else
            {
                DISP_ERR(3009, ", GetCmdqIdByDevId Fail\n");
            }
        }
    }
}

static MI_U8 _HAL_DISP_IF_GetCallBack(DRV_DISP_CTX_Config_t *pstDispCfg, HAL_DISP_ST_QueryConfig_t *pstQueryCfg)
{
    if (g_pDispCbTbl[pstQueryCfg->stInCfg.enQueryType].u16CfgSize != pstQueryCfg->stInCfg.u32CfgSize)
    {
        pstQueryCfg->stOutCfg.enQueryRet = E_HAL_DISP_ST_QUERY_RET_CFGERR;
        DISP_ERR(3026, ", Query:%s, Size %d != %d\n", PARSING_QUERY_TYPE(pstQueryCfg->stInCfg.enQueryType), pstQueryCfg->stInCfg.u32CfgSize,
                 g_pDispCbTbl[pstQueryCfg->stInCfg.enQueryType].u16CfgSize);
        return 0;
    }
    pstQueryCfg->stOutCfg.pSetFunc = g_pDispCbTbl[pstQueryCfg->stInCfg.enQueryType].pSetFunc;
    if (pstQueryCfg->stOutCfg.pSetFunc == NULL)
    {
        pstQueryCfg->stOutCfg.enQueryRet = E_HAL_DISP_ST_QUERY_RET_NOTSUPPORT;
        DISP_ERR(3037, ", Query:%s, SetFunc Empty\n", PARSING_QUERY_TYPE(pstQueryCfg->stInCfg.enQueryType));
        return 0;
    }
    pstQueryCfg->stOutCfg.enQueryRet = g_pDispCbTbl[pstQueryCfg->stInCfg.enQueryType].pGetInfoFunc(pstDispCfg, pstQueryCfg->stInCfg.pInCfg);
    return 1;
}

MI_U8 HAL_DISP_IF_ParseFunc(MI_U8 *ps8FuncType, MI_DISP_IMPL_MhalDeviceConfig_t *pstCfg, MI_U8 val)
{
    MI_U8 u8Ret = 0;

    if (DRV_DISP_OS_StrCmp(ps8FuncType, (MI_U8 *)"bootlogo") == 0)
    {
        pstCfg->eType = E_MI_DISP_DEV_CFG_BOOTLOGO;
        pstCfg->bBootlogoEn = val;
    }
    else if (DRV_DISP_OS_StrCmp(ps8FuncType, (MI_U8 *)"colorid") == 0)
    {
        pstCfg->eType = E_MI_DISP_DEV_CFG_COLORID;
        pstCfg->u8ColorId = val;
    }
    else if (DRV_DISP_OS_StrCmp(ps8FuncType, (MI_U8 *)"gopblendid") == 0)
    {
        pstCfg->eType = E_MI_DISP_DEV_CFG_GOPBLENDID;
        pstCfg->u8GopBlendId = val;
    }
    else if (DRV_DISP_OS_StrCmp(ps8FuncType, (MI_U8 *)"disptestcb") == 0)
    {
        pstCfg->eType = E_MI_DISP_DEV_CFG_DISP_PAT;
        pstCfg->bDispPat = val == 1 || val == 2 ? 1 : 0;
        pstCfg->u8PatMd = val == 2 ? 1 : 0;
        pstCfg->bMute = val == 3 ? 1 : 0;
    }
    else if (DRV_DISP_OS_StrCmp(ps8FuncType, (MI_U8 *)"disppatctx") == 0)
    {
        pstCfg->eType = E_MI_DISP_DEV_CFG_DISP_PAT;
        pstCfg->bDispPat = val ? 1 : 0;
        pstCfg->u8PatMd = val == 1 ? 7 : val;
        pstCfg->bCtx = 1;
    }
    else if (DRV_DISP_OS_StrCmp(ps8FuncType, (MI_U8 *)"rstmop") == 0)
    {
        pstCfg->eType = E_MI_DISP_DEV_CFG_RST_MOP;
        pstCfg->bRstMop = val;
    }
    else if (DRV_DISP_OS_StrCmp(ps8FuncType, (MI_U8 *)"rstdisp") == 0)
    {
        pstCfg->eType = E_MI_DISP_DEV_CFG_RST_DISP;
        pstCfg->bRstDisp = val;
    }
    else if (DRV_DISP_OS_StrCmp(ps8FuncType, (MI_U8 *)"rstdac") == 0)
    {
        pstCfg->eType = E_MI_DISP_DEV_CFG_RST_DAC;
        pstCfg->bRstDac = val;
    }
    else if (DRV_DISP_OS_StrCmp(ps8FuncType, (MI_U8 *)"rsthdmitx") == 0)
    {
        pstCfg->eType = E_MI_DISP_DEV_CFG_RST_HDMITX;
        pstCfg->bRstHdmitx = val;
    }
    else if (DRV_DISP_OS_StrCmp(ps8FuncType, (MI_U8 *)"rstlcd") == 0)
    {
        pstCfg->eType = E_MI_DISP_DEV_CFG_RST_LCD;
        pstCfg->bRstLcd = val;
    }
    else if (DRV_DISP_OS_StrCmp(ps8FuncType, (MI_U8 *)"rstdacaff") == 0)
    {
        pstCfg->eType = E_MI_DISP_DEV_CFG_RST_DACAFF;
        pstCfg->bRstDacAff = val;
    }
    else if (DRV_DISP_OS_StrCmp(ps8FuncType, (MI_U8 *)"rstdacsyn") == 0)
    {
        pstCfg->eType = E_MI_DISP_DEV_CFG_RST_DACSYN;
        pstCfg->bRstDacSyn = val;
    }
    else if (DRV_DISP_OS_StrCmp(ps8FuncType, (MI_U8 *)"rstfpll") == 0)
    {
        pstCfg->eType = E_MI_DISP_DEV_CFG_RST_FPLL;
        pstCfg->bRstFpll = val;
    }
    else if (DRV_DISP_OS_StrCmp(ps8FuncType, (MI_U8 *)"rstdma") == 0)
    {
        pstCfg->eType = E_MI_DISP_DEV_CFG_NONE;
        u8Ret = 1;
    }
    else if (DRV_DISP_OS_StrCmp(ps8FuncType, (MI_U8 *)"crc16md") == 0)
    {
        pstCfg->eType = E_MI_DISP_DEV_CFG_NONE;
        u8Ret = 1;
    }
    else if (DRV_DISP_OS_StrCmp(ps8FuncType, (MI_U8 *)"cscen") == 0)
    {
        pstCfg->eType = E_MI_DISP_DEV_CFG_CSC_EN;
        pstCfg->bCscEn = val;
    }
    else if (DRV_DISP_OS_StrCmp(ps8FuncType, (MI_U8 *)"mopythrd") == 0)
    {
        pstCfg->eType = E_MI_DISP_DEV_CFG_MOP_Y_THRD;
        pstCfg->u8MopYThrd = val;
    }
    else if (DRV_DISP_OS_StrCmp(ps8FuncType, (MI_U8 *)"mopcthrd") == 0)
    {
        pstCfg->eType = E_MI_DISP_DEV_CFG_MOP_C_THRD;
        pstCfg->u8MopCThrd = val;
    }
    return u8Ret;
}

MI_U8 HAL_DISP_IF_Init(void)
{
    void *pNull;

    if (g_bDispHwIfInit == 0)
    {
        CamOsMemset(g_pDispCbTbl, 0, sizeof(g_pDispCbTbl));
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_DEVICE_INIT].pGetInfoFunc = _HAL_DISP_IF_GetInfoDeviceInit;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_DEVICE_INIT].pSetFunc = _HAL_DISP_IF_SetDeviceInit;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_DEVICE_INIT].u16CfgSize = 0;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_DEVICE_DEINIT].pGetInfoFunc = _HAL_DISP_IF_GetInfoDeviceDeInit;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_DEVICE_DEINIT].pSetFunc = _HAL_DISP_IF_SetDeviceDeInit;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_DEVICE_DEINIT].u16CfgSize = 0;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_DEVICE_ENABLE].pGetInfoFunc = _HAL_DISP_IF_GetInfoDeviceEnable;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_DEVICE_ENABLE].pSetFunc = _HAL_DISP_IF_SetDeviceEnable;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_DEVICE_ENABLE].u16CfgSize = sizeof(MI_U8);
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_DEVICE_ATTACH].pGetInfoFunc = _HAL_DISP_IF_GetInfoDeviceAttach;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_DEVICE_ATTACH].pSetFunc = _HAL_DISP_IF_SetDeviceAttach;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_DEVICE_ATTACH].u16CfgSize = sizeof(pNull);
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_DEVICE_DETACH].pGetInfoFunc = _HAL_DISP_IF_GetInfoDeviceDetach;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_DEVICE_DETACH].pSetFunc = _HAL_DISP_IF_SetDeviceDetach;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_DEVICE_DETACH].u16CfgSize = sizeof(pNull);
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_DEVICE_BACKGROUND_COLOR].pGetInfoFunc = _HAL_DISP_IF_GetInfoDeviceBackGroundColor;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_DEVICE_BACKGROUND_COLOR].pSetFunc = _HAL_DISP_IF_SetDeviceBackGroundColor;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_DEVICE_BACKGROUND_COLOR].u16CfgSize = sizeof(MI_U32);
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_DEVICE_INTERFACE].pGetInfoFunc = _HAL_DISP_IF_GetInfoDeviceInterface;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_DEVICE_INTERFACE].pSetFunc = _HAL_DISP_IF_SetDeviceInterface;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_DEVICE_INTERFACE].u16CfgSize = sizeof(MI_U32);
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_DEVICE_OUTPUTTIMING].pGetInfoFunc = _HAL_DISP_IF_GetInfoDeviceOutputTiming;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_DEVICE_OUTPUTTIMING].pSetFunc = _HAL_DISP_IF_SetDeviceOutputTiming;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_DEVICE_OUTPUTTIMING].u16CfgSize = sizeof(HAL_DISP_ST_DeviceTimingInfo_t);
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_DEVICE_PARAM].pGetInfoFunc = _HAL_DISP_IF_GetInfoDeviceParam;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_DEVICE_PARAM].pSetFunc = _HAL_DISP_IF_SetDeviceParam;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_DEVICE_PARAM].u16CfgSize = sizeof(HAL_DISP_ST_DeviceParam_t);
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_DEVICE_COLORTEMP].pGetInfoFunc = _HAL_DISP_IF_GetInfoDeviceColorTemp;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_DEVICE_COLORTEMP].pSetFunc = _HAL_DISP_IF_SetDeviceColorTemp;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_DEVICE_COLORTEMP].u16CfgSize = sizeof(MI_DISP_ColorTemperature_t);
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_DEVICE_TIME_ZONE].pGetInfoFunc = _HAL_DISP_IF_GetInfoDevicTimeZone;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_DEVICE_TIME_ZONE].pSetFunc = _HAL_DISP_IF_SetDeviceTimeZone;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_DEVICE_TIME_ZONE].u16CfgSize = sizeof(MI_U32);
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_DEVICE_TIME_ZONE_CFG].pGetInfoFunc = _HAL_DISP_IF_GetInfoDevicTimeZoneConfig;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_DEVICE_TIME_ZONE_CFG].pSetFunc = _HAL_DISP_IF_SetDeviceTimeZoneConfig;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_DEVICE_TIME_ZONE_CFG].u16CfgSize = sizeof(MI_DISP_IMPL_MhalTimeZoneConfig_t);
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_DEVICE_DISPLAY_INFO].pGetInfoFunc = _HAL_DISP_IF_GetInfoDevicDisplayInfo;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_DEVICE_DISPLAY_INFO].pSetFunc = _HAL_DISP_IF_SetDeviceDisplayInfo;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_DEVICE_DISPLAY_INFO].u16CfgSize = sizeof(MHAL_DISP_DisplayInfo_t);
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_VIDEOLAYER_INIT].pGetInfoFunc = _HAL_DISP_IF_GetInfoVidLayerInit;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_VIDEOLAYER_INIT].pSetFunc = _HAL_DISP_IF_SetVidLayerInit;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_VIDEOLAYER_INIT].u16CfgSize = 0;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_VIDEOLAYER_ENABLE].pGetInfoFunc = _HAL_DISP_IF_GetInfoVidLayerEnable;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_VIDEOLAYER_ENABLE].pSetFunc = _HAL_DISP_IF_SetVidLayerEnable;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_VIDEOLAYER_ENABLE].u16CfgSize = sizeof(MI_U8);
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_VIDEOLAYER_BIND].pGetInfoFunc = _HAL_DISP_IF_GetInfoVidLayerBind;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_VIDEOLAYER_BIND].pSetFunc = _HAL_DISP_IF_SetVidLayerBind;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_VIDEOLAYER_BIND].u16CfgSize = sizeof(pNull);
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_VIDEOLAYER_UNBIND].pGetInfoFunc = _HAL_DISP_IF_GetInfoVidLayerUnBind;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_VIDEOLAYER_UNBIND].pSetFunc = _HAL_DISP_IF_SetVidLayerUnBind;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_VIDEOLAYER_UNBIND].u16CfgSize = sizeof(pNull);
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_VIDEOLAYER_ATTR].pGetInfoFunc = _HAL_DISP_IF_GetInfoVidLayerAttr;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_VIDEOLAYER_ATTR].pSetFunc = _HAL_DISP_IF_SetVidLayerAttr;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_VIDEOLAYER_ATTR].u16CfgSize = sizeof(MI_DISP_VideoLayerAttr_t);
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_VIDEOLAYER_COMPRESS].pGetInfoFunc = _HAL_DISP_IF_GetInfoVidLayerCompress;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_VIDEOLAYER_COMPRESS].pSetFunc = _HAL_DISP_IF_SetVidLayerComporess;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_VIDEOLAYER_COMPRESS].u16CfgSize = sizeof(MI_U8);
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_VIDEOLAYER_PRIORITY].pGetInfoFunc = _HAL_DISP_IF_GetInfoVidLayerPriority;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_VIDEOLAYER_PRIORITY].pSetFunc = _HAL_DISP_IF_SetVidLayerPriority;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_VIDEOLAYER_PRIORITY].u16CfgSize = sizeof(MI_U32);
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_VIDEOLAYER_BUFFER_FIRE].pGetInfoFunc = _HAL_DISP_IF_GetInfoVidLayerBufferFire;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_VIDEOLAYER_BUFFER_FIRE].pSetFunc = _HAL_DISP_IF_SetVidLayerBufferFire;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_VIDEOLAYER_BUFFER_FIRE].u16CfgSize = 0;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_VIDEOLAYER_CHECK_FIRE].pGetInfoFunc = _HAL_DISP_IF_GetInfoVidLayerCheckFire;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_VIDEOLAYER_CHECK_FIRE].pSetFunc = _HAL_DISP_IF_SetVidLayerCheckFire;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_VIDEOLAYER_CHECK_FIRE].u16CfgSize = 0;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_INPUTPORT_INIT].pGetInfoFunc = _HAL_DISP_IF_GetInfoInputPortInit;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_INPUTPORT_INIT].pSetFunc = _HAL_DISP_IF_SetInputPortInit;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_INPUTPORT_INIT].u16CfgSize = 0;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_INPUTPORT_ENABLE].pGetInfoFunc = _HAL_DISP_IF_GetInfoInputPortEnable;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_INPUTPORT_ENABLE].pSetFunc = _HAL_DISP_IF_SetInputPortEnable;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_INPUTPORT_ENABLE].u16CfgSize = sizeof(MI_U8);
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_INPUTPORT_ATTR].pGetInfoFunc = _HAL_DISP_IF_GetInfoInputPortAttr;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_INPUTPORT_ATTR].pSetFunc = _HAL_DISP_IF_SetInputPortAttr;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_INPUTPORT_ATTR].u16CfgSize = sizeof(MI_DISP_InputPortAttr_t);
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_INPUTPORT_SHOW].pGetInfoFunc = _HAL_DISP_IF_GetInfoInputPortShow;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_INPUTPORT_SHOW].pSetFunc = _HAL_DISP_IF_SetInputPortShow;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_INPUTPORT_SHOW].u16CfgSize = 0;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_INPUTPORT_HIDE].pGetInfoFunc = _HAL_DISP_IF_GetInfoInputPortHide;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_INPUTPORT_HIDE].pSetFunc = _HAL_DISP_IF_SetInputPortHide;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_INPUTPORT_HIDE].u16CfgSize = 0;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_INPUTPORT_BEGIN].pGetInfoFunc = _HAL_DISP_IF_GetInfoInputPortBegin;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_INPUTPORT_BEGIN].pSetFunc = _HAL_DISP_IF_SetInputPortBegin;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_INPUTPORT_BEGIN].u16CfgSize = 0;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_INPUTPORT_END].pGetInfoFunc = _HAL_DISP_IF_GetInfoInputPortEnd;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_INPUTPORT_END].pSetFunc = _HAL_DISP_IF_SetInputPortEnd;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_INPUTPORT_END].u16CfgSize = 0;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_INPUTPORT_FLIP].pGetInfoFunc = _HAL_DISP_IF_GetInfoInputPortFlip;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_INPUTPORT_FLIP].pSetFunc = _HAL_DISP_IF_SetInputPortFlip;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_INPUTPORT_FLIP].u16CfgSize = sizeof(MI_DISP_IMPL_MhalVideoFrameData_t);
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_INPUTPORT_ROTATE].pGetInfoFunc = _HAL_DISP_IF_GetInfoInputPortRotate;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_INPUTPORT_ROTATE].pSetFunc = _HAL_DISP_IF_SetInputPortRotate;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_INPUTPORT_ROTATE].u16CfgSize = sizeof(MI_DISP_RotateConfig_t);
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_INPUTPORT_CROP].pGetInfoFunc = _HAL_DISP_IF_GetInfoInputPortCrop;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_INPUTPORT_CROP].pSetFunc = _HAL_DISP_IF_SetInputPortCrop;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_INPUTPORT_CROP].u16CfgSize = sizeof(MI_DISP_VidWinRect_t);
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_INPUTPORT_RING_BUFF_ATTR].pGetInfoFunc = _HAL_DISP_IF_GetInfoInputPortRingBuffAttr;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_INPUTPORT_RING_BUFF_ATTR].pSetFunc = _HAL_DISP_IF_SetInputPortRingBuffAttr;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_INPUTPORT_RING_BUFF_ATTR].u16CfgSize = sizeof(MI_DISP_IMPL_MhalRingBufferAttr_t);
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_INPUTPORT_IMIADDR].pGetInfoFunc = _HAL_DISP_IF_GetInfoImiStartAddr;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_INPUTPORT_IMIADDR].pSetFunc = _HAL_DISP_IF_SetImiStartAddr;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_INPUTPORT_IMIADDR].u16CfgSize = sizeof(MI_DISP_IMPL_MhalVideoFrameData_t);
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_CLK_SET].pGetInfoFunc = _HAL_DISP_IF_GetInfoClkSet;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_CLK_SET].pSetFunc = _HAL_DISP_IF_SetClkSet;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_CLK_SET].u16CfgSize = sizeof(HAL_DISP_ST_ClkConfig_t);
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_CLK_GET].pGetInfoFunc = _HAL_DISP_IF_GetInfoClkGet;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_CLK_GET].pSetFunc = _HAL_DISP_IF_SetClkGet;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_CLK_GET].u16CfgSize = sizeof(HAL_DISP_ST_ClkConfig_t);
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_PQ_SET].pGetInfoFunc = _HAL_DISP_IF_GetInfoPqSet;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_PQ_SET].pSetFunc = _HAL_DISP_IF_SetPqSet;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_PQ_SET].u16CfgSize = sizeof(MI_DISP_IMPL_MhalPqConfig_t);
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_PQ_GET].pGetInfoFunc = _HAL_DISP_IF_GetInfoPqGet;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_PQ_GET].pSetFunc = _HAL_DISP_IF_SetPqGet;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_PQ_GET].u16CfgSize = sizeof(MI_DISP_IMPL_MhalPqConfig_t);
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_DRVTURNING_SET].pGetInfoFunc = _HAL_DISP_IF_GetInfoDrvTurningSet;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_DRVTURNING_SET].pSetFunc = _HAL_DISP_IF_SetDrvTurningSet;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_DRVTURNING_SET].u16CfgSize = sizeof(HAL_DISP_ST_DrvTurningConfig_t);
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_DRVTURNING_GET].pGetInfoFunc = _HAL_DISP_IF_GetInfoDrvTurningGet;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_DRVTURNING_GET].pSetFunc = _HAL_DISP_IF_SetDrvTurningGet;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_DRVTURNING_GET].u16CfgSize = sizeof(HAL_DISP_ST_DrvTurningConfig_t);
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_DBGMG_GET].pGetInfoFunc = _HAL_DISP_IF_GetInfoDbgmgGet;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_DBGMG_GET].pSetFunc = _HAL_DISP_IF_SetDbgmgGet;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_DBGMG_GET].u16CfgSize = sizeof(HAL_DISP_ST_DbgmgConfig_t);
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_REG_ACCESS].pGetInfoFunc = _HAL_DISP_IF_GetInfoRegAccess;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_REG_ACCESS].pSetFunc = _HAL_DISP_IF_SetRegAccess;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_REG_ACCESS].u16CfgSize = sizeof(MI_DISP_IMPL_MhalRegAccessConfig_t);
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_REG_FLIP].pGetInfoFunc = _HAL_DISP_IF_GetInfoRegFlip;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_REG_FLIP].pSetFunc = _HAL_DISP_IF_SetRegFlip;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_REG_FLIP].u16CfgSize = sizeof(MI_DISP_IMPL_MhalRegFlipConfig_t);
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_REG_WAITDONE].pGetInfoFunc = _HAL_DISP_IF_GetInfoRegWaitDone;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_REG_WAITDONE].pSetFunc = _HAL_DISP_IF_SetRegWaitDone;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_REG_WAITDONE].u16CfgSize = sizeof(MI_DISP_IMPL_MhalRegWaitDoneConfig_t);
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_DEACTIVE].pGetInfoFunc = _HAL_DISP_IF_GetInfoRegDeActive;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_DEACTIVE].pSetFunc = _HAL_DISP_IF_SetRegDeActive;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_DEACTIVE].u16CfgSize = sizeof(MI_DISP_IMPL_MhalCmdqInfConfig_t);
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_HW_INFO].pGetInfoFunc = _HAL_DISP_IF_GetInfoHwInfoConfig;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_HW_INFO].pSetFunc = _HAL_DISP_IF_SetHwInfoConfig;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_HW_INFO].u16CfgSize = sizeof(HAL_DISP_ST_HwInfoConfig_t);
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_CLK_INIT].pGetInfoFunc = _HAL_DISP_IF_GetInfoClkInit;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_CLK_INIT].pSetFunc = _HAL_DISP_IF_SetClkInit;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_CLK_INIT].u16CfgSize = sizeof(HAL_DISP_ST_ClkInitConfig_t);
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_CMDQINF].pGetInfoFunc = _HAL_DISP_IF_GetInfoCmdqInf;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_CMDQINF].pSetFunc = _HAL_DISP_IF_SetCmdqInf;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_CMDQINF].u16CfgSize = sizeof(HAL_DISP_ST_CmdqInfConfig_t);
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_INTERCFG_SET].pGetInfoFunc = _HAL_DISP_IF_GetInfoInterCfgSet;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_INTERCFG_SET].pSetFunc = _HAL_DISP_IF_SetInterCfgSet;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_INTERCFG_SET].u16CfgSize = sizeof(MI_DISP_IMPL_MhalDeviceConfig_t);
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_INTERCFG_GET].pGetInfoFunc = _HAL_DISP_IF_GetInfoInterCfgGet;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_INTERCFG_GET].pSetFunc = _HAL_DISP_IF_SetInterCfgGet;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_INTERCFG_GET].u16CfgSize = sizeof(MI_DISP_IMPL_MhalDeviceConfig_t);
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_DEVICE_PARAM_GET].pGetInfoFunc = _HAL_DISP_IF_GetInfoDeviceParamGet;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_DEVICE_PARAM_GET].pSetFunc = _HAL_DISP_IF_SetDeviceParamGet;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_DEVICE_PARAM_GET].u16CfgSize = sizeof(HAL_DISP_ST_DeviceParam_t);
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_DEVICE_CAPABILITY_GET].pGetInfoFunc = _HAL_DISP_IF_GetInfoDeviceCapabilityGet;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_DEVICE_CAPABILITY_GET].pSetFunc = _HAL_DISP_IF_SetDeviceCapabilityGet;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_DEVICE_CAPABILITY_GET].u16CfgSize = sizeof(HAL_DISP_ST_DeviceCapabilityConfig_t);
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_VIDLAYER_CAPABILITY_GET].pGetInfoFunc = _HAL_DISP_IF_GetInfoVidLayerCapabilityGet;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_VIDLAYER_CAPABILITY_GET].pSetFunc = _HAL_DISP_IF_SetVidLayerCapabilityGet;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_VIDLAYER_CAPABILITY_GET].u16CfgSize = sizeof(HAL_DISP_ST_VideoLayerCapabilityConfig_t);
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_INTERFACE_CAPABILITY_GET].pGetInfoFunc = _HAL_DISP_IF_GetInfoDeviceInterfaceCapabilityGet;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_INTERFACE_CAPABILITY_GET].pSetFunc = _HAL_DISP_IF_SetDeviceInterfaceCapabilityGet;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_INTERFACE_CAPABILITY_GET].u16CfgSize = sizeof(HAL_DISP_ST_InterfaceCapabilityConfig_t);
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_DMA_CAPABILITY_GET].pGetInfoFunc = _HAL_DISP_IF_GetInfoDmaCapabilityGet;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_DMA_CAPABILITY_GET].pSetFunc = _HAL_DISP_IF_SetDmaCapabilityGet;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_DMA_CAPABILITY_GET].u16CfgSize = sizeof(HAL_DISP_ST_DmaCapabilitytConfig_t);
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_PNL_UNIFIED_PARAM_SET].pGetInfoFunc = _HAL_DISP_IF_GetInfoPnlUnifiedParamSet;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_PNL_UNIFIED_PARAM_SET].pSetFunc = _HAL_DISP_IF_SetPnlUnifiedParamSet;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_PNL_UNIFIED_PARAM_SET].u16CfgSize = sizeof(MI_DISP_IMPL_MhalPnlUnifiedParamConfig_t);
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_PNL_UNIFIED_PARAM_GET].pGetInfoFunc = _HAL_DISP_IF_GetInfoPnlUnifiedParamGet;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_PNL_UNIFIED_PARAM_GET].pSetFunc = _HAL_DISP_IF_SetPnlUnifiedParamGet;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_PNL_UNIFIED_PARAM_GET].u16CfgSize = sizeof(MI_DISP_IMPL_MhalPnlUnifiedParamConfig_t);
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_PNL_POWER_SET].pGetInfoFunc = _HAL_DISP_IF_GetInfoPnlPowerConfig;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_PNL_POWER_SET].pSetFunc = _HAL_DISP_IF_SetPnlPowerConfig;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_PNL_POWER_SET].u16CfgSize = sizeof(MI_U8);
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_FPLL_LOCK_STATUS_GET].pGetInfoFunc = _HAL_DISP_IF_GetFpllLockStatusGet;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_FPLL_LOCK_STATUS_GET].pSetFunc = _HAL_DISP_IF_SetFpllLockStatusGet;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_FPLL_LOCK_STATUS_GET].u16CfgSize = sizeof(MI_U8);
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_SUSPEND].pGetInfoFunc = _HAL_DISP_IF_GetInfoSuspend;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_SUSPEND].pSetFunc = _HAL_DISP_IF_SetSuspend;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_SUSPEND].u16CfgSize = sizeof(HAL_DISP_ST_StrConfig_t);
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_RESUME].pGetInfoFunc = _HAL_DISP_IF_GetInfoResume;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_RESUME].pSetFunc = _HAL_DISP_IF_SetResume;
        g_pDispCbTbl[E_HAL_DISP_ST_QUERY_RESUME].u16CfgSize = sizeof(HAL_DISP_ST_StrConfig_t);
        g_bDispHwIfInit = 1;
    }
    return 1;
}

MI_U8 HAL_DISP_IF_DeInit(void)
{
    if (g_bDispHwIfInit == 0)
    {
        DISP_ERR(3425, ", HalIf not init\n");
        return 0;
    }
    g_bDispHwIfInit = 0;
    CamOsMemset(g_pDispCbTbl, 0, sizeof(g_pDispCbTbl));
    return 1;
}

MI_U8 HAL_DISP_IF_Query(void *pCtx, void *pCfg)
{
    MI_U8 bRet = 1;

    if (pCtx == NULL)
    {
        DISP_ERR(3440, ", Input Ctx is Empty\n");
        return 0;
    }
    if (pCfg == NULL)
    {
        DISP_ERR(3445, ", Input Cfg is Empty\n");
        return 0;
    }
    CamOsMemset(&((HAL_DISP_ST_QueryConfig_t *)pCfg)->stOutCfg, 0, sizeof(HAL_DISP_ST_QueryOutConfig_t));
    _HAL_DISP_IF_GetCallBack((DRV_DISP_CTX_Config_t *)pCtx, (HAL_DISP_ST_QueryConfig_t *)pCfg);
    return bRet;
}
