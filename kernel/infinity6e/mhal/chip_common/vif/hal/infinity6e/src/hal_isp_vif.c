#include "cam_os_wrapper.h"
#include "../../../../../include/common/mhal_common.h"
#include "../../../common/drv_ms_isp_general_vif.h"
#include "../pub/hal_isp_vif.h"
#include "../inc/arch/infinity6e_reg_isp0.h"
#include "../inc/arch/infinity6e_reg_isp_wdma.h"
#include "../inc/arch/infinity6e_reg_isp_dma_fbc.h"
#include "../inc/hal_isp_private_vif.h"
#include "../../../common/isp_sys_api_vif.h"
#include "ms_platform.h"
#include "../../../drv/inc/vif_log.h"

void VifIsp_RegW(ISP_HAL_HANDLE hHnd, void *pVirtBase, u16 nOffset, u16 nVal);
void VifIsp_RegWM(ISP_HAL_HANDLE hHnd, void *pVirtBase, u16 nOffset, u16 nVal, u16 nMask);
u8 _VifIspRegBitShift(u16 nBitmask);
static volatile infinity6e_reg_isp_wdma *ISP_WDMABase(ISP_HAL_HANDLE hnd, IspDmaId_e id);
int VifIsp_WDMAAuto(ISP_HAL_HANDLE hnd, IspDmaId_e id, MS_BOOL enable);
int VifIsp_WDMASwTrig(ISP_HAL_HANDLE hnd, IspDmaId_e id);
int VifIsp_WDMASetHighPri(ISP_HAL_HANDLE hnd, IspDmaId_e id, MS_BOOL enable);
int VifIsp_WDMAReqThd(ISP_HAL_HANDLE hnd, IspDmaId_e id, int thd);
int VifIsp_WDMAReqHighPriThd(ISP_HAL_HANDLE hnd, IspDmaId_e id, int thd);
int VifIsp_WDMAReqBustNum(ISP_HAL_HANDLE hnd, IspDmaId_e id, int num);
int VifIsp_WDMAStatusClear(ISP_HAL_HANDLE hnd, IspDmaId_e id);
int VifIsp_WDMABaseAddr(ISP_HAL_HANDLE hnd, IspDmaId_e id, unsigned int addr);
int VifIsp_WDMADataPrecision(ISP_HAL_HANDLE hnd, IspDmaId_e id, ISP_DATAPRECISION prec);
int VifIsp_WDMASetPitch(ISP_HAL_HANDLE hnd, IspDmaId_e id, int width, int height, ISP_DATAPRECISION isp_data_prec);
int VifIsp_RawStorePipeUpdatePitch(ISP_HAL_HANDLE hnd, IspDmaId_e id, unsigned int pitch);
int VifIsp_SenDataType(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, SEN_DATATYPE type);
int VifIsp_SenDataPrecision(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, ISP_DATAPRECISION fmt);
int VifIsp_SenYCOrder(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, SEN_YC_ORDER order);
int VifIsp_EnableISP(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, MS_BOOL enable);
int VifIsp_SWReset(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, MS_BOOL enable);
int VifIsp_WDMAReset(ISP_HAL_HANDLE hnd, IspDmaId_e id);
int VifIsp_WdmaEnable(ISP_HAL_HANDLE hnd, IspDmaId_e id, MS_BOOL enable);
int VifIsp_RAW_Store_Mode(ISP_HAL_HANDLE hnd, IspDmaId_e isp_dma_id, ISP_DMA_POSITION_e isp_dma_pos, u32 ulmode);
int VifIsp_4Pixel_Data_Pak_AtMsb_To_Wdma(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, MS_BOOL enable);
int VifIsp_WDMAMiuSel(ISP_HAL_HANDLE hnd, IspDmaId_e id, u16 wdma_miu_sel);
int VifIsp_WDMASetCurrentFrameIndex(ISP_HAL_HANDLE hnd, IspDmaId_e id, u16 frame_index);
int VifIsp_WDMASetFrameIndexMode(ISP_HAL_HANDLE hnd, IspDmaId_e id, u16 frame_index_mode);
int VifIsp_WDMAStartLineCntThreshold(ISP_HAL_HANDLE hnd, IspDmaId_e id, u16 line_cnt_thres);
int VifIsp_WDMASetVSyncLine2RDMA(ISP_HAL_HANDLE hnd, IspDmaId_e id, u16 vsync_line);
int VifIsp_DmaCompressEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable);
int VifIsp_DmaFbcEnable(ISP_HAL_HANDLE hnd, IspDmaId_e id, MS_BOOL enable);
int VifIsp_DmaWFFStart(ISP_HAL_HANDLE hnd, IspDmaId_e id, u8 wff_start);
int VifIsp_DmaWFFSize(ISP_HAL_HANDLE hnd, IspDmaId_e id, u8 wff_size);
int HalVifIsp_Init(ISP_HAL_HANDLE *p_handle);
void HalVifIsp_GetDmaInfo(ISP_HAL_HANDLE hnd, IspDmaId_e id, WdmaInfo_t *info);
void HalVifIsp_GetSubDmaInfo(ISP_HAL_HANDLE hnd, IspDmaId_e id, WdmaInfo_t *info);
int HalVifIsp_Deinit(ISP_HAL_HANDLE hnd);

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

static volatile infinity6e_reg_isp_wdma *ISP_WDMABase(ISP_HAL_HANDLE hnd, IspDmaId_e id)
{
    if (id != ISP_DMA_PIPE1)
    {
        if (id != ISP_DMA_PIPE2)
        {
            if (id != ISP_DMA_PIPE0)
                return NULL;
            return *(volatile infinity6e_reg_isp_wdma **)((int)hnd + 4);
        }
        return *(volatile infinity6e_reg_isp_wdma **)((int)hnd + 0xc);
    }
    return *(volatile infinity6e_reg_isp_wdma **)((int)hnd + 8);
}

int VifIsp_WDMAAuto(ISP_HAL_HANDLE hnd, IspDmaId_e id, MS_BOOL enable)
{
    volatile infinity6e_reg_isp_wdma *dma = ISP_WDMABase(hnd, id);

    dma->reg_isp_wdma_auto = enable;

    return 0;
}

int VifIsp_WDMASwTrig(ISP_HAL_HANDLE hnd, IspDmaId_e id)
{
    volatile infinity6e_reg_isp_wdma *dma = ISP_WDMABase(hnd, id);

    dma->reg_isp_wdma_trigger_mode = 1;

    dma->reg_isp_wdma_trigger = 1;

    return 0;
}

int VifIsp_WDMASetHighPri(ISP_HAL_HANDLE hnd, IspDmaId_e id, MS_BOOL enable)
{
    volatile infinity6e_reg_isp_wdma *dma;

    dma = ISP_WDMABase(hnd, id);
    dma->reg_isp_wdma_wreq_hpri_set = enable;

    return 0;
}

int VifIsp_WDMAReqThd(ISP_HAL_HANDLE hnd, IspDmaId_e id, int thd)
{
    volatile infinity6e_reg_isp_wdma *piVar1;
    int iVar2;
    u8 bVar3;

    piVar1 = ISP_WDMABase(hnd,id);
    iVar2 = Chip_Get_Package_Type();
    if (iVar2 == 2)
    {
        bVar3 = 0x11;
    }
    else if (iVar2 == 0x30)
    {
        bVar3 = 0x11;
    }
    else
    {
        bVar3 = 0x10;
    }
    piVar1->reg_isp_wdma_wreq_thrd = bVar3;
    return 0;
}

int VifIsp_WDMAReqHighPriThd(ISP_HAL_HANDLE hnd, IspDmaId_e id, int thd)
{
    volatile infinity6e_reg_isp_wdma *dma = ISP_WDMABase(hnd, id);

    dma->reg_isp_wdma_wreq_hpri = (thd > 0x1F) ? 0x1F : thd;

    return 0;
}

int VifIsp_WDMAReqBustNum(ISP_HAL_HANDLE hnd, IspDmaId_e id, int num)
{
    volatile infinity6e_reg_isp_wdma *piVar1;
    int iVar2;

    piVar1 = ISP_WDMABase(hnd,id);
    iVar2 = Chip_Get_Package_Type();
    piVar1->reg_isp_wdma_wreq_max = (iVar2 == 2) ? 0x3e : (iVar2 == 0x30) ? 0x3e : 0x20;
    return 0;
}

int VifIsp_WDMAStatusClear(ISP_HAL_HANDLE hnd, IspDmaId_e id)
{
    volatile infinity6e_reg_isp_wdma *piVar1;

    piVar1 = ISP_WDMABase(hnd,id);
    piVar1->reg_isp_wdma_status_clr = 1;
    return 0;
}

int VifIsp_WDMABaseAddr(ISP_HAL_HANDLE hnd, IspDmaId_e id, unsigned int addr)
{
    volatile infinity6e_reg_isp_wdma *dma = ISP_WDMABase(hnd, id);

    dma->reg_isp_wdma_base0 = addr >> 4;
    dma->reg_isp_wdma_base0_1 = addr >> 20;
    return 0;
}

int VifIsp_WDMADataPrecision(ISP_HAL_HANDLE hnd, IspDmaId_e id, ISP_DATAPRECISION prec)
{
    volatile infinity6e_reg_isp_wdma *dma = ISP_WDMABase(hnd, id);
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

int VifIsp_WDMASetPitch(ISP_HAL_HANDLE hnd, IspDmaId_e id, int width, int height, ISP_DATAPRECISION isp_data_prec)
{
    volatile infinity6e_reg_isp_wdma *dma = ISP_WDMABase(hnd, id);
    unsigned int pitch;
    int ppc = 1;

    switch (isp_data_prec)
    {
        case ISP_DATAPRECISION_8:
            pitch = ((width + 15) * 8) / 128;
            break;
        case ISP_DATAPRECISION_10:
            pitch = (width * 10) / 128;
            break;
        case ISP_DATAPRECISION_16:
            pitch = ((width + 7) * 16) / 128;
            break;
        case ISP_DATAPRECISION_12:
            pitch = (width * 12) / 128;
            break;
        case ISP_DATAPRECISION_1T4P_8:
            pitch = (width + 15) / 16;
            ppc = 4;
            break;
        case ISP_DATAPRECISION_1T4P_10:
            pitch = (width + 63) / 64 * 5;
            ppc = 4;
            break;
        case ISP_DATAPRECISION_1T4P_16:
            pitch = (width + 7) / 8;
            ppc = 4;
            break;
        case ISP_DATAPRECISION_1T4P_12:
            pitch = (width + 31) / 32 * 3;
            ppc = 4;
            break;
        case ISP_DATAPRECISION_FBC_12:
            pitch = (width + 15) / 16;
            ppc = 8;
            break;
        default:
            return -1;
    }
    if (pitch > 0xFFF)
        pitch = 0xFFF;
    dma->reg_isp_wdma_pitch = pitch;
    dma->reg_isp_wdma_width_m1 = (width - 1 + ppc) / ppc - 1;
    dma->reg_isp_wdma_height_m1 = height - 1;
    dma->reg_isp_wdma_height_en = 1;
    return 0;
}

int VifIsp_RawStorePipeUpdatePitch(ISP_HAL_HANDLE hnd, IspDmaId_e id, unsigned int pitch)
{
    volatile infinity6e_reg_isp_wdma *dma = ISP_WDMABase(hnd, id);

    dma->reg_isp_wdma_pitch = pitch;

    return 0;
}

int VifIsp_SenDataType(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, SEN_DATATYPE type)
{
    return 0;
}

int VifIsp_SenDataPrecision(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, ISP_DATAPRECISION fmt)
{
    int iVar1;
    u8 bVar2;

    if (isp_pipe != ISP_PIPE_1)
    {
        if (isp_pipe == ISP_PIPE_2)
        {
            *(volatile u8 *)(*(volatile int *)hnd + 0x4d) = *(volatile u8 *)(*(volatile int *)hnd + 0x4d) & 0xfc | (u8)fmt & 3;
            return 0;
        }
        if (isp_pipe != ISP_PIPE_0)
            return 0;
        iVar1 = *(volatile int *)hnd;
        bVar2 = *(volatile u8 *)(iVar1 + 0x49) & 0xfc | (u8)fmt & 3;
    }
    else
    {
        iVar1 = *(volatile int *)hnd;
        bVar2 = *(volatile u8 *)(iVar1 + 0x49) & 0xcf | (u8)((fmt & ISP_DATAPRECISION_12) << 4);
    }
    *(volatile u8 *)(iVar1 + 0x49) = bVar2;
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
    int iVar1;
    u8 bVar2;

    if (isp_pipe != ISP_PIPE_1)
    {
        if (isp_pipe != ISP_PIPE_2)
        {
            if (isp_pipe != ISP_PIPE_0)
                return 0;
            iVar1 = *(volatile int *)hnd;
            bVar2 = *(volatile u8 *)(iVar1 + 0x24) & 0xfe | enable == 0;
        }
        else
        {
            iVar1 = *(volatile int *)hnd;
            bVar2 = *(volatile u8 *)(iVar1 + 0x24) & 0xfb | (enable == 0) << 2;
        }
    }
    else
    {
        iVar1 = *(volatile int *)hnd;
        bVar2 = *(volatile u8 *)(iVar1 + 0x24) & 0xfd | (enable == 0) << 1;
    }
    *(volatile u8 *)(iVar1 + 0x24) = bVar2;
    return 0;
}

int VifIsp_WDMAReset(ISP_HAL_HANDLE hnd, IspDmaId_e id)
{
    u16 uVar1;
    int iVar2;

    iVar2 = *(volatile int *)hnd;
    *(volatile u8 *)(iVar2 + 0x1e8) = 0;
    *(volatile u8 *)(iVar2 + 0x1e9) = 0;
    iVar2 = *(volatile int *)hnd;
    do
    {
        uVar1 = *(volatile u16 *)(iVar2 + 0x100);
    } while ((uVar1 & 0x200) != 0);
    *(volatile u8 *)(iVar2 + 0x24) = *(volatile u8 *)(iVar2 + 0x24) & 0xf7;
    *(volatile u8 *)(*(volatile int *)hnd + 0x24) = *(volatile u8 *)(*(volatile int *)hnd + 0x24) | 8;
    iVar2 = *(volatile int *)hnd;
    *(volatile u8 *)(iVar2 + 0x1e8) = 0x5a;
    *(volatile u8 *)(iVar2 + 0x1e9) = 0x5a;
    return uVar1 & 0x200;
}

int VifIsp_WdmaEnable(ISP_HAL_HANDLE hnd, IspDmaId_e id, MS_BOOL enable)
{
    volatile infinity6e_reg_isp_wdma *dma = ISP_WDMABase(hnd, id);
    dma->reg_isp_wdma_en = enable;

    return 0;
}

int VifIsp_RAW_Store_Mode(ISP_HAL_HANDLE hnd, IspDmaId_e isp_dma_id, ISP_DMA_POSITION_e isp_dma_pos, u32 ulmode)
{
    int iVar1;
    u8 bVar2;

    if (isp_dma_pos != ISP_DMA_POSITION_HEAD)
    {
        if (isp_dma_pos != ISP_DMA_POSITION_TAIL)
            return 0;
        if (isp_dma_id != ISP_DMA_PIPE1)
        {
            if (isp_dma_id == ISP_DMA_PIPE2)
            {
                iVar1 = *(volatile int *)hnd;
                bVar2 = *(volatile u8 *)(iVar1 + 0x41) & 0xfb | (u8)((ulmode & 1) << 2);
                *(volatile u8 *)(iVar1 + 0x41) = bVar2;
                return 0;
            }
            if (isp_dma_id != ISP_DMA_PIPE0)
                return 0;
            iVar1 = *(volatile int *)hnd;
            bVar2 = *(volatile u8 *)(iVar1 + 0x40) & 0xfb | (u8)((ulmode & 1) << 2);
        }
        else
        {
            iVar1 = *(volatile int *)hnd;
            bVar2 = *(volatile u8 *)(iVar1 + 0x40) & 0xbf | (u8)((ulmode & 1) << 6);
        }
    }
    else if (isp_dma_id != ISP_DMA_PIPE1)
    {
        if (isp_dma_id == ISP_DMA_PIPE2)
        {
            iVar1 = *(volatile int *)hnd;
            bVar2 = *(volatile u8 *)(iVar1 + 0x41) & 0xfe | (u8)ulmode & 1;
            *(volatile u8 *)(iVar1 + 0x41) = bVar2;
            return 0;
        }
        if (isp_dma_id != ISP_DMA_PIPE0)
            return 0;
        iVar1 = *(volatile int *)hnd;
        bVar2 = *(volatile u8 *)(iVar1 + 0x40) & 0xfe | (u8)ulmode & 1;
    }
    else
    {
        iVar1 = *(volatile int *)hnd;
        bVar2 = *(volatile u8 *)(iVar1 + 0x40) & 0xef | (u8)((ulmode & 1) << 4);
    }
    *(volatile u8 *)(iVar1 + 0x40) = bVar2;
    return 0;
}

int VifIsp_4Pixel_Data_Pak_AtMsb_To_Wdma(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, MS_BOOL enable)
{
    int iVar1;
    u8 bVar2;

    if (isp_pipe != ISP_PIPE_1)
    {
        if (isp_pipe == ISP_PIPE_2)
        {
            *(volatile u8 *)(*(volatile int *)hnd + 0x4c) = *(volatile u8 *)(*(volatile int *)hnd + 0x4c) & 0xfe | enable & 1;
            return 0;
        }
        if (isp_pipe != ISP_PIPE_0)
            return 0;
        iVar1 = *(volatile int *)hnd;
        bVar2 = *(volatile u8 *)(iVar1 + 0x48) & 0xfe | enable & 1;
    }
    else
    {
        iVar1 = *(volatile int *)hnd;
        bVar2 = *(volatile u8 *)(iVar1 + 0x48) & 0xef | (enable & 1) << 4;
    }
    *(volatile u8 *)(iVar1 + 0x48) = bVar2;
    return 0;
}

int VifIsp_WDMAMiuSel(ISP_HAL_HANDLE hnd, IspDmaId_e id, u16 wdma_miu_sel)
{
    volatile infinity6e_reg_isp_wdma *dma = ISP_WDMABase(hnd, id);

    dma->reg_isp_wdma_miu_sel = (wdma_miu_sel > 3) ? 3 : wdma_miu_sel;

    return 0;
}

int VifIsp_WDMASetCurrentFrameIndex(ISP_HAL_HANDLE hnd, IspDmaId_e id, u16 frame_index)
{
    volatile infinity6e_reg_isp_wdma *dma = ISP_WDMABase(hnd, id);

    dma->reg_isp_wdma_fidx = (frame_index > 3) ? 3 : frame_index;

    return 0;
}

int VifIsp_WDMASetFrameIndexMode(ISP_HAL_HANDLE hnd, IspDmaId_e id, u16 frame_index_mode)
{
    volatile infinity6e_reg_isp_wdma *dma = ISP_WDMABase(hnd, id);

    if (frame_index_mode > 3)
        frame_index_mode = 3;
    dma->reg_isp_wdma_fidx_md = frame_index_mode;
    return 0;
}

int VifIsp_WDMAStartLineCntThreshold(ISP_HAL_HANDLE hnd, IspDmaId_e id, u16 line_cnt_thres)
{
    volatile infinity6e_reg_isp_wdma *dma = ISP_WDMABase(hnd, id);

    dma->reg_roll_wlcnt_th = (line_cnt_thres > 3) ? 3 : line_cnt_thres;

    return 0;
}

int VifIsp_WDMASetVSyncLine2RDMA(ISP_HAL_HANDLE hnd, IspDmaId_e id, u16 vsync_line)
{
    volatile infinity6e_reg_isp_wdma *dma = ISP_WDMABase(hnd, id);

    dma->reg_isp_wdma_vsline = vsync_line;

    return 0;
}

int VifIsp_DmaCompressEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable)
{
    **(u8 **)((int)hnd + 0x10) = **(u8 **)((int)hnd + 0x10) & 0xfe | enable & 1;
    return 0;
}

int VifIsp_DmaFbcEnable(ISP_HAL_HANDLE hnd, IspDmaId_e id, MS_BOOL enable)
{
    u8 bVar1;
    volatile u8 *pbVar3;

    pbVar3 = *(u8 **)((int)hnd + 0x10);
    if (id != ISP_DMA_PIPE1)
    {
        if (id != ISP_DMA_PIPE2)
        {
            if (id == ISP_DMA_PIPE0)
            {
                *pbVar3 = *pbVar3 & 0xef | (u8)((enable & 1) << 4);
                return 0;
            }
            return -1;
        }
        bVar1 = *pbVar3 & 0xbf | (u8)((enable & 1) << 6);
    }
    else
        bVar1 = *pbVar3 & 0xdf | (u8)((enable & 1) << 5);
    *pbVar3 = bVar1;
    return 0;
}

int VifIsp_DmaWFFStart(ISP_HAL_HANDLE hnd, IspDmaId_e id, u8 wff_start)
{
    u8 bVar1;
    int iVar2;
    int iVar3;

    iVar3 = *(volatile int *)((int)hnd + 0x10);
    iVar2 = 0;
    if (wff_start != 0)
    {
        if (wff_start == 16)
        {
            iVar2 = 1;
        }
        else if (wff_start != ' ')
        {
            if (wff_start != '0')
                return -1;
            iVar2 = 3;
        }
        else
            iVar2 = 2;
    }
    switch (id)
    {
        case ISP_DMA_PIPE0:
            bVar1 = *(volatile u8 *)(iVar3 + 0x18) & 0xfc | (u8)iVar2;
            break;
        case ISP_DMA_PIPE1:
            bVar1 = *(volatile u8 *)(iVar3 + 0x18) & 0xf3 | (u8)(iVar2 << 2);
            break;
        case ISP_DMA_PIPE2:
            bVar1 = *(volatile u8 *)(iVar3 + 0x18) & 0xcf | (u8)(iVar2 << 4);
            break;
        case ISP_DMA_GENERAL:
            bVar1 = *(volatile u8 *)(iVar3 + 0x18) & 0x3f | (u8)(iVar2 << 6);
            break;
        default:
            return -1;
    }
    *(volatile u8 *)(iVar3 + 0x18) = bVar1;
    return 0;
}

int VifIsp_DmaWFFSize(ISP_HAL_HANDLE hnd, IspDmaId_e id, u8 wff_size)
{
    u8 bVar1;
    int iVar2;
    int iVar3;

    iVar3 = *(volatile int *)((int)hnd + 0x10);
    if (wff_size == 0)
    {
        iVar2 = 3;
    }
    else if (wff_size == 16)
    {
        iVar2 = 0;
    }
    else if (wff_size != ' ')
    {
        if (wff_size != '@')
            return -1;
        iVar2 = 2;
    }
    else
        iVar2 = 1;
    switch (id)
    {
        case ISP_DMA_PIPE0:
            bVar1 = *(volatile u8 *)(iVar3 + 0x19) & 0xfc | (u8)iVar2;
            break;
        case ISP_DMA_PIPE1:
            bVar1 = *(volatile u8 *)(iVar3 + 0x19) & 0xf3 | (u8)(iVar2 << 2);
            break;
        case ISP_DMA_PIPE2:
            bVar1 = *(volatile u8 *)(iVar3 + 0x19) & 0xcf | (u8)(iVar2 << 4);
            break;
        case ISP_DMA_GENERAL:
            bVar1 = *(volatile u8 *)(iVar3 + 0x19) & 0x3f | (u8)(iVar2 << 6);
            break;
        default:
            return -1;
    }
    *(volatile u8 *)(iVar3 + 0x19) = bVar1;
    return 0;
}

int HalVifIsp_Init(ISP_HAL_HANDLE *p_handle)
{
    volatile int *piVar1;
    void *pvVar2;

    piVar1 = VifIspSysMalloc(0x14);
    pvVar2 = VifIspSysGetRegBase();
    *piVar1 = (int)pvVar2 + 0x260400;
    pvVar2 = VifIspSysGetRegBase();
    piVar1[1] = (int)pvVar2 + 0x261000;
    pvVar2 = VifIspSysGetRegBase();
    piVar1[2] = (int)pvVar2 + 0x261080;
    pvVar2 = VifIspSysGetRegBase();
    piVar1[3] = (int)pvVar2 + 0x261100;
    pvVar2 = VifIspSysGetRegBase();
    piVar1[4] = (int)pvVar2 + 0x2611e0;
    *p_handle = piVar1;
    return 0;
}

void HalVifIsp_GetDmaInfo(ISP_HAL_HANDLE hnd, IspDmaId_e id, WdmaInfo_t *info)
{
    volatile infinity6e_reg_isp_wdma *dma = ISP_WDMABase(hnd, id);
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
