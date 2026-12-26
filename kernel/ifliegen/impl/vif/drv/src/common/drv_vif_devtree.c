#include "drv_vif_subdev.h"
#include "drv_vif_device.h"
#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "hal_vif_datatype_pub.h"
#include "hal_vif_datatype.h"
#include "drv_vif_common.h"
#include "drv_vif_datatype.h"
#include "drv_vif_event.h"
#include "drv_vif_link.h"
#include "hal_vif_if.h"
#include "hal_vif_interrupt.h"
#include "hal_vif_wdma.h"
#include "drv_vif_log.h"
#include "drv_vif_utils.h"
#include "drv_vif_devtree.h"
#include "vif_macros.h"

typedef struct
{
    u32 refcnt;
    VifDevice_t *vifDev[E_VIF_DEVICE_TYPE_MAX];
} Vifmod_t;

Vifmod_t *gp_mod;

static void _DRV_VIF_SubdevSetId(VifSubdev_t *sd, u32 id)
{
    sd->subdev_id = id;
}

static void _DRV_VIF_DeviceSetType(VifDevice_t *vif_dev, VifDeviceType_e dev_type)
{
    vif_dev->device_type = dev_type;
}

static s32 _DRV_VIF_DevTreeSubdevCreate(VifDevice_t *dev)
{
    u32 i;
    u32 num = HAL_VIF_IfGetDevNum(dev->device_type);

    for (i = 0; i < num; i++)
    {
        VifSubdev_t *sd = CamOsMemAlloc(sizeof(VifSubdev_t));

        if (!sd)
        {
            VIF_DRV_ERR("mem alloc failed !!!\n");
            return -1;
        }
        DRV_VIF_SubdevCeate(sd);
        _DRV_VIF_SubdevSetId(sd, i);
        DRV_VIF_DeviceRegisterSubdev(dev, sd);
        if (DRV_VIF_SubdevInit(sd))
        {
            DRV_VIF_DeviceUnregisterSubdev(dev, sd);
            DRV_VIF_SubdevRelease(sd);
            CamOsMemRelease(sd);
            return -1;
        }
    }
    return 0;
}

static void _DRV_VIF_DevTreeSubdevRelease(VifDevice_t *dev)
{
    VifSubdev_t *sd, *tmp;

    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(sd, tmp, &dev->subdevs, list_node)
    {
        DRV_VIF_SubdevDeInit(sd);
        DRV_VIF_DeviceUnregisterSubdev(dev, sd);
        DRV_VIF_SubdevRelease(sd);
        CamOsMemRelease(sd);
    }
}

s32 DRV_VIF_HwInit(void)
{
    HAL_VIF_IfStaWdmaCfg();
    HAL_VIF_WdmaIrqClkEn(1);
    HAL_VIF_IspDmaMaskIntAll();
    return 0;
}

s32 DRV_VIF_HwDeInit(void)
{
    HAL_VIF_WdmaIrqClkEn(0);
    return 0;
}

static s32 _DRV_VIF_DevTreeInit(void)
{
    VifDeviceType_e type;

    for (type = E_VIF_DEVICE_TYPE_CHN; type < E_VIF_DEVICE_TYPE_MAX; type++)
    {
        VifDevice_t *dev = CamOsMemAlloc(sizeof(VifDevice_t));

        if (!dev)
            return -1;
        DRV_VIF_DeviceCreate(dev);
        _DRV_VIF_DeviceSetType(dev, type);
        gp_mod->vifDev[type] = dev;
        if (_DRV_VIF_DevTreeSubdevCreate(dev))
            return -1;
    }
    return 0;
}

static void _DRV_VIF_DevTreeDeinit(void)
{
    VifDeviceType_e type;

    for (type = E_VIF_DEVICE_TYPE_CHN; type < E_VIF_DEVICE_TYPE_MAX; type++)
    {
        if (!gp_mod->vifDev[type])
            continue;
        _DRV_VIF_DevTreeSubdevRelease(gp_mod->vifDev[type]);
        DRV_VIF_DeviceRelese(gp_mod->vifDev[type]);
        CamOsMemRelease(gp_mod->vifDev[type]);
    }
    HAL_VIF_IfDeInit();
}

s32 DRV_VIF_DevtreeCreate(void)
{
    if (!gp_mod)
    {
        gp_mod = CamOsMemAlloc(sizeof(Vifmod_t));
        if (!gp_mod)
            return -1;
        CamOsMemset(gp_mod, 0, sizeof(Vifmod_t));
        if (HAL_VIF_IfInit())
            goto HAL_FAIL;
        if (_DRV_VIF_DevTreeInit() || DRV_VIF_LinkInit())
            goto TREE_FAIL;
        if (DRV_VIF_EventInit())
            goto EVENT_FAIL;
    }
    gp_mod->refcnt++;
    return 0;

EVENT_FAIL:
    DRV_VIF_LinkDeInit();
TREE_FAIL:
    _DRV_VIF_DevTreeDeinit();
HAL_FAIL:
    CamOsMemRelease(gp_mod);
    gp_mod = NULL;
    return -1;
}

void DRV_VIF_DevtreeRelease(void)
{
    if (!gp_mod || --gp_mod->refcnt)
        return;
    DRV_VIF_EventDeInit();
    DRV_VIF_LinkDeInit();
    _DRV_VIF_DevTreeDeinit();
    CamOsMemRelease(gp_mod);
    gp_mod = NULL;
}

u32 DRV_VIF_GetModRefCnt(void)
{
    return gp_mod ? gp_mod->refcnt : 0;
}

VifDevice_t *DRV_VIF_GetDevHandle(VifDeviceType_e dev_type)
{
    return gp_mod ? gp_mod->vifDev[dev_type] : NULL;
}

VifSubdev_t *DRV_VIF_GetSubDevHandle(VifDeviceType_e dev_type, u32 subdev_id)
{
    return gp_mod ? DRV_VIF_DeviceGetSubdev(gp_mod->vifDev[dev_type], subdev_id) : NULL;
}
