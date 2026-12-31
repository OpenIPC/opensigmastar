#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "internal/kernel/mi_common_internal.h"
#include "internal/kernel/mi_device.h"
#include "internal/kernel/mi_print.h"
#include "common/mi_common_process.h"
#include "mi_sys_datatype.h"
#include "mi_scl_datatype.h"
#include "sys/mi_sys_internal_rel.h"
#include "sys/mi_sys_internal.h"
#include "scl_ioctl.h"
#include "mi_scl_impl.h"
#include "internal/kernel/mi_module_ioctl.h"

MI_BOOL IS_PRINT_MATCH_scl(int level, const char *file, const char *func);

#define MI_PRINT_MATCH IS_PRINT_MATCH_scl

#define MI_SCL_RES_KEY_INIT 0
#define MI_SCL_RES_KEY_DEV  1
#define MI_SCL_RES_KEY_CHN  2

#define MI_SCL_RES_KEY(func, val) (((MI_U64)(val) << 32) | (func))

CamOsRwsem_t mi_sclApiCallRwsem;

MI_S32 MI_SCL_IOCTL_CreateDevice(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_SCL_IoctlDevAttr_t *pstParam = ptr;
    MI_SCL_DEV DevId                = pstParam->DevId;
    MI_SCL_DevAttr_t *pstDevAttr    = &pstParam->stDevAttr;
    MI_S32 s32Ret;
    MI_COMMON_ResourceInfo_t stResInfo;

    AUTO_LOCK(env, mi_sclApiCallRwsem);
    s32Ret = MI_SCL_IMPL_CreateDevice(DevId, pstDevAttr);
    if (s32Ret == MI_SUCCESS)
    {
        CamOsMemset(&stResInfo, 0, sizeof(MI_COMMON_ResourceInfo_t));
        stResInfo.eModuleId     = E_MI_MODULE_ID_SCL;
        stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_1;
        stResInfo.s32Pid        = env->pstClient->pid;
        stResInfo.u64Key        = MI_SCL_RES_KEY(MI_SCL_RES_KEY_DEV, DevId);
        stResInfo.pPrivateData  = NULL;
        stResInfo.u32DataSize   = 0;
        MI_COMMON_AddResource(&stResInfo);
    }
    return s32Ret;
}

MI_S32 MI_SCL_IOCTL_DestoryDevice(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_SCL_DEV DevId = *(MI_SCL_DEV *)ptr;
    MI_S32 s32Ret;
    MI_COMMON_ResourceInfo_t stResInfo;

    CamOsMemset(&stResInfo, 0, sizeof(MI_COMMON_ResourceInfo_t));
    AUTO_LOCK(env, mi_sclApiCallRwsem);
    stResInfo.eModuleId     = E_MI_MODULE_ID_SCL;
    stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_1;
    stResInfo.s32Pid        = env->pstClient->pid;
    stResInfo.u64Key        = MI_SCL_RES_KEY(MI_SCL_RES_KEY_DEV, DevId);
    stResInfo.pPrivateData  = NULL;
    stResInfo.u32DataSize   = 0;
    s32Ret                  = MI_COMMON_DelResource(&stResInfo);
    if (s32Ret == MI_SUCCESS)
    {
        s32Ret = MI_SCL_IMPL_DestroyDevice(DevId);
        if (s32Ret != MI_SUCCESS)
        {
            MI_COMMON_AddResource(&stResInfo);
        }
    }
    return s32Ret;
}

MI_S32 MI_SCL_IOCTL_CreateChannel(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_SCL_IoctlChnAttr_t *pstParam = ptr;
    MI_S32 s32Ret;
    MI_U32 u32KeyVal;
    MI_COMMON_ResourceInfo_t stResInfo;

    AUTO_LOCK(env, mi_sclApiCallRwsem);
    s32Ret = MI_SCL_IMPL_CreateChannel(pstParam->DevId, pstParam->ChnId, &pstParam->stChAttr);
    if (s32Ret == MI_SUCCESS)
    {
        CamOsMemset(&stResInfo, 0, sizeof(MI_COMMON_ResourceInfo_t));
        stResInfo.eModuleId     = E_MI_MODULE_ID_SCL;
        stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_2;
        stResInfo.s32Pid        = env->pstClient->pid;
        u32KeyVal               = (pstParam->DevId << 8) | pstParam->ChnId;
        stResInfo.u64Key        = MI_SCL_RES_KEY(MI_SCL_RES_KEY_CHN, u32KeyVal);
        stResInfo.pPrivateData  = NULL;
        stResInfo.u32DataSize   = 0;
        MI_COMMON_AddResource(&stResInfo);
    }
    return s32Ret;
}

MI_S32 MI_SCL_IOCTL_DestroyChannel(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_SCL_IoctlDevChnId_t *pstParam = ptr;
    MI_S32 s32Ret;
    MI_U32 u32KeyVal;
    MI_COMMON_ResourceInfo_t stResInfo;

    CamOsMemset(&stResInfo, 0, sizeof(MI_COMMON_ResourceInfo_t));
    AUTO_LOCK(env, mi_sclApiCallRwsem);
    stResInfo.eModuleId     = E_MI_MODULE_ID_SCL;
    stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_2;
    stResInfo.s32Pid        = env->pstClient->pid;
    u32KeyVal               = (pstParam->DevId << 8) | pstParam->ChnId;
    stResInfo.u64Key        = MI_SCL_RES_KEY(MI_SCL_RES_KEY_CHN, u32KeyVal);
    stResInfo.pPrivateData  = NULL;
    stResInfo.u32DataSize   = 0;
    s32Ret                  = MI_COMMON_DelResource(&stResInfo);
    if (s32Ret == MI_SUCCESS)
    {
        s32Ret = MI_SCL_IMPL_DestroyChannel(pstParam->DevId, pstParam->ChnId, TRUE);
        if (s32Ret != MI_SUCCESS)
        {
            MI_COMMON_AddResource(&stResInfo);
        }
    }
    return s32Ret;
}

MI_S32 MI_SCL_IOCTL_SetChnParam(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_SCL_IoctlChnParam_t *pstParam = ptr;

    AUTO_LOCK(env, mi_sclApiCallRwsem);
    return MI_SCL_IMPL_SetChnParam(pstParam->DevId, pstParam->ChnId, &pstParam->stChnParam);
}

MI_S32 MI_SCL_IOCTL_GetChnParam(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_SCL_IoctlChnParam_t *pstParam = ptr;

    AUTO_LOCK(env, mi_sclApiCallRwsem);
    return MI_SCL_IMPL_GetChnParam(pstParam->DevId, pstParam->ChnId, &pstParam->stChnParam);
}

MI_S32 MI_SCL_IOCTL_SetInputPortCrop(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_SCL_IoctlInputPortCrop_t *pstParam = ptr;

    AUTO_LOCK(env, mi_sclApiCallRwsem);
    return MI_SCL_IMPL_SetInputPortCrop(pstParam->DevId, pstParam->ChnId, &pstParam->stCropInfo);
}

MI_S32 MI_SCL_IOCTL_GetInputPortCrop(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_SCL_IoctlInputPortCrop_t *pstParam = ptr;

    AUTO_LOCK(env, mi_sclApiCallRwsem);
    return MI_SCL_IMPL_GetInputPortCrop(pstParam->DevId, pstParam->ChnId, &pstParam->stCropInfo);
}

MI_S32 MI_SCL_IOCTL_StartChannel(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_SCL_IoctlDevChnId_t *pstParam = ptr;

    AUTO_LOCK(env, mi_sclApiCallRwsem);
    return MI_SCL_IMPL_StartChannel(pstParam->DevId, pstParam->ChnId);
}

MI_S32 MI_SCL_IOCTL_StopChannel(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_SCL_IoctlDevChnId_t *pstParam = ptr;

    AUTO_LOCK(env, mi_sclApiCallRwsem);
    return MI_SCL_IMPL_StopChannel(pstParam->DevId, pstParam->ChnId);
}

MI_S32 MI_SCL_IOCTL_SetOutputPortParam(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_SCL_IoctlSetOutputPortParam_t *pstParam = ptr;

    AUTO_LOCK(env, mi_sclApiCallRwsem);
    return MI_SCL_IMPL_SetOutputPortParam(pstParam->stDevChnPortId.DevId, pstParam->stDevChnPortId.ChnId, pstParam->stDevChnPortId.PortId,
                                          &pstParam->stOutputParam);
}

MI_S32 MI_SCL_IOCTL_GetOutputPortParam(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_SCL_IoctlSetOutputPortParam_t *pstParam = ptr;

    AUTO_LOCK(env, mi_sclApiCallRwsem);
    return MI_SCL_IMPL_GetOutputPortParam(pstParam->stDevChnPortId.DevId, pstParam->stDevChnPortId.ChnId, pstParam->stDevChnPortId.PortId,
                                          &pstParam->stOutputParam);
}

MI_S32 MI_SCL_IOCTL_EnableOutputPort(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_SCL_DevChnPortId_t *pstParam = ptr;

    AUTO_LOCK(env, mi_sclApiCallRwsem);
    return MI_SCL_IMPL_EnableOutputPort(pstParam->DevId, pstParam->ChnId, pstParam->PortId);
}

MI_S32 MI_SCL_IOCTL_DisableOutputPort(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_SCL_DevChnPortId_t *pstParam = ptr;

    AUTO_LOCK(env, mi_sclApiCallRwsem);
    return MI_SCL_IMPL_DisableOutputPort(pstParam->DevId, pstParam->ChnId, pstParam->PortId);
}

MI_S32 MI_SCL_IOCTL_StretchBuf(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_SCL_StretchBuff_t *pstParam = ptr;

    AUTO_LOCK(env, mi_sclApiCallRwsem);
    return MI_SCL_IMPL_StretchBuf(&pstParam->stSrcBuf, &pstParam->stSrcCrop, &pstParam->stDstBuf, pstParam->eFilterType);
}

MI_S32 MI_SCL_IOCTL_StretchBufOsd(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_SCL_StretchBuffOsd_t *pstParam = ptr;

    AUTO_LOCK(env, mi_sclApiCallRwsem);
    return MI_SCL_IMPL_StretchBufOsd(&pstParam->stSrcBuf, &pstParam->stSrcCrop, &pstParam->stDstBuf, &pstParam->stDstOsdBuf, pstParam->eFilterType);
}

static MI_S32 MI_SCL_IOCTL_FreeResource(MI_COMMON_ResourceInfo_t *pstResInfo)
{
    MI_S32 MVar1;
    MI_COMMON_ProcessLevel_e MVar2;
    u32 uVar3;
    u32 DevId;
    MI_ModuleId_e MVar4;
    MI_SYS_ChnPort_t stDstChnPort;

    MVar4 = pstResInfo->eModuleId;
    if (MVar4 == E_MI_MODULE_ID_SCL)
    {
        MVar2 = pstResInfo->eProcessLevel;
        if (MVar2 == E_MI_COMMON_RESOURCE_LEVEL_2)
        {
            uVar3 = *(u32 *)((int)&pstResInfo->u64Key + 4);
            if ((int)pstResInfo->u64Key == 2)
            {
                DevId = (uVar3 & 0xffff) >> 8;
                CamOsMemset(&stDstChnPort,0,0x10);
                uVar3 = uVar3 & 0xff;
                stDstChnPort.u32PortId = 0;
                stDstChnPort.eModId = MVar4;
                stDstChnPort.u32DevId = DevId;
                stDstChnPort.u32ChnId = uVar3;
                g_mi_sys_internal_apis.mi_sys_UnBindChnPort(NULL,&stDstChnPort);
                MI_SCL_IMPL_StopChannel(DevId,uVar3);
                MI_SCL_IMPL_DestroyChannel(DevId,uVar3,1);
            }
        }
        else if (MVar2 == E_MI_COMMON_RESOURCE_LEVEL_1)
        {
            if ((int)pstResInfo->u64Key == 1)
                MI_SCL_IMPL_DestroyDevice(*(MI_SCL_DEV *)((int)&pstResInfo->u64Key + 4));
        }
        else if ((MVar2 == E_MI_COMMON_RESOURCE_LEVEL_0) && ((int)pstResInfo->u64Key == 0))
            MI_SCL_IMPL_DeInit();
        MI_COMMON_DelResource(pstResInfo);
        MVar1 = 0;
    }
    else
        MVar1 = -1;
    return MVar1;
}

static void MI_SCL_IOCTL_ProcessInit(MI_COMMON_Client_t *client)
{
    MI_COMMON_ResourceInfo_t stResInfo;

    CamOsMemset(&stResInfo, 0, sizeof(MI_COMMON_ResourceInfo_t));
    CamOsPrintf("\0015client [%d] connected, module:%s\n", client->pid, client->pstDevice->name);
    MI_SCL_IMPL_Init();

    stResInfo.eModuleId     = E_MI_MODULE_ID_SCL;
    stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_0;
    stResInfo.s32Pid        = client->pid;
    stResInfo.u64Key        = MI_SCL_RES_KEY(MI_SCL_RES_KEY_INIT, 0);
    stResInfo.pPrivateData  = NULL;
    stResInfo.u32DataSize   = 0;
    MI_COMMON_AddResource(&stResInfo);
}

static void MI_SCL_IOCTL_ProcessExit(MI_COMMON_Client_t *client)
{
    CamOsPrintf("\0015client [%d] disconnected, module:%s\n", client->pid, client->pstDevice->name);
    MI_COMMON_ProcessExit(E_MI_MODULE_ID_SCL, client->pid, MI_SCL_IOCTL_FreeResource);
}

static void MI_SCL_IOCTL_Insmod(const char *name)
{
    MI_SCL_IMPL_Insmod();
    CamOsPrintf("module [%s] init\n", name);
}

static void MI_SCL_IOCTL_Rmmod(const char *name)
{
    MI_SCL_IMPL_Rmmod();
    CamOsPrintf("module [%s] exit\n", name);
}

static MI_DEVICE_IoctlWrapper_t g_ioctlTable[16] = {
    {.ioctl_func = MI_SCL_IOCTL_CreateDevice, .u32IoctlSize = 8},
    {.ioctl_func = MI_SCL_IOCTL_DestoryDevice, .u32IoctlSize = 4},
    {.ioctl_func = MI_SCL_IOCTL_CreateChannel, .u32IoctlSize = 12},
    {.ioctl_func = MI_SCL_IOCTL_DestroyChannel, .u32IoctlSize = 8},
    {.ioctl_func = MI_SCL_IOCTL_SetInputPortCrop, .u32IoctlSize = 16},
    {.ioctl_func = MI_SCL_IOCTL_GetInputPortCrop, .u32IoctlSize = 16},
    {.ioctl_func = MI_SCL_IOCTL_SetChnParam, .u32IoctlSize = 12},
    {.ioctl_func = MI_SCL_IOCTL_GetChnParam, .u32IoctlSize = 12},
    {.ioctl_func = MI_SCL_IOCTL_StartChannel, .u32IoctlSize = 8},
    {.ioctl_func = MI_SCL_IOCTL_StopChannel, .u32IoctlSize = 8},
    {.ioctl_func = MI_SCL_IOCTL_SetOutputPortParam, .u32IoctlSize = 36},
    {.ioctl_func = MI_SCL_IOCTL_GetOutputPortParam, .u32IoctlSize = 36},
    {.ioctl_func = MI_SCL_IOCTL_EnableOutputPort, .u32IoctlSize = 12},
    {.ioctl_func = MI_SCL_IOCTL_DisableOutputPort, .u32IoctlSize = 12},
    {.ioctl_func = MI_SCL_IOCTL_StretchBuf, .u32IoctlSize = 112},
    {.ioctl_func = MI_SCL_IOCTL_StretchBufOsd, .u32IoctlSize = 440},
};

MI_MODULE_IOCTL_DEFINE(scl, E_MI_MODULE_ID_SCL, mi_sclApiCallRwsem, g_ioctlTable, MI_SCL_IOCTL_ProcessInit, MI_SCL_IOCTL_ProcessExit,
                       MI_SCL_IOCTL_Insmod, MI_SCL_IOCTL_Rmmod, NULL, NULL, NULL, NULL);
