#include <linux/string.h>
#include "cam_os_wrapper.h"
#include "cam_os_util_list.h"
#include "cam_proc_wrapper.h"
#include "mi_common_datatype.h"
#include "internal/kernel/mi_common_internal.h"
#include "internal/kernel/mi_device.h"
#include "internal/kernel/mi_print.h"
#include "mi_sys_datatype.h"
#include "sys/mi_sys_internal_rel.h"
#include "sys/mi_sys_internal.h"
#include "venc/mi_venc_internal.h"
#include "mi_venc_datatype.h"
#include "mi_venc_impl.h"
#include "mi_venc_core.h"
#include "mi_venc_drvcfg.h"
#include "mi_venc_debug.h"
#include "inc/file_access.h"
#include "inc/mi_venc_modparam.h"
#include "hal_common/drv/pub/mi_venc_wrapper.h"
#include "hal_common/drv/pub/mi_jpe_wrapper.h"
#include "mi_venc_log.h"

#ifndef MIN
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#endif
#ifndef MAX
#define MAX(a, b) ((a) < (b) ? (b) : (a))
#endif

static MS_U32 g_u32CtxInfoFlag;
static MI_VENC_DEBUG_ModuleParam_t *gp_stVencModuleParam;
static CamProcEntry_t *              g_pRootHalVencDir;

static void _MI_VENC_DEBUG_InitStatTimeIntvl(MI_VENC_DEBUG_StatTimeInfo_t *pstStatTimeIntvl)
{
    CamOsMemset(pstStatTimeIntvl, 0, sizeof(MI_VENC_DEBUG_StatTimeInfo_t));
    pstStatTimeIntvl->u64MinTimeInUS = -1;
}

void _MI_VENC_DEBUG_SetProcfsOps(MI_VENC_DEBUG_ProcfsOps_t *pstProcfsOps)
{
    pstProcfsOps->mi_venc_impl_ModuleParamInit = MI_VENC_MODPARAM_Init;
    pstProcfsOps->mi_venc_impl_ModuleParamGetHandle = MI_VENC_MODPARAM_GetHandle;
    pstProcfsOps->mi_venc_impl_IsH26xDevice = MI_VENC_CORE_IsH26xDevice;
    pstProcfsOps->mi_venc_impl_MapMemToFile = _MI_VENC_MapMemToFile;
    pstProcfsOps->mi_venc_impl_GetParamRcAdvance = MI_VENC_IMPL_GetParamRcAdvance;
    pstProcfsOps->mi_jpe_wrapper_GetParamRc = NULL;
    pstProcfsOps->VencProcShowExlog = MI_VENC_Wrapper_Venc50ProcShowExlog;
    pstProcfsOps->VencProcWriteRamlog = MI_VENC_Wrapper_Venc50ProcWriteRamlog;
    pstProcfsOps->VencProcWriteRclog = MI_VENC_Wrapper_Venc50ProcWriteRclog;
    pstProcfsOps->VencProcShowLogCtrl = MI_VENC_Wrapper_Venc50ProcShowLogCtl;
    pstProcfsOps->VencProcWriteLogCtrl = MI_VENC_Wrapper_Venc50ProcWriteLogCtl;
    pstProcfsOps->VencSetParams = MI_VENC_IMPL_SetParams;
    pstProcfsOps->VencGetParams = MI_VENC_IMPL_GetParams;
}

void *MI_VENC_DEBUG_InitProcfsParam(void)
{
    if (gp_stVencModuleParam)
    {
        gp_stVencModuleParam->u32InitCnt++;
        return gp_stVencModuleParam;
    }

    gp_stVencModuleParam = CamOsMemAlloc(sizeof(MI_VENC_DEBUG_ModuleParam_t));
    if (!gp_stVencModuleParam)
    {
        DBG_ERR(0x65, "Alloc venc procfs param buffer failed\n");
        return NULL;
    }
    CamOsMemset(gp_stVencModuleParam, 0, sizeof(MI_VENC_DEBUG_ModuleParam_t));
    gp_stVencModuleParam->pstVencModuleRes = MI_VENC_CORE_GetModuleRes();
    gp_stVencModuleParam->pstVencProcfsOps = CamOsMemAlloc(sizeof(MI_VENC_DEBUG_ProcfsOps_t));
    if (!gp_stVencModuleParam->pstVencProcfsOps)
    {
        DBG_ERR(0x70, "Alloc pstVencProcfsOps buffer failed\n");
        CamOsMemRelease(gp_stVencModuleParam);
        gp_stVencModuleParam = NULL;
        return NULL;
    }
    _MI_VENC_DEBUG_SetProcfsOps(gp_stVencModuleParam->pstVencProcfsOps);
    gp_stVencModuleParam->u32InitCnt++;
    g_u32CtxInfoFlag = 0;
    return gp_stVencModuleParam;
}

void MI_VENC_DEBUG_DeInitProcfsParam(void)
{
    MI_VENC_DEBUG_ModuleParam_t *pMVar1;
    MI_VENC_DEBUG_DbgFsChnInfo_t *p0;
    MI_U32 MVar2;
    int iVar3;
    int iVar4;

    pMVar1 = gp_stVencModuleParam;
    MVar2 = gp_stVencModuleParam->u32InitCnt - 1;
    gp_stVencModuleParam->u32InitCnt = MVar2;
    if (MVar2 == 0)
    {
        if (pMVar1->pstVencProcfsOps != NULL)
        {
            CamOsMemRelease(pMVar1->pstVencProcfsOps);
            gp_stVencModuleParam->pstVencProcfsOps = NULL;
        }
        iVar3 = 0;
        do
        {
            if (gp_stVencModuleParam->pstDbgFsDevInfo[iVar3] != NULL)
            {
                CamOsMemRelease(gp_stVencModuleParam->pstDbgFsDevInfo[iVar3]);
                gp_stVencModuleParam->pstDbgFsDevInfo[iVar3] = NULL;
            }
            iVar4 = 0;
            do
            {
                p0 = gp_stVencModuleParam->pstDbgFsChnInfo[iVar3][iVar4];
                if (p0 != NULL)
                {
                    CamOsMemRelease(p0);
                    gp_stVencModuleParam->pstDbgFsChnInfo[iVar3][iVar4] = NULL;
                }
                iVar4 = iVar4 + 1;
            } while (iVar4 != 0x40);
            iVar3 = iVar3 + 1;
        } while (iVar3 != 10);
        if (gp_stVencModuleParam != NULL)
        {
            CamOsMemRelease(gp_stVencModuleParam);
            gp_stVencModuleParam = NULL;
        }
    }
}

static void _VencVcoreClkProcShow(CamProcSeqFile_t *m, void *v)
{
    MI_VENC_Wrapper_Venc50ProcShowVcoreClk((PROC_PRINT)CamProcSeqPrintf, m, v);
}

static void _VencVcoreClkProcWrite(char *u8Buf, int nLen, void *v)
{
    u32 u32Rate  = 0;
    u32 u32DevId = 0;

    if (!u8Buf)
    {
        DBG_ERR(0xda, "ParseClockString error with NULL params\n");
        return;
    }
    CamOsSscanf(u8Buf, "%u %u", &u32Rate, &u32DevId);
    MI_VENC_Wrapper_Venc50ProcWriteVcoreClk(u32DevId, u32Rate);
}

static void _VencRiscvClkProcShow(CamProcSeqFile_t *m, void *v)
{
    MI_VENC_Wrapper_Venc50ProcShowRiscvClk((PROC_PRINT)&CamProcSeqPrintf,m,v);
}

static void _VencRiscvClkProcWrite(char *u8Buf, int nLen, void *v)
{
    u32 u32Rate;
    u32 u32DevId;

    u32Rate = 0;
    u32DevId = 0;
    if (u8Buf == NULL)
    {
        DBG_ERR(242, "ParseClockString error with NULL params\n");
    }
    else
    {
        CamOsSscanf(u8Buf,"%u %u",&u32Rate,&u32DevId);
        MI_VENC_Wrapper_Venc50ProcWriteRiscvClk(u32DevId,u32Rate);
    }
}

static void _VencJpeClkProcShow(CamProcSeqFile_t *m, void *v)
{
    MI_VENC_Wrapper_ShowJpeClock((PROC_PRINT)CamProcSeqPrintf, m, v);
}

static void _VencJpeClkProcWrite(char *u8Buf, int nLen, void *v)
{
    u32 u32Rate  = 0;
    u32 u32DevId = 0;

    if (!u8Buf)
    {
        DBG_ERR(0x10c, "Clock NULL params\n");
        return;
    }
    CamOsSscanf(u8Buf, "%u %u", &u32Rate, &u32DevId);
    MI_VENC_Wrapper_SetJpeClock(u32DevId, u32Rate);
}

static void _VencShowDevInfo(CamProcSeqFile_t *m, void *v)
{
    _DrvVencProcShowDevInfo((PROC_PRINT)CamProcSeqPrintf, m, v);
    _DrvJpeProcShowDevInfo((PROC_PRINT)CamProcSeqPrintf, m, v);
}

static void _VencShowCtxInfo(CamProcSeqFile_t *m, void *v)
{
    _DrvVencProcShowCtxInfo((PROC_PRINT)CamProcSeqPrintf, m, v, g_u32CtxInfoFlag & 0xfffffff);
    _DrvJpeProcShowCtxInfo((PROC_PRINT)CamProcSeqPrintf, m, v, g_u32CtxInfoFlag >> 28);
}

static void _VencCtxInfoProcWrite(char *u8Buf, int nLen, void *v)
{
    if (!u8Buf)
    {
        DBG_ERR(0x12a, "CtxFlag NULL params\n");
        return;
    }
    CamOsSscanf(u8Buf, "%x", &g_u32CtxInfoFlag);
    CamOsPrintf("[%s %d]Flag:0x%x\n", __FUNCTION__, 0x12e, g_u32CtxInfoFlag);
}

void MI_VENC_Debug_InitProcFs(void)
{
    void (*UNRECOVERED_JUMPTABLE)(MI_ModuleId_e,  void *);
    void *pvVar1;

    g_pRootHalVencDir = MI_DEVICE_GetProcHalDir_Tag(2);
    if (g_pRootHalVencDir != NULL)
    {
        CamProcCreate("ven_clock",g_pRootHalVencDir,_VencVcoreClkProcShow,_VencVcoreClkProcWrite, NULL);
        CamProcCreate("ven_clock_2nd",g_pRootHalVencDir,_VencRiscvClkProcShow,_VencRiscvClkProcWrite, NULL);
        CamProcCreate("jpe_clock",g_pRootHalVencDir,_VencJpeClkProcShow,_VencJpeClkProcWrite,NULL );
        CamProcCreate("dev_info",g_pRootHalVencDir,_VencShowDevInfo,NULL,NULL);
        CamProcCreate("ctx_info",g_pRootHalVencDir,_VencShowCtxInfo,_VencCtxInfoProcWrite,NULL);
        pvVar1 = MI_VENC_DEBUG_InitProcfsParam();
        UNRECOVERED_JUMPTABLE = g_mi_sys_internal_apis.mi_sys_Debug_InitMod;
        if (pvVar1 != NULL)
        {
            pvVar1 = MI_VENC_DEBUG_InitProcfsParam();
            (*UNRECOVERED_JUMPTABLE)(E_MI_MODULE_ID_VENC,pvVar1);
            return;
        }
    }
}

void MI_VENC_Debug_DeinitProcFs(void)
{
    CamProcRemoveEntry("ven_clock",g_pRootHalVencDir);
    CamProcRemoveEntry("ven_clock_2nd",g_pRootHalVencDir);
    CamProcRemoveEntry("jpe_clock",g_pRootHalVencDir);
    CamProcRemoveEntry("dev_info",g_pRootHalVencDir);
    CamProcRemoveEntry("ctx_info",g_pRootHalVencDir);
    MI_VENC_DEBUG_DeInitProcfsParam();
}

void MI_VENC_DEBUG_AutoUpdateStatTimeIntvl(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_DEBUG_FlowId_e eFlowId)
{
    if (gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->bEnableFlowStat)
    {
        MI_VENC_DEBUG_StatTimeInfo_t *pstStatTimeIntvl =
            &gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->astFlowStatTimeIntvl[eFlowId];

        pstStatTimeIntvl->u64CurTimeInUS = mi_sys_get_boot_time_in_ns() / 1000;
        if (pstStatTimeIntvl->u64CurTimeInUS > pstStatTimeIntvl->u64PreTimeInUS && pstStatTimeIntvl->u64PreTimeInUS)
        {
            pstStatTimeIntvl->u64DiffTimeInUS = pstStatTimeIntvl->u64CurTimeInUS - pstStatTimeIntvl->u64PreTimeInUS;
            pstStatTimeIntvl->u64MinTimeInUS  = MIN(pstStatTimeIntvl->u64DiffTimeInUS, pstStatTimeIntvl->u64MinTimeInUS);
            pstStatTimeIntvl->u64MaxTimeInUS  = MAX(pstStatTimeIntvl->u64DiffTimeInUS, pstStatTimeIntvl->u64MaxTimeInUS);
            pstStatTimeIntvl->u64SumTimeInUS += pstStatTimeIntvl->u64DiffTimeInUS;
            pstStatTimeIntvl->u64StatCnt++;
            pstStatTimeIntvl->u64AvgTimeInUS = pstStatTimeIntvl->u64SumTimeInUS / pstStatTimeIntvl->u64StatCnt;
        }
        pstStatTimeIntvl->u64PreTimeInUS = pstStatTimeIntvl->u64CurTimeInUS;
    }
}

void MI_VENC_DEBUG_StartRecordStatTimeIntvl(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_DEBUG_FlowId_e eFlowId)
{
    MI_VENC_DEBUG_StatTimeInfo_t *pstStatTimeIntvl;
    MI_BOOL                       bEnableTimeStat;

    if (eFlowId != E_MI_VENC_FLOW_ID_ENQUEUE_TO_ISR)
    {
        pstStatTimeIntvl = &gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->astFlowStatTimeIntvl[eFlowId];
        bEnableTimeStat  = gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->bEnableFlowStat;
    }
    else
    {
        pstStatTimeIntvl = &gp_stVencModuleParam->pstDbgFsDevInfo[VeDev]->stFlowStatTimeIntvl;
        bEnableTimeStat  = gp_stVencModuleParam->pstDbgFsDevInfo[VeDev]->bEnableFlowStat;
    }
    if (pstStatTimeIntvl && bEnableTimeStat)
    {
        pstStatTimeIntvl->u64PreTimeInUS = mi_sys_get_boot_time_in_ns() / 1000;
        pstStatTimeIntvl->bStartRecord   = TRUE;
    }
}

void MI_VENC_DEBUG_EndRecordStatTimeIntvl(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_DEBUG_FlowId_e eFlowId)
{
    MI_VENC_DEBUG_StatTimeInfo_t *pstStatTimeIntvl;
    MI_BOOL                       bEnableTimeStat;

    if (eFlowId != E_MI_VENC_FLOW_ID_ENQUEUE_TO_ISR)
    {
        pstStatTimeIntvl = &gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->astFlowStatTimeIntvl[eFlowId];
        bEnableTimeStat  = gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->bEnableFlowStat
                          && gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->astFlowStatTimeIntvl[eFlowId].bStartRecord;
    }
    else
    {
        pstStatTimeIntvl = &gp_stVencModuleParam->pstDbgFsDevInfo[VeDev]->stFlowStatTimeIntvl;
        bEnableTimeStat  = gp_stVencModuleParam->pstDbgFsDevInfo[VeDev]->bEnableFlowStat
                          && gp_stVencModuleParam->pstDbgFsDevInfo[VeDev]->stFlowStatTimeIntvl.bStartRecord;
    }
    if (pstStatTimeIntvl && bEnableTimeStat)
    {
        pstStatTimeIntvl->u64CurTimeInUS = mi_sys_get_boot_time_in_ns() / 1000;
        if (pstStatTimeIntvl->u64CurTimeInUS > pstStatTimeIntvl->u64PreTimeInUS && pstStatTimeIntvl->u64PreTimeInUS)
        {
            pstStatTimeIntvl->u64DiffTimeInUS = pstStatTimeIntvl->u64CurTimeInUS - pstStatTimeIntvl->u64PreTimeInUS;
            pstStatTimeIntvl->u64MinTimeInUS  = MIN(pstStatTimeIntvl->u64DiffTimeInUS, pstStatTimeIntvl->u64MinTimeInUS);
            pstStatTimeIntvl->u64MaxTimeInUS  = MAX(pstStatTimeIntvl->u64DiffTimeInUS, pstStatTimeIntvl->u64MaxTimeInUS);
            pstStatTimeIntvl->u64SumTimeInUS += pstStatTimeIntvl->u64DiffTimeInUS;
            pstStatTimeIntvl->u64StatCnt++;
            pstStatTimeIntvl->u64AvgTimeInUS = pstStatTimeIntvl->u64SumTimeInUS / pstStatTimeIntvl->u64StatCnt;
        }
        pstStatTimeIntvl->bStartRecord = FALSE;
    }
}

void MI_VENC_DEBUG_UpdateStatTimeInfo(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_IMPL_CHNOPS_e eOps, MI_U32 u32PipelinelatencyInUS)
{
    u32 uVar1;
    int iVar2;
    int iVar3;
    int iVar4;
    int iVar5;
    MI_VENC_DEBUG_DbgFsChnInfo_t *pMVar6;
    MI_BOOL bVar7;
    u64 uVar8;

    if ((eOps == E_MI_VENC_CHNOPS_GET_STREAM) && ((u32)VeChn < 0x40))
    {
        pMVar6 = gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn];
        uVar1 = (u32)pMVar6->astContentPipeDelayInUS[0].u64MinTimeInUS;
        iVar3 = *(int *)((int)&pMVar6->astContentPipeDelayInUS[0].u64MinTimeInUS + 4);
        *(MI_U32 *)&pMVar6->astContentPipeDelayInUS[0].u64DiffTimeInUS = u32PipelinelatencyInUS;
        *(u32 *)((int)&pMVar6->astContentPipeDelayInUS[0].u64DiffTimeInUS + 4) = 0;
        bVar7 = iVar3 == 0;
        if (iVar3 == 0)
            bVar7 = uVar1 <= u32PipelinelatencyInUS;
        if (!bVar7)
        {
            iVar3 = 0;
            uVar1 = u32PipelinelatencyInUS;
        }
        *(u32 *)&pMVar6->astContentPipeDelayInUS[0].u64MinTimeInUS = uVar1;
        *(int *)((int)&pMVar6->astContentPipeDelayInUS[0].u64MinTimeInUS + 4) = iVar3;
        uVar1 = (u32)pMVar6->astContentPipeDelayInUS[0].u64MaxTimeInUS;
        iVar3 = *(int *)((int)&pMVar6->astContentPipeDelayInUS[0].u64MaxTimeInUS + 4);
        if (iVar3 == 0 && uVar1 < u32PipelinelatencyInUS)
        {
            iVar3 = 0;
            uVar1 = u32PipelinelatencyInUS;
        }
        *(u32 *)&pMVar6->astContentPipeDelayInUS[0].u64MaxTimeInUS = uVar1;
        *(int *)((int)&pMVar6->astContentPipeDelayInUS[0].u64MaxTimeInUS + 4) = iVar3;
        uVar1 = (u32)pMVar6->astContentPipeDelayInUS[0].u64SumTimeInUS;
        iVar2 = u32PipelinelatencyInUS + uVar1;
        iVar3 = *(int *)((int)&pMVar6->astContentPipeDelayInUS[0].u64SumTimeInUS + 4) + (u32)((u32)(u32PipelinelatencyInUS) + (u32)(uVar1) < (u32)(u32PipelinelatencyInUS));
        uVar1 = (u32)pMVar6->astContentPipeDelayInUS[0].u64StatCnt;
        iVar5 = *(int *)((int)&pMVar6->astContentPipeDelayInUS[0].u64StatCnt + 4);
        *(int *)&pMVar6->astContentPipeDelayInUS[0].u64SumTimeInUS = iVar2;
        *(int *)((int)&pMVar6->astContentPipeDelayInUS[0].u64SumTimeInUS + 4) = iVar3;
        iVar4 = uVar1 + 1;
        iVar5 = iVar5 + (u32)(0xfffffffe < uVar1);
        *(int *)&pMVar6->astContentPipeDelayInUS[0].u64StatCnt = iVar4;
        *(int *)((int)&pMVar6->astContentPipeDelayInUS[0].u64StatCnt + 4) = iVar5;
        uVar8 = ((u64)((((u64)(u32)(iVar3) << 32) | (u32)(iVar2))) / (u64)((((u64)(u32)(iVar5) << 32) | (u32)(iVar4))));
        pMVar6->astContentPipeDelayInUS[0].u64AvgTimeInUS = uVar8;
    }
}

void MI_VENC_DEBUG_GetStatTimeInfo(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_DEBUG_FlowId_e eFlowId, MI_VENC_DEBUG_StatTimeInfo_t *pstDstTimeInfo)
{
    MI_VENC_DEBUG_StatTimeInfo_t *pstSrcTimeInfo;
    MI_BOOL                       bEnableTimeStat;

    if (eFlowId != E_MI_VENC_FLOW_ID_ENQUEUE_TO_ISR)
    {
        pstSrcTimeInfo  = &gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->astFlowStatTimeIntvl[eFlowId];
        bEnableTimeStat = gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->bEnableFlowStat;
    }
    else
    {
        pstSrcTimeInfo  = &gp_stVencModuleParam->pstDbgFsDevInfo[VeDev]->stFlowStatTimeIntvl;
        bEnableTimeStat = gp_stVencModuleParam->pstDbgFsDevInfo[VeDev]->bEnableFlowStat;
    }
    if (pstSrcTimeInfo && bEnableTimeStat)
    {
        CamOsMemcpy(pstDstTimeInfo, pstSrcTimeInfo, sizeof(MI_VENC_DEBUG_StatTimeInfo_t));
    }
}

void MI_VENC_DEBUG_InitFlowStatTimeIntvl(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    int i;

    for (i = 0; i < E_MI_VENC_FLOW_ID_MAX; i++)
    {
        _MI_VENC_DEBUG_InitStatTimeIntvl(&gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->astFlowStatTimeIntvl[i]);
    }
}

void MI_VENC_DEBUG_InitStatTimeInfo(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_VENC_IMPL_CHNOPS_e eOps;

    for (eOps = 0; eOps < 1; eOps++)
    {
        CamOsMemset(&gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->astContentPipeDelayInUS[eOps], 0,
                    sizeof(MI_VENC_DEBUG_StatTimeInfo_t));
        gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->astContentPipeDelayInUS[eOps].u64MinTimeInUS = -1;
    }
}

void MI_VENC_DEBUG_DumpInputBufIfOutputRaised(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_IMPL_EncResult_t *pstEncResult)
{
    MI_VENC_CORE_DevRes_t *pMVar1;
    MI_VENC_CORE_ChnRes_t *pMVar2;
    void *pVir;
    MI_VENC_DEBUG_DbgFsChnInfo_t *pMVar3;
    u32 uVar4;
    MI_U64 u64Pts;
    char szFn[128];

    pMVar1 = MI_VENC_CORE_GetDevResHandle(VeDev);
    pMVar2 = MI_VENC_CORE_GetChnResHandle(VeDev,VeChn);
    if ((((pMVar2->u32PrevSize << 1 <= pstEncResult->u32OutputBufUsed) && (pstEncResult->stFrameInfo.eRefType != E_MI_VENC_IMPL_REF_TYPE_BASE_IDR)) || ((uVar4 = gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->u32DumpBigInEncSize, uVar4 != 0 && (uVar4 <= pstEncResult->u32OutputBufUsed)))) && (0 < gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->s32DumpBigIn))
    {
        szFn[0] = 0;
        szFn[1] = 0;
        szFn[2] = 0;
        szFn[3] = 0;
        memset(szFn + 4,0,0x7c);
        u64Pts = 0;
        g_mi_sys_internal_apis.mi_sys_GetCurPts(&u64Pts);
        CamOsSnprintf(szFn,0x80,"%s/input_big_res%dx%d_dev%dchn%02d_seq%03d_pixelFormat%u_pts%llu.yuv", gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->szDumpBigInPath, (u32)pMVar2->stInputBufInfo.u16Width,(u32)pMVar2->stInputBufInfo.u16Height, pMVar1->u32DevId,pMVar2->u32ChnId,(int)pMVar2->u64SeqNum, pMVar2->stInputBufInfo.ePixelFormat,u64Pts);
        pVir = g_mi_sys_internal_apis.mi_sys_Vmap (pMVar2->stInputBufInfo.phyAddr[0],pMVar2->stInputBufInfo.u32BufSize,1 );
        _MI_VENC_MapMemToFile(szFn,pVir,pMVar2->stInputBufInfo.u32BufSize);
        MI_VENC_DRVCFG_MiSysVFlushInvCache(pVir,pMVar2->stInputBufInfo.u32BufSize);
        g_mi_sys_internal_apis.mi_sys_UnVmap(pVir);
        pMVar3 = gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn];
        pMVar3->s32DumpBigIn = pMVar3->s32DumpBigIn + -1;
    }
}

void MI_VENC_DEBUG_DumpInputBuf(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_PHY *pMVar1;
    MI_PHY *pMVar2;
    MI_PHY MVar3;
    u64 v4;
    u64 v6;
    u64 v8;
    u64 v10;
    MI_PHY MVar4;
    MI_PHY MVar5;
    MI_PHY MVar6;
    MI_VENC_CORE_DevRes_t *pMVar7;
    MI_VENC_CORE_ChnRes_t *pMVar8;
    void *pvVar9;
    MI_U32 v11;
    MI_VENC_DEBUG_DbgFsChnInfo_t *pMVar11;
    u32 v10_00;
    MI_PHY *pMVar12;
    MI_U32 v5;
    MI_SYS_BufDataType_e MVar13;
    MI_PHY *pMVar14;
    MI_U32 v9;
    MI_U32 v7;
    MI_U64 u64Pts;
    char szFn[128];

    pMVar7 = MI_VENC_CORE_GetDevResHandle(VeDev);
    pMVar8 = MI_VENC_CORE_GetChnResHandle(VeDev,VeChn);
    if (gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->s32DumpIn < 1)
        return;
    szFn[0] = 0;
    szFn[1] = 0;
    szFn[2] = 0;
    szFn[3] = 0;
    memset(szFn + 4,0,0x7c);
    u64Pts = 0;
    g_mi_sys_internal_apis.mi_sys_GetCurPts(&u64Pts);
    MVar13 = pMVar8->stInputBufInfo.eBufType;
    if (MVar13 == E_MI_SYS_BUFDATA_FRAME)
    {
        CamOsSnprintf(szFn,0x80,"%s/input_res%dx%d_dev%dchn%02d_seq%03d_pixelFormat%u_pts%llu.yuv", gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->szDumpInPath, (u32)pMVar8->stInputBufInfo.u16Width,(u32)pMVar8->stInputBufInfo.u16Height, pMVar7->u32DevId,pMVar8->u32ChnId,(int)pMVar8->u64SeqNum, pMVar8->stInputBufInfo.ePixelFormat,u64Pts);
        pvVar9 = g_mi_sys_internal_apis.mi_sys_Vmap (pMVar8->stInputBufInfo.phyAddr[0],pMVar8->stInputBufInfo.u32BufSize, 1);
        _MI_VENC_MapMemToFile(szFn,pvVar9,pMVar8->stInputBufInfo.u32BufSize);
        MI_VENC_DRVCFG_MiSysVFlushInvCache(pvVar9,pMVar8->stInputBufInfo.u32BufSize);
    }
    else
    {
        if (MVar13 != E_MI_SYS_BUFDATA_FBC)
            goto LAB_60001bca;
        v10_00 = pMVar8->stInputBufInfo.u32FbcTableSize[1];
        pMVar14 = pMVar8->stInputBufInfo.phyFbcTableAddr;
        pMVar12 = pMVar8->stInputBufInfo.phyFbcTableAddr + 1;
        DBG_WRN(586, "dev%u chn%u phyAddr(0x%llx 0x%llx) u32BufSize:0x%x phyFbcTableAddr(0x%llx 0x%llx) u32FbcTableSize(0x%x 0x%x)\n", pMVar8->pstDevRes->u32DevId, pMVar8->u32ChnId, pMVar8->stInputBufInfo.phyAddr[0], pMVar8->stInputBufInfo.phyAddr[1], pMVar8->stInputBufInfo.u32BufSize, *pMVar14, *pMVar12, pMVar8->stInputBufInfo.u32FbcTableSize[0], v10_00);
        pMVar1 = pMVar8->stInputBufInfo.phyAddr;
        v4 = *pMVar1;
        MVar3 = *pMVar1;
        pMVar2 = pMVar8->stInputBufInfo.phyAddr + 1;
        MVar4 = *pMVar2;
        v6 = *pMVar2;
        v5 = (int)*pMVar2 - (int)*pMVar1;
        v7 = (pMVar8->stInputBufInfo.u32BufSize + (int)*pMVar1) - (int)*pMVar2;
        MVar5 = *pMVar14;
        v8 = *pMVar14;
        v9 = pMVar8->stInputBufInfo.u32FbcTableSize[0];
        MVar6 = *pMVar12;
        v10 = *pMVar12;
        v11 = pMVar8->stInputBufInfo.u32FbcTableSize[1];
        DBG_WRN(603, "dev%u chn%u YPayload(0x%llx 0x%x) UvPayload(0x%llx 0x%x) YHeader(0x%llx 0x%x) UvHeader(0x%llx 0x%x)\n", pMVar8->pstDevRes->u32DevId, pMVar8->u32ChnId, v4, v5, v6, v7, v8, v9, v10, v11);
        CamOsSnprintf(szFn,0x80, "%s/y_payload_input_res%dx%d_dev%dchn%02d_seq%03d_pixelFormat%u_pts%llu.bin", gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->szDumpInPath, (u32)pMVar8->stInputBufInfo.u16Width,(u32)pMVar8->stInputBufInfo.u16Height, pMVar7->u32DevId,pMVar8->u32ChnId,(int)pMVar8->u64SeqNum, pMVar8->stInputBufInfo.ePixelFormat,u64Pts);
        pvVar9 = g_mi_sys_internal_apis.mi_sys_Vmap(MVar3,v5,1);
        _MI_VENC_MapMemToFile(szFn,pvVar9,v5);
        MI_VENC_DRVCFG_MiSysVFlushInvCache(pvVar9,v5);
        g_mi_sys_internal_apis.mi_sys_UnVmap(pvVar9);
        CamOsSnprintf(szFn,0x80, "%s/uv_payload_input_res%dx%d_dev%dchn%02d_seq%03d_pixelFormat%u_pts%llu.bin", gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->szDumpInPath, (u32)pMVar8->stInputBufInfo.u16Width,(u32)pMVar8->stInputBufInfo.u16Height, pMVar7->u32DevId,pMVar8->u32ChnId,(int)pMVar8->u64SeqNum, pMVar8->stInputBufInfo.ePixelFormat,u64Pts);
        pvVar9 = g_mi_sys_internal_apis.mi_sys_Vmap(MVar4,v7,1);
        _MI_VENC_MapMemToFile(szFn,pvVar9,v7);
        MI_VENC_DRVCFG_MiSysVFlushInvCache(pvVar9,v7);
        g_mi_sys_internal_apis.mi_sys_UnVmap(pvVar9);
        CamOsSnprintf(szFn,0x80, "%s/y_header_input_res%dx%d_dev%dchn%02d_seq%03d_pixelFormat%u_pts%llu.bin", gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->szDumpInPath, (u32)pMVar8->stInputBufInfo.u16Width,(u32)pMVar8->stInputBufInfo.u16Height, pMVar7->u32DevId,pMVar8->u32ChnId,(int)pMVar8->u64SeqNum, pMVar8->stInputBufInfo.ePixelFormat,u64Pts);
        pvVar9 = g_mi_sys_internal_apis.mi_sys_Vmap(MVar5,v9,1);
        _MI_VENC_MapMemToFile(szFn,pvVar9,v9);
        MI_VENC_DRVCFG_MiSysVFlushInvCache(pvVar9,v9);
        g_mi_sys_internal_apis.mi_sys_UnVmap(pvVar9);
        CamOsSnprintf(szFn,0x80, "%s/uv_header_input_res%dx%d_dev%dchn%02d_seq%03d_pixelFormat%u_pts%llu.bin", gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->szDumpInPath, (u32)pMVar8->stInputBufInfo.u16Width,(u32)pMVar8->stInputBufInfo.u16Height, pMVar7->u32DevId,pMVar8->u32ChnId,(int)pMVar8->u64SeqNum, pMVar8->stInputBufInfo.ePixelFormat,u64Pts);
        pvVar9 = g_mi_sys_internal_apis.mi_sys_Vmap(MVar6,v11,1);
        _MI_VENC_MapMemToFile(szFn,pvVar9,v11);
        MI_VENC_DRVCFG_MiSysVFlushInvCache(pvVar9,v11);
    }
    g_mi_sys_internal_apis.mi_sys_UnVmap(pvVar9);
LAB_60001bca:
    pMVar11 = gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn];
    pMVar11->s32DumpIn = pMVar11->s32DumpIn + -1;
}

void MI_VENC_DEBUG_DumpOutputBuf(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, void *pVir, MI_U32 u32Size)
{
    MI_U64                 u64Pts    = 0;
    MI_VENC_CORE_ChnRes_t *pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);

    if (gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->bStartDumpOut)
    {
        char                          szFn[128] = {0};
        MI_VENC_CORE_BufFullRecord_t *pstRecord;
        MI_VENC_CORE_BufFullRecord_t *pstTmpRecord;

        if (MI_VENC_CORE_IsJpegDevice(VeDev))
        {
            g_mi_sys_internal_apis.mi_sys_GetCurPts(&u64Pts);
            CamOsSnprintf(szFn, sizeof(szFn), "%s%llu.jpg", gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->szDumpOutPath, u64Pts);
        }
        else
        {
            CamOsSnprintf(szFn, sizeof(szFn), "%s", gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->szDumpOutPath);
        }
        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstRecord, pstTmpRecord,
                                        &gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->list_head_record_buf_full,
                                        list_entry_record_buf_full)
        {
            CAM_OS_LIST_DEL_INIT(&pstRecord->list_entry_record_buf_full);
            _MI_VENC_MapMemToFile(szFn, pstRecord->VA_In_Kernel, pstRecord->u32Length);
            CamOsMemRelease(pstRecord);
        }
        if (u32Size)
        {
            _MI_VENC_MapMemToFile(szFn, pVir, u32Size);
        }
        gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->s32DumpOut--;
        if (gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->s32DumpOut == 0)
        {
            gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->bStartDumpOut = FALSE;
            DBG_WRN(0x2be, "dev%u chn%u finish to dump output\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId);
        }
    }
}

void MI_VENC_DEBUG_ShowOutInfo(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_VENC_CORE_ChnRes_t *pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);

    if (gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->bEnableDumpRecordInfo)
    {
        CamOsPrintf("dev%u chn%u show output record info\n", VeDev, VeChn);
        g_mi_sys_internal_apis.mi_sys_RingPool_DumpRecordInfo(pstChnRes->hRingPoolHandle);
    }
}

void MI_VENC_DEBUG_PrintIsrInfo(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_VENC_CORE_DevRes_t *pMVar1;
    MI_VENC_CORE_ChnRes_t *pMVar2;

    pMVar1 = MI_VENC_CORE_GetDevResHandle(VeDev);
    pMVar2 = MI_VENC_CORE_GetChnResHandle(VeDev,VeChn);
    if ((pMVar1 != NULL) && (pMVar2 != NULL))
        DBG_WRN(741, "dev%u chn%u InFrameCnt:%u OutFrameCnt:%u IsrCnt:[frmDone%u bufFull%u sliceDone%u ringFull%u reenc:%u timeout%u duringJpeReset%u other%u total%u]\n", pMVar2->pstDevRes->u32DevId, pMVar2->u32ChnId, pMVar2->u32InFrameCnt, pMVar2->u32OutFrameCnt, pMVar1->u32FrmDoneIsrCnt, pMVar1->u32BufFullIsrCnt, pMVar1->u32SliceDoneIsrCnt, pMVar1->u32RingFullIsrCnt, pMVar1->u32ReEncIsrCnt, pMVar1->u32HwTimeoutIsrCnt, pMVar1->u32DuringJpeResetIsrCnt, pMVar1->u32OtherIsrCnt, pMVar1->u32IsrCnt);
}

void MI_VENC_DEBUG_DumpCustMap(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_VENC_CORE_ChnRes_t *        pstChnRes;
    MI_U32                         index;
    MI_U64                         u64pts = 0;
    MI_PHY                         phyAddr;
    MI_U32                         u32BufSize;
    MI_VENC_CORE_CustomerMapInfo_t stCustomerMapInfo;
    char                           szFn[128];
    void *                         pVirAddr;

    if (!gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->s32DumpCustMap)
    {
        return;
    }
    pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);
    for (index = 0; index < 3; index++)
    {
        if (pstChnRes->stCustMap[index].eState == E_MI_VENC_CUSTOM_MAP_BUFSTATE_HW_USE)
        {
            break;
        }
    }
    if (index >= 3)
    {
        DBG_WRN(0x30e, "can't find available map\n");
        return;
    }

    g_mi_sys_internal_apis.mi_sys_GetCurPts(&u64pts);
    CamOsMemset(&stCustomerMapInfo, 0, sizeof(stCustomerMapInfo));
    stCustomerMapInfo.u32PicWidth  = *pstChnRes->stCtx.pu32W;
    stCustomerMapInfo.u32PicHeight = *pstChnRes->stCtx.pu32H;
    MI_VENC_CORE_GetCustomMapSize(pstChnRes, &stCustomerMapInfo);
    pVirAddr = pstChnRes->stCustMap[index].pVirAddr;
    if (!pVirAddr)
    {
        DBG_ERR(0x31f, "Chn%d cust map:%d un-maped\n", pstChnRes->u32ChnId, index);
        return;
    }
    phyAddr    = pstChnRes->stCustMap[index].phyAddr;
    u32BufSize = stCustomerMapInfo.u32CustmapSize;
    CamOsSnprintf(szFn, sizeof(szFn), "%s/cust_map_dev%02d_chn%02d_seq%03d_pts%x_%d.bin",
                  gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->szDumpCustMapPath, pstChnRes->pstDevRes->u32DevId,
                  pstChnRes->u32ChnId, (MI_U32)pstChnRes->u64SeqNum, (MI_U32)u64pts, index);
    DBG_WRN(0x327, "dump CustMap%d phy[0x%llx] virt[0x%px] size[0x%x]\n", index, phyAddr, pVirAddr, u32BufSize);
    _MI_VENC_MapMemToFile(szFn, pVirAddr, u32BufSize);
    gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->s32DumpCustMap--;
}

void MI_VENC_DEBUG_UpdateForceResetFrameCount(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    if (gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->bForceReset)
    {
        gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->u32ForceResetTotalCount++;
    }
}

MI_BOOL MI_VENC_DEBUG_NeedForceReset(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_VENC_CORE_ChnRes_t *  pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);
    MI_VENC_CORE_TaskInfo_t *pstFirstTaskInfoOfChn;
    MI_VENC_CORE_TaskInfo_t *pstFirstTaskInfoOfDev;

    pstFirstTaskInfoOfChn = CAM_OS_LIST_FIRST_ENTRY(&pstChnRes->list_head_task_info, MI_VENC_CORE_TaskInfo_t, list_entry_task_info);
    pstFirstTaskInfoOfDev = CAM_OS_LIST_FIRST_ENTRY(&pstChnRes->pstDevRes->list_head_task_info_of_device, MI_VENC_CORE_TaskInfo_t, list_entry_task_info_of_device);
    if (pstFirstTaskInfoOfChn == pstFirstTaskInfoOfDev && gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->bForceReset && gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->u32ForceResetTotalCount % gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->u32ForceResetCriticalCount == 0)
    {
        CamOsPrintf("[%s %d]u32ForceReset Count=%d,%d\n", __FUNCTION__, 0x350, gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->u32ForceResetTotalCount, gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->u32ForceResetCriticalCount);
        return TRUE;
    }
    return FALSE;
}

MI_BOOL MI_VENC_DEBUG_IsProcfsEnableRecover(mi_venc_DevId_e eDevId)
{
    return gp_stVencModuleParam->pstDbgFsDevInfo[eDevId]->s32EnableRecover > 0;
}

void MI_VENC_DEBUG_DumpMhalRegWhenHang(mi_venc_DevId_e eDevId) {}

MI_S32 MI_VENC_DEBUG_AllocDevDbgFsInfoHandle(MI_VENC_DEV VeDev)
{
    if ((MI_U32)VeDev >= MI_VENC_DEBUG_DEV_NUM)
    {
        DBG_ERR(0x37a, "Invalid device id:%d\n", VeDev);
        return MI_ERR_VENC_INVALID_DEVID;
    }
    if (!gp_stVencModuleParam->pstDbgFsDevInfo[VeDev])
    {
        gp_stVencModuleParam->pstDbgFsDevInfo[VeDev] = CamOsMemAlloc(sizeof(MI_VENC_DEBUG_DbgFsDevInfo_t));
        if (!gp_stVencModuleParam->pstDbgFsDevInfo[VeDev])
        {
            DBG_WRN(0x383, "dev%u g_pstDbgFsDevInfo mem alloc failed\n", VeDev);
            return MI_ERR_VENC_NOMEM;
        }
        CamOsMemset(gp_stVencModuleParam->pstDbgFsDevInfo[VeDev], 0, sizeof(MI_VENC_DEBUG_DbgFsDevInfo_t));
    }
    gp_stVencModuleParam->pstDbgFsDevInfo[VeDev]->s32EnableRecover = 1;
    return MI_SUCCESS;
}

void MI_VENC_DEBUG_FreeDevDbgFsInfoHandle(MI_VENC_DEV VeDev)
{
    if ((MI_U32)VeDev >= MI_VENC_DEBUG_DEV_NUM)
    {
        DBG_ERR(0x393, "Invalid device id:%d\n", VeDev);
        return;
    }
    if (gp_stVencModuleParam->pstDbgFsDevInfo[VeDev])
    {
        CamOsMemRelease(gp_stVencModuleParam->pstDbgFsDevInfo[VeDev]);
        gp_stVencModuleParam->pstDbgFsDevInfo[VeDev] = NULL;
    }
}

MI_S32 MI_VENC_DEBUG_AllocChnDbgFsInfoHandle(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    if ((MI_U32)VeDev >= MI_VENC_DEBUG_DEV_NUM)
    {
        DBG_ERR(932, "Invalid device id:%d\n", VeDev);
        return MI_ERR_VENC_INVALID_DEVID;
    }
    if ((MI_U32)VeChn >= MI_VENC_DEBUG_CHN_NUM)
    {
        DBG_ERR(938, "Invalid channel id:%d\n", VeChn);
        return MI_ERR_VENC_INVALID_CHNID;
    }
    if (!gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn])
    {
        gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn] = CamOsMemAlloc(sizeof(MI_VENC_DEBUG_DbgFsChnInfo_t));
        if (!gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn])
        {
            DBG_WRN(948, "dev%u chn%d g_pstDbgFsChnInfo mem alloc failed\n", VeDev, VeChn);
            return MI_ERR_VENC_NOMEM;
        }
        CamOsMemset(gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn], 0, sizeof(MI_VENC_DEBUG_DbgFsChnInfo_t));
    }
    return MI_SUCCESS;
}

void MI_VENC_DEBUG_FreeChnDbgFsInfoHandle(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_VENC_DEBUG_DbgFsChnInfo_t *p0;

    if ((u32)VeDev < 10)
    {
        if ((u32)VeChn < 0x40)
        {
            p0 = gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn];
            if (p0 == NULL)
                return;
            CamOsMemRelease(p0);
            gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn] = NULL;
            return;
        }
        VeDev = VeChn;
        DBG_ERR(969, "Invalid channel id:%d\n", VeDev);
    }
    else
        DBG_ERR(963, "Invalid device id:%d\n", VeDev);
}

void MI_VENC_DEBUG_SetStartDumpOut(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    if (gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->s32DumpOut)
    {
        gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->bStartDumpOut = TRUE;
    }
}

void MI_VENC_DEBUG_InitBufferFullRecordList(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    CAM_OS_INIT_LIST_HEAD(&gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->list_head_record_buf_full);
}

void MI_VENC_DEBUG_AddBufferFullRecord(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, struct CamOsListHead_t *pListHead)
{
    CAM_OS_LIST_ADD_TAIL(pListHead, &gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->list_head_record_buf_full);
}

void MI_VENC_DEBUG_DelBufferFullRecord(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_VENC_DEBUG_DbgFsChnInfo_t *pMVar1;
    struct CamOsListHead_t *entry;
    struct CamOsListHead_t *pCVar2;

    pMVar1 = gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn];
    if (0 < pMVar1->s32DumpOut)
    {
        entry = pMVar1->list_head_record_buf_full.pNext;
        pCVar2 = entry->pNext;
        while (entry != &gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->list_head_record_buf_full)
        {
            CAM_OS_LIST_DEL_INIT(entry);
            CamOsMemRelease(entry);
            entry = pCVar2;
            pCVar2 = pCVar2->pNext;
        }
    }
}

MI_BOOL MI_VENC_DEBUG_IsDropInputTask(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    return gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->bDropInputTask;
}

MI_BOOL MI_VENC_DEBUG_IsDropOutputTask(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    return gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->bDropOutputTask;
}

MI_BOOL MI_VENC_DEBUG_IsDumpOut(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    return gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->s32DumpOut > 0;
}

MI_BOOL MI_VENC_DEBUG_IsFrcChangedDumpMode(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    return gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->s32DumpIn > 0
           || gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->s32DumpOut > 0
           || gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->s32DumpBigIn > 0
           || gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->s32DumpCustMap > 0;
}

MI_BOOL MI_VENC_DEBUG_IsDbgSupFrmInfoMode(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    return gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->s32DbgSupFrm > 1;
}

MI_BOOL MI_VENC_DEBUG_IsDbgSupFrmWrnMode(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    return gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->s32DbgSupFrm > 0;
}

MI_BOOL MI_VENC_DEBUG_IsDbgFrmLostInfoMode(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    return gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->s32DbgFrmLost > 1;
}

MI_BOOL MI_VENC_DEBUG_IsDbgFrmLostWrnMode(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    return gp_stVencModuleParam->pstDbgFsChnInfo[VeDev][VeChn]->s32DbgFrmLost > 0;
}
