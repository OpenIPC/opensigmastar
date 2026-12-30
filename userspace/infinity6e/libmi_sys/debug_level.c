#define MI_MODULE_NAME "sys"

#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_sys.h"
#include "mi_print.h"
#include "mi_syscall.h"
#include "sys_ioctl.h"

MI_DBG_LEVEL_e _MI_PRINT_GetDebugLevel(const char *name)
{
    char path[256];
    int level;

    snprintf(path, 256, "/proc/mi_modules/mi_%s/debug_level", name);
    FILE *fp = fopen(path, "r");
    if (fp == NULL)
    {
        return MI_DBG_NONE;
    }
    fscanf(fp, "%d", &level);
    fclose(fp);
    return level;
}
