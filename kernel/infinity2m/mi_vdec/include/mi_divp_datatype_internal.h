#ifndef _MI_DIVP_DATATYPE_INTERNAL_H_
#define _MI_DIVP_DATATYPE_INTERNAL_H_

#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"

struct DIVP_Scaling_Task_s;
typedef int (*finish_notifier_fn_t)(struct DIVP_Scaling_Task_s *, MI_BOOL);

struct DIVP_Scaling_Task_s
{
    MI_SYS_FrameData_t srcFrameData;
    MI_SYS_FrameData_t dstFrameData;
    MI_SYS_WindowRect_t stSrcCrop;
    void *pcallerPrivateData;
    MI_BOOL bFinished;
    unsigned int : 24;
    finish_notifier_fn_t finish_notifier_call;
} __attribute__((packed, aligned(4)));

typedef struct DIVP_Scaling_Task_s DIVP_Scaling_Task_t;

MI_S32 mi_divp_EnqueueSclTask(DIVP_Scaling_Task_t *pstTask);

#endif
