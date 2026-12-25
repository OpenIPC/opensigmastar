#ifndef _IMPL_ISP_HAL_COMMON_IFADO_IQ_REG_MAP_H_
#define _IMPL_ISP_HAL_COMMON_IFADO_IQ_REG_MAP_H_

#include "cam_os_wrapper.h"

typedef struct
{
    u8 bank;
    u8 offset;
    u32 mask;
} Reginfo;

extern Reginfo Regmap[1376];

#endif
