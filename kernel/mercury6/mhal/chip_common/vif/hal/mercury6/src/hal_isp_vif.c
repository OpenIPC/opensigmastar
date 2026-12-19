#include "cam_os_wrapper.h"
#include "ms_platform.h"
#include "../../../../../include/common/mhal_common.h"
#include "../../../common/drv_ms_isp_general_vif.h"
#include "../pub/hal_isp_vif.h"
#include "../inc/arch/Mercury6_reg_isp0.h"
#include "../inc/arch/Mercury6_reg_isp1.h"
#include "../inc/arch/Mercury6_reg_isp_wdma.h"
#include "../inc/arch/Mercury6_reg_isp_xvr.h"
#include "../inc/arch/Mercury6_reg_isp_dma_fbc.h"
#include "../inc/hal_isp_private_vif.h"
#include "../../../drv/inc/vif_log.h"
#include "../../../common/isp_sys_api_vif.h"

void VifIsp_RegW(ISP_HAL_HANDLE hHnd, void *pVirtBase, u16 nOffset, u16 nVal)
{
    volatile u16 *pRegBase = (volatile u16 *)pVirtBase;
    pRegBase[nOffset] = nVal;
}

void VifIsp_RegWM(ISP_HAL_HANDLE hHnd, void *pVirtBase, u16 nOffset, u16 nVal, u16 nMask)
{
    volatile u16 *pRegBase = (volatile u16 *)pVirtBase;
    pRegBase[nOffset] = (pRegBase[nOffset] & ~nMask) | nVal;
}

u8 _VifIspRegBitShift(u16 nBitmask)
{
    u8 n;

    for (n = 0; n < 16; n++)
    {
        if ((nBitmask >> n) & 0x1)
            break;
    }
    return n;
}

static volatile Mercury6_reg_isp_wdma *ISP_WDMABase(ISP_HAL_HANDLE hnd, IspDmaId_e id)
{
    switch (id)
    {
        case ISP_DMA_PIPE0:
            return ((isp_handle_t *)hnd)->wdma0_cfg;
        case ISP_DMA_PIPE1:
            return ((isp_handle_t *)hnd)->wdma1_cfg;
        case ISP_DMA_PIPE2:
            return ((isp_handle_t *)hnd)->wdma2_cfg;
        case ISP_DMA_PIPE3:
            return ((isp_handle_t *)hnd)->wdma3_cfg;
        case ISP_DMA_PIPE4:
            return ((isp_handle_t *)hnd)->wdma4_cfg;
        case ISP_DMA_PIPE5:
            return ((isp_handle_t *)hnd)->wdma5_cfg;
        case ISP_DMA_PIPE6:
            return ((isp_handle_t *)hnd)->wdma6_cfg;
        case ISP_DMA_PIPE7:
            return ((isp_handle_t *)hnd)->wdma7_cfg;
        case ISP_DMA_PIPE8:
            return ((isp_handle_t *)hnd)->wdma8_cfg;
        case ISP_DMA_PIPE9:
            return ((isp_handle_t *)hnd)->wdma9_cfg;
        case ISP_DMA_PIPE10:
            return ((isp_handle_t *)hnd)->wdma10_cfg;
        case ISP_DMA_PIPE11:
            return ((isp_handle_t *)hnd)->wdma11_cfg;
        case ISP_DMA_PIPE12:
            return ((isp_handle_t *)hnd)->wdma12_cfg;
        case ISP_DMA_PIPE13:
            return ((isp_handle_t *)hnd)->wdma13_cfg;
        case ISP_DMA_PIPE14:
            return ((isp_handle_t *)hnd)->wdma14_cfg;
        case ISP_DMA_PIPE15:
            return ((isp_handle_t *)hnd)->wdma15_cfg;
        default:
            return NULL;
    }
}

static volatile Mercury6_reg_isp_dma_fbc *ISP_DMA_FBCBase(ISP_HAL_HANDLE hnd, IspDmaId_e id)
{
    switch (id)
    {
        case ISP_DMA_PIPE0:
        case ISP_DMA_PIPE1:
        case ISP_DMA_PIPE2:
        case ISP_DMA_PIPE3:
            return ((isp_handle_t *)hnd)->dma_fbc0_cfg;
        case ISP_DMA_PIPE4:
        case ISP_DMA_PIPE5:
        case ISP_DMA_PIPE6:
        case ISP_DMA_PIPE7:
            return ((isp_handle_t *)hnd)->dma_fbc1_cfg;
        case ISP_DMA_PIPE8:
        case ISP_DMA_PIPE9:
        case ISP_DMA_PIPE10:
        case ISP_DMA_PIPE11:
            return ((isp_handle_t *)hnd)->dma_fbc2_cfg;
        case ISP_DMA_PIPE12:
        case ISP_DMA_PIPE13:
        case ISP_DMA_PIPE14:
        case ISP_DMA_PIPE15:
            return ((isp_handle_t *)hnd)->dma_fbc3_cfg;
        default:
            return NULL;
    }
}

int VifIsp_WDMAAuto(ISP_HAL_HANDLE hnd, IspDmaId_e id, MS_BOOL enable)
{
    volatile Mercury6_reg_isp_wdma *dma = ISP_WDMABase(hnd, id);

    dma->reg_isp_wdma_auto = enable;

    return 0;
}

int VifIsp_WDMASwTrig(ISP_HAL_HANDLE hnd, IspDmaId_e id)
{
    volatile Mercury6_reg_isp_wdma *dma = ISP_WDMABase(hnd, id);

    dma->reg_isp_wdma_trigger_mode = 1;

    dma->reg_isp_wdma_trigger = 1;

    return 0;
}

int VifIsp_WDMASetHighPri(ISP_HAL_HANDLE hnd, IspDmaId_e id, MS_BOOL enable)
{
    volatile Mercury6_reg_isp_wdma *dma;

    dma = ISP_WDMABase(hnd, id);
    dma->reg_isp_wdma_wreq_hpri_set = enable;

    return 0;
}

int VifIsp_WDMAReqThd(ISP_HAL_HANDLE hnd, IspDmaId_e id, int thd, int width, int height, ISP_DATAPRECISION pitch)
{
    volatile Mercury6_reg_isp_wdma *dma = ISP_WDMABase(hnd, id);
    int nPackage = Chip_Get_Package_Type();

    if (nPackage == 0x2 || nPackage == 0x30)
        thd = 0x11;
    else if (width == 1280 && pitch == ISP_DATAPRECISION_FBC_12)
        thd = 0x14;
    else
        thd = 0x1E;

    dma->reg_isp_wdma_wreq_thrd = thd;

    return 0;
}

int VifIsp_WDMAReqHighPriThd(ISP_HAL_HANDLE hnd, IspDmaId_e id, int thd)
{
    volatile Mercury6_reg_isp_wdma *dma = ISP_WDMABase(hnd, id);

    dma->reg_isp_wdma_wreq_hpri = (thd > 0x1F) ? 0x1F : thd;

    return 0;
}

int VifIsp_WDMAReqBustNum(ISP_HAL_HANDLE hnd, IspDmaId_e id, int num, int width, int height, ISP_DATAPRECISION pitch)
{
    volatile Mercury6_reg_isp_wdma *dma = ISP_WDMABase(hnd, id);
    int nPackage = Chip_Get_Package_Type();

    if (nPackage == 0x2 || nPackage == 0x30)
        num = 0x3E;
    else if (width == 1280 && pitch == ISP_DATAPRECISION_FBC_12)
        num = 0x30;
    else
        num = 0x40;

    dma->reg_isp_wdma_wreq_max = num;

    return 0;
}

int VifIsp_WDMAStatusClear(ISP_HAL_HANDLE hnd, IspDmaId_e id)
{
    volatile Mercury6_reg_isp_wdma *dma = ISP_WDMABase(hnd, id);
    dma->reg_isp_wdma_status_clr = 1;
    dma->reg_isp_dma0_insert_dma0_trigger_eco = 0;

    return 0;
}

int VifIsp_WDMABaseAddr(ISP_HAL_HANDLE hnd, IspDmaId_e id, unsigned int addr)
{
    volatile Mercury6_reg_isp_wdma *dma = ISP_WDMABase(hnd, id);

    if ((addr >> 4) == 0)
    {
        dma->reg_isp_wdma_base0 = 0;
        dma->reg_isp_wdma_base0_1 = 0x8000;
    }
    else
    {
        dma->reg_isp_wdma_base0 = addr >> 4;
        dma->reg_isp_wdma_base0_1 = addr >> 20;
    }

    return 0;
}

int VifIsp_WDMABase1Addr(ISP_HAL_HANDLE hnd, IspDmaId_e id, unsigned int addr)
{
    volatile Mercury6_reg_isp_wdma *dma = ISP_WDMABase(hnd, id);

    if ((addr >> 4) == 0)
    {
        dma->reg_isp_wdma_base1 = 0xFF;
        dma->reg_isp_wdma_base1_1 = 0x8000;
    }
    else
    {
        dma->reg_isp_wdma_base1 = addr >> 4;
        dma->reg_isp_wdma_base1_1 = addr >> 20;
    }

    return 0;
}

int VifIsp_RawStorePipeUpdateLimit(ISP_HAL_HANDLE hnd, IspDmaId_e id, unsigned int addr)
{
    volatile Mercury6_reg_isp_wdma *dma = ISP_WDMABase(hnd, id);

    if (addr)
    {
        addr = addr >> 4;
        addr = addr - 2;
        dma->reg_isp_wdma_w_limit_en = 0;
        dma->reg_isp_wdma_w_limit_adr = addr & 0xFFFF;
        dma->reg_isp_wdma_w_limit_adr_1 = addr >> 16;
        dma->reg_isp_wdma_w_limit_en = 1;
    }
    else
    {
        dma->reg_isp_wdma_w_limit_en = 0;
    }

    return 0;
}

int VifIsp_WDMADataPrecision(ISP_HAL_HANDLE hnd, IspDmaId_e id, ISP_DATAPRECISION prec)
{
    volatile Mercury6_reg_isp_wdma *dma = ISP_WDMABase(hnd, id);
    switch (prec)
    {
        case ISP_DATAPRECISION_8:
            dma->reg_isp_wdma_mode = 0;
            break;
        case ISP_DATAPRECISION_10:
            dma->reg_isp_wdma_mode = 1;
            break;
        case ISP_DATAPRECISION_16:
            dma->reg_isp_wdma_mode = 2;
            break;
        case ISP_DATAPRECISION_12:
            dma->reg_isp_wdma_mode = 3;
            break;
        case ISP_DATAPRECISION_1T4P_8:
            dma->reg_isp_wdma_mode = 4;
            break;
        case ISP_DATAPRECISION_1T4P_10:
            dma->reg_isp_wdma_mode = 5;
            break;
        case ISP_DATAPRECISION_1T4P_16:
        case ISP_DATAPRECISION_FBC_12:
            dma->reg_isp_wdma_mode = 6;
            break;
        case ISP_DATAPRECISION_1T4P_12:
            dma->reg_isp_wdma_mode = 7;
            break;
        default:
            break;
    }

    return 0;
}

int VifIsp_WDMASetPitch(ISP_HAL_HANDLE hnd, IspDmaId_e id, int width, int height, ISP_DATAPRECISION pitch)
{
    int nomt, denomt, _1tnp;
    ISP_DATAPRECISION isp_data_prec = pitch;

    volatile Mercury6_reg_isp_wdma *dma = ISP_WDMABase(hnd, id);
    switch (isp_data_prec)
    {
        case ISP_DATAPRECISION_16:
            nomt = 16;
            denomt = 128;
            dma->reg_isp_wdma_pitch = min_t(u32, ((width + 7) * nomt) / denomt, 0xFFF);
            _1tnp = 1;
            break;
        case ISP_DATAPRECISION_12:
            nomt = 12;
            denomt = 128;
            dma->reg_isp_wdma_pitch = min_t(u32, (width * nomt) / denomt, 0xFFF);
            _1tnp = 1;
            break;
        case ISP_DATAPRECISION_10:
            nomt = 10;
            denomt = 128;
            dma->reg_isp_wdma_pitch = min_t(u32, (width * nomt) / denomt, 0xFFF);
            _1tnp = 1;
            break;
        case ISP_DATAPRECISION_8:
            nomt = 8;
            denomt = 128;
            dma->reg_isp_wdma_pitch = min_t(u32, ((width + 15) * nomt) / denomt, 0xFFF);
            _1tnp = 1;
            break;
        case ISP_DATAPRECISION_1T4P_16:
            nomt = 1;
            denomt = 8;
            dma->reg_isp_wdma_pitch = min_t(u32, ((width + denomt - 1) / denomt) * nomt, 0xFFF);
            _1tnp = 4;
            break;
        case ISP_DATAPRECISION_1T4P_12:
            nomt = 3;
            denomt = 32;
            dma->reg_isp_wdma_pitch = min_t(u32, ((width + denomt - 1) / denomt) * nomt, 0xFFF);
            _1tnp = 4;
            break;
        case ISP_DATAPRECISION_1T4P_10:
            nomt = 5;
            denomt = 64;
            dma->reg_isp_wdma_pitch = min_t(u32, ((width + denomt - 1) / denomt) * nomt, 0xFFF);
            _1tnp = 4;
            break;
        case ISP_DATAPRECISION_1T4P_8:
            nomt = 1;
            denomt = 16;
            dma->reg_isp_wdma_pitch = min_t(u32, ((width + denomt - 1) / denomt) * nomt, 0xFFF);
            _1tnp = 4;
            break;
        case ISP_DATAPRECISION_FBC_12:
            nomt = 1;
            denomt = 16;
            _1tnp = 8;
            dma->reg_isp_wdma_pitch = min_t(u32, ((width + denomt - 1) / denomt) * nomt, 0xFFF);
            break;
        default:
            return -1;
    }

    VifIsp_WDMADataPrecision(hnd, id, isp_data_prec);
    dma->reg_isp_wdma_width_m1 = (width - 1 + _1tnp) / _1tnp - 1;
    dma->reg_isp_wdma_height_m1 = height - 1;
    dma->reg_isp_wdma_height_en = 1;

    return 0;
}

int VifIsp_RawStorePipeUpdatePitch(ISP_HAL_HANDLE hnd, IspDmaId_e id, unsigned int pitch)
{
    volatile Mercury6_reg_isp_wdma *dma = ISP_WDMABase(hnd, id);

    dma->reg_isp_wdma_pitch = pitch;

    return 0;
}

inline int VifIsp_SenDataType(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, SEN_DATATYPE type)
{
    return 0;
}

int VifIsp_SenDataPrecision(ISP_HAL_HANDLE hnd, IspDmaId_e isp_dma_pipe, ISP_DATAPRECISION fmt)
{
    volatile Mercury6_reg_isp_dma_fbc *dma_fbc = ISP_DMA_FBCBase(hnd, isp_dma_pipe);

    int nVal = fmt;

    switch (isp_dma_pipe)
    {
        case ISP_DMA_PIPE0:
        case ISP_DMA_PIPE4:
        case ISP_DMA_PIPE8:
        case ISP_DMA_PIPE12:
            dma_fbc->reg_isp_sensor0_format = nVal;
            break;
        case ISP_DMA_PIPE1:
        case ISP_DMA_PIPE5:
        case ISP_DMA_PIPE9:
        case ISP_DMA_PIPE13:
            dma_fbc->reg_isp_sensor1_format = nVal;
            break;
        case ISP_DMA_PIPE2:
        case ISP_DMA_PIPE6:
        case ISP_DMA_PIPE10:
        case ISP_DMA_PIPE14:
            dma_fbc->reg_isp_sensor2_format = nVal;
            break;
        case ISP_DMA_PIPE3:
        case ISP_DMA_PIPE7:
        case ISP_DMA_PIPE11:
        case ISP_DMA_PIPE15:
            dma_fbc->reg_isp_sensor3_format = nVal;
            break;
        default:
            break;
    }

    return 0;
}

int VifIsp_SenYCOrder(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, SEN_YC_ORDER order)
{
    return 0;
}

int VifIsp_EnableISP(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, MS_BOOL enable)
{
    switch (isp_pipe)
    {
        case ISP_PIPE_0:
            ((isp_handle_t *)hnd)->isp0_cfg->reg_isp_if_p0_clk_en = enable;
            break;
        case ISP_PIPE_1:
            ((isp_handle_t *)hnd)->isp0_cfg->reg_isp_if_p1_clk_en = enable;
            break;
        case ISP_PIPE_2:
            ((isp_handle_t *)hnd)->isp0_cfg->reg_isp_if_p2_clk_en = enable;
            break;
        default:
            break;
    }

    return 0;
}

int VifIsp_SWReset(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, MS_BOOL enable)
{
    return 0;
}

int VifIsp_WDMAReset(ISP_HAL_HANDLE hnd, IspDmaId_e id)
{
    VIFLOG(VIF_LOG_LV_ERR, "rst dma%d~\n", id);

    switch (id / 4)
    {
        case 0:
            ((isp_handle_t *)hnd)->isp0_cfg->reg_isp_sw_wdma_rstz = 0;
            ((isp_handle_t *)hnd)->isp0_cfg->reg_isp_sw_wdma_rstz = 1;

            if (CamOsChipRevision() == 1)
            {
                ((isp_handle_t *)hnd)->isp0_cfg->reg_isp_sw_wdma1_rstz = 0;
                ((isp_handle_t *)hnd)->isp0_cfg->reg_isp_sw_wdma2_rstz = 0;
                ((isp_handle_t *)hnd)->isp0_cfg->reg_isp_sw_wdma3_rstz = 0;
                ((isp_handle_t *)hnd)->isp0_cfg->reg_isp_sw_wdma1_rstz = 1;
                ((isp_handle_t *)hnd)->isp0_cfg->reg_isp_sw_wdma2_rstz = 1;
                ((isp_handle_t *)hnd)->isp0_cfg->reg_isp_sw_wdma3_rstz = 1;
            }
            break;
        case 1:
            ((isp_handle_t *)hnd)->isp0_cfg->reg_isp_sw_wdma1_rstz = 0;
            ((isp_handle_t *)hnd)->isp0_cfg->reg_isp_sw_wdma1_rstz = 1;
            break;
        case 2:
            ((isp_handle_t *)hnd)->isp0_cfg->reg_isp_sw_wdma2_rstz = 0;
            ((isp_handle_t *)hnd)->isp0_cfg->reg_isp_sw_wdma2_rstz = 1;
            break;
        case 3:
            ((isp_handle_t *)hnd)->isp0_cfg->reg_isp_sw_wdma3_rstz = 0;
            ((isp_handle_t *)hnd)->isp0_cfg->reg_isp_sw_wdma3_rstz = 1;
            break;
        default:
            break;
    }

    switch (id)
    {
        unsigned int a;
        case ISP_DMA_PIPE8:
            a = ((isp_handle_t *)hnd)->isp_xvr_cfg->reg_isp_xvr_disp_p0_rstz;
            ((isp_handle_t *)hnd)->isp_xvr_cfg->reg_isp_xvr_disp_p0_rstz = 0;
            ((isp_handle_t *)hnd)->isp_xvr_cfg->reg_isp_xvr_disp_p0_rstz = a;
            break;
        case ISP_DMA_PIPE9:
            a = ((isp_handle_t *)hnd)->isp_xvr_cfg->reg_isp_xvr_disp_p1_rstz;
            ((isp_handle_t *)hnd)->isp_xvr_cfg->reg_isp_xvr_disp_p1_rstz = 0;
            ((isp_handle_t *)hnd)->isp_xvr_cfg->reg_isp_xvr_disp_p1_rstz = a;
            break;
        case ISP_DMA_PIPE10:
            a = ((isp_handle_t *)hnd)->isp_xvr_cfg->reg_isp_xvr_disp_p2_rstz;
            ((isp_handle_t *)hnd)->isp_xvr_cfg->reg_isp_xvr_disp_p2_rstz = 0;
            ((isp_handle_t *)hnd)->isp_xvr_cfg->reg_isp_xvr_disp_p2_rstz = a;
            break;
        case ISP_DMA_PIPE11:
            a = ((isp_handle_t *)hnd)->isp_xvr_cfg->reg_isp_xvr_disp_p3_rstz;
            ((isp_handle_t *)hnd)->isp_xvr_cfg->reg_isp_xvr_disp_p3_rstz = 0;
            ((isp_handle_t *)hnd)->isp_xvr_cfg->reg_isp_xvr_disp_p3_rstz = a;
            break;
        case ISP_DMA_PIPE12:
            a = ((isp_handle_t *)hnd)->isp_xvr_cfg->reg_isp_xvr_disp_p4_rstz;
            ((isp_handle_t *)hnd)->isp_xvr_cfg->reg_isp_xvr_disp_p4_rstz = 0;
            ((isp_handle_t *)hnd)->isp_xvr_cfg->reg_isp_xvr_disp_p4_rstz = a;
            break;
        case ISP_DMA_PIPE13:
            a = ((isp_handle_t *)hnd)->isp_xvr_cfg->reg_isp_xvr_disp_p5_rstz;
            ((isp_handle_t *)hnd)->isp_xvr_cfg->reg_isp_xvr_disp_p5_rstz = 0;
            ((isp_handle_t *)hnd)->isp_xvr_cfg->reg_isp_xvr_disp_p5_rstz = a;
            break;
        case ISP_DMA_PIPE14:
            a = ((isp_handle_t *)hnd)->isp_xvr_cfg->reg_isp_xvr_disp_p6_rstz;
            ((isp_handle_t *)hnd)->isp_xvr_cfg->reg_isp_xvr_disp_p6_rstz = 0;
            ((isp_handle_t *)hnd)->isp_xvr_cfg->reg_isp_xvr_disp_p6_rstz = a;
            break;
        case ISP_DMA_PIPE15:
            a = ((isp_handle_t *)hnd)->isp_xvr_cfg->reg_isp_xvr_disp_p7_rstz;
            ((isp_handle_t *)hnd)->isp_xvr_cfg->reg_isp_xvr_disp_p7_rstz = 0;
            ((isp_handle_t *)hnd)->isp_xvr_cfg->reg_isp_xvr_disp_p7_rstz = a;
            break;
        default:
            break;
    }

    return 0;
}

int VifIsp_AffReset(ISP_HAL_HANDLE hnd, unsigned int nAffId)
{
    VIFLOG(VIF_LOG_LV_ERR, "rst affo%d~\n", nAffId);

    switch (nAffId)
    {
        case 0:
            ((isp_handle_t *)hnd)->isp0_cfg->reg_isp_sw_aff0_rstz = 0;
            ((isp_handle_t *)hnd)->isp0_cfg->reg_isp_sw_aff0_rstz = 1;
            ((isp_handle_t *)hnd)->isp0_cfg->reg_clr_afifo0_maxvalid = 1;
            break;
        case 1:
            ((isp_handle_t *)hnd)->isp0_cfg->reg_isp_sw_aff1_rstz = 0;
            ((isp_handle_t *)hnd)->isp0_cfg->reg_isp_sw_aff1_rstz = 1;
            ((isp_handle_t *)hnd)->isp0_cfg->reg_clr_afifo1_maxvalid = 1;
            break;
        case 2:
            ((isp_handle_t *)hnd)->isp0_cfg->reg_isp_sw_aff2_rstz = 0;
            ((isp_handle_t *)hnd)->isp0_cfg->reg_isp_sw_aff2_rstz = 1;
            ((isp_handle_t *)hnd)->isp0_cfg->reg_clr_afifo2_maxvalid = 1;
            break;
        case 3:
            ((isp_handle_t *)hnd)->isp0_cfg->reg_isp_sw_aff3_rstz = 0;
            ((isp_handle_t *)hnd)->isp0_cfg->reg_isp_sw_aff3_rstz = 1;
            ((isp_handle_t *)hnd)->isp0_cfg->reg_clr_afifo3_maxvalid = 1;
            break;
        default:
            break;
    }

    return 0;
}

int VifIsp_WdmaEnable(ISP_HAL_HANDLE hnd, IspDmaId_e id, MS_BOOL enable)
{
    volatile Mercury6_reg_isp_wdma *dma = ISP_WDMABase(hnd, id);
    dma->reg_isp_wdma_en = enable;

    return 0;
}

int VifIsp_RAW_Store_Mode(ISP_HAL_HANDLE hnd, IspDmaId_e isp_dma_id, ISP_DMA_POSITION_e isp_dma_pos, u32 ulmode)
{
    if (isp_dma_pos == ISP_DMA_POSITION_HEAD)
    {
        switch (isp_dma_id)
        {
            case ISP_DMA_PIPE0:
                ((isp_handle_t *)hnd)->isp0_cfg->reg_p0h_rawstore_mode = ulmode;
                break;
            case ISP_DMA_PIPE1:
                ((isp_handle_t *)hnd)->isp0_cfg->reg_p1h_rawstore_mode = ulmode;
                break;
            case ISP_DMA_PIPE2:
                ((isp_handle_t *)hnd)->isp0_cfg->reg_p2h_rawstore_mode = ulmode;
                break;
            case ISP_DMA_PIPE3:
                ((isp_handle_t *)hnd)->isp0_cfg->reg_p3h_rawstore_mode = ulmode;
                break;
            case ISP_DMA_PIPE4:
                ((isp_handle_t *)hnd)->isp0_cfg->reg_p4h_rawstore_mode = ulmode;
                break;
            case ISP_DMA_PIPE5:
                ((isp_handle_t *)hnd)->isp0_cfg->reg_p5h_rawstore_mode = ulmode;
                break;
            case ISP_DMA_PIPE6:
                ((isp_handle_t *)hnd)->isp0_cfg->reg_p6h_rawstore_mode = ulmode;
                break;
            case ISP_DMA_PIPE7:
                ((isp_handle_t *)hnd)->isp0_cfg->reg_p7h_rawstore_mode = ulmode;
                ((isp_handle_t *)hnd)->isp1_cfg->reg_rgbir_wdma_en = 0;
                break;
            case ISP_DMA_PIPE8:
                ((isp_handle_t *)hnd)->isp0_cfg->reg_p8h_rawstore_mode = ulmode;
                break;
            case ISP_DMA_PIPE9:
                ((isp_handle_t *)hnd)->isp0_cfg->reg_p9h_rawstore_mode = ulmode;
                break;
            case ISP_DMA_PIPE10:
                ((isp_handle_t *)hnd)->isp0_cfg->reg_p10h_rawstore_mode = ulmode;
                break;
            case ISP_DMA_PIPE11:
                ((isp_handle_t *)hnd)->isp0_cfg->reg_p11h_rawstore_mode = ulmode;
                break;
            case ISP_DMA_PIPE12:
                ((isp_handle_t *)hnd)->isp0_cfg->reg_p12h_rawstore_mode = ulmode;
                break;
            case ISP_DMA_PIPE13:
                ((isp_handle_t *)hnd)->isp0_cfg->reg_p13h_rawstore_mode = ulmode;
                break;
            case ISP_DMA_PIPE14:
                ((isp_handle_t *)hnd)->isp0_cfg->reg_p14h_rawstore_mode = ulmode;
                break;
            case ISP_DMA_PIPE15:
                ((isp_handle_t *)hnd)->isp0_cfg->reg_p15h_rawstore_mode = ulmode;
                break;
            default:
                break;
        }
    }

    return 0;
}

int VifIsp_4Pixel_Data_Pak_AtMsb_To_Wdma(ISP_HAL_HANDLE hnd, IspDmaId_e isp_dma_id, MS_BOOL enable)
{
    volatile Mercury6_reg_isp_dma_fbc *dma_fbc = ISP_DMA_FBCBase(hnd, isp_dma_id);

    switch (isp_dma_id)
    {
        case ISP_DMA_PIPE0:
        case ISP_DMA_PIPE4:
        case ISP_DMA_PIPE8:
        case ISP_DMA_PIPE12:
            dma_fbc->reg_p0_dma_pk_msb = enable;
            break;
        case ISP_DMA_PIPE1:
        case ISP_DMA_PIPE5:
        case ISP_DMA_PIPE9:
        case ISP_DMA_PIPE13:
            dma_fbc->reg_p1_dma_pk_msb = enable;
            break;
        case ISP_DMA_PIPE2:
        case ISP_DMA_PIPE6:
        case ISP_DMA_PIPE10:
        case ISP_DMA_PIPE14:
            dma_fbc->reg_p2_dma_pk_msb = enable;
            break;
        case ISP_DMA_PIPE3:
        case ISP_DMA_PIPE7:
        case ISP_DMA_PIPE11:
        case ISP_DMA_PIPE15:
            dma_fbc->reg_p3_dma_pk_msb = enable;
            break;
        default:
            break;
    }

    return 0;
}

int VifIsp_WDMAMiuSel(ISP_HAL_HANDLE hnd, IspDmaId_e id, u16 wdma_miu_sel)
{
    volatile Mercury6_reg_isp_wdma *dma = ISP_WDMABase(hnd, id);

    dma->reg_isp_wdma_miu_sel = (wdma_miu_sel > 3) ? 3 : wdma_miu_sel;

    return 0;
}

int VifIsp_WDMASetCurrentFrameIndex(ISP_HAL_HANDLE hnd, IspDmaId_e id, u16 frame_index)
{
    volatile Mercury6_reg_isp_wdma *dma = ISP_WDMABase(hnd, id);

    dma->reg_isp_wdma_fidx = (frame_index > 3) ? 3 : frame_index;

    return 0;
}

int VifIsp_WDMASetFrameIndexMode(ISP_HAL_HANDLE hnd, IspDmaId_e id, u16 frame_index_mode)
{
    volatile Mercury6_reg_isp_wdma *dma = ISP_WDMABase(hnd, id);

    dma->reg_isp_wdma_fidx_md = frame_index_mode;

    return 0;
}

int VifIsp_WDMAStartLineCntThreshold(ISP_HAL_HANDLE hnd, IspDmaId_e id, u16 line_cnt_thres)
{
    volatile Mercury6_reg_isp_wdma *dma = ISP_WDMABase(hnd, id);

    dma->reg_roll_wlcnt_th = (line_cnt_thres > 3) ? 3 : line_cnt_thres;

    return 0;
}

int VifIsp_WDMASetVSyncLine2RDMA(ISP_HAL_HANDLE hnd, IspDmaId_e id, u16 vsync_line)
{
    volatile Mercury6_reg_isp_wdma *dma = ISP_WDMABase(hnd, id);

    dma->reg_isp_wdma_vsline = vsync_line;

    return 0;
}

int VifIsp_DmaCompressEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable)
{
    return 0;
}

int VifIsp_DmaFbcEnable(ISP_HAL_HANDLE hnd, IspDmaId_e id, MS_BOOL enable)
{
    volatile Mercury6_reg_isp_dma_fbc *dma_fbc = ISP_DMA_FBCBase(hnd, id);

    switch (id)
    {
        case ISP_DMA_PIPE0:
        case ISP_DMA_PIPE4:
        case ISP_DMA_PIPE8:
        case ISP_DMA_PIPE12:
            dma_fbc->reg_fbc0_enable = enable;
            break;
        case ISP_DMA_PIPE1:
        case ISP_DMA_PIPE5:
        case ISP_DMA_PIPE9:
        case ISP_DMA_PIPE13:
            dma_fbc->reg_fbc1_enable = enable;
            break;
        case ISP_DMA_PIPE2:
        case ISP_DMA_PIPE6:
        case ISP_DMA_PIPE10:
        case ISP_DMA_PIPE14:
            dma_fbc->reg_fbc2_enable = enable;
            break;
        case ISP_DMA_PIPE3:
        case ISP_DMA_PIPE7:
        case ISP_DMA_PIPE11:
        case ISP_DMA_PIPE15:
            dma_fbc->reg_fbc3_enable = enable;
            break;
        default:
            return -1;
    }

    return 0;
}

int VifIsp_DmaFbcWidth(ISP_HAL_HANDLE hnd, IspDmaId_e id, u32 width)
{
    volatile Mercury6_reg_isp_wdma *dma = ISP_WDMABase(hnd, (id / 4) * 4);

    switch (id)
    {
        case ISP_DMA_PIPE0:
        case ISP_DMA_PIPE4:
        case ISP_DMA_PIPE8:
        case ISP_DMA_PIPE12:
            dma->reg_ch0_fbc_width_m1 = width - 1;
            break;
        case ISP_DMA_PIPE1:
        case ISP_DMA_PIPE5:
        case ISP_DMA_PIPE9:
        case ISP_DMA_PIPE13:
            dma->reg_ch1_fbc_width_m1 = width - 1;
            break;
        case ISP_DMA_PIPE2:
        case ISP_DMA_PIPE6:
        case ISP_DMA_PIPE10:
        case ISP_DMA_PIPE14:
            dma->reg_ch2_fbc_width_m1 = width - 1;
            break;
        case ISP_DMA_PIPE3:
        case ISP_DMA_PIPE7:
        case ISP_DMA_PIPE11:
        case ISP_DMA_PIPE15:
            dma->reg_ch3_fbc_width_m1 = width - 1;
            break;
        default:
            return -1;
    }

    return 0;
}

int VifIsp_DmaFieldModeConfig(ISP_HAL_HANDLE hnd, IspDmaId_e id, u8 field_mode, u8 field_nums)
{
    volatile Mercury6_reg_isp_wdma *dma = ISP_WDMABase(hnd, id);
    dma->reg_isp_wdma_base_clr = 1;
    dma->reg_field_mode = field_mode;
    dma->reg_field_nums = field_nums;

    return 0;
}

int VifIsp_DmaGetPushRdy(ISP_HAL_HANDLE hnd, IspDmaId_e id)
{
    volatile Mercury6_reg_isp_wdma *dma = ISP_WDMABase(hnd, id);

    return dma->reg_isp_wdma_base0_pushrdy;
}

int VifIsp_DmaGetPopRdy(ISP_HAL_HANDLE hnd, IspDmaId_e id)
{
    volatile Mercury6_reg_isp_wdma *dma = ISP_WDMABase(hnd, id);

    return dma->reg_isp_wdma_base0_poprdy;
}

int VifIsp_DmaGetDoneBase(ISP_HAL_HANDLE hnd, IspDmaId_e id, unsigned int *done_addr)
{
    volatile Mercury6_reg_isp_wdma *dma = ISP_WDMABase(hnd, id);

    *done_addr = dma->reg_isp_wdma_donebase | (dma->reg_isp_wdma_donebase_1 << 16);

    return 0;
}

int VifIsp_DmaGetDoneBase_1(ISP_HAL_HANDLE hnd, IspDmaId_e id, unsigned int *done_addr)
{
    volatile Mercury6_reg_isp_wdma *dma = ISP_WDMABase(hnd, id);

    *done_addr = dma->reg_isp_wdma_donebase1 | (dma->reg_isp_wdma_donebase1_1 << 16);

    return 0;
}

int VifIsp_DmaSetFenceId(ISP_HAL_HANDLE hnd, IspDmaId_e group_id, IspDmaId_e id, unsigned int fence_id)
{
    volatile Mercury6_reg_isp_wdma *dma = ISP_WDMABase(hnd, group_id);

    switch (id)
    {
        case ISP_DMA_PIPE0:
            dma->reg_isp_sw_w_fence_0 = fence_id;
            break;
        case ISP_DMA_PIPE1:
            dma->reg_isp_sw_w_fence_1 = fence_id;
            break;
        case ISP_DMA_PIPE2:
            dma->reg_isp_sw_w_fence_2 = fence_id;
            break;
        case ISP_DMA_PIPE3:
            dma->reg_isp_sw_w_fence_3 = fence_id;
            break;
        default:
            break;
    }

    return 0;
}

int VifIsp_DmaGetFenceId(ISP_HAL_HANDLE hnd, IspDmaId_e group_id, IspDmaId_e id, unsigned int *fence_id)
{
    volatile Mercury6_reg_isp_wdma *dma = ISP_WDMABase(hnd, group_id);

    switch (id)
    {
        case ISP_DMA_PIPE0:
            *fence_id = dma->reg_isp_sw_r_fence_0;
            break;
        case ISP_DMA_PIPE1:
            *fence_id = dma->reg_isp_sw_r_fence_1;
            break;
        case ISP_DMA_PIPE2:
            *fence_id = dma->reg_isp_sw_r_fence_2;
            break;
        case ISP_DMA_PIPE3:
            *fence_id = dma->reg_isp_sw_r_fence_3;
            break;
        default:
            break;
    }

    return 0;
}

int HalVifIsp_Init(ISP_HAL_HANDLE *p_handle)
{
    isp_handle_t *handle = VifIspSysMalloc(sizeof(isp_handle_t));

    if (handle == NULL)
        return -1;

    handle->isp0_cfg = (volatile Mercury6_reg_isp0 *)(VifIspSysGetRegBase() + 0x260400);
    handle->isp1_cfg = (volatile Mercury6_reg_isp1 *)(VifIspSysGetRegBase() + 0x260600);
    handle->isp_xvr_cfg = (volatile Mercury6_reg_isp_xvr *)(VifIspSysGetRegBase() + 0x268400);

    handle->wdma0_cfg = (volatile Mercury6_reg_isp_wdma *)(VifIspSysGetRegBase() + 0x261000);
    handle->wdma1_cfg = (volatile Mercury6_reg_isp_wdma *)(VifIspSysGetRegBase() + 0x261080);
    handle->wdma2_cfg = (volatile Mercury6_reg_isp_wdma *)(VifIspSysGetRegBase() + 0x261100);
    handle->wdma3_cfg = (volatile Mercury6_reg_isp_wdma *)(VifIspSysGetRegBase() + 0x261180);
    handle->dma_fbc0_cfg = (volatile Mercury6_reg_isp_dma_fbc *)(VifIspSysGetRegBase() + 0x2611E0);

    handle->wdma4_cfg = (volatile Mercury6_reg_isp_wdma *)(VifIspSysGetRegBase() + 0x261600);
    handle->wdma5_cfg = (volatile Mercury6_reg_isp_wdma *)(VifIspSysGetRegBase() + 0x261680);
    handle->wdma6_cfg = (volatile Mercury6_reg_isp_wdma *)(VifIspSysGetRegBase() + 0x261700);
    handle->wdma7_cfg = (volatile Mercury6_reg_isp_wdma *)(VifIspSysGetRegBase() + 0x261780);
    handle->dma_fbc1_cfg = (volatile Mercury6_reg_isp_dma_fbc *)(VifIspSysGetRegBase() + 0x2617E0);

    handle->wdma8_cfg = (volatile Mercury6_reg_isp_wdma *)(VifIspSysGetRegBase() + 0x269000);
    handle->wdma9_cfg = (volatile Mercury6_reg_isp_wdma *)(VifIspSysGetRegBase() + 0x269080);
    handle->wdma10_cfg = (volatile Mercury6_reg_isp_wdma *)(VifIspSysGetRegBase() + 0x269100);
    handle->wdma11_cfg = (volatile Mercury6_reg_isp_wdma *)(VifIspSysGetRegBase() + 0x269180);
    handle->dma_fbc2_cfg = (volatile Mercury6_reg_isp_dma_fbc *)(VifIspSysGetRegBase() + 0x2691E0);

    handle->wdma12_cfg = (volatile Mercury6_reg_isp_wdma *)(VifIspSysGetRegBase() + 0x269200);
    handle->wdma13_cfg = (volatile Mercury6_reg_isp_wdma *)(VifIspSysGetRegBase() + 0x269280);
    handle->wdma14_cfg = (volatile Mercury6_reg_isp_wdma *)(VifIspSysGetRegBase() + 0x269300);
    handle->wdma15_cfg = (volatile Mercury6_reg_isp_wdma *)(VifIspSysGetRegBase() + 0x269380);
    handle->dma_fbc3_cfg = (volatile Mercury6_reg_isp_dma_fbc *)(VifIspSysGetRegBase() + 0x2693E0);

    *p_handle = handle;

    return 0;
}

void HalVifIsp_GetDmaInfo(ISP_HAL_HANDLE hnd, IspDmaId_e id, WdmaInfo_t *info)
{
    volatile Mercury6_reg_isp_wdma *dma = ISP_WDMABase(hnd, id);
    info->uWidth = dma->reg_isp_wdma_width_m1;
    info->uHeight = dma->reg_isp_wdma_height_m1;
}

void HalVifIsp_GetSubDmaInfo(ISP_HAL_HANDLE hnd, IspDmaId_e id, WdmaInfo_t *info)
{
    info->uWidth = 0;
    info->uHeight = 0;
}

int HalVifIsp_Deinit(ISP_HAL_HANDLE hnd)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;
    VifIspSysFree(handle);

    return 0;
}
