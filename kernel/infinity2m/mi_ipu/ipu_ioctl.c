#include <linux/io.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/proc_fs.h>
#include <linux/string.h>

#define MI_MODULE_RMMOD() mi_ipu_rmmod()

#include "cam_os_wrapper.h"
#include "mi_common_internal.h"
#include "mi_module.h"
#include "mi_sys_datatype.h"
#include "mi_sys_internal.h"
#include "drv_ccif_client.h"
#include "hal_ccif_client.h"
#include "ipu_ioctl.h"
#include "mi_ipu_impl.h"

#define RIU_BASE_IPU        0x18000000
#define RIU_BASE_CHIP_TOP   0x1f000000
#define RIU_SIZE            0x800000

static MI_S32 MI_IPU_IOCTL_DeviceLock(MI_DEVICE_Context_t *env, void *ptr)
{
    return MI_IPU_IMPL_DeviceLock(env->pstClient);
}

static MI_S32 MI_IPU_IOCTL_DeviceUnlock(MI_DEVICE_Context_t *env, void *ptr)
{
    return MI_IPU_IMPL_DeviceUnlock(env->pstClient);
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
};

static MI_SYS_DRV_HANDLE hSysDrvHandle;
static DEFINE_MUTEX(open_mutex);
static int open_cnt;

static int mi_ipu_register(void)
{
    extern struct proc_dir_entry *MI_DEVICE_GetSelfDir(void);
    extern struct proc_dir_entry *MI_COMMON_RealGetSelfDir(struct proc_dir_entry *proc_dir_entry);
    mi_sys_ModuleDevInfo_t stModInfo;
    mi_sys_ModuleDevProcfsOps_t pstModuleProcfsOps;

    memset(&stModInfo, 0, sizeof(stModInfo));
    stModInfo.eModuleId = E_MI_MODULE_ID_IPU;
    stModInfo.u32DevId = 0;
    stModInfo.u32DevChnNum = 0;

    memset(&pstModuleProcfsOps, 0, sizeof(pstModuleProcfsOps));
    pstModuleProcfsOps.OnDumpDevAttr = NULL;
    pstModuleProcfsOps.OnDumpChannelAttr = NULL;
    pstModuleProcfsOps.OnDumpInputPortAttr = NULL;
    pstModuleProcfsOps.OnDumpOutPortAttr = NULL;
    pstModuleProcfsOps.OnHelp = NULL;

    hSysDrvHandle = mi_sys_RegisterDev(&stModInfo, NULL, &pstModuleProcfsOps, MI_COMMON_RealGetSelfDir(MI_DEVICE_GetSelfDir()));
    if (!hSysDrvHandle)
    {
        CamOsPrintf("mi_sys_RegisterDev error.\n");
        return -1;
    }

    mi_sys_RegistCommand((MI_U8 *)"time_statistic", 0, MI_IPU_GetTimeStatistic, hSysDrvHandle);

    return 0;
}

static int mi_ipu_unregister(void)
{
    if (hSysDrvHandle)
        mi_sys_UnRegisterDev(hSysDrvHandle);
    hSysDrvHandle = NULL;

    return 0;
}

static void mi_ipu_insmod(const char *name)
{
    g_VirtRiuBaseIPU = (u32)ioremap(RIU_BASE_IPU, RIU_SIZE);
    g_VirtRiuBaseChipTop = (u32)ioremap(RIU_BASE_CHIP_TOP, RIU_SIZE);
    MI_IPU_init();
    if (g_VirtRiuBaseIPU && g_VirtRiuBaseChipTop && drv_ccif_cpu_init(g_VirtRiuBaseIPU) == 0)
    {
        g_bUnitFound = TRUE;
        return;
    }

    if (g_VirtRiuBaseIPU)
        iounmap((void __iomem *)g_VirtRiuBaseIPU);
    if (g_VirtRiuBaseChipTop)
        iounmap((void __iomem *)g_VirtRiuBaseChipTop);
    g_VirtRiuBaseIPU = 0;
    g_VirtRiuBaseChipTop = 0;
}

static void mi_ipu_rmmod(void)
{
    if (g_bUnitFound)
    {
        hal_ccif_cpu_exit(&ccif_client_dev);
        iounmap((void __iomem *)g_VirtRiuBaseIPU);
        iounmap((void __iomem *)g_VirtRiuBaseChipTop);
    }
    MI_IPU_deinit();
}

static void mi_ipu_process_init(MI_COMMON_Client_t *client)
{
    mutex_lock(&open_mutex);
    if (open_cnt++ == 0)
        mi_ipu_register();
    mutex_unlock(&open_mutex);
    MI_COMMON_Print("client [%d] connected, module:%s\n", client->pid, client->pstDevice->name);
}

static void mi_ipu_process_exit(MI_COMMON_Client_t *client)
{
    MI_IPU_IMPL_DeviceUnlock(client);
    mutex_lock(&open_mutex);
    if (--open_cnt == 0)
        mi_ipu_unregister();
    mutex_unlock(&open_mutex);
    MI_COMMON_Print("client [%d] disconnected, module:%s\n", client->pid, client->pstDevice->name);
}

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Sigmastar");

MI_MODULE_DECLARE(ipu, "20200312151929", ioctl_table, ARRAY_SIZE(ioctl_table), mi_ipu_insmod, mi_ipu_process_init, mi_ipu_process_exit);
