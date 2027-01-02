#ifndef _ISP_WRAPER_H_
#define _ISP_WRAPER_H_

#include "mi_common.h"

extern enum
{
    ERR_API_SUCCESS = 0,
    ERR_SAT_X_FAIL = 256,
} MS_IQ_ERR_CODE;

/* from libmi_isp */
MI_RET MI_ISP_Init(void);
MI_RET MI_ISP_GetRotate(U32 nChannel, S32 *pRotation);
MI_RET MI_ISP_SetRotate(U32 nChannel, S32 Rotation);

S32 ISP_Wraper_deinit(void);
S32 ISP_Wraper_init(void);

#endif
