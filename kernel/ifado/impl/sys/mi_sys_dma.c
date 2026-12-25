#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "../common/hal_common/mhal_common.h"
#include "hal_common/mhal_cmdq.h"
#include "cam_os_wrapper.h"
#include "../../interface/include/internal/kernel/mi_print.h"
#include "../../interface/include/sys/mi_sys_internal_rel.h"
#include "../../interface/include/sys/mi_sys_internal.h"
#include "mi_sys_inferGraph.h"
#include "mi_sys_buf_mgr.h"
#include "../../interface/include/sys/mi_sys_proc_fs_internal.h"
#include "mi_sys_chunk.h"
#include "mi_sys_modparam.h"
#include "mi_sys_cmdq.h"
#include "mi_sys_frc.h"
#include "../../interface/include/sys/mi_sys_impl.h"
#include "hal_common/hashtable.h"
#include "hal_common/hal_cmdq_reg.h"
#include "hal_common/hal_cmdq_misc.h"
#include "hal_common/drvcmdq_stat.h"
#include "mi_sys_proc.h"
#include "mi_sys_mprotect.h"
#include "mi_sys_common_param.h"
#include "ms_msys.h"
#include "mi_sys_local.h"

#define MI_SYS_ALIGN_DOWN(x, a) ((x) / (a) * (a))
#define MI_SYS_ALIGN_UP(x, a)   (((x) + (a)-1) / (a) * (a))
#define MI_SYS_VAL_U8X4(a, b, c, d) (((MI_U32)(a) << 24) | ((MI_U32)(b) << 16) | ((MI_U32)(c) << 8) | (MI_U32)(d))
#define CASE_BAYER(prec)                                                                                       \
    case RGB_BAYER_PIXEL(prec, E_MI_SYS_PIXEL_BAYERID_RG):                                                     \
    case RGB_BAYER_PIXEL(prec, E_MI_SYS_PIXEL_BAYERID_GR):                                                     \
    case RGB_BAYER_PIXEL(prec, E_MI_SYS_PIXEL_BAYERID_BG):                                                     \
    case RGB_BAYER_PIXEL(prec, E_MI_SYS_PIXEL_BAYERID_GB)

static MI_U64 _MI_SYS_Dma_GetSpan(MI_U32 u32Stride, MI_U32 u32Width, MI_U32 u32Height)
{
    return (MI_U64)u32Stride * (u32Height - 1) + u32Width;
}

MI_S32 MI_SYS_Dma_MemsetPa(MI_PHY pa, MI_U32 u32Val, MI_U32 u32Lenth)
{
    MI_S32             ret;
    MSYS_DMA_FILL_BILT stFillBlitConfig;

    if (!u32Lenth)
    {
        return MI_SUCCESS;
    }
    if (!pa)
    {
        DBG_ERR(41, "phyPa = 0!\n");
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }

    if (!MI_SYS_Mma_IsDramRange(pa, u32Lenth))
    {
        DBG_ERR(41, "illegal range %llx, length %x\n", pa, u32Lenth);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }

    CamOsMemset(&stFillBlitConfig, 0, sizeof(stFillBlitConfig));
    stFillBlitConfig.phyaddr      = pa;
    stFillBlitConfig.length       = u32Lenth;
    stFillBlitConfig.lineofst_dst = 1024;
    stFillBlitConfig.width_dst    = 1024;
    stFillBlitConfig.pattern      = u32Val;
    DBG_INFO(51, "phyaddr:%llx length:%d lineoffset_dst:%d width_dst:%d pattern:%d\n", stFillBlitConfig.phyaddr,
             stFillBlitConfig.length, stFillBlitConfig.lineofst_dst, stFillBlitConfig.width_dst,
             stFillBlitConfig.pattern);
    ret = msys_dma_fill_lineoffset(&stFillBlitConfig);
    if (ret)
    {
        DBG_ERR(58, "Fail!");
        return MI_ERR_SYS_FAILED;
    }
    g_stMiSysModRefDbgParam.g_dma_fill_conut++;
    return MI_SUCCESS;
}

MI_S32 MI_SYS_Dma_MemcpyPa(MI_PHY paDst, MI_PHY paSrc, MI_U32 u32Lenth)
{
    MI_S32        ret;
    MSYS_DMA_COPY stCopyConfig;

    if (!u32Lenth)
    {
        return MI_SUCCESS;
    }
    if (!paDst || !paSrc || !MI_SYS_Mma_IsDramRange(paDst, u32Lenth) || !MI_SYS_Mma_IsDramRange(paSrc, u32Lenth))
    {
        DBG_ERR(79, "illegal param paDst:%llx paSrc:%llx length:%x!\n", paDst, paSrc, u32Lenth);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }

    stCopyConfig.phyaddr_src = paSrc;
    stCopyConfig.phyaddr_dst = paDst;
    stCopyConfig.length      = u32Lenth;
    ret                      = msys_dma_copy(&stCopyConfig);
    if (ret)
    {
        DBG_ERR(105, "Fail!");
        return MI_ERR_SYS_FAILED;
    }
    return MI_SUCCESS;
}

MI_S32 MI_SYS_Dma_MemcpyPaEx(MI_PHY paDst, MI_PHY paSrc, MI_U32 u32Lenth, MI_SYS_MemcpyDirect_e eDirect)
{
    MI_S32        ret = -1;
    MSYS_DMA_COPY stCopyConfig;

    if (!u32Lenth)
    {
        return MI_SUCCESS;
    }
    if ((eDirect != E_MI_SYS_MEMCPY_PM_SRAM_TO_DRAM && eDirect != E_MI_SYS_MEMCPY_PM_PSRAM_TO_DRAM
         && !MI_SYS_Mma_IsDramRange(paSrc, u32Lenth))
        || (eDirect != E_MI_SYS_MEMCPY_DRAM_TO_PM_SRAM && eDirect != E_MI_SYS_MEMCPY_DRAM_TO_PM_PSRAM
            && !MI_SYS_Mma_IsDramRange(paDst, u32Lenth)))
    {
        DBG_ERR(118, "illegal param paDst:%llx paSrc:%llx length:%x!\n", paDst, paSrc, u32Lenth);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    stCopyConfig.phyaddr_src = paSrc;
    stCopyConfig.phyaddr_dst = paDst;
    stCopyConfig.length      = u32Lenth;
    DBG_INFO(124, "eDirect %d", eDirect);
    switch (eDirect)
    {
        case E_MI_SYS_MEMCPY_DRAM_TO_DRAM:
            ret = msys_dma_copy(&stCopyConfig);
            break;
        case E_MI_SYS_MEMCPY_PM_SRAM_TO_DRAM:
            ret = msys_dma_copy_from_pmimi(&stCopyConfig);
            break;
        case E_MI_SYS_MEMCPY_DRAM_TO_PM_SRAM:
            ret = msys_dma_copy_to_pmimi(&stCopyConfig);
            break;
        case E_MI_SYS_MEMCPY_DRAM_TO_PM_PSRAM:
            ret = msys_dma_copy_to_psram(&stCopyConfig);
            break;
        case E_MI_SYS_MEMCPY_PM_PSRAM_TO_DRAM:
            ret = msys_dma_copy_from_psram(&stCopyConfig);
            break;
        default:
            DBG_ERR(143, "bdma copy Fail!");
            break;
    }
    if (ret)
    {
        DBG_ERR(150, "bdma copy Fail!");
        return MI_ERR_SYS_FAILED;
    }
    return MI_SUCCESS;
}

MI_S32 MI_SYS_Dma_BufFillPa(MI_SYS_FrameData_t *pstBuf, MI_U32 u32Val, MI_SYS_WindowRect_t *pstRect)
{
    MI_U8              u8UsedBufCnt = 0;
    MI_U8              i;
    MI_S32             ret;
    MI_U16             u16WGap;
    MI_U16             u16HGap;
    MI_U16             u16WidthAlign;
    MI_U16             u16XposAlign;
    MI_U32             au32Val[3]                = {0};
    MI_U32             au32Y[3]                  = {0};
    MI_U32             u32DstWidthDataBytes[3]   = {0};
    MI_U32             u32DstWidthOffsetBytes[3] = {0};
    MI_U32             u32DstWriteHeight[3]      = {0};
    MSYS_DMA_FILL_BILT stFillBlitConfig;

    if (!pstBuf || !pstRect)
    {
        DBG_ERR(180, "illegal param pstBuf:%p pstRect:%p\n", pstBuf, pstRect);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    if (!pstBuf->u16Height || !pstBuf->u16Width || !pstRect->u16Height || !pstRect->u16Width
        || pstBuf->u16Width <= pstRect->u16X || pstBuf->u16Height <= pstRect->u16Y
        || pstBuf->u16Width < pstRect->u16Width || pstBuf->u16Height < pstRect->u16Height
        || pstRect->u16X + pstRect->u16Width > pstBuf->u16Width
        || pstRect->u16Y + pstRect->u16Height > pstBuf->u16Height)
    {
        DBG_ERR(190, "Illegal param:(%d, %d), (%d, %d, %d, %d).\n", pstBuf->u16Width, pstBuf->u16Height,
                pstRect->u16Width, pstRect->u16Height, pstRect->u16X, pstRect->u16Y);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }

    u16WGap  = pstBuf->u16Width - pstRect->u16X;
    u16HGap  = pstBuf->u16Height - pstRect->u16Y;
    au32Y[0] = au32Y[1] = au32Y[2] = pstRect->u16Y;

    switch ((MI_U32)pstBuf->ePixelFormat)
    {
        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422:
        {
            MI_U8 y = (u32Val >> 8) & 0xFF;
            MI_U8 u = (u32Val >> 16) & 0xFF;
            MI_U8 v = u32Val & 0xFF;

            u8UsedBufCnt              = 2;
            au32Val[0]                = MI_SYS_VAL_U8X4(y, y, y, y);
            au32Val[1]                = MI_SYS_VAL_U8X4(v, u, v, u);
            u32DstWidthDataBytes[0]   = min(pstRect->u16Width, u16WGap);
            u32DstWidthDataBytes[1]   = u32DstWidthDataBytes[0];
            u32DstWidthOffsetBytes[0] = pstRect->u16X;
            u32DstWidthOffsetBytes[1] = pstRect->u16X;
            u32DstWriteHeight[0]      = min(pstRect->u16Height, u16HGap);
            u32DstWriteHeight[1]      = u32DstWriteHeight[0];
        }
        break;
        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420:
        {
            MI_U8 y = (u32Val >> 8) & 0xFF;
            MI_U8 u = (u32Val >> 16) & 0xFF;
            MI_U8 v = u32Val & 0xFF;

            u8UsedBufCnt              = 2;
            au32Val[0]                = MI_SYS_VAL_U8X4(y, y, y, y);
            au32Val[1]                = MI_SYS_VAL_U8X4(v, u, v, u);
            au32Y[1]                  = pstRect->u16Y / 2;
            u32DstWidthDataBytes[0]   = min(pstRect->u16Width, u16WGap);
            u32DstWidthDataBytes[1]   = u32DstWidthDataBytes[0];
            u32DstWidthOffsetBytes[0] = pstRect->u16X;
            u32DstWidthOffsetBytes[1] = pstRect->u16X;
            u32DstWriteHeight[0]      = min(pstRect->u16Height, u16HGap);
            u32DstWriteHeight[1]      = u32DstWriteHeight[0] / 2;
        }
        break;
        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21:
        {
            MI_U8 y = (u32Val >> 8) & 0xFF;
            MI_U8 u = (u32Val >> 16) & 0xFF;
            MI_U8 v = u32Val & 0xFF;

            u8UsedBufCnt              = 2;
            au32Val[0]                = MI_SYS_VAL_U8X4(y, y, y, y);
            au32Val[1]                = MI_SYS_VAL_U8X4(u, v, u, v);
            au32Y[1]                  = pstRect->u16Y / 2;
            u32DstWidthDataBytes[0]   = min(pstRect->u16Width, u16WGap);
            u32DstWidthDataBytes[1]   = u32DstWidthDataBytes[0];
            u32DstWidthOffsetBytes[0] = pstRect->u16X;
            u32DstWidthOffsetBytes[1] = pstRect->u16X;
            u32DstWriteHeight[0]      = min(pstRect->u16Height, u16HGap);
            u32DstWriteHeight[1]      = u32DstWriteHeight[0] / 2;
        }
        break;
        case E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR:
        {
            MI_U8 y = (u32Val >> 8) & 0xFF;
            MI_U8 u = (u32Val >> 16) & 0xFF;
            MI_U8 v = u32Val & 0xFF;

            u8UsedBufCnt              = 3;
            au32Val[0]                = MI_SYS_VAL_U8X4(y, y, y, y);
            au32Val[1]                = MI_SYS_VAL_U8X4(u, u, u, u);
            au32Val[2]                = MI_SYS_VAL_U8X4(v, v, v, v);
            u32DstWidthDataBytes[0]   = min(pstRect->u16Width, u16WGap);
            u32DstWidthDataBytes[1]   = u32DstWidthDataBytes[0] / 2;
            u32DstWidthDataBytes[2]   = u32DstWidthDataBytes[0] / 2;
            u32DstWidthOffsetBytes[0] = pstRect->u16X;
            u32DstWidthOffsetBytes[1] = pstRect->u16X / 2;
            u32DstWidthOffsetBytes[2] = pstRect->u16X / 2;
            u32DstWriteHeight[0]      = min(pstRect->u16Height, u16HGap);
            u32DstWriteHeight[1]      = u32DstWriteHeight[0];
            u32DstWriteHeight[2]      = u32DstWriteHeight[0];
        }
        break;
        case E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR:
        {
            MI_U8 y = (u32Val >> 8) & 0xFF;
            MI_U8 u = (u32Val >> 16) & 0xFF;
            MI_U8 v = u32Val & 0xFF;

            u8UsedBufCnt              = 3;
            au32Val[0]                = MI_SYS_VAL_U8X4(y, y, y, y);
            au32Val[1]                = MI_SYS_VAL_U8X4(u, u, u, u);
            au32Val[2]                = MI_SYS_VAL_U8X4(v, v, v, v);
            au32Y[1]                  = pstRect->u16Y / 2;
            au32Y[2]                  = pstRect->u16Y / 2;
            u32DstWidthDataBytes[0]   = min(pstRect->u16Width, u16WGap);
            u32DstWidthDataBytes[1]   = u32DstWidthDataBytes[0] / 2;
            u32DstWidthDataBytes[2]   = u32DstWidthDataBytes[0] / 2;
            u32DstWidthOffsetBytes[0] = pstRect->u16X;
            u32DstWidthOffsetBytes[1] = pstRect->u16X / 2;
            u32DstWidthOffsetBytes[2] = pstRect->u16X / 2;
            u32DstWriteHeight[0]      = min(pstRect->u16Height, u16HGap);
            u32DstWriteHeight[1]      = u32DstWriteHeight[0] / 2;
            u32DstWriteHeight[2]      = u32DstWriteHeight[0] / 2;
        }
        break;
        CASE_BAYER(E_MI_SYS_DATA_PRECISION_8BPP):
        case E_MI_SYS_PIXEL_FRAME_I8:
            u8UsedBufCnt              = 1;
            au32Val[0]                = u32Val;
            u32DstWidthDataBytes[0]   = min(pstRect->u16Width, u16WGap);
            u32DstWidthOffsetBytes[0] = pstRect->u16X;
            u32DstWriteHeight[0]      = min(pstRect->u16Height, u16HGap);
            break;
        CASE_BAYER(E_MI_SYS_DATA_PRECISION_10BPP):
            if (pstBuf->eCompressMode == E_MI_SYS_COMPRESS_MODE_NONE)
            {
                MI_U8 u8BitNumber     = 10;
                MI_U8 u8AlignPixelNum = 4;

                u16WidthAlign             = MI_SYS_ALIGN_UP(pstBuf->u16Width, u8AlignPixelNum);
                u16XposAlign              = MI_SYS_ALIGN_DOWN(pstRect->u16X, u8AlignPixelNum);
                u16WGap                   = u16WidthAlign - u16XposAlign;
                u8UsedBufCnt              = 1;
                au32Val[0]                = u32Val;
                u32DstWidthDataBytes[0]   = MI_SYS_ALIGN_DOWN(min(pstRect->u16Width, u16WGap), u8AlignPixelNum) * u8BitNumber / 8;
                u32DstWidthOffsetBytes[0] = MI_SYS_ALIGN_UP(pstRect->u16X, u8AlignPixelNum) * u8BitNumber / 8;
                u32DstWriteHeight[0]      = min(pstRect->u16Height, u16HGap);
            }
            else if (pstBuf->eCompressMode == E_MI_SYS_COMPRESS_MODE_TO_8BIT)
            {
                u8UsedBufCnt              = 1;
                au32Val[0]                = u32Val;
                u32DstWidthDataBytes[0]   = min(pstRect->u16Width, u16WGap);
                u32DstWidthOffsetBytes[0] = pstRect->u16X;
                u32DstWriteHeight[0]      = min(pstRect->u16Height, u16HGap);
            }
            break;
        CASE_BAYER(E_MI_SYS_DATA_PRECISION_12BPP):
            if (pstBuf->eCompressMode == E_MI_SYS_COMPRESS_MODE_NONE)
            {
                MI_U8 u8BitNumber     = 12;
                MI_U8 u8AlignPixelNum = 2;

                u16WidthAlign             = MI_SYS_ALIGN_UP(pstBuf->u16Width, u8AlignPixelNum);
                u16XposAlign              = MI_SYS_ALIGN_DOWN(pstRect->u16X, u8AlignPixelNum);
                u16WGap                   = u16WidthAlign - u16XposAlign;
                u8UsedBufCnt              = 1;
                au32Val[0]                = u32Val;
                u32DstWidthDataBytes[0]   = MI_SYS_ALIGN_DOWN(min(pstRect->u16Width, u16WGap), u8AlignPixelNum) * u8BitNumber / 8;
                u32DstWidthOffsetBytes[0] = MI_SYS_ALIGN_UP(pstRect->u16X, u8AlignPixelNum) * u8BitNumber / 8;
                u32DstWriteHeight[0]      = min(pstRect->u16Height, u16HGap);
            }
            else if (pstBuf->eCompressMode == E_MI_SYS_COMPRESS_MODE_TO_8BIT)
            {
                u8UsedBufCnt              = 1;
                au32Val[0]                = u32Val;
                u32DstWidthDataBytes[0]   = min(pstRect->u16Width, u16WGap);
                u32DstWidthOffsetBytes[0] = pstRect->u16X;
                u32DstWriteHeight[0]      = min(pstRect->u16Height, u16HGap);
            }
            break;
        CASE_BAYER(E_MI_SYS_DATA_PRECISION_14BPP):
            if (pstBuf->eCompressMode == E_MI_SYS_COMPRESS_MODE_NONE)
            {
                MI_U8 u8BitNumber     = 14;
                MI_U8 u8AlignPixelNum = 4;

                u16WidthAlign             = MI_SYS_ALIGN_UP(pstBuf->u16Width, u8AlignPixelNum);
                u16XposAlign              = MI_SYS_ALIGN_DOWN(pstRect->u16X, u8AlignPixelNum);
                u16WGap                   = u16WidthAlign - u16XposAlign;
                u8UsedBufCnt              = 1;
                au32Val[0]                = u32Val;
                u32DstWidthDataBytes[0]   = MI_SYS_ALIGN_DOWN(min(pstRect->u16Width, u16WGap), u8AlignPixelNum) * u8BitNumber / 8;
                u32DstWidthOffsetBytes[0] = MI_SYS_ALIGN_UP(pstRect->u16X, u8AlignPixelNum) * u8BitNumber / 8;
                u32DstWriteHeight[0]      = min(pstRect->u16Height, u16HGap);
            }
            else if (pstBuf->eCompressMode == E_MI_SYS_COMPRESS_MODE_TO_8BIT)
            {
                u8UsedBufCnt              = 1;
                au32Val[0]                = u32Val;
                u32DstWidthDataBytes[0]   = min(pstRect->u16Width, u16WGap);
                u32DstWidthOffsetBytes[0] = pstRect->u16X;
                u32DstWriteHeight[0]      = min(pstRect->u16Height, u16HGap);
            }
            break;
        CASE_BAYER(E_MI_SYS_DATA_PRECISION_16BPP):
            if (pstBuf->eCompressMode == E_MI_SYS_COMPRESS_MODE_NONE)
            {
                u8UsedBufCnt              = 1;
                au32Val[0]                = u32Val;
                u32DstWidthDataBytes[0]   = min(pstRect->u16Width, u16WGap) * 2;
                u32DstWidthOffsetBytes[0] = pstRect->u16X * 2;
                u32DstWriteHeight[0]      = min(pstRect->u16Height, u16HGap);
            }
            else if (pstBuf->eCompressMode == E_MI_SYS_COMPRESS_MODE_TO_8BIT)
            {
                u8UsedBufCnt              = 1;
                au32Val[0]                = u32Val;
                u32DstWidthDataBytes[0]   = min(pstRect->u16Width, u16WGap);
                u32DstWidthOffsetBytes[0] = pstRect->u16X;
                u32DstWriteHeight[0]      = min(pstRect->u16Height, u16HGap);
            }
            break;
        case E_MI_SYS_PIXEL_FRAME_YUV422_YUYV:
        case E_MI_SYS_PIXEL_FRAME_YUV422_UYVY:
        case E_MI_SYS_PIXEL_FRAME_YUV422_YVYU:
        case E_MI_SYS_PIXEL_FRAME_YUV422_VYUY:
        case E_MI_SYS_PIXEL_FRAME_RGB565:
        case E_MI_SYS_PIXEL_FRAME_ARGB1555:
        case E_MI_SYS_PIXEL_FRAME_ARGB4444:
            u8UsedBufCnt              = 1;
            au32Val[0]                = u32Val;
            u32DstWidthDataBytes[0]   = min(pstRect->u16Width, u16WGap) * 2;
            u32DstWidthOffsetBytes[0] = pstRect->u16X * 2;
            u32DstWriteHeight[0]      = min(pstRect->u16Height, u16HGap);
            break;
        case E_MI_SYS_PIXEL_FRAME_RGB888:
        case E_MI_SYS_PIXEL_FRAME_BGR888:
            u8UsedBufCnt              = 1;
            au32Val[0]                = u32Val;
            u32DstWidthDataBytes[0]   = min(pstRect->u16Width, u16WGap) * 3;
            u32DstWidthOffsetBytes[0] = pstRect->u16X * 3;
            u32DstWriteHeight[0]      = min(pstRect->u16Height, u16HGap);
            break;
        case E_MI_SYS_PIXEL_FRAME_ARGB8888:
        case E_MI_SYS_PIXEL_FRAME_ABGR8888:
        case E_MI_SYS_PIXEL_FRAME_BGRA8888:
            u8UsedBufCnt              = 1;
            au32Val[0]                = u32Val;
            u32DstWidthDataBytes[0]   = min(pstRect->u16Width, u16WGap) * 4;
            u32DstWidthOffsetBytes[0] = pstRect->u16X * 4;
            u32DstWriteHeight[0]      = min(pstRect->u16Height, u16HGap);
            break;
        case E_MI_SYS_PIXEL_FRAME_I2:
            u16WidthAlign             = MI_SYS_ALIGN_UP(pstBuf->u16Width, 4);
            u16XposAlign              = MI_SYS_ALIGN_DOWN(pstRect->u16X, 4);
            u16WGap                   = u16WidthAlign - u16XposAlign;
            u8UsedBufCnt              = 1;
            au32Val[0]                = u32Val;
            u32DstWidthDataBytes[0]   = (min(pstRect->u16Width, u16WGap) + 3) / 4;
            u32DstWidthOffsetBytes[0] = pstRect->u16X / 4;
            u32DstWriteHeight[0]      = min(pstRect->u16Height, u16HGap);
            break;
        case E_MI_SYS_PIXEL_FRAME_I4:
            u16WidthAlign             = MI_SYS_ALIGN_UP(pstBuf->u16Width, 2);
            u16XposAlign              = MI_SYS_ALIGN_DOWN(pstRect->u16X, 2);
            u16WGap                   = u16WidthAlign - u16XposAlign;
            u8UsedBufCnt              = 1;
            au32Val[0]                = u32Val;
            u32DstWidthDataBytes[0]   = (min(pstRect->u16Width, u16WGap) + 1) / 2;
            u32DstWidthOffsetBytes[0] = pstRect->u16X / 2;
            u32DstWriteHeight[0]      = min(pstRect->u16Height, u16HGap);
            break;
        default:
            DBG_ERR(553, "Not support this format!\n");
            return MI_ERR_SYS_ILLEGAL_PARAM;
    }

    if (!u8UsedBufCnt)
    {
        DBG_ERR(553, "Not support compress mode %d!\n", pstBuf->eCompressMode);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    for (i = 0; i < u8UsedBufCnt; i++)
    {
        if (!pstBuf->phyAddr[i] || !pstBuf->u32Stride[i] || !u32DstWriteHeight[i]
            || !MI_SYS_Mma_IsDramRange(pstBuf->phyAddr[i], u32DstWidthOffsetBytes[i]
                                                               + (MI_U64)au32Y[i] * pstBuf->u32Stride[i]
                                                               + _MI_SYS_Dma_GetSpan(pstBuf->u32Stride[i], max(1U, u32DstWidthDataBytes[i]),
                                                                                     u32DstWriteHeight[i])))
        {
            DBG_ERR(561, "illegal param phyAddr[%d]:%llx u32Stride[%d]:%d u32DstWriteHeight[%d]:%d\n", i,
                    pstBuf->phyAddr[i], i, pstBuf->u32Stride[i], i, u32DstWriteHeight[i]);
            return MI_ERR_SYS_ILLEGAL_PARAM;
        }
    }

    CamOsMemset(&stFillBlitConfig, 0, sizeof(stFillBlitConfig));
    for (i = 0; i < u8UsedBufCnt; i++)
    {
        u32DstWidthDataBytes[i]       = max(1U, u32DstWidthDataBytes[i]);
        stFillBlitConfig.phyaddr      = pstBuf->phyAddr[i] + u32DstWidthOffsetBytes[i] + au32Y[i] * pstBuf->u32Stride[i];
        stFillBlitConfig.lineofst_dst = pstBuf->u32Stride[i];
        stFillBlitConfig.width_dst    = u32DstWidthDataBytes[i];
        stFillBlitConfig.length       = u32DstWidthDataBytes[i] * u32DstWriteHeight[i];
        stFillBlitConfig.pattern      = au32Val[i];
        DBG_INFO(577, "phyaddr:%llx length:%d lineoffset_dst:%d width_dst:%d pattern:%d\n", stFillBlitConfig.phyaddr,
                 stFillBlitConfig.length, stFillBlitConfig.lineofst_dst, stFillBlitConfig.width_dst,
                 stFillBlitConfig.pattern);
        ret = msys_dma_fill_lineoffset(&stFillBlitConfig);
        if (ret)
        {
            DBG_ERR(584, "Fail!");
            return MI_ERR_SYS_FAILED;
        }
    }
    return MI_SUCCESS;
}

int __min(int a, int b)
{
    return a < b ? a : b;
}

MI_S32 MI_SYS_Dma_BufBlitPa(MI_SYS_FrameData_t *pstDstBuf, MI_SYS_WindowRect_t *pstDstRect,
                            MI_SYS_FrameData_t *pstSrcBuf, MI_SYS_WindowRect_t *pstSrcRect)
{
    MSYS_DMA_BLIT stBlitConfig;
    MI_U8         u8UsedBufCnt = 0;
    MI_U8         i;
    MI_S32        ret;
    MI_U16        u16SrcWGap;
    MI_U16        u16SrcHGap;
    MI_U16        u16DstWGap;
    MI_U16        u16DstHGap;
    MI_U16        au16SrcY[3]               = {0};
    MI_U16        au16DstY[3]               = {0};
    MI_U32        u32DstWidthDataBytes[3]   = {0};
    MI_U32        u32DstWidthOffsetBytes[3] = {0};
    MI_U32        u32SrcWidthDataBytes[3]   = {0};
    MI_U32        u32SrcWidthOffsetBytes[3] = {0};
    MI_U32        u32WriteHeight[3];

    if (!pstDstBuf || !pstDstRect || !pstSrcBuf || !pstSrcRect)
    {
        DBG_ERR(617, "illegal param pstDstBuf:%p pstDstRect:%p  pstSrcBuf:%p pstSrcRect:%p\n", pstDstBuf, pstDstRect,
                pstSrcBuf, pstSrcRect);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    if (!pstDstBuf->u16Height || !pstDstBuf->u16Width || !pstDstRect->u16Height || !pstDstRect->u16Width
        || pstDstBuf->u16Width <= pstDstRect->u16X || pstDstBuf->u16Height <= pstDstRect->u16Y
        || pstDstBuf->u16Width < pstDstRect->u16Width || pstDstBuf->u16Height < pstDstRect->u16Height
        || pstDstRect->u16X + pstDstRect->u16Width > pstDstBuf->u16Width
        || pstDstRect->u16Y + pstDstRect->u16Height > pstDstBuf->u16Height)
    {
        DBG_ERR(627, "Illegal dst param:(%d, %d), (%d, %d, %d, %d).\n", pstDstBuf->u16Width, pstDstBuf->u16Height,
                pstDstRect->u16Width, pstDstRect->u16Height, pstDstRect->u16X, pstDstRect->u16Y);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    if (!pstSrcBuf->u16Height || !pstSrcBuf->u16Width || !pstSrcRect->u16Height || !pstSrcRect->u16Width
        || pstSrcBuf->u16Width <= pstSrcRect->u16X || pstSrcBuf->u16Height <= pstSrcRect->u16Y
        || pstSrcBuf->u16Width < pstSrcRect->u16Width || pstSrcBuf->u16Height < pstSrcRect->u16Height
        || pstSrcRect->u16X + pstSrcRect->u16Width > pstSrcBuf->u16Width
        || pstSrcRect->u16Y + pstSrcRect->u16Height > pstSrcBuf->u16Height)
    {
        DBG_ERR(638, "Illegal src param:(%d, %d), (%d, %d, %d, %d).\n", pstSrcBuf->u16Width, pstSrcBuf->u16Height,
                pstSrcRect->u16Width, pstSrcRect->u16Height, pstSrcRect->u16X, pstSrcRect->u16Y);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    if (pstDstRect->u16Width > pstSrcRect->u16Width || pstDstRect->u16Height > pstSrcRect->u16Height)
    {
        DBG_ERR(645, "Illegal param.\n");
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }

    u16SrcWGap  = pstSrcBuf->u16Width - pstSrcRect->u16X;
    u16SrcHGap  = pstSrcBuf->u16Height - pstSrcRect->u16Y;
    u16DstWGap  = pstDstBuf->u16Width - pstDstRect->u16X;
    u16DstHGap  = pstDstBuf->u16Height - pstDstRect->u16Y;
    au16SrcY[0] = au16SrcY[1] = au16SrcY[2] = pstSrcRect->u16Y;
    au16DstY[0] = au16DstY[1] = au16DstY[2] = pstDstRect->u16Y;
    u32WriteHeight[0] = u32WriteHeight[1] = u32WriteHeight[2] =
        min(min(pstDstRect->u16Height, u16DstHGap), min(pstSrcRect->u16Height, u16SrcHGap));

    switch ((MI_U32)pstDstBuf->ePixelFormat)
    {
        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422:
            u8UsedBufCnt              = 2;
            u32DstWidthDataBytes[0]   = min(pstDstRect->u16Width, u16DstWGap);
            u32DstWidthDataBytes[1]   = u32DstWidthDataBytes[0];
            u32DstWidthOffsetBytes[0] = pstDstRect->u16X;
            u32DstWidthOffsetBytes[1] = pstDstRect->u16X;
            u32SrcWidthDataBytes[0]   = min(pstSrcRect->u16Width, u16SrcWGap);
            u32SrcWidthDataBytes[1]   = u32SrcWidthDataBytes[0];
            u32SrcWidthOffsetBytes[0] = pstSrcRect->u16X;
            u32SrcWidthOffsetBytes[1] = pstSrcRect->u16X;
            break;
        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420:
        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21:
            u8UsedBufCnt              = 2;
            u32WriteHeight[1]         = u32WriteHeight[0] / 2;
            au16DstY[1]               = pstDstRect->u16Y / 2;
            au16SrcY[1]               = pstSrcRect->u16Y / 2;
            u32DstWidthDataBytes[0]   = min(pstDstRect->u16Width, u16DstWGap);
            u32DstWidthDataBytes[1]   = u32DstWidthDataBytes[0];
            u32DstWidthOffsetBytes[0] = pstDstRect->u16X;
            u32DstWidthOffsetBytes[1] = pstDstRect->u16X;
            u32SrcWidthDataBytes[0]   = min(pstSrcRect->u16Width, u16SrcWGap);
            u32SrcWidthDataBytes[1]   = u32SrcWidthDataBytes[0];
            u32SrcWidthOffsetBytes[0] = pstSrcRect->u16X;
            u32SrcWidthOffsetBytes[1] = pstSrcRect->u16X;
            break;
        case E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR:
            u8UsedBufCnt              = 3;
            u32DstWidthDataBytes[0]   = min(pstDstRect->u16Width, u16DstWGap);
            u32DstWidthDataBytes[1]   = u32DstWidthDataBytes[0] / 2;
            u32DstWidthDataBytes[2]   = u32DstWidthDataBytes[0] / 2;
            u32DstWidthOffsetBytes[0] = pstDstRect->u16X;
            u32DstWidthOffsetBytes[1] = pstDstRect->u16X / 2;
            u32DstWidthOffsetBytes[2] = pstDstRect->u16X / 2;
            u32SrcWidthDataBytes[0]   = min(pstSrcRect->u16Width, u16SrcWGap);
            u32SrcWidthDataBytes[1]   = u32SrcWidthDataBytes[0] / 2;
            u32SrcWidthDataBytes[2]   = u32SrcWidthDataBytes[0] / 2;
            u32SrcWidthOffsetBytes[0] = pstSrcRect->u16X;
            u32SrcWidthOffsetBytes[1] = pstSrcRect->u16X / 2;
            u32SrcWidthOffsetBytes[2] = pstSrcRect->u16X / 2;
            break;
        case E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR:
            u8UsedBufCnt              = 3;
            u32WriteHeight[1]         = u32WriteHeight[0] / 2;
            u32WriteHeight[2]         = u32WriteHeight[0] / 2;
            au16DstY[1]               = pstDstRect->u16Y / 2;
            au16DstY[2]               = pstDstRect->u16Y / 2;
            au16SrcY[1]               = pstSrcRect->u16Y / 2;
            au16SrcY[2]               = pstSrcRect->u16Y / 2;
            u32DstWidthDataBytes[0]   = min(pstDstRect->u16Width, u16DstWGap);
            u32DstWidthDataBytes[1]   = u32DstWidthDataBytes[0] / 2;
            u32DstWidthDataBytes[2]   = u32DstWidthDataBytes[0] / 2;
            u32DstWidthOffsetBytes[0] = pstDstRect->u16X;
            u32DstWidthOffsetBytes[1] = pstDstRect->u16X / 2;
            u32DstWidthOffsetBytes[2] = pstDstRect->u16X / 2;
            u32SrcWidthDataBytes[0]   = min(pstSrcRect->u16Width, u16SrcWGap);
            u32SrcWidthDataBytes[1]   = u32SrcWidthDataBytes[0] / 2;
            u32SrcWidthDataBytes[2]   = u32SrcWidthDataBytes[0] / 2;
            u32SrcWidthOffsetBytes[0] = pstSrcRect->u16X;
            u32SrcWidthOffsetBytes[1] = pstSrcRect->u16X / 2;
            u32SrcWidthOffsetBytes[2] = pstSrcRect->u16X / 2;
            break;
        CASE_BAYER(E_MI_SYS_DATA_PRECISION_8BPP):
        case E_MI_SYS_PIXEL_FRAME_I8:
            u8UsedBufCnt              = 1;
            u32DstWidthDataBytes[0]   = min(pstDstRect->u16Width, u16DstWGap);
            u32DstWidthOffsetBytes[0] = pstDstRect->u16X;
            u32SrcWidthDataBytes[0]   = min(pstSrcRect->u16Width, u16SrcWGap);
            u32SrcWidthOffsetBytes[0] = pstSrcRect->u16X;
            break;
        CASE_BAYER(E_MI_SYS_DATA_PRECISION_10BPP):
            if (pstSrcBuf->eCompressMode == E_MI_SYS_COMPRESS_MODE_NONE)
            {
                MI_U8 u8BitNumber     = 10;
                MI_U8 u8AlignPixelNum = 4;

                u8UsedBufCnt              = 1;
                u32DstWidthDataBytes[0]   = MI_SYS_ALIGN_DOWN(min(pstDstRect->u16Width, u16DstWGap), u8AlignPixelNum) * u8BitNumber / 8;
                u32DstWidthOffsetBytes[0] = MI_SYS_ALIGN_UP(pstDstRect->u16X, u8AlignPixelNum) * u8BitNumber / 8;
                u32SrcWidthDataBytes[0]   = MI_SYS_ALIGN_DOWN(min(pstSrcRect->u16Width, u16SrcWGap), u8AlignPixelNum) * u8BitNumber / 8;
                u32SrcWidthOffsetBytes[0] = MI_SYS_ALIGN_UP(pstSrcRect->u16X, u8AlignPixelNum) * u8BitNumber / 8;
            }
            else if (pstSrcBuf->eCompressMode == E_MI_SYS_COMPRESS_MODE_TO_8BIT)
            {
                u8UsedBufCnt              = 1;
                u32DstWidthDataBytes[0]   = min(pstDstRect->u16Width, u16DstWGap);
                u32DstWidthOffsetBytes[0] = pstDstRect->u16X;
                u32SrcWidthDataBytes[0]   = min(pstSrcRect->u16Width, u16SrcWGap);
                u32SrcWidthOffsetBytes[0] = pstSrcRect->u16X;
            }
            break;
        CASE_BAYER(E_MI_SYS_DATA_PRECISION_12BPP):
            if (pstSrcBuf->eCompressMode == E_MI_SYS_COMPRESS_MODE_NONE)
            {
                MI_U8 u8BitNumber     = 12;
                MI_U8 u8AlignPixelNum = 2;

                u8UsedBufCnt              = 1;
                u32DstWidthDataBytes[0]   = MI_SYS_ALIGN_DOWN(min(pstDstRect->u16Width, u16DstWGap), u8AlignPixelNum) * u8BitNumber / 8;
                u32DstWidthOffsetBytes[0] = MI_SYS_ALIGN_UP(pstDstRect->u16X, u8AlignPixelNum) * u8BitNumber / 8;
                u32SrcWidthDataBytes[0]   = MI_SYS_ALIGN_DOWN(min(pstSrcRect->u16Width, u16SrcWGap), u8AlignPixelNum) * u8BitNumber / 8;
                u32SrcWidthOffsetBytes[0] = MI_SYS_ALIGN_UP(pstSrcRect->u16X, u8AlignPixelNum) * u8BitNumber / 8;
            }
            else if (pstSrcBuf->eCompressMode == E_MI_SYS_COMPRESS_MODE_TO_8BIT)
            {
                u8UsedBufCnt              = 1;
                u32DstWidthDataBytes[0]   = min(pstDstRect->u16Width, u16DstWGap);
                u32DstWidthOffsetBytes[0] = pstDstRect->u16X;
                u32SrcWidthDataBytes[0]   = min(pstSrcRect->u16Width, u16SrcWGap);
                u32SrcWidthOffsetBytes[0] = pstSrcRect->u16X;
            }
            break;
        CASE_BAYER(E_MI_SYS_DATA_PRECISION_14BPP):
            if (pstSrcBuf->eCompressMode == E_MI_SYS_COMPRESS_MODE_NONE)
            {
                MI_U8 u8BitNumber     = 14;
                MI_U8 u8AlignPixelNum = 4;

                u8UsedBufCnt              = 1;
                u32DstWidthDataBytes[0]   = MI_SYS_ALIGN_DOWN(min(pstDstRect->u16Width, u16DstWGap), u8AlignPixelNum) * u8BitNumber / 8;
                u32DstWidthOffsetBytes[0] = MI_SYS_ALIGN_UP(pstDstRect->u16X, u8AlignPixelNum) * u8BitNumber / 8;
                u32SrcWidthDataBytes[0]   = MI_SYS_ALIGN_DOWN(min(pstSrcRect->u16Width, u16SrcWGap), u8AlignPixelNum) * u8BitNumber / 8;
                u32SrcWidthOffsetBytes[0] = MI_SYS_ALIGN_UP(pstSrcRect->u16X, u8AlignPixelNum) * u8BitNumber / 8;
            }
            else if (pstSrcBuf->eCompressMode == E_MI_SYS_COMPRESS_MODE_TO_8BIT)
            {
                u8UsedBufCnt              = 1;
                u32DstWidthDataBytes[0]   = min(pstDstRect->u16Width, u16DstWGap);
                u32DstWidthOffsetBytes[0] = pstDstRect->u16X;
                u32SrcWidthDataBytes[0]   = min(pstSrcRect->u16Width, u16SrcWGap);
                u32SrcWidthOffsetBytes[0] = pstSrcRect->u16X;
            }
            break;
        CASE_BAYER(E_MI_SYS_DATA_PRECISION_16BPP):
            if (pstSrcBuf->eCompressMode == E_MI_SYS_COMPRESS_MODE_NONE)
            {
                u8UsedBufCnt              = 1;
                u32DstWidthDataBytes[0]   = min(pstDstRect->u16Width, u16DstWGap) * 2;
                u32DstWidthOffsetBytes[0] = pstDstRect->u16X * 2;
                u32SrcWidthDataBytes[0]   = min(pstSrcRect->u16Width, u16SrcWGap) * 2;
                u32SrcWidthOffsetBytes[0] = pstSrcRect->u16X * 2;
            }
            else if (pstSrcBuf->eCompressMode == E_MI_SYS_COMPRESS_MODE_TO_8BIT)
            {
                u8UsedBufCnt              = 1;
                u32DstWidthDataBytes[0]   = min(pstDstRect->u16Width, u16DstWGap);
                u32DstWidthOffsetBytes[0] = pstDstRect->u16X;
                u32SrcWidthDataBytes[0]   = min(pstSrcRect->u16Width, u16SrcWGap);
                u32SrcWidthOffsetBytes[0] = pstSrcRect->u16X;
            }
            break;
        case E_MI_SYS_PIXEL_FRAME_YUV422_YUYV:
        case E_MI_SYS_PIXEL_FRAME_YUV422_UYVY:
        case E_MI_SYS_PIXEL_FRAME_YUV422_YVYU:
        case E_MI_SYS_PIXEL_FRAME_YUV422_VYUY:
        case E_MI_SYS_PIXEL_FRAME_RGB565:
        case E_MI_SYS_PIXEL_FRAME_ARGB1555:
        case E_MI_SYS_PIXEL_FRAME_ARGB4444:
            u8UsedBufCnt              = 1;
            u32DstWidthDataBytes[0]   = min(pstDstRect->u16Width, u16DstWGap) * 2;
            u32DstWidthOffsetBytes[0] = pstDstRect->u16X * 2;
            u32SrcWidthDataBytes[0]   = min(pstSrcRect->u16Width, u16SrcWGap) * 2;
            u32SrcWidthOffsetBytes[0] = pstSrcRect->u16X * 2;
            break;
        case E_MI_SYS_PIXEL_FRAME_RGB888:
        case E_MI_SYS_PIXEL_FRAME_BGR888:
            u8UsedBufCnt              = 1;
            u32DstWidthDataBytes[0]   = min(pstDstRect->u16Width, u16DstWGap) * 3;
            u32DstWidthOffsetBytes[0] = pstDstRect->u16X * 3;
            u32SrcWidthDataBytes[0]   = min(pstSrcRect->u16Width, u16SrcWGap) * 3;
            u32SrcWidthOffsetBytes[0] = pstSrcRect->u16X * 3;
            break;
        case E_MI_SYS_PIXEL_FRAME_ARGB8888:
        case E_MI_SYS_PIXEL_FRAME_ABGR8888:
        case E_MI_SYS_PIXEL_FRAME_BGRA8888:
            u8UsedBufCnt              = 1;
            u32DstWidthDataBytes[0]   = min(pstDstRect->u16Width, u16DstWGap) * 4;
            u32DstWidthOffsetBytes[0] = pstDstRect->u16X * 4;
            u32SrcWidthDataBytes[0]   = min(pstSrcRect->u16Width, u16SrcWGap) * 4;
            u32SrcWidthOffsetBytes[0] = pstSrcRect->u16X * 4;
            break;
        case E_MI_SYS_PIXEL_FRAME_I2:
            u8UsedBufCnt              = 1;
            u32DstWidthDataBytes[0]   = (min(pstDstRect->u16Width, u16DstWGap) + 3) / 4;
            u32DstWidthOffsetBytes[0] = pstDstRect->u16X / 4;
            u32SrcWidthDataBytes[0]   = (min(pstSrcRect->u16Width, u16SrcWGap) + 3) / 4;
            u32SrcWidthOffsetBytes[0] = pstSrcRect->u16X / 4;
            break;
        case E_MI_SYS_PIXEL_FRAME_I4:
            u8UsedBufCnt              = 1;
            u32DstWidthDataBytes[0]   = (min(pstDstRect->u16Width, u16DstWGap) + 1) / 2;
            u32DstWidthOffsetBytes[0] = pstDstRect->u16X / 2;
            u32SrcWidthDataBytes[0]   = (min(pstSrcRect->u16Width, u16SrcWGap) + 1) / 2;
            u32SrcWidthOffsetBytes[0] = pstSrcRect->u16X / 2;
            break;
        case E_MI_SYS_PIXEL_FRAME_RGB888_PLANAR:
            u8UsedBufCnt              = 3;
            u32DstWidthDataBytes[0]   = __min(pstDstRect->u16Width, u16DstWGap);
            u32DstWidthOffsetBytes[0] = pstDstRect->u16X;
            u32DstWidthDataBytes[1]   = __min(pstDstRect->u16Width, u16DstWGap);
            u32DstWidthOffsetBytes[1] = pstDstRect->u16X;
            u32DstWidthDataBytes[2]   = __min(pstDstRect->u16Width, u16DstWGap);
            u32DstWidthOffsetBytes[2] = pstDstRect->u16X;
            u32SrcWidthDataBytes[0]   = __min(pstSrcRect->u16Width, u16SrcWGap);
            u32SrcWidthOffsetBytes[0] = pstSrcRect->u16X;
            u32SrcWidthDataBytes[1]   = __min(pstSrcRect->u16Width, u16SrcWGap);
            u32SrcWidthOffsetBytes[1] = pstSrcRect->u16X;
            u32SrcWidthDataBytes[2]   = __min(pstSrcRect->u16Width, u16SrcWGap);
            u32SrcWidthOffsetBytes[2] = pstSrcRect->u16X;
            break;
        default:
            DBG_ERR(965, "Not support this format!\n");
            return MI_ERR_SYS_ILLEGAL_PARAM;
    }

    if (!u8UsedBufCnt)
    {
        DBG_ERR(965, "Not support compress mode %d!\n", pstSrcBuf->eCompressMode);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    for (i = 0; i < u8UsedBufCnt; i++)
    {
        if (!pstDstBuf->phyAddr[i] || !pstDstBuf->u32Stride[i] || !pstSrcBuf->phyAddr[i] || !pstSrcBuf->u32Stride[i]
            || !u32WriteHeight[i]
            || !MI_SYS_Mma_IsDramRange(pstDstBuf->phyAddr[i], u32DstWidthOffsetBytes[i]
                                                                  + (MI_U64)au16DstY[i] * pstDstBuf->u32Stride[i]
                                                                  + _MI_SYS_Dma_GetSpan(pstDstBuf->u32Stride[i], u32DstWidthDataBytes[i],
                                                                                        u32WriteHeight[i]))
            || !MI_SYS_Mma_IsDramRange(pstSrcBuf->phyAddr[i], u32SrcWidthOffsetBytes[i]
                                                                  + (MI_U64)au16SrcY[i] * pstSrcBuf->u32Stride[i]
                                                                  + _MI_SYS_Dma_GetSpan(pstSrcBuf->u32Stride[i], u32DstWidthDataBytes[i],
                                                                                        u32WriteHeight[i])))
        {
            DBG_ERR(973,
                    "illegal param dst phyAddr[%d]:%llx u32Stride[%d]:%d src phyAddr[%d]:%llx u32Stride[%d]:%d "
                    "u32WriteHeight[%d]:%d\n",
                    i, pstDstBuf->phyAddr[i], i, pstDstBuf->u32Stride[i], i, pstSrcBuf->phyAddr[i], i,
                    pstSrcBuf->u32Stride[i], i, u32WriteHeight[i]);
            return MI_ERR_SYS_ILLEGAL_PARAM;
        }
    }

    CamOsMemset(&stBlitConfig, 0, sizeof(stBlitConfig));
    for (i = 0; i < u8UsedBufCnt; i++)
    {
        stBlitConfig.phyaddr_src =
            pstSrcBuf->phyAddr[i] + u32SrcWidthOffsetBytes[i] + au16SrcY[i] * pstSrcBuf->u32Stride[i];
        stBlitConfig.phyaddr_dst =
            pstDstBuf->phyAddr[i] + u32DstWidthOffsetBytes[i] + au16DstY[i] * pstDstBuf->u32Stride[i];
        stBlitConfig.lineofst_src = pstSrcBuf->u32Stride[i];
        stBlitConfig.lineofst_dst = pstDstBuf->u32Stride[i];
        stBlitConfig.width_src    = min(u32SrcWidthDataBytes[i], u32DstWidthDataBytes[i]);
        stBlitConfig.width_dst    = stBlitConfig.width_src;
        if (!stBlitConfig.width_src)
        {
            continue;
        }
        stBlitConfig.length       = u32WriteHeight[i] * stBlitConfig.width_src;
        DBG_INFO(992, "Src bytes %d src offset %d dst bytes %d dst offset %d\n", u32SrcWidthDataBytes[i],
                 u32SrcWidthOffsetBytes[i], u32DstWidthDataBytes[i], u32DstWidthOffsetBytes[i]);
        DBG_INFO(994,
                 "phy src %llx phy dst %llx lineoffset_src %d lineoffsetdst %d wid_src %d wid_dst %d size %d\n",
                 stBlitConfig.phyaddr_src, stBlitConfig.phyaddr_dst, stBlitConfig.lineofst_src,
                 stBlitConfig.lineofst_dst, stBlitConfig.width_src, stBlitConfig.width_dst, stBlitConfig.length);
        ret = msys_dma_copy_lineoffset(&stBlitConfig);
        if (ret)
        {
            DBG_ERR(1002, "Fail!");
            return MI_ERR_SYS_FAILED;
        }
    }
    return MI_SUCCESS;
}
