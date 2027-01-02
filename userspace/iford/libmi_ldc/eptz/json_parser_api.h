#ifndef _JSON_PARSER_API_H_
#define _JSON_PARSER_API_H_

#include "cjson.h"
#include "mi_eptz_linux.h"

int MI_LDC_ParseJsonChnParam(void *pConfigAddr, mi_eptz_para **pptconfig_para, CJSON_HANDLE *pcjson_handle);

CJSON_HANDLE MI_LDC_ParseJsonChnParam_mulview(void *pConfigAddr);

int multiview_check_param(mi_eptz_para *ptconfig_para);

int MI_LDC_FillJsonChnParam(CJSON_HANDLE cjson_handle, int view_index, mi_eptz_para **pptconfig_para);

int MI_LDC_GetJsonChnNum(CJSON_HANDLE cjson_handle);

int MI_LDC_GetJsonScreenUpdate(CJSON_HANDLE cjson_handle);

int MI_LDC_GetJsonViewUpdate(CJSON_HANDLE cjson_handle, int view_index);

void MI_LDC_ReleaseJsonChnParam(CJSON_HANDLE cjson_handle);

#endif
