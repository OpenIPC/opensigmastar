#include <stdio.h>

#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_sys.h"
#include "mi_print.h"

MI_DBG_LEVEL_e _MI_PRINT_GetDebugLevel(const char *name)
{
    char path[256];
    int level;
    FILE *fp;

    snprintf(path, sizeof(path), "/proc/mi_modules/mi_%s/debug_level", name);
    fp = fopen(path, "r");
    if (fp == NULL)
    {
        return MI_DBG_NONE;
    }
    fscanf(fp, "%d", &level);
    fclose(fp);
    return level;
}
