#ifndef _MI_GYRO_H_
#define _MI_GYRO_H_

#include "mi_common.h"
#include "mi_gyro_datatype.h"

#ifdef __cplusplus
extern "C" {
#endif

MI_S32 MI_Gyro_InitDev(MI_Gyro_InitParam_t *pstInitParam);
MI_S32 MI_Gyro_DeInitDev(void);

#ifdef __cplusplus
}
#endif

#endif
