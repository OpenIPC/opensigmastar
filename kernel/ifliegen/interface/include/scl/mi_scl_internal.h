#ifndef _MI_SCL_INTERNAL_H_
#define _MI_SCL_INTERNAL_H_

typedef struct MI_SCL_DirectBuf_s MI_SCL_DirectBuf_t;

#include "mi_common_datatype.h"
#include "mi_scl_datatype.h"
#include "mi_sys_internal.h"

typedef MI_S32 (*MI_SCL_STRETCH_BUFF_CB_FUNC)(MI_SCL_DirectBuf_t *, mi_sys_TaskStatus_e, void *);

#endif
