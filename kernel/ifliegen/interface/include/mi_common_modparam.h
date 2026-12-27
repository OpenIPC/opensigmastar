#ifndef _MI_COMMON_MODPARAM_H_
#define _MI_COMMON_MODPARAM_H_

#include "mi_common_internal.h"

int MI_COMMON_MODPARAM_Init(void);

void MI_COMMON_MODPARAM_DeInit(void);

void MI_COMMON_MODPARAM_GETVALUE(const char *pModuleId, const char *pname, MI_COMMON_ModParamType_e eType, void *pval);
void MI_COMMON_MODPARAM_GETSTRING(const char *pModuleId, const char *pname, MI_U16 u16Size, void *pval);
void MI_COMMON_MODPARAM_GETARRAY(const char *pModuleId, const char *pname, MI_COMMON_ModParamType_e eType, MI_U16 u16Size, void *pval, MI_U32 *p32RealSize);

#endif
