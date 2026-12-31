#ifndef _EIS_DEBUG_H_
#define _EIS_DEBUG_H_

#include <stdio.h>
#include "mi_eis_algo.h"

extern int EIS_DEB_MSG_LEVL;

int get_debug_eis_flag(void);

#define EIS_LOG(level, ...)                  \
    do                                       \
    {                                        \
        if (EIS_DEB_MSG_LEVL & (level))      \
            printf(__VA_ARGS__);             \
    } while (0)

#endif
