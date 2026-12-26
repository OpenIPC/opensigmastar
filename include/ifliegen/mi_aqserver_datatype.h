#ifndef __MI_AQ_DATATYPE_H__
#define __MI_AQ_DATATYPE_H__

#include "mi_common_datatype.h"

typedef enum
{
    E_MI_AQ_HANDLE_ANR,
    E_MI_AQ_HANDLE_AGC,
    E_MI_AQ_HANDLE_EQ,
    E_MI_AQ_HANDLE_APC,
    E_MI_AQ_HANDLE_AEC,
    E_MI_AQ_HANDLE_DH,
    E_MI_AQ_HANDLE_BF,
} MI_AQ_HANDLE_TYPE_e;

typedef struct MI_AQ_HandleAttr_s
{
    void *handle;
    MI_U32 id;
    MI_AQ_HANDLE_TYPE_e type;
} MI_AQ_HandleAttr_t;

#endif
