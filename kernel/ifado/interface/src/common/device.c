#include <linux/errno.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/string.h>
#include "cam_os_wrapper.h"
#include "cam_os_condition.h"
#include "cam_os_util_bitmap.h"
#include "cam_os_util_bug.h"
#include "cam_os_util_ioctl.h"
#include "cam_os_util_list.h"
#include "cam_device_wrapper.h"
#include "cam_proc_wrapper.h"
#include "mi_common_datatype.h"
#include "../../include/internal/kernel/mi_common_internal.h"
#include "../../include/internal/kernel/mi_device.h"
#include "../../include/common/mi_common_modparam.h"
#include "../../include/common/mi_common_cjson.h"

#define MI_DEVICE_MAX_MINOR       64
#define MI_DEVICE_MINOR_COUNT     256
#define MI_DEVICE_EXIT_TIMEOUT_MS 2000
#define MI_DEVICE_MAX_ARG_SIZE    4096
#define MI_DEVICE_IOC_MAGIC       'i'
#define MI_DEVICE_UT_IOC_MAGIC    'd'

MI_S32  MI_COMMON_ProcessInit(void);
MI_S32  MI_COMMON_ProcessDeInit(void);
MI_BOOL MI_DEVICE_IsCurrentExiting(void);
int     MI_DEVICE_GetPid(void);
int     MI_DEVICE_GetTgid(void);
int     core_module_init(void);
void    core_module_exit(void);

extern char config_json_path[];
extern char g_ModParamPath[];

void number_write(char *pBuf, int nLen, void *pData)
{
    MI_DBG_LEVEL_e *level = (MI_DBG_LEVEL_e *)pData;

    *level = CamOsStrtol(pBuf, NULL, 10);
}

void number_show(CamProcSeqFile_t *m, void *pData)
{
    CamProcSeqPrintf(m, "%d\n", *(MI_DBG_LEVEL_e *)pData);
}

void debug_write(char *pBuf, int nLen, void *pData)
{
    int   len  = nLen >= 255 ? 255 : nLen;
    char *pstr = (char *)pData;

    CamOsMemcpy(pstr, pBuf, len);
    pstr[len] = '\0';
}

void debug_show(CamProcSeqFile_t *m, void *pData)
{
    CamProcSeqPrintf(m, "%s\n", (char *)pData);
}

void version_show(CamProcSeqFile_t *m, void *pData)
{
    CamProcSeqPrintf(m, "%s\n", (char *)pData);
}

static int __is_space(char *str)
{
    while (*str)
    {
        if (*str != '\t' && *str != ' ')
        {
            return 0;
        }
        str++;
    }
    return 1;
}

static MI_BOOL g_LoadConfigJson   = true;
static MI_BOOL g_LoadModparamJson = true;

static CamOsMutex_t    device_mtx;
static CamProcEntry_t *root;
static CamProcEntry_t *node;
static CamProcEntry_t *module_version_file;
static CamProcEntry_t *pstModHalDir[E_MI_MODULE_ID_MAX + 1];
static int             device_major;

static MI_BOOL          g_bTaskInExiting;
CamOsCondition_t        g_miTaskInExitingEvent;
static struct CamClass *device_class;
static CAM_OS_LIST_HEAD(device_list);
static CAM_OS_LIST_HEAD(device_file_list);
static unsigned long  device_minors[MI_DEVICE_MAX_MINOR / CAM_OS_BITS_PER_LONG];
static struct module *device_owners[MI_DEVICE_MAX_MINOR];

struct CamClass *MI_DEVICE_GetClass(void)
{
    return device_class;
}

CamProcEntry_t *MI_DEVICE_GetProcModuleDir(void)
{
    return root;
}

CamProcEntry_t *MI_DEVICE_GetProcCommonModuleDir(void)
{
    return node;
}

CamProcEntry_t *MI_DEVICE_GetProcHalDir_Tag(int module_id)
{
    return pstModHalDir[module_id];
}

void MI_DEVICE_SetProcHalDir_Tag(int module_id, CamProcEntry_t *pEntry)
{
    pstModHalDir[module_id] = pEntry;
}

void MI_DEVICE_RegisterToAdaptor(void)
{
}

void MI_DEVICE_UnregisterToAdaptor(void)
{
}

MI_S32 MI_DEVICE_RemoteWrapper(unsigned short socid, MI_ModuleId_e module_id, int cmd, void *arg, int len)
{
    return -EINVAL;
}

int MI_DEVICE_RegisterOwner(MI_DEVICE_Object_t *device, struct module *owner)
{
    int err;
    int i;

    CamOsMutexLock(&device_mtx);
    i = CAM_OS_FIND_FIRST_ZERO_BIT(device_minors, MI_DEVICE_MAX_MINOR);
    if (i >= MI_DEVICE_MAX_MINOR)
    {
        err = -EBUSY;
        goto out;
    }

    device->minor = MI_DEVICE_MAX_MINOR - 1 - i;
    CAM_OS_SET_BIT(i, device_minors);

    device->this_device = CamDeviceCreate(device_class, NULL, CAM_DEVICE_MKDEV(device_major, device->minor), device,
                                          "mi_%s", device->name);
    if (CAM_OS_IS_ERR(device->this_device))
    {
        err = (int)device->this_device;
        CAM_OS_CLEAR_BIT(i, device_minors);
        goto out;
    }

    device_owners[device->minor] = owner;
    CAM_OS_LIST_ADD(&device->list, &device_list);
    err = 0;
out:
    CamOsMutexUnlock(&device_mtx);
    return err;
}

int MI_DEVICE_Register(MI_DEVICE_Object_t *device)
{
    return MI_DEVICE_RegisterOwner(device, THIS_MODULE);
}

void MI_DEVICE_Unregister(MI_DEVICE_Object_t *device)
{
    MI_DEVICE_File_t *f;
    int               i;

    if (CAM_OS_LIST_EMPTY(&device->list))
    {
        CamOsPrintf("err:device->list empty.\n");
        return;
    }

    i = MI_DEVICE_MAX_MINOR - 1 - device->minor;
    CamOsMutexLock(&device_mtx);
    CAM_OS_LIST_DEL(&device->list);
    CAM_OS_LIST_FOR_EACH_ENTRY(f, &device_file_list, list)
    {
        if (f->stClient.pstDevice == device)
        {
            if (device->disconnected)
            {
                device->disconnected(&f->stClient);
            }
            f->stClient.pstDevice = NULL;
        }
    }
    CamDeviceDestroy(device_class, CAM_DEVICE_MKDEV(device_major, device->minor));
    if (i < MI_DEVICE_MAX_MINOR && i >= 0)
    {
        CAM_OS_CLEAR_BIT(i, device_minors);
    }
    CamOsMutexUnlock(&device_mtx);
}

void MI_DEVICE_SetTaskExiting(void)
{
    if (!g_bTaskInExiting && MI_DEVICE_IsCurrentExiting())
    {
        g_bTaskInExiting = true;
    }
}

void MI_DEVICE_SetTaskExitDone(MI_DEVICE_Object_t *device)
{
    if (!CamOsMemcmp(device->name, "sys", CamOsStrlen("sys")) && g_bTaskInExiting == true
        && MI_DEVICE_IsCurrentExiting())
    {
        g_bTaskInExiting = false;
        CamOsConditionWakeUpAll(&g_miTaskInExitingEvent);
    }
}

static int MI_DEVICE_Open(void *handle)
{
    int                 minor = CamFileOpsGetMinorByHandle(handle);
    MI_DEVICE_Object_t *o     = NULL;
    MI_DEVICE_Object_t *pos;
    MI_DEVICE_File_t *  f;

    if (!CamFileOpsIsReadable(handle) || !CamFileOpsIsWritable(handle))
    {
        return -EACCES;
    }

    f = CamOsMemAlloc(sizeof(*f));
    if (!f)
    {
        return -ENOMEM;
    }

    CamOsMutexLock(&device_mtx);
    CAM_OS_LIST_FOR_EACH_ENTRY(pos, &device_list, list)
    {
        if (pos->minor == minor)
        {
            if (!try_module_get(device_owners[minor]))
            {
                break;
            }
            o                     = pos;
            f->owner              = device_owners[minor];
            f->stClient.pstDevice = o;
            f->stClient.tid       = MI_DEVICE_GetPid();
            f->stClient.pid       = MI_DEVICE_GetTgid();
            CamFileOpsSetPrivateDataByHandle(handle, f);
            CAM_OS_LIST_ADD_TAIL(&f->list, &device_file_list);
            break;
        }
    }
    CamOsMutexUnlock(&device_mtx);
    if (!o)
    {
        CamOsMemRelease(f);
        return -ENODEV;
    }

    CamOsConditionTimedWait(&g_miTaskInExitingEvent, !g_bTaskInExiting, MI_DEVICE_EXIT_TIMEOUT_MS);

    CamOsRwsemDownWrite(o->pstRwsem);
    if (o->connected)
    {
        o->connected(&f->stClient);
    }
    CamOsRwsemUpWrite(o->pstRwsem);
    return 0;
}

static int MI_DEVICE_Release(void *handle)
{
    MI_DEVICE_File_t *  f = CamFileOpsGetPrivateDataByHandle(handle);
    MI_DEVICE_Object_t *o;
    struct module *     owner;

    CamFileOpsSetPrivateDataByHandle(handle, NULL);
    if (f)
    {
        CamOsMutexLock(&device_mtx);
        CAM_OS_LIST_DEL(&f->list);
        o     = f->stClient.pstDevice;
        owner = f->owner;
        CamOsMutexUnlock(&device_mtx);
        if (!o)
        {
            CamOsMemRelease(f);
            module_put(owner);
            return 0;
        }

        CamOsRwsemDownWrite(o->pstRwsem);
        MI_DEVICE_SetTaskExiting();
        if (f->stClient.pstDevice->disconnected)
        {
            f->stClient.pstDevice->disconnected(&f->stClient);
        }
        MI_DEVICE_SetTaskExitDone(f->stClient.pstDevice);
        CamOsMemRelease(f);
        CamOsRwsemUpWrite(o->pstRwsem);
        module_put(owner);
    }
    return 0;
}

static long MI_DEVICE_Ioctl(unsigned int cmd, unsigned long ptr, void *handle)
{
    MI_DEVICE_File_t *        f      = CamFileOpsGetPrivateDataByHandle(handle);
    int                       findex = CAM_OS_IOC_NR(cmd);
    MI_DEVICE_IoctlWrapper_t *pstEntry;
    MI_DEVICE_Context_t       env;
    long                      rval;

    if (!f || !f->stClient.pstDevice)
    {
        return -ENODEV;
    }
    if (CAM_OS_IOC_TYPE(cmd) == MI_DEVICE_IOC_MAGIC)
    {
        if (findex >= f->stClient.pstDevice->table_size)
        {
            return -EIO;
        }
        pstEntry = &f->stClient.pstDevice->ioctl_table[findex];
    }
    else if (CAM_OS_IOC_TYPE(cmd) == MI_DEVICE_UT_IOC_MAGIC)
    {
        if (findex >= f->stClient.pstDevice->ut_table_size)
        {
            return -EIO;
        }
        pstEntry = &f->stClient.pstDevice->ut_ioctl_table[findex];
    }
    else
    {
        return -EIO;
    }
    if (!pstEntry->ioctl_func)
    {
        return -EIO;
    }

    memset(&env, 0, sizeof(env));
    env.eFrom = E_MI_COMMON_CALL_FROM_IOCTL;
    if (ptr)
    {
        struct
        {
            unsigned short     socid;
            int                len;
            unsigned long long ptr;
        } tr;
        void *arg;

        if (CamOsCopyFromUpperLayer(&tr, (void *)ptr, sizeof(tr)))
        {
            return -EFAULT;
        }
        if (tr.len > CAM_OS_IOC_SIZE(cmd))
        {
            CamOsPrintf(KERN_ERR "write cmd(0x%08x) overflow!", cmd);
            return -EINVAL;
        }
        if (tr.len > MI_DEVICE_MAX_ARG_SIZE)
        {
            CamOsPrintf(KERN_WARNING "write cmd(0x%08x) Send Big Data size(%d)!", cmd, tr.len);
        }

        if (CAM_OS_IOC_DIR(cmd) & CAM_OS_IOC_WRITE)
        {
            if (!tr.len)
            {
                CamOsPrintf(KERN_ERR "write cmd(0x%08x) send null data!", cmd);
                return -EINVAL;
            }
            arg = CamOsMemAlloc(tr.len);
            if (!arg)
            {
                return -ENOMEM;
            }
            if (CamOsCopyFromUpperLayer(arg, (void *)(unsigned long)tr.ptr, tr.len))
            {
                CamOsPrintf("copy frome user err!\n");
                CamOsMemRelease(arg);
                return -EFAULT;
            }
        }
        else if (CAM_OS_IOC_DIR(cmd) & CAM_OS_IOC_READ)
        {
            arg = CamOsMemCalloc(1, tr.len);
            if (!arg)
            {
                return -ENOMEM;
            }
        }
        else
        {
            CamOsPrintf(KERN_ERR "send a buffer to cmd(0x%08x) with CAM_OS_IOC_TYPE_NONE!\n", cmd);
            return -EINVAL;
        }

        if (pstEntry->u32IoctlSize && pstEntry->u32IoctlSize != tr.len)
        {
            CamOsPrintf(KERN_ERR "[%s]:[%s] tr.len:%d, but ioctl_table[%d].u32IoctlSize:%d.\n", __FUNCTION__,
                        f->stClient.pstDevice->name, tr.len, findex, pstEntry->u32IoctlSize);
            CamOsMemRelease(arg);
            return -EINVAL;
        }

        if (tr.socid == 0)
        {
            env.strModuleName = "common";
            env.pstClient     = &f->stClient;
            rval              = pstEntry->ioctl_func(&env, arg);
        }
        else
        {
            rval         = MI_DEVICE_RemoteWrapper(tr.socid, f->stClient.pstDevice->module_id, cmd, arg, tr.len);
            env.pstRwsem = NULL;
        }

        if (CAM_OS_IOC_DIR(cmd) & CAM_OS_IOC_READ)
        {
            if (CamOsCopyToUpperLayer((void *)(unsigned long)tr.ptr, arg, tr.len))
            {
                rval = -EFAULT;
            }
        }
        CamOsMemRelease(arg);
    }
    else
    {
        if (pstEntry->u32IoctlSize)
        {
            return -EINVAL;
        }
        env.strModuleName = "common";
        env.pstClient     = &f->stClient;
        rval              = pstEntry->ioctl_func(&env, NULL);
    }

    if (env.pstRwsem)
    {
        if (env.bRwsem)
        {
            CamOsRwsemUpWrite(env.pstRwsem);
        }
        else
        {
            CamOsRwsemUpRead(env.pstRwsem);
        }
    }
    return rval;
}

static CamFileops_t fops = {
    .open           = MI_DEVICE_Open,
    .release        = MI_DEVICE_Release,
    .unlocked_ioctl = MI_DEVICE_Ioctl,
};

void MI_DEVICE_NotifyMiSysExit(void)
{
}

static int core_module_resume(struct CamDevice *dev)
{
    MI_DEVICE_Object_t *o = CamDeviceGetDrvData(dev);

    if (o && o->resume)
    {
        return o->resume();
    }
    return 0;
}

static int core_module_suspend(struct CamDevice *dev)
{
    MI_DEVICE_Object_t *o = CamDeviceGetDrvData(dev);

    if (o && o->suspend)
    {
        return o->suspend();
    }
    return 0;
}

static int core_module_suspend_late(struct CamDevice *dev)
{
    MI_DEVICE_Object_t *o = CamDeviceGetDrvData(dev);

    if (o && o->suspend_late)
    {
        return o->suspend_late();
    }
    return 0;
}

static int core_module_resume_early(struct CamDevice *dev)
{
    MI_DEVICE_Object_t *o = CamDeviceGetDrvData(dev);

    if (o && o->resume_early)
    {
        return o->resume_early();
    }
    return 0;
}

static struct CamOsPmops core_dev_pm_ops = {
    .pm_suspend      = core_module_suspend,
    .pm_resume       = core_module_resume,
    .pm_suspend_late = core_module_suspend_late,
    .pm_resume_early = core_module_resume_early,
};

int core_module_init(void)
{
    int err;

    CamOsMutexInit(&device_mtx);
    CamOsConditionInit(&g_miTaskInExitingEvent);

    device_class = CamClassCreate(CAM_THIS_MODULE, "mi");
    if (CAM_OS_IS_ERR(device_class))
    {
        err = (int)device_class;
        goto fail_class;
    }
    CamClassRegistePmops(device_class, &core_dev_pm_ops);

    device_major = CamRegisterChrdev(0, 0, MI_DEVICE_MINOR_COUNT, "mi", &fops);
    err          = -EIO;
    if (device_major <= 0)
    {
        goto fail_chrdev;
    }

    root = CamProcMkdir("mi_modules", NULL);
    if (!root)
    {
        goto fail_proc;
    }

    node = CamProcMkdir("mi_common", root);
    if (!node)
    {
        goto fail_proc;
    }

    module_version_file = CamProcCreate("module_version_file", node, version_show, NULL,
                                        "Sigmastar Module version: project_commit.b588d4f sdk_commit.10ed65c "
                                        "build_time.2025-05-09_21-20-47");
    MI_COMMON_ProcessInit();

    g_LoadConfigJson   = !__is_space(config_json_path);
    g_LoadModparamJson = !__is_space(g_ModParamPath);
    CamOsPrintf(KERN_DEBUG "g_LoadConfigJson:%d, config_json_path:%s.\n", g_LoadConfigJson, config_json_path);
    CamOsPrintf(KERN_DEBUG "g_LoadModparamJson:%d, g_ModParamPath:%s.\n", g_LoadModparamJson, g_ModParamPath);
    if (g_LoadConfigJson)
    {
        mi_common_CjsonInitCustomerCjson();
    }
    if (g_LoadModparamJson)
    {
        mi_common_ModParamInit();
    }
    return 0;

fail_proc:
    CamOsPrintf(KERN_ERR "failed create /proc/mi_modules\n");
    CamUnRegisterChrdev(device_major, "mi");
fail_chrdev:
    CamOsPrintf(KERN_ERR "unable to get mi device\n");
    CamClassDestroy(device_class);
fail_class:
    CamOsPrintf(KERN_ERR "fail create class\n");
    CamOsConditionDeinit(&g_miTaskInExitingEvent);
    CamOsMutexDestroy(&device_mtx);
    return err;
}

void core_module_exit(void)
{
    if (g_LoadModparamJson)
    {
        mi_common_ModParamDeInit();
    }
    if (g_LoadConfigJson)
    {
        mi_common_CjsonDeInitCustomerCjson();
    }
    MI_COMMON_ProcessDeInit();
    CamProcRemoveEntry("module_version_file", node);
    CamProcRemoveEntry("mi_common", root);
    CamProcRemoveEntry("mi_modules", NULL);
    CamUnRegisterChrdev(device_major, "mi");
    CamClassDestroy(device_class);
    CamOsConditionDeinit(&g_miTaskInExitingEvent);
    CamOsMutexDestroy(&device_mtx);
}
