#include <linux/kernel.h>
#include "cam_os_wrapper.h"
#include "sys/mi_sys_impl.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "sys/mi_sys_internal.h"
#include "../sys/mi_sys_inferGraph.h"
#include "../sys/mi_sys_buf_mgr.h"
#include "../sys/mi_sys_chunk.h"
#include "../sys/mi_sys_mma_heap.h"
#include "../sys/mi_sys_cmdq.h"
#include "../sys/mi_sys_frc.h"
#include "../sys/mi_sys_common_param.h"
#include "internal/kernel/mi_common_internal.h"
#include "mi_debug.h"
#include "mi_debug_sys_proc.h"

#define COMMON_INFO_WIDTH      128
#define MODULE_NAME_LEN        32
#define USER_BUF_QUOTA         4
#define BUFINFO_MAGIC          0x4d4e
#define BUFINFO_IS_CHN         0x400000
#define FRC_BUF_TYPE_INPUT     0
#define FRC_BUF_TYPE_OUTPUT    1
#define FRC_BUF_TYPE_ALL       0xFFFFFFFF
#define INPUT_PORT_MAGIC       0x4d5f494e
#define CHN_PASS_MAGIC         0x4d434153

#define FOR_EACH_PORT(pstModDev, u32Chn, u32Pass, u32Port, u8PortNum)              \
    for (u32Chn = 0; u32Chn < (pstModDev)->u16DevChnNum; u32Chn++)                 \
        for (u32Pass = 0; u32Pass < (pstModDev)->u8DevPassNum; u32Pass++)          \
            for (u32Port = 0; u32Port < (pstModDev)->pstDevPasses[u32Pass].u8PortNum; u32Port++)

#define STAT_TIME_ARGS(pstStatTime) (pstStatTime)->u64MinTimeInUS, (pstStatTime)->u64MaxTimeInUS, (pstStatTime)->u64AvgTimeInUS, (pstStatTime)->u64DiffTimeInUS

typedef enum
{
    E_MI_MODULE_DUMP_BUFFER_INVALID = 0,
    E_MI_MODULE_DUMP_BUFFER_START,
    E_MI_MODULE_DUMP_BUFFER_END,
    E_MI_MODULE_DUMP_BUFFER_STATE_MAX,
} MI_DUMP_BUFFER_START_STOP_FLAG;

typedef enum
{
    E_MI_MODULE_DUMP_BUFFER_QUEUE_USR_INJECT = 1,
    E_MI_MODULE_DUMP_BUFFER_QUEUE_BIND_INPUT,
    E_MI_MODULE_DUMP_BUFFER_QUEUE_GET_FIFO,
    E_MI_MODULE_DUMP_BUFFER_QUEUE_TYPE_MAX,
} MI_DUMP_BUFFER_Queue_TYPE;

typedef enum
{
    E_MI_MODULE_DUMP_BUFFER_INPUT_PORT = 1,
    E_MI_MODULE_DUMP_BUFFER_OUTPUT_PORT,
    E_MI_MODULE_DUMP_BUFFER_PORT_TYPE_MAX,
} MI_DUMP_BUFFER_PORT_TYPE;

struct queue_dump_buf_cmd_info
{
    struct CamOsListHead_t         pos;
    CamOsWorkQueue                 queue_dump_buf_data_wq;
    int                            idr_num;
    MI_BOOL                        force_stop;
    MI_SYS_ModDev_t *              pstModDev;
    char                           module_name[32];
    MI_U32                         u32DevId;
    MI_U32                         u32ChnId;
    MI_U32                         u32PassId;
    MI_DUMP_BUFFER_PORT_TYPE       port_type;
    MI_U32                         port_id;
    MI_DUMP_BUFFER_Queue_TYPE      Queue_name;
    char                           path[256];
    MI_S32                         bufnum;
    MI_S32                         time;
    MI_DUMP_BUFFER_START_STOP_FLAG start_end;
    void *                         private;
};

typedef enum
{
    E_MI_SYS_DATA_TYPE_CHN = 0,
    E_MI_SYS_DATA_TYPE_DEV = 1,
} MI_SYS_DATA_TYPE_e;

extern MI_SYS_Frc_Debug_t g_stDebugFrc;

static MI_BOOL _MI_SYS_InferGraph_IsInputPortBinded(MI_SYS_InputPort_t *pstInputPort)
{
    MI_BUG_ON(102, (pstInputPort == NULL) || (pstInputPort->u32MagicNumber != 0x4d5f494e));
    return pstInputPort->pstBindPeerOutputPort != NULL;
}

static MI_BOOL _MI_SYS_InferGraph_IsChnPassUsed(MI_SYS_ChnPass_t *pstChnPass)
{
    MI_SYS_OutputPort_t *pstOutputPort;
    MI_U32 i;

    MI_BUG_ON(115, pstChnPass->u32MagicNumber != CHN_PASS_MAGIC);
    if (CamOsAtomicRead(&pstChnPass->atomDoDirectCnt) > 0)
    {
        return TRUE;
    }
    for (i = 0; i < pstChnPass->u8InputPortNum; i++)
    {
        if (_MI_SYS_InferGraph_IsInputPortBinded(&pstChnPass->pstInputPorts[i]))
        {
            return TRUE;
        }
    }
    for (i = 0; i < pstChnPass->u8OutputPortNum; i++)
    {
        pstOutputPort = &pstChnPass->pstOutputPorts[i];
        if (!CAM_OS_LIST_EMPTY(&pstOutputPort->stBindPeerInputPortList) || pstOutputPort->u8UsrFifoCount != 0)
        {
            return TRUE;
        }
    }
    return FALSE;
}

CamOsWorkQueue gp_miSysprocWorkQueue;

static struct CamOsListHead_t g_mi_sys_global_queue_buf_list;

static CamOsTsem_t g_mi_sys_global_queue_buf_semlock;

static __always_inline MI_U32 _MI_SYS_Proc_BufSize(MI_SYS_BufInfo_t *pstBufInfo)
{
    MI_U32 u32Size = 0;
    MI_U32 i;

    switch (pstBufInfo->eBufType)
    {
        case E_MI_SYS_BUFDATA_RAW:
            return pstBufInfo->stRawData.u32BufSize;
        case E_MI_SYS_BUFDATA_FRAME:
            return pstBufInfo->stFrameData.u32BufSize;
        case E_MI_SYS_BUFDATA_META:
            return pstBufInfo->stMetaData.u32Size;
        case E_MI_SYS_BUFDATA_MULTIPLANE:
            for (i = 0; i < pstBufInfo->stFrameDataMultiPlane.u8SubPlaneNum && i < MI_SYS_MAX_SUB_PLANE_CNT; i++)
            {
                u32Size += pstBufInfo->stFrameDataMultiPlane.stSubPlanes[i].u32BufSize;
            }
            return u32Size;
        default:
            DBG_WRN(180, "Current eBufType:%d not support!\n", pstBufInfo->eBufType);
            return 0;
    }
}

static MI_U64 _MI_SYS_Proc_DevCalcInputportPendingBuflistSize(MI_SYS_InputPort_t *pstInputPort)
{
    MI_SYS_Buf_Ref_t *pstBufRef;
    MI_U64            u64Size = 0;

    MI_BUG_ON(512, CamOsInInterrupt() == CAM_OS_OK);
    CamOsTsemDown(&pstInputPort->pstDevPass->input_workingqueue_semlock);
    CAM_OS_LIST_FOR_EACH_ENTRY(pstBufRef, &pstInputPort->cur_working_input_queue, list_in_port)
    {
        switch (pstBufRef->bufinfo.eBufType)
        {
            case E_MI_SYS_BUFDATA_RAW:
            case E_MI_SYS_BUFDATA_FRAME:
            case E_MI_SYS_BUFDATA_MULTIPLANE:
                u64Size += _MI_SYS_Proc_BufSize(&pstBufRef->bufinfo);
                break;
            default:
                DBG_INFO(537, "calc meta data buf size is not support\n");
                break;
        }
    }
    CamOsTsemUp(&pstInputPort->pstDevPass->input_workingqueue_semlock);
    return u64Size;
}

static MI_U64 MI_SYS_Buf_CalcBufSizeInQueue(MI_SYS_Buf_Queue_t *pstQueue)
{
    MI_SYS_Buf_Ref_t *pstBufRef;
    MI_U64            u64Size = 0;

    MI_BUG_ON(149, pstQueue == NULL);
    MI_BUG_ON(151, CamOsInInterrupt() == CAM_OS_OK);
    CamOsMutexLock(&pstQueue->mtx);
    CAM_OS_LIST_FOR_EACH_ENTRY(pstBufRef, &pstQueue->list, list)
    {
        u64Size += _MI_SYS_Proc_BufSize(&pstBufRef->bufinfo);
    }
    CamOsMutexUnlock(&pstQueue->mtx);
    return u64Size;
}

static __always_inline void *_MI_SYS_Proc_GetChunkOwner(MI_VIRTx2 v2Private, MI_SYS_DATA_TYPE_e eDataType)
{
    MI_BUG_ON(421, (v2Private & 0xFFFF) != BUFINFO_MAGIC);
    if (eDataType == E_MI_SYS_DATA_TYPE_CHN)
    {
        return g_pstSysModRefDbgParam->MI_SYS_Debug_GetDevChnInfo(v2Private);
    }
    MI_BUG_ON(428, (v2Private & 0xFFFF) != BUFINFO_MAGIC);
    if (v2Private & BUFINFO_IS_CHN)
    {
        return NULL;
    }
    MI_BUG_ON(431, (v2Private & 0xFFFF) != BUFINFO_MAGIC);
    return (void *)(MI_VIRT)(v2Private >> 32);
}

static void _MI_SYS_Proc_DevDumpChunkMgrByChn(MI_SYS_DEBUG_HANDLE_t handle, MI_SYS_Chunk_Mgr_t *pstChunkMgr, MI_SYS_DATA_TYPE_e eDataType,
                                              void *pPrivate)
{
    MI_SYS_Chunk_Info_t *pstChunk;

    CamOsTsemDown(&pstChunkMgr->semlock);
    for (pstChunk = pstChunkMgr->chunks; pstChunk != NULL; pstChunk = pstChunk->next)
    {
        if (pstChunk->v2Private == 0 || pstChunk->used != 1 || _MI_SYS_Proc_GetChunkOwner(pstChunk->v2Private, eDataType) != pPrivate)
        {
            continue;
        }
        handle.OnPrintOut(handle, "%20lx%20lx%20x%20s\n", pstChunk->offset, pstChunk->length, pstChunk->used,
                          pstChunk->buf_name[0] ? pstChunk->buf_name : pstChunk->task_comm);
    }
    CamOsTsemUp(&pstChunkMgr->semlock);
}

static void _MI_SYS_Proc_DevDumpBuf(MI_SYS_DEBUG_HANDLE_t handle, MI_SYS_Mma_Allocator_t *pstAllocator, MI_SYS_DATA_TYPE_e eDataType,
                                    void *pPrivate)
{
    MI_SYS_Chunk_Mgr_t *pstChild;

    MI_BUG_ON(461, pstAllocator == NULL);
    CamOsTsemDown(&pstAllocator->semlock);
    _MI_SYS_Proc_DevDumpChunkMgrByChn(handle, &pstAllocator->chunk_mgr, eDataType, pPrivate);
    CAM_OS_LIST_FOR_EACH_ENTRY(pstChild, &pstAllocator->chunk_mgr.children_list, children_list)
    {
        MI_BUG_ON(471, pstChild->length == 0);
        _MI_SYS_Proc_DevDumpChunkMgrByChn(handle, pstChild, eDataType, pPrivate);
    }
    CamOsTsemUp(&pstAllocator->semlock);
}

static void _MI_SYS_Proc_DevDumpBufInfo(MI_SYS_DEBUG_HANDLE_t handle, MI_SYS_DATA_TYPE_e eDataType, void *pPrivate)
{
    MI_SYS_Mma_Allocator_t *pstAllocator;
    MI_SYS_Mma_Allocator_t *pstChild;

    handle.OnPrintOut(handle, "%20s%20s%20s%20s\n", "offset", "length", "used_flag", "task_name");
    CamOsTsemDown(&g_pstSysModRefDbgParam->g_mmaListSemlock);
    CAM_OS_LIST_FOR_EACH_ENTRY(pstAllocator, g_pstSysModRefDbgParam->p_stmmaHeapList, list)
    {
        MI_BUG_ON(492, pstAllocator == NULL);
        _MI_SYS_Proc_DevDumpBuf(handle, pstAllocator, eDataType, pPrivate);
        CAM_OS_LIST_FOR_EACH_ENTRY(pstChild, &pstAllocator->children_list, list)
        {
            MI_BUG_ON(498, pstAllocator == NULL);
            _MI_SYS_Proc_DevDumpBuf(handle, pstChild, eDataType, pPrivate);
        }
    }
    CamOsTsemUp(&g_pstSysModRefDbgParam->g_mmaListSemlock);
}

static __always_inline MI_SYS_InputPort_t *_MI_SYS_Proc_GetInputPort(MI_SYS_ModDev_t *pstModDev, MI_U32 u32ChnId, MI_U32 u32PassId, MI_U32 u32PortId,
                                                     MI_U32 u32Line)
{
    MI_SYS_InputPort_t *pstPort = &pstModDev->astDevChn[u32ChnId].astChnPass[u32PassId].pstInputPorts[u32PortId];

    MI_BUG_ON(u32Line, pstPort == NULL);
    return pstPort;
}

static __always_inline void _MI_SYS_Cmd_PrintFps(MI_SYS_DEBUG_HANDLE_t handle, mi_sys_FrameRate_t *pstFR)
{
    MI_U32 u32Fps      = pstFR->u32Num / pstFR->u32Den;
    MI_U32 u32Fraction = pstFR->u32Num * 100 / pstFR->u32Den % 100;

    handle.OnPrintOut(handle, "%10d/%4d%4d.%02d", pstFR->u32Num / 1000, pstFR->u32Den, u32Fps, u32Fraction);
}

static __always_inline void _MI_SYS_Cmd_PrintRates(MI_SYS_DEBUG_HANDLE_t handle, MI_SYS_InputPort_t *pstPort)
{
    mi_sys_FrameRate_t *pstFR       = &pstPort->stRtFRC[E_MI_SYS_FRC_OBTAIN].stFR;
    MI_U32              u32Fps      = pstFR->u32Num / pstFR->u32Den;
    MI_U32              u32Fraction = pstFR->u32Num * 100 / pstFR->u32Den % 100;

    handle.OnPrintOut(handle, "%9d/%2d%9d/%2d%10d/%4d%4d.%02d", pstPort->stSrcFrmrate.u32Num, pstPort->stSrcFrmrate.u32Den,
                      pstPort->stDstFrmrate.u32Num, pstPort->stDstFrmrate.u32Den, pstFR->u32Num / 1000, pstFR->u32Den, u32Fps, u32Fraction);
}

static __always_inline void _MI_SYS_Cmd_PrintFrcTitle(MI_SYS_DEBUG_HANDLE_t handle)
{
    MI_U32 i;

    handle.OnPrintOut(handle, "%7s%8s%8s", "ChnId", "PassId", "PortId");
    for (i = 0; i < E_MI_SYS_FRC_MAX; i++)
    {
        handle.OnPrintOut(handle, "    Frame[%d]/Ms FPS[%d]", i, i);
    }
}

static __always_inline MI_SYS_OutputPort_t *_MI_SYS_Proc_GetOutputPort(MI_SYS_ModDev_t *pstModDev, MI_U32 u32ChnId, MI_U32 u32PassId, MI_U32 u32PortId,
                                                       MI_U32 u32Line)
{
    MI_SYS_OutputPort_t *pstPort = &pstModDev->astDevChn[u32ChnId].astChnPass[u32PassId].pstOutputPorts[u32PortId];

    MI_BUG_ON(u32Line, pstPort == NULL);
    return pstPort;
}

MI_S32 MI_SYS_Cmd_DumpInputportFrcInfo(MI_SYS_DEBUG_HANDLE_t handle, void *pUsrData)
{
    MI_SYS_ModDev_t    *pstModDev = pUsrData;
    MI_SYS_InputPort_t *pstPort;
    MI_U16              u16ChnId;
    MI_U8               u8PassId;
    MI_U8               u8PortId;
    MI_U32              i;

    handle.OnPrintOut(handle, "\n%7s%8s%8s%12s%12s%15s%7s%12s%12s%12s%18s%10s%14s\n", "ChnId", "PassId", "PortId", "SrcFrmrate", "DstFrmrate",
                      "GetFrame/Ms", "FPS", "FinishCnt", "RewindCnt", "DropCnt", "DropNonSyncCnt", "FrcType", "FrcStrategy");
    FOR_EACH_PORT(pstModDev, u16ChnId, u8PassId, u8PortId, u8InputPortNum)
    {
        pstPort = _MI_SYS_Proc_GetInputPort(pstModDev, u16ChnId, u8PassId, u8PortId, 205);
        if (!pstPort->bPortEnable)
        {
            continue;
        }
        handle.OnPrintOut(handle, "%7d%8d%8d", u16ChnId, u8PassId, u8PortId);
        _MI_SYS_Cmd_PrintRates(handle, pstPort);
        handle.OnPrintOut(handle, "%12d%12d%12d%12d%12d%12d\n", pstPort->u32FinishCnt, pstPort->u32RewindCnt, pstPort->u32DropCnt,
                          pstPort->u32DropNonSyncCnt, pstPort->stFrcAttr.eType, pstPort->stFrcAttr.eStrategy);
    }
    if (!g_stDebugFrc.bEnableDebugFRC)
    {
        return 0;
    }

    _MI_SYS_Cmd_PrintFrcTitle(handle);
    handle.OnPrintOut(handle, "%12s%12s", "RcAlloc", "RcDispatch");
    handle.OnPrintOut(handle, "\n");
    FOR_EACH_PORT(pstModDev, u16ChnId, u8PassId, u8PortId, u8InputPortNum)
    {
        pstPort = _MI_SYS_Proc_GetInputPort(pstModDev, u16ChnId, u8PassId, u8PortId, 249);
        if (!pstPort->bPortEnable)
        {
            continue;
        }
        handle.OnPrintOut(handle, "%7d%8d%8d", u16ChnId, u8PassId, u8PortId);
        for (i = 0; i < E_MI_SYS_FRC_MAX; i++)
        {
            _MI_SYS_Cmd_PrintFps(handle, &pstPort->stRtFRC[i].stFR);
        }
        handle.OnPrintOut(handle, "%12d%12d", pstPort->u32BufRcParamAlloc, pstPort->u32BufRcParamDispatch);
        handle.OnPrintOut(handle, "\n");
    }
    return 0;
}

static __always_inline void _MI_SYS_Cmd_DumpUserportFrcInfo(MI_SYS_DEBUG_HANDLE_t handle, MI_SYS_ModDev_t *pstModDev)
{
    MI_SYS_InputPort_t *pstPort;
    char                szModule[MODULE_NAME_LEN] = "";
    MI_U16              u16ChnId;
    MI_U8               u8PassId;
    MI_U8               u8PortId;

    MI_COMMON_ModuleIdToPrefixName(pstModDev->eModuleId, szModule);
    handle.OnPrintOut(handle, "\n----------------------Userport common info for %s only for enabled port---------------------\n", szModule);
    handle.OnPrintOut(handle, "%7s%8s%8s%12s%12s%15s%7s%14s%10s\n", "ChnId", "PassId", "PortId", "SrcFrmrate", "DstFrmrate", "GetFrame/Ms",
                      "FPS", "FrcStrategy", "FrcType");
    FOR_EACH_PORT(pstModDev, u16ChnId, u8PassId, u8PortId, u8OutputPortNum)
    {
        pstPort = pstModDev->astDevChn[u16ChnId].astChnPass[u8PassId].pstOutputPorts[u8PortId].pstUserPort;
        if (pstPort == NULL || !pstPort->bPortEnable)
        {
            continue;
        }
        handle.OnPrintOut(handle, "%7d%8d%8d", u16ChnId, u8PassId, u8PortId);
        _MI_SYS_Cmd_PrintRates(handle, pstPort);
        handle.OnPrintOut(handle, "%12d%10d\n", pstPort->stFrcAttr.eStrategy, pstPort->stFrcAttr.eType);
    }
}

MI_S32 MI_SYS_Cmd_DumpOutputportFrcInfo(MI_SYS_DEBUG_HANDLE_t handle, void *pUsrData)
{
    MI_SYS_ModDev_t    *pstModDev = pUsrData;
    MI_SYS_OutputPort_t *pstPort;
    MI_U8                u8UserPortCnt = 0;
    MI_U32               u16ChnId;
    MI_U32               u8PassId;
    MI_U32               u8PortId;
    MI_U32               i;

    handle.OnPrintOut(handle, "%7s%8s%8s%15s%7s%12s%12s%13s%12s%17s%19s%18s%15s\n", "ChnId", "PassId", "PortId", "GetFrame/Ms", "FPS",
                      "FinishCnt", "RewindCnt", "GetTotalCnt", "GetOkCnt", "GetIntoMaxCnt", "GetIntoMmaLackCnt", "GetIntoTotalCnt",
                      "GetIntoFrcCnt");
    FOR_EACH_PORT(pstModDev, u16ChnId, u8PassId, u8PortId, u8OutputPortNum)
    {
        pstPort = _MI_SYS_Proc_GetOutputPort(pstModDev, u16ChnId, u8PassId, u8PortId, 299);
        if (pstPort->pstUserPort != NULL)
        {
            u8UserPortCnt++;
        }
        if (!pstPort->bPortEnable)
        {
            continue;
        }
        handle.OnPrintOut(handle, "%7d%8d%8d", u16ChnId, u8PassId, u8PortId);
        _MI_SYS_Cmd_PrintFps(handle, &pstPort->stRtFRC[E_MI_SYS_FRC_OBTAIN].stFR);
        handle.OnPrintOut(handle, "%12d%12d%13d%12d%17d%19d%18d%15d\n", pstPort->u32FinishCnt, pstPort->u32RewindCnt, pstPort->u32GetTotalCnt,
                          pstPort->u32GetOkCnt, pstPort->u32GetIntoMaxCnt, pstPort->u32GetIntoMmaLackCnt, pstPort->u32GetIntoTotalCnt,
                          pstPort->u32GetIntoFrcCnt);
    }

    if (g_stDebugFrc.bEnableDebugFRC)
    {
        _MI_SYS_Cmd_PrintFrcTitle(handle);
        handle.OnPrintOut(handle, "\n");
        FOR_EACH_PORT(pstModDev, u16ChnId, u8PassId, u8PortId, u8OutputPortNum)
        {
            pstPort = _MI_SYS_Proc_GetOutputPort(pstModDev, u16ChnId, u8PassId, u8PortId, 341);
            if (!pstPort->bPortEnable)
            {
                continue;
            }
            handle.OnPrintOut(handle, "%7d%8d%8d", u16ChnId, u8PassId, u8PortId);
            for (i = 0; i < E_MI_SYS_FRC_MAX; i++)
            {
                _MI_SYS_Cmd_PrintFps(handle, &pstPort->stRtFRC[i].stFR);
            }
            handle.OnPrintOut(handle, "\n");
        }
    }

    if (u8UserPortCnt)
    {
        _MI_SYS_Cmd_DumpUserportFrcInfo(handle, pstModDev);
    }
    return 0;
}

MI_S32 MI_SYS_Proc_DevDumpInputportCommonInfo(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData)
{
    MI_SYS_ModDev_t *    pstModDev = pUsrData;
    MI_SYS_ModDev_t *    pstPeerDev;
    MI_SYS_InputPort_t * pstPort;
    MI_SYS_OutputPort_t *pstPeer;
    char                 szModule[MODULE_NAME_LEN] = "";
    MI_U32               u32ChnId;
    MI_U32               u32PassId;
    MI_U32               u32PortId;

    MI_COMMON_ModuleIdToPrefixName(pstModDev->eModuleId, szModule);
    DBG_BANNER_WIDTH(handle, COMMON_INFO_WIDTH, '-', "Input port common info for %s  only dump enabled port", szModule);
    handle.OnPrintOut(handle, "%7s%8s%8s%16s%16s%13s%25s%20s\n", "ChnId", "PassId", "PortId", "user_buf_quota", "UsrInjectQ_cnt", "BindInQ_cnt",
                      "TotalPendingBuf_size", "usrLockedInjectCnt");
    FOR_EACH_PORT(pstModDev, u32ChnId, u32PassId, u32PortId, u8InputPortNum)
    {
        pstPort = _MI_SYS_Proc_GetInputPort(pstModDev, u32ChnId, u32PassId, u32PortId, 569);
        if (!pstPort->bPortEnable)
        {
            continue;
        }
        handle.OnPrintOut(handle, "%7d%8d%8d", u32ChnId, u32PassId, u32PortId);
        handle.OnPrintOut(handle, "%16d", USER_BUF_QUOTA);
        handle.OnPrintOut(handle, "%16d", CamOsAtomicRead(&pstPort->usrInputPortBufQueueInjectBufCnt));
        handle.OnPrintOut(handle, "%13d", CamOsAtomicRead(&pstPort->usrInputPortBufQueuePipeInBufCnt));
        handle.OnPrintOut(handle, "%25lld", _MI_SYS_Proc_DevCalcInputportPendingBuflistSize(pstPort));
        handle.OnPrintOut(handle, "%20d\n", CamOsAtomicRead(&pstPort->usrLockedInjectBufCnt));
    }

    handle.OnPrintOut(handle, "%7s%8s%8s%20s%20s%25s\n", "ChnId", "PassId", "PortId", "curWorkingQ_cnt", "workingTask_cnt",
                      "lazzyRewindTask_cnt");
    FOR_EACH_PORT(pstModDev, u32ChnId, u32PassId, u32PortId, u8InputPortNum)
    {
        pstPort = _MI_SYS_Proc_GetInputPort(pstModDev, u32ChnId, u32PassId, u32PortId, 596);
        if (!pstPort->bPortEnable)
        {
            continue;
        }
        handle.OnPrintOut(handle, "%7d%8d%8d", u32ChnId, u32PassId, u32PortId);
        handle.OnPrintOut(handle, "%20d", g_pstSysModRefDbgParam->MI_SYS_Debug_GetCurWorkingFifoInputQueueCnt(pstPort));
        handle.OnPrintOut(handle, "%20d", g_pstSysModRefDbgParam->MI_SYS_Debug_GetWorkingInputTaskCnt(pstPort));
        handle.OnPrintOut(handle, "%25d\n", g_pstSysModRefDbgParam->MI_SYS_Debug_GetLazzyRewindInputTaskCnt(pstPort));
    }

    handle.OnPrintOut(handle, "\n%7s%8s%8s%8s%16s%18s%12s%12s%13s%10s%8s\n", "ChnId", "PassId", "PortId", "Enable", "bind_module_id",
                      "bind_module_name", "bind_DevId", "bind_ChnId", "bind_PortId", "bind_Type", "enable");
    FOR_EACH_PORT(pstModDev, u32ChnId, u32PassId, u32PortId, u8InputPortNum)
    {
        pstPort = _MI_SYS_Proc_GetInputPort(pstModDev, u32ChnId, u32PassId, u32PortId, 619);
        pstPeer = pstPort->pstBindPeerOutputPort;
        if (pstPeer == NULL)
        {
            continue;
        }
        pstPeerDev = pstPeer->pstChnPass->pstDevChn->pstModDev;
        MI_COMMON_ModuleIdToPrefixName(pstPeerDev->eModuleId, szModule);
        handle.OnPrintOut(handle, "%7d%8d%8d%8d%16d%18s%12d%12d%13d%10d%8d\n", u32ChnId, u32PassId, u32PortId, pstPort->bPortEnable,
                          pstPeerDev->eModuleId, szModule, pstPeer->pstDevPass->pstModDev->u8DevId,
                          pstPeer->pstChnPass->pstDevChn->u16ChannelId, pstPeer->u8PortId, pstPort->eBindType, pstPeer->bPortEnable);
    }

    MI_SYS_Cmd_DumpInputportFrcInfo(handle, pstModDev);
    return MI_SUCCESS;
}

MI_S32 MI_SYS_Proc_DevDumpOutputportCommonInfo(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData)
{
    MI_SYS_ModDev_t *    pstModDev = pUsrData;
    MI_SYS_ModDev_t *    pstPeerDev;
    MI_SYS_OutputPort_t *pstPort;
    MI_SYS_InputPort_t * pstPeer;
    char                 szModule[MODULE_NAME_LEN] = "";
    MI_U32               u32Working;
    MI_U32               u32Finished;
    MI_U32               u32ChnId;
    MI_U32               u32PassId;
    MI_U32               u32PortId;

    MI_COMMON_ModuleIdToPrefixName(pstModDev->eModuleId, szModule);
    DBG_BANNER_WIDTH(handle, COMMON_INFO_WIDTH, '-', "Output port common info for %s  only for enabled port", szModule);
    handle.OnPrintOut(handle, "%7s%8s%8s%9s%13s%14s%20s%20s%20s\n", "ChnId", "PassId", "PortId", "usrDepth", "BufCntQuota", "usrLockedCnt",
                      "totalOutPortInUsed", "DrvBkRefFifoQ_cnt", "DrvBkRefFifoQ_size");
    FOR_EACH_PORT(pstModDev, u32ChnId, u32PassId, u32PortId, u8OutputPortNum)
    {
        pstPort = _MI_SYS_Proc_GetOutputPort(pstModDev, u32ChnId, u32PassId, u32PortId, 675);
        if (!pstPort->bPortEnable)
        {
            continue;
        }
        handle.OnPrintOut(handle, "%7d%8d%8d%9d%13d", u32ChnId, u32PassId, u32PortId, pstPort->u8UsrFifoCount, pstPort->u8OutputPortBufCntQuota);
        handle.OnPrintOut(handle, "%14d%20d", CamOsAtomicRead(&pstPort->usrLockedBufCnt), CamOsAtomicRead(&pstPort->totalOutputPortInUsedBuf));
        handle.OnPrintOut(handle, "%20d%20lld\n", pstPort->stDrvBkRefFifoQueue.queue_buf_count,
                          MI_SYS_Buf_CalcBufSizeInQueue(&pstPort->stDrvBkRefFifoQueue));
    }

    handle.OnPrintOut(handle, "%7s%8s%8s%17s%17s%20s%24s\n", "ChnId", "PassId", "PortId", "UsrGetFifoQ_cnt", "UsrGetFifoQ_size",
                      "UsrGetFifoQ_seqnum", "UsrGetFifoQ_discardnum");
    FOR_EACH_PORT(pstModDev, u32ChnId, u32PassId, u32PortId, u8OutputPortNum)
    {
        pstPort = _MI_SYS_Proc_GetOutputPort(pstModDev, u32ChnId, u32PassId, u32PortId, 700);
        if (!pstPort->bPortEnable)
        {
            continue;
        }
        handle.OnPrintOut(handle, "%7d%8d%8d", u32ChnId, u32PassId, u32PortId);
        handle.OnPrintOut(handle, "%17d%17lld", pstPort->stUsrGetFifoBufQueue.queue_buf_count,
                          MI_SYS_Buf_CalcBufSizeInQueue(&pstPort->stUsrGetFifoBufQueue));
        handle.OnPrintOut(handle, "%20u%24u\n", pstPort->u32UsrGetFifoBufQueueAddCnt, pstPort->u32UsrGetFifoBufQueueDiscardCnt);
    }

    handle.OnPrintOut(handle, "%7s%8s%8s%17s%17s%13s%13s\n", "ChnId", "PassId", "PortId", "workingTask_cnt", "finishedTask_cnt", "PipeBuf_cnt",
                      "MaxEnqTasks");
    FOR_EACH_PORT(pstModDev, u32ChnId, u32PassId, u32PortId, u8OutputPortNum)
    {
        pstPort = _MI_SYS_Proc_GetOutputPort(pstModDev, u32ChnId, u32PassId, u32PortId, 723);
        if (!pstPort->bPortEnable)
        {
            continue;
        }
        handle.OnPrintOut(handle, "%7d%8d%8d", u32ChnId, u32PassId, u32PortId);
        u32Working  = g_pstSysModRefDbgParam->MI_SYS_Debug_GetWorkingOutputTaskCnt(pstPort);
        u32Finished = g_pstSysModRefDbgParam->MI_SYS_Debug_GetFinishedOutputTaskCnt(pstPort);
        handle.OnPrintOut(handle, "%17d%17d%13d%13d\n", u32Working, u32Finished, CamOsAtomicRead(&pstPort->usrOutputPortBufQueuePipeBufCnt),
                          pstPort->pstChnPass->u8MaxEnqueueTasks);
    }

    MI_SYS_Cmd_DumpOutputportFrcInfo(handle, pstModDev);

    DBG_BANNER_WIDTH(handle, COMMON_INFO_WIDTH, '-', "BindPeerInputPortList");
    handle.OnPrintOut(handle, "%7s%8s%8s%8s%16s%18s%12s%12s%13s%10s%8s\n", "ChnId", "PassId", "PortId", "Enable", "bind_module_id",
                      "bind_module_name", "bind_DevId", "bind_ChnId", "bind_PortId", "bind_Type", "enable");
    FOR_EACH_PORT(pstModDev, u32ChnId, u32PassId, u32PortId, u8OutputPortNum)
    {
        pstPort = _MI_SYS_Proc_GetOutputPort(pstModDev, u32ChnId, u32PassId, u32PortId, 754);
        CamOsTsemDown(&pstPort->stBindedInputListSemlock);
        CAM_OS_LIST_FOR_EACH_ENTRY(pstPeer, &pstPort->stBindPeerInputPortList, stBindRelationShipList)
        {
            MI_BUG_ON(760, pstPeer->pstBindPeerOutputPort != pstPort);
            pstPeerDev = pstPeer->pstChnPass->pstDevChn->pstModDev;
            MI_COMMON_ModuleIdToPrefixName(pstPeerDev->eModuleId, szModule);
            handle.OnPrintOut(handle, "%7d%8d%8d%8d%16d%18s%12d%12d%13d%10d%8d\n", u32ChnId, u32PassId, u32PortId, pstPort->bPortEnable,
                              pstPeerDev->eModuleId, szModule, pstPeer->pstDevPass->pstModDev->u8DevId,
                              pstPeer->pstChnPass->pstDevChn->u16ChannelId, pstPeer->u8PortId, pstPeer->eBindType, pstPeer->bPortEnable);
        }
        CamOsTsemUp(&pstPort->stBindedInputListSemlock);
    }
    return MI_SUCCESS;
}

MI_S32 MI_SYS_Proc_DevDumpDevCommonInfo(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData)
{
    MI_SYS_ModDev_t *pstModDev = pUsrData;
    MI_SYS_DevPass_t *pstDevPass;
    MI_SYS_Cmdq_Info_t cmdqInfo;
    MI_BOOL bPrintCmdqResetInfo = FALSE;
    char u8ModuleName[MODULE_NAME_LEN] = "";
    MI_U32 enabledChnNum = 0;
    MI_U16 u16ChnId;
    MI_U8 u8PassId;

    MI_COMMON_ModuleIdToPrefixName(pstModDev->eModuleId, u8ModuleName);
    CamOsMemset(&cmdqInfo, 0, sizeof(cmdqInfo));
    DBG_BANNER_WIDTH(handle, COMMON_INFO_WIDTH, '-', "Common info for %s", u8ModuleName);
    for (u16ChnId = 0; u16ChnId < pstModDev->u16DevChnNum; u16ChnId++)
    {
        if (pstModDev->astDevChn[u16ChnId].bChnEnable)
        {
            enabledChnNum++;
        }
    }
    handle.OnPrintOut(handle, "%8s%10s%9s%11s%12s\n", "ChnNum", "EnChnNum", "PassNum", "InPortNum", "OutPortNum");
    handle.OnPrintOut(handle, "%8d%10d%9d%11d%12d\n", pstModDev->u16DevChnNum, enabledChnNum, pstModDev->u8DevPassNum, pstModDev->u8DevInputPortNum, pstModDev->u8DevOutputPortNum);

    DBG_BANNER_WIDTH(handle, COMMON_INFO_WIDTH, '-', "devpass pm status");
    for (u8PassId = 0; u8PassId < pstModDev->u8DevPassNum; u8PassId++)
    {
        handle.OnPrintOut(handle, "%8s%12s\n", "PassId", "PmStatus");
        handle.OnPrintOut(handle, "%8d%12d\n", u8PassId, pstModDev->pstDevPasses[u8PassId].ePmStatus);
    }

    DBG_BANNER_WIDTH(handle, COMMON_INFO_WIDTH, '-', "CMDQ kickoff counter");
    for (u8PassId = 0; u8PassId < pstModDev->u8DevPassNum; u8PassId++)
    {
        pstDevPass = &pstModDev->pstDevPasses[u8PassId];
        if (pstDevPass->u16DelayCmdqResetMs != 0xffff || (pstDevPass->pstLastCmdQ && pstDevPass->pstLastCmdQ->u16CmdqResetCount != 0))
        {
            bPrintCmdqResetInfo = TRUE;
        }
        if (pstDevPass->pstLoggedRT == NULL || pstDevPass->pstLoggedRT->pCmdInf == NULL)
        {
            continue;
        }
        CamOsMemcpy(&cmdqInfo, pstDevPass->pstLoggedRT->pCmdInf, sizeof(cmdqInfo));
        handle.OnPrintOut(handle, "%8s%12s%16s%16s%16s%16s%16s%16s\n", "PassId", "CmdqId", "TotalKickoff", "KickoffFence", "Idle", "CmdqISRCnt", "DevISRCnt", "ISRCnt");
        handle.OnPrintOut(handle, "%8d%12d%16d%16d%16d%16d%16d%16d\n", u8PassId, cmdqInfo.s32CmdqId, cmdqInfo.u32TotalKickoffCnt, cmdqInfo.u16LastKickOffFence,
                          cmdqInfo.u32TotalIdleBeforeKickoffCnt, pstDevPass->u32CMDQISRCnt, pstDevPass->u32DevISRCnt, pstDevPass->u32ISRCnt);
    }

    handle.OnPrintOut(handle, "%7s%20s%15s\n", "DevId", "current_buf_size", "Peak_buf_size");
    handle.OnPrintOut(handle, "%7x", pstModDev->u8DevId);
    handle.OnPrintOut(handle, "%20x", CamOsAtomicRead(&pstModDev->s32DevUsdCurrentBufSize));
    handle.OnPrintOut(handle, "%15x\n", CamOsAtomicRead(&pstModDev->s32DevUsdPeakBufSize));
    handle.OnPrintOut(handle, "%7s\n", "each dev buf info:");
    _MI_SYS_Proc_DevDumpBufInfo(handle, E_MI_SYS_DATA_TYPE_DEV, pstModDev);

    if (bPrintCmdqResetInfo)
    {
        DBG_BANNER_WIDTH(handle, COMMON_INFO_WIDTH, '-', "CMDQ Reset Debug");
        handle.OnPrintOut(handle, "%7s%16s%10s\n", "PassId", "CmdqResetDelay", "ResetCnt");
        for (u8PassId = 0; u8PassId < pstModDev->u8DevPassNum; u8PassId++)
        {
            pstDevPass = &pstModDev->pstDevPasses[u8PassId];
            handle.OnPrintOut(handle, "%7d%16d%10d\n", u8PassId, pstDevPass->u16DelayCmdqResetMs, pstDevPass->pstLastCmdQ ? pstDevPass->pstLastCmdQ->u16CmdqResetCount : 0);
        }
    }
    return MI_SUCCESS;
}

MI_S32 MI_SYS_Proc_DevDumpChnCommonInfo(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData)
{
    MI_SYS_ModDev_t *pstModDev = pUsrData;
    MI_SYS_StatTimeInfo_t *pstStatTime;
    MI_SYS_OutputPort_t *pstOutputPort;
    MI_SYS_InputPort_t *pstInputPort;
    MI_SYS_ChnPass_t *pstChnPass;
    MI_SYS_DevChn_t *pstDevChn;
    MI_SYS_CHNPASS_OPS_TYPE eOps;
    char u8ModuleName[MODULE_NAME_LEN] = "";
    MI_U32 u32EnabledNum;
    MI_U16 u16ChnId;
    MI_U8 u8PassId;
    MI_U8 u8PortId;

    MI_COMMON_ModuleIdToPrefixName(pstModDev->eModuleId, u8ModuleName);
    DBG_BANNER_WIDTH(handle, COMMON_INFO_WIDTH, '-', "Common info for %s only dump enabled chn", u8ModuleName);
    handle.OnPrintOut(handle, "%7s%8s%10s%11s%13s\n", "ChnId", "PassNum", "EnInPNum", "EnOutPNum", "MMAHeapName");
    for (u16ChnId = 0; u16ChnId < pstModDev->u16DevChnNum; u16ChnId++)
    {
        pstDevChn = &pstModDev->astDevChn[u16ChnId];
        if (!pstDevChn->bChnEnable)
        {
            continue;
        }
        for (u8PassId = 0; u8PassId < pstModDev->u8DevPassNum; u8PassId++)
        {
            handle.OnPrintOut(handle, "%7d", u16ChnId);
            handle.OnPrintOut(handle, "%8d", u8PassId);
            u32EnabledNum = 0;
            for (u8PortId = 0; u8PortId < pstModDev->u8DevInputPortNum; u8PortId++)
            {
                pstInputPort = &pstDevChn->astChnPass[u8PassId].pstInputPorts[u8PortId];
                if (pstInputPort && pstInputPort->bPortEnable)
                {
                    u32EnabledNum++;
                }
            }
            handle.OnPrintOut(handle, "%8d", u32EnabledNum);
            u32EnabledNum = 0;
            for (u8PortId = 0; u8PortId < pstModDev->pstDevPasses[u8PassId].u8OutputPortNum; u8PortId++)
            {
                pstOutputPort = &pstDevChn->astChnPass[u8PassId].pstOutputPorts[u8PortId];
                if (pstOutputPort && pstOutputPort->bPortEnable)
                {
                    u32EnabledNum++;
                }
            }
            handle.OnPrintOut(handle, "%11d", u32EnabledNum);
            handle.OnPrintOut(handle, "%13s\n", pstDevChn->pu8MMAHeapName);
        }
    }

    for (u16ChnId = 0; u16ChnId < pstModDev->u16DevChnNum; u16ChnId++)
    {
        pstDevChn = &pstModDev->astDevChn[u16ChnId];
        if (!pstDevChn->bChnEnable)
        {
            continue;
        }
        handle.OnPrintOut(handle, "%7s%20s%15s%10s\n", "ChnId", "current_buf_size", "Peak_buf_size", "user_pid");
        handle.OnPrintOut(handle, "%7x", u16ChnId);
        handle.OnPrintOut(handle, "%20x", CamOsAtomicRead(&pstDevChn->s32ChnUsdCurrentBufSize));
        handle.OnPrintOut(handle, "%15x", CamOsAtomicRead(&pstDevChn->s32ChnUsdPeakBufSize));
        handle.OnPrintOut(handle, "%10d\n", pstDevChn->s32Pid);
        handle.OnPrintOut(handle, "%7s\n", "each chn buf info:");
        _MI_SYS_Proc_DevDumpBufInfo(handle, E_MI_SYS_DATA_TYPE_CHN, pstDevChn);
    }

    for (u16ChnId = 0; u16ChnId < pstModDev->u16DevChnNum; u16ChnId++)
    {
        pstDevChn = &pstModDev->astDevChn[u16ChnId];
        if (!pstDevChn->bChnEnable)
        {
            continue;
        }
        for (u8PassId = 0; u8PassId < pstModDev->u8DevPassNum; u8PassId++)
        {
            pstChnPass = &pstDevChn->astChnPass[u8PassId];
            if (!_MI_SYS_InferGraph_IsChnPassUsed(pstChnPass))
            {
                continue;
            }
            DBG_BANNER_WIDTH(handle, COMMON_INFO_WIDTH, '-', "chn%u pass%u from buf fire to build task ", u16ChnId, u8PassId);
            handle.OnPrintOut(handle, "%45s%15s%15s%15s\n", "Min", "Max", "Avg", "Diff");
            pstStatTime = &pstChnPass->stChnPassPerfStatics.astContentPipeDelayInUS[E_MI_SYS_CHNOPS_BUILD_INPUTTASK];
            handle.OnPrintOut(handle, "%45lld%15lld%15lld%15lld\n", STAT_TIME_ARGS(pstStatTime));
            DBG_BANNER_WIDTH(handle, COMMON_INFO_WIDTH, '-', "chn%u pass%u pipeline delay in us", u16ChnId, u8PassId);
            handle.OnPrintOut(handle, "%30s%15s%15s%15s%15s\n", "Flow", "Min", "Max", "Avg", "Diff");
            for (eOps = E_MI_SYS_CHNOPS_PREPROCESS_INPUTTASK; eOps < E_MI_SYS_CHNOPS_MAX; eOps++)
            {
                pstStatTime = &pstChnPass->stChnPassPerfStatics.astContentPipeDelayInUS[eOps];
                handle.OnPrintOut(handle, "%30s%15lld%15lld%15lld%15lld\n", _MI_SYS_IMPL_ChnPass_ActionName(eOps), STAT_TIME_ARGS(pstStatTime));
            }
        }
    }
    return MI_SUCCESS;
}

void MI_SYS_Stop_Dump_Queuebuf(MI_SYS_ModDev_t *pstModDev)
{
    struct queue_dump_buf_cmd_info *dumpBufCmdInfo;
    MI_BOOL bSleep = FALSE;
    MI_BOOL bBusy;

    CamOsTsemDown(&g_mi_sys_global_queue_buf_semlock);
    CAM_OS_LIST_FOR_EACH_ENTRY(dumpBufCmdInfo, &g_mi_sys_global_queue_buf_list, pos)
    {
        if (dumpBufCmdInfo->pstModDev == pstModDev)
        {
            dumpBufCmdInfo->force_stop = TRUE;
            bSleep = TRUE;
            break;
        }
    }
    CamOsTsemUp(&g_mi_sys_global_queue_buf_semlock);

    do
    {
        if (bSleep)
        {
            CamOsMsSleepInterruptible(100);
        }
        bBusy = FALSE;
        CamOsTsemDown(&g_mi_sys_global_queue_buf_semlock);
        CAM_OS_LIST_FOR_EACH_ENTRY(dumpBufCmdInfo, &g_mi_sys_global_queue_buf_list, pos)
        {
            if (dumpBufCmdInfo->pstModDev == pstModDev)
            {
                bBusy = TRUE;
                break;
            }
        }
        CamOsTsemUp(&g_mi_sys_global_queue_buf_semlock);
    } while (bBusy);
}

static MI_BOOL _MI_SYS_Proc_NeedFRC(MI_ModuleId_e mod, MI_U8 u8DevId, MI_U16 u16ChnId, MI_U8 u8PassId, MI_U8 u8PortId, MI_U32 buf_type)
{
    if (!g_stDebugFrc.bEnableDebugFRC)
    {
        return FALSE;
    }
    return g_stDebugFrc.eModId == mod && g_stDebugFrc.u8DevId == u8DevId && g_stDebugFrc.u16ChnId == u16ChnId && g_stDebugFrc.u8PassId == u8PassId
           && g_stDebugFrc.u8PortId == u8PortId && (g_stDebugFrc.u32BufType == buf_type || g_stDebugFrc.u32BufType == FRC_BUF_TYPE_ALL);
}

static __always_inline MI_BOOL _MI_SYS_Proc_IsFrcPort(MI_SYS_ChnPass_t *pstChnPass, MI_U8 u8PassId, MI_U8 u8PortId, MI_U32 u32BufType)
{
    MI_SYS_DevChn_t *pstDevChn = pstChnPass->pstDevChn;
    MI_SYS_ModDev_t *pstModDev = pstDevChn->pstModDev;

    if (!g_stDebugFrc.bEnableDebugFRC || g_stDebugFrc.eModId != pstModDev->eModuleId || g_stDebugFrc.u8DevId != pstModDev->u8DevId)
    {
        return FALSE;
    }
    if (g_stDebugFrc.u16ChnId != pstDevChn->u16ChannelId || g_stDebugFrc.u8PassId != u8PassId || g_stDebugFrc.u8PortId != u8PortId)
    {
        return FALSE;
    }
    return g_stDebugFrc.u32BufType == u32BufType || g_stDebugFrc.u32BufType == FRC_BUF_TYPE_ALL;
}

void MI_SYS_Dump_Frc_Inputport(MI_SYS_InputPort_t *pstInputPort)
{
    MI_SYS_DEBUG_HANDLE_t handle    = {.OnPrintOut = MI_SYS_Proc_DevOnPrintOutVprintk};
    MI_SYS_ModDev_t *     pstModDev = pstInputPort->pstDevPass->pstModDev;

    if (_MI_SYS_Proc_NeedFRC(pstModDev->eModuleId, pstModDev->u8DevId, pstInputPort->pstChnPass->pstDevChn->u16ChannelId,
                             pstInputPort->pstDevPass->u8PassId, pstInputPort->u8PortId, 0))
    {
        DBG_WRN(2905, "-->Prev OutputPort!\n");
        MI_SYS_Proc_DevDumpInputportCommonInfo(handle, pstInputPort->pstDevPass->pstModDev->u8DevId, pstInputPort->pstDevPass->pstModDev);
        DBG_WRN(2908, "<--\n");
    }
}

void MI_SYS_Dump_Frc_Outputport(MI_SYS_OutputPort_t *pstOutputPort)
{
    MI_SYS_DEBUG_HANDLE_t handle    = {.OnPrintOut = MI_SYS_Proc_DevOnPrintOutVprintk};
    MI_SYS_DevChn_t *     pstDevChn = pstOutputPort->pstChnPass->pstDevChn;

    if (_MI_SYS_Proc_NeedFRC(pstDevChn->pstModDev->eModuleId, pstDevChn->pstModDev->u8DevId, pstDevChn->u16ChannelId,
                             pstOutputPort->pstDevPass->u8PassId, pstOutputPort->u8PortId, 1))
    {
        DBG_WRN(2923, "Total Used Buffer >= Total Output Port Buffer Quota-->\n");
        MI_SYS_Proc_DevDumpOutputportCommonInfo(handle, pstDevChn->pstModDev->u8DevId, pstDevChn->pstModDev);
        DBG_WRN(2925, "<--\n");
    }
}

void MI_SYS_Dump_Common_Info_Init(void)
{
    CamOsWorkQueueCreate(&gp_miSysprocWorkQueue,"mi_dump_wq",0x80);
    CAM_OS_INIT_LIST_HEAD((void *)&g_mi_sys_global_queue_buf_list);
    CamOsTsemInit(&g_mi_sys_global_queue_buf_semlock,1);
    CamOsPrintf("MI_SYS_Dump_Common_Info_Init is success\n");
}

void MI_SYS_Dump_Common_Info_DeInit(void)
{
    CamOsWorkQueueDestroy(gp_miSysprocWorkQueue);
    CamProcRemoveEntry("mi_infer_graph.py",g_pstSysModRefDbgParam->g_pCMPI_proc);
    CamProcRemoveEntry("mi_graph_contrl",g_pstSysModRefDbgParam->g_pCMPI_proc);
    CamProcRemoveEntry("common",g_pstSysModRefDbgParam->g_pCMPI_proc);
    CamOsPrintf("MI_SYS_Dump_Common_Info_DeInit is success\n");
}
