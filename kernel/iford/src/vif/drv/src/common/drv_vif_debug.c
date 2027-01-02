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
#include "../../../hal/chip/iford/hal_vif.h"
#include "../../inc/drv_vif_utils.h"
#include "../../inc/drv_vif_debug.h"
#include "../../inc/drv_vif_log.h"

#define VIF_DEBUG_CMD_LEN 32
#define VIF_CHN_NUM       8

u64 DRV_VIF_GetUsTimeStamp(void)
{
    CamOsTimespec_t ts;

    CamOsGetMonotonicTime(&ts);
    return (u64)ts.nNanoSec / 1000 + ts.nSec * 1000000ULL;
}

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
                                     DRV_VIF_SwIdMappingPhyId(node->sd_node->subdev_id, 2, 4, 0x13));
                else if (node->sd_node->owner->device_type == E_VIF_DEVICE_TYPE_WDMA)
                    CamProcSeqPrintf(m, "-[%s:%d(%d)]-", VIF_DEV2STR(node->sd_node->owner->device_type), node->sd_node->subdev_id,
                                     DRV_VIF_SwIdMappingPhyId(node->sd_node->subdev_id, 2, 4, 0x13));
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

    CamOsSscanf(pCmdStr, "%s", cmd);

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

        CamOsSscanf(pCmdStr, "%s %u %u %u", cmd, &input_id, &intf, &enable);
        input_cfg.intf_mode = intf;
        if (enable)
        {
            DRV_VIF_InputCfg(input_id, input_cfg);
            DRV_VIF_EnableInput(input_id);
        }
        else
        {
            DRV_VIF_DisableInput(input_id);
        }
    }
    else if (!CamOsStrncmp(cmd, "chn_cfg", sizeof("chn_cfg")))
    {
        u32 chn_id;
        u32 format;
        u32 prec;
        u16 x;
        u16 y;
        u32 w;
        u32 h;
        u32 enable;
        DRV_VIF_ChnCfg_t chn_cfg;

        memset(&chn_cfg, 0, sizeof(chn_cfg));
        CamOsSscanf(pCmdStr, "%s %u %u %u %u %u %u %u %u", cmd, &chn_id, &format, &prec, &x, &y, &w, &h, &enable);
        chn_cfg.win_info.in_pix_format      = format;
        chn_cfg.win_info.out_pix_format     = format;
        chn_cfg.win_info.pixel_width        = prec;
        chn_cfg.win_info.out_rect.u16X      = x;
        chn_cfg.win_info.out_rect.u16Y      = y;
        chn_cfg.win_info.out_rect.u16Width  = w;
        chn_cfg.win_info.out_rect.u16Height = h;
        chn_cfg.line_cnt                    = (u16)w * (u16)h;
        chn_cfg.mask_sel                    = chn_id;
        if (enable)
        {
            DRV_VIF_ChnCfg(chn_id, chn_cfg);
            DRV_VIF_EnableChn(chn_id);
        }
        else
        {
            DRV_VIF_DisableChn(chn_id);
        }
    }
    else if (!CamOsStrncmp(cmd, "output_cfg", sizeof("output_cfg")))
    {
        u32 output_id;
        u32 chn_id;
        u32 format;
        u32 prec;
        u32 compress;
        u16 x;
        u16 y;
        u16 w;
        u16 h;
        u32 enable;
        DRV_VIF_OutputCfg_t output_cfg;

        CamOsSscanf(pCmdStr, "%s %u %u %u %u %u %u %u %u %u %u", cmd, &output_id, &chn_id, &format, &prec, &compress, &x, &y, &w, &h,
                    &enable);
        CamOsMemset(&output_cfg, 0, sizeof(output_cfg));
        output_cfg.data_type              = E_DRV_VIF_OUTPUT_TYPE_FRAME_BASE;
        output_cfg.compress_mode          = compress;
        output_cfg.win.out_pix_format     = format;
        output_cfg.win.pixel_width        = prec;
        output_cfg.win.out_rect.u16X      = x;
        output_cfg.win.out_rect.u16Y      = y;
        output_cfg.win.out_rect.u16Width  = h;
        output_cfg.win.out_rect.u16Height = w;
        output_cfg.field_en               = 0;
        if (enable)
        {
            DRV_VIF_VirtualOutputCfg(output_id, chn_id, &output_cfg);
            DRV_VIF_VirtualEnableOutput(output_id);
        }
        else
        {
            DRV_VIF_VirtualDisableOutput(output_id);
        }
    }
}

