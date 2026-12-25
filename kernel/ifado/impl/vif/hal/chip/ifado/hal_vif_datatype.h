#ifndef _IMPL_VIF_HAL_CHIP_IFADO_HAL_VIF_DATATYPE_H_
#define _IMPL_VIF_HAL_CHIP_IFADO_HAL_VIF_DATATYPE_H_

#include "cam_os_wrapper.h"

typedef enum
{
    E_VIF_HANDLE_VIF_C0 = 0,
    E_VIF_HANDLE_ISP0 = 1,
    E_VIF_HANDLE_ISP1 = 2,
    E_VIF_HANDLE_PADGPIO = 3,
    E_VIF_HANDLE_PADTOP = 4,
    E_VIF_HANDLE_ISPCLKGEN = 5,
    E_VIF_HANDLE_ISP_XVR = 6,
    E_VIF_HANDLE_ISP_XVR2 = 7,
    E_VIF_HANDLE_ID_MAX = 8,
} VifHandleId_e;

typedef enum
{
    E_VIF_SUBDEV_INTERRUPT_VS = 0,
    E_VIF_SUBDEV_INTERRUPT_LINE_COUNT_HIT0 = 1,
    E_VIF_SUBDEV_INTERRUPT_LINE_COUNT_HIT1 = 2,
    E_VIF_SUBDEV_INTERRUPT_TOTAL_HIT = 3,
    E_VIF_SUBDEV_INTERRUPT_MAX = 4,
} VifSubDevInterruptHw_e;

typedef struct
{
    u64 u64FrameIntr;
    u64 u64FramePeriod;
    u64 u64IsrCnt[4];
    u64 u64TimeStamp[4];
} subdev_isr_stat_t;

#endif
