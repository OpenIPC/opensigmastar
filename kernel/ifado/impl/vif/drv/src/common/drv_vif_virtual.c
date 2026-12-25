#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "../../../hal/pub/hal_vif_datatype_pub.h"
#include "../../inc/drv_vif_common.h"
#include "../../pub/drv_vif_datatype.h"
#include "../../inc/drv_vif_subdev.h"
#include "../../inc/drv_vif_device.h"
#include "../../inc/drv_vif_link.h"
#include "../../inc/drv_vif_devtree.h"
#include "../../inc/drv_vif_log.h"
#include "../../inc/drv_vif_utils.h"
#include "../../inc/drv_vif_virtual.h"
#include "../../../hal/chip/ifado/hal_vif.h"

typedef struct
{
    u32 offset : 8;
    u32 : 24;
    u32 mask : 16;
    u32 : 16;
} camdriver_gpio_reg_cfg_t;

s32 camdriver_gpio_get_reg_cfg(u8 chip, u32 gpio, camdriver_gpio_reg_cfg_t *cfg);

typedef struct
{
    u32 input_map[2];
    u32 chn_map[8];
    u32 output_map[4];
    vif_virt_list_t chn_list[VIF_VIRT_CHN_MAX];
    struct CamOsListHead_t switch_list;
} VifVirtHandle_t;

static VifVirtHandle_t g_virt;

static void _DRV_VIF_VirtCalcKey(vif_virt_list_t *list)
{
    VifVirtSwitchItem_t *item;
    u32 shift = 0;
    u64 key   = 0;

    CAM_OS_LIST_FOR_EACH_ENTRY(item, &list->check_list, list_node)
    {
        key <<= shift;
        switch (item->type)
        {
            case E_VIF_VIRT_SWITCH_GPIO:
            case E_VIF_VIRT_SWITCH_FIFO_MUX:
                key |= (u8)item->cmd.value;
                key |= (u16)(item->cmd.id << 8);
                break;
            default:
                break;
        }
        shift += 16;
    }
    list->check_key = key;
}

static s32 _DRV_VIF_VirtFindChnByKey(vif_virt_list_t *list, u32 *virt_chn_id)
{
    u32 i;

    _DRV_VIF_VirtCalcKey(list);
    for (i = 0; i < VIF_VIRT_CHN_MAX; i++)
    {
        if (g_virt.chn_list[i].check_key && g_virt.chn_list[i].check_key == list->check_key)
        {
            *virt_chn_id = i;
            return 0;
        }
    }
    return -1;
}

static s32 _DRV_VIF_VirtAddSwitchItem(u32 virt_chn_id, VifVirtSwitchType_e type, VifVirtSwitchCmd_t cmd)
{
    vif_virt_list_t *list     = &g_virt.chn_list[virt_chn_id];
    VifVirtSwitchItem_t *item = CamOsMemAlloc(sizeof(VifVirtSwitchItem_t));

    if (!item)
        return -1;
    item->type = type;
    CamOsMemcpy(&item->cmd, &cmd, sizeof(VifVirtSwitchCmd_t));
    CAM_OS_LIST_ADD_TAIL(&item->list_node, &list->check_list);
    _DRV_VIF_VirtCalcKey(list);
    return 0;
}

s32 DRV_VIF_VirtInit(void)
{
    u32 i;

    for (i = 0; i < VIF_VIRT_CHN_MAX; i++)
    {
        g_virt.chn_list[i].check_key = 0;
        CAM_OS_INIT_LIST_HEAD(&g_virt.chn_list[i].check_list);
    }
    CAM_OS_INIT_LIST_HEAD(&g_virt.switch_list);

    for (i = 0; i < 8; i++)
    {
        VifSubdev_t *sd  = DRV_VIF_GetSubDevHandle(E_VIF_DEVICE_TYPE_CHN, i);
        chn_params *priv = sd->subdev_priv;

        priv->virt_list.check_key = 0;
        CAM_OS_INIT_LIST_HEAD(&priv->virt_list.check_list);
    }
    return 0;
}

void DRV_VIF_VirtDeInit(void)
{
    VifVirtSwitchItem_t *item, *tmp;
    VifVirtChnItem_t *chn, *chn_tmp;
    u32 i;

    for (i = 0; i < 8; i++)
    {
        VifSubdev_t *sd  = DRV_VIF_GetSubDevHandle(E_VIF_DEVICE_TYPE_CHN, i);
        chn_params *priv = sd->subdev_priv;

        g_virt.chn_list[i].check_key = 0;
        priv->virt_list.check_key    = 0;

        if (!CAM_OS_LIST_EMPTY(&g_virt.chn_list[i].check_list))
        {
            CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(item, tmp, &g_virt.chn_list[i].check_list, list_node)
            {
                if (item->type)
                {
                    CAM_OS_LIST_DEL(&item->list_node);
                    CamOsMemRelease(item);
                }
            }
        }
        if (!CAM_OS_LIST_EMPTY(&priv->virt_list.check_list))
        {
            CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(item, tmp, &priv->virt_list.check_list, list_node)
            {
                CAM_OS_LIST_DEL(&item->list_node);
                CamOsMemRelease(item);
            }
        }
    }

    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(chn, chn_tmp, &g_virt.switch_list, list_node)
    {
        CAM_OS_LIST_DEL(&chn->list_node);
        CamOsMemRelease(chn);
    }
}

s32 DRV_VIF_VirtAddChSwitchListItem(u32 chn_id)
{
    VifVirtChnItem_t *item = CamOsMemAlloc(sizeof(VifVirtChnItem_t));

    if (!item)
        return -1;
    item->chn_id = chn_id;
    CAM_OS_LIST_ADD_TAIL(&item->list_node, &g_virt.switch_list);
    return 0;
}

s32 DRV_VIF_VirtAddInputMapItem(u32 virt_input_id, u32 phy_input_id)
{
    u32 chn_id = virt_input_id * 4;

    if (virt_input_id >= VIF_VIRT_INPUT_MAX || phy_input_id >= 2)
        return -1;

    g_virt.input_map[phy_input_id] |= 1 << virt_input_id;
    g_virt.chn_map[phy_input_id * 4] |= 1 << chn_id;
    if (DRV_VIF_GetLogLv() & 1)
        CamOsPrintf("[VIF] input %d map to phy input %d", virt_input_id, phy_input_id);
    DRV_VIF_VirtAddChSwitchListItem(chn_id);
    return 0;
}

s32 DRV_VIF_VirtAddGpioSwitchItem(u32 virt_chn_id, u32 gpio, u32 level)
{
    VifVirtSwitchCmd_t cmd = {gpio, level};

    return _DRV_VIF_VirtAddSwitchItem(virt_chn_id, E_VIF_VIRT_SWITCH_GPIO, cmd);
}

s32 DRV_VIF_VirtAddFifoMuxSwitchItem(u32 virt_chn_id, u32 afifo_id, u32 phy_chn_id)
{
    VifVirtSwitchCmd_t cmd = {afifo_id, phy_chn_id};

    return _DRV_VIF_VirtAddSwitchItem(virt_chn_id, E_VIF_VIRT_SWITCH_FIFO_MUX, cmd);
}

s32 DRV_VIF_VirtCheckListAddExternalCmd(u32 virt_chn_id, u32 phy_chn_id)
{
    VifSubdev_t *sd  = DRV_VIF_GetSubDevHandle(E_VIF_DEVICE_TYPE_CHN, phy_chn_id);
    chn_params *priv = sd->subdev_priv;
    VifVirtSwitchItem_t *item, *copy;

    CAM_OS_LIST_FOR_EACH_ENTRY(item, &g_virt.chn_list[virt_chn_id].check_list, list_node)
    {
        copy = CamOsMemAlloc(sizeof(VifVirtSwitchItem_t));
        if (!copy)
            return -1;
        copy->type = item->type;
        CamOsMemcpy(&copy->cmd, &item->cmd, sizeof(VifVirtSwitchCmd_t));
        CAM_OS_LIST_ADD_TAIL(&copy->list_node, &priv->virt_list.check_list);
    }
    return 0;
}

s32 DRV_VIF_VirtCheckListAddFifoMuxCmd(u32 phy_chn_id, u32 afifo_id)
{
    VifSubdev_t *sd           = DRV_VIF_GetSubDevHandle(E_VIF_DEVICE_TYPE_CHN, phy_chn_id);
    chn_params *priv          = sd->subdev_priv;
    VifVirtSwitchItem_t *item = CamOsMemAlloc(sizeof(VifVirtSwitchItem_t));
    VifVirtSwitchItem_t *pos;

    if (!item)
        return -1;
    item->type      = E_VIF_VIRT_SWITCH_FIFO_MUX;
    item->cmd.id    = afifo_id;
    item->cmd.value = phy_chn_id;

    CAM_OS_LIST_FOR_EACH_ENTRY(pos, &priv->virt_list.check_list, list_node)
    {
        if (pos->type == E_VIF_VIRT_SWITCH_FIFO_MUX && pos->cmd.id == afifo_id)
        {
            CamOsMemRelease(item);
            return 0;
        }
    }
    CAM_OS_LIST_ADD_TAIL(&item->list_node, &priv->virt_list.check_list);
    return 0;
}

s32 DRV_VIF_VirtCheckListUpdate(VifSubdev_t *chn_sd)
{
    chn_params *priv = chn_sd->subdev_priv;
    VifVirtSwitchItem_t *item;

    if (CAM_OS_LIST_EMPTY(&priv->virt_list.check_list))
        return -1;

    CAM_OS_LIST_FOR_EACH_ENTRY(item, &priv->virt_list.check_list, list_node)
    {
        switch (item->type)
        {
            case E_VIF_VIRT_SWITCH_GPIO:
            {
                camdriver_gpio_reg_cfg_t cfg;

                if (camdriver_gpio_get_reg_cfg(0, item->cmd.id, &cfg))
                {
                    item->cmd.value = 0xFF;
                    break;
                }
                HAL_VIF_GpioRead(cfg.offset, cfg.mask, &item->cmd.value);
                break;
            }
            case E_VIF_VIRT_SWITCH_FIFO_MUX:
            {
                VifSubdev_t *sd = DRV_VIF_GetSubDevHandle(E_VIF_DEVICE_TYPE_AFIFO, item->cmd.id);

                sd->ops->afifo->g_chn_sel(sd, &item->cmd.value);
                break;
            }
            default:
                break;
        }
    }
    return 0;
}

s32 DRV_VIF_VirtGpioSelectWM(VifCmdqIf_t *handle, u32 gpio, u32 level)
{
    camdriver_gpio_reg_cfg_t cfg;

    if (gpio == 0xFF)
        return -1;
    if (camdriver_gpio_get_reg_cfg(0, gpio, &cfg))
        return -1;
    HAL_VIF_GpioSelectWM(handle, cfg.offset, cfg.mask, level);
    return 0;
}

u32 DRV_VIF_VirtGetCurRealtimeChn(u32 phy_chn_id)
{
    VifSubdev_t *sd = DRV_VIF_GetSubDevHandle(E_VIF_DEVICE_TYPE_CHN, phy_chn_id);
    u32 chn_id      = phy_chn_id;

    if (sd->owner->device_type == E_VIF_DEVICE_TYPE_CHN)
    {
        chn_params *priv;

        DRV_VIF_VirtCheckListUpdate(sd);
        priv = sd->subdev_priv;
        if (_DRV_VIF_VirtFindChnByKey(&priv->virt_list, &chn_id))
            chn_id = sd->subdev_id;
    }
    return chn_id;
}

s32 DRV_VIF_VirtGetNextRealtimeChn(u32 virt_chn_id, u32 *next_chn_id)
{
    VifVirtChnItem_t *item, *next;

    *next_chn_id = virt_chn_id;
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(item, next, &g_virt.switch_list, list_node)
    {
        if (item->chn_id == virt_chn_id)
        {
            *next_chn_id = next->chn_id;
            if (CAM_OS_LIST_IS_LAST(&item->list_node, &g_virt.switch_list))
                *next_chn_id = CAM_OS_LIST_ENTRY(next->list_node.pNext, VifVirtChnItem_t, list_node)->chn_id;
        }
    }
    return 0;
}

u32 DRV_VIF_VirtInputIdTransToPhyId(u32 virt_input_id)
{
    u32 i;

    for (i = 0; i < 2; i++)
    {
        if (g_virt.input_map[i] & (1 << virt_input_id))
            return i;
    }
    return virt_input_id;
}

u32 DRV_VIF_InputIdTransToFristVirtId(u32 phy_input_id)
{
    u32 map = g_virt.input_map[phy_input_id];
    u32 i   = 0;

    while (map)
    {
        if (map & 1)
            return i;
        map >>= 1;
        i++;
    }
    return phy_input_id;
}

u32 DRV_VIF_VirtChnIdTransToPhyId(u32 virt_chn_id)
{
    return DRV_VIF_VirtInputIdTransToPhyId(virt_chn_id / 4) * 4 + virt_chn_id % 4;
}

u32 DRV_VIF_ChnIdTransToFristVirtChId(u32 phy_chn_id)
{
    return DRV_VIF_InputIdTransToFristVirtId(phy_chn_id / 4) * 4 + phy_chn_id % 4;
}

u32 DRV_VIF_VirtOutputIdTransToPhyId(u32 virt_output_id)
{
    if (virt_output_id > 2)
        return DRV_VIF_LinkGetOutputIdBySubdev(DRV_VIF_GetSubDevHandle(E_VIF_DEVICE_TYPE_REAL_ISP, 0));
    return virt_output_id;
}

s32 DRV_VIF_VirtSwitchRealtimeWorkCh(u32 IspDevId, void *pCmdqIfHnd, u32 ispPipeId, u32 VifChnId)
{
    VifSubdev_t *afifo_sd = DRV_VIF_GetSubDevHandle(E_VIF_DEVICE_TYPE_AFIFO, 0);
    VifCmdqParam_t param;
    VifVirtSwitchItem_t *item;

    if (!DRV_VIF_GetModRefCnt())
        return -1;

    param.IspDevId = IspDevId;
    CAM_OS_LIST_FOR_EACH_ENTRY(item, &g_virt.chn_list[VifChnId].check_list, list_node)
    {
        switch (item->type)
        {
            case E_VIF_VIRT_SWITCH_GPIO:
                DRV_VIF_VirtGpioSelectWM(pCmdqIfHnd, item->cmd.id, item->cmd.value);
                break;
            case E_VIF_VIRT_SWITCH_FIFO_MUX:
            {
                VifSubdev_t *chn_sd = DRV_VIF_GetSubDevHandle(E_VIF_DEVICE_TYPE_CHN, DRV_VIF_VirtChnIdTransToPhyId(VifChnId));

                if (chn_sd)
                    afifo_sd->ops->afifo->s_chn_sel(afifo_sd, chn_sd, pCmdqIfHnd, &param);
                break;
            }
            default:
                break;
        }
    }
    return 0;
}
