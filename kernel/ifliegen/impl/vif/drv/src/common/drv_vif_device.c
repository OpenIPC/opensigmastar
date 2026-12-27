#include "cam_os_wrapper.h"
#include "hal_vif_datatype_pub.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "hal_vif_datatype.h"
#include "drv_vif_common.h"
#include "drv_vif_datatype.h"
#include "drv_vif_subdev.h"
#include "drv_vif_device.h"
#include "drv_vif_log.h"
#include "vif_macros.h"

const char *g_dev2str[] = {"chn", "afifo", "pipe", "wdma", "isp", "scl", "sta"};

const char *DRV_VIF_Dev2Str(VifDeviceType_e dev_type)
{
    return g_dev2str[dev_type];
}

s32 DRV_VIF_DeviceCreate(VifDevice_t *vif_dev)
{
    if (!vif_dev)
        return -1;

    CamOsSpinInit(&vif_dev->lock);
    CAM_OS_INIT_LIST_HEAD(&vif_dev->subdevs);
    vif_dev->device_type = E_VIF_DEVICE_TYPE_MAX;
    vif_dev->device_num  = 0;
    return 0;
}

void DRV_VIF_DeviceRelese(VifDevice_t *vif_dev)
{
    CamOsSpinDeinit(&vif_dev->lock);
}

s32 DRV_VIF_DeviceInit(VifDevice_t *vif_dev)
{
    VifSubdev_t *sd = NULL;

    CAM_OS_LIST_FOR_EACH_ENTRY(sd, &vif_dev->subdevs, list_node)
    {
        if (sd->ops->core->init(sd))
            return -1;
    }
    return 0;
}

void DRV_VIF_DeviceDeinit(VifDevice_t *vif_dev)
{
    VifSubdev_t *sd = NULL;

    CAM_OS_LIST_FOR_EACH_ENTRY(sd, &vif_dev->subdevs, list_node)
    {
        sd->ops->core->deinit(sd);
    }
}

s32 DRV_VIF_DeviceRegisterSubdev(VifDevice_t *vif_dev, VifSubdev_t *sd)
{
    sd->owner = vif_dev;
    vif_dev->device_num++;
    CAM_OS_LIST_ADD_TAIL(&sd->list_node, &vif_dev->subdevs);
    return 0;
}

s32 DRV_VIF_DeviceUnregisterSubdev(VifDevice_t *vif_dev, VifSubdev_t *sd)
{
    if (!vif_dev->device_num)
    {
        VIF_DRV_MSG("[%s] subdev %s %d call Unregister before register!!!\n", __func__, DRV_VIF_Dev2Str(vif_dev->device_type),
                    sd->subdev_id);
        return 0;
    }
    CAM_OS_LIST_DEL(&sd->list_node);
    vif_dev->device_num--;
    return 0;
}

VifSubdev_t *DRV_VIF_DeviceGetSubdev(VifDevice_t *vif_dev, u32 subdev_id)
{
    VifSubdev_t *sd = NULL;

    CAM_OS_LIST_FOR_EACH_ENTRY(sd, &vif_dev->subdevs, list_node)
    {
        if (sd->subdev_id == subdev_id)
            return sd;
    }
    return NULL;
}
