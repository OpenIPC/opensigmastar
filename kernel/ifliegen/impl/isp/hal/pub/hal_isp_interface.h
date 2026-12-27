#ifndef _HAL_ISP_INTERFACE_H_
#define _HAL_ISP_INTERFACE_H_

typedef struct ISP_CmdqIf_t ISP_CmdqIf_t;

#include "cam_os_wrapper.h"
#include "drv_isp_3a.h"
#include "drv_isp_ai.h"
#include "drv_isp_datatype.h"
#include "drv_isp_dma.h"
#include "drv_isp_ip.h"
#include "drv_isp_mload.h"
#include "hal_isp_datatype.h"
#include "hal_isp_ip.h"
#include "hal_isp_iq.h"
#include "isp_sys_common.h"
#include "isp_sys_datatype.h"
#include "mhal_common.h"
#include "mi_ipu_datatype_aiisp.h"
#include "mi_isp_hw_dep_datatype.h"

int HAL_ISP_DbgSetSkipFuncCfg(u32 dev, int chn, u32 flag);

bool HAL_ISP_DbgGetSkipFuncCfg(u32 dev, u32 chn, u32 flag);

void HAL_ISP_InitHw(HAL_ISP_HANDLE hnd);

int HAL_ISP_ModuleInit(u32 dev, HAL_ISP_HANDLE *hnd);

int HAL_ISP_ModuleDeinit(u32 dev, HAL_ISP_HANDLE hnd);

int HAL_ISP_IrqShowInts(HAL_ISP_HANDLE hnd, char *pBuf, u32 len);

int HAL_ISP_IrqInit(HAL_ISP_HANDLE hnd);

int HAL_ISP_IrqDeinit(HAL_ISP_HANDLE hnd);

int HAL_ISP_IrqSetEnable(HAL_ISP_HANDLE hnd, bool enable);

int HAL_ISP_Isr(HAL_ISP_HANDLE hnd, ISP_IrqMode_e mode, long unsigned int *pIsrParamWq, u64 *pIsrResultWq, ISP_IrqStatus_e *pStatus);

u32 HAL_ISP_ClkGetDefaultValue(u32 dev, u32 *pClkRateId);

u32 HAL_ISP_ClkGetAutoDscRate(u32 ispClkRate);

int HAL_ISP_MloadGetShadIdMax(void);

const ISP_MloadTableItemInfo_t *HAL_ISP_MloadGetTableItemInfo(int id);

int HAL_ISP_MloadApply(HAL_ISP_HANDLE hnd, ISP_MloadMemCfg_t *pMloadMemCfg, int startId, int endId, int chn);

bool HAL_ISP_IsModuleAfterRot(ISP_PipeModule_e module);

bool HAL_ISP_IsRealTimeMode(ISP_InputMode_e mode);

void HAL_ISP_RotCalBufSizeAndParam(bool realtimeMode, ISP_RotData_t *pRotData);

u32 HAL_ISP_HdrCalBufSize(ISP_DataPrecision_e precision, u32 width, u32 height, bool fbcdMode);

void HAL_ISP_DnrCalBufSize(ISP_DnrData_t *pDnrData);

u32 HAL_ISP_UdmaCalWidthPixel(ISP_PipeModule_e module, u32 width, ISP_DataPrecision_e precision, ISP_CompressMode_e compressMode);

u32 HAL_ISP_UdmaCalPitch(ISP_PipeModule_e module, u32 width, ISP_DataPrecision_e precision, ISP_CompressMode_e compressMode);

ISP_DmaPackMode_e HAL_ISP_UdmaCalBitMode(ISP_PipeModule_e module, ISP_DataPrecision_e precision, ISP_CompressMode_e compressMode);

u32 HAL_ISP_UdmaConvertTriggerMode(ISP_DmaTriggerMode_e mode);

u32 HAL_ISP_UdmaConvertCrcMode(ISP_CrcMode_e mode);

u32 HAL_ISP_UdmaConvertPackMode(ISP_DmaPackMode_e mode);

ISP_YuvMode_e HAL_ISP_GetYuvMode(ISP_PixelFormat_e format);

int HAL_ISP_SetInputDataFormat(HAL_ISP_HANDLE hnd, u32 pipe, ISP_InputDataFormatCtrl_t *pFormat);

int HAL_ISP_SetInputResolution(HAL_ISP_HANDLE hnd, u32 pipe, u16 w, u16 h);

int HAL_ISP_SetOutputLineCountInt(HAL_ISP_HANDLE hnd, u32 pipe, u32 line);

void HAL_ISP_InputMask(HAL_ISP_HANDLE hnd, int pipe, bool OnOff);

void HAL_ISP_InputMaskRegShadow(HAL_ISP_HANDLE hnd, int pipe, bool OnOff);

int HAL_ISP_IspEnable(HAL_ISP_HANDLE hnd, int pipe, bool enable);

int HAL_ISP_IspPipeSwReset(HAL_ISP_HANDLE hnd, int pipe);

int HAL_ISP_IspIfSwReset(HAL_ISP_HANDLE hnd, int pipe);

int HAL_ISP_IspIpSwReset(HAL_ISP_HANDLE hnd, int ip);

int HAL_ISP_SetAcktieMask(HAL_ISP_HANDLE hnd, u32 id, u32 mask);

int HAL_ISP_SetIspOutportEnable(HAL_ISP_HANDLE hnd, u32 id, u32 mask);

void HAL_ISP_SetDefaultClk(HAL_ISP_HANDLE hnd, bool enable);

int HAL_ISP_SetModuleClk(HAL_ISP_HANDLE hnd, int moduleId, int id, bool enable);

int HAL_ISP_SetModuleMcgGate(HAL_ISP_HANDLE hnd, int moduleId, int id, bool enable);

bool HAL_ISP_IsPipeRunning(HAL_ISP_HANDLE hnd);

void HAL_ISP_ShowDebugLog(HAL_ISP_HANDLE hnd);

int HAL_ISP_AfifoMask(HAL_ISP_HANDLE hnd, int afifoId, bool mask);
int HAL_ISP_FifoFullReset(HAL_ISP_HANDLE hnd, int afifoId, ISP_ChnData_t *pChnData);

int HAL_ISP_DatagenConfig(HAL_ISP_HANDLE hnd, ISP_ChnData_t *pChnData);

int HAL_ISP_SetFbcdSwing(HAL_ISP_HANDLE hnd, int swing);

int HAL_ISP_RdmaGetNum(void);

bool HAL_ISP_RdmaGetGroupChn(u32 id, u32 *pGrp, u32 *pChn);

int HAL_ISP_RdmaBasicConfig(HAL_ISP_HANDLE hnd, u32 grp, u32 chn, ISP_UdmaBasicAttr_t *pAttr);

int HAL_ISP_RdmaAdvanceConfig(HAL_ISP_HANDLE hnd, u32 grp, u32 chn, ISP_UdmaAdvanceAttr_t *pAttr);

int HAL_ISP_RdmaRingModeConfig(HAL_ISP_HANDLE hnd, u32 grp, u32 chn, ISP_UdmaRingModeAttr_t *pAttr);

int HAL_ISP_RdmaFbcdConfig(HAL_ISP_HANDLE hnd, u32 grp, u32 chn, ISP_UdmaFbcdAttr_t *pAttr);

int HAL_ISP_RdmaReset(HAL_ISP_HANDLE hnd, u32 grp, u32 chn, ISP_UdmaResetAttr_t *pAttr);

void HAL_ISP_RdmaSwTrigger(HAL_ISP_HANDLE hnd, u32 grp, u32 chn);

int HAL_ISP_RdmaEnable(HAL_ISP_HANDLE hnd, u32 grp, u32 chn, bool enable);

int HAL_ISP_RdmaBypassDeCompress(HAL_ISP_HANDLE hnd, u32 grp, u32 chn, bool enable);

int HAL_ISP_SetPipeAutoTriggerSelect(HAL_ISP_HANDLE hnd, int pipe, u8 mode);

int HAL_ISP_SetRawFetchMode(HAL_ISP_HANDLE hnd, int pipe, u32 mode);

int HAL_ISP_RdmaGetRewindPipeId(void);

bool HAL_ISP_WdmaGetGroupChn(u32 id, u32 *pGrp, u32 *pChn);

int HAL_ISP_WdmaBasicConfig(HAL_ISP_HANDLE hnd, u32 grp, u32 chn, ISP_UdmaBasicAttr_t *pAttr);

int HAL_ISP_WdmaAdvanceConfig(HAL_ISP_HANDLE hnd, u32 grp, u32 chn, ISP_UdmaAdvanceAttr_t *pAttr);

int HAL_ISP_WdmaRingModeConfig(HAL_ISP_HANDLE hnd, u32 grp, u32 chn, ISP_UdmaRingModeAttr_t *pAttr);

int HAL_ISP_WdmaFbcdConfig(HAL_ISP_HANDLE hnd, u32 grp, u32 chn, ISP_UdmaFbcdAttr_t *pAttr);

int HAL_ISP_WdmaReset(HAL_ISP_HANDLE hnd, u32 grp, u32 chn, ISP_UdmaResetAttr_t *pAttr);

void HAL_ISP_WdmaSwTrigger(HAL_ISP_HANDLE hnd, u32 grp, u32 chn);

int HAL_ISP_WdmaEnable(HAL_ISP_HANDLE hnd, u32 grp, u32 chn, bool enable);

u8 HAL_ISP_WdmaCalSensorFormat(ISP_DataPrecision_e precision, ISP_CompressMode_e compressMode, bool rgbir);

int HAL_ISP_SetRawStoreMode(HAL_ISP_HANDLE hnd, int pipe, u32 mode);

int HAL_ISP_Dma420CalPitch(ISP_Dma420Attr_t *pAttr, u32 *pPitch);

int HAL_ISP_Dma420CalChnHeight(ISP_Dma420Attr_t *pAttr, u32 *pHeight);

int HAL_ISP_Dma420CheckAlign(ISP_Dma420Attr_t *pAttr);

void HAL_ISP_Dma420SwTrigger(HAL_ISP_HANDLE hnd, u32 node, u32 chnNum);

void HAL_ISP_Dma420Enable(HAL_ISP_HANDLE hnd, u32 node, bool enable, bool forceRiuMode, u32 chnNum);

int HAL_ISP_Dma420BasicConfig(HAL_ISP_HANDLE hnd, u32 node, ISP_UdmaBasicAttr_t *pAttrArray, u32 chnNum);

int HAL_ISP_Dma420AdvanceConfig(HAL_ISP_HANDLE hnd, u32 node, ISP_UdmaAdvanceAttr_t *pAttrArray, u32 chnNum);

int HAL_ISP_Dma420SetModeConfig(HAL_ISP_HANDLE hnd, u32 node, ISP_Dma420Attr_t *pAttr);

int HAL_ISP_Dma420CropConfig(HAL_ISP_HANDLE hnd, u32 node, bool enable, u32 x, u32 y, u32 w, u32 h);

int HAL_ISP_Dma420RingModeConfig(HAL_ISP_HANDLE hnd, u32 node, ISP_UdmaRingModeAttr_t *pAttrArray, u32 chnNum);

int HAL_ISP_Dma420LowLatencyConfig(HAL_ISP_HANDLE hnd, u32 node, u32 frameIndex, bool enable);

void HAL_ISP_CmdqIrqClear(HAL_ISP_HANDLE hnd, u32 event);

void HAL_ISP_CmdqIrqMask(HAL_ISP_HANDLE hnd, u32 event, bool enable);

void HAL_ISP_CmdqIrqForceTrigger(HAL_ISP_HANDLE hnd, u32 event, bool enable);

void HAL_ISP_CmdqIrqPoll(HAL_ISP_HANDLE hnd, u32 event, u32 pollTimeUs);

int HAL_ISP_CmdqGetTriggerBusId(HAL_ISP_HANDLE hnd, u32 event);

u32 HAL_ISP_CmdqGetWaitEvents(HAL_ISP_HANDLE hnd);

int HAL_ISP_CmdqGetBufferSizePerFrame(u32 *buf, u32 num);

ISP_CmdqIf_t *HAL_ISP_CmdqChangeInterface(HAL_ISP_HANDLE hnd, ISP_CmdqIf_t *pNewIf);

u16 HAL_ISP_GetDebugFenceId(HAL_ISP_HANDLE hnd, u16 id);

u16 HAL_ISP_SetDebugFenceId(HAL_ISP_HANDLE hnd, u16 id, u16 fenceId);

void HAL_ISP_PollingDebugFenceId(HAL_ISP_HANDLE hnd, u16 id, u16 fenceId, u32 timeoutUs);

u16 HAL_ISP_GetDebugFenceIdMask(HAL_ISP_HANDLE hnd, u16 id, u16 mask);

u16 HAL_ISP_SetDebugFenceIdMask(HAL_ISP_HANDLE hnd, u16 id, u16 fenceId, u16 mask);

u16 HAL_ISP_GetRunMode(HAL_ISP_HANDLE hnd, u16 chn);

u16 HAL_ISP_SetRunMode(HAL_ISP_HANDLE hnd, u16 chn, u16 mode);

int HAL_ISP_BayeriirDepth(u32 dnrLevel);

bool HAL_ISP_BayeriirIsMode(u32 dnrLevel);

int HAL_ISP_BayeriirEngineEnable(HAL_ISP_HANDLE hnd, u32 engine, bool enable);

int HAL_ISP_DnrSetCtrlParam(HAL_ISP_HANDLE hnd, u32 engine, ISP_DnrData_t *pDnrData);

int HAL_ISP_DnrRingModeConfig(HAL_ISP_HANDLE hnd, ISP_DnrData_t *pDnrData, ISP_TnrRingRecord_t *pRingRecord);

int HAL_ISP_DnrInjectBuf(ISP_ChnData_t *pChnData);

int HAL_ISP_DnrDmaConfig(HAL_ISP_HANDLE hnd, u32 engine, ISP_DnrData_t *pDnrData);

int HAL_ISP_DnrEngineEnable(HAL_ISP_HANDLE hnd, u32 engine, bool enable);

int HAL_ISP_Dnr1stFrameConfig(HAL_ISP_HANDLE hnd, u32 engine, ISP_DnrData_t *pDnrData);

int HAL_ISP_Dnr1stFrameConfigEx(HAL_ISP_HANDLE hnd, u32 engine, ISP_DnrData_t *pDnrData);

int HAL_ISP_DscConfigMode(HAL_ISP_HANDLE hnd, u32 level);

int HAL_ISP_DscConfigSwing(HAL_ISP_HANDLE hnd, u32 level, u64 frameCount);

int HAL_ISP_DscConfigPPS(HAL_ISP_HANDLE hnd, u32 engine, u32 level, u32 width, u32 height);

bool HAL_ISP_TnrIsEnable(HAL_ISP_HANDLE hnd, u32 level);

int HAL_ISP_TnrDmaConfig(HAL_ISP_HANDLE hnd, ISP_DnrData_t *pDnrData);

int HAL_ISP_TnrRingModeConfig(HAL_ISP_HANDLE hnd, ISP_DnrData_t *pDnrData, ISP_TnrRingRecord_t *pRingRecord);

int HAL_ISP_TnrRing1stFrameConfig(HAL_ISP_HANDLE hnd, ISP_DnrData_t *pDnrData, ISP_TnrRingRecord_t *pRingRecord);

int HAL_ISP_TnrEngineConfig(HAL_ISP_HANDLE hnd, ISP_DnrData_t *pDnrData);

int HAL_ISP_TnrEngineEnable(HAL_ISP_HANDLE hnd, bool enable);

u16 HAL_ISP_TnrWdmaHeightGet(HAL_ISP_HANDLE hnd);

int HAL_ISP_RotDmaConfig(HAL_ISP_HANDLE hnd, ISP_RotData_t *pRotData);

int HAL_ISP_RotAdvanceConfig(HAL_ISP_HANDLE hnd, ISP_RotData_t *pRotData);

int HAL_ISP_RotSetDirection(HAL_ISP_HANDLE hnd, ISP_RotType_e type);

u32 HAL_ISP_StaGetMemLayoutSize(HAL_ISP_HANDLE hnd);

u32 HAL_ISP_StaGetMemItemSize(HAL_ISP_HANDLE hnd, int type);

u32 HAL_ISP_StaGetMemItemOffset(HAL_ISP_HANDLE hnd, int type);

int HAL_ISP_StaGetHdrCurrentIdx(const ISP_SwapBufIndex_t *pSwapBufIndex, const ISP_HdrData_t *pHdrData);

void HAL_ISP_StaAssignBufAddr(HAL_ISP_HANDLE hnd, ss_miu_addr_t miuAddr, u32 size, const ISP_ChnData_t *pChnData);

int HAL_ISP_StaSetSourceSelect(HAL_ISP_HANDLE hnd, int type, ISP_Cus3aData_t *pCus3aData);

int HAL_ISP_StaGetWindowSizeBySource(HAL_ISP_HANDLE hnd, ISP_ChnData_t *pChnData);

void HAL_ISP_StaGetDefaultSource(ISP_ChnData_t *pChnData);

bool HAL_ISP_GetSharedStaPosition(const ISP_ChnData_t *pChnData, ISP_SharedStaModule_e sharedModule);

bool HAL_ISP_StaSourceInBe(ISP_ChnData_t *pChnData);

int HAL_ISP_StaPollingDone(HAL_ISP_HANDLE hnd, ISP_ChnData_t *pChnData, bool inBe);

bool HAL_ISP_AESourceInIsp(u8 aeSrc);

bool HAL_ISP_AFSourceInIsp(u8 afSrc);

int HAL_ISP_StaRewindPathConfig(HAL_ISP_HANDLE hnd, ISP_Cus3aData_t *pData);

int HAL_ISP_AeStaEnable(HAL_ISP_HANDLE hnd, bool enable);

int HAL_ISP_AeGetWinBlockNum(HAL_ISP_HANDLE hnd, u32 type, u32 *pBlkNumX, u32 *pBlkNumY);

int HAL_ISP_AeSetWin(HAL_ISP_HANDLE hnd, ISP_Cus3aAeWin_t *pAeWin, const ISP_WindowRect_t *pRect, const ISP_WindowRect_t *pRectMax);

int HAL_ISP_HistoStaEnable(HAL_ISP_HANDLE hnd, int id, bool enable);

int HAL_ISP_HistoSetAttr(HAL_ISP_HANDLE hnd, ISP_Cus3aHistoWin_t *pWin, ISP_WindowRect_t *pRect);

int HAL_ISP_HistoSetWin(HAL_ISP_HANDLE hnd, int id, ISP_Cus3aHistoWin_t *pWin);

int HAL_ISP_AwbStaEnable(HAL_ISP_HANDLE hnd, bool enable);

int HAL_ISP_AwbSetWin(HAL_ISP_HANDLE hnd, ISP_Cus3aAwbWin_t *pWin, const ISP_WindowRect_t *pRect, const ISP_WindowRect_t *pRectMax);

int HAL_ISP_AfStaEnable(HAL_ISP_HANDLE hnd, bool enable);

int HAL_ISP_AfSetFilter(HAL_ISP_HANDLE hnd, CusAFFilter_t *pAttr);

int HAL_ISP_AfSetFilterSq(HAL_ISP_HANDLE hnd, CusAFFilterSq_t *pAttr);

int HAL_ISP_AfSetBnr(HAL_ISP_HANDLE hnd, CusAFBNR_t *pAttr);

int HAL_ISP_AfSetYParam(HAL_ISP_HANDLE hnd, CusAFYParam_t *pAttr);

int HAL_ISP_AfSetPreFilter(HAL_ISP_HANDLE hnd, CusAFPreFilter_t *pAttr);

int HAL_ISP_AfSetFirFilter(HAL_ISP_HANDLE hnd, CusAFFirFilter_t *pAttr);

int HAL_ISP_AfSetYMap(HAL_ISP_HANDLE hnd, CusAFYMap_t *pAttr, u8 afSrc);

int HAL_ISP_AfSetLdg(HAL_ISP_HANDLE hnd, CusAFLdg_t *pAttr);

int HAL_ISP_AfSetPeakMode(HAL_ISP_HANDLE hnd, CusAFPeakMode_t *pAttr);

int HAL_ISP_AfSetGMode(HAL_ISP_HANDLE hnd, CusAFGMode_t *pAttr);

int HAL_ISP_AfSetWin(HAL_ISP_HANDLE hnd, ISP_Cus3aAfWin_t *pWin, ISP_WindowRect_t *pRect, u8 afSrc, u8 gMode, u32 bnRatio);

u32 HAL_ISP_RgbirGetPipeId(void);

int HAL_ISP_RgbirSetPathEnable(HAL_ISP_HANDLE hnd, bool enable);

int HAL_ISP_RgbirSetWin(HAL_ISP_HANDLE hnd, ISP_RgbirWin_t *pWin);

int HAL_ISP_RgbirStaEnable(HAL_ISP_HANDLE hnd, bool enable);

int HAL_ISP_InsideLdcSetEn(HAL_ISP_HANDLE hnd, bool enable);

int HAL_ISP_InsideLdcGetInfoSize(HAL_ISP_HANDLE hnd, u32 *pSize);

int HAL_ISP_InsideLdcSetSize(HAL_ISP_HANDLE hnd, ISP_InsideLdcInfo_t IspLdcInfo);

int HAL_ISP_InsideLdcSetParam(HAL_ISP_HANDLE hnd, ISP_InsideLdcParam_t param);

int HAL_ISP_InsideLdcSetCrop(HAL_ISP_HANDLE hnd, ISP_InsideLdcInfo_t IspLdcInfo);

int HAL_ISP_HdrGetDmaPipeId(u8 *pWdmaPieId, u8 *pRdmaPieId, u8 count);

int HAL_ISP_HdrSetEnable(HAL_ISP_HANDLE hnd, bool enable);

int HAL_ISP_HdrOnlyLongEnable(HAL_ISP_HANDLE hnd, bool enable);

int HAL_ISP_HdrSetFusionMode(HAL_ISP_HANDLE hnd, ISP_HDRFusionType_e fusion, u32 exposureMask);

int HAL_ISP_HdrSetLineCountY(HAL_ISP_HANDLE hnd, u32 line);

int HAL_ISP_HdrGetVifChnIdx(ISP_HdrData_t *pHdrData, u8 *pVifChnId, u8 count);

int HAL_ISP_WdrConfigBufLayout(ss_miu_addr_t miuAddr, ISP_WdrBufferLayout_t *pLayout);

int HAL_ISP_WdrSetEnable(HAL_ISP_HANDLE hnd, bool enable);

int HAL_ISP_WdrSetCtrlReg(HAL_ISP_HANDLE hnd, ISP_WdrData_t *pWdrData, bool firstFrame);

int HAL_ISP_WdrTrig1stFrame(HAL_ISP_HANDLE hnd);

int HAL_ISP_WdrTrig1stFrameEx(HAL_ISP_HANDLE hnd, u32 chn);

int HAL_ISP_WdrBufProfile(ISP_WdrData_t *pWdrData, ISP_SwapBufIndex_t swapIdx, ISP_WdrDmaAddr_t *pDmaAddr, ISP_AiTensorAddr_t *pTensorAddr);

int HAL_ISP_WdrDmaConfig(HAL_ISP_HANDLE hnd, ISP_WdrData_t *pWdrData, const ISP_WdrDmaAddr_t *pDmaAddr, HalIspRegShadowPerFrame_t *pIspShdPerFrame);

int HAL_ISP_WdrDmaEnable(HAL_ISP_HANDLE hnd, const ISP_WdrDmaAddr_t *pDmaAddr, bool enable);

u32 HAL_ISP_WdrGetBufferSize(ISP_WdrData_t *pWdrData);

u32 HAL_ISP_WdrGetChangingMode(u32 preMode, u32 targetMode);

u32 HAL_ISP_AiBnrBufGetSize(ISP_ChnData_t *pChnData, ISP_AiBnrData_t *pData);

int HAL_ISP_AiBnrBufConfigInfo(ISP_AiBnrData_t *pData, ISP_LocalBufInfo_t *pBufInfo);

int HAL_ISP_AiBnrBufProfile(ISP_ChnData_t *pChnData, ISP_AiTensorAddr_t *pTensorAddr);

int HAL_ISP_AiBnrBufStatusUpdate(ISP_AiBnrData_t *pData);

int HAL_ISP_AiBnrDmaConfig(HAL_ISP_HANDLE hnd, ISP_AiBnrData_t *pData);

int HAL_ISP_AiBnrEngineInit(HAL_ISP_HANDLE hnd, ISP_AiBnrData_t *pData);

int HAL_ISP_AiBnrMarkFrame(HAL_ISP_HANDLE hnd, ISP_MarkFrame_e mark);

int HAL_ISP_AiBnrSetDmaEnable(HAL_ISP_HANDLE hnd, ISP_AiBnrData_t *pData, bool enable);

int HAL_ISP_AiBnrSetEngineEnable(HAL_ISP_HANDLE hnd, bool enable);

int HAL_ISP_AiBnrSetBypassIpu(HAL_ISP_HANDLE hnd, bool enable);

ISP_BayerId_e HAL_ISP_AiBnrGetCorrectBayerFormat(ISP_RotType_e rotType);

int HAL_ISP_AiBnrSetPregain(HAL_ISP_HANDLE hnd, s32 pregain);

int HAL_ISP_AiBnrSetPostgain(HAL_ISP_HANDLE hnd, s32 postgain);

int HAL_ISP_AiBnrSetOb1(HAL_ISP_HANDLE hnd, s32 ob);

int HAL_ISP_AiBnrSetOb2(HAL_ISP_HANDLE hnd, s32 ob);

int HAL_ISP_AiBnrSetOb3(HAL_ISP_HANDLE hnd, s32 ob);

int HAL_ISP_FusionRotDmaConfig(HAL_ISP_HANDLE hnd, ISP_RotData_t *pRotData);

int HAL_ISP_FusionRotAdvanceConfig(HAL_ISP_HANDLE hnd, ISP_RotData_t *pRotData);

int HAL_ISP_FusionRotSetDirection(HAL_ISP_HANDLE hnd, ISP_RotType_e type);

int HAL_ISP_AiBnrRingBufConfigInfo(ISP_AiBnrData_t *pData);

int HAL_ISP_AiBnrRingBufProfile(ISP_ChnData_t *pChnData, ISP_AiBnrData_t *pData, ISP_AiTensorAddr_t *pTensorAddr);

int HAL_ISP_AiBnrRingFillParam(ISP_ChnData_t *pChnData, MI_IPU_AiIspRingParam_t *pRingParam, u32 frameIdx);

bool HAL_ISP_AiBnrRingCheckDnrLevel(ISP_AiBnrData_t *pData, u32 dnrLevel);

int HAL_ISP_AiBnrRingGetGlobalAddr(ISP_AiBnrData_t *pData);

int HAL_ISP_AiBnrRingPutGlobalAddr(ISP_AiBnrData_t *pData);

int HAL_ISP_AiBnrRingFeStatusUpdate(ISP_AiBnrData_t *pData);

int HAL_ISP_AiBnrRingIpuStatusUpdate(ISP_AiBnrData_t *pData);

int HAL_ISP_AiBnrRingBaseConfig(HAL_ISP_HANDLE hnd, bool ring);

int HAL_ISP_AiBnrRingFeSetMiscDone(HAL_ISP_HANDLE hnd, bool enable);

int HAL_ISP_AiBnrRingFeToBeProtocolConfig(HAL_ISP_HANDLE hnd, ISP_AiBnrData_t *pData, bool ring);

int HAL_ISP_AiBnrRingFeProtocolConfig(HAL_ISP_HANDLE hnd, ISP_AiBnrData_t *pData, bool ring);

int HAL_ISP_AiBnrRingFeDmaConfig(HAL_ISP_HANDLE hnd, ISP_AiBnrData_t *pData);

int HAL_ISP_AiBnrRingFeSetDmaEnable(HAL_ISP_HANDLE hnd, ISP_AiBnrData_t *pData, bool enable);

int HAL_ISP_AiBnrRingHdrMapDown(HAL_ISP_HANDLE hnd, ISP_AiBnrData_t *pData, bool enable);

int HAL_ISP_AiBnrRingIpuProtocolConfig(HAL_ISP_HANDLE hnd, ISP_AiBnrData_t *pData, bool ring);

int HAL_ISP_AiBnrRingGetBeBackBlockStatus(HAL_ISP_HANDLE hnd, int type);

int HAL_ISP_AiBnrRingBeBasicConfig(HAL_ISP_HANDLE hnd, ISP_AiBnrData_t *pData, bool ring);

int HAL_ISP_AiBnrRingBeBackBlockConfig(HAL_ISP_HANDLE hnd, ISP_AiBnrData_t *pData, bool enbale);

int HAL_ISP_AiBnrRingBeProtocolConfig(HAL_ISP_HANDLE hnd, ISP_AiBnrData_t *pData, bool ring);

int HAL_ISP_AiBnrRingFeTrigger(HAL_ISP_HANDLE hnd);

int HAL_ISP_AiBnrRingBeTrigger(HAL_ISP_HANDLE hnd);

int HAL_ISP_AiBnrRingBeDmaConfig(HAL_ISP_HANDLE hnd, ISP_AiBnrData_t *pData, bool bypass);

int HAL_ISP_AiBnrRingBeSetDmaEnable(HAL_ISP_HANDLE hnd, ISP_AiBnrData_t *pData, bool enable, bool bypass);

int HAL_ISP_AiBnrRingBeTogClr(HAL_ISP_HANDLE hnd, u32 param);

void HAL_ISP_IqInitCfg(HAL_ISP_HANDLE hnd);

void HAL_ISP_IqBypass(HAL_ISP_HANDLE hnd);

void HAL_ISP_SetObcDGain(HAL_ISP_HANDLE hnd, MS_BOOL bEn, int dgain);

void HAL_ISP_IqSetDgainP0(HAL_ISP_HANDLE hnd, u32 gainPreP0, u32 gainP0);

void HAL_ISP_IqSetDgainP1(HAL_ISP_HANDLE hnd, u32 gainP1);

void HAL_ISP_IqSetDgainPost(HAL_ISP_HANDLE hnd, u32 gainPost);

void HAL_ISP_IqSetWbgCfg(HAL_ISP_HANDLE hnd, IqWbgCfg_t *wbg);

void HAL_ISP_IqApplyDecomp(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame);

void HAL_ISP_ApplyDecompP1(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame);

void HAL_ISP_Apply3dnr(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame);

void HAL_ISP_Apply3dnrNe(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame);

void HAL_ISP_ApplyFpn(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame);

void HAL_ISP_ApplyFpnP1(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame);

void HAL_ISP_ApplyObc(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame);

void HAL_ISP_ApplyObcb(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame);

void HAL_ISP_ApplyObcP1(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame);

void HAL_ISP_ApplyObcP2(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame);

void HAL_ISP_ApplyGamma16to16Isp(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame);

void HAL_ISP_ApplyGammaC2CP1(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame);

void HAL_ISP_ApplyLsc(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame);

void HAL_ISP_ApplyLscP1(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame);

void HAL_ISP_ApplyAlsc(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, u32 sid);

void HAL_ISP_ApplyAlscP1(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame);

void HAL_ISP_ApplyHdr(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame);

void HAL_ISP_ApplyDpc(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame);

void HAL_ISP_ApplyGe(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame);

void HAL_ISP_ApplyAntict(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame);

void HAL_ISP_ApplyRgbir(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame);

void HAL_ISP_ApplyWdrLoc(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame);

void HAL_ISP_ApplyWdrTbl(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame);

void HAL_ISP_ApplySpikeNr(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame);

void HAL_ISP_ApplySdc(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame);

void HAL_ISP_ApplyDm(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame);

void HAL_ISP_ApplyCcm(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame);

void HAL_ISP_ApplyHsv(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame);

void HAL_ISP_ApplyGammaC2A(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame);

void HAL_ISP_ApplyR2Y(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame);

void HAL_ISP_ApplyXnr(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame);

void HAL_ISP_ApplyYee(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame);

void HAL_ISP_ApplyYee1(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame);

void HAL_ISP_ApplySiir(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame);

void HAL_ISP_ApplyPfc(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame);

void HAL_ISP_ApplyLce(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame);

void HAL_ISP_ApplyDlc(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame);

void HAL_ISP_ApplyUvc(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame);

void HAL_ISP_ApplyIxc(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame);

void HAL_ISP_ApplyFcc(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame);

void HAL_ISP_ApplyAck(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame);

void HAL_ISP_ApplyAdjUV(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame);

void HAL_ISP_ApplyMxnr(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame);

void HAL_ISP_ApplyYuvGamma(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame);

void HAL_ISP_ApplyYcuvm10(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame);

void HAL_ISP_ApplyColorTrans(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame);

void HAL_ISP_ApplyGamma16to12(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame);

void HAL_ISP_ApplyGamma12to16(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame);

void HAL_ISP_ApplyBnr(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame);

void HAL_ISP_ApplyGnr(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame);

void HAL_ISP_ApplyUvm(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame);

void HAL_ISP_ApplyDs(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame);

void HAL_ISP_ApplyYcct(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame);

void HAL_ISP_ApplyDefog(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame);

void HAL_ISP_ApplyLog(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame);

void HAL_ISP_ApplyAiBnr(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame);

void HAL_ISP_ApplyOgo(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame);

void HAL_ISP_ApplyDobc0(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame);

void HAL_ISP_ApplyDobc1(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame);

void HAL_ISP_ApplyAlscStaPipe(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame);

void HAL_ISP_ApplyLscStaPipe(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame);

void HAL_ISP_ApplyObcStaPipe(HAL_ISP_HANDLE hnd, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame);

bool HAL_ISP_GetWdrEnStatus(ISP_IqData_t *pIqData, u32 actIdx);

void HAL_ISP_ReadIqNoiseEst(HAL_ISP_HANDLE hnd, MS_U16 *dummy0);

bool HAL_ISP_CheckChipCapability(u32 width, u32 height);

#endif
