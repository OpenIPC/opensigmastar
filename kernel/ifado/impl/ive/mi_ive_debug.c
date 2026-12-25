#include "cam_os_wrapper.h"
#include "MsTypes.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "../../interface/include/internal/kernel/mi_print.h"
#include "../../interface/include/sys/mi_sys_internal_rel.h"
#include "../../interface/include/sys/mi_sys_internal.h"
#include "mi_ive_datatype.h"
#include "hal_common/drv_ive_st.h"
#include "mi_ive_debug.h"
#include "hal_common/hal_ive_common.h"
#include "hal_common/ifado/hal_ive_reg.h"
#include "hal_common/ifado/hal_ive.h"
#include "../../interface/include/sys/mi_sys_proc_fs_internal.h"
#include "hal_common/drv_ive_datatype.h"
#include "../../interface/include/internal/kernel/mi_common_internal.h"
#include "../../interface/include/internal/kernel/mi_device.h"
#include "hal_common/drv_ive_sys.h"

#define MI_PRINT_MATCH IS_PRINT_MATCH_ive

MI_BOOL IS_PRINT_MATCH_ive(int level, const char *file, const char *func);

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
    ive_dev_data *          dev_data = (ive_dev_data *)pDevData;
    struct CamOsListHead_t *head     = &dev_data->drv_handle.request_list[0];
    struct CamOsListHead_t *pos;
    ive_request_data *      request;
    MI_BOOL                 bFirstGot = FALSE;

    CamOsMutexLock(&dev_data->mutex);
    if (!CAM_OS_LIST_EMPTY_CAREFUL(head))
    {
        CAM_OS_LIST_FOR_EACH(pos, head)
        {
            request = CAM_OS_LIST_ENTRY(pos, ive_request_data, list);
            if (!bFirstGot)
            {
                *ps81stTaskState = request->file_data->state;
                bFirstGot        = TRUE;
            }
            if (request->file_data->state < IVE_FILE_STATE_NUM)
            {
                pu8TaskStatus[request->file_data->state]++;
            }
            else
            {
                DBG_ERR(62, "unexpected!, err state=%d, max state num=%d\n", request->file_data->state, IVE_FILE_STATE_NUM);
            }
        }
    }
    CamOsMutexUnlock(&dev_data->mutex);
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
        DBG_ERR(92, "Alloc ive procfs param buffer failed\n");
        MI_SYS_Proc_BugOn(93);
    }

    g_pstMiIveModDbgParam->pstDevState      = &dev_data->drv_handle.dev_state;
    g_pstMiIveModDbgParam->pu32ClkRate      = &dev_data->u32ClkRate;
    g_pstMiIveModDbgParam->pu32IrqNum       = &dev_data->irq;
    g_pstMiIveModDbgParam->u8RequestListNum = 1;
    for (i = 0; i < IVE_CHN_NUM; i++)
    {
        CamOsMutexInit(&g_pstMiIveModDbgParam->stChnMutex[i]);
    }

    g_pstMiIveModDbgParam->pstIveProcfsOps = CamOsMemCalloc(1, sizeof(MI_IVE_DEBUG_ProcfsOps_t));
    if (!g_pstMiIveModDbgParam->pstIveProcfsOps)
    {
        DBG_ERR(115, "Alloc pstIveProcfsOps buffer failed\n");
        MI_SYS_Proc_BugOn(116);
    }
    _MI_IVE_DEBUG_SetProcfsOps(g_pstMiIveModDbgParam->pstIveProcfsOps);

    return g_pstMiIveModDbgParam;
}

static inline void _MI_IVE_DEBUG_DeInitProcfsParam(void)
{
    MI_S32 i;

    if (!g_pstMiIveModDbgParam)
    {
        DBG_ERR(130, "g_pstMiIveModDbgParam is %px\n", g_pstMiIveModDbgParam);
        return;
    }

    if (g_pstMiIveModDbgParam->pstIveProcfsOps)
    {
        CamOsMemRelease(g_pstMiIveModDbgParam->pstIveProcfsOps);
        g_pstMiIveModDbgParam->pstIveProcfsOps = NULL;
    }
    for (i = 0; i < IVE_CHN_NUM; i++)
    {
        CamOsMutexDestroy(&g_pstMiIveModDbgParam->stChnMutex[i]);
    }
    if (g_pstMiIveModDbgParam)
    {
        CamOsMemRelease(g_pstMiIveModDbgParam);
        g_pstMiIveModDbgParam = NULL;
    }
}

void *MI_IVE_DEBUG_GetModDbgParam(void)
{
    return g_pstMiIveModDbgParam;
}

MI_S32 MI_IVE_DEBUG_InitChnDbgInfo(MI_IVE_HANDLE hHandle, void **ppDebugMemUsrVa)
{
    MI_U32 u32Len = IVE_ALIGN_CACHELINE(IVE_DEBUG_MEM_LEN);
    MI_S32 s32Ret;

    s32Ret = g_mi_sys_internal_apis.mi_sys_MMA_Alloc(NULL, (MI_U8 *)"IveDebugMem", u32Len, &g_au64DebugMemPa[hHandle]);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(167, "alloc failed\n");
        return s32Ret;
    }

    s32Ret = g_mi_sys_internal_apis.mi_sys_Mmap(g_au64DebugMemPa[hHandle], u32Len, ppDebugMemUsrVa, FALSE);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(173, "usr map failed\n");
        goto FREE;
    }
    g_apDebugMemUsrVa[hHandle] = *ppDebugMemUsrVa;

    g_pstMiIveModDbgParam->pDebugMemKnlVa[hHandle] = g_mi_sys_internal_apis.mi_sys_Vmap(g_au64DebugMemPa[hHandle], u32Len, FALSE);
    if (!g_pstMiIveModDbgParam->pDebugMemKnlVa[hHandle])
    {
        DBG_ERR(181, "knl map failed\n");
        goto UNMAP;
    }
    CamOsMemset(g_pstMiIveModDbgParam->pDebugMemKnlVa[hHandle], 0, IVE_DEBUG_MEM_LEN);
    return MI_SUCCESS;

UNMAP:
    s32Ret = g_mi_sys_internal_apis.mi_sys_Munmap(g_apDebugMemUsrVa[hHandle], u32Len);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(192, "usr unmap failed\n");
        return s32Ret;
    }
    g_apDebugMemUsrVa[hHandle] = NULL;

FREE:
    s32Ret = g_mi_sys_internal_apis.mi_sys_MMA_Free(g_au64DebugMemPa[hHandle]);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(199, "free failed\n");
        return s32Ret;
    }
    g_au64DebugMemPa[hHandle] = 0;
    return s32Ret;
}

MI_S32 MI_IVE_DEBUG_DeinitChnDbgInfo(MI_IVE_HANDLE hHandle, MI_U8 bForceDeinit)
{
    MI_U32 u32Len = IVE_ALIGN_CACHELINE(IVE_DEBUG_MEM_LEN);
    MI_S32 s32Ret = MI_SUCCESS;

    CamOsMutexLock(&g_pstMiIveModDbgParam->stChnMutex[hHandle]);
    if (g_pstMiIveModDbgParam->pDebugMemKnlVa[hHandle])
    {
        g_mi_sys_internal_apis.mi_sys_UnVmap(g_pstMiIveModDbgParam->pDebugMemKnlVa[hHandle]);
        g_pstMiIveModDbgParam->pDebugMemKnlVa[hHandle] = NULL;
    }
    CamOsMutexUnlock(&g_pstMiIveModDbgParam->stChnMutex[hHandle]);

    if (g_apDebugMemUsrVa[hHandle])
    {
        if (!bForceDeinit)
        {
            s32Ret = g_mi_sys_internal_apis.mi_sys_Munmap(g_apDebugMemUsrVa[hHandle], u32Len);
            if (s32Ret != MI_SUCCESS)
            {
                DBG_ERR(230, "usr unmap failed\n");
                return s32Ret;
            }
        }
        g_apDebugMemUsrVa[hHandle] = NULL;
    }

    if (g_au64DebugMemPa[hHandle])
    {
        s32Ret = g_mi_sys_internal_apis.mi_sys_MMA_Free(g_au64DebugMemPa[hHandle]);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(241, "free failed\n");
            return s32Ret;
        }
        g_au64DebugMemPa[hHandle] = 0;
        return s32Ret;
    }
    return MI_SUCCESS;
}

void MI_IVE_DEBUG_UpdateTimeoutInfo(void *pFileData)
{
    MI_U32 u32TimeoutCnt = g_pstMiIveModDbgParam->u32TimeoutCnt;

    if (u32TimeoutCnt == 0xfffffffe)
    {
        g_pstMiIveModDbgParam->u32TimeoutCnt = 15;
    }
    else
    {
        g_pstMiIveModDbgParam->u32TimeoutCnt = u32TimeoutCnt + 1;
    }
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
        DBG_ERR(328, "can't get IveDir\n");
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
