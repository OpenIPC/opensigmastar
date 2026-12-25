#ifndef _IMPL_SENSOR_HAL_CHIP_IFADO_INC_REG_PADGPIO_H_
#define _IMPL_SENSOR_HAL_CHIP_IFADO_INC_REG_PADGPIO_H_

#define REG_PADGPIO_SR_IO00 0x43

typedef struct
{
    unsigned int reg_gpio_in : 1;
    unsigned int reg_gpio_out : 1;
    unsigned int reg_gpio_oen : 1;
    unsigned int reg_gpio_mode : 1;
    unsigned int : 1;
    unsigned int reg_ie : 1;
    unsigned int reg_pe : 1;
    unsigned int reg_drv : 1;
    unsigned int : 1;
    unsigned int reg_ie_hs : 1;
    unsigned int : 1;
    unsigned int reg_ps : 1;
    unsigned int : 20;
} __attribute__((packed)) reg_padgpio;

#endif
