#include "cam_os_wrapper.h"
#include "drv_miu.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_scl_datatype.h"
#include "mi_common_internal.h"
#include "mi_print.h"
#include "mhal_cmdq.h"
#include "mi_sys_internal.h"
#include "mi_scl_impl_datatype.h"
#include "hal_scl_chip.h"
#include "hal_scl_irq.h"
#include "hal_scl_platform.h"
#include "hal_scl_utility.h"
#include "scl_macros.h"

#define CHIP_IS_YUYV(eFmt)                                                                                  \
    ((eFmt) == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV || (eFmt) == E_MI_SYS_PIXEL_FRAME_RGB565                    \
     || (eFmt) == E_MI_SYS_PIXEL_FRAME_YUV422_UYVY || (eFmt) == E_MI_SYS_PIXEL_FRAME_YUV422_YVYU            \
     || (eFmt) == E_MI_SYS_PIXEL_FRAME_YUV422_VYUY)

#define CHIP_IS_ARGB(eFmt)                                                                                  \
    ((eFmt) == E_MI_SYS_PIXEL_FRAME_ARGB8888 || (eFmt) == E_MI_SYS_PIXEL_FRAME_ABGR8888                     \
     || (eFmt) == E_MI_SYS_PIXEL_FRAME_BGRA8888)

#define CHIP_IS_PLANAR(eFmt) \
    ((eFmt) == E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR || (eFmt) == E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR)

#define CHIP_IS_420(eFmt)                                                                                   \
    ((eFmt) == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420 || (eFmt) == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21 \
     || (eFmt) == E_MI_SYS_PIXEL_FRAME_YUV_TILE_420 || (eFmt) == E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR         \
     || (eFmt) == E_MI_SYS_PIXEL_FRAME_GRAY8)

#define CHIP_W_ALIGN(eFmt)                              \
    (((eFmt) == E_MI_SYS_PIXEL_FRAME_YUV_TILE_420) ? 16 \
     : CHIP_IS_PLANAR(eFmt)                        ? 32 \
     : CHIP_IS_YUYV(eFmt)                          ? 8  \
     : CHIP_IS_ARGB(eFmt)                          ? 4  \
                                                   : 16)

#define CHIP_H_ALIGN(eFmt) (CHIP_IS_420(eFmt) ? 2 : 1)

#define CHIP_RDMA_LB(eFmt, eInMode) \
    (CHIP_IS_420(eFmt) ? (((eInMode) == E_HAL_SCL_COMMON_INMODE_RDMA) ? 3840 : 0) : 100000)

#define CHIP_WDMA_LB(eFmt, enPortId) (CHIP_IS_420(eFmt) ? (((enPortId) == E_MHAL_SCL_OUTPUT_PORT2) ? 1280 : 3840) : 100000)

#define CHIP_DBG_LV_BLOCK  0x40
#define CHIP_BLOCK_MAX_H   30000
#define CHIP_DDA_UNIT      4096
#define CHIP_HVSP_RATIO_1X 0x100000

#define CHIP_ALIGN_UP(x, a)   (((x) + (a)-1) / (a) * (a))
#define CHIP_ALIGN_DOWN(x, a) ((x) / (a) * (a))
#define CHIP_MIN(a, b)        (((a) > (b)) ? (b) : (a))

#define BLK_DBG(line, fmt, args...) MI_SCL_DBG(line, pstChnDbgInfo->u32Dbglev, CHIP_DBG_LV_BLOCK, fmt, ##args)

static void _HAL_SCL_CHIP_Get128BitsDiv(MI_SYS_PixelFormat_e enFmt, MI_U8 u8PlaneId, MI_U16 *pu16DivW, MI_U16 *pu16DivH)
{
    switch (enFmt)
    {
        case E_MI_SYS_PIXEL_FRAME_YUV422_YUYV:
        case E_MI_SYS_PIXEL_FRAME_YUV422_UYVY:
        case E_MI_SYS_PIXEL_FRAME_YUV422_YVYU:
        case E_MI_SYS_PIXEL_FRAME_YUV422_VYUY:
        case E_MI_SYS_PIXEL_FRAME_RGB565:
            *pu16DivW = (u8PlaneId == 0) ? 8 : 0;
            *pu16DivH = (u8PlaneId == 0) ? 1 : 0;
            break;
        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422:
            *pu16DivW = (u8PlaneId == 0) ? 16 : (u8PlaneId == 1) ? 16 : (u8PlaneId == 2) ? 16 : (u8PlaneId == 3) ? 16 : 0;
            *pu16DivH = (u8PlaneId == 0) ? 1 : (u8PlaneId == 1) ? 1 : (u8PlaneId == 2) ? 1 : (u8PlaneId == 3) ? 1 : 0;
            break;
        case E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR:
            *pu16DivW = (u8PlaneId == 0) ? 16 : (u8PlaneId == 1) ? 32 : (u8PlaneId == 2) ? 32 : 0;
            *pu16DivH = (u8PlaneId == 0) ? 1 : (u8PlaneId == 1) ? 1 : (u8PlaneId == 2) ? 1 : 0;
            break;
        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420:
        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21:
        case E_MI_SYS_PIXEL_FRAME_YUV_TILE_420:
        case E_MI_SYS_PIXEL_FRAME_GRAY8:
            *pu16DivW = (u8PlaneId == 0) ? 16 : (u8PlaneId == 1) ? 16 : (u8PlaneId == 2) ? 16 : (u8PlaneId == 3) ? 16 : 0;
            *pu16DivH = (u8PlaneId == 0) ? 1 : (u8PlaneId == 1) ? 2 : (u8PlaneId == 2) ? 1 : (u8PlaneId == 3) ? 2 : 0;
            break;
        case E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR:
            *pu16DivW = (u8PlaneId == 0) ? 16 : (u8PlaneId == 1) ? 32 : (u8PlaneId == 2) ? 32 : 0;
            *pu16DivH = (u8PlaneId == 0) ? 1 : (u8PlaneId == 1) ? 2 : (u8PlaneId == 2) ? 2 : 0;
            break;
        case E_MI_SYS_PIXEL_FRAME_ARGB8888:
        case E_MI_SYS_PIXEL_FRAME_ABGR8888:
        case E_MI_SYS_PIXEL_FRAME_BGRA8888:
            *pu16DivW = (u8PlaneId == 0) ? 4 : 0;
            *pu16DivH = (u8PlaneId == 0) ? 1 : 0;
            break;
        default:
            *pu16DivW = 0;
            *pu16DivH = 0;
            break;
    }
}

void HAL_SCL_CHIP_GetPlaneAlign(MI_SYS_PixelFormat_e enFormat, MI_U16 *pau16AddrAlign)
{
    CamOsMemset(pau16AddrAlign, 0, sizeof(MI_U16));
    if (CHIP_IS_YUYV(enFormat) || CHIP_IS_ARGB(enFormat))
    {
        pau16AddrAlign[0] = 1;
        pau16AddrAlign[1] = 0;
        pau16AddrAlign[2] = 0;
    }
    else if (CHIP_IS_PLANAR(enFormat))
    {
        pau16AddrAlign[0] = 2;
        pau16AddrAlign[1] = 1;
        pau16AddrAlign[2] = 1;
    }
    else
    {
        pau16AddrAlign[0] = 1;
        pau16AddrAlign[1] = 1;
        pau16AddrAlign[2] = 0;
    }
}

void HAL_SCL_CHIP_GetDdaVBlockBaseCfg(MHalSclDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstCtx, MI_U16 u16Linebuf)
{
    MHalSclDdaHvspConfig_t *pstSize = &pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg;
    MI_SCL_IMPL_BlockCfg_t *pstVBlockCfg = &pstCtx->astVBlockCfg[enPortId];
    MI_U16 u16BlockIdx = 0;
    MI_U16 u16RdmaAlignNum = 0, u16WdmaAlignNum = 0;
    MI_U32 u32RdmaStartOffset = 0, u32RdmaEndOffset = 0, u32Wdmaoffset = 0;
    MI_U32 u32RdmaStartOffsetAlign = 0, u32RdmaEndOffsetAlign = 0;
    MI_U16 u16BlockNum = 0, u16BlockNumPre = 0;
    MI_U16 u16OutputBlockLastHeight = 0;
    MI_U16 u16Factor = 0;
    MI_U16 u16Plane = 0, au16InAddrAlign[3] = {0}, au16OutAddrAlign[3] = {0};
    MI_U16 u16OutputBlockHeightEst = 0, u16OutputBlockHeightEstAlign = 0;
    MI_U16 u16OutputBlockHeight = 0, u16OutputBlockHeightAlign = 0;
    MI_U16 u16RdmaWidthAlignNum = 0, u16WdmaWidthAlignNum = 0;
    MI_SCL_IMPL_ChnDbgInfo_t *pstChnDbgInfo = &pstCtx->stChnDbgInfo;

    if (enPortId > E_MHAL_SCL_OUTPUT_PORT2)
    {
        return;
    }
    u16RdmaAlignNum = CHIP_H_ALIGN(pstCtx->astHalPipeRes[E_MHAL_SCL_INPUT_PORT].stAttr.eFormat);
    u16WdmaAlignNum = CHIP_H_ALIGN(pstCtx->astHalPipeRes[enPortId].stAttr.eFormat);
    u16RdmaWidthAlignNum = CHIP_W_ALIGN(pstCtx->astHalPipeRes[E_MHAL_SCL_INPUT_PORT].stAttr.eFormat);
    u16WdmaWidthAlignNum = CHIP_W_ALIGN(pstCtx->astHalPipeRes[enPortId].stAttr.eFormat);
    u16Factor = ((MI_U64)pstSize->u16DdaOutH * CHIP_DDA_UNIT + pstSize->u16DdaInH - 1) / pstSize->u16DdaInH;
    u16OutputBlockHeightEst = CHIP_BLOCK_MAX_H;
    u16OutputBlockHeightEstAlign = u16OutputBlockHeightEst;
    u16BlockNumPre = pstSize->u16DdaOutH / u16OutputBlockHeightEstAlign;
    if (pstSize->u16DdaOutH % u16OutputBlockHeightEstAlign)
    {
        u16BlockNumPre++;
    }
    u16OutputBlockHeight = pstSize->u16DdaOutH / u16BlockNumPre;
    if (CHIP_IS_420(pstCtx->astHalPipeRes[E_MHAL_SCL_INPUT_PORT].stAttr.eFormat))
    {
        u16OutputBlockHeightAlign = CHIP_ALIGN_UP(u16OutputBlockHeight, 2);
    }
    else
    {
        u16OutputBlockHeightAlign = u16OutputBlockHeight;
    }
    u16BlockNum = u16BlockNumPre - 1;
    u16OutputBlockLastHeight = pstSize->u16DdaOutH - u16OutputBlockHeightAlign * u16BlockNum;
    CamOsMemset(pstVBlockCfg, 0, sizeof(MI_SCL_IMPL_BlockCfg_t));
    pstVBlockCfg->u32BlockNum = u16BlockNumPre;
    BLK_DBG(223, "u16DdaInH [%d],u16DdaOutH [%d],u16RdmaAlignNum [%d], u16WdmaAlignNum [%d],u16Factor [%d]\n",
            pstSize->u16DdaInH, pstSize->u16DdaOutH, u16RdmaWidthAlignNum, u16WdmaWidthAlignNum, u16Factor);
    BLK_DBG(226, "u16OutputBlockBaseHeight [%d],u16OutputBlockBaseAlign [%d]\n", u16OutputBlockHeight, u16OutputBlockHeightAlign);
    BLK_DBG(228, "u16BlockNumPre [%d],u16OutputBlockLastHeight [%d],u16BlockNum [%d]\n", u16BlockNumPre,
            u16OutputBlockLastHeight, u16BlockNum);
    for (u16BlockIdx = 0; u16BlockIdx < pstVBlockCfg->u32BlockNum; u16BlockIdx++)
    {
        pstVBlockCfg->astBlkInfo[u16BlockIdx].u16DdaIniFactorVe =
            ALIGN_UP_DIV(u32Wdmaoffset * CHIP_DDA_UNIT, u16Factor) - u32Wdmaoffset * CHIP_DDA_UNIT;
        pstVBlockCfg->astBlkInfo[u16BlockIdx].u16WdmaHeight = u16OutputBlockHeightAlign;
        if (u16BlockIdx + 1 == pstVBlockCfg->u32BlockNum && u16OutputBlockLastHeight)
        {
            pstVBlockCfg->astBlkInfo[u16BlockIdx].u16WdmaHeight = u16OutputBlockLastHeight;
        }
        u32RdmaStartOffset = u32Wdmaoffset * CHIP_DDA_UNIT / u16Factor + pstCtx->astHalPipeRes[enPortId].stAttr.stPreCrop.u16Y;
        if (CHIP_IS_420(pstCtx->astHalPipeRes[E_MHAL_SCL_INPUT_PORT].stAttr.eFormat))
        {
            u32RdmaStartOffset = CHIP_ALIGN_DOWN(u32RdmaStartOffset, 2);
        }
        u32RdmaStartOffsetAlign = u32RdmaStartOffset;
        u32RdmaEndOffset = pstCtx->astHalPipeRes[enPortId].stAttr.stPreCrop.u16Y
                           + ((u32Wdmaoffset + pstVBlockCfg->astBlkInfo[u16BlockIdx].u16WdmaHeight) * CHIP_DDA_UNIT + u16Factor - 1) / u16Factor - 1;
        if (CHIP_IS_420(pstCtx->astHalPipeRes[E_MHAL_SCL_INPUT_PORT].stAttr.eFormat))
        {
            u32RdmaEndOffsetAlign = CHIP_ALIGN_UP(u32RdmaEndOffset + 1, 2) - 1;
        }
        else
        {
            u32RdmaEndOffsetAlign = u32RdmaEndOffset;
        }
        pstVBlockCfg->astBlkInfo[u16BlockIdx].u16RdmaHeight = u32RdmaEndOffsetAlign - u32RdmaStartOffsetAlign + 1;
        pstVBlockCfg->astBlkInfo[u16BlockIdx].u16DdaInHeight = pstVBlockCfg->astBlkInfo[u16BlockIdx].u16RdmaHeight;
        pstVBlockCfg->astBlkInfo[u16BlockIdx].u16DdaOutHeight = pstVBlockCfg->astBlkInfo[u16BlockIdx].u16WdmaHeight;
        pstVBlockCfg->astBlkInfo[u16BlockIdx].stPortCrop.u16Y = u32RdmaStartOffset - u32RdmaStartOffsetAlign;
        pstVBlockCfg->astBlkInfo[u16BlockIdx].stPortCrop.u16Height = u32RdmaEndOffset - u32RdmaStartOffset + 1;
        pstVBlockCfg->astBlkInfo[u16BlockIdx].stPortCrop.u16X = pstCtx->astHalPipeRes[enPortId].stAttr.stPreCrop.u16X;
        pstVBlockCfg->astBlkInfo[u16BlockIdx].stPortCrop.u16Width = pstCtx->astHalPipeRes[enPortId].stAttr.stPreCrop.u16Width;
        BLK_DBG(283, "block[%d],u32BlockHeight [%d],u32Wdmaoffset [%d],u32RdmaStartOffset [%d],u32RdmaStartOffsetAlign [%d],u32RdmaEndOffset [%d],u32RdmaEndOffsetAlign[%d]\n",
                u16BlockIdx, pstVBlockCfg->astBlkInfo[u16BlockIdx].u16DdaOutHeight, u32Wdmaoffset, u32RdmaStartOffset,
                u32RdmaStartOffsetAlign, u32RdmaEndOffset, u32RdmaEndOffsetAlign);
        HAL_SCL_CHIP_GetPlaneAlign(pstCtx->astHalPipeRes[E_MHAL_SCL_INPUT_PORT].stAttr.eFormat, au16InAddrAlign);
        HAL_SCL_CHIP_GetPlaneAlign(pstCtx->astHalPipeRes[enPortId].stAttr.eFormat, au16OutAddrAlign);
        for (u16Plane = 0; u16Plane < 3; u16Plane++)
        {
            if (au16InAddrAlign[u16Plane])
            {
                pstVBlockCfg->astBlkInfo[u16BlockIdx].u32RdmaStartAddrOffset[u16Plane] =
                    u32RdmaStartOffsetAlign * (pstCtx->pstSclOutBuffConfig->stCfg[E_MHAL_SCL_INPUT_PORT].stBufferInfo.u32Stride[u16Plane] / 16);
                if (CHIP_IS_420(pstCtx->astHalPipeRes[E_MHAL_SCL_INPUT_PORT].stAttr.eFormat) && (u16Plane == 1 || u16Plane == 2))
                {
                    pstVBlockCfg->astBlkInfo[u16BlockIdx].u32RdmaStartAddrOffset[u16Plane] /= 2;
                }
            }
            else
            {
                pstVBlockCfg->astBlkInfo[u16BlockIdx].u32RdmaStartAddrOffset[u16Plane] = 0;
            }
            if (au16OutAddrAlign[u16Plane])
            {
                pstVBlockCfg->astBlkInfo[u16BlockIdx].u32WdmaStartAddrOffset[u16Plane] =
                    u32Wdmaoffset * (pstCtx->pstSclOutBuffConfig->stCfg[enPortId].stBufferInfo.u32Stride[u16Plane] / 16);
                if (CHIP_IS_420(pstCtx->astHalPipeRes[enPortId].stAttr.eFormat) && (u16Plane == 1 || u16Plane == 2))
                {
                    pstVBlockCfg->astBlkInfo[u16BlockIdx].u32WdmaStartAddrOffset[u16Plane] /= 2;
                }
            }
            else
            {
                pstVBlockCfg->astBlkInfo[u16BlockIdx].u32WdmaStartAddrOffset[u16Plane] = 0;
            }
        }
        pstVBlockCfg->astBlkInfo[u16BlockIdx].u16HvspInHeight = pstVBlockCfg->astBlkInfo[u16BlockIdx].u16WdmaHeight;
        pstVBlockCfg->astBlkInfo[u16BlockIdx].u16HvspOutHeight = pstVBlockCfg->astBlkInfo[u16BlockIdx].u16WdmaHeight;
        u32Wdmaoffset += pstVBlockCfg->astBlkInfo[u16BlockIdx].u16WdmaHeight;
        BLK_DBG(334, "block %u cropH(%u, %u), u16RdmaHeight %u, u16WdmaHeight %u u16DdaIniFactorVe %u, \nu16DdaInHeight %u, u16DdaOutHeight %u\n",
                u16BlockIdx, pstVBlockCfg->astBlkInfo[u16BlockIdx].stPortCrop.u16Y, pstVBlockCfg->astBlkInfo[u16BlockIdx].stPortCrop.u16Height,
                pstVBlockCfg->astBlkInfo[u16BlockIdx].u16RdmaHeight, pstVBlockCfg->astBlkInfo[u16BlockIdx].u16WdmaHeight,
                pstVBlockCfg->astBlkInfo[u16BlockIdx].u16DdaIniFactorVe, pstVBlockCfg->astBlkInfo[u16BlockIdx].u16DdaInHeight,
                pstVBlockCfg->astBlkInfo[u16BlockIdx].u16DdaOutHeight);
        BLK_DBG(345, "==============V block[%d]==============\n", u16BlockIdx);
        BLK_DBG(346, "OBKWN(WDMA_WIDTH) [%d]\n", pstVBlockCfg->astBlkInfo[u16BlockIdx].u16WdmaHeight);
        BLK_DBG(348, "IBKWi_str [%d]\n", u32RdmaStartOffset);
        BLK_DBG(349, "IBKWi_str_align [%d]\n", u32RdmaStartOffsetAlign);
        BLK_DBG(350, "^pi [%d]\n", pstVBlockCfg->astBlkInfo[u16BlockIdx].u16DdaIniFactorVe);
        BLK_DBG(352, "IBKWi_end [%d]\n", u32RdmaEndOffset);
        BLK_DBG(353, "IBKWi_end_align [%d]\n", u32RdmaEndOffsetAlign);
        BLK_DBG(354, "RDNA_WIDTH [%d]\n", pstVBlockCfg->astBlkInfo[u16BlockIdx].u16RdmaHeight);
        BLK_DBG(356, "crop_str [%d]\n", pstVBlockCfg->astBlkInfo[u16BlockIdx].stPortCrop.u16Y);
        BLK_DBG(358, "crop_end [%d]\n", pstVBlockCfg->astBlkInfo[u16BlockIdx].stPortCrop.u16Height);
        BLK_DBG(360, "RDMA start address(%u, %u, %u)\n", pstVBlockCfg->astBlkInfo[u16BlockIdx].u32RdmaStartAddrOffset[0],
                pstVBlockCfg->astBlkInfo[u16BlockIdx].u32RdmaStartAddrOffset[1], pstVBlockCfg->astBlkInfo[u16BlockIdx].u32RdmaStartAddrOffset[2]);
        BLK_DBG(364, "WDMA start address(%u, %u, %u)\n", pstVBlockCfg->astBlkInfo[u16BlockIdx].u32WdmaStartAddrOffset[0],
                pstVBlockCfg->astBlkInfo[u16BlockIdx].u32WdmaStartAddrOffset[1], pstVBlockCfg->astBlkInfo[u16BlockIdx].u32WdmaStartAddrOffset[2]);
        BLK_DBG(368, "==============V block[%d] end==============\n", u16BlockIdx);
    }
}

void HAL_SCL_CHIP_GetDdaHBlockBaseCfg(MHalSclDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstCtx, MI_U16 u16Linebuf)
{
    MHalSclDdaHvspConfig_t *pstSize = &pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg;
    MI_SCL_IMPL_BlockCfg_t *pstBlockCfg = &pstCtx->astBlockCfg[enPortId];
    MI_U16 u16BlockIdx = 0;
    MI_BOOL bCombineLastBlk = FALSE;
    MI_U16 u16RdmaAlignNum = 0, u16WdmaAlignNum = 0;
    MI_U16 u16OutputBlockBaseWidth = 0, u16OutputBlockBaseAlign = 0;
    MI_U16 u16Rdma2DdaWidth = 0;
    MI_U32 u32RdmaStartOffset = 0, u32RdmaEndOffset = 0, u32Wdmaoffset = 0;
    MI_U32 u32RdmaStartOffsetAlign = 0, u32RdmaEndOffsetAlign = 0;
    MI_U16 u16BlockNum = 0, u16BlockNumPre = 0;
    MI_U16 u16RdmaLBActive = 0;
    MI_U16 u16OutputBlockLastWidth = 0;
    MI_U16 u16Factor = 0;
    MI_U16 u16Plane = 0, au16InAddrAlign[3] = {0}, au16OutAddrAlign[3] = {0};
    MI_SCL_IMPL_ChnDbgInfo_t *pstChnDbgInfo = &pstCtx->stChnDbgInfo;

    if (enPortId > E_MHAL_SCL_OUTPUT_PORT2)
    {
        return;
    }
    u16RdmaAlignNum = CHIP_W_ALIGN(pstCtx->astHalPipeRes[E_MHAL_SCL_INPUT_PORT].stAttr.eFormat);
    u16WdmaAlignNum = CHIP_W_ALIGN(pstCtx->astHalPipeRes[enPortId].stAttr.eFormat);
    u16Factor = ((MI_U64)pstSize->u16DdaOutW * CHIP_DDA_UNIT + pstSize->u16DdaInW - 1) / pstSize->u16DdaInW;
    if (CHIP_IS_420(pstCtx->astHalPipeRes[E_MHAL_SCL_INPUT_PORT].stAttr.eFormat))
    {
        u16RdmaLBActive = CHIP_RDMA_LB(pstCtx->astHalPipeRes[E_MHAL_SCL_INPUT_PORT].stAttr.eFormat, pstCtx->stHalTopRes.eHalInMode) - 2 * u16RdmaAlignNum;
        u16Rdma2DdaWidth = u16RdmaLBActive * u16Factor / CHIP_DDA_UNIT;
        u16OutputBlockBaseWidth = CHIP_MIN(u16Rdma2DdaWidth, u16Linebuf);
    }
    else
    {
        u16OutputBlockBaseWidth = u16Linebuf;
    }
    u16OutputBlockBaseWidth = CHIP_MIN(u16OutputBlockBaseWidth, CHIP_WDMA_LB(pstCtx->astHalPipeRes[enPortId].stAttr.eFormat, enPortId));
    u16OutputBlockBaseAlign = (u16OutputBlockBaseWidth >= u16OutputBlockBaseWidth / (u16WdmaAlignNum * 8) * (u16WdmaAlignNum * 8))
                                  ? CHIP_ALIGN_DOWN(u16OutputBlockBaseWidth, u16WdmaAlignNum * 8)
                                  : CHIP_ALIGN_DOWN(u16OutputBlockBaseWidth, u16WdmaAlignNum * 4);
    u16BlockNumPre = pstSize->u16DdaOutW / u16OutputBlockBaseAlign;
    u16OutputBlockLastWidth = pstSize->u16DdaOutW % u16OutputBlockBaseAlign;
    if (u16OutputBlockLastWidth == 0)
    {
        u16BlockNum = u16BlockNumPre;
    }
    else if (u16OutputBlockBaseAlign + u16OutputBlockLastWidth <= u16OutputBlockBaseWidth)
    {
        u16BlockNum = u16BlockNumPre;
        bCombineLastBlk = TRUE;
    }
    else
    {
        u16BlockNum = u16BlockNumPre + 1;
    }
    pstBlockCfg->u32BlockNum = u16BlockNum;
    BLK_DBG(443, "rdma_lb [%d],wdma_lb [%d], u16RdmaLBActive [%d],u16Linebuf [%d]\n",
            CHIP_RDMA_LB(pstCtx->astHalPipeRes[E_MHAL_SCL_INPUT_PORT].stAttr.eFormat, pstCtx->stHalTopRes.eHalInMode),
            CHIP_WDMA_LB(pstCtx->astHalPipeRes[enPortId].stAttr.eFormat, enPortId), u16RdmaLBActive, u16Linebuf);
    BLK_DBG(449, "u16DdaInW [%d],u16DdaOutW [%d],u16RdmaAlignNum [%d], u16WdmaAlignNum [%d],u16Factor [%d]\n",
            pstSize->u16DdaInW, pstSize->u16DdaOutW, u16RdmaAlignNum, u16WdmaAlignNum, u16Factor);
    BLK_DBG(452, "u16Rdma2DdaWidth [%d],u16OutputBlockBaseWidth [%d],u16OutputBlockBaseAlign [%d]\n", u16Rdma2DdaWidth,
            u16OutputBlockBaseWidth, u16OutputBlockBaseAlign);
    BLK_DBG(455, "u16BlockNumPre [%d],u16OutputBlockLastWidth [%d],u16BlockNum [%d],bCombineLastBlk [%d]\n", u16BlockNumPre,
            u16OutputBlockLastWidth, u16BlockNum, bCombineLastBlk);
    for (u16BlockIdx = 0; u16BlockIdx < u16BlockNum; u16BlockIdx++)
    {
        pstBlockCfg->astBlkInfo[u16BlockIdx].u16DdaIniFactorHo =
            ALIGN_UP_DIV(u32Wdmaoffset * CHIP_DDA_UNIT, u16Factor) - u32Wdmaoffset * CHIP_DDA_UNIT;
        pstBlockCfg->astBlkInfo[u16BlockIdx].u16WdmaWidth = u16OutputBlockBaseAlign;
        if (u16BlockIdx + 1 == u16BlockNum)
        {
            if (bCombineLastBlk)
            {
                pstBlockCfg->astBlkInfo[u16BlockIdx].u16WdmaWidth = u16OutputBlockBaseAlign + u16OutputBlockLastWidth;
            }
            else if (u16OutputBlockLastWidth)
            {
                pstBlockCfg->astBlkInfo[u16BlockIdx].u16WdmaWidth = u16OutputBlockLastWidth;
            }
        }
        u32RdmaStartOffset = pstCtx->astHalPipeRes[enPortId].stAttr.stPreCrop.u16X + u32Wdmaoffset * CHIP_DDA_UNIT / u16Factor;
        u32RdmaStartOffsetAlign = CHIP_ALIGN_DOWN(u32RdmaStartOffset, u16RdmaAlignNum);
        u32RdmaEndOffset = pstCtx->astHalPipeRes[enPortId].stAttr.stPreCrop.u16X
                           + ((u32Wdmaoffset + pstBlockCfg->astBlkInfo[u16BlockIdx].u16WdmaWidth) * CHIP_DDA_UNIT + u16Factor - 1) / u16Factor - 1;
        u32RdmaEndOffsetAlign = CHIP_ALIGN_UP(u32RdmaEndOffset + 1, 2) - 1;
        pstBlockCfg->astBlkInfo[u16BlockIdx].u16RdmaWidth = u32RdmaEndOffsetAlign - u32RdmaStartOffsetAlign + 1;
        pstBlockCfg->astBlkInfo[u16BlockIdx].u16DdaInWidth = pstBlockCfg->astBlkInfo[u16BlockIdx].u16RdmaWidth;
        pstBlockCfg->astBlkInfo[u16BlockIdx].u16DdaOutWidth = pstBlockCfg->astBlkInfo[u16BlockIdx].u16WdmaWidth;
        pstBlockCfg->astBlkInfo[u16BlockIdx].stPortCrop.u16X = u32RdmaStartOffset - u32RdmaStartOffsetAlign;
        pstBlockCfg->astBlkInfo[u16BlockIdx].stPortCrop.u16Width = u32RdmaEndOffset - u32RdmaStartOffsetAlign;
        pstBlockCfg->astBlkInfo[u16BlockIdx].stPortCrop.u16Y = pstCtx->astHalPipeRes[enPortId].stAttr.stPreCrop.u16Y;
        pstBlockCfg->astBlkInfo[u16BlockIdx].stPortCrop.u16Height = pstCtx->astHalPipeRes[enPortId].stAttr.stPreCrop.u16Height;
        BLK_DBG(500, "block[%d],u32Blockwidth [%d],u32Wdmaoffset [%d],u32RdmaStartOffset [%d],u32RdmaStartOffsetAlign [%d],u32RdmaEndOffset [%d],u32RdmaEndOffsetAlign[%d]\n",
                u16BlockIdx, pstBlockCfg->astBlkInfo[u16BlockIdx].u16DdaOutWidth, u32Wdmaoffset, u32RdmaStartOffset,
                u32RdmaStartOffsetAlign, u32RdmaEndOffset, u32RdmaEndOffsetAlign);
        HAL_SCL_CHIP_GetPlaneAlign(pstCtx->astHalPipeRes[E_MHAL_SCL_INPUT_PORT].stAttr.eFormat, au16InAddrAlign);
        HAL_SCL_CHIP_GetPlaneAlign(pstCtx->astHalPipeRes[enPortId].stAttr.eFormat, au16OutAddrAlign);
        for (u16Plane = 0; u16Plane < 3; u16Plane++)
        {
            pstBlockCfg->astBlkInfo[u16BlockIdx].u32RdmaStartAddrOffset[u16Plane] =
                au16InAddrAlign[u16Plane] ? u32RdmaStartOffsetAlign / (u16RdmaAlignNum / au16InAddrAlign[u16Plane]) : 0;
            pstBlockCfg->astBlkInfo[u16BlockIdx].u32WdmaStartAddrOffset[u16Plane] =
                au16OutAddrAlign[u16Plane] ? u32Wdmaoffset / (u16WdmaAlignNum / au16OutAddrAlign[u16Plane]) : 0;
        }
        pstBlockCfg->astBlkInfo[u16BlockIdx].u16HvspInWidth = pstBlockCfg->astBlkInfo[u16BlockIdx].u16WdmaWidth;
        pstBlockCfg->astBlkInfo[u16BlockIdx].u16HvspOutWidth = pstBlockCfg->astBlkInfo[u16BlockIdx].u16WdmaWidth;
        u32Wdmaoffset += pstBlockCfg->astBlkInfo[u16BlockIdx].u16WdmaWidth;
        BLK_DBG(537, "block %u cropH(%u, %u), u16RdmaWidth %u, u16WdmaWidth %u u16DdaIniFactor %u, \nu16DdaInWidth %u, u16DdaOutWidth %u\n",
                u16BlockIdx, pstBlockCfg->astBlkInfo[u16BlockIdx].stPortCrop.u16X, pstBlockCfg->astBlkInfo[u16BlockIdx].stPortCrop.u16Width,
                pstBlockCfg->astBlkInfo[u16BlockIdx].u16RdmaWidth, pstBlockCfg->astBlkInfo[u16BlockIdx].u16WdmaWidth,
                pstBlockCfg->astBlkInfo[u16BlockIdx].u16DdaIniFactorHo, pstBlockCfg->astBlkInfo[u16BlockIdx].u16DdaInWidth,
                pstBlockCfg->astBlkInfo[u16BlockIdx].u16DdaOutWidth);
        BLK_DBG(546, "==============H block[%d]==============\n", u16BlockIdx);
        BLK_DBG(547, "OBKWN(WDMA_WIDTH) [%d]\n", pstBlockCfg->astBlkInfo[u16BlockIdx].u16WdmaWidth);
        BLK_DBG(549, "IBKWi_str [%d]\n", u32RdmaStartOffset);
        BLK_DBG(550, "IBKWi_str_align [%d]\n", u32RdmaStartOffsetAlign);
        BLK_DBG(551, "^pi [%d]\n", pstBlockCfg->astBlkInfo[u16BlockIdx].u16DdaIniFactorHo);
        BLK_DBG(553, "IBKWi_end [%d]\n", u32RdmaEndOffset);
        BLK_DBG(554, "IBKWi_end_align [%d]\n", u32RdmaEndOffsetAlign);
        BLK_DBG(555, "RDNA_WIDTH [%d]\n", pstBlockCfg->astBlkInfo[u16BlockIdx].u16RdmaWidth);
        BLK_DBG(557, "crop_str [%d]\n", pstBlockCfg->astBlkInfo[u16BlockIdx].stPortCrop.u16X);
        BLK_DBG(559, "crop_end [%d]\n", pstBlockCfg->astBlkInfo[u16BlockIdx].stPortCrop.u16Width);
        BLK_DBG(561, "RDMA start address(%u, %u, %u)\n", pstBlockCfg->astBlkInfo[u16BlockIdx].u32RdmaStartAddrOffset[0],
                pstBlockCfg->astBlkInfo[u16BlockIdx].u32RdmaStartAddrOffset[1], pstBlockCfg->astBlkInfo[u16BlockIdx].u32RdmaStartAddrOffset[2]);
        BLK_DBG(565, "WDMA start address(%u, %u, %u)\n", pstBlockCfg->astBlkInfo[u16BlockIdx].u32WdmaStartAddrOffset[0],
                pstBlockCfg->astBlkInfo[u16BlockIdx].u32WdmaStartAddrOffset[1], pstBlockCfg->astBlkInfo[u16BlockIdx].u32WdmaStartAddrOffset[2]);
        BLK_DBG(569, "==============H block[%d] end==============\n", u16BlockIdx);
    }
}

void HAL_SCL_CHIP_GetHspBlockBaseCfg(MHalSclDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstCtx)
{
    MHalSclDdaHvspConfig_t *pstSize = &pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg;
    MI_SCL_IMPL_BlockCfg_t *pstBlockCfg = &pstCtx->astBlockCfg[enPortId];
    MI_U16 u16BlockIdx = 0;
    MI_BOOL bCombineLastBlk = FALSE;
    MI_U16 u16RdmaAlignNum = 0, u16WdmaAlignNum = 0;
    MI_U16 u16OutputBlockBaseWidth = 0, u16OutputBlockBaseAlign = 0;
    MI_U32 u32RdmaStartOffset = 0, u32RdmaEndOffset = 0;
    MI_S64 s32RdmaStartOffsetPre = 0, u32RdmaEndOffsetPre = 0, s32InitFactorPre = 0;
    MI_U32 u32RdmaStartOffsetAlign = 0, u32RdmaEndOffsetAlign = 0;
    MI_U16 u16BlockNum = 0, u16BlockNumPre = 0;
    MI_U16 u16RdmaLBActive = 0;
    MI_U16 u16HvspLBActive = 0;
    MI_U16 u16OutputBlockLastWidth = 0;
    MI_U32 u32Factor = 0, s32Wdmaoffset = 0;
    MI_U16 u16Plane = 0, au16InAddrAlign[3] = {0}, au16OutAddrAlign[3] = {0};
    MI_U16 u16InW = 0;
    MI_SCL_IMPL_ChnDbgInfo_t *pstChnDbgInfo = &pstCtx->stChnDbgInfo;

    if (enPortId > E_MHAL_SCL_OUTPUT_PORT2)
    {
        return;
    }
    u16InW = pstCtx->astHalPipeRes[enPortId].stAttr.bCropEn ? pstCtx->astHalPipeRes[enPortId].stAttr.stPreCrop.u16Width
                                                            : pstCtx->astHalPipeRes[E_MHAL_SCL_INPUT_PORT].stAttr.stSize.u16Width;
    u16RdmaAlignNum = CHIP_W_ALIGN(pstCtx->astHalPipeRes[E_MHAL_SCL_INPUT_PORT].stAttr.eFormat);
    u16WdmaAlignNum = CHIP_W_ALIGN(pstCtx->astHalPipeRes[enPortId].stAttr.eFormat);
    u32Factor = CamOsMathDivU64((MI_U64)(pstSize->u16DdaOutW - 1) * CHIP_HVSP_RATIO_1X, pstCtx->astHalPipeRes[enPortId].stAttr.stSize.u16Width - 1, NULL);
    if (pstSize->bLineBufMd)
    {
        u16HvspLBActive = ((enPortId == E_MHAL_SCL_OUTPUT_PORT2) ? 1280 : 3840) - 6;
    }
    else
    {
        u16HvspLBActive = ((enPortId == E_MHAL_SCL_OUTPUT_PORT2) ? 640 : 1920) - 6;
    }
    if (CHIP_IS_420(pstCtx->astHalPipeRes[E_MHAL_SCL_INPUT_PORT].stAttr.eFormat))
    {
        u16RdmaLBActive = CHIP_RDMA_LB(pstCtx->astHalPipeRes[E_MHAL_SCL_INPUT_PORT].stAttr.eFormat, pstCtx->stHalTopRes.eHalInMode) - 2 * u16RdmaAlignNum;
        u16HvspLBActive = CHIP_MIN(u16HvspLBActive, u16RdmaLBActive);
    }
    u16OutputBlockBaseWidth = (MI_U32)(u16HvspLBActive - 1) * CHIP_HVSP_RATIO_1X / u32Factor + 1;
    u16OutputBlockBaseWidth = CHIP_MIN(u16OutputBlockBaseWidth, CHIP_WDMA_LB(pstCtx->astHalPipeRes[enPortId].stAttr.eFormat, enPortId));
    u16OutputBlockBaseAlign = (u16OutputBlockBaseWidth >= u16OutputBlockBaseWidth / (u16WdmaAlignNum * 8) * (u16WdmaAlignNum * 8))
                                  ? CHIP_ALIGN_DOWN(u16OutputBlockBaseWidth, u16WdmaAlignNum * 8)
                                  : CHIP_ALIGN_DOWN(u16OutputBlockBaseWidth, u16WdmaAlignNum * 4);
    u16BlockNumPre = pstCtx->astHalPipeRes[enPortId].stAttr.stSize.u16Width / u16OutputBlockBaseAlign;
    u16OutputBlockLastWidth = pstCtx->astHalPipeRes[enPortId].stAttr.stSize.u16Width % u16OutputBlockBaseAlign;
    if (u16OutputBlockLastWidth == 0)
    {
        u16BlockNum = u16BlockNumPre;
    }
    else if (u16OutputBlockBaseAlign + u16OutputBlockLastWidth <= u16OutputBlockBaseWidth)
    {
        u16BlockNum = u16BlockNumPre;
        bCombineLastBlk = TRUE;
    }
    else
    {
        u16BlockNum = u16BlockNumPre + 1;
    }
    pstBlockCfg->u32BlockNum = u16BlockNum;
    BLK_DBG(670, "rdma_lb [%d],wdma_lb [%d], u16RdmaLBActive [%d]\n",
            CHIP_RDMA_LB(pstCtx->astHalPipeRes[E_MHAL_SCL_INPUT_PORT].stAttr.eFormat, pstCtx->stHalTopRes.eHalInMode),
            CHIP_WDMA_LB(pstCtx->astHalPipeRes[enPortId].stAttr.eFormat, enPortId), u16RdmaLBActive);
    BLK_DBG(676, "u16InW [%d],u16OutW [%d],u16RdmaAlignNum [%d], u16WdmaAlignNum [%d],u32Factor [%d]\n", u16InW,
            pstCtx->astHalPipeRes[enPortId].stAttr.stSize.u16Width, u16RdmaAlignNum, u16WdmaAlignNum, u32Factor);
    BLK_DBG(679, "u16HvspLBActive [%d],u16OutputBlockBaseWidth [%d],u16OutputBlockBaseAlign [%d]\n", u16HvspLBActive,
            u16OutputBlockBaseWidth, u16OutputBlockBaseAlign);
    BLK_DBG(682, "u16BlockNumPre [%d],u16OutputBlockLastWidth [%d],u16BlockNum [%d],bCombineLastBlk [%d]\n", u16BlockNumPre,
            u16OutputBlockLastWidth, u16BlockNum, bCombineLastBlk);
    for (u16BlockIdx = 0; u16BlockIdx < u16BlockNum; u16BlockIdx++)
    {
        pstBlockCfg->astBlkInfo[u16BlockIdx].u16WdmaWidth = u16OutputBlockBaseAlign;
        if (u16BlockIdx + 1 == u16BlockNum)
        {
            if (bCombineLastBlk)
            {
                pstBlockCfg->astBlkInfo[u16BlockIdx].u16WdmaWidth = u16OutputBlockBaseAlign + u16OutputBlockLastWidth;
            }
            else if (u16OutputBlockLastWidth)
            {
                pstBlockCfg->astBlkInfo[u16BlockIdx].u16WdmaWidth = u16OutputBlockLastWidth;
            }
        }
        if (pstSize->bLineBufMd)
        {
            s32RdmaStartOffsetPre = (MI_U64)(pstCtx->astHalPipeRes[enPortId].stAttr.stPreCrop.u16X + 1 + s32Wdmaoffset * u32Factor / CHIP_HVSP_RATIO_1X) - 1;
        }
        else
        {
            s32RdmaStartOffsetPre = pstCtx->astHalPipeRes[enPortId].stAttr.stPreCrop.u16X + (MI_U64)s32Wdmaoffset * u32Factor / CHIP_HVSP_RATIO_1X - 1;
        }
        s32RdmaStartOffsetPre = (s32RdmaStartOffsetPre > 0) ? s32RdmaStartOffsetPre : 0;
        u32RdmaStartOffset = (s32RdmaStartOffsetPre & 1) ? s32RdmaStartOffsetPre - 1 : s32RdmaStartOffsetPre;
        u32RdmaStartOffsetAlign = CHIP_ALIGN_DOWN(u32RdmaStartOffset, u16RdmaAlignNum);
        pstBlockCfg->astBlkInfo[u16BlockIdx].stPortCrop.u16X = u32RdmaStartOffset - u32RdmaStartOffsetAlign;
        s32InitFactorPre = (MI_U64)s32Wdmaoffset * u32Factor
                           - ((MI_S64)((MI_U32)s32RdmaStartOffsetPre & 1) - pstCtx->astHalPipeRes[enPortId].stAttr.stPreCrop.u16X + u32RdmaStartOffset) * CHIP_HVSP_RATIO_1X;
        pstBlockCfg->astBlkInfo[u16BlockIdx].u32HvspIniFactorHo = (s32InitFactorPre < 0) ? 0 : s32InitFactorPre;
        u32RdmaEndOffsetPre = (((MI_U64)u32Factor * (s32Wdmaoffset + pstBlockCfg->astBlkInfo[u16BlockIdx].u16WdmaWidth - 1) + s32InitFactorPre) >> 20)
                              + pstCtx->astHalPipeRes[enPortId].stAttr.stPreCrop.u16X + 2;
        BLK_DBG(742, "u32RdmaEndOffsetPre [%d] u32Factor[%d,%d,%d,%d] BLOCKEND [%d,%d,%d] \n", u32RdmaEndOffsetPre,
                pstCtx->astHalPipeRes[enPortId].stAttr.stPreCrop.u16X, s32Wdmaoffset, u32Factor, s32InitFactorPre,
                s32Wdmaoffset + pstBlockCfg->astBlkInfo[u16BlockIdx].u16WdmaWidth - 1,
                s32InitFactorPre + u32Factor * (s32Wdmaoffset + pstBlockCfg->astBlkInfo[u16BlockIdx].u16WdmaWidth - 1),
                ((MI_U64)u32Factor * (s32Wdmaoffset + pstBlockCfg->astBlkInfo[u16BlockIdx].u16WdmaWidth - 1) + s32InitFactorPre) >> 20);
        u32RdmaEndOffsetPre = CHIP_MIN(u32RdmaEndOffsetPre, pstCtx->astHalPipeRes[enPortId].stAttr.stPreCrop.u16X + u16InW - 1);
        u32RdmaEndOffset = (u32RdmaEndOffsetPre & 1) ? u32RdmaEndOffsetPre : u32RdmaEndOffsetPre + 1;
        u32RdmaEndOffset = CHIP_MIN(u32RdmaEndOffset, pstCtx->astHalPipeRes[enPortId].stAttr.stPreCrop.u16X + u16InW - 1);
        if (!(u32RdmaEndOffset & 1))
        {
            u32RdmaEndOffset = u32RdmaEndOffset + 1;
        }
        u32RdmaEndOffsetAlign = CHIP_ALIGN_UP(u32RdmaEndOffset, 2) - 1;
        pstBlockCfg->astBlkInfo[u16BlockIdx].u16RdmaWidth = u32RdmaEndOffsetAlign - u32RdmaStartOffsetAlign + 1;
        pstBlockCfg->astBlkInfo[u16BlockIdx].stPortCrop.u16Width = u32RdmaEndOffset - u32RdmaStartOffsetAlign;
        pstBlockCfg->astBlkInfo[u16BlockIdx].stPortCrop.u16Y = pstCtx->astHalPipeRes[enPortId].stAttr.stPreCrop.u16Y;
        pstBlockCfg->astBlkInfo[u16BlockIdx].stPortCrop.u16Height = pstCtx->astHalPipeRes[enPortId].stAttr.stPreCrop.u16Height;
        pstBlockCfg->astBlkInfo[u16BlockIdx].u16HvspInWidth = pstBlockCfg->astBlkInfo[u16BlockIdx].u16RdmaWidth;
        pstBlockCfg->astBlkInfo[u16BlockIdx].u16HvspOutWidth = pstBlockCfg->astBlkInfo[u16BlockIdx].u16WdmaWidth;
        pstBlockCfg->astBlkInfo[u16BlockIdx].u16DdaInWidth = pstBlockCfg->astBlkInfo[u16BlockIdx].u16RdmaWidth;
        pstBlockCfg->astBlkInfo[u16BlockIdx].u16DdaOutWidth = pstBlockCfg->astBlkInfo[u16BlockIdx].u16RdmaWidth;
        pstBlockCfg->astBlkInfo[u16BlockIdx].u16DdaIniFactorHo = 0;
        BLK_DBG(792, "block[%d],u32Blockwidth [%d],u32Wdmaoffset [%d],s32RdmaStartOffsetPre [%d],u32RdmaStartOffset [%d],u32RdmaStartOffsetAlign [%d],u32RdmaEndOffset [%d],u32RdmaEndOffsetAlign[%d]\n",
                u16BlockIdx, pstBlockCfg->astBlkInfo[u16BlockIdx].u16WdmaWidth, s32Wdmaoffset, s32RdmaStartOffsetPre,
                u32RdmaStartOffset, u32RdmaStartOffsetAlign, u32RdmaEndOffset, u32RdmaEndOffsetAlign);
        HAL_SCL_CHIP_GetPlaneAlign(pstCtx->astHalPipeRes[E_MHAL_SCL_INPUT_PORT].stAttr.eFormat, au16InAddrAlign);
        HAL_SCL_CHIP_GetPlaneAlign(pstCtx->astHalPipeRes[enPortId].stAttr.eFormat, au16OutAddrAlign);
        for (u16Plane = 0; u16Plane < 3; u16Plane++)
        {
            pstBlockCfg->astBlkInfo[u16BlockIdx].u32RdmaStartAddrOffset[u16Plane] =
                au16InAddrAlign[u16Plane] ? u32RdmaStartOffsetAlign / (u16RdmaAlignNum / au16InAddrAlign[u16Plane]) : 0;
            pstBlockCfg->astBlkInfo[u16BlockIdx].u32WdmaStartAddrOffset[u16Plane] =
                au16OutAddrAlign[u16Plane] ? s32Wdmaoffset / (u16WdmaAlignNum / au16OutAddrAlign[u16Plane]) : 0;
        }
        s32Wdmaoffset += pstBlockCfg->astBlkInfo[u16BlockIdx].u16WdmaWidth;
        BLK_DBG(826, "==============H block[%d]==============\n", u16BlockIdx);
        BLK_DBG(827, "OBKWN(WDMA_WIDTH) [%d]\n", pstBlockCfg->astBlkInfo[u16BlockIdx].u16WdmaWidth);
        BLK_DBG(829, "IBKWi_str_pre [%d]\n", s32RdmaStartOffsetPre);
        BLK_DBG(830, "IBKWi_str [%d]\n", u32RdmaStartOffset);
        BLK_DBG(831, "IBKWi_str_align [%d]\n", u32RdmaStartOffsetAlign);
        BLK_DBG(832, "^pi_pre [%d]\n", s32InitFactorPre);
        BLK_DBG(833, "^pi [%d]\n", pstBlockCfg->astBlkInfo[u16BlockIdx].u32HvspIniFactorHo);
        BLK_DBG(835, "IBKWi_end_pre [%d]\n", u32RdmaEndOffsetPre);
        BLK_DBG(836, "IBKWi_end [%d]\n", u32RdmaEndOffset);
        BLK_DBG(837, "IBKWi_end_align [%d]\n", u32RdmaEndOffsetAlign);
        BLK_DBG(838, "RDNA_WIDTH [%d]\n", pstBlockCfg->astBlkInfo[u16BlockIdx].u16RdmaWidth);
        BLK_DBG(840, "crop_str [%d]\n", pstBlockCfg->astBlkInfo[u16BlockIdx].stPortCrop.u16X);
        BLK_DBG(842, "crop_end [%d]\n", pstBlockCfg->astBlkInfo[u16BlockIdx].stPortCrop.u16Width);
        BLK_DBG(844, "RDMA start address(%u, %u, %u)\n", pstBlockCfg->astBlkInfo[u16BlockIdx].u32RdmaStartAddrOffset[0],
                pstBlockCfg->astBlkInfo[u16BlockIdx].u32RdmaStartAddrOffset[1], pstBlockCfg->astBlkInfo[u16BlockIdx].u32RdmaStartAddrOffset[2]);
        BLK_DBG(848, "WDMA start address(%u, %u, %u)\n", pstBlockCfg->astBlkInfo[u16BlockIdx].u32WdmaStartAddrOffset[0],
                pstBlockCfg->astBlkInfo[u16BlockIdx].u32WdmaStartAddrOffset[1], pstBlockCfg->astBlkInfo[u16BlockIdx].u32WdmaStartAddrOffset[2]);
        BLK_DBG(852, "==============H block[%d] end==============\n", u16BlockIdx);
        BLK_DBG(854, "block %u cropH(%u, %u), u16RdmaWidth %u,u16WdmaWidth %u u16DdaIniFactor %u, \n u16DdaInWidth %u, u16DdaOutWidth %u\n",
                u16BlockIdx, pstBlockCfg->astBlkInfo[u16BlockIdx].stPortCrop.u16X, pstBlockCfg->astBlkInfo[u16BlockIdx].stPortCrop.u16Width,
                pstBlockCfg->astBlkInfo[u16BlockIdx].u16RdmaWidth, pstBlockCfg->astBlkInfo[u16BlockIdx].u16WdmaWidth,
                pstBlockCfg->astBlkInfo[u16BlockIdx].u16DdaIniFactorHo, pstBlockCfg->astBlkInfo[u16BlockIdx].u16DdaInWidth,
                pstBlockCfg->astBlkInfo[u16BlockIdx].u16DdaOutWidth);
        BLK_DBG(863, "u32RdmaStartAddrOffset(%u, %u, %u), u32WdmaStartAddrOffset(%u, %u, %u)\n",
                pstBlockCfg->astBlkInfo[u16BlockIdx].u32RdmaStartAddrOffset[0], pstBlockCfg->astBlkInfo[u16BlockIdx].u32RdmaStartAddrOffset[1],
                pstBlockCfg->astBlkInfo[u16BlockIdx].u32RdmaStartAddrOffset[2], pstBlockCfg->astBlkInfo[u16BlockIdx].u32WdmaStartAddrOffset[0],
                pstBlockCfg->astBlkInfo[u16BlockIdx].u32WdmaStartAddrOffset[1], pstBlockCfg->astBlkInfo[u16BlockIdx].u32WdmaStartAddrOffset[2]);
        BLK_DBG(872, "u32HvspIniFactorHo %u, u16HvspInWidth %u, u16HvspOutWidth %u\n", pstBlockCfg->astBlkInfo[u16BlockIdx].u32HvspIniFactorHo,
                pstBlockCfg->astBlkInfo[u16BlockIdx].u16HvspInWidth, pstBlockCfg->astBlkInfo[u16BlockIdx].u16HvspOutWidth);
    }
}

void HAL_SCL_CHIP_GetVspBlockBaseCfg(MHalSclDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstCtx)
{
    MHalSclDdaHvspConfig_t *pstSize = &pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg;
    MI_SCL_IMPL_BlockCfg_t *pstVBlockCfg = &pstCtx->astVBlockCfg[enPortId];
    MI_U16 u16BlockIdx = 0;
    MI_U16 u16RdmaAlignNum = 0, u16WdmaAlignNum = 0, u16RdmaWidthAlignNum = 0, u16WdmaWidthAlignNum = 0;
    MI_U16 u16OutputBlockBaseHeight = 0, u16OutputBlockBaseHeightAlign = 0;
    MI_U16 u16OutputBlockHeightEst = 0, u16OutputBlockHeightEstAlign = 0;
    MI_U32 u32RdmaStartOffset = 0, u32RdmaEndOffset = 0;
    MI_S32 s32RdmaStartOffsetPre = 0, s32RdmaEndOffsetPre = 0, s32InitFactorPre = 0, s32InitFactorFirst = 0;
    MI_U32 u32RdmaStartOffsetAlign = 0, u32RdmaEndOffsetAlign = 0;
    MI_U16 u16VBlockNum = 0, u16VBlockNumPre = 0;
    MI_U16 u16OutputBlockLastHeight = 0;
    MI_U32 u32Factor = 0, s32Wdmaoffset = 0;
    MI_U16 u16Plane = 0, au16InAddrAlign[3] = {0}, au16OutAddrAlign[3] = {0};
    MI_U16 u16InH = 0;
    MI_SCL_IMPL_ChnDbgInfo_t *pstChnDbgInfo = &pstCtx->stChnDbgInfo;

    if (enPortId > E_MHAL_SCL_OUTPUT_PORT2)
    {
        return;
    }
    u16InH = pstCtx->astHalPipeRes[enPortId].stAttr.bCropEn ? pstCtx->astHalPipeRes[enPortId].stAttr.stPreCrop.u16Height
                                                            : pstCtx->astHalPipeRes[E_MHAL_SCL_INPUT_PORT].stAttr.stSize.u16Height;
    u16RdmaWidthAlignNum = CHIP_W_ALIGN(pstCtx->astHalPipeRes[E_MHAL_SCL_INPUT_PORT].stAttr.eFormat);
    u16WdmaWidthAlignNum = CHIP_W_ALIGN(pstCtx->astHalPipeRes[enPortId].stAttr.eFormat);
    u16RdmaAlignNum = CHIP_H_ALIGN(pstCtx->astHalPipeRes[E_MHAL_SCL_INPUT_PORT].stAttr.eFormat);
    u16WdmaAlignNum = CHIP_H_ALIGN(pstCtx->astHalPipeRes[enPortId].stAttr.eFormat);
    u32Factor = CamOsMathDivU64((MI_U64)(pstSize->u16DdaOutH - 1) * CHIP_HVSP_RATIO_1X, pstCtx->astHalPipeRes[enPortId].stAttr.stSize.u16Height - 1, NULL);
    u16OutputBlockHeightEst = CHIP_BLOCK_MAX_H;
    u16OutputBlockHeightEstAlign = CHIP_ALIGN_UP(u16OutputBlockHeightEst, 2);
    u16VBlockNumPre = pstCtx->astHalPipeRes[enPortId].stAttr.stSize.u16Height / u16OutputBlockHeightEstAlign;
    if (pstCtx->astHalPipeRes[enPortId].stAttr.stSize.u16Height % u16OutputBlockHeightEstAlign)
    {
        u16VBlockNumPre++;
    }
    u16OutputBlockBaseHeight = pstCtx->astHalPipeRes[enPortId].stAttr.stSize.u16Height / u16VBlockNumPre;
    if (CHIP_IS_420(pstCtx->astHalPipeRes[enPortId].stAttr.eFormat))
    {
        u16OutputBlockBaseHeightAlign = CHIP_ALIGN_DOWN(u16OutputBlockBaseHeight + 1, u16WdmaAlignNum);
    }
    else
    {
        u16OutputBlockBaseHeightAlign = u16OutputBlockBaseHeight;
    }
    u16VBlockNum = u16VBlockNumPre - 1;
    u16OutputBlockLastHeight = pstCtx->astHalPipeRes[enPortId].stAttr.stSize.u16Height - u16OutputBlockBaseHeightAlign * u16VBlockNum;
    CamOsMemset(pstVBlockCfg, 0, sizeof(MI_SCL_IMPL_BlockCfg_t));
    pstVBlockCfg->u32BlockNum = u16VBlockNumPre;
    BLK_DBG(977, "u16InH [%d],u16OutH [%d],u16RdmaAlignNum [%d], u16WdmaAlignNum [%d],u32Factor [%d]\n", u16InH,
            pstCtx->astHalPipeRes[enPortId].stAttr.stSize.u16Height, u16RdmaAlignNum, u16WdmaAlignNum, u32Factor);
    BLK_DBG(980, "u16OutputBlockHeightEst [%d],u16OutputBlockHeightEstAlign [%d]\n", u16OutputBlockHeightEst, u16OutputBlockHeightEstAlign);
    BLK_DBG(982, "u16VBlockNumPre [%d],u16OutputBlockBaseHeight [%d],u16OutputBlockBaseHeightAlign [%d]\n", u16VBlockNumPre,
            u16OutputBlockBaseHeight, u16OutputBlockBaseHeightAlign);
    BLK_DBG(985, "u16OutputBlockLastHeight [%d],u16VBlockNum [%d], final blocknum [%d]\n", u16OutputBlockLastHeight, u16VBlockNum,
            pstVBlockCfg->u32BlockNum);
    for (u16BlockIdx = 0; u16BlockIdx < pstVBlockCfg->u32BlockNum; u16BlockIdx++)
    {
        pstVBlockCfg->astBlkInfo[u16BlockIdx].u16WdmaHeight = u16OutputBlockBaseHeightAlign;
        pstVBlockCfg->astBlkInfo[u16BlockIdx].u16WdmaHeight =
            (u16BlockIdx + 1 == pstVBlockCfg->u32BlockNum) ? u16OutputBlockLastHeight : u16OutputBlockBaseHeightAlign;
        s32RdmaStartOffsetPre = pstCtx->astHalPipeRes[enPortId].stAttr.stPreCrop.u16Y + (MI_U64)s32Wdmaoffset * u32Factor / CHIP_HVSP_RATIO_1X - 1;
        s32RdmaStartOffsetPre = (s32RdmaStartOffsetPre < 0) ? 0 : s32RdmaStartOffsetPre;
        u32RdmaStartOffset = (s32RdmaStartOffsetPre & 1) ? s32RdmaStartOffsetPre - 1 : s32RdmaStartOffsetPre;
        u32RdmaStartOffsetAlign = CHIP_ALIGN_DOWN(u32RdmaStartOffset, u16RdmaAlignNum);
        BLK_DBG(1018, "s32RdmaStartOffsetPre[%d] u32RdmaStartOffset[%d] u32RdmaStartOffsetAlign[%d]\n", s32RdmaStartOffsetPre,
                u32RdmaStartOffset, u32RdmaStartOffsetAlign);
        s32InitFactorPre = s32Wdmaoffset * u32Factor - (u32RdmaStartOffset - pstCtx->astHalPipeRes[enPortId].stAttr.stPreCrop.u16Y) * CHIP_HVSP_RATIO_1X;
        pstVBlockCfg->astBlkInfo[u16BlockIdx].u32HvspIniFactorVe = (s32InitFactorPre < 0) ? 0 : s32InitFactorPre;
        if (u16BlockIdx == 0)
        {
            s32InitFactorFirst = s32InitFactorPre;
        }
        s32RdmaEndOffsetPre = pstCtx->astHalPipeRes[enPortId].stAttr.stPreCrop.u16Y
                              + (MI_U64)(s32Wdmaoffset + pstVBlockCfg->astBlkInfo[u16BlockIdx].u16WdmaHeight - 1) * u32Factor / CHIP_HVSP_RATIO_1X + 2;
        BLK_DBG(1039, "s32RdmaEndOffsetPre [%d] cropx[%d] wdmaoffset[%d] INitfactor[%d] INitfactorfirst[%d]\n", s32RdmaEndOffsetPre,
                pstCtx->astHalPipeRes[enPortId].stAttr.stPreCrop.u16Y, s32Wdmaoffset, s32InitFactorPre, s32InitFactorFirst);
        u32RdmaEndOffset = CHIP_MIN(s32RdmaEndOffsetPre, pstCtx->astHalPipeRes[enPortId].stAttr.stPreCrop.u16Y + u16InH - 1);
        u32RdmaEndOffset = CHIP_MIN(u32RdmaEndOffset, pstCtx->astHalPipeRes[E_MHAL_SCL_INPUT_PORT].stAttr.stSize.u16Height - 1);
        if (CHIP_IS_420(pstCtx->astHalPipeRes[E_MHAL_SCL_INPUT_PORT].stAttr.eFormat))
        {
            u32RdmaEndOffsetAlign = CHIP_ALIGN_UP(u32RdmaEndOffset + 1, u16RdmaAlignNum) - 1;
        }
        else
        {
            u32RdmaEndOffsetAlign = u32RdmaEndOffset;
        }
        BLK_DBG(1059, "u32RdmaEndOffsetPre2 [%d] u32RdmaEndOffset[%d] u32RdmaEndOffsetAlign[%d]\n", s32RdmaEndOffsetPre, u32RdmaEndOffset,
                u32RdmaEndOffsetAlign);
        pstVBlockCfg->astBlkInfo[u16BlockIdx].u16RdmaHeight = u32RdmaEndOffsetAlign - u32RdmaStartOffsetAlign + 1;
        pstVBlockCfg->astBlkInfo[u16BlockIdx].stPortCrop.u16Y = u32RdmaStartOffset - u32RdmaStartOffsetAlign;
        pstVBlockCfg->astBlkInfo[u16BlockIdx].stPortCrop.u16Height = u32RdmaEndOffset - u32RdmaStartOffsetAlign;
        pstVBlockCfg->astBlkInfo[u16BlockIdx].stPortCrop.u16X = pstCtx->astHalPipeRes[enPortId].stAttr.stPreCrop.u16X;
        pstVBlockCfg->astBlkInfo[u16BlockIdx].stPortCrop.u16Width = pstCtx->astHalPipeRes[enPortId].stAttr.stPreCrop.u16Width;
        pstVBlockCfg->astBlkInfo[u16BlockIdx].u16HvspInHeight = pstVBlockCfg->astBlkInfo[u16BlockIdx].u16RdmaHeight;
        pstVBlockCfg->astBlkInfo[u16BlockIdx].u16HvspOutHeight = pstVBlockCfg->astBlkInfo[u16BlockIdx].u16WdmaHeight;
        BLK_DBG(1076, "block[%d],u32BlockHeight [%d],u32Wdmaoffset [%d]\n", u16BlockIdx,
                pstVBlockCfg->astBlkInfo[u16BlockIdx].u16WdmaHeight, s32Wdmaoffset);
        HAL_SCL_CHIP_GetPlaneAlign(pstCtx->astHalPipeRes[E_MHAL_SCL_INPUT_PORT].stAttr.eFormat, au16InAddrAlign);
        HAL_SCL_CHIP_GetPlaneAlign(pstCtx->astHalPipeRes[enPortId].stAttr.eFormat, au16OutAddrAlign);
        for (u16Plane = 0; u16Plane < 3; u16Plane++)
        {
            if (au16InAddrAlign[u16Plane])
            {
                pstVBlockCfg->astBlkInfo[u16BlockIdx].u32RdmaStartAddrOffset[u16Plane] =
                    u32RdmaStartOffsetAlign * (pstCtx->pstSclOutBuffConfig->stCfg[E_MHAL_SCL_INPUT_PORT].stBufferInfo.u32Stride[u16Plane] / 16);
                if (CHIP_IS_420(pstCtx->astHalPipeRes[E_MHAL_SCL_INPUT_PORT].stAttr.eFormat) && (u16Plane == 1 || u16Plane == 2))
                {
                    pstVBlockCfg->astBlkInfo[u16BlockIdx].u32RdmaStartAddrOffset[u16Plane] /= 2;
                }
            }
            else
            {
                pstVBlockCfg->astBlkInfo[u16BlockIdx].u32RdmaStartAddrOffset[u16Plane] = 0;
            }
            if (au16OutAddrAlign[u16Plane])
            {
                pstVBlockCfg->astBlkInfo[u16BlockIdx].u32WdmaStartAddrOffset[u16Plane] =
                    s32Wdmaoffset * (pstCtx->pstSclOutBuffConfig->stCfg[enPortId].stBufferInfo.u32Stride[u16Plane] / 16);
                if (CHIP_IS_420(pstCtx->astHalPipeRes[enPortId].stAttr.eFormat) && (u16Plane == 1 || u16Plane == 2))
                {
                    pstVBlockCfg->astBlkInfo[u16BlockIdx].u32WdmaStartAddrOffset[u16Plane] /= 2;
                }
            }
            else
            {
                pstVBlockCfg->astBlkInfo[u16BlockIdx].u32WdmaStartAddrOffset[u16Plane] = 0;
            }
        }
        s32Wdmaoffset += pstVBlockCfg->astBlkInfo[u16BlockIdx].u16WdmaHeight;
        BLK_DBG(1121, "==============V block[%d]==============\n", u16BlockIdx);
        BLK_DBG(1122, "OBKHN(WDMA_HEIGHT) [%d]\n", pstVBlockCfg->astBlkInfo[u16BlockIdx].u16WdmaHeight);
        BLK_DBG(1124, "IBKHi_str_pre [%d]\n", s32RdmaStartOffsetPre);
        BLK_DBG(1125, "IBKHi_str [%d]\n", u32RdmaStartOffset);
        BLK_DBG(1126, "IBKHi_str_align [%d]\n", u32RdmaStartOffsetAlign);
        BLK_DBG(1127, "^pi_pre [%d]\n", s32InitFactorPre);
        BLK_DBG(1128, "^pi [%d]\n", pstVBlockCfg->astBlkInfo[u16BlockIdx].u32HvspIniFactorVe);
        BLK_DBG(1130, "IBKHi_end_pre [%d]\n", s32RdmaEndOffsetPre);
        BLK_DBG(1131, "IBKHi_end [%d]\n", u32RdmaEndOffset);
        BLK_DBG(1132, "IBKHi_end_align [%d]\n", u32RdmaEndOffsetAlign);
        BLK_DBG(1133, "RDNA_HEIGHT [%d]\n", pstVBlockCfg->astBlkInfo[u16BlockIdx].u16RdmaHeight);
        BLK_DBG(1135, "cropV_str [%d]\n", pstVBlockCfg->astBlkInfo[u16BlockIdx].stPortCrop.u16Y);
        BLK_DBG(1137, "cropV_end [%d]\n", pstVBlockCfg->astBlkInfo[u16BlockIdx].stPortCrop.u16Height);
        BLK_DBG(1139, "RDMA start address HEX(%x, %x, %x)\n", pstVBlockCfg->astBlkInfo[u16BlockIdx].u32RdmaStartAddrOffset[0],
                pstVBlockCfg->astBlkInfo[u16BlockIdx].u32RdmaStartAddrOffset[1], pstVBlockCfg->astBlkInfo[u16BlockIdx].u32RdmaStartAddrOffset[2]);
        BLK_DBG(1143, "WDMA start address HEX(%x, %x, %x)\n", pstVBlockCfg->astBlkInfo[u16BlockIdx].u32WdmaStartAddrOffset[0],
                pstVBlockCfg->astBlkInfo[u16BlockIdx].u32WdmaStartAddrOffset[1], pstVBlockCfg->astBlkInfo[u16BlockIdx].u32WdmaStartAddrOffset[2]);
        BLK_DBG(1147, "==============V block[%d] end==============\n", u16BlockIdx);
        BLK_DBG(1149, "u32HvspIniFactorVe %u, u16HvspInHeight %u, u16HvspOutHeight %u\n", pstVBlockCfg->astBlkInfo[u16BlockIdx].u32HvspIniFactorVe,
                pstVBlockCfg->astBlkInfo[u16BlockIdx].u16HvspInHeight, pstVBlockCfg->astBlkInfo[u16BlockIdx].u16HvspOutHeight);
    }
    BLK_DBG(1156, "\n============== BLOCK BASE V cal done ==============\n\n");
}


#define CHIP_WDMA_REG(enPortId, u16Plane, u32Ofst)                      \
    ((((enPortId) == E_MHAL_SCL_OUTPUT_PORT0)   ? (0x125300 + (u32Ofst)) \
      : ((enPortId) == E_MHAL_SCL_OUTPUT_PORT1) ? (0x125400 + (u32Ofst)) \
      : ((enPortId) == E_MHAL_SCL_OUTPUT_PORT2) ? (0x125500 + (u32Ofst)) \
      : ((enPortId) == E_MHAL_SCL_OUTPUT_PORT3) ? (0x125600 + (u32Ofst)) \
      : ((enPortId) == E_MHAL_SCL_OUTPUT_PORT4) ? (0x125800 + (u32Ofst)) \
      : ((enPortId) == E_MHAL_SCL_OUTPUT_PORT5) ? (0x125900 + (u32Ofst)) \
      : ((enPortId) == E_MHAL_SCL_OUTPUT_PORT6) ? (0x125A00 + (u32Ofst)) \
      : ((enPortId) == E_MHAL_SCL_OUTPUT_PORT7) ? (0x125B00 + (u32Ofst)) \
                                                : (0x125300 + (u32Ofst))) \
     + (u16Plane)*0x40)

#define CHIP_RDMA_REG(u16Plane, u32Ofst) (0x125100 + (u32Ofst) + (u16Plane)*0x40)

#define CHIP_DMA_REG(enPortId, u16Plane, u32Ofst)                            \
    (((enPortId) == E_MHAL_SCL_INPUT_PORT) ? CHIP_RDMA_REG(u16Plane, u32Ofst) \
                                           : CHIP_WDMA_REG(enPortId, u16Plane, u32Ofst))

#define CHIP_IS_RDMA_MODE(eInMode) \
    ((eInMode) == E_HAL_SCL_COMMON_INMODE_RDMA || (eInMode) == E_HAL_SCL_COMMON_INMODE_RDMA1)

#define CHIP_FENCE_REG(eInMode)                              \
    (((eInMode) == E_HAL_SCL_COMMON_INMODE_ISP)    ? 0x121EB0 \
     : ((eInMode) == E_HAL_SCL_COMMON_INMODE_VIF)  ? 0x121FB0 \
     : ((eInMode) == E_HAL_SCL_COMMON_INMODE_RDMA) ? 0x1220B0 \
                                                   : 0)

#define CHIP_BLOCK_MAX_NUM 30
#define CHIP_HVSP_TBL_NUM  64

#define CHIP_IFC_H_ALIGN(eFmt) (((eFmt) == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420) ? 8 : 4)

static void _HAL_SCL_CHIP_SetVencLock(MHalSclDmaPort_e enPortId, MI_BOOL bEn, MI_SCL_IMPL_ChnRes_t *pstCtx,
                                      HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U32 u32Reg   = 0x121508 + enPortId * 0x100;
    MI_U16 u16Val   = 0;
    MI_U16 u16Msk   = 0x3;
    MI_U16 u16DevId = pstCtx->astHalPipeRes[enPortId].stAttr.eEncDevNum;

    u16Val = bEn ? (1 << u16DevId) : 0;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);
}

static void _HAL_SCL_CHIP_SetJpeLock(MHalSclDmaPort_e enPortId, MI_BOOL bEn, MI_SCL_IMPL_ChnRes_t *pstCtx,
                                     HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U32 u32Reg = 0x121506 + enPortId * 0x100;
    MI_U16 u16Val = bEn ? (1 << pstCtx->astHalPipeRes[enPortId].stAttr.eEncDevNum) : 0;
    MI_U16 u16Msk = 0x3;

    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);
}

static MI_BOOL _HAL_SCL_CHIP_GetJpeLock(MHalSclDmaPort_e enPortId, MI_U8 *pu8LockFlag, MI_SCL_IMPL_ChnRes_t *pstCtx)
{
    MI_U32             u32Reg = 0;
    MI_U16             u16Sft = 0;
    MI_U16             u16Msk = 0;
    MHalSclEncDevice_e enDev  = pstCtx->astHalPipeRes[enPortId].stAttr.eEncDevNum;
    MI_BOOL            bIsLocked;

    if (enDev == E_MHAL_SCL_ENC_DEVICE_0)
    {
        u32Reg = 0x121120;
        u16Sft = 0;
        u16Msk = 0xF;
    }
    *pu8LockFlag = (HAL_SCL_UTILITY_RIU(u32Reg) & u16Msk) >> u16Sft;
    bIsLocked    = (*pu8LockFlag != enPortId);
    return bIsLocked;
}

static void _HAL_SCL_CHIP_GetHandshakeCfg(MHalSclDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstCtx)
{
    MI_U8 u8LockFlag = 0;

    _HAL_SCL_CHIP_SetVencLock(enPortId, FALSE, pstCtx, E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
    if (pstCtx->astHalPipeRes[enPortId].stAttr.eWdmaType == E_MHAL_SCL_WDMA_TYPE_HANDSHAKE_EMI_IMI
        && pstCtx->stOutputPortRes[enPortId].stBindModeInfo.u8DevId == 8)
    {
        _HAL_SCL_CHIP_SetJpeLock(enPortId, TRUE, pstCtx, E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
        _HAL_SCL_CHIP_GetJpeLock(enPortId, &u8LockFlag, pstCtx);
    }
    else
    {
        _HAL_SCL_CHIP_SetJpeLock(enPortId, FALSE, pstCtx, E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
    }
}

static void _HAL_SCL_CHIP_GetProcessCfg(MHalSclDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstCtx)
{
    _HAL_SCL_CHIP_GetHandshakeCfg(enPortId, pstCtx);
}

static void _HAL_SCL_CHIP_SetBindMux(MI_SCL_IMPL_ChnRes_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MHalSclDmaPort_e enPortId;
    MI_U32           u32Reg;
    MI_U16           u16Val;
    MI_U16           u16Msk;

    for (enPortId = E_MHAL_SCL_OUTPUT_PORT0; enPortId < E_MHAL_SCL_OUTPUT_PORT3; enPortId++)
    {
        if (pstCtx->stHalTopRes.eOutMode & (1 << enPortId))
        {
            u32Reg = 0x12101A;
            u16Val = (pstCtx->stHalTopRes.eHalInMode == E_HAL_SCL_COMMON_INMODE_ISP)    ? 0
                     : (pstCtx->stHalTopRes.eHalInMode == E_HAL_SCL_COMMON_INMODE_VIF)  ? 1
                     : (pstCtx->stHalTopRes.eHalInMode == E_HAL_SCL_COMMON_INMODE_RDMA) ? 4
                                                                                        : 0;
            u16Val = u16Val << (enPortId * 4);
            u16Msk = 0xF << (enPortId * 4);
            HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);
        }
    }
}

void HAL_SCL_CHIP_SetPortClkEn(MHalSclDmaPort_e enPortId, MI_BOOL bEn, MI_SCL_IMPL_ChnRes_t *pstCtx,
                               HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U32 u32Reg;
    MI_U16 u16Val;
    MI_U16 u16Msk;

    if (enPortId < E_MHAL_SCL_INPUT_PORT)
    {
        u32Reg = 0x121504 + enPortId * 0x100;
        u16Val = bEn ? 0 : 0x1;
        u16Msk = 0x1;
        HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);
    }
}

static void _HAL_SCL_CHIP_DmaSetOneTrigModeEn(MHalSclDmaPort_e enPortId, MI_BOOL bEn, MI_SCL_IMPL_ChnRes_t *pstCtx,
                                              HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U32 u32Reg;
    MI_U16 u16Val;
    MI_U16 u16Msk;

    u32Reg = 0x1215B0 + enPortId * 0x100;
    u16Val = bEn ? 0x8 : 0;
    u16Msk = 0x8;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);
}

static void _HAL_SCL_CHIP_DmaSetOneTrigModeRefVsync(MHalSclDmaPort_e enPortId, MI_BOOL bEn, MI_SCL_IMPL_ChnRes_t *pstCtx,
                                                    HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U32 u32Reg;
    MI_U16 u16Val;
    MI_U16 u16Msk;

    u32Reg = 0x1215B0 + enPortId * 0x100;
    u16Val = bEn ? 0x2 : 0;
    u16Msk = 0x2;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);
}

static void _HAL_SCL_CHIP_SetHandshakeForce(MHalSclDmaPort_e enPortId, MI_BOOL bEn, MI_SCL_IMPL_ChnRes_t *pstCtx,
                                            HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U32 u32Reg;
    MI_U16 u16Val;
    MI_U16 u16Msk;

    u32Reg = 0x121020;
    u16Val = bEn ? (1 << enPortId) : 0;
    u16Msk = 1 << enPortId;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);
}

static void _HAL_SCL_CHIP_SetCheckFrmEndSignal(MHalSclDmaPort_e enPortId, MI_BOOL bEn, MI_SCL_IMPL_ChnRes_t *pstCtx,
                                               HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U32 u32Reg;
    MI_U16 u16Val;
    MI_U16 u16Sft;
    MI_U16 u16Msk;

    if (pstCtx->stHalTopRes.eHalInMode == E_HAL_SCL_COMMON_INMODE_ISP)
    {
        u32Reg = 0x121004;
    }
    else if (pstCtx->stHalTopRes.eHalInMode == E_HAL_SCL_COMMON_INMODE_VIF)
    {
        u32Reg = 0x121006;
    }
    else if (pstCtx->stHalTopRes.eHalInMode == E_HAL_SCL_COMMON_INMODE_RDMA)
    {
        u32Reg = 0x12100C;
    }
    else
    {
        return;
    }

    u16Sft = (enPortId == E_MHAL_SCL_OUTPUT_PORT0)   ? 0
             : (enPortId == E_MHAL_SCL_OUTPUT_PORT1) ? 1
             : (enPortId == E_MHAL_SCL_OUTPUT_PORT2) ? 2
             : (enPortId == E_MHAL_SCL_OUTPUT_PORT3) ? 3
             : (enPortId == E_MHAL_SCL_OUTPUT_PORT4) ? 4
             : (enPortId == E_MHAL_SCL_OUTPUT_PORT5) ? 5
             : (enPortId == E_MHAL_SCL_OUTPUT_PORT6) ? 6
             : (enPortId == E_MHAL_SCL_OUTPUT_PORT7) ? 7
             : (enPortId == E_MHAL_SCL_INPUT_PORT)   ? 9
                                                     : 0;
    u16Msk = 1 << u16Sft;
    u16Val = bEn ? u16Msk : 0;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);
}

static void _HAL_SCL_CHIP_SetMirrorCfg(MHalSclDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstChnRes,
                                       HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U32  u32Reg;
    MI_U16  u16Val;
    MI_U16  u16Msk;
    MI_U16  u16Plane;
    MI_BOOL bEn = pstChnRes->astHalPipeRes[enPortId].stAttr.bMirror;

    u32Reg = 0x122704 + enPortId * 0x100;
    u16Val = bEn ? 0x2000 : 0;
    u16Msk = 0x2000;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstChnRes, enRegMd);

    for (u16Plane = 0; u16Plane < 3; u16Plane++)
    {
        u32Reg = CHIP_WDMA_REG(enPortId, u16Plane, 0x02);
        u16Val = bEn ? 0x4000 : 0;
        u16Msk = 0x4000;
        HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstChnRes, enRegMd);
    }
}

static void _HAL_SCL_CHIP_SetFlipCfg(MHalSclDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstCtx,
                                     HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U32  u32Reg;
    MI_U16  u16Val;
    MI_U16  u16Msk;
    MI_U16  u16Plane;
    MI_BOOL bEn = pstCtx->astHalPipeRes[enPortId].stAttr.bFlip;

    u32Reg = 0x122704 + enPortId * 0x100;
    u16Val = bEn ? 0x1000 : 0;
    u16Msk = 0x1000;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    for (u16Plane = 0; u16Plane < 3; u16Plane++)
    {
        u32Reg = CHIP_WDMA_REG(enPortId, u16Plane, 0x02);
        u16Val = bEn ? 0x8000 : 0;
        u16Msk = 0x8000;
        HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);
    }
}

static MI_BOOL _HAL_SCL_CHIP_CheckDISPUseRdma(void)
{
    MI_U16 u16Val = HAL_SCL_UTILITY_RIU(0x1210F4);

    return (u16Val & 0x2) ? TRUE : FALSE;
}

static void _HAL_SCL_CHIP_SetRdmaEn(MI_BOOL bEn, MI_SCL_IMPL_ChnRes_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U32 u32Reg;
    MI_U16 u16Val;
    MI_U16 u16Msk;
    MI_U16 u16Plane;
    MI_U32 u32FifoSize[3];
    MI_U32 u32FifoStart[3];

    if (bEn == TRUE)
    {
        if (_HAL_SCL_CHIP_CheckDISPUseRdma())
        {
            DBG_ERR(1464, "rdma is being used by disp\n");
            return;
        }
        HAL_SCL_UTILITY_W2BMsk(0x1210F4, 0x1, 0x1, pstCtx, enRegMd);
    }
    else
    {
        HAL_SCL_UTILITY_W2BMsk(0x1210F4, 0x4, 0x4, pstCtx, enRegMd);
    }

    if (pstCtx->astHalPipeRes[E_MHAL_SCL_INPUT_PORT].u16Plane == 1)
    {
        u32FifoSize[0]  = 2;
        u32FifoStart[0] = 0;
    }
    else if (pstCtx->astHalPipeRes[E_MHAL_SCL_INPUT_PORT].u16Plane == 2)
    {
        u32FifoSize[0]  = 1;
        u32FifoSize[1]  = 1;
        u32FifoStart[0] = 0;
        u32FifoStart[1] = 1;
    }
    else
    {
        u32FifoSize[0]  = 1;
        u32FifoSize[1]  = 0;
        u32FifoSize[2]  = 0;
        u32FifoStart[0] = 0;
        u32FifoStart[1] = 2;
        u32FifoStart[2] = 3;
    }

    for (u16Plane = 0; u16Plane < 3; u16Plane++)
    {
        if (u16Plane < pstCtx->astHalPipeRes[E_MHAL_SCL_INPUT_PORT].u16Plane)
        {
            u32Reg = CHIP_RDMA_REG(u16Plane, 0x00);
            u16Val = bEn;
            u16Msk = 0x1;
            HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

            u32Reg = CHIP_RDMA_REG(u16Plane, 0x02);
            u16Val = u32FifoSize[u16Plane] << 8;
            u16Msk = 0x700;
            HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

            u32Reg = CHIP_RDMA_REG(u16Plane, 0x02);
            u16Val = u32FifoStart[u16Plane] << 12;
            u16Msk = 0x3000;
            HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

            u32Reg = 0x121292;
            u16Val = 0;
            u16Msk = (1 << u16Plane) << 8;
            HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);
        }
        else
        {
            u32Reg = CHIP_RDMA_REG(u16Plane, 0x00);
            u16Val = 0;
            u16Msk = 0x1;
            HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

            u32Reg = 0x121292;
            u16Val = (1 << u16Plane) << 8;
            u16Msk = (1 << u16Plane) << 8;
            HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);
        }
        u32Reg = CHIP_RDMA_REG(u16Plane, 0x00);
        u16Val = bEn ? 0 : 0x4;
        u16Msk = 0x4;
        HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);
    }
}

static void _HAL_SCL_CHIP_SetRdmaLiveClkEn(MI_BOOL bEn, MI_SCL_IMPL_ChnRes_t *pstCtx,
                                           HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U32 u32Reg;
    MI_U16 u16Val;
    MI_U16 u16Msk;

    u32Reg = 0x121202;
    u16Val = bEn ? 0x8000 : 0;
    u16Msk = 0x8000;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);
}

static void _HAL_SCL_CHIP_SetWdmaEn(MHalSclDmaPort_e enPortId, MI_BOOL bEn, MI_SCL_IMPL_ChnRes_t *pstCtx,
                                    HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U32 u32Reg;
    MI_U16 u16Val;
    MI_U16 u16Msk;
    MI_U16 u16Plane;
    MI_U32 u32FifoSize[4];
    MI_U32 u32FifoStart[4];

    if (pstCtx->astHalPipeRes[enPortId].u16Plane == 1)
    {
        u32FifoSize[0]  = 2;
        u32FifoStart[0] = 0;
    }
    else if (pstCtx->astHalPipeRes[enPortId].u16Plane == 2)
    {
        u32FifoSize[0]  = 1;
        u32FifoSize[1]  = 1;
        u32FifoStart[0] = 0;
        u32FifoStart[1] = 1;
    }
    else if (pstCtx->astHalPipeRes[enPortId].u16Plane == 3)
    {
        u32FifoSize[0]  = 1;
        u32FifoSize[1]  = 0;
        u32FifoSize[2]  = 0;
        u32FifoStart[0] = 0;
        u32FifoStart[1] = 2;
        u32FifoStart[2] = 3;
    }
    else
    {
        u32FifoSize[0]  = 0;
        u32FifoSize[1]  = 0;
        u32FifoSize[2]  = 0;
        u32FifoSize[3]  = 0;
        u32FifoStart[0] = 0;
        u32FifoStart[1] = 1;
        u32FifoStart[2] = 2;
        u32FifoStart[3] = 3;
    }

    for (u16Plane = 0; u16Plane < 4; u16Plane++)
    {
        if (u16Plane < pstCtx->astHalPipeRes[enPortId].u16Plane)
        {
            u32Reg = CHIP_WDMA_REG(enPortId, u16Plane, 0x02);
            u16Val = u32FifoSize[u16Plane] << 8;
            u16Msk = 0x700;
            HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

            u16Val = u32FifoStart[u16Plane] << 12;
            u16Msk = 0x3000;
            HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);
        }
        u32Reg = CHIP_WDMA_REG(enPortId, u16Plane, 0x00);
        u16Val = 0;
        u16Msk = 0x1;
        HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

        u16Val = bEn ? 0 : 0x4;
        u16Msk = 0x4;
        HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);
    }

    u32Reg = 0x122702 + enPortId * 0x100;
    u16Val = bEn ? 0x8000 : 0;
    u16Msk = 0x8000;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);
}

static void _HAL_SCL_CHIP_SetRdmaCscY2REn(MI_BOOL bEn, MI_SCL_IMPL_ChnRes_t *pstCtx,
                                          HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U32 u32Reg;
    MI_U16 u16Val;
    MI_U16 u16Msk;

    u32Reg = 0x1212A0;
    u16Val = bEn;
    u16Msk = 0x1;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u32Reg = 0x1212A4;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u32Reg = 0x1212A6;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u32Reg = 0x1212A6;
    u16Val = bEn ? 0x10 : 0;
    u16Msk = 0x10;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);
}

static void _HAL_SCL_CHIP_SetAllWdmaCscY2RModeEn(MI_BOOL bEn, MI_SCL_IMPL_ChnRes_t *pstCtx,
                                                 HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U32           u32Reg;
    MI_U16           u16Val = bEn ? 0x2 : 0;
    MI_U16           u16Msk = 0x2;
    MHalSclDmaPort_e enPortId;

    for (enPortId = E_MHAL_SCL_OUTPUT_PORT0; enPortId < E_MHAL_SCL_OUTPUT_PORT3; enPortId++)
    {
        u32Reg = 0x1227A0 + enPortId * 0x100;
        HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);
    }
}

static void _HAL_SCL_CHIP_SetRdmaCfg(MI_SCL_IMPL_ChnRes_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
#define RDMA_FMT pstCtx->astHalPipeRes[E_MHAL_SCL_INPUT_PORT].stAttr.eFormat
    MI_U32  u32Reg;
    MI_U16  u16Val;
    MI_U16  u16Msk;
    MI_U16  u16IdxMd = 0;
    MI_BOOL b420     = CHIP_IS_420(RDMA_FMT);
    MI_BOOL b444     = CHIP_IS_ARGB(RDMA_FMT);
    MI_BOOL bUvSwap  = (RDMA_FMT == E_MI_SYS_PIXEL_FRAME_YUV422_YVYU || RDMA_FMT == E_MI_SYS_PIXEL_FRAME_YUV422_VYUY
                       || RDMA_FMT == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21);
    MI_BOOL bYcSwap  = (RDMA_FMT == E_MI_SYS_PIXEL_FRAME_YUV422_UYVY || RDMA_FMT == E_MI_SYS_PIXEL_FRAME_YUV422_VYUY);
    MI_U16  u16RLoc  = 0;
    MI_U16  u16GLoc  = 0;
    MI_U16  u16BLoc  = 0;
    MI_BOOL bAvgMD;

    if (b444)
    {
        _HAL_SCL_CHIP_SetRdmaCscY2REn(TRUE, pstCtx, enRegMd);
        u16RLoc = (RDMA_FMT == E_MI_SYS_PIXEL_FRAME_BGRA8888)   ? 2
                  : (RDMA_FMT == E_MI_SYS_PIXEL_FRAME_ABGR8888) ? 1
                  : (RDMA_FMT == E_MI_SYS_PIXEL_FRAME_ARGB8888) ? 1
                                                                : 2;
        u16GLoc = (RDMA_FMT == E_MI_SYS_PIXEL_FRAME_BGRA8888)   ? 3
                  : (RDMA_FMT == E_MI_SYS_PIXEL_FRAME_ABGR8888) ? 2
                  : (RDMA_FMT == E_MI_SYS_PIXEL_FRAME_ARGB8888) ? 0
                                                                : 1;
        u16BLoc = (RDMA_FMT == E_MI_SYS_PIXEL_FRAME_BGRA8888)   ? 1
                  : (RDMA_FMT == E_MI_SYS_PIXEL_FRAME_ABGR8888) ? 0
                  : (RDMA_FMT == E_MI_SYS_PIXEL_FRAME_ARGB8888) ? 2
                                                                : 3;
        bAvgMD  = TRUE;
    }
    else
    {
        _HAL_SCL_CHIP_SetRdmaCscY2REn(FALSE, pstCtx, enRegMd);
        bAvgMD = pstCtx->stChnDbgInfo.bAvgMode;
    }

    u32Reg = 0x121204;
    u16Val = bUvSwap << 1;
    u16Msk = 0x2;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u32Reg = 0x121204;
    u16Val = 0;
    u16Msk = 0x800;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u32Reg = 0x121204;
    u16Val = bYcSwap << 12;
    u16Msk = 0x1000;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u32Reg = 0x121220;
    u16Val = u16IdxMd << 8;
    u16Msk = 0x300;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u32Reg = 0x121206;
    u16Val = u16RLoc << 8;
    u16Msk = 0x300;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u16Val = u16GLoc << 10;
    u16Msk = 0xC00;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u16Val = u16BLoc << 12;
    u16Msk = 0x3000;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u16Val = b444 ? 0x8000 : 0;
    u16Msk = 0x8000;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u32Reg = 0x121204;
    u16Val = !bAvgMD ? 0x100 : b444 ? 0 : 0x300;
    u16Msk = 0x300;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u16Val = bAvgMD ? (b420 << 4) : 0;
    u16Msk = 0x10;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u16Val = b420 << 2;
    u16Msk = 0x4;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u16Val = CHIP_IS_YUYV(RDMA_FMT) ? 0x80 : 0;
    u16Msk = 0x80;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u16Val = (RDMA_FMT == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422) ? 0x20 : 0;
    u16Msk = 0x20;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u16Val = (RDMA_FMT == E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR) ? 0x40 : 0;
    u16Msk = 0x40;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u16Val = (RDMA_FMT == E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR) ? 0x8 : 0;
    u16Msk = 0x8;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u16Val = (RDMA_FMT == E_MI_SYS_PIXEL_FRAME_GRAY8) ? 0x400 : 0;
    u16Msk = 0x400;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);
#undef RDMA_FMT
}

static void _HAL_SCL_CHIP_SetWdmaCfg(MHalSclDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstCtx,
                                     HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
#define WDMA_FMT pstCtx->astHalPipeRes[enPortId].stAttr.eFormat
    MI_U32  u32Reg;
    MI_U16  u16Val;
    MI_U16  u16Msk;
    MI_U16  u16Yuv420Md;
    MI_U16  u16DataMd;
    MI_U16  u16W422Packet;
    MI_U16  u16RLoc;
    MI_U16  u16GLoc;
    MI_U16  u16BLoc;
    MI_U16  u16AlphaVal;
    MI_U16  u16ArgbMd;
    MI_U16  u16Yuv444Md;
    MI_BOOL bUvSwap;
    MI_BOOL bYcSwap;
    MI_BOOL bY2RModeEn;
    MI_BOOL bY2REn;
    MI_U8   u8PaddingV;
    MI_U8   u8PaddingY;
    MI_U8   u8PaddingU;
    MI_BOOL bRgb565En = FALSE;
    MI_BOOL bAvgMd    = FALSE;

    bUvSwap     = (WDMA_FMT == E_MI_SYS_PIXEL_FRAME_YUV422_YVYU || WDMA_FMT == E_MI_SYS_PIXEL_FRAME_YUV422_VYUY
               || WDMA_FMT == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21);
    bYcSwap     = (WDMA_FMT == E_MI_SYS_PIXEL_FRAME_YUV422_UYVY || WDMA_FMT == E_MI_SYS_PIXEL_FRAME_YUV422_VYUY);
    u16Yuv420Md = CHIP_IS_420(WDMA_FMT) ? 0x8 : 0;
    u16DataMd   = (WDMA_FMT == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422) ? 0x20
                  : (WDMA_FMT == E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR)    ? 0x40
                  : (WDMA_FMT == E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR)    ? 0x10
                                                                        : 0;
    if (WDMA_FMT == E_MI_SYS_PIXEL_FRAME_RGB565)
    {
        u16RLoc       = 0;
        u16GLoc       = 0;
        u16BLoc       = 0;
        u16AlphaVal   = 0;
        u16ArgbMd     = 0;
        u16Yuv444Md   = 0x4000;
        u16W422Packet = 0x80;
        bY2RModeEn    = FALSE;
        bY2REn        = TRUE;
        u8PaddingV    = 0;
        u8PaddingY    = 0;
        u8PaddingU    = 0;
        bRgb565En     = TRUE;
        bAvgMd        = FALSE;
    }
    else if (CHIP_IS_ARGB(WDMA_FMT))
    {
        u16RLoc       = (WDMA_FMT == E_MI_SYS_PIXEL_FRAME_BGRA8888) ? 2 : 1;
        u16GLoc       = (WDMA_FMT == E_MI_SYS_PIXEL_FRAME_BGRA8888) ? 3 : (WDMA_FMT == E_MI_SYS_PIXEL_FRAME_ABGR8888) ? 2 : 0;
        u16BLoc       = (WDMA_FMT == E_MI_SYS_PIXEL_FRAME_BGRA8888) ? 1 : (WDMA_FMT == E_MI_SYS_PIXEL_FRAME_ABGR8888) ? 0 : 2;
        u16AlphaVal   = 0xFF;
        u16ArgbMd     = 0x8000;
        u16Yuv444Md   = 0x4000;
        u16W422Packet = 0;
        bY2RModeEn    = FALSE;
        bY2REn        = TRUE;
        u8PaddingV    = 0;
        u8PaddingY    = 0;
        u8PaddingU    = 0;
        bAvgMd        = TRUE;
    }
    else
    {
        u16RLoc       = 0;
        u16GLoc       = 0;
        u16BLoc       = 0;
        u16AlphaVal   = 0;
        u16ArgbMd     = 0;
        u16Yuv444Md   = gp_stSclModDbgParams->pstModuleDbgAttr->bLimitRangeEn ? 0x4000 : 0;
        u16W422Packet = CHIP_IS_YUYV(WDMA_FMT) ? 0x80 : 0;
        bY2RModeEn    = gp_stSclModDbgParams->pstModuleDbgAttr->bLimitRangeEn;
        bY2REn        = gp_stSclModDbgParams->pstModuleDbgAttr->bLimitRangeEn;
        u8PaddingV    = 0x80;
        u8PaddingY    = gp_stSclModDbgParams->pstModuleDbgAttr->bLimitRangeEn ? 0x10 : 0;
        u8PaddingU    = 0x80;
        bAvgMd        = pstCtx->stChnDbgInfo.bAvgMode;
    }

    _HAL_SCL_CHIP_SetAllWdmaCscY2RModeEn(bY2RModeEn, pstCtx, enRegMd);

    u32Reg = 0x1227A0 + enPortId * 0x100;
    u16Val = bY2REn ? 0x1 : 0;
    u16Msk = 0x1;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u32Reg = 0x122704 + enPortId * 0x100;
    u16Val = bAvgMd ? u16Yuv420Md : 0;
    u16Msk = 0x8;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u16Val = (bAvgMd ? 0x4 : 0) | bUvSwap | (bYcSwap << 1);
    u16Msk = 0x7;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u16Val = u16W422Packet;
    u16Msk = 0x80;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u16Val = u16DataMd;
    u16Msk = 0x20;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u16Msk = 0x40;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u16Msk = 0x10;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u32Reg = 0x122706 + enPortId * 0x100;
    u16Val = u16RLoc << 8;
    u16Msk = 0x300;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u16Val = u16GLoc << 10;
    u16Msk = 0xC00;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u16Val = u16BLoc << 12;
    u16Msk = 0x3000;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u16Val = u16AlphaVal;
    u16Msk = 0xFF;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u32Reg = 0x122704 + enPortId * 0x100;
    u16Val = u16Yuv444Md;
    u16Msk = 0x4000;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u32Reg = 0x122706 + enPortId * 0x100;
    u16Val = u16ArgbMd;
    u16Msk = 0x8000;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u32Reg = 0x12279C + enPortId * 0x100;
    u16Val = u8PaddingV;
    u16Msk = 0xFF;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u16Val = u8PaddingY << 8;
    u16Msk = 0xFF00;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u32Reg = 0x12279E + enPortId * 0x100;
    u16Val = u8PaddingU;
    u16Msk = 0xFF;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u32Reg = 0x122704 + enPortId * 0x100;
    u16Val = bRgb565En << 11;
    u16Msk = 0x800;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u16Val = (WDMA_FMT == E_MI_SYS_PIXEL_FRAME_YUV_TILE_420) ? 0x200 : 0;
    u16Msk = 0x200;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u16Val = (WDMA_FMT == E_MI_SYS_PIXEL_FRAME_GRAY8) ? 0x400 : 0;
    u16Msk = 0x400;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);
#undef WDMA_FMT
}

static void _HAL_SCL_CHIP_SetDecompressEn(MI_BOOL bEn, MI_SCL_IMPL_ChnRes_t *pstCtx,
                                          HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U32 u32Reg = 0x1212C0;
    MI_U16 u16Val = bEn ? 0x8000 : 0;
    MI_U16 u16Msk = 0x8000;

    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);
}

static void _HAL_SCL_CHIP_SetCompressEn(MHalSclDmaPort_e enPortId, MI_BOOL bEn, MI_SCL_IMPL_ChnRes_t *pstCtx,
                                        HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U32 u32Reg = 0x1227C0 + enPortId * 0x100;
    MI_U16 u16Val = bEn ? 0x8000 : 0;
    MI_U16 u16Msk = 0x8000;

    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);
}

static void _HAL_SCL_CHIP_SetOutputMatchline(MHalSclDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstCtx,
                                             HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U32 u32Reg;
    MI_U16 u16Val;
    MI_U16 u16Msk;
    MI_U16 u16MatchlineVal = 0;
    MI_U16 u16MatchlineEn  = 0;

    if (pstCtx->astHalPipeRes[enPortId].stAttr.eWdmaType == E_MHAL_SCL_WDMA_TYPE_LOW_LATENCY)
    {
        u16MatchlineVal = pstCtx->astHalPipeRes[enPortId].stAttr.u16MatchLine;
        u16MatchlineEn  = 1 << enPortId;
    }

    u32Reg = 0x1210E0 + enPortId * 2;
    u16Val = u16MatchlineEn;
    u16Msk = 0x3FF;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u32Reg = 0x122784 + enPortId * 0x100;
    u16Val = u16MatchlineVal;
    u16Msk = 0xFFFF;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);
}

static void _HAL_SCL_CHIP_SetIfcEn(MHalSclDmaPort_e enPortId, MI_BOOL bEn, MI_SCL_IMPL_ChnRes_t *pstCtx,
                                   HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U32 u32Reg;
    MI_U16 u16Val;
    MI_U16 u16Msk;

    if (bEn)
    {
        u32Reg = 0x1227D6 + enPortId * 0x100;
        u16Val = 0x1;
        u16Msk = 0x1;
        HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

        u32Reg = 0x125D06;
        u16Val = 0x11;
        u16Msk = 0xFFFF;
        HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

        u32Reg = 0x121028;
        u16Val = enPortId << 8;
        u16Msk = 0x700;
        HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);
    }
    else
    {
        u32Reg = 0x1227D6 + enPortId * 0x100;
        u16Val = 0;
        u16Msk = 0x1;
        HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);
    }
}

static void _HAL_SCL_CHIP_SetClkCtrlEn(MHalSclDmaPort_e enPortId, MI_BOOL bEn, MI_SCL_IMPL_ChnRes_t *pstCtx,
                                       HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U32 u32Reg = 0x121504 + enPortId * 0x100;
    MI_U16 u16Val = bEn ? 0x2 : 0;
    MI_U16 u16Msk = 0x2;

    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);
}

static void _HAL_SCL_CHIP_SetIfcSize(MHalSclDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstCtx,
                                     HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U32 u32Reg;
    MI_U16 u16Val;
    MI_U16 u16Msk;
    MI_U16 u16W;
    MI_U16 u16H;

    u16W = CHIP_ALIGN_UP(pstCtx->astHalPipeRes[enPortId].stAttr.stSize.u16Width, 128);
    u16H = CHIP_ALIGN_UP(pstCtx->astHalPipeRes[enPortId].stAttr.stSize.u16Height,
                         CHIP_IFC_H_ALIGN(pstCtx->astHalPipeRes[enPortId].stAttr.eFormat));

    u32Reg = 0x125D10;
    u16Val = u16W;
    u16Msk = 0x1FFF;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u32Reg = 0x125D12;
    u16Val = u16H;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u32Reg = 0x125D30;
    u16Val = u16W / 2;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u32Reg = 0x125D32;
    u16Val = (pstCtx->astHalPipeRes[enPortId].stAttr.eFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420) ? u16H / 2 : u16H;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);
}

static void _HAL_SCL_CHIP_SetCrc(MHalSclDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstCtx,
                                 HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U32 u32Reg;
    MI_U16 u16Val;
    MI_U16 u16Msk;
    MI_U16 u16Plane;
    MI_U32 u32CrcVal;
    MI_U32 u32CrcInfoSel;

    if (pstCtx->astHalPipeRes[enPortId].stAttr.eCrc == E_MHAL_SCL_CRC_NONE)
    {
        u32CrcVal     = 0;
        u32CrcInfoSel = 0;
    }
    else if (pstCtx->astHalPipeRes[enPortId].stAttr.eCrc == E_MHAL_SCL_CRC_FRM_LAST)
    {
        u32CrcVal     = (enPortId == E_MHAL_SCL_INPUT_PORT) ? 0x11 : 0;
        u32CrcInfoSel = 1;
    }
    else if (pstCtx->astHalPipeRes[enPortId].stAttr.eCrc == E_MHAL_SCL_CRC_AFTER_FRM)
    {
        u32CrcVal     = (enPortId == E_MHAL_SCL_INPUT_PORT) ? 0x11 : 0;
        u32CrcInfoSel = 2;
    }
    else
    {
        u32CrcVal     = 0x10;
        u32CrcInfoSel = 3;
    }

    for (u16Plane = 0; u16Plane < pstCtx->astHalPipeRes[enPortId].u16Plane; u16Plane++)
    {
        u32Reg = CHIP_DMA_REG(enPortId, u16Plane, 0x18);
        u16Val = u32CrcVal << 8;
        u16Msk = 0x3F00;
        HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

        u32Reg = CHIP_DMA_REG(enPortId, u16Plane, 0x28);
        u16Val = u32CrcInfoSel;
        u16Msk = 0x3;
        HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);
    }
}

static void _HAL_SCL_CHIP_SetSize(MHalSclDmaPort_e enPortId, MI_U16 u16BlockIdx, MI_SCL_IMPL_ChnRes_t *pstCtx,
                                  HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U16                   u16W = pstCtx->astHalPipeRes[enPortId].stAttr.stSize.u16Width;
    MI_U16                   u16H = pstCtx->astHalPipeRes[enPortId].stAttr.stSize.u16Height;
    MI_U16                   u16X = pstCtx->astHalPipeRes[enPortId].stAttr.u16HStart;
    MI_U16                   u16Val;
    MI_U16                   u16Msk;
    MI_U32                   u32RegW;
    MI_U32                   u32RegH;
    MI_U32                   u32RegPix;
    MI_U32                   u32RegX;
    MI_U32                   u32RegWMsk   = 0x1FFF;
    MI_U32                   u32RegHMsk   = 0xFFFF;
    MI_U32                   u32RegPixMsk = 0xFFFF;
    MI_U16                   u16Pix;
    MI_U16                   u16FinalW;
    MI_U16                   u16FinalH;
    MI_U16                   u16DivW = 0;
    MI_U16                   u16DivH = 0;
    MI_U16                   u16Plane;
    MI_SCL_IMPL_ChnDbgInfo_t *pstChnDbgInfo = &pstCtx->stChnDbgInfo;

    if (u16BlockIdx < CHIP_BLOCK_MAX_NUM)
    {
        MI_SCL_IMPL_BlockCfg_t *pstBlockCfg;

        if (enPortId == E_MHAL_SCL_INPUT_PORT)
        {
            MHalSclDmaPort_e eBlockPort;

            for (eBlockPort = E_MHAL_SCL_OUTPUT_PORT0; eBlockPort < E_MHAL_SCL_PORT_MAX; eBlockPort++)
            {
                if ((pstCtx->stHalTopRes.eOutMode & (1 << eBlockPort))
                    && pstCtx->pstSclOutBuffConfig->stCfg[eBlockPort].bEn)
                {
                    break;
                }
            }
            if (eBlockPort == E_MHAL_SCL_PORT_MAX)
            {
                DBG_WRN(2281, "can't find block port!\n");
                return;
            }
            pstBlockCfg = &pstCtx->astBlockCfg[eBlockPort];
            u16W        = pstBlockCfg->astBlkInfo[u16BlockIdx].u16RdmaWidth;
            u16H        = pstBlockCfg->astBlkInfo[u16BlockIdx].u16RdmaHeight;
            BLK_DBG(2287, "block[%d],rdma w=%d,h=%d\n", u16BlockIdx, u16W, u16H);
        }
        else
        {
            pstBlockCfg = &pstCtx->astBlockCfg[enPortId];
            u16W        = pstBlockCfg->astBlkInfo[u16BlockIdx].u16WdmaWidth;
            u16H        = pstBlockCfg->astBlkInfo[u16BlockIdx].u16WdmaHeight;
            BLK_DBG(2294, "block[%d],wdma w=%d,h=%d\n", u16BlockIdx, u16W, u16H);
        }
        u16X = 0;
    }

    if (enPortId != E_MHAL_SCL_INPUT_PORT)
    {
        u32RegX = CHIP_WDMA_REG(enPortId, 0, 0x2E);
        u16Val  = pstCtx->astHalPipeRes[enPortId].stAttr.bByteWriteEn ? 0x80 : 0;
        u16Msk  = 0x80;
        HAL_SCL_UTILITY_W2BMsk(u32RegX, u16Val, u16Msk, pstCtx, enRegMd);

        u16Val = u16X;
        u16Msk = 0x1F;
        HAL_SCL_UTILITY_W2BMsk(u32RegX, u16Val, u16Msk, pstCtx, enRegMd);
    }

    for (u16Plane = 0; u16Plane < pstCtx->astHalPipeRes[enPortId].u16Plane; u16Plane++)
    {
        _HAL_SCL_CHIP_Get128BitsDiv(pstCtx->astHalPipeRes[enPortId].stAttr.eFormat, u16Plane, &u16DivW, &u16DivH);
        if (u16DivW == 0 || u16DivH == 0)
        {
            DBG_ERR(2314, "u16DivW or u16DivH is 0\n", u16DivW, u16DivH);
            return;
        }

        if (pstCtx->astHalPipeRes[enPortId].stAttr.eCompress == E_MI_SYS_COMPRESS_MODE_TO_6BIT)
        {
            u16FinalW = (u16W + u16DivW * 4 - 1) / (u16DivW * 4) * 3;
        }
        else
        {
            u16FinalW = CHIP_ALIGN_UP(u16X + u16W, CHIP_W_ALIGN(pstCtx->astHalPipeRes[enPortId].stAttr.eFormat)) / u16DivW;
        }

        if (pstCtx->astHalPipeRes[enPortId].stAttr.eCompress == E_MI_SYS_COMPRESS_MODE_IFC)
        {
            u16FinalH = (CHIP_ALIGN_UP(u16H, CHIP_IFC_H_ALIGN(pstCtx->astHalPipeRes[enPortId].stAttr.eFormat)) + u16DivH - 1) / u16DivH;
        }
        else
        {
            u16FinalH = (u16H + u16DivH - 1) / u16DivH;
        }

        if (CHIP_IS_PLANAR(pstCtx->astHalPipeRes[enPortId].stAttr.eFormat) && (u16Plane == 1 || u16Plane == 2))
        {
            u16Pix = u16W / 2;
        }
        else
        {
            u16Pix = u16W;
        }

        u32RegW   = CHIP_DMA_REG(enPortId, u16Plane, 0x04);
        u32RegH   = CHIP_DMA_REG(enPortId, u16Plane, 0x06);
        u32RegPix = CHIP_DMA_REG(enPortId, u16Plane, 0x0A);
        HAL_SCL_UTILITY_W2BMsk(u32RegW, u16FinalW, u32RegWMsk, pstCtx, enRegMd);
        HAL_SCL_UTILITY_W2BMsk(u32RegH, u16FinalH, u32RegHMsk, pstCtx, enRegMd);
        HAL_SCL_UTILITY_W2BMsk(u32RegPix, u16Pix, u32RegPixMsk, pstCtx, enRegMd);
    }

    if (pstCtx->astHalPipeRes[enPortId].stAttr.eCompress == E_MI_SYS_COMPRESS_MODE_IFC)
    {
        _HAL_SCL_CHIP_SetIfcSize(enPortId, pstCtx, enRegMd);
    }
}

static void _HAL_SCL_CHIP_SetHvspMode(MHalSclDmaPort_e enPortId, MHALSclHvspColorType_e enColor,
                                      MHALSclHvspSramDumpType_e enType, MI_SCL_IMPL_ChnRes_t *pstCtx,
                                      HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U32 u32RegMd;
    MI_U32 u32RegEn;
    MI_U32 u32RegSel;
    MI_U16 u16ValMd;
    MI_U16 u16ValEn;
    MI_U16 u16ValSel;
    MI_U16 u16MskMd;
    MI_U16 u16MskEn;
    MI_U16 u16MskSel;

    if (enColor == E_MHAL_SCL_HVSP_COLOR_Y && enType == E_MHAL_SCL_HVSP_SRAM_DUMP_0_H)
    {
        u32RegMd  = 0x121E16 + enPortId * 0x100;
        u16MskMd  = 0x1;
        u16ValMd  = pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.bHvspHEn ? 0x1 : 0;
        u32RegEn  = 0x121E16 + enPortId * 0x100;
        u16MskEn  = 0x40;
        u16ValEn  = pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.bHvspHBicubicEn ? 0x40 : 0;
        u32RegSel = 0x121E16 + enPortId * 0x100;
        u16MskSel = 0x80;
        u16ValSel = 0;
    }
    else if (enColor == E_MHAL_SCL_HVSP_COLOR_Y && enType == E_MHAL_SCL_HVSP_SRAM_DUMP_0_V)
    {
        u32RegMd  = 0x121E16 + enPortId * 0x100;
        u16MskMd  = 0x100;
        u16ValMd  = pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.bHvspVEn ? 0x100 : 0;
        u32RegEn  = 0x121E16 + enPortId * 0x100;
        u16MskEn  = 0x4000;
        u16ValEn  = pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.bHvspVBicubicEn ? 0x4000 : 0;
        u32RegSel = 0x121E16 + enPortId * 0x100;
        u16MskSel = 0x8000;
        u16ValSel = 0;
    }
    else if (enColor != E_MHAL_SCL_HVSP_COLOR_Y && enType == E_MHAL_SCL_HVSP_SRAM_DUMP_0_H)
    {
        u32RegMd  = 0x121E16 + enPortId * 0x100;
        u16MskMd  = 0xE;
        u16ValMd  = pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.bHvspHEn ? 0x2 : 0;
        u32RegEn  = 0x121E16 + enPortId * 0x100;
        u16MskEn  = 0x10;
        u16ValEn  = 0;
        u32RegSel = 0x121E16 + enPortId * 0x100;
        u16MskSel = 0x20;
        u16ValSel = 0;
    }
    else
    {
        u32RegMd  = 0x121E16 + enPortId * 0x100;
        u16MskMd  = 0x600;
        u16ValMd  = pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.bHvspVEn ? 0x200 : 0;
        u32RegEn  = 0x121E16 + enPortId * 0x100;
        u16MskEn  = 0x1000;
        u16ValEn  = 0;
        u32RegSel = 0x121E16 + enPortId * 0x100;
        u16MskSel = 0x2000;
        u16ValSel = 0;
    }

    HAL_SCL_UTILITY_W2BMsk(u32RegMd, u16ValMd, u16MskMd, pstCtx, enRegMd);
    HAL_SCL_UTILITY_W2BMsk(u32RegEn, u16ValEn, u16MskEn, pstCtx, enRegMd);
    HAL_SCL_UTILITY_W2BMsk(u32RegSel, u16ValSel, u16MskSel, pstCtx, enRegMd);
}

static void _HAL_SCL_CHIP_SetHvspFactor(MHalSclDmaPort_e enPortId, MHALSclHvspSramDumpType_e enType, MI_U32 u32IniFac,
                                        MI_SCL_IMPL_ChnRes_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U32 u32RegFacL;
    MI_U16 u16MskFacL = 0xFFFF;
    MI_U32 u32RegFacH;
    MI_U16 u16MskFacH = 0xFF;
    MI_U32 u32RegIniL;
    MI_U16 u16MskIniL = 0xFFFF;
    MI_U32 u32RegIniH;
    MI_U16 u16MskIniH = 0xFF;
    MI_U32 u32Ratio;

    if (enType == E_MHAL_SCL_HVSP_SRAM_DUMP_0_H)
    {
        u32RegFacL = 0x121E0E + enPortId * 0x100;
        u32RegFacH = 0x121E10 + enPortId * 0x100;
        u32RegIniL = 0x121E02 + enPortId * 0x100;
        u32RegIniH = 0x121E04 + enPortId * 0x100;
        u32Ratio   = pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.u32HvspHRatio;
    }
    else
    {
        u32RegFacL = 0x121E12 + enPortId * 0x100;
        u32RegFacH = 0x121E14 + enPortId * 0x100;
        u32RegIniL = 0x121E06 + enPortId * 0x100;
        u32RegIniH = 0x121E08 + enPortId * 0x100;
        u32Ratio   = pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.u32HvspVRatio;
    }

    HAL_SCL_UTILITY_W2BMsk(u32RegFacL, u32Ratio & 0xFFFF, u16MskFacL, pstCtx, enRegMd);
    HAL_SCL_UTILITY_W2BMsk(u32RegFacH, u32Ratio >> 16, u16MskFacH, pstCtx, enRegMd);
    HAL_SCL_UTILITY_W2BMsk(u32RegIniL, u32IniFac & 0xFFFF, u16MskIniL, pstCtx, enRegMd);
    HAL_SCL_UTILITY_W2BMsk(u32RegIniH, u32IniFac >> 16, u16MskIniH, pstCtx, enRegMd);
}

#define BLK_INFO (pstBlockCfg->astBlkInfo[u16BlockIdx])
#define BLK_CROP_W (BLK_INFO.stPortCrop.u16Width - BLK_INFO.stPortCrop.u16X + 1)
#define BLK_CROP_H (BLK_INFO.stPortCrop.u16Height - BLK_INFO.stPortCrop.u16Y + 1)

static void _HAL_SCL_CHIP_SetCropCfg(MHalSclDmaPort_e enPortId, MI_U16 u16BlockIdx, MI_SCL_IMPL_ChnRes_t *pstCtx,
                                     HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U32                    u32Reg;
    MI_U16                    u16Val;
    MI_U16                    u16Msk;
    MI_SCL_IMPL_ChnDbgInfo_t *pstChnDbgInfo = &pstCtx->stChnDbgInfo;
    MI_SCL_IMPL_BlockCfg_t *  pstBlockCfg   = &pstCtx->astBlockCfg[enPortId];
    MI_BOOL                   bCropEn;

    if (u16BlockIdx == CHIP_BLOCK_MAX_NUM)
    {
        bCropEn = pstCtx->astHalPipeRes[enPortId].stAttr.bCropEn;
    }
    else
    {
        bCropEn = (BLK_INFO.stPortCrop.u16X || BLK_INFO.stPortCrop.u16Y || BLK_INFO.stPortCrop.u16Width
                   || BLK_INFO.stPortCrop.u16Height)
                      ? TRUE
                      : FALSE;
        BLK_DBG(2516, "enPortId[%d] block[%d], crop in (%d,%d),crop out(%d,%d,%d,%d)\n", enPortId, u16BlockIdx,
                BLK_INFO.u16RdmaWidth, BLK_CROP_H, BLK_INFO.stPortCrop.u16X, BLK_INFO.stPortCrop.u16Y, BLK_CROP_W,
                BLK_CROP_H);
    }

    u32Reg = 0x121520 + enPortId * 0x100;
    u16Val = bCropEn ? 0x1 : 0;
    u16Msk = 0x1;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u32Reg = 0x121522 + enPortId * 0x100;
    u16Val = (u16BlockIdx == CHIP_BLOCK_MAX_NUM) ? pstCtx->astHalPipeRes[E_MHAL_SCL_INPUT_PORT].stAttr.stSize.u16Width
                                                 : BLK_INFO.u16RdmaWidth;
    u16Msk = 0xFFFF;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u32Reg = 0x121524 + enPortId * 0x100;
    u16Val = (u16BlockIdx == CHIP_BLOCK_MAX_NUM) ? pstCtx->astHalPipeRes[E_MHAL_SCL_INPUT_PORT].stAttr.stSize.u16Height
                                                 : BLK_CROP_H;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u32Reg = 0x121526 + enPortId * 0x100;
    u16Val = (u16BlockIdx == CHIP_BLOCK_MAX_NUM) ? pstCtx->astHalPipeRes[enPortId].stAttr.stPreCrop.u16X
                                                 : BLK_INFO.stPortCrop.u16X;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u32Reg = 0x121528 + enPortId * 0x100;
    u16Val = (u16BlockIdx == CHIP_BLOCK_MAX_NUM) ? pstCtx->astHalPipeRes[enPortId].stAttr.stPreCrop.u16Width : BLK_CROP_W;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u32Reg = 0x12152A + enPortId * 0x100;
    u16Val = (u16BlockIdx == CHIP_BLOCK_MAX_NUM) ? pstCtx->astHalPipeRes[enPortId].stAttr.stPreCrop.u16Y
                                                 : BLK_INFO.stPortCrop.u16Y;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u32Reg = 0x12152C + enPortId * 0x100;
    u16Val = (u16BlockIdx == CHIP_BLOCK_MAX_NUM) ? pstCtx->astHalPipeRes[enPortId].stAttr.stPreCrop.u16Height : BLK_CROP_H;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u32Reg = 0x121520 + enPortId * 0x100;
    u16Val = 0x30;
    u16Msk = 0x30;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);
}

static void _HAL_SCL_CHIP_SetDdaCfg(MHalSclDmaPort_e enPortId, MI_U16 u16BlockIdx, MI_SCL_IMPL_ChnRes_t *pstCtx,
                                    HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U32                    u32Reg;
    MI_U16                    u16Val;
    MI_U16                    u16Msk;
    MI_SCL_IMPL_ChnDbgInfo_t *pstChnDbgInfo = &pstCtx->stChnDbgInfo;
    MI_SCL_IMPL_BlockCfg_t *  pstBlockCfg   = &pstCtx->astBlockCfg[enPortId];
    MI_U16                    u16DdaInW     = (u16BlockIdx == CHIP_BLOCK_MAX_NUM) ? pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.u16DdaInW
                                                                                  : BLK_INFO.u16DdaInWidth;
    MI_U16                    u16DdaInH     = (u16BlockIdx == CHIP_BLOCK_MAX_NUM) ? pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.u16DdaInH
                                                                                  : BLK_INFO.u16DdaInHeight;
    MI_U16                    u16DdaOutW    = (u16BlockIdx == CHIP_BLOCK_MAX_NUM) ? pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.u16DdaOutW
                                                                                  : BLK_INFO.u16DdaOutWidth;
    MI_U16                    u16DdaOutH    = (u16BlockIdx == CHIP_BLOCK_MAX_NUM) ? pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.u16DdaOutH
                                                                                  : BLK_INFO.u16DdaOutHeight;
    MI_BOOL                   bDdaLineBufMd = pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.bDdaLineBufMd;

    if (u16BlockIdx < CHIP_BLOCK_MAX_NUM)
    {
        BLK_DBG(2605,
                "enPortId[%d] block[%d], DdaIn (%d,%d),Ddaout (%d,%d),h_ratio [%d],h_ini_factor [%d],v_ini_factor [%d],\n",
                enPortId, u16BlockIdx, BLK_CROP_W, BLK_CROP_W, u16DdaOutW, u16DdaOutH,
                (MI_U16)(((MI_U64)pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.u16DdaOutW * 4096
                          + pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.u16DdaInW - 1)
                         / (MI_U64)pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.u16DdaInW),
                BLK_INFO.u16DdaIniFactorHo, BLK_INFO.u16DdaIniFactorVe);
    }

    u32Reg = 0x121EC0 + enPortId * 0x100;
    u16Val = (u16DdaInW != u16DdaOutW) ? 0x8000 : 0;
    u16Msk = 0x8000;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u16Val = ((MI_U64)pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.u16DdaOutW * 4096
              + pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.u16DdaInW - 1)
             / (MI_U64)pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.u16DdaInW;
    u16Msk = 0x1FFF;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u32Reg = 0x121ED6 + enPortId * 0x100;
    u16Val = (u16BlockIdx == CHIP_BLOCK_MAX_NUM) ? 0 : BLK_INFO.u16DdaIniFactorHo;
    u16Msk = 0xFFF;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u32Reg = 0x121EC2 + enPortId * 0x100;
    u16Val = (u16DdaInH != u16DdaOutH) ? 0x8000 : 0;
    u16Msk = 0x8000;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u16Val = ((MI_U64)pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.u16DdaOutH * 4096
              + pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.u16DdaInH - 1)
             / (MI_U64)pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.u16DdaInH;
    u16Msk = 0x1FFF;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u32Reg = 0x121ED8 + enPortId * 0x100;
    u16Val = (u16BlockIdx == CHIP_BLOCK_MAX_NUM) ? 0 : BLK_INFO.u16DdaIniFactorVe;
    u16Msk = 0xFFF;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u32Reg = 0x121EC4 + enPortId * 0x100;
    u16Val = (u16BlockIdx == CHIP_BLOCK_MAX_NUM) ? u16DdaInW : BLK_CROP_W;
    u16Msk = 0xFFFF;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u32Reg = 0x121EC6 + enPortId * 0x100;
    u16Val = (u16BlockIdx == CHIP_BLOCK_MAX_NUM) ? u16DdaInH : BLK_CROP_H;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u32Reg = 0x121EC8 + enPortId * 0x100;
    u16Val = u16DdaOutW;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u32Reg = 0x121ECA + enPortId * 0x100;
    u16Val = u16DdaOutH;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u32Reg = 0x121EC2 + enPortId * 0x100;
    u16Val = bDdaLineBufMd ? 0x2000 : 0;
    u16Msk = 0x2000;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);
}

static void _HAL_SCL_CHIP_SetHvspCfg(MHalSclDmaPort_e enPortId, MI_U16 u16BlockIdx, MI_SCL_IMPL_ChnRes_t *pstCtx,
                                     HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U32                    u32Reg;
    MI_U16                    u16Val;
    MI_U16                    u16Msk;
    MI_SCL_IMPL_BlockCfg_t *  pstBlockCfg   = &pstCtx->astBlockCfg[enPortId];
    MI_SCL_IMPL_ChnDbgInfo_t *pstChnDbgInfo = &pstCtx->stChnDbgInfo;

    if (u16BlockIdx < CHIP_BLOCK_MAX_NUM)
    {
        BLK_DBG(2693,
                "enPortId[%d] block[%d], HvspIn (%d,%d),HVspout (%d,%d),h_ini_factor [%d],v_ini_factor [%d],\n",
                enPortId, u16BlockIdx, BLK_CROP_W, BLK_CROP_H, BLK_INFO.u16HvspOutWidth, BLK_INFO.u16HvspOutHeight,
                BLK_INFO.u32HvspIniFactorHo, BLK_INFO.u32HvspIniFactorVe);
    }

    u32Reg = 0x121E10 + enPortId * 0x100;
    u16Val = pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.bHvspHEn ? 0x100 : 0;
    u16Msk = 0x100;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u32Reg = 0x121E14 + enPortId * 0x100;
    u16Val = pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.bHvspVEn ? 0x100 : 0;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    _HAL_SCL_CHIP_SetHvspMode(enPortId, E_MHAL_SCL_HVSP_COLOR_Y, E_MHAL_SCL_HVSP_SRAM_DUMP_0_H, pstCtx, enRegMd);
    _HAL_SCL_CHIP_SetHvspMode(enPortId, E_MHAL_SCL_HVSP_COLOR_C, E_MHAL_SCL_HVSP_SRAM_DUMP_0_H, pstCtx, enRegMd);
    _HAL_SCL_CHIP_SetHvspMode(enPortId, E_MHAL_SCL_HVSP_COLOR_Y, E_MHAL_SCL_HVSP_SRAM_DUMP_0_V, pstCtx, enRegMd);
    _HAL_SCL_CHIP_SetHvspMode(enPortId, E_MHAL_SCL_HVSP_COLOR_C, E_MHAL_SCL_HVSP_SRAM_DUMP_0_V, pstCtx, enRegMd);

    u32Reg = 0x121E18 + enPortId * 0x100;
    u16Val = pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.bHvspHEn ? 0x200 : 0;
    u16Msk = 0x200;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u16Val = pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.bHvspHEn ? 0x100 : 0;
    u16Msk = 0x100;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u16Val = pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.bHvspVEn ? 0x800 : 0;
    u16Msk = 0x800;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u16Val = pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.bHvspVEn ? 0x400 : 0;
    u16Msk = 0x400;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u32Reg = 0x121E1E + enPortId * 0x100;
    u16Val = pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.bHvspHFixedTblEn ? 0x80 : 0;
    u16Msk = 0x80;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u16Val = pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.bHvspHFixedTblEn
                 ? (pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.u8HvspHFixedTblId << 4)
                 : 0;
    u16Msk = 0x70;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u16Val = pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.bHvspVFixedTblEn ? 0x8000 : 0;
    u16Msk = 0x8000;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u16Val = pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.bHvspVFixedTblEn
                 ? (pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.u8HvspVFixedTblId << 12)
                 : 0;
    u16Msk = 0x7000;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    if (u16BlockIdx == CHIP_BLOCK_MAX_NUM)
    {
        MI_U32 u32Ratio;
        MI_U32 u32IniFac;

        u32Ratio  = pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.u32HvspHRatio;
        u32IniFac = (u32Ratio > CHIP_HVSP_RATIO_1X) ? (u32Ratio / 2 - CHIP_HVSP_RATIO_1X / 2) : 0;
        _HAL_SCL_CHIP_SetHvspFactor(enPortId, E_MHAL_SCL_HVSP_SRAM_DUMP_0_H, u32IniFac, pstCtx, enRegMd);
        u32Ratio  = pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.u32HvspVRatio;
        u32IniFac = (u32Ratio > CHIP_HVSP_RATIO_1X) ? (u32Ratio / 2 - CHIP_HVSP_RATIO_1X / 2) : 0;
        _HAL_SCL_CHIP_SetHvspFactor(enPortId, E_MHAL_SCL_HVSP_SRAM_DUMP_0_V, u32IniFac, pstCtx, enRegMd);
    }
    else
    {
        _HAL_SCL_CHIP_SetHvspFactor(enPortId, E_MHAL_SCL_HVSP_SRAM_DUMP_0_H, BLK_INFO.u32HvspIniFactorHo, pstCtx, enRegMd);
        _HAL_SCL_CHIP_SetHvspFactor(enPortId, E_MHAL_SCL_HVSP_SRAM_DUMP_0_V, BLK_INFO.u32HvspIniFactorVe, pstCtx, enRegMd);
    }

    u32Reg = 0x121E10 + enPortId * 0x100;
    u16Val = pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.bHvspBypassEn ? 0x8000 : 0;
    u16Msk = 0x8000;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u16Val = pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.bVspBypassEn ? 0x1000 : 0;
    u16Msk = 0x1000;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u32Reg = 0x121E16 + enPortId * 0x100;
    u16Val = pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.bLineBufMd ? 0x800 : 0;
    u16Msk = 0x800;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u32Reg = 0x121E40 + enPortId * 0x100;
    u16Val = (u16BlockIdx == CHIP_BLOCK_MAX_NUM) ? pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.u16DdaOutW : BLK_CROP_W;
    u16Msk = 0xFFFF;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u32Reg = 0x121E42 + enPortId * 0x100;
    u16Val = (u16BlockIdx == CHIP_BLOCK_MAX_NUM) ? pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.u16DdaOutH : BLK_CROP_H;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u32Reg = 0x121E44 + enPortId * 0x100;
    u16Val = (u16BlockIdx == CHIP_BLOCK_MAX_NUM) ? pstCtx->astHalPipeRes[enPortId].stAttr.stSize.u16Width
                                                 : BLK_INFO.u16HvspOutWidth;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u32Reg = 0x121E46 + enPortId * 0x100;
    u16Val = (u16BlockIdx == CHIP_BLOCK_MAX_NUM) ? pstCtx->astHalPipeRes[enPortId].stAttr.stSize.u16Height
                                                 : BLK_INFO.u16HvspOutHeight;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u32Reg = 0x121E50 + enPortId * 0x100;
    u16Val = 0x1;
    u16Msk = 0x1;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);
}

static void _HAL_SCL_CHIP_SetBufCfg(MHalSclDmaPort_e enPortId, MI_U16 u16BlockIdx, MI_SCL_IMPL_ChnRes_t *pstCtx,
                                    HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U16                    u16Plane;
    MI_U32                    u32RegAdr0L;
    MI_U16                    u16MskAdr0L = 0xFFFF;
    MI_U32                    u32RegAdr0H;
    MI_U16                    u16MskAdr0H = 0xFFFF;
    MI_U32                    u32RegAdr1L;
    MI_U16                    u16MskAdr1L = 0xFFFF;
    MI_U32                    u32RegAdr1H;
    MI_U16                    u16MskAdr1H = 0xFFFF;
    MI_U32                    u32ValAddr;
    MI_U32                    u32RegPitch;
    MI_U16                    u16ValPitch;
    MI_U16                    u16MskPitch   = 0x7FFF;
    MI_U16                    u16DivW       = 0;
    MI_U16                    u16DivH       = 0;
    MI_SCL_IMPL_ChnDbgInfo_t *pstChnDbgInfo = &pstCtx->stChnDbgInfo;
    MI_SCL_IMPL_BlockCfg_t *  pstBlockCfg   = NULL;

    if (u16BlockIdx < CHIP_BLOCK_MAX_NUM)
    {
        if (enPortId == E_MHAL_SCL_INPUT_PORT)
        {
            MHalSclDmaPort_e eBlockPort;

            for (eBlockPort = E_MHAL_SCL_OUTPUT_PORT0; eBlockPort < E_MHAL_SCL_PORT_MAX; eBlockPort++)
            {
                if ((pstCtx->stHalTopRes.eOutMode & (1 << eBlockPort))
                    && pstCtx->pstSclOutBuffConfig->stCfg[eBlockPort].bEn)
                {
                    break;
                }
            }
            if (eBlockPort == E_MHAL_SCL_PORT_MAX)
            {
                DBG_WRN(2887, "can't find block port!\n");
                return;
            }
            pstBlockCfg = &pstCtx->astBlockCfg[eBlockPort];
        }
        else
        {
            pstBlockCfg = &pstCtx->astBlockCfg[enPortId];
        }
    }

    for (u16Plane = 0; u16Plane < pstCtx->astHalPipeRes[enPortId].u16Plane; u16Plane++)
    {
        u32RegAdr0L = CHIP_DMA_REG(enPortId, u16Plane, 0x0C);
        u32RegAdr0H = CHIP_DMA_REG(enPortId, u16Plane, 0x0E);
        u32RegAdr1L = CHIP_DMA_REG(enPortId, u16Plane, 0x10);
        u32RegAdr1H = CHIP_DMA_REG(enPortId, u16Plane, 0x12);
        u32RegPitch = CHIP_DMA_REG(enPortId, u16Plane, 0x08);

        if (u16BlockIdx == CHIP_BLOCK_MAX_NUM)
        {
            u32ValAddr = pstCtx->pstSclOutBuffConfig->stCfg[enPortId].stBufferInfo.u64PhyAddr[u16Plane] >> 4;
        }
        else if (enPortId == E_MHAL_SCL_INPUT_PORT)
        {
            u32ValAddr = (pstCtx->pstSclOutBuffConfig->stCfg[enPortId].stBufferInfo.u64PhyAddr[u16Plane] >> 4)
                         + BLK_INFO.u32RdmaStartAddrOffset[u16Plane];
            BLK_DBG(2943, "block[%d],plane[%d],rdma addroffset=0x%x\n", u16BlockIdx, u16Plane,
                    BLK_INFO.u32RdmaStartAddrOffset[u16Plane]);
        }
        else
        {
            u32ValAddr = (pstCtx->pstSclOutBuffConfig->stCfg[enPortId].stBufferInfo.u64PhyAddr[u16Plane] >> 4)
                         + BLK_INFO.u32WdmaStartAddrOffset[u16Plane];
            BLK_DBG(2951, "block[%d],plane[%d],wdma addroffset=0x%x\n", u16BlockIdx, u16Plane,
                    BLK_INFO.u32WdmaStartAddrOffset[u16Plane]);
        }

        _HAL_SCL_CHIP_Get128BitsDiv(pstCtx->astHalPipeRes[enPortId].stAttr.eFormat, u16Plane, &u16DivW, &u16DivH);
        if (u16DivW == 0 || u16DivH == 0)
        {
            return;
        }
        u16ValPitch = pstCtx->astHalPipeRes[enPortId].stLineOffset.u16Val[u16Plane] / u16DivW;

        if (enPortId == E_MHAL_SCL_INPUT_PORT
            && pstCtx->astHalPipeRes[enPortId].stAttr.eFormat == E_MI_SYS_PIXEL_FRAME_GRAY8 && u16Plane == 1)
        {
            u32ValAddr  = pstCtx->pstSclOutBuffConfig->stCfg[enPortId].stBufferInfo.u64PhyAddr[0] >> 4;
            u16ValPitch = pstCtx->astHalPipeRes[enPortId].stLineOffset.u16Val[0] / u16DivW;
        }

        HAL_SCL_UTILITY_W2BMsk(u32RegAdr0L, u32ValAddr & 0xFFFF, u16MskAdr0L, pstCtx, enRegMd);
        HAL_SCL_UTILITY_W2BMsk(u32RegAdr0H, u32ValAddr >> 16, u16MskAdr0H, pstCtx, enRegMd);
        HAL_SCL_UTILITY_W2BMsk(u32RegAdr1L, u32ValAddr & 0xFFFF, u16MskAdr1L, pstCtx, enRegMd);
        HAL_SCL_UTILITY_W2BMsk(u32RegAdr1H, u32ValAddr >> 16, u16MskAdr1H, pstCtx, enRegMd);
        HAL_SCL_UTILITY_W2BMsk(u32RegPitch, u16ValPitch, u16MskPitch, pstCtx, enRegMd);
    }
}

static void _HAL_SCL_CHIP_SetVencHandshakeCfg(MHalSclDmaPort_e enPortId, MI_BOOL bEn, MI_SCL_IMPL_ChnRes_t *pstCtx,
                                              HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U32            u32Reg;
    MI_U16            u16Val;
    MI_U16            u16Msk;
    MI_U16            u16Plane;
    MI_U64            u64MRingBufSize[4];
    MI_U64            u64MRingBufEnd[4];
    MHalSclWDMAType_e enWdmaType = pstCtx ? pstCtx->astHalPipeRes[enPortId].stAttr.eWdmaType : E_MHAL_SCL_WDMA_TYPE_NORMAL;

    u32Reg = 0x121508 + enPortId * 0x100;
    u16Val = (enWdmaType == E_MHAL_SCL_WDMA_TYPE_HANDSHAKE_MULTI_RING && bEn)
                 ? (0x4 << pstCtx->astHalPipeRes[enPortId].stAttr.eEncDevNum)
                 : 0;
    u16Msk = 0xC;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u16Val = 0;
    u16Msk = 0x30;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    if (enWdmaType == E_MHAL_SCL_WDMA_TYPE_HANDSHAKE_MULTI_RING && bEn)
    {
        u32Reg = 0x12276E + enPortId * 0x100;
        u16Val = 0x100;
        u16Msk = 0x100;
        HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

        u16Val = (pstCtx->pstSclOutBuffConfig->stCfg[enPortId].stBufferInfo.u16FrameIdx << 4) & 0xF000;
        u16Msk = 0xF000;
        HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

        u32Reg = 0x1227D8 + enPortId * 0x100;
        u16Val = pstCtx->pstSclOutBuffConfig->stCfg[enPortId].stBufferInfo.u16FrameIdx & 0xFF;
        u16Msk = 0xFF;
        HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

        u32Reg = 0x122712 + enPortId * 0x100;
        u16Val = pstCtx->pstSclOutBuffConfig->stCfg[enPortId].stBufferInfo.u16GlobalIdx;
        u16Msk = 0x3FFF;
        HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

        u32Reg = 0x1227D8 + enPortId * 0x100;
        u16Val = pstCtx->pstSclOutBuffConfig->stCfg[enPortId].stBufferInfo.u16ChnIdx << 8;
        u16Msk = 0xFF00;
        HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

        u32Reg = 0x122704 + enPortId * 0x100;
        u16Val = 0x8000;
        u16Msk = 0x8000;
        HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

        u32Reg = 0x121508 + enPortId * 0x100;
        u16Val = 0x40;
        u16Msk = 0x40;
        HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

        u16Val = 0x10;
        u16Msk = 0x30;
        HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

        for (u16Plane = 0; u16Plane < pstCtx->astHalPipeRes[enPortId].u16Plane; u16Plane++)
        {
            u64MRingBufSize[u16Plane] =
                pstCtx->pstSclOutBuffConfig->stCfg[enPortId].stBufferInfo.u64PhyEndAddr[u16Plane]
                - pstCtx->pstSclOutBuffConfig->stCfg[enPortId].stBufferInfo.u64PhyAddr[u16Plane]
                + pstCtx->pstSclOutBuffConfig->stCfg[enPortId].stBufferInfo.u32StartMirrorAddrShift[u16Plane];
            u64MRingBufEnd[u16Plane] =
                pstCtx->pstSclOutBuffConfig->stCfg[enPortId].stBufferInfo.u64PhyEndAddr[u16Plane] - 1;
        }

        for (u16Plane = 0; u16Plane < pstCtx->astHalPipeRes[enPortId].u16Plane; u16Plane++)
        {
            MI_U32 u32StartMirrorAddrShift =
                pstCtx->pstSclOutBuffConfig->stCfg[enPortId].stBufferInfo.u32StartMirrorAddrShift[u16Plane]
                    ? pstCtx->pstSclOutBuffConfig->stCfg[enPortId].stBufferInfo.u32StartMirrorAddrShift[u16Plane] - 1
                    : 0;

            u32Reg = CHIP_WDMA_REG(enPortId, u16Plane, 0x32);
            u16Val = 0x8000;
            u16Msk = 0x8000;
            HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

            u32Reg = CHIP_WDMA_REG(enPortId, u16Plane, 0x34);
            u16Val = u32StartMirrorAddrShift >> 4;
            u16Msk = 0xFFFF;
            HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

            u32Reg = CHIP_WDMA_REG(enPortId, u16Plane, 0x36);
            u16Val = u32StartMirrorAddrShift >> 20;
            u16Msk = 0xFF;
            HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

            u32Reg = CHIP_WDMA_REG(enPortId, u16Plane, 0x30);
            u16Val = u64MRingBufSize[u16Plane] >> 4;
            u16Msk = 0xFFFF;
            HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

            u32Reg = CHIP_WDMA_REG(enPortId, u16Plane, 0x32);
            u16Val = u64MRingBufSize[u16Plane] >> 20;
            u16Msk = 0xFF;
            HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

            u32Reg = CHIP_WDMA_REG(enPortId, u16Plane, 0x38);
            u16Val = u64MRingBufEnd[u16Plane] >> 4;
            u16Msk = 0xFFFF;
            HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

            u32Reg = CHIP_WDMA_REG(enPortId, u16Plane, 0x3A);
            u16Val = u64MRingBufEnd[u16Plane] >> 20;
            HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);
        }
    }
    else
    {
        u32Reg = 0x122704 + enPortId * 0x100;
        u16Val = 0;
        u16Msk = 0x8000;
        HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

        for (u16Plane = 0; u16Plane < 4; u16Plane++)
        {
            u32Reg = CHIP_WDMA_REG(enPortId, u16Plane, 0x00);
            HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

            u32Reg = CHIP_WDMA_REG(enPortId, u16Plane, 0x32);
            HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);
        }
    }
}

static void _HAL_SCL_CHIP_SetJpeHandshakeCfg(MHalSclDmaPort_e enPortId, MI_BOOL bEn, MI_SCL_IMPL_ChnRes_t *pstCtx,
                                             HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U32            u32Reg = 0x121506 + enPortId * 0x100;
    MI_U16            u16Val;
    MI_U16            u16Msk;
    MI_U16            u16Plane;
    MI_U16            u16DivW = 0;
    MI_U16            u16DivH = 0;
    MI_U16            u16RingH;
    MHalSclWDMAType_e enWdmaType = pstCtx ? pstCtx->astHalPipeRes[enPortId].stAttr.eWdmaType : E_MHAL_SCL_WDMA_TYPE_NORMAL;

    if (enWdmaType == E_MHAL_SCL_WDMA_TYPE_HANDSHAKE_EMI_IMI && bEn)
    {
        u16Val = 0x4 << pstCtx->astHalPipeRes[enPortId].stAttr.eEncDevNum;
        u16Msk = 0xC;
        HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

        u16Val = 0x10;
        u16Msk = 0x10;
        HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

        u16Val = 0;
        u16Msk = 0x40;
        HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

        u32Reg = 0x12276E + enPortId * 0x100;
        u16Val = 0x100;
        u16Msk = 0x100;
        HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

        u16Val = pstCtx->pstSclOutBuffConfig->stCfg[enPortId].stBufferInfo.u16FrameIdx << 12;
        u16Msk = 0xF000;
        HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

        u16RingH = pstCtx->pstSclOutBuffConfig->stCfg[enPortId].stBufferInfo.u16RingBufHeight
                       ? pstCtx->pstSclOutBuffConfig->stCfg[enPortId].stBufferInfo.u16RingBufHeight
                       : 16;
        for (u16Plane = 0; u16Plane < pstCtx->astHalPipeRes[enPortId].u16Plane; u16Plane++)
        {
            u32Reg = CHIP_WDMA_REG(enPortId, u16Plane, 0x26);
            _HAL_SCL_CHIP_Get128BitsDiv(pstCtx->astHalPipeRes[enPortId].stAttr.eFormat, u16Plane, &u16DivW, &u16DivH);
            if (u16DivW == 0 || u16DivH == 0)
            {
                DBG_ERR(3226, "u16DivW or u16DivH is 0\n", u16DivW, u16DivH);
                return;
            }
            u16Val = u16RingH / u16DivH - 1;
            u16Msk = 0xFFFF;
            HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);
        }
    }
    else
    {
        u16Val = 0;
        u16Msk = 0xC;
        HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

        u16Msk = 0x10;
        HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

        u16Msk = 0x40;
        HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);
    }
}

static void _HAL_SCL_CHIP_SetRingBufMode(MHalSclDmaPort_e enPortId, MI_BOOL bEn, MI_SCL_IMPL_ChnRes_t *pstCtx,
                                         HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U32 u32RegBuf;
    MI_U16 u16ValBuf;
    MI_U16 u16MskBuf;
    MI_U16 u16Plane;

    for (u16Plane = 0; u16Plane < pstCtx->astHalPipeRes[enPortId].u16Plane; u16Plane++)
    {
        u32RegBuf = CHIP_DMA_REG(enPortId, u16Plane, 0x28);
        u16ValBuf = bEn ? 0x10 : 0;
        u16MskBuf = 0x30;
        HAL_SCL_UTILITY_W2BMsk(u32RegBuf, u16ValBuf, u16MskBuf, pstCtx, enRegMd);
    }
}

static void _HAL_SCL_CHIP_SetRingHoldExtMode(MHalSclDmaPort_e enPortId, MI_BOOL bEn, MI_SCL_IMPL_ChnRes_t *pstCtx,
                                             HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U32 u32RegExt;
    MI_U16 u16ValExt;
    MI_U16 u16MskExt;
    MI_U16 u16Plane;

    for (u16Plane = 0; u16Plane < pstCtx->astHalPipeRes[enPortId].u16Plane; u16Plane++)
    {
        u32RegExt = CHIP_WDMA_REG(enPortId, u16Plane, 0x28);
        u16ValExt = bEn ? 0x40 : 0;
        u16MskExt = 0xC0;
        HAL_SCL_UTILITY_W2BMsk(u32RegExt, u16ValExt, u16MskExt, pstCtx, enRegMd);
    }
}

static void _HAL_SCL_CHIP_SetRingEn(MHalSclDmaPort_e enPortId, MI_BOOL bEn, MI_SCL_IMPL_ChnRes_t *pstCtx,
                                    HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U32 u32Reg = 0x122704 + enPortId * 0x100;
    MI_U16 u16Val = bEn ? 0x100 : 0;
    MI_U16 u16Msk = 0x100;

    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);
}

static MI_U32 _HAL_SCL_CHIP_GetPatRegSettingMap(MI_U32 u32SclPatRegSetDfn, HAL_SCL_COMMON_InModeType_e eInMode)
{
    MI_U8  u8RegMd;
    MI_U32 u32PatReg;

    switch (eInMode)
    {
        case E_HAL_SCL_COMMON_INMODE_VIF:
            u8RegMd = 1;
            break;
        default:
            u8RegMd = 0;
            break;
    }

    switch (u32SclPatRegSetDfn)
    {
        case 0x121030:
            u32PatReg = (u8RegMd == 0) ? 0x121030 : (u8RegMd == 1) ? 0x125E10 : 0;
            break;
        case 0x121034:
            u32PatReg = (u8RegMd == 0) ? 0x121034 : (u8RegMd == 1) ? 0x125E14 : 0;
            break;
        case 0x121038:
            u32PatReg = (u8RegMd == 0) ? 0x121038 : (u8RegMd == 1) ? 0x125E18 : 0;
            break;
        case 0x121060:
            u32PatReg = (u8RegMd == 0) ? 0x121060 : (u8RegMd == 1) ? 0x125E20 : 0;
            break;
        case 0x121062:
            u32PatReg = (u8RegMd == 0) ? 0x121062 : (u8RegMd == 1) ? 0x125E22 : 0;
            break;
        case 0x121064:
            u32PatReg = (u8RegMd == 0) ? 0x121064 : (u8RegMd == 1) ? 0x125E24 : 0;
            break;
        case 0x121066:
            u32PatReg = (u8RegMd == 0) ? 0x121066 : (u8RegMd == 1) ? 0x125E26 : 0;
            break;
        case 0x121068:
            u32PatReg = (u8RegMd == 0) ? 0x121068 : (u8RegMd == 1) ? 0x125E28 : 0;
            break;
        case 0x12106A:
            u32PatReg = (u8RegMd == 0) ? 0x12106A : (u8RegMd == 1) ? 0x125E2A : 0;
            break;
        case 0x12106C:
            u32PatReg = (u8RegMd == 0) ? 0x12106C : (u8RegMd == 1) ? 0x125E2C : 0;
            break;
        case 0x12106E:
            u32PatReg = (u8RegMd == 0) ? 0x12106E : (u8RegMd == 1) ? 0x125E2E : 0;
            break;
        case 0x121072:
            u32PatReg = (u8RegMd == 0) ? 0x121072 : (u8RegMd == 1) ? 0x125E32 : 0;
            break;
        case 0x121074:
            u32PatReg = (u8RegMd == 0) ? 0x121074 : (u8RegMd == 1) ? 0x125E34 : 0;
            break;
        case 0x121076:
            u32PatReg = (u8RegMd == 0) ? 0x121076 : (u8RegMd == 1) ? 0x125E36 : 0;
            break;
        case 0x121078:
            u32PatReg = (u8RegMd == 0) ? 0x121078 : (u8RegMd == 1) ? 0x125E38 : 0;
            break;
        case 0x12107A:
            u32PatReg = (u8RegMd == 0) ? 0x12107A : (u8RegMd == 1) ? 0x125E3A : 0;
            break;
        case 0x12107C:
            u32PatReg = (u8RegMd == 0) ? 0x12107C : (u8RegMd == 1) ? 0x125E3C : 0;
            break;
        case 0x12107E:
            u32PatReg = (u8RegMd == 0) ? 0x12107E : (u8RegMd == 1) ? 0x125E3E : 0;
            break;
        default:
            u32PatReg = (u8RegMd == 0) ? 0x121030 : (u8RegMd == 1) ? 0x121030 : 0;
            break;
    }
    u32PatReg += (eInMode == E_HAL_SCL_COMMON_INMODE_RDMA) ? 0x200 : 0;

    return u32PatReg;
}

#define CHIP_PAT_REG(u32Reg) _HAL_SCL_CHIP_GetPatRegSettingMap(u32Reg, pstCtx->stHalTopRes.eHalInMode)

static void _HAL_SCL_CHIP_SetPatTgEn(MI_SCL_IMPL_ChnRes_t *pstCtx, const MHalSclPatgenConfig_t *pPtgenCfg,
                                     HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_BOOL bTimeGen = (pPtgenCfg->eType == E_MHAL_SCL_PATGEN_TYPE_STATIC_TIMEGEN
                        || pPtgenCfg->eType == E_MHAL_SCL_PATGEN_TYPE_DYNAMIC_TIMEGEN)
                           ? TRUE
                           : FALSE;
    MI_BOOL bDynamic = (pPtgenCfg->eType == E_MHAL_SCL_PATGEN_TYPE_DYNAMIC
                        || pPtgenCfg->eType == E_MHAL_SCL_PATGEN_TYPE_DYNAMIC_TIMEGEN)
                           ? TRUE
                           : FALSE;
    MI_U16  u16Val;
    MI_U16  u16Msk;

    u16Val = pPtgenCfg->bEnable ? 0 : 0x4;
    u16Msk = 0x4;
    HAL_SCL_UTILITY_W2BMsk(CHIP_PAT_REG(0x121060), u16Val, u16Msk, pstCtx, enRegMd);

    u16Val = pPtgenCfg->bEnable ? 0x1 : 0;
    u16Msk = 0x1;
    HAL_SCL_UTILITY_W2BMsk(CHIP_PAT_REG(0x121030), u16Val, u16Msk, pstCtx, enRegMd);

    u16Val = pPtgenCfg->bEnable ? 0x2 : 0;
    u16Msk = 0x2;
    HAL_SCL_UTILITY_W2BMsk(CHIP_PAT_REG(0x121030), u16Val, u16Msk, pstCtx, enRegMd);

    u16Val = pPtgenCfg->bEnable ? 0x8000 : 0;
    u16Msk = 0x8000;
    HAL_SCL_UTILITY_W2BMsk(CHIP_PAT_REG(0x121030), u16Val, u16Msk, pstCtx, enRegMd);

    u16Val = pPtgenCfg->bEnable ? 0x10 : 0;
    u16Msk = 0x10;
    HAL_SCL_UTILITY_W2BMsk(CHIP_PAT_REG(0x121030), u16Val, u16Msk, pstCtx, enRegMd);

    u16Val = (bDynamic && pPtgenCfg->bEnable) ? 0x4 : 0;
    u16Msk = 0x4;
    HAL_SCL_UTILITY_W2BMsk(CHIP_PAT_REG(0x121030), u16Val, u16Msk, pstCtx, enRegMd);

    u16Val = (bTimeGen && pPtgenCfg->bEnable) ? 0x1 : 0;
    u16Msk = 0x1;
    HAL_SCL_UTILITY_W2BMsk(CHIP_PAT_REG(0x121060), u16Val, u16Msk, pstCtx, enRegMd);

    u16Val = pPtgenCfg->bEnable ? 0x1 : 0;
    u16Msk = 0x1;
    HAL_SCL_UTILITY_W2BMsk(CHIP_PAT_REG(0x121038), u16Val, u16Msk, pstCtx, enRegMd);
}

static void _HAL_SCL_CHIP_SetHandshakeCfg(MHalSclDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstCtx,
                                          HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    if (pstCtx->astHalPipeRes[enPortId].stAttr.eWdmaType == E_MHAL_SCL_WDMA_TYPE_HANDSHAKE_EMI_IMI)
    {
        _HAL_SCL_CHIP_SetRingBufMode(enPortId, TRUE, pstCtx, enRegMd);
    }
    else
    {
        _HAL_SCL_CHIP_SetRingBufMode(enPortId, FALSE, pstCtx, enRegMd);
    }

    if (pstCtx->astHalPipeRes[enPortId].stAttr.eWdmaType == E_MHAL_SCL_WDMA_TYPE_HANDSHAKE_EMI_IMI
        || pstCtx->astHalPipeRes[enPortId].stAttr.eWdmaType == E_MHAL_SCL_WDMA_TYPE_HANDSHAKE_MULTI_RING)
    {
        if (enPortId != E_MHAL_SCL_INPUT_PORT)
        {
            _HAL_SCL_CHIP_SetRingHoldExtMode(enPortId, TRUE, pstCtx, enRegMd);
        }
    }
    else
    {
        if (enPortId != E_MHAL_SCL_INPUT_PORT)
        {
            _HAL_SCL_CHIP_SetRingHoldExtMode(enPortId, FALSE, pstCtx, enRegMd);
        }
    }

    if (pstCtx->astHalPipeRes[enPortId].stAttr.eWdmaType == E_MHAL_SCL_WDMA_TYPE_HANDSHAKE_EMI_IMI)
    {
        if (enPortId != E_MHAL_SCL_INPUT_PORT)
        {
            _HAL_SCL_CHIP_SetRingEn(enPortId, TRUE, pstCtx, enRegMd);
        }
    }
    else
    {
        if (enPortId != E_MHAL_SCL_INPUT_PORT)
        {
            _HAL_SCL_CHIP_SetRingEn(enPortId, FALSE, pstCtx, enRegMd);
        }
    }

    if (enPortId != E_MHAL_SCL_INPUT_PORT)
    {
        _HAL_SCL_CHIP_SetVencHandshakeCfg(enPortId, TRUE, pstCtx, enRegMd);
        _HAL_SCL_CHIP_SetJpeHandshakeCfg(enPortId, TRUE, pstCtx, enRegMd);
    }
}

static void _HAL_SCL_CHIP_SetReqNumCfg(MHalSclDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstCtx,
                                       HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U32 u32ReqLen1 = 5;
    MI_U32 u32ReqTh1  = 0x37;
    MI_U32 u32ReqMax1 = 0x37;
    MI_U16 u16Plane;
    MI_U32 u32RegLen;
    MI_U16 u16ValLen;
    MI_U16 u16MskLen = 0x7000;
    MI_U16 u16SftLen = 12;
    MI_U32 u32RegTh;
    MI_U16 u16ValTh;
    MI_U16 u16MskTh = 0x1FF;
    MI_U16 u16SftTh = 0;
    MI_U32 u32RegMax;
    MI_U16 u16ValMax;
    MI_U16 u16MskMax = 0x1FF;
    MI_U16 u16SftMax = 0;

    if (!gp_stSclModDbgParams->pstModuleDbgAttr->bReqLen)
    {
        return;
    }

    if (pstCtx->astHalPipeRes[enPortId].stAttr.bMirror)
    {
        u32ReqLen1 = 0;
    }
    else if (pstCtx->astHalPipeRes[enPortId].stAttr.eCompress == E_MI_SYS_COMPRESS_MODE_IFC)
    {
        u32ReqLen1 = 4;
    }
    else if (pstCtx->astHalPipeRes[enPortId].stAttr.eFormat == E_MI_SYS_PIXEL_FRAME_YUV_TILE_420)
    {
        u32ReqLen1 = 4;
    }

    if (CHIP_IS_PLANAR(pstCtx->astHalPipeRes[enPortId].stAttr.eFormat))
    {
        u32ReqTh1  = 0x20;
        u32ReqMax1 = 0x20;
    }
    else if (pstCtx->astHalPipeRes[enPortId].stAttr.eFormat == E_MI_SYS_PIXEL_FRAME_YUV_TILE_420)
    {
        u32ReqTh1  = 0x10;
        u32ReqMax1 = 0x10;
    }

    for (u16Plane = 0; u16Plane < pstCtx->astHalPipeRes[enPortId].u16Plane; u16Plane++)
    {
        u32RegLen = CHIP_DMA_REG(enPortId, u16Plane, 0x14);
        u32RegTh  = CHIP_DMA_REG(enPortId, u16Plane, 0x14);
        u32RegMax = CHIP_DMA_REG(enPortId, u16Plane, 0x2C);
        u16ValLen = u32ReqLen1 << u16SftLen;
        u16ValTh  = u32ReqTh1 << u16SftTh;
        u16ValMax = u32ReqMax1 << u16SftMax;

        HAL_SCL_UTILITY_W2BMsk(u32RegLen, u16ValLen, u16MskLen, pstCtx, enRegMd);
        if (CHIP_IS_RDMA_MODE(pstCtx->stHalTopRes.eHalInMode))
        {
            HAL_SCL_UTILITY_W2BMsk(u32RegLen + 2, u16ValLen, u16MskLen, pstCtx, enRegMd);
        }
        HAL_SCL_UTILITY_W2BMsk(u32RegTh, u16ValTh, u16MskTh, pstCtx, enRegMd);
        HAL_SCL_UTILITY_W2BMsk(u32RegMax, u16ValMax, u16MskMax, pstCtx, enRegMd);
    }
}

static void _HAL_SCL_CHIP_SetProcessCfg(MHalSclDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstCtx,
                                        HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    _HAL_SCL_CHIP_SetBufCfg(enPortId, CHIP_BLOCK_MAX_NUM, pstCtx, enRegMd);
    _HAL_SCL_CHIP_SetHandshakeCfg(enPortId, pstCtx, enRegMd);
    _HAL_SCL_CHIP_SetReqNumCfg(enPortId, pstCtx, enRegMd);
}

static void _HAL_SCL_CHIP_SetSgwdmaTrig(MHalSclDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstCtx,
                                        HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U32 u32Reg;
    MI_U16 u16Val;
    MI_U16 u16Msk;
    MI_U16 u16Plane;

    for (u16Plane = 0; u16Plane < pstCtx->astHalPipeRes[enPortId].u16Plane; u16Plane++)
    {
        u32Reg = CHIP_WDMA_REG(enPortId, u16Plane, 0x00);
        if (pstCtx->astHalPipeRes[E_MHAL_SCL_OUTPUT_PORT4].stAttr.eWdmaType == E_MHAL_SCL_WDMA_TYPE_DISP)
        {
            u16Val = 0x1;
        }
        else
        {
            u16Val = pstCtx->pstSclOutBuffConfig->stCfg[enPortId].bEn ? 0x1 : 0;
        }
        u16Msk = 0x1;
        HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

        u16Val = pstCtx->pstSclOutBuffConfig->stCfg[enPortId].bEn ? 0x10 : 0;
        u16Msk = 0x10;
        HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);
    }

    u32Reg = 0x1227D6 + enPortId * 0x100;
    u16Val = pstCtx->pstSclOutBuffConfig->stCfg[enPortId].bEn ? 0x4 : 0;
    u16Msk = 0x4;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);
}

static void _HAL_SCL_CHIP_SetRdmaTrig(MI_SCL_IMPL_ChnRes_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U32 u32Reg = 0;
    MI_U16 u16Val = 0;
    MI_U16 u16Msk = 0;
    MI_U16 u16Plane;

    for (u16Plane = 0; u16Plane < pstCtx->astHalPipeRes[E_MHAL_SCL_INPUT_PORT].u16Plane; u16Plane++)
    {
        u32Reg = CHIP_RDMA_REG(u16Plane, 0x00);
        u16Val = 0x10;
        u16Msk = 0x10;
        HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);
    }

    if (pstCtx->stHalTopRes.eHalInMode == E_HAL_SCL_COMMON_INMODE_RDMA)
    {
        u32Reg = 0x1210A0;
        u16Val = 0x1;
        u16Msk = 0x1;
    }
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);
}

static void _HAL_SCL_CHIP_SetRealtimeHkEn(MI_BOOL bEn, MI_SCL_IMPL_ChnRes_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U32 u32Reg = 0;
    MI_U16 u16Val;
    MI_U16 u16Msk = 0;

    if (pstCtx->stHalTopRes.eHalInMode == E_HAL_SCL_COMMON_INMODE_ISP)
    {
        u32Reg = 0x121004;
        u16Msk = 0x8000;
    }
    else if (pstCtx->stHalTopRes.eHalInMode == E_HAL_SCL_COMMON_INMODE_VIF)
    {
        u32Reg = 0x121006;
        u16Msk = 0x8000;
    }
    u16Val = bEn ? u16Msk : 0;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);
}

static void _HAL_SCL_CHIP_SetMultiRingHwStartClear(MHalSclDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstCtx,
                                                   HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U32 u32Reg = 0x1227D6 + enPortId * 0x100;
    MI_U16 u16Val = 0x8;
    MI_U16 u16Msk = 0x8;

    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);
}

static void _HAL_SCL_CHIP_SetHvspFilterTbl(MI_U16 u16Port, MHALSclHvspSramDumpType_e enType, MI_SCL_IMPL_ChnRes_t *pstCtx,
                                           HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U16 u16Addr;
    MI_U16 u16Val;
    MI_U16 u16Cnt;
    MI_U16 u16Offset = 0;

    u16Addr = (enType >= E_MHAL_SCL_HVSP_SRAM_DUMP_0_H) ? CHIP_HVSP_TBL_NUM : 0;
    u16Val  = 0x1;
    HAL_SCL_UTILITY_W2BMsk(0x121E82 + u16Port * 0x100, u16Val, 0x1, pstCtx, enRegMd);
    for (u16Cnt = 0; u16Cnt < CHIP_HVSP_TBL_NUM; u16Cnt++)
    {
        MI_U16 u16Val0;
        MI_U16 u16Val1;
        MI_U16 u16Val2;

        HAL_SCL_UTILITY_W2BMsk(0x121E84 + u16Port * 0x100, u16Addr, 0xFF, pstCtx, enRegMd);
        u16Val0 = ((MI_U8 *)g_stSclModRes.apvFilterTbl[enType])[u16Offset]
                  | (((MI_U8 *)g_stSclModRes.apvFilterTbl[enType])[u16Offset + 1] << 8);
        HAL_SCL_UTILITY_W2BMsk(0x121E86 + u16Port * 0x100, u16Val0, 0xFFFF, pstCtx, enRegMd);
        u16Val1 = ((MI_U8 *)g_stSclModRes.apvFilterTbl[enType])[u16Offset + 2]
                  | (((MI_U8 *)g_stSclModRes.apvFilterTbl[enType])[u16Offset + 3] << 8);
        HAL_SCL_UTILITY_W2BMsk(0x121E88 + u16Port * 0x100, u16Val1, 0xFFFF, pstCtx, enRegMd);
        u16Val2 = ((MI_U8 *)g_stSclModRes.apvFilterTbl[enType])[u16Offset + 4];
        HAL_SCL_UTILITY_W2BMsk(0x121E8A + u16Port * 0x100, u16Val2, 0xFF, pstCtx, enRegMd);
        HAL_SCL_UTILITY_W2BMsk(0x121E82 + u16Port * 0x100, 0x300, 0x300, pstCtx, enRegMd);
        DBG_INFO(3780, "addr %x v12:0x%x v34:0x%x v5:0x%x\n", u16Addr, u16Val0, u16Val1, u16Val2);
        u16Addr++;
        u16Offset += 5;
    }
    HAL_SCL_UTILITY_W2BMsk(0x121E82 + u16Port * 0x100, 0, 0x1, pstCtx, enRegMd);
    HAL_SCL_UTILITY_RegFire(pstCtx, enRegMd);
}

static void _HAL_SCL_CHIP_SetHvspEngGate(MI_BOOL bEn, MHalSclDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstCtx,
                                         HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MHalSclDmaPort_e enLoopPortId;

    enPortId = (enPortId == E_MHAL_SCL_PORT_MAX)          ? E_MHAL_SCL_OUTPUT_PORT2
               : (enPortId >= E_MHAL_SCL_OUTPUT_PORT3) ? E_MHAL_SCL_OUTPUT_PORT0
                                                       : enPortId;
    for (enLoopPortId = E_MHAL_SCL_OUTPUT_PORT0; enLoopPortId <= enPortId; enLoopPortId++)
    {
        HAL_SCL_UTILITY_W2BMsk(0x121E00 + enLoopPortId * 0x100, bEn ? 0 : 0x1, 0x1, pstCtx, enRegMd);
        HAL_SCL_UTILITY_W2BMsk(0x121E00 + enLoopPortId * 0x100, bEn ? 0 : 0x2, 0x2, pstCtx, enRegMd);
        HAL_SCL_UTILITY_W2BMsk(0x121E00 + enLoopPortId * 0x100, bEn ? 0 : 0x4, 0x4, pstCtx, enRegMd);
        HAL_SCL_UTILITY_W2BMsk(0x121E00 + enLoopPortId * 0x100, bEn ? 0x10 : 0, 0x10, pstCtx, enRegMd);
    }
}

void HAL_SCL_CHIP_UpdateHvspSramTbl(MI_SCL_IMPL_ChnRes_t *pstCtx, MHalSclDmaPort_e enPortId, MI_U8 u8TblId,
                                    HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_SCL_IMPL_ModuleRes_t *pstModRes = &g_stSclModRes;

    if (pstModRes->au32FilterTblState[enPortId] & 0x2)
    {
        HAL_SCL_UTILITY_W2BMsk(0x121002, 0, 0xFFFF, pstCtx, enRegMd);
        _HAL_SCL_CHIP_SetHvspEngGate(FALSE, E_MHAL_SCL_PORT_MAX, pstCtx, enRegMd);
        _HAL_SCL_CHIP_SetHvspFilterTbl(enPortId, E_MHAL_SCL_HVSP_SRAM_DUMP_0_V + enPortId, pstCtx, enRegMd);
        _HAL_SCL_CHIP_SetHvspFilterTbl(enPortId, E_MHAL_SCL_HVSP_SRAM_DUMP_0_H + enPortId, pstCtx, enRegMd);
        _HAL_SCL_CHIP_SetHvspEngGate(TRUE, E_MHAL_SCL_PORT_MAX, pstCtx, enRegMd);
        if (pstCtx)
        {
            HAL_SCL_UTILITY_RegFire(pstCtx, enRegMd);
        }
    }
}

static void _HAL_SCL_CHIP_SetRegFlipBlockBase(MI_SCL_IMPL_ChnRes_t *pstCtx, MI_U16 u16BlockIdx,
                                              HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MHalSclDmaPort_e        enPortId;
    MI_BOOL                 bRdmaTrig       = FALSE;
    MI_U32                  u32WdmaTrigFlag = 0;
    MI_U32                  u32Reg;
    MI_U16                  u16Val;
    MI_SCL_IMPL_BlockCfg_t *pstBlockCfg;

    for (enPortId = E_MHAL_SCL_OUTPUT_PORT0; enPortId < E_MHAL_SCL_OUTPUT_PORT3; enPortId++)
    {
        if (pstCtx->stHalTopRes.eOutMode & (1 << enPortId))
        {
            HAL_SCL_CHIP_SetPortClkEn(enPortId, pstCtx->pstSclOutBuffConfig->stCfg[enPortId].bEn, pstCtx, enRegMd);
            if (CHIP_IS_RDMA_MODE(pstCtx->stHalTopRes.eHalInMode) && pstCtx->pstSclOutBuffConfig->stCfg[enPortId].bEn)
            {
                bRdmaTrig = TRUE;
            }
        }
    }
    if (CHIP_IS_RDMA_MODE(pstCtx->stHalTopRes.eHalInMode))
    {
        _HAL_SCL_CHIP_SetRdmaLiveClkEn(bRdmaTrig, pstCtx, enRegMd);
    }
    HAL_SCL_UTILITY_RegFire(pstCtx, enRegMd);

    for (enPortId = E_MHAL_SCL_OUTPUT_PORT0; enPortId < E_MHAL_SCL_OUTPUT_PORT3; enPortId++)
    {
        pstBlockCfg = &pstCtx->astBlockCfg[enPortId];
        if ((pstCtx->stHalTopRes.eOutMode & (1 << enPortId)) && u16BlockIdx < pstBlockCfg->u32BlockNum)
        {
            _HAL_SCL_CHIP_SetSize(E_MHAL_SCL_INPUT_PORT, u16BlockIdx, pstCtx, E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
            _HAL_SCL_CHIP_SetSize(enPortId, u16BlockIdx, pstCtx, E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
            _HAL_SCL_CHIP_SetCropCfg(enPortId, u16BlockIdx, pstCtx, E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
            _HAL_SCL_CHIP_SetDdaCfg(enPortId, u16BlockIdx, pstCtx, E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
            _HAL_SCL_CHIP_SetHvspCfg(enPortId, u16BlockIdx, pstCtx, E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
            _HAL_SCL_CHIP_SetBufCfg(enPortId, u16BlockIdx, pstCtx, E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
            _HAL_SCL_CHIP_SetBufCfg(E_MHAL_SCL_INPUT_PORT, u16BlockIdx, pstCtx, E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
        }
    }
    HAL_SCL_UTILITY_RegFire(pstCtx, E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);

    u32Reg = 0x121EB2;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, 0, 1 << pstCtx->stHalTopRes.eHalInMode, pstCtx, enRegMd);
    u32Reg = CHIP_FENCE_REG(pstCtx->stHalTopRes.eHalInMode);
    u16Val = g_stSclModRes.astIrqInfo[pstCtx->stHalTopRes.eHalInMode].stIrqSt.u16ProcCnt;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, 0xFFFF, pstCtx, enRegMd);
    HAL_SCL_UTILITY_W2BMsk(0x121EB4, u16BlockIdx, 0xFFFF, pstCtx, enRegMd);
    HAL_SCL_IRQ_CmdqIntMskEn(TRUE, pstCtx->stHalTopRes.eHalInMode, pstCtx, enRegMd);

    for (enPortId = E_MHAL_SCL_OUTPUT_PORT0; enPortId < E_MHAL_SCL_OUTPUT_PORT3; enPortId++)
    {
        if (pstCtx->stHalTopRes.eOutMode & (1 << enPortId))
        {
            _HAL_SCL_CHIP_SetSgwdmaTrig(enPortId, pstCtx, enRegMd);
            if (pstCtx->pstSclOutBuffConfig->stCfg[enPortId].bEn)
            {
                u32WdmaTrigFlag |= 1 << enPortId;
            }
        }
    }
    HAL_SCL_UTILITY_W2BMsk(0x121026, u32WdmaTrigFlag, u32WdmaTrigFlag, pstCtx, enRegMd);
    if (CHIP_IS_RDMA_MODE(pstCtx->stHalTopRes.eHalInMode) && bRdmaTrig)
    {
        _HAL_SCL_CHIP_SetRdmaTrig(pstCtx, enRegMd);
    }
    HAL_SCL_UTILITY_RegFire(pstCtx, enRegMd);
}

static void _HAL_SCL_CHIP_SetRegFlip(MI_SCL_IMPL_ChnRes_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MHalSclDmaPort_e          enPortId;
    MI_U8                     i;
    HAL_SCL_UTILITY_CmdReg_t *pstDebugCmd =
        gp_stSclModDbgParams->pstModuleDbgAttr->stDevDbgAttr[pstCtx->devId].astDebugCmd;
    MI_SCL_IMPL_BlockCfg_t *pstBlockCfg;
    MI_U32                  u32MaxBlockNum = 0, u32BlockIdx;

    for (enPortId = E_MHAL_SCL_OUTPUT_PORT0; enPortId < E_MHAL_SCL_OUTPUT_PORT3; enPortId++)
    {
        if (pstCtx->stHalTopRes.eOutMode & (1 << enPortId))
        {
            HAL_SCL_CHIP_SetPortClkEn(enPortId, pstCtx->pstSclOutBuffConfig->stCfg[enPortId].bEn, pstCtx, enRegMd);
        }
    }
    HAL_SCL_UTILITY_RegFire(pstCtx, enRegMd);

    if (pstCtx->bBlockBase == TRUE)
    {
        for (enPortId = E_MHAL_SCL_OUTPUT_PORT0; enPortId < E_MHAL_SCL_OUTPUT_PORT3; enPortId++)
        {
            pstBlockCfg = &pstCtx->astBlockCfg[enPortId];
            if ((pstCtx->stHalTopRes.eOutMode & (1 << enPortId)) && u32MaxBlockNum < pstBlockCfg->u32BlockNum)
            {
                u32MaxBlockNum = pstBlockCfg->u32BlockNum;
            }
        }
        for (u32BlockIdx = 0; u32BlockIdx < u32MaxBlockNum; u32BlockIdx++)
        {
            _HAL_SCL_CHIP_SetRegFlipBlockBase(pstCtx, u32BlockIdx, enRegMd);
            HAL_SCL_CHIP_WaitDone(pstCtx);
        }
    }
    else
    {
        HAL_SCL_UTILITY_RegFire(pstCtx, E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
        for (i = 0; i < 16; i++)
        {
            if (!pstDebugCmd[i].u32Addr)
            {
                break;
            }
            HAL_SCL_UTILITY_W2BMsk(pstDebugCmd[i].u32Addr, pstDebugCmd[i].u16Data, pstDebugCmd[i].u16Mask, pstCtx, enRegMd);
        }
        HAL_SCL_UTILITY_RegFire(pstCtx, enRegMd);
    }
}

void HAL_SCL_CHIP_SetTrigger(MI_SCL_IMPL_ChnRes_t *pstCtx)
{
    MHalSclDmaPort_e enPortId;
    MI_BOOL          bRdmaTrig       = FALSE;
    MI_BOOL          bRealtimeHkEn   = FALSE;
    MI_U32           u32WdmaTrigFlag = 0;
    MI_U32           u32Reg;
    MI_U16           u16Val;

    if (pstCtx->bBlockBase == TRUE)
    {
        return;
    }

    for (enPortId = E_MHAL_SCL_OUTPUT_PORT0; enPortId < E_MHAL_SCL_OUTPUT_PORT3; enPortId++)
    {
        if ((pstCtx->stHalTopRes.eOutMode & (1 << enPortId)) && CHIP_IS_RDMA_MODE(pstCtx->stHalTopRes.eHalInMode)
            && pstCtx->pstSclOutBuffConfig->stCfg[enPortId].bEn)
        {
            bRdmaTrig = TRUE;
        }
    }
    if (CHIP_IS_RDMA_MODE(pstCtx->stHalTopRes.eHalInMode))
    {
        _HAL_SCL_CHIP_SetRdmaLiveClkEn(bRdmaTrig, pstCtx, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_CMDQ_BUF);
    }
    HAL_SCL_UTILITY_RegFire(pstCtx, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_CMDQ_BUF);

    u32Reg = 0x121EB2;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, 0, 1 << pstCtx->stHalTopRes.eHalInMode, pstCtx,
                           E_HAL_SCL_UTILITY_REG_MODE_DIRECT_CMDQ_BUF);
    u32Reg = CHIP_FENCE_REG(pstCtx->stHalTopRes.eHalInMode);
    u16Val = g_stSclModRes.astIrqInfo[pstCtx->stHalTopRes.eHalInMode].stIrqSt.u16ProcCnt;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, 0xFFFF, pstCtx, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_CMDQ_BUF);

    if (pstCtx->stHalTopRes.eHalInMode == E_HAL_SCL_COMMON_INMODE_ISP)
    {
        HAL_SCL_UTILITY_W2BMsk(0x121002, 0, 0x2, pstCtx, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_CMDQ_BUF);
    }
    else if (pstCtx->stHalTopRes.eHalInMode == E_HAL_SCL_COMMON_INMODE_VIF)
    {
        HAL_SCL_UTILITY_W2BMsk(0x121002, 0, 0x4, pstCtx, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_CMDQ_BUF);
    }
    HAL_SCL_IRQ_CmdqIntMskEn(TRUE, pstCtx->stHalTopRes.eHalInMode, pstCtx, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_CMDQ_BUF);

    for (enPortId = E_MHAL_SCL_OUTPUT_PORT0; enPortId < E_MHAL_SCL_OUTPUT_PORT3; enPortId++)
    {
        if (pstCtx->stHalTopRes.eOutMode & (1 << enPortId))
        {
            if (gp_stSclModDbgParams->pstModuleDbgAttr->abMringFirst[enPortId]
                && pstCtx->astHalPipeRes[enPortId].stAttr.eWdmaType == E_MHAL_SCL_WDMA_TYPE_HANDSHAKE_MULTI_RING)
            {
                gp_stSclModDbgParams->pstModuleDbgAttr->abMringFirst[enPortId] = FALSE;
                _HAL_SCL_CHIP_SetMultiRingHwStartClear(enPortId, pstCtx, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_CMDQ_BUF);
            }
            _HAL_SCL_CHIP_SetSgwdmaTrig(enPortId, pstCtx, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_CMDQ_BUF);
            if (pstCtx->pstSclOutBuffConfig->stCfg[enPortId].bEn)
            {
                if (pstCtx->stHalTopRes.eHalInMode == E_HAL_SCL_COMMON_INMODE_ISP
                    || pstCtx->stHalTopRes.eHalInMode == E_HAL_SCL_COMMON_INMODE_VIF)
                {
                    bRealtimeHkEn = TRUE;
                }
                u32WdmaTrigFlag |= 1 << enPortId;
            }
        }
    }

    if (bRealtimeHkEn)
    {
        _HAL_SCL_CHIP_SetRealtimeHkEn(TRUE, pstCtx, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_CMDQ_BUF);
    }
    HAL_SCL_UTILITY_W2BMsk(0x121026, u32WdmaTrigFlag, u32WdmaTrigFlag, pstCtx,
                           E_HAL_SCL_UTILITY_REG_MODE_DIRECT_CMDQ_BUF);
    _HAL_SCL_CHIP_SetPatTgEn(pstCtx, &pstCtx->stHalTopRes.stPatCfg, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_CMDQ_BUF);
    if (CHIP_IS_RDMA_MODE(pstCtx->stHalTopRes.eHalInMode) && bRdmaTrig)
    {
        _HAL_SCL_CHIP_SetRdmaTrig(pstCtx, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_CMDQ_BUF);
    }
    HAL_SCL_UTILITY_RegFire(pstCtx, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_CMDQ_BUF);
}

static void _HAL_SCL_CHIP_SetSwIfcReset(MHalSclDmaPort_e enPortId, MI_BOOL bEn, MI_SCL_IMPL_ChnRes_t *pstCtx,
                                        HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U32 u32ResetBit = 0x11 << enPortId;

    HAL_SCL_UTILITY_W2BMsk(0x125D0A, bEn ? u32ResetBit : 0, u32ResetBit, pstCtx, enRegMd);
}

static MI_BOOL _HAL_SCL_CHIP_AddWaitCmd(MI_SCL_IMPL_ChnRes_t *pstCtx)
{
    MI_BOOL                    bRet         = TRUE;
    MI_SCL_IMPL_DevRes_t *     pstCurDevRes = &g_stSclModRes.stDevRes[pstCtx->devId];
    MHAL_CMDQ_CmdqInterface_t *pstCmdqInf   = pstCurDevRes->pstCmdQInf;
    MHAL_CMDQ_EventId_e        enCmdqEvent;
    MI_U16                     u16WaitBit = 0x4;
    MI_U32                     u32Reg;

    if (pstCmdqInf && pstCmdqInf->MHAL_CMDQ_CmdqAddWaitEventCmd)
    {
        enCmdqEvent = (pstCtx->stHalTopRes.eHalInMode == E_HAL_SCL_COMMON_INMODE_ISP)    ? E_MHAL_CMDQEVE_SC_LV_TRIG0
                      : (pstCtx->stHalTopRes.eHalInMode == E_HAL_SCL_COMMON_INMODE_VIF)  ? E_MHAL_CMDQEVE_SC_LV_TRIG1
                      : (pstCtx->stHalTopRes.eHalInMode == E_HAL_SCL_COMMON_INMODE_RDMA) ? E_MHAL_CMDQEVE_SC_LV_TRIG4
                                                                                         : 0;
        if (pstCmdqInf->MHAL_CMDQ_CmdqAddWaitEventCmd(pstCmdqInf, enCmdqEvent))
        {
            bRet = FALSE;
            DBG_ERR(4134, "dev %u chn %u CmdqAddWaitEventCmd Fail!\n", pstCtx->devId, pstCtx->chnId);
        }
    }
    else
    {
        u32Reg = (pstCtx->stHalTopRes.eHalInMode == E_HAL_SCL_COMMON_INMODE_ISP)    ? 0x121042
                 : (pstCtx->stHalTopRes.eHalInMode == E_HAL_SCL_COMMON_INMODE_VIF)  ? 0x121046
                 : (pstCtx->stHalTopRes.eHalInMode == E_HAL_SCL_COMMON_INMODE_RDMA) ? 0x121052
                                                                                    : 0x121042;
        if (!HAL_SCL_UTILITY_PollWait(u32Reg, u16WaitBit, u16WaitBit, 1))
        {
            bRet = FALSE;
        }
    }
    return bRet;
}

static void _HAL_SCL_CHIP_SetRegenVSyncMode(HAL_SCL_COMMON_InModeType_e enHalInMode, MI_SCL_IMPL_ChnRes_t *pstCtx,
                                            HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U32 u32Reg;
    MI_U16 u16Val;
    MI_U16 u16Msk;

    if (enHalInMode == E_HAL_SCL_COMMON_INMODE_ISP)
    {
        u32Reg = 0x121080;
        u16Val = 0;
        u16Msk = 0x6;
    }
    else if (enHalInMode == E_HAL_SCL_COMMON_INMODE_VIF)
    {
        u32Reg = 0x121080;
        u16Val = 0;
        u16Msk = 0x600;
    }
    else if (enHalInMode == E_HAL_SCL_COMMON_INMODE_RDMA)
    {
        u32Reg = 0x1210A0;
        u16Val = 0x4;
        u16Msk = 0x6;
    }
    else
    {
        return;
    }
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);
}

static void _HAL_SCL_CHIP_SetRegenVSyncStartPoint(HAL_SCL_COMMON_InModeType_e enHalInMode, MI_SCL_IMPL_ChnRes_t *pstCtx,
                                                  HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U32 u32Reg;
    MI_U16 u16Val;
    MI_U16 u16Msk;

    if (CHIP_IS_RDMA_MODE(enHalInMode))
    {
        u32Reg = 0x1210A4;
        u16Val = 0x700;
        u16Msk = 0xFFFF;
        HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);
    }
}

static void _HAL_SCL_CHIP_SetWdmaCscY2RMatrix(MI_SCL_IMPL_ChnRes_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MHalSclDmaPort_e enPortId;

    for (enPortId = E_MHAL_SCL_OUTPUT_PORT0; enPortId < E_MHAL_SCL_OUTPUT_PORT3; enPortId++)
    {
        HAL_SCL_UTILITY_W2BMsk(0x1227A2 + enPortId * 0x100, 0x1000, 0xFF00, pstCtx, enRegMd);
        HAL_SCL_UTILITY_W2BMsk(0x1227A4 + enPortId * 0x100, 0x8000, 0xFF00, pstCtx, enRegMd);
        HAL_SCL_UTILITY_W2BMsk(0x1227A4 + enPortId * 0x100, 0x0080, 0x00FF, pstCtx, enRegMd);
        if (gp_stSclModDbgParams->pstModuleDbgAttr->bLimitRangeEn)
        {
            HAL_SCL_UTILITY_W2BMsk(0x1227A6 + enPortId * 0x100, 0x0707, 0x3FFF, pstCtx, enRegMd);
            HAL_SCL_UTILITY_W2BMsk(0x1227A8 + enPortId * 0x100, 0x0000, 0x3FFF, pstCtx, enRegMd);
            HAL_SCL_UTILITY_W2BMsk(0x1227AA + enPortId * 0x100, 0x0000, 0x3FFF, pstCtx, enRegMd);
            HAL_SCL_UTILITY_W2BMsk(0x1227AC + enPortId * 0x100, 0x0000, 0x3FFF, pstCtx, enRegMd);
            HAL_SCL_UTILITY_W2BMsk(0x1227AE + enPortId * 0x100, 0x06DE, 0x3FFF, pstCtx, enRegMd);
            HAL_SCL_UTILITY_W2BMsk(0x1227B0 + enPortId * 0x100, 0x0000, 0x3FFF, pstCtx, enRegMd);
            HAL_SCL_UTILITY_W2BMsk(0x1227B2 + enPortId * 0x100, 0x0000, 0x3FFF, pstCtx, enRegMd);
            HAL_SCL_UTILITY_W2BMsk(0x1227B4 + enPortId * 0x100, 0x0000, 0x3FFF, pstCtx, enRegMd);
            HAL_SCL_UTILITY_W2BMsk(0x1227B6 + enPortId * 0x100, 0x0707, 0x3FFF, pstCtx, enRegMd);
        }
        else
        {
            HAL_SCL_UTILITY_W2BMsk(0x1227A6 + enPortId * 0x100, 0x0CC4, 0x3FFF, pstCtx, enRegMd);
            HAL_SCL_UTILITY_W2BMsk(0x1227A8 + enPortId * 0x100, 0x0950, 0x3FFF, pstCtx, enRegMd);
            HAL_SCL_UTILITY_W2BMsk(0x1227AA + enPortId * 0x100, 0x3FFC, 0x3FFF, pstCtx, enRegMd);
            HAL_SCL_UTILITY_W2BMsk(0x1227AC + enPortId * 0x100, 0x397E, 0x3FFF, pstCtx, enRegMd);
            HAL_SCL_UTILITY_W2BMsk(0x1227AE + enPortId * 0x100, 0x0950, 0x3FFF, pstCtx, enRegMd);
            HAL_SCL_UTILITY_W2BMsk(0x1227B0 + enPortId * 0x100, 0x3CDE, 0x3FFF, pstCtx, enRegMd);
            HAL_SCL_UTILITY_W2BMsk(0x1227B2 + enPortId * 0x100, 0x3FFE, 0x3FFF, pstCtx, enRegMd);
            HAL_SCL_UTILITY_W2BMsk(0x1227B4 + enPortId * 0x100, 0x0950, 0x3FFF, pstCtx, enRegMd);
            HAL_SCL_UTILITY_W2BMsk(0x1227B6 + enPortId * 0x100, 0x1024, 0x3FFF, pstCtx, enRegMd);
        }
    }
}

static void _HAL_SCL_CHIP_SetRdmaCscY2RMatrix(MI_SCL_IMPL_ChnRes_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    HAL_SCL_COMMON_InModeType_e enHalInMode;

    for (enHalInMode = E_HAL_SCL_COMMON_INMODE_RDMA; enHalInMode < E_HAL_SCL_COMMON_INMODE_RDMA1; enHalInMode++)
    {
        HAL_SCL_UTILITY_W2BMsk(0x1212AA, 0x01C2, 0x1FFF, pstCtx, enRegMd);
        HAL_SCL_UTILITY_W2BMsk(0x1212AC, 0x1E87, 0x1FFF, pstCtx, enRegMd);
        HAL_SCL_UTILITY_W2BMsk(0x1212AE, 0x1FB7, 0x1FFF, pstCtx, enRegMd);
        HAL_SCL_UTILITY_W2BMsk(0x1212B0, 0x0107, 0x1FFF, pstCtx, enRegMd);
        HAL_SCL_UTILITY_W2BMsk(0x1212B2, 0x0204, 0x1FFF, pstCtx, enRegMd);
        HAL_SCL_UTILITY_W2BMsk(0x1212B4, 0x0064, 0x1FFF, pstCtx, enRegMd);
        HAL_SCL_UTILITY_W2BMsk(0x1212B6, 0x1F68, 0x1FFF, pstCtx, enRegMd);
        HAL_SCL_UTILITY_W2BMsk(0x1212B8, 0x1ED6, 0x1FFF, pstCtx, enRegMd);
        HAL_SCL_UTILITY_W2BMsk(0x1212BA, 0x01C2, 0x1FFF, pstCtx, enRegMd);
    }
}

static void _HAL_SCL_CHIP_DmaInit(void)
{
    MHalSclDmaPort_e              enPortId;
    MI_U16                        u16Val  = 0;
    MI_SCL_IMPL_ChnRes_t *        pstCtx  = NULL;
    HAL_SCL_UTILITY_RegModeType_e enRegMd = E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU;
    HAL_SCL_COMMON_InModeType_e   enHalInMode;

    for (enPortId = E_MHAL_SCL_OUTPUT_PORT0; enPortId < E_MHAL_SCL_OUTPUT_PORT3; enPortId++)
    {
        _HAL_SCL_CHIP_SetHandshakeForce(enPortId, TRUE, pstCtx, enRegMd);
        u16Val |= 1 << enPortId;
    }
    HAL_SCL_UTILITY_W2BMsk(0x121022, u16Val, u16Val, pstCtx, enRegMd);
    HAL_SCL_UTILITY_W2BMsk(0x121016, 0x400, 0x400, pstCtx, enRegMd);

    for (enHalInMode = E_HAL_SCL_COMMON_INMODE_ISP; enHalInMode < E_HAL_SCL_COMMON_INMODE_MAX; enHalInMode++)
    {
        if (enHalInMode <= E_HAL_SCL_COMMON_INMODE_RDMA)
        {
            _HAL_SCL_CHIP_SetRegenVSyncMode(enHalInMode, pstCtx, enRegMd);
            _HAL_SCL_CHIP_SetRegenVSyncStartPoint(enHalInMode, pstCtx, enRegMd);
        }
    }

    _HAL_SCL_CHIP_SetWdmaCscY2RMatrix(pstCtx, enRegMd);
    _HAL_SCL_CHIP_SetRdmaCscY2RMatrix(pstCtx, enRegMd);
}

static void _HAL_SCL_CHIP_SetFbceInputVSize(MHalSclDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstCtx,
                                            HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U32 u32Reg;
    MI_U16 u16Val;
    MI_U16 u16Msk;

    u32Reg = 0x1227D4 + enPortId * 0x100;
    u16Val = (pstCtx->astHalPipeRes[enPortId].stAttr.eFormat == E_MI_SYS_PIXEL_FRAME_YUV_TILE_420
              || pstCtx->astHalPipeRes[enPortId].stAttr.eCompress == E_MI_SYS_COMPRESS_MODE_IFC)
                 ? pstCtx->astHalPipeRes[enPortId].stAttr.stSize.u16Height
                 : 0;
    u16Msk = 0xFFFF;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);
}

void HAL_SCL_CHIP_MirFlip(MHalSclDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstChnRes)
{
    if (enPortId < E_MHAL_SCL_OUTPUT_PORT3)
    {
        _HAL_SCL_CHIP_SetMirrorCfg(enPortId, pstChnRes, E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
        _HAL_SCL_CHIP_SetFlipCfg(enPortId, pstChnRes, E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
    }
}

void HAL_SCL_CHIP_Dma(MHalSclDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstCtx)
{
    if (enPortId < E_MHAL_SCL_OUTPUT_PORT3)
    {
        _HAL_SCL_CHIP_SetWdmaEn(enPortId, TRUE, pstCtx, E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
        _HAL_SCL_CHIP_SetWdmaCfg(enPortId, pstCtx, E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
        _HAL_SCL_CHIP_SetOutputMatchline(enPortId, pstCtx, E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
        if (pstCtx->astHalPipeRes[enPortId].stAttr.eCompress == E_MI_SYS_COMPRESS_MODE_TO_6BIT)
        {
            _HAL_SCL_CHIP_SetCompressEn(enPortId, TRUE, pstCtx, E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
        }
        else
        {
            _HAL_SCL_CHIP_SetCompressEn(enPortId, FALSE, pstCtx, E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
        }
        if (pstCtx->astHalPipeRes[enPortId].stAttr.eCompress == E_MI_SYS_COMPRESS_MODE_IFC)
        {
            _HAL_SCL_CHIP_SetIfcEn(enPortId, TRUE, pstCtx, E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
        }
        else
        {
            _HAL_SCL_CHIP_SetIfcEn(enPortId, FALSE, pstCtx, E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
        }
        _HAL_SCL_CHIP_SetClkCtrlEn(enPortId, TRUE, pstCtx, E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
        if (pstCtx->astHalPipeRes[enPortId].bJpeUnlock == TRUE)
        {
            _HAL_SCL_CHIP_SetJpeLock(enPortId, FALSE, pstCtx, E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
        }
        else if (pstCtx->astHalPipeRes[enPortId].bVencUnlock == TRUE)
        {
            _HAL_SCL_CHIP_SetVencLock(enPortId, FALSE, pstCtx, E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
        }
    }
    else if (enPortId == E_MHAL_SCL_INPUT_PORT)
    {
        _HAL_SCL_CHIP_SetRdmaEn(TRUE, pstCtx, E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
        _HAL_SCL_CHIP_SetRdmaCfg(pstCtx, E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
        if (pstCtx->astHalPipeRes[enPortId].stAttr.eCompress == E_MI_SYS_COMPRESS_MODE_TO_6BIT)
        {
            _HAL_SCL_CHIP_SetDecompressEn(TRUE, pstCtx, E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
        }
        else
        {
            _HAL_SCL_CHIP_SetDecompressEn(FALSE, pstCtx, E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
        }
    }
    else
    {
        return;
    }
    _HAL_SCL_CHIP_SetCrc(enPortId, pstCtx, E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
}

void HAL_SCL_CHIP_Size(MHalSclDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstCtx)
{
    if (enPortId >= E_MHAL_SCL_OUTPUT_PORT3 && enPortId != E_MHAL_SCL_INPUT_PORT)
    {
        return;
    }

    _HAL_SCL_CHIP_SetFbceInputVSize(enPortId, pstCtx, E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
    _HAL_SCL_CHIP_SetSize(enPortId, CHIP_BLOCK_MAX_NUM, pstCtx, E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
    if (enPortId < E_MHAL_SCL_OUTPUT_PORT3)
    {
        _HAL_SCL_CHIP_SetCropCfg(enPortId, CHIP_BLOCK_MAX_NUM, pstCtx, E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
        _HAL_SCL_CHIP_SetDdaCfg(enPortId, CHIP_BLOCK_MAX_NUM, pstCtx, E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
        _HAL_SCL_CHIP_SetHvspCfg(enPortId, CHIP_BLOCK_MAX_NUM, pstCtx, E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
    }
}

void HAL_SCL_CHIP_Process(MI_SCL_IMPL_ChnRes_t *pstCtx, MI_BOOL bRegFlip)
{
    MHalSclDmaPort_e enPortId;

    for (enPortId = E_MHAL_SCL_OUTPUT_PORT0; enPortId < E_MHAL_SCL_PORT_MAX; enPortId++)
    {
        if (pstCtx->stHalTopRes.eOutMode & (1 << enPortId))
        {
            _HAL_SCL_CHIP_GetProcessCfg(enPortId, pstCtx);
            _HAL_SCL_CHIP_SetProcessCfg(enPortId, pstCtx, E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
        }
    }
    if (bRegFlip)
    {
        _HAL_SCL_CHIP_SetRegFlip(pstCtx, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_CMDQ_BUF);
    }
}

void HAL_SCL_CHIP_CreateChannel(MI_SCL_IMPL_ChnRes_t *pstCtx)
{
    MHalSclDmaPort_e enPortId;

    DBG_INFO(4472, "@%llu\n", HAL_SCL_UTILITY_GetTimeStamp());
    _HAL_SCL_CHIP_SetBindMux(pstCtx, E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
    for (enPortId = E_MHAL_SCL_OUTPUT_PORT0; enPortId < E_MHAL_SCL_OUTPUT_PORT3; enPortId++)
    {
        if (pstCtx->stHalTopRes.eOutMode & (1 << enPortId))
        {
            _HAL_SCL_CHIP_DmaSetOneTrigModeEn(enPortId, TRUE, pstCtx, E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
            _HAL_SCL_CHIP_DmaSetOneTrigModeRefVsync(enPortId, TRUE, pstCtx, E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
            _HAL_SCL_CHIP_SetHandshakeForce(enPortId, FALSE, pstCtx, E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
            _HAL_SCL_CHIP_SetCheckFrmEndSignal(enPortId, TRUE, pstCtx, E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
        }
    }
    if (CHIP_IS_RDMA_MODE(pstCtx->stHalTopRes.eHalInMode))
    {
        _HAL_SCL_CHIP_SetCheckFrmEndSignal(E_MHAL_SCL_INPUT_PORT, TRUE, pstCtx, E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
    }
}

void HAL_SCL_CHIP_WaitCmdqIdle(MI_SCL_IMPL_ChnRes_t *pstCtx)
{
    MI_U16 u16Cnt = 50;

    while (!((HAL_SCL_UTILITY_RIU(0x121EB2) >> pstCtx->stHalTopRes.eHalInMode) & 0x1))
    {
        u16Cnt--;
        if (u16Cnt == 0)
        {
            DBG_ERR(4511, "Wait cmdq idle timeout [%d]\n", 50);
            break;
        }
        CamOsMsSleep(2);
    }
}

void HAL_SCL_CHIP_HwClose(MI_SCL_IMPL_ChnRes_t *pstCtx)
{
    MHalSclDmaPort_e              enPortId;
    HAL_SCL_UTILITY_RegModeType_e enRegMd = E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU;
    MHalSclPatgenConfig_t         stPtgenCfg;

    for (enPortId = E_MHAL_SCL_OUTPUT_PORT0; enPortId < E_MHAL_SCL_OUTPUT_PORT3; enPortId++)
    {
        if (pstCtx->stHalTopRes.eOutMode & (1 << enPortId))
        {
            _HAL_SCL_CHIP_SetHandshakeForce(enPortId, TRUE, pstCtx, enRegMd);
            _HAL_SCL_CHIP_SetWdmaEn(enPortId, FALSE, pstCtx, enRegMd);
            HAL_SCL_UTILITY_W2BMsk(0x121EC4 + enPortId * 0x100, 0, 0xFFFF, pstCtx, enRegMd);
            HAL_SCL_UTILITY_W2BMsk(0x121EC8 + enPortId * 0x100, 0, 0xFFFF, pstCtx, enRegMd);
            HAL_SCL_UTILITY_W2BMsk(0x121EC0 + enPortId * 0x100, 0, 0x8000, pstCtx, enRegMd);
            _HAL_SCL_CHIP_SetVencLock(enPortId, FALSE, pstCtx, enRegMd);
            _HAL_SCL_CHIP_SetJpeLock(enPortId, FALSE, pstCtx, enRegMd);
            _HAL_SCL_CHIP_SetCheckFrmEndSignal(enPortId, FALSE, pstCtx, enRegMd);
            _HAL_SCL_CHIP_SetRingBufMode(enPortId, FALSE, pstCtx, enRegMd);
            _HAL_SCL_CHIP_SetRingEn(enPortId, FALSE, pstCtx, enRegMd);
            gp_stSclModDbgParams->pstModuleDbgAttr->abMringFirst[enPortId]  = TRUE;
            gp_stSclModDbgParams->pstModuleDbgAttr->u64MringLastPhyAddr    = 0;
            gp_stSclModDbgParams->pstModuleDbgAttr->u64MringLastEndPhyAddr = 0;
            _HAL_SCL_CHIP_SetMultiRingHwStartClear(enPortId, pstCtx, enRegMd);
            HAL_SCL_CHIP_SetPortClkEn(enPortId, FALSE, pstCtx, enRegMd);
        }
    }

    if (CHIP_IS_RDMA_MODE(pstCtx->stHalTopRes.eHalInMode))
    {
        _HAL_SCL_CHIP_SetCheckFrmEndSignal(E_MHAL_SCL_INPUT_PORT, FALSE, pstCtx, enRegMd);
        _HAL_SCL_CHIP_SetRdmaEn(FALSE, pstCtx, enRegMd);
        _HAL_SCL_CHIP_SetRdmaLiveClkEn(FALSE, pstCtx, enRegMd);
        _HAL_SCL_CHIP_SetRingBufMode(E_MHAL_SCL_INPUT_PORT, FALSE, pstCtx, enRegMd);
    }
    else if (pstCtx->stHalTopRes.eHalInMode == E_HAL_SCL_COMMON_INMODE_ISP
             || pstCtx->stHalTopRes.eHalInMode == E_HAL_SCL_COMMON_INMODE_VIF)
    {
        _HAL_SCL_CHIP_SetRealtimeHkEn(FALSE, pstCtx, enRegMd);
    }

    stPtgenCfg.bEnable = FALSE;
    stPtgenCfg.eType   = E_MHAL_SCL_PATGEN_TYPE_STATIC;
    _HAL_SCL_CHIP_SetPatTgEn(pstCtx, &stPtgenCfg, enRegMd);
}

#define CHIP_SWRST_REG(enPortId, u32Ofst)                           \
    ((((enPortId) >= E_MHAL_SCL_OUTPUT_PORT4) ? (0x125700 + (u32Ofst)) : (0x125200 + (u32Ofst))) + ((enPortId) % 4) * 0x40)

static MI_U64 _HAL_SCL_CHIP_SgdmaAxiIdle(MHalSclDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstCtx,
                                         HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U16 u16Msk;
    MI_U64 u64axitValL = 0;
    MI_U64 u64axitValH = 0;

    if (enPortId == E_MHAL_SCL_INPUT_PORT && pstCtx->stHalTopRes.eHalInMode == E_HAL_SCL_COMMON_INMODE_RDMA)
    {
        HAL_SCL_UTILITY_W2BMsk(0x125032, 0x6000, 0xFF00, pstCtx, enRegMd);
        u16Msk      = 0xFFFF;
        u64axitValL = HAL_SCL_UTILITY_RIU(0x125030) & u16Msk;
        u16Msk      = 0xFF;
        u64axitValH = HAL_SCL_UTILITY_RIU(0x125032) & u16Msk;
    }
    else if (pstCtx->stHalTopRes.eOutMode & (1 << enPortId))
    {
        HAL_SCL_UTILITY_W2BMsk(CHIP_SWRST_REG(enPortId, 0x32), 0x6000, 0xFF00, pstCtx, enRegMd);
        u16Msk      = 0xFFFF;
        u64axitValL = HAL_SCL_UTILITY_RIU(CHIP_SWRST_REG(enPortId, 0x30)) & u16Msk;
        u16Msk      = 0xFF;
        u64axitValH = HAL_SCL_UTILITY_RIU(CHIP_SWRST_REG(enPortId, 0x32)) & u16Msk;
    }
    return u64axitValL | (u64axitValH << 32);
}

static void _HAL_SCL_CHIP_SwrstReset(MHalSclDmaPort_e enPortId, MI_BOOL bEn, MI_SCL_IMPL_ChnRes_t *pstCtx,
                                     HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U32 u32Reg;
    MI_U16 u16Val;
    MI_U16 u16Msk;
    MI_U16 u16Plane;
    MI_U64 u64RwaxitVal;
    MI_U16 u16Cnt = 22;

    if (enPortId == E_MHAL_SCL_INPUT_PORT)
    {
        u32Reg = 0x125004;
        u16Val = bEn;
        u16Msk = 0x1;
        HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);
        u16Val = bEn ? 0x2 : 0;
        u16Msk = 0x2;
        HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);
    }
    else
    {
        u32Reg = 0x122700 + enPortId * 0x100;
        u16Val = 0x2;
        u16Msk = 0x2;
        HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);
        u32Reg = CHIP_SWRST_REG(enPortId, 0x04);
        u16Val = bEn;
        u16Msk = 0x1;
        HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);
        u16Val = bEn ? 0x2 : 0;
        u16Msk = 0x2;
        HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);
    }

    for (u16Plane = 0; u16Plane < 4; u16Plane++)
    {
        u32Reg = CHIP_DMA_REG(enPortId, u16Plane, 0x00);
        u16Val = bEn ? 0x1000 : 0;
        u16Msk = 0x1000;
        HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);
        u16Val = bEn ? 0x2000 : 0;
        u16Msk = 0x2000;
        HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);
        u16Val = bEn ? 0x4000 : 0;
        u16Msk = 0x4000;
        HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);
        u16Val = bEn ? 0x8000 : 0;
        u16Msk = 0x8000;
        HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);
    }

    if (enRegMd == E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU)
    {
        do
        {
            u64RwaxitVal = _HAL_SCL_CHIP_SgdmaAxiIdle(enPortId, pstCtx, enRegMd);
            u16Cnt--;
            if (u16Cnt == 0)
            {
                DBG_ERR(4700, "AXI reset timeout[%d]! port%d_axit[%llx]\n", 21, enPortId, u64RwaxitVal);
                break;
            }
            CamOsMsSleep(1);
        } while (u64RwaxitVal);
    }
    else
    {
        DBG_WRN(4710, "enRegMd[%d] not support,maybe fail\n", enRegMd);
    }
}

static void _HAL_SCL_CHIP_IPReset(MI_BOOL bReset, MI_BOOL bTotalReset, MI_SCL_IMPL_ChnRes_t *pstCtx,
                                  HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MHalSclDmaPort_e            enPortId;
    HAL_SCL_COMMON_InModeType_e enHalInMode;
    MI_U16                      u16ResetBit;

    if (bTotalReset)
    {
        u16ResetBit = 0x1;
    }
    else
    {
        u16ResetBit = (pstCtx->stHalTopRes.eHalInMode == E_HAL_SCL_COMMON_INMODE_ISP)    ? 0x2
                      : (pstCtx->stHalTopRes.eHalInMode == E_HAL_SCL_COMMON_INMODE_RDMA) ? 0x20
                      : (pstCtx->stHalTopRes.eHalInMode == E_HAL_SCL_COMMON_INMODE_VIF)  ? 0x4
                                                                                         : 0;
    }
    if (bReset)
    {
        HAL_SCL_UTILITY_W2BMsk(0x121002, u16ResetBit, u16ResetBit, pstCtx, enRegMd);
    }

    for (enPortId = E_MHAL_SCL_OUTPUT_PORT0; enPortId < E_MHAL_SCL_OUTPUT_PORT3; enPortId++)
    {
        if ((pstCtx->stHalTopRes.eOutMode & (1 << enPortId)) || bTotalReset)
        {
            if (bReset)
            {
                _HAL_SCL_CHIP_SetWdmaEn(enPortId, FALSE, pstCtx, enRegMd);
                _HAL_SCL_CHIP_SetMultiRingHwStartClear(enPortId, pstCtx, enRegMd);
            }
            _HAL_SCL_CHIP_SwrstReset(enPortId, bReset, pstCtx, enRegMd);
            _HAL_SCL_CHIP_SetSwIfcReset(enPortId, bReset, pstCtx, enRegMd);
        }
    }

    if (pstCtx->stHalTopRes.eHalInMode == E_HAL_SCL_COMMON_INMODE_RDMA || bTotalReset)
    {
        if (bReset)
        {
            _HAL_SCL_CHIP_SetRdmaEn(FALSE, pstCtx, enRegMd);
        }
        _HAL_SCL_CHIP_SwrstReset(E_MHAL_SCL_INPUT_PORT, bReset, pstCtx, enRegMd);
    }

    if (!bReset)
    {
        for (enHalInMode = E_HAL_SCL_COMMON_INMODE_ISP; enHalInMode < E_HAL_SCL_COMMON_INMODE_MAX; enHalInMode++)
        {
            if (enHalInMode == E_HAL_SCL_COMMON_INMODE_ISP || enHalInMode == E_HAL_SCL_COMMON_INMODE_VIF
                || enHalInMode == E_HAL_SCL_COMMON_INMODE_RDMA)
            {
                if (pstCtx->stHalTopRes.eHalInMode == enHalInMode || bTotalReset)
                {
                    MI_U32 u32Reg = 0x121EB2;
                    MI_U16 u16Val = 1 << enHalInMode;

                    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Val, pstCtx, enRegMd);
                }
            }
        }
        HAL_SCL_UTILITY_W2BMsk(0x121002, 0, u16ResetBit, pstCtx, enRegMd);
    }
}

#define CHIP_GARB_ID(enPortId)                             \
    (((enPortId) == E_MHAL_SCL_OUTPUT_PORT0)   ? 0x16      \
     : ((enPortId) == E_MHAL_SCL_OUTPUT_PORT1) ? 0x19      \
                                               : 0x1A)

#define CHIP_GARB_NAME(enPortId)                            \
    (((enPortId) == E_MHAL_SCL_OUTPUT_PORT0)   ? "SC_RWDMA0" \
     : ((enPortId) == E_MHAL_SCL_OUTPUT_PORT1) ? "SC_RWDMA1" \
                                               : "SC_WDMA2")

static void _HAL_SCL_CHIP_SetSwWGarbReset(MHalSclDmaPort_e enPortId, MI_BOOL bEn, MI_SCL_IMPL_ChnRes_t *pstCtx,
                                          HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U32 u32Offset = CHIP_GARB_ID(enPortId);

    HAL_SCL_UTILITY_W2BMsk(0x166900 + u32Offset * 2, bEn ? 0x1 : 0, 0x1, pstCtx, enRegMd);
}

static void _HAL_SCL_CHIP_GetSwWGarbResetFlag(MHalSclDmaPort_e enPortId, MI_U16 *pu16GarbFlag)
{
    *pu16GarbFlag |= (enPortId == E_MHAL_SCL_OUTPUT_PORT0)   ? 0x40
                     : (enPortId == E_MHAL_SCL_OUTPUT_PORT1) ? 0x200
                                                             : 0x400;
}

static MI_U8 _HAL_SCL_CHIP_RWGarbReset(MI_BOOL bTotalReset, MI_SCL_IMPL_ChnRes_t *pstCtx,
                                       HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U8                       u8Ret = 0;
    MHalSclDmaPort_e            enPortId;
    HAL_SCL_COMMON_InModeType_e enHalInMode;
    MI_U16                      u16WGarbFlag = 0;
    MI_U16                      u16WGarbCheck;
    MI_U16                      u16Cnt = 52;

    for (enHalInMode = E_HAL_SCL_COMMON_INMODE_ISP; enHalInMode < E_HAL_SCL_COMMON_INMODE_MAX; enHalInMode++)
    {
        if (enHalInMode == E_HAL_SCL_COMMON_INMODE_RDMA
            && (pstCtx->stHalTopRes.eHalInMode == enHalInMode || bTotalReset))
        {
            u8Ret |= drv_miu_module_reset("SC_RWDMA0", 0);
            DBG_KMSG(4823, "[%s] reset write[%d]\n", "SC_RWDMA0", 0);
        }
    }
    for (enPortId = E_MHAL_SCL_OUTPUT_PORT0; enPortId < E_MHAL_SCL_OUTPUT_PORT3; enPortId++)
    {
        if ((pstCtx->stHalTopRes.eOutMode & (1 << enPortId)) || bTotalReset)
        {
            _HAL_SCL_CHIP_SetSwWGarbReset(enPortId, TRUE, pstCtx, enRegMd);
            _HAL_SCL_CHIP_GetSwWGarbResetFlag(enPortId, &u16WGarbFlag);
            DBG_KMSG(4833, "[%s] reset write[%d]\n", CHIP_GARB_NAME(enPortId), 1);
        }
    }

    while (1)
    {
        u16WGarbCheck = HAL_SCL_UTILITY_RIU(0x166960) & u16WGarbFlag;
        if (!u16WGarbCheck)
        {
            break;
        }
        u16Cnt--;
        if (u16Cnt == 0)
        {
            DBG_ERR(4847, " Garb  reset timeout[%d]! Total [%d] WF [%x] WC [%x]\n", 51, bTotalReset,
                    u16WGarbFlag, u16WGarbCheck);
            break;
        }
        CamOsMsSleep(20);
    }

    for (enPortId = E_MHAL_SCL_OUTPUT_PORT0; enPortId < E_MHAL_SCL_OUTPUT_PORT3; enPortId++)
    {
        if ((pstCtx->stHalTopRes.eOutMode & (1 << enPortId)) || bTotalReset)
        {
            _HAL_SCL_CHIP_SetSwWGarbReset(enPortId, FALSE, pstCtx, enRegMd);
        }
    }
    return u8Ret;
}

void HAL_SCL_CHIP_SwReset(MI_BOOL bTotalReset, MI_SCL_IMPL_ChnRes_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    DBG_KMSG(4869, "[scl  reset  begin]\n");
    _HAL_SCL_CHIP_IPReset(TRUE, bTotalReset, pstCtx, enRegMd);
    if (_HAL_SCL_CHIP_RWGarbReset(bTotalReset, pstCtx, enRegMd))
    {
        DBG_ERR(4873, "Garb reset timeout! Total [%d]\n ", bTotalReset);
    }
    DBG_KMSG(4876, "miu garb wstatus[0x%x]=0x%x,rstatus[0x%x]=0x%x", 0x166960, HAL_SCL_UTILITY_RIU(0x166960), 0x166962,
             HAL_SCL_UTILITY_RIU(0x166962));
    _HAL_SCL_CHIP_IPReset(FALSE, bTotalReset, pstCtx, enRegMd);
    DBG_KMSG(4883, "[scl  reset end]\n");
}

MI_BOOL HAL_SCL_CHIP_WaitDone(MI_SCL_IMPL_ChnRes_t *pstCtx)
{
    MI_BOOL bRet = TRUE;
    MI_U32  u32Reg;
    MI_U16  u16Val;

    if (pstCtx->astHalPipeRes[E_MHAL_SCL_OUTPUT_PORT4].stAttr.eWdmaType != E_MHAL_SCL_WDMA_TYPE_DISP)
    {
        bRet = _HAL_SCL_CHIP_AddWaitCmd(pstCtx);
    }
    HAL_SCL_IRQ_CmdqIntMskEn(TRUE, pstCtx->stHalTopRes.eHalInMode, pstCtx, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_CMDQ_BUF);
    u32Reg = 0x121EB2;
    u16Val = 1 << pstCtx->stHalTopRes.eHalInMode;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Val, pstCtx, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_CMDQ_BUF);
    HAL_SCL_UTILITY_RegFire(pstCtx, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_CMDQ_BUF);
    return bRet;
}

void HAL_SCL_CHIP_GetQpHistogram(MHalSclDmaPort_e enPortId, MI_U32 *pu32QpHistogram) {}

void HAL_SCL_CHIP_GetQpHistogramFifoValue(MHalSclDmaPort_e enPortId, MI_U32 *pu32QpHistogram, MI_U8 *pu8FrameId) {}

MI_BOOL HAL_SCL_CHIP_QpHistogramFifoIsValid(MHalSclDmaPort_e enPortId)
{
    return FALSE;
}

void HAL_SCL_CHIP_QpHistogramFifoPush(MHalSclDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstCtx,
                                      HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
}

void HAL_SCL_CHIP_QpHistogramFifoClr(MHalSclDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstCtx,
                                     HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
}

void HAL_SCL_CHIP_QpHistogramFifoSetFrameId(MHalSclDmaPort_e enPortId, MI_U8 u8FrameId, MI_SCL_IMPL_ChnRes_t *pstCtx,
                                            HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
}

void HAL_SCL_CHIP_SetFclkGate(MI_BOOL bEn, MI_SCL_IMPL_ChnRes_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    HAL_SCL_UTILITY_W2BMsk(0x121014, bEn ? 0 : 0x200, 0x200, pstCtx, enRegMd);
}

void HAL_SCL_CHIP_McgEnCltr(MI_BOOL bEn, MHalSclDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstCtx,
                            HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MHalSclDmaPort_e enLoopPortId;

    HAL_SCL_CHIP_SetFclkGate(bEn, pstCtx, enRegMd);
    HAL_SCL_UTILITY_W2BMsk(0x1210A0, bEn ? 0x10 : 0, 0x10, pstCtx, enRegMd);
    enPortId = (enPortId == E_MHAL_SCL_PORT_MAX)          ? E_MHAL_SCL_OUTPUT_PORT2
               : (enPortId >= E_MHAL_SCL_OUTPUT_PORT3) ? E_MHAL_SCL_OUTPUT_PORT0
                                                       : enPortId;
    for (enLoopPortId = E_MHAL_SCL_OUTPUT_PORT0; enLoopPortId <= enPortId; enLoopPortId++)
    {
        HAL_SCL_UTILITY_W2BMsk(0x121ED4 + enLoopPortId * 0x100, bEn ? 0 : 0x1, 0x1, pstCtx, enRegMd);
        HAL_SCL_UTILITY_W2BMsk(0x121ED4 + enLoopPortId * 0x100, bEn ? 0 : 0x2, 0x2, pstCtx, enRegMd);
        _HAL_SCL_CHIP_SetHvspEngGate(bEn, enLoopPortId, pstCtx, enRegMd);
        HAL_SCL_UTILITY_W2BMsk(0x122700 + enLoopPortId * 0x100, bEn ? 0 : 0x1, 0x1, pstCtx, enRegMd);
        HAL_SCL_UTILITY_W2BMsk(0x122700 + enLoopPortId * 0x100, bEn ? 0 : 0x2, 0x2, pstCtx, enRegMd);
        HAL_SCL_CHIP_SetPortClkEn(enLoopPortId, !bEn, pstCtx, enRegMd);
    }
}

static void _HAL_SCL_CHIP_ClearScl2VencEntryTable(MI_SCL_IMPL_ChnRes_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U16 u16SetVal;
    MI_U16 u16Msk;
    MI_U16 u16OrgCkgMiuVal;
    MI_U16 u16OrgCkgMiuBootVal;

    u16Msk          = 0x1F;
    u16OrgCkgMiuVal = HAL_SCL_UTILITY_RIU(0x10382E) & u16Msk;
    u16SetVal       = 0x18;
    HAL_SCL_UTILITY_W2BMsk(0x10382E, u16SetVal, u16Msk, pstCtx, enRegMd);

    u16Msk              = 0x7;
    u16OrgCkgMiuBootVal = HAL_SCL_UTILITY_RIU(0x103840) & u16Msk;
    u16SetVal           = 0x4;
    HAL_SCL_UTILITY_W2BMsk(0x103840, u16SetVal, u16Msk, pstCtx, enRegMd);

    HAL_SCL_UTILITY_W2BMsk(0x121002, 0x400, 0x400, pstCtx, enRegMd);
    HAL_SCL_UTILITY_W2BMsk(0x121002, 0, 0x400, pstCtx, enRegMd);

    u16Msk = 0x1F;
    HAL_SCL_UTILITY_W2BMsk(0x10382E, u16OrgCkgMiuVal, u16Msk, pstCtx, enRegMd);
    u16Msk = 0x7;
    HAL_SCL_UTILITY_W2BMsk(0x103840, u16OrgCkgMiuBootVal, u16Msk, pstCtx, enRegMd);
}

void HAL_SCL_CHIP_ModuResDBGParamCfg(void)
{
    MI_U8 au8Func[9] = {1, 1, 1, 1, 2, 1, 2, 1, 1};

    CamOsMemcpy(gp_stSclModDbgParams->pstModuleDbgAttr->au8Func, au8Func, sizeof(au8Func));
}

void HAL_SCL_CHIP_ModuResParamCfg(void)
{
    CamOsMemset(gp_stSclModDbgParams->pstModuleDbgAttr->abMringFirst, 1,
                sizeof(gp_stSclModDbgParams->pstModuleDbgAttr->abMringFirst));
    gp_stSclModDbgParams->pstModuleDbgAttr->u64MringLastPhyAddr    = 0;
    gp_stSclModDbgParams->pstModuleDbgAttr->u64MringLastEndPhyAddr = 0;
    gp_stSclModDbgParams->pstModuleDbgAttr->bReqLen                = TRUE;
}

void HAL_SCL_CHIP_HwInit(void)
{
    MI_SCL_IMPL_ChnRes_t *        pstCtx  = NULL;
    HAL_SCL_UTILITY_RegModeType_e enRegMd = E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU;
    MHalSclDmaPort_e              enPortId;
    MI_U16                        u16Plane;
    MI_U32                        u32RegOfst;
    MI_U32                        u32Reg;
    MI_U16                        u16Val;
    HAL_SCL_COMMON_InModeType_e   enHalInMode;

    HAL_SCL_UTILITY_W2BMsk(0x121002, 0x1, 0xFFFF, pstCtx, enRegMd);
    HAL_SCL_UTILITY_W2BMsk(0x121002, 0, 0xFFFF, pstCtx, enRegMd);
    HAL_SCL_UTILITY_W2BMsk(0x12101E, 0x100, 0x100, pstCtx, enRegMd);

    HAL_SCL_UTILITY_W2BMsk(0x121034, 0x1000, 0xFF00, pstCtx, enRegMd);
    HAL_SCL_UTILITY_W2BMsk(0x121034, 0x0010, 0x00FF, pstCtx, enRegMd);
    HAL_SCL_UTILITY_W2BMsk(0x121036, 0x0008, 0x00FF, pstCtx, enRegMd);
    HAL_SCL_UTILITY_W2BMsk(0x121038, 0, 0x0001, pstCtx, enRegMd);
    HAL_SCL_UTILITY_W2BMsk(0x121038, 0, 0x000E, pstCtx, enRegMd);
    HAL_SCL_UTILITY_W2BMsk(0x121038, 0x0C00, 0xFF00, pstCtx, enRegMd);
    HAL_SCL_UTILITY_W2BMsk(0x125E14, 0x1000, 0xFF00, pstCtx, enRegMd);
    HAL_SCL_UTILITY_W2BMsk(0x125E14, 0x0010, 0x00FF, pstCtx, enRegMd);
    HAL_SCL_UTILITY_W2BMsk(0x125E16, 0x0008, 0x00FF, pstCtx, enRegMd);
    HAL_SCL_UTILITY_W2BMsk(0x125E18, 0, 0x0001, pstCtx, enRegMd);
    HAL_SCL_UTILITY_W2BMsk(0x125E18, 0, 0x000E, pstCtx, enRegMd);
    HAL_SCL_UTILITY_W2BMsk(0x125E18, 0x0C00, 0xFF00, pstCtx, enRegMd);

    for (enPortId = E_MHAL_SCL_OUTPUT_PORT0; enPortId < E_MHAL_SCL_OUTPUT_PORT3; enPortId++)
    {
        u32RegOfst = enPortId * 0x100;
        HAL_SCL_UTILITY_W2BMsk(0x121520 + u32RegOfst, 0x80, 0x80, pstCtx, enRegMd);
        HAL_SCL_UTILITY_W2BMsk(0x121EA2 + u32RegOfst, 0x8, 0x8, pstCtx, enRegMd);
        HAL_SCL_UTILITY_W2BMsk(0x1227D6 + u32RegOfst, 0x1, 0x1, pstCtx, enRegMd);
        HAL_SCL_UTILITY_W2BMsk(0x1227D6 + u32RegOfst, 0, 0x1, pstCtx, enRegMd);
        for (u16Plane = 0; u16Plane < 4; u16Plane++)
        {
            u32Reg = CHIP_WDMA_REG(enPortId, u16Plane, 0x32);
            HAL_SCL_UTILITY_W2BMsk(u32Reg, 0, 0x2000, pstCtx, enRegMd);
        }
        HAL_SCL_UTILITY_W2BMsk(0x122754 + u32RegOfst, 0x4000, 0x4000, pstCtx, enRegMd);
    }

    _HAL_SCL_CHIP_DmaInit();

    HAL_SCL_UTILITY_W2BMsk(0x125D16, 0x003C, 0x007F, pstCtx, enRegMd);
    HAL_SCL_UTILITY_W2BMsk(0x125D16, 0, 0x7F00, pstCtx, enRegMd);
    HAL_SCL_UTILITY_W2BMsk(0x125D36, 0x001E, 0x007F, pstCtx, enRegMd);
    HAL_SCL_UTILITY_W2BMsk(0x125D36, 0, 0x7F00, pstCtx, enRegMd);
    HAL_SCL_UTILITY_W2BMsk(0x121002, 0x6, 0x6, pstCtx, enRegMd);

    for (enHalInMode = E_HAL_SCL_COMMON_INMODE_ISP; enHalInMode < E_HAL_SCL_COMMON_INMODE_MAX; enHalInMode++)
    {
        u16Val = 1 << enHalInMode;
        HAL_SCL_UTILITY_W2BMsk(0x121EB2, u16Val, u16Val, pstCtx, enRegMd);
    }
    _HAL_SCL_CHIP_ClearScl2VencEntryTable(pstCtx, enRegMd);
    HAL_SCL_UTILITY_W2BMsk(0x1210F8, 0x1, 0x1, pstCtx, enRegMd);
}

void HAL_SCL_CHIP_HwDeinit(void)
{
    MI_SCL_IMPL_ChnRes_t *        pstCtx  = NULL;
    HAL_SCL_UTILITY_RegModeType_e enRegMd = E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU;
    MHalSclDmaPort_e              enPortId;

    HAL_SCL_UTILITY_W2BMsk(0x121002, 0x6, 0x6, pstCtx, enRegMd);
    for (enPortId = E_MHAL_SCL_OUTPUT_PORT0; enPortId < E_MHAL_SCL_OUTPUT_PORT3; enPortId++)
    {
        _HAL_SCL_CHIP_SetJpeHandshakeCfg(enPortId, FALSE, pstCtx, enRegMd);
        _HAL_SCL_CHIP_SetVencHandshakeCfg(enPortId, FALSE, pstCtx, enRegMd);
        HAL_SCL_UTILITY_W2BMsk(0x122754 + enPortId * 0x100, 0, 0x4000, pstCtx, enRegMd);
    }
    HAL_SCL_UTILITY_W2BMsk(0x121060, 0, 0x1, pstCtx, enRegMd);
}

void HAL_SCL_CHIP_SetPatGen(MI_SCL_IMPL_ChnRes_t *pstCtx, const MHalSclPatgenConfig_t *pPtgenCfg)
{
    MI_U16                        u16HFrontPorch;
    MI_U16                        u16VFrontPorch;
    MI_U16                        u16VSyncSt    = 1;
    MI_U16                        u16HSyncSt    = 4;
    MI_U16                        u16VSyncWidth = 5;
    MI_U16                        u16HSyncWidth = 44;
    MI_U16                        u16HActive;
    MI_U16                        u16VActive;
    MI_U16                        u16VBackPorch;
    MI_U16                        u16HBackPorch;
    MI_U16                        u16Htt;
    MI_U16                        u16Vtt;
    MI_U16                        u16PatWidth;
    MI_U16                        u16PatHeight;
    HAL_SCL_UTILITY_RegModeType_e enRegMd = E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF;

    if (pPtgenCfg->bEnable)
    {
        u16HActive     = pPtgenCfg->stSize.u16Width;
        u16VActive     = pPtgenCfg->stSize.u16Height;
        u16HBackPorch  = u16HActive * 8 / 20;
        u16HFrontPorch = u16HActive * 8 / 20;
        u16VBackPorch  = u16VActive * 3 / 20;
        u16VFrontPorch = u16VActive * 3 / 20;
        u16Vtt         = u16VSyncWidth + u16VBackPorch + u16VActive + u16VFrontPorch;
        u16Htt         = u16HSyncWidth + u16HBackPorch + u16HActive + u16HFrontPorch;
        u16PatWidth    = (u16HActive < 2048)   ? (u16HActive >> 3)
                         : (u16HActive < 4096) ? (u16HActive >> 4)
                         : (u16HActive < 8192) ? (u16HActive >> 5)
                                               : (u16HActive >> 6);
        u16PatHeight   = (u16VActive < 2048)   ? (u16VActive >> 3)
                         : (u16VActive < 4096) ? (u16VActive >> 4)
                         : (u16VActive < 8192) ? (u16VActive >> 5)
                                               : (u16VActive >> 6);

        HAL_SCL_UTILITY_W2BMsk(CHIP_PAT_REG(0x12106E), u16Vtt, 0xFFFF, pstCtx, enRegMd);
        HAL_SCL_UTILITY_W2BMsk(CHIP_PAT_REG(0x121062), u16VSyncSt, 0xFFFF, pstCtx, enRegMd);
        HAL_SCL_UTILITY_W2BMsk(CHIP_PAT_REG(0x121064), u16VSyncSt + u16VSyncWidth - 1, 0xFFFF, pstCtx, enRegMd);
        HAL_SCL_UTILITY_W2BMsk(CHIP_PAT_REG(0x12106A), u16VSyncSt + u16VSyncWidth + u16VBackPorch, 0xFFFF, pstCtx, enRegMd);
        HAL_SCL_UTILITY_W2BMsk(CHIP_PAT_REG(0x12106C), u16VSyncSt + u16VSyncWidth + u16VBackPorch + u16VActive - 1, 0xFFFF,
                               pstCtx, enRegMd);
        HAL_SCL_UTILITY_W2BMsk(CHIP_PAT_REG(0x121066), u16VSyncSt + u16VSyncWidth + u16VBackPorch, 0xFFFF, pstCtx, enRegMd);
        HAL_SCL_UTILITY_W2BMsk(CHIP_PAT_REG(0x121068), u16VSyncSt + u16VSyncWidth + u16VBackPorch + u16VActive - 1, 0xFFFF,
                               pstCtx, enRegMd);
        HAL_SCL_UTILITY_W2BMsk(CHIP_PAT_REG(0x12107E), u16Htt, 0xFFFF, pstCtx, enRegMd);
        HAL_SCL_UTILITY_W2BMsk(CHIP_PAT_REG(0x121072), u16HSyncSt, 0xFFFF, pstCtx, enRegMd);
        HAL_SCL_UTILITY_W2BMsk(CHIP_PAT_REG(0x121074), u16HSyncSt + u16HSyncWidth - 1, 0xFFFF, pstCtx, enRegMd);
        HAL_SCL_UTILITY_W2BMsk(CHIP_PAT_REG(0x12107A), u16HSyncSt + u16HSyncWidth + u16HBackPorch, 0xFFFF, pstCtx, enRegMd);
        HAL_SCL_UTILITY_W2BMsk(CHIP_PAT_REG(0x12107C), u16HSyncSt + u16HSyncWidth + u16HBackPorch + u16HActive - 1, 0xFFFF,
                               pstCtx, enRegMd);
        HAL_SCL_UTILITY_W2BMsk(CHIP_PAT_REG(0x121076), u16HSyncSt + u16HSyncWidth + u16HBackPorch, 0xFFFF, pstCtx, enRegMd);
        HAL_SCL_UTILITY_W2BMsk(CHIP_PAT_REG(0x121078), u16HSyncSt + u16HSyncWidth + u16HBackPorch + u16HActive - 1, 0xFFFF,
                               pstCtx, enRegMd);
        HAL_SCL_UTILITY_W2BMsk(CHIP_PAT_REG(0x121034), u16PatWidth, 0x00FF, pstCtx, enRegMd);
        HAL_SCL_UTILITY_W2BMsk(CHIP_PAT_REG(0x121034), u16PatHeight << 8, 0xFF00, pstCtx, enRegMd);
    }
}

void HAL_SCL_CHIP_GetProcessCnt(HAL_SCL_COMMON_InModeType_e enHalInMode, MI_U16 *pu16ProcessCnt)
{
    *pu16ProcessCnt = HAL_SCL_UTILITY_RIU(CHIP_FENCE_REG(enHalInMode));
}

void HAL_SCL_CHIP_ClearScl2JpeLineCnt(MHalSclDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstCtx)
{
    MI_U16                        u16ResetBit;
    MI_SCL_IMPL_PipeRes_t *       pstPipeRes  = &pstCtx->astHalPipeRes[enPortId];
    MHalSclEncDevice_e            eEncDevNum  = pstPipeRes->stAttr.eEncDevNum;
    HAL_SCL_UTILITY_RegModeType_e enRegMd     = E_HAL_SCL_UTILITY_REG_MODE_DIRECT_CMDQ_BUF;

    if (enPortId >= E_MHAL_SCL_INPUT_PORT || eEncDevNum != E_MHAL_SCL_ENC_DEVICE_0)
    {
        DBG_ERR(5322, "not support port %d,EncDevNum %d\n", enPortId, eEncDevNum);
        return;
    }
    u16ResetBit = 0x800;
    _HAL_SCL_CHIP_SetWdmaEn(enPortId, FALSE, pstCtx, enRegMd);
    HAL_SCL_CHIP_SetPortClkEn(enPortId, TRUE, pstCtx, enRegMd);
    HAL_SCL_UTILITY_W2BMsk(0x121002, u16ResetBit, u16ResetBit, pstCtx, enRegMd);
    HAL_SCL_UTILITY_W2BMsk(0x121002, 0, u16ResetBit, pstCtx, enRegMd);
    HAL_SCL_CHIP_SetPortClkEn(enPortId, FALSE, pstCtx, enRegMd);
    HAL_SCL_UTILITY_RegFire(pstCtx, enRegMd);
}

#define CHIP_RIU(u32Reg) HAL_SCL_UTILITY_RIU(u32Reg)

void HAL_SCL_CHIP_GetMultiRingEntryInfo(MI_SCL_IMPL_MultiRingEntryInfoRes_t *pstMultRingInfo, MHalSclDmaPort_e enPortId)
{
    MI_U32 u32Reg;
    MI_U16 u16Msk;
    MI_U16 u16ValL;
    MI_U16 u16ValH;

    u32Reg                            = 0x1227DA + enPortId * 0x100;
    u16Msk                            = 0xFF;
    pstMultRingInfo->u32EntryFrameIdx = CHIP_RIU(u32Reg) & u16Msk;
    u16Msk                            = 0xFF00;
    pstMultRingInfo->u32EntryChnIdx   = (CHIP_RIU(u32Reg) & u16Msk) >> 8;

    u16Msk                             = 0xFFFF;
    u32Reg                             = 0x1227E0 + enPortId * 0x100;
    u16ValL                            = CHIP_RIU(u32Reg) & u16Msk;
    u32Reg                             = 0x1227E2 + enPortId * 0x100;
    u16ValH                            = CHIP_RIU(u32Reg) & u16Msk;
    pstMultRingInfo->au64EntryStart[0] = (MI_U64)(u16ValL | (u16ValH << 16)) << 4;

    u32Reg                            = 0x1227E4 + enPortId * 0x100;
    u16ValL                           = CHIP_RIU(u32Reg) & u16Msk;
    u32Reg                            = 0x1227E6 + enPortId * 0x100;
    u16Msk                            = 0xFF;
    u16ValH                           = CHIP_RIU(u32Reg) & u16Msk;
    pstMultRingInfo->au32EntrySize[0] = (u16ValL | (u16ValH << 16)) << 4;

    u16Msk                             = 0xFFFF;
    u32Reg                             = 0x1227E8 + enPortId * 0x100;
    u16ValL                            = CHIP_RIU(u32Reg) & u16Msk;
    u32Reg                             = 0x1227EA + enPortId * 0x100;
    u16ValH                            = CHIP_RIU(u32Reg) & u16Msk;
    pstMultRingInfo->au64EntryStart[1] = (MI_U64)(u16ValL | (u16ValH << 16)) << 4;

    u32Reg                            = 0x1227EC + enPortId * 0x100;
    u16ValL                           = CHIP_RIU(u32Reg) & u16Msk;
    u32Reg                            = 0x1227EE + enPortId * 0x100;
    u16Msk                            = 0x7F;
    u16ValH                           = CHIP_RIU(u32Reg) & u16Msk;
    pstMultRingInfo->au32EntrySize[1] = (u16ValL | (u16ValH << 16)) << 4;

    u32Reg                        = 0x1227DC + enPortId * 0x100;
    u16Msk                        = 0x3;
    pstMultRingInfo->eEntryStatus = CHIP_RIU(u32Reg) & u16Msk;
}

void HAL_SCL_CHIP_GetMultiRingCurrentEntryInfo(MI_SCL_IMPL_MultiRingEntryInfoRes_t *pstMultRingInfo,
                                               MHalSclDmaPort_e                     enPortId)
{
    MI_U32 u32Reg;
    MI_U16 u16Msk;
    MI_U16 u16ValL;
    MI_U16 u16ValH;

    u32Reg                            = 0x122750 + enPortId * 0x100;
    u16Msk                            = 0xFF;
    pstMultRingInfo->u32EntryFrameIdx = CHIP_RIU(u32Reg) & u16Msk;
    u16Msk                            = 0xFF00;
    pstMultRingInfo->u32EntryChnIdx   = (CHIP_RIU(u32Reg) & u16Msk) >> 8;
    u32Reg                            = 0x122752 + enPortId * 0x100;
    u16Msk                            = 0x3;
    pstMultRingInfo->u32EntryIdx      = CHIP_RIU(u32Reg) & u16Msk;

    u16Msk                             = 0xFFFF;
    u32Reg                             = 0x122720 + enPortId * 0x100;
    u16ValL                            = CHIP_RIU(u32Reg) & u16Msk;
    u32Reg                             = 0x122722 + enPortId * 0x100;
    u16ValH                            = CHIP_RIU(u32Reg) & u16Msk;
    pstMultRingInfo->au64EntryStart[0] = (MI_U64)(u16ValL | (u16ValH << 16)) << 4;

    u32Reg                            = 0x122724 + enPortId * 0x100;
    u16ValL                           = CHIP_RIU(u32Reg) & u16Msk;
    u32Reg                            = 0x122726 + enPortId * 0x100;
    u16Msk                            = 0xFF;
    u16ValH                           = CHIP_RIU(u32Reg) & u16Msk;
    pstMultRingInfo->au32EntrySize[0] = (u16ValL | (u16ValH << 16)) << 4;

    u16Msk                            = 0xFFFF;
    u32Reg                            = 0x122728 + enPortId * 0x100;
    u16ValL                           = CHIP_RIU(u32Reg) & u16Msk;
    u32Reg                            = 0x12272A + enPortId * 0x100;
    u16ValH                           = CHIP_RIU(u32Reg) & u16Msk;
    pstMultRingInfo->au64EntryAddr[0] = (MI_U64)(u16ValL | (u16ValH << 16)) << 4;

    u32Reg                             = 0x12272C + enPortId * 0x100;
    u16ValL                            = CHIP_RIU(u32Reg) & u16Msk;
    u32Reg                             = 0x12272E + enPortId * 0x100;
    u16ValH                            = CHIP_RIU(u32Reg) & u16Msk;
    pstMultRingInfo->au64EntryStart[1] = (MI_U64)(u16ValL | (u16ValH << 16)) << 4;

    u32Reg                            = 0x122730 + enPortId * 0x100;
    u16ValL                           = CHIP_RIU(u32Reg) & u16Msk;
    u32Reg                            = 0x122732 + enPortId * 0x100;
    u16Msk                            = 0x7F;
    u16ValH                           = CHIP_RIU(u32Reg) & u16Msk;
    pstMultRingInfo->au32EntrySize[1] = (u16ValL | (u16ValH << 16)) << 4;

    u16Msk                            = 0xFFFF;
    u32Reg                            = 0x122734 + enPortId * 0x100;
    u16ValL                           = CHIP_RIU(u32Reg) & u16Msk;
    u32Reg                            = 0x122736 + enPortId * 0x100;
    u16ValH                           = CHIP_RIU(u32Reg) & u16Msk;
    pstMultRingInfo->au64EntryAddr[1] = (MI_U64)(u16ValL | (u16ValH << 16)) << 4;

    u32Reg                        = 0x122752 + enPortId * 0x100;
    u16Msk                        = 0xC;
    pstMultRingInfo->eEntryStatus = (CHIP_RIU(u32Reg) & u16Msk) >> 2;
}

void HAL_SCL_CHIP_CheckMultiRingEntryInfo(MI_SCL_IMPL_MultiRingEntryInfoRes_t *pstEntryInfo, MHalSclDmaPort_e enPortId)
{
    MI_SCL_IMPL_MultiRingEntryInfoRes_t stEntry;
    MI_U16                              u16RetryCnt = 4;

    do
    {
        CamOsMemset(&stEntry, 0, sizeof(stEntry));
        HAL_SCL_CHIP_GetMultiRingEntryInfo(&stEntry, enPortId);
        if (pstEntryInfo->au64EntryStart[0] == stEntry.au64EntryStart[0]
            || pstEntryInfo->au64EntryStart[1] == stEntry.au64EntryStart[1]
            || pstEntryInfo->au32EntrySize[0] == stEntry.au32EntrySize[0]
            || pstEntryInfo->au32EntrySize[1] == stEntry.au32EntrySize[1])
        {
            break;
        }
        pstEntryInfo->au64EntryStart[0] = stEntry.au64EntryStart[0];
        pstEntryInfo->au64EntryStart[1] = stEntry.au64EntryStart[1];
        pstEntryInfo->au32EntrySize[0]  = stEntry.au32EntrySize[0];
        pstEntryInfo->au32EntrySize[1]  = stEntry.au32EntrySize[1];
        u16RetryCnt--;
    } while (u16RetryCnt);
}

void HAL_SCL_CHIP_GetMultiRingHwInfo(MI_SCL_IMPL_MultiRingInfoRes_t *pstMultRingInfo, MHalSclDmaPort_e enPortId)
{
    MI_U8  u8EntryId;
    MI_U32 u32Reg;
    MI_U16 u16Msk;

    pstMultRingInfo->u32PlaneNum          = 2;
    u32Reg                                = 0x122704 + enPortId * 0x100;
    u16Msk                                = 0x8000;
    pstMultRingInfo->bMultiRingOn         = (CHIP_RIU(u32Reg) & u16Msk) >> 15;
    u32Reg                                = 0x12276E + enPortId * 0x100;
    u16Msk                                = 0xF000;
    pstMultRingInfo->u16FrameIdx          = (CHIP_RIU(u32Reg) & u16Msk) >> 12;
    u32Reg                                = 0x1227BE + enPortId * 0x100;
    u16Msk                                = 0xFFFF;
    pstMultRingInfo->u16LineCnt           = CHIP_RIU(u32Reg) & u16Msk;
    u32Reg                                = 0x1227D8 + enPortId * 0x100;
    u16Msk                                = 0xFF;
    pstMultRingInfo->u16MultiRingFrameIdx = CHIP_RIU(u32Reg) & u16Msk;
    u16Msk                                = 0xFF00;
    pstMultRingInfo->u16MultiRingChnIdx   = (CHIP_RIU(u32Reg) & u16Msk) >> 8;
    HAL_SCL_CHIP_GetMultiRingCurrentEntryInfo(&pstMultRingInfo->stCurEntry, enPortId);

    u32Reg = 0x1227D6 + enPortId * 0x100;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, 0x10, 0x10, NULL, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
    for (u8EntryId = 0; u8EntryId < MI_SCL_MULTI_RING_ENTRY_NUM; u8EntryId++)
    {
        HAL_SCL_UTILITY_W2BMsk(u32Reg, u8EntryId << 7, 0x180, NULL, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
        HAL_SCL_CHIP_GetMultiRingEntryInfo(&pstMultRingInfo->astEntry[u8EntryId], enPortId);
        HAL_SCL_CHIP_CheckMultiRingEntryInfo(&pstMultRingInfo->astEntry[u8EntryId], enPortId);
    }
}

MI_S32 HAL_SCL_CHIP_TrancePtsInfo(MI_SCL_IMPL_ChnRes_t *pstChnRes, MI_SCL_IMPL_PtsRegsInfo_t *pPtsRegsInfo)
{
    MI_S32 s32Ret = 0;

    if (!pPtsRegsInfo)
    {
        return -1;
    }

    switch (pstChnRes->stHalTopRes.eHalInMode)
    {
        case E_HAL_SCL_COMMON_INMODE_ISP:
            pPtsRegsInfo->u32ClrReg       = 0x1210D2;
            pPtsRegsInfo->u16ClrMask      = 0x2;
            pPtsRegsInfo->u32PopReg       = 0x1210D2;
            pPtsRegsInfo->u16PopMask      = 0x1;
            pPtsRegsInfo->u16SrcSelectVal = 0;
            pPtsRegsInfo->u32FrameIdReg   = 0x1210D6;
            pPtsRegsInfo->u16FrameIdMask  = 0xFF00;
            pPtsRegsInfo->u16FrameIdShift = 8;
            break;
        case E_HAL_SCL_COMMON_INMODE_VIF:
            pPtsRegsInfo->u32ClrReg       = 0x1210D2;
            pPtsRegsInfo->u16ClrMask      = 0x8;
            pPtsRegsInfo->u32PopReg       = 0x1210D2;
            pPtsRegsInfo->u16PopMask      = 0x4;
            pPtsRegsInfo->u16SrcSelectVal = 0x10;
            pPtsRegsInfo->u32FrameIdReg   = 0x1210D8;
            pPtsRegsInfo->u16FrameIdMask  = 0xFF;
            pPtsRegsInfo->u16FrameIdShift = 0;
            break;
        case E_HAL_SCL_COMMON_INMODE_RDMA:
            pPtsRegsInfo->u32ClrReg       = 0x1210D2;
            pPtsRegsInfo->u16ClrMask      = 0x200;
            pPtsRegsInfo->u32PopReg       = 0x1210D2;
            pPtsRegsInfo->u16PopMask      = 0x100;
            pPtsRegsInfo->u16SrcSelectVal = 0x40;
            pPtsRegsInfo->u32FrameIdReg   = 0x1210DA;
            pPtsRegsInfo->u16FrameIdMask  = 0xFF;
            pPtsRegsInfo->u16FrameIdShift = 0;
            break;
        default:
            CamOsPrintf("\0017enHalInMode %d ERR!  \n", pstChnRes->stHalTopRes.eHalInMode);
            s32Ret = -1;
            break;
    }
    pPtsRegsInfo->u32SrcSelectReg  = 0x1210D0;
    pPtsRegsInfo->u16SrcSelectMask = 0xF0;
    return s32Ret;
}

MI_S32 HAL_SCL_CHIP_PtsEn(MI_SCL_IMPL_ChnRes_t *pstChnRes, MI_BOOL bEn, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_S32 s32Rat = 0;
    MI_U32 u32Reg = 0x1210D0;
    MI_U16 u16Val = bEn ? 0x100 : 0;
    MI_U16 u16Msk = 0x100;

    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstChnRes, enRegMd);
    return s32Rat;
}

MI_S32 HAL_SCL_CHIP_PtsSetSrc(MI_SCL_IMPL_ChnRes_t *pstChnRes, MI_BOOL bCurRead, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_S32                    s32Rat = 0;
    MI_U32                    u32Reg = 0x1210D0;
    MI_U16                    u16Val;
    MI_U16                    u16Msk = 0xF0;
    MI_SCL_IMPL_PtsRegsInfo_t stPtsRegsInfo;

    CamOsMemset(&stPtsRegsInfo, 0, sizeof(stPtsRegsInfo));
    HAL_SCL_CHIP_TrancePtsInfo(pstChnRes, &stPtsRegsInfo);
    u16Val = bCurRead ? 0xF0 : stPtsRegsInfo.u16SrcSelectVal;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstChnRes, enRegMd);
    return s32Rat;
}

MI_S32 HAL_SCL_CHIP_PtsSetVencSrc(MI_SCL_IMPL_ChnRes_t *pstChnRes, MI_U8 u8Index, MI_SCL_IMPL_PtsType_e ePtsType,
                                  HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_S32 s32Rat = 0;
    MI_U32 u32Reg = 0x1210D0;
    MI_U16 u16Val = 0xD0;
    MI_U16 u16Msk = 0xF0;

    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstChnRes, enRegMd);
    u16Val = u8Index << 12;
    u16Msk = 0xF000;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstChnRes, enRegMd);
    return s32Rat;
}

MHalSclInputPortMode_e HAL_SCL_CHIP_PtsGetSrc(void)
{
    MI_U32                 u32Reg = 0x1210D0;
    MI_U16                 u16Val;
    MI_U16                 u16Shift = 4;
    MI_U16                 u16Msk   = 0xF0;
    MHalSclInputPortMode_e eInmode  = E_MHAL_SCL_INPUT_MODE_PAT;

    u16Val = (CHIP_RIU(u32Reg) & u16Msk) >> u16Shift;
    if (u16Val == 0)
    {
        eInmode = E_MHAL_SCL_INPUT_MODE_ISP;
    }
    else if (u16Val == 1)
    {
        eInmode = E_MHAL_SCL_INPUT_MODE_VIF;
    }
    if (u16Val == 4)
    {
        eInmode = E_MHAL_SCL_INPUT_MODE_RDMA;
    }
    else if (u16Val == 15)
    {
        eInmode = E_MHAL_SCL_INPUT_MODE_NUM;
    }
    else
    {
        CamOsPrintf("ERR val: %d\n", u16Val);
    }
    return eInmode;
}

MI_S32 HAL_SCL_CHIP_PtsSetFrameId(MI_SCL_IMPL_ChnRes_t *pstChnRes, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_S32                    s32Rat = 0;
    MI_U32                    u32Reg;
    MI_U16                    u16Val;
    MI_U16                    u16Msk;
    MI_SCL_IMPL_PtsRegsInfo_t stPtsRegsInfo;

    CamOsMemset(&stPtsRegsInfo, 0, sizeof(stPtsRegsInfo));
    HAL_SCL_CHIP_TrancePtsInfo(pstChnRes, &stPtsRegsInfo);
    u32Reg = stPtsRegsInfo.u32FrameIdReg;
    u16Val = (MI_U8)pstChnRes->pstSclOutBuffConfig->stCfg[E_MHAL_SCL_INPUT_PORT].stBufferInfo.u16TaskFence
             << stPtsRegsInfo.u16FrameIdShift;
    u16Msk = stPtsRegsInfo.u16FrameIdMask;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstChnRes, enRegMd);
    return s32Rat;
}

MI_U8 HAL_SCL_CHIP_PtsGetFrameId(void)
{
    MI_U32 u32Reg = 0x1210D6;
    MI_U8  u8Val;
    MI_U16 u16Msk = 0xFF;

    u8Val = CHIP_RIU(u32Reg) & u16Msk;
    return u8Val;
}

MI_S32 HAL_SCL_CHIP_PtsPop(MI_SCL_IMPL_ChnRes_t *pstChnRes, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_S32                    s32Rat = 0;
    MI_U32                    u32Reg;
    MI_U16                    u16Val;
    MI_U16                    u16Msk;
    MI_SCL_IMPL_PtsRegsInfo_t stPtsRegsInfo;

    CamOsMemset(&stPtsRegsInfo, 0, sizeof(stPtsRegsInfo));
    HAL_SCL_CHIP_TrancePtsInfo(pstChnRes, &stPtsRegsInfo);
    u32Reg = stPtsRegsInfo.u32PopReg;
    u16Val = stPtsRegsInfo.u16PopMask;
    u16Msk = stPtsRegsInfo.u16PopMask;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstChnRes, enRegMd);
    return s32Rat;
}

MI_S32 HAL_SCL_CHIP_PtsClr(MI_SCL_IMPL_ChnRes_t *pstChnRes, MI_BOOL bEn, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_S32                    s32Rat = 0;
    MI_U32                    u32Reg;
    MI_U16                    u16Val;
    MI_U16                    u16Msk;
    MI_SCL_IMPL_PtsRegsInfo_t stPtsRegsInfo;

    CamOsMemset(&stPtsRegsInfo, 0, sizeof(stPtsRegsInfo));
    HAL_SCL_CHIP_TrancePtsInfo(pstChnRes, &stPtsRegsInfo);
    u32Reg = stPtsRegsInfo.u32ClrReg;
    u16Val = bEn ? stPtsRegsInfo.u16ClrMask : 0;
    u16Msk = stPtsRegsInfo.u16ClrMask;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstChnRes, enRegMd);
    return s32Rat;
}

MI_U32 HAL_SCL_CHIP_PtsGetCnt(void)
{
    MI_U32 u32RegL = 0x1210CC;
    MI_U32 u32RegH = 0x1210CE;
    MI_U16 u16ValL;
    MI_U16 u16ValH;
    MI_U16 u16Msk = 0xFFFF;

    u16ValL = CHIP_RIU(u32RegL) & u16Msk;
    u16ValH = CHIP_RIU(u32RegH) & u16Msk;
    return u16ValL | (u16ValH << 16);
}

MI_BOOL HAL_SCL_CHIP_PtsFifoEmpty(void)
{
    MI_U32 u32Reg = 0x1210D0;
    MI_U16 u16Val;
    MI_U16 u16Msk   = 0x1;
    MI_U16 u16Shift = 0;

    u16Val = (CHIP_RIU(u32Reg) & u16Msk) >> u16Shift;
    return u16Val;
}

void HAL_SCL_CHIP_PtsInit(void)
{
    HAL_SCL_CHIP_PtsEn(NULL, FALSE, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
}

void HAL_SCL_CHIP_PtsDeInit(MI_SCL_IMPL_ChnRes_t *pstChnRes)
{
    HAL_SCL_CHIP_PtsEn(pstChnRes, FALSE, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
}

void HAL_SCL_CHIP_SetPipeDebug(MI_SCL_IMPL_ChnRes_t *pstChnRes, MHalSclDmaPort_e enPortId, MI_BOOL bEn)
{
    MI_U32                        u32Reg    = 0x12150A + enPortId * 0x100;
    MI_U16                        u16Val    = bEn ? 0x20 : 0;
    MI_U16                        u16Msk    = 0x20;
    HAL_SCL_UTILITY_RegModeType_e enRegMode = E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU;

    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstChnRes, enRegMode);
}

MI_BOOL HAL_SCL_CHIP_GetPipeDebug(MI_SCL_IMPL_ChnRes_t *pstChnRes, MHalSclDmaPort_e enPortId)
{
    MI_U32 u32Reg = 0x12150A + enPortId * 0x100;
    MI_U16 u16Val;
    MI_U16 u16Msk = 0x20;

    u16Val = CHIP_RIU(u32Reg) & u16Msk;
    return u16Val ? TRUE : FALSE;
}

void HAL_SCL_CHIP_DvFifoClear(MHalSclDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstChnRes,
                              HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U32 u32Reg = 0x1215F4 + enPortId * 0x100;
    MI_U16 u16Val = 0x2;
    MI_U16 u16Msk = 0x2;

    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstChnRes, enRegMd);
}

MI_BOOL HAL_SCL_CHIP_DvFifoEmpty(MHalSclDmaPort_e enPortId)
{
    MI_U32 u32Reg = 0x1215F4 + enPortId * 0x100;
    MI_U16 u16Val;
    MI_U16 u16Msk   = 0x4;
    MI_U16 u16Shift = 2;

    u16Val = (CHIP_RIU(u32Reg) & u16Msk) >> u16Shift;
    return !u16Val;
}

void HAL_SCL_CHIP_DvFifoPop(MHalSclDmaPort_e enPortId)
{
    MI_U32 u32Reg = 0x1215F4 + enPortId * 0x100;
    MI_U16 u16Val = 0x1;
    MI_U16 u16Msk = 0x1;

    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, NULL, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
}

MI_U16 HAL_SCL_CHIP_DvFifoRead(MHalSclDmaPort_e enPortId)
{
    MI_U32 u32Reg = 0x1215F2 + enPortId * 0x100;
    MI_U16 u16Val;
    MI_U16 u16Msk   = 0xFF00;
    MI_U16 u16Shift = 8;

    u16Val = (CHIP_RIU(u32Reg) & u16Msk) >> u16Shift;
    return u16Val;
}

void HAL_SCL_CHIP_DvFifoWrite(MI_U16 u16FrameIndex, MHalSclDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstChnRes,
                              HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U32 u32Reg = 0x1215F2 + enPortId * 0x100;
    MI_U16 u16Val = u16FrameIndex;
    MI_U16 u16Msk = 0xFF;

    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstChnRes, enRegMd);
}

void HAL_SCL_CHIP_CmdqWriteDelay(MI_SCL_IMPL_ChnRes_t *pstCtx, u16 u16DelayTimeNs)
{
    HAL_SCL_UTILITY_CmdqDelay(pstCtx, u16DelayTimeNs);
}

void HAL_SCL_CHIP_SetGopDoctorCfg(MI_SCL_IMPL_GopDoctorCfg_t *pstGopDoctorCfg)
{
    MI_U32                        u32Reg = 0x1210F8;
    MI_U16                        u16Val;
    MI_U16                        u16Msk;
    HAL_SCL_UTILITY_RegModeType_e enRegMd = E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU;

    if (pstGopDoctorCfg->bClear == TRUE)
    {
        u16Val = 0x4;
        u16Msk = 0x4;
    }
    else
    {
        u16Val = pstGopDoctorCfg->eSelectMode << 4;
        u16Msk = 0x10;
    }
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, NULL, enRegMd);
}

MI_BOOL HAL_SCL_CHIP_IsOutputVenc(MI_SCL_IMPL_OutputRes_t *pstOutputPortRes)
{
    if (pstOutputPortRes->stBindModeInfo.u8DevId == 0)
    {
        return TRUE;
    }
    return FALSE;
}

MI_BOOL HAL_SCL_CHIP_IsOutputJpeg(MI_SCL_IMPL_OutputRes_t *pstOutputPortRes)
{
    if (pstOutputPortRes->stBindModeInfo.u8DevId == MI_SCL_VENC_JPE_DEV_ID)
    {
        return TRUE;
    }
    return FALSE;
}

MI_BOOL HAL_SCL_CHIP_IsInputBlockbase(MI_SCL_IMPL_ChnRes_t *pstChnRes)
{
    MI_U16  u16MaxInputWidth = 0;
    MI_BOOL bRet             = FALSE;

    HAL_SCL_PLATFORM_GetInputMaxWidth(pstChnRes->eSrcSelect, &u16MaxInputWidth);
    if (CHIP_IS_420(pstChnRes->stInputPortRes[0].stInputBuffInfo.ePixelFormat))
    {
        bRet = (pstChnRes->stInputPortRes[0].stInputRect.u16Width > u16MaxInputWidth) ? TRUE : FALSE;
    }
    return bRet;
}

MI_BOOL HAL_SCL_CHIP_IsOutputBlockbase(MI_SCL_IMPL_OutputRes_t *pstOutputPortRes)
{
    MI_U16  u16MaxOutputWidth = 0;
    MI_BOOL bRet              = FALSE;

    HAL_SCL_PLATFORM_GetOutputMaxWidth(1 << pstOutputPortRes->eMhalDmaPortId, E_MI_SYS_COMPRESS_MODE_NONE, &u16MaxOutputWidth);
    if (CHIP_IS_420(pstOutputPortRes->stOutPutParam.ePixelFormat))
    {
        bRet = (pstOutputPortRes->stOutPutParam.stSCLOutputSize.u16Width > u16MaxOutputWidth) ? TRUE : FALSE;
    }
    return bRet;
}

void HAL_SCL_CHIP_BindMuxInit(MI_SCL_IMPL_ChnRes_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MHalSclDmaPort_e enPortId;
    MI_U32           u32Reg = 0x12101A;
    MI_U16           u16Val;
    MI_U16           u16Msk;

    for (enPortId = E_MHAL_SCL_OUTPUT_PORT0; enPortId < E_MHAL_SCL_OUTPUT_PORT3; enPortId++)
    {
        u16Val = 4 << (enPortId * 4);
        u16Msk = 0xF << (enPortId * 4);
        HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);
    }
}

void HAL_SCL_CHIP_GetActiveBuf(MHalSclOutputBufferConfig_t *pstSclOutBuffConfig, MHalSclDmaPort_e enPortId)
{
    MI_U32 u32RegAdr0L = CHIP_WDMA_REG(enPortId, 0, 0x0C);
    MI_U32 u32RegAdr0H = CHIP_WDMA_REG(enPortId, 0, 0x0E);
    MI_U16 u16MskAdr0L = 0xFFFF;
    MI_U16 u16MskAdr0H = 0xFFFF;
    MI_U16 u16Addr0L;
    MI_U16 u16Addr0H;

    u16Addr0L = CHIP_RIU(u32RegAdr0L) & u16MskAdr0L;
    u16Addr0H = CHIP_RIU(u32RegAdr0H) & u16MskAdr0H;
    pstSclOutBuffConfig->stCfg[enPortId].stBufferInfo.u64PhyAddr[0] = (((MI_U64)u16Addr0H << 16) + u16Addr0L) << 4;
}
