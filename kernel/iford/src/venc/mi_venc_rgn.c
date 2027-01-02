#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "internal/kernel/mi_common_internal.h"
#include "internal/kernel/mi_print.h"
#include "mi_sys_datatype.h"
#include "mi_rgn_datatype.h"
#include "sys/mi_sys_internal_rel.h"
#include "sys/mi_sys_internal.h"
#include "rgn/mi_rgn_datatype_internal.h"
#include "rgn/mi_rgn_internal.h"
#include "venc/mi_venc_internal.h"
#include "../sys/hal_common/hal_cmdq_internal.h"
#include "mi_venc_datatype.h"
#include "mi_venc_impl.h"
#include "mi_venc_core.h"
#include "mi_venc_drvcfg.h"
#include "mi_venc_rgn.h"
#include "mi_venc_log.h"

#define MI_VENC_BOOT_TIME_MS() (mi_sys_get_boot_time_in_ns() / 1000000)

#define MI_VENC_RGN_APIS() ((mi_rgn_InternalApis_t *)mi_rgn_GetInternalApis())

#define MI_VENC_RGN_MEM_CMDQ_NUM 4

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
    MI_BOOL MVar1;
    MI_VENC_CORE_DevRes_t *pstDevRes;
    mi_rgn_InternalApis_t *pmVar2;
    MS_S32 (*p_Var3)(void *, MI_U8);
    u32 uVar4;
    MI_VENC_DRVCFG_HalDevCb_t *pMVar5;
    mi_rgn_ProcessCmdInfo_t stRgnCmd;

    pstDevRes = MI_VENC_CORE_GetDevResHandle(VeDev);
    pMVar5 = pstDevRes->pstHalDevCb;
    if (pstDevRes != NULL)
        CamOsTsemDown(&pstDevRes->semLock);
    if ((pstDevRes->hHalDev != (MHAL_VENC_DEV_HANDLE)0x0) && (p_Var3 = pMVar5->ForcePower, p_Var3 != NULL))
        (*p_Var3)(pstDevRes->hHalDev,1);
    uVar4 = 0;
    while (uVar4 < pstDevRes->u32MaxChnNum)
    {
        CamOsMemset(&stRgnCmd,0,0x48);
        stRgnCmd.stChnPort.s32PortId = 0;
        stRgnCmd.stChnPort.eModId = E_MI_MODULE_ID_VENC;
        stRgnCmd.stChnPort.bInputPort = 0;
        stRgnCmd.stChnPort.s32DevId = VeDev;
        stRgnCmd.stChnPort.s32ChnId = uVar4;
        MVar1 = MI_VENC_CORE_IsJpegDevice(pstDevRes->u32DevId);
        if (MVar1 == 0)
        {
            stRgnCmd.stChnPortAttr.enType = E_MI_RGN_SRC_TYPE_VENC;
        }
        else
            stRgnCmd.stChnPortAttr.enType = E_MI_RGN_SRC_TYPE_JPE;
        stRgnCmd.stChnPortAttr.s32ProcessSourceId = _MI_VENC_RGN_GetRgnSrcId(pstDevRes);
        pmVar2 = mi_rgn_GetInternalApis();
        (*pmVar2->fpPassDeinit)(&stRgnCmd,NULL);
        uVar4 = uVar4 + 1;
    }
    if ((pstDevRes->hHalDev != (MHAL_VENC_DEV_HANDLE)0x0) && (p_Var3 = pMVar5->ForcePower, p_Var3 != NULL))
        (*p_Var3)(pstDevRes->hHalDev,0);
    if (pstDevRes != NULL)
        CamOsTsemUp(&pstDevRes->semLock);
    return 0;
}

MI_S32 MI_VENC_RGN_Process(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MHAL_CMDQ_CmdqInterface_t *pstCmdq, mi_sys_ChnInputTaskInfo_t *pstInputTask, MI_BOOL bOutputEs)
{
    MI_BOOL MVar1;
    MI_VENC_CORE_DevRes_t *pstDevRes;
    MI_VENC_CORE_ChnRes_t *pstChnRes;
    mi_rgn_InternalApis_t *pmVar2;
    MI_S32 MVar3;
    MI_U32 MVar4;
    MI_U32 MVar5;
    MI_S32 MVar6;
    mi_rgn_PathContext_t stRgnPathCtx;
    mi_rgn_ProcessCmdInfo_t stRgnCmd;

    pstDevRes = MI_VENC_CORE_GetDevResHandle(VeDev);
    pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev,VeChn);
    CamOsMemset(&stRgnCmd,0,0x48);
    stRgnCmd.stChnPortAttr.bEnable = bOutputEs;
    MVar1 = MI_VENC_CORE_IsJpegDevice(pstDevRes->u32DevId);
    MVar4 = pstChnRes->stCtx.u32EncW;
    MVar5 = pstChnRes->stCtx.u32EncH;
    stRgnCmd.stChnPortAttr.bForceUpdate = MVar1 == 0;
    MVar1 = MI_VENC_CORE_IsJpegDevice(pstDevRes->u32DevId);
    if (MVar1 == 0)
    {
        stRgnCmd.stChnPortAttr.enType = E_MI_RGN_SRC_TYPE_VENC;
        stRgnCmd.stChnPortAttr.stScreenSize.u32Height = MVar5;
        stRgnCmd.stChnPortAttr.stScreenSize.u32Width = MVar4;
    }
    else
    {
        stRgnCmd.stChnPortAttr.enType = E_MI_RGN_SRC_TYPE_JPE;
        if (pstChnRes->stInputBufInfo.ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
        {
            stRgnCmd.stChnPortAttr.stScreenSize.u32Height = (MVar5 + 0xf) & 0xfffffff0;
            stRgnCmd.stChnPortAttr.stScreenSize.u32Width = (MVar4 + 0xf) & 0xfffffff0;
        }
        else
        {
            stRgnCmd.stChnPortAttr.stScreenSize.u32Height = (MVar5 + 7) & 0xfffffff8;
            stRgnCmd.stChnPortAttr.stScreenSize.u32Width = (MVar4 + 7) & 0xfffffff8;
        }
    }
    stRgnCmd.stChnPortAttr.stWindowPoint.u32X = 0;
    stRgnCmd.stChnPortAttr.stWindowPoint.u32Y = 0;
    stRgnCmd.stChnPortAttr.stWindowSize.u32Width = MVar4;
    stRgnCmd.stChnPortAttr.stWindowSize.u32Height = MVar5;
    stRgnCmd.stChnPortAttr.enGopEncMode = _MI_VENC_RGN_GetEncMode(pstChnRes);
    stRgnCmd.stChnPortAttr.s32ProcessSourceId = _MI_VENC_RGN_GetRgnSrcId(pstDevRes);
    stRgnCmd.stChnPort.eModId = E_MI_MODULE_ID_VENC;
    stRgnCmd.stChnPort.s32DevId = pstDevRes->u32DevId;
    stRgnCmd.stChnPort.s32ChnId = pstChnRes->u32ChnId;
    stRgnCmd.stChnPort.s32PortId = 0;
    CamOsMemset(&stRgnPathCtx,0,8);
    stRgnPathCtx.pTask = pstInputTask;
    pmVar2 = mi_rgn_GetInternalApis();
    MVar3 = (*pmVar2->fpProcess)(&stRgnCmd,pstCmdq,&stRgnPathCtx);
    MVar6 = 0;
    if (MVar3 != 0)
    {
        MVar6 = -1;
        DBG_ERR(205, "mi_rgn_Process failed.\n");
    }
    pmVar2 = mi_rgn_GetInternalApis();
    MVar1 = (*pmVar2->fpHasAnyRegion)(&stRgnCmd.stChnPort);
    if (MVar1 == 1)
        pstChnRes->bRgnAttached = 1;
    return MVar6;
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
            MI_VENC_INFO(0xef, "ms[%lld] dev%u u8RgnCmdqIdx: %u stRgnCmdq: %px\n", MI_VENC_BOOT_TIME_MS(), pstDevRes->u32DevId, u8RgnCmdqIdx, pstDevRes->stRgnCmdq[u8RgnCmdqIdx].pstCmdq);
            return &pstDevRes->stRgnCmdq[u8RgnCmdqIdx];
        }
    }
    DBG_ERR(247, "create mem cmdq more than max task num\n");
    return NULL;
}

MI_S32 MI_VENC_RGN_DestroyMemCmdq(MI_VENC_DEV VeDev)
{
    MI_VENC_CORE_DevRes_t *pMVar1;
    void *pvVar2;
    MI_VENC_CORE_DevRes_t *pMVar3;
    u32 uVar4;

    pMVar1 = MI_VENC_CORE_GetDevResHandle(VeDev);
    if (pMVar1 != NULL)
    {
        uVar4 = 0;
        pMVar3 = pMVar1;
        do
        {
            if (pMVar3->stRgnCmdq[0].pstCmdq != NULL)
            {
                MI_VENC_INFO(266, "ms[%lld] dev%u u8RgnCmdqIdx: %u stRgnCmdq: %px\n", mi_sys_get_boot_time_in_ns() / 1000000, pMVar1->u32DevId, uVar4, pMVar3->stRgnCmdq[0].pstCmdq);
                pvVar2 = HAL_CMDQ_GetInternalApis();
                ((HAL_CMDQ_internal_apis_t *)pvVar2)->mhal_cmdq_DestoryMemoryScriptCmdq(pMVar3->stRgnCmdq[0].pstCmdq);
                pMVar3->stRgnCmdq[0].pstCmdq = NULL;
                pMVar3->stRgnCmdq[0].bCmdqFree = 0;
            }
            uVar4 = uVar4 + 1;
            pMVar3 = (MI_VENC_CORE_DevRes_t *)&pMVar3->hMiDev;
        } while (uVar4 != 4);
    }
    return 0;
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
        DBG_ERR(0x15a, "dev%u RGN Suspend failed, return 0x%x\n", VeDev, s32Ret);
    return s32Ret;
}

MS_S32 MI_VENC_RGN_OnResume(MI_VENC_DEV VeDev)
{
    MI_S32                     s32Ret;
    MI_VENC_CORE_DevRes_t *    pstDevRes = MI_VENC_CORE_GetDevResHandle(VeDev);
    mi_rgn_ProcessSourceType_e enType = MI_VENC_CORE_IsJpegDevice(pstDevRes->u32DevId) ? E_MI_RGN_SRC_TYPE_JPE : E_MI_RGN_SRC_TYPE_VENC;

    s32Ret = MI_VENC_RGN_APIS()->fpResume(enType, _MI_VENC_RGN_GetRgnSrcId(pstDevRes));
    if (s32Ret != MI_SUCCESS)
        DBG_ERR(0x16c, "dev%u RGN Resume failed, return 0x%x\n", VeDev, s32Ret);
    return s32Ret;
}
