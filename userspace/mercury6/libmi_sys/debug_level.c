
#include <stdio.h>
#include "mi_common_datatype.h"

MI_DBG_LEVEL_e _MI_PRINT_GetDebugLevel(const char *name)
{
    char path[256];
    FILE *fp;

    snprintf(path, sizeof(path), "/proc/mi_modules/mi_%s/debug_level", name);
    fp = fopen(path, "r");
    if (!fp)
    {
        return MI_DBG_NONE;
    }

    int level;
    fscanf(fp, "%d", &level);
    fclose(fp);
    return level;
}
