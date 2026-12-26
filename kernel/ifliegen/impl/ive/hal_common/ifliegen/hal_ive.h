#ifndef _HAL_IVE_H_
#define _HAL_IVE_H_


#include "cam_os_wrapper.h"
#include "drv_ive_st.h"
#include "hal_ive_common.h"
#include "hal_ive_reg.h"
#include "ms_platform.h"

typedef enum
{
    E_HAL_IVE_IRQ_MASK_FRAME_DONE = 1,
    E_HAL_IVE_IRQ_MASK_Y_CNT_HIT_0 = 2,
    E_HAL_IVE_IRQ_MASK_Y_CNT_HIT_1 = 4,
    E_HAL_IVE_IRQ_MASK_Y_CNT_HIT_2 = 8,
    E_HAL_IVE_IRQ_MASK_ALL = 0xf000000f,
} HAL_IVE_IRQ_MASK_e;

typedef struct
{
    ss_phys_addr_t base_addr0;
    HAL_IVE_REG_BANK0 reg_bank0;
    ss_phys_addr_t base_addr1;
    HAL_IVE_REG_BANK1 reg_bank1;
} HAL_IVE_HANDLE;

void HAL_IVE_Init(HAL_IVE_HANDLE *handle, ss_phys_addr_t *u64BankBase);

void HAL_IVE_SetIrqMask(HAL_IVE_HANDLE *handle, HAL_IVE_IRQ_MASK_e mask);

void HAL_IVE_ClearIrq(HAL_IVE_HANDLE *handle, HAL_IVE_IRQ_MASK_e mask);

HAL_IVE_IRQ_MASK_e HAL_IVE_GetIrqCheck(HAL_IVE_HANDLE *handle, HAL_IVE_IRQ_MASK_e mask);

void HAL_IVE_SetOperation(HAL_IVE_HANDLE *handle, DRV_IVE_IOC_OP_TYPE_e op_type);

void HAL_IVE_SetImages(HAL_IVE_HANDLE *handle, DRV_IVE_IOC_CONFIG *config);

void HAL_IVE_SetOpParams(HAL_IVE_HANDLE *pstHandle, DRV_IVE_IOC_CONFIG *pstConfig);

void HAL_IVE_SetBurst(HAL_IVE_HANDLE *handle);

void HAL_IVE_Start(HAL_IVE_HANDLE *handle);

void HAL_IVE_SwReset(HAL_IVE_HANDLE *handle, u8 u8MiuResetSwitch);

void HAL_IVE_DebugRegDump(HAL_IVE_HANDLE *pstHandle);

void HAL_IVE_McmBusyOnOff(HAL_IVE_HANDLE *handle, u8 u8Enable);

void HAL_IVE_PaddingModeSet(HAL_IVE_HANDLE *handle, int padding_mode);

HAL_IVE_RET_e HAL_IVE_GetCheckParams(DRV_IVE_IOC_OP_TYPE_e eOpType, HAL_IVE_CONFIG_WH_CHECK_e *peCheckFlag, u16 *pu16MaxW, u16 *pu16MaxH, u16 *pu16MinW, u16 *pu16MinH);

#endif
