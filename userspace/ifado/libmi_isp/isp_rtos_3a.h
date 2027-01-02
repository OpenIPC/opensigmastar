#ifndef _ISP_RTOS_3A_H_
#define _ISP_RTOS_3A_H_

#include "mi_common_datatype.h"

#pragma GCC visibility push(hidden)
/* Exposure, white balance and focus that run on an RTOS beside Linux */
MI_S32 _MI_ISP_EnableRtos3A(MI_U32 DevId, MI_U32 ChnId);
MI_S32 _MI_ISP_DisableRtos3A(MI_U32 DevId, MI_U32 ChnId);
#pragma GCC visibility pop

#endif
