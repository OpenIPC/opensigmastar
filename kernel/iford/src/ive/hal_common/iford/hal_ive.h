#ifndef _IMPL_IVE_HAL_COMMON_IFORD_HAL_IVE_H_
#define _IMPL_IVE_HAL_COMMON_IFORD_HAL_IVE_H_

#include "../drv_ive_st.h"
#include "../hal_ive_common.h"
#include "cam_os_wrapper.h"
#include "hal_ive_reg.h"
#include "ms_platform.h"

typedef enum
{
    IVE_HAL_IRQ_MASK_FRAME_DONE = 1,
    IVE_HAL_IRQ_MASK_Y_CNT_HIT_0 = 2,
    IVE_HAL_IRQ_MASK_Y_CNT_HIT_1 = 4,
    IVE_HAL_IRQ_MASK_Y_CNT_HIT_2 = 8,
    IVE_HAL_IRQ_MASK_ALL = 0xf000000f,
} IVE_HAL_IRQ_MASK;

typedef enum
{
    IVE_HAL_BGB_IRQ_MASK_FRAME_DONE = 1,
    IVE_HAL_BGB_IRQ_MASK_AXI_RRDY_ABORT = 2,
    IVE_HAL_BGB_IRQ_MASK_ALL = 0xf0000003,
} IVE_HAL_BGB_IRQ_MASK;

typedef struct
{
    ss_phys_addr_t base_addr0;
    ive_hal_reg_bank0 reg_bank0;
    ss_phys_addr_t base_addr1;
    ive_hal_reg_bank1 reg_bank1;
    ss_phys_addr_t base_addr3;
    ive_hal_reg_bank3 reg_bank3;
} ive_hal_handle;

void ive_hal_init(ive_hal_handle *handle, ss_phys_addr_t *u64BankBase);

void ive_hal_set_irq_mask(ive_hal_handle *handle, IVE_HAL_IRQ_MASK mask);

void ive_hal_set_bgblur_irq_mask(ive_hal_handle *handle, IVE_HAL_IRQ_MASK mask);

void ive_hal_clear_irq(ive_hal_handle *handle, IVE_HAL_IRQ_MASK mask);

void ive_hal_clear_bgblur_irq(ive_hal_handle *handle, IVE_HAL_IRQ_MASK mask);

IVE_HAL_IRQ_MASK ive_hal_get_irq_check(ive_hal_handle *handle, IVE_HAL_IRQ_MASK mask);

IVE_HAL_IRQ_MASK ive_hal_get_bgblur_irq_check(ive_hal_handle *handle, IVE_HAL_IRQ_MASK mask);

u16 ive_hal_get_irq(ive_hal_handle *handle);

void ive_hal_set_operation(ive_hal_handle *handle, IVE_IOC_OP_TYPE op_type);

void ive_hal_set_images(ive_hal_handle *handle, ive_ioc_config *config);

void ive_hal_set_bgblur_images(ive_hal_handle *handle, ive_ioc_config *config);

void ive_hal_set_op_params(ive_hal_handle *pstHandle, ive_ioc_config *pstConfig);

void ive_hal_set_coeff_bgblur(ive_hal_handle *handle, ive_ioc_coeff_bgblur *coeff);

void ive_hal_set_burst(ive_hal_handle *handle);

void ive_hal_start(ive_hal_handle *handle);

void ive_hal_start_bgblur(ive_hal_handle *handle);

void ive_hal_sw_reset(ive_hal_handle *handle);

void ive_hal_mcm_busy_on_off(ive_hal_handle *handle, u8 u8Enable);

void ive_hal_bgblur_mcm_busy_on_off(ive_hal_handle *handle, u8 u8Enable);

void ive_hal_padding_mode_set(ive_hal_handle *handle, int padding_mode);

IVE_HAL_RET_E ive_hal_get_check_params(IVE_IOC_OP_TYPE eOpType, IVE_CONFIG_WH_CHECK_E *peCheckFlag, u16 *pu16MaxW, u16 *pu16MaxH, u16 *pu16MinW, u16 *pu16MinH);

void ive_hal_reg_dump(ss_phys_addr_t u64BankBase);

#endif
