#ifndef _INTERFACE_INCLUDE_SCL_MI_SCL_INTERNAL_DATATYPE_H_
#define _INTERFACE_INCLUDE_SCL_MI_SCL_INTERNAL_DATATYPE_H_

#include "../sys/mi_sys_internal.h"
#include "mi_common_datatype.h"
#include "mi_scl_datatype.h"
#include "mi_sys_datatype.h"

struct mi_scl_DirectBuff_s
{
    MI_SYS_BufDataType_e eBufType;
    union
    {
        MI_SCL_DirectBuf_t stFrameData;
        MI_SYS_FbcData_t stFbcData;
    };
};

typedef struct mi_scl_DirectBuff_s mi_scl_DirectBuff_t;

struct mi_scl_StretchBufParam_s
{
    MI_SYS_WindowRect_t stCropWinRect;
    MI_SYS_FrameTileMode_e eTileMode;
};

typedef struct mi_scl_StretchBufParam_s mi_scl_StretchBufParam_t;

typedef MI_S32 (*MI_SCL_STRETCH_BUFF_CB_FUNC)(MI_SCL_DirectBuf_t *, mi_sys_TaskStatus_e, void *);

#endif
