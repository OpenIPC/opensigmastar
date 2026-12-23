#include <linux/init.h>
#include <linux/ioctl.h>
#include <linux/kernel.h>
#include <linux/list.h>
#include <linux/module.h>
#include <linux/moduleparam.h>
#include <linux/string.h>

#include "mi_common_datatype.h"
#include "cam_os_wrapper.h"
#include "cam_proc_wrapper.h"
#include "../../include/common/mi_common_process.h"
#include "../../include/internal/kernel/mi_common_internal.h"
#include "../../include/internal/kernel/mi_device.h"
#include "mi_sys_datatype.h"
#include "mi_shadow_datatype.h"
#include "shadow_ioctl.h"
#include "../../../impl/shadow/mi_shadow_impl.h"

#define MI_SHADOW_CMD_MAX 14

#define MI_SHADOW_RES_KEY_INIT 0
#define MI_SHADOW_RES_KEY_DEV  1

#define MI_SHADOW_RES_KEY(func, val) (((MI_U64)(val) << 32) | (func))

#define AUTO_LOCK(env, rwsem)            \
    do                                   \
    {                                    \
        MI_DEVICE_Context_t *_env = env; \
        CamOsRwsemDownWrite(&rwsem);     \
        _env->pstRwsem = &rwsem;         \
        _env->bRwsem   = TRUE;           \
    } while (0)

CamProcEntry_t *MI_DEVICE_GetProcModuleDir(void);
void number_write(char *pBuf, int nLen, void *pData);
void number_show(CamProcSeqFile_t *m, void *pData);
void debug_write(char *pBuf, int nLen, void *pData);
void debug_show(CamProcSeqFile_t *m, void *pData);
void version_show(CamProcSeqFile_t *m, void *pData);

static CamOsRwsem_t mi_shadowApiCallRwsem;

MI_S32 MI_SHADOW_IOCTL_RegisterDev(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_SHADOW_RegisterDev_t *arg = (MI_SHADOW_RegisterDev_t *)ptr;
    MI_SHADOW_ModuleDevInfo_t *pstModDevInfo = &arg->stModDevInfo;
    MI_COMMON_ResourceInfo_t stResInfo;

    memset(&stResInfo, 0, sizeof(stResInfo));
    AUTO_LOCK(env, mi_shadowApiCallRwsem);
    s32Ret = MI_SHADOW_IMPL_RegisterDev(pstModDevInfo, &arg->hShadow);
    if (s32Ret == MI_SUCCESS)
    {
        MI_HANDLE hshadow = arg->hShadow;

        stResInfo.eModuleId     = E_MI_MODULE_ID_SHADOW;
        stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_1;
        stResInfo.s32Pid        = env->pstClient->pid;
        stResInfo.u64Key        = MI_SHADOW_RES_KEY(MI_SHADOW_RES_KEY_DEV, hshadow);
        stResInfo.pPrivateData  = NULL;
        stResInfo.u32DataSize   = 0;
        MI_COMMON_AddResource(&stResInfo);
    }
    return s32Ret;
}

MI_S32 MI_SHADOW_IOCTL_UnRegisterDev(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_SHADOW_UnRegisterDev_t *pstUnRegDevInfo = (MI_SHADOW_UnRegisterDev_t *)ptr;
    MI_HANDLE hshadow = pstUnRegDevInfo->hShadow;
    MI_COMMON_ResourceInfo_t stResInfo;

    memset(&stResInfo, 0, sizeof(stResInfo));
    AUTO_LOCK(env, mi_shadowApiCallRwsem);
    stResInfo.eModuleId     = E_MI_MODULE_ID_SHADOW;
    stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_1;
    stResInfo.s32Pid        = env->pstClient->pid;
    stResInfo.u64Key        = MI_SHADOW_RES_KEY(MI_SHADOW_RES_KEY_DEV, hshadow);
    stResInfo.pPrivateData  = NULL;
    stResInfo.u32DataSize   = 0;
    s32Ret = MI_COMMON_DelResource(&stResInfo);
    if (s32Ret == MI_SUCCESS)
    {
        s32Ret = MI_SHADOW_IMPL_UnRegisterDev(pstUnRegDevInfo->hShadow);
        if (s32Ret != MI_SUCCESS)
        {
            MI_COMMON_AddResource(&stResInfo);
        }
    }
    return s32Ret;
}

MI_S32 MI_SHADOW_IOCTL_GetOutputPortBuf(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_SHADOW_GetOutputPortBuf_t *arg = (MI_SHADOW_GetOutputPortBuf_t *)ptr;
    MI_SHADOW_GetPortBuf_t *pstGetPortBuf = &arg->stGetPortBuf;
    MI_SYS_BufConf_t *pstBufCfg = &arg->stBufCfg;

    AUTO_LOCK(env, mi_shadowApiCallRwsem);
    s32Ret = MI_SHADOW_IMPL_GetOutputPortBuf(pstGetPortBuf->hShadow, pstGetPortBuf->u32ChnId, pstGetPortBuf->u32PortId, pstBufCfg,
                                             &pstGetPortBuf->stBufInfo, &arg->bBlockedByRateCtrl, &pstGetPortBuf->hBufHandle);
    return s32Ret;
}

MI_S32 MI_SHADOW_IOCTL_GetInputPortBuf(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_SHADOW_GetPortBuf_t *pstGetPortBuf = (MI_SHADOW_GetPortBuf_t *)ptr;

    AUTO_LOCK(env, mi_shadowApiCallRwsem);
    s32Ret = MI_SHADOW_IMPL_GetInputPortBuf(pstGetPortBuf->hShadow, pstGetPortBuf->u32ChnId, pstGetPortBuf->u32PortId,
                                            &pstGetPortBuf->stBufInfo, &pstGetPortBuf->hBufHandle);
    return s32Ret;
}

MI_S32 MI_SHADOW_IOCTL_FinishBuf(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_SHADOW_FinishBuf_t *pstFinishBuf = (MI_SHADOW_FinishBuf_t *)ptr;

    AUTO_LOCK(env, mi_shadowApiCallRwsem);
    s32Ret = MI_SHADOW_IMPL_FinishBuf(pstFinishBuf->hShadow, pstFinishBuf->hBufHandle);
    return s32Ret;
}

MI_S32 MI_SHADOW_IOCTL_RewindBuf(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_SHADOW_FinishBuf_t *pstRewindBuf = (MI_SHADOW_FinishBuf_t *)ptr;

    AUTO_LOCK(env, mi_shadowApiCallRwsem);
    s32Ret = MI_SHADOW_IMPL_RewindBuf(pstRewindBuf->hShadow, pstRewindBuf->hBufHandle);
    return s32Ret;
}

MI_S32 MI_SHADOW_IOCTL_WaitOnInputTaskAvailable(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_SHADOW_WaitOnInputTaskAvailable_t *pstWaitOnInputTaskAvailable = (MI_SHADOW_WaitOnInputTaskAvailable_t *)ptr;

    s32Ret = MI_SHADOW_IMPL_WaitOnInputTaskAvailable(pstWaitOnInputTaskAvailable->hShadow, pstWaitOnInputTaskAvailable->u32TimeOutMs);
    return s32Ret;
}

MI_S32 MI_SHADOW_IOCTL_WaitCallback(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_SHADOW_CallbackInfo_t *pstCallbackInfo = (MI_SHADOW_CallbackInfo_t *)ptr;

    s32Ret = MI_SHADOW_IMPL_WaitCallBack(pstCallbackInfo->hShadow, pstCallbackInfo->s32TimeOutMs, &pstCallbackInfo->stChnCurryPort,
                                         &pstCallbackInfo->stChnPeerPort, &pstCallbackInfo->argc, pstCallbackInfo->argv,
                                         &pstCallbackInfo->eCallbackEvent);
    return s32Ret;
}

MI_S32 MI_SHADOW_IOCTL_SetCallbackResult(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_SHADOW_SetCallbackResult_t *pstSetCallbackResult = (MI_SHADOW_SetCallbackResult_t *)ptr;

    MI_SHADOW_IMPL_SetCallbackResult(pstSetCallbackResult->hShadow, pstSetCallbackResult->s32Result);
    return MI_SUCCESS;
}

MI_S32 MI_SHADOW_IOCTL_SetChannelStatus(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_SHADOW_SetChannelStatus_t *pstSetChnStatus = (MI_SHADOW_SetChannelStatus_t *)ptr;

    return MI_SHADOW_IMPL_SetChannelStatus(pstSetChnStatus->hShadow, pstSetChnStatus->u32ChnId, pstSetChnStatus->u32PortId,
                                           pstSetChnStatus->bEnable, pstSetChnStatus->bChn, pstSetChnStatus->bInputPort);
}

MI_S32 MI_SHADOW_IOCTL_SetInputPortBufExtConf(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_SHADOW_SetPortExtraConf_t *pstSetPortExtraConf = (MI_SHADOW_SetPortExtraConf_t *)ptr;

    return MI_SHADOW_IMPL_SetInputPortBufExtConf(pstSetPortExtraConf->hShadow, pstSetPortExtraConf->u32ChnId, pstSetPortExtraConf->u32PortId,
                                                 &pstSetPortExtraConf->stBufExtraConf);
}

MI_S32 MI_SHADOW_IOCTL_SetOutputPortBufExtConf(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_SHADOW_SetPortExtraConf_t *pstSetPortExtraConf = (MI_SHADOW_SetPortExtraConf_t *)ptr;

    return MI_SHADOW_IMPL_SetOutputPortBufExtConf(pstSetPortExtraConf->hShadow, pstSetPortExtraConf->u32ChnId, pstSetPortExtraConf->u32PortId,
                                                  &pstSetPortExtraConf->stBufExtraConf);
}

MI_S32 MI_SHADOW_IOCTL_ExitEventThread(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_SHADOW_UnRegisterDev_t *pstUnRegDevInfo = (MI_SHADOW_UnRegisterDev_t *)ptr;

    AUTO_LOCK(env, mi_shadowApiCallRwsem);
    s32Ret = MI_SHADOW_IMPL_ExitEventThread(pstUnRegDevInfo->hShadow);
    return s32Ret;
}

MI_S32 MI_SHADOW_IOCTL_CopyDumpBufFromUser(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_SHADOW_CopyDumpBufFromUser_t *pstDumpBuf = (MI_SHADOW_CopyDumpBufFromUser_t *)ptr;

    AUTO_LOCK(env, mi_shadowApiCallRwsem);
    s32Ret = MI_SHADOW_IMPL_CopyDumpBufFromUser(pstDumpBuf->hShadow, pstDumpBuf->pDumpBuf);
    return s32Ret;
}

static MI_DEVICE_WrapperFunction_t g_ioctlTable[MI_SHADOW_CMD_MAX] = {
    [0]  = MI_SHADOW_IOCTL_RegisterDev,
    [1]  = MI_SHADOW_IOCTL_UnRegisterDev,
    [2]  = MI_SHADOW_IOCTL_GetOutputPortBuf,
    [3]  = MI_SHADOW_IOCTL_GetInputPortBuf,
    [4]  = MI_SHADOW_IOCTL_FinishBuf,
    [5]  = MI_SHADOW_IOCTL_RewindBuf,
    [6]  = MI_SHADOW_IOCTL_WaitOnInputTaskAvailable,
    [7]  = MI_SHADOW_IOCTL_WaitCallback,
    [8]  = MI_SHADOW_IOCTL_SetCallbackResult,
    [9]  = MI_SHADOW_IOCTL_SetChannelStatus,
    [10] = MI_SHADOW_IOCTL_SetInputPortBufExtConf,
    [11] = MI_SHADOW_IOCTL_SetOutputPortBufExtConf,
    [12] = MI_SHADOW_IOCTL_ExitEventThread,
    [13] = MI_SHADOW_IOCTL_CopyDumpBufFromUser,
};

static void MI_SHADOW_IOCTL_Insmod(const char *name)
{
    CamOsPrintf("module [%s] init\n", name);
}

static inline MI_S32 MI_SHADOW_IOCTL_FreeResource(MI_COMMON_ResourceInfo_t *pstResInfo)
{
    if (pstResInfo->eModuleId != E_MI_MODULE_ID_SHADOW)
    {
        return -1;
    }

    switch (pstResInfo->eProcessLevel)
    {
        case E_MI_COMMON_RESOURCE_LEVEL_1:
            if ((MI_U32)pstResInfo->u64Key == MI_SHADOW_RES_KEY_DEV)
            {
                MI_SHADOW_IMPL_UnRegisterDev((MI_HANDLE)(pstResInfo->u64Key >> 32));
                printk(KERN_NOTICE "[MI_SHADOW] UnRegisterDev\n");
            }
            break;
        case E_MI_COMMON_RESOURCE_LEVEL_0:
            if ((MI_U32)pstResInfo->u64Key == MI_SHADOW_RES_KEY_INIT)
            {
                MI_SHADOW_IMPL_DeInit();
            }
            printk(KERN_NOTICE "[MI_SHADOW] DeInit\n");
            break;
        default:
            break;
    }

    printk(KERN_NOTICE "[MI_SHADOW] Free Resource Process %d, %llx\n", pstResInfo->eProcessLevel, pstResInfo->u64Key);
    MI_COMMON_DelResource(pstResInfo);
    return MI_SUCCESS;
}

static void MI_SHADOW_IOCTL_ProcessInit(MI_COMMON_Client_t *client)
{
    MI_COMMON_ResourceInfo_t stResInfo;

    memset(&stResInfo, 0, sizeof(stResInfo));
    printk(KERN_NOTICE "client [%d] connected, module:%s\n", client->pid, client->pstDevice->name);
    MI_SHADOW_IMPL_Init();
    stResInfo.eModuleId     = E_MI_MODULE_ID_SHADOW;
    stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_0;
    stResInfo.s32Pid        = client->pid;
    stResInfo.u64Key        = MI_SHADOW_RES_KEY(MI_SHADOW_RES_KEY_INIT, 0);
    stResInfo.pPrivateData  = NULL;
    stResInfo.u32DataSize   = 0;
    MI_COMMON_AddResource(&stResInfo);
}

static void MI_SHADOW_IOCTL_ProcessExit(MI_COMMON_Client_t *client)
{
    printk(KERN_NOTICE "client [%d] disconnected, module:%s\n", client->pid, client->pstDevice->name);
    MI_COMMON_ProcessExit(E_MI_MODULE_ID_SHADOW, client->pid, MI_SHADOW_IOCTL_FreeResource);
}


static MI_DEVICE_Object_t shadow__midevice = {
    .name         = "shadow",
    .module_id    = E_MI_MODULE_ID_SHADOW,
    .minor        = 0,
    .ioctl_table  = g_ioctlTable,
    .table_size   = MI_SHADOW_CMD_MAX,
    .connected    = MI_SHADOW_IOCTL_ProcessInit,
    .disconnected = MI_SHADOW_IOCTL_ProcessExit,
    .pstRwsem     = &mi_shadowApiCallRwsem,
};

static MI_DBG_LEVEL_e shadow_debug_level = MI_DBG_WRN;
static char           shadow_debug_file[256];
static char           shadow_debug_func[256];
module_param(shadow_debug_level, uint, 0644);
module_param_string(shadow_debug_file, shadow_debug_file, sizeof(shadow_debug_file), 0644);
module_param_string(shadow_debug_func, shadow_debug_func, sizeof(shadow_debug_func), 0644);

static CamProcEntry_t *debug_level_file;
static CamProcEntry_t *debug_file_file;
static CamProcEntry_t *debug_func_file;
static CamProcEntry_t *module_version_file;

MI_MODULE_Insmod shadow__Insmod __initdata = MI_SHADOW_IOCTL_Insmod;
MI_MODULE_Rmmod shadow__Rmmod   __exitdata;

int __init shadow__module_init(void)
{
    INIT_LIST_HEAD(&shadow__midevice.list);
    CamOsRwsemInit(&mi_shadowApiCallRwsem);
    shadow__midevice.dir   = CamProcMkdir("mi_shadow", MI_DEVICE_GetProcModuleDir());
    debug_level_file    = CamProcCreate("debug_level", shadow__midevice.dir, number_show, number_write, &shadow_debug_level);
    debug_file_file     = CamProcCreate("debug_file", shadow__midevice.dir, debug_show, debug_write, shadow_debug_file);
    debug_func_file     = CamProcCreate("debug_func", shadow__midevice.dir, debug_show, debug_write, shadow_debug_func);
    module_version_file = CamProcCreate("module_version_file", shadow__midevice.dir, version_show, NULL,
                                        "Sigmastar Module version: project_commit.699b9f2 sdk_commit.7d2dfd4 "
                                        "mhal_commit.f76c372 build_time.20240618152505");
    if (shadow__Insmod)
    {
        shadow__Insmod(shadow__midevice.name);
    }

    return MI_DEVICE_Register(&shadow__midevice);
}

void __exit shadow__module_exit(void)
{
    MI_DEVICE_Unregister(&shadow__midevice);
    if (shadow__Rmmod)
    {
        shadow__Rmmod(shadow__midevice.name);
    }
    CamProcRemoveEntry("debug_level", shadow__midevice.dir);
    CamProcRemoveEntry("debug_file", shadow__midevice.dir);
    CamProcRemoveEntry("debug_func", shadow__midevice.dir);
    CamProcRemoveEntry("module_version_file", shadow__midevice.dir);
    CamProcRemoveEntry("mi_shadow", MI_DEVICE_GetProcModuleDir());
    CamOsRwsemDeinit(&mi_shadowApiCallRwsem);
}

CamProcEntry_t *MI_DEVICE_GetSelfDir_shadow(void)
{
    return shadow__midevice.dir;
}

MI_DEVICE_Object_t *MI_DEVICE_Instance_shadow(void)
{
    return &shadow__midevice;
}

MI_BOOL IS_PRINT_MATCH_shadow(int level, const char *file, const char *func)
{
    const char *p = NULL;

    if (level <= shadow_debug_level)
    {
        return TRUE;
    }

    if (shadow_debug_file[0])
    {
        p = strrchr(file, '/');
        if (p)
        {
            file = p + 1;
        }
        if (strstr(shadow_debug_file, file))
        {
            return TRUE;
        }
    }

    if (shadow_debug_func[0] && strstr(shadow_debug_func, func))
    {
        return TRUE;
    }

    return FALSE;
}

MI_DEVICE_WrapperFunction_t MI_DEVICE_WrapperFunction_shadow(int cmd)
{
    if (_IOC_NR(cmd) < MI_SHADOW_CMD_MAX)
    {
        return g_ioctlTable[_IOC_NR(cmd)];
    }

    return NULL;
}
