#include <linux/module.h>

#define MI_MODULES(X) \
    X(common)         \
    X(sys)            \
    X(sensor)         \
    X(aio)            \
    X(ai)             \
    X(ive)            \
    X(vif)            \
    X(scl)            \
    X(isp)            \
    X(ao)             \
    X(rgn)            \
    X(venc)

#define MI_MODULE_DECLARE(name) \
    int  name##_mod_init(void); \
    void name##_mod_exit(void);
#define MI_MODULE_INIT(name) name##_mod_init();

MI_MODULES(MI_MODULE_DECLARE)

static int __init mi_driver_init(void)
{
    MI_MODULES(MI_MODULE_INIT)
    return 0;
}

static void __exit mi_driver_exit(void)
{
    venc_mod_exit();
    rgn_mod_exit();
    ao_mod_exit();
    isp_mod_exit();
    scl_mod_exit();
    vif_mod_exit();
    ive_mod_exit();
    ai_mod_exit();
    aio_mod_exit();
    sensor_mod_exit();
    sys_mod_exit();
    common_mod_exit();
}

module_init(mi_driver_init);
module_exit(mi_driver_exit);
MODULE_DESCRIPTION("SigmaStar Ifado media driver, rebuilt from the vendor's binary");
MODULE_LICENSE("GPL");
