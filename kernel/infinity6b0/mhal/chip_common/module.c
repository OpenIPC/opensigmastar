#include <linux/module.h>
#include <linux/kernel.h>

static int mhal_driver_init(void);
static void mhal_driver_exit(void);

int camdriver_init(void);
void camdriver_exit(void);

static char *mhal_module_version = "MVX3I6__ga0e4048[MHAL_camdriver][HEAD build.202010221459]XVM\nMVX3I6__gd0df0a8[MHAL_sdk][HEAD build.202010221459]XVM\nMVX3I6__ga8e28a0[MHAL_project][HEAD build.202010221459]XVM";

module_param(mhal_module_version, charp, S_IRUGO);

static int mhal_driver_init(void)
{
    printk(KERN_INFO "mhal driver init\n");
    camdriver_init();
    return 0;
}

static void mhal_driver_exit(void)
{
    printk(KERN_INFO "mhal exit\n");
    camdriver_exit();
}

module_init(mhal_driver_init);
module_exit(mhal_driver_exit);

MODULE_DESCRIPTION("MHal");
MODULE_AUTHOR("SigmaStar");
MODULE_LICENSE("GPL");
