#ifndef _IMPL_VIF_DRV_INC_DRV_VIF_DEVTREE_H_
#define _IMPL_VIF_DRV_INC_DRV_VIF_DEVTREE_H_

#include "../../hal/pub/hal_vif_datatype_pub.h"
#include "cam_os_wrapper.h"
#include "drv_vif_subdev.h"

s32 DRV_VIF_DevtreeCreate(void);

void DRV_VIF_DevtreeRelease(void);

u32 DRV_VIF_GetModRefCnt(void);

VifDevice_t *DRV_VIF_GetDevHandle(VifDeviceType_e dev_type);

VifSubdev_t *DRV_VIF_GetSubDevHandle(VifDeviceType_e dev_type, u32 subdev_id);

#endif
