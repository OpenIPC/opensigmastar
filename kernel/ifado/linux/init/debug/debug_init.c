#include <linux/mm.h>
#include <linux/module.h>
#include <linux/moduleparam.h>
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "../../../impl/sys/mi_sys_mma_heap.h"
#include "../../../interface/include/internal/kernel/mi_module_ioctl.h"
#include "../common/mi_common_internal.h"

#undef MODULE_PARAM_PREFIX
#define MODULE_PARAM_PREFIX

extern MI_DBG_LEVEL_e debug_debug_level;
extern char           debug_debug_file[MI_DEBUG_NAME_LEN];
extern char           debug_debug_func[MI_DEBUG_NAME_LEN];

int  debug__module_init(void);
void debug__module_exit(void);

MI_U32 MI_Debug_FreeReservedArea(ss_phys_addr_t start, ss_phys_addr_t end, int poison, const char *s);

MI_U32 MI_Debug_FreeReservedArea(ss_phys_addr_t start, ss_phys_addr_t end, int poison, const char *s)
{
    return free_reserved_area(__va(start), __va(end), poison, s);
}

MI_MODULE_DEFINE(debug, debug__module_init, debug__module_exit);

static int __init mi_debug_module_init(void)
{
    return debug_mod_init();
}

static void __exit mi_debug_module_exit(void)
{
    debug_mod_exit();
}

module_param(debug_debug_level, uint, 0644);
module_param_string(debug_debug_file, debug_debug_file, sizeof(debug_debug_file), 0644);
module_param_string(debug_debug_func, debug_debug_func, sizeof(debug_debug_func), 0644);

module_init(mi_debug_module_init);
module_exit(mi_debug_module_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Sigmastar");
