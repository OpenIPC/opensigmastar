#ifndef _MI_SYSCFG_H_
#define _MI_SYSCFG_H_


MI_BOOL MI_SYSCFG_GetMmapInfo(const char *name, const MI_SYSCFG_MmapInfo_t **ppstMmap);

PanelInfo_t *MI_SYSCFG_GetPanelInfo(MAPI_APIPNL_LINK_TYPE eIntfType, EN_DISPLAYTIMING_RES_TYPE eTiming);

#endif
