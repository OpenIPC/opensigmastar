#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <linux/device.h>
#include <linux/uaccess.h>
#include <linux/vmalloc.h>
#include <linux/string.h>
#include <linux/io.h>
#include "cam_os_wrapper.h"
#include "cam_sysfs.h"
#include "../../../hal/infinity6c/inc/hal_mload.h"
#include "../../pub/mdrv_mload.h"

static int g_s32Major;
static dev_t g_stDevNo;
static dev_t g_stDev;
struct cdev *g_pstKernelCdev;
static struct class *g_pstC1;

struct device *g_pstDev;

extern void *g_pIoBase;

void IspMLoadReleaseModule(void);
inline int mload_open(struct inode *inode, struct file *filp);
int mload_release(struct inode *inode, struct file *filp);
int mload_init(void);
void mload_cleanup(void);

inline void MloadWarperInit(void)
{
    if (g_pIoBase == NULL)
    {
        g_pIoBase = ioremap(0x1F000000, 0x400000);
    }
}
EXPORT_SYMBOL(MloadWarperInit);

void MloadWarperDeInit(void)
{
    if (g_pIoBase)
    {
        iounmap(g_pIoBase);
    }
}

static ssize_t mload_fread(struct file *fp, char *buf, size_t size, loff_t *ppos)
{
    return 0;
}

static ssize_t mload_fwrite(struct file *fp, const char *buf, size_t size, loff_t *ppos)
{
    char cmd[64] = {0};
    int param[4] = {0};

    char *ps8Kbuf;

    ps8Kbuf = vmalloc(size + 1);
    if (!ps8Kbuf)
    {
        return -ENOMEM;
    }

    if (copy_from_user(ps8Kbuf, buf, size))
    {
        printk(KERN_ERR "copy user data failed.\n");
        vfree(ps8Kbuf);
        return 0;
    }

    ps8Kbuf[size] = '\0';
    sscanf(ps8Kbuf, "%63s %d %d %d %d", cmd, &param[0], &param[1], &param[2], &param[3]);
    CamOsPrintf("mload CMD:%s PARAM:%d,%d,%d,%d\n", cmd, param[0], param[1], param[2], param[3]);

    vfree(ps8Kbuf);

    printk(KERN_ERR "Invalid command %s!!\n", cmd);

    return size;
}

static long int mload_ioctl(struct file *filp, unsigned int cmd, long unsigned int arg)
{
    return 0;
}

inline int mload_open(struct inode *inode, struct file *filp)
{
    return 0;
}

int mload_release(struct inode *inode, struct file *filp)
{
    return 0;
}

struct file_operations fops = {
    .owner = THIS_MODULE,
    .read = mload_fread,
    .write = mload_fwrite,
    .unlocked_ioctl = mload_ioctl,
    .open = mload_open,
    .release = mload_release,
};

int mload_init(void)
{
    int ret;

    g_pstKernelCdev = cdev_alloc();
    g_pstKernelCdev->ops = &fops;
    g_pstKernelCdev->owner = NULL;
    CamOsPrintf(" ~~~~~~~~~~~ Mload Inside init module ~~~~~~~~~~~~~~~\n");

    ret = alloc_chrdev_region(&g_stDevNo, 0, 1, "chr_arr_dev");

    g_s32Major = MAJOR(g_stDevNo);
    g_stDev = MKDEV(g_s32Major, 0);

    ret = cdev_add(g_pstKernelCdev, g_stDev, 1);

    g_pstC1 = CamClassCreate(NULL, "chardrv");
    if (IS_ERR(g_pstC1))
    {
        return ret;
    }

    g_pstDev = CamDeviceCreate(g_pstC1, NULL, g_stDev, NULL, "mload");

    return ret;
}

void mload_cleanup(void)
{
    CamOsPrintf("mload Inside cleanup_module\n");

    IspMLoadReleaseModule();

    cdev_del(g_pstKernelCdev);

    if (g_pstC1)
    {
        CamDeviceDestroy(g_pstC1, g_stDev);
        CamClassDestroy(g_pstC1);
    }

    unregister_chrdev_region(g_stDev, 1);
}
