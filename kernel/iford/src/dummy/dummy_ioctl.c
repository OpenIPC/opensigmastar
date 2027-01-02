#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "internal/kernel/mi_common_internal.h"
#include "internal/kernel/mi_device.h"
#include "internal/kernel/mi_print.h"
#include "mi_sys_datatype.h"
#include "sys/mi_sys_internal.h"
#include "dummy_ioctl.h"
#include "mi_dummy_impl.h"
#include "internal/kernel/mi_module_ioctl.h"

static CamOsRwsem_t mi_dummyApiCallRwsem;

static MI_S32 MI_DUMMY_IOCTL_CreateChn(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_DUMMY_IoctlChnParams_t *arg       = (MI_DUMMY_IoctlChnParams_t *)ptr;
    MI_ModuleId_e              eModuleId = arg->eModuleId;
    MI_U32                     u32DevId  = arg->u32DevId;
    MI_S32                     u32Chnid  = arg->u32Chnid;

    AUTO_LOCK(env, mi_dummyApiCallRwsem);

    return MI_DUMMY_IMPL_CreateChn(eModuleId, u32DevId, u32Chnid);
}

static MI_S32 MI_DUMMY_IOCTL_DestroyChn(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_DUMMY_IoctlChnParams_t *arg       = (MI_DUMMY_IoctlChnParams_t *)ptr;
    MI_ModuleId_e              eModuleId = arg->eModuleId;
    MI_U32                     u32DevId  = arg->u32DevId;
    MI_S32                     u32Chnid  = arg->u32Chnid;

    AUTO_LOCK(env, mi_dummyApiCallRwsem);

    return MI_DUMMY_IMPL_DestroyChn(eModuleId, u32DevId, u32Chnid);
}

static MI_S32 MI_DUMMY_IOCTL_StartChn(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_DUMMY_IoctlChnParams_t *arg       = (MI_DUMMY_IoctlChnParams_t *)ptr;
    MI_ModuleId_e              eModuleId = arg->eModuleId;
    MI_U32                     u32DevId  = arg->u32DevId;
    MI_S32                     u32Chnid  = arg->u32Chnid;

    AUTO_LOCK(env, mi_dummyApiCallRwsem);

    return MI_DUMMY_IMPL_StartChn(eModuleId, u32DevId, u32Chnid);
}

static MI_S32 MI_DUMMY_IOCTL_StopChn(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_DUMMY_IoctlChnParams_t *arg       = (MI_DUMMY_IoctlChnParams_t *)ptr;
    MI_ModuleId_e              eModuleId = arg->eModuleId;
    MI_U32                     u32DevId  = arg->u32DevId;
    MI_S32                     u32Chnid  = arg->u32Chnid;

    AUTO_LOCK(env, mi_dummyApiCallRwsem);

    return MI_DUMMY_IMPL_StopChn(eModuleId, u32DevId, u32Chnid);
}

static MI_S32 MI_DUMMY_IOCTL_SetChnParam(MI_DEVICE_Context_t *env, void *ptr)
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

static MI_S32 MI_DUMMY_IOCTL_MsDelay(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_DUMMY_IoctlMsDelayParams_t *pMsDelayParam = (MI_DUMMY_IoctlMsDelayParams_t *)ptr;

    AUTO_LOCK(env, mi_dummyApiCallRwsem);

    return MI_DUMMY_IMPL_MsDelay(pMsDelayParam->u32Ms);
}

static MI_S32 MI_DUMMY_IOCTL_InitDev(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_DUMMY_DevParams_t *    arg = (MI_DUMMY_DevParams_t *)ptr;
    MI_DUMMY_IMPL_InitParam_t stInitParam;

    stInitParam.bNeedCmdq = arg->bNeedCmdq;
    stInitParam.eModuleId = arg->eModuleId;
    stInitParam.u32DevId  = arg->u32DevId;

    AUTO_LOCK(env, mi_dummyApiCallRwsem);

    return MI_DUMMY_IMPL_InitDev(&stInitParam);
}

static MI_S32 MI_DUMMY_IOCTL_DeInitDev(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_DUMMY_DevParams_t *arg       = (MI_DUMMY_DevParams_t *)ptr;
    MI_ModuleId_e         eModuleId = arg->eModuleId;
    MI_U32                u32DevId  = arg->u32DevId;

    AUTO_LOCK(env, mi_dummyApiCallRwsem);

    return MI_DUMMY_IMPL_DeInitDev(eModuleId, u32DevId);
}

static MI_S32 MI_DUMMY_IOCTL_SetMiuProtect(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_DUMMY_Miu_Protect_t *pstMiuProtect = (MI_DUMMY_Miu_Protect_t *)ptr;

    AUTO_LOCK(env, mi_dummyApiCallRwsem);

    return MI_DUMMY_IMPL_SetMiuProtect((MI_U8 *)pstMiuProtect->szMMAHeapName, pstMiuProtect->au32ClientId,
                                       pstMiuProtect->u32ClientIdNum, pstMiuProtect->flag);
}

static MI_S32 MI_DUMMY_IOCTL_PrivateAllocBuf(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_DUMMY_PrivateAllocBuf_t *pstAllocBuf = (MI_DUMMY_PrivateAllocBuf_t *)ptr;
    MI_SYS_AllocInfo_t          stAllocInfo;

    stAllocInfo.bTail    = pstAllocBuf->bTail;
    stAllocInfo.u32Align = pstAllocBuf->u32Align;

    AUTO_LOCK(env, mi_dummyApiCallRwsem);

    return MI_DUMMY_IMPL_PrivateAllocBuf(pstAllocBuf->eModuleId, pstAllocBuf->u32DevId, pstAllocBuf->s32Chnid,
                                         pstAllocBuf->szMMAHeapName, pstAllocBuf->u8BufName, pstAllocBuf->u32blkSize,
                                         &pstAllocBuf->phyAddr, &stAllocInfo);
}

static MI_S32 MI_DUMMY_IOCTL_PrivateFreeBuf(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_DUMMY_PrivateFreeBuf_t *pstFreeBuf = (MI_DUMMY_PrivateFreeBuf_t *)ptr;

    AUTO_LOCK(env, mi_dummyApiCallRwsem);

    return MI_DUMMY_IMPL_PrivateFreeBuf(pstFreeBuf->eModuleId, pstFreeBuf->u32DevId, pstFreeBuf->s32Chnid,
                                        pstFreeBuf->phyAddr);
}

static MI_S32 MI_DUMMY_IOCTL_GetModuleHeapName(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_DUMMY_GetModuleHeapName_t *pstModuleHeap = (MI_DUMMY_GetModuleHeapName_t *)ptr;

    AUTO_LOCK(env, mi_dummyApiCallRwsem);

    return MI_DUMMY_IMPL_GetModuleHeapName(pstModuleHeap->eModuleId, pstModuleHeap->u32DevId,
                                           pstModuleHeap->szMMAHeapName, sizeof(pstModuleHeap->szMMAHeapName),
                                           pstModuleHeap->u32Size);
}

static MI_S32 MI_DUMMY_IOCTL_SetOutputPortBufExtConf(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_DUMMY_SetBufExtConf_t *pstSetBufExtConf = (MI_DUMMY_SetBufExtConf_t *)ptr;

    AUTO_LOCK(env, mi_dummyApiCallRwsem);

    return MI_DUMMY_IMPL_SetOutputPortBufExtConf(pstSetBufExtConf->eModuleId, pstSetBufExtConf->u32DevId,
                                             pstSetBufExtConf->u32ChnId, pstSetBufExtConf->u32PortId,
                                             &pstSetBufExtConf->stBufExtraConf, pstSetBufExtConf->bClearWholeBuf);
}

static MI_S32 MI_DUMMY_IOCTL_SetInputPortBufExtConf(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_DUMMY_SetBufExtConf_t *pstSetBufExtConf = (MI_DUMMY_SetBufExtConf_t *)ptr;

    AUTO_LOCK(env, mi_dummyApiCallRwsem);

    return MI_DUMMY_IMPL_SetInputPortBufExtConf(pstSetBufExtConf->eModuleId, pstSetBufExtConf->u32DevId,
                                             pstSetBufExtConf->u32ChnId, pstSetBufExtConf->u32PortId,
                                             &pstSetBufExtConf->stBufExtraConf, pstSetBufExtConf->bClearWholeBuf);
}

static MI_S32 MI_DUMMY_IOCTL_SetCmdqTimeoutConfig(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_DUMMY_IoctlSetCmdqTimeoutConfig_t *pstSetCmdqTimeoutConfig = (MI_DUMMY_IoctlSetCmdqTimeoutConfig_t *)ptr;

    AUTO_LOCK(env, mi_dummyApiCallRwsem);

    return MI_DUMMY_IMPL_ConfigCmdqTimeoutTag(pstSetCmdqTimeoutConfig->s32CmdqTimeoutTagConfig,
                                              pstSetCmdqTimeoutConfig->s32EventCmdConfig);
}

static MI_S32 MI_DUMMY_IOCTL_SetRambufConfig(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_DUMMY_IoctlSetRambufConfig_t *pstSetRambufConfig = (MI_DUMMY_IoctlSetRambufConfig_t *)ptr;

    AUTO_LOCK(env, mi_dummyApiCallRwsem);

    return MI_DUMMY_IMPL_SetRambufConfig(pstSetRambufConfig->s32RamSizeConfig, pstSetRambufConfig->s32RamTypeCfg);
}

static MI_S32 MI_DUMMY_IOCTL_GetRambufStatus(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_DUMMY_IoctlGetRambufStauts_t *pstGetRambufStatus = (MI_DUMMY_IoctlGetRambufStauts_t *)ptr;

    AUTO_LOCK(env, mi_dummyApiCallRwsem);

    return MI_DUMMY_IMPL_GetRambufStatus(pstGetRambufStatus->u8DevId, &pstGetRambufStatus->s32RamSize,
                                         &pstGetRambufStatus->s32RamTypeInDev);
}

static MI_DEVICE_IoctlWrapper_t g_ioctlTable[] = {
    {MI_DUMMY_IOCTL_InitDev, sizeof(MI_DUMMY_DevParams_t)},
    {MI_DUMMY_IOCTL_DeInitDev, sizeof(MI_DUMMY_DevParams_t)},
    {MI_DUMMY_IOCTL_CreateChn, sizeof(MI_DUMMY_IoctlChnParams_t)},
    {MI_DUMMY_IOCTL_DestroyChn, sizeof(MI_DUMMY_IoctlChnParams_t)},
    {MI_DUMMY_IOCTL_StartChn, sizeof(MI_DUMMY_IoctlChnParams_t)},
    {MI_DUMMY_IOCTL_StopChn, sizeof(MI_DUMMY_IoctlChnParams_t)},
    {MI_DUMMY_IOCTL_SetChnParam, sizeof(MI_DUMMY_IoctlChnParams_t)},
    {MI_DUMMY_IOCTL_SetMiuProtect, sizeof(MI_DUMMY_Miu_Protect_t)},
    {MI_DUMMY_IOCTL_PrivateAllocBuf, sizeof(MI_DUMMY_PrivateAllocBuf_t)},
    {MI_DUMMY_IOCTL_PrivateFreeBuf, sizeof(MI_DUMMY_PrivateFreeBuf_t)},
    {MI_DUMMY_IOCTL_GetModuleHeapName, sizeof(MI_DUMMY_GetModuleHeapName_t)},
    {MI_DUMMY_IOCTL_SetInputPortBufExtConf, sizeof(MI_DUMMY_SetBufExtConf_t)},
    {MI_DUMMY_IOCTL_SetOutputPortBufExtConf, sizeof(MI_DUMMY_SetBufExtConf_t)},
    {MI_DUMMY_IOCTL_MsDelay, sizeof(MI_DUMMY_IoctlMsDelayParams_t)},
    {MI_DUMMY_IOCTL_SetCmdqTimeoutConfig, sizeof(MI_DUMMY_IoctlSetCmdqTimeoutConfig_t)},
    {MI_DUMMY_IOCTL_SetRambufConfig, sizeof(MI_DUMMY_IoctlSetRambufConfig_t)},
    {MI_DUMMY_IOCTL_GetRambufStatus, sizeof(MI_DUMMY_IoctlGetRambufStauts_t)},
};

static CamOsTsem_t g_miDummyProcessConnect;

static void MI_DUMMY_IOCTL_Insmod(const char *name)
{
    CamOsPrintf("module [%s] init\n", name);
    MI_DUMMY_IMPL_Insmod();
    CamOsTsemInit(&g_miDummyProcessConnect, 1);
}

static void MI_DUMMY_IOCTL_ProcessInit(MI_COMMON_Client_t *client)
{
    CamOsTsemDown(&g_miDummyProcessConnect);
    CamOsPrintf("\0015client [%d] connected, module:%s\n", client->pid, client->pstDevice->name);
    MI_DUMMY_IMPL_Init();
    CamOsTsemUp(&g_miDummyProcessConnect);
}

static void MI_DUMMY_IOCTL_ProcessExit(MI_COMMON_Client_t *client)
{
    CamOsTsemDown(&g_miDummyProcessConnect);
    CamOsPrintf("\0015client [%d] disconnected, module:%s\n", client->pid, client->pstDevice->name);
    MI_DUMMY_IMPL_DeInit();
    CamOsTsemUp(&g_miDummyProcessConnect);
}

MI_MODULE_IOCTL_DEFINE(dummy, E_MI_MODULE_ID_DUMMY, mi_dummyApiCallRwsem, g_ioctlTable, MI_DUMMY_IOCTL_ProcessInit,
                       MI_DUMMY_IOCTL_ProcessExit, MI_DUMMY_IOCTL_Insmod, NULL, NULL, NULL, NULL, NULL);
