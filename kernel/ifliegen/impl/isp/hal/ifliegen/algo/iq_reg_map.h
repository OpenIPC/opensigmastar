#ifndef _IQ_REG_MAP_H_
#define _IQ_REG_MAP_H_


#include "cam_os_wrapper.h"

typedef struct
{
    u8 bank;
    u8 offset;
    u32 mask;
} Reginfo_t;

extern Reginfo_t g_regmap[1425];

#endif
