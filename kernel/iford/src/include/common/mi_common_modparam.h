#ifndef _INTERFACE_INCLUDE_COMMON_MI_COMMON_MODPARAM_H_
#define _INTERFACE_INCLUDE_COMMON_MI_COMMON_MODPARAM_H_

#include "internal/kernel/mi_common_internal.h"
#include "common/cjson.h"
#include "mi_common_datatype.h"

int mi_common_ModParamInit(void);

void mi_common_ModParamDeInit(void);

cJSON *mi_common_ModParamGetCjsonObjectItem(const char *pModuleId, const char *pname);

void MI_COMMON_MODPARAM_GETVALUE(const char *pModuleId, const char *pname, MI_COMMON_ModParamType_e eType, void *pval);

void MI_COMMON_MODPARAM_GETSTRING(const char *pModuleId, const char *pname, MI_U16 u16Size, void *pval);

void MI_COMMON_MODPARAM_GETARRAY(const char *pModuleId, const char *pname, MI_COMMON_ModParamType_e eType, MI_U16 u16Size, void *pval, MI_U32 *p32RealSize);

#endif
