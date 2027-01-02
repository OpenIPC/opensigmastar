#ifndef _MI_SYSCFG_H_
#define _MI_SYSCFG_H_

#include "mi_common_datatype.h"
#include "mi_syscfg_datatype.h"

MI_BOOL MI_SYSCFG_GetMmapInfo(const char *name, const MI_SYSCFG_MmapInfo_t **ppstMmap);

MI_BOOL MI_SYSCFG_GetMemoryInfo(const MI_SYSCFG_MemoryInfo_t **ppstMem);

PanelInfo_t *MI_SYSCFG_GetPanelInfo(MAPI_PNL_INTF_TYPE eIntfType, EN_DISPLAYTIMING_RES_TYPE eTiming);

void MI_SYSCFG_SetupIniLoader(void);

void MI_SYSCFG_ReleaseIniLoader(void);

void MI_SYSCFG_SetupMmapLoader(void);

void MI_SYSCFG_MmapLoaderExit(void);

void MI_SYSCFG_InitCmdqMmapInfo(void);

void MI_SYSCFG_ExitCmdqMmapInfo(void);

#endif
