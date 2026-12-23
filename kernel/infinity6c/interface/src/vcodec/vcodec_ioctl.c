#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/platform_device.h>

int DrvVcodecModuleInit(void);
void DrvVcodecModuleExit(void);

int mhal_vcodec_insmod(void);
void mhal_vcodec_rmmod(void);

int __init mhal_vcodec_insmod(void)
{
    printk("mhal module [%s] init\n", "vcodec");
    DrvVcodecModuleInit();

    return 0;
}

void __exit mhal_vcodec_rmmod(void)
{
    printk("mhal module [%s] deinit\n", "vcodec");
    DrvVcodecModuleExit();
}
