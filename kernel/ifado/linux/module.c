#include <linux/kernel.h>
#include <linux/module.h>

#ifdef IFADO_STOCK
#define MI_MODULE_IPU(X) X(ipu)
#else
#define MI_MODULE_IPU(X)
#endif

#define MI_MODULES(X) \
    X(common)         \
    X(sys)            \
    X(sensor)         \
    X(aio)            \
    X(ai)             \
    X(ive)            \
    MI_MODULE_IPU(X)  \
    X(vif)            \
    X(scl)            \
    X(isp)            \
    X(ao)             \
    X(rgn)            \
    X(venc)

#define MI_MODULE_DECLARE(name) \
    int  name##_mod_init(void); \
    void name##_mod_exit(void);
#define MI_MODULE_ENTRY(name) {#name, name##_mod_init, name##_mod_exit},

MI_MODULES(MI_MODULE_DECLARE)

static const struct
{
    const char *name;
    int (*init)(void);
    void (*exit)(void);
} mi_modules[] = {MI_MODULES(MI_MODULE_ENTRY)};

static void mi_driver_stop(int count)
{
    while (count--)
    {
        mi_modules[count].exit();
    }
}

static int __init mi_driver_init(void)
{
    int ret;
    int i;

    for (i = 0; i < ARRAY_SIZE(mi_modules); i++)
    {
        ret = mi_modules[i].init();
        if (ret)
        {
            pr_err("mi: %s does not start: %d\n", mi_modules[i].name, ret);
            mi_driver_stop(i);
            return ret < 0 && ret >= -MAX_ERRNO ? ret : -EIO;
        }
    }
    return 0;
}

static void __exit mi_driver_exit(void)
{
    mi_driver_stop(ARRAY_SIZE(mi_modules));
}

module_init(mi_driver_init);
module_exit(mi_driver_exit);
