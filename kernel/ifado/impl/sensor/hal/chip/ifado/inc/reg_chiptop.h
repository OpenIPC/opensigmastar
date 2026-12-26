#ifndef _IMPL_SENSOR_HAL_CHIP_IFADO_INC_REG_CHIPTOP_H_
#define _IMPL_SENSOR_HAL_CHIP_IFADO_INC_REG_CHIPTOP_H_

typedef struct
{
    unsigned int reserved[0x50];
    unsigned int : 15;
    unsigned int reg_all_pad_in : 1;
    unsigned int : 16;
} __attribute__((packed)) reg_chiptop;

#endif
