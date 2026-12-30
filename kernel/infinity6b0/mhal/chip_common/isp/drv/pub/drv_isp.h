#ifndef _MHAL_CHIP_COMMON_ISP_DRV_PUB_DRV_ISP_H_
#define _MHAL_CHIP_COMMON_ISP_DRV_PUB_DRV_ISP_H_

#include "../../../common/hal_isp_cmdq_if.h"
#include "../../../common/mhal_common.h"
#include "../../common/drv_ms_isp_general.h"
#include "../../hal/infinity6b0/pub/hal_isp.h"
#include "../../hal/infinity6b0/pub/hal_isp_shadow.h"
#include "drv_isp_shadow.h"

typedef void *ISP_DRV_HANDLE;

ISP_DRV_HANDLE DrvIsp_Open(void);

void DrvIsp_Close(ISP_DRV_HANDLE handle);

int DrvIsp_Resume(void);

int DrvIsp_Suspend(void);

IspCmdqIf_t *DrvIsp_ChangeCmdqIF(ISP_DRV_HANDLE handle, IspCmdqIf_t *pNew);

void DrvIsp_ClrCmdqIrq(ISP_DRV_HANDLE handle, unsigned int u32Event);

void DrvIsp_MaskCmdqIrq(ISP_DRV_HANDLE handle, unsigned int u32Event, MS_BOOL bEn);

void DrvIsp_ForceCmdqIrq(ISP_DRV_HANDLE handle, unsigned int u32Event, MS_BOOL bEn);

void DrvIsp_PollCmdqIrq(ISP_DRV_HANDLE handle, unsigned int u32Event, unsigned int u32PollTime);

unsigned int DrvIsp_GetCmdqBuffSizePerFrame(void);

int DrvIsp_GetIspCmdqTrigBusId(ISP_DRV_HANDLE handle, IspCmdqIrqEvent_e eIrqEvent);

int DrvIsp_PowerOn(ISP_DRV_HANDLE handle, unsigned char FrameModeEn);

int DrvIsp_PowerOff(ISP_DRV_HANDLE handle, unsigned char FrameModeEn);

int DrvIsp_ResetIp(ISP_DRV_HANDLE handle, unsigned int nResetIpFlag);

int DrvIsp_InOutModeConfig(ISP_DRV_HANDLE handle, IspInOutAttr_t *ptIspInOutAttr);

int DrvIsp_ConfigIspPipeSrcMux(ISP_DRV_HANDLE handle);

int DrvIsp_ApplyShadow(ISP_DRV_HANDLE handle, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, ISP_SHAD_ENUM BlkInd);

int DrvIsp_ApplyDGain(ISP_DRV_HANDLE handle, IQ_WBG_CFG *wbg, unsigned int u32gain_p0_pre, unsigned int u32gain_p0, unsigned int u32gain_p1, unsigned int u32gain_post);

int DrvIsp_ApplyIspBypassMode(ISP_DRV_HANDLE handle);

typedef void (*DrvIspCallback)(void *, void *);

typedef enum
{
    eISP_CB_TYPE_FRAME_DONE = 0,
    eISP_CB_TYPE_FRAME_START = 1,
    eISP_CB_TYPE_ISP_OUT_DMA_DONE = 2,
    eISP_CB_TYPE_ISP_RDMA1_DONE = 3,
    eISP_CB_TYPE_ISP_OUT_DMA_LINE_CNT0_HIT = 4,
    eISP_CB_TYPE_ISP_WDMA0_DONE = 5,
    eISP_CB_TYPE_ISP_WDMA1_DONE = 6,
    eISP_CB_TYPE_ISP_AE_DONE = 7,
    eISP_CB_TYPE_MAX = 8,
} IspCbType_e;

ISP_DRV_HANDLE DrvIsp_GetHandle(void);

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
    void *pRGBIR;
} IspAllStats_t;

int DrvIsp_IsHwPost3DNR(void);

unsigned int DrvIsp_3DNR_CalRefBufSize(IspDNRAttr_t *ptDnrAttr);

unsigned int DrvIsp_3DNR_CalHistBufSize(IspDNRAttr_t *ptDnrAttr);

int DrvIsp_HWBufferAllocSize(void);

int DrvIsp_HWBufferAssign(ISP_DRV_HANDLE handle, unsigned int nMiuAddr, unsigned int nVirt, unsigned int nSize, unsigned char bCacheable);

int DrvIsp_AWB_SwitchHwBuffForHdrPipe(ISP_DRV_HANDLE handle, unsigned char bLongFrame);

int DrvIsp_BufferPtrAssign(ISP_DRV_HANDLE handle, unsigned int nVirt, IspAllStats_t *pInfo);

int DrvIsp_CopyStatisBufInfo(ISP_DRV_HANDLE handle, IspAllStats_t *pInfo, unsigned char bIsEnableEarlyAeDone);

int DrvIsp_CopyAeStatisBufInfo(ISP_DRV_HANDLE handle, IspAllStats_t *pInfo);

int DrvIsp_RawStorePipeConfig(ISP_DRV_HANDLE handle, unsigned int nChannel, IspWdmaCfg_t *ptWdmaCfg);

int DrvIsp_RawStorePipeDisable(ISP_DRV_HANDLE handle, unsigned int nChannel);

int DrvIsp_RawFetchPipeConfig(ISP_DRV_HANDLE handle, unsigned int nChannel, IspRdmaCfg_t *ptRdmaCfg);

int DrvIsp_RawFetchPipeDisable(ISP_DRV_HANDLE handle, unsigned int nChannel);

int DrvIsp_RawStorePipeUpdateAddr(ISP_DRV_HANDLE handle, unsigned int channel, unsigned int raw_addr);

int DrvIsp_RawFetchPipeUpdateAddr(ISP_DRV_HANDLE handle, unsigned int channel, unsigned int raw_addr);

int DrvIsp_RawFetchPipeTrigger(ISP_DRV_HANDLE handle, unsigned int nChannel);

int DrvIsp_SetDebugFenceID(ISP_DRV_HANDLE handle, short unsigned int id, short unsigned int nFenceID);

short unsigned int DrvIsp_GetDebugFenceID(ISP_DRV_HANDLE handle, short unsigned int id);

int DrvIsp_DMA_RingBufferEnable(ISP_DRV_HANDLE handle, unsigned int nChannel, MS_BOOL bEn);

int DrvIsp_DMA_RingBufferSetSize(ISP_DRV_HANDLE handle, unsigned int nChannel, unsigned int nSize);

int DrvIsp_DMA_CompressEnable(ISP_DRV_HANDLE handle, MS_BOOL bEn);

int DrvIsp_DMA_FbcEnable(ISP_DRV_HANDLE handle, unsigned int nChannel, MS_BOOL bEn);

int DrvIsp_DMA_FbdEnable(ISP_DRV_HANDLE handle, unsigned int nChannel, MS_BOOL bEn);

int DrvIsp_DMA_WdmaFifoConfig(ISP_DRV_HANDLE handle, MS_BOOL bHdrRtMode);

int DrvIsp_DMA_FbdFrameWidth(ISP_DRV_HANDLE handle, unsigned int nChannel, unsigned int width);

int DrvIsp_RawStorePitchAddrConfig(ISP_DRV_HANDLE handle, unsigned int nChannel, unsigned int nIsHeadTail, unsigned int nWidth, unsigned int nHeight, unsigned int eIspDataPrecision, unsigned int nMiuAddr, unsigned int nIsCompressed, unsigned int nIsRing);

int DrvIsp_RawFetchPitchAddrConfig(ISP_DRV_HANDLE handle, unsigned int nChannel, unsigned int nWidth, unsigned int nHeight, unsigned int eIspDataPrecision, unsigned int nMiuAddr, unsigned int nIsCompressed, unsigned int nIsRing, unsigned int nPitch, unsigned int nStartX);

int DrvIsp_3A_StatisticConfig(ISP_DRV_HANDLE handle, IspInOutAttr_t *ptIspInOutAttr);

int DrvIsp_3A_StatisticDisable(ISP_DRV_HANDLE handle);

int DrvIsp_SetAeWin(ISP_DRV_HANDLE handle, ISP_AE_WIN *pAeWin, const RECT_t *pCropRect, const RECT_t *pCropMax);

int DrvIsp_SetAwbWin(ISP_DRV_HANDLE handle, ISP_AWB_WIN *pAwbWin, const RECT_t *pCropRect, const RECT_t *pCropMax);

int DrvIsp_SetHistoWins(ISP_DRV_HANDLE handle, ISP_HISTO_WIN *pHistoWin, int idx);

int DrvIsp_GetHistoWins(ISP_DRV_HANDLE handle, ISP_HISTO_WIN *pHistoWin, int idx);

int DrvIsp_SetAfROIMode(ISP_DRV_HANDLE handle, ISP_AF_ROI_MODE mode, unsigned int vertical_block_number);

int DrvIsp_GetAfROIMode(ISP_DRV_HANDLE handle, volatile ISP_AF_ROI_MODE *pmode, unsigned int *pvertical_block_number);

int DrvIsp_SetAfWin(ISP_DRV_HANDLE handle, const ISP_AF_WIN *pAfWin, int idx);

int DrvIsp_SetAfFilterAttr(ISP_DRV_HANDLE handle, const ISP_AF_FILTER_ATTR *paf_filter_attr);

int DrvIsp_GetAfFilterAttr(ISP_DRV_HANDLE handle, volatile ISP_AF_FILTER_ATTR *paf_filter_attr);

int DrvIsp_SetAfFilterSq(ISP_DRV_HANDLE handle, const ISP_AF_FILTERSQ *paf_filtersq);

int DrvIsp_GetAfFilterSq(ISP_DRV_HANDLE handle, volatile ISP_AF_FILTERSQ *paf_filtersq);

int DrvIsp_RdmaMiuSel(ISP_DRV_HANDLE handle, unsigned int nChannel, short unsigned int u16RdmaMiuSel);

int DrvIsp_RdmaUpdateBaseAddrEx(ISP_DRV_HANDLE handle, unsigned int nChannel, unsigned int nAddr, short unsigned int u16FrameIdx);

int DrvIsp_RdmaSetFrameIndexMode(ISP_DRV_HANDLE handle, unsigned int nChannel, short unsigned int u16FrameIdxMode);

int DrvIsp_WdmaMiuSel(ISP_DRV_HANDLE handle, unsigned int nChannel, short unsigned int u16WdmaMiuSel);

int DrvIsp_WdmaUpdateBaseAddrEx(ISP_DRV_HANDLE handle, unsigned int nChannel, unsigned int nAddr, short unsigned int u16FrameIdx);

int DrvIsp_WdmaSetFrameIndexMode(ISP_DRV_HANDLE handle, unsigned int nChannel, short unsigned int u16FrameIdxMode);

int DrvIsp_IsExtWdma420(void);

int DrvIsp_IsExtWdma2(void);

int DrvIsp_ExtWdmaActConfig(ISP_DRV_HANDLE handle, ISP_EXT_WDMA_ATTR tIspExtWdmaAttr);

int DrvIsp_ExtWdmaActDisable(ISP_DRV_HANDLE handle, WDMA_PATH eExtWdmaPath, MS_BOOL bForceRiuEn);

MS_BOOL DrvIsp_IsExtWdmaActEnable(ISP_DRV_HANDLE handle);

int DrvIsp_StatisticsMloadMiuSel(ISP_DRV_HANDLE handle, short unsigned int statistics_mload_miu_sel);

int DrvIsp_Statistics1MiuSel(ISP_DRV_HANDLE handle, short unsigned int statistics1_miu_sel);

int DrvIsp_DNREngineParallelMode(ISP_DRV_HANDLE handle, MS_BOOL enable);

int DrvIsp_DNREngineClockEnable(ISP_DRV_HANDLE handle, unsigned int dnr_engine, MS_BOOL dnr_enable);

int DrvIsp_DNREngineSoftwareResetFor1stFrame(ISP_DRV_HANDLE handle, unsigned int dnr_engine, MS_BOOL dnr_enable);

int DrvIsp_DNREngineEnable(ISP_DRV_HANDLE handle, unsigned int dnr_engine, MS_BOOL dnr_enable);

int DrvIsp_DNREngineInit(ISP_DRV_HANDLE handle, unsigned int dnr_engine, IspDNRAttr_t *DnrAttr);

int DrvIsp_DNREngineDeInit(ISP_DRV_HANDLE handle, unsigned int dnr_engine);

int DrvIsp_DNRReadIQNoiseEst(ISP_DRV_HANDLE handle, unsigned int dnr_engine, short unsigned int *pdnr_iq_noise_est);

MS_BOOL DrvIsp_RotEngineIsEnable(IspRotationType_e eRotDirection);

int DrvIsp_ROTEngineInit(ISP_DRV_HANDLE handle, IspROTAttr_t *RotAttr);

int DrvIsp_ROTEngineDeInit(ISP_DRV_HANDLE handle);

unsigned int DrvIsp_MotionCalBufSize(unsigned int u32InWidth, unsigned int u32InHeight);

int DrvIsp_MotionEngineInit(ISP_DRV_HANDLE handle, IspMotionAttr_t *pMotionAttr);

int DrvIsp_MotionEngineDeInit(ISP_DRV_HANDLE handle);

MS_BOOL DrvIsp_NE_IsSupported(void);

unsigned int DrvIsp_NE_CalBufSize(unsigned int u32InWidth, unsigned int u32InHeight);

int DrvIsp_NE_EngineInit(ISP_DRV_HANDLE handle, IspROTAttr_t *RotAttr, IspMotionAttr_t *pMotionAttr);

int DrvIsp_NE_EngineDeInit(ISP_DRV_HANDLE handle);

int DrvIsp_HDRReadDynamicAlign(ISP_DRV_HANDLE handle, unsigned int dnr_engine, short unsigned int *pdnr_iq_dynamic_est);

void DrvIsp_WDRSetWdrMloadBuffer(ISP_DRV_HANDLE handle, unsigned int u32Buffer);

void DrvIsp_WDRSetWdrLocalSizeEX(ISP_DRV_HANDLE handle, short unsigned int u16Width, short unsigned int u16Height, unsigned char u8BoxNum, unsigned char u8BoxToWinRatio);

int DrvIsp_WDRMultipleFrameEnable(ISP_DRV_HANDLE handle, MS_BOOL bEnable);

void DrvIsp_SaveDebugValue(ISP_DRV_HANDLE handle, short unsigned int value);

unsigned int DrvIsp_GetYuvPipeId(void);

unsigned int DrvIsp_Vif_GetHdrChOffset(void);

unsigned int DrvIsp_Vif_GetInputMask(ISP_DRV_HANDLE handle);

unsigned int DrvIsp_Vif_InputMask(ISP_DRV_HANDLE handle, unsigned int ch, unsigned int OnOff);

unsigned int DrvIsp_SetIspInputMask(ISP_DRV_HANDLE handle, unsigned int ch, unsigned int OnOff);

int DrvIspEnableHwRegShadow(ISP_DRV_HANDLE handle, unsigned int channel, MS_BOOL enable);

int DrvIsp_HDREnable(ISP_DRV_HANDLE handle, MS_BOOL enable);

int DrvIsp_AWB_StatsEnable(ISP_DRV_HANDLE handle, MS_BOOL enable);

int DrvIsp_AWB_GetStatsEnable(ISP_DRV_HANDLE handle, MS_BOOL *penable);

int DrvIsp_AWB_GetSourceSelect(ISP_DRV_HANDLE handle, ISP_AWB_SOURCE_SELECT *peSource);

int DrvIsp_AWB_StatisticConfigHDR(ISP_DRV_HANDLE handle, IspInOutAttr_t *ptIspInOutAttr, ISP_AWB_SOURCE_SELECT eAwbSrcSel);

int DrvIsp_Init_Cfg_CameraOpen(ISP_DRV_HANDLE handle, short unsigned int u16Width, short unsigned int u16Height, unsigned char u8RotationEnable);

int DrvIsp_ShowIspInfo(ISP_DRV_HANDLE handle, char *sBuf, unsigned int nStrLen);

unsigned int DrvIsp_GetDbgInputLineCnt(ISP_DRV_HANDLE handle);

int DrvIsp_EnableIrq(ISP_DRV_HANDLE handle, IspIrqMode_e eMode, unsigned int u32Enable);

int DrvIsp_CheckIrq(ISP_DRV_HANDLE handle, IspIrqMode_e eMode, IspIrqStatus_e *eStatus);

int DrvIsp_GetIrqNum(void);

void DrvIsp_SetClockRate(unsigned int u32Clk);

unsigned int DrvIsp_GetDefaultClock(unsigned int *pu32DefClkIdx);

unsigned int DrvIsp_GetSupportClockNum(void);

unsigned int DrvIsp_GetSensorFrameCount(void);

int DrvIsp_IrqRotProcFramePeriod(ISP_DRV_HANDLE handle);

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

#endif
