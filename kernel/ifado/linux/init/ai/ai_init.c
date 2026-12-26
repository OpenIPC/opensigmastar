#include "mi_common_datatype.h"
#include "../common/mi_common_internal.h"

int  ai__module_init(void) __attribute__((weak));
void ai__module_exit(void) __attribute__((weak));

MI_MODULE_DEFINE(ai, ai__module_init, ai__module_exit);
