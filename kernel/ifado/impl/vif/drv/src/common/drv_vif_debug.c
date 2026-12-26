#include <linux/string.h>
#include "cam_os_wrapper.h"
#include "cam_proc_wrapper.h"
#include "../../../hal/pub/hal_vif_datatype_pub.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "../../inc/drv_vif_common.h"
#include "../../pub/drv_vif_datatype.h"
#include "../../inc/drv_vif_subdev.h"
#include "../../inc/drv_vif_device.h"
#include "../../inc/drv_vif_link.h"
#include "../../pub/drv_vif_api.h"
#include "../../inc/drv_vif_devtree.h"
#include "../../../hal/chip/ifado/hal_vif.h"
#include "../../inc/drv_vif_utils.h"
#include "../../inc/drv_vif_virtual.h"
#include "../../inc/drv_vif_debug.h"
#include "../../inc/drv_vif_log.h"

#define VIF_DEBUG_CMD_LEN 32
#define VIF_CHN_NUM       8

#define VIF_DEBUG_OUTPUT_NUM 4

s32 DRV_VIF_ShowInfo(u32 ch, void *m)
{
    VifSubdev_t *sd;
    VifLink_t *link;
    VifLinkPathNode_t *node;
    VifLinkPathNode_t *next;

    if (ch >= VIF_CHN_NUM)
        return 0;
    sd = DRV_VIF_GetSubDevHandle(E_VIF_DEVICE_TYPE_CHN, ch);
    if (!sd || sd->state != E_VIF_SUBDEV_STATE_WORKING)
        return 0;

    CamProcSeqPrintf(m, "== VIF CH-%d ==\n", ch);
    CamProcSeqPrintf(m, "%s: %s \n", "CH State:",
                     sd->state == E_VIF_SUBDEV_STATE_INVAILD   ? "INVAILD"
                     : sd->state == E_VIF_SUBDEV_STATE_READY   ? "READY"
                     : sd->state == E_VIF_SUBDEV_STATE_USED    ? "USED"
                     : sd->state == E_VIF_SUBDEV_STATE_WORKING ? "WORKING"
                                                               : "UNKNOWN");
    if (sd->state == E_VIF_SUBDEV_STATE_WORKING)
    {
        link = DRV_VIF_FindLinkBySubdev(sd);
        if (link && !CAM_OS_LIST_EMPTY(&link->path_list_head))
        {
            CamProcSeqPrintf(m, "[vg:%d link:%s]-", sd->grp_id,
                             link->link_type == E_VIF_LINK_PATH_TYPE_FRAME_WDMA ? "FRAME_WDMA"
                             : link->link_type == E_VIF_LINK_PATH_TYPE_REAL_ISP ? "REAL_ISP"
                             : link->link_type == E_VIF_LINK_PATH_TYPE_REAL_SCL ? "REAL_SCL"
                                                                                : "UNKNOWN");
            CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(node, next, &link->path_list_head, path_list_node)
            {
                if (node->sd_node->owner->device_type == E_VIF_DEVICE_TYPE_PIPE)
                    CamProcSeqPrintf(m, "-[%s:%d(%d)]-", VIF_DEV2STR(node->sd_node->owner->device_type), node->sd_node->subdev_id,
                                     DRV_VIF_SwIdMappingPhyId(node->sd_node->subdev_id, 1, 2, 3));
                else if (node->sd_node->owner->device_type == E_VIF_DEVICE_TYPE_WDMA)
                    CamProcSeqPrintf(m, "-[%s:%d(%d)]-", VIF_DEV2STR(node->sd_node->owner->device_type), node->sd_node->subdev_id,
                                     DRV_VIF_SwIdMappingPhyId(node->sd_node->subdev_id, 1, 2, 3));
                else
                    CamProcSeqPrintf(m, "-[%s:%d]-", VIF_DEV2STR(node->sd_node->owner->device_type), node->sd_node->subdev_id);
            }
            CamProcSeqPrintf(m, "-[end]\n");
            HAL_VIF_ShowInfo(ch, m);
            CamProcSeqPrintf(m, "\n");
        }
    }
    return 0;
}

void DRV_VIF_DebugInterface(const char *pCmdStr)
{
    char cmd[VIF_DEBUG_CMD_LEN];

    if (DRV_VIF_GetLogLv() & 1)
        CamOsPrintf("[%s] , arg=%s\n", __FUNCTION__, pCmdStr);
    if (CamOsSscanf(pCmdStr, "%31s", cmd) != 1)
        return;

    if (!CamOsStrncmp(cmd, "vif_init", sizeof("vif_init")))
    {
        DRV_VIF_Init();
    }
    else if (!CamOsStrncmp(cmd, "vif_deinit", sizeof("vif_deinit")))
    {
        DRV_VIF_Deinit();
    }
    else if (!CamOsStrncmp(cmd, "input_cfg", sizeof("input_cfg")))
    {
        u32 input_id;
        u32 intf;
        u32 enable;
        DRV_VIF_InputCfg_t input_cfg;

        memset(&input_cfg, 0, sizeof(input_cfg));
        if (CamOsSscanf(pCmdStr, "%31s %u %u %u", cmd, &input_id, &intf, &enable) != 4 || input_id >= VIF_VIRT_INPUT_MAX)
            return;
        input_cfg.intf_mode = intf;
        if (DRV_VIF_GetLogLv() & 1)
            CamOsPrintf("input=%u, intf=%u enable=%u\n", input_id, intf, enable);
        if (enable)
        {
            DRV_VIF_VirtInputCfg(input_id, input_cfg);
            DRV_VIF_VirtEnableInput(input_id);
        }
        else
        {
            DRV_VIF_VirtDisableInput(input_id);
        }
    }
    else if (!CamOsStrncmp(cmd, "chn_cfg", sizeof("chn_cfg")))
    {
        u32 chn_id;
        u32 format;
        u32 prec;
        u32 x;
        u32 y;
        u32 w;
        u32 h;
        u32 enable;
        DRV_VIF_ChnCfg_t chn_cfg;

        memset(&chn_cfg, 0, sizeof(chn_cfg));
        if (CamOsSscanf(pCmdStr, "%31s %u %u %u %u %u %u %u %u", cmd, &chn_id, &format, &prec, &x, &y, &w, &h, &enable) != 9
            || chn_id >= VIF_VIRT_CHN_MAX)
            return;
        chn_cfg.win_info.in_pix_format      = format;
        chn_cfg.win_info.out_pix_format     = format;
        chn_cfg.win_info.pixel_width        = prec;
        chn_cfg.win_info.out_rect.u16X      = x;
        chn_cfg.win_info.out_rect.u16Y      = y;
        chn_cfg.win_info.out_rect.u16Width  = w;
        chn_cfg.win_info.out_rect.u16Height = h;
        chn_cfg.line_cnt                    = (u16)w * (u16)h;
        chn_cfg.mask_chn                    = chn_id;
        if (DRV_VIF_GetLogLv() & 1)
            CamOsPrintf("chn_id=%u, format=%u prec=%u x=%u y=%u w=%u h=%u enable=%u \n", chn_id, format, prec, x, y, (u16)w, (u16)h,
                        enable);
        if (enable)
        {
            DRV_VIF_VirtChnCfg(chn_id, chn_cfg);
            DRV_VIF_VirtEnableChn(chn_id);
        }
        else
        {
            DRV_VIF_VirtDisableChn(chn_id);
        }
    }
    else if (!CamOsStrncmp(cmd, "output_cfg", sizeof("output_cfg")))
    {
        u32 output_id;
        u32 chn_id;
        u32 format;
        u32 prec;
        u32 compress;
        u32 x;
        u32 y;
        u32 w;
        u32 h;
        u32 enable;
        DRV_VIF_OutputCfg_t output_cfg;

        if (CamOsSscanf(pCmdStr, "%31s %u %u %u %u %u %u %u %u %u %u", cmd, &output_id, &chn_id, &format, &prec, &compress, &x, &y, &w,
                        &h, &enable) != 11
            || chn_id >= VIF_VIRT_CHN_MAX || output_id >= VIF_DEBUG_OUTPUT_NUM)
            return;
        CamOsMemset(&output_cfg, 0, sizeof(output_cfg));
        output_cfg.data_type              = E_DRV_VIF_OUTPUT_TYPE_FRAME_BASE;
        output_cfg.compress_mode          = compress;
        output_cfg.win.out_pix_format     = format;
        output_cfg.win.pixel_width        = prec;
        output_cfg.win.out_rect.u16X      = x;
        output_cfg.win.out_rect.u16Y      = y;
        output_cfg.win.out_rect.u16Width  = w;
        output_cfg.win.out_rect.u16Height = h;
        output_cfg.field_en               = 0;
        if (DRV_VIF_GetLogLv() & 1)
            CamOsPrintf("output_id=%u, chn_id=%u format=%u prec=%u compress=%u x=%u y=%u w=%u h=%u enable=%u \n", output_id, chn_id,
                        format, prec, compress, x, y, w, h, enable);
        if (enable)
        {
            DRV_VIF_VirtOutputCfg(output_id, chn_id, &output_cfg);
            DRV_VIF_VirtEnableOutput(output_id);
        }
        else
        {
            DRV_VIF_VirtDisableOutput(output_id);
        }
    }
}

s32 DRV_VIF_DebugHWReset(u32 ch)
{
    VifSubdev_t *sd;
    VifLink_t *link;
    VifLinkPathNode_t *node;

    if (ch >= VIF_CHN_NUM)
        return -1;
    sd = DRV_VIF_GetSubDevHandle(E_VIF_DEVICE_TYPE_CHN, ch);
    if (!sd)
        return -1;
    link = DRV_VIF_FindLinkBySrcSubdev(sd);
    if (!link)
        return -1;
    CAM_OS_LIST_FOR_EACH_ENTRY(node, &link->path_list_head, path_list_node)
    {
        node->sd_node->ops->core->reset(node->sd_node);
    }
    return 0;
}
