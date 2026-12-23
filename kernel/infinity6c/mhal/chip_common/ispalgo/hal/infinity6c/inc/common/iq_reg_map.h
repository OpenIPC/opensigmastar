#ifndef _MHAL_CHIP_COMMON_ISPALGO_HAL_INFINITY6C_INC_COMMON_IQ_REG_MAP_H_
#define _MHAL_CHIP_COMMON_ISPALGO_HAL_INFINITY6C_INC_COMMON_IQ_REG_MAP_H_

#include "cam_os_wrapper.h"

typedef struct
{
    u8 bank;
    u8 offset;
    u32 mask;
} Reginfo;

extern Reginfo Regmap[1398];

#endif
