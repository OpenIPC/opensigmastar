#ifndef _IMPL_VENC_INC_VENC_UTIL_H_
#define _IMPL_VENC_INC_VENC_UTIL_H_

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
        CamOsTimespec_t stTimeEnd;
        MI_U64 u64TimeSum;
        MI_U32 u32DiffUs;
        MI_U64 u64ValueSum;
        MI_U32 u32Cnt;
    } d;
};

void mi_venc_ResetSw(MI_VENC_Utilization_t *pstUtil);

void mi_venc_InitSw(MI_VENC_Utilization_t *pstUtil, MI_U32 u32ReportCnt, MI_U32 u32ReportTime, MI_VENC_UtilizationReportFunc pfnReportFunc, void *pUser);

MI_BOOL mi_venc_RecSw(MI_VENC_Utilization_t *pstUtil, MI_U32 u32EndIdx, MI_U32 u32Value);

#endif
