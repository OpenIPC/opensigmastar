#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_common_internal.h"
#include "mi_common_process.h"
#include "mi_device.h"
#include "mi_sys_datatype.h"
#include "mi_sys_internal.h"
#include "mi_dummy_internal_datatype.h"
#include "mi_dummy_impl_datatype.h"
#include "mi_dummy_impl.h"
#include "dummy_ioctl.h"
#include "mi_module_define.h"

#ifndef ARRAY_SIZE
#define ARRAY_SIZE(x) (sizeof(x) / sizeof((x)[0]))
#endif

#define DUMMY_RES_MODULE 0
#define DUMMY_RES_DEV    1
#define DUMMY_RES_CHN    2

#define DUMMY_RES_DEV_VAL(mod, dev)      (((MI_U32)(mod) << 16) | (((dev) & 0xff) << 8))
#define DUMMY_RES_CHN_VAL(mod, dev, chn) (DUMMY_RES_DEV_VAL(mod, dev) | ((chn) & 0xff))
#define DUMMY_RES_VAL_MOD(val)           ((val) >> 16)
#define DUMMY_RES_VAL_DEV(val)           (((val) >> 8) & 0xff)
#define DUMMY_RES_VAL_CHN(val)           ((val) & 0xff)

#define DUMMY_RES_KEY(type, val)  ((MI_U64)(type) | ((MI_U64)(val) << 32))
#define DUMMY_RES_KEY_TYPE(key)   ((MI_U32)(key))
#define DUMMY_RES_KEY_VAL(key)    ((MI_U32)((key) >> 32))

static CamOsRwsem_t mi_dummyApiCallRwsem;

static MI_S32 _MI_DUMMY_IOCTL_CreateChn(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                     s32Ret;
    MI_DUMMY_IoctlChnParams_t *arg       = (MI_DUMMY_IoctlChnParams_t *)ptr;
    MI_ModuleId_e              eModuleId = arg->eModuleId;
    MI_U32                     u32DevId  = arg->u32DevId;
    MI_S32                     u32Chnid  = arg->u32Chnid;

    AUTO_LOCK(env, mi_dummyApiCallRwsem);

    s32Ret = MI_DUMMY_IMPL_CreateChn(eModuleId, u32DevId, u32Chnid);
    if (s32Ret == MI_SUCCESS)
    {
        MI_U32                           u32KeyVal = DUMMY_RES_CHN_VAL(eModuleId, u32DevId, u32Chnid);
        MI_COMMON_PROCESS_ResourceInfo_t stResInfo;

        CamOsMemset(&stResInfo, 0, sizeof(stResInfo));
        stResInfo.eModuleId     = E_MI_MODULE_ID_DUMMY;
        stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_2;
        stResInfo.s32Pid        = env->pstClient->pid;
        stResInfo.u64Key        = DUMMY_RES_KEY(DUMMY_RES_CHN, u32KeyVal);
        stResInfo.pPrivateData  = NULL;
        stResInfo.u32DataSize   = 0;
        MI_COMMON_PROCESS_AddResource(&stResInfo);
    }

    return s32Ret;
}

static MI_S32 _MI_DUMMY_IOCTL_DestroyChn(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                     s32Ret;
    MI_DUMMY_IoctlChnParams_t *arg       = (MI_DUMMY_IoctlChnParams_t *)ptr;
    MI_ModuleId_e              eModuleId = arg->eModuleId;
    MI_U32                     u32DevId  = arg->u32DevId;
    MI_S32                     u32Chnid  = arg->u32Chnid;
    MI_U32                     u32KeyVal = DUMMY_RES_CHN_VAL(eModuleId, u32DevId, u32Chnid);
    MI_COMMON_PROCESS_ResourceInfo_t stResInfo;

    CamOsMemset(&stResInfo, 0, sizeof(stResInfo));
    AUTO_LOCK(env, mi_dummyApiCallRwsem);

    stResInfo.eModuleId     = E_MI_MODULE_ID_DUMMY;
    stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_2;
    stResInfo.s32Pid    = env->pstClient->pid;
    stResInfo.u64Key    = DUMMY_RES_KEY(DUMMY_RES_CHN, u32KeyVal);
    stResInfo.pPrivateData  = NULL;
    stResInfo.u32DataSize   = 0;

    s32Ret = MI_COMMON_PROCESS_DelResource(&stResInfo);
    if (s32Ret == MI_SUCCESS)
    {
        s32Ret = MI_DUMMY_IMPL_DestroyChn(eModuleId, u32DevId, u32Chnid);
        if (s32Ret != MI_SUCCESS)
            MI_COMMON_PROCESS_AddResource(&stResInfo);
    }

    return s32Ret;
}

static MI_S32 _MI_DUMMY_IOCTL_StartChn(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_DUMMY_IoctlChnParams_t *arg       = (MI_DUMMY_IoctlChnParams_t *)ptr;
    MI_ModuleId_e              eModuleId = arg->eModuleId;
    MI_U32                     u32DevId  = arg->u32DevId;
    MI_S32                     u32Chnid  = arg->u32Chnid;

    AUTO_LOCK(env, mi_dummyApiCallRwsem);

    return MI_DUMMY_IMPL_StartChn(eModuleId, u32DevId, u32Chnid);
}

static MI_S32 _MI_DUMMY_IOCTL_StopChn(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_DUMMY_IoctlChnParams_t *arg       = (MI_DUMMY_IoctlChnParams_t *)ptr;
    MI_ModuleId_e              eModuleId = arg->eModuleId;
    MI_U32                     u32DevId  = arg->u32DevId;
    MI_S32                     u32Chnid  = arg->u32Chnid;

    AUTO_LOCK(env, mi_dummyApiCallRwsem);

    return MI_DUMMY_IMPL_StopChn(eModuleId, u32DevId, u32Chnid);
}

static MI_S32 _MI_DUMMY_IOCTL_SetChnParam(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_DUMMY_IoctlChnParams_t *arg       = (MI_DUMMY_IoctlChnParams_t *)ptr;
    MI_ModuleId_e              eModuleId = arg->eModuleId;
    MI_U32                     u32DevId  = arg->u32DevId;
    MI_S32                     u32Chnid  = arg->u32Chnid;
    mi_dummy_ChnParams_t       stChnParams;

    stChnParams.eBufType  = arg->eBufType;
    stChnParams.ePipeMode = arg->u16PipeMode;

    AUTO_LOCK(env, mi_dummyApiCallRwsem);

    return MI_DUMMY_IMPL_SetChnParam(eModuleId, u32DevId, u32Chnid, &stChnParams);
}

static MI_S32 _MI_DUMMY_IOCTL_MsDelay(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_DUMMY_IoctlMsDelayParams_t *pMsDelayParam = (MI_DUMMY_IoctlMsDelayParams_t *)ptr;

    AUTO_LOCK(env, mi_dummyApiCallRwsem);

    return MI_DUMMY_IMPL_MsDelay(pMsDelayParam->u32Ms);
}

static MI_S32 _MI_DUMMY_IOCTL_InitDev(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                    s32Ret;
    MI_DUMMY_DevParams_t *    arg = (MI_DUMMY_DevParams_t *)ptr;
    MI_DUMMY_IMPL_InitParam_t stInitParam;

    stInitParam.bNeedCmdq = arg->bNeedCmdq;
    stInitParam.eModuleId = arg->eModuleId;
    stInitParam.u32DevId  = arg->u32DevId;

    AUTO_LOCK(env, mi_dummyApiCallRwsem);

    s32Ret = MI_DUMMY_IMPL_InitDev(&stInitParam);
    if (s32Ret == MI_SUCCESS)
    {
        MI_COMMON_PROCESS_ResourceInfo_t stResInfo;

        CamOsMemset(&stResInfo, 0, sizeof(stResInfo));
        stResInfo.eModuleId     = E_MI_MODULE_ID_DUMMY;
        stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_1;
        stResInfo.s32Pid        = env->pstClient->pid;
        stResInfo.u64Key        = DUMMY_RES_KEY(DUMMY_RES_DEV, DUMMY_RES_DEV_VAL(stInitParam.eModuleId, stInitParam.u32DevId));
        stResInfo.pPrivateData  = NULL;
        stResInfo.u32DataSize   = 0;
        MI_COMMON_PROCESS_AddResource(&stResInfo);
    }

    return s32Ret;
}

static MI_S32 _MI_DUMMY_IOCTL_DeInitDev(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                     s32Ret;
    MI_DUMMY_DevParams_t *     arg       = (MI_DUMMY_DevParams_t *)ptr;
    MI_ModuleId_e              eModuleId = arg->eModuleId;
    MI_U32                     u32DevId  = arg->u32DevId;
    MI_COMMON_PROCESS_ResourceInfo_t stResInfo;

    CamOsMemset(&stResInfo, 0, sizeof(stResInfo));
    AUTO_LOCK(env, mi_dummyApiCallRwsem);

    stResInfo.eModuleId     = E_MI_MODULE_ID_DUMMY;
    stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_1;
    stResInfo.s32Pid    = env->pstClient->pid;
    stResInfo.u64Key    = DUMMY_RES_KEY(DUMMY_RES_DEV, DUMMY_RES_DEV_VAL(eModuleId, u32DevId));
    stResInfo.pPrivateData  = NULL;
    stResInfo.u32DataSize   = 0;

    s32Ret = MI_COMMON_PROCESS_DelResource(&stResInfo);
    if (s32Ret == MI_SUCCESS)
    {
        s32Ret = MI_DUMMY_IMPL_DeInitDev(eModuleId, u32DevId);
        if (s32Ret != MI_SUCCESS)
            MI_COMMON_PROCESS_AddResource(&stResInfo);
    }

    return s32Ret;
}

static MI_S32 _MI_DUMMY_IOCTL_InitDevRel(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                    s32Ret;
    MI_DUMMY_DevParams_t *    arg = (MI_DUMMY_DevParams_t *)ptr;
    MI_DUMMY_IMPL_InitParam_t stInitParam;

    stInitParam.bNeedCmdq = arg->bNeedCmdq;
    stInitParam.eModuleId = arg->eModuleId;
    stInitParam.u32DevId  = arg->u32DevId;

    AUTO_LOCK(env, mi_dummyApiCallRwsem);

    s32Ret = MI_DUMMY_IMPL_InitDevRel(&stInitParam);
    if (s32Ret == MI_SUCCESS)
    {
        MI_COMMON_PROCESS_ResourceInfo_t stResInfo;

        CamOsMemset(&stResInfo, 0, sizeof(stResInfo));
        stResInfo.eModuleId     = E_MI_MODULE_ID_DUMMY;
        stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_1;
        stResInfo.s32Pid        = env->pstClient->pid;
        stResInfo.u64Key        = DUMMY_RES_KEY(DUMMY_RES_DEV, DUMMY_RES_DEV_VAL(stInitParam.eModuleId, stInitParam.u32DevId));
        stResInfo.pPrivateData  = NULL;
        stResInfo.u32DataSize   = 0;
        MI_COMMON_PROCESS_AddResource(&stResInfo);
    }

    return s32Ret;
}

static MI_S32 _MI_DUMMY_IOCTL_SetMiuProtect(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_DUMMY_MiuProtect_t *pstMiuProtect = (MI_DUMMY_MiuProtect_t *)ptr;

    AUTO_LOCK(env, mi_dummyApiCallRwsem);

    if (pstMiuProtect->u32ClientIdNum > ARRAY_SIZE(pstMiuProtect->au32ClientId))
        return MI_ERR_SYS_ILLEGAL_PARAM;
    pstMiuProtect->szMMAHeapName[sizeof(pstMiuProtect->szMMAHeapName) - 1] = 0;

    return MI_DUMMY_IMPL_SetMiuProtect((MI_U8 *)pstMiuProtect->szMMAHeapName, pstMiuProtect->au32ClientId,
                                       pstMiuProtect->u32ClientIdNum, pstMiuProtect->flag);
}

static MI_S32 _MI_DUMMY_IOCTL_PrivateAllocBuf(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_DUMMY_PrivateAllocBuf_t *pstAllocBuf = (MI_DUMMY_PrivateAllocBuf_t *)ptr;
    mi_sys_AllocInfo_t          stAllocInfo;

    stAllocInfo.bTail    = pstAllocBuf->bTail;
    stAllocInfo.u32Align = pstAllocBuf->u32Align;

    AUTO_LOCK(env, mi_dummyApiCallRwsem);

    pstAllocBuf->szMMAHeapName[sizeof(pstAllocBuf->szMMAHeapName) - 1] = 0;
    pstAllocBuf->u8BufName[sizeof(pstAllocBuf->u8BufName) - 1]         = 0;

    return MI_DUMMY_IMPL_PrivateAllocBuf(pstAllocBuf->eModuleId, pstAllocBuf->u32DevId, pstAllocBuf->s32Chnid,
                                         pstAllocBuf->szMMAHeapName, pstAllocBuf->u8BufName, pstAllocBuf->u32blkSize,
                                         &pstAllocBuf->phyAddr, &stAllocInfo);
}

static MI_S32 _MI_DUMMY_IOCTL_PrivateFreeBuf(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_DUMMY_PrivateFreeBuf_t *pstFreeBuf = (MI_DUMMY_PrivateFreeBuf_t *)ptr;

    AUTO_LOCK(env, mi_dummyApiCallRwsem);

    return MI_DUMMY_IMPL_PrivateFreeBuf(pstFreeBuf->eModuleId, pstFreeBuf->u32DevId, pstFreeBuf->s32Chnid,
                                        pstFreeBuf->phyAddr);
}

static MI_S32 _MI_DUMMY_IOCTL_GetModuleHeapName(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_DUMMY_GetModuleHeapName_t *pstModuleHeap = (MI_DUMMY_GetModuleHeapName_t *)ptr;

    AUTO_LOCK(env, mi_dummyApiCallRwsem);

    return MI_DUMMY_IMPL_GetModuleHeapName(pstModuleHeap->eModuleId, pstModuleHeap->u32DevId,
                                           pstModuleHeap->szMMAHeapName, sizeof(pstModuleHeap->szMMAHeapName),
                                           pstModuleHeap->u32Size);
}

static MI_S32 _MI_DUMMY_IOCTL_SetOutputPortBufExtConf(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_DUMMY_SetBufExtConf_t *pstSetBufExtConf = (MI_DUMMY_SetBufExtConf_t *)ptr;

    AUTO_LOCK(env, mi_dummyApiCallRwsem);

    return MI_DUMMY_IMPL_SetOutputPortBufExtConf(pstSetBufExtConf->eModuleId, pstSetBufExtConf->u32DevId,
                                             pstSetBufExtConf->u32ChnId, pstSetBufExtConf->u32PortId,
                                             &pstSetBufExtConf->stBufExtraConf, pstSetBufExtConf->bClearWholeBuf);
}

static MI_S32 _MI_DUMMY_IOCTL_SetInputPortBufExtConf(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_DUMMY_SetBufExtConf_t *pstSetBufExtConf = (MI_DUMMY_SetBufExtConf_t *)ptr;

    AUTO_LOCK(env, mi_dummyApiCallRwsem);

    return MI_DUMMY_IMPL_SetInputPortBufExtConf(pstSetBufExtConf->eModuleId, pstSetBufExtConf->u32DevId,
                                             pstSetBufExtConf->u32ChnId, pstSetBufExtConf->u32PortId,
                                             &pstSetBufExtConf->stBufExtraConf, pstSetBufExtConf->bClearWholeBuf);
}

static MI_S32 _MI_DUMMY_IOCTL_SetCmdqTimeoutConfig(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_DUMMY_IoctlSetCmdqTimeoutConfig_t *pstSetCmdqTimeoutConfig = (MI_DUMMY_IoctlSetCmdqTimeoutConfig_t *)ptr;

    AUTO_LOCK(env, mi_dummyApiCallRwsem);

    return MI_DUMMY_IMPL_ConfigCmdqTimeoutTag(pstSetCmdqTimeoutConfig->s32CmdqTimeoutTagConfig,
                                              pstSetCmdqTimeoutConfig->s32EventCmdConfig);
}

static MI_S32 _MI_DUMMY_IOCTL_GetPollfile(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                       s32Ret;
    MI_DUMMY_IoctlGetPollfile_t *pstGetPollfile = (MI_DUMMY_IoctlGetPollfile_t *)ptr;
    MI_SYS_ChnPort_t             stChnPort;
    void *                       pPrivateData = NULL;

    stChnPort.eModId   = pstGetPollfile->u32ModId;
    stChnPort.u32DevId = pstGetPollfile->u32DevId;
    stChnPort.u32ChnId = pstGetPollfile->u32ChnId;

    AUTO_LOCK(env, mi_dummyApiCallRwsem);

    s32Ret = MI_DUMMY_IMPL_GetPoll(&stChnPort, &pPrivateData, pstGetPollfile->s32Fd);
    pstGetPollfile->pPrivateData = pPrivateData;

    return s32Ret;
}

static MI_S32 _MI_DUMMY_IOCTL_GetStream(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_DUMMY_IoctlGetStream_t *pstGetStream = (MI_DUMMY_IoctlGetStream_t *)ptr;

    AUTO_LOCK(env, mi_dummyApiCallRwsem);

    return MI_DUMMY_IMPL_GetStream(pstGetStream->u32ModId, pstGetStream->u32DevId, pstGetStream->u32ChnId);
}

static MI_S32 _MI_DUMMY_IOCTL_GetInputPortFrameRate(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                         s32Ret;
    MI_DUMMY_IoctlPortFrameRate_t *pstInputPortFrameRate = (MI_DUMMY_IoctlPortFrameRate_t *)ptr;
    mi_sys_FrameRate_t             stFrameRate;

    AUTO_LOCK(env, mi_dummyApiCallRwsem);

    s32Ret = MI_DUMMY_IMPL_GetInputPortFrameRate(pstInputPortFrameRate->eModuleId, pstInputPortFrameRate->u8DevId,
                                                 pstInputPortFrameRate->u16ChnId, pstInputPortFrameRate->u32PortId,
                                                 &stFrameRate);
    if (s32Ret == MI_SUCCESS)
    {
        pstInputPortFrameRate->u32Num = stFrameRate.u32Num;
        pstInputPortFrameRate->u32Den = stFrameRate.u32Den;
    }

    return s32Ret;
}

static MI_S32 _MI_DUMMY_IOCTL_GetOutputPortFrameRate(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                         s32Ret;
    MI_DUMMY_IoctlPortFrameRate_t *pstOutputPortFrameRate = (MI_DUMMY_IoctlPortFrameRate_t *)ptr;
    mi_sys_FrameRate_t             stFrameRate;

    AUTO_LOCK(env, mi_dummyApiCallRwsem);

    s32Ret = MI_DUMMY_IMPL_GetOutputPortFrameRate(pstOutputPortFrameRate->eModuleId, pstOutputPortFrameRate->u8DevId,
                                                 pstOutputPortFrameRate->u16ChnId, pstOutputPortFrameRate->u32PortId,
                                                 &stFrameRate);
    if (s32Ret == MI_SUCCESS)
    {
        pstOutputPortFrameRate->u32Num = stFrameRate.u32Num;
        pstOutputPortFrameRate->u32Den = stFrameRate.u32Den;
    }

    return s32Ret;
}

static MI_DEVICE_IoctlWrapper_t g_ioctlTable[] = {
    {_MI_DUMMY_IOCTL_InitDev, sizeof(MI_DUMMY_DevParams_t)},
    {_MI_DUMMY_IOCTL_DeInitDev, sizeof(MI_DUMMY_DevParams_t)},
    {_MI_DUMMY_IOCTL_InitDevRel, sizeof(MI_DUMMY_DevParams_t)},
    {_MI_DUMMY_IOCTL_CreateChn, sizeof(MI_DUMMY_IoctlChnParams_t)},
    {_MI_DUMMY_IOCTL_DestroyChn, sizeof(MI_DUMMY_IoctlChnParams_t)},
    {_MI_DUMMY_IOCTL_StartChn, sizeof(MI_DUMMY_IoctlChnParams_t)},
    {_MI_DUMMY_IOCTL_StopChn, sizeof(MI_DUMMY_IoctlChnParams_t)},
    {_MI_DUMMY_IOCTL_SetChnParam, sizeof(MI_DUMMY_IoctlChnParams_t)},
    {_MI_DUMMY_IOCTL_SetMiuProtect, sizeof(MI_DUMMY_MiuProtect_t)},
    {_MI_DUMMY_IOCTL_PrivateAllocBuf, sizeof(MI_DUMMY_PrivateAllocBuf_t)},
    {_MI_DUMMY_IOCTL_PrivateFreeBuf, sizeof(MI_DUMMY_PrivateFreeBuf_t)},
    {_MI_DUMMY_IOCTL_GetModuleHeapName, sizeof(MI_DUMMY_GetModuleHeapName_t)},
    {_MI_DUMMY_IOCTL_SetInputPortBufExtConf, sizeof(MI_DUMMY_SetBufExtConf_t)},
    {_MI_DUMMY_IOCTL_SetOutputPortBufExtConf, sizeof(MI_DUMMY_SetBufExtConf_t)},
    {_MI_DUMMY_IOCTL_MsDelay, sizeof(MI_DUMMY_IoctlMsDelayParams_t)},
    {_MI_DUMMY_IOCTL_SetCmdqTimeoutConfig, sizeof(MI_DUMMY_IoctlSetCmdqTimeoutConfig_t)},
    {NULL, 0},
    {NULL, 0},
    {_MI_DUMMY_IOCTL_GetPollfile, sizeof(MI_DUMMY_IoctlGetPollfile_t)},
    {_MI_DUMMY_IOCTL_GetStream, sizeof(MI_DUMMY_IoctlGetStream_t)},
    {_MI_DUMMY_IOCTL_GetInputPortFrameRate, sizeof(MI_DUMMY_IoctlPortFrameRate_t)},
    {_MI_DUMMY_IOCTL_GetOutputPortFrameRate, sizeof(MI_DUMMY_IoctlPortFrameRate_t)},
};

static CamOsTsem_t gp_miDummyProcessConnect;

static void _MI_DUMMY_IOCTL_Insmod(const char *name)
{
    CamOsPrintf("module [%s] init\n", name);
    MI_DUMMY_IMPL_Insmod();
    CamOsTsemInit(&gp_miDummyProcessConnect, 1);
}

static void _MI_DUMMY_IOCTL_ProcessInit(MI_COMMON_Client_t *client)
{
    MI_COMMON_PROCESS_ResourceInfo_t stResInfo;

    CamOsMemset(&stResInfo, 0, sizeof(stResInfo));
    CamOsTsemDown(&gp_miDummyProcessConnect);
    MI_DUMMY_IMPL_Init();
    stResInfo.eModuleId     = E_MI_MODULE_ID_DUMMY;
    stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_0;
    stResInfo.s32Pid        = client->pid;
    stResInfo.u64Key        = DUMMY_RES_KEY(DUMMY_RES_MODULE, client->pstDevice->module_id);
    stResInfo.pPrivateData  = NULL;
    stResInfo.u32DataSize   = 0;
    MI_COMMON_PROCESS_AddResource(&stResInfo);
    CamOsTsemUp(&gp_miDummyProcessConnect);
}

static MI_S32 _MI_DUMMY_IOCTL_FreeResource(MI_COMMON_PROCESS_ResourceInfo_t *pstResInfo)
{
    MI_U32 u32KeyType = DUMMY_RES_KEY_TYPE(pstResInfo->u64Key);
    MI_U32 u32KeyVal  = DUMMY_RES_KEY_VAL(pstResInfo->u64Key);

    if (pstResInfo->eModuleId != E_MI_MODULE_ID_DUMMY)
        return -1;

    if (pstResInfo->eProcessLevel == E_MI_COMMON_RESOURCE_LEVEL_2 && u32KeyType == DUMMY_RES_CHN)
    {
        MI_ModuleId_e modId = DUMMY_RES_VAL_MOD(u32KeyVal);
        int           devId = DUMMY_RES_VAL_DEV(u32KeyVal);
        int           chnId = DUMMY_RES_VAL_CHN(u32KeyVal);

        CamOsPrintf("[MI_DUMMY] deinit mod%d Dev%d Chn%d \n", modId, devId, chnId);
        MI_DUMMY_IMPL_StopChn(modId, devId, chnId);
        MI_DUMMY_IMPL_DestroyChn(modId, devId, chnId);
    }
    else if (pstResInfo->eProcessLevel == E_MI_COMMON_RESOURCE_LEVEL_1 && u32KeyType == DUMMY_RES_DEV)
    {
        MI_ModuleId_e modId = DUMMY_RES_VAL_MOD(u32KeyVal);
        int           devId = DUMMY_RES_VAL_DEV(u32KeyVal);

        CamOsPrintf("[MI_DUMMY] deinit mod%d Dev%d \n", modId, devId);
        MI_DUMMY_IMPL_DeInitDev(modId, devId);
    }
    else if (pstResInfo->eProcessLevel == E_MI_COMMON_RESOURCE_LEVEL_0 && u32KeyType == DUMMY_RES_MODULE)
    {
        CamOsPrintf("[MI_DUMMY] deinit moduleinit level0\n");
        MI_DUMMY_IMPL_DeInit();
    }

    CamOsPrintf("[MI_DUMMY]Free Resource Process %d, %llx\n", pstResInfo->eProcessLevel, pstResInfo->u64Key);
    MI_COMMON_PROCESS_DelResource(pstResInfo);

    return MI_SUCCESS;
}

static void _MI_DUMMY_IOCTL_ProcessExit(MI_COMMON_Client_t *client)
{
    CamOsTsemDown(&gp_miDummyProcessConnect);
    CamOsPrintf("\0015client [%d] disconnected, module:%s\n", client->pid, client->pstDevice->name);
    MI_COMMON_PROCESS_Exit(E_MI_MODULE_ID_DUMMY, client->pid, _MI_DUMMY_IOCTL_FreeResource);
    CamOsTsemUp(&gp_miDummyProcessConnect);
}

MI_MODULE_IOCTL_DEFINE(dummy, E_MI_MODULE_ID_DUMMY, mi_dummyApiCallRwsem, g_ioctlTable, _MI_DUMMY_IOCTL_ProcessInit,
                       _MI_DUMMY_IOCTL_ProcessExit, _MI_DUMMY_IOCTL_Insmod, NULL, NULL, NULL, NULL, NULL);
