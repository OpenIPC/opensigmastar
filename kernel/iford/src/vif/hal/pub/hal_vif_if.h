#ifndef _IMPL_VIF_HAL_PUB_HAL_VIF_IF_H_
#define _IMPL_VIF_HAL_PUB_HAL_VIF_IF_H_

#include "../../drv/inc/drv_vif_subdev.h"
#include "cam_os_wrapper.h"
#include "hal_vif_datatype_pub.h"

u32 HAL_VIF_IF_GetDevNum(VifDeviceType_e dev_type);

s32 HAL_VIF_IF_Init(void);

void HAL_VIF_IF_DeInit(void);

void HAL_VIF_IF_SubdevInit(VifSubdev_t *sd);

void HAL_VIF_IF_SubdevDeInit(VifSubdev_t *sd);

#endif
