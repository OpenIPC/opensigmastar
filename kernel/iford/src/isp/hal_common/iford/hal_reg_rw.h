#ifndef _IMPL_ISP_HAL_COMMON_IFORD_HAL_REG_RW_H_
#define _IMPL_ISP_HAL_COMMON_IFORD_HAL_REG_RW_H_

#include "cam_os_wrapper.h"
#include "hal_isp_private.h"
#include "ms_platform.h"

typedef struct
{
    u16 nOffsetReg;
    u16 nMaskReg;
} IspRegIndexTableWM_t;

typedef struct
{
    u16 nOffsetReg;
    u16 nMaskReg;
    u16 nValue;
} IspRegValueTableWM_t;

void IspRegW(IspHalHandle_t *handle, volatile void *pVirtBase, u16 nOffset, u16 nVal);

void IspRegWM(IspHalHandle_t *handle, volatile void *pVirtBase, u16 nOffset, u16 nVal, u16 nMask);

void IspRegPoll(IspHalHandle_t *handle, volatile void *pVirtBase, u16 nOffset, u16 nVal, u16 nMask, u32 u32TimeoutNs);

void IspRegIndexTableWM(IspHalHandle_t *handle, volatile void *pVirtBankBase, void *pSrcShadow, IspRegIndexTableWM_t *pIspRegTable, u16 nTableLength);

void IspRegValueTableWM(IspHalHandle_t *handle, volatile void *pVirtBankBase, IspRegValueTableWM_t *pIspRegTable, u16 nTableLength);

#endif
