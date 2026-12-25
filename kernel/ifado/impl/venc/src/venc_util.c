#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "../../../interface/include/internal/kernel/mi_common_internal.h"
#include "mi_sys_datatype.h"
#include "../inc/venc_util.h"

void mi_venc_ResetSw(MI_VENC_Utilization_t *pstUtil)
{
    if (pstUtil)
    {
        CamOsMemset(&pstUtil->d, 0, sizeof(pstUtil->d));
        CamOsGetMonotonicTime(&pstUtil->d.stTimeReset);
    }
}

void mi_venc_InitSw(MI_VENC_Utilization_t *pstUtil, MI_U32 u32ReportCnt, MI_U32 u32ReportTime, MI_VENC_UtilizationReportFunc pfnReportFunc, void *pUser)
{
    if (!pstUtil)
        return;
    CamOsMemset(pstUtil, 0, sizeof(MI_VENC_Utilization_t));
    pstUtil->cfg.u32ReportCnt  = u32ReportCnt;
    pstUtil->cfg.u32ReportTime = u32ReportTime;
    pstUtil->cfg.pfnReport     = pfnReportFunc;
    pstUtil->cfg.pUser         = pUser;
    mi_venc_ResetSw(pstUtil);
}

MI_BOOL mi_venc_RecSw(MI_VENC_Utilization_t *pstUtil, MI_U32 u32EndIdx, MI_U32 u32Value)
{
    if (!pstUtil)
        return FALSE;
    CamOsGetMonotonicTime(&pstUtil->d.stTimeEnd);
    pstUtil->d.u32DiffUs = CamOsTimeDiff(&pstUtil->d.stTimeReset, &pstUtil->d.stTimeEnd, CAM_OS_TIME_DIFF_US);
    if (pstUtil->cfg.u32ReportTime && pstUtil->d.u32DiffUs >= pstUtil->cfg.u32ReportTime)
    {
        pstUtil->d.u64TimeSum = pstUtil->d.u32DiffUs;
        if (pstUtil->cfg.pfnReport)
            pstUtil->cfg.pfnReport(pstUtil, pstUtil->cfg.pUser);
        mi_venc_ResetSw(pstUtil);
    }
    pstUtil->d.u64ValueSum += u32Value;
    if (u32EndIdx == 0)
        pstUtil->d.u32Cnt++;
    return FALSE;
}
