#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/list.h>
#include <linux/proc_fs.h>
#include <linux/string.h>
#include <linux/uaccess.h>
#include <linux/vmalloc.h>

#include "cam_os_wrapper.h"
#include "mi_common_internal.h"
#include "mi_device.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_scl_datatype.h"
#include "mhal_vpe.h"
#include "mi_scl_impl_datatype.h"
#include "scl_ioctl.h"
#include "mi_scl_impl.h"
#include "mi_print.h"

#define AUTO_LOCK(env, mutex)                \
    do                                       \
    {                                        \
        MI_DEVICE_Context_t *_env = env;     \
        CamOsMutexLock(&mutex);              \
        _env->pstMutex = &mutex;             \
    } while (0)

static CamOsMutex_t mutex;

MI_S32 MI_SCL_IOCTL_CreateDevice(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
    MI_SCL_IoctlDevAttr_t *pstCreateDev = (MI_SCL_IoctlDevAttr_t *)ptr;
    MI_SCL_DEV devId = pstCreateDev->DevId;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_SCL_IMPL_CreateDevice(devId, &pstCreateDev->stDevAttr);

    return s32Ret;
}

MI_S32 MI_SCL_IOCTL_DestoryDevice(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
    MI_SCL_DEV devId = *(MI_SCL_DEV *)ptr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_SCL_IMPL_DestroyDevice(devId);

    return s32Ret;
}

MI_S32 MI_SCL_IOCTL_CreateChannel(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
    MI_SCL_IoctlChnAttr_t *pstCreateChn = (MI_SCL_IoctlChnAttr_t *)ptr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_SCL_IMPL_CreateChannel(pstCreateChn->DevId, pstCreateChn->ChnId, &pstCreateChn->stChAttr);

    return s32Ret;
}

MI_S32 MI_SCL_IOCTL_DestroyChannel(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
    MI_SCL_IoctlDevChnId_t *pstDevChn = (MI_SCL_IoctlDevChnId_t *)ptr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_SCL_IMPL_DestroyChannel(pstDevChn->DevId, pstDevChn->ChnId);

    return s32Ret;
}

MI_S32 MI_SCL_IOCTL_SetChnParam(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
    MI_SCL_IoctlChnParam_t *pstSCLChnParam = (MI_SCL_IoctlChnParam_t *)ptr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_SCL_IMPL_SetChnParam(pstSCLChnParam->DevId, pstSCLChnParam->ChnId, &pstSCLChnParam->stChnParam);

    return s32Ret;
}

MI_S32 MI_SCL_IOCTL_GetChnParam(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
    MI_SCL_IoctlChnParam_t *pstSCLChnParam = (MI_SCL_IoctlChnParam_t *)ptr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_SCL_IMPL_GetChnParam(pstSCLChnParam->DevId, pstSCLChnParam->ChnId, &pstSCLChnParam->stChnParam);

    return s32Ret;
}

MI_S32 MI_SCL_IOCTL_SetInputPortCrop(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
    MI_SCL_IoctlInputPortCrop_t *pstSCLInputCrop = (MI_SCL_IoctlInputPortCrop_t *)ptr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_SCL_IMPL_SetInputPortCrop(pstSCLInputCrop->DevId, pstSCLInputCrop->ChnId, &pstSCLInputCrop->stCropInfo);

    return s32Ret;
}

MI_S32 MI_SCL_IOCTL_GetInputPortCrop(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
    MI_SCL_IoctlInputPortCrop_t *pstSCLInputCrop = (MI_SCL_IoctlInputPortCrop_t *)ptr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_SCL_IMPL_GetInputPortCrop(pstSCLInputCrop->DevId, pstSCLInputCrop->ChnId, &pstSCLInputCrop->stCropInfo);

    return s32Ret;
}

MI_S32 MI_SCL_IOCTL_StartChannel(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
    MI_SCL_IoctlDevChnId_t *pstSCLDevChnId = (MI_SCL_IoctlDevChnId_t *)ptr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_SCL_IMPL_StartChannel(pstSCLDevChnId->DevId, pstSCLDevChnId->ChnId);

    return s32Ret;
}

MI_S32 MI_SCL_IOCTL_StopChannel(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
    MI_SCL_IoctlDevChnId_t *pstSCLDevChnId = (MI_SCL_IoctlDevChnId_t *)ptr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_SCL_IMPL_StopChannel(pstSCLDevChnId->DevId, pstSCLDevChnId->ChnId);

    return s32Ret;
}

MI_S32 MI_SCL_IOCTL_SetOutputPortParam(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
    MI_SCL_IoctlSetOutputPortParam_t *pstSCLOutputParam = (MI_SCL_IoctlSetOutputPortParam_t *)ptr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_SCL_IMPL_SetOutputPortParam(pstSCLOutputParam->stDevChnPortId.DevId, pstSCLOutputParam->stDevChnPortId.ChnId,
                                            pstSCLOutputParam->stDevChnPortId.PortId, &pstSCLOutputParam->stOutputParam);

    return s32Ret;
}

MI_S32 MI_SCL_IOCTL_GetOutputPortParam(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
    MI_SCL_IoctlSetOutputPortParam_t *pstSCLOutputParam = (MI_SCL_IoctlSetOutputPortParam_t *)ptr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_SCL_IMPL_GetOutputPortParam(pstSCLOutputParam->stDevChnPortId.DevId, pstSCLOutputParam->stDevChnPortId.ChnId,
                                            pstSCLOutputParam->stDevChnPortId.PortId, &pstSCLOutputParam->stOutputParam);

    return s32Ret;
}

MI_S32 MI_SCL_IOCTL_EnableOutputPort(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
    MI_SCL_DevChnPortId_t *pstSCLDevChnPortId = (MI_SCL_DevChnPortId_t *)ptr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_SCL_IMPL_EnableOutputPort(pstSCLDevChnPortId->DevId, pstSCLDevChnPortId->ChnId, pstSCLDevChnPortId->PortId);

    return s32Ret;
}

MI_S32 MI_SCL_IOCTL_DisableOutputPort(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
    MI_SCL_DevChnPortId_t *pstSCLDevChnPortId = (MI_SCL_DevChnPortId_t *)ptr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_SCL_IMPL_DisableOutputPort(pstSCLDevChnPortId->DevId, pstSCLDevChnPortId->ChnId, pstSCLDevChnPortId->PortId);

    return s32Ret;
}

MI_S32 MI_SCL_IOCTL_StretchBuf(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
    MI_SCL_StretchBuff_t *pstSclStrectBuff = (MI_SCL_StretchBuff_t *)ptr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_SCL_IMPL_StretchBuf(&pstSclStrectBuff->stSrcBuf, &pstSclStrectBuff->stSrcCrop, &pstSclStrectBuff->stDstBuf,
                                    pstSclStrectBuff->eFilterType);

    return s32Ret;
}

static MI_DEVICE_WrapperFunction_t g_ioctlTable[E_MI_SCL_CMD_MAX] = {
    [E_MI_SCL_CMD_CREATE_DEVICE] = MI_SCL_IOCTL_CreateDevice,
    [E_MI_SCL_CMD_DESTROY_DEVICE] = MI_SCL_IOCTL_DestoryDevice,
    [E_MI_SCL_CMD_CREATE_CHANNEL] = MI_SCL_IOCTL_CreateChannel,
    [E_MI_SCL_CMD_DESTROY_CHANNEL] = MI_SCL_IOCTL_DestroyChannel,
    [E_MI_SCL_CMD_SET_INPUTPORT_CROP] = MI_SCL_IOCTL_SetInputPortCrop,
    [E_MI_SCL_CMD_GET_INPUTPORT_CROP] = MI_SCL_IOCTL_GetInputPortCrop,
    [E_MI_SCL_CMD_SET_CHN_PARAM] = MI_SCL_IOCTL_SetChnParam,
    [E_MI_SCL_CMD_GET_CHN_PARAM] = MI_SCL_IOCTL_GetChnParam,
    [E_MI_SCL_CMD_START_CHANNEL] = MI_SCL_IOCTL_StartChannel,
    [E_MI_SCL_CMD_STOP_CHANNEL] = MI_SCL_IOCTL_StopChannel,
    [E_MI_SCL_CMD_SET_OUTPUTPORT_PARAM] = MI_SCL_IOCTL_SetOutputPortParam,
    [E_MI_SCL_CMD_GET_OUTPUTPORT_PARAM] = MI_SCL_IOCTL_GetOutputPortParam,
    [E_MI_SCL_CMD_ENABLE_OUTPUTPORT] = MI_SCL_IOCTL_EnableOutputPort,
    [E_MI_SCL_CMD_DISABLE_OUTPUTPORT] = MI_SCL_IOCTL_DisableOutputPort,
    [E_MI_SCL_CMD_STRETCH_BUF] = MI_SCL_IOCTL_StretchBuf,
};

static void MI_SCL_IOCTL_ProcessInit(MI_COMMON_Client_t *client);
static void MI_SCL_IOCTL_ProcessExit(MI_COMMON_Client_t *client);
static inline void MI_SCL_IOCTL_Insmod(const char *name);

MODULE_LICENSE("Proprietary");
MODULE_AUTHOR("Sigmastar");

static MI_DEVICE_Object_t EXTRA_MODULE_NAME__midevice = {
    .name = "scl",
    .minor = 0,
    .ioctl_table = g_ioctlTable,
    .table_size = E_MI_SCL_CMD_MAX,
    .connected = MI_SCL_IOCTL_ProcessInit,
    .disconnected = MI_SCL_IOCTL_ProcessExit,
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

inline struct proc_dir_entry *MI_DEVICE_GetSelfDir(void)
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

    if (nr < E_MI_SCL_CMD_MAX)
        return g_ioctlTable[nr];
    return NULL;
}

static int __init EXTRA_MODULE_NAME__module_init(void)
{
    INIT_LIST_HEAD(&EXTRA_MODULE_NAME__midevice.list);
    CamOsMutexInit(&mutex);
    EXTRA_MODULE_NAME__midevice.dir = proc_mkdir("mi_scl", MI_DEVICE_GetProcModuleDir());
    debug_level_file = proc_create_data("debug_level", 0640, EXTRA_MODULE_NAME__midevice.dir, &mi_device_number_ops, &debug_level);
    debug_file_file = proc_create_data("debug_file", 0640, EXTRA_MODULE_NAME__midevice.dir, &mi_device_debug_file_ops, debug_file);
    debug_func_file = proc_create_data("debug_func", 0640, EXTRA_MODULE_NAME__midevice.dir, &mi_device_debug_func_ops, debug_func);
    module_version_file = proc_create_data("module_version_file", 0640, EXTRA_MODULE_NAME__midevice.dir, &mi_device_version_ops,
                                           "Sigmastar Module mi_scl version: project_commit.4314ad5 sdk_commit.0912413 build_time.20211116181558");
    MI_SCL_IOCTL_Insmod(EXTRA_MODULE_NAME__midevice.name);
    return MI_DEVICE_Register(&EXTRA_MODULE_NAME__midevice);
}

static void __exit EXTRA_MODULE_NAME__module_exit(void)
{
    remove_proc_subtree(EXTRA_MODULE_NAME__midevice.name, NULL);
    proc_remove(debug_level_file);
    proc_remove(debug_file_file);
    proc_remove(debug_func_file);
    proc_remove(module_version_file);
    proc_remove(EXTRA_MODULE_NAME__midevice.dir);
    CamOsMutexDestroy(&mutex);
    MI_DEVICE_Unregister(&EXTRA_MODULE_NAME__midevice);
}

module_init(EXTRA_MODULE_NAME__module_init);
module_exit(EXTRA_MODULE_NAME__module_exit);

static ssize_t sclproc_file_write(struct file *filp, const char *buf, size_t size, loff_t *off)
{
    char cmd[32];
    char *kbuf;
    char param[4][128];

    memset(param, 0, sizeof(param));
    kbuf = vmalloc(size);
    if (copy_from_user(kbuf, buf, size))
    {
        MI_COMMON_Print("[%s] copy user data failed!!!\n", __FUNCTION__);
        vfree(kbuf);
        return 0;
    }

    sscanf(kbuf, "%s %s %s %s %s", cmd, param[0], param[1], param[2], param[3]);
    vfree(kbuf);

    return size;
}

static ssize_t sclproc_file_read(struct file *fp, char *buf, size_t size, loff_t *ppos)
{
    return 0;
}

static int MI_SCL_IOCTL_ProcFileOpen(struct inode *inode, struct file *fp)
{
    return 0;
}

static const struct file_operations SCLPROC_FOPS = {
    .owner = THIS_MODULE,
    .open = MI_SCL_IOCTL_ProcFileOpen,
    .read = sclproc_file_read,
    .write = sclproc_file_write,
};

static inline void MI_SCL_IOCTL_Insmod(const char *name)
{
    struct proc_dir_entry *sclprocDir = proc_mkdir(name, NULL);

    proc_create("scl_debug", 0x644, sclprocDir, &SCLPROC_FOPS);
    MI_COMMON_Print("module [%s] init\n", name);
    MI_SCL_IMPL_DevInitParam();
}

static void MI_SCL_IOCTL_ProcessInit(MI_COMMON_Client_t *client)
{
    printk(KERN_NOTICE "client [%d] connected, module:%s\n", client->pid, client->pstDevice->name);
    CamOsMutexLock(&mutex);
    MI_SCL_IMPL_Init();
    CamOsMutexUnlock(&mutex);
}

static void MI_SCL_IOCTL_ProcessExit(MI_COMMON_Client_t *client)
{
    printk(KERN_NOTICE "client [%d] disconnected, module:%s\n", client->pid, client->pstDevice->name);
    CamOsMutexLock(&mutex);
    MI_SCL_IMPL_DeInit();
    CamOsMutexUnlock(&mutex);
}
