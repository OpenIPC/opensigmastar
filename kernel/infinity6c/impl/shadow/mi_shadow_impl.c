#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "../../interface/include/internal/kernel/mi_print.h"
#include "mi_sys_datatype.h"
#include "mi_shadow_datatype.h"
#include "../../mhal/include/common/mhal_common.h"
#include "../../mhal/include/common/mhal_cmdq.h"
#include "../../interface/include/sys/mi_sys_internal_rel.h"
#include "../../interface/include/sys/mi_sys_internal.h"

#define DBG_ERR(line, fmt, args...) MI_SYS_Proc_Print(1, 1, "", "\033[1;31m", fmt, IS_PRINT_MATCH_shadow, "", "", line, ##args)
#define DBG_WRN(line, fmt, args...) MI_SYS_Proc_Print(2, 2, "", "\033[1;33m", fmt, IS_PRINT_MATCH_shadow, "", "", line, ##args)
#define DBG_API_ENTER(line, fmt, args...) MI_SYS_Proc_Print(3, 8, "", "\033[1;36m", fmt, IS_PRINT_MATCH_shadow, "", "", line, ##args)

#define MI_SHADOW_BUGON(line, cond)             \
    do                                          \
    {                                           \
        if (cond)                               \
        {                                       \
            CamOsPrintf("[%d] BUGON!\n", line); \
            BUG();                              \
        }                                       \
    } while (0)

#define MI_SHADOW_QUEUE_BUF_CNT 2
#define MI_SHADOW_MAX_CHN_CNT 72

MI_BOOL IS_PRINT_MATCH_shadow(int level, const char *file, const char *func);
CamProcEntry_t *MI_DEVICE_GetSelfDir_shadow(void);
CamProcEntry_t *MI_SYS_Proc_CommonRealGetSelfDir(CamProcEntry_t *proc_dir_entry);

enum MI_SHADOW_IMPL_TRACE_LEVEL_e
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

enum MI_SHADOW_IMPL_BUF_STATUS_e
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

typedef enum MI_SHADOW_IMPL_BUF_STATUS_e MI_SHADOW_IMPL_BufStatus_e;

struct MI_SHADOW_IMPL_BufInfoQueueStl_s
{
    MI_SHADOW_IMPL_BufStatus_e status;
    MI_SYS_BufConf_t currBufConf;
    MI_SYS_BufInfo_t *pCurrBufInfo;
    MI_SYS_BUF_HANDLE hCurrBufHandle;
    struct CamOsListHead_t list;
    void *queue;
};

typedef struct MI_SHADOW_IMPL_BufInfoQueueStl_s MI_SHADOW_IMPL_BufInfoQueueStl_t;

struct MI_SHADOW_IMPL_PortBufResQueue_s
{
    bool inited;
    CamOsTsem_t semLock;
    struct CamOsListHead_t list;
    MI_SHADOW_IMPL_BufInfoQueueStl_t *stl_list;
    int total_buf_cout;
};

typedef struct MI_SHADOW_IMPL_PortBufResQueue_s MI_SHADOW_IMPL_PortBufResQueue_t;

struct MI_SHADOW_IMPL_ChnRes_s
{
    bool bChnEnable;
    MI_SHADOW_IMPL_PortBufResQueue_t InputBufQ;
    MI_SHADOW_IMPL_PortBufResQueue_t OutputBufQ;
};

typedef struct MI_SHADOW_IMPL_ChnRes_s MI_SHADOW_IMPL_ChnRes_t;

struct MI_SHADOW_IMPL_DevInfo_s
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
    MI_SHADOW_IMPL_ChnRes_t *pstChnRes;
    MI_SHADOW_CALLBACK_EVENT_e eLastCallbackEvent;
};

typedef struct MI_SHADOW_IMPL_DevInfo_s MI_SHADOW_IMPL_DevInfo_t;

struct MI_SHADOW_IMPL_DevMgr_s
{
    struct CamOsListHead_t listDevInfoHead;
    CamOsIdr_t buf_info_idr;
    CamOsTsem_t idr_mutex;
    CamOsCondition_t rw_lock_waitqueue;
    MI_S32 s32RWCount;
    CamOsRwsem_t rw_sem;
    MI_BOOL bInit;
};

typedef struct MI_SHADOW_IMPL_DevMgr_s MI_SHADOW_IMPL_DevMgr_t;

void MI_SHADOW_IMPL_DevInfoReadLock(void);
void MI_SHADOW_IMPL_DevInfoReadUnlock(void);
void MI_SHADOW_IMPL_DevInfoWriteLock(void);
void MI_SHADOW_IMPL_DevInfoWriteUnlock(void);
static inline bool _MI_SHADOW_IMPL_BufQueueListCheckStlExist(MI_SHADOW_IMPL_PortBufResQueue_t *queue, MI_SHADOW_IMPL_BufInfoQueueStl_t *stl);
static inline MI_SHADOW_IMPL_BufStatus_e _MI_SHADOW_IMPL_BufQueueSetStlStatus(MI_SHADOW_IMPL_BufInfoQueueStl_t *stl, MI_SHADOW_IMPL_BufStatus_e status);
static inline int _MI_SHADOW_IMPL_BufQueuePutStl(MI_SHADOW_IMPL_PortBufResQueue_t *queue, MI_SHADOW_IMPL_BufInfoQueueStl_t *stl);
static inline MI_SHADOW_IMPL_BufInfoQueueStl_t *_MI_SHADOW_IMPL_BufQueueGetStlByStatus(MI_SHADOW_IMPL_PortBufResQueue_t *queue, MI_SHADOW_IMPL_BufStatus_e status);
static bool _MI_SHADOW_IMPL_BufConfEqual(const MI_SYS_BufConf_t *stBufconf, const MI_SYS_BufConf_t *dtBufconf);
static MI_SHADOW_IMPL_BufInfoQueueStl_t *_MI_SHADOW_IMPL_BufQueueGetStlByBufConf(MI_SHADOW_IMPL_PortBufResQueue_t *queue, const MI_SYS_BufConf_t *pBufConf);
static inline MI_SHADOW_IMPL_BufInfoQueueStl_t *_MI_SHADOW_IMPL_BufQueueGetStlByBufInfo(MI_SHADOW_IMPL_PortBufResQueue_t *queue, const MI_SYS_BufInfo_t *pBufInfo);
static inline int _MI_SHADOW_IMPL_BufQueueSetStlAttr(MI_SHADOW_IMPL_BufInfoQueueStl_t *stl, const MI_SYS_BufConf_t *pBufConf, MI_SYS_BufInfo_t *const pBufInfo);
static inline int _MI_SHADOW_IMPL_BufQueueInit(MI_SHADOW_IMPL_PortBufResQueue_t *queue, int BufCout);
static inline void _MI_SHADOW_IMPL_BufQueueDeinit(MI_HANDLE hShadow, MI_SHADOW_IMPL_PortBufResQueue_t *queue);
static int _MI_SHADOW_IMPL_BufQueueResetStl(MI_SHADOW_IMPL_PortBufResQueue_t *queue, MI_SHADOW_IMPL_BufInfoQueueStl_t *stl);
static int _MI_SHADOW_IMPL_BufQueueReset(MI_HANDLE hShadow, MI_SHADOW_IMPL_PortBufResQueue_t *queue);
static int _MI_SHADOW_IMPL_BufQueueSetStl(MI_SHADOW_IMPL_PortBufResQueue_t *queue, MI_SHADOW_IMPL_BufInfoQueueStl_t *stl, MI_SHADOW_IMPL_BufStatus_e status, const MI_SYS_BufConf_t *pBufConf, MI_SYS_BufInfo_t *const pBufInfo);
static MI_SHADOW_IMPL_BufStatus_e _MI_SHADOW_IMPL_BufQueueGetStatus(MI_SHADOW_IMPL_PortBufResQueue_t *queue, const MI_SYS_BufInfo_t *pBufInfo);
static inline MI_SHADOW_IMPL_BufInfoQueueStl_t *_MI_SHADOW_IMPL_BufQueueGetStl(MI_SHADOW_IMPL_PortBufResQueue_t *queue, MI_SHADOW_IMPL_BufStatus_e status, const MI_SYS_BufConf_t *pBufConf, const MI_SYS_BufInfo_t *pBufInfo);
static int _MI_SHADOW_IMPL_BufQueueGetStlNum(MI_SHADOW_IMPL_PortBufResQueue_t *queue, MI_SHADOW_IMPL_BufStatus_e status);
MI_S32 MI_SHADOW_IMPL_WaitCallBack(MI_HANDLE hShadow, MI_S32 u32TimeOutMs, MI_SYS_ChnPort_t *pstChnCurryPort, MI_SYS_ChnPort_t *pstChnPeerPort, MI_U8 *pu8argc, MI_S8 **argv, MI_SHADOW_CALLBACK_EVENT_e *peCallbackEvent);
MI_S32 MI_SHADOW_IMPL_SetWakeUpDevCallback(MI_SHADOW_IMPL_DevInfo_t *pstDevInfo, MI_SHADOW_CALLBACK_EVENT_e eCallbackEvent, mi_sys_BindChnPort_t *pstChnCurryPort, mi_sys_BindChnPort_t *pstChnPeerPort, MI_U8 argc, MI_U8 **argv);
void MI_SHADOW_IMPL_SetCallbackResult(MI_HANDLE hShadow, MI_S32 s32CallbackResult);
static inline MI_SHADOW_IMPL_DevInfo_t *_MI_SHADOW_IMPL_GetDevInfo(MI_HANDLE hShadow);
MI_S32 MI_SHADOW_IMPL_SetChannelStatus(MI_HANDLE hShadow, MI_U32 u32ChnId, MI_U32 u32PortId, MI_BOOL bEnable, MI_BOOL bChn, MI_BOOL bInputPort);
static MI_S32 _MI_SHADOW_IMPL_OnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort, mi_sys_BindChnPort_t *pstChnPeerOutputPort, mi_sys_BindSetting_t *pstBindSetting, void *pUsrData);
static MI_S32 _MI_SHADOW_IMPL_OnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort, mi_sys_BindChnPort_t *pstChnPeerInputPort, mi_sys_BindSetting_t *pstBindSetting, void *pUsrData);
static MI_S32 _MI_SHADOW_IMPL_OnUnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort, mi_sys_BindChnPort_t *pstChnPeerOutputPort, void *pUsrData);
static MI_S32 _MI_SHADOW_IMPL_OnUnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort, mi_sys_BindChnPort_t *pstChnPeerInputPort, void *pUsrData);
static inline MI_SYS_BufInfo_t *_MI_SHADOW_IMPL_GetSysBufInfo(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_SYS_BUF_HANDLE hBufHandle, MI_BOOL bFlushCache);
MI_S32 MI_SHADOW_IMPL_GetPortBuf(MI_HANDLE hShadow, MI_U32 u32ChnId, MI_U32 u32PortId, MI_SYS_BufConf_t *pstBufConfig, MI_SYS_BufInfo_t *pstBufInfo, MI_BOOL *pbBlockedByRateCtrl, MI_SYS_BUF_HANDLE *phBufHandle);
static inline char *_MI_SHADOW_IMPL_ParaseShadowBufStatus(MI_SHADOW_IMPL_BufStatus_e status);
MI_S32 MI_SHADOW_IMPL_CopyDumpBufFromUser(MI_HANDLE hShadow, MI_U8 *pDumpBuf);
inline MI_S32 MI_SHADOW_IMPL_OnDumpDevAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData);
MI_S32 MI_SHADOW_IMPL_OnDumpChannelAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData);
MI_S32 MI_SHADOW_IMPL_OnDumpInputPortAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData);
MI_S32 MI_SHADOW_IMPL_OnDumpOutPortAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData);
inline MI_S32 MI_SHADOW_IMPL_StrReadLine(MI_U8 *str, MI_U8 *subStr, MI_S32 subStrLen);
inline MI_S32 MI_SHADOW_IMPL_OnHelp(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData);
static inline int _MI_SHADOW_IMPL_ShowBufStl(MI_SHADOW_IMPL_DevInfo_t *pstDevInfo);
MI_S32 MI_SHADOW_IMPL_SetTraceLevel(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
MI_S32 MI_SHADOW_IMPL_CmdDebugLevel(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
MI_S32 MI_SHADOW_IMPL_CmdCheckPoint(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
MI_S32 MI_SHADOW_IMPL_CmdSelfChecking(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
MI_S32 MI_SHADOW_IMPL_CmdWorkModeEnable(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
MI_S32 MI_SHADOW_IMPL_CmdChnEnable(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
MI_S32 MI_SHADOW_IMPL_CmdDumpAllEnable(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
MI_S32 MI_SHADOW_IMPL_CmdDumpImage(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 MI_SHADOW_IMPL_OnExecCmd(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
void MI_SHADOW_IMPL_Init(void);
void MI_SHADOW_IMPL_DeInit(void);
static mi_sys_TaskPrepareRes_e _MI_SHADOW_IMPL_OnPreProcessInputTask(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnTaskOutBufConfig_t *pstBufConfig, void *pUsrData);
static mi_sys_TaskStatus_e _MI_SHADOW_IMPL_EnqueueInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData);
static MI_S32 _MI_SHADOW_IMPL_BarrierInputTask(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData);
static mi_sys_TaskStatus_e _MI_SHADOW_IMPL_CheckInputTaskStatus(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, MI_U32 u32MillsecAfterTaskEnqueued, void *pUsrData);
static mi_sys_TaskStatus_e _MI_SHADOW_IMPL_DequeueInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, void *pUsrData);
static inline int _MI_SHADOW_IMPL_GetBufConfSize(const MI_SYS_BufConf_t bufConf);
static inline int _MI_SHADOW_IMPL_GetBufInfoSize(const MI_SYS_BufInfo_t bufInfo);
static mi_sys_TaskStatus_e _MI_SHADOW_IMPL_EnqueueAsyncOutputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData);
static mi_sys_TaskStatus_e _MI_SHADOW_IMPL_DequeueOutputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData);
static mi_sys_TaskStatus_e _MI_SHADOW_IMPL_CheckOutputTaskStatus(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_U32 u32MillsecAfterTaskEnqueued, void *pUsrData);
static MI_S32 _MI_SHADOW_IMPL_OnPollingAsyncOutputTaskConfig(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnTaskOutBufConfig_t *pstOutBufConfig, MI_U32 u32TimeoutMs, void *pUsrData);
static MI_S32 _MI_SHADOW_IMPL_BarrierAsyncOutputTask(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData);
static inline MI_S32 _MI_SHADOW_IMPL_OnGetInputPortBindCapability(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort, mi_sys_BindChnPort_t *pstChnPeerOutputPort, mi_sys_PortBindCaps_t *pstPortBindCaps, void *pUsrData);
static inline MI_S32 _MI_SHADOW_IMPL_OnGetOutputPortBindCapability(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort, mi_sys_BindChnPort_t *pstChnPeerInputPort, mi_sys_PortBindCaps_t *pstPortBindCaps, void *pUsrData);
static MI_BOOL _MI_SHADOW_IMPL_OnSupportOutputTaskReorder(void);
MI_S32 MI_SHADOW_IMPL_RegisterDev(MI_SHADOW_ModuleDevInfo_t *pstModDevInfo, MI_HANDLE *phShadow);
static inline MI_BOOL _MI_SHADOW_IMPL_CheckDevExist(MI_SHADOW_IMPL_DevInfo_t *pd);
static int _MI_SHADOW_IMPL_UnRegisterDev(MI_SHADOW_IMPL_DevInfo_t *pstDevInfo);
MI_S32 MI_SHADOW_IMPL_UnRegisterDev(MI_HANDLE hShadow);
MI_S32 MI_SHADOW_IMPL_ExitEventThread(MI_HANDLE hShadow);
MI_S32 MI_SHADOW_IMPL_SetInputPortBufExtConf(MI_HANDLE hShadow, MI_U32 u32ChnId, MI_U32 u32PortId, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf);
MI_S32 MI_SHADOW_IMPL_SetOutputPortBufExtConf(MI_HANDLE hShadow, MI_U32 u32ChnId, MI_U32 u32PortId, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf);
MI_S32 MI_SHADOW_IMPL_GetOutputPortBuf(MI_HANDLE hShadow, MI_U32 u32ChnId, MI_U32 u32PortId, MI_SYS_BufConf_t *pstBufConfig, MI_SYS_BufInfo_t *pstBufInfo, MI_BOOL *pbBlockedByRateCtrl, MI_SYS_BUF_HANDLE *phBufHandle);
MI_S32 MI_SHADOW_IMPL_GetInputPortBuf(MI_HANDLE hShadow, MI_U32 u32ChnId, MI_U32 u32PortId, MI_SYS_BufInfo_t *pstBufInfo, MI_SYS_BUF_HANDLE *phBufHandle);
MI_S32 MI_SHADOW_IMPL_DoneBuf(MI_HANDLE hShadow, MI_SYS_BUF_HANDLE hBufHandle, MI_BOOL bDone);
MI_S32 MI_SHADOW_IMPL_FinishBuf(MI_HANDLE hShadow, MI_SYS_BUF_HANDLE hBufHandle);
MI_S32 MI_SHADOW_IMPL_RewindBuf(MI_HANDLE hShadow, MI_SYS_BUF_HANDLE hBufHandle);
MI_S32 MI_SHADOW_IMPL_WaitOnInputTaskAvailable(MI_HANDLE hShadow, MI_S32 u32TimeOutMs);

MI_SHADOW_IMPL_DevMgr_t g_stDevMgr;
static CamOsMutex_t g_miShadowChangeStatusMute;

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

static inline bool _MI_SHADOW_IMPL_BufQueueListCheckStlExist(MI_SHADOW_IMPL_PortBufResQueue_t *queue, MI_SHADOW_IMPL_BufInfoQueueStl_t *stl)
{
    MI_SHADOW_IMPL_BufInfoQueueStl_t *tstl = NULL;

    CAM_OS_LIST_FOR_EACH_ENTRY(tstl, &queue->list, list)
    {
        if (tstl == stl)
        {
            return true;
        }
    }

    return false;
}

static inline MI_SHADOW_IMPL_BufStatus_e _MI_SHADOW_IMPL_BufQueueSetStlStatus(MI_SHADOW_IMPL_BufInfoQueueStl_t *stl, MI_SHADOW_IMPL_BufStatus_e status)
{
    stl->status = status;

    return stl->status;
}

static inline int _MI_SHADOW_IMPL_BufQueuePutStl(MI_SHADOW_IMPL_PortBufResQueue_t *queue, MI_SHADOW_IMPL_BufInfoQueueStl_t *stl)
{
    if (_MI_SHADOW_IMPL_BufQueueListCheckStlExist(queue, stl))
    {
        DBG_WRN(331, "Buf already exist, status %d\n", stl->status);
        return 0;
    }

    CAM_OS_LIST_ADD_TAIL(&stl->list, &queue->list);

    return 0;
}

static inline MI_SHADOW_IMPL_BufInfoQueueStl_t *_MI_SHADOW_IMPL_BufQueueGetStlByStatus(MI_SHADOW_IMPL_PortBufResQueue_t *queue, MI_SHADOW_IMPL_BufStatus_e status)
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

static bool _MI_SHADOW_IMPL_BufConfEqual(const MI_SYS_BufConf_t *stBufconf, const MI_SYS_BufConf_t *dtBufconf)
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

static inline MI_SHADOW_IMPL_BufInfoQueueStl_t *_MI_SHADOW_IMPL_BufQueueGetStlByBufInfo(MI_SHADOW_IMPL_PortBufResQueue_t *queue, const MI_SYS_BufInfo_t *pBufInfo)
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

static inline int _MI_SHADOW_IMPL_BufQueueSetStlAttr(MI_SHADOW_IMPL_BufInfoQueueStl_t *stl, const MI_SYS_BufConf_t *pBufConf, MI_SYS_BufInfo_t *const pBufInfo)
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

static inline int _MI_SHADOW_IMPL_BufQueueInit(MI_SHADOW_IMPL_PortBufResQueue_t *queue, int BufCout)
{
    int i = 0;
    MI_SHADOW_IMPL_BufInfoQueueStl_t *stl = NULL;

    if (!queue)
    {
        DBG_ERR(460, "Param Err\n");
        return MI_ERR_SHADOW_FAILED;
    }
    if (queue->inited)
    {
        DBG_ERR(462, "Param Err\n");
        return MI_ERR_SHADOW_FAILED;
    }

    CamOsTsemInit(&queue->semLock, 1);
    CAM_OS_INIT_LIST_HEAD(&queue->list);
    CamOsTsemDown(&queue->semLock);
    queue->stl_list = CamOsMemAlloc(sizeof(MI_SHADOW_IMPL_BufInfoQueueStl_t) * BufCout);
    if (!queue->stl_list)
    {
        CamOsTsemUp(&queue->semLock);
        return MI_ERR_SHADOW_NOMEM;
    }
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

static inline void _MI_SHADOW_IMPL_BufQueueDeinit(MI_HANDLE hShadow, MI_SHADOW_IMPL_PortBufResQueue_t *queue)
{
    int i = 0;
    MI_SHADOW_IMPL_BufInfoQueueStl_t *stl = NULL;

    if (!queue)
    {
        DBG_ERR(487, "Param Err\n");
        return;
    }
    if (!queue->inited)
    {
        DBG_ERR(488, "Param Err\n");
        return;
    }

    CamOsTsemDown(&queue->semLock);
    CAM_OS_INIT_LIST_HEAD(&queue->list);
    for (i = 0; i < queue->total_buf_cout; i++)
    {
        stl = &queue->stl_list[i];
        if (stl->status == E_MI_SHADOW_BUF_USING)
        {
            _MI_SHADOW_IMPL_GetSysBufInfo((MI_SYS_DRV_HANDLE)hShadow, stl->hCurrBufHandle, TRUE);
            stl->hCurrBufHandle = 0;
            stl->status = E_MI_SHADOW_BUF_DONE;
        }
    }
    CamOsMemRelease(queue->stl_list);
    queue->total_buf_cout = 0;
    queue->inited = false;
    CamOsTsemUp(&queue->semLock);
}

static int _MI_SHADOW_IMPL_BufQueueResetStl(MI_SHADOW_IMPL_PortBufResQueue_t *queue, MI_SHADOW_IMPL_BufInfoQueueStl_t *stl)
{
    if (!queue)
    {
        DBG_ERR(526, "Param Err\n");
        return MI_ERR_SHADOW_FAILED;
    }
    if (!queue->inited)
    {
        DBG_ERR(527, "Param Err\n");
        return MI_ERR_SHADOW_FAILED;
    }
    if (!stl)
    {
        DBG_ERR(528, "Param Err\n");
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
        DBG_ERR(547, "Param Err\n");
        return MI_ERR_SHADOW_FAILED;
    }
    if (!queue->inited)
    {
        DBG_ERR(548, "Param Err\n");
        return MI_ERR_SHADOW_FAILED;
    }

    CamOsTsemDown(&queue->semLock);
    CAM_OS_LIST_FOR_EACH_ENTRY(stl, &queue->list, list)
    {
        if (stl->status == E_MI_SHADOW_BUF_USING)
        {
            _MI_SHADOW_IMPL_GetSysBufInfo((MI_SYS_DRV_HANDLE)hShadow, stl->hCurrBufHandle, TRUE);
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

static int _MI_SHADOW_IMPL_BufQueueSetStl(MI_SHADOW_IMPL_PortBufResQueue_t *queue, MI_SHADOW_IMPL_BufInfoQueueStl_t *stl, MI_SHADOW_IMPL_BufStatus_e status, const MI_SYS_BufConf_t *pBufConf, MI_SYS_BufInfo_t *const pBufInfo)
{
    MI_S32 s32Ret = MI_ERR_SHADOW_FAILED;

    if (!queue)
    {
        DBG_ERR(613, "Param Err\n");
        return MI_ERR_SHADOW_FAILED;
    }
    if (!stl)
    {
        DBG_ERR(614, "Param Err\n");
        return MI_ERR_SHADOW_FAILED;
    }
    if (!queue->inited)
    {
        DBG_ERR(615, "Param Err\n");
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
                    _MI_SHADOW_IMPL_BufQueueSetStlAttr(stl, NULL, NULL);
                    s32Ret = MI_SUCCESS;
                }
                break;
            case E_MI_SHADOW_BUF_CONFIGED:
                if (stl->status == E_MI_SHADOW_BUF_UNCONFIG)
                {
                    if (pBufConf)
                    {
                        _MI_SHADOW_IMPL_BufQueueSetStlAttr(stl, pBufConf, NULL);
                    }
                    s32Ret = MI_SUCCESS;
                }
                break;
            case E_MI_SHADOW_BUF_PREPARED:
                if (stl->status == E_MI_SHADOW_BUF_CONFIGED || stl->status == E_MI_SHADOW_BUF_POLLING)
                {
                    _MI_SHADOW_IMPL_BufQueueSetStlAttr(stl, NULL, pBufInfo);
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
        _MI_SHADOW_IMPL_BufQueueSetStlStatus(stl, status);
        _MI_SHADOW_IMPL_BufQueuePutStl(queue, stl);
    }
    else
    {
        DBG_ERR(700, "status:%d stl_status:%d ret:%d\n", status, stl->status, s32Ret);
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
        DBG_ERR(713, "Param Err\n");
        return E_MI_SHADOW_BUF_MIN;
    }
    if (!queue->inited)
    {
        DBG_ERR(714, "Param Err\n");
        return E_MI_SHADOW_BUF_MIN;
    }
    if (!pBufInfo)
    {
        DBG_ERR(715, "Param Err\n");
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

static inline MI_SHADOW_IMPL_BufInfoQueueStl_t *_MI_SHADOW_IMPL_BufQueueGetStl(MI_SHADOW_IMPL_PortBufResQueue_t *queue, MI_SHADOW_IMPL_BufStatus_e status, const MI_SYS_BufConf_t *pBufConf, const MI_SYS_BufInfo_t *pBufInfo)
{
    MI_SHADOW_IMPL_BufInfoQueueStl_t *stl = NULL;

    if (!queue)
    {
        DBG_ERR(749, "Param Err\n");
        return NULL;
    }
    if (!queue->inited)
    {
        DBG_ERR(750, "Param Err\n");
        return NULL;
    }
    if (status == E_MI_SHADOW_BUF_MIN && !pBufConf && !pBufInfo)
    {
        DBG_ERR(751, "Param Err\n");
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
    MI_S32 count = 0;
    MI_SHADOW_IMPL_BufInfoQueueStl_t *tstl = NULL;

    if (!queue)
    {
        DBG_ERR(778, "Param Err\n");
        return MI_ERR_SHADOW_FAILED;
    }
    if (!queue->inited)
    {
        DBG_ERR(779, "Param Err\n");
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
        DBG_ERR(805, "MI SHADOW Not Init\n");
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

    if (CamOsConditionTimedWait(&pstDevInfo->stWaitCallback, pstDevInfo->bReceiveEvent, min((MI_U32)u32TimeOutMs, 1000U)) == CAM_OS_TIMEOUT)
    {
        *peCallbackEvent = E_MI_SHADOW_CALLBACK_EVENT_TIMEOUT;
        s32Ret = E_MI_SHADOW_CALLBACK_EVENT_TIMEOUT;
        goto EXIT;
    }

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
                if (pstDevInfo->eLastCallbackEvent < E_MI_SHADOW_CALLBACK_EVENT_BINDMAX)
                {
                    *pstChnCurryPort = pstDevInfo->stOnCbChnCurryPort;
                    *pstChnPeerPort = pstDevInfo->stOnCbChnPeerPort;
                }
                else if (pstDevInfo->eLastCallbackEvent >= E_MI_SHADOW_CALLBACK_EVENT_DUMPMAX
                         && pstDevInfo->eLastCallbackEvent < E_MI_SHADOW_CALLBACK_EVENT_CMDMAX)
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

    pstDevInfo->bReceiveEvent = 1;
    CamOsConditionWakeUpAll(&pstDevInfo->stWaitCallback);

    if (eCallbackEvent != E_MI_SHADOW_CALLBACK_EVENT_EXIT)
    {
        CamOsConditionTimedWait(&pstDevInfo->stWaitCallbackResult, pstDevInfo->bResultEvent, 100);
        if (!pstDevInfo->bResultEvent)
        {
            pstDevInfo->s32CallbackResult = MI_ERR_SHADOW_FAILED;
        }
        pstDevInfo->bResultEvent = 0;
    }
    else
    {
        pstDevInfo->s32CallbackResult = MI_SUCCESS;
    }

    return pstDevInfo->s32CallbackResult;
}

void MI_SHADOW_IMPL_SetCallbackResult(MI_HANDLE hShadow, MI_S32 s32CallbackResult)
{
    MI_SHADOW_IMPL_DevInfo_t *p = NULL, *n = NULL;
    MI_SHADOW_IMPL_DevInfo_t *pstDevInfo = NULL;

    if (!g_stDevMgr.bInit)
    {
        DBG_ERR(953, "MI SHADOW Not Init\n");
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
                pstDevInfo->bResultEvent = 1;
                pstDevInfo->s32CallbackResult = s32CallbackResult;
                CamOsConditionWakeUpAll(&pstDevInfo->stWaitCallbackResult);
                break;
            }
        }
    }
    MI_SHADOW_IMPL_DevInfoReadUnlock();
}

static inline MI_SHADOW_IMPL_DevInfo_t *_MI_SHADOW_IMPL_GetDevInfo(MI_HANDLE hShadow)
{
    MI_SHADOW_IMPL_DevInfo_t *p = NULL, *n = NULL;
    MI_SHADOW_IMPL_DevInfo_t *pstDevInfo = NULL;

    if (!g_stDevMgr.bInit)
    {
        DBG_ERR(985, "MI SHADOW Not Init\n");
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
            DBG_ERR(1017, "Cannot find DevInfo\n");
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
        DBG_ERR(1024, "Param Err\n");
        s32Ret = MI_ERR_SHADOW_ILLEGAL_PARAM;
        goto EXIT;
    }

    pstChnRes = pstDevInfo->pstChnRes;
    if (bChn)
    {
        if (bEnable)
        {
            s32Ret = mi_sys_EnableChannel((MI_SYS_DRV_HANDLE)hShadow, u32ChnId);
        }
        else
        {
            if (_MI_SHADOW_IMPL_BufQueueReset(hShadow, &pstChnRes[u32ChnId].InputBufQ) != 0
                || _MI_SHADOW_IMPL_BufQueueReset(hShadow, &pstChnRes[u32ChnId].OutputBufQ) != 0)
            {
                goto BUSY;
            }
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
            if (_MI_SHADOW_IMPL_BufQueueReset(hShadow, &pstChnRes[u32ChnId].InputBufQ) != 0)
            {
                goto BUSY;
            }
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
            if (_MI_SHADOW_IMPL_BufQueueReset(hShadow, &pstChnRes[u32ChnId].OutputBufQ) != 0)
            {
                goto BUSY;
            }
            s32Ret = mi_sys_DisableOutputPort((MI_SYS_DRV_HANDLE)hShadow, u32ChnId, 0, u32PortId);
        }
    }
    goto EXIT;

BUSY:
    mi_sys_NotifyWakeupISREvent((MI_SYS_DRV_HANDLE)hShadow, 0);
    s32Ret = MI_ERR_SHADOW_BUSY;
EXIT:
    MI_SHADOW_IMPL_DevInfoReadUnlock();

    return s32Ret;
}

static MI_S32 _MI_SHADOW_IMPL_OnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort, mi_sys_BindChnPort_t *pstChnPeerOutputPort, mi_sys_BindSetting_t *pstBindSetting, void *pUsrData)
{
    MI_SHADOW_IMPL_DevInfo_t *pstDevInfo = (MI_SHADOW_IMPL_DevInfo_t *)pUsrData;

    return MI_SHADOW_IMPL_SetWakeUpDevCallback(pstDevInfo, E_MI_SHADOW_CALLBACK_EVENT_ONBINDINPUTPORT, pstChnCurInputPort, pstChnPeerOutputPort, 0,
                                                NULL);
}

static MI_S32 _MI_SHADOW_IMPL_OnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort, mi_sys_BindChnPort_t *pstChnPeerInputPort, mi_sys_BindSetting_t *pstBindSetting, void *pUsrData)
{
    MI_SHADOW_IMPL_DevInfo_t *pstDevInfo = (MI_SHADOW_IMPL_DevInfo_t *)pUsrData;

    return MI_SHADOW_IMPL_SetWakeUpDevCallback(pstDevInfo, E_MI_SHADOW_CALLBACK_EVENT_ONBINDOUTPUTPORT, pstChnCurOutputPort, pstChnPeerInputPort, 0,
                                                NULL);
}

static MI_S32 _MI_SHADOW_IMPL_OnUnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort, mi_sys_BindChnPort_t *pstChnPeerOutputPort, void *pUsrData)
{
    MI_SHADOW_IMPL_DevInfo_t *pstDevInfo = (MI_SHADOW_IMPL_DevInfo_t *)pUsrData;

    return MI_SHADOW_IMPL_SetWakeUpDevCallback(pstDevInfo, E_MI_SHADOW_CALLBACK_EVENT_ONUNBINDINPUTPORT, pstChnCurInputPort, pstChnPeerOutputPort,
                                                0, NULL);
}

static MI_S32 _MI_SHADOW_IMPL_OnUnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort, mi_sys_BindChnPort_t *pstChnPeerInputPort, void *pUsrData)
{
    MI_SHADOW_IMPL_DevInfo_t *pstDevInfo = (MI_SHADOW_IMPL_DevInfo_t *)pUsrData;

    return MI_SHADOW_IMPL_SetWakeUpDevCallback(pstDevInfo, E_MI_SHADOW_CALLBACK_EVENT_ONUNBINDOUTPUTPORT, pstChnCurOutputPort, pstChnPeerInputPort,
                                                0, NULL);
}

static inline MI_SYS_BufInfo_t *_MI_SHADOW_IMPL_GetSysBufInfo(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_SYS_BUF_HANDLE hBufHandle, MI_BOOL bFlushCache)
{
    MI_SYS_BufInfo_t *pstBufInfo = NULL;
    void *phMapToUserBuf = NULL;

    CamOsTsemDown(&g_stDevMgr.idr_mutex);
    phMapToUserBuf = CamOsIdrFind(&g_stDevMgr.buf_info_idr, hBufHandle);
    if (!phMapToUserBuf)
    {
        CamOsTsemUp(&g_stDevMgr.idr_mutex);
        return NULL;
    }
    CamOsIdrRemove(&g_stDevMgr.buf_info_idr, hBufHandle);
    CamOsTsemUp(&g_stDevMgr.idr_mutex);

    if (mi_sys_UnmapBufToMultiUserVirAddr(miSysDrvHandle, phMapToUserBuf, &pstBufInfo, bFlushCache) != MI_SUCCESS)
    {
        DBG_ERR(1183, "Can't Find Unmap Buf To User\n");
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
        DBG_ERR(1215, "Cannot find DevInfo\n");
        goto UNLOCK;
    }
    if (u32ChnId >= pstDevInfo->u32DevChnNum)
    {
        DBG_ERR(1220, "Param Err\n");
        s32Ret = MI_ERR_SHADOW_ILLEGAL_PARAM;
        goto UNLOCK;
    }

    pstChnRes = &pstDevInfo->pstChnRes[u32ChnId];
    if (!phBufHandle || !pstBufInfo)
    {
        DBG_ERR(1226, "phBufHandle:%px, pstBufInfo:%px\n", phBufHandle, pstBufInfo);
        goto UNLOCK;
    }

    if (!pstChnRes->bChnEnable)
    {
        DBG_ERR(1233, "Chn[%d] is no enable\n", u32ChnId);
        goto UNLOCK;
    }

    bGetOutputPortBuf = pstBufConfig ? TRUE : FALSE;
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
            DBG_ERR(1265, "Cannot Get Prepared Buf\n");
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
            if (_MI_SHADOW_IMPL_BufQueueSetStl(pstShaDowQueue, Stl, E_MI_SHADOW_BUF_CONFIGED, pstBufConfig, NULL) != MI_SUCCESS)
            {
                DBG_ERR(1281, "Failed to queue Out Configed Buf\n");
            }
        }
    }

    if (!pstSysBufInfo)
    {
        mi_sys_NotifyWakeupISREvent((MI_SYS_DRV_HANDLE)hShadow, 0);
        s32Ret = MI_ERR_SHADOW_CHN_NO_CONTENT;
        goto EXIT;
    }

    if (!bGetOutputPortBuf && pstSysBufInfo->eBufType != E_MI_SYS_BUFDATA_FRAME)
    {
        DBG_ERR(1296, "Buf type is not FRAME!\n");
        goto DONE_STL;
    }

    s32Ret = mi_sys_MmapBufToMultiUserVirAddr((MI_SYS_DRV_HANDLE)hShadow, pstSysBufInfo, &phMapToUserBuf, TRUE, TRUE);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(1304, "Failed to Mmap Buf, Chn[%u], phy[0x%llx] size[%u]\n", u32ChnId, pstSysBufInfo->stRawData.phyAddr,
                pstSysBufInfo->stRawData.u32BufSize);
        goto DONE_STL;
    }

    CamOsTsemDown(&g_stDevMgr.idr_mutex);
    if (bGetOutputPortBuf)
    {
        *phBufHandle = CamOsIdrAlloc(&g_stDevMgr.buf_info_idr, phMapToUserBuf, 0x400, 0x7ff);
    }
    else
    {
        *phBufHandle = CamOsIdrAlloc(&g_stDevMgr.buf_info_idr, phMapToUserBuf, 0x40, 0x3ff);
    }
    Stl->hCurrBufHandle = *phBufHandle;
    CamOsTsemUp(&g_stDevMgr.idr_mutex);
    if ((MI_S32)*phBufHandle < 0)
    {
        DBG_ERR(1330, "Failed to alloc buf handle\n");
        Stl->hCurrBufHandle = 0;
        mi_sys_UnmapBufToMultiUserVirAddr((MI_SYS_DRV_HANDLE)hShadow, phMapToUserBuf, &pstSysBufInfo, TRUE);
        goto DONE_STL;
    }

    memcpy(pstBufInfo, pstSysBufInfo, sizeof(MI_SYS_BufInfo_t));
    if (_MI_SHADOW_IMPL_BufQueueSetStl(pstShaDowQueue, Stl, E_MI_SHADOW_BUF_USING, NULL, NULL) != MI_SUCCESS)
    {
        DBG_ERR(1340, "Faild to Set Buf status to Using\n");
    }
    s32Ret = MI_SUCCESS;
    goto EXIT;

DONE_STL:
    memset(pstBufInfo, 0, sizeof(MI_SYS_BufInfo_t));
    *phBufHandle = 0;
    if (_MI_SHADOW_IMPL_BufQueueSetStl(pstShaDowQueue, Stl, E_MI_SHADOW_BUF_DONE, NULL, NULL) != MI_SUCCESS)
    {
        DBG_ERR(1350, "Faild to Set Buf status to Done\n");
    }
    s32Ret = MI_ERR_SHADOW_FAILED;
    DBG_ERR(1352, "Done This Stl For Unexpected Err, ret: %d\n", s32Ret);

EXIT:
    CamOsMutexUnlock(&g_miShadowChangeStatusMute);
UNLOCK:
    MI_SHADOW_IMPL_DevInfoReadUnlock();
    if (s32Ret != MI_SUCCESS && s32Ret != MI_ERR_SHADOW_CHN_NO_CONTENT)
    {
        DBG_ERR(1359, "Ret[0x0%x]\n", s32Ret);
    }

    return s32Ret;
}

static inline char *_MI_SHADOW_IMPL_ParaseShadowBufStatus(MI_SHADOW_IMPL_BufStatus_e status)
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

    if (!pDumpBuf)
    {
        return MI_ERR_SHADOW_NULL_PTR;
    }

    MI_SHADOW_IMPL_DevInfoReadLock();
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(p, n, &g_stDevMgr.listDevInfoHead, list)
    {
        if (p)
        {
            if (p->hShadow == hShadow)
            {
                pstDevInfo = p;
                MI_SHADOW_BUGON(1405, !pstDevInfo->pDumpBuf);
                CamOsCopyFromUpperLayer(pstDevInfo->pDumpBuf, pDumpBuf, MI_SHADOW_DUMP_BUFFER_SIZE);
                pstDevInfo->pDumpBuf[MI_SHADOW_DUMP_BUFFER_SIZE - 1] = '\0';
            }
        }
    }
    MI_SHADOW_IMPL_DevInfoReadUnlock();

    return MI_SUCCESS;
}

inline MI_S32 MI_SHADOW_IMPL_OnDumpDevAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_SHADOW_IMPL_DevInfo_t *pstDevInfo = (MI_SHADOW_IMPL_DevInfo_t *)pUsrData;

    MI_SHADOW_IMPL_SetWakeUpDevCallback(pstDevInfo, E_MI_SHADOW_CALLBACK_EVENT_ON_DUMP_DEVATTR, NULL, NULL, 0, NULL);
    MI_SHADOW_BUGON(1423, !pstDevInfo->pDumpBuf);
    handle.OnPrintOut(handle, "%s", (char *)pstDevInfo->pDumpBuf);

    return MI_SUCCESS;
}

MI_S32 MI_SHADOW_IMPL_OnDumpChannelAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_SHADOW_IMPL_DevInfo_t *pstDevInfo = (MI_SHADOW_IMPL_DevInfo_t *)pUsrData;

    MI_SHADOW_IMPL_SetWakeUpDevCallback(pstDevInfo, E_MI_SHADOW_CALLBACK_EVENT_ON_DUMP_CHANNELATTR, NULL, NULL, 0, NULL);

    return MI_SUCCESS;
}

MI_S32 MI_SHADOW_IMPL_OnDumpInputPortAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_SHADOW_IMPL_DevInfo_t *pstDevInfo = (MI_SHADOW_IMPL_DevInfo_t *)pUsrData;

    MI_SHADOW_IMPL_SetWakeUpDevCallback(pstDevInfo, E_MI_SHADOW_CALLBACK_EVENT_ON_DUMP_INPUTPORTATTR, NULL, NULL, 0, NULL);

    return MI_SUCCESS;
}

MI_S32 MI_SHADOW_IMPL_OnDumpOutPortAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_SHADOW_IMPL_DevInfo_t *pstDevInfo = (MI_SHADOW_IMPL_DevInfo_t *)pUsrData;

    MI_SHADOW_IMPL_SetWakeUpDevCallback(pstDevInfo, E_MI_SHADOW_CALLBACK_EVENT_ON_DUMP_OUTPUTPORTATTR, NULL, NULL, 0, NULL);

    return MI_SUCCESS;
}

inline MI_S32 MI_SHADOW_IMPL_StrReadLine(MI_U8 *str, MI_U8 *subStr, MI_S32 subStrLen)
{
    MI_S32 rLen = 0;
    MI_S32 ret = 0;
    MI_S32 strLen = 0;

    MI_SHADOW_BUGON(1473, !str);
    MI_SHADOW_BUGON(1474, !subStr);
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

inline MI_S32 MI_SHADOW_IMPL_OnHelp(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_U8 *str = NULL;
    MI_U32 rLen = 0;
    MI_U32 total = 0;
    MI_SHADOW_IMPL_DevInfo_t *pstDevInfo = (MI_SHADOW_IMPL_DevInfo_t *)pUsrData;
    MI_U8 subStr[256];

    memset(subStr, 0, sizeof(subStr));

    MI_SHADOW_IMPL_SetWakeUpDevCallback(pstDevInfo, E_MI_SHADOW_CALLBACK_EVENT_ONHELP, NULL, NULL, 0, NULL);
    MI_SHADOW_BUGON(1508, !pstDevInfo->pDumpBuf);
    str = pstDevInfo->pDumpBuf;

    while ((rLen = MI_SHADOW_IMPL_StrReadLine(str, subStr, sizeof(subStr))) != 0)
    {
        CamOsPrintString((char *)subStr);
        str += rLen;
        total += rLen;
    }

    return MI_SUCCESS;
}

static inline int _MI_SHADOW_IMPL_ShowBufStl(MI_SHADOW_IMPL_DevInfo_t *pstDevInfo)
{
    MI_U32 u32DevChnNum = 0;
    MI_U32 i = 0;
    MI_U32 j = 0;
    MI_SHADOW_IMPL_ChnRes_t *pstChnRes = NULL;
    MI_SHADOW_IMPL_PortBufResQueue_t *q = NULL;

    MI_SHADOW_BUGON(1528, !pstDevInfo);
    u32DevChnNum = pstDevInfo->u32DevChnNum;

    CamOsPrintf("--------------------- %s %d dump stl -----------------------\n", __FUNCTION__, 1531);
    for (i = 0; i < u32DevChnNum; i++)
    {
        pstChnRes = &pstDevInfo->pstChnRes[i];
        if (!pstChnRes->bChnEnable)
        {
            continue;
        }
        CamOsPrintf("\nChannel[%d] Queue List >>>>\n", i);

        q = &pstChnRes->InputBufQ;
        MI_SHADOW_BUGON(1539, !q);
        CamOsTsemDown(&q->semLock);
        CamOsPrintf(" %6s %5s %5s %8s %8s %6s\n", "Queue", "ChnId", "index", "status", "bufinfo", "inlist");
        for (j = 0; j < q->total_buf_cout; j++)
        {
            CamOsPrintf(" %6s %5d %5d %8s %8p %6s\n", "Input", i, j, _MI_SHADOW_IMPL_ParaseShadowBufStatus(q->stl_list[j].status), q->stl_list[j].pCurrBufInfo,
                        CAM_OS_LIST_EMPTY(&q->stl_list[j].list) ? "no" : "yes");
        }
        CamOsTsemUp(&q->semLock);

        q = &pstChnRes->OutputBufQ;
        MI_SHADOW_BUGON(1550, !q);
        CamOsTsemDown(&q->semLock);
        for (j = 0; j < q->total_buf_cout; j++)
        {
            CamOsPrintf(" %6s %5d %5d %8s %8p %6s\n", "Output", i, j, _MI_SHADOW_IMPL_ParaseShadowBufStatus(q->stl_list[j].status), q->stl_list[j].pCurrBufInfo,
                        CAM_OS_LIST_EMPTY(&q->stl_list[j].list) ? "no" : "yes");
        }
        CamOsTsemUp(&q->semLock);
    }
    CamOsPrintf("--------------------- %s %d dump end -----------------------\n", __FUNCTION__, 1560);

    return 0;
}

MI_S32 MI_SHADOW_IMPL_SetTraceLevel(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_SHADOW_IMPL_DevInfo_t *pstDevInfo = (MI_SHADOW_IMPL_DevInfo_t *)pUsrData;
    MI_S32 trace = 0;
    MI_S32 mode = 0;

    CamOsPrintf(" MI_SHADOW_IMPL_SetTraceLevel pstDevInfo:[0x%px]\n", pstDevInfo);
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

    CamOsPrintf("MI_SHADOW_IMPL_SetTraceLevel Dev[%d] level[%d] mode[%d]\n", pstDevInfo->u32DevId, pstDevInfo->trace_level, pstDevInfo->trace_mode);

    return MI_SUCCESS;
}

MI_S32 MI_SHADOW_IMPL_CmdDebugLevel(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_SHADOW_IMPL_DevInfo_t *pstDevInfo = (MI_SHADOW_IMPL_DevInfo_t *)pUsrData;

    return MI_SHADOW_IMPL_SetWakeUpDevCallback(pstDevInfo, E_MI_SHADOW_CALLBACK_EVENT_CMDDEBUGLEVEL, NULL, NULL, argc, argv);
}

MI_S32 MI_SHADOW_IMPL_CmdCheckPoint(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_SHADOW_IMPL_DevInfo_t *pstDevInfo = (MI_SHADOW_IMPL_DevInfo_t *)pUsrData;

    return MI_SHADOW_IMPL_SetWakeUpDevCallback(pstDevInfo, E_MI_SHADOW_CALLBACK_EVENT_CMDCHECKPOINT, NULL, NULL, argc, argv);
}

MI_S32 MI_SHADOW_IMPL_CmdSelfChecking(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_SHADOW_IMPL_DevInfo_t *pstDevInfo = (MI_SHADOW_IMPL_DevInfo_t *)pUsrData;

    return MI_SHADOW_IMPL_SetWakeUpDevCallback(pstDevInfo, E_MI_SHADOW_CALLBACK_EVENT_CMDSELFCHECKING, NULL, NULL, argc, argv);
}

MI_S32 MI_SHADOW_IMPL_CmdWorkModeEnable(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_SHADOW_IMPL_DevInfo_t *pstDevInfo = (MI_SHADOW_IMPL_DevInfo_t *)pUsrData;

    return MI_SHADOW_IMPL_SetWakeUpDevCallback(pstDevInfo, E_MI_SHADOW_CALLBACK_EVENT_CMDWORKMODEENABLE, NULL, NULL, argc, argv);
}

MI_S32 MI_SHADOW_IMPL_CmdChnEnable(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_SHADOW_IMPL_DevInfo_t *pstDevInfo = (MI_SHADOW_IMPL_DevInfo_t *)pUsrData;

    return MI_SHADOW_IMPL_SetWakeUpDevCallback(pstDevInfo, E_MI_SHADOW_CALLBACK_EVENT_CMDCHNENABLE, NULL, NULL, argc, argv);
}

MI_S32 MI_SHADOW_IMPL_CmdDumpAllEnable(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_SHADOW_IMPL_DevInfo_t *pstDevInfo = (MI_SHADOW_IMPL_DevInfo_t *)pUsrData;

    return MI_SHADOW_IMPL_SetWakeUpDevCallback(pstDevInfo, E_MI_SHADOW_CALLBACK_EVENT_CMDDUMPALLENABLE, NULL, NULL, argc, argv);
}

MI_S32 MI_SHADOW_IMPL_CmdDumpImage(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_SHADOW_IMPL_DevInfo_t *pstDevInfo = (MI_SHADOW_IMPL_DevInfo_t *)pUsrData;

    return MI_SHADOW_IMPL_SetWakeUpDevCallback(pstDevInfo, E_MI_SHADOW_CALLBACK_EVENT_CMDDUMPIMAGE, NULL, NULL, argc, argv);
}

static MI_ModuleDev_Proc_DbgFsCmd_t g_astShadowDbgFsCmds[8] = {
    {"trace", MI_SHADOW_IMPL_SetTraceLevel},
    {"log_level", MI_SHADOW_IMPL_CmdDebugLevel},
    {"sem_check", MI_SHADOW_IMPL_CmdCheckPoint},
    {"auto_check", MI_SHADOW_IMPL_CmdSelfChecking},
    {"en_workmode", MI_SHADOW_IMPL_CmdWorkModeEnable},
    {"en_chn", MI_SHADOW_IMPL_CmdChnEnable},
    {"dump_all", MI_SHADOW_IMPL_CmdDumpAllEnable},
    {"dump_image", MI_SHADOW_IMPL_CmdDumpImage},
};

static MI_S32 MI_SHADOW_IMPL_OnExecCmd(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_U32 i = 0;

    for (i = 0; i < sizeof(g_astShadowDbgFsCmds) / sizeof(g_astShadowDbgFsCmds[0]); i++)
    {
        if (g_astShadowDbgFsCmds[i].fpExecCmd && strcmp((char *)argv[0], g_astShadowDbgFsCmds[i].pu8Cmd) == 0)
        {
            g_astShadowDbgFsCmds[i].fpExecCmd(handle, u32DevId, argc, argv, pUsrData);
        }
    }

    return MI_SUCCESS;
}

void MI_SHADOW_IMPL_Init(void)
{
    DBG_API_ENTER(1730, "");

    if (g_stDevMgr.bInit)
    {
        DBG_ERR(1733, "MI SHADOW is Already Initted\n");
        return;
    }

    memset(&g_stDevMgr, 0, sizeof(g_stDevMgr));
    CAM_OS_INIT_LIST_HEAD(&g_stDevMgr.listDevInfoHead);
    CamOsIdrInitEx(&g_stDevMgr.buf_info_idr, 0x800);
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
        DBG_ERR(1753, "MI SHADOW Not Init\n");
        return;
    }

    CamOsPrintf("%s %d\n", __FUNCTION__, 1756);
    DBG_API_ENTER(1757, "");
    MI_SHADOW_IMPL_DevInfoWriteLock();
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(p, n, &g_stDevMgr.listDevInfoHead, list)
    {
        pstDevInfo = p;
        CAM_OS_LIST_DEL(&pstDevInfo->list);
        MI_SHADOW_IMPL_DevInfoWriteUnlock();
        if (pstDevInfo)
        {
            _MI_SHADOW_IMPL_UnRegisterDev(pstDevInfo);
        }
        MI_SHADOW_IMPL_DevInfoWriteLock();
    }
    MI_SHADOW_IMPL_DevInfoWriteUnlock();

    CamOsTsemDeinit(&g_stDevMgr.idr_mutex);
    CamOsIdrDestroy(&g_stDevMgr.buf_info_idr);
    CamOsRwsemDeinit(&g_stDevMgr.rw_sem);
    CamOsMutexDestroy(&g_miShadowChangeStatusMute);
    g_stDevMgr.bInit = FALSE;
}

static mi_sys_TaskPrepareRes_e _MI_SHADOW_IMPL_OnPreProcessInputTask(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnTaskOutBufConfig_t *pstBufConfig, void *pUsrData)
{
    MI_SHADOW_IMPL_DevInfo_t *pstDevInfo = (MI_SHADOW_IMPL_DevInfo_t *)pUsrData;
    MI_U32 u32ChnId = 0;
    MI_S32 s32Ret = E_MI_SYS_TASK_PREPARE_DROP;
    MI_SHADOW_IMPL_ChnRes_t *pstChnRes = NULL;
    MI_SHADOW_IMPL_PortBufResQueue_t *InputBufQ = NULL;

    MI_SHADOW_BUGON(1801, !pstInputTask);
    MI_SHADOW_BUGON(1802, !pstBufConfig);
    MI_SHADOW_BUGON(1803, !pUsrData);

    MI_SHADOW_IMPL_DevInfoReadLock();
    if (!_MI_SHADOW_IMPL_CheckDevExist(pstDevInfo))
    {
        s32Ret = E_MI_SYS_TASK_PREPARE_DROP;
        goto EXIT;
    }

    u32ChnId = pstInputTask->u32ChnId;
    pstChnRes = &pstDevInfo->pstChnRes[u32ChnId];
    MI_SHADOW_BUGON(1815, !pstDevInfo->pstChnRes);
    MI_SHADOW_BUGON(1816, !pstChnRes);

    if (!pstChnRes->bChnEnable)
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

    return s32Ret;
}

static mi_sys_TaskStatus_e _MI_SHADOW_IMPL_EnqueueInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    MI_SHADOW_IMPL_DevInfo_t *pstDevInfo = (MI_SHADOW_IMPL_DevInfo_t *)pUsrData;
    MI_U32 u32ChnId = 0;
    MI_S32 s32Ret = E_MI_SYS_TASK_DROP;
    MI_SHADOW_IMPL_ChnRes_t *pstChnRes = NULL;
    MI_SHADOW_IMPL_PortBufResQueue_t *InputBufQ = NULL;
    MI_SHADOW_IMPL_BufInfoQueueStl_t *pStl = NULL;

    MI_SHADOW_BUGON(1860, !pstInputTask);
    MI_SHADOW_BUGON(1861, !pUsrData);

    MI_SHADOW_IMPL_DevInfoReadLock();
    if (!_MI_SHADOW_IMPL_CheckDevExist(pstDevInfo))
    {
        s32Ret = E_MI_SYS_TASK_DROP;
        goto UNLOCK;
    }

    u32ChnId = pstInputTask->u32ChnId;
    pstChnRes = &pstDevInfo->pstChnRes[u32ChnId];

    if (!pstChnRes->bChnEnable)
    {
        s32Ret = E_MI_SYS_TASK_DROP;
        goto UNLOCK;
    }

    if (!pstInputTask->pastInputPortBufInfo[0])
    {
        DBG_ERR(1885, "Chn[%u] Invalid Input buffer, skip input frame\n", u32ChnId);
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
            DBG_WRN(1897, "Failed to queue prepared\n");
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

    return s32Ret;
}

static MI_S32 _MI_SHADOW_IMPL_BarrierInputTask(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    return MI_SUCCESS;
}

static mi_sys_TaskStatus_e _MI_SHADOW_IMPL_CheckInputTaskStatus(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, MI_U32 u32MillsecAfterTaskEnqueued, void *pUsrData)
{
    MI_SHADOW_IMPL_DevInfo_t *pstDevInfo = (MI_SHADOW_IMPL_DevInfo_t *)pUsrData;
    MI_U32 u32ChnId = 0;
    MI_S32 s32Ret = E_MI_SYS_TASK_DROP;
    MI_SHADOW_IMPL_ChnRes_t *pstChnRes = NULL;
    MI_SHADOW_IMPL_PortBufResQueue_t *InputBufQ = NULL;
    MI_SHADOW_IMPL_BufStatus_e status = E_MI_SHADOW_BUF_MAX;

    MI_SHADOW_BUGON(1943, !pstInputTask);
    MI_SHADOW_BUGON(1944, !pUsrData);

    MI_SHADOW_IMPL_DevInfoReadLock();
    if (!_MI_SHADOW_IMPL_CheckDevExist(pstDevInfo))
    {
        s32Ret = E_MI_SYS_TASK_DROP;
        goto EXIT;
    }

    u32ChnId = pstInputTask->u32ChnId;
    pstChnRes = &pstDevInfo->pstChnRes[u32ChnId];
    MI_SHADOW_BUGON(1956, !pstInputTask->pastInputPortBufInfo[0]);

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

    return s32Ret;
}

static mi_sys_TaskStatus_e _MI_SHADOW_IMPL_DequeueInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, void *pUsrData)
{
    MI_SHADOW_IMPL_DevInfo_t *pstDevInfo = (MI_SHADOW_IMPL_DevInfo_t *)pUsrData;
    MI_S32 s32Ret = E_MI_SYS_TASK_DROP;
    MI_U32 u32ChnId = 0;
    MI_SHADOW_IMPL_ChnRes_t *pstChnRes = NULL;
    MI_SHADOW_IMPL_PortBufResQueue_t *InputBufQ = NULL;
    MI_SHADOW_IMPL_BufInfoQueueStl_t *pStl = NULL;

    MI_SHADOW_BUGON(2000, !pstInputTask);
    MI_SHADOW_BUGON(2001, !pUsrData);

    MI_SHADOW_IMPL_DevInfoReadLock();
    if (!_MI_SHADOW_IMPL_CheckDevExist(pstDevInfo))
    {
        s32Ret = E_MI_SYS_TASK_DROP;
        goto EXIT;
    }

    u32ChnId = pstInputTask->u32ChnId;
    pstChnRes = &pstDevInfo->pstChnRes[u32ChnId];
    InputBufQ = &pstChnRes->InputBufQ;
    MI_SHADOW_BUGON(2015, !pstInputTask->pastInputPortBufInfo[0]);

    pStl = _MI_SHADOW_IMPL_BufQueueGetStl(InputBufQ, E_MI_SHADOW_BUF_MIN, NULL, pstInputTask->pastInputPortBufInfo[0]);
    if (!pStl)
    {
        DBG_ERR(2038, "lost the Stl\n");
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
    _MI_SHADOW_IMPL_BufQueueSetStl(InputBufQ, pStl, E_MI_SHADOW_BUF_UNCONFIG, NULL, NULL);

EXIT:
    MI_SHADOW_IMPL_DevInfoReadUnlock();

    return s32Ret;
}

static inline int _MI_SHADOW_IMPL_GetBufConfSize(const MI_SYS_BufConf_t bufConf)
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

static inline int _MI_SHADOW_IMPL_GetBufInfoSize(const MI_SYS_BufInfo_t bufInfo)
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

static mi_sys_TaskStatus_e _MI_SHADOW_IMPL_EnqueueAsyncOutputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    MI_SHADOW_IMPL_DevInfo_t *pstDevInfo = (MI_SHADOW_IMPL_DevInfo_t *)pUsrData;
    MI_U32 u32ChnId = 0;
    MI_S32 s32Ret = E_MI_SYS_TASK_DROP;
    MI_S32 s32BufConfSize = 0;
    MI_S32 s32BufInfoSize = 0;
    MI_SHADOW_IMPL_ChnRes_t *pstChnRes = NULL;
    MI_SHADOW_IMPL_PortBufResQueue_t *OutputBufQ = NULL;
    MI_SHADOW_IMPL_BufInfoQueueStl_t *pStl = NULL;

    MI_SHADOW_BUGON(2093, !pstOutputTask);
    MI_SHADOW_BUGON(2094, !pUsrData);

    MI_SHADOW_IMPL_DevInfoReadLock();
    if (!_MI_SHADOW_IMPL_CheckDevExist(pstDevInfo))
    {
        s32Ret = E_MI_SYS_TASK_DROP;
        goto UNLOCK;
    }

    u32ChnId = pstOutputTask->u32ChnId;
    pstChnRes = &pstDevInfo->pstChnRes[u32ChnId];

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
            DBG_ERR(2122, "[%s:%d] pastOutputPortBufInfo.\n", __FUNCTION__, 2122);
            _MI_SHADOW_IMPL_BufQueueResetStl(OutputBufQ, pStl);
            s32Ret = E_MI_SYS_TASK_DROP;
            goto EXIT;
        }

        s32BufConfSize = _MI_SHADOW_IMPL_GetBufConfSize(pStl->currBufConf);
        s32BufInfoSize = _MI_SHADOW_IMPL_GetBufInfoSize(*pstOutputTask->pastOutputPortBufInfo[0]);
        if (s32BufInfoSize != s32BufConfSize)
        {
            DBG_ERR(2132, "Drop Stl For Unsutiable BufSize, conf[%d] Buf[%d]\n", s32BufConfSize, s32BufInfoSize);
            _MI_SHADOW_IMPL_BufQueueResetStl(OutputBufQ, pStl);
            s32Ret = E_MI_SYS_TASK_DROP;
            goto EXIT;
        }

        _MI_SHADOW_IMPL_BufQueueSetStl(OutputBufQ, pStl, E_MI_SHADOW_BUF_PREPARED, NULL, pstOutputTask->pastOutputPortBufInfo[0]);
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
            DBG_ERR(2149, "[%s:%d] pastOutputPortBufInfo.\n", __FUNCTION__, 2149);
            s32Ret = E_MI_SYS_TASK_DROP;
        }
    }

EXIT:
    CamOsMutexUnlock(&g_miShadowChangeStatusMute);
UNLOCK:
    MI_SHADOW_IMPL_DevInfoReadUnlock();

    return s32Ret;
}

static mi_sys_TaskStatus_e _MI_SHADOW_IMPL_DequeueOutputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    MI_SHADOW_IMPL_DevInfo_t *pstDevInfo = (MI_SHADOW_IMPL_DevInfo_t *)pUsrData;
    MI_S32 s32Ret = E_MI_SYS_TASK_DROP;
    MI_U32 u32ChnId = 0;
    MI_SHADOW_IMPL_ChnRes_t *pstChnRes = NULL;
    MI_SHADOW_IMPL_PortBufResQueue_t *OutputBufQ = NULL;
    MI_SHADOW_IMPL_BufInfoQueueStl_t *pStl = NULL;

    MI_SHADOW_BUGON(2179, !pstOutputTask);
    MI_SHADOW_BUGON(2180, !pUsrData);

    MI_SHADOW_IMPL_DevInfoReadLock();
    if (!_MI_SHADOW_IMPL_CheckDevExist(pstDevInfo))
    {
        s32Ret = E_MI_SYS_TASK_DROP;
        goto EXIT;
    }

    u32ChnId = pstOutputTask->u32ChnId;
    pstChnRes = &pstDevInfo->pstChnRes[u32ChnId];
    OutputBufQ = &pstChnRes->OutputBufQ;
    MI_SHADOW_BUGON(2194, !pstOutputTask->pastOutputPortBufInfo[0]);

    pStl = _MI_SHADOW_IMPL_BufQueueGetStl(OutputBufQ, E_MI_SHADOW_BUF_MIN, NULL, pstOutputTask->pastOutputPortBufInfo[0]);
    if (!pStl)
    {
        DBG_ERR(2215, "lost the Stl\n");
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
    _MI_SHADOW_IMPL_BufQueueSetStl(OutputBufQ, pStl, E_MI_SHADOW_BUF_UNCONFIG, NULL, NULL);

EXIT:
    MI_SHADOW_IMPL_DevInfoReadUnlock();

    return s32Ret;
}

static mi_sys_TaskStatus_e _MI_SHADOW_IMPL_CheckOutputTaskStatus(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_U32 u32MillsecAfterTaskEnqueued, void *pUsrData)
{
    MI_SHADOW_IMPL_DevInfo_t *pstDevInfo = (MI_SHADOW_IMPL_DevInfo_t *)pUsrData;
    MI_U32 u32ChnId = 0;
    MI_S32 s32Ret = E_MI_SYS_TASK_DROP;
    MI_SHADOW_IMPL_ChnRes_t *pstChnRes = NULL;
    MI_SHADOW_IMPL_PortBufResQueue_t *OutputBufQ = NULL;
    MI_SHADOW_IMPL_BufStatus_e status = E_MI_SHADOW_BUF_MAX;

    MI_SHADOW_BUGON(2241, !pstOutputTask);
    MI_SHADOW_BUGON(2242, !pUsrData);

    MI_SHADOW_IMPL_DevInfoReadLock();
    if (!_MI_SHADOW_IMPL_CheckDevExist(pstDevInfo))
    {
        s32Ret = E_MI_SYS_TASK_DROP;
        goto EXIT;
    }

    u32ChnId = pstOutputTask->u32ChnId;
    pstChnRes = &pstDevInfo->pstChnRes[u32ChnId];
    MI_SHADOW_BUGON(2255, !pstOutputTask->pastOutputPortBufInfo[0]);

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

    return s32Ret;
}

static MI_S32 _MI_SHADOW_IMPL_OnPollingAsyncOutputTaskConfig(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnTaskOutBufConfig_t *pstOutBufConfig, MI_U32 u32TimeoutMs, void *pUsrData)
{
    MI_S32 s32Ret = MI_ERR_SHADOW_CHN_NO_CONTENT;
    MI_U32 u32ChnId = 0;
    MI_U32 u32PortId = 0;
    MI_SHADOW_IMPL_ChnRes_t *pstChnRes = NULL;
    MI_SHADOW_IMPL_PortBufResQueue_t *OutputBufQ = NULL;
    MI_SHADOW_IMPL_DevInfo_t *pstDevInfo = (MI_SHADOW_IMPL_DevInfo_t *)pUsrData;
    MI_SHADOW_IMPL_BufInfoQueueStl_t *pStl = NULL;

    MI_SHADOW_BUGON(2301, !pUsrData);
    MI_SHADOW_BUGON(2302, !pstOutBufConfig);

    MI_SHADOW_IMPL_DevInfoReadLock();
    if (!_MI_SHADOW_IMPL_CheckDevExist(pstDevInfo))
    {
        goto UNLOCK;
    }

    u32ChnId = pstOutBufConfig->u32ChnId;
    if (u32ChnId >= pstDevInfo->u32DevChnNum)
    {
        goto UNLOCK;
    }

    pstChnRes = &pstDevInfo->pstChnRes[u32ChnId];
    if (!pstChnRes->bChnEnable)
    {
        goto UNLOCK;
    }

    OutputBufQ = &pstChnRes->OutputBufQ;
    CamOsMutexLock(&g_miShadowChangeStatusMute);
    if (_MI_SHADOW_IMPL_BufQueueGetStlNum(OutputBufQ, E_MI_SHADOW_BUF_POLLING) != 0)
    {
        pStl = _MI_SHADOW_IMPL_BufQueueGetStl(OutputBufQ, E_MI_SHADOW_BUF_POLLING, NULL, NULL);
    }
    else
    {
        if (_MI_SHADOW_IMPL_BufQueueGetStlNum(OutputBufQ, E_MI_SHADOW_BUF_CONFIGED) <= 0)
        {
            goto EXIT;
        }
        pStl = _MI_SHADOW_IMPL_BufQueueGetStl(OutputBufQ, E_MI_SHADOW_BUF_CONFIGED, NULL, NULL);
        if (!pStl)
        {
            goto EXIT;
        }
    }

    pstOutBufConfig->bNeedAllocOutputBuf[u32PortId] = TRUE;
    memcpy(&pstOutBufConfig->astOutputPortPerfBufConfig[u32PortId], &pStl->currBufConf, sizeof(MI_SYS_BufConf_t));
    if (_MI_SHADOW_IMPL_BufQueueSetStl(OutputBufQ, pStl, E_MI_SHADOW_BUF_POLLING, NULL, NULL) == MI_SUCCESS)
    {
        s32Ret = MI_SUCCESS;
    }

EXIT:
    CamOsMutexUnlock(&g_miShadowChangeStatusMute);
UNLOCK:
    MI_SHADOW_IMPL_DevInfoReadUnlock();

    return s32Ret;
}

static MI_S32 _MI_SHADOW_IMPL_BarrierAsyncOutputTask(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    return MI_SUCCESS;
}

static inline MI_S32 _MI_SHADOW_IMPL_OnGetInputPortBindCapability(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort, mi_sys_BindChnPort_t *pstChnPeerOutputPort, mi_sys_PortBindCaps_t *pstPortBindCaps, void *pUsrData)
{
    MI_SHADOW_BUGON(2392, pstPortBindCaps == NULL);
    pstPortBindCaps->u32ExtSupportedBindMode = E_MI_SYS_BIND_TYPE_FRAME_BASE | E_MI_SYS_BIND_TYPE_REALTIME | E_MI_SYS_BIND_TYPE_HW_RING;

    return MI_SUCCESS;
}

static inline MI_S32 _MI_SHADOW_IMPL_OnGetOutputPortBindCapability(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort, mi_sys_BindChnPort_t *pstChnPeerInputPort, mi_sys_PortBindCaps_t *pstPortBindCaps, void *pUsrData)
{
    MI_SHADOW_BUGON(2407, pstPortBindCaps == NULL);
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
    MI_SHADOW_IMPL_DevInfo_t *pstDevInfo = NULL;
    mi_sys_ModuleDevInfo_t *pstModInfo = NULL;
    mi_sys_ModuleDevProcfsOps_t pstModuleProcfsOps;
    MI_U8 *pDumpBuf = NULL;

    if (!g_stDevMgr.bInit)
    {
        DBG_ERR(2428, "MI SHADOW Not Init\n");
        return MI_ERR_SHADOW_FAILED;
    }
    DBG_API_ENTER(2429, "");
    if (!pstModDevInfo)
    {
        DBG_ERR(2432, "pstModDevInfo Is Null\n");
        return MI_ERR_SHADOW_FAILED;
    }

    if (pstModDevInfo->u32DevChnNum > MI_SHADOW_MAX_CHN_CNT)
    {
        DBG_ERR(2434, "u32DevChnNum %u\n", pstModDevInfo->u32DevChnNum);
        return MI_ERR_SHADOW_ILLEGAL_PARAM;
    }

    pstDevInfo = CamOsMemAlloc(sizeof(MI_SHADOW_IMPL_DevInfo_t));
    if (!pstDevInfo)
    {
        DBG_ERR(2438, "fail to alloc mem\n");
        return MI_ERR_SHADOW_NOMEM;
    }
    MI_SHADOW_IMPL_DevInfoWriteLock();
    memset(pstDevInfo, 0, sizeof(MI_SHADOW_IMPL_DevInfo_t));

    pstDevInfo->pstChnRes = CamOsMemAlloc(sizeof(MI_SHADOW_IMPL_ChnRes_t) * pstModDevInfo->u32DevChnNum);
    if (!pstDevInfo->pstChnRes)
    {
        DBG_ERR(2445, "fail to alloc mem\n");
        s32Ret = MI_ERR_SHADOW_NOMEM;
        goto FAIL;
    }
    memset(pstDevInfo->pstChnRes, 0, sizeof(MI_SHADOW_IMPL_ChnRes_t) * pstModDevInfo->u32DevChnNum);
    pstDevInfo->u32DevChnNum = pstModDevInfo->u32DevChnNum;
    for (i = 0; i < pstModDevInfo->u32DevChnNum; i++)
    {
        if (_MI_SHADOW_IMPL_BufQueueInit(&pstDevInfo->pstChnRes[i].InputBufQ, MI_SHADOW_QUEUE_BUF_CNT) != 0
            || _MI_SHADOW_IMPL_BufQueueInit(&pstDevInfo->pstChnRes[i].OutputBufQ, MI_SHADOW_QUEUE_BUF_CNT) != 0)
        {
            DBG_ERR(2449, "fail to alloc mem\n");
            s32Ret = MI_ERR_SHADOW_NOMEM;
            goto FAIL;
        }
    }

    pstDevInfo->eModuleId = pstModDevInfo->eModuleId;
    pstDevInfo->u32DevId = pstModDevInfo->u32DevId;
    pstDevInfo->u32DevInputPortNum = pstModDevInfo->u32InputPortNum;
    pstDevInfo->u32DevOutputPortNum = pstModDevInfo->u32OutputPortNum;

    pstModInfo = CamOsMemAlloc(sizeof(mi_sys_ModuleDevInfo_t));
    if (!pstModInfo)
    {
        DBG_ERR(2460, "fail to alloc mem\n");
        s32Ret = MI_ERR_SHADOW_NOMEM;
        goto FAIL;
    }
    memset(pstModInfo, 0, sizeof(mi_sys_ModuleDevInfo_t));
    pstModInfo->eModuleId = pstModDevInfo->eModuleId;
    pstModInfo->u32DevId = pstModDevInfo->u32DevId;
    pstModInfo->u32DevChnNum = pstModDevInfo->u32DevChnNum;
    pstModInfo->u32DevInputPortNum = pstModDevInfo->u32InputPortNum;
    pstModInfo->u32DevOutputPortNum = pstModDevInfo->u32OutputPortNum;
    pstModInfo->u32DevPassNum = 1;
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
    pstModInfo->astDevPassOps[0].OnGetInputPortBindCapability = _MI_SHADOW_IMPL_OnGetInputPortBindCapability;
    pstModInfo->astDevPassOps[0].OnGetOutputPortBindCapability = _MI_SHADOW_IMPL_OnGetOutputPortBindCapability;
    pstModInfo->astDevPassOps[0].OnBindInputPort = _MI_SHADOW_IMPL_OnBindInputPort;
    pstModInfo->astDevPassOps[0].OnBindOutputPort = _MI_SHADOW_IMPL_OnBindOutputPort;
    pstModInfo->astDevPassOps[0].OnUnBindInputPort = _MI_SHADOW_IMPL_OnUnBindInputPort;
    pstModInfo->astDevPassOps[0].OnUnBindOutputPort = _MI_SHADOW_IMPL_OnUnBindOutputPort;
    pstModInfo->astDevPassOps[0].OnSupportOutputTaskReorder = _MI_SHADOW_IMPL_OnSupportOutputTaskReorder;
    pstModInfo->astDevPassOps[0].force_accept_multi_inputtsk_count = 2;

    pstModuleProcfsOps.OnDumpDevAttr = MI_SHADOW_IMPL_OnDumpDevAttr;
    pstModuleProcfsOps.OnDumpChannelAttr = MI_SHADOW_IMPL_OnDumpChannelAttr;
    pstModuleProcfsOps.OnDumpInputPortAttr = MI_SHADOW_IMPL_OnDumpInputPortAttr;
    pstModuleProcfsOps.OnDumpOutPortAttr = MI_SHADOW_IMPL_OnDumpOutPortAttr;
    pstModuleProcfsOps.OnHelp = MI_SHADOW_IMPL_OnHelp;
    pstModuleProcfsOps.OnExecCmd = MI_SHADOW_IMPL_OnExecCmd;

    pDumpBuf = CamOsMemAlloc(MI_SHADOW_DUMP_BUFFER_SIZE);
    if (!pDumpBuf)
    {
        DBG_ERR(2560, "fail to alloc mem\n");
        s32Ret = MI_ERR_SHADOW_NOMEM;
        goto FAIL;
    }

    *phShadow = (MI_HANDLE)mi_sys_RegisterDev(pstModInfo, pstDevInfo, &pstModuleProcfsOps, MI_SYS_Proc_CommonRealGetSelfDir(MI_DEVICE_GetSelfDir_shadow()));

    if (*phShadow)
    {
        pstDevInfo->stRegDevParams = *pstModDevInfo;
        pstDevInfo->hShadow = *phShadow;
        CamOsConditionInit(&(pstDevInfo->stWaitCallback));
        CamOsConditionInit(&(pstDevInfo->stWaitCallbackResult));
        CamOsConditionInit(&(pstDevInfo->stWaitOnInputTask));
        CAM_OS_LIST_ADD_TAIL(&pstDevInfo->list, &g_stDevMgr.listDevInfoHead);
        pstDevInfo->pDumpBuf = pDumpBuf;
        s32Ret = MI_SUCCESS;
    }
    else
    {
        s32Ret = MI_ERR_SHADOW_FAILED;
        goto FAIL;
    }
    MI_SHADOW_IMPL_DevInfoWriteUnlock();
    CamOsMemRelease(pstModInfo);

    return s32Ret;

FAIL:
    for (i = 0; i < pstDevInfo->u32DevChnNum; i++)
    {
        _MI_SHADOW_IMPL_BufQueueDeinit(pstDevInfo->hShadow, &pstDevInfo->pstChnRes[i].InputBufQ);
        _MI_SHADOW_IMPL_BufQueueDeinit(pstDevInfo->hShadow, &pstDevInfo->pstChnRes[i].OutputBufQ);
    }
    if (pstDevInfo->pstChnRes)
    {
        CamOsMemRelease(pstDevInfo->pstChnRes);
    }
    CamOsMemRelease(pstDevInfo);
    if (pDumpBuf)
    {
        CamOsMemRelease(pDumpBuf);
    }
    MI_SHADOW_IMPL_DevInfoWriteUnlock();
    if (pstModInfo)
    {
        CamOsMemRelease(pstModInfo);
    }

    return s32Ret;
}

static inline MI_BOOL _MI_SHADOW_IMPL_CheckDevExist(MI_SHADOW_IMPL_DevInfo_t *pd)
{
    MI_SHADOW_IMPL_DevInfo_t *p = NULL, *n = NULL;
    MI_SHADOW_IMPL_DevInfo_t *pstDevInfo = NULL;

    if (!g_stDevMgr.bInit)
    {
        return FALSE;
    }

    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(p, n, &g_stDevMgr.listDevInfoHead, list)
    {
        pstDevInfo = p;
        if (pstDevInfo == pd)
        {
            return TRUE;
        }
    }

    return FALSE;
}

static int _MI_SHADOW_IMPL_UnRegisterDev(MI_SHADOW_IMPL_DevInfo_t *pstDevInfo)
{
    MI_S32 i = 0;
    MI_HANDLE hShadow = 0;
    MI_SHADOW_IMPL_ChnRes_t *pstChnRes = NULL;

    pstDevInfo->eLastCallbackEvent = E_MI_SHADOW_CALLBACK_EVENT_EXIT;
    hShadow = pstDevInfo->hShadow;
    CamOsConditionWakeUpAll(&pstDevInfo->stWaitCallback);
    CamOsConditionWakeUpAll(&pstDevInfo->stWaitCallbackResult);
    pstChnRes = pstDevInfo->pstChnRes;
    for (i = 0; i < pstDevInfo->u32DevChnNum; i++)
    {
        _MI_SHADOW_IMPL_BufQueueDeinit(hShadow, &pstChnRes[i].InputBufQ);
        _MI_SHADOW_IMPL_BufQueueDeinit(hShadow, &pstChnRes[i].OutputBufQ);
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
    MI_SHADOW_IMPL_DevInfo_t *p = NULL, *n = NULL;
    MI_SHADOW_IMPL_DevInfo_t *pstDevInfo = NULL;

    if (!g_stDevMgr.bInit)
    {
        DBG_ERR(2680, "MI SHADOW Not Init\n");
        return MI_ERR_SHADOW_FAILED;
    }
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
        DBG_ERR(2707, "MI SHADOW Not Init\n");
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
                pstDevInfo->eLastCallbackEvent = E_MI_SHADOW_CALLBACK_EVENT_EXIT;
                pstDevInfo->bReceiveEvent = 1;
                pstDevInfo->bResultEvent = 1;
                CamOsConditionWakeUpAll(&pstDevInfo->stWaitCallback);
                CamOsConditionWakeUpAll(&pstDevInfo->stWaitCallbackResult);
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
    MI_S32 s32Ret = MI_ERR_SHADOW_ILLEGAL_PARAM;
    MI_SHADOW_IMPL_DevInfo_t *pstDevInfo = NULL;

    MI_SHADOW_IMPL_DevInfoReadLock();
    pstDevInfo = _MI_SHADOW_IMPL_GetDevInfo(hShadow);
    if (pstDevInfo && u32ChnId < pstDevInfo->u32DevChnNum && u32PortId < pstDevInfo->u32DevInputPortNum)
    {
        s32Ret = mi_sys_SetInputPortBufExtConf((MI_SYS_DRV_HANDLE)hShadow, u32ChnId, 0, u32PortId, pstBufExtraConf);
    }
    MI_SHADOW_IMPL_DevInfoReadUnlock();

    return s32Ret;
}

MI_S32 MI_SHADOW_IMPL_SetOutputPortBufExtConf(MI_HANDLE hShadow, MI_U32 u32ChnId, MI_U32 u32PortId, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf)
{
    MI_S32 s32Ret = MI_ERR_SHADOW_ILLEGAL_PARAM;
    MI_SHADOW_IMPL_DevInfo_t *pstDevInfo = NULL;

    MI_SHADOW_IMPL_DevInfoReadLock();
    pstDevInfo = _MI_SHADOW_IMPL_GetDevInfo(hShadow);
    if (pstDevInfo && u32ChnId < pstDevInfo->u32DevChnNum && u32PortId < pstDevInfo->u32DevOutputPortNum)
    {
        s32Ret = mi_sys_SetOutputPortBufExtConf((MI_SYS_DRV_HANDLE)hShadow, u32ChnId, 0, u32PortId, pstBufExtraConf);
    }
    MI_SHADOW_IMPL_DevInfoReadUnlock();

    return s32Ret;
}

MI_S32 MI_SHADOW_IMPL_GetOutputPortBuf(MI_HANDLE hShadow, MI_U32 u32ChnId, MI_U32 u32PortId, MI_SYS_BufConf_t *pstBufConfig, MI_SYS_BufInfo_t *pstBufInfo, MI_BOOL *pbBlockedByRateCtrl, MI_SYS_BUF_HANDLE *phBufHandle)
{
    MI_S32 s32Ret = MI_ERR_SHADOW_FAILED;

    if (!g_stDevMgr.bInit)
    {
        DBG_ERR(2752, "MI SHADOW Not Init\n");
        return MI_ERR_SHADOW_FAILED;
    }
    if (!pstBufConfig)
    {
        DBG_ERR(2755, "BufConfig Is Null\n");
        return MI_ERR_SHADOW_FAILED;
    }

    s32Ret = MI_SHADOW_IMPL_GetPortBuf(hShadow, u32ChnId, u32PortId, pstBufConfig, pstBufInfo, pbBlockedByRateCtrl, phBufHandle);

    return s32Ret;
}

MI_S32 MI_SHADOW_IMPL_GetInputPortBuf(MI_HANDLE hShadow, MI_U32 u32ChnId, MI_U32 u32PortId, MI_SYS_BufInfo_t *pstBufInfo, MI_SYS_BUF_HANDLE *phBufHandle)
{
    MI_S32 s32Ret = MI_ERR_SHADOW_FAILED;

    if (!g_stDevMgr.bInit)
    {
        DBG_ERR(2777, "MI SHADOW Not Init\n");
        return MI_ERR_SHADOW_FAILED;
    }

    s32Ret = MI_SHADOW_IMPL_GetPortBuf(hShadow, u32ChnId, u32PortId, NULL, pstBufInfo, NULL, phBufHandle);

    return s32Ret;
}

MI_S32 MI_SHADOW_IMPL_DoneBuf(MI_HANDLE hShadow, MI_SYS_BUF_HANDLE hBufHandle, MI_BOOL bDone)
{
    MI_S32 s32Ret = MI_ERR_SHADOW_FAILED;
    MI_U32 u32ChnId = 0;
    MI_SYS_BufInfo_t *pstSysBufInfo = NULL;
    MI_SHADOW_IMPL_DevInfo_t *pstDevInfo = NULL;
    MI_SHADOW_IMPL_ChnRes_t *pstChnRes = NULL;
    MI_SHADOW_IMPL_PortBufResQueue_t *pstShaDowQueue = NULL;
    MI_SHADOW_IMPL_BufInfoQueueStl_t *pStl = NULL;

    if (!g_stDevMgr.bInit)
    {
        DBG_ERR(2800, "MI SHADOW Not Init\n");
        return MI_ERR_SHADOW_FAILED;
    }
    MI_SHADOW_IMPL_DevInfoReadLock();
    pstDevInfo = _MI_SHADOW_IMPL_GetDevInfo(hShadow);
    if (!pstDevInfo)
    {
        DBG_ERR(2806, "Cannot find DevInfo\n");
        s32Ret = MI_ERR_SHADOW_FAILED;
        goto EXIT;
    }

    pstSysBufInfo = _MI_SHADOW_IMPL_GetSysBufInfo((MI_SYS_DRV_HANDLE)hShadow, hBufHandle, TRUE);
    if (pstSysBufInfo)
    {
        for (u32ChnId = 0; u32ChnId < pstDevInfo->u32DevChnNum; u32ChnId++)
        {
            pstChnRes = &pstDevInfo->pstChnRes[u32ChnId];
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

        if (u32ChnId >= pstDevInfo->u32DevChnNum)
        {
            DBG_ERR(2836, "Can not find pStl, pstSysBufInfo:%px\n", pstSysBufInfo);
            s32Ret = MI_ERR_SHADOW_FAILED;
            goto EXIT;
        }
    }
    else
    {
        s32Ret = MI_SUCCESS;
        goto EXIT;
    }

    pStl->hCurrBufHandle = 0;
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
    mi_sys_NotifyWakeupISREvent((MI_SYS_DRV_HANDLE)hShadow, 0);

EXIT:
    MI_SHADOW_IMPL_DevInfoReadUnlock();
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(2871, "Ret[0x%x]\n", s32Ret);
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
    MI_S32 bAvailable = FALSE;
    MI_U32 u32ChnId = 0;

    if (!g_stDevMgr.bInit)
    {
        DBG_ERR(2902, "MI SHADOW Not Init\n");
        return MI_ERR_SHADOW_FAILED;
    }

    MI_SHADOW_IMPL_DevInfoReadLock();
    pstDevInfo = _MI_SHADOW_IMPL_GetDevInfo(hShadow);
    if (!pstDevInfo)
    {
        DBG_ERR(2910, "Cannot find DevInfo\n");
        s32Ret = MI_ERR_SHADOW_FAILED;
        goto EXIT;
    }

    for (u32ChnId = 0; u32ChnId < pstDevInfo->u32DevChnNum; u32ChnId++)
    {
        pstChnRes = &pstDevInfo->pstChnRes[u32ChnId];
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

    if (!bAvailable)
    {
        pstDevInfo->bWaitOnInputTaskEvent = 0;
        if (CamOsConditionTimedWait(&pstDevInfo->stWaitOnInputTask, pstDevInfo->bWaitOnInputTaskEvent, u32TimeOutMs) == CAM_OS_TIMEOUT)
        {
            s32Ret = MI_ERR_SHADOW_TIMEOUT;
        }
    }

EXIT:
    MI_SHADOW_IMPL_DevInfoReadUnlock();

    return s32Ret;
}
