#ifndef _DRV_VIF_DEVICE_H_
#define _DRV_VIF_DEVICE_H_

typedef struct VifDevice_s VifDevice_t;
typedef struct VifSubdev_s VifSubdev_t;
struct CamOsListHead_t;

#include "cam_os_wrapper.h"
#include "drv_vif_subdev.h"
#include "hal_vif_datatype_pub.h"

typedef struct VifSubdev_s VifSubdev_t;

struct VifDevice_s
{
    struct CamOsListHead_t subdevs;
    VifDeviceType_e device_type;
    CamOsSpinlock_t lock;
    u32 device_num;
};

typedef struct VifDevice_s VifDevice_t;

s32 DRV_VIF_DeviceCreate(VifDevice_t *vifDev);

void DRV_VIF_DeviceRelese(VifDevice_t *vifDev);

s32 DRV_VIF_DeviceInit(VifDevice_t *vifDev);

void DRV_VIF_DeviceDeinit(VifDevice_t *vifDev);

s32 DRV_VIF_DeviceRegisterSubdev(VifDevice_t *vifDev, VifSubdev_t *sd);

s32 DRV_VIF_DeviceUnregisterSubdev(VifDevice_t *vifDev, VifSubdev_t *sd);

VifSubdev_t *DRV_VIF_DeviceGetSubdev(VifDevice_t *vifDev, u32 subdev_id);


const char *DRV_VIF_Dev2Str(VifDeviceType_e dev_type);

#endif
