#include <linux/module.h>
#include <linux/ioctl.h>
#include <linux/kernel.h>
#include <linux/list.h>
#include <linux/proc_fs.h>
#include <linux/string.h>

#include "mi_common_datatype.h"
#include "cam_os_wrapper.h"
#include "mi_common_internal.h"
#define MI_MODULE_EXIT_HOOK() hal_ccif_cpu_exit()
#include "mi_module.h"
#include "mi_sys_datatype.h"
#include "mi_ipu_datatype.h"
#include "mi_ipu_common.h"
#include "mi_ipu_internal.h"
#include "ccif_message.h"
#include "hal_ccif_client.h"
#include "mdrv_ipu.h"
#include "ipu_ioctl.h"
#include "mi_print.h"
#include "mi_ipu_impl.h"

static DEFINE_MUTEX(mutex);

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

static MI_S32 MI_IPU_IOCTL_CreateChannel(MI_DEVICE_Context_t *env, void *ptr)
{
    return MI_IPU_IMPL_CreateChannel((IPU_info_t *)ptr);
}

static MI_S32 MI_IPU_IOCTL_DestroyChannel(MI_DEVICE_Context_t *env, void *ptr)
{
    return MI_IPU_IMPL_DestroyChannel((IPU_info_t *)ptr);
}

static MI_S32 MI_IPU_IOCTL_Invoke(MI_DEVICE_Context_t *env, void *ptr)
{
    return MI_IPU_IMPL_Invoke((MI_IPU_InOutTensorVector_t *)ptr);
}

static MI_S32 MI_IPU_IOCTL_SetMallocRegion(MI_DEVICE_Context_t *env, void *ptr)
{
    return MI_IPU_IMPL_SetMallocRegion((IPU_info_t *)ptr);
}

static MI_S32 MI_IPU_IOCTL_SetIpuParameter(MI_DEVICE_Context_t *env, void *ptr)
{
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

static void mi_ipu_insmod(const char *name)
{
    MDRV_IPU_MappingIO();
    drv_ccif_cpu_init();
    MI_IPU_init();
    MI_IPU_SysFsInit();
    MI_COMMON_Print("module [%s] init\n", name);
}

static void mi_ipu_process_init(MI_COMMON_Client_t *client)
{
    MI_IPU_TrackTaskInit(client->pid);
    MI_COMMON_Print("client [%d] connected, module:%s\n", client->pid, client->pstDevice->name);
}

static void mi_ipu_process_exit(MI_COMMON_Client_t *client)
{
    MI_IPU_TrackTaskExit(client->pid);
    MI_COMMON_Print("client [%d] disconnected, module:%s\n", client->pid, client->pstDevice->name);
}

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Sigmastar");

MI_MODULE_DECLARE(ipu, "20220607095135", ioctl_table, ARRAY_SIZE(ioctl_table), mi_ipu_insmod, mi_ipu_process_init, mi_ipu_process_exit, NULL, NULL);
