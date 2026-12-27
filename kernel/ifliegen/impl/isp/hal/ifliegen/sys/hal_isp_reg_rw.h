#ifndef _HAL_ISP_REG_RW_H_
#define _HAL_ISP_REG_RW_H_


#include "hal_isp_datatype.h"
#include "hal_isp_ip.h"
#include "isp_sys_common.h"

u8 HAL_ISP_RegBitShift(u16 mask);

int HAL_ISP_RegOpsInit(u32 dev);

int HAL_ISP_RegOpsDeinit(u32 dev);

void HAL_ISP_RegWM(ISP_HalHandle_t *handle, volatile void *pVirtBase, u16 offset, u16 val, u16 mask);

void HAL_ISP_RegIndexTableWM(ISP_HalHandle_t *handle, volatile void *pVirtBase, void *pSrcShadow, ISP_RegIndexTableWM_t *pIspRegTable, u16 tableLen);

void HAL_ISP_RegValueTableWM(ISP_HalHandle_t *handle, volatile void *pVirtBase, ISP_RegValueTableWM_t *pIspRegTable, u16 tableLen);

int HAL_ISP_RegPoll(ISP_HalHandle_t *handle, volatile void *pVirtBase, u16 offset, u16 val, u16 mask, u32 timeUs);

int HAL_ISP_RegTableW(HAL_ISP_HANDLE hnd, volatile u16 *dest, short unsigned int *src_start, short unsigned int *src_end);

u16 HAL_ISP_RegReadInBankOffset(u32 bank, u8 offset);

#endif
