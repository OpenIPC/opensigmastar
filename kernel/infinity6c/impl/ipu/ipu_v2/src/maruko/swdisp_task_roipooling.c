#include "../../../../../interface/include/ipu/swdisp_task_common.h"
#include "../../../../../interface/include/ipu/swdisp_task_datatype.h"
#include "../../../../../interface/include/ipu/swdisp_task_roipooling.h"
#include "../../../../../interface/include/ipu/hal_ipu_public.h"
#include "../../../../../interface/include/ipu/hal_ipu_datatype.h"

#define SWDISP_MAX(a, b)         ((a) > (b) ? (a) : (b))
#define SWDISP_MIN(a, b)         ((a) < (b) ? (a) : (b))
#define SWDISP_CLIP(val, lo, hi) SWDISP_MIN(SWDISP_MAX(val, lo), hi)

#define SWDISP_FIX_SHIFT      16
#define SWDISP_FIX_MASK       0xffff
#define SWDISP_FIX_FLOOR(val) ((SGS_S32)((val) >> SWDISP_FIX_SHIFT))
#define SWDISP_FIX_CEIL(val)  (SWDISP_FIX_FLOOR(val) + (((val)&SWDISP_FIX_MASK) ? 1 : 0))

#define SWDISP_MAX_ROI_START_POS 0x4000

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
    ST_Swdisp_RoiPoolingParam_t *pInputParam          = (ST_Swdisp_RoiPoolingParam_t *)param;
    ST_IPU_RoiPoolingParam_t     stIpuIsaParam        = {0};
    SGS_U32                      u32RegionCoordOffset = 0;
    uintptr_t                    uRegionCoordBaseAddr = 0;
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
    SGS_U16                      u16RoiStrideOnW = 0;
    SGS_U16                      u16RoiStrideOnH = 0;
    SGS_U16                      u16IncFlagOnW   = 0;
    SGS_U16                      u16IncFlagOnH   = 0;
    SGS_S16                      s16RoiStartIndexOnW;
    SGS_S16                      s16RoiStartIndexOnH;
    SGS_S16                      s16RoiEndIndexOnW;
    SGS_S16                      s16RoiEndIndexOnH;
    SGS_S16                      s16RoiStartWidthOnW;
    SGS_S16                      s16RoiEndWidthOnW;
    SGS_S16                      s16RoiStartHeightOnH;
    SGS_S16                      s16RoiEndHeightOnH;
    SGS_S32                      s32WEndPrev;
    SGS_S32                      s32HEndPrev;
    SGS_S32                      s32RoiRegionStartPos;
    SGS_S32                      s32FmapHeight;
    SGS_S32                      s32FmapWidth;
    SGS_S32                      s32OutputIdxOnH;
    SGS_S32                      s32OutputIdxOnW;
    SGS_S32                      s32OutputHeight;
    SGS_S32                      s32OutputWidth;
    SGS_S32                      s32ImageWidth;
    SGS_S32                      s32ImageHeight;
    SGS_S32                      h;
    SGS_S32                      w;

    Hal_Ipu_SrGetValue(u8CoreIndex, E_IPU_SR32, pInputParam->sr32BufIdRoiCoordOffset, &u32RegionCoordOffset);
    Hal_Ipu_SrGetValue(u8CoreIndex, E_IPU_SR8, pInputParam->sr8BufIdBatchOnC, &u8BatchOnC);
    Hal_Ipu_Get_Br(u8CoreIndex, pInputParam->br32BufIdRoiCoordBase, (uint32_t *)&uRegionCoordBaseAddr);
    if (uRegionCoordBaseAddr == 0)
    {
        return E_SWDISP_FUNC_INVALIDPARAM;
    }

    ptrBaseCoordAddr = (uintptr_t)Swdisp_Pa2Va(u8CoreIndex, uRegionCoordBaseAddr);
    ps16CurRoi       = (SGS_S16 *)ptrBaseCoordAddr + u32RegionCoordOffset;

    u16Scale     = pInputParam->u16Scale;
    u8Rcshift    = pInputParam->u8Rcshift;
    s32RoiStartW = ps16CurRoi[1] * u16Scale;
    s16RoiStartW = s32RoiStartW >> u8Rcshift;
    s32RoiStartH = ps16CurRoi[2] * u16Scale;
    s16RoiStartH = s32RoiStartH >> u8Rcshift;
    s32RoiEndW   = ps16CurRoi[3] * u16Scale;
    s16RoiEndW   = s32RoiEndW >> u8Rcshift;
    s32RoiEndH   = ps16CurRoi[4] * u16Scale;
    s16RoiEndH   = s32RoiEndH >> u8Rcshift;
    s16RoiWidth  = SWDISP_MAX(s16RoiEndW + 1 - s16RoiStartW, 1);
    s16RoiHeight = SWDISP_MAX(s16RoiEndH + 1 - s16RoiStartH, 1);

    s32OutputWidth  = pInputParam->u16OutputWidth;
    s32OutputHeight = pInputParam->u16OutputHeight;
    S32BinsizeW     = (s16RoiWidth << SWDISP_FIX_SHIFT) / s32OutputWidth;
    S32BinsizeH     = (s16RoiHeight << SWDISP_FIX_SHIFT) / s32OutputHeight;
    s16RoiAvgWidth  = SWDISP_FIX_CEIL(S32BinsizeW);
    s16RoiAvgHeight = SWDISP_FIX_CEIL(S32BinsizeH);

    s32FmapHeight        = pInputParam->u16FmapHeight;
    s32FmapWidth         = pInputParam->u16FmapWidth;
    s32ImageHeight       = s32FmapHeight;
    s32ImageWidth        = s32FmapWidth;
    s32RoiRegionStartPos = -1;
    s32OutputIdxOnH      = 0;
    s32OutputIdxOnW      = 0;
    s32HEndPrev          = 0;
    for (h = 0; h < s32OutputHeight; h++)
    {
        SGS_S64 s64HStart = s32HEndPrev;
        SGS_S64 s64HEnd   = s32HEndPrev + S32BinsizeH;
        SGS_S64 s64WStart;
        SGS_S64 s64WEnd;
        SGS_S32 s32HStart;
        SGS_S32 s32WStart;
        SGS_S32 s32HEnd;
        SGS_S32 s32WEnd;
        SGS_BOOL bEmpty;

        s32HEndPrev = s64HEnd;
        s32HStart   = SWDISP_CLIP(SWDISP_FIX_FLOOR(s64HStart) + s16RoiStartH, 0, s32FmapHeight);
        s32HEnd     = SWDISP_CLIP(SWDISP_FIX_CEIL(s64HEnd) + s16RoiStartH, 0, s32FmapHeight);

        s32WEndPrev = 0;
        for (w = 0; w < s32OutputWidth; w++)
        {
            s64WStart   = s32WEndPrev;
            s64WEnd     = s32WEndPrev + S32BinsizeW;
            s32WEndPrev = s64WEnd;
            s32WStart   = SWDISP_CLIP(SWDISP_FIX_FLOOR(s64WStart) + s16RoiStartW, 0, s32FmapWidth);
            s32WEnd     = SWDISP_CLIP(SWDISP_FIX_CEIL(s64WEnd) + s16RoiStartW, 0, s32FmapWidth);

            bEmpty = (s32WEnd <= s32WStart) || (s32HEnd <= s32HStart);
            if (!bEmpty)
            {
                s32RoiRegionStartPos = s32HStart * s32FmapWidth + s32WStart;
                s32OutputIdxOnH      = h;
                s32OutputIdxOnW      = w;
                s16RoiStartWidthOnW  = s32WEnd - s32WStart;
                s16RoiEndWidthOnW    = s32WEnd - s32WStart;
                s16RoiStartHeightOnH = s32HEnd - s32HStart;
                s16RoiEndHeightOnH   = s32HEnd - s32HStart;
                goto found;
            }
        }
    }

    return E_SWDISP_FUNC_INVALIDPARAM;

found:
    if (s32RoiRegionStartPos > SWDISP_MAX_ROI_START_POS)
    {
        return E_SWDISP_FUNC_INVALIDPARAM;
    }

    s16RoiStartIndexOnW = s32OutputIdxOnW;
    s16RoiEndIndexOnW   = s32OutputIdxOnW;
    for (w = s16RoiStartIndexOnW; w < s32OutputWidth; w++)
    {
        SGS_S64 s64WStart = ((w * s16RoiWidth) << SWDISP_FIX_SHIFT) / s32OutputWidth;
        SGS_S64 s64WEnd   = (((w + 1) * s16RoiWidth) << SWDISP_FIX_SHIFT) / s32OutputWidth;
        SGS_S32 s32WStart = SWDISP_CLIP(SWDISP_FIX_FLOOR(s64WStart) + s16RoiStartW, 0, s32FmapWidth);
        SGS_S32 s32WEnd   = SWDISP_CLIP(SWDISP_FIX_CEIL(s64WEnd) + s16RoiStartW, 0, s32FmapWidth);
        SGS_BOOL bEmptyOnW = s32WEnd <= s32WStart;

        if (!bEmptyOnW)
        {
            s16RoiEndIndexOnW = w;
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
                return E_SWDISP_FUNC_INVALIDPARAM;
            }

            s32WEndPrev = SWDISP_CLIP(SWDISP_FIX_CEIL(s64WStart) + s16RoiStartW, 0, s32FmapWidth);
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
                return E_SWDISP_FUNC_INVALIDPARAM;
            }
        }
    }

    s16RoiStartIndexOnH = s32OutputIdxOnH;
    s16RoiEndIndexOnH   = s32OutputIdxOnH;
    for (h = s16RoiStartIndexOnH; h < s32OutputHeight; h++)
    {
        SGS_S64 s64HStart = ((h * s16RoiHeight) << SWDISP_FIX_SHIFT) / s32OutputHeight;
        SGS_S64 s64HEnd   = (((h + 1) * s16RoiHeight) << SWDISP_FIX_SHIFT) / s32OutputHeight;
        SGS_S32 s32HStart = SWDISP_CLIP(SWDISP_FIX_FLOOR(s64HStart) + s16RoiStartH, 0, s32FmapHeight);
        SGS_S32 s32HEnd   = SWDISP_CLIP(SWDISP_FIX_CEIL(s64HEnd) + s16RoiStartH, 0, s32FmapHeight);
        SGS_BOOL bEmptyOnH = s32HEnd <= s32HStart;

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
                return E_SWDISP_FUNC_INVALIDPARAM;
            }

            s32HEndPrev = SWDISP_CLIP(SWDISP_FIX_CEIL(s64HStart) + s16RoiStartH, 0, s32FmapHeight);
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
                return E_SWDISP_FUNC_INVALIDPARAM;
            }
        }
    }

    stIpuIsaParam.roi_start_width         = s16RoiStartWidthOnW;
    stIpuIsaParam.roi_end_width           = s16RoiEndWidthOnW;
    stIpuIsaParam.roi_start_height        = s16RoiStartHeightOnH;
    stIpuIsaParam.roi_end_height          = s16RoiEndHeightOnH;
    stIpuIsaParam.roi_start_index_width   = (s32OutputWidth - 1) - s32OutputIdxOnW;
    stIpuIsaParam.roi_end_index_width     = (s32OutputWidth - 1) - s16RoiEndIndexOnW;
    stIpuIsaParam.roi_start_index_height  = (s32OutputHeight - 1) - s32OutputIdxOnH;
    stIpuIsaParam.roi_end_index_height    = (s32OutputHeight - 1) - s16RoiEndIndexOnH;
    stIpuIsaParam.waddr                   = 0;
    stIpuIsaParam.raddr0                  = s32RoiRegionStartPos;
    stIpuIsaParam.length0                 = u8BatchOnC;
    stIpuIsaParam.mean_en                 = 0;
    stIpuIsaParam.image_num               = s32ImageHeight * s32ImageWidth;
    stIpuIsaParam.image_width             = s32ImageWidth;
    stIpuIsaParam.image_height            = s32ImageHeight;
    stIpuIsaParam.roi_stride_width        = u16RoiStrideOnW;
    stIpuIsaParam.roi_stride_height       = u16RoiStrideOnH;
    stIpuIsaParam.roi_pooling_done_width  = s32OutputWidth;
    stIpuIsaParam.roi_pooling_done_height = s32OutputHeight;
    stIpuIsaParam.roi_avg_width           = s16RoiAvgWidth;
    stIpuIsaParam.roi_avg_height          = s16RoiAvgHeight;
    stIpuIsaParam.roi_inc_width           = u16IncFlagOnW;
    stIpuIsaParam.roi_inc_height          = u16IncFlagOnH;
    stIpuIsaParam.shift_div               = 0;
    stIpuIsaParam.data_format             = pInputParam->u8DataFormat;
    stIpuIsaParam.roi_en                  = 1;
    stIpuIsaParam.shift_acc               = 0;
    stIpuIsaParam.second_out_en           = 0;
    Set_SR256_Value(u8CoreIndex, pInputParam->sr256BufIdResult, &stIpuIsaParam);

    return E_SWDISP_FUNC_SUCCESS;
}
