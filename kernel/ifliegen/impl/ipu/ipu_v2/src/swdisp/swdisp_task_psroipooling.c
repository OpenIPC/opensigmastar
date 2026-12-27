#include "mi_module_define.h"
#include "swdisp_task_common.h"
#include "swdisp_task_datatype.h"
#include "swdisp_task_psroipooling.h"
#include "swdisp_task_roipooling.h"
#include "hal_ipu_public.h"
#include "hal_ipu_datatype.h"
#include "ipu_macros.h"

#define SWDISP_MAX(a, b) ((a) > (b) ? (a) : (b))
#define SWDISP_MIN(a, b) ((a) < (b) ? (a) : (b))

EN_SWDISP_FUNC_STATUS sgs_swdisp_PsRoiPooling_param(SGS_U8 u8CoreIndex, void *param)
{
    ST_Swdisp_PsRoiPoolingParam_t *pInputParam          = (ST_Swdisp_PsRoiPoolingParam_t *)param;
    ST_IPU_RoiPoolingParam_t       stIpuIsaParam;
    SGS_U32                        u32RegionCoordOffset = 0;
    SGS_U64                        uRegionCoordBaseAddr = 0;
    SGS_U8                         u8BatchOnC           = 0;
    SGS_U8                         u8OutputPosIdx       = 0;
    SGS_U8                         u8Policy             = 0;
    SGS_U16                        u16RegionIndex       = 0;
    SGS_U8                         u8WorkCoreCount      = 1;
    uintptr_t                      ptrBaseCoordAddr;
    SGS_S16 *                      ps16CurRoi;
    SGS_S32                        s32Scale;
    SGS_S32                        s32Rcshift;
    SGS_S32                        s32ConstQuant;
    SGS_S32                        s32RoiStartW, s32RoiStartH, s32RoiEndW, s32RoiEndH;
    SGS_S32                        s32RoiWidth, s32RoiHeight;
    SGS_S32                        s32BinsizeW, s32BinsizeH;
    SGS_S32                        ph, pw;
    SGS_S16                        s16HStartIndex, s16HEndIndex;
    SGS_U32                        u32Mask;
    SGS_S16                        s16WStartIndex, s16WEndIndex;
    SGS_S16                        s16AvgHeight, s16AvgWidth;
    SGS_BOOL                       bEmpty;
    SGS_U32                        u32FmapSizeOnWh;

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
    Hal_Ipu_SrGetValue(u8CoreIndex, E_IPU_SR8, pInputParam->sr8OutputPosIdx, &u8OutputPosIdx);
    Hal_Ipu_SrGetValue(u8CoreIndex, E_IPU_SR8, pInputParam->sr8ProcessPolicy, &u8Policy);
    Hal_Ipu_SrGetValue(u8CoreIndex, E_IPU_SR16, pInputParam->sr16RegionIndex, &u16RegionIndex);
    Hal_Ipu_SrGetValue(u8CoreIndex, E_IPU_SR8, pInputParam->sr8WorkCoreCount, &u8WorkCoreCount);
    Hal_Ipu_Get_Br(u8CoreIndex, pInputParam->br32BufIdRoiCoordBase, &uRegionCoordBaseAddr);
    if (uRegionCoordBaseAddr == 0 || !u8WorkCoreCount)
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

    s32Scale      = pInputParam->u16Scale;
    s32Rcshift    = pInputParam->u8Rcshift;
    s32ConstQuant = pInputParam->s32ZeroPoint;

    s32RoiStartW = ps16CurRoi[1] * s32Scale;
    s32RoiStartH = ps16CurRoi[2] * s32Scale;
    s32RoiEndW   = ps16CurRoi[3] * s32Scale + s32Scale;
    s32RoiEndH   = ps16CurRoi[4] * s32Scale + s32Scale;

    s32RoiWidth  = SWDISP_MAX(s32RoiEndW - s32RoiStartW, s32ConstQuant);
    s32RoiHeight = SWDISP_MAX(s32RoiEndH - s32RoiStartH, s32ConstQuant);
    s32BinsizeW  = s32RoiWidth / pInputParam->u16OutputWidth;
    s32BinsizeH  = s32RoiHeight / pInputParam->u16OutputHeight;
    ph           = u8OutputPosIdx / pInputParam->u16OutputWidth;
    pw           = u8OutputPosIdx % pInputParam->u16OutputWidth;

    s16HStartIndex = (ph * s32RoiHeight / pInputParam->u16OutputHeight + s32RoiStartH) >> s32Rcshift;
    s16HEndIndex   = ((ph + 1) * s32RoiHeight / pInputParam->u16OutputHeight + s32RoiStartH) >> s32Rcshift;
    u32Mask        = (1 << s32Rcshift) - 1;
    if (((ph + 1) * s32RoiHeight / pInputParam->u16OutputHeight + s32RoiStartH) & u32Mask)
    {
        s16HEndIndex++;
    }
    s16WStartIndex = (pw * s32RoiWidth / pInputParam->u16OutputWidth + s32RoiStartW) >> s32Rcshift;
    s16WEndIndex   = ((pw + 1) * s32RoiWidth / pInputParam->u16OutputWidth + s32RoiStartW) >> s32Rcshift;
    if (((pw + 1) * s32RoiWidth / pInputParam->u16OutputWidth + s32RoiStartW) & u32Mask)
    {
        s16WEndIndex++;
    }
    s16AvgHeight = s32BinsizeH >> s32Rcshift;
    if (s32BinsizeH & u32Mask)
    {
        s16AvgHeight++;
    }
    s16AvgWidth = s32BinsizeW >> s32Rcshift;
    if (s32BinsizeW & u32Mask)
    {
        s16AvgWidth++;
    }

    s16HStartIndex  = SWDISP_MIN(SWDISP_MAX(s16HStartIndex, 0), pInputParam->u16FmapHeight);
    s16HEndIndex    = SWDISP_MIN(SWDISP_MAX(s16HEndIndex, 0), pInputParam->u16FmapHeight);
    s16WStartIndex  = SWDISP_MIN(SWDISP_MAX(s16WStartIndex, 0), pInputParam->u16FmapWidth);
    s16WEndIndex    = SWDISP_MIN(SWDISP_MAX(s16WEndIndex, 0), pInputParam->u16FmapWidth);
    bEmpty          = (s16WEndIndex <= s16WStartIndex) || (s16HEndIndex <= s16HStartIndex);
    u32FmapSizeOnWh = pInputParam->u16FmapHeight * pInputParam->u16FmapWidth;

    if (!bEmpty)
    {
        stIpuIsaParam.image_height            = pInputParam->u16FmapHeight;
        stIpuIsaParam.image_width             = pInputParam->u16FmapWidth;
        stIpuIsaParam.roi_avg_height          = s16AvgHeight;
        stIpuIsaParam.roi_avg_width           = s16AvgWidth;
        stIpuIsaParam.roi_end_height          = s16HEndIndex - s16HStartIndex;
        stIpuIsaParam.roi_end_width           = s16WEndIndex - s16WStartIndex;
        stIpuIsaParam.roi_start_height        = s16HEndIndex - s16HStartIndex;
        stIpuIsaParam.roi_start_width         = s16WEndIndex - s16WStartIndex;
        stIpuIsaParam.roi_pooling_done_height = 1;
        stIpuIsaParam.roi_pooling_done_width  = 1;
        stIpuIsaParam.roi_start_index_height  = 0;
        stIpuIsaParam.roi_start_index_width   = 0;
        stIpuIsaParam.roi_end_index_height    = 0;
        stIpuIsaParam.roi_end_index_width     = 0;
        stIpuIsaParam.roi_inc_height          = 0;
        stIpuIsaParam.roi_inc_width           = 0;
        stIpuIsaParam.roi_stride_height       = 0;
        stIpuIsaParam.roi_stride_width        = 0;
        if (u8Policy == 0)
        {
            stIpuIsaParam.raddr0 = u8OutputPosIdx * u8BatchOnC * u32FmapSizeOnWh + s16HStartIndex * pInputParam->u16FmapWidth + s16WStartIndex;
            stIpuIsaParam.waddr  = u8OutputPosIdx / u8WorkCoreCount * u8BatchOnC;
        }
        else if (u8Policy == 1)
        {
            stIpuIsaParam.raddr0 = s16HStartIndex * pInputParam->u16FmapWidth + s16WStartIndex;
            stIpuIsaParam.waddr  = u16RegionIndex / u8WorkCoreCount * u8BatchOnC;
        }
    }
    else
    {
        stIpuIsaParam.roi_pooling_done_height = 1;
        stIpuIsaParam.roi_pooling_done_width  = 1;
        stIpuIsaParam.roi_end_index_width     = 1;
        stIpuIsaParam.roi_start_index_width   = 0;
        stIpuIsaParam.image_height            = pInputParam->u16FmapHeight;
        stIpuIsaParam.image_width             = pInputParam->u16FmapWidth;
        stIpuIsaParam.roi_avg_height          = s16AvgHeight;
        stIpuIsaParam.roi_avg_width           = s16AvgWidth;
        stIpuIsaParam.raddr0                  = 0;
        if (u8Policy == 0)
        {
            stIpuIsaParam.waddr = u8OutputPosIdx / u8WorkCoreCount * u8BatchOnC;
        }
        else if (u8Policy == 1)
        {
            stIpuIsaParam.waddr = u16RegionIndex / u8WorkCoreCount * u8BatchOnC;
        }
    }

    stIpuIsaParam.data_format   = pInputParam->u8DataFormat;
    stIpuIsaParam.image_num     = u32FmapSizeOnWh;
    stIpuIsaParam.shift_acc     = 0;
    stIpuIsaParam.length0       = u8BatchOnC;
    stIpuIsaParam.mean_en       = 0;
    stIpuIsaParam.roi_en        = 1;
    stIpuIsaParam.second_out_en = 0;
    stIpuIsaParam.shift_div     = 0;
    Set_SR256_Value(u8CoreIndex, pInputParam->sr256BufIdResult, &stIpuIsaParam);

    return E_SWDISP_FUNC_SUCCESS;
}
