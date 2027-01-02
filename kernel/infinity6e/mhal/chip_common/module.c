#include <linux/module.h>
#include <linux/kernel.h>

static int mhal_driver_init(void);
static void mhal_driver_exit(void);

int camdriver_init(void);
void camdriver_exit(void);

static char *mhal_module_version = "MVX3I6__g4bcb8e2[MHAL_camdriver][HEAD build.202206070951]XVM\n"
                                   "MVX3I6__gdc99390[MHAL_sdk][HEAD build.202206070951]XVM\n"
                                   "MVX3I6__gceb04c4[MHAL_project][HEAD build.202206070951]XVM";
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
