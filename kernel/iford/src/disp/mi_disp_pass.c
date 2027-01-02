#include "sys/mi_sys_internal.h"
#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "internal/kernel/mi_print.h"
#include "sys/mi_sys_internal_rel.h"
#include "mi_disp_datatype.h"
#include "disp/mi_disp_impl_datatype.h"
#include "mi_disp_modparam.h"
#include "hal_common/disp_debug.h"
#include "mi_disp_common.h"
#include "mi_rgn_datatype.h"
#include "rgn/mi_rgn_datatype_internal.h"
#include "rgn/mi_rgn_internal.h"
#include "hal_common/drv_disp_if.h"
#include "mi_disp_platform.h"
#include "mi_disp_log.h"

#define MI_DISP_BUG_ON(line, cond)    \
    do                                \
    {                                 \
        if (cond)                     \
        {                             \
            MI_SYS_Proc_BugOn(line);  \
        }                             \
    } while (0)

#define MI_DISP_ALIGN_DOWN_DIV(x, a) ((x) / (a) * (a))
#define MI_DISP_ALIGN_UP_DIV(x, a)   (((x) + (a)-1) / (a) * (a))
#define DBG_CHN_TRACE(line, res, fmt, args...) \
    do \
    { \
        if (g_stModuleParam.au32LayerTraceLevel[(res)->pstLayerRes->u32LayerId] & (1 << (res)->u8PortId)) \
        { \
            MI_SYS_Proc_Print(1, 0, "\0017", "\x1b[1;37m", "[%s:%d]" fmt, IS_PRINT_MATCH_disp, "", "", "", __FUNCTION__, line, ##args); \
        } \
    } while (0)
#define MI_DISP_CHN_IS_PAUSE(res) (((res)->eChnStatus & E_MI_DISP_IMPL_CHNSTATUS_PAUSE) ? TRUE : FALSE)
#define MI_DISP_CHN_IS_SUSPEND(res) (((res)->eChnStatus & E_MI_DISP_IMPL_CHNSTATUS_SUSPEND) ? TRUE : FALSE)

#define MI_DISP_ALIGN_UP(x, a)       (((x) + (a)-1) & ~((a)-1))
#define MI_DISP_MIN(a, b) ((a) < (b) ? (a) : (b))
#define MI_DISP_MAX(a, b) ((a) > (b) ? (a) : (b))
#define MI_DISP_ALIGN_DOWN(x, a)     ((x) & ~((a)-1))

#define RGN_APIS ((mi_rgn_InternalApis_t *)mi_rgn_GetInternalApis())

static void _MI_DISP_PASS_TransInputInfoToHal(MI_DISP_IMPL_InputChnRes_t *pstChnRes, MI_SYS_BufInfo_t *pstSysBuffInfo, MI_DISP_InputPortAttr_t *pstHalInputPortAttr);



static void _MI_DISP_PASS_TransFrameInfoToHal(MI_SYS_BufInfo_t *pstSysBuffInfo, MI_DISP_IMPL_MhalVideoFrameData_t *pstHalFrameData)
{
    u32 uVar1;
    MI_U32 MVar2;

    if (pstSysBuffInfo->eBufType == E_MI_SYS_BUFDATA_FRAME)
    {
        pstHalFrameData->ePixelFormat = pstSysBuffInfo->stFrameData.ePixelFormat;
        pstHalFrameData->eCompressMode = pstSysBuffInfo->stFrameData.eCompressMode;
        pstHalFrameData->eTileMode = pstSysBuffInfo->stFrameData.eTileMode;
        uVar1 = *(u32 *) ((int)pstSysBuffInfo->stFrameDataMultiPlane.stSubPlanes[0].phyAddr + 0xc);
        *(int *)pstHalFrameData->aPhyAddr = (int)pstSysBuffInfo->stFrameDataMultiPlane.stSubPlanes[0].phyAddr[1];
        *(u32 *)((int)pstHalFrameData->aPhyAddr + 4) = uVar1;
        MVar2 = pstSysBuffInfo->stFrameDataMultiPlane.stSubPlanes[0].u32BufSize;
        *(u32 *)(pstHalFrameData->aPhyAddr + 1) = *(u32 *)pstSysBuffInfo->stFrameDataMultiPlane.stSubPlanes[0].u16Stride;
        *(MI_U32 *)((int)pstHalFrameData->aPhyAddr + 0xc) = MVar2;
        uVar1 = *(u32 *) ((u8 *)&pstSysBuffInfo->stFrameDataMultiPlane.stSubPlanes[0] + 0x44);
        *(MI_SYS_FrameData_PhySignalType *)(pstHalFrameData->aPhyAddr + 2) = pstSysBuffInfo->stFrameDataMultiPlane.stSubPlanes[0].ePhySignalType;
        *(u32 *)((int)pstHalFrameData->aPhyAddr + 0x14) = uVar1;
        pstHalFrameData->au32Stride[0] = pstSysBuffInfo->stFrameData.u32Stride[0];
        pstHalFrameData->au32Stride[1] = pstSysBuffInfo->stFrameData.u32Stride[1];
        pstHalFrameData->au32Stride[2] = pstSysBuffInfo->stFrameData.u32Stride[2];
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

static void _MI_DISP_PASS_TransCropInfoToHal(MI_DISP_IMPL_InputChnRes_t *pstChnRes, MI_SYS_BufInfo_t *pstSysBuffInfo, MI_DISP_VidWinRect_t *pstHalVidWinRect)
{
    u32 uVar1;
    u32 uVar2;
    u32 uVar3;
    u32 uVar4;
    int iVar5;
    u32 uVar6;
    u32 uVar7;
    MI_U16 MVar8;

    if (pstSysBuffInfo->eBufType == E_MI_SYS_BUFDATA_FRAME)
    {
        uVar3 = (u32)pstSysBuffInfo->stFrameData.stContentCropWindow.u16Height;
        uVar6 = (u32)pstSysBuffInfo->stFrameData.u16Height;
        uVar7 = (u32)pstSysBuffInfo->stFrameData.u16Width;
        uVar1 = (u32)pstSysBuffInfo->stFrameData.stContentCropWindow.u16Width;
        uVar2 = (u32)pstSysBuffInfo->stFrameData.stContentCropWindow.u16Y;
        uVar4 = (u32)pstSysBuffInfo->stFrameData.stContentCropWindow.u16X;
    }
    else
    {
        uVar3 = 0;
        uVar6 = uVar3;
        uVar7 = uVar3;
        uVar1 = uVar3;
        uVar2 = uVar3;
        uVar4 = uVar3;
    }
    uVar1 = uVar1 & 0xfffffffe;
    uVar7 = uVar7 & 0xfffffffe;
    uVar6 = uVar6 & 0xfffffffe;
    if (uVar1 == 0)
    {
        uVar2 = 0;
        uVar4 = 0;
        uVar1 = uVar7;
        uVar3 = uVar6;
    }
    else
    {
        uVar3 = uVar3 & 0xfffffffe;
        if (((uVar3 == 0) || (uVar4 = (uVar4 + 1) & 0xfffe, uVar7 < uVar4 + uVar1)) || (uVar2 = (uVar2 + 1) & 0xfffe, uVar6 < uVar2 + uVar3))
        {
            uVar2 = 0;
            uVar1 = uVar7;
            uVar4 = uVar2;
            uVar3 = uVar6;
        }
    }
    if ((int)(pstChnRes->eChnStatus << 0x1d) < 0)
    {
        uVar6 = (u32)pstChnRes->stCropWin.u16X;
        if (uVar6 < uVar4)
            uVar6 = uVar4;
        uVar7 = (uVar6 + 1) & 0xfffe;
        pstHalVidWinRect->u16X = (u16)(uVar6 + 1) & 0xfffe;
        uVar6 = (u32)pstChnRes->stCropWin.u16Y;
        if (uVar6 < uVar2)
            uVar6 = uVar2;
        MVar8 = (MI_U16)uVar6;
        pstHalVidWinRect->u16Y = MVar8;
        uVar6 = (u32)pstChnRes->stCropWin.u16X + (u32)pstChnRes->stCropWin.u16Width;
        if (uVar1 + uVar4 < uVar6)
        {
            iVar5 = (uVar1 + uVar4) - uVar7;
        }
        else
            iVar5 = uVar6 - uVar7;
        pstHalVidWinRect->u16Width = ((short)iVar5 - (short)(iVar5 >> 0x1f)) & 0xfffe;
        uVar6 = (u32)pstChnRes->stCropWin.u16Y + (u32)pstChnRes->stCropWin.u16Height;
        if (uVar2 + uVar3 < uVar6)
        {
            MVar8 = (short)(uVar2 + uVar3) - MVar8;
        }
        else
            MVar8 = (short)uVar6 - MVar8;
        pstHalVidWinRect->u16Height = MVar8;
    }
    else
    {
        pstHalVidWinRect->u16X = (MI_U16)uVar4;
        pstHalVidWinRect->u16Y = (MI_U16)uVar2;
        pstHalVidWinRect->u16Width = (MI_U16)uVar1;
        pstHalVidWinRect->u16Height = (MI_U16)uVar3;
    }
}

static MI_BOOL _MI_DISP_PASS_RcAcceptBufDispatch(MI_DISP_IMPL_InputChnRes_t *pstChnRes)
{
    u32 b;
    u32 uVar1;
    MI_U64 MVar2;
    u64 uVar3;

    if (pstChnRes->u64LastTime == 0)
    {
        MVar2 = mi_sys_get_boot_time_in_ns();
        pstChnRes->u32SurplusTimeDiffMs = 0;
        pstChnRes->u64LastTime = MVar2;
    }
    else
    {
        MVar2 = mi_sys_get_boot_time_in_ns();
        b = ((u32)(pstChnRes->stDstFrmrate.u32Den * 1000) / (u32)(pstChnRes->stDstFrmrate.u32Num));
        uVar3 = CamOsMathDivU64(MVar2 - pstChnRes->u64LastTime,1000000,NULL);
        uVar1 = (int)uVar3 + pstChnRes->u32SurplusTimeDiffMs;
        if (uVar1 < b)
            return 0;
        if (b == uVar1)
        {
            pstChnRes->u32SurplusTimeDiffMs = 0;
        }
        else
        {
            uVar3 = (((u64)((u32)(uVar1 - b) % (u32)(b)) << 32) | ((u32)(uVar1 - b) / (u32)(b)));
            pstChnRes->u32SurplusTimeDiffMs = (MI_U32)(uVar3 >> 0x20);
        }
        pstChnRes->u64LastTime = MVar2;
    }
    return 1;
}

static void _MI_DISP_PASS_SetRegionConfig(MI_DISP_IMPL_DevRes_t *pstDevRes, MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask)
{
    mi_rgn_InternalApis_t *pmVar1;
    MI_U16 u16Width;
    MI_U16 u16Height;
    mi_rgn_PathContext_t stRgnPathCtx;
    mi_rgn_ProcessCmdInfo_t stRgnCmdInfo;

    u16Width = 0;
    u16Height = 0;
    CamOsMemset(&stRgnCmdInfo,0,0x48);
    stRgnCmdInfo.stChnPort.eModId = E_MI_MODULE_ID_DISP;
    stRgnCmdInfo.stChnPort.s32DevId = (MI_S32)pstDevRes->u8DevId;
    stRgnCmdInfo.stChnPort.s32PortId = 0;
    stRgnCmdInfo.stChnPort.s32ChnId = 0;
    stRgnCmdInfo.stChnPortAttr.bEnable = 1;
    MI_DISP_COMMON_ConvertTimingToRes(pstDevRes,&u16Width,&u16Height);
    stRgnCmdInfo.stChnPortAttr.stScreenSize.u32Width = (MI_U32)u16Width;
    stRgnCmdInfo.stChnPortAttr.stScreenSize.u32Height = (MI_U32)u16Height;
    stRgnCmdInfo.stChnPortAttr.stWindowPoint.u32Y = 0;
    stRgnCmdInfo.stChnPortAttr.stWindowPoint.u32X = 0;
    stRgnCmdInfo.stChnPortAttr.enType = E_MI_RGN_SRC_TYPE_DISP_CUSR_0;
    stRgnCmdInfo.stChnPortAttr.s32ProcessSourceId = (MI_S32)pstDevRes->u8DevId;
    stRgnCmdInfo.stChnPortAttr.stWindowSize.u32Width = stRgnCmdInfo.stChnPortAttr.stScreenSize.u32Width;
    stRgnCmdInfo.stChnPortAttr.stWindowSize.u32Height = stRgnCmdInfo.stChnPortAttr.stScreenSize.u32Height;
    CamOsMemset(&stRgnPathCtx,0,8);
    stRgnPathCtx.pTask = (void *)(u32)pstInputTask->u16TaskFence;
    pmVar1 = mi_rgn_GetInternalApis();
    (*pmVar1->fpProcess)(&stRgnCmdInfo,pstMHALCMDQ,&stRgnPathCtx);
}

static void _MI_DISP_PASS_SetRegionFrameDone(MI_U8 u8DevId, mi_sys_ChnInputTaskInfo_t *pstInputTask)
{
    mi_rgn_InternalApis_t *pmVar1;
    mi_rgn_PathContext_t stRgnPathCtx;
    mi_rgn_ProcessCmdInfo_t stRgnCmdInfo;

    CamOsMemset(&stRgnCmdInfo,0,0x48);
    stRgnCmdInfo.stChnPort.s32ChnId = 0;
    stRgnCmdInfo.stChnPort.s32PortId = 0;
    stRgnCmdInfo.stChnPort.eModId = E_MI_MODULE_ID_DISP;
    stRgnCmdInfo.stChnPortAttr.bReset = 0;
    stRgnCmdInfo.stChnPortAttr.bEnable = 1;
    stRgnCmdInfo.stChnPortAttr.enType = E_MI_RGN_SRC_TYPE_DISP_CUSR_0;
    stRgnCmdInfo.stChnPort.s32DevId = (u32)u8DevId;
    stRgnCmdInfo.stChnPortAttr.s32ProcessSourceId = (u32)u8DevId;
    CamOsMemset(&stRgnPathCtx,0,8);
    stRgnPathCtx.pTask = (void *)(u32)pstInputTask->u16TaskFence;
    stRgnPathCtx.u8TaskDepth = 0;
    pmVar1 = mi_rgn_GetInternalApis();
    (*pmVar1->fpNotifyFrameDone)(&stRgnCmdInfo,&stRgnPathCtx);
}

static MI_BOOL _MI_DISP_PASS_SetInputChnAttr(MI_DISP_IMPL_LayerRes_t *pstLayerRes, MI_DISP_IMPL_InputChnRes_t *pstChnRes, mi_sys_ChnInputTaskInfo_t *pstInputTask)
{
    s64 lVar1;
    u16 uVar2;
    u32 uVar3;
    MI_DISP_IMPL_LayerCapability_t *pMVar5;
    u32 uVar6;
    MI_U16 MVar7;
    u32 uVar8;
    struct MI_DISP_IMPL_DevRes_s *pMVar9;
    MI_U32 u32LayerId;
    MI_SYS_BufInfo_t *pstSysBuffInfo;
    u32 uVar10;
    u32 b;
    u32 v3;
    u64 uVar11;
    MI_U32 u32CropEn;
    u32 local_c0;
    int local_bc;
    MI_DISP_VidWinRect_t stHalVidCropRect;
    MI_DISP_InputPortAttr_t stHalInputPortAttr;
    MI_DISP_IMPL_MhalVideoFrameData_t stHalFrameData;
    MI_DISP_IMPL_MhalVideoFrameData_t stHalImiData;

    pstSysBuffInfo = pstInputTask->pastInputPortBufInfo[0];
    pMVar9 = pstLayerRes->pstDevRes;
    u32LayerId = pstLayerRes->u32LayerId;
    v3 = (u32)pstChnRes->u8PortId;
    CamOsMemset(&stHalInputPortAttr,0,0x10);
    CamOsMemset(&stHalVidCropRect,0,8);
    CamOsMemset(&stHalFrameData,0,0x38);
    CamOsMemset(&stHalImiData,0,0x38);
    _MI_DISP_PASS_TransInputInfoToHal(pstChnRes,pstSysBuffInfo,&stHalInputPortAttr);
    _MI_DISP_PASS_TransCropInfoToHal(pstChnRes,pstSysBuffInfo,&stHalVidCropRect);
    _MI_DISP_PASS_TransFrameInfoToHal(pstSysBuffInfo,&stHalFrameData);
    uVar2 = stHalVidCropRect.u16Width;
    MVar7 = stHalVidCropRect.u16Height;
    if ((pstLayerRes->stRotateConfig.eRotateMode & ~E_MI_DISP_ROTATE_180) == E_MI_DISP_ROTATE_90)
    {
        uVar2 = stHalVidCropRect.u16Height;
        MVar7 = stHalVidCropRect.u16Width;
    }
    if (((stHalInputPortAttr.stDispWin.u16Width < uVar2) || (stHalInputPortAttr.stDispWin.u16Height < MVar7)) && (pstLayerRes->u32LayerType != 2))
    {
        uVar11 = CamOsGetJiffies();
        lVar1 = uVar11 - pstChnRes->stPerfStatInfo.u64CntJiffiesLast;
        uVar3 = CamOsGetHz();
        local_c0 = (u32)lVar1;
        local_bc = (int)((u64)lVar1 >> 0x20);
        if (local_bc != 0 || uVar3 <= local_c0)
        {
            u32CropEn = (pstChnRes->eChnStatus & (E_MI_DISP_IMPL_CHNSTATUS_CROP|E_MI_DISP_IMPL_CHNSTATUS_STEP| E_MI_DISP_IMPL_CHNSTATUS_STOP)) >> 2;
            DBG_WRN(367, "Layer %d Port %d\nNot support scale down\ncrop en(%d) xywh(%hu %hu %hu %hu)\nsrc size wh(%hu, %hu) show pos xywh(%hu %hu %hu %hu)\n", u32LayerId, v3, u32CropEn, (u32)pstChnRes->stCropWin.u16X, (u32)pstChnRes->stCropWin.u16Y, (u32)pstChnRes->stCropWin.u16Width, (u32)pstChnRes->stCropWin.u16Height, (u32)stHalInputPortAttr.u16SrcWidth, (u32)stHalInputPortAttr.u16SrcHeight, (u32)stHalInputPortAttr.stDispWin.u16X, (u32)stHalInputPortAttr.stDispWin.u16Y, (u32)stHalInputPortAttr.stDispWin.u16Width, (u32)stHalInputPortAttr.stDispWin.u16Height);
        }
    }
    if ((1 << pstChnRes->u8PortId & g_stModuleParam.au32LayerTraceLevel[pstChnRes->pstLayerRes->u32LayerId]) != 0)
    {
        DISP_DBG_PRINT("[%s:%d][layer:%d][hw_port:%d] addr:%llx-%llx, stride:%d-%d, pixelformat:%d\n", MI_SYS_Proc_FuncName(), 382, u32LayerId, v3, stHalFrameData.aPhyAddr[0], stHalFrameData.aPhyAddr[1], stHalFrameData.au32Stride[0], stHalFrameData.au32Stride[1], stHalFrameData.ePixelFormat);
        if ((1 << pstChnRes->u8PortId & g_stModuleParam.au32LayerTraceLevel[pstChnRes->pstLayerRes->u32LayerId]) != 0)
        {
            DISP_DBG_PRINT("[%s:%d][layer:%d][hw_port:%d] srcw:%d, srch:%d, crop:%d-%d-%d-%d, show:%d-%d-%d-%d\n", MI_SYS_Proc_FuncName(), 385, u32LayerId, v3, (u32)stHalInputPortAttr.u16SrcWidth, (u32)stHalInputPortAttr.u16SrcHeight, (u32)stHalVidCropRect.u16X, (u32)stHalVidCropRect.u16Y, (u32)stHalVidCropRect.u16Width, (u32)stHalVidCropRect.u16Height, (u32)stHalInputPortAttr.stDispWin.u16X, (u32)stHalInputPortAttr.stDispWin.u16Y, (u32)stHalInputPortAttr.stDispWin.u16Width, (u32)stHalInputPortAttr.stDispWin.u16Height);
        }
    }
    if (((pMVar9->stSramInfo.bNeedSram != 0) && (pstLayerRes->stRotateConfig.eRotateMode != E_MI_DISP_ROTATE_NONE)) && (pstChnRes->bFirstShowFrame != 0))
    {
        if (pMVar9->stSramInfo.phySramAddr == 0)
        {
            uVar8 = *(u32 *)((int)&pstInputTask->phyRamAddr + 4);
            *(int *)&pMVar9->stSramInfo.phySramAddr = (int)pstInputTask->phyRamAddr;
            *(u32 *)((int)&pMVar9->stSramInfo.phySramAddr + 4) = uVar8;
            pMVar9->stSramInfo.s32SramOffset = 0;
            DBG_INFO(398, "[layer:%d][port:%d] sram imi addr: %llx, size:%u\n", u32LayerId, v3, pstInputTask->phyRamAddr, pstInputTask->u32RamSize);
        }
        pMVar5 = MI_DISP_COMMON_GetLayerCapability(&g_stDispModRes.stCapabilityCfg,u32LayerId);
        CamOsMemcpy(&stHalImiData,&stHalFrameData,0x38);
        uVar10 = pMVar5->u32RotateHeightAlighment;
        uVar3 = ((u32)((u32)stHalVidCropRect.u16Height + (u32)stHalVidCropRect.u16Y + -1 + uVar10) / (u32)(uVar10));
        uVar6 = ((u32)((u32)stHalVidCropRect.u16Y) / (u32)(uVar10));
        stHalImiData.au32Stride[0] = uVar10 * (uVar3 - uVar6);
        b = pMVar5->u32RotateStrideAlighment;
        uVar3 = ((u32)((b - 1) + stHalImiData.au32Stride[0]) / (u32)(b));
        uVar6 = pMVar9->stSramInfo.s32SramOffset;
        uVar10 = (u32)pMVar9->stSramInfo.phySramAddr;
        *(u32 *)&stHalImiData.aPhyAddr[0] = uVar10 + uVar6;
        *(u32 *)((char *)&stHalImiData.aPhyAddr[0] + 4) = *(int *)((int)&pMVar9->stSramInfo.phySramAddr + 4) + ((int)uVar6 >> 0x1f) + (u32)((u32)(uVar10) + (u32)(uVar6) < (u32)(uVar10));
        stHalImiData.au32Stride[0] = b * uVar3;
        stHalImiData.aPhyAddr[1] = stHalImiData.aPhyAddr[0];
        stHalImiData.au32Stride[1] = stHalImiData.au32Stride[0];
        stHalImiData.au32Stride[2] = stHalImiData.au32Stride[0];
        if (uVar6 <= pMVar9->stSramInfo.u32SramSize)
        {
            *(int *)&pstChnRes->phySramAddr = (int)stHalImiData.aPhyAddr[0];
            *(int *)((int)&pstChnRes->phySramAddr + 4) = *(u32 *)((char *)&stHalImiData.aPhyAddr[0] + 4);
            pstChnRes->u32SramSize = 0;
            pMVar9->stSramInfo.s32SramOffset = uVar6;
            DBG_INFO(423, "[layer:%d][port:%d] sram imi addr: %llx %llx, size: %d, stride: %d\n", u32LayerId, v3, stHalImiData.aPhyAddr[0], stHalImiData.aPhyAddr[1], pstChnRes->u32SramSize, stHalImiData.au32Stride[0]);
            DRV_DISP_IF_InputPortRotate(pstChnRes->pInputPortObj,&pstLayerRes->stRotateConfig);
            DRV_DISP_IF_InputPortSetImiAddr(pstChnRes->pInputPortObj,&stHalImiData);
        }
    }
    DRV_DISP_IF_InputPortSetAttr(pstChnRes->pInputPortObj,&stHalInputPortAttr);
    DRV_DISP_IF_InputPortSetCropAttr(pstChnRes->pInputPortObj,&stHalVidCropRect);
    DRV_DISP_IF_InputPortFlip(pstChnRes->pInputPortObj,&stHalFrameData);
    if (pstChnRes->bFirstShowFrame != 0)
    {
        DRV_DISP_IF_DeviceSetBackGroundColor(pMVar9->pDispDevObj,pMVar9->stPubAttr.u32BgColor);
        DRV_DISP_IF_InputPortEnable(pstChnRes->pInputPortObj,1);
    }
    return 1;
}

static void _MI_DISP_PASS_SetRegFlipConfig(MI_DISP_IMPL_DevRes_t *pstDevRes, MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ)
{
    MI_DISP_IMPL_MhalRegFlipConfig_t stRegFlipCfg;
    MI_DISP_IMPL_MhalRegWaitDoneConfig_t stRegWaitDoneCfg;

    CamOsMemset(&stRegFlipCfg,0,8);
    stRegFlipCfg.bEnable = 1;
    stRegFlipCfg.pCmdqInf = pstMHALCMDQ;
    DRV_DISP_IF_SetRegFlipConfig(pstDevRes->pDispDevObj,&stRegFlipCfg);
    if (pstDevRes->s32EnableCnt != 0)
    {
        CamOsMemset(&stRegWaitDoneCfg,0,8);
        stRegWaitDoneCfg.pCmdqInf = pstMHALCMDQ;
        DRV_DISP_IF_SetRegWaitDoneConfig(pstDevRes->pDispDevObj,&stRegWaitDoneCfg);
    }
}

static void _MI_DISP_PASS_WaitCmdqIdle(MI_DISP_IMPL_DevRes_t *pstDevRes, MI_DISP_IMPL_InputChnRes_t *pstChnRes)
{
    int iVar1;
    MI_BOOL bVar2;
    MI_U64 MVar3;
    MI_U64 MVar4;

    MVar3 = MI_DISP_COMMON_GetTimestamp();
    while ( 1 )
    {
        g_mi_sys_internal_apis.mi_sys_NotifyWakeupISREvent (pstDevRes->hDevSysHandle,pstDevRes->stDevPassRes.u8PassId,pstChnRes->u16ChnId,0) ;
        if ((pstChnRes->pstPendingTask == NULL) && (pstChnRes->pstFiredTask == NULL))
            return;
        MVar4 = MI_DISP_COMMON_GetTimestamp();
        iVar1 = (int)((MVar4 - MVar3) >> 0x20);
        bVar2 = iVar1 == 0;
        if (iVar1 == 0)
            bVar2 = (u32)(MVar4 - MVar3) < 200000;
        if (!bVar2)
            break;
        CamOsMsSleepInterruptible(10);
    }
    DBG_WRN(475, "dev: %d, chn: %d. timeout: %lld ms\n", (u32)pstDevRes->u8DevId, (u32)pstChnRes->u16ChnId, 200ULL);
}

MI_U32 MI_DISP_PASS_SuspendNotify(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId, void *pUsrData)
{
    MI_U8 MVar1;
    MI_DISP_IMPL_DevRes_t *pMVar3;
    u32 uVar4;
    MI_DISP_IMPL_InputChnRes_t *pMVar5;
    MI_DISP_IMPL_InputChnRes_t **ppMVar6;
    MI_DISP_IMPL_InputChnRes_t **ppMVar7;
    MI_DISP_IMPL_MhalPreSuspendConfig_t stPreSuspendConfig;
    MI_DISP_IMPL_DevRes_t *pstDevRes = pUsrData;

    DBG_ENTER(495, "Dev %d\n", (u32)pstDevRes->u8DevId);
    if (g_stDispModRes.bEnqueueTask != 0)
    {
        for (uVar4 = 0; uVar4 < g_stDispModRes.stCapabilityCfg.u32DeviceCnt; uVar4 = uVar4 + 1)
        {
            pMVar3 = g_stDispModRes.apstDevRes[uVar4];
            if ((pMVar3 != NULL) && (pMVar3->s32EnableCnt != 0))
            {
                ppMVar6 = pMVar3->apstInputChnRes;
                do
                {
                    ppMVar7 = ppMVar6 + 1;
                    pMVar5 = *ppMVar6;
                    if ((pMVar5 != NULL) && ((int)(pMVar5->eChnStatus << 3) < 0))
                    {
                        CamOsTsemDown(&pMVar5->stChnResSem);
                        pMVar5->eChnStatus = pMVar5->eChnStatus | E_MI_DISP_IMPL_CHNSTATUS_STOP;
                        CamOsTsemUp(&pMVar5->stChnResSem);
                    }
                    ppMVar6 = ppMVar7;
                } while (ppMVar7 != &pMVar3->pstSyncInputChnRes);
            }
        }
        for (uVar4 = 0; uVar4 < g_stDispModRes.stCapabilityCfg.u32DeviceCnt; uVar4 = uVar4 + 1)
        {
            pMVar3 = g_stDispModRes.apstDevRes[uVar4];
            if ((pMVar3 != NULL) && (pMVar3->s32EnableCnt != 0))
            {
                ppMVar6 = pMVar3->apstInputChnRes;
                do
                {
                    ppMVar7 = ppMVar6 + 1;
                    pMVar5 = *ppMVar6;
                    if ((pMVar5 != NULL) && ((int)(pMVar5->eChnStatus << 3) < 0))
                        _MI_DISP_PASS_WaitCmdqIdle(pMVar3,pMVar5);
                    ppMVar6 = ppMVar7;
                } while (ppMVar7 != &pMVar3->pstSyncInputChnRes);
            }
        }
        CamOsMemset(&stPreSuspendConfig,0,4);
        stPreSuspendConfig.enPreSuspendType = E_MI_DISP_PRESUSPEND_GOING;
        MVar1 = DRV_DISP_IF_Suspend(&stPreSuspendConfig);
        if (MVar1 == 0)
        {
            DBG_ERR(554, "DRV_DISP_IF_Suspend err\n");
            return MI_ERR_DISP_FAILED;
        }
        for (uVar4 = 0; uVar4 < g_stDispModRes.stCapabilityCfg.u32DeviceCnt; uVar4 = uVar4 + 1)
        {
            pMVar3 = g_stDispModRes.apstDevRes[uVar4];
            if ((pMVar3 != NULL) && (pMVar3->s32EnableCnt != 0))
            {
                MI_DISP_COMMON_EnsureDoubleBufFired(pMVar3);
                ppMVar6 = pMVar3->apstInputChnRes;
                do
                {
                    ppMVar7 = ppMVar6 + 1;
                    pMVar5 = *ppMVar6;
                    if ((pMVar5 != NULL) && ((int)(pMVar5->eChnStatus << 3) < 0))
                    {
                        CamOsTsemDown(&pMVar5->stChnResSem);
                        pMVar5->eChnStatus = pMVar5->eChnStatus | E_MI_DISP_IMPL_CHNSTATUS_SUSPEND;
                        CamOsTsemUp(&pMVar5->stChnResSem);
                    }
                    ppMVar6 = ppMVar7;
                } while (&pMVar3->pstSyncInputChnRes != ppMVar7);
            }
        }
    }
    DBG_EXIT_OK(578, "");
    return 0;
}

MI_S32 MI_DISP_PASS_Suspend(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId, struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, MI_SYS_PmMode_e ePmMode, void *pUsrData)
{
    MI_U8 MVar1;
    mi_rgn_InternalApis_t *pmVar3;
    MS_S32 MVar4;
    MI_DISP_IMPL_MhalPreSuspendConfig_t stPreSuspendConfig;

    DBG_ENTER(596, "Dev %d\n", (u32)*(u8 *)((int)pUsrData + 0x10));
    pmVar3 = mi_rgn_GetInternalApis();
    MVar4 = (*pmVar3->fpSuspend) (E_MI_RGN_SRC_TYPE_DISP_CUSR_0,(MI_S32)*(u8 *)((int)pUsrData + 0x10));
    if (MVar4 == 0)
    {
        CamOsMemset(&stPreSuspendConfig,0,4);
        if (g_stDispModRes.bEnqueueTask == 0)
        {
            stPreSuspendConfig.enPreSuspendType = E_MI_DISP_PRESUSPEND_NONEED;
        }
        else
            stPreSuspendConfig.enPreSuspendType = E_MI_DISP_PRESUSPEND_DONE;
        MVar1 = DRV_DISP_IF_Suspend(&stPreSuspendConfig);
        if (MVar1 != 0)
        {
            DBG_EXIT_OK(618, "");
            return 0;
        }
        DBG_ERR(614, "DRV_DISP_IF_Suspend err\n");
    }
    else
        DBG_ERR(600, "mi_rgn_Suspend err\n");
    return MI_ERR_DISP_FAILED;
}

MI_S32 MI_DISP_PASS_Resume(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId, struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, MI_SYS_PmMode_e ePmMode, void *pUsrData)
{
    MI_U8 MVar1;
    mi_rgn_InternalApis_t *pmVar4;
    MS_S32 MVar5;
    u32 uVar6;
    MI_DISP_IMPL_DevRes_t *pMVar7;
    MI_DISP_IMPL_InputChnRes_t *pMVar8;
    MI_DISP_IMPL_InputChnRes_t **ppMVar9;
    MI_DISP_IMPL_InputChnRes_t **ppMVar10;

    uVar6 = (u32)*(u8 *)((int)pUsrData + 0x10);
    DBG_ENTER(639, "Dev %d\n", uVar6);
    MVar1 = DRV_DISP_IF_Resume();
    if (MVar1 == 0)
    {
        DBG_ERR(642, "MHAL_DISP_Resume err\n");
    }
    else
    {
        pmVar4 = mi_rgn_GetInternalApis();
        MVar5 = (*pmVar4->fpResume)(E_MI_RGN_SRC_TYPE_DISP_CUSR_0, (MI_S32)*(u8 *)((int)pUsrData + 0x10));
        if (MVar5 == 0)
        {
            for (uVar6 = 0; uVar6 < g_stDispModRes.stCapabilityCfg.u32DeviceCnt; uVar6 = uVar6 + 1)
            {
                pMVar7 = g_stDispModRes.apstDevRes[uVar6];
                if ((pMVar7 != NULL) && (pMVar7->s32EnableCnt != 0))
                {
                    ppMVar9 = pMVar7->apstInputChnRes;
                    do
                    {
                        ppMVar10 = ppMVar9 + 1;
                        pMVar8 = *ppMVar9;
                        if ((pMVar8 != NULL) && ((int)(pMVar8->eChnStatus << 3) < 0))
                        {
                            CamOsTsemDown(&pMVar8->stChnResSem);
                            pMVar8->bFirstShowFrame = 1;
                            pMVar8->eChnStatus = pMVar8->eChnStatus & ~(E_MI_DISP_IMPL_CHNSTATUS_SUSPEND|E_MI_DISP_IMPL_CHNSTATUS_STOP);
                            CamOsTsemUp(&pMVar8->stChnResSem);
                        }
                        ppMVar9 = ppMVar10;
                    } while (ppMVar10 != &pMVar7->pstSyncInputChnRes);
                }
            }
            DBG_EXIT_OK(688, "");
            return 0;
        }
        DBG_ERR(649, "mi_rgn_Resume err\n");
    }
    return MI_ERR_DISP_FAILED;
}

MI_U32 MI_DISP_PASS_ResumeNotify(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId, void *pUsrData)
{
    DBG_ENTER(700, "Dev %d\n", (u32)*(u8 *)((int)pUsrData + 0x10));
    DBG_EXIT_OK(701, "");
    return 0;
}

MI_U32 MI_DISP_PASS_GetDevMaxPortCnt(MI_U8 u8DevId)
{
    return g_stDispModRes.stCapabilityCfg.astDevCapability[u8DevId].u32MaxSupportPortCnt;
}

MI_BOOL MI_DISP_PASS_NeedIndividualWorkThread(MI_SYS_DRV_HANDLE hDrvHandle, MI_U32 *pu32DummySyncRegAddr, void *pUsrData)
{
    return 1;
}

MI_BOOL MI_DISP_PASS_BarrierByPass(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, MI_U8 u8PassId, void *pUsrData)
{
    return 1;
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

MI_S32 MI_DISP_PASS_OnConfigSramBuf(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8DevId, mi_sys_RamBufConf_t *pstRamBufCfg)
{
    u32 v2;
    MI_DISP_IMPL_DevRes_t *pMVar1;
    MI_U32 MVar2;

    v2 = (u32)u8DevId;
    if (v2 < g_stDispModRes.stCapabilityCfg.u32DeviceCnt)
    {
        pMVar1 = g_stDispModRes.apstDevRes[v2];
        if ((pMVar1 != NULL) && (pMVar1->stSramInfo.bNeedSram != 0))
        {
            pstRamBufCfg->eRamTypeCfg = E_MI_SYS_NEND_SRAM;
            MVar2 = pMVar1->stSramInfo.u32SramSize;
            goto LAB_6000201e;
        }
    }
    else
        DBG_ERR(757, "Invalid Dev:%d\n", v2);
    MVar2 = 0;
    pstRamBufCfg->eRamTypeCfg = E_MI_SYS_NONEND_RAM;
LAB_6000201e:
    pstRamBufCfg->u32RamSize = MVar2;
    return 0;
}

MI_BOOL MI_DISP_PASS_OnAllowMoveableSram(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8DevId)
{
    return 0;
}

mi_sys_TaskPrepareRes_e MI_DISP_PASS_OnPreProcessInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnTaskOutBufConfig_t *pstBufConfig, void *pUsrData)
{
    pstBufConfig->bNeedAllocOutputBuf[0] = 0;
    return E_MI_SYS_TASK_PREPARE_SUCCESS;
}

static mi_sys_TaskStatus_e _MI_DISP_PASS_ChangeWorkStatusByChnStatus(MI_DISP_IMPL_InputChnRes_t *pstChnRes)
{
    void *pvVar2;
    mi_sys_TaskStatus_e mVar3;
    MI_DISP_IMPL_ChnStatus_e MVar4;
    char *pcVar5;

    MVar4 = pstChnRes->eChnStatus;
    if ((MVar4 & E_MI_DISP_IMPL_CHNSTATUS_ENABLE) == 0)
    {
        if ((1 << pstChnRes->u8PortId & g_stModuleParam.au32LayerTraceLevel[pstChnRes->pstLayerRes->u32LayerId]) == 0)
            return E_MI_SYS_TASK_DROP;
        pvVar2 = MI_SYS_Proc_FuncName();
        pcVar5 = "[%s:%d]Chn: %d is not enable, Drop!\n";
        DISP_DBG_PRINT("[%s:%d]Chn: %d is not enable, Drop!\n", pvVar2, 800, (u32)pstChnRes->u16ChnId);
    }
    else
    {
        if ((MVar4 & E_MI_DISP_IMPL_CHNSTATUS_STOP) == 0)
        {
            if ((int)(MVar4 << 0x1a) < 0)
            {
                if ((1 << pstChnRes->u8PortId & g_stModuleParam.au32LayerTraceLevel[pstChnRes->pstLayerRes->u32LayerId]) != 0)
                {
                    pcVar5 = MI_SYS_Proc_FuncName();
                    DISP_DBG_PRINT("[%s:%d]Chn: %d is suspend, Try again!\n", pcVar5, 0x32c, (u32)pstChnRes->u16ChnId);
                }
                return E_MI_SYS_TASK_RETRY_LATER;
            }
            mVar3 = (MVar4 & (E_MI_DISP_IMPL_CHNSTATUS_PAUSE|E_MI_DISP_IMPL_CHNSTATUS_SUSPEND| E_MI_DISP_IMPL_CHNSTATUS_HIDE|E_MI_DISP_IMPL_CHNSTATUS_ATTRSET| E_MI_DISP_IMPL_CHNSTATUS_CROP|E_MI_DISP_IMPL_CHNSTATUS_STEP| E_MI_DISP_IMPL_CHNSTATUS_STOP)) >> 6;
            if ((int)(MVar4 << 0x19) < 0)
            {
                if ((1 << pstChnRes->u8PortId & g_stModuleParam.au32LayerTraceLevel[pstChnRes->pstLayerRes->u32LayerId]) != 0)
                {
                    pcVar5 = MI_SYS_Proc_FuncName();
                    MI_SYS_Proc_Print(1,(MVar4 & (E_MI_DISP_IMPL_CHNSTATUS_SUSPEND| E_MI_DISP_IMPL_CHNSTATUS_HIDE| E_MI_DISP_IMPL_CHNSTATUS_ATTRSET| E_MI_DISP_IMPL_CHNSTATUS_CROP|E_MI_DISP_IMPL_CHNSTATUS_STEP| E_MI_DISP_IMPL_CHNSTATUS_STOP)) >> 5,"\0017","\x1b[1;37m", "[%s:%d]Chn: %d is paused, try later this task!\n",IS_PRINT_MATCH_disp, "","","",pcVar5,0x332,(u32)pstChnRes->u16ChnId);
                }
                mVar3 = E_MI_SYS_TASK_RETRY_LATER;
            }
            if ((int)(pstChnRes->eChnStatus << 0x1e) < 0)
            {
                pstChnRes->eChnStatus = (pstChnRes->eChnStatus & ~E_MI_DISP_IMPL_CHNSTATUS_STEP) | E_MI_DISP_IMPL_CHNSTATUS_PAUSE ;
                return E_MI_SYS_TASK_RUNING;
            }
            return mVar3;
        }
        if ((1 << pstChnRes->u8PortId & g_stModuleParam.au32LayerTraceLevel[pstChnRes->pstLayerRes->u32LayerId]) == 0)
            return E_MI_SYS_TASK_DROP;
        pvVar2 = MI_SYS_Proc_FuncName();
        pcVar5 = "[%s:%d]Chn: %d is stopped, Drop!\n";
        DISP_DBG_PRINT("[%s:%d]Chn: %d is stopped, Drop!\n", pvVar2, 0x326, (u32)pstChnRes->u16ChnId);
    }
    return E_MI_SYS_TASK_DROP;
}

static void _MI_DISP_PASS_CheckFrameInfo(MI_SYS_BufInfo_t *pstSysBuffInfo, MI_DISP_IMPL_InputChnRes_t *pstChnRes)
{
    if (pstSysBuffInfo->eBufType == E_MI_SYS_BUFDATA_FRAME)
    {
        pstChnRes->stDispCheckBuffInfo.u32RecvBufWidth = (u32)pstSysBuffInfo->stFrameData.u16Width;
        pstChnRes->stDispCheckBuffInfo.u32RecvBufHeight = (u32)pstSysBuffInfo->stFrameData.u16Height;
        pstChnRes->stDispCheckBuffInfo.u32ContentWidth = (u32)pstSysBuffInfo->stFrameData.stContentCropWindow.u16Width;
        pstChnRes->stDispCheckBuffInfo.u32ContentHeight = (u32)pstSysBuffInfo->stFrameData.stContentCropWindow.u16Height;
        pstChnRes->stDispCheckBuffInfo.u32RecvBufStride = pstSysBuffInfo->stFrameData.u32Stride[0];
        pstChnRes->stDispCheckBuffInfo.ePixFormat = pstSysBuffInfo->stFrameData.ePixelFormat;
        pstChnRes->stDispCheckBuffInfo.eCompressMode = pstSysBuffInfo->stFrameData.eCompressMode;
    }
    pstChnRes->stDispCheckBuffInfo.u32InportRecvBufCnt = pstChnRes->stDispCheckBuffInfo.u32InportRecvBufCnt + 1;
}

static MI_BOOL _MI_DISP_PASS_CheckFrameSyncSrcLock(MI_DISP_IMPL_DevRes_t *pstDevRes)
{
    MI_BOOL MVar1;
    MI_U8 u8LockStatus;

    u8LockStatus = 0;
    MVar1 = MI_DISP_COMMON_IsFrameSyncMode(pstDevRes);
    if (MVar1 != 0)
    {
        DRV_DISP_IF_GetFpllLockStatus(pstDevRes->pDispDevObj,&u8LockStatus);
        if (u8LockStatus == 0)
        {
            DBG_INFO(876, "FrameSync mode lock fail! status: %d\n", (u32)u8LockStatus);
            MVar1 = 0;
            goto LAB_000112fe;
        }
    }
    MVar1 = 1;
LAB_000112fe:
    return MVar1;
}

mi_sys_TaskStatus_e MI_DISP_PASS_EnqueueInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    u16 uVar1;
    u64 v6;
    u64 v7;
    u64 v9;
    MI_BOOL MVar2;
    char *pcVar3;
    u32 uVar4;
    mi_sys_TaskStatus_e mVar5;
    u32 v4;
    MI_DISP_IMPL_LayerRes_t *pstLayerRes;
    u32 uVar6;
    MI_DISP_IMPL_InputChnRes_t *pstChnRes;
    MI_SYS_BufInfo_t *pstSysBuffInfo;
    CamOsTsem_t *p0;
    u32 v5;
    MI_U64 MVar7;
    int iVar8;
    u32 uVar9;
    MI_DISP_IMPL_DevRes_t *pstDevRes = pUsrData;

    if (pstDevRes == NULL)
        MI_SYS_Proc_BugOn(0x382);
    v4 = (u32)pstDevRes->u8DevId;
    pstSysBuffInfo = pstInputTask->pastInputPortBufInfo[0];
    v5 = (u32)pstInputTask->u16ChnId;
    if (pstSysBuffInfo == NULL)
        MI_SYS_Proc_BugOn(0x386);
    pstChnRes = pstDevRes->apstInputChnRes[v5];
    if (pstChnRes == NULL)
        MI_SYS_Proc_BugOn(0x389);
    if (pstChnRes->pstLayerRes == NULL)
        MI_SYS_Proc_BugOn(0x38a);
    pstLayerRes = pstChnRes->pstLayerRes;
    _MI_DISP_PASS_CheckFrameInfo(pstSysBuffInfo,pstChnRes);
    if (pstChnRes->bStopGetInBuf != 0)
    {
        MI_DISP_COMMON_PerfStatistics(&pstChnRes->stPerfStatInfo);
        if ((1 << pstChnRes->u8PortId & g_stModuleParam.au32LayerTraceLevel[pstChnRes->pstLayerRes->u32LayerId]) == 0)
            return E_MI_SYS_TASK_DROP;
        pcVar3 = MI_SYS_Proc_FuncName();
        DISP_DBG_PRINT("[%s:%d][dev:%d][chn:%d] drop frame[%u], u64TimeStamp: %llu, u32IntervalUs: %u\n", pcVar3, 0x392, v4, v5, pstSysBuffInfo->u32SequenceNumber, pstChnRes->stPerfStatInfo.u64TimeStampLast, pstChnRes->stPerfStatInfo.u32IntervalUs);
        return E_MI_SYS_TASK_DROP;
    }
    if ((1 << pstChnRes->u8PortId & g_stModuleParam.au32LayerTraceLevel[pstChnRes->pstLayerRes->u32LayerId]) != 0)
    {
        pcVar3 = MI_SYS_Proc_FuncName();
        DISP_DBG_PRINT("[%s:%d][dev:%d][chn:%d] FiredTask:%p, InputTask:%p, eBufType: %d, eTileMode: %d, CurIsrNum:%lld\n", pcVar3, 0x399, v4, v5, pstChnRes->pstFiredTask, pstInputTask, pstSysBuffInfo->eBufType, pstSysBuffInfo->stFrameData.eTileMode, pstDevRes->stDevIrqInfo.u64IrqCnt);
    }
    MVar2 = MI_DISP_COMMON_CheckFrameBufIsValid(pstSysBuffInfo,pstChnRes);
    if (MVar2 != 1)
        return E_MI_SYS_TASK_DROP;
    MVar2 = _MI_DISP_PASS_CheckFrameSyncSrcLock(pstDevRes);
    if (MVar2 == 0)
        return E_MI_SYS_TASK_DROP;
    p0 = &pstLayerRes->stLayerResSem;
    CamOsTsemDown(p0);
    if (pstLayerRes->stRotateConfig.eRotateMode == E_MI_DISP_ROTATE_NONE)
    {
        uVar4 = *(u32 *)((int)&pstSysBuffInfo->u64SidebandMsg + 4);
        if (((int)(uVar4 << 4) < 0) && (uVar4 >> 0x1c == 2))
        {
            if ((1 << pstChnRes->u8PortId & g_stModuleParam.au32LayerTraceLevel[pstChnRes->pstLayerRes->u32LayerId]) == 0)
                goto LAB_60002210;
            pcVar3 = MI_SYS_Proc_FuncName();
            uVar9 = (u32)pstSysBuffInfo->u64SidebandMsg;
            uVar6 = *(u32 *)((int)&pstSysBuffInfo->u64SidebandMsg + 4);
            iVar8 = 0x3b7;
            goto override_prt_6000220c_50f192e9;
        }
    }
    else if ((pstChnRes->bUnBindInput == 0) && ((uVar4 = *(u32 *)((int)&pstSysBuffInfo->u64SidebandMsg + 4), -1 < (int)(uVar4 << 4) || (uVar4 >> 0x1c != 2))))
    {
        if ((1 << pstChnRes->u8PortId & g_stModuleParam.au32LayerTraceLevel[pstChnRes->pstLayerRes->u32LayerId]) == 0)
            goto LAB_60002210;
        pcVar3 = MI_SYS_Proc_FuncName();
        uVar9 = (u32)pstSysBuffInfo->u64SidebandMsg;
        uVar6 = *(u32 *)((int)&pstSysBuffInfo->u64SidebandMsg + 4);
        iVar8 = 0x3ac;
    override_prt_6000220c_50f192e9:
        DISP_DBG_PRINT("[%s:%d][dev:%d][chn:%d] sideband msg is\'t correct. %llx\n", pcVar3, iVar8, v4, v5, (((u64)(u32)(uVar6) << 32) | (u32)(uVar9)));
    LAB_60002210:
        CamOsTsemUp(p0);
        return E_MI_SYS_TASK_DROP;
    }
    CamOsTsemUp(p0);
    CamOsTsemDown(&pstChnRes->stChnResSem);
    mVar5 = _MI_DISP_PASS_ChangeWorkStatusByChnStatus(pstChnRes);
    if (mVar5 != E_MI_SYS_TASK_RUNING)
    {
        if ((1 << pstChnRes->u8PortId & g_stModuleParam.au32LayerTraceLevel[pstChnRes->pstLayerRes->u32LayerId]) != 0)
        {
            pcVar3 = MI_SYS_Proc_FuncName();
            DISP_DBG_PRINT("[%s:%d]TaskInfo: [dev:%d][chn:%d][addr: 0x%llx, 0x%llx]\n", pcVar3, 0x3c2, v4, v5, pstSysBuffInfo->stFrameData.phyAddr[0], pstSysBuffInfo->stFrameData.phyAddr[1]);
        }
        goto LAB_600022f0;
    }
    if (pstChnRes->pstFiredTask == NULL)
    {
        if ((pstChnRes->bNeedFrcBySelf == 0) || (MVar2 = _MI_DISP_PASS_RcAcceptBufDispatch(pstChnRes), MVar2 != 0))
        {
            _MI_DISP_PASS_SetInputChnAttr(pstLayerRes,pstChnRes,pstInputTask);
            pstChnRes->pstFiredTask = pstInputTask;
            pstInputTask->pInputTaskDrvPrivData = *(void **)&pstDevRes->stDevIrqInfo.u64IrqCnt;
            if ((1 << pstChnRes->u8PortId & g_stModuleParam.au32LayerTraceLevel[pstChnRes->pstLayerRes->u32LayerId]) != 0)
            {
                pcVar3 = MI_SYS_Proc_FuncName();
                v6 = pstSysBuffInfo->stFrameData.phyAddr[0];
                v7 = pstSysBuffInfo->stFrameData.phyAddr[1];
                uVar1 = pstChnRes->pstFiredTask->u16TaskFence;
                v9 = pstDevRes->stDevIrqInfo.u64IrqCnt;
                MVar7 = MI_DISP_COMMON_GetTimestamp();
                DISP_DBG_PRINT("[%s:%d][dev:%d][chn:%d] enqueue buff[%llx-%llx], sw fence:%d, irqnum:%llu, timestamp:%lld\n", pcVar3, 0x3da, v4, v5, v6, v7, (u32)uVar1, v9, MVar7);
            }
            MVar7 = MI_DISP_COMMON_GetTimestamp();
            pstChnRes->u64LastFiredTimeStamp = MVar7;
            g_stDispModRes.bEnqueueTask = 1;
            goto LAB_600022f0;
        }
        if ((1 << pstChnRes->u8PortId & g_stModuleParam.au32LayerTraceLevel[pstChnRes->pstLayerRes->u32LayerId]) != 0)
        {
            pcVar3 = MI_SYS_Proc_FuncName();
            iVar8 = 0x3d1;
            goto LAB_6000232c;
        }
    }
    else if ((1 << pstChnRes->u8PortId & g_stModuleParam.au32LayerTraceLevel[pstChnRes->pstLayerRes->u32LayerId]) != 0)
    {
        pcVar3 = MI_SYS_Proc_FuncName();
        iVar8 = 0x3ca;
    LAB_6000232c:
        DISP_DBG_PRINT("[%s:%d][dev:%d][chn:%d] abnormal case\n", pcVar3, iVar8, v4, v5);
    }
    mVar5 = E_MI_SYS_TASK_RETRY_LATER;
LAB_600022f0:
    CamOsTsemUp(&pstChnRes->stChnResSem);
    return mVar5;
}

MI_S32 MI_DISP_PASS_BarrierInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    u8 bVar1;
    MI_U64 v5;
    char *v2;
    MI_DISP_IMPL_InputChnRes_t *pMVar2;
    MI_U64 v6;
    MI_DISP_IMPL_DevRes_t *pstDevRes = pUsrData;

    pMVar2 = pstDevRes->apstInputChnRes[pstInputTask->u16ChnId];
    _MI_DISP_PASS_SetRegionConfig(pstDevRes,pstMHALCMDQ,pstInputTask);
    _MI_DISP_PASS_SetRegFlipConfig(pstDevRes,pstMHALCMDQ);
    if ((1 << pMVar2->u8PortId & g_stModuleParam.au32LayerTraceLevel[pMVar2->pstLayerRes->u32LayerId]) != 0)
    {
        v2 = MI_SYS_Proc_FuncName();
        bVar1 = pstDevRes->u8DevId;
        v5 = pstDevRes->stDevIrqInfo.u64IrqCnt;
        v6 = MI_DISP_COMMON_GetTimestamp();
        DISP_DBG_PRINT("[%s:%d][dev:%d] cur isr cnt:%lld,timestamp:%lld\n", v2, 0x3f9, (u32)bVar1, v5, v6);
    }
    return 0;
}

static void _MI_DISP_PASS_ReleaseChnTask(MI_DISP_IMPL_InputChnRes_t *pstChnRes, mi_sys_ChnInputTaskInfo_t *pstInputTask)
{
    if (pstChnRes->pstOnScreenTask != pstInputTask)
    {
        if (pstChnRes->pstFiredTask == pstInputTask)
            pstChnRes->pstFiredTask = NULL;
        return;
    }
    pstChnRes->pstOnScreenTask = NULL;
}

mi_sys_TaskStatus_e MI_DISP_PASS_CheckInputTaskStatus(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, MI_U64 u64MillsecAfterTaskEnqueued, void *pUsrData)
{
    u64 uVar1;
    u64 uVar2;
    MI_BOOL MVar3;
    char *pcVar4;
    mi_sys_TaskStatus_e mVar5;
    mi_sys_ChnInputTaskInfo_t *pstInputTask_00;
    MI_DISP_IMPL_InputChnRes_t *pstChnRes;
    CamOsTsem_t *p0;
    u32 v5;
    u32 v4;
    MI_DISP_IMPL_LayerRes_t *pMVar6;
    MI_U64 MVar7;

    if (pUsrData == NULL)
        MI_SYS_Proc_BugOn(0x418);
    v5 = (u32)pstInputTask->u16ChnId;
    v4 = (u32)*(u8 *)((int)pUsrData + 0x10);
    pstChnRes = *(MI_DISP_IMPL_InputChnRes_t **)((int)pUsrData + v5 * 4 + 0x42c);
    if (pstChnRes == NULL)
        MI_SYS_Proc_BugOn(0x41c);
    if (pstChnRes->pstLayerRes == NULL)
        MI_SYS_Proc_BugOn(0x41d);
    pMVar6 = pstChnRes->pstLayerRes;
    if ((1 << pstChnRes->u8PortId & g_stModuleParam.au32LayerTraceLevel[pMVar6->u32LayerId]) != 0)
    {
        pcVar4 = MI_SYS_Proc_FuncName();
        DISP_DBG_PRINT("[%s:%d][dev:%d][chn:%d] FiredTask:%px, OnScreenTask:%px, Checktask:%px-%d, CurIsrNum:%llu\n", pcVar4, 0x420, v4, v5, pstChnRes->pstFiredTask, pstChnRes->pstOnScreenTask, pstInputTask, (int)pstInputTask->pInputTaskDrvPrivData, *(u64 *)((int)pUsrData + 0x20));
    }
    p0 = &pstChnRes->stChnResSem;
    CamOsTsemDown(p0);
    if ((((int)(pstChnRes->eChnStatus << 3) < 0) && (-1 < (int)(pstChnRes->eChnStatus << 0x1a))) && ((pMVar6->u32LayerType != 2 || (pstChnRes->bUnBindInput == 0))))
    {
        if ((pstChnRes->pstFiredTask != NULL) && (MVar3 = MI_DISP_COMMON_CheckChnTaskDone(pstMHALCMDQ,pstChnRes), MVar3 != 0))
        {
            if (pstChnRes->bFirstShowFrame != 0)
            {
                g_mi_sys_internal_apis.mi_sys_RecodeTimeStamp(0x43a,"DISP_FirstFrameDone");
                pstChnRes->bFirstShowFrame = 0;
            }
            pstInputTask_00 = pstChnRes->pstFiredTask;
            pstChnRes->pstFiredTask = NULL;
            pstChnRes->pstOnScreenTask = pstInputTask_00;
            _MI_DISP_PASS_SetRegionFrameDone(*(MI_U8 *)((int)pUsrData + 0x10),pstInputTask_00);
        }
        if ((pstChnRes->pstOnScreenTask == pstInputTask) || (pstChnRes->pstFiredTask == pstInputTask))
        {
            CamOsTsemUp(p0);
            mVar5 = E_MI_SYS_TASK_RUNING;
        }
        else
        {
            MI_DISP_COMMON_PerfStatistics(&pstChnRes->stPerfStatInfo);
            if ((1 << pstChnRes->u8PortId & g_stModuleParam.au32LayerTraceLevel[pstChnRes->pstLayerRes->u32LayerId]) != 0)
            {
                pcVar4 = MI_SYS_Proc_FuncName();
                uVar1 = pstInputTask->pastInputPortBufInfo[0]->stFrameData.phyAddr[0];
                uVar2 = pstInputTask->pastInputPortBufInfo[0]->stFrameData.phyAddr[1];
                MVar7 = MI_DISP_COMMON_GetTimestamp();
                DISP_DBG_PRINT("[%s:%d][dev:%d][chn:%d] release input buff[%llx-%llx], timestamp:%lld, sw fence: %hu\n", pcVar4, 0x44a, v4, v5, uVar1, uVar2, MVar7, (u32)pstInputTask->u16TaskFence);
            }
            CamOsTsemUp(p0);
            mVar5 = E_MI_SYS_TASK_DONE;
        }
    }
    else
    {
        _MI_DISP_PASS_ReleaseChnTask(pstChnRes,pstInputTask);
        _MI_DISP_PASS_SetRegionFrameDone(*(MI_U8 *)((int)pUsrData + 0x10),pstInputTask);
        if ((1 << pstChnRes->u8PortId & g_stModuleParam.au32LayerTraceLevel[pstChnRes->pstLayerRes->u32LayerId]) != 0)
        {
            pcVar4 = MI_SYS_Proc_FuncName();
            uVar1 = pstInputTask->pastInputPortBufInfo[0]->stFrameData.phyAddr[0];
            uVar2 = pstInputTask->pastInputPortBufInfo[0]->stFrameData.phyAddr[1];
            MVar7 = MI_DISP_COMMON_GetTimestamp();
            DISP_DBG_PRINT("[%s:%d][dev:%d][chn:%d] drop input buff[%llx-%llx], timestamp:%lld\n", pcVar4, 0x42d, v4, v5, uVar1, uVar2, MVar7);
        }
        CamOsTsemUp(p0);
        mVar5 = E_MI_SYS_TASK_DROP;
    }
    return mVar5;
}

mi_sys_TaskStatus_e MI_DISP_PASS_DequeueInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, void *pUsrData)
{
    return E_MI_SYS_TASK_DONE;
}

mi_sys_TaskStatus_e MI_DISP_PASS_CheckOutputTaskStatus(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstInputTask, MI_U64 u64MillsecAfterTaskEnqueued, void *pUsrData)
{
    return E_MI_SYS_TASK_DONE;
}

mi_sys_TaskStatus_e MI_DISP_PASS_DequeueOutputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstInputTask, void *pUsrData)
{
    return MI_DISP_PASS_DequeueInputTask(pstMHALCMDQ, (mi_sys_ChnInputTaskInfo_t *)pstInputTask, pUsrData);
}


MI_S32 MI_DISP_PASS_OnGetInputPortBindCapability(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort, mi_sys_BindChnPort_t *pstChnPeerOutputPort, mi_sys_PortBindCaps_t *pstPortBindCaps, void *pUsrData)
{
    if (pstPortBindCaps == NULL)
        MI_SYS_Proc_BugOn(0x47d);
    pstPortBindCaps->u16ExtSupportedBindMode = 1;
    return 0;
}

MI_S32 MI_DISP_PASS_OnGetOutputPortBindCapability(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort, mi_sys_BindChnPort_t *pstChnPeerInputPort, mi_sys_PortBindCaps_t *pstPortBindCaps, void *pUsrData)
{
    if (pstPortBindCaps == NULL)
        MI_SYS_Proc_BugOn(0x48c);
    pstPortBindCaps->u16ExtSupportedBindMode = 1;
    return 0;
}

MI_S32 MI_DISP_PASS_OnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort, mi_sys_BindChnPort_t *pstChnPeerOutputPort, mi_sys_BindSetting_t *pstBindSetting, void *pUsrData)
{
    u8 bVar1;
    u16 uVar2;
    MI_S32 MVar4;
    int iVar5;

    if (pUsrData == NULL)
        MI_SYS_Proc_BugOn(0x49e);
    uVar2 = pstChnCurInputPort->u16ChnId;
    iVar5 = *(int *)((int)pUsrData + (u32)uVar2 * 4 + 0x42c);
    if (iVar5 == 0)
    {
        bVar1 = *(u8 *)((int)pUsrData + 0x10);
        DBG_INFO(1188, "DevId:%d ChnId:%d has not been enabled\n", (u32)bVar1, (u32)uVar2);
        MVar4 = -0x5ff0dfe1;
    }
    else
    {
        MVar4 = 0;
        *(u8 *)(iVar5 + 0x60) = 0;
        *(MI_U16 *)(iVar5 + 0x62) = pstBindSetting->u16BindMode;
    }
    return MVar4;
}

MI_S32 MI_DISP_PASS_OnUnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort,
                                      mi_sys_BindChnPort_t *pstChnPeerOutputPort, void *pUsrData)
{
    MI_U32 u8DevId;
    MI_U32 u16ChnId;
    MI_DISP_IMPL_DevRes_t *pstDevRes = (MI_DISP_IMPL_DevRes_t *)pUsrData;
    MI_DISP_IMPL_InputChnRes_t *pstChnRes;

    MI_DISP_BUG_ON(1208, pstDevRes == NULL);
    u8DevId = pstDevRes->u8DevId;
    u16ChnId = pstChnCurInputPort->u16ChnId;
    pstChnRes = pstDevRes->apstInputChnRes[u16ChnId];
    if (pstChnRes == NULL)
    {
        DBG_INFO(1214, "DevId:%d ChnId:%d has not been enabled\n", u8DevId, u16ChnId);
        return MI_ERR_DISP_FAILED;
    }
    pstChnRes->bUnBindInput = TRUE;
    return MI_SUCCESS;
}

MI_S32 MI_DISP_PASS_OnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort, mi_sys_BindChnPort_t *pstChnPeerInputPort, mi_sys_BindSetting_t *pstBindSetting, void *pUsrData)
{
    return 0;
}

MI_S32 MI_DISP_PASS_OnUnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort, mi_sys_BindChnPort_t *pstChnPeerInputPort, void *pUsrData)
{
    return 0;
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

    DBG_ENTER(1259, "pstMHALCMDQ: %px\n", pstMHALCMDQ);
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
        DBG_EXIT_OK(1274, "");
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
            DBG_WRN(1289, "no OnScreenTask! \n");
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
    DBG_EXIT_OK(1325, "");
    return MI_SUCCESS;
}

MI_BOOL MI_DISP_PASS_WakeUpBySelf(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId, void *pUsrData)
{
    return MI_DISP_PASS_BarrierByPass(hDrvHandle, u8PassId, pUsrData);
}


MI_U32 MI_DISP_PASS_OnCusFrcChanged(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort, mi_sys_FrameRate_t *pstSrcFrmrate, mi_sys_FrameRate_t *pstDstFrmrate, void *pUsrData)
{
    u32 uVar1;
    char *v2;
    MI_U32 MVar2;
    u32 uVar3;
    u8 uVar4;
    MI_U32 MVar5;
    int iVar6;

    iVar6 = *(int *)((int)pUsrData + (u32)pstChnCurInputPort->u16ChnId * 4 + 0x42c);
    if (iVar6 != 0)
    {
        uVar1 = pstSrcFrmrate->u32Num;
        *(u32 *)(iVar6 + 0x74) = uVar1;
        MVar2 = pstSrcFrmrate->u32Den;
        *(MI_U32 *)(iVar6 + 0x78) = MVar2;
        uVar3 = pstDstFrmrate->u32Num;
        *(u32 *)(iVar6 + 0x7c) = uVar3;
        MVar5 = pstDstFrmrate->u32Den;
        *(MI_U32 *)(iVar6 + 0x80) = MVar5;
        if ((((uVar1 & 0xffff) | MVar2 << 0x10) == 0xffffffff) && (((uVar3 & 0xffff) | MVar5 << 0x10) != 0xffffffff))
        {
            uVar4 = 1;
        }
        else
            uVar4 = 0;
        *(u8 *)(iVar6 + 0x84) = uVar4;
        if ((1 << *(s8 *)(iVar6 + 0x12) & g_stModuleParam.au32LayerTraceLevel[**(int **)(iVar6 + 0xc)]) != 0)
        {
            v2 = MI_SYS_Proc_FuncName();
            DISP_DBG_PRINT("[%s:%d]DevId:%d, ChnId:%d, SrcFrmrate:%d/%d, DstFrmrate:%d/%d\n", v2, 0x556, (u32)pstChnCurInputPort->u8DevId, (u32)pstChnCurInputPort->u16ChnId, *(int *)(iVar6 + 0x74), *(int *)(iVar6 + 0x78), *(int *)(iVar6 + 0x7c), *(int *)(iVar6 + 0x80));
        }
    }
    return 0;
}
