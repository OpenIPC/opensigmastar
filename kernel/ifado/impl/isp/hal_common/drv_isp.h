#ifndef _IMPL_ISP_HAL_COMMON_DRV_ISP_H_
#define _IMPL_ISP_HAL_COMMON_DRV_ISP_H_

#include "../../common/hal_common/mhal_common.h"
#include "cam_os_wrapper.h"
#include "drv_isp_shadow.h"
#include "drv_ms_isp_general.h"
#include "ifado/hal_isp.h"
#include "ifado/hal_isp_shadow.h"
#include <linux/types.h>

typedef void *DRV_ISP_HANDLE;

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
    E_ISP_CB_TYPE_ISP_WDMA6_DONE = 11,
    E_ISP_CB_TYPE_MAX = 12,
} DrvIspCbType_e;

DRV_ISP_HANDLE DRV_ISP_Open(u32 nDevId);

void DRV_ISP_Close(u32 nDevId, DRV_ISP_HANDLE handle);

int DRV_ISP_Reset(u32 nDevId);

DRV_ISP_HANDLE DRV_ISP_GetHandle(u32 nDevId);

void DRV_ISP_ClrCmdqIrq(DRV_ISP_HANDLE handle, u32 u32Event);

void DRV_ISP_MaskCmdqIrq(DRV_ISP_HANDLE handle, u32 u32Event, MS_BOOL bEn);

void DRV_ISP_ForceCmdqIrq(DRV_ISP_HANDLE handle, u32 u32Event, MS_BOOL bEn);

void DRV_ISP_PollCmdqIrq(DRV_ISP_HANDLE handle, u32 u32Event, u32 u32PollTime);

int DRV_ISP_PowerOn(u32 nDevId, DRV_ISP_HANDLE handle, u8 FrameModeEn);

int DRV_ISP_PowerOff(u32 nDevId, DRV_ISP_HANDLE handle, u8 FrameModeEn);

int DRV_ISP_InitHw(DRV_ISP_HANDLE handle);

int DRV_ISP_ApplyShadow(DRV_ISP_HANDLE handle, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, ISP_SHAD_ENUM BlkInd);

int DRV_ISP_ApplyDGain(DRV_ISP_HANDLE handle, IqWbgCfg_t *pWbg, u32 u32gain_p0, u32 u32gain_p0_ex, u32 u32gain_p1, u32 u32gain_post, u32 nGainGroup);

int DRV_ISP_ApplyAwbGain(DRV_ISP_HANDLE handle, IqWbgCfg_t *wbg, u32 nGainGroup);

int DrvIspApplyHdrRatio(DRV_ISP_HANDLE handle, u32 u32HdrRatio);

int DRV_ISP_RegisterCallback(DRV_ISP_HANDLE handle, DrvIspCbType_e eID, DrvIspCallback fpCB, void *pData);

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

int DRV_ISP_IsHwPost3dnr(void);

u32 DRV_ISP_3dnrGetRefBufSize(IspDnrAttr_t *ptDnrAttr);

u32 DRV_ISP_3dnrGetHistBufSize(IspDnrAttr_t *ptDnrAttr);

int DRV_ISP_GetHwStatisticsBufferSize(void);

int DRV_ISP_AssignHwStatisticsBuffer(DRV_ISP_HANDLE handle, ss_miu_addr_t nMiuAddr, void *pVirt, u32 nSize);

int DRV_ISP_AwbSwitchHwStatsForHdrPipe(DRV_ISP_HANDLE handle, u8 bLongFrame);

int DRV_ISP_GetAllStatsRefBufFromLayout(DRV_ISP_HANDLE handle, IspAllStats_t *pInfo);

int DRV_ISP_AssignAllStatsRefBuf(DRV_ISP_HANDLE handle, void *pVirt, IspAllStats_t *pInfo);

int DRV_ISP_DMA_RawStorePipeConfig(DRV_ISP_HANDLE handle, unsigned int nChannel, IspWdmaCfg_t *ptWdmaCfg);

int DRV_ISP_DMA_RawStorePipeDisable(DRV_ISP_HANDLE handle, unsigned int nChannel);

int DRV_ISP_DMA_RawStorePipeEnable(DRV_ISP_HANDLE handle, unsigned int nChannel);

int DRV_ISP_DMA_RawFetchPipeConfig(DRV_ISP_HANDLE handle, unsigned int nChannel, IspRdmaCfg_t *ptRdmaCfg);

int DRV_ISP_DMA_RawFetchPipeDisable(DRV_ISP_HANDLE handle, unsigned int nChannel);

int DRV_ISP_DMA_RawFetchPipeEnable(DRV_ISP_HANDLE handle, unsigned int nChannel);

int DRV_ISP_DMA_RawStorePipeUpdateAddr(DRV_ISP_HANDLE handle, unsigned int channel, ss_miu_addr_t raw_addr);

int DRV_ISP_DMA_RawFetchPipeUpdateAddr(DRV_ISP_HANDLE handle, unsigned int channel, ss_miu_addr_t raw_addr);

int DRV_ISP_DMA_RawFetchPipeTrigger(DRV_ISP_HANDLE handle, unsigned int nChannel);

int DRV_ISP_DMA_DmaRingBufferEnable(DRV_ISP_HANDLE handle, unsigned int nChannel, MS_BOOL bEn);

int DRV_ISP_DMA_DmaSetRingBufferSize(DRV_ISP_HANDLE handle, unsigned int nChannel, unsigned int nSize);

int DRV_ISP_DMA_DmaFetchRingBufferEnable(DRV_ISP_HANDLE handle, unsigned int nChannel, MS_BOOL bEn);

int DRV_ISP_DMA_DmaFetchSetRingBufferSize(DRV_ISP_HANDLE handle, unsigned int nChannel, unsigned int nSize);

int DRV_ISP_DMA_DmaFbcEnable(DRV_ISP_HANDLE handle, unsigned int nChannel, MS_BOOL bEn);

int DRV_ISP_DMA_DmaFbdEnable(DRV_ISP_HANDLE handle, unsigned int nChannel, MS_BOOL bEn);

int DRV_ISP_DMA_DmaWdmaFifoConfig(DRV_ISP_HANDLE handle, MS_BOOL bHdrRtMode);

int DRV_ISP_DMA_DmaFbdFrameWidth(DRV_ISP_HANDLE handle, unsigned int nChannel, unsigned int width);

int DRV_ISP_DMA_RawFetchPitchAddrConfig(DRV_ISP_HANDLE handle, u32 nChannel, u32 nWidth, u32 nHeight, u32 eIspDataPrecision, ss_miu_addr_t nMiuAddr, u32 nIsCompressed, u32 nRingHeight, u32 nPitch, u32 nStartX);

int DRV_ISP_DMA_DmaDoubleBuffEnable(DRV_ISP_HANDLE handle, unsigned int nChannel, MS_BOOL bEn);

int DRV_ISP_3aStatisticConfig(DRV_ISP_HANDLE handle, IspInOutAttr_t *ptIspInOutAttr);

int DRV_ISP_3aStatisticDisable(DRV_ISP_HANDLE handle);

int DRV_ISP_GetHistoWins(DRV_ISP_HANDLE handle, ISP_HISTO_WIN *pHistoWin, int idx);

int DRV_ISP_SetAfSource(DRV_ISP_HANDLE handle, u8 *source);

int DrvIspSetHistoSource(DRV_ISP_HANDLE handle, u8 *source);

int DRV_ISP_DMA_RdmaMiuSel(DRV_ISP_HANDLE handle, unsigned int nChannel, u16 u16RdmaMiuSel);

int DRV_ISP_DMA_RdmaUpdateBaseAddrEx(DRV_ISP_HANDLE handle, unsigned int nChannel, ss_miu_addr_t nAddr, u16 u16FrameIdx);

int DRV_ISP_DMA_RdmaSetFrameIndexMode(DRV_ISP_HANDLE handle, unsigned int nChannel, u16 u16FrameIdxMode);

int DRV_ISP_DMA_WdmaMiuSel(DRV_ISP_HANDLE handle, unsigned int nChannel, u16 u16WdmaMiuSel);

int DRV_ISP_DMA_WdmaUpdateBaseAddrEx(DRV_ISP_HANDLE handle, unsigned int nChannel, ss_miu_addr_t nAddr, u16 u16FrameIdx);

int DRV_ISP_DMA_WdmaSetFrameIndexMode(DRV_ISP_HANDLE handle, unsigned int nChannel, u16 u16FrameIdxMode);

int DRV_ISP_DMA_IsExtWdma420(void);

int DRV_ISP_DMA_IsSegExtDma(void);

int DRV_ISP_DMA_ExtWdmaActConfig(DRV_ISP_HANDLE handle, ISP_EXT_WDMA_ATTR tIspExtWdmaAttr);

int DRV_ISP_DMA_ExtWdmaActDisable(DRV_ISP_HANDLE handle, WDMA_PATH eExtWdmaPath, MS_BOOL bForceRiuEn);

int DRV_ISP_DMA_SegExtRdmaConfig(DRV_ISP_HANDLE handle, EXTRDMA_PATH eNode, IspRdmaCfg_t *ptRdmaCfg);

int DRV_ISP_DMA_SegExtRdmaRawFetchBaseAddr(DRV_ISP_HANDLE handle, EXTRDMA_PATH eNode, ss_miu_addr_t raw_addr);

int DRV_ISP_3dnrManualSwingRounderEnable(DRV_ISP_HANDLE handle, MS_BOOL bEn);

int DRV_ISP_3dnrAutoSwingRounderEnable(DRV_ISP_HANDLE handle, MS_BOOL bEn);

u32 DRV_ISP_TnrGetBufSize(IspDnrAttr_t *ptDnrAttr);

int DRV_ISP_TnrEngineInit(DRV_ISP_HANDLE handle, IspMotionAttr_t *pMotionAttr, Isp3dnrCompressLevel_e eDnrCompressLevel, MS_BOOL bIsFrameMode, MS_BOOL b1stInit);

int DRV_ISP_TnrEngineDeInit(DRV_ISP_HANDLE handle);

int DRV_ISP_TnrEngineEnable(DRV_ISP_HANDLE handle, MS_BOOL bEn);

int DRV_ISP_TnrEngineUpdate(DRV_ISP_HANDLE handle, Isp3dnrCompressLevel_e eDnrCompressLevel, u32 u32FrameCount);

int DRV_ISP_TnrRingChnSwitch(DRV_ISP_HANDLE handle, u32 nChnId);

int DRV_ISP_TnrRingChnRingUpdate(DRV_ISP_HANDLE handle, IspMotionAttr_t *pMotionAttr, Isp3dnrCompressLevel_e eDnrCompressLevel);

int DRV_ISP_TnrRingChnRingUpdateFromHw(DRV_ISP_HANDLE handle, IspMotionAttr_t *pMotionAttr, Isp3dnrCompressLevel_e eDnrCompressLevel);

int DRV_ISP_DnrEngineClockEnable(DRV_ISP_HANDLE handle, u32 dnr_engine, MS_BOOL dnr_enable);

int DRV_ISP_DnrEngineTrigger1stFrame(DRV_ISP_HANDLE handle, u32 dnr_engine, MS_BOOL dnr_enable);

int DRV_ISP_DnrEngineEnable(DRV_ISP_HANDLE handle, u32 dnr_engine, MS_BOOL dnr_enable);

int DRV_ISP_DnrEngineInit(DRV_ISP_HANDLE handle, u32 dnr_engine, IspDnrAttr_t *DnrAttr);

int DRV_ISP_DnrEngineDeInit(DRV_ISP_HANDLE handle, u32 dnr_engine);

int DRV_ISP_RotEngineDeInit(DRV_ISP_HANDLE handle);

int DRV_ISP_RotEngineInitEx(u32 nDevId, DRV_ISP_HANDLE handle, IspRotAttr_t *ptRotAttr, IspRotParam_t *ptIspRotParam_t);

u32 DRV_ISP_RotCalBufSize(IspRotParam_t *ptIspRotParam_t, u16 u16IsRealTimeMode, u16 u16IsCalClockCost);

void DRV_ISP_RotReleaseBufSize(IspRotParam_t *ptIspRotParam_t);

int DRV_ISP_NeEngineDeInit(DRV_ISP_HANDLE handle);

u32 DRV_ISP_WdrGetBigBufSize(void);

u32 DRV_ISP_WdrGetSmallBufSize(void);

void DRV_ISP_WdrSetBigBaseAddr(DRV_ISP_HANDLE handle, ss_miu_addr_t u32Buffer);

void DRV_ISP_WdrSetSmallBaseAddr(DRV_ISP_HANDLE handle, ss_miu_addr_t u32Buffer);

void DRV_ISP_WdrSetLocalSizeEX(DRV_ISP_HANDLE handle, u16 u16Width, u16 u16Height, u8 u8BoxNum, u8 u8BoxToWinRatio);

int DRV_ISP_WdrTrigger1stFrame(DRV_ISP_HANDLE handle);

unsigned int DRV_ISP_VifGetHdrChOffset(void);

unsigned int DRV_ISP_VifGetInputMask(DRV_ISP_HANDLE handle);

u32 DRV_ISP_VifSetInputMask(DRV_ISP_HANDLE handle, u32 ch, u32 OnOff);

u32 DRV_ISP_GetIspInputMask(DRV_ISP_HANDLE handle, u32 ch);

u32 DRV_ISP_SetIspInputMask(DRV_ISP_HANDLE handle, u32 ch, u32 OnOff, u32 u32ShadowEn, u32 uDisableTimeOut);

int DRV_ISP_WdrClkEnable(DRV_ISP_HANDLE handle, u32 OnOff);

int DRV_ISP_EnableHwRegShadow(DRV_ISP_HANDLE handle, unsigned int channel, MS_BOOL enable);

int DRV_ISP_HdrEngineEnable(DRV_ISP_HANDLE handle, MS_BOOL enable);

int DRV_ISP_AwbStatisticConfigHdr(DRV_ISP_HANDLE handle, IspInOutAttr_t *ptIspInOutAttr, ISP_AWB_SOURCE_SELECT_e eAwbSrcSel);

int DRV_ISP_HistoSwitchHwStatsForHdrPipe(DRV_ISP_HANDLE handle, u8 bLongFrame, int idx);

int DRV_ISP_HistoStatisticConfigHdr(DRV_ISP_HANDLE handle, IspInOutAttr_t *ptIspInOutAttr, ISP_HISTO_SOURCE_SELECT_e eHistoSrcSel, int idx);

int DRV_ISP_MODULE_GetIrqNum(u32 nDevId);

int DRV_ISP_ISR_Isr(u32 nDevId, void *pParam, IspIrqMode_e eMode, IspIrqStatus_e *eStatus);

void DRV_ISP_RdmaGetMiuReqParam(u32 nWidth, u32 nHeight, u8 *pMiuReqThrd, u8 *pMiuReqMax);

void DRV_ISP_WdmaGetMiuReqParam(u16 nNode, u16 nIsRingMode, u16 nIsAutoMode, u8 *pMiuReqThrd, u8 *pMiuReqMax);

int DRV_ISP_InsideLdcInit(DRV_ISP_HANDLE handle, IspInsideLdcInfo_t *info);

int DRV_ISP_InsideLdcDeinit(DRV_ISP_HANDLE handle, IspInsideLdcInfo_t *info);

int DRV_ISP_InsideLdcConfig(DRV_ISP_HANDLE handle, IspInsideLdcInfo_t *info);

int DRV_ISP_InsideLdcSetEn(DRV_ISP_HANDLE handle, IspInsideLdcInfo_t *info, MS_BOOL bEn);

int DRV_ISP_DatagenConfig(DRV_ISP_HANDLE handle, MS_BOOL bIsFrameMode, u32 u32Width, u32 u32Height, MS_BOOL bIsSnrYuvIn, MS_BOOL bEnable, u32 u32DataOrder);

int DRV_ISP_ModulePrepare(DRV_ISP_HANDLE handle, IspPipeModule_e eIspModuleId, void *pData);

int DRV_ISP_ModuleConfirm(DRV_ISP_HANDLE handle, IspPipeModule_e eIspModuleId, void *pData);

int DRV_ISP_ModuleDown(DRV_ISP_HANDLE handle, IspPipeModule_e eIspModuleId, void *pData);

MS_S32 DRV_ISP_PROXY_IpReset(MS_U32 u32DevId, MS_U32 u32Flag);

int DRV_ISP_MODULE_IspDriverInit(void);

void DRV_ISP_MODULE_IspDriverExit(void);

int DRV_ISP_Resume(u32 nDevId);
int DRV_ISP_Suspend(u32 nDevId);
void DRV_ISP_WdrSetMloadBuffer(DRV_ISP_HANDLE handle, ss_miu_addr_t u32Buffer);
int DRV_ISP_WdrMultipleFrameEnable(DRV_ISP_HANDLE handle, MS_BOOL bEnable);

#endif
