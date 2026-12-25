#ifndef _IMPL_IVE_HAL_COMMON_DRV_IVE_CLK_H_
#define _IMPL_IVE_HAL_COMMON_DRV_IVE_CLK_H_

#include "cam_os_wrapper.h"
#include "drv_ive_datatype.h"

int drv_ive_clock_init(ive_dev_data *dev_data);

void drv_ive_clock_release(ive_dev_data *dev_data);

int drv_ive_clock_enable(ive_dev_data *dev_data);

void drv_ive_clock_disable(ive_dev_data *dev_data);

#endif
