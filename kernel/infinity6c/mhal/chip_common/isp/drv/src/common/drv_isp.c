#include "cam_os_wrapper.h"
#include "../../../../common/mhal_common.h"
#include "../../../hal/infinity6c/pub/Infinity6c_reg_isp_3dnr00.h"
#include "../../../hal/infinity6c/pub/Infinity6c_reg_isp_3dnr01.h"
#include "../../../hal/infinity6c/pub/Infinity6c_reg_isp_3dnr02.h"
#include "../../../hal/infinity6c/pub/Infinity6c_reg_isp_3dnr03.h"
#include "../../../hal/infinity6c/pub/Infinity6c_reg_isp_af.h"
#include "../../../hal/infinity6c/pub/Infinity6c_reg_isp_af1.h"
#include "../../../hal/infinity6c/pub/Infinity6c_reg_isp_alsc.h"
#include "../../../hal/infinity6c/pub/Infinity6c_reg_isp_ci.h"
#include "../../../hal/infinity6c/pub/Infinity6c_reg_isp_ct_spk.h"
#include "../../../hal/infinity6c/pub/Infinity6c_reg_isp_decomp.h"
#include "../../../hal/infinity6c/pub/Infinity6c_reg_isp_dpc.h"
#include "../../../hal/infinity6c/pub/Infinity6c_reg_isp_ee.h"
#include "../../../hal/infinity6c/pub/Infinity6c_reg_isp_fbcd.h"
#include "../../../hal/infinity6c/pub/Infinity6c_reg_isp_fpn.h"
#include "../../../hal/infinity6c/pub/Infinity6c_reg_isp_gain0.h"
#include "../../../hal/infinity6c/pub/Infinity6c_reg_isp_gain1.h"
#include "../../../hal/infinity6c/pub/Infinity6c_reg_isp_hdr.h"
#include "../../../hal/infinity6c/pub/Infinity6c_reg_isp_hdr1.h"
#include "../../../hal/infinity6c/pub/Infinity6c_reg_isp_ldc.h"
#include "../../../hal/infinity6c/pub/Infinity6c_reg_isp_log.h"
#include "../../../hal/infinity6c/pub/Infinity6c_reg_isp_lsc.h"
#include "../../../hal/infinity6c/pub/Infinity6c_reg_isp_mlnr0.h"
#include "../../../hal/infinity6c/pub/Infinity6c_reg_isp_mlnr1.h"
#include "../../../hal/infinity6c/pub/Infinity6c_reg_isp_mload.h"
#include "../../../hal/infinity6c/pub/Infinity6c_reg_isp_patgen.h"
#include "../../../hal/infinity6c/pub/Infinity6c_reg_isp_pxl0.h"
#include "../../../hal/infinity6c/pub/Infinity6c_reg_isp_pxl1.h"
#include "../../../hal/infinity6c/pub/Infinity6c_reg_isp_rgbir.h"
#include "../../../hal/infinity6c/pub/Infinity6c_reg_isp_rot.h"
#include "../../../hal/infinity6c/pub/Infinity6c_reg_isp_shp.h"
#include "../../../hal/infinity6c/pub/Infinity6c_reg_isp_sta.h"
#include "../../../hal/infinity6c/pub/Infinity6c_reg_isp_tnr.h"
#include "../../../hal/infinity6c/pub/Infinity6c_reg_isp_vif.h"
#include "../../../hal/infinity6c/pub/Infinity6c_reg_isp_wdr0.h"
#include "../../../hal/infinity6c/pub/Infinity6c_reg_isp_wdr1.h"
#include "../../../hal/infinity6c/pub/Infinity6c_reg_isp_wdr2.h"
#include "../../../hal/infinity6c/pub/Infinity6c_reg_isp_xnr_pfc.h"
#include "../../../hal/infinity6c/pub/Infinity6c_reg_isp_xvr.h"
#include "../../../hal/infinity6c/pub/Infinity6c_reg_isp_yee00.h"
#include "../../../hal/infinity6c/pub/Infinity6c_reg_isp_yee01.h"
#include "../../../hal/infinity6c/pub/Infinity6c_reg_isp_yee02.h"
#include "../../../hal/infinity6c/pub/Infinity6c_reg_isp_yee10.h"
#include "../../../hal/infinity6c/pub/Infinity6c_reg_isp_yee11.h"
#include "../../../hal/infinity6c/pub/Infinity6c_reg_isp_yee12.h"
#include "../../../hal/infinity6c/pub/Infinity6c_reg_isp_yuv.h"
#include "../../../hal/infinity6c/pub/Infinity6c_reg_isp0.h"
#include "../../../hal/infinity6c/pub/Infinity6c_reg_isp1.h"
#include "../../../hal/infinity6c/pub/Infinity6c_reg_isp2.h"
#include "../../../../cmdq/drv/pub/mhal_cmdq.h"
#include "../../../hal/infinity6c/pub/hal_isp_af.h"
#include "../../../common/drv_ms_isp_general.h"
#include "../../../../common/hal_isp_cmdq_if.h"
#include "../../../hal/infinity6c/pub/hal_isp.h"
#include "../../../hal/infinity6c/pub/hal_isp_shadow.h"
#include "../../../../mload/hal/infinity6c/inc/hal_mload.h"
#include "../../pub/drv_isp_shadow.h"
#include "../../pub/drv_isp.h"
#include "../../inc/drv_isp_private.h"
#include "../../../hal/infinity6c/pub/hal_interrupt_handler.h"
#include "../../inc/isplog.h"
#include "../../../hal/infinity6c/inc/hal_clkpad.h"

#define ISP_DEV_MAX 1
#define ISP_IS_IN_SEG(seg) (nSegStart == 0 || (nSegStart <= (seg) && nSegEnd >= (seg)))
#define ISP_DRV_LOG(fmt, ...)                \
    do                                       \
    {                                        \
        if (IspLogGetEn() & 0x1)             \
            CamOsPrintf(fmt, ##__VA_ARGS__); \
    } while (0)
#define ISP_DRV_ERR(fmt, ...)                \
    do                                       \
    {                                        \
        if (IspLogGetEn() & 0x2)             \
            CamOsPrintf(fmt, ##__VA_ARGS__); \
    } while (0)

int DrvIspApplyShadow(ISP_DRV_HANDLE handle, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, ISP_SHAD_ENUM BlkInd);
int DrvIspApplySimpleBayerShadow(ISP_DRV_HANDLE handle, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, ISP_SHAD_ENUM BlkInd);
int DrvIspApplyShadowSegment(ISP_DRV_HANDLE handle, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, ISP_SEG_ENUM eSegIdx);
int DrvIspApplyDGain(ISP_DRV_HANDLE handle, IqWbgCfg_t *wbg, u32 u32gain_p0_pre, u32 u32gain_p0, u32 u32gain_p1, u32 u32gain_post, u32 nGainGroup);
int DrvIspApplyIspBypassMode(ISP_DRV_HANDLE handle);
int DrvIspDisableIqMotionMode(ISP_DRV_HANDLE handle);
int DrvIspIsPreRotMode(IspRotationType_e eRotType);
int DrvIspIsHwPost3DNR(void);
int DrvIspGetHwStatisticsBufferSize(void);
int DrvIspAssignHwStatisticsBuffer(ISP_DRV_HANDLE handle, ss_miu_addr_t nMiuAddr, void *pVirt, u32 nSize, u8 bCacheable);
int DrvIspResetHwStatisticsBufferAddr(ISP_DRV_HANDLE handle);
int DrvIspAwbSwitchHwStatsForHdrPipe(ISP_DRV_HANDLE handle, u8 bLongFrame);
int DrvIspHistoSwitchHwBuffForHdrPipe(ISP_DRV_HANDLE handle, u8 bLongFrame, int idx);
int DrvIspGetStatisticsBufInfo(ISP_DRV_HANDLE handle, IspAllStats_t *pInfo);
int DrvIspAssignStatisticsBufInfo(ISP_DRV_HANDLE handle, void *pVirt, IspAllStats_t *pInfo);
int DrvIspCopyStatisBufInfo(ISP_DRV_HANDLE handle, IspAllStats_t *pInfo);
MS_BOOL DrvIspIsFrameMode(IspInOutMode_e eMode);
int DrvIspInOutModeConfig(ISP_DRV_HANDLE handle, IspInOutAttr_t *ptIspInOutAttr, u32 nSegStart, u32 nSegEnd);
void DrvIspConfigAckTie1(ISP_DRV_HANDLE handle, u32 nPipe, MS_BOOL bEn);
int DrvIspConfigIspPipeSrcMux(ISP_DRV_HANDLE handle, unsigned int nPipe, unsigned int nAffId, unsigned int nVcCh);
void DrvIspIspMaskIntAll(ISP_DRV_HANDLE handle);
IspCmdqIf_t *DrvIspChangeCmdqIF(ISP_DRV_HANDLE handle, IspCmdqIf_t *pNew);
void DrvIspClrCmdqIrq(ISP_DRV_HANDLE handle, u32 u32Event);
void DrvIspMaskCmdqIrq(ISP_DRV_HANDLE handle, u32 u32Event, MS_BOOL bEn);
void DrvIspForceCmdqIrq(ISP_DRV_HANDLE handle, u32 u32Event, MS_BOOL bEn);
void DrvIspPollCmdqIrq(ISP_DRV_HANDLE handle, u32 u32Event, u32 u32PollTime);
void DrvIspPollCmdqRegValue(ISP_DRV_HANDLE handle, u32 u32Event, u32 nValue, u32 nMask, u32 u32PollTime);
u32 DrvIspGetCmdqBuffSizePerFrame(void);
int DrvIspGetIspCmdqTrigBusId(u32 nDevId, ISP_DRV_HANDLE handle, IspCmdqIrqEvent_e eIrqEvent);
int DrvIsp_RegisterCallback(ISP_DRV_HANDLE handle, IspCbType_e eID, DrvIspCallback fpCB, void *pData);
ISP_DRV_HANDLE DrvIspGetHandle(u32 nDevId);
ISP_DRV_HANDLE DrvIspOpen(u32 nDevId);
void DrvIspClose(u32 nDevId, ISP_DRV_HANDLE handle);
int DrvIspResume(u32 nDevId);
int DrvIspSuspend(u32 nDevId);
int DrvIspPowerOn(u32 nDevId, ISP_DRV_HANDLE handle, u8 FrameModeEn);
int DrvIspPowerOff(u32 nDevId, ISP_DRV_HANDLE handle, u8 FrameModeEn);
int DrvIspPowerOffYuvPipe(ISP_DRV_HANDLE handle);
int DrvIspResetIp(ISP_DRV_HANDLE handle, u32 nResetIpFlag);
int DrvIspInitHw(ISP_DRV_HANDLE handle);
int DrvIspInitSwIfWdma(ISP_DRV_HANDLE handle);
int DrvIspDeinitSwIfWdma(ISP_DRV_HANDLE handle);
s32 DrvIspGetClockIdxByRate(u32 nDevId, u32 u32Clk);
void DrvIspSetClockRate(u32 nDevId, u32 u32Clk);
u32 DrvIspGetDefaultClock(u32 nDevId, u32 *pu32DefClkIdx);
u32 DrvIspGetClockRateByIdx(u32 nDevId, u32 u32ClkIdx);
u32 DrvIspGetSupportClockNum(u32 nDevId);
int DrvIspLogGamma16to12Enable(ISP_DRV_HANDLE handle, u32 id, MS_BOOL enable);
int DrvIsp3aStatisticConfig(ISP_DRV_HANDLE handle, IspInOutAttr_t *ptIspInOutAttr);
int DrvIsp3aStatisticDisable(ISP_DRV_HANDLE handle);
int DrvIspReadWdrTbl(ISP_DRV_HANDLE handle, HalIspRegShadow_t *pIspShd, ISP_SHAD_ENUM BlkInd);
int DrvIspSetAeWin(ISP_DRV_HANDLE handle, ISP_AE_WIN *pAeWin, const RECT_t *pCropRect, const RECT_t *pCropMax);
int DrvIspSetAwbWin(ISP_DRV_HANDLE handle, ISP_AWB_WIN *pAwbWin, const RECT_t *pCropRect, const RECT_t *pCropMax);
inline int DrvIspSetHistoAttr(ISP_DRV_HANDLE handle, u32 InWidth, u32 InHeight, ISP_HISTO_ATTR *pAttr, ISP_HISTO_WIN *pStaWin);
int DrvIspSetHistoWins(ISP_DRV_HANDLE handle, ISP_HISTO_WIN *pHistoWin, int idx);
int DrvIspGetHistoWins(ISP_DRV_HANDLE handle, ISP_HISTO_WIN *pHistoWin, int idx);
int DrvIspSetAfRoiMode(ISP_DRV_HANDLE handle, ISP_AF_ROI_MODE_e mode, u32 vertical_block_number);
int DrvIspGetAfRoiMode(ISP_DRV_HANDLE handle, volatile ISP_AF_ROI_MODE_e *pmode, u32 *pvertical_block_number);
int DrvIspSetAfBnr(ISP_DRV_HANDLE handle, const IspAfBnr_t *pData);
int DrvIspGetAfBnr(ISP_DRV_HANDLE handle, volatile IspAfBnr_t *pData);
int DrvIspSetAfYParam(ISP_DRV_HANDLE handle, u8 r, u8 g, u8 b);
int DrvIspGetAfYParam(ISP_DRV_HANDLE handle, u8 *r, u8 *g, u8 *b);
int DrvIspSetAfSource(ISP_DRV_HANDLE handle, u8 *source);
int DrvIspGetAfSource(ISP_DRV_HANDLE handle, u8 *select);
int DrvIspSetAeSource(ISP_DRV_HANDLE handle, u8 *source);
int DrvIspSetAwbSource(ISP_DRV_HANDLE handle, u8 *source);
int DrvIspSetAfWin(ISP_DRV_HANDLE handle, const ISP_AF_WIN *pAfWin, int idx, u32 nWidth, u32 nHeight, u8 af_src, u8 gmode_en);
int DrvIspGetAfWin(ISP_DRV_HANDLE handle, ISP_AF_WIN *pAfWin, int idx);
int DrvIspSetAfFilterAttr(ISP_DRV_HANDLE handle, const IspAfFilterAttr_t *paf_filter_attr);
int DrvIspGetAfFilterAttr(ISP_DRV_HANDLE handle, volatile IspAfFilterAttr_t *paf_filter_attr);
int DrvIspSetAfFilterSq(ISP_DRV_HANDLE handle, const IspAfFilterSq_t *paf_filtersq);
int DrvIspGetAfFilterSq(ISP_DRV_HANDLE handle, volatile IspAfFilterSq_t *paf_filtersq);
int DrvIspSetAfPreFilter(ISP_DRV_HANDLE handle, const IspAfPreFilter_t *pData);
int DrvIspGetAfPreFilter(ISP_DRV_HANDLE handle, volatile IspAfPreFilter_t *pData);
int DrvIspSetAfFirFilter(ISP_DRV_HANDLE handle, const IspAfFirFilter_t *pData);
int DrvIspGetAfFirFilter(ISP_DRV_HANDLE handle, volatile IspAfFirFilter_t *pData);
int DrvIspSetAfYMap(ISP_DRV_HANDLE handle, const IspAfYMap_t *pData);
int DrvIspGetAfYMap(ISP_DRV_HANDLE handle, volatile IspAfYMap_t *pData);
int DrvIspSetAfLdg(ISP_DRV_HANDLE handle, const IspAfLdg_t *pData);
int DrvIspGetAfLdg(ISP_DRV_HANDLE handle, volatile IspAfLdg_t *pData);
int DrvIspSetAfPeakMode(ISP_DRV_HANDLE handle, const IspAfPeakMode_t *pData);
int DrvIspGetAfPeakMode(ISP_DRV_HANDLE handle, volatile IspAfPeakMode_t *pData);
int DrvIspSetAfGMode(ISP_DRV_HANDLE handle, const IspAfGMode_t *pData);
int DrvIspGetAfGMode(ISP_DRV_HANDLE handle, volatile IspAfGMode_t *pData);
int DrvIsp3dnrPvEnable(ISP_DRV_HANDLE handle);
inline int DrvIsp3dnrManualSwingRounderEnable(ISP_DRV_HANDLE handle, MS_BOOL bEn);
int DrvIsp3dnrAutoSwingRounderEnable(ISP_DRV_HANDLE handle, MS_BOOL bEn);
int DrvIspImiEnable(ISP_DRV_HANDLE handle, MS_BOOL bIMI_En, ss_miu_addr_t nMiuAddr);
int DrvIspImiReservedSize(void);
int DrvIspImiGetWidthLimit(void);
u32 DrvIspTnrGetBufSize(IspDNRAttr_t *ptDnrAttr);
int DrvIspTnrEngineInit(ISP_DRV_HANDLE handle, IspMotionAttr_t *pMotionAttr, Isp3DNRCompressLevel_e eDnrCompressLevel);
int DrvIspTnrEngineDeInit(ISP_DRV_HANDLE handle);
int DrvIspTnrEngineEnable(ISP_DRV_HANDLE handle, MS_BOOL bEn);
int DrvIspTnrEngineUpdate(ISP_DRV_HANDLE handle, Isp3DNRCompressLevel_e eDnrCompressLevel, u32 u32FrameCount);
int DrvIspDnrEngineClockEnable(ISP_DRV_HANDLE handle, u32 dnr_engine, MS_BOOL dnr_enable);
int DrvIspDnrEngineTrigger1stFrame(ISP_DRV_HANDLE handle, u32 dnr_engine, MS_BOOL dnr_enable);
int DrvIspDnrEngineAfter1stFrame(ISP_DRV_HANDLE handle, u32 dnr_engine, MS_BOOL dnr_enable, u32 u32FrameCount, IspInOutAttr_t *ptIspInOutAttr);
int DrvIspDnrEngineEnable(ISP_DRV_HANDLE handle, u32 dnr_engine, MS_BOOL dnr_enable);
int DrvIspDnrEngineInit(ISP_DRV_HANDLE handle, u32 dnr_engine, IspDNRAttr_t *DnrAttr);
int DrvIspInitCfgCameraOpen(ISP_DRV_HANDLE handle, u16 u16Width, u16 u16Height, u8 u8RotationEnable);
inline int DrvIspVipStatisticCfg(ISP_DRV_HANDLE handle, u16 u16Width, u16 u16Height, MS_BOOL bEn);
int DrvIspDnrEngineDeInit(ISP_DRV_HANDLE handle, u32 dnr_engine);
int DrvIspHdrReadDynamicAlign(ISP_DRV_HANDLE handle, u32 dnr_engine, u16 *pdnr_iq_dynamic_est);
int DrvIspDnrReadIqNoiseEst(ISP_DRV_HANDLE handle, u32 dnr_engine, u16 *pdnr_iq_noise_est, u16 *pSrcNE);
int DrvIspDnrMiuSel(ISP_DRV_HANDLE handle, u32 dnr_engine, u16 dnr_miu_sel);
u32 DrvIsp3dnrGetRefBufSize(IspDNRAttr_t *ptDnrAttr);
u32 DrvIsp3dnrGetHistBufSize(IspDNRAttr_t *ptDnrAttr);
int DrvIspRotSetFramePeriod(u32 nDevId, ISP_DRV_HANDLE handle, u32 frame_period_by_us, u16 u16InWidth, u16 u16InHeight);
MS_BOOL DrvIsp3DnrRotEngineIsTrue(IspRotationType_e eRotDirection);
int DrvIspRotEngineInit(u32 nDevId, ISP_DRV_HANDLE handle, IspROTAttr_t *RotAttr);
int DrvIspRotEngineDeInit(ISP_DRV_HANDLE handle);
int DrvIspRotEngineInitEx(u32 nDevId, ISP_DRV_HANDLE handle, IspROTAttr_t *ptRotAttr, IspRotParam_t *ptIspRotParam_t);
u32 DrvIspRotCalBufSize(IspRotParam_t *ptIspRotParam_t, u16 u16IsRealTimeMode, u16 u16IsCalClockCost);
void DrvIspRotReleaseBufSize(IspRotParam_t *ptIspRotParam_t);
u32 DrvIspMotionCalBufSize(u32 u32InWidth, u32 u32InHeight);
u8 DrvIspMotionRdmaGetMiuReqNum(void);
int DrvIspMotionEngineInit(ISP_DRV_HANDLE handle, IspMotionAttr_t *pMotionAttr);
int DrvIspMotionEngineDeInit(ISP_DRV_HANDLE handle);
inline MS_BOOL DrvIspNeIsSupported(void);
u32 DrvIspNeCalBufSize(void);
int DrvIspNeEngineInit(ISP_DRV_HANDLE handle, IspROTAttr_t *RotAttr, IspMotionAttr_t *pMotionAttr);
int DrvIspNeEngineDeInit(ISP_DRV_HANDLE handle);
u32 DrvIspWdrGetBigBufSize(void);
u32 DrvIspWdrGetSmallBufSize(void);
void DrvIspWdrSetBigBaseAddr(ISP_DRV_HANDLE handle, ss_miu_addr_t u32Buffer);
void DrvIspWdrSetSmallBaseAddr(ISP_DRV_HANDLE handle, ss_miu_addr_t u32Buffer);
void DrvIspWdrSetMloadBuffer(ISP_DRV_HANDLE handle, ss_miu_addr_t u32Buffer);
void DrvIspWdrSetLocalSizeEX(ISP_DRV_HANDLE handle, u16 u16Width, u16 u16Height, u8 u8BoxNum, u8 u8BoxToWinRatio);
int DrvIspWdrMultipleFrameEnable(ISP_DRV_HANDLE handle, MS_BOOL bEnable);
int DrvIspWdrTrigger1stFrame(ISP_DRV_HANDLE handle);
void DrvIspSaveDebugValue(ISP_DRV_HANDLE handle, u16 value);
unsigned int DrvIspGetYuvPipeId(void);
unsigned int DrvIspVifGetHdrChOffset(void);
unsigned int DrvIspVifGetInputMask(ISP_DRV_HANDLE handle);
u32 DrvIspVifSetInputMask(ISP_DRV_HANDLE handle, u32 ch, u32 OnOff);
int DrvIspVifVcMux2PipeSelect(ISP_DRV_HANDLE handle, u32 ch, u32 OnOff, u32 nFifoSel);
int DrvIspVifVcMuxGetAfifoSelect(ISP_DRV_HANDLE handle, u32 ch);
u32 DrvIspSetIspInputMaskRegShadow(ISP_DRV_HANDLE handle, u32 ch, MS_BOOL OnOff);
u32 DrvIspGetIspInputMask(ISP_DRV_HANDLE handle, u32 ch);
u32 DrvIspSetIspInputMask(ISP_DRV_HANDLE handle, u32 ch, u32 OnOff, u32 u32ShadowEn, u32 uDisableTimeOut);
int DrvIspWdrClkEnable(ISP_DRV_HANDLE handle, u32 OnOff);
int DrvIspShowIspInfo(ISP_DRV_HANDLE handle, char *sBuf, u32 nStrLen);
int DrvIspEnableHwRegShadow(ISP_DRV_HANDLE handle, unsigned int channel, MS_BOOL enable);
int DrvIspHdrEngineEnable(ISP_DRV_HANDLE handle, MS_BOOL enable);
int DrvIspAwbStatsEnable(ISP_DRV_HANDLE handle, MS_BOOL enable);
int DrvIspAwbGetStatsEnable(ISP_DRV_HANDLE handle, MS_BOOL *penable);
int DrvIspAwbSetSourceSelect(ISP_DRV_HANDLE handle, ISP_AWB_SOURCE_SELECT_e eSource);
int DrvIspAwbGetSourceSelect(ISP_DRV_HANDLE handle, ISP_AWB_SOURCE_SELECT_e *peSource);
int DrvIspAwbStatisticConfigHdr(ISP_DRV_HANDLE handle, IspInOutAttr_t *ptIspInOutAttr, ISP_AWB_SOURCE_SELECT_e eAwbSrcSel);
int DrvIspHistoStatsEnable(ISP_DRV_HANDLE handle, MS_BOOL enable, int idx);
int DrvIspHistoGetStatsEnable(ISP_DRV_HANDLE handle, MS_BOOL *penable, int idx);
int DrvIspHistoGetSourceSelect(ISP_DRV_HANDLE handle, ISP_HISTO_SOURCE_SELECT_e *peSource, int idx);
int DrvIspHistoStatisticConfigHdr(ISP_DRV_HANDLE handle, IspInOutAttr_t *ptIspInOutAttr, ISP_HISTO_SOURCE_SELECT_e eHistoSrcSel, int idx);
u32 DrvIspGetDbgRotBaseAddr(ISP_DRV_HANDLE handle);
u32 DrvIspGetDbgInputLineCnt(ISP_DRV_HANDLE handle);
void DrvIspDumpReg(u16 BankNo);
u32 DrvIspGetSensorFrameCount(u32 nDevId);
u8 DrvIspReadDramId(void);
u16 DrvIspReadResolutionId(void);
MS_BOOL DrvIspCheckChipCapability(u32 u32Width, u32 u32Height);
MS_BOOL DrvIspCheckHdrCapability(void);
MS_BOOL DrvIspCheckRotationCapability(IspRotationType_e eRotDirection);
MS_BOOL DrvIspCheckLineBufferCapability(u32 InWidth, u32 *nLimitWidth);
u16 DrvIspGetVpeCmdqFenceId(void);
u8 DrvIspRotGetMiuReqNum(void);
void DrvIspRdmaGetMiuReqParam(u32 nWidth, u32 nHeight, u8 *pMiuReqThrd, u8 *pMiuReqMax);
void DrvIspWdmaGetMiuReqParam(u16 nNode, u16 nIsRingMode, u16 nIsAutoMode, u8 *pMiuReqThrd, u8 *pMiuReqMax);

static DrvIspHandle_t g_stIspHandle[1];

int DrvIspApplyShadow(ISP_DRV_HANDLE handle, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, ISP_SHAD_ENUM BlkInd)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    switch (BlkInd)
    {
    case SHAD_DECOMP:
        HalIspApplyDECOMP(isp->hal, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        break;
    case SHAD_NR3D:
        HalIspApply3DNR(isp->hal, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT, 0);
        break;
    case SHAD_NR3D_P1:
        HalIspApply3DNR(isp->hal, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT, 1);
        break;
    case SHAD_FPN:
        HalIspApplyFPN(isp->hal, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        break;
    case SHAD_FPN_P1:
        HalIspApplyFPNP1(isp->hal, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        break;
    case SHAD_OBC:
        HalIspApplyOBC(isp->hal, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        HalIspApplyOBCb(isp->hal, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        break;
    case SHAD_OBC_P1:
        HalIspApplyOBCP1(isp->hal, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        break;
    case SHAD_GAMA_16to16_ISP:
        HalIspApplyGama16to16Isp(isp->hal, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        break;
    case SHAD_GAMA_C2C_P1_ISP:
        HalIspApplyGamaC2CP1(isp->hal, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        break;
    case SHAD_LSC:
        HalIspApplyLSC(isp->hal, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        break;
    case SHAD_LSC_P1:
        HalIspApplyLSCP1(isp->hal, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        break;
    case SHAD_ALSC:
        HalIspApplyALSC(isp->hal, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        break;
    case SHAD_ALSC_P1:
        HalIspApplyALSCP1(isp->hal, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        break;
    case SHAD_HDR:
        HalIspApplyHDR(isp->hal, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        break;
    case SHAD_DPC:
        HalIspApplyDPC(isp->hal, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        break;
    case SHAD_GE:
        HalIspApplyGE(isp->hal, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        break;
    case SHAD_ANTICT:
        HalIspApplyANTICT(isp->hal, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        break;
    case SHAD_RGBIR:
        HalIspApplyRgbir(isp->hal, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        break;
    case SHAD_WDRLOC:
        HalIspApplyWdrLoc(isp->hal, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        break;
    case SHAD_SpikeNR:
        HalIspApplySpikeNR(isp->hal, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        break;
    case SHAD_SDC:
        HalIspApplySDC(isp->hal, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        break;
    case SHAD_DM:
        HalIspApplyDM(isp->hal, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        break;
    case SHAD_CCM:
        HalIspApplyCCM(isp->hal, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        break;
    case SHAD_HSV:
        HalIspApplyHSV(isp->hal, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        break;
    case SHAD_GAMA_C2A_ISP:
        HalIspApplyGammaC2A(isp->hal, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        break;
    case SHAD_R2Y:
        HalIspApplyR2Y(isp->hal, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        break;
    case SHAD_WDRTBL:
        HalIspApplyWdrTbl(isp->hal, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        break;
    case SHAD_NR3D_NE:
        HalIspApply3dnrNe(isp->hal, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT, 0);
        break;
    case SHAD_NR3D_NE_P1:
        HalIspApply3dnrNe(isp->hal, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT, 1);
        break;
    case SHAD_XNR:
        HalIspApplyXNR(isp->hal, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        break;
    case SHAD_YEE:
        HalIspApplyYEE(isp->hal, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        break;
    case SHAD_SIIR:
        HalIspApplySIIR(isp->hal, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        break;
    case SHAD_PFC:
        HalIspApplyPFC(isp->hal, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        break;
    case SHAD_LCE:
        HalIspApplyLCE(isp->hal, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        break;
    case SHAD_DLC:
        HalIspApplyDLC(isp->hal, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        break;
    case SHAD_UVC:
        HalIspApplyUVC(isp->hal, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        break;
    case SHAD_IXC:
        HalIspApplyIXC(isp->hal, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        break;
    case SHAD_FCC:
        HalIspApplyFCC(isp->hal, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        break;
    case SHAD_ACK:
        HalIspApplyACK(isp->hal, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        break;
    case SHAD_ADJUV:
        HalIspApplyAdjUv(isp->hal, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        break;
    case SHAD_MXNR:
        HalIspApplyMXNR(isp->hal, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        break;
    case SHAD_YUVGAMA:
        HalIspApplyYuvGama(isp->hal, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        break;
    case SHAD_YCUVM10:
        HalIspApplyYCUVM10(isp->hal, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        break;
    case SHAD_COLORTRANS:
        HalIspApplyColorTrans(isp->hal, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        break;
    case SHAD_GAMA_16to12:
        HalIspApplyGama16to12(isp->hal, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        break;
    case SHAD_GAMA_12to16:
        HalIspApplyGama12to16(isp->hal, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        break;
    case SHAD_BNR:
        HalIspApplyBnr(isp->hal, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        break;
    case SHAD_GNR:
        HalIspApplyGnr(isp->hal, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        break;
    case SHAD_UVM:
        HalIspApplyUVM(isp->hal, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        break;
    case SHAD_DARKSHADING:
        HalIspApplyDS(isp->hal, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        break;
    case SHAD_YEE1:
        HalIspApplyYEE1(isp->hal, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        break;
    case SHAD_YCCT:
        HalIspApplyYCCT(isp->hal, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        break;
    case SHAD_ROI:
        HalIspApplyROI(isp->hal, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        break;
    default:
        break;
    }

    return 0;
}
EXPORT_SYMBOL(DrvIspApplyShadow);

int DrvIspApplySimpleBayerShadow(ISP_DRV_HANDLE handle, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, ISP_SHAD_ENUM BlkInd)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    switch (BlkInd)
    {
    case SHAD_NR3D:
        HalIspApply3DNR(isp->hal, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT, 0);
        break;
    case SHAD_WDRLOC:
        HalIspApplyWdrLoc(isp->hal, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        break;
    case SHAD_CCM:
        HalIspApplyCCM(isp->hal, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        break;
    case SHAD_HSV:
        HalIspApplyHSV(isp->hal, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        break;
    case SHAD_GAMA_C2A_ISP:
        HalIspApplyGammaC2A(isp->hal, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        break;
    case SHAD_YEE:
        HalIspApplyYEE(isp->hal, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        break;
    case SHAD_BNR:
        HalIspApplyBnr(isp->hal, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        break;
    case SHAD_GNR:
        HalIspApplyGnr(isp->hal, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        break;
    default:
        break;
    }

    return 0;
}
EXPORT_SYMBOL(DrvIspApplySimpleBayerShadow);

int DrvIspApplyShadowSegment(ISP_DRV_HANDLE handle, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, ISP_SEG_ENUM eSegIdx)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    switch (eSegIdx)
    {
    case E_SHAD_SEG1:
        HalIspApplyDECOMP(isp->hal, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        HalIspApplyOBC(isp->hal, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        HalIspApplyOBCP1(isp->hal, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        HalIspApplyHDR(isp->hal, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        HalIspApplyGama16to12(isp->hal, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        break;
    case E_SHAD_SEG2:
        HalIspApply3DNR(isp->hal, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT, 0);
        HalIspApplyBnr(isp->hal, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        HalIspApplyPFC(isp->hal, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        HalIspApplySDC(isp->hal, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        HalIspApplyDPC(isp->hal, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        HalIspApplyANTICT(isp->hal, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        HalIspApplySpikeNR(isp->hal, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        HalIspApplyRgbir(isp->hal, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        HalIspApplyGama12to16(isp->hal, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        HalIspApplyOBCb(isp->hal, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        HalIspApplyLSC(isp->hal, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        HalIspApplyALSC(isp->hal, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        break;
    case E_SHAD_SEG3:
        HalIspApplyWdrLoc(isp->hal, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        HalIspApplyDM(isp->hal, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        HalIspApplyCCM(isp->hal, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        HalIspApplyHSV(isp->hal, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        HalIspApplyGammaC2A(isp->hal, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        break;
    case E_SHAD_SEG4:
        HalIspApplyR2Y(isp->hal, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        HalIspApplyYEE(isp->hal, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        HalIspApplyGnr(isp->hal, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        HalIspApplyXNR(isp->hal, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        HalIspApplyUVM(isp->hal, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        HalIspApplySIIR(isp->hal, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        HalIspApplyLCE(isp->hal, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        HalIspApplyDLC(isp->hal, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        HalIspApplyUVC(isp->hal, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        HalIspApplyIXC(isp->hal, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        HalIspApplyFCC(isp->hal, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        HalIspApplyACK(isp->hal, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        HalIspApplyAdjUv(isp->hal, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        HalIspApplyMXNR(isp->hal, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        HalIspApplyYuvGama(isp->hal, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        HalIspApplyYCUVM10(isp->hal, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        HalIspApplyColorTrans(isp->hal, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        break;
    default:
        break;
    }

    return 0;
}
EXPORT_SYMBOL(DrvIspApplyShadowSegment);

int DrvIspApplyDGain(ISP_DRV_HANDLE handle, IqWbgCfg_t *wbg, u32 u32gain_p0_pre, u32 u32gain_p0, u32 u32gain_p1, u32 u32gain_post, u32 nGainGroup)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;
    ISP_HAL_HANDLE *hnd = isp->hal;
    int enable0 = (u32gain_p0_pre != 0) ? 1 : 0;
    int enable1 = (u32gain_p0 != 0) ? 1 : 0;

    if (nGainGroup & E_SHAD_SEG1)
    {
        HalIspAeSetDgainP0(hnd, enable0, u32gain_p0_pre, enable1, u32gain_p0);
        HalIspAeSetDgainP1(hnd, 1, u32gain_p1);
    }

    if (nGainGroup & E_SHAD_SEG3)
    {
        HalIspIqWbgCfg(hnd, wbg);
        HalIspAeSetDgainPost(hnd, 1, u32gain_post);
    }

    return 0;
}
EXPORT_SYMBOL(DrvIspApplyDGain);

int DrvIspApplyIspBypassMode(ISP_DRV_HANDLE handle)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    return HalIspApplyIspBypassMode(isp->hal);
}
EXPORT_SYMBOL(DrvIspApplyIspBypassMode);

int DrvIspDisableIqMotionMode(ISP_DRV_HANDLE handle)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    return HalIspDisableIqMotionMode(isp->hal);
}
EXPORT_SYMBOL(DrvIspDisableIqMotionMode);

int DrvIspIsPreRotMode(IspRotationType_e eRotType)
{
    return HalIspIsHwPreRotSupported() && HalIspIsPreRotMode(eRotType);
}
EXPORT_SYMBOL(DrvIspIsPreRotMode);

int DrvIspIsHwPost3DNR(void)
{
    return HalIspIsHwPost3DNR();
}
EXPORT_SYMBOL(DrvIspIsHwPost3DNR);

int DrvIspGetHwStatisticsBufferSize(void)
{
    return HalIspHwStatisticsMemSize();
}
EXPORT_SYMBOL(DrvIspGetHwStatisticsBufferSize);

int DrvIspAssignHwStatisticsBuffer(ISP_DRV_HANDLE handle, ss_miu_addr_t nMiuAddr, void *pVirt, u32 nSize, u8 bCacheable)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    isp->ptHwStatisticsIpBuf.phys = (nMiuAddr + 0xF) & ~(ss_miu_addr_t)0xF;
    isp->ptHwStatisticsIpBuf.virt = pVirt;
    HalIspHwStatisticsBuffAddrAssign(isp->hal, isp->ptHwStatisticsIpBuf.virt, isp->ptHwStatisticsIpBuf.phys);

    return 0;
}
EXPORT_SYMBOL(DrvIspAssignHwStatisticsBuffer);

int DrvIspResetHwStatisticsBufferAddr(ISP_DRV_HANDLE handle)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    if (isp->ptHwStatisticsIpBuf.virt == NULL)
    {
        ISP_DRV_ERR("%s, line:%d error!\n", __FUNCTION__, 425);
        return -1;
    }

    HalIspHwStatisticsBuffAddrAssign(isp->hal, isp->ptHwStatisticsIpBuf.virt, isp->ptHwStatisticsIpBuf.phys);

    return 0;
}
EXPORT_SYMBOL(DrvIspResetHwStatisticsBufferAddr);

int DrvIspAwbSwitchHwStatsForHdrPipe(ISP_DRV_HANDLE handle, u8 bLongFrame)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    if (isp->ptHwStatisticsIpBuf.virt == NULL)
    {
        ISP_DRV_ERR("%s, line:%d error!\n", __FUNCTION__, 442);
        return -1;
    }

    if (bLongFrame)
        HalIspAwbSetStatsBuf(isp->hal, isp->ptHwStatisticsIpBuf.phys + HalIspHwStatisticsGetOffsetAWB(0));
    else
        HalIspAwbSetStatsBuf(isp->hal, isp->ptHwStatisticsIpBuf.phys + HalIspHwStatisticsGetOffsetAWB(1));

    return 0;
}
EXPORT_SYMBOL(DrvIspAwbSwitchHwStatsForHdrPipe);

int DrvIspHistoSwitchHwBuffForHdrPipe(ISP_DRV_HANDLE handle, u8 bLongFrame, int idx)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    if (isp->ptHwStatisticsIpBuf.virt == NULL)
    {
        ISP_DRV_ERR("%s, line:%d error!\n", __FUNCTION__, 469);
        return -1;
    }

    if (bLongFrame)
        HalIspHistoSetStatsBuf(isp->hal, isp->ptHwStatisticsIpBuf.phys + HalIspHwStatisticsGetOffsetHisto(0));
    else
        HalIspHistoSetStatsBuf(isp->hal, isp->ptHwStatisticsIpBuf.phys + HalIspHwStatisticsGetOffsetHisto(2));

    return 0;
}
EXPORT_SYMBOL(DrvIspHistoSwitchHwBuffForHdrPipe);

int DrvIspGetStatisticsBufInfo(ISP_DRV_HANDLE handle, IspAllStats_t *pInfo)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    if (isp == NULL || pInfo == NULL)
        return -1;

    pInfo->pAE0 = HalIspHwStatisticsGetBuffInfoAE(isp->hal, 0);
    pInfo->pAE1 = HalIspHwStatisticsGetBuffInfoAE(isp->hal, 1);
    pInfo->pAWB = HalIspHwStatisticsGetBuffInfoAWB(isp->hal, 0);
    pInfo->pHisto0 = HalIspHwStatisticsGetBuffInfoHisto(isp->hal, 0);
    pInfo->pHisto1 = HalIspHwStatisticsGetBuffInfoHisto(isp->hal, 1);
    pInfo->pAF = HalIspHwStatisticsGetBuffInfoAF(isp->hal, 0);
    pInfo->pAWB_short_frame = HalIspHwStatisticsGetBuffInfoAWB(isp->hal, 1);
    pInfo->pHisto0_Short_Frame = HalIspHwStatisticsGetBuffInfoHisto(isp->hal, 2);
    pInfo->pRGBIR = HalIspHwStatisticsGetBuffInfoRgbir(isp->hal, 0);
    pInfo->pNE = HalIspHwStatisticsGetBuffInfoNE(isp->hal, 0);
    pInfo->pHistoVip = NULL;

    return 0;
}
EXPORT_SYMBOL(DrvIspGetStatisticsBufInfo);

int DrvIspAssignStatisticsBufInfo(ISP_DRV_HANDLE handle, void *pVirt, IspAllStats_t *pInfo)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    if (pInfo == NULL)
        return -1;

    pInfo->pAE0 = HalIspHwStatisticsGetBuffInfoAE(isp->hal, 0) ? (void *)((u8 *)pVirt + HalIspHwStatisticsGetOffsetAE(0)) : NULL;
    pInfo->pAE1 = HalIspHwStatisticsGetBuffInfoAE(isp->hal, 1) ? (void *)((u8 *)pVirt + HalIspHwStatisticsGetOffsetAE(1)) : NULL;
    pInfo->pAWB = HalIspHwStatisticsGetBuffInfoAWB(isp->hal, 0) ? (void *)((u8 *)pVirt + HalIspHwStatisticsGetOffsetAWB(0)) : NULL;
    pInfo->pHisto0 = HalIspHwStatisticsGetBuffInfoHisto(isp->hal, 0) ? (void *)((u8 *)pVirt + HalIspHwStatisticsGetOffsetHisto(0)) : NULL;
    pInfo->pHisto1 = HalIspHwStatisticsGetBuffInfoHisto(isp->hal, 1) ? (void *)((u8 *)pVirt + HalIspHwStatisticsGetOffsetHisto(1)) : NULL;
    pInfo->pAF = HalIspHwStatisticsGetBuffInfoAF(isp->hal, 0) ? (void *)((u8 *)pVirt + HalIspHwStatisticsGetOffsetAF(0)) : NULL;
    pInfo->pAWB_short_frame = HalIspHwStatisticsGetBuffInfoAWB(isp->hal, 1) ? (void *)((u8 *)pVirt + HalIspHwStatisticsGetOffsetAWB(1)) : NULL;
    pInfo->pHisto0_Short_Frame = HalIspHwStatisticsGetBuffInfoHisto(isp->hal, 2) ? (void *)((u8 *)pVirt + HalIspHwStatisticsGetOffsetHisto(2)) : NULL;
    pInfo->pRGBIR = HalIspHwStatisticsGetBuffInfoRgbir(isp->hal, 0) ? (void *)((u8 *)pVirt + HalIspHwStatisticsGetOffsetRgbir(0)) : NULL;
    pInfo->pNE = HalIspHwStatisticsGetBuffInfoNE(isp->hal, 0) ? (void *)((u8 *)pVirt + HalIspHwStatisticsGetOffsetNE(0)) : NULL;
    pInfo->pHistoVip = NULL;

    return 0;
}
EXPORT_SYMBOL(DrvIspAssignStatisticsBufInfo);

int DrvIspCopyStatisBufInfo(ISP_DRV_HANDLE handle, IspAllStats_t *pInfo)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;
    void *pSrc;
    u32 nSize;

    if (isp == NULL || pInfo == NULL)
        return -1;

    pSrc = HalIspHwStatisticsGetBuffInfoAE(isp->hal, 0);
    nSize = HalIspHwStatisticsGetSizeAE();
    if (pSrc && nSize)
        memcpy(pInfo->pAE0, pSrc, nSize);

    pSrc = HalIspHwStatisticsGetBuffInfoHisto(isp->hal, 0);
    nSize = HalIspHwStatisticsGetSizeHisto();
    if (pSrc && nSize)
        memcpy(pInfo->pHisto0, pSrc, nSize);

    pSrc = HalIspHwStatisticsGetBuffInfoHisto(isp->hal, 1);
    nSize = HalIspHwStatisticsGetSizeHisto();
    if (pSrc && nSize)
        memcpy(pInfo->pHisto1, pSrc, nSize);

    pSrc = HalIspHwStatisticsGetBuffInfoHisto(isp->hal, 2);
    nSize = HalIspHwStatisticsGetSizeHisto();
    if (pSrc && nSize)
        memcpy(pInfo->pHisto0_Short_Frame, pSrc, nSize);

    pSrc = HalIspHwStatisticsGetBuffInfoAWB(isp->hal, 0);
    nSize = HalIspHwStatisticsGetSizeAWB();
    if (pSrc && nSize)
        memcpy(pInfo->pAWB, pSrc, nSize);

    pSrc = HalIspHwStatisticsGetBuffInfoAF(isp->hal, 0);
    nSize = HalIspHwStatisticsGetSizeAF();
    if (pSrc && nSize)
        memcpy(pInfo->pAF, pSrc, nSize);

    pSrc = HalIspHwStatisticsGetBuffInfoAWB(isp->hal, 1);
    nSize = HalIspHwStatisticsGetSizeAWB();
    if (pSrc && nSize)
        memcpy(pInfo->pAWB_short_frame, pSrc, nSize);

    pSrc = HalIspHwStatisticsGetBuffInfoRgbir(isp->hal, 0);
    nSize = HalIspHwStatisticsGetSizeRgbir();
    if (pSrc && nSize)
        memcpy(pInfo->pRGBIR, pSrc, nSize);

    pSrc = HalIspHwStatisticsGetBuffInfoNE(isp->hal, 0);
    nSize = HalIspHwStatisticsGetSizeNE();
    if (pSrc && nSize)
        memcpy(pInfo->pNE, pSrc, nSize);

    return 0;
}
EXPORT_SYMBOL(DrvIspCopyStatisBufInfo);

MS_BOOL DrvIspIsFrameMode(IspInOutMode_e eMode)
{
    MS_BOOL nRet = 0;

    if (eMode == eIspInOutMode_FrameModeNoHDR || eMode == eIspInOutMode_FrameModeHDR || eMode == eIspInOutMode_FrameModeYuv || eMode == eIspInOutMode_DspModeNoHDR || eMode == eIspInOutMode_DspModeHDR)
        nRet = 1;

    return nRet;
}

int DrvIspInOutModeConfig(ISP_DRV_HANDLE handle, IspInOutAttr_t *ptIspInOutAttr, u32 nSegStart, u32 nSegEnd)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    if (isp == NULL || hal == NULL || ptIspInOutAttr == NULL)
        return -1;

    {
        ISP_PIPE_e eIspPipe = E_ISP_PIPE_0;

        if (ptIspInOutAttr->bIsDomainYUV && !DrvIspIsFrameMode(ptIspInOutAttr->eMode))
            eIspPipe = HalIspGetYuvPipeId();

        HalIspSenDataType(hal, eIspPipe, ptIspInOutAttr->bIsDomainYUV ? E_SEN_DATATYPE_YUV : E_SEN_DATATYPE_BAYER);

        if (ptIspInOutAttr->bIsDomainYUV)
            HalIspSenYcOrder(hal, eIspPipe, ptIspInOutAttr->eYuvOrder);

        if (nSegStart == 0)
        {
            HalIspSenBayerFmt(hal, eIspPipe, ptIspInOutAttr->eSnrBayerID);
            HalIspInputImageResolution(hal, eIspPipe, ptIspInOutAttr->u16InWidth - 1, ptIspInOutAttr->u16InHeight - 1);
        }

        if (ISP_IS_IN_SEG(1))
            HalIspSetLineCountInt0(hal, ptIspInOutAttr->tCrop.h);

        if (ISP_IS_IN_SEG(4))
        {
            if ((ptIspInOutAttr->eIspRotType == eIspRotationType_90 || ptIspInOutAttr->eIspRotType == eIspRotationType_270 || ptIspInOutAttr->eIspRotType == eIspRotationType_90_Mirror || ptIspInOutAttr->eIspRotType == eIspRotationType_270_Mirror) && ptIspInOutAttr->bIsPost3DNR)
                HalIspSetIspOutputLineCountInt(hal, eIspPipe, ptIspInOutAttr->tCrop.w);
            else
                HalIspSetIspOutputLineCountInt(hal, eIspPipe, ptIspInOutAttr->tCrop.h);

            HalIspIcpAckTieEnable(hal, eIspPipe, ptIspInOutAttr->bForceIspSclAckEnable);
        }

        if (ISP_IS_IN_SEG(1))
        {
            HalIspHdrEnable(hal, ptIspInOutAttr->bIsEnableHdrPipe);

            if (ptIspInOutAttr->bIsEnableHdrPipe)
            {
                if (nSegStart == 0)
                {
                    HalIspSenBayerFmt(hal, E_ISP_PIPE_1, ptIspInOutAttr->eSnrBayerID);
                    HalIspInputImageResolution(hal, E_ISP_PIPE_1, ptIspInOutAttr->u16InWidth - 1, ptIspInOutAttr->u16InHeight - 1);
                }

                HalIspSetHdrBufLineCountY(hal, ptIspInOutAttr->tCrop.h);
                HalIspSetHdrCoreLineCountY(hal, ptIspInOutAttr->tCrop.h);
            }
        }
    }

    return 0;
}
EXPORT_SYMBOL(DrvIspInOutModeConfig);

void DrvIspConfigAckTie1(ISP_DRV_HANDLE handle, u32 nPipe, MS_BOOL bEn)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    HalIspIcpAckTieEnable(isp->hal, nPipe, bEn ? 1 : 0);
}
EXPORT_SYMBOL(DrvIspConfigAckTie1);

int DrvIspConfigIspPipeSrcMux(ISP_DRV_HANDLE handle, unsigned int nPipe, unsigned int nAffId, unsigned int nVcCh)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    HalIspConfigIspPipeSrcMux(isp->hal, nPipe, nAffId, nVcCh);

    return 0;
}
EXPORT_SYMBOL(DrvIspConfigIspPipeSrcMux);

void DrvIspIspMaskIntAll(ISP_DRV_HANDLE handle)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    HalIspMaskIntAll(isp->hal);
}

IspCmdqIf_t *DrvIspChangeCmdqIF(ISP_DRV_HANDLE handle, IspCmdqIf_t *pNew)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    return HalIspChangeCmdqIF(isp->hal, pNew);
}
EXPORT_SYMBOL(DrvIspChangeCmdqIF);

void DrvIspClrCmdqIrq(ISP_DRV_HANDLE handle, u32 u32Event)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    HalIspClrCmdqIrq(isp->hal, u32Event);
}
EXPORT_SYMBOL(DrvIspClrCmdqIrq);

void DrvIspMaskCmdqIrq(ISP_DRV_HANDLE handle, u32 u32Event, MS_BOOL bEn)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    HalIspMaskCmdqIrq(isp->hal, u32Event, bEn);
}
EXPORT_SYMBOL(DrvIspMaskCmdqIrq);

void DrvIspForceCmdqIrq(ISP_DRV_HANDLE handle, u32 u32Event, MS_BOOL bEn)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    HalIspForceCmdqIrq(isp->hal, u32Event, bEn);
}
EXPORT_SYMBOL(DrvIspForceCmdqIrq);

void DrvIspPollCmdqIrq(ISP_DRV_HANDLE handle, u32 u32Event, u32 u32PollTime)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    HalIspPollCmdqIrq(isp->hal, u32Event, u32PollTime);
}
EXPORT_SYMBOL(DrvIspPollCmdqIrq);

void DrvIspPollCmdqRegValue(ISP_DRV_HANDLE handle, u32 u32Event, u32 nValue, u32 nMask, u32 u32PollTime)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    HalIspPollCmdqRegValue(isp->hal, u32Event, nValue, nMask, u32PollTime);
}
EXPORT_SYMBOL(DrvIspPollCmdqRegValue);

u32 DrvIspGetCmdqBuffSizePerFrame(void)
{
    return HalIspGetCmdqBuffSizePerFrame();
}
EXPORT_SYMBOL(DrvIspGetCmdqBuffSizePerFrame);

int DrvIspGetIspCmdqTrigBusId(u32 nDevId, ISP_DRV_HANDLE handle, IspCmdqIrqEvent_e eIrqEvent)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    return HalIspGetIpCmdsqTrigBusId(nDevId, isp->hal, eIrqEvent);
}
EXPORT_SYMBOL(DrvIspGetIspCmdqTrigBusId);

int DrvIsp_RegisterCallback(ISP_DRV_HANDLE handle, IspCbType_e eID, DrvIspCallback fpCB, void *pData)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    isp->fpISRCB[eID].fpCB = fpCB;
    isp->fpISRCB[eID].pData = pData;

    return 0;
}
EXPORT_SYMBOL(DrvIsp_RegisterCallback);

ISP_DRV_HANDLE DrvIspGetHandle(u32 nDevId)
{
    return &g_stIspHandle[nDevId];
}
EXPORT_SYMBOL(DrvIspGetHandle);

ISP_DRV_HANDLE DrvIspOpen(u32 nDevId)
{
    if (nDevId >= ISP_DEV_MAX)
    {
        ISP_DRV_ERR("ERROR!!! [%s] nDevId %d over ISP_DEV_MAX %d\n", __FUNCTION__, nDevId, ISP_DEV_MAX);
        nDevId = 0;
    }

    memset(&g_stIspHandle[nDevId], 0, sizeof(DrvIspHandle_t));

    if (IspLogGetEn() & 0x8)
        CamOsPrintf(KERN_WARNING "[%s] Dev ID = %d\n", __FUNCTION__, nDevId);

    HalIspInit(nDevId, &g_stIspHandle[nDevId].hal);
    DrvIspInitSwIfWdma(&g_stIspHandle[nDevId]);

    return &g_stIspHandle[nDevId];
}

void DrvIspClose(u32 nDevId, ISP_DRV_HANDLE handle)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    if (isp)
    {
        DrvIspDeinitSwIfWdma(isp);
        HalIspDeinit(isp->hal);
    }
}

int DrvIspResume(u32 nDevId)
{
    HalIspDisableInt(g_stIspHandle[nDevId].hal);
    DrvIspInitHw(&g_stIspHandle[nDevId]);
    HalIspIrqClearCounter(nDevId);
    ISP_DRV_LOG("[%d]===== [%s] =====\n", nDevId, __FUNCTION__);

    return 0;
}
EXPORT_SYMBOL(DrvIspResume);

int DrvIspSuspend(u32 nDevId)
{
    if (g_stIspHandle[nDevId].hal)
    {
        HalIspDisableInt(g_stIspHandle[nDevId].hal);
        if (IspLogGetEn() & 0x8)
            CamOsPrintf(KERN_WARNING "===== [%s] =====\n", __FUNCTION__);
    }

    return 0;
}
EXPORT_SYMBOL(DrvIspSuspend);

int DrvIspPowerOn(u32 nDevId, ISP_DRV_HANDLE handle, u8 FrameModeEn)
{
    u32 u32IspPipeLoop;
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    ISP_DRV_LOG("[%d]===== [%s] =====\n", nDevId, __FUNCTION__);

    for (u32IspPipeLoop = E_ISP_PIPE_0; u32IspPipeLoop < E_ISP_PIPE_MAX; u32IspPipeLoop++)
    {
        HalIspSwReset(hal, u32IspPipeLoop, 1);
        HalIspSwReset(hal, u32IspPipeLoop, 0);
        HalIspIrqResetSwIf(hal, u32IspPipeLoop, 1);
        HalIspIrqResetSwIf(hal, u32IspPipeLoop, 0);
        HalIspEnableIsp(hal, u32IspPipeLoop, 1);
    }

    HalIspEnableInt(hal);
    HalIspIsp2SclEnable(hal, 1);
    HalIspDpcClkEnable(hal, 1);
    HalIspWdrClkEnable(hal, 1);
    HalIspTnrSwReset(hal, 1);
    HalIspTnrSwReset(hal, 0);
    HalIspIrqClearCounter(nDevId);

    return 0;
}
EXPORT_SYMBOL(DrvIspPowerOn);

int DrvIspPowerOff(u32 nDevId, ISP_DRV_HANDLE handle, u8 FrameModeEn)
{
    u32 u32IspPipeLoop;
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    HalIspInputMaskRegShadow(hal, 0, 0);
    HalIspInputMaskRegShadow(hal, 1, 0);
    HalIspInputMask(hal, 0, 1);
    HalIspInputMask(hal, 1, 1);

    for (u32IspPipeLoop = E_ISP_PIPE_0; u32IspPipeLoop < E_ISP_PIPE_MAX; u32IspPipeLoop++)
    {
        HalIspSwReset(hal, u32IspPipeLoop, 1);
        HalIspSwReset(hal, u32IspPipeLoop, 0);
    }

    HalIspIsp2SclEnable(hal, 0);
    HalIspDpcClkEnable(hal, 0);
    HalIspWdrClkEnable(hal, 0);
    HalIspEnableIsp(hal, E_ISP_PIPE_0, 0);
    HalIspEnableIsp(hal, E_ISP_PIPE_1, 0);
    HalIspEnableIsp(hal, E_ISP_PIPE_2, 0);
    HalIspRdmaReset(hal, E_ISP_DMA_PIPE0);
    HalIspRdmaReset(hal, E_ISP_DMA_PIPE1);
    HalIspDma420SwReset(hal, 1);
    HalIspDma420SwReset(hal, 0);
    HalIspTnrSwReset(hal, 1);
    HalIspTnrSwReset(hal, 0);

    return 0;
}
EXPORT_SYMBOL(DrvIspPowerOff);

int DrvIspPowerOffYuvPipe(ISP_DRV_HANDLE handle)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    HalIspEnableIsp(hal, E_ISP_PIPE_2, 0);

    return 0;
}
EXPORT_SYMBOL(DrvIspPowerOffYuvPipe);

int DrvIspResetIp(ISP_DRV_HANDLE handle, u32 nResetIpFlag)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    HalIspIrqResetIp(isp->hal, nResetIpFlag);

    return 0;
}
EXPORT_SYMBOL(DrvIspResetIp);

int DrvIspInitHw(ISP_DRV_HANDLE handle)
{
    u32 u32IspPipeLoop;
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    HalIspLatchMode(hal, 0);

    for (u32IspPipeLoop = E_ISP_PIPE_0; u32IspPipeLoop < E_ISP_PIPE_MAX; u32IspPipeLoop++)
    {
        HalIspSwReset(hal, u32IspPipeLoop, 1);
        HalIspSwReset(hal, u32IspPipeLoop, 0);
        HalIspEnableIsp(hal, u32IspPipeLoop, 0);
    }

    HalIspRotationSwReset(hal, 1);
    HalIspRotationSwReset(hal, 0);

    HalIspEnableDblBuf(hal, E_ISP_PIPE_0, 0);
    HalIspEnableDblBuf(hal, E_ISP_PIPE_1, 0);

    HalIspSenFmtConv(hal, E_SEN_10TO12_11200);

    HalIspIqEnable(hal, IQ_OBC, 0);
    HalIspIqEnable(hal, IQ_LSC, 0);
    HalIspIqEnable(hal, IQ_CROSSTALK, 0);
    HalIspIqEnable(hal, IQ_DPC, 0);
    HalIspIqEnable(hal, IQ_SPIKE_NR, 0);
    HalIspIqEnable(hal, IQ_MEAN_FILTER, 0);
    HalIspIqEnable(hal, IQ_NOISE_MASKING, 0);
    HalIspIqEnable(hal, IQ_FALSECOLOR, 0);
    HalIspIqEnable(hal, IQ_CFAi_NR, 0);
    HalIspIqEnable(hal, IQ_DNR, 0);
    HalIspIqEnable(hal, IQ_CCM, 0);
    HalIspIqEnable(hal, IQ_GAMMA_RAW_LC, 0);
    HalIspIqEnable(hal, IQ_GAMMA_RGB_LC, 0);
    HalIspIqEnable(hal, IQ_GAMMA16TO16, 0);
    HalIspIqEnable(hal, IQ_ALSC, 0);

    HalIspRdmaEnable(hal, E_ISP_DMA_PIPE0, 0);
    HalIspRdmaEnable(hal, E_ISP_DMA_PIPE1, 0);

    HalIspWmuxSrc(hal, E_ISP_PIPE_0, E_ISP_WMUX_ISP);
    HalIspWmuxSrc(hal, E_ISP_PIPE_1, E_ISP_WMUX_ISP);

    HalIspInitReg(hal);

    return 0;
}
EXPORT_SYMBOL(DrvIspInitHw);

int DrvIspInitSwIfWdma(ISP_DRV_HANDLE handle)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    HalIspInitSwIfWdma(isp->hal);

    return 0;
}
EXPORT_SYMBOL(DrvIspInitSwIfWdma);

int DrvIspDeinitSwIfWdma(ISP_DRV_HANDLE handle)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    HalIspDeinitSwIfWdma(isp->hal);

    return 0;
}
EXPORT_SYMBOL(DrvIspDeinitSwIfWdma);

s32 DrvIspGetClockIdxByRate(u32 nDevId, u32 u32Clk)
{
    return HalIspClkgenToId(nDevId, u32Clk);
}

void DrvIspSetClockRate(u32 nDevId, u32 u32Clk)
{
    HalIspSetClockRate(nDevId, u32Clk);
}

u32 DrvIspGetDefaultClock(u32 nDevId, u32 *pu32DefClkIdx)
{
    return HalIspGetDefaultClock(nDevId, pu32DefClkIdx);
}

u32 DrvIspGetClockRateByIdx(u32 nDevId, u32 u32ClkIdx)
{
    return HalIspGetClockRateByIdx(nDevId, u32ClkIdx);
}

u32 DrvIspGetSupportClockNum(u32 nDevId)
{
    return HalIspGetSupportClockNum(nDevId);
}

int DrvIspLogGamma16to12Enable(ISP_DRV_HANDLE handle, u32 id, MS_BOOL enable)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    HalIspGamma16to12Enable(isp->hal, id, enable);

    return 0;
}
EXPORT_SYMBOL(DrvIspLogGamma16to12Enable);

int DrvIsp3aStatisticConfig(ISP_DRV_HANDLE handle, IspInOutAttr_t *ptIspInOutAttr)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;
    ISP_HAL_HANDLE hal = isp->hal;
    ISP_HISTO_ATTR stHistoAttr;
    ISP_HISTO_WIN stHistoWin;
    u32 u32RgbirInWidth = ptIspInOutAttr->u16IQWidth, u32RgbirInHeight = ptIspInOutAttr->u16IQHeight;
    u32 u32HistoInWidth = ptIspInOutAttr->tCrop.w, u32HistoInHeight = ptIspInOutAttr->tCrop.h;
    u32 u32AfInWidth = ptIspInOutAttr->tCrop.w, u32AfInHeight = ptIspInOutAttr->tCrop.h;
    RECT_t tAeCrop, tAwbCrop;
    MS_BOOL bAfFilterInit = ptIspInOutAttr->bCameraReOpen ? 0 : 1;

    if (isp == NULL || hal == NULL)
        return -1;

    HalIsp3AStatisticConfig(hal, ptIspInOutAttr, &tAeCrop, &tAwbCrop, &u32HistoInWidth, &u32HistoInHeight, &u32AfInWidth, &u32AfInHeight);

    if (ptIspInOutAttr->eSnrRgbIrId != RGBIR_NONE)
    {
        IspRgbirWin_t tRgbIrWin;

        HalIspSenRgbirFmt(hal, ptIspInOutAttr->eSnrRgbIrId);
        HalIspIqWbgLscAlscSrcSel(hal, 1);

        tRgbIrWin.roi_x_offset = 0;
        tRgbIrWin.roi_x_size = 127;
        tRgbIrWin.roi_y_offset = 0;
        tRgbIrWin.roi_y_size = 89;
        tRgbIrWin.blk_x_offset = 0;
        tRgbIrWin.blk_y_offset = 0;
        tRgbIrWin.blk_width = (u32RgbirInWidth / 256) * 2 - 1;
        tRgbIrWin.blk_height = (u32RgbirInHeight / 180) * 2 - 1;
        tRgbIrWin.roi_div = 0x40000 / ((tRgbIrWin.blk_width + 1) * (tRgbIrWin.blk_height + 1));
        HalIspRgbirSetWins(hal, &tRgbIrWin);
        HalIspRgbirStatsEnable(hal, 1);
    }
    else
    {
        HalIspSenRgbirFmt(hal, RGBIR_R0);
        HalIspRgbirStatsEnable(hal, 0);
    }

    if (ptIspInOutAttr->bIsDomainYUV)
    {
        HalIspAeStatsEnable(hal, 0);
        HalIspAwbStatsEnable(hal, 0);
        HalIspHistoStatsEnable(hal, 0, 0);
        HalIspHistoStatsEnable(hal, 0, 1);
        HalIspAfStatsEnable(hal, 0, 0);
    }
    else
    {
        MS_BOOL bAeEnable = ptIspInOutAttr->bAeEnable;
        MS_BOOL bAwbEnable = ptIspInOutAttr->bAwbEnable;
        MS_BOOL bHistoEnable = ptIspInOutAttr->bAeEnable;
        MS_BOOL bAfEnable = ptIspInOutAttr->bAfEnable;

        if (bAeEnable)
            DrvIspSetAeWin(handle, (ISP_AE_WIN *)&ptIspInOutAttr->tAeWin, &tAeCrop, &ptIspInOutAttr->tAeWinCropMax);
        HalIspAeStatsEnable(hal, bAeEnable);

        DrvIspSetAwbWin(handle, (ISP_AWB_WIN *)&ptIspInOutAttr->tAwbWin, &tAwbCrop, &ptIspInOutAttr->tAwbWinCropMax);
        HalIspAeAwbStatsMode(hal, E_AEAWB_MODE_CONT);
        HalIspAwbStatsEnable(hal, bAwbEnable);

        DrvIspSetHistoAttr(handle, u32HistoInWidth, u32HistoInHeight, &stHistoAttr, &stHistoWin);
        HalIspHistoSetWins(hal, &stHistoWin, 0);
        HalIspHistoSetWins(hal, &stHistoWin, 1);
        HalIspHistoStatsEnable(hal, bHistoEnable, 0);
        HalIspHistoStatsEnable(hal, bHistoEnable, 1);

        if (u32AfInWidth < 5 || u32AfInHeight < 5)
            return 0;

        {
            ISP_AF_WIN stAfWin;
            int s8AfIdx;

            ptIspInOutAttr->tAfWin.u32InWidth = u32AfInWidth;
            ptIspInOutAttr->tAfWin.u32InHeight = u32AfInHeight;

            HalIspAfFilterAttrConfig(hal, ptIspInOutAttr);
            HalIspAfFilterSqConfig(hal, ptIspInOutAttr);
            HalIspAfBnrConfig(hal, ptIspInOutAttr);
            HalIspAfYParamConfig(hal, ptIspInOutAttr);
            HalIspAfPreFilterConfig(hal, ptIspInOutAttr);
            HalIspAfFirFilterConfig(hal, ptIspInOutAttr);
            HalIspAfYMapConfig(hal, ptIspInOutAttr);
            HalIspAfLdgConfig(hal, ptIspInOutAttr);
            HalIspAfPeakModeConfig(hal, ptIspInOutAttr);
            HalIspAfGModeConfig(hal, ptIspInOutAttr);

            for (s8AfIdx = 0; s8AfIdx < 16; s8AfIdx++)
            {
                stAfWin.x_start = ptIspInOutAttr->tAfWin.u32InWidth * ptIspInOutAttr->tAfWin.AfSubWin[s8AfIdx].x_start / 1024;
                stAfWin.y_start = ptIspInOutAttr->tAfWin.u32InHeight * ptIspInOutAttr->tAfWin.AfSubWin[s8AfIdx].y_start / 1024;
                stAfWin.x_end = ptIspInOutAttr->tAfWin.u32InWidth * ptIspInOutAttr->tAfWin.AfSubWin[s8AfIdx].x_end / 1024;
                stAfWin.y_end = ptIspInOutAttr->tAfWin.u32InHeight * ptIspInOutAttr->tAfWin.AfSubWin[s8AfIdx].y_end / 1024;
                DrvIspSetAfWin(handle, &stAfWin, s8AfIdx, ptIspInOutAttr->tAfWin.u32InWidth, ptIspInOutAttr->tAfWin.u32InHeight, ptIspInOutAttr->u8AfSource, ptIspInOutAttr->tAfGMode.gmode_en);
            }

            DrvIspSetAfRoiMode(handle, ptIspInOutAttr->tAfWin.u16AfRoiMode, ptIspInOutAttr->tAfWin.u16VerticalBlockNum);
        }

        HalIspAfStatsEnable(hal, bAfEnable, bAfFilterInit);
    }

    return 0;
}
EXPORT_SYMBOL(DrvIsp3aStatisticConfig);

int DrvIsp3aStatisticDisable(ISP_DRV_HANDLE handle)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    HalIspAfStatsEnable(hal, 0, 0);
    HalIspAwbStatsEnable(hal, 0);
    HalIspAeStatsEnable(hal, 0);
    HalIspHistoStatsEnable(hal, 0, 0);
    HalIspHistoStatsEnable(hal, 0, 1);
    HalIspRgbirStatsEnable(hal, 0);

    return 0;
}
EXPORT_SYMBOL(DrvIsp3aStatisticDisable);

int DrvIspReadWdrTbl(ISP_DRV_HANDLE handle, HalIspRegShadow_t *pIspShd, ISP_SHAD_ENUM BlkInd)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    switch (BlkInd)
    {
    case SHAD_HDR:
        HalIspReadWdrTbl(isp->hal, pIspShd, E_ISP_SHAD_INIT);
        break;
    default:
        break;
    }

    return 0;
}
EXPORT_SYMBOL(DrvIspReadWdrTbl);

int DrvIspSetAeWin(ISP_DRV_HANDLE handle, ISP_AE_WIN *pAeWin, const RECT_t *pCropRect, const RECT_t *pCropMax)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;
    ISP_HAL_HANDLE hal = isp->hal;
    ISP_AE_WIN ae;

    if (pCropRect->w < 320 || pCropRect->h < 256)
    {
        ISP_DRV_ERR("[%s] Image W/H(%d, %d) is smaller than (%d, %d)!!!\n", __FUNCTION__, pCropRect->w, pCropRect->h, 320, 256);
        return -1;
    }

    if (pCropRect->x + pCropRect->w > pCropMax->w || pCropRect->y + pCropRect->h > pCropMax->h)
    {
        ISP_DRV_ERR("[%s] Image W/H(%d, %d) is greater than (%d, %d)!!!\n", __FUNCTION__, pCropRect->w, pCropRect->h, pCropMax->w, pCropMax->h);
        return -1;
    }

    ae.u2BlkNum_x = 32;
    ae.u2BlkNum_y = 32;
    ae.u2BlkSize_x = pAeWin->u2BlkSize_x ? pAeWin->u2BlkSize_x : pCropRect->w / 32;
    ae.u2BlkSize_y = pAeWin->u2BlkSize_y ? pAeWin->u2BlkSize_y : pCropRect->h / 32;
    ae.u2BlkOfst_h = pCropRect->x + ((pCropRect->w % 32) + 1) / 2;
    ae.u2BlkOfst_v = pCropRect->y + ((pCropRect->h % 32) + 1) / 2;

    return HalIspAeSetWin(hal, ae);
}
EXPORT_SYMBOL(DrvIspSetAeWin);

int DrvIspSetAwbWin(ISP_DRV_HANDLE handle, ISP_AWB_WIN *pAwbWin, const RECT_t *pCropRect, const RECT_t *pCropMax)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;
    ISP_HAL_HANDLE hal = isp->hal;
    ISP_AWB_WIN awb;

    if (pCropRect->w < 60 || pCropRect->h < 40)
    {
        ISP_DRV_ERR("[%s] Image W/H(%d, %d) is smaller than (%d, %d)!!!\n", __FUNCTION__, pCropRect->w, pCropRect->h, 60, 40);
        return -1;
    }

    if (pCropRect->x + pCropRect->w > pCropMax->w || pCropRect->y + pCropRect->h > pCropMax->h)
    {
        ISP_DRV_ERR("[%s] Image W/H(%d, %d) is greater than (%d, %d)!!!\n", __FUNCTION__, pCropRect->w, pCropRect->h, pCropMax->w, pCropMax->h);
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

    return HalIspAwbSetWin(hal, *pCropRect, awb);
}
EXPORT_SYMBOL(DrvIspSetAwbWin);

inline int DrvIspSetHistoAttr(ISP_DRV_HANDLE handle, u32 InWidth, u32 InHeight, ISP_HISTO_ATTR *pAttr, ISP_HISTO_WIN *pStaWin)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    if (InWidth < 120 || InHeight < 5)
    {
        ISP_DRV_ERR("[%s] Image W/H(%d, %d) is smaller than (%d, %d)!!!\n", __FUNCTION__, InWidth, InHeight, 120, 5);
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
    HalIspHistoSetAttr(hal, pAttr);

    pStaWin->u2Stawin_x_offset = 0;
    pStaWin->u2Stawin_y_offset = 0;
    pStaWin->u2Stawin_x_size = pAttr->u2BlkNum_x;
    pStaWin->u2Stawin_y_size = pAttr->u2BlkNum_y;

    return 0;
}
EXPORT_SYMBOL(DrvIspSetHistoAttr);

int DrvIspSetHistoWins(ISP_DRV_HANDLE handle, ISP_HISTO_WIN *pHistoWin, int idx)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    if (pHistoWin == NULL)
        return 0;

    return HalIspHistoSetWins(isp->hal, pHistoWin, idx);
}
EXPORT_SYMBOL(DrvIspSetHistoWins);

int DrvIspGetHistoWins(ISP_DRV_HANDLE handle, ISP_HISTO_WIN *pHistoWin, int idx)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    if (pHistoWin == NULL)
        return 0;

    return HalIspHistoGetWins(isp->hal, pHistoWin, idx);
}
EXPORT_SYMBOL(DrvIspGetHistoWins);

int DrvIspSetAfRoiMode(ISP_DRV_HANDLE handle, ISP_AF_ROI_MODE_e mode, u32 vertical_block_number)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    return HalIspAfSetRoiMode(isp->hal, mode, vertical_block_number);
}
EXPORT_SYMBOL(DrvIspSetAfRoiMode);

int DrvIspGetAfRoiMode(ISP_DRV_HANDLE handle, volatile ISP_AF_ROI_MODE_e *pmode, u32 *pvertical_block_number)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    return HalIspAfGetRoiMode(isp->hal, pmode, pvertical_block_number);
}

int DrvIspSetAfBnr(ISP_DRV_HANDLE handle, const IspAfBnr_t *pData)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    return HalIspAfSetBnr(isp->hal, pData);
}
EXPORT_SYMBOL(DrvIspSetAfBnr);

int DrvIspGetAfBnr(ISP_DRV_HANDLE handle, volatile IspAfBnr_t *pData)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    return HalIspAfGetBnr(isp->hal, pData);
}

int DrvIspSetAfYParam(ISP_DRV_HANDLE handle, u8 r, u8 g, u8 b)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    return HalIspAfSetYParam(isp->hal, r, g, b);
}
EXPORT_SYMBOL(DrvIspSetAfYParam);

int DrvIspGetAfYParam(ISP_DRV_HANDLE handle, u8 *r, u8 *g, u8 *b)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    return HalIspAfGetYParam(isp->hal, r, g, b);
}

int DrvIspSetAfSource(ISP_DRV_HANDLE handle, u8 *source)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    return HalIspAfSourceSelect(isp->hal, *source);
}
EXPORT_SYMBOL(DrvIspSetAfSource);

int DrvIspGetAfSource(ISP_DRV_HANDLE handle, u8 *select)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    return HalIspAfGetSourceSelect(isp->hal, select);
}

int DrvIspSetAeSource(ISP_DRV_HANDLE handle, u8 *source)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    return HalIspAeSourceSelect(isp->hal, *source);
}
EXPORT_SYMBOL(DrvIspSetAeSource);

int DrvIspSetAwbSource(ISP_DRV_HANDLE handle, u8 *source)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    return HalIspAwbSourceSelect(isp->hal, *source);
}
EXPORT_SYMBOL(DrvIspSetAwbSource);

int DrvIspSetAfWin(ISP_DRV_HANDLE handle, const ISP_AF_WIN *pAfWin, int idx, u32 nWidth, u32 nHeight, u8 af_src, u8 gmode_en)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;
    ISP_HAL_HANDLE hal = isp->hal;
    ISP_AF_WIN af = *pAfWin;

    if (pAfWin->x_end >= nWidth || pAfWin->y_end >= nHeight)
    {
        ISP_DRV_ERR("[%s] AfWin_changed(%d):%d, %d, %d, %d, ~W:%d, H:%d~\n", __FUNCTION__, idx, pAfWin->x_start, pAfWin->y_start, pAfWin->x_end, pAfWin->y_end, nWidth, nHeight);
        af.x_end = (pAfWin->x_end < nWidth) ? pAfWin->x_end : nWidth - 2;
        af.y_end = (pAfWin->y_end < nHeight) ? pAfWin->y_end : nHeight - 2;
    }

    return HalIspAfSetWins(hal, af, idx, af_src, gmode_en);
}
EXPORT_SYMBOL(DrvIspSetAfWin);

int DrvIspGetAfWin(ISP_DRV_HANDLE handle, ISP_AF_WIN *pAfWin, int idx)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    if (pAfWin == NULL)
        return 0;

    return HalIspAfGetWins(isp->hal, pAfWin, idx);
}

int DrvIspSetAfFilterAttr(ISP_DRV_HANDLE handle, const IspAfFilterAttr_t *paf_filter_attr)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    return HalIspAfSetFilterAttr(isp->hal, paf_filter_attr);
}
EXPORT_SYMBOL(DrvIspSetAfFilterAttr);

int DrvIspGetAfFilterAttr(ISP_DRV_HANDLE handle, volatile IspAfFilterAttr_t *paf_filter_attr)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    return HalIspAfGetFilterAttr(isp->hal, paf_filter_attr);
}

int DrvIspSetAfFilterSq(ISP_DRV_HANDLE handle, const IspAfFilterSq_t *paf_filtersq)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    return HalIspAfSetFilterSq(isp->hal, paf_filtersq);
}
EXPORT_SYMBOL(DrvIspSetAfFilterSq);

int DrvIspGetAfFilterSq(ISP_DRV_HANDLE handle, volatile IspAfFilterSq_t *paf_filtersq)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    return HalIspAfGetFilterSq(isp->hal, paf_filtersq);
}

int DrvIspSetAfPreFilter(ISP_DRV_HANDLE handle, const IspAfPreFilter_t *pData)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    return HalIspAfSetPreFilter(isp->hal, pData);
}
EXPORT_SYMBOL(DrvIspSetAfPreFilter);

int DrvIspGetAfPreFilter(ISP_DRV_HANDLE handle, volatile IspAfPreFilter_t *pData)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    return HalIspAfGetPreFilter(isp->hal, pData);
}

int DrvIspSetAfFirFilter(ISP_DRV_HANDLE handle, const IspAfFirFilter_t *pData)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    return HalIspAfSetFirFilter(isp->hal, pData);
}

int DrvIspGetAfFirFilter(ISP_DRV_HANDLE handle, volatile IspAfFirFilter_t *pData)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    return HalIspAfGetFirFilter(isp->hal, pData);
}

int DrvIspSetAfYMap(ISP_DRV_HANDLE handle, const IspAfYMap_t *pData)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    return HalIspAfSetYMap(isp->hal, pData);
}
EXPORT_SYMBOL(DrvIspSetAfYMap);

int DrvIspGetAfYMap(ISP_DRV_HANDLE handle, volatile IspAfYMap_t *pData)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    return HalIspAfGetYMap(isp->hal, pData);
}

int DrvIspSetAfLdg(ISP_DRV_HANDLE handle, const IspAfLdg_t *pData)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    return HalIspAfSetLdg(isp->hal, pData);
}
EXPORT_SYMBOL(DrvIspSetAfLdg);

int DrvIspGetAfLdg(ISP_DRV_HANDLE handle, volatile IspAfLdg_t *pData)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    return HalIspAfGetLdg(isp->hal, pData);
}

int DrvIspSetAfPeakMode(ISP_DRV_HANDLE handle, const IspAfPeakMode_t *pData)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    return HalIspAfSetPeakMode(isp->hal, pData);
}
EXPORT_SYMBOL(DrvIspSetAfPeakMode);

int DrvIspGetAfPeakMode(ISP_DRV_HANDLE handle, volatile IspAfPeakMode_t *pData)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    return HalIspAfGetPeakMode(isp->hal, pData);
}

int DrvIspSetAfGMode(ISP_DRV_HANDLE handle, const IspAfGMode_t *pData)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    return HalIspAfSetGMode(isp->hal, pData);
}

int DrvIspGetAfGMode(ISP_DRV_HANDLE handle, volatile IspAfGMode_t *pData)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    return HalIspAfGetGMode(isp->hal, pData);
}

int DrvIsp3dnrPvEnable(ISP_DRV_HANDLE handle)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    return HalIsp3dnrPvEnable(isp->hal);
}
EXPORT_SYMBOL(DrvIsp3dnrPvEnable);

inline int DrvIsp3dnrManualSwingRounderEnable(ISP_DRV_HANDLE handle, MS_BOOL bEn)
{
    return 0;
}
EXPORT_SYMBOL(DrvIsp3dnrManualSwingRounderEnable);

int DrvIsp3dnrAutoSwingRounderEnable(ISP_DRV_HANDLE handle, MS_BOOL bEn)
{
    return 0;
}
EXPORT_SYMBOL(DrvIsp3dnrAutoSwingRounderEnable);

int DrvIspImiEnable(ISP_DRV_HANDLE handle, MS_BOOL bIMI_En, ss_miu_addr_t nMiuAddr)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    HalIspImiEnable(isp->hal, bIMI_En, nMiuAddr);

    return 0;
}
EXPORT_SYMBOL(DrvIspImiEnable);

int DrvIspImiReservedSize(void)
{
    return HalIspImiReservedSize();
}
EXPORT_SYMBOL(DrvIspImiReservedSize);

int DrvIspImiGetWidthLimit(void)
{
    return HalIspImiGetWidthLimit();
}
EXPORT_SYMBOL(DrvIspImiGetWidthLimit);

u32 DrvIspTnrGetBufSize(IspDNRAttr_t *ptDnrAttr)
{
    if (ptDnrAttr == NULL)
        return 0;

    return HalIspTnrGetBufSize(ptDnrAttr->u16InWidth, ptDnrAttr->u16InHeight, ptDnrAttr->eCompressLevel);
}
EXPORT_SYMBOL(DrvIspTnrGetBufSize);

int DrvIspTnrEngineInit(ISP_DRV_HANDLE handle, IspMotionAttr_t *pMotionAttr, Isp3DNRCompressLevel_e eDnrCompressLevel)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;
    ISP_HAL_HANDLE hal = isp->hal;
    int s32RetVal = 0;

    s32RetVal |= HalIspTnrSetFrameAddress(hal, pMotionAttr->u32MotBaseRdmaAddr, pMotionAttr->u32MotBaseWdmaAddr, pMotionAttr->bRingMode);
    s32RetVal |= HalIspTnrSetRdmaConfig(hal, pMotionAttr->u16InWidth, pMotionAttr->u16InHeight, eDnrCompressLevel, pMotionAttr->bDnrEnable);
    s32RetVal |= HalIspTnrSetWdmaConfig(hal, pMotionAttr->u16InWidth, pMotionAttr->u16InHeight, eDnrCompressLevel, pMotionAttr->bDnrEnable);
    s32RetVal |= HalIspTnrEngineConfig(hal, eDnrCompressLevel, pMotionAttr->bDnrEnable);

    return s32RetVal;
}
EXPORT_SYMBOL(DrvIspTnrEngineInit);

int DrvIspTnrEngineDeInit(ISP_DRV_HANDLE handle)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;
    ISP_HAL_HANDLE hal = isp->hal;
    int s32RetVal = 0;

    s32RetVal |= HalIspTnrEngineEnable(hal, 0);

    return s32RetVal;
}
EXPORT_SYMBOL(DrvIspTnrEngineDeInit);

int DrvIspTnrEngineEnable(ISP_DRV_HANDLE handle, MS_BOOL bEn)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    return HalIspTnrEngineEnable(isp->hal, bEn);
}
EXPORT_SYMBOL(DrvIspTnrEngineEnable);

int DrvIspTnrEngineUpdate(ISP_DRV_HANDLE handle, Isp3DNRCompressLevel_e eDnrCompressLevel, u32 u32FrameCount)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    return HalIspTnrEngineUpdate(isp->hal, eDnrCompressLevel, u32FrameCount);
}
EXPORT_SYMBOL(DrvIspTnrEngineUpdate);

int DrvIspDnrEngineClockEnable(ISP_DRV_HANDLE handle, u32 dnr_engine, MS_BOOL dnr_enable)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    return HalIspDnrEngineClockEnable(isp->hal, dnr_engine, dnr_enable);
}
EXPORT_SYMBOL(DrvIspDnrEngineClockEnable);

int DrvIspDnrEngineTrigger1stFrame(ISP_DRV_HANDLE handle, u32 dnr_engine, MS_BOOL dnr_enable)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;
    ISP_HAL_HANDLE hal = isp->hal;
    int s32RetVal = 0;

    if (dnr_enable)
    {
        s32RetVal |= HalIspDnrTrigger1stFrame(hal, dnr_engine);
    }
    else
    {
        s32RetVal |= HalIspDnrEngineSwReset(hal, dnr_engine, 1);
        s32RetVal |= HalIspDnrEngineSwReset(hal, dnr_engine, 0);
    }

    return s32RetVal;
}
EXPORT_SYMBOL(DrvIspDnrEngineTrigger1stFrame);

int DrvIspDnrEngineAfter1stFrame(ISP_DRV_HANDLE handle, u32 dnr_engine, MS_BOOL dnr_enable, u32 u32FrameCount, IspInOutAttr_t *ptIspInOutAttr)
{
    int s32RetVal = 0;
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    s32RetVal |= HalIspDnrAfter1stFrame(isp->hal, dnr_engine, u32FrameCount, ptIspInOutAttr);

    return s32RetVal;
}
EXPORT_SYMBOL(DrvIspDnrEngineAfter1stFrame);

int DrvIspDnrEngineEnable(ISP_DRV_HANDLE handle, u32 dnr_engine, MS_BOOL dnr_enable)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;
    ISP_HAL_HANDLE hal = isp->hal;
    int s32RetVal = 0;

    if (dnr_enable)
        s32RetVal |= HalIspDnrEngineEnable(hal, dnr_engine, 1);
    else
        s32RetVal |= HalIspDnrEngineEnable(hal, dnr_engine, 0);

    return s32RetVal;
}
EXPORT_SYMBOL(DrvIspDnrEngineEnable);

int DrvIspDnrEngineInit(ISP_DRV_HANDLE handle, u32 dnr_engine, IspDNRAttr_t *DnrAttr)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;
    ISP_HAL_HANDLE hal = isp->hal;
    int s32RetVal = 0;

    s32RetVal |= HalIspDnrSetInputImageResolution(hal, dnr_engine, DnrAttr->u16InWidth, DnrAttr->u16InHeight);
    s32RetVal |= HalIspDnrSetBayerFmt(hal, dnr_engine, DnrAttr->eBayerId);
    s32RetVal |= HalIspDnrCompressBitDepth(hal, dnr_engine, DnrAttr->eCompressLevel, DnrAttr->u16InWidth);
    s32RetVal |= HalIspDnrSetCompressRounder(hal, DnrAttr->eCompressLevel, DnrAttr->eRounderSwingEn, DnrAttr->u8Rounder);
    s32RetVal |= HalIspDnrDataArrangeMode(hal, DnrAttr->eDataMode);
    s32RetVal |= HalIspDnrDscConfigPPS(hal, dnr_engine, DnrAttr->eCompressLevel, DnrAttr->u16InWidth, DnrAttr->u16InHeight);
    s32RetVal |= HalIspDnrSetHistoryFrameAddress(hal, dnr_engine, DnrAttr->u32HistBaseAddr);
    s32RetVal |= HalIspDnrSetReferenceFrameAddress(hal, dnr_engine, DnrAttr->u32RefBaseRdmaAddr, DnrAttr->u32RefBaseWdmaAddr, DnrAttr->bRingMode);
    s32RetVal |= HalIspDnrPreHistDsSelect(hal, dnr_engine, DnrAttr->ePreHistDS, DnrAttr->u16InWidth);
    s32RetVal |= HalIspDnrSetRdmaConfig(hal, dnr_engine, DnrAttr->u16InWidth, DnrAttr->u16InHeight, DnrAttr->eCompressLevel, DnrAttr->ePreHistDS, DnrAttr->u8RefRdmaReqThrd, DnrAttr->u8RefRdmaReqMax);
    s32RetVal |= HalIspDnrSetWdmaConfig(hal, dnr_engine, DnrAttr->u16InWidth, DnrAttr->u16InHeight, DnrAttr->eCompressLevel, DnrAttr->ePreHistDS, DnrAttr->u8RefWdmaReqThrd, DnrAttr->u8RefWdmaReqMax);

    return s32RetVal;
}
EXPORT_SYMBOL(DrvIspDnrEngineInit);

int DrvIspInitCfgCameraOpen(ISP_DRV_HANDLE handle, u16 u16Width, u16 u16Height, u8 u8RotationEnable)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    HalIspIqInitCfgCameraOpen(isp->hal, u16Width, u16Height, u8RotationEnable);

    return 0;
}
EXPORT_SYMBOL(DrvIspInitCfgCameraOpen);

inline int DrvIspVipStatisticCfg(ISP_DRV_HANDLE handle, u16 u16Width, u16 u16Height, MS_BOOL bEn)
{
    return 0;
}
EXPORT_SYMBOL(DrvIspVipStatisticCfg);

int DrvIspDnrEngineDeInit(ISP_DRV_HANDLE handle, u32 dnr_engine)
{
    int s32RetVal = 0;

    s32RetVal |= DrvIspDnrEngineEnable(handle, dnr_engine, 0);

    return s32RetVal;
}
EXPORT_SYMBOL(DrvIspDnrEngineDeInit);

int DrvIspHdrReadDynamicAlign(ISP_DRV_HANDLE handle, u32 dnr_engine, u16 *pdnr_iq_dynamic_est)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    return HalIspHdrReadDynamicAlignEst(isp->hal, dnr_engine, pdnr_iq_dynamic_est);
}
EXPORT_SYMBOL(DrvIspHdrReadDynamicAlign);

int DrvIspDnrReadIqNoiseEst(ISP_DRV_HANDLE handle, u32 dnr_engine, u16 *pdnr_iq_noise_est, u16 *pSrcNE)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    return HalIspDnrReadIqNoiseEst(isp->hal, dnr_engine, pdnr_iq_noise_est, pSrcNE);
}
EXPORT_SYMBOL(DrvIspDnrReadIqNoiseEst);

int DrvIspDnrMiuSel(ISP_DRV_HANDLE handle, u32 dnr_engine, u16 dnr_miu_sel)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;
    ISP_HAL_HANDLE hal = isp->hal;
    int s32RetVal = 0;

    s32RetVal |= HalIspDnrRdmaMiuSel(hal, dnr_engine, dnr_miu_sel);
    s32RetVal |= HalIspDnrWdmaMiuSel(hal, dnr_engine, dnr_miu_sel);

    return s32RetVal;
}

u32 DrvIsp3dnrGetRefBufSize(IspDNRAttr_t *ptDnrAttr)
{
    if (ptDnrAttr == NULL)
        return 0;

    return HalIsp3dnrGetRefBufSizeByLevel(ptDnrAttr->u16InWidth, ptDnrAttr->u16InHeight, ptDnrAttr->eCompressLevel);
}
EXPORT_SYMBOL(DrvIsp3dnrGetRefBufSize);

u32 DrvIsp3dnrGetHistBufSize(IspDNRAttr_t *ptDnrAttr)
{
    if (ptDnrAttr == NULL)
        return 0;

    return HalIsp3dnrGetHistBufSize(ptDnrAttr->u16InWidth, ptDnrAttr->u16InHeight, ptDnrAttr->ePreHistDS);
}
EXPORT_SYMBOL(DrvIsp3dnrGetHistBufSize);

int DrvIspRotSetFramePeriod(u32 nDevId, ISP_DRV_HANDLE handle, u32 frame_period_by_us, u16 u16InWidth, u16 u16InHeight)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    return HalIspRotSetFramePeriod(nDevId, isp->hal, frame_period_by_us, u16InWidth, u16InHeight);
}
EXPORT_SYMBOL(DrvIspRotSetFramePeriod);

MS_BOOL DrvIsp3DnrRotEngineIsTrue(IspRotationType_e eRotDirection)
{
    return HalIsp3DnrRotEngineIsTrue(eRotDirection);
}
EXPORT_SYMBOL(DrvIsp3DnrRotEngineIsTrue);

int DrvIspRotEngineInit(u32 nDevId, ISP_DRV_HANDLE handle, IspROTAttr_t *RotAttr)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;
    ISP_HAL_HANDLE hal = isp->hal;
    int s32RetVal = 0;
    MS_BOOL bRotEn = HalIsp3DnrRotEngineIsTrue(RotAttr->eRotType);

    s32RetVal |= HalIspRotDirection(hal, RotAttr->eRotType);
    if (bRotEn)
    {
        s32RetVal |= HalIspRotBitDepth(hal, RotAttr->eBitDepth, RotAttr->u16InWidth);
        s32RetVal |= HalIspRotSetRdmaBaseAddr(hal, RotAttr->u32BaseAddr, RotAttr->bRingMode);
        s32RetVal |= HalIspRotRdmaMiuReqNum(hal, RotAttr->u8MiuReqNum);
        s32RetVal |= HalIspRotRdmaMiuReqCycle(hal, RotAttr->u8MiuReqCycle);
    }
    s32RetVal |= HalIspRotSetRdmaRingMode(hal, RotAttr->bRingMode, 4);
    s32RetVal |= HalIspRotEngineEnable(hal, bRotEn);
    s32RetVal |= HalIspRotRdmaEnable(hal, bRotEn);

    return s32RetVal;
}
EXPORT_SYMBOL(DrvIspRotEngineInit);

int DrvIspRotEngineDeInit(ISP_DRV_HANDLE handle)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;
    ISP_HAL_HANDLE hal = isp->hal;
    int s32RetVal = 0;

    s32RetVal |= HalIspRotDirection(hal, eIspRotationType_0);
    s32RetVal |= HalIspRotSetRdmaRingMode(hal, 0, 1);
    s32RetVal |= HalIspRotRdmaEnable(hal, 0);
    s32RetVal |= HalIspRotEngineEnable(hal, 0);

    return s32RetVal;
}
EXPORT_SYMBOL(DrvIspRotEngineDeInit);

int DrvIspRotEngineInitEx(u32 nDevId, ISP_DRV_HANDLE handle, IspROTAttr_t *ptRotAttr, IspRotParam_t *ptIspRotParam_t)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;
    ISP_HAL_HANDLE hal = isp->hal;
    int s32RetVal = 0;

    s32RetVal |= HalIspRotDirection(hal, ptRotAttr->eRotType);
    s32RetVal |= HalIspRotConfig(hal, ptRotAttr, ptIspRotParam_t);
    s32RetVal |= HalIspRotEngineEnable(hal, HalIspRotEngineMode(ptRotAttr->eRotType));

    return s32RetVal;
}
EXPORT_SYMBOL(DrvIspRotEngineInitEx);

u32 DrvIspRotCalBufSize(IspRotParam_t *ptIspRotParam_t, u16 u16IsRealTimeMode, u16 u16IsCalClockCost)
{
    return HalIspRotCalBufSize(ptIspRotParam_t, u16IsRealTimeMode, u16IsCalClockCost);
}
EXPORT_SYMBOL(DrvIspRotCalBufSize);

void DrvIspRotReleaseBufSize(IspRotParam_t *ptIspRotParam_t)
{
    HalIspRotReleaseBufSize(ptIspRotParam_t);
}
EXPORT_SYMBOL(DrvIspRotReleaseBufSize);

u32 DrvIspMotionCalBufSize(u32 u32InWidth, u32 u32InHeight)
{
    return HalIspMotionCalRefBufSize(u32InWidth, u32InHeight);
}
EXPORT_SYMBOL(DrvIspMotionCalBufSize);

u8 DrvIspMotionRdmaGetMiuReqNum(void)
{
    return HalIspMotionRdmaGetMiuReqNum();
}
EXPORT_SYMBOL(DrvIspMotionRdmaGetMiuReqNum);

int DrvIspMotionEngineInit(ISP_DRV_HANDLE handle, IspMotionAttr_t *pMotionAttr)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;
    ISP_HAL_HANDLE hal = isp->hal;
    int s32RetVal = 0;

    if (HalIsp3DnrRotEngineIsTrue(pMotionAttr->eRotType))
    {
        s32RetVal |= HalIspMotionSetBaseAddr(hal, pMotionAttr->u32MotBaseWdmaAddr, pMotionAttr->u32MotBaseRdmaAddr, pMotionAttr->bRingMode);
        s32RetVal |= HalIspMotionWdmaMiuReqNum(hal, pMotionAttr->u8WdmaMiuReqNum);
        s32RetVal |= HalIspMotionWdmaMiuReqCycle(hal, pMotionAttr->u8WdmaMiuReqCycle);
        s32RetVal |= HalIspMotionRdmaMiuReqNum(hal, pMotionAttr->u8RdmaMiuReqNum);
        s32RetVal |= HalIspMotionRdmaMiuReqCycle(hal, pMotionAttr->u8RdmaMiuReqCycle);
    }
    s32RetVal |= HalIspMotionEnable(hal, pMotionAttr->bDnrEnable);

    return s32RetVal;
}
EXPORT_SYMBOL(DrvIspMotionEngineInit);

int DrvIspMotionEngineDeInit(ISP_DRV_HANDLE handle)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    return HalIspMotionEnable(hal, 0);
}
EXPORT_SYMBOL(DrvIspMotionEngineDeInit);

inline MS_BOOL DrvIspNeIsSupported(void)
{
    return HalIspNeIsSupported();
}
EXPORT_SYMBOL(DrvIspNeIsSupported);

u32 DrvIspNeCalBufSize(void)
{
    return HalIspNeCalRefBufSize();
}
EXPORT_SYMBOL(DrvIspNeCalBufSize);

int DrvIspNeEngineInit(ISP_DRV_HANDLE handle, IspROTAttr_t *RotAttr, IspMotionAttr_t *pMotionAttr)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    if (HalIspNeIsSupported() && !HalIsp3DnrRotEngineIsTrue(pMotionAttr->eRotType) && pMotionAttr->bDnrEnable)
    {
        HalIspRotEngineEnable(hal, 1);
        HalIspRotSetRdmaRingMode(hal, 0, 1);
        HalIspNeEnable(hal, 1);

        return HalIspMotionEnable(hal, 0);
    }

    return HalIspNeEnable(hal, 0);
}
EXPORT_SYMBOL(DrvIspNeEngineInit);

int DrvIspNeEngineDeInit(ISP_DRV_HANDLE handle)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    return HalIspNeEnable(hal, 0);
}
EXPORT_SYMBOL(DrvIspNeEngineDeInit);

u32 DrvIspWdrGetBigBufSize(void)
{
    return HalIspWdrGetBigBufSize();
}
EXPORT_SYMBOL(DrvIspWdrGetBigBufSize);

u32 DrvIspWdrGetSmallBufSize(void)
{
    return HalIspWdrGetSmallBufSize();
}
EXPORT_SYMBOL(DrvIspWdrGetSmallBufSize);

void DrvIspWdrSetBigBaseAddr(ISP_DRV_HANDLE handle, ss_miu_addr_t u32Buffer)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    HalIspWdrSetBigBaseAddr(isp->hal, u32Buffer);
}
EXPORT_SYMBOL(DrvIspWdrSetBigBaseAddr);

void DrvIspWdrSetSmallBaseAddr(ISP_DRV_HANDLE handle, ss_miu_addr_t u32Buffer)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    HalIspWdrSetSmallBaseAddr(isp->hal, u32Buffer);
}
EXPORT_SYMBOL(DrvIspWdrSetSmallBaseAddr);

void DrvIspWdrSetMloadBuffer(ISP_DRV_HANDLE handle, ss_miu_addr_t u32Buffer)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    HalIspWdrSetMloadBuffer(isp->hal, u32Buffer);
}
EXPORT_SYMBOL(DrvIspWdrSetMloadBuffer);

void DrvIspWdrSetLocalSizeEX(ISP_DRV_HANDLE handle, u16 u16Width, u16 u16Height, u8 u8BoxNum, u8 u8BoxToWinRatio)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    return HalIspWdrSetLocalSizeEX(isp->hal, u16Width, u16Height, u8BoxNum, u8BoxToWinRatio);
}
EXPORT_SYMBOL(DrvIspWdrSetLocalSizeEX);

int DrvIspWdrMultipleFrameEnable(ISP_DRV_HANDLE handle, MS_BOOL bEnable)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    return HalIspWdrMultipleFrameEnable(isp->hal, bEnable);
}
EXPORT_SYMBOL(DrvIspWdrMultipleFrameEnable);

int DrvIspWdrTrigger1stFrame(ISP_DRV_HANDLE handle)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    if (isp->hal == NULL)
        return -1;

    return HalIspWdrTrigger1stFrame(isp->hal);
}
EXPORT_SYMBOL(DrvIspWdrTrigger1stFrame);

void DrvIspSaveDebugValue(ISP_DRV_HANDLE handle, u16 value)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    HalIspSaveDebugValue(isp->hal, value);
}
EXPORT_SYMBOL(DrvIspSaveDebugValue);

unsigned int DrvIspGetYuvPipeId(void)
{
    return HalIspGetYuvPipeId();
}
EXPORT_SYMBOL(DrvIspGetYuvPipeId);

unsigned int DrvIspVifGetHdrChOffset(void)
{
    return HalIspVifGetHdrChOffset();
}
EXPORT_SYMBOL(DrvIspVifGetHdrChOffset);

unsigned int DrvIspVifGetInputMask(ISP_DRV_HANDLE handle)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    return HalIspVifGetSensorMask(isp->hal);
}
EXPORT_SYMBOL(DrvIspVifGetInputMask);

u32 DrvIspVifSetInputMask(ISP_DRV_HANDLE handle, u32 ch, u32 OnOff)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    return HalIspVifSensorMask(isp->hal, ch, OnOff);
}
EXPORT_SYMBOL(DrvIspVifSetInputMask);

int DrvIspVifVcMux2PipeSelect(ISP_DRV_HANDLE handle, u32 ch, u32 OnOff, u32 nFifoSel)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    return HalIspVifVcMux2PipeSelect(isp->hal, ch, OnOff, nFifoSel);
}
EXPORT_SYMBOL(DrvIspVifVcMux2PipeSelect);

int DrvIspVifVcMuxGetAfifoSelect(ISP_DRV_HANDLE handle, u32 ch)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    return HalIspVifVcMuxGetAfifoSelect(isp->hal, ch);
}
EXPORT_SYMBOL(DrvIspVifVcMuxGetAfifoSelect);

u32 DrvIspSetIspInputMaskRegShadow(ISP_DRV_HANDLE handle, u32 ch, MS_BOOL OnOff)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    HalIspInputMaskRegShadow(isp->hal, ch, OnOff);

    return 0;
}
EXPORT_SYMBOL(DrvIspSetIspInputMaskRegShadow);

u32 DrvIspGetIspInputMask(ISP_DRV_HANDLE handle, u32 ch)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    return HalIspGetInputMask(isp->hal, ch);
}

u32 DrvIspSetIspInputMask(ISP_DRV_HANDLE handle, u32 ch, u32 OnOff, u32 u32ShadowEn, u32 uDisableTimeOut)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    if (!u32ShadowEn)
    {
        HalIspInputMaskRegShadow(hal, ch, 1);
        HalIspInputMask(hal, ch, OnOff);

        while (!HalIspGetInputMask(hal, ch) && uDisableTimeOut && !HalIspGetRawIspIdle(hal))
        {
            uDisableTimeOut--;
            CamOsMsSleep(1);
        }
    }
    HalIspInputMaskRegShadow(hal, ch, u32ShadowEn);

    return HalIspInputMask(hal, ch, OnOff);
}
EXPORT_SYMBOL(DrvIspSetIspInputMask);

int DrvIspWdrClkEnable(ISP_DRV_HANDLE handle, u32 OnOff)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    return HalIspWdrClkEnable(isp->hal, OnOff);
}
EXPORT_SYMBOL(DrvIspWdrClkEnable);

int DrvIspShowIspInfo(ISP_DRV_HANDLE handle, char *sBuf, u32 nStrLen)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    return HalIspShowInfo(isp->hal, sBuf, nStrLen);
}

int DrvIspEnableHwRegShadow(ISP_DRV_HANDLE handle, unsigned int channel, MS_BOOL enable)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    return HalIspEnableDblBuf(isp->hal, E_ISP_PIPE_0, enable);
}
EXPORT_SYMBOL(DrvIspEnableHwRegShadow);

int DrvIspHdrEngineEnable(ISP_DRV_HANDLE handle, MS_BOOL enable)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    return HalIspHdrEnable(isp->hal, enable);
}
EXPORT_SYMBOL(DrvIspHdrEngineEnable);

int DrvIspAwbStatsEnable(ISP_DRV_HANDLE handle, MS_BOOL enable)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    return HalIspAwbStatsEnable(isp->hal, enable);
}
EXPORT_SYMBOL(DrvIspAwbStatsEnable);

int DrvIspAwbGetStatsEnable(ISP_DRV_HANDLE handle, MS_BOOL *penable)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    return HalIspAwbGetStatsEnable(isp->hal, penable);
}
EXPORT_SYMBOL(DrvIspAwbGetStatsEnable);

int DrvIspAwbSetSourceSelect(ISP_DRV_HANDLE handle, ISP_AWB_SOURCE_SELECT_e eSource)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    return HalIspAwbSourceSelect(isp->hal, eSource);
}

int DrvIspAwbGetSourceSelect(ISP_DRV_HANDLE handle, ISP_AWB_SOURCE_SELECT_e *peSource)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    return HalIspAwbGetSourceSelect(isp->hal, peSource);
}
EXPORT_SYMBOL(DrvIspAwbGetSourceSelect);

int DrvIspAwbStatisticConfigHdr(ISP_DRV_HANDLE handle, IspInOutAttr_t *ptIspInOutAttr, ISP_AWB_SOURCE_SELECT_e eAwbSrcSel)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;
    ISP_HAL_HANDLE hal = isp->hal;
    RECT_t tAwbCrop;

    if (isp == NULL || hal == NULL)
        return -1;

    HalIspAwbStatisticSrcConfig(hal, ptIspInOutAttr, eAwbSrcSel, &tAwbCrop);
    DrvIspSetAwbWin(handle, (ISP_AWB_WIN *)&ptIspInOutAttr->tAwbWin, &tAwbCrop, &ptIspInOutAttr->tAwbWinCropMax);

    return 0;
}
EXPORT_SYMBOL(DrvIspAwbStatisticConfigHdr);

int DrvIspHistoStatsEnable(ISP_DRV_HANDLE handle, MS_BOOL enable, int idx)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    return HalIspHistoStatsEnable(isp->hal, enable, idx);
}
EXPORT_SYMBOL(DrvIspHistoStatsEnable);

int DrvIspHistoGetStatsEnable(ISP_DRV_HANDLE handle, MS_BOOL *penable, int idx)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    return HalIspHistoGetStatsEnable(isp->hal, penable, idx);
}
EXPORT_SYMBOL(DrvIspHistoGetStatsEnable);

int DrvIspHistoGetSourceSelect(ISP_DRV_HANDLE handle, ISP_HISTO_SOURCE_SELECT_e *peSource, int idx)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    return HalIspHistoGetSourceSelect(isp->hal, peSource, idx);
}
EXPORT_SYMBOL(DrvIspHistoGetSourceSelect);

int DrvIspHistoStatisticConfigHdr(ISP_DRV_HANDLE handle, IspInOutAttr_t *ptIspInOutAttr, ISP_HISTO_SOURCE_SELECT_e eHistoSrcSel, int idx)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;
    ISP_HAL_HANDLE hal = isp->hal;
    ISP_HISTO_WIN stIspHistoWin;

    if (isp == NULL || hal == NULL)
        return -1;

    HalIspHistoStatisticSrcConfig(hal, ptIspInOutAttr, eHistoSrcSel, &stIspHistoWin, idx);

    return 0;
}
EXPORT_SYMBOL(DrvIspHistoStatisticConfigHdr);

u32 DrvIspGetDbgRotBaseAddr(ISP_DRV_HANDLE handle)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    return HalIspGetDbgRotBaseAddr(isp->hal);
}

u32 DrvIspGetDbgInputLineCnt(ISP_DRV_HANDLE handle)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    return HalIspGetDbgInputLineCnt(isp->hal);
}
EXPORT_SYMBOL(DrvIspGetDbgInputLineCnt);

void DrvIspDumpReg(u16 BankNo)
{
    HalIspDumpReg(BankNo);
}

u32 DrvIspGetSensorFrameCount(u32 nDevId)
{
    return HalIspGetSensorFrameCount(nDevId);
}
EXPORT_SYMBOL(DrvIspGetSensorFrameCount);

u8 DrvIspReadDramId(void)
{
    return HalIspReadDramId();
}
EXPORT_SYMBOL(DrvIspReadDramId);

u16 DrvIspReadResolutionId(void)
{
    return HalIspReadResolutionId();
}
EXPORT_SYMBOL(DrvIspReadResolutionId);

MS_BOOL DrvIspCheckChipCapability(u32 u32Width, u32 u32Height)
{
    return HalIspCheckChipCapability(u32Width, u32Height);
}
EXPORT_SYMBOL(DrvIspCheckChipCapability);

MS_BOOL DrvIspCheckHdrCapability(void)
{
    return HalIspCheckHdrCapability();
}
EXPORT_SYMBOL(DrvIspCheckHdrCapability);

MS_BOOL DrvIspCheckRotationCapability(IspRotationType_e eRotDirection)
{
    return HalIspCheckRotationCapability(eRotDirection);
}
EXPORT_SYMBOL(DrvIspCheckRotationCapability);

MS_BOOL DrvIspCheckLineBufferCapability(u32 InWidth, u32 *nLimitWidth)
{
    return HalIspCheckLineBufferCapability(InWidth, nLimitWidth);
}
EXPORT_SYMBOL(DrvIspCheckLineBufferCapability);

u16 DrvIspGetVpeCmdqFenceId(void)
{
    return HalIspGetVpeCmdqFenceId();
}
EXPORT_SYMBOL(DrvIspGetVpeCmdqFenceId);

u8 DrvIspRotGetMiuReqNum(void)
{
    return HalIspRotGetMiuReqNum();
}
EXPORT_SYMBOL(DrvIspRotGetMiuReqNum);

void DrvIspRdmaGetMiuReqParam(u32 nWidth, u32 nHeight, u8 *pMiuReqThrd, u8 *pMiuReqMax)
{
    HalIspRdmaGetMiuReqParam(nWidth, nHeight, pMiuReqThrd, pMiuReqMax);
}
EXPORT_SYMBOL(DrvIspRdmaGetMiuReqParam);

void DrvIspWdmaGetMiuReqParam(u16 nNode, u16 nIsRingMode, u16 nIsAutoMode, u8 *pMiuReqThrd, u8 *pMiuReqMax)
{
    HalIspWdmaGetMiuReqParam(nNode, nIsRingMode, nIsAutoMode, pMiuReqThrd, pMiuReqMax);
}
EXPORT_SYMBOL(DrvIspWdmaGetMiuReqParam);
