#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "../../mhal/include/common/mhal_common.h"
#include "../../mhal/include/common/mhal_cmdq.h"
#include "cam_os_wrapper.h"
#include "../../interface/include/internal/kernel/mi_print.h"
#include "../../interface/include/sys/mi_sys_internal_rel.h"
#include "../../interface/include/sys/mi_sys_internal.h"
#include "../../mhal/include/ispmid/mhal_vpe_isp.h"
#include "../../interface/include/ldc/mi_ldc_internal.h"
#include "mi_ldc_datatype.h"
#include "../../mhal/include/ldc/mhal_ldc.h"
#include "mi_ldc_impl_datatype.h"
#include "mi_ldc_pass.h"
#include "mi_ldc_genbin.h"
#include "mi_ldc_debug.h"
#include "mi_ldc_common.h"
#include "mi_ldc_drv.h"

#define LDC_MAX_CHN_NUM 16

static inline MI_LDC_RotationType_e mi_ldc_TransMhalIspRotTypeToMiLdc(MHalVpeIspRotationType_e eRotate)
{
    switch (eRotate)
    {
        case E_MHAL_ISP_ROTATION_90:
            return E_MI_LDC_ROTATION_90;
        case E_MHAL_ISP_ROTATION_180:
            return E_MI_LDC_ROTATION_180;
        case E_MHAL_ISP_ROTATION_270:
            return E_MI_LDC_ROTATION_270;
        case E_MHAL_ISP_MIRROR:
            return E_MI_LDC_MIRROR;
        case E_MHAL_ISP_FLIP:
            return E_MI_LDC_FLIP;
        case E_MHAL_ISP_ROTATION_90_MIRROR:
            return E_MI_LDC_ROTATION_90_MIRROR;
        case E_MHAL_ISP_ROTATION_270_MIRROR:
            return E_MI_LDC_ROTATION_270_MIRROR;
        default:
            return E_MI_LDC_ROTATION_OFF;
    }
}

MI_S32 mi_ldc_Reset(MI_U32 u32DevId)
{
    MI_U32                 u32ChnId;
    MI_LDC_IMPL_DevInfo_t *pstDevInfo = NULL;
    MI_LDC_IMPL_ChnInfo_t *pstChnInfo = NULL;

    if (MI_LDC_COMMON_GetLdcDevInfo(u32DevId, NULL, &pstDevInfo) != MI_SUCCESS)
    {
        LDC_IMPL_WARN(60, "Dev:%d has not been created.\n", u32DevId);
        return MI_SUCCESS;
    }

    for (u32ChnId = 0; u32ChnId < LDC_MAX_CHN_NUM; u32ChnId++)
    {
        if (MI_LDC_COMMON_GetLdcChnInfo(u32DevId, u32ChnId, &pstChnInfo) != MI_SUCCESS)
        {
            continue;
        }

        if (MI_LDC_COMMON_GetLdcAttachedChn(u32DevId, u32ChnId, NULL, NULL) == MI_ERR_LDC_FAIL)
        {
            continue;
        }

        LDC_IMPL_WARN(72, "ldc reset\n");
        MHAL_LDC_Reset(pstChnInfo->hLdcInst);
    }

    return MI_SUCCESS;
}

MI_S32 mi_ldc_Prepare(MI_U32 u32DevId, MI_U32 u32ChnId, MHAL_CMDQ_CmdqInterface_t *pstCmdq, mi_sys_ChnInputTaskInfo_t *pstChnInputTask, mi_sys_ChnOutputTaskInfo_t *pstChnOutputTask, MI_SYS_WindowRect_t *pstInputRect)
{
    MI_S32                 s32Ret = MI_SUCCESS;
    MI_U32                 u32PortId;
    MI_BOOL                bFoundPort      = FALSE;
    MI_LDC_IMPL_ChnInfo_t *pstChnInfo      = NULL;
    MI_SYS_ChnPort_t       stAttachChnPort = {0};
    MHAL_LDC_RESOLUTION_T  stInLimit       = {0};
    MI_LDC_IMPL_DevInfo_t *pstDevInfo;
    MI_LDC_GENBIN_Param_t *pstGenBinParam;
    MI_SYS_FrameData_t *   pstFrameData;

    if (pstChnInputTask == NULL || pstChnOutputTask == NULL)
    {
        return MI_SUCCESS;
    }

    for (u32PortId = 0; u32PortId < sizeof(pstChnOutputTask->pastOutputPortBufInfo) / sizeof(pstChnOutputTask->pastOutputPortBufInfo[0]); u32PortId++)
    {
        if (pstChnOutputTask->pastOutputPortBufInfo[u32PortId])
        {
            bFoundPort = TRUE;
            break;
        }
    }

    if (!bFoundPort)
    {
        return MI_SUCCESS;
    }

    stAttachChnPort.eModId    = E_MI_MODULE_ID_ISP;
    stAttachChnPort.u32DevId  = u32DevId;
    stAttachChnPort.u32ChnId  = u32ChnId;
    stAttachChnPort.u32PortId = u32PortId;
    if (MI_LDC_COMMON_GetLdcAttachedChn(u32DevId, 0, &stAttachChnPort, &pstChnInfo) != MI_SUCCESS)
    {
        return MI_SUCCESS;
    }

    pstDevInfo = (MI_LDC_IMPL_DevInfo_t *)pstChnInfo->private_data;
    s32Ret     = MHAL_LDC_GetDevCapability(pstDevInfo->hLdcHandle, 0, (MHAL_LDC_DEV_CAPABILITY_U *)&stInLimit);
    if (s32Ret != MI_SUCCESS)
    {
        LDC_IMPL_ERR(134, "dev:%d chn:%d MHAL_LDC_GetDevCapability err:%d.\n", u32DevId, u32ChnId, s32Ret);
        return MI_ERR_LDC_FAIL;
    }

    if (pstInputRect->u16Width < stInLimit.u32Min_w || pstInputRect->u16Width > stInLimit.u32Max_w || pstInputRect->u16Height < stInLimit.u32Min_h || pstInputRect->u16Height > stInLimit.u32Max_h)
    {
        LDC_IMPL_ERR(143, "dev:%d chn:%d no satisfy limit, cur(w%d h%d) limit(w:%d-%d h:%d-%d).\n", u32DevId, u32ChnId, pstInputRect->u16Width, pstInputRect->u16Height, stInLimit.u32Min_w, stInLimit.u32Max_w, stInLimit.u32Min_h, stInLimit.u32Max_h);
        return MI_ERR_LDC_FAIL;
    }

    if (pstInputRect == NULL || pstChnInputTask->pastInputPortBufInfo[0] == NULL)
    {
        return MI_SUCCESS;
    }

    pstFrameData   = &pstChnInputTask->pastInputPortBufInfo[0]->stFrameData;
    pstGenBinParam = CamOsMemCalloc(1, sizeof(MI_LDC_GENBIN_Param_t));
    if (pstGenBinParam == NULL)
    {
        LDC_IMPL_ERR(157, "faild to CamOsMemAlloc pstGenBinParam\n");
        return MI_ERR_LDC_NOMEM;
    }

    pstGenBinParam->u16InImg_W           = pstFrameData->u16Width;
    pstGenBinParam->u16InImg_H           = pstFrameData->u16Height;
    pstGenBinParam->stCropRect.u16X      = pstInputRect->u16X;
    pstGenBinParam->stCropRect.u16Y      = pstInputRect->u16Y;
    pstGenBinParam->stCropRect.u16Width  = pstInputRect->u16Width;
    pstGenBinParam->stCropRect.u16Height = pstInputRect->u16Height;

    if (!MI_LDC_GENBIN_CheckDynamicParam(pstChnInfo, pstGenBinParam))
    {
        LDC_IMPL_ERR(170, "check dynamic param failed\n");
        s32Ret = MI_ERR_LDC_FAIL;
    }

    CamOsMemRelease(pstGenBinParam);
    return s32Ret;
}

mi_sys_TaskStatus_e mi_ldc_Process(MI_U32 u32DevId, MI_U32 u32ChnId, MHAL_CMDQ_CmdqInterface_t *pstCmdq, mi_sys_ChnInputTaskInfo_t *pstChnInputTask, mi_sys_ChnOutputTaskInfo_t *pstChnOutputTask, mi_ldc_ChnParam_t *pstChnParam)
{
    MI_U32                  u32PortId;
    MI_LDC_IMPL_ModParam_t *pstModParam;
    MI_BOOL                 bFoundPort      = FALSE;
    MI_LDC_IMPL_DevInfo_t * pstDevInfo      = NULL;
    MI_LDC_IMPL_ChnInfo_t * pstChnInfo      = NULL;
    MI_SYS_ChnPort_t        stAttachChnPort = {0};
    MI_LDC_PASS_ChnParam_t  stPassChnParam  = {0};
    MI_U8                   u8FenceIdx;

    pstModParam = MI_LDC_COMMON_GetLdcModParam();
    if (pstChnInputTask == NULL || pstChnOutputTask == NULL || pstModParam == NULL)
    {
        return E_MI_SYS_TASK_DONE;
    }

    for (u32PortId = 0; u32PortId < sizeof(pstChnOutputTask->pastOutputPortBufInfo) / sizeof(pstChnOutputTask->pastOutputPortBufInfo[0]); u32PortId++)
    {
        if (pstChnOutputTask->pastOutputPortBufInfo[u32PortId])
        {
            bFoundPort = TRUE;
            break;
        }
    }

    if (!bFoundPort)
    {
        return E_MI_SYS_TASK_DONE;
    }

    stAttachChnPort.eModId    = E_MI_MODULE_ID_ISP;
    stAttachChnPort.u32DevId  = u32DevId;
    stAttachChnPort.u32ChnId  = u32ChnId;
    stAttachChnPort.u32PortId = u32PortId;
    if (MI_LDC_COMMON_GetLdcAttachedChn(u32DevId, 0, &stAttachChnPort, &pstChnInfo) != MI_SUCCESS)
    {
        if (MI_LDC_COMMON_GetLdcDevInfo(u32DevId, NULL, &pstDevInfo) == MI_SUCCESS)
        {
            MHAL_LDC_Disable(pstDevInfo->hLdcHandle, pstCmdq);
        }
        return E_MI_SYS_TASK_DONE;
    }

    LDC_CHN_WLOCK(246, pstChnInfo);

    if (pstModParam->bByPassMode[0])
    {
        LDC_IMPL_WARN(249, "task bypass\n");
        pstChnInfo->bBypassChn = TRUE;
        goto EXIT;
    }

    if (pstChnInfo->eStatus != E_MI_LDC_CHANNEL_STATUS_START)
    {
        goto EXIT;
    }

    pstDevInfo = (MI_LDC_IMPL_DevInfo_t *)pstChnInfo->private_data;

    if (pstChnInputTask->pastInputPortBufInfo[0]->eBufType == E_MI_SYS_BUFDATA_MULTIPLANE)
    {
        LDC_IMPL_ERR(264, "dev:%d chn:%d no support multiplane.\n", u32DevId, u32ChnId);
        goto EXIT;
    }

    pstDevInfo->pstLdcCmdQInf      = pstCmdq;
    pstChnInfo->u32CurFrameDoneCnt = pstDevInfo->u32FrameDoneCnt;

    stPassChnParam.eMapMode    = E_MI_LDC_MAP_TYPE_MAPX;
    stPassChnParam.eRotType    = mi_ldc_TransMhalIspRotTypeToMiLdc(pstChnParam->eRotType);
    stPassChnParam.stInputRect = pstChnParam->stInputRect;

    for (u8FenceIdx = 0; u8FenceIdx < sizeof(pstChnInfo->as32TaskFence) / sizeof(pstChnInfo->as32TaskFence[0]); u8FenceIdx++)
    {
        if (pstChnInfo->as32TaskFence[u8FenceIdx] == -1)
        {
            break;
        }
    }

    if (u8FenceIdx >= sizeof(pstChnInfo->as32TaskFence) / sizeof(pstChnInfo->as32TaskFence[0]))
    {
        LDC_IMPL_WARN(293, "Max enque input over record limit:%d\n\n", u8FenceIdx);
        pstChnInfo->bBypassChn = TRUE;
        goto EXIT;
    }

    if (MI_LDC_PASS_Process(pstDevInfo, pstChnInputTask, pstChnOutputTask, &stPassChnParam) != MI_SUCCESS)
    {
        LDC_IMPL_ERR(277, "ldc process error, bypass ldc dev%d chn%d.\n\n", pstDevInfo->u32DevId, pstChnInfo->u32ChnId);
        pstChnInfo->bBypassChn = TRUE;
        goto EXIT;
    }

    pstChnInfo->as32TaskFence[u8FenceIdx] = pstChnInputTask->u16TaskFence;
    CamOsAtomicIncReturn(&pstChnInfo->stAtomTask);
    pstChnInfo->bBypassChn = FALSE;

EXIT:
    LDC_CHN_WUNLOCK(301, pstChnInfo);
    return E_MI_SYS_TASK_DONE;
}

MI_S32 mi_ldc_Barrier(MI_U32 u32DevId, MI_U32 u32ChnId, MHAL_CMDQ_CmdqInterface_t *pstCmdq, mi_sys_ChnInputTaskInfo_t *pstChnInputTask, mi_sys_ChnOutputTaskInfo_t *pstChnOutputTask)
{
    MI_LDC_IMPL_DevInfo_t *pstDevInfo;
    MI_LDC_IMPL_ChnInfo_t *pstChnInfo      = NULL;
    MI_SYS_ChnPort_t       stAttachChnPort = {0};
    MI_BOOL                bFoundPort      = FALSE;
    MI_U32                 u32PortId;
    MI_U8                  u8FenceIdx;

    if (pstChnInputTask == NULL || pstChnOutputTask == NULL)
    {
        LDC_IMPL_ERR(318, "dev:%d cannot get input/outputbuf, done it directly.\n", u32DevId);
        return 1;
    }

    for (u32PortId = 0; u32PortId < sizeof(pstChnOutputTask->pastOutputPortBufInfo) / sizeof(pstChnOutputTask->pastOutputPortBufInfo[0]); u32PortId++)
    {
        if (pstChnOutputTask->pastOutputPortBufInfo[u32PortId])
        {
            bFoundPort = TRUE;
            break;
        }
    }

    if (!bFoundPort)
    {
        return MI_SUCCESS;
    }

    stAttachChnPort.eModId    = E_MI_MODULE_ID_ISP;
    stAttachChnPort.u32DevId  = u32DevId;
    stAttachChnPort.u32ChnId  = u32ChnId;
    stAttachChnPort.u32PortId = u32PortId;
    if (MI_LDC_COMMON_GetLdcAttachedChn(u32DevId, 0, &stAttachChnPort, &pstChnInfo) != MI_SUCCESS)
    {
        return MI_SUCCESS;
    }

    for (u8FenceIdx = 0; u8FenceIdx < sizeof(pstChnInfo->as32TaskFence) / sizeof(pstChnInfo->as32TaskFence[0]); u8FenceIdx++)
    {
        if (pstChnInfo->as32TaskFence[u8FenceIdx] == pstChnInputTask->u16TaskFence)
        {
            break;
        }
    }

    if (u8FenceIdx >= sizeof(pstChnInfo->as32TaskFence) / sizeof(pstChnInfo->as32TaskFence[0]))
    {
        return MI_SUCCESS;
    }

    pstDevInfo = (MI_LDC_IMPL_DevInfo_t *)pstChnInfo->private_data;
    if (pstCmdq)
    {
        pstCmdq->MHAL_CMDQ_CmdqAddWaitEventCmd(pstCmdq, E_MHAL_CMDQEVE_LDC_FEYE_TRIG0);
        MHAL_LDC_ClearIrq(pstDevInfo->hLdcHandle, pstCmdq);
    }
    MHAL_LDC_Disable(pstDevInfo->hLdcHandle, pstCmdq);

    return MI_SUCCESS;
}

mi_sys_TaskStatus_e mi_ldc_CheckStatus(MI_U32 u32DevId, MI_U32 u32ChnId, MHAL_CMDQ_CmdqInterface_t *pstCmdq)
{
    MI_LDC_IMPL_DevInfo_t *pstDevInfo;
    MI_LDC_IMPL_ChnInfo_t *pstChnInfo      = NULL;
    MI_SYS_ChnPort_t       stAttachChnPort = {0};
    mi_sys_TaskStatus_e    eStatus;

    if (pstCmdq)
    {
        return E_MI_SYS_TASK_DONE;
    }

    stAttachChnPort.eModId   = E_MI_MODULE_ID_ISP;
    stAttachChnPort.u32DevId = u32DevId;
    stAttachChnPort.u32ChnId = u32ChnId;
    if (MI_LDC_COMMON_GetLdcAttachedChn(u32DevId, 0, &stAttachChnPort, &pstChnInfo) != MI_SUCCESS)
    {
        return E_MI_SYS_TASK_DONE;
    }

    pstDevInfo = (MI_LDC_IMPL_DevInfo_t *)pstChnInfo->private_data;

    LDC_CHN_RLOCK(400, pstChnInfo);
    eStatus = (pstChnInfo->u32CurFrameDoneCnt != pstDevInfo->u32FrameDoneCnt) ? E_MI_SYS_TASK_DONE : E_MI_SYS_TASK_RUNING;
    LDC_CHN_RUNLOCK(405, pstChnInfo);

    return eStatus;
}

MI_S32 mi_ldc_NotifyFrameDone(MI_U32 u32DevId, MI_U32 u32ChnId, mi_sys_ChnOutputTaskInfo_t *pstChnOutputTask)
{
    MI_U32                 u32PortId;
    MI_BOOL                bFoundPort = FALSE;
    MI_LDC_IMPL_ChnInfo_t *pstChnInfo = NULL;
    MI_SYS_ChnPort_t       stAttachChnPort;
    MI_U8                  u8FenceIdx;

    for (u32PortId = 0; u32PortId < sizeof(pstChnOutputTask->pastOutputPortBufInfo) / sizeof(pstChnOutputTask->pastOutputPortBufInfo[0]); u32PortId++)
    {
        if (pstChnOutputTask->pastOutputPortBufInfo[u32PortId])
        {
            bFoundPort = TRUE;
            break;
        }
    }

    if (!bFoundPort)
    {
        return MI_SUCCESS;
    }

    stAttachChnPort.eModId    = E_MI_MODULE_ID_ISP;
    stAttachChnPort.u32DevId  = u32DevId;
    stAttachChnPort.u32ChnId  = u32ChnId;
    stAttachChnPort.u32PortId = u32PortId;
    if (MI_LDC_COMMON_GetLdcAttachedChn(u32DevId, 0, &stAttachChnPort, &pstChnInfo) != MI_SUCCESS)
    {
        return MI_SUCCESS;
    }

    for (u8FenceIdx = 0; u8FenceIdx < sizeof(pstChnInfo->as32TaskFence) / sizeof(pstChnInfo->as32TaskFence[0]); u8FenceIdx++)
    {
        if (pstChnInfo->as32TaskFence[u8FenceIdx] == pstChnOutputTask->u16TaskFence)
        {
            break;
        }
    }

    if (u8FenceIdx >= sizeof(pstChnInfo->as32TaskFence) / sizeof(pstChnInfo->as32TaskFence[0]))
    {
        return MI_SUCCESS;
    }

    pstChnInfo->as32TaskFence[u8FenceIdx] = -1;

    LDC_CHN_WLOCK(460, pstChnInfo);

    MI_LDC_DRV_UpdateViewResScore(pstChnInfo, pstChnOutputTask->pastOutputPortBufInfo[u32PortId]->u64Pts);

    if (CamOsAtomicRead(&pstChnInfo->stAtomTask) == 0)
    {
        LDC_CHN_WUNLOCK(465, pstChnInfo);
        return MI_SUCCESS;
    }

    CamOsAtomicDecReturn(&pstChnInfo->stAtomTask);
    LDC_CHN_WUNLOCK(470, pstChnInfo);

    return MI_SUCCESS;
}
