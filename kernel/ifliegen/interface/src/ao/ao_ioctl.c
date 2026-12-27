#include <linux/string.h>
#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_common_internal.h"
#include "mi_device.h"
#include "mi_print.h"
#include "mi_common_process.h"
#include "mi_sys_datatype.h"
#include "mi_aio_datatype.h"
#include "mi_ao_datatype.h"
#include "ao_ioctl.h"
#include "mi_ao_impl.h"
#include "mi_module_define.h"



#define MI_RES_OTHER_PROCESS 0xFF04

#define MI_AO_RES_KEY_DEV    1

#define MI_AO_RES_KEY(func, val) (((MI_U64)(val) << 32) | (func))

static CamOsRwsem_t g_ModLock;
static CamOsRwsem_t mi_aoApiCallRwsem;

static MI_S32 _MI_AO_IOCTL_GetChipDevNum(MI_DEVICE_Context_t *env, void *ptr)
{
    AUTO_LOCK(env, mi_aoApiCallRwsem);

    return MI_AO_IMPL_GetChipDevNum((MI_U8 *)ptr);
}

static MI_S32 _MI_AO_IOCTL_GetDevAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_AO_OpenAttr_t *arg = (MI_AO_OpenAttr_t *)ptr;
    MI_U16       u16DevId = arg->u16DevId;
    MI_AO_Attr_t stAttr;
    MI_S32       s32Ret;

    CamOsMemset(&stAttr, 0, sizeof(MI_AO_Attr_t));
    s32Ret = MI_AO_IMPL_GetDevAttr(u16DevId, &stAttr);
    if (s32Ret == MI_SUCCESS)
    {
        CamOsMemcpy(&arg->stAttr, &stAttr, sizeof(MI_AO_Attr_t));
    }

    return s32Ret;
}

static MI_S32 _MI_AO_IOCTL_Open(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_AO_OpenAttr_t *       arg   = (MI_AO_OpenAttr_t *)ptr;
    MI_U16                   u16DevId = arg->u16DevId;
    MI_AO_Attr_t             stAttr   = arg->stAttr;
    MI_COMMON_PROCESS_ResourceInfo_t stResInfo;
    MI_S32                   s32Ret;

    memset(&stResInfo, 0, sizeof(MI_COMMON_PROCESS_ResourceInfo_t));
    AUTO_LOCK(env, mi_aoApiCallRwsem);
    CamOsRwsemDownWrite(&g_ModLock);

    s32Ret = MI_COMMON_PROCESS_CheckResourceExist(E_MI_MODULE_ID_AO, MI_AO_RES_KEY(MI_AO_RES_KEY_DEV, u16DevId), env->pstClient->pid);
    if (s32Ret == E_MI_ERR_UNEXIST)
    {
        MI_AO_IMPL_Init();
        s32Ret = MI_AO_IMPL_Open(u16DevId, &stAttr);
        if (s32Ret == MI_SUCCESS)
        {
            stResInfo.eModuleId     = E_MI_MODULE_ID_AO;
            stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_0;
            stResInfo.s32Pid        = env->pstClient->pid;
            stResInfo.u64Key        = MI_AO_RES_KEY(MI_AO_RES_KEY_DEV, u16DevId);
            stResInfo.pPrivateData  = NULL;
            stResInfo.u32DataSize   = 0;
            MI_COMMON_PROCESS_AddResource(&stResInfo);
        }
        else
        {
            MI_AO_IMPL_DeInit();
        }
    }
    else if (s32Ret == MI_RES_OTHER_PROCESS)
    {
        s32Ret = MI_SUCCESS;
    }
    else
    {
        DBG_ERR(139, "MI AO device %d has been initialized.\n", u16DevId);
        s32Ret = MI_AO_ERR_NOT_PERM;
    }

    CamOsRwsemUpWrite(&g_ModLock);
    return s32Ret;
}

static MI_S32 _MI_AO_IOCTL_Close(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_U16                   u16DevId = *(MI_U16 *)ptr;
    MI_COMMON_PROCESS_ResourceInfo_t stResInfo;
    MI_S32                   s32Ret;

    memset(&stResInfo, 0, sizeof(MI_COMMON_PROCESS_ResourceInfo_t));
    AUTO_LOCK(env, mi_aoApiCallRwsem);
    CamOsRwsemDownWrite(&g_ModLock);

    stResInfo.eModuleId     = E_MI_MODULE_ID_AO;
    stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_0;
    stResInfo.s32Pid        = env->pstClient->pid;
    stResInfo.u64Key        = MI_AO_RES_KEY(MI_AO_RES_KEY_DEV, u16DevId);
    stResInfo.pPrivateData  = NULL;
    stResInfo.u32DataSize   = 0;

    s32Ret = MI_COMMON_PROCESS_DelResource(&stResInfo);
    if (s32Ret == MI_SUCCESS)
    {
        s32Ret = MI_AO_IMPL_Close(u16DevId);
        if (s32Ret == MI_SUCCESS)
        {
            MI_AO_IMPL_DeInit();
        }
        else
        {
            MI_COMMON_PROCESS_AddResource(&stResInfo);
        }
    }

    CamOsRwsemUpWrite(&g_ModLock);
    return s32Ret;
}

static MI_S32 _MI_AO_IOCTL_AttachIf(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_AO_AttachIfAttr_t *arg = (MI_AO_AttachIfAttr_t *)ptr;

    return MI_AO_IMPL_AttachIf(arg->u16DevId, arg->enAoIfs, arg->u32AudioDelay);
}

static MI_S32 _MI_AO_IOCTL_DetachIf(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_AO_DetachIfAttr_t *arg = (MI_AO_DetachIfAttr_t *)ptr;

    return MI_AO_IMPL_DetachIf(arg->u16DevId, arg->enAoIfs);
}

static MI_S32 _MI_AO_IOCTL_SetChannelMode(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_AO_SetChannelModeAttr_t *arg = (MI_AO_SetChannelModeAttr_t *)ptr;

    return MI_AO_IMPL_SetChannelMode(arg->u16DevId, arg->enChannelMode);
}

static MI_S32 _MI_AO_IOCTL_QueryDmaBufferStatus(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_AO_DmaBufferStatus_t *arg = (MI_AO_DmaBufferStatus_t *)ptr;
    MI_U32 u32DmaBufferSize;
    MI_U32 u32CurrentLen;
    MI_S32 s32Ret;

    s32Ret = MI_AO_IMPL_QueryDmaBufferStatus(arg->u16DevId, &u32DmaBufferSize, &u32CurrentLen);
    if (s32Ret == MI_SUCCESS)
    {
        arg->u32DmaBufferSize = u32DmaBufferSize;
        arg->u32CurrentLen    = u32CurrentLen;
    }

    return s32Ret;
}

static MI_S32 _MI_AO_IOCTL_GetDevBuf(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_AO_DevBuf_t *arg = (MI_AO_DevBuf_t *)ptr;
    MI_PHY u64DevBufPhyAddr;
    MI_U32 u32BufferSize;
    MI_S32 s32Ret;

    s32Ret = MI_AO_IMPL_GetDevBuf(arg->u16DevId, &u64DevBufPhyAddr, &u32BufferSize);
    if (s32Ret == MI_SUCCESS)
    {
        arg->u32BufferSize    = u32BufferSize;
        arg->u64DevBufPhyAddr = u64DevBufPhyAddr;
    }

    return s32Ret;
}

MI_S32 _MI_AO_IOCTL_Write(MI_DEVICE_Context_t *env, void *ptr);

MI_S32 _MI_AO_IOCTL_Write(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_AO_Write_t *arg = (MI_AO_Write_t *)ptr;

    return MI_AO_IMPL_Write(arg->u16DevId, arg->u32Bytes);
}

static MI_S32 _MI_AO_IOCTL_Start(MI_DEVICE_Context_t *env, void *ptr)
{
    return MI_AO_IMPL_Start(*(MI_U16 *)ptr);
}

static MI_S32 _MI_AO_IOCTL_Stop(MI_DEVICE_Context_t *env, void *ptr)
{
    return MI_AO_IMPL_Stop(*(MI_U16 *)ptr);
}

static MI_S32 _MI_AO_IOCTL_Pause(MI_DEVICE_Context_t *env, void *ptr)
{
    return MI_AO_IMPL_Pause(*(MI_U16 *)ptr);
}

static MI_S32 _MI_AO_IOCTL_Resume(MI_DEVICE_Context_t *env, void *ptr)
{
    return MI_AO_IMPL_Resume(*(MI_U16 *)ptr);
}

static MI_S32 _MI_AO_IOCTL_SetVolume(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_AO_Volume_t *arg = (MI_AO_Volume_t *)ptr;

    return MI_AO_IMPL_SetVolume(arg->u16DevId, arg->s16LeftVolume, arg->s16RightVolume, arg->enFading);
}

static MI_S32 _MI_AO_IOCTL_GetVolume(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_AO_Volume_t *arg = (MI_AO_Volume_t *)ptr;
    MI_S16 left;
    MI_S16 right;
    MI_AO_GainFading_e enFading;
    MI_S32 s32Ret;

    s32Ret = MI_AO_IMPL_GetVolume(arg->u16DevId, &left, &right, &enFading);
    if (s32Ret == MI_SUCCESS)
    {
        arg->s16LeftVolume = left;
        arg->s16RightVolume = right;
        arg->enFading = enFading;
    }

    return s32Ret;
}

static MI_S32 _MI_AO_IOCTL_SetMute(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_AO_Mute_t *arg = (MI_AO_Mute_t *)ptr;

    return MI_AO_IMPL_SetMute(arg->u16DevId, arg->bLeftMute, arg->bRightMute, arg->enFading);
}

static MI_S32 _MI_AO_IOCTL_GetMute(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_AO_Mute_t *arg = (MI_AO_Mute_t *)ptr;
    MI_BOOL left;
    MI_BOOL right;
    MI_AO_GainFading_e enFading;
    MI_S32 s32Ret;

    s32Ret = MI_AO_IMPL_GetMute(arg->u16DevId, &left, &right, &enFading);
    if (s32Ret == MI_SUCCESS)
    {
        arg->bLeftMute = left;
        arg->bRightMute = right;
        arg->enFading = enFading;
    }

    return s32Ret;
}

static MI_S32 _MI_AO_IOCTL_SetIfVolume(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_AO_IfVolume_t *arg = (MI_AO_IfVolume_t *)ptr;
    MI_AO_If_e enAoIf = arg->enAoIf;
    MI_S16 left    = arg->s16LeftVolume;
    MI_S16 right   = arg->s16RightVolume;

    AUTO_LOCK(env, mi_aoApiCallRwsem);

    return MI_AO_IMPL_SetIfVolume(enAoIf, left, right);
}

static MI_S32 _MI_AO_IOCTL_GetIfVolume(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_AO_IfVolume_t *arg = (MI_AO_IfVolume_t *)ptr;
    MI_AO_If_e enAoIf = arg->enAoIf;
    MI_S16 left;
    MI_S16 right;
    MI_S32 s32Ret;

    AUTO_LOCK(env, mi_aoApiCallRwsem);
    s32Ret = MI_AO_IMPL_GetIfVolume(enAoIf, &left, &right);
    if (s32Ret == MI_SUCCESS)
    {
        arg->s16LeftVolume = left;
        arg->s16RightVolume = right;
    }

    return s32Ret;
}

static MI_S32 _MI_AO_IOCTL_SetIfMute(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_AO_IfMute_t *arg = (MI_AO_IfMute_t *)ptr;
    MI_AO_If_e enAoIf = arg->enAoIf;
    MI_BOOL left    = arg->bLeftMute;
    MI_BOOL right   = arg->bRightMute;

    AUTO_LOCK(env, mi_aoApiCallRwsem);

    return MI_AO_IMPL_SetIfMute(enAoIf, left, right);
}

static MI_S32 _MI_AO_IOCTL_GetIfMute(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_AO_IfMute_t *arg = (MI_AO_IfMute_t *)ptr;
    MI_AO_If_e enAoIf = arg->enAoIf;
    MI_BOOL left;
    MI_BOOL right;
    MI_S32 s32Ret;

    AUTO_LOCK(env, mi_aoApiCallRwsem);
    s32Ret = MI_AO_IMPL_GetIfMute(enAoIf, &left, &right);
    if (s32Ret == MI_SUCCESS)
    {
        arg->bLeftMute = left;
        arg->bRightMute = right;
    }

    return s32Ret;
}

static MI_S32 _MI_AO_IOCTL_SetI2sConfig(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_AO_I2sConfig_t *arg = (MI_AO_I2sConfig_t *)ptr;
    MI_AO_If_e          enIf     = arg->enAoI2SIf;
    MI_AUDIO_I2sConfig_t stConfig = arg->stConfig;

    AUTO_LOCK(env, mi_aoApiCallRwsem);

    return MI_AO_IMPL_SetI2sConfig(enIf, &stConfig);
}

static MI_S32 _MI_AO_IOCTL_GetI2sConfig(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_AO_I2sConfig_t *arg = (MI_AO_I2sConfig_t *)ptr;
    MI_AO_If_e          enIf = arg->enAoI2SIf;
    MI_AUDIO_I2sConfig_t stConfig;
    MI_S32               s32Ret;

    AUTO_LOCK(env, mi_aoApiCallRwsem);
    s32Ret = MI_AO_IMPL_GetI2sConfig(enIf, &stConfig);
    if (s32Ret == MI_SUCCESS)
    {
        arg->stConfig = stConfig;
    }

    return s32Ret;
}

static MI_S32 _MI_AO_IOCTL_AdjustSpeed(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_AO_AdjustSpeed_t *arg = (MI_AO_AdjustSpeed_t *)ptr;
    MI_U16 u16DevId = arg->u16DevId;
    MI_S32 s32Speed = arg->s32Speed;

    AUTO_LOCK(env, mi_aoApiCallRwsem);

    return MI_AO_IMPL_AdjustSpeed(u16DevId, s32Speed);
}

static MI_S32 _MI_AO_IOCTL_GetLatency(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_AO_Latency_t *arg = (MI_AO_Latency_t *)ptr;
    MI_U16 u16DevId = arg->u16DevId;
    MI_U32 u32Latency;
    MI_S32 s32Ret;

    AUTO_LOCK(env, mi_aoApiCallRwsem);
    s32Ret = MI_AO_IMPL_GetLatency(u16DevId, &u32Latency);
    if (s32Ret == MI_SUCCESS)
    {
        arg->u32Latency = u32Latency;
    }

    return s32Ret;
}

static MI_S32 _MI_AO_IOCTL_OpenWithCfgFile(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_AO_DevConfigFilePath_t *arg = (MI_AO_DevConfigFilePath_t *)ptr;
    MI_U16                   u16DevId = arg->u16DevId;
    MI_COMMON_PROCESS_ResourceInfo_t stResInfo;
    MI_S32                   s32Ret;

    memset(&stResInfo, 0, sizeof(MI_COMMON_PROCESS_ResourceInfo_t));
    AUTO_LOCK(env, mi_aoApiCallRwsem);
    CamOsRwsemDownWrite(&g_ModLock);

    s32Ret = MI_COMMON_PROCESS_CheckResourceExist(E_MI_MODULE_ID_AO, MI_AO_RES_KEY(MI_AO_RES_KEY_DEV, u16DevId), env->pstClient->pid);
    if (s32Ret == E_MI_ERR_UNEXIST)
    {
        MI_AO_IMPL_Init();
        arg->u8ConfigFilePath[sizeof(arg->u8ConfigFilePath) - 1] = '\0';
        s32Ret = MI_AO_IMPL_OpenWithCfgFile(u16DevId, arg->u8ConfigFilePath);
        if (s32Ret == MI_SUCCESS)
        {
            stResInfo.eModuleId     = E_MI_MODULE_ID_AO;
            stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_0;
            stResInfo.s32Pid        = env->pstClient->pid;
            stResInfo.u64Key        = MI_AO_RES_KEY(MI_AO_RES_KEY_DEV, u16DevId);
            stResInfo.pPrivateData  = NULL;
            stResInfo.u32DataSize   = 0;
            MI_COMMON_PROCESS_AddResource(&stResInfo);
        }
        else
        {
            MI_AO_IMPL_DeInit();
        }
    }
    else if (s32Ret == MI_RES_OTHER_PROCESS)
    {
        s32Ret = MI_SUCCESS;
    }
    else
    {
        DBG_ERR(527, "MI AO device %d has been initialized.\n", u16DevId);
        s32Ret = MI_AO_ERR_NOT_PERM;
    }

    CamOsRwsemUpWrite(&g_ModLock);
    return s32Ret;
}

static MI_S32 _MI_AO_IOCTL_Dup(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_U16                   u16DevId = *(MI_U16 *)ptr;
    MI_COMMON_PROCESS_ResourceInfo_t stResInfo;
    MI_S32                   s32Ret;

    memset(&stResInfo, 0, sizeof(MI_COMMON_PROCESS_ResourceInfo_t));
    AUTO_LOCK(env, mi_aoApiCallRwsem);
    CamOsRwsemDownWrite(&g_ModLock);

    s32Ret = MI_COMMON_PROCESS_CheckResourceExist(E_MI_MODULE_ID_AO, MI_AO_RES_KEY(MI_AO_RES_KEY_DEV, u16DevId), env->pstClient->pid);
    if (s32Ret == E_MI_ERR_UNEXIST)
    {
        s32Ret = MI_AO_IMPL_Dup(u16DevId);
        if (s32Ret == MI_SUCCESS)
        {
            stResInfo.eModuleId     = E_MI_MODULE_ID_AO;
            stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_0;
            stResInfo.s32Pid        = env->pstClient->pid;
            stResInfo.u64Key        = MI_AO_RES_KEY(MI_AO_RES_KEY_DEV, u16DevId);
            stResInfo.pPrivateData  = NULL;
            stResInfo.u32DataSize   = 0;
            MI_COMMON_PROCESS_AddResource(&stResInfo);
        }
    }
    else if (s32Ret == MI_RES_OTHER_PROCESS)
    {
        s32Ret = MI_SUCCESS;
    }
    else
    {
        DBG_ERR(570, "MI AO device %d has been enabled by this user process.\n", u16DevId);
    }

    CamOsRwsemUpWrite(&g_ModLock);
    return s32Ret;
}

static MI_DEVICE_IoctlWrapper_t g_ioctlTable[] = {
    {_MI_AO_IOCTL_GetChipDevNum, sizeof(MI_U8)},
    {_MI_AO_IOCTL_GetDevAttr, sizeof(MI_AO_OpenAttr_t)},
    {_MI_AO_IOCTL_Open, sizeof(MI_AO_OpenAttr_t)},
    {_MI_AO_IOCTL_Close, sizeof(MI_U16)},
    {_MI_AO_IOCTL_AttachIf, sizeof(MI_AO_AttachIfAttr_t)},
    {_MI_AO_IOCTL_DetachIf, sizeof(MI_AO_DetachIfAttr_t)},
    {_MI_AO_IOCTL_SetChannelMode, sizeof(MI_AO_SetChannelModeAttr_t)},
    {_MI_AO_IOCTL_QueryDmaBufferStatus, sizeof(MI_AO_DmaBufferStatus_t)},
    {_MI_AO_IOCTL_GetDevBuf, sizeof(MI_AO_DevBuf_t)},
    {_MI_AO_IOCTL_Write, sizeof(MI_AO_Write_t)},
    {_MI_AO_IOCTL_Start, sizeof(MI_U16)},
    {_MI_AO_IOCTL_Stop, sizeof(MI_U16)},
    {_MI_AO_IOCTL_Pause, sizeof(MI_U16)},
    {_MI_AO_IOCTL_Resume, sizeof(MI_U16)},
    {_MI_AO_IOCTL_SetVolume, sizeof(MI_AO_Volume_t)},
    {_MI_AO_IOCTL_GetVolume, sizeof(MI_AO_Volume_t)},
    {_MI_AO_IOCTL_SetMute, sizeof(MI_AO_Mute_t)},
    {_MI_AO_IOCTL_GetMute, sizeof(MI_AO_Mute_t)},
    {_MI_AO_IOCTL_SetIfVolume, sizeof(MI_AO_IfVolume_t)},
    {_MI_AO_IOCTL_GetIfVolume, sizeof(MI_AO_IfVolume_t)},
    {_MI_AO_IOCTL_SetIfMute, sizeof(MI_AO_IfMute_t)},
    {_MI_AO_IOCTL_GetIfMute, sizeof(MI_AO_IfMute_t)},
    {_MI_AO_IOCTL_SetI2sConfig, sizeof(MI_AO_I2sConfig_t)},
    {_MI_AO_IOCTL_GetI2sConfig, sizeof(MI_AO_I2sConfig_t)},
    {_MI_AO_IOCTL_AdjustSpeed, sizeof(MI_AO_AdjustSpeed_t)},
    {_MI_AO_IOCTL_GetLatency, sizeof(MI_AO_Latency_t)},
    {_MI_AO_IOCTL_OpenWithCfgFile, sizeof(MI_AO_DevConfigFilePath_t)},
    {_MI_AO_IOCTL_Dup, sizeof(MI_U16)},
};

static void _MI_AO_IOCTL_Insmod(const char *name)
{
    CamOsRwsemInit(&g_ModLock);
    MI_AO_IMPL_InitGlobalData();
    CamOsPrintf("module [%s] init\n", name);
}

static void _MI_AO_IOCTL_Rmmod(const char *name)
{
    CamOsRwsemDeinit(&g_ModLock);
    MI_AO_IMPL_DeInitGlobalData();
    CamOsPrintf("module [%s] deinit\n", name);
}

static MI_S32 _MI_AO_IOCTL_FreeResource(MI_COMMON_PROCESS_ResourceInfo_t *pstResInfo)
{
    MI_U32 u32Val;

    DBG_INFO(632, "eModuleId:%d | Level:%d | Key:%d | pid:%d\n", pstResInfo->eModuleId, pstResInfo->eProcessLevel, pstResInfo->u64Key,
             pstResInfo->s32Pid);

    if (pstResInfo->eModuleId != E_MI_MODULE_ID_AO)
    {
        DBG_INFO(638, "module ID:%d\n", pstResInfo->eModuleId);
        return -1;
    }

    if (pstResInfo->eProcessLevel == E_MI_COMMON_RESOURCE_LEVEL_0)
    {
        u32Val = (MI_U32)(pstResInfo->u64Key >> 32);
        if ((MI_U32)pstResInfo->u64Key == MI_AO_RES_KEY_DEV)
        {
            CamOsRwsemDownWrite(&g_ModLock);
            MI_AO_IMPL_Close((MI_U16)u32Val);
            MI_AO_IMPL_DeInit();
            CamOsRwsemUpWrite(&g_ModLock);
        }
    }

    DBG_INFO(652, "[MI_AO] Free Resource Process %d, %llx\n", pstResInfo->eProcessLevel, pstResInfo->u64Key);
    MI_COMMON_PROCESS_DelResource(pstResInfo);

    return MI_SUCCESS;
}

static void _MI_AO_IOCTL_ProcessInit(MI_COMMON_Client_t *client)
{
    CamOsPrintf("\0015client [%d] connected, module:%s\n", client->pid, client->pstDevice->name);
}

static void _MI_AO_IOCTL_ProcessExit(MI_COMMON_Client_t *client)
{
    CamOsPrintf("\0015client [%d] disconnected, module:%s\n", client->pid, client->pstDevice->name);
    MI_COMMON_PROCESS_Exit(E_MI_MODULE_ID_AO, client->pid, _MI_AO_IOCTL_FreeResource);
}

MI_MODULE_IOCTL_DEFINE(ao, E_MI_MODULE_ID_AO, mi_aoApiCallRwsem, g_ioctlTable, _MI_AO_IOCTL_ProcessInit, _MI_AO_IOCTL_ProcessExit,
                       _MI_AO_IOCTL_Insmod, _MI_AO_IOCTL_Rmmod, NULL, NULL, NULL, NULL);
