#ifndef _CHIP_COMMON_ISP_DRV_PUB_DRV_ISP_H_
#define _CHIP_COMMON_ISP_DRV_PUB_DRV_ISP_H_

#include "../../../common/hal_isp_cmdq_if.h"
#include "../../../common/mhal_common.h"
#include "../../common/drv_ms_isp_general.h"
#include "../../hal/mercury6/pub/hal_isp.h"
#include "../../hal/mercury6/pub/hal_isp_af.h"
#include "../../hal/mercury6/pub/hal_isp_shadow.h"
#include "cam_os_wrapper.h"
#include "drv_isp_shadow.h"

typedef void *ISP_DRV_HANDLE;

ISP_DRV_HANDLE DrvIsp_Open(void);

void DrvIsp_Close(ISP_DRV_HANDLE handle);

int DrvIsp_Resume(void);

int DrvIsp_Suspend(void);

void DrvIsp_IspMaskIntAll(ISP_DRV_HANDLE handle);

IspCmdqIf_t *DrvIsp_ChangeCmdqIF(ISP_DRV_HANDLE handle, IspCmdqIf_t *pNew);

void DrvIsp_ClrCmdqIrq(ISP_DRV_HANDLE handle, u32 u32Event);

void DrvIsp_MaskCmdqIrq(ISP_DRV_HANDLE handle, u32 u32Event, MS_BOOL bEn);

void DrvIsp_ForceCmdqIrq(ISP_DRV_HANDLE handle, u32 u32Event, MS_BOOL bEn);

void DrvIsp_PollCmdqIrq(ISP_DRV_HANDLE handle, u32 u32Event, u32 u32PollTime);

u32 DrvIsp_GetCmdqBuffSizePerFrame(void);

int DrvIsp_GetIspCmdqTrigBusId(ISP_DRV_HANDLE handle, IspCmdqIrqEvent_e eIrqEvent);

int DrvIsp_PowerOn(ISP_DRV_HANDLE handle, u8 FrameModeEn);

int DrvIsp_PowerOff(ISP_DRV_HANDLE handle, u8 FrameModeEn);

int DrvIsp_PowerOffYuvPipe(ISP_DRV_HANDLE handle);

int DrvIsp_ResetIp(ISP_DRV_HANDLE handle, u32 nResetIpFlag);

int DrvIsp_InOutModeConfig(ISP_DRV_HANDLE handle, IspInOutAttr_t *ptIspInOutAttr);

void DrvIsp_ConfigAckTie1(ISP_DRV_HANDLE handle, MS_BOOL bEn);

int DrvIsp_ApplyShadow(ISP_DRV_HANDLE handle, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, ISP_SHAD_ENUM BlkInd);

int DrvIsp_ApplySimpleBayerShadow(ISP_DRV_HANDLE handle, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, ISP_SHAD_ENUM BlkInd);

int DrvIsp_ApplyDGain(ISP_DRV_HANDLE handle, IQ_WBG_CFG *wbg, u32 u32gain_p0_pre, u32 u32gain_p0, u32 u32gain_p1, u32 u32gain_post);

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
    eISP_CB_TYPE_MAX = 7,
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
    void *pHisto0_Short_Frame;
    void *pRGBIR;
    void *pNE;
} IspAllStats_t;

int DrvIsp_IsHwPost3DNR(void);

u32 DrvIsp_3DNR_CalRefBufSize(IspDNRAttr_t *ptDnrAttr);

u32 DrvIsp_3DNR_CalHistBufSize(IspDNRAttr_t *ptDnrAttr);

int DrvIsp_HWBufferAllocSize(void);

int DrvIsp_HWBufferAssign(ISP_DRV_HANDLE handle, u32 nMiuAddr, u32 nVirt, u32 nSize, u8 bCacheable);

int DrvIsp_AWB_SwitchHwBuffForHdrPipe(ISP_DRV_HANDLE handle, u8 bLongFrame);

int DrvIsp_Histo_SwitchHwBuffForHdrPipe(ISP_DRV_HANDLE handle, u8 bLongFrame, int idx);

int DrvIsp_GetStatisBufInfo(ISP_DRV_HANDLE handle, IspAllStats_t *pInfo);

int DrvIsp_BufferPtrAssign(ISP_DRV_HANDLE handle, u32 nVirt, IspAllStats_t *pInfo);

int DrvIsp_CopyStatisBufInfo(ISP_DRV_HANDLE handle, IspAllStats_t *pInfo);

int DrvIsp_RawStorePipeConfig(ISP_DRV_HANDLE handle, unsigned int nChannel, IspWdmaCfg_t *ptWdmaCfg);

int DrvIsp_RawStorePipeDisable(ISP_DRV_HANDLE handle, unsigned int nChannel);

int DrvIsp_RawFetchPipeConfig(ISP_DRV_HANDLE handle, unsigned int nChannel, IspRdmaCfg_t *ptRdmaCfg);

int DrvIsp_RawFetchPipeDisable(ISP_DRV_HANDLE handle, unsigned int nChannel);

int DrvIsp_RawStorePipeUpdateAddr(ISP_DRV_HANDLE handle, unsigned int channel, unsigned int raw_addr);

int DrvIsp_RawFetchPipeUpdateAddr(ISP_DRV_HANDLE handle, unsigned int channel, unsigned int raw_addr);

int DrvIsp_RawFetchPipeTrigger(ISP_DRV_HANDLE handle, unsigned int nChannel);

int DrvIsp_SetRdmaFenceID(ISP_DRV_HANDLE handle, IspDmaId_e eIspDmaId, u16 nFenceID);

u16 DrvIsp_GetRdmaFenceID(ISP_DRV_HANDLE handle, IspDmaId_e eIspDmaId);

int DrvIsp_SetDebugFenceID(ISP_DRV_HANDLE handle, u16 id, u16 nFenceID);

u16 DrvIsp_GetDebugFenceID(ISP_DRV_HANDLE handle, u16 id);

int DrvIsp_DMA_RingBufferEnable(ISP_DRV_HANDLE handle, unsigned int nChannel, MS_BOOL bEn);

int DrvIsp_DMA_RingBufferSetSize(ISP_DRV_HANDLE handle, unsigned int nChannel, unsigned int nSize);

int DrvIsp_DMA_CompressEnable(ISP_DRV_HANDLE handle, MS_BOOL bEn);

int DrvIsp_DMA_FbcEnable(ISP_DRV_HANDLE handle, unsigned int nChannel, MS_BOOL bEn);

int DrvIsp_DMA_FbdEnable(ISP_DRV_HANDLE handle, unsigned int nChannel, MS_BOOL bEn);

int DrvIsp_DMA_WdmaFifoConfig(ISP_DRV_HANDLE handle, MS_BOOL bHdrRtMode);

int DrvIsp_DMA_FbdFrameWidth(ISP_DRV_HANDLE handle, unsigned int nChannel, unsigned int width);

int DrvIsp_RawStorePitchAddrConfig(ISP_DRV_HANDLE handle, unsigned int nChannel, unsigned int nIsHeadTail, unsigned int nWidth, unsigned int nHeight, unsigned int eIspDataPrecision, unsigned int nMiuAddr, unsigned int nIsCompressed, unsigned int nIsRing);

int DrvIsp_RawFetchPitchAddrConfig(ISP_DRV_HANDLE handle, u32 nChannel, u32 nWidth, u32 nHeight, u32 eIspDataPrecision, u32 nMiuAddr, u32 nIsCompressed, u32 nIsRing, u32 nPitch, u32 nStartX);

int DrvIsp_DMA_DoubleBuffEnable(ISP_DRV_HANDLE handle, unsigned int nChannel, MS_BOOL bEn);

int DrvIsp_3A_StatisticConfig(ISP_DRV_HANDLE handle, IspInOutAttr_t *ptIspInOutAttr);

int DrvIsp_3A_StatisticDisable(ISP_DRV_HANDLE handle);

int DrvIsp_SetAeWin(ISP_DRV_HANDLE handle, ISP_AE_WIN *pAeWin, const RECT_t *pCropRect, const RECT_t *pCropMax);

int DrvIsp_SetAwbWin(ISP_DRV_HANDLE handle, ISP_AWB_WIN *pAwbWin, const RECT_t *pCropRect, const RECT_t *pCropMax);

int DrvIsp_SetHistoWins(ISP_DRV_HANDLE handle, ISP_HISTO_WIN *pHistoWin, int idx);

int DrvIsp_GetHistoWins(ISP_DRV_HANDLE handle, ISP_HISTO_WIN *pHistoWin, int idx);

int DrvIsp_SetAfROIMode(ISP_DRV_HANDLE handle, ISP_AF_ROI_MODE mode, u32 vertical_block_number);

int DrvIsp_SetAfYParam(ISP_DRV_HANDLE handle, u8 r, u8 g, u8 b);

int DrvIsp_SetAfSource(ISP_DRV_HANDLE handle, u8 *source);

int DrvIsp_SetAfWin(ISP_DRV_HANDLE handle, const ISP_AF_WIN *pAfWin, int idx, u32 nWidth, u32 nHeight);

int DrvIsp_SetAfFilterAttr(ISP_DRV_HANDLE handle, const ISP_AF_FILTER_ATTR *paf_filter_attr);

int DrvIsp_SetAfFilterSq(ISP_DRV_HANDLE handle, const ISP_AF_FILTERSQ *paf_filtersq);

int DrvIsp_SetAfPreFilter(ISP_DRV_HANDLE handle, const ISP_AF_PRE_FILTER *pData);

int DrvIsp_SetAfYMap(ISP_DRV_HANDLE handle, const ISP_AF_YMAP *pData);

int DrvIsp_SetAfLdg(ISP_DRV_HANDLE handle, const ISP_AF_LDG *pData);

int DrvIsp_RdmaMiuSel(ISP_DRV_HANDLE handle, unsigned int nChannel, u16 u16RdmaMiuSel);

int DrvIsp_RdmaUpdateBaseAddrEx(ISP_DRV_HANDLE handle, unsigned int nChannel, unsigned int nAddr, u16 u16FrameIdx);

int DrvIsp_RdmaSetFrameIndexMode(ISP_DRV_HANDLE handle, unsigned int nChannel, u16 u16FrameIdxMode);

int DrvIsp_WdmaMiuSel(ISP_DRV_HANDLE handle, unsigned int nChannel, u16 u16WdmaMiuSel);

int DrvIsp_WdmaUpdateBaseAddrEx(ISP_DRV_HANDLE handle, unsigned int nChannel, unsigned int nAddr, u16 u16FrameIdx);

int DrvIsp_WdmaSetFrameIndexMode(ISP_DRV_HANDLE handle, unsigned int nChannel, u16 u16FrameIdxMode);

int DrvIsp_IsExtWdma420(void);

int DrvIsp_IsExtWdma2(void);

int DrvIsp_ExtWdmaActConfig(ISP_DRV_HANDLE handle, ISP_EXT_WDMA_ATTR tIspExtWdmaAttr);

int DrvIsp_ExtWdmaActDisable(ISP_DRV_HANDLE handle, WDMA_PATH eExtWdmaPath, MS_BOOL bForceRiuEn);

MS_BOOL DrvIsp_IsExtWdmaActEnable(ISP_DRV_HANDLE handle);

int DrvIsp_StatisticsMloadMiuSel(ISP_DRV_HANDLE handle, u16 statistics_mload_miu_sel);

int DrvIsp_Statistics1MiuSel(ISP_DRV_HANDLE handle, u16 statistics1_miu_sel);

int DrvIsp_3DNR_PV_Enable(ISP_DRV_HANDLE handle);

int DrvIsp_IMI_Enable(ISP_DRV_HANDLE handle, MS_BOOL bIMI_En, u32 nMiuAddr);

int DrvIsp_IMI_ReservedSize(void);

int DrvIsp_IMI_GetWidthLimit(void);

int DrvIsp_DNREngineParallelMode(ISP_DRV_HANDLE handle, MS_BOOL enable);

int DrvIsp_DNREngineClockEnable(ISP_DRV_HANDLE handle, u32 dnr_engine, MS_BOOL dnr_enable);

int DrvIsp_DNREngineSoftwareResetFor1stFrame(ISP_DRV_HANDLE handle, u32 dnr_engine, MS_BOOL dnr_enable);

int DrvIsp_DNREngineEnable(ISP_DRV_HANDLE handle, u32 dnr_engine, MS_BOOL dnr_enable);

int DrvIsp_DNREngineInit(ISP_DRV_HANDLE handle, u32 dnr_engine, IspDNRAttr_t *DnrAttr);

int DrvIsp_DNREngineDeInit(ISP_DRV_HANDLE handle, u32 dnr_engine);

int DrvIsp_DNRReadIQNoiseEst(ISP_DRV_HANDLE handle, u32 dnr_engine, u16 *pdnr_iq_noise_est, u16 *pSrcNE);

MS_BOOL DrvIsp_RotEngineIsEnable(IspRotationType_e eRotDirection);

int DrvIsp_ROTEngineInit(ISP_DRV_HANDLE handle, IspROTAttr_t *RotAttr);

int DrvIsp_ROTEngineDeInit(ISP_DRV_HANDLE handle);

u32 DrvIsp_MotionCalBufSize(u32 u32InWidth, u32 u32InHeight);

u8 DrvIsp_MotionRdmaGetMiuReqNum(void);

int DrvIsp_MotionEngineInit(ISP_DRV_HANDLE handle, IspMotionAttr_t *pMotionAttr);

int DrvIsp_MotionEngineDeInit(ISP_DRV_HANDLE handle);

int DrvIsp_NE_EngineInit(ISP_DRV_HANDLE handle, IspROTAttr_t *RotAttr, IspMotionAttr_t *pMotionAttr);

int DrvIsp_NE_EngineDeInit(ISP_DRV_HANDLE handle);

int DrvIsp_HDRReadDynamicAlign(ISP_DRV_HANDLE handle, u32 dnr_engine, u16 *pdnr_iq_dynamic_est);

void DrvIsp_WDRSetWdrMloadBuffer(ISP_DRV_HANDLE handle, u32 u32Buffer);

void DrvIsp_WDRSetWdrLocalSizeEX(ISP_DRV_HANDLE handle, u16 u16Width, u16 u16Height, u8 u8BoxNum, u8 u8BoxToWinRatio);

int DrvIsp_WDRMultipleFrameEnable(ISP_DRV_HANDLE handle, MS_BOOL bEnable);

void DrvIsp_SaveDebugValue(ISP_DRV_HANDLE handle, u16 value);

unsigned int DrvIsp_GetYuvPipeId(void);

unsigned int DrvIsp_Vif_GetHdrChOffset(void);

unsigned int DrvIsp_Vif_GetInputMask(ISP_DRV_HANDLE handle);

u32 DrvIsp_Vif_InputMask(ISP_DRV_HANDLE handle, u32 ch, u32 OnOff);

u32 DrvIsp_SetIspInputMask(ISP_DRV_HANDLE handle, u32 ch, u32 OnOff, MS_BOOL bShadow);

int DrvIsp_SetWdrClk(ISP_DRV_HANDLE handle, u32 OnOff);

int DrvIspEnableHwRegShadow(ISP_DRV_HANDLE handle, unsigned int channel, MS_BOOL enable);

int DrvIsp_HDREnable(ISP_DRV_HANDLE handle, MS_BOOL enable);

int DrvIsp_AWB_StatsEnable(ISP_DRV_HANDLE handle, MS_BOOL enable);

int DrvIsp_AWB_GetStatsEnable(ISP_DRV_HANDLE handle, MS_BOOL *penable);

int DrvIsp_AWB_GetSourceSelect(ISP_DRV_HANDLE handle, ISP_AWB_SOURCE_SELECT *peSource);

int DrvIsp_AWB_StatisticConfigHDR(ISP_DRV_HANDLE handle, IspInOutAttr_t *ptIspInOutAttr, ISP_AWB_SOURCE_SELECT eAwbSrcSel);

int DrvIsp_Histo_StatsEnable(ISP_DRV_HANDLE handle, MS_BOOL enable, int idx);

int DrvIsp_Histo_GetStatsEnable(ISP_DRV_HANDLE handle, MS_BOOL *penable, int idx);

int DrvIsp_Histo_GetSourceSelect(ISP_DRV_HANDLE handle, ISP_HISTO_SOURCE_SELECT *peSource, int idx);

int DrvIsp_Histo_StatisticConfigHDR(ISP_DRV_HANDLE handle, IspInOutAttr_t *ptIspInOutAttr, ISP_HISTO_SOURCE_SELECT eHistoSrcSel, int idx);

int DrvIsp_Init_Cfg_CameraOpen(ISP_DRV_HANDLE handle, u16 u16Width, u16 u16Height, u8 u8RotationEnable);

int DrvIsp_ShowIspInfo(ISP_DRV_HANDLE handle, char *sBuf, u32 nStrLen);

int DrvIsp_EnableIrq(ISP_DRV_HANDLE handle, IspIrqMode_e eMode, u32 u32Enable);

int DrvIsp_CheckIrq(ISP_DRV_HANDLE handle, IspIrqMode_e eMode, IspIrqStatus_e *eStatus);

int DrvIsp_GetIrqNum(void);

void DrvIsp_SetClockRate(u32 u32Clk);

u32 DrvIsp_GetDefaultClock(u32 *pu32DefClkIdx);

u32 DrvIsp_GetSupportClockNum(void);

u32 DrvIsp_GetSensorFrameCount(void);

unsigned int DrvIsp_GetIrqsCnt(unsigned int nId);

u32 DrvIsp_GetFrameDoneIrqsCnt(u32 nCh);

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

#endif
