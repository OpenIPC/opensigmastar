#ifndef _MI_COMMON_H_
#define _MI_COMMON_H_

#include "mi_common_datatype.h"

#define COMMON_MAJOR_VERSION 2
#define COMMON_SUB_VERSION 3
#define MACRO_TO_STR(macro) #macro
#define COMMON_VERSION_STR(major, sub) \
    ((sub) >= 100 ? "mi_common_version_" MACRO_TO_STR(major) "." MACRO_TO_STR(sub) \
     : (sub) >= 10 ? "mi_common_version_" MACRO_TO_STR(major) ".0" MACRO_TO_STR(sub) \
                   : "mi_common_version_" MACRO_TO_STR(major) ".00" MACRO_TO_STR(sub))
#define MI_COMMON_API_VERSION COMMON_VERSION_STR(COMMON_MAJOR_VERSION, COMMON_SUB_VERSION)

#endif
