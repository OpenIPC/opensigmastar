#ifndef _CHIP_COMMON_VCODEC_HAL_M6_MHVE_IOS_H_
#define _CHIP_COMMON_VCODEC_HAL_M6_MHVE_IOS_H_


typedef struct
{
    int i_id;
    void *base[6];
    int size[6];
} mhve_reg;

typedef enum
{
    E_VPU_REG_IDX = 0,
    E_VENC_BRIGE_REG_IDX = 1,
    E_HW_UART0_REG_IDX = 2,
    E_HW_UART1_REG_IDX = 3,
    E_VENC_GP_REG_IDX = 4,
    E_DTS_REG_IDX_MAX = 6,
} E_DTS_REG_BANK_IDX;

#endif
