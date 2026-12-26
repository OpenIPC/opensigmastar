// SPDX-License-Identifier: GPL-2.0
/*
 * mi_common.ko for SigmaStar infinity6 (SSC323, SSC325), rebuilt from SigmaStar's
 * 4.9.84 module. Builds against OpenIPC's sigmastar-infinity6 kernel with
 * infinity6-ssc009a.config.
 *
 * "Stock" in the comments means SigmaStar's binary. "Vendor bug" comments mark
 * its faults; docs/infinity6-vendor-bugs.md lists them.
 *
 * Struct and field names are inferred from use. Unused members are unknown.
 */
#include <linux/atomic.h>
#include <linux/bitmap.h>
#include <linux/bug.h>
#include <linux/completion.h>
#include <linux/device.h>
#include <linux/err.h>
#include <linux/fs.h>
#include <linux/ioctl.h>
#include <linux/kernel.h>
#include <linux/kthread.h>
#include <linux/list.h>
#include <linux/math64.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/proc_fs.h>
#include <linux/sched.h>
#include <linux/semaphore.h>
#include <linux/seq_file.h>
#include <linux/slab.h>
#include <linux/string.h>
#include <linux/uaccess.h>
#include <linux/delay.h>

#include "mi_common.h"

#define MI_MINORS		64
#define MI_CHRDEV_MINORS	256
#define MI_IOC_TYPE		'i'
#define MI_BIG_DATA		0x1000

#define MI_ERR_NO_MEMORY	0xa010200d
#define MI_ERR_TIMEOUT		0xa0102019
#define MI_ERR_THREAD		0xa010201f

struct mi_thread {
	struct task_struct *task;
	void (*fn)(void *arg);
	void *arg;
};

struct mi_thread_attr {
	u16 priority;
	u16 stack_size;
};

static struct {
	struct proc_dir_entry *proc_root;	/* 0x00 */
	DECLARE_BITMAP(minors, MI_MINORS);	/* 0x04 */
	struct class *class;			/* 0x0c */
	int major;				/* 0x10 */
	struct lock_class_key class_key;	/* 0x14 */
} mi_state;

static DEFINE_MUTEX(mi_dev_lock);
static LIST_HEAD(mi_devices);

/* Character device */

long MI_DEVICE_Ioctl(struct file *filp, unsigned int cmd, unsigned long arg)
{
	struct mi_file *priv = filp->private_data;
	struct mi_device *mdev;
	void __user *data;
	unsigned int nr;
	void *ctx[4];
	u32 hdr[4];
	void *buf;
	int ret;

	if (_IOC_TYPE(cmd) != MI_IOC_TYPE)
		return -EIO;
	nr = _IOC_NR(cmd);
	mdev = priv->mdev;
	if ((int)nr >= mdev->nr_ioctls)
		return -EIO;

	/*
	 * ctx[2] may be left pointing at a mutex by the handler, to be unlocked
	 * here. The meaning of ctx[0] and ctx[1] is not known.
	 */
	memset(ctx, 0, sizeof(ctx));
	ctx[1] = (void *)1;

	/*
	 * Vendor bug, fixed: without an argument the handler got a NULL payload,
	 * which nearly all of them dereference. MI_RGN_DeInit() is the one library
	 * call that does this. Commands that carry data are refused, and the
	 * others get a zeroed payload, as only the number part of cmd is checked
	 * against the module's table.
	 */
	if (!arg) {
		if (_IOC_DIR(cmd) != _IOC_NONE || _IOC_SIZE(cmd))
			return -EINVAL;
		buf = kzalloc(512, GFP_KERNEL);
		if (!buf)
			return -ENOMEM;
		ctx[0] = "common";
		ctx[3] = priv;
		ret = mdev->ioctls[nr](ctx, buf);
		kfree(buf);
		goto unlock;
	}

	/*
	 * Vendor bug, fixed: a failed header copy was ignored and the partly
	 * zeroed header used.
	 */
	if (copy_from_user(hdr, (void __user *)arg, sizeof(hdr)))
		return -EFAULT;

	if (hdr[0] > _IOC_SIZE(cmd)) {
		printk(KERN_ERR "write cmd(0x%08x) overflow!", cmd);
		return -EINVAL;
	}
	if ((int)hdr[0] > MI_BIG_DATA)
		printk(KERN_WARNING "write cmd(0x%08x) Send Big Data size(%d)!",
		       cmd, hdr[0]);

	data = (void __user *)hdr[2];
	if (cmd & IOC_IN) {
		if (!hdr[0]) {
			printk(KERN_ERR "write cmd(0x%08x) send null data!", cmd);
			return -EINVAL;
		}
		/*
		 * Vendor bugs, fixed: the ERR_PTR from memdup_user() was not
		 * checked, and a length shorter than what the handler uses let it
		 * run past the buffer. The caller chooses both the length and the
		 * size in cmd, so neither can be trusted. The largest payload any
		 * module takes is 440 bytes (MI_AI_SetVqeAttr); give every handler
		 * at least 512.
		 */
		buf = kzalloc(max_t(size_t, hdr[0], 512), GFP_KERNEL);
		if (buf && copy_from_user(buf, data, hdr[0])) {
			kfree(buf);
			return -EFAULT;
		}
	} else if (cmd & IOC_OUT) {
		/*
		 * Vendor bugs, fixed: the buffer was not zeroed, so what the
		 * handler did not fill leaked kernel heap to userspace, and it
		 * had the caller's length, zero included (see above).
		 */
		buf = kzalloc(max_t(size_t, hdr[0], 512), GFP_KERNEL);
	} else {
		printk(KERN_ERR "send a buffer to cmd(0x%08x) with_IOC_TYPE_NONE!\n",
		       cmd);
		return -EINVAL;
	}
	if (!buf)
		return -ENOMEM;

	ctx[0] = "common";
	ctx[3] = priv;
	ret = mdev->ioctls[nr](ctx, buf);

	/* Vendor bug, fixed: a failed copy to userspace was ignored. */
	if ((cmd & IOC_OUT) && copy_to_user(data, buf, hdr[0]) && !ret)
		ret = -EFAULT;
	kfree(buf);

unlock:
	if (ctx[2])
		mutex_unlock(ctx[2]);
	return ret;
}

int MI_DEVICE_Open(struct inode *inode, struct file *filp)
{
	unsigned int minor = iminor(inode);
	struct mi_device *mdev;
	struct mi_file *priv;

	priv = kzalloc(sizeof(*priv), GFP_KERNEL);
	if (!priv)
		return -ENOMEM;

	mutex_lock(&mi_dev_lock);
	list_for_each_entry(mdev, &mi_devices, node) {
		if (mdev->minor == minor) {
			priv->mdev = mdev;
			priv->pid = current->pid;
			filp->private_data = priv;
			priv->tgid = current->tgid;
			break;
		}
	}
	mutex_unlock(&mi_dev_lock);

	/*
	 * Vendor bug, fixed: with no match, mdev is derived from the list head,
	 * the word read below is not a callback, priv leaked and open returned 0.
	 */
	if (!priv->mdev) {
		kfree(priv);
		return -ENODEV;
	}
	if (mdev->open)
		mdev->open(priv);
	return 0;
}

int MI_DEVICE_Release(struct inode *inode, struct file *filp)
{
	struct mi_file *priv = filp->private_data;

	filp->private_data = NULL;
	if (priv->mdev->release)
		priv->mdev->release(priv);
	kfree(priv);
	return 0;
}

static const struct file_operations mi_fops = {
	.owner = THIS_MODULE,
	.llseek = noop_llseek,
	.unlocked_ioctl = MI_DEVICE_Ioctl,
	.open = MI_DEVICE_Open,
	.release = MI_DEVICE_Release,
};

/* Module registration */

u32 MI_DEVICE_GetProcModuleDir(void)
{
	return (u32)mi_state.proc_root;
}
EXPORT_SYMBOL(MI_DEVICE_GetProcModuleDir);

int MI_DEVICE_Register(struct mi_device *mdev)
{
	struct device *dev;
	int ret = 0;
	int idx;

	mutex_lock(&mi_dev_lock);

	idx = find_first_zero_bit(mi_state.minors, MI_MINORS);
	if (idx >= MI_MINORS) {
		ret = -EBUSY;
		goto out;
	}

	/* Minors are handed out from 63 downwards. */
	mdev->minor = MI_MINORS - 1 - idx;
	set_bit(idx, mi_state.minors);

	dev = device_create(mi_state.class, NULL,
			    MKDEV(mi_state.major, mdev->minor), mdev,
			    "mi_%s", mdev->name);
	mdev->dev = dev;
	if (IS_ERR(dev)) {
		/*
		 * Vendor bug, fixed: the minor stayed allocated and the ERR_PTR
		 * was left in the caller's structure.
		 */
		mdev->dev = NULL;
		clear_bit(idx, mi_state.minors);
		ret = PTR_ERR(dev);
		goto out;
	}

	list_add(&mdev->node, &mi_devices);
out:
	mutex_unlock(&mi_dev_lock);
	return ret;
}
EXPORT_SYMBOL(MI_DEVICE_Register);

void MI_DEVICE_Unregister(struct mi_device *mdev)
{
	unsigned int idx;

	if (WARN_ON(list_empty(&mdev->node)))
		return;

	mutex_lock(&mi_dev_lock);
	list_del(&mdev->node);
	device_destroy(mi_state.class, MKDEV(mi_state.major, mdev->minor));
	idx = MI_MINORS - 1 - mdev->minor;
	if (idx < MI_MINORS)
		clear_bit(idx, mi_state.minors);
	mutex_unlock(&mi_dev_lock);
}
EXPORT_SYMBOL(MI_DEVICE_Unregister);

int MI_SYS_Is_InsmodModule(const char *name)
{
	struct mi_device *mdev;

	BUG_ON(!name);

	mutex_lock(&mi_dev_lock);
	list_for_each_entry(mdev, &mi_devices, node) {
		/*
		 * Vendor bug, fixed: only strlen(name) bytes were compared, so
		 * "mi" matched "mi_sys" and a short stored name was read past
		 * its end.
		 */
		if (!strcmp(mdev->name, name)) {
			mutex_unlock(&mi_dev_lock);
			return 1;
		}
	}
	mutex_unlock(&mi_dev_lock);
	return 0;
}
EXPORT_SYMBOL(MI_SYS_Is_InsmodModule);

/* Proc entry helpers, used by the other MI modules */

ssize_t version_write(struct file *file, const char __user *buf, size_t count,
		      loff_t *ppos)
{
	return count;
}

int version_show(struct seq_file *m, void *v)
{
	seq_printf(m, "%s\n", (char *)m->private);
	return 0;
}

int debug_file_show(struct seq_file *m, void *v)
{
	seq_printf(m, "%s\n", (char *)m->private);
	return 0;
}

int debug_func_show(struct seq_file *m, void *v)
{
	seq_printf(m, "%s\n", (char *)m->private);
	return 0;
}

int number_show(struct seq_file *m, void *v)
{
	seq_printf(m, "%d\n", *(u32 *)m->private);
	return 0;
}

int version_open(struct inode *inode, struct file *file)
{
	return single_open(file, version_show, PDE_DATA(inode));
}

int debug_file_open(struct inode *inode, struct file *file)
{
	return single_open(file, debug_file_show, PDE_DATA(inode));
}

int debug_func_open(struct inode *inode, struct file *file)
{
	return single_open(file, debug_func_show, PDE_DATA(inode));
}

int number_open(struct inode *inode, struct file *file)
{
	return single_open(file, number_show, PDE_DATA(inode));
}

ssize_t number_write(struct file *file, const char __user *buf, size_t count,
		     loff_t *ppos)
{
	unsigned int val;

	if (kstrtouint_from_user(buf, count, 0, &val))
		return -EINVAL;
	*(u32 *)PDE_DATA(file_inode(file)) = val;
	return count;
}

/*
 * Vendor bugs, fixed in both string writers: count was not limited to the 256
 * bytes every module's destination has (only the terminator index was), and
 * count == 0 cleared the byte before the buffer.
 */
ssize_t debug_file_write(struct file *file, const char __user *buf,
			 size_t count, loff_t *ppos)
{
	int end = count <= 0xff ? count - 1 : 0xff;
	char *dst = PDE_DATA(file_inode(file));

	if (!count)
		return 0;
	if (copy_from_user(dst, buf, min_t(size_t, count, 0xff)))
		return -EFAULT;
	dst[end] = '\0';
	return count;
}

ssize_t debug_func_write(struct file *file, const char __user *buf,
			 size_t count, loff_t *ppos)
{
	int end = count <= 0xff ? count - 1 : 0xff;
	char *dst = PDE_DATA(file_inode(file));

	if (!count)
		return 0;
	if (copy_from_user(dst, buf, min_t(size_t, count, 0xff)))
		return -EFAULT;
	dst[end] = '\0';
	return count;
}

#define MI_PROC_FOPS(name, write_fn)					\
	const struct file_operations mi_device_##name##_ops = {		\
		.owner = THIS_MODULE,					\
		.llseek = seq_lseek,					\
		.read = seq_read,					\
		.write = write_fn,					\
		.open = name##_open,					\
		.release = single_release,				\
	};								\
	EXPORT_SYMBOL(mi_device_##name##_ops)

MI_PROC_FOPS(version, version_write);
MI_PROC_FOPS(debug_func, debug_func_write);
MI_PROC_FOPS(debug_file, debug_file_write);
MI_PROC_FOPS(number, number_write);

/* OS wrappers */

int MI_OS_Printf(const char *fmt, ...)
{
	va_list args;

	va_start(args, fmt);
	vprintk(fmt, args);
	va_end(args);
	return 0;
}

int MI_OS_MsSleep(unsigned int msecs)
{
	msleep(msecs);
	return 0;
}

/* out[0] is seconds, out[1] nanoseconds. */
int MI_OS_GetTimeOfDay(s32 *out)
{
	struct timespec64 ts;

	getnstimeofday64(&ts);
	out[0] = ts.tv_sec;
	out[1] = ts.tv_nsec;
	return 0;
}

int MI_OS_SetTimeOfDay(const s32 *in)
{
	struct timespec64 ts;

	ts.tv_sec = in[0];
	ts.tv_nsec = in[1];
	do_settimeofday64(&ts);
	return 0;
}

int MI_OS_GetMonotonicTime(s32 *out)
{
	struct timespec64 ts;

	ktime_get_ts64(&ts);
	out[0] = ts.tv_sec;
	out[1] = ts.tv_nsec;
	return 0;
}

/*
 * Vendor bug, kept: the handle is freed here while the creator still holds it,
 * so MI_OS_ThreadStop() must not be used on a thread that has returned. No
 * module calls the MI_OS_Thread functions and they are not exported.
 */
static int _MI_OS_ThreadWrapper(void *data)
{
	struct mi_thread *thread = data;

	thread->fn(thread->arg);
	kfree(thread);
	return 0;
}

int MI_OS_ThreadCreate(struct mi_thread **handle,
		       const struct mi_thread_attr *attr,
		       void (*fn)(void *arg), void *arg)
{
	struct mi_thread *thread;

	thread = kzalloc(sizeof(*thread), GFP_KERNEL);
	if (!thread) {
		printk(KERN_ERR "[%s] can't alloc memory\n", __func__);
		return MI_ERR_NO_MEMORY;
	}

	thread->task = kthread_create(_MI_OS_ThreadWrapper, thread, "cam_os");
	/* Vendor bug, fixed: failure is an ERR_PTR, which a NULL test misses. */
	if (IS_ERR(thread->task)) {
		printk(KERN_ERR "[%s] can't create thread\n", __func__);
		kfree(thread);
		return MI_ERR_THREAD;
	}

	if (attr->priority >= 1 && attr->priority <= 99) {
		struct sched_param param = { .sched_priority = attr->priority };

		/*
		 * Vendor bug, kept: SCHED_NORMAL does not take these priorities,
		 * so this has no effect. Which policy was meant is not known.
		 */
		sched_setscheduler_nocheck(thread->task, SCHED_NORMAL, &param);
	}
	if (attr->stack_size)
		printk(KERN_ERR "[%s] did not set kernel thread stack\n",
		       __func__);

	thread->fn = fn;
	thread->arg = arg;
	*handle = thread;
	wake_up_process(thread->task);
	return 0;
}

int MI_OS_ThreadStop(struct mi_thread *thread)
{
	kthread_stop(thread->task);
	return 0;
}

int MI_OS_ThreadShouldStop(bool *stop)
{
	*stop = kthread_should_stop();
	return 0;
}

int MI_OS_ThreadSetName(const char *name)
{
	snprintf(current->comm, sizeof(current->comm), "%s", name);
	return 0;
}

void MI_OS_ThreadGetName(char *buf, int len)
{
	strncpy(buf, current->comm, len - 1);
	buf[len - 1] = '\0';
}

int MI_OS_ThreadGetId(u32 *id)
{
	*id = current->pid;
	return 0;
}

int MI_OS_MutexInit(struct mutex *ptMutex)
{
	mutex_init((struct mutex*)ptMutex);
	return 0;
}

int MI_OS_MutexDestroy(struct mutex *lock)
{
	mutex_destroy(lock);
	return 0;
}

/*
 * Vendor bug, kept: success is reported even when the lock was not taken. This
 * and the other MI_OS wrappers are not exported and have no caller.
 */
int MI_OS_MutexLock(struct mutex *lock)
{
	if (mutex_lock_killable(lock))
		;
	return 0;
}

int MI_OS_MutexUnlock(struct mutex *lock)
{
	mutex_unlock(lock);
	return 0;
}

int MI_OS_SemaphoreInit(struct semaphore *sem, int val)
{
	sema_init(sem, val);
	return 0;
}

int MI_OS_SemaphoreDestroy(void)
{
	return 0;
}

int MI_OS_SemaphoreUp(struct semaphore *sem)
{
	up(sem);
	return 0;
}

/* Vendor bug, kept: success is reported even when the wait was interrupted. */
int MI_OS_SemaphoreDown(struct semaphore *sem)
{
	if (down_killable(sem))
		;
	return 0;
}

u32 MI_OS_SemaphoreTimedDown(struct semaphore *sem, unsigned int msecs)
{
	int ret = down_timeout(sem, msecs_to_jiffies(msecs));

	return ret == -ETIME ? MI_ERR_TIMEOUT : 0;
}

int MI_OS_SemaphoreGetValue(struct semaphore *sem, u32 *value)
{
	*value = sem->count;
	return 0;
}

int MI_OS_WaitCondInit(struct completion *x)
{
	init_completion(x);
	return 0;
}

int MI_OS_WaitCondDestroy(void)
{
	return 0;
}

int MI_OS_WaitCondSignal(struct completion *x)
{
	complete(x);
	return 0;
}

/* Vendor bug, kept: success is reported even when the wait was interrupted. */
int MI_OS_WaitCond(struct completion *x)
{
	if (wait_for_completion_killable(x))
		;
	return 0;
}

u32 MI_OS_WaitCondTimed(struct completion *x, unsigned int msecs)
{
	long ret;

	ret = wait_for_completion_killable_timeout(x, msecs_to_jiffies(msecs));
	return ret ? 0 : MI_ERR_TIMEOUT;
}

int MI_OS_MemAlloc(size_t size, void **ptr)
{
	*ptr = kmalloc(size, GFP_KERNEL);
	return 0;
}

int MI_OS_MemCalloc(unsigned int n, unsigned int size, void **ptr)
{
	*ptr = kcalloc(n, size, GFP_KERNEL);
	return 0;
}

int MI_OS_MemRelease(const void *ptr)
{
	kfree(ptr);
	return 0;
}

/* The quotient is always stored, the remainder only if asked for. */
s32 MI_OS_MathDivU64(u64 dividend, u64 divisor, u64 *remainder, u64 *quotient)
{
	u64 q = div64_u64(dividend, divisor);

	*quotient = q;
	if (remainder)
		*remainder = dividend - q * divisor;
	return 0;
}

s32 MI_OS_MathDivS64(s64 dividend, s64 divisor, s64 *remainder, s64 *quotient)
{
	s64 q = div64_s64(dividend, divisor);

	*quotient = q;
	if (remainder)
		*remainder = dividend - q * divisor;
	return 0;
}

int MI_OS_AtomicRead(const atomic_t *v, int *out)
{
	*out = atomic_read(v);
	return 0;
}

int MI_OS_AtomicSet(atomic_t *v, int value)
{
	atomic_set(v, value);
	return 0;
}

int MI_OS_AtomicAddReturn(int delta, atomic_t *v, int *out)
{
	*out = atomic_add_return(delta, v);
	return 0;
}

int MI_OS_AtomicSubReturn(int delta, atomic_t *v, int *out)
{
	*out = atomic_sub_return(delta, v);
	return 0;
}

int MI_OS_AtomicSubAndTest(int delta, atomic_t *v, bool *out)
{
	*out = atomic_sub_and_test(delta, v);
	return 0;
}

int MI_OS_AtomicIncReturn(atomic_t *v, int *out)
{
	*out = atomic_inc_return(v);
	return 0;
}

int MI_OS_AtomicDecReturn(atomic_t *v, int *out)
{
	*out = atomic_dec_return(v);
	return 0;
}

int MI_OS_AtomicIncAndTest(atomic_t *v, bool *out)
{
	*out = atomic_inc_and_test(v);
	return 0;
}

int MI_OS_AtomicDecAndTest(atomic_t *v, bool *out)
{
	*out = atomic_dec_and_test(v);
	return 0;
}

int MI_OS_AtomicAddNegative(int delta, atomic_t *v, bool *out)
{
	*out = atomic_add_negative(delta, v);
	return 0;
}

/* Module */

int __init init_module(void)
{
	struct class *cls;
	int major;
	int ret;

	cls = __class_create(THIS_MODULE, "mi", &mi_state.class_key);
	mi_state.class = cls;
	if (IS_ERR(cls)) {
		ret = PTR_ERR(cls);
		goto fail;
	}

	major = register_chrdev(0, "mi", &mi_fops);
	mi_state.major = major;
	if (major > 0) {
		mi_state.proc_root = proc_mkdir("mi_modules", NULL);
		if (mi_state.proc_root)
			return 0;
		printk(KERN_ERR "failed to create /proc/mi_modules\n");
		unregister_chrdev(mi_state.major, "mi");
	}
	printk(KERN_ERR "unable to get mi device\n");
	class_destroy(mi_state.class);
	ret = -EIO;
fail:
	printk(KERN_ERR "failed to create class\n");
	return ret;
}

void __exit cleanup_module(void)
{
	proc_remove(mi_state.proc_root);
	unregister_chrdev(mi_state.major, "mi");
	class_destroy(mi_state.class);
}

MODULE_LICENSE("GPL v2");
MODULE_AUTHOR("colin.hu <colin.hu@sigmastar.com.cn>");
