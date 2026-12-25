#include "cam_os_wrapper.h"
#include "../../../hal/pub/hal_vif_datatype_pub.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "../../../hal/chip/ifado/hal_vif_datatype.h"
#include "../../inc/drv_vif_common.h"
#include "../../pub/drv_vif_datatype.h"
#include "../../inc/drv_vif_log.h"
#include "../../inc/drv_vif_subdev.h"
#include "../../inc/drv_vif_device.h"
#include "../../inc/drv_vif_link.h"
#include "../../inc/drv_vif_devtree.h"
#include "../../inc/drv_vif_event.h"

VifLinkHandle_t *g_link_handle;

s32 DRV_VIF_LinkInit(void)
{
    u32              dev_type  = 0;
    u32              output_id = 0;
    VifDevice_t *    dev       = NULL;
    VifSubdev_t *    sd        = NULL;
    VifLinkHandle_t *hnd       = NULL;
    VifOutput_t *    output    = NULL;

    hnd = CamOsMemAlloc(sizeof(VifLinkHandle_t));
    if (!hnd)
        return -1;

    output = CamOsMemAlloc(sizeof(VifOutput_t) * 3);
    if (!output)
    {
        CamOsMemRelease(hnd);
        return -1;
    }
    hnd->output_list = output;

    for (dev_type = E_VIF_DEVICE_TYPE_WDMA; dev_type < E_VIF_DEVICE_TYPE_MAX; dev_type++)
    {
        dev = DRV_VIF_GetDevHandle(dev_type);
        CAM_OS_LIST_FOR_EACH_ENTRY(sd, &dev->subdevs, list_node)
        {
            output->output_id = output_id;
            output->sd        = sd;
            output_id++;
            output++;
        }
    }
    CAM_OS_INIT_LIST_HEAD(&hnd->link_list_head);
    g_link_handle = hnd;
    return 0;
}

VifSubdev_t *DRV_VIF_LinkGetSubdevByOutputId(u32 output_id)
{
    return g_link_handle->output_list[output_id].sd;
}

u32 DRV_VIF_LinkGetOutputIdBySubdev(VifSubdev_t *sd)
{
    u32 i = 0;

    for (i = 0; i < 3; i++)
    {
        if (g_link_handle->output_list[i].sd == sd)
            break;
    }
    return i;
}

DRV_VIF_OutputType_e DRV_VIF_LinkGetOutputType(u32 output_id)
{
    switch (g_link_handle->output_list[output_id].sd->owner->device_type)
    {
        case E_VIF_DEVICE_TYPE_WDMA:
            return E_DRV_VIF_OUTPUT_TYPE_FRAME_BASE;
        case E_VIF_DEVICE_TYPE_REAL_ISP:
            return E_DRV_VIF_OUTPUT_TYPE_REAL_ISP;
        case E_VIF_DEVICE_TYPE_REAL_SCL:
            return E_DRV_VIF_OUTPUT_TYPE_REAL_SCL;
        default:
            return E_DRV_VIF_OUTPUT_TYPE_MAX;
    }
}

s32 _DRV_VIF_LinkAddPathNode(VifLink_t *link, VifDeviceType_e dev_type, u32 subdev_id, LinkPathNodeType_e node_type)
{
    VifSubdev_t *      sd   = NULL;
    VifLinkPathNode_t *node = NULL;

    sd   = DRV_VIF_DEVICE_GetSubdev(DRV_VIF_GetDevHandle(dev_type), subdev_id);
    node = CamOsMemAlloc(sizeof(VifLinkPathNode_t));
    if (!node)
        return -1;

    node->sd_node   = sd;
    node->node_type = node_type;
    CAM_OS_LIST_ADD_TAIL(&node->path_list_node, &link->path_list_head);
    return 0;
}

static s32 _DRV_VIF_LinkAfifoSelectChn(u32 *afifo_id)
{
    VifDevice_t * dev  = DRV_VIF_GetDevHandle(E_VIF_DEVICE_TYPE_AFIFO);
    VifSubdev_t * sd   = NULL;
    afifo_params *priv = NULL;

    CAM_OS_LIST_FOR_EACH_ENTRY(sd, &dev->subdevs, list_node)
    {
        if (sd->state == E_VIF_SUBDEV_STATE_READY)
        {
            priv                = sd->subdev_priv;
            priv->transfer_mode = E_VIF_AFIFO_TRANSFOR_MODE_ONE_CHN;
            priv->merge_en      = 0;
            sd->state           = E_VIF_SUBDEV_STATE_USED;
            *afifo_id           = sd->subdev_id;
            return 0;
        }
    }
    return -1;
}

s32 _DRV_VIF_CreateFrameLink(VifSubdev_t *src_sd, VifSubdev_t *dest_sd, VifLink_t *link)
{
    u32 afifo_id = 2;

    if (_DRV_VIF_LinkAddPathNode(link, src_sd->owner->device_type, src_sd->subdev_id, E_VIF_LINK_PATH_NODE_TYPE_SOURCE))
        return -1;
    if (_DRV_VIF_LinkAfifoSelectChn(&afifo_id))
        return -1;
    if (_DRV_VIF_LinkAddPathNode(link, E_VIF_DEVICE_TYPE_AFIFO, afifo_id, E_VIF_LINK_PATH_NODE_TYPE_TUNNEL))
        return -1;
    if (_DRV_VIF_LinkAddPathNode(link, E_VIF_DEVICE_TYPE_PIPE, dest_sd->subdev_id, E_VIF_LINK_PATH_NODE_TYPE_TUNNEL))
        return -1;
    if (_DRV_VIF_LinkAddPathNode(link, dest_sd->owner->device_type, dest_sd->subdev_id, E_VIF_LINK_PATH_NODE_TYPE_DEST))
        return -1;
    return 0;
}

s32 _DRV_VIF_CreateRealIspLink(VifSubdev_t *src_sd, VifSubdev_t *dest_sd, VifLink_t *link)
{
    u32         afifo_id = 2;
    isp_params *priv     = dest_sd->subdev_priv;

    if (_DRV_VIF_LinkAddPathNode(link, src_sd->owner->device_type, src_sd->subdev_id, E_VIF_LINK_PATH_NODE_TYPE_SOURCE))
        return -1;
    if (_DRV_VIF_LinkAfifoSelectChn(&afifo_id))
        return -1;
    if (_DRV_VIF_LinkAddPathNode(link, E_VIF_DEVICE_TYPE_AFIFO, afifo_id, E_VIF_LINK_PATH_NODE_TYPE_TUNNEL))
        return -1;
    if (_DRV_VIF_LinkAddPathNode(link, E_VIF_DEVICE_TYPE_PIPE, priv->vif_pipe_id, E_VIF_LINK_PATH_NODE_TYPE_TUNNEL))
        return -1;
    if (_DRV_VIF_LinkAddPathNode(link, dest_sd->owner->device_type, dest_sd->subdev_id, E_VIF_LINK_PATH_NODE_TYPE_DEST))
        return -1;
    return 0;
}

inline s32 _DRV_VIF_CreateRealSclLink(VifSubdev_t *src_sd, VifSubdev_t *dest_sd, VifLink_t *link)
{
    return -1;
}

s32 DRV_VIF_LinkDestroy(VifLink_t *link)
{
    s32                ret  = 0;
    VifLinkPathNode_t *node = NULL;
    VifLinkPathNode_t *next = NULL;

    if (CAM_OS_LIST_EMPTY_CAREFUL(&link->path_list_head))
    {
        ret = -1;
    }
    else
    {
        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(node, next, &link->path_list_head, path_list_node)
        {
            CAM_OS_LIST_DEL(&node->path_list_node);
            CamOsMemRelease(node);
        }
    }
    CAM_OS_LIST_DEL(&link->link_list_node);
    g_link_handle->link_num--;
    CamOsMemRelease(link);
    return ret;
}

void DRV_VIF_LinkDeInit(void)
{
    VifLink_t *link = NULL;
    VifLink_t *next = NULL;

    if (!CAM_OS_LIST_EMPTY(&g_link_handle->link_list_head))
    {
        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(link, next, &g_link_handle->link_list_head, link_list_node)
        {
            DRV_VIF_LinkDestroy(link);
        }
    }
    CamOsMemRelease(g_link_handle->output_list);
    CamOsMemRelease(g_link_handle);
}

VifLink_t *DRV_VIF_FindLinkBySubdev(VifSubdev_t *sd)
{
    VifLink_t *        link = NULL;
    VifLinkPathNode_t *node = NULL;

    CAM_OS_LIST_FOR_EACH_ENTRY(link, &g_link_handle->link_list_head, link_list_node)
    {
        if (CAM_OS_LIST_EMPTY(&link->path_list_head))
            continue;
        CAM_OS_LIST_FOR_EACH_ENTRY(node, &link->path_list_head, path_list_node)
        {
            if (!node)
                return NULL;
            if (node->sd_node == sd)
                return link;
        }
    }
    return NULL;
}

VifLink_t *DRV_VIF_FindLinkBySrcSubdev(VifSubdev_t *src_sd)
{
    VifLink_t *        link = NULL;
    VifLinkPathNode_t *node = NULL;

    CAM_OS_LIST_FOR_EACH_ENTRY(link, &g_link_handle->link_list_head, link_list_node)
    {
        node = CAM_OS_LIST_FIRST_ENTRY(&link->path_list_head, VifLinkPathNode_t, path_list_node);
        if (!node)
            return NULL;
        if (node->sd_node->subdev_id == src_sd->subdev_id)
            return link;
    }
    return NULL;
}

VifLink_t *DRV_VIF_LinkCreate(VifSubdev_t *src_sd, VifSubdev_t *dest_sd)
{
    s32        ret  = 0;
    VifLink_t *link = NULL;

    if (src_sd->owner->device_type != E_VIF_DEVICE_TYPE_CHN || dest_sd->owner->device_type < E_VIF_DEVICE_TYPE_WDMA
        || dest_sd->owner->device_type > E_VIF_DEVICE_TYPE_REAL_SCL)
    {
        if (DRV_VIF_GetLogLv() & 2)
            CamOsPrintf("[%s] check dev fail src:%s %d dest:%s %d", __FUNCTION__, VIF_DEV2STR(src_sd->owner->device_type),
                        src_sd->subdev_id, VIF_DEV2STR(dest_sd->owner->device_type), dest_sd->subdev_id);
        return NULL;
    }

    link = DRV_VIF_FindLinkBySrcSubdev(src_sd);
    if (link)
        DRV_VIF_LinkDestroy(link);

    link = CamOsMemCalloc(1, sizeof(VifLink_t));
    if (!link)
        return NULL;

    CAM_OS_INIT_LIST_HEAD(&link->path_list_head);
    CAM_OS_LIST_ADD_TAIL(&link->link_list_node, &g_link_handle->link_list_head);
    g_link_handle->link_num++;

    switch (dest_sd->owner->device_type)
    {
        case E_VIF_DEVICE_TYPE_WDMA:
            link->link_type = E_VIF_LINK_PATH_TYPE_FRAME_WDMA;
            ret             = _DRV_VIF_CreateFrameLink(src_sd, dest_sd, link);
            break;
        case E_VIF_DEVICE_TYPE_REAL_ISP:
            link->link_type = E_VIF_LINK_PATH_TYPE_REAL_ISP;
            ret             = _DRV_VIF_CreateRealIspLink(src_sd, dest_sd, link);
            break;
        case E_VIF_DEVICE_TYPE_REAL_SCL:
            link->link_type = E_VIF_LINK_PATH_TYPE_REAL_SCL;
            ret             = _DRV_VIF_CreateRealSclLink(src_sd, dest_sd, link);
            break;
        default:
            if (DRV_VIF_GetLogLv() & 2)
                CamOsPrintf("[%s] Unsupport dest dev type %d", __FUNCTION__, dest_sd->owner->device_type);
            goto fail;
    }
    if (!ret)
        return link;
fail:
    DRV_VIF_LinkDestroy(link);
    if (DRV_VIF_GetLogLv() & 2)
        CamOsPrintf("[%s] Create fail!!!", __FUNCTION__);
    return NULL;
}

void DRV_VIF_LinkResetByAff(u32 afifo_id)
{
    u32                chn_id = 0;
    u32                start  = 0;
    VifSubdev_t *      sd     = NULL;
    VifLink_t *        link   = NULL;
    VifLinkPathNode_t *node   = NULL;
    afifo_params *     priv   = NULL;

    sd   = DRV_VIF_GetSubDevHandle(E_VIF_DEVICE_TYPE_AFIFO, afifo_id);
    link = DRV_VIF_FindLinkBySubdev(sd);
    if (!link)
        return;

    if (link->link_type == E_VIF_LINK_PATH_TYPE_REAL_ISP)
    {
        if (DRV_VIF_GetLogLv() & 1)
            CamOsPrintf("[VIF] FIFO FULL Bypass in realtime");
        return;
    }

    priv  = sd->subdev_priv;
    start = priv->src_grp_id * 4;
    for (chn_id = start; chn_id < start + 4; chn_id++)
    {
        sd = DRV_VIF_GetSubDevHandle(E_VIF_DEVICE_TYPE_CHN, chn_id);
        if (sd && sd->state == E_VIF_SUBDEV_STATE_WORKING)
            sd->ops->chn->s_stream(sd, 0, 0);
    }

    for (chn_id = start; chn_id < start + 4; chn_id++)
    {
        sd = DRV_VIF_GetSubDevHandle(E_VIF_DEVICE_TYPE_CHN, chn_id);
        if (!sd || sd->state != E_VIF_SUBDEV_STATE_WORKING)
            continue;

        if (DRV_VIF_GetLogLv() & 1)
            CamOsPrintf("[VIF]aff reset chn%d", chn_id);

        link = DRV_VIF_FindLinkBySrcSubdev(sd);
        if (!link)
            continue;

        DRV_VIF_RunEventCb(sd, E_VIF_EVENT_FIFO_FULL);
        CAM_OS_LIST_FOR_EACH_ENTRY(node, &link->path_list_head, path_list_node)
        {
            node->sd_node->ops->core->reset(node->sd_node);
        }
        sd->ops->chn->s_stream(sd, 1, 1);
    }
}

VifLink_t *DRV_VIF_FindLinkByDestSubdev(VifSubdev_t *dest_sd)
{
    VifLink_t *        link = NULL;
    VifLinkPathNode_t *node = NULL;

    CAM_OS_LIST_FOR_EACH_ENTRY(link, &g_link_handle->link_list_head, link_list_node)
    {
        node = CAM_OS_LIST_LAST_ENTRY(&link->path_list_head, VifLinkPathNode_t, path_list_node);
        if (!node)
            return NULL;
        if (node->sd_node->subdev_id == dest_sd->subdev_id)
            return link;
    }
    return NULL;
}

VifSubdev_t *DRV_VIF_FindSrcSubdevByDestSubdev(VifSubdev_t *dest_sd)
{
    VifLink_t *        link = NULL;
    VifLinkPathNode_t *node = NULL;

    link = DRV_VIF_FindLinkByDestSubdev(dest_sd);
    if (!link)
        return NULL;
    node = CAM_OS_LIST_FIRST_ENTRY(&link->path_list_head, VifLinkPathNode_t, path_list_node);
    return node->sd_node;
}

VifSubdev_t *DRV_VIF_FindSubdevInLink(VifLink_t *link, VifDeviceType_e dev_type)
{
    VifSubdev_t *      sd   = NULL;
    VifLinkPathNode_t *node = NULL;

    CAM_OS_LIST_FOR_EACH_ENTRY(node, &link->path_list_head, path_list_node)
    {
        if (node->sd_node->owner->device_type == dev_type)
            sd = node->sd_node;
    }
    return sd;
}
