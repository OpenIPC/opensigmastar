#include <linux/module.h>
#include <linux/kernel.h>

static int mhal_driver_init(void);
static void mhal_driver_exit(void);

int camdriver_init(void);
void camdriver_exit(void);

static char *mhal_module_version = "MVX3I6__gd1a74de[MHAL_camdriver][HEAD build.202003121519]XVM\nMVX3I6__ge39ce17[MHAL_sdk][master_p2_stable build.202003121519]XVM\nMVX3I6__g63bd14f[MHAL_project][master_p2_stable build.202003121519]XVM";

module_param(mhal_module_version, charp, S_IRUGO);

int IS_MHAL_SUPPORT_ES_CODEC;

module_param(IS_MHAL_SUPPORT_ES_CODEC, int, 0644);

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
