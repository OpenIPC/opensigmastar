#include <linux/errno.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/preempt.h>
#include <linux/string.h>
#include <linux/types.h>
#include "cam_os_wrapper.h"
#include "cam_os_condition.h"
#include "cam_os_util_bitmap.h"
#include "cam_os_util_bug.h"
#include "cam_os_util_ioctl.h"
#include "cam_os_util_list.h"
#include "cam_device_wrapper.h"
#include "cam_proc_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_common_cjson_internal.h"
#include "mi_common_internal.h"
#include "mi_device.h"
#include "mi_common_modparam.h"
#include "mi_common_cjson.h"

#define MI_DEVICE_MAX_MINOR       64
#define MI_DEVICE_MINOR_COUNT     256
#define MI_DEVICE_EXIT_TIMEOUT_MS 2000
#define MI_DEVICE_MAX_ARG_SIZE    4096
#define MI_DEVICE_IOC_MAGIC       'i'
#define MI_DEVICE_UT_IOC_MAGIC    'd'

MI_S32  MI_COMMON_PROCESS_Init(void);
MI_S32  MI_COMMON_PROCESS_DeInit(void);
MI_BOOL MI_DEVICE_IsCurrentExiting(void);
void    MI_COMMON_RecodeTimeStamp(int mark, const char *name);
int     MI_DEVICE_GetPid(void);
int     MI_DEVICE_GetTgid(void);
int     core_module_init(void);
void    core_module_exit(void);

extern char g_configJsonPath[];
extern char g_modParamPath[];

static CamProcEntry_t *gp_procMiRoot;
static CamProcEntry_t *gp_procMiNode;
static CamProcEntry_t *g_pstModHalDir[E_MI_MODULE_ID_MAX + 1];
static MI_BOOL         g_LoadConfigJson   = true;
static MI_BOOL         g_LoadModparamJson = true;

void MI_DEVICE_NumberWrite(char *pBuf, int nLen, void *pData)
{
    MI_DBG_LEVEL_e *level = (MI_DBG_LEVEL_e *)pData;

    *level = CamOsStrtol(pBuf, NULL, 10);
}

void MI_DEVICE_NumberShow(CamProcSeqFile_t *m, void *pData)
{
    CamProcSeqPrintf(m, "%d\n", *(MI_DBG_LEVEL_e *)pData);
}

void MI_DEVICE_DebugWrite(char *pBuf, int nLen, void *pData)
{
    int   len  = nLen >= 255 ? 255 : nLen;
    char *pstr = (char *)pData;

    CamOsMemcpy(pstr, pBuf, len);
    pstr[len] = '\0';
}

void MI_DEVICE_DebugShow(CamProcSeqFile_t *m, void *pData)
{
    CamProcSeqPrintf(m, "%s\n", (char *)pData);
}

void MI_DEVICE_VersionShow(CamProcSeqFile_t *m, void *pData)
{
    CamProcSeqPrintf(m, "%s\n", (char *)pData);
}

static int _MI_DEVICE_IsSpace(char *str)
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

CamProcEntry_t *MI_DEVICE_GetProcModuleDir(void)
{
    return gp_procMiRoot;
}

CamProcEntry_t *MI_DEVICE_GetProcCommonModuleDir(void)
{
    return gp_procMiNode;
}

CamProcEntry_t *MI_DEVICE_GetProcHalDir_Tag(int module_id)
{
    if (module_id >= 0 && module_id <= E_MI_MODULE_ID_MAX)
    {
        return g_pstModHalDir[module_id];
    }
    return NULL;
}

void MI_DEVICE_SetProcHalDir_Tag(int module_id, CamProcEntry_t *pEntry)
{
    if (module_id >= 0 && module_id <= E_MI_MODULE_ID_MAX)
    {
        g_pstModHalDir[module_id] = pEntry;
    }
}

static CamOsMutex_t     gp_deviceMtx;
static int              g_s32DeviceMajor;
MI_BOOL                 g_bTaskInExiting;
CamOsCondition_t        gp_miTaskInExitingEvent;
static struct CamClass *gp_deviceClass;
static CAM_OS_LIST_HEAD(device_list);
static unsigned long device_minors[MI_DEVICE_MAX_MINOR / CAM_OS_BITS_PER_LONG];

struct CamClass *MI_DEVICE_GetClass(void)
{
    return gp_deviceClass;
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

int MI_DEVICE_Register(MI_DEVICE_Object_t *device)
{
    int err;
    int i;

    CamOsMutexLock(&gp_deviceMtx);
    i = CAM_OS_FIND_FIRST_ZERO_BIT(device_minors, MI_DEVICE_MAX_MINOR);
    if (i >= MI_DEVICE_MAX_MINOR)
    {
        err = -EBUSY;
        goto out;
    }

    device->minor = MI_DEVICE_MAX_MINOR - 1 - i;
    CAM_OS_SET_BIT(i, device_minors);

    device->this_device = CamDeviceCreate(gp_deviceClass, NULL, CAM_DEVICE_MKDEV(g_s32DeviceMajor, device->minor), device,
                                          "mi_%s", device->name);
    if (CAM_OS_IS_ERR(device->this_device))
    {
        err = (int)device->this_device;
        CAM_OS_CLEAR_BIT(i, device_minors);
        goto out;
    }

    CAM_OS_LIST_ADD(&device->list, &device_list);
    err = 0;
out:
    CamOsMutexUnlock(&gp_deviceMtx);
    return err;
}

void MI_DEVICE_Unregister(MI_DEVICE_Object_t *device)
{
    int i = MI_DEVICE_MAX_MINOR - 1 - device->minor;

    if (CAM_OS_LIST_EMPTY(&device->list))
    {
        CamOsPrintf("err:device->list empty.\n");
        return;
    }

    CamOsMutexLock(&gp_deviceMtx);
    CAM_OS_LIST_DEL(&device->list);
    CamDeviceDestroy(gp_deviceClass, CAM_DEVICE_MKDEV(g_s32DeviceMajor, device->minor));
    if (i < MI_DEVICE_MAX_MINOR && i >= 0)
    {
        CAM_OS_CLEAR_BIT(i, device_minors);
    }
    CamOsMutexUnlock(&gp_deviceMtx);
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
        CamOsConditionWakeUpAll(&gp_miTaskInExitingEvent);
    }
}

static struct module *_MI_DEVICE_GetOwner(MI_DEVICE_Object_t *device)
{
    struct module *owner;

    preempt_disable();
    owner = __module_address((unsigned long)device->ioctl_table);
    if (owner && !try_module_get(owner))
    {
        owner = ERR_PTR(-ENODEV);
    }
    preempt_enable();
    return owner;
}

static int _MI_DEVICE_Open(void *handle)
{
    int                 minor = CamFileOpsGetMinorByHandle(handle);
    MI_DEVICE_Object_t *o     = NULL;
    MI_DEVICE_File_t *  f     = NULL;

    if (!CamFileOpsIsReadable(handle) || !CamFileOpsIsWritable(handle))
    {
        return -EACCES;
    }

    CamOsMutexLock(&gp_deviceMtx);
    CAM_OS_LIST_FOR_EACH_ENTRY(o, &device_list, list)
    {
        if (o->minor == minor)
        {
            struct module *owner = _MI_DEVICE_GetOwner(o);

            if (IS_ERR(owner))
            {
                break;
            }
            f = CamOsMemAlloc(sizeof(*f));
            if (!f)
            {
                module_put(owner);
                CamOsMutexUnlock(&gp_deviceMtx);
                return -ENOMEM;
            }
            f->owner              = owner;
            f->stClient.pstDevice = o;
            f->stClient.tid       = MI_DEVICE_GetPid();
            f->stClient.pid       = MI_DEVICE_GetTgid();
            CamFileOpsSetPrivateDataByHandle(handle, f);
            break;
        }
    }
    CamOsMutexUnlock(&gp_deviceMtx);
    if (!f)
    {
        return -ENODEV;
    }

    CamOsConditionTimedWait(&gp_miTaskInExitingEvent, !g_bTaskInExiting, MI_DEVICE_EXIT_TIMEOUT_MS);

    CamOsRwsemDownWrite(o->pstRwsem);
    if (o->connected)
    {
        o->connected(&f->stClient);
    }
    CamOsRwsemUpWrite(o->pstRwsem);
    return 0;
}

static int _MI_DEVICE_Release(void *handle)
{
    MI_DEVICE_File_t *f = CamFileOpsGetPrivateDataByHandle(handle);

    CamFileOpsSetPrivateDataByHandle(handle, NULL);
    if (f)
    {
        MI_DEVICE_Object_t *o     = f->stClient.pstDevice;
        struct module *     owner = f->owner;

        CamOsRwsemDownWrite(o->pstRwsem);
        MI_DEVICE_SetTaskExiting();
        if (o->disconnected)
        {
            o->disconnected(&f->stClient);
        }
        MI_DEVICE_SetTaskExitDone(o);
        CamOsMemRelease(f);
        CamOsRwsemUpWrite(o->pstRwsem);
        module_put(owner);
    }
    return 0;
}

static long _MI_DEVICE_Ioctl(unsigned int cmd, unsigned long ptr, void *handle)
{
    MI_DEVICE_File_t *  f      = CamFileOpsGetPrivateDataByHandle(handle);
    int                 findex = CAM_OS_IOC_NR(cmd);
    long                rval;

    MI_DEVICE_IoctlWrapper_t *pstEntry = NULL;

    if (!f || !f->stClient.pstDevice)
    {
        CamOsPrintf(KERN_ERR "Wrong parameter detected! f or f->stClient.pstDevice is NULL, file:0x%p !\n", f);
        return -EIO;
    }

    if (CAM_OS_IOC_TYPE(cmd) == MI_DEVICE_IOC_MAGIC && findex < f->stClient.pstDevice->table_size
        && f->stClient.pstDevice->ioctl_table)
    {
        pstEntry = &f->stClient.pstDevice->ioctl_table[findex];
    }
    else if (CAM_OS_IOC_TYPE(cmd) == MI_DEVICE_UT_IOC_MAGIC && findex < f->stClient.pstDevice->ut_table_size
             && f->stClient.pstDevice->ut_ioctl_table)
    {
        pstEntry = &f->stClient.pstDevice->ut_ioctl_table[findex];
    }

    if (pstEntry && pstEntry->ioctl_func)
    {
        MI_DEVICE_Context_t env;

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
            if (tr.len < 0)
            {
                return -EINVAL;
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

            if ((CAM_OS_IOC_DIR(cmd) & CAM_OS_IOC_READ) && !rval)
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

    CamOsPrintf(KERN_ERR "mod%d, cmdType:%c, index:%d, tabSize:%d, utTabSize:%d, if the setting is normal above, maybe the (ut)ioctl table or func is NULL !\n", f->stClient.pstDevice->module_id, CAM_OS_IOC_TYPE(cmd), findex,
                f->stClient.pstDevice->table_size, f->stClient.pstDevice->ut_table_size);
    return -EIO;
}

static CamFileops_t g_stFops = {
    .open           = _MI_DEVICE_Open,
    .release        = _MI_DEVICE_Release,
    .unlocked_ioctl = _MI_DEVICE_Ioctl,
};

void MI_DEVICE_NotifyMiSysExit(void)
{
}

static int _MI_DEVICE_Resume(struct CamDevice *dev)
{
    MI_DEVICE_Object_t *o = CamDeviceGetDrvData(dev);

    if (o && o->resume)
    {
        return o->resume();
    }
    return 0;
}

static int _MI_DEVICE_Suspend(struct CamDevice *dev)
{
    MI_DEVICE_Object_t *o = CamDeviceGetDrvData(dev);

    if (o && o->suspend)
    {
        return o->suspend();
    }
    return 0;
}

static int _MI_DEVICE_SuspendLate(struct CamDevice *dev)
{
    MI_DEVICE_Object_t *o = CamDeviceGetDrvData(dev);

    if (o && o->suspend_late)
    {
        return o->suspend_late();
    }
    return 0;
}

static int _MI_DEVICE_ResumeEarly(struct CamDevice *dev)
{
    MI_DEVICE_Object_t *o = CamDeviceGetDrvData(dev);

    if (o && o->resume_early)
    {
        return o->resume_early();
    }
    return 0;
}

static struct CamOsPmops g_stMiDevicePmOps = {
    .pm_suspend      = _MI_DEVICE_Suspend,
    .pm_resume       = _MI_DEVICE_Resume,
    .pm_suspend_late = _MI_DEVICE_SuspendLate,
    .pm_resume_early = _MI_DEVICE_ResumeEarly,
};

int core_module_init(void)
{
    int err;

    MI_COMMON_RecodeTimeStamp(703, "mi_common_init_start+");
    CamOsMutexInit(&gp_deviceMtx);
    CamOsConditionInit(&gp_miTaskInExitingEvent);

    gp_deviceClass = CamClassCreate(CAM_THIS_MODULE, "mi");
    if (CAM_OS_IS_ERR(gp_deviceClass))
    {
        err = (int)gp_deviceClass;
        goto fail_class;
    }
    CamClassRegistePmops(gp_deviceClass, &g_stMiDevicePmOps);

    g_s32DeviceMajor = CamRegisterChrdev(0, 0, MI_DEVICE_MINOR_COUNT, "mi", &g_stFops);
    err          = -EIO;
    if (g_s32DeviceMajor <= 0)
    {
        goto fail_chrdev;
    }

    gp_procMiRoot = CamProcMkdir("mi_modules", NULL);
    if (!gp_procMiRoot)
    {
        goto fail_proc;
    }

    gp_procMiNode = CamProcMkdir("mi_common", gp_procMiRoot);
    if (!gp_procMiNode)
    {
        goto fail_proc;
    }

    CamProcCreate("module_version_file", gp_procMiNode, MI_DEVICE_VersionShow, NULL,
                                        "Sgs Module version: project_commit.83d2368 sdk_commit.da356bd "
                  "sdklinux_commit.57d12ef build_time.2025-12-30_11-19-24");
    MI_COMMON_PROCESS_Init();

    g_LoadConfigJson   = !_MI_DEVICE_IsSpace(g_configJsonPath);
    g_LoadModparamJson = !_MI_DEVICE_IsSpace(g_modParamPath);
    CamOsPrintf(KERN_DEBUG "g_LoadConfigJson:%d, g_configJsonPath:%s.\n", g_LoadConfigJson, g_configJsonPath);
    CamOsPrintf(KERN_DEBUG "g_LoadModparamJson:%d, g_modParamPath:%s.\n", g_LoadModparamJson, g_modParamPath);
    if (g_LoadConfigJson)
    {
        MI_COMMON_CJSON_InitCustomerCjson();
    }
    if (g_LoadModparamJson)
    {
        MI_COMMON_MODPARAM_Init();
    }
    MI_COMMON_RecodeTimeStamp(768, "mi_common_init_end+");
    return 0;

fail_proc:
    CamOsPrintf(KERN_ERR "failed create /proc/mi_modules\n");
    CamUnRegisterChrdev(g_s32DeviceMajor, "mi");
fail_chrdev:
    CamOsPrintf(KERN_ERR "unable to get mi device\n");
    CamClassDestroy(gp_deviceClass);
fail_class:
    CamOsPrintf(KERN_ERR "fail create class\n");
    CamOsConditionDeinit(&gp_miTaskInExitingEvent);
    CamOsMutexDestroy(&gp_deviceMtx);
    return err;
}

void core_module_exit(void)
{
    if (g_LoadModparamJson)
    {
        MI_COMMON_MODPARAM_DeInit();
    }
    if (g_LoadConfigJson)
    {
        MI_COMMON_CJSON_DeInitCustomerCjson();
    }
    MI_COMMON_PROCESS_DeInit();
    CamProcRemoveEntry("module_version_file", gp_procMiNode);
    CamProcRemoveEntry("mi_common", gp_procMiRoot);
    CamProcRemoveEntry("mi_modules", NULL);
    CamUnRegisterChrdev(g_s32DeviceMajor, "mi");
    CamClassDestroy(gp_deviceClass);
    CamOsConditionDeinit(&gp_miTaskInExitingEvent);
    CamOsMutexDestroy(&gp_deviceMtx);
}
