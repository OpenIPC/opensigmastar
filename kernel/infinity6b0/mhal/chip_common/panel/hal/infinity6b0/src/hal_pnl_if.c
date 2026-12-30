#include "../../pub/hal_pnl_st.h"
#include "../../../drv/pnl/inc/drv_pnl_ctx.h"
#include "../../pub/pnl_debug.h"
#include "cam_os_wrapper.h"
#include "../inc/hal_pnl.h"
#include "../../../drv/pnl/inc/drv_pnl_os.h"
#include "../inc/hal_pnl_lpll_tbl.h"

inline int __HalPnlIfGetPadMuxMode(long unsigned int u32OutMode, HalPnlLinkType_e eLink, HalPnlOutputFormatBitMode_e eFormatMode);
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

void HalPnlSetBt656ClkInv(unsigned char bEn);
void HalPnlEnableBT656(unsigned char u8En);
void HalPnlSetY2RMatrix(unsigned char bEn);
int DrvPnlOsGetMode(short unsigned int u16LinkType, short unsigned int u16OutputFormatBitMode);

unsigned char gbHwIfInit;
HalPnlQueryCallBackFunc_t gpPnlCbTbl[13];

inline int __HalPnlIfGetPadMuxMode(long unsigned int u32OutMode, HalPnlLinkType_e eLink, HalPnlOutputFormatBitMode_e eFormatMode)
{
    return 0xff;
}

void __HalPnlIfSetPolarityConfig(DrvPnlCtxConfig_t *pPnlCtx, HalPnlParamConfig_t *pParamCfg)
{
    u8 uVar1;
    u8 uVar2;
    u8 uVar3;
    u8 uVar4;
    DrvPnlCtxHwContain_t *pDVar5;

    pDVar5 = pPnlCtx->pstHwCtx;
    uVar1 = pParamCfg->u8InvDCLK;
    (pDVar5->stPolarityConfig).bClkInv = uVar1;
    uVar2 = pParamCfg->u8InvDE;
    (pDVar5->stPolarityConfig).bDeInv = uVar2;
    uVar3 = pParamCfg->u8InvHSync;
    (pDVar5->stPolarityConfig).bHsyncInv = uVar3;
    uVar4 = pParamCfg->u8InvVSync;
    (pDVar5->stPolarityConfig).bVsyncInv = uVar4;
    if ((int)(_gu32PnlDbgLevel << 0x1e) < 0)
    {
        CamOsPrintf("[HALPNL]%s %d:: ClkInv:%d, DeInv:%d, HsyncInv:%d, VsyncInv:%d\n", __FUNCTION__,0x6c,uVar1,uVar2,uVar3,uVar4);
    }
    HalPnlSetClkInv((pDVar5->stPolarityConfig).bClkInv);
    HalPnlSetDeInv((pDVar5->stPolarityConfig).bDeInv);
    HalPnlSetVsyncInv((pDVar5->stPolarityConfig).bVsyncInv);
    HalPnlSetHsyncInv((pDVar5->stPolarityConfig).bHsyncInv);
    HalPnlSetVsynRefMd(1);
}

void __HalPnlIfSetLpllConfig(DrvPnlCtxConfig_t *pPnlCtx, HalPnlParamConfig_t *pParamCfg)
{
    u16 u16Idx;
    u16 uVar1;
    unsigned long uVar2;
    u32 uVar3;
    DrvPnlCtxHwContain_t *pDVar4;
    u32 uVar5;
    u32 a;
    u32 uVar6;
    u64 uVar7;

    pDVar4 = pPnlCtx->pstHwCtx;
    uVar5 = (u32)pParamCfg->u16DCLK * 1000000;
    uVar3 = (u32)pParamCfg->u16VTotal * (u32)pParamCfg->u16HTotal;
    uVar7 = (u64)((u32)(uVar5) % (u32)(uVar3)) << 32;
    if (uVar3 >> 1 < (u32)(uVar7 >> 0x20))
    {
        uVar5 = (uVar5 - 1) + uVar3;
    }
    uVar5 = ((u32)(uVar5) / (u32)(uVar3));
    (pDVar4->stLplLConfig).u32Fps = uVar5;
    uVar2 = (u32)pParamCfg->u16DCLK * 1000000;
    (pDVar4->stLplLConfig).u32Dclk = uVar2;
    u16Idx = HalPnlGetLpllIdx(uVar2);
    if (u16Idx == 0xff)
    {
        CamOsPrintf("\x1b[1;31m[HALPNL]%s %d:: Set clock failed. Wrong lpll table index %d caused by unsupported clock range. Output clock rate(%dHz) is less than 25Mhz \n\x1b[m",__FUNCTION__,0x91,0xff,(pDVar4->stLplLConfig).u32Dclk);
        return;
    }
    uVar1 = HalPnlGetLpllDiv(u16Idx);
    (pDVar4->stLplLConfig).u16LoopDiv = uVar1;
    uVar1 = HalPnlGetLpllGain(u16Idx);
    uVar2 = (pDVar4->stLplLConfig).u32Fps;
    uVar6 = (u32)(pDVar4->stLplLConfig).u16LoopDiv;
    a = (u32)uVar1 * 0xd800000;
    (pDVar4->stLplLConfig).u16LoopGain = uVar1;
    uVar3 = (uVar2 * uVar6 * uVar3) / 1000000;
    uVar5 = ((u32)(a) / (u32)(uVar3));
    if ((int)(_gu32PnlDbgLevel << 0x1e) < 0)
    {
        CamOsPrintf("[HALPNL]%s %d:: Idx:%d, LoopGain:%d, LoopDiv:%d, fps=%d, Divden:0x%x, Divisor:0x%x, LpllSe:0x%x\n" ,__FUNCTION__,0x9f,u16Idx,(u32)uVar1,uVar6,uVar2,a,uVar3,uVar5);
    }
    HalPnlDumpLpllSetting(u16Idx);
    HalPnlSetLpllSet(uVar5);
}

void __HalPnlIfUnifiedSetLpllConfig(DrvPnlCtxConfig_t *pPnlCtx, long unsigned int u32OutClkRate)
{
    u64 uVar1;
    u16 u16Idx;
    u16 uVar3;
    char *a0;
    unsigned long u32LpllSet;
    int iVar5;
    u32 a3;
    DrvPnlCtxHwContain_t *pDVar7;
    u32 uVar8;
    u32 a5;
    bool bVar9;
    u64 uVar10;

    pDVar7 = pPnlCtx->pstHwCtx;
    (pDVar7->stLplLConfig).u32Dclk = u32OutClkRate;
    u16Idx = HalPnlGetLpllIdx(u32OutClkRate);
    a3 = (u32)u16Idx;
    if (a3 == 0xff)
    {
        a3 = (pDVar7->stLplLConfig).u32Dclk;
        iVar5 = 0xb2;
        a0 = "\x1b[1;31m[HALPNL]%s %d:: Set clock failed. Wrong lpll table index %d caused by unsupported clock range. Output clock rate(%dHz) is less than 25Mhz \n\x1b[m" ;
        u32LpllSet = 0xff;
    }
    else
    {
        uVar3 = HalPnlGetLpllDiv(u16Idx);
        (pDVar7->stLplLConfig).u16LoopDiv = uVar3;
        uVar3 = HalPnlGetLpllGain(u16Idx);
        a5 = (u32)(pDVar7->stLplLConfig).u16LoopDiv;
        uVar8 = (pDVar7->stLplLConfig).u32Dclk * 10;
        uVar1 = (u64)(u32)uVar3 * 0xd800000;
        (pDVar7->stLplLConfig).u16LoopGain = uVar3;
        uVar10 = (uVar1 * 10000000 + ((u64)uVar8 * a5 >> 1)) / (u64)uVar8 / (u64)a5;
        u32LpllSet = (unsigned long)uVar10;
        if ((a3 - 5 & 0xffff) < 2)
        {
            iVar5 = (int)(uVar10 - 0x228f5c >> 0x20);
            bVar9 = iVar5 == 0;
            if (iVar5 == 0)
            {
                bVar9 = (u32)(uVar10 - 0x228f5c) < 0x228f5d;
            }
            if (bVar9) goto LAB_0007aea6;
            iVar5 = 0xc4;
        }
        else
        {
            if (a3 != 4)
            {
LAB_0007aea6:
                if ((int)(_gu32PnlDbgLevel << 0x1e) < 0)
                {
                    CamOsPrintf("[HALPNL]%s %d:: Idx:%d, LoopGain:%d, LoopDiv:%d, fps=%d, Divden:0x%x, Divisor:0x%x, LpllSe:0x%x\n" ,__FUNCTION__,0xd4,a3,(u32)uVar3,a5, (pDVar7->stLplLConfig).u32Fps,uVar1,(u64)0,u32LpllSet);
                }
                HalPnlDumpLpllSetting(u16Idx);
                HalPnlSetLpllSet(u32LpllSet);
                return;
            }
            iVar5 = (int)(uVar10 - 0x3c2fa6 >> 0x20);
            bVar9 = iVar5 == 0;
            if (iVar5 == 0)
            {
                bVar9 = (u32)(uVar10 - 0x3c2fa6) < 0x8ef13;
            }
            if (bVar9) goto LAB_0007aea6;
            iVar5 = 0xcd;
        }
        a0 = "\x1b[1;31m[HALPNL]%s %d:: wrong lpll range %x, idx %d\n\x1b[m";
    }
    CamOsPrintf(a0,__FUNCTION__,iVar5,u32LpllSet,a3);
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
    u16 uVar2;
    u16 uVar3;
    u16 u16Val;
    u16 uVar4;
    u16 uVar5;
    u16 u16Val_00;
    u16 uVar6;
    u16 uVar7;
    u16 uVar8;
    DrvPnlCtxHwContain_t *pDVar9;
    u16 u16Val_01;
    short sVar10;
    u16 u16Val_02;

    pDVar9 = pPnlCtx->pstHwCtx;
    uVar1 = pParamCfg->u16VSyncWidth;
    (pDVar9->stTimeGenCfg).u16VsyncWidth = uVar1;
    uVar2 = pParamCfg->u16VSyncBackPorch;
    (pDVar9->stTimeGenCfg).u16VsyncBackPorch = uVar2;
    uVar5 = pParamCfg->u16Height;
    (pDVar9->stTimeGenCfg).u16Vactive = uVar5;
    u16Val_00 = pParamCfg->u16VStart;
    (pDVar9->stTimeGenCfg).u16Vstart = u16Val_00;
    uVar6 = pParamCfg->u16VTotal;
    (pDVar9->stTimeGenCfg).u16VTotal = uVar6;
    uVar3 = pParamCfg->u16HSyncWidth;
    (pDVar9->stTimeGenCfg).u16HsyncWidth = uVar3;
    uVar7 = pParamCfg->u16HSyncBackPorch;
    (pDVar9->stTimeGenCfg).u16HsyncBackPorch = uVar7;
    uVar8 = pParamCfg->u16Width;
    (pDVar9->stTimeGenCfg).u16Hactive = uVar8;
    u16Val = pParamCfg->u16HStart;
    (pDVar9->stTimeGenCfg).u16Hstart = u16Val;
    uVar4 = pParamCfg->u16HTotal;
    (pDVar9->stTimeGenCfg).u16HTotal = uVar4;
    if (u16Val_00 == 0)
    {
        sVar10 = uVar6 - uVar1;
    }
    else
    {
        sVar10 = u16Val_00 - uVar1;
    }
    u16Val_02 = sVar10 - uVar2;
    if (u16Val == 0)
    {
        sVar10 = uVar4 - uVar3;
    }
    else
    {
        sVar10 = u16Val - uVar3;
    }
    u16Val_01 = sVar10 - uVar7;
    if ((_gu32PnlDbgLevel & 2) != 0)
    {
        CamOsPrintf("[HALPNL]%s %d:: Hsync(%d %d), Vsync(%d %d) SyncStart(%d %d), DeStart(%d, %d) Size(%d %d), Total(%d %d)\n" ,__FUNCTION__,0x11a,uVar3,uVar7,uVar1,uVar2,u16Val_01,u16Val_02, u16Val,u16Val_00,uVar8,uVar5,uVar4,uVar6);
    }
    HalPnlSetVSyncSt(u16Val_02);
    HalPnlSetVSyncEnd(((pDVar9->stTimeGenCfg).u16VsyncWidth - 1) + u16Val_02);
    HalPnlSetVfdeSt(u16Val_00);
    HalPnlSetVfdeEnd(((pDVar9->stTimeGenCfg).u16Vactive + u16Val_00) - 1);
    HalPnlSetVdeSt(u16Val_00);
    HalPnlSetVdeEnd(((pDVar9->stTimeGenCfg).u16Vactive + u16Val_00) - 1);
    HalPnlSetVtt((pDVar9->stTimeGenCfg).u16VTotal - 1);
    HalPnlSetHSyncSt(u16Val_01);
    HalPnlSetHSyncEnd(((pDVar9->stTimeGenCfg).u16HsyncWidth - 1) + u16Val_01);
    HalPnlSetHfdeSt(u16Val);
    HalPnlSetHfdeEnd(((pDVar9->stTimeGenCfg).u16Hactive + u16Val) - 1);
    HalPnlSetHdeSt(u16Val);
    HalPnlSetHdeEnd(((pDVar9->stTimeGenCfg).u16Hactive + u16Val) - 1);
    HalPnlSetHtt((pDVar9->stTimeGenCfg).u16HTotal - 1);
}

void __HalPnlIfSetTestPatConfig(DrvPnlCtxConfig_t *pPnlCtx, HalPnlTestPatternConfig_t *pstTestPatCfg)
{
    if ((int)(_gu32PnlDbgLevel << 0x1e) < 0)
    {
        CamOsPrintf("[HALPNL]%s %d:: En:%d, (%x %x %x)\n",__FUNCTION__,0x132, pstTestPatCfg->bEn,pstTestPatCfg->u16R,pstTestPatCfg->u16G,pstTestPatCfg->u16B);
    }
    HalPnlSetFrameColorEn(pstTestPatCfg->bEn);
    HalPnlSetFrameColor(pstTestPatCfg->u16R,pstTestPatCfg->u16G,pstTestPatCfg->u16B);
}

HalPnlQueryRet_e _HalPnlIfGetInfoInitConfig(void *pCtx, void *pCfg)
{
    return E_HAL_PNL_QUERY_RET_OK;
}

void _HalPnlIfSetInitConfig(void *pCtx, void *pCfg)
{
    HalPnlSetFrameColorEn(0);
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
        CamOsPrintf("\x1b[1;31m%s %d, LinkType is not Correct (%s != %s)\n\x1b[m", __FUNCTION__, 0x151, pcVar5, pcVar4);
        return E_HAL_PNL_QUERY_RET_CFGERR;
    }
    return E_HAL_PNL_QUERY_RET_OK;
}

void _HalPnlIfSetParamConfig(void *pCtx, void *pCfg)
{
    HalPnlSetOpenLpllCLK(1);
    __HalPnlIfSetTimeGenConfig(pCtx,pCfg);
    __HalPnlIfSetPolarityConfig(pCtx,pCfg);
    __HalPnlIfSetLpllConfig(pCtx,pCfg);
    HalPnlResetOdclk(1);
    HalPnlResetOdclk(0);
    HalPnlSetChipTop(1);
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
    CamOsPrintf("\x1b[1;31m%s %d, Clk Num is not correct %ld != %d\n\x1b[m", __FUNCTION__, 449, iVar1, 1);
    return (iVar1 != 1);
}

void _HalPnlIfSetClkSetConfig(void *pCtx, void *pCfg)
{
    u32 uVar1;

    for (uVar1 = 0; uVar1 < *(u32 *)((int)pCfg + 8); uVar1 = uVar1 + 1)
    {
        if (_gu32PnlDbgLevel & 0x2)
            CamOsPrintf("%s %d, Lpll(%d %ld)\n", __FUNCTION__, 463, *(u8 *)((int)pCfg + uVar1), *(u32 *)((int)pCfg + uVar1 * 4 + 4));
        HalPnlSetOpenLpllCLK(*(u8 *)((int)pCfg + uVar1));
        if (_gu32PnlDbgLevel & 0x2)
            CamOsPrintf("%s %d, Lpll(%d %ld)\n", __FUNCTION__, 468, *(u8 *)((int)pCfg + uVar1), *(u32 *)((int)pCfg + uVar1 * 4 + 4));
    }
}

unsigned char _HalPnlIfGetCallBack(DrvPnlCtxConfig_t *pstPnlCfg, HalPnlQueryConfig_t *pstQueryCfg)
{
    memset(&pstQueryCfg->stOutCfg, 0, sizeof(HalPnlQueryOutConfig_t));
    if (pstQueryCfg->stInCfg.u32CfgSize != gpPnlCbTbl[pstQueryCfg->stInCfg.enQueryType].u16CfgSize)
    {
        pstQueryCfg->stOutCfg.enQueryRet = E_HAL_PNL_QUERY_RET_CFGERR;
        PNL_ERR("%s %d, Size %d != %d\n", __FUNCTION__, 484, pstQueryCfg->stInCfg.u32CfgSize, gpPnlCbTbl[pstQueryCfg->stInCfg.enQueryType].u16CfgSize);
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
    bool bVar1;
    char *a3;
    u32 a3_00;
    HalPnlParamConfig_t stParamCfg;

    memset(&stParamCfg,0,0x90);
    HalPnlSetOpenLpllCLK(1);
    if (*(char *)((int)pCfg + 8) != 0)
    {
        stParamCfg.u16VSyncWidth = *(u16 *)((int)pCfg + 0x14);
        stParamCfg.eLinkType = *(HalPnlLinkType_e *)((int)pCfg + 4);
        stParamCfg.u16VSyncBackPorch = *(u16 *)((int)pCfg + 0x16);
        stParamCfg.u16Height = *(u16 *)((int)pCfg + 0x1e);
        stParamCfg.u16VStart = *(u16 *)((int)pCfg + 0x1a);
        stParamCfg.u16VTotal = *(u16 *)((int)pCfg + 0x22);
        stParamCfg.u16HSyncWidth = *(u16 *)((int)pCfg + 0x10);
        stParamCfg.u16HSyncBackPorch = *(u16 *)((int)pCfg + 0x12);
        stParamCfg.u16Width = *(u16 *)((int)pCfg + 0x1c);
        stParamCfg.u16HStart = *(u16 *)((int)pCfg + 0x18);
        stParamCfg.u16HTotal = *(u16 *)((int)pCfg + 0x20);
        if ((int)(_gu32PnlDbgLevel << 0x1e) < 0)
        {
            if (stParamCfg.eLinkType == E_HAL_PNL_LINK_TTL)
            {
                a3 = "TTL";
            }
            else if (stParamCfg.eLinkType == E_HAL_PNL_LINK_LVDS)
            {
                a3 = "LVDS";
            }
            else if (stParamCfg.eLinkType == E_HAL_PNL_LINK_RSDS)
            {
                a3 = "RSDS";
            }
            else if (stParamCfg.eLinkType == E_HAL_PNL_LINK_MINILVDS)
            {
                a3 = "MINILVDS";
            }
            else if (stParamCfg.eLinkType == E_HAL_PNL_LINK_ANALOG_MINILVDS)
            {
                a3 = "ANALOG_MINILVDS";
            }
            else if (stParamCfg.eLinkType == E_HAL_PNL_LINK_DIGITAL_MINILVDS)
            {
                a3 = "DIGITAL_MINILVDS";
            }
            else if (stParamCfg.eLinkType == E_HAL_PNL_LINK_MFC)
            {
                a3 = "MFC";
            }
            else if (stParamCfg.eLinkType == E_HAL_PNL_LINK_DAC_I)
            {
                a3 = "DAC_I";
            }
            else if (stParamCfg.eLinkType == E_HAL_PNL_LINK_DAC_P)
            {
                a3 = "DAC_P";
            }
            else if (stParamCfg.eLinkType == E_HAL_PNL_LINK_PDPLVDS)
            {
                a3 = "PDPLVDS";
            }
            else if (stParamCfg.eLinkType == E_HAL_PNL_LINK_EXT)
            {
                a3 = "EXT";
            }
            else if (stParamCfg.eLinkType == E_HAL_PNL_LINK_MIPI_DSI)
            {
                a3 = "MIPI_DSI";
            }
            else
            {
                a3 = "UNKNOWN";
            }
            CamOsPrintf("[HALPNL]%s %d:: LinkType is %s\n",__FUNCTION__,0x21e,a3);
        }
        __HalPnlIfSetTimeGenConfig(pCtx,&stParamCfg);
    }
    if (*(char *)((int)pCfg + 9) != 0)
    {
        stParamCfg.u8InvDCLK = *(u8 *)((int)pCfg + 0x28);
        stParamCfg.u8InvDE = *(u8 *)((int)pCfg + 0x29);
        stParamCfg.u8InvHSync = *(u8 *)((int)pCfg + 0x2a);
        stParamCfg.u8InvVSync = *(u8 *)((int)pCfg + 0x2b);
        __HalPnlIfSetPolarityConfig(pCtx,&stParamCfg);
    }
    if (*(char *)((int)pCfg + 0xe) != 0)
    {
        bVar1 = DrvPnlOsPadMuxActive();
        if (bVar1)
        {
            a3_00 = DrvPnlOsPadMuxGetMode();
            if ((int)(_gu32PnlDbgLevel << 0x1e) < 0)
            {
                CamOsPrintf("%s %d, get mode (%x) from padmux.dtsi\n",__FUNCTION__,0x23c ,a3_00);
            }
        }
        else
        {
            if ((int)(_gu32PnlDbgLevel << 0x1e) < 0)
            {
                CamOsPrintf("%s %d, use config setting mode %x\n",__FUNCTION__,0x233, 0xff);
            }
            a3_00 = 0xff;
        }
        HalPnlSetChipTop((u8)a3_00);
    }
    if (*(char *)((int)pCfg + 0xc) == 0)
    {
        if (*(char *)((int)pCfg + 8) == 0) goto LAB_0007b234;
        __HalPnlIfUnifiedSetLpllConfig(pCtx,*(unsigned long *)((int)pCfg + 0x24));
    }
    else
    {
        HalPnlUnifiedSetFixedClk(*(unsigned long *)((int)pCfg + 0x34));
    }
    HalPnlResetOdclk(1);
    HalPnlResetOdclk(0);
LAB_0007b234:
    if (*(char *)((int)pCfg + 0xb) != 0)
    {
        HalPnlIfSetOutFormatConfig((u16)*(u32 *)((int)pCfg + 0x30));
    }
    if (*(char *)((int)pCfg + 0xd) != 0)
    {
        stParamCfg.u16SpreadSpectrumStep = *(u16 *)((int)pCfg + 0x38);
        stParamCfg.u16SpreadSpectrumSpan = *(u16 *)((int)pCfg + 0x3a);
        __HalPnlIfSetSSCConfig(&stParamCfg);
    }
    if (*(char *)((int)pCfg + 10) != 0)
    {
        HalPnlUnifiedSetMLSwap(*(u8 *)((int)pCfg + 0x2f));
    }
    HalPnlResetOdclk(1);
    HalPnlResetOdclk(0);
    HalPnlSetChipTop(1);
}

unsigned char HalPnlIfInit(void)
{
    if (gbHwIfInit == 0)
    {
        __memzero(gpPnlCbTbl,0x9c);
        gpPnlCbTbl[0xb].u16CfgSize = 0;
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
    }
    return 1;
}

unsigned char HalPnlIfDeInit(void)
{
    if(gbHwIfInit == 0)
    {
        PNL_ERR("%s %d, HalIf not init\n", __FUNCTION__, 682);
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
    CamOsPrintf("\x1b[1;31m%s %d, Input Param is Empty\n\x1b[m", __FUNCTION__, 697);
    return 0;
}
