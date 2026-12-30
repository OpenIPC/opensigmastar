#include "../../pub/pnl_debug.h"
#include "../../pub/hal_pnl_st.h"
#include "../../../drv/pnl/inc/drv_pnl_ctx.h"
#include "cam_os_wrapper.h"
#include "../../../drv/pnl/inc/drv_pnl_os.h"
#include "../inc/hal_pnl.h"
#include "../inc/hal_pnl_lpll_tbl.h"

int __HalPnlIfGetPadMuxMode(long unsigned int u32OutMode, HalPnlLinkType_e eLink, HalPnlOutputFormatBitMode_e eFormatMode);
void __HalPnlIfSetPolarityConfig(DrvPnlCtxConfig_t *pPnlCtx, HalPnlParamConfig_t *pParamCfg);
void __HalPnlIfSetLpllConfig(DrvPnlCtxConfig_t *pPnlCtx, HalPnlParamConfig_t *pParamCfg);
void __HalPnlIfUnifiedSetLpllConfig(DrvPnlCtxConfig_t *pPnlCtx, long unsigned int u32OutClkRate);
void __HalPnlIfSetSSCConfig(HalPnlParamConfig_t *pParamCfg);
void __HalPnlIfSetTimeGenConfig(DrvPnlCtxConfig_t *pPnlCtx, HalPnlParamConfig_t *pParamCfg);
void __HalPnlIfSetTestPatConfig(DrvPnlCtxConfig_t *pPnlCtx, HalPnlTestPatternConfig_t *pstTestPatCfg);
HalPnlQueryRet_e _HalPnlIfGetInfoInitConfig(void *pCtx, void *pCfg);
void _HalPnlIfSetInitConfig(void *pCtx, void *pCfg);
HalPnlQueryRet_e _HalPnlIfGetInfoParamConfig(void *pCtx, void *pCfg);
void _HalPnlIfSetParamConfig(void *pCtx, void *pCfg);
HalPnlQueryRet_e _HalPnlIfGetInfoMipiDsiParamConfig(void *pCtx, void *pCfg);
void _HalPnlIfSetMipiDsiParamConfig(void *pCtx, void *pCfg);
HalPnlQueryRet_e _HalPnlIfGetInfoSscConfig(void *pCtx, void *pCfg);
void _HalPnlIfSetSscConfig(void *pCtx, void *pCfg);
HalPnlQueryRet_e _HalPnlIfGetInfoTimingConfig(void *pCtx, void *pCfg);
void _HalPnlIfSetTimingConfig(void *pCtx, void *pCfg);
HalPnlQueryRet_e _HalPnlIfGetInfoPowerConfig(void *pCtx, void *pCfg);
void _HalPnlIfSetPowerConfig(void *pCtx, void *pCfg);
HalPnlQueryRet_e _HalPnlIfGetInfoBackLightOnOffConfig(void *pCtx, void *pCfg);
void _HalPnlIfSetBackLightOnOffConfig(void *pCtx, void *pCfg);
HalPnlQueryRet_e _HalPnlIfGetInfoBackLightLevelConfig(void *pCtx, void *pCfg);
void _HalPnlIfSetBackLightLevelConfig(void *pCtx, void *pCfg);
HalPnlQueryRet_e _HalPnlIfGetInfoCurrentConfig(void *pCtx, void *pCfg);
void _HalPnlIfSetCurrentConfig(void *pCtx, void *pCfg);
HalPnlQueryRet_e _HalPnlIfGetInfoTestPatConfig(void *pCtx, void *pCfg);
void _HalPnlIfSetTestPatConfig(void *pCtx, void *pCfg);
HalPnlQueryRet_e _HalPnlIfGetInfoClkSetConfig(void *pCtx, void *pCfg);
void _HalPnlIfSetClkSetConfig(void *pCtx, void *pCfg);
unsigned char _HalPnlIfGetCallBack(DrvPnlCtxConfig_t *pstPnlCfg, HalPnlQueryConfig_t *pstQueryCfg);
HalPnlQueryRet_e _HalPnlIfGetInfoUnifiedParamConfig(void *pCtx, void *pCfg);
void _HalPnlIfSetUnifiedParamConfig(void *pCtx, void *pCfg);
unsigned char HalPnlIfInit(void);
unsigned char HalPnlIfDeInit(void);
unsigned char HalPnlIfQuery(void *pCtx, void *pCfg);
#define _HAL_PNL_IF_C_

#define CHIP_REVISION_U01   1
#define CHIP_REVISION_U02   2

#define HAL_PNL_MIPI_DSI_FLAG_DELAY                         0xFE
#define HAL_PNL_MIPI_DSI_FLAG_END_OF_TABLE                  0xFF

#define HAL_PNL_CLK_NUM             1

#define SC_PIX_CLK_240M     (240000000)
#define SC_PIX_CLK_216M     (216000000)
#define SC_PIX_CLK_192M     (192000000)
#define SC_PIX_CLK_172M     (172000000)
#define SC_PIX_CLK_144M     (144000000)
#define SC_PIX_CLK_123M     (123000000)
#define SC_PIX_CLK_108M     (108000000)
#define SC_PIX_CLK_86M      (86000000)
#define SC_PIX_CLK_72M      (72000000)
#define SC_PIX_CLK_54M      (54000000)

typedef struct
{
    HalPnlQueryRet_e (*pGetInfoFunc) (void *, void *);
    void (*pSetFunc) (void * , void *);
    short unsigned int  u16CfgSize;
}HalPnlQueryCallBackFunc_t;

unsigned char gbHwIfInit = 0;
HalPnlQueryCallBackFunc_t gpPnlCbTbl[E_HAL_PNL_QUERY_MAX];

int __HalPnlIfGetPadMuxMode(long unsigned int u32OutMode, HalPnlLinkType_e eLink, HalPnlOutputFormatBitMode_e eFormatMode)
{
    if (eLink == E_HAL_PNL_LINK_TTL)
    {
        if (eFormatMode == E_HAL_PNL_OUTPUT_565BIT_MODE)
        {
            if (u32OutMode == 1)
                return 0xd1;
            if (u32OutMode == 2)
                return 0xd2;
            if (u32OutMode != 3)
            {
                if (u32OutMode != 4)
                    return 0xff;
                return 0xd4;
            }
            return 0xd3;
        }
        if (u32OutMode == 1)
            return 0xd0;
        return 0xff;
    }
    if (eLink != E_HAL_PNL_LINK_BT656)
        return 0xff;
    if (u32OutMode == 1)
        return 0xd5;
    if (u32OutMode == 2)
        return 0xd6;
    if (u32OutMode == 3)
        return 0xd7;
    return 0xff;
}

void __HalPnlIfSetPolarityConfig(DrvPnlCtxConfig_t *pPnlCtx, HalPnlParamConfig_t *pParamCfg)
{
    u8 uVar1;
    u8 uVar2;
    u8 uVar5;
    DrvPnlCtxHwContain_t *pDVar7;

    pDVar7 = pPnlCtx->pstHwCtx;
    uVar5 = pParamCfg->u8InvDCLK;
    (pDVar7->stPolarityConfig).bClkInv = uVar5;
    uVar1 = pParamCfg->u8InvDE;
    (pDVar7->stPolarityConfig).bDeInv = uVar1;
    uVar2 = pParamCfg->u8InvHSync;
    (pDVar7->stPolarityConfig).bHsyncInv = uVar2;
    (pDVar7->stPolarityConfig).bVsyncInv = pParamCfg->u8InvVSync;
    if (_gu32PnlDbgLevel & 0x2)
        CamOsPrintf("[HALPNL]%s %d:: ClkInv:%d, DeInv:%d, HsyncInv:%d, VsyncInv:%d\n", __FUNCTION__, 0x6c, uVar5, uVar1, uVar2, pParamCfg->u8InvVSync);
    if ((pParamCfg->eLinkType == E_HAL_PNL_LINK_TTL) || (pParamCfg->eLinkType == E_HAL_PNL_LINK_TTL_SPI_IF))
    {
        HalPnlSetClkInv((pDVar7->stPolarityConfig).bClkInv);
        HalPnlSetDeInv((pDVar7->stPolarityConfig).bDeInv);
        HalPnlSetVsyncInv((pDVar7->stPolarityConfig).bVsyncInv);
        HalPnlSetHsyncInv((pDVar7->stPolarityConfig).bHsyncInv);
        uVar5 = 1;
    }
    else
    {
        if (pParamCfg->eLinkType != E_HAL_PNL_LINK_BT656)
            return;
        HalPnlSetBt656ClkInv((pDVar7->stPolarityConfig).bClkInv);
        uVar5 = 0;
    }
    HalPnlSetVsynRefMd(uVar5);
}

void __HalPnlIfSetLpllConfig(DrvPnlCtxConfig_t *pPnlCtx, HalPnlParamConfig_t *pParamCfg)
{
    u16 u16Idx;
    u16 uVar1;
    unsigned long uVar2;
    u32 uVar3;
    u32 uVar4;
    DrvPnlCtxHwContain_t *pDVar5;
    u32 uVar6;
    u32 b;
    u32 b_00;
    u64 uVar7;

    pDVar5 = pPnlCtx->pstHwCtx;
    uVar6 = pParamCfg->u16VTotal * pParamCfg->u16HTotal;
    uVar4 = pParamCfg->u16DCLK * 1000000;
    uVar7 = (((u64)((u32)(uVar4) % (u32)(uVar6)) << 32) | ((u32)(uVar4) / (u32)(uVar6)));
    uVar2 = (unsigned long)uVar7;
    if (uVar6 >> 1 < (u32)(uVar7 >> 0x20))
        uVar2 = ((u32)((uVar4 - 1) + uVar6) / (u32)(uVar6));
    (pDVar5->stLplLConfig).u32Fps = uVar2;
    uVar2 = pParamCfg->u16DCLK * 1000000;
    (pDVar5->stLplLConfig).u32Dclk = uVar2;
    u16Idx = HalPnlGetLpllIdx(uVar2);
    if (u16Idx == 0xff)
    {
        CamOsPrintf("\x1b[1;31m[HALPNL]%s %d:: wrong lpll table index %d caused by unsupported clock range, set clock failed \n\x1b[m", __FUNCTION__, 0x96, 0xff);
        return;
    }
    uVar1 = HalPnlGetLpllDiv(u16Idx);
    (pDVar5->stLplLConfig).u16LoopDiv = uVar1;
    uVar1 = HalPnlGetLpllGain(u16Idx);
    b = (u32)(pDVar5->stLplLConfig).u16LoopDiv;
    (pDVar5->stLplLConfig).u16LoopGain = uVar1;
    uVar4 = ((u32)(uVar1 * 0xd800000) / (u32)(b));
    b_00 = (pDVar5->stLplLConfig).u32Dclk / 1000000;
    uVar6 = ((u32)(uVar4) / (u32)(b_00));
    if ((u16)(u16Idx - 5) >= 2)
    {
        if ((u16Idx != 4) || (uVar6 - 0x3c2fa6 < 0x8ef13))
        {
            if (_gu32PnlDbgLevel & 0x2)
                CamOsPrintf("[HALPNL]%s %d:: Idx:%d, LoopGain:%d, LoopDiv:%d, fps=%d, Divden:0x%x, Divisor:0x%x, LpllSe:0x%x\n", __FUNCTION__, 0xb3, u16Idx, uVar1, b, (pDVar5->stLplLConfig).u32Fps, uVar4, b_00, uVar6);
            HalPnlDumpLpllSetting(u16Idx);
            HalPnlSetLpllSet(uVar6);
            return;
        }
        uVar3 = 0xae;
    }
    else
    {
        if (uVar6 - 0x228f5c < 0x228f5d)
        {
            if (_gu32PnlDbgLevel & 0x2)
                CamOsPrintf("[HALPNL]%s %d:: Idx:%d, LoopGain:%d, LoopDiv:%d, fps=%d, Divden:0x%x, Divisor:0x%x, LpllSe:0x%x\n", __FUNCTION__, 0xb3, u16Idx, uVar1, b, (pDVar5->stLplLConfig).u32Fps, uVar4, b_00, uVar6);
            HalPnlDumpLpllSetting(u16Idx);
            HalPnlSetLpllSet(uVar6);
            return;
        }
        uVar3 = 0xa5;
    }
    CamOsPrintf("\x1b[1;31m[HALPNL]%s %d:: wrong lpll range %x, idx %d\n\x1b[m", __FUNCTION__, uVar3, uVar6, u16Idx);
}

void __HalPnlIfUnifiedSetLpllConfig(DrvPnlCtxConfig_t *pPnlCtx, long unsigned int u32OutClkRate)
{
    u16 u16Idx;
    u16 uVar1;
    u8 *puVar2;
    u32 a;
    u32 uVar4;
    u32 uVar5;
    int iVar6;
    DrvPnlCtxHwContain_t *pDVar7;
    u32 b;
    u32 b_00;

    pDVar7 = pPnlCtx->pstHwCtx;
    (pDVar7->stLplLConfig).u32Dclk = u32OutClkRate;
    u16Idx = HalPnlGetLpllIdx(u32OutClkRate);
    uVar5 = u16Idx;
    if (uVar5 == 0xff)
    {
        uVar5 = (pDVar7->stLplLConfig).u32Dclk;
        uVar4 = 199;
        puVar2 = "\x1b[1;31m[HALPNL]%s %d:: Set clock failed. Wrong lpll table index %d caused by unsupported clock range. Output clock rate(%dHz) is less than 25Mhz \n\x1b[m";
        iVar6 = 0xff;
    }
    else
    {
        uVar1 = HalPnlGetLpllDiv(u16Idx);
        (pDVar7->stLplLConfig).u16LoopDiv = uVar1;
        uVar1 = HalPnlGetLpllGain(u16Idx);
        b = (u32)(pDVar7->stLplLConfig).u16LoopDiv;
        (pDVar7->stLplLConfig).u16LoopGain = uVar1;
        a = ((u32)(uVar1 * 0xd800000) / (u32)(b));
        b_00 = (pDVar7->stLplLConfig).u32Dclk / 1000;
        iVar6 = (((u32)(a) / (u32)(b_00))) * 1000;
        if ((uVar5 - 5 & 0xffff) >= 2)
        {
            if ((uVar5 != 4) || (iVar6 - 0x3c2fa6U < 0x8ef13))
                goto LAB_0008585a;
            uVar4 = 0xe1;
        }
        else
        {
            if (iVar6 - 0x228f5cU < 0x228f5d)
            {
            LAB_0008585a:
                if (_gu32PnlDbgLevel & 0x2)
                    CamOsPrintf("[HALPNL]%s %d:: Idx:%d, LoopGain:%d, LoopDiv:%d, fps=%d, Divden:0x%x, Divisor:0x%x, LpllSe:0x%x\n", __FUNCTION__, 0xe6, uVar5, uVar1, b, (pDVar7->stLplLConfig).u32Fps, a, b_00, iVar6);
                HalPnlDumpLpllSetting(u16Idx);
                HalPnlSetLpllSet(iVar6);
                return;
            }
            uVar4 = 0xd8;
        }
        puVar2 = "\x1b[1;31m[HALPNL]%s %d:: wrong lpll range %x, idx %d\n\x1b[m";
    }
    CamOsPrintf(puVar2,__FUNCTION__,uVar4,iVar6,uVar5);
}

void __HalPnlIfSetSSCConfig(HalPnlParamConfig_t *pParamCfg)
{
    u32 u32SSCStep;
    u32 u32SSCSpan;

    u32SSCStep = (u32)pParamCfg->u16SpreadSpectrumStep;
    if ((u32SSCStep != 0) && (u32SSCSpan = (u32)pParamCfg->u16SpreadSpectrumSpan, u32SSCSpan != 0))
    {
        if (_gu32PnlDbgLevel & 0x2)
            CamOsPrintf("[HALPNL]%s::SscSpan=%x, SscStep:%x\n ", __FUNCTION__, u32SSCSpan, u32SSCStep);
        HalPnlSetLSSC(1,u32SSCStep,u32SSCSpan);
        return;
    }
}

void __HalPnlIfSetTimeGenConfig(DrvPnlCtxConfig_t *pPnlCtx, HalPnlParamConfig_t *pParamCfg)
{
    u16 uVar1;
    u16 u16VStart;
    u16 uVar2;
    u16 uVar3;
    u16 u16Val;
    u16 uVar4;
    u16 u16Val_00;
    u16 uVar5;
    u16 uVar6;
    DrvPnlCtxHwContain_t *pDVar10;
    u16 u16Val_01;
    short sVar11;
    u16 u16Val_02;
    u16 uVar12;

    pDVar10 = pPnlCtx->pstHwCtx;
    uVar12 = pParamCfg->u16VSyncWidth;
    (pDVar10->stTimeGenCfg).u16VsyncWidth = uVar12;
    uVar1 = pParamCfg->u16VSyncBackPorch;
    (pDVar10->stTimeGenCfg).u16VsyncBackPorch = uVar1;
    uVar4 = pParamCfg->u16Height;
    (pDVar10->stTimeGenCfg).u16Vactive = uVar4;
    u16Val_00 = pParamCfg->u16VStart;
    (pDVar10->stTimeGenCfg).u16Vstart = u16Val_00;
    uVar5 = pParamCfg->u16VTotal;
    (pDVar10->stTimeGenCfg).u16VTotal = uVar5;
    uVar2 = pParamCfg->u16HSyncWidth;
    (pDVar10->stTimeGenCfg).u16HsyncWidth = uVar2;
    uVar6 = pParamCfg->u16HSyncBackPorch;
    (pDVar10->stTimeGenCfg).u16HsyncBackPorch = uVar6;
    uVar3 = pParamCfg->u16Width;
    (pDVar10->stTimeGenCfg).u16Hactive = uVar3;
    u16Val = pParamCfg->u16HStart;
    (pDVar10->stTimeGenCfg).u16Hstart = u16Val;
    (pDVar10->stTimeGenCfg).u16HTotal = pParamCfg->u16HTotal;
    sVar11 = (u16Val_00 == 0) ? uVar5 - uVar12 : u16Val_00 - uVar12;
    u16Val_01 = sVar11 - uVar1;
    sVar11 = (u16Val != 0) ? u16Val - uVar2 : pParamCfg->u16HTotal - uVar2;
    u16Val_02 = sVar11 - uVar6;
    if ((pParamCfg->eLinkType == E_HAL_PNL_LINK_TTL) || (pParamCfg->eLinkType == E_HAL_PNL_LINK_TTL_SPI_IF))
    {
        if (_gu32PnlDbgLevel & 0x2)
            CamOsPrintf("[HALPNL]%s %d:: Hsync(%d %d), Vsync(%d %d) SyncStart(%d %d), DeStart(%d, %d) Size(%d %d), Total(%d %d)\n", __FUNCTION__, 0x12a, uVar2, uVar6, uVar12, uVar1, u16Val_02, u16Val_01, u16Val, u16Val_00, uVar3, uVar4, pParamCfg->u16HTotal, uVar5);
        HalPnlSetVSyncSt(u16Val_01);
        HalPnlSetVSyncEnd(((pDVar10->stTimeGenCfg).u16VsyncWidth + u16Val_01) - 1);
        HalPnlSetVfdeSt(u16Val_00);
        HalPnlSetVfdeEnd(((pDVar10->stTimeGenCfg).u16Vactive + u16Val_00) - 1);
        HalPnlSetVdeSt(u16Val_00);
        HalPnlSetVdeEnd(((pDVar10->stTimeGenCfg).u16Vactive + u16Val_00) - 1);
        HalPnlSetVtt((pDVar10->stTimeGenCfg).u16VTotal - 1);
        HalPnlSetHSyncSt(u16Val_02);
        HalPnlSetHSyncEnd(((pDVar10->stTimeGenCfg).u16HsyncWidth + u16Val_02) - 1);
        HalPnlSetHfdeSt(u16Val);
        HalPnlSetHfdeEnd(((pDVar10->stTimeGenCfg).u16Hactive + u16Val) - 1);
        HalPnlSetHdeSt(u16Val);
        HalPnlSetHdeEnd(((pDVar10->stTimeGenCfg).u16Hactive + u16Val) - 1);
        HalPnlSetHtt((pDVar10->stTimeGenCfg).u16HTotal - 1);
        HalPnlEnableBT656(0);
        HalPnlSetY2RMatrix(1);
    }
    else
    {
        if (pParamCfg->eLinkType != E_HAL_PNL_LINK_BT656)
            return;
        HalPnlPowerOnBT656();
        HalPnlSetVSyncSt(0);
        HalPnlSetVSyncEnd((pDVar10->stTimeGenCfg).u16VsyncWidth - 1);
        u16VStart = (pDVar10->stTimeGenCfg).u16VsyncWidth + (pDVar10->stTimeGenCfg).u16VsyncBackPorch;
        HalPnlSetVfdeSt(u16VStart);
        HalPnlSetVfdeEnd(((pDVar10->stTimeGenCfg).u16Vactive + u16VStart) - 1);
        HalPnlSetVdeSt(u16VStart);
        HalPnlSetVdeEnd(((pDVar10->stTimeGenCfg).u16Vactive + u16VStart) - 1);
        HalPnlSetVtt((pDVar10->stTimeGenCfg).u16VTotal - 1);
        HalPnlSetHSyncSt(0);
        HalPnlSetHSyncEnd((pDVar10->stTimeGenCfg).u16HsyncWidth * 2 - 1);
        uVar12 = (pDVar10->stTimeGenCfg).u16HsyncWidth * 2;
        HalPnlSetHfdeSt(uVar12);
        HalPnlSetHfdeEnd((uVar12 + (pDVar10->stTimeGenCfg).u16Hactive * 2) - 1);
        HalPnlSetHdeSt(uVar12);
        HalPnlSetHdeEnd((uVar12 + (pDVar10->stTimeGenCfg).u16Hactive * 2) - 1);
        HalPnlSetHtt((uVar12 + (pDVar10->stTimeGenCfg).u16Hactive * 2) - 1);
        HalPnlEnableBT656(1);
        HalPnlSetY2RMatrix(0);
        if (_gu32PnlDbgLevel & 0x2)
            CamOsPrintf("[HALPNL]%s %d:: BT656 Hsync(%d %d), Vsync(%d %d) SyncStart(%d %d), DeStart(%d, %d) Size(%d %d), Total(%d %d)\n", __FUNCTION__, 0x158, pDVar10->stTimeGenCfg.u16HsyncWidth, pDVar10->stTimeGenCfg.u16HsyncBackPorch, pDVar10->stTimeGenCfg.u16VsyncWidth, pDVar10->stTimeGenCfg.u16VsyncBackPorch, u16Val_02, 0, uVar12, u16VStart, pDVar10->stTimeGenCfg.u16Hactive, pDVar10->stTimeGenCfg.u16Vactive, pDVar10->stTimeGenCfg.u16HTotal, pDVar10->stTimeGenCfg.u16VTotal);
    }
}

void __HalPnlIfSetTestPatConfig(DrvPnlCtxConfig_t *pPnlCtx, HalPnlTestPatternConfig_t *pstTestPatCfg)
{
    if (_gu32PnlDbgLevel & 0x2)
        CamOsPrintf("[HALPNL]%s %d:: En:%d, (%x %x %x)\n", __FUNCTION__, 0x165, pstTestPatCfg->bEn, pstTestPatCfg->u16R, pstTestPatCfg->u16G, pstTestPatCfg->u16B);
    HalPnlSetFrameColorEn(pstTestPatCfg->bEn);
    HalPnlSetFrameColor(pstTestPatCfg->u16R,pstTestPatCfg->u16G,pstTestPatCfg->u16B);
}

HalPnlQueryRet_e _HalPnlIfGetInfoInitConfig(void *pCtx, void *pCfg)
{
    return E_HAL_PNL_QUERY_RET_OK;
}

void _HalPnlIfSetInitConfig(void *pCtx, void *pCfg)
{

}

HalPnlQueryRet_e _HalPnlIfGetInfoParamConfig(void *pCtx, void *pCfg)
{
    int iVar2;
    int iVar3;
    char *pcVar4;
    char *pcVar5;

    memcpy((void *)(*(int *)((int)pCtx + 8) + 8),pCfg,0x90);
    iVar2 = *(int *)((int)pCfg + 8);
    iVar3 = *(int *)(*(int *)((int)pCtx + 8) + 4);
    if (iVar3 != iVar2)
    {
        if (iVar3 == 0)
        {
            pcVar5 = "TTL";
        }
        else if (iVar3 == 1)
        {
            pcVar5 = "LVDS";
        }
        else if (iVar3 == 2)
        {
            pcVar5 = "RSDS";
        }
        else if (iVar3 == 3)
        {
            pcVar5 = "MINILVDS";
        }
        else if (iVar3 == 4)
        {
            pcVar5 = "ANALOG_MINILVDS";
        }
        else if (iVar3 == 5)
        {
            pcVar5 = "DIGITAL_MINILVDS";
        }
        else if (iVar3 == 6)
        {
            pcVar5 = "MFC";
        }
        else if (iVar3 == 7)
        {
            pcVar5 = "DAC_I";
        }
        else if (iVar3 == 8)
        {
            pcVar5 = "DAC_P";
        }
        else if (iVar3 == 9)
        {
            pcVar5 = "PDPLVDS";
        }
        else if (iVar3 != 10)
        {
            pcVar5 = "MIPI_DSI";
            if (iVar3 != 0xb)
                pcVar5 = "UNKNOWN";
        }
        else
            pcVar5 = "EXT";
        if (iVar2 == 0)
        {
            pcVar4 = "TTL";
        }
        else if (iVar2 == 1)
        {
            pcVar4 = "LVDS";
        }
        else if (iVar2 == 2)
        {
            pcVar4 = "RSDS";
        }
        else if (iVar2 == 3)
        {
            pcVar4 = "MINILVDS";
        }
        else if (iVar2 == 4)
        {
            pcVar4 = "ANALOG_MINILVDS";
        }
        else if (iVar2 == 5)
        {
            pcVar4 = "DIGITAL_MINILVDS";
        }
        else if (iVar2 == 6)
        {
            pcVar4 = "MFC";
        }
        else if (iVar2 == 7)
        {
            pcVar4 = "DAC_I";
        }
        else if (iVar2 == 8)
        {
            pcVar4 = "DAC_P";
        }
        else if (iVar2 == 9)
        {
            pcVar4 = "PDPLVDS";
        }
        else if (iVar2 != 10)
        {
            pcVar4 = "MIPI_DSI";
            if (iVar2 != 0xb)
                pcVar4 = "UNKNOWN";
        }
        else
            pcVar4 = "EXT";
        CamOsPrintf("\x1b[1;31m%s %d, LinkType is not Correct (%s != %s)\n\x1b[m", __FUNCTION__, 0x183, pcVar5, pcVar4);
        return E_HAL_PNL_QUERY_RET_CFGERR;
    }
    return E_HAL_PNL_QUERY_RET_OK;
}

void _HalPnlIfSetParamConfig(void *pCtx, void *pCfg)
{
    bool bVar1;
    unsigned long uVar2;
    char *pcVar3;

    __HalPnlIfSetTimeGenConfig(pCtx,pCfg);
    __HalPnlIfSetPolarityConfig(pCtx,pCfg);
    __HalPnlIfSetLpllConfig(pCtx,pCfg);
    __HalPnlIfSetSSCConfig(pCfg);
    HalPnlIfSetOutFormatConfig((u16)*(u32 *)((int)pCfg + 0x60));
    HalPnlResetOdclk(1);
    HalPnlResetOdclk(0);
    bVar1 = DrvPnlOsPadMuxActive();
    if (_gu32PnlDbgLevel & 0x2)
    {
        pcVar3 = "active";
        if (!bVar1)
            pcVar3 = "non-active";
        CamOsPrintf("[HALPNL][%s] Padmux driver: %s\n", __FUNCTION__, pcVar3);
    }
    if (!bVar1)
    {
        uVar2 = DrvPnlOsGetMode(*(u16 *)((int)pCfg + 8),*(u16 *)((int)pCfg + 0x60));
        uVar2 = __HalPnlIfGetPadMuxMode (uVar2,*(HalPnlLinkType_e *)((int)pCfg + 8), *(HalPnlOutputFormatBitMode_e *)((int)pCfg + 0x60));
    }
    else
        uVar2 = DrvPnlOsPadMuxGetMode();
    HalPnlSetChipTop(uVar2);
}

HalPnlQueryRet_e _HalPnlIfGetInfoMipiDsiParamConfig(void *pCtx, void *pCfg)
{
    return E_HAL_PNL_QUERY_RET_NOTSUPPORT;
}

void _HalPnlIfSetMipiDsiParamConfig(void *pCtx, void *pCfg)
{
}

HalPnlQueryRet_e _HalPnlIfGetInfoSscConfig(void *pCtx, void *pCfg)
{
    return E_HAL_PNL_QUERY_RET_NOTSUPPORT;
}

void _HalPnlIfSetSscConfig(void *pCtx, void *pCfg)
{
}

HalPnlQueryRet_e _HalPnlIfGetInfoTimingConfig(void *pCtx, void *pCfg)
{
    return E_HAL_PNL_QUERY_RET_NOTSUPPORT;
}

void _HalPnlIfSetTimingConfig(void *pCtx, void *pCfg)
{
}

HalPnlQueryRet_e _HalPnlIfGetInfoPowerConfig(void *pCtx, void *pCfg)
{
    return E_HAL_PNL_QUERY_RET_NOTSUPPORT;
}

void _HalPnlIfSetPowerConfig(void *pCtx, void *pCfg)
{
}

HalPnlQueryRet_e _HalPnlIfGetInfoBackLightOnOffConfig(void *pCtx, void *pCfg)
{
    return E_HAL_PNL_QUERY_RET_NOTSUPPORT;
}

void _HalPnlIfSetBackLightOnOffConfig(void *pCtx, void *pCfg)
{
}

HalPnlQueryRet_e _HalPnlIfGetInfoBackLightLevelConfig(void *pCtx, void *pCfg)
{
    return E_HAL_PNL_QUERY_RET_NOTSUPPORT;
}

void _HalPnlIfSetBackLightLevelConfig(void *pCtx, void *pCfg)
{
}

HalPnlQueryRet_e _HalPnlIfGetInfoCurrentConfig(void *pCtx, void *pCfg)
{
    return E_HAL_PNL_QUERY_RET_NOTSUPPORT;
}

void _HalPnlIfSetCurrentConfig(void *pCtx, void *pCfg)
{
}

HalPnlQueryRet_e _HalPnlIfGetInfoTestPatConfig(void *pCtx, void *pCfg)
{
    HalPnlQueryRet_e enRet = E_HAL_PNL_QUERY_RET_OK;
    DrvPnlCtxConfig_t  *pPnlCtxCfg = (DrvPnlCtxConfig_t *)pCtx;
    HalPnlTestPatternConfig_t *pstTestPatCfg = (HalPnlTestPatternConfig_t *)pCfg;

    memcpy(&pPnlCtxCfg->pstHalCtx->stTestPatCfg, pstTestPatCfg, sizeof(HalPnlTestPatternConfig_t));
    return enRet;
}

void _HalPnlIfSetTestPatConfig(void *pCtx, void *pCfg)
{
    __HalPnlIfSetTestPatConfig((DrvPnlCtxConfig_t *)pCtx, (HalPnlTestPatternConfig_t*)pCfg);
}

HalPnlQueryRet_e _HalPnlIfGetInfoClkSetConfig(void *pCtx, void *pCfg)
{
    int iVar1;

    iVar1 = *(int *)((int)pCfg + 8);
    if (iVar1 == 1)
        return (iVar1 != 1);
    CamOsPrintf("\x1b[1;31m%s %d, Clk Num is not correct %ld != %d\n\x1b[m", __FUNCTION__, 0x205, iVar1, 1);
    return (iVar1 != 1);
}

void _HalPnlIfSetClkSetConfig(void *pCtx, void *pCfg)
{
    u32 uVar1;

    for (uVar1 = 0; uVar1 < *(u32 *)((int)pCfg + 8); uVar1 = uVar1 + 1)
    {
        if (_gu32PnlDbgLevel & 0x2)
            CamOsPrintf("%s %d, Lpll(%d %ld)\n", __FUNCTION__, 0x213, *(u8 *)((int)pCfg + uVar1), *(u32 *)((int)pCfg + uVar1 * 4 + 4));
        HalPnlSetOpenLpllCLK(*(u8 *)((int)pCfg + uVar1));
        if (_gu32PnlDbgLevel & 0x2)
            CamOsPrintf("%s %d, Lpll(%d %ld)\n", __FUNCTION__, 0x218, *(u8 *)((int)pCfg + uVar1), *(u32 *)((int)pCfg + uVar1 * 4 + 4));
    }
}

unsigned char _HalPnlIfGetCallBack(DrvPnlCtxConfig_t *pstPnlCfg, HalPnlQueryConfig_t *pstQueryCfg)
{
    memset(&pstQueryCfg->stOutCfg, 0, sizeof(HalPnlQueryOutConfig_t));
    if (pstQueryCfg->stInCfg.u32CfgSize != gpPnlCbTbl[pstQueryCfg->stInCfg.enQueryType].u16CfgSize)
    {
        pstQueryCfg->stOutCfg.enQueryRet = E_HAL_PNL_QUERY_RET_CFGERR;
        PNL_ERR("%s %d, Size %d != %d\n", __FUNCTION__, 550, pstQueryCfg->stInCfg.u32CfgSize, gpPnlCbTbl[pstQueryCfg->stInCfg.enQueryType].u16CfgSize);
    }
    else
    {
        pstQueryCfg->stOutCfg.pSetFunc = gpPnlCbTbl[pstQueryCfg->stInCfg.enQueryType].pSetFunc;
        if (pstQueryCfg->stOutCfg.pSetFunc == NULL)
        {
            pstQueryCfg->stOutCfg.enQueryRet = E_HAL_PNL_QUERY_RET_NOTSUPPORT;
        }
        else
            pstQueryCfg->stOutCfg.enQueryRet = gpPnlCbTbl[pstQueryCfg->stInCfg.enQueryType].pGetInfoFunc(pstPnlCfg, pstQueryCfg->stInCfg.pInCfg);
    }
    return 1;
}

HalPnlQueryRet_e _HalPnlIfGetInfoUnifiedParamConfig(void *pCtx, void *pCfg)
{
    HalPnlQueryRet_e enRet = E_HAL_PNL_QUERY_RET_OK;
    DrvPnlCtxConfig_t  *pPnlCtxCfg = (DrvPnlCtxConfig_t *)pCtx;
    HalPnlUnifiedParamConfig_t *pParamCfg = (HalPnlUnifiedParamConfig_t *)pCfg;

    memcpy(&pPnlCtxCfg->pstHalUnfdCtx->stHalPnlUdParamCfg, pParamCfg, sizeof(HalPnlUnifiedParamConfig_t));

    return enRet;
}

void _HalPnlIfSetUnifiedParamConfig(void *pCtx, void *pCfg)
{
    unsigned long u32Mode;
    char *pcVar2;
    HalPnlParamConfig_t stParamCfg;

    memset(&stParamCfg,0,0x90);
    if (*(s8 *)((int)pCfg + 8) != 0)
    {
        stParamCfg.u16VTotal = *(u16 *)((int)pCfg + 0x22);
        stParamCfg.eLinkType = *(HalPnlLinkType_e *)((int)pCfg + 4);
        *(u32 *)((char *)&stParamCfg + 40) = *(u32 *)((int)pCfg + 0x10);
        *(u32 *)((char *)&stParamCfg + 44) = *(u32 *)((int)pCfg + 0x14);
        *(u32 *)((char *)&stParamCfg + 48) = *(u32 *)((int)pCfg + 0x18);
        *(u32 *)((char *)&stParamCfg + 52) = *(u32 *)((int)pCfg + 0x1c);
        stParamCfg.u16HTotal = *(u16 *)((int)pCfg + 0x20);
        if (_gu32PnlDbgLevel & 0x2)
        {
            if (stParamCfg.eLinkType == E_HAL_PNL_LINK_TTL)
            {
                pcVar2 = "TTL";
            }
            else if (stParamCfg.eLinkType == E_HAL_PNL_LINK_LVDS)
            {
                pcVar2 = "LVDS";
            }
            else if (stParamCfg.eLinkType == E_HAL_PNL_LINK_RSDS)
            {
                pcVar2 = "RSDS";
            }
            else if (stParamCfg.eLinkType == E_HAL_PNL_LINK_MINILVDS)
            {
                pcVar2 = "MINILVDS";
            }
            else if (stParamCfg.eLinkType == E_HAL_PNL_LINK_ANALOG_MINILVDS)
            {
                pcVar2 = "ANALOG_MINILVDS";
            }
            else if (stParamCfg.eLinkType == E_HAL_PNL_LINK_DIGITAL_MINILVDS)
            {
                pcVar2 = "DIGITAL_MINILVDS";
            }
            else if (stParamCfg.eLinkType == E_HAL_PNL_LINK_MFC)
            {
                pcVar2 = "MFC";
            }
            else if (stParamCfg.eLinkType == E_HAL_PNL_LINK_DAC_I)
            {
                pcVar2 = "DAC_I";
            }
            else if (stParamCfg.eLinkType == E_HAL_PNL_LINK_DAC_P)
            {
                pcVar2 = "DAC_P";
            }
            else if (stParamCfg.eLinkType == E_HAL_PNL_LINK_PDPLVDS)
            {
                pcVar2 = "PDPLVDS";
            }
            else if (stParamCfg.eLinkType != E_HAL_PNL_LINK_EXT)
            {
                pcVar2 = "MIPI_DSI";
                if (stParamCfg.eLinkType != E_HAL_PNL_LINK_MIPI_DSI)
                    pcVar2 = "UNKNOWN";
            }
            else
                pcVar2 = "EXT";
            CamOsPrintf("[HALPNL]%s %d:: LinkType is %s\n", __FUNCTION__, 0x2b5, pcVar2);
        }
        __HalPnlIfSetTimeGenConfig(pCtx,&stParamCfg);
    }
    if (*(s8 *)((int)pCfg + 9) != 0)
    {
        stParamCfg.u8InvDCLK = *(u8 *)((int)pCfg + 0x28);
        stParamCfg.u8InvDE = *(u8 *)((int)pCfg + 0x29);
        stParamCfg.u8InvHSync = *(u8 *)((int)pCfg + 0x2a);
        stParamCfg.u8InvVSync = *(u8 *)((int)pCfg + 0x2b);
        __HalPnlIfSetPolarityConfig(pCtx,&stParamCfg);
    }
    if (*(s8 *)((int)pCfg + 0xe) != 0)
    {
        if (!DrvPnlOsPadMuxActive())
        {
            if (_gu32PnlDbgLevel & 0x2)
                CamOsPrintf("%s %d, use config setting mode %x\n", __FUNCTION__, 0x2c9, 0xff);
            u32Mode = __HalPnlIfGetPadMuxMode ((u32)*(u16 *)((int)pCfg + 0x3c),*(HalPnlLinkType_e *)((int)pCfg + 4), *(HalPnlOutputFormatBitMode_e *)((int)pCfg + 0x30));
        }
        else
        {
            u32Mode = DrvPnlOsPadMuxGetMode();
            if (_gu32PnlDbgLevel & 0x2)
                CamOsPrintf("%s %d, get mode (%x) from padmux.dtsi\n", __FUNCTION__, 0x2d2, u32Mode);
        }
        HalPnlSetChipTop(u32Mode);
    }
    if (*(s8 *)((int)pCfg + 0xc) == 0)
    {
        if (*(s8 *)((int)pCfg + 8) == 0)
            goto LAB_00085caa;
        __HalPnlIfUnifiedSetLpllConfig(pCtx,*(unsigned long *)((int)pCfg + 0x24));
    }
    else
        HalPnlUnifiedSetFixedClk(*(unsigned long *)((int)pCfg + 0x34));
    HalPnlResetOdclk(1);
    HalPnlResetOdclk(0);
LAB_00085caa:
    if (*(s8 *)((int)pCfg + 0xb) != 0)
        HalPnlIfSetOutFormatConfig((u16)*(u32 *)((int)pCfg + 0x30));
    if (*(s8 *)((int)pCfg + 0xd) != 0)
    {
        stParamCfg.u16SpreadSpectrumStep = *(u16 *)((int)pCfg + 0x38);
        stParamCfg.u16SpreadSpectrumSpan = *(u16 *)((int)pCfg + 0x3a);
        __HalPnlIfSetSSCConfig(&stParamCfg);
    }
    if (*(s8 *)((int)pCfg + 10) != 0)
        HalPnlUnifiedSetMLSwap(*(u8 *)((int)pCfg + 0x2f));
}

unsigned char HalPnlIfInit(void)
{
    if (gbHwIfInit == 0)
    {
        memset(&gpPnlCbTbl[0].u16CfgSize,0,0x94);
        gpPnlCbTbl[5].pSetFunc = _HalPnlIfSetBackLightOnOffConfig;
        gpPnlCbTbl[0].pSetFunc = _HalPnlIfSetParamConfig;
        gpPnlCbTbl[5].pGetInfoFunc = _HalPnlIfGetInfoBackLightOnOffConfig;
        gpPnlCbTbl[0].pGetInfoFunc = _HalPnlIfGetInfoParamConfig;
        gpPnlCbTbl[0].u16CfgSize = 0x90;
        gpPnlCbTbl[6].pSetFunc = _HalPnlIfSetBackLightLevelConfig;
        gpPnlCbTbl[6].pGetInfoFunc = _HalPnlIfGetInfoBackLightLevelConfig;
        gpPnlCbTbl[6].u16CfgSize = 4;
        gpPnlCbTbl[1].pSetFunc = _HalPnlIfSetMipiDsiParamConfig;
        gpPnlCbTbl[7].pSetFunc = _HalPnlIfSetCurrentConfig;
        gpPnlCbTbl[1].pGetInfoFunc = _HalPnlIfGetInfoMipiDsiParamConfig;
        gpPnlCbTbl[1].u16CfgSize = 0x60;
        gpPnlCbTbl[7].pGetInfoFunc = _HalPnlIfGetInfoCurrentConfig;
        gpPnlCbTbl[7].u16CfgSize = 2;
        gpPnlCbTbl[8].pSetFunc = _HalPnlIfSetTestPatConfig;
        gpPnlCbTbl[2].pSetFunc = _HalPnlIfSetSscConfig;
        gpPnlCbTbl[8].pGetInfoFunc = _HalPnlIfGetInfoTestPatConfig;
        gpPnlCbTbl[8].u16CfgSize = 8;
        gpPnlCbTbl[2].pGetInfoFunc = _HalPnlIfGetInfoSscConfig;
        gpPnlCbTbl[2].u16CfgSize = 10;
        gpPnlCbTbl[9].pSetFunc = _HalPnlIfSetClkSetConfig;
        gpPnlCbTbl[3].pSetFunc = _HalPnlIfSetTimingConfig;
        gpPnlCbTbl[9].pGetInfoFunc = _HalPnlIfGetInfoClkSetConfig;
        gpPnlCbTbl[9].u16CfgSize = 0xc;
        gpPnlCbTbl[3].pGetInfoFunc = _HalPnlIfGetInfoTimingConfig;
        gpPnlCbTbl[3].u16CfgSize = 0x1a;
        gpPnlCbTbl[0xb].pSetFunc = _HalPnlIfSetInitConfig;
        gpPnlCbTbl[4].pSetFunc = _HalPnlIfSetPowerConfig;
        gpPnlCbTbl[0xb].pGetInfoFunc = _HalPnlIfGetInfoInitConfig;
        gpPnlCbTbl[4].pGetInfoFunc = _HalPnlIfGetInfoPowerConfig;
        gpPnlCbTbl[4].u16CfgSize = 1;
        gpPnlCbTbl[5].u16CfgSize = 1;
        gpPnlCbTbl[0xc].pSetFunc = _HalPnlIfSetUnifiedParamConfig;
        gbHwIfInit = 1;
        gpPnlCbTbl[0xc].pGetInfoFunc = _HalPnlIfGetInfoUnifiedParamConfig;
        gpPnlCbTbl[0xc].u16CfgSize = 0xa0;
        return 1;
    }
    return 1;
}

unsigned char HalPnlIfDeInit(void)
{
    if (gbHwIfInit == 0)
    {
        PNL_ERR("%s %d, HalIf not init\n", __FUNCTION__, 824);
        return 0;
    }
    gbHwIfInit = 0;
    memset(gpPnlCbTbl, 0, sizeof(HalPnlQueryCallBackFunc_t)* E_HAL_PNL_QUERY_MAX);
    return 1;
}

unsigned char HalPnlIfQuery(void *pCtx,  void *pCfg)
{
    if ((pCtx != NULL) && (pCfg != NULL))
        return _HalPnlIfGetCallBack(pCtx,pCfg);
    CamOsPrintf("\x1b[1;31m%s %d, Input Param is Empty\n\x1b[m", __FUNCTION__, 0x347);
    return 0;
}
