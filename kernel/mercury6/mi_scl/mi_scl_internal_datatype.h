#ifndef _MI_SCL_INTERNAL_DATATYPE_H_
#define _MI_SCL_INTERNAL_DATATYPE_H_

#include "mi_common_datatype.h"
#include "mi_scl_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_sys_internal.h"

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

typedef MI_S32 (*MI_SCL_StretchBuffCB_FUNC)(MI_SCL_DirectBuf_t *, mi_sys_TaskStatus_e);

#endif
