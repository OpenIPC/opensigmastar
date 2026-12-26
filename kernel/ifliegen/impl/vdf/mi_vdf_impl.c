#include <linux/compiler.h>
#include <linux/jiffies.h>
#include <linux/sched.h>
#include <linux/string.h>
#include <asm/barrier.h>
#include "cam_os_wrapper.h"
#include "cam_os_util_list.h"
#include "mi_common_datatype.h"
#include "mi_common_internal.h"
#include "mi_device.h"
#include "mi_print.h"
#include "mi_sys_datatype.h"
#include "mi_vdf_share_datatype.h"
#include "mhal_cmdq.h"
#include "mi_sys_internal_rel.h"
#include "mi_sys_internal.h"
#include "mi_vdf_impl.h"
#include "vdf_macros.h"

#define MI_VDF_IMPL_MAX_DEV_NUM     1
#define MI_VDF_IMPL_MAX_CHN_NUM     16
#define MI_VDF_IMPL_NAME_LEN        32
#define MI_VDF_IMPL_DUMP_BUF_SIZE   (32 * 1024)
#define MI_VDF_IMPL_WAIT_TASK_MS    100
#define MI_VDF_IMPL_WAIT_DEBUG_MS   2000

#define MI_VDF_IMPL_ID_VALID(u32DevId, u32ChnId) ((u32DevId) < MI_VDF_IMPL_MAX_DEV_NUM && (u32ChnId) < MI_VDF_IMPL_MAX_CHN_NUM)

#define MI_VDF_IMPL_DEV_LOCK(u32DevId)                        \
    do                                                        \
    {                                                         \
        if (g_stDevMgr.bInit)                                 \
        {                                                     \
            CamOsTsemDown(&g_stDevMgr.stDevLock[(u32DevId)]); \
        }                                                     \
    } while (0)

#define MI_VDF_IMPL_DEV_UNLOCK(u32DevId)                    \
    do                                                      \
    {                                                       \
        if (g_stDevMgr.bInit)                               \
        {                                                   \
            CamOsTsemUp(&g_stDevMgr.stDevLock[(u32DevId)]); \
        }                                                   \
    } while (0)

#define MI_VDF_IMPL_CHN_LOCK(line, u32DevId, u32ChnId, pfnLock)        \
    do                                                                 \
    {                                                                  \
        MI_VDF_IMPL_DevInfo_t *pstDevInfo = NULL;                      \
        if (!MI_VDF_IMPL_ID_VALID(u32DevId, u32ChnId))                 \
        {                                                              \
            DBG_ERR(line, "Dev:%d Chn:%d is out of range!\n", u32DevId, u32ChnId); \
            return MI_ERR_VDF_FAILED;                                  \
        }                                                              \
        MI_VDF_IMPL_DEV_LOCK(u32DevId);                                \
        pstDevInfo = _MI_VDF_IMPL_GetDevInfo(u32DevId);                \
        if (pstDevInfo)                                                \
        {                                                              \
            pfnLock(&pstDevInfo->astChnLock[(u32ChnId)]);              \
            MI_VDF_IMPL_DEV_UNLOCK(u32DevId);                          \
        }                                                              \
        else                                                           \
        {                                                              \
            MI_VDF_IMPL_DEV_UNLOCK(u32DevId);                          \
            DBG_ERR(line, "Dev:%d is not created!", u32DevId);         \
            return MI_ERR_VDF_FAILED;                                  \
        }                                                              \
    } while (0)

#define MI_VDF_IMPL_CHN_LOCK_READ(line, u32DevId, u32ChnId)  MI_VDF_IMPL_CHN_LOCK(line, u32DevId, u32ChnId, CamOsRwsemDownRead)
#define MI_VDF_IMPL_CHN_LOCK_WRITE(line, u32DevId, u32ChnId) MI_VDF_IMPL_CHN_LOCK(line, u32DevId, u32ChnId, CamOsRwsemDownWrite)

#define MI_VDF_IMPL_CHN_UNLOCK_READ(pstDevInfo, u32ChnId)           \
    do                                                              \
    {                                                               \
        if (pstDevInfo)                                             \
        {                                                           \
            CamOsRwsemUpRead(&(pstDevInfo)->astChnLock[(u32ChnId)]); \
        }                                                           \
    } while (0)

#define MI_VDF_IMPL_CHN_UNLOCK_WRITE(pstDevInfo, u32ChnId)           \
    do                                                               \
    {                                                                \
        if (pstDevInfo)                                              \
        {                                                            \
            CamOsRwsemUpWrite(&(pstDevInfo)->astChnLock[(u32ChnId)]); \
        }                                                            \
    } while (0)

typedef struct MI_VDF_IMPL_DevMgr_s
{
    MI_BOOL bInit;
    struct CamOsListHead_t listDevInfoHead;
    CamOsTsem_t stDevLock[MI_VDF_IMPL_MAX_DEV_NUM];
} MI_VDF_IMPL_DevMgr_t;

MI_S32 MI_VDF_IMPL_MmaFree(MI_VDF_IMPL_DevInfo_t *pstDevInfo, MI_VDF_Mma_t *pstBuf, MI_BOOL bCache);
MI_S32 MI_VDF_IMPL_MmaAlloc(MI_VDF_IMPL_DevInfo_t *pstDevInfo, char *pu8Name, MI_VDF_Mma_t *pstBuf, MI_U32 u32BufSize, MI_BOOL bCache,
                            MI_BOOL bTail);
MI_S32 MI_VDF_IMPL_WaitDebugCallback(MI_VDF_IMPL_DevInfo_t *pstDevInfo, MI_VDF_CALLBACK_EVENT_e eCallbackEvent, MI_U8 argc, MI_U8 **argv);
void MI_VDF_IMPL_TraceTime(MI_VDF_TimeTrace_t *pstTrace, MI_BOOL bEnd);
CamProcEntry_t *MI_DEVICE_GetSelfDir_vdf(void);

static CamOsMemCache_t gp_stPortBufResMemcache;
static MI_U32 g_u32InitCnt;
MI_VDF_IMPL_DevMgr_t g_stDevMgr;
MI_VDF_IMPL_ModRefOpsParam_t g_stModRefDbgParam;

static MI_VDF_IMPL_DevInfo_t *_MI_VDF_IMPL_GetDevInfo(MI_U32 u32DevId)
{
    MI_VDF_IMPL_DevInfo_t *p = NULL, *n = NULL, *pstDevInfo = NULL;

    if (g_stDevMgr.bInit)
    {
        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(p, n, &g_stDevMgr.listDevInfoHead, list)
        {
            if (p && p->u32DevId == u32DevId)
            {
                pstDevInfo = p;
                break;
            }
        }
    }
    return pstDevInfo;
}

MI_S32 MI_VDF_IMPL_MmaFree(MI_VDF_IMPL_DevInfo_t *pstDevInfo, MI_VDF_Mma_t *pstBuf, MI_BOOL bCache)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_SYS_DRV_HANDLE hMisysHandle;

    MI_BUG_ON(191, !pstDevInfo);
    hMisysHandle = pstDevInfo->hDevSysHandle;
    if (pstBuf->pVirAddr)
    {
        MI_BUG_ON(197, pstBuf->u32BufSize == 0);
        if (bCache)
        {
            s32Ret = g_miSysInternalApis.mi_sys_VFlushInvCache(pstBuf->pVirAddr, pstBuf->u32BufSize);
            if (s32Ret != MI_SUCCESS)
            {
                DBG_ERR(203, "failed to flushInvalid mem, ret: %d", s32Ret);
            }
        }
        g_miSysInternalApis.mi_sys_UnVmap(pstBuf->pVirAddr);
        pstBuf->pVirAddr = NULL;
    }
    if (pstBuf->phyAddr)
    {
        s32Ret = g_miSysInternalApis.mi_sys_PrivateDevChnHeapFree(hMisysHandle, 0, pstBuf->phyAddr);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(214, "failed to free mem: %llx %d", pstBuf->phyAddr, pstBuf->u32BufSize);
        }
        pstBuf->phyAddr = 0;
    }
    return s32Ret;
}

MI_S32 MI_VDF_IMPL_MmaAlloc(MI_VDF_IMPL_DevInfo_t *pstDevInfo, char *pu8Name, MI_VDF_Mma_t *pstBuf, MI_U32 u32BufSize, MI_BOOL bCache,
                            MI_BOOL bTail)
{
    MI_S32 s32Ret;
    MI_SYS_DRV_HANDLE hMisysHandle;

    MI_BUG_ON(228, !pstDevInfo);
    MI_BUG_ON(229, !pstBuf);
    MI_BUG_ON(230, u32BufSize == 0);
    hMisysHandle    = pstDevInfo->hDevSysHandle;
    pstBuf->phyAddr = 0;
    s32Ret          = g_miSysInternalApis.mi_sys_PrivateDevChnHeapAlloc(hMisysHandle, 0, NULL, pu8Name, u32BufSize, &pstBuf->phyAddr, bTail);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(238, "failed to alloc buf:%d ", u32BufSize);
        goto __exit_err;
    }
    pstBuf->u32BufSize = u32BufSize;
    pstBuf->pVirAddr   = g_miSysInternalApis.mi_sys_Vmap(pstBuf->phyAddr, u32BufSize, bCache);
    if (!pstBuf->pVirAddr)
    {
        s32Ret = MI_ERR_VDF_FAILED;
        DBG_ERR(247, "failed to map buf, phy:0x%llx size:%d ", pstBuf->phyAddr, pstBuf->u32BufSize);
        goto __exit_err;
    }
    return s32Ret;

__exit_err:
    if (pstBuf->phyAddr)
    {
        MI_VDF_IMPL_MmaFree(pstDevInfo, pstBuf, bCache);
    }
    CamOsMemset(pstBuf, 0, sizeof(MI_VDF_Mma_t));
    return s32Ret;
}

MI_S32 MI_VDF_IMPL_WaitDebugCallback(MI_VDF_IMPL_DevInfo_t *pstDevInfo, MI_VDF_CALLBACK_EVENT_e eCallbackEvent, MI_U8 argc, MI_U8 **argv)
{
    MI_VDF_DebugShareInfo_t *pstShareInfo;
    MI_U32 u32Idx;
    unsigned long ulDeadline;
    MI_BOOL bTimeout = FALSE;
    MI_S32 s32Ret    = MI_ERR_VDF_FAILED;

    MI_BUG_ON(270, !pstDevInfo);
    MI_VDF_IMPL_DEV_LOCK(pstDevInfo->u32DevId);
    pstShareInfo = pstDevInfo->pstDebugShareInfo;
    if (pstDevInfo->bDebugBusy)
    {
        MI_VDF_IMPL_DEV_UNLOCK(pstDevInfo->u32DevId);
        return MI_ERR_VDF_BUSY;
    }
    if (pstDevInfo->bClosing || !pstShareInfo || !pstShareInfo->bCreate || READ_ONCE(pstShareInfo->eStatus) == E_MI_VDF_DBG_STATUS_RUNNING)
    {
        MI_VDF_IMPL_DEV_UNLOCK(pstDevInfo->u32DevId);
        return s32Ret;
    }
    pstDevInfo->bDebugBusy = TRUE;
    if (argc > CAM_OS_ARRAY_SIZE(pstShareInfo->as8Cmd))
    {
        argc = CAM_OS_ARRAY_SIZE(pstShareInfo->as8Cmd);
    }
    CamOsMemset(pstShareInfo->as8Cmd, 0, sizeof(pstShareInfo->as8Cmd));
    for (u32Idx = 0; u32Idx < argc; u32Idx++)
    {
        MI_U32 u32Len = CamOsStrlen(argv[u32Idx]);

        if (u32Len >= sizeof(pstShareInfo->as8Cmd[0]))
        {
            u32Len = sizeof(pstShareInfo->as8Cmd[0]) - 1;
        }
        CamOsMemcpy(pstShareInfo->as8Cmd[u32Idx], argv[u32Idx], u32Len);
    }
    pstShareInfo->u8Stringcnt = argc;
    pstShareInfo->eEvent      = eCallbackEvent;
    ulDeadline = jiffies + msecs_to_jiffies(MI_VDF_IMPL_WAIT_DEBUG_MS);
    smp_wmb();
    WRITE_ONCE(pstShareInfo->eStatus, E_MI_VDF_DBG_STATUS_RUNNING);
    while (!pstDevInfo->bClosing && READ_ONCE(pstShareInfo->bCreate) && READ_ONCE(pstShareInfo->eStatus) == E_MI_VDF_DBG_STATUS_RUNNING)
    {
        if (time_after(jiffies, ulDeadline))
        {
            DBG_ERR(270, "the application did not answer in %d ms\n", MI_VDF_IMPL_WAIT_DEBUG_MS);
            bTimeout = TRUE;
            break;
        }
        MI_VDF_IMPL_DEV_UNLOCK(pstDevInfo->u32DevId);
        CamOsMsSleep(5);
        MI_VDF_IMPL_DEV_LOCK(pstDevInfo->u32DevId);
    }
    if (!pstDevInfo->bClosing && READ_ONCE(pstShareInfo->eStatus) == E_MI_VDF_DBG_STATUS_DONE)
    {
        s32Ret = MI_SUCCESS;
    }
    if (s32Ret != MI_SUCCESS || eCallbackEvent > E_MI_VDF_CALLBACK_EVENT_ONHELP)
    {
        if (!bTimeout)
        {
            WRITE_ONCE(pstShareInfo->eStatus, E_MI_VDF_DBG_STATUS_IDLE);
        }
        pstDevInfo->bDebugBusy = FALSE;
    }
    MI_VDF_IMPL_DEV_UNLOCK(pstDevInfo->u32DevId);
    return s32Ret;
}

static void _MI_VDF_IMPL_ReleaseDebug(MI_VDF_IMPL_DevInfo_t *pstDevInfo)
{
    MI_VDF_IMPL_DEV_LOCK(pstDevInfo->u32DevId);
    WRITE_ONCE(pstDevInfo->pstDebugShareInfo->eStatus, E_MI_VDF_DBG_STATUS_IDLE);
    pstDevInfo->bDebugBusy = FALSE;
    MI_VDF_IMPL_DEV_UNLOCK(pstDevInfo->u32DevId);
}

static char *_MI_VDF_IMPL_ParamVdfBufStatus(MI_VDF_BufType_e status)
{
    switch (status)
    {
        case E_MI_VDF_BUF_READY:
            return "ready";
        case E_MI_VDF_BUF_GETED:
            return "geted";
        case E_MI_VDF_BUF_DROP:
            return "drop";
        case E_MI_VDF_BUF_DONE:
            return "done";
        case E_MI_VDF_BUF_DEL:
            return "del";
        default:
            return "unknown";
    }
}

MI_S32 MI_VDF_IMPL_Init(void)
{
    MI_U32 u32DevId;
    CamOsRet_e eRet;

    DBG_ENTER(336, "");
    if (g_stDevMgr.bInit)
    {
        g_u32InitCnt++;
        return MI_SUCCESS;
    }
    CamOsMemset(&g_stDevMgr, 0, sizeof(MI_VDF_IMPL_DevMgr_t));
    CAM_OS_INIT_LIST_HEAD(&g_stDevMgr.listDevInfoHead);
    for (u32DevId = 0; u32DevId < MI_VDF_IMPL_MAX_DEV_NUM; u32DevId++)
    {
        CamOsTsemInit(&g_stDevMgr.stDevLock[u32DevId], 1);
    }
    g_stModRefDbgParam.pstVdfProcfsOps = CamOsMemAlloc(sizeof(MI_VDF_IMPL_ModRefOps_t));
    if (!g_stModRefDbgParam.pstVdfProcfsOps)
    {
        DBG_ERR(355, "fail to alloc mem\n");
        return MI_ERR_VDF_NOMEM;
    }
    CamOsMemset(g_stModRefDbgParam.pstVdfProcfsOps, 0, sizeof(MI_VDF_IMPL_ModRefOps_t));
    g_stModRefDbgParam.pstVdfProcfsOps->MI_VDF_WaitDebugCallback  = MI_VDF_IMPL_WaitDebugCallback;
    g_stModRefDbgParam.pstVdfProcfsOps->MI_VDF_ReleaseDebug       = _MI_VDF_IMPL_ReleaseDebug;
    g_stModRefDbgParam.pstVdfProcfsOps->MI_VDF_ParamVdfBufStatus = _MI_VDF_IMPL_ParamVdfBufStatus;
    eRet = CamOsMemCacheCreate(&gp_stPortBufResMemcache, "vdfPortBufRes-cache", sizeof(MI_VDF_PortBufRes_t), TRUE);
    if (eRet == CAM_OS_FAIL)
    {
        DBG_ERR(368, "vdfPortBufRes-cache create fail\n");
        CamOsMemRelease(g_stModRefDbgParam.pstVdfProcfsOps);
        g_stModRefDbgParam.pstVdfProcfsOps = NULL;
        return MI_ERR_VDF_NOMEM;
    }
    g_u32InitCnt     = 1;
    g_stDevMgr.bInit = TRUE;
    return MI_SUCCESS;
}

void MI_VDF_IMPL_DeInit(void)
{
    MI_U32 u32DevId;

    if (!g_stDevMgr.bInit)
    {
        DBG_ERR(380, "MI VDF Not Init\n");
        return;
    }
    if (--g_u32InitCnt)
    {
        return;
    }
    CamOsPrintf("%s %d\n", __func__, 383);
    DBG_ENTER(384, "");
    for (u32DevId = 0; u32DevId < MI_VDF_IMPL_MAX_DEV_NUM; u32DevId++)
    {
        CamOsTsemDeinit(&g_stDevMgr.stDevLock[u32DevId]);
    }
    if (g_stModRefDbgParam.pstVdfProcfsOps)
    {
        CamOsMemRelease(g_stModRefDbgParam.pstVdfProcfsOps);
        g_stModRefDbgParam.pstVdfProcfsOps = NULL;
    }
    CamOsMemCacheDestroy(&gp_stPortBufResMemcache);
    g_stDevMgr.bInit = FALSE;
}

void MI_VDF_IMPL_TraceTime(MI_VDF_TimeTrace_t *pstTrace, MI_BOOL bEnd)
{
    MI_BUG_ON(407, !pstTrace);
    if (bEnd)
    {
        if (CamOsTimeDiff(&pstTrace->stTraceStart, &pstTrace->stTraceTemp, 2) != 0)
        {
            CamOsGetMonotonicTime(&pstTrace->stTraceEnd);
            pstTrace->stTraceStart = pstTrace->stTraceTemp;
        }
    }
    else
    {
        if (CamOsTimeDiff(&pstTrace->stTraceTemp, &pstTrace->stTraceEnd, 2) >= 0)
        {
            CamOsGetMonotonicTime(&pstTrace->stTraceTemp);
        }
    }
}

MI_S32 MI_VDF_IMPL_DropBuf(MI_U32 u32DevId, MI_U32 u32ChnId)
{
    MI_VDF_IMPL_DevInfo_t *pstDevInfo  = NULL;
    MI_VDF_IMPL_ChnInfo_t *pstChnInfo  = NULL;
    MI_VDF_PortBufRes_t *pstPortBufRes = NULL;
    MI_S32 s32Ret                      = MI_ERR_VDF_FAILED;

    DBG_TRACE(433, "");
    MI_VDF_IMPL_CHN_LOCK_WRITE(434, u32DevId, u32ChnId);
    pstDevInfo = _MI_VDF_IMPL_GetDevInfo(u32DevId);
    if (!pstDevInfo)
    {
        DBG_ERR(439, "Cannot find DevInfo\n");
        s32Ret = MI_ERR_VDF_FAILED;
        goto RETURN_UNLOCK;
    }
    pstChnInfo = &pstDevInfo->pstChnInfo[u32ChnId];
    if (pstChnInfo->eChnStatus != E_MI_VDF_STATUS_START)
    {
        DBG_WRN(447, "Chn %d is not started, chn_status= %d\n", u32ChnId, pstChnInfo->eChnStatus);
        s32Ret = MI_ERR_VDF_CHN_NOT_STARTED;
        goto RETURN_UNLOCK;
    }
    if (!CAM_OS_LIST_EMPTY(&pstChnInfo->stBufList))
    {
        CAM_OS_LIST_FOR_EACH_ENTRY(pstPortBufRes, &pstChnInfo->stBufList, nod)
        {
            if (pstPortBufRes->stInBufInfo.eBufStatus == E_MI_VDF_BUF_READY && pstPortBufRes->stOutBufInfo.eBufStatus == E_MI_VDF_BUF_READY)
            {
                pstPortBufRes->stInBufInfo.eBufStatus  = E_MI_VDF_BUF_DROP;
                pstPortBufRes->stOutBufInfo.eBufStatus = E_MI_VDF_BUF_DROP;
                DBG_KMSG(461, "drop chn:%d inputBuf %p, outputBuf %p, sequenceNumber:%d\n", u32ChnId, pstPortBufRes->stInBufInfo.pstSysBufInfo,
                         pstPortBufRes->stOutBufInfo.pstSysBufInfo, pstPortBufRes->u32SequenceNumber);
                g_miSysInternalApis.mi_sys_NotifyWakeupIsrEvent(pstDevInfo->hDevSysHandle, 0, -1, FALSE);
                s32Ret = MI_SUCCESS;
                break;
            }
        }
    }

RETURN_UNLOCK:
    MI_VDF_IMPL_CHN_UNLOCK_WRITE(pstDevInfo, u32ChnId);
    DBG_TRACE(474, "ret= [0x%x]\n", s32Ret);
    return s32Ret;
}

MI_S32 MI_VDF_IMPL_MapBufToUser(MI_U32 u32DevId, MI_U32 u32ChnId, MI_SYS_BufInfo_t *pstInBufInfo, MI_SYS_BufInfo_t *pstOutBufInfo)
{
    MI_VDF_IMPL_ChnInfo_t *pstChnInfo  = NULL;
    MI_VDF_IMPL_DevInfo_t *pstDevInfo  = NULL;
    MI_VDF_PortBufRes_t *pstPortBufRes = NULL;
    void *pMapToUserInBuf              = NULL;
    void *pMapToUserOutBuf             = NULL;
    MI_S32 s32Ret                      = MI_ERR_VDF_CHN_NO_CONTENT;

    DBG_TRACE(489, "");
    MI_VDF_IMPL_CHN_LOCK_WRITE(490, u32DevId, u32ChnId);
    pstDevInfo = _MI_VDF_IMPL_GetDevInfo(u32DevId);
    if (!pstDevInfo)
    {
        DBG_ERR(495, "Cannot find DevInfo\n");
        s32Ret = MI_ERR_VDF_FAILED;
        goto RETURN_UNLOCK;
    }
    pstChnInfo = &pstDevInfo->pstChnInfo[u32ChnId];
    if (pstChnInfo->eChnStatus != E_MI_VDF_STATUS_START)
    {
        DBG_WRN(503, "Chn %d is not started, chn_status= %d\n", u32ChnId, pstChnInfo->eChnStatus);
        s32Ret = MI_ERR_VDF_CHN_NOT_STARTED;
        goto RETURN_UNLOCK;
    }
    if (!CAM_OS_LIST_EMPTY(&pstChnInfo->stBufList))
    {
        CAM_OS_LIST_FOR_EACH_ENTRY(pstPortBufRes, &pstChnInfo->stBufList, nod)
        {
            if (pstPortBufRes->stInBufInfo.eBufStatus == E_MI_VDF_BUF_READY && pstPortBufRes->stOutBufInfo.eBufStatus == E_MI_VDF_BUF_READY)
            {
                DBG_KMSG(515, "get chn:%d inputBuf %p, outputBuf %p, sequenceNumber:%d\n", u32ChnId, pstPortBufRes->stInBufInfo.pstSysBufInfo,
                         pstPortBufRes->stOutBufInfo.pstSysBufInfo, pstPortBufRes->u32SequenceNumber);
                s32Ret = g_miSysInternalApis.mi_sys_MmapBufToMultiUserVirAddr(pstDevInfo->hDevSysHandle, pstPortBufRes->stInBufInfo.pstSysBufInfo,
                                                                              &pMapToUserInBuf, TRUE, TRUE);
                if (s32Ret != MI_SUCCESS)
                {
                    DBG_ERR(533, "fail to map addr to user, In_task= 0x%x\n\n", (MI_U32)pstPortBufRes->stInBufInfo.pstSysBufInfo);
                    pstPortBufRes->stInBufInfo.eBufStatus  = E_MI_VDF_BUF_DROP;
                    pstPortBufRes->stOutBufInfo.eBufStatus = E_MI_VDF_BUF_DROP;
                    s32Ret = MI_ERR_VDF_FAILED;
                    goto RETURN_UNLOCK;
                }
                DBG_KMSG(540, "Chn= %d, In_task= [0x%x], Out_task= [0x%x]\n", u32ChnId, (MI_U32)pstPortBufRes->stInBufInfo.pstSysBufInfo,
                         (MI_U32)pstPortBufRes->stOutBufInfo.pstSysBufInfo);
                memcpy(pstInBufInfo, pstPortBufRes->stInBufInfo.pstSysBufInfo, sizeof(MI_SYS_BufInfo_t));
                pstPortBufRes->stInBufInfo.eBufStatus    = E_MI_VDF_BUF_GETED;
                pstPortBufRes->stInBufInfo.pMapBufHandle = pMapToUserInBuf;
                s32Ret = g_miSysInternalApis.mi_sys_MmapBufToMultiUserVirAddr(pstDevInfo->hDevSysHandle, pstPortBufRes->stOutBufInfo.pstSysBufInfo,
                                                                              &pMapToUserOutBuf, TRUE, TRUE);
                if (s32Ret != MI_SUCCESS)
                {
                    DBG_ERR(551, "fail to map addr to user, Out_task= 0x%x\n\n", (MI_U32)pstPortBufRes->stOutBufInfo.pstSysBufInfo);
                    g_miSysInternalApis.mi_sys_UnmapBufToMultiUserVirAddr(pstDevInfo->hDevSysHandle, pMapToUserInBuf, NULL, TRUE);
                    pMapToUserInBuf                        = NULL;
                    pstPortBufRes->stInBufInfo.pMapBufHandle = NULL;
                    pstPortBufRes->stInBufInfo.eBufStatus  = E_MI_VDF_BUF_DROP;
                    pstPortBufRes->stOutBufInfo.eBufStatus = E_MI_VDF_BUF_DROP;
                    s32Ret                                 = MI_ERR_VDF_FAILED;
                    goto RETURN_UNLOCK;
                }
                memcpy(pstOutBufInfo, pstPortBufRes->stOutBufInfo.pstSysBufInfo, sizeof(MI_SYS_BufInfo_t));
                pstPortBufRes->stOutBufInfo.eBufStatus    = E_MI_VDF_BUF_GETED;
                pstPortBufRes->stOutBufInfo.pMapBufHandle = pMapToUserOutBuf;
                MI_VDF_IMPL_TraceTime(&pstPortBufRes->stDebugTraceTime.stGetBufDoneTime, TRUE);
                DBG_KMSG(565, "Chn= %d, In_phy= 0x%llx, In_size= %d, In_Va= 0x%x; Out_phy= 0x%llx, Out_size= %d, Out_Va= 0x%x\n", u32ChnId,
                         pstInBufInfo->stFrameData.phyAddr[0], pstInBufInfo->stFrameData.u32BufSize, pstInBufInfo->stFrameData.pVirAddr[0],
                         pstOutBufInfo->stRawData.phyAddr, pstOutBufInfo->stRawData.u32BufSize, pstOutBufInfo->stRawData.pVirAddr);
                goto RETURN_UNLOCK;
            }
        }
    }
    s32Ret = MI_ERR_VDF_CHN_NO_CONTENT;

RETURN_UNLOCK:
    MI_VDF_IMPL_CHN_UNLOCK_WRITE(pstDevInfo, u32ChnId);
    DBG_TRACE(574, "ret= [0x%x]\n", s32Ret);
    return s32Ret;
}

MI_S32 MI_VDF_IMPL_UnMapBufToUser(MI_U32 u32DevId, MI_U32 u32ChnId, MI_BOOL bDrop)
{
    MI_VDF_IMPL_DevInfo_t *pstDevInfo  = NULL;
    MI_S32 s32Ret                      = MI_SUCCESS;
    MI_VDF_IMPL_ChnInfo_t *pstChnInfo  = NULL;
    MI_SYS_BufInfo_t *pstBufInfo       = NULL;
    MI_VDF_PortBufRes_t *pstPortBufRes = NULL;
    MI_BOOL bFound                     = FALSE;

    DBG_TRACE(586, "");
    MI_VDF_IMPL_CHN_LOCK_WRITE(587, u32DevId, u32ChnId);
    pstDevInfo = _MI_VDF_IMPL_GetDevInfo(u32DevId);
    if (!pstDevInfo)
    {
        DBG_ERR(592, "Cannot find DevInfo\n");
        return MI_ERR_VDF_FAILED;
    }
    pstChnInfo = &pstDevInfo->pstChnInfo[u32ChnId];
    if (!CAM_OS_LIST_EMPTY(&pstChnInfo->stBufList))
    {
        CAM_OS_LIST_FOR_EACH_ENTRY(pstPortBufRes, &pstChnInfo->stBufList, nod)
        {
            if (pstPortBufRes->stInBufInfo.eBufStatus == E_MI_VDF_BUF_GETED && pstPortBufRes->stOutBufInfo.eBufStatus == E_MI_VDF_BUF_GETED)
            {
                DBG_KMSG(605, "unmap chn:%d PortBufRes seqNum:%d\n", u32ChnId, pstPortBufRes->u32SequenceNumber);
                bFound = TRUE;
                break;
            }
        }
    }
    if (!bFound)
    {
        DBG_WRN(605, "chn:%d has no mapped buffer\n", u32ChnId);
        MI_VDF_IMPL_CHN_UNLOCK_WRITE(pstDevInfo, u32ChnId);
        return MI_ERR_VDF_CHN_NO_CONTENT;
    }
    if (pstPortBufRes->stInBufInfo.pMapBufHandle)
    {
        g_miSysInternalApis.mi_sys_UnmapBufToMultiUserVirAddr(pstDevInfo->hDevSysHandle, pstPortBufRes->stInBufInfo.pMapBufHandle, &pstBufInfo, TRUE);
        pstPortBufRes->stInBufInfo.pMapBufHandle = NULL;
    }
    if (pstPortBufRes->stOutBufInfo.pMapBufHandle)
    {
        g_miSysInternalApis.mi_sys_UnmapBufToMultiUserVirAddr(pstDevInfo->hDevSysHandle, pstPortBufRes->stOutBufInfo.pMapBufHandle, &pstBufInfo, TRUE);
        pstPortBufRes->stOutBufInfo.pMapBufHandle = NULL;
    }
    DBG_KMSG(625, "Chn= %d, seqNum %d, In_phy= 0x%llx, In_size= %d, In_Va= 0x%x; Out_phy= 0x%llx, Out_size= %d, Out_Va= 0x%x\n", u32ChnId,
             pstPortBufRes->u32SequenceNumber, pstPortBufRes->stInBufInfo.stBuf.phyAddr, pstPortBufRes->stInBufInfo.stBuf.u32BufSize,
             (MI_U32)pstPortBufRes->stInBufInfo.stBuf.pUsrVirAddr, pstPortBufRes->stOutBufInfo.stBuf.phyAddr,
             pstPortBufRes->stOutBufInfo.stBuf.u32BufSize, (MI_U32)pstPortBufRes->stOutBufInfo.stBuf.pUsrVirAddr);
    if (bDrop)
    {
        pstPortBufRes->stInBufInfo.eBufStatus  = E_MI_VDF_BUF_DROP;
        pstPortBufRes->stOutBufInfo.eBufStatus = E_MI_VDF_BUF_DROP;
    }
    else
    {
        pstPortBufRes->stInBufInfo.eBufStatus  = E_MI_VDF_BUF_DONE;
        pstPortBufRes->stOutBufInfo.eBufStatus = E_MI_VDF_BUF_DONE;
    }
    g_miSysInternalApis.mi_sys_NotifyWakeupIsrEvent(pstDevInfo->hDevSysHandle, 0, u32ChnId, FALSE);
    MI_VDF_IMPL_CHN_UNLOCK_WRITE(pstDevInfo, u32ChnId);
    DBG_TRACE(646, "ret= [0x%x]\n", s32Ret);
    return s32Ret;
}

static mi_sys_TaskPrepareRes_e _MI_VDF_IMPL_OnPreProcessInputTask(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ,
                                                                  mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                                                  mi_sys_ChnTaskOutBufConfig_t *pstBufConfig, void *pUsrData)
{
    MI_VDF_IMPL_DevInfo_t *pstDevInfo = pUsrData;
    MI_U32 u32ChnId, u32DevId;
    MI_S32 s32Ret                      = E_MI_SYS_TASK_PREPARE_DROP;
    MI_VDF_IMPL_ChnInfo_t *pstChnInfo  = NULL;
    MI_VDF_PortBufRes_t *pstPortBufRes = NULL, *n = NULL;

    MI_BUG_ON(663, !pstInputTask);
    MI_BUG_ON(664, !pstBufConfig);
    MI_BUG_ON(665, !pUsrData);
    u32ChnId   = pstInputTask->u16ChnId;
    u32DevId   = pstDevInfo->u32DevId;
    pstChnInfo = &pstDevInfo->pstChnInfo[u32ChnId];
    DBG_TRACE(673, "");
    MI_VDF_IMPL_CHN_LOCK_WRITE(674, u32DevId, u32ChnId);
    if (!CAM_OS_LIST_EMPTY(&pstChnInfo->stBufList))
    {
        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstPortBufRes, n, &pstChnInfo->stBufList, nod)
        {
            if (pstPortBufRes->stInBufInfo.eBufStatus == E_MI_VDF_BUF_DEL && pstPortBufRes->stOutBufInfo.eBufStatus == E_MI_VDF_BUF_DEL)
            {
                DBG_INFO(683, "del chn:%d nod, sequenceNumber:%u\n", u32ChnId, pstPortBufRes->u32SequenceNumber);
                CAM_OS_LIST_DEL(&pstPortBufRes->nod);
                CamOsMemCacheFree(&gp_stPortBufResMemcache, pstPortBufRes);
            }
        }
    }
    if (!pstInputTask->pastInputPortBufInfo[0] || pstDevInfo->IsSuspend)
    {
        s32Ret = E_MI_SYS_TASK_PREPARE_DROP;
        goto RETURN_UNLOCK;
    }
    if (pstChnInfo->eChnStatus != E_MI_VDF_STATUS_START)
    {
        DBG_WRN(698, "Chn %d is not started, chn_status= %d\n", u32ChnId, pstChnInfo->eChnStatus);
        s32Ret = E_MI_SYS_TASK_PREPARE_DROP;
        goto RETURN_UNLOCK;
    }
    if (pstChnInfo->stInputPortAttr.u32Height != pstInputTask->pastInputPortBufInfo[0]->stFrameData.u16Height
        || pstChnInfo->stInputPortAttr.u32Width != pstInputTask->pastInputPortBufInfo[0]->stFrameData.u16Width)
    {
        DBG_ERR(706, "size error, %dx%d != %dx%d!\n", pstChnInfo->stInputPortAttr.u32Width, pstChnInfo->stInputPortAttr.u32Height,
                pstInputTask->pastInputPortBufInfo[0]->stFrameData.u16Width, pstInputTask->pastInputPortBufInfo[0]->stFrameData.u16Height);
    }
    pstBufConfig->bNeedAllocOutputBuf[0]                               = TRUE;
    pstBufConfig->astOutputPortPerfBufConfig[0].eBufType               = pstChnInfo->stOutputPortAttr.eBufType;
    pstBufConfig->astOutputPortPerfBufConfig[0].stRawCfg.u32Size       = pstChnInfo->stOutputPortAttr.u32Size;
    pstBufConfig->astOutputPortPerfBufConfig[0].u64TargetPts           = pstInputTask->pastInputPortBufInfo[0]->u64Pts;
    s32Ret                                                             = E_MI_SYS_TASK_PREPARE_SUCCESS;

RETURN_UNLOCK:
    MI_VDF_IMPL_CHN_UNLOCK_WRITE(pstDevInfo, u32ChnId);
    DBG_TRACE(720, "ret= [0x%x]\n", s32Ret);
    return s32Ret;
}

static mi_sys_TaskStatus_e _MI_VDF_IMPL_EnqueueInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                                         mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    MI_VDF_IMPL_DevInfo_t *pstDevInfo = pUsrData;
    MI_U32 u32ChnId, u32DevId;
    MI_S32 s32Ret                      = E_MI_SYS_TASK_DROP;
    MI_VDF_IMPL_ChnInfo_t *pstChnInfo  = NULL;
    MI_VDF_PortBufRes_t *pstPortBufRes = NULL;

    MI_BUG_ON(736, !pstInputTask);
    MI_BUG_ON(737, !pUsrData);
    DBG_TRACE(738, "");
    if (!pstOutputTask)
    {
        DBG_WRN(741, "Out_task is NULL\n");
        return E_MI_SYS_TASK_DROP;
    }
    if (!pstInputTask->pastInputPortBufInfo[0] || !pstOutputTask->pastOutputPortBufInfo[0])
    {
        DBG_WRN(746, "Input[0x%x] or Output[0x%x] task is null, chn= %d\n", (MI_U32)pstInputTask->pastInputPortBufInfo[0],
                (MI_U32)pstOutputTask->pastOutputPortBufInfo[0], pstInputTask->u16ChnId);
        return E_MI_SYS_TASK_DROP;
    }
    u32DevId = pstDevInfo->u32DevId;
    u32ChnId = pstInputTask->u16ChnId;
    MI_VDF_IMPL_CHN_LOCK_WRITE(755, u32DevId, u32ChnId);
    pstChnInfo = &pstDevInfo->pstChnInfo[u32ChnId];
    if (pstChnInfo->eChnStatus != E_MI_VDF_STATUS_START)
    {
        DBG_WRN(761, "chn %d do not start, chn_status= %d!\n", u32ChnId, pstChnInfo->eChnStatus);
        s32Ret = E_MI_SYS_TASK_DROP;
        goto RETURN_UNLOCK;
    }
    pstPortBufRes = CamOsMemCacheAlloc(&gp_stPortBufResMemcache);
    if (!pstPortBufRes)
    {
        s32Ret = E_MI_SYS_TASK_DROP;
        DBG_WRN(769, "CamOs mem cache alloc fail!\n");
        goto RETURN_UNLOCK;
    }
    CamOsMemset(pstPortBufRes, 0, sizeof(MI_VDF_PortBufRes_t));
    pstInputTask->pastInputPortBufInfo[0]->u32SequenceNumber = pstOutputTask->pastOutputPortBufInfo[0]->u32SequenceNumber;
    CAM_OS_INIT_LIST_HEAD(&pstPortBufRes->nod);
    pstPortBufRes->bInited                    = TRUE;
    pstPortBufRes->stInBufInfo.u64Pts         = pstInputTask->pastInputPortBufInfo[0]->u64Pts;
    pstPortBufRes->stInBufInfo.pstSysBufInfo  = pstInputTask->pastInputPortBufInfo[0];
    pstPortBufRes->stInBufInfo.eBufStatus     = E_MI_VDF_BUF_READY;
    pstPortBufRes->stOutBufInfo.pstSysBufInfo = pstOutputTask->pastOutputPortBufInfo[0];
    pstPortBufRes->stOutBufInfo.eBufStatus    = E_MI_VDF_BUF_READY;
    pstPortBufRes->u32SequenceNumber          = pstOutputTask->pastOutputPortBufInfo[0]->u32SequenceNumber;
    MI_VDF_IMPL_TraceTime(&pstPortBufRes->stDebugTraceTime.stProcessInTime, FALSE);
    MI_VDF_IMPL_TraceTime(&pstPortBufRes->stDebugTraceTime.stProcessOutTime, FALSE);
    MI_VDF_IMPL_TraceTime(&pstPortBufRes->stDebugTraceTime.stGetBufDoneTime, FALSE);
    CAM_OS_LIST_ADD_TAIL(&pstPortBufRes->nod, &pstChnInfo->stBufList);
    CamOsAtomicIncReturn(&pstChnInfo->stAtomTask);
    CAM_OS_LIST_FOR_EACH_ENTRY(pstPortBufRes, &pstChnInfo->stBufList, nod)
    {
        DBG_KMSG(795, "chn %d, eInputBufstatus:%d, eOutputBufstatus:%d, sequenceNumber:%d, inbuf %p, outbuf %p\n", u32ChnId,
                 pstPortBufRes->stInBufInfo.eBufStatus, pstPortBufRes->stOutBufInfo.eBufStatus, pstPortBufRes->u32SequenceNumber,
                 pstPortBufRes->stInBufInfo.pstSysBufInfo, pstPortBufRes->stOutBufInfo.pstSysBufInfo);
    }
    s32Ret = E_MI_SYS_TASK_RUNING;

RETURN_UNLOCK:
    MI_VDF_IMPL_CHN_UNLOCK_WRITE(pstDevInfo, u32ChnId);
    DBG_TRACE(803, "ret= [0x%x]\n", s32Ret);
    return s32Ret;
}

static MI_S32 _MI_VDF_IMPL_BarrierInputTask(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                            mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    return MI_SUCCESS;
}

static mi_sys_TaskStatus_e _MI_VDF_IMPL_CheckInputTaskStatus(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                                             MI_U64 u32MillsecAfterTaskEnqueued, void *pUsrData)
{
    MI_VDF_IMPL_DevInfo_t *pstDevInfo = pUsrData;
    MI_U32 u32ChnId, u32DevId;
    MI_S32 s32Ret                      = E_MI_SYS_TASK_RUNING;
    MI_VDF_IMPL_ChnInfo_t *pstChnInfo  = NULL;
    MI_VDF_PortBufRes_t *pstPortBufRes = NULL;

    MI_BUG_ON(833, !pUsrData);
    MI_BUG_ON(834, !pstInputTask);
    MI_BUG_ON(835, !pstInputTask->pastInputPortBufInfo[0]);
    u32DevId = pstDevInfo->u32DevId;
    u32ChnId = pstInputTask->u16ChnId;
    DBG_TRACE(841, "");
    MI_VDF_IMPL_CHN_LOCK_READ(842, u32DevId, u32ChnId);
    pstChnInfo = &pstDevInfo->pstChnInfo[u32ChnId];
    CAM_OS_LIST_FOR_EACH_ENTRY(pstPortBufRes, &pstChnInfo->stBufList, nod)
    {
        if (pstInputTask->pastInputPortBufInfo[0]->u32SequenceNumber == pstPortBufRes->u32SequenceNumber)
        {
            if (pstPortBufRes->stInBufInfo.eBufStatus == E_MI_VDF_BUF_DROP)
            {
                s32Ret = E_MI_SYS_TASK_DROP;
            }
            else if (pstPortBufRes->stInBufInfo.eBufStatus == E_MI_VDF_BUF_DONE)
            {
                s32Ret = E_MI_SYS_TASK_DONE;
            }
            DBG_KMSG(862, "chn %d, Ret[0x%x], InputStatus:%d, OutputStatus:%d, sequenceNumber:%d\n", u32ChnId, s32Ret,
                     pstPortBufRes->stInBufInfo.eBufStatus, pstPortBufRes->stOutBufInfo.eBufStatus, pstPortBufRes->u32SequenceNumber);
            break;
        }
    }
    MI_VDF_IMPL_CHN_UNLOCK_READ(pstDevInfo, u32ChnId);
    DBG_TRACE(870, "ret= [0x%x]\n", s32Ret);
    return s32Ret;
}

static mi_sys_TaskStatus_e _MI_VDF_IMPL_DequeueInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                                         void *pUsrData)
{
    MI_VDF_IMPL_DevInfo_t *pstDevInfo  = pUsrData;
    MI_VDF_IMPL_ChnInfo_t *pstChnInfo  = NULL;
    MI_VDF_PortBufRes_t *pstPortBufRes = NULL;
    MI_U32 u32ChnId, u32DevId;
    MI_S32 s32Ret = E_MI_SYS_TASK_RUNING;

    MI_BUG_ON(885, !pUsrData);
    MI_BUG_ON(886, !pstInputTask);
    MI_BUG_ON(887, !pstInputTask->pastInputPortBufInfo[0]);
    DBG_TRACE(889, "");
    u32DevId = pstDevInfo->u32DevId;
    u32ChnId = pstInputTask->u16ChnId;
    MI_VDF_IMPL_CHN_LOCK_WRITE(895, u32DevId, u32ChnId);
    pstChnInfo = &pstDevInfo->pstChnInfo[u32ChnId];
    CAM_OS_LIST_FOR_EACH_ENTRY(pstPortBufRes, &pstChnInfo->stBufList, nod)
    {
        if (pstInputTask->pastInputPortBufInfo[0]->u32SequenceNumber == pstPortBufRes->u32SequenceNumber)
        {
            if (pstPortBufRes->stInBufInfo.eBufStatus == E_MI_VDF_BUF_DONE)
            {
                s32Ret = E_MI_SYS_TASK_DONE;
            }
            else
            {
                s32Ret = E_MI_SYS_TASK_DROP;
            }
            pstPortBufRes->stInBufInfo.eBufStatus = E_MI_VDF_BUF_DEL;
            MI_VDF_IMPL_TraceTime(&pstPortBufRes->stDebugTraceTime.stProcessInTime, TRUE);
            DBG_KMSG(913, "Ret[0x%x], chn %d, InputStatus:%d, OutputStatus:%d, sequenceNumber:%d\n", s32Ret, u32ChnId,
                     pstPortBufRes->stInBufInfo.eBufStatus, pstPortBufRes->stOutBufInfo.eBufStatus, pstPortBufRes->u32SequenceNumber);
            break;
        }
    }
    if (!pstDevInfo)
    {
        return MI_ERR_VDF_FAILED;
    }
    CamOsRwsemUpWrite(&pstDevInfo->astChnLock[u32ChnId]);
    return s32Ret;
}

static mi_sys_TaskStatus_e _MI_VDF_IMPL_CheckOutputTaskStatus(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask,
                                                              MI_U64 u32MillsecAfterTaskEnqueued, void *pUsrData)
{
    MI_VDF_IMPL_DevInfo_t *pstDevInfo = pUsrData;
    MI_U32 u32ChnId, u32DevId;
    MI_S32 s32Ret                      = E_MI_SYS_TASK_RUNING;
    MI_VDF_IMPL_ChnInfo_t *pstChnInfo  = NULL;
    MI_VDF_PortBufRes_t *pstPortBufRes = NULL;

    MI_BUG_ON(937, !pUsrData);
    MI_BUG_ON(938, !pstOutputTask);
    MI_BUG_ON(939, !pstOutputTask->pastOutputPortBufInfo[0]);
    u32DevId = pstDevInfo->u32DevId;
    u32ChnId = pstOutputTask->u16ChnId;
    DBG_TRACE(945, "");
    MI_VDF_IMPL_CHN_LOCK_READ(946, u32DevId, u32ChnId);
    pstChnInfo = &pstDevInfo->pstChnInfo[u32ChnId];
    CAM_OS_LIST_FOR_EACH_ENTRY(pstPortBufRes, &pstChnInfo->stBufList, nod)
    {
        if (pstOutputTask->pastOutputPortBufInfo[0]->u32SequenceNumber == pstPortBufRes->u32SequenceNumber)
        {
            if (pstPortBufRes->stOutBufInfo.eBufStatus == E_MI_VDF_BUF_DROP)
            {
                s32Ret = E_MI_SYS_TASK_DROP;
            }
            else if (pstPortBufRes->stOutBufInfo.eBufStatus == E_MI_VDF_BUF_DONE)
            {
                s32Ret = E_MI_SYS_TASK_DONE;
            }
            DBG_KMSG(966, "chn %d, Ret[0x%x], InputStatus:%d, OutputStatus:%d, sequenceNumber:%d\n", u32ChnId, s32Ret,
                     pstPortBufRes->stInBufInfo.eBufStatus, pstPortBufRes->stOutBufInfo.eBufStatus, pstPortBufRes->u32SequenceNumber);
            break;
        }
    }
    MI_VDF_IMPL_CHN_UNLOCK_READ(pstDevInfo, u32ChnId);
    DBG_TRACE(974, "ret= [0x%x]\n", s32Ret);
    return s32Ret;
}

static mi_sys_TaskStatus_e _MI_VDF_IMPL_DequeueOutputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask,
                                                          void *pUsrData)
{
    MI_VDF_IMPL_DevInfo_t *pstDevInfo = pUsrData;
    MI_U32 u32ChnId, u32DevId;
    MI_VDF_IMPL_ChnInfo_t *pstChnInfo  = NULL;
    MI_VDF_PortBufRes_t *pstPortBufRes = NULL;
    MI_S32 s32Ret                      = E_MI_SYS_TASK_RUNING;

    MI_BUG_ON(990, !pUsrData);
    MI_BUG_ON(991, !pstOutputTask);
    MI_BUG_ON(992, !pstOutputTask->pastOutputPortBufInfo[0]);
    u32DevId = pstDevInfo->u32DevId;
    u32ChnId = pstOutputTask->u16ChnId;
    DBG_TRACE(998, "");
    MI_VDF_IMPL_CHN_LOCK_WRITE(999, u32DevId, u32ChnId);
    pstChnInfo = &pstDevInfo->pstChnInfo[u32ChnId];
    CAM_OS_LIST_FOR_EACH_ENTRY(pstPortBufRes, &pstChnInfo->stBufList, nod)
    {
        if (pstOutputTask->pastOutputPortBufInfo[0]->u32SequenceNumber == pstPortBufRes->u32SequenceNumber)
        {
            if (pstPortBufRes->stOutBufInfo.eBufStatus == E_MI_VDF_BUF_DONE)
            {
                s32Ret = E_MI_SYS_TASK_DONE;
            }
            else
            {
                s32Ret = E_MI_SYS_TASK_DROP;
            }
            pstPortBufRes->stOutBufInfo.eBufStatus = E_MI_VDF_BUF_DEL;
            MI_VDF_IMPL_TraceTime(&pstPortBufRes->stDebugTraceTime.stProcessOutTime, TRUE);
            DBG_KMSG(1017, "chn %d, Ret[0x%x], InputStatus:%d, OutputStatus:%d, sequenceNumber:%d\n", u32ChnId, s32Ret,
                     pstPortBufRes->stInBufInfo.eBufStatus, pstPortBufRes->stOutBufInfo.eBufStatus, pstPortBufRes->u32SequenceNumber);
            break;
        }
    }
    if (!pstDevInfo)
    {
        return MI_ERR_VDF_FAILED;
    }
    CamOsRwsemUpWrite(&pstDevInfo->astChnLock[u32ChnId]);
    MI_BUG_ON(1025, CamOsAtomicRead(&pstChnInfo->stAtomTask) == 0);
    CamOsAtomicDecReturn(&pstChnInfo->stAtomTask);
    if (pstDevInfo->IsSuspend)
    {
        CamOsConditionWakeUpAll(&pstDevInfo->stSuspendWait);
    }
    if (pstDevInfo->astAllTaskDoneWait[u32ChnId])
    {
        CamOsConditionWakeUpAll(&pstDevInfo->astAllTaskDoneWait[u32ChnId]);
    }
    return s32Ret;
}

static MI_S32 _MI_VDF_IMPL_OnGetInputPortBindCapability(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort,
                                                        mi_sys_BindChnPort_t *pstChnPeerOutputPort, mi_sys_PortBindCaps_t *pstPortBindCaps,
                                                        void *pUsrData)
{
    MI_BUG_ON(1050, !pstPortBindCaps);
    pstPortBindCaps->u16ExtSupportedBindMode = E_MI_SYS_BIND_TYPE_FRAME_BASE;
    return MI_SUCCESS;
}

static MI_BOOL _MI_VDF_IMPL_OnSupportOutputTaskReorder(void)
{
    return TRUE;
}

static MI_S32 _MI_VDF_IMPL_Suspend(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId, struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ,
                                   MI_SYS_PmMode_e ePmMode, void *pUsrData)
{
    return MI_SUCCESS;
}

static MI_S32 _MI_VDF_IMPL_Resume(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId, struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ,
                                  MI_SYS_PmMode_e ePmMode, void *pUsrData)
{
    MI_VDF_IMPL_DevInfo_t *pstDevInfo = pUsrData;

    MI_BUG_ON(1081, !pUsrData);
    MI_VDF_IMPL_DEV_LOCK(pstDevInfo->u32DevId);
    pstDevInfo->IsSuspend = FALSE;
    MI_VDF_IMPL_DEV_UNLOCK(pstDevInfo->u32DevId);
    return MI_SUCCESS;
}

static MI_U32 _MI_VDF_IMPL_IsTaskDone(MI_VDF_IMPL_DevInfo_t *pstDevInfo)
{
    MI_BOOL bDone                      = TRUE;
    MI_VDF_IMPL_ChnInfo_t *pstChnInfo  = NULL;
    MI_VDF_PortBufRes_t *pstPortBufRes = NULL;
    MI_U32 u32ChnId, u32DevId;

    u32DevId = pstDevInfo->u32DevId;
    for (u32ChnId = 0; u32ChnId < pstDevInfo->u32DevChnNum; u32ChnId++)
    {
        pstChnInfo = &pstDevInfo->pstChnInfo[u32ChnId];
        if (pstChnInfo->bChnEnable)
        {
            MI_VDF_IMPL_CHN_LOCK_READ(1103, u32DevId, u32ChnId);
            if (!CAM_OS_LIST_EMPTY(&pstChnInfo->stBufList))
            {
                CAM_OS_LIST_FOR_EACH_ENTRY(pstPortBufRes, &pstChnInfo->stBufList, nod)
                {
                    if (pstPortBufRes->stInBufInfo.eBufStatus != E_MI_VDF_BUF_DEL || pstPortBufRes->stOutBufInfo.eBufStatus != E_MI_VDF_BUF_DEL)
                    {
                        DBG_WRN(1112, "chn%d: wait task done 100ms\n", u32ChnId);
                        MI_VDF_IMPL_CHN_UNLOCK_READ(pstDevInfo, u32ChnId);
                        return FALSE;
                    }
                }
            }
            MI_VDF_IMPL_CHN_UNLOCK_READ(pstDevInfo, u32ChnId);
        }
    }
    DBG_WRN(1121, "task finish\n");
    return bDone;
}

static MI_U32 _MI_VDF_IMPL_SuspendNotify(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId, void *pUsrData)
{
    MI_VDF_IMPL_DevInfo_t *pstDevInfo = pUsrData;
    MI_S32 s32Ret;

    MI_BUG_ON(1133, !pUsrData);
    MI_VDF_IMPL_DEV_LOCK(pstDevInfo->u32DevId);
    pstDevInfo->IsSuspend = TRUE;
    if (pstDevInfo->pstDebugShareInfo)
    {
        pstDevInfo->pstDebugShareInfo->eStatus = E_MI_VDF_DBG_STATUS_IDLE;
    }
    MI_VDF_IMPL_DEV_UNLOCK(pstDevInfo->u32DevId);
    s32Ret = CamOsConditionTimedWait(&pstDevInfo->stSuspendWait, _MI_VDF_IMPL_IsTaskDone(pstDevInfo), MI_VDF_IMPL_WAIT_TASK_MS);
    if (s32Ret == CAM_OS_TIMEOUT)
    {
        DBG_ERR(1145, "condition timeout wait\n");
        MI_VDF_IMPL_DEV_LOCK(pstDevInfo->u32DevId);
        pstDevInfo->IsSuspend = FALSE;
        MI_VDF_IMPL_DEV_UNLOCK(pstDevInfo->u32DevId);
        return MI_ERR_VDF_FAILED;
    }
    return MI_SUCCESS;
}

static MI_U32 _MI_VDF_IMPL_ResumeNotify(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId, void *pUsrData)
{
    return MI_SUCCESS;
}

MI_S32 MI_VDF_IMPL_CreateDev(MI_U32 u32DevId, MI_VDF_Mma_t *pstDebugShareMma)
{
    MI_S32 s32Ret                      = MI_SUCCESS;
    MI_VDF_IMPL_DevInfo_t *pstDevInfo  = NULL;
    mi_sys_ModuleDevInfo_t *pstModInfo = NULL;
    MI_U32 u32ChnId;
    MI_S8 as8Name[MI_VDF_IMPL_NAME_LEN] = {0};
    MI_U32 u32Needed;

    if (!g_stDevMgr.bInit)
    {
        DBG_ERR(1173, "MI VDF Not Init\n");
        return MI_ERR_VDF_FAILED;
    }
    if (!MI_VDF_IMPL_ID_VALID(u32DevId, 0))
    {
        DBG_ERR(1173, "Dev:%d is out of range!\n", u32DevId);
        return MI_ERR_VDF_FAILED;
    }
    MI_VDF_IMPL_DEV_LOCK(u32DevId);
    DBG_KMSG(1176, "Enter\n");
    if (_MI_VDF_IMPL_GetDevInfo(u32DevId))
    {
        DBG_ERR(1176, "Dev:%d is already created!\n", u32DevId);
        MI_VDF_IMPL_DEV_UNLOCK(u32DevId);
        return MI_ERR_VDF_FAILED;
    }
    pstDevInfo = CamOsMemAlloc(sizeof(MI_VDF_IMPL_DevInfo_t));
    if (!pstDevInfo)
    {
        DBG_ERR(1181, "fail to alloc mem!\n");
        s32Ret = MI_ERR_VDF_NOMEM;
        goto __exit_unlock;
    }
    CamOsMemset(pstDevInfo, 0, sizeof(MI_VDF_IMPL_DevInfo_t));
    pstDevInfo->eModuleId    = E_MI_MODULE_ID_VDF;
    pstDevInfo->u32DevId     = u32DevId;
    pstDevInfo->u32DevChnNum = MI_VDF_IMPL_MAX_CHN_NUM;
    pstDevInfo->pstChnInfo   = CamOsMemAlloc(sizeof(MI_VDF_IMPL_ChnInfo_t) * MI_VDF_IMPL_MAX_CHN_NUM);
    if (!pstDevInfo->pstChnInfo)
    {
        DBG_ERR(1194, "fail to alloc mem!\n");
        s32Ret = MI_ERR_VDF_NOMEM;
        goto __release_dev;
    }
    CamOsMemset(pstDevInfo->pstChnInfo, 0, sizeof(MI_VDF_IMPL_ChnInfo_t) * MI_VDF_IMPL_MAX_CHN_NUM);
    for (u32ChnId = 0; u32ChnId < MI_VDF_IMPL_MAX_CHN_NUM; u32ChnId++)
    {
        CamOsRwsemInit(&pstDevInfo->astChnLock[u32ChnId]);
        CamOsConditionInit(&pstDevInfo->astAllTaskDoneWait[u32ChnId]);
        CAM_OS_INIT_LIST_HEAD(&pstDevInfo->pstChnInfo[u32ChnId].stBufList);
    }
    CamOsConditionInit(&pstDevInfo->stSuspendWait);
    pstModInfo = CamOsMemAlloc(sizeof(mi_sys_ModuleDevInfo_t));
    if (!pstModInfo)
    {
        DBG_ERR(1211, "fail to alloc mem\n");
        s32Ret = MI_ERR_VDF_NOMEM;
        goto __release_chn;
    }
    CamOsMemset(pstModInfo, 0, sizeof(mi_sys_ModuleDevInfo_t));
    pstModInfo->eModuleId          = E_MI_MODULE_ID_VDF;
    pstModInfo->u8DevId            = u32DevId;
    pstModInfo->u16DevChnNum       = MI_VDF_IMPL_MAX_CHN_NUM;
    pstModInfo->u8DevInputPortNum  = 1;
    pstModInfo->u8DevOutputPortNum = 1;
    pstModInfo->u8DevPassNum       = 1;

    pstModInfo->astDevPassOps[0].OnPmSuspendNotify                = _MI_VDF_IMPL_SuspendNotify;
    pstModInfo->astDevPassOps[0].OnPmResumeNotify                 = _MI_VDF_IMPL_ResumeNotify;
    pstModInfo->astDevPassOps[0].OnSuspend                        = _MI_VDF_IMPL_Suspend;
    pstModInfo->astDevPassOps[0].OnResume                         = _MI_VDF_IMPL_Resume;
    pstModInfo->astDevPassOps[0].OnPreProcessInputTask            = _MI_VDF_IMPL_OnPreProcessInputTask;
    pstModInfo->astDevPassOps[0].BarrierInputTask                 = _MI_VDF_IMPL_BarrierInputTask;
    pstModInfo->astDevPassOps[0].EnqueueInputTask                 = _MI_VDF_IMPL_EnqueueInputTask;
    pstModInfo->astDevPassOps[0].CheckInputTaskStatus             = _MI_VDF_IMPL_CheckInputTaskStatus;
    pstModInfo->astDevPassOps[0].DequeueInputTask                 = _MI_VDF_IMPL_DequeueInputTask;
    pstModInfo->astDevPassOps[0].CheckOutputTaskStatus            = _MI_VDF_IMPL_CheckOutputTaskStatus;
    pstModInfo->astDevPassOps[0].DequeueOutputTask                = _MI_VDF_IMPL_DequeueOutputTask;
    pstModInfo->astDevPassOps[0].OnGetInputPortBindCapability     = _MI_VDF_IMPL_OnGetInputPortBindCapability;
    pstModInfo->astDevPassOps[0].OnGetOutputPortBindCapability    = NULL;
    pstModInfo->astDevPassOps[0].OnBindInputPort                  = NULL;
    pstModInfo->astDevPassOps[0].OnBindOutputPort                 = NULL;
    pstModInfo->astDevPassOps[0].OnUnBindInputPort                = NULL;
    pstModInfo->astDevPassOps[0].OnUnBindOutputPort               = NULL;
    pstModInfo->astDevPassOps[0].force_accept_multi_inputtsk_count = 32;
    pstModInfo->astDevPassOps[0].OnSupportOutputTaskReorder       = _MI_VDF_IMPL_OnSupportOutputTaskReorder;

    pstDevInfo->hDevSysHandle =
        g_miSysInternalApis.mi_sys_RegisterDev(pstModInfo, pstDevInfo, &g_stModRefDbgParam, MI_DEVICE_GetSelfDir_vdf());
    if (pstDevInfo->hDevSysHandle)
    {
        u32Needed = CamOsSnprintf(as8Name, sizeof(as8Name), "vdf_share_buf");
        if (u32Needed >= sizeof(as8Name))
        {
            DBG_WRN(1257, "Need %d bytes, but the buffer only has %zu bytes\n", u32Needed, sizeof(as8Name));
        }
        s32Ret = MI_VDF_IMPL_MmaAlloc(pstDevInfo, as8Name, &pstDevInfo->stDebugShareMma, sizeof(MI_VDF_DebugShareInfo_t), FALSE, FALSE);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(1263, "Cannot alloc mem\n");
            goto __unregiter;
        }
        CamOsMemset(pstDevInfo->stDebugShareMma.pVirAddr, 0, sizeof(MI_VDF_DebugShareInfo_t));
        pstDevInfo->pstDebugShareInfo = pstDevInfo->stDebugShareMma.pVirAddr;
        CamOsMemset(as8Name, 0, sizeof(as8Name));
        u32Needed = CamOsSnprintf(as8Name, sizeof(as8Name), "vdf_dump_buf");
        if (u32Needed >= sizeof(as8Name))
        {
            DBG_WRN(1275, "Need %d bytes, but the buffer only has %zu bytes\n", u32Needed, sizeof(as8Name));
        }
        s32Ret = MI_VDF_IMPL_MmaAlloc(pstDevInfo, as8Name, &pstDevInfo->stDumpMma, MI_VDF_IMPL_DUMP_BUF_SIZE, FALSE, FALSE);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(1281, "Cannot alloc mem\n");
            goto __unregiter;
        }
        pstDevInfo->pstDebugShareInfo->stDumpBuf.phyAddr    = pstDevInfo->stDumpMma.phyAddr;
        pstDevInfo->pstDebugShareInfo->stDumpBuf.u32BufSize = pstDevInfo->stDumpMma.u32BufSize;
        CamOsMemcpy(pstDebugShareMma, &pstDevInfo->stDebugShareMma, sizeof(MI_VDF_Mma_t));
        CAM_OS_LIST_ADD_TAIL(&pstDevInfo->list, &g_stDevMgr.listDevInfoHead);
        goto __exit_unlock;
    }
    else
    {
        s32Ret = MI_ERR_VDF_FAILED;
        DBG_ERR(1293, "fail to create dev %d\n", u32DevId);
        goto __release_chn;
    }

__unregiter:
    MI_VDF_IMPL_MmaFree(pstDevInfo, &pstDevInfo->stDumpMma, FALSE);
    MI_VDF_IMPL_MmaFree(pstDevInfo, &pstDevInfo->stDebugShareMma, FALSE);
    g_miSysInternalApis.mi_sys_UnRegisterDev(pstDevInfo->hDevSysHandle);
    s32Ret = MI_ERR_VDF_NOMEM;
__release_chn:
    CamOsMemRelease(pstDevInfo->pstChnInfo);
__release_dev:
    for (u32ChnId = 0; u32ChnId < MI_VDF_IMPL_MAX_CHN_NUM; u32ChnId++)
    {
        CamOsRwsemDeinit(&pstDevInfo->astChnLock[u32ChnId]);
        CamOsConditionDeinit(&pstDevInfo->astAllTaskDoneWait[u32ChnId]);
    }
    CamOsConditionDeinit(&pstDevInfo->stSuspendWait);
    CamOsMemRelease(pstDevInfo);
__exit_unlock:
    if (pstModInfo)
    {
        CamOsMemRelease(pstModInfo);
    }
    MI_VDF_IMPL_DEV_UNLOCK(u32DevId);
    DBG_KMSG(1321, "Exit: ret= [0x%x]\n", s32Ret);
    return s32Ret;
}

MI_S32 MI_VDF_IMPL_DestroyDev(MI_U32 u32DevId)
{
    MI_S32 s32Ret                     = MI_SUCCESS;
    MI_VDF_IMPL_DevInfo_t *pstDevInfo = NULL;
    MI_U32 u32ChnId;

    if (!g_stDevMgr.bInit)
    {
        DBG_ERR(1331, "MI VDF Not Init\n");
        return MI_ERR_VDF_FAILED;
    }
    if (!MI_VDF_IMPL_ID_VALID(u32DevId, 0))
    {
        DBG_ERR(1331, "Dev:%d is out of range!\n", u32DevId);
        return MI_ERR_VDF_FAILED;
    }
    MI_VDF_IMPL_DEV_LOCK(u32DevId);
    DBG_KMSG(1334, "Enter\n");
    pstDevInfo = _MI_VDF_IMPL_GetDevInfo(u32DevId);
    if (!pstDevInfo)
    {
        DBG_ERR(1339, "Cannot find DevInfo\n");
        MI_VDF_IMPL_DEV_UNLOCK(u32DevId);
        return s32Ret;
    }
    if (pstDevInfo->pstDebugShareInfo)
    {
        pstDevInfo->pstDebugShareInfo->bCreate = FALSE;
        pstDevInfo->bClosing                   = TRUE;
        while (pstDevInfo->bDebugBusy)
        {
            MI_VDF_IMPL_DEV_UNLOCK(u32DevId);
            DBG_WRN(1350, "waiting for debug!\n");
            CamOsMsSleep(10);
            MI_VDF_IMPL_DEV_LOCK(u32DevId);
        }
        pstDevInfo->pstDebugShareInfo = NULL;
        MI_VDF_IMPL_MmaFree(pstDevInfo, &pstDevInfo->stDumpMma, FALSE);
        MI_VDF_IMPL_MmaFree(pstDevInfo, &pstDevInfo->stDebugShareMma, FALSE);
    }
    for (u32ChnId = 0; u32ChnId < MI_VDF_IMPL_MAX_CHN_NUM; u32ChnId++)
    {
        CamOsRwsemDownWrite(&pstDevInfo->astChnLock[u32ChnId]);
        CamOsRwsemUpWrite(&pstDevInfo->astChnLock[u32ChnId]);
    }
    CAM_OS_LIST_DEL(&pstDevInfo->list);
    MI_VDF_IMPL_DEV_UNLOCK(u32DevId);
    g_miSysInternalApis.mi_sys_UnRegisterDev(pstDevInfo->hDevSysHandle);
    CamOsMemRelease(pstDevInfo->pstChnInfo);
    for (u32ChnId = 0; u32ChnId < MI_VDF_IMPL_MAX_CHN_NUM; u32ChnId++)
    {
        CamOsRwsemDeinit(&pstDevInfo->astChnLock[u32ChnId]);
        CamOsConditionDeinit(&pstDevInfo->astAllTaskDoneWait[u32ChnId]);
    }
    CamOsConditionDeinit(&pstDevInfo->stSuspendWait);
    CamOsMemRelease(pstDevInfo);
    DBG_KMSG(1373, "Exit: ret= [0x%x]\n", s32Ret);
    return s32Ret;
}

MI_S32 MI_VDF_IMPL_StartChn(MI_U32 u32DevId, MI_U32 u32ChnId, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf)
{
    MI_S32 s32Ret                     = MI_SUCCESS;
    MI_VDF_IMPL_DevInfo_t *pstDevInfo = NULL;
    MI_VDF_IMPL_ChnInfo_t *pstChnInfo = NULL;
    MI_U32 u32PortId                  = 0;

    MI_VDF_IMPL_CHN_LOCK_WRITE(1384, u32DevId, u32ChnId);
    DBG_KMSG(1385, "Enter\n");
    pstDevInfo = _MI_VDF_IMPL_GetDevInfo(u32DevId);
    if (!pstDevInfo)
    {
        DBG_ERR(1390, "Cannot find DevInfo\n");
        return MI_ERR_VDF_FAILED;
    }
    pstChnInfo = &pstDevInfo->pstChnInfo[u32ChnId];
    if (pstChnInfo->eChnStatus == E_MI_VDF_STATUS_START)
    {
        DBG_WRN(1398, "chn %d is starting\n", u32ChnId);
        MI_VDF_IMPL_CHN_UNLOCK_WRITE(pstDevInfo, u32ChnId);
        return s32Ret;
    }
    if (pstChnInfo->eChnStatus == E_MI_VDF_STATUS_DESTROY)
    {
        DBG_ERR(1398, "chn %d is not created\n", u32ChnId);
        MI_VDF_IMPL_CHN_UNLOCK_WRITE(pstDevInfo, u32ChnId);
        return MI_ERR_VDF_FAILED;
    }
    pstChnInfo->eChnStatus = E_MI_VDF_STATUS_START;
    MI_VDF_IMPL_CHN_UNLOCK_WRITE(pstDevInfo, u32ChnId);
    g_miSysInternalApis.mi_sys_EnableInputPort(pstDevInfo->hDevSysHandle, u32ChnId, 0, u32PortId);
    g_miSysInternalApis.mi_sys_EnableOutputPort(pstDevInfo->hDevSysHandle, u32ChnId, 0, u32PortId);
    g_miSysInternalApis.mi_sys_EnableChannel(pstDevInfo->hDevSysHandle, u32ChnId);
    g_miSysInternalApis.mi_sys_SetInputPortBufExtConf(pstDevInfo->hDevSysHandle, u32ChnId, 0, u32PortId, pstBufExtraConf);
    pstChnInfo->bChnEnable = TRUE;
    DBG_KMSG(1412, "Exit: ret= [0x%x]\n", s32Ret);
    return s32Ret;
}

MI_S32 MI_VDF_IMPL_StopChn(MI_U32 u32DevId, MI_U32 u32ChnId, MI_BOOL bWaitTask)
{
    MI_S32 s32Ret                      = MI_SUCCESS;
    MI_VDF_IMPL_DevInfo_t *pstDevInfo  = NULL;
    MI_VDF_IMPL_ChnInfo_t *pstChnInfo  = NULL;
    MI_U32 u32PortId                   = 0;
    MI_VDF_PortBufRes_t *pstPortBufRes = NULL, *n = NULL;
    MI_U32 u32SequenceNumber;
    MI_VDF_BufType_e eInStatus;
    MI_VDF_BufType_e eOutStatus;
    CamOsRet_e eRet;

    MI_VDF_IMPL_CHN_LOCK_WRITE(1424, u32DevId, u32ChnId);
    DBG_KMSG(1426, "Enter\n");
    pstDevInfo = _MI_VDF_IMPL_GetDevInfo(u32DevId);
    if (!pstDevInfo)
    {
        DBG_ERR(1430, "Cannot find DevInfo\n");
        return MI_ERR_VDF_FAILED;
    }
    pstChnInfo = &pstDevInfo->pstChnInfo[u32ChnId];
    if (pstChnInfo->eChnStatus != E_MI_VDF_STATUS_START)
    {
        DBG_WRN(1439, "chn %d do not start, chn_status= %d\n", u32ChnId, pstChnInfo->eChnStatus);
        MI_VDF_IMPL_CHN_UNLOCK_WRITE(pstDevInfo, u32ChnId);
        return MI_ERR_VDF_FAILED;
    }
    g_miSysInternalApis.mi_sys_DisableChannel(pstDevInfo->hDevSysHandle, u32ChnId);
    g_miSysInternalApis.mi_sys_DisableInputPort(pstDevInfo->hDevSysHandle, u32ChnId, 0, u32PortId, 0);
    g_miSysInternalApis.mi_sys_DisableOutputPort(pstDevInfo->hDevSysHandle, u32ChnId, 0, u32PortId, 0);
    pstChnInfo->eChnStatus = E_MI_VDF_STATUS_STOP;
    pstChnInfo->bChnEnable = FALSE;
    if (!CAM_OS_LIST_EMPTY(&pstChnInfo->stBufList))
    {
        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstPortBufRes, n, &pstChnInfo->stBufList, nod)
        {
            if (pstPortBufRes->stInBufInfo.eBufStatus == E_MI_VDF_BUF_READY
                || (!bWaitTask && pstPortBufRes->stInBufInfo.eBufStatus == E_MI_VDF_BUF_GETED))
            {
                pstPortBufRes->stInBufInfo.eBufStatus = E_MI_VDF_BUF_DROP;
            }
            if (pstPortBufRes->stOutBufInfo.eBufStatus == E_MI_VDF_BUF_READY
                || (!bWaitTask && pstPortBufRes->stOutBufInfo.eBufStatus == E_MI_VDF_BUF_GETED))
            {
                pstPortBufRes->stOutBufInfo.eBufStatus = E_MI_VDF_BUF_DROP;
            }
        }
    }
    while (!CAM_OS_LIST_EMPTY(&pstChnInfo->stBufList))
    {
        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstPortBufRes, n, &pstChnInfo->stBufList, nod)
        {
            if (pstPortBufRes->stInBufInfo.eBufStatus == E_MI_VDF_BUF_DEL && pstPortBufRes->stOutBufInfo.eBufStatus == E_MI_VDF_BUF_DEL)
            {
                DBG_KMSG(1476, "del chn:%d nod, sequenceNumber:%d, \n", u32ChnId, pstPortBufRes->u32SequenceNumber);
                CAM_OS_LIST_DEL(&pstPortBufRes->nod);
                CamOsMemCacheFree(&gp_stPortBufResMemcache, pstPortBufRes);
            }
            else
            {
                u32SequenceNumber = pstPortBufRes->u32SequenceNumber;
                eInStatus         = pstPortBufRes->stInBufInfo.eBufStatus;
                eOutStatus        = pstPortBufRes->stOutBufInfo.eBufStatus;
                MI_VDF_IMPL_CHN_UNLOCK_WRITE(pstDevInfo, u32ChnId);
                pstDevInfo->abIsWaitTaskDone[u32ChnId] = TRUE;
                g_miSysInternalApis.mi_sys_NotifyWakeupIsrEvent(pstDevInfo->hDevSysHandle, 0, -1, FALSE);
                eRet = CamOsConditionTimedWait(&pstDevInfo->astAllTaskDoneWait[u32ChnId], CamOsAtomicRead(&pstChnInfo->stAtomTask) == 0,
                                                 MI_VDF_IMPL_WAIT_TASK_MS);
                if (eRet == CAM_OS_TIMEOUT)
                {
                    DBG_ERR(1489, "chn%d condition timeout wait, sequenceNumber:%d, input status %d, output status %d\n", u32ChnId,
                            u32SequenceNumber, eInStatus, eOutStatus);
                }
                pstDevInfo->abIsWaitTaskDone[u32ChnId] = FALSE;
                MI_VDF_IMPL_CHN_LOCK_WRITE(1494, u32DevId, u32ChnId);
                if (bWaitTask && fatal_signal_pending(current))
                {
                    bWaitTask = FALSE;
                    CAM_OS_LIST_FOR_EACH_ENTRY(pstPortBufRes, &pstChnInfo->stBufList, nod)
                    {
                        if (pstPortBufRes->stInBufInfo.eBufStatus == E_MI_VDF_BUF_GETED)
                        {
                            pstPortBufRes->stInBufInfo.eBufStatus = E_MI_VDF_BUF_DROP;
                        }
                        if (pstPortBufRes->stOutBufInfo.eBufStatus == E_MI_VDF_BUF_GETED)
                        {
                            pstPortBufRes->stOutBufInfo.eBufStatus = E_MI_VDF_BUF_DROP;
                        }
                    }
                }
                break;
            }
        }
    }
    MI_VDF_IMPL_CHN_UNLOCK_WRITE(pstDevInfo, u32ChnId);
    DBG_KMSG(1500, "Exit: ret= [0x%x]\n", s32Ret);
    return s32Ret;
}

MI_S32 MI_VDF_IMPL_CreateChn(MI_U32 u32DevId, MI_U32 u32ChnId, MI_VDF_InputPortAttr_t *pstInputPortAttr,
                             MI_VDF_OutputPortAttr_t *pstOutputPortAttr)
{
    MI_VDF_IMPL_DevInfo_t *pstDevInfo = NULL;
    MI_VDF_IMPL_ChnInfo_t *pstChnInfo = NULL;
    MI_S32 s32Ret                     = MI_SUCCESS;

    MI_VDF_IMPL_CHN_LOCK_WRITE(1511, u32DevId, u32ChnId);
    DBG_KMSG(1512, "Enter\n");
    pstDevInfo = _MI_VDF_IMPL_GetDevInfo(u32DevId);
    if (!pstDevInfo)
    {
        DBG_ERR(1517, "Cannot find DevInfo\n");
        return MI_ERR_VDF_FAILED;
    }
    pstChnInfo = &pstDevInfo->pstChnInfo[u32ChnId];
    if (pstChnInfo->eChnStatus == E_MI_VDF_STATUS_START)
    {
        DBG_ERR(1517, "Chn %d is still starting\n", u32ChnId);
        s32Ret = MI_ERR_VDF_CHN_NOT_STOPED;
        goto __exit_fun;
    }
    pstChnInfo->u32ChnId = u32ChnId;
    pstChnInfo->u32DevId = u32DevId;
    if (pstOutputPortAttr->eBufType != E_MI_SYS_BUFDATA_RAW || pstOutputPortAttr->u32Size == 0)
    {
        DBG_ERR(1529, "Buf config is error, type= %d, size= %d\n", pstOutputPortAttr->eBufType, pstOutputPortAttr->u32Size);
        s32Ret = MI_ERR_VDF_FAILED;
        goto __exit_fun;
    }
    CamOsMemcpy(&pstChnInfo->stOutputPortAttr, pstOutputPortAttr, sizeof(MI_VDF_OutputPortAttr_t));
    CamOsMemcpy(&pstChnInfo->stInputPortAttr, pstInputPortAttr, sizeof(MI_VDF_InputPortAttr_t));
    CamOsAtomicSet(&pstChnInfo->stAtomTask, 0);
    CAM_OS_INIT_LIST_HEAD(&pstChnInfo->stBufList);
    pstChnInfo->eChnStatus = E_MI_VDF_STATUS_CREATED;

__exit_fun:
    MI_VDF_IMPL_CHN_UNLOCK_WRITE(pstDevInfo, u32ChnId);
    DBG_KMSG(1543, "Exit: ret= [0x%x]\n", s32Ret);
    return s32Ret;
}

MI_S32 MI_VDF_IMPL_DestroyChn(MI_U32 u32DevId, MI_U32 u32ChnId)
{
    MI_S32 s32Ret                     = MI_SUCCESS;
    MI_VDF_IMPL_DevInfo_t *pstDevInfo = NULL;
    MI_VDF_IMPL_ChnInfo_t *pstChnInfo = NULL;

    MI_VDF_IMPL_CHN_LOCK_WRITE(1554, u32DevId, u32ChnId);
    DBG_TRACE(1555, "");
    pstDevInfo = _MI_VDF_IMPL_GetDevInfo(u32DevId);
    if (!pstDevInfo)
    {
        DBG_ERR(1560, "Cannot find DevInfo\n");
        return MI_ERR_VDF_FAILED;
    }
    pstChnInfo = &pstDevInfo->pstChnInfo[u32ChnId];
    if (pstChnInfo->eChnStatus == E_MI_VDF_STATUS_DESTROY)
    {
        DBG_WRN(1569, "Chn %d had been destroyed!\n", u32ChnId);
        goto __exit_unlock;
    }
    if (pstChnInfo->eChnStatus == E_MI_VDF_STATUS_START)
    {
        DBG_ERR(1575, "Chn %d is still starting\n", u32ChnId);
        s32Ret = MI_ERR_VDF_CHN_NOT_STOPED;
        goto __exit_unlock;
    }
    CamOsMemset(pstChnInfo, 0, sizeof(MI_VDF_IMPL_ChnInfo_t));
    CAM_OS_INIT_LIST_HEAD(&pstChnInfo->stBufList);

__exit_unlock:
    DBG_TRACE(1583, "ret= [0x%x]\n", s32Ret);
    MI_VDF_IMPL_CHN_UNLOCK_WRITE(pstDevInfo, u32ChnId);
    return s32Ret;
}
