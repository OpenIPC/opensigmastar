#ifndef _MI_IQSERVER_H_
#define _MI_IQSERVER_H_

#include "mi_common_datatype.h"

#define MI_IQSERVER_OK 0
#define MI_ERR_IQSERVER_FAIL 1
#define MI_ERR_IQSERVER_NULL_PTR 2

MI_S32 MI_IQSERVER_SetCustFunc(MI_S32 (*func)(MI_U16, MI_U32, MI_U8 *));
MI_S32 MI_IQSERVER_SetDataPath(char *path);
MI_S32 MI_IQSERVER_Open(void);
MI_S32 MI_IQSERVER_Close(void);

#endif
