#ifndef _MI_AQSERVER_H
#define _MI_AQSERVER_H

#include "mi_common.h"
#include "mi_aqserver_datatype.h"

#ifdef __cplusplus
extern "C" {
#endif

MI_S32 MI_AQServer_Open(void);
MI_S32 MI_AQServer_Close(void);
MI_S32 MI_AQServer_SetDataPath(const char *path);
MI_S32 MI_AQServer_SetHandle(MI_AQ_HandleAttr_t *pHandleInfo);

#ifdef __cplusplus
}
#endif

#endif
