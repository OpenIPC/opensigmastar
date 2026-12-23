#ifndef _INTERFACE_INCLUDE_IPU_HAL_IPU_PRIVATE_H_
#define _INTERFACE_INCLUDE_IPU_HAL_IPU_PRIVATE_H_

#include "hal_ipu_datatype.h"
#include <linux/types.h>

void Hal_Ipu_DevInit(void *pIpuBase);

void Hal_Ipu_ScalingFreq(void *pChipTopBase, IPU_FreqTable_t *pFreqTable);

void Hal_Ipu_PowerOnPll(void *pChipTopBase);

void Hal_Ipu_ClearL2Mem(uint32_t u32DevId);

void Hal_Ipu_ClearBiasMem(uint32_t u32DevId);

void Hal_Ipu_RunCmodel(uint64_t u64Addr, uint32_t u32Size);

void Hal_Ipu_CmodelSetMmuEmiAddr(ipu_dev_param *pDevParam);

#endif
