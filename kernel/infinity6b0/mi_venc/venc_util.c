#include "cam_os_wrapper.h"
#include "cam_os_util_list.h"
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/string.h>
#include <linux/slab.h>
#include <linux/fs.h>
#include <linux/uaccess.h>
#include <linux/jiffies.h>
#include <linux/interrupt.h>
#include <linux/seq_file.h>
#include "mi_common_datatype.h"
#include "venc_util.h"
#include "mi_sys_debug.h"

#define MI_VENC_SW_IDX_NUM 3

void mi_venc_InitSw(MI_VENC_Utilization_t *pstUtil, MI_U32 u32ReportCnt, MI_U32 u32ReportTime, MI_VENC_UtilizationReportFunc pfnReportFunc, void *pUser);
noinline void mi_venc_ResetSw(MI_VENC_Utilization_t *pstUtil);
void mi_venc_RecSwStart(MI_VENC_Utilization_t *pstUtil, MI_U32 u32StartIdx);
MI_BOOL mi_venc_RecSwEnd(MI_VENC_Utilization_t *pstUtil, MI_U32 u32EndIdx, MI_U32 u32Value);
void mi_venc_PrintHex(char *title, void *buf, int num);

void mi_venc_InitSw(MI_VENC_Utilization_t *pstUtil, MI_U32 u32ReportCnt, MI_U32 u32ReportTime, MI_VENC_UtilizationReportFunc pfnReportFunc, void *pUser)
{
    if (pstUtil)
    {
        memset(pstUtil, 0, sizeof(*pstUtil));
        pstUtil->cfg.u32ReportCnt = u32ReportCnt;
        pstUtil->cfg.u32ReportTime = u32ReportTime;
        pstUtil->cfg.pfnReport = pfnReportFunc;
        pstUtil->cfg.pUser = pUser;
        pstUtil->d.bRestart = 1;
    }
}

noinline void mi_venc_ResetSw(MI_VENC_Utilization_t *pstUtil)
{
    int i;

    if (pstUtil)
    {
        memset(&pstUtil->d, 0, sizeof(pstUtil->d));
        for (i = 0; i < MI_VENC_SW_IDX_NUM; i++)
            pstUtil->d.u64MinDiff[i] = (MI_U64)-1;
        pstUtil->d.bRestart = 1;
    }
}

void mi_venc_RecSwStart(MI_VENC_Utilization_t *pstUtil, MI_U32 u32StartIdx)
{
    if (pstUtil && u32StartIdx < MI_VENC_SW_IDX_NUM)
    {
        if (pstUtil->d.bRestart)
        {
            mi_venc_ResetSw(pstUtil);
            pstUtil->d.bRestart = 0;
            CamOsGetMonotonicTime(&pstUtil->d.stTimeReset);
        }
        CamOsGetMonotonicTime(&pstUtil->d.stTimeStart[u32StartIdx]);
        pstUtil->d.bStart[u32StartIdx] = 1;
    }
}

MI_BOOL mi_venc_RecSwEnd(MI_VENC_Utilization_t *pstUtil, MI_U32 u32EndIdx, MI_U32 u32Value)
{
    MI_U64 u64TimeDiff;
    MI_BOOL bStart;
    MI_U32 u32Temp;

    if (!pstUtil || u32EndIdx >= MI_VENC_SW_IDX_NUM)
        return 0;

    bStart = pstUtil->d.bStart[u32EndIdx];
    if (!bStart)
        return 0;

    CamOsGetMonotonicTime(&pstUtil->d.stTimeEnd[u32EndIdx]);
    pstUtil->d.u32DiffUs = CamOsTimeDiff(&pstUtil->d.stTimeReset, &pstUtil->d.stTimeEnd[u32EndIdx], CAM_OS_TIME_DIFF_US);
    u32Temp = pstUtil->d.u32ValueSum;
    pstUtil->d.u32ValueSum += u32Value;
    if (pstUtil->d.u32ValueSum < u32Temp)
        CamOsPrintf("Stop watch value overflows\n");
    if (u32EndIdx == 0)
        pstUtil->d.u32Cnt++;

    u64TimeDiff = CamOsTimeDiff(&pstUtil->d.stTimeStart[u32EndIdx], &pstUtil->d.stTimeEnd[u32EndIdx], CAM_OS_TIME_DIFF_US);
    pstUtil->d.au64SumDiff[u32EndIdx] += u64TimeDiff;
    if (u64TimeDiff < pstUtil->d.u64MinDiff[u32EndIdx])
        pstUtil->d.u64MinDiff[u32EndIdx] = u64TimeDiff;
    if (u64TimeDiff > pstUtil->d.u64MaxDiff[u32EndIdx])
        pstUtil->d.u64MaxDiff[u32EndIdx] = u64TimeDiff;

    if (u32EndIdx == MI_VENC_SW_IDX_NUM - 1 || !pstUtil->d.au64SumDiff[u32EndIdx + 1])
    {
        MI_BOOL bByTime = pstUtil->cfg.u32ReportTime && pstUtil->d.u32DiffUs >= pstUtil->cfg.u32ReportTime;

        if (bByTime || (pstUtil->cfg.u32ReportCnt && pstUtil->d.u32Cnt >= pstUtil->cfg.u32ReportCnt))
        {
            if (bByTime)
            {
                pstUtil->d.u32ValueSum -= u32Value;
                pstUtil->d.u32Cnt--;
            }
            pstUtil->d.u64TimeSum = CamOsTimeDiff(&pstUtil->d.stTimeReset, &pstUtil->d.stTimeEnd[u32EndIdx], CAM_OS_TIME_DIFF_US);
            if (pstUtil->cfg.pfnReport)
                pstUtil->cfg.pfnReport(pstUtil, pstUtil->cfg.pUser);
            pstUtil->d.bRestart = 1;
        }
    }

    pstUtil->d.bStart[u32EndIdx] = 0;
    return bStart;
}

void mi_venc_PrintHex(char *title, void *buf, int num)
{
    unsigned int i;
    char *data = (char *)buf;

    CamOsPrintf("%s\nOffset(h) \n00 01 02 03 04 05 06 07 08 09 0A 0B 0C 0D 0E 0F\n"
                "----------------------------------------------------------",
                title);
    for (i = 0; (int)i < num; i++)
    {
        if (i % 16 == 15)
            CamOsPrintf("\n");
        CamOsPrintf("%02X ", data[i]);
    }
    CamOsPrintf("\n");
}
