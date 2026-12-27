#include <linux/string.h>
#include "cam_os_wrapper.h"
#include "cam_proc_wrapper.h"
#include "hal_vif_datatype_pub.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "drv_vif_common.h"
#include "drv_vif_datatype.h"
#include "drv_vif_subdev.h"
#include "drv_vif_device.h"
#include "drv_vif_link.h"
#include "drv_vif_api.h"
#include "drv_vif_devtree.h"
#include "hal_vif.h"
#include "hal_vif_pub.h"
#include "drv_vif_utils.h"
#include "drv_vif_debug.h"
#include "drv_vif_log.h"
#include "vif_macros.h"

#define VIF_DEBUG_CMD_LEN    32
#define VIF_LAST_ERR_MSG_LEN 64
#define VIF_REG_BANK_LEN     0x80

s32 DRV_VIF_ShowInfo(u32 ch, void *m)
{
    VifSubdev_t *      chnSd    = NULL;
    VifLink_t *        link     = NULL;
    VifLinkPathNode_t *pathNode = NULL, *n = NULL;

    if (ch >= VIF_PHY_CHN_MAX)
        return 0;

    chnSd = DRV_VIF_GetSubDevHandle(E_VIF_DEVICE_TYPE_CHN, ch);
    if (!chnSd || chnSd->state != E_VIF_SUBDEV_STATE_WORKING)
        return 0;

    CamProcSeqPrintf(m, "== VIF CH-%d ==\n", ch);
    CamProcSeqPrintf(m, "%s: %s \n", "CH State:",
                     chnSd->state == E_VIF_SUBDEV_STATE_INVAILD   ? "INVAILD"
                     : chnSd->state == E_VIF_SUBDEV_STATE_READY   ? "READY"
                     : chnSd->state == E_VIF_SUBDEV_STATE_USED    ? "USED"
                     : chnSd->state == E_VIF_SUBDEV_STATE_WORKING ? "WORKING"
                                                                  : "UNKNOWN");
    if (chnSd->state == E_VIF_SUBDEV_STATE_WORKING)
    {
        link = DRV_VIF_FindLinkBySubdev(chnSd);
        if (link && !CAM_OS_LIST_EMPTY(&link->path_list_head))
        {
            CamProcSeqPrintf(m, "[vg:%d link:%s]-", chnSd->grp_id,
                             link->link_type == E_VIF_LINK_PATH_TYPE_FRAME_WDMA ? "FRAME_WDMA"
                             : link->link_type == E_VIF_LINK_PATH_TYPE_REAL_ISP ? "REAL_ISP"
                             : link->link_type == E_VIF_LINK_PATH_TYPE_REAL_SCL ? "REAL_SCL"
                                                                                : "UNKNOWN");
            CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pathNode, n, &link->path_list_head, path_list_node)
            {
                if (pathNode->sd_node->owner->device_type == E_VIF_DEVICE_TYPE_PIPE)
                    CamProcSeqPrintf(m, "-[%s:%d(%d)]-", DRV_VIF_Dev2Str(pathNode->sd_node->owner->device_type),
                                     pathNode->sd_node->subdev_id,
                                     DRV_VIF_SwIdMappingPhyId(pathNode->sd_node->subdev_id, 2, 4, 0x8F));
                else if (pathNode->sd_node->owner->device_type == E_VIF_DEVICE_TYPE_WDMA)
                    CamProcSeqPrintf(m, "-[%s:%d(%d)]-", DRV_VIF_Dev2Str(pathNode->sd_node->owner->device_type),
                                     pathNode->sd_node->subdev_id,
                                     DRV_VIF_SwIdMappingPhyId(pathNode->sd_node->subdev_id, 1, 4, 0x7));
                else
                    CamProcSeqPrintf(m, "-[%s:%d]-", DRV_VIF_Dev2Str(pathNode->sd_node->owner->device_type),
                                     pathNode->sd_node->subdev_id);
            }
            CamProcSeqPrintf(m, "-[end]\n");
            HAL_VIF_ShowInfo(ch, m);
            CamProcSeqPrintf(m, "\n");

            CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pathNode, n, &link->path_list_head, path_list_node)
            {
                if (pathNode->sd_node->owner->device_type == E_VIF_DEVICE_TYPE_WDMA)
                {
                    u32             wdmaId = DRV_VIF_SwIdMappingPhyId(pathNode->sd_node->subdev_id, 1, 4, 0x7);
                    VifSubdev_t *   wdmaSd = DRV_VIF_GetSubDevHandle(E_VIF_DEVICE_TYPE_WDMA, wdmaId);
                    VifWdmaParams_t *wdmaPa = NULL;

                    if (wdmaSd)
                    {
                        u32 idx = 0;

                        wdmaPa = wdmaSd->subdev_priv;
                        CamProcSeqPrintf(m, "== WDMA%d info record ==\r\n", wdmaId);
                        for (idx = 0; idx < 4; idx++)
                            CamProcSeqPrintf(m, "[%d]: FB:%llX, FID:%X, TS:%X, (OW,DV,FD)(%d,%d,%d)\r\n", idx,
                                             wdmaPa->info_fifo.info[idx].buff_addr, wdmaPa->info_fifo.info[idx].customer,
                                             wdmaPa->info_fifo.info[idx].finish_time, wdmaPa->info_fifo.info[idx].is_os,
                                             wdmaPa->info_fifo.info[idx].is_dv, wdmaPa->info_fifo.info[idx].is_done);
                    }
                }
            }
        }
    }
    return 0;
}

void DRV_VIF_DebugInterface(const char *pCmdStr)
{
    static u8 initHere;
    char      cmd[VIF_DEBUG_CMD_LEN] = "";

    VIF_DRV_MSG("[%s] , arg=%s\n", __FUNCTION__, pCmdStr);
    CamOsSscanf(pCmdStr, "%31s", cmd);

    if (!CamOsStrncmp(cmd, "vif_init", sizeof("vif_init")))
    {
        if (DRV_VIF_GetModRefCnt())
            VIF_DRV_ERR("vif is in use\n");
        else if (!DRV_VIF_Init(E_DRV_VIF_STATUS_ON))
            initHere = 1;
    }
    else if (!DRV_VIF_GetModRefCnt())
    {
        initHere = 0;
        VIF_DRV_ERR("vif is not started\n");
    }
    else if (!CamOsStrncmp(cmd, "vif_deinit", sizeof("vif_deinit")))
    {
        if (!initHere)
        {
            VIF_DRV_ERR("vif is in use\n");
            return;
        }
        initHere = 0;
        DRV_VIF_Deinit(E_DRV_VIF_STATUS_OFF);
    }
    else if (!CamOsStrncmp(cmd, "inputCfg", sizeof("inputCfg")))
    {
        u32 inputId, intf, enable;
        VifInputCfg_t inputCfg;

        if (CamOsSscanf(pCmdStr, "%31s %u %u %u", cmd, &inputId, &intf, &enable) != 4 || inputId >= VIF_VIRT_INPUT_MAX)
            goto BAD_ARG;
        CamOsMemset(&inputCfg, 0, sizeof(inputCfg));
        inputCfg.intf_mode = intf;
        VIF_DRV_MSG("input=%u, intf=%u enable=%u\n", inputId, intf, enable);
        if (enable)
        {
            DRV_VIF_VirtInputCfg(inputId, inputCfg);
            DRV_VIF_VirtEnableInput(inputId);
        }
        else
        {
            DRV_VIF_VirtDisableInput(inputId);
        }
    }
    else if (!CamOsStrncmp(cmd, "chnCfg", sizeof("chnCfg")))
    {
        MI_SYS_PixelFormat_e format;
        MI_SYS_DataPrecision_e prec;
        u32 chnId, enable;
        u16 x, y, w, h;
        VifChnCfg_t chnCfg;

        memset(&chnCfg, 0, sizeof(chnCfg));
        if (CamOsSscanf(pCmdStr, "%31s %u %u %u %hu %hu %hu %hu %u", cmd, &chnId, &format, &prec, &x, &y, &w, &h, &enable) != 9
            || chnId >= VIF_VIRT_CHN_MAX)
            goto BAD_ARG;
        chnCfg.win_info.in_pix_format      = format;
        chnCfg.win_info.out_pix_format     = format;
        chnCfg.win_info.pixel_width        = prec;
        chnCfg.win_info.out_rect.u16X      = x;
        chnCfg.win_info.out_rect.u16Y      = y;
        chnCfg.win_info.out_rect.u16Width  = w;
        chnCfg.win_info.out_rect.u16Height = h;
        chnCfg.line_cnt                    = w * h;
        chnCfg.mask_sel                    = chnId;
        VIF_DRV_MSG("chnId=%u, format=%u prec=%u x=%u y=%u w=%u h=%u enable=%u \n", chnId, format, prec, x, y, w, h,
                        enable);
        if (enable)
        {
            DRV_VIF_VirtChnCfg(chnId, chnCfg);
            DRV_VIF_VirtEnableChn(chnId);
        }
        else
        {
            DRV_VIF_VirtDisableChn(chnId);
        }
    }
    else if (!CamOsStrncmp(cmd, "outputCfg", sizeof("outputCfg")))
    {
        MI_SYS_PixelFormat_e format;
        MI_SYS_DataPrecision_e prec;
        MI_SYS_CompressMode_e compress;
        u32 outputId, chnId, enable;
        u16 x, y, w, h;
        VifOutputCfg_t outputCfg;

        if (CamOsSscanf(pCmdStr, "%31s %u %u %u %u %u %hu %hu %hu %hu %u", cmd, &outputId, &chnId, &format, &prec, &compress, &x, &y, &w,
                        &h, &enable) != 11
            || outputId >= VIF_PHY_OUTPUT_MAX || chnId >= VIF_VIRT_CHN_MAX)
            goto BAD_ARG;
        CamOsMemset(&outputCfg, 0, sizeof(outputCfg));
        outputCfg.data_type              = E_DRV_VIF_OUTPUT_TYPE_FRAME_BASE;
        outputCfg.win.out_rect.u16X      = x;
        outputCfg.win.out_rect.u16Y      = y;
        outputCfg.win.out_rect.u16Width  = w;
        outputCfg.win.out_rect.u16Height = h;
        outputCfg.compress_mode          = compress;
        outputCfg.win.out_pix_format     = format;
        outputCfg.win.pixel_width        = prec;
        outputCfg.field_en               = 0;
        VIF_DRV_MSG("outputId=%u, chnId=%u format=%u prec=%u compress=%u x=%u y=%u w=%u h=%u enable=%u \n", outputId, chnId,
                        format, prec, compress, x, y, w, h, enable);
        if (enable)
        {
            DRV_VIF_VirtOutputCfg(outputId, chnId, &outputCfg);
            DRV_VIF_VirtEnableOutput(outputId);
        }
        else
        {
            DRV_VIF_VirtDisableOutput(outputId);
        }
    }
    else
    {
        goto BAD_ARG;
    }
    return;

BAD_ARG:
    VIF_DRV_ERR("bad command: %s\n", pCmdStr);
}

static void _DRV_VIF_PrintBank(void *p_opt, u16 bank, const void *p_bank_vaddr, char *prefix)
{
    u32                         length  = VIF_REG_BANK_LEN;
    u32                         i       = 0;
    const u16 *                 address = p_bank_vaddr;
    DRV_VIF_DrvVifRegDumpOpt_t *pOpt    = p_opt;
    CamProcSeqFile_t *          out     = pOpt->p_out;

    CamProcSeqPrintf(out, "\r\n%s BANK 0x%.4X\r\n", "  ", bank);
    CamProcSeqPrintf(out, "%s %.2X| ", prefix, 0);
    while (length--)
    {
        CamProcSeqPrintf(out, "%04X ", *address++);
        if (!(++i & 0x7) || !length)
        {
            if (!length)
            {
                while (i++ & 0x7)
                    CamProcSeqPrintf(out, "__ ");
            }
            CamProcSeqPrintf(out, "\n");
            if (length)
                CamProcSeqPrintf(out, "%s %.2X| ", prefix, i);
        }
    }
}

void DRV_VIF_RegDump(void *m)
{
    DRV_VIF_DrvVifRegDumpOpt_t opt;

    opt.p_out       = m;
    opt.fpPrintBank = _DRV_VIF_PrintBank;
    HAL_VIF_RegDump(&opt);
}

char g_sLastErrMsg[VIF_LAST_ERR_MSG_LEN];

void DRV_VIF_SetLastErrMsg(const char *fmt, ...)
{
    va_list args;

    va_start(args, fmt);
    g_sLastErrMsg[VIF_LAST_ERR_MSG_LEN - 1] = 0;
    CamOsVsnprintf(g_sLastErrMsg, VIF_LAST_ERR_MSG_LEN, fmt, args);
    va_end(args);
}

void DRV_VIF_ShowLastErrMsg(void *m)
{
    CamProcSeqPrintf(m, "%s", g_sLastErrMsg);
}
