#include "cam_os_wrapper.h"
#include "cam_os_condition.h"
#include "mi_common_datatype.h"
#include "internal/kernel/mi_common_internal.h"
#include "internal/kernel/mi_print.h"
#include "mi_sys_datatype.h"
#include "mi_shadow_datatype.h"
#include "sys/mi_sys_internal.h"
#include "sys/mi_sys_internal_rel.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "mi_shadow_impl.h"

#define MI_PRINT_MATCH IS_PRINT_MATCH_shadow

MI_BOOL IS_PRINT_MATCH_shadow(int level, const char *file, const char *func);

#define SHADOW_DRV_HANDLE(hShadow) ((MI_SYS_DRV_HANDLE)(MI_U32)(hShadow))

#define SHADOW_QUEUE_BUF_CNT       2
#define SHADOW_SUSPEND_CHN_CNT     16
#define SHADOW_WAIT_TIMEOUT_MS     100
#define SHADOW_DISABLE_PORT_DELAY  1000
#define SHADOW_IDR_MAX             0x800
#define SHADOW_INPUT_HANDLE_START  0x40
#define SHADOW_INPUT_HANDLE_END    0x3ff
#define SHADOW_OUTPUT_HANDLE_START 0x400
#define SHADOW_OUTPUT_HANDLE_END   0x7ff
#define SHADOW_BIND_MODES          (E_MI_SYS_BIND_TYPE_FRAME_BASE | E_MI_SYS_BIND_TYPE_REALTIME | E_MI_SYS_BIND_TYPE_HW_RING)

typedef struct MI_SHADOW_IMPL_DevMgr_s
{
    struct CamOsListHead_t listDevInfoHead;
    CamOsIdr_t buf_info_idr;
    CamOsTsem_t idr_mutex;
    CamOsCondition_t rw_lock_waitqueue;
    MI_S32 s32RWCount;
    CamOsRwsem_t rw_sem;
    MI_BOOL bInit;
} MI_SHADOW_IMPL_DevMgr_t;

MI_SHADOW_IMPL_DevMgr_t     g_stDevMgr;
MI_SHADOW_ModRefOpsParam_t *gp_stMiShadowModRefDbgParam;
static CamOsMutex_t         g_miShadowChangeStatusMute;

static MI_SYS_BufInfo_t *_MI_SHADOW_IMPL_GetSysBufInfo(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_SYS_BUF_HANDLE hBufHandle, MI_BOOL bFlushCache);
static char *_MI_SHADOW_IMPL_ParaseShadowBufStatus(MI_SHADOW_IMPL_BufStatus_e status);
static MI_BOOL _MI_SHADOW_IMPL_CheckDevExist(MI_SHADOW_IMPL_DevInfo_t *pd);
static int _MI_SHADOW_IMPL_UnRegisterDev(MI_SHADOW_IMPL_DevInfo_t *pstDevInfo);

void MI_SHADOW_IMPL_DevInfoReadLock(void)
{
    CamOsRwsemDownRead(&g_stDevMgr.rw_sem);
}

void MI_SHADOW_IMPL_DevInfoReadUnlock(void)
{
    CamOsRwsemUpRead(&g_stDevMgr.rw_sem);
}

void MI_SHADOW_IMPL_DevInfoWriteLock(void)
{
    CamOsRwsemDownWrite(&g_stDevMgr.rw_sem);
}

void MI_SHADOW_IMPL_DevInfoWriteUnlock(void)
{
    CamOsRwsemUpWrite(&g_stDevMgr.rw_sem);
}

static MI_BOOL _MI_SHADOW_IMPL_BufQueueListCheckStlExist(MI_SHADOW_IMPL_PortBufResQueue_t *queue, MI_SHADOW_IMPL_BufInfoQueueStl_t *stl)
{
    MI_SHADOW_IMPL_BufInfoQueueStl_t *tstl = NULL;

    CAM_OS_LIST_FOR_EACH_ENTRY(tstl, &queue->list, list)
    {
        if (tstl == stl)
        {
            return TRUE;
        }
    }

    return FALSE;
}

static MI_SHADOW_IMPL_BufStatus_e _MI_SHADOW_IMPL_BufQueueSetStlStatus(MI_SHADOW_IMPL_BufInfoQueueStl_t *stl, MI_SHADOW_IMPL_BufStatus_e status)
{
    stl->status = status;

    return stl->status;
}

static int _MI_SHADOW_IMPL_BufQueuePutStl(MI_SHADOW_IMPL_PortBufResQueue_t *queue, MI_SHADOW_IMPL_BufInfoQueueStl_t *stl)
{
    if (_MI_SHADOW_IMPL_BufQueueListCheckStlExist(queue, stl))
    {
        DBG_WRN(231, "Buf already exist, status %d\n", stl->status);
        return 0;
    }

    CAM_OS_LIST_ADD_TAIL(&stl->list, &queue->list);

    return 0;
}

static MI_SHADOW_IMPL_BufInfoQueueStl_t *_MI_SHADOW_IMPL_BufQueueGetStlByStatus(MI_SHADOW_IMPL_PortBufResQueue_t *queue, MI_SHADOW_IMPL_BufStatus_e status)
{
    MI_SHADOW_IMPL_BufInfoQueueStl_t *p = NULL, *n = NULL;
    MI_SHADOW_IMPL_BufInfoQueueStl_t *stl = NULL;

    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(p, n, &queue->list, list)
    {
        if (p->status == status)
        {
            stl = p;
            CAM_OS_LIST_DEL(&stl->list);
            break;
        }
    }

    return stl;
}

static MI_BOOL _MI_SHADOW_IMPL_BufConfEqual(const MI_SYS_BufConf_t *stBufconf, const MI_SYS_BufConf_t *dtBufconf)
{
    if (stBufconf->eBufType != dtBufconf->eBufType)
    {
        return FALSE;
    }

    switch (stBufconf->eBufType)
    {
        case E_MI_SYS_BUFDATA_RAW:
            return stBufconf->stRawCfg.u32Size == dtBufconf->stRawCfg.u32Size;
        case E_MI_SYS_BUFDATA_FRAME:
            return stBufconf->stFrameCfg.eFormat == dtBufconf->stFrameCfg.eFormat
                   && stBufconf->stFrameCfg.u16Width == dtBufconf->stFrameCfg.u16Width
                   && stBufconf->stFrameCfg.u16Height == dtBufconf->stFrameCfg.u16Height;
        case E_MI_SYS_BUFDATA_META:
            return stBufconf->stMetaCfg.u32Size == dtBufconf->stMetaCfg.u32Size;
        default:
            return FALSE;
    }
}

static MI_SHADOW_IMPL_BufInfoQueueStl_t *_MI_SHADOW_IMPL_BufQueueGetStlByBufConf(MI_SHADOW_IMPL_PortBufResQueue_t *queue, const MI_SYS_BufConf_t *pBufConf)
{
    MI_SHADOW_IMPL_BufInfoQueueStl_t *p = NULL, *n = NULL;
    MI_SHADOW_IMPL_BufInfoQueueStl_t *stl = NULL;

    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(p, n, &queue->list, list)
    {
        if (_MI_SHADOW_IMPL_BufConfEqual(&p->currBufConf, pBufConf))
        {
            stl = p;
            CAM_OS_LIST_DEL(&stl->list);
            break;
        }
    }

    return stl;
}

static MI_SHADOW_IMPL_BufInfoQueueStl_t *_MI_SHADOW_IMPL_BufQueueGetStlByBufInfo(MI_SHADOW_IMPL_PortBufResQueue_t *queue, const MI_SYS_BufInfo_t *pBufInfo)
{
    MI_SHADOW_IMPL_BufInfoQueueStl_t *p = NULL, *n = NULL;
    MI_SHADOW_IMPL_BufInfoQueueStl_t *stl = NULL;

    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(p, n, &queue->list, list)
    {
        if (p->pCurrBufInfo == pBufInfo)
        {
            stl = p;
            CAM_OS_LIST_DEL(&stl->list);
            break;
        }
    }

    return stl;
}

static int _MI_SHADOW_IMPL_BufQueueSetStlAttr(MI_SHADOW_IMPL_BufInfoQueueStl_t *stl, const MI_SYS_BufConf_t *pBufConf, const MI_SYS_BufInfo_t *pBufInfo)
{
    if (pBufConf)
    {
        stl->currBufConf = *pBufConf;
    }
    else if (pBufInfo)
    {
        stl->pCurrBufInfo = (MI_SYS_BufInfo_t *)pBufInfo;
    }
    else
    {
        CamOsMemset(&stl->currBufConf, 0, sizeof(MI_SYS_BufConf_t));
        stl->pCurrBufInfo = NULL;
    }

    return 0;
}

static int _MI_SHADOW_IMPL_BufQueueInit(MI_SHADOW_IMPL_PortBufResQueue_t *queue, int BufCout)
{
    int i = 0;
    MI_SHADOW_IMPL_BufInfoQueueStl_t *stl = NULL;

    if (!queue)
    {
        DBG_ERR(360, "Param Err\n");
        return MI_ERR_SHADOW_FAILED;
    }
    if (queue->inited)
    {
        DBG_ERR(362, "Param Err\n");
        return MI_ERR_SHADOW_FAILED;
    }

    CamOsTsemInit(&queue->semLock, 1);
    CAM_OS_INIT_LIST_HEAD(&queue->list);
    CamOsTsemDown(&queue->semLock);
    queue->stl_list = CamOsMemAlloc(sizeof(MI_SHADOW_IMPL_BufInfoQueueStl_t) * BufCout);
    for (i = 0; i < BufCout; i++)
    {
        stl = &queue->stl_list[i];
        stl->status = E_MI_SHADOW_BUF_UNCONFIG;
        stl->queue = queue;
        CAM_OS_LIST_ADD_TAIL(&stl->list, &queue->list);
    }
    queue->total_buf_cout = BufCout;
    queue->inited = TRUE;
    CamOsTsemUp(&queue->semLock);

    return 0;
}

static void _MI_SHADOW_IMPL_BufQueueDeinit(MI_HANDLE hShadow, MI_SHADOW_IMPL_PortBufResQueue_t *queue)
{
    int i = 0;
    MI_SHADOW_IMPL_BufInfoQueueStl_t *stl = NULL;

    if (!queue)
    {
        DBG_ERR(387, "Param Err\n");
        return;
    }
    if (queue->inited != TRUE)
    {
        DBG_ERR(388, "Param Err\n");
        return;
    }

    CamOsTsemDown(&queue->semLock);
    CAM_OS_INIT_LIST_HEAD(&queue->list);
    for (i = 0; i < queue->total_buf_cout; i++)
    {
        stl = &queue->stl_list[i];
        if (stl->status == E_MI_SHADOW_BUF_USING)
        {
            _MI_SHADOW_IMPL_GetSysBufInfo(SHADOW_DRV_HANDLE(hShadow), stl->hCurrBufHandle, TRUE);
            stl->hCurrBufHandle = 0;
            stl->status = E_MI_SHADOW_BUF_DONE;
        }
    }
    CamOsMemRelease(queue->stl_list);
    queue->total_buf_cout = 0;
    queue->inited = FALSE;
    CamOsTsemUp(&queue->semLock);
    CamOsTsemDeinit(&queue->semLock);
}

static int _MI_SHADOW_IMPL_BufQueueResetStl(MI_SHADOW_IMPL_PortBufResQueue_t *queue, MI_SHADOW_IMPL_BufInfoQueueStl_t *stl)
{
    if (!queue)
    {
        DBG_ERR(427, "Param Err\n");
        return MI_ERR_SHADOW_FAILED;
    }
    if (queue->inited != TRUE)
    {
        DBG_ERR(428, "Param Err\n");
        return MI_ERR_SHADOW_FAILED;
    }
    if (!stl)
    {
        DBG_ERR(429, "Param Err\n");
        return MI_ERR_SHADOW_FAILED;
    }

    CamOsTsemDown(&queue->semLock);
    if (!_MI_SHADOW_IMPL_BufQueueListCheckStlExist(queue, stl))
    {
        stl->status = E_MI_SHADOW_BUF_UNCONFIG;
        CAM_OS_LIST_ADD_TAIL(&stl->list, &queue->list);
    }
    CamOsTsemUp(&queue->semLock);

    return 0;
}

static int _MI_SHADOW_IMPL_BufQueueReset(MI_HANDLE hShadow, MI_SHADOW_IMPL_PortBufResQueue_t *queue)
{
    int count = 0;
    int ret = 0;
    MI_SHADOW_IMPL_BufInfoQueueStl_t *stl = NULL;

    if (!queue)
    {
        DBG_ERR(448, "Param Err\n");
        return MI_ERR_SHADOW_FAILED;
    }
    if (queue->inited != TRUE)
    {
        DBG_ERR(449, "Param Err\n");
        return MI_ERR_SHADOW_FAILED;
    }

    CamOsTsemDown(&queue->semLock);
    CAM_OS_LIST_FOR_EACH_ENTRY(stl, &queue->list, list)
    {
        DBG_INFO(454, "status:%8s bufInfo:0x%8p inlist:%6s\n", _MI_SHADOW_IMPL_ParaseShadowBufStatus(stl->status), stl->pCurrBufInfo,
                 CAM_OS_LIST_EMPTY(&stl->list) ? "no" : "yes");
        if (stl->status == E_MI_SHADOW_BUF_USING)
        {
            _MI_SHADOW_IMPL_GetSysBufInfo(SHADOW_DRV_HANDLE(hShadow), stl->hCurrBufHandle, TRUE);
            stl->hCurrBufHandle = 0;
            stl->status = E_MI_SHADOW_BUF_DONE;
        }
        else if (stl->status == E_MI_SHADOW_BUF_PREPARED)
        {
            stl->status = E_MI_SHADOW_BUF_DONE;
        }
        else if (stl->status == E_MI_SHADOW_BUF_DONE || stl->status == E_MI_SHADOW_BUF_RETRY)
        {
            stl->status = E_MI_SHADOW_BUF_DONE;
        }
        else
        {
            stl->status = E_MI_SHADOW_BUF_UNCONFIG;
            count++;
        }
    }

    if (queue->total_buf_cout == count)
    {
        ret = 0;
    }
    else
    {
        ret = MI_ERR_SHADOW_FAILED;
    }
    CamOsTsemUp(&queue->semLock);

    return ret;
}

static int _MI_SHADOW_IMPL_BufQueueSetStl(MI_SHADOW_IMPL_PortBufResQueue_t *queue, MI_SHADOW_IMPL_BufInfoQueueStl_t *stl, MI_SHADOW_IMPL_BufStatus_e status, const MI_SYS_BufConf_t *pBufConf, const MI_SYS_BufInfo_t *pBufInfo)
{
    int s32Ret = MI_ERR_SHADOW_FAILED;

    if (!queue)
    {
        DBG_ERR(514, "Param Err\n");
        return MI_ERR_SHADOW_FAILED;
    }
    if (!stl)
    {
        DBG_ERR(515, "Param Err\n");
        return MI_ERR_SHADOW_FAILED;
    }
    if (queue->inited != TRUE)
    {
        DBG_ERR(516, "Param Err\n");
        return MI_ERR_SHADOW_FAILED;
    }

    CamOsTsemDown(&queue->semLock);
    if (stl->status == status)
    {
        s32Ret = MI_SUCCESS;
    }
    else
    {
        switch (status)
        {
            case E_MI_SHADOW_BUF_UNCONFIG:
                if (stl->status == E_MI_SHADOW_BUF_DONE || stl->status == E_MI_SHADOW_BUF_RETRY)
                {
                    s32Ret = _MI_SHADOW_IMPL_BufQueueSetStlAttr(stl, NULL, NULL);
                }
                break;
            case E_MI_SHADOW_BUF_CONFIGED:
                if (stl->status == E_MI_SHADOW_BUF_UNCONFIG)
                {
                    s32Ret = MI_SUCCESS;
                    if (pBufConf)
                    {
                        s32Ret = _MI_SHADOW_IMPL_BufQueueSetStlAttr(stl, pBufConf, NULL);
                    }
                }
                break;
            case E_MI_SHADOW_BUF_PREPARED:
                if (stl->status == E_MI_SHADOW_BUF_CONFIGED || stl->status == E_MI_SHADOW_BUF_POLLING)
                {
                    s32Ret = _MI_SHADOW_IMPL_BufQueueSetStlAttr(stl, NULL, pBufInfo);
                }
                break;
            case E_MI_SHADOW_BUF_USING:
                if (stl->status == E_MI_SHADOW_BUF_PREPARED)
                {
                    s32Ret = MI_SUCCESS;
                }
                break;
            case E_MI_SHADOW_BUF_DONE:
                if (stl->status == E_MI_SHADOW_BUF_USING)
                {
                    s32Ret = MI_SUCCESS;
                }
                break;
            case E_MI_SHADOW_BUF_RETRY:
                if (stl->status == E_MI_SHADOW_BUF_PREPARED || stl->status == E_MI_SHADOW_BUF_USING)
                {
                    s32Ret = MI_SUCCESS;
                }
                break;
            case E_MI_SHADOW_BUF_POLLING:
                if (stl->status == E_MI_SHADOW_BUF_CONFIGED)
                {
                    s32Ret = MI_SUCCESS;
                }
                break;
            default:
                break;
        }
    }

    if (s32Ret == MI_SUCCESS)
    {
        _MI_SHADOW_IMPL_BufQueueSetStlStatus(stl, status);
        s32Ret = _MI_SHADOW_IMPL_BufQueuePutStl(queue, stl);
    }
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(602, "status:%d stl_status:%d ret:%d\n", status, stl->status, s32Ret);
    }
    CamOsTsemUp(&queue->semLock);

    return s32Ret;
}

static MI_SHADOW_IMPL_BufStatus_e _MI_SHADOW_IMPL_BufQueueGetStatus(MI_SHADOW_IMPL_PortBufResQueue_t *queue, const MI_SYS_BufInfo_t *pBufInfo)
{
    MI_SHADOW_IMPL_BufInfoQueueStl_t *stl = NULL;
    MI_SHADOW_IMPL_BufStatus_e status = E_MI_SHADOW_BUF_MIN;

    if (!queue)
    {
        DBG_ERR(615, "Param Err\n");
        return E_MI_SHADOW_BUF_MIN;
    }
    if (queue->inited != TRUE)
    {
        DBG_ERR(616, "Param Err\n");
        return E_MI_SHADOW_BUF_MIN;
    }
    if (!pBufInfo)
    {
        DBG_ERR(617, "Param Err\n");
        return E_MI_SHADOW_BUF_MIN;
    }

    CamOsTsemDown(&queue->semLock);
    CAM_OS_LIST_FOR_EACH_ENTRY(stl, &queue->list, list)
    {
        if (stl->pCurrBufInfo == pBufInfo)
        {
            status = stl->status;
            break;
        }
    }
    CamOsTsemUp(&queue->semLock);

    return status;
}

static MI_SHADOW_IMPL_BufInfoQueueStl_t *_MI_SHADOW_IMPL_BufQueueGetStl(MI_SHADOW_IMPL_PortBufResQueue_t *queue, MI_SHADOW_IMPL_BufStatus_e status, const MI_SYS_BufConf_t *pBufConf, const MI_SYS_BufInfo_t *pBufInfo)
{
    MI_SHADOW_IMPL_BufInfoQueueStl_t *stl = NULL;

    if (!queue)
    {
        DBG_ERR(651, "Param Err\n");
        return NULL;
    }
    if (queue->inited != TRUE)
    {
        DBG_ERR(652, "Param Err\n");
        return NULL;
    }
    if (status == E_MI_SHADOW_BUF_MIN && !pBufConf && !pBufInfo)
    {
        DBG_ERR(653, "Param Err\n");
        return NULL;
    }

    CamOsTsemDown(&queue->semLock);
    if (status != E_MI_SHADOW_BUF_MIN)
    {
        stl = _MI_SHADOW_IMPL_BufQueueGetStlByStatus(queue, status);
    }
    else if (pBufConf)
    {
        stl = _MI_SHADOW_IMPL_BufQueueGetStlByBufConf(queue, pBufConf);
    }
    else if (pBufInfo)
    {
        stl = _MI_SHADOW_IMPL_BufQueueGetStlByBufInfo(queue, pBufInfo);
    }
    CamOsTsemUp(&queue->semLock);

    return stl;
}

static int _MI_SHADOW_IMPL_BufQueueGetStlNum(MI_SHADOW_IMPL_PortBufResQueue_t *queue, MI_SHADOW_IMPL_BufStatus_e status)
{
    int count = 0;
    MI_SHADOW_IMPL_BufInfoQueueStl_t *tstl = NULL;

    if (!queue)
    {
        DBG_ERR(680, "Param Err\n");
        return MI_ERR_SHADOW_FAILED;
    }
    if (queue->inited != TRUE)
    {
        DBG_ERR(681, "Param Err\n");
        return MI_ERR_SHADOW_FAILED;
    }

    CamOsTsemDown(&queue->semLock);
    CAM_OS_LIST_FOR_EACH_ENTRY(tstl, &queue->list, list)
    {
        if (tstl->status == status)
        {
            count++;
        }
    }
    CamOsTsemUp(&queue->semLock);

    return count;
}

MI_S32 MI_SHADOW_IMPL_WaitCallBack(MI_HANDLE hShadow, MI_S32 u32TimeOutMs, MI_SYS_ChnPort_t *pstChnCurryPort, MI_SYS_ChnPort_t *pstChnPeerPort, MI_U8 *pu8argc, MI_S8 **argv, MI_SHADOW_CALLBACK_EVENT_e *peCallbackEvent)
{
    MI_S32 s32Ret = MI_ERR_SHADOW_FAILED;
    MI_SHADOW_IMPL_DevInfo_t *p = NULL, *n = NULL;
    MI_SHADOW_IMPL_DevInfo_t *pstDevInfo = NULL;

    if (!g_stDevMgr.bInit)
    {
        DBG_ERR(709, "MI SHADOW Not Init\n");
        return MI_ERR_SHADOW_FAILED;
    }

    MI_SHADOW_IMPL_DevInfoReadLock();
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(p, n, &g_stDevMgr.listDevInfoHead, list)
    {
        if (p)
        {
            if (p->hShadow == hShadow)
            {
                pstDevInfo = p;
                break;
            }
        }
    }

    if (!pstDevInfo)
    {
        *peCallbackEvent = E_MI_SHADOW_CALLBACK_EVENT_EXIT;
        goto EXIT;
    }

    DBG_INFO(731, "_MI_SHADOW_WaitEvent:bReceiveEvent=%d\n", pstDevInfo->bReceiveEvent);
    if (pstDevInfo->eLastCallbackEvent == E_MI_SHADOW_CALLBACK_EVENT_SUSPEND)
    {
        pstDevInfo->bReceiveEvent = 0;
        *peCallbackEvent = E_MI_SHADOW_CALLBACK_EVENT_SUSPEND;
        s32Ret = E_MI_SHADOW_CALLBACK_EVENT_SUSPEND;
        goto EXIT;
    }

    if (CamOsConditionTimedWait(&pstDevInfo->stWaitCallback, pstDevInfo->bReceiveEvent != 0, SHADOW_WAIT_TIMEOUT_MS) == CAM_OS_TIMEOUT)
    {
        *peCallbackEvent = E_MI_SHADOW_CALLBACK_EVENT_TIMEOUT;
        s32Ret = E_MI_SHADOW_CALLBACK_EVENT_TIMEOUT;
        goto EXIT;
    }

    if (pstDevInfo->eLastCallbackEvent == E_MI_SHADOW_CALLBACK_EVENT_SUSPEND)
    {
        pstDevInfo->bReceiveEvent = 0;
        *peCallbackEvent = E_MI_SHADOW_CALLBACK_EVENT_SUSPEND;
        s32Ret = E_MI_SHADOW_CALLBACK_EVENT_SUSPEND;
        goto EXIT;
    }

    DBG_INFO(759, "_MI_SHADOW_WaitEvent:bReceiveEvent=%d lastexent%d\n", pstDevInfo->bReceiveEvent, pstDevInfo->eLastCallbackEvent);
    if (pstDevInfo->eLastCallbackEvent == E_MI_SHADOW_CALLBACK_EVENT_EXIT)
    {
        *peCallbackEvent = E_MI_SHADOW_CALLBACK_EVENT_EXIT;
        s32Ret = MI_SUCCESS;
        goto EXIT;
    }

    pstDevInfo->bReceiveEvent = 0;

    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(p, n, &g_stDevMgr.listDevInfoHead, list)
    {
        if (p)
        {
            if (p->hShadow == hShadow)
            {
                pstDevInfo = p;
                *peCallbackEvent = pstDevInfo->eLastCallbackEvent;
                if (pstDevInfo->eLastCallbackEvent >= E_MI_SHADOW_CALLBACK_EVENT_DUMPMAX
                    && pstDevInfo->eLastCallbackEvent < E_MI_SHADOW_CALLBACK_EVENT_CMDMAX)
                {
                    int i = 0;

                    *pu8argc = pstDevInfo->argc;
                    for (i = 0; i < pstDevInfo->argc; i++)
                    {
                        CamOsCopyToUpperLayer(argv[i], pstDevInfo->argv[i], CamOsStrlen((char *)pstDevInfo->argv[i]));
                    }
                }
                s32Ret = MI_SUCCESS;
                break;
            }
        }
    }

EXIT:
    MI_SHADOW_IMPL_DevInfoReadUnlock();

    return s32Ret;
}

MI_S32 MI_SHADOW_IMPL_SetWakeUpDevCallback(MI_SHADOW_IMPL_DevInfo_t *pstDevInfo, MI_SHADOW_CALLBACK_EVENT_e eCallbackEvent, mi_sys_BindChnPort_t *pstChnCurryPort, mi_sys_BindChnPort_t *pstChnPeerPort, MI_U8 argc, MI_U8 **argv)
{
    pstDevInfo->eLastCallbackEvent = eCallbackEvent;
    pstDevInfo->s32CallbackResult = MI_ERR_SHADOW_FAILED;
    if (pstChnCurryPort)
    {
        pstDevInfo->stOnCbChnCurryPort.eModId = pstChnCurryPort->eModId;
        pstDevInfo->stOnCbChnCurryPort.u32DevId = pstChnCurryPort->u8DevId;
        pstDevInfo->stOnCbChnCurryPort.u32ChnId = pstChnCurryPort->u16ChnId;
        pstDevInfo->stOnCbChnCurryPort.u32PortId = pstChnCurryPort->u8PortId;
    }
    if (pstChnPeerPort)
    {
        pstDevInfo->stOnCbChnPeerPort.eModId = pstChnPeerPort->eModId;
        pstDevInfo->stOnCbChnPeerPort.u32DevId = pstChnPeerPort->u8DevId;
        pstDevInfo->stOnCbChnPeerPort.u32ChnId = pstChnPeerPort->u16ChnId;
        pstDevInfo->stOnCbChnPeerPort.u32PortId = pstChnPeerPort->u8PortId;
    }
    if (argv)
    {
        pstDevInfo->argc = argc;
        pstDevInfo->argv = argv;
    }

    DBG_INFO(838, "_MI_SHADOW_WakeUp pstDevInfo->stWaitCallback:before, event:(%d)\n", eCallbackEvent);
    pstDevInfo->bReceiveEvent = 1;
    CamOsConditionWakeUpAll(&pstDevInfo->stWaitCallback);
    DBG_INFO(841, "_MI_SHADOW_WakeUp pstDevInfo->stWaitCallback:after, event:(%d)\n", eCallbackEvent);

    if (eCallbackEvent != E_MI_SHADOW_CALLBACK_EVENT_EXIT)
    {
        DBG_INFO(845, "_MI_SHADOW_WaitEventTimeout:bResultEvent=%d\n", pstDevInfo->bResultEvent);
        CamOsConditionTimedWait(&pstDevInfo->stWaitCallbackResult, pstDevInfo->bResultEvent != 0, SHADOW_WAIT_TIMEOUT_MS);
        if (!pstDevInfo->bResultEvent)
        {
            pstDevInfo->s32CallbackResult = MI_ERR_SHADOW_FAILED;
            DBG_INFO(852, "_MI_SHADOW_WaitEventTimeout:bResultEvent=%d, timeout!!!\n", pstDevInfo->bResultEvent);
        }
        DBG_INFO(854, "_MI_SHADOW_WaitEventTimeout:bResultEvent=%d\n", pstDevInfo->bResultEvent);
        pstDevInfo->bResultEvent = 0;
    }
    else
    {
        pstDevInfo->s32CallbackResult = MI_SUCCESS;
    }
    DBG_INFO(862, "hShadow:0x%x callback_result:%d\n", pstDevInfo->hShadow, pstDevInfo->s32CallbackResult);

    return pstDevInfo->s32CallbackResult;
}

void MI_SHADOW_IMPL_SetCallbackResult(MI_HANDLE hShadow, MI_S32 s32CallbackResult)
{
    MI_SHADOW_IMPL_DevInfo_t *p = NULL, *n = NULL;
    MI_SHADOW_IMPL_DevInfo_t *pstDevInfo = NULL;

    if (!g_stDevMgr.bInit)
    {
        DBG_ERR(873, "MI SHADOW Not Init\n");
        return;
    }

    MI_SHADOW_IMPL_DevInfoReadLock();
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(p, n, &g_stDevMgr.listDevInfoHead, list)
    {
        if (p)
        {
            if (p->hShadow == hShadow)
            {
                pstDevInfo = p;
                DBG_INFO(885, "_MI_SHADOW_WakeUp pstDevInfo->stWaitCallbackResult:before, s32CallbackResult:%d\n", s32CallbackResult);
                pstDevInfo->bResultEvent = 1;
                pstDevInfo->s32CallbackResult = s32CallbackResult;
                CamOsConditionWakeUpAll(&pstDevInfo->stWaitCallbackResult);
                DBG_INFO(890, "_MI_SHADOW_WakeUp pstDevInfo->stWaitCallbackResult:after, s32CallbackResult:%d\n", s32CallbackResult);
                break;
            }
        }
    }
    MI_SHADOW_IMPL_DevInfoReadUnlock();
}

static MI_SHADOW_IMPL_DevInfo_t *_MI_SHADOW_IMPL_GetDevInfo(MI_HANDLE hShadow)
{
    MI_SHADOW_IMPL_DevInfo_t *p = NULL, *n = NULL;
    MI_SHADOW_IMPL_DevInfo_t *pstDevInfo = NULL;

    if (!g_stDevMgr.bInit)
    {
        DBG_ERR(905, "MI SHADOW Not Init\n");
        return NULL;
    }

    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(p, n, &g_stDevMgr.listDevInfoHead, list)
    {
        if (p)
        {
            if (p->hShadow == hShadow)
            {
                pstDevInfo = p;
                break;
            }
        }
    }

    return pstDevInfo;
}

MI_S32 MI_SHADOW_IMPL_SetChannelStatus(MI_HANDLE hShadow, MI_U32 u32ChnId, MI_U32 u32PortId, MI_BOOL bEnable, MI_BOOL bChn, MI_BOOL bInputPort)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_SHADOW_IMPL_DevInfo_t *pstDevInfo = NULL;
    MI_SHADOW_IMPL_ChnRes_t *pstChnRes = NULL;

    MI_SHADOW_IMPL_DevInfoReadLock();
    pstDevInfo = _MI_SHADOW_IMPL_GetDevInfo(hShadow);
    if (!pstDevInfo)
    {
        if (bEnable)
        {
            DBG_ERR(937, "Cannot find DevInfo\n");
            s32Ret = MI_ERR_SHADOW_FAILED;
        }
        else
        {
            s32Ret = MI_SUCCESS;
        }
        goto EXIT;
    }

    DBG_INFO(947, "ChnID %d ,PortId %d ChnDis%d ,Enable%d\n", u32ChnId, u32PortId, bChn, bEnable);
    pstChnRes = pstDevInfo->pstChnRes;
    if (bChn)
    {
        if (bEnable)
        {
            s32Ret = g_mi_sys_internal_apis.mi_sys_EnableChannel(SHADOW_DRV_HANDLE(hShadow), u32ChnId);
        }
        else
        {
            if (_MI_SHADOW_IMPL_BufQueueReset(hShadow, &pstChnRes[u32ChnId].InputBufQ) != 0
                || _MI_SHADOW_IMPL_BufQueueReset(hShadow, &pstChnRes[u32ChnId].OutputBufQ) != 0)
            {
                DBG_INFO(963, "Has Buf No Dequeue, Chn[%d] InOutPort[%d]\n", u32ChnId, u32PortId);
                g_mi_sys_internal_apis.mi_sys_NotifyWakeupISREvent(SHADOW_DRV_HANDLE(hShadow), 0, -1, FALSE);
                s32Ret = MI_ERR_SHADOW_BUSY;
                goto EXIT;
            }
            CamOsPrintf("\0016Has Dequeued all Buf, Chn[%d] InOutPort[%d]\n", u32ChnId, u32PortId);
            s32Ret = g_mi_sys_internal_apis.mi_sys_DisableChannel(SHADOW_DRV_HANDLE(hShadow), u32ChnId);
        }
        pstChnRes[u32ChnId].bChnEnable = bEnable;
    }
    else if (bInputPort)
    {
        if (bEnable)
        {
            s32Ret = g_mi_sys_internal_apis.mi_sys_EnableInputPort(SHADOW_DRV_HANDLE(hShadow), u32ChnId, 0, u32PortId);
        }
        else
        {
            if (_MI_SHADOW_IMPL_BufQueueReset(hShadow, &pstChnRes[u32ChnId].InputBufQ) != 0)
            {
                DBG_INFO(987, "Has Buf No Dequeue, Chn[%d] InPort[%d]\n", u32ChnId, u32PortId);
                g_mi_sys_internal_apis.mi_sys_NotifyWakeupISREvent(SHADOW_DRV_HANDLE(hShadow), 0, -1, FALSE);
                s32Ret = MI_ERR_SHADOW_BUSY;
                goto EXIT;
            }
            CamOsPrintf("\0016Has Dequeued all Buf, Chn[%d] InPort[%d]\n", u32ChnId, u32PortId);
            s32Ret = g_mi_sys_internal_apis.mi_sys_DisableInputPort(SHADOW_DRV_HANDLE(hShadow), u32ChnId, 0, u32PortId, SHADOW_DISABLE_PORT_DELAY);
        }
    }
    else
    {
        if (bEnable)
        {
            s32Ret = g_mi_sys_internal_apis.mi_sys_EnableOutputPort(SHADOW_DRV_HANDLE(hShadow), u32ChnId, 0, u32PortId);
        }
        else
        {
            if (_MI_SHADOW_IMPL_BufQueueReset(hShadow, &pstChnRes[u32ChnId].OutputBufQ) != 0)
            {
                DBG_INFO(1007, "Has Buf No Dequeue, Chn[%d] OutPort[%d]\n", u32ChnId, u32PortId);
                g_mi_sys_internal_apis.mi_sys_NotifyWakeupISREvent(SHADOW_DRV_HANDLE(hShadow), 0, -1, FALSE);
                s32Ret = MI_ERR_SHADOW_BUSY;
                goto EXIT;
            }
            CamOsPrintf("\0016Has Dequeued all Buf, Chn[%d] OutPort[%d]\n", u32ChnId, u32PortId);
            s32Ret = g_mi_sys_internal_apis.mi_sys_DisableOutputPort(SHADOW_DRV_HANDLE(hShadow), u32ChnId, 0, u32PortId, SHADOW_DISABLE_PORT_DELAY);
        }
    }

EXIT:
    MI_SHADOW_IMPL_DevInfoReadUnlock();

    return s32Ret;
}

static MI_SYS_BufInfo_t *_MI_SHADOW_IMPL_GetSysBufInfo(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_SYS_BUF_HANDLE hBufHandle, MI_BOOL bFlushCache)
{
    MI_SYS_BufInfo_t *pstBufInfo = NULL;
    void *phMapToUserBuf = NULL;

    CamOsTsemDown(&g_stDevMgr.idr_mutex);
    phMapToUserBuf = CamOsIdrFind(&g_stDevMgr.buf_info_idr, hBufHandle);
    if (!phMapToUserBuf)
    {
        CamOsTsemUp(&g_stDevMgr.idr_mutex);
        DBG_INFO(1035, "Can't Found, hBufHandle:0x%x\n", hBufHandle);
        return NULL;
    }
    CamOsIdrRemove(&g_stDevMgr.buf_info_idr, hBufHandle);
    CamOsTsemUp(&g_stDevMgr.idr_mutex);

    if (g_mi_sys_internal_apis.mi_sys_UnmapBufToMultiUserVirAddr(miSysDrvHandle, phMapToUserBuf, &pstBufInfo, bFlushCache) != MI_SUCCESS)
    {
        DBG_ERR(1050, "Can't Find Unmap Buf To User\n");
    }

    return pstBufInfo;
}

MI_S32 MI_SHADOW_IMPL_GetPortBuf(MI_HANDLE hShadow, MI_U32 u32ChnId, MI_U32 u32PortId, MI_SYS_BufConf_t *pstBufConfig, MI_SYS_BufInfo_t *pstBufInfo, MI_BOOL *pbBlockedByRateCtrl, MI_SYS_BUF_HANDLE *phBufHandle)
{
    MI_S32 s32Ret = MI_ERR_SHADOW_FAILED;
    MI_SYS_BufInfo_t *pstSysBufInfo = NULL;
    MI_BOOL bGetOutputPortBuf = FALSE;
    MI_SHADOW_IMPL_DevInfo_t *pstDevInfo = NULL;
    MI_SHADOW_IMPL_ChnRes_t *pstChnRes = NULL;
    MI_SHADOW_IMPL_PortBufResQueue_t *pstShaDowQueue = NULL;
    void *phMapToUserBuf = NULL;
    MI_SHADOW_IMPL_BufInfoQueueStl_t *Stl = NULL;

    MI_SHADOW_IMPL_DevInfoReadLock();
    pstDevInfo = _MI_SHADOW_IMPL_GetDevInfo(hShadow);
    if (!pstDevInfo)
    {
        DBG_ERR(1082, "Cannot find DevInfo\n");
        goto UNLOCK;
    }

    DBG_INFO(1087, "ChnId%u\n", u32ChnId);
    pstChnRes = &pstDevInfo->pstChnRes[u32ChnId];
    if (!phBufHandle || !pstBufInfo)
    {
        DBG_ERR(1093, "phBufHandle:%px, pstBufInfo:%px\n", phBufHandle, pstBufInfo);
        goto UNLOCK;
    }

    if (!pstChnRes->bChnEnable)
    {
        DBG_ERR(1100, "Chn[%d] is no enable\n", u32ChnId);
        goto UNLOCK;
    }

    bGetOutputPortBuf = pstBufConfig ? TRUE : FALSE;
    DBG_INFO(1110, "Chn[%d] bGetOutputPortBuf%d\n", u32ChnId, bGetOutputPortBuf);
    if (bGetOutputPortBuf)
    {
        pstShaDowQueue = &pstChnRes->OutputBufQ;
    }
    else
    {
        pstShaDowQueue = &pstChnRes->InputBufQ;
    }

    CamOsMutexLock(&g_miShadowChangeStatusMute);

    if (_MI_SHADOW_IMPL_BufQueueGetStlNum(pstShaDowQueue, E_MI_SHADOW_BUF_CONFIGED) > 0
        || _MI_SHADOW_IMPL_BufQueueGetStlNum(pstShaDowQueue, E_MI_SHADOW_BUF_POLLING) > 0)
    {
    }
    else if (_MI_SHADOW_IMPL_BufQueueGetStlNum(pstShaDowQueue, E_MI_SHADOW_BUF_PREPARED) > 0)
    {
        Stl = _MI_SHADOW_IMPL_BufQueueGetStl(pstShaDowQueue, E_MI_SHADOW_BUF_PREPARED, NULL, NULL);
        if (!Stl)
        {
            DBG_ERR(1132, "Cannot Get Prepared Buf\n");
        }
        else
        {
            pstSysBufInfo = Stl->pCurrBufInfo;
        }
    }
    else if (_MI_SHADOW_IMPL_BufQueueGetStlNum(pstShaDowQueue, E_MI_SHADOW_BUF_UNCONFIG) > 0)
    {
        Stl = _MI_SHADOW_IMPL_BufQueueGetStl(pstShaDowQueue, E_MI_SHADOW_BUF_UNCONFIG, NULL, NULL);
        if (Stl)
        {
            DBG_INFO(1145, "Get a Unconfig Stl\n");
            if (_MI_SHADOW_IMPL_BufQueueSetStl(pstShaDowQueue, Stl, E_MI_SHADOW_BUF_CONFIGED, pstBufConfig, NULL) != MI_SUCCESS)
            {
                DBG_ERR(1148, "Failed to queue Out Configed Buf\n");
            }
        }
    }

    if (!pstSysBufInfo)
    {
        g_mi_sys_internal_apis.mi_sys_NotifyWakeupISREvent(SHADOW_DRV_HANDLE(hShadow), 0, -1, FALSE);
        s32Ret = MI_ERR_SHADOW_CHN_NO_CONTENT;
        goto EXIT;
    }

    s32Ret = g_mi_sys_internal_apis.mi_sys_MmapBufToMultiUserVirAddr(SHADOW_DRV_HANDLE(hShadow), pstSysBufInfo, &phMapToUserBuf, TRUE, TRUE);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(1165, "Failed to Mmap Buf, Chn[%u], phy[0x%llx] size[%u]\n", u32ChnId, pstSysBufInfo->stRawData.phyAddr,
                pstSysBufInfo->stRawData.u32BufSize);
        goto DROP_STL;
    }
    DBG_INFO(1170, "phMapToUserBuf:%px\n", phMapToUserBuf);

    CamOsTsemDown(&g_stDevMgr.idr_mutex);
    if (bGetOutputPortBuf)
    {
        *phBufHandle = CamOsIdrAlloc(&g_stDevMgr.buf_info_idr, phMapToUserBuf, SHADOW_OUTPUT_HANDLE_START, SHADOW_OUTPUT_HANDLE_END);
    }
    else
    {
        *phBufHandle = CamOsIdrAlloc(&g_stDevMgr.buf_info_idr, phMapToUserBuf, SHADOW_INPUT_HANDLE_START, SHADOW_INPUT_HANDLE_END);
    }
    if ((MI_S32)*phBufHandle < 0)
    {
        CamOsTsemUp(&g_stDevMgr.idr_mutex);
        g_mi_sys_internal_apis.mi_sys_UnmapBufToMultiUserVirAddr(SHADOW_DRV_HANDLE(hShadow), phMapToUserBuf, &pstBufInfo, TRUE);
        MI_BUG_ON(1187, pstBufInfo != pstSysBufInfo);
        DBG_ERR(1188, "idr alloc failed, Chn%u\n", u32ChnId);
        goto DROP_STL;
    }
    Stl->hCurrBufHandle = *phBufHandle;
    CamOsTsemUp(&g_stDevMgr.idr_mutex);

    *pstBufInfo = *pstSysBufInfo;
    DBG_INFO(1196, "0x%x, %px\n", *phBufHandle, pstBufInfo);
    DBG_INFO(1198, "stl Status: %d\n", Stl->status);
    if (_MI_SHADOW_IMPL_BufQueueSetStl(pstShaDowQueue, Stl, E_MI_SHADOW_BUF_USING, NULL, NULL) != MI_SUCCESS)
    {
        DBG_ERR(1201, "Faild to Set Buf status to Using\n");
    }
    if (pstDevInfo->eLastCallbackEvent == E_MI_SHADOW_CALLBACK_EVENT_SUSPEND)
    {
        DBG_WRN(1206, "Suspend!\n");
        g_mi_sys_internal_apis.mi_sys_UnmapBufToMultiUserVirAddr(SHADOW_DRV_HANDLE(hShadow), phMapToUserBuf, &pstBufInfo, TRUE);
        goto DROP_STL;
    }
    goto EXIT;

DROP_STL:
    CamOsMemset(pstBufInfo, 0, sizeof(MI_SYS_BufInfo_t));
    CamOsMemset(phBufHandle, 0, sizeof(MI_SYS_BUF_HANDLE));
    if (_MI_SHADOW_IMPL_BufQueueSetStl(pstShaDowQueue, Stl, E_MI_SHADOW_BUF_RETRY, NULL, NULL) != MI_SUCCESS)
    {
        DBG_ERR(1221, "Faild to Set Buf status to RETRY\n");
    }
    s32Ret = MI_ERR_SHADOW_FAILED;
    DBG_WRN(1223, "DROP This Stl For Unexpected Err, ret: %x\n", s32Ret);

EXIT:
    CamOsMutexUnlock(&g_miShadowChangeStatusMute);
UNLOCK:
    MI_SHADOW_IMPL_DevInfoReadUnlock();
    if (s32Ret != MI_SUCCESS && s32Ret != MI_ERR_SHADOW_CHN_NO_CONTENT)
    {
        DBG_ERR(1231, "Ret[0x0%x]\n", s32Ret);
    }

    return s32Ret;
}

static char *_MI_SHADOW_IMPL_ParaseShadowBufStatus(MI_SHADOW_IMPL_BufStatus_e status)
{
    switch (status)
    {
        case E_MI_SHADOW_BUF_MIN:
            return "min";
        case E_MI_SHADOW_BUF_UNCONFIG:
            return "unconfig";
        case E_MI_SHADOW_BUF_CONFIGED:
            return "configed";
        case E_MI_SHADOW_BUF_PREPARED:
            return "prepared";
        case E_MI_SHADOW_BUF_USING:
            return "using";
        case E_MI_SHADOW_BUF_DONE:
            return "done";
        case E_MI_SHADOW_BUF_RETRY:
            return "retry";
        case E_MI_SHADOW_BUF_POLLING:
            return "polling";
        case E_MI_SHADOW_BUF_MAX:
            return "max";
        default:
            return "unknown";
    }
}

MI_S32 MI_SHADOW_IMPL_CopyDumpBufFromUser(MI_HANDLE hShadow, MI_U8 *pDumpBuf)
{
    MI_SHADOW_IMPL_DevInfo_t *p = NULL, *n = NULL;
    MI_SHADOW_IMPL_DevInfo_t *pstDevInfo = NULL;

    MI_BUG_ON(1268, !pDumpBuf);
    MI_SHADOW_IMPL_DevInfoReadLock();
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(p, n, &g_stDevMgr.listDevInfoHead, list)
    {
        if (p)
        {
            if (p->hShadow == hShadow)
            {
                pstDevInfo = p;
                MI_BUG_ON(1277, !pstDevInfo->pDumpBuf);
                CamOsCopyFromUpperLayer(pstDevInfo->pDumpBuf, pDumpBuf, MI_SHADOW_DUMP_BUFFER_SIZE);
            }
        }
    }
    MI_SHADOW_IMPL_DevInfoReadUnlock();

    return MI_SUCCESS;
}

void MI_SHADOW_IMPL_Init(void)
{
    DBG_ENTER(1291, "");
    if (g_stDevMgr.bInit)
    {
        DBG_WRN(1294, "MI SHADOW is Already Initted\n");
        return;
    }

    CamOsMemset(&g_stDevMgr, 0, sizeof(g_stDevMgr));
    CAM_OS_INIT_LIST_HEAD(&g_stDevMgr.listDevInfoHead);
    CamOsIdrInitEx(&g_stDevMgr.buf_info_idr, SHADOW_IDR_MAX);
    CamOsTsemInit(&g_stDevMgr.idr_mutex, 1);
    CamOsRwsemInit(&g_stDevMgr.rw_sem);
    CamOsMutexInit(&g_miShadowChangeStatusMute);
    g_stDevMgr.bInit = TRUE;
}

void MI_SHADOW_IMPL_DeInit(void)
{
    MI_SHADOW_IMPL_DevInfo_t *p = NULL, *n = NULL;
    MI_SHADOW_IMPL_DevInfo_t *pstDevInfo = NULL;

    if (!g_stDevMgr.bInit)
    {
        DBG_WRN(1314, "MI SHADOW Not Init\n");
        return;
    }

    CamOsPrintf("%s %d\n", __FUNCTION__, 1317);
    DBG_ENTER(1318, "");
    MI_SHADOW_IMPL_DevInfoWriteLock();
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(p, n, &g_stDevMgr.listDevInfoHead, list)
    {
        pstDevInfo = p;
        if (!pstDevInfo)
        {
            MI_SHADOW_IMPL_DevInfoWriteUnlock();
            DBG_ERR(1326, "pstDevInfo is NULL\n");
            return;
        }
        CAM_OS_LIST_DEL(&pstDevInfo->list);
        MI_SHADOW_IMPL_DevInfoWriteUnlock();
        _MI_SHADOW_IMPL_UnRegisterDev(pstDevInfo);
        MI_SHADOW_IMPL_DevInfoWriteLock();
    }
    MI_SHADOW_IMPL_DevInfoWriteUnlock();

    CamOsTsemDeinit(&g_stDevMgr.idr_mutex);
    CamOsIdrDestroy(&g_stDevMgr.buf_info_idr);
    CamOsRwsemDeinit(&g_stDevMgr.rw_sem);
    CamOsMutexDestroy(&g_miShadowChangeStatusMute);
    g_stDevMgr.bInit = FALSE;
}

MI_S32 _MI_SHADOW_IMPL_Suspend(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId, struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, MI_SYS_PmMode_e ePmMode, void *pUsrData)
{
    return MI_SUCCESS;
}

MI_S32 _MI_SHADOW_IMPL_Resume(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId, struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, MI_SYS_PmMode_e ePmMode, void *pUsrData)
{
    MI_SHADOW_IMPL_DevInfo_t *pstDevInfo = (MI_SHADOW_IMPL_DevInfo_t *)pUsrData;

    MI_BUG_ON(1370, !pstDevInfo);
    MI_SHADOW_IMPL_DevInfoReadLock();
    pstDevInfo->eLastCallbackEvent = E_MI_SHADOW_CALLBACK_EVENT_RESUME;
    MI_SHADOW_IMPL_DevInfoReadUnlock();

    return MI_SUCCESS;
}

MI_U32 _MI_SHADOW_IMPL_SuspendNotify(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId, void *pUsrData)
{
    MI_SHADOW_IMPL_DevInfo_t *pstDevInfo = (MI_SHADOW_IMPL_DevInfo_t *)pUsrData;
    MI_SHADOW_IMPL_ChnRes_t *pstChnRes = NULL;
    int i = 0;

    MI_BUG_ON(1390, !pstDevInfo);
    MI_SHADOW_IMPL_DevInfoReadLock();
    pstDevInfo->eLastCallbackEvent = E_MI_SHADOW_CALLBACK_EVENT_SUSPEND;
    pstDevInfo->bReceiveEvent = 1;
    CamOsConditionWakeUpAll(&pstDevInfo->stWaitCallback);
    MI_SHADOW_IMPL_DevInfoReadUnlock();

    for (i = 0; i < SHADOW_SUSPEND_CHN_CNT; i++)
    {
        pstChnRes = &pstDevInfo->pstChnRes[i];
        if (!pstChnRes->bChnEnable)
        {
            continue;
        }

        MI_SHADOW_IMPL_DevInfoWriteLock();
        while (_MI_SHADOW_IMPL_BufQueueGetStlNum(&pstChnRes->OutputBufQ, E_MI_SHADOW_BUF_USING) > 0
               || _MI_SHADOW_IMPL_BufQueueGetStlNum(&pstChnRes->InputBufQ, E_MI_SHADOW_BUF_USING) > 0
               || _MI_SHADOW_IMPL_BufQueueGetStlNum(&pstChnRes->InputBufQ, E_MI_SHADOW_BUF_DONE) > 0
               || _MI_SHADOW_IMPL_BufQueueGetStlNum(&pstChnRes->OutputBufQ, E_MI_SHADOW_BUF_DONE) > 0
               || _MI_SHADOW_IMPL_BufQueueGetStlNum(&pstChnRes->InputBufQ, E_MI_SHADOW_BUF_PREPARED) > 0
               || _MI_SHADOW_IMPL_BufQueueGetStlNum(&pstChnRes->OutputBufQ, E_MI_SHADOW_BUF_PREPARED) > 0)
        {
            MI_SHADOW_IMPL_DevInfoWriteUnlock();
            DBG_WRN(1415, "waiting for task done!\n");
            CamOsMsSleep(5);
            MI_SHADOW_IMPL_DevInfoWriteLock();
        }
        MI_SHADOW_IMPL_DevInfoWriteUnlock();
    }

    return MI_SUCCESS;
}

MI_U32 _MI_SHADOW_IMPL_ResumeNotify(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId, void *pUsrData)
{
    return MI_SUCCESS;
}

static mi_sys_TaskPrepareRes_e _MI_SHADOW_IMPL_OnPreProcessInputTask(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnTaskOutBufConfig_t *pstBufConfig, void *pUsrData)
{
    MI_SHADOW_IMPL_DevInfo_t *pstDevInfo = (MI_SHADOW_IMPL_DevInfo_t *)pUsrData;
    MI_U16 u16ChnId = 0;
    MI_S32 s32Ret = E_MI_SYS_TASK_PREPARE_DROP;
    MI_SHADOW_IMPL_ChnRes_t *pstChnRes = NULL;
    MI_SHADOW_IMPL_PortBufResQueue_t *InputBufQ = NULL;

    MI_BUG_ON(1451, !pstInputTask);
    MI_BUG_ON(1452, !pstBufConfig);
    MI_BUG_ON(1453, !pUsrData);

    MI_SHADOW_IMPL_DevInfoReadLock();
    if (!_MI_SHADOW_IMPL_CheckDevExist(pstDevInfo))
    {
        s32Ret = E_MI_SYS_TASK_PREPARE_DROP;
        goto EXIT;
    }

    u16ChnId = pstInputTask->u16ChnId;
    pstChnRes = &pstDevInfo->pstChnRes[u16ChnId];
    MI_BUG_ON(1465, !pstDevInfo->pstChnRes);
    MI_BUG_ON(1466, !pstChnRes);

    DBG_INFO(1468, "u16ChnId:%u bChnEnable:%u\n", u16ChnId, pstChnRes->bChnEnable);
    if (!pstChnRes->bChnEnable)
    {
        s32Ret = E_MI_SYS_TASK_PREPARE_DROP;
        goto EXIT;
    }
    if (pstDevInfo->eLastCallbackEvent == E_MI_SHADOW_CALLBACK_EVENT_SUSPEND)
    {
        s32Ret = E_MI_SYS_TASK_PREPARE_DROP;
        goto EXIT;
    }

    InputBufQ = &pstChnRes->InputBufQ;
    if (_MI_SHADOW_IMPL_BufQueueGetStlNum(InputBufQ, E_MI_SHADOW_BUF_CONFIGED) > 0)
    {
        pstBufConfig->bNeedAllocOutputBuf[0] = FALSE;
        s32Ret = E_MI_SYS_TASK_PREPARE_SUCCESS;
    }
    else
    {
        s32Ret = E_MI_SYS_TASK_PREPARE_BUSY;
    }

EXIT:
    MI_SHADOW_IMPL_DevInfoReadUnlock();
    DBG_INFO(1495, "ret[0x%x]\n", s32Ret);

    return s32Ret;
}

static mi_sys_TaskStatus_e _MI_SHADOW_IMPL_EnqueueInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    MI_SHADOW_IMPL_DevInfo_t *pstDevInfo = (MI_SHADOW_IMPL_DevInfo_t *)pUsrData;
    MI_U16 u16ChnId = 0;
    MI_S32 s32Ret = E_MI_SYS_TASK_DROP;
    MI_SHADOW_IMPL_ChnRes_t *pstChnRes = NULL;
    MI_SHADOW_IMPL_PortBufResQueue_t *InputBufQ = NULL;
    MI_SHADOW_IMPL_BufInfoQueueStl_t *pStl = NULL;

    MI_BUG_ON(1516, !pstInputTask);
    MI_BUG_ON(1517, !pUsrData);

    MI_SHADOW_IMPL_DevInfoReadLock();
    if (!_MI_SHADOW_IMPL_CheckDevExist(pstDevInfo))
    {
        s32Ret = E_MI_SYS_TASK_DROP;
        goto UNLOCK;
    }
    if (pstDevInfo->eLastCallbackEvent == E_MI_SHADOW_CALLBACK_EVENT_SUSPEND)
    {
        s32Ret = E_MI_SYS_TASK_DROP;
        goto UNLOCK;
    }

    u16ChnId = pstInputTask->u16ChnId;
    pstChnRes = &pstDevInfo->pstChnRes[u16ChnId];
    DBG_INFO(1536, "u16ChnId:%u bChnEnable:%u\n", u16ChnId, pstChnRes->bChnEnable);
    if (!pstChnRes->bChnEnable)
    {
        s32Ret = E_MI_SYS_TASK_DROP;
        goto UNLOCK;
    }

    if (!pstInputTask->pastInputPortBufInfo[0])
    {
        DBG_ERR(1546, "Chn[%u] Invalid Input buffer, skip input frame\n", u16ChnId);
        s32Ret = E_MI_SYS_TASK_DROP;
        goto UNLOCK;
    }

    InputBufQ = &pstChnRes->InputBufQ;
    CamOsMutexLock(&g_miShadowChangeStatusMute);
    pStl = _MI_SHADOW_IMPL_BufQueueGetStl(InputBufQ, E_MI_SHADOW_BUF_CONFIGED, NULL, NULL);
    if (pStl)
    {
        if (_MI_SHADOW_IMPL_BufQueueSetStl(InputBufQ, pStl, E_MI_SHADOW_BUF_PREPARED, NULL, pstInputTask->pastInputPortBufInfo[0]) != MI_SUCCESS)
        {
            DBG_WRN(1558, "Failed to queue prepared\n");
        }
        pstDevInfo->bWaitOnInputTaskEvent = 1;
        CamOsConditionWakeUpAll(&pstDevInfo->stWaitOnInputTask);
        s32Ret = E_MI_SYS_TASK_RUNING;
    }
    else
    {
        s32Ret = E_MI_SYS_TASK_RETRY_LATER;
    }

    CamOsMutexUnlock(&g_miShadowChangeStatusMute);
UNLOCK:
    MI_SHADOW_IMPL_DevInfoReadUnlock();
    DBG_INFO(1571, "ret[0x%x]\n", s32Ret);

    return s32Ret;
}

static MI_S32 _MI_SHADOW_IMPL_BarrierInputTask(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    return MI_SUCCESS;
}

static mi_sys_TaskStatus_e _MI_SHADOW_IMPL_CheckInputTaskStatus(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, MI_U64 u64MillsecAfterTaskEnqueued, void *pUsrData)
{
    MI_SHADOW_IMPL_DevInfo_t *pstDevInfo = (MI_SHADOW_IMPL_DevInfo_t *)pUsrData;
    MI_U16 u16ChnId = 0;
    MI_S32 s32Ret = E_MI_SYS_TASK_DROP;
    MI_SHADOW_IMPL_ChnRes_t *pstChnRes = NULL;
    MI_SHADOW_IMPL_PortBufResQueue_t *InputBufQ = NULL;
    MI_SHADOW_IMPL_BufStatus_e status = E_MI_SHADOW_BUF_MAX;

    MI_BUG_ON(1603, !pstInputTask);
    MI_BUG_ON(1604, !pUsrData);

    MI_SHADOW_IMPL_DevInfoReadLock();
    if (!_MI_SHADOW_IMPL_CheckDevExist(pstDevInfo))
    {
        s32Ret = E_MI_SYS_TASK_DROP;
        goto EXIT;
    }

    u16ChnId = pstInputTask->u16ChnId;
    pstChnRes = &pstDevInfo->pstChnRes[u16ChnId];
    MI_BUG_ON(1616, !pstInputTask->pastInputPortBufInfo[0]);
    DBG_INFO(1617, "u16ChnId:%u bChnEnable:%u BufInfo0x%px\n", u16ChnId, pstChnRes->bChnEnable, pstInputTask->pastInputPortBufInfo[0]);

    InputBufQ = &pstChnRes->InputBufQ;
    status = _MI_SHADOW_IMPL_BufQueueGetStatus(InputBufQ, pstInputTask->pastInputPortBufInfo[0]);
    if (status == E_MI_SHADOW_BUF_DONE)
    {
        s32Ret = E_MI_SYS_TASK_DONE;
    }
    else if (status == E_MI_SHADOW_BUF_RETRY)
    {
        s32Ret = E_MI_SYS_TASK_RETRY_LATER;
    }
    else
    {
        s32Ret = E_MI_SYS_TASK_RUNING;
    }

EXIT:
    MI_SHADOW_IMPL_DevInfoReadUnlock();
    DBG_INFO(1641, "ret[0x%x], stl_status[%d]\n", s32Ret, status);

    return s32Ret;
}

static mi_sys_TaskStatus_e _MI_SHADOW_IMPL_DequeueInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, void *pUsrData)
{
    MI_SHADOW_IMPL_DevInfo_t *pstDevInfo = (MI_SHADOW_IMPL_DevInfo_t *)pUsrData;
    MI_S32 s32Ret = E_MI_SYS_TASK_DROP;
    MI_U16 u16ChnId = 0;
    MI_SHADOW_IMPL_ChnRes_t *pstChnRes = NULL;
    MI_SHADOW_IMPL_PortBufResQueue_t *InputBufQ = NULL;
    MI_SHADOW_IMPL_BufInfoQueueStl_t *pStl = NULL;

    MI_BUG_ON(1660, !pstInputTask);
    MI_BUG_ON(1661, !pUsrData);

    MI_SHADOW_IMPL_DevInfoReadLock();
    if (!_MI_SHADOW_IMPL_CheckDevExist(pstDevInfo))
    {
        s32Ret = E_MI_SYS_TASK_DROP;
        goto EXIT;
    }

    u16ChnId = pstInputTask->u16ChnId;
    pstChnRes = &pstDevInfo->pstChnRes[u16ChnId];
    InputBufQ = &pstChnRes->InputBufQ;
    MI_BUG_ON(1675, !pstInputTask->pastInputPortBufInfo[0]);
    DBG_INFO(1676, "u16ChnId:%u bChnEnable:%u, BufInfo0x%px\n", u16ChnId, pstChnRes->bChnEnable, pstInputTask->pastInputPortBufInfo[0]);

    pStl = _MI_SHADOW_IMPL_BufQueueGetStl(InputBufQ, E_MI_SHADOW_BUF_MIN, NULL, pstInputTask->pastInputPortBufInfo[0]);
    if (pStl)
    {
        if (pStl->status == E_MI_SHADOW_BUF_DONE)
        {
            s32Ret = E_MI_SYS_TASK_DONE;
        }
        else if (pStl->status == E_MI_SHADOW_BUF_RETRY)
        {
            s32Ret = E_MI_SYS_TASK_RETRY_LATER;
        }
        else
        {
            s32Ret = E_MI_SYS_TASK_DROP;
        }
        _MI_SHADOW_IMPL_BufQueueSetStl(InputBufQ, pStl, E_MI_SHADOW_BUF_UNCONFIG, NULL, NULL);
    }
    else
    {
        DBG_ERR(1698, "lost the Stl\n");
        s32Ret = E_MI_SYS_TASK_DROP;
    }

EXIT:
    MI_SHADOW_IMPL_DevInfoReadUnlock();
    DBG_INFO(1704, "ret[0x%x]\n", s32Ret);

    return s32Ret;
}

static MI_U32 _MI_SHADOW_IMPL_GetBufConfSize(const MI_SYS_BufConf_t *bufConf)
{
    if (bufConf->eBufType == E_MI_SYS_BUFDATA_RAW)
    {
        return bufConf->stRawCfg.u32Size;
    }
    else if (bufConf->eBufType == E_MI_SYS_BUFDATA_FRAME)
    {
        return 0;
    }

    return MI_ERR_SHADOW_FAILED;
}

static MI_U32 _MI_SHADOW_IMPL_GetBufInfoSize(const MI_SYS_BufInfo_t *bufInfo)
{
    if (bufInfo->eBufType == E_MI_SYS_BUFDATA_RAW)
    {
        return bufInfo->stRawData.u32BufSize;
    }
    else if (bufInfo->eBufType == E_MI_SYS_BUFDATA_FRAME)
    {
        return bufInfo->stFrameData.u32BufSize;
    }

    return MI_ERR_SHADOW_FAILED;
}

static mi_sys_TaskStatus_e _MI_SHADOW_IMPL_EnqueueAsyncOutputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    MI_SHADOW_IMPL_DevInfo_t *pstDevInfo = (MI_SHADOW_IMPL_DevInfo_t *)pUsrData;
    MI_U16 u16ChnId = 0;
    MI_S32 s32Ret = E_MI_SYS_TASK_DROP;
    MI_U32 u32BufConfSize = 0;
    MI_U32 u32BufInfoSize = 0;
    MI_SHADOW_IMPL_ChnRes_t *pstChnRes = NULL;
    MI_SHADOW_IMPL_PortBufResQueue_t *OutputBufQ = NULL;
    MI_SHADOW_IMPL_BufInfoQueueStl_t *pStl = NULL;

    MI_BUG_ON(1752, !pstOutputTask);
    MI_BUG_ON(1753, !pUsrData);

    MI_SHADOW_IMPL_DevInfoReadLock();
    if (!_MI_SHADOW_IMPL_CheckDevExist(pstDevInfo))
    {
        s32Ret = E_MI_SYS_TASK_DROP;
        goto UNLOCK;
    }
    if (pstDevInfo->eLastCallbackEvent == E_MI_SHADOW_CALLBACK_EVENT_SUSPEND)
    {
        s32Ret = E_MI_SYS_TASK_DROP;
        goto UNLOCK;
    }

    u16ChnId = pstOutputTask->u16ChnId;
    pstChnRes = &pstDevInfo->pstChnRes[u16ChnId];
    DBG_INFO(1772, "u16ChnId:%u bChnEnable:%u\n", u16ChnId, pstChnRes->bChnEnable);
    if (!pstChnRes->bChnEnable)
    {
        s32Ret = E_MI_SYS_TASK_DROP;
        goto UNLOCK;
    }

    OutputBufQ = &pstChnRes->OutputBufQ;
    CamOsMutexLock(&g_miShadowChangeStatusMute);
    pStl = _MI_SHADOW_IMPL_BufQueueGetStl(OutputBufQ, E_MI_SHADOW_BUF_POLLING, NULL, NULL);
    if (pStl)
    {
        if (!pstOutputTask->pastOutputPortBufInfo[0])
        {
            DBG_ERR(1786, "[%s:%d] pastOutputPortBufInfo.\n", __FUNCTION__, 1786);
            _MI_SHADOW_IMPL_BufQueueResetStl(OutputBufQ, pStl);
            s32Ret = E_MI_SYS_TASK_DROP;
            goto EXIT;
        }

        u32BufConfSize = _MI_SHADOW_IMPL_GetBufConfSize(&pStl->currBufConf);
        u32BufInfoSize = _MI_SHADOW_IMPL_GetBufInfoSize(pstOutputTask->pastOutputPortBufInfo[0]);
        if (u32BufConfSize != u32BufInfoSize)
        {
            DBG_ERR(1796, "Drop Stl For Unsutiable BufSize, conf[%d] Buf[%d]\n", u32BufConfSize, u32BufInfoSize);
            _MI_SHADOW_IMPL_BufQueueResetStl(OutputBufQ, pStl);
            s32Ret = E_MI_SYS_TASK_DROP;
            goto EXIT;
        }

        if (_MI_SHADOW_IMPL_BufQueueSetStl(OutputBufQ, pStl, E_MI_SHADOW_BUF_PREPARED, NULL, pstOutputTask->pastOutputPortBufInfo[0]) != MI_SUCCESS)
        {
            DBG_INFO(1805, "%s %d Failed to queue a prepared buf\n", __FUNCTION__, 1805);
        }
        s32Ret = E_MI_SYS_TASK_RUNING;
    }
    else
    {
        if (!pstOutputTask->pastOutputPortBufInfo[0])
        {
            DBG_ERR(1813, "[%s:%d] pastOutputPortBufInfo.\n", __FUNCTION__, 1813);
            s32Ret = E_MI_SYS_TASK_DROP;
            goto EXIT;
        }
        s32Ret = E_MI_SYS_TASK_RETRY_LATER;
    }

EXIT:
    CamOsMutexUnlock(&g_miShadowChangeStatusMute);
UNLOCK:
    MI_SHADOW_IMPL_DevInfoReadUnlock();
    DBG_INFO(1825, "ret[0x%x]\n", s32Ret);

    return s32Ret;
}

static mi_sys_TaskStatus_e _MI_SHADOW_IMPL_DequeueOutputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    MI_SHADOW_IMPL_DevInfo_t *pstDevInfo = (MI_SHADOW_IMPL_DevInfo_t *)pUsrData;
    MI_S32 s32Ret = E_MI_SYS_TASK_DROP;
    MI_U16 u16ChnId = 0;
    MI_SHADOW_IMPL_ChnRes_t *pstChnRes = NULL;
    MI_SHADOW_IMPL_PortBufResQueue_t *OutputBufQ = NULL;
    MI_SHADOW_IMPL_BufInfoQueueStl_t *pStl = NULL;

    MI_BUG_ON(1844, !pstOutputTask);
    MI_BUG_ON(1845, !pUsrData);

    MI_SHADOW_IMPL_DevInfoReadLock();
    if (!_MI_SHADOW_IMPL_CheckDevExist(pstDevInfo))
    {
        s32Ret = E_MI_SYS_TASK_DROP;
        goto EXIT;
    }

    u16ChnId = pstOutputTask->u16ChnId;
    pstChnRes = &pstDevInfo->pstChnRes[u16ChnId];
    OutputBufQ = &pstChnRes->OutputBufQ;
    MI_BUG_ON(1859, !pstOutputTask->pastOutputPortBufInfo[0]);
    DBG_INFO(1860, "u16ChnId:%u bChnEnable:%u BufInfo0x%px\n", u16ChnId, pstChnRes->bChnEnable, pstOutputTask->pastOutputPortBufInfo[0]);

    pStl = _MI_SHADOW_IMPL_BufQueueGetStl(OutputBufQ, E_MI_SHADOW_BUF_MIN, NULL, pstOutputTask->pastOutputPortBufInfo[0]);
    if (pStl)
    {
        if (pStl->status == E_MI_SHADOW_BUF_DONE)
        {
            s32Ret = E_MI_SYS_TASK_DONE;
        }
        else
        {
            s32Ret = E_MI_SYS_TASK_DROP;
        }
        _MI_SHADOW_IMPL_BufQueueSetStl(OutputBufQ, pStl, E_MI_SHADOW_BUF_UNCONFIG, NULL, NULL);
    }
    else
    {
        DBG_ERR(1880, "lost the Stl\n");
        s32Ret = E_MI_SYS_TASK_DROP;
    }

EXIT:
    MI_SHADOW_IMPL_DevInfoReadUnlock();
    DBG_INFO(1886, "ret[0x%x]\n", s32Ret);

    return s32Ret;
}

static mi_sys_TaskStatus_e _MI_SHADOW_IMPL_CheckOutputTaskStatus(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_U64 u64MillsecAfterTaskEnqueued, void *pUsrData)
{
    MI_SHADOW_IMPL_DevInfo_t *pstDevInfo = (MI_SHADOW_IMPL_DevInfo_t *)pUsrData;
    MI_U16 u16ChnId = 0;
    MI_S32 s32Ret = E_MI_SYS_TASK_DROP;
    MI_SHADOW_IMPL_ChnRes_t *pstChnRes = NULL;
    MI_SHADOW_IMPL_PortBufResQueue_t *OutputBufQ = NULL;
    MI_SHADOW_IMPL_BufStatus_e status = E_MI_SHADOW_BUF_MAX;

    MI_BUG_ON(1906, !pstOutputTask);
    MI_BUG_ON(1907, !pUsrData);

    MI_SHADOW_IMPL_DevInfoReadLock();
    if (!_MI_SHADOW_IMPL_CheckDevExist(pstDevInfo))
    {
        s32Ret = E_MI_SYS_TASK_DROP;
        goto EXIT;
    }

    u16ChnId = pstOutputTask->u16ChnId;
    pstChnRes = &pstDevInfo->pstChnRes[u16ChnId];
    MI_BUG_ON(1920, !pstOutputTask->pastOutputPortBufInfo[0]);
    DBG_INFO(1921, "u16ChnId:%u bChnEnable:%u BufInfo0x%px\n", u16ChnId, pstChnRes->bChnEnable, pstOutputTask->pastOutputPortBufInfo[0]);

    OutputBufQ = &pstChnRes->OutputBufQ;
    status = _MI_SHADOW_IMPL_BufQueueGetStatus(OutputBufQ, pstOutputTask->pastOutputPortBufInfo[0]);
    if (status == E_MI_SHADOW_BUF_DONE)
    {
        s32Ret = E_MI_SYS_TASK_DONE;
    }
    else if (status == E_MI_SHADOW_BUF_RETRY)
    {
        s32Ret = E_MI_SYS_TASK_DROP;
    }
    else
    {
        s32Ret = E_MI_SYS_TASK_RUNING;
    }

EXIT:
    MI_SHADOW_IMPL_DevInfoReadUnlock();
    DBG_INFO(1944, "Stl Status:%d ret:0x%x\n", status, s32Ret);

    return s32Ret;
}

static MI_S32 _MI_SHADOW_IMPL_OnPollingAsyncOutputTaskConfig(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnTaskOutBufConfig_t *pstOutBufConfig, MI_U32 u32TimeoutMs, void *pUsrData)
{
    MI_S32 s32Ret = MI_ERR_SHADOW_CHN_NO_CONTENT;
    MI_U16 u16ChnId = 0;
    MI_SHADOW_IMPL_ChnRes_t *pstChnRes = NULL;
    MI_SHADOW_IMPL_PortBufResQueue_t *OutputBufQ = NULL;
    MI_SHADOW_IMPL_DevInfo_t *pstDevInfo = (MI_SHADOW_IMPL_DevInfo_t *)pUsrData;
    MI_SHADOW_IMPL_BufInfoQueueStl_t *pStl = NULL;

    MI_BUG_ON(1966, !pUsrData);
    MI_BUG_ON(1967, !pstOutBufConfig);

    MI_SHADOW_IMPL_DevInfoReadLock();
    if (!_MI_SHADOW_IMPL_CheckDevExist(pstDevInfo))
    {
        goto UNLOCK;
    }

    u16ChnId = pstOutBufConfig->u16ChnId;
    if (u16ChnId >= pstDevInfo->u16DevChnNum)
    {
        goto UNLOCK;
    }

    pstChnRes = &pstDevInfo->pstChnRes[u16ChnId];
    if (!pstChnRes->bChnEnable)
    {
        goto UNLOCK;
    }

    DBG_INFO(1989, "u16ChnId:%u\n", u16ChnId);
    OutputBufQ = &pstChnRes->OutputBufQ;
    CamOsMutexLock(&g_miShadowChangeStatusMute);
    if (_MI_SHADOW_IMPL_BufQueueGetStlNum(OutputBufQ, E_MI_SHADOW_BUF_POLLING))
    {
        pStl = _MI_SHADOW_IMPL_BufQueueGetStl(OutputBufQ, E_MI_SHADOW_BUF_POLLING, NULL, NULL);
        DBG_INFO(1998, "Already Has a Polling Buf, try again\n");
    }
    else
    {
        DBG_INFO(2002, "No Polling Buf\n");
        if (_MI_SHADOW_IMPL_BufQueueGetStlNum(OutputBufQ, E_MI_SHADOW_BUF_CONFIGED) <= 0)
        {
            goto EXIT;
        }
        pStl = _MI_SHADOW_IMPL_BufQueueGetStl(OutputBufQ, E_MI_SHADOW_BUF_CONFIGED, NULL, NULL);
        if (!pStl)
        {
            goto EXIT;
        }
        DBG_INFO(2014, "Get A Configed Buf\n");
    }

    pstOutBufConfig->bNeedAllocOutputBuf[0] = TRUE;
    pstOutBufConfig->astOutputPortPerfBufConfig[0] = pStl->currBufConf;
    if (_MI_SHADOW_IMPL_BufQueueSetStl(OutputBufQ, pStl, E_MI_SHADOW_BUF_POLLING, NULL, NULL) == MI_SUCCESS)
    {
        s32Ret = MI_SUCCESS;
    }

EXIT:
    CamOsMutexUnlock(&g_miShadowChangeStatusMute);
UNLOCK:
    MI_SHADOW_IMPL_DevInfoReadUnlock();
    DBG_INFO(2033, "ret[0x%x]\n", s32Ret);

    return s32Ret;
}

static MI_S32 _MI_SHADOW_IMPL_BarrierAsyncOutputTask(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    return MI_SUCCESS;
}

static MI_S32 _MI_SHADOW_IMPL_OnGetInputPortBindCapability(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort, mi_sys_BindChnPort_t *pstChnPeerOutputPort, mi_sys_PortBindCaps_t *pstPortBindCaps, void *pUsrData)
{
    MI_BUG_ON(2057, !pstPortBindCaps);
    pstPortBindCaps->u16ExtSupportedBindMode = SHADOW_BIND_MODES;

    return MI_SUCCESS;
}

static MI_S32 _MI_SHADOW_IMPL_OnGetOutputPortBindCapability(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort, mi_sys_BindChnPort_t *pstChnPeerInputPort, mi_sys_PortBindCaps_t *pstPortBindCaps, void *pUsrData)
{
    MI_BUG_ON(2072, !pstPortBindCaps);
    pstPortBindCaps->u16ExtSupportedBindMode = SHADOW_BIND_MODES;

    return MI_SUCCESS;
}

static MI_BOOL _MI_SHADOW_IMPL_OnSupportOutputTaskReorder(void)
{
    return TRUE;
}

MI_S32 MI_SHADOW_IMPL_RegisterDev(MI_SHADOW_ModuleDevInfo_t *pstModDevInfo, MI_HANDLE *phShadow)
{
    MI_S32 s32Ret = MI_ERR_SHADOW_FAILED;
    int i = 0;
    MI_SHADOW_IMPL_DevInfo_t *pstDevInfo = NULL;
    mi_sys_ModuleDevInfo_t *pstModInfo = NULL;
    MI_U8 *pDumpBuf = NULL;

    if (!g_stDevMgr.bInit)
    {
        DBG_ERR(2092, "MI SHADOW Not Init\n");
        return MI_ERR_SHADOW_FAILED;
    }
    DBG_ENTER(2093, "");
    if (!pstModDevInfo)
    {
        DBG_ERR(2096, "pstModDevInfo Is Null\n");
        return MI_ERR_SHADOW_FAILED;
    }

    MI_SHADOW_IMPL_DevInfoWriteLock();
    pstDevInfo = CamOsMemAlloc(sizeof(MI_SHADOW_IMPL_DevInfo_t));
    MI_BUG_ON(2104, !pstDevInfo);
    if (!pstDevInfo)
    {
        return MI_ERR_SHADOW_NOMEM;
    }
    CamOsMemset(pstDevInfo, 0, sizeof(MI_SHADOW_IMPL_DevInfo_t));

    pstDevInfo->pstChnRes = CamOsMemAlloc(sizeof(MI_SHADOW_IMPL_ChnRes_t) * pstModDevInfo->u32DevChnNum);
    CamOsMemset(pstDevInfo->pstChnRes, 0, sizeof(MI_SHADOW_IMPL_ChnRes_t) * pstModDevInfo->u32DevChnNum);
    MI_BUG_ON(2113, !pstDevInfo->pstChnRes);
    for (i = 0; i < pstModDevInfo->u32DevChnNum; i++)
    {
        _MI_SHADOW_IMPL_BufQueueInit(&pstDevInfo->pstChnRes[i].InputBufQ, SHADOW_QUEUE_BUF_CNT);
        _MI_SHADOW_IMPL_BufQueueInit(&pstDevInfo->pstChnRes[i].OutputBufQ, SHADOW_QUEUE_BUF_CNT);
    }

    pstDevInfo->eModuleId = pstModDevInfo->eModuleId;
    pstDevInfo->u8DevId = pstModDevInfo->u32DevId;
    pstDevInfo->u16DevChnNum = pstModDevInfo->u32DevChnNum;
    pstDevInfo->u8DevInputPortNum = pstModDevInfo->u32InputPortNum;
    pstDevInfo->u8DevOutputPortNum = pstModDevInfo->u32OutputPortNum;

    pstModInfo = CamOsMemAlloc(sizeof(mi_sys_ModuleDevInfo_t));
    if (!pstModInfo)
    {
        DBG_ERR(2128, "fail to alloc mem\n");
        CamOsMemRelease(pstDevInfo);
        return MI_ERR_SHADOW_NOMEM;
    }
    CamOsMemset(pstModInfo, 0, sizeof(mi_sys_ModuleDevInfo_t));
    DBG_INFO(2134, "Register Device Info:eModuleId%d, u8DevId:%d, u16DevChnNum:%d, u8InputPortNum:%d, u8OutputPortNum:%d\n",
             pstModDevInfo->eModuleId, pstModDevInfo->u32DevId, pstModDevInfo->u32DevChnNum, pstModDevInfo->u32InputPortNum,
             pstModDevInfo->u32OutputPortNum);
    pstModInfo->eModuleId = pstModDevInfo->eModuleId;
    pstModInfo->u8DevId = pstModDevInfo->u32DevId;
    pstModInfo->u16DevChnNum = pstModDevInfo->u32DevChnNum;
    pstModInfo->u8DevInputPortNum = pstModDevInfo->u32InputPortNum;
    pstModInfo->u8DevOutputPortNum = pstModDevInfo->u32OutputPortNum;
    pstModInfo->u8DevPassNum = 1;
    pstModInfo->astDevPassOps[0].OnPreProcessInputTask = _MI_SHADOW_IMPL_OnPreProcessInputTask;
    pstModInfo->astDevPassOps[0].BarrierInputTask = _MI_SHADOW_IMPL_BarrierInputTask;
    pstModInfo->astDevPassOps[0].EnqueueInputTask = _MI_SHADOW_IMPL_EnqueueInputTask;
    pstModInfo->astDevPassOps[0].CheckInputTaskStatus = _MI_SHADOW_IMPL_CheckInputTaskStatus;
    pstModInfo->astDevPassOps[0].DequeueInputTask = _MI_SHADOW_IMPL_DequeueInputTask;
    pstModInfo->astDevPassOps[0].OnPollingAsyncOutputTaskConfig = _MI_SHADOW_IMPL_OnPollingAsyncOutputTaskConfig;
    pstModInfo->astDevPassOps[0].BarrierAsyncOutputTask = _MI_SHADOW_IMPL_BarrierAsyncOutputTask;
    pstModInfo->astDevPassOps[0].EnqueueAsyncOutputTask = _MI_SHADOW_IMPL_EnqueueAsyncOutputTask;
    pstModInfo->astDevPassOps[0].CheckOutputTaskStatus = _MI_SHADOW_IMPL_CheckOutputTaskStatus;
    pstModInfo->astDevPassOps[0].DequeueOutputTask = _MI_SHADOW_IMPL_DequeueOutputTask;
    pstModInfo->astDevPassOps[0].OnPmSuspendNotify = _MI_SHADOW_IMPL_SuspendNotify;
    pstModInfo->astDevPassOps[0].OnPmResumeNotify = _MI_SHADOW_IMPL_ResumeNotify;
    pstModInfo->astDevPassOps[0].OnSuspend = _MI_SHADOW_IMPL_Suspend;
    pstModInfo->astDevPassOps[0].OnResume = _MI_SHADOW_IMPL_Resume;
    pstModInfo->astDevPassOps[0].OnGetInputPortBindCapability = _MI_SHADOW_IMPL_OnGetInputPortBindCapability;
    pstModInfo->astDevPassOps[0].OnGetOutputPortBindCapability = _MI_SHADOW_IMPL_OnGetOutputPortBindCapability;
    pstModInfo->astDevPassOps[0].OnBindInputPort = NULL;
    pstModInfo->astDevPassOps[0].OnBindOutputPort = NULL;
    pstModInfo->astDevPassOps[0].OnUnBindInputPort = NULL;
    pstModInfo->astDevPassOps[0].OnUnBindOutputPort = NULL;
    pstModInfo->astDevPassOps[0].force_accept_multi_inputtsk_count = 2;
    pstModInfo->astDevPassOps[0].OnSupportOutputTaskReorder = _MI_SHADOW_IMPL_OnSupportOutputTaskReorder;
    DBG_INFO(2221, "pstDevInfo:[%px], pstDevInfo->pstChnRes[%px]\n", pstDevInfo, pstDevInfo->pstChnRes);

    gp_stMiShadowModRefDbgParam = CamOsMemAlloc(sizeof(MI_SHADOW_ModRefOpsParam_t));
    if (!gp_stMiShadowModRefDbgParam)
    {
        DBG_ERR(2227, "fail to alloc mem\n");
        CamOsMemRelease(pstDevInfo);
        CamOsMemRelease(pstModInfo);
        return MI_ERR_SHADOW_NOMEM;
    }
    CamOsMemset(gp_stMiShadowModRefDbgParam, 0, sizeof(MI_SHADOW_ModRefOpsParam_t));
    gp_stMiShadowModRefDbgParam->pstShadowProcfsOps = CamOsMemAlloc(sizeof(MI_SHADOW_ModRefOps_t));
    if (!gp_stMiShadowModRefDbgParam->pstShadowProcfsOps)
    {
        DBG_ERR(2238, "fail to alloc mem\n");
        CamOsMemRelease(pstDevInfo);
        CamOsMemRelease(pstModInfo);
        CamOsMemRelease(gp_stMiShadowModRefDbgParam);
        return MI_ERR_SHADOW_NOMEM;
    }
    CamOsMemset(gp_stMiShadowModRefDbgParam->pstShadowProcfsOps, 0, sizeof(MI_SHADOW_ModRefOps_t));
    gp_stMiShadowModRefDbgParam->pstShadowProcfsOps->MI_SHADOW_SetWakeUpDevCallback = MI_SHADOW_IMPL_SetWakeUpDevCallback;
    gp_stMiShadowModRefDbgParam->pstShadowProcfsOps->MI_SHADOW_ParaseShadowBufStatus = _MI_SHADOW_IMPL_ParaseShadowBufStatus;

    pDumpBuf = CamOsMemAlloc(MI_SHADOW_DUMP_BUFFER_SIZE);
    MI_BUG_ON(2253, !pDumpBuf);

    *phShadow = (MI_U32)g_mi_sys_internal_apis.mi_sys_RegisterDev(pstModInfo, pstDevInfo, gp_stMiShadowModRefDbgParam, MI_DEVICE_GetSelfDir_shadow());
    if (*phShadow)
    {
        CamOsMemcpy(&pstDevInfo->stRegDevParams, pstModDevInfo, sizeof(MI_SHADOW_ModuleDevInfo_t));
        pstDevInfo->hShadow = *phShadow;
        CamOsConditionInit(&pstDevInfo->stWaitCallback);
        CamOsConditionInit(&pstDevInfo->stWaitCallbackResult);
        CamOsConditionInit(&pstDevInfo->stWaitOnInputTask);
        CAM_OS_LIST_ADD_TAIL(&pstDevInfo->list, &g_stDevMgr.listDevInfoHead);
        pstDevInfo->pDumpBuf = pDumpBuf;
        s32Ret = MI_SUCCESS;
    }
    else
    {
        for (i = 0; i < pstDevInfo->u16DevChnNum; i++)
        {
            _MI_SHADOW_IMPL_BufQueueDeinit(pstDevInfo->hShadow, &pstDevInfo->pstChnRes[i].InputBufQ);
            _MI_SHADOW_IMPL_BufQueueDeinit(pstDevInfo->hShadow, &pstDevInfo->pstChnRes[i].OutputBufQ);
        }
        CamOsMemRelease(pstDevInfo->pstChnRes);
        CamOsMemRelease(pstDevInfo);
        if (pDumpBuf)
        {
            CamOsMemRelease(pDumpBuf);
        }
        if (gp_stMiShadowModRefDbgParam->pstShadowProcfsOps)
        {
            CamOsMemRelease(gp_stMiShadowModRefDbgParam->pstShadowProcfsOps);
        }
        if (gp_stMiShadowModRefDbgParam)
        {
            CamOsMemRelease(gp_stMiShadowModRefDbgParam);
        }
        s32Ret = MI_ERR_SHADOW_FAILED;
    }
    MI_SHADOW_IMPL_DevInfoWriteUnlock();
    CamOsMemRelease(pstModInfo);

    return s32Ret;
}

static MI_BOOL _MI_SHADOW_IMPL_CheckDevExist(MI_SHADOW_IMPL_DevInfo_t *pd)
{
    MI_SHADOW_IMPL_DevInfo_t *p = NULL, *n = NULL;

    if (!g_stDevMgr.bInit)
    {
        return FALSE;
    }

    DBG_INFO(2317, "DevInfo: 0x%px\n", pd);
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(p, n, &g_stDevMgr.listDevInfoHead, list)
    {
        if (p == pd)
        {
            return TRUE;
        }
    }

    return FALSE;
}

static int _MI_SHADOW_IMPL_UnRegisterDev(MI_SHADOW_IMPL_DevInfo_t *pstDevInfo)
{
    int i = 0;
    MI_HANDLE hShadow = pstDevInfo->hShadow;
    MI_SHADOW_IMPL_ChnRes_t *pstChnRes = NULL;

    pstDevInfo->eLastCallbackEvent = E_MI_SHADOW_CALLBACK_EVENT_EXIT;
    CamOsConditionWakeUpAll(&pstDevInfo->stWaitCallback);
    CamOsConditionWakeUpAll(&pstDevInfo->stWaitCallbackResult);
    for (i = 0; i < pstDevInfo->u16DevChnNum; i++)
    {
        pstChnRes = &pstDevInfo->pstChnRes[i];
        _MI_SHADOW_IMPL_BufQueueDeinit(hShadow, &pstChnRes->InputBufQ);
        _MI_SHADOW_IMPL_BufQueueDeinit(hShadow, &pstChnRes->OutputBufQ);
        if (pstChnRes->bChnEnable)
        {
            g_mi_sys_internal_apis.mi_sys_DisableChannel(SHADOW_DRV_HANDLE(hShadow), i);
        }
    }
    CamOsMemRelease(pstDevInfo->pstChnRes);

    if (pstDevInfo->pDumpBuf)
    {
        CamOsMemRelease(pstDevInfo->pDumpBuf);
        pstDevInfo->pDumpBuf = NULL;
    }
    if (gp_stMiShadowModRefDbgParam->pstShadowProcfsOps)
    {
        CamOsMemRelease(gp_stMiShadowModRefDbgParam->pstShadowProcfsOps);
    }
    if (gp_stMiShadowModRefDbgParam)
    {
        CamOsMemRelease(gp_stMiShadowModRefDbgParam);
    }

    g_mi_sys_internal_apis.mi_sys_UnRegisterDev(SHADOW_DRV_HANDLE(hShadow));
    CamOsConditionDeinit(&pstDevInfo->stWaitCallback);
    CamOsConditionDeinit(&pstDevInfo->stWaitCallbackResult);
    CamOsConditionDeinit(&pstDevInfo->stWaitOnInputTask);
    CamOsMemRelease(pstDevInfo);

    return 0;
}

MI_S32 MI_SHADOW_IMPL_UnRegisterDev(MI_HANDLE hShadow)
{
    MI_S32 s32Ret = MI_ERR_SHADOW_FAILED;
    MI_SHADOW_IMPL_DevInfo_t *p = NULL, *n = NULL;
    MI_SHADOW_IMPL_DevInfo_t *pstDevInfo = NULL;

    if (!g_stDevMgr.bInit)
    {
        DBG_ERR(2380, "MI SHADOW Not Init\n");
        return MI_ERR_SHADOW_FAILED;
    }
    DBG_INFO(2382, "hShadow:0x%x\n", hShadow);

    MI_SHADOW_IMPL_DevInfoWriteLock();
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(p, n, &g_stDevMgr.listDevInfoHead, list)
    {
        pstDevInfo = p;
        if (pstDevInfo->hShadow == hShadow)
        {
            CAM_OS_LIST_DEL(&pstDevInfo->list);
            s32Ret = MI_SUCCESS;
            break;
        }
    }
    MI_SHADOW_IMPL_DevInfoWriteUnlock();

    if (s32Ret == MI_SUCCESS)
    {
        _MI_SHADOW_IMPL_UnRegisterDev(pstDevInfo);
    }

    return s32Ret;
}

MI_S32 MI_SHADOW_IMPL_ExitEventThread(MI_HANDLE hShadow)
{
    MI_SHADOW_IMPL_DevInfo_t *p = NULL, *n = NULL;
    MI_SHADOW_IMPL_DevInfo_t *pstDevInfo = NULL;

    if (!g_stDevMgr.bInit)
    {
        DBG_ERR(2407, "MI SHADOW Not Init\n");
        return MI_ERR_SHADOW_FAILED;
    }
    DBG_INFO(2408, "hShadow:0x%x\n", hShadow);

    MI_SHADOW_IMPL_DevInfoReadLock();
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(p, n, &g_stDevMgr.listDevInfoHead, list)
    {
        if (p)
        {
            if (p->hShadow == hShadow)
            {
                pstDevInfo = p;
                DBG_INFO(2417, "_MI_SHADOW_WakeUp pstDevInfo->stWaitCallback:before\n");
                pstDevInfo->eLastCallbackEvent = E_MI_SHADOW_CALLBACK_EVENT_EXIT;
                pstDevInfo->bReceiveEvent = 1;
                pstDevInfo->bResultEvent = 1;
                CamOsConditionWakeUpAll(&pstDevInfo->stWaitCallback);
                CamOsConditionWakeUpAll(&pstDevInfo->stWaitCallbackResult);
                DBG_INFO(2423, "_MI_SHADOW_WakeUp pstDevInfo->stWaitCallback:after\n");
                pstDevInfo->s32CallbackResult = MI_SUCCESS;
                break;
            }
        }
    }
    MI_SHADOW_IMPL_DevInfoReadUnlock();

    return MI_SUCCESS;
}

MI_S32 MI_SHADOW_IMPL_SetInputPortBufExtConf(MI_HANDLE hShadow, MI_U32 u32ChnId, MI_U32 u32PortId, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf)
{
    return g_mi_sys_internal_apis.mi_sys_SetInputPortBufExtConf(SHADOW_DRV_HANDLE(hShadow), u32ChnId, 0, u32PortId, pstBufExtraConf);
}

MI_S32 MI_SHADOW_IMPL_SetOutputPortBufExtConf(MI_HANDLE hShadow, MI_U32 u32ChnId, MI_U32 u32PortId, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf)
{
    return g_mi_sys_internal_apis.mi_sys_SetOutputPortBufExtConf(SHADOW_DRV_HANDLE(hShadow), u32ChnId, 0, u32PortId, pstBufExtraConf);
}

MI_S32 MI_SHADOW_IMPL_GetOutputPortBuf(MI_HANDLE hShadow, MI_U32 u32ChnId, MI_U32 u32PortId, MI_SYS_BufConf_t *pstBufConfig, MI_SYS_BufInfo_t *pstBufInfo, MI_BOOL *pbBlockedByRateCtrl, MI_SYS_BUF_HANDLE *phBufHandle)
{
    if (!g_stDevMgr.bInit)
    {
        DBG_ERR(2452, "MI SHADOW Not Init\n");
        return MI_ERR_SHADOW_FAILED;
    }
    if (!pstBufConfig)
    {
        DBG_ERR(2455, "BufConfig Is Null\n");
        return MI_ERR_SHADOW_FAILED;
    }

    return MI_SHADOW_IMPL_GetPortBuf(hShadow, u32ChnId, u32PortId, pstBufConfig, pstBufInfo, pbBlockedByRateCtrl, phBufHandle);
}

MI_S32 MI_SHADOW_IMPL_GetInputPortBuf(MI_HANDLE hShadow, MI_U32 u32ChnId, MI_U32 u32PortId, MI_SYS_BufInfo_t *pstBufInfo, MI_SYS_BUF_HANDLE *phBufHandle)
{
    if (!g_stDevMgr.bInit)
    {
        DBG_ERR(2477, "MI SHADOW Not Init\n");
        return MI_ERR_SHADOW_FAILED;
    }

    return MI_SHADOW_IMPL_GetPortBuf(hShadow, u32ChnId, u32PortId, NULL, pstBufInfo, NULL, phBufHandle);
}

MI_S32 MI_SHADOW_IMPL_DoneBuf(MI_HANDLE hShadow, MI_SYS_BUF_HANDLE hBufHandle, MI_BOOL bDone)
{
    MI_S32 s32Ret = MI_ERR_SHADOW_FAILED;
    MI_U16 u16ChnId = 0;
    MI_SYS_BufInfo_t *pstSysBufInfo = NULL;
    MI_SHADOW_IMPL_DevInfo_t *pstDevInfo = NULL;
    MI_SHADOW_IMPL_ChnRes_t *pstChnRes = NULL;
    MI_SHADOW_IMPL_PortBufResQueue_t *pstShaDowQueue = NULL;
    MI_SHADOW_IMPL_BufInfoQueueStl_t *pStl = NULL;

    if (!g_stDevMgr.bInit)
    {
        DBG_ERR(2500, "MI SHADOW Not Init\n");
        return MI_ERR_SHADOW_FAILED;
    }

    MI_SHADOW_IMPL_DevInfoReadLock();
    pstDevInfo = _MI_SHADOW_IMPL_GetDevInfo(hShadow);
    if (!pstDevInfo)
    {
        DBG_ERR(2506, "Cannot find DevInfo\n");
        s32Ret = MI_ERR_SHADOW_FAILED;
        goto EXIT;
    }

    DBG_INFO(2511, "hBufHandle[0x%x]\n", hBufHandle);
    pstSysBufInfo = _MI_SHADOW_IMPL_GetSysBufInfo(SHADOW_DRV_HANDLE(hShadow), hBufHandle, TRUE);
    if (pstSysBufInfo)
    {
        for (u16ChnId = 0; u16ChnId < pstDevInfo->u16DevChnNum; u16ChnId++)
        {
            pstChnRes = &pstDevInfo->pstChnRes[u16ChnId];
            pstShaDowQueue = &pstChnRes->OutputBufQ;
            pStl = _MI_SHADOW_IMPL_BufQueueGetStl(pstShaDowQueue, E_MI_SHADOW_BUF_MIN, NULL, pstSysBufInfo);
            if (pStl)
            {
                break;
            }
            pstShaDowQueue = &pstChnRes->InputBufQ;
            pStl = _MI_SHADOW_IMPL_BufQueueGetStl(pstShaDowQueue, E_MI_SHADOW_BUF_MIN, NULL, pstSysBufInfo);
            if (pStl)
            {
                break;
            }
        }

        if (u16ChnId >= pstDevInfo->u16DevChnNum)
        {
            DBG_ERR(2536, "Can not find pStl, pstSysBufInfo:%px\n", pstSysBufInfo);
            s32Ret = MI_ERR_SHADOW_FAILED;
            goto EXIT;
        }
        DBG_INFO(2540, "Exec mi_sys_FinishBuf s32Ret:0 pstSysBufInfo:%px\n", pstSysBufInfo);
    }
    else
    {
        DBG_INFO(2544, "Can not find pstSysBufInfo, Channel/Port Has been Disable\n");
        s32Ret = MI_SUCCESS;
        goto EXIT;
    }

    pStl->hCurrBufHandle = 0;
    DBG_INFO(2550, "Cannot Set Status %d, %d\n", bDone, pStl->status);
    if (bDone)
    {
        s32Ret = _MI_SHADOW_IMPL_BufQueueSetStl(pstShaDowQueue, pStl, E_MI_SHADOW_BUF_DONE, NULL, NULL);
    }
    else
    {
        s32Ret = _MI_SHADOW_IMPL_BufQueueSetStl(pstShaDowQueue, pStl, E_MI_SHADOW_BUF_RETRY, NULL, NULL);
    }
    if (s32Ret < 0)
    {
        s32Ret = MI_ERR_SHADOW_FAILED;
    }
    g_mi_sys_internal_apis.mi_sys_NotifyWakeupISREvent(SHADOW_DRV_HANDLE(hShadow), 0, -1, FALSE);

EXIT:
    MI_SHADOW_IMPL_DevInfoReadUnlock();
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(2571, "Ret[0x%x]\n", s32Ret);
    }

    return s32Ret;
}

MI_S32 MI_SHADOW_IMPL_FinishBuf(MI_HANDLE hShadow, MI_SYS_BUF_HANDLE hBufHandle)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = MI_SHADOW_IMPL_DoneBuf(hShadow, hBufHandle, TRUE);

    return s32Ret;
}

MI_S32 MI_SHADOW_IMPL_RewindBuf(MI_HANDLE hShadow, MI_SYS_BUF_HANDLE hBufHandle)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = MI_SHADOW_IMPL_DoneBuf(hShadow, hBufHandle, FALSE);

    return s32Ret;
}

MI_S32 MI_SHADOW_IMPL_WaitOnInputTaskAvailable(MI_HANDLE hShadow, MI_S32 u32TimeOutMs)
{
    MI_SHADOW_IMPL_DevInfo_t *pstDevInfo = NULL;
    MI_SHADOW_IMPL_ChnRes_t *pstChnRes = NULL;
    MI_SHADOW_IMPL_PortBufResQueue_t *pstShaDowQueue = NULL;
    MI_S32 s32Ret = MI_SUCCESS;
    MI_BOOL bAvailable = FALSE;
    MI_U16 u16ChnId = 0;

    if (!g_stDevMgr.bInit)
    {
        DBG_ERR(2603, "MI SHADOW Not Init\n");
        return MI_ERR_SHADOW_FAILED;
    }
    DBG_INFO(2605, "hShadow:0x%x, u32TimeOutMs:%d\n", hShadow, u32TimeOutMs);

    MI_SHADOW_IMPL_DevInfoReadLock();
    pstDevInfo = _MI_SHADOW_IMPL_GetDevInfo(hShadow);
    if (!pstDevInfo)
    {
        DBG_ERR(2611, "Cannot find DevInfo\n");
        s32Ret = MI_ERR_SHADOW_FAILED;
        goto EXIT;
    }

    for (u16ChnId = 0; u16ChnId < pstDevInfo->u16DevChnNum; u16ChnId++)
    {
        pstChnRes = &pstDevInfo->pstChnRes[u16ChnId];
        if (pstChnRes->bChnEnable)
        {
            pstShaDowQueue = &pstChnRes->InputBufQ;
            if (_MI_SHADOW_IMPL_BufQueueGetStlNum(pstShaDowQueue, E_MI_SHADOW_BUF_PREPARED) > 0)
            {
                bAvailable = TRUE;
                break;
            }
        }
    }

    DBG_INFO(2632, "ChnId%u\n", u16ChnId);
    if (!bAvailable)
    {
        pstDevInfo->bWaitOnInputTaskEvent = 0;
        s32Ret = CamOsConditionTimedWait(&pstDevInfo->stWaitOnInputTask, pstDevInfo->bWaitOnInputTaskEvent != 0, u32TimeOutMs);
        if (!pstDevInfo->bWaitOnInputTaskEvent)
        {
            DBG_INFO(2641, "MI_SHADOW_IMPL_WaitOnInputTaskAvaila: bWaitOnInputTaskEvent=%d, timeout!!!\n", pstDevInfo->bWaitOnInputTaskEvent);
        }
    }

EXIT:
    MI_SHADOW_IMPL_DevInfoReadUnlock();
    if (pstDevInfo)
    {
        DBG_INFO(2650, "s32Ret:%d bWaitOnInputTaskEvent:%d\n", s32Ret, pstDevInfo->bWaitOnInputTaskEvent);
    }
    else
    {
        DBG_INFO(2654, "s32Ret:\n", s32Ret);
    }

    return MI_SUCCESS;
}
