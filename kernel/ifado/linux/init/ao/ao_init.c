#include "mi_common_datatype.h"
#include "../common/mi_common_internal.h"

int  ao__module_init(void) __attribute__((weak));
void ao__module_exit(void) __attribute__((weak));

MI_MODULE_DEFINE(ao, ao__module_init, ao__module_exit);
