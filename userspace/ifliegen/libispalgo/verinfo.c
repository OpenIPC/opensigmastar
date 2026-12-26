#include <string.h>
#include "mi_common_datatype.h"

#ifndef SIGMASTAR_MODULE_VERSION
#define SIGMASTAR_MODULE_VERSION Sgs Module mi_ispalgo version: project_commit.83d2368 sdk_commit.da356bd sdklinux_commit.57d12ef build_time.2025-12-30_11-19-24
#endif

const char *VERINFO_IspAlgoVerInfo(void);

const char *VERINFO_IspAlgoVerInfo(void)
{
    static char s_sgsMiSysVersionString[] = MACRO_TO_STRING(SIGMASTAR_MODULE_VERSION);

    return s_sgsMiSysVersionString;
}
