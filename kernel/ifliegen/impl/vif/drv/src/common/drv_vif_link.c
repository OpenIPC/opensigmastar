#include "cam_os_wrapper.h"
#include "hal_vif_datatype_pub.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "hal_vif_datatype.h"
#include "drv_vif_common.h"
#include "drv_vif_datatype.h"
#include "drv_vif_log.h"
#include "drv_vif_subdev.h"
#include "drv_vif_device.h"
#include "drv_vif_link.h"
#include "drv_vif_devtree.h"
#include "drv_vif_event.h"
#include "drv_vif_utils.h"
#include "vif_macros.h"

VifLinkHandle_t *gp_linkHandle;

#define VIF_OUTPUT_NUM_MAX 6

VifLink_t *DRV_VIF_FindLinkBySrcSubdev(VifSubdev_t *src_sd);

s32 DRV_VIF_LinkInit(void)
{
    s32              ret       = 0;
    VifLinkHandle_t *linkHanle = NULL;
    VifOutput_t *    output    = NULL;
    VifDevice_t *    vifDev    = NULL;
    VifSubdev_t *    sd        = NULL;
    VifDeviceType_e  devType   = E_VIF_DEVICE_TYPE_CHN;
    u32              outputId  = 0;

    linkHanle = CamOsMemAlloc(sizeof(VifLinkHandle_t));
    if (!linkHanle)
    {
        ret = -1;
        goto LINK_ERR_EXIT;
    }

    output = CamOsMemAlloc(sizeof(VifOutput_t) * VIF_OUTPUT_NUM_MAX);
    if (!output)
    {
        ret = -1;
        goto OUTPUT_ERR_EXIT;
    }
    linkHanle->output_list = output;

    for (devType = E_VIF_DEVICE_TYPE_WDMA; devType < E_VIF_DEVICE_TYPE_STA_WDMA; devType++)
    {
        vifDev = DRV_VIF_GetDevHandle(devType);
        CAM_OS_LIST_FOR_EACH_ENTRY(sd, &vifDev->subdevs, list_node)
        {
            if (outputId >= VIF_OUTPUT_NUM_MAX)
            {
                VIF_DRV_ERR("[%s]Outputid:%d over range:%d", __func__, outputId, VIF_OUTPUT_NUM_MAX);
                ret = -1;
                goto OVER_RANGE_ERR_EXIT;
            }
            output->output_id = outputId++;
            output->sd        = sd;
            output++;
        }
    }
    CAM_OS_INIT_LIST_HEAD(&linkHanle->link_list_head);
    gp_linkHandle = linkHanle;
    return ret;

OVER_RANGE_ERR_EXIT:
    CamOsMemRelease(linkHanle->output_list);
OUTPUT_ERR_EXIT:
    CamOsMemRelease(linkHanle);
LINK_ERR_EXIT:
    return ret;
}

void DRV_VIF_LinkDeInit(void)
{
    VifLink_t *link = NULL, *n = NULL;

    if (!CAM_OS_LIST_EMPTY(&gp_linkHandle->link_list_head))
    {
        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(link, n, &gp_linkHandle->link_list_head, link_list_node)
        {
            DRV_VIF_LinkDestroy(link);
        }
    }
    CamOsMemRelease(gp_linkHandle->output_list);
    CamOsMemRelease(gp_linkHandle);
}

VifSubdev_t *DRV_VIF_LinkGetSubdevByOutputId(u32 output_id)
{
    VifOutput_t *output = gp_linkHandle->output_list;

    return output[output_id].sd;
}

u32 DRV_VIF_LinkGetOutputIdBySubdev(VifSubdev_t *sd)
{
    u32          tmpOutputId = 0;
    VifOutput_t *output      = gp_linkHandle->output_list;

    for (tmpOutputId = 0; tmpOutputId < VIF_OUTPUT_NUM_MAX; tmpOutputId++)
    {
        if (output[tmpOutputId].sd == sd)
            break;
    }
    return tmpOutputId;
}

VifOutputType_e DRV_VIF_LinkGetOutputType(u32 output_id)
{
    VifOutput_t *output = gp_linkHandle->output_list;

    switch (output[output_id].sd->owner->device_type)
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

static s32 _DRV_VIF_LinkAddPathNode(VifLink_t *link, VifDeviceType_e devType, u32 subdev_id, VifLinkPathNodeType_e node_type)
{
    s32                ret      = 0;
    VifDevice_t *      vifDev   = NULL;
    VifSubdev_t *      sd       = NULL;
    VifLinkPathNode_t *pathNode = NULL;

    vifDev   = DRV_VIF_GetDevHandle(devType);
    sd       = DRV_VIF_DeviceGetSubdev(vifDev, subdev_id);
    pathNode = CamOsMemAlloc(sizeof(VifLinkPathNode_t));
    if (!pathNode)
    {
        ret = -1;
        goto EXIT;
    }
    pathNode->sd_node   = sd;
    pathNode->node_type = node_type;
    CAM_OS_LIST_ADD_TAIL(&pathNode->path_list_node, &link->path_list_head);
EXIT:
    return ret;
}

static s32 _DRV_VIF_LinkAfifoSelectChn(VifSubdev_t *src_sd, VifDeviceType_e dest_dev_type, u32 *afifoId)
{
    s32               ret     = -1;
    VifDevice_t *     vifDev  = DRV_VIF_GetDevHandle(E_VIF_DEVICE_TYPE_AFIFO);
    VifSubdev_t *     afifoSd = NULL;
    VifAfifoParams_t *afifoPa = NULL;

    CAM_OS_LIST_FOR_EACH_ENTRY(afifoSd, &vifDev->subdevs, list_node)
    {
        afifoPa = afifoSd->subdev_priv;
        if (dest_dev_type == E_VIF_DEVICE_TYPE_REAL_ISP)
        {
            if (afifoSd->state == E_VIF_SUBDEV_STATE_READY && ((0x5 >> afifoSd->subdev_id) & 0x1))
            {
                afifoPa->transfer_mode = E_VIF_AFIFO_TRANSFOR_MODE_ONE_CHN;
                afifoPa->merge_en      = 1;
                afifoSd->state         = E_VIF_SUBDEV_STATE_USED;
                *afifoId               = afifoSd->subdev_id;
                ret                    = 0;
                goto FIND_EXIT;
            }
        }
        else if (dest_dev_type == E_VIF_DEVICE_TYPE_WDMA && afifoSd->state == E_VIF_SUBDEV_STATE_USED)
        {
            if (afifoPa->src_grp_id == src_sd->grp_id)
            {
                *afifoId               = afifoSd->subdev_id;
                afifoPa->transfer_mode = E_VIF_AFIFO_TRANSFOR_MODE_MULTI_CHN;
                ret                    = 0;
                goto FIND_EXIT;
            }
        }
        else if (afifoSd->state == E_VIF_SUBDEV_STATE_READY)
        {
            afifoPa->transfer_mode = E_VIF_AFIFO_TRANSFOR_MODE_ONE_CHN;
            afifoPa->merge_en      = 0;
            afifoSd->state         = E_VIF_SUBDEV_STATE_USED;
            *afifoId               = afifoSd->subdev_id;
            ret                    = 0;
            goto FIND_EXIT;
        }
    }
FIND_EXIT:
    return ret;
}

static s32 _DRV_VIF_CreateFrameOrRealLink(VifSubdev_t *src_sd, VifSubdev_t *dest_sd, VifLink_t *link)
{
    s32               ret     = 0;
    u32               afifoId = 0;
    VifSubdev_t *     afifoSd = NULL;
    VifAfifoParams_t *afifoPa = NULL;

    if (_DRV_VIF_LinkAddPathNode(link, src_sd->owner->device_type, src_sd->subdev_id, E_VIF_LINK_PATH_NODE_TYPE_SOURCE))
    {
        ret = -1;
        goto EXIT;
    }
    if (_DRV_VIF_LinkAfifoSelectChn(src_sd, dest_sd->owner->device_type, &afifoId))
    {
        ret = -1;
        goto EXIT;
    }
    if (_DRV_VIF_LinkAddPathNode(link, E_VIF_DEVICE_TYPE_AFIFO, afifoId, E_VIF_LINK_PATH_NODE_TYPE_TUNNEL)
        || _DRV_VIF_LinkAddPathNode(link, E_VIF_DEVICE_TYPE_PIPE, dest_sd->subdev_id, E_VIF_LINK_PATH_NODE_TYPE_TUNNEL)
        || _DRV_VIF_LinkAddPathNode(link, dest_sd->owner->device_type, dest_sd->subdev_id, E_VIF_LINK_PATH_NODE_TYPE_DEST))
    {
        afifoSd = DRV_VIF_GetSubDevHandle(E_VIF_DEVICE_TYPE_AFIFO, afifoId);
        afifoPa = afifoSd->subdev_priv;
        if (afifoPa->transfer_mode == E_VIF_AFIFO_TRANSFOR_MODE_ONE_CHN)
            afifoSd->state = E_VIF_SUBDEV_STATE_READY;
        ret = -1;
    }
EXIT:
    return ret;
}

VifLink_t *DRV_VIF_LinkCreate(VifSubdev_t *src_sd, VifSubdev_t *dest_sd)
{
    s32        ret  = 0;
    VifLink_t *link = NULL;

    if (src_sd->owner->device_type != E_VIF_DEVICE_TYPE_CHN || dest_sd->owner->device_type < E_VIF_DEVICE_TYPE_WDMA
        || dest_sd->owner->device_type > E_VIF_DEVICE_TYPE_REAL_SCL)
    {
        VIF_DRV_ERR("[%s] check dev fail src:%s %d dest:%s %d", __func__, DRV_VIF_Dev2Str(src_sd->owner->device_type),
                    src_sd->subdev_id, DRV_VIF_Dev2Str(dest_sd->owner->device_type), dest_sd->subdev_id);
        goto EXIT;
    }

    link = DRV_VIF_FindLinkBySrcSubdev(src_sd);
    if (link)
        DRV_VIF_LinkDestroy(link);

    link = CamOsMemAlloc(sizeof(VifLink_t));
    if (!link)
        goto EXIT;

    CAM_OS_INIT_LIST_HEAD(&link->path_list_head);
    CAM_OS_LIST_ADD_TAIL(&link->link_list_node, &gp_linkHandle->link_list_head);
    gp_linkHandle->link_num++;

    switch (dest_sd->owner->device_type)
    {
        case E_VIF_DEVICE_TYPE_WDMA:
            link->link_type = E_VIF_LINK_PATH_TYPE_FRAME_WDMA;
            ret             = _DRV_VIF_CreateFrameOrRealLink(src_sd, dest_sd, link);
            break;
        case E_VIF_DEVICE_TYPE_REAL_ISP:
            link->link_type    = E_VIF_LINK_PATH_TYPE_REAL_ISP;
            dest_sd->subdev_id = ((VifIspParams_t *)dest_sd->subdev_priv)->vif_pipe_id;
            ret                = _DRV_VIF_CreateFrameOrRealLink(src_sd, dest_sd, link);
            break;
        case E_VIF_DEVICE_TYPE_REAL_SCL:
            link->link_type    = E_VIF_LINK_PATH_TYPE_REAL_SCL;
            dest_sd->subdev_id = ((VifSclParams_t *)dest_sd->subdev_priv)->vif_pipe_id;
            ret                = _DRV_VIF_CreateFrameOrRealLink(src_sd, dest_sd, link);
            break;
        default:
            VIF_DRV_ERR("[%s] Unsupport dest dev type %d", __func__, dest_sd->owner->device_type);
            goto ERR_EXIT;
    }
    if (ret)
        goto ERR_EXIT;
    goto EXIT;

ERR_EXIT:
    DRV_VIF_LinkDestroy(link);
    link = NULL;
    VIF_DRV_ERR("[%s] Create fail!!!", __func__);
EXIT:
    return link;
}

s32 DRV_VIF_LinkDestroy(VifLink_t *link)
{
    s32                ret      = 0;
    VifLinkPathNode_t *pathNode = NULL, *n = NULL;

    if (CAM_OS_LIST_EMPTY_CAREFUL(&link->path_list_head))
    {
        ret = -1;
        goto ERR_EXIT;
    }
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pathNode, n, &link->path_list_head, path_list_node)
    {
        CAM_OS_LIST_DEL(&pathNode->path_list_node);
        CamOsMemRelease(pathNode);
    }
ERR_EXIT:
    if (gp_linkHandle->link_num)
        gp_linkHandle->link_num--;
    CAM_OS_LIST_DEL(&link->link_list_node);
    CamOsMemRelease(link);
    return ret;
}

void DRV_VIF_LinkResetByAff(u32 afifoId)
{
    VifLinkPathNode_t *pathNode    = NULL;
    VifSubdev_t *      afifoSd     = NULL;
    VifSubdev_t *      chnSd       = NULL;
    VifLink_t *        link        = NULL;
    VifAfifoParams_t * afifoPa     = NULL;
    u32                afifoSelGrp = 0;
    u32                chnId       = 0;

    afifoSd = DRV_VIF_GetSubDevHandle(E_VIF_DEVICE_TYPE_AFIFO, afifoId);
    if (!afifoSd)
    {
        VIF_DRV_ERR("[%s][%d] Dereferencing a pointer, error!", __FUNCTION__, 384);
        return;
    }
    afifoPa     = afifoSd->subdev_priv;
    afifoSelGrp = afifoPa->src_grp_id;
    chnId       = afifoSelGrp * 4;

    link = DRV_VIF_FindLinkBySubdev(afifoSd);
    if (!link)
        return;

    if (link->link_type == E_VIF_LINK_PATH_TYPE_REAL_ISP)
    {
        VifSubdev_t *   sd   = DRV_VIF_GetSubDevHandle(E_VIF_DEVICE_TYPE_CHN, chnId);
        VifChnParams_t *sdPa = NULL;

        if (!sd)
            return;
        sdPa = sd->subdev_priv;
        VIF_DRV_MSG("[VIF] chn:%d AFIFO %u Reset Bypass in realtime, FrameIntr:%llu FramePeriod:%llu\n", chnId,
                    afifoId, sdPa->chn_stat.u64FrameIntr, sdPa->chn_stat.u64FramePeriod);
        return;
    }
    VIF_DRV_MSG("[VIF] Do FIFO FULL %u Reset\n", afifoId);

    for (chnId = afifoSelGrp * 4; chnId < afifoSelGrp * 4 + 4; chnId++)
    {
        chnSd = DRV_VIF_GetSubDevHandle(E_VIF_DEVICE_TYPE_CHN, chnId);
        if (chnSd && chnSd->state == E_VIF_SUBDEV_STATE_WORKING)
            chnSd->ops->chn->s_stream(chnSd, 0, 0);
    }

    for (chnId = afifoSelGrp * 4; chnId < afifoSelGrp * 4 + 4; chnId++)
    {
        chnSd = DRV_VIF_GetSubDevHandle(E_VIF_DEVICE_TYPE_CHN, chnId);
        if (!chnSd || chnSd->state != E_VIF_SUBDEV_STATE_WORKING)
            continue;

        VIF_DRV_MSG("[VIF]aff reset chn%d", chnId);
        link = DRV_VIF_FindLinkBySrcSubdev(chnSd);
        if (!link)
            continue;

        DRV_VIF_RunEventCb(chnSd, E_VIF_EVENT_FIFO_FULL);
        CAM_OS_LIST_FOR_EACH_ENTRY(pathNode, &link->path_list_head, path_list_node)
        {
            pathNode->sd_node->ops->core->reset(pathNode->sd_node);
        }
        chnSd->ops->chn->s_stream(chnSd, 1, 1);
    }
}

s32 DRV_VIF_LinkResetByChn(u32 ch_id)
{
    VifSubdev_t *      chSd     = NULL;
    VifLink_t *        link     = NULL;
    VifLinkPathNode_t *pathNode = NULL;

    if (ch_id >= VIF_PHY_CHN_MAX)
        return -1;
    chSd = DRV_VIF_GetSubDevHandle(E_VIF_DEVICE_TYPE_CHN, ch_id);
    if (!chSd)
        return -1;
    link = DRV_VIF_FindLinkBySrcSubdev(chSd);
    if (!link)
        return -1;

    chSd->ops->chn->s_stream(chSd, 0, 0);
    CAM_OS_LIST_FOR_EACH_ENTRY(pathNode, &link->path_list_head, path_list_node)
    {
        pathNode->sd_node->ops->core->reset(pathNode->sd_node);
    }
    chSd->ops->chn->s_stream(chSd, 1, 1);
    return 0;
}

VifLink_t *DRV_VIF_FindLinkBySubdev(VifSubdev_t *sd)
{
    VifLink_t *        link = NULL;
    VifLinkPathNode_t *node = NULL;

    CAM_OS_LIST_FOR_EACH_ENTRY(link, &gp_linkHandle->link_list_head, link_list_node)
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
    VifLink_t *        linkTemp = NULL;
    VifLinkPathNode_t *pathNode = NULL;

    CAM_OS_LIST_FOR_EACH_ENTRY(linkTemp, &gp_linkHandle->link_list_head, link_list_node)
    {
        pathNode = CAM_OS_LIST_FIRST_ENTRY(&linkTemp->path_list_head, VifLinkPathNode_t, path_list_node);
        if (!pathNode)
            goto EXIT;
        if (pathNode->sd_node->subdev_id == src_sd->subdev_id)
            return linkTemp;
    }
EXIT:
    return NULL;
}

VifLink_t *DRV_VIF_FindLinkByDestSubdev(VifSubdev_t *dest_sd)
{
    VifLink_t *        linkTemp = NULL;
    VifLinkPathNode_t *pathNode = NULL;

    CAM_OS_LIST_FOR_EACH_ENTRY(linkTemp, &gp_linkHandle->link_list_head, link_list_node)
    {
        pathNode = CAM_OS_LIST_LAST_ENTRY(&linkTemp->path_list_head, VifLinkPathNode_t, path_list_node);
        if (!pathNode)
            goto EXIT;
        if (pathNode->sd_node->owner->device_type == dest_sd->owner->device_type
            && pathNode->sd_node->subdev_id == dest_sd->subdev_id)
            return linkTemp;
    }
EXIT:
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
