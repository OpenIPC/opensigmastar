#ifndef _IQ_REG_MAP_H_
#define _IQ_REG_MAP_H_

#include "MsTypes.h"

typedef struct
{
    u32 bank;
    u32 offset;
    u32 mask;
} Reginfo;

extern Reginfo Regmap[1198];

#endif
