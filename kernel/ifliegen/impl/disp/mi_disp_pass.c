#include "cam_os_wrapper.h"
#include "cam_os_condition.h"
#include "cam_os_util_list.h"
#include "drv_disp_if.h"
#include "mhal_cmdq.h"
#include "mi_common_datatype.h"
#include "mi_disp_common.h"
#include "mi_disp_datatype.h"
#include "mi_disp_impl_datatype.h"
#include "mi_disp_macros.h"
#include "mi_disp_modparam.h"
#include "mi_disp_pass.h"
#include "mi_disp_platform.h"
#include "mi_rgn_datatype_internal.h"
#include "mi_rgn_internal.h"
#include "mi_sys_datatype.h"
#include "mi_sys_internal.h"
#include "mi_sys_internal_rel.h"

#define RGN_APIS ((mi_rgn_InternalApis_t *)mi_rgn_GetInternalApis())
#define DISP_SIDEBAND_IS_LDC(msg) (({ MI_U64 u64Valid = ((msg) >> 59) & 0x1; u64Valid; }) && ((msg) >> 60) == 2)

static MI_S64 _mi_sys_GetBootTimeInNs(void)
{
    CamOsTimespec_t ts;
    MI_U64 u64CurrentBootNs;

    CamOsGetMonotonicTime(&ts);
    u64CurrentBootNs = ts.nSec * 1000000000ULL + ts.nNanoSec;
    return u64CurrentBootNs;
}

static void _MI_DISP_PASS_TransFrameInfoToHal(MI_SYS_BufInfo_t *pstSysBuffInfo, MI_DISP_IMPL_MhalVideoFrameData_t *pstHalFrameData)
{
    if (pstSysBuffInfo->eBufType == E_MI_SYS_BUFDATA_FRAME)
    {
        pstHalFrameData->ePixelFormat = pstSysBuffInfo->stFrameData.ePixelFormat;
        pstHalFrameData->eCompressMode = pstSysBuffInfo->stFrameData.eCompressMode;
        pstHalFrameData->eTileMode = pstSysBuffInfo->stFrameData.eTileMode;
        pstHalFrameData->aPhyAddr[0] = pstSysBuffInfo->stFrameData.phyAddr[0];
        pstHalFrameData->aPhyAddr[1] = pstSysBuffInfo->stFrameData.phyAddr[1];
        pstHalFrameData->aPhyAddr[2] = pstSysBuffInfo->stFrameData.phyAddr[2];
        pstHalFrameData->au32Stride[0] = pstSysBuffInfo->stFrameData.u32Stride[0];
        pstHalFrameData->au32Stride[1] = pstSysBuffInfo->stFrameData.u32Stride[1];
        pstHalFrameData->au32Stride[2] = pstSysBuffInfo->stFrameData.u32Stride[2];
        pstHalFrameData->u8FrmId = pstSysBuffInfo->u32SequenceNumber & 0xF;
    }
}

static void _MI_DISP_PASS_TransInputInfoToHal(MI_DISP_IMPL_InputChnRes_t *pstChnRes, MI_SYS_BufInfo_t *pstSysBuffInfo,
                                              MI_DISP_InputPortAttr_t *pstHalInputPortAttr)
{
    MI_U16 u16SrcWidth = 0;
    MI_U16 u16SrcHeight = 0;
    MI_U32 u32SrcStride = 0;
    MI_U16 u16ShowWidth = 0;
    MI_U16 u16ShowHeight = 0;
    MI_SYS_PixelFormat_e ePixFormat = E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420;
    MI_U16 u16BytesPerPixel;

    MI_DISP_COMMON_ConvertTimingToRes(pstChnRes->pstLayerRes->pstDevRes, &u16ShowWidth, &u16ShowHeight);
    if (pstSysBuffInfo->eBufType == E_MI_SYS_BUFDATA_FRAME)
    {
        u16SrcWidth = pstSysBuffInfo->stFrameData.u16Width;
        u16SrcHeight = pstSysBuffInfo->stFrameData.u16Height;
        u32SrcStride = pstSysBuffInfo->stFrameData.u32Stride[0];
        ePixFormat = pstSysBuffInfo->stFrameData.ePixelFormat;
    }
    pstHalInputPortAttr->u16SrcWidth = MI_DISP_ALIGN_UP(u16SrcWidth, 2);
    pstHalInputPortAttr->u16SrcHeight = u16SrcHeight;
    switch (ePixFormat)
    {
        case E_MI_SYS_PIXEL_FRAME_ARGB8888:
        case E_MI_SYS_PIXEL_FRAME_ABGR8888:
            u16BytesPerPixel = 4;
            break;
        case E_MI_SYS_PIXEL_FRAME_YUV422_YUYV:
        case E_MI_SYS_PIXEL_FRAME_YUV422_UYVY:
        case E_MI_SYS_PIXEL_FRAME_YUV422_YVYU:
        case E_MI_SYS_PIXEL_FRAME_YUV422_VYUY:
            u16BytesPerPixel = 2;
            break;
        default:
            u16BytesPerPixel = 1;
            break;
    }
    if (pstSysBuffInfo->stFrameData.eCompressMode == E_MI_SYS_COMPRESS_MODE_NONE
        && pstHalInputPortAttr->u16SrcWidth * u16BytesPerPixel > u32SrcStride)
    {
        pstHalInputPortAttr->u16SrcWidth = u32SrcStride / u16BytesPerPixel;
    }
    if (pstChnRes->stInputPortAttr.stDispWin.u16Width == 0 || pstChnRes->stInputPortAttr.stDispWin.u16Height == 0)
    {
        pstHalInputPortAttr->stDispWin.u16X = 0;
        pstHalInputPortAttr->stDispWin.u16Y = 0;
        pstHalInputPortAttr->stDispWin.u16Width = pstHalInputPortAttr->u16SrcWidth;
        pstHalInputPortAttr->stDispWin.u16Height = pstHalInputPortAttr->u16SrcHeight;
    }
    else if (u16ShowWidth && u16ShowHeight
             && (pstChnRes->stInputPortAttr.stDispWin.u16X + pstChnRes->stInputPortAttr.stDispWin.u16Width > u16ShowWidth
                 || pstChnRes->stInputPortAttr.stDispWin.u16Y + pstChnRes->stInputPortAttr.stDispWin.u16Height > u16ShowHeight))
    {
        pstHalInputPortAttr->stDispWin.u16X = pstChnRes->stInputPortAttr.stDispWin.u16X;
        pstHalInputPortAttr->stDispWin.u16Y = pstChnRes->stInputPortAttr.stDispWin.u16Y;
        pstHalInputPortAttr->stDispWin.u16Width = u16ShowWidth - pstChnRes->stInputPortAttr.stDispWin.u16X;
        pstHalInputPortAttr->stDispWin.u16Height = u16ShowHeight - pstChnRes->stInputPortAttr.stDispWin.u16Y;
    }
    else
    {
        pstHalInputPortAttr->stDispWin.u16X = pstChnRes->stInputPortAttr.stDispWin.u16X;
        pstHalInputPortAttr->stDispWin.u16Y = pstChnRes->stInputPortAttr.stDispWin.u16Y;
        pstHalInputPortAttr->stDispWin.u16Width = pstChnRes->stInputPortAttr.stDispWin.u16Width;
        pstHalInputPortAttr->stDispWin.u16Height = pstChnRes->stInputPortAttr.stDispWin.u16Height;
    }
}

static void _MI_DISP_PASS_TransCropInfoToHal(MI_DISP_IMPL_InputChnRes_t *pstChnRes, MI_SYS_BufInfo_t *pstSysBuffInfo,
                                             MI_DISP_VidWinRect_t *pstHalVidWinRect)
{
    MI_U16 u16ContentCropX = 0;
    MI_U16 u16ContentCropY = 0;
    MI_U16 u16ContentCropW = 0;
    MI_U16 u16ContentCropH = 0;
    MI_U16 u16FrameWidth = 0;
    MI_U16 u16FrameHeight = 0;

    if (pstSysBuffInfo->eBufType == E_MI_SYS_BUFDATA_FRAME)
    {
        u16ContentCropX = pstSysBuffInfo->stFrameData.stContentCropWindow.u16X;
        u16ContentCropY = pstSysBuffInfo->stFrameData.stContentCropWindow.u16Y;
        u16ContentCropW = pstSysBuffInfo->stFrameData.stContentCropWindow.u16Width;
        u16ContentCropH = pstSysBuffInfo->stFrameData.stContentCropWindow.u16Height;
        u16FrameWidth = pstSysBuffInfo->stFrameData.u16Width;
        u16FrameHeight = pstSysBuffInfo->stFrameData.u16Height;
    }
    u16ContentCropX = MI_DISP_ALIGN_UP(u16ContentCropX, 2);
    u16ContentCropY = MI_DISP_ALIGN_UP(u16ContentCropY, 2);
    u16ContentCropW = MI_DISP_ALIGN_DOWN(u16ContentCropW, 2);
    u16ContentCropH = MI_DISP_ALIGN_DOWN(u16ContentCropH, 2);
    u16FrameWidth = MI_DISP_ALIGN_DOWN(u16FrameWidth, 2);
    if (u16ContentCropW == 0 || u16ContentCropH == 0 || u16ContentCropX + u16ContentCropW > u16FrameWidth
        || u16ContentCropY + u16ContentCropH > u16FrameHeight)
    {
        u16ContentCropX = 0;
        u16ContentCropY = 0;
        u16ContentCropW = u16FrameWidth;
        u16ContentCropH = u16FrameHeight;
    }
    if (pstChnRes->eChnStatus & E_MI_DISP_IMPL_CHNSTATUS_CROP)
    {
        pstHalVidWinRect->u16X = MI_DISP_ALIGN_UP(MI_DISP_MAX(pstChnRes->stCropWin.u16X, u16ContentCropX), 2);
        pstHalVidWinRect->u16Y = MI_DISP_MAX(pstChnRes->stCropWin.u16Y, u16ContentCropY);
        pstHalVidWinRect->u16Width =
            (MI_DISP_MIN(pstChnRes->stCropWin.u16X + pstChnRes->stCropWin.u16Width, u16ContentCropX + u16ContentCropW)
             - pstHalVidWinRect->u16X)
            / 2 * 2;
        pstHalVidWinRect->u16Height =
            MI_DISP_MIN(pstChnRes->stCropWin.u16Y + pstChnRes->stCropWin.u16Height, u16ContentCropY + u16ContentCropH)
            - pstHalVidWinRect->u16Y;
    }
    else
    {
        pstHalVidWinRect->u16X = u16ContentCropX;
        pstHalVidWinRect->u16Y = u16ContentCropY;
        pstHalVidWinRect->u16Width = u16ContentCropW;
        pstHalVidWinRect->u16Height = u16ContentCropH;
    }
}

static MI_BOOL _MI_DISP_PASS_RcAcceptBufDispatch(MI_DISP_IMPL_InputChnRes_t *pstChnRes)
{
    MI_U64 u64CurTimeStamp;
    MI_U64 u64LastTimeStamp;
    MI_U32 u32TimeDiffMs;
    MI_U32 u32TimeTargetMs;

    if (!pstChnRes->bNeedFrcBySelf)
    {
        return TRUE;
    }
    if (pstChnRes->u64LastTime == 0)
    {
        pstChnRes->u64LastTime = _mi_sys_GetBootTimeInNs();
        pstChnRes->u32SurplusTimeDiffMs = 0;
        return TRUE;
    }
    u64CurTimeStamp = _mi_sys_GetBootTimeInNs();
    u32TimeTargetMs = pstChnRes->stDstFrmrate.u32Den * 1000 / pstChnRes->stDstFrmrate.u32Num;
    u64LastTimeStamp = pstChnRes->u64LastTime;
    u32TimeDiffMs = CamOsMathDivU64(u64CurTimeStamp - u64LastTimeStamp, 1000000, NULL) + pstChnRes->u32SurplusTimeDiffMs;
    if (u32TimeDiffMs >= u32TimeTargetMs)
    {
        if (u32TimeDiffMs == u32TimeTargetMs)
        {
            pstChnRes->u32SurplusTimeDiffMs = 0;
        }
        else
        {
            pstChnRes->u32SurplusTimeDiffMs = (u32TimeDiffMs - u32TimeTargetMs) % u32TimeTargetMs;
        }
        pstChnRes->u64LastTime = u64CurTimeStamp;
        return TRUE;
    }
    return FALSE;
}

static void _MI_DISP_PASS_SetRegionConfig(MI_DISP_IMPL_DevRes_t *pstDevRes, MI_U16 u16ChnId, MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ,
                                          mi_sys_ChnInputTaskInfo_t *pstInputTask)
{
    mi_rgn_ProcessCmdInfo_t stRgnCmdInfo;
    mi_rgn_PathContext_t stRgnPathCtx;
    MI_U16 u16Width = 0;
    MI_U16 u16Height = 0;

    CamOsMemset(&stRgnCmdInfo, 0, sizeof(mi_rgn_ProcessCmdInfo_t));
    stRgnCmdInfo.stChnPort.eModId = E_MI_MODULE_ID_DISP;
    stRgnCmdInfo.stChnPort.s32DevId = pstDevRes->u8DevId;
    stRgnCmdInfo.stChnPort.s32ChnId = 0;
    stRgnCmdInfo.stChnPort.s32PortId = 0;
    stRgnCmdInfo.stChnPortAttr.bEnable = TRUE;
    MI_DISP_COMMON_ConvertTimingToRes(pstDevRes, &u16Width, &u16Height);
    stRgnCmdInfo.stChnPortAttr.stScreenSize.u32Width = u16Width;
    stRgnCmdInfo.stChnPortAttr.stScreenSize.u32Height = u16Height;
    stRgnCmdInfo.stChnPortAttr.stWindowSize.u32Width = u16Width;
    stRgnCmdInfo.stChnPortAttr.stWindowSize.u32Height = u16Height;
    stRgnCmdInfo.stChnPortAttr.stWindowPoint.s32X = 0;
    stRgnCmdInfo.stChnPortAttr.stWindowPoint.s32Y = 0;
    stRgnCmdInfo.stChnPortAttr.enType = E_MI_RGN_SRC_TYPE_DISP_CUSR_0;
    stRgnCmdInfo.stChnPortAttr.s32ProcessSourceId = pstDevRes->u8DevId;
    CamOsMemset(&stRgnPathCtx, 0, sizeof(mi_rgn_PathContext_t));
    stRgnPathCtx.pTask = (void *)(MI_VIRT)pstInputTask->u16TaskFence;
    RGN_APIS->fpProcess(&stRgnCmdInfo, pstMHALCMDQ, &stRgnPathCtx);
}

static void _MI_DISP_PASS_SetRegionFrameDone(MI_U8 u8DevId, MI_U16 u16ChnId, mi_sys_ChnInputTaskInfo_t *pstInputTask, MI_BOOL bRetryTask)
{
    mi_rgn_ProcessCmdInfo_t stRgnCmdInfo;
    mi_rgn_PathContext_t stRgnPathCtx;

    CamOsMemset(&stRgnCmdInfo, 0, sizeof(mi_rgn_ProcessCmdInfo_t));
    stRgnCmdInfo.stChnPort.eModId = E_MI_MODULE_ID_DISP;
    stRgnCmdInfo.stChnPort.s32DevId = u8DevId;
    stRgnCmdInfo.stChnPort.s32ChnId = 0;
    stRgnCmdInfo.stChnPort.s32PortId = 0;
    stRgnCmdInfo.stChnPortAttr.bEnable = TRUE;
    stRgnCmdInfo.stChnPortAttr.bReset = bRetryTask;
    stRgnCmdInfo.stChnPortAttr.enType = E_MI_RGN_SRC_TYPE_DISP_CUSR_0;
    stRgnCmdInfo.stChnPortAttr.s32ProcessSourceId = u8DevId;
    CamOsMemset(&stRgnPathCtx, 0, sizeof(mi_rgn_PathContext_t));
    stRgnPathCtx.pTask = (void *)(MI_VIRT)pstInputTask->u16TaskFence;
    stRgnPathCtx.u8TaskDepth = 0;
    RGN_APIS->fpNotifyFrameDone(&stRgnCmdInfo, &stRgnPathCtx);
}

static MI_BOOL _MI_DISP_PASS_SetInputChnAttr(MI_DISP_IMPL_LayerRes_t *pstLayerRes, MI_DISP_IMPL_InputChnRes_t *pstChnRes,
                                             mi_sys_ChnInputTaskInfo_t *pstInputTask)
{
    MI_DISP_InputPortAttr_t stHalInputPortAttr;
    MI_DISP_VidWinRect_t stHalVidCropRect;
    MI_DISP_IMPL_MhalVideoFrameData_t stHalFrameData;
    MI_DISP_IMPL_MhalVideoFrameData_t stHalImiData;
    MI_SYS_BufInfo_t *pstInFrameBufInfo = pstInputTask->pastInputPortBufInfo[0];
    MI_DISP_IMPL_DevRes_t *pstDevRes = pstLayerRes->pstDevRes;
    MI_U32 u32LayerId = pstLayerRes->u32LayerId, u8PortId = pstChnRes->u8PortId;
    MI_DISP_IMPL_LayerCapability_t *pstLayerCapability;
    MI_S32 s32SramOffset;
    MI_U16 u16RealSrcWidth;
    MI_U16 u16RealSrcHeight;

    CamOsMemset(&stHalInputPortAttr, 0, sizeof(MI_DISP_InputPortAttr_t));
    CamOsMemset(&stHalVidCropRect, 0, sizeof(MI_DISP_VidWinRect_t));
    CamOsMemset(&stHalFrameData, 0, sizeof(MI_DISP_IMPL_MhalVideoFrameData_t));
    CamOsMemset(&stHalImiData, 0, sizeof(MI_DISP_IMPL_MhalVideoFrameData_t));
    _MI_DISP_PASS_TransInputInfoToHal(pstChnRes, pstInFrameBufInfo, &stHalInputPortAttr);
    _MI_DISP_PASS_TransCropInfoToHal(pstChnRes, pstInFrameBufInfo, &stHalVidCropRect);
    _MI_DISP_PASS_TransFrameInfoToHal(pstInFrameBufInfo, &stHalFrameData);
    u16RealSrcWidth = stHalVidCropRect.u16Width;
    u16RealSrcHeight = stHalVidCropRect.u16Height;
    if (u16RealSrcWidth == 0 || u16RealSrcHeight == 0)
    {
        DBG_ERR(358,
                "Layer %d Port %d\nIllegal crop parameter \ncrop en(%d) xywh(%hu %hu %hu %hu)\nsrc size wh(%hu, %hu) show pos "
                "xywh(%hu %hu %hu %hu)\n",
                u32LayerId, u8PortId, (pstChnRes->eChnStatus & E_MI_DISP_IMPL_CHNSTATUS_CROP) ? 1 : 0, pstChnRes->stCropWin.u16X,
                pstChnRes->stCropWin.u16Y, pstChnRes->stCropWin.u16Width, pstChnRes->stCropWin.u16Height, u16RealSrcWidth,
                u16RealSrcHeight, stHalVidCropRect.u16X, stHalVidCropRect.u16Y, stHalVidCropRect.u16Width, stHalVidCropRect.u16Height);
        return FALSE;
    }
    if (pstLayerRes->stRotateConfig.eRotateMode == E_MI_DISP_ROTATE_90 || pstLayerRes->stRotateConfig.eRotateMode == E_MI_DISP_ROTATE_270)
    {
        MI_U16 u16Swap = u16RealSrcWidth;

        u16RealSrcWidth = u16RealSrcHeight;
        u16RealSrcHeight = u16Swap;
    }
    if ((u16RealSrcWidth > stHalInputPortAttr.stDispWin.u16Width || u16RealSrcHeight > stHalInputPortAttr.stDispWin.u16Height)
        && pstLayerRes->u32LayerType != E_MI_DISP_VIDEOLAYER_REALTIMEWIN)
    {
        if (CamOsGetJiffies() - pstChnRes->stPerfStatInfo.u64CntJiffiesLast >= CamOsGetHz())
        {
            DBG_WRN(383,
                    "Layer %d Port %d\nNot support scale down\ncrop en(%d) xywh(%hu %hu %hu %hu)\nsrc size wh(%hu, %hu) show pos "
                    "xywh(%hu %hu %hu %hu)\n",
                    u32LayerId, u8PortId, (pstChnRes->eChnStatus & E_MI_DISP_IMPL_CHNSTATUS_CROP) ? 1 : 0, pstChnRes->stCropWin.u16X,
                    pstChnRes->stCropWin.u16Y, pstChnRes->stCropWin.u16Width, pstChnRes->stCropWin.u16Height,
                    stHalInputPortAttr.u16SrcWidth, stHalInputPortAttr.u16SrcHeight, stHalInputPortAttr.stDispWin.u16X,
                    stHalInputPortAttr.stDispWin.u16Y, stHalInputPortAttr.stDispWin.u16Width, stHalInputPortAttr.stDispWin.u16Height);
        }
    }
    DBG_CHN_TRACE(398, pstChnRes, "[layer:%d][hw_port:%d] addr:%llx-%llx, stride:%d-%d, pixelformat:%d\n", u32LayerId, u8PortId,
                  stHalFrameData.aPhyAddr[0], stHalFrameData.aPhyAddr[1], stHalFrameData.au32Stride[0], stHalFrameData.au32Stride[1],
                  stHalFrameData.ePixelFormat);
    DBG_CHN_TRACE(401, pstChnRes, "[layer:%d][hw_port:%d] srcw:%d, srch:%d, crop:%d-%d-%d-%d, show:%d-%d-%d-%d\n", u32LayerId, u8PortId,
                  stHalInputPortAttr.u16SrcWidth, stHalInputPortAttr.u16SrcHeight, stHalVidCropRect.u16X, stHalVidCropRect.u16Y,
                  stHalVidCropRect.u16Width, stHalVidCropRect.u16Height, stHalInputPortAttr.stDispWin.u16X,
                  stHalInputPortAttr.stDispWin.u16Y, stHalInputPortAttr.stDispWin.u16Width, stHalInputPortAttr.stDispWin.u16Height);
    if (pstDevRes->stSramInfo.bNeedSram && pstLayerRes->stRotateConfig.eRotateMode != E_MI_DISP_ROTATE_NONE && pstChnRes->bFirstShowFrame)
    {
        pstLayerCapability = MI_DISP_COMMON_GetLayerCapability(&g_stDispModRes.stCapabilityCfg, u32LayerId);
        if (pstLayerCapability == NULL)
        {
            CamOsPrintf("\x1b[1;31m%s %d, Null LayerCapability\n\x1b[m", __FUNCTION__, 413);
            return FALSE;
        }
        CamOsMemcpy(&stHalImiData, &stHalFrameData, sizeof(MI_DISP_IMPL_MhalVideoFrameData_t));
        stHalImiData.au32Stride[0] =
            MI_DISP_ALIGN_UP_DIV(stHalVidCropRect.u16Y + stHalVidCropRect.u16Height, pstLayerCapability->u32RotateHeightAlighment)
            - MI_DISP_ALIGN_DOWN_DIV(stHalVidCropRect.u16Y, pstLayerCapability->u32RotateHeightAlighment);
        stHalImiData.au32Stride[0] = MI_DISP_ALIGN_UP_DIV(stHalImiData.au32Stride[0], pstLayerCapability->u32RotateStrideAlighment);
        stHalImiData.au32Stride[1] = stHalImiData.au32Stride[0];
        stHalImiData.au32Stride[2] = stHalImiData.au32Stride[0];
        s32SramOffset = pstDevRes->stSramInfo.s32SramOffset;
        stHalImiData.aPhyAddr[0] = pstDevRes->stSramInfo.phySramAddr + s32SramOffset;
        stHalImiData.aPhyAddr[1] = stHalImiData.aPhyAddr[0];
        if (s32SramOffset <= pstDevRes->stSramInfo.u32SramSize)
        {
            pstChnRes->phySramAddr = stHalImiData.aPhyAddr[0];
            pstChnRes->u32SramSize = 0;
            pstDevRes->stSramInfo.s32SramOffset = s32SramOffset;
            DBG_INFO(437, "[layer:%d][port:%d] sram imi addr: %llx %llx, size: %d, stride: %d\n", u32LayerId, u8PortId,
                     stHalImiData.aPhyAddr[0], stHalImiData.aPhyAddr[1], pstChnRes->u32SramSize, stHalImiData.au32Stride[0]);
            DRV_DISP_IF_InputPortRotate(pstChnRes->pInputPortObj, &pstLayerRes->stRotateConfig);
            DRV_DISP_IF_InputPortSetImiAddr(pstChnRes->pInputPortObj, &stHalImiData);
        }
    }
    DRV_DISP_IF_InputPortSetAttr(pstChnRes->pInputPortObj, &stHalInputPortAttr);
    DRV_DISP_IF_InputPortSetCropAttr(pstChnRes->pInputPortObj, &stHalVidCropRect);
    DRV_DISP_IF_InputPortFlip(pstChnRes->pInputPortObj, &stHalFrameData);
    if (pstChnRes->bFirstShowFrame)
    {
        DRV_DISP_IF_DeviceSetBackGroundColor(pstDevRes->pDispDevObj, pstDevRes->stPubAttr.u32BgColor);
        DRV_DISP_IF_InputPortEnable(pstChnRes->pInputPortObj, TRUE);
    }
    return TRUE;
}

static void _MI_DISP_PASS_SetRegFlipConfig(MI_DISP_IMPL_DevRes_t *pstDevRes, MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ)
{
    MI_DISP_IMPL_MhalRegFlipConfig_t stRegFlipCfg;
    MI_DISP_IMPL_MhalRegWaitDoneConfig_t stRegWaitDoneCfg;

    CamOsMemset(&stRegFlipCfg, 0, sizeof(MI_DISP_IMPL_MhalRegFlipConfig_t));
    stRegFlipCfg.bEnable = TRUE;
    stRegFlipCfg.pCmdqInf = pstMHALCMDQ;
    DRV_DISP_IF_SetRegFlipConfig(pstDevRes->pDispDevObj, &stRegFlipCfg);
    if (pstDevRes->s32EnableCnt)
    {
        CamOsMemset(&stRegWaitDoneCfg, 0, sizeof(MI_DISP_IMPL_MhalRegWaitDoneConfig_t));
        stRegWaitDoneCfg.pCmdqInf = pstMHALCMDQ;
        DRV_DISP_IF_SetRegWaitDoneConfig(pstDevRes->pDispDevObj, &stRegWaitDoneCfg);
    }
}

MI_U32 MI_DISP_PASS_SuspendNotify(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_IMPL_ModRes_t *pstModRes = &g_stDispModRes;
    MI_DISP_IMPL_CapabilityConfig_t *pstCapabilityCfg = &pstModRes->stCapabilityCfg;
    MI_DISP_IMPL_DevRes_t *pstDevRes = (MI_DISP_IMPL_DevRes_t *)pUsrData;
    MI_DISP_IMPL_InputChnRes_t *pstChnRes;
    MI_U32 i, j;
    MI_U32 u32Dev;
    MI_DISP_IMPL_MhalPreSuspendConfig_t stPreSuspendConfig;

    DBG_ENTER(489, "Dev %d\n", pstDevRes->u8DevId);
    u32Dev = pstDevRes->u8DevId;
    if (pstModRes->stStrInfo.bPreSuspendDone)
    {
        DBG_INFO(493, "Don't repeat presuspend, Cur dev : %d\n", u32Dev);
        return s32Ret;
    }
    if (pstModRes->pbEnqueueTask[u32Dev])
    {
        for (i = 0; i < pstCapabilityCfg->u32DeviceCnt; i++)
        {
            pstDevRes = pstModRes->apstDevRes[i];
            if (pstDevRes && pstDevRes->s32EnableCnt)
            {
                for (j = 0; j < 66; j++)
                {
                    pstChnRes = pstDevRes->apstInputChnRes[j];
                    if (pstChnRes && (pstChnRes->eChnStatus & E_MI_DISP_IMPL_CHNSTATUS_ENABLE))
                    {
                        CamOsTsemDown(&pstChnRes->stChnResSem);
                        pstChnRes->eChnStatus |= E_MI_DISP_IMPL_CHNSTATUS_STOP;
                        CamOsTsemUp(&pstChnRes->stChnResSem);
                    }
                }
            }
        }
        CamOsMemset(&stPreSuspendConfig, 0, sizeof(MI_DISP_IMPL_MhalPreSuspendConfig_t));
        stPreSuspendConfig.enPreSuspendType = E_MI_DISP_PRESUSPEND_GOING;
        if (!DRV_DISP_IF_Suspend(&stPreSuspendConfig))
        {
            DBG_ERR(523, "DRV_DISP_IF_Suspend err\n");
            s32Ret = MI_ERR_DISP_FAILED;
            goto Exit;
        }
        for (i = 0; i < pstCapabilityCfg->u32DeviceCnt; i++)
        {
            pstDevRes = pstModRes->apstDevRes[i];
            if (pstDevRes && pstDevRes->s32EnableCnt)
            {
                pstModRes->stStrInfo.bEnsureBufFired = TRUE;
                pstModRes->stStrInfo.bPreSuspendDone = TRUE;
                for (j = 0; j < 66; j++)
                {
                    pstChnRes = pstDevRes->apstInputChnRes[j];
                    if (pstChnRes && (pstChnRes->eChnStatus & E_MI_DISP_IMPL_CHNSTATUS_ENABLE))
                    {
                        CamOsTsemDown(&pstChnRes->stChnResSem);
                        pstChnRes->eChnStatus |= E_MI_DISP_IMPL_CHNSTATUS_SUSPEND;
                        CamOsTsemUp(&pstChnRes->stChnResSem);
                    }
                }
            }
        }
    }
    DBG_EXIT_OK(550, "");
Exit:
    return s32Ret;
}

MI_S32 MI_DISP_PASS_Suspend(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId, struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ,
                            MI_SYS_PmMode_e ePmMode, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_IMPL_ModRes_t *pstModRes = &g_stDispModRes;
    MI_DISP_IMPL_CapabilityConfig_t *pstCapabilityCfg = &pstModRes->stCapabilityCfg;
    MI_DISP_IMPL_DevRes_t *pstDevRes = (MI_DISP_IMPL_DevRes_t *)pUsrData;
    MI_DISP_IMPL_MhalPreSuspendConfig_t stPreSuspendConfig;
    MI_U32 i;

    DBG_ENTER(571, "Dev %d\n", pstDevRes->u8DevId);
    if (pstModRes->stStrInfo.bSuspendDone)
    {
        DBG_INFO(574, "Don't repeat suspend, Cur dev : %d\n", pstDevRes->u8DevId);
        return s32Ret;
    }
    if (RGN_APIS->fpSuspend(E_MI_RGN_SRC_TYPE_DISP_CUSR_0, pstDevRes->u8DevId) != MI_SUCCESS)
    {
        DBG_ERR(580, "mi_rgn_Suspend err\n");
        s32Ret = MI_ERR_DISP_FAILED;
        goto Exit;
    }
    CamOsMemset(&stPreSuspendConfig, 0, sizeof(MI_DISP_IMPL_MhalPreSuspendConfig_t));
    if (pstModRes->stStrInfo.bPreSuspendDone)
    {
        stPreSuspendConfig.enPreSuspendType = E_MI_DISP_PRESUSPEND_DONE;
    }
    else
    {
        for (i = 0; i < pstCapabilityCfg->u32DeviceCnt; i++)
        {
            if (pstModRes->pbEnqueueTask[i])
            {
                DBG_ERR(600, "MI_DISP_PASS_SuspendNotify execut err\n");
                s32Ret = MI_ERR_DISP_FAILED;
                goto Exit;
            }
        }
        stPreSuspendConfig.enPreSuspendType = E_MI_DISP_PRESUSPEND_NONEED;
    }
    if (!DRV_DISP_IF_Suspend(&stPreSuspendConfig))
    {
        DBG_ERR(620, "DRV_DISP_IF_Suspend err\n");
        s32Ret = MI_ERR_DISP_FAILED;
        goto Exit;
    }
    pstModRes->stStrInfo.bPreSuspendDone = FALSE;
    pstModRes->stStrInfo.bSuspendDone = TRUE;
    pstModRes->stStrInfo.bResumeDone = FALSE;
    DBG_EXIT_OK(627, "");
Exit:
    return s32Ret;
}

MI_S32 MI_DISP_PASS_Resume(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId, struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ,
                           MI_SYS_PmMode_e ePmMode, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_IMPL_ModRes_t *pstModRes = &g_stDispModRes;
    MI_DISP_IMPL_CapabilityConfig_t *pstCapabilityCfg = &pstModRes->stCapabilityCfg;
    MI_DISP_IMPL_DevRes_t *pstDevRes = (MI_DISP_IMPL_DevRes_t *)pUsrData;
    MI_DISP_IMPL_InputChnRes_t *pstChnRes;
    MI_U32 i, j;

    DBG_ENTER(648, "Dev %d\n", pstDevRes->u8DevId);
    if (pstModRes->stStrInfo.bResumeDone)
    {
        DBG_INFO(651, "Don't repeat resume, Cur dev : %d\n", pstDevRes->u8DevId);
        return s32Ret;
    }
    if (!DRV_DISP_IF_Resume())
    {
        DBG_ERR(656, "MHAL_DISP_Resume err\n");
        s32Ret = MI_ERR_DISP_FAILED;
        goto Exit;
    }
    if (RGN_APIS->fpResume(E_MI_RGN_SRC_TYPE_DISP_CUSR_0, pstDevRes->u8DevId) != MI_SUCCESS)
    {
        DBG_ERR(663, "mi_rgn_Resume err\n");
        s32Ret = MI_ERR_DISP_FAILED;
        goto Exit;
    }
    for (i = 0; i < pstCapabilityCfg->u32DeviceCnt; i++)
    {
        pstDevRes = pstModRes->apstDevRes[i];
        if (pstDevRes && pstDevRes->s32EnableCnt)
        {
            for (j = 0; j < 66; j++)
            {
                pstChnRes = pstDevRes->apstInputChnRes[j];
                if (pstChnRes && (pstChnRes->eChnStatus & E_MI_DISP_IMPL_CHNSTATUS_ENABLE))
                {
                    CamOsTsemDown(&pstChnRes->stChnResSem);
                    pstChnRes->eChnStatus &= ~(E_MI_DISP_IMPL_CHNSTATUS_SUSPEND | E_MI_DISP_IMPL_CHNSTATUS_STOP);
                    pstChnRes->bFirstShowFrame = TRUE;
                    CamOsTsemUp(&pstChnRes->stChnResSem);
                }
            }
            pstModRes->pbEnqueueTask[i] = FALSE;
        }
    }
    pstModRes->stStrInfo.bSuspendDone = FALSE;
    pstModRes->stStrInfo.bResumeDone = TRUE;
    DBG_EXIT_OK(705, "");
Exit:
    return s32Ret;
}

MI_U32 MI_DISP_PASS_ResumeNotify(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId, void *pUsrData)
{
    MI_DISP_IMPL_DevRes_t *pstDevRes = (MI_DISP_IMPL_DevRes_t *)pUsrData;

    DBG_ENTER(717, "Dev %d\n", pstDevRes->u8DevId);
    DBG_EXIT_OK(718, "");
    return MI_SUCCESS;
}

MI_U32 MI_DISP_PASS_GetDevMaxPortCnt(MI_U8 u8DevId)
{
    MI_U32 u32DevMaxPortCnt;
    MI_DISP_IMPL_CapabilityConfig_t *pstCapabilityCfg = &g_stDispModRes.stCapabilityCfg;
    MI_DISP_IMPL_DevCapability_t *pstDevCapability = &pstCapabilityCfg->astDevCapability[u8DevId];

    u32DevMaxPortCnt = pstDevCapability->u32MaxSupportPortCnt;
    return u32DevMaxPortCnt;
}

MI_BOOL MI_DISP_PASS_NeedIndividualWorkThread(MI_SYS_DRV_HANDLE hDrvHandle, MI_U32 *pu32DummySyncRegAddr, void *pUsrData)
{
    MI_DISP_IMPL_DevRes_t *pstDevRes = (MI_DISP_IMPL_DevRes_t *)pUsrData;

    return pstDevRes->bNeedIndividual;
}

MI_BOOL MI_DISP_PASS_BarrierByPass(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, MI_U8 u8PassId, void *pUsrData)
{
    return TRUE;
}

MI_BOOL MI_DISP_PASS_RejectCmdq(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId, MI_U32 *pu32CmdqSize, void *pUsrData)
{
    MI_DISP_IMPL_DevRes_t *pstDevRes = (MI_DISP_IMPL_DevRes_t *)pUsrData;

    if (!MI_DISP_PLATFORM_SupportCmdq())
    {
        return TRUE;
    }
    if (pu32CmdqSize)
    {
        *pu32CmdqSize = 0x4000;
        if (pstDevRes->u8DevId)
        {
            *pu32CmdqSize = 0x2000;
        }
    }
    return FALSE;
}

MI_BOOL MI_DISP_PASS_WakeUpBySelf(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId, void *pUsrData)
{
    return TRUE;
}

MI_BOOL MI_DISP_PASS_OnAllowMoveableSram(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8DevId)
{
    return FALSE;
}

mi_sys_TaskPrepareRes_e MI_DISP_PASS_OnPreProcessInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                                           mi_sys_ChnTaskOutBufConfig_t *pstBufConfig, void *pUsrData)
{
    pstBufConfig->bNeedAllocOutputBuf[0] = FALSE;
    return E_MI_SYS_TASK_PREPARE_SUCCESS;
}

static mi_sys_TaskStatus_e _MI_DISP_PASS_ChangeWorkStatusByChnStatus(MI_DISP_IMPL_InputChnRes_t *pstChnRes)
{
    mi_sys_TaskStatus_e eTaskStatus = E_MI_SYS_TASK_RUNING;

    if (!(pstChnRes->eChnStatus & E_MI_DISP_IMPL_CHNSTATUS_ENABLE))
    {
        DBG_CHN_TRACE(802, pstChnRes, "Chn: %d is not enable, Drop!\n", pstChnRes->u16ChnId);
        eTaskStatus = E_MI_SYS_TASK_DROP;
        goto Exit;
    }
    if (pstChnRes->eChnStatus & E_MI_DISP_IMPL_CHNSTATUS_STOP)
    {
        DBG_CHN_TRACE(808, pstChnRes, "Chn: %d is stopped, Drop!\n", pstChnRes->u16ChnId);
        eTaskStatus = E_MI_SYS_TASK_DROP;
        goto Exit;
    }
    if (MI_DISP_CHN_IS_SUSPEND(pstChnRes))
    {
        DBG_CHN_TRACE(814, pstChnRes, "Chn: %d is suspend, Try again!\n", pstChnRes->u16ChnId);
        eTaskStatus = E_MI_SYS_TASK_RETRY_LATER;
        goto Exit;
    }
    if (MI_DISP_CHN_IS_PAUSE(pstChnRes))
    {
        DBG_CHN_TRACE(820, pstChnRes, "Chn: %d is paused, try later this task!\n", pstChnRes->u16ChnId);
        eTaskStatus = E_MI_SYS_TASK_RETRY_LATER;
    }
    if (pstChnRes->eChnStatus & E_MI_DISP_IMPL_CHNSTATUS_STEP)
    {
        pstChnRes->eChnStatus &= ~E_MI_DISP_IMPL_CHNSTATUS_STEP;
        pstChnRes->eChnStatus |= E_MI_DISP_IMPL_CHNSTATUS_PAUSE;
        eTaskStatus = E_MI_SYS_TASK_RUNING;
    }
Exit:
    return eTaskStatus;
}

static void _MI_DISP_PASS_CheckFrameInfo(MI_SYS_BufInfo_t *pstSysBuffInfo, MI_DISP_IMPL_InputChnRes_t *pstChnRes)
{
    if (pstSysBuffInfo->eBufType == E_MI_SYS_BUFDATA_FRAME)
    {
        pstChnRes->stDispCheckBuffInfo.u32RecvBufWidth = pstSysBuffInfo->stFrameData.u16Width;
        pstChnRes->stDispCheckBuffInfo.u32RecvBufHeight = pstSysBuffInfo->stFrameData.u16Height;
        pstChnRes->stDispCheckBuffInfo.u32ContentWidth = pstSysBuffInfo->stFrameData.stContentCropWindow.u16Width;
        pstChnRes->stDispCheckBuffInfo.u32ContentHeight = pstSysBuffInfo->stFrameData.stContentCropWindow.u16Height;
        pstChnRes->stDispCheckBuffInfo.u32RecvBufStride = pstSysBuffInfo->stFrameData.u32Stride[0];
        pstChnRes->stDispCheckBuffInfo.ePixFormat = pstSysBuffInfo->stFrameData.ePixelFormat;
        pstChnRes->stDispCheckBuffInfo.eCompressMode = pstSysBuffInfo->stFrameData.eCompressMode;
    }
    pstChnRes->stDispCheckBuffInfo.u32InportRecvBufCnt++;
}

static MI_BOOL _MI_DISP_PASS_CheckFrameSyncSrcLock(MI_DISP_IMPL_DevRes_t *pstDevRes, MI_U32 u32LayerType)
{
    MI_U8 u8LockStatus = 0;

    if (MI_DISP_COMMON_IsFrameSyncMode(pstDevRes) && MI_DISP_COMMON_IsLowLatencyMode(u32LayerType))
    {
        DRV_DISP_IF_GetFpllLockStatus(pstDevRes->pDispDevObj, &u8LockStatus);
        if (!u8LockStatus)
        {
            DBG_INFO(884, "FrameSync mode lock fail! status: %d\n", u8LockStatus);
            return FALSE;
        }
    }
    return TRUE;
}

static MI_BOOL _MI_DISP_PASS_DropFrameForRealtimeShow(MI_DISP_IMPL_DevRes_t *pstDevRes, MI_DISP_IMPL_InputChnRes_t *pstChnRes,
                                                      MI_U16 u16ChnId, MI_SYS_BufInfo_t *pstInFrameBufInfo)
{
    MI_U16 u16LetCnt;
    mi_sys_ChnBufInfo_t stChnBufInfo;

    if (pstChnRes->bEnDropInBuf)
    {
        g_miSysInternalApis.mi_sys_GetChnBufInfo(pstDevRes->hDevSysHandle, u16ChnId, 0, &stChnBufInfo);
        u16LetCnt = stChnBufInfo.au16InputPortBufPendingCnt[0];
        if (u16LetCnt > stChnBufInfo.au16InputPortBufMaxCnt[0] - 2)
        {
            DBG_INFO(903, "time ns:%llu, drop pts%llu, left cnt:%d, Maxcnt:%d\n", MI_DISP_COMMON_GetTimestamp(), pstInFrameBufInfo->u64Pts,
                     u16LetCnt, stChnBufInfo.au16InputPortBufMaxCnt[0]);
            pstChnRes->u64EnTaskActiveDropCnt++;
            return TRUE;
        }
    }
    return FALSE;
}

mi_sys_TaskStatus_e MI_DISP_PASS_EnqueueInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                                  mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    MI_U8 u8DevId;
    MI_U16 u16ChnId;
    MI_DISP_IMPL_DevRes_t *pstDevRes = (MI_DISP_IMPL_DevRes_t *)pUsrData;
    MI_DISP_IMPL_InputChnRes_t *pstChnRes;
    MI_DISP_IMPL_LayerRes_t *pstLayerRes;
    MI_SYS_BufInfo_t *pstInFrameBufInfo;
    mi_sys_TaskStatus_e eTaskStatus;

    MI_DISP_BUG_ON(929, pstDevRes == NULL);
    u8DevId = pstDevRes->u8DevId;
    u16ChnId = pstInputTask->u16ChnId;
    pstInFrameBufInfo = pstInputTask->pastInputPortBufInfo[0];
    MI_DISP_BUG_ON(933, pstInFrameBufInfo == NULL);
    pstChnRes = pstDevRes->apstInputChnRes[u16ChnId];
    MI_DISP_BUG_ON(936, pstChnRes == NULL);
    MI_DISP_BUG_ON(937, pstChnRes->pstLayerRes == NULL);
    pstLayerRes = pstChnRes->pstLayerRes;
    _MI_DISP_PASS_CheckFrameInfo(pstInFrameBufInfo, pstChnRes);
    if (pstChnRes->bStopGetInBuf)
    {
        MI_DISP_COMMON_PerfStatistics(&pstChnRes->stPerfStatInfo);
        DBG_CHN_TRACE(945, pstChnRes, "[dev:%d][chn:%d] drop frame[%u], u64TimeStamp: %llu, u32IntervalUs: %u\n", u8DevId, u16ChnId,
                      pstInFrameBufInfo->u32SequenceNumber, pstChnRes->stPerfStatInfo.u64TimeStampLast,
                      pstChnRes->stPerfStatInfo.u32IntervalUs);
        return E_MI_SYS_TASK_DROP;
    }
    DBG_CHN_TRACE(952, pstChnRes, "[dev:%d][chn:%d] FiredTask:%p, InputTask:%p, eBufType: %d, eTileMode: %d, CurIsrNum:%lld\n", u8DevId,
                  u16ChnId, pstChnRes->pstFiredTask, pstInputTask, pstInFrameBufInfo->eBufType, pstInFrameBufInfo->stFrameData.eTileMode,
                  pstDevRes->stDevIrqInfo.u64IrqCnt);
    if (MI_DISP_COMMON_CheckFrameBufIsValid(pstInFrameBufInfo, pstChnRes) != TRUE)
    {
        return E_MI_SYS_TASK_DROP;
    }
    if (!_MI_DISP_PASS_CheckFrameSyncSrcLock(pstDevRes, pstLayerRes->u32LayerType))
    {
        return E_MI_SYS_TASK_DROP;
    }
    CamOsTsemDown(&pstLayerRes->stLayerResSem);
    if (pstLayerRes->stRotateConfig.eRotateMode != E_MI_DISP_ROTATE_NONE)
    {
        if (!pstChnRes->bUnBindInput && !DISP_SIDEBAND_IS_LDC(pstInFrameBufInfo->u64SidebandMsg))
        {
            DBG_CHN_TRACE(971, pstChnRes, "[dev:%d][chn:%d] sideband msg is't correct. %llx\n", u8DevId, u16ChnId,
                          pstInFrameBufInfo->u64SidebandMsg);
            CamOsTsemUp(&pstLayerRes->stLayerResSem);
            return E_MI_SYS_TASK_DROP;
        }
    }
    else if (DISP_SIDEBAND_IS_LDC(pstInFrameBufInfo->u64SidebandMsg))
    {
        DBG_CHN_TRACE(982, pstChnRes, "[dev:%d][chn:%d] sideband msg is't correct. %llx\n", u8DevId, u16ChnId,
                      pstInFrameBufInfo->u64SidebandMsg);
        CamOsTsemUp(&pstLayerRes->stLayerResSem);
        return E_MI_SYS_TASK_DROP;
    }
    if (_MI_DISP_PASS_DropFrameForRealtimeShow(pstDevRes, pstChnRes, u16ChnId, pstInFrameBufInfo))
    {
        CamOsTsemUp(&pstLayerRes->stLayerResSem);
        return E_MI_SYS_TASK_DROP;
    }
    CamOsTsemUp(&pstLayerRes->stLayerResSem);
    CamOsTsemDown(&pstChnRes->stChnResSem);
    eTaskStatus = _MI_DISP_PASS_ChangeWorkStatusByChnStatus(pstChnRes);
    if (eTaskStatus != E_MI_SYS_TASK_RUNING)
    {
        DBG_CHN_TRACE(1000, pstChnRes, "TaskInfo: [dev:%d][chn:%d][addr: 0x%llx, 0x%llx]\n", u8DevId, u16ChnId,
                      pstInFrameBufInfo->stFrameData.phyAddr[0], pstInFrameBufInfo->stFrameData.phyAddr[1]);
        goto RETRY_TASK;
    }
    if (pstDevRes->u32FiredTaskCnt)
    {
        DBG_CHN_TRACE(1008, pstChnRes, "[dev:%d][chn:%d] try again to enqueue task, cur dev fired task cnt:%d\n", u8DevId, u16ChnId,
                      pstDevRes->u32FiredTaskCnt);
        eTaskStatus = E_MI_SYS_TASK_RETRY_LATER;
        goto RETRY_TASK;
    }
    if (pstChnRes->pstFiredTask)
    {
        DBG_CHN_TRACE(1016, pstChnRes, "[dev:%d][chn:%d] abnormal case\n", u8DevId, u16ChnId);
        eTaskStatus = E_MI_SYS_TASK_RETRY_LATER;
        goto RETRY_TASK;
    }
    if (!_MI_DISP_PASS_RcAcceptBufDispatch(pstChnRes))
    {
        DBG_CHN_TRACE(1023, pstChnRes, "[dev:%d][chn:%d] abnormal case\n", u8DevId, u16ChnId);
        eTaskStatus = E_MI_SYS_TASK_RETRY_LATER;
        goto RETRY_TASK;
    }
    if (pstChnRes->u16BindMode == E_MI_SYS_BIND_TYPE_REALTIME && pstChnRes->pstLayerRes->u32LayerType == E_MI_DISP_VIDEOLAYER_REALTIMEWIN)
    {
        MI_DISP_IMPL_MhalCmdqInfConfig_t pstCmdqInfCfg;

        CamOsMemset(&pstCmdqInfCfg, 0, sizeof(MI_DISP_IMPL_MhalCmdqInfConfig_t));
        pstCmdqInfCfg.pCmdqInf = pstMHALCMDQ;
        DRV_DISP_IF_SetCmdqInterfaceConfig(u8DevId, &pstCmdqInfCfg);
        DRV_DISP_IF_SetRegDeActiveConfig(pstDevRes->pDispDevObj, &pstCmdqInfCfg);
    }
    if (!_MI_DISP_PASS_SetInputChnAttr(pstLayerRes, pstChnRes, pstInputTask))
    {
        CamOsTsemUp(&pstChnRes->stChnResSem);
        return E_MI_SYS_TASK_DROP;
    }
    pstChnRes->pstFiredTask = pstInputTask;
    pstInputTask->pInputTaskDrvPrivData = (void *)(MI_U32)pstDevRes->stDevIrqInfo.u64IrqCnt;
    pstDevRes->u32EnqueueTaskCnt++;
    DBG_CHN_TRACE(1057, pstChnRes, "[dev:%d][chn:%d] enqueue buff[%llx-%llx], sw fence:%d, irqnum:%llu, Fid:%d, timestamp:%lld\n", u8DevId,
                  u16ChnId, pstInFrameBufInfo->stFrameData.phyAddr[0], pstInFrameBufInfo->stFrameData.phyAddr[1],
                  pstChnRes->pstFiredTask->u16TaskFence, pstDevRes->stDevIrqInfo.u64IrqCnt, pstInFrameBufInfo->u32SequenceNumber & 0xF,
                  MI_DISP_COMMON_GetTimestamp());
    pstChnRes->u64LastFiredTimeStamp = MI_DISP_COMMON_GetTimestamp();
    g_stDispModRes.pbEnqueueTask[u8DevId] = TRUE;
    eTaskStatus = E_MI_SYS_TASK_RUNING;
RETRY_TASK:
    CamOsTsemUp(&pstChnRes->stChnResSem);
    return eTaskStatus;
}

MI_S32 MI_DISP_PASS_BarrierInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                     mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    MI_DISP_IMPL_DevRes_t *pstDevRes = (MI_DISP_IMPL_DevRes_t *)pUsrData;
    MI_U32 u16ChnId = pstInputTask->u16ChnId;
    MI_DISP_IMPL_InputChnRes_t *pstChnRes = pstDevRes->apstInputChnRes[u16ChnId];

    _MI_DISP_PASS_SetRegionConfig(pstDevRes, u16ChnId, pstMHALCMDQ, pstInputTask);
    pstDevRes->bRgnTaskDone = FALSE;
    if (pstChnRes->u16BindMode == E_MI_SYS_BIND_TYPE_REALTIME && pstChnRes->pstLayerRes->u32LayerType == E_MI_DISP_VIDEOLAYER_REALTIMEWIN)
    {
        MI_DISP_IMPL_MhalRegWaitDoneConfig_t stRegWaitDoneCfg;

        if (pstDevRes->s32EnableCnt)
        {
            CamOsMemset(&stRegWaitDoneCfg, 0, sizeof(MI_DISP_IMPL_MhalRegWaitDoneConfig_t));
            stRegWaitDoneCfg.pCmdqInf = pstMHALCMDQ;
            DRV_DISP_IF_SetRegWaitDoneConfig(pstDevRes->pDispDevObj, &stRegWaitDoneCfg);
        }
    }
    else
    {
        _MI_DISP_PASS_SetRegFlipConfig(pstDevRes, pstMHALCMDQ);
    }
    pstDevRes->u32FiredTaskCnt = pstDevRes->u32EnqueueTaskCnt;
    pstDevRes->u32EnqueueTaskCnt = 0;
    DBG_CHN_TRACE(1107, pstChnRes, "[dev:%d] cur isr cnt:%lld, barrier cnt:%u, timestamp:%lld\n", pstDevRes->u8DevId,
                  pstDevRes->stDevIrqInfo.u64IrqCnt, pstDevRes->u32FiredTaskCnt, MI_DISP_COMMON_GetTimestamp());
    return MI_SUCCESS;
}

static void _MI_DISP_PASS_ReleaseChnTask(MI_DISP_IMPL_DevRes_t *pstDevRes, MI_DISP_IMPL_InputChnRes_t *pstChnRes,
                                         mi_sys_ChnInputTaskInfo_t *pstInputTask)
{
    if (pstInputTask == pstChnRes->pstOnScreenTask)
    {
        pstChnRes->pstOnScreenTask = NULL;
    }
    else if (pstInputTask == pstChnRes->pstFiredTask)
    {
        pstChnRes->pstFiredTask = NULL;
        if (pstDevRes->u32FiredTaskCnt)
        {
            pstDevRes->u32FiredTaskCnt--;
        }
    }
}

mi_sys_TaskStatus_e MI_DISP_PASS_CheckInputTaskStatus(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                                      MI_U64 u64MillsecAfterTaskEnqueued, void *pUsrData)
{
    MI_U32 u8DevId;
    MI_U32 u16ChnId;
    MI_DISP_IMPL_DevRes_t *pstDevRes = (MI_DISP_IMPL_DevRes_t *)pUsrData;
    MI_DISP_IMPL_LayerRes_t *pstLayerRes;
    MI_DISP_IMPL_InputChnRes_t *pstChnRes;

    MI_DISP_BUG_ON(1144, pstDevRes == NULL);
    u8DevId = pstDevRes->u8DevId;
    u16ChnId = pstInputTask->u16ChnId;
    pstChnRes = pstDevRes->apstInputChnRes[u16ChnId];
    MI_DISP_BUG_ON(1148, pstChnRes == NULL);
    MI_DISP_BUG_ON(1149, pstChnRes->pstLayerRes == NULL);
    pstLayerRes = pstChnRes->pstLayerRes;
    DBG_CHN_TRACE(1152, pstChnRes, "[dev:%d][chn:%d] FiredTask:%px, OnScreenTask:%px, Checktask:%px-%d, CurIsrNum:%llu\n", u8DevId, u16ChnId,
                  pstChnRes->pstFiredTask, pstChnRes->pstOnScreenTask, pstInputTask, (MI_U32)pstInputTask->pInputTaskDrvPrivData,
                  pstDevRes->stDevIrqInfo.u64IrqCnt);
    CamOsTsemDown(&pstChnRes->stChnResSem);
    if (!MI_DISP_CHN_IS_ENABLE(pstChnRes) || MI_DISP_CHN_IS_SUSPEND(pstChnRes)
        || (pstLayerRes->u32LayerType == E_MI_DISP_VIDEOLAYER_REALTIMEWIN && pstChnRes->bUnBindInput))
    {
        if (g_stDispModRes.stStrInfo.bEnsureBufFired && MI_DISP_CHN_IS_SUSPEND(pstChnRes))
        {
            MI_DISP_COMMON_EnsureBufFired(pstDevRes, TRUE);
            g_stDispModRes.stStrInfo.bEnsureBufFired = FALSE;
        }
        _MI_DISP_PASS_ReleaseChnTask(pstDevRes, pstChnRes, pstInputTask);
        if (pstDevRes->u32FiredTaskCnt == 0 && !pstDevRes->bRgnTaskDone)
        {
            _MI_DISP_PASS_SetRegionFrameDone(pstDevRes->u8DevId, u16ChnId, pstInputTask, FALSE);
            pstDevRes->bRgnTaskDone = TRUE;
        }
        DBG_CHN_TRACE(1177, pstChnRes, "[dev:%d][chn:%d] drop input buff[%llx-%llx], timestamp:%lld\n", u8DevId, u16ChnId,
                      pstInputTask->pastInputPortBufInfo[0]->stFrameData.phyAddr[0],
                      pstInputTask->pastInputPortBufInfo[0]->stFrameData.phyAddr[1], MI_DISP_COMMON_GetTimestamp());
        CamOsTsemUp(&pstChnRes->stChnResSem);
        return E_MI_SYS_TASK_DROP;
    }
    if (pstChnRes->pstFiredTask && MI_DISP_COMMON_CheckChnTaskDone(pstMHALCMDQ, pstChnRes))
    {
        if (pstChnRes->bFirstShowFrame)
        {
            g_miSysInternalApis.mi_sys_RecodeTimeStamp(1190, "DISP_FirstFrameDone");
            pstChnRes->bFirstShowFrame = FALSE;
        }
        pstChnRes->pstOnScreenTask = pstChnRes->pstFiredTask;
        pstChnRes->pstFiredTask = NULL;
        if (pstDevRes->u32FiredTaskCnt)
        {
            pstDevRes->u32FiredTaskCnt--;
        }
        if (pstDevRes->u32FiredTaskCnt == 0 && !pstDevRes->bRgnTaskDone)
        {
            _MI_DISP_PASS_SetRegionFrameDone(pstDevRes->u8DevId, u16ChnId, pstChnRes->pstOnScreenTask, FALSE);
            pstDevRes->bRgnTaskDone = TRUE;
        }
        DBG_CHN_TRACE(1207, pstChnRes, "[dev:%d] cur dev fired task cnt%u\n", pstDevRes->u8DevId, pstDevRes->u32FiredTaskCnt);
    }
    if (pstInputTask != pstChnRes->pstOnScreenTask && pstInputTask != pstChnRes->pstFiredTask)
    {
        MI_DISP_COMMON_PerfStatistics(&pstChnRes->stPerfStatInfo);
        DBG_CHN_TRACE(1217, pstChnRes, "[dev:%d][chn:%d] release input buff[%llx-%llx], timestamp:%lld, sw fence: %hu\n", u8DevId, u16ChnId,
                      pstInputTask->pastInputPortBufInfo[0]->stFrameData.phyAddr[0],
                      pstInputTask->pastInputPortBufInfo[0]->stFrameData.phyAddr[1], MI_DISP_COMMON_GetTimestamp(),
                      pstInputTask->u16TaskFence);
        CamOsTsemUp(&pstChnRes->stChnResSem);
        return E_MI_SYS_TASK_DONE;
    }
    CamOsTsemUp(&pstChnRes->stChnResSem);
    return E_MI_SYS_TASK_RUNING;
}

mi_sys_TaskStatus_e MI_DISP_PASS_DequeueInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                                  void *pUsrData)
{
    return E_MI_SYS_TASK_DONE;
}

mi_sys_TaskStatus_e MI_DISP_PASS_CheckOutputTaskStatus(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstInputTask,
                                                       MI_U64 u64MillsecAfterTaskEnqueued, void *pUsrData)
{
    return E_MI_SYS_TASK_DONE;
}

mi_sys_TaskStatus_e MI_DISP_PASS_DequeueOutputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask,
                                                   void *pUsrData)
{
    return E_MI_SYS_TASK_DONE;
}

MI_S32 MI_DISP_PASS_OnGetInputPortBindCapability(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort,
                                                 mi_sys_BindChnPort_t *pstChnPeerOutputPort, mi_sys_PortBindCaps_t *pstPortBindCaps,
                                                 void *pUsrData)
{
    MI_DISP_BUG_ON(1268, pstPortBindCaps == NULL);
    pstPortBindCaps->u16ExtSupportedBindMode = E_MI_SYS_BIND_TYPE_FRAME_BASE;
    return MI_SUCCESS;
}

MI_S32 MI_DISP_PASS_OnGetOutputPortBindCapability(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort,
                                                  mi_sys_BindChnPort_t *pstChnPeerInputPort, mi_sys_PortBindCaps_t *pstPortBindCaps,
                                                  void *pUsrData)
{
    MI_DISP_BUG_ON(1283, pstPortBindCaps == NULL);
    pstPortBindCaps->u16ExtSupportedBindMode = E_MI_SYS_BIND_TYPE_FRAME_BASE;
    return MI_SUCCESS;
}

MI_S32 MI_DISP_PASS_OnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort,
                                    mi_sys_BindChnPort_t *pstChnPeerOutputPort, mi_sys_BindSetting_t *pstBindSetting, void *pUsrData)
{
    MI_U32 u8DevId;
    MI_U32 u16ChnId;
    MI_DISP_IMPL_DevRes_t *pstDevRes = (MI_DISP_IMPL_DevRes_t *)pUsrData;
    MI_DISP_IMPL_InputChnRes_t *pstChnRes;

    MI_DISP_BUG_ON(1301, pstDevRes == NULL);
    u8DevId = pstDevRes->u8DevId;
    u16ChnId = pstChnCurInputPort->u16ChnId;
    pstChnRes = pstDevRes->apstInputChnRes[u16ChnId];
    if (pstChnRes == NULL)
    {
        DBG_INFO(1307, "DevId:%d ChnId:%d has not been enabled\n", u8DevId, u16ChnId);
        return MI_ERR_DISP_FAILED;
    }
    pstChnRes->bUnBindInput = FALSE;
    pstChnRes->u16BindMode = pstBindSetting->u16BindMode;
    if (pstChnRes->u16BindMode == E_MI_SYS_BIND_TYPE_REALTIME && pstChnRes->pstLayerRes->u32LayerType == E_MI_DISP_VIDEOLAYER_REALTIMEWIN)
    {
        pstDevRes->bNeedIndividual = FALSE;
    }
    else
    {
        pstDevRes->bNeedIndividual = TRUE;
    }
    return MI_SUCCESS;
}

MI_S32 MI_DISP_PASS_OnUnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort,
                                      mi_sys_BindChnPort_t *pstChnPeerOutputPort, void *pUsrData)
{
    MI_U32 u8DevId;
    MI_U32 u16ChnId;
    MI_DISP_IMPL_DevRes_t *pstDevRes = (MI_DISP_IMPL_DevRes_t *)pUsrData;
    MI_DISP_IMPL_InputChnRes_t *pstChnRes;

    MI_DISP_BUG_ON(1337, pstDevRes == NULL);
    u8DevId = pstDevRes->u8DevId;
    u16ChnId = pstChnCurInputPort->u16ChnId;
    pstChnRes = pstDevRes->apstInputChnRes[u16ChnId];
    if (pstChnRes == NULL)
    {
        DBG_INFO(1343, "DevId:%d ChnId:%d has not been enabled\n", u8DevId, u16ChnId);
        return MI_ERR_DISP_FAILED;
    }
    pstChnRes->bUnBindInput = TRUE;
    return MI_SUCCESS;
}

MI_S32 MI_DISP_PASS_OnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort,
                                     mi_sys_BindChnPort_t *pstChnPeerInputPort, mi_sys_BindSetting_t *pstBindSetting, void *pUsrData)
{
    return MI_SUCCESS;
}

MI_S32 MI_DISP_PASS_OnUnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort,
                                       mi_sys_BindChnPort_t *pstChnPeerInputPort, void *pUsrData)
{
    return MI_SUCCESS;
}

MI_S32 MI_DISP_PASS_OnSyncDevConfig(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, MI_BOOL *bNeedKickCmdq, void *pUsrData)
{
    MI_DISP_IMPL_DevRes_t *pstDevRes = (MI_DISP_IMPL_DevRes_t *)pUsrData;
    MI_DISP_IMPL_LayerRes_t *pstLayerRes;
    MI_DISP_IMPL_InputChnRes_t *pstChnRes = pstDevRes->pstSyncInputChnRes;
    MI_DISP_InputPortAttr_t stHalInputPortAttr;
    MI_DISP_VidWinRect_t stHalVidWinRect;
    MI_DISP_IMPL_MhalVideoFrameData_t stHalFrameData;
    mi_sys_ChnInputTaskInfo_t *pstOnSyncTask;
    MI_DISP_IMPL_MhalRegFlipConfig_t stRegFlipCfg;
    MI_DISP_IMPL_MhalRegWaitDoneConfig_t stRegWaitDoneCfg;
    MI_BOOL bNeedWaitDone = pstChnRes ? TRUE : FALSE;

    DBG_ENTER(1388, "pstMHALCMDQ: %px\n", pstMHALCMDQ);
    if (pstDevRes->bCloseRgn)
    {
        mi_rgn_ProcessCmdInfo_t stRgnCmdInfo;

        CamOsMemset(&stRgnCmdInfo, 0, sizeof(mi_rgn_ProcessCmdInfo_t));
        stRgnCmdInfo.stChnPort.eModId = E_MI_MODULE_ID_DISP;
        stRgnCmdInfo.stChnPort.s32DevId = pstDevRes->u8DevId;
        stRgnCmdInfo.stChnPort.s32ChnId = 0;
        stRgnCmdInfo.stChnPort.s32PortId = 0;
        stRgnCmdInfo.stChnPortAttr.enType = E_MI_RGN_SRC_TYPE_DISP_CUSR_0;
        stRgnCmdInfo.stChnPortAttr.s32ProcessSourceId = pstDevRes->u8DevId;
        RGN_APIS->fpPassDeinit(&stRgnCmdInfo, pstMHALCMDQ);
        pstDevRes->bCloseRgn = FALSE;
        *bNeedKickCmdq = TRUE;
        DBG_EXIT_OK(1403, "");
        return MI_SUCCESS;
    }
    if (pstDevRes->pstSyncInputChnRes)
    {
        pstChnRes = pstDevRes->pstSyncInputChnRes;
        CamOsMemset(&stHalInputPortAttr, 0, sizeof(MI_DISP_InputPortAttr_t));
        CamOsMemset(&stHalVidWinRect, 0, sizeof(MI_DISP_VidWinRect_t));
        CamOsMemset(&stHalFrameData, 0, sizeof(MI_DISP_IMPL_MhalVideoFrameData_t));
        pstOnSyncTask = pstChnRes->pstOnScreenTask;
        if (pstOnSyncTask == NULL)
        {
            DBG_WRN(1418, "no OnScreenTask! \n");
            goto SYNC_OUT;
        }
        if (pstChnRes->pstFiredTask)
        {
            pstOnSyncTask = pstChnRes->pstFiredTask;
        }
        _MI_DISP_PASS_TransInputInfoToHal(pstChnRes, pstOnSyncTask->pastInputPortBufInfo[0], &stHalInputPortAttr);
        _MI_DISP_PASS_TransCropInfoToHal(pstChnRes, pstOnSyncTask->pastInputPortBufInfo[0], &stHalVidWinRect);
        _MI_DISP_PASS_TransFrameInfoToHal(pstOnSyncTask->pastInputPortBufInfo[0], &stHalFrameData);
        DRV_DISP_IF_InputPortSetAttr(pstChnRes->pInputPortObj, &stHalInputPortAttr);
        DRV_DISP_IF_InputPortSetCropAttr(pstChnRes->pInputPortObj, &stHalVidWinRect);
        DRV_DISP_IF_InputPortFlip(pstChnRes->pInputPortObj, &stHalFrameData);
        pstDevRes->pstSyncInputChnRes = NULL;
    }
SYNC_OUT:
    CAM_OS_LIST_FOR_EACH_ENTRY(pstLayerRes, &pstDevRes->stBindedLayer, stLayerNode)
    {
        if (pstLayerRes->s32BatchProcBeginCnt)
        {
            bNeedWaitDone = TRUE;
            break;
        }
    }
    CamOsMemset(&stRegFlipCfg, 0, sizeof(MI_DISP_IMPL_MhalRegFlipConfig_t));
    stRegFlipCfg.bEnable = TRUE;
    stRegFlipCfg.pCmdqInf = pstMHALCMDQ;
    DRV_DISP_IF_SetRegFlipConfig(pstDevRes->pDispDevObj, &stRegFlipCfg);
    if (bNeedWaitDone)
    {
        CamOsMemset(&stRegWaitDoneCfg, 0, sizeof(MI_DISP_IMPL_MhalRegWaitDoneConfig_t));
        stRegWaitDoneCfg.pCmdqInf = pstMHALCMDQ;
        DRV_DISP_IF_SetRegWaitDoneConfig(pstDevRes->pDispDevObj, &stRegWaitDoneCfg);
    }
    pstDevRes->pstSyncInputChnRes = NULL;
    *bNeedKickCmdq = TRUE;
    DBG_EXIT_OK(1454, "");
    return MI_SUCCESS;
}

void MI_DISP_PASS_WakeUpMcu(void *pstDevParam)
{
    MI_DISP_IMPL_InputChnRes_t *pstChnRes;
    MI_DISP_IMPL_DevRes_t *pstDevRes = (MI_DISP_IMPL_DevRes_t *)pstDevParam;

    if (pstDevRes->u32Interface & (1 << E_MI_DISP_INTF_MCU))
    {
        return;
    }
    if (!(pstDevRes->u32Interface & ((1 << E_MI_DISP_INTF_MCU) | (1 << E_MI_DISP_INTF_MCU_NOFLM))))
    {
        return;
    }
    pstChnRes = pstDevRes->apstInputChnRes[0];
    if (pstChnRes)
    {
        if (_MI_DISP_PASS_ChangeWorkStatusByChnStatus(pstChnRes) != E_MI_SYS_TASK_RUNING || !pstChnRes->bStopGetInMcu)
        {
            return;
        }
    }
    g_miSysInternalApis.mi_sys_NotifyWakeupIsrEvent(pstDevRes->hDevSysHandle, pstDevRes->stDevPassRes.u8PassId, -1, FALSE);
    if (pstDevRes->pstWbcRes && pstDevRes->pstWbcRes->s32EnableCnt)
    {
        g_miSysInternalApis.mi_sys_NotifyWakeupIsrEvent(pstDevRes->pstWbcRes->hDevSysHandle, 0, -1, FALSE);
    }
    CamOsConditionWakeUpAll(&pstDevRes->stWaitIsrTcond);
}

MI_U32 MI_DISP_PASS_OnCusFrcChanged(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort,
                                    mi_sys_FrameRate_t *pstSrcFrmrate, mi_sys_FrameRate_t *pstDstFrmrate, void *pUsrData)
{
    MI_U32 u16ChnId = pstChnCurInputPort->u16ChnId;
    MI_U32 u32SrcFrmrate;
    MI_U32 u32DstFrmrate;
    MI_DISP_IMPL_DevRes_t *pstDevRes = (MI_DISP_IMPL_DevRes_t *)pUsrData;
    MI_DISP_IMPL_InputChnRes_t *pstChnRes = pstDevRes->apstInputChnRes[u16ChnId];

    if (pstChnRes)
    {
        pstChnRes->stSrcFrmrate.u32Num = pstSrcFrmrate->u32Num;
        pstChnRes->stSrcFrmrate.u32Den = pstSrcFrmrate->u32Den;
        u32SrcFrmrate = (pstChnRes->stSrcFrmrate.u32Den << 16) | (pstChnRes->stSrcFrmrate.u32Num & 0xFFFF);
        pstChnRes->stDstFrmrate.u32Num = pstDstFrmrate->u32Num;
        pstChnRes->stDstFrmrate.u32Den = pstDstFrmrate->u32Den;
        u32DstFrmrate = (pstChnRes->stDstFrmrate.u32Den << 16) | (pstChnRes->stDstFrmrate.u32Num & 0xFFFF);
        pstChnRes->bNeedFrcBySelf = FALSE;
        if (u32SrcFrmrate == 0xFFFFFFFF && u32DstFrmrate != 0xFFFFFFFF)
        {
            pstChnRes->bNeedFrcBySelf = TRUE;
        }
        DBG_CHN_TRACE(1541, pstChnRes, "DevId:%d, ChnId:%d, SrcFrmrate:%d/%d, DstFrmrate:%d/%d\n", pstChnCurInputPort->u8DevId,
                      pstChnCurInputPort->u16ChnId, pstChnRes->stSrcFrmrate.u32Num, pstChnRes->stSrcFrmrate.u32Den,
                      pstChnRes->stDstFrmrate.u32Num, pstChnRes->stDstFrmrate.u32Den);
    }
    return MI_SUCCESS;
}
