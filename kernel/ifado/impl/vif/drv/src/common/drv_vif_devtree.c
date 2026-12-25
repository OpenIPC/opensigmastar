#include "../../inc/drv_vif_subdev.h"
#include "../../inc/drv_vif_device.h"
#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "../../../hal/pub/hal_vif_datatype_pub.h"
#include "../../../hal/chip/ifado/hal_vif_datatype.h"
#include "../../inc/drv_vif_common.h"
#include "../../pub/drv_vif_datatype.h"
#include "../../inc/drv_vif_event.h"
#include "../../inc/drv_vif_link.h"
#include "../../../hal/pub/hal_vif_if.h"
#include "../../inc/drv_vif_devtree.h"

typedef struct
{
    u32 refcnt;
    VifDevice_t *vif_dev[E_VIF_DEVICE_TYPE_MAX];
} vif_mod_t;

vif_mod_t *mod;

static void DRV_VIF_SUBDEV_SetId(VifSubdev_t *sd, u32 id)
{
    sd->subdev_id = id;
}

static void DRV_VIF_DEVICE_SetType(VifDevice_t *vif_dev, VifDeviceType_e dev_type)
{
    vif_dev->device_type = dev_type;
}

static void _DRV_VIF_DevTreeSubdevCreate(VifDevice_t *dev)
{
    u32 i;
    u32 num = HAL_VIF_IF_GetDevNum(dev->device_type);

    for (i = 0; i < num; i++)
    {
        VifSubdev_t *sd = CamOsMemAlloc(sizeof(VifSubdev_t));

        DRV_VIF_SubdevCeate(sd);
        DRV_VIF_SUBDEV_SetId(sd, i);
        DRV_VIF_DEVICE_RegisterSubdev(dev, sd);
        DRV_VIF_SUBDEV_Init(sd);
    }
}

static void _DRV_VIF_DevTreeSubdevRelease(VifDevice_t *dev)
{
    VifSubdev_t *sd, *tmp;

    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(sd, tmp, &dev->subdevs, list_node)
    {
        DRV_VIF_SUBDEV_DeInit(sd);
        DRV_VIF_DEVICE_UnregisterSubdev(dev, sd);
        DRV_VIF_SubdevRelease(sd);
        CamOsMemRelease(sd);
    }
}

static void _DRV_VIF_DevTreeInit(void)
{
    VifDeviceType_e type;

    HAL_VIF_IF_Init();
    for (type = E_VIF_DEVICE_TYPE_CHN; type < E_VIF_DEVICE_TYPE_MAX; type++)
    {
        VifDevice_t *dev = CamOsMemAlloc(sizeof(VifDevice_t));

        if (!dev)
            return;
        DRV_VIF_DEVICE_Create(dev);
        DRV_VIF_DEVICE_SetType(dev, type);
        mod->vif_dev[type] = dev;
        _DRV_VIF_DevTreeSubdevCreate(dev);
    }
}

static void _DRV_VIF_DevTreeDeinit(void)
{
    VifDeviceType_e type;

    for (type = E_VIF_DEVICE_TYPE_CHN; type < E_VIF_DEVICE_TYPE_MAX; type++)
    {
        _DRV_VIF_DevTreeSubdevRelease(mod->vif_dev[type]);
        DRV_VIF_DEVICE_Relese(mod->vif_dev[type]);
        CamOsMemRelease(mod->vif_dev[type]);
    }
    HAL_VIF_IF_DeInit();
}

s32 DRV_VIF_DevtreeCreate(void)
{
    if (!mod)
    {
        mod = CamOsMemAlloc(sizeof(vif_mod_t));
        if (!mod)
            return -1;
        CamOsMemset(mod, 0, sizeof(vif_mod_t));
        _DRV_VIF_DevTreeInit();
        DRV_VIF_LinkInit();
        DRV_VIF_EventInit();
        mod->refcnt = 1;
    }
    return 0;
}

void DRV_VIF_DevtreeRelease(void)
{
    DRV_VIF_EventDeInit();
    DRV_VIF_LinkDeInit();
    _DRV_VIF_DevTreeDeinit();
    CamOsMemRelease(mod);
    mod = NULL;
}

u32 DRV_VIF_GetModRefCnt(void)
{
    return mod ? mod->refcnt : 0;
}

VifDevice_t *DRV_VIF_GetDevHandle(VifDeviceType_e dev_type)
{
    return mod ? mod->vif_dev[dev_type] : NULL;
}

VifSubdev_t *DRV_VIF_GetSubDevHandle(VifDeviceType_e dev_type, u32 subdev_id)
{
    return mod ? DRV_VIF_DEVICE_GetSubdev(mod->vif_dev[dev_type], subdev_id) : NULL;
}
