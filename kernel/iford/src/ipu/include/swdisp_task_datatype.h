#ifndef _INTERFACE_INCLUDE_IPU_SWDISP_TASK_DATATYPE_H_
#define _INTERFACE_INCLUDE_IPU_SWDISP_TASK_DATATYPE_H_

#include "ipu_std_datatype.h"

typedef uint32_t SGS_U32;

typedef int32_t SGS_S32;

typedef int16_t SGS_S16;

typedef uint16_t SGS_U16;

typedef uint8_t SGS_U8;

typedef unsigned char SGS_BOOL;

typedef int64_t SGS_S64;

typedef enum
{
    E_SWDISP_FUNC_SUCCESS = 0,
    E_SWDISP_FUNC_UNREGISTER = 1,
    E_SWDISP_FUNC_UNFINDTASKID = 2,
    E_SWDISP_FUNC_INVALIDPARAM = 4,
    E_SWDISP_FUNC_UNEXPECTED = 8,
} EN_SWDISP_FUNC_STATUS;

typedef EN_SWDISP_FUNC_STATUS (*pFnSwDispFunc)(unsigned char, void *);

#endif
