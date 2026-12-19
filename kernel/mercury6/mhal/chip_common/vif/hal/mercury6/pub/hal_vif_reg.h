#ifndef _CHIP_COMMON_VIF_HAL_MERCURY6_PUB_HAL_VIF_REG_H_
#define _CHIP_COMMON_VIF_HAL_MERCURY6_PUB_HAL_VIF_REG_H_

#include "cam_os_wrapper.h"

struct VifHandle_s
{
    u32 nHandle;
    u32 nBasePA;
    u32 nSize;
};

typedef struct VifHandle_s VifHandle_t;

typedef enum
{
    VIF_HANDLE_VIF1 = 0,
    VIF_HANDLE_VIF2 = 1,
    VIF_HANDLE_BDMA = 2,
    VIF_HANDLE_MCU8051 = 3,
    VIF_HANDLE_PMSLEEP = 4,
    VIF_HANDLE_PADGPIO = 5,
    VIF_HANDLE_PADTOP = 6,
    VIF_HANDLE_ISPCLKGEN = 7,
    VIF_HANDLE_CLKGEN = 8,
    VIF_HANDLE_RIUBASE = 9,
    VIF_HANDLE_CHIPTOP = 10,
    VIF_HANDLE_ISP1 = 11,
    VIF_HANDLE_MSPI0 = 12,
    VIF_HANDLE_ISP0 = 13,
    VIF_HANDLE_ISP_XVR = 14,
    VIF_HANDLE_MAILBOX = 15,
    VIF_HANDLE_ID_MAX = 16,
} VifHandleId_e;

#endif
