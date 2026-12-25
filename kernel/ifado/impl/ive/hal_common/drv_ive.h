#ifndef _IMPL_IVE_HAL_COMMON_DRV_IVE_H_
#define _IMPL_IVE_HAL_COMMON_DRV_IVE_H_

#include "cam_os_wrapper.h"
#include "drv_ive_datatype.h"
#include "drv_ive_st.h"

IVE_DRV_STATE ive_drv_isr_handler(int irq, ive_drv_handle *handle);

ive_file_data *drv_ive_extract_request(ive_drv_handle *handle);

void drv_ive_extract_request_by_chn(ive_drv_handle *handle, ive_file_data *file_data);

int ive_drv_init(ive_drv_handle *handle, ss_phys_addr_t *u64BankBase);

void ive_drv_release(ive_drv_handle *handle);

IVE_IOC_ERROR ive_drv_process(ive_drv_handle *handle, ive_file_data *file_data);

void ive_drv_post_process(ive_drv_handle *handle);

ive_file_data *ive_drv_pre_process(ive_drv_handle *handle);

void ive_drv_reset(ive_drv_handle *handle);

#endif
