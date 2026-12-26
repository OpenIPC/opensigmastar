#ifndef _MI_IQSERVER_H
#define _MI_IQSERVER_H

#include "mi_iqserver_datatype.h"

#define IRQSERVER_MAJOR_VERSION 2
#define IRQSERVER_SUB_VERSION 3
#define MACRO_TO_STR(macro) #macro
#define IRQSERVER_VERSION_STR(major, sub) \
    ((sub) >= 100 ? "mi_irqserver_version_" MACRO_TO_STR(major) "." MACRO_TO_STR(sub) \
     : (sub) >= 10 ? "mi_irqserver_version_" MACRO_TO_STR(major) ".0" MACRO_TO_STR(sub) \
                   : "mi_irqserver_version_" MACRO_TO_STR(major) ".00" MACRO_TO_STR(sub))
#define MI_IRQSERVER_API_VERSION IRQSERVER_VERSION_STR(IRQSERVER_MAJOR_VERSION, IRQSERVER_SUB_VERSION)
#define MI_API_PUBLIC __attribute ((visibility ("default")))

#ifdef __cplusplus
extern "C" {
#endif

MI_API_PUBLIC MI_S32 MI_IQSERVER_SetProtocol(MI_IQSERVER_ProtocolType_e type);
MI_API_PUBLIC MI_S32 MI_IQSERVER_Open(void);
MI_API_PUBLIC MI_S32 MI_IQSERVER_SetDataPath(char *path);
MI_API_PUBLIC MI_S32 MI_IQSERVER_SetCustFunc(MI_S32 (*func)(MI_U16, MI_U32, MI_U8 *));
MI_API_PUBLIC MI_S32 MI_IQSERVER_Close(void);
MI_API_PUBLIC MI_S32 MI_IQSERVER_SetCmdData(MI_IQSERVER_CMD_TYPE_e type, void *data, MI_U32 len);
MI_API_PUBLIC MI_S32 MI_IQSERVER_PutBuf(void *data, MI_S32 len);
MI_API_PUBLIC MI_S32 MI_IQSERVER_GetBuf(void *data, MI_S32 len);

#ifdef __cplusplus
}
#endif

#endif
