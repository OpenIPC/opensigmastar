#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "hal_vif_datatype_pub.h"
#include "hal_vif_datatype.h"
#include "drv_vif_datatype.h"
#include "reg_isp_dmag.h"
#include "reg_isp_xvr.h"
#include "reg_sgdma.h"
#include "hal_vif_wdma.h"
#include "drv_vif_log.h"
#include "drv_vif_utils.h"
#include "hal_vif.h"
#include "vif_macros.h"

#define REG_ISP_DMAG0_BASE 0x1F26A000
#define REG_ISP_DMAG1_BASE 0x1F26A200
#define REG_SGDMA0_BASE    0x1F26B000
#define REG_SGDMA1_BASE    0x1F26B200
#define REG_SGDMA4_BASE    0x1F26B800
#define REG_BANK_SIZE      0x200
#define VIF_WDMA_PITCH_MAX 0xFFF
#define VIF_WDMA_PITCH_LIMIT(pitch) ((u32)(pitch) > VIF_WDMA_PITCH_MAX ? VIF_WDMA_PITCH_MAX : (pitch))
#define VIF_STA_WDMA_FIRST 16
#define VIF_STA_WDMA_MAX   20

typedef struct
{
    volatile reg_isp_dmag * wdma0_cfg;
    volatile reg_isp_dmag * wdma1_cfg;
    volatile reg_isp_sgdma *sgdma0_cfg;
    volatile reg_isp_sgdma *sgdma1_cfg;
    volatile reg_isp_sgdma *sgdma2_cfg;
    volatile reg_isp_sgdma *sgdma3_cfg;
    volatile reg_isp_sgdma *sgdma4_cfg;
    volatile reg_isp_sgdma *sgdma5_cfg;
    volatile reg_isp_sgdma *sgdma6_cfg;
    volatile reg_isp_sgdma *sgdma7_cfg;
    volatile reg_isp_sgdma *sgdma16_cfg;
    volatile reg_isp_sgdma *sgdma17_cfg;
    volatile reg_isp_sgdma *sgdma18_cfg;
    volatile reg_isp_sgdma *sgdma19_cfg;
} VifWdmaHandle_t;

VifWdmaHandle_t *gp_vifWdmaHandle;

volatile reg_isp_dmag *HAL_VIF_WdmaBase(u32 sgdma_id)
{
    switch (sgdma_id)
    {
        case 0:
        case 1:
        case 2:
        case 3:
            return gp_vifWdmaHandle->wdma0_cfg;
        case 4:
        case 5:
        case 6:
        case 7:
            return gp_vifWdmaHandle->wdma1_cfg;
        default:
            break;
    }
    return NULL;
}

volatile reg_isp_sgdma *HAL_VIF_SgdmaBase(u32 sgdma_id)
{
    switch (sgdma_id)
    {
        case 0:
            return gp_vifWdmaHandle->sgdma0_cfg;
        case 1:
            return gp_vifWdmaHandle->sgdma1_cfg;
        case 2:
            return gp_vifWdmaHandle->sgdma2_cfg;
        case 3:
            return gp_vifWdmaHandle->sgdma3_cfg;
        case 4:
            return gp_vifWdmaHandle->sgdma4_cfg;
        case 5:
            return gp_vifWdmaHandle->sgdma5_cfg;
        case 6:
            return gp_vifWdmaHandle->sgdma6_cfg;
        case 7:
            return gp_vifWdmaHandle->sgdma7_cfg;
        case 16:
            return gp_vifWdmaHandle->sgdma16_cfg;
        case 17:
            return gp_vifWdmaHandle->sgdma17_cfg;
        case 18:
            return gp_vifWdmaHandle->sgdma18_cfg;
        case 19:
            return gp_vifWdmaHandle->sgdma19_cfg;
        default:
            break;
    }
    return NULL;
}

int HAL_VIF_WdmaSwTrig(u32 sgdma_id)
{
    volatile reg_isp_sgdma *sgdma = HAL_VIF_SgdmaBase(sgdma_id);

    sgdma->reg_trigger_md = 2;
    sgdma->reg_trigger    = 1;
    return 0;
}

int HAL_VIF_WdmaGetMiuReqParam(u32 sgdma_id, VifIspWdmaCfg_t *ptWdmaCfg, int width, int height,
                               VifIspDataPrecision_e prec)
{
    ptWdmaCfg->u8MiuReqThrd = 0x37;
    ptWdmaCfg->u8MiuReqMax  = 0x37;
    return 0;
}

int HAL_VIF_WdmaGetReqBustNum(u32 sgdma_id, int *num)
{
    volatile reg_isp_sgdma *sgdma = HAL_VIF_SgdmaBase(sgdma_id);

    *num = 0;
    *num = sgdma->reg_wreqmax;
    return 0;
}

int HAL_VIF_WdmaGetReqThd(u32 sgdma_id, int *thd)
{
    volatile reg_isp_sgdma *sgdma = HAL_VIF_SgdmaBase(sgdma_id);

    *thd = sgdma->reg_wreqth;
    return 0;
}

int HAL_VIF_WdmaReqThd(u32 sgdma_id, int thd, u8 size)
{
    volatile reg_isp_sgdma *sgdma = HAL_VIF_SgdmaBase(sgdma_id);

    if (thd > 0x1FF)
        thd = 0x1FF;
    sgdma->reg_wreqth = thd;
    sgdma->reg_wsize  = size;
    return 0;
}

int HAL_VIF_WdmaReqHighPriThd(u32 sgdma_id, int thd)
{
    volatile reg_isp_sgdma *sgdma = HAL_VIF_SgdmaBase(sgdma_id);

    if (thd > 0x1FF)
        thd = 0x1FF;
    sgdma->reg_wqosth = thd;
    return 0;
}

int HAL_VIF_WdmaSetHighPri(u32 sgdma_id, u8 enable)
{
    return 0;
}

int HAL_VIF_WdmaReqBustNum(u32 sgdma_id, int num)
{
    volatile reg_isp_sgdma *sgdma = HAL_VIF_SgdmaBase(sgdma_id);

    if (num > 0xFF)
        num = 0xFF;
    sgdma->reg_wreqmax = num;
    return 0;
}

int HAL_VIF_WdmaStatusClear(u32 sgdma_id)
{
    volatile reg_isp_sgdma *sgdma = HAL_VIF_SgdmaBase(sgdma_id);

    sgdma->reg_wstatus_clr = 1;
    return 0;
}

int HAL_VIF_WdmaBaseAddr(u32 sgdma_id, ss_miu_addr_t addr, u8 u8Skip)
{
    volatile reg_isp_sgdma *sgdma = HAL_VIF_SgdmaBase(sgdma_id);

    sgdma->reg_wskip    = u8Skip;
    sgdma->reg_waddr0_0   = (addr >> 4) & 0xFFFF;
    sgdma->reg_waddr0_1 = (addr >> 20) & 0xFFFF;
    return 0;
}

int HAL_VIF_WdmaBase1Addr(u32 sgdma_id, ss_miu_addr_t addr, u8 u8Skip)
{
    volatile reg_isp_sgdma *sgdma = HAL_VIF_SgdmaBase(sgdma_id);

    sgdma->reg_wskip    = u8Skip;
    sgdma->reg_waddr1_0   = (addr >> 4) & 0xFFFF;
    sgdma->reg_waddr1_1 = (addr >> 20) & 0xFFFF;
    return 0;
}

void HAL_VIF_WdmaFifoPush(u32 sgdma_id)
{
    volatile reg_isp_sgdma *sgdma = HAL_VIF_SgdmaBase(sgdma_id);

    sgdma->reg_waddr_fifo_push = 1;
}

int HAL_VIF_WdmaDataPrecision(u32 sgdma_id, VifIspDataPrecision_e prec)
{
    volatile reg_isp_dmag *dma  = HAL_VIF_WdmaBase(sgdma_id);
    int                    mode = 0;

    switch (prec)
    {
        case E_ISP_DATAPRECISION_8:
            mode = 0;
            break;
        case E_ISP_DATAPRECISION_10:
            mode = 1;
            break;
        case E_ISP_DATAPRECISION_16:
            mode = 2;
            break;
        case E_ISP_DATAPRECISION_12:
            mode = 3;
            break;
        case E_ISP_DATAPRECISION_1T4P_8:
            mode = 4;
            break;
        case E_ISP_DATAPRECISION_1T4P_10:
            mode = 5;
            break;
        case E_ISP_DATAPRECISION_1T4P_16:
        case E_ISP_DATAPRECISION_FBC_12:
            mode = 6;
            break;
        case E_ISP_DATAPRECISION_1T4P_12:
            mode = 7;
            break;
        default:
            VIF_DRV_ERR("[%s] %d Unsupported data precision!\n", __FUNCTION__, 263);
            return -1;
    }
    VIF_DRV_MSG("[%s] %d pipe %u data precision %u !\n", __FUNCTION__, 267, sgdma_id, mode);

    switch (sgdma_id % 4)
    {
        case 0:
            dma->reg_isp_wdma_mode = mode;
            break;
        case 1:
            dma->reg_isp_wdma_mode_1 = mode;
            break;
        case 2:
            dma->reg_isp_wdma_mode_2 = mode;
            break;
        case 3:
            dma->reg_isp_wdma_mode_3 = mode;
            break;
    }
    return 0;
}

int HAL_VIF_WdmaSetPitchDirect(u32 sgdma_id, int width, int height, int widthpixels)
{
    volatile reg_isp_sgdma *sgdma = HAL_VIF_SgdmaBase(sgdma_id);

    sgdma->reg_wpitch        = width;
    sgdma->reg_wwidth        = width;
    sgdma->reg_wwidth_pixels = widthpixels;
    sgdma->reg_wheight       = height;
    return 0;
}

int HAL_VIF_WdmaSetLineCntHit(u32 sgdma_id, int LineCnt)
{
    volatile reg_isp_sgdma *sgdma = HAL_VIF_SgdmaBase(sgdma_id);

    sgdma->reg_wirqlinex = LineCnt;
    return 0;
}

int HAL_VIF_WdmaSetPitch(u32 sgdma_id, int width, int height, VifIspDataPrecision_e prec)
{
    int                     nomt = 0, denomt = 0, np1t = 0, pitch = 0;
    VifIspDataPrecision_e   ispDataPrec = prec;
    volatile reg_isp_sgdma *sgdma       = HAL_VIF_SgdmaBase(sgdma_id);

    switch (prec)
    {
        case E_ISP_DATAPRECISION_16:
            nomt   = 16;
            np1t   = 1;
            denomt = 8;
            pitch  = VIF_WDMA_PITCH_LIMIT((width + denomt - 1) * nomt / 128);
            break;
        case E_ISP_DATAPRECISION_12:
            nomt   = 12;
            np1t   = 1;
            denomt = 1;
            pitch  = VIF_WDMA_PITCH_LIMIT((width + denomt - 1) * nomt / 128);
            break;
        case E_ISP_DATAPRECISION_10:
            nomt   = 10;
            np1t   = 1;
            denomt = 1;
            pitch  = VIF_WDMA_PITCH_LIMIT((width + denomt - 1) * nomt / 128);
            break;
        case E_ISP_DATAPRECISION_8:
            nomt   = 8;
            np1t   = 1;
            denomt = 16;
            pitch  = VIF_WDMA_PITCH_LIMIT((width + denomt - 1) * nomt / 128);
            break;
        case E_ISP_DATAPRECISION_1T4P_16:
            nomt   = 1;
            np1t   = 4;
            denomt = 8;
            pitch  = VIF_WDMA_PITCH_LIMIT((width + denomt - 1) / denomt * nomt);
            break;
        case E_ISP_DATAPRECISION_1T4P_12:
        case E_ISP_DATAPRECISION_CE:
            nomt   = 3;
            np1t   = 4;
            denomt = 32;
            ispDataPrec = E_ISP_DATAPRECISION_1T4P_12;
            pitch  = VIF_WDMA_PITCH_LIMIT((width + denomt - 1) / denomt * nomt);
            break;
        case E_ISP_DATAPRECISION_1T4P_10:
            nomt   = 5;
            np1t   = 4;
            denomt = 64;
            pitch  = VIF_WDMA_PITCH_LIMIT((width + denomt - 1) / denomt * nomt);
            break;
        case E_ISP_DATAPRECISION_1T4P_8:
            nomt   = 1;
            np1t   = 4;
            denomt = 16;
            pitch  = VIF_WDMA_PITCH_LIMIT((width + denomt - 1) / denomt * nomt);
            break;
        case E_ISP_DATAPRECISION_FBC_12:
            nomt   = 1;
            np1t   = 8;
            denomt = 16;
            pitch  = VIF_WDMA_PITCH_LIMIT((width + denomt - 1) / denomt * nomt);
            break;
        default:
            return -1;
    }

    HAL_VIF_SenDataPrecision(sgdma_id, ispDataPrec);
    sgdma->reg_wpitch        = pitch;
    sgdma->reg_wwidth        = pitch;
    sgdma->reg_wwidth_pixels = (width + np1t - 1) / np1t;
    sgdma->reg_wheight       = height;
    return 0;
}

int HAL_VIF_WdmaUpdatePitch(u32 sgdma_id, unsigned int pitch)
{
    volatile reg_isp_sgdma *sgdma;

    if (pitch)
    {
        sgdma = HAL_VIF_SgdmaBase(sgdma_id);
        sgdma->reg_wpitch = pitch;
    }
    return 0;
}

int HAL_VIF_SenDataPrecision(u32 sgdma_id, VifIspDataPrecision_e fmt)
{
    volatile reg_isp_dmag *dma = HAL_VIF_WdmaBase(sgdma_id);
    int                    nVal = fmt & 0x3;

    switch (sgdma_id % 4)
    {
        case 0:
            dma->reg_isp_sensor0_format = nVal;
            break;
        case 1:
            dma->reg_isp_sensor1_format = nVal;
            break;
        case 2:
            dma->reg_isp_sensor2_format = nVal;
            break;
        case 3:
            dma->reg_isp_sensor3_format = nVal;
            break;
    }
    return 0;
}

int HAL_VIF_WdmaEnable(u32 sgdma_id, u8 enable)
{
    volatile reg_isp_sgdma *sgdma = HAL_VIF_SgdmaBase(sgdma_id);

    if (sgdma->reg_wdma_en != enable)
        sgdma->reg_wdma_en = enable;
    return 0;
}

int HAL_VIF_Wdmanofifoemptyirq(u32 sgdma_id, u8 enable)
{
    volatile reg_isp_sgdma *sgdma = HAL_VIF_SgdmaBase(sgdma_id);

    if (enable)
        sgdma->reg_w_nofifoemptyirq_md = 3;
    else
        sgdma->reg_w_nofifoemptyirq_md = 1;
    return 0;
}

int HAL_VIF_4PixelDataPakAtMsbToWdma(u32 sgdma_id, u8 enable)
{
    volatile reg_isp_dmag *dma = HAL_VIF_WdmaBase(sgdma_id);

    switch (sgdma_id % 4)
    {
        case 0:
            dma->reg_p0_dma_pk_msb = enable;
            break;
        case 1:
            dma->reg_p1_dma_pk_msb = enable;
            break;
        case 2:
            dma->reg_p2_dma_pk_msb = enable;
            break;
        case 3:
            dma->reg_p3_dma_pk_msb = enable;
            break;
    }
    return 0;
}

int HAL_VIF_WdmaSetFrameIndexMode(u32 sgdma_id, u16 frame_index_mode)
{
    volatile reg_isp_sgdma *sgdma = HAL_VIF_SgdmaBase(sgdma_id);

    if (frame_index_mode >= 1)
        frame_index_mode = 1;
    sgdma->reg_wfield_md = frame_index_mode;
    return 0;
}

int HAL_VIF_WdmaFbcEnable(u32 sgdma_id, u8 enable)
{
    volatile reg_isp_dmag *dma = HAL_VIF_WdmaBase(sgdma_id);

    switch (sgdma_id % 4)
    {
        case 0:
            dma->reg_fbc0_enable = enable;
            break;
        case 1:
            dma->reg_fbc1_enable = enable;
            break;
        case 2:
            dma->reg_fbc2_enable = enable;
            break;
        case 3:
            dma->reg_fbc3_enable = enable;
            break;
    }
    dma->reg_fbc_wreq_th = 0;
    return 0;
}

int HAL_VIF_WdmaFbcVsyncSel(u32 sgdma_id)
{
    volatile reg_isp_dmag *dma = HAL_VIF_WdmaBase(sgdma_id);

    dma->reg_fbc_vs_sel = 3;
    return 0;
}

int HAL_VIF_WdmaFbcWidth(u32 sgdma_id, u32 Width)
{
    volatile reg_isp_dmag *dma = HAL_VIF_WdmaBase(sgdma_id);

    switch (sgdma_id % 4)
    {
        case 0:
            dma->reg_fbc0_imgw_m1 = Width - 1;
            break;
        case 1:
            dma->reg_fbc1_imgw_m1 = Width - 1;
            break;
        case 2:
            dma->reg_fbc2_imgw_m1 = Width - 1;
            break;
        case 3:
            dma->reg_fbc3_imgw_m1 = Width - 1;
            break;
    }
    return 0;
}

int HAL_VIF_SetWffMode(u32 sgdma_id, u32 mode)
{
    volatile reg_isp_sgdma *sgdma = HAL_VIF_SgdmaBase(sgdma_id);

    sgdma->reg_wfifo_mode = mode;
    return 0;
}

int HAL_VIF_SetWdmaWffNum(u32 sgdma_id, u8 fifo_num)
{
    volatile reg_isp_sgdma *sgdma = HAL_VIF_SgdmaBase(sgdma_id);

    sgdma->reg_wfifo_nums = fifo_num;
    return 0;
}

int HAL_VIF_WdmaFifoBaseClr(u32 sgdma_id)
{
    volatile reg_isp_sgdma *sgdma = HAL_VIF_SgdmaBase(sgdma_id);

    sgdma->reg_wbase_clr = 1;
    return 0;
}

int HAL_VIF_WdmaGetInfo(u32 sgdma_id, u8 sel, VifIspDmaInfo_t *info)
{
    volatile reg_isp_sgdma *sgdma = HAL_VIF_SgdmaBase(sgdma_id);
    VIF_ISPWINFO_U          val;
    u32                     info0 = 0, info1 = 0;
    u8                      u8SelRemap = 0;

    switch (sel)
    {
        case 0:
            u8SelRemap = 0;
            break;
        case 1:
            u8SelRemap = 3;
            break;
        case 2:
            u8SelRemap = 4;
            break;
        case 3:
        case 4:
        case 5:
        case 14:
            u8SelRemap = 1;
            break;
        case 6:
        case 7:
            u8SelRemap = 2;
            break;
        case 8:
            u8SelRemap = 0x12;
            break;
        case 9:
            u8SelRemap = 5;
            break;
        case 10:
            u8SelRemap = 6;
            break;
        case 11:
            u8SelRemap = 7;
            break;
        case 12:
            u8SelRemap = 0x21;
            break;
        case 13:
            u8SelRemap = 0x22;
            break;
        default:
            break;
    }

    sgdma->reg_winfo_sel = u8SelRemap;
    if (sgdma->reg_winfo_sel != u8SelRemap)
    {
        sgdma->reg_winfo_sel = u8SelRemap;
        VIF_DRV_ERR("[%s]Set sel again\n", __FUNCTION__);
    }

    info0 = sgdma->reg_winfo_0 | (sgdma->reg_winfo_1 << 16);
    info1 = sgdma->reg_winfo_0 | (sgdma->reg_winfo_1 << 16);
    if (info0 != info1)
        val.winfo = sgdma->reg_winfo_0 | (sgdma->reg_winfo_1 << 16);
    else
        val.winfo = info1;

    switch (sel)
    {
        case 0:
            info->wdma_done_base = val.baseinfo_sel0.done_addr;
            break;
        case 1:
            info->wdma_dv_done_base = val.baseinfo_sel3.dv_done_addr;
            break;
        case 2:
            info->wdma_finish_time = val.baseinfo_sel4.done_timer32;
            break;
        case 3:
            info->valid_cnt = val.baseinfo_sel1.valid_cnt;
            break;
        case 4:
            info->double_vfield = val.baseinfo_sel1.double_vfield;
            break;
        case 5:
            info->done_field = val.baseinfo_sel1.done_field;
            break;
        case 6:
            info->f_skip = val.baseinfo_sel2.f_skip;
            break;
        case 7:
            info->a_skip = val.baseinfo_sel2.a_skip;
            break;
        case 8:
            info->wdma_busy = val.baseinfo_sel12.working_period;
            break;
        case 9:
            info->q_addr = val.baseinfo_sel5.q_addr;
            break;
        case 10:
            info->wdma_current_time = val.baseinfo_sel6.cur_timer32;
            break;
        case 11:
            info->current_custom = val.baseinfo_sel7.cur_customer;
            break;
        case 12:
            info->req_wait_cnt = val.baseinfo_sel21.wreq_down_cnt;
            info->req_sent_cnt = val.baseinfo_sel21.awdatacnt;
            break;
        case 13:
            info->req_valid_cnt = val.baseinfo_sel22.bvalidcnt;
            break;
        case 14:
            info->wptrm = val.baseinfo_sel1.wptrm;
            break;
        default:
            return -1;
    }
    return 0;
}

int HAL_VIF_GetWdmaStsReady(u32 wdma_id, VifIspDmaStsInfo_t *sts_info)
{
    volatile reg_isp_sgdma *sgdma = HAL_VIF_SgdmaBase(wdma_id);

    sts_info->sts_misc.sts_misc_all = sgdma->reg_statusff_rdata_5 << 16;
    return 0;
}

int HAL_VIF_GetWdmaStsInfo(u32 wdma_id, VifIspDmaStsInfo_t *sts_info)
{
    volatile reg_isp_sgdma *sgdma = HAL_VIF_SgdmaBase(wdma_id);

    sts_info->sts_addr              = sgdma->reg_statusff_rdata_0 | (sgdma->reg_statusff_rdata_1 << 16);
    sts_info->sts_time              = sgdma->reg_statusff_rdata_2 | (sgdma->reg_statusff_rdata_3 << 16);
    sts_info->sts_misc.sts_misc_all = sgdma->reg_statusff_rdata_4 | (sgdma->reg_statusff_rdata_5 << 16);
    return 0;
}

int HAL_VIF_WdmaTimerEnable(u32 sgdma_id, u8 enable)
{
    volatile reg_isp_dmag *dma = gp_vifWdmaHandle->wdma0_cfg;

    dma->reg_timer32_en = enable;
    return 0;
}

int HAL_VIF_Wdma2FieldTrigEnable(u32 sgdma_id, u8 enable, u8 irq)
{
    volatile reg_isp_sgdma *sgdma = HAL_VIF_SgdmaBase(sgdma_id);

    sgdma->reg_wfield_md      = enable;
    sgdma->reg_w2fieldirq_mode = irq;
    return 0;
}

int HAL_VIF_WdmaGetEvent(u32 sgdma_id, u8 *event)
{
    volatile reg_isp_sgdma *sgdma = HAL_VIF_SgdmaBase(sgdma_id);

    *event = sgdma->reg_wevent_status;
    return 0;
}

int HAL_VIF_WdmaEventClr(u32 sgdma_id, VifIspWdmaEvent_e event)
{
    volatile reg_isp_sgdma *sgdma = HAL_VIF_SgdmaBase(sgdma_id);

    sgdma->reg_wevent_clr = event;
    return 0;
}

int HAL_VIF_WdmaInit(void)
{
    VifWdmaHandle_t *handle = CamOsMemAlloc(sizeof(VifWdmaHandle_t));

    if (!handle)
        return -1;

    handle->wdma0_cfg   = CamOsIoremap(REG_ISP_DMAG0_BASE, REG_BANK_SIZE);
    handle->wdma1_cfg   = CamOsIoremap(REG_ISP_DMAG1_BASE, REG_BANK_SIZE);
    handle->sgdma0_cfg  = CamOsIoremap(REG_SGDMA0_BASE, REG_BANK_SIZE);
    handle->sgdma1_cfg  = (void *)handle->sgdma0_cfg + 0x80;
    handle->sgdma2_cfg  = (void *)handle->sgdma0_cfg + 0x100;
    handle->sgdma3_cfg  = (void *)handle->sgdma0_cfg + 0x180;
    handle->sgdma4_cfg  = CamOsIoremap(REG_SGDMA1_BASE, REG_BANK_SIZE);
    handle->sgdma5_cfg  = (void *)handle->sgdma4_cfg + 0x80;
    handle->sgdma6_cfg  = (void *)handle->sgdma4_cfg + 0x100;
    handle->sgdma7_cfg  = (void *)handle->sgdma4_cfg + 0x180;
    handle->sgdma16_cfg = CamOsIoremap(REG_SGDMA4_BASE, REG_BANK_SIZE);
    handle->sgdma17_cfg = (void *)handle->sgdma16_cfg + 0x80;
    handle->sgdma18_cfg = (void *)handle->sgdma16_cfg + 0x100;
    handle->sgdma19_cfg = (void *)handle->sgdma16_cfg + 0x180;
    gp_vifWdmaHandle = handle;

    if (!handle->wdma0_cfg || !handle->wdma1_cfg || !handle->sgdma0_cfg || !handle->sgdma4_cfg || !handle->sgdma16_cfg)
    {
        VIF_DRV_ERR("[%s] ioremap failed!\n", __FUNCTION__);
        HAL_VIF_WdmaDeinit();
        return -1;
    }
    return 0;
}

void HAL_VIF_WdmaGetSizeInfo(u32 sgdma_id, VifWdmaInfo_t *info)
{
    volatile reg_isp_sgdma *sgdma = HAL_VIF_SgdmaBase(sgdma_id);

    info->uWidth  = sgdma->reg_wwidth;
    info->uHeight = sgdma->reg_wheight;
}

int HAL_VIF_WdmaDeinit(void)
{
    DRV_VIF_Unmap((void *)gp_vifWdmaHandle->wdma0_cfg);
    DRV_VIF_Unmap((void *)gp_vifWdmaHandle->wdma1_cfg);
    DRV_VIF_Unmap((void *)gp_vifWdmaHandle->sgdma0_cfg);
    DRV_VIF_Unmap((void *)gp_vifWdmaHandle->sgdma4_cfg);
    DRV_VIF_Unmap((void *)gp_vifWdmaHandle->sgdma16_cfg);
    CamOsMemRelease(gp_vifWdmaHandle);
    gp_vifWdmaHandle = NULL;
    return 0;
}

int HAL_VIF_WdmaSetCrcMode(u32 sgdma_id, VifNewCrcMode_e CrcMode)
{
    volatile reg_isp_sgdma *sgdma = HAL_VIF_SgdmaBase(sgdma_id);

    sgdma->reg_crc_mode = CrcMode;
    return 0;
}

int HAL_VIF_GetWdmaWffNum(u32 u32WdmaGroupID, u32 *u32FifoNum)
{
    switch (u32WdmaGroupID)
    {
        case 0:
        case 1:
            *u32FifoNum = 4;
            break;
        default:
            break;
    }
    return 0;
}

int HAL_VIF_GetWdmaWffMaxSize(u32 u32WdmaGroupID, u32 *u32MaxSize)
{
    switch (u32WdmaGroupID)
    {
        case 0:
        case 1:
            *u32MaxSize = 0x200;
            break;
        default:
            break;
    }
    return 0;
}

int HAL_VIF_SetWdmaWffStart(u32 sgdma_id, u16 u16WffStart)
{
    volatile reg_isp_sgdma *sgdma = NULL;
    u8                      nVal  = 0;

    switch (u16WffStart)
    {
        case 0:
            nVal = 0;
            break;
        case 0x80:
            nVal = 1;
            break;
        case 0x100:
            nVal = 2;
            break;
        case 0x180:
            nVal = 3;
            break;
        default:
            VIF_DRV_ERR("[%s] wdma fifo buff start:%d not support\n", __FUNCTION__, u16WffStart);
            return -1;
    }
    sgdma                 = HAL_VIF_SgdmaBase(sgdma_id);
    sgdma->reg_wfifostart = nVal;
    return 0;
}

int HAL_VIF_GetFristWdmaIdbyGroup(u32 wdma_grp_id, u32 *wdmaId)
{
    *wdmaId = wdma_grp_id * 4;
    return 0;
}

int HAL_VIF_GetWdmaWffStart(u32 sgdma_id, u16 *u16WffStart)
{
    volatile reg_isp_sgdma *sgdma = HAL_VIF_SgdmaBase(sgdma_id);
    u16                     nVal  = sgdma->reg_wfifostart;

    switch (nVal)
    {
        case 0:
            *u16WffStart = 0;
            break;
        case 1:
            *u16WffStart = 0x80;
            break;
        case 2:
            *u16WffStart = 0x100;
            break;
        case 3:
            *u16WffStart = 0x180;
            break;
        default:
            VIF_DRV_ERR("[%s] wdma fifo buff start:%d not support\n", __FUNCTION__, u16WffStart);
            return -1;
    }
    return 0;
}

int HAL_VIF_SetWdmaWffSize(u32 sgdma_id, u16 u16WffSize)
{
    volatile reg_isp_sgdma *sgdma = NULL;
    u8                      nVal  = 0;

    switch (u16WffSize)
    {
        case 0x10:
            nVal = 0;
            break;
        case 0x80:
            nVal = 3;
            break;
        case 0x100:
            nVal = 4;
            break;
        case 0x200:
            nVal = 5;
            break;
        default:
            VIF_DRV_ERR("[%s] wdma fifo buff size:%d not support\n", __FUNCTION__, u16WffSize);
            return -1;
    }
    sgdma                = HAL_VIF_SgdmaBase(sgdma_id);
    sgdma->reg_wfifosize = nVal;
    return 0;
}

int HAL_VIF_GetWdmaWffSize(u32 sgdma_id, u16 *u16WffSize)
{
    volatile reg_isp_sgdma *sgdma = HAL_VIF_SgdmaBase(sgdma_id);
    u8                      nVal  = sgdma->reg_wfifosize;

    switch (nVal)
    {
        case 3:
            *u16WffSize = 0x80;
            break;
        case 4:
            *u16WffSize = 0x100;
            break;
        case 5:
            *u16WffSize = 0x200;
            break;
        default:
            *u16WffSize = 0;
            VIF_DRV_ERR("[%s] wdma fifo buff size:%d not support ", __FUNCTION__, u16WffSize);
            return -1;
    }
    return 0;
}

int HAL_VIF_WdmaCusFrameId(u32 sgdma_id, u8 u8CusFrameId)
{
    volatile reg_isp_sgdma *sgdma = HAL_VIF_SgdmaBase(sgdma_id);

    sgdma->reg_wcustom = u8CusFrameId;
    return 0;
}

int HAL_VIF_WInfoPop(u32 sgdma_id)
{
    volatile reg_isp_sgdma *sgdma = HAL_VIF_SgdmaBase(sgdma_id);

    sgdma->reg_statusff_pop = 1;
    return 0;
}

int HAL_VIF_WinfoPopMode(u32 sgdma_id, u32 mode)
{
    volatile reg_isp_sgdma *sgdma = HAL_VIF_SgdmaBase(sgdma_id);

    sgdma->reg_statusff_donepush_md = mode;
    return 0;
}

u32 HAL_VIF_GetWinfoPopMode(u32 sgdma_id)
{
    volatile reg_isp_sgdma *sgdma = HAL_VIF_SgdmaBase(sgdma_id);

    return sgdma->reg_statusff_donepush_md;
}

int HAL_VIF_WdmaFbcReset(u32 sgdma_id, u8 bReset)
{
    volatile reg_isp_dmag *dma = HAL_VIF_WdmaBase(sgdma_id);

    dma->reg_fbc_vs_val = bReset;
    return 0;
}

int HAL_VIF_WdmaPipeClkEn(u32 sgdma_id, u8 bEn)
{
    volatile reg_isp_xvr *xvrCfg = HAL_VIF_GetHandle(E_VIF_HANDLE_ISP_XVR);

    switch (sgdma_id)
    {
        case 0:
            if (xvrCfg->reg_isp_xvr_p0_enc_clk_en != bEn || xvrCfg->reg_isp_wdma00_clk_en != bEn)
            {
                xvrCfg->reg_isp_xvr_p0_enc_clk_en = bEn;
                xvrCfg->reg_isp_wdma00_clk_en     = bEn;
            }
            break;
        case 1:
            if (xvrCfg->reg_isp_xvr_p1_enc_clk_en != bEn || xvrCfg->reg_isp_wdma01_clk_en != bEn)
            {
                xvrCfg->reg_isp_xvr_p1_enc_clk_en = bEn;
                xvrCfg->reg_isp_wdma01_clk_en     = bEn;
            }
            break;
        case 2:
            if (xvrCfg->reg_isp_xvr_p2_enc_clk_en != bEn || xvrCfg->reg_isp_wdma02_clk_en != bEn)
            {
                xvrCfg->reg_isp_xvr_p2_enc_clk_en = bEn;
                xvrCfg->reg_isp_wdma02_clk_en     = bEn;
            }
            break;
        default:
            VIF_DRV_ERR("[%s] Unsupported pipe num!\n", __FUNCTION__);
            return -1;
    }
    return 0;
}

int HAL_VIF_WdmaGateClkEn(u32 sgdma_id, u8 bEn)
{
    volatile reg_isp_xvr *xvrCfg = HAL_VIF_GetHandle(E_VIF_HANDLE_ISP_XVR);

    switch (sgdma_id)
    {
        case 0:
            if (xvrCfg->reg_isp_wdma00_gated_clk_en != bEn)
                xvrCfg->reg_isp_wdma00_gated_clk_en = bEn;
            break;
        case 1:
            if (xvrCfg->reg_isp_wdma01_gated_clk_en != bEn)
                xvrCfg->reg_isp_wdma01_gated_clk_en = bEn;
            break;
        case 2:
            if (xvrCfg->reg_isp_wdma02_gated_clk_en != bEn)
                xvrCfg->reg_isp_wdma02_gated_clk_en = bEn;
            break;
        default:
            VIF_DRV_ERR("[%s] Unsupported pipe num!\n", __FUNCTION__);
            return -1;
    }
    return 0;
}

int HAL_VIF_WdmaIrqClkEn(u8 bEn)
{
    volatile reg_isp_xvr *xvrCfg = HAL_VIF_GetHandle(E_VIF_HANDLE_ISP_XVR);

    if (xvrCfg->reg_isp_dma_irq_clk_en != bEn)
        xvrCfg->reg_isp_dma_irq_clk_en = bEn;
    return 0;
}

int HAL_VIF_SetWdmaWSizeMax(u32 sgdma_id, u32 wsize_max)
{
    volatile reg_isp_sgdma *sgdma = HAL_VIF_SgdmaBase(sgdma_id);

    sgdma->reg_wsize_max = wsize_max;
    return 0;
}

int HAL_VIF_SetWdmaTriMode(u32 sgdma_id, u32 mode)
{
    volatile reg_isp_sgdma *sgdma = HAL_VIF_SgdmaBase(sgdma_id);

    sgdma->reg_trigger_md = mode;
    return 0;
}

int HAL_VIF_SetWdmaSkipMd(u32 sgdma_id, u8 en)
{
    volatile reg_isp_sgdma *sgdma = HAL_VIF_SgdmaBase(sgdma_id);

    sgdma->reg_skipmd = en;
    return 0;
}

void HAL_VIF_StaWdmaCfgInit(u32 sgdma_id)
{
    HAL_VIF_SetWdmaWffSize(sgdma_id, 0x10);
    HAL_VIF_SetWdmaWffNum(sgdma_id, 3);
    HAL_VIF_WdmaReqThd(sgdma_id, 4, 2);
    HAL_VIF_SetWdmaWSizeMax(sgdma_id, 2);
    HAL_VIF_WdmaReqHighPriThd(sgdma_id, 0x37);
    HAL_VIF_SetWffMode(sgdma_id, 1);
    HAL_VIF_SetWdmaTriMode(sgdma_id, 0);
    HAL_VIF_WdmaFifoBaseClr(sgdma_id);
}

void HAL_VIF_IfStaWdmaDeInit(void)
{
    u32 staWdmaId = 0;

    for (staWdmaId = VIF_STA_WDMA_FIRST; staWdmaId < VIF_STA_WDMA_MAX; staWdmaId++)
        HAL_VIF_WdmaEnable(staWdmaId, 0);
}

u32 g_pushCnt;

int HAL_VIF_MultiPushSet(VIF_MultiPush_t cfg)
{
    u8 pCnt = 0;

    HAL_VIF_WdmaFifoPush(cfg.StaPipeSel[0]);
    HAL_VIF_WdmaFifoPush(cfg.StaPipeSel[1]);
    for (pCnt = 0; pCnt < cfg.PipeNum; pCnt++)
    {
        if (cfg.PipeSel[pCnt] < 3)
            HAL_VIF_WdmaFifoPush(cfg.PipeSel[pCnt]);
    }
    return 0;
}
