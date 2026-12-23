#ifndef _MHAL_CHIP_COMMON_ISP_DRV_PUB_DRV_ISP_H_
#define _MHAL_CHIP_COMMON_ISP_DRV_PUB_DRV_ISP_H_

#include "../../../common/hal_isp_cmdq_if.h"
#include "../../../common/mhal_common.h"
#include "../../common/drv_ms_isp_general.h"
#include "../../hal/infinity6c/pub/hal_isp.h"
#include "../../hal/infinity6c/pub/hal_isp_af.h"
#include "../../hal/infinity6c/pub/hal_isp_shadow.h"
#include "cam_os_wrapper.h"
#include "drv_isp_shadow.h"
#include "ms_platform.h"
#include <linux/types.h>

typedef void *ISP_DRV_HANDLE;

ISP_DRV_HANDLE DrvIspOpen(u32 nDevId);

void DrvIspClose(u32 nDevId, ISP_DRV_HANDLE handle);

int DrvIspResume(u32 nDevId);

int DrvIspSuspend(u32 nDevId);

ISP_DRV_HANDLE DrvIspGetHandle(u32 nDevId);

void DrvIspIspMaskIntAll(ISP_DRV_HANDLE handle);

IspCmdqIf_t *DrvIspChangeCmdqIF(ISP_DRV_HANDLE handle, IspCmdqIf_t *pNew);

void DrvIspClrCmdqIrq(ISP_DRV_HANDLE handle, u32 u32Event);

void DrvIspMaskCmdqIrq(ISP_DRV_HANDLE handle, u32 u32Event, MS_BOOL bEn);

void DrvIspForceCmdqIrq(ISP_DRV_HANDLE handle, u32 u32Event, MS_BOOL bEn);

void DrvIspPollCmdqIrq(ISP_DRV_HANDLE handle, u32 u32Event, u32 u32PollTime);

u32 DrvIspGetCmdqBuffSizePerFrame(void);

int DrvIspGetIspCmdqTrigBusId(u32 nDevId, ISP_DRV_HANDLE handle, IspCmdqIrqEvent_e eIrqEvent);

int DrvIspPowerOn(u32 nDevId, ISP_DRV_HANDLE handle, u8 FrameModeEn);

int DrvIspPowerOff(u32 nDevId, ISP_DRV_HANDLE handle, u8 FrameModeEn);

int DrvIspPowerOffYuvPipe(ISP_DRV_HANDLE handle);

int DrvIspResetIp(ISP_DRV_HANDLE handle, u32 nResetIpFlag);

int DrvIspInOutModeConfig(ISP_DRV_HANDLE handle, IspInOutAttr_t *ptIspInOutAttr, u32 nSegStart, u32 nSegEnd);

void DrvIspConfigAckTie1(ISP_DRV_HANDLE handle, u32 nPipe, MS_BOOL bEn);

int DrvIspApplyShadow(ISP_DRV_HANDLE handle, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, ISP_SHAD_ENUM BlkInd);

int DrvIspApplyDGain(ISP_DRV_HANDLE handle, IqWbgCfg_t *wbg, u32 u32gain_p0_pre, u32 u32gain_p0, u32 u32gain_p1, u32 u32gain_post, u32 nGainGroup);

int DrvIspApplyIspBypassMode(ISP_DRV_HANDLE handle);

typedef void (*DrvIspCallback)(void *, void *);

typedef enum
{
    E_ISP_CB_TYPE_FRAME_DONE = 0,
    E_ISP_CB_TYPE_FRAME_START = 1,
    E_ISP_CB_TYPE_ISP_OUT_DMA_DONE = 2,
    E_ISP_CB_TYPE_ISP_RDMA1_DONE = 3,
    E_ISP_CB_TYPE_ISP_OUT_DMA_LINE_CNT0_HIT = 4,
    E_ISP_CB_TYPE_ISP_WDMA0_DONE = 5,
    E_ISP_CB_TYPE_ISP_WDMA1_DONE = 6,
    E_ISP_CB_TYPE_ISP_EXT0_WDMA_DONE = 7,
    E_ISP_CB_TYPE_ISP_EXT1_WDMA_DONE = 8,
    E_ISP_CB_TYPE_ISP_EXT2_WDMA_DONE = 9,
    E_ISP_CB_TYPE_ISP_HDROUT_WDMA_DONE = 10,
    E_ISP_CB_TYPE_MAX = 11,
} IspCbType_e;

int DrvIsp_RegisterCallback(ISP_DRV_HANDLE handle, IspCbType_e eID, DrvIspCallback fpCB, void *pData);

typedef struct
{
    void *pAE0;
    void *pAE1;
    void *pAWB;
    void *pHisto0;
    void *pHisto1;
    void *pAF;
    void *pAWB_short_frame;
    void *pHisto0_Short_Frame;
    void *pRGBIR;
    void *pNE;
    void *pHistoVip;
} IspAllStats_t;

int DrvIspIsPreRotMode(IspRotationType_e eRotType);

int DrvIspIsHwPost3DNR(void);

u32 DrvIsp3dnrGetRefBufSize(IspDNRAttr_t *ptDnrAttr);

u32 DrvIsp3dnrGetHistBufSize(IspDNRAttr_t *ptDnrAttr);

int DrvIspGetHwStatisticsBufferSize(void);

int DrvIspAssignHwStatisticsBuffer(ISP_DRV_HANDLE handle, ss_miu_addr_t nMiuAddr, void *pVirt, u32 nSize, u8 bCacheable);

int DrvIspResetHwStatisticsBufferAddr(ISP_DRV_HANDLE handle);

int DrvIspAwbSwitchHwStatsForHdrPipe(ISP_DRV_HANDLE handle, u8 bLongFrame);

int DrvIspGetStatisticsBufInfo(ISP_DRV_HANDLE handle, IspAllStats_t *pInfo);

int DrvIspAssignStatisticsBufInfo(ISP_DRV_HANDLE handle, void *pVirt, IspAllStats_t *pInfo);

int DrvIspRawStorePipeConfig(ISP_DRV_HANDLE handle, unsigned int nChannel, IspWdmaCfg_t *ptWdmaCfg);

int DrvIspRawStorePipeDisable(ISP_DRV_HANDLE handle, unsigned int nChannel);

int DrvIspRawStorePipeEnable(ISP_DRV_HANDLE handle, unsigned int nChannel);

int DrvIspRawFetchPipeConfig(ISP_DRV_HANDLE handle, unsigned int nChannel, IspRdmaCfg_t *ptRdmaCfg);

int DrvIspRawFetchPipeDisable(ISP_DRV_HANDLE handle, unsigned int nChannel);

int DrvIspRawFetchPipeEnable(ISP_DRV_HANDLE handle, unsigned int nChannel);

int DrvIspRawStorePipeUpdateAddr(ISP_DRV_HANDLE handle, unsigned int channel, ss_miu_addr_t raw_addr);

int DrvIspRawFetchPipeUpdateAddr(ISP_DRV_HANDLE handle, unsigned int channel, ss_miu_addr_t raw_addr);

int DrvIspRawFetchPipeTrigger(ISP_DRV_HANDLE handle, unsigned int nChannel);

int DrvIspSetRdmaFenceID(ISP_DRV_HANDLE handle, IspDmaId_e eIspDmaId, u16 nFenceID);

u16 DrvIspGetRdmaFenceID(ISP_DRV_HANDLE handle, IspDmaId_e eIspDmaId);

int DrvIspSetDebugFenceID(ISP_DRV_HANDLE handle, u16 id, u16 nFenceID);

u16 DrvIspGetDebugFenceID(ISP_DRV_HANDLE handle, u16 id);

int DrvIspDmaRingBufferEnable(ISP_DRV_HANDLE handle, unsigned int nChannel, MS_BOOL bEn);

int DrvIspDmaSetRingBufferSize(ISP_DRV_HANDLE handle, unsigned int nChannel, unsigned int nSize);

int DrvIspDmaFetchRingBufferEnable(ISP_DRV_HANDLE handle, unsigned int nChannel, MS_BOOL bEn);

int DrvIspDmaFetchSetRingBufferSize(ISP_DRV_HANDLE handle, unsigned int nChannel, unsigned int nSize);

int DrvIspDmaFbcEnable(ISP_DRV_HANDLE handle, unsigned int nChannel, MS_BOOL bEn);

int DrvIspDmaFbdEnable(ISP_DRV_HANDLE handle, unsigned int nChannel, MS_BOOL bEn);

int DrvIspDmaWdmaFifoConfig(ISP_DRV_HANDLE handle, MS_BOOL bHdrRtMode);

int DrvIspDmaFbdFrameWidth(ISP_DRV_HANDLE handle, unsigned int nChannel, unsigned int width);

int DrvIspRawStorePitchAddrConfig(ISP_DRV_HANDLE handle, unsigned int nChannel, unsigned int nIsHeadTail, unsigned int nWidth, unsigned int nHeight, unsigned int eIspDataPrecision, ss_miu_addr_t nMiuAddr, unsigned int nIsCompressed, u32 nRingHeight);

int DrvIspRawFetchPitchAddrConfig(ISP_DRV_HANDLE handle, u32 nChannel, u32 nWidth, u32 nHeight, u32 eIspDataPrecision, ss_miu_addr_t nMiuAddr, u32 nIsCompressed, u32 nRingHeight, u32 nPitch, u32 nStartX);

int DrvIspDmaDoubleBuffEnable(ISP_DRV_HANDLE handle, unsigned int nChannel, MS_BOOL bEn);

int DrvIspLogGamma16to12Enable(ISP_DRV_HANDLE handle, u32 id, MS_BOOL enable);

int DrvIsp3aStatisticConfig(ISP_DRV_HANDLE handle, IspInOutAttr_t *ptIspInOutAttr);

int DrvIsp3aStatisticDisable(ISP_DRV_HANDLE handle);

int DrvIspSetAeWin(ISP_DRV_HANDLE handle, ISP_AE_WIN *pAeWin, const RECT_t *pCropRect, const RECT_t *pCropMax);

int DrvIspSetAwbWin(ISP_DRV_HANDLE handle, ISP_AWB_WIN *pAwbWin, const RECT_t *pCropRect, const RECT_t *pCropMax);

int DrvIspSetHistoWins(ISP_DRV_HANDLE handle, ISP_HISTO_WIN *pHistoWin, int idx);

int DrvIspGetHistoWins(ISP_DRV_HANDLE handle, ISP_HISTO_WIN *pHistoWin, int idx);

int DrvIspSetAfRoiMode(ISP_DRV_HANDLE handle, ISP_AF_ROI_MODE_e mode, u32 vertical_block_number);

int DrvIspSetAfBnr(ISP_DRV_HANDLE handle, const IspAfBnr_t *pData);

int DrvIspSetAfYParam(ISP_DRV_HANDLE handle, u8 r, u8 g, u8 b);

int DrvIspSetAfSource(ISP_DRV_HANDLE handle, u8 *source);

int DrvIspSetAeSource(ISP_DRV_HANDLE handle, u8 *source);

int DrvIspSetAwbSource(ISP_DRV_HANDLE handle, u8 *source);

int DrvIspSetAfWin(ISP_DRV_HANDLE handle, const ISP_AF_WIN *pAfWin, int idx, u32 nWidth, u32 nHeight, u8 af_src, u8 gmode_en);

int DrvIspSetAfFilterAttr(ISP_DRV_HANDLE handle, const IspAfFilterAttr_t *paf_filter_attr);

int DrvIspSetAfFilterSq(ISP_DRV_HANDLE handle, const IspAfFilterSq_t *paf_filtersq);

int DrvIspSetAfPreFilter(ISP_DRV_HANDLE handle, const IspAfPreFilter_t *pData);

int DrvIspSetAfFirFilter(ISP_DRV_HANDLE handle, const IspAfFirFilter_t *pData);

int DrvIspSetAfYMap(ISP_DRV_HANDLE handle, const IspAfYMap_t *pData);

int DrvIspSetAfLdg(ISP_DRV_HANDLE handle, const IspAfLdg_t *pData);

int DrvIspSetAfPeakMode(ISP_DRV_HANDLE handle, const IspAfPeakMode_t *pData);

int DrvIspSetAfGMode(ISP_DRV_HANDLE handle, const IspAfGMode_t *pData);

int DrvIspRdmaMiuSel(ISP_DRV_HANDLE handle, unsigned int nChannel, u16 u16RdmaMiuSel);

int DrvIspRdmaUpdateBaseAddrEx(ISP_DRV_HANDLE handle, unsigned int nChannel, ss_miu_addr_t nAddr, u16 u16FrameIdx);

int DrvIspRdmaSetFrameIndexMode(ISP_DRV_HANDLE handle, unsigned int nChannel, u16 u16FrameIdxMode);

int DrvIspWdmaMiuSel(ISP_DRV_HANDLE handle, unsigned int nChannel, u16 u16WdmaMiuSel);

int DrvIspWdmaUpdateBaseAddrEx(ISP_DRV_HANDLE handle, unsigned int nChannel, ss_miu_addr_t nAddr, u16 u16FrameIdx);

int DrvIspWdmaSetFrameIndexMode(ISP_DRV_HANDLE handle, unsigned int nChannel, u16 u16FrameIdxMode);

int DrvIspIsExtWdma420(void);

int DrvIspIsSegExtDma(void);

int DrvIspExtWdmaActConfig(ISP_DRV_HANDLE handle, ISP_EXT_WDMA_ATTR tIspExtWdmaAttr);

int DrvIspExtWdmaActDisable(ISP_DRV_HANDLE handle, WDMA_PATH eExtWdmaPath, MS_BOOL bForceRiuEn);

MS_BOOL DrvIspIsExtWdmaActEnable(ISP_DRV_HANDLE handle);

int DrvIspSegResetById(ISP_DRV_HANDLE handle, u32 nSegId);

int DrvIspSegExtRdmaConfig(ISP_DRV_HANDLE handle, EXTRDMA_PATH eNode, IspRdmaCfg_t *ptRdmaCfg);

int DrvIspSegExtRdmaRawFetchBaseAddr(ISP_DRV_HANDLE handle, EXTRDMA_PATH eNode, ss_miu_addr_t raw_addr);

int DrvIspSegExtRdmaRawFetchTrigger(ISP_DRV_HANDLE handle, EXTRDMA_PATH eNode);

int DrvIspSetSegRdma2StaEnable(ISP_DRV_HANDLE handle, MS_BOOL bEn, MS_BOOL bForceRiuEn);

int DrvIsp3dnrPvEnable(ISP_DRV_HANDLE handle);

int DrvIsp3dnrManualSwingRounderEnable(ISP_DRV_HANDLE handle, MS_BOOL bEn);

int DrvIsp3dnrAutoSwingRounderEnable(ISP_DRV_HANDLE handle, MS_BOOL bEn);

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

int DrvIspDnrEngineDeInit(ISP_DRV_HANDLE handle, u32 dnr_engine);

int DrvIspDnrReadIqNoiseEst(ISP_DRV_HANDLE handle, u32 dnr_engine, u16 *pdnr_iq_noise_est, u16 *pSrcNE);

MS_BOOL DrvIsp3DnrRotEngineIsTrue(IspRotationType_e eRotDirection);

int DrvIspRotEngineDeInit(ISP_DRV_HANDLE handle);

int DrvIspRotEngineInitEx(u32 nDevId, ISP_DRV_HANDLE handle, IspROTAttr_t *ptRotAttr, IspRotParam_t *ptIspRotParam_t);

u32 DrvIspRotCalBufSize(IspRotParam_t *ptIspRotParam_t, u16 u16IsRealTimeMode, u16 u16IsCalClockCost);

void DrvIspRotReleaseBufSize(IspRotParam_t *ptIspRotParam_t);

u8 DrvIspMotionRdmaGetMiuReqNum(void);

int DrvIspMotionEngineDeInit(ISP_DRV_HANDLE handle);

int DrvIspNeEngineDeInit(ISP_DRV_HANDLE handle);

int DrvIspHdrReadDynamicAlign(ISP_DRV_HANDLE handle, u32 dnr_engine, u16 *pdnr_iq_dynamic_est);

u32 DrvIspWdrGetBigBufSize(void);

u32 DrvIspWdrGetSmallBufSize(void);

void DrvIspWdrSetBigBaseAddr(ISP_DRV_HANDLE handle, ss_miu_addr_t u32Buffer);

void DrvIspWdrSetSmallBaseAddr(ISP_DRV_HANDLE handle, ss_miu_addr_t u32Buffer);

void DrvIspWdrSetLocalSizeEX(ISP_DRV_HANDLE handle, u16 u16Width, u16 u16Height, u8 u8BoxNum, u8 u8BoxToWinRatio);

int DrvIspWdrMultipleFrameEnable(ISP_DRV_HANDLE handle, MS_BOOL bEnable);

int DrvIspWdrTrigger1stFrame(ISP_DRV_HANDLE handle);

unsigned int DrvIspGetYuvPipeId(void);

unsigned int DrvIspVifGetHdrChOffset(void);

unsigned int DrvIspVifGetInputMask(ISP_DRV_HANDLE handle);

u32 DrvIspVifSetInputMask(ISP_DRV_HANDLE handle, u32 ch, u32 OnOff);

int DrvIspVifVcMux2PipeSelect(ISP_DRV_HANDLE handle, u32 ch, u32 OnOff, u32 nFifoSel);

u32 DrvIspSetIspInputMaskRegShadow(ISP_DRV_HANDLE handle, u32 ch, MS_BOOL OnOff);

u32 DrvIspGetIspInputMask(ISP_DRV_HANDLE handle, u32 ch);

u32 DrvIspSetIspInputMask(ISP_DRV_HANDLE handle, u32 ch, u32 OnOff, u32 u32ShadowEn, u32 uDisableTimeOut);

int DrvIspWdrClkEnable(ISP_DRV_HANDLE handle, u32 OnOff);

int DrvIspEnableHwRegShadow(ISP_DRV_HANDLE handle, unsigned int channel, MS_BOOL enable);

int DrvIspHdrEngineEnable(ISP_DRV_HANDLE handle, MS_BOOL enable);

int DrvIspAwbStatisticConfigHdr(ISP_DRV_HANDLE handle, IspInOutAttr_t *ptIspInOutAttr, ISP_AWB_SOURCE_SELECT_e eAwbSrcSel);

int DrvIspHistoSwitchHwBuffForHdrPipe(ISP_DRV_HANDLE handle, u8 bLongFrame, int idx);

int DrvIspHistoStatisticConfigHdr(ISP_DRV_HANDLE handle, IspInOutAttr_t *ptIspInOutAttr, ISP_HISTO_SOURCE_SELECT_e eHistoSrcSel, int idx);

int DrvIspInitCfgCameraOpen(ISP_DRV_HANDLE handle, u16 u16Width, u16 u16Height, u8 u8RotationEnable);

int DrvIspShowIspInfo(ISP_DRV_HANDLE handle, char *sBuf, u32 nStrLen);

int DrvIspEnableIrq(u32 nDevId, ISP_DRV_HANDLE handle, IspIrqMode_e eMode, u32 u32Enable);

int DrvIspCheckIrq(u32 nDevId, ISP_DRV_HANDLE handle, IspIrqMode_e eMode, IspIrqStatus_e *eStatus);

int DrvIspGetIrqNum(u32 nDevId);

void DrvIspSetClockRate(u32 nDevId, u32 u32Clk);

u32 DrvIspGetDefaultClock(u32 nDevId, u32 *pu32DefClkIdx);

u32 DrvIspGetSupportClockNum(u32 nDevId);

u32 DrvIspGetSensorFrameCount(u32 nDevId);

unsigned int DrvIspGetIrqsCnt(u32 nDevId, unsigned int nId);

u32 DrvIspGetFrameDoneIrqsCnt(u32 nDevId, u32 nCh);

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

#endif
