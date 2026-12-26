#ifndef _IMPL_VIF_DRV_INC_DRV_VIF_DEVICE_H_
#define _IMPL_VIF_DRV_INC_DRV_VIF_DEVICE_H_

#include "../../hal/pub/hal_vif_datatype_pub.h"
#include "cam_os_wrapper.h"
#include "drv_vif_subdev.h"

struct CamOsListHead_t;
struct VifSubdev_s;

typedef struct VifSubdev_s VifSubdev_t;

struct VifDevice_s
{
    struct CamOsListHead_t subdevs;
    VifDeviceType_e device_type;
    CamOsSpinlock_t lock;
    u32 device_num;
};

typedef struct VifDevice_s VifDevice_t;

s32 DRV_VIF_DEVICE_Create(VifDevice_t *vif_dev);

void DRV_VIF_DEVICE_Relese(VifDevice_t *vif_dev);

s32 DRV_VIF_DEVICE_Init(VifDevice_t *vif_dev);

void DRV_VIF_DEVICE_Deinit(VifDevice_t *vif_dev);

s32 DRV_VIF_DEVICE_RegisterSubdev(VifDevice_t *vif_dev, VifSubdev_t *sd);

s32 DRV_VIF_DEVICE_UnregisterSubdev(VifDevice_t *vif_dev, VifSubdev_t *sd);

VifSubdev_t *DRV_VIF_DEVICE_GetSubdev(VifDevice_t *vif_dev, u32 subdev_id);

const char *VIF_DEV2STR(VifDeviceType_e dev_type);

#endif
