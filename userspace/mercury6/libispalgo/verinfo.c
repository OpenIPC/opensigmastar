#include "mi_common_datatype.h"

const char *IspAlgoVerInfo(void);

const char *IspAlgoVerInfo(void)
{
    static char sstar_mi_sys_version_string[] = MACRO_TO_STRING(SIGMASTAR_MODULE_VERSION);

    return sstar_mi_sys_version_string;
}
