#include "cam_os_wrapper.h"
#include "../../../../../include/common/mhal_common.h"
#include "../../../common/drv_ms_isp_general_vif.h"
#include "../pub/hal_isp_vif.h"
#include "../inc/arch/infinity6c_reg_isp0.h"
#include "../inc/arch/infinity6c_reg_isp1.h"
#include "../inc/arch/infinity6c_reg_isp_dmag.h"
#include "../inc/arch/infinity6c_reg_isp_xvr.h"
#include "../inc/arch/infinity6c_reg_CLKGEN.h"
#include "../inc/arch/infinity6c_reg_sgdma.h"
#include "../inc/hal_isp_private_vif.h"
#include "../../../common/isp_sys_api_vif.h"

int HalVifIspGetDmaIspPipeIdByCh(unsigned int nCh, VifIspWdmaId_e *peIspDmaId, VifIspPipe_e *peIspPipeId);
static inline volatile infinity6c_reg_isp_dmag *_HalVifIspWdmaBase(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id);
static volatile infinity6c_reg_sgdma *_HalVifIspSgdmaBase(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id);
int HalVifIspWdmaSwTrig(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id);
int HalVifIspWdmaGetMiuReqParam(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id, IspWdmaCfg_t *ptWdmaCfg, int width, int height, ISP_DATAPRECISION prec);
int HalVifIspWdmaGetReqBustNum(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id, int *num);
int HalVifIspWdmaGetReqThd(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id, int *thd);
int HalVifIspWdmaReqThd(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id, int thd);
int HalVifIspWdmaReqHighPriThd(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id, int thd);
inline int HalVifIspWdmaSetHighPri(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id, MS_BOOL enable);
int HalVifIspWdmaReqBustNum(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id, int num);
int HalVifIspWdmaStatusClear(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id);
int HalVifIspWdmaBaseAddr(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id, ss_miu_addr_t addr, u8 u8Skip);
int HalVifIspWdmaBase1Addr(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id, ss_miu_addr_t addr, u8 u8Skip);
void HalVifIspWdmaFifoPush(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id);
int HalVifIspWdmaDataPrecision(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id, ISP_DATAPRECISION prec);
int HalVifIspWdmaFBCVsyncSel(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id);
int HalVifIspWdmaSetPitchDirect(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id, int width, int height, int widthpixels);
int HalVifIspWdmaSetLineCntHit(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id, int LineCnt);
int HalVifIspWdmaSetPitch(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id, int width, int height, ISP_DATAPRECISION prec);
int HalVifIspWdmaUpdatePitch(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id, unsigned int pitch);
int HalVifIspSenDataPrecision(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id, ISP_DATAPRECISION fmt);
int HalVifIspWdmaReset(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id);
int HalVifIspAffReset(ISP_HAL_HANDLE hnd, unsigned int nAffId);
int HalVifIspAffClkEnable(ISP_HAL_HANDLE hnd, u8 nAffId, u8 nEnable);
int HalVifIspWdmaEnable(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id, MS_BOOL enable);
int HalVifIspWdmanofifoemptyirq(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id, MS_BOOL enable);
int HalVifIspRawStoreMode(ISP_HAL_HANDLE hnd, VifIspWdmaId_e isp_dma_id, VifIspWdmaPosition_e isp_dma_pos, u32 ulmode);
int HalVifIsp4PixelDataPakAtMsbToWdma(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id, MS_BOOL enable);
int HalVifIspWdmaSetFrameIndexMode(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id, u16 frame_index_mode);
int HalVifIspWdmaFbcEnable(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id, MS_BOOL enable);
int HalVifIspWdmaFbcWidth(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id, u32 Width);
int HalVifIspWdmaFieldModeConfig(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id, u8 field_mode, u8 field_nums);
int HalVifIspWdmaSetFifoStart(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id);
int HalVifIspWdmaFifoBaseClr(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id);
int HalVifIspWdmaGetInfo(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id, u8 sel, IspDmaInfo_u *info);
int HalVifIspWdmaBaseUpmodeEnable(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id, MS_BOOL enable);
int HalVifIspWdmaTimerEnable(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id, MS_BOOL enable);
int HalVifIspWdma2FieldTrigEnable(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id, MS_BOOL enable, MS_BOOL irq);
int HalVifIspWdmaGetEvent(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id, u8 *event);
int HalVifIspWdmaEventClr(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id, VifIspWdmaEvent_e event);
int HalVifIspInit(ISP_HAL_HANDLE *p_handle);
void HalVifIspGetDmaInfo(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id, WdmaInfo_t *info);
void HalVifIspGetSubDmaInfo(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id, WdmaInfo_t *info);
int HalVifIspDeinit(ISP_HAL_HANDLE hnd);
int HalVifIspWdmaSetCrcMode(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id, MHalCrcMode_e CrcMode);
int HalVifIspItuWdmaInit(ISP_HAL_HANDLE hnd);
inline int HalVifIspWdmaWffStart(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id, u16 u16WffStart);
inline int HalVifIspWdmaWffGetStart(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id, u16 *u16WffStart);
int HalVifIspWdmaWffSize(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id, u16 u16WffSize);
int HalVifIspWdmaWffGetSize(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id, u16 *u16WffSize);

int HalVifIspGetDmaIspPipeIdByCh(unsigned int nCh, VifIspWdmaId_e *peIspDmaId, VifIspPipe_e *peIspPipeId)
{
    switch (nCh)
    {
        case 0:
            *peIspDmaId = E_ISP_DMA_PIPE_0;
            *peIspPipeId = E_ISP_PIPE_0;
            break;
        case 1:
            *peIspDmaId = E_ISP_DMA_PIPE_1;
            *peIspPipeId = E_ISP_PIPE_1;
            break;
        case 2:
            *peIspDmaId = E_ISP_DMA_PIPE_2;
            *peIspPipeId = E_ISP_PIPE_2;
            break;
        case 3:
            *peIspDmaId = E_ISP_DMA_PIPE_3;
            *peIspPipeId = E_ISP_PIPE_0;
            break;
        default:
            *peIspDmaId = E_ISP_DMA_PIPE_0;
            *peIspPipeId = E_ISP_PIPE_0;
            break;
    }

    return 0;
}

static inline volatile infinity6c_reg_isp_dmag *_HalVifIspWdmaBase(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id)
{
    switch (id)
    {
        case E_ISP_DMA_PIPE_0:
            return ((isp_handle_t *)hnd)->wdma0_cfg;
        case E_ISP_DMA_PIPE_1:
            return ((isp_handle_t *)hnd)->wdma1_cfg;
        case E_ISP_DMA_PIPE_2:
            return ((isp_handle_t *)hnd)->wdma2_cfg;
        case E_ISP_DMA_PIPE_3:
            return ((isp_handle_t *)hnd)->wdma3_cfg;
        default:
            return NULL;
    }
}

static volatile infinity6c_reg_sgdma *_HalVifIspSgdmaBase(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id)
{
    switch (id)
    {
        case E_ISP_DMA_PIPE_0:
            return ((isp_handle_t *)hnd)->sgdma0_cfg;
        case E_ISP_DMA_PIPE_1:
            return ((isp_handle_t *)hnd)->sgdma1_cfg;
        case E_ISP_DMA_PIPE_2:
            return ((isp_handle_t *)hnd)->sgdma2_cfg;
        case E_ISP_DMA_PIPE_3:
            return ((isp_handle_t *)hnd)->sgdma3_cfg;
        default:
            return NULL;
    }
}

int HalVifIspWdmaSwTrig(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id)
{
    volatile infinity6c_reg_sgdma *sgdma = _HalVifIspSgdmaBase(hnd, id);

    sgdma->reg_trigger_md = 2;
    sgdma->reg_trigger = 1;

    return 0;
}

int HalVifIspWdmaGetMiuReqParam(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id, IspWdmaCfg_t *ptWdmaCfg, int width, int height, ISP_DATAPRECISION prec)
{
    ptWdmaCfg->u8MiuReqThrd = 0x37;
    ptWdmaCfg->u8MiuReqMax = 0x37;

    return 0;
}

int HalVifIspWdmaGetReqBustNum(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id, int *num)
{
    volatile infinity6c_reg_sgdma *sgdma = _HalVifIspSgdmaBase(hnd, id);

    *num = 0;
    *num = sgdma->reg_wreqmax;

    return 0;
}

int HalVifIspWdmaGetReqThd(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id, int *thd)
{
    volatile infinity6c_reg_sgdma *sgdma = _HalVifIspSgdmaBase(hnd, id);

    *thd = sgdma->reg_wreqth;

    return 0;
}

int HalVifIspWdmaReqThd(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id, int thd)
{
    volatile infinity6c_reg_sgdma *sgdma = _HalVifIspSgdmaBase(hnd, id);

    sgdma->reg_wreqth = (thd > 0x1FF) ? 0x1FF : thd;
    sgdma->reg_wsize = 4;

    return 0;
}

int HalVifIspWdmaReqHighPriThd(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id, int thd)
{
    volatile infinity6c_reg_sgdma *sgdma = _HalVifIspSgdmaBase(hnd, id);

    sgdma->reg_wqosth = (thd > 0x1FF) ? 0x1FF : thd;

    return 0;
}

inline int HalVifIspWdmaSetHighPri(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id, MS_BOOL enable)
{
    return 0;
}

int HalVifIspWdmaReqBustNum(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id, int num)
{
    volatile infinity6c_reg_sgdma *sgdma = _HalVifIspSgdmaBase(hnd, id);

    sgdma->reg_wreqmax = (num > 0xFF) ? 0xFF : num;

    return 0;
}

int HalVifIspWdmaStatusClear(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id)
{
    volatile infinity6c_reg_sgdma *sgdma = _HalVifIspSgdmaBase(hnd, id);

    sgdma->reg_wstatus_clr = 1;

    return 0;
}

int HalVifIspWdmaBaseAddr(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id, ss_miu_addr_t addr, u8 u8Skip)
{
    volatile infinity6c_reg_sgdma *sgdma = _HalVifIspSgdmaBase(hnd, id);

    sgdma->reg_wskip = u8Skip;
    sgdma->reg_waddr0 = addr >> 4;
    sgdma->reg_waddr0_1 = addr >> 20;

    return 0;
}

int HalVifIspWdmaBase1Addr(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id, ss_miu_addr_t addr, u8 u8Skip)
{
    volatile infinity6c_reg_sgdma *sgdma = _HalVifIspSgdmaBase(hnd, id);

    sgdma->reg_wskip = u8Skip;
    sgdma->reg_waddr1 = addr >> 4;
    sgdma->reg_waddr1_1 = addr >> 20;

    return 0;
}

void HalVifIspWdmaFifoPush(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id)
{
    volatile infinity6c_reg_sgdma *sgdma = _HalVifIspSgdmaBase(hnd, id);

    sgdma->reg_waddr_fifo_push = 1;
}

int HalVifIspWdmaDataPrecision(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id, ISP_DATAPRECISION prec)
{
    volatile infinity6c_reg_isp_dmag *dma = _HalVifIspWdmaBase(hnd, id);
    int nMode;

    switch (prec)
    {
        case ISP_DATAPRECISION_8:
            nMode = 0;
            break;
        case ISP_DATAPRECISION_10:
            nMode = 1;
            break;
        case ISP_DATAPRECISION_16:
            nMode = 2;
            break;
        case ISP_DATAPRECISION_12:
            nMode = 3;
            break;
        case ISP_DATAPRECISION_1T4P_8:
            nMode = 4;
            break;
        case ISP_DATAPRECISION_1T4P_10:
            nMode = 5;
            break;
        case ISP_DATAPRECISION_1T4P_16:
        case ISP_DATAPRECISION_FBC_12:
            nMode = 6;
            break;
        case ISP_DATAPRECISION_1T4P_12:
            nMode = 7;
            break;
        default:
            nMode = 0;
            break;
    }

    dma->reg_isp_wdma_mode = nMode;

    return 0;
}

int HalVifIspWdmaFBCVsyncSel(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id)
{
    VifIspWdmaId_e wdma_id = (id / 2) * 2;
    volatile infinity6c_reg_isp_dmag *dma = _HalVifIspWdmaBase(hnd, wdma_id);

    dma->reg_fbc_vs_sel = 3;

    return 0;
}

int HalVifIspWdmaSetPitchDirect(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id, int width, int height, int widthpixels)
{
    volatile infinity6c_reg_sgdma *sgdma = _HalVifIspSgdmaBase(hnd, id);

    sgdma->reg_wpitch = width;
    sgdma->reg_wwidth = width;
    sgdma->reg_wwidth_pixels = widthpixels;
    sgdma->reg_wheight = height;

    return 0;
}

int HalVifIspWdmaSetLineCntHit(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id, int LineCnt)
{
    volatile infinity6c_reg_sgdma *sgdma = _HalVifIspSgdmaBase(hnd, id);

    sgdma->reg_wirqlinex = LineCnt;

    return 0;
}

int HalVifIspWdmaSetPitch(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id, int width, int height, ISP_DATAPRECISION prec)
{
    volatile infinity6c_reg_sgdma *sgdma = _HalVifIspSgdmaBase(hnd, id);
    int nPitch;
    int n1tnp;

    switch (prec)
    {
        case ISP_DATAPRECISION_16:
            nPitch = min_t(u32, ((width + 7) * 16) / 128, 0xFFF);
            n1tnp = 1;
            break;
        case ISP_DATAPRECISION_12:
            nPitch = min_t(u32, (width * 12) / 128, 0xFFF);
            n1tnp = 1;
            break;
        case ISP_DATAPRECISION_10:
            nPitch = min_t(u32, (width * 10) / 128, 0xFFF);
            n1tnp = 1;
            break;
        case ISP_DATAPRECISION_8:
            nPitch = min_t(u32, ((width + 15) * 8) / 128, 0xFFF);
            n1tnp = 1;
            break;
        case ISP_DATAPRECISION_1T4P_16:
            nPitch = min_t(u32, (width + 7) / 8, 0xFFF);
            n1tnp = 4;
            break;
        case ISP_DATAPRECISION_CE:
            prec = ISP_DATAPRECISION_1T4P_12;
            /* fall through */
        case ISP_DATAPRECISION_1T4P_12:
            nPitch = min_t(u32, ((width + 31) / 32) * 3, 0xFFF);
            n1tnp = 4;
            break;
        case ISP_DATAPRECISION_1T4P_10:
            nPitch = min_t(u32, ((width + 63) / 64) * 5, 0xFFF);
            n1tnp = 4;
            break;
        case ISP_DATAPRECISION_1T4P_8:
            nPitch = min_t(u32, (width + 15) / 16, 0xFFF);
            n1tnp = 4;
            break;
        case ISP_DATAPRECISION_FBC_12:
            nPitch = min_t(u32, (width + 15) / 16, 0xFFF);
            n1tnp = 8;
            break;
        default:
            return -1;
    }

    HalVifIspSenDataPrecision(hnd, id, prec);
    sgdma->reg_wpitch = nPitch;
    sgdma->reg_wwidth = nPitch;
    sgdma->reg_wwidth_pixels = (width - 1 + n1tnp) / n1tnp;
    sgdma->reg_wheight = height;

    return 0;
}

int HalVifIspWdmaUpdatePitch(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id, unsigned int pitch)
{
    volatile infinity6c_reg_sgdma *sgdma;

    if (pitch != 0)
    {
        sgdma = _HalVifIspSgdmaBase(hnd, id);
        sgdma->reg_wpitch = pitch;
    }

    return 0;
}

int HalVifIspSenDataPrecision(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id, ISP_DATAPRECISION fmt)
{
    VifIspWdmaId_e wdma_id = (id / 2) * 2;
    volatile infinity6c_reg_isp_dmag *dma = _HalVifIspWdmaBase(hnd, wdma_id);
    int nVal = fmt;

    if (id % 2)
    {
        dma->reg_isp_sensor1_format = nVal;
    }
    else
    {
        dma->reg_isp_sensor0_format = nVal;
    }

    return 0;
}

int HalVifIspWdmaReset(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id)
{
    volatile infinity6c_reg_sgdma *sgdma = _HalVifIspSgdmaBase(hnd, id);
    VifIspWdmaId_e wdma_id = (id / 2) * 2;
    volatile infinity6c_reg_isp_dmag *dma = _HalVifIspWdmaBase(hnd, wdma_id);
    u16 sel;
    u32 u32Timeout = 100000;
    int ret = 0;

    switch (id / 2)
    {
        case 0:
            sel = 0x60;
            break;
        case 1:
            sel = 0x61;
            break;
        default:
            sel = 0;
            break;
    }

    sgdma->reg_wdma_en = 1;
    sgdma->reg_wstatus_clr = 1;
    sgdma->reg_wevent_clr = 0xFF;
    sgdma->reg_swrst_eng = 1;
    sgdma->reg_swrst_axi = 1;
    sgdma->reg_swrst_top = 1;
    dma->reg_axitest_sel = sel;

    while ((dma->reg_axitest_out | (dma->reg_axitest_out_1 << 16)) != 0)
    {
        if (u32Timeout-- == 0)
        {
            CamOsPrintf("[%s] wdma %d reset timeout\n", __FUNCTION__, id);
            ret = -1;
            break;
        }
        CamOsUsDelay(1);
    }

    sgdma->reg_swrst_eng = 0;
    sgdma->reg_swrst_axi = 0;
    sgdma->reg_swrst_top = 0;
    sgdma->reg_wdma_en = 0;

    return ret;
}

int HalVifIspAffReset(ISP_HAL_HANDLE hnd, unsigned int nAffId)
{
    switch (nAffId)
    {
        case 0:
            ((isp_handle_t *)hnd)->isp_xvr_cfg->reg_isp_sw_aff0_rstz = 0;
            ((isp_handle_t *)hnd)->isp_xvr_cfg->reg_isp_sw_aff0_rstz = 1;
            ((isp_handle_t *)hnd)->isp0_cfg->reg_clr_afifo0_maxvalid = 1;
            break;
        case 1:
            ((isp_handle_t *)hnd)->isp_xvr_cfg->reg_isp_sw_aff1_rstz = 0;
            ((isp_handle_t *)hnd)->isp_xvr_cfg->reg_isp_sw_aff1_rstz = 1;
            ((isp_handle_t *)hnd)->isp0_cfg->reg_clr_afifo1_maxvalid = 1;
            break;
        case 2:
            ((isp_handle_t *)hnd)->isp_xvr_cfg->reg_isp_sw_aff2_rstz = 0;
            ((isp_handle_t *)hnd)->isp_xvr_cfg->reg_isp_sw_aff2_rstz = 1;
            ((isp_handle_t *)hnd)->isp0_cfg->reg_clr_afifo2_maxvalid = 1;
            break;
        default:
            break;
    }

    return 0;
}

int HalVifIspAffClkEnable(ISP_HAL_HANDLE hnd, u8 nAffId, u8 nEnable)
{
    switch (nAffId)
    {
        case 0:
            ((isp_handle_t *)hnd)->isp_xvr_cfg->reg_isp_vif0_afifo0_clk_en = nEnable;
            break;
        case 1:
            ((isp_handle_t *)hnd)->isp_xvr_cfg->reg_isp_vif1_afifo0_clk_en = nEnable;
            break;
        case 2:
            ((isp_handle_t *)hnd)->isp_xvr_cfg->reg_isp_vif2_afifo0_clk_en = nEnable;
            break;
        case 3:
            ((isp_handle_t *)hnd)->isp_xvr_cfg->reg_isp_vif3_afifo0_clk_en = nEnable;
            break;
        default:
            break;
    }

    return 0;
}

int HalVifIspWdmaEnable(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id, MS_BOOL enable)
{
    volatile infinity6c_reg_sgdma *sgdma = _HalVifIspSgdmaBase(hnd, id);

    if (sgdma->reg_wdma_en != enable)
    {
        sgdma->reg_wdma_en = enable;
    }

    return 0;
}

int HalVifIspWdmanofifoemptyirq(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id, MS_BOOL enable)
{
    volatile infinity6c_reg_sgdma *sgdma = _HalVifIspSgdmaBase(hnd, id);

    if (enable)
    {
        sgdma->reg_w_nofifoemptyirq_md = 3;
    }
    else
    {
        sgdma->reg_w_nofifoemptyirq_md = 1;
    }

    return 0;
}

int HalVifIspRawStoreMode(ISP_HAL_HANDLE hnd, VifIspWdmaId_e isp_dma_id, VifIspWdmaPosition_e isp_dma_pos, u32 ulmode)
{
    if (isp_dma_pos == E_ISP_DMA_POSITION_HEAD)
    {
        switch (isp_dma_id)
        {
            case E_ISP_DMA_PIPE_0:
                ((isp_handle_t *)hnd)->isp0_cfg->reg_p0h_rawstore_mode = ulmode;
                break;
            case E_ISP_DMA_PIPE_1:
                ((isp_handle_t *)hnd)->isp0_cfg->reg_p1h_rawstore_mode = ulmode;
                break;
            case E_ISP_DMA_PIPE_2:
                ((isp_handle_t *)hnd)->isp0_cfg->reg_p2h_rawstore_mode = ulmode;
                break;
            case E_ISP_DMA_PIPE_3:
                ((isp_handle_t *)hnd)->isp0_cfg->reg_p3h_rawstore_mode = ulmode;
                break;
            default:
                break;
        }
    }

    return 0;
}

int HalVifIsp4PixelDataPakAtMsbToWdma(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id, MS_BOOL enable)
{
    VifIspWdmaId_e wdma_id = (id / 2) * 2;
    volatile infinity6c_reg_isp_dmag *dma = _HalVifIspWdmaBase(hnd, wdma_id);

    if (id % 2)
    {
        dma->reg_p1_dma_pk_msb = enable;
    }
    else
    {
        dma->reg_p0_dma_pk_msb = enable;
    }

    return 0;
}

int HalVifIspWdmaSetFrameIndexMode(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id, u16 frame_index_mode)
{
    volatile infinity6c_reg_sgdma *sgdma = _HalVifIspSgdmaBase(hnd, id);

    sgdma->reg_wfield_md = (frame_index_mode > 0) ? 1 : 0;

    return 0;
}

int HalVifIspWdmaFbcEnable(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id, MS_BOOL enable)
{
    VifIspWdmaId_e wdma_id = (id / 2) * 2;
    volatile infinity6c_reg_isp_dmag *dma = _HalVifIspWdmaBase(hnd, wdma_id);

    if (id % 2)
    {
        dma->reg_fbc1_enable = enable;
    }
    else
    {
        dma->reg_fbc0_enable = enable;
    }

    return 0;
}

int HalVifIspWdmaFbcWidth(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id, u32 Width)
{
    VifIspWdmaId_e wdma_id = (id / 2) * 2;
    volatile infinity6c_reg_isp_dmag *dma = _HalVifIspWdmaBase(hnd, wdma_id);

    if (id % 2)
    {
        dma->reg_fbc1_imgw_m1 = Width - 1;
    }
    else
    {
        dma->reg_fbc0_imgw_m1 = Width - 1;
    }

    return 0;
}

int HalVifIspWdmaFieldModeConfig(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id, u8 field_mode, u8 field_nums)
{
    volatile infinity6c_reg_sgdma *sgdma = _HalVifIspSgdmaBase(hnd, id);

    sgdma->reg_wfifo_mode = 1;
    sgdma->reg_wfifo_nums = field_nums;

    return 0;
}

int HalVifIspWdmaSetFifoStart(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id)
{
    volatile infinity6c_reg_sgdma *sgdma = _HalVifIspSgdmaBase(hnd, id);

    sgdma->reg_wfifosize = 3;
    sgdma->reg_wfifostart = (id % 2) * 2;

    return 0;
}

int HalVifIspWdmaFifoBaseClr(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id)
{
    volatile infinity6c_reg_sgdma *sgdma = _HalVifIspSgdmaBase(hnd, id);

    sgdma->reg_wbase_clr = 1;

    return 0;
}

int HalVifIspWdmaGetInfo(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id, u8 sel, IspDmaInfo_u *info)
{
    volatile infinity6c_reg_sgdma *sgdma = _HalVifIspSgdmaBase(hnd, id);
    IspWinfo_u val;
    u32 info0, info1;
    u8 u8SelRemap;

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
            u8SelRemap = 1;
            break;
        case 4:
            u8SelRemap = 1;
            break;
        case 5:
            u8SelRemap = 1;
            break;
        case 6:
            u8SelRemap = 2;
            break;
        case 7:
            u8SelRemap = 2;
            break;
        case 8:
            u8SelRemap = 0x12;
            break;
        case 9:
            u8SelRemap = 5;
            break;
        default:
            u8SelRemap = 0;
            break;
    }

    sgdma->reg_winfo_sel = u8SelRemap;
    if (sgdma->reg_winfo_sel != u8SelRemap)
    {
        sgdma->reg_winfo_sel = u8SelRemap;
    }

    info0 = sgdma->reg_winfo;
    info0 |= sgdma->reg_winfo_1 << 16;
    info1 = sgdma->reg_winfo;
    info1 |= sgdma->reg_winfo_1 << 16;
    if (info0 != info1)
    {
        info1 = sgdma->reg_winfo;
        info1 |= sgdma->reg_winfo_1 << 16;
    }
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
        default:
            break;
    }

    return 0;
}

int HalVifIspWdmaBaseUpmodeEnable(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id, MS_BOOL enable)
{
    return 0;
}

int HalVifIspWdmaTimerEnable(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id, MS_BOOL enable)
{
    volatile infinity6c_reg_isp_dmag *dma = _HalVifIspWdmaBase(hnd, E_ISP_DMA_PIPE_0);

    dma->reg_timer32_en = enable;

    return 0;
}

int HalVifIspWdma2FieldTrigEnable(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id, MS_BOOL enable, MS_BOOL irq)
{
    volatile infinity6c_reg_sgdma *sgdma = _HalVifIspSgdmaBase(hnd, id);

    sgdma->reg_wfield_md = enable;
    sgdma->reg_w2fieldirq_mode = irq;

    return 0;
}

int HalVifIspWdmaGetEvent(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id, u8 *event)
{
    volatile infinity6c_reg_sgdma *sgdma = _HalVifIspSgdmaBase(hnd, id);

    *event = sgdma->reg_wevent_status;

    return 0;
}

int HalVifIspWdmaEventClr(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id, VifIspWdmaEvent_e event)
{
    volatile infinity6c_reg_sgdma *sgdma = _HalVifIspSgdmaBase(hnd, id);

    sgdma->reg_wevent_clr = event;

    return 0;
}

int HalVifIspInit(ISP_HAL_HANDLE *p_handle)
{
    isp_handle_t *handle = VifIspSysMalloc(sizeof(isp_handle_t));

    handle->isp0_cfg = VifIspSysGetRegBase() + 0x260400;
    handle->isp_xvr_cfg = VifIspSysGetRegBase() + 0x261800;
    handle->wdma0_cfg = VifIspSysGetRegBase() + 0x26A000;
    handle->wdma1_cfg = VifIspSysGetRegBase() + 0x26A040;
    handle->wdma2_cfg = VifIspSysGetRegBase() + 0x26A200;
    handle->wdma3_cfg = VifIspSysGetRegBase() + 0x26A240;
    handle->sgdma0_cfg = VifIspSysGetRegBase() + 0x26B000;
    handle->sgdma1_cfg = VifIspSysGetRegBase() + 0x26B080;
    handle->sgdma2_cfg = VifIspSysGetRegBase() + 0x26B200;
    handle->sgdma3_cfg = VifIspSysGetRegBase() + 0x26B280;
    handle->clkgen_cfg = VifIspSysGetRegBase() + 0x207000;
    *p_handle = handle;

    return 0;
}

void HalVifIspGetDmaInfo(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id, WdmaInfo_t *info)
{
    volatile infinity6c_reg_sgdma *sgdma = _HalVifIspSgdmaBase(hnd, id);

    info->uWidth = sgdma->reg_wwidth;
    info->uHeight = sgdma->reg_wheight;
}

void HalVifIspGetSubDmaInfo(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id, WdmaInfo_t *info)
{
    info->uWidth = 0;
    info->uHeight = 0;
}

int HalVifIspDeinit(ISP_HAL_HANDLE hnd)
{
    isp_hal_handle *handle = hnd;

    VifIspSysFree(handle);

    return 0;
}

int HalVifIspWdmaSetCrcMode(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id, MHalCrcMode_e CrcMode)
{
    volatile infinity6c_reg_sgdma *sgdma = _HalVifIspSgdmaBase(hnd, id);

    sgdma->reg_crc_mode = CrcMode;

    return 0;
}

int HalVifIspItuWdmaInit(ISP_HAL_HANDLE hnd)
{
    ((isp_handle_t *)hnd)->clkgen_cfg->reg_ckg_isp = 0;

    return 0;
}

inline int HalVifIspWdmaWffStart(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id, u16 u16WffStart)
{
    return 0;
}

inline int HalVifIspWdmaWffGetStart(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id, u16 *u16WffStart)
{
    return 0;
}

int HalVifIspWdmaWffSize(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id, u16 u16WffSize)
{
    return 0;
}

int HalVifIspWdmaWffGetSize(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id, u16 *u16WffSize)
{
    return 0;
}
