#ifndef _HAL_IPU_PUBLIC_H_
#define _HAL_IPU_PUBLIC_H_

typedef struct IPU_Task_s IPU_Task_t;

#include "hal_ipu_datatype.h"
#include "ipu_common_datatype.h"
#include "ipu_std_datatype.h"

void Hal_Ipu_WorkModeInit(ipu_dev_param *pdev_param);

void Hal_Ipu_Get_Br(uint32_t u32DevId, uint32_t u32Index, uint64_t *pu64Addr);

void Hal_Ipu_SetIO(ipu_dev_param *pdev_param, uint32_t u32OfflineEntry, uint32_t u32VarBuf, uint32_t u32VarBufStack, IPU_Task_t *pstTask);

void Hal_Ipu_DisableIpu(uint32_t u32DevId);

void Hal_Ipu_MaskDlaIrq(uint32_t u32DevId, long unsigned int ulChipTopBase);

void Hal_Ipu_ChipTopReleaseDla(long unsigned int ulChipTopBase);

void Hal_Ipu_ChipTopResetDla(long unsigned int ulChipTopBase);

void Hal_Ipu_ChipTopPowerOn(long unsigned int ulChipTopBase);

void Hal_Ipu_PowerOnByCore(uint32_t u32DevId, long unsigned int ulChipTopBase);

void Hal_Ipu_ChipTopPowerOff(long unsigned int ulChipTopBase);

void Hal_Ipu_PowerOffByCore(uint32_t u32DevId, long unsigned int ulChipTopBase, int DestroyDev);

void Hal_Ipu_DisableIsoEn(long unsigned int ulChipTopBase);

void Hal_Ipu_CoreClockOn(uint32_t u32DevId, long unsigned int ulChipTopBase);

void Hal_Ipu_CoreClockOff(uint32_t u32DevId, long unsigned int ulChipTopBase);

void Hal_Ipu_TopClockOn(long unsigned int ulChipTopBase);

void Hal_Ipu_TopClockOff(long unsigned int ulChipTopBase);

void Hal_Ipu_TimerInit(ipu_dev_param *pdev_param);

void Hal_Ipu_TriggerEndTask(uint32_t u32DevId);

void Hal_Ipu_FinishEndTask(uint32_t u32DevId);

void Hal_Ipu_ForceOneshotDlaIrq2Cmdq(uint32_t u32DevId, long unsigned int ulChipTopBase);

int Hal_Ipu_MaskRWReq2Miu(uint32_t u32DevId, long unsigned int ulChipTopBase, int mask);

void Hal_Ipu_TryResetIpu(uint32_t u32DevId);

void HaL_Ipu_PowerOnInternal(ipu_dev_param *pdev_param);

void Hal_Ipu_ForceOneshotDlaIrq2Cpu(uint32_t u32DevId, uint8_t u8Msg, uint8_t u8MsgH);

void Hal_Ipu_ClearOneshotDlaIrq2Cpu(uint32_t u32DevId);

uint16_t Hal_Ipu_GetCmdqIpuDoneStatus(void);

void Hal_Ipu_ClearCmdqIpuDoneStatus(void);

uint16_t Hal_Ipu_GetCmdqIpuIpuChnId(void);

void Hal_Ipu_CoreCtrlInit(ipu_dev_param *pstDevParam);

void Hal_Ipu_Trigger(uint32_t u32DevId, uint64_t u64Address, uint32_t u32Size, void *pExtraInfo);

int Hal_Ipu_WaitIpuDone(uint32_t u32DevId);

void Hal_Ipu_UpdateDevPrivateData(void *private);

void Hal_Ipu_KickOffCmdq(void);

int Hal_IPU_GetBusyStatus(long unsigned int ulChiptopBase, uint32_t u32DevId);

void Hal_Ipu_CmdqWaitEvent(uint32_t u32DevId);

void Hal_Ipu_GetDevPrivateData(void **pprivate);

void Hal_Ipu_CtrlInit(ipu_dev_param *pstDevParam);

void Hal_Ipu_ClearSwdispIrq(int core);

int Hal_Ipu_GetSwdispIrqStatus(int core, uint32_t *pu32Status);

void Hal_Ipu_UnmaskSwdispIrq(int core);

int Hal_Ipu_GetSwdispTask(int core, uint32_t *pu32Task);

int Hal_Ipu_GetIpuDoneIrqStat(uint32_t u32DevId);

void Hal_Ipu_ClearIpuDoneIrq(uint32_t u32DevId);

void Hal_Ipu_UnmaskIpuDoneIrq(uint32_t u32DevId);

void Hal_Ipu_UnmaskEndTaskIrq(uint32_t u32DevId);

int Hal_Ipu_GetEndTaskIrqStat(uint32_t u32DevId);

uint64_t Hal_Ipu_GetIpuDoneCycle(uint32_t u32DevId);

void Hal_Ipu_EnabePipoArb(int32_t u32DevId);

void Hal_Ipu_ConfigFrameTimeoutIrq(uint32_t u32DevId, int mask);

void Hal_Ipu_ClearFrameTimeoutIrq(uint32_t u32DevId);

void Hal_Ipu_ClearDec0FsmTimeoutIrq(uint32_t u32DevId);

int Hal_Ipu_GetFrameTimeoutIrqStatus(uint32_t u32DevId);

int Hal_Ipu_GetDec0FsmTimeoutIrqStatus(uint32_t u32DevId);

void Hal_Ipu_ConfigTimeout(ipu_dev_param *pstDevParam);

void Hal_Ipu_DmaParaInit(ipu_dev_param *pdev_param);

int Hal_Ipu_DmaGetMemStatisticsInBytes(ipu_dev_param *pdev_param, EN_DMA_STASTIC_TYPE_e dma_stastic_type, unsigned int (*access_inbytes_ptr)[3]);

int Hal_Ipu_L3DmaGetMemStatisticsInBytes(ipu_dev_param *pDevParam, EN_L3DMA_STASTIC_TYPE_e dma_stastic_type, unsigned int *access_inbytes_ptr);

void Hal_Ipu_DmaSetMmucfg(ipu_dev_param *pdev_param);

uint32_t Hal_Ipu_GetMonitorBusUnit(uint32_t u32DevId);

int Hal_Ipu_DmaGetEmiStatisticsByMonitorBus(ipu_dev_param *pDevParam, uint32_t *u32EmiReadInBusWidth, uint32_t *u32EmiWriteInBusWidth);

void Hal_Ipu_MonitorBusClkInit(ipu_dev_param *pDevParam, uint32_t u32EnableClk);

void Hal_Ipu_Prefetch_Trigger(uint32_t u32DevId, uint64_t u64SrcAddr, uint32_t u32DstOffset, uint32_t u32Len, uint32_t u32PrefchId, uint8_t u8Tag, uint32_t u32TagEn);

void Hal_Ipu_DmaLoadBiasToL2(uint32_t u32DevId, uint64_t u64BiasAddr, void *pstParam, uint32_t u32Tag, uint32_t u32TagEn);

void Hal_Ipu_L3DmaPref_Trigger(uint32_t u32DevId, void *pstInstInfo, uint32_t u32ChnId, uint8_t u8Tag, uint32_t u32TagEn);

void Hal_Ipu_DmaClearPrefetchRemapMask(uint32_t u32DevId);

void Hal_Ipu_DmaClearPrefetchZeroMask(uint32_t u32DevId);

void Hal_Ipu_SetIspFbcd(uint32_t u32DevId, uint32_t u32Val);

void Hal_Ipu_SrWriteEnable(uint32_t u32DevId, IPU_WORK_MODE_TYPE eWorkMode);

void Hal_Ipu_ClearPrefetchTag4Chn(uint8_t u8ChnId);

int Hal_Ipu_GetPrefetchTag4Chn(uint32_t u32DevId, uint8_t u8ChnId);

void Hal_Ipu_SetPrefetchTag4Chn(uint32_t u32DevId, uint8_t u8ChnId);

void Hal_Ipu_LogStart(ipu_dev_param *pdev_param, ipu_log_param *plog_param);

void Hal_Ipu_LogStop(uint32_t dev_id, IPU_WORK_MODE_TYPE work_mode, ipu_log_param *plog_param);

uint32_t Hal_Ipu_GetLogBufferFullStatus(uint32_t dev_id);

int Hal_Ipu_SrSetValue(uint32_t u32DevId, ipu_mtype eType, uint32_t u32Index, void *pSrArray);

int Hal_Ipu_SrGetValue(uint32_t u32DevId, ipu_mtype eType, uint32_t u32Index, void *sr_array);

void Hal_Ipu_DmaPrefetchTrigger(uint32_t u32DevId, uint32_t u32PefetchTrigger);

void Hal_Ipu_DmaLazyStoreTrigger(uint32_t u32DevId, uint32_t u32LazyStoreTrigger);

void Hal_Ipu_SetBlockNum(uint32_t u32DevId, uint32_t u32BlockNum);

int Hal_Ipu_DmaLazyStoreConfig(uint32_t u32DevId, uint32_t u32Channel, uint64_t u64EmiBaseAddr, void *pstLazyStore, uint32_t u32ImiBaseAddr);

int Hal_Ipu_DmaPrefetchConfig(uint32_t u32DevId, uint32_t u32Channel, uint64_t u64EmiBaseAddr, void *pstPrefetch, uint32_t u32ImiBaseAddr);

#endif
