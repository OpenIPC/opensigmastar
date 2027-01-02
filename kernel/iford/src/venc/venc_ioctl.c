#include <linux/string.h>
#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "internal/kernel/mi_common_internal.h"
#include "internal/kernel/mi_device.h"
#include "internal/kernel/mi_print.h"
#include "common/mi_common_process.h"
#include "mi_sys_datatype.h"
#include "mi_venc_datatype.h"
#include "sys/mi_sys_internal_rel.h"
#include "sys/mi_sys_internal.h"
#include "internal/kernel/mi_module_ioctl.h"
#include "venc_ioctl.h"
#include "mi_venc_impl.h"
#include "mi_venc_core.h"

static MI_S32 MI_VENC_IOCTL_CreateChn(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_VENC_IOCTL_DupChn(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_VENC_IOCTL_DestroyChn(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_VENC_IOCTL_StopRecvPic(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_VENC_IOCTL_InitDev(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_VENC_IOCTL_DeInitDev(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_VENC_IOCTL_FreeResource(MI_COMMON_ResourceInfo_t *pstResInfo);
static void MI_VENC_IOCTL_ProcessInit(MI_COMMON_Client_t *client);

MI_BOOL IS_PRINT_MATCH_venc(int level, const char *file, const char *func);

#define MI_PRINT_MATCH IS_PRINT_MATCH_venc

#define MI_VENC_RES_KEY_INIT 0
#define MI_VENC_RES_KEY_DEV  1
#define MI_VENC_RES_KEY_CHN  2
#define MI_VENC_RES_KEY_USER 3 /* asked for a channel that another process created, nothing to destroy */

#define MI_VENC_RES_KEY(func, val) (((MI_U64)(val) << 32) | (func))

#define MI_VENC_BUILD_TIME "2025-05-09_21-20-48"

static CamOsRwsem_t mi_vencApiCallRwsem;

#define RINGPOOL_WAIT_SLICE_MS 10

static void _AUTO_LOCK_VENC(MI_DEVICE_Context_t *env)
{
    AUTO_LOCK(env, mi_vencApiCallRwsem);
}

/* what the process still holds of the channel: custom maps, streams, the running encoder */
static void _MI_VENC_IOCTL_ReleaseChnOfPid(MI_U32 u32Dev, MI_U32 u32Chn, MI_S32 s32Pid)
{
    MI_VENC_CORE_ChnRes_t *pMVar1;
    MI_S32 MVar2;
    MI_U8 MVar4;
    MI_VENC_Stream_t stStream;

    pMVar1 = MI_VENC_CORE_GetChnResHandle(u32Dev,u32Chn);
    if (pMVar1 != NULL)
    {
        if (pMVar1->s32Pid[2] == s32Pid)
        {
            pMVar1->stCustMap[0].eState = E_MI_VENC_CUSTOM_MAP_BUFSTATE_IDLE;
            pMVar1->stCustMap[1].eState = E_MI_VENC_CUSTOM_MAP_BUFSTATE_IDLE;
            pMVar1->s32Pid[2] = 0;
        }
        if (pMVar1->s32Pid[1] == s32Pid)
        {
            CamOsMemset(&stStream,0,0x50);
            do
            {
                MVar2 = MI_VENC_IMPL_ReleaseFrame(u32Dev,u32Chn,(MI_HANDLE)(unsigned long)pMVar1->hRingPoolHandle);
                if (MVar2 != 0)
                    CamOsPrintf("\0015[MI_VENC] dev%u chn%u MI_VENC_IMPL_ReleaseFrame fail\n",u32Dev,u32Chn);
                MVar2 = g_mi_sys_internal_apis.mi_sys_RingPool_ReleaseHeadRecord (pMVar1->hRingPoolHandle,(MI_S16)u32Chn,0);
                if (MVar2 != 0)
                    CamOsPrintf("\0015[MI_VENC] dev%u chn%u mi_sys_RingPool_ReleaseHeadRecord fail\n",u32Dev ,u32Chn);
                MVar2 = MI_VENC_IMPL_ReleaseStream(u32Dev,u32Chn,&stStream);
                if (MVar2 != 0)
                    CamOsPrintf("\0015[MI_VENC] dev%u chn%u MI_VENC_IMPL_ReleaseStream fail\n",u32Dev,u32Chn) ;
                MVar4 = pMVar1->u8PidGetStreamCnt + 0xff;
                pMVar1->u8PidGetStreamCnt = MVar4;
            } while (MVar4 != 0);
            pMVar1->s32Pid[1] = 0;
        }
        if (pMVar1->s32Pid[0] == s32Pid)
        {
            MVar2 = MI_VENC_IMPL_StopRecvPic(u32Dev,u32Chn);
            if (MVar2 != 0)
                CamOsPrintf("\0015[MI_VENC] dev%u chn%u MI_VENC_IMPL_StopRecvPic fail\n",u32Dev,u32Chn);
            pMVar1->s32Pid[0] = 0;
        }
    }
}

static MI_BOOL _MI_VENC_IOCTL_HasChn(MI_U32 u32Type, MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_S32 s32Pid)
{
    return MI_COMMON_CheckResourceExist(E_MI_MODULE_ID_VENC, MI_VENC_RES_KEY(u32Type, (VeDev << 8) | VeChn), s32Pid) == MI_SUCCESS;
}

static MI_S32 MI_VENC_IOCTL_CreateChn(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 MVar1;
    u32 VeChn;
    int VeDev;
    MI_COMMON_ResourceInfo_t stResInfo;
    MI_VENC_CreateChn_t *pstCreateChn = ptr;

    VeDev = pstCreateChn->VeDev;
    VeChn = pstCreateChn->VeChn;
    _AUTO_LOCK_VENC(env);
    MVar1 = MI_VENC_IMPL_CreateChn(VeDev,VeChn,&pstCreateChn->stAttr);
    if ((MVar1 == 0) || (MVar1 == MI_ERR_VENC_EXIST))
    {
        memset(&stResInfo.u64Key,0,0x18);
        stResInfo.eModuleId = E_MI_MODULE_ID_VENC;
        stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_2;
        stResInfo.s32Pid = env->pstClient->pid;
        if (MVar1 == 0)
        {
            stResInfo.u64Key = MI_VENC_RES_KEY(MI_VENC_RES_KEY_USER, VeChn | VeDev << 8);
            while (_MI_VENC_IOCTL_HasChn(MI_VENC_RES_KEY_USER, VeDev, VeChn, stResInfo.s32Pid))
                MI_COMMON_DelResource(&stResInfo);
        }
        *(u32 *)&stResInfo.u64Key = 2;
        if (MVar1 != 0 && !_MI_VENC_IOCTL_HasChn(MI_VENC_RES_KEY_CHN, VeDev, VeChn, stResInfo.s32Pid))
            *(u32 *)&stResInfo.u64Key = MI_VENC_RES_KEY_USER;
        *(u32 *)((char *)&stResInfo.u64Key + 4) = VeChn | VeDev << 8;
        MI_COMMON_AddResource(&stResInfo);
    }
    return MVar1;
}

static MI_S32 MI_VENC_IOCTL_DupChn(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 MVar1;
    u32 VeChn;
    int VeDev;
    MI_COMMON_ResourceInfo_t stResInfo;
    MI_VENC_CreateChn_t *pstCreateChn = ptr;

    VeDev = pstCreateChn->VeDev;
    VeChn = pstCreateChn->VeChn;
    CamOsRwsemDownWrite(&mi_vencApiCallRwsem);
    env->pstRwsem = &mi_vencApiCallRwsem;
    env->bRwsem = 1;
    MVar1 = MI_VENC_IMPL_DupChn(VeDev,VeChn);
    if (MVar1 == 0)
    {
        memset(&stResInfo.u64Key,0,0x18);
        stResInfo.eModuleId = E_MI_MODULE_ID_VENC;
        stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_2;
        stResInfo.s32Pid = env->pstClient->pid;
        *(u32 *)&stResInfo.u64Key = 2;
        *(u32 *)((char *)&stResInfo.u64Key + 4) = VeChn | VeDev << 8;
        MI_COMMON_AddResource(&stResInfo);
    }
    return MVar1;
}

static MI_S32 MI_VENC_IOCTL_DestroyChn(MI_DEVICE_Context_t *env, void *ptr)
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
    if (!_MI_VENC_IOCTL_HasChn(MI_VENC_RES_KEY_CHN, VeDev, VeChn, stResInfo.s32Pid)
        && _MI_VENC_IOCTL_HasChn(MI_VENC_RES_KEY_USER, VeDev, VeChn, stResInfo.s32Pid))
    {
        /* the channel stays with the process that created it */
        _MI_VENC_IOCTL_ReleaseChnOfPid(VeDev, VeChn, stResInfo.s32Pid);
        stResInfo.u64Key = MI_VENC_RES_KEY(MI_VENC_RES_KEY_USER, (VeDev << 8) | VeChn);
        MI_COMMON_DelResource(&stResInfo);
        return MI_ERR_VENC_EXIST;
    }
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
        if (pstChnRes != NULL && pstChnRes->s32Pid[0] == 0) /* the first one started it */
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

static MI_S32 MI_VENC_IOCTL_ReleaseStream(MI_DEVICE_Context_t *env, void *ptr)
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

static MI_S32 MI_VENC_IOCTL_RingPoolGetRingPoolInfo(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_RingPoolGetInfo_t *pstParam = ptr;
    MI_SYS_RingPool_Record_t stRecord;
    MI_S32 s32Ret;

    _AUTO_LOCK_VENC(env);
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

static MI_S32 MI_VENC_IOCTL_RingPoolGetHeadRecord(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_RingPoolGetHeadRecord_t *pstParam = ptr;
    MI_SYS_RingPool_Record_t stRecord;
    MI_S32 s32Ret;

    _AUTO_LOCK_VENC(env);
    CamOsMemset(&stRecord, 0, sizeof(MI_SYS_RingPool_Record_t));
    s32Ret = g_mi_sys_internal_apis.mi_sys_RingPool_GetHeadRecordTimeout((MI_SYS_RINGPOOL_HANDLE)(unsigned long)pstParam->hHandle, pstParam->s32ChnId, &stRecord, TRUE,
                                                                         pstParam->u32MaxMsToWait);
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
        MI_VENC_IMPL_UpdateStatTimeInfo(pstParam->VeDev, pstParam->s32ChnId, E_MI_VENC_CHNOPS_GET_STREAM, 0);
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

static MI_S32 MI_VENC_IOCTL_RingPoolReleaseHeadRecord(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VENC_RingPoolReleaseHeadRecord_t *pstParam = ptr;

    _AUTO_LOCK_VENC(env);
    return g_mi_sys_internal_apis.mi_sys_RingPool_ReleaseHeadRecord((MI_SYS_RINGPOOL_HANDLE)(unsigned long)pstParam->hHandle, pstParam->s32ChnId, FALSE);
}

MI_S32 MI_VENC_IOCTL_SetInputSourceConfig(MI_DEVICE_Context_t *env, void *ptr)
{
    return MI_SUCCESS;
}

static MI_S32 MI_VENC_IOCTL_AllocCustomMaps(MI_DEVICE_Context_t *env, void *ptr)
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

static MI_S32 MI_VENC_IOCTL_GetLastHistoStaticInfo(MI_DEVICE_Context_t *env, void *ptr)
{
    return MI_VENC_IOCTL_SetInputSourceConfig(env, ptr);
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

static MI_S32 MI_VENC_IOCTL_StopRecvPic(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 MVar1;
    MI_VENC_CORE_ChnRes_t *pMVar2;
    MI_VENC_DEV VeDev;
    MI_VENC_CHN VeChn;

    VeDev = *(MI_VENC_DEV *)ptr;
    VeChn = *(MI_VENC_CHN *)((int)ptr + 4);
    _AUTO_LOCK_VENC(env);
    MVar1 = MI_VENC_IMPL_StopRecvPic(VeDev,VeChn);
    if ((MVar1 == 0) && (pMVar2 = MI_VENC_CORE_GetChnResHandle(VeDev,VeChn), pMVar2 != NULL))
        pMVar2->s32Pid[0] = 0;
    return MVar1;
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

static MI_S32 MI_VENC_IOCTL_InitDev(MI_DEVICE_Context_t *env, void *ptr)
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

static MI_S32 MI_VENC_IOCTL_DeInitDev(MI_DEVICE_Context_t *env, void *ptr)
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
    MI_S32 MVar2;
    u8 *puVar3;
    MI_COMMON_ProcessLevel_e MVar5;
    u32 uVar6;
    u32 v0;

    if (pstResInfo->eModuleId == E_MI_MODULE_ID_VENC)
    {
        MVar5 = pstResInfo->eProcessLevel;
        if (MVar5 == E_MI_COMMON_RESOURCE_LEVEL_2)
        {
            uVar6 = *(u32 *)((int)&pstResInfo->u64Key + 4);
            if ((int)pstResInfo->u64Key == MI_VENC_RES_KEY_USER)
                _MI_VENC_IOCTL_ReleaseChnOfPid((uVar6 & 0xffff) >> 8,uVar6 & 0xff,pstResInfo->s32Pid);
            else if ((int)pstResInfo->u64Key == 2)
            {
                v0 = (uVar6 & 0xffff) >> 8;
                uVar6 = uVar6 & 0xff;
                _MI_VENC_IOCTL_ReleaseChnOfPid(v0,uVar6,pstResInfo->s32Pid);
                MVar2 = MI_VENC_IMPL_DestroyChn(v0,uVar6);
                if (MVar2 != 0)
                    CamOsPrintf("\0015[MI_VENC] dev%u chn%u MI_VENC_IMPL_DestroyChn fail\n",v0,uVar6);
                CamOsPrintf("\0015[MI_VENC] DestroyChn: %d, %d\n",v0,uVar6);
            }
        }
        else if (MVar5 == E_MI_COMMON_RESOURCE_LEVEL_1)
        {
            uVar6 = *(u32 *)((int)&pstResInfo->u64Key + 4);
            if ((int)pstResInfo->u64Key == 1)
            {
                MVar2 = MI_VENC_IMPL_DeInitDev(uVar6);
                if (MVar2 != 0)
                    CamOsPrintf("\0015[MI_VENC] dev%u MI_VENC_IMPL_DeInitDev fail\n",uVar6);
                CamOsPrintf("\0015[MI_VENC] DestroyDevice: %d\n",uVar6);
            }
        }
        else if (MVar5 == E_MI_COMMON_RESOURCE_LEVEL_0)
        {
            if ((int)pstResInfo->u64Key == 0)
                MI_VENC_IMPL_DeInit();
            CamOsPrintf("\0015[MI_VENC] DeInit\n");
        }
        MI_COMMON_DelResource(pstResInfo);
        CamOsPrintf("\0015[MI_VENC] Free Resource Process\n");
        puVar3 = NULL;
    }
    else
        puVar3 = (u8 *)MI_ERR_VENC_ILLEGAL_PARAM;
    return (MI_S32)puVar3;
}

static void MI_VENC_IOCTL_ProcessExit(MI_COMMON_Client_t *client)
{
    CamOsPrintf("\0015client [%d] disconnected, module:%s\n", client->pid, client->pstDevice->name);
    MI_COMMON_ProcessExit(E_MI_MODULE_ID_VENC, client->pid, MI_VENC_IOCTL_FreeResource);
}

static void MI_VENC_IOCTL_Insmod(const char *name)
{
    MI_VENC_IMPL_Insmod();
    CamOsPrintf("module [%s] init %s\n",name,"2024-09-24_16-42-44");
}

static void MI_VENC_IOCTL_Rmmod(const char *name)
{
    MI_VENC_IMPL_Rmmod();
    CamOsPrintf("module [%s] deinit %s\n",name,"2024-09-24_16-42-44");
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

static MI_DEVICE_IoctlWrapper_t g_ioctlTable[78] = {
    {.ioctl_func = MI_VENC_IOCTL_CreateChn, .u32IoctlSize = 88},
    {.ioctl_func = MI_VENC_IOCTL_DupChn, .u32IoctlSize = 88},
    {.ioctl_func = MI_VENC_IOCTL_DestroyChn, .u32IoctlSize = 8},
    {.ioctl_func = MI_VENC_IOCTL_ResetChn, .u32IoctlSize = 8},
    {.ioctl_func = MI_VENC_IOCTL_StartRecvPic, .u32IoctlSize = 8},
    {.ioctl_func = MI_VENC_IOCTL_StartRecvPicEx, .u32IoctlSize = 12},
    {.ioctl_func = MI_VENC_IOCTL_StopRecvPic, .u32IoctlSize = 8},
    {.ioctl_func = MI_VENC_IOCTL_Query, .u32IoctlSize = 48},
    {.ioctl_func = MI_VENC_IOCTL_SetChnAttr, .u32IoctlSize = 88},
    {.ioctl_func = MI_VENC_IOCTL_GetChnAttr, .u32IoctlSize = 88},
    {.ioctl_func = MI_VENC_IOCTL_GetStream, .u32IoctlSize = 96},
    {.ioctl_func = MI_VENC_IOCTL_ReleaseStream, .u32IoctlSize = 88},
    {.ioctl_func = MI_VENC_IOCTL_InsertUserData, .u32IoctlSize = 16},
    {.ioctl_func = MI_VENC_IOCTL_SetMaxStreamCnt, .u32IoctlSize = 12},
    {.ioctl_func = MI_VENC_IOCTL_GetMaxStreamCnt, .u32IoctlSize = 12},
    {.ioctl_func = MI_VENC_IOCTL_RequestIdr, .u32IoctlSize = 12},
    {.ioctl_func = MI_VENC_IOCTL_GetPollData, .u32IoctlSize = 16},
    {.ioctl_func = MI_VENC_IOCTL_PutPollData, .u32IoctlSize = 8},
    {.ioctl_func = MI_VENC_IOCTL_SetRoiCfg, .u32IoctlSize = 36},
    {.ioctl_func = MI_VENC_IOCTL_GetRoiCfg, .u32IoctlSize = 40},
    {.ioctl_func = MI_VENC_IOCTL_SetRoiBgFrameRate, .u32IoctlSize = 16},
    {.ioctl_func = MI_VENC_IOCTL_GetRoiBgFrameRate, .u32IoctlSize = 16},
    {.ioctl_func = MI_VENC_IOCTL_SetH264SliceSplit, .u32IoctlSize = 16},
    {.ioctl_func = MI_VENC_IOCTL_GetH264SliceSplit, .u32IoctlSize = 16},
    {.ioctl_func = MI_VENC_IOCTL_SetH264Trans, .u32IoctlSize = 20},
    {.ioctl_func = MI_VENC_IOCTL_GetH264Trans, .u32IoctlSize = 20},
    {.ioctl_func = MI_VENC_IOCTL_SetH264Entropy, .u32IoctlSize = 16},
    {.ioctl_func = MI_VENC_IOCTL_GetH264Entropy, .u32IoctlSize = 16},
    {.ioctl_func = MI_VENC_IOCTL_SetH264Dblk, .u32IoctlSize = 20},
    {.ioctl_func = MI_VENC_IOCTL_GetH264Dblk, .u32IoctlSize = 20},
    {.ioctl_func = MI_VENC_IOCTL_SetH264Vui, .u32IoctlSize = 36},
    {.ioctl_func = MI_VENC_IOCTL_GetH264Vui, .u32IoctlSize = 36},
    {.ioctl_func = MI_VENC_IOCTL_SetH265SliceSplit, .u32IoctlSize = 16},
    {.ioctl_func = MI_VENC_IOCTL_GetH265SliceSplit, .u32IoctlSize = 16},
    {.ioctl_func = MI_VENC_IOCTL_SetH265Trans, .u32IoctlSize = 20},
    {.ioctl_func = MI_VENC_IOCTL_GetH265Trans, .u32IoctlSize = 20},
    {.ioctl_func = MI_VENC_IOCTL_SetH265Dblk, .u32IoctlSize = 20},
    {.ioctl_func = MI_VENC_IOCTL_GetH265Dblk, .u32IoctlSize = 20},
    {.ioctl_func = MI_VENC_IOCTL_SetH265Vui, .u32IoctlSize = 36},
    {.ioctl_func = MI_VENC_IOCTL_GetH265Vui, .u32IoctlSize = 36},
    {.ioctl_func = MI_VENC_IOCTL_SetJpegParam, .u32IoctlSize = 144},
    {.ioctl_func = MI_VENC_IOCTL_GetJpegParam, .u32IoctlSize = 144},
    {.ioctl_func = MI_VENC_IOCTL_SetRcParam, .u32IoctlSize = 68},
    {.ioctl_func = MI_VENC_IOCTL_GetRcParam, .u32IoctlSize = 68},
    {.ioctl_func = MI_VENC_IOCTL_SetRefParam, .u32IoctlSize = 20},
    {.ioctl_func = MI_VENC_IOCTL_GetRefParam, .u32IoctlSize = 20},
    {.ioctl_func = MI_VENC_IOCTL_GetCrop, .u32IoctlSize = 28},
    {.ioctl_func = MI_VENC_IOCTL_SetCrop, .u32IoctlSize = 28},
    {.ioctl_func = MI_VENC_IOCTL_SetFrameLostStrategy, .u32IoctlSize = 24},
    {.ioctl_func = MI_VENC_IOCTL_GetFrameLostStrategy, .u32IoctlSize = 24},
    {.ioctl_func = MI_VENC_IOCTL_SetSuperFrameCfg, .u32IoctlSize = 24},
    {.ioctl_func = MI_VENC_IOCTL_GetSuperFrameCfg, .u32IoctlSize = 24},
    {.ioctl_func = MI_VENC_IOCTL_SetRcPriority, .u32IoctlSize = 12},
    {.ioctl_func = MI_VENC_IOCTL_GetRcPriority, .u32IoctlSize = 12},
    {.ioctl_func = MI_VENC_IOCTL_GetRingPoolHandle, .u32IoctlSize = 16},
    {.ioctl_func = MI_VENC_IOCTL_RingPoolGetRingPoolInfo, .u32IoctlSize = 24},
    {.ioctl_func = MI_VENC_IOCTL_RingPoolGetFreeSpace},
    {.ioctl_func = MI_VENC_IOCTL_RingPoolGetHeadRecord, .u32IoctlSize = 80},
    {.ioctl_func = MI_VENC_IOCTL_RingPoolAppendTailRecord},
    {.ioctl_func = MI_VENC_IOCTL_RingPoolUnFinishTailRecord},
    {.ioctl_func = MI_VENC_IOCTL_RingPoolReleaseHeadRecord, .u32IoctlSize = 16},
    {.ioctl_func = MI_VENC_IOCTL_SetInputSourceConfig, .u32IoctlSize = 12},
    {.ioctl_func = MI_VENC_IOCTL_AllocCustomMaps, .u32IoctlSize = 40},
    {.ioctl_func = MI_VENC_IOCTL_GetAsyncCustomMap, .u32IoctlSize = 16},
    {.ioctl_func = MI_VENC_IOCTL_ApplyCustomMap, .u32IoctlSize = 16},
    {.ioctl_func = MI_VENC_IOCTL_SetAdvCustRcAttr, .u32IoctlSize = 12},
    {.ioctl_func = MI_VENC_IOCTL_GetLastHistoStaticInfo, .u32IoctlSize = 56},
    {.ioctl_func = MI_VENC_IOCTL_SetIntraRefresh, .u32IoctlSize = 20},
    {.ioctl_func = MI_VENC_IOCTL_GetIntraRefresh, .u32IoctlSize = 20},
    {.ioctl_func = MI_VENC_IOCTL_ReleaseFrame, .u32IoctlSize = 16},
    {.ioctl_func = MI_VENC_IOCTL_SetOutputPortParam, .u32IoctlSize = 20},
    {.ioctl_func = MI_VENC_IOCTL_GetOutputPortParam, .u32IoctlSize = 20},
    {.ioctl_func = MI_VENC_IOCTL_EnableOutputPort, .u32IoctlSize = 12},
    {.ioctl_func = MI_VENC_IOCTL_DisableOutputPort, .u32IoctlSize = 12},
    {.ioctl_func = MI_VENC_IOCTL_SetDeBreathCfg, .u32IoctlSize = 12},
    {.ioctl_func = MI_VENC_IOCTL_GetDeBreathCfg, .u32IoctlSize = 12},
    {.ioctl_func = MI_VENC_IOCTL_InitDev, .u32IoctlSize = 12},
    {.ioctl_func = MI_VENC_IOCTL_DeInitDev, .u32IoctlSize = 4},
};

MI_MODULE_IOCTL_DEFINE(venc, E_MI_MODULE_ID_VENC, mi_vencApiCallRwsem, g_ioctlTable, MI_VENC_IOCTL_ProcessInit, MI_VENC_IOCTL_ProcessExit,
                       MI_VENC_IOCTL_Insmod, MI_VENC_IOCTL_Rmmod, NULL, NULL, NULL, NULL);
