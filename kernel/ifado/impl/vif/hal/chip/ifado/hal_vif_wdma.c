#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "../../pub/hal_vif_datatype_pub.h"
#include "hal_vif_datatype.h"
#include "../../../drv/pub/drv_vif_datatype.h"
#include "reg_isp_dmag.h"
#include "reg_isp_xvr.h"
#include "reg_sgdma.h"
#include "hal_vif_wdma.h"
#include "../../../drv/inc/drv_vif_log.h"
#include "hal_vif.h"

#define VIF_WDMA_ID_MAX 8

typedef struct
{
    volatile infinity6d_reg_isp_dmag *wdma_cfg[VIF_WDMA_ID_MAX];
    void *reserved;
    volatile infinity6d_reg_sgdma *sgdma_cfg[VIF_WDMA_ID_MAX];
} VifWdmaHandle_t;

#define REG_ISP_DMAG0_BASE 0x1F26A000
#define REG_ISP_DMAG1_BASE 0x1F26A200
#define REG_SGDMA0_BASE    0x1F26B000
#define REG_SGDMA1_BASE    0x1F26B200
#define REG_BANK_SIZE      0x200

VifWdmaHandle_t *g_VifWdmaHandle;

volatile infinity6d_reg_isp_dmag *_HAL_VIF_WdmaBase(u32 sgdma_id)
{
    switch (sgdma_id)
    {
        case 0:
            return g_VifWdmaHandle->wdma_cfg[0];
        case 1:
            return g_VifWdmaHandle->wdma_cfg[1];
        case 2:
            return g_VifWdmaHandle->wdma_cfg[2];
        case 3:
            return g_VifWdmaHandle->wdma_cfg[3];
        case 4:
            return g_VifWdmaHandle->wdma_cfg[4];
        case 5:
            return g_VifWdmaHandle->wdma_cfg[5];
        case 6:
            return g_VifWdmaHandle->wdma_cfg[6];
        case 7:
            return g_VifWdmaHandle->wdma_cfg[7];
        default:
            return NULL;
    }
}

volatile infinity6d_reg_sgdma *_HAL_VIF_SgdmaBase(u32 sgdma_id)
{
    switch (sgdma_id)
    {
        case 0:
            return g_VifWdmaHandle->sgdma_cfg[0];
        case 1:
            return g_VifWdmaHandle->sgdma_cfg[1];
        case 2:
            return g_VifWdmaHandle->sgdma_cfg[2];
        case 3:
            return g_VifWdmaHandle->sgdma_cfg[3];
        case 4:
            return g_VifWdmaHandle->sgdma_cfg[4];
        case 5:
            return g_VifWdmaHandle->sgdma_cfg[5];
        case 6:
            return g_VifWdmaHandle->sgdma_cfg[6];
        case 7:
            return g_VifWdmaHandle->sgdma_cfg[7];
        default:
            return NULL;
    }
}

int HAL_VIF_WdmaSwTrig(u32 sgdma_id)
{
    volatile infinity6d_reg_sgdma *reg = _HAL_VIF_SgdmaBase(sgdma_id);

    reg->reg_trigger_md = 2;
    reg->reg_trigger    = 1;
    return 0;
}

int HAL_VIF_WdmaGetMiuReqParam(u32 sgdma_id, IspWdmaCfg_t *ptWdmaCfg, int width, int height, ISP_DATAPRECISION prec)
{
    ptWdmaCfg->u8MiuReqThrd = 0x2C;
    ptWdmaCfg->u8MiuReqMax  = 0x2C;
    return 0;
}

int HAL_VIF_WdmaGetReqBustNum(u32 sgdma_id, int *num)
{
    volatile infinity6d_reg_sgdma *reg = _HAL_VIF_SgdmaBase(sgdma_id);

    *num = 0;
    *num = reg->reg_wreqmax;
    return 0;
}

int HAL_VIF_WdmaGetReqThd(u32 sgdma_id, int *thd)
{
    volatile infinity6d_reg_sgdma *reg = _HAL_VIF_SgdmaBase(sgdma_id);

    *thd = reg->reg_wreqth;
    return 0;
}

int HAL_VIF_WdmaReqThd(u32 sgdma_id, int thd)
{
    volatile infinity6d_reg_sgdma *reg = _HAL_VIF_SgdmaBase(sgdma_id);

    if (thd > 0x1FF)
        thd = 0x1FF;
    reg->reg_wreqth = thd;
    reg->reg_wsize  = 4;
    return 0;
}

int HAL_VIF_WdmaReqHighPriThd(u32 sgdma_id, int thd)
{
    volatile infinity6d_reg_sgdma *reg = _HAL_VIF_SgdmaBase(sgdma_id);

    if (thd > 0x1FF)
        thd = 0x1FF;
    reg->reg_wqosth = thd;
    return 0;
}

int HAL_VIF_WdmaSetHighPri(u32 sgdma_id, u8 enable)
{
    return 0;
}

int HAL_VIF_WdmaReqBustNum(u32 sgdma_id, int num)
{
    volatile infinity6d_reg_sgdma *reg = _HAL_VIF_SgdmaBase(sgdma_id);

    if (num > 0xFF)
        num = 0xFF;
    reg->reg_wreqmax = num;
    return 0;
}

int HAL_VIF_WdmaStatusClear(u32 sgdma_id)
{
    volatile infinity6d_reg_sgdma *reg = _HAL_VIF_SgdmaBase(sgdma_id);

    reg->reg_wstatus_clr = 1;
    return 0;
}

int HAL_VIF_WdmaBaseAddr(u32 sgdma_id, ss_miu_addr_t addr, u8 u8Skip)
{
    volatile infinity6d_reg_sgdma *reg = _HAL_VIF_SgdmaBase(sgdma_id);

    reg->reg_wskip    = u8Skip;
    reg->reg_waddr0   = (addr >> 4) & 0xFFFF;
    reg->reg_waddr0_1 = (addr >> 20) & 0xFFFF;
    return 0;
}

int HAL_VIF_WdmaBase1Addr(u32 sgdma_id, ss_miu_addr_t addr, u8 u8Skip)
{
    volatile infinity6d_reg_sgdma *reg = _HAL_VIF_SgdmaBase(sgdma_id);

    reg->reg_wskip    = u8Skip;
    reg->reg_waddr1   = (addr >> 4) & 0xFFFF;
    reg->reg_waddr1_1 = (addr >> 20) & 0xFFFF;
    return 0;
}

void HAL_VIF_WdmaFifoPush(u32 sgdma_id)
{
    volatile infinity6d_reg_sgdma *reg = _HAL_VIF_SgdmaBase(sgdma_id);

    reg->reg_waddr_fifo_push = 1;
}

int HAL_VIF_WdmaDataPrecision(u32 sgdma_id, ISP_DATAPRECISION prec)
{
    volatile infinity6d_reg_isp_dmag *reg = _HAL_VIF_WdmaBase(sgdma_id);
    u32 mode;

    switch (prec)
    {
        case ISP_DATAPRECISION_8:
            mode = 0;
            break;
        case ISP_DATAPRECISION_10:
            mode = 1;
            break;
        case ISP_DATAPRECISION_16:
            mode = 2;
            break;
        case ISP_DATAPRECISION_12:
            mode = 3;
            break;
        case ISP_DATAPRECISION_1T4P_8:
            mode = 4;
            break;
        case ISP_DATAPRECISION_1T4P_10:
            mode = 5;
            break;
        case ISP_DATAPRECISION_1T4P_16:
        case ISP_DATAPRECISION_FBC_12:
            mode = 6;
            break;
        case ISP_DATAPRECISION_1T4P_12:
            mode = 7;
            break;
        default:
            if (DRV_VIF_GetLogLv() & 2)
                CamOsPrintf("[%s] %d Unsupported data precision!\n", __FUNCTION__, 255);
            return -1;
    }
    if (DRV_VIF_GetLogLv() & 2)
        CamOsPrintf("[%s] %d pipe %u data precision %u !\n", __FUNCTION__, 259, sgdma_id, mode);
    reg->reg_isp_wdma_mode_ch0 = mode;
    return 0;
}

int HAL_VIF_WdmaSetPitchDirect(u32 sgdma_id, int width, int height, int widthpixels)
{
    volatile infinity6d_reg_sgdma *reg = _HAL_VIF_SgdmaBase(sgdma_id);

    reg->reg_wpitch        = width;
    reg->reg_wwidth        = width;
    reg->reg_wwidth_pixels = widthpixels;
    reg->reg_wheight       = height;
    return 0;
}

int HAL_VIF_WdmaSetLineCntHit(u32 sgdma_id, int LineCnt)
{
    volatile infinity6d_reg_sgdma *reg = _HAL_VIF_SgdmaBase(sgdma_id);

    reg->reg_wirqlinex = LineCnt;
    return 0;
}

int HAL_VIF_WdmaUpdatePitch(u32 sgdma_id, unsigned int pitch)
{
    volatile infinity6d_reg_sgdma *reg;

    if (pitch)
    {
        reg             = _HAL_VIF_SgdmaBase(sgdma_id);
        reg->reg_wpitch = pitch;
    }
    return 0;
}

int HAL_VIF_SenDataPrecision(u32 sgdma_id, ISP_DATAPRECISION fmt)
{
    volatile infinity6d_reg_isp_dmag *reg = _HAL_VIF_WdmaBase(sgdma_id & ~3);

    switch (sgdma_id & 3)
    {
        case 0:
            reg->reg_isp_sensor0_format = fmt;
            break;
        case 1:
            reg->reg_isp_sensor1_format = fmt;
            break;
        case 2:
            reg->reg_isp_sensor2_format = fmt;
            break;
        case 3:
            reg->reg_isp_sensor3_format = fmt;
            break;
    }
    return 0;
}

#define VIF_WDMA_PITCH_MAX 0xFFF

int HAL_VIF_WdmaSetPitch(u32 sgdma_id, int width, int height, ISP_DATAPRECISION prec)
{
    volatile infinity6d_reg_sgdma *reg = _HAL_VIF_SgdmaBase(sgdma_id);
    u32 pitch;
    int pixels;

    switch (prec)
    {
        case ISP_DATAPRECISION_8:
            pitch  = (width + 15) * 8 / 128;
            pixels = 1;
            break;
        case ISP_DATAPRECISION_10:
            pitch  = width * 10 / 128;
            pixels = 1;
            break;
        case ISP_DATAPRECISION_16:
            pitch  = (width + 7) * 16 / 128;
            pixels = 1;
            break;
        case ISP_DATAPRECISION_12:
            pitch  = width * 12 / 128;
            pixels = 1;
            break;
        case ISP_DATAPRECISION_1T4P_8:
            pitch  = (width + 15) / 16;
            pixels = 4;
            break;
        case ISP_DATAPRECISION_1T4P_10:
            pitch  = (width + 63) / 64 * 5;
            pixels = 4;
            break;
        case ISP_DATAPRECISION_1T4P_16:
            pitch  = (width + 7) / 8;
            pixels = 4;
            break;
        case ISP_DATAPRECISION_1T4P_12:
        case ISP_DATAPRECISION_CE:
            pitch  = (width + 31) / 32 * 3;
            pixels = 4;
            prec   = ISP_DATAPRECISION_1T4P_12;
            break;
        case ISP_DATAPRECISION_FBC_12:
            pitch  = (width + 15) / 16;
            pixels = 8;
            break;
        default:
            return -1;
    }
    if (pitch >= VIF_WDMA_PITCH_MAX)
        pitch = VIF_WDMA_PITCH_MAX;

    HAL_VIF_SenDataPrecision(sgdma_id, prec);
    reg->reg_wpitch        = pitch;
    reg->reg_wwidth        = pitch;
    reg->reg_wwidth_pixels = (width - 1 + pixels) / pixels;
    reg->reg_wheight       = height;
    return 0;
}

int HAL_VIF_WdmaEnable(u32 sgdma_id, u8 enable)
{
    volatile infinity6d_reg_sgdma *reg = _HAL_VIF_SgdmaBase(sgdma_id);

    if (reg->reg_wdma_en != enable)
        reg->reg_wdma_en = enable;
    return 0;
}

int HAL_VIF_Wdmanofifoemptyirq(u32 sgdma_id, u8 enable)
{
    volatile infinity6d_reg_sgdma *reg = _HAL_VIF_SgdmaBase(sgdma_id);

    if (enable)
        reg->reg_w_nofifoemptyirq_md = 3;
    else
        reg->reg_w_nofifoemptyirq_md = 1;
    return 0;
}

int HAL_VIF_4PixelDataPakAtMsbToWdma(u32 sgdma_id, u8 enable)
{
    volatile infinity6d_reg_isp_dmag *reg = _HAL_VIF_WdmaBase(sgdma_id & ~3);

    switch (sgdma_id & 1)
    {
        case 0:
            reg->reg_p0_dma_pk_msb = enable;
            break;
        case 1:
            reg->reg_p1_dma_pk_msb = enable;
            break;
    }
    return 0;
}

int HAL_VIF_WdmaSetFrameIndexMode(u32 sgdma_id, u16 frame_index_mode)
{
    volatile infinity6d_reg_sgdma *reg = _HAL_VIF_SgdmaBase(sgdma_id);

    if (frame_index_mode >= 1)
        frame_index_mode = 1;
    reg->reg_wfield_md = frame_index_mode;
    return 0;
}

int HAL_VIF_WdmaFbcEnable(u32 sgdma_id, u8 enable)
{
    volatile infinity6d_reg_isp_dmag *reg = _HAL_VIF_WdmaBase(sgdma_id & ~3);

    switch (sgdma_id & 3)
    {
        case 0:
            reg->reg_fbc0_enable = enable;
            break;
        case 1:
            reg->reg_fbc1_enable = enable;
            break;
        case 2:
            reg->reg_fbc2_enable = enable;
            break;
        case 3:
            reg->reg_fbc3_enable = enable;
            break;
    }
    return 0;
}

int HAL_VIF_WdmaFbcVsyncSel(u32 sgdma_id)
{
    volatile infinity6d_reg_isp_dmag *reg = _HAL_VIF_WdmaBase(sgdma_id & ~3);

    reg->reg_fbc_vs_sel = 3;
    return 0;
}

int HAL_VIF_WdmaFbcWidth(u32 sgdma_id, u32 Width)
{
    volatile infinity6d_reg_isp_dmag *reg = _HAL_VIF_WdmaBase(sgdma_id & ~3);

    switch (sgdma_id & 3)
    {
        case 0:
            reg->reg_fbc0_imgw_m1 = Width - 1;
            break;
        case 1:
            reg->reg_fbc1_imgw_m1 = Width - 1;
            break;
        case 2:
            reg->reg_fbc2_imgw_m1 = Width - 1;
            break;
        case 3:
            reg->reg_fbc3_imgw_m1 = Width - 1;
            break;
    }
    return 0;
}

int HAL_VIF_WdmaFieldModeConfig(u32 sgdma_id, u8 field_mode, u8 field_nums)
{
    volatile infinity6d_reg_sgdma *reg = _HAL_VIF_SgdmaBase(sgdma_id);

    reg->reg_wfifo_mode = 1;
    reg->reg_wfifo_nums = field_nums;
    return 0;
}

int HAL_VIF_WdmaFifoBaseClr(u32 sgdma_id)
{
    volatile infinity6d_reg_sgdma *reg = _HAL_VIF_SgdmaBase(sgdma_id);

    reg->reg_wbase_clr = 1;
    return 0;
}

int HAL_VIF_WdmaGetInfo(u32 sgdma_id, u8 sel, IspDmaInfo_u *info)
{
    volatile infinity6d_reg_sgdma *reg = _HAL_VIF_SgdmaBase(sgdma_id);
    IspWinfo_u winfo;
    u32 winfo_sel;
    u32 check;

    switch (sel)
    {
        case 0:
            winfo_sel = 0;
            break;
        case 1:
            winfo_sel = 3;
            break;
        case 2:
            winfo_sel = 4;
            break;
        case 3:
        case 4:
        case 5:
        case 13:
            winfo_sel = 1;
            break;
        case 6:
        case 7:
            winfo_sel = 2;
            break;
        case 8:
            winfo_sel = 0x12;
            break;
        case 9:
            winfo_sel = 5;
            break;
        case 10:
            winfo_sel = 6;
            break;
        case 11:
            winfo_sel = 0x21;
            break;
        case 12:
            winfo_sel = 0x22;
            break;
        default:
            winfo_sel = 0;
            break;
    }

    reg->reg_winfo_sel = winfo_sel;
    if (reg->reg_winfo_sel != winfo_sel)
    {
        reg->reg_winfo_sel = winfo_sel;
        if (DRV_VIF_GetLogLv() & 2)
            CamOsPrintf("[%s]Set sel again\n", __FUNCTION__);
    }

    winfo.winfo = reg->reg_winfo | (reg->reg_winfo_1 << 16);
    check       = reg->reg_winfo | (reg->reg_winfo_1 << 16);
    if (winfo.winfo != check)
        winfo.winfo = reg->reg_winfo | (reg->reg_winfo_1 << 16);

    switch (sel)
    {
        case 0:
            info->wdma_done_base = winfo.baseinfo_sel0.done_addr;
            break;
        case 1:
            info->wdma_dv_done_base = winfo.baseinfo_sel3.dv_done_addr;
            break;
        case 2:
            info->wdma_finish_time = winfo.baseinfo_sel4.done_timer32;
            break;
        case 3:
            info->valid_cnt = winfo.baseinfo_sel1.valid_cnt;
            break;
        case 4:
            info->double_vfield = winfo.baseinfo_sel1.double_vfield;
            break;
        case 5:
            info->done_field = winfo.baseinfo_sel1.done_field;
            break;
        case 6:
            info->f_skip = winfo.baseinfo_sel2.f_skip;
            break;
        case 7:
            info->a_skip = winfo.baseinfo_sel2.a_skip;
            break;
        case 8:
            info->wdma_busy = winfo.baseinfo_sel12.working_period;
            break;
        case 9:
            info->q_addr = winfo.baseinfo_sel5.q_addr;
            break;
        case 10:
            info->wdma_current_time = winfo.baseinfo_sel6.cur_timer32;
            break;
        case 11:
            info->req_wait_cnt = winfo.baseinfo_sel21.wreq_down_cnt;
            info->req_sent_cnt = winfo.baseinfo_sel21.awdatacnt;
            break;
        case 12:
            info->req_valid_cnt = winfo.baseinfo_sel22.bvalidcnt;
            break;
        case 13:
            info->wptrm = winfo.baseinfo_sel1.wptrm;
            break;
        default:
            return -1;
    }
    return 0;
}

int HAL_VIF_GetWdmaStsInfo(u32 sgdma_id, IspDmaStsRaw_t *info)
{
    volatile infinity6d_reg_sgdma *reg = _HAL_VIF_SgdmaBase(sgdma_id);

    info->sts_addr          = reg->reg_statusff_rdata | (reg->reg_statusff_rdata_1 << 16);
    info->sts_time          = reg->reg_statusff_rdata_2 | (reg->reg_statusff_rdata_3 << 16);
    info->sts_flag.sts_info = reg->reg_statusff_rdata_4 | (reg->reg_statusff_rdata_5 << 16);
    return 0;
}

int HAL_VIF_WdmaTimerEnable(u32 sgdma_id, u8 enable)
{
    volatile infinity6d_reg_isp_dmag *reg = _HAL_VIF_WdmaBase(0);

    reg->reg_timer32_en = enable;
    return 0;
}

int HAL_VIF_Wdma2FieldTrigEnable(u32 sgdma_id, u8 enable, u8 irq)
{
    volatile infinity6d_reg_sgdma *reg = _HAL_VIF_SgdmaBase(sgdma_id);

    reg->reg_wfield_md      = enable;
    reg->reg_w2fieldirq_mode = irq;
    return 0;
}

int HAL_VIF_WdmaGetEvent(u32 sgdma_id, u8 *event)
{
    volatile infinity6d_reg_sgdma *reg = _HAL_VIF_SgdmaBase(sgdma_id);

    *event = reg->reg_wevent_status;
    return 0;
}

int HAL_VIF_WdmaEventClr(u32 sgdma_id, VifIspWdmaEvent_e event)
{
    volatile infinity6d_reg_sgdma *reg = _HAL_VIF_SgdmaBase(sgdma_id);

    reg->reg_wevent_clr = event;
    return 0;
}

int vif_unmap(void *addr);

int HAL_VIF_WdmaInit(void)
{
    VifWdmaHandle_t *handle = CamOsMemAlloc(sizeof(VifWdmaHandle_t));

    handle->wdma_cfg[0]  = CamOsIoremap(REG_ISP_DMAG0_BASE, REG_BANK_SIZE);
    handle->wdma_cfg[1]  = (void *)handle->wdma_cfg[0] + 0x8;
    handle->wdma_cfg[2]  = (void *)handle->wdma_cfg[0] + 0x10;
    handle->wdma_cfg[3]  = (void *)handle->wdma_cfg[0] + 0x18;
    handle->wdma_cfg[4]  = CamOsIoremap(REG_ISP_DMAG1_BASE, REG_BANK_SIZE);
    handle->wdma_cfg[5]  = (void *)handle->wdma_cfg[4] + 0x8;
    handle->wdma_cfg[6]  = (void *)handle->wdma_cfg[4] + 0x10;
    handle->wdma_cfg[7]  = (void *)handle->wdma_cfg[4] + 0x18;
    handle->sgdma_cfg[0] = CamOsIoremap(REG_SGDMA0_BASE, REG_BANK_SIZE);
    handle->sgdma_cfg[1] = (void *)handle->sgdma_cfg[0] + 0x80;
    handle->sgdma_cfg[2] = (void *)handle->sgdma_cfg[0] + 0x100;
    handle->sgdma_cfg[3] = (void *)handle->sgdma_cfg[0] + 0x180;
    handle->sgdma_cfg[4] = CamOsIoremap(REG_SGDMA1_BASE, REG_BANK_SIZE);
    handle->sgdma_cfg[5] = (void *)handle->sgdma_cfg[4] + 0x80;
    handle->sgdma_cfg[6] = (void *)handle->sgdma_cfg[4] + 0x100;
    handle->sgdma_cfg[7] = (void *)handle->sgdma_cfg[4] + 0x180;
    g_VifWdmaHandle      = handle;
    return 0;
}

void HAL_VIF_WdmaGetSizeInfo(u32 sgdma_id, WdmaInfo_t *info)
{
    volatile infinity6d_reg_sgdma *reg = _HAL_VIF_SgdmaBase(sgdma_id);

    info->uWidth  = reg->reg_wwidth;
    info->uHeight = reg->reg_wheight;
}

int HAL_VIF_WdmaDeinit(void)
{
    vif_unmap((void *)g_VifWdmaHandle->wdma_cfg[0]);
    vif_unmap((void *)g_VifWdmaHandle->wdma_cfg[4]);
    vif_unmap((void *)g_VifWdmaHandle->sgdma_cfg[0]);
    vif_unmap((void *)g_VifWdmaHandle->sgdma_cfg[4]);
    CamOsMemRelease(g_VifWdmaHandle);
    g_VifWdmaHandle = NULL;
    return 0;
}

int HAL_VIF_WdmaSetCrcMode(u32 sgdma_id, DRV_VIF_CrcMode_e CrcMode)
{
    volatile infinity6d_reg_sgdma *reg = _HAL_VIF_SgdmaBase(sgdma_id);

    reg->reg_crc_mode = CrcMode;
    return 0;
}

int HAL_VIF_ItuWdmaInit(void)
{
    return 0;
}

int HAL_VIF_GetWdmaWffNum(u32 u32WdmaGroupID, u32 *u32FifoNum)
{
    switch (u32WdmaGroupID)
    {
        case 0:
            *u32FifoNum = 2;
            break;
        case 1:
            *u32FifoNum = 1;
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
            *u32MaxSize = 0x100;
            break;
        case 1:
            *u32MaxSize = 0x80;
            break;
        default:
            break;
    }
    return 0;
}

int HAL_VIF_SetWdmaWffStart(u32 sgdma_id, u16 u16WffStart)
{
    volatile infinity6d_reg_sgdma *reg;
    u32 start = 0;

    switch (u16WffStart)
    {
        case 0:
            start = 0;
            break;
        case 0x80:
            start = 1;
            break;
        default:
            if (DRV_VIF_GetLogLv() & 2)
                CamOsPrintf("[%s] wdma fifo buff start:%d not support\n", __FUNCTION__, u16WffStart);
            return -1;
    }
    reg                 = _HAL_VIF_SgdmaBase(sgdma_id);
    reg->reg_wfifostart = start;
    return 0;
}

int HAL_VIF_GetFristWdmaIdbyGroup(u32 wdma_grp_id, u32 *wdma_id)
{
    *wdma_id = wdma_grp_id * 2;
    return 0;
}

int HAL_VIF_GetWdmaWffStart(u32 sgdma_id, u16 *u16WffStart)
{
    volatile infinity6d_reg_sgdma *reg = _HAL_VIF_SgdmaBase(sgdma_id);

    switch (reg->reg_wfifostart)
    {
        case 0:
            *u16WffStart = 0;
            break;
        case 1:
            *u16WffStart = 0x80;
            break;
        default:
            if (DRV_VIF_GetLogLv() & 2)
                CamOsPrintf("[%s] wdma fifo buff start:%d not support\n", __FUNCTION__, reg->reg_wfifostart);
            return -1;
    }
    return 0;
}

int HAL_VIF_SetWdmaWffSize(u32 sgdma_id, u16 u16WffSize)
{
    volatile infinity6d_reg_sgdma *reg;
    u32 size;

    switch (u16WffSize)
    {
        case 0x80:
            size = 3;
            break;
        case 0x100:
            size = 4;
            break;
        default:
            if (DRV_VIF_GetLogLv() & 2)
                CamOsPrintf("[%s] wdma fifo buff size:%d not support\n", __FUNCTION__, u16WffSize);
            return -1;
    }
    reg                = _HAL_VIF_SgdmaBase(sgdma_id);
    reg->reg_wfifosize = size;
    return 0;
}

int HAL_VIF_GetWdmaWffSize(u32 sgdma_id, u16 *u16WffSize)
{
    volatile infinity6d_reg_sgdma *reg = _HAL_VIF_SgdmaBase(sgdma_id);

    switch (reg->reg_wfifosize)
    {
        case 3:
            *u16WffSize = 0x80;
            break;
        case 4:
            *u16WffSize = 0x100;
            break;
        default:
            *u16WffSize = 0;
            if (DRV_VIF_GetLogLv() & 2)
                CamOsPrintf("[%s] wdma fifo buff size:%d not support\n", __FUNCTION__, reg->reg_wfifosize);
            return -1;
    }
    return 0;
}

int HAL_VIF_WdmaCusFrameId(u32 sgdma_id, u8 u8CusFrameId)
{
    volatile infinity6d_reg_sgdma *reg = _HAL_VIF_SgdmaBase(sgdma_id);

    reg->reg_wcustom = u8CusFrameId;
    return 0;
}

int HAL_VIF_WInfoPop(u32 sgdma_id)
{
    volatile infinity6d_reg_sgdma *reg = _HAL_VIF_SgdmaBase(sgdma_id);

    reg->reg_statusff_pop = 1;
    return 0;
}

int HAL_VIF_WinfoPopMode(u32 sgdma_id, u32 mode)
{
    volatile infinity6d_reg_sgdma *reg = _HAL_VIF_SgdmaBase(sgdma_id);

    reg->reg_statusff_donepush_md = mode;
    return 0;
}

u32 HAL_VIF_GetWinfoPopMode(u32 sgdma_id)
{
    volatile infinity6d_reg_sgdma *reg = _HAL_VIF_SgdmaBase(sgdma_id);

    return reg->reg_statusff_donepush_md;
}

int HAL_VIF_WdmaFbcReset(u32 sgdma_id, u8 bReset)
{
    volatile infinity6d_reg_isp_dmag *reg = _HAL_VIF_WdmaBase(sgdma_id);

    reg->reg_fbc_vs_val = bReset;
    return 0;
}

int HAL_VIF_WdmaPipeClkEn(u32 sgdma_id, u8 bEn)
{
    volatile infinity6d_reg_isp_xvr *reg = HAL_VIF_GetHandle(E_VIF_HANDLE_ISP_XVR);

    switch (sgdma_id)
    {
        case 0:
            reg->reg_isp_wdma00_clk_en = bEn;
            break;
        case 1:
            reg->reg_isp_wdma01_clk_en = bEn;
            break;
        default:
            if (DRV_VIF_GetLogLv() & 2)
                CamOsPrintf("[%s] Unsupported pipe num!\n", __FUNCTION__);
            return -1;
    }
    return 0;
}

int HAL_VIF_WdmaGateClkEn(u32 sgdma_id, u8 bEn)
{
    volatile infinity6d_reg_isp_xvr *reg = HAL_VIF_GetHandle(E_VIF_HANDLE_ISP_XVR);

    switch (sgdma_id)
    {
        case 0:
            if (reg->reg_isp_wdma00_gated_clk_en != bEn)
                reg->reg_isp_wdma00_gated_clk_en = bEn;
            break;
        case 1:
            if (reg->reg_isp_wdma01_gated_clk_en != bEn)
                reg->reg_isp_wdma01_gated_clk_en = bEn;
            break;
        case 4:
            if (reg->reg_isp_wdma10_gated_clk_en != bEn)
                reg->reg_isp_wdma10_gated_clk_en = bEn;
            break;
        default:
            if (DRV_VIF_GetLogLv() & 2)
                CamOsPrintf("[%s] Unsupported pipe num!\n", __FUNCTION__);
            return -1;
    }
    return 0;
}

int HAL_VIF_WdmaIrqClkEn(u8 bEn)
{
    volatile infinity6d_reg_isp_xvr *reg = HAL_VIF_GetHandle(E_VIF_HANDLE_ISP_XVR);

    if (reg->reg_isp_dma_irq_clk_en != bEn)
        reg->reg_isp_dma_irq_clk_en = bEn;
    return 0;
}
