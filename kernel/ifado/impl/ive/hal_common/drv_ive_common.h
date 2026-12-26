#ifndef _IMPL_IVE_HAL_COMMON_DRV_IVE_COMMON_H_
#define _IMPL_IVE_HAL_COMMON_DRV_IVE_COMMON_H_

#include "drv_ive_datatype.h"

void drv_ive_isr_post_proc(void *pDevData);

void drv_ive_isr(u32 irq, void *data);

void drv_ive_reset_status(ive_file_data *file_data);

#endif
