#ifndef _MHAL_CHIP_COMMON_ISPALGO_HAL_INFINITY6B0_INC_COMMON_IQ_REG_MAP_H_
#define _MHAL_CHIP_COMMON_ISPALGO_HAL_INFINITY6B0_INC_COMMON_IQ_REG_MAP_H_


typedef struct
{
    unsigned char bank;
    unsigned char offset;
    unsigned int mask;
} Reginfo;

extern Reginfo Regmap[953];

#endif
