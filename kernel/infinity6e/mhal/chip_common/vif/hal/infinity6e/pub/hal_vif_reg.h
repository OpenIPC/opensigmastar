#ifndef _CHIP_COMMON_VIF_HAL_INFINITY6E_PUB_HAL_VIF_REG_H_
#define _CHIP_COMMON_VIF_HAL_INFINITY6E_PUB_HAL_VIF_REG_H_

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
    VIF_HANDLE_MAILBOX = 5,
    VIF_HANDLE_PADTOP = 6,
    VIF_HANDLE_ISPCLKGEN = 7,
    VIF_HANDLE_CLKGEN = 8,
    VIF_HANDLE_RIUBASE = 9,
    VIF_HANDLE_CHIPTOP = 10,
    VIF_HANDLE_ID_MAX = 11,
} VifHandleId_e;

#endif
