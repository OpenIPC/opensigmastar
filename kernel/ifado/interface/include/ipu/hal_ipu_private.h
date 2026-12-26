#ifndef _INTERFACE_INCLUDE_IPU_HAL_IPU_PRIVATE_H_
#define _INTERFACE_INCLUDE_IPU_HAL_IPU_PRIVATE_H_

#include "hal_ipu_datatype.h"
#include "ipu_std_datatype.h"

void Hal_Ipu_DevInit(void *pIpuBase, void *pChipTopBase);
void Hal_Ipu_DevDeinit(void);

void Hal_Ipu_ScalingFreq(void *pChipTopBase, IPU_FreqTable_t *pFreqTable);

void Hal_Ipu_PowerOnPll(void *pChipTopBase);

void Hal_Ipu_PowerOffPll(void *pChipTopBase);

void Hal_Ipu_GetDefaultFreqByChip(uint32_t u32ChipId, uint32_t *pu32FreqMhz, uint32_t *pu32MaxFreqMhz);
void Hal_Ipu_ClearL2Mem(uint32_t u32DevId);

void Hal_Ipu_ClearBiasMem(uint32_t u32DevId);

void Hal_Ipu_CmodelSetMmuEmiAddr(ipu_dev_param *pDevParam);

#endif
