#include "../../../../common/mhal_common.h"
#include "../../../hal/infinity6b0/pub/iNfinity6b0_reg_isp_3dnr0.h"
#include "../../../hal/infinity6b0/pub/iNfinity6b0_reg_isp_3dnr2.h"
#include "../../../hal/infinity6b0/pub/iNfinity6b0_reg_isp_3dnr3.h"
#include "../../../hal/infinity6b0/pub/iNfinity6b0_reg_isp_3dnr4.h"
#include "../../../hal/infinity6b0/pub/iNfinity6b0_reg_isp_3dnr5.h"
#include "../../../hal/infinity6b0/pub/iNfinity6b0_reg_isp_af.h"
#include "../../../hal/infinity6b0/pub/iNfinity6b0_reg_isp_af1.h"
#include "../../../hal/infinity6b0/pub/iNfinity6b0_reg_isp_alsc.h"
#include "../../../hal/infinity6b0/pub/iNfinity6b0_reg_isp_bnr.h"
#include "../../../hal/infinity6b0/pub/iNfinity6b0_reg_isp_bpfc.h"
#include "../../../hal/infinity6b0/pub/iNfinity6b0_reg_isp_ci.h"
#include "../../../hal/infinity6b0/pub/iNfinity6b0_reg_isp_ct_spk.h"
#include "../../../hal/infinity6b0/pub/iNfinity6b0_reg_isp_decomp.h"
#include "../../../hal/infinity6b0/pub/iNfinity6b0_reg_isp_dpc.h"
#include "../../../hal/infinity6b0/pub/iNfinity6b0_reg_isp_gain0.h"
#include "../../../hal/infinity6b0/pub/iNfinity6b0_reg_isp_gain1.h"
#include "../../../hal/infinity6b0/pub/iNfinity6b0_reg_isp_gnr0.h"
#include "../../../hal/infinity6b0/pub/iNfinity6b0_reg_isp_gnr1.h"
#include "../../../hal/infinity6b0/pub/iNfinity6b0_reg_isp_hdr.h"
#include "../../../hal/infinity6b0/pub/iNfinity6b0_reg_isp_log.h"
#include "../../../hal/infinity6b0/pub/iNfinity6b0_reg_isp_lsc.h"
#include "../../../hal/infinity6b0/pub/iNfinity6b0_reg_isp_pxl0.h"
#include "../../../hal/infinity6b0/pub/iNfinity6b0_reg_isp_pxl1.h"
#include "../../../hal/infinity6b0/pub/iNfinity6b0_reg_isp_rgbir.h"
#include "../../../hal/infinity6b0/pub/iNfinity6b0_reg_isp_shp.h"
#include "../../../hal/infinity6b0/pub/iNfinity6b0_reg_isp_sta.h"
#include "../../../hal/infinity6b0/pub/iNfinity6b0_reg_isp_wdr0.h"
#include "../../../hal/infinity6b0/pub/iNfinity6b0_reg_isp_wdr1.h"
#include "../../../hal/infinity6b0/pub/iNfinity6b0_reg_isp_yee0.h"
#include "../../../hal/infinity6b0/pub/iNfinity6b0_reg_isp_yee1.h"
#include "../../../hal/infinity6b0/pub/iNfinity6b0_reg_isp_yee2.h"
#include "../../../hal/infinity6b0/pub/iNfinity6b0_reg_isp_yuv.h"
#include "../../../hal/infinity6b0/pub/iNfinity6b0_reg_isp0.h"
#include "../../../../cmdq_service/drv/pub/mhal_cmdq.h"
#include "../../../common/drv_ms_isp_general.h"
#include "../../../../common/hal_isp_cmdq_if.h"
#include "../../../hal/infinity6b0/pub/hal_isp.h"
#include "../../../hal/infinity6b0/pub/hal_isp_shadow.h"
#include "../../../../mload/hal/infinity6b0/inc/hal_mload.h"
#include "../../pub/drv_isp_shadow.h"
#include "../../pub/drv_isp.h"
#include "../../inc/drv_isp_private.h"
#include "../../../hal/infinity6b0/pub/hal_interrupt_handler.h"
#include "../../../hal/infinity6b0/inc/hal_clkpad.h"
#include "../../inc/isplog.h"
#include "cam_os_wrapper.h"

int ISP_RDMAReset(ISP_HAL_HANDLE hnd, IspDmaId_e id);

int DrvIsp_ApplyShadow(ISP_DRV_HANDLE handle, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, ISP_SHAD_ENUM BlkInd);
int DrvIsp_ApplyDGain(ISP_DRV_HANDLE handle, IQ_WBG_CFG *wbg, unsigned int u32gain_p0_pre, unsigned int u32gain_p0, unsigned int u32gain_p1, unsigned int u32gain_post);
int DrvIsp_ApplyIspBypassMode(ISP_DRV_HANDLE handle);
int DrvIsp_IsHwPost3DNR(void);
int DrvIsp_HWBufferAllocSize(void);
int DrvIsp_HWBufferAssign(ISP_DRV_HANDLE handle, unsigned int nMiuAddr, unsigned int nVirt, unsigned int nSize, unsigned char bCacheable);
int DrvIsp_AWB_SwitchHwBuffForHdrPipe(ISP_DRV_HANDLE handle, unsigned char bLongFrame);
int DrvIsp_GetStatisBufInfo(ISP_DRV_HANDLE handle, IspAllStats_t *pInfo);
int DrvIsp_BufferPtrAssign(ISP_DRV_HANDLE handle, unsigned int nVirt, IspAllStats_t *pInfo);
int DrvIsp_CopyStatisBufInfo(ISP_DRV_HANDLE handle, IspAllStats_t *pInfo, unsigned char bIsEnableEarlyAeDone);
int DrvIsp_CopyAeStatisBufInfo(ISP_DRV_HANDLE handle, IspAllStats_t *pInfo);
int DrvIsp_InOutModeConfig(ISP_DRV_HANDLE handle, IspInOutAttr_t *ptIspInOutAttr);
int DrvIsp_ConfigIspPipeSrcMux(ISP_DRV_HANDLE handle);
IspCmdqIf_t *DrvIsp_ChangeCmdqIF(ISP_DRV_HANDLE handle, IspCmdqIf_t *pNew);
void DrvIsp_ClrCmdqIrq(ISP_DRV_HANDLE handle, unsigned int u32Event);
void DrvIsp_MaskCmdqIrq(ISP_DRV_HANDLE handle, unsigned int u32Event, MS_BOOL bEn);
void DrvIsp_ForceCmdqIrq(ISP_DRV_HANDLE handle, unsigned int u32Event, MS_BOOL bEn);
void DrvIsp_PollCmdqIrq(ISP_DRV_HANDLE handle, unsigned int u32Event, unsigned int u32PollTime);
unsigned int DrvIsp_GetCmdqBuffSizePerFrame(void);
int DrvIsp_GetIspCmdqTrigBusId(ISP_DRV_HANDLE handle, IspCmdqIrqEvent_e eIrqEvent);
int DrvIsp_RegisterCallback(ISP_DRV_HANDLE handle, IspCbType_e eID, DrvIspCallback fpCB, void *pData);
ISP_DRV_HANDLE DrvIsp_GetHandle(void);
ISP_DRV_HANDLE DrvIsp_Open(void);
void DrvIsp_Close(ISP_DRV_HANDLE handle);
int DrvIsp_Resume(void);
int DrvIsp_Suspend(void);
int DrvIsp_PowerOn(ISP_DRV_HANDLE handle, unsigned char FrameModeEn);
int DrvIsp_PowerOff(ISP_DRV_HANDLE handle, unsigned char FrameModeEn);
int DrvIsp_ResetIp(ISP_DRV_HANDLE handle, unsigned int nResetIpFlag);
int DrvIsp_InitHw(ISP_DRV_HANDLE handle);
int DrvIsp_InitSwIfWdma(ISP_DRV_HANDLE handle);
int DrvIsp_DeinitSwIfWdma(ISP_DRV_HANDLE handle);
int DrvIsp_GetClockIdxByRate(unsigned int u32Clk);
void DrvIsp_SetClockRate(unsigned int u32Clk);
unsigned int DrvIsp_GetDefaultClock(unsigned int *pu32DefClkIdx);
unsigned int DrvIsp_GetClockRateByIdx(unsigned int u32ClkIdx);
unsigned int DrvIsp_GetSupportClockNum(void);
int DrvIsp_3A_StatisticConfig(ISP_DRV_HANDLE handle, IspInOutAttr_t *ptIspInOutAttr);
int DrvIsp_3A_StatisticDisable(ISP_DRV_HANDLE handle);
int DrvIsp_StatisticsMloadMiuSel(ISP_DRV_HANDLE handle, short unsigned int statistics_mload_miu_sel);
int DrvIsp_Statistics1MiuSel(ISP_DRV_HANDLE handle, short unsigned int statistics1_miu_sel);
int DrvIsp_ReadWDRTbl(ISP_DRV_HANDLE handle, HalIspRegShadow_t *pIspShd, ISP_SHAD_ENUM BlkInd);
int DrvIsp_SetAeWin(ISP_DRV_HANDLE handle, ISP_AE_WIN *pAeWin, const RECT_t *pCropRect, const RECT_t *pCropMax);
int DrvIsp_SetAwbWin(ISP_DRV_HANDLE handle, ISP_AWB_WIN *pAwbWin, const RECT_t *pCropRect, const RECT_t *pCropMax);
int DrvIsp_SetHistoAttr(ISP_DRV_HANDLE handle, unsigned int InWidth, unsigned int InHeight, ISP_HISTO_ATTR *pAttr, ISP_HISTO_WIN *pStaWin);
int DrvIsp_SetHistoWins(ISP_DRV_HANDLE handle, ISP_HISTO_WIN *pHistoWin, int idx);
int DrvIsp_GetHistoWins(ISP_DRV_HANDLE handle, ISP_HISTO_WIN *pHistoWin, int idx);
int DrvIsp_SetAfROIMode(ISP_DRV_HANDLE handle, ISP_AF_ROI_MODE mode, unsigned int vertical_block_number);
int DrvIsp_GetAfROIMode(ISP_DRV_HANDLE handle, volatile ISP_AF_ROI_MODE *pmode, unsigned int *pvertical_block_number);
int DrvIsp_SetAfWin(ISP_DRV_HANDLE handle, const ISP_AF_WIN *pAfWin, int idx);
int DrvIsp_GetAfWin(ISP_DRV_HANDLE handle, ISP_AF_WIN *pAfWin, int idx);
int DrvIsp_SetAfFilterAttr(ISP_DRV_HANDLE handle, const ISP_AF_FILTER_ATTR *paf_filter_attr);
int DrvIsp_GetAfFilterAttr(ISP_DRV_HANDLE handle, volatile ISP_AF_FILTER_ATTR *paf_filter_attr);
int DrvIsp_SetAfFilterSq(ISP_DRV_HANDLE handle, const ISP_AF_FILTERSQ *paf_filtersq);
int DrvIsp_GetAfFilterSq(ISP_DRV_HANDLE handle, volatile ISP_AF_FILTERSQ *paf_filtersq);
int DrvIsp_IMI_Enable(ISP_DRV_HANDLE handle, MS_BOOL bIMI_En);
int DrvIsp_IMI_ReservedSize(void);
int DrvIsp_DNREngineParallelMode(ISP_DRV_HANDLE handle, MS_BOOL enable);
int DrvIsp_DNREngineClockEnable(ISP_DRV_HANDLE handle, unsigned int dnr_engine, MS_BOOL dnr_enable);
int DrvIsp_DNREngineSoftwareResetFor1stFrame(ISP_DRV_HANDLE handle, unsigned int dnr_engine, MS_BOOL dnr_enable);
int DrvIsp_DNREngineEnable(ISP_DRV_HANDLE handle, unsigned int dnr_engine, MS_BOOL dnr_enable);
int DrvIsp_DNREngineInit(ISP_DRV_HANDLE handle, unsigned int dnr_engine, IspDNRAttr_t *DnrAttr);
int DrvIsp_Init_Cfg_CameraOpen(ISP_DRV_HANDLE handle, short unsigned int u16Width, short unsigned int u16Height, unsigned char u8RotationEnable);
int DrvIsp_DNREngineDeInit(ISP_DRV_HANDLE handle, unsigned int dnr_engine);
int DrvIsp_HDRReadDynamicAlign(ISP_DRV_HANDLE handle, unsigned int dnr_engine, short unsigned int *pdnr_iq_dynamic_est);
int DrvIsp_DNRReadIQNoiseEst(ISP_DRV_HANDLE handle, unsigned int dnr_engine, short unsigned int *pdnr_iq_noise_est);
int DrvIsp_DNRMIUSel(ISP_DRV_HANDLE handle, unsigned int dnr_engine, short unsigned int dnr_miu_sel);
unsigned int DrvIsp_3DNR_CalRefBufSize(IspDNRAttr_t *ptDnrAttr);
unsigned int DrvIsp_3DNR_CalHistBufSize(IspDNRAttr_t *ptDnrAttr);
int DrvIsp_ROTSetFramePeriod(ISP_DRV_HANDLE handle, unsigned int frame_period_by_us, short unsigned int u16InWidth, short unsigned int u16InHeight);
MS_BOOL DrvIsp_RotEngineIsEnable(IspRotationType_e eRotDirection);
int DrvIsp_ROTEngineInit(ISP_DRV_HANDLE handle, IspROTAttr_t *RotAttr);
int DrvIsp_ROTEngineDeInit(ISP_DRV_HANDLE handle);
unsigned int DrvIsp_MotionCalBufSize(unsigned int u32InWidth, unsigned int u32InHeight);
int DrvIsp_MotionEngineInit(ISP_DRV_HANDLE handle, IspMotionAttr_t *pMotionAttr);
int DrvIsp_MotionEngineDeInit(ISP_DRV_HANDLE handle);
inline MS_BOOL DrvIsp_NE_IsSupported(void);
unsigned int DrvIsp_NE_CalBufSize(unsigned int u32InWidth, unsigned int u32InHeight);
int DrvIsp_NE_EngineInit(ISP_DRV_HANDLE handle, IspROTAttr_t *RotAttr, IspMotionAttr_t *pMotionAttr);
int DrvIsp_NE_EngineDeInit(ISP_DRV_HANDLE handle);
void DrvIsp_WDRSetWdrMloadBuffer(ISP_DRV_HANDLE handle, unsigned int u32Buffer);
void DrvIsp_WDRSetWdrGlobalSize(ISP_DRV_HANDLE handle, short unsigned int u16Width, short unsigned int u16Height);
void DrvIsp_WDRSetWdrLocalSize(ISP_DRV_HANDLE handle, short unsigned int u16Width, short unsigned int u16Height);
void DrvIsp_WDRSetWdrLocalSizeEX(ISP_DRV_HANDLE handle, short unsigned int u16Width, short unsigned int u16Height, unsigned char u8BoxNum, unsigned char u8BoxToWinRatio);
int DrvIsp_WDRReadDefogStatic(ISP_DRV_HANDLE handle, short unsigned int *pdefog_statis);
int DrvIsp_WDRMultipleFrameEnable(ISP_DRV_HANDLE handle, MS_BOOL bEnable);
void DrvIsp_SaveDebugValue(ISP_DRV_HANDLE handle, short unsigned int value);
unsigned int DrvIsp_GetYuvPipeId(void);
unsigned int DrvIsp_Vif_GetHdrChOffset(void);
unsigned int DrvIsp_Vif_GetInputMask(ISP_DRV_HANDLE handle);
unsigned int DrvIsp_Vif_InputMask(ISP_DRV_HANDLE handle, unsigned int ch, unsigned int OnOff);
unsigned int DrvIsp_GetIspInputMask(ISP_DRV_HANDLE handle, unsigned int ch);
unsigned int DrvIsp_SetIspInputMask(ISP_DRV_HANDLE handle, unsigned int ch, unsigned int OnOff);
int DrvIsp_SetWdrClk(ISP_DRV_HANDLE handle, unsigned int OnOff);
int DrvIsp_ShowIspInfo(ISP_DRV_HANDLE handle, char *sBuf, unsigned int nStrLen);
int DrvIspEnableHwRegShadow(ISP_DRV_HANDLE handle, unsigned int channel, MS_BOOL enable);
int DrvIsp_HDREnable(ISP_DRV_HANDLE handle, MS_BOOL enable);
int DrvIsp_AWB_StatsEnable(ISP_DRV_HANDLE handle, MS_BOOL enable);
int DrvIsp_AWB_GetStatsEnable(ISP_DRV_HANDLE handle, MS_BOOL *penable);
int DrvIsp_AWB_SourceSelect(ISP_DRV_HANDLE handle, ISP_AWB_SOURCE_SELECT eSource);
int DrvIsp_AWB_GetSourceSelect(ISP_DRV_HANDLE handle, ISP_AWB_SOURCE_SELECT *peSource);
int DrvIsp_AWB_StatisticConfigHDR(ISP_DRV_HANDLE handle, IspInOutAttr_t *ptIspInOutAttr, ISP_AWB_SOURCE_SELECT eAwbSrcSel);
unsigned int DrvIsp_GetDbgRotBaseAddr(ISP_DRV_HANDLE handle);
unsigned int DrvIsp_GetDbgInputLineCnt(ISP_DRV_HANDLE handle);
void DrvIsp_Dump_Reg(short unsigned int BankNo);
unsigned int DrvIsp_GetSensorFrameCount(void);
unsigned char DrvIsp_ReadDramId(void);
short unsigned int DrvIsp_ReadResolutionId(void);
MS_BOOL DrvIsp_CheckChipCapability(unsigned int u32Width, unsigned int u32Height);
MS_BOOL DrvIsp_CheckHdrCapability(void);
MS_BOOL DrvIsp_CheckRotationCapability(IspRotationType_e eRotDirection);
MS_BOOL DrvIsp_CheckLineBufferCapability(unsigned int InWidth, unsigned int *nLimitWidth);
short unsigned int DrvIsp_GetVpeCmdqFenceId(void);
unsigned char DrvIsp_ROT_GetMiuReqNum(void);
void DrvIsp_RDMA_GetMiuReqParam(unsigned char *pMiuReqThrd, unsigned char *pMiuReqMax);
void DrvIsp_WDMA_GetMiuReqParam(short unsigned int nNode, short unsigned int nIsRingMode, short unsigned int nIsAutoMode, unsigned char *pMiuReqThrd, unsigned char *pMiuReqMax);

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

int DrvIsp_ApplyDGain(ISP_DRV_HANDLE handle, IQ_WBG_CFG *wbg, unsigned int u32gain_p0_pre, unsigned int u32gain_p0, unsigned int u32gain_p1, unsigned int u32gain_post)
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

int DrvIsp_ApplyIspBypassMode(ISP_DRV_HANDLE handle)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE *hnd = isp->hal;

    return HalIsp_ApplyIspBypassMode(hnd);
}

int DrvIsp_IsHwPost3DNR(void)
{
    return HalIsp_IsHwPost3DNR();
}

int DrvIsp_HWBufferAllocSize(void)
{
    return HalIsp_HwStatisticsMemSize();
}

int DrvIsp_HWBufferAssign(ISP_DRV_HANDLE handle, unsigned int nMiuAddr, unsigned int nVirt, unsigned int nSize, unsigned char bCacheable)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;

    isp->ptHwStatisticsIpBuf.virt = (void *)((nVirt + 15) & ~15);
    isp->ptHwStatisticsIpBuf.phys = (nMiuAddr + 15) & ~15;

    HalIsp_HwStatisticsBuffAddrAssign(isp->hal, isp->ptHwStatisticsIpBuf.virt, isp->ptHwStatisticsIpBuf.phys);

    return 0;
}

int DrvIsp_AWB_SwitchHwBuffForHdrPipe(ISP_DRV_HANDLE handle, unsigned char bLongFrame)
{
    u32 uVar1;
    int iVar2;
    ISP_HAL_HANDLE hnd;

    if (*(int *)((int)handle + 8) == 0)
    {
        uVar1 = IspLogGetEn();
        if (uVar1 & 0x2)
            CamOsPrintf("%s, line:%d error!\n",__FUNCTION__,0xf4);
        iVar2 = -1;
    }
    else
    {
        hnd = *(ISP_HAL_HANDLE *)handle;
        iVar2 = *(int *)((int)handle + 4);
        uVar1 = HalIsp_HwStatisticsGetOffsetAWB((u32)(bLongFrame == 0));
        ISP_AWB_SetStatsBuf(hnd,uVar1 + iVar2);
        iVar2 = 0;
    }
    return iVar2;
}

int DrvIsp_GetStatisBufInfo(ISP_DRV_HANDLE handle, IspAllStats_t *pInfo)
{
    void *pvVar1;
    int iVar2;

    if ((handle == (ISP_DRV_HANDLE)0x0) || (pInfo == NULL))
    {
        iVar2 = -1;
    }
    else
    {
        pvVar1 = (void *)HalIsp_HwStatisticsGetBuffInfoAE(*(ISP_HAL_HANDLE *)handle,0);
        pInfo->pAE0 = pvVar1;
        pvVar1 = (void *)HalIsp_HwStatisticsGetBuffInfoAE(*(ISP_HAL_HANDLE *)handle,1);
        pInfo->pAE1 = pvVar1;
        pvVar1 = (void *)HalIsp_HwStatisticsGetBuffInfoAWB(*(ISP_HAL_HANDLE *)handle,0);
        pInfo->pAWB = pvVar1;
        pvVar1 = (void *)HalIsp_HwStatisticsGetBuffInfoHisto(*(ISP_HAL_HANDLE *)handle,0);
        pInfo->pHisto0 = pvVar1;
        pvVar1 = (void *)HalIsp_HwStatisticsGetBuffInfoHisto(*(ISP_HAL_HANDLE *)handle,1);
        pInfo->pHisto1 = pvVar1;
        pvVar1 = (void *)HalIsp_HwStatisticsGetBuffInfoAF(*(ISP_HAL_HANDLE *)handle,0);
        pInfo->pAF = pvVar1;
        pvVar1 = (void *)HalIsp_HwStatisticsGetBuffInfoAWB(*(ISP_HAL_HANDLE *)handle,1);
        pInfo->pAWB_short_frame = pvVar1;
        pvVar1 = (void *)HalIsp_HwStatisticsGetBuffInfoRGBIR(*(ISP_HAL_HANDLE *)handle,0);
        pInfo->pRGBIR = pvVar1;
        iVar2 = 0;
    }
    return iVar2;
}

int DrvIsp_BufferPtrAssign(ISP_DRV_HANDLE handle, unsigned int nVirt, IspAllStats_t *pInfo)
{
    u32 uVar1;
    u32 uVar2;
    void *pvVar3;
    u32 uVar5;

    uVar5 = nVirt + 0xf & 0xfffffff0;
    if (pInfo != NULL)
    {
        uVar1 = HalIsp_HwStatisticsGetBuffInfoAE(*(ISP_HAL_HANDLE *)handle,0);
        pvVar3 = NULL;
        if (uVar1 != 0)
        {
            uVar2 = HalIsp_HwStatisticsGetOffsetAE(0);
            pvVar3 = (void *)(uVar2 + uVar5);
        }
        pInfo->pAE0 = pvVar3;
        uVar1 = HalIsp_HwStatisticsGetBuffInfoAE(*(ISP_HAL_HANDLE *)handle,1);
        pvVar3 = NULL;
        if (uVar1 != 0)
        {
            uVar2 = HalIsp_HwStatisticsGetOffsetAE(1);
            pvVar3 = (void *)(uVar2 + uVar5);
        }
        pInfo->pAE1 = pvVar3;
        uVar1 = HalIsp_HwStatisticsGetBuffInfoAWB(*(ISP_HAL_HANDLE *)handle,0);
        pvVar3 = NULL;
        if (uVar1 != 0)
        {
            uVar2 = HalIsp_HwStatisticsGetOffsetAWB(0);
            pvVar3 = (void *)(uVar2 + uVar5);
        }
        pInfo->pAWB = pvVar3;
        uVar1 = HalIsp_HwStatisticsGetBuffInfoHisto(*(ISP_HAL_HANDLE *)handle,0);
        pvVar3 = NULL;
        if (uVar1 != 0)
        {
            uVar2 = HalIsp_HwStatisticsGetOffsetHisto(0);
            pvVar3 = (void *)(uVar2 + uVar5);
        }
        pInfo->pHisto0 = pvVar3;
        uVar1 = HalIsp_HwStatisticsGetBuffInfoHisto(*(ISP_HAL_HANDLE *)handle,1);
        pvVar3 = NULL;
        if (uVar1 != 0)
        {
            uVar2 = HalIsp_HwStatisticsGetOffsetHisto(1);
            pvVar3 = (void *)(uVar2 + uVar5);
        }
        pInfo->pHisto1 = pvVar3;
        uVar1 = HalIsp_HwStatisticsGetBuffInfoAF(*(ISP_HAL_HANDLE *)handle,0);
        pvVar3 = NULL;
        if (uVar1 != 0)
        {
            uVar2 = HalIsp_HwStatisticsGetOffsetAF(0);
            pvVar3 = (void *)(uVar2 + uVar5);
        }
        pInfo->pAF = pvVar3;
        uVar1 = HalIsp_HwStatisticsGetBuffInfoAWB(*(ISP_HAL_HANDLE *)handle,1);
        pvVar3 = NULL;
        if (uVar1 != 0)
        {
            uVar2 = HalIsp_HwStatisticsGetOffsetAWB(1);
            pvVar3 = (void *)(uVar2 + uVar5);
        }
        pInfo->pAWB_short_frame = pvVar3;
        uVar1 = HalIsp_HwStatisticsGetBuffInfoRGBIR(*(ISP_HAL_HANDLE *)handle,0);
        if (uVar1 != 0)
        {
            uVar2 = HalIsp_HwStatisticsGetOffsetRGBIR(0);
            pInfo->pRGBIR = (void *)(uVar5 + uVar2);
            return 0;
        }
        pInfo->pRGBIR = NULL;
        return 0;
    }
    return -1;
}

int DrvIsp_CopyStatisBufInfo(ISP_DRV_HANDLE handle, IspAllStats_t *pInfo, unsigned char bIsEnableEarlyAeDone)
{
    void *pvVar1;
    u32 uVar2;

    if ((handle != (ISP_DRV_HANDLE)0x0) && (pInfo != NULL))
    {
        if (bIsEnableEarlyAeDone == 0)
        {
            pvVar1 = (void *)HalIsp_HwStatisticsGetBuffInfoAE(*(ISP_HAL_HANDLE *)handle,0);
            uVar2 = HalIsp_HwStatisticsGetSizeAE();
            if ((pvVar1 != NULL) && (uVar2 != 0))
            {
                memcpy(pInfo->pAE0,pvVar1,uVar2);
            }
            pvVar1 = (void *)HalIsp_HwStatisticsGetBuffInfoHisto(*(ISP_HAL_HANDLE *)handle,0);
            uVar2 = HalIsp_HwStatisticsGetSizeHisto();
            if ((pvVar1 != NULL) && (uVar2 != 0))
            {
                memcpy(pInfo->pHisto0,pvVar1,uVar2);
            }
            pvVar1 = (void *)HalIsp_HwStatisticsGetBuffInfoHisto(*(ISP_HAL_HANDLE *)handle,1);
            uVar2 = HalIsp_HwStatisticsGetSizeHisto();
            if ((pvVar1 != NULL) && (uVar2 != 0))
            {
                memcpy(pInfo->pHisto1,pvVar1,uVar2);
            }
        }
        pvVar1 = (void *)HalIsp_HwStatisticsGetBuffInfoAWB(*(ISP_HAL_HANDLE *)handle,0);
        uVar2 = HalIsp_HwStatisticsGetSizeAWB();
        if ((pvVar1 != NULL) && (uVar2 != 0))
        {
            memcpy(pInfo->pAWB,pvVar1,uVar2);
        }
        pvVar1 = (void *)HalIsp_HwStatisticsGetBuffInfoAF(*(ISP_HAL_HANDLE *)handle,0);
        uVar2 = HalIsp_HwStatisticsGetSizeAF();
        if ((pvVar1 != NULL) && (uVar2 != 0))
        {
            memcpy(pInfo->pAF,pvVar1,uVar2);
        }
        pvVar1 = (void *)HalIsp_HwStatisticsGetBuffInfoAWB(*(ISP_HAL_HANDLE *)handle,1);
        uVar2 = HalIsp_HwStatisticsGetSizeAWB();
        if ((pvVar1 != NULL) && (uVar2 != 0))
        {
            memcpy(pInfo->pAWB_short_frame,pvVar1,uVar2);
        }
        pvVar1 = (void *)HalIsp_HwStatisticsGetBuffInfoRGBIR(*(ISP_HAL_HANDLE *)handle,0);
        uVar2 = HalIsp_HwStatisticsGetSizeRGBIR();
        if ((pvVar1 != NULL) && (uVar2 != 0))
        {
            memcpy(pInfo->pRGBIR,pvVar1,uVar2);
        }
        return 0;
    }
    return -1;
}

int DrvIsp_CopyAeStatisBufInfo(ISP_DRV_HANDLE handle, IspAllStats_t *pInfo)
{
    void *pvVar1;
    u32 uVar2;

    if ((handle != (ISP_DRV_HANDLE)0x0) && (pInfo != NULL))
    {
        pvVar1 = (void *)HalIsp_HwStatisticsGetBuffInfoAE(*(ISP_HAL_HANDLE *)handle,0);
        uVar2 = HalIsp_HwStatisticsGetSizeAE();
        if ((pvVar1 != NULL) && (uVar2 != 0))
        {
            memcpy(pInfo->pAE0,pvVar1,uVar2);
        }
        pvVar1 = (void *)HalIsp_HwStatisticsGetBuffInfoHisto(*(ISP_HAL_HANDLE *)handle,0);
        uVar2 = HalIsp_HwStatisticsGetSizeHisto();
        if ((pvVar1 != NULL) && (uVar2 != 0))
        {
            memcpy(pInfo->pHisto0,pvVar1,uVar2);
        }
        pvVar1 = (void *)HalIsp_HwStatisticsGetBuffInfoHisto(*(ISP_HAL_HANDLE *)handle,1);
        uVar2 = HalIsp_HwStatisticsGetSizeHisto();
        if ((pvVar1 != NULL) && (uVar2 != 0))
        {
            memcpy(pInfo->pHisto1,pvVar1,uVar2);
        }
        return 0;
    }
    return -1;
}

int DrvIsp_InOutModeConfig(ISP_DRV_HANDLE handle, IspInOutAttr_t *ptIspInOutAttr)
{
    ISP_CROP_WIN win;
    ISP_CROP_WIN win_00;
    ISP_PIPE_e isp_pipe;
    ISP_HAL_HANDLE hnd;
    u32 Line_00;
    IspBayerSclCfg_t tBSCfg;

    hnd = *(ISP_HAL_HANDLE *)handle;
    if (handle == (ISP_DRV_HANDLE)0x0 || hnd == (ISP_HAL_HANDLE)0x0 || ptIspInOutAttr == NULL)
        return -1;
    isp_pipe = ISP_PIPE_0;
    if (ptIspInOutAttr->bIsDomainYUV != 0)
        isp_pipe = ISP_GetYuvPipeId();
    ISP_SenBayerFmt(hnd,isp_pipe,ptIspInOutAttr->eSnrBayerID);
    ISP_SenDataType(hnd,isp_pipe,(ptIspInOutAttr->bIsDomainYUV == 0));
    ISP_InputImageResolution (hnd,isp_pipe,ptIspInOutAttr->u16InWidth - 1,ptIspInOutAttr->u16InHeight - 1);
    Line_00 = (ptIspInOutAttr->tCrop).h;
    win.y_start = (ptIspInOutAttr->tCrop).y;
    win.x_start = (ptIspInOutAttr->tCrop).x;
    win.height = Line_00;
    win.width = (ptIspInOutAttr->tCrop).w;
    ISP_SetISPCrop(hnd,isp_pipe,win);
    ISP_SetIspOutputLineCountInt(hnd,isp_pipe,((((ptIspInOutAttr->eIspRotType & ~eIspRotationType_180) == eIspRotationType_90) || (ptIspInOutAttr->eIspRotType - eIspRotationType_90_Mirror < 2)) && (ptIspInOutAttr->bIsPost3DNR != 0)) ? (ptIspInOutAttr->tCrop).w : (ptIspInOutAttr->tCrop).h);
    ISP_SetLineCountInt0(hnd,Line_00);
    if (ptIspInOutAttr->bIsDomainYUV != 0)
        ISP_SenYCOrder(hnd,isp_pipe,ptIspInOutAttr->eYuvOrder);
    memset(&tBSCfg,0,0x34);
    ISP_SetBayerScaler(hnd,isp_pipe,&tBSCfg);
    ISP_ICPASync(hnd,isp_pipe,ptIspInOutAttr->bForceIspSclAckEnable);
    ISP_EnableISP_HDR(hnd,ptIspInOutAttr->bIsEnableHdrPipe);
    if (ptIspInOutAttr->bIsEnableHdrPipe != 0)
    {
        ISP_SenBayerFmt(hnd,ISP_PIPE_1,ptIspInOutAttr->eSnrBayerID);
        ISP_SenDataType(hnd,ISP_PIPE_1,(ptIspInOutAttr->bIsDomainYUV == 0));
        ISP_InputImageResolution (hnd,ISP_PIPE_1,ptIspInOutAttr->u16InWidth - 1,ptIspInOutAttr->u16InHeight - 1);
        win_00.y_start = (ptIspInOutAttr->tCrop).y;
        win_00.x_start = (ptIspInOutAttr->tCrop).x;
        win_00.height = (ptIspInOutAttr->tCrop).h;
        win_00.width = (ptIspInOutAttr->tCrop).w;
        ISP_SetISPCrop(hnd,ISP_PIPE_1,win_00);
        ISP_SetIspOutputLineCountInt(hnd,ISP_PIPE_1,(ptIspInOutAttr->tCrop).h);
        ISP_SetHDRBufLineCountY(hnd,(ptIspInOutAttr->tCrop).h);
        ISP_SetHDRCoreLineCountY(hnd,(ptIspInOutAttr->tCrop).h);
        if (ptIspInOutAttr->bIsDomainYUV != 0)
        {
            ISP_SenYCOrder(hnd,ISP_PIPE_1,ptIspInOutAttr->eYuvOrder);
            return 0;
        }
        return 0;
    }
    return 0;
}

int DrvIsp_ConfigIspPipeSrcMux(ISP_DRV_HANDLE handle)
{
    ISP_ConfigIspPipeSrcMux(*(ISP_HAL_HANDLE *)handle);
    return 0;
}

IspCmdqIf_t *DrvIsp_ChangeCmdqIF(ISP_DRV_HANDLE handle, IspCmdqIf_t *pNew)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;

    return HalIsp_ChangeCmdqIF(isp->hal, pNew);
}

void DrvIsp_ClrCmdqIrq(ISP_DRV_HANDLE handle, unsigned int u32Event)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;

    HalIsp_ClrCmdqIrq(isp->hal, u32Event);
}

void DrvIsp_MaskCmdqIrq(ISP_DRV_HANDLE handle, unsigned int u32Event, MS_BOOL bEn)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;

    HalIsp_MaskCmdqIrq(isp->hal, u32Event, bEn);
}

void DrvIsp_ForceCmdqIrq(ISP_DRV_HANDLE handle, unsigned int u32Event, MS_BOOL bEn)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;

    HalIsp_ForceCmdqIrq(isp->hal, u32Event, bEn);
}

void DrvIsp_PollCmdqIrq(ISP_DRV_HANDLE handle, unsigned int u32Event, unsigned int u32PollTime)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;

    HalIsp_PollCmdqIrq(isp->hal, u32Event, u32PollTime);
}

unsigned int DrvIsp_GetCmdqBuffSizePerFrame(void)
{
    return HalIsp_GetCmdqBuffSizePerFrame();
}

int DrvIsp_GetIspCmdqTrigBusId(ISP_DRV_HANDLE handle, IspCmdqIrqEvent_e eIrqEvent)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;

    return ISP_GetIpCmdsqTrigBusId(isp->hal, eIrqEvent);
}

int DrvIsp_RegisterCallback(ISP_DRV_HANDLE handle, IspCbType_e eID, DrvIspCallback fpCB, void *pData)
{
    *(void **)((int)handle + eID * 8 + 0x10) = pData;
    *(DrvIspCallback *)((int)handle + eID * 8 + 0xc) = fpCB;
    return 0;
}

ISP_DRV_HANDLE DrvIsp_GetHandle(void)
{
    return &g_IspHandle;
}

ISP_DRV_HANDLE DrvIsp_Open(void)
{
    __memzero(&g_IspHandle,0x4c);
    if ((int)(IspLogGetEn() << 0x1c) < 0)
        CamOsPrintf("[%s]\n", __FUNCTION__);
    HalIsp_Init(&g_IspHandle.hal);
    DrvIsp_InitSwIfWdma(&g_IspHandle);
    DrvIsp_InitHw(&g_IspHandle);
    HalIspEnableInt(g_IspHandle.hal);
    return &g_IspHandle;
}

void DrvIsp_Close(ISP_DRV_HANDLE handle)
{
    if (handle != (ISP_DRV_HANDLE)0x0)
    {
        DrvIsp_PowerOff(handle,0);
        HalClkgenCtrl(CLKGEN_ID_ISP_IMG,5,0);
        DrvIsp_DeinitSwIfWdma(handle);
        HalIsp_Deinit(*(ISP_HAL_HANDLE *)handle);
        return;
    }
}

int DrvIsp_Resume(void)
{
    return 0;
}

int DrvIsp_Suspend(void)
{
    return 0;
}

int DrvIsp_PowerOn(ISP_DRV_HANDLE handle, unsigned char FrameModeEn)
{
    MS_BOOL enable;
    ISP_PIPE_e isp_pipe;
    ISP_HAL_HANDLE hnd;

    hnd = *(ISP_HAL_HANDLE *)handle;
    isp_pipe = ISP_PIPE_0;
    ISP_DisableISPDPClk(hnd,0);
    ISP_DisableRawDNClk(hnd,0);
    while( true )
    {
        ISP_SWReset(hnd,isp_pipe,1);
        ISP_SWReset(hnd,isp_pipe,0);
        ISP_EnableISP(hnd,isp_pipe,1);
        if (isp_pipe != ISP_PIPE_0) break;
        isp_pipe = ISP_PIPE_1;
    }
    enable = (MS_BOOL)isp_pipe;
    ISP_Isp2SclEnable(hnd,enable);
    ISP_BayerTopClkEnable(hnd,enable);
    ISP_PixelTopClkEnable(hnd,enable);
    ISP_DpcClkEnable(hnd,enable);
    ISP_WdrClkEnable(hnd,enable);
    ISP_IrqClearCounter();
    return 0;
}

int DrvIsp_PowerOff(ISP_DRV_HANDLE handle, unsigned char FrameModeEn)
{
    ISP_HAL_HANDLE hnd;

    hnd = *(ISP_HAL_HANDLE *)handle;
    ISP_SWReset(hnd,ISP_PIPE_0,1);
    ISP_SWReset(hnd,ISP_PIPE_0,0);
    ISP_SWReset(hnd,ISP_PIPE_1,1);
    ISP_SWReset(hnd,ISP_PIPE_1,0);
    ISP_Isp2SclEnable(hnd,0);
    ISP_BayerTopClkEnable(hnd,0);
    ISP_PixelTopClkEnable(hnd,0);
    ISP_DpcClkEnable(hnd,0);
    ISP_WdrClkEnable(hnd,0);
    ISP_DisableISPDPClk(hnd,1);
    ISP_DisableRawDNClk(hnd,1);
    ISP_EnableISP(hnd,ISP_PIPE_0,0);
    ISP_EnableISP(hnd,ISP_PIPE_1,0);
    return 0;
}

int DrvIsp_ResetIp(ISP_DRV_HANDLE handle, unsigned int nResetIpFlag)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    ISP_IrqResetIp(hal, nResetIpFlag);

    return 0;
}

int DrvIsp_InitHw(ISP_DRV_HANDLE handle)
{
    u32 ulisp_pipe_loop;
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    ISP_LatchMode(hal, 0);
    ISP_Kernel_GatedClk(hal, 0);
    ISP_Raw_GatedClk(hal, 1);
    ISP_ISPDP_GatedClk(hal, 0);
    for (ulisp_pipe_loop = ISP_PIPE_0; ulisp_pipe_loop < ISP_PIPE_2; ulisp_pipe_loop++)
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

int DrvIsp_InitSwIfWdma(ISP_DRV_HANDLE handle)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    HalIsp_InitSwIfWdma(hal);

    return 0;
}

int DrvIsp_DeinitSwIfWdma(ISP_DRV_HANDLE handle)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    HalIsp_DeinitSwIfWdma(hal);

    return 0;
}

int DrvIsp_GetClockIdxByRate(unsigned int u32Clk)
{
    return HalIspClkgenToId(u32Clk);
}

void DrvIsp_SetClockRate(unsigned int u32Clk)
{
    HalIspSetClockRate(u32Clk);
}

unsigned int DrvIsp_GetDefaultClock(unsigned int *pu32DefClkIdx)
{
    return HalIspGetDefaultClock(pu32DefClkIdx);
}

unsigned int DrvIsp_GetClockRateByIdx(unsigned int u32ClkIdx)
{
    return HalIspGetClockRateByIdx(u32ClkIdx);
}

unsigned int DrvIsp_GetSupportClockNum(void)
{
    return HalIspGetSupportClockNum();
}

int DrvIsp_3A_StatisticConfig(ISP_DRV_HANDLE handle, IspInOutAttr_t *ptIspInOutAttr)
{
    u16 uVar1;
    MS_BOOL enable;
    MS_BOOL enable_00;
    u16 uVar2;
    u32 uVar3;
    int iVar4;
    u32 uVar5;
    u32 uVar6;
    u32 uVar7;
    u32 uVar8;
    ISP_HAL_HANDLE hnd;
    IspInOutAttr_t *pIVar9;
    u32 u32HistoInWidth;
    MS_U32 local_78;
    u32 u32AfInWidth;
    u32 u32AfInHeight;
    ISP_HISTO_WIN histo_win;
    ISP_HISTO_ATTR histo_attr;
    RECT_t tAeCrop;
    RECT_t tAwbCrop;
    ISP_RGBIR_WIN tRgbIrWin;

    u32HistoInWidth = (ptIspInOutAttr->tCrop).w;
    local_78 = (ptIspInOutAttr->tCrop).h;
    hnd = *(ISP_HAL_HANDLE *)handle;
    uVar1 = ptIspInOutAttr->u16IQWidth;
    uVar2 = ptIspInOutAttr->u16IQHeight;
    if (handle != (ISP_DRV_HANDLE)0x0 && hnd != (ISP_HAL_HANDLE)0x0)
    {
        u32AfInWidth = u32HistoInWidth;
        u32AfInHeight = local_78;
        HalIsp_3A_StatisticConfig (hnd,ptIspInOutAttr,&tAeCrop,&tAwbCrop,&u32HistoInWidth,&local_78,&u32AfInWidth, &u32AfInHeight);
        if (ptIspInOutAttr->eSnrRgbIrId != RGBIR_NONE)
        {
            ISP_SenRGBIRFmt(hnd,ptIspInOutAttr->eSnrRgbIrId);
            ISP_IQ_WBG_LSC_ALSC_SrcSel(hnd,1);
            tRgbIrWin.roi_x_offset = 0;
            tRgbIrWin.roi_x_size = 0x7f;
            tRgbIrWin.roi_y_offset = 0;
            tRgbIrWin.roi_y_size = 0x59;
            tRgbIrWin.blk_x_offset = 0;
            tRgbIrWin.blk_y_offset = 0;
            tRgbIrWin.blk_width = (uVar1 >> 8) * 2 - 1;
            uVar3 = ((uVar2 >> 2) / 0x2d) * 2 - 1;
            tRgbIrWin.blk_height = uVar3;
            tRgbIrWin.roi_div = 0x40000 / ((tRgbIrWin.blk_width + 1) * (tRgbIrWin.blk_height + 1));
            ISP_RGBIR_SetWins(hnd,&tRgbIrWin);
            ISP_RGBIR_StatsEnable(hnd,1);
        }
        else
            {
            ISP_SenRGBIRFmt(hnd,RGBIR_R0);
            ISP_RGBIR_StatsEnable(hnd,0);
            }

        if (ptIspInOutAttr->bIsDomainYUV != 0)
        {
            ISP_AE_StatsEnable(hnd,0);
            ISP_AWB_StatsEnable(hnd,0);
        }
        else
        {
            uVar3 = ptIspInOutAttr->nIspEarlyAeDoneRatio;
            enable = ptIspInOutAttr->bAeEnable;
            enable_00 = ptIspInOutAttr->bAwbEnable;
            if (uVar3 == 0)
            {
                uVar3 = 0x55;
            }
            else if (0x32 < uVar3 - 0x32)
                uVar3 = 100;
            tAeCrop.h = (uVar3 * tAeCrop.h) / 100;
            local_78 = (local_78 * uVar3) / 100;
            if (enable != 0)
                DrvIsp_SetAeWin(handle,&ptIspInOutAttr->tAeWin,&tAeCrop,&ptIspInOutAttr->tAeWinCropMax);
            ISP_AE_StatsEnable(hnd,enable);
            DrvIsp_SetAwbWin(handle,(ISP_AWB_WIN *)&ptIspInOutAttr->tAwbWin,&tAwbCrop,&ptIspInOutAttr->tAwbWinCropMax);
            ISP_AEAWB_StatsMode(hnd,AEAWB_MODE_CONT);
            ISP_AWB_StatsEnable(hnd,enable_00);
            DrvIsp_SetHistoAttr(handle,u32HistoInWidth,local_78,&histo_attr,&histo_win);
            ISP_HISTO_SetWins(hnd,&histo_win,0);
            ISP_HISTO_SetWins(hnd,&histo_win,1);
            ISP_HISTO_StatsEnable(hnd,1,0);
            ISP_HISTO_StatsEnable(hnd,1,1);
            if ((4 < u32AfInWidth) && (4 < u32AfInHeight))
            {
                (ptIspInOutAttr->tAfWin).u32InWidth = u32AfInWidth;
                (ptIspInOutAttr->tAfWin).u32InHeight = u32AfInHeight;
                (ptIspInOutAttr->tAfWin).u16AfRoiMode = 0;
                (ptIspInOutAttr->tAfWin).u16VerticalBlockNum = 1;
                DrvIsp_SetAfROIMode(handle,AF_ROI_MODE_NORMAL,1);
                uVar3 = 0;
                pIVar9 = ptIspInOutAttr;
                do
                {
                    uVar7 = (uVar3 >> 2) * 0x100;
                    uVar8 = (uVar3 & 3) * 0x100;
                    (pIVar9->tAfWin).AfSubWin[0].y_start = uVar7;
                    (pIVar9->tAfWin).AfSubWin[0].x_start = uVar8;
                    (pIVar9->tAfWin).AfSubWin[0].y_end = uVar7 + 0xff;
                    (pIVar9->tAfWin).AfSubWin[0].x_end = uVar8 + 0xff;
                    uVar5 = (ptIspInOutAttr->tAfWin).u32InWidth;
                    uVar6 = (ptIspInOutAttr->tAfWin).u32InHeight;
                    *(u32 *)&tRgbIrWin = uVar5 * uVar8 >> 10;
                    *(u32 *)((char *)&tRgbIrWin + 8) = uVar5 * (uVar8 + 0xff) >> 10;
                    uVar5 = uVar3 + 1;
                    *(u32 *)((char *)&tRgbIrWin + 4) = uVar7 * uVar6 >> 10;
                    *(u32 *)((char *)&tRgbIrWin + 12) = uVar6 * (uVar7 + 0xff) >> 10;
                    DrvIsp_SetAfWin(handle,(ISP_AF_WIN *)&tRgbIrWin,uVar3);
                    uVar3 = uVar5;
                    pIVar9 = (IspInOutAttr_t *)&pIVar9->tCrop;
                } while (uVar5 != 0x10);
                ISP_AF_StatsEnable(hnd,1);
            }
        }
        return 0;
    }
    return -1;
}

int DrvIsp_3A_StatisticDisable(ISP_DRV_HANDLE handle)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    ISP_AF_StatsEnable(hal, 0);
    ISP_AWB_StatsEnable(hal, 0);
    ISP_AE_StatsEnable(hal, 0);
    ISP_HISTO_StatsEnable(hal, 0, 0);
    ISP_HISTO_StatsEnable(hal, 0, 1);
    ISP_RGBIR_StatsEnable(hal, 0);

    return 0;
}

int DrvIsp_StatisticsMloadMiuSel(ISP_DRV_HANDLE handle, short unsigned int statistics_mload_miu_sel)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;
    int ret_val = 0;

    ret_val |= ISP_StatisticsMloadMiuSel(hal, statistics_mload_miu_sel);

    return ret_val;
}

int DrvIsp_Statistics1MiuSel(ISP_DRV_HANDLE handle, short unsigned int statistics1_miu_sel)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;
    int ret_val = 0;

    ret_val |= ISP_Statistics1MiuSel(hal, statistics1_miu_sel);

    return ret_val;
}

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

int DrvIsp_SetHistoAttr(ISP_DRV_HANDLE handle, unsigned int InWidth, unsigned int InHeight, ISP_HISTO_ATTR *pAttr, ISP_HISTO_WIN *pStaWin)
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

int DrvIsp_SetHistoWins(ISP_DRV_HANDLE handle, ISP_HISTO_WIN *pHistoWin, int idx)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    if (pHistoWin == NULL)
        return 0;

    return ISP_HISTO_SetWins(hal, pHistoWin, idx);
}

int DrvIsp_GetHistoWins(ISP_DRV_HANDLE handle, ISP_HISTO_WIN *pHistoWin, int idx)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    if (pHistoWin == NULL)
        return 0;

    return ISP_HISTO_GetWins(hal, pHistoWin, idx);
}

int DrvIsp_SetAfROIMode(ISP_DRV_HANDLE handle, ISP_AF_ROI_MODE mode, unsigned int vertical_block_number)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    return ISP_AF_SetROIMode(hal, mode, vertical_block_number);
}

int DrvIsp_GetAfROIMode(ISP_DRV_HANDLE handle, volatile ISP_AF_ROI_MODE *pmode, unsigned int *pvertical_block_number)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    return ISP_AF_GetROIMode(hal, pmode, pvertical_block_number);
}

int DrvIsp_SetAfWin(ISP_DRV_HANDLE handle, const ISP_AF_WIN *pAfWin, int idx)
{
    return ISP_AF_SetWins(*(ISP_HAL_HANDLE *)handle,*pAfWin,idx);
}

int DrvIsp_GetAfWin(ISP_DRV_HANDLE handle, ISP_AF_WIN *pAfWin, int idx)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    if (pAfWin == NULL)
        return 0;

    return ISP_AF_GetWins(hal, pAfWin, idx);
}

int DrvIsp_SetAfFilterAttr(ISP_DRV_HANDLE handle, const ISP_AF_FILTER_ATTR *paf_filter_attr)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    return ISP_AF_SetFilterAttr(hal, paf_filter_attr);
}

int DrvIsp_GetAfFilterAttr(ISP_DRV_HANDLE handle, volatile ISP_AF_FILTER_ATTR *paf_filter_attr)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    return ISP_AF_GetFilterAttr(hal, paf_filter_attr);
}

int DrvIsp_SetAfFilterSq(ISP_DRV_HANDLE handle, const ISP_AF_FILTERSQ *paf_filtersq)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    return ISP_AF_SetFilterSq(hal, paf_filtersq);
}

int DrvIsp_GetAfFilterSq(ISP_DRV_HANDLE handle, volatile ISP_AF_FILTERSQ *paf_filtersq)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    return ISP_AF_GetFilterSq(hal, paf_filtersq);
}

int DrvIsp_IMI_Enable(ISP_DRV_HANDLE handle, MS_BOOL bIMI_En)
{
    ISP_IMI_Enable(*(u32 *)handle,bIMI_En);
    return 0;
}

int DrvIsp_IMI_ReservedSize(void)
{
    return ISP_IMI_ReservedSize();
}

int DrvIsp_DNREngineParallelMode(ISP_DRV_HANDLE handle, MS_BOOL enable)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;
    int ret_val = 0;

    ret_val |= ISP_DNREngineParallelMode(hal, enable);

    return ret_val;
}

int DrvIsp_DNREngineClockEnable(ISP_DRV_HANDLE handle, unsigned int dnr_engine, MS_BOOL dnr_enable)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;
    int ret_val = 0;

    ret_val |= ISP_DNREngineClockEnable(hal, dnr_engine, dnr_enable);

    return ret_val;
}

int DrvIsp_DNREngineSoftwareResetFor1stFrame(ISP_DRV_HANDLE handle, unsigned int dnr_engine, MS_BOOL dnr_enable)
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

int DrvIsp_DNREngineEnable(ISP_DRV_HANDLE handle, unsigned int dnr_engine, MS_BOOL dnr_enable)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;
    int ret_val = 0;

    ret_val |= ISP_DNREngineEnable(hal, dnr_engine, dnr_enable ? 1 : 0);
    return ret_val;
}

int DrvIsp_DNREngineInit(ISP_DRV_HANDLE handle, unsigned int dnr_engine, IspDNRAttr_t *DnrAttr)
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

int DrvIsp_Init_Cfg_CameraOpen(ISP_DRV_HANDLE handle, short unsigned int u16Width, short unsigned int u16Height, unsigned char u8RotationEnable)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    ISP_IQ_Init_Cfg_CameraOpen(hal, u16Width, u16Height, u8RotationEnable);

    return 0;
}

int DrvIsp_DNREngineDeInit(ISP_DRV_HANDLE handle, unsigned int dnr_engine)
{
    int ret_val = 0;

    ret_val |= DrvIsp_DNREngineEnable(handle, dnr_engine, 0);

    return ret_val;
}

int DrvIsp_HDRReadDynamicAlign(ISP_DRV_HANDLE handle, unsigned int dnr_engine, short unsigned int *pdnr_iq_dynamic_est)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    return ISP_HDRReadDynamicAlignEst(hal, dnr_engine, pdnr_iq_dynamic_est);
}

int DrvIsp_DNRReadIQNoiseEst(ISP_DRV_HANDLE handle, unsigned int dnr_engine, short unsigned int *pdnr_iq_noise_est)
{
    int iVar1;

    iVar1 = ISP_DNRReadIQNoiseEst(*(ISP_HAL_HANDLE *)handle,dnr_engine,pdnr_iq_noise_est);
    return iVar1;
}

int DrvIsp_DNRMIUSel(ISP_DRV_HANDLE handle, unsigned int dnr_engine, short unsigned int dnr_miu_sel)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;
    int ret_val = 0;

    ret_val |= ISP_DNRRdmaMiuSel(hal, dnr_engine, dnr_miu_sel);
    ret_val |= ISP_DNRWdmaMiuSel(hal, dnr_engine, dnr_miu_sel);

    return ret_val;
}

unsigned int DrvIsp_3DNR_CalRefBufSize(IspDNRAttr_t *ptDnrAttr)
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

unsigned int DrvIsp_3DNR_CalHistBufSize(IspDNRAttr_t *ptDnrAttr)
{
    u32 nRetReqSize = 0;

    if (ptDnrAttr)
        nRetReqSize = HalIsp_3DNR_CalHistBufSize(ptDnrAttr->u16InWidth, ptDnrAttr->u16InHeight, ptDnrAttr->ePreHistDS);

    return nRetReqSize;
}

int DrvIsp_ROTSetFramePeriod(ISP_DRV_HANDLE handle, unsigned int frame_period_by_us, short unsigned int u16InWidth, short unsigned int u16InHeight)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    return ISP_ROTSetFramePeriod(hal, frame_period_by_us, u16InWidth, u16InHeight);
}

MS_BOOL DrvIsp_RotEngineIsEnable(IspRotationType_e eRotDirection)
{
    return ISP_RotEngineIsEnable(eRotDirection);
}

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

unsigned int DrvIsp_MotionCalBufSize(unsigned int u32InWidth, unsigned int u32InHeight)
{
    u32 nRetReqSize;

    nRetReqSize = ISP_MotionCalRefBufSize(u32InWidth, u32InHeight);

    return nRetReqSize;
}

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

int DrvIsp_MotionEngineDeInit(ISP_DRV_HANDLE handle)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;
    int ret_val = 0;

    ret_val |= ISP_MotionEnable(hal, 0);

    return ret_val;
}

inline MS_BOOL DrvIsp_NE_IsSupported(void)
{
    return ISP_NE_IsSupported();
}

unsigned int DrvIsp_NE_CalBufSize(unsigned int u32InWidth, unsigned int u32InHeight)
{
    return ISP_NE_CalRefBufSize(u32InWidth, u32InHeight);
}

int DrvIsp_NE_EngineInit(ISP_DRV_HANDLE handle, IspROTAttr_t *RotAttr, IspMotionAttr_t *pMotionAttr)
{
    u32 uVar2;
    u32 uVar3;
    ISP_HAL_HANDLE hnd;

    hnd = *(ISP_HAL_HANDLE *)handle;
    if ((ISP_NE_IsSupported() != 0) && ISP_RotEngineIsEnable(pMotionAttr->eRotType) == 0)
    {
        uVar2 = ISP_ROTSetRDMARingMode(hnd,RotAttr->bRingMode,4);
        uVar3 = ISP_MotionSetBaseAddr (hnd,pMotionAttr->u32MotBaseWdmaAddr,pMotionAttr->u32MotBaseRdmaAddr, pMotionAttr->bRingMode);
        return ISP_NE_Enable(hnd,1) | uVar2 | uVar3;
    }
    return ISP_NE_Enable(hnd,0);
}

int DrvIsp_NE_EngineDeInit(ISP_DRV_HANDLE handle)
{
    int ret_val = 0;
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    ret_val |= ISP_NE_Enable(hal, 0);

    return ret_val;
}

void DrvIsp_WDRSetWdrMloadBuffer(ISP_DRV_HANDLE handle, unsigned int u32Buffer)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    ISP_WDRSetWdrMloadBuffer(hal, u32Buffer);
}

void DrvIsp_WDRSetWdrGlobalSize(ISP_DRV_HANDLE handle, short unsigned int u16Width, short unsigned int u16Height)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    ISP_WDRSetWdrGlobalSize(hal, u16Width, u16Height);
}

void DrvIsp_WDRSetWdrLocalSize(ISP_DRV_HANDLE handle, short unsigned int u16Width, short unsigned int u16Height)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    ISP_WDRSetWdrLocalSize(hal, u16Width, u16Height);
}

void DrvIsp_WDRSetWdrLocalSizeEX(ISP_DRV_HANDLE handle, short unsigned int u16Width, short unsigned int u16Height, unsigned char u8BoxNum, unsigned char u8BoxToWinRatio)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    ISP_WDRSetWdrLocalSizeEX(hal, u16Width, u16Height, u8BoxNum, u8BoxToWinRatio);
}

int DrvIsp_WDRReadDefogStatic(ISP_DRV_HANDLE handle, short unsigned int *pdefog_statis)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    return ISP_WDRReadDefogStatis(hal, pdefog_statis);
}

int DrvIsp_WDRMultipleFrameEnable(ISP_DRV_HANDLE handle, MS_BOOL bEnable)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    return ISP_WDRMultipleFrameEnable(hal, bEnable);
}

void DrvIsp_SaveDebugValue(ISP_DRV_HANDLE handle, short unsigned int value)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    ISP_SaveDebugValue(hal, value);
}

unsigned int DrvIsp_GetYuvPipeId(void)
{
    return ISP_GetYuvPipeId();
}

unsigned int DrvIsp_Vif_GetHdrChOffset(void)
{
    return HalIspVif_GetHdrChOffset();
}

unsigned int DrvIsp_Vif_GetInputMask(ISP_DRV_HANDLE handle)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    return HalIspVif_GetSensorMask(hal);
}

unsigned int DrvIsp_Vif_InputMask(ISP_DRV_HANDLE handle, unsigned int ch, unsigned int OnOff)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    return HalIspVif_SensorMask(hal, ch, OnOff);
}

unsigned int DrvIsp_GetIspInputMask(ISP_DRV_HANDLE handle, unsigned int ch)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    return HalIspGetInputMask(hal, ch);
}

unsigned int DrvIsp_SetIspInputMask(ISP_DRV_HANDLE handle, unsigned int ch, unsigned int OnOff)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    return HalIspInputMask(hal, ch, OnOff);
}

int DrvIsp_SetWdrClk(ISP_DRV_HANDLE handle, unsigned int OnOff)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    return ISP_WdrClkEnable(hal, OnOff);
}

int DrvIsp_ShowIspInfo(ISP_DRV_HANDLE handle, char *sBuf, unsigned int nStrLen)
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

int DrvIsp_HDREnable(ISP_DRV_HANDLE handle, MS_BOOL enable)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    return ISP_EnableISP_HDR(hal, enable);
}

int DrvIsp_AWB_StatsEnable(ISP_DRV_HANDLE handle, MS_BOOL enable)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    return ISP_AWB_StatsEnable(hal, enable);
}

int DrvIsp_AWB_GetStatsEnable(ISP_DRV_HANDLE handle, MS_BOOL *penable)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    return ISP_AWB_GetStatsEnable(hal, penable);
}

int DrvIsp_AWB_SourceSelect(ISP_DRV_HANDLE handle, ISP_AWB_SOURCE_SELECT eSource)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    return ISP_AWB_SourceSelect(hal, eSource);
}

int DrvIsp_AWB_GetSourceSelect(ISP_DRV_HANDLE handle, ISP_AWB_SOURCE_SELECT *peSource)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    return ISP_AWB_GetSourceSelect(hal, peSource);
}

int DrvIsp_AWB_StatisticConfigHDR(ISP_DRV_HANDLE handle, IspInOutAttr_t *ptIspInOutAttr, ISP_AWB_SOURCE_SELECT eAwbSrcSel)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    RECT_t tAwbCrop;

    if (isp != NULL && isp->hal != NULL)
    {
        HalIsp_AWB_StatisticSrcConfig(isp->hal, ptIspInOutAttr, eAwbSrcSel, &tAwbCrop);
        DrvIsp_SetAwbWin(handle, (ISP_AWB_WIN *)&ptIspInOutAttr->tAwbWin, &tAwbCrop, &ptIspInOutAttr->tAwbWinCropMax);
        return 0;
    }
    return -1;
}

unsigned int DrvIsp_GetDbgRotBaseAddr(ISP_DRV_HANDLE handle)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    return ISP_GetDbgRotBaseAddr(hal);
}

unsigned int DrvIsp_GetDbgInputLineCnt(ISP_DRV_HANDLE handle)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    return ISP_GetDbgInputLineCnt(hal);
}

void DrvIsp_Dump_Reg(short unsigned int BankNo)
{
    ISP_HAL_Dump_Reg(BankNo);
}

unsigned int DrvIsp_GetSensorFrameCount(void)
{
    return HalIsp_GetSensorFrameCount();
}

unsigned char DrvIsp_ReadDramId(void)
{
    return HalIsp_ReadDramId();
}

short unsigned int DrvIsp_ReadResolutionId(void)
{
    return HalIsp_ReadResolutionId();
}

MS_BOOL DrvIsp_CheckChipCapability(unsigned int u32Width, unsigned int u32Height)
{
    return HalIsp_CheckChipCapability(u32Width, u32Height);
}

MS_BOOL DrvIsp_CheckHdrCapability(void)
{
    return HalIsp_CheckHdrCapability();
}

MS_BOOL DrvIsp_CheckRotationCapability(IspRotationType_e eRotDirection)
{
    return HalIsp_CheckRotationCapability(eRotDirection);
}

MS_BOOL DrvIsp_CheckLineBufferCapability(unsigned int InWidth, unsigned int *nLimitWidth)
{
    return HalIsp_CheckLineBufferCapability(InWidth, nLimitWidth);
}

short unsigned int DrvIsp_GetVpeCmdqFenceId(void)
{
    return HalIsp_GetVpeCmdqFenceId();
}

unsigned char DrvIsp_ROT_GetMiuReqNum(void)
{
    return HalIsp_ROT_GetMiuReqNum();
}

void DrvIsp_RDMA_GetMiuReqParam(unsigned char *pMiuReqThrd, unsigned char *pMiuReqMax)
{
    HalIsp_RDMA_GetMiuReqParam(pMiuReqThrd, pMiuReqMax);
}

void DrvIsp_WDMA_GetMiuReqParam(short unsigned int nNode, short unsigned int nIsRingMode, short unsigned int nIsAutoMode, unsigned char *pMiuReqThrd, unsigned char *pMiuReqMax)
{
    HalIsp_WDMA_GetMiuReqParam(nNode, nIsRingMode, nIsAutoMode, pMiuReqThrd, pMiuReqMax);
}
