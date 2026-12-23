#include <linux/init.h>
#include <linux/ioctl.h>
#include <linux/kernel.h>
#include <linux/list.h>
#include <linux/module.h>
#include <linux/moduleparam.h>
#include <linux/string.h>

#include "cam_os_wrapper.h"
#include "cam_proc_wrapper.h"
#include "mi_common_datatype.h"
#include "../../include/common/mi_common_process.h"
#include "../../include/internal/kernel/mi_common_internal.h"
#include "../../include/internal/kernel/mi_device.h"
#include "mi_sys_datatype.h"
#include "mi_scl_datatype.h"
#include "../../../mhal/include/vpe/mhal_vpe.h"
#include "../../../impl/scl/mi_scl_platform.h"
#include "scl_ioctl.h"
#include "../../../impl/scl/mi_scl_impl.h"
#include "../../include/sys/mi_sys_internal.h"

#define MI_SCL_CMD_MAX 16

#define MI_SCL_RES_KEY_INIT 0
#define MI_SCL_RES_KEY_DEV  1
#define MI_SCL_RES_KEY_CHN  2

#define MI_SCL_RES_KEY(func, val) (((MI_U64)(val) << 32) | (func))

#define AUTO_LOCK(env, rwsem)            \
    do                                   \
    {                                    \
        MI_DEVICE_Context_t *_env = env; \
        CamOsRwsemDownWrite(&rwsem);     \
        _env->pstRwsem = &rwsem;         \
        _env->bRwsem   = TRUE;           \
    } while (0)

int  DrvSclVpeModuleInit(void);
void DrvSclVpeModuleDeInit(void);

CamProcEntry_t *MI_DEVICE_GetProcModuleDir(void);
void number_write(char *pBuf, int nLen, void *pData);
void number_show(CamProcSeqFile_t *m, void *pData);
void debug_write(char *pBuf, int nLen, void *pData);
void debug_show(CamProcSeqFile_t *m, void *pData);
void version_show(CamProcSeqFile_t *m, void *pData);

CamOsRwsem_t mi_sclApiCallRwsem;

static inline int mhal_vpe_insmod(void)
{
    printk("mhal module [%s] init\n", "vpe");
    DrvSclVpeModuleInit();

    return 0;
}

static void __exit mhal_vpe_rmmod(void)
{
    printk("mhal module [%s] deinit\n", "vpe");
    DrvSclVpeModuleDeInit();
}

MI_S32 MI_SCL_IOCTL_CreateDevice(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                 s32Ret       = MI_SUCCESS;
    MI_SCL_IoctlDevAttr_t *pstCreateDev = (MI_SCL_IoctlDevAttr_t *)ptr;
    MI_SCL_DEV             devId        = pstCreateDev->DevId;

    AUTO_LOCK(env, mi_sclApiCallRwsem);
    s32Ret = MI_SCL_IMPL_CreateDevice(devId, &pstCreateDev->stDevAttr);
    if (s32Ret == MI_SUCCESS)
    {
        MI_COMMON_ResourceInfo_t stResInfo;

        memset(&stResInfo, 0, sizeof(MI_COMMON_ResourceInfo_t));
        stResInfo.eModuleId     = E_MI_MODULE_ID_SCL;
        stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_1;
        stResInfo.s32Pid        = env->pstClient->pid;
        stResInfo.u64Key        = MI_SCL_RES_KEY(MI_SCL_RES_KEY_DEV, devId);
        stResInfo.pPrivateData  = NULL;
        stResInfo.u32DataSize   = 0;
        MI_COMMON_AddResource(&stResInfo);
    }

    return s32Ret;
}

MI_S32 MI_SCL_IOCTL_DestoryDevice(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                   s32Ret = MI_SUCCESS;
    MI_SCL_DEV               devId  = *(MI_SCL_DEV *)ptr;
    MI_COMMON_ResourceInfo_t stResInfo;

    memset(&stResInfo, 0, sizeof(MI_COMMON_ResourceInfo_t));
    AUTO_LOCK(env, mi_sclApiCallRwsem);

    stResInfo.eModuleId     = E_MI_MODULE_ID_SCL;
    stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_1;
    stResInfo.s32Pid        = env->pstClient->pid;
    stResInfo.u64Key        = MI_SCL_RES_KEY(MI_SCL_RES_KEY_DEV, devId);
    stResInfo.pPrivateData  = NULL;
    stResInfo.u32DataSize   = 0;

    s32Ret = MI_COMMON_DelResource(&stResInfo);
    if (s32Ret == MI_SUCCESS)
    {
        s32Ret = MI_SCL_IMPL_DestroyDevice(devId);
        if (s32Ret != MI_SUCCESS)
        {
            MI_COMMON_AddResource(&stResInfo);
        }
    }

    return s32Ret;
}

inline MI_S32 MI_SCL_IOCTL_CreateChannel(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                 s32Ret       = MI_SUCCESS;
    MI_SCL_IoctlChnAttr_t *pstCreateChn = (MI_SCL_IoctlChnAttr_t *)ptr;

    AUTO_LOCK(env, mi_sclApiCallRwsem);
    s32Ret = MI_SCL_IMPL_CreateChannel(pstCreateChn->DevId, pstCreateChn->ChnId, &pstCreateChn->stChAttr);
    if (s32Ret == MI_SUCCESS)
    {
        MI_U32                   u32KeyVal = 0;
        MI_COMMON_ResourceInfo_t stResInfo;

        memset(&stResInfo, 0, sizeof(MI_COMMON_ResourceInfo_t));
        stResInfo.eModuleId     = E_MI_MODULE_ID_SCL;
        stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_2;
        stResInfo.s32Pid        = env->pstClient->pid;
        u32KeyVal               = (pstCreateChn->DevId << 8) | pstCreateChn->ChnId;
        stResInfo.u64Key        = MI_SCL_RES_KEY(MI_SCL_RES_KEY_CHN, u32KeyVal);
        stResInfo.pPrivateData  = NULL;
        stResInfo.u32DataSize   = 0;
        MI_COMMON_AddResource(&stResInfo);
    }

    return s32Ret;
}

MI_S32 MI_SCL_IOCTL_DestroyChannel(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                   s32Ret    = MI_SUCCESS;
    MI_SCL_IoctlDevChnId_t * pstDevChn = (MI_SCL_IoctlDevChnId_t *)ptr;
    MI_COMMON_ResourceInfo_t stResInfo;
    MI_U32                   u32KeyVal = 0;

    memset(&stResInfo, 0, sizeof(MI_COMMON_ResourceInfo_t));
    AUTO_LOCK(env, mi_sclApiCallRwsem);

    stResInfo.eModuleId     = E_MI_MODULE_ID_SCL;
    stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_2;
    stResInfo.s32Pid        = env->pstClient->pid;
    u32KeyVal               = (pstDevChn->DevId << 8) | pstDevChn->ChnId;
    stResInfo.u64Key        = MI_SCL_RES_KEY(MI_SCL_RES_KEY_CHN, u32KeyVal);
    stResInfo.pPrivateData  = NULL;
    stResInfo.u32DataSize   = 0;

    s32Ret = MI_COMMON_DelResource(&stResInfo);
    if (s32Ret == MI_SUCCESS)
    {
        s32Ret = MI_SCL_IMPL_DestroyChannel(pstDevChn->DevId, pstDevChn->ChnId, TRUE);
        if (s32Ret != MI_SUCCESS)
        {
            MI_COMMON_AddResource(&stResInfo);
        }
    }

    return s32Ret;
}

MI_S32 MI_SCL_IOCTL_SetChnParam(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                  s32Ret         = MI_SUCCESS;
    MI_SCL_IoctlChnParam_t *pstSCLChnParam = (MI_SCL_IoctlChnParam_t *)ptr;

    AUTO_LOCK(env, mi_sclApiCallRwsem);
    s32Ret = MI_SCL_IMPL_SetChnParam(pstSCLChnParam->DevId, pstSCLChnParam->ChnId, &pstSCLChnParam->stChnParam);

    return s32Ret;
}

MI_S32 MI_SCL_IOCTL_GetChnParam(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                  s32Ret         = MI_SUCCESS;
    MI_SCL_IoctlChnParam_t *pstSCLChnParam = (MI_SCL_IoctlChnParam_t *)ptr;

    AUTO_LOCK(env, mi_sclApiCallRwsem);
    s32Ret = MI_SCL_IMPL_GetChnParam(pstSCLChnParam->DevId, pstSCLChnParam->ChnId, &pstSCLChnParam->stChnParam);

    return s32Ret;
}

MI_S32 MI_SCL_IOCTL_SetInputPortCrop(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                       s32Ret          = MI_SUCCESS;
    MI_SCL_IoctlInputPortCrop_t *pstSCLInputCrop = (MI_SCL_IoctlInputPortCrop_t *)ptr;

    AUTO_LOCK(env, mi_sclApiCallRwsem);
    s32Ret = MI_SCL_IMPL_SetInputPortCrop(pstSCLInputCrop->DevId, pstSCLInputCrop->ChnId, &pstSCLInputCrop->stCropInfo);

    return s32Ret;
}

MI_S32 MI_SCL_IOCTL_GetInputPortCrop(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                       s32Ret          = MI_SUCCESS;
    MI_SCL_IoctlInputPortCrop_t *pstSCLInputCrop = (MI_SCL_IoctlInputPortCrop_t *)ptr;

    AUTO_LOCK(env, mi_sclApiCallRwsem);
    s32Ret = MI_SCL_IMPL_GetInputPortCrop(pstSCLInputCrop->DevId, pstSCLInputCrop->ChnId, &pstSCLInputCrop->stCropInfo);

    return s32Ret;
}

MI_S32 MI_SCL_IOCTL_StartChannel(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                  s32Ret         = MI_SUCCESS;
    MI_SCL_IoctlDevChnId_t *pstSCLDevChnId = (MI_SCL_IoctlDevChnId_t *)ptr;

    AUTO_LOCK(env, mi_sclApiCallRwsem);
    s32Ret = MI_SCL_IMPL_StartChannel(pstSCLDevChnId->DevId, pstSCLDevChnId->ChnId);

    return s32Ret;
}

MI_S32 MI_SCL_IOCTL_StopChannel(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                  s32Ret         = MI_SUCCESS;
    MI_SCL_IoctlDevChnId_t *pstSCLDevChnId = (MI_SCL_IoctlDevChnId_t *)ptr;

    AUTO_LOCK(env, mi_sclApiCallRwsem);
    s32Ret = MI_SCL_IMPL_StopChannel(pstSCLDevChnId->DevId, pstSCLDevChnId->ChnId);

    return s32Ret;
}

MI_S32 MI_SCL_IOCTL_SetOutputPortParam(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                            s32Ret            = MI_SUCCESS;
    MI_SCL_IoctlSetOutputPortParam_t *pstSCLOutputParam = (MI_SCL_IoctlSetOutputPortParam_t *)ptr;

    AUTO_LOCK(env, mi_sclApiCallRwsem);
    s32Ret = MI_SCL_IMPL_SetOutputPortParam(pstSCLOutputParam->stDevChnPortId.DevId, pstSCLOutputParam->stDevChnPortId.ChnId,
                                            pstSCLOutputParam->stDevChnPortId.PortId, &pstSCLOutputParam->stOutputParam);

    return s32Ret;
}

MI_S32 MI_SCL_IOCTL_GetOutputPortParam(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                            s32Ret            = MI_SUCCESS;
    MI_SCL_IoctlSetOutputPortParam_t *pstSCLOutputParam = (MI_SCL_IoctlSetOutputPortParam_t *)ptr;

    AUTO_LOCK(env, mi_sclApiCallRwsem);
    s32Ret = MI_SCL_IMPL_GetOutputPortParam(pstSCLOutputParam->stDevChnPortId.DevId, pstSCLOutputParam->stDevChnPortId.ChnId,
                                            pstSCLOutputParam->stDevChnPortId.PortId, &pstSCLOutputParam->stOutputParam);

    return s32Ret;
}

MI_S32 MI_SCL_IOCTL_EnableOutputPort(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                 s32Ret             = MI_SUCCESS;
    MI_SCL_DevChnPortId_t *pstSCLDevChnPortId = (MI_SCL_DevChnPortId_t *)ptr;

    AUTO_LOCK(env, mi_sclApiCallRwsem);
    s32Ret = MI_SCL_IMPL_EnableOutputPort(pstSCLDevChnPortId->DevId, pstSCLDevChnPortId->ChnId, pstSCLDevChnPortId->PortId);

    return s32Ret;
}

MI_S32 MI_SCL_IOCTL_DisableOutputPort(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                 s32Ret             = MI_SUCCESS;
    MI_SCL_DevChnPortId_t *pstSCLDevChnPortId = (MI_SCL_DevChnPortId_t *)ptr;

    AUTO_LOCK(env, mi_sclApiCallRwsem);
    s32Ret = MI_SCL_IMPL_DisableOutputPort(pstSCLDevChnPortId->DevId, pstSCLDevChnPortId->ChnId, pstSCLDevChnPortId->PortId);

    return s32Ret;
}

MI_S32 MI_SCL_IOCTL_StretchBuf(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                s32Ret           = MI_SUCCESS;
    MI_SCL_StretchBuff_t *pstSclStrectBuff = (MI_SCL_StretchBuff_t *)ptr;

    AUTO_LOCK(env, mi_sclApiCallRwsem);
    s32Ret = MI_SCL_IMPL_StretchBuf(&pstSclStrectBuff->stSrcBuf, &pstSclStrectBuff->stSrcCrop, &pstSclStrectBuff->stDstBuf,
                                    pstSclStrectBuff->eFilterType);

    return s32Ret;
}

static MI_DEVICE_WrapperFunction_t g_ioctlTable[MI_SCL_CMD_MAX] = {
    [0]  = MI_SCL_IOCTL_CreateDevice,
    [1]  = MI_SCL_IOCTL_DestoryDevice,
    [2]  = MI_SCL_IOCTL_CreateChannel,
    [3]  = MI_SCL_IOCTL_DestroyChannel,
    [4]  = MI_SCL_IOCTL_SetInputPortCrop,
    [5]  = MI_SCL_IOCTL_GetInputPortCrop,
    [6]  = MI_SCL_IOCTL_SetChnParam,
    [7]  = MI_SCL_IOCTL_GetChnParam,
    [8]  = MI_SCL_IOCTL_StartChannel,
    [9]  = MI_SCL_IOCTL_StopChannel,
    [10] = MI_SCL_IOCTL_SetOutputPortParam,
    [11] = MI_SCL_IOCTL_GetOutputPortParam,
    [12] = MI_SCL_IOCTL_EnableOutputPort,
    [13] = MI_SCL_IOCTL_DisableOutputPort,
    [14] = MI_SCL_IOCTL_StretchBuf,
};

static MI_S32 MI_SCL_IOCTL_FreeResource(MI_COMMON_ResourceInfo_t *pstResInfo);
static void   MI_SCL_IOCTL_Insmod(const char *name);
static void   MI_SCL_IOCTL_Rmmod(const char *name);
static void   MI_SCL_IOCTL_ProcessInit(MI_COMMON_Client_t *client);
static void   MI_SCL_IOCTL_ProcessExit(MI_COMMON_Client_t *client);

static MI_DEVICE_Object_t scl__midevice = {
    .name         = "scl",
    .module_id    = E_MI_MODULE_ID_SCL,
    .minor        = 0,
    .ioctl_table  = g_ioctlTable,
    .table_size   = MI_SCL_CMD_MAX,
    .connected    = MI_SCL_IOCTL_ProcessInit,
    .disconnected = MI_SCL_IOCTL_ProcessExit,
    .pstRwsem     = &mi_sclApiCallRwsem,
};

static MI_DBG_LEVEL_e scl_debug_level = MI_DBG_WRN;
static char           scl_debug_file[256];
static char           scl_debug_func[256];
module_param(scl_debug_level, uint, 0644);
module_param_string(scl_debug_file, scl_debug_file, sizeof(scl_debug_file), 0644);
module_param_string(scl_debug_func, scl_debug_func, sizeof(scl_debug_func), 0644);

static CamProcEntry_t *debug_level_file;
static CamProcEntry_t *debug_file_file;
static CamProcEntry_t *debug_func_file;
static CamProcEntry_t *module_version_file;

MI_MODULE_Insmod scl__Insmod __initdata = MI_SCL_IOCTL_Insmod;
MI_MODULE_Rmmod scl__Rmmod   __exitdata = MI_SCL_IOCTL_Rmmod;

int __init scl__module_init(void)
{
    INIT_LIST_HEAD(&scl__midevice.list);
    CamOsRwsemInit(&mi_sclApiCallRwsem);
    scl__midevice.dir   = CamProcMkdir("mi_scl", MI_DEVICE_GetProcModuleDir());
    debug_level_file    = CamProcCreate("debug_level", scl__midevice.dir, number_show, number_write, &scl_debug_level);
    debug_file_file     = CamProcCreate("debug_file", scl__midevice.dir, debug_show, debug_write, scl_debug_file);
    debug_func_file     = CamProcCreate("debug_func", scl__midevice.dir, debug_show, debug_write, scl_debug_func);
    module_version_file = CamProcCreate("module_version_file", scl__midevice.dir, version_show, NULL,
                                        "Sigmastar Module version: project_commit.699b9f2 sdk_commit.7d2dfd4 "
                                        "mhal_commit.f76c372 build_time.20240618152524");
    if (scl__Insmod)
    {
        scl__Insmod(scl__midevice.name);
    }

    return MI_DEVICE_Register(&scl__midevice);
}

void __exit scl__module_exit(void)
{
    MI_DEVICE_Unregister(&scl__midevice);
    if (scl__Rmmod)
    {
        scl__Rmmod(scl__midevice.name);
    }
    CamProcRemoveEntry("debug_level", scl__midevice.dir);
    CamProcRemoveEntry("debug_file", scl__midevice.dir);
    CamProcRemoveEntry("debug_func", scl__midevice.dir);
    CamProcRemoveEntry("module_version_file", scl__midevice.dir);
    CamProcRemoveEntry("mi_scl", MI_DEVICE_GetProcModuleDir());
    CamOsRwsemDeinit(&mi_sclApiCallRwsem);
}

CamProcEntry_t *MI_DEVICE_GetSelfDir_scl(void)
{
    return scl__midevice.dir;
}

MI_DEVICE_Object_t *MI_DEVICE_Instance_scl(void)
{
    return &scl__midevice;
}

MI_BOOL IS_PRINT_MATCH_scl(int level, const char *file, const char *func)
{
    const char *p = NULL;

    if (level <= scl_debug_level)
    {
        return TRUE;
    }

    if (scl_debug_file[0])
    {
        p = strrchr(file, '/');
        if (p)
        {
            file = p + 1;
        }
        if (strstr(scl_debug_file, file))
        {
            return TRUE;
        }
    }

    if (scl_debug_func[0] && strstr(scl_debug_func, func))
    {
        return TRUE;
    }

    return FALSE;
}

MI_DEVICE_WrapperFunction_t MI_DEVICE_WrapperFunction_scl(int cmd)
{
    if (_IOC_NR(cmd) < MI_SCL_CMD_MAX)
    {
        return g_ioctlTable[_IOC_NR(cmd)];
    }

    return NULL;
}

static MI_S32 MI_SCL_IOCTL_FreeResource(MI_COMMON_ResourceInfo_t *pstResInfo)
{
    if (pstResInfo->eModuleId != E_MI_MODULE_ID_SCL)
    {
        return -1;
    }

    if (pstResInfo->eProcessLevel == E_MI_COMMON_RESOURCE_LEVEL_2)
    {
        if ((MI_U32)pstResInfo->u64Key == MI_SCL_RES_KEY_CHN)
        {
            MI_SCL_DEV       devId = ((MI_U32)(pstResInfo->u64Key >> 32) >> 8) & 0xff;
            MI_SCL_CHANNEL   chnId = (MI_U32)(pstResInfo->u64Key >> 32) & 0xff;
            MI_SYS_ChnPort_t stDstChnPort;

            memset(&stDstChnPort, 0, sizeof(MI_SYS_ChnPort_t));
            stDstChnPort.eModId    = E_MI_MODULE_ID_SCL;
            stDstChnPort.u32DevId  = devId;
            stDstChnPort.u32ChnId  = chnId;
            stDstChnPort.u32PortId = 0;
            mi_sys_UnBindChnPort(NULL, &stDstChnPort);
            MI_SCL_IMPL_StopChannel(devId, chnId);
            MI_SCL_IMPL_DestroyChannel(devId, chnId, TRUE);
        }
    }
    else if (pstResInfo->eProcessLevel == E_MI_COMMON_RESOURCE_LEVEL_1)
    {
        if ((MI_U32)pstResInfo->u64Key == MI_SCL_RES_KEY_DEV)
        {
            MI_SCL_DEV devId = (MI_U32)(pstResInfo->u64Key >> 32);

            MI_SCL_IMPL_DestroyDevice(devId);
        }
    }
    else if (pstResInfo->eProcessLevel == E_MI_COMMON_RESOURCE_LEVEL_0)
    {
        if ((MI_U32)pstResInfo->u64Key == MI_SCL_RES_KEY_INIT)
        {
            MI_SCL_IMPL_DeInit();
        }
    }

    MI_COMMON_DelResource(pstResInfo);
    return MI_SUCCESS;
}

static void MI_SCL_IOCTL_Insmod(const char *name)
{
    mhal_vpe_insmod();
    CamOsPrintf("module [%s] init\n", name);
    MI_SCL_IMPL_Insmod();
}

static void MI_SCL_IOCTL_Rmmod(const char *name)
{
    mhal_vpe_rmmod();
    CamOsPrintf("module [%s] exit\n", name);
}

static void MI_SCL_IOCTL_ProcessInit(MI_COMMON_Client_t *client)
{
    MI_COMMON_ResourceInfo_t stResInfo;

    memset(&stResInfo, 0, sizeof(MI_COMMON_ResourceInfo_t));
    printk(KERN_NOTICE "client [%d] connected, module:%s\n", client->pid, client->pstDevice->name);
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
    printk(KERN_NOTICE "client [%d] disconnected, module:%s\n", client->pid, client->pstDevice->name);
    MI_COMMON_ProcessExit(E_MI_MODULE_ID_SCL, client->pid, MI_SCL_IOCTL_FreeResource);
}
