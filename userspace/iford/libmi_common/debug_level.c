#include <stdio.h>
#include "mi_common_datatype.h"

MI_DBG_LEVEL_e _MI_PRINT_GetDebugLevel(const char *name)
{
    char  path[256];
    FILE *fp;
    int   level;

    snprintf(path, sizeof(path), "/proc/mi_modules/mi_%s/debug_level", name);
    fp = fopen(path, "r");
    if (!fp)
        return MI_DBG_NONE;

    if (fscanf(fp, "%d", &level) == EOF)
        level = MI_DBG_WRN;
    fclose(fp);

    return level;
}
