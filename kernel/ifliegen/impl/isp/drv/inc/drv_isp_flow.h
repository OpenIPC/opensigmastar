#ifndef _DRV_ISP_FLOW_H_
#define _DRV_ISP_FLOW_H_

typedef struct MHAL_CMDQ_CmdqInterface_s MHAL_CMDQ_CmdqInterface_t;
typedef struct mi_vif_InternalMetaData_s mi_vif_InternalMetaData_t;

#include "cam_os_wrapper.h"
#include "drv_isp_cmdq.h"
#include "drv_isp_datatype.h"
#include "drv_isp_dma.h"
#include "drv_isp_isr.h"
#include "drv_isp_util.h"
#include "hal_vif_ai_datatype.h"
#include "isp_sys_common.h"
#include "isp_sys_datatype.h"
#include "mi_common_datatype.h"
#include "mi_isp_hw_dep_datatype.h"
#include "mi_sys_datatype.h"
#include <asm-generic/int-ll64.h>

char *DRV_ISP_ModuleGetIspRoot(u32 dev);

int DRV_ISP_ModuleSetIspRoot(u32 dev, const char *pIspRoot);

bool DRV_ISP_CanSwitchToLegacy(u32 dev, u32 chn);

int DRV_ISP_GetRunMode(u32 dev, u32 chn);

int DRV_ISP_FullConfig(ISP_ChnData_t *pChnData, ISP_RunState_e runState);

int DRV_ISP_AllocLocalBuffer(u32 dev, ISP_MemAllocator_t *pMemAlloc, char *pName, ISP_LocalBufInfo_t *pBufInfo);

int DRV_ISP_FreeLocalBuffer(u32 dev, ISP_MemAllocator_t *pMemAlloc, ISP_LocalBufInfo_t *pBufInfo);

bool DRV_ISP_IsRealTimeMode(ISP_InputMode_e mode);

bool DRV_ISP_IsRealRot(ISP_RotType_e type);

bool DRV_ISP_IsHdrSingleChn(u32 exposureMask);

int DRV_ISP_GetHdrInputPipeCount(const ISP_HdrData_t *pHdrData);

int DRV_ISP_GetColorSpaceAndYuvOrder(ISP_PixelFormat_e format, ISP_ColorSpace_e *pColor, ISP_BayerId_e *pBayerId, ISP_YuvOrder_e *pOrder);

bool DRV_ISP_IsYuvType(ISP_PixelFormat_e format);

bool DRV_ISP_IsRgbirType(ISP_PixelFormat_e format);

int DRV_ISP_SetModuleClk(u32 dev, int moduleId, int chn, bool enable);

int DRV_ISP_SetModuleMcgGate(u32 dev, int moduleId, int chn, bool enable);

int DRV_ISP_DmaFetchConfig(u32 dev, ISP_DmaFetchNode_e node, u32 id, ISP_UdmaAttr_t *pAttr);

int DRV_ISP_DmaFetchDisable(u32 dev, ISP_DmaFetchNode_e node, u32 id);

int DRV_ISP_DmaStoreConfig(u32 dev, ISP_DmaStoreNode_e node, u32 id, ISP_UdmaAttr_t *pAttr);

int DRV_ISP_DmaStoreDisable(u32 dev, ISP_DmaStoreNode_e node, u32 id);

int DRV_ISP_Dma420StoreConfig(u32 dev, ISP_DmaStoreNode_e node, u32 id, ISP_OutConfig_t *pOutCfg, ISP_ChnData_t *pChnData);

int DRV_ISP_DmaRgbirStoreConfig(u32 dev, ISP_DmaStoreNode_e node, u32 id, ISP_OutConfig_t *pOutCfg, ISP_ChnData_t *pChnData);

void DRV_ISP_SetAcktie(u32 dev, u32 pipe, u32 mask);

void DRV_ISP_SetFbcdSwing(ISP_ChnData_t *pChnData);

int DRV_ISP_RunModeInit(ISP_ChnData_t *pChnData);

int DRV_ISP_HdrPipeConfig(ISP_ChnData_t *pChnData);

int DRV_ISP_HdrDeInit(ISP_ChnData_t *pChnData);

int DRV_ISP_HdrInit(ISP_ChnData_t *pChnData);

int DRV_ISP_HdrModeChange(ISP_ChnData_t *pChnData);

int DRV_ISP_DnrInit(ISP_ChnData_t *pChnData);

int DRV_ISP_DnrDeInit(ISP_ChnData_t *pChnData);

int DRV_ISP_DnrUpdate(ISP_ChnData_t *pChnData);

int DRV_ISP_RotInit(ISP_ChnData_t *pChnData);

int DRV_ISP_RotDeInit(ISP_ChnData_t *pChnData);

int DRV_ISP_LdcConfig(u32 dev, u32 chn, ISP_LdcAttr_t stParam);

int DRV_ISP_LdcInit(ISP_ChnData_t *pChnData);

int DRV_ISP_LdcDeInit(ISP_ChnData_t *pChnData);

int DRV_ISP_Y2bInit(ISP_ChnData_t *pChnData);

int DRV_ISP_Y2bDeInit(ISP_ChnData_t *pChnData);

int DRV_ISP_WdrInit(ISP_ChnData_t *pChnData, u32 actIdx);

int DRV_ISP_WdrConfig(ISP_ChnData_t *pChnData, u32 actIdx);

int DRV_ISP_WdrDeInit(ISP_ChnData_t *pChnData);

int DRV_ISP_WdrModeChange(ISP_ChnData_t *pChnData);

int DRV_ISP_CmdqInit(u32 dev);

int DRV_ISP_CmdqDeInit(u32 dev);

int DRV_ISP_CmdqKickOffBuffer(u32 dev);

int DRV_ISP_CmdqGetService(u32 dev);

int DRV_ISP_CmdqPutService(u32 dev);

int DRV_ISP_CmdqSwitchMode(u32 dev, ISP_CmdqMode_e mode, MHAL_CMDQ_CmdqInterface_t *pNewCmdqHnd);

int DRV_ISP_CmdqRestoreMode(u32 dev);

void DRV_ISP_CmdqAddWaitEvent(u32 dev, ISP_CmdqIrqEvent_e event, bool clearStatus, bool realtimeMode);

void DRV_ISP_CmdqDelay(u32 dev, int timeoutNs);

void DRV_ISP_CmdqClearStatus(u32 dev);

int DRV_ISP_FrameCtxtRingBufPush(ISP_RING_BUF_HND hnd, void *pData);

int DRV_ISP_FrameCtxtRingBufPop(ISP_RING_BUF_HND hnd, void *pData);

ISP_RING_BUF_HND DRV_ISP_FrameCtxtRingBufCreate(u32 elmSize, u32 elmMax);

void DRV_ISP_FrameCtxtRingBufRelease(ISP_RING_BUF_HND pHandle);

void DRV_ISP_FrameCtxtRingBufFlush(ISP_RING_BUF_HND hnd);

int DRV_ISP_ThreadWqAdd(ISP_ThreadWorkPool_t *pWorkPool, ISP_THREAD_WORK_CALLBACK_FP fpCB, void *pData, void *pParam);

int DRV_ISP_ThreadWorkPoolInit(ISP_ThreadWorkPool_t *pWorkPool);

int DRV_ISP_ThreadWorkPoolDeinit(ISP_ThreadWorkPool_t *pWorkPool);

void DRV_ISP_ThreadWookPoolFlush(ISP_ThreadWorkPool_t *pWorkPool);

ISP_BUF_POOL_HND DRV_ISP_BufPoolInit(u32 bufNum, u32 bufSize, ss_phys_addr_t phyBase, void *virtBase, ss_miu_addr_t miuBase);

void DRV_ISP_BufPoolRelease(ISP_BUF_POOL_HND hnd);

void DRV_ISP_BufPoolFlush(ISP_BUF_POOL_HND hnd);

ISP_BUF_POOL_ELM_HND DRV_ISP_BufPoolGet(ISP_BUF_POOL_HND hnd);

ISP_BUF_POOL_ELM_HND DRV_ISP_BufPoolForceGet(ISP_BUF_POOL_HND hnd);

int DRV_ISP_BufPoolPut(ISP_BUF_POOL_HND hnd, ISP_BUF_POOL_ELM_HND hBuf);

u32 DRV_ISP_BufPoolGetElmSize(ISP_BUF_POOL_HND hnd);

void *DRV_ISP_BufGetVirtAddr(ISP_BUF_POOL_ELM_HND hnd);

ss_phys_addr_t DRV_ISP_BufGetPhyAddr(ISP_BUF_POOL_ELM_HND hnd);

ss_miu_addr_t DRV_ISP_BufGetMiuAddr(ISP_BUF_POOL_ELM_HND hnd);

int DRV_ISP_WorkQueueCreate(ISP_WorkQueue_t *pWQ);

int DRV_ISP_WorkQueueDestroy(ISP_WorkQueue_t *pWQ);

int DRV_ISP_WorkQueueFlush(ISP_WorkQueue_t *pWQ);

int DRV_ISP_WorkQueueDump(ISP_WorkQueue_t *pWQ);

int DRV_ISP_WorkQueueAdd(ISP_WorkQueue_t *pWQ, u64 frameId, ISP_WORK_QUEUE_CALLBACK_FP fpCb, ISP_WorkQueueParamType_e paramType, ISP_WorkQueueParam_u *pParam, const char *msg, u32 diffCntAndRunMode);

int DRV_ISP_WorkQueueExecute(ISP_WorkQueue_t *pWQ, u64 frameId, ISP_WorkQueueParamType_e paramType, u32 forceRun);

void DRV_ISP_DumpBuffer(ISP_ChnData_t *pChnData);

void DRV_ISP_ReleaseDumpInfo(int chn, int i);

void DRV_ISP_GetInputDumpInfo(u32 dev, u32 chn, u16 *count, u8 *extraInfo, char *filePath, int len);

void DRV_ISP_GetOutputDumpInfo(u32 dev, u32 chn, u16 *count, u8 *extraInfo, char *filePath, int len);

void DRV_ISP_InjectBuffer(ISP_ChnData_t *pChnData);

void DRV_ISP_ReleaseInjectInfo(int chn, int i);

int DRV_ISP_CaptureRawConfig(ISP_ChnData_t *pChnData);

int DRV_ISP_MloadCombieSet(ISP_ChnData_t *pChnData, ISP_MloadData_t *pMloadData, DrvMloadShd_t *pMloadIqShd, u32 actType, int chn);

int DRV_ISP_StaBufUpdate(ISP_ChnData_t *pChnData);

int DRV_ISP_StaHdrBackup(ISP_ChnData_t *pChnData, void *pResult, u64 frameId);

int DRV_ISP_StaRewindPathConfig(ISP_ChnData_t *pChnData);

int DRV_ISP_StaAssignRefHandle(ISP_ChnData_t *pChnData, void *pVirAddr);

void DRV_ISP_Cus3aInitData(ISP_ChnData_t *pChnData);

void DRV_ISP_Cus3aHdrSwitchSourceUpdate(ISP_ChnData_t *pChnData);

int DRV_ISP_Cus3aStaConfig(ISP_ChnData_t *pChnData);

int DRV_ISP_Cus3aStaDisable(ISP_ChnData_t *pChnData);

int DRV_ISP_Cus3aTriggerFrameEvent(ISP_ChnData_t *pChnData, u32 mask3a);

int DRV_ISP_Cus3aTriggerAlgoEvent(ISP_ChnData_t *pChnData);

int DRV_ISP_Cus3aTriggerReopenEvent(ISP_ChnData_t *pChnData);

int DRV_ISP_Cus3aTriggerResumeEvent(ISP_ChnData_t *pChnData);

int DRV_ISP_Cus3aUpdateCtrlFlag(ISP_ChnData_t *pChnData, u32 status);

int DRV_ISP_Cus3aCheckCtrlFlag(ISP_ChnData_t *pChnData, ISP_ChnConfig_t *pChnCfg);

int DRV_ISP_Cus3aSetEnableStatus(u32 dev, u32 chn, Cus3AEnable_t *pEn);

int DRV_ISP_Cus3aSetApi(ISP_ChnData_t *pChnData, u32 ctrlId, u32 size, ISP_ApiData_u *pApiData);

int DRV_ISP_Cus3aGetApi(ISP_ChnData_t *pChnData, u32 ctrlId, u32 size, ISP_ApiData_u *pApiData);

int DRV_ISP_Cus3aGetHistDelayIndex(ISP_ChnData_t *pChnData, int *index);

int DRV_ISP_Cus3aGetAeStatus(ISP_ChnData_t *pChnData, CusAEInfo_t *pStatus);

int DRV_ISP_Cus3aDoAeConversion(ISP_ChnData_t *pChnData, ISP_HdrConfig_t hdrConfig);

int DRV_ISP_Cus3aGetAwbStatus(ISP_ChnData_t *pChnData, CusAWBInfo_t *pStatus);

bool DRV_ISP_Cus3aGetAeStable(u32 dev, u32 chn);

int DRV_ISP_VifStaUpdateBuffer(ISP_ChnData_t *pChnData);

void DRV_ISP_IqFrameCntInit(ISP_ChnData_t *pChnData);

int DRV_ISP_InitIq(ISP_ChnData_t *pChnData);

void DRV_ISP_DeInitIq(ISP_ChnData_t *pChnData);

int DRV_ISP_UpdateIq(ISP_ChnData_t *pChnData, ISP_RunState_e runState);

int DRV_ISP_ConfigFrameIq(ISP_ChnData_t *pChnData, ISP_RunState_e runState);

int DRV_ISP_ConfigFrameIqFE(ISP_ChnData_t *pChnData, ISP_RunState_e runState);

void DRV_ISP_IqSizeInit(ISP_ChnData_t *pChnData);

int DRV_ISP_IqApplyDgain(u32 dev, u32 gainPreP0, u32 gainP0, u32 gainP1, u32 gainPost);

void DRV_ISP_IqApplyIqFE(ISP_ChnData_t *pChnData, u32 iqIndex, u32 iqPerFrameIndex);

void DRV_ISP_IqApplyIqBE(ISP_ChnData_t *pChnData, u32 iqIndex, u32 iqPerFrameIndex);

int DRV_ISP_SyncIq(ISP_ChnData_t *pChnData);

int DRV_ISP_WqAddSensorShutterGain(u32 vifCh, ISP_ChnData_t *pChnData, u64 frameId, u32 shutterFrameCntDiff, u32 gainFrameCntDiff);

void DRV_ISP_WqApplyLastVifDgain(ISP_ChnData_t *pChnData);

int DRV_ISP_WqApplyLastDgain(u32 ispCh, ISP_ChnData_t *pChnData);

int DRV_ISP_WqApplyLastObcDgain(u32 ispCh, ISP_ChnData_t *pChnData);

int DRV_ISP_WqAddDgain(u32 ispCh, ISP_ChnData_t *pChnData, u64 frameId, u32 dgainFrameCntDiff);

int DRV_ISP_WqAddIqShadow(u32 ispCh, ISP_ChnData_t *pChnData, u64 frameId, u32 shadowFrameCntDiff);

void DRV_ISP_WqAddAeOutputParam(u32 ispCh, ISP_ChnData_t *pChnData, u64 frameId, u32 aeOutputParamFrameDiff);

bool DRV_ISP_IsSensorBindValid(u32 id);

int DRV_ISP_SensorSetShutter(u32 chn, u32 shutter);

int DRV_ISP_SensorSetGain(u32 chn, u32 gain);

int DRV_ISP_SensorGetShutter(u32 chn, u32 *pShutter);

int DRV_ISP_SensorGetGain(u32 chn, u32 *pGain);

int DRV_ISP_SensorGetFps(u32 chn, u32 *pFps);

int DRV_ISP_SensorTryGain(u32 chn, u32 gain);

int DRV_ISP_SensorTryShutter(u32 chn, u32 us);

int DRV_ISP_SensorGetPlaneMode(u32 pad, u8 *pPlaneMode);

int DRV_ISP_SensorGetPlaneInfoByChn(u32 chn, void *pInfo);

void DRV_ISP_SensorAeNotify(ISP_ChnData_t *pChnData);

int DRV_ISP_SensorI2CRead(ISP_ChnData_t *pChnData, CusSensorI2cParam_t *pParam);

int DRV_ISP_SensorI2CWrite(ISP_ChnData_t *pChnData, CusSensorI2cParam_t *pParam);

int DRV_ISP_SensorGetHdrCtrlTable(u32 pad, u32 *pHdrCtlTable);

u64 DRV_ISP_SensorGetFrameCnt(u32 chn);

void DRV_ISP_SensorRegisterCallback(u32 type, u32 id, void *cb);

void DRV_ISP_SensorUnRegisterCallback(u32 type, u32 id);

int DRV_ISP_SensorSetAwbGain(u32 chn, u32 rgain, u32 ggain, u32 bgain, u8 *snrReverseEn);

int DRV_ISP_SensorGetTempInfo(u32 chn, u32 *pTemp);

int DRV_ISP_SensorGetPmStatus(u32 pad, MI_U32 *pStatus);

u8 DRV_ISP_VifSnrPad2VifChn(u8 snrPadId);

int DRV_ISP_VifStaIqParamSet(u8 sensorPad, VIF_IqCfg_t *iqCfg);

int DRV_ISP_VifStaSetUpdate(void *pIspVifStaParam);

int DRV_ISP_GetUserSensorShutterGain(u32 chn, mi_vif_InternalMetaData_t *pParam);

int DRV_ISP_VifSetFormat(u32 chn, MI_SYS_PixelFormat_e format);

int DRV_ISP_SensorSwitch(ISP_ChnData_t *pChnData);

int DRV_ISP_AiInit(ISP_ChnData_t *pChnData);

int DRV_ISP_AiDeInit(ISP_ChnData_t *pChnData, bool resetIpu);

u32 DRV_ISP_AiBnrCurrentMode(ISP_ChnData_t *pChnData);

u32 DRV_ISP_AiBnrGet1stframecnt(ISP_ChnData_t *pChnData);

int DRV_ISP_AiBnrSet1stframecnt(ISP_ChnData_t *pChnData);

int DRV_ISP_AiBnrHdrLongConfig(ISP_ChnData_t *pChnData, const ISP_InBufConfig_t *pInBufCfg, ISP_UdmaAttr_t *pDmaAttr);

int DRV_ISP_AiAllocBuffer(ISP_ChnData_t *pChnData);

int DRV_ISP_AiReleaseBuffer(ISP_ChnData_t *pChnData);

int DRV_ISP_AiSwitchMode(ISP_ChnData_t *pChnData, ISP_ChnConfig_t *pChnCfg, int swMode);

void DRV_ISP_AiForceSetIq(ISP_ChnData_t *pChnData);

u32 DRV_ISP_AiBnrGetRefBufSize(ISP_ChnData_t *pChnData, ISP_ChnConfig_t *pChnCfg);

int DRV_ISP_AiProcessFrameDone(ISP_ChnData_t *pChnData);

int DRV_ISP_AiInvokeCmdq(ISP_ChnData_t *pChnData, u32 ipuChn, void *pTensor, u32 pipeId, int frameType, bool ring, void *pRingParam, void *pCmdqInterface);

int DRV_ISP_AiSetIpuStatus(ISP_ChnData_t *pChnData);

int DRV_ISP_AiGetIpuStatus(u32 dev, u32 chn);

int DRV_ISP_AiWaitCmdqDone(ISP_ChnData_t *pChnData);

int DRV_ISP_AiFillUpdateData(ISP_ChnData_t *pChnData, ISP_ChnConfig_t *pChnCfg);

bool DRV_ISP_AiWdrFillUpdateData(ISP_ChnData_t *pChnData, ISP_ChnConfig_t *pChnCfg);

int DRV_ISP_AiWdrSetSigmaMap(ISP_ChnData_t *pChnData);

void DRV_ISP_AiWdrRestart(ISP_ChnData_t *pChnData);

void DRV_ISP_AiResetIpu(ISP_ChnData_t *pChnData);

ISP_AiTensorAddr_t *DRV_ISP_AiWdrGetTsAddr(ISP_ChnData_t *pChnData);

ISP_PixelFormat_e DRV_ISP_AiCfaGetCorrectPixelFormat(ISP_PixelFormat_e inPixelFormat, ISP_RotType_e rotType);

bool DRV_ISP_AiHdrGetEnableState(ISP_ChnData_t *pChnData);

bool DRV_ISP_GetFirstAwbDone(u32 dev, u32 chn);

bool DRV_ISP_AiBnrRingMode(ISP_ChnData_t *pChnData);

bool DRV_ISP_AiBnrRingBypassIpu(ISP_ChnData_t *pChnData);

int DRV_ISP_AiBnrRingFeInit(ISP_ChnData_t *pChnData, ISP_ChnConfig_t *pChnCfg, MHAL_CMDQ_CmdqInterface_t *pCmdQInfo);

int DRV_ISP_AiBnrRingBeInit(ISP_ChnData_t *pChnData, ISP_ChnConfig_t *pChnCfg, MHAL_CMDQ_CmdqInterface_t *pCmdQInfo);

int DRV_ISP_AiBnrRingIpuInit(ISP_ChnData_t *pChnData, ISP_ChnConfig_t *pChnCfg, MHAL_CMDQ_CmdqInterface_t *pCmdQInfo);

int DRV_ISP_AiBnrRingFeTrigger(ISP_ChnData_t *pChnData);

int DRV_ISP_AiBnrRingBeTrigger(ISP_ChnData_t *pChnData);

int DRV_ISP_AiBnrRingDoSkipFrame(ISP_ChnData_t *pChnData, u32 param);

int DRV_ISP_AiBnrRingDoWaitFrame(ISP_ChnData_t *pChnData, u32 param);

bool DRV_ISP_Sync3aIsGroupMode(ISP_ChnData_t *pChnData, u32 *pGroupId);

int DRV_ISP_Sync3aGroupAddMem(u32 group, ISP_ChnData_t *pChnData);

int DRV_ISP_Sync3aGroupDelMem(u32 group, ISP_ChnData_t *pChnData);

int DRV_ISP_Sync3aSetApi(ISP_ChnData_t *pChnData, u32 ctrlId, u32 size, void *pApiData);

int DRV_ISP_Sync3aProcessFrameDoneSta(ISP_ChnData_t *pChnData);

int DRV_ISP_SplitImage(ISP_ChnData_t *pChnData, ISP_ChnConfig_t *pChnCfg);

int DRV_ISP_SliceBuffUpdate(ISP_ChnData_t *pChnData);

int DRV_ISP_CalcInDmaBuff(ISP_ChnData_t *pChnData, ISP_ChnConfig_t *pChnCfg, ISP_InBufConfig_t *pInBufCfg);

int DRV_ISP_CalcOutDmaBuff(ISP_ChnData_t *pChnData, ISP_ChnConfig_t *pChnCfg, ISP_OutConfig_t *pOutCfg);

int DRV_ISP_SliceProcessPostSta(ISP_ChnData_t *pChnData);

bool DRV_ISP_IsUserSnrMode(void);

int DRV_ISP_UserSnrSetRegInfo(ISP_ChnData_t *pChnData, CusUserSnrRegInfo_t *pSnrRegsInfo);

int DRV_ISP_UserSnrGetRegInfo(ISP_ChnData_t *pChnData, CusUserSnrRegInfo_t *pSnrRegsInfo);

int DRV_ISP_UserSnrWqAddSnrReg(u32 vifCh, ISP_ChnData_t *pChnData, u64 frameId);

int DRV_ISP_WqAddUserSensorRegister(u32 vifCh, ISP_ChnData_t *pChnData, u64 frameId);

#endif
