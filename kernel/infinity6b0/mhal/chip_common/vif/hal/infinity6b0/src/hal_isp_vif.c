#include "../../../../../include/common/mhal_common.h"
#include "../../../common/drv_ms_isp_general_vif.h"
#include "../pub/hal_isp_vif.h"
#include "../inc/arch/infinity6b0_reg_isp0.h"
#include "../inc/arch/infinity6b0_reg_isp_wdma.h"
#include "../inc/hal_isp_private_vif.h"
#include "../../../common/isp_sys_api_vif.h"
#include "../../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_dma_fbc.h"
#include "ms_platform.h"
#include "../../../drv/inc/vif_log.h"

void VifIsp_RegW(ISP_HAL_HANDLE hHnd, void *pVirtBase, short unsigned int nOffset, short unsigned int nVal);
void VifIsp_RegWM(ISP_HAL_HANDLE hHnd, void *pVirtBase, short unsigned int nOffset, short unsigned int nVal, short unsigned int nMask);
unsigned char _VifIspRegBitShift(short unsigned int nBitmask);
static volatile infinity6b0_reg_isp_wdma *ISP_WDMABase(ISP_HAL_HANDLE hnd, IspDmaId_e id);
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
int VifIsp_WdmaEnable(ISP_HAL_HANDLE hnd, IspDmaId_e id, MS_BOOL enable);
int VifIsp_RAW_Store_Mode(ISP_HAL_HANDLE hnd, IspDmaId_e isp_dma_id, ISP_DMA_POSITION_e isp_dma_pos, unsigned int ulmode);
int VifIsp_4Pixel_Data_Pak_AtMsb_To_Wdma(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, MS_BOOL enable);
int VifIsp_WDMAMiuSel(ISP_HAL_HANDLE hnd, IspDmaId_e id, short unsigned int wdma_miu_sel);
int VifIsp_WDMASetCurrentFrameIndex(ISP_HAL_HANDLE hnd, IspDmaId_e id, short unsigned int frame_index);
int VifIsp_WDMASetFrameIndexMode(ISP_HAL_HANDLE hnd, IspDmaId_e id, short unsigned int frame_index_mode);
int VifIsp_WDMAStartLineCntThreshold(ISP_HAL_HANDLE hnd, IspDmaId_e id, short unsigned int line_cnt_thres);
int VifIsp_WDMASetVSyncLine2RDMA(ISP_HAL_HANDLE hnd, IspDmaId_e id, short unsigned int vsync_line);
int VifIsp_DmaCompressEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable);
int VifIsp_DmaFbcEnable(ISP_HAL_HANDLE hnd, IspDmaId_e id, MS_BOOL enable);
int HalVifIsp_Init(ISP_HAL_HANDLE *p_handle);
void HalVifIsp_GetDmaInfo(ISP_HAL_HANDLE hnd, IspDmaId_e id, WdmaInfo_t *info);
void HalVifIsp_GetSubDmaInfo(ISP_HAL_HANDLE hnd, IspDmaId_e id, WdmaInfo_t *info);
int HalVifIsp_Deinit(ISP_HAL_HANDLE hnd);

void VifIsp_RegW(ISP_HAL_HANDLE hHnd, void *pVirtBase, short unsigned int nOffset, short unsigned int nVal)
{
    volatile u16 *pRegBase = (volatile u16 *)pVirtBase;
    pRegBase[nOffset] = nVal;
}

void VifIsp_RegWM(ISP_HAL_HANDLE hHnd, void *pVirtBase, short unsigned int nOffset, short unsigned int nVal, short unsigned int nMask)
{
    volatile u16 *pRegBase = (volatile u16 *)pVirtBase;
    pRegBase[nOffset] = (pRegBase[nOffset] & ~nMask) | nVal;
}

unsigned char _VifIspRegBitShift(short unsigned int nBitmask)
{
    u8 n;

    for (n = 0; n < 16; n++)
    {
        if ((nBitmask >> n) & 0x1)
            break;
    }
    return n;
}

static volatile infinity6b0_reg_isp_wdma *ISP_WDMABase(ISP_HAL_HANDLE hnd, IspDmaId_e id)
{
    if (id == ISP_DMA_PIPE1)
    {
        return *(volatile infinity6b0_reg_isp_wdma **)((int)hnd + 8);
    }
    if (id != ISP_DMA_PIPE0)
    {
        if (id == ISP_DMA_GENERAL)
        {
            return *(volatile infinity6b0_reg_isp_wdma **)((int)hnd + 0xc);
        }
        return NULL;
    }
    return *(volatile infinity6b0_reg_isp_wdma **)((int)hnd + 4);
}

int VifIsp_WDMAAuto(ISP_HAL_HANDLE hnd, IspDmaId_e id, MS_BOOL enable)
{
    volatile infinity6b0_reg_isp_wdma *dma = ISP_WDMABase(hnd, id);

    dma->reg_isp_wdma_auto = enable;

    return 0;
}

int VifIsp_WDMASwTrig(ISP_HAL_HANDLE hnd, IspDmaId_e id)
{
    volatile infinity6b0_reg_isp_wdma *dma = ISP_WDMABase(hnd, id);

    dma->reg_isp_wdma_trigger_mode = 1;

    dma->reg_isp_wdma_trigger = 1;

    return 0;
}

int VifIsp_WDMASetHighPri(ISP_HAL_HANDLE hnd, IspDmaId_e id, MS_BOOL enable)
{
    return 0;
}

int VifIsp_WDMAReqThd(ISP_HAL_HANDLE hnd, IspDmaId_e id, int thd)
{
    return 0;
}

int VifIsp_WDMAReqHighPriThd(ISP_HAL_HANDLE hnd, IspDmaId_e id, int thd)
{
    return 0;
}

int VifIsp_WDMAReqBustNum(ISP_HAL_HANDLE hnd, IspDmaId_e id, int num)
{
    return 0;
}

int VifIsp_WDMAStatusClear(ISP_HAL_HANDLE hnd, IspDmaId_e id)
{
    volatile infinity6b0_reg_isp_wdma *piVar1;

    piVar1 = ISP_WDMABase(hnd,id);
    piVar1->reg_isp_wdma_status_clr = 1;
    return 0;
}

int VifIsp_WDMABaseAddr(ISP_HAL_HANDLE hnd, IspDmaId_e id, unsigned int addr)
{
    volatile infinity6b0_reg_isp_wdma *dma = ISP_WDMABase(hnd, id);

    dma->reg_isp_wdma_base0 = addr >> 4;
    dma->reg_isp_wdma_base0_1 = addr >> 20;
    return 0;
}

int VifIsp_WDMADataPrecision(ISP_HAL_HANDLE hnd, IspDmaId_e id, ISP_DATAPRECISION prec)
{
    volatile infinity6b0_reg_isp_wdma *dma = ISP_WDMABase(hnd, id);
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
    volatile infinity6b0_reg_isp_wdma *dma = ISP_WDMABase(hnd, id);
    int nomt;
    int denomt;
    int _1tnp = 1;
    unsigned short wdma_pitch;

    switch (isp_data_prec)
    {
        case ISP_DATAPRECISION_16:
            wdma_pitch = min_t(unsigned int, ((width + 7) * 16) / 128, 0xFFF);
            break;
        case ISP_DATAPRECISION_12:
            wdma_pitch = min_t(unsigned int, (width * 12) / 128, 0xFFF);
            break;
        case ISP_DATAPRECISION_10:
            wdma_pitch = min_t(unsigned int, (width * 10) / 128, 0xFFF);
            break;
        case ISP_DATAPRECISION_8:
            wdma_pitch = min_t(unsigned int, (width * 8) / 128, 0xFFF);
            break;
        case ISP_DATAPRECISION_1T4P_16:
            wdma_pitch = min_t(unsigned int, (width + 7) / 8, 0xFFF);
            _1tnp = 4;
            break;
        case ISP_DATAPRECISION_1T4P_12:
            wdma_pitch = min_t(unsigned int, (width + 31) / 32 * 3, 0xFFF);
            _1tnp = 4;
            break;
        case ISP_DATAPRECISION_1T4P_10:
            wdma_pitch = min_t(unsigned int, (width + 63) / 64 * 5, 0xFFF);
            _1tnp = 4;
            break;
        case ISP_DATAPRECISION_1T4P_8:
            wdma_pitch = min_t(unsigned int, (width + 15) / 16, 0xFFF);
            _1tnp = 4;
            break;
        case ISP_DATAPRECISION_FBC_12:
            wdma_pitch = min_t(unsigned int, (width + 15) / 16, 0xFFF);
            _1tnp = 8;
            break;
        case ISP_DATAPRECISION_1T4P_8_EXT:
            wdma_pitch = min_t(unsigned int, (width + 2) / 4, 0xFFF);
            break;
        default:
            return -1;
    }
    dma->reg_isp_wdma_pitch = wdma_pitch;
    dma->reg_isp_wdma_width_m1 = width / _1tnp - 1;
    dma->reg_isp_wdma_height_m1 = height - 1;
    dma->reg_isp_wdma_height_en = 1;
    return 0;
}

int VifIsp_RawStorePipeUpdatePitch(ISP_HAL_HANDLE hnd, IspDmaId_e id, unsigned int pitch)
{
    volatile infinity6b0_reg_isp_wdma *dma = ISP_WDMABase(hnd, id);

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
    u32 uVar2;

    if (isp_pipe == ISP_PIPE_0)
    {
        switch(fmt)
        {
            case ISP_DATAPRECISION_8:
            iVar1 = *(int *)hnd;
            uVar2 = *(volatile u32 *)(iVar1 + 0x48) & 0xfffffcff;
            break;
            case ISP_DATAPRECISION_10:
            iVar1 = *(int *)hnd;
            uVar2 = *(volatile u32 *)(iVar1 + 0x48) & 0xfffffcff | 0x100;
            break;
            case ISP_DATAPRECISION_16:
            iVar1 = *(int *)hnd;
            uVar2 = *(volatile u32 *)(iVar1 + 0x48) & 0xfffffcff | 0x200;
            break;
            case ISP_DATAPRECISION_12:
            iVar1 = *(int *)hnd;
            uVar2 = *(volatile u32 *)(iVar1 + 0x48) | 0x300;
            break;
            default:
            goto LAB_0004ae60;
        }
    }
    else
    {
        if (isp_pipe != ISP_PIPE_1)
        {
            return 0;
        }
        switch(fmt)
        {
            case ISP_DATAPRECISION_8:
            iVar1 = *(int *)hnd;
            uVar2 = *(volatile u32 *)(iVar1 + 0x48) & 0xffffcfff;
            break;
            case ISP_DATAPRECISION_10:
            iVar1 = *(int *)hnd;
            uVar2 = *(volatile u32 *)(iVar1 + 0x48) & 0xffffcfff | 0x1000;
            break;
            case ISP_DATAPRECISION_16:
            iVar1 = *(int *)hnd;
            uVar2 = *(volatile u32 *)(iVar1 + 0x48) & 0xffffcfff | 0x2000;
            break;
            case ISP_DATAPRECISION_12:
            iVar1 = *(int *)hnd;
            uVar2 = *(volatile u32 *)(iVar1 + 0x48) | 0x3000;
            break;
            default:
LAB_0004ae60:
            return -1;
        }
    }
    *(volatile u32 *)(iVar1 + 0x48) = uVar2;
    return 0;
}

int VifIsp_SenYCOrder(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, SEN_YC_ORDER order)
{
    return 0;
}

int VifIsp_EnableISP(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, MS_BOOL enable)
{
    int iVar1;
    u32 uVar2;

    if (isp_pipe == ISP_PIPE_0)
    {
        iVar1 = *(int *)hnd;
        uVar2 = enable & 1 | *(volatile u32 *)(iVar1 + 0x14) & 0xfffffffe;
    }
    else
    {
        if (isp_pipe != ISP_PIPE_1)
        {
            return 0;
        }
        iVar1 = *(int *)hnd;
        uVar2 = *(volatile u32 *)(iVar1 + 0x14) & 0xfffffffd | (enable & 1) << 1;
    }
    *(volatile u32 *)(iVar1 + 0x14) = uVar2;
    return 0;
}

int VifIsp_SWReset(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, MS_BOOL enable)
{
    int iVar1;
    u32 uVar2;

    if (isp_pipe == ISP_PIPE_0)
    {
        iVar1 = *(int *)hnd;
        uVar2 = *(volatile u32 *)(iVar1 + 0x24) & 0xfffffffe;
        if (enable == 0)
        {
            uVar2 = uVar2 | 1;
        }
    }
    else
    {
        if (isp_pipe != ISP_PIPE_1)
        {
            return 0;
        }
        iVar1 = *(int *)hnd;
        uVar2 = *(volatile u32 *)(iVar1 + 0x24) & 0xfffffffd | (u32)(enable == 0) << 1;
    }
    *(volatile u32 *)(iVar1 + 0x24) = uVar2;
    return 0;
}

int VifIsp_WdmaEnable(ISP_HAL_HANDLE hnd, IspDmaId_e id, MS_BOOL enable)
{
    volatile infinity6b0_reg_isp_wdma *dma = ISP_WDMABase(hnd, id);
    dma->reg_isp_wdma_en = enable;

    return 0;
}

int VifIsp_RAW_Store_Mode(ISP_HAL_HANDLE hnd, IspDmaId_e isp_dma_id, ISP_DMA_POSITION_e isp_dma_pos, unsigned int ulmode)
{
    int iVar1;
    u32 uVar2;

    if (isp_dma_pos == ISP_DMA_POSITION_HEAD)
    {
        if (isp_dma_id == ISP_DMA_PIPE0)
        {
            iVar1 = *(int *)hnd;
            uVar2 = ulmode & 1 | *(volatile u32 *)(iVar1 + 0x40) & 0xfffffffe;
        }
        else
        {
            if (isp_dma_id != ISP_DMA_PIPE1)
            {
                return 0;
            }
            iVar1 = *(int *)hnd;
            uVar2 = *(volatile u32 *)(iVar1 + 0x40) & 0xffffffef | (ulmode & 1) << 4;
        }
    }
    else
    {
        if (isp_dma_pos != ISP_DMA_POSITION_TAIL)
        {
            return 0;
        }
        if (isp_dma_id == ISP_DMA_PIPE0)
        {
            iVar1 = *(int *)hnd;
            uVar2 = *(volatile u32 *)(iVar1 + 0x40) & 0xfffffffb | (ulmode & 1) << 2;
        }
        else
        {
            if (isp_dma_id != ISP_DMA_PIPE1)
            {
                return 0;
            }
            iVar1 = *(int *)hnd;
            uVar2 = *(volatile u32 *)(iVar1 + 0x40) & 0xffffffbf | (ulmode & 1) << 6;
        }
    }
    *(volatile u32 *)(iVar1 + 0x40) = uVar2;
    return 0;
}

int VifIsp_4Pixel_Data_Pak_AtMsb_To_Wdma(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, MS_BOOL enable)
{
    int iVar1;
    u32 uVar2;

    if (isp_pipe == ISP_PIPE_0)
    {
        iVar1 = *(int *)hnd;
        uVar2 = enable & 1 | *(volatile u32 *)(iVar1 + 0x48) & 0xfffffffe;
    }
    else
    {
        if (isp_pipe != ISP_PIPE_1)
        {
            return 0;
        }
        iVar1 = *(int *)hnd;
        uVar2 = *(volatile u32 *)(iVar1 + 0x48) & 0xffffffef | (enable & 1) << 4;
    }
    *(volatile u32 *)(iVar1 + 0x48) = uVar2;
    return 0;
}

int VifIsp_WDMAMiuSel(ISP_HAL_HANDLE hnd, IspDmaId_e id, short unsigned int wdma_miu_sel)
{
    volatile infinity6b0_reg_isp_wdma *dma = ISP_WDMABase(hnd, id);

    dma->reg_isp_wdma_miu_sel = (wdma_miu_sel > 3) ? 3 : wdma_miu_sel;

    return 0;
}

int VifIsp_WDMASetCurrentFrameIndex(ISP_HAL_HANDLE hnd, IspDmaId_e id, short unsigned int frame_index)
{
    volatile infinity6b0_reg_isp_wdma *piVar1;
    u32 uVar2;

    piVar1 = ISP_WDMABase(hnd,id);
    if (frame_index < 4)
    {
        uVar2 = frame_index & 1;
    }
    else
    {
        uVar2 = 1;
    }
    piVar1->reg_isp_wdma_fidx = uVar2;
    return 0;
}

int VifIsp_WDMASetFrameIndexMode(ISP_HAL_HANDLE hnd, IspDmaId_e id, short unsigned int frame_index_mode)
{
    volatile infinity6b0_reg_isp_wdma *piVar1;
    u32 uVar2;

    piVar1 = ISP_WDMABase(hnd,id);
    if (frame_index_mode < 4)
    {
        uVar2 = frame_index_mode & 1;
    }
    else
    {
        uVar2 = 1;
    }
    piVar1->reg_isp_wdma_fidx_md = uVar2;
    return 0;
}

int VifIsp_WDMAStartLineCntThreshold(ISP_HAL_HANDLE hnd, IspDmaId_e id, short unsigned int line_cnt_thres)
{
    volatile infinity6b0_reg_isp_wdma *dma = ISP_WDMABase(hnd, id);

    dma->reg_roll_wlcnt_th = (line_cnt_thres > 3) ? 3 : line_cnt_thres;

    return 0;
}

int VifIsp_WDMASetVSyncLine2RDMA(ISP_HAL_HANDLE hnd, IspDmaId_e id, short unsigned int vsync_line)
{
    volatile infinity6b0_reg_isp_wdma *dma = ISP_WDMABase(hnd, id);

    dma->reg_isp_wdma_vsline = vsync_line;

    return 0;
}

int VifIsp_DmaCompressEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable)
{
    return 0;
}

int VifIsp_DmaFbcEnable(ISP_HAL_HANDLE hnd, IspDmaId_e id, MS_BOOL enable)
{
    return 0;
}

int HalVifIsp_Init(ISP_HAL_HANDLE *p_handle)
{
    int *piVar1;
    void *pvVar2;

    piVar1 = VifIspSysMalloc(0x10);
    pvVar2 = VifIspSysGetRegBase();
    *piVar1 = (int)pvVar2 + 0x260400;
    pvVar2 = VifIspSysGetRegBase();
    piVar1[1] = (int)pvVar2 + 0x261000;
    pvVar2 = VifIspSysGetRegBase();
    piVar1[2] = (int)pvVar2 + 0x261080;
    pvVar2 = VifIspSysGetRegBase();
    piVar1[3] = (int)pvVar2 + 0x261100;
    *p_handle = piVar1;
    return 0;
}

void HalVifIsp_GetDmaInfo(ISP_HAL_HANDLE hnd, IspDmaId_e id, WdmaInfo_t *info)
{
    volatile infinity6b0_reg_isp_wdma *dma = ISP_WDMABase(hnd, id);
    info->uWidth = dma->reg_isp_wdma_width_m1;
    info->uHeight = dma->reg_isp_wdma_height_m1;
}

void HalVifIsp_GetSubDmaInfo(ISP_HAL_HANDLE hnd, IspDmaId_e id, WdmaInfo_t *info)
{
    info->uHeight = 0;
    info->uWidth = 0;
}

int HalVifIsp_Deinit(ISP_HAL_HANDLE hnd)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;
    VifIspSysFree(handle);

    return 0;
}
