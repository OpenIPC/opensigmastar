#ifndef IFADO_STOCK
#include <linux/module.h>

int  ipu_mod_init(void);
void ipu_mod_exit(void);

static int __init mi_ipu_init(void)
{
    int ret = ipu_mod_init();

    return ret > 0 ? -EIO : ret;
}

static void __exit mi_ipu_exit(void)
{
    ipu_mod_exit();
}

module_init(mi_ipu_init);
module_exit(mi_ipu_exit);
MODULE_DESCRIPTION("SigmaStar Ifado neural network driver, rebuilt from the vendor's binary");
MODULE_LICENSE("GPL");
#endif
