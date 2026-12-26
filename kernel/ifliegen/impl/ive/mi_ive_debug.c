#include "cam_os_wrapper.h"
#include "drv_ive_datatype.h"
#include "drv_ive_st.h"
#include "drv_ive_sys.h"
#include "ive_macros.h"
#include "mi_common_datatype.h"
#include "mi_common_internal.h"
#include "mi_device.h"
#include "mi_ive_datatype.h"
#include "mi_ive_debug.h"
#include "mi_module_define.h"
#include "mi_print.h"
#include "mi_sys_datatype.h"
#include "mi_sys_internal.h"
#include "mi_sys_internal_rel.h"
#include "mi_sys_proc_fs_internal.h"

#define IVE_CHN_NUM         256
#define IVE_TIMEOUT_CFG_NUM 8
#define IVE_FILE_STATE_NUM  4
#define IVE_DEBUG_MEM_LEN   184

#define IVE_ALIGN_CACHELINE(size) ((((size) + CamOsGetCacheLineSize() - 1) / CamOsGetCacheLineSize()) * CamOsGetCacheLineSize())

static CamProcEntry_t *            gp_pstRootIveDir;
static MI_IVE_DEBUG_ModDbgParam_t *gp_pstMiIveModDbgParam;

static void _MI_IVE_DEBUG_GetRequestListStatus(MI_U8 u8ListIdx, void *pDevData, MI_S8 *ps81stTaskState, MI_U8 *pu8TaskStatus)
{
    struct CamOsListHead_t *pstRequestList;
    DRV_IVE_DEV_DATA *      pstDevData  = pDevData;
    MI_U8                   bGet1stTask = FALSE;

    CamOsMutexLock(&pstDevData->mutex);
    pstRequestList = &pstDevData->drv_handle.request_list;
    if (!CAM_OS_LIST_EMPTY_CAREFUL(pstRequestList))
    {
        DRV_IVE_REQUEST_DATA *pstListData;

        CAM_OS_LIST_FOR_EACH_ENTRY(pstListData, pstRequestList, list)
        {
            if (!bGet1stTask)
            {
                *ps81stTaskState = pstListData->file_data->state;
                bGet1stTask      = TRUE;
            }

            if (pstListData->file_data->state < IVE_FILE_STATE_NUM)
            {
                pu8TaskStatus[pstListData->file_data->state]++;
            }
            else
            {
                DBG_ERR(59, "err state=%d, max state num=%d\n", pstListData->file_data->state, IVE_FILE_STATE_NUM);
            }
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
    DRV_IVE_DEV_DATA *pstDevData = pDevData;
    MI_S32            i;

    if (gp_pstMiIveModDbgParam)
    {
        return gp_pstMiIveModDbgParam;
    }

    gp_pstMiIveModDbgParam = CamOsMemCalloc(1, sizeof(MI_IVE_DEBUG_ModDbgParam_t));
    if (!gp_pstMiIveModDbgParam)
    {
        DBG_ERR(85, "Alloc proc param buf failed\n");
        MI_SYS_PROC_BugOn(86);
    }

    gp_pstMiIveModDbgParam->pstDevState      = &pstDevData->drv_handle.dev_state;
    gp_pstMiIveModDbgParam->pu32ClkRate      = &pstDevData->u32ClkRate;
    gp_pstMiIveModDbgParam->pu32IrqNum       = &pstDevData->irq;
    gp_pstMiIveModDbgParam->u8RequestListNum = 1;

    for (i = 0; i < IVE_CHN_NUM; i++)
    {
        CamOsMutexInit(&gp_pstMiIveModDbgParam->stChnMutex[i]);
    }

    gp_pstMiIveModDbgParam->pstIveProcfsOps = CamOsMemCalloc(1, sizeof(MI_IVE_DEBUG_ProcfsOps_t));
    if (!gp_pstMiIveModDbgParam->pstIveProcfsOps)
    {
        DBG_ERR(108, "Alloc proc ops buf failed\n");
        MI_SYS_PROC_BugOn(109);
    }

    _MI_IVE_DEBUG_SetProcfsOps(gp_pstMiIveModDbgParam->pstIveProcfsOps);
    return gp_pstMiIveModDbgParam;
}

static void _MI_IVE_DEBUG_DeInitProcfsParam(void)
{
    MI_S32 i;

    if (!gp_pstMiIveModDbgParam)
    {
        DBG_ERR(123, "empty proc param\n");
        return;
    }

    if (gp_pstMiIveModDbgParam->pstIveProcfsOps)
    {
        CamOsMemRelease(gp_pstMiIveModDbgParam->pstIveProcfsOps);
        gp_pstMiIveModDbgParam->pstIveProcfsOps = NULL;
    }

    for (i = 0; i < IVE_CHN_NUM; i++)
    {
        CamOsMutexDestroy(&gp_pstMiIveModDbgParam->stChnMutex[i]);
    }

    if (gp_pstMiIveModDbgParam)
    {
        CamOsMemRelease(gp_pstMiIveModDbgParam);
        gp_pstMiIveModDbgParam = NULL;
    }
}

void *MI_IVE_DEBUG_GetModDbgParam(void)
{
    return gp_pstMiIveModDbgParam;
}

MI_S32 MI_IVE_DEBUG_InitChnDbgInfo(MI_IVE_HANDLE hHandle, void **ppDebugMemUsrVa)
{
    MI_S32 s32Ret          = MI_SUCCESS;
    MI_S32 s32DebugMemSize = IVE_ALIGN_CACHELINE(IVE_DEBUG_MEM_LEN);

    *ppDebugMemUsrVa = NULL;

    if (!gp_pstMiIveModDbgParam)
    {
        DBG_ERR(157, "empty dbg param\n");
        return MI_IVE_ERR_NULL_PTR;
    }

    if ((MI_U32)hHandle >= IVE_CHN_NUM)
    {
        DBG_ERR(163, "err handle=%d.\n", hHandle);
        return MI_IVE_ERR_INVALID_CHNID;
    }

    s32Ret = g_miSysInternalApis.mi_sys_MmaAlloc(NULL, (MI_U8 *)"IveDebugMem", s32DebugMemSize, &gp_pstMiIveModDbgParam->u64DebugMemPa[hHandle]);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(171, "alloc failed\n");
        goto EXIT;
    }

    s32Ret = g_miSysInternalApis.mi_sys_Mmap(gp_pstMiIveModDbgParam->u64DebugMemPa[hHandle], s32DebugMemSize, ppDebugMemUsrVa, FALSE);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(178, "usr map failed\n");
        goto FREE_MEM;
    }
    gp_pstMiIveModDbgParam->pDebugMemUsrVa[hHandle] = *ppDebugMemUsrVa;

    if (!(gp_pstMiIveModDbgParam->pDebugMemKnlVa[hHandle] =
              g_miSysInternalApis.mi_sys_Vmap(gp_pstMiIveModDbgParam->u64DebugMemPa[hHandle], s32DebugMemSize, FALSE)))
    {
        DBG_ERR(187, "knl map failed\n");
        goto UNMAP_USR;
    }

    CamOsMemset(gp_pstMiIveModDbgParam->pDebugMemKnlVa[hHandle], 0, IVE_DEBUG_MEM_LEN);
    goto EXIT;

UNMAP_USR:
    s32Ret = MI_IVE_ERR_NOMEM;
    if (g_miSysInternalApis.mi_sys_Munmap(gp_pstMiIveModDbgParam->pDebugMemUsrVa[hHandle], s32DebugMemSize) != MI_SUCCESS)
    {
        DBG_ERR(198, "usr unmap failed\n");
    }
    gp_pstMiIveModDbgParam->pDebugMemUsrVa[hHandle] = NULL;

FREE_MEM:
    *ppDebugMemUsrVa = NULL;
    if (g_miSysInternalApis.mi_sys_MmaFree(gp_pstMiIveModDbgParam->u64DebugMemPa[hHandle]) != MI_SUCCESS)
    {
        DBG_ERR(205, "free failed\n");
    }
    gp_pstMiIveModDbgParam->u64DebugMemPa[hHandle] = 0;

EXIT:
    return s32Ret;
}

MI_S32 MI_IVE_DEBUG_DeinitChnDbgInfo(MI_IVE_HANDLE hHandle, MI_U8 bForceDeinit)
{
    MI_S32 s32Ret          = MI_SUCCESS;
    MI_S32 s32DebugMemSize = IVE_ALIGN_CACHELINE(IVE_DEBUG_MEM_LEN);

    if (!gp_pstMiIveModDbgParam)
    {
        DBG_ERR(223, "empty dbg param\n");
        return MI_IVE_ERR_NULL_PTR;
    }

    if ((MI_U32)hHandle >= IVE_CHN_NUM)
    {
        DBG_ERR(230, "err handle=%d.\n", hHandle);
        return MI_IVE_ERR_INVALID_CHNID;
    }

    CamOsMutexLock(&gp_pstMiIveModDbgParam->stChnMutex[hHandle]);
    if (gp_pstMiIveModDbgParam->pDebugMemKnlVa[hHandle])
    {
        g_miSysInternalApis.mi_sys_UnVmap(gp_pstMiIveModDbgParam->pDebugMemKnlVa[hHandle]);
        gp_pstMiIveModDbgParam->pDebugMemKnlVa[hHandle] = NULL;
    }
    CamOsMutexUnlock(&gp_pstMiIveModDbgParam->stChnMutex[hHandle]);

    if (gp_pstMiIveModDbgParam->pDebugMemUsrVa[hHandle])
    {
        if (!bForceDeinit)
        {
            s32Ret = g_miSysInternalApis.mi_sys_Munmap(gp_pstMiIveModDbgParam->pDebugMemUsrVa[hHandle], s32DebugMemSize);
            if (s32Ret != MI_SUCCESS)
            {
                DBG_ERR(251, "usr unmap failed\n");
                return s32Ret;
            }
        }
        gp_pstMiIveModDbgParam->pDebugMemUsrVa[hHandle] = NULL;
    }

    if (gp_pstMiIveModDbgParam->u64DebugMemPa[hHandle])
    {
        s32Ret = g_miSysInternalApis.mi_sys_MmaFree(gp_pstMiIveModDbgParam->u64DebugMemPa[hHandle]);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(262, "free failed\n");
            return s32Ret;
        }
        gp_pstMiIveModDbgParam->u64DebugMemPa[hHandle] = 0;
    }
    return s32Ret;
}

void MI_IVE_DEBUG_UpdateTimeoutInfo(void *pFileData)
{
    DRV_IVE_FILE_DATA *pstFileData = pFileData;
    MI_U8              u8RecordIdx;

    if (!gp_pstMiIveModDbgParam)
    {
        return;
    }

    u8RecordIdx = gp_pstMiIveModDbgParam->u32TimeoutCnt++ % IVE_TIMEOUT_CFG_NUM;
    if (gp_pstMiIveModDbgParam->u32TimeoutCnt == (MI_U32)-1)
    {
        gp_pstMiIveModDbgParam->u32TimeoutCnt = IVE_TIMEOUT_CFG_NUM + u8RecordIdx + 1;
    }

    CamOsMemcpy(&gp_pstMiIveModDbgParam->stTimeoutCfg[u8RecordIdx], &pstFileData->ioc_config, sizeof(DRV_IVE_IOC_CONFIG));
}

static void _MI_IVE_DEBUG_ClkGet(CamProcSeqFile_t *pstSeqFile, void *pData)
{
    DRV_IVE_SYS_ClkGet(pstSeqFile, pData);
}

static void _MI_IVE_DEBUG_ClkSet(char *u8Buf, int s32Len, void *pData)
{
    DRV_IVE_SYS_ClkSet(u8Buf, s32Len, pData);
}

static void _MI_IVE_DEBUG_AxiGet(CamProcSeqFile_t *pstSeqFile, void *pData)
{
    DRV_IVE_SYS_AxiGet(pstSeqFile, pData);
}

static void _MI_IVE_DEBUG_AxiSet(char *u8Buf, int s32Len, void *pData)
{
    DRV_IVE_SYS_AxiSet(u8Buf, s32Len, pData);
}

void MI_IVE_DEBUG_InitProcFs(void *pDevData)
{
    void *p;

    gp_pstRootIveDir = MI_DEVICE_GetProcHalDir_Tag(E_MI_MODULE_ID_IVE);
    if (!gp_pstRootIveDir)
    {
        DBG_ERR(347, "empty IveDir\n");
        return;
    }

    CamProcCreate("ive_clk", gp_pstRootIveDir, _MI_IVE_DEBUG_ClkGet, _MI_IVE_DEBUG_ClkSet, NULL);
    CamProcCreate("ive_axi", gp_pstRootIveDir, _MI_IVE_DEBUG_AxiGet, _MI_IVE_DEBUG_AxiSet, NULL);

    p = _MI_IVE_DEBUG_InitProcfsParam(pDevData);
    if (p)
    {
        g_miSysInternalApis.mi_sys_DebugInitMod(E_MI_MODULE_ID_IVE, gp_pstMiIveModDbgParam);
    }
}

void MI_IVE_DEBUG_DeinitProcFs(void)
{
    CamProcRemoveEntry("ive_clk", gp_pstRootIveDir);
    CamProcRemoveEntry("ive_axi", gp_pstRootIveDir);
    _MI_IVE_DEBUG_DeInitProcfsParam();
}
