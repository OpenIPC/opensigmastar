#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "../../interface/include/internal/kernel/mi_common_internal.h"
#include "../../interface/include/internal/kernel/mi_print.h"
#include "mi_sys_datatype.h"
#include "mi_rgn_datatype.h"
#include "../../interface/include/sys/mi_sys_internal_rel.h"
#include "../../interface/include/sys/mi_sys_internal.h"
#include "../../interface/include/rgn/mi_rgn_datatype_internal.h"
#include "../../interface/include/rgn/mi_rgn_internal.h"
#include "../../interface/include/venc/mi_venc_internal.h"
#include "../sys/hal_common/hal_cmdq_internal.h"
#include "mi_venc_datatype.h"
#include "mi_venc_impl.h"
#include "mi_venc_core.h"
#include "mi_venc_drvcfg.h"
#include "mi_venc_rgn.h"

MI_BOOL IS_PRINT_MATCH_venc(int level, const char *file, const char *func);

#define MI_PRINT_MATCH IS_PRINT_MATCH_venc

#define MI_VENC_BOOT_TIME_MS() (mi_sys_get_boot_time_in_ns() / 1000000)

#define MI_VENC_RGN_APIS() ((mi_rgn_InternalApis_t *)mi_rgn_GetInternalApis())

#define MI_VENC_RGN_MEM_CMDQ_NUM 4

static MI_S32 _MI_VENC_RGN_GetEncMode(MI_VENC_CORE_ChnRes_t *pstChnRes)
{
    MI_S32 s32GopEncMode;

    switch (pstChnRes->stChnAttr.stVeAttr.eType)
    {
        case E_MI_VENC_MODTYPE_H264E:
            s32GopEncMode = E_MI_GOP_ENC_MD_VENC_H264;
            break;
        case E_MI_VENC_MODTYPE_H265E:
            s32GopEncMode = E_MI_GOP_ENC_MD_VENC_H265;
            break;
        case E_MI_VENC_MODTYPE_JPEGE:
            s32GopEncMode = pstChnRes->eInputFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV ? E_MI_GOP_ENC_MD_JPE_422 : E_MI_GOP_ENC_MD_JPE_420;
            break;
        default:
            s32GopEncMode = -1;
            break;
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
            DBG_WRN(73, "Unknow dev id:%d\n", pstDevRes->u32DevId);
            break;
    }
    return s32RgnSrcId;
}

MI_S32 MI_VENC_RGN_NotifyFrameDone(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_BOOL bReset, mi_sys_ChnInputTaskInfo_t *pstInputTask)
{
    MI_VENC_CORE_ChnRes_t *pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);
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
    if (MI_VENC_RGN_APIS()->fpNotifyFrameDone(&stRgnCmd, &stRgnPathCtx) != MI_SUCCESS)
        DBG_ERR(103, " mi_rgn_NotifyFenceDone failed.\n");
    return MI_SUCCESS;
}

MI_S32 MI_VENC_RGN_CloseGwin(MI_VENC_DEV VeDev)
{
    MI_VENC_CORE_DevRes_t * pstDevRes = MI_VENC_CORE_GetDevResHandle(VeDev);
    mi_rgn_ProcessCmdInfo_t stRgnCmd;
    MI_U32                  u32ChnId;

    for (u32ChnId = 0; u32ChnId < pstDevRes->u32MaxChnNum; u32ChnId++)
    {
        CamOsMemset(&stRgnCmd, 0, sizeof(stRgnCmd));
        stRgnCmd.stChnPort.eModId     = E_MI_MODULE_ID_VENC;
        stRgnCmd.stChnPort.s32DevId   = VeDev;
        stRgnCmd.stChnPort.s32ChnId   = u32ChnId;
        stRgnCmd.stChnPort.s32PortId  = 0;
        stRgnCmd.stChnPort.bInputPort = FALSE;
        stRgnCmd.stChnPortAttr.enType = MI_VENC_CORE_IsJpegDevice(pstDevRes->u32DevId) ? E_MI_RGN_SRC_TYPE_JPE : E_MI_RGN_SRC_TYPE_VENC;
        stRgnCmd.stChnPortAttr.s32ProcessSourceId = _MI_VENC_RGN_GetRgnSrcId(pstDevRes);
        MI_VENC_RGN_APIS()->fpPassDeinit(&stRgnCmd, NULL);
    }
    return MI_SUCCESS;
}

MI_S32 MI_VENC_RGN_Process(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MHAL_CMDQ_CmdqInterface_t *pstCmdq, mi_sys_ChnInputTaskInfo_t *pstInputTask, MI_BOOL bOutputEs)
{
    MI_S32                  s32Ret    = MI_SUCCESS;
    MI_VENC_CORE_DevRes_t * pstDevRes = MI_VENC_CORE_GetDevResHandle(VeDev);
    MI_VENC_CORE_ChnRes_t * pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);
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
        stRgnCmd.stChnPortAttr.enType = E_MI_RGN_SRC_TYPE_JPE;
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
    else
    {
        stRgnCmd.stChnPortAttr.enType = E_MI_RGN_SRC_TYPE_VENC;
    }
    stRgnCmd.stChnPortAttr.stScreenSize.u32Width  = u32StretchWidth;
    stRgnCmd.stChnPortAttr.stScreenSize.u32Height = u32StretchHeight;
    stRgnCmd.stChnPortAttr.stWindowSize.u32Width  = u32StretchWidth;
    stRgnCmd.stChnPortAttr.stWindowSize.u32Height = u32StretchHeight;
    stRgnCmd.stChnPortAttr.stWindowPoint.u32X     = 0;
    stRgnCmd.stChnPortAttr.stWindowPoint.u32Y     = 0;
    stRgnCmd.stChnPortAttr.enGopEncMode           = _MI_VENC_RGN_GetEncMode(pstChnRes);
    stRgnCmd.stChnPortAttr.s32ProcessSourceId     = _MI_VENC_RGN_GetRgnSrcId(pstDevRes);
    stRgnCmd.stChnPort.eModId                     = E_MI_MODULE_ID_VENC;
    stRgnCmd.stChnPort.s32DevId                   = pstDevRes->u32DevId;
    stRgnCmd.stChnPort.s32ChnId                   = pstChnRes->u32ChnId;
    stRgnCmd.stChnPort.s32PortId                  = 0;
    CamOsMemset(&stRgnPathCtx, 0, sizeof(stRgnPathCtx));
    stRgnPathCtx.pTask = pstInputTask;
    if (MI_VENC_RGN_APIS()->fpProcess(&stRgnCmd, pstCmdq, &stRgnPathCtx) != MI_SUCCESS)
    {
        DBG_ERR(193, "mi_rgn_Process failed.\n");
        s32Ret = -1;
    }
    return s32Ret;
}

static MI_VENC_CORE_RgnCmdq_t *_MI_VENC_RGN_CreateMemCmdq(MI_VENC_DEV VeDev)
{
    MI_VENC_CORE_DevRes_t *    pstDevRes   = MI_VENC_CORE_GetDevResHandle(VeDev);
    MI_VENC_DRVCFG_HalDevCb_t *pstHalDevCb = pstDevRes->pstHalDevCb;
    MI_U8                      u8RgnCmdqIdx;

    for (u8RgnCmdqIdx = 0; u8RgnCmdqIdx < MI_VENC_RGN_MEM_CMDQ_NUM; u8RgnCmdqIdx++)
    {
        if (!pstDevRes->stRgnCmdq[u8RgnCmdqIdx].pstCmdq)
        {
            MHAL_CMDQ_BufDescript_t stBufDescript;

            CamOsMemset(&stBufDescript, 0, sizeof(stBufDescript));
            pstHalDevCb->GetDevCmdqBufLen(&stBufDescript.u32CmdqBufSize);
            stBufDescript.u32CmdqBufSize += MI_VENC_RGN_APIS()->fpGetCmdqSize(E_MI_RGN_SRC_TYPE_VENC);
            stBufDescript.u32CmdqBufSizeAlign          = 8;
            pstDevRes->stRgnCmdq[u8RgnCmdqIdx].pstCmdq = HAL_CMDQ_GetInternalApis()->mhal_cmdq_CreateMemoryScriptCmdq(&stBufDescript);
            MI_VENC_INFO(223, "ms[%lld] dev%u u8RgnCmdqIdx: %u stRgnCmdq: %px\n", MI_VENC_BOOT_TIME_MS(), pstDevRes->u32DevId, u8RgnCmdqIdx,
                     pstDevRes->stRgnCmdq[u8RgnCmdqIdx].pstCmdq);
            return &pstDevRes->stRgnCmdq[u8RgnCmdqIdx];
        }
    }
    DBG_ERR(231, "create mem cmdq more than max task num\n");
    return NULL;
}

MI_S32 MI_VENC_RGN_DestroyMemCmdq(MI_VENC_DEV VeDev)
{
    MI_VENC_CORE_DevRes_t *pstDevRes = MI_VENC_CORE_GetDevResHandle(VeDev);
    MI_U32                 u32CmdqIdx;

    for (u32CmdqIdx = 0; u32CmdqIdx < MI_VENC_RGN_MEM_CMDQ_NUM; u32CmdqIdx++)
    {
        if (pstDevRes->stRgnCmdq[u32CmdqIdx].pstCmdq)
        {
            MI_VENC_INFO(248, "ms[%lld] dev%u u8RgnCmdqIdx: %u stRgnCmdq: %px\n", MI_VENC_BOOT_TIME_MS(), pstDevRes->u32DevId, u32CmdqIdx,
                     pstDevRes->stRgnCmdq[u32CmdqIdx].pstCmdq);
            HAL_CMDQ_GetInternalApis()->mhal_cmdq_DestoryMemoryScriptCmdq(pstDevRes->stRgnCmdq[u32CmdqIdx].pstCmdq);
            pstDevRes->stRgnCmdq[u32CmdqIdx].pstCmdq   = NULL;
            pstDevRes->stRgnCmdq[u32CmdqIdx].bCmdqFree = FALSE;
        }
    }
    return MI_SUCCESS;
}

void MI_VENC_RGN_AllocMemCmdq(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_VENC_CORE_DevRes_t *pstDevRes = MI_VENC_CORE_GetDevResHandle(VeDev);
    MI_VENC_CORE_ChnRes_t *pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);
    MI_U32                 u32CmdqIdx;

    for (u32CmdqIdx = 0; u32CmdqIdx < MI_VENC_RGN_MEM_CMDQ_NUM; u32CmdqIdx++)
    {
        if (!pstDevRes->stRgnCmdq[u32CmdqIdx].pstCmdq)
            break;
        if (pstDevRes->stRgnCmdq[u32CmdqIdx].bCmdqFree)
        {
            pstDevRes->stRgnCmdq[u32CmdqIdx].bCmdqFree = FALSE;
            pstChnRes->pstRgnMemCmdq                   = pstDevRes->stRgnCmdq[u32CmdqIdx].pstCmdq;
            break;
        }
    }
    if (!pstChnRes->pstRgnMemCmdq)
    {
        MI_VENC_CORE_RgnCmdq_t *pstRgnCmdq = _MI_VENC_RGN_CreateMemCmdq(pstDevRes->u32DevId);

        if (pstRgnCmdq && pstRgnCmdq->pstCmdq)
        {
            pstRgnCmdq->bCmdqFree    = FALSE;
            pstChnRes->pstRgnMemCmdq = pstRgnCmdq->pstCmdq;
        }
    }
}

void MI_VENC_RGN_FreeMemCmdq(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_VENC_CORE_DevRes_t *pstDevRes = MI_VENC_CORE_GetDevResHandle(VeDev);
    MI_VENC_CORE_ChnRes_t *pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);
    MI_U32                 u32CmdqIdx;

    for (u32CmdqIdx = 0; u32CmdqIdx < MI_VENC_RGN_MEM_CMDQ_NUM; u32CmdqIdx++)
    {
        if (pstChnRes->pstRgnMemCmdq && pstChnRes->pstRgnMemCmdq == pstDevRes->stRgnCmdq[u32CmdqIdx].pstCmdq)
        {
            pstChnRes->pstRgnMemCmdq                   = NULL;
            pstDevRes->stRgnCmdq[u32CmdqIdx].bCmdqFree = TRUE;
        }
    }
}

MS_S32 MI_VENC_RGN_OnSuspend(MI_VENC_DEV VeDev)
{
    MI_S32                     s32Ret;
    MI_VENC_CORE_DevRes_t *    pstDevRes = MI_VENC_CORE_GetDevResHandle(VeDev);
    mi_rgn_ProcessSourceType_e enType = MI_VENC_CORE_IsJpegDevice(pstDevRes->u32DevId) ? E_MI_RGN_SRC_TYPE_JPE : E_MI_RGN_SRC_TYPE_VENC;

    s32Ret = MI_VENC_RGN_APIS()->fpSuspend(enType, _MI_VENC_RGN_GetRgnSrcId(pstDevRes));
    if (s32Ret != MI_SUCCESS)
        DBG_ERR(326, "dev%u RGN Suspend failed, return 0x%x\n", VeDev, s32Ret);
    return s32Ret;
}

MS_S32 MI_VENC_RGN_OnResume(MI_VENC_DEV VeDev)
{
    MI_S32                     s32Ret;
    MI_VENC_CORE_DevRes_t *    pstDevRes = MI_VENC_CORE_GetDevResHandle(VeDev);
    mi_rgn_ProcessSourceType_e enType = MI_VENC_CORE_IsJpegDevice(pstDevRes->u32DevId) ? E_MI_RGN_SRC_TYPE_JPE : E_MI_RGN_SRC_TYPE_VENC;

    s32Ret = MI_VENC_RGN_APIS()->fpResume(enType, _MI_VENC_RGN_GetRgnSrcId(pstDevRes));
    if (s32Ret != MI_SUCCESS)
        DBG_ERR(345, "dev%u RGN Resume failed, return 0x%x\n", VeDev, s32Ret);
    return s32Ret;
}
