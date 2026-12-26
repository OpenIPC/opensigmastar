#ifndef _HAL_IPU_PRIVATE_H_
#define _HAL_IPU_PRIVATE_H_


#include "hal_ipu_datatype.h"
#include "ipu_std_datatype.h"

typedef long unsigned int ulong;

int Hal_Get_IpuRegMethod(uint32_t u32DevId);

void Hal_Setup_IpuRegMethod(uint32_t u32DevId, e_AccessRegMethod method);

void Hal_Ipu_DevInit(void *pIpuBase, void *pChiptopBase);

void Hal_Ipu_ScalingFreq(void *pChipTopBase, IPU_FreqTable_t *pFreqTable);

void Hal_Ipu_PowerOnPll(void *pChipTopBase);

void Hal_Ipu_PowerOffPll(void *pChipTopBase);

void Hal_Ipu_CmodelSetMmuEmiAddr(ipu_dev_param *pDevParam);

char *Hal_Ipu_GetOppCompatible(void *ulChipTopBase);

int Hal_Ipu_CreateCmdqEntry(void *pInst, uint32_t u32Size);

void Hal_Ipu_RunCmodel(uint64_t u64Addr, uint32_t u32Size);

void Hal_Ipu_RingClkForceOn(bool bEnable);

void Hal_Ipu_ForceFirstFrame(uint32_t u32PipeId);

void Hal_Ipu_RingSelfConfig(void *pCmdqInterface, bool bRingMode, bool bRx1Used, uint32_t u32PipeId, uint32_t u32FrameIdx);

void Hal_Ipu_RingRx0Config(void *pCmdqInterface, bool bRingMode, uint32_t u32PipeId, uint32_t u32FrameIdx, uint32_t u32StartIdx, uint32_t u32LineSize, uint32_t u32LineNum, uint32_t u32RingSize, uint32_t u32BpThreshold);

void Hal_Ipu_RingRx1Config(void *pCmdqInterface, bool bRingMode, uint32_t u32PipeId, uint32_t u32FrameIdx, uint32_t u32StartIdx, uint32_t u32LineSize, uint32_t u32LineNum, uint32_t u32RingSize, uint32_t u32BpThreshold);

void Hal_Ipu_RingTx0Config(void *pCmdqInterface, bool bRingMode, uint32_t u32PipeId, uint32_t u32FrameIdx, uint32_t u32StartIdx, uint32_t u32LineSize, uint32_t u32LineNum, uint32_t u32RingSize);

bool Hal_Ipu_RingSetBpBypass(uint32_t u32RingChn, bool bBypass, void *pCmdqInterface, bool bUseCmdq);

void Hal_Ipu_RingEndTxTask(void);

int Hal_Ipu_RingGetEndTxBusy(void);

int Hal_Ipu_RingWaitEndTx(void);

void Hal_Ipu_RingEndAllTask(void);

int Hal_Ipu_RingGetEndAllBusy(void);

int Hal_Ipu_RingWaitEndAll(void);

void Hal_Ipu_RingRxMaskAllIrq(uint32_t u32RxChnId);

void Hal_Ipu_RingTxMaskAllIrq(void);

void Hal_Ipu_RingUnMaskSkipFrameIrq(uint32_t u32RxChnId);

int Hal_Ipu_RingGetSkipFrameSts(uint32_t u32RxChnId);

void Hal_Ipu_RingClearSkipFrameIrq(uint32_t u32RxChnId);

void Hal_Ipu_RingGetSkipFrameInfo(uint32_t u32RxChnId, uint32_t *pu32PipeId, uint32_t *pu32RxFrameIdx, uint32_t *pu32IpuFrameIdx);

void Hal_Ipu_RingUnMaskWaitFrameIrq(uint32_t u32RxChnId);

int Hal_Ipu_RingGetWaitFrameSts(uint32_t u32RxChnId);

void Hal_Ipu_RingClearWaitFrameIrq(uint32_t u32RxChnId);

void Hal_Ipu_RingGetWaitFrameInfo(uint32_t u32RxChnId, uint32_t *pu32PipeId, uint32_t *pu32RxFrameIdx, uint32_t *pu32IpuFrameIdx);

void Hal_Ipu_RingUnMaskOverFlowIrq(uint32_t u32RxChnId);

int Hal_Ipu_RingGetOverFlowSts(uint32_t u32RxChnId);

void Hal_Ipu_RingClearOverFlowIrq(uint32_t u32RxChnId);

void Hal_Ipu_RingGetOverFlowInfo(uint32_t u32RxChnId, uint32_t *pu32RxPipeId, uint32_t *pu32IpuPipeId, uint32_t *pu32RxFrameIdx, uint32_t *pu32IpuFrameIdx);

#endif
