#ifndef _MI_MODULE_H_
#define _MI_MODULE_H_

#include <linux/init.h>
#include <linux/module.h>
#include <linux/moduleparam.h>
#include "mi_common_datatype.h"

#define MI_MODULE_DEBUG_NAME_LEN 256

#define MI_MODULE_ENTRY(start, stop)      \
    static int __init mi_module_start(void) \
    {                                     \
        return start();                   \
    }                                     \
    static void __exit mi_module_stop(void) \
    {                                     \
        stop();                           \
    }                                     \
    module_init(mi_module_start);         \
    module_exit(mi_module_stop);          \
    MODULE_LICENSE("GPL v2")

#define MI_MODULE(mod)                                                                             \
    int                   mod##__module_init(void);                                                \
    void                  mod##__module_exit(void);                                                \
    extern MI_DBG_LEVEL_e mod##_debug_level;                                                       \
    extern char           mod##_debug_file[MI_MODULE_DEBUG_NAME_LEN];                              \
    extern char           mod##_debug_func[MI_MODULE_DEBUG_NAME_LEN];                              \
    module_param(mod##_debug_level, uint, 0644);                                                   \
    module_param_string(mod##_debug_file, mod##_debug_file, MI_MODULE_DEBUG_NAME_LEN, 0644);       \
    module_param_string(mod##_debug_func, mod##_debug_func, MI_MODULE_DEBUG_NAME_LEN, 0644);       \
    MI_MODULE_ENTRY(mod##__module_init, mod##__module_exit)

#endif
