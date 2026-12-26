#include <linux/kernel.h>
#include <linux/string.h>
#include <linux/wait.h>
#include <linux/sched.h>

#include "cam_os_wrapper.h"
#include "cam_os_util_list.h"
#include "cam_os_condition.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_shadow_datatype.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "mi_sys_internal.h"
#include "mi_print.h"
#include "mi_shadow_impl.h"
#include "mi_sys_debug.h"

#define DBG_API_ENTER(line, fmt, args...) MI_SYS_DBG_PRINT(MI_DBG_API, line, "\033[1;36m>>>%s[%d] ", fmt, ##args)

#define MI_SHADOW_QUEUE_BUF_CNT 2

enum MI_SHADOW_TRACELEVEL_e
{
    E_MI_SHADOW_TRACE_DISABLE = 0,
    E_MI_SHADOW_TRACE_WARN = 1,
    E_MI_SHADOW_TRACE_INFO = 2,
    E_MI_SHADOW_TRACE_DEBUG = 3,
    E_MI_SHADOW_TRACE_USR = 4,
    E_MI_SHADOW_TRACE_SYS = 5,
    E_MI_SHADOW_TRACE_ALL = 6,
    E_MI_SHADOW_TRACE_SHOW_STL = 7,
    E_MI_SHADOW_TRACE_MAX = 8,
};

enum MI_SHADOW_CHNNEL_STATUS_e
{
    E_MI_SHADOW_BUF_MIN = 0,
    E_MI_SHADOW_BUF_UNCONFIG = 1,
    E_MI_SHADOW_BUF_CONFIGED = 2,
    E_MI_SHADOW_BUF_PREPARED = 3,
    E_MI_SHADOW_BUF_USING = 4,
    E_MI_SHADOW_BUF_DONE = 5,
    E_MI_SHADOW_BUF_RETRY = 6,
    E_MI_SHADOW_BUF_POLLING = 7,
    E_MI_SHADOW_BUF_MAX = 8,
};

typedef enum MI_SHADOW_CHNNEL_STATUS_e MI_SHADOW_Buf_Status_e;

struct MI_SHADOW_Queue_STL_s
{
    MI_SHADOW_Buf_Status_e status;
    MI_SYS_BufConf_t currBufConf;
    MI_SYS_BufInfo_t *pCurrBufInfo;
    MI_SYS_BUF_HANDLE hCurrBufHandle;
    struct CamOsListHead_t list;
    void *queue;
};

typedef struct MI_SHADOW_Queue_STL_s MI_SHADOW_BufInfo_STL_t;

struct MI_SHADOW_PortBufRes_s
{
    bool inited;
    CamOsTsem_t semLock;
    struct CamOsListHead_t list;
    MI_SHADOW_BufInfo_STL_t *stl_list;
    int total_buf_cout;
};

typedef struct MI_SHADOW_PortBufRes_s MI_SHADOW_Queue_t;

struct MI_SHADOW_ChnRes_s
{
    bool bChnEnable;
    MI_SHADOW_Queue_t InputBufQ;
    MI_SHADOW_Queue_t OutputBufQ;
};

typedef struct MI_SHADOW_ChnRes_s MI_SHADOW_ChnRes_t;

struct MI_SHADOW_DevInfo_s
{
    int trace_mode;
    int trace_level;
    struct CamOsListHead_t list;
    MI_ModuleId_e eModuleId;
    MI_U32 u32DevId;
    MI_U32 u32DevInputPortNum;
    MI_U32 u32DevOutputPortNum;
    MI_U32 u32DevChnNum;
    MI_HANDLE hShadow;
    CamOsCondition_t stWaitCallback;
    CamOsCondition_t stWaitCallbackResult;
    CamOsCondition_t stWaitOnInputTask;
    MI_S32 s32CallbackResult;
    MI_U32 bReceiveEvent;
    MI_U32 bResultEvent;
    MI_U32 bWaitOnInputTaskEvent;
    MI_U8 *pDumpBuf;
    MI_SHADOW_ModuleDevInfo_t stRegDevParams;
    MI_SYS_ChnPort_t stOnCbChnCurryPort;
    MI_SYS_ChnPort_t stOnCbChnPeerPort;
    MI_U8 argc;
    MI_U8 **argv;
    MI_SHADOW_ChnRes_t *pstChnRes;
    MI_SHADOW_CALLBACK_EVENT_e eLastCallbackEvent;
};

typedef struct MI_SHADOW_DevInfo_s MI_SHADOW_DevInfo_t;

struct MI_SHADOW_DevMgr_s
{
    struct CamOsListHead_t listDevInfoHead;
    CamOsIdr_t buf_info_idr;
    CamOsTsem_t idr_mutex;
    CamOsCondition_t rw_lock_waitqueue;
    CamOsSpinlock_t rw_spinlock;
    MI_S32 s32RWCount;
    CamOsRwsem_t rw_sem;
    MI_BOOL bInit;
};

typedef struct MI_SHADOW_DevMgr_s MI_SHADOW_DevMgr_t;

MI_SHADOW_DevMgr_t _stDevMgr;
static CamOsMutex_t g_miShadowChangeStatusMute;

void MI_SHADOW_DevInfo_ReadLock(void)
{
    CamOsRwsemDownRead(&_stDevMgr.rw_sem);
}

void MI_SHADOW_DevInfo_ReadUnlock(void)
{
    CamOsRwsemUpRead(&_stDevMgr.rw_sem);
}

void MI_SHADOW_DevInfo_WriteLock(void)
{
    CamOsRwsemDownWrite(&_stDevMgr.rw_sem);
}

void MI_SHADOW_DevInfo_WriteUnlock(void)
{
    CamOsRwsemUpWrite(&_stDevMgr.rw_sem);
}

static inline bool BufQueue_List_CheckStl_Exist(MI_SHADOW_Queue_t *queue, MI_SHADOW_BufInfo_STL_t *stl)
{
    MI_SHADOW_BufInfo_STL_t *tstl = NULL;

    CAM_OS_LIST_FOR_EACH_ENTRY(tstl, &queue->list, list)
    {
        if (tstl == stl)
        {
            return true;
        }
    }

    return false;
}

static inline MI_SHADOW_Buf_Status_e BufQueue_SetStl_Status(MI_SHADOW_BufInfo_STL_t *stl, MI_SHADOW_Buf_Status_e status)
{
    stl->status = status;

    return stl->status;
}

static inline int BufQueue_PutStl(MI_SHADOW_Queue_t *queue, MI_SHADOW_BufInfo_STL_t *stl)
{
    if (BufQueue_List_CheckStl_Exist(queue, stl))
    {
        DBG_WRN(340, "Buf already exist, status %d\n", stl->status);
        return 0;
    }

    CAM_OS_LIST_ADD_TAIL(&stl->list, &queue->list);

    return 0;
}

static inline MI_SHADOW_BufInfo_STL_t *BufQueue_GetStl_By_Status(MI_SHADOW_Queue_t *queue, MI_SHADOW_Buf_Status_e status)
{
    MI_SHADOW_BufInfo_STL_t *p = NULL, *n = NULL;
    MI_SHADOW_BufInfo_STL_t *stl = NULL;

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

static inline bool _BufConfEqual(const MI_SYS_BufConf_t *stBufconf, const MI_SYS_BufConf_t *dtBufconf)
{
    if (stBufconf->eBufType != dtBufconf->eBufType)
    {
        return false;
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
            return false;
    }
}

static MI_SHADOW_BufInfo_STL_t *BufQueue_GetStl_By_BufConf(MI_SHADOW_Queue_t *queue, const MI_SYS_BufConf_t *pBufConf)
{
    MI_SHADOW_BufInfo_STL_t *p = NULL, *n = NULL;
    MI_SHADOW_BufInfo_STL_t *stl = NULL;

    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(p, n, &queue->list, list)
    {
        if (_BufConfEqual(&p->currBufConf, pBufConf))
        {
            stl = p;
            CAM_OS_LIST_DEL(&stl->list);
            break;
        }
    }

    return stl;
}

static inline MI_SHADOW_BufInfo_STL_t *BufQueue_GetStl_By_BufInfo(MI_SHADOW_Queue_t *queue, const MI_SYS_BufInfo_t *pBufInfo)
{
    MI_SHADOW_BufInfo_STL_t *p = NULL, *n = NULL;
    MI_SHADOW_BufInfo_STL_t *stl = NULL;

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

static inline int BufQueue_SetStl_Attr(MI_SHADOW_BufInfo_STL_t *stl, const MI_SYS_BufConf_t *pBufConf, MI_SYS_BufInfo_t *const pBufInfo)
{
    if (pBufConf)
    {
        memcpy(&stl->currBufConf, pBufConf, sizeof(MI_SYS_BufConf_t));
    }
    else if (pBufInfo)
    {
        stl->pCurrBufInfo = pBufInfo;
    }
    else
    {
        memset(&stl->currBufConf, 0, sizeof(MI_SYS_BufConf_t));
        stl->pCurrBufInfo = NULL;
    }

    return 0;
}

static inline int _MI_SHADOW_BufQueue_Init(MI_SHADOW_Queue_t *queue, int BufCout)
{
    int i = 0;
    MI_SHADOW_BufInfo_STL_t *stl = NULL;

    if (!queue)
    {
        DBG_ERR(465, "Param Err\n");
        return MI_ERR_SHADOW_FAILED;
    }
    if (queue->inited)
    {
        DBG_ERR(467, "Param Err\n");
        return MI_ERR_SHADOW_FAILED;
    }

    CamOsTsemInit(&queue->semLock, 1);
    CAM_OS_INIT_LIST_HEAD(&queue->list);
    CamOsTsemDown(&queue->semLock);
    queue->stl_list = CamOsMemAlloc(sizeof(MI_SHADOW_BufInfo_STL_t) * BufCout);
    for (i = 0; i < BufCout; i++)
    {
        stl = &queue->stl_list[i];
        stl->status = E_MI_SHADOW_BUF_UNCONFIG;
        stl->queue = queue;
        CAM_OS_LIST_ADD_TAIL(&stl->list, &queue->list);
    }
    queue->total_buf_cout = BufCout;
    queue->inited = true;
    CamOsTsemUp(&queue->semLock);

    return 0;
}

static inline MI_SYS_BufInfo_t *_MI_SHADOW_GetSysBufInfo(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_SYS_BUF_HANDLE hBufHandle, MI_BOOL bFlushCache);

static void _MI_SHADOW_BufQueue_Deinit(MI_HANDLE hShadow, MI_SHADOW_Queue_t *queue)
{
    int i = 0;
    MI_SHADOW_BufInfo_STL_t *stl = NULL;

    if (!queue)
    {
        DBG_ERR(492, "Param Err\n");
        return;
    }
    if (!queue->inited)
    {
        DBG_ERR(493, "Param Err\n");
        return;
    }

    CamOsTsemDown(&queue->semLock);
    CAM_OS_INIT_LIST_HEAD(&queue->list);
    for (i = 0; i < queue->total_buf_cout; i++)
    {
        stl = &queue->stl_list[i];
        if (stl->status == E_MI_SHADOW_BUF_USING)
        {
            _MI_SHADOW_GetSysBufInfo((MI_SYS_DRV_HANDLE)hShadow, stl->hCurrBufHandle, TRUE);
            stl->hCurrBufHandle = 0;
            stl->status = E_MI_SHADOW_BUF_DONE;
        }
    }
    CamOsMemRelease(queue->stl_list);
    queue->total_buf_cout = 0;
    queue->inited = false;
    CamOsTsemUp(&queue->semLock);
}

static int _MI_SHADOW_BufQueue_ResetStl(MI_SHADOW_Queue_t *queue, MI_SHADOW_BufInfo_STL_t *stl)
{
    if (!queue)
    {
        DBG_ERR(530, "Param Err\n");
        return MI_ERR_SHADOW_FAILED;
    }
    if (!queue->inited)
    {
        DBG_ERR(531, "Param Err\n");
        return MI_ERR_SHADOW_FAILED;
    }
    if (!stl)
    {
        DBG_ERR(532, "Param Err\n");
        return MI_ERR_SHADOW_FAILED;
    }

    CamOsTsemDown(&queue->semLock);
    if (!BufQueue_List_CheckStl_Exist(queue, stl))
    {
        stl->status = E_MI_SHADOW_BUF_UNCONFIG;
        CAM_OS_LIST_ADD_TAIL(&stl->list, &queue->list);
    }
    CamOsTsemUp(&queue->semLock);

    return 0;
}

static inline char *parase_ShadowBufStatus(MI_SHADOW_Buf_Status_e status);

static int _MI_SHADOW_BufQueue_Reset(MI_HANDLE hShadow, MI_SHADOW_Queue_t *queue)
{
    int count = 0;
    int ret = 0;
    MI_SHADOW_BufInfo_STL_t *stl = NULL;

    if (!queue)
    {
        DBG_ERR(551, "Param Err\n");
        return MI_ERR_SHADOW_FAILED;
    }
    if (!queue->inited)
    {
        DBG_ERR(552, "Param Err\n");
        return MI_ERR_SHADOW_FAILED;
    }

    CamOsTsemDown(&queue->semLock);
    CAM_OS_LIST_FOR_EACH_ENTRY(stl, &queue->list, list)
    {
        DBG_INFO(557, "status:%8s bufInfo:0x%8p inlist:%6s\n", parase_ShadowBufStatus(stl->status), stl->pCurrBufInfo,
                 CAM_OS_LIST_EMPTY(&stl->list) ? "no" : "yes");
        if (stl->status == E_MI_SHADOW_BUF_USING)
        {
            _MI_SHADOW_GetSysBufInfo((MI_SYS_DRV_HANDLE)hShadow, stl->hCurrBufHandle, TRUE);
            stl->hCurrBufHandle = 0;
            stl->status = E_MI_SHADOW_BUF_DONE;
        }
        else if (stl->status == E_MI_SHADOW_BUF_PREPARED || stl->status == E_MI_SHADOW_BUF_DONE || stl->status == E_MI_SHADOW_BUF_RETRY)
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

static int _MI_SHADOW_BufQueue_SetStl(MI_SHADOW_Queue_t *queue, MI_SHADOW_BufInfo_STL_t *stl, MI_SHADOW_Buf_Status_e status,
                                      const MI_SYS_BufConf_t *pBufConf, MI_SYS_BufInfo_t *const pBufInfo)
{
    MI_S32 s32Ret = MI_ERR_SHADOW_FAILED;

    if (!queue)
    {
        DBG_ERR(617, "Param Err\n");
        return MI_ERR_SHADOW_FAILED;
    }
    if (!stl)
    {
        DBG_ERR(618, "Param Err\n");
        return MI_ERR_SHADOW_FAILED;
    }
    if (!queue->inited)
    {
        DBG_ERR(619, "Param Err\n");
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
                    BufQueue_SetStl_Attr(stl, NULL, NULL);
                    s32Ret = MI_SUCCESS;
                }
                break;
            case E_MI_SHADOW_BUF_CONFIGED:
                if (stl->status == E_MI_SHADOW_BUF_UNCONFIG)
                {
                    if (pBufConf)
                    {
                        BufQueue_SetStl_Attr(stl, pBufConf, NULL);
                    }
                    s32Ret = MI_SUCCESS;
                }
                break;
            case E_MI_SHADOW_BUF_PREPARED:
                if (stl->status == E_MI_SHADOW_BUF_CONFIGED || stl->status == E_MI_SHADOW_BUF_POLLING)
                {
                    BufQueue_SetStl_Attr(stl, NULL, pBufInfo);
                    s32Ret = MI_SUCCESS;
                }
                break;
            case E_MI_SHADOW_BUF_USING:
                if (stl->status == E_MI_SHADOW_BUF_PREPARED)
                {
                    s32Ret = MI_SUCCESS;
                }
                break;
            case E_MI_SHADOW_BUF_DONE:
                if (stl->status == E_MI_SHADOW_BUF_PREPARED || stl->status == E_MI_SHADOW_BUF_USING)
                {
                    s32Ret = MI_SUCCESS;
                }
                break;
            case E_MI_SHADOW_BUF_RETRY:
                if (stl->status == E_MI_SHADOW_BUF_USING)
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
        BufQueue_SetStl_Status(stl, status);
        BufQueue_PutStl(queue, stl);
    }
    else
    {
        DBG_ERR(704, "status:%d stl_status:%d ret:%d\n", status, stl->status, s32Ret);
    }
    CamOsTsemUp(&queue->semLock);

    return s32Ret;
}

static MI_SHADOW_Buf_Status_e _MI_SHADOW_BufQueue_GetStatus(MI_SHADOW_Queue_t *queue, const MI_SYS_BufInfo_t *pBufInfo)
{
    MI_SHADOW_BufInfo_STL_t *stl = NULL;
    MI_SHADOW_Buf_Status_e status = E_MI_SHADOW_BUF_MIN;

    if (!queue)
    {
        DBG_ERR(716, "Param Err\n");
        return E_MI_SHADOW_BUF_MIN;
    }
    if (!queue->inited)
    {
        DBG_ERR(717, "Param Err\n");
        return E_MI_SHADOW_BUF_MIN;
    }
    if (!pBufInfo)
    {
        DBG_ERR(718, "Param Err\n");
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

static inline MI_SHADOW_BufInfo_STL_t *_MI_SHADOW_BufQueue_GetStl(MI_SHADOW_Queue_t *queue, MI_SHADOW_Buf_Status_e status,
                                                                 const MI_SYS_BufConf_t *pBufConf, const MI_SYS_BufInfo_t *pBufInfo)
{
    MI_SHADOW_BufInfo_STL_t *stl = NULL;

    if (!queue)
    {
        DBG_ERR(751, "Param Err\n");
        return NULL;
    }
    if (!queue->inited)
    {
        DBG_ERR(752, "Param Err\n");
        return NULL;
    }
    if (status == E_MI_SHADOW_BUF_MIN && !pBufConf && !pBufInfo)
    {
        DBG_ERR(753, "Param Err\n");
        return NULL;
    }

    CamOsTsemDown(&queue->semLock);
    if (status != E_MI_SHADOW_BUF_MIN)
    {
        stl = BufQueue_GetStl_By_Status(queue, status);
    }
    else if (pBufConf)
    {
        stl = BufQueue_GetStl_By_BufConf(queue, pBufConf);
    }
    else if (pBufInfo)
    {
        stl = BufQueue_GetStl_By_BufInfo(queue, pBufInfo);
    }
    CamOsTsemUp(&queue->semLock);

    return stl;
}

static int _MI_SHADOW_BufQueue_GetStl_Num(MI_SHADOW_Queue_t *queue, MI_SHADOW_Buf_Status_e status)
{
    MI_S32 count = 0;
    MI_SHADOW_BufInfo_STL_t *tstl = NULL;

    if (!queue)
    {
        DBG_ERR(780, "Param Err\n");
        return MI_ERR_SHADOW_FAILED;
    }
    if (!queue->inited)
    {
        DBG_ERR(781, "Param Err\n");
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

MI_S32 MI_SHADOW_IMPL_WaitCallBack(MI_HANDLE hShadow, MI_S32 u32TimeOutMs, MI_SYS_ChnPort_t *pstChnCurryPort, MI_SYS_ChnPort_t *pstChnPeerPort,
                                   MI_U8 *pu8argc, MI_S8 **argv, MI_SHADOW_CALLBACK_EVENT_e *peCallbackEvent)
{
    MI_S32 s32Ret = MI_ERR_SHADOW_FAILED;
    MI_SHADOW_DevInfo_t *p = NULL, *n = NULL;
    MI_SHADOW_DevInfo_t *pstDevInfo = NULL;

    if (!_stDevMgr.bInit)
    {
        DBG_ERR(807, "MI SHADOW Not Init\n");
        return MI_ERR_SHADOW_FAILED;
    }
    MI_SHADOW_DevInfo_ReadLock();
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(p, n, &_stDevMgr.listDevInfoHead, list)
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
        *peCallbackEvent = MI_SHADOW_CALLBACK_EVENT_EXIT;
        goto EXIT;
    }

    DBG_INFO(829, "_MI_SHADOW_WaitEvent:bReceiveEvent=%d\n", pstDevInfo->bReceiveEvent);
    if (CamOsConditionTimedWait(&pstDevInfo->stWaitCallback, pstDevInfo->bReceiveEvent, u32TimeOutMs) == CAM_OS_TIMEOUT)
    {
        s32Ret = MI_SHADOW_CALLBACK_EVENT_TIMEOUT;
        *peCallbackEvent = MI_SHADOW_CALLBACK_EVENT_TIMEOUT;
        goto EXIT;
    }

    DBG_INFO(837, "_MI_SHADOW_WaitEvent:bReceiveEvent=%d lastexent%d\n", pstDevInfo->bReceiveEvent, pstDevInfo->eLastCallbackEvent);

    if (pstDevInfo->eLastCallbackEvent == MI_SHADOW_CALLBACK_EVENT_EXIT)
    {
        *peCallbackEvent = MI_SHADOW_CALLBACK_EVENT_EXIT;
        s32Ret = MI_SUCCESS;
        goto EXIT;
    }

    pstDevInfo->bReceiveEvent = 0;

    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(p, n, &_stDevMgr.listDevInfoHead, list)
    {
        if (p)
        {
            if (p->hShadow == hShadow)
            {
                pstDevInfo = p;
                *peCallbackEvent = pstDevInfo->eLastCallbackEvent;
                if (pstDevInfo->eLastCallbackEvent < MI_SHADOW_CALLBACK_EVENT_BINDMAX)
                {
                    *pstChnCurryPort = pstDevInfo->stOnCbChnCurryPort;
                    *pstChnPeerPort = pstDevInfo->stOnCbChnPeerPort;
                }
                else if (pstDevInfo->eLastCallbackEvent >= MI_SHADOW_CALLBACK_EVENT_DUMPMAX
                         && pstDevInfo->eLastCallbackEvent < MI_SHADOW_CALLBACK_EVENT_CMDMAX)
                {
                    int i = 0;

                    *pu8argc = pstDevInfo->argc;
                    for (i = 0; i < pstDevInfo->argc; i++)
                    {
                        CamOsCopyToUpperLayer(argv[i], pstDevInfo->argv[i], strlen((char *)pstDevInfo->argv[i]));
                    }
                }
                s32Ret = MI_SUCCESS;
                break;
            }
        }
    }

EXIT:
    MI_SHADOW_DevInfo_ReadUnlock();

    return s32Ret;
}

MI_S32 _MI_SHADOW_IMPL_SetWakeUpDevCallback(MI_SHADOW_DevInfo_t *pstDevInfo, MI_SHADOW_CALLBACK_EVENT_e eCallbackEvent,
                                            mi_sys_BindChnPort_t *pstChnCurryPort, mi_sys_BindChnPort_t *pstChnPeerPort, MI_U8 argc,
                                            MI_U8 **argv)
{
    pstDevInfo->eLastCallbackEvent = eCallbackEvent;
    pstDevInfo->s32CallbackResult = MI_ERR_SHADOW_FAILED;
    if (pstChnCurryPort)
    {
        pstDevInfo->stOnCbChnCurryPort.eModId = pstChnCurryPort->eModId;
        pstDevInfo->stOnCbChnCurryPort.u32DevId = pstChnCurryPort->u32DevId;
        pstDevInfo->stOnCbChnCurryPort.u32ChnId = pstChnCurryPort->u32ChnId;
        pstDevInfo->stOnCbChnCurryPort.u32PortId = pstChnCurryPort->u32PortId;
    }
    if (pstChnPeerPort)
    {
        pstDevInfo->stOnCbChnPeerPort.eModId = pstChnPeerPort->eModId;
        pstDevInfo->stOnCbChnPeerPort.u32DevId = pstChnPeerPort->u32DevId;
        pstDevInfo->stOnCbChnPeerPort.u32ChnId = pstChnPeerPort->u32ChnId;
        pstDevInfo->stOnCbChnPeerPort.u32PortId = pstChnPeerPort->u32PortId;
    }
    if (argv)
    {
        pstDevInfo->argv = argv;
        pstDevInfo->argc = argc;
    }

    DBG_INFO(919, "_MI_SHADOW_WakeUp pstDevInfo->stWaitCallback:before, event:(%d)\n", eCallbackEvent);
    pstDevInfo->bReceiveEvent = 1;
    CamOsConditionWakeUpAll(&pstDevInfo->stWaitCallback);
    DBG_INFO(922, "_MI_SHADOW_WakeUp pstDevInfo->stWaitCallback:after, event:(%d)\n", eCallbackEvent);

    if (eCallbackEvent != MI_SHADOW_CALLBACK_EVENT_EXIT)
    {
        DBG_INFO(926, "_MI_SHADOW_WaitEventTimeout:bResultEvent=%d\n", pstDevInfo->bResultEvent);
        if (CamOsConditionTimedWait(&pstDevInfo->stWaitCallbackResult, pstDevInfo->bResultEvent, 100) == CAM_OS_TIMEOUT)
        {
            pstDevInfo->s32CallbackResult = MI_ERR_SHADOW_FAILED;
            DBG_INFO(933, "_MI_SHADOW_WaitEventTimeout:bResultEvent=%d, timeout!!!\n", pstDevInfo->bResultEvent);
        }
        DBG_INFO(935, "_MI_SHADOW_WaitEventTimeout:bResultEvent=%d\n", pstDevInfo->bResultEvent);
        pstDevInfo->bResultEvent = 0;
    }
    else
    {
        pstDevInfo->s32CallbackResult = MI_SUCCESS;
    }

    DBG_INFO(943, "hShadow:0x%x callback_result:%d\n", pstDevInfo->hShadow, pstDevInfo->s32CallbackResult);

    return pstDevInfo->s32CallbackResult;
}

void MI_SHADOW_IMPL_SetCallbackResult(MI_HANDLE hShadow, MI_S32 s32CallbackResult)
{
    MI_SHADOW_DevInfo_t *p = NULL, *n = NULL;
    MI_SHADOW_DevInfo_t *pstDevInfo = NULL;

    if (!_stDevMgr.bInit)
    {
        DBG_ERR(954, "MI SHADOW Not Init\n");
        return;
    }

    MI_SHADOW_DevInfo_ReadLock();
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(p, n, &_stDevMgr.listDevInfoHead, list)
    {
        if (p)
        {
            if (p->hShadow == hShadow)
            {
                pstDevInfo = p;
                DBG_INFO(966, "_MI_SHADOW_WakeUp pstDevInfo->stWaitCallbackResult:before, s32CallbackResult:%d\n", s32CallbackResult);
                pstDevInfo->bResultEvent = 1;
                pstDevInfo->s32CallbackResult = s32CallbackResult;
                CamOsConditionWakeUpAll(&pstDevInfo->stWaitCallbackResult);
                DBG_INFO(971, "_MI_SHADOW_WakeUp pstDevInfo->stWaitCallbackResult:after, s32CallbackResult:%d\n", s32CallbackResult);
                break;
            }
        }
    }
    MI_SHADOW_DevInfo_ReadUnlock();
}

static inline MI_SHADOW_DevInfo_t *_MI_SHADOW_GetDevInfo(MI_HANDLE hShadow)
{
    MI_SHADOW_DevInfo_t *p = NULL, *n = NULL;
    MI_SHADOW_DevInfo_t *pstDevInfo = NULL;

    if (!_stDevMgr.bInit)
    {
        DBG_ERR(986, "MI SHADOW Not Init\n");
        return NULL;
    }

    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(p, n, &_stDevMgr.listDevInfoHead, list)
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
    MI_SHADOW_DevInfo_t *pstDevInfo = NULL;
    MI_SHADOW_ChnRes_t *pstChnRes = NULL;

    MI_SHADOW_DevInfo_ReadLock();
    pstDevInfo = _MI_SHADOW_GetDevInfo(hShadow);
    if (!pstDevInfo)
    {
        if (bEnable)
        {
            DBG_ERR(1018, "Cannot find DevInfo\n");
            s32Ret = MI_ERR_SHADOW_FAILED;
        }
        else
        {
            s32Ret = MI_SUCCESS;
        }
        goto EXIT;
    }

    if (u32ChnId >= pstDevInfo->u32DevChnNum
        || (!bChn && u32PortId >= (bInputPort ? pstDevInfo->u32DevInputPortNum : pstDevInfo->u32DevOutputPortNum)))
    {
        s32Ret = MI_ERR_SHADOW_ILLEGAL_PARAM;
        goto EXIT;
    }

    DBG_INFO(1028, "ChnID %d ,PortId %d ChnDis%d ,Enable%d\n", u32ChnId, u32PortId, bChn, bEnable);

    pstChnRes = pstDevInfo->pstChnRes;
    if (bChn)
    {
        if (bEnable)
        {
            s32Ret = mi_sys_EnableChannel((MI_SYS_DRV_HANDLE)hShadow, u32ChnId);
        }
        else
        {
            if (_MI_SHADOW_BufQueue_Reset(hShadow, &pstChnRes[u32ChnId].InputBufQ) != 0
                || _MI_SHADOW_BufQueue_Reset(hShadow, &pstChnRes[u32ChnId].OutputBufQ) != 0)
            {
                DBG_INFO(1044, "Has Buf No Dequeue, Chn[%d] InOutPort[%d]\n", u32ChnId, u32PortId);
                goto BUSY;
            }
            MI_COMMON_Print(KERN_INFO "Has Dequeued all Buf, Chn[%d] InOutPort[%d]\n", u32ChnId, u32PortId);
            s32Ret = mi_sys_DisableChannel((MI_SYS_DRV_HANDLE)hShadow, u32ChnId);
        }
        pstChnRes[u32ChnId].bChnEnable = bEnable;
    }
    else if (bInputPort)
    {
        if (bEnable)
        {
            s32Ret = mi_sys_EnableInputPort((MI_SYS_DRV_HANDLE)hShadow, u32ChnId, 0, u32PortId);
        }
        else
        {
            if (_MI_SHADOW_BufQueue_Reset(hShadow, &pstChnRes[u32ChnId].InputBufQ) != 0)
            {
                DBG_INFO(1068, "Has Buf No Dequeue, Chn[%d] InPort[%d]\n", u32ChnId, u32PortId);
                goto BUSY;
            }
            MI_COMMON_Print(KERN_INFO "Has Dequeued all Buf, Chn[%d] InPort[%d]\n", u32ChnId, u32PortId);
            s32Ret = mi_sys_DisableInputPort((MI_SYS_DRV_HANDLE)hShadow, u32ChnId, 0, u32PortId);
        }
    }
    else
    {
        if (bEnable)
        {
            s32Ret = mi_sys_EnableOutputPort((MI_SYS_DRV_HANDLE)hShadow, u32ChnId, 0, u32PortId);
        }
        else
        {
            if (_MI_SHADOW_BufQueue_Reset(hShadow, &pstChnRes[u32ChnId].OutputBufQ) != 0)
            {
                DBG_INFO(1088, "Has Buf No Dequeue, Chn[%d] OutPort[%d]\n", u32ChnId, u32PortId);
                goto BUSY;
            }
            MI_COMMON_Print(KERN_INFO "Has Dequeued all Buf, Chn[%d] OutPort[%d]\n", u32ChnId, u32PortId);
            s32Ret = mi_sys_DisableOutputPort((MI_SYS_DRV_HANDLE)hShadow, u32ChnId, 0, u32PortId);
        }
    }
    goto EXIT;

BUSY:
    mi_sys_NotifyWakeupISREvent((MI_SYS_DRV_HANDLE)hShadow, 0);
    s32Ret = MI_ERR_SHADOW_BUSY;
EXIT:
    MI_SHADOW_DevInfo_ReadUnlock();

    return s32Ret;
}

static MI_S32 _MI_SHADOW_IMPL_OnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort,
                                              mi_sys_BindChnPort_t *pstChnPeerOutputPort, mi_sys_BindSetting_t *pstBindSetting, void *pUsrData)
{
    MI_SHADOW_DevInfo_t *pstDevInfo = (MI_SHADOW_DevInfo_t *)pUsrData;

    DBG_INFO(1109, "pstDevInfo:%p\n", pstDevInfo);

    return _MI_SHADOW_IMPL_SetWakeUpDevCallback(pstDevInfo, MI_SHADOW_CALLBACK_EVENT_ONBINDINPUTPORT, pstChnCurInputPort, pstChnPeerOutputPort, 0,
                                                NULL);
}

static MI_S32 _MI_SHADOW_IMPL_OnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort,
                                               mi_sys_BindChnPort_t *pstChnPeerInputPort, mi_sys_BindSetting_t *pstBindSetting, void *pUsrData)
{
    MI_SHADOW_DevInfo_t *pstDevInfo = (MI_SHADOW_DevInfo_t *)pUsrData;

    DBG_INFO(1123, "pstDevInfo:%p\n", pstDevInfo);

    return _MI_SHADOW_IMPL_SetWakeUpDevCallback(pstDevInfo, MI_SHADOW_CALLBACK_EVENT_ONBINDOUTPUTPORT, pstChnCurOutputPort, pstChnPeerInputPort, 0,
                                                NULL);
}

static MI_S32 _MI_SHADOW_IMPL_OnUnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort,
                                                mi_sys_BindChnPort_t *pstChnPeerOutputPort, void *pUsrData)
{
    MI_SHADOW_DevInfo_t *pstDevInfo = (MI_SHADOW_DevInfo_t *)pUsrData;

    DBG_INFO(1136, "pstDevInfo:%p\n", pstDevInfo);

    return _MI_SHADOW_IMPL_SetWakeUpDevCallback(pstDevInfo, MI_SHADOW_CALLBACK_EVENT_ONUNBINDINPUTPORT, pstChnCurInputPort, pstChnPeerOutputPort,
                                                0, NULL);
}

static MI_S32 _MI_SHADOW_IMPL_OnUnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort,
                                                 mi_sys_BindChnPort_t *pstChnPeerInputPort, void *pUsrData)
{
    MI_SHADOW_DevInfo_t *pstDevInfo = (MI_SHADOW_DevInfo_t *)pUsrData;

    DBG_INFO(1149, "pstDevInfo:%p\n", pstDevInfo);

    return _MI_SHADOW_IMPL_SetWakeUpDevCallback(pstDevInfo, MI_SHADOW_CALLBACK_EVENT_ONUNBINDOUTPUTPORT, pstChnCurOutputPort, pstChnPeerInputPort,
                                                0, NULL);
}

static inline MI_SYS_BufInfo_t *_MI_SHADOW_GetSysBufInfo(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_SYS_BUF_HANDLE hBufHandle, MI_BOOL bFlushCache)
{
    MI_SYS_BufInfo_t *pstBufInfo = NULL;
    void *phMapToUserBuf = NULL;

    CamOsTsemDown(&_stDevMgr.idr_mutex);
    phMapToUserBuf = CamOsIdrFind(&_stDevMgr.buf_info_idr, hBufHandle);
    if (!phMapToUserBuf)
    {
        CamOsTsemUp(&_stDevMgr.idr_mutex);
        DBG_INFO(1169, "Can't Found, hBufHandle:0x%x\n", hBufHandle);
        return NULL;
    }
    CamOsIdrRemove(&_stDevMgr.buf_info_idr, hBufHandle);
    CamOsTsemUp(&_stDevMgr.idr_mutex);

    if (mi_sys_UnmapBufToMultiUserVirAddr(miSysDrvHandle, phMapToUserBuf, &pstBufInfo, bFlushCache) != MI_SUCCESS)
    {
        DBG_ERR(1184, "Can't Find Unmap Buf To User\n");
    }

    return pstBufInfo;
}

MI_S32 _MI_SHADOW_IMPL_GetPortBuf(MI_HANDLE hShadow, MI_U32 u32ChnId, MI_U32 u32PortId, MI_SYS_BufConf_t *pstBufConfig, MI_SYS_BufInfo_t *pstBufInfo,
                                  MI_BOOL *pbBlockedByRateCtrl, MI_SYS_BUF_HANDLE *phBufHandle)
{
    MI_S32 s32Ret = MI_ERR_SHADOW_FAILED;
    MI_SYS_BufInfo_t *pstSysBufInfo = NULL;
    MI_SYS_BufInfo_t *pstUnmapBufInfo = NULL;
    MI_BOOL bGetOutputPortBuf = FALSE;
    MI_SHADOW_DevInfo_t *pstDevInfo = NULL;
    MI_SHADOW_ChnRes_t *pstChnRes = NULL;
    MI_SHADOW_Queue_t *pstShaDowQueue = NULL;
    void *phMapToUserBuf = NULL;
    MI_SHADOW_BufInfo_STL_t *Stl = NULL;

    MI_SHADOW_DevInfo_ReadLock();
    pstDevInfo = _MI_SHADOW_GetDevInfo(hShadow);
    if (!pstDevInfo)
    {
        DBG_ERR(1216, "Cannot find DevInfo\n");
        goto EXIT_UNLOCKED;
    }

    DBG_INFO(1221, "ChnId%u\n", u32ChnId);

    if (u32ChnId >= pstDevInfo->u32DevChnNum)
    {
        s32Ret = MI_ERR_SHADOW_ILLEGAL_PARAM;
        goto EXIT_UNLOCKED;
    }

    pstChnRes = &pstDevInfo->pstChnRes[u32ChnId];
    if (!phBufHandle || !pstBufInfo)
    {
        DBG_ERR(1227, "phBufHandle:%p, pstBufInfo:%p\n", phBufHandle, pstBufInfo);
        goto EXIT_UNLOCKED;
    }

    if (!pstChnRes->bChnEnable)
    {
        DBG_ERR(1234, "Chn[%d] is no enable\n", u32ChnId);
        goto EXIT_UNLOCKED;
    }

    bGetOutputPortBuf = pstBufConfig ? TRUE : FALSE;

    DBG_INFO(1244, "Chn[%d] bGetOutputPortBuf%d\n", u32ChnId, bGetOutputPortBuf);
    if (bGetOutputPortBuf)
    {
        pstShaDowQueue = &pstChnRes->OutputBufQ;
    }
    else
    {
        pstShaDowQueue = &pstChnRes->InputBufQ;
    }

    CamOsMutexLock(&g_miShadowChangeStatusMute);

    if (_MI_SHADOW_BufQueue_GetStl_Num(pstShaDowQueue, E_MI_SHADOW_BUF_CONFIGED) > 0
        || _MI_SHADOW_BufQueue_GetStl_Num(pstShaDowQueue, E_MI_SHADOW_BUF_POLLING) > 0)
    {
    }
    else if (_MI_SHADOW_BufQueue_GetStl_Num(pstShaDowQueue, E_MI_SHADOW_BUF_PREPARED) > 0)
    {
        Stl = _MI_SHADOW_BufQueue_GetStl(pstShaDowQueue, E_MI_SHADOW_BUF_PREPARED, NULL, NULL);
        if (!Stl)
        {
            DBG_ERR(1263, "Cannot Get Prepared Buf\n");
        }
        else
        {
            pstSysBufInfo = Stl->pCurrBufInfo;
        }
    }
    else if (_MI_SHADOW_BufQueue_GetStl_Num(pstShaDowQueue, E_MI_SHADOW_BUF_UNCONFIG) > 0)
    {
        Stl = _MI_SHADOW_BufQueue_GetStl(pstShaDowQueue, E_MI_SHADOW_BUF_UNCONFIG, NULL, NULL);
        if (Stl)
        {
            DBG_INFO(1276, "Get a Unconfig Stl\n");
            if (_MI_SHADOW_BufQueue_SetStl(pstShaDowQueue, Stl, E_MI_SHADOW_BUF_CONFIGED, pstBufConfig, NULL) != MI_SUCCESS)
            {
                DBG_ERR(1279, "Failed to queue Out Configed Buf\n");
            }
        }
    }

    if (!pstSysBufInfo)
    {
        mi_sys_NotifyWakeupISREvent((MI_SYS_DRV_HANDLE)hShadow, 0);
        s32Ret = MI_ERR_SHADOW_CHN_NO_CONTENT;
        goto EXIT;
    }

    s32Ret = mi_sys_MmapBufToMultiUserVirAddr((MI_SYS_DRV_HANDLE)hShadow, pstSysBufInfo, &phMapToUserBuf, TRUE, TRUE);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(1295, "Failed to Mmap Buf, Chn[%u], phy[0x%llx] size[%u]\n", u32ChnId, pstSysBufInfo->stRawData.phyAddr,
                pstSysBufInfo->stRawData.u32BufSize);
        goto DONE_STL;
    }

    DBG_INFO(1300, "phMapToUserBuf:%p\n", phMapToUserBuf);
    CamOsTsemDown(&_stDevMgr.idr_mutex);
    if (bGetOutputPortBuf)
    {
        *phBufHandle = CamOsIdrAlloc(&_stDevMgr.buf_info_idr, phMapToUserBuf, 0x4000, 0x7fff);
    }
    else
    {
        *phBufHandle = CamOsIdrAlloc(&_stDevMgr.buf_info_idr, phMapToUserBuf, 0x40, 0x3fff);
    }

    if (*phBufHandle < 0)
    {
        CamOsTsemUp(&_stDevMgr.idr_mutex);
        mi_sys_UnmapBufToMultiUserVirAddr((MI_SYS_DRV_HANDLE)hShadow, phMapToUserBuf, &pstUnmapBufInfo, TRUE);
        MI_SYS_BUG_ON(1317, pstUnmapBufInfo != pstSysBufInfo);
        DBG_ERR(1318, "idr alloc failed, Chn%u\n", u32ChnId);
        goto DONE_STL;
    }
    Stl->hCurrBufHandle = *phBufHandle;
    CamOsTsemUp(&_stDevMgr.idr_mutex);

    memcpy(pstBufInfo, pstSysBufInfo, sizeof(MI_SYS_BufInfo_t));
    DBG_INFO(1326, "0x%x, %p\n", *phBufHandle, pstBufInfo);
    DBG_INFO(1328, "Stl Status: %d\n", Stl->status);
    if (_MI_SHADOW_BufQueue_SetStl(pstShaDowQueue, Stl, E_MI_SHADOW_BUF_USING, NULL, NULL) != MI_SUCCESS)
    {
        DBG_ERR(1331, "Faild to Set Buf status to Using\n");
    }
    s32Ret = MI_SUCCESS;
    goto EXIT;

DONE_STL:
    memset(pstBufInfo, 0, sizeof(MI_SYS_BufInfo_t));
    *phBufHandle = 0;
    if (_MI_SHADOW_BufQueue_SetStl(pstShaDowQueue, Stl, E_MI_SHADOW_BUF_DONE, NULL, NULL) != MI_SUCCESS)
    {
        DBG_ERR(1341, "Faild to Set Buf status to Done\n");
    }
    s32Ret = MI_ERR_SHADOW_FAILED;
    DBG_ERR(1343, "Done This Stl For Unexpected Err, ret: %d\n", s32Ret);

EXIT:
    CamOsMutexUnlock(&g_miShadowChangeStatusMute);
EXIT_UNLOCKED:
    MI_SHADOW_DevInfo_ReadUnlock();
    if (s32Ret != MI_SUCCESS && s32Ret != MI_ERR_SHADOW_CHN_NO_CONTENT)
    {
        DBG_ERR(1350, "Ret[0x0%x]\n", s32Ret);
    }

    return s32Ret;
}

static inline char *parase_ShadowBufStatus(MI_SHADOW_Buf_Status_e status)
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
    MI_SHADOW_DevInfo_t *p = NULL, *n = NULL;
    MI_SHADOW_DevInfo_t *pstDevInfo = NULL;

    MI_SYS_BUG_ON(1387, !pDumpBuf);

    MI_SHADOW_DevInfo_ReadLock();
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(p, n, &_stDevMgr.listDevInfoHead, list)
    {
        if (p)
        {
            if (p->hShadow == hShadow)
            {
                pstDevInfo = p;
                MI_SYS_BUG_ON(1396, !pstDevInfo->pDumpBuf);
                CamOsCopyFromUpperLayer(pstDevInfo->pDumpBuf, pDumpBuf, MI_SHADOW_DUMP_BUFFER_SIZE);
            }
        }
    }
    MI_SHADOW_DevInfo_ReadUnlock();

    return MI_SUCCESS;
}

inline MI_S32 _MI_SHADOW_OnDumpDevAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_SHADOW_DevInfo_t *pstDevInfo = (MI_SHADOW_DevInfo_t *)pUsrData;

    DBG_INFO(1409, "pstDevInfo:%p\n", pstDevInfo);
    _MI_SHADOW_IMPL_SetWakeUpDevCallback(pstDevInfo, MI_SHADOW_CALLBACK_EVENT_ONDumpDEVATTR, NULL, NULL, 0, NULL);
    MI_SYS_BUG_ON(1414, !pstDevInfo->pDumpBuf);
    handle.OnPrintOut(handle, (char *)pstDevInfo->pDumpBuf);

    return MI_SUCCESS;
}

MI_S32 _MI_SHADOW_OnDumpChannelAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_SHADOW_DevInfo_t *pstDevInfo = (MI_SHADOW_DevInfo_t *)pUsrData;

    DBG_INFO(1422, "pstDevInfo:%p\n", pstDevInfo);
    _MI_SHADOW_IMPL_SetWakeUpDevCallback(pstDevInfo, MI_SHADOW_CALLBACK_EVENT_ONDumpCHANNELATTR, NULL, NULL, 0, NULL);

    return MI_SUCCESS;
}

MI_S32 _MI_SHADOW_OnDumpInputPortAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_SHADOW_DevInfo_t *pstDevInfo = (MI_SHADOW_DevInfo_t *)pUsrData;

    DBG_INFO(1434, "pstDevInfo:%p\n", pstDevInfo);
    _MI_SHADOW_IMPL_SetWakeUpDevCallback(pstDevInfo, MI_SHADOW_CALLBACK_EVENT_ONDumpINPUTPORTATTR, NULL, NULL, 0, NULL);

    return MI_SUCCESS;
}

MI_S32 _MI_SHADOW_OnDumpOutPortAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_SHADOW_DevInfo_t *pstDevInfo = (MI_SHADOW_DevInfo_t *)pUsrData;

    DBG_INFO(1446, "pstDevInfo:%p\n", pstDevInfo);
    _MI_SHADOW_IMPL_SetWakeUpDevCallback(pstDevInfo, MI_SHADOW_CALLBACK_EVENT_ONDumpOUTPUTPORTATTR, NULL, NULL, 0, NULL);

    return MI_SUCCESS;
}

inline MI_S32 _MI_SHADOW_StrReadLine(MI_U8 *str, MI_U8 *subStr, MI_S32 subStrLen)
{
    MI_S32 rLen = 0;
    MI_S32 ret = 0;
    MI_S32 strLen = 0;

    MI_SYS_BUG_ON(1462, !str);
    MI_SYS_BUG_ON(1463, !subStr);
    strLen = strlen((char *)str);
    if (strLen > 0)
    {
        do
        {
            ret = rLen + 1;
            if (str[rLen] == 0xff || str[rLen] == '\n')
            {
                break;
            }
        } while (rLen++ < strLen);

        if (ret > subStrLen - 1)
        {
            ret = subStrLen - 1;
        }
        memcpy(subStr, str, ret);
        subStr[ret] = '\0';
    }

    return ret;
}

MI_S32 _MI_SHADOW_OnHelp(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_U8 *str = NULL;
    MI_U32 rLen = 0;
    MI_U32 total = 0;
    MI_SHADOW_DevInfo_t *pstDevInfo = (MI_SHADOW_DevInfo_t *)pUsrData;
    MI_U8 subStr[256];

    memset(subStr, 0, sizeof(subStr));
    DBG_INFO(1494, "pstDevInfo:%p\n", pstDevInfo);

    _MI_SHADOW_IMPL_SetWakeUpDevCallback(pstDevInfo, MI_SHADOW_CALLBACK_EVENT_ONHELP, NULL, NULL, 0, NULL);
    MI_SYS_BUG_ON(1497, !pstDevInfo->pDumpBuf);
    str = pstDevInfo->pDumpBuf;

    while ((rLen = _MI_SHADOW_StrReadLine(str, subStr, sizeof(subStr))) != 0)
    {
        CamOsPrintString((char *)subStr);
        str += rLen;
        total += rLen;
    }

    return MI_SUCCESS;
}

static inline int _MI_SHADOW_IMPL_ShowBufStl(MI_SHADOW_DevInfo_t *pstDevInfo)
{
    MI_U32 u32DevChnNum = 0;
    MI_U32 i = 0;
    MI_U32 j = 0;
    MI_SHADOW_ChnRes_t *pstChnRes = NULL;
    MI_SHADOW_Queue_t *q = NULL;

    MI_SYS_BUG_ON(1517, !pstDevInfo);
    u32DevChnNum = pstDevInfo->u32DevChnNum;

    CamOsPrintf("--------------------- %s %d dump stl -----------------------\n", __FUNCTION__, 1520);
    for (i = 0; i < u32DevChnNum; i++)
    {
        pstChnRes = &pstDevInfo->pstChnRes[i];
        if (!pstChnRes->bChnEnable)
        {
            continue;
        }
        CamOsPrintf("\nChannel[%d] Queue List >>>>\n", i);

        q = &pstChnRes->InputBufQ;
        MI_SYS_BUG_ON(1528, !q);
        CamOsTsemDown(&q->semLock);
        CamOsPrintf(" %6s %5s %5s %8s %8s %6s\n", "Queue", "ChnId", "index", "status", "bufinfo", "inlist");
        for (j = 0; j < q->total_buf_cout; j++)
        {
            CamOsPrintf(" %6s %5d %5d %8s %8p %6s\n", "Input", i, j, parase_ShadowBufStatus(q->stl_list[j].status), q->stl_list[j].pCurrBufInfo,
                        CAM_OS_LIST_EMPTY(&q->stl_list[j].list) ? "no" : "yes");
        }
        CamOsTsemUp(&q->semLock);

        q = &pstChnRes->OutputBufQ;
        MI_SYS_BUG_ON(1538, !q);
        CamOsTsemDown(&q->semLock);
        for (j = 0; j < q->total_buf_cout; j++)
        {
            CamOsPrintf(" %6s %5d %5d %8s %8p %6s\n", "Output", i, j, parase_ShadowBufStatus(q->stl_list[j].status), q->stl_list[j].pCurrBufInfo,
                        CAM_OS_LIST_EMPTY(&q->stl_list[j].list) ? "no" : "yes");
        }
        CamOsTsemUp(&q->semLock);
    }
    CamOsPrintf("--------------------- %s %d dump end -----------------------\n", __FUNCTION__, 1547);

    return 0;
}

MI_S32 _MI_SHADOW_SetTraceLevel(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_SHADOW_DevInfo_t *pstDevInfo = (MI_SHADOW_DevInfo_t *)pUsrData;
    MI_S32 trace = 0;
    MI_S32 mode = 0;

    CamOsPrintf(" _MI_SHADOW_SetTraceLevel pstDevInfo:[0x%p]\n", pstDevInfo);
    if (argc > 1)
    {
        trace = CamOsStrtol((const char *)argv[1], NULL, 10);
        if (trace >= E_MI_SHADOW_TRACE_DISABLE && trace < E_MI_SHADOW_TRACE_MAX)
        {
            pstDevInfo->trace_level = trace;
        }
        if (argc > 2)
        {
            mode = CamOsStrtol((const char *)argv[2], NULL, 10);
            if (mode >= 0 && mode < 2)
            {
                pstDevInfo->trace_mode = mode;
            }
        }
    }

    if (pstDevInfo->trace_level == E_MI_SHADOW_TRACE_SHOW_STL)
    {
        _MI_SHADOW_IMPL_ShowBufStl(pstDevInfo);
    }

    CamOsPrintf("_MI_SHADOW_SetTraceLevel Dev[%d] level[%d] mode[%d]\n", pstDevInfo->u32DevId, pstDevInfo->trace_level, pstDevInfo->trace_mode);

    return MI_SUCCESS;
}

MI_S32 _MI_SHADOW_CmdDebugLevel(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_SHADOW_DevInfo_t *pstDevInfo = (MI_SHADOW_DevInfo_t *)pUsrData;

    DBG_INFO(1594, "pstDevInfo:%p\n", pstDevInfo);

    return _MI_SHADOW_IMPL_SetWakeUpDevCallback(pstDevInfo, MI_SHADOW_CALLBACK_EVENT_CMDDEBUGLEVEL, NULL, NULL, argc, argv);
}

MI_S32 _MI_SHADOW_CmdCheckPoint(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_SHADOW_DevInfo_t *pstDevInfo = (MI_SHADOW_DevInfo_t *)pUsrData;

    DBG_INFO(1606, "pstDevInfo:%p\n", pstDevInfo);

    return _MI_SHADOW_IMPL_SetWakeUpDevCallback(pstDevInfo, MI_SHADOW_CALLBACK_EVENT_CMDCHECKPOINT, NULL, NULL, argc, argv);
}

MI_S32 _MI_SHADOW_CmdSelfChecking(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_SHADOW_DevInfo_t *pstDevInfo = (MI_SHADOW_DevInfo_t *)pUsrData;

    DBG_INFO(1619, "pstDevInfo:%p\n", pstDevInfo);

    return _MI_SHADOW_IMPL_SetWakeUpDevCallback(pstDevInfo, MI_SHADOW_CALLBACK_EVENT_CMDSELFCHECKING, NULL, NULL, argc, argv);
}

MI_S32 _MI_SHADOW_CmdWorkModeEnable(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_SHADOW_DevInfo_t *pstDevInfo = (MI_SHADOW_DevInfo_t *)pUsrData;

    DBG_INFO(1632, "pstDevInfo:%p\n", pstDevInfo);

    return _MI_SHADOW_IMPL_SetWakeUpDevCallback(pstDevInfo, MI_SHADOW_CALLBACK_EVENT_CMDWORKMODEENABLE, NULL, NULL, argc, argv);
}

MI_S32 _MI_SHADOW_CmdChnEnable(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_SHADOW_DevInfo_t *pstDevInfo = (MI_SHADOW_DevInfo_t *)pUsrData;

    DBG_INFO(1644, "pstDevInfo:%p\n", pstDevInfo);

    return _MI_SHADOW_IMPL_SetWakeUpDevCallback(pstDevInfo, MI_SHADOW_CALLBACK_EVENT_CMDCHNENABLE, NULL, NULL, argc, argv);
}

MI_S32 _MI_SHADOW_CmdDumpAllEnable(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_SHADOW_DevInfo_t *pstDevInfo = (MI_SHADOW_DevInfo_t *)pUsrData;

    DBG_INFO(1657, "pstDevInfo:%p\n", pstDevInfo);

    return _MI_SHADOW_IMPL_SetWakeUpDevCallback(pstDevInfo, MI_SHADOW_CALLBACK_EVENT_CMDDUMPALLENABLE, NULL, NULL, argc, argv);
}

MI_S32 _MI_SHADOW_CmdDumpImage(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_SHADOW_DevInfo_t *pstDevInfo = (MI_SHADOW_DevInfo_t *)pUsrData;

    DBG_INFO(1669, "pstDevInfo:%p\n", pstDevInfo);

    return _MI_SHADOW_IMPL_SetWakeUpDevCallback(pstDevInfo, MI_SHADOW_CALLBACK_EVENT_CMDDUMPIMAGE, NULL, NULL, argc, argv);
}

void MI_SHADOW_IMPL_Init(void)
{
    DBG_API_ENTER(1682, "\n");

    if (_stDevMgr.bInit)
    {
        DBG_ERR(1685, "MI SHADOW is Already Initted\n");
        return;
    }

    memset(&_stDevMgr, 0, sizeof(_stDevMgr));
    CAM_OS_INIT_LIST_HEAD(&_stDevMgr.listDevInfoHead);
    CamOsIdrInit(&_stDevMgr.buf_info_idr);
    CamOsTsemInit(&_stDevMgr.idr_mutex, 1);
    CamOsRwsemInit(&_stDevMgr.rw_sem);
    CamOsMutexInit(&g_miShadowChangeStatusMute);
    _stDevMgr.bInit = TRUE;
}

static inline int _MI_SHADOW_IMPL_UnRegisterDev(MI_SHADOW_DevInfo_t *pstDevInfo);

void MI_SHADOW_IMPL_DeInit(void)
{
    MI_SHADOW_DevInfo_t *p = NULL, *n = NULL;
    MI_SHADOW_DevInfo_t *pstDevInfo = NULL;

    if (!_stDevMgr.bInit)
    {
        DBG_ERR(1705, "MI SHADOW Not Init\n");
        return;
    }

    CamOsPrintf("%s %d\n", __FUNCTION__, 1708);
    DBG_API_ENTER(1709, "\n");
    MI_SHADOW_DevInfo_WriteLock();
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(p, n, &_stDevMgr.listDevInfoHead, list)
    {
        pstDevInfo = p;
        CAM_OS_LIST_DEL(&pstDevInfo->list);
        MI_SHADOW_DevInfo_WriteUnlock();
        if (pstDevInfo)
        {
            _MI_SHADOW_IMPL_UnRegisterDev(pstDevInfo);
        }
        MI_SHADOW_DevInfo_WriteLock();
    }
    MI_SHADOW_DevInfo_WriteUnlock();

    CamOsTsemDeinit(&_stDevMgr.idr_mutex);
    CamOsIdrDestroy(&_stDevMgr.buf_info_idr);
    CamOsRwsemDeinit(&_stDevMgr.rw_sem);
    CamOsMutexDestroy(&g_miShadowChangeStatusMute);
    _stDevMgr.bInit = FALSE;
}

static inline MI_BOOL _MI_SHADOW_IMPL_CheckDevExist(MI_SHADOW_DevInfo_t *pd);

static mi_sys_TaskPrepareRes_e _MI_SHADOW_OnPreProcessInputTask(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                                                mi_sys_ChnTaskOutBufConfig_t *pstBufConfig, void *pUsrData)
{
    MI_SHADOW_DevInfo_t *pstDevInfo = (MI_SHADOW_DevInfo_t *)pUsrData;
    MI_U32 u32ChnId = 0;
    MI_S32 s32Ret = E_MI_SYS_TASK_PREPARE_DROP;
    MI_SHADOW_ChnRes_t *pstChnRes = NULL;
    MI_SHADOW_Queue_t *InputBufQ = NULL;

    MI_SYS_BUG_ON(1753, !pstInputTask);
    MI_SYS_BUG_ON(1754, !pstBufConfig);
    MI_SYS_BUG_ON(1755, !pUsrData);

    MI_SHADOW_DevInfo_ReadLock();
    if (!_MI_SHADOW_IMPL_CheckDevExist(pstDevInfo))
    {
        s32Ret = E_MI_SYS_TASK_PREPARE_DROP;
        goto EXIT;
    }

    u32ChnId = pstInputTask->u32ChnId;
    pstChnRes = &pstDevInfo->pstChnRes[u32ChnId];
    MI_SYS_BUG_ON(1767, !pstDevInfo->pstChnRes);
    MI_SYS_BUG_ON(1768, !pstChnRes);

    DBG_INFO(1770, "u32ChnId:%u bChnEnable:%u\n", u32ChnId, pstChnRes->bChnEnable);
    if (!pstChnRes->bChnEnable)
    {
        s32Ret = E_MI_SYS_TASK_PREPARE_DROP;
        goto EXIT;
    }

    InputBufQ = &pstChnRes->InputBufQ;
    if (_MI_SHADOW_BufQueue_GetStl_Num(InputBufQ, E_MI_SHADOW_BUF_CONFIGED) > 0)
    {
        pstBufConfig->bNeedAllocOutputBuf[0] = FALSE;
        s32Ret = E_MI_SYS_TASK_PREPARE_SUCCESS;
    }
    else
    {
        s32Ret = E_MI_SYS_TASK_PREPARE_BUSY;
    }

EXIT:
    MI_SHADOW_DevInfo_ReadUnlock();
    DBG_INFO(1791, "ret[0x%x]\n", s32Ret);

    return s32Ret;
}

static mi_sys_TaskStatus_e _MI_SHADOW_EnqueueInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                                       mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    MI_SHADOW_DevInfo_t *pstDevInfo = (MI_SHADOW_DevInfo_t *)pUsrData;
    MI_U32 u32ChnId = 0;
    MI_S32 s32Ret = E_MI_SYS_TASK_DROP;
    MI_SHADOW_ChnRes_t *pstChnRes = NULL;
    MI_SHADOW_Queue_t *InputBufQ = NULL;
    MI_SHADOW_BufInfo_STL_t *pStl = NULL;

    MI_SYS_BUG_ON(1812, !pstInputTask);
    MI_SYS_BUG_ON(1813, !pUsrData);

    MI_SHADOW_DevInfo_ReadLock();
    if (!_MI_SHADOW_IMPL_CheckDevExist(pstDevInfo))
    {
        s32Ret = E_MI_SYS_TASK_DROP;
        goto EXIT_UNLOCKED;
    }

    u32ChnId = pstInputTask->u32ChnId;
    pstChnRes = &pstDevInfo->pstChnRes[u32ChnId];

    DBG_INFO(1827, "u32ChnId:%u bChnEnable:%u\n", u32ChnId, pstChnRes->bChnEnable);
    if (!pstChnRes->bChnEnable)
    {
        s32Ret = E_MI_SYS_TASK_DROP;
        goto EXIT_UNLOCKED;
    }

    if (!pstInputTask->pastInputPortBufInfo[0])
    {
        DBG_ERR(1837, "Chn[%u] Invalid Input buffer, skip input frame\n", u32ChnId);
        s32Ret = E_MI_SYS_TASK_DROP;
        goto EXIT_UNLOCKED;
    }

    InputBufQ = &pstChnRes->InputBufQ;
    CamOsMutexLock(&g_miShadowChangeStatusMute);
    pStl = _MI_SHADOW_BufQueue_GetStl(InputBufQ, E_MI_SHADOW_BUF_CONFIGED, NULL, NULL);
    if (pStl)
    {
        if (_MI_SHADOW_BufQueue_SetStl(InputBufQ, pStl, E_MI_SHADOW_BUF_PREPARED, NULL, pstInputTask->pastInputPortBufInfo[0]) != MI_SUCCESS)
        {
            DBG_WRN(1849, "Failed to queue prepared\n");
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
EXIT_UNLOCKED:
    MI_SHADOW_DevInfo_ReadUnlock();
    DBG_INFO(1863, "ret[0x%x]\n", s32Ret);

    return s32Ret;
}

static MI_S32 _MI_SHADOW_BarrierInputTask(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                          mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    return MI_SUCCESS;
}

static mi_sys_TaskStatus_e _MI_SHADOW_CheckInputTaskStatus(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                                           MI_U32 u32MillsecAfterTaskEnqueued, void *pUsrData)
{
    MI_SHADOW_DevInfo_t *pstDevInfo = (MI_SHADOW_DevInfo_t *)pUsrData;
    MI_U32 u32ChnId = 0;
    MI_S32 s32Ret = E_MI_SYS_TASK_DROP;
    MI_SHADOW_ChnRes_t *pstChnRes = NULL;
    MI_SHADOW_Queue_t *InputBufQ = NULL;
    MI_SHADOW_Buf_Status_e status = E_MI_SHADOW_BUF_MAX;

    MI_SYS_BUG_ON(1895, !pstInputTask);
    MI_SYS_BUG_ON(1896, !pUsrData);

    MI_SHADOW_DevInfo_ReadLock();
    if (!_MI_SHADOW_IMPL_CheckDevExist(pstDevInfo))
    {
        s32Ret = E_MI_SYS_TASK_DROP;
        goto EXIT;
    }

    u32ChnId = pstInputTask->u32ChnId;
    pstChnRes = &pstDevInfo->pstChnRes[u32ChnId];
    MI_SYS_BUG_ON(1908, !pstInputTask->pastInputPortBufInfo[0]);
    DBG_INFO(1909, "u32ChnId:%u bChnEnable:%u BufInfo0x%p\n", u32ChnId, pstChnRes->bChnEnable, pstInputTask->pastInputPortBufInfo[0]);

    InputBufQ = &pstChnRes->InputBufQ;
    status = _MI_SHADOW_BufQueue_GetStatus(InputBufQ, pstInputTask->pastInputPortBufInfo[0]);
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
    MI_SHADOW_DevInfo_ReadUnlock();
    DBG_INFO(1933, "ret[0x%x], stl_status[%d]\n", s32Ret, status);

    return s32Ret;
}

static mi_sys_TaskStatus_e _MI_SHADOW_DequeueInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, void *pUsrData)
{
    MI_SHADOW_DevInfo_t *pstDevInfo = (MI_SHADOW_DevInfo_t *)pUsrData;
    MI_S32 s32Ret = E_MI_SYS_TASK_DROP;
    MI_U32 u32ChnId = 0;
    MI_SHADOW_ChnRes_t *pstChnRes = NULL;
    MI_SHADOW_Queue_t *InputBufQ = NULL;
    MI_SHADOW_BufInfo_STL_t *pStl = NULL;

    MI_SYS_BUG_ON(1952, !pstInputTask);
    MI_SYS_BUG_ON(1953, !pUsrData);

    MI_SHADOW_DevInfo_ReadLock();
    if (!_MI_SHADOW_IMPL_CheckDevExist(pstDevInfo))
    {
        s32Ret = E_MI_SYS_TASK_DROP;
        goto EXIT;
    }

    u32ChnId = pstInputTask->u32ChnId;
    pstChnRes = &pstDevInfo->pstChnRes[u32ChnId];
    InputBufQ = &pstChnRes->InputBufQ;
    MI_SYS_BUG_ON(1967, !pstInputTask->pastInputPortBufInfo[0]);
    DBG_INFO(1968, "u32ChnId:%u bChnEnable:%u, BufInfo0x%p\n", u32ChnId, pstChnRes->bChnEnable, pstInputTask->pastInputPortBufInfo[0]);

    pStl = _MI_SHADOW_BufQueue_GetStl(InputBufQ, E_MI_SHADOW_BUF_MIN, NULL, pstInputTask->pastInputPortBufInfo[0]);
    if (!pStl)
    {
        DBG_ERR(1990, "lost the Stl\n");
        s32Ret = E_MI_SYS_TASK_DROP;
        goto EXIT;
    }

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
    _MI_SHADOW_BufQueue_SetStl(InputBufQ, pStl, E_MI_SHADOW_BUF_UNCONFIG, NULL, NULL);

EXIT:
    MI_SHADOW_DevInfo_ReadUnlock();
    DBG_INFO(1996, "ret[0x%x]\n", s32Ret);

    return s32Ret;
}

static inline int GetBufConfSize(const MI_SYS_BufConf_t bufConf)
{
    if (bufConf.eBufType == E_MI_SYS_BUFDATA_RAW)
    {
        return bufConf.stRawCfg.u32Size;
    }
    else if (bufConf.eBufType == E_MI_SYS_BUFDATA_FRAME)
    {
        return 0;
    }

    return MI_ERR_SHADOW_FAILED;
}

static inline int GetBufInfoSize(const MI_SYS_BufInfo_t bufInfo)
{
    if (bufInfo.eBufType == E_MI_SYS_BUFDATA_RAW)
    {
        return bufInfo.stRawData.u32BufSize;
    }
    else if (bufInfo.eBufType == E_MI_SYS_BUFDATA_FRAME)
    {
        return bufInfo.stFrameData.u32BufSize;
    }

    return MI_ERR_SHADOW_FAILED;
}

static mi_sys_TaskStatus_e _MI_SHADOW_EnqueueAsyncOutputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask,
                                                             void *pUsrData)
{
    MI_SHADOW_DevInfo_t *pstDevInfo = (MI_SHADOW_DevInfo_t *)pUsrData;
    MI_U32 u32ChnId = 0;
    MI_S32 s32Ret = E_MI_SYS_TASK_DROP;
    MI_S32 s32BufConfSize = 0;
    MI_S32 s32BufInfoSize = 0;
    MI_SHADOW_ChnRes_t *pstChnRes = NULL;
    MI_SHADOW_Queue_t *OutputBufQ = NULL;
    MI_SHADOW_BufInfo_STL_t *pStl = NULL;

    MI_SYS_BUG_ON(2044, !pstOutputTask);
    MI_SYS_BUG_ON(2045, !pUsrData);

    MI_SHADOW_DevInfo_ReadLock();
    if (!_MI_SHADOW_IMPL_CheckDevExist(pstDevInfo))
    {
        s32Ret = E_MI_SYS_TASK_DROP;
        goto EXIT_UNLOCKED;
    }

    u32ChnId = pstOutputTask->u32ChnId;
    pstChnRes = &pstDevInfo->pstChnRes[u32ChnId];

    DBG_INFO(2059, "u32ChnId:%u bChnEnable:%u\n", u32ChnId, pstChnRes->bChnEnable);
    if (!pstChnRes->bChnEnable)
    {
        s32Ret = E_MI_SYS_TASK_DROP;
        goto EXIT_UNLOCKED;
    }

    OutputBufQ = &pstChnRes->OutputBufQ;
    CamOsMutexLock(&g_miShadowChangeStatusMute);
    pStl = _MI_SHADOW_BufQueue_GetStl(OutputBufQ, E_MI_SHADOW_BUF_POLLING, NULL, NULL);
    if (pStl)
    {
        if (!pstOutputTask->pastOutputPortBufInfo[0])
        {
            DBG_ERR(2073, "[%s:%d] pastOutputPortBufInfo.\n", __FUNCTION__, 2073);
            _MI_SHADOW_BufQueue_ResetStl(OutputBufQ, pStl);
            s32Ret = E_MI_SYS_TASK_DROP;
            goto EXIT;
        }

        s32BufConfSize = GetBufConfSize(pStl->currBufConf);
        s32BufInfoSize = GetBufInfoSize(*pstOutputTask->pastOutputPortBufInfo[0]);
        if (pStl->currBufConf.eBufType != E_MI_SYS_BUFDATA_FRAME && s32BufInfoSize != s32BufConfSize)
        {
            DBG_ERR(2083, "Drop Stl For Unsutiable BufSize, conf[%d] Buf[%d]\n", s32BufConfSize, s32BufInfoSize);
            _MI_SHADOW_BufQueue_ResetStl(OutputBufQ, pStl);
            s32Ret = E_MI_SYS_TASK_DROP;
            goto EXIT;
        }

        if (_MI_SHADOW_BufQueue_SetStl(OutputBufQ, pStl, E_MI_SHADOW_BUF_PREPARED, NULL, pstOutputTask->pastOutputPortBufInfo[0]) != MI_SUCCESS)
        {
            DBG_INFO(2092, "%s %d Failed to queue a prepared buf\n", __FUNCTION__, 2092);
        }
        s32Ret = E_MI_SYS_TASK_RUNING;
    }
    else
    {
        if (pstOutputTask->pastOutputPortBufInfo[0])
        {
            s32Ret = E_MI_SYS_TASK_RETRY_LATER;
        }
        else
        {
            DBG_ERR(2100, "[%s:%d] pastOutputPortBufInfo.\n", __FUNCTION__, 2100);
            s32Ret = E_MI_SYS_TASK_DROP;
        }
    }

EXIT:
    CamOsMutexUnlock(&g_miShadowChangeStatusMute);
EXIT_UNLOCKED:
    MI_SHADOW_DevInfo_ReadUnlock();
    DBG_INFO(2111, "ret[0x%x]\n", s32Ret);

    return s32Ret;
}

static mi_sys_TaskStatus_e _MI_SHADOW_DequeueOutputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    MI_SHADOW_DevInfo_t *pstDevInfo = (MI_SHADOW_DevInfo_t *)pUsrData;
    MI_S32 s32Ret = E_MI_SYS_TASK_DROP;
    MI_U32 u32ChnId = 0;
    MI_SHADOW_ChnRes_t *pstChnRes = NULL;
    MI_SHADOW_Queue_t *OutputBufQ = NULL;
    MI_SHADOW_BufInfo_STL_t *pStl = NULL;

    MI_SYS_BUG_ON(2130, !pstOutputTask);
    MI_SYS_BUG_ON(2131, !pUsrData);

    MI_SHADOW_DevInfo_ReadLock();
    if (!_MI_SHADOW_IMPL_CheckDevExist(pstDevInfo))
    {
        s32Ret = E_MI_SYS_TASK_DROP;
        goto EXIT;
    }

    u32ChnId = pstOutputTask->u32ChnId;
    pstChnRes = &pstDevInfo->pstChnRes[u32ChnId];
    OutputBufQ = &pstChnRes->OutputBufQ;
    MI_SYS_BUG_ON(2145, !pstOutputTask->pastOutputPortBufInfo[0]);
    DBG_INFO(2146, "u32ChnId:%u bChnEnable:%u BufInfo0x%p\n", u32ChnId, pstChnRes->bChnEnable, pstOutputTask->pastOutputPortBufInfo[0]);

    pStl = _MI_SHADOW_BufQueue_GetStl(OutputBufQ, E_MI_SHADOW_BUF_MIN, NULL, pstOutputTask->pastOutputPortBufInfo[0]);
    if (!pStl)
    {
        DBG_ERR(2166, "lost the Stl\n");
        s32Ret = E_MI_SYS_TASK_DROP;
        goto EXIT;
    }

    if (pStl->status == E_MI_SHADOW_BUF_DONE)
    {
        s32Ret = E_MI_SYS_TASK_DONE;
    }
    else
    {
        s32Ret = E_MI_SYS_TASK_DROP;
    }
    _MI_SHADOW_BufQueue_SetStl(OutputBufQ, pStl, E_MI_SHADOW_BUF_UNCONFIG, NULL, NULL);

EXIT:
    MI_SHADOW_DevInfo_ReadUnlock();
    DBG_INFO(2172, "ret[0x%x]\n", s32Ret);

    return s32Ret;
}

static mi_sys_TaskStatus_e _MI_SHADOW_CheckOutputTaskStatus(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask,
                                                            MI_U32 u32MillsecAfterTaskEnqueued, void *pUsrData)
{
    MI_SHADOW_DevInfo_t *pstDevInfo = (MI_SHADOW_DevInfo_t *)pUsrData;
    MI_U32 u32ChnId = 0;
    MI_S32 s32Ret = E_MI_SYS_TASK_DROP;
    MI_SHADOW_ChnRes_t *pstChnRes = NULL;
    MI_SHADOW_Queue_t *OutputBufQ = NULL;
    MI_SHADOW_Buf_Status_e status = E_MI_SHADOW_BUF_MAX;

    MI_SYS_BUG_ON(2192, !pstOutputTask);
    MI_SYS_BUG_ON(2193, !pUsrData);

    MI_SHADOW_DevInfo_ReadLock();
    if (!_MI_SHADOW_IMPL_CheckDevExist(pstDevInfo))
    {
        s32Ret = E_MI_SYS_TASK_DROP;
        goto EXIT;
    }

    u32ChnId = pstOutputTask->u32ChnId;
    pstChnRes = &pstDevInfo->pstChnRes[u32ChnId];
    MI_SYS_BUG_ON(2206, !pstOutputTask->pastOutputPortBufInfo[0]);
    DBG_INFO(2207, "u32ChnId:%u bChnEnable:%u BufInfo0x%p\n", u32ChnId, pstChnRes->bChnEnable, pstOutputTask->pastOutputPortBufInfo[0]);

    OutputBufQ = &pstChnRes->OutputBufQ;
    status = _MI_SHADOW_BufQueue_GetStatus(OutputBufQ, pstOutputTask->pastOutputPortBufInfo[0]);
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
    MI_SHADOW_DevInfo_ReadUnlock();
    DBG_INFO(2230, "Stl Status:%d ret:0x%x\n", status, s32Ret);

    return s32Ret;
}

static MI_S32 _MI_SHADOW_OnPollingAsyncOutputTaskConfig(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnTaskOutBufConfig_t *pstOutBufConfig,
                                                        MI_U32 u32TimeoutMs, void *pUsrData)
{
    MI_S32 s32Ret = MI_ERR_SHADOW_CHN_NO_CONTENT;
    MI_U32 u32ChnId = 0;
    MI_U32 u32PortId = 0;
    MI_SHADOW_ChnRes_t *pstChnRes = NULL;
    MI_SHADOW_Queue_t *OutputBufQ = NULL;
    MI_SHADOW_DevInfo_t *pstDevInfo = (MI_SHADOW_DevInfo_t *)pUsrData;
    MI_SHADOW_BufInfo_STL_t *pStl = NULL;

    MI_SYS_BUG_ON(2252, !pUsrData);
    MI_SYS_BUG_ON(2253, !pstOutBufConfig);

    MI_SHADOW_DevInfo_ReadLock();
    if (!_MI_SHADOW_IMPL_CheckDevExist(pstDevInfo))
    {
        goto EXIT_UNLOCKED;
    }

    u32ChnId = pstOutBufConfig->u32ChnId;
    if (u32ChnId >= pstDevInfo->u32DevChnNum)
    {
        goto EXIT_UNLOCKED;
    }

    pstChnRes = &pstDevInfo->pstChnRes[u32ChnId];
    if (!pstChnRes->bChnEnable)
    {
        goto EXIT_UNLOCKED;
    }

    DBG_INFO(2274, "u32ChnId:%u\n", u32ChnId);
    OutputBufQ = &pstChnRes->OutputBufQ;
    CamOsMutexLock(&g_miShadowChangeStatusMute);
    if (_MI_SHADOW_BufQueue_GetStl_Num(OutputBufQ, E_MI_SHADOW_BUF_POLLING) != 0)
    {
        pStl = _MI_SHADOW_BufQueue_GetStl(OutputBufQ, E_MI_SHADOW_BUF_POLLING, NULL, NULL);
        DBG_INFO(2283, "Already Has a Polling Buf, try again\n");
    }
    else
    {
        DBG_INFO(2287, "No Polling Buf\n");
        if (_MI_SHADOW_BufQueue_GetStl_Num(OutputBufQ, E_MI_SHADOW_BUF_CONFIGED) <= 0)
        {
            goto EXIT;
        }
        pStl = _MI_SHADOW_BufQueue_GetStl(OutputBufQ, E_MI_SHADOW_BUF_CONFIGED, NULL, NULL);
        if (!pStl)
        {
            goto EXIT;
        }
        DBG_INFO(2299, "Get A Configed Buf\n");
    }

    pstOutBufConfig->bNeedAllocOutputBuf[u32PortId] = TRUE;
    memcpy(&pstOutBufConfig->astOutputPortPerfBufConfig[u32PortId], &pStl->currBufConf, sizeof(MI_SYS_BufConf_t));
    if (_MI_SHADOW_BufQueue_SetStl(OutputBufQ, pStl, E_MI_SHADOW_BUF_POLLING, NULL, NULL) == MI_SUCCESS)
    {
        s32Ret = MI_SUCCESS;
    }

EXIT:
    CamOsMutexUnlock(&g_miShadowChangeStatusMute);
EXIT_UNLOCKED:
    MI_SHADOW_DevInfo_ReadUnlock();
    DBG_INFO(2318, "ret[0x%x]\n", s32Ret);

    return s32Ret;
}

static MI_S32 _MI_SHADOW_BarrierAsyncOutputTask(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    return MI_SUCCESS;
}

static inline MI_S32 _MI_SHADOW_OnGetInputPortBindCapability(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort,
                                                             mi_sys_BindChnPort_t *pstChnPeerOutputPort, mi_sys_PortBindCaps_t *pstPortBindCaps,
                                                             void *pUsrData)
{
    MI_SYS_BUG_ON(2342, pstPortBindCaps == NULL);
    pstPortBindCaps->u32ExtSupportedBindMode = E_MI_SYS_BIND_TYPE_FRAME_BASE | E_MI_SYS_BIND_TYPE_REALTIME | E_MI_SYS_BIND_TYPE_HW_RING;

    return MI_SUCCESS;
}

static inline MI_S32 _MI_SHADOW_OnGetOutputPortBindCapability(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort,
                                                              mi_sys_BindChnPort_t *pstChnPeerInputPort, mi_sys_PortBindCaps_t *pstPortBindCaps,
                                                              void *pUsrData)
{
    MI_SYS_BUG_ON(2357, pstPortBindCaps == NULL);
    pstPortBindCaps->u32ExtSupportedBindMode = E_MI_SYS_BIND_TYPE_FRAME_BASE | E_MI_SYS_BIND_TYPE_REALTIME | E_MI_SYS_BIND_TYPE_HW_RING;

    return MI_SUCCESS;
}

static MI_BOOL _MI_SHADOW_IMPL_OnSupportOutputTaskReorder(void)
{
    return TRUE;
}

MI_S32 MI_SHADOW_IMPL_RegisterDev(MI_SHADOW_ModuleDevInfo_t *pstModDevInfo, MI_HANDLE *phShadow)
{
    MI_S32 s32Ret = MI_ERR_SHADOW_FAILED;
    MI_S32 i = 0;
    MI_SHADOW_DevInfo_t *pstDevInfo = NULL;
    mi_sys_ModuleDevInfo_t stModInfo;
    mi_sys_ModuleDevProcfsOps_t pstModuleProcfsOps;
    MI_U8 *pDumpBuf = NULL;

    if (!_stDevMgr.bInit)
    {
        DBG_ERR(2373, "MI SHADOW Not Init\n");
        return MI_ERR_SHADOW_FAILED;
    }
    DBG_API_ENTER(2374, "\n");
    if (!pstModDevInfo)
    {
        DBG_ERR(2377, "pstModDevInfo Is Null\n");
        return MI_ERR_SHADOW_FAILED;
    }

    MI_SHADOW_DevInfo_WriteLock();
    pstDevInfo = CamOsMemAlloc(sizeof(MI_SHADOW_DevInfo_t));
    MI_SYS_BUG_ON(2383, !pstDevInfo);
    memset(pstDevInfo, 0, sizeof(MI_SHADOW_DevInfo_t));

    pstDevInfo->pstChnRes = CamOsMemAlloc(sizeof(MI_SHADOW_ChnRes_t) * pstModDevInfo->u32DevChnNum);
    memset(pstDevInfo->pstChnRes, 0, sizeof(MI_SHADOW_ChnRes_t) * pstModDevInfo->u32DevChnNum);
    MI_SYS_BUG_ON(2390, !pstDevInfo->pstChnRes);
    for (i = 0; i < pstModDevInfo->u32DevChnNum; i++)
    {
        _MI_SHADOW_BufQueue_Init(&pstDevInfo->pstChnRes[i].InputBufQ, MI_SHADOW_QUEUE_BUF_CNT);
        _MI_SHADOW_BufQueue_Init(&pstDevInfo->pstChnRes[i].OutputBufQ, MI_SHADOW_QUEUE_BUF_CNT);
    }

    pstDevInfo->eModuleId = pstModDevInfo->eModuleId;
    pstDevInfo->u32DevId = pstModDevInfo->u32DevId;
    pstDevInfo->u32DevChnNum = pstModDevInfo->u32DevChnNum;
    pstDevInfo->u32DevInputPortNum = pstModDevInfo->u32InputPortNum;
    pstDevInfo->u32DevOutputPortNum = pstModDevInfo->u32OutputPortNum;

    memset(&stModInfo, 0, sizeof(mi_sys_ModuleDevInfo_t));
    DBG_INFO(2404, "Register Device Info:eModuleId%d, u32DevId:%d, u32DevChnNum:%d, u32InputPortNum:%d, u32OutputPortNum:%d\n",
             pstModDevInfo->eModuleId, pstModDevInfo->u32DevId, pstModDevInfo->u32DevChnNum, pstModDevInfo->u32InputPortNum,
             pstModDevInfo->u32OutputPortNum);
    stModInfo.eModuleId = pstModDevInfo->eModuleId;
    stModInfo.u32DevId = pstModDevInfo->u32DevId;
    stModInfo.u32DevChnNum = pstModDevInfo->u32DevChnNum;
    stModInfo.u32DevInputPortNum = pstModDevInfo->u32InputPortNum;
    stModInfo.u32DevOutputPortNum = pstModDevInfo->u32OutputPortNum;
    stModInfo.u32DevPassNum = 1;
    stModInfo.astDevPassOps[0].OnPreProcessInputTask = _MI_SHADOW_OnPreProcessInputTask;
    stModInfo.astDevPassOps[0].BarrierInputTask = _MI_SHADOW_BarrierInputTask;
    stModInfo.astDevPassOps[0].EnqueueInputTask = _MI_SHADOW_EnqueueInputTask;
    stModInfo.astDevPassOps[0].CheckInputTaskStatus = _MI_SHADOW_CheckInputTaskStatus;
    stModInfo.astDevPassOps[0].DequeueInputTask = _MI_SHADOW_DequeueInputTask;
    stModInfo.astDevPassOps[0].OnPollingAsyncOutputTaskConfig = _MI_SHADOW_OnPollingAsyncOutputTaskConfig;
    stModInfo.astDevPassOps[0].BarrierAsyncOutputTask = _MI_SHADOW_BarrierAsyncOutputTask;
    stModInfo.astDevPassOps[0].EnqueueAsyncOutputTask = _MI_SHADOW_EnqueueAsyncOutputTask;
    stModInfo.astDevPassOps[0].CheckOutputTaskStatus = _MI_SHADOW_CheckOutputTaskStatus;
    stModInfo.astDevPassOps[0].DequeueOutputTask = _MI_SHADOW_DequeueOutputTask;
    stModInfo.astDevPassOps[0].OnGetInputPortBindCapability = _MI_SHADOW_OnGetInputPortBindCapability;
    stModInfo.astDevPassOps[0].OnGetOutputPortBindCapability = _MI_SHADOW_OnGetOutputPortBindCapability;
    stModInfo.astDevPassOps[0].OnBindInputPort = _MI_SHADOW_IMPL_OnBindInputPort;
    stModInfo.astDevPassOps[0].OnBindOutputPort = _MI_SHADOW_IMPL_OnBindOutputPort;
    stModInfo.astDevPassOps[0].OnUnBindInputPort = _MI_SHADOW_IMPL_OnUnBindInputPort;
    stModInfo.astDevPassOps[0].OnUnBindOutputPort = _MI_SHADOW_IMPL_OnUnBindOutputPort;
    stModInfo.astDevPassOps[0].OnSupportOutputTaskReorder = _MI_SHADOW_IMPL_OnSupportOutputTaskReorder;
    stModInfo.astDevPassOps[0].force_accept_multi_inputtsk_count = 2;

    DBG_INFO(2485, "pstDevInfo:[%p], pstDevInfo->pstChnRes[%p]\n", pstDevInfo, pstDevInfo->pstChnRes);

    pstModuleProcfsOps.OnDumpDevAttr = _MI_SHADOW_OnDumpDevAttr;
    pstModuleProcfsOps.OnDumpChannelAttr = _MI_SHADOW_OnDumpChannelAttr;
    pstModuleProcfsOps.OnDumpInputPortAttr = _MI_SHADOW_OnDumpInputPortAttr;
    pstModuleProcfsOps.OnDumpOutPortAttr = _MI_SHADOW_OnDumpOutPortAttr;
    pstModuleProcfsOps.OnHelp = _MI_SHADOW_OnHelp;

    pDumpBuf = CamOsMemAlloc(MI_SHADOW_DUMP_BUFFER_SIZE);
    MI_SYS_BUG_ON(2496, !pDumpBuf);

    {
        extern struct proc_dir_entry *MI_DEVICE_GetSelfDir(void);
        extern struct proc_dir_entry *MI_COMMON_RealGetSelfDir(struct proc_dir_entry *proc_dir_entry);

        *phShadow = (MI_HANDLE)mi_sys_RegisterDev(&stModInfo, pstDevInfo, &pstModuleProcfsOps, MI_COMMON_RealGetSelfDir(MI_DEVICE_GetSelfDir()));
    }

    mi_sys_RegistCommand((MI_U8 *)"trace", 2, _MI_SHADOW_SetTraceLevel, (MI_SYS_DRV_HANDLE)*phShadow);
    mi_sys_RegistCommand((MI_U8 *)"log_level", 2, _MI_SHADOW_CmdDebugLevel, (MI_SYS_DRV_HANDLE)*phShadow);
    mi_sys_RegistCommand((MI_U8 *)"sem_check", 2, _MI_SHADOW_CmdCheckPoint, (MI_SYS_DRV_HANDLE)*phShadow);
    mi_sys_RegistCommand((MI_U8 *)"auto_check", 2, _MI_SHADOW_CmdSelfChecking, (MI_SYS_DRV_HANDLE)*phShadow);
    mi_sys_RegistCommand((MI_U8 *)"en_workmode", 3, _MI_SHADOW_CmdWorkModeEnable, (MI_SYS_DRV_HANDLE)*phShadow);
    mi_sys_RegistCommand((MI_U8 *)"en_chn", 3, _MI_SHADOW_CmdChnEnable, (MI_SYS_DRV_HANDLE)*phShadow);
    mi_sys_RegistCommand((MI_U8 *)"dump_all", 2, _MI_SHADOW_CmdDumpAllEnable, (MI_SYS_DRV_HANDLE)*phShadow);
    mi_sys_RegistCommand((MI_U8 *)"dump_image", 4, _MI_SHADOW_CmdDumpImage, (MI_SYS_DRV_HANDLE)*phShadow);

    if (*phShadow)
    {
        pstDevInfo->stRegDevParams = *pstModDevInfo;
        pstDevInfo->hShadow = *phShadow;
        CamOsConditionInit(&(pstDevInfo->stWaitCallback));
        CamOsConditionInit(&(pstDevInfo->stWaitCallbackResult));
        CamOsConditionInit(&(pstDevInfo->stWaitOnInputTask));
        CAM_OS_LIST_ADD_TAIL(&pstDevInfo->list, &_stDevMgr.listDevInfoHead);
        pstDevInfo->pDumpBuf = pDumpBuf;
        s32Ret = MI_SUCCESS;
    }
    else
    {
        for (i = 0; i < pstDevInfo->u32DevChnNum; i++)
        {
            _MI_SHADOW_BufQueue_Deinit(pstDevInfo->hShadow, &pstDevInfo->pstChnRes[i].InputBufQ);
            _MI_SHADOW_BufQueue_Deinit(pstDevInfo->hShadow, &pstDevInfo->pstChnRes[i].OutputBufQ);
        }
        CamOsMemRelease(pstDevInfo->pstChnRes);
        CamOsMemRelease(pstDevInfo);
        s32Ret = MI_ERR_SHADOW_FAILED;
    }
    MI_SHADOW_DevInfo_WriteUnlock();

    return s32Ret;
}

static inline MI_BOOL _MI_SHADOW_IMPL_CheckDevExist(MI_SHADOW_DevInfo_t *pd)
{
    MI_SHADOW_DevInfo_t *p = NULL, *n = NULL;
    MI_SHADOW_DevInfo_t *pstDevInfo = NULL;

    if (!_stDevMgr.bInit)
    {
        return FALSE;
    }

    DBG_INFO(2563, "DevInfo: 0x%p\n", pd);
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(p, n, &_stDevMgr.listDevInfoHead, list)
    {
        pstDevInfo = p;
        if (pstDevInfo == pd)
        {
            return TRUE;
        }
    }

    return FALSE;
}

static inline int _MI_SHADOW_IMPL_UnRegisterDev(MI_SHADOW_DevInfo_t *pstDevInfo)
{
    MI_S32 i = 0;
    MI_HANDLE hShadow = 0;
    MI_SHADOW_ChnRes_t *pstChnRes = NULL;

    pstDevInfo->eLastCallbackEvent = MI_SHADOW_CALLBACK_EVENT_EXIT;
    hShadow = pstDevInfo->hShadow;
    CamOsConditionWakeUpAll(&pstDevInfo->stWaitCallback);
    CamOsConditionWakeUpAll(&pstDevInfo->stWaitCallbackResult);
    pstChnRes = pstDevInfo->pstChnRes;
    for (i = 0; i < pstDevInfo->u32DevChnNum; i++)
    {
        _MI_SHADOW_BufQueue_Deinit(hShadow, &pstChnRes[i].InputBufQ);
        _MI_SHADOW_BufQueue_Deinit(hShadow, &pstChnRes[i].OutputBufQ);
        if (pstChnRes[i].bChnEnable)
        {
            mi_sys_DisableChannel((MI_SYS_DRV_HANDLE)hShadow, i);
        }
    }
    CamOsMemRelease(pstChnRes);

    if (pstDevInfo->pDumpBuf)
    {
        CamOsMemRelease(pstDevInfo->pDumpBuf);
        pstDevInfo->pDumpBuf = NULL;
    }

    mi_sys_UnRegisterDev((MI_SYS_DRV_HANDLE)hShadow);

    CamOsMemRelease(pstDevInfo);

    return 0;
}

MI_S32 MI_SHADOW_IMPL_UnRegisterDev(MI_HANDLE hShadow)
{
    MI_S32 s32Ret = MI_ERR_SHADOW_FAILED;
    MI_SHADOW_DevInfo_t *p = NULL, *n = NULL;
    MI_SHADOW_DevInfo_t *pstDevInfo = NULL;

    if (!_stDevMgr.bInit)
    {
        DBG_ERR(2618, "MI SHADOW Not Init\n");
        return MI_ERR_SHADOW_FAILED;
    }
    DBG_INFO(2620, "hShadow:0x%x\n", hShadow);
    MI_SHADOW_DevInfo_WriteLock();
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(p, n, &_stDevMgr.listDevInfoHead, list)
    {
        if (p->hShadow == hShadow)
        {
            pstDevInfo = p;
            CAM_OS_LIST_DEL(&pstDevInfo->list);
            s32Ret = MI_SUCCESS;
            break;
        }
    }
    MI_SHADOW_DevInfo_WriteUnlock();

    if (pstDevInfo)
    {
        _MI_SHADOW_IMPL_UnRegisterDev(pstDevInfo);
    }

    return s32Ret;
}

MI_S32 MI_SHADOW_IMPL_ExitEventThread(MI_HANDLE hShadow)
{
    MI_SHADOW_DevInfo_t *p = NULL, *n = NULL;
    MI_SHADOW_DevInfo_t *pstDevInfo = NULL;

    if (!_stDevMgr.bInit)
    {
        DBG_ERR(2645, "MI SHADOW Not Init\n");
        return MI_ERR_SHADOW_FAILED;
    }
    DBG_INFO(2646, "hShadow:0x%x\n", hShadow);
    MI_SHADOW_DevInfo_ReadLock();
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(p, n, &_stDevMgr.listDevInfoHead, list)
    {
        if (p)
        {
            if (p->hShadow == hShadow)
            {
                pstDevInfo = p;
                DBG_INFO(2655, "_MI_SHADOW_WakeUp pstDevInfo->stWaitCallback:before\n");
                pstDevInfo->eLastCallbackEvent = MI_SHADOW_CALLBACK_EVENT_EXIT;
                pstDevInfo->bReceiveEvent = 1;
                pstDevInfo->bResultEvent = 1;
                CamOsConditionWakeUpAll(&pstDevInfo->stWaitCallback);
                CamOsConditionWakeUpAll(&pstDevInfo->stWaitCallbackResult);
                DBG_INFO(2661, "_MI_SHADOW_WakeUp pstDevInfo->stWaitCallback:after\n");
                pstDevInfo->s32CallbackResult = MI_SUCCESS;
                break;
            }
        }
    }
    MI_SHADOW_DevInfo_ReadUnlock();

    return MI_SUCCESS;
}

MI_S32 MI_SHADOW_IMPL_SetInputPortBufExtConf(MI_HANDLE hShadow, MI_U32 u32ChnId, MI_U32 u32PortId, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf)
{
    return mi_sys_SetInputPortBufExtConf((MI_SYS_DRV_HANDLE)hShadow, u32ChnId, 0, u32PortId, pstBufExtraConf);
}

MI_S32 MI_SHADOW_IMPL_SetOutputPortBufExtConf(MI_HANDLE hShadow, MI_U32 u32ChnId, MI_U32 u32PortId, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf)
{
    return mi_sys_SetOutputPortBufExtConf((MI_SYS_DRV_HANDLE)hShadow, u32ChnId, 0, u32PortId, pstBufExtraConf);
}

MI_S32 MI_SHADOW_IMPL_GetOutputPortBuf(MI_HANDLE hShadow, MI_U32 u32ChnId, MI_U32 u32PortId, MI_SYS_BufConf_t *pstBufConfig, MI_SYS_BufInfo_t *pstBufInfo,
                                       MI_BOOL *pbBlockedByRateCtrl, MI_SYS_BUF_HANDLE *phBufHandle)
{
    MI_S32 s32Ret = MI_ERR_SHADOW_FAILED;

    if (!_stDevMgr.bInit)
    {
        DBG_ERR(2690, "MI SHADOW Not Init\n");
        return MI_ERR_SHADOW_FAILED;
    }
    if (!pstBufConfig)
    {
        DBG_ERR(2693, "BufConfig Is Null\n");
        return MI_ERR_SHADOW_FAILED;
    }

    s32Ret = _MI_SHADOW_IMPL_GetPortBuf(hShadow, u32ChnId, u32PortId, pstBufConfig, pstBufInfo, pbBlockedByRateCtrl, phBufHandle);

    return s32Ret;
}

MI_S32 MI_SHADOW_IMPL_GetInputPortBuf(MI_HANDLE hShadow, MI_U32 u32ChnId, MI_U32 u32PortId, MI_SYS_BufInfo_t *pstBufInfo, MI_SYS_BUF_HANDLE *phBufHandle)
{
    MI_S32 s32Ret = MI_ERR_SHADOW_FAILED;

    if (!_stDevMgr.bInit)
    {
        DBG_ERR(2715, "MI SHADOW Not Init\n");
        return MI_ERR_SHADOW_FAILED;
    }

    s32Ret = _MI_SHADOW_IMPL_GetPortBuf(hShadow, u32ChnId, u32PortId, NULL, pstBufInfo, NULL, phBufHandle);

    return s32Ret;
}

MI_S32 MI_SHADOW_IMPL_DoneBuf(MI_HANDLE hShadow, MI_SYS_BUF_HANDLE hBufHandle, MI_BOOL bDone)
{
    MI_S32 s32Ret = MI_ERR_SHADOW_FAILED;
    MI_U32 u32ChnId = 0;
    MI_SYS_BufInfo_t *pstSysBufInfo = NULL;
    MI_SHADOW_DevInfo_t *pstDevInfo = NULL;
    MI_SHADOW_ChnRes_t *pstChnRes = NULL;
    MI_SHADOW_Queue_t *pstShaDowQueue = NULL;
    MI_SHADOW_BufInfo_STL_t *pStl = NULL;

    if (!_stDevMgr.bInit)
    {
        DBG_ERR(2738, "MI SHADOW Not Init\n");
        return MI_ERR_SHADOW_FAILED;
    }
    MI_SHADOW_DevInfo_ReadLock();
    pstDevInfo = _MI_SHADOW_GetDevInfo(hShadow);
    if (!pstDevInfo)
    {
        DBG_ERR(2744, "Cannot find DevInfo\n");
        s32Ret = MI_ERR_SHADOW_FAILED;
        goto EXIT;
    }

    DBG_INFO(2749, "hBufHandle[0x%x]\n", hBufHandle);

    pstSysBufInfo = _MI_SHADOW_GetSysBufInfo((MI_SYS_DRV_HANDLE)hShadow, hBufHandle, TRUE);
    if (pstSysBufInfo)
    {
        for (u32ChnId = 0; u32ChnId < pstDevInfo->u32DevChnNum; u32ChnId++)
        {
            pstChnRes = &pstDevInfo->pstChnRes[u32ChnId];
            pstShaDowQueue = &pstChnRes->OutputBufQ;
            pStl = _MI_SHADOW_BufQueue_GetStl(pstShaDowQueue, E_MI_SHADOW_BUF_MIN, NULL, pstSysBufInfo);
            if (pStl)
            {
                break;
            }
            pstShaDowQueue = &pstChnRes->InputBufQ;
            pStl = _MI_SHADOW_BufQueue_GetStl(pstShaDowQueue, E_MI_SHADOW_BUF_MIN, NULL, pstSysBufInfo);
            if (pStl)
            {
                break;
            }
        }

        if (u32ChnId >= pstDevInfo->u32DevChnNum)
        {
            DBG_ERR(2774, "Can not find pStl, pstSysBufInfo:%p\n", pstSysBufInfo);
            s32Ret = MI_ERR_SHADOW_FAILED;
            goto EXIT;
        }
        DBG_INFO(2778, "Exec mi_sys_FinishBuf s32Ret:0 pstSysBufInfo:%p\n", pstSysBufInfo);
    }
    else
    {
        DBG_INFO(2782, "Can not find pstSysBufInfo, Channel/Port Has been Disable\n");
        s32Ret = MI_SUCCESS;
        goto EXIT;
    }

    pStl->hCurrBufHandle = 0;
    DBG_INFO(2788, "Cannot Set Status %d, %d\n", bDone, pStl->status);
    if (bDone)
    {
        s32Ret = _MI_SHADOW_BufQueue_SetStl(pstShaDowQueue, pStl, E_MI_SHADOW_BUF_DONE, NULL, NULL);
    }
    else
    {
        s32Ret = _MI_SHADOW_BufQueue_SetStl(pstShaDowQueue, pStl, E_MI_SHADOW_BUF_RETRY, NULL, NULL);
    }
    if (s32Ret < 0)
    {
        s32Ret = MI_ERR_SHADOW_FAILED;
    }
    mi_sys_NotifyWakeupISREvent((MI_SYS_DRV_HANDLE)hShadow, 0);

EXIT:
    MI_SHADOW_DevInfo_ReadUnlock();
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(2809, "Ret[0x%x]\n", s32Ret);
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
    MI_SHADOW_DevInfo_t *pstDevInfo = NULL;
    MI_SHADOW_ChnRes_t *pstChnRes = NULL;
    MI_SHADOW_Queue_t *pstShaDowQueue = NULL;
    MI_S32 s32Ret = MI_SUCCESS;
    MI_S32 bAvailable = FALSE;
    MI_U32 u32ChnId = 0;

    if (!_stDevMgr.bInit)
    {
        DBG_ERR(2840, "MI SHADOW Not Init\n");
        return MI_ERR_SHADOW_FAILED;
    }
    DBG_INFO(2842, "hShadow:0x%x, u32TimeOutMs:%d\n", hShadow, u32TimeOutMs);

    MI_SHADOW_DevInfo_ReadLock();
    pstDevInfo = _MI_SHADOW_GetDevInfo(hShadow);
    if (!pstDevInfo)
    {
        DBG_ERR(2848, "Cannot find DevInfo\n");
        s32Ret = MI_ERR_SHADOW_FAILED;
        goto EXIT;
    }

    for (u32ChnId = 0; u32ChnId < pstDevInfo->u32DevChnNum; u32ChnId++)
    {
        pstChnRes = &pstDevInfo->pstChnRes[u32ChnId];
        if (pstChnRes->bChnEnable)
        {
            pstShaDowQueue = &pstChnRes->InputBufQ;
            if (_MI_SHADOW_BufQueue_GetStl_Num(pstShaDowQueue, E_MI_SHADOW_BUF_PREPARED) > 0)
            {
                bAvailable = TRUE;
                break;
            }
        }
    }
    DBG_INFO(2868, "ChnId%u\n", u32ChnId);

    if (bAvailable)
    {
        s32Ret = MI_SUCCESS;
    }
    else
    {
        pstDevInfo->bWaitOnInputTaskEvent = 0;
        CamOsConditionTimedWait(&pstDevInfo->stWaitOnInputTask, pstDevInfo->bWaitOnInputTaskEvent, u32TimeOutMs);
        if (!pstDevInfo->bWaitOnInputTaskEvent)
        {
            DBG_INFO(2877, "MI_SHADOW_IMPL_WaitOnInputTaskAvaila: bWaitOnInputTaskEvent=%d, timeout!!!\n", pstDevInfo->bWaitOnInputTaskEvent);
            s32Ret = MI_ERR_SHADOW_TIMEOUT;
        }
    }

EXIT:
    MI_SHADOW_DevInfo_ReadUnlock();
    DBG_INFO(2884, "s32Ret:%d bWaitOnInputTaskEvent:%d\n", s32Ret, pstDevInfo->bWaitOnInputTaskEvent);

    return s32Ret;
}
