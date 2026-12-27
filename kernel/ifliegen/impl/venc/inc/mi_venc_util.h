#ifndef _MI_VENC_UTIL_H_
#define _MI_VENC_UTIL_H_

typedef struct MI_VENC_UTIL_Info_s MI_VENC_UTIL_Info_t;

#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"

typedef struct MI_VENC_UTIL_Info_s MI_VENC_UTIL_Info_t;

typedef void (*MI_VENC_UTIL_REPORT_FUNC)(MI_VENC_UTIL_Info_t *, void *);

struct MI_VENC_UTIL_Info_s
{
    struct
    {
        MI_U32 u32ReportCnt;
        MI_U32 u32ReportTime;
        MI_VENC_UTIL_REPORT_FUNC pfnReport;
        void *pUser;
    } cfg;
    struct
    {
        CamOsTimespec_t stTimeReset;
        CamOsTimespec_t stTimeEnd;
        MI_U64 u64TimeSum;
        MI_U32 u32DiffUs;
        MI_U64 u64ValueSum;
        MI_U32 u32Cnt;
    } d;
};

void MI_VENC_UTIL_InitSw(MI_VENC_UTIL_Info_t *pstUtil, MI_U32 u32ReportCnt, MI_U32 u32ReportTime, MI_VENC_UTIL_REPORT_FUNC pfnReportFunc, void *pUser);

MI_BOOL MI_VENC_UTIL_RecSw(MI_VENC_UTIL_Info_t *pstUtil, MI_U32 u32EndIdx, MI_U32 u32Value);

#endif
