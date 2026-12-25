#include "mi_common_datatype.h"

#ifndef SIGMASTAR_MODULE_VERSION
#define SIGMASTAR_MODULE_VERSION Sigmastar Module mi_ispalgo version: project_commit.699b9f2 sdk_commit.7d2dfd4 mhal_commit.f76c372 build_time.20240618152525
#endif

const char *IspAlgoVerInfo(void);

const char *IspAlgoVerInfo(void)
{
    static char sstar_mi_sys_version_string[] = MACRO_TO_STRING(SIGMASTAR_MODULE_VERSION);

    return sstar_mi_sys_version_string;
}
