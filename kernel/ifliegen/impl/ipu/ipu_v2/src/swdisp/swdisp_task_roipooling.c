#include "mi_module_define.h"
#include "swdisp_task_common.h"
#include "swdisp_task_datatype.h"
#include "swdisp_task_roipooling.h"
#include "hal_ipu_public.h"
#include "hal_ipu_datatype.h"
#include "ipu_macros.h"

#define SWDISP_MAX(a, b)         ((a) > (b) ? (a) : (b))
#define SWDISP_MIN(a, b)         ((a) < (b) ? (a) : (b))
#define SWDISP_CLIP(val, lo, hi) SWDISP_MIN(SWDISP_MAX(val, lo), hi)

#define SWDISP_FIX_SHIFT 16
#define SWDISP_FIX_MASK  0xffff

int Get_SR256_Value(uint32_t coreIndex, uint32_t srBufId, void *sr_array)
{
    int SRCount = 2;
    int retVal  = 0;
    int SRIdx;

    for (SRIdx = 0; SRIdx < SRCount; SRIdx++)
    {
        int currentSRVal = Hal_Ipu_SrGetValue(coreIndex, E_IPU_SRV, srBufId + SRIdx, sr_array + SRIdx * 16);

        retVal |= currentSRVal;
    }

    return retVal;
}

int Set_SR256_Value(uint32_t coreIndex, uint32_t srBufId, void *sr_array)
{
    int SRCount = 2;
    int retVal  = 0;
    int SRIdx;

    for (SRIdx = 0; SRIdx < SRCount; SRIdx++)
    {
        int currentSRVal = Hal_Ipu_SrSetValue(coreIndex, E_IPU_SRV, srBufId + SRIdx, sr_array + SRIdx * 16);

        retVal |= currentSRVal;
    }

    return retVal;
}

EN_SWDISP_FUNC_STATUS sgs_swdisp_RoiPooling_param(SGS_U8 u8CoreIndex, void *param)
{
    ST_Swdisp_RoiPoolingParam_t *pInputParam = (ST_Swdisp_RoiPoolingParam_t *)param;
    ST_IPU_RoiPoolingParam_t     stIpuIsaParam;
    SGS_U32                      u32RegionCoordOffset = 0;
    SGS_U64                      uRegionCoordBaseAddr = 0;
    SGS_S16 *                    ps16CurRoi;
    uintptr_t                    ptrBaseCoordAddr;
    SGS_U8                       u8BatchOnC = 0;
    SGS_U16                      u16Scale;
    SGS_U8                       u8Rcshift;
    SGS_S32                      s32RoiStartW;
    SGS_S16                      s16RoiStartW;
    SGS_S32                      s32RoiStartH;
    SGS_S16                      s16RoiStartH;
    SGS_S32                      s32RoiEndW;
    SGS_S16                      s16RoiEndW;
    SGS_S32                      s32RoiEndH;
    SGS_S16                      s16RoiEndH;
    SGS_S16                      s16RoiWidth;
    SGS_S16                      s16RoiHeight;
    SGS_S32                      S32BinsizeW;
    SGS_S32                      S32BinsizeH;
    SGS_S16                      s16RoiAvgWidth;
    SGS_S16                      s16RoiAvgHeight;
    SGS_U16                      u16RoiStrideOnW;
    SGS_U16                      u16RoiStrideOnH;
    SGS_U16                      u16IncFlagOnW;
    SGS_U16                      u16IncFlagOnH;
    SGS_S16                      s16RoiStartIndexOnW  = -1;
    SGS_S16                      s16RoiStartIndexOnH  = -1;
    SGS_S16                      s16RoiEndIndexOnW    = -1;
    SGS_S16                      s16RoiEndIndexOnH    = -1;
    SGS_S16                      s16RoiStartWidthOnW  = -1;
    SGS_S16                      s16RoiEndWidthOnW    = -1;
    SGS_S16                      s16RoiStartHeightOnH = -1;
    SGS_S16                      s16RoiEndHeightOnH   = -1;
    SGS_S32                      s32WEndPrev;
    SGS_S32                      s32HEndPrev;
    SGS_S32                      s32RoiRegionStartPos = -1;
    SGS_S32                      s32FmapHeight;
    SGS_S32                      s32FmapWidth;
    SGS_S32                      s32OutputHeight;
    SGS_S32                      s32OutputWidth;
    SGS_S32                      h;
    SGS_S32                      w;
    SGS_U8                       u8InstParmBufId;
    SGS_U32                      u32BrBufIdOfCoord;
    SGS_BOOL                     bInvalidHwInstParam;
    SGS_U32                      u32Mask;
    SGS_U32                      u32Remainder;
    SGS_U32                      u32Threshold;
    SGS_U32                      u32ThresholdOfNeg;

    stIpuIsaParam.vp1_0 = 0;
    stIpuIsaParam.vp1_1 = 0;
    stIpuIsaParam.vp1_2 = 0;
    stIpuIsaParam.vp1_3 = 0;
    stIpuIsaParam.vp1_4 = 0;
    stIpuIsaParam.vp1_5 = 0;
    stIpuIsaParam.vp1_6 = 0;
    stIpuIsaParam.vp1_7 = 0;

    Hal_Ipu_SrGetValue(u8CoreIndex, E_IPU_SR32, pInputParam->sr32BufIdRoiCoordOffset, &u32RegionCoordOffset);
    Hal_Ipu_SrGetValue(u8CoreIndex, E_IPU_SR8, pInputParam->sr8BufIdBatchOnC, &u8BatchOnC);
    u8InstParmBufId = pInputParam->sr256BufIdResult;
    if (pInputParam->sr256BufIdResult & 0x80)
    {
        u8InstParmBufId &= 0x7f;
        u32BrBufIdOfCoord = 0;
        Hal_Ipu_SrGetValue(u8CoreIndex, E_IPU_SR16, pInputParam->br32BufIdRoiCoordBase, &u32BrBufIdOfCoord);
        if (u32BrBufIdOfCoord >= IPU_BR32_NUM)
        {
            return E_SWDISP_FUNC_INVALIDPARAM;
        }
        Hal_Ipu_Get_Br(u8CoreIndex, u32BrBufIdOfCoord, &uRegionCoordBaseAddr);
    }
    else
    {
        Hal_Ipu_Get_Br(u8CoreIndex, pInputParam->br32BufIdRoiCoordBase, &uRegionCoordBaseAddr);
    }
    bInvalidHwInstParam = 0;
    if (uRegionCoordBaseAddr == 0)
    {
        return E_SWDISP_FUNC_INVALIDPARAM;
    }

    ptrBaseCoordAddr = (uintptr_t)MI_IPU_TASK_SwdispPa2Va(u8CoreIndex, uRegionCoordBaseAddr << 4);
    if (ptrBaseCoordAddr == 0)
    {
        return E_SWDISP_FUNC_UNEXPECTED;
    }
    if (((SGS_U64)u32RegionCoordOffset + IPU_ROI_COORD_NUM) * sizeof(SGS_S16) > MI_IPU_TASK_SwdispGetSize(u8CoreIndex, uRegionCoordBaseAddr << 4))
    {
        return E_SWDISP_FUNC_INVALIDPARAM;
    }
    ps16CurRoi = (SGS_S16 *)ptrBaseCoordAddr + u32RegionCoordOffset;

    u16Scale          = pInputParam->u16Scale;
    u8Rcshift         = pInputParam->u8Rcshift;
    u32Mask           = (1 << u8Rcshift) - 1;
    u32Threshold      = u32Mask >> 1;
    u32ThresholdOfNeg = u32Threshold + 1;

    s32RoiStartW = ps16CurRoi[1] * u16Scale;
    s16RoiStartW = s32RoiStartW >> u8Rcshift;
    u32Remainder = s32RoiStartW & u32Mask;
    if (s32RoiStartW < 0)
    {
        if (u32Remainder > u32ThresholdOfNeg)
        {
            s16RoiStartW++;
        }
    }
    else if (u32Remainder > u32Threshold)
    {
        s16RoiStartW++;
    }

    s32RoiStartH = ps16CurRoi[2] * u16Scale;
    s16RoiStartH = s32RoiStartH >> u8Rcshift;
    u32Remainder = s32RoiStartH & u32Mask;
    if (s32RoiStartH < 0)
    {
        if (u32Remainder > u32ThresholdOfNeg)
        {
            s16RoiStartH++;
        }
    }
    else if (u32Remainder > u32Threshold)
    {
        s16RoiStartH++;
    }

    s32RoiEndW = ps16CurRoi[3] * u16Scale;
    s16RoiEndW = s32RoiEndW >> u8Rcshift;
    u32Remainder = s32RoiEndW & u32Mask;
    if (s32RoiEndW < 0)
    {
        if (u32Remainder > u32ThresholdOfNeg)
        {
            s16RoiEndW++;
        }
    }
    else if (u32Remainder > u32Threshold)
    {
        s16RoiEndW++;
    }

    s32RoiEndH = ps16CurRoi[4] * u16Scale;
    s16RoiEndH = s32RoiEndH >> u8Rcshift;
    u32Remainder = s32RoiEndH & u32Mask;
    if (s32RoiEndH < 0)
    {
        if (u32Remainder > u32ThresholdOfNeg)
        {
            s16RoiEndH++;
        }
    }
    else if (u32Remainder > u32Threshold)
    {
        s16RoiEndH++;
    }

    s16RoiWidth  = SWDISP_MAX(s16RoiEndW - s16RoiStartW + 1, 1);
    s16RoiHeight = SWDISP_MAX(s16RoiEndH - s16RoiStartH + 1, 1);

    S32BinsizeW    = (s16RoiWidth << SWDISP_FIX_SHIFT) / pInputParam->u16OutputWidth;
    S32BinsizeH    = (s16RoiHeight << SWDISP_FIX_SHIFT) / pInputParam->u16OutputHeight;
    s16RoiAvgWidth = S32BinsizeW >> SWDISP_FIX_SHIFT;
    if (S32BinsizeW & SWDISP_FIX_MASK)
    {
        s16RoiAvgWidth++;
    }
    s16RoiAvgHeight = S32BinsizeH >> SWDISP_FIX_SHIFT;
    if (S32BinsizeH & SWDISP_FIX_MASK)
    {
        s16RoiAvgHeight++;
    }
    u16RoiStrideOnW = 0;
    u16RoiStrideOnH = 0;
    u16IncFlagOnW   = 0;
    u16IncFlagOnH   = 0;

    s32FmapHeight   = pInputParam->u16FmapHeight;
    s32FmapWidth    = pInputParam->u16FmapWidth;
    s32OutputHeight = pInputParam->u16OutputHeight;
    s32OutputWidth  = pInputParam->u16OutputWidth;
    for (h = 0; h < s32OutputHeight; h++)
    {
        for (w = 0; w < s32OutputWidth; w++)
        {
            SGS_S64  s64HStart = h * S32BinsizeH;
            SGS_S64  s64HEnd   = (h + 1) * S32BinsizeH;
            SGS_S64  s64WStart = w * S32BinsizeW;
            SGS_S64  s64WEnd   = (w + 1) * S32BinsizeW;
            SGS_S32  s32HStart = s64HStart >> SWDISP_FIX_SHIFT;
            SGS_S32  s32WStart = s64WStart >> SWDISP_FIX_SHIFT;
            SGS_S32  s32HEnd   = s64HEnd >> SWDISP_FIX_SHIFT;
            SGS_S32  s32WEnd   = s64WEnd >> SWDISP_FIX_SHIFT;
            SGS_BOOL bEmpty;

            if (s64HEnd & SWDISP_FIX_MASK)
            {
                s32HEnd++;
            }
            if (s64WEnd & SWDISP_FIX_MASK)
            {
                s32WEnd++;
            }
            s32HStart = SWDISP_CLIP(s32HStart + s16RoiStartH, 0, s32FmapHeight);
            s32HEnd   = SWDISP_CLIP(s32HEnd + s16RoiStartH, 0, s32FmapHeight);
            s32WStart = SWDISP_CLIP(s32WStart + s16RoiStartW, 0, s32FmapWidth);
            s32WEnd   = SWDISP_CLIP(s32WEnd + s16RoiStartW, 0, s32FmapWidth);
            bEmpty    = (s32WEnd <= s32WStart) || (s32HEnd <= s32HStart);
            if (!bEmpty)
            {
                s32RoiRegionStartPos = s32HStart * s32FmapWidth + s32WStart;
                s16RoiStartIndexOnW  = w;
                s16RoiEndIndexOnW    = w;
                s16RoiStartWidthOnW  = s32WEnd - s32WStart;
                s16RoiEndWidthOnW    = s32WEnd - s32WStart;
                s16RoiStartIndexOnH  = h;
                s16RoiEndIndexOnH    = h;
                s16RoiStartHeightOnH = s32HEnd - s32HStart;
                s16RoiEndHeightOnH   = s32HEnd - s32HStart;
                goto found;
            }
        }
    }
    bInvalidHwInstParam = 1;

found:
    for (w = s16RoiStartIndexOnW; w < s32OutputWidth; w++)
    {
        SGS_S64  s64WStart = ((w * s16RoiWidth) << SWDISP_FIX_SHIFT) / s32OutputWidth;
        SGS_S64  s64WEnd   = (((w + 1) * s16RoiWidth) << SWDISP_FIX_SHIFT) / s32OutputWidth;
        SGS_S32  s32WStart = s64WStart >> SWDISP_FIX_SHIFT;
        SGS_S32  s32WEnd   = s64WEnd >> SWDISP_FIX_SHIFT;
        SGS_BOOL bEmptyOnW;

        if (s64WEnd & SWDISP_FIX_MASK)
        {
            s32WEnd++;
        }
        s32WStart  = SWDISP_CLIP(s32WStart + s16RoiStartW, 0, s32FmapWidth);
        s32WEnd    = SWDISP_CLIP(s32WEnd + s16RoiStartW, 0, s32FmapWidth);
        bEmptyOnW = s32WEnd <= s32WStart;
        if (!bEmptyOnW)
        {
            s16RoiEndIndexOnW  = w;
            s16RoiEndWidthOnW = s32WEnd - s32WStart;
            if (s32WEnd - s32WStart == s16RoiAvgWidth)
            {
                u16IncFlagOnW &= ~(1 << w);
            }
            else if (s32WEnd - s32WStart == s16RoiAvgWidth + 1)
            {
                u16IncFlagOnW |= 1 << w;
            }
            else if (s32WEnd < s32FmapWidth)
            {
                bInvalidHwInstParam = 1;
            }

            s32WEndPrev = s64WStart >> SWDISP_FIX_SHIFT;
            if (s64WStart & SWDISP_FIX_MASK)
            {
                s32WEndPrev++;
            }
            s32WEndPrev = SWDISP_CLIP(s32WEndPrev + s16RoiStartW, 0, s32FmapWidth);
            if (s32WStart == s32WEndPrev)
            {
                u16RoiStrideOnW |= 1 << w;
            }
            else if (s32WStart == s32WEndPrev - 1)
            {
                u16RoiStrideOnW &= ~(1 << w);
            }
            else
            {
                bInvalidHwInstParam = 1;
            }
        }
    }

    for (h = s16RoiStartIndexOnH; h < s32OutputHeight; h++)
    {
        SGS_S64  s64HStart = ((h * s16RoiHeight) << SWDISP_FIX_SHIFT) / s32OutputHeight;
        SGS_S64  s64HEnd   = (((h + 1) * s16RoiHeight) << SWDISP_FIX_SHIFT) / s32OutputHeight;
        SGS_S32  s32HStart = s64HStart >> SWDISP_FIX_SHIFT;
        SGS_S32  s32HEnd   = s64HEnd >> SWDISP_FIX_SHIFT;
        SGS_BOOL bEmptyOnH;

        if (s64HEnd & SWDISP_FIX_MASK)
        {
            s32HEnd++;
        }
        s32HStart  = SWDISP_CLIP(s32HStart + s16RoiStartH, 0, s32FmapHeight);
        s32HEnd    = SWDISP_CLIP(s32HEnd + s16RoiStartH, 0, s32FmapHeight);
        bEmptyOnH = s32HEnd <= s32HStart;
        if (!bEmptyOnH)
        {
            s16RoiEndIndexOnH  = h;
            s16RoiEndHeightOnH = s32HEnd - s32HStart;
            if (s32HEnd - s32HStart == s16RoiAvgHeight)
            {
                u16IncFlagOnH &= ~(1 << h);
            }
            else if (s32HEnd - s32HStart == s16RoiAvgHeight + 1)
            {
                u16IncFlagOnH |= 1 << h;
            }
            else if (s32HEnd < s32FmapHeight)
            {
                bInvalidHwInstParam = 1;
            }

            s32HEndPrev = s64HStart >> SWDISP_FIX_SHIFT;
            if (s64HStart & SWDISP_FIX_MASK)
            {
                s32HEndPrev++;
            }
            s32HEndPrev = SWDISP_CLIP(s32HEndPrev + s16RoiStartH, 0, s32FmapHeight);
            if (s32HStart == s32HEndPrev)
            {
                u16RoiStrideOnH |= 1 << h;
            }
            else if (s32HStart == s32HEndPrev - 1)
            {
                u16RoiStrideOnH &= ~(1 << h);
            }
            else
            {
                bInvalidHwInstParam = 1;
            }
        }
    }

    if (!bInvalidHwInstParam)
    {
        stIpuIsaParam.roi_start_width         = s16RoiStartWidthOnW;
        stIpuIsaParam.roi_start_height        = s16RoiStartHeightOnH;
        stIpuIsaParam.roi_end_width           = s16RoiEndWidthOnW;
        stIpuIsaParam.roi_end_height          = s16RoiEndHeightOnH;
        stIpuIsaParam.roi_start_index_width   = (s32OutputWidth - 1) - s16RoiStartIndexOnW;
        stIpuIsaParam.roi_end_index_width     = (s32OutputWidth - 1) - s16RoiEndIndexOnW;
        stIpuIsaParam.roi_start_index_height  = (s32OutputHeight - 1) - s16RoiStartIndexOnH;
        stIpuIsaParam.roi_end_index_height    = (s32OutputHeight - 1) - s16RoiEndIndexOnH;
        stIpuIsaParam.roi_inc_width           = u16IncFlagOnW;
        stIpuIsaParam.roi_inc_height          = u16IncFlagOnH;
        stIpuIsaParam.roi_stride_width        = u16RoiStrideOnW;
        stIpuIsaParam.roi_stride_height       = u16RoiStrideOnH;
        stIpuIsaParam.raddr0                  = s32RoiRegionStartPos;
        stIpuIsaParam.roi_pooling_done_height = s32OutputHeight;
        stIpuIsaParam.roi_pooling_done_width  = s32OutputWidth;
        stIpuIsaParam.image_height            = s32FmapHeight;
        stIpuIsaParam.image_width             = s32FmapWidth;
        stIpuIsaParam.roi_avg_height          = s16RoiAvgHeight;
        stIpuIsaParam.roi_avg_width           = s16RoiAvgWidth;
        stIpuIsaParam.image_num               = s32FmapHeight * s32FmapWidth;
        stIpuIsaParam.waddr                   = 0;
        stIpuIsaParam.shift_acc               = 0;
        stIpuIsaParam.length0                 = u8BatchOnC;
        stIpuIsaParam.mean_en                 = 0;
        stIpuIsaParam.roi_en                  = 1;
        stIpuIsaParam.second_out_en           = 0;
        stIpuIsaParam.shift_div               = 0;
        stIpuIsaParam.data_format             = pInputParam->u8DataFormat;
    }
    else
    {
        stIpuIsaParam.roi_start_index_width = 0;
        stIpuIsaParam.roi_end_index_width   = s32OutputWidth;
    }
    Set_SR256_Value(u8CoreIndex, u8InstParmBufId, &stIpuIsaParam);

    return E_SWDISP_FUNC_SUCCESS;
}
