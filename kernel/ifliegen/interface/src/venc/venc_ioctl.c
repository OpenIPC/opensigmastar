#include "cam_os_wrapper.h"
#include "cam_os_util_list.h"
#include "cam_os_util_string.h"
#include "cam_proc_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_common_internal.h"
#include "mi_device.h"
#include "mi_print.h"
#include "mi_common_process.h"
#include "mhal_cmdq.h"
#include "mi_sys_datatype.h"
#include "mi_venc_datatype.h"
#include "mi_sys_internal_rel.h"
#include "mi_sys_internal.h"
#include "mi_sys_proc_fs_internal.h"
#include "venc_ioctl.h"
#include "mi_venc_impl.h"
#include "mi_venc_core.h"
#include "venc_macros.h"

#define MI_VENC_RES_KEY(func, val) (((MI_U64)(val) << 32) | (func))

void   AddUTIoctlTable(void);
MI_S32 MI_COMMON_PROCESS_CheckResourceExist(MI_ModuleId_e eModId, MI_U64 u64Key, MI_S32 s32Pid);
MI_S32 MI_COMMON_PROCESS_AddResource(MI_COMMON_PROCESS_ResourceInfo_t *pstResourceInfo);
MI_S32 MI_COMMON_PROCESS_DelResource(MI_COMMON_PROCESS_ResourceInfo_t *pstResourceInfo);
MI_S32 MI_COMMON_PROCESS_ExitFull(MI_ModuleId_e eModId, MI_S32 s32Pid, MI_S32 (*mi_common_FreeResourceEarly)(MI_COMMON_PROCESS_ResourceInfo_t *), MI_S32 (*mi_common_FreeResource)(MI_COMMON_PROCESS_ResourceInfo_t *));

CamOsRwsem_t mi_vencApiCallRwsem;

static void _MI_VENC_IOCTL_AutoLockVenc(MI_DEVICE_Context_t *env)
{
    AUTO_LOCK(env, mi_vencApiCallRwsem);
}

static MI_S32 _MI_VENC_IOCTL_CreateChn(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_CreateChn_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;
    MI_S32 s32Ret;

    _MI_VENC_IOCTL_AutoLockVenc(env);
    s32Ret = MI_COMMON_PROCESS_CheckResourceExist(E_MI_MODULE_ID_VENC, MI_VENC_RES_KEY(E_MI_COMMON_RESOURCE_KEY_CHN, (VeDev << 8) | VeChn), env->pstClient->pid);
    if (s32Ret == E_MI_ERR_UNEXIST)
    {
        s32Ret = MI_VENC_IMPL_CreateChn(VeDev, VeChn, &pstParam->stAttr);
        if (s32Ret == MI_SUCCESS || s32Ret == MI_ERR_VENC_EXIST)
        {
            MI_COMMON_PROCESS_ResourceInfo_t stResInfo = {0};

            stResInfo.eModuleId     = E_MI_MODULE_ID_VENC;
            stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_2;
            stResInfo.s32Pid        = env->pstClient->pid;
            stResInfo.u64Key        = MI_VENC_RES_KEY(E_MI_COMMON_RESOURCE_KEY_CHN, (VeDev << 8) | VeChn);
            stResInfo.pPrivateData  = NULL;
            stResInfo.u32DataSize   = 0;
            MI_COMMON_PROCESS_AddResource(&stResInfo);
        }
    }
    else if (s32Ret == 0xff04)
    {
        s32Ret = MI_SUCCESS;
    }
    else
    {
        DBG_ERR(111, "MI VENC device %d channel %d has been created.\n", VeDev, VeChn);
    }
    return s32Ret;
}

static MI_S32 _MI_VENC_IOCTL_DupChn(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_CreateChn_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;
    MI_S32 s32Ret;

    AUTO_LOCK(env, mi_vencApiCallRwsem);
    s32Ret = MI_COMMON_PROCESS_CheckResourceExist(E_MI_MODULE_ID_VENC, MI_VENC_RES_KEY(E_MI_COMMON_RESOURCE_KEY_CHN, (VeDev << 8) | VeChn), env->pstClient->pid);
    if (s32Ret == E_MI_ERR_UNEXIST)
    {
        s32Ret = MI_VENC_IMPL_DupChn(VeDev, VeChn);
        if (s32Ret == MI_SUCCESS)
        {
            MI_COMMON_PROCESS_ResourceInfo_t stResInfo = {0};

            stResInfo.eModuleId     = E_MI_MODULE_ID_VENC;
            stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_2;
            stResInfo.s32Pid        = env->pstClient->pid;
            stResInfo.u64Key        = MI_VENC_RES_KEY(E_MI_COMMON_RESOURCE_KEY_CHN, (VeDev << 8) | VeChn);
            stResInfo.pPrivateData  = NULL;
            stResInfo.u32DataSize   = 0;
            MI_COMMON_PROCESS_AddResource(&stResInfo);
        }
    }
    else if (s32Ret == 0xff04)
    {
        s32Ret = MI_SUCCESS;
    }
    else
    {
        DBG_ERR(157, "MI VENC device %d channel %d has been created by this user process.\n", VeDev, VeChn);
    }
    return s32Ret;
}

static MI_S32 _MI_VENC_IOCTL_DestroyChn(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_DestoryChn_t *pstParam = ptr;
    MI_VENC_DEV VeDev;
    MI_VENC_CHN VeChn;
    MI_COMMON_PROCESS_ResourceInfo_t stResInfo = {0};
    MI_S32 s32Ret;

    VeDev = pstParam->VeDev;
    VeChn = pstParam->VeChn;
    _MI_VENC_IOCTL_AutoLockVenc(env);
    stResInfo.eModuleId     = E_MI_MODULE_ID_VENC;
    stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_2;
    stResInfo.s32Pid        = env->pstClient->pid;
    stResInfo.u64Key        = MI_VENC_RES_KEY(E_MI_COMMON_RESOURCE_KEY_CHN, (VeDev << 8) | VeChn);
    stResInfo.pPrivateData  = NULL;
    stResInfo.u32DataSize   = 0;
    s32Ret = MI_COMMON_PROCESS_DelResource(&stResInfo);
    if (s32Ret != MI_SUCCESS)
        return MI_ERR_VENC_UNEXIST;
    s32Ret = MI_VENC_IMPL_DestroyChn(VeDev, VeChn);
    if (s32Ret != MI_SUCCESS && s32Ret != MI_ERR_VENC_EXIST)
        MI_COMMON_PROCESS_AddResource(&stResInfo);
    return s32Ret;
}

static MI_S32 _MI_VENC_IOCTL_ResetChn(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_ResetChn_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;

    _MI_VENC_IOCTL_AutoLockVenc(env);
    return MI_VENC_IMPL_ResetChn(VeDev, VeChn);
}

static MI_S32 _MI_VENC_IOCTL_SetOutputPortParam(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_IOCTL_OutputPortParam_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->stDevChnPortId.VeDev;
    MI_VENC_CHN VeChn = pstParam->stDevChnPortId.VeChn;

    _MI_VENC_IOCTL_AutoLockVenc(env);
    return MI_VENC_IMPL_SetParams(VeDev, VeChn, E_MI_VENC_SET_OUTPUT_PORT_PARAM, &pstParam->stOutPortParam);
}

static MI_S32 _MI_VENC_IOCTL_GetOutputPortParam(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_IOCTL_OutputPortParam_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->stDevChnPortId.VeDev;
    MI_VENC_CHN VeChn = pstParam->stDevChnPortId.VeChn;

    _MI_VENC_IOCTL_AutoLockVenc(env);
    return MI_VENC_IMPL_GetParams(VeDev, VeChn, E_MI_VENC_GET_OUTPUT_PORT_PARAM, &pstParam->stOutPortParam);
}

static MI_S32 _MI_VENC_IOCTL_EnableOutputPort(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_IOCTL_DevChnPortId_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;

    _MI_VENC_IOCTL_AutoLockVenc(env);
    return MI_VENC_IMPL_SetParams(VeDev, VeChn, E_MI_VENC_ENABLE_OUTPUT_PORT, &pstParam->PortId);
}

static MI_S32 _MI_VENC_IOCTL_DisableOutputPort(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_IOCTL_DevChnPortId_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;

    _MI_VENC_IOCTL_AutoLockVenc(env);
    return MI_VENC_IMPL_SetParams(VeDev, VeChn, E_MI_VENC_DISABLE_OUTPUT_PORT, &pstParam->PortId);
}

static MI_S32 _MI_VENC_IOCTL_StartRecvPic(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_StartRecvPic_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;
    MI_VENC_CORE_ChnRes_t *pstChnRes;
    MI_S32 s32Ret;

    _MI_VENC_IOCTL_AutoLockVenc(env);
    s32Ret = MI_VENC_IMPL_StartRecvPic(VeDev, VeChn);
    if (s32Ret == MI_SUCCESS)
    {
        pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);
        if (pstChnRes != NULL)
            pstChnRes->s32Pid[0] = env->pstClient->pid;
    }
    return s32Ret;
}

static MI_S32 _MI_VENC_IOCTL_StartRecvPicEx(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_StartRecvPicEx_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;

    _MI_VENC_IOCTL_AutoLockVenc(env);
    return MI_VENC_IMPL_StartRecvPicEx(VeDev, VeChn, &pstParam->stRecvParam);
}

static MI_S32 _MI_VENC_IOCTL_StopRecvPic(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_StopRecvPic_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;
    MI_VENC_CORE_ChnRes_t *pstChnRes;
    MI_S32 s32Ret;

    _MI_VENC_IOCTL_AutoLockVenc(env);
    s32Ret = MI_VENC_IMPL_StopRecvPic(VeDev, VeChn, &pstParam->u32BuffState);
    if (s32Ret == MI_SUCCESS)
    {
        pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);
        if (pstChnRes != NULL)
            pstChnRes->s32Pid[0] = 0;
    }
    return s32Ret;
}

static MI_S32 _MI_VENC_IOCTL_Query(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_Query_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;

    _MI_VENC_IOCTL_AutoLockVenc(env);
    return MI_VENC_IMPL_Query(VeDev, VeChn, &pstParam->stStat);
}

static MI_S32 _MI_VENC_IOCTL_SetChnAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_SetChnAttr_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;

    _MI_VENC_IOCTL_AutoLockVenc(env);
    return MI_VENC_IMPL_SetChnAttr(VeDev, VeChn, &pstParam->stAttr);
}

static MI_S32 _MI_VENC_IOCTL_GetChnAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_GetChnAttr_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;

    _MI_VENC_IOCTL_AutoLockVenc(env);
    return MI_VENC_IMPL_GetParams(VeDev, VeChn, E_MI_VENC_BASE_CHN_ATTR, &pstParam->stAttr);
}

static MI_S32 _MI_VENC_IOCTL_GetStream(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_GetStream_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;
    MI_S32 s32MilliSec = pstParam->s32MilliSec;
    MI_VENC_CORE_ChnRes_t *pstChnRes;
    MI_S32 s32Ret;

    _MI_VENC_IOCTL_AutoLockVenc(env);
    s32Ret = MI_VENC_IMPL_GetStream(VeDev, VeChn, &pstParam->stStream, s32MilliSec);
    if (s32Ret == MI_SUCCESS)
    {
        pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);
        if (pstChnRes != NULL)
        {
            pstChnRes->s32Pid[1] = env->pstClient->pid;
            pstChnRes->u8PidGetStreamCnt++;
        }
    }
    return s32Ret;
}

static MI_S32 _MI_VENC_IOCTL_ReleaseStream(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_ReleaseStream_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;
    MI_VENC_CORE_ChnRes_t *pstChnRes;
    MI_S32 s32Ret;

    _MI_VENC_IOCTL_AutoLockVenc(env);
    s32Ret = MI_VENC_IMPL_ReleaseStream(VeDev, VeChn, &pstParam->stStream);
    if (s32Ret == MI_SUCCESS)
    {
        pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);
        if (pstChnRes != NULL)
        {
            if (pstChnRes->u8PidGetStreamCnt)
                pstChnRes->u8PidGetStreamCnt--;
            if (pstChnRes->u8PidGetStreamCnt == 0)
                pstChnRes->s32Pid[1] = 0;
        }
    }
    return s32Ret;
}

static MI_S32 _MI_VENC_IOCTL_InsertUserData(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_InsertUserData_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;
    MI_VENC_IMPL_UserData_t stUserData;

    stUserData.pu8Data = pstParam->u8Data;
    stUserData.u32Len  = pstParam->u32Len;
    _MI_VENC_IOCTL_AutoLockVenc(env);
    return MI_VENC_IMPL_SetParams(VeDev, VeChn, E_MI_VENC_BASE_USER_DATA, &stUserData);
}

static MI_S32 _MI_VENC_IOCTL_SetMaxStreamCnt(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_SetMaxStreamCnt_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;
    MI_U32 u32MaxStrmCnt = pstParam->u32MaxStrmCnt;

    _MI_VENC_IOCTL_AutoLockVenc(env);
    return MI_VENC_IMPL_SetParams(VeDev, VeChn, E_MI_VENC_BASE_MAX_STREAM_CNT, &u32MaxStrmCnt);
}

static MI_S32 _MI_VENC_IOCTL_GetMaxStreamCnt(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_GetMaxStreamCnt_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;

    _MI_VENC_IOCTL_AutoLockVenc(env);
    return MI_VENC_IMPL_GetParams(VeDev, VeChn, E_MI_VENC_BASE_MAX_STREAM_CNT, &pstParam->u32MaxStrmCnt);
}

static MI_S32 _MI_VENC_IOCTL_RequestIdr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_RequestIdr_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;
    MI_BOOL bInstant = pstParam->bInstant;

    _MI_VENC_IOCTL_AutoLockVenc(env);
    return MI_VENC_IMPL_SetParams(VeDev, VeChn, E_MI_VENC_REQUEST_IDR, &bInstant);
}

static MI_S32 _MI_VENC_IOCTL_SetRoiCfg(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_SetRoiCfg_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;

    _MI_VENC_IOCTL_AutoLockVenc(env);
    return MI_VENC_IMPL_SetParams(VeDev, VeChn, E_MI_VENC_ROI_AREA, &pstParam->stVencRoiCfg);
}

static MI_S32 _MI_VENC_IOCTL_GetRoiCfg(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_GetRoiCfg_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;
    MI_U32 u32Index = pstParam->u32Index;
    MI_VENC_RoiCfg_t *pstVencRoiCfg = &pstParam->stVencRoiCfg;

    pstVencRoiCfg->u32Index = u32Index;
    _MI_VENC_IOCTL_AutoLockVenc(env);
    return MI_VENC_IMPL_GetParams(VeDev, VeChn, E_MI_VENC_ROI_AREA, pstVencRoiCfg);
}

static MI_S32 _MI_VENC_IOCTL_SetJpeRoiCfg(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_SetJpeRoiCfg_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;

    _MI_VENC_IOCTL_AutoLockVenc(env);
    return MI_VENC_IMPL_SetParams(VeDev, VeChn, E_MI_VENC_JPE_ROI_AREA, &pstParam->stVencRoiCfg);
}

static MI_S32 _MI_VENC_IOCTL_GetJpeRoiCfg(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_GetJpeRoiCfg_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;
    MI_VENC_JpegRoiCfg_t *pstVencRoiCfg = &pstParam->stVencRoiCfg;

    _MI_VENC_IOCTL_AutoLockVenc(env);
    pstVencRoiCfg->u32Index = pstParam->u32Index;
    return MI_VENC_IMPL_GetParams(VeDev, VeChn, E_MI_VENC_JPE_ROI_AREA, pstVencRoiCfg);
}

static MI_S32 _MI_VENC_IOCTL_SetRoiBgFrameRate(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_SetRoiBgFrameRate_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;

    _MI_VENC_IOCTL_AutoLockVenc(env);
    return MI_VENC_IMPL_SetParams(VeDev, VeChn, E_MI_VENC_ROI_BG_FPS, &pstParam->pstRoiBgFrmRate);
}

static MI_S32 _MI_VENC_IOCTL_GetRoiBgFrameRate(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_GetRoiBgFrameRate_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;

    _MI_VENC_IOCTL_AutoLockVenc(env);
    return MI_VENC_IMPL_GetParams(VeDev, VeChn, E_MI_VENC_ROI_BG_FPS, &pstParam->stRoiBgFrmRate);
}

static MI_S32 _MI_VENC_IOCTL_SetH264SliceSplit(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_SetH264SliceSplit_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;

    _MI_VENC_IOCTL_AutoLockVenc(env);
    return MI_VENC_IMPL_SetParams(VeDev, VeChn, E_MI_VENC_264_I_SPLIT_CTL, &pstParam->stSliceSplit);
}

static MI_S32 _MI_VENC_IOCTL_GetH264SliceSplit(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_GetH264SliceSplit_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;

    _MI_VENC_IOCTL_AutoLockVenc(env);
    return MI_VENC_IMPL_GetParams(VeDev, VeChn, E_MI_VENC_264_I_SPLIT_CTL, &pstParam->stSliceSplit);
}

static MI_S32 _MI_VENC_IOCTL_SetH264Trans(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_SetH264Trans_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;

    _MI_VENC_IOCTL_AutoLockVenc(env);
    return MI_VENC_IMPL_SetParams(VeDev, VeChn, E_MI_VENC_264_TRANS, &pstParam->stH264Trans);
}

static MI_S32 _MI_VENC_IOCTL_GetH264Trans(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_GetH264Trans_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;

    _MI_VENC_IOCTL_AutoLockVenc(env);
    return MI_VENC_IMPL_GetParams(VeDev, VeChn, E_MI_VENC_264_TRANS, &pstParam->stH264Trans);
}

static MI_S32 _MI_VENC_IOCTL_SetH264Dblk(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_SetH264Dblk_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;

    _MI_VENC_IOCTL_AutoLockVenc(env);
    return MI_VENC_IMPL_SetParams(VeDev, VeChn, E_MI_VENC_264_DBLK, &pstParam->stH264Dblk);
}

static MI_S32 _MI_VENC_IOCTL_GetH264Dblk(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_GetH264Dblk_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;

    _MI_VENC_IOCTL_AutoLockVenc(env);
    return MI_VENC_IMPL_GetParams(VeDev, VeChn, E_MI_VENC_264_DBLK, &pstParam->stH264Dblk);
}

static MI_S32 _MI_VENC_IOCTL_SetH264Vui(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_SetH264Vui_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;

    _MI_VENC_IOCTL_AutoLockVenc(env);
    return MI_VENC_IMPL_SetParams(VeDev, VeChn, E_MI_VENC_264_VUI, &pstParam->stH264Vui);
}

static MI_S32 _MI_VENC_IOCTL_GetH264Vui(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_GetH264Vui_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;

    _MI_VENC_IOCTL_AutoLockVenc(env);
    return MI_VENC_IMPL_GetParams(VeDev, VeChn, E_MI_VENC_264_VUI, &pstParam->stH264Vui);
}

static MI_S32 _MI_VENC_IOCTL_SetH265SliceSplit(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_SetH265SliceSplit_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;

    _MI_VENC_IOCTL_AutoLockVenc(env);
    return MI_VENC_IMPL_SetParams(VeDev, VeChn, E_MI_VENC_265_I_SPLIT_CTL, &pstParam->stSliceSplit);
}

static MI_S32 _MI_VENC_IOCTL_GetH265SliceSplit(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_GetH265SliceSplit_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;

    _MI_VENC_IOCTL_AutoLockVenc(env);
    return MI_VENC_IMPL_GetParams(VeDev, VeChn, E_MI_VENC_265_I_SPLIT_CTL, &pstParam->stSliceSplit);
}

static MI_S32 _MI_VENC_IOCTL_SetH265Trans(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_SetH265Trans_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;

    _MI_VENC_IOCTL_AutoLockVenc(env);
    return MI_VENC_IMPL_SetParams(VeDev, VeChn, E_MI_VENC_265_TRANS, &pstParam->stH265Trans);
}

static MI_S32 _MI_VENC_IOCTL_GetH265Trans(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_GetH265Trans_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;

    _MI_VENC_IOCTL_AutoLockVenc(env);
    return MI_VENC_IMPL_GetParams(VeDev, VeChn, E_MI_VENC_265_TRANS, &pstParam->stH265Trans);
}

static MI_S32 _MI_VENC_IOCTL_SetH265Dblk(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_SetH265Dblk_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;

    _MI_VENC_IOCTL_AutoLockVenc(env);
    return MI_VENC_IMPL_SetParams(VeDev, VeChn, E_MI_VENC_265_DBLK, &pstParam->stH265Dblk);
}

static MI_S32 _MI_VENC_IOCTL_GetH265Dblk(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_GetH265Dblk_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;

    _MI_VENC_IOCTL_AutoLockVenc(env);
    return MI_VENC_IMPL_GetParams(VeDev, VeChn, E_MI_VENC_265_DBLK, &pstParam->stH265Dblk);
}

static MI_S32 _MI_VENC_IOCTL_SetH265Vui(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_SetH265Vui_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;

    _MI_VENC_IOCTL_AutoLockVenc(env);
    return MI_VENC_IMPL_SetParams(VeDev, VeChn, E_MI_VENC_265_VUI, &pstParam->stH265Vui);
}

static MI_S32 _MI_VENC_IOCTL_GetH265Vui(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_GetH265Vui_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;

    _MI_VENC_IOCTL_AutoLockVenc(env);
    return MI_VENC_IMPL_GetParams(VeDev, VeChn, E_MI_VENC_265_VUI, &pstParam->stH265Vui);
}

static MI_S32 _MI_VENC_IOCTL_SetJpegParam(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_SetJpegParam_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;

    _MI_VENC_IOCTL_AutoLockVenc(env);
    return MI_VENC_IMPL_SetParams(VeDev, VeChn, E_MI_VENC_JPEG_RC, &pstParam->stParamJpeg);
}

static MI_S32 _MI_VENC_IOCTL_GetJpegParam(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_GetJpegParam_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;

    _MI_VENC_IOCTL_AutoLockVenc(env);
    return MI_VENC_IMPL_GetParams(VeDev, VeChn, E_MI_VENC_JPEG_RC, &pstParam->stParamJpeg);
}

static MI_S32 _MI_VENC_IOCTL_SetRcParam(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_SetRcParam_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;

    _MI_VENC_IOCTL_AutoLockVenc(env);
    return MI_VENC_IMPL_SetParams(VeDev, VeChn, E_MI_VENC_BASE_RC, &pstParam->stRcParam);
}

static MI_S32 _MI_VENC_IOCTL_GetRcParam(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_GetRcParam_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;

    _MI_VENC_IOCTL_AutoLockVenc(env);
    return MI_VENC_IMPL_GetParams(VeDev, VeChn, E_MI_VENC_BASE_RC, &pstParam->stRcParam);
}

static MI_S32 _MI_VENC_IOCTL_SetRefParam(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_SetRefParam_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;

    _MI_VENC_IOCTL_AutoLockVenc(env);
    return MI_VENC_IMPL_SetParams(VeDev, VeChn, E_MI_VENC_REFERENCE_TYPE, &pstParam->stRefParam);
}

static MI_S32 _MI_VENC_IOCTL_GetRefParam(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_GetRefParam_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;

    _MI_VENC_IOCTL_AutoLockVenc(env);
    return MI_VENC_IMPL_GetParams(VeDev, VeChn, E_MI_VENC_REFERENCE_TYPE, &pstParam->stRefParam);
}

static MI_S32 _MI_VENC_IOCTL_SetCrop(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_SetCrop_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;

    _MI_VENC_IOCTL_AutoLockVenc(env);
    return MI_VENC_IMPL_SetParams(VeDev, VeChn, E_MI_VENC_BASE_CROP, &pstParam->stCropCfg);
}

static MI_S32 _MI_VENC_IOCTL_GetCrop(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_GetCrop_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;

    _MI_VENC_IOCTL_AutoLockVenc(env);
    return MI_VENC_IMPL_GetParams(VeDev, VeChn, E_MI_VENC_BASE_CROP, &pstParam->stCropCfg);
}

static MI_S32 _MI_VENC_IOCTL_SetFrameLostStrategy(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_SetFrameLostStrategy_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;

    _MI_VENC_IOCTL_AutoLockVenc(env);
    return MI_VENC_IMPL_SetParams(VeDev, VeChn, E_MI_VENC_BASE_FRAME_LOST_STRATEGY, &pstParam->stFrmLostParam);
}

static MI_S32 _MI_VENC_IOCTL_GetFrameLostStrategy(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_GetFrameLostStrategy_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;

    _MI_VENC_IOCTL_AutoLockVenc(env);
    return MI_VENC_IMPL_GetParams(VeDev, VeChn, E_MI_VENC_BASE_FRAME_LOST_STRATEGY, &pstParam->stFrmLostParam);
}

static MI_S32 _MI_VENC_IOCTL_SetSuperFrameCfg(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_SetSuperFrameCfg_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;

    _MI_VENC_IOCTL_AutoLockVenc(env);
    return MI_VENC_IMPL_SetParams(VeDev, VeChn, E_MI_VENC_BASE_SUPER_FRAME_CFG, &pstParam->stSuperFrmParam);
}

static MI_S32 _MI_VENC_IOCTL_GetSuperFrameCfg(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_GetSuperFrameCfg_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;

    _MI_VENC_IOCTL_AutoLockVenc(env);
    return MI_VENC_IMPL_GetParams(VeDev, VeChn, E_MI_VENC_BASE_SUPER_FRAME_CFG, &pstParam->stSuperFrmParam);
}

static MI_S32 _MI_VENC_IOCTL_SetRcPriority(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_SetRcPriority_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;

    _MI_VENC_IOCTL_AutoLockVenc(env);
    return MI_VENC_IMPL_SetParams(VeDev, VeChn, E_MI_VENC_BASE_RC_PRIORITY, &pstParam->eRcPriority);
}

static MI_S32 _MI_VENC_IOCTL_GetRcPriority(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_GetRcPriority_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;

    _MI_VENC_IOCTL_AutoLockVenc(env);
    return MI_VENC_IMPL_GetParams(VeDev, VeChn, E_MI_VENC_BASE_RC_PRIORITY, &pstParam->eRcPriority);
}

static MI_S32 _MI_VENC_IOCTL_RingPoolGetRingPoolInfo(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    mi_sys_RingPoolRecord_t stRingPoolRecord;
    MI_SYS_RINGPOOL_HANDLE hHandle;
    MI_VENC_RingPoolGetInfo_t *pstGetRingPoolInfo = ptr;

    _MI_VENC_IOCTL_AutoLockVenc(env);
    s32Ret = MI_VENC_IMPL_GetParams(pstGetRingPoolInfo->VeDev, pstGetRingPoolInfo->s32ChnId, E_MI_VENC_BASE_RING_POOL_HANDLE, &hHandle);
    if (s32Ret != MI_SUCCESS)
        return s32Ret;
    s32Ret = g_miSysInternalApis.mi_sys_RingPoolGetRingPoolTotalSpace(hHandle, &stRingPoolRecord);
    if (s32Ret == MI_SUCCESS)
    {
        pstGetRingPoolInfo->PA        = stRingPoolRecord.PA;
        pstGetRingPoolInfo->u32Length = stRingPoolRecord.u32Length;
    }
    return s32Ret;
}

static MI_S32 _MI_VENC_IOCTL_TakeHeadRecord(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_CORE_ChnRes_t *pstChnRes, mi_sys_RingPoolRecord_t *pstRecord)
{
    MI_SYS_RINGPOOL_HANDLE hHandle = NULL;
    MI_S32 s32Ret;

    s32Ret = MI_VENC_IMPL_GetParams(VeDev, VeChn, E_MI_VENC_BASE_RING_POOL_HANDLE, &hHandle);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(1139, "dev%u chn%u get handle s32Ret:0x%x\n", VeDev, VeChn, s32Ret);
        return s32Ret;
    }
    CamOsMutexLock(&pstChnRes->stMutexLock);
    if (hHandle != pstChnRes->hRingPoolHandle && hHandle != pstChnRes->htmpRingPoolHandle)
    {
        CamOsMutexUnlock(&pstChnRes->stMutexLock);
        return MI_ERR_VENC_BUF_EMPTY;
    }
    s32Ret = g_miSysInternalApis.mi_sys_RingPoolGetHeadRecordTimeout(hHandle, VeChn, pstRecord, TRUE, 0);
    if (s32Ret == MI_SUCCESS)
        pstChnRes->u32LeftStreamBytes -= pstRecord->u32Length < pstChnRes->u32LeftStreamBytes ? pstRecord->u32Length : pstChnRes->u32LeftStreamBytes;
    CamOsMutexUnlock(&pstChnRes->stMutexLock);
    return s32Ret;
}

static MI_S32 _MI_VENC_IOCTL_RingPoolGetHeadRecord(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret, s32Idx;
    MI_VENC_RingPoolGetHeadRecord_t *pRingPoolGetHeadRecord = ptr;
    mi_sys_RingPoolRecord_t stRingPoolRecord;
    MI_VENC_CORE_ChnRes_t *pstChnRes;
    MI_VENC_DEV veDev = pRingPoolGetHeadRecord->VeDev;
    MI_VENC_CHN veChn = pRingPoolGetHeadRecord->s32ChnId;
    MI_U64 u64EndTime = _mi_sys_GetBootTimeInNs() + (MI_U64)pRingPoolGetHeadRecord->u32MaxMsToWait * 1000000;

    _MI_VENC_IOCTL_AutoLockVenc(env);
    CamOsMemset(&stRingPoolRecord, 0, sizeof(mi_sys_RingPoolRecord_t));
    for (;;)
    {
        pstChnRes = MI_VENC_CORE_GetChnResHandle(veDev, veChn);
        if (pstChnRes == NULL)
            return MI_ERR_VENC_UNDEFINED;
        if (pstChnRes->bRequestIdrInstant)
        {
            MI_PRINT(2, 2, KERN_DEBUG, "", 1132, "ms[%lld] dev%u chn%u get with RequestIdrinstant\n", _mi_sys_GetBootTimeInNs() / 1000000, veDev, veChn);
            return MI_ERR_VENC_BUF_EMPTY;
        }
        s32Ret = _MI_VENC_IOCTL_TakeHeadRecord(veDev, veChn, pstChnRes, &stRingPoolRecord);
        if (s32Ret == MI_SUCCESS)
            break;
        if (!pstChnRes->bCreate || _mi_sys_GetBootTimeInNs() >= u64EndTime)
            return s32Ret;
        CamOsUsSleep(2000);
    }
    pRingPoolGetHeadRecord->PA                  = stRingPoolRecord.PA;
    pRingPoolGetHeadRecord->u32Length           = stRingPoolRecord.u32Length;
    pRingPoolGetHeadRecord->u64ExtFlags         = stRingPoolRecord.u64ExtFlags;
    pRingPoolGetHeadRecord->u64Pts              = stRingPoolRecord.u64Pts;
    pRingPoolGetHeadRecord->u64SeqNum           = stRingPoolRecord.u64SeqNum;
    pRingPoolGetHeadRecord->u8PicQP             = stRingPoolRecord.u8PicQP;
    pRingPoolGetHeadRecord->s32PocNum           = stRingPoolRecord.s32PocNum;
    pRingPoolGetHeadRecord->u32Gradient         = stRingPoolRecord.u32Gradient;
    pRingPoolGetHeadRecord->u32Mse              = stRingPoolRecord.u32Mse;
    pRingPoolGetHeadRecord->u32SkipCount        = stRingPoolRecord.u32SkipCount;
    pRingPoolGetHeadRecord->u8MdInfoSadRangeNum = stRingPoolRecord.u8MdInfoSadRangeNum;
    for (s32Idx = 0; s32Idx < stRingPoolRecord.u8MdInfoSadRangeNum && s32Idx < 16; s32Idx++)
        pRingPoolGetHeadRecord->stMdInfo.u16SadRangeRatio[s32Idx] = stRingPoolRecord.u16SadRangeRatio[s32Idx];
    MI_VENC_IMPL_UpdateStatTimeInfo(veDev, veChn, E_MI_VENC_CHNOPS_GET_STREAM, 0);
    return s32Ret;
}

static MI_S32 _MI_VENC_IOCTL_GetPollData(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_GetPollData_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;
    void *pPrivate = NULL;
    MI_S32 s32Ret;

    AUTO_LOCK(env, mi_vencApiCallRwsem);
    s32Ret = MI_VENC_IMPL_GetPollData(VeDev, VeChn, &pPrivate, pstParam->s32Fd);
    pstParam->pPrivateData = pPrivate;
    return s32Ret;
}

static MI_S32 _MI_VENC_IOCTL_PutPollData(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_PutPollData_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;

    _MI_VENC_IOCTL_AutoLockVenc(env);
    return MI_VENC_IMPL_SetParams(VeDev, VeChn, E_MI_VENC_BASE_POOL_DATA, pstParam);
}

static MI_S32 _MI_VENC_IOCTL_AllocCustomMaps(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_CustomMaps_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;
    MI_VENC_IMPL_AllocCustMaps_t stAllocParam;

    _MI_VENC_IOCTL_AutoLockVenc(env);
    stAllocParam.phyAddr     = (MI_PHY **)pstParam->phyAddr;
    stAllocParam.pu32MaxSize = &pstParam->u32MaxSize;
    return MI_VENC_IMPL_SetParams(VeDev, VeChn, E_MI_VENC_ALLOC_CUSTMAP, &stAllocParam);
}

static MI_S32 _MI_VENC_IOCTL_GetAsyncCustomMap(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_CustomMap_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;
    MI_VENC_CORE_ChnRes_t *pstChnRes;
    MI_S32 s32Ret;

    _MI_VENC_IOCTL_AutoLockVenc(env);
    s32Ret = MI_VENC_IMPL_SetParams(VeDev, VeChn, E_MI_VENC_GET_AVALIABLE_CUSTMAP, &pstParam->phyAddr);
    if (s32Ret == MI_SUCCESS)
    {
        pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);
        if (pstChnRes != NULL)
            pstChnRes->s32Pid[2] = env->pstClient->pid;
    }
    return s32Ret;
}

static MI_S32 _MI_VENC_IOCTL_ApplyCustomMap(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_CustomMap_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;
    MI_PHY phyAddr = pstParam->phyAddr;
    MI_VENC_CORE_ChnRes_t *pstChnRes;
    MI_S32 s32Ret;

    _MI_VENC_IOCTL_AutoLockVenc(env);
    s32Ret = MI_VENC_IMPL_SetParams(VeDev, VeChn, E_MI_VENC_APPLY_CUSTMAP, &phyAddr);
    if (s32Ret == MI_SUCCESS)
    {
        pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);
        if (pstChnRes != NULL)
            pstChnRes->s32Pid[2] = env->pstClient->pid;
    }
    return s32Ret;
}

static MI_S32 _MI_VENC_IOCTL_SetAdvCustRcAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_SetAdvCustRcAttr_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;

    _MI_VENC_IOCTL_AutoLockVenc(env);
    return MI_VENC_IMPL_SetParams(VeDev, VeChn, E_MI_VENC_ROI_QPMAP, &pstParam->stAdvCustRcAttr);
}

static MI_S32 _MI_VENC_IOCTL_SetIntraRefresh(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_SetIntraRefresh_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;

    _MI_VENC_IOCTL_AutoLockVenc(env);
    return MI_VENC_IMPL_SetParams(VeDev, VeChn, E_MI_VENC_INTRA_REFRESH, &pstParam->stIntraRefresh);
}

static MI_S32 _MI_VENC_IOCTL_GetIntraRefresh(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_GetIntraRefresh_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;

    _MI_VENC_IOCTL_AutoLockVenc(env);
    return MI_VENC_IMPL_GetParams(VeDev, VeChn, E_MI_VENC_INTRA_REFRESH, &pstParam->stIntraRefresh);
}

static MI_S32 _MI_VENC_IOCTL_ReleaseRecord(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_RingPoolReleaseHeadRecord_t *pstRingPoolRecord = ptr;
    MI_VENC_DEV veDev = pstRingPoolRecord->VeDev;
    MI_VENC_CHN veChn = pstRingPoolRecord->s32ChnId;
    MI_VENC_IMPL_Buffer_t stRecordInfo;

    CamOsMemset(&stRecordInfo, 0, sizeof(MI_VENC_IMPL_Buffer_t));
    stRecordInfo.u64phyAddress = pstRingPoolRecord->u64PA;
    stRecordInfo.u32Size       = pstRingPoolRecord->u32Length;
    _MI_VENC_IOCTL_AutoLockVenc(env);
    return MI_VENC_IMPL_ReleaseRecord(veDev, veChn, &stRecordInfo, pstRingPoolRecord->bPreLoadPoolIdle);
}

static MI_S32 _MI_VENC_IOCTL_SetDeBreathCfg(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_IoctlDeBreathCfg_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;

    _MI_VENC_IOCTL_AutoLockVenc(env);
    return MI_VENC_IMPL_SetParams(VeDev, VeChn, E_MI_VENC_DEFLICKER, &pstParam->stDeBreathCfg);
}

static MI_S32 _MI_VENC_IOCTL_GetDeBreathCfg(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_IoctlDeBreathCfg_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;

    _MI_VENC_IOCTL_AutoLockVenc(env);
    return MI_VENC_IMPL_GetParams(VeDev, VeChn, E_MI_VENC_DEFLICKER, &pstParam->stDeBreathCfg);
}

static MI_S32 _MI_VENC_IOCTL_SetAv1TileSplit(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret = MI_ERR_VENC_UNDEFINED;

    return s32Ret;
}

static MI_S32 _MI_VENC_IOCTL_GetAv1TileSplit(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret = MI_ERR_VENC_UNDEFINED;

    return s32Ret;
}

static MI_S32 _MI_VENC_IOCTL_SetAv1Dblk(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret = MI_ERR_VENC_UNDEFINED;

    return s32Ret;
}

static MI_S32 _MI_VENC_IOCTL_GetAv1Dblk(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret = MI_ERR_VENC_UNDEFINED;

    return s32Ret;
}

static MI_S32 _MI_VENC_IOCTL_SetAv1Vui(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret = MI_ERR_VENC_UNDEFINED;

    return s32Ret;
}

static MI_S32 _MI_VENC_IOCTL_GetAv1Vui(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret = MI_ERR_VENC_UNDEFINED;

    return s32Ret;
}

static MI_S32 _MI_VENC_IOCTL_InitDev(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_CreateDev_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_S32 s32Ret;

    _MI_VENC_IOCTL_AutoLockVenc(env);
    s32Ret = MI_VENC_IMPL_InitDev(VeDev, &pstParam->stInitParam);
    if (s32Ret == MI_SUCCESS || s32Ret == MI_ERR_VENC_EXIST)
    {
        MI_COMMON_PROCESS_ResourceInfo_t stResInfo = {0};

        stResInfo.eModuleId     = E_MI_MODULE_ID_VENC;
        stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_1;
        stResInfo.s32Pid        = env->pstClient->pid;
        stResInfo.u64Key        = MI_VENC_RES_KEY(E_MI_COMMON_RESOURCE_KEY_DEV, VeDev);
        stResInfo.pPrivateData  = NULL;
        stResInfo.u32DataSize   = 0;
        MI_COMMON_PROCESS_AddResource(&stResInfo);
    }
    return s32Ret;
}

static MI_S32 _MI_VENC_IOCTL_DeInitDev(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_DestroyDev_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_COMMON_PROCESS_ResourceInfo_t stResInfo = {0};
    MI_S32 s32Ret;

    _MI_VENC_IOCTL_AutoLockVenc(env);
    stResInfo.eModuleId     = E_MI_MODULE_ID_VENC;
    stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_1;
    stResInfo.s32Pid        = env->pstClient->pid;
    stResInfo.u64Key        = MI_VENC_RES_KEY(E_MI_COMMON_RESOURCE_KEY_DEV, VeDev);
    stResInfo.pPrivateData  = NULL;
    stResInfo.u32DataSize   = 0;
    s32Ret = MI_COMMON_PROCESS_DelResource(&stResInfo);
    if (s32Ret != MI_SUCCESS)
        return MI_ERR_VENC_UNEXIST;
    s32Ret = MI_VENC_IMPL_DeInitDev(VeDev);
    if (s32Ret != MI_SUCCESS && s32Ret != MI_ERR_VENC_EXIST)
        MI_COMMON_PROCESS_AddResource(&stResInfo);
    return s32Ret;
}

static MI_S32 _MI_VENC_IOCTL_SetSmartVideoCoding(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_SetSmartVideoCoding_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;

    AUTO_LOCK(env, mi_vencApiCallRwsem);
    return MI_VENC_IMPL_SetParams(VeDev, VeChn, E_MI_VENC_SMART_VIDEO_CODING, &pstParam->stVencSvc);
}

static MI_S32 _MI_VENC_IOCTL_GetSmartVideoCoding(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_GetSmartVideoCoding_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;

    AUTO_LOCK(env, mi_vencApiCallRwsem);
    return MI_VENC_IMPL_GetParams(VeDev, VeChn, E_MI_VENC_SMART_VIDEO_CODING, &pstParam->stVencSvc);
}

static MI_S32 _MI_VENC_IOCTL_SetMapInfoAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_MapInfoAttr_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;

    AUTO_LOCK(env, mi_vencApiCallRwsem);
    return MI_VENC_IMPL_SetParams(VeDev, VeChn, E_MI_VENC_MAP_INFO_ATTR, &pstParam->stMapAttr);
}

static MI_S32 _MI_VENC_IOCTL_GetMapInfoAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_MapInfoAttr_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;

    AUTO_LOCK(env, mi_vencApiCallRwsem);
    return MI_VENC_IMPL_GetParams(VeDev, VeChn, E_MI_VENC_MAP_INFO_ATTR, &pstParam->stMapAttr);
}

static MI_S32 _MI_VENC_IOCTL_GetMapInfo(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VENC_GetMapInfo_t *pstGetMapInfo = ptr;
    MI_VENC_DEV veDev = pstGetMapInfo->VeDev;
    MI_VENC_CHN veChn = pstGetMapInfo->VeChn;
    MI_VENC_IMPL_MapInfoBuf_t stMapInfoBuf = {{0}};
    MI_PHY phyAddr = 0;
    MI_U32 u32PhyAddrSize = 0;

    AUTO_LOCK(env, mi_vencApiCallRwsem);
    s32Ret = MI_VENC_IMPL_GetMapInfo(veDev, veChn, &stMapInfoBuf, &phyAddr, &u32PhyAddrSize, env->pstClient->pid);
    if (s32Ret == MI_SUCCESS)
    {
        MI_U8 i;

        pstGetMapInfo->PhyAddrBase    = phyAddr;
        pstGetMapInfo->u32PhyAddrSize = u32PhyAddrSize;
        for (i = 0; i < 3; i++)
        {
            pstGetMapInfo->aFrameMapPa[i]      = stMapInfoBuf.phyAddr[i];
            pstGetMapInfo->au32FrameMapSize[i] = stMapInfoBuf.u32Size[i];
        }
    }
    return s32Ret;
}

static MI_S32 _MI_VENC_IOCTL_ReleaseMapInfo(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_ReleaseMapInfo_t *pstReleaseMapInfo = ptr;
    MI_VENC_DEV veDev = pstReleaseMapInfo->VeDev;
    MI_VENC_CHN veChn = pstReleaseMapInfo->VeChn;
    MI_VENC_IMPL_MapInfoBuf_t stMapInfoBuf = {{0}};

    AUTO_LOCK(env, mi_vencApiCallRwsem);
    CamOsMemcpy(stMapInfoBuf.phyAddr, pstReleaseMapInfo->aFrameMapPa, sizeof(stMapInfoBuf.phyAddr));
    return MI_VENC_IMPL_ReleaseMapInfo(veDev, veChn, &stMapInfoBuf, env->pstClient->pid);
}

MI_DEVICE_IoctlWrapper_t g_ioctlTable[] = {
    {_MI_VENC_IOCTL_CreateChn, sizeof(MI_VENC_CreateChn_t)},
    {_MI_VENC_IOCTL_DupChn, sizeof(MI_VENC_CreateChn_t)},
    {_MI_VENC_IOCTL_DestroyChn, sizeof(MI_VENC_DestoryChn_t)},
    {_MI_VENC_IOCTL_ResetChn, sizeof(MI_VENC_ResetChn_t)},
    {_MI_VENC_IOCTL_StartRecvPic, sizeof(MI_VENC_StartRecvPic_t)},
    {_MI_VENC_IOCTL_StartRecvPicEx, sizeof(MI_VENC_StartRecvPicEx_t)},
    {_MI_VENC_IOCTL_StopRecvPic, sizeof(MI_VENC_StopRecvPic_t)},
    {_MI_VENC_IOCTL_Query, sizeof(MI_VENC_Query_t)},
    {_MI_VENC_IOCTL_SetChnAttr, sizeof(MI_VENC_SetChnAttr_t)},
    {_MI_VENC_IOCTL_GetChnAttr, sizeof(MI_VENC_GetChnAttr_t)},
    {_MI_VENC_IOCTL_GetStream, sizeof(MI_VENC_GetStream_t)},
    {_MI_VENC_IOCTL_ReleaseStream, sizeof(MI_VENC_ReleaseStream_t)},
    {_MI_VENC_IOCTL_InsertUserData, sizeof(MI_VENC_InsertUserData_t)},
    {_MI_VENC_IOCTL_SetMaxStreamCnt, sizeof(MI_VENC_SetMaxStreamCnt_t)},
    {_MI_VENC_IOCTL_GetMaxStreamCnt, sizeof(MI_VENC_GetMaxStreamCnt_t)},
    {_MI_VENC_IOCTL_RequestIdr, sizeof(MI_VENC_RequestIdr_t)},
    {_MI_VENC_IOCTL_GetPollData, sizeof(MI_VENC_GetPollData_t)},
    {_MI_VENC_IOCTL_PutPollData, sizeof(MI_VENC_PutPollData_t)},
    {_MI_VENC_IOCTL_SetRoiCfg, sizeof(MI_VENC_SetRoiCfg_t)},
    {_MI_VENC_IOCTL_GetRoiCfg, sizeof(MI_VENC_GetRoiCfg_t)},
    {_MI_VENC_IOCTL_SetRoiBgFrameRate, sizeof(MI_VENC_SetRoiBgFrameRate_t)},
    {_MI_VENC_IOCTL_GetRoiBgFrameRate, sizeof(MI_VENC_GetRoiBgFrameRate_t)},
    {_MI_VENC_IOCTL_SetH264SliceSplit, sizeof(MI_VENC_SetH264SliceSplit_t)},
    {_MI_VENC_IOCTL_GetH264SliceSplit, sizeof(MI_VENC_GetH264SliceSplit_t)},
    {_MI_VENC_IOCTL_SetH264Trans, sizeof(MI_VENC_SetH264Trans_t)},
    {_MI_VENC_IOCTL_GetH264Trans, sizeof(MI_VENC_GetH264Trans_t)},
    {_MI_VENC_IOCTL_SetH264Dblk, sizeof(MI_VENC_SetH264Dblk_t)},
    {_MI_VENC_IOCTL_GetH264Dblk, sizeof(MI_VENC_GetH264Dblk_t)},
    {_MI_VENC_IOCTL_SetH264Vui, sizeof(MI_VENC_SetH264Vui_t)},
    {_MI_VENC_IOCTL_GetH264Vui, sizeof(MI_VENC_GetH264Vui_t)},
    {_MI_VENC_IOCTL_SetH265SliceSplit, sizeof(MI_VENC_SetH265SliceSplit_t)},
    {_MI_VENC_IOCTL_GetH265SliceSplit, sizeof(MI_VENC_GetH265SliceSplit_t)},
    {_MI_VENC_IOCTL_SetH265Trans, sizeof(MI_VENC_SetH265Trans_t)},
    {_MI_VENC_IOCTL_GetH265Trans, sizeof(MI_VENC_GetH265Trans_t)},
    {_MI_VENC_IOCTL_SetH265Dblk, sizeof(MI_VENC_SetH265Dblk_t)},
    {_MI_VENC_IOCTL_GetH265Dblk, sizeof(MI_VENC_GetH265Dblk_t)},
    {_MI_VENC_IOCTL_SetH265Vui, sizeof(MI_VENC_SetH265Vui_t)},
    {_MI_VENC_IOCTL_GetH265Vui, sizeof(MI_VENC_GetH265Vui_t)},
    {_MI_VENC_IOCTL_SetJpegParam, sizeof(MI_VENC_SetJpegParam_t)},
    {_MI_VENC_IOCTL_GetJpegParam, sizeof(MI_VENC_GetJpegParam_t)},
    {_MI_VENC_IOCTL_SetRcParam, sizeof(MI_VENC_SetRcParam_t)},
    {_MI_VENC_IOCTL_GetRcParam, sizeof(MI_VENC_GetRcParam_t)},
    {_MI_VENC_IOCTL_SetRefParam, sizeof(MI_VENC_SetRefParam_t)},
    {_MI_VENC_IOCTL_GetRefParam, sizeof(MI_VENC_GetRefParam_t)},
    {_MI_VENC_IOCTL_GetCrop, sizeof(MI_VENC_GetCrop_t)},
    {_MI_VENC_IOCTL_SetCrop, sizeof(MI_VENC_SetCrop_t)},
    {_MI_VENC_IOCTL_SetFrameLostStrategy, sizeof(MI_VENC_SetFrameLostStrategy_t)},
    {_MI_VENC_IOCTL_GetFrameLostStrategy, sizeof(MI_VENC_GetFrameLostStrategy_t)},
    {_MI_VENC_IOCTL_SetSuperFrameCfg, sizeof(MI_VENC_SetSuperFrameCfg_t)},
    {_MI_VENC_IOCTL_GetSuperFrameCfg, sizeof(MI_VENC_GetSuperFrameCfg_t)},
    {_MI_VENC_IOCTL_SetRcPriority, sizeof(MI_VENC_SetRcPriority_t)},
    {_MI_VENC_IOCTL_GetRcPriority, sizeof(MI_VENC_GetRcPriority_t)},
    {_MI_VENC_IOCTL_RingPoolGetRingPoolInfo, sizeof(MI_VENC_RingPoolGetInfo_t)},
    {_MI_VENC_IOCTL_RingPoolGetHeadRecord, sizeof(MI_VENC_RingPoolGetHeadRecord_t)},
    {_MI_VENC_IOCTL_AllocCustomMaps, sizeof(MI_VENC_CustomMaps_t)},
    {_MI_VENC_IOCTL_GetAsyncCustomMap, sizeof(MI_VENC_CustomMap_t)},
    {_MI_VENC_IOCTL_ApplyCustomMap, sizeof(MI_VENC_CustomMap_t)},
    {_MI_VENC_IOCTL_SetAdvCustRcAttr, sizeof(MI_VENC_SetAdvCustRcAttr_t)},
    {_MI_VENC_IOCTL_SetIntraRefresh, sizeof(MI_VENC_SetIntraRefresh_t)},
    {_MI_VENC_IOCTL_GetIntraRefresh, sizeof(MI_VENC_GetIntraRefresh_t)},
    {_MI_VENC_IOCTL_ReleaseRecord, sizeof(MI_VENC_RingPoolReleaseHeadRecord_t)},
    {_MI_VENC_IOCTL_SetOutputPortParam, sizeof(MI_VENC_IOCTL_OutputPortParam_t)},
    {_MI_VENC_IOCTL_GetOutputPortParam, sizeof(MI_VENC_IOCTL_OutputPortParam_t)},
    {_MI_VENC_IOCTL_EnableOutputPort, sizeof(MI_VENC_IOCTL_DevChnPortId_t)},
    {_MI_VENC_IOCTL_DisableOutputPort, sizeof(MI_VENC_IOCTL_DevChnPortId_t)},
    {_MI_VENC_IOCTL_SetDeBreathCfg, sizeof(MI_VENC_IoctlDeBreathCfg_t)},
    {_MI_VENC_IOCTL_GetDeBreathCfg, sizeof(MI_VENC_IoctlDeBreathCfg_t)},
    {_MI_VENC_IOCTL_SetAv1TileSplit, sizeof(MI_VENC_Av1TileSplit_t)},
    {_MI_VENC_IOCTL_GetAv1TileSplit, sizeof(MI_VENC_Av1TileSplit_t)},
    {_MI_VENC_IOCTL_SetAv1Dblk, sizeof(MI_VENC_Av1Dblk_t)},
    {_MI_VENC_IOCTL_GetAv1Dblk, sizeof(MI_VENC_Av1Dblk_t)},
    {_MI_VENC_IOCTL_SetAv1Vui, sizeof(MI_VENC_Av1Vui_t)},
    {_MI_VENC_IOCTL_GetAv1Vui, sizeof(MI_VENC_Av1Vui_t)},
    {_MI_VENC_IOCTL_InitDev, sizeof(MI_VENC_CreateDev_t)},
    {_MI_VENC_IOCTL_DeInitDev, sizeof(MI_VENC_DestroyDev_t)},
    {_MI_VENC_IOCTL_SetSmartVideoCoding, sizeof(MI_VENC_SetSmartVideoCoding_t)},
    {_MI_VENC_IOCTL_GetSmartVideoCoding, sizeof(MI_VENC_GetSmartVideoCoding_t)},
    {_MI_VENC_IOCTL_GetJpeRoiCfg, sizeof(MI_VENC_GetJpeRoiCfg_t)},
    {_MI_VENC_IOCTL_SetJpeRoiCfg, sizeof(MI_VENC_SetJpeRoiCfg_t)},
    {_MI_VENC_IOCTL_SetMapInfoAttr, sizeof(MI_VENC_MapInfoAttr_t)},
    {_MI_VENC_IOCTL_GetMapInfoAttr, sizeof(MI_VENC_MapInfoAttr_t)},
    {_MI_VENC_IOCTL_GetMapInfo, sizeof(MI_VENC_GetMapInfo_t)},
    {_MI_VENC_IOCTL_ReleaseMapInfo, sizeof(MI_VENC_ReleaseMapInfo_t)},
};

static MI_S32 _MI_VENC_IOCTL_FreeResource(MI_COMMON_PROCESS_ResourceInfo_t *pstResInfo)
{
    MI_S32 s32Return = MI_SUCCESS;

    if (pstResInfo->eModuleId != E_MI_MODULE_ID_VENC)
        return MI_ERR_VENC_ILLEGAL_PARAM;

    if (pstResInfo->eProcessLevel == E_MI_COMMON_RESOURCE_LEVEL_2)
    {
        MI_U32 u32KeyType = (MI_U32)pstResInfo->u64Key;

        if (u32KeyType == E_MI_COMMON_RESOURCE_KEY_CHN)
        {
            MI_VENC_DEV veDev = ((MI_U32)(pstResInfo->u64Key >> 32) >> 8) & 0xff;
            MI_VENC_CHN veChn = (MI_U32)(pstResInfo->u64Key >> 32) & 0xff;

            s32Return = MI_VENC_IMPL_DestroyChn(veDev, veChn);
            if (s32Return != MI_SUCCESS && s32Return != MI_ERR_VENC_EXIST)
                CamOsPrintf("\0015[MI_VENC] dev%u chn%u MI_VENC_IMPL_DestroyChn fail\n", veDev, veChn);
            CamOsPrintf("\0015[MI_VENC] DestroyChn: %d, %d\n", veDev, veChn);
        }
    }
    else if (pstResInfo->eProcessLevel == E_MI_COMMON_RESOURCE_LEVEL_1)
    {
        MI_U32 u32KeyType = (MI_U32)pstResInfo->u64Key;

        if (u32KeyType == E_MI_COMMON_RESOURCE_KEY_DEV)
        {
            MI_U32 u32DevId = (MI_U32)(pstResInfo->u64Key >> 32);

            s32Return = MI_VENC_IMPL_DeInitDev(u32DevId);
            if (s32Return != MI_SUCCESS && s32Return != MI_ERR_VENC_EXIST)
                CamOsPrintf("\0015[MI_VENC] dev%u MI_VENC_IMPL_DeInitDev fail\n", u32DevId);
            CamOsPrintf("\0015[MI_VENC] DestroyDevice: %d\n", u32DevId);
        }
    }
    else if (pstResInfo->eProcessLevel == E_MI_COMMON_RESOURCE_LEVEL_0)
    {
        MI_U32 u32KeyType = (MI_U32)pstResInfo->u64Key;

        if (u32KeyType == E_MI_COMMON_RESOURCE_KEY_INIT)
            MI_VENC_IMPL_DeInit();
        CamOsPrintf("\0015[MI_VENC] DeInit\n");
    }
    MI_COMMON_PROCESS_DelResource(pstResInfo);
    CamOsPrintf("\0015[MI_VENC] Free Resource Process\n");
    return MI_SUCCESS;
}

static MI_S32 _MI_VENC_IOCTL_FreeResourceEarly(MI_COMMON_PROCESS_ResourceInfo_t *pstResInfo)
{
    MI_S32 s32Return = MI_SUCCESS;
    MI_U32 u32KeyType = (MI_U32)pstResInfo->u64Key;

    if (u32KeyType == E_MI_COMMON_RESOURCE_KEY_CHN)
    {
        MI_VENC_DEV veDev = ((MI_U32)(pstResInfo->u64Key >> 32) >> 8) & 0xff;
        MI_VENC_CHN veChn = (MI_U32)(pstResInfo->u64Key >> 32) & 0xff;
        MI_VENC_CORE_ChnRes_t *pstChnRes = MI_VENC_CORE_GetChnResHandle(veDev, veChn);

        if (pstChnRes != NULL)
        {
            if (pstChnRes->u8ChnInitCnt == 1)
                pstChnRes->bOwnerExit = TRUE;
            if (pstChnRes->s32Pid[2] == pstResInfo->s32Pid)
            {
                int i;

                for (i = 0; i < 4; i++)
                    if (pstChnRes->stCustMap[i].eState == E_MI_VENC_CUSTOM_MAP_BUFSTATE_USER_USE)
                        pstChnRes->stCustMap[i].eState = E_MI_VENC_CUSTOM_MAP_BUFSTATE_IDLE;
                pstChnRes->s32Pid[2] = 0;
            }
            if (pstChnRes->s32Pid[1] == pstResInfo->s32Pid)
            {
                MI_VENC_Stream_t stStream;

                CamOsMemset(&stStream, 0, sizeof(MI_VENC_Stream_t));
                do
                {
                    s32Return = MI_VENC_IMPL_ReleaseRecord(veDev, veChn, NULL, FALSE);
                    if (s32Return != MI_SUCCESS)
                        CamOsPrintf("\0015[MI_VENC] dev%u chn%u MI_VENC_IMPL_ReleaseFrame fail\n", veDev, veChn);
                    s32Return = MI_VENC_IMPL_ReleaseStream(veDev, veChn, &stStream);
                    if (s32Return != MI_SUCCESS)
                        CamOsPrintf("\0015[MI_VENC] dev%u chn%u MI_VENC_IMPL_ReleaseStream fail\n", veDev, veChn);
                } while (pstChnRes->u8PidGetStreamCnt && --pstChnRes->u8PidGetStreamCnt);
                pstChnRes->s32Pid[1] = 0;
            }
            if (pstChnRes->s32Pid[0] == pstResInfo->s32Pid)
            {
                s32Return = MI_VENC_IMPL_StopRecvPic(veDev, veChn, NULL);
                if (s32Return != MI_SUCCESS)
                    CamOsPrintf("\0015[MI_VENC] dev%u chn%u MI_VENC_IMPL_StopRecvPic fail\n", veDev, veChn);
                pstChnRes->s32Pid[0] = 0;
            }
        }
    }
    return s32Return;
}

static void _MI_VENC_IOCTL_Insmod(const char *name)
{
    MI_VENC_IMPL_Insmod();
    CamOsPrintf("module [%s] init %s\n", name, MI_MODULE_VERSION_STRING);
}

static void _MI_VENC_IOCTL_Rmmod(const char *name)
{
    MI_VENC_IMPL_Rmmod();
    CamOsPrintf("module [%s] deinit %s\n", name, MI_MODULE_VERSION_STRING);
}

static void _MI_VENC_IOCTL_ProcessInit(MI_COMMON_Client_t *client)
{
    MI_COMMON_PROCESS_ResourceInfo_t stResInfo = {0};

    CamOsPrintf("\0015client [%d] connected, module:%s\n", client->pid, client->pstDevice->name);
    MI_VENC_IMPL_Init();
    stResInfo.eModuleId     = E_MI_MODULE_ID_VENC;
    stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_0;
    stResInfo.s32Pid        = client->pid;
    stResInfo.u64Key        = MI_VENC_RES_KEY(E_MI_COMMON_RESOURCE_KEY_INIT, 0);
    stResInfo.pPrivateData  = NULL;
    stResInfo.u32DataSize   = 0;
    MI_COMMON_PROCESS_AddResource(&stResInfo);
}

static void _MI_VENC_IOCTL_ProcessExit(MI_COMMON_Client_t *client)
{
    CamOsPrintf("\0015client [%d] disconnected, module:%s\n", client->pid, client->pstDevice->name);
    MI_COMMON_PROCESS_ExitFull(E_MI_MODULE_ID_VENC, client->pid, _MI_VENC_IOCTL_FreeResourceEarly, _MI_VENC_IOCTL_FreeResource);
}

MI_MODULE_IOCTL_DEFINE(venc, E_MI_MODULE_ID_VENC, mi_vencApiCallRwsem, g_ioctlTable, _MI_VENC_IOCTL_ProcessInit, _MI_VENC_IOCTL_ProcessExit,
                       _MI_VENC_IOCTL_Insmod, _MI_VENC_IOCTL_Rmmod, NULL, NULL, NULL, NULL);
