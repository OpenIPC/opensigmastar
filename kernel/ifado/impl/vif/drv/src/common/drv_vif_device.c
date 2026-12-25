#include "cam_os_wrapper.h"
#include "../../../hal/pub/hal_vif_datatype_pub.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "../../../hal/chip/ifado/hal_vif_datatype.h"
#include "../../inc/drv_vif_common.h"
#include "../../pub/drv_vif_datatype.h"
#include "../../inc/drv_vif_subdev.h"
#include "../../inc/drv_vif_device.h"

const char *g_dev2str[6] = {"chn", "afifo", "pipe", "wdma", "isp", "scl"};

const char *VIF_DEV2STR(VifDeviceType_e dev_type)
{
    return g_dev2str[dev_type];
}

s32 DRV_VIF_DEVICE_Create(VifDevice_t *vif_dev)
{
    if (!vif_dev)
        return -1;

    CamOsSpinInit(&vif_dev->lock);
    CAM_OS_INIT_LIST_HEAD(&vif_dev->subdevs);
    vif_dev->device_type = E_VIF_DEVICE_TYPE_MAX;
    vif_dev->device_num  = 0;
    return 0;
}

void DRV_VIF_DEVICE_Relese(VifDevice_t *vif_dev)
{
    CamOsSpinDeinit(&vif_dev->lock);
}

s32 DRV_VIF_DEVICE_Init(VifDevice_t *vif_dev)
{
    VifSubdev_t *sd = NULL;

    CAM_OS_LIST_FOR_EACH_ENTRY(sd, &vif_dev->subdevs, list_node)
    {
        sd->ops->core->init(sd);
    }
    return 0;
}

void DRV_VIF_DEVICE_Deinit(VifDevice_t *vif_dev)
{
    VifSubdev_t *sd = NULL;

    CAM_OS_LIST_FOR_EACH_ENTRY(sd, &vif_dev->subdevs, list_node)
    {
        sd->ops->core->deinit(sd);
    }
}

s32 DRV_VIF_DEVICE_RegisterSubdev(VifDevice_t *vif_dev, VifSubdev_t *sd)
{
    sd->owner = vif_dev;
    vif_dev->device_num++;
    CAM_OS_LIST_ADD_TAIL(&sd->list_node, &vif_dev->subdevs);
    return 0;
}

s32 DRV_VIF_DEVICE_UnregisterSubdev(VifDevice_t *vif_dev, VifSubdev_t *sd)
{
    CAM_OS_LIST_DEL(&sd->list_node);
    vif_dev->device_num--;
    return 0;
}

VifSubdev_t *DRV_VIF_DEVICE_GetSubdev(VifDevice_t *vif_dev, u32 subdev_id)
{
    VifSubdev_t *sd = NULL;

    CAM_OS_LIST_FOR_EACH_ENTRY(sd, &vif_dev->subdevs, list_node)
    {
        if (sd->subdev_id == subdev_id)
            return sd;
    }
    return NULL;
}
