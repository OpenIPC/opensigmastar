#ifndef _DRV_VIF_DEVTREE_H_
#define _DRV_VIF_DEVTREE_H_

typedef struct VifDevice_s VifDevice_t;
typedef struct VifSubdev_s VifSubdev_t;

#include "cam_os_wrapper.h"
#include "hal_vif_datatype_pub.h"

s32 DRV_VIF_DevtreeCreate(void);

void DRV_VIF_DevtreeRelease(void);

s32 DRV_VIF_HwInit(void);

s32 DRV_VIF_HwDeInit(void);

u32 DRV_VIF_GetModRefCnt(void);

VifDevice_t *DRV_VIF_GetDevHandle(VifDeviceType_e devType);

VifSubdev_t *DRV_VIF_GetSubDevHandle(VifDeviceType_e devType, u32 subdev_id);

#endif
