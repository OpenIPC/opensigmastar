#ifndef _MHAL_CHIP_COMMON_VCODEC_HAL_I6C_MHVE_IOS_H_
#define _MHAL_CHIP_COMMON_VCODEC_HAL_I6C_MHVE_IOS_H_


typedef struct
{
    int s32Id;
    void *base[5];
    int size[5];
} mhve_reg;

typedef enum
{
    E_VPU_REG_IDX = 0,
    E_VENC_BRIGE_REG_IDX = 1,
    E_HW_UART0_REG_IDX = 2,
    E_HW_UART1_REG_IDX = 3,
    E_VENC_GP_REG_IDX = 4,
    E_DTS_REG_IDX_MAX = 5,
    E_MCM_REG_IDX = 5,
    E_VENC_CLK_REG_IDX = 6,
    E_REG_BANK_IDX_MAX = 7,
} E_DTS_REG_BANK_IDX;

enum VCODEC_DEVICE_ID_e
{
    E_VCODEC_VENC_DEVICE_ID_0 = 0,
    E_VCODEC_VENC_DEVICE_ID_MAX = 1,
    E_VCODEC_VDEC_DEVICE_ID_0 = 1,
    E_VCODEC_VDEC_DEVICE_ID_MAX = 1,
    E_VCODEC_DEVICE_ID_MAX = 1,
};

#endif
