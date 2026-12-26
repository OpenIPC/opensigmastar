#include <linux/module.h>
#include <linux/device.h>
#include <linux/fs.h>
#include <linux/list.h>
#include <linux/proc_fs.h>
#include <linux/sched.h>
#include <linux/seq_file.h>
#include <linux/slab.h>
#include <linux/spinlock.h>
#include <linux/string.h>
#include <linux/uaccess.h>
#include <linux/wait.h>

#include "cam_os_wrapper.h"
#include "cam_sysfs.h"
#include "mi_common_datatype.h"
#include "mi_common_internal.h"
#include "mi_device.h"

#define MI_DEVICE_MAX_MINOR 64

static LIST_HEAD(device_list);
static CamOsMutex_t device_mtx;
static struct class *device_class;
static int device_major;
static LIST_HEAD(file_list);
static DEFINE_SPINLOCK(file_lock);
static DECLARE_WAIT_QUEUE_HEAD(file_released);

static struct proc_dir_entry *root;
static struct proc_dir_entry *node;
static struct proc_dir_entry *module_version_file;

static unsigned long device_minors[BITS_TO_LONGS(MI_DEVICE_MAX_MINOR)];

MI_S32 MI_SYS_Is_InsmodModule(const char *name)
{
    MI_DEVICE_Object_t *o;

    BUG_ON(!name);

    CamOsMutexLock(&device_mtx);
    list_for_each_entry(o, &device_list, list)
    {
        if (!memcmp(o->name, name, strlen(name)))
        {
            CamOsMutexUnlock(&device_mtx);
            return 1;
        }
    }
    CamOsMutexUnlock(&device_mtx);
    return 0;
}
EXPORT_SYMBOL(MI_SYS_Is_InsmodModule);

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

    device->this_device = CamDeviceCreate(device_class, NULL, MKDEV(device_major, device->minor), device,
                                          "mi_%s", device->name);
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
EXPORT_SYMBOL(MI_DEVICE_Register);

void MI_DEVICE_Unregister(MI_DEVICE_Object_t *device)
{
    int i = MI_DEVICE_MAX_MINOR - 1 - device->minor;

    if (WARN_ON(list_empty(&device->list)))
        return;

    CamOsMutexLock(&device_mtx);
    list_del(&device->list);
    CamDeviceDestroy(device_class, MKDEV(device_major, device->minor));
    if (i < MI_DEVICE_MAX_MINOR)
        clear_bit(i, device_minors);
    CamOsMutexUnlock(&device_mtx);
}
EXPORT_SYMBOL(MI_DEVICE_Unregister);

static bool MI_DEVICE_NoOwnerExiting(void)
{
    MI_DEVICE_File_t *f;
    bool ret = true;

    spin_lock(&file_lock);
    list_for_each_entry(f, &file_list, list)
    {
        if (f->stClient.pid == current->tgid)
            continue;
        if (f->bExiting || (f->pstOwner && (f->pstOwner->flags & (SIGNAL_GROUP_EXIT | SIGNAL_GROUP_COREDUMP))))
        {
            ret = false;
            break;
        }
    }
    spin_unlock(&file_lock);
    return ret;
}

static int MI_DEVICE_Flush(struct file *filp, fl_owner_t id)
{
    MI_DEVICE_File_t *f = filp->private_data;

    if (f && (current->flags & PF_EXITING) && f->stClient.pid == current->tgid)
    {
        spin_lock(&file_lock);
        f->pstOwner = NULL;
        f->bExiting = file_count(filp) == 1;
        spin_unlock(&file_lock);
    }
    return 0;
}

static bool MI_DEVICE_GetModule(MI_DEVICE_Object_t *o, struct module **ppstModule)
{
    bool ret;

    preempt_disable();
    *ppstModule = __module_address((unsigned long)o);
    ret = try_module_get(*ppstModule);
    preempt_enable();
    return ret;
}

static int MI_DEVICE_Open(struct inode *inode, struct file *filp)
{
    int minor = iminor(inode);
    MI_DEVICE_Object_t *o;
    MI_DEVICE_File_t *f = kzalloc(sizeof(*f), GFP_KERNEL);
    bool found = false;

    if (!f)
        return -ENOMEM;

    CamOsMutexInit(&device_mtx);
    CamOsMutexLock(&device_mtx);
    list_for_each_entry(o, &device_list, list)
    {
        if (o->minor == minor)
        {
            found = MI_DEVICE_GetModule(o, &f->pstModule);
            f->stClient.pstDevice = o;
            f->stClient.pid = current->tgid;
            f->stClient.tid = current->pid;
            filp->private_data = f;
            break;
        }
    }
    CamOsMutexUnlock(&device_mtx);

    if (!found)
    {
        kfree(f);
        return -ENODEV;
    }

    if (!wait_event_timeout(file_released, MI_DEVICE_NoOwnerExiting() || fatal_signal_pending(current), msecs_to_jiffies(10000)))
        printk(KERN_WARNING "mi_%s: opened while another process is still exiting\n", o->name);

    if (fatal_signal_pending(current))
    {
        module_put(f->pstModule);
        kfree(f);
        return -EINTR;
    }

    f->pstOwner = current->signal;
    spin_lock(&file_lock);
    list_add(&f->list, &file_list);
    spin_unlock(&file_lock);

    if (o->connected)
        o->connected(&f->stClient);
    return 0;
}

static int MI_DEVICE_Release(struct inode *inode, struct file *filp)
{
    MI_DEVICE_File_t *f = filp->private_data;

    filp->private_data = NULL;
    if (f->stClient.pstDevice->disconnected)
        f->stClient.pstDevice->disconnected(&f->stClient);

    spin_lock(&file_lock);
    list_del(&f->list);
    spin_unlock(&file_lock);
    wake_up_all(&file_released);
    module_put(f->pstModule);
    kfree(f);
    return 0;
}

static long MI_DEVICE_Ioctl(struct file *filp, unsigned int cmd, unsigned long ptr)
{
    MI_DEVICE_File_t *f = filp->private_data;
    int findex = _IOC_NR(cmd);
    long rval;

    if (_IOC_TYPE(cmd) != 'i' || findex >= f->stClient.pstDevice->table_size)
        return -EIO;
    if (!f->stClient.pstDevice->ioctl_table[findex])
        return -EIO;

    {
        MI_DEVICE_Context_t env;

        memset(&env, 0, sizeof(env));
        env.eFrom = E_MI_COMMON_CALL_FROM_IOCTL;
        env.pstClient = &f->stClient;
        env.u32Cmd = cmd;
        if (ptr)
        {
            struct
            {
                int len;
                unsigned long long ptr;
            } tr;
            void *arg;

            if (copy_from_user(&tr, (void __user *)ptr, sizeof(tr)))
                return -EFAULT;
            if (tr.len > _IOC_SIZE(cmd))
            {
                printk(KERN_ERR "write cmd(0x%08x) overflow!", cmd);
                return -EINVAL;
            }
            if (tr.len > 4096)
                printk(KERN_WARNING "write cmd(0x%08x) Send Big Data size(%d)!", cmd, tr.len);

            if (!(_IOC_DIR(cmd) & (_IOC_WRITE | _IOC_READ)))
            {
                printk(KERN_ERR "send a buffer to cmd(0x%08x) with_IOC_TYPE_NONE!\n", cmd);
                return -EINVAL;
            }
            if ((_IOC_DIR(cmd) & _IOC_WRITE) && !tr.len)
            {
                printk(KERN_ERR "write cmd(0x%08x) send null data!", cmd);
                return -EINVAL;
            }
            arg = kzalloc(_IOC_SIZE(cmd), GFP_KERNEL);
            if (!arg)
                return -ENOMEM;
            if ((_IOC_DIR(cmd) & _IOC_WRITE) && copy_from_user(arg, (void __user *)(unsigned long)tr.ptr, tr.len))
            {
                kfree(arg);
                return -EFAULT;
            }

            env.strModuleName = "common";
            rval = f->stClient.pstDevice->ioctl_table[findex](&env, arg);
            if (_IOC_DIR(cmd) & _IOC_READ)
                copy_to_user((void __user *)(unsigned long)tr.ptr, arg, tr.len);
            kfree(arg);
        }
        else
        {
            env.strModuleName = "common";
            rval = f->stClient.pstDevice->ioctl_table[findex](&env, NULL);
        }
        if (env.pstMutex)
            CamOsMutexUnlock(env.pstMutex);
    }
    return rval;
}

static const struct file_operations fops = {
    .owner = THIS_MODULE,
    .llseek = noop_llseek,
    .unlocked_ioctl = MI_DEVICE_Ioctl,
    .open = MI_DEVICE_Open,
    .flush = MI_DEVICE_Flush,
    .release = MI_DEVICE_Release,
};

static ssize_t number_write(struct file *filp, const char __user *buf, size_t size, loff_t *off)
{
    unsigned int n;

    if (kstrtouint_from_user(buf, size, 0, &n))
        return -EINVAL;
    {
        MI_DBG_LEVEL_e *level = PDE_DATA(filp->f_inode);

        *level = n;
    }
    return size;
}

static int number_show(struct seq_file *m, void *v)
{
    seq_printf(m, "%d\n", *(MI_DBG_LEVEL_e *)m->private);
    return 0;
}

static int number_open(struct inode *inode, struct file *filp)
{
    return single_open(filp, number_show, PDE_DATA(inode));
}

const struct file_operations mi_device_number_ops = {
    .owner = THIS_MODULE,
    .open = number_open,
    .read = seq_read,
    .write = number_write,
    .llseek = seq_lseek,
    .release = single_release,
};
EXPORT_SYMBOL(mi_device_number_ops);

static ssize_t debug_file_write(struct file *filp, const char __user *buf, size_t size, loff_t *off)
{
    int len = size >= 256 ? 256 : size;
    char *pstr = PDE_DATA(filp->f_inode);

    if (copy_from_user(pstr, buf, size))
        return -EFAULT;
    pstr[len - 1] = '\0';
    return size;
}

static int debug_file_show(struct seq_file *m, void *v)
{
    seq_printf(m, "%s\n", (char *)m->private);
    return 0;
}

static int debug_file_open(struct inode *inode, struct file *filp)
{
    return single_open(filp, debug_file_show, PDE_DATA(inode));
}

const struct file_operations mi_device_debug_file_ops = {
    .owner = THIS_MODULE,
    .open = debug_file_open,
    .read = seq_read,
    .write = debug_file_write,
    .llseek = seq_lseek,
    .release = single_release,
};
EXPORT_SYMBOL(mi_device_debug_file_ops);

static ssize_t debug_func_write(struct file *filp, const char __user *buf, size_t size, loff_t *off)
{
    int len = size >= 256 ? 256 : size;
    char *pstr = PDE_DATA(filp->f_inode);

    if (copy_from_user(pstr, buf, size))
        return -EFAULT;
    pstr[len - 1] = '\0';
    return size;
}

static int debug_func_show(struct seq_file *m, void *v)
{
    seq_printf(m, "%s\n", (char *)m->private);
    return 0;
}

static int debug_func_open(struct inode *inode, struct file *filp)
{
    return single_open(filp, debug_func_show, PDE_DATA(inode));
}

const struct file_operations mi_device_debug_func_ops = {
    .owner = THIS_MODULE,
    .open = debug_func_open,
    .read = seq_read,
    .write = debug_func_write,
    .llseek = seq_lseek,
    .release = single_release,
};
EXPORT_SYMBOL(mi_device_debug_func_ops);

static ssize_t version_write(struct file *filp, const char __user *buf, size_t size, loff_t *off)
{
    return size;
}

static int version_show(struct seq_file *m, void *v)
{
    seq_printf(m, "%s\n", (char *)m->private);
    return 0;
}

static int version_open(struct inode *inode, struct file *filp)
{
    return single_open(filp, version_show, PDE_DATA(inode));
}

const struct file_operations mi_device_version_ops = {
    .owner = THIS_MODULE,
    .open = version_open,
    .read = seq_read,
    .write = version_write,
    .llseek = seq_lseek,
    .release = single_release,
};
EXPORT_SYMBOL(mi_device_version_ops);

struct proc_dir_entry *MI_DEVICE_GetProcModuleDir(void)
{
    return root;
}
EXPORT_SYMBOL(MI_DEVICE_GetProcModuleDir);

void MI_DEVICE_NotifyMiSysExit(void)
{
}
EXPORT_SYMBOL(MI_DEVICE_NotifyMiSysExit);

static int core_module_resume(struct device *dev)
{
    MI_DEVICE_Object_t *o;
    char name[32];

    CamOsMutexLock(&device_mtx);
    list_for_each_entry(o, &device_list, list)
    {
        snprintf(name, sizeof(name), "mi_%s", o->name);
        if (!memcmp(name, dev_name(dev), strlen(dev_name(dev))) && o->resume)
            o->resume();
    }
    CamOsMutexUnlock(&device_mtx);
    return 0;
}

static int core_module_suspend(struct device *dev, pm_message_t state)
{
    MI_DEVICE_Object_t *o;
    char name[32];

    CamOsMutexLock(&device_mtx);
    list_for_each_entry(o, &device_list, list)
    {
        snprintf(name, sizeof(name), "mi_%s", o->name);
        if (!memcmp(name, dev_name(dev), strlen(dev_name(dev))) && o->suspend)
            o->suspend();
    }
    CamOsMutexUnlock(&device_mtx);
    return 0;
}

static int __init core_module_init(void)
{
    int err;

    device_class = CamClassCreate(THIS_MODULE, "mi");
    if (IS_ERR(device_class))
    {
        err = PTR_ERR(device_class);
        goto fail_class;
    }
    device_class->resume = core_module_resume;
    device_class->suspend = core_module_suspend;

    device_major = register_chrdev(0, "mi", &fops);
    err = -EIO;
    if (device_major <= 0)
        goto fail_chrdev;

    root = proc_mkdir("mi_modules", NULL);
    if (!root)
        goto fail_proc;

    node = proc_mkdir("mi_common", root);
    if (!node)
        goto fail_proc;

    module_version_file = proc_create_data("module_version_file", 0640, node, &mi_device_version_ops,
                                           "Sigmastar Module mi_common version: project_commit.4314ad5 sdk_commit.0912413 build_time.20211116181440");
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

static void __exit core_module_exit(void)
{
    proc_remove(module_version_file);
    proc_remove(node);
    proc_remove(root);
    unregister_chrdev(device_major, "mi");
    CamClassDestroy(device_class);
}

module_init(core_module_init);
module_exit(core_module_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("colin.hu <colin.hu@sigmastar.com.cn>");
