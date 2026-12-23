#ifndef _MHAL_CHIP_COMMON_VIF_HAL_INFINITY6C_PUB_HAL_VIF_REG_H_
#define _MHAL_CHIP_COMMON_VIF_HAL_INFINITY6C_PUB_HAL_VIF_REG_H_

#include "cam_os_wrapper.h"
#include <linux/types.h>

struct VifHandle_s
{
    uintptr_t nHandle;
    uintptr_t nBasePA;
    u32 nSize;
};

typedef struct VifHandle_s VifHandle_t;

typedef enum
{
    E_VIF_HANDLE_VIF_C0 = 0,
    E_VIF_HANDLE_ISP0 = 1,
    E_VIF_HANDLE_ISP1 = 2,
    E_VIF_HANDLE_PADGPIO = 3,
    E_VIF_HANDLE_PADTOP = 4,
    E_VIF_HANDLE_ISPCLKGEN = 5,
    E_VIF_HANDLE_CLKGEN = 6,
    E_VIF_HANDLE_CLKGEN2 = 7,
    E_VIF_HANDLE_RIUBASE = 8,
    E_VIF_HANDLE_CHIPTOP = 9,
    E_VIF_HANDLE_ISP_XVR = 10,
    E_VIF_HANDLE_ID_MAX = 11,
} VifHandleId_e;

#endif
