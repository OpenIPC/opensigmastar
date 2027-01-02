#include <linux/stddef.h>
#include "cam_os_wrapper.h"
#include "MsTypes.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "internal/kernel/mi_print.h"
#include "sys/mi_sys_internal_rel.h"
#include "sys/mi_sys_internal.h"
#include "mi_ive_datatype.h"
#include "hal_common/drv_ive_st.h"
#include "mi_ive_debug.h"
#include "hal_common/hal_ive_common.h"
#include "hal_common/iford/hal_ive_reg.h"
#include "hal_common/iford/hal_ive.h"
#include "sys/mi_sys_proc_fs_internal.h"
#include "hal_common/drv_ive_datatype.h"
#include "internal/kernel/mi_common_internal.h"
#include "internal/kernel/mi_device.h"
#include "hal_common/drv_ive_sys.h"
#include "mi_ive_log.h"

#define IVE_CHN_NUM         256
#define IVE_TIMEOUT_CFG_NUM 8
#define IVE_FILE_STATE_NUM  4
#define IVE_DEBUG_MEM_LEN   184

#define IVE_ALIGN_CACHELINE(size) (((size) + CamOsGetCacheLineSize() - 1) / CamOsGetCacheLineSize() * CamOsGetCacheLineSize())

static MI_IVE_DEBUG_ModDbgParam_t *g_pstMiIveModDbgParam;

static MI_PHY          g_au64DebugMemPa[IVE_CHN_NUM];
static void *          g_apDebugMemUsrVa[IVE_CHN_NUM];
static CamProcEntry_t *g_pstRootIveDir;

static void _MI_IVE_DEBUG_GetRequestListStatus(MI_U8 u8ListIdx, void *pDevData, MI_S8 *ps81stTaskState, MI_U8 *pu8TaskStatus)
{
    MI_BOOL bVar1;
    int iVar2;
    struct CamOsListHead_t *pCVar3;
    struct CamOsListHead_t *pCVar4;
    struct CamOsListHead_t *head;
    ive_dev_data *pstDevData = pDevData;

    head = pstDevData->drv_handle.request_list + u8ListIdx;
    CamOsMutexLock(&pstDevData->mutex);
    iVar2 = CAM_OS_LIST_EMPTY_CAREFUL(head);
    if (iVar2 == 0)
    {
        bVar1 = 0;
        for (pCVar4 = pstDevData->drv_handle.request_list[u8ListIdx].pNext; pCVar4 != head; pCVar4 = pCVar4->pNext)
        {
            if (!bVar1)
                *ps81stTaskState = (MI_S8)(MI_U32)pCVar4[1].pNext[0x4f].pNext;
            pCVar3 = pCVar4[1].pNext[0x4f].pNext;
            if (pCVar3 < (struct CamOsListHead_t *)0x4)
            {
                pu8TaskStatus[(int)pCVar3] = pu8TaskStatus[(int)pCVar3] + 1;
            }
            else
                DBG_ERR(59, "err state=%d, max state num=%d\n", (int)pCVar4[1].pNext[0x4f].pNext, 4);
            bVar1 = 1;
        }
    }
    CamOsMutexUnlock(&pstDevData->mutex);
}

static void _MI_IVE_DEBUG_SetProcfsOps(MI_IVE_DEBUG_ProcfsOps_t *pstProcfsOps)
{
    pstProcfsOps->mi_ive_debug_GetRequestListStatus = _MI_IVE_DEBUG_GetRequestListStatus;
}

static void *_MI_IVE_DEBUG_InitProcfsParam(void *pDevData)
{
    ive_dev_data *dev_data = (ive_dev_data *)pDevData;
    MI_S32        i;

    if (g_pstMiIveModDbgParam)
    {
        return g_pstMiIveModDbgParam;
    }

    g_pstMiIveModDbgParam = CamOsMemCalloc(1, sizeof(MI_IVE_DEBUG_ModDbgParam_t));
    if (!g_pstMiIveModDbgParam)
    {
        DBG_ERR(89, "Alloc proc param buf failed\n");
        MI_SYS_Proc_BugOn(90);
    }

    g_pstMiIveModDbgParam->pstDevState      = &dev_data->drv_handle.dev_state;
    g_pstMiIveModDbgParam->pu32ClkRate      = &dev_data->u32ClkRate;
    g_pstMiIveModDbgParam->pu32IrqNum       = &dev_data->irq;
    g_pstMiIveModDbgParam->u8RequestListNum = 2;
    for (i = 0; i < IVE_CHN_NUM; i++)
    {
        CamOsMutexInit(&g_pstMiIveModDbgParam->stChnMutex[i]);
    }

    g_pstMiIveModDbgParam->pstIveProcfsOps = CamOsMemCalloc(1, sizeof(MI_IVE_DEBUG_ProcfsOps_t));
    if (!g_pstMiIveModDbgParam->pstIveProcfsOps)
    {
        DBG_ERR(112, "Alloc proc ops buf failed\n");
        MI_SYS_Proc_BugOn(113);
    }
    _MI_IVE_DEBUG_SetProcfsOps(g_pstMiIveModDbgParam->pstIveProcfsOps);

    return g_pstMiIveModDbgParam;
}

static void _MI_IVE_DEBUG_DeInitProcfsParam(void)
{
    int iVar1;
    int iVar3;

    if (g_pstMiIveModDbgParam == NULL)
    {
        DBG_ERR(127, "empty proc param\n");
    }
    else
    {
        if (g_pstMiIveModDbgParam->pstIveProcfsOps != NULL)
        {
            CamOsMemRelease(g_pstMiIveModDbgParam->pstIveProcfsOps);
            g_pstMiIveModDbgParam->pstIveProcfsOps = NULL;
        }
        for (iVar3 = 0x23b0; iVar3 < 0x27b0; iVar3 += 4)
        {
            iVar1 = iVar3 + -0x18;
            CamOsMutexDestroy((void *)((int)g_pstMiIveModDbgParam->stDbgStat.u32IsrCnt + iVar1));
        }
        if (g_pstMiIveModDbgParam != NULL)
        {
            CamOsMemRelease(g_pstMiIveModDbgParam);
            g_pstMiIveModDbgParam = NULL;
        }
    }
}

void *MI_IVE_DEBUG_GetModDbgParam(void)
{
    return g_pstMiIveModDbgParam;
}

MI_S32 MI_IVE_DEBUG_InitChnDbgInfo(MI_IVE_HANDLE hHandle, void **ppDebugMemUsrVa)
{
    MI_PHY *pMVar1;
    MI_IVE_DEBUG_ModDbgParam_t *pMVar2;
    void * (*p_Var3)(MI_PHY,  MI_U32,  MI_BOOL);
    void *pvVar4;
    MI_S32 MVar5;

    if (g_pstMiIveModDbgParam == NULL)
    {
        MVar5 = 0;
        DBG_ERR(163, "empty dbg param\n");
    }
    else
    {
        MVar5 = g_mi_sys_internal_apis.mi_sys_MMA_Alloc (NULL,(MI_U8 *)"IveDebugMem",0xb8, g_pstMiIveModDbgParam->u64DebugMemPa + hHandle);
        if (MVar5 == 0)
        {
            MVar5 = g_mi_sys_internal_apis.mi_sys_Mmap (g_pstMiIveModDbgParam->u64DebugMemPa[hHandle],0xb8,ppDebugMemUsrVa,0);
            p_Var3 = g_mi_sys_internal_apis.mi_sys_Vmap;
            pMVar2 = g_pstMiIveModDbgParam;
            if (MVar5 == 0)
            {
                g_pstMiIveModDbgParam->pDebugMemUsrVa[hHandle] = *ppDebugMemUsrVa;
                pvVar4 = (*p_Var3)(pMVar2->u64DebugMemPa[hHandle],0xb8,0);
                pMVar2->pDebugMemKnlVa[hHandle] = pvVar4;
                if (pvVar4 != NULL)
                {
                    CamOsMemset(g_pstMiIveModDbgParam->pDebugMemKnlVa[hHandle],0,0xb8);
                    return 0;
                }
                DBG_ERR(184, "knl map failed\n");
                MVar5 = g_mi_sys_internal_apis.mi_sys_Munmap (g_pstMiIveModDbgParam->pDebugMemUsrVa[hHandle],0xb8);
                if (MVar5 != 0)
                {
                    DBG_ERR(195, "usr unmap failed\n");
                    return MVar5;
                }
                g_pstMiIveModDbgParam->pDebugMemUsrVa[hHandle] = NULL;
            }
            else
                DBG_ERR(176, "usr map failed\n");
            MVar5 = g_mi_sys_internal_apis.mi_sys_MMA_Free (g_pstMiIveModDbgParam->u64DebugMemPa[hHandle]);
            if (MVar5 == 0)
            {
                pMVar1 = g_pstMiIveModDbgParam->u64DebugMemPa;
                *(u32 *)(pMVar1 + hHandle) = 0;
                *(u32 *)((int)(pMVar1 + hHandle) + 4) = 0;
                return 0;
            }
            DBG_ERR(202, "free failed\n");
        }
        else
            DBG_ERR(170, "alloc failed\n");
    }
    return MVar5;
}

MI_S32 MI_IVE_DEBUG_DeinitChnDbgInfo(MI_IVE_HANDLE hHandle, MI_U8 bForceDeinit)
{
    MI_S32 MVar2;
    MI_PHY *pMVar4;

    if (g_pstMiIveModDbgParam == NULL)
    {
        DBG_ERR(220, "empty dbg param\n");
        return MI_IVE_ERR_NULL_PTR;
    }
    CamOsMutexLock(g_pstMiIveModDbgParam->stChnMutex + hHandle);
    if (g_pstMiIveModDbgParam->pDebugMemKnlVa[hHandle] != NULL)
    {
        g_mi_sys_internal_apis.mi_sys_UnVmap(g_pstMiIveModDbgParam->pDebugMemKnlVa[hHandle]);
        g_pstMiIveModDbgParam->pDebugMemKnlVa[hHandle] = NULL;
    }
    CamOsMutexUnlock(g_pstMiIveModDbgParam->stChnMutex + hHandle);
    if (g_pstMiIveModDbgParam->pDebugMemUsrVa[hHandle] != NULL)
    {
        if ((bForceDeinit == 0) && (MVar2 = g_mi_sys_internal_apis.mi_sys_Munmap (g_pstMiIveModDbgParam->pDebugMemUsrVa[hHandle],0xb8), MVar2 != 0))
        {
            DBG_ERR(240, "usr unmap failed\n");
            return MVar2;
        }
        g_pstMiIveModDbgParam->pDebugMemUsrVa[hHandle] = NULL;
    }
    pMVar4 = g_pstMiIveModDbgParam->u64DebugMemPa + hHandle;
    if ((int)*pMVar4 == 0 && *(int *)((int)pMVar4 + 4) == 0)
        return 0;
    MVar2 = g_mi_sys_internal_apis.mi_sys_MMA_Free(*pMVar4);
    if (MVar2 == 0)
    {
        pMVar4 = g_pstMiIveModDbgParam->u64DebugMemPa;
        *(u32 *)(pMVar4 + hHandle) = 0;
        *(u32 *)((int)(pMVar4 + hHandle) + 4) = 0;
        return 0;
    }
    DBG_ERR(251, "free failed\n");
    return MVar2;
}

void MI_IVE_DEBUG_UpdateTimeoutInfo(void *pFileData)
{
    MI_U32 u32TimeoutCnt = g_pstMiIveModDbgParam->u32TimeoutCnt;

    if (u32TimeoutCnt == 0xfffffffe)
    {
        g_pstMiIveModDbgParam->u32TimeoutCnt = 15;
    }
    else
        g_pstMiIveModDbgParam->u32TimeoutCnt = u32TimeoutCnt + 1;
    CamOsMemcpy(&g_pstMiIveModDbgParam->stTimeoutCfg[u32TimeoutCnt % IVE_TIMEOUT_CFG_NUM], &((ive_file_data *)pFileData)->ioc_config, sizeof(ive_ioc_config));
}

static void _MI_IVE_DEBUG_ClkGet(CamProcSeqFile_t *pstSeqFile, void *pData)
{
    DrvSysIveClkGet(pstSeqFile, pData);
}

static void _MI_IVE_DEBUG_ClkSet(char *u8Buf, int s32Len, void *pData)
{
    DrvSysIveClkSet(u8Buf, s32Len, pData);
}

static void _MI_IVE_DEBUG_AxiGet(CamProcSeqFile_t *pstSeqFile, void *pData)
{
    DrvSysIveAxiGet(pstSeqFile, pData);
}

static void _MI_IVE_DEBUG_AxiSet(char *u8Buf, int s32Len, void *pData)
{
    DrvSysIveAxiSet(u8Buf, s32Len, pData);
}

void MI_IVE_DEBUG_InitProcFs(void *pDevData)
{
    g_pstRootIveDir = MI_DEVICE_GetProcHalDir_Tag(E_MI_MODULE_ID_IVE);
    if (!g_pstRootIveDir)
    {
        DBG_ERR(338, "empty IveDir\n");
        return;
    }

    CamProcCreate("ive_clk", g_pstRootIveDir, _MI_IVE_DEBUG_ClkGet, _MI_IVE_DEBUG_ClkSet, NULL);
    CamProcCreate("ive_axi", g_pstRootIveDir, _MI_IVE_DEBUG_AxiGet, _MI_IVE_DEBUG_AxiSet, NULL);

    if (_MI_IVE_DEBUG_InitProcfsParam(pDevData))
    {
        g_mi_sys_internal_apis.mi_sys_Debug_InitMod(E_MI_MODULE_ID_IVE, MI_IVE_DEBUG_GetModDbgParam());
    }
}

void MI_IVE_DEBUG_DeinitProcFs(void)
{
    CamProcRemoveEntry("ive_clk", g_pstRootIveDir);
    CamProcRemoveEntry("ive_axi", g_pstRootIveDir);
    _MI_IVE_DEBUG_DeInitProcfsParam();
}
