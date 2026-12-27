#include <linux/string.h>
#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_common_internal.h"
#include "mi_device.h"
#include "mi_print.h"
#include "mi_common_process.h"
#include "mi_sys_datatype.h"
#include "mi_vdf_share_datatype.h"
#include "mhal_cmdq.h"
#include "mi_sys_internal_rel.h"
#include "mi_sys_internal.h"
#include "vdf_ioctl.h"
#include "mi_vdf_impl.h"
#include "vdf_macros.h"

#define MI_VDF_RES_KEY_INIT 0
#define MI_VDF_RES_KEY_DEV  1
#define MI_VDF_RES_KEY_CHN  2

#define MI_VDF_RES_KEY(func, val)     (((MI_U64)(val) << 32) | (func))
#define MI_VDF_RES_CHN(DevId, ChnId)  (((DevId) << 8) | (ChnId))

static CamOsRwsem_t mi_vdfApiCallRwsem;

MI_S32 MI_VDF_IOCTL_RegisterDev(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VDF_RegisterDev_t *pstRegisterDev = ptr;
    MI_COMMON_PROCESS_ResourceInfo_t stResInfo;

    memset(&stResInfo, 0, sizeof(MI_COMMON_PROCESS_ResourceInfo_t));
    AUTO_LOCK(env, mi_vdfApiCallRwsem);
    s32Ret = MI_VDF_IMPL_CreateDev(pstRegisterDev->u32DevId, &pstRegisterDev->stDebugShareMma);
    if (s32Ret == MI_SUCCESS)
    {
        stResInfo.eModuleId     = E_MI_MODULE_ID_VDF;
        stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_1;
        stResInfo.s32Pid        = env->pstClient->pid;
        stResInfo.u64Key        = MI_VDF_RES_KEY(MI_VDF_RES_KEY_DEV, pstRegisterDev->u32DevId);
        stResInfo.pPrivateData  = NULL;
        stResInfo.u32DataSize   = 0;
        MI_COMMON_PROCESS_AddResource(&stResInfo);
    }
    return s32Ret;
}

MI_S32 MI_VDF_IOCTL_UnRegisterDev(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VDF_UnRegisterDev_t *pstUnRegisterDev = ptr;
    MI_COMMON_PROCESS_ResourceInfo_t stResInfo;

    memset(&stResInfo, 0, sizeof(MI_COMMON_PROCESS_ResourceInfo_t));
    AUTO_LOCK(env, mi_vdfApiCallRwsem);
    stResInfo.eModuleId     = E_MI_MODULE_ID_VDF;
    stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_1;
    stResInfo.s32Pid        = env->pstClient->pid;
    stResInfo.u64Key        = MI_VDF_RES_KEY(MI_VDF_RES_KEY_DEV, pstUnRegisterDev->u32DevId);
    stResInfo.pPrivateData  = NULL;
    stResInfo.u32DataSize   = 0;
    s32Ret                  = MI_COMMON_PROCESS_DelResource(&stResInfo);
    if (s32Ret == MI_SUCCESS)
    {
        s32Ret = MI_VDF_IMPL_DestroyDev(pstUnRegisterDev->u32DevId);
        if (s32Ret != MI_SUCCESS)
        {
            MI_COMMON_PROCESS_AddResource(&stResInfo);
        }
    }
    return s32Ret;
}

MI_S32 MI_VDF_IOCTL_CreateChn(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VDF_CreateChn_t *pstCreateChn = ptr;

    AUTO_LOCK(env, mi_vdfApiCallRwsem);
    s32Ret = MI_VDF_IMPL_CreateChn(pstCreateChn->u32DevId, pstCreateChn->u32ChnId, &pstCreateChn->stInputPortAttr,
                                   &pstCreateChn->stOutputPortAttr);
    if (s32Ret == MI_SUCCESS)
    {
        MI_U32 u32KeyVal;
        MI_COMMON_PROCESS_ResourceInfo_t stResInfo;

        memset(&stResInfo, 0, sizeof(MI_COMMON_PROCESS_ResourceInfo_t));
        stResInfo.eModuleId     = E_MI_MODULE_ID_VDF;
        stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_2;
        stResInfo.s32Pid        = env->pstClient->pid;
        u32KeyVal               = MI_VDF_RES_CHN(pstCreateChn->u32DevId, pstCreateChn->u32ChnId);
        stResInfo.u64Key        = MI_VDF_RES_KEY(MI_VDF_RES_KEY_CHN, u32KeyVal);
        stResInfo.pPrivateData  = NULL;
        stResInfo.u32DataSize   = 0;
        MI_COMMON_PROCESS_AddResource(&stResInfo);
    }
    return s32Ret;
}

MI_S32 MI_VDF_IOCTL_MapBufToUser(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VDF_MapBufToUser_t *pstMapBufToUser = ptr;

    s32Ret = MI_VDF_IMPL_MapBufToUser(pstMapBufToUser->u32DevId, pstMapBufToUser->u32ChnId, &pstMapBufToUser->stInBufInfo,
                                      &pstMapBufToUser->stOutBufInfo);
    return s32Ret;
}

MI_S32 MI_VDF_IOCTL_UnMapBufToUser(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VDF_UnMapBufToUser_t *pstUnMapBufToUser = ptr;

    s32Ret = MI_VDF_IMPL_UnMapBufToUser(pstUnMapBufToUser->u32DevId, pstUnMapBufToUser->u32ChnId, pstUnMapBufToUser->bDrop);
    return s32Ret;
}

MI_S32 MI_VDF_IOCTL_StartChn(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VDF_StartChn_t *pstStartChn = ptr;

    AUTO_LOCK(env, mi_vdfApiCallRwsem);
    s32Ret = MI_VDF_IMPL_StartChn(pstStartChn->u32DevId, pstStartChn->u32ChnId, &pstStartChn->stBufExtraConf);
    return s32Ret;
}

MI_S32 MI_VDF_IOCTL_StopChn(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VDF_StopChn_t *pstStopChn = ptr;

    AUTO_LOCK(env, mi_vdfApiCallRwsem);
    s32Ret = MI_VDF_IMPL_StopChn(pstStopChn->u32DevId, pstStopChn->u32ChnId, TRUE);
    return s32Ret;
}

MI_S32 MI_VDF_IOCTL_DropBuf(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VDF_DropBuf_t *pstDropBuf = ptr;

    s32Ret = MI_VDF_IMPL_DropBuf(pstDropBuf->u32DevId, pstDropBuf->u32ChnId);
    return s32Ret;
}

MI_S32 MI_VDF_IOCTL_DestroyChn(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VDF_DestroyChn_t *pstDestroyChn = ptr;
    MI_COMMON_PROCESS_ResourceInfo_t stResInfo;
    MI_U32 u32KeyVal;

    memset(&stResInfo, 0, sizeof(MI_COMMON_PROCESS_ResourceInfo_t));
    AUTO_LOCK(env, mi_vdfApiCallRwsem);
    stResInfo.eModuleId     = E_MI_MODULE_ID_VDF;
    stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_2;
    stResInfo.s32Pid        = env->pstClient->pid;
    u32KeyVal               = MI_VDF_RES_CHN(pstDestroyChn->u32DevId, pstDestroyChn->u32ChnId);
    stResInfo.u64Key        = MI_VDF_RES_KEY(MI_VDF_RES_KEY_CHN, u32KeyVal);
    stResInfo.pPrivateData  = NULL;
    stResInfo.u32DataSize   = 0;
    s32Ret                  = MI_COMMON_PROCESS_DelResource(&stResInfo);
    if (s32Ret == MI_SUCCESS)
    {
        s32Ret = MI_VDF_IMPL_DestroyChn(pstDestroyChn->u32DevId, pstDestroyChn->u32ChnId);
        if (s32Ret != MI_SUCCESS)
        {
            MI_COMMON_PROCESS_AddResource(&stResInfo);
        }
    }
    return s32Ret;
}

static MI_DEVICE_IoctlWrapper_t g_ioctlTable[] = {
    {MI_VDF_IOCTL_RegisterDev, sizeof(MI_VDF_RegisterDev_t)},
    {MI_VDF_IOCTL_UnRegisterDev, sizeof(MI_VDF_UnRegisterDev_t)},
    {MI_VDF_IOCTL_CreateChn, sizeof(MI_VDF_CreateChn_t)},
    {MI_VDF_IOCTL_MapBufToUser, sizeof(MI_VDF_MapBufToUser_t)},
    {MI_VDF_IOCTL_UnMapBufToUser, sizeof(MI_VDF_UnMapBufToUser_t)},
    {MI_VDF_IOCTL_StartChn, sizeof(MI_VDF_StartChn_t)},
    {MI_VDF_IOCTL_StopChn, sizeof(MI_VDF_StopChn_t)},
    {MI_VDF_IOCTL_DestroyChn, sizeof(MI_VDF_DestroyChn_t)},
    {MI_VDF_IOCTL_DropBuf, sizeof(MI_VDF_DropBuf_t)},
};

static void MI_VDF_IOCTL_Insmod(const char *name)
{
    CamOsPrintf("module [%s] init\n", name);
}

static void MI_VDF_IOCTL_Rmmod(const char *name)
{
    CamOsPrintf("module [%s] exit\n", name);
}

static MI_S32 MI_VDF_IOCTL_FreeResource(MI_COMMON_PROCESS_ResourceInfo_t *pstResInfo)
{
    MI_U32 u32ChnId;
    MI_U32 u32DevId;

    if (pstResInfo->eModuleId != E_MI_MODULE_ID_VDF)
        return -1;

    if (pstResInfo->eProcessLevel == E_MI_COMMON_RESOURCE_LEVEL_2)
    {
        MI_U32 u32KeyType = (MI_U32)pstResInfo->u64Key;
        if (u32KeyType == MI_VDF_RES_KEY_CHN)
        {
            u32DevId = ((MI_U32)(pstResInfo->u64Key >> 32) >> 8) & 0xff;
            u32ChnId = (MI_U32)(pstResInfo->u64Key >> 32) & 0xff;
            MI_VDF_IMPL_StopChn(u32DevId, u32ChnId, FALSE);
            MI_VDF_IMPL_DestroyChn(u32DevId, u32ChnId);
        }
    }
    else if (pstResInfo->eProcessLevel == E_MI_COMMON_RESOURCE_LEVEL_1)
    {
        MI_U32 u32KeyType = (MI_U32)pstResInfo->u64Key;
        if (u32KeyType == MI_VDF_RES_KEY_DEV)
        {
            u32DevId = (MI_U32)(pstResInfo->u64Key >> 32);
            MI_VDF_IMPL_DestroyDev(u32DevId);
            CamOsPrintf("\0015[MI_VDF] UnRegisterDev\n");
        }
    }
    else if (pstResInfo->eProcessLevel == E_MI_COMMON_RESOURCE_LEVEL_0)
    {
        MI_U32 u32KeyType = (MI_U32)pstResInfo->u64Key;
        if (u32KeyType == MI_VDF_RES_KEY_INIT)
            MI_VDF_IMPL_DeInit();
        CamOsPrintf("\0015[MI_VDF] DeInit\n");
    }
    CamOsPrintf("\0015[MI_VDF] Free Resource Process %d, %llx\n", pstResInfo->eProcessLevel, pstResInfo->u64Key);
    MI_COMMON_PROCESS_DelResource(pstResInfo);
    return MI_SUCCESS;
}

static void MI_VDF_IOCTL_ProcessInit(MI_COMMON_Client_t *client)
{
    MI_COMMON_PROCESS_ResourceInfo_t stResInfo;

    memset(&stResInfo, 0, sizeof(MI_COMMON_PROCESS_ResourceInfo_t));
    CamOsPrintf("\0015client [%d] connected, module:%s\n", client->pid, client->pstDevice->name);
    if (MI_VDF_IMPL_Init() != MI_SUCCESS)
    {
        return;
    }
    stResInfo.eModuleId     = E_MI_MODULE_ID_VDF;
    stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_0;
    stResInfo.s32Pid        = client->pid;
    stResInfo.u64Key        = MI_VDF_RES_KEY(MI_VDF_RES_KEY_INIT, 0);
    stResInfo.pPrivateData  = NULL;
    stResInfo.u32DataSize   = 0;
    if (MI_COMMON_PROCESS_AddResource(&stResInfo) != MI_SUCCESS)
    {
        MI_VDF_IMPL_DeInit();
    }
}

static void MI_VDF_IOCTL_ProcessExit(MI_COMMON_Client_t *client)
{
    CamOsPrintf("\0015client [%d] disconnected, module:%s\n", client->pid, client->pstDevice->name);
    MI_COMMON_PROCESS_Exit(E_MI_MODULE_ID_VDF, client->pid, MI_VDF_IOCTL_FreeResource);
}

MI_MODULE_IOCTL_DEFINE(vdf, E_MI_MODULE_ID_VDF, mi_vdfApiCallRwsem, g_ioctlTable, MI_VDF_IOCTL_ProcessInit, MI_VDF_IOCTL_ProcessExit,
                       MI_VDF_IOCTL_Insmod, MI_VDF_IOCTL_Rmmod, NULL, NULL, NULL, NULL);
