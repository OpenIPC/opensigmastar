#ifndef _CHIP_COMMON_DISP_DRV_DISP_INC_DRV_DISP_IRQ_H_
#define _CHIP_COMMON_DISP_DRV_DISP_INC_DRV_DISP_IRQ_H_

#include "../../../../../include/disp/mhal_disp_datatype.h"

void DrvDispIrqSetIsrNum(long unsigned int u32DevId, long unsigned int u32IsrNum);

unsigned char DrvDispIrqGetIsrNum(void *pDevCtx, long unsigned int *pu32IsrNum);

unsigned char DrvDispIrqGetIsrNumByDevId(long unsigned int u32DevId, long unsigned int *pu32IsrNum);

unsigned char DrvDispIrqEnable(void *pDevCtx, long unsigned int u32DevIrq, unsigned char bEnable);

unsigned char DrvDispIrqGetFlag(void *pDevCtx, MHAL_DISP_IRQFlag_t *pstIrqFlag);

unsigned char DrvDispIrqClear(void *pDevCtx, void *pData);

unsigned char DrvDispIrqCreateInternalIsr(void *pDispCtx);

unsigned char DrvDispIrqDestroyInternalIsr(void *pDispCtx);

short unsigned int DrvDispIrqGetIrqCount(void);

#endif
