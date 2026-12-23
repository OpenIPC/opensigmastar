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
#include "mi_ldc_datatype.h"
#include "../../include/ldc/mi_eptz_linux.h"
#include "../../../impl/ldc/mi_ldc_impl_datatype.h"
#include "ldc_ioctl.h"
#include "../../../impl/ldc/mi_ldc_impl.h"
#include "../../../mhal/include/ldc/mhal_ldc.h"

#define AUTO_LOCK(env, rwsem)            \
    do                                   \
    {                                    \
        MI_DEVICE_Context_t *_env = env; \
        CamOsRwsemDownWrite(&rwsem);     \
        _env->pstRwsem = &rwsem;         \
        _env->bRwsem   = TRUE;           \
    } while (0)

#define MI_LDC_RES_KEY_INIT 0
#define MI_LDC_RES_KEY_DEV  1
#define MI_LDC_RES_KEY_CHN  2

#define MI_LDC_RES_KEY(func, val)      (((MI_U64)(val) << 32) | (func))
#define MI_LDC_RES_CHN_VAL(dev, chn)   (((dev) << 8) | (chn))
#define MI_LDC_RES_FILL(res, level, key, pid)            \
    do                                                   \
    {                                                    \
        (res)->eModuleId     = E_MI_MODULE_ID_LDC;       \
        (res)->eProcessLevel = level;                    \
        (res)->u64Key        = key;                      \
        (res)->pPrivateData  = NULL;                     \
        (res)->u32DataSize   = 0;                        \
        (res)->s32Pid        = pid;                      \
    } while (0)

typedef enum
{
    E_MI_LDC_CMD_CREATE_DEVICE = 0,
    E_MI_LDC_CMD_DESTROY_DEVICE,
    E_MI_LDC_CMD_CREATE_CHANNEL,
    E_MI_LDC_CMD_DESTROY_CHANNEL,
    E_MI_LDC_CMD_GET_OUTPUT_PORT_ATTR,
    E_MI_LDC_CMD_SET_OUTPUT_PORT_ATTR,
    E_MI_LDC_CMD_START_CHANNEL,
    E_MI_LDC_CMD_STOP_CHANNEL,
    E_MI_LDC_CMD_SET_CHN_PARAM,
    E_MI_LDC_CMD_DO_LUT_DIRECT_TASK,
    E_MI_LDC_CMD_GET_CHN_ATTR,
    E_MI_LDC_CMD_ATTACH_TO_CHN,
    E_MI_LDC_CMD_DETACH_FROM_CHN,
    E_MI_LDC_CMD_MAX,
} MI_LDC_Cmd_e;

CamProcEntry_t *MI_DEVICE_GetProcModuleDir(void);
void            number_write(char *pBuf, int nLen, void *pData);
void            number_show(CamProcSeqFile_t *m, void *pData);
void            debug_write(char *pBuf, int nLen, void *pData);
void            debug_show(CamProcSeqFile_t *m, void *pData);
void            version_show(CamProcSeqFile_t *m, void *pData);

static CamOsRwsem_t mi_ldcApiCallRwsem;

static MI_S32 MI_LDC_IOCTL_CreateDevice(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                   s32Ret       = MI_SUCCESS;
    MI_LDC_CreateDevice_t *  pstCreateDev = (MI_LDC_CreateDevice_t *)ptr;
    MI_COMMON_ResourceInfo_t stResInfo;

    memset(&stResInfo, 0, sizeof(stResInfo));

    AUTO_LOCK(env, mi_ldcApiCallRwsem);
    s32Ret = MI_LDC_IMPL_CreateDevice(pstCreateDev->devId);
    if (s32Ret == MI_SUCCESS)
    {
        MI_LDC_RES_FILL(&stResInfo, E_MI_COMMON_RESOURCE_LEVEL_1, MI_LDC_RES_KEY(MI_LDC_RES_KEY_DEV, pstCreateDev->devId), env->pstClient->pid);
        MI_COMMON_AddResource(&stResInfo);
    }
    return s32Ret;
}

static MI_S32 MI_LDC_IOCTL_DestroyDevice(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                   s32Ret = MI_SUCCESS;
    MI_LDC_DEV               devId  = *(MI_LDC_DEV *)ptr;
    MI_COMMON_ResourceInfo_t stResInfo;

    memset(&stResInfo, 0, sizeof(stResInfo));

    AUTO_LOCK(env, mi_ldcApiCallRwsem);
    MI_LDC_RES_FILL(&stResInfo, E_MI_COMMON_RESOURCE_LEVEL_1, MI_LDC_RES_KEY(MI_LDC_RES_KEY_DEV, devId), env->pstClient->pid);
    s32Ret = MI_COMMON_DelResource(&stResInfo);
    if (s32Ret == MI_SUCCESS)
    {
        s32Ret = MI_LDC_IMPL_DestroyDevice(devId);
        if (s32Ret != MI_SUCCESS)
        {
            MI_COMMON_AddResource(&stResInfo);
        }
    }
    return s32Ret;
}

static MI_S32 MI_LDC_IOCTL_CreateChannel(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                   s32Ret = MI_SUCCESS;
    MI_LDC_CreateChannel_t   stCreateChnInfo;
    MI_COMMON_ResourceInfo_t stResInfo;

    memcpy(&stCreateChnInfo, ptr, sizeof(MI_LDC_CreateChannel_t));
    memset(&stResInfo, 0, sizeof(stResInfo));

    AUTO_LOCK(env, mi_ldcApiCallRwsem);
    s32Ret = MI_LDC_IMPL_CreateChannelV3(stCreateChnInfo.devId, stCreateChnInfo.chnId, &stCreateChnInfo.stChnnAttr);
    if (s32Ret == MI_SUCCESS)
    {
        MI_U32 u32KeyVal = MI_LDC_RES_CHN_VAL(stCreateChnInfo.devId, stCreateChnInfo.chnId);

        MI_LDC_RES_FILL(&stResInfo, E_MI_COMMON_RESOURCE_LEVEL_2, MI_LDC_RES_KEY(MI_LDC_RES_KEY_CHN, u32KeyVal), env->pstClient->pid);
        MI_COMMON_AddResource(&stResInfo);
    }
    return s32Ret;
}

static MI_S32 MI_LDC_IOCTL_DestroyChannel(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                   s32Ret           = MI_SUCCESS;
    MI_LDC_DestroyChannel_t  stDestroyChnInfo = *(MI_LDC_DestroyChannel_t *)ptr;
    MI_U32                   u32KeyVal        = MI_LDC_RES_CHN_VAL(stDestroyChnInfo.devId, stDestroyChnInfo.chnId);
    MI_COMMON_ResourceInfo_t stResInfo;

    memset(&stResInfo, 0, sizeof(stResInfo));

    AUTO_LOCK(env, mi_ldcApiCallRwsem);
    MI_LDC_RES_FILL(&stResInfo, E_MI_COMMON_RESOURCE_LEVEL_2, MI_LDC_RES_KEY(MI_LDC_RES_KEY_CHN, u32KeyVal), env->pstClient->pid);
    s32Ret = MI_COMMON_DelResource(&stResInfo);
    if (s32Ret == MI_SUCCESS)
    {
        s32Ret = MI_LDC_IMPL_DestroyChannel(stDestroyChnInfo.devId, stDestroyChnInfo.chnId);
        if (s32Ret != MI_SUCCESS)
        {
            MI_COMMON_AddResource(&stResInfo);
        }
    }
    return s32Ret;
}

static MI_S32 MI_LDC_IOCTL_SetOutputPortAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                      s32Ret           = MI_SUCCESS;
    MI_LDC_SetOutputPortAttr_t *pstSetOutputAttr = (MI_LDC_SetOutputPortAttr_t *)ptr;

    AUTO_LOCK(env, mi_ldcApiCallRwsem);
    s32Ret = MI_LDC_IMPL_SetOutputPortAttr(pstSetOutputAttr->devId, pstSetOutputAttr->chnId, &pstSetOutputAttr->stSetOutputAttr);
    return s32Ret;
}

static MI_S32 MI_LDC_IOCTL_GetOutputPortAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                      s32Ret           = MI_SUCCESS;
    MI_LDC_GetOutputPortAttr_t *pstGetOutputAttr = (MI_LDC_GetOutputPortAttr_t *)ptr;

    AUTO_LOCK(env, mi_ldcApiCallRwsem);
    s32Ret = MI_LDC_IMPL_GetOutputPortAttr(pstGetOutputAttr->devId, pstGetOutputAttr->chnId, &pstGetOutputAttr->stGetOutputAttr);
    return s32Ret;
}

static MI_S32 MI_LDC_IOCTL_StartChannel(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                 s32Ret      = MI_SUCCESS;
    MI_LDC_StartChannel_t *pstStartChn = (MI_LDC_StartChannel_t *)ptr;

    AUTO_LOCK(env, mi_ldcApiCallRwsem);
    s32Ret = MI_LDC_IMPL_StartChannel(pstStartChn->devId, pstStartChn->chnId);
    return s32Ret;
}

static MI_S32 MI_LDC_IOCTL_StopChannel(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                s32Ret     = MI_SUCCESS;
    MI_LDC_StopChannel_t *pstStopChn = (MI_LDC_StopChannel_t *)ptr;

    AUTO_LOCK(env, mi_ldcApiCallRwsem);
    s32Ret = MI_LDC_IMPL_StopChannel(pstStopChn->devId, pstStopChn->chnId);
    return s32Ret;
}

static MI_S32 MI_LDC_IOCTL_GetChnAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32               s32Ret        = MI_SUCCESS;
    MI_LDC_GetChnAttr_t *pstGetChnAttr = (MI_LDC_GetChnAttr_t *)ptr;

    AUTO_LOCK(env, mi_ldcApiCallRwsem);
    s32Ret = MI_LDC_IMPL_GetChnAttr(pstGetChnAttr->devId, pstGetChnAttr->chnId, &pstGetChnAttr->stChnAttr);
    return s32Ret;
}

static MI_S32 MI_LDC_IOCTL_SetChnParam(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                s32Ret         = MI_SUCCESS;
    MI_LDC_SetChnParam_t *pstSetChnParam = (MI_LDC_SetChnParam_t *)ptr;

    AUTO_LOCK(env, mi_ldcApiCallRwsem);
    s32Ret = MI_LDC_IMPL_SetChnParam(pstSetChnParam->devId, pstSetChnParam->chnId, &pstSetChnParam->stChnParam);
    return s32Ret;
}

static MI_S32 MI_LDC_IOCTL_DoLutDirectTask(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                    s32Ret       = MI_SUCCESS;
    MI_LDC_DoLutDirectTask_t *pstDoLutTask = (MI_LDC_DoLutDirectTask_t *)ptr;

    AUTO_LOCK(env, mi_ldcApiCallRwsem);
    s32Ret = MI_LDC_IMPL_DoLutDirectTask(pstDoLutTask->devId, pstDoLutTask->chnId, &pstDoLutTask->stLutTask);
    return s32Ret;
}

static MI_S32 MI_LDC_IOCTL_AttachToChn(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32              s32Ret       = MI_SUCCESS;
    MI_LDC_AttachChn_t *pstAttachChn = (MI_LDC_AttachChn_t *)ptr;

    AUTO_LOCK(env, mi_ldcApiCallRwsem);
    s32Ret = MI_LDC_IMPL_AttachToChn(pstAttachChn->devId, pstAttachChn->chnId, &pstAttachChn->stChnPort);
    return s32Ret;
}

static MI_S32 MI_LDC_IOCTL_DetachFromChn(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32              s32Ret       = MI_SUCCESS;
    MI_LDC_DetachChn_t *pstDetachChn = (MI_LDC_DetachChn_t *)ptr;

    AUTO_LOCK(env, mi_ldcApiCallRwsem);
    s32Ret = MI_LDC_IMPL_DetachFromChn(pstDetachChn->devId, pstDetachChn->chnId, &pstDetachChn->stChnPort);
    return s32Ret;
}

static MI_DEVICE_WrapperFunction_t g_ioctlTable[E_MI_LDC_CMD_MAX] = {
    [E_MI_LDC_CMD_CREATE_DEVICE]        = MI_LDC_IOCTL_CreateDevice,
    [E_MI_LDC_CMD_DESTROY_DEVICE]       = MI_LDC_IOCTL_DestroyDevice,
    [E_MI_LDC_CMD_CREATE_CHANNEL]       = MI_LDC_IOCTL_CreateChannel,
    [E_MI_LDC_CMD_DESTROY_CHANNEL]      = MI_LDC_IOCTL_DestroyChannel,
    [E_MI_LDC_CMD_GET_OUTPUT_PORT_ATTR] = MI_LDC_IOCTL_GetOutputPortAttr,
    [E_MI_LDC_CMD_SET_OUTPUT_PORT_ATTR] = MI_LDC_IOCTL_SetOutputPortAttr,
    [E_MI_LDC_CMD_START_CHANNEL]        = MI_LDC_IOCTL_StartChannel,
    [E_MI_LDC_CMD_STOP_CHANNEL]         = MI_LDC_IOCTL_StopChannel,
    [E_MI_LDC_CMD_SET_CHN_PARAM]        = MI_LDC_IOCTL_SetChnParam,
    [E_MI_LDC_CMD_DO_LUT_DIRECT_TASK]   = MI_LDC_IOCTL_DoLutDirectTask,
    [E_MI_LDC_CMD_GET_CHN_ATTR]         = MI_LDC_IOCTL_GetChnAttr,
    [E_MI_LDC_CMD_ATTACH_TO_CHN]        = MI_LDC_IOCTL_AttachToChn,
    [E_MI_LDC_CMD_DETACH_FROM_CHN]      = MI_LDC_IOCTL_DetachFromChn,
};

static MI_S32 MI_LDC_IOCTL_FreeResource(MI_COMMON_ResourceInfo_t *pstResInfo)
{
    if (pstResInfo->eModuleId != E_MI_MODULE_ID_LDC)
    {
        return -1;
    }

    if (pstResInfo->eProcessLevel == E_MI_COMMON_RESOURCE_LEVEL_2)
    {
        if ((MI_U32)pstResInfo->u64Key == MI_LDC_RES_KEY_CHN)
        {
            MI_LDC_DEV devId = ((MI_U32)(pstResInfo->u64Key >> 32) >> 8) & 0xff;
            MI_LDC_CHN chnId = (MI_U32)(pstResInfo->u64Key >> 32) & 0xff;

            MI_LDC_IMPL_DetachFromChn(devId, chnId, NULL);
            MI_LDC_IMPL_DestroyChannel(devId, chnId);
        }
    }
    else if (pstResInfo->eProcessLevel == E_MI_COMMON_RESOURCE_LEVEL_1)
    {
        if ((MI_U32)pstResInfo->u64Key == MI_LDC_RES_KEY_DEV)
        {
            MI_LDC_DEV devId = (MI_U32)(pstResInfo->u64Key >> 32);

            MI_LDC_IMPL_DestroyDevice(devId);
        }
    }
    else if (pstResInfo->eProcessLevel == E_MI_COMMON_RESOURCE_LEVEL_0)
    {
        if ((MI_U32)pstResInfo->u64Key == MI_LDC_RES_KEY_INIT)
        {
            MI_LDC_IMPL_DeInit();
        }
    }

    MI_COMMON_DelResource(pstResInfo);
    return MI_SUCCESS;
}

static void __init mi_ldc_insmod(const char *name)
{
    printk("mhal module [%s] init\n", "ldc");
    MHAL_LDC_InitKernelModule();
    CamOsPrintf("module [%s] init\n", name);
}

static void __exit mi_ldc_rmmod(const char *name)
{
    printk("mhal module [%s] deinit\n", "ldc");
    MHAL_LDC_DeInitKernelModule();
    CamOsPrintf("module [%s] deinit\n", name);
}

static void mi_ldc_process_init(MI_COMMON_Client_t *client)
{
    MI_COMMON_ResourceInfo_t stResInfo;

    memset(&stResInfo, 0, sizeof(stResInfo));

    printk(KERN_NOTICE "client [%d] connected, module:%s\n", client->pid, client->pstDevice->name);
    MI_LDC_IMPL_Init();
    MI_LDC_RES_FILL(&stResInfo, E_MI_COMMON_RESOURCE_LEVEL_0, MI_LDC_RES_KEY(MI_LDC_RES_KEY_INIT, 0), client->pid);
    MI_COMMON_AddResource(&stResInfo);
}

static void mi_ldc_process_exit(MI_COMMON_Client_t *client)
{
    printk(KERN_NOTICE "client [%d] disconnected, module:%s\n", client->pid, client->pstDevice->name);
    MI_COMMON_ProcessExit(E_MI_MODULE_ID_LDC, client->pid, MI_LDC_IOCTL_FreeResource);
}

static MI_DEVICE_Object_t ldc__midevice = {
    .name         = "ldc",
    .module_id    = E_MI_MODULE_ID_LDC,
    .minor        = 0,
    .ioctl_table  = g_ioctlTable,
    .table_size   = E_MI_LDC_CMD_MAX,
    .connected    = mi_ldc_process_init,
    .disconnected = mi_ldc_process_exit,
    .pstRwsem     = &mi_ldcApiCallRwsem,
};

static MI_DBG_LEVEL_e ldc_debug_level = MI_DBG_WRN;
static char           ldc_debug_file[256];
static char           ldc_debug_func[256];
module_param(ldc_debug_level, uint, 0644);
module_param_string(ldc_debug_file, ldc_debug_file, sizeof(ldc_debug_file), 0644);
module_param_string(ldc_debug_func, ldc_debug_func, sizeof(ldc_debug_func), 0644);

static CamProcEntry_t *debug_level_file;
static CamProcEntry_t *debug_file_file;
static CamProcEntry_t *debug_func_file;
static CamProcEntry_t *module_version_file;

MI_MODULE_Insmod ldc__Insmod __initdata = mi_ldc_insmod;
MI_MODULE_Rmmod ldc__Rmmod   __exitdata = mi_ldc_rmmod;

int __init ldc__module_init(void)
{
    INIT_LIST_HEAD(&ldc__midevice.list);
    CamOsRwsemInit(&mi_ldcApiCallRwsem);
    ldc__midevice.dir   = CamProcMkdir("mi_ldc", MI_DEVICE_GetProcModuleDir());
    debug_level_file    = CamProcCreate("debug_level", ldc__midevice.dir, number_show, number_write, &ldc_debug_level);
    debug_file_file     = CamProcCreate("debug_file", ldc__midevice.dir, debug_show, debug_write, ldc_debug_file);
    debug_func_file     = CamProcCreate("debug_func", ldc__midevice.dir, debug_show, debug_write, ldc_debug_func);
    module_version_file = CamProcCreate("module_version_file", ldc__midevice.dir, version_show, NULL,
                                        "Sigmastar Module version: project_commit.699b9f2 sdk_commit.7d2dfd4 "
                                        "mhal_commit.f76c372 build_time.20240618152514");
    if (ldc__Insmod)
    {
        ldc__Insmod(ldc__midevice.name);
    }

    return MI_DEVICE_Register(&ldc__midevice);
}

void __exit ldc__module_exit(void)
{
    MI_DEVICE_Unregister(&ldc__midevice);
    if (ldc__Rmmod)
    {
        ldc__Rmmod(ldc__midevice.name);
    }
    CamProcRemoveEntry("debug_level", ldc__midevice.dir);
    CamProcRemoveEntry("debug_file", ldc__midevice.dir);
    CamProcRemoveEntry("debug_func", ldc__midevice.dir);
    CamProcRemoveEntry("module_version_file", ldc__midevice.dir);
    CamProcRemoveEntry("mi_ldc", MI_DEVICE_GetProcModuleDir());
    CamOsRwsemDeinit(&mi_ldcApiCallRwsem);
}

CamProcEntry_t *MI_DEVICE_GetSelfDir_ldc(void)
{
    return ldc__midevice.dir;
}

MI_DEVICE_Object_t *MI_DEVICE_Instance_ldc(void)
{
    return &ldc__midevice;
}

MI_BOOL IS_PRINT_MATCH_ldc(int level, const char *file, const char *func)
{
    const char *p = NULL;

    if (level <= ldc_debug_level)
    {
        return TRUE;
    }

    if (ldc_debug_file[0])
    {
        p = strrchr(file, '/');
        if (p)
        {
            file = p + 1;
        }
        if (strstr(ldc_debug_file, file))
        {
            return TRUE;
        }
    }

    if (ldc_debug_func[0] && strstr(ldc_debug_func, func))
    {
        return TRUE;
    }

    return FALSE;
}

MI_DEVICE_WrapperFunction_t MI_DEVICE_WrapperFunction_ldc(int cmd)
{
    if (_IOC_NR(cmd) < E_MI_LDC_CMD_MAX)
    {
        return g_ioctlTable[_IOC_NR(cmd)];
    }

    return NULL;
}
