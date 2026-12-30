#ifndef _MI_IQSERVER_H
#define _MI_IQSERVER_H

#include "mi_iqserver_datatype.h"

#define IRQSERVER_MAJOR_VERSION 2
#define IRQSERVER_SUB_VERSION 3
#define MACRO_TO_STR(macro) #macro
#define IRQSERVER_VERSION_STR(major_version,sub_version) ({char *tmp = sub_version/100 ? "mi_irqserver_version_" MACRO_TO_STR(major_version)"." MACRO_TO_STR(sub_version) : sub_version/10 ? "mi_irqserver_version_" MACRO_TO_STR(major_version)".0" MACRO_TO_STR(sub_version) : "mi_irqserver_version_" MACRO_TO_STR(major_version)".00" MACRO_TO_STR(sub_version);tmp;})
#define MI_IRQSERVER_API_VERSION IRQSERVER_VERSION_STR(IRQSERVER_MAJOR_VERSION,IRQSERVER_SUB_VERSION)

#ifdef __cplusplus
extern "C" {
#endif

MI_S32 MI_IQSERVER_Open(MI_U16 width, MI_U16 height, MI_S32 vpeChn);

MI_S32 MI_IQSERVER_SetDataPath(char *path);

MI_S32 MI_IQSERVER_SetCustFunc(MI_S32(*func)(MI_U16 data_type, MI_U32 length, MI_U8 *data));

MI_S32 MI_IQSERVER_Close(void);

#ifdef __cplusplus
}
#endif

#endif
