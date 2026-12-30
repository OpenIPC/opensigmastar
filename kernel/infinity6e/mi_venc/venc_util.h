#ifndef _VENC_UTIL_H_
#define _VENC_UTIL_H_

#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"

struct MI_VENC_Utilization_s;

typedef struct MI_VENC_Utilization_s MI_VENC_Utilization_t;

typedef void (*MI_VENC_UtilizationReportFunc)(MI_VENC_Utilization_t *, void *);

struct MI_VENC_Utilization_s
{
    struct
    {
        MI_U32 u32ReportCnt;
        MI_U32 u32ReportTime;
        MI_VENC_UtilizationReportFunc pfnReport;
        void *pUser;
    } cfg;
    struct
    {
        CamOsTimespec_t stTimeReset;
        CamOsTimespec_t stTimeStart[3];
        MI_U64 au64SumDiff[3];
        CamOsTimespec_t stTimeEnd[3];
        MI_U64 u64MinDiff[3];
        MI_U64 u64MaxDiff[3];
        MI_BOOL bStart[3];
        MI_U64 u64TimeSum;
        MI_U32 u32DiffUs;
        MI_U32 u32ValueSum;
        MI_U32 u32Cnt;
        MI_BOOL bRestart;
    } d;
};

void mi_venc_InitSw(MI_VENC_Utilization_t *pstUtil, MI_U32 u32ReportCnt, MI_U32 u32ReportTime, MI_VENC_UtilizationReportFunc pfnReportFunc, void *pUser);

void mi_venc_RecSwStart(MI_VENC_Utilization_t *pstUtil, MI_U32 u32StartIdx);

MI_BOOL mi_venc_RecSwEnd(MI_VENC_Utilization_t *pstUtil, MI_U32 u32EndIdx, MI_U32 u32Value);

#endif
