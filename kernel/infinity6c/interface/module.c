#include <linux/module.h>

extern int core_module_init(void);
extern int mhal_vcodec_insmod(void);
extern int mhal_aio_insmod(void);
extern int sys__module_init(void);
extern int vif__module_init(void);
extern int sensor__module_init(void);
extern int rgn__module_init(void);
extern int ao__module_init(void);
extern int ai__module_init(void);
extern int isp__module_init(void);
extern int ipu__module_init(void);
extern int shadow__module_init(void);
extern int scl__module_init(void);
extern int venc__module_init(void);
extern int ldc__module_init(void);
extern void mhal_vcodec_rmmod(void);
extern void mhal_aio_rmmod(void);
extern void sys__module_exit(void);
extern void vif__module_exit(void);
extern void sensor__module_exit(void);
extern void rgn__module_exit(void);
extern void ao__module_exit(void);
extern void ai__module_exit(void);
extern void isp__module_exit(void);
extern void ipu__module_exit(void);
extern void shadow__module_exit(void);
extern void scl__module_exit(void);
extern void venc__module_exit(void);
extern void ldc__module_exit(void);
extern void core_module_exit(void);

static int __init mi_driver_init(void)
{
    core_module_init();
    mhal_vcodec_insmod();
    mhal_aio_insmod();
    sys__module_init();
    vif__module_init();
    sensor__module_init();
    rgn__module_init();
    ao__module_init();
    ai__module_init();
    isp__module_init();
    ipu__module_init();
    shadow__module_init();
    scl__module_init();
    venc__module_init();
    ldc__module_init();
    return 0;
}

static void __exit mi_driver_exit(void)
{
    mhal_vcodec_rmmod();
    mhal_aio_rmmod();
    sys__module_exit();
    vif__module_exit();
    sensor__module_exit();
    rgn__module_exit();
    ao__module_exit();
    ai__module_exit();
    isp__module_exit();
    ipu__module_exit();
    shadow__module_exit();
    scl__module_exit();
    venc__module_exit();
    ldc__module_exit();
    core_module_exit();
}

module_init(mi_driver_init);
module_exit(mi_driver_exit);
MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("MI");
