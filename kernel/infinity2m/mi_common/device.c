#include <linux/module.h>
#include <linux/cdev.h>
#include <linux/fs.h>
#include <linux/list.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/slab.h>
#include <linux/string.h>
#include <linux/uaccess.h>

#include "mi_common_datatype.h"
#include "mi_common_internal.h"
#include "mi_device.h"

#define MI_DEVICE_MAX_MINOR 64
#define MI_DEVICE_MIN_ARG_SIZE 4096

static LIST_HEAD(device_list);
static DEFINE_MUTEX(device_mtx);

static struct proc_dir_entry *root;

static dev_t devno;
static struct cdev m_cdev;

static unsigned long device_minors[BITS_TO_LONGS(MI_DEVICE_MAX_MINOR)];

/* the open files of a device: the first sets the module up, the last takes it down */
static struct
{
    struct mutex lock;
    int users;
    bool every_client;
} device_state[MI_DEVICE_MAX_MINOR];

MI_S32 MI_SYS_Is_InsmodModule(const char *name)
{
    MI_DEVICE_Object_t *o;

    BUG_ON(!name);

    mutex_lock(&device_mtx);
    list_for_each_entry(o, &device_list, list)
    {
        if (!memcmp(o->name, name, strlen(name)))
        {
            mutex_unlock(&device_mtx);
            return 1;
        }
    }
    mutex_unlock(&device_mtx);
    return 0;
}
EXPORT_SYMBOL(MI_SYS_Is_InsmodModule);

int MI_DEVICE_Register(MI_DEVICE_Object_t *device)
{
    int err;
    int i;

    mutex_lock(&device_mtx);
    i = find_first_zero_bit(device_minors, MI_DEVICE_MAX_MINOR);
    if (i >= MI_DEVICE_MAX_MINOR)
    {
        err = -EBUSY;
        goto out;
    }

    device_state[i].users = 0;
    device_state[i].every_client = device->minor == MI_DEVICE_EVERY_CLIENT;
    device->minor = i;
    set_bit(i, device_minors);
    list_add(&device->list, &device_list);
    err = 0;
out:
    mutex_unlock(&device_mtx);
    return err;
}
EXPORT_SYMBOL(MI_DEVICE_Register);

void MI_DEVICE_Unregister(MI_DEVICE_Object_t *device)
{
    int i = device->minor;

    if (WARN_ON(list_empty(&device->list)))
        return;

    mutex_lock(&device_mtx);
    list_del(&device->list);
    if (i < MI_DEVICE_MAX_MINOR && i >= 0)
        clear_bit(i, device_minors);
    mutex_unlock(&device_mtx);
}
EXPORT_SYMBOL(MI_DEVICE_Unregister);

/* The module that holds the device object. The object has no field for it. */
static struct module *MI_DEVICE_GetOwner(MI_DEVICE_Object_t *device)
{
    struct module *owner;

    preempt_disable();
    owner = __module_address((unsigned long)device);
    preempt_enable();
    return owner;
}

static int MI_DEVICE_Open(struct inode *inode, struct file *filp)
{
    int minor = iminor(inode);
    MI_DEVICE_Object_t *o;
    MI_DEVICE_File_t *f = kzalloc(sizeof(*f), GFP_KERNEL);

    if (!f)
        return -ENOMEM;

    mutex_lock(&device_mtx);
    list_for_each_entry(o, &device_list, list)
    {
        if (o->minor == minor)
        {
            /* the module stays as long as the file is open */
            if (!try_module_get(MI_DEVICE_GetOwner(o)))
                break;
            f->stClient.pstDevice = o;
            f->stClient.tid = current->pid;
            f->stClient.pid = current->tgid;
            filp->private_data = f;
            break;
        }
    }
    mutex_unlock(&device_mtx);

    if (!f->stClient.pstDevice)
    {
        kfree(f);
        return -ENODEV;
    }

    if (device_state[minor].every_client)
    {
        if (o->connected)
            o->connected(&f->stClient);
        return 0;
    }

    mutex_lock(&device_state[minor].lock);
    if (!device_state[minor].users++ && o->connected)
        o->connected(&f->stClient);
    mutex_unlock(&device_state[minor].lock);
    return 0;
}

static int MI_DEVICE_Release(struct inode *inode, struct file *filp)
{
    int minor = iminor(inode);
    MI_DEVICE_File_t *f = filp->private_data;
    MI_DEVICE_Object_t *o = f->stClient.pstDevice;

    filp->private_data = NULL;
    if (device_state[minor].every_client)
    {
        if (o->disconnected)
            o->disconnected(&f->stClient);
    }
    else
    {
        mutex_lock(&device_state[minor].lock);
        if (!--device_state[minor].users && o->disconnected)
            o->disconnected(&f->stClient);
        mutex_unlock(&device_state[minor].lock);
    }
    module_put(MI_DEVICE_GetOwner(o));
    kfree(f);
    return 0;
}

static long MI_DEVICE_Ioctl(struct file *filp, unsigned int cmd, unsigned long ptr)
{
    MI_DEVICE_File_t *f = filp->private_data;
    int findex = _IOC_NR(cmd);
    long rval;

    if (_IOC_TYPE(cmd) != 'i' || findex >= f->stClient.pstDevice->table_size
        || !f->stClient.pstDevice->ioctl_table[findex])
        return -EIO;

    {
        MI_DEVICE_Context_t env = {
            .eFrom = E_MI_COMMON_CALL_FROM_IOCTL,
            .u32Cmd = cmd,
        };
        void *arg;

        if (ptr)
        {
            struct
            {
                int len;
                unsigned long long ptr;
            } tr;

            if (copy_from_user(&tr, (void __user *)ptr, sizeof(tr)))
                return -EFAULT;
            if (tr.len > _IOC_SIZE(cmd))
            {
                printk(KERN_ERR "write cmd(0x%08x) overflow!", cmd);
                return -EINVAL;
            }
            if (tr.len > 4096)
                printk(KERN_WARNING "write cmd(0x%08x) Send Big Data size(%d)!", cmd, tr.len);

            if (_IOC_DIR(cmd) & _IOC_WRITE)
            {
                if (!tr.len)
                {
                    printk(KERN_ERR "write cmd(0x%08x) send null data!", cmd);
                    return -EINVAL;
                }
            }
            else if (!(_IOC_DIR(cmd) & _IOC_READ))
            {
                printk(KERN_ERR "send a buffer to cmd(0x%08x) with_IOC_TYPE_NONE!\n", cmd);
                return -EINVAL;
            }
            /* the length is the caller's word, the command may use more */
            arg = kzalloc(max_t(size_t, _IOC_SIZE(cmd), MI_DEVICE_MIN_ARG_SIZE), GFP_KERNEL);
            if (!arg)
                return -ENOMEM;
            if ((_IOC_DIR(cmd) & _IOC_WRITE)
                && copy_from_user(arg, (void __user *)(unsigned long)tr.ptr, tr.len))
            {
                kfree(arg);
                return -EFAULT;
            }
            env.pstClient = &f->stClient;
            env.strModuleName = "common";
            rval = f->stClient.pstDevice->ioctl_table[findex](&env, arg);
            if ((_IOC_DIR(cmd) & _IOC_READ)
                && copy_to_user((void __user *)(unsigned long)tr.ptr, arg, tr.len))
                rval = -EFAULT;
            kfree(arg);
        }
        else
        {
            if (_IOC_DIR(cmd) != _IOC_NONE)
            {
                printk(KERN_ERR "cmd(0x%08x) without its argument!\n", cmd);
                return -EINVAL;
            }
            env.pstClient = &f->stClient;
            env.strModuleName = "common";
            /* the number may still be that of a command that expects an argument */
            arg = kzalloc(MI_DEVICE_MIN_ARG_SIZE, GFP_KERNEL);
            if (!arg)
                return -ENOMEM;
            rval = f->stClient.pstDevice->ioctl_table[findex](&env, arg);
            kfree(arg);
        }
        if (env.pstMutex)
            mutex_unlock(env.pstMutex);
    }
    return rval;
}

static const struct file_operations fops = {
    .owner = THIS_MODULE,
    .llseek = noop_llseek,
    .unlocked_ioctl = MI_DEVICE_Ioctl,
    .open = MI_DEVICE_Open,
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

/* the last character is the line end, it goes */
static ssize_t debug_str_write(char *pstr, const char __user *buf, size_t size)
{
    size_t len = min_t(size_t, size, 256);

    if (!len)
        return 0;
    if (copy_from_user(pstr, buf, len))
        return -EFAULT;
    pstr[len - 1] = '\0';
    return size;
}

static ssize_t debug_file_write(struct file *filp, const char __user *buf, size_t size, loff_t *off)
{
    return debug_str_write(PDE_DATA(filp->f_inode), buf, size);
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
    return debug_str_write(PDE_DATA(filp->f_inode), buf, size);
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

static int __init core_module_init(void)
{
    int err;
    int i;

    for (i = 0; i < MI_DEVICE_MAX_MINOR; i++)
        mutex_init(&device_state[i].lock);

    err = alloc_chrdev_region(&devno, 0, MI_DEVICE_MAX_MINOR, "mi");
    if (err < 0)
        goto fail;

    cdev_init(&m_cdev, &fops);
    err = cdev_add(&m_cdev, devno, MI_DEVICE_MAX_MINOR);
    if (err < 0)
        goto fail_cdev;

    root = proc_mkdir("mi_modules", NULL);
    if (!root)
    {
        err = -ENOMEM;
        goto fail_proc;
    }
    return 0;

fail_proc:
    printk(KERN_ERR "failed create /proc/mi_modules\n");
    cdev_del(&m_cdev);
fail_cdev:
    unregister_chrdev_region(devno, MI_DEVICE_MAX_MINOR);
fail:
    printk(KERN_ERR "unable to get mi device\n");
    return err;
}

static void __exit core_module_exit(void)
{
    proc_remove(root);
    cdev_del(&m_cdev);
    unregister_chrdev_region(devno, MI_DEVICE_MAX_MINOR);
}

module_init(core_module_init);
module_exit(core_module_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("colin.hu <colin.hu@sigmastar.com.cn>");
