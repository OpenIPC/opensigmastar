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
#include "../../include/internal/kernel/mi_print.h"
#include "mi_sys_datatype.h"
#include "mi_vif_datatype.h"
#include "../../../mhal/include/vif/mhal_vif_datatype.h"
#include "../../../impl/vif/mi_vif_impl_datatype.h"
#include "vif_ioctl.h"
#include "../../../impl/vif/mi_vif_impl.h"

#define MI_VIF_CMD_MAX 15

#define MI_VIF_RES_KEY_INIT  0
#define MI_VIF_RES_KEY_GROUP 6

#define MI_VIF_RES_KEY(func, val) (((MI_U64)(val) << 32) | (func))

#define AUTO_LOCK(env, rwsem)            \
    do                                   \
    {                                    \
        MI_DEVICE_Context_t *_env = env; \
        CamOsRwsemDownWrite(&rwsem);     \
        _env->pstRwsem = &rwsem;         \
        _env->bRwsem   = TRUE;           \
    } while (0)

#define DBG_API_INFO(line, fmt, args...) \
    MI_SYS_Proc_Print(3, 8, "", "\033[1;36m", fmt, IS_PRINT_MATCH_vif, "", "", line, ##args)

MI_S32 DrvVifInit(void);
void   DrvVifDeinit(void);
int    IspScl_Driver_Init(void);
void   IspScl_Driver_Exit(void);

CamProcEntry_t *MI_DEVICE_GetProcModuleDir(void);
void number_write(char *pBuf, int nLen, void *pData);
void number_show(CamProcSeqFile_t *m, void *pData);
void debug_write(char *pBuf, int nLen, void *pData);
void debug_show(CamProcSeqFile_t *m, void *pData);
void version_show(CamProcSeqFile_t *m, void *pData);
MI_BOOL IS_PRINT_MATCH_vif(int level, const char *file, const char *func);

static CamOsRwsem_t mi_vifApiCallRwsem;

static inline int __init mhal_vif_insmod(void)
{
    printk("mhal module [%s] init\n", "vif");
    DrvVifInit();
    IspScl_Driver_Init();
    return 0;
}

static void __exit mhal_vif_rmmod(void)
{
    printk("mhal module [%s] deinit\n", "vif");
    IspScl_Driver_Exit();
    DrvVifDeinit();
}

MI_S32 MI_VIF_IOCTL_CreateDevGroup(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                 s32Ret;
    MI_VIF_GroupDevAttr_t *pstGroupDevAttr = (MI_VIF_GroupDevAttr_t *)ptr;
    MI_VIF_GROUP           u32VifGroup     = pstGroupDevAttr->GroupId;
    MI_VIF_GroupAttr_t    *pstGroupAttr    = &pstGroupDevAttr->stGroupAttr;

    AUTO_LOCK(env, mi_vifApiCallRwsem);
    s32Ret = MI_VIF_IMPL_CreateDevGroup(u32VifGroup, pstGroupAttr);
    if (s32Ret == MI_SUCCESS)
    {
        MI_COMMON_ResourceInfo_t stResInfo;

        memset(&stResInfo, 0, sizeof(MI_COMMON_ResourceInfo_t));
        stResInfo.eModuleId     = E_MI_MODULE_ID_VIF;
        stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_1;
        stResInfo.s32Pid        = env->pstClient->pid;
        stResInfo.u64Key        = MI_VIF_RES_KEY(MI_VIF_RES_KEY_GROUP, u32VifGroup);
        stResInfo.pPrivateData  = NULL;
        stResInfo.u32DataSize   = 0;
        MI_COMMON_AddResource(&stResInfo);
    }

    return s32Ret;
}

MI_S32 MI_VIF_IOCTL_DestroyDevGroup(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                   s32Ret;
    MI_VIF_DestroyGroup_t   *pstGroupDevAttr = (MI_VIF_DestroyGroup_t *)ptr;
    MI_VIF_GROUP             u32VifGroup     = pstGroupDevAttr->GroupId;
    MI_COMMON_ResourceInfo_t stResInfo;

    memset(&stResInfo, 0, sizeof(MI_COMMON_ResourceInfo_t));
    AUTO_LOCK(env, mi_vifApiCallRwsem);
    stResInfo.eModuleId     = E_MI_MODULE_ID_VIF;
    stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_1;
    stResInfo.s32Pid        = env->pstClient->pid;
    stResInfo.u64Key        = MI_VIF_RES_KEY(MI_VIF_RES_KEY_GROUP, u32VifGroup);
    stResInfo.pPrivateData  = NULL;
    stResInfo.u32DataSize   = 0;
    s32Ret                  = MI_COMMON_DelResource(&stResInfo);
    if (s32Ret == MI_SUCCESS)
    {
        s32Ret = MI_VIF_IMPL_DestroyDevGroup(u32VifGroup, FALSE);
        if (s32Ret != MI_SUCCESS)
        {
            MI_COMMON_AddResource(&stResInfo);
        }
    }

    return s32Ret;
}

MI_S32 MI_VIF_IOCTL_GetDevGroupAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VIF_GroupDevAttr_t *pstGroupDevAttr = (MI_VIF_GroupDevAttr_t *)ptr;
    MI_VIF_GROUP u32VifGroup = pstGroupDevAttr->GroupId;
    MI_VIF_GroupAttr_t *pstGroupAttr = &pstGroupDevAttr->stGroupAttr;

    AUTO_LOCK(env, mi_vifApiCallRwsem);
    s32Ret = MI_VIF_IMPL_GetDevGroupAttr(u32VifGroup, pstGroupAttr);

    return s32Ret;
}

static MI_S32 MI_VIF_IOCTL_SetDevAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VIF_SetDevAttr_t *pstSetDevAttr = (MI_VIF_SetDevAttr_t *)ptr;
    MI_VIF_DEV u32VifDev = pstSetDevAttr->u32VifDev;
    MI_VIF_DevAttr_t *pstDevAttr = &pstSetDevAttr->stDevAttr;

    AUTO_LOCK(env, mi_vifApiCallRwsem);
    s32Ret = MI_VIF_IMPL_SetDevAttr(u32VifDev, pstDevAttr);

    return s32Ret;
}

static MI_S32 MI_VIF_IOCTL_GetDevAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VIF_GetDevAttr_t *pstGetDevAttr = (MI_VIF_GetDevAttr_t *)ptr;
    MI_VIF_DEV u32VifDev = pstGetDevAttr->u32VifDev;
    MI_VIF_DevAttr_t *pstDevAttr = &pstGetDevAttr->stDevAttr;

    AUTO_LOCK(env, mi_vifApiCallRwsem);
    s32Ret = MI_VIF_IMPL_GetDevAttr(u32VifDev, pstDevAttr);

    return s32Ret;
}

static MI_S32 MI_VIF_IOCTL_EnableDev(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VIF_EnableDev_t *pstEnableDev = (MI_VIF_EnableDev_t *)ptr;
    MI_VIF_DEV u32VifDev = pstEnableDev->u32VifDev;

    AUTO_LOCK(env, mi_vifApiCallRwsem);
    s32Ret = MI_VIF_IMPL_EnableDev(u32VifDev);

    return s32Ret;
}

static MI_S32 MI_VIF_IOCTL_DisableDev(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VIF_DisableDev_t *pstDIsableDev = (MI_VIF_DisableDev_t *)ptr;
    MI_VIF_DEV u32VifDev = pstDIsableDev->u32VifDev;

    AUTO_LOCK(env, mi_vifApiCallRwsem);
    s32Ret = MI_VIF_IMPL_DisableDev(u32VifDev);

    return s32Ret;
}

static MI_S32 MI_VIF_IOCTL_GetDevStatus(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VIF_GetDevStatus_t *pstDev2SnrPadMux = (MI_VIF_GetDevStatus_t *)ptr;
    MI_VIF_DevStatus_t *pstVifDevStatus = &pstDev2SnrPadMux->pstVifDevStatus;
    MI_U32 u32Vifdev = pstDev2SnrPadMux->u32Vifdev;

    AUTO_LOCK(env, mi_vifApiCallRwsem);
    s32Ret = MI_VIF_IMPL_GetDevStatus(u32Vifdev, pstVifDevStatus);

    return s32Ret;
}

static MI_S32 MI_VIF_IOCTL_SetOutputPortAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VIF_IoctlOutputPortAttr_t *pstSetChnPortAttr = (MI_VIF_IoctlOutputPortAttr_t *)ptr;
    MI_VIF_DEV u32VifDev = pstSetChnPortAttr->u32VifDev;
    MI_VIF_PORT u32ChnPort = pstSetChnPortAttr->u32PortId;
    MI_VIF_OutputPortAttr_t *pstAttr = &pstSetChnPortAttr->stAttr;

    AUTO_LOCK(env, mi_vifApiCallRwsem);
    s32Ret = MI_VIF_IMPL_SetOutputPortAttr(u32VifDev, u32ChnPort, pstAttr);

    return s32Ret;
}

static MI_S32 MI_VIF_IOCTL_GetOutputPortAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VIF_IoctlOutputPortAttr_t *pstGetChnPortAttr = (MI_VIF_IoctlOutputPortAttr_t *)ptr;
    MI_VIF_DEV u32VifDev = pstGetChnPortAttr->u32VifDev;
    MI_VIF_PORT u32ChnPort = pstGetChnPortAttr->u32PortId;
    MI_VIF_OutputPortAttr_t *pstAttr = &pstGetChnPortAttr->stAttr;

    AUTO_LOCK(env, mi_vifApiCallRwsem);
    s32Ret = MI_VIF_IMPL_GetOutputPortAttr(u32VifDev, u32ChnPort, pstAttr);

    return s32Ret;
}

static MI_S32 MI_VIF_IOCTL_EnableOutputPort(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VIF_DevPort_t *pstEnableChnPort = (MI_VIF_DevPort_t *)ptr;
    MI_VIF_DEV u32VifDev = pstEnableChnPort->u32VifDev;
    MI_VIF_PORT u32ChnPort = pstEnableChnPort->u32ChnPort;

    AUTO_LOCK(env, mi_vifApiCallRwsem);
    s32Ret = MI_VIF_IMPL_EnableOutputPort(u32VifDev, u32ChnPort);

    return s32Ret;
}

static MI_S32 MI_VIF_IOCTL_DisableOutputPort(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VIF_DevPort_t *pstDisableChnPort = (MI_VIF_DevPort_t *)ptr;
    MI_VIF_DEV u32VifDev = pstDisableChnPort->u32VifDev;
    MI_VIF_PORT u32ChnPort = pstDisableChnPort->u32ChnPort;

    AUTO_LOCK(env, mi_vifApiCallRwsem);
    s32Ret = MI_VIF_IMPL_DisableOutputPort(u32VifDev, u32ChnPort);

    return s32Ret;
}

static MI_S32 MI_VIF_IOCTL_Query(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VIF_Query_t *pstQuery = (MI_VIF_Query_t *)ptr;
    MI_VIF_DEV u32VifDev = pstQuery->u32VifDev;
    MI_VIF_PORT u32ChnPort = pstQuery->u32ChnPort;
    MI_VIF_DevPortStat_t *pstStat = &pstQuery->stStat;

    AUTO_LOCK(env, mi_vifApiCallRwsem);
    s32Ret = MI_VIF_IMPL_Query(u32VifDev, u32ChnPort, pstStat);

    return s32Ret;
}

MI_S32 MI_VIF_IOCTL_CallBackTaskRegister(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VIF_InternalCallBackParamCfg_t *pstInternalCBParamcfg = (MI_VIF_InternalCallBackParamCfg_t *)ptr;
    MI_VIF_DEV u32VifDev = pstInternalCBParamcfg->u32Vifdev;
    MI_VIF_IMPL_InternalCallBackParam_t pstInternalCBParam;

    if (env->eFrom == E_MI_COMMON_CALL_FROM_IOCTL)
    {
        return MI_ERR_VIF_NOT_SUPPORT;
    }

    memset(&pstInternalCBParam, 0, sizeof(MI_VIF_IMPL_InternalCallBackParam_t));
    AUTO_LOCK(env, mi_vifApiCallRwsem);
    DBG_API_INFO(288, "MI_VIF_IOCTL_CallBackTask_Register u32VifDev=%d\n", u32VifDev);
    memcpy(&pstInternalCBParam.stCallBackParam, pstInternalCBParamcfg->stCallBackParam, sizeof(MI_VIF_CallBackParam_t));
    s32Ret = MI_VIF_IMPL_CallBackTaskRegister(u32VifDev, &pstInternalCBParam);

    return s32Ret;
}

MI_S32 MI_VIF_IOCTL_CallBackTaskUnRegister(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VIF_InternalCallBackParamCfg_t *pstInternalCBParamcfg = (MI_VIF_InternalCallBackParamCfg_t *)ptr;
    MI_VIF_DEV u32Vifdev = pstInternalCBParamcfg->u32Vifdev;
    MI_VIF_IMPL_InternalCallBackParam_t pstInternalCBParam;

    if (env->eFrom == E_MI_COMMON_CALL_FROM_IOCTL)
    {
        return MI_ERR_VIF_NOT_SUPPORT;
    }

    memset(&pstInternalCBParam, 0, sizeof(MI_VIF_IMPL_InternalCallBackParam_t));
    AUTO_LOCK(env, mi_vifApiCallRwsem);
    memcpy(&pstInternalCBParam.stCallBackParam, pstInternalCBParamcfg->stCallBackParam, sizeof(MI_VIF_CallBackParam_t));
    s32Ret = MI_VIF_IMPL_CallBackTaskUnRegister(u32Vifdev, &pstInternalCBParam);

    return s32Ret;
}

static MI_DEVICE_WrapperFunction_t g_ioctlTable[MI_VIF_CMD_MAX] = {
    MI_VIF_IOCTL_CreateDevGroup,
    MI_VIF_IOCTL_DestroyDevGroup,
    MI_VIF_IOCTL_GetDevGroupAttr,
    MI_VIF_IOCTL_SetDevAttr,
    MI_VIF_IOCTL_GetDevAttr,
    MI_VIF_IOCTL_EnableDev,
    MI_VIF_IOCTL_DisableDev,
    MI_VIF_IOCTL_GetDevStatus,
    MI_VIF_IOCTL_SetOutputPortAttr,
    MI_VIF_IOCTL_GetOutputPortAttr,
    MI_VIF_IOCTL_EnableOutputPort,
    MI_VIF_IOCTL_DisableOutputPort,
    MI_VIF_IOCTL_Query,
    MI_VIF_IOCTL_CallBackTaskRegister,
    MI_VIF_IOCTL_CallBackTaskUnRegister,
};

static void __init MI_VIF_IOCTL_Insmod(const char *name)
{
    mhal_vif_insmod();
    CamOsPrintf("module [%s] init\n", name);
    MI_VIF_IMPL_Insmod();
}

static void __exit MI_VIF_IOCTL_Rmmod(const char *name)
{
    mhal_vif_rmmod();
    CamOsPrintf("module [%s] exit\n", name);
}

static MI_S32 MI_VIF_IOCTL_FreeResource(MI_COMMON_ResourceInfo_t *pstResInfo)
{
    if (pstResInfo->eModuleId != E_MI_MODULE_ID_VIF)
    {
        return -1;
    }

    if (pstResInfo->eProcessLevel == E_MI_COMMON_RESOURCE_LEVEL_1)
    {
        if ((MI_U32)pstResInfo->u64Key == MI_VIF_RES_KEY_GROUP)
        {
            MI_VIF_GROUP u32VifGroup = (MI_U32)(pstResInfo->u64Key >> 32);

            MI_VIF_IMPL_DestroyDevGroup(u32VifGroup, TRUE);
        }
    }
    else if (pstResInfo->eProcessLevel == E_MI_COMMON_RESOURCE_LEVEL_0)
    {
        if ((MI_U32)pstResInfo->u64Key == MI_VIF_RES_KEY_INIT)
        {
            MI_VIF_IMPL_DeInit();
        }
    }

    MI_COMMON_DelResource(pstResInfo);
    return MI_SUCCESS;
}

static void MI_VIF_IOCTL_ProcessInit(MI_COMMON_Client_t *client)
{
    MI_COMMON_ResourceInfo_t stResInfo;

    memset(&stResInfo, 0, sizeof(MI_COMMON_ResourceInfo_t));
    printk(KERN_NOTICE "client [%d] connected, module:%s\n", client->pid, client->pstDevice->name);
    MI_VIF_IMPL_Init();

    stResInfo.eModuleId     = E_MI_MODULE_ID_VIF;
    stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_0;
    stResInfo.s32Pid        = client->pid;
    stResInfo.u64Key        = MI_VIF_RES_KEY(MI_VIF_RES_KEY_INIT, 0);
    stResInfo.pPrivateData  = NULL;
    stResInfo.u32DataSize   = 0;
    MI_COMMON_AddResource(&stResInfo);
}

static void MI_VIF_IOCTL_ProcessExit(MI_COMMON_Client_t *client)
{
    printk(KERN_NOTICE "client [%d] disconnected, module:%s\n", client->pid, client->pstDevice->name);
    MI_COMMON_ProcessExit(E_MI_MODULE_ID_VIF, client->pid, MI_VIF_IOCTL_FreeResource);
}


static MI_DEVICE_Object_t vif__midevice = {
    .name         = "vif",
    .module_id    = E_MI_MODULE_ID_VIF,
    .minor        = 0,
    .ioctl_table  = g_ioctlTable,
    .table_size   = MI_VIF_CMD_MAX,
    .connected    = MI_VIF_IOCTL_ProcessInit,
    .disconnected = MI_VIF_IOCTL_ProcessExit,
    .pstRwsem     = &mi_vifApiCallRwsem,
};

static MI_DBG_LEVEL_e vif_debug_level = MI_DBG_WRN;
static char           vif_debug_file[256];
static char           vif_debug_func[256];
module_param(vif_debug_level, uint, 0644);
module_param_string(vif_debug_file, vif_debug_file, sizeof(vif_debug_file), 0644);
module_param_string(vif_debug_func, vif_debug_func, sizeof(vif_debug_func), 0644);

static CamProcEntry_t *debug_level_file;
static CamProcEntry_t *debug_file_file;
static CamProcEntry_t *debug_func_file;
static CamProcEntry_t *module_version_file;

MI_MODULE_Insmod vif__Insmod __initdata = MI_VIF_IOCTL_Insmod;
MI_MODULE_Rmmod vif__Rmmod   __exitdata = MI_VIF_IOCTL_Rmmod;

int __init vif__module_init(void)
{
    INIT_LIST_HEAD(&vif__midevice.list);
    CamOsRwsemInit(&mi_vifApiCallRwsem);
    vif__midevice.dir   = CamProcMkdir("mi_vif", MI_DEVICE_GetProcModuleDir());
    debug_level_file    = CamProcCreate("debug_level", vif__midevice.dir, number_show, number_write, &vif_debug_level);
    debug_file_file     = CamProcCreate("debug_file", vif__midevice.dir, debug_show, debug_write, vif_debug_file);
    debug_func_file     = CamProcCreate("debug_func", vif__midevice.dir, debug_show, debug_write, vif_debug_func);
    module_version_file = CamProcCreate("module_version_file", vif__midevice.dir, version_show, NULL,
                                        "Sigmastar Module version: project_commit.699b9f2 sdk_commit.7d2dfd4 "
                                        "mhal_commit.f76c372 build_time.20240618152514");
    if (vif__Insmod)
    {
        vif__Insmod(vif__midevice.name);
    }

    return MI_DEVICE_Register(&vif__midevice);
}

void __exit vif__module_exit(void)
{
    MI_DEVICE_Unregister(&vif__midevice);
    if (vif__Rmmod)
    {
        vif__Rmmod(vif__midevice.name);
    }
    CamProcRemoveEntry("debug_level", vif__midevice.dir);
    CamProcRemoveEntry("debug_file", vif__midevice.dir);
    CamProcRemoveEntry("debug_func", vif__midevice.dir);
    CamProcRemoveEntry("module_version_file", vif__midevice.dir);
    CamProcRemoveEntry("mi_vif", MI_DEVICE_GetProcModuleDir());
    CamOsRwsemDeinit(&mi_vifApiCallRwsem);
}

CamProcEntry_t *MI_DEVICE_GetSelfDir_vif(void)
{
    return vif__midevice.dir;
}

MI_DEVICE_Object_t *MI_DEVICE_Instance_vif(void)
{
    return &vif__midevice;
}

MI_BOOL IS_PRINT_MATCH_vif(int level, const char *file, const char *func)
{
    const char *p = NULL;

    if (level <= vif_debug_level)
    {
        return TRUE;
    }

    if (vif_debug_file[0])
    {
        p = strrchr(file, '/');
        if (p)
        {
            file = p + 1;
        }
        if (strstr(vif_debug_file, file))
        {
            return TRUE;
        }
    }

    if (vif_debug_func[0] && strstr(vif_debug_func, func))
    {
        return TRUE;
    }

    return FALSE;
}

MI_DEVICE_WrapperFunction_t MI_DEVICE_WrapperFunction_vif(int cmd)
{
    if (_IOC_NR(cmd) < MI_VIF_CMD_MAX)
    {
        return g_ioctlTable[_IOC_NR(cmd)];
    }

    return NULL;
}
