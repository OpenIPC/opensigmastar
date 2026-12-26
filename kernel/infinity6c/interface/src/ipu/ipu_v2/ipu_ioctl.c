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
#include "../../../include/internal/kernel/mi_common_internal.h"
#include "../../../include/internal/kernel/mi_device.h"
#include "mi_sys_datatype.h"
#include "mi_ipu_datatype.h"
#include "../../../include/sys/mi_sys_internal_rel.h"
#include "../../../include/ipu/hal_ipu_datatype.h"
#include "../../../include/ipu/ipu_datatype_internal.h"
#include "../../../include/ipu/ipu_common_datatype.h"
#include "../../../include/ipu/ipu_ccif_datatype.h"
#include "../../../include/ipu/mi_ipu_internal_datatype.h"
#include "../../../include/ipu/run_queue.h"
#include "../../../include/ipu/ipu_task.h"
#include "../../../include/ipu/interface.h"
#include "../../../include/ipu/irq.h"

#define MI_IPU_CMD_MAX 22

CamProcEntry_t *MI_DEVICE_GetProcModuleDir(void);
void number_write(char *pBuf, int nLen, void *pData);
void number_show(CamProcSeqFile_t *m, void *pData);
void debug_write(char *pBuf, int nLen, void *pData);
void debug_show(CamProcSeqFile_t *m, void *pData);
void version_show(CamProcSeqFile_t *m, void *pData);

static CamOsRwsem_t mi_ipuApiCallRwsem;

static MI_S32 MI_IPU_IOCTL_DeviceLock(MI_DEVICE_Context_t *env, void *ptr)
{
    return MI_IPU_IMPL_DeviceLock(env->pstClient->pid);
}

static MI_S32 MI_IPU_IOCTL_DeviceUnlock(MI_DEVICE_Context_t *env, void *ptr)
{
    return MI_IPU_IMPL_DeviceUnlock();
}

static MI_S32 MI_IPU_IOCTL_DeviceAliveStatus(MI_DEVICE_Context_t *env, void *ptr)
{
    return MI_IPU_IMPL_DeviceAliveStatus((MI_U32 *)ptr);
}

static MI_S32 MI_IPU_IOCTL_GetChannelId(MI_DEVICE_Context_t *env, void *ptr)
{
    return MI_IPU_IMPL_GetChannelId((MI_IPU_CHN *)ptr, env->pstClient->pid);
}

static MI_S32 MI_IPU_IOCTL_PutChannelId(MI_DEVICE_Context_t *env, void *ptr)
{
    return MI_IPU_IMPL_PutChannelId((MI_IPU_CHN *)ptr, env->pstClient->pid);
}

static MI_S32 g_s32IpuIrqRet;

static MI_S32 MI_IPU_IOCTL_CreateDev(MI_DEVICE_Context_t *env, void *ptr)
{
    if (g_s32IpuIrqRet)
    {
        CamOsPrintf("ipu irq is not available\n");
        return -1;
    }
    return MI_IPU_IMPL_CreateDev(ptr, env->pstClient->pid);
}

static MI_S32 MI_IPU_IOCTL_DestroyDev(MI_DEVICE_Context_t *env, void *ptr)
{
    return MI_IPU_IMPL_DestroyDev(ptr, env->pstClient->pid);
}

static MI_S32 MI_IPU_IOCTL_ResetDev(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_U32 u32DevId = *(MI_U32 *)ptr;

    return MI_IPU_IMPL_ResetDev(u32DevId);
}

static MI_S32 MI_IPU_IOCTL_CreateCHN(MI_DEVICE_Context_t *env, void *ptr)
{
    return MI_IPU_IMPL_CreateCHN(ptr, env->pstClient->pid);
}

static MI_S32 MI_IPU_IOCTL_DestroyCHN(MI_DEVICE_Context_t *env, void *ptr)
{
    return MI_IPU_IMPL_DestroyCHN(ptr, env->pstClient->pid);
}

static MI_S32 MI_IPU_IOCTL_Invoke(MI_DEVICE_Context_t *env, void *ptr)
{
    return MI_IPU_IMPL_Invoke((MI_IPU_InOutTensorVector_t *)ptr, env->pstClient->pid);
}

static MI_S32 MI_IPU_IOCTL_SetLibVer(MI_DEVICE_Context_t *env, void *ptr)
{
    return MI_IPU_IMPL_SetLibVer((MI_IPU_LibVer_t *)ptr);
}

static MI_S32 MI_IPU_IOCTL_GetFwInfo(MI_DEVICE_Context_t *env, void *ptr)
{
    return MI_IPU_IMPL_GetFwInfo((MI_IPU_Fw_Info_t *)ptr);
}

static MI_S32 MI_IPU_IOCTL_SetFwInfo(MI_DEVICE_Context_t *env, void *ptr)
{
    return MI_IPU_IMPL_SetFwInfo((MI_IPU_Fw_Info_t *)ptr);
}

static MI_S32 MI_IPU_IOCTL_RecoverDevStat(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_U32 u32DevId = *(MI_U32 *)ptr;

    return MI_IPU_IMPL_RecoverDevStat(u32DevId);
}

static MI_DEVICE_WrapperFunction_t ioctl_table[MI_IPU_CMD_MAX] = {
    [0]  = MI_IPU_IOCTL_GetChannelId,
    [1]  = MI_IPU_IOCTL_PutChannelId,
    [2]  = MI_IPU_IOCTL_DeviceLock,
    [3]  = MI_IPU_IOCTL_DeviceUnlock,
    [4]  = MI_IPU_IOCTL_DeviceAliveStatus,
    [10] = MI_IPU_IOCTL_CreateDev,
    [11] = MI_IPU_IOCTL_DestroyDev,
    [12] = MI_IPU_IOCTL_ResetDev,
    [13] = MI_IPU_IOCTL_CreateCHN,
    [14] = MI_IPU_IOCTL_DestroyCHN,
    [15] = MI_IPU_IOCTL_Invoke,
    [16] = MI_IPU_IOCTL_SetLibVer,
    [17] = MI_IPU_IOCTL_SetFwInfo,
    [18] = MI_IPU_IOCTL_GetFwInfo,
    [21] = MI_IPU_IOCTL_RecoverDevStat,
};

static void mi_ipu_insmod(const char *name)
{
    ipu_dev_t *        pstIpuDev;
    IPU_Task_Struct_t *pastTaskStruct[1];
    MI_IPU_drv_struct *pstDrvStruct;

    MI_IPU_Init(&pstIpuDev, pastTaskStruct, &pstDrvStruct);
    g_s32IpuIrqRet = MI_IPU_CCIF_dev_init(pstIpuDev, pastTaskStruct, pstDrvStruct);
    CamOsPrintf("module [%s] init\n", name);
}

static void __exit mi_ipu_rmmod(const char *name)
{
    MI_IPU_CCIF_dev_deinit();
    MI_IPU_DeInit();
}

static void mi_ipu_process_init(MI_COMMON_Client_t *client)
{
    MI_IPU_TrackThreadInit(client->pid);
    CamOsPrintf("client [%d] connected, module:%s\n", client->pid, client->pstDevice->name);
}

static void mi_ipu_process_exit(MI_COMMON_Client_t *client)
{
    MI_IPU_TrackThreadExit(client->pid);
    CamOsPrintf("client [%d] disconnected, module:%s\n", client->pid, client->pstDevice->name);
}


static MI_DEVICE_Object_t ipu__midevice = {
    .name         = "ipu",
    .module_id    = E_MI_MODULE_ID_IPU,
    .minor        = 0,
    .ioctl_table  = ioctl_table,
    .table_size   = MI_IPU_CMD_MAX,
    .connected    = mi_ipu_process_init,
    .disconnected = mi_ipu_process_exit,
    .pstRwsem     = &mi_ipuApiCallRwsem,
};

static MI_DBG_LEVEL_e ipu_debug_level = MI_DBG_WRN;
static char           ipu_debug_file[256];
static char           ipu_debug_func[256];
module_param(ipu_debug_level, uint, 0644);
module_param_string(ipu_debug_file, ipu_debug_file, sizeof(ipu_debug_file), 0644);
module_param_string(ipu_debug_func, ipu_debug_func, sizeof(ipu_debug_func), 0644);

static CamProcEntry_t *debug_level_file;
static CamProcEntry_t *debug_file_file;
static CamProcEntry_t *debug_func_file;
static CamProcEntry_t *module_version_file;

MI_MODULE_Insmod ipu__Insmod __initdata = mi_ipu_insmod;
MI_MODULE_Rmmod ipu__Rmmod   __exitdata = mi_ipu_rmmod;

int __init ipu__module_init(void)
{
    INIT_LIST_HEAD(&ipu__midevice.list);
    CamOsRwsemInit(&mi_ipuApiCallRwsem);
    ipu__midevice.dir   = CamProcMkdir("mi_ipu", MI_DEVICE_GetProcModuleDir());
    debug_level_file    = CamProcCreate("debug_level", ipu__midevice.dir, number_show, number_write, &ipu_debug_level);
    debug_file_file     = CamProcCreate("debug_file", ipu__midevice.dir, debug_show, debug_write, ipu_debug_file);
    debug_func_file     = CamProcCreate("debug_func", ipu__midevice.dir, debug_show, debug_write, ipu_debug_func);
    module_version_file = CamProcCreate("module_version_file", ipu__midevice.dir, version_show, NULL,
                                        "Sigmastar Module version: project_commit.699b9f2 sdk_commit.7d2dfd4 "
                                        "mhal_commit.f76c372 build_time.20240618152505");
    if (ipu__Insmod)
    {
        ipu__Insmod(ipu__midevice.name);
    }

    return MI_DEVICE_Register(&ipu__midevice);
}

void __exit ipu__module_exit(void)
{
    MI_DEVICE_Unregister(&ipu__midevice);
    if (ipu__Rmmod)
    {
        ipu__Rmmod(ipu__midevice.name);
    }
    CamProcRemoveEntry("debug_level", ipu__midevice.dir);
    CamProcRemoveEntry("debug_file", ipu__midevice.dir);
    CamProcRemoveEntry("debug_func", ipu__midevice.dir);
    CamProcRemoveEntry("module_version_file", ipu__midevice.dir);
    CamProcRemoveEntry("mi_ipu", MI_DEVICE_GetProcModuleDir());
    CamOsRwsemDeinit(&mi_ipuApiCallRwsem);
}

CamProcEntry_t *MI_DEVICE_GetSelfDir_ipu(void)
{
    return ipu__midevice.dir;
}

MI_DEVICE_Object_t *MI_DEVICE_Instance_ipu(void)
{
    return &ipu__midevice;
}

MI_BOOL IS_PRINT_MATCH_ipu(int level, const char *file, const char *func)
{
    const char *p = NULL;

    if (level <= ipu_debug_level)
    {
        return TRUE;
    }

    if (ipu_debug_file[0])
    {
        p = strrchr(file, '/');
        if (p)
        {
            file = p + 1;
        }
        if (strstr(ipu_debug_file, file))
        {
            return TRUE;
        }
    }

    if (ipu_debug_func[0] && strstr(ipu_debug_func, func))
    {
        return TRUE;
    }

    return FALSE;
}

MI_DEVICE_WrapperFunction_t MI_DEVICE_WrapperFunction_ipu(int cmd)
{
    if (_IOC_NR(cmd) < MI_IPU_CMD_MAX)
    {
        return ioctl_table[_IOC_NR(cmd)];
    }

    return NULL;
}
