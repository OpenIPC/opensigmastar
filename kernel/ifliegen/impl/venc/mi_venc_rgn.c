#include "cam_os_wrapper.h"
#include "mhal_cmdq.h"
#include "mi_common_datatype.h"
#include "mi_common_internal.h"
#include "mi_print.h"
#include "mi_sys_datatype.h"
#include "mi_rgn_datatype.h"
#include "mi_sys_internal_rel.h"
#include "mi_sys_internal.h"
#include "mi_sys_proc_fs_internal.h"
#include "mi_rgn_datatype_internal.h"
#include "mi_rgn_internal.h"
#include "mi_venc_internal.h"
#include "mi_venc_datatype.h"
#include "mi_venc_impl.h"
#include "mi_venc_core.h"
#include "mi_venc_drvcfg.h"
#include "mi_venc_rgn.h"
#include "venc_macros.h"

#define MI_VENC_RGN_APIS() ((mi_rgn_InternalApis_t *)mi_rgn_GetInternalApis())

static MI_S32 _MI_VENC_RGN_GetEncMode(MI_VENC_CORE_ChnRes_t *pstChnRes)
{
    MI_S32 s32GopEncMode = -1;

    if (pstChnRes->stChnAttr.stVeAttr.eType == E_MI_VENC_MODTYPE_JPEGE)
    {
        if (pstChnRes->eInputFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV)
            s32GopEncMode = E_MI_GOP_ENC_MD_JPE_422;
        else
            s32GopEncMode = E_MI_GOP_ENC_MD_JPE_420;
    }
    else if (pstChnRes->stChnAttr.stVeAttr.eType == E_MI_VENC_MODTYPE_H264E)
    {
        s32GopEncMode = E_MI_GOP_ENC_MD_VENC_H264;
    }
    else if (pstChnRes->stChnAttr.stVeAttr.eType == E_MI_VENC_MODTYPE_H265E)
    {
        s32GopEncMode = E_MI_GOP_ENC_MD_VENC_H265;
    }
    return s32GopEncMode;
}

static MI_S32 _MI_VENC_RGN_GetRgnSrcId(MI_VENC_CORE_DevRes_t *pstDevRes)
{
    MI_S32 s32RgnSrcId = -1;

    switch (pstDevRes->u32DevId)
    {
        case E_MI_VENC_DEV_ID_H26X:
        case E_MI_VENC_DEV_ID_JPEG:
            s32RgnSrcId = 0;
            break;
        case E_MI_VENC_DEV_ID_H26X_1:
        case E_MI_VENC_DEV_ID_JPEG_1:
            s32RgnSrcId = 1;
            break;
        default:
            DBG_WRN(72, "Unknow dev id:%d\n", pstDevRes->u32DevId);
            break;
    }
    return s32RgnSrcId;
}

MI_S32 MI_VENC_RGN_NotifyFrameDone(MI_VENC_CORE_ChnRes_t *pstChnRes, MI_BOOL bReset, mi_sys_ChnInputTaskInfo_t *pstInputTask)
{
    MI_S32                  s32Ret;
    mi_rgn_ProcessCmdInfo_t stRgnCmd;
    mi_rgn_PathContext_t    stRgnPathCtx;

    CamOsMemset(&stRgnCmd, 0, sizeof(stRgnCmd));
    stRgnCmd.stChnPort.eModId        = E_MI_MODULE_ID_VENC;
    stRgnCmd.stChnPort.s32DevId      = pstChnRes->pstDevRes->u32DevId;
    stRgnCmd.stChnPort.s32ChnId      = pstChnRes->u32ChnId;
    stRgnCmd.stChnPort.s32PortId     = 0;
    stRgnCmd.stChnPort.bInputPort    = FALSE;
    stRgnCmd.stChnPortAttr.bEnable   = TRUE;
    stRgnCmd.stChnPortAttr.bReset    = bReset;
    stRgnCmd.stChnPortAttr.enType    = MI_VENC_CORE_IsJpegDevice(pstChnRes->pstDevRes->u32DevId) ? E_MI_RGN_SRC_TYPE_JPE : E_MI_RGN_SRC_TYPE_VENC;
    stRgnCmd.stChnPortAttr.s32ProcessSourceId = _MI_VENC_RGN_GetRgnSrcId(pstChnRes->pstDevRes);
    CamOsMemset(&stRgnPathCtx, 0, sizeof(stRgnPathCtx));
    stRgnPathCtx.pTask       = pstInputTask;
    stRgnPathCtx.u8TaskDepth = 0;
    s32Ret                   = MI_VENC_RGN_APIS()->fpNotifyFrameDone(&stRgnCmd, &stRgnPathCtx);
    if (s32Ret != MI_SUCCESS)
        DBG_ERR(103, " mi_rgn_NotifyFrameDone failed 0x%x\n", s32Ret);
    return MI_SUCCESS;
}

MI_S32 MI_VENC_RGN_CloseGwin(MI_VENC_CORE_DevRes_t *pstDevRes)
{
    MI_S32                     s32Ret      = MI_SUCCESS;
    MI_VENC_DRVCFG_HalDevCb_t *pstHalDevCb = pstDevRes->pstHalDevCb;
    mi_rgn_ProcessCmdInfo_t    stRgnCmd;
    MI_U32                     u32ChnId;

    MI_VENC_DEV_LOCK(pstDevRes);
    if (pstDevRes->hHalDev && pstHalDevCb->ForcePower)
        pstHalDevCb->ForcePower(pstDevRes->hHalDev, TRUE);
    for (u32ChnId = 0; u32ChnId < pstDevRes->u32MaxChnNum; u32ChnId++)
    {
        CamOsMemset(&stRgnCmd, 0, sizeof(stRgnCmd));
        stRgnCmd.stChnPort.eModId     = E_MI_MODULE_ID_VENC;
        stRgnCmd.stChnPort.s32DevId   = pstDevRes->u32DevId;
        stRgnCmd.stChnPort.s32ChnId   = u32ChnId;
        stRgnCmd.stChnPort.s32PortId  = 0;
        stRgnCmd.stChnPort.bInputPort = FALSE;
        stRgnCmd.stChnPortAttr.enType = MI_VENC_CORE_IsJpegDevice(pstDevRes->u32DevId) ? E_MI_RGN_SRC_TYPE_JPE : E_MI_RGN_SRC_TYPE_VENC;
        stRgnCmd.stChnPortAttr.s32ProcessSourceId = _MI_VENC_RGN_GetRgnSrcId(pstDevRes);
        MI_VENC_RGN_APIS()->fpPassDeinit(&stRgnCmd, NULL);
    }
    if (pstDevRes->hHalDev && pstHalDevCb->ForcePower)
        pstHalDevCb->ForcePower(pstDevRes->hHalDev, FALSE);
    MI_VENC_DEV_UNLOCK(pstDevRes);
    return s32Ret;
}

MI_S32 MI_VENC_RGN_Process(MI_VENC_CORE_DevRes_t *pstDevRes, MI_VENC_CORE_ChnRes_t *pstChnRes, MHAL_CMDQ_CmdqInterface_t *pstCmdq,
                           mi_sys_ChnInputTaskInfo_t *pstInputTask, MI_BOOL bOutputEs, MI_VENC_IMPL_Buffer_t *pstRgnRegInitBuf)
{
    MI_S32                  s32Ret = MI_SUCCESS;
    MI_U32                  u32StretchWidth, u32StretchHeight;
    mi_rgn_ProcessCmdInfo_t stRgnCmd;
    mi_rgn_PathContext_t    stRgnPathCtx;

    CamOsMemset(&stRgnCmd, 0, sizeof(stRgnCmd));
    stRgnCmd.stChnPortAttr.bEnable      = bOutputEs;
    stRgnCmd.stChnPortAttr.bForceUpdate = !MI_VENC_CORE_IsJpegDevice(pstDevRes->u32DevId);
    u32StretchWidth                     = pstChnRes->stCtx.u32EncW;
    u32StretchHeight                    = pstChnRes->stCtx.u32EncH;
    if (MI_VENC_CORE_IsJpegDevice(pstDevRes->u32DevId))
    {
        if (pstChnRes->stInputBufInfo.ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
        {
            u32StretchWidth  = (u32StretchWidth + 15) & ~15;
            u32StretchHeight = (u32StretchHeight + 15) & ~15;
        }
        else
        {
            u32StretchWidth  = (u32StretchWidth + 7) & ~7;
            u32StretchHeight = (u32StretchHeight + 7) & ~7;
        }
    }
    stRgnCmd.stChnPortAttr.enType = MI_VENC_CORE_IsJpegDevice(pstDevRes->u32DevId) ? E_MI_RGN_SRC_TYPE_JPE : E_MI_RGN_SRC_TYPE_VENC;
    stRgnCmd.stChnPortAttr.stScreenSize.u32Width  = u32StretchWidth;
    stRgnCmd.stChnPortAttr.stScreenSize.u32Height = u32StretchHeight;
    stRgnCmd.stChnPortAttr.stWindowSize.u32Width  = pstChnRes->stCtx.u32EncW;
    stRgnCmd.stChnPortAttr.stWindowSize.u32Height = pstChnRes->stCtx.u32EncH;
    stRgnCmd.stChnPortAttr.stWindowPoint.s32X     = 0;
    stRgnCmd.stChnPortAttr.stWindowPoint.s32Y     = 0;
    stRgnCmd.stChnPortAttr.enGopEncMode           = _MI_VENC_RGN_GetEncMode(pstChnRes);
    stRgnCmd.stChnPortAttr.s32ProcessSourceId     = _MI_VENC_RGN_GetRgnSrcId(pstDevRes);
    stRgnCmd.stChnPort.eModId                     = E_MI_MODULE_ID_VENC;
    stRgnCmd.stChnPort.s32DevId                   = pstDevRes->u32DevId;
    stRgnCmd.stChnPort.s32ChnId                   = pstChnRes->u32ChnId;
    stRgnCmd.stChnPort.s32PortId                  = 0;
    if (mi_venc_impl_IsH26xDevice(pstDevRes->u32DevId))
    {
        stRgnCmd.stCmdBufInfo.virtAddr = (MI_VIRT)pstRgnRegInitBuf->pVirtualAddress;
        stRgnCmd.stCmdBufInfo.phyAddr  = pstRgnRegInitBuf->u64phyAddress;
        stRgnCmd.stCmdBufInfo.u32Size  = pstRgnRegInitBuf->u32Size;
    }
    CamOsMemset(&stRgnPathCtx, 0, sizeof(stRgnPathCtx));
    stRgnPathCtx.pTask = pstInputTask;
    if (MI_VENC_RGN_APIS()->fpProcess(&stRgnCmd, pstCmdq, &stRgnPathCtx) != MI_SUCCESS)
    {
        DBG_ERR(213, "mi_rgn_Process failed.\n");
        s32Ret = -1;
    }
    pstChnRes->bRgnAttached      = MI_VENC_RGN_APIS()->fpHasAnyRegion(&stRgnCmd.stChnPort);
    pstChnRes->u32RgnBufUsedSize = stRgnCmd.stCmdBufInfo.u32UsedSize;
    if (pstChnRes->u32RgnBufUsedSize & 7)
        DBG_ERR(220, "rgn reg init use size 0x%x not align, need check\n", pstChnRes->u32RgnBufUsedSize);
    return s32Ret;
}

MS_S32 MI_VENC_RGN_GetCmdSize(void)
{
    return (MI_VENC_RGN_APIS()->fpGetCmdqSize(E_MI_RGN_SRC_TYPE_VENC) + 15) & ~15;
}

MS_S32 MI_VENC_RGN_OnSuspend(MI_VENC_CORE_DevRes_t *pstDevRes)
{
    MI_S32                     s32Ret;
    mi_rgn_ProcessSourceType_e enType = MI_VENC_CORE_IsJpegDevice(pstDevRes->u32DevId) ? E_MI_RGN_SRC_TYPE_JPE : E_MI_RGN_SRC_TYPE_VENC;

    s32Ret = MI_VENC_RGN_APIS()->fpSuspend(enType, _MI_VENC_RGN_GetRgnSrcId(pstDevRes));
    if (s32Ret != MI_SUCCESS)
        DBG_ERR(357, "dev%u RGN Suspend failed, return 0x%x\n", pstDevRes->u32DevId, s32Ret);
    return s32Ret;
}

MS_S32 MI_VENC_RGN_OnResume(MI_VENC_CORE_DevRes_t *pstDevRes)
{
    MI_S32                     s32Ret;
    mi_rgn_ProcessSourceType_e enType = MI_VENC_CORE_IsJpegDevice(pstDevRes->u32DevId) ? E_MI_RGN_SRC_TYPE_JPE : E_MI_RGN_SRC_TYPE_VENC;

    s32Ret = MI_VENC_RGN_APIS()->fpResume(enType, _MI_VENC_RGN_GetRgnSrcId(pstDevRes));
    if (s32Ret != MI_SUCCESS)
        DBG_ERR(374, "dev%u RGN Resume failed, return 0x%x\n", pstDevRes->u32DevId, s32Ret);
    return s32Ret;
}
