#include "cam_os_wrapper.h"
#include "../../../../common/mhal_common.h"
#include "../../../hal/mercury6/pub/Mercury6_reg_isp_3dnr0.h"
#include "../../../hal/mercury6/pub/Mercury6_reg_isp_3dnr1.h"
#include "../../../hal/mercury6/pub/Mercury6_reg_isp_3dnr2.h"
#include "../../../hal/mercury6/pub/Mercury6_reg_isp_3dnr3.h"
#include "../../../hal/mercury6/pub/Mercury6_reg_isp_3dnr4.h"
#include "../../../hal/mercury6/pub/Mercury6_reg_isp_3dnr5.h"
#include "../../../hal/mercury6/pub/Mercury6_reg_isp_af.h"
#include "../../../hal/mercury6/pub/Mercury6_reg_isp_af1.h"
#include "../../../hal/mercury6/pub/Mercury6_reg_isp_alsc.h"
#include "../../../hal/mercury6/pub/Mercury6_reg_isp_bnr.h"
#include "../../../hal/mercury6/pub/Mercury6_reg_isp_bpfc.h"
#include "../../../hal/mercury6/pub/Mercury6_reg_isp_ci.h"
#include "../../../hal/mercury6/pub/Mercury6_reg_isp_ct_spk.h"
#include "../../../hal/mercury6/pub/Mercury6_reg_isp_decomp.h"
#include "../../../hal/mercury6/pub/Mercury6_reg_isp_dpc.h"
#include "../../../hal/mercury6/pub/Mercury6_reg_isp_gain0.h"
#include "../../../hal/mercury6/pub/Mercury6_reg_isp_gain1.h"
#include "../../../hal/mercury6/pub/Mercury6_reg_isp_hdr.h"
#include "../../../hal/mercury6/pub/Mercury6_reg_isp_log.h"
#include "../../../hal/mercury6/pub/Mercury6_reg_isp_lsc.h"
#include "../../../hal/mercury6/pub/Mercury6_reg_isp_mlnr0.h"
#include "../../../hal/mercury6/pub/Mercury6_reg_isp_mlnr1.h"
#include "../../../hal/mercury6/pub/Mercury6_reg_isp_pxl0.h"
#include "../../../hal/mercury6/pub/Mercury6_reg_isp_pxl1.h"
#include "../../../hal/mercury6/pub/Mercury6_reg_isp_rgbir.h"
#include "../../../hal/mercury6/pub/Mercury6_reg_isp_shp.h"
#include "../../../hal/mercury6/pub/Mercury6_reg_isp_sta.h"
#include "../../../hal/mercury6/pub/Mercury6_reg_isp_wdr0.h"
#include "../../../hal/mercury6/pub/Mercury6_reg_isp_wdr1.h"
#include "../../../hal/mercury6/pub/Mercury6_reg_isp_xnr.h"
#include "../../../hal/mercury6/pub/Mercury6_reg_isp_xvr.h"
#include "../../../hal/mercury6/pub/Mercury6_reg_isp_yee0.h"
#include "../../../hal/mercury6/pub/Mercury6_reg_isp_yee1.h"
#include "../../../hal/mercury6/pub/Mercury6_reg_isp_yee2.h"
#include "../../../hal/mercury6/pub/Mercury6_reg_isp_yuv.h"
#include "../../../hal/mercury6/pub/Mercury6_reg_isp0.h"
#include "../../../hal/mercury6/pub/Mercury6_reg_isp1.h"
#include "../../../../cmdq_service/drv/pub/mhal_cmdq.h"
#include "../../../hal/mercury6/pub/hal_isp_af.h"
#include "../../../common/drv_ms_isp_general.h"
#include "../../../../common/hal_isp_cmdq_if.h"
#include "../../../hal/mercury6/pub/hal_isp.h"
#include "../../../hal/mercury6/pub/hal_isp_shadow.h"
#include "../../../../mload/hal/mercury6/inc/hal_mload.h"
#include "../../pub/drv_isp_shadow.h"
#include "../../pub/drv_isp.h"
#include "../../inc/drv_isp_private.h"
#include "../../../hal/mercury6/pub/hal_interrupt_handler.h"
#include "../../inc/isplog.h"
#include "../../../hal/mercury6/inc/hal_clkpad.h"

int DrvIsp_ApplyShadow(ISP_DRV_HANDLE handle, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, ISP_SHAD_ENUM BlkInd);
int DrvIsp_ApplySimpleBayerShadow(ISP_DRV_HANDLE handle, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, ISP_SHAD_ENUM BlkInd);
int DrvIsp_ApplyWdrEfRatio(ISP_DRV_HANDLE handle, u32 nTemp);
int DrvIsp_ApplyDGain(ISP_DRV_HANDLE handle, IQ_WBG_CFG *wbg, u32 u32gain_p0_pre, u32 u32gain_p0, u32 u32gain_p1, u32 u32gain_post);
int DrvIsp_ApplyIspBypassMode(ISP_DRV_HANDLE handle);
int DrvIsp_IsHwPost3DNR(void);
int DrvIsp_HWBufferAllocSize(void);
int DrvIsp_HWBufferAssign(ISP_DRV_HANDLE handle, u32 nMiuAddr, u32 nVirt, u32 nSize, u8 bCacheable);
int DrvIsp_AWB_SwitchHwBuffForHdrPipe(ISP_DRV_HANDLE handle, u8 bLongFrame);
int DrvIsp_Histo_SwitchHwBuffForHdrPipe(ISP_DRV_HANDLE handle, u8 bLongFrame, int idx);
int DrvIsp_GetStatisBufInfo(ISP_DRV_HANDLE handle, IspAllStats_t *pInfo);
int DrvIsp_BufferPtrAssign(ISP_DRV_HANDLE handle, u32 nVirt, IspAllStats_t *pInfo);
int DrvIsp_CopyStatisBufInfo(ISP_DRV_HANDLE handle, IspAllStats_t *pInfo);
MS_BOOL _DrvIsp_IsFrameMode(IspInOutMode_e eMode);
int DrvIsp_InOutModeConfig(ISP_DRV_HANDLE handle, IspInOutAttr_t *ptIspInOutAttr);
void DrvIsp_ConfigAckTie1(ISP_DRV_HANDLE handle, MS_BOOL bEn);
int DrvIsp_ConfigIspPipeSrcMux(ISP_DRV_HANDLE handle, unsigned int nPipe, unsigned int nAffId, unsigned int nVcCh);
void DrvIsp_IspMaskIntAll(ISP_DRV_HANDLE handle);
IspCmdqIf_t *DrvIsp_ChangeCmdqIF(ISP_DRV_HANDLE handle, IspCmdqIf_t *pNew);
void DrvIsp_ClrCmdqIrq(ISP_DRV_HANDLE handle, u32 u32Event);
void DrvIsp_MaskCmdqIrq(ISP_DRV_HANDLE handle, u32 u32Event, MS_BOOL bEn);
void DrvIsp_ForceCmdqIrq(ISP_DRV_HANDLE handle, u32 u32Event, MS_BOOL bEn);
void DrvIsp_PollCmdqIrq(ISP_DRV_HANDLE handle, u32 u32Event, u32 u32PollTime);
u32 DrvIsp_GetCmdqBuffSizePerFrame(void);
int DrvIsp_GetIspCmdqTrigBusId(ISP_DRV_HANDLE handle, IspCmdqIrqEvent_e eIrqEvent);
int DrvIsp_RegisterCallback(ISP_DRV_HANDLE handle, IspCbType_e eID, DrvIspCallback fpCB, void *pData);
ISP_DRV_HANDLE DrvIsp_GetHandle(void);
ISP_DRV_HANDLE DrvIsp_Open(void);
void DrvIsp_Close(ISP_DRV_HANDLE handle);
int DrvIsp_Resume(void);
int DrvIsp_Suspend(void);
int DrvIsp_PowerOn(ISP_DRV_HANDLE handle, u8 FrameModeEn);
int DrvIsp_PowerOff(ISP_DRV_HANDLE handle, u8 FrameModeEn);
int DrvIsp_PowerOffYuvPipe(ISP_DRV_HANDLE handle);
int DrvIsp_ResetIp(ISP_DRV_HANDLE handle, u32 nResetIpFlag);
int DrvIsp_InitHw(ISP_DRV_HANDLE handle);
int DrvIsp_InitSwIfWdma(ISP_DRV_HANDLE handle);
int DrvIsp_DeinitSwIfWdma(ISP_DRV_HANDLE handle);
s32 DrvIsp_GetClockIdxByRate(u32 u32Clk);
void DrvIsp_SetClockRate(u32 u32Clk);
u32 DrvIsp_GetDefaultClock(u32 *pu32DefClkIdx);
u32 DrvIsp_GetClockRateByIdx(u32 u32ClkIdx);
u32 DrvIsp_GetSupportClockNum(void);
int DrvIsp_3A_StatisticConfig(ISP_DRV_HANDLE handle, IspInOutAttr_t *ptIspInOutAttr);
int DrvIsp_3A_StatisticDisable(ISP_DRV_HANDLE handle);
int DrvIsp_StatisticsMloadMiuSel(ISP_DRV_HANDLE handle, u16 statistics_mload_miu_sel);
int DrvIsp_Statistics1MiuSel(ISP_DRV_HANDLE handle, u16 statistics1_miu_sel);
int DrvIsp_ReadWDRTbl(ISP_DRV_HANDLE handle, HalIspRegShadow_t *pIspShd, ISP_SHAD_ENUM BlkInd);
int DrvIsp_SetAeWin(ISP_DRV_HANDLE handle, ISP_AE_WIN *pAeWin, const RECT_t *pCropRect, const RECT_t *pCropMax);
int DrvIsp_SetAwbWin(ISP_DRV_HANDLE handle, ISP_AWB_WIN *pAwbWin, const RECT_t *pCropRect, const RECT_t *pCropMax);
inline int DrvIsp_SetHistoAttr(ISP_DRV_HANDLE handle, u32 InWidth, u32 InHeight, ISP_HISTO_ATTR *pAttr, ISP_HISTO_WIN *pStaWin);
int DrvIsp_SetHistoWins(ISP_DRV_HANDLE handle, ISP_HISTO_WIN *pHistoWin, int idx);
int DrvIsp_GetHistoWins(ISP_DRV_HANDLE handle, ISP_HISTO_WIN *pHistoWin, int idx);
int DrvIsp_SetAfROIMode(ISP_DRV_HANDLE handle, ISP_AF_ROI_MODE mode, u32 vertical_block_number);
int DrvIsp_GetAfROIMode(ISP_DRV_HANDLE handle, volatile ISP_AF_ROI_MODE *pmode, u32 *pvertical_block_number);
int DrvIsp_SetAfYParam(ISP_DRV_HANDLE handle, u8 r, u8 g, u8 b);
int DrvIsp_GetAfYParam(ISP_DRV_HANDLE handle, u8 *r, u8 *g, u8 *b);
int DrvIsp_SetAfSource(ISP_DRV_HANDLE handle, u8 *source);
int DrvIsp_GetAfSource(ISP_DRV_HANDLE handle, u8 *select);
int DrvIsp_SetAfWin(ISP_DRV_HANDLE handle, const ISP_AF_WIN *pAfWin, int idx, u32 nWidth, u32 nHeight);
int DrvIsp_GetAfWin(ISP_DRV_HANDLE handle, ISP_AF_WIN *pAfWin, int idx);
int DrvIsp_SetAfFilterAttr(ISP_DRV_HANDLE handle, const ISP_AF_FILTER_ATTR *paf_filter_attr);
int DrvIsp_GetAfFilterAttr(ISP_DRV_HANDLE handle, volatile ISP_AF_FILTER_ATTR *paf_filter_attr);
int DrvIsp_SetAfFilterSq(ISP_DRV_HANDLE handle, const ISP_AF_FILTERSQ *paf_filtersq);
int DrvIsp_GetAfFilterSq(ISP_DRV_HANDLE handle, volatile ISP_AF_FILTERSQ *paf_filtersq);
int DrvIsp_SetAfPreFilter(ISP_DRV_HANDLE handle, const ISP_AF_PRE_FILTER *pData);
int DrvIsp_GetAfPreFilter(ISP_DRV_HANDLE handle, volatile ISP_AF_PRE_FILTER *pData);
int DrvIsp_SetAfYMap(ISP_DRV_HANDLE handle, const ISP_AF_YMAP *pData);
int DrvIsp_GetAfYMap(ISP_DRV_HANDLE handle, volatile ISP_AF_YMAP *pData);
int DrvIsp_SetAfLdg(ISP_DRV_HANDLE handle, const ISP_AF_LDG *pData);
int DrvIsp_GetAfLdg(ISP_DRV_HANDLE handle, volatile ISP_AF_LDG *pData);
int DrvIsp_3DNR_PV_Enable(ISP_DRV_HANDLE handle);
int DrvIsp_IMI_Enable(ISP_DRV_HANDLE handle, MS_BOOL bIMI_En, u32 nMiuAddr);
int DrvIsp_IMI_ReservedSize(void);
int DrvIsp_IMI_GetWidthLimit(void);
int DrvIsp_DNREngineParallelMode(ISP_DRV_HANDLE handle, MS_BOOL enable);
int DrvIsp_DNREngineClockEnable(ISP_DRV_HANDLE handle, u32 dnr_engine, MS_BOOL dnr_enable);
int DrvIsp_DNREngineSoftwareResetFor1stFrame(ISP_DRV_HANDLE handle, u32 dnr_engine, MS_BOOL dnr_enable);
int DrvIsp_DNREngineEnable(ISP_DRV_HANDLE handle, u32 dnr_engine, MS_BOOL dnr_enable);
int DrvIsp_DNREngineInit(ISP_DRV_HANDLE handle, u32 dnr_engine, IspDNRAttr_t *DnrAttr);
int DrvIsp_Init_Cfg_CameraOpen(ISP_DRV_HANDLE handle, u16 u16Width, u16 u16Height, u8 u8RotationEnable);
int DrvIsp_DNREngineDeInit(ISP_DRV_HANDLE handle, u32 dnr_engine);
int DrvIsp_HDRReadDynamicAlign(ISP_DRV_HANDLE handle, u32 dnr_engine, u16 *pdnr_iq_dynamic_est);
int DrvIsp_DNRReadIQNoiseEst(ISP_DRV_HANDLE handle, u32 dnr_engine, u16 *pdnr_iq_noise_est, u16 *pSrcNE);
int DrvIsp_DNRMIUSel(ISP_DRV_HANDLE handle, u32 dnr_engine, u16 dnr_miu_sel);
u32 DrvIsp_3DNR_CalRefBufSize(IspDNRAttr_t *ptDnrAttr);
u32 DrvIsp_3DNR_CalHistBufSize(IspDNRAttr_t *ptDnrAttr);
int DrvIsp_ROTSetFramePeriod(ISP_DRV_HANDLE handle, u32 frame_period_by_us, u16 u16InWidth, u16 u16InHeight);
MS_BOOL DrvIsp_RotEngineIsEnable(IspRotationType_e eRotDirection);
int DrvIsp_ROTEngineInit(ISP_DRV_HANDLE handle, IspROTAttr_t *RotAttr);
int DrvIsp_ROTEngineDeInit(ISP_DRV_HANDLE handle);
u32 DrvIsp_MotionCalBufSize(u32 u32InWidth, u32 u32InHeight);
u8 DrvIsp_MotionRdmaGetMiuReqNum(void);
int DrvIsp_MotionEngineInit(ISP_DRV_HANDLE handle, IspMotionAttr_t *pMotionAttr);
int DrvIsp_MotionEngineDeInit(ISP_DRV_HANDLE handle);
inline MS_BOOL DrvIsp_NE_IsSupported(void);
u32 DrvIsp_NE_CalBufSize(void);
int DrvIsp_NE_EngineInit(ISP_DRV_HANDLE handle, IspROTAttr_t *RotAttr, IspMotionAttr_t *pMotionAttr);
int DrvIsp_NE_EngineDeInit(ISP_DRV_HANDLE handle);
void DrvIsp_WDRSetWdrMloadBuffer(ISP_DRV_HANDLE handle, u32 u32Buffer);
void DrvIsp_WDRSetWdrGlobalSize(ISP_DRV_HANDLE handle, u16 u16Width, u16 u16Height);
void DrvIsp_WDRSetWdrLocalSize(ISP_DRV_HANDLE handle, u16 u16Width, u16 u16Height);
void DrvIsp_WDRSetWdrLocalSizeEX(ISP_DRV_HANDLE handle, u16 u16Width, u16 u16Height, u8 u8BoxNum, u8 u8BoxToWinRatio);
int DrvIsp_WDRReadDefogStatic(ISP_DRV_HANDLE handle, u16 *pdefog_statis);
int DrvIsp_WDRMultipleFrameEnable(ISP_DRV_HANDLE handle, MS_BOOL bEnable);
void DrvIsp_SaveDebugValue(ISP_DRV_HANDLE handle, u16 value);
unsigned int DrvIsp_GetYuvPipeId(void);
unsigned int DrvIsp_Vif_GetHdrChOffset(void);
unsigned int DrvIsp_Vif_GetInputMask(ISP_DRV_HANDLE handle);
u32 DrvIsp_Vif_InputMask(ISP_DRV_HANDLE handle, u32 ch, u32 OnOff);
u32 DrvIsp_GetIspInputMask(ISP_DRV_HANDLE handle, u32 ch);
u32 DrvIsp_SetIspInputMask(ISP_DRV_HANDLE handle, u32 ch, u32 OnOff, MS_BOOL bShadow);
int DrvIsp_SetWdrClk(ISP_DRV_HANDLE handle, u32 OnOff);
int DrvIsp_ShowIspInfo(ISP_DRV_HANDLE handle, char *sBuf, u32 nStrLen);
int DrvIspEnableHwRegShadow(ISP_DRV_HANDLE handle, unsigned int channel, MS_BOOL enable);
int DrvIsp_HDREnable(ISP_DRV_HANDLE handle, MS_BOOL enable);
int DrvIsp_AWB_StatsEnable(ISP_DRV_HANDLE handle, MS_BOOL enable);
int DrvIsp_AWB_GetStatsEnable(ISP_DRV_HANDLE handle, MS_BOOL *penable);
int DrvIsp_AWB_SourceSelect(ISP_DRV_HANDLE handle, ISP_AWB_SOURCE_SELECT eSource);
int DrvIsp_AWB_GetSourceSelect(ISP_DRV_HANDLE handle, ISP_AWB_SOURCE_SELECT *peSource);
int DrvIsp_AWB_StatisticConfigHDR(ISP_DRV_HANDLE handle, IspInOutAttr_t *ptIspInOutAttr, ISP_AWB_SOURCE_SELECT eAwbSrcSel);
int DrvIsp_Histo_StatsEnable(ISP_DRV_HANDLE handle, MS_BOOL enable, int idx);
int DrvIsp_Histo_GetStatsEnable(ISP_DRV_HANDLE handle, MS_BOOL *penable, int idx);
int DrvIsp_Histo_GetSourceSelect(ISP_DRV_HANDLE handle, ISP_HISTO_SOURCE_SELECT *peSource, int idx);
int DrvIsp_Histo_StatisticConfigHDR(ISP_DRV_HANDLE handle, IspInOutAttr_t *ptIspInOutAttr, ISP_HISTO_SOURCE_SELECT eHistoSrcSel, int idx);
u32 DrvIsp_GetDbgRotBaseAddr(ISP_DRV_HANDLE handle);
u32 DrvIsp_GetDbgInputLineCnt(ISP_DRV_HANDLE handle);
void DrvIsp_Dump_Reg(u16 BankNo);
u32 DrvIsp_GetSensorFrameCount(void);
u8 DrvIsp_ReadDramId(void);
u16 DrvIsp_ReadResolutionId(void);
MS_BOOL DrvIsp_CheckChipCapability(u32 u32Width, u32 u32Height);
MS_BOOL DrvIsp_CheckHdrCapability(void);
MS_BOOL DrvIsp_CheckRotationCapability(IspRotationType_e eRotDirection);
MS_BOOL DrvIsp_CheckLineBufferCapability(u32 InWidth, u32 *nLimitWidth);
u16 DrvIsp_GetVpeCmdqFenceId(void);
u8 DrvIsp_ROT_GetMiuReqNum(void);
void DrvIsp_RDMA_GetMiuReqParam(u32 nWidth, u32 nHeight, u8 *pMiuReqThrd, u8 *pMiuReqMax);
void DrvIsp_WDMA_GetMiuReqParam(u16 nNode, u16 nIsRingMode, u16 nIsAutoMode, u8 *pMiuReqThrd, u8 *pMiuReqMax);


static drv_isp_handle g_IspHandle;

int DrvIsp_ApplyShadow(ISP_DRV_HANDLE handle, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, ISP_SHAD_ENUM BlkInd)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    IspShdStage_e eStage = eIspShdInit;

    switch (BlkInd)
    {
    case SHAD_DECOMP:
        HalIsp_ApplyDECOMP(isp->hal, pIspShd, pIspShdPerFrame, eStage);
        break;
    case SHAD_NR3D:
        HalIsp_Apply3DNR(isp->hal, pIspShd, pIspShdPerFrame, eStage, 0);
        break;
    case SHAD_NR3D_P1:
        HalIsp_Apply3DNR(isp->hal, pIspShd, pIspShdPerFrame, eStage, 1);
        break;
    case SHAD_FPN:
        HalIsp_ApplyFPN(isp->hal, pIspShd, pIspShdPerFrame, eStage);
        break;
    case SHAD_FPN_P1:
        HalIsp_ApplyFPNP1(isp->hal, pIspShd, pIspShdPerFrame, eStage);
        break;
    case SHAD_OBC:
        HalIsp_ApplyOBC(isp->hal, pIspShd, pIspShdPerFrame, eStage);
        HalIsp_ApplyOBC_b(isp->hal, pIspShd, pIspShdPerFrame, eStage);
        break;
    case SHAD_OBC_P1:
        HalIsp_ApplyOBCP1(isp->hal, pIspShd, pIspShdPerFrame, eStage);
        break;
    case SHAD_GAMA_16to16_ISP:
        HalIsp_ApplyGAMA16to16ISP(isp->hal, pIspShd, pIspShdPerFrame, eStage);
        break;
    case SHAD_GAMA_C2C_P1_ISP:
        HalIsp_ApplyGAMAC2C_P1(isp->hal, pIspShd, pIspShdPerFrame, eStage);
        break;
    case SHAD_LSC:
        HalIsp_ApplyLSC(isp->hal, pIspShd, pIspShdPerFrame, eStage);
        break;
    case SHAD_LSC_P1:
        HalIsp_ApplyLSCP1(isp->hal, pIspShd, pIspShdPerFrame, eStage);
        break;
    case SHAD_ALSC:
        HalIsp_ApplyALSC(isp->hal, pIspShd, pIspShdPerFrame, eStage);
        break;
    case SHAD_ALSC_P1:
        HalIsp_ApplyALSCP1(isp->hal, pIspShd, pIspShdPerFrame, eStage);
        break;
    case SHAD_HDR:
        HalIsp_ApplyHDR(isp->hal, pIspShd, pIspShdPerFrame, eStage);
        break;
    case SHAD_DPC:
        HalIsp_ApplyDPC(isp->hal, pIspShd, pIspShdPerFrame, eStage);
        break;
    case SHAD_GE:
        HalIsp_ApplyGE(isp->hal, pIspShd, pIspShdPerFrame, eStage);
        break;
    case SHAD_ANTICT:
        HalIsp_ApplyANTICT(isp->hal, pIspShd, pIspShdPerFrame, eStage);
        break;
    case SHAD_RGBIR:
        HalIsp_ApplyRGBIR(isp->hal, pIspShd, pIspShdPerFrame, eStage);
        break;
    case SHAD_WDRLOC:
        HalIsp_ApplyWDR_LOC(isp->hal, pIspShd, pIspShdPerFrame, eStage);
        break;
    case SHAD_SpikeNR:
        HalIsp_ApplySpikeNR(isp->hal, pIspShd, pIspShdPerFrame, eStage);
        break;
    case SHAD_SDC:
        HalIsp_ApplySDC(isp->hal, pIspShd, pIspShdPerFrame, eStage);
        break;
    case SHAD_DM:
        HalIsp_ApplyDM(isp->hal, pIspShd, pIspShdPerFrame, eStage);
        break;
    case SHAD_CCM:
        HalIsp_ApplyCCM(isp->hal, pIspShd, pIspShdPerFrame, eStage);
        break;
    case SHAD_HSV:
        HalIsp_ApplyHSV(isp->hal, pIspShd, pIspShdPerFrame, eStage);
        break;
    case SHAD_GAMA_C2A_ISP:
        HalIsp_ApplyGammaC2A(isp->hal, pIspShd, pIspShdPerFrame, eStage);
        break;
    case SHAD_R2Y:
        HalIsp_ApplyR2Y(isp->hal, pIspShd, pIspShdPerFrame, eStage);
        break;
    case SHAD_WDRTBL:
        HalIsp_ApplyWDRTbl(isp->hal, pIspShd, pIspShdPerFrame, eStage);
        break;
    case SHAD_NR3D_NE:
        HalIsp_Apply3DNR_NE(isp->hal, pIspShd, pIspShdPerFrame, eStage, 0);
        break;
    case SHAD_NR3D_NE_P1:
        HalIsp_Apply3DNR_NE(isp->hal, pIspShd, pIspShdPerFrame, eStage, 1);
        break;
    case SHAD_XNR:
        HalIsp_ApplyXNR(isp->hal, pIspShd, pIspShdPerFrame, eStage);
        break;
    case SHAD_YEE:
        HalIsp_ApplyYEE(isp->hal, pIspShd, pIspShdPerFrame, eStage);
        break;
    case SHAD_SIIR:
        HalIsp_ApplySIIR(isp->hal, pIspShd, pIspShdPerFrame, eStage);
        break;
    case SHAD_PFC:
        HalIsp_ApplyPFC(isp->hal, pIspShd, pIspShdPerFrame, eStage);
        break;
    case SHAD_ADJUV:
        HalIsp_ApplyADJ_UV(isp->hal, pIspShd, pIspShdPerFrame, eStage);
        break;
    case SHAD_MXNR:
        HalIsp_ApplyMXNR(isp->hal, pIspShd, pIspShdPerFrame, eStage);
        break;
    case SHAD_YUVGAMA:
        HalIsp_ApplyYUV_GAMA(isp->hal, pIspShd, pIspShdPerFrame, eStage);
        break;
    case SHAD_YCUVM10:
        HalIsp_ApplyYCUVM10(isp->hal, pIspShd, pIspShdPerFrame, eStage);
        break;
    case SHAD_COLORTRANS:
        HalIsp_ApplyCOLOR_TRANS(isp->hal, pIspShd, pIspShdPerFrame, eStage);
        break;
    case SHAD_GAMA_16to12:
        HalIsp_ApplyGAMA16to12(isp->hal, pIspShd, pIspShdPerFrame, eStage);
        break;
    case SHAD_BNR:
        HalIsp_ApplyBNR(isp->hal, pIspShd, pIspShdPerFrame, eStage);
        break;
    case SHAD_GNR:
        HalIsp_ApplyGNR(isp->hal, pIspShd, pIspShdPerFrame, eStage);
        break;
    case SHAD_UVM:
        HalIsp_ApplyUVM(isp->hal, pIspShd, pIspShdPerFrame, eStage);
        break;
    default:
        break;
    }

    return 0;
}
EXPORT_SYMBOL(DrvIsp_ApplyShadow);

int DrvIsp_ApplySimpleBayerShadow(ISP_DRV_HANDLE handle, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, ISP_SHAD_ENUM BlkInd)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    IspShdStage_e eStage = eIspShdInit;

    switch (BlkInd)
    {
    case SHAD_NR3D:
        HalIsp_Apply3DNR(isp->hal, pIspShd, pIspShdPerFrame, eStage, 0);
        break;
    case SHAD_OBC:
        HalIsp_ApplyOBC(isp->hal, pIspShd, pIspShdPerFrame, eStage);
        HalIsp_ApplyOBC_b(isp->hal, pIspShd, pIspShdPerFrame, eStage);
        break;
    case SHAD_WDRLOC:
        HalIsp_ApplyWDR_LOC(isp->hal, pIspShd, pIspShdPerFrame, eStage);
        break;
    case SHAD_DM:
        HalIsp_ApplyDM(isp->hal, pIspShd, pIspShdPerFrame, eStage);
        break;
    case SHAD_CCM:
        HalIsp_ApplyCCM(isp->hal, pIspShd, pIspShdPerFrame, eStage);
        break;
    case SHAD_HSV:
        HalIsp_ApplyHSV(isp->hal, pIspShd, pIspShdPerFrame, eStage);
        break;
    case SHAD_GAMA_C2A_ISP:
        HalIsp_ApplyGammaC2A(isp->hal, pIspShd, pIspShdPerFrame, eStage);
        break;
    case SHAD_YEE:
        HalIsp_ApplyYEE(isp->hal, pIspShd, pIspShdPerFrame, eStage);
        break;
    case SHAD_BNR:
        HalIsp_ApplyBNR(isp->hal, pIspShd, pIspShdPerFrame, eStage);
        break;
    case SHAD_GNR:
        HalIsp_ApplyGNR(isp->hal, pIspShd, pIspShdPerFrame, eStage);
        break;
    default:
        break;
    }

    return 0;
}
EXPORT_SYMBOL(DrvIsp_ApplySimpleBayerShadow);

int DrvIsp_ApplyWdrEfRatio(ISP_DRV_HANDLE handle, u32 nTemp)
{
    return 0;
}
EXPORT_SYMBOL(DrvIsp_ApplyWdrEfRatio);

int DrvIsp_ApplyDGain(ISP_DRV_HANDLE handle, IQ_WBG_CFG *wbg, u32 u32gain_p0_pre, u32 u32gain_p0, u32 u32gain_p1, u32 u32gain_post)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE *hnd = isp->hal;
    int enable0 = (u32gain_p0_pre != 0) ? 1 : 0;
    int enable1 = (u32gain_p0 != 0) ? 1 : 0;

    ISP_IQ_WBG_Cfg(hnd, wbg);
    ISP_AE_SetDgain(hnd, enable0, u32gain_p0_pre, enable1, u32gain_p0);
    ISP_AE_SetDgain_P1(hnd, 1, u32gain_p1);
    ISP_AE_SetDgain_Post(hnd, 1, u32gain_post);
    return 0;
}
EXPORT_SYMBOL(DrvIsp_ApplyDGain);

int DrvIsp_ApplyIspBypassMode(ISP_DRV_HANDLE handle)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE *hnd = isp->hal;

    return HalIsp_ApplyIspBypassMode(hnd);
}
EXPORT_SYMBOL(DrvIsp_ApplyIspBypassMode);

int DrvIsp_IsHwPost3DNR(void)
{
    return HalIsp_IsHwPost3DNR();
}
EXPORT_SYMBOL(DrvIsp_IsHwPost3DNR);

int DrvIsp_HWBufferAllocSize(void)
{
    return HalIsp_HwStatisticsMemSize();
}
EXPORT_SYMBOL(DrvIsp_HWBufferAllocSize);

int DrvIsp_HWBufferAssign(ISP_DRV_HANDLE handle, u32 nMiuAddr, u32 nVirt, u32 nSize, u8 bCacheable)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;

    isp->ptHwStatisticsIpBuf.virt = (void *)((nVirt + 15) & ~15);
    isp->ptHwStatisticsIpBuf.phys = (nMiuAddr + 15) & ~15;

    HalIsp_HwStatisticsBuffAddrAssign(isp->hal, isp->ptHwStatisticsIpBuf.virt, isp->ptHwStatisticsIpBuf.phys);

    return 0;
}
EXPORT_SYMBOL(DrvIsp_HWBufferAssign);

int DrvIsp_AWB_SwitchHwBuffForHdrPipe(ISP_DRV_HANDLE handle, u8 bLongFrame)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;

    if (isp->ptHwStatisticsIpBuf.virt == NULL)
    {
        if (IspLogGetEn() & 0x2)
            CamOsPrintf("%s, line:%d error!\n", __FUNCTION__, 307);
        return -1;
    }

    ISP_AWB_SetStatsBuf(isp->hal, isp->ptHwStatisticsIpBuf.phys + HalIsp_HwStatisticsGetOffsetAWB(bLongFrame ? 0 : 1));
    return 0;
}
EXPORT_SYMBOL(DrvIsp_AWB_SwitchHwBuffForHdrPipe);

int DrvIsp_Histo_SwitchHwBuffForHdrPipe(ISP_DRV_HANDLE handle, u8 bLongFrame, int idx)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;

    if (isp->ptHwStatisticsIpBuf.virt == NULL)
    {
        if (IspLogGetEn() & 0x2)
            CamOsPrintf("%s, line:%d error!\n", __FUNCTION__, 324);
        return -1;
    }

    ISP_HISTO_SetStatsBuf(isp->hal, isp->ptHwStatisticsIpBuf.phys + HalIsp_HwStatisticsGetOffsetHisto(bLongFrame ? 0 : 2));
    return 0;
}
EXPORT_SYMBOL(DrvIsp_Histo_SwitchHwBuffForHdrPipe);

int DrvIsp_GetStatisBufInfo(ISP_DRV_HANDLE handle, IspAllStats_t *pInfo)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;

    if (isp == NULL || pInfo == NULL)
        return -1;

    pInfo->pAE0 = (void *)HalIsp_HwStatisticsGetBuffInfoAE(isp->hal, 0);
    pInfo->pAE1 = (void *)HalIsp_HwStatisticsGetBuffInfoAE(isp->hal, 1);
    pInfo->pAWB = (void *)HalIsp_HwStatisticsGetBuffInfoAWB(isp->hal, 0);
    pInfo->pHisto0 = (void *)HalIsp_HwStatisticsGetBuffInfoHisto(isp->hal, 0);
    pInfo->pHisto1 = (void *)HalIsp_HwStatisticsGetBuffInfoHisto(isp->hal, 1);
    pInfo->pAF = (void *)HalIsp_HwStatisticsGetBuffInfoAF(isp->hal, 0);
    pInfo->pAWB_short_frame = (void *)HalIsp_HwStatisticsGetBuffInfoAWB(isp->hal, 1);
    pInfo->pHisto0_Short_Frame = (void *)HalIsp_HwStatisticsGetBuffInfoHisto(isp->hal, 2);
    pInfo->pRGBIR = (void *)HalIsp_HwStatisticsGetBuffInfoRGBIR(isp->hal, 0);
    pInfo->pNE = (void *)HalIsp_HwStatisticsGetBuffInfoNE(isp->hal, 0);

    return 0;
}
EXPORT_SYMBOL(DrvIsp_GetStatisBufInfo);

int DrvIsp_BufferPtrAssign(ISP_DRV_HANDLE handle, u32 nVirt, IspAllStats_t *pInfo)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    u32 virt = (nVirt + 15) & ~15;

    if (pInfo == NULL)
        return -1;

    pInfo->pAE0 = HalIsp_HwStatisticsGetBuffInfoAE(isp->hal, 0) ? (void *)(virt + HalIsp_HwStatisticsGetOffsetAE(0)) : NULL;
    pInfo->pAE1 = HalIsp_HwStatisticsGetBuffInfoAE(isp->hal, 1) ? (void *)(virt + HalIsp_HwStatisticsGetOffsetAE(1)) : NULL;
    pInfo->pAWB = HalIsp_HwStatisticsGetBuffInfoAWB(isp->hal, 0) ? (void *)(virt + HalIsp_HwStatisticsGetOffsetAWB(0)) : NULL;
    pInfo->pHisto0 = HalIsp_HwStatisticsGetBuffInfoHisto(isp->hal, 0) ? (void *)(virt + HalIsp_HwStatisticsGetOffsetHisto(0)) : NULL;
    pInfo->pHisto1 = HalIsp_HwStatisticsGetBuffInfoHisto(isp->hal, 1) ? (void *)(virt + HalIsp_HwStatisticsGetOffsetHisto(1)) : NULL;
    pInfo->pAF = HalIsp_HwStatisticsGetBuffInfoAF(isp->hal, 0) ? (void *)(virt + HalIsp_HwStatisticsGetOffsetAF(0)) : NULL;
    pInfo->pAWB_short_frame = HalIsp_HwStatisticsGetBuffInfoAWB(isp->hal, 1) ? (void *)(virt + HalIsp_HwStatisticsGetOffsetAWB(1)) : NULL;
    pInfo->pHisto0_Short_Frame = HalIsp_HwStatisticsGetBuffInfoHisto(isp->hal, 2) ? (void *)(virt + HalIsp_HwStatisticsGetOffsetHisto(2)) : NULL;
    pInfo->pRGBIR = HalIsp_HwStatisticsGetBuffInfoRGBIR(isp->hal, 0) ? (void *)(virt + HalIsp_HwStatisticsGetOffsetRGBIR(0)) : NULL;
    pInfo->pNE = HalIsp_HwStatisticsGetBuffInfoNE(isp->hal, 0) ? (void *)(virt + HalIsp_HwStatisticsGetOffsetNE(0)) : NULL;

    return 0;
}
EXPORT_SYMBOL(DrvIsp_BufferPtrAssign);

int DrvIsp_CopyStatisBufInfo(ISP_DRV_HANDLE handle, IspAllStats_t *pInfo)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;

    if (isp == NULL || pInfo == NULL)
        return -1;

    {
        u32 u32TempBuff;
        u32 u32TempSize;

        u32TempBuff = HalIsp_HwStatisticsGetBuffInfoAE(isp->hal, 0);
        u32TempSize = HalIsp_HwStatisticsGetSizeAE();
        if (u32TempBuff && u32TempSize)
            memcpy(pInfo->pAE0, (void *)u32TempBuff, u32TempSize);

        u32TempBuff = HalIsp_HwStatisticsGetBuffInfoHisto(isp->hal, 0);
        u32TempSize = HalIsp_HwStatisticsGetSizeHisto();
        if (u32TempBuff && u32TempSize)
            memcpy(pInfo->pHisto0, (void *)u32TempBuff, u32TempSize);

        u32TempBuff = HalIsp_HwStatisticsGetBuffInfoHisto(isp->hal, 1);
        u32TempSize = HalIsp_HwStatisticsGetSizeHisto();
        if (u32TempBuff && u32TempSize)
            memcpy(pInfo->pHisto1, (void *)u32TempBuff, u32TempSize);

        u32TempBuff = HalIsp_HwStatisticsGetBuffInfoHisto(isp->hal, 2);
        u32TempSize = HalIsp_HwStatisticsGetSizeHisto();
        if (u32TempBuff && u32TempSize)
            memcpy(pInfo->pHisto0_Short_Frame, (void *)u32TempBuff, u32TempSize);

        u32TempBuff = HalIsp_HwStatisticsGetBuffInfoAWB(isp->hal, 0);
        u32TempSize = HalIsp_HwStatisticsGetSizeAWB();
        if (u32TempBuff && u32TempSize)
            memcpy(pInfo->pAWB, (void *)u32TempBuff, u32TempSize);

        u32TempBuff = HalIsp_HwStatisticsGetBuffInfoAF(isp->hal, 0);
        u32TempSize = HalIsp_HwStatisticsGetSizeAF();
        if (u32TempBuff && u32TempSize)
            memcpy(pInfo->pAF, (void *)u32TempBuff, u32TempSize);

        u32TempBuff = HalIsp_HwStatisticsGetBuffInfoAWB(isp->hal, 1);
        u32TempSize = HalIsp_HwStatisticsGetSizeAWB();
        if (u32TempBuff && u32TempSize)
            memcpy(pInfo->pAWB_short_frame, (void *)u32TempBuff, u32TempSize);

        u32TempBuff = HalIsp_HwStatisticsGetBuffInfoRGBIR(isp->hal, 0);
        u32TempSize = HalIsp_HwStatisticsGetSizeRGBIR();
        if (u32TempBuff && u32TempSize)
            memcpy(pInfo->pRGBIR, (void *)u32TempBuff, u32TempSize);

        u32TempBuff = HalIsp_HwStatisticsGetBuffInfoNE(isp->hal, 0);
        u32TempSize = HalIsp_HwStatisticsGetSizeNE();
        if (u32TempBuff && u32TempSize)
            memcpy(pInfo->pNE, (void *)u32TempBuff, u32TempSize);
    }

    return 0;
}
EXPORT_SYMBOL(DrvIsp_CopyStatisBufInfo);

MS_BOOL _DrvIsp_IsFrameMode(IspInOutMode_e eMode)
{
    MS_BOOL nRet = 0;

    if (eMode == eIspInOutMode_FrameModeNoHDR || eMode == eIspInOutMode_FrameModeHDR
        || eMode == eIspInOutMode_FrameModeYuv)
        nRet = 1;

    return nRet;
}

int DrvIsp_InOutModeConfig(ISP_DRV_HANDLE handle, IspInOutAttr_t *ptIspInOutAttr)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    if (isp == NULL || hal == NULL || ptIspInOutAttr == NULL)
        return -1;

    {
        ISP_CROP_WIN tIspCropWin;
        IspBayerSclCfg_t tBSCfg;
        ISP_PIPE_e eIsp_Pipe = ISP_PIPE_0;

        if (ptIspInOutAttr->bIsDomainYUV && !_DrvIsp_IsFrameMode(ptIspInOutAttr->eMode))
            eIsp_Pipe = ISP_GetYuvPipeId();

        ISP_SenBayerFmt(hal, eIsp_Pipe, ptIspInOutAttr->eSnrBayerID);

        ISP_SenDataType(hal, eIsp_Pipe, ptIspInOutAttr->bIsDomainYUV ? SEN_DATATYPE_YUV : SEN_DATATYPE_BAYER);

        ISP_InputImageResolution(hal, eIsp_Pipe, ptIspInOutAttr->u16InWidth - 1, ptIspInOutAttr->u16InHeight - 1);

        tIspCropWin.x_start = ptIspInOutAttr->tCrop.x;
        tIspCropWin.y_start = ptIspInOutAttr->tCrop.y;
        tIspCropWin.width = ptIspInOutAttr->tCrop.w;
        tIspCropWin.height = ptIspInOutAttr->tCrop.h;
        ISP_SetISPCrop(hal, eIsp_Pipe, tIspCropWin);

        if ((ptIspInOutAttr->eIspRotType == eIspRotationType_90 || ptIspInOutAttr->eIspRotType == eIspRotationType_270
             || ptIspInOutAttr->eIspRotType == eIspRotationType_90_Mirror || ptIspInOutAttr->eIspRotType == eIspRotationType_270_Mirror)
            && ptIspInOutAttr->bIsPost3DNR)
        {
            ISP_SetIspOutputLineCountInt(hal, eIsp_Pipe, ptIspInOutAttr->tCrop.w);
        }
        else
            ISP_SetIspOutputLineCountInt(hal, eIsp_Pipe, ptIspInOutAttr->tCrop.h);

        ISP_SetLineCountInt0(hal, ptIspInOutAttr->tCrop.h);

        if (ptIspInOutAttr->bIsDomainYUV)
            ISP_SenYCOrder(hal, eIsp_Pipe, ptIspInOutAttr->eYuvOrder);

        memset(&tBSCfg, 0, sizeof(IspBayerSclCfg_t));
        ISP_SetBayerScaler(hal, eIsp_Pipe, &tBSCfg);

        ISP_ICPASync(hal, eIsp_Pipe, ptIspInOutAttr->bForceIspSclAckEnable);

        ISP_EnableISP_HDR(hal, ptIspInOutAttr->bIsEnableHdrPipe);

        if (ptIspInOutAttr->bIsEnableHdrPipe)
        {
            ISP_SenBayerFmt(hal, ISP_PIPE_1, ptIspInOutAttr->eSnrBayerID);

            ISP_SenDataType(hal, ISP_PIPE_1, ptIspInOutAttr->bIsDomainYUV ? SEN_DATATYPE_YUV : SEN_DATATYPE_BAYER);

            ISP_InputImageResolution(hal, ISP_PIPE_1, ptIspInOutAttr->u16InWidth - 1, ptIspInOutAttr->u16InHeight - 1);

            tIspCropWin.x_start = ptIspInOutAttr->tCrop.x;
            tIspCropWin.y_start = ptIspInOutAttr->tCrop.y;
            tIspCropWin.width = ptIspInOutAttr->tCrop.w;
            tIspCropWin.height = ptIspInOutAttr->tCrop.h;
            ISP_SetISPCrop(hal, ISP_PIPE_1, tIspCropWin);

            ISP_SetIspOutputLineCountInt(hal, ISP_PIPE_1, ptIspInOutAttr->tCrop.h);

            ISP_SetHDRBufLineCountY(hal, ptIspInOutAttr->tCrop.h);
            ISP_SetHDRCoreLineCountY(hal, ptIspInOutAttr->tCrop.h);

            if (ptIspInOutAttr->bIsDomainYUV)
                ISP_SenYCOrder(hal, ISP_PIPE_1, ptIspInOutAttr->eYuvOrder);
        }
    }

    return 0;
}
EXPORT_SYMBOL(DrvIsp_InOutModeConfig);

void DrvIsp_ConfigAckTie1(ISP_DRV_HANDLE handle, MS_BOOL bEn)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    ISP_ICPASync(hal, ISP_PIPE_0, bEn ? 1 : 0);
}
EXPORT_SYMBOL(DrvIsp_ConfigAckTie1);

int DrvIsp_ConfigIspPipeSrcMux(ISP_DRV_HANDLE handle, unsigned int nPipe, unsigned int nAffId, unsigned int nVcCh)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;

    ISP_ConfigIspPipeSrcMux(isp->hal, nPipe, nAffId, nVcCh);
    return 0;
}
EXPORT_SYMBOL(DrvIsp_ConfigIspPipeSrcMux);

void DrvIsp_IspMaskIntAll(ISP_DRV_HANDLE handle)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;

    HalIspMaskIntAll(isp->hal);
}

IspCmdqIf_t *DrvIsp_ChangeCmdqIF(ISP_DRV_HANDLE handle, IspCmdqIf_t *pNew)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;

    return HalIsp_ChangeCmdqIF(isp->hal, pNew);
}
EXPORT_SYMBOL(DrvIsp_ChangeCmdqIF);

void DrvIsp_ClrCmdqIrq(ISP_DRV_HANDLE handle, u32 u32Event)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;

    HalIsp_ClrCmdqIrq(isp->hal, u32Event);
}
EXPORT_SYMBOL(DrvIsp_ClrCmdqIrq);

void DrvIsp_MaskCmdqIrq(ISP_DRV_HANDLE handle, u32 u32Event, MS_BOOL bEn)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;

    HalIsp_MaskCmdqIrq(isp->hal, u32Event, bEn);
}
EXPORT_SYMBOL(DrvIsp_MaskCmdqIrq);

void DrvIsp_ForceCmdqIrq(ISP_DRV_HANDLE handle, u32 u32Event, MS_BOOL bEn)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;

    HalIsp_ForceCmdqIrq(isp->hal, u32Event, bEn);
}
EXPORT_SYMBOL(DrvIsp_ForceCmdqIrq);

void DrvIsp_PollCmdqIrq(ISP_DRV_HANDLE handle, u32 u32Event, u32 u32PollTime)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;

    HalIsp_PollCmdqIrq(isp->hal, u32Event, u32PollTime);
}
EXPORT_SYMBOL(DrvIsp_PollCmdqIrq);

u32 DrvIsp_GetCmdqBuffSizePerFrame(void)
{
    return HalIsp_GetCmdqBuffSizePerFrame();
}
EXPORT_SYMBOL(DrvIsp_GetCmdqBuffSizePerFrame);

int DrvIsp_GetIspCmdqTrigBusId(ISP_DRV_HANDLE handle, IspCmdqIrqEvent_e eIrqEvent)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;

    return ISP_GetIpCmdsqTrigBusId(isp->hal, eIrqEvent);
}
EXPORT_SYMBOL(DrvIsp_GetIspCmdqTrigBusId);

int DrvIsp_RegisterCallback(ISP_DRV_HANDLE handle, IspCbType_e eID, DrvIspCallback fpCB, void *pData)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;

    isp->fpISRCB[eID].fpCB = fpCB;
    isp->fpISRCB[eID].pData = pData;
    return 0;
}
EXPORT_SYMBOL(DrvIsp_RegisterCallback);

ISP_DRV_HANDLE DrvIsp_GetHandle(void)
{
    return &g_IspHandle;
}
EXPORT_SYMBOL(DrvIsp_GetHandle);

ISP_DRV_HANDLE DrvIsp_Open(void)
{
    memset(&g_IspHandle, 0, sizeof(g_IspHandle));

    if (IspLogGetEn() & 0x8)
        CamOsPrintf("[%s]\n", __FUNCTION__);

    if (HalIsp_Init(&g_IspHandle.hal) != 0)
        return NULL;
    DrvIsp_InitSwIfWdma(&g_IspHandle);

    return &g_IspHandle;
}

void DrvIsp_Close(ISP_DRV_HANDLE handle)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;

    if (isp)
    {
        DrvIsp_DeinitSwIfWdma(isp);
        HalIsp_Deinit(isp->hal);
    }
}

int DrvIsp_Resume(void)
{
    DrvIsp_InitHw(&g_IspHandle);
    HalIspEnableInt(g_IspHandle.hal);

    if (IspLogGetEn() & 0x8)
        CamOsPrintf("===== [%s] =====\n", __FUNCTION__);

    return 0;
}
EXPORT_SYMBOL(DrvIsp_Resume);

int DrvIsp_Suspend(void)
{
    if (g_IspHandle.hal)
    {
        if (IspLogGetEn() & 0x8)
            CamOsPrintf("===== [%s] =====\n", __FUNCTION__);
    }

    return 0;
}
EXPORT_SYMBOL(DrvIsp_Suspend);

static void _DrvIsp_ResetDmaEngines(ISP_HAL_HANDLE hal)
{
    ISP_RDMAReset(hal, ISP_DMA_PIPE0);
    ISP_RDMAReset(hal, ISP_DMA_PIPE1);
    ISP_Dma420SwReset(hal, 1);
    ISP_Dma420SwReset(hal, 0);
    ISP_DNREngineSWReset(hal, 0, 1);
    ISP_DNREngineSWReset(hal, 0, 0);
    ISP_RotationSWReset(hal, 1);
    ISP_RotationSWReset(hal, 0);
}

int DrvIsp_PowerOn(ISP_DRV_HANDLE handle, u8 FrameModeEn)
{
    u32 ulisp_pipe_loop;
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    ISP_DisableISPDPClk(hal, 0);
    ISP_DisableRawDNClk(hal, 0);

    for (ulisp_pipe_loop = ISP_PIPE_0; ulisp_pipe_loop < ISP_PIPE_MAX; ulisp_pipe_loop++)
    {
        ISP_SWReset(hal, ulisp_pipe_loop, 1);
        ISP_SWReset(hal, ulisp_pipe_loop, 0);
        ISP_EnableISP(hal, ulisp_pipe_loop, 1);
    }

    ISP_Isp2SclEnable(hal, 1);
    ISP_BayerTopClkEnable(hal, 1);
    ISP_PixelTopClkEnable(hal, 1);
    ISP_DpcClkEnable(hal, 1);
    ISP_WdrClkEnable(hal, 1);
    ISP_DNREngineClockEnable(hal, 0, 1);
    ISP_ROTEngineEnable(hal, 1);

    _DrvIsp_ResetDmaEngines(hal);

    ISP_IrqClearCounter();

    return 0;
}
EXPORT_SYMBOL(DrvIsp_PowerOn);

int DrvIsp_PowerOff(ISP_DRV_HANDLE handle, u8 FrameModeEn)
{
    u32 ulisp_pipe_loop;
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    HalIspInputMask_RegShadow(hal, 0, 0);
    HalIspInputMask_RegShadow(hal, 1, 0);
    HalIspInputMask(hal, 0, 1);
    HalIspInputMask(hal, 1, 1);

    for (ulisp_pipe_loop = ISP_PIPE_0; ulisp_pipe_loop < ISP_PIPE_MAX; ulisp_pipe_loop++)
    {
        ISP_SWReset(hal, ulisp_pipe_loop, 1);
        ISP_SWReset(hal, ulisp_pipe_loop, 0);
    }

    _DrvIsp_ResetDmaEngines(hal);

    ISP_Isp2SclEnable(hal, 0);
    ISP_BayerTopClkEnable(hal, 0);
    ISP_PixelTopClkEnable(hal, 0);
    ISP_DpcClkEnable(hal, 0);
    ISP_WdrClkEnable(hal, 0);
    ISP_DNREngineClockEnable(hal, 0, 0);
    ISP_ROTEngineEnable(hal, 0);
    ISP_DisableISPDPClk(hal, 1);
    ISP_DisableRawDNClk(hal, 1);

    ISP_EnableISP(hal, ISP_PIPE_0, 0);
    ISP_EnableISP(hal, ISP_PIPE_1, 0);
    ISP_EnableISP(hal, ISP_PIPE_2, 0);

    return 0;
}
EXPORT_SYMBOL(DrvIsp_PowerOff);

int DrvIsp_PowerOffYuvPipe(ISP_DRV_HANDLE handle)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    ISP_EnableISP(hal, ISP_PIPE_2, 0);

    return 0;
}
EXPORT_SYMBOL(DrvIsp_PowerOffYuvPipe);

int DrvIsp_ResetIp(ISP_DRV_HANDLE handle, u32 nResetIpFlag)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    ISP_IrqResetIp(hal, nResetIpFlag);

    return 0;
}
EXPORT_SYMBOL(DrvIsp_ResetIp);

int DrvIsp_InitHw(ISP_DRV_HANDLE handle)
{
    u32 ulisp_pipe_loop;
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    ISP_LatchMode(hal, 0);
    ISP_Kernel_GatedClk(hal, 0);
    ISP_Raw_GatedClk(hal, 1);
    ISP_ISPDP_GatedClk(hal, 0);

    for (ulisp_pipe_loop = ISP_PIPE_0; ulisp_pipe_loop < ISP_PIPE_MAX; ulisp_pipe_loop++)
    {
        ISP_SWReset(hal, ulisp_pipe_loop, 1);
        ISP_SWReset(hal, ulisp_pipe_loop, 0);
        ISP_EnableISP(hal, ulisp_pipe_loop, 0);
    }

    ISP_RotationSWReset(hal, 1);
    ISP_RotationSWReset(hal, 0);

    ISP_EnableDblBuf(hal, ISP_PIPE_0, 0);
    ISP_EnableDblBuf(hal, ISP_PIPE_1, 0);

    ISP_SenFmtConv(hal, SEN_10TO12_11200);

    ISP_IQEnable(hal, IQ_OBC, 0);
    ISP_IQEnable(hal, IQ_LSC, 0);
    ISP_IQEnable(hal, IQ_CROSSTALK, 0);
    ISP_IQEnable(hal, IQ_DPC, 0);
    ISP_IQEnable(hal, IQ_SPIKE_NR, 0);
    ISP_IQEnable(hal, IQ_MEAN_FILTER, 0);
    ISP_IQEnable(hal, IQ_NOISE_MASKING, 0);
    ISP_IQEnable(hal, IQ_FALSECOLOR, 0);
    ISP_IQEnable(hal, IQ_CFAi_NR, 0);
    ISP_IQEnable(hal, IQ_DNR, 0);
    ISP_IQEnable(hal, IQ_CCM, 0);
    ISP_IQEnable(hal, IQ_GAMMA_RAW_LC, 0);
    ISP_IQEnable(hal, IQ_GAMMA_RGB_LC, 0);
    ISP_IQEnable(hal, IQ_GAMMA16TO16, 0);
    ISP_IQEnable(hal, IQ_ALSC, 0);

    ISP_RDMAEnable(hal, ISP_DMA_PIPE0, 0);
    ISP_RDMAEnable(hal, ISP_DMA_PIPE1, 0);

    ISP_RMUXSrc(hal, ISP_PIPE_0, ISP_RMUX_SIF);
    ISP_RMUXSrc(hal, ISP_PIPE_1, ISP_RMUX_SIF);
    ISP_WMUXSrc(hal, ISP_PIPE_0, ISP_WMUX_ISP);
    ISP_WMUXSrc(hal, ISP_PIPE_1, ISP_WMUX_ISP);

    HalIsp_InitReg(hal);

    return 0;
}
EXPORT_SYMBOL(DrvIsp_InitHw);

int DrvIsp_InitSwIfWdma(ISP_DRV_HANDLE handle)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    HalIsp_InitSwIfWdma(hal);

    return 0;
}
EXPORT_SYMBOL(DrvIsp_InitSwIfWdma);

int DrvIsp_DeinitSwIfWdma(ISP_DRV_HANDLE handle)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    HalIsp_DeinitSwIfWdma(hal);

    return 0;
}
EXPORT_SYMBOL(DrvIsp_DeinitSwIfWdma);

s32 DrvIsp_GetClockIdxByRate(u32 u32Clk)
{
    return HalIspClkgenToId(u32Clk);
}

void DrvIsp_SetClockRate(u32 u32Clk)
{
    HalIspSetClockRate(u32Clk);
}

u32 DrvIsp_GetDefaultClock(u32 *pu32DefClkIdx)
{
    return HalIspGetDefaultClock(pu32DefClkIdx);
}

u32 DrvIsp_GetClockRateByIdx(u32 u32ClkIdx)
{
    return HalIspGetClockRateByIdx(u32ClkIdx);
}

u32 DrvIsp_GetSupportClockNum(void)
{
    return HalIspGetSupportClockNum();
}

int DrvIsp_3A_StatisticConfig(ISP_DRV_HANDLE handle, IspInOutAttr_t *ptIspInOutAttr)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;
    ISP_HISTO_ATTR histo_attr;
    ISP_HISTO_WIN histo_win;
    u32 u32RgbirInWidth = ptIspInOutAttr->u16IQWidth, u32RgbirInHeight = ptIspInOutAttr->u16IQHeight;
    u32 u32HistoInWidth = ptIspInOutAttr->tCrop.w, u32HistoInHeight = ptIspInOutAttr->tCrop.h;
    u32 u32AfInWidth = u32HistoInWidth, u32AfInHeight = u32HistoInHeight;
    RECT_t tAeCrop, tAwbCrop;

    if (isp == NULL || hal == NULL)
        return -1;

    HalIsp_3A_StatisticConfig(hal, ptIspInOutAttr, &tAeCrop, &tAwbCrop, &u32HistoInWidth, &u32HistoInHeight, &u32AfInWidth, &u32AfInHeight);

    if (ptIspInOutAttr->eSnrRgbIrId != RGBIR_NONE)
    {
        ISP_RGBIR_WIN tRgbIrWin;

        ISP_SenRGBIRFmt(hal, ptIspInOutAttr->eSnrRgbIrId);
        ISP_IQ_WBG_LSC_ALSC_SrcSel(hal, 1);

        tRgbIrWin.roi_x_offset = 0;
        tRgbIrWin.roi_x_size = 127;
        tRgbIrWin.roi_y_offset = 0;
        tRgbIrWin.roi_y_size = 89;
        tRgbIrWin.blk_x_offset = 0;
        tRgbIrWin.blk_y_offset = 0;
        tRgbIrWin.blk_width = (u32RgbirInWidth / 256) * 2 - 1;
        tRgbIrWin.blk_height = ((int)u32RgbirInHeight / 180) * 2 - 1;
        tRgbIrWin.roi_div = 0x40000 / ((tRgbIrWin.blk_width + 1) * (tRgbIrWin.blk_height + 1));
        ISP_RGBIR_SetWins(hal, &tRgbIrWin);
        ISP_RGBIR_StatsEnable(hal, 1);
    }
    else
    {
        ISP_SenRGBIRFmt(hal, RGBIR_R0);
        ISP_RGBIR_StatsEnable(hal, 0);
    }

    if (ptIspInOutAttr->bIsDomainYUV)
    {
        ISP_AE_StatsEnable(hal, 0);
        ISP_AWB_StatsEnable(hal, 0);
        ISP_HISTO_StatsEnable(hal, 0, 0);
        ISP_HISTO_StatsEnable(hal, 0, 1);
        ISP_AF_StatsEnable(hal, 0, 0);
    }
    else
    {
        MS_BOOL bAeEnable = ptIspInOutAttr->bAeEnable;
        MS_BOOL bAwbEnable = ptIspInOutAttr->bAwbEnable;
        MS_BOOL bHistoEnable = 1;
        MS_BOOL bAfEnable = 1;

        if (ptIspInOutAttr->nIspSimpleBayerMode)
        {
            bHistoEnable = bAeEnable ? 1 : 0;
            bAfEnable = 0;
        }

        if (bAeEnable)
            DrvIsp_SetAeWin(handle, &ptIspInOutAttr->tAeWin, &tAeCrop, &ptIspInOutAttr->tAeWinCropMax);
        ISP_AE_StatsEnable(hal, bAeEnable);

        DrvIsp_SetAwbWin(handle, (ISP_AWB_WIN *)&ptIspInOutAttr->tAwbWin, &tAwbCrop, &ptIspInOutAttr->tAwbWinCropMax);
        ISP_AEAWB_StatsMode(hal, AEAWB_MODE_CONT);
        ISP_AWB_StatsEnable(hal, bAwbEnable);

        DrvIsp_SetHistoAttr(handle, u32HistoInWidth, u32HistoInHeight, &histo_attr, &histo_win);
        ISP_HISTO_SetWins(hal, &histo_win, 0);
        ISP_HISTO_SetWins(hal, &histo_win, 1);
        ISP_HISTO_StatsEnable(hal, bHistoEnable, 0);
        ISP_HISTO_StatsEnable(hal, bHistoEnable, 1);

        if (u32AfInWidth > 4 && u32AfInHeight > 4)
        {
            ISP_AF_WIN AfWin;
            int afidx;

            ptIspInOutAttr->tAfWin.u32InWidth = u32AfInWidth;
            ptIspInOutAttr->tAfWin.u32InHeight = u32AfInHeight;
            HalIsp_AF_FilterAttrConfig(hal, ptIspInOutAttr);
            HalIsp_AF_FilterSqConfig(hal, ptIspInOutAttr);
            HalIsp_AF_YParamConfig(hal, ptIspInOutAttr);
            HalIsp_AF_PreFilterConfig(hal, ptIspInOutAttr);
            HalIsp_AF_YMapConfig(hal, ptIspInOutAttr);
            HalIsp_AF_LdgConfig(hal, ptIspInOutAttr);

            for (afidx = 0; afidx < 16; afidx++)
            {
                AfWin.x_start = (ptIspInOutAttr->tAfWin.u32InWidth * ptIspInOutAttr->tAfWin.AfSubWin[afidx].x_start) >> 10;
                AfWin.x_end = (ptIspInOutAttr->tAfWin.u32InWidth * ptIspInOutAttr->tAfWin.AfSubWin[afidx].x_end) >> 10;
                AfWin.y_start = (ptIspInOutAttr->tAfWin.u32InHeight * ptIspInOutAttr->tAfWin.AfSubWin[afidx].y_start) >> 10;
                AfWin.y_end = (ptIspInOutAttr->tAfWin.u32InHeight * ptIspInOutAttr->tAfWin.AfSubWin[afidx].y_end) >> 10;
                DrvIsp_SetAfWin(handle, &AfWin, afidx, ptIspInOutAttr->tAfWin.u32InWidth, ptIspInOutAttr->tAfWin.u32InHeight);
            }

            DrvIsp_SetAfROIMode(handle, ptIspInOutAttr->tAfWin.u16AfRoiMode, ptIspInOutAttr->tAfWin.u16VerticalBlockNum);
            ISP_AF_StatsEnable(hal, bAfEnable, !ptIspInOutAttr->bCameraReOpen);
        }
    }

    return 0;
}
EXPORT_SYMBOL(DrvIsp_3A_StatisticConfig);

int DrvIsp_3A_StatisticDisable(ISP_DRV_HANDLE handle)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    ISP_AF_StatsEnable(hal, 0, 0);
    ISP_AWB_StatsEnable(hal, 0);
    ISP_AE_StatsEnable(hal, 0);
    ISP_HISTO_StatsEnable(hal, 0, 0);
    ISP_HISTO_StatsEnable(hal, 0, 1);
    ISP_RGBIR_StatsEnable(hal, 0);

    return 0;
}
EXPORT_SYMBOL(DrvIsp_3A_StatisticDisable);

int DrvIsp_StatisticsMloadMiuSel(ISP_DRV_HANDLE handle, u16 statistics_mload_miu_sel)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;
    int ret_val = 0;

    ret_val |= ISP_StatisticsMloadMiuSel(hal, statistics_mload_miu_sel);

    return ret_val;
}
EXPORT_SYMBOL(DrvIsp_StatisticsMloadMiuSel);

int DrvIsp_Statistics1MiuSel(ISP_DRV_HANDLE handle, u16 statistics1_miu_sel)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;
    int ret_val = 0;

    ret_val |= ISP_Statistics1MiuSel(hal, statistics1_miu_sel);

    return ret_val;
}
EXPORT_SYMBOL(DrvIsp_Statistics1MiuSel);

int DrvIsp_ReadWDRTbl(ISP_DRV_HANDLE handle, HalIspRegShadow_t *pIspShd, ISP_SHAD_ENUM BlkInd)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    IspShdStage_e eStage = eIspShdInit;

    switch (BlkInd)
    {
    case SHAD_HDR:
        HalIsp_ReadWDRTbl(isp->hal, pIspShd, eStage);
        break;
    default:
        break;
    }

    return 0;
}
EXPORT_SYMBOL(DrvIsp_ReadWDRTbl);

int DrvIsp_SetAeWin(ISP_DRV_HANDLE handle, ISP_AE_WIN *pAeWin, const RECT_t *pCropRect, const RECT_t *pCropMax)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;
    ISP_AE_WIN ae;

    if (pCropRect->w < 320 || pCropRect->h < 256)
    {
        if (IspLogGetEn() & 0x2)
            CamOsPrintf("[%s] Image W/H(%d, %d) is smaller than (%d, %d)!!!\n", __FUNCTION__, pCropRect->w, pCropRect->h, 320, 256);
        return -1;
    }

    if (pCropRect->x + pCropRect->w > pCropMax->w || pCropRect->y + pCropRect->h > pCropMax->h)
    {
        if (IspLogGetEn() & 0x2)
            CamOsPrintf("[%s] Image W/H(%d, %d) is greater than (%d, %d)!!!\n", __FUNCTION__, pCropRect->w, pCropRect->h, pCropMax->w, pCropMax->h);
        return -1;
    }

    ae.u2BlkNum_x = 32;
    ae.u2BlkNum_y = 32;
    ae.u2BlkSize_x = pAeWin->u2BlkSize_x ? pAeWin->u2BlkSize_x : pCropRect->w / 32;
    ae.u2BlkSize_y = pAeWin->u2BlkSize_y ? pAeWin->u2BlkSize_y : pCropRect->h / 32;
    ae.u2BlkOfst_h = pCropRect->x + ((pCropRect->w % 32) + 1) / 2;
    ae.u2BlkOfst_v = pCropRect->y + ((pCropRect->h % 32) + 1) / 2;

    return ISP_AE_SetWin(hal, ae);
}
EXPORT_SYMBOL(DrvIsp_SetAeWin);

int DrvIsp_SetAwbWin(ISP_DRV_HANDLE handle, ISP_AWB_WIN *pAwbWin, const RECT_t *pCropRect, const RECT_t *pCropMax)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;
    ISP_AWB_WIN awb;

    if (pCropRect->w < 60 || pCropRect->h < 40)
    {
        if (IspLogGetEn() & 0x2)
            CamOsPrintf("[%s] Image W/H(%d, %d) is smaller than (%d, %d)!!!\n", __FUNCTION__, pCropRect->w, pCropRect->h, 60, 40);
        return -1;
    }

    if (pCropRect->x + pCropRect->w > pCropMax->w || pCropRect->y + pCropRect->h > pCropMax->h)
    {
        if (IspLogGetEn() & 0x2)
            CamOsPrintf("[%s] Image W/H(%d, %d) is greater than (%d, %d)!!!\n", __FUNCTION__, pCropRect->w, pCropRect->h, pCropMax->w, pCropMax->h);
        return -1;
    }

    awb.u2BlkNum_x = pAwbWin->u2BlkNum_x ? pAwbWin->u2BlkNum_x : 128;
    if (pCropRect->w < awb.u2BlkNum_x * 10)
    {
        awb.u2BlkNum_x = pCropRect->w / 10;
        pAwbWin->u2BlkNum_x = awb.u2BlkNum_x;
    }

    awb.u2BlkNum_y = pAwbWin->u2BlkNum_y ? pAwbWin->u2BlkNum_y : 90;
    if (pCropRect->h < awb.u2BlkNum_y * 8)
    {
        awb.u2BlkNum_y = pCropRect->h / 8;
        pAwbWin->u2BlkNum_y = awb.u2BlkNum_y;
    }

    awb.u2BlkVaild_x = pAwbWin->u2BlkVaild_x ? pAwbWin->u2BlkVaild_x : 4;
    awb.u2BlkVaild_y = pAwbWin->u2BlkVaild_y ? pAwbWin->u2BlkVaild_y : 2;
    awb.u2BlkValidLowLux_x = pAwbWin->u2BlkValidLowLux_x ? pAwbWin->u2BlkValidLowLux_x : 10;
    awb.u2BlkValidLowLux_y = pAwbWin->u2BlkValidLowLux_y ? pAwbWin->u2BlkValidLowLux_y : 8;
    awb.AccEnhanceRatio = pAwbWin->AccEnhanceRatio ? pAwbWin->AccEnhanceRatio : 1;

    return ISP_AWB_SetWin(hal, *pCropRect, awb);
}
EXPORT_SYMBOL(DrvIsp_SetAwbWin);

inline int DrvIsp_SetHistoAttr(ISP_DRV_HANDLE handle, u32 InWidth, u32 InHeight, ISP_HISTO_ATTR *pAttr, ISP_HISTO_WIN *pStaWin)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    if (InWidth < 120 || InHeight < 5)
    {
        if (IspLogGetEn() & 0x2)
            CamOsPrintf("[%s] Image W/H(%d, %d) is smaller than (%d, %d)!!!\n", __FUNCTION__, InWidth, InHeight, 120, 5);
        return -1;
    }

    pAttr->acc_sft = 0;
    pAttr->u2BlkNum_x = 128;
    pAttr->u2BlkNum_y = 90;
    if (InWidth < 2560)
        pAttr->u2BlkNum_x = InWidth / 20;
    if (InHeight < 90)
        pAttr->u2BlkNum_y = InHeight;
    pAttr->u2BlkSize_x = InWidth / pAttr->u2BlkNum_x;
    pAttr->u2BlkSize_y = InHeight / pAttr->u2BlkNum_y;
    pAttr->u2Blk_h_offset = 0;
    pAttr->u2Blk_v_offset = 0;
    ISP_HISTO_SetAttr(hal, pAttr);

    pStaWin->u2Stawin_x_offset = 0;
    pStaWin->u2Stawin_y_offset = 0;
    pStaWin->u2Stawin_x_size = pAttr->u2BlkNum_x;
    pStaWin->u2Stawin_y_size = pAttr->u2BlkNum_y;

    return 0;
}
EXPORT_SYMBOL(DrvIsp_SetHistoAttr);

int DrvIsp_SetHistoWins(ISP_DRV_HANDLE handle, ISP_HISTO_WIN *pHistoWin, int idx)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    if (pHistoWin == NULL)
        return 0;

    return ISP_HISTO_SetWins(hal, pHistoWin, idx);
}
EXPORT_SYMBOL(DrvIsp_SetHistoWins);

int DrvIsp_GetHistoWins(ISP_DRV_HANDLE handle, ISP_HISTO_WIN *pHistoWin, int idx)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    if (pHistoWin == NULL)
        return 0;

    return ISP_HISTO_GetWins(hal, pHistoWin, idx);
}
EXPORT_SYMBOL(DrvIsp_GetHistoWins);

int DrvIsp_SetAfROIMode(ISP_DRV_HANDLE handle, ISP_AF_ROI_MODE mode, u32 vertical_block_number)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    return ISP_AF_SetROIMode(hal, mode, vertical_block_number);
}
EXPORT_SYMBOL(DrvIsp_SetAfROIMode);

int DrvIsp_GetAfROIMode(ISP_DRV_HANDLE handle, volatile ISP_AF_ROI_MODE *pmode, u32 *pvertical_block_number)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    return ISP_AF_GetROIMode(hal, pmode, pvertical_block_number);
}
EXPORT_SYMBOL(DrvIsp_GetAfROIMode);

int DrvIsp_SetAfYParam(ISP_DRV_HANDLE handle, u8 r, u8 g, u8 b)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    return ISP_AF_SetYParam(hal, r, g, b);
}
EXPORT_SYMBOL(DrvIsp_SetAfYParam);

int DrvIsp_GetAfYParam(ISP_DRV_HANDLE handle, u8 *r, u8 *g, u8 *b)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    return ISP_AF_GetYParam(hal, r, g, b);
}
EXPORT_SYMBOL(DrvIsp_GetAfYParam);

int DrvIsp_SetAfSource(ISP_DRV_HANDLE handle, u8 *source)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    return ISP_AF_SourceSelect(hal, *source);
}
EXPORT_SYMBOL(DrvIsp_SetAfSource);

int DrvIsp_GetAfSource(ISP_DRV_HANDLE handle, u8 *select)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    return ISP_AF_GetSourceSelect(hal, select);
}
EXPORT_SYMBOL(DrvIsp_GetAfSource);

int DrvIsp_SetAfWin(ISP_DRV_HANDLE handle, const ISP_AF_WIN *pAfWin, int idx, u32 nWidth, u32 nHeight)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;
    ISP_AF_WIN af = *pAfWin;

    if (pAfWin->x_end >= nWidth || pAfWin->y_end >= nHeight)
    {
        if (IspLogGetEn() & 0x2)
            CamOsPrintf("[%s] AfWin_changed(%d):%d, %d, %d, %d, ~W:%d, H:%d~\n", __FUNCTION__, idx, pAfWin->x_start, pAfWin->y_start, pAfWin->x_end, pAfWin->y_end, nWidth, nHeight);
        af.x_end = (pAfWin->x_end < nWidth) ? pAfWin->x_end : nWidth - 2;
        af.y_end = (pAfWin->y_end < nHeight) ? pAfWin->y_end : nHeight - 2;
    }

    return ISP_AF_SetWins(hal, af, idx);
}
EXPORT_SYMBOL(DrvIsp_SetAfWin);

int DrvIsp_GetAfWin(ISP_DRV_HANDLE handle, ISP_AF_WIN *pAfWin, int idx)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    if (pAfWin == NULL)
        return 0;

    return ISP_AF_GetWins(hal, pAfWin, idx);
}
EXPORT_SYMBOL(DrvIsp_GetAfWin);

int DrvIsp_SetAfFilterAttr(ISP_DRV_HANDLE handle, const ISP_AF_FILTER_ATTR *paf_filter_attr)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    return ISP_AF_SetFilterAttr(hal, paf_filter_attr);
}
EXPORT_SYMBOL(DrvIsp_SetAfFilterAttr);

int DrvIsp_GetAfFilterAttr(ISP_DRV_HANDLE handle, volatile ISP_AF_FILTER_ATTR *paf_filter_attr)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    return ISP_AF_GetFilterAttr(hal, paf_filter_attr);
}
EXPORT_SYMBOL(DrvIsp_GetAfFilterAttr);

int DrvIsp_SetAfFilterSq(ISP_DRV_HANDLE handle, const ISP_AF_FILTERSQ *paf_filtersq)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    return ISP_AF_SetFilterSq(hal, paf_filtersq);
}
EXPORT_SYMBOL(DrvIsp_SetAfFilterSq);

int DrvIsp_GetAfFilterSq(ISP_DRV_HANDLE handle, volatile ISP_AF_FILTERSQ *paf_filtersq)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    return ISP_AF_GetFilterSq(hal, paf_filtersq);
}
EXPORT_SYMBOL(DrvIsp_GetAfFilterSq);

int DrvIsp_SetAfPreFilter(ISP_DRV_HANDLE handle, const ISP_AF_PRE_FILTER *pData)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    return ISP_AF_SetPreFilter(hal, pData);
}
EXPORT_SYMBOL(DrvIsp_SetAfPreFilter);

int DrvIsp_GetAfPreFilter(ISP_DRV_HANDLE handle, volatile ISP_AF_PRE_FILTER *pData)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    return ISP_AF_GetPreFilter(hal, pData);
}
EXPORT_SYMBOL(DrvIsp_GetAfPreFilter);

int DrvIsp_SetAfYMap(ISP_DRV_HANDLE handle, const ISP_AF_YMAP *pData)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    return ISP_AF_SetYMap(hal, pData);
}
EXPORT_SYMBOL(DrvIsp_SetAfYMap);

int DrvIsp_GetAfYMap(ISP_DRV_HANDLE handle, volatile ISP_AF_YMAP *pData)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    return ISP_AF_GetYMap(hal, pData);
}
EXPORT_SYMBOL(DrvIsp_GetAfYMap);

int DrvIsp_SetAfLdg(ISP_DRV_HANDLE handle, const ISP_AF_LDG *pData)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    return ISP_AF_SetLdg(hal, pData);
}
EXPORT_SYMBOL(DrvIsp_SetAfLdg);

int DrvIsp_GetAfLdg(ISP_DRV_HANDLE handle, volatile ISP_AF_LDG *pData)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    return ISP_AF_GetLdg(hal, pData);
}
EXPORT_SYMBOL(DrvIsp_GetAfLdg);

int DrvIsp_3DNR_PV_Enable(ISP_DRV_HANDLE handle)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    return ISP_3DNR_PV_Enable(hal);
}
EXPORT_SYMBOL(DrvIsp_3DNR_PV_Enable);

int DrvIsp_IMI_Enable(ISP_DRV_HANDLE handle, MS_BOOL bIMI_En, u32 nMiuAddr)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    ISP_IMI_Enable(hal, bIMI_En, nMiuAddr);
    return 0;
}
EXPORT_SYMBOL(DrvIsp_IMI_Enable);

int DrvIsp_IMI_ReservedSize(void)
{
    return ISP_IMI_ReservedSize();
}
EXPORT_SYMBOL(DrvIsp_IMI_ReservedSize);

int DrvIsp_IMI_GetWidthLimit(void)
{
    return ISP_IMI_GetWidthLimit();
}
EXPORT_SYMBOL(DrvIsp_IMI_GetWidthLimit);

int DrvIsp_DNREngineParallelMode(ISP_DRV_HANDLE handle, MS_BOOL enable)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;
    int ret_val = 0;

    ret_val |= ISP_DNREngineParallelMode(hal, enable);

    return ret_val;
}
EXPORT_SYMBOL(DrvIsp_DNREngineParallelMode);

int DrvIsp_DNREngineClockEnable(ISP_DRV_HANDLE handle, u32 dnr_engine, MS_BOOL dnr_enable)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;
    int ret_val = 0;

    ret_val |= ISP_DNREngineClockEnable(hal, dnr_engine, dnr_enable);

    return ret_val;
}
EXPORT_SYMBOL(DrvIsp_DNREngineClockEnable);

int DrvIsp_DNREngineSoftwareResetFor1stFrame(ISP_DRV_HANDLE handle, u32 dnr_engine, MS_BOOL dnr_enable)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;
    int ret_val = 0;

    if (dnr_enable)
    {
        ret_val |= ISP_DNRTrigger1stFrame(hal, dnr_engine);
    }
    else
    {
        ret_val |= ISP_DNREngineSWReset(hal, dnr_engine, 1);
        ret_val |= ISP_DNREngineSWReset(hal, dnr_engine, 0);
    }

    return ret_val;
}
EXPORT_SYMBOL(DrvIsp_DNREngineSoftwareResetFor1stFrame);

int DrvIsp_DNREngineEnable(ISP_DRV_HANDLE handle, u32 dnr_engine, MS_BOOL dnr_enable)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;
    int ret_val = 0;

    ret_val |= ISP_DNREngineEnable(hal, dnr_engine, dnr_enable ? 1 : 0);

    return ret_val;
}
EXPORT_SYMBOL(DrvIsp_DNREngineEnable);

int DrvIsp_DNREngineInit(ISP_DRV_HANDLE handle, u32 dnr_engine, IspDNRAttr_t *DnrAttr)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;
    int ret_val = 0;
    u16 u16BlockHCnt;

    ret_val |= ISP_DNRSetInputImageResolution(hal, dnr_engine, DnrAttr->u16InWidth, DnrAttr->u16InHeight);
    ret_val |= ISP_DNRSetBayerFmt(hal, dnr_engine, DnrAttr->eBayerId);
    ret_val |= ISP_DNRCompressBitDepth(hal, dnr_engine, DnrAttr->eBitDepth, DnrAttr->u16InWidth);
    ret_val |= ISP_DNRDataArrangeMode(hal, DnrAttr->eDataMode);
    ret_val |= ISP_DNRSetBlockWidth(hal, DnrAttr->eBlockWidth);
    ret_val |= ISP_DNRDramRowMode(hal, DnrAttr->eRowMode);
    ret_val |= ISP_DNRSetDMARingMode(hal, DnrAttr->bRingMode);

    if (DnrAttr->eBitDepth == eIsp3DNRCompressLevel_2)
    {
        if (DnrAttr->eBlockWidth == eIspDNRBlock_256)
        {
            u16BlockHCnt = (DnrAttr->u16InWidth + 255) / 256;
        }
        else
        {
            u16BlockHCnt = (DnrAttr->u16InWidth + 127) / 128;
        }
    }
    else
    {
        if (DnrAttr->eBlockWidth == eIspDNRBlock_256)
        {
            u16BlockHCnt = (DnrAttr->u16InWidth + 159) / 160;
        }
        else
        {
            u16BlockHCnt = (DnrAttr->u16InWidth + 79) / 80;
        }
    }

    ret_val |= ISP_DNRBlockHorizontalCnt(hal, u16BlockHCnt);
    ret_val |= ISP_DNRSetHistoryFrameAddress(hal, dnr_engine, DnrAttr->u32HistBaseAddr);
    ret_val |= ISP_DNRSetReferenceFrameAddress(hal, dnr_engine, DnrAttr->u32RefBaseRdmaAddr, DnrAttr->u32RefBaseWdmaAddr, DnrAttr->bRingMode);
    ret_val |= ISP_DNRPreHistDsSelect(hal, dnr_engine, DnrAttr->ePreHistDS);
    ret_val |= ISP_DNRSetRdmaConfig(hal, dnr_engine, DnrAttr->u16InWidth, DnrAttr->u16InHeight, DnrAttr->eBitDepth, DnrAttr->ePreHistDS, DnrAttr->u8RefRdmaReqThrd, DnrAttr->u8RefRdmaReqMax);
    ret_val |= ISP_DNRSetWdmaConfig(hal, dnr_engine, DnrAttr->u16InWidth, DnrAttr->u16InHeight, DnrAttr->eBitDepth, DnrAttr->ePreHistDS, DnrAttr->u8RefWdmaReqThrd, DnrAttr->u8RefWdmaReqMax);

    return ret_val;
}
EXPORT_SYMBOL(DrvIsp_DNREngineInit);

int DrvIsp_Init_Cfg_CameraOpen(ISP_DRV_HANDLE handle, u16 u16Width, u16 u16Height, u8 u8RotationEnable)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    ISP_IQ_Init_Cfg_CameraOpen(hal, u16Width, u16Height, u8RotationEnable);

    return 0;
}
EXPORT_SYMBOL(DrvIsp_Init_Cfg_CameraOpen);

int DrvIsp_DNREngineDeInit(ISP_DRV_HANDLE handle, u32 dnr_engine)
{
    int ret_val = 0;

    ret_val |= DrvIsp_DNREngineEnable(handle, dnr_engine, 0);

    return ret_val;
}
EXPORT_SYMBOL(DrvIsp_DNREngineDeInit);

int DrvIsp_HDRReadDynamicAlign(ISP_DRV_HANDLE handle, u32 dnr_engine, u16 *pdnr_iq_dynamic_est)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    return ISP_HDRReadDynamicAlignEst(hal, dnr_engine, pdnr_iq_dynamic_est);
}
EXPORT_SYMBOL(DrvIsp_HDRReadDynamicAlign);

int DrvIsp_DNRReadIQNoiseEst(ISP_DRV_HANDLE handle, u32 dnr_engine, u16 *pdnr_iq_noise_est, u16 *pSrcNE)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    return ISP_DNRReadIQNoiseEst(hal, dnr_engine, pdnr_iq_noise_est, pSrcNE);
}
EXPORT_SYMBOL(DrvIsp_DNRReadIQNoiseEst);

int DrvIsp_DNRMIUSel(ISP_DRV_HANDLE handle, u32 dnr_engine, u16 dnr_miu_sel)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;
    int ret_val = 0;

    ret_val |= ISP_DNRRdmaMiuSel(hal, dnr_engine, dnr_miu_sel);
    ret_val |= ISP_DNRWdmaMiuSel(hal, dnr_engine, dnr_miu_sel);

    return ret_val;
}
EXPORT_SYMBOL(DrvIsp_DNRMIUSel);

u32 DrvIsp_3DNR_CalRefBufSize(IspDNRAttr_t *ptDnrAttr)
{
    u32 nRetReqSize = 0;
    IspDNRBitDepth_e eBitDepth;

    if (ptDnrAttr)
    {
        eBitDepth = (ptDnrAttr->eBitDepth == eIsp3DNRCompressLevel_2) ? eIspDNRBitDepth_8 : eIspDNRBitDepth_12;
        nRetReqSize = HalIsp_3DNR_CalRefBufSize(ptDnrAttr->u16InWidth, ptDnrAttr->u16InHeight, ptDnrAttr->eDataMode, eBitDepth, ptDnrAttr->eRowMode, ptDnrAttr->eBlockWidth);
    }

    return nRetReqSize;
}
EXPORT_SYMBOL(DrvIsp_3DNR_CalRefBufSize);

u32 DrvIsp_3DNR_CalHistBufSize(IspDNRAttr_t *ptDnrAttr)
{
    u32 nRetReqSize = 0;

    if (ptDnrAttr)
        nRetReqSize = HalIsp_3DNR_CalHistBufSize(ptDnrAttr->u16InWidth, ptDnrAttr->u16InHeight, ptDnrAttr->ePreHistDS);

    return nRetReqSize;
}
EXPORT_SYMBOL(DrvIsp_3DNR_CalHistBufSize);

int DrvIsp_ROTSetFramePeriod(ISP_DRV_HANDLE handle, u32 frame_period_by_us, u16 u16InWidth, u16 u16InHeight)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    return ISP_ROTSetFramePeriod(hal, frame_period_by_us, u16InWidth, u16InHeight);
}
EXPORT_SYMBOL(DrvIsp_ROTSetFramePeriod);

MS_BOOL DrvIsp_RotEngineIsEnable(IspRotationType_e eRotDirection)
{
    return ISP_RotEngineIsEnable(eRotDirection);
}
EXPORT_SYMBOL(DrvIsp_RotEngineIsEnable);

int DrvIsp_ROTEngineInit(ISP_DRV_HANDLE handle, IspROTAttr_t *RotAttr)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;
    int ret_val = 0;
    MS_BOOL bRotRdmaEnable = ISP_RotEngineIsEnable(RotAttr->eRotType);

    ret_val |= ISP_ROTDirection(hal, RotAttr->eRotType);
    if (bRotRdmaEnable)
    {
        ret_val |= ISP_ROTSetInputImageResolution(hal, RotAttr->u16InWidth, RotAttr->u16InHeight);
        ret_val |= ISP_ROTBitDepth(hal, RotAttr->eBitDepth, RotAttr->u16InWidth);
        ret_val |= ISP_ROTDataArrangeMode(hal, RotAttr->eDataMode);
        ret_val |= ISP_ROTSetBlockWidth(hal, RotAttr->eBlockWidth);
        ret_val |= ISP_ROTDramRowMode(hal, RotAttr->eRowMode);
        ret_val |= ISP_ROTSetRDMABaseAddr(hal, RotAttr->u32BaseAddr, RotAttr->bRingMode);
        ret_val |= ISP_ROTRDMAMiuReqNum(hal, RotAttr->u8MiuReqNum);
        ret_val |= ISP_ROTRDMAMiuReqCycle(hal, RotAttr->u8MiuReqCycle);
    }
    ret_val |= ISP_ROTSetRDMARingMode(hal, RotAttr->bRingMode, 4);
    ret_val |= ISP_ROTEngineEnable(hal, bRotRdmaEnable);
    ret_val |= ISP_ROTRDMAEnable(hal, bRotRdmaEnable);

    return ret_val;
}
EXPORT_SYMBOL(DrvIsp_ROTEngineInit);

int DrvIsp_ROTEngineDeInit(ISP_DRV_HANDLE handle)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;
    int ret_val = 0;

    ret_val |= ISP_ROTDirection(hal, eIspRotationType_0);
    ret_val |= ISP_ROTSetRDMARingMode(hal, 0, 1);
    ret_val |= ISP_ROTRDMAEnable(hal, 0);
    ret_val |= ISP_ROTEngineEnable(hal, 0);

    return ret_val;
}
EXPORT_SYMBOL(DrvIsp_ROTEngineDeInit);

u32 DrvIsp_MotionCalBufSize(u32 u32InWidth, u32 u32InHeight)
{
    u32 nRetReqSize;

    nRetReqSize = ISP_MotionCalRefBufSize(u32InWidth, u32InHeight);

    return nRetReqSize;
}
EXPORT_SYMBOL(DrvIsp_MotionCalBufSize);

u8 DrvIsp_MotionRdmaGetMiuReqNum(void)
{
    return ISP_MotionRdmaGetMiuReqNum();
}
EXPORT_SYMBOL(DrvIsp_MotionRdmaGetMiuReqNum);

int DrvIsp_MotionEngineInit(ISP_DRV_HANDLE handle, IspMotionAttr_t *pMotionAttr)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;
    int ret_val = 0;
    MS_BOOL bMotionRdmaEnable = ISP_RotEngineIsEnable(pMotionAttr->eRotType);

    if (bMotionRdmaEnable)
    {
        ret_val |= ISP_MotionSetBaseAddr(hal, pMotionAttr->u32MotBaseWdmaAddr, pMotionAttr->u32MotBaseRdmaAddr, pMotionAttr->bRingMode);
        ret_val |= ISP_MotionWdmaMiuReqNum(hal, pMotionAttr->u8WdmaMiuReqNum);
        ret_val |= ISP_MotionWdmaMiuReqCycle(hal, pMotionAttr->u8WdmaMiuReqCycle);
        ret_val |= ISP_MotionRdmaMiuReqNum(hal, pMotionAttr->u8RdmaMiuReqNum);
        ret_val |= ISP_MotionRdmaMiuReqCycle(hal, pMotionAttr->u8RdmaMiuReqCycle);
    }
    ret_val |= ISP_MotionEnable(hal, pMotionAttr->bDnrEnable);

    return ret_val;
}
EXPORT_SYMBOL(DrvIsp_MotionEngineInit);

int DrvIsp_MotionEngineDeInit(ISP_DRV_HANDLE handle)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;
    int ret_val = 0;

    ret_val |= ISP_MotionEnable(hal, 0);

    return ret_val;
}
EXPORT_SYMBOL(DrvIsp_MotionEngineDeInit);

inline MS_BOOL DrvIsp_NE_IsSupported(void)
{
    return ISP_NE_IsSupported();
}
EXPORT_SYMBOL(DrvIsp_NE_IsSupported);

u32 DrvIsp_NE_CalBufSize(void)
{
    u32 nRetReqSize;

    nRetReqSize = ISP_NE_CalRefBufSize();

    return nRetReqSize;
}
EXPORT_SYMBOL(DrvIsp_NE_CalBufSize);

int DrvIsp_NE_EngineInit(ISP_DRV_HANDLE handle, IspROTAttr_t *RotAttr, IspMotionAttr_t *pMotionAttr)
{
    int ret_val = 0;
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    if (ISP_NE_IsSupported() && !ISP_RotEngineIsEnable(pMotionAttr->eRotType) && pMotionAttr->bDnrEnable)
    {
        ret_val |= ISP_ROTSetRDMARingMode(hal, 0, 1);
        ret_val |= ISP_ROTEngineEnable(hal, 1);
        ret_val |= ISP_NE_Enable(hal, 1);
    }
    else
    {
        ret_val |= ISP_NE_Enable(hal, 0);
    }

    return ret_val;
}
EXPORT_SYMBOL(DrvIsp_NE_EngineInit);

int DrvIsp_NE_EngineDeInit(ISP_DRV_HANDLE handle)
{
    int ret_val = 0;
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    ret_val |= ISP_NE_Enable(hal, 0);

    return ret_val;
}
EXPORT_SYMBOL(DrvIsp_NE_EngineDeInit);

void DrvIsp_WDRSetWdrMloadBuffer(ISP_DRV_HANDLE handle, u32 u32Buffer)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    ISP_WDRSetWdrMloadBuffer(hal, u32Buffer);
}
EXPORT_SYMBOL(DrvIsp_WDRSetWdrMloadBuffer);

void DrvIsp_WDRSetWdrGlobalSize(ISP_DRV_HANDLE handle, u16 u16Width, u16 u16Height)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    ISP_WDRSetWdrGlobalSize(hal, u16Width, u16Height);
}
EXPORT_SYMBOL(DrvIsp_WDRSetWdrGlobalSize);

void DrvIsp_WDRSetWdrLocalSize(ISP_DRV_HANDLE handle, u16 u16Width, u16 u16Height)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    ISP_WDRSetWdrLocalSize(hal, u16Width, u16Height);
}
EXPORT_SYMBOL(DrvIsp_WDRSetWdrLocalSize);

void DrvIsp_WDRSetWdrLocalSizeEX(ISP_DRV_HANDLE handle, u16 u16Width, u16 u16Height, u8 u8BoxNum, u8 u8BoxToWinRatio)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    ISP_WDRSetWdrLocalSizeEX(hal, u16Width, u16Height, u8BoxNum, u8BoxToWinRatio);
}
EXPORT_SYMBOL(DrvIsp_WDRSetWdrLocalSizeEX);

int DrvIsp_WDRReadDefogStatic(ISP_DRV_HANDLE handle, u16 *pdefog_statis)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    return ISP_WDRReadDefogStatis(hal, pdefog_statis);
}
EXPORT_SYMBOL(DrvIsp_WDRReadDefogStatic);

int DrvIsp_WDRMultipleFrameEnable(ISP_DRV_HANDLE handle, MS_BOOL bEnable)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    return ISP_WDRMultipleFrameEnable(hal, bEnable);
}
EXPORT_SYMBOL(DrvIsp_WDRMultipleFrameEnable);

void DrvIsp_SaveDebugValue(ISP_DRV_HANDLE handle, u16 value)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    ISP_SaveDebugValue(hal, value);
}
EXPORT_SYMBOL(DrvIsp_SaveDebugValue);

unsigned int DrvIsp_GetYuvPipeId(void)
{
    return ISP_GetYuvPipeId();
}
EXPORT_SYMBOL(DrvIsp_GetYuvPipeId);

unsigned int DrvIsp_Vif_GetHdrChOffset(void)
{
    return HalIspVif_GetHdrChOffset();
}
EXPORT_SYMBOL(DrvIsp_Vif_GetHdrChOffset);

unsigned int DrvIsp_Vif_GetInputMask(ISP_DRV_HANDLE handle)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    return HalIspVif_GetSensorMask(hal);
}
EXPORT_SYMBOL(DrvIsp_Vif_GetInputMask);

u32 DrvIsp_Vif_InputMask(ISP_DRV_HANDLE handle, u32 ch, u32 OnOff)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    return HalIspVif_SensorMask(hal, ch, OnOff);
}
EXPORT_SYMBOL(DrvIsp_Vif_InputMask);

u32 DrvIsp_GetIspInputMask(ISP_DRV_HANDLE handle, u32 ch)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    return HalIspGetInputMask(hal, ch);
}
EXPORT_SYMBOL(DrvIsp_GetIspInputMask);

u32 DrvIsp_SetIspInputMask(ISP_DRV_HANDLE handle, u32 ch, u32 OnOff, MS_BOOL bShadow)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    HalIspInputMask_RegShadow(hal, ch, bShadow);

    return HalIspInputMask(hal, ch, OnOff);
}
EXPORT_SYMBOL(DrvIsp_SetIspInputMask);

int DrvIsp_SetWdrClk(ISP_DRV_HANDLE handle, u32 OnOff)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    return ISP_WdrClkEnable(hal, OnOff);
}
EXPORT_SYMBOL(DrvIsp_SetWdrClk);

int DrvIsp_ShowIspInfo(ISP_DRV_HANDLE handle, char *sBuf, u32 nStrLen)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    return HalIsp_ShowInfo(hal, sBuf, nStrLen);
}

int DrvIspEnableHwRegShadow(ISP_DRV_HANDLE handle, unsigned int channel, MS_BOOL enable)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_PIPE_e isp_pipe = ISP_PIPE_0;

    return ISP_EnableDblBuf(isp->hal, isp_pipe, enable);
}
EXPORT_SYMBOL(DrvIspEnableHwRegShadow);

int DrvIsp_HDREnable(ISP_DRV_HANDLE handle, MS_BOOL enable)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    return ISP_EnableISP_HDR(hal, enable);
}
EXPORT_SYMBOL(DrvIsp_HDREnable);

int DrvIsp_AWB_StatsEnable(ISP_DRV_HANDLE handle, MS_BOOL enable)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    return ISP_AWB_StatsEnable(hal, enable);
}
EXPORT_SYMBOL(DrvIsp_AWB_StatsEnable);

int DrvIsp_AWB_GetStatsEnable(ISP_DRV_HANDLE handle, MS_BOOL *penable)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    return ISP_AWB_GetStatsEnable(hal, penable);
}
EXPORT_SYMBOL(DrvIsp_AWB_GetStatsEnable);

int DrvIsp_AWB_SourceSelect(ISP_DRV_HANDLE handle, ISP_AWB_SOURCE_SELECT eSource)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    return ISP_AWB_SourceSelect(hal, eSource);
}
EXPORT_SYMBOL(DrvIsp_AWB_SourceSelect);

int DrvIsp_AWB_GetSourceSelect(ISP_DRV_HANDLE handle, ISP_AWB_SOURCE_SELECT *peSource)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    return ISP_AWB_GetSourceSelect(hal, peSource);
}
EXPORT_SYMBOL(DrvIsp_AWB_GetSourceSelect);

int DrvIsp_AWB_StatisticConfigHDR(ISP_DRV_HANDLE handle, IspInOutAttr_t *ptIspInOutAttr, ISP_AWB_SOURCE_SELECT eAwbSrcSel)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal;
    RECT_t tAwbCrop;

    if (isp == NULL || isp->hal == NULL)
        return -1;

    hal = isp->hal;
    HalIsp_AWB_StatisticSrcConfig(hal, ptIspInOutAttr, eAwbSrcSel, &tAwbCrop);
    DrvIsp_SetAwbWin(handle, (ISP_AWB_WIN *)&ptIspInOutAttr->tAwbWin, &tAwbCrop, &ptIspInOutAttr->tAwbWinCropMax);

    return 0;
}
EXPORT_SYMBOL(DrvIsp_AWB_StatisticConfigHDR);

int DrvIsp_Histo_StatsEnable(ISP_DRV_HANDLE handle, MS_BOOL enable, int idx)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    return ISP_HISTO_StatsEnable(hal, enable, idx);
}
EXPORT_SYMBOL(DrvIsp_Histo_StatsEnable);

int DrvIsp_Histo_GetStatsEnable(ISP_DRV_HANDLE handle, MS_BOOL *penable, int idx)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    return ISP_HISTO_GetStatsEnable(hal, penable, idx);
}
EXPORT_SYMBOL(DrvIsp_Histo_GetStatsEnable);

int DrvIsp_Histo_GetSourceSelect(ISP_DRV_HANDLE handle, ISP_HISTO_SOURCE_SELECT *peSource, int idx)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    return ISP_HISTO_GetSourceSelect(hal, peSource, idx);
}
EXPORT_SYMBOL(DrvIsp_Histo_GetSourceSelect);

int DrvIsp_Histo_StatisticConfigHDR(ISP_DRV_HANDLE handle, IspInOutAttr_t *ptIspInOutAttr, ISP_HISTO_SOURCE_SELECT eHistoSrcSel, int idx)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HISTO_WIN tIsp_Histo_Win;

    if (isp == NULL || isp->hal == NULL)
        return -1;

    HalIsp_Histo_StatisticSrcConfig(isp->hal, ptIspInOutAttr, eHistoSrcSel, &tIsp_Histo_Win, idx);

    return 0;
}
EXPORT_SYMBOL(DrvIsp_Histo_StatisticConfigHDR);

u32 DrvIsp_GetDbgRotBaseAddr(ISP_DRV_HANDLE handle)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    return ISP_GetDbgRotBaseAddr(hal);
}
EXPORT_SYMBOL(DrvIsp_GetDbgRotBaseAddr);

u32 DrvIsp_GetDbgInputLineCnt(ISP_DRV_HANDLE handle)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    return ISP_GetDbgInputLineCnt(hal);
}
EXPORT_SYMBOL(DrvIsp_GetDbgInputLineCnt);

void DrvIsp_Dump_Reg(u16 BankNo)
{
    ISP_HAL_Dump_Reg(BankNo);
}
EXPORT_SYMBOL(DrvIsp_Dump_Reg);

u32 DrvIsp_GetSensorFrameCount(void)
{
    return HalIsp_GetSensorFrameCount();
}
EXPORT_SYMBOL(DrvIsp_GetSensorFrameCount);

u8 DrvIsp_ReadDramId(void)
{
    return HalIsp_ReadDramId();
}
EXPORT_SYMBOL(DrvIsp_ReadDramId);

u16 DrvIsp_ReadResolutionId(void)
{
    return HalIsp_ReadResolutionId();
}
EXPORT_SYMBOL(DrvIsp_ReadResolutionId);

MS_BOOL DrvIsp_CheckChipCapability(u32 u32Width, u32 u32Height)
{
    return HalIsp_CheckChipCapability(u32Width, u32Height);
}
EXPORT_SYMBOL(DrvIsp_CheckChipCapability);

MS_BOOL DrvIsp_CheckHdrCapability(void)
{
    return HalIsp_CheckHdrCapability();
}
EXPORT_SYMBOL(DrvIsp_CheckHdrCapability);

MS_BOOL DrvIsp_CheckRotationCapability(IspRotationType_e eRotDirection)
{
    return HalIsp_CheckRotationCapability(eRotDirection);
}
EXPORT_SYMBOL(DrvIsp_CheckRotationCapability);

MS_BOOL DrvIsp_CheckLineBufferCapability(u32 InWidth, u32 *nLimitWidth)
{
    return HalIsp_CheckLineBufferCapability(InWidth, nLimitWidth);
}
EXPORT_SYMBOL(DrvIsp_CheckLineBufferCapability);

u16 DrvIsp_GetVpeCmdqFenceId(void)
{
    return HalIsp_GetVpeCmdqFenceId();
}
EXPORT_SYMBOL(DrvIsp_GetVpeCmdqFenceId);

u8 DrvIsp_ROT_GetMiuReqNum(void)
{
    return HalIsp_ROT_GetMiuReqNum();
}
EXPORT_SYMBOL(DrvIsp_ROT_GetMiuReqNum);

void DrvIsp_RDMA_GetMiuReqParam(u32 nWidth, u32 nHeight, u8 *pMiuReqThrd, u8 *pMiuReqMax)
{
    HalIsp_RDMA_GetMiuReqParam(nWidth, nHeight, pMiuReqThrd, pMiuReqMax);
}
EXPORT_SYMBOL(DrvIsp_RDMA_GetMiuReqParam);

void DrvIsp_WDMA_GetMiuReqParam(u16 nNode, u16 nIsRingMode, u16 nIsAutoMode, u8 *pMiuReqThrd, u8 *pMiuReqMax)
{
    HalIsp_WDMA_GetMiuReqParam(nNode, nIsRingMode, nIsAutoMode, pMiuReqThrd, pMiuReqMax);
}
EXPORT_SYMBOL(DrvIsp_WDMA_GetMiuReqParam);
