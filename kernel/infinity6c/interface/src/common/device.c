#include <linux/cdev.h>
#include <linux/device.h>
#include <linux/fs.h>
#include <linux/kernel.h>
#include <linux/list.h>
#include <linux/module.h>
#include <linux/pm.h>
#include <linux/sched.h>
#include <linux/slab.h>
#include <linux/string.h>
#include <linux/uaccess.h>

#include "mi_common_datatype.h"
#include "cam_os_wrapper.h"
#include "cam_os_condition.h"
#include "cam_proc_wrapper.h"
#include "cam_sysfs.h"
#include "../../include/internal/kernel/mi_common_internal.h"
#include "../../include/internal/kernel/mi_device.h"

#define MI_DEVICE_MAX_MINOR 64

#define MI_DEVICE_EXIT_TIMEOUT_MS 2000

#define MI_DEVICE_MIN_ARG_SIZE 1024

MI_S32 MI_COMMON_ProcessInit(void);
MI_S32 MI_COMMON_ProcessDeInit(void);

static CamProcEntry_t *root;
static CamProcEntry_t *node;
static CamProcEntry_t *module_version_file;

CamProcEntry_t *MI_DEVICE_GetProcModuleDir(void)
{
    return root;
}

CamProcEntry_t *MI_DEVICE_GetProcCommonModuleDir(void)
{
    return node;
}

void number_write(char *pBuf, int nLen, void *pData)
{
    int             n     = 0;
    MI_DBG_LEVEL_e *level = (MI_DBG_LEVEL_e *)pData;

    n      = simple_strtol(pBuf, NULL, 10);
    *level = n;
}

void number_show(CamProcSeqFile_t *m, void *pData)
{
    CamProcSeqPrintf(m, "%d\n", *(MI_DBG_LEVEL_e *)pData);
}

void debug_write(char *pBuf, int nLen, void *pData)
{
    int   len  = nLen >= 255 ? 255 : nLen;
    char *pstr = (char *)pData;

    memcpy(pstr, pBuf, len);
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

static LIST_HEAD(device_list);
static CamOsMutex_t  device_mtx;
static struct class *device_class;
static int           device_major;

static MI_BOOL   g_bTaskInExiting;
CamOsCondition_t g_miTaskInExitingEvent;

static unsigned long device_minors[BITS_TO_LONGS(MI_DEVICE_MAX_MINOR)];

struct class *MI_DEVICE_GetClass(void)
{
    return device_class;
}

inline void MI_DEVICE_RegisterToAdaptor(void)
{
}

inline void MI_DEVICE_UnregisterToAdaptor(void)
{
}

inline MI_S32 MI_DEVICE_RemoteWrapper(unsigned short socid, MI_ModuleId_e module_id, int cmd, void *arg, int len)
{
    return -EINVAL;
}

int MI_DEVICE_Register(MI_DEVICE_Object_t *device)
{
    int err;
    int i;

    CamOsMutexLock(&device_mtx);
    i = find_first_zero_bit(device_minors, MI_DEVICE_MAX_MINOR);
    if (i >= MI_DEVICE_MAX_MINOR)
    {
        err = -EBUSY;
        goto out;
    }

    device->minor = MI_DEVICE_MAX_MINOR - 1 - i;
    set_bit(i, device_minors);

    device->this_device =
        CamDeviceCreate(device_class, NULL, MKDEV(device_major, device->minor), device, "mi_%s", device->name);
    if (IS_ERR(device->this_device))
    {
        err = PTR_ERR(device->this_device);
        goto out;
    }

    list_add(&device->list, &device_list);
    err = 0;
out:
    CamOsMutexUnlock(&device_mtx);
    return err;
}

void MI_DEVICE_Unregister(MI_DEVICE_Object_t *device)
{
    int i = MI_DEVICE_MAX_MINOR - 1 - device->minor;

    if (WARN_ON(list_empty(&device->list)))
    {
        return;
    }

    CamOsMutexLock(&device_mtx);
    list_del(&device->list);
    CamDeviceDestroy(device_class, MKDEV(device_major, device->minor));
    if (i < MI_DEVICE_MAX_MINOR && i >= 0)
    {
        clear_bit(i, device_minors);
    }
    CamOsMutexUnlock(&device_mtx);
}

static inline void MI_DEVICE_SetTaskExiting(void)
{
    if (!g_bTaskInExiting && (current->flags & PF_EXITING))
    {
        g_bTaskInExiting = true;
    }
}

static inline void MI_DEVICE_SetTaskExitDone(MI_DEVICE_Object_t *device)
{
    if (!memcmp(device->name, "sys", 3) && g_bTaskInExiting == true && (current->flags & PF_EXITING))
    {
        g_bTaskInExiting = false;
        CamOsConditionWakeUpAll(&g_miTaskInExitingEvent);
    }
}

static int MI_DEVICE_Open(struct inode *inode, struct file *filp)
{
    int                 minor = iminor(inode);
    MI_DEVICE_Object_t *o;
    MI_DEVICE_File_t *  f;

    if ((filp->f_flags & O_ACCMODE) != O_RDWR)
    {
        return -EACCES;
    }

    f = kzalloc(sizeof(*f), GFP_KERNEL);
    if (!f)
    {
        return -ENOMEM;
    }

    CamOsMutexLock(&device_mtx);
    list_for_each_entry(o, &device_list, list)
    {
        if (o->minor == minor)
        {
            f->stClient.pstDevice = o;
            f->stClient.tid       = current->pid;
            f->stClient.pid       = current->tgid;
            filp->private_data    = f;
            break;
        }
    }
    CamOsMutexUnlock(&device_mtx);

    if (!f->stClient.pstDevice)
    {
        kfree(f);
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

static int MI_DEVICE_Release(struct inode *inode, struct file *filp)
{
    MI_DEVICE_Object_t *o;
    MI_DEVICE_File_t *  f = filp->private_data;

    filp->private_data = NULL;
    if (!f)
    {
        return 0;
    }

    o = f->stClient.pstDevice;
    CamOsRwsemDownWrite(o->pstRwsem);
    MI_DEVICE_SetTaskExiting();
    if (f->stClient.pstDevice->disconnected)
    {
        f->stClient.pstDevice->disconnected(&f->stClient);
    }
    MI_DEVICE_SetTaskExitDone(f->stClient.pstDevice);
    kfree(f);
    CamOsRwsemUpWrite(o->pstRwsem);
    return 0;
}

static long MI_DEVICE_Ioctl(struct file *filp, unsigned int cmd, unsigned long ptr)
{
    MI_DEVICE_File_t *f      = filp->private_data;
    int               findex = _IOC_NR(cmd);
    long              rval;

    if (_IOC_TYPE(cmd) != 'i' || findex >= f->stClient.pstDevice->table_size
        || !f->stClient.pstDevice->ioctl_table[findex])
    {
        return -EIO;
    }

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
            unsigned long left __maybe_unused;

            left = copy_from_user(&tr, (void __user *)ptr, sizeof(tr));
            if (left)
            {
                return -EFAULT;
            }
            if (tr.len > _IOC_SIZE(cmd))
            {
                printk(KERN_ERR "write cmd(0x%08x) overflow!", cmd);
                return -EINVAL;
            }
            if (tr.len > 4096)
            {
                printk(KERN_WARNING "write cmd(0x%08x) Send Big Data size(%d)!", cmd, tr.len);
            }

            if (_IOC_DIR(cmd) & _IOC_WRITE)
            {
                if (!tr.len)
                {
                    printk(KERN_ERR "write cmd(0x%08x) send null data!", cmd);
                    return -EINVAL;
                }
                arg = kzalloc(max(tr.len, MI_DEVICE_MIN_ARG_SIZE), GFP_KERNEL);
                if (arg && copy_from_user(arg, (void __user *)(unsigned long)tr.ptr, tr.len))
                {
                    kfree(arg);
                    return -EFAULT;
                }
            }
            else if (_IOC_DIR(cmd) & _IOC_READ)
            {
                arg = kzalloc(max(tr.len, MI_DEVICE_MIN_ARG_SIZE), GFP_KERNEL);
            }
            else
            {
                printk(KERN_ERR "send a buffer to cmd(0x%08x) with_IOC_TYPE_NONE!\n", cmd);
                return -EINVAL;
            }
            if (!arg)
            {
                return -ENOMEM;
            }

            if (tr.socid == 0)
            {
                env.strModuleName = "common";
                env.pstClient     = &f->stClient;
                rval              = f->stClient.pstDevice->ioctl_table[findex](&env, arg);
            }
            else
            {
                rval = MI_DEVICE_RemoteWrapper(tr.socid, f->stClient.pstDevice->module_id, cmd, arg, tr.len);
                env.pstRwsem = NULL;
            }

            if (_IOC_DIR(cmd) & _IOC_READ)
            {
                left = copy_to_user((void __user *)(unsigned long)tr.ptr, arg, tr.len);
            }
            kfree(arg);
        }
        else
        {
            void *arg;

            if (_IOC_SIZE(cmd))
            {
                return -EINVAL;
            }
            arg = kzalloc(MI_DEVICE_MIN_ARG_SIZE, GFP_KERNEL);
            if (!arg)
            {
                return -ENOMEM;
            }
            env.strModuleName = "common";
            env.pstClient     = &f->stClient;
            rval              = f->stClient.pstDevice->ioctl_table[findex](&env, arg);
            kfree(arg);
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
    }
    return rval;
}

static const struct file_operations fops = {
    .owner          = THIS_MODULE,
    .llseek         = noop_llseek,
    .unlocked_ioctl = MI_DEVICE_Ioctl,
    .open           = MI_DEVICE_Open,
    .release        = MI_DEVICE_Release,
};

void MI_DEVICE_NotifyMiSysExit(void)
{
}

static int core_module_resume(struct device *dev)
{
    MI_DEVICE_Object_t *o;
    char                name[32];

    CamOsMutexLock(&device_mtx);
    list_for_each_entry(o, &device_list, list)
    {
        snprintf(name, sizeof(name), "mi_%s", o->name);
        if (!memcmp(name, dev_name(dev), strlen(dev_name(dev))))
        {
            CamOsRwsemDownWrite(o->pstRwsem);
            if (!memcmp(name, dev_name(dev), strlen(dev_name(dev))) && o->resume)
            {
                o->resume();
            }
            CamOsRwsemUpWrite(o->pstRwsem);
            break;
        }
    }
    CamOsMutexUnlock(&device_mtx);
    return 0;
}

static int core_module_suspend(struct device *dev)
{
    MI_DEVICE_Object_t *o;
    char                name[32];

    CamOsMutexLock(&device_mtx);
    list_for_each_entry(o, &device_list, list)
    {
        snprintf(name, sizeof(name), "mi_%s", o->name);
        if (!memcmp(name, dev_name(dev), strlen(dev_name(dev))))
        {
            CamOsRwsemDownWrite(o->pstRwsem);
            if (!memcmp(name, dev_name(dev), strlen(dev_name(dev))) && o->suspend)
            {
                o->suspend();
            }
            CamOsRwsemUpWrite(o->pstRwsem);
            break;
        }
    }
    CamOsMutexUnlock(&device_mtx);
    return 0;
}

static const struct dev_pm_ops core_dev_pm_ops = {
    .suspend = core_module_suspend,
    .resume  = core_module_resume,
};

int __init core_module_init(void)
{
    int err;

    CamOsMutexInit(&device_mtx);
    CamOsConditionInit(&g_miTaskInExitingEvent);

    device_class = CamClassCreate(NULL, "mi");
    if (IS_ERR(device_class))
    {
        err = PTR_ERR(device_class);
        goto fail_class;
    }
    device_class->pm = &core_dev_pm_ops;

    device_major = register_chrdev(0, "mi", &fops);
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
                                        "Sigmastar Module version: project_commit.699b9f2 sdk_commit.7d2dfd4 "
                                        "mhal_commit.f76c372 build_time.20240618152505");
    MI_COMMON_ProcessInit();
    return 0;

fail_proc:
    printk(KERN_ERR "failed create /proc/mi_modules\n");
    unregister_chrdev(device_major, "mi");
fail_chrdev:
    printk(KERN_ERR "unable to get mi device\n");
    CamClassDestroy(device_class);
fail_class:
    printk(KERN_ERR "fail create class\n");
    return err;
}

void __exit core_module_exit(void)
{
    MI_COMMON_ProcessDeInit();
    CamProcRemoveEntry("module_version_file", node);
    CamProcRemoveEntry("mi_common", root);
    CamProcRemoveEntry("mi_modules", NULL);
    unregister_chrdev(device_major, "mi");
    CamClassDestroy(device_class);
}
