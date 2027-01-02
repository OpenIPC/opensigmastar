#ifndef _INTERFACE_INCLUDE_IPU_HAL_IPU_PUBLIC_H_
#define _INTERFACE_INCLUDE_IPU_HAL_IPU_PUBLIC_H_

#include "hal_ipu_datatype.h"
#include "ipu_common_datatype.h"
#include "ipu_std_datatype.h"

void Hal_Ipu_TimerInit(ipu_dev_param *pdev_param);

void Hal_Ipu_MiuMonitorInit(long unsigned int ulChipTopBase);

void Hal_Ipu_WorkModeInit(ipu_dev_param *pdev_param);

void Hal_Ipu_Get_Br(uint32_t u32DevId, uint32_t u32Index, uint32_t *pu32Addr);

void Hal_Ipu_SetIO(ipu_dev_param *pdev_param, uint32_t u32OfflineEntry, uint32_t u32VarBuf, uint32_t u32VarBufStack, IPU_Task_t *pstTask);

void Hal_Ipu_MaskDlaIrq(uint32_t u32DevId, long unsigned int ulChipTopBase);

void Hal_Ipu_ChipTopReleaseDla(long unsigned int ulChipTopBase);

void Hal_Ipu_DisableIsoEn(long unsigned int ulChipTopBase);

void Hal_Ipu_ChipTopPowerOn(long unsigned int ulChipTopBase);

void Hal_Ipu_PowerOnByCore(uint32_t u32DevId, long unsigned int ulChipTopBase);

void Hal_Ipu_ChipTopPowerOff(long unsigned int ulChipTopBase);

void Hal_Ipu_DisableIpu(uint32_t u32DevId);

void Hal_Ipu_PowerOffByCore(uint32_t u32DevId, long unsigned int ulChipTopBase, int DestroyDev);

void Hal_Ipu_TopClockOn(uint32_t u32DevId, long unsigned int ulChipTopBase);

void Hal_Ipu_TopClockOff(uint32_t u32DevId, long unsigned int ulChipTopBase);

void Hal_Ipu_MtcmosPowerOn(long unsigned int ulChipTopBase);

void Hal_Ipu_MtcmosPowerOff(long unsigned int ulChipTopBase);

void Hal_Ipu_CtrlInit(ipu_dev_param *pstDevParam);

void Hal_Ipu_ClearSwdispIrq(int core);

int Hal_Ipu_GetSwdispIrqStatus(int core);

void Hal_Ipu_UnmaskSwdispIrq(int core);

int Hal_Ipu_GetSwdispTask(int core, uint32_t *pu32Task);

void Hal_Ipu_Trigger(uint32_t u32DevId, uint64_t u64Address, uint32_t u32Size);

int Hal_Ipu_GetIpuDoneIrqStat(uint32_t u32DevId);

void Hal_Ipu_ClearIpuDoneIrq(uint32_t u32DevId);

void Hal_Ipu_UnmaskIpuDoneIrq(uint32_t u32DevId);

void Hal_Ipu_UnmaskEndTaskIrq(uint32_t u32DevId);

void Hal_Ipu_TriggerEndTask(uint32_t u32DevId);

void Hal_Ipu_FinishEndTask(uint32_t u32DevId);

int Hal_Ipu_GetEndTaskIrqStat(uint32_t u32DevId);

uint64_t Hal_Ipu_GetIpuDoneCycle(uint32_t u32DevId);

void Hal_Ipu_EnabePipoArb(int32_t u32DevId);

void Hal_Ipu_DmaParaInit(ipu_dev_param *pdev_param);

int Hal_Ipu_DmaStatisticsEnable(ipu_dev_param *pdev_param);

int Hal_Ipu_DmaStatisticsReset(ipu_dev_param *pdev_param);

int Hal_Ipu_DmaGetMemStatisticsInBytes(ipu_dev_param *pdev_param, EN_DMA_STASTIC_TYPE_e dma_stastic_type, unsigned int (*access_inbytes_ptr)[3]);

int Hal_Ipu_L3DmaGetMemStatisticsInBytes(ipu_dev_param *pDevParam, EN_L3DMA_STASTIC_TYPE_e dma_stastic_type, unsigned int *access_inbytes_ptr);

void Hal_Ipu_DmaSetMmucfg(ipu_dev_param *pdev_param);

void Hal_Ipu_MonitorBusClkInit(ipu_dev_param *pDevParam, uint32_t u32EnableClk);

int Hal_Ipu_DmaGetEmiStatisticsByMonitorBus(ipu_dev_param *pDevParam, uint32_t *u32EmiReadInBusWidth, uint32_t *u32EmiWriteInBusWidth);

void Hal_Ipu_SrWriteEnable(uint32_t u32DevId, IPU_WORK_MODE_TYPE eWorkMode);

void Hal_Ipu_TimerStart(uint32_t u32DevId);

void Hal_Ipu_LogStart(ipu_dev_param *pdev_param, ipu_log_param *plog_param);

void Hal_Ipu_LogStop(uint32_t dev_id, IPU_WORK_MODE_TYPE work_mode, ipu_log_param *plog_param);

uint32_t Hal_Ipu_GetLogBufferFullStatus(uint32_t dev_id);

int Hal_Ipu_SrSetValue(uint32_t u32DevId, ipu_mtype eType, uint32_t u32Index, void *pSrArray);

int Hal_Ipu_SrGetValue(uint32_t u32DevId, ipu_mtype eType, uint32_t u32Index, void *sr_array);

#endif
