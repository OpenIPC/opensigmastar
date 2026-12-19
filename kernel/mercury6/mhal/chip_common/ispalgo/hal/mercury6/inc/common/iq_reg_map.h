#ifndef _CHIP_COMMON_ISPALGO_HAL_MERCURY6_INC_COMMON_IQ_REG_MAP_H_
#define _CHIP_COMMON_ISPALGO_HAL_MERCURY6_INC_COMMON_IQ_REG_MAP_H_

#include "cam_os_wrapper.h"

typedef struct
{
    u8 bank;
    u8 offset;
    u32 mask;
} Reginfo;

extern Reginfo Regmap[1072];

#endif
