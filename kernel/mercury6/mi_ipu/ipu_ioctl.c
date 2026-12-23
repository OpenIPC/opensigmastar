#include <linux/module.h>
#include <linux/ioctl.h>
#include <linux/kernel.h>
#include <linux/list.h>
#include <linux/proc_fs.h>
#include <linux/string.h>

#include "mi_common_datatype.h"
#include "cam_os_wrapper.h"
#include "mi_common_internal.h"
#include "mi_device.h"
#include "mi_sys_datatype.h"
#include "mi_ipu_datatype.h"
#include "mi_ipu_common.h"
#include "mi_ipu_internal.h"
#include "ccif_message.h"
#include "mdrv_ipu.h"
#include "ipu_ioctl.h"
#include "mi_print.h"
#include "mi_ipu_impl.h"

static CamOsMutex_t mutex;

static MI_S32 MI_IPU_IOCTL_DeviceLock(MI_DEVICE_Context_t *env, void *ptr)
{
    return MI_IPU_IMPL_DeviceLock();
}

static MI_S32 MI_IPU_IOCTL_DeviceUnlock(MI_DEVICE_Context_t *env, void *ptr)
{
    return MI_IPU_IMPL_DeviceUnlock();
}

static MI_S32 MI_IPU_IOCTL_DeviceIsAlive(MI_DEVICE_Context_t *env, void *ptr)
{
    return MI_IPU_IMPL_DeviceIsAlive();
}

static MI_S32 MI_IPU_IOCTL_CreateDeviceRecord(MI_DEVICE_Context_t *env, void *ptr)
{
    return MI_IPU_IMPL_CreateDeviceRecord();
}

static MI_S32 MI_IPU_IOCTL_DestroyDeviceRecord(MI_DEVICE_Context_t *env, void *ptr)
{
    return MI_IPU_IMPL_DestroyDeviceRecord();
}

static MI_S32 MI_IPU_IOCTL_SetFirmwareMem(MI_DEVICE_Context_t *env, void *ptr)
{
    return MI_IPU_IMPL_SetFirmwareMem((MI_IPU_FirmwareAttr_t *)ptr);
}

static MI_S32 MI_IPU_IOCTL_GetFirmwareMem(MI_DEVICE_Context_t *env, void *ptr)
{
    return MI_IPU_IMPL_GetFirmwareMem((MI_IPU_FirmwareAttr_t *)ptr);
}

static MI_S32 MI_IPU_IOCTL_InitFirmware(MI_DEVICE_Context_t *env, void *ptr)
{
    return MI_IPU_IMPL_InitFirmware((MI_IPU_InitFirmware_t *)ptr);
}

static MI_S32 MI_IPU_IOCTL_DestroyFirmware(MI_DEVICE_Context_t *env, void *ptr)
{
    return MI_IPU_IMPL_DestroyFirmware();
}

static MI_S32 MI_IPU_IOCTL_GetChannelId(MI_DEVICE_Context_t *env, void *ptr)
{
    return MI_IPU_IMPL_GetChannelId((MI_IPU_CHN *)ptr);
}

static MI_S32 MI_IPU_IOCTL_PutChannelId(MI_DEVICE_Context_t *env, void *ptr)
{
    return MI_IPU_IMPL_PutChannelId((MI_IPU_CHN *)ptr);
}

static MI_BOOL _MI_IPU_InfoFits(const IPU_info_t *info, int added)
{
    return info->count >= 0 && info->count <= CCIF_PACKAGE_BUFFER_LEN - added;
}

static MI_S32 MI_IPU_IOCTL_CreateChannel(MI_DEVICE_Context_t *env, void *ptr)
{
    if (!_MI_IPU_InfoFits(ptr, 0))
        return E_IPU_ERR_ILLEGAL_INPUT_OUTPUT_PARAM;

    return MI_IPU_IMPL_CreateChannel((IPU_info_t *)ptr);
}

static MI_S32 MI_IPU_IOCTL_DestroyChannel(MI_DEVICE_Context_t *env, void *ptr)
{
    if (!_MI_IPU_InfoFits(ptr, 0))
        return E_IPU_ERR_ILLEGAL_INPUT_OUTPUT_PARAM;

    return MI_IPU_IMPL_DestroyChannel((IPU_info_t *)ptr);
}

static MI_S32 MI_IPU_IOCTL_Invoke(MI_DEVICE_Context_t *env, void *ptr)
{
    return MI_IPU_IMPL_Invoke((MI_IPU_InOutTensorVector_t *)ptr);
}

static MI_S32 MI_IPU_IOCTL_SetMallocRegion(MI_DEVICE_Context_t *env, void *ptr)
{
    if (!_MI_IPU_InfoFits(ptr, 1))
        return E_IPU_ERR_ILLEGAL_INPUT_OUTPUT_PARAM;

    return MI_IPU_IMPL_SetMallocRegion((IPU_info_t *)ptr);
}

static MI_S32 MI_IPU_IOCTL_SetIpuParameter(MI_DEVICE_Context_t *env, void *ptr)
{
    if (!_MI_IPU_InfoFits(ptr, 5))
        return E_IPU_ERR_ILLEGAL_INPUT_OUTPUT_PARAM;

    return MI_IPU_IMPL_SetIpuParameter((IPU_info_t *)ptr);
}

static MI_S32 MI_IPU_IOCTL_GetIpuVersion(MI_DEVICE_Context_t *env, void *ptr)
{
    return MI_IPU_IMPL_GetIpuVersion((MI_IPU_Version_t *)ptr);
}

static MI_S32 MI_IPU_IOCTL_GetIpuMmaName(MI_DEVICE_Context_t *env, void *ptr)
{
    return MI_IPU_IMPL_GetIpuMmaName((MI_IPU_MmaName_t *)ptr);
}

static MI_S32 MI_IPU_IOCTL_GetIpuFirmwareInfo(MI_DEVICE_Context_t *env, void *ptr)
{
    return MI_IPU_IMPL_GetIpuFirmwareInfo((MI_IPU_FirmwareSize_t *)ptr);
}

static MI_S32 MI_IPU_IOCTL_SetLibVer(MI_DEVICE_Context_t *env, void *ptr)
{
    return MI_IPU_IMPL_SetLibVer((MI_IPU_LibVer_t *)ptr);
}

static MI_DEVICE_WrapperFunction_t ioctl_table[E_MI_IPU_CMD_MAX] = {
    [E_MI_IPU_CMD_INITFIRMWARE] = MI_IPU_IOCTL_InitFirmware,
    [E_MI_IPU_CMD_DESTROYFIRMWARE] = MI_IPU_IOCTL_DestroyFirmware,
    [E_MI_IPU_CMD_INVOKE] = MI_IPU_IOCTL_Invoke,
    [E_MI_IPU_CMD_GETCHANNELID] = MI_IPU_IOCTL_GetChannelId,
    [E_MI_IPU_CMD_PUTCHANNELID] = MI_IPU_IOCTL_PutChannelId,
    [E_MI_IPU_CMD_CREATECHANNEL] = MI_IPU_IOCTL_CreateChannel,
    [E_MI_IPU_CMD_DESTROYCHANNEL] = MI_IPU_IOCTL_DestroyChannel,
    [E_MI_IPU_CMD_SETMALLOCREGION] = MI_IPU_IOCTL_SetMallocRegion,
    [E_MI_IPU_CMD_SETIPUPARAMETER] = MI_IPU_IOCTL_SetIpuParameter,
    [E_MI_IPU_CMD_DEVICELOCK] = MI_IPU_IOCTL_DeviceLock,
    [E_MI_IPU_CMD_DEVICEUNLOCK] = MI_IPU_IOCTL_DeviceUnlock,
    [E_MI_IPU_CMD_DEVICEISALIVE] = MI_IPU_IOCTL_DeviceIsAlive,
    [E_MI_IPU_CMD_CREATEDEVICERECORD] = MI_IPU_IOCTL_CreateDeviceRecord,
    [E_MI_IPU_CMD_DESTROYDEVICERECORD] = MI_IPU_IOCTL_DestroyDeviceRecord,
    [E_MI_IPU_CMD_SETFIRMWAREMEM] = MI_IPU_IOCTL_SetFirmwareMem,
    [E_MI_IPU_CMD_GETFIRMWAREMEM] = MI_IPU_IOCTL_GetFirmwareMem,
    [E_MI_IPU_CMD_GETIPUVERSION] = MI_IPU_IOCTL_GetIpuVersion,
    [E_MI_IPU_CMD_GETIPUMMANAME] = MI_IPU_IOCTL_GetIpuMmaName,
    [E_MI_IPU_CMD_GETIPUFIRMWAREINFO] = MI_IPU_IOCTL_GetIpuFirmwareInfo,
    [E_MI_IPU_CMD_SETLIBVER] = MI_IPU_IOCTL_SetLibVer,
};

#define MI_IPU_IOCTL_NUM (sizeof(ioctl_table) / sizeof(ioctl_table[0]))

static inline void mi_ipu_insmod(const char *name)
{
    MDRV_IPU_MappingIO();
    drv_ccif_cpu_init();
    MI_IPU_init();
    MI_IPU_SysFsInit();
    MI_COMMON_Print("module [%s] init\n", name);
}

static inline void mi_ipu_rmmod(void)
{
    MI_IPU_SysFsDeinit();
    drv_ccif_cpu_deinit();
    MI_IPU_deinit();
}

static void mi_ipu_process_init(MI_COMMON_Client_t *client)
{
    CamOsMutexLock(&mutex);
    MI_IPU_TrackTaskInit(client->pid);
    CamOsMutexUnlock(&mutex);
    MI_COMMON_Print("client [%d] connected, module:%s\n", client->pid, client->pstDevice->name);
}

static void mi_ipu_process_exit(MI_COMMON_Client_t *client)
{
    CamOsMutexLock(&mutex);
    MI_IPU_TrackTaskExit(client->pid);
    CamOsMutexUnlock(&mutex);
    MI_COMMON_Print("client [%d] disconnected, module:%s\n", client->pid, client->pstDevice->name);
}

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Sigmastar");

static MI_DEVICE_Object_t EXTRA_MODULE_NAME__midevice = {
    .name = "ipu",
    .minor = 0,
    .ioctl_table = ioctl_table,
    .table_size = MI_IPU_IOCTL_NUM,
    .connected = mi_ipu_process_init,
    .disconnected = mi_ipu_process_exit,
};

static MI_DBG_LEVEL_e debug_level = MI_DBG_WRN;
static char debug_file[256];
static char debug_func[256];
module_param(debug_level, uint, 0644);
module_param_string(debug_file, debug_file, sizeof(debug_file), 0644);
module_param_string(debug_func, debug_func, sizeof(debug_func), 0644);

static struct proc_dir_entry *debug_level_file;
static struct proc_dir_entry *debug_file_file;
static struct proc_dir_entry *debug_func_file;
static struct proc_dir_entry *module_version_file;

MI_DBG_LEVEL_e MI_DEVICE_GetDebugLevel(void)
{
    return debug_level;
}

struct proc_dir_entry *MI_DEVICE_GetSelfDir(void)
{
    return EXTRA_MODULE_NAME__midevice.dir;
}

MI_DEVICE_Object_t *MI_DEVICE_Instance(void)
{
    return &EXTRA_MODULE_NAME__midevice;
}

MI_BOOL MI_DEVICE_IsDebugFileMatch(const char *str)
{
    const char *p;

    if (!debug_file[0])
        return FALSE;
    p = strrchr(str, '/');
    if (p)
        str = p + 1;
    return strstr(debug_file, str) ? TRUE : FALSE;
}

MI_BOOL MI_DEVICE_IsDebugFuncMatch(const char *str)
{
    if (!debug_func[0])
        return FALSE;
    return strstr(debug_func, str) ? TRUE : FALSE;
}

MI_DEVICE_WrapperFunction_t MI_DEVICE_WrapperFunction(int cmd)
{
    int nr = _IOC_NR(cmd);

    if (nr < MI_IPU_IOCTL_NUM)
        return ioctl_table[nr];
    return NULL;
}

static int __init EXTRA_MODULE_NAME__module_init(void)
{
    INIT_LIST_HEAD(&EXTRA_MODULE_NAME__midevice.list);
    CamOsMutexInit(&mutex);
    EXTRA_MODULE_NAME__midevice.dir = proc_mkdir("mi_ipu", MI_DEVICE_GetProcModuleDir());
    debug_level_file = proc_create_data("debug_level", 0640, EXTRA_MODULE_NAME__midevice.dir, &mi_device_number_ops, &debug_level);
    debug_file_file = proc_create_data("debug_file", 0640, EXTRA_MODULE_NAME__midevice.dir, &mi_device_debug_file_ops, debug_file);
    debug_func_file = proc_create_data("debug_func", 0640, EXTRA_MODULE_NAME__midevice.dir, &mi_device_debug_func_ops, debug_func);
    module_version_file = proc_create_data("module_version_file", 0640, EXTRA_MODULE_NAME__midevice.dir, &mi_device_version_ops,
                                           "Sigmastar Module mi_ipu version: project_commit.bfeeaaa sdk_commit.460fb72 build_time.20220422200344");
    mi_ipu_insmod(EXTRA_MODULE_NAME__midevice.name);
    return MI_DEVICE_Register(&EXTRA_MODULE_NAME__midevice);
}

static void __exit EXTRA_MODULE_NAME__module_exit(void)
{
    proc_remove(debug_level_file);
    proc_remove(debug_file_file);
    proc_remove(debug_func_file);
    proc_remove(module_version_file);
    proc_remove(EXTRA_MODULE_NAME__midevice.dir);
    MI_DEVICE_Unregister(&EXTRA_MODULE_NAME__midevice);
    mi_ipu_rmmod();
    CamOsMutexDestroy(&mutex);
}

module_init(EXTRA_MODULE_NAME__module_init);
module_exit(EXTRA_MODULE_NAME__module_exit);
