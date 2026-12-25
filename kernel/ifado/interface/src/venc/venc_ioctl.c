#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "../../include/internal/kernel/mi_common_internal.h"
#include "../../include/internal/kernel/mi_device.h"
#include "../../include/internal/kernel/mi_print.h"
#include "../../include/common/mi_common_process.h"
#include "mi_sys_datatype.h"
#include "mi_venc_datatype.h"
#include "../../include/sys/mi_sys_internal_rel.h"
#include "../../include/sys/mi_sys_internal.h"
#include "../../include/internal/kernel/mi_module_ioctl.h"
#include "venc_ioctl.h"
#include "../../../impl/venc/mi_venc_impl.h"
#include "../../../impl/venc/mi_venc_core.h"

MI_BOOL IS_PRINT_MATCH_venc(int level, const char *file, const char *func);

#define MI_PRINT_MATCH IS_PRINT_MATCH_venc

#define MI_VENC_RES_KEY_INIT 0
#define MI_VENC_RES_KEY_DEV  1
#define MI_VENC_RES_KEY_CHN  2

#define MI_VENC_RES_KEY(func, val) (((MI_U64)(val) << 32) | (func))

#define MI_VENC_BUILD_TIME "2025-05-09_21-20-48"

CamOsRwsem_t mi_vencApiCallRwsem;

#define RINGPOOL_WAIT_SLICE_MS 10

static void _AUTO_LOCK_VENC(MI_DEVICE_Context_t *env)
{
    AUTO_LOCK(env, mi_vencApiCallRwsem);
}

MI_S32 MI_VENC_IOCTL_CreateChn(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_CreateChn_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;
    MI_COMMON_ResourceInfo_t stResInfo;
    MI_S32 s32Ret;

    _AUTO_LOCK_VENC(env);
    s32Ret = MI_COMMON_CheckResourceExist(E_MI_MODULE_ID_VENC, MI_VENC_RES_KEY(MI_VENC_RES_KEY_CHN, (VeDev << 8) | VeChn), env->pstClient->pid);
    if (s32Ret != E_MI_ERR_UNEXIST)
    {
        if (s32Ret == 0xff04)
            return MI_SUCCESS;
        DBG_ERR(110, "MI VENC device %d channel %d has been created.\n", VeDev, VeChn);
        return s32Ret;
    }
    s32Ret = MI_VENC_IMPL_CreateChn(VeDev, VeChn, &pstParam->stAttr);
    if (s32Ret == MI_SUCCESS || s32Ret == MI_ERR_VENC_EXIST)
    {
        memset(&stResInfo, 0, sizeof(MI_COMMON_ResourceInfo_t));
        stResInfo.eModuleId     = E_MI_MODULE_ID_VENC;
        stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_2;
        stResInfo.s32Pid        = env->pstClient->pid;
        stResInfo.u64Key        = MI_VENC_RES_KEY(MI_VENC_RES_KEY_CHN, (VeDev << 8) | VeChn);
        stResInfo.pPrivateData  = NULL;
        stResInfo.u32DataSize   = 0;
        MI_COMMON_AddResource(&stResInfo);
    }
    return s32Ret;
}

MI_S32 MI_VENC_IOCTL_DupChn(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_CreateChn_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;
    MI_COMMON_ResourceInfo_t stResInfo;
    MI_S32 s32Ret;

    AUTO_LOCK(env, mi_vencApiCallRwsem);
    s32Ret = MI_COMMON_CheckResourceExist(E_MI_MODULE_ID_VENC, MI_VENC_RES_KEY(MI_VENC_RES_KEY_CHN, (VeDev << 8) | VeChn), env->pstClient->pid);
    if (s32Ret != E_MI_ERR_UNEXIST)
    {
        if (s32Ret == 0xff04)
            return MI_SUCCESS;
        DBG_ERR(154, "MI VENC device %d channel %d has been created by this user process.\n", VeDev, VeChn);
        return s32Ret;
    }
    s32Ret = MI_VENC_IMPL_DupChn(VeDev, VeChn);
    if (s32Ret == MI_SUCCESS)
    {
        memset(&stResInfo, 0, sizeof(MI_COMMON_ResourceInfo_t));
        stResInfo.eModuleId     = E_MI_MODULE_ID_VENC;
        stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_2;
        stResInfo.s32Pid        = env->pstClient->pid;
        stResInfo.u64Key        = MI_VENC_RES_KEY(MI_VENC_RES_KEY_CHN, (VeDev << 8) | VeChn);
        stResInfo.pPrivateData  = NULL;
        stResInfo.u32DataSize   = 0;
        MI_COMMON_AddResource(&stResInfo);
    }
    return s32Ret;
}

MI_S32 MI_VENC_IOCTL_DestroyChn(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_DestoryChn_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;
    MI_COMMON_ResourceInfo_t stResInfo;
    MI_S32 s32Ret;

    memset(&stResInfo, 0, sizeof(MI_COMMON_ResourceInfo_t));
    _AUTO_LOCK_VENC(env);
    stResInfo.eModuleId     = E_MI_MODULE_ID_VENC;
    stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_2;
    stResInfo.s32Pid        = env->pstClient->pid;
    stResInfo.u64Key        = MI_VENC_RES_KEY(MI_VENC_RES_KEY_CHN, (VeDev << 8) | VeChn);
    stResInfo.pPrivateData  = NULL;
    stResInfo.u32DataSize   = 0;
    s32Ret = MI_COMMON_DelResource(&stResInfo);
    if (s32Ret == MI_SUCCESS)
    {
        s32Ret = MI_VENC_IMPL_DestroyChn(VeDev, VeChn);
        if (s32Ret != MI_SUCCESS && s32Ret != MI_ERR_VENC_EXIST)
            MI_COMMON_AddResource(&stResInfo);
    }
    return s32Ret;
}

MI_S32 MI_VENC_IOCTL_ResetChn(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_ResetChn_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;

    _AUTO_LOCK_VENC(env);
    return MI_VENC_IMPL_ResetChn(VeDev, VeChn);
}

MI_S32 MI_VENC_IOCTL_StartRecvPic(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_StartRecvPic_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;
    MI_VENC_CORE_ChnRes_t *pstChnRes;
    MI_S32 s32Ret;

    _AUTO_LOCK_VENC(env);
    s32Ret = MI_VENC_IMPL_StartRecvPic(VeDev, VeChn);
    if (s32Ret == MI_SUCCESS)
    {
        pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);
        if (pstChnRes != NULL)
            pstChnRes->s32Pid[0] = env->pstClient->pid;
    }
    return s32Ret;
}

MI_S32 MI_VENC_IOCTL_StartRecvPicEx(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_StartRecvPicEx_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;

    _AUTO_LOCK_VENC(env);
    return MI_VENC_IMPL_StartRecvPicEx(VeDev, VeChn, &pstParam->stRecvParam);
}

MI_S32 MI_VENC_IOCTL_StopRecvPic(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_StopRecvPic_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;
    MI_VENC_CORE_ChnRes_t *pstChnRes;
    MI_S32 s32Ret;

    _AUTO_LOCK_VENC(env);
    s32Ret = MI_VENC_IMPL_StopRecvPic(VeDev, VeChn, &pstParam->u32PendingCnt);
    if (s32Ret == MI_SUCCESS)
    {
        pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);
        if (pstChnRes != NULL)
            pstChnRes->s32Pid[0] = 0;
    }
    return s32Ret;
}

MI_S32 MI_VENC_IOCTL_Query(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_Query_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;

    _AUTO_LOCK_VENC(env);
    return MI_VENC_IMPL_Query(VeDev, VeChn, &pstParam->stStat);
}

MI_S32 MI_VENC_IOCTL_SetChnAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_SetChnAttr_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;

    _AUTO_LOCK_VENC(env);
    return MI_VENC_IMPL_SetChnAttr(VeDev, VeChn, &pstParam->stAttr);
}

MI_S32 MI_VENC_IOCTL_GetChnAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_GetChnAttr_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;

    _AUTO_LOCK_VENC(env);
    return MI_VENC_IMPL_GetParams(VeDev, VeChn, E_MI_VENC_BASE_CHN_ATTR, &pstParam->stAttr);
}

MI_S32 MI_VENC_IOCTL_GetStream(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_GetStream_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;
    MI_S32 s32MilliSec = pstParam->s32MilliSec;
    MI_VENC_CORE_ChnRes_t *pstChnRes;
    MI_S32 s32Ret;

    _AUTO_LOCK_VENC(env);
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

MI_S32 MI_VENC_IOCTL_ReleaseStream(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_ReleaseStream_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;
    MI_VENC_CORE_ChnRes_t *pstChnRes;
    MI_S32 s32Ret;

    _AUTO_LOCK_VENC(env);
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

MI_S32 MI_VENC_IOCTL_InsertUserData(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_InsertUserData_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;
    MI_VENC_IMPL_UserData_t stUserData;

    stUserData.pu8Data = pstParam->u8Data;
    stUserData.u32Len  = pstParam->u32Len;
    _AUTO_LOCK_VENC(env);
    return MI_VENC_IMPL_SetParams(VeDev, VeChn, E_MI_VENC_BASE_USER_DATA, &stUserData);
}

MI_S32 MI_VENC_IOCTL_SetMaxStreamCnt(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_SetMaxStreamCnt_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;
    MI_U32 u32MaxStrmCnt = pstParam->u32MaxStrmCnt;

    _AUTO_LOCK_VENC(env);
    return MI_VENC_IMPL_SetParams(VeDev, VeChn, E_MI_VENC_BASE_MAX_STREAM_CNT, &u32MaxStrmCnt);
}

MI_S32 MI_VENC_IOCTL_GetMaxStreamCnt(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_GetMaxStreamCnt_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;

    _AUTO_LOCK_VENC(env);
    return MI_VENC_IMPL_GetParams(VeDev, VeChn, E_MI_VENC_BASE_MAX_STREAM_CNT, &pstParam->u32MaxStrmCnt);
}

MI_S32 MI_VENC_IOCTL_RequestIdr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_RequestIdr_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;
    MI_BOOL bInstant = pstParam->bInstant;

    _AUTO_LOCK_VENC(env);
    return MI_VENC_IMPL_SetParams(VeDev, VeChn, E_MI_VENC_REQUEST_IDR, &bInstant);
}

MI_S32 MI_VENC_IOCTL_GetPollData(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_GetPollData_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;
    void *pPrivate;
    MI_S32 s32Ret;

    AUTO_LOCK(env, mi_vencApiCallRwsem);
    s32Ret = MI_VENC_IMPL_GetPollData(VeDev, VeChn, &pPrivate, pstParam->s32Fd);
    pstParam->pPrivateData = pPrivate;
    return s32Ret;
}

MI_S32 MI_VENC_IOCTL_PutPollData(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_PutPollData_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;

    _AUTO_LOCK_VENC(env);
    return MI_VENC_IMPL_SetParams(VeDev, VeChn, E_MI_VENC_BASE_POOL_DATA, pstParam);
}

MI_S32 MI_VENC_IOCTL_SetRoiCfg(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_SetRoiCfg_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;

    _AUTO_LOCK_VENC(env);
    return MI_VENC_IMPL_SetParams(VeDev, VeChn, E_MI_VENC_ROI_AREA, &pstParam->stVencRoiCfg);
}

MI_S32 MI_VENC_IOCTL_GetRoiCfg(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_GetRoiCfg_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;

    _AUTO_LOCK_VENC(env);
    return MI_VENC_IMPL_GetParams(VeDev, VeChn, E_MI_VENC_ROI_AREA, pstParam);
}

MI_S32 MI_VENC_IOCTL_SetRoiBgFrameRate(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_SetRoiBgFrameRate_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;

    _AUTO_LOCK_VENC(env);
    return MI_VENC_IMPL_SetParams(VeDev, VeChn, E_MI_VENC_ROI_BG_FPS, &pstParam->pstRoiBgFrmRate);
}

MI_S32 MI_VENC_IOCTL_GetRoiBgFrameRate(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_GetRoiBgFrameRate_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;

    _AUTO_LOCK_VENC(env);
    return MI_VENC_IMPL_GetParams(VeDev, VeChn, E_MI_VENC_ROI_BG_FPS, &pstParam->stRoiBgFrmRate);
}

MI_S32 MI_VENC_IOCTL_SetH264SliceSplit(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_SetH264SliceSplit_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;

    _AUTO_LOCK_VENC(env);
    return MI_VENC_IMPL_SetParams(VeDev, VeChn, E_MI_VENC_264_I_SPLIT_CTL, &pstParam->stSliceSplit);
}

MI_S32 MI_VENC_IOCTL_GetH264SliceSplit(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_GetH264SliceSplit_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;

    _AUTO_LOCK_VENC(env);
    return MI_VENC_IMPL_GetParams(VeDev, VeChn, E_MI_VENC_264_I_SPLIT_CTL, &pstParam->stSliceSplit);
}

MI_S32 MI_VENC_IOCTL_SetH264Trans(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_SetH264Trans_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;

    _AUTO_LOCK_VENC(env);
    return MI_VENC_IMPL_SetParams(VeDev, VeChn, E_MI_VENC_264_TRANS, &pstParam->stH264Trans);
}

MI_S32 MI_VENC_IOCTL_GetH264Trans(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_GetH264Trans_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;

    _AUTO_LOCK_VENC(env);
    return MI_VENC_IMPL_GetParams(VeDev, VeChn, E_MI_VENC_264_TRANS, &pstParam->stH264Trans);
}

MI_S32 MI_VENC_IOCTL_SetH264Entropy(MI_DEVICE_Context_t *env, void *ptr)
{
    return MI_ERR_VENC_UNDEFINED;
}

MI_S32 MI_VENC_IOCTL_GetH264Entropy(MI_DEVICE_Context_t *env, void *ptr)
{
    return MI_ERR_VENC_UNDEFINED;
}

MI_S32 MI_VENC_IOCTL_SetH264Dblk(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_SetH264Dblk_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;

    _AUTO_LOCK_VENC(env);
    return MI_VENC_IMPL_SetParams(VeDev, VeChn, E_MI_VENC_264_DBLK, &pstParam->stH264Dblk);
}

MI_S32 MI_VENC_IOCTL_GetH264Dblk(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_GetH264Dblk_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;

    _AUTO_LOCK_VENC(env);
    return MI_VENC_IMPL_GetParams(VeDev, VeChn, E_MI_VENC_264_DBLK, &pstParam->stH264Dblk);
}

MI_S32 MI_VENC_IOCTL_SetH264Vui(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_SetH264Vui_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;

    _AUTO_LOCK_VENC(env);
    return MI_VENC_IMPL_SetParams(VeDev, VeChn, E_MI_VENC_264_VUI, &pstParam->stH264Vui);
}

MI_S32 MI_VENC_IOCTL_GetH264Vui(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_GetH264Vui_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;

    _AUTO_LOCK_VENC(env);
    return MI_VENC_IMPL_GetParams(VeDev, VeChn, E_MI_VENC_264_VUI, &pstParam->stH264Vui);
}

MI_S32 MI_VENC_IOCTL_SetH265SliceSplit(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_SetH265SliceSplit_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;

    _AUTO_LOCK_VENC(env);
    return MI_VENC_IMPL_SetParams(VeDev, VeChn, E_MI_VENC_265_I_SPLIT_CTL, &pstParam->stSliceSplit);
}

MI_S32 MI_VENC_IOCTL_GetH265SliceSplit(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_GetH265SliceSplit_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;

    _AUTO_LOCK_VENC(env);
    return MI_VENC_IMPL_GetParams(VeDev, VeChn, E_MI_VENC_265_I_SPLIT_CTL, &pstParam->stSliceSplit);
}

MI_S32 MI_VENC_IOCTL_SetH265Trans(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_SetH265Trans_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;

    _AUTO_LOCK_VENC(env);
    return MI_VENC_IMPL_SetParams(VeDev, VeChn, E_MI_VENC_265_TRANS, &pstParam->stH265Trans);
}

MI_S32 MI_VENC_IOCTL_GetH265Trans(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_GetH265Trans_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;

    _AUTO_LOCK_VENC(env);
    return MI_VENC_IMPL_GetParams(VeDev, VeChn, E_MI_VENC_265_TRANS, &pstParam->stH265Trans);
}

MI_S32 MI_VENC_IOCTL_SetH265Dblk(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_SetH265Dblk_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;

    _AUTO_LOCK_VENC(env);
    return MI_VENC_IMPL_SetParams(VeDev, VeChn, E_MI_VENC_265_DBLK, &pstParam->stH265Dblk);
}

MI_S32 MI_VENC_IOCTL_GetH265Dblk(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_GetH265Dblk_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;

    _AUTO_LOCK_VENC(env);
    return MI_VENC_IMPL_GetParams(VeDev, VeChn, E_MI_VENC_265_DBLK, &pstParam->stH265Dblk);
}

MI_S32 MI_VENC_IOCTL_SetH265Vui(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_SetH265Vui_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;

    _AUTO_LOCK_VENC(env);
    return MI_VENC_IMPL_SetParams(VeDev, VeChn, E_MI_VENC_265_VUI, &pstParam->stH265Vui);
}

MI_S32 MI_VENC_IOCTL_GetH265Vui(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_GetH265Vui_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;

    _AUTO_LOCK_VENC(env);
    return MI_VENC_IMPL_GetParams(VeDev, VeChn, E_MI_VENC_265_VUI, &pstParam->stH265Vui);
}

MI_S32 MI_VENC_IOCTL_SetJpegParam(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_SetJpegParam_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;

    _AUTO_LOCK_VENC(env);
    return MI_VENC_IMPL_SetParams(VeDev, VeChn, E_MI_VENC_JPEG_RC, &pstParam->stParamJpeg);
}

MI_S32 MI_VENC_IOCTL_GetJpegParam(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_GetJpegParam_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;

    _AUTO_LOCK_VENC(env);
    return MI_VENC_IMPL_GetParams(VeDev, VeChn, E_MI_VENC_JPEG_RC, &pstParam->stParamJpeg);
}

MI_S32 MI_VENC_IOCTL_SetRcParam(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_SetRcParam_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;

    _AUTO_LOCK_VENC(env);
    return MI_VENC_IMPL_SetParams(VeDev, VeChn, E_MI_VENC_BASE_RC, &pstParam->stRcParam);
}

MI_S32 MI_VENC_IOCTL_GetRcParam(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_GetRcParam_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;

    _AUTO_LOCK_VENC(env);
    return MI_VENC_IMPL_GetParams(VeDev, VeChn, E_MI_VENC_BASE_RC, &pstParam->stRcParam);
}

MI_S32 MI_VENC_IOCTL_SetRefParam(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_SetRefParam_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;

    _AUTO_LOCK_VENC(env);
    return MI_VENC_IMPL_SetParams(VeDev, VeChn, E_MI_VENC_REFERENCE_TYPE, &pstParam->stRefParam);
}

MI_S32 MI_VENC_IOCTL_GetRefParam(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_GetRefParam_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;

    _AUTO_LOCK_VENC(env);
    return MI_VENC_IMPL_GetParams(VeDev, VeChn, E_MI_VENC_REFERENCE_TYPE, &pstParam->stRefParam);
}

MI_S32 MI_VENC_IOCTL_GetCrop(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_GetCrop_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;

    _AUTO_LOCK_VENC(env);
    return MI_VENC_IMPL_GetParams(VeDev, VeChn, E_MI_VENC_BASE_CROP, &pstParam->stCropCfg);
}

MI_S32 MI_VENC_IOCTL_SetCrop(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_SetCrop_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;

    _AUTO_LOCK_VENC(env);
    return MI_VENC_IMPL_SetParams(VeDev, VeChn, E_MI_VENC_BASE_CROP, &pstParam->stCropCfg);
}

MI_S32 MI_VENC_IOCTL_SetFrameLostStrategy(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_SetFrameLostStrategy_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;

    _AUTO_LOCK_VENC(env);
    return MI_VENC_IMPL_SetParams(VeDev, VeChn, E_MI_VENC_BASE_FRAME_LOST_STRATEGY, &pstParam->stFrmLostParam);
}

MI_S32 MI_VENC_IOCTL_GetFrameLostStrategy(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_GetFrameLostStrategy_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;

    _AUTO_LOCK_VENC(env);
    return MI_VENC_IMPL_GetParams(VeDev, VeChn, E_MI_VENC_BASE_FRAME_LOST_STRATEGY, &pstParam->stFrmLostParam);
}

MI_S32 MI_VENC_IOCTL_SetSuperFrameCfg(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_SetSuperFrameCfg_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;

    _AUTO_LOCK_VENC(env);
    return MI_VENC_IMPL_SetParams(VeDev, VeChn, E_MI_VENC_BASE_SUPER_FRAME_CFG, &pstParam->stSuperFrmParam);
}

MI_S32 MI_VENC_IOCTL_GetSuperFrameCfg(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_GetSuperFrameCfg_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;

    _AUTO_LOCK_VENC(env);
    return MI_VENC_IMPL_GetParams(VeDev, VeChn, E_MI_VENC_BASE_SUPER_FRAME_CFG, &pstParam->stSuperFrmParam);
}

MI_S32 MI_VENC_IOCTL_SetRcPriority(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_SetRcPriority_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;

    _AUTO_LOCK_VENC(env);
    return MI_VENC_IMPL_SetParams(VeDev, VeChn, E_MI_VENC_BASE_RC_PRIORITY, &pstParam->eRcPriority);
}

MI_S32 MI_VENC_IOCTL_GetRcPriority(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_GetRcPriority_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;

    _AUTO_LOCK_VENC(env);
    return MI_VENC_IMPL_GetParams(VeDev, VeChn, E_MI_VENC_BASE_RC_PRIORITY, &pstParam->eRcPriority);
}

MI_S32 MI_VENC_IOCTL_GetRingPoolHandle(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_RingPoolGetHandle_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->u32ChnId;

    _AUTO_LOCK_VENC(env);
    return MI_VENC_IMPL_GetParams(VeDev, VeChn, E_MI_VENC_BASE_RING_POOL_HANDLE, &pstParam->hHandle);
}

MI_S32 MI_VENC_IOCTL_RingPoolGetRingPoolInfo(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_RingPoolGetInfo_t *pstParam = ptr;
    MI_SYS_RingPool_Record_t stRecord;
    MI_S32 s32Ret;

    _AUTO_LOCK_VENC(env);
    if (!MI_VENC_IMPL_IsRingPoolHandle(pstParam->hHandle))
        return MI_ERR_VENC_ILLEGAL_PARAM;
    s32Ret = g_mi_sys_internal_apis.mi_sys_RingPool_GetRingPoolTotalSpace((MI_SYS_RINGPOOL_HANDLE)(unsigned long)pstParam->hHandle, &stRecord);
    if (s32Ret == MI_SUCCESS)
    {
        pstParam->PA        = stRecord.PA;
        pstParam->u32Length = stRecord.u32Length;
    }
    return s32Ret;
}

MI_S32 MI_VENC_IOCTL_RingPoolGetFreeSpace(MI_DEVICE_Context_t *env, void *ptr)
{
    return E_MI_ERR_FAILED;
}

MI_S32 MI_VENC_IOCTL_RingPoolGetHeadRecord(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_RingPoolGetHeadRecord_t *pstParam = ptr;
    MI_SYS_RingPool_Record_t stRecord;
    MI_U32 u32LeftMs = pstParam->u32MaxMsToWait;
    MI_U32 u32WaitMs;
    MI_S32 s32Ret;

    _AUTO_LOCK_VENC(env);
    for (;;)
    {
        if (!MI_VENC_IMPL_IsRingPoolHandle(pstParam->hHandle))
            return MI_ERR_VENC_ILLEGAL_PARAM;
        CamOsMemset(&stRecord, 0, sizeof(MI_SYS_RingPool_Record_t));
        u32WaitMs = u32LeftMs > RINGPOOL_WAIT_SLICE_MS ? RINGPOOL_WAIT_SLICE_MS : u32LeftMs;
        s32Ret    = g_mi_sys_internal_apis.mi_sys_RingPool_GetHeadRecordTimeout((MI_SYS_RINGPOOL_HANDLE)(unsigned long)pstParam->hHandle, pstParam->s32ChnId, &stRecord,
                                                                             TRUE, u32WaitMs);
        u32LeftMs -= u32WaitMs;
        if (s32Ret == MI_SUCCESS || !u32LeftMs)
            break;
        CamOsRwsemUpWrite(env->pstRwsem);
        env->pstRwsem = NULL;
        _AUTO_LOCK_VENC(env);
    }
    pstParam->bEndOfStream = stRecord.bEndOfStream;
    pstParam->PA           = stRecord.PA;
    pstParam->u32Length    = stRecord.u32Length;
    pstParam->u64ExtFlags  = stRecord.u64ExtFlags;
    pstParam->u64Pts       = stRecord.u64Pts;
    pstParam->u64SeqNum    = stRecord.u64SeqNum;
    pstParam->u8PicQP      = stRecord.u8PicQP;
    pstParam->s32PocNum    = stRecord.s32PocNum;
    pstParam->u32Gradient  = stRecord.u32Gradient;
    if (s32Ret == MI_SUCCESS)
    {
        MI_VENC_IMPL_StreamTaken(pstParam->VeDev, pstParam->s32ChnId, stRecord.u32Length);
        MI_VENC_IMPL_UpdateStatTimeInfo(pstParam->VeDev, pstParam->s32ChnId, E_MI_VENC_CHNOPS_GET_STREAM, 0);
    }
    return s32Ret;
}

MI_S32 MI_VENC_IOCTL_RingPoolAppendTailRecord(MI_DEVICE_Context_t *env, void *ptr)
{
    return E_MI_ERR_FAILED;
}

MI_S32 MI_VENC_IOCTL_RingPoolUnFinishTailRecord(MI_DEVICE_Context_t *env, void *ptr)
{
    return E_MI_ERR_FAILED;
}

MI_S32 MI_VENC_IOCTL_RingPoolReleaseHeadRecord(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_RingPoolReleaseHeadRecord_t *pstParam = ptr;

    _AUTO_LOCK_VENC(env);
    if (!MI_VENC_IMPL_IsRingPoolHandle(pstParam->hHandle))
        return MI_ERR_VENC_ILLEGAL_PARAM;
    return g_mi_sys_internal_apis.mi_sys_RingPool_ReleaseHeadRecord((MI_SYS_RINGPOOL_HANDLE)(unsigned long)pstParam->hHandle, pstParam->s32ChnId, FALSE);
}

MI_S32 MI_VENC_IOCTL_SetInputSourceConfig(MI_DEVICE_Context_t *env, void *ptr)
{
    return MI_SUCCESS;
}

MI_S32 MI_VENC_IOCTL_AllocCustomMaps(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_CustomMaps_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;
    MI_VENC_IMPL_AllocCustMaps_t stAllocParam;

    _AUTO_LOCK_VENC(env);
    stAllocParam.pu32MaxSize = &pstParam->u32MaxSize;
    stAllocParam.phyAddr     = (MI_PHY **)pstParam->phyAddr;
    return MI_VENC_IMPL_SetParams(VeDev, VeChn, E_MI_VENC_ALLOC_CUSTMAP, &stAllocParam);
}

MI_S32 MI_VENC_IOCTL_GetAsyncCustomMap(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_CustomMap_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;
    MI_VENC_CORE_ChnRes_t *pstChnRes;
    MI_S32 s32Ret;

    _AUTO_LOCK_VENC(env);
    s32Ret = MI_VENC_IMPL_SetParams(VeDev, VeChn, E_MI_VENC_GET_AVALIABLE_CUSTMAP, &pstParam->phyAddr);
    if (s32Ret == MI_SUCCESS)
    {
        pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);
        if (pstChnRes != NULL)
            pstChnRes->s32Pid[2] = env->pstClient->pid;
    }
    return s32Ret;
}

MI_S32 MI_VENC_IOCTL_ApplyCustomMap(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_CustomMap_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;
    MI_PHY phyAddr = pstParam->phyAddr;
    MI_VENC_CORE_ChnRes_t *pstChnRes;
    MI_S32 s32Ret;

    _AUTO_LOCK_VENC(env);
    s32Ret = MI_VENC_IMPL_SetParams(VeDev, VeChn, E_MI_VENC_APPLY_CUSTMAP, &phyAddr);
    if (s32Ret == MI_SUCCESS)
    {
        pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);
        if (pstChnRes != NULL)
            pstChnRes->s32Pid[2] = env->pstClient->pid;
    }
    return s32Ret;
}

MI_S32 MI_VENC_IOCTL_SetAdvCustRcAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_SetAdvCustRcAttr_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;

    _AUTO_LOCK_VENC(env);
    return MI_VENC_IMPL_SetParams(VeDev, VeChn, E_MI_VENC_ROI_QPMAP, &pstParam->stAdvCustRcAttr);
}

MI_S32 MI_VENC_IOCTL_GetLastHistoStaticInfo(MI_DEVICE_Context_t *env, void *ptr)
{
    return MI_ERR_VENC_UNDEFINED;
}

MI_S32 MI_VENC_IOCTL_SetIntraRefresh(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_SetIntraRefresh_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;

    _AUTO_LOCK_VENC(env);
    return MI_VENC_IMPL_SetParams(VeDev, VeChn, E_MI_VENC_INTRA_REFRESH, &pstParam->stIntraRefresh);
}

MI_S32 MI_VENC_IOCTL_GetIntraRefresh(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_GetIntraRefresh_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;

    _AUTO_LOCK_VENC(env);
    return MI_VENC_IMPL_GetParams(VeDev, VeChn, E_MI_VENC_INTRA_REFRESH, &pstParam->stIntraRefresh);
}

MI_S32 MI_VENC_IOCTL_ReleaseFrame(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_RingPoolGetHandle_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->u32ChnId;
    MI_HANDLE hHandle = pstParam->hHandle;

    _AUTO_LOCK_VENC(env);
    return MI_VENC_IMPL_ReleaseFrame(VeDev, VeChn, hHandle);
}

MI_S32 MI_VENC_IOCTL_SetOutputPortParam(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_IOCTL_OutputPortParam_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->stDevChnPortId.VeDev;
    MI_VENC_CHN VeChn = pstParam->stDevChnPortId.VeChn;

    _AUTO_LOCK_VENC(env);
    return MI_VENC_IMPL_SetParams(VeDev, VeChn, E_MI_VENC_SET_OUTPUT_PORT_PARAM, &pstParam->stOutPortParam);
}

MI_S32 MI_VENC_IOCTL_GetOutputPortParam(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_IOCTL_OutputPortParam_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->stDevChnPortId.VeDev;
    MI_VENC_CHN VeChn = pstParam->stDevChnPortId.VeChn;

    _AUTO_LOCK_VENC(env);
    return MI_VENC_IMPL_GetParams(VeDev, VeChn, E_MI_VENC_GET_OUTPUT_PORT_PARAM, &pstParam->stOutPortParam);
}

MI_S32 MI_VENC_IOCTL_EnableOutputPort(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_IOCTL_DevChnPortId_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;

    _AUTO_LOCK_VENC(env);
    return MI_VENC_IMPL_SetParams(VeDev, VeChn, E_MI_VENC_ENABLE_OUTPUT_PORT, &pstParam->PortId);
}

MI_S32 MI_VENC_IOCTL_DisableOutputPort(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_IOCTL_DevChnPortId_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;

    _AUTO_LOCK_VENC(env);
    return MI_VENC_IMPL_SetParams(VeDev, VeChn, E_MI_VENC_DISABLE_OUTPUT_PORT, &pstParam->PortId);
}

MI_S32 MI_VENC_IOCTL_SetDeBreathCfg(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_IOCTL_DeBreathCfg_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;

    _AUTO_LOCK_VENC(env);
    return MI_VENC_IMPL_SetParams(VeDev, VeChn, E_MI_VENC_DEFLICKER, &pstParam->stDeBreathCfg);
}

MI_S32 MI_VENC_IOCTL_GetDeBreathCfg(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_IOCTL_DeBreathCfg_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_VENC_CHN VeChn = pstParam->VeChn;

    _AUTO_LOCK_VENC(env);
    return MI_VENC_IMPL_GetParams(VeDev, VeChn, E_MI_VENC_DEFLICKER, &pstParam->stDeBreathCfg);
}

MI_S32 MI_VENC_IOCTL_InitDev(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_CreateDev_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_COMMON_ResourceInfo_t stResInfo;
    MI_S32 s32Ret;

    _AUTO_LOCK_VENC(env);
    s32Ret = MI_VENC_IMPL_InitDev(VeDev, &pstParam->stInitParam);
    if (s32Ret == MI_SUCCESS || s32Ret == MI_ERR_VENC_EXIST)
    {
        memset(&stResInfo, 0, sizeof(MI_COMMON_ResourceInfo_t));
        stResInfo.eModuleId     = E_MI_MODULE_ID_VENC;
        stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_1;
        stResInfo.s32Pid        = env->pstClient->pid;
        stResInfo.u64Key        = MI_VENC_RES_KEY(MI_VENC_RES_KEY_DEV, VeDev);
        stResInfo.pPrivateData  = NULL;
        stResInfo.u32DataSize   = 0;
        MI_COMMON_AddResource(&stResInfo);
    }
    return s32Ret;
}

MI_S32 MI_VENC_IOCTL_DeInitDev(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_DestroyDev_t *pstParam = ptr;
    MI_VENC_DEV VeDev = pstParam->VeDev;
    MI_COMMON_ResourceInfo_t stResInfo;
    MI_S32 s32Ret;

    memset(&stResInfo, 0, sizeof(MI_COMMON_ResourceInfo_t));
    _AUTO_LOCK_VENC(env);
    stResInfo.eModuleId     = E_MI_MODULE_ID_VENC;
    stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_1;
    stResInfo.s32Pid        = env->pstClient->pid;
    stResInfo.u64Key        = MI_VENC_RES_KEY(MI_VENC_RES_KEY_DEV, VeDev);
    stResInfo.pPrivateData  = NULL;
    stResInfo.u32DataSize   = 0;
    s32Ret = MI_COMMON_DelResource(&stResInfo);
    if (s32Ret == MI_SUCCESS)
    {
        s32Ret = MI_VENC_IMPL_DeInitDev(VeDev);
        if (s32Ret != MI_SUCCESS && s32Ret != MI_ERR_VENC_EXIST)
            MI_COMMON_AddResource(&stResInfo);
    }
    return s32Ret;
}

static MI_S32 MI_VENC_IOCTL_FreeResource(MI_COMMON_ResourceInfo_t *pstResInfo)
{
    MI_VENC_CORE_ChnRes_t *pstChnRes;
    MI_VENC_Stream_t stStream;
    MI_VENC_DEV VeDev;
    MI_VENC_CHN VeChn;
    MI_S32 s32Ret;
    MI_U32 i;

    if (pstResInfo->eModuleId != E_MI_MODULE_ID_VENC)
        return MI_ERR_VENC_ILLEGAL_PARAM;

    if (pstResInfo->eProcessLevel == E_MI_COMMON_RESOURCE_LEVEL_2)
    {
        if ((MI_U32)pstResInfo->u64Key == MI_VENC_RES_KEY_CHN)
        {
            VeDev     = ((MI_U32)(pstResInfo->u64Key >> 32) >> 8) & 0xff;
            VeChn     = (MI_U32)(pstResInfo->u64Key >> 32) & 0xff;
            pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);
            if (pstChnRes != NULL)
            {
                if (pstChnRes->u8ChnInitCnt == 1)
                    pstChnRes->bOwnerExit = TRUE;
                if (pstChnRes->s32Pid[2] == pstResInfo->s32Pid)
                {
                    for (i = 0; i < 3; i++)
                    {
                        if (pstChnRes->stCustMap[i].eState == E_MI_VENC_CUSTOM_MAP_BUFSTATE_USER_USE)
                            pstChnRes->stCustMap[i].eState = E_MI_VENC_CUSTOM_MAP_BUFSTATE_IDLE;
                    }
                    pstChnRes->s32Pid[2] = 0;
                }
                if (pstChnRes->s32Pid[1] == pstResInfo->s32Pid)
                {
                    CamOsMemset(&stStream, 0, sizeof(MI_VENC_Stream_t));
                    do
                    {
                        if (MI_VENC_IMPL_ReleaseFrame(VeDev, VeChn, (MI_HANDLE)(unsigned long)pstChnRes->hRingPoolHandle) != MI_SUCCESS)
                            CamOsPrintf("\0015[MI_VENC] dev%u chn%u MI_VENC_IMPL_ReleaseFrame fail\n", VeDev, VeChn);
                        if (g_mi_sys_internal_apis.mi_sys_RingPool_ReleaseHeadRecord(pstChnRes->hRingPoolHandle, VeChn, FALSE) != MI_SUCCESS)
                            CamOsPrintf("\0015[MI_VENC] dev%u chn%u mi_sys_RingPool_ReleaseHeadRecord fail\n", VeDev, VeChn);
                        if (MI_VENC_IMPL_ReleaseStream(VeDev, VeChn, &stStream) != MI_SUCCESS)
                            CamOsPrintf("\0015[MI_VENC] dev%u chn%u MI_VENC_IMPL_ReleaseStream fail\n", VeDev, VeChn);
                    } while (--pstChnRes->u8PidGetStreamCnt != 0);
                    pstChnRes->s32Pid[1] = 0;
                }
                if (pstChnRes->s32Pid[0] == pstResInfo->s32Pid)
                {
                    if (MI_VENC_IMPL_StopRecvPic(VeDev, VeChn, NULL) != MI_SUCCESS)
                        CamOsPrintf("\0015[MI_VENC] dev%u chn%u MI_VENC_IMPL_StopRecvPic fail\n", VeDev, VeChn);
                    pstChnRes->s32Pid[0] = 0;
                }
            }
            s32Ret = MI_VENC_IMPL_DestroyChn(VeDev, VeChn);
            if (s32Ret != MI_SUCCESS && s32Ret != MI_ERR_VENC_EXIST)
                CamOsPrintf("\0015[MI_VENC] dev%u chn%u MI_VENC_IMPL_DestroyChn fail\n", VeDev, VeChn);
            CamOsPrintf("\0015[MI_VENC] DestroyChn: %d, %d\n", VeDev, VeChn);
        }
    }
    else if (pstResInfo->eProcessLevel == E_MI_COMMON_RESOURCE_LEVEL_1)
    {
        if ((MI_U32)pstResInfo->u64Key == MI_VENC_RES_KEY_DEV)
        {
            VeDev  = (MI_U32)(pstResInfo->u64Key >> 32);
            s32Ret = MI_VENC_IMPL_DeInitDev(VeDev);
            if (s32Ret != MI_SUCCESS && s32Ret != MI_ERR_VENC_EXIST)
                CamOsPrintf("\0015[MI_VENC] dev%u MI_VENC_IMPL_DeInitDev fail\n", VeDev);
            CamOsPrintf("\0015[MI_VENC] DestroyDevice: %d\n", VeDev);
        }
    }
    else if (pstResInfo->eProcessLevel == E_MI_COMMON_RESOURCE_LEVEL_0)
    {
        if ((MI_U32)pstResInfo->u64Key == MI_VENC_RES_KEY_INIT)
            MI_VENC_IMPL_DeInit();
    }
    MI_COMMON_DelResource(pstResInfo);
    CamOsPrintf("\0015[MI_VENC] Free Resource Process\n");
    return MI_SUCCESS;
}

static void MI_VENC_IOCTL_ProcessInit(MI_COMMON_Client_t *client)
{
    MI_COMMON_ResourceInfo_t stResInfo;

    memset(&stResInfo, 0, sizeof(MI_COMMON_ResourceInfo_t));
    CamOsPrintf("\0015client [%d] connected, module:%s\n", client->pid, client->pstDevice->name);
    MI_VENC_IMPL_Init();
    stResInfo.eModuleId     = E_MI_MODULE_ID_VENC;
    stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_0;
    stResInfo.s32Pid        = client->pid;
    stResInfo.u64Key        = MI_VENC_RES_KEY(MI_VENC_RES_KEY_INIT, 0);
    stResInfo.pPrivateData  = NULL;
    stResInfo.u32DataSize   = 0;
    MI_COMMON_AddResource(&stResInfo);
}

static void MI_VENC_IOCTL_ProcessExit(MI_COMMON_Client_t *client)
{
    CamOsPrintf("\0015client [%d] disconnected, module:%s\n", client->pid, client->pstDevice->name);
    MI_COMMON_ProcessExit(E_MI_MODULE_ID_VENC, client->pid, MI_VENC_IOCTL_FreeResource);
}

static void MI_VENC_IOCTL_Insmod(const char *name)
{
    MI_VENC_IMPL_Insmod();
    CamOsPrintf("module [%s] init %s\n", name, MI_VENC_BUILD_TIME);
}

static void MI_VENC_IOCTL_Rmmod(const char *name)
{
    MI_VENC_IMPL_Rmmod();
    CamOsPrintf("module [%s] deinit %s\n", name, MI_VENC_BUILD_TIME);
}

static MI_DEVICE_IoctlWrapper_t g_ioctlTable[] = {
    {MI_VENC_IOCTL_CreateChn, sizeof(MI_VENC_CreateChn_t)},
    {MI_VENC_IOCTL_DupChn, sizeof(MI_VENC_CreateChn_t)},
    {MI_VENC_IOCTL_DestroyChn, sizeof(MI_VENC_DestoryChn_t)},
    {MI_VENC_IOCTL_ResetChn, sizeof(MI_VENC_ResetChn_t)},
    {MI_VENC_IOCTL_StartRecvPic, sizeof(MI_VENC_StartRecvPic_t)},
    {MI_VENC_IOCTL_StartRecvPicEx, sizeof(MI_VENC_StartRecvPicEx_t)},
    {MI_VENC_IOCTL_StopRecvPic, sizeof(MI_VENC_StopRecvPic_t)},
    {MI_VENC_IOCTL_Query, sizeof(MI_VENC_Query_t)},
    {MI_VENC_IOCTL_SetChnAttr, sizeof(MI_VENC_SetChnAttr_t)},
    {MI_VENC_IOCTL_GetChnAttr, sizeof(MI_VENC_GetChnAttr_t)},
    {MI_VENC_IOCTL_GetStream, sizeof(MI_VENC_GetStream_t)},
    {MI_VENC_IOCTL_ReleaseStream, sizeof(MI_VENC_ReleaseStream_t)},
    {MI_VENC_IOCTL_InsertUserData, sizeof(MI_VENC_InsertUserData_t)},
    {MI_VENC_IOCTL_SetMaxStreamCnt, sizeof(MI_VENC_SetMaxStreamCnt_t)},
    {MI_VENC_IOCTL_GetMaxStreamCnt, sizeof(MI_VENC_GetMaxStreamCnt_t)},
    {MI_VENC_IOCTL_RequestIdr, sizeof(MI_VENC_RequestIdr_t)},
    {MI_VENC_IOCTL_GetPollData, sizeof(MI_VENC_GetPollData_t)},
    {MI_VENC_IOCTL_PutPollData, sizeof(MI_VENC_PutPollData_t)},
    {MI_VENC_IOCTL_SetRoiCfg, sizeof(MI_VENC_SetRoiCfg_t)},
    {MI_VENC_IOCTL_GetRoiCfg, sizeof(MI_VENC_GetRoiCfg_t)},
    {MI_VENC_IOCTL_SetRoiBgFrameRate, sizeof(MI_VENC_SetRoiBgFrameRate_t)},
    {MI_VENC_IOCTL_GetRoiBgFrameRate, sizeof(MI_VENC_GetRoiBgFrameRate_t)},
    {MI_VENC_IOCTL_SetH264SliceSplit, sizeof(MI_VENC_SetH264SliceSplit_t)},
    {MI_VENC_IOCTL_GetH264SliceSplit, sizeof(MI_VENC_GetH264SliceSplit_t)},
    {MI_VENC_IOCTL_SetH264Trans, sizeof(MI_VENC_SetH264Trans_t)},
    {MI_VENC_IOCTL_GetH264Trans, sizeof(MI_VENC_GetH264Trans_t)},
    {MI_VENC_IOCTL_SetH264Entropy, sizeof(MI_VENC_SetH264Entropy_t)},
    {MI_VENC_IOCTL_GetH264Entropy, sizeof(MI_VENC_GetH264Entropy_t)},
    {MI_VENC_IOCTL_SetH264Dblk, sizeof(MI_VENC_SetH264Dblk_t)},
    {MI_VENC_IOCTL_GetH264Dblk, sizeof(MI_VENC_GetH264Dblk_t)},
    {MI_VENC_IOCTL_SetH264Vui, sizeof(MI_VENC_SetH264Vui_t)},
    {MI_VENC_IOCTL_GetH264Vui, sizeof(MI_VENC_GetH264Vui_t)},
    {MI_VENC_IOCTL_SetH265SliceSplit, sizeof(MI_VENC_SetH265SliceSplit_t)},
    {MI_VENC_IOCTL_GetH265SliceSplit, sizeof(MI_VENC_GetH265SliceSplit_t)},
    {MI_VENC_IOCTL_SetH265Trans, sizeof(MI_VENC_SetH265Trans_t)},
    {MI_VENC_IOCTL_GetH265Trans, sizeof(MI_VENC_GetH265Trans_t)},
    {MI_VENC_IOCTL_SetH265Dblk, sizeof(MI_VENC_SetH265Dblk_t)},
    {MI_VENC_IOCTL_GetH265Dblk, sizeof(MI_VENC_GetH265Dblk_t)},
    {MI_VENC_IOCTL_SetH265Vui, sizeof(MI_VENC_SetH265Vui_t)},
    {MI_VENC_IOCTL_GetH265Vui, sizeof(MI_VENC_GetH265Vui_t)},
    {MI_VENC_IOCTL_SetJpegParam, sizeof(MI_VENC_SetJpegParam_t)},
    {MI_VENC_IOCTL_GetJpegParam, sizeof(MI_VENC_GetJpegParam_t)},
    {MI_VENC_IOCTL_SetRcParam, sizeof(MI_VENC_SetRcParam_t)},
    {MI_VENC_IOCTL_GetRcParam, sizeof(MI_VENC_GetRcParam_t)},
    {MI_VENC_IOCTL_SetRefParam, sizeof(MI_VENC_SetRefParam_t)},
    {MI_VENC_IOCTL_GetRefParam, sizeof(MI_VENC_GetRefParam_t)},
    {MI_VENC_IOCTL_GetCrop, sizeof(MI_VENC_GetCrop_t)},
    {MI_VENC_IOCTL_SetCrop, sizeof(MI_VENC_SetCrop_t)},
    {MI_VENC_IOCTL_SetFrameLostStrategy, sizeof(MI_VENC_SetFrameLostStrategy_t)},
    {MI_VENC_IOCTL_GetFrameLostStrategy, sizeof(MI_VENC_GetFrameLostStrategy_t)},
    {MI_VENC_IOCTL_SetSuperFrameCfg, sizeof(MI_VENC_SetSuperFrameCfg_t)},
    {MI_VENC_IOCTL_GetSuperFrameCfg, sizeof(MI_VENC_GetSuperFrameCfg_t)},
    {MI_VENC_IOCTL_SetRcPriority, sizeof(MI_VENC_SetRcPriority_t)},
    {MI_VENC_IOCTL_GetRcPriority, sizeof(MI_VENC_GetRcPriority_t)},
    {MI_VENC_IOCTL_GetRingPoolHandle, sizeof(MI_VENC_RingPoolGetHandle_t)},
    {MI_VENC_IOCTL_RingPoolGetRingPoolInfo, sizeof(MI_VENC_RingPoolGetInfo_t)},
    {MI_VENC_IOCTL_RingPoolGetFreeSpace, 0},
    {MI_VENC_IOCTL_RingPoolGetHeadRecord, sizeof(MI_VENC_RingPoolGetHeadRecord_t)},
    {MI_VENC_IOCTL_RingPoolAppendTailRecord, 0},
    {MI_VENC_IOCTL_RingPoolUnFinishTailRecord, 0},
    {MI_VENC_IOCTL_RingPoolReleaseHeadRecord, sizeof(MI_VENC_RingPoolReleaseHeadRecord_t)},
    {MI_VENC_IOCTL_SetInputSourceConfig, sizeof(MI_VENC_SetInputSourceConfig_t)},
    {MI_VENC_IOCTL_AllocCustomMaps, sizeof(MI_VENC_CustomMaps_t)},
    {MI_VENC_IOCTL_GetAsyncCustomMap, sizeof(MI_VENC_CustomMap_t)},
    {MI_VENC_IOCTL_ApplyCustomMap, sizeof(MI_VENC_CustomMap_t)},
    {MI_VENC_IOCTL_SetAdvCustRcAttr, sizeof(MI_VENC_SetAdvCustRcAttr_t)},
    {MI_VENC_IOCTL_GetLastHistoStaticInfo, sizeof(MI_VENC_GetLastHistoStaticInfo_t)},
    {MI_VENC_IOCTL_SetIntraRefresh, sizeof(MI_VENC_SetIntraRefresh_t)},
    {MI_VENC_IOCTL_GetIntraRefresh, sizeof(MI_VENC_GetIntraRefresh_t)},
    {MI_VENC_IOCTL_ReleaseFrame, sizeof(MI_VENC_RingPoolGetHandle_t)},
    {MI_VENC_IOCTL_SetOutputPortParam, sizeof(MI_VENC_IOCTL_OutputPortParam_t)},
    {MI_VENC_IOCTL_GetOutputPortParam, sizeof(MI_VENC_IOCTL_OutputPortParam_t)},
    {MI_VENC_IOCTL_EnableOutputPort, sizeof(MI_VENC_IOCTL_DevChnPortId_t)},
    {MI_VENC_IOCTL_DisableOutputPort, sizeof(MI_VENC_IOCTL_DevChnPortId_t)},
    {MI_VENC_IOCTL_SetDeBreathCfg, sizeof(MI_VENC_IOCTL_DeBreathCfg_t)},
    {MI_VENC_IOCTL_GetDeBreathCfg, sizeof(MI_VENC_IOCTL_DeBreathCfg_t)},
    {MI_VENC_IOCTL_InitDev, sizeof(MI_VENC_CreateDev_t)},
    {MI_VENC_IOCTL_DeInitDev, sizeof(MI_VENC_DestroyDev_t)},
};

MI_MODULE_IOCTL_DEFINE(venc, E_MI_MODULE_ID_VENC, mi_vencApiCallRwsem, g_ioctlTable, MI_VENC_IOCTL_ProcessInit, MI_VENC_IOCTL_ProcessExit,
                       MI_VENC_IOCTL_Insmod, MI_VENC_IOCTL_Rmmod, NULL, NULL, NULL, NULL);
