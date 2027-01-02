#include <linux/fs.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/slab.h>
#include <linux/string.h>
#include <linux/uaccess.h>
#include <linux/hardirq.h>
#include <linux/kernel.h>

#include "cam_os_wrapper.h"
#include "cam_os_condition.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "mi_sys_internal.h"
#include "mi_sys_buf_mgr.h"
#include "mi_sys_proc_fs_internal.h"
#include "mi_sys_inferenceGraph.h"
#include "mi_sys_chunk_impl.h"
#include "mi_sys_mma_heap_impl.h"
#include "mi_sys_cmdq.h"
#include "mi_sys_frc_impl.h"
#include "mi_sys_impl.h"
#include "mi_sys_mma_miu_protect_impl.h"
#include "drv_proc_ext_k.h"
#include "mi_sys_log_impl.h"

#define MI_ERR_SYS_FAILED MI_DEF_ERR(E_MI_MODULE_ID_SYS, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_FAILED)

#define __MI_SYS_BUFINFO_MAGIC_NUM__ 0x4D4E0000
#define MI_SYS_MAGIC_NUM(u32BufInfo) ((u32BufInfo) & 0xFFFF0000)

MI_DBG_LEVEL_e MI_DEVICE_GetDebugLevel(void);
MI_BOOL MI_DEVICE_IsDebugFuncMatch(const char *func);
MI_BOOL MI_DEVICE_IsDebugFileMatch(const char *file);
MI_S32 MI_COMMON_Print(const char *fmt, ...);

#define DBG_ON(lvl) \
    (MI_DEVICE_GetDebugLevel() >= (lvl) || MI_DEVICE_IsDebugFuncMatch(__FUNCTION__) || MI_DEVICE_IsDebugFileMatch(__FILE__))
#define DBG_ERR(line, fmt, args...) \
    do { if (DBG_ON(MI_DBG_ERR)) MI_SYS_LOG_IMPL_PrintLog(ASCII_COLOR_RED "[MI ERR ]: %s[%d]: " fmt ASCII_COLOR_END, __FUNCTION__, line, ##args); } while (0)
#define DBG_WRN(line, fmt, args...) \
    do { if (DBG_ON(MI_DBG_WRN)) MI_SYS_LOG_IMPL_PrintLog(ASCII_COLOR_YELLOW "[MI WRN ]: %s[%d]: " fmt ASCII_COLOR_END, __FUNCTION__, line, ##args); } while (0)
#define DBG_INFO(line, fmt, args...) \
    do { if (DBG_ON(MI_DBG_INFO)) MI_SYS_LOG_IMPL_PrintLog(ASCII_COLOR_GREEN "[MI INFO]:%s[%d]: " fmt ASCII_COLOR_END, __FUNCTION__, line, ##args); } while (0)
#define MI_SYS_BUG_ON(line, cond) \
    do { if (cond) { MI_COMMON_Print("[%s][%d]Case %s BUG ON!!!\n", __PRETTY_FUNCTION__, line, #cond); BUG(); } } while (0)

typedef enum
{
    E_MI_SYS_DATA_TYPE_CHN,
    E_MI_SYS_DATA_TYPE_DEV,
} MI_SYS_DATA_TYPE_e;

extern CamOsTsem_t g_mma_list_semlock;
extern struct CamOsListHead_t mi_sys_global_dev_list;
extern CamOsTsem_t mi_sys_global_dev_list_semlock;
extern struct CamOsListHead_t mi_sys_global_queue_buf_list;
extern CamOsTsem_t mi_sys_global_queue_buf_semlock;
extern struct CamOsListHead_t g_mma_heap_list;

MI_SYS_DevChn_t *_MI_SYS_IMPL_GetDevChnInfo(MI_U32 u32BufInfo);
MI_SYS_ModDev_t *_MI_SYS_IMPL_GetModuleDevInfo(MI_U32 u32BufInfo);
extern MI_SYS_DebugFrc_t gstDebugFrc;

MI_S32 OnPrintOut_linux_vprintk(MI_SYS_DEBUG_HANDLE_t handle, char *data, ...);
MI_S32 OnPrintOut_linux_seq_write(MI_SYS_DEBUG_HANDLE_t handle, char *data, ...);
MI_S32 _MI_SYS_IMPL_Common_ReadProc(struct seq_file *q, void *v);
MI_S32 _MI_SYS_IMPL_Common_WriteProc(struct file *file, const char *buf, size_t count, loff_t *ppos);
MI_S32 _MI_SYS_IMPL_Allocator_ReadProc(struct seq_file *q, void *v);
MI_S32 _MI_SYS_IMPL_Allocator_WriteProc(struct file *file, const char *user_buf, size_t count, loff_t *ppos);
static void dump_Queue_buf_worker(struct work_struct *work);
MI_S32 deal_with_argc7_end(MI_SYS_ModDev_t *pstModDev, MI_U32 u32DevId, MI_U8 **argv);
int mi_dump_buffer_delay_worker_info(struct seq_file *m, void *v);

static void mi_sys_dump_chunk_mgr_by_chn(MI_SYS_DEBUG_HANDLE_t handle, mi_sys_chunk_mgr_t *pst_chunk_mgr, MI_SYS_DATA_TYPE_e eDataType, void *pPrivate)
{
    mi_sys_chunk_t *chunk;

    CamOsTsemDown(&pst_chunk_mgr->semlock);

    chunk = pst_chunk_mgr->chunks;

    while (chunk)
    {
        if (chunk->pPrivate && chunk->used == 1)
        {
            void *p = NULL;
            MI_U32 u32BufInfo = (MI_U32)chunk->pPrivate;
            MI_U8 u8ChnId;

            MI_SYS_BUG_ON(49, MI_SYS_MAGIC_NUM(u32BufInfo) != __MI_SYS_BUFINFO_MAGIC_NUM__);
            if (eDataType == E_MI_SYS_DATA_TYPE_CHN)
            {
                p = _MI_SYS_IMPL_GetDevChnInfo(u32BufInfo);
            }
            else if (eDataType == E_MI_SYS_DATA_TYPE_DEV)
            {
                u8ChnId = u32BufInfo >> 15;
                if (u8ChnId == 0x9c)
                {
                    p = _MI_SYS_IMPL_GetModuleDevInfo(u32BufInfo);
                }
            }

            if (pPrivate == p && chunk->used == 1)
            {
                if (!chunk->buf_name || !strlen(chunk->buf_name))
                {
                    handle.OnPrintOut(handle, "%20lx%20lx%20x%20s\n", chunk->offset, chunk->length, chunk->used, chunk->task_comm);
                }
                else
                {
                    handle.OnPrintOut(handle, "%20lx%20lx%20x%20s\n", chunk->offset, chunk->length, chunk->used, chunk->buf_name);
                }
            }
        }

        chunk = chunk->next;
    }

    CamOsTsemUp(&pst_chunk_mgr->semlock);
}

static MI_S32 _MI_SYS_IMPL_DumpBuf(MI_SYS_DEBUG_HANDLE_t handle, mi_sys_mma_allocator_t *pst_mma_allocator,
                                          MI_SYS_DATA_TYPE_e eDataType, void *pPrivate)
{
    struct CamOsListHead_t *pos;
    mi_sys_chunk_mgr_t *pstChunkMgr;

    MI_SYS_BUG_ON(88, !pst_mma_allocator);

    CamOsTsemDown(&pst_mma_allocator->semlock);
    mi_sys_dump_chunk_mgr_by_chn(handle, &pst_mma_allocator->chunk_mgr, eDataType, pPrivate);
    CAM_OS_LIST_FOR_EACH(pos, &pst_mma_allocator->chunk_mgr.children_list)
    {
        pstChunkMgr = CAM_OS_LIST_ENTRY(pos, mi_sys_chunk_mgr_t, children_list);
        MI_SYS_BUG_ON(98, pstChunkMgr->length <= 0);
        mi_sys_dump_chunk_mgr_by_chn(handle, pstChunkMgr, eDataType, pPrivate);
    }
    CamOsTsemUp(&pst_mma_allocator->semlock);

    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_DumpBufInfo(MI_SYS_DEBUG_HANDLE_t handle, MI_SYS_DATA_TYPE_e eDataType, void *pPrivate)
{
    mi_sys_mma_allocator_t *pst_mma_allocator, *tmpPstMmaAllocator;
    struct CamOsListHead_t *pos, *pos_ch;

    handle.OnPrintOut(handle, "%20s%20s%20s%20s\n", "offset", "length", "used_flag", "task_name");

    CamOsTsemDown(&g_mma_list_semlock);
    CAM_OS_LIST_FOR_EACH(pos, &g_mma_heap_list)
    {
        pst_mma_allocator = CAM_OS_LIST_ENTRY(pos, mi_sys_mma_allocator_t, list);
        MI_SYS_BUG_ON(121, !pst_mma_allocator);
        _MI_SYS_IMPL_DumpBuf(handle, pst_mma_allocator, eDataType, pPrivate);

        CAM_OS_LIST_FOR_EACH(pos_ch, &pst_mma_allocator->children_list)
        {
            tmpPstMmaAllocator = CAM_OS_LIST_ENTRY(pos_ch, mi_sys_mma_allocator_t, list);

            _MI_SYS_IMPL_DumpBuf(handle, tmpPstMmaAllocator, eDataType, pPrivate);
        }
    }
    CamOsTsemUp(&g_mma_list_semlock);

    return MI_SUCCESS;
}

MI_U64 mi_sys_calc_inputport_pending_buflist_size(MI_SYS_InputPort_t *pstInputPort)
{
    MI_SYS_BufRef_t *pstBufRef;
    MI_U64 totalBufSizeInInputportPendinglist;

    MI_SYS_BUG_ON(143, in_interrupt());

    totalBufSizeInInputportPendinglist = 0;
    CamOsTsemDown(&pstInputPort->pstDevPass->input_workingqueue_semlock);
    CAM_OS_LIST_FOR_EACH_ENTRY(pstBufRef, &pstInputPort->cur_working_input_queue, list_in_port)
    {
        if (pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_RAW)
        {
            totalBufSizeInInputportPendinglist += pstBufRef->bufinfo.stRawData.u32BufSize;
        }
        else if (pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_FRAME)
        {
            totalBufSizeInInputportPendinglist += pstBufRef->bufinfo.stFrameData.u32BufSize;
        }
        else if (pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_MULTIPLANE)
        {
            MI_U8 u8PlaneId;

            for (u8PlaneId = 0; u8PlaneId < pstBufRef->bufinfo.stFrameDataMultiPlane.u8SubPlaneNum; u8PlaneId++)
            {
                totalBufSizeInInputportPendinglist +=
                    pstBufRef->bufinfo.stFrameDataMultiPlane.stSubPlanes[u8PlaneId].u32BufSize;
            }
        }
        else
        {
            MI_SYS_BUG_ON(166, 1);
        }
    }
    CamOsTsemUp(&pstInputPort->pstDevPass->input_workingqueue_semlock);

    return totalBufSizeInInputportPendinglist;
}

MI_S32 MI_SYS_IMPL_DumpInputportCommonInfo(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_SYS_ModDev_t *pstModDev = (MI_SYS_ModDev_t *)pUsrData;
    MI_SYS_InputPort_t *pstInputPort;
    MI_U32 u32ChnId;
    MI_U32 u32PortId;
    MI_U32 u32PassId;
    char bind_module_name[20];
    char u8ModuleName[32] = {0};

    handle.OnPrintOut = OnPrintOut_linux_seq_write;
    _MI_SYS_IMPL_ModuleIdToPrefixName(pstModDev->eModuleId, u8ModuleName);

    handle.OnPrintOut(handle,
                      "\n-------------------------Input port common info for %s  only dump enabled port---------------------\n",
                      u8ModuleName);

    handle.OnPrintOut(handle, "%7s%8s%8s%16s%16s%13s%25s%20s\n", "ChnId", "PassId", "PortId", "user_buf_quota",
                      "UsrInjectQ_cnt", "BindInQ_cnt", "TotalPendingBuf_size", "usrLockedInjectCnt");

    for (u32ChnId = 0; u32ChnId < pstModDev->u32DevChnNum; u32ChnId++)
    {
        for (u32PassId = 0; u32PassId < pstModDev->u32DevPassNum; u32PassId++)
        {
            for (u32PortId = 0; u32PortId < pstModDev->astDevPass[u32PassId].u32InputPortNum; u32PortId++)
            {
                pstInputPort = &pstModDev->astDevChn[u32ChnId].astChnPass[u32PassId].pstInputPorts[u32PortId];
                MI_SYS_BUG_ON(204, !pstInputPort);
                if (pstInputPort->bPortEnable)
                {
                    handle.OnPrintOut(handle, "%7d%8d%8d", u32ChnId, u32PassId, u32PortId);

                    handle.OnPrintOut(handle, "%16d", 4);

                    handle.OnPrintOut(handle, "%16d", CamOsAtomicRead(&pstInputPort->usrInputPortBufQueueInjectBufCnt));

                    handle.OnPrintOut(handle, "%13d", CamOsAtomicRead(&pstInputPort->usrInputPortBufQueuePipeInBufCnt));

                    handle.OnPrintOut(handle, "%25lld", mi_sys_calc_inputport_pending_buflist_size(pstInputPort));
                    handle.OnPrintOut(handle, "%20d\n", CamOsAtomicRead(&pstInputPort->usrLockedInjectBufCnt));
                }
            }
        }
    }

    handle.OnPrintOut(handle, "%7s%8s%8s%15s%20s%20s%20s%25s\n", "ChnId", "PassId", "PortId", "newPulseQ_cnt",
                      "nextTodoPulseQ_cnt", "curWorkingQ_cnt", "workingTask_cnt", "lazzyRewindTask_cnt");

    for (u32ChnId = 0; u32ChnId < pstModDev->u32DevChnNum; u32ChnId++)
    {
        for (u32PassId = 0; u32PassId < pstModDev->u32DevPassNum; u32PassId++)
        {
            for (u32PortId = 0; u32PortId < pstModDev->astDevPass[u32PassId].u32InputPortNum; u32PortId++)
            {
                pstInputPort = &pstModDev->astDevChn[u32ChnId].astChnPass[u32PassId].pstInputPorts[u32PortId];
                MI_SYS_BUG_ON(235, !pstInputPort);
                if (pstInputPort->bPortEnable)
                {
                    handle.OnPrintOut(handle, "%7d%8d%8d", u32ChnId, u32PassId, u32PortId);
                    handle.OnPrintOut(handle, "%15d", MI_SYS_IMPL_GetNewPulseFifoInputQueueCnt(pstInputPort));
                    handle.OnPrintOut(handle, "%20d", MI_SYS_IMPL_GetNextTodoPulseFifoInputQueueCnt(pstInputPort));
                    handle.OnPrintOut(handle, "%20d", MI_SYS_IMPL_GetCurWorkingFifoInputQueueCnt(pstInputPort));
                    handle.OnPrintOut(handle, "%20d", MI_SYS_IMPL_GetWorkingInputTaskCnt(pstInputPort));
                    handle.OnPrintOut(handle, "%25d\n", MI_SYS_IMPL_GetLazzyRewindInputTaskCnt(pstInputPort));
                }
            }
        }
    }

    handle.OnPrintOut(handle, "\n%7s%8s%8s%8s%16s%18s%12s%13s%10s%13s%8s\n", "ChnId", "PassId", "PortId", "Enable",
                      "bind_module_id", "bind_module_name", "bind_ChnId", "bind_PortId", "bind_Type",
                      "bind_Param", "enable");

    for (u32ChnId = 0; u32ChnId < pstModDev->u32DevChnNum; u32ChnId++)
    {
        for (u32PassId = 0; u32PassId < pstModDev->u32DevPassNum; u32PassId++)
        {
            for (u32PortId = 0; u32PortId < pstModDev->astDevPass[u32PassId].u32InputPortNum; u32PortId++)
            {
                pstInputPort = &pstModDev->astDevChn[u32ChnId].astChnPass[u32PassId].pstInputPorts[u32PortId];
                MI_SYS_BUG_ON(264, !pstInputPort);

                if (pstInputPort->pstBindPeerOutputPort)
                {
                    _MI_SYS_IMPL_ModuleIdToPrefixName(
                        pstInputPort->pstBindPeerOutputPort->pstChnPass->pstDevChn->pstModDev->eModuleId, bind_module_name);

                    handle.OnPrintOut(handle, "%7d%8d%8d%8d%16d%18s%12d%13d%10d%13d%8d\n", u32ChnId, u32PassId,
                                      u32PortId, pstInputPort->bPortEnable,
                                      pstInputPort->pstBindPeerOutputPort->pstChnPass->pstDevChn->pstModDev->eModuleId,
                                      bind_module_name,
                                      pstInputPort->pstBindPeerOutputPort->pstChnPass->pstDevChn->u32ChannelId,
                                      pstInputPort->pstBindPeerOutputPort->u32PortId, pstInputPort->eBindType,
                                      pstInputPort->stBindParam.u32BindParam,
                                      pstInputPort->pstBindPeerOutputPort->bPortEnable);
                }
            }
        }
    }

    handle.OnPrintOut(handle, "\n%7s%8s%8s%12s%12s%15s%7s%12s%12s\n", "ChnId", "PassId", "PortId", "SrcFrmrate", "DstFrmrate", "GetFrame/Ms", "FPS", "FinishCnt", "RewindCnt");

    for (u32ChnId = 0; u32ChnId < pstModDev->u32DevChnNum; u32ChnId++)
    {
        for (u32PassId = 0; u32PassId < pstModDev->u32DevPassNum; u32PassId++)
        {
            for (u32PortId = 0; u32PortId < pstModDev->astDevPass[u32PassId].u32InputPortNum; u32PortId++)
            {
                pstInputPort = &pstModDev->astDevChn[u32ChnId].astChnPass[u32PassId].pstInputPorts[u32PortId];
                MI_SYS_BUG_ON(293, !pstInputPort);
                if (pstInputPort->bPortEnable)
                {
                    handle.OnPrintOut(handle, "%7d%8d%8d", u32ChnId, u32PassId, u32PortId);
                    handle.OnPrintOut(handle, "%9d/%2d%9d/%2d%10d/%4d%4d.%02d", pstInputPort->stSrcFrmrate.u32Num, pstInputPort->stSrcFrmrate.u32Den, pstInputPort->stDstFrmrate.u32Num, pstInputPort->stDstFrmrate.u32Den, pstInputPort->stRtFRC[E_MI_SYS_FRC_OBTAIN].stFR.u32Num / 1000, pstInputPort->stRtFRC[E_MI_SYS_FRC_OBTAIN].stFR.u32Den, pstInputPort->stRtFRC[E_MI_SYS_FRC_OBTAIN].stFR.u32Num / pstInputPort->stRtFRC[E_MI_SYS_FRC_OBTAIN].stFR.u32Den, (pstInputPort->stRtFRC[E_MI_SYS_FRC_OBTAIN].stFR.u32Num * 100 / pstInputPort->stRtFRC[E_MI_SYS_FRC_OBTAIN].stFR.u32Den) % 100);
                    handle.OnPrintOut(handle, "%12d%12d\n", pstInputPort->u32FinishCnt, pstInputPort->u32RewindCnt);
                }
            }
        }
    }

    if (gstDebugFrc.bEnableDebugFRC)
    {
        E_MI_SYS_FRC_TYPE_e index;

        handle.OnPrintOut(handle, "%7s%8s%8s", "ChnId", "PassId", "PortId");
        for (index = E_MI_SYS_FRC_APPLY; index < E_MI_SYS_FRC_MAX; index++)
        {
            handle.OnPrintOut(handle, "    Frame[%d]/Ms FPS[%d]", index, index);
        }
        handle.OnPrintOut(handle, "%12s%12s", "RcAlloc", "RcDispatch");
        handle.OnPrintOut(handle, "\n");

        for (u32ChnId = 0; u32ChnId < pstModDev->u32DevChnNum; u32ChnId++)
        {
            for (u32PassId = 0; u32PassId < pstModDev->u32DevPassNum; u32PassId++)
            {
                for (u32PortId = 0; u32PortId < pstModDev->astDevPass[u32PassId].u32InputPortNum; u32PortId++)
                {
                    pstInputPort = &pstModDev->astDevChn[u32ChnId].astChnPass[u32PassId].pstInputPorts[u32PortId];
                    MI_SYS_BUG_ON(335, !pstInputPort);
                    if (pstInputPort->bPortEnable)
                    {
                        handle.OnPrintOut(handle, "%7d%8d%8d", u32ChnId, u32PassId, u32PortId);
                        for (index = E_MI_SYS_FRC_APPLY; index < E_MI_SYS_FRC_MAX; index++)
                        {
                            handle.OnPrintOut(handle, "%10d/%4d%4d.%02d", pstInputPort->stRtFRC[index].stFR.u32Num / 1000, pstInputPort->stRtFRC[index].stFR.u32Den, pstInputPort->stRtFRC[index].stFR.u32Num / pstInputPort->stRtFRC[index].stFR.u32Den, (pstInputPort->stRtFRC[index].stFR.u32Num * 100 / pstInputPort->stRtFRC[index].stFR.u32Den) % 100);
                        }
                        handle.OnPrintOut(handle, "%12d%12d", pstInputPort->u32BufRcParamAlloc, pstInputPort->u32BufRcParamDispatch);
                        handle.OnPrintOut(handle, "\n");
                    }
                }
            }
        }
    }

    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_DumpOutputportCommonInfo(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_SYS_ModDev_t *pstModDev = (MI_SYS_ModDev_t *)pUsrData;
    MI_SYS_OutputPort_t *pstOutputPort;
    MI_SYS_InputPort_t *pstInputPort;
    char bind_module_name[20];
    struct CamOsListHead_t *pos;
    MI_U32 u32ChnId;
    MI_U32 u32PortId;
    MI_U32 u32PassId;
    char u8ModuleName[32] = {0};

    handle.OnPrintOut = OnPrintOut_linux_seq_write;
    _MI_SYS_IMPL_ModuleIdToPrefixName(pstModDev->eModuleId, u8ModuleName);

    handle.OnPrintOut(handle,
                      "\n----------------------Output port common info for %s  only for enabled port---------------------\n",
                      u8ModuleName);

    handle.OnPrintOut(handle, "%7s%8s%8s%9s%13s%14s%20s%20s%20s\n", "ChnId", "PassId", "PortId", "usrDepth",
                      "BufCntQuota", "usrLockedCnt", "totalOutPortInUsed", "DrvBkRefFifoQ_cnt", "DrvBkRefFifoQ_size");

    for (u32ChnId = 0; u32ChnId < pstModDev->u32DevChnNum; u32ChnId++)
    {
        for (u32PassId = 0; u32PassId < pstModDev->u32DevPassNum; u32PassId++)
        {
            for (u32PortId = 0; u32PortId < pstModDev->astDevPass[u32PassId].u32OutputPortNum; u32PortId++)
            {
                pstOutputPort = &pstModDev->astDevChn[u32ChnId].astChnPass[u32PassId].pstOutputPorts[u32PortId];
                MI_SYS_BUG_ON(391, !pstOutputPort);
                if (pstOutputPort->bPortEnable)
                {
                    handle.OnPrintOut(handle, "%7d%8d%8d%9d%13d", u32ChnId, u32PassId, u32PortId,
                                      pstOutputPort->u32UsrFifoCount, pstOutputPort->u32OutputPortBufCntQuota);

                    handle.OnPrintOut(handle, "%14d%20d", CamOsAtomicRead(&pstOutputPort->usrLockedBufCnt),
                                      CamOsAtomicRead(&pstOutputPort->totalOutputPortInUsedBuf));

                    handle.OnPrintOut(handle, "%20d%20lld\n", pstOutputPort->stDrvBkRefFifoQueue.queue_buf_count,
                                      mi_sys_calc_buf_size_in_queue(&pstOutputPort->stDrvBkRefFifoQueue));
                }
            }
        }
    }

    handle.OnPrintOut(handle, "%7s%8s%8s%17s%17s%20s%24s\n", "ChnId", "PassId", "PortId", "UsrGetFifoQ_cnt",
                      "UsrGetFifoQ_size", "UsrGetFifoQ_seqnum", "UsrGetFifoQ_discardnum");

    for (u32ChnId = 0; u32ChnId < pstModDev->u32DevChnNum; u32ChnId++)
    {
        for (u32PassId = 0; u32PassId < pstModDev->u32DevPassNum; u32PassId++)
        {
            for (u32PortId = 0; u32PortId < pstModDev->astDevPass[u32PassId].u32OutputPortNum; u32PortId++)
            {
                pstOutputPort = &pstModDev->astDevChn[u32ChnId].astChnPass[u32PassId].pstOutputPorts[u32PortId];
                MI_SYS_BUG_ON(420, !pstOutputPort);
                if (pstOutputPort->bPortEnable)
                {
                    handle.OnPrintOut(handle, "%7d%8d%8d", u32ChnId, u32PassId, u32PortId);

                    handle.OnPrintOut(handle, "%17d%17lld", pstOutputPort->stUsrGetFifoBufQueue.queue_buf_count,
                                      mi_sys_calc_buf_size_in_queue(&pstOutputPort->stUsrGetFifoBufQueue));

                    handle.OnPrintOut(handle, "%20lld%24lld\n", pstOutputPort->u64UsrGetFifoBufQueueAddCnt,
                                      pstOutputPort->u64UsrGetFifoBufQueueDiscardCnt);
                }
            }
        }
    }

    handle.OnPrintOut(handle, "%7s%8s%8s%17s%17s\n", "ChnId", "PassId", "PortId", "workingTask_cnt", "finishedTask_cnt");

    for (u32ChnId = 0; u32ChnId < pstModDev->u32DevChnNum; u32ChnId++)
    {
        for (u32PassId = 0; u32PassId < pstModDev->u32DevPassNum; u32PassId++)
        {
            for (u32PortId = 0; u32PortId < pstModDev->astDevPass[u32PassId].u32OutputPortNum; u32PortId++)
            {
                pstOutputPort = &pstModDev->astDevChn[u32ChnId].astChnPass[u32PassId].pstOutputPorts[u32PortId];
                MI_SYS_BUG_ON(446, !pstOutputPort);
                if (pstOutputPort->bPortEnable)
                {
                    handle.OnPrintOut(handle, "%7d%8d%8d", u32ChnId, u32PassId, u32PortId);
                    handle.OnPrintOut(handle, "%17d%17d\n", MI_SYS_IMPL_GetWorkingOutputTaskCnt(pstOutputPort),
                                      MI_SYS_IMPL_GetFinishedOutputTaskCnt(pstOutputPort));
                }
            }
        }
    }

    handle.OnPrintOut(handle, "%7s%8s%8s%15s%7s%12s%12s%15s%12s\n", "ChnId", "PassId", "PortId", "GetFrame/Ms", "FPS", "FinishCnt", "RewindCnt", "GetTotalCnt", "GetOkCnt");

    for (u32ChnId = 0; u32ChnId < pstModDev->u32DevChnNum; u32ChnId++)
    {
        for (u32PassId = 0; u32PassId < pstModDev->u32DevPassNum; u32PassId++)
        {
            for (u32PortId = 0; u32PortId < pstModDev->astDevPass[u32PassId].u32OutputPortNum; u32PortId++)
            {
                pstOutputPort = &pstModDev->astDevChn[u32ChnId].astChnPass[u32PassId].pstOutputPorts[u32PortId];
                MI_SYS_BUG_ON(473, !pstOutputPort);
                if (pstOutputPort->bPortEnable)
                {
                    handle.OnPrintOut(handle, "%7d%8d%8d", u32ChnId, u32PassId, u32PortId);
                    handle.OnPrintOut(handle, "%10d/%4d%4d.%02d", pstOutputPort->stRtFRC[E_MI_SYS_FRC_OBTAIN].stFR.u32Num / 1000, pstOutputPort->stRtFRC[E_MI_SYS_FRC_OBTAIN].stFR.u32Den, pstOutputPort->stRtFRC[E_MI_SYS_FRC_OBTAIN].stFR.u32Num / pstOutputPort->stRtFRC[E_MI_SYS_FRC_OBTAIN].stFR.u32Den, (pstOutputPort->stRtFRC[E_MI_SYS_FRC_OBTAIN].stFR.u32Num * 100 / pstOutputPort->stRtFRC[E_MI_SYS_FRC_OBTAIN].stFR.u32Den) % 100);
                    handle.OnPrintOut(handle, "%12d%12d%15d%12d\n", pstOutputPort->u32FinishCnt, pstOutputPort->u32RewindCnt, pstOutputPort->u32GetTotalCnt, pstOutputPort->u32GetOkCnt);
                }
            }
        }
    }

    if (gstDebugFrc.bEnableDebugFRC)
    {
        E_MI_SYS_FRC_TYPE_e index;

        handle.OnPrintOut(handle, "%7s%8s%8s", "ChnId", "PassId", "PortId");
        for (index = E_MI_SYS_FRC_APPLY; index < E_MI_SYS_FRC_MAX; index++)
        {
            handle.OnPrintOut(handle, "    Frame[%d]/Ms FPS[%d]", index, index);
        }
        handle.OnPrintOut(handle, "\n");

        for (u32ChnId = 0; u32ChnId < pstModDev->u32DevChnNum; u32ChnId++)
        {
            for (u32PassId = 0; u32PassId < pstModDev->u32DevPassNum; u32PassId++)
            {
                for (u32PortId = 0; u32PortId < pstModDev->astDevPass[u32PassId].u32OutputPortNum; u32PortId++)
                {
                    pstOutputPort = &pstModDev->astDevChn[u32ChnId].astChnPass[u32PassId].pstOutputPorts[u32PortId];
                    MI_SYS_BUG_ON(512, !pstOutputPort);
                    if (pstOutputPort->bPortEnable)
                    {
                        handle.OnPrintOut(handle, "%7d%8d%8d", u32ChnId, u32PassId, u32PortId);
                        for (index = E_MI_SYS_FRC_APPLY; index < E_MI_SYS_FRC_MAX; index++)
                        {
                            handle.OnPrintOut(handle, "%10d/%4d%4d.%02d", pstOutputPort->stRtFRC[index].stFR.u32Num / 1000, pstOutputPort->stRtFRC[index].stFR.u32Den, pstOutputPort->stRtFRC[index].stFR.u32Num / pstOutputPort->stRtFRC[index].stFR.u32Den, (pstOutputPort->stRtFRC[index].stFR.u32Num * 100 / pstOutputPort->stRtFRC[index].stFR.u32Den) % 100);
                        }
                        handle.OnPrintOut(handle, "\n");
                    }
                }
            }
        }
    }

    handle.OnPrintOut(handle,
                      "\n----------------------------------------BindPeerInputPortList---------------------------------------\n");

    handle.OnPrintOut(handle, "%7s%8s%8s%8s%16s%18s%12s%13s%10s%13s%8s\n", "ChnId", "PassId", "PortId", "Enable",
                      "bind_module_id", "bind_module_name", "bind_ChnId", "bind_PortId", "bind_Type",
                      "bind_Param", "enable");

    for (u32ChnId = 0; u32ChnId < pstModDev->u32DevChnNum; u32ChnId++)
    {
        for (u32PassId = 0; u32PassId < pstModDev->u32DevPassNum; u32PassId++)
        {
            for (u32PortId = 0; u32PortId < pstModDev->astDevPass[u32PassId].u32OutputPortNum; u32PortId++)
            {
                pstOutputPort = &pstModDev->astDevChn[u32ChnId].astChnPass[u32PassId].pstOutputPorts[u32PortId];
                MI_SYS_BUG_ON(543, !pstOutputPort);

                CamOsTsemDown(&pstOutputPort->stBindedInputListSemlock);
                CAM_OS_LIST_FOR_EACH(pos, &pstOutputPort->stBindPeerInputPortList)
                {
                    pstInputPort = CAM_OS_LIST_ENTRY(pos, MI_SYS_InputPort_t, stBindRelationShipList);
                    MI_SYS_BUG_ON(549, pstInputPort->pstBindPeerOutputPort !=pstOutputPort);
                    _MI_SYS_IMPL_ModuleIdToPrefixName(pstInputPort->pstChnPass->pstDevChn->pstModDev->eModuleId,
                                                      bind_module_name);

                    handle.OnPrintOut(handle, "%7d%8d%8d%8d%16d%18s%12d%13d%10d%13d%8d\n", u32ChnId, u32PassId,
                                      u32PortId, pstOutputPort->bPortEnable,
                                      pstInputPort->pstChnPass->pstDevChn->pstModDev->eModuleId, bind_module_name,
                                      pstInputPort->pstChnPass->pstDevChn->u32ChannelId, pstInputPort->u32PortId,
                                      pstInputPort->eBindType, pstInputPort->stBindParam.u32BindParam,
                                      pstInputPort->bPortEnable);
                }
                CamOsTsemUp(&pstOutputPort->stBindedInputListSemlock);
            }
        }
    }

    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_DumpDevCommonInfo(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_SYS_ModDev_t *pstModDev = (MI_SYS_ModDev_t *)pUsrData;
    MI_U32 u32ChnId;
    MI_U32 enabledChnNum = 0;
    MI_U32 u32PassId;
    char u8ModuleName[32] = {0};

    handle.OnPrintOut = OnPrintOut_linux_seq_write;
    _MI_SYS_IMPL_ModuleIdToPrefixName(pstModDev->eModuleId, u8ModuleName);

    handle.OnPrintOut(handle,
                      "\n-----------------------------------------Common info for %s-----------------------------------------\n",
                      u8ModuleName);

    for (u32ChnId = 0; u32ChnId < pstModDev->u32DevChnNum; u32ChnId++)
    {
        if (pstModDev->astDevChn[u32ChnId].bChnEnable)
        {
            enabledChnNum++;
        }
    }

    handle.OnPrintOut(handle, "%8s%10s%9s%11s%12s%13s\n", "ChnNum", "EnChnNum", "PassNum", "InPortNum", "OutPortNum",
                      "CollectSize");
    handle.OnPrintOut(handle, "%8d%10d%9d%11d%12d%13d\n", pstModDev->u32DevChnNum, enabledChnNum,
                      pstModDev->u32DevPassNum, pstModDev->u32DevInputPortNum, pstModDev->u32DevOutputPortNum,
                      pstModDev->stAllocatorCollection.collection_size);

    handle.OnPrintOut(handle, "\n----------------------CMDQ kickoff counter-----------------------\n");
    for (u32PassId = 0; u32PassId < pstModDev->u32DevPassNum; u32PassId++)
    {
        if (!pstModDev->astDevPass[u32PassId].pstLoggedRT)
        {
            continue;
        }
        if (!pstModDev->astDevPass[u32PassId].pstLoggedRT->pCmdInf)
        {
            continue;
        }

        handle.OnPrintOut(handle, "%8s%12s%16s%16s%16s\n", "PassId", "CmdqId", "TotalKickoff", "KickoffFence", "Idle");
        handle.OnPrintOut(handle, "%8d%12d%16d%16d%16d\n", u32PassId,
                          pstModDev->astDevPass[u32PassId].pstLoggedRT->pCmdInf->s32CmdqId,
                          pstModDev->astDevPass[u32PassId].pstLoggedRT->pCmdInf->u32TotalKickoffCnt,
                          pstModDev->astDevPass[u32PassId].pstLoggedRT->pCmdInf->u16LastKickOffFence,
                          pstModDev->astDevPass[u32PassId].pstLoggedRT->pCmdInf->u32TotalIdleBeforeKickoffCnt);
    }

    handle.OnPrintOut(handle, "%7s%20s%15s\n", "DevId", "current_buf_size", "Peak_buf_size");
    handle.OnPrintOut(handle, "%7x", pstModDev->u32DevId);
    handle.OnPrintOut(handle, "%20x", CamOsAtomicRead(&pstModDev->s32DevUsdCurrentBufSize));
    handle.OnPrintOut(handle, "%15x\n", CamOsAtomicRead(&pstModDev->s32DevUsdPeakBufSize));
    handle.OnPrintOut(handle, "%7s\n", "each dev buf info:");
    MI_SYS_IMPL_DumpBufInfo(handle, E_MI_SYS_DATA_TYPE_DEV, pstModDev);

    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_DumpChnCommonInfo(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_SYS_ModDev_t *pstModDev = (MI_SYS_ModDev_t *)pUsrData;
    MI_U32 u32PortId;
    MI_U32 u32EnabledNum;
    MI_U32 u32ChnId;
    MI_U32 u32PassId;
    char u8ModuleName[32] = {0};

    handle.OnPrintOut = OnPrintOut_linux_seq_write;
    _MI_SYS_IMPL_ModuleIdToPrefixName(pstModDev->eModuleId, u8ModuleName);

    handle.OnPrintOut(handle,
                      "\n------------------------------Common info for%s only dump enabled chn------------------------------\n",
                      u8ModuleName);

    handle.OnPrintOut(handle, "%7s%8s%10s%11s%13s\n", "ChnId", "PassNum", "EnInPNum", "EnOutPNum", "MMAHeapName");

    for (u32ChnId = 0; u32ChnId < pstModDev->u32DevChnNum; u32ChnId++)
    {
        if (pstModDev->astDevChn[u32ChnId].bChnEnable)
        {
            for (u32PassId = 0; u32PassId < pstModDev->u32DevPassNum; u32PassId++)
            {
                handle.OnPrintOut(handle, "%7d", u32ChnId);
                handle.OnPrintOut(handle, "%8d", u32PassId);
                u32EnabledNum = 0;
                for (u32PortId = 0; u32PortId < pstModDev->u32DevInputPortNum; u32PortId++)
                {
                    MI_SYS_InputPort_t *pstInputPort =
                        &pstModDev->astDevChn[u32ChnId].astChnPass[u32PassId].pstInputPorts[u32PortId];

                    if (pstInputPort && pstInputPort->bPortEnable)
                    {
                        u32EnabledNum++;
                    }
                }
                handle.OnPrintOut(handle, "%8d", u32EnabledNum);

                u32EnabledNum = 0;
                for (u32PortId = 0; u32PortId < pstModDev->astDevPass[u32PassId].u32OutputPortNum; u32PortId++)
                {
                    MI_SYS_OutputPort_t *pstOutputPort =
                        &pstModDev->astDevChn[u32ChnId].astChnPass[u32PassId].pstOutputPorts[u32PortId];

                    if (pstOutputPort && pstOutputPort->bPortEnable)
                    {
                        u32EnabledNum++;
                    }
                }
                handle.OnPrintOut(handle, "%11d", u32EnabledNum);

                handle.OnPrintOut(handle, "%13s\n", pstModDev->astDevChn[u32ChnId].pu8MMAHeapName);
            }
        }
    }

    for (u32ChnId = 0; u32ChnId < pstModDev->u32DevChnNum; u32ChnId++)
    {
        if (pstModDev->astDevChn[u32ChnId].bChnEnable)
        {
            handle.OnPrintOut(handle, "%7s%20s%15s%10s\n", "ChnId", "current_buf_size", "Peak_buf_size", "user_pid");
            handle.OnPrintOut(handle, "%7x", u32ChnId);
            handle.OnPrintOut(handle, "%20x", CamOsAtomicRead(&pstModDev->astDevChn[u32ChnId].s32ChnUsdCurrentBufSize));
            handle.OnPrintOut(handle, "%15x", CamOsAtomicRead(&pstModDev->astDevChn[u32ChnId].s32ChnUsdPeakBufSize));
            handle.OnPrintOut(handle, "%10d\n", pstModDev->astDevChn[u32ChnId].s32Pid);
            handle.OnPrintOut(handle, "%7s\n", "each chn buf info:");
            MI_SYS_IMPL_DumpBufInfo(handle, E_MI_SYS_DATA_TYPE_CHN, &pstModDev->astDevChn[u32ChnId]);
        }
    }

    for (u32ChnId = 0; u32ChnId < pstModDev->u32DevChnNum; u32ChnId++)
    {
        if (pstModDev->astDevChn[u32ChnId].bChnEnable)
        {
            for (u32PassId = 0; u32PassId < pstModDev->u32DevPassNum; u32PassId++)
            {
                MI_SYS_CHNPASS_OPS_TYPE eOps;
                MI_SYS_ChnPass_t *pstChnPass = &pstModDev->astDevChn[u32ChnId].astChnPass[u32PassId];

                if (!_MI_SYS_IMPL_IsChnPassUsed(pstChnPass))
                    continue;

                handle.OnPrintOut(handle, "---------------------------------chn%u pass%u pipeline delay in us---------------------------------\n", u32ChnId, u32PassId);
                handle.OnPrintOut(handle, "%30s%15s%15s%15s%15s\n", "Flow", "Min", "Max", "Avg", "Diff");
                for (eOps = MI_SYS_CHNOPS_PREPROCESS_INPUTTASK; eOps < MI_SYS_CHNOPS_MAX; eOps++)
                {
                    handle.OnPrintOut(handle, "%30s%15lld%15lld%15lld%15lld\n", _MI_SYS_IMPL_ChnPass_ActionName(eOps),
                                      pstChnPass->stChnPassPerfStatics.astContentPipeDelayInUS[eOps].u64MinTimeInUS,
                                      pstChnPass->stChnPassPerfStatics.astContentPipeDelayInUS[eOps].u64MaxTimeInUS,
                                      pstChnPass->stChnPassPerfStatics.astContentPipeDelayInUS[eOps].u64AvgTimeInUS,
                                      pstChnPass->stChnPassPerfStatics.astContentPipeDelayInUS[eOps].u64DiffTimeInUS);
                }
            }
        }
    }

    return MI_SUCCESS;
}
static DRV_PROC_INTFPARAM *procIntfParam;

MI_S32 _MI_SYS_IMPL_Drv_Proc_RegisterParam(DRV_PROC_INTFPARAM *param)
{
    if (NULL == param || NULL == param->addDevfun || NULL == param->rmvDevfun)
    {
        return MI_ERR_SYS_FAILED;
    }

    procIntfParam = param;
    return MI_SUCCESS;
}

void _MI_SYS_IMPL_Drv_Proc_UnRegisterParam(void)
{
    procIntfParam = NULL;
}

DRV_PROC_ITEM_S *_MI_SYS_IMPL_Drv_Proc_AddDev(MI_U8 *entry_name, DRV_PROC_EX_S *pfnOpt, void *data, struct proc_dir_entry *proc_dir_entry)
{
    if (procIntfParam && procIntfParam->addDevfun)
    {
        return procIntfParam->addDevfun((char *)entry_name, pfnOpt, (mi_sys_ModuleDevProcfsOps_t *)data, proc_dir_entry);
    }

    return NULL;
}

void _MI_SYS_IMPL_Drv_Proc_RemoveDev(char *entry_name)
{
    if (procIntfParam && procIntfParam->rmvDevfun)
    {
        procIntfParam->rmvDevfun(entry_name);
    }
}

static MI_S32 _MI_SYS_IMPL_Common_Help(struct seq_file *q)
{
    DRV_PROC_ITEM_S *pstProcItem;
    MI_SYS_DEBUG_HANDLE_t handle;
    char module_name[20];

    handle.file = (void *)q;
    handle.OnPrintOut = OnPrintOut_linux_vprintk;
    pstProcItem = q->private;
    _MI_SYS_IMPL_ModuleIdToPrefixName(pstProcItem->pstModDev->eModuleId, module_name);
    handle.OnPrintOut(handle, "-------------------------------%s start----------------------------------\n", __FUNCTION__);

    handle.OnPrintOut(handle, "entry_name=%s  eModuleId=0x%x  DevId=0x%x   InputPortNum=0x%x   OutputPortNum=0x%x\n",
                      pstProcItem->entry_name, pstProcItem->pstModDev->eModuleId, pstProcItem->pstModDev->u32DevId,
                      pstProcItem->pstModDev->u32DevInputPortNum, pstProcItem->pstModDev->u32DevOutputPortNum);

    handle.OnPrintOut(handle, "use     cat /proc/mi_modules/%s/%s     to get attr supported by MI_SYS and this module\n",
                      module_name, pstProcItem->entry_name);

    handle.OnPrintOut(handle, "use     echo help > /proc/mi_modules/%s/%s     to get help\n", module_name,
                      pstProcItem->entry_name);

    handle.OnPrintOut(handle,
                      "use     echo dump_buffer parameter1 parameter2 parameter3 parameter4  parameter5 parameter6 > /proc/mi_modules/%s/%s     to dump buffer by MI_SYS\n",
                      module_name, pstProcItem->entry_name);

    handle.OnPrintOut(handle, "                         parameter1  chn_id: means channel id.\n");
    handle.OnPrintOut(handle, "                         parameter2  port_type: value is \"iport\" or \"oport\".\n");
    handle.OnPrintOut(handle, "                         parameter3  port_id: means port id of this channel.\n");
    handle.OnPrintOut(handle,
                      "                         parameter4  Queue_name:for input port ,only can be \"UsrInject\" or  \"BindInput\";for output port ,only support \"UsrGetFifo\".\n");

    handle.OnPrintOut(handle,
                      "                         parameter5  path:result file is stored in which dir,should be absolute path.\n");

    handle.OnPrintOut(handle,
                      "                         parameter6  end_method:When will end dump process.only support \"bufnum=xxx\" ,or \"time=xxx\"(here unit is ms) or \"start/end\" pair.\n");

    handle.OnPrintOut(handle, "\n");
    handle.OnPrintOut(handle,
                      "use     echo reset_counter [cmdq] [passid] > /proc/mi_modules/%s/%s     to reset debug counters\n",
                      module_name, pstProcItem->entry_name);

    handle.OnPrintOut(handle, "-------------------------------%s end----------------------------------\n", __FUNCTION__);

    return MI_SUCCESS;
}

MI_S32 OnPrintOut_linux_vprintk(MI_SYS_DEBUG_HANDLE_t handle, char *data, ...)
{
    va_list arg_ptr;

    va_start(arg_ptr, data);
    vprintk(data, arg_ptr);
    va_end(arg_ptr);

    return MI_SUCCESS;
}

MI_S32 OnPrintOut_linux_seq_write(MI_SYS_DEBUG_HANDLE_t handle, char *data, ...)
{
    struct seq_file *seq = (struct seq_file *)handle.file;
    va_list arg_ptr;

    MI_SYS_BUG_ON(828, !handle.file);

    va_start(arg_ptr, data);
    seq_vprintf(seq, data, arg_ptr);
    va_end(arg_ptr);

    return MI_SUCCESS;
}

ssize_t MI_SYS_BufQueueStatus_IMPL_ProcWrite(struct file *file, const char *buf, size_t count, loff_t *ppos)
{
    DBG_WRN(841, "%s not support !!!do nothing!!!\n", __FUNCTION__);

    return count;
}

int MI_SYS_BufQueueStatus_IMPL_ProcRead(struct seq_file *s, void *pArg)
{
    MI_SYS_ModDev_t *pstModDev;
    struct CamOsListHead_t *pos;
    MI_SYS_DEBUG_HANDLE_t handle;
    MI_U32 u32ChnId;
    MI_U32 u32PortId;
    MI_U32 u32PassId;
    MI_SYS_InputPort_t *pstInputPort;
    MI_SYS_OutputPort_t *pstOutputPort;

    handle.file = (void *)s;
    handle.OnPrintOut = OnPrintOut_linux_seq_write;

    CamOsTsemDown(&mi_sys_global_dev_list_semlock);

    handle.OnPrintOut(handle, "dump Queues in input port only for enabled port:\n");
    handle.OnPrintOut(handle, "%8s%8s%7s%12s%16s%16s%17s\n", "ModId", "DevId", "ChnId", "PassId", "InPortId",
                      "UsrInjectQ_cnt", "BindInQ_cnt", "InputPendingQueueSize");

    CAM_OS_LIST_FOR_EACH(pos, &mi_sys_global_dev_list)
    {
        pstModDev = CAM_OS_LIST_ENTRY(pos, MI_SYS_ModDev_t, listModDev);
        MI_SYS_BUG_ON(878, !pstModDev);

        for (u32ChnId = 0; u32ChnId < pstModDev->u32DevChnNum; u32ChnId++)
        {
            for (u32PassId = 0; u32PassId < pstModDev->u32DevPassNum; u32PassId++)
            {
                for (u32PortId = 0; u32PortId < pstModDev->astDevPass[u32PassId].u32InputPortNum; u32PortId++)
                {
                    pstInputPort = &pstModDev->astDevChn[u32ChnId].astChnPass[u32PassId].pstInputPorts[u32PortId];
                    MI_SYS_BUG_ON(887, !pstInputPort);
                    if (pstInputPort->bPortEnable)
                    {
                        handle.OnPrintOut(handle, "%8d%8d", pstModDev->eModuleId, pstModDev->u32DevId);
                        handle.OnPrintOut(handle, "%7d%12d%12d", u32ChnId, u32PassId, u32PortId);
                        handle.OnPrintOut(handle, "%16d",
                                          CamOsAtomicRead(&pstInputPort->usrInputPortBufQueueInjectBufCnt));

                        handle.OnPrintOut(handle, "%16d",
                                          CamOsAtomicRead(&pstInputPort->usrInputPortBufQueuePipeInBufCnt));

                        handle.OnPrintOut(handle, "%17lld\n", mi_sys_calc_inputport_pending_buflist_size(pstInputPort));
                    }
                }
            }
        }
    }

    handle.OnPrintOut(handle, "dump Queues in output port only for enabled port:\n");
    handle.OnPrintOut(handle, "%8s%8s%7s%12s%20s%20s%17s%17s\n", "ModId", "DevId", "ChnId", "PassId", "OutPortId",
                      "DrvBkRefFifoQ_cnt", "DrvBkRefFifoQ_size", "UsrGetFifoQ_cnt", "UsrGetFifoQ_size");

    CAM_OS_LIST_FOR_EACH(pos, &mi_sys_global_dev_list)
    {
        pstModDev = CAM_OS_LIST_ENTRY(pos, MI_SYS_ModDev_t, listModDev);
        MI_SYS_BUG_ON(913, !pstModDev);

        for (u32ChnId = 0; u32ChnId < pstModDev->u32DevChnNum; u32ChnId++)
        {
            for (u32PassId = 0; u32PassId < pstModDev->u32DevPassNum; u32PassId++)
            {
                for (u32PortId = 0; u32PortId < pstModDev->astDevPass[u32PassId].u32OutputPortNum; u32PortId++)
                {
                    MI_SYS_BUG_ON(921, pstModDev->u32DevPassNum < 1);
                    pstOutputPort = &pstModDev->astDevChn[u32ChnId].astChnPass[u32PassId].pstOutputPorts[u32PortId];
                    MI_SYS_BUG_ON(923, !pstOutputPort);
                    if (pstOutputPort->bPortEnable)
                    {
                        handle.OnPrintOut(handle, "%8d%8d", pstModDev->eModuleId, pstModDev->u32DevId);
                        handle.OnPrintOut(handle, "%7d%12d%12d", u32ChnId, u32PassId, u32PortId);
                        handle.OnPrintOut(handle, "%20d%20lld", pstOutputPort->stDrvBkRefFifoQueue.queue_buf_count,
                                          mi_sys_calc_buf_size_in_queue(&pstOutputPort->stDrvBkRefFifoQueue));
                        handle.OnPrintOut(handle, "%17d%17lld\n", pstOutputPort->stUsrGetFifoBufQueue.queue_buf_count,
                                          mi_sys_calc_buf_size_in_queue(&pstOutputPort->stUsrGetFifoBufQueue));
                    }

                    if (u32PortId < pstModDev->u32DevPassNum - 1)
                    {
                        break;
                    }
                }
            }
        }
    }

    CamOsTsemUp(&mi_sys_global_dev_list_semlock);

    return 0;
}

static MI_S32 _MI_SYS_IMPL_ParseStringsStart(MI_U8 *pStr, MI_U8 **argv)
{
    MI_U8 *pStr1 = pStr;
    MI_U8 *pStr2;
    MI_U8 u8CmdSize;
    MI_U8 i = 0;

    /* the caller has 20 places */
    while (i < 20)
    {
        while (*pStr1 == ' ')
        {
            pStr1++;
        }
        pStr2 = pStr1;
        while (*pStr2 != ' ' && *pStr2 != '\0' && *pStr2 != '\t' && *pStr2 != '\n' && *pStr2 != '\r')
        {
            pStr2++;
        }
        u8CmdSize = pStr2 - pStr1;
        if (u8CmdSize == 0)
            break;

        argv[i] = CamOsMemAlloc(u8CmdSize + 1);
        MI_SYS_BUG_ON(1221, !argv[i]);
        strncpy((char *)argv[i], (char *)pStr1, u8CmdSize);
        argv[i][u8CmdSize] = '\0';
        i++;
        pStr1 = pStr2;
    }

    return i;
}

static MI_S32 _MI_SYS_IMPL_ParseStringsEnd(MI_U8 argc, MI_U8 **argv)
{
    MI_U8 i;

    MI_SYS_BUG_ON(1240, !argc);

    for (i = 0; i < argc; i++)
    {
        MI_SYS_BUG_ON(1244, !argv[i]);
        CamOsMemRelease(argv[i]);
    }

    return MI_SUCCESS;
}

void _MI_SYS_IMPL_CommonRegCmd(MI_U8 *u8Cmd, MI_U8 u8MaxPara, MI_S32 (*fpExecCmd)(MI_SYS_DEBUG_HANDLE_t, MI_U32, MI_U8, MI_U8 **, void *), MI_SYS_ModDev_t *pstModDev)
{
    MI_U8 aszBuf[16];
    MI_U8 prefix_name[10];

    MI_SYS_BUG_ON(1256, !fpExecCmd);
    MI_SYS_BUG_ON(1257, !u8Cmd);
    MI_SYS_BUG_ON(1258, !pstModDev);
    MI_SYS_BUG_ON(1259, pstModDev->eModuleId >= E_MI_MODULE_ID_MAX);

    memset(aszBuf, 0, sizeof(aszBuf));
    memset(prefix_name, 0, sizeof(prefix_name));
    _MI_SYS_IMPL_ModuleIdToPrefixName(pstModDev->eModuleId, (char *)prefix_name);
    CamOsSnprintf((char *)aszBuf, sizeof(aszBuf), "%s%d", prefix_name, pstModDev->u32DevId);

    if (procIntfParam && procIntfParam->addDevCmdfun)
    {
        procIntfParam->addDevCmdfun(u8Cmd, u8MaxPara, fpExecCmd, aszBuf);
    }
}

void _MI_SYS_IMPL_CommonClearCmd(MI_SYS_ModDev_t *pstModDev)
{
    MI_U8 aszBuf[16];
    MI_U8 prefix_name[10];

    MI_SYS_BUG_ON(1277, !pstModDev);
    MI_SYS_BUG_ON(1278, pstModDev->eModuleId >= E_MI_MODULE_ID_MAX);

    memset(aszBuf, 0, sizeof(aszBuf));
    memset(prefix_name, 0, sizeof(prefix_name));
    _MI_SYS_IMPL_ModuleIdToPrefixName(pstModDev->eModuleId, (char *)prefix_name);
    CamOsSnprintf((char *)aszBuf, sizeof(aszBuf), "%s%d", prefix_name, pstModDev->u32DevId);

    if (procIntfParam && procIntfParam->addDevfun)
    {
        procIntfParam->clearDevCmdfun(aszBuf);
    }
}

static MI_S32 _MI_SYS_IMPL_OnModExecHelp(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    struct seq_file *q = (struct seq_file *)handle.file;
    DRV_PROC_ITEM_S *pstProcItem = q->private;
    mi_sys_ModuleDevProcfsOps_t *pstModuleProcfsOps;

    if (_MI_SYS_IMPL_Common_Help(q) != MI_SUCCESS)
    {
        return MI_ERR_SYS_BUSY;
    }

    pstModuleProcfsOps = &pstProcItem->Ops;
    if (pstModuleProcfsOps->OnHelp)
    {
        return pstModuleProcfsOps->OnHelp(handle, u32DevId, pUsrData);
    }

    return MI_SUCCESS;
}

static inline int str2val(char *str, unsigned int str_len, unsigned int *data)
{
    unsigned int i, d, dat, weight;

    dat = 0;
    if (str[0] == '0' && (str[1] == 'x' || str[1] == 'X'))
    {
        i = 2;
        weight = 16;
    }
    else
    {
        i = 0;
        weight = 10;
    }

    for (; i < str_len; i++)
    {
        if (str[i] < 0x20)
            break;

        if (weight == 16 && str[i] >= 'a' && str[i] <= 'f')
        {
            d = str[i] - 'a' + 10;
        }
        else if (weight == 16 && str[i] >= 'A' && str[i] <= 'F')
        {
            d = str[i] - 'A' + 10;
        }
        else if (str[i] >= '0' && str[i] <= '9')
        {
            d = str[i] - '0';
        }
        else
        {
            return -1;
        }

        dat = dat * weight + d;
    }

    *data = dat;

    return 0;
}

static MI_S32 _MI_SYS_IMPL_DumpBufferParCheck(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv,
                                                     MI_SYS_ModDev_t *pstModDev)
{
    MI_U32 u32ChnId = 0;
    MI_U32 u32PortId = 0;
    MI_U8 module_name[20];
    int i;

    _MI_SYS_IMPL_ModuleIdToPrefixName(pstModDev->eModuleId, (char *)module_name);

    if (argc != 7)
    {
        handle.OnPrintOut(handle, "support and only support %d parameters!\n", 6);
        handle.OnPrintOut(handle, "such as:\n");
        handle.OnPrintOut(handle,
                          "echo dump_buffer channel_id port_type port_id Queue_name path stop_method > /proc/mi_modules/%s/%s%d\n",
                          module_name, module_name, u32DevId);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }

    for (i = 1; i < 7; i++)
    {
        handle.OnPrintOut(handle, "argv[%d]=%s \n", i, argv[i]);
    }

    str2val((char *)argv[1], strlen((char *)argv[1]), &u32ChnId);

    if (u32ChnId >= pstModDev->u32DevChnNum)
    {
        handle.OnPrintOut(handle, "u32ChnId %u should less than %u !!!\n", u32ChnId, pstModDev->u32DevChnNum);
        return MI_ERR_SYS_INVALID_CHNID;
    }

    if (!strncmp("iport", (char *)argv[2], strlen("iport")))
    {
        str2val((char *)argv[3], strlen((char *)argv[3]), &u32PortId);
        if (u32PortId >= pstModDev->u32DevInputPortNum)
        {
            handle.OnPrintOut(handle, "%s:%d  u32PortId %u  is larger than u32InputPortNum  %u\n", __FUNCTION__, 1394,
                              u32PortId, pstModDev->u32DevInputPortNum);
            return MI_ERR_SYS_FAILED;
        }

        if (strncmp("UsrInject", (char *)argv[4], strlen("UsrInject")) && strncmp("BindInput", (char *)argv[4], strlen("BindInput")))
        {
            handle.OnPrintOut(handle, "%s:%d\n", __FUNCTION__, 1400);
            return MI_ERR_SYS_ILLEGAL_PARAM;
        }
    }
    else if (!strncmp("oport", (char *)argv[2], strlen("oport")))
    {
        str2val((char *)argv[3], strlen((char *)argv[3]), &u32PortId);
        if (u32PortId >= pstModDev->u32DevOutputPortNum)
        {
            handle.OnPrintOut(handle, "%s:%d\n", __FUNCTION__, 1409);
            return MI_ERR_SYS_FAILED;
        }

        if (strncmp("UsrGetFifo", (char *)argv[4], strlen("UsrGetFifo")))
        {
            handle.OnPrintOut(handle, "%s:%d\n", __FUNCTION__, 1415);
            return MI_ERR_SYS_ILLEGAL_PARAM;
        }
    }
    else
    {
        handle.OnPrintOut(handle, "%s:%d\n", __FUNCTION__, 1421);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }

    if (strncmp("bufnum=", (char *)argv[6], strlen("bufnum=")) && strncmp("time=", (char *)argv[6], strlen("time="))
        && strncmp("start", (char *)argv[6], strlen("start")) && strncmp("end", (char *)argv[6], strlen("end")))
    {
        handle.OnPrintOut(handle, "%s:%d\n", __FUNCTION__, 1430);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }

    return MI_SUCCESS;
}

MI_S32 dump_buf_data(MI_U32 index, struct queue_dump_buf_cmd_info *dump_buf_cmd_info, MI_SYS_BufRef_t *pstBufRef)
{
    mm_segment_t old_fs;
    struct file *fp;
    MI_PHY phyAddr;
    MI_U32 u32BufSize;
    char path_file_name_buf[256];
    char tmp_buf[100];
    MI_S32 current_name_length;
    int ret;
    unsigned long long start_addr;
    struct sg_table *sg_table;
    void *kern_vmap_ptr;

    if (dump_buf_cmd_info->force_stop)
    {
        return MI_SUCCESS;
    }

    strncpy(path_file_name_buf, dump_buf_cmd_info->path, strlen(dump_buf_cmd_info->path));
    current_name_length = strlen(dump_buf_cmd_info->path);
    if (path_file_name_buf[current_name_length - 1] != '/')
    {
        path_file_name_buf[current_name_length] = '/';
        current_name_length++;
    }

    sprintf(tmp_buf, "%s__%u__%u__%s__%u__%s", dump_buf_cmd_info->module_name, dump_buf_cmd_info->u32DevId,
            dump_buf_cmd_info->u32ChnId,
            dump_buf_cmd_info->port_type == E_MI_MODULE_DUMP_BUFFER_INPUT_PORT ? "iport" : "oport",
            dump_buf_cmd_info->port_id,
            dump_buf_cmd_info->Queue_name == E_MI_MODULE_DUMP_BUFFER_Queue_UsrInject ? "UsrInject"
            : (dump_buf_cmd_info->Queue_name == E_MI_MODULE_DUMP_BUFFER_Queue_BindInput ? "BindInput" : "GetFifo"));
    strncpy(path_file_name_buf + current_name_length, tmp_buf, strlen(tmp_buf));
    current_name_length += strlen(tmp_buf);

    if (pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_RAW)
    {
        phyAddr = pstBufRef->bufinfo.stRawData.phyAddr;
        u32BufSize = pstBufRef->bufinfo.stRawData.u32BufSize;
        sprintf(tmp_buf, "%s__%u__%u__%llu.bin", "RAW", index, u32BufSize, pstBufRef->bufinfo.u64Pts);
    }
    else if (pstBufRef->bufinfo.eBufType == E_MI_SYS_BUFDATA_FRAME)
    {
        phyAddr = pstBufRef->bufinfo.stFrameData.phyAddr[0];
        u32BufSize = pstBufRef->bufinfo.stFrameData.u32BufSize;
        sprintf(tmp_buf, "%s__%u__%hu__%hu__%llu.bin", "FRAME", index, pstBufRef->bufinfo.stFrameData.u16Width,
                pstBufRef->bufinfo.stFrameData.u16Height, pstBufRef->bufinfo.u64Pts);
    }
    else
    {
        MI_SYS_BUG_ON(1499, 1);
    }

    strncpy(path_file_name_buf + current_name_length, tmp_buf, strlen(tmp_buf));
    current_name_length += strlen(tmp_buf);

    path_file_name_buf[current_name_length] = '\0';

    DBG_WRN(1509, "%s:%d  path_file_name_buf=%s\n", __FUNCTION__, 1509, path_file_name_buf);

    if (u32BufSize == 0)
    {
        DBG_ERR(1513, "dump fail, the u32BufSize = %d\n", u32BufSize);
        return MI_ERR_SYS_FAILED;
    }

    start_addr = mi_sys_Miu2Cpu_BusAddr(phyAddr);

    sg_table = CamOsMemAlloc(sizeof(struct sg_table));
    if (!sg_table)
    {
        DBG_ERR(1523, " fail\n");
        return MI_ERR_SYS_FAILED;
    }
    if (sg_alloc_table(sg_table, 1, GFP_KERNEL))
    {
        DBG_ERR(1529, " fail\n");
        CamOsMemRelease(sg_table);
        return MI_ERR_SYS_FAILED;
    }
    MI_SYS_BUG_ON(1534, start_addr&~PAGE_MASK);

    sg_set_page(sg_table->sgl, pfn_to_page(__phys_to_pfn(start_addr)), PAGE_ALIGN(u32BufSize), 0);

    ret = mi_sys_buf_mgr_vmap_kern(sg_table, &kern_vmap_ptr, 1);
    sg_free_table(sg_table);
    CamOsMemRelease(sg_table);
    if (ret != MI_SUCCESS)
    {
        DBG_ERR(1545, " fail\n");
        return ret;
    }

    MI_SYS_BUG_ON(1551, !kern_vmap_ptr);
    DBG_INFO(1552, "[debug][%s:%d]\n", __FUNCTION__, 1552);

    old_fs = get_fs();
    set_fs(KERNEL_DS);
    fp = filp_open(path_file_name_buf, O_WRONLY | O_CREAT | O_TRUNC, 0777);
    if (IS_ERR(fp))
    {
        DBG_ERR(1559, "filp_open fail   PTR_ERR_fp = %d\n", (int)PTR_ERR(fp));
        set_fs(old_fs);
        return MI_ERR_SYS_FAILED;
    }

    ret = vfs_write(fp, (const char __user *)kern_vmap_ptr, u32BufSize, &fp->f_pos);

    mi_sys_buf_mgr_vunmap_kern(kern_vmap_ptr);

    filp_close(fp, NULL);

    set_fs(old_fs);

    if (ret != u32BufSize)
    {
        DBG_ERR(1573, " fail\n");
        return MI_ERR_SYS_FAILED;
    }

    return MI_SUCCESS;
}

MI_S32 Dump_Buffer_by_Queue(struct queue_dump_buf_cmd_info *dump_buf_cmd_info, MI_SYS_BufferQueue_t *pstQueue)
{
    MI_SYS_BufRef_t *pstBufRef;
    struct CamOsListHead_t *pos;
    MI_S32 ret = MI_SUCCESS;

    MI_SYS_BUG_ON(1592, !pstQueue);

    MI_SYS_BUG_ON(1595, in_interrupt());

    if (dump_buf_cmd_info->bufnum != -1)
    {
        MI_S32 need_bufnum = dump_buf_cmd_info->bufnum;

        MI_S32 timeout_cnt = 500;

        while (need_bufnum > 0 && !dump_buf_cmd_info->force_stop)
        {
            DBG_INFO(1606, "[debug][%s:%d]   need_bufnum=%d    dump_buf_cmd_info->bufnum=%d\n", __FUNCTION__, 1606,
                     need_bufnum, dump_buf_cmd_info->bufnum);

            CamOsMutexLock(&pstQueue->mtx);
            CAM_OS_LIST_FOR_EACH(pos, &pstQueue->list)
            {
                pstBufRef = CAM_OS_LIST_ENTRY(pos, MI_SYS_BufRef_t, list);
                if (!pstBufRef->is_dumped)
                {
                    ret = dump_buf_data(dump_buf_cmd_info->bufnum - need_bufnum, dump_buf_cmd_info, pstBufRef);
                    if (ret != MI_SUCCESS)
                    {
                        CamOsMutexUnlock(&pstQueue->mtx);
                        return ret;
                    }
                    need_bufnum--;
                    pstBufRef->is_dumped = TRUE;
                    if (need_bufnum == 0 || dump_buf_cmd_info->force_stop)
                    {
                        DBG_INFO(1626, "[debug][%s:%d]  \n", __FUNCTION__, 1626);
                        CamOsMutexUnlock(&pstQueue->mtx);
                        return ret;
                    }
                }
            }
            pstQueue->dump_buffer_wq_cond = FALSE;
            CamOsMutexUnlock(&pstQueue->mtx);

            if (timeout_cnt--)
            {
                CamOsConditionTimedWait(&pstQueue->dump_buffer_wq, pstQueue->dump_buffer_wq_cond, 10);
            }
            else
            {
                need_bufnum--;
                DBG_WRN(1641, "dump buf timeout, buffer queue is null! left bufnum=%d\n", need_bufnum);
                if (need_bufnum == 0)
                {
                    break;
                }
                timeout_cnt = 500;
            }
        }
    }
    else if (dump_buf_cmd_info->time != -1)
    {
        CamOsTimespec_t tv_A, tv_B;
        long interval_ms;
        int index = 0;

        CamOsGetMonotonicTime(&tv_A);

        do
        {
            CamOsMutexLock(&pstQueue->mtx);
            CAM_OS_LIST_FOR_EACH(pos, &pstQueue->list)
            {
                pstBufRef = CAM_OS_LIST_ENTRY(pos, MI_SYS_BufRef_t, list);
                if (!pstBufRef->is_dumped)
                {
                    ret = dump_buf_data(index, dump_buf_cmd_info, pstBufRef);
                    if (ret != MI_SUCCESS)
                    {
                        CamOsMutexUnlock(&pstQueue->mtx);
                        return ret;
                    }
                    pstBufRef->is_dumped = TRUE;

                    index++;

                    CamOsGetMonotonicTime(&tv_B);

                    interval_ms = (tv_B.nSec * 1000 + tv_B.nNanoSec / 1000000) - (tv_A.nSec * 1000 + tv_A.nNanoSec / 1000000);
                    if (interval_ms >= dump_buf_cmd_info->time || dump_buf_cmd_info->force_stop)
                    {
                        CamOsMutexUnlock(&pstQueue->mtx);
                        return ret;
                    }
                }
            }
            pstQueue->dump_buffer_wq_cond = FALSE;
            CamOsMutexUnlock(&pstQueue->mtx);
            CamOsConditionTimedWait(&pstQueue->dump_buffer_wq, pstQueue->dump_buffer_wq_cond, 10);

            CamOsGetMonotonicTime(&tv_B);
            interval_ms = (tv_B.nSec * 1000 + tv_B.nNanoSec / 1000000) - (tv_A.nSec * 1000 + tv_A.nNanoSec / 1000000);

        } while (interval_ms < dump_buf_cmd_info->time && !dump_buf_cmd_info->force_stop);
    }
    else if (dump_buf_cmd_info->start_end == E_MI_MODULE_DUMP_BUFFER_START)
    {
        MI_U32 index = 0;

        while (!dump_buf_cmd_info->force_stop)
        {
            DBG_INFO(1705, "[debug][%s:%d]    dump_buf_cmd_info->bufnum=%d\n", __FUNCTION__, 1705,
                     dump_buf_cmd_info->bufnum);

            CamOsMutexLock(&pstQueue->mtx);
            CAM_OS_LIST_FOR_EACH(pos, &pstQueue->list)
            {
                pstBufRef = CAM_OS_LIST_ENTRY(pos, MI_SYS_BufRef_t, list);
                if (!pstBufRef->is_dumped)
                {
                    ret = dump_buf_data(index, dump_buf_cmd_info, pstBufRef);
                    if (ret != MI_SUCCESS)
                    {
                        CamOsMutexUnlock(&pstQueue->mtx);
                        return ret;
                    }
                    pstBufRef->is_dumped = TRUE;
                    index++;
                    if (dump_buf_cmd_info->force_stop)
                    {
                        DBG_INFO(1722, "[debug][%s:%d]  \n", __FUNCTION__, 1722);
                        CamOsMutexUnlock(&pstQueue->mtx);
                        return ret;
                    }
                }
            }
            pstQueue->dump_buffer_wq_cond = FALSE;
            CamOsMutexUnlock(&pstQueue->mtx);
            CamOsConditionTimedWait(&pstQueue->dump_buffer_wq, pstQueue->dump_buffer_wq_cond, 10);
        }
    }
    else if (dump_buf_cmd_info->start_end == E_MI_MODULE_DUMP_BUFFER_END)
    {
        MI_SYS_BUG_ON(1736, 1);
    }
    else
    {
        MI_SYS_BUG_ON(1741, 1);
    }

    return MI_SUCCESS;
}

static void dump_Queue_buf_worker(struct work_struct *work)
{
    struct queue_dump_buf_cmd_info *dump_buf_cmd_info =
        CAM_OS_CONTAINER_OF(work, struct queue_dump_buf_cmd_info, queue_dump_buf_data_wq);
    MI_SYS_ModDev_t *pstModDev;
    MI_S32 ret;
    MI_SYS_InputPort_t *pstInputPort;
    MI_SYS_OutputPort_t *pstOutputPort;
    MI_BOOL bDumpSet = FALSE;
    struct CamOsListHead_t *pos;

    DBG_INFO(1758, "[debug][%s:%d]  \n", __FUNCTION__, 1758);

    pstModDev = dump_buf_cmd_info->pstModDev;

    MI_SYS_BUG_ON(1765, !pstModDev);

    if (dump_buf_cmd_info->port_type == E_MI_MODULE_DUMP_BUFFER_INPUT_PORT)
    {
        pstInputPort = &pstModDev->astDevChn[dump_buf_cmd_info->u32ChnId].astChnPass[0].pstInputPorts[dump_buf_cmd_info->port_id];

        if (dump_buf_cmd_info->Queue_name == E_MI_MODULE_DUMP_BUFFER_Queue_UsrInject)
        {
            pstInputPort->bNeedLockInject = TRUE;
            ret = Dump_Buffer_by_Queue(dump_buf_cmd_info, &pstInputPort->stDumpInjectBufQueue);
        }
        else if (dump_buf_cmd_info->Queue_name == E_MI_MODULE_DUMP_BUFFER_Queue_BindInput)
        {
            pstInputPort->bNeedLockBindIn = TRUE;
            DBG_INFO(1783, "[debug][%s:%d]\n", __FUNCTION__, 1783);
            ret = Dump_Buffer_by_Queue(dump_buf_cmd_info, &pstInputPort->stDumpBindInBufQueue);
            DBG_INFO(1785, "[debug][%s:%d]\n", __FUNCTION__, 1785);
        }
        else
        {
            DBG_INFO(1789, "[debug][%s:%d]\n", __FUNCTION__, 1789);
            MI_SYS_BUG_ON(1790, 1);
        }
        pstInputPort->bNeedLockInject = FALSE;
    }
    else if (dump_buf_cmd_info->port_type == E_MI_MODULE_DUMP_BUFFER_OUTPUT_PORT)
    {
        if (dump_buf_cmd_info->Queue_name == E_MI_MODULE_DUMP_BUFFER_Queue_GetFifo)
        {
            pstOutputPort = &pstModDev->astDevChn[dump_buf_cmd_info->u32ChnId]
                                 .astChnPass[pstModDev->u32DevPassNum - 1]
                                 .pstOutputPorts[dump_buf_cmd_info->port_id];
            if (pstOutputPort->u32UsrFifoCount == 0)
            {
                bDumpSet = TRUE;
                pstOutputPort->u32UsrFifoCount = 1;
            }
            ret = Dump_Buffer_by_Queue(dump_buf_cmd_info, &pstOutputPort->stUsrGetFifoBufQueue);
            if (bDumpSet)
            {
                pstOutputPort->u32UsrFifoCount = 0;
            }
        }
        else
        {
            MI_SYS_BUG_ON(1815, 1);
        }
    }
    else
    {
        DBG_INFO(1822, "[debug][%s:%d]\n", __FUNCTION__, 1822);
        MI_SYS_BUG_ON(1823, 1);
    }

    if (ret != MI_SUCCESS)
    {
        DBG_ERR(1833, "failed\n");
    }

    DBG_WRN(1836, "cancel_delayed_work-->\n");
    if (cancel_delayed_work(&dump_buf_cmd_info->queue_dump_buf_data_wq) == 0)
    {
        DBG_WRN(1839, "cancel_delayed_work ...\n");
    }

    DBG_WRN(1843, "cancel_delayed_work--<\n");

    CamOsTsemDown(&mi_sys_global_queue_buf_semlock);
    CAM_OS_LIST_FOR_EACH(pos, &mi_sys_global_queue_buf_list)
    {
        if (pos == &dump_buf_cmd_info->pos)
        {
            CAM_OS_LIST_DEL(&dump_buf_cmd_info->pos);
            break;
        }
    }
    CamOsTsemUp(&mi_sys_global_queue_buf_semlock);

    CamOsMemRelease(dump_buf_cmd_info);
}

ssize_t mi_dump_buffer_delay_worker_write(struct file *file, const char *user_buf, size_t count, loff_t *ppos)
{
    char force_stop_delay_worker_info[100];
    char buf_size = sizeof(force_stop_delay_worker_info);
    MI_U8 *tmp_pcBuf;
    unsigned int delay_worker_id = 0;
    struct queue_dump_buf_cmd_info *dump_buf_cmd_info;

    count = min(count, (unsigned int)(buf_size - 1));
    if (CamOsCopyFromUpperLayer(force_stop_delay_worker_info, user_buf, count))
    {
        DBG_ERR(1875, "%s :%d \n", __FUNCTION__, 1875);
        return -EFAULT;
    }

    tmp_pcBuf = (MI_U8 *)force_stop_delay_worker_info;
    while (*tmp_pcBuf == ' ')
        tmp_pcBuf++;

    if (!strncmp((char *)tmp_pcBuf, "force_stop_dump ", strlen("force_stop_dump ")))
    {
        tmp_pcBuf += strlen("force_stop_dump ");
        while (*tmp_pcBuf == ' ')
            tmp_pcBuf++;

        str2val((char *)tmp_pcBuf, strlen((char *)tmp_pcBuf), &delay_worker_id);
        DBG_INFO(1886, "delay_worker_id is %u\n", delay_worker_id);
        dump_buf_cmd_info = (struct queue_dump_buf_cmd_info *)delay_worker_id;
        if (!dump_buf_cmd_info)
        {
            DBG_ERR(1890, "idr_find for %u   failed!\n", delay_worker_id);
        }
        else
        {
            dump_buf_cmd_info->force_stop = TRUE;
        }
    }
    else
    {
        DBG_ERR(1897, "not support cmd: %s\n", tmp_pcBuf);
        DBG_ERR(1898, "current only support:    echo force_stop_dump  delay_worker_id > /proc/mi_modules/mi_dump_buffer_delay_worker\n");
        DBG_ERR(1899, "and you can get  delay_worker_id and other delay_worker information from cat /proc/mi_modules/mi_dump_buffer_delay_worker\n");
    }

    return count;
}

int mi_dump_buffer_delay_worker_info(struct seq_file *m, void *v)
{
    struct CamOsListHead_t *pos;
    struct queue_dump_buf_cmd_info *dump_buf_cmd_info;

    seq_printf(m, "%20s%15s%15s%10s%10s%15s%10s%15s%30s%15s%20s\n", "delay_worker_id", "module_name", "force_stop",
               "dev_id", "chn_id", "port_type", "port_id", "Queue_name", "stored_dir", "dump_method", "dump_method_value");

    CamOsTsemDown(&mi_sys_global_queue_buf_semlock);
    CAM_OS_LIST_FOR_EACH(pos, &mi_sys_global_queue_buf_list)
    {
        dump_buf_cmd_info = CAM_OS_LIST_ENTRY(pos, struct queue_dump_buf_cmd_info, pos);

        seq_printf(m, "%20p%15s%15d%10u%10u%15s%10u%15s%30s", dump_buf_cmd_info, dump_buf_cmd_info->module_name,
                   dump_buf_cmd_info->force_stop, dump_buf_cmd_info->u32DevId, dump_buf_cmd_info->u32ChnId,
                   dump_buf_cmd_info->port_type == E_MI_MODULE_DUMP_BUFFER_INPUT_PORT ? "iport" : "oport",
                   dump_buf_cmd_info->port_id,
                   dump_buf_cmd_info->Queue_name == E_MI_MODULE_DUMP_BUFFER_Queue_UsrInject ? "UsrInject"
                   : (dump_buf_cmd_info->Queue_name == E_MI_MODULE_DUMP_BUFFER_Queue_BindInput ? "BindInput" : "GetFifo"),
                   dump_buf_cmd_info->path);

        if (dump_buf_cmd_info->bufnum != -1)
        {
            seq_printf(m, "%15s%20d\n", "bufnum", dump_buf_cmd_info->bufnum);
        }
        else if (dump_buf_cmd_info->time != -1)
        {
            seq_printf(m, "%15s%20d\n", "time", dump_buf_cmd_info->time);
        }
        else if (dump_buf_cmd_info->start_end != E_MI_MODULE_DUMP_BUFFER_INVALID)
        {
            seq_printf(m, "%15s%20s\n", "start_end",
                       dump_buf_cmd_info->start_end == E_MI_MODULE_DUMP_BUFFER_START ? "start" : "end");
        }
        else
        {
            MI_SYS_BUG_ON(1939, 1);
        }
    }
    CamOsTsemUp(&mi_sys_global_queue_buf_semlock);

    return 0;
}

int mi_dump_buffer_delay_worker_open(struct inode *inode, struct file *file)
{
    return single_open(file, mi_dump_buffer_delay_worker_info, PDE_DATA(inode));
}

MI_S32 deal_with_argc7_end(MI_SYS_ModDev_t *pstModDev, MI_U32 u32DevId, MI_U8 **argv)
{
    struct CamOsListHead_t *pos;
    struct queue_dump_buf_cmd_info *dump_buf_cmd_info;
    struct queue_dump_buf_cmd_info *tmp_dump_buf_cmd_info;

    MI_SYS_BUG_ON(1959, 0 != strncmp("end",argv[6],strlen("end")));

    tmp_dump_buf_cmd_info = kzalloc(sizeof(struct queue_dump_buf_cmd_info), GFP_KERNEL);
    if (!tmp_dump_buf_cmd_info)
    {
        return MI_ERR_SYS_NOMEM;
    }

    tmp_dump_buf_cmd_info->pstModDev = pstModDev;
    tmp_dump_buf_cmd_info->u32DevId = u32DevId;
    str2val((char *)argv[1], strlen((char *)argv[1]), &tmp_dump_buf_cmd_info->u32ChnId);
    if (!strncmp("iport", (char *)argv[2], strlen("iport")))
        tmp_dump_buf_cmd_info->port_type = E_MI_MODULE_DUMP_BUFFER_INPUT_PORT;
    else
        tmp_dump_buf_cmd_info->port_type = E_MI_MODULE_DUMP_BUFFER_OUTPUT_PORT;
    str2val((char *)argv[3], strlen((char *)argv[3]), &tmp_dump_buf_cmd_info->port_id);
    if (!strncmp("UsrInject", (char *)argv[4], strlen("UsrInject")))
        tmp_dump_buf_cmd_info->Queue_name = E_MI_MODULE_DUMP_BUFFER_Queue_UsrInject;
    else if (!strncmp("BindInput", (char *)argv[4], strlen("BindInput")))
        tmp_dump_buf_cmd_info->Queue_name = E_MI_MODULE_DUMP_BUFFER_Queue_BindInput;
    else
        tmp_dump_buf_cmd_info->Queue_name = E_MI_MODULE_DUMP_BUFFER_Queue_GetFifo;
    strncpy(tmp_dump_buf_cmd_info->path, (char *)argv[5], strlen((char *)argv[5]));
    tmp_dump_buf_cmd_info->path[strlen((char *)argv[5])] = '\0';

    DBG_INFO(1995, "[debug][%s:%d]  \n", __FUNCTION__, 1995);
    CamOsTsemDown(&mi_sys_global_queue_buf_semlock);
    CAM_OS_LIST_FOR_EACH(pos, &mi_sys_global_queue_buf_list)
    {
        dump_buf_cmd_info = CAM_OS_LIST_ENTRY(pos, struct queue_dump_buf_cmd_info, pos);
        DBG_INFO(2001, "[debug][%s:%d]  \n", __FUNCTION__, 2001);
        if (dump_buf_cmd_info->start_end == E_MI_MODULE_DUMP_BUFFER_START)
        {
            DBG_INFO(2004, "[debug][%s:%d]  \n", __FUNCTION__, 2004);
            if (tmp_dump_buf_cmd_info->pstModDev == dump_buf_cmd_info->pstModDev
                && tmp_dump_buf_cmd_info->u32DevId == dump_buf_cmd_info->u32DevId
                && tmp_dump_buf_cmd_info->u32ChnId == dump_buf_cmd_info->u32ChnId
                && tmp_dump_buf_cmd_info->port_type == dump_buf_cmd_info->port_type
                && tmp_dump_buf_cmd_info->port_id == dump_buf_cmd_info->port_id
                && tmp_dump_buf_cmd_info->Queue_name == dump_buf_cmd_info->Queue_name
                && !strncmp(tmp_dump_buf_cmd_info->path, dump_buf_cmd_info->path,
                            max(strlen(tmp_dump_buf_cmd_info->path), strlen(dump_buf_cmd_info->path))))
            {
                DBG_INFO(2014, "[debug][%s:%d]  \n", __FUNCTION__, 2014);
                dump_buf_cmd_info->force_stop = TRUE;
                break;
            }
        }
        DBG_INFO(2019, "[debug][%s:%d]  \n", __FUNCTION__, 2019);
    }
    CamOsTsemUp(&mi_sys_global_queue_buf_semlock);
    DBG_INFO(2022, "[debug][%s:%d]  \n", __FUNCTION__, 2022);
    CamOsMemRelease(tmp_dump_buf_cmd_info);

    return MI_SUCCESS;
}

static MI_S32 _MI_SYS_IMPL_OnModExecDumpBuffer(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 ret;
    MI_U8 module_name[20];
    struct CamOsListHead_t *pos;
    struct queue_dump_buf_cmd_info *dump_buf_cmd_info;
    struct seq_file *q = (struct seq_file *)handle.file;
    DRV_PROC_ITEM_S *pstProcItem;
    MI_SYS_ModDev_t *pstModDev;
    struct queue_dump_buf_cmd_info *existed_dump_buf_cmd_info;

    MI_SYS_BUG_ON(2047, !q);
    pstProcItem = q->private;
    MI_SYS_BUG_ON(2049, !pstProcItem);
    pstModDev = pstProcItem->pstModDev;
    MI_SYS_BUG_ON(2051, !pstModDev);

    _MI_SYS_IMPL_ModuleIdToPrefixName(pstModDev->eModuleId, (char *)module_name);

    ret = _MI_SYS_IMPL_DumpBufferParCheck(handle, u32DevId, argc, argv, pstModDev);
    DBG_INFO(2057, "[debug][%s:%d]  \n", __FUNCTION__, 2057);
    if (ret != MI_SUCCESS)
    {
        DBG_ERR(2060, "[debug][%s:%d]  \n", __FUNCTION__, 2060);
        return ret;
    }

    if (!strncmp("end", (char *)argv[6], strlen("end")))
    {
        ret = deal_with_argc7_end(pstModDev, u32DevId, argv);
        return ret;
    }

    dump_buf_cmd_info = kzalloc(sizeof(struct queue_dump_buf_cmd_info), GFP_KERNEL);
    if (!dump_buf_cmd_info)
    {
        handle.OnPrintOut(handle, "%s:%d\n", __FUNCTION__, 2070);
        return MI_ERR_SYS_NOMEM;
    }

    dump_buf_cmd_info->pstModDev = pstModDev;

    strncpy(dump_buf_cmd_info->module_name, (char *)module_name, strlen((char *)module_name));
    dump_buf_cmd_info->module_name[strlen((char *)module_name)] = '\0';
    dump_buf_cmd_info->u32DevId = u32DevId;

    str2val((char *)argv[1], strlen((char *)argv[1]), &dump_buf_cmd_info->u32ChnId);

    if (!strncmp("iport", (char *)argv[2], strlen("iport")))
        dump_buf_cmd_info->port_type = E_MI_MODULE_DUMP_BUFFER_INPUT_PORT;
    else
        dump_buf_cmd_info->port_type = E_MI_MODULE_DUMP_BUFFER_OUTPUT_PORT;

    str2val((char *)argv[3], strlen((char *)argv[3]), &dump_buf_cmd_info->port_id);

    if (!strncmp("UsrInject", (char *)argv[4], strlen("UsrInject")))
        dump_buf_cmd_info->Queue_name = E_MI_MODULE_DUMP_BUFFER_Queue_UsrInject;
    else if (!strncmp("BindInput", (char *)argv[4], strlen("BindInput")))
        dump_buf_cmd_info->Queue_name = E_MI_MODULE_DUMP_BUFFER_Queue_BindInput;
    else
        dump_buf_cmd_info->Queue_name = E_MI_MODULE_DUMP_BUFFER_Queue_GetFifo;

    strncpy(dump_buf_cmd_info->path, (char *)argv[5], strlen((char *)argv[5]));
    dump_buf_cmd_info->path[strlen((char *)argv[5])] = '\0';

    if (!strncmp("bufnum=", (char *)argv[6], strlen("bufnum=")))
        str2val((char *)argv[6] + strlen("bufnum="), strlen((char *)argv[6] + strlen("bufnum=")),
                (unsigned int *)&dump_buf_cmd_info->bufnum);
    else
        dump_buf_cmd_info->bufnum = -1;

    if (!strncmp("time=", (char *)argv[6], strlen("time=")))
        str2val((char *)argv[6] + strlen("time="), strlen((char *)argv[6] + strlen("time=")),
                (unsigned int *)&dump_buf_cmd_info->time);
    else
        dump_buf_cmd_info->time = -1;

    if (!strncmp("start", (char *)argv[6], strlen("start")))
        dump_buf_cmd_info->start_end = E_MI_MODULE_DUMP_BUFFER_START;
    else if (!strncmp("end", (char *)argv[6], strlen("end")))
        dump_buf_cmd_info->start_end = E_MI_MODULE_DUMP_BUFFER_END;
    else
        dump_buf_cmd_info->start_end = E_MI_MODULE_DUMP_BUFFER_INVALID;

    dump_buf_cmd_info->private = NULL;

    CamOsTsemDown(&mi_sys_global_queue_buf_semlock);
    CAM_OS_LIST_FOR_EACH(pos, &mi_sys_global_queue_buf_list)
    {
        existed_dump_buf_cmd_info = CAM_OS_LIST_ENTRY(pos, struct queue_dump_buf_cmd_info, pos);
        if (existed_dump_buf_cmd_info->pstModDev == dump_buf_cmd_info->pstModDev
            && existed_dump_buf_cmd_info->u32DevId == dump_buf_cmd_info->u32DevId
            && existed_dump_buf_cmd_info->u32ChnId == dump_buf_cmd_info->u32ChnId
            && existed_dump_buf_cmd_info->port_type == dump_buf_cmd_info->port_type
            && existed_dump_buf_cmd_info->port_id == dump_buf_cmd_info->port_id
            && existed_dump_buf_cmd_info->Queue_name == dump_buf_cmd_info->Queue_name)
        {
            DBG_ERR(2154, "Targeted Queue already have a current doing work,so skip this request!\n");
            CamOsMemRelease(dump_buf_cmd_info);
            CamOsTsemUp(&mi_sys_global_queue_buf_semlock);
            return MI_ERR_SYS_ILLEGAL_PARAM;
        }
    }
    CAM_OS_LIST_ADD_TAIL(&dump_buf_cmd_info->pos, &mi_sys_global_queue_buf_list);
    CamOsTsemUp(&mi_sys_global_queue_buf_semlock);

    dump_buf_cmd_info->force_stop = FALSE;
    INIT_DELAYED_WORK(&dump_buf_cmd_info->queue_dump_buf_data_wq, dump_Queue_buf_worker);

    DBG_WRN(2168, "queue_delayed_work --> \n");
    schedule_delayed_work(&dump_buf_cmd_info->queue_dump_buf_data_wq, msecs_to_jiffies(3000));
    DBG_WRN(2172, "queue_delayed_work --< \n");

    return ret;
}

static MI_S32 _MI_SYS_IMPL_ResetCMDQCounter(MI_SYS_ModDev_t *pstModDev, MI_S32 s32PassId)
{
    MI_U32 u32PassId;

    for (u32PassId = 0; u32PassId < pstModDev->u32DevPassNum; u32PassId++)
    {
        if (!pstModDev->astDevPass[u32PassId].pstLoggedRT)
            continue;

        if (!pstModDev->astDevPass[u32PassId].pstLoggedRT->pCmdInf)
            continue;

        if (s32PassId == -1 || s32PassId == u32PassId)
        {
            pstModDev->astDevPass[u32PassId].pstLoggedRT->pCmdInf->u32TotalKickoffCnt = 0;
            pstModDev->astDevPass[u32PassId].pstLoggedRT->pCmdInf->u32TotalIdleBeforeKickoffCnt = 0;

            if (s32PassId == u32PassId)
                break;
        }
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_SYS_IMPL_OnModResetCounter(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    struct seq_file *q = (struct seq_file *)handle.file;
    DRV_PROC_ITEM_S *pstProcItem;
    MI_SYS_ModDev_t *pstModDev;
    MI_S32 s32PassId;

    MI_SYS_BUG_ON(2209, !q);
    pstProcItem = q->private;
    MI_SYS_BUG_ON(2211, !pstProcItem);
    pstModDev = pstProcItem->pstModDev;
    MI_SYS_BUG_ON(2213, !pstModDev);

    if (argc == 1)
    {
        _MI_SYS_IMPL_ResetCMDQCounter(pstModDev, -1);
    }
    else if (argc == 2 || argc == 3)
    {
        if (argc == 2)
        {
            s32PassId = -1;
        }
        else
        {
            str2val((char *)argv[2], strlen((char *)argv[2]), (unsigned int *)&s32PassId);
            if (s32PassId >= pstModDev->u32DevPassNum)
            {
                handle.OnPrintOut(handle, "Invalid pass ID: %d\n", s32PassId);
                return MI_ERR_SYS_ILLEGAL_PARAM;
            }
        }

        if (!strncmp("cmdq", (char *)argv[1], strlen("cmdq")))
        {
            _MI_SYS_IMPL_ResetCMDQCounter(pstModDev, s32PassId);
        }
        else
        {
            handle.OnPrintOut(handle, "Reset %s counter is not supported, see help for more information.\n", argv[1]);
            return MI_ERR_SYS_NOT_SUPPORT;
        }
    }
    else
    {
        handle.OnPrintOut(handle, "Too many params, max number is %d, see help for more information.\n", 3);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }

    return MI_SUCCESS;
}

MI_S32 _MI_SYS_IMPL_Common_ReadProc(struct seq_file *q, void *v)
{
    DRV_PROC_ITEM_S *pstProcItem;
    MI_S32 ret;
    mi_sys_ModuleDevProcfsOps_t *pstModuleProcfsOps;
    MI_SYS_DEBUG_HANDLE_t handle;

    handle.file = (void *)q;
    handle.OnPrintOut = OnPrintOut_linux_seq_write;
    pstProcItem = q->private;
    pstModuleProcfsOps = &pstProcItem->Ops;
    if (!smp_load_acquire(&pstProcItem->pstModDev))
        return -ENODEV;

    if (pstProcItem->pstModDev->eModuleId != E_MI_MODULE_ID_RGN
        && pstProcItem->pstModDev->eModuleId != E_MI_MODULE_ID_FB
        && pstProcItem->pstModDev->eModuleId != E_MI_MODULE_ID_HDMI
        && pstProcItem->pstModDev->eModuleId != E_MI_MODULE_ID_GFX
        && pstProcItem->pstModDev->eModuleId != E_MI_MODULE_ID_PANEL
        && pstProcItem->pstModDev->eModuleId != E_MI_MODULE_ID_CIPHER)
    {
        MI_SYS_IMPL_DumpDevCommonInfo(handle, pstProcItem->pstModDev->u32DevId, pstProcItem->pstModDev);
        MI_SYS_IMPL_DumpChnCommonInfo(handle, pstProcItem->pstModDev->u32DevId, pstProcItem->pstModDev);
        MI_SYS_IMPL_DumpInputportCommonInfo(handle, pstProcItem->pstModDev->u32DevId, pstProcItem->pstModDev);
        MI_SYS_IMPL_DumpOutputportCommonInfo(handle, pstProcItem->pstModDev->u32DevId, pstProcItem->pstModDev);
    }

    DBG_INFO(2292, "\n");

    if (pstModuleProcfsOps->OnDumpDevAttr)
    {
        ret = pstModuleProcfsOps->OnDumpDevAttr(handle, pstProcItem->pstModDev->u32DevId, pstProcItem->pstModDev->pUsrData);
        if (ret != MI_SUCCESS)
        {
            goto FAIL;
        }
    }

    if (pstModuleProcfsOps->OnDumpChannelAttr)
    {
        ret = pstModuleProcfsOps->OnDumpChannelAttr(handle, pstProcItem->pstModDev->u32DevId,
                                                    pstProcItem->pstModDev->pUsrData);
        if (ret != MI_SUCCESS)
        {
            goto FAIL;
        }
    }

    if (pstModuleProcfsOps->OnDumpInputPortAttr)
    {
        ret = pstModuleProcfsOps->OnDumpInputPortAttr(handle, pstProcItem->pstModDev->u32DevId,
                                                      pstProcItem->pstModDev->pUsrData);
        if (ret != MI_SUCCESS)
        {
            goto FAIL;
        }
    }

    if (pstModuleProcfsOps->OnDumpOutPortAttr)
    {
        ret = pstModuleProcfsOps->OnDumpOutPortAttr(handle, pstProcItem->pstModDev->u32DevId,
                                                    pstProcItem->pstModDev->pUsrData);
        if (ret != MI_SUCCESS)
        {
            goto FAIL;
        }
    }

    return MI_SUCCESS;

FAIL:
    _MI_SYS_IMPL_Common_Help(q);
    if (pstModuleProcfsOps->OnHelp)
    {
        pstModuleProcfsOps->OnHelp(handle, pstProcItem->pstModDev->u32DevId, pstProcItem->pstModDev->pUsrData);
    }
    seq_printf(q, "debug code in %s:%d  ret=0x%x\n", __FUNCTION__, 2355, ret);
    return ret;
}

MI_S32 _MI_SYS_IMPL_Common_WriteProc(struct file *file, const char *buf, size_t count, loff_t *ppos)
{
    struct seq_file *q = file->private_data;
    DRV_PROC_ITEM_S *pstProcItem = q->private;
    mi_sys_ModuleDevProcfsOps_t *pstModuleProcfsOps;
    MI_SYS_DEBUG_HANDLE_t handle;
    MI_U8 u8StringCount;
    DRV_PROC_EXEC_CMD_t stExecCmd;
    MI_U8 *pu8Argv[20];
    MI_U8 aszBuf[16];
    MI_U8 prefix_name[10];
    MI_U8 szBuf[256] = {0};

    if (!smp_load_acquire(&pstProcItem->pstModDev))
        return -ENODEV;
    printk("printk in %s\n", __FUNCTION__);
    handle.file = (void *)q;
    handle.OnPrintOut = OnPrintOut_linux_vprintk;

    if (CamOsCopyFromUpperLayer(szBuf, buf, count > sizeof(szBuf) - 1 ? sizeof(szBuf) - 1 : count))
    {
        printk("printk in %s:%d\n", __FUNCTION__, 2389);
        return MI_ERR_SYS_FAILED;
    }

    u8StringCount = _MI_SYS_IMPL_ParseStringsStart(szBuf, pu8Argv);

    if (u8StringCount)
    {
        memset(&stExecCmd, 0, sizeof(stExecCmd));
        if (procIntfParam && procIntfParam->findDevCmdfun)
        {
            memset(aszBuf, 0, sizeof(aszBuf));
            memset(prefix_name, 0, sizeof(prefix_name));
            _MI_SYS_IMPL_ModuleIdToPrefixName(pstProcItem->pstModDev->eModuleId, (char *)prefix_name);
            CamOsSnprintf((char *)aszBuf, sizeof(aszBuf), "%s%d", prefix_name, pstProcItem->pstModDev->u32DevId);
            procIntfParam->findDevCmdfun(pu8Argv[0], aszBuf, &stExecCmd);
            if (stExecCmd.fpExecCmd)
            {
                if (u8StringCount - 1 > stExecCmd.u8MaxPara)
                {
                    DBG_ERR(2409, "Command %s para count is not matched!\n", stExecCmd.pu8CmdName);
                }
                else
                {
                    if (MI_SUCCESS
                        != stExecCmd.fpExecCmd(handle, pstProcItem->pstModDev->u32DevId, u8StringCount, pu8Argv,
                                               pstProcItem->pstModDev->pUsrData))
                    {
                        goto SAVE_CMD_FAULT;
                    }
                }
            }
            else
            {
                DBG_ERR(2421, "Not parsed command %s\n", pu8Argv[0]);
            }
        }
    }

    _MI_SYS_IMPL_ParseStringsEnd(u8StringCount, pu8Argv);

    return count;

SAVE_CMD_FAULT:
    _MI_SYS_IMPL_Common_Help(q);
    pstModuleProcfsOps = &pstProcItem->Ops;
    if (pstModuleProcfsOps->OnHelp)
    {
        pstModuleProcfsOps->OnHelp(handle, pstProcItem->pstModDev->u32DevId, pstProcItem->pstModDev->pUsrData);
    }
    printk("printk in %s:%d\n", __FUNCTION__, 2438);
    return MI_ERR_SYS_FAILED;
}

COMMON_PROC_PARAM_S s_stCommonProc = {
    .pfnReadProc = _MI_SYS_IMPL_Common_ReadProc,
    .pfnWriteProc = _MI_SYS_IMPL_Common_WriteProc,
};

void _MI_SYS_IMPL_Common_RegProc(MI_SYS_ModDev_t *pstModDev, mi_sys_ModuleDevProcfsOps_t *pstModuleProcfsOps,
                                 struct proc_dir_entry *proc_dir_entry)
{
    u8 aszBuf[16];
    u8 prefix_name[10];
    DRV_PROC_EX_S pfnOpt;
    DRV_PROC_ITEM_S *pProcItem;

    MI_SYS_BUG_ON(2459, !pstModDev);
    MI_SYS_BUG_ON(2460, pstModDev->eModuleId >= E_MI_MODULE_ID_MAX);

    memset(aszBuf, 0, sizeof(aszBuf));
    memset(prefix_name, 0, sizeof(prefix_name));
    _MI_SYS_IMPL_ModuleIdToPrefixName(pstModDev->eModuleId, (char *)prefix_name);

    CamOsSnprintf((char *)aszBuf, sizeof(aszBuf), "%s%d", prefix_name, pstModDev->u32DevId);
    DBG_INFO(2468, "pstModuleProcfsOps=%p\n", pstModuleProcfsOps);

    pfnOpt.fnRead = s_stCommonProc.pfnReadProc;
    pfnOpt.fnWrite = s_stCommonProc.pfnWriteProc;
    pProcItem = _MI_SYS_IMPL_Drv_Proc_AddDev(aszBuf, &pfnOpt, pstModuleProcfsOps, proc_dir_entry);
    if (!pProcItem)
    {
        printk("%s:%d  \n", __FUNCTION__, 2476);
        return;
    }
    /* The file is there already; its functions refuse until this is set. */
    smp_store_release(&pProcItem->pstModDev, pstModDev);
    _MI_SYS_IMPL_CommonRegCmd((MI_U8 *)"help", 0, _MI_SYS_IMPL_OnModExecHelp, pstModDev);
    _MI_SYS_IMPL_CommonRegCmd((MI_U8 *)"dump_buffer", 6, _MI_SYS_IMPL_OnModExecDumpBuffer, pstModDev);

    _MI_SYS_IMPL_CommonRegCmd((MI_U8 *)"reset_counter", 3, _MI_SYS_IMPL_OnModResetCounter, pstModDev);
}

void _MI_SYS_IMPL_Common_UnRegProc(MI_SYS_ModDev_t *pstModDev)
{
    MI_U8 aszBuf[16];
    u8 prefix_name[10];

    MI_SYS_BUG_ON(2517, !pstModDev);
    MI_SYS_BUG_ON(2518, pstModDev->eModuleId >= E_MI_MODULE_ID_MAX);

    memset(aszBuf, 0, sizeof(aszBuf));
    memset(prefix_name, 0, sizeof(prefix_name));
    _MI_SYS_IMPL_ModuleIdToPrefixName(pstModDev->eModuleId, (char *)prefix_name);
    CamOsSnprintf((char *)aszBuf, sizeof(aszBuf), "%s%d", prefix_name, pstModDev->u32DevId);
    _MI_SYS_IMPL_Drv_Proc_RemoveDev((char *)aszBuf);
}

MI_S32 _MI_SYS_IMPL_Allocator_ReadProc(struct seq_file *q, void *v)
{
    ALLOCATOR_PROC_ITEM_S *item = q->private;
    MI_SYS_DEBUG_HANDLE_t handle;

    MI_SYS_BUG_ON(2531, item->read != _MI_SYS_IMPL_Allocator_ReadProc);
    handle.file = (void *)q;
    handle.OnPrintOut = OnPrintOut_linux_seq_write;
    if (item->Ops.OnDumpAllocatorAttr)
    {
        item->Ops.OnDumpAllocatorAttr(handle, item->allocator_private_data);
    }
    else
    {
        MI_SYS_BUG_ON(2540, 1);
    }

    return MI_SUCCESS;
}

void Allocator_WriteProc_Help(MI_SYS_DEBUG_HANDLE_t handle)
{
    handle.OnPrintOut(handle, "Allocator echo command only support help command and the below dump data command:\n");
    handle.OnPrintOut(handle, "  echo path offset length > /proc/mi_modules/mi_modulename/mi_modulenamedeviceid  \n");
    handle.OnPrintOut(handle, "       path is absolute path,not include file name.\n");
    handle.OnPrintOut(handle, "            offset is logical offset in this allocator that dump data start.\n");
    handle.OnPrintOut(handle, "                   length means how much data will be dumpped.\n");
    handle.OnPrintOut(handle, "       modulename like vpe,disp,divp ; deviceid like 0,1,2 .\n");
}

MI_S32 _MI_SYS_IMPL_Allocator_WriteProc(struct file *file, const char *user_buf, size_t count, loff_t *ppos)
{
    char szBuf[250];
    MI_U8 *pcBuf;
    size_t buf_copied_size;
    struct seq_file *q = file->private_data;
    ALLOCATOR_PROC_ITEM_S *item = q->private;
    MI_SYS_DEBUG_HANDLE_t handle;

    MI_SYS_BUG_ON(2564, item->write != _MI_SYS_IMPL_Allocator_WriteProc);
    buf_copied_size = min(count, sizeof(szBuf) - 1);
    if (CamOsCopyFromUpperLayer(szBuf, user_buf, buf_copied_size))
    {
        DBG_ERR(2568, "%s :%d \n", __FUNCTION__, 2568);
        return -EFAULT;
    }

    pcBuf = (MI_U8 *)szBuf;
    while (*pcBuf == ' ')
        pcBuf++;

    handle.file = (void *)q;
    handle.OnPrintOut = OnPrintOut_linux_vprintk;
    if (item->Ops.OnAllocatorExecCmd)
    {
        MI_U8 *tmp_pcBuf;
        MI_S32 ret;
        MI_U8 *tmp_buf_2;
        MI_U32 tmp_buf_2_len;
        allocator_echo_cmd_info_t *cmd_info;

        cmd_info = CamOsMemAlloc(sizeof(allocator_echo_cmd_info_t));
        if (!cmd_info)
        {
            printk("%s:%d  kmalloc fail\n", __FUNCTION__, 2587);
            return MI_ERR_SYS_FAILED;
        }
        DBG_INFO(2590, "tmp_pcBuf  is %s\n", pcBuf);
        tmp_pcBuf = pcBuf;
        while (*tmp_pcBuf == ' ')
            tmp_pcBuf++;

        if (!strncmp((char *)tmp_pcBuf, "help", strlen("help")))
        {
            Allocator_WriteProc_Help(handle);
            goto EXIT;
        }

        DBG_INFO(2600, "curr tmp_pcBuf  is %s\n", tmp_pcBuf);
        cmd_info->dir_size = 0;
        while (*tmp_pcBuf != ' ' && *tmp_pcBuf != '\0')
        {
            cmd_info->dir_size++;
            tmp_pcBuf++;
        }

        if (cmd_info->dir_size == 0)
        {
            printk("dir is invalid! you can \"echo help >\" for help \n");
            goto EXIT;
        }

        memcpy(cmd_info->dir_name, pcBuf, cmd_info->dir_size);
        DBG_INFO(2615, "dir_name  is %s\n", cmd_info->dir_name);

        while (*tmp_pcBuf == ' ')
            tmp_pcBuf++;
        DBG_INFO(2618, "curr tmp_pcBuf  is %s\n", tmp_pcBuf);

        tmp_buf_2 = tmp_pcBuf;
        while (*tmp_pcBuf != ' ' && *tmp_pcBuf != '\0')
            tmp_pcBuf++;
        tmp_buf_2_len = tmp_pcBuf - tmp_buf_2;

        if (tmp_buf_2_len == 0)
        {
            printk("offset is invalid  you can \"echo help >\" for help \n");
            goto EXIT;
        }

        ret = str2val((char *)tmp_buf_2, tmp_buf_2_len, &cmd_info->offset);
        if (ret != 0)
        {
            printk("get offset fail  you can \"echo help >\" for help \n");
            goto EXIT;
        }
        DBG_INFO(2639, "offset is %u\n", cmd_info->offset);

        while (*tmp_pcBuf != ' ' && *tmp_pcBuf != '\0')
            tmp_pcBuf++;
        while (*tmp_pcBuf == ' ')
            tmp_pcBuf++;
        DBG_INFO(2642, "curr tmp_pcBuf  is %s\n", tmp_pcBuf);

        tmp_buf_2_len = 0;
        while (tmp_pcBuf[tmp_buf_2_len] != ' ' && tmp_pcBuf[tmp_buf_2_len] != '\0')
        {
            tmp_buf_2_len++;
        }

        if (tmp_buf_2_len == 0)
        {
            printk("length is invalid   you can \"echo help >\" for help \n");
            goto EXIT;
        }

        ret = str2val((char *)tmp_pcBuf, tmp_buf_2_len, &cmd_info->length);
        if (ret != 0)
        {
            printk("get length fail   you can \"echo help >\" for help \n");
            goto EXIT;
        }
        DBG_INFO(2663, "length is %u\n", cmd_info->length);
        item->Ops.OnAllocatorExecCmd(handle, cmd_info, item->allocator_private_data);
EXIT:
        CamOsMemRelease(cmd_info);
    }
    else
    {
        MI_SYS_BUG_ON(2669, 1);
    }

    return buf_copied_size;
}

COMMON_PROC_PARAM_S s_stAllocatorProc = {
    .pfnReadProc = _MI_SYS_IMPL_Allocator_ReadProc,
    .pfnWriteProc = _MI_SYS_IMPL_Allocator_WriteProc,
};
