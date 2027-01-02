#include <linux/hardirq.h>
#include <linux/kernel.h>
#include <linux/seq_file.h>
#include <linux/string.h>

#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "../../mhal/include/common/mhal_common.h"
#include "../../mhal/include/common/mhal_cmdq.h"
#include "cam_os_wrapper.h"
#include "../../interface/include/internal/kernel/mi_print.h"
#include "../../interface/include/sys/mi_sys_internal_rel.h"
#include "../../interface/include/sys/mi_sys_internal.h"
#include "mi_sys_buf_mgr.h"
#include "../../interface/include/sys/mi_sys_proc_fs_internal.h"
#include "mi_sys_inferGraph.h"
#include "mi_sys_chunk.h"
#include "mi_sys_modparam.h"
#include "mi_sys_mma_heap.h"
#include "mi_sys_cmdq.h"
#include "mi_sys_frc.h"
#include "../../interface/include/sys/mi_sys_impl.h"
#include "mi_sys_mprotect.h"
#include "mi_sys_proc_dev.h"
#include "mi_sys_proc.h"
#include "../../interface/include/common/mi_common_process.h"
#include "mi_sys_pass.h"
#include "mi_sys_cmd.h"
#include "mi_sys_common.h"

#define __MI_SYS_BUFINFO_MAGIC_NUM__ 0x4d4e

DRV_PROC_ITEM_S *MI_SYS_PROC_AddDev(char *entry_name, DRV_PROC_EX_S *pFnOp, mi_sys_ModuleDevProcfsOps_t *Ops,
                                    CamProcEntry_t *dir_entry);
void             MI_SYS_PROC_RemoveDev(char *entry_name);

extern CamOsTsem_t            g_mmaListSemlock;
extern struct CamOsListHead_t g_mmaHeapList;

typedef enum
{
    E_MI_SYS_DATA_TYPE_CHN = 0,
    E_MI_SYS_DATA_TYPE_DEV = 1,
} MI_SYS_DATA_TYPE_e;

inline DRV_PROC_ITEM_S *MI_SYS_Proc_DevDrvAddDev(MI_U8 *entry_name, DRV_PROC_EX_S *pfnOpt, void *data,
                                                 CamProcEntry_t *proc_dir_entry);
inline void             MI_SYS_Proc_DevDrvRemoveDev(char *entry_name);
void                    _MI_SYS_Proc_DevCommonRead(CamProcSeqFile_t *q, void *pData);
void                    _MI_SYS_Proc_DevCommonWrite(char *pBuf, int nLen, void *pData);
inline void             _MI_SYS_Proc_AllocatorReadProc(CamProcSeqFile_t *q, void *pData);

static void _MI_SYS_Proc_DevDumpChunkMgrByChn(MI_SYS_DEBUG_HANDLE_t handle, MI_SYS_Chunk_Mgr_t *pst_chunk_mgr,
                                              MI_SYS_DATA_TYPE_e eDataType, void *pPrivate)
{
    MI_SYS_Chunk_Info_t *chunk;

    CamOsTsemDown(&pst_chunk_mgr->semlock);
    chunk = pst_chunk_mgr->chunks;
    while (chunk)
    {
        if (chunk->v2Private && chunk->used == 1)
        {
            void *    p         = NULL;
            MI_VIRTx2 v2BufInfo = chunk->v2Private;
            MI_BOOL   bChnBuf;

            MI_SYS_BUG_ON(58, (v2BufInfo & 0xffff) != __MI_SYS_BUFINFO_MAGIC_NUM__);
            if (eDataType == E_MI_SYS_DATA_TYPE_CHN)
            {
                p = MI_SYS_IMPL_GetDevChnInfo(v2BufInfo);
            }
            else if (eDataType == E_MI_SYS_DATA_TYPE_DEV)
            {
                bChnBuf = (v2BufInfo & 0x400000) ? TRUE : FALSE;
                if (!bChnBuf)
                {
                    p = (void *)(MI_VIRT)(v2BufInfo >> 32);
                }
            }

            if (pPrivate == p && chunk->used == 1)
            {
                handle.OnPrintOut(handle, "%20lx%20lx%20x%20s\n", chunk->offset, chunk->length, chunk->used,
                                  (chunk->buf_name[0] != '\0') ? chunk->buf_name : chunk->task_comm);
            }
        }
        chunk = chunk->next;
    }
    CamOsTsemUp(&pst_chunk_mgr->semlock);
}

static inline MI_S32 _MI_SYS_Proc_DevDumpBuf(MI_SYS_DEBUG_HANDLE_t handle, MI_SYS_Mma_Allocator_t *pst_mma_allocator,
                                             MI_SYS_DATA_TYPE_e eDataType, void *pPrivate)
{
    struct CamOsListHead_t *pos;
    MI_SYS_Chunk_Mgr_t *    pstChunkMgr;

    MI_SYS_BUG_ON(98, !pst_mma_allocator);

    CamOsTsemDown(&pst_mma_allocator->semlock);
    _MI_SYS_Proc_DevDumpChunkMgrByChn(handle, &pst_mma_allocator->chunk_mgr, eDataType, pPrivate);
    CAM_OS_LIST_FOR_EACH(pos, &pst_mma_allocator->chunk_mgr.children_list)
    {
        pstChunkMgr = CAM_OS_LIST_ENTRY(pos, MI_SYS_Chunk_Mgr_t, children_list);
        MI_SYS_BUG_ON(108, pstChunkMgr->length <= 0);
        _MI_SYS_Proc_DevDumpChunkMgrByChn(handle, pstChunkMgr, eDataType, pPrivate);
    }
    CamOsTsemUp(&pst_mma_allocator->semlock);
    return MI_SUCCESS;
}

static MI_S32 _MI_SYS_Proc_DevDumpBufInfo(MI_SYS_DEBUG_HANDLE_t handle, MI_SYS_DATA_TYPE_e eDataType, void *pPrivate)
{
    MI_SYS_Mma_Allocator_t *pstMmaAllocator, *tmpPstMmaAllocator;
    struct CamOsListHead_t *pos, *posCh;

    handle.OnPrintOut(handle, "%20s%20s%20s%20s\n", "offset", "length", "used_flag", "task_name");

    CamOsTsemDown(&g_mmaListSemlock);
    CAM_OS_LIST_FOR_EACH(pos, &g_mmaHeapList)
    {
        pstMmaAllocator = CAM_OS_LIST_ENTRY(pos, MI_SYS_Mma_Allocator_t, list);
        MI_SYS_BUG_ON(129, !pstMmaAllocator);
        _MI_SYS_Proc_DevDumpBuf(handle, pstMmaAllocator, eDataType, pPrivate);
        CAM_OS_LIST_FOR_EACH(posCh, &pstMmaAllocator->children_list)
        {
            tmpPstMmaAllocator = CAM_OS_LIST_ENTRY(posCh, MI_SYS_Mma_Allocator_t, list);
            _MI_SYS_Proc_DevDumpBuf(handle, tmpPstMmaAllocator, eDataType, pPrivate);
        }
    }
    CamOsTsemUp(&g_mmaListSemlock);
    return MI_SUCCESS;
}

static inline MI_U64 _MI_SYS_Proc_DevCalcInputportPendingBuflistSize(MI_SYS_InputPort_t *pstInputPort)
{
    MI_SYS_Buf_Ref_t *pstBufRef;
    MI_U64            totalBufSizeInInputportPendinglist = 0;

    MI_SYS_BUG_ON(149, !CamOsInInterrupt());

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
    }
    CamOsTsemUp(&pstInputPort->pstDevPass->input_workingqueue_semlock);
    return totalBufSizeInInputportPendinglist;
}

MI_S32 MI_SYS_Proc_DevDumpInputportCommonInfo(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_SYS_ModDev_t *   pstModDev = (MI_SYS_ModDev_t *)pUsrData;
    MI_SYS_InputPort_t *pstInputPort;
    MI_U32              u32ChnId;
    MI_U32              u32PortId;
    MI_U32              u32PassId;
    char                bindModuleName[20];
    char                u8ModuleName[32] = {0};

    MI_COMMON_ModuleIdToPrefixName(pstModDev->eModuleId, u8ModuleName);

    handle.OnPrintOut(handle, "\n-------------------------Input port common info for %s  only dump enabled port---------------------\n",
                      u8ModuleName);
    handle.OnPrintOut(handle, "%7s%8s%8s%16s%16s%13s%25s%20s\n", "ChnId", "PassId", "PortId", "user_buf_quota",
                      "UsrInjectQ_cnt", "BindInQ_cnt", "TotalPendingBuf_size", "usrLockedInjectCnt");

    for (u32ChnId = 0; u32ChnId < pstModDev->u32DevChnNum; u32ChnId++)
    {
        for (u32PassId = 0; u32PassId < pstModDev->u32DevPassNum; u32PassId++)
        {
            for (u32PortId = 0; u32PortId < pstModDev->pstDevPasses[u32PassId].u32InputPortNum; u32PortId++)
            {
                pstInputPort = &pstModDev->astDevChn[u32ChnId].astChnPass[u32PassId].pstInputPorts[u32PortId];
                MI_SYS_BUG_ON(209, !pstInputPort);
                if (pstInputPort->bPortEnable)
                {
                    handle.OnPrintOut(handle, "%7d%8d%8d", u32ChnId, u32PassId, u32PortId);
                    handle.OnPrintOut(handle, "%16d", 4);
                    handle.OnPrintOut(handle, "%16d", CamOsAtomicRead(&pstInputPort->usrInputPortBufQueueInjectBufCnt));
                    handle.OnPrintOut(handle, "%13d", CamOsAtomicRead(&pstInputPort->usrInputPortBufQueuePipeInBufCnt));
                    handle.OnPrintOut(handle, "%25lld", _MI_SYS_Proc_DevCalcInputportPendingBuflistSize(pstInputPort));
                    handle.OnPrintOut(handle, "%20d\n", CamOsAtomicRead(&pstInputPort->usrLockedInjectBufCnt));
                }
            }
        }
    }

    handle.OnPrintOut(handle, "%7s%8s%8s%20s%20s%25s\n", "ChnId", "PassId", "PortId", "curWorkingQ_cnt",
                      "workingTask_cnt", "lazzyRewindTask_cnt");

    for (u32ChnId = 0; u32ChnId < pstModDev->u32DevChnNum; u32ChnId++)
    {
        for (u32PassId = 0; u32PassId < pstModDev->u32DevPassNum; u32PassId++)
        {
            for (u32PortId = 0; u32PortId < pstModDev->pstDevPasses[u32PassId].u32InputPortNum; u32PortId++)
            {
                pstInputPort = &pstModDev->astDevChn[u32ChnId].astChnPass[u32PassId].pstInputPorts[u32PortId];
                MI_SYS_BUG_ON(236, !pstInputPort);
                if (pstInputPort->bPortEnable)
                {
                    handle.OnPrintOut(handle, "%7d%8d%8d", u32ChnId, u32PassId, u32PortId);
                    handle.OnPrintOut(handle, "%20d", MI_SYS_Pass_GetCurWorkingFifoInputQueueCnt(pstInputPort));
                    handle.OnPrintOut(handle, "%20d", MI_SYS_Pass_GetWorkingInputTaskCnt(pstInputPort));
                    handle.OnPrintOut(handle, "%25d\n", MI_SYS_Pass_GetLazzyRewindInputTaskCnt(pstInputPort));
                }
            }
        }
    }

    handle.OnPrintOut(handle, "\n%7s%8s%8s%8s%16s%18s%12s%12s%13s%10s%8s\n", "ChnId", "PassId", "PortId", "Enable",
                      "bind_module_id", "bind_module_name", "bind_DevId", "bind_ChnId", "bind_PortId", "bind_Type",
                      "enable");

    for (u32ChnId = 0; u32ChnId < pstModDev->u32DevChnNum; u32ChnId++)
    {
        for (u32PassId = 0; u32PassId < pstModDev->u32DevPassNum; u32PassId++)
        {
            for (u32PortId = 0; u32PortId < pstModDev->pstDevPasses[u32PassId].u32InputPortNum; u32PortId++)
            {
                pstInputPort = &pstModDev->astDevChn[u32ChnId].astChnPass[u32PassId].pstInputPorts[u32PortId];
                MI_SYS_BUG_ON(259, !pstInputPort);
                if (pstInputPort->pstBindPeerOutputPort)
                {
                    MI_COMMON_ModuleIdToPrefixName(
                        pstInputPort->pstBindPeerOutputPort->pstChnPass->pstDevChn->pstModDev->eModuleId,
                        bindModuleName);
                    handle.OnPrintOut(handle, "%7d%8d%8d%8d%16d%18s%12d%12d%13d%10d%8d\n", u32ChnId, u32PassId,
                                      u32PortId, pstInputPort->bPortEnable,
                                      pstInputPort->pstBindPeerOutputPort->pstChnPass->pstDevChn->pstModDev->eModuleId,
                                      bindModuleName, pstInputPort->pstBindPeerOutputPort->pstDevPass->pstModDev->u32DevId,
                                      pstInputPort->pstBindPeerOutputPort->pstChnPass->pstDevChn->u32ChannelId,
                                      pstInputPort->pstBindPeerOutputPort->u32PortId, pstInputPort->eBindType,
                                      pstInputPort->pstBindPeerOutputPort->bPortEnable);
                }
            }
        }
    }

    MI_SYS_Cmd_DumpInputportFrcInfo(handle, pstModDev);
    return MI_SUCCESS;
}

MI_S32 MI_SYS_Proc_DevDumpOutputportCommonInfo(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_SYS_ModDev_t *       pstModDev = (MI_SYS_ModDev_t *)pUsrData;
    MI_SYS_OutputPort_t *   pstOutputPort;
    MI_SYS_InputPort_t *    pstInputPort;
    char                    bindModuleName[20];
    struct CamOsListHead_t *pos;
    MI_U32                  u32ChnId;
    MI_U32                  u32PortId;
    MI_U32                  u32PassId;
    char                    u8ModuleName[32] = {0};

    MI_COMMON_ModuleIdToPrefixName(pstModDev->eModuleId, u8ModuleName);

    handle.OnPrintOut(handle, "\n----------------------Output port common info for %s  only for enabled port---------------------\n",
                      u8ModuleName);
    handle.OnPrintOut(handle, "%7s%8s%8s%9s%13s%14s%20s%20s%20s\n", "ChnId", "PassId", "PortId", "usrDepth",
                      "BufCntQuota", "usrLockedCnt", "totalOutPortInUsed", "DrvBkRefFifoQ_cnt", "DrvBkRefFifoQ_size");

    for (u32ChnId = 0; u32ChnId < pstModDev->u32DevChnNum; u32ChnId++)
    {
        for (u32PassId = 0; u32PassId < pstModDev->u32DevPassNum; u32PassId++)
        {
            for (u32PortId = 0; u32PortId < pstModDev->pstDevPasses[u32PassId].u32OutputPortNum; u32PortId++)
            {
                pstOutputPort = &pstModDev->astDevChn[u32ChnId].astChnPass[u32PassId].pstOutputPorts[u32PortId];
                MI_SYS_BUG_ON(317, !pstOutputPort);
                if (pstOutputPort->bPortEnable)
                {
                    handle.OnPrintOut(handle, "%7d%8d%8d%9d%13d", u32ChnId, u32PassId, u32PortId,
                                      pstOutputPort->u32UsrFifoCount, pstOutputPort->u32OutputPortBufCntQuota);
                    handle.OnPrintOut(handle, "%14d%20d", CamOsAtomicRead(&pstOutputPort->usrLockedBufCnt),
                                      CamOsAtomicRead(&pstOutputPort->totalOutputPortInUsedBuf));
                    handle.OnPrintOut(handle, "%20d%20lld\n", pstOutputPort->stDrvBkRefFifoQueue.queue_buf_count,
                                      MI_SYS_Buf_CalcBufSizeInQueue(&pstOutputPort->stDrvBkRefFifoQueue));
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
            for (u32PortId = 0; u32PortId < pstModDev->pstDevPasses[u32PassId].u32OutputPortNum; u32PortId++)
            {
                pstOutputPort = &pstModDev->astDevChn[u32ChnId].astChnPass[u32PassId].pstOutputPorts[u32PortId];
                MI_SYS_BUG_ON(342, !pstOutputPort);
                if (pstOutputPort->bPortEnable)
                {
                    handle.OnPrintOut(handle, "%7d%8d%8d", u32ChnId, u32PassId, u32PortId);
                    handle.OnPrintOut(handle, "%17d%17lld", pstOutputPort->stUsrGetFifoBufQueue.queue_buf_count,
                                      MI_SYS_Buf_CalcBufSizeInQueue(&pstOutputPort->stUsrGetFifoBufQueue));
                    handle.OnPrintOut(handle, "%20lld%24lld\n", pstOutputPort->u64UsrGetFifoBufQueueAddCnt,
                                      pstOutputPort->u64UsrGetFifoBufQueueDiscardCnt);
                }
            }
        }
    }

    handle.OnPrintOut(handle, "%7s%8s%8s%17s%17s%13s%13s\n", "ChnId", "PassId", "PortId", "workingTask_cnt",
                      "finishedTask_cnt", "PipeBuf_cnt", "MaxEnqTasks");

    for (u32ChnId = 0; u32ChnId < pstModDev->u32DevChnNum; u32ChnId++)
    {
        for (u32PassId = 0; u32PassId < pstModDev->u32DevPassNum; u32PassId++)
        {
            for (u32PortId = 0; u32PortId < pstModDev->pstDevPasses[u32PassId].u32OutputPortNum; u32PortId++)
            {
                pstOutputPort = &pstModDev->astDevChn[u32ChnId].astChnPass[u32PassId].pstOutputPorts[u32PortId];
                MI_SYS_BUG_ON(365, !pstOutputPort);
                if (pstOutputPort->bPortEnable)
                {
                    handle.OnPrintOut(handle, "%7d%8d%8d", u32ChnId, u32PassId, u32PortId);
                    handle.OnPrintOut(handle, "%17d%17d%13d%13d\n", MI_SYS_Pass_GetWorkingOutputTaskCnt(pstOutputPort),
                                      MI_SYS_Pass_GetFinishedOutputTaskCnt(pstOutputPort),
                                      CamOsAtomicRead(&pstOutputPort->usrOutputPortBufQueuePipeBufCnt),
                                      pstOutputPort->pstChnPass->u8MaxEnqueueTasks);
                }
            }
        }
    }

    MI_SYS_Cmd_DumpOutputportFrcInfo(handle, pstModDev);

    handle.OnPrintOut(handle, "\n----------------------------------------BindPeerInputPortList---------------------------------------\n");
    handle.OnPrintOut(handle, "%7s%8s%8s%8s%16s%18s%12s%12s%13s%10s%8s\n", "ChnId", "PassId", "PortId", "Enable",
                      "bind_module_id", "bind_module_name", "bind_DevId", "bind_ChnId", "bind_PortId", "bind_Type",
                      "enable");

    for (u32ChnId = 0; u32ChnId < pstModDev->u32DevChnNum; u32ChnId++)
    {
        for (u32PassId = 0; u32PassId < pstModDev->u32DevPassNum; u32PassId++)
        {
            for (u32PortId = 0; u32PortId < pstModDev->pstDevPasses[u32PassId].u32OutputPortNum; u32PortId++)
            {
                pstOutputPort = &pstModDev->astDevChn[u32ChnId].astChnPass[u32PassId].pstOutputPorts[u32PortId];
                MI_SYS_BUG_ON(397, !pstOutputPort);
                CamOsTsemDown(&pstOutputPort->stBindedInputListSemlock);
                CAM_OS_LIST_FOR_EACH(pos, &pstOutputPort->stBindPeerInputPortList)
                {
                    pstInputPort = CAM_OS_LIST_ENTRY(pos, MI_SYS_InputPort_t, stBindRelationShipList);
                    MI_SYS_BUG_ON(403, pstInputPort->pstBindPeerOutputPort != pstOutputPort);
                    MI_COMMON_ModuleIdToPrefixName(pstInputPort->pstChnPass->pstDevChn->pstModDev->eModuleId,
                                                   bindModuleName);
                    handle.OnPrintOut(handle, "%7d%8d%8d%8d%16d%18s%12d%12d%13d%10d%8d\n", u32ChnId, u32PassId,
                                      u32PortId, pstOutputPort->bPortEnable,
                                      pstInputPort->pstChnPass->pstDevChn->pstModDev->eModuleId, bindModuleName,
                                      pstInputPort->pstDevPass->pstModDev->u32DevId,
                                      pstInputPort->pstChnPass->pstDevChn->u32ChannelId, pstInputPort->u32PortId,
                                      pstInputPort->eBindType, pstInputPort->bPortEnable);
                }
                CamOsTsemUp(&pstOutputPort->stBindedInputListSemlock);
            }
        }
    }
    return MI_SUCCESS;
}

MI_S32 MI_SYS_Proc_DevDumpDevCommonInfo(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_SYS_ModDev_t *  pstModDev = (MI_SYS_ModDev_t *)pUsrData;
    MI_U32             u32ChnId;
    MI_U32             enabledChnNum = 0;
    MI_U32             u32PassId;
    char               u8ModuleName[32] = {0};
    MI_SYS_Cmdq_Info_t cmdqInfo;

    MI_COMMON_ModuleIdToPrefixName(pstModDev->eModuleId, u8ModuleName);
    memset(&cmdqInfo, 0, sizeof(cmdqInfo));

    handle.OnPrintOut(handle, "\n-----------------------------------------Common info for %s-----------------------------------------\n",
                      u8ModuleName);

    for (u32ChnId = 0; u32ChnId < pstModDev->u32DevChnNum; u32ChnId++)
    {
        if (pstModDev->astDevChn[u32ChnId].bChnEnable)
        {
            enabledChnNum++;
        }
    }

    handle.OnPrintOut(handle, "%8s%10s%9s%11s%12s\n", "ChnNum", "EnChnNum", "PassNum", "InPortNum", "OutPortNum");
    handle.OnPrintOut(handle, "%8d%10d%9d%11d%12d\n", pstModDev->u32DevChnNum, enabledChnNum, pstModDev->u32DevPassNum,
                      pstModDev->u32DevInputPortNum, pstModDev->u32DevOutputPortNum);

    handle.OnPrintOut(handle, "\n----------------------CMDQ kickoff counter-----------------------\n");
    for (u32PassId = 0; u32PassId < pstModDev->u32DevPassNum; u32PassId++)
    {
        if (!pstModDev->pstDevPasses[u32PassId].pstLoggedRT || !pstModDev->pstDevPasses[u32PassId].pstLoggedRT->pCmdInf)
        {
            continue;
        }
        memcpy(&cmdqInfo, pstModDev->pstDevPasses[u32PassId].pstLoggedRT->pCmdInf, sizeof(cmdqInfo));
        handle.OnPrintOut(handle, "%8s%12s%16s%16s%16s%16s%16s%16s\n", "PassId", "CmdqId", "TotalKickoff",
                          "KickoffFence", "Idle", "CmdqISRCnt", "DevISRCnt", "ISRCnt");
        handle.OnPrintOut(handle, "%8d%12d%16d%16d%16d%16d%16d%16d\n", u32PassId, cmdqInfo.s32CmdqId,
                          cmdqInfo.u32TotalKickoffCnt, cmdqInfo.u16LastKickOffFence,
                          cmdqInfo.u32TotalIdleBeforeKickoffCnt, pstModDev->pstDevPasses[u32PassId].u32CMDQISRCnt,
                          pstModDev->pstDevPasses[u32PassId].u32DevISRCnt, pstModDev->pstDevPasses[u32PassId].u32ISRCnt);
    }

    handle.OnPrintOut(handle, "%7s%20s%15s\n", "DevId", "current_buf_size", "Peak_buf_size");
    handle.OnPrintOut(handle, "%7x", pstModDev->u32DevId);
    handle.OnPrintOut(handle, "%20x", CamOsAtomicRead(&pstModDev->s32DevUsdCurrentBufSize));
    handle.OnPrintOut(handle, "%15x\n", CamOsAtomicRead(&pstModDev->s32DevUsdPeakBufSize));
    handle.OnPrintOut(handle, "%7s\n", "each dev buf info:");
    _MI_SYS_Proc_DevDumpBufInfo(handle, E_MI_SYS_DATA_TYPE_DEV, pstModDev);
    return MI_SUCCESS;
}

MI_S32 MI_SYS_Proc_DevDumpChnCommonInfo(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_SYS_ModDev_t *pstModDev = (MI_SYS_ModDev_t *)pUsrData;
    MI_U32           u32PortId;
    MI_U32           u32EnabledNum;
    MI_U32           u32ChnId;
    MI_U32           u32PassId;
    char             u8ModuleName[32] = {0};

    MI_COMMON_ModuleIdToPrefixName(pstModDev->eModuleId, u8ModuleName);

    handle.OnPrintOut(handle, "\n------------------------------Common info for%s only dump enabled chn------------------------------\n",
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
                for (u32PortId = 0; u32PortId < pstModDev->pstDevPasses[u32PassId].u32OutputPortNum; u32PortId++)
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
            _MI_SYS_Proc_DevDumpBufInfo(handle, E_MI_SYS_DATA_TYPE_CHN, &pstModDev->astDevChn[u32ChnId]);
        }
    }
    return MI_SUCCESS;
}

inline DRV_PROC_ITEM_S *MI_SYS_Proc_DevDrvAddDev(MI_U8 *entry_name, DRV_PROC_EX_S *pfnOpt, void *data,
                                                 CamProcEntry_t *proc_dir_entry)
{
    return MI_SYS_PROC_AddDev((char *)entry_name, pfnOpt, data, proc_dir_entry);
}

inline void MI_SYS_Proc_DevDrvRemoveDev(char *entry_name)
{
    MI_SYS_PROC_RemoveDev(entry_name);
}

MI_S32 MI_SYS_Proc_DevOnPrintOutVprintk(MI_SYS_DEBUG_HANDLE_t handle, char *data, ...)
{
    unsigned int u32MsgLen;
    char         nLineStr[256] = {0};
    va_list      arg_ptr;

    va_start(arg_ptr, data);
    u32MsgLen = vsnprintf(nLineStr, sizeof(nLineStr), data, arg_ptr);
    va_end(arg_ptr);
    if (u32MsgLen >= sizeof(nLineStr))
    {
        memcpy(&nLineStr[sizeof(nLineStr) - 5], "...\n", 5);
    }
    CamOsPrintf("%s", nLineStr);
    return MI_SUCCESS;
}

MI_S32 MI_SYS_Proc_DevOnPrintOutSeqWrite(MI_SYS_DEBUG_HANDLE_t handle, char *data, ...)
{
    struct seq_file *seq = (struct seq_file *)handle.file;
    va_list          arg_ptr;

    MI_SYS_BUG_ON(627, !handle.file);
    va_start(arg_ptr, data);
    seq_vprintf(seq, data, arg_ptr);
    va_end(arg_ptr);
    return MI_SUCCESS;
}

static MI_S32 _MI_SYS_Proc_DevCommon_Help(CamProcSeqFile_t *q, void *pData)
{
    DRV_PROC_ITEM_S *     pstProcItem = (DRV_PROC_ITEM_S *)pData;
    MI_SYS_DEBUG_HANDLE_t handle;
    char                  module_name[20];

    handle.file       = (void *)q;
    handle.OnPrintOut = MI_SYS_Proc_DevOnPrintOutVprintk;
    MI_COMMON_ModuleIdToPrefixName(pstProcItem->pstModDev->eModuleId, module_name);

    handle.OnPrintOut(handle, "-------------------------------%s start----------------------------------\n", __FUNCTION__);
    handle.OnPrintOut(handle, "entry_name=%s  eModuleId=0x%x  DevId=0x%x   InputPortNum=0x%x   OutputPortNum=0x%x\n",
                      pstProcItem->entry_name, pstProcItem->pstModDev->eModuleId, pstProcItem->pstModDev->u32DevId,
                      pstProcItem->pstModDev->u32DevInputPortNum, pstProcItem->pstModDev->u32DevOutputPortNum);
    handle.OnPrintOut(handle, "use     cat /proc/mi_modules/%s/%s     to get attr supported by MI_SYS and this module\n",
                      module_name, pstProcItem->entry_name);
    handle.OnPrintOut(handle, "use     echo help > /proc/mi_modules/%s/%s     to get help\n", module_name,
                      pstProcItem->entry_name);
    handle.OnPrintOut(handle, "-------------------------------%s end----------------------------------\n", __FUNCTION__);
    return MI_SUCCESS;
}

#define MI_SYS_PROC_DEV_ARGS_MAX 20

static inline MI_S32 _MI_SYS_Proc_DevParseStringsStart(MI_U8 *pStr, MI_U8 **argv)
{
    MI_U8 *pStr1 = pStr;
    MI_U8 *pStr2;
    MI_U8  u8CmdSize;
    MI_U8  i = 0;

    MI_SYS_BUG_ON(669, !pStr);
    while (i < MI_SYS_PROC_DEV_ARGS_MAX)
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
        if (!u8CmdSize)
        {
            break;
        }
        argv[i] = CamOsMemAlloc(u8CmdSize + 1);
        if (!argv[i])
        {
            argv[i] = (MI_U8 *)"";
            break;
        }
        strncpy((char *)argv[i], (char *)pStr1, u8CmdSize);
        argv[i][u8CmdSize] = '\0';
        i++;
        pStr1 = pStr2;
    }
    return i;
}

static inline MI_S32 _MI_SYS_Proc_DevParseStringsEnd(MI_U8 argc, MI_U8 **argv)
{
    MI_U8 i;

    MI_SYS_BUG_ON(708, !argc);
    for (i = 0; i < argc; i++)
    {
        MI_SYS_BUG_ON(712, !argv[i]);
        CamOsMemRelease(argv[i]);
    }
    return MI_SUCCESS;
}

void _MI_SYS_Proc_DevCommonRead(CamProcSeqFile_t *q, void *pData)
{
    DRV_PROC_ITEM_S *            pstProcItem = (DRV_PROC_ITEM_S *)pData;
    MI_S32                       ret;
    mi_sys_ModuleDevProcfsOps_t *pstModuleProcfsOps = &pstProcItem->Ops;
    MI_SYS_DEBUG_HANDLE_t        handle;

    if (!smp_load_acquire(&pstProcItem->pstModDev))
    {
        return;
    }
    handle.file       = (void *)q;
    handle.OnPrintOut = MI_SYS_Proc_DevOnPrintOutSeqWrite;

    switch (pstProcItem->pstModDev->eModuleId)
    {
        case E_MI_MODULE_ID_RGN:
        case E_MI_MODULE_ID_FB:
        case E_MI_MODULE_ID_HDMI:
        case E_MI_MODULE_ID_GFX:
        case E_MI_MODULE_ID_PANEL:
        case E_MI_MODULE_ID_CIPHER:
            break;
        default:
            MI_SYS_Proc_DevDumpDevCommonInfo(handle, pstProcItem->pstModDev->u32DevId, pstProcItem->pstModDev);
            MI_SYS_Proc_DevDumpChnCommonInfo(handle, pstProcItem->pstModDev->u32DevId, pstProcItem->pstModDev);
            MI_SYS_Proc_DevDumpInputportCommonInfo(handle, pstProcItem->pstModDev->u32DevId, pstProcItem->pstModDev);
            MI_SYS_Proc_DevDumpOutputportCommonInfo(handle, pstProcItem->pstModDev->u32DevId, pstProcItem->pstModDev);
            break;
    }

    if (pstModuleProcfsOps->OnDumpDevAttr)
    {
        ret = pstModuleProcfsOps->OnDumpDevAttr(handle, pstProcItem->pstModDev->u32DevId,
                                                pstProcItem->pstModDev->pUsrData);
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
    return;

FAIL:
    _MI_SYS_Proc_DevCommon_Help(q, pData);
    if (pstModuleProcfsOps->OnHelp)
    {
        pstModuleProcfsOps->OnHelp(handle, pstProcItem->pstModDev->u32DevId, pstProcItem->pstModDev->pUsrData);
    }
    CamProcSeqPrintf(q, "debug code in %s:%d  ret=0x%x\n", __FUNCTION__, 820, ret);
}

void _MI_SYS_Proc_DevCommonWrite(char *pBuf, int nLen, void *pData)
{
    DRV_PROC_ITEM_S *            pstProcItem        = (DRV_PROC_ITEM_S *)pData;
    mi_sys_ModuleDevProcfsOps_t *pstModuleProcfsOps = &pstProcItem->Ops;
    MI_SYS_DEBUG_HANDLE_t        handle;
    MI_U8                        u8StringCount;
    MI_U8 *                      pu8Argv[MI_SYS_PROC_DEV_ARGS_MAX];
    MI_U8                        i;

    if (!smp_load_acquire(&pstProcItem->pstModDev))
    {
        return;
    }
    handle.file       = pData;
    handle.OnPrintOut = MI_SYS_Proc_DevOnPrintOutVprintk;

    for (i = 0; i < MI_SYS_PROC_DEV_ARGS_MAX; i++)
    {
        pu8Argv[i] = (MI_U8 *)"";
    }
    u8StringCount = _MI_SYS_Proc_DevParseStringsStart((MI_U8 *)pBuf, pu8Argv);
    if (!u8StringCount)
    {
        return;
    }
    if (!strcmp((char *)pu8Argv[0], "help"))
    {
        _MI_SYS_Proc_DevCommon_Help(NULL, pData);
        if (pstModuleProcfsOps->OnHelp)
        {
            pstModuleProcfsOps->OnHelp(handle, pstProcItem->pstModDev->u32DevId, pstProcItem->pstModDev->pUsrData);
        }
    }
    else if (pstModuleProcfsOps->OnExecCmd)
    {
        pstModuleProcfsOps->OnExecCmd(handle, pstProcItem->pstModDev->u32DevId, u8StringCount, pu8Argv,
                                      pstProcItem->pstModDev->pUsrData);
    }
    _MI_SYS_Proc_DevParseStringsEnd(u8StringCount, pu8Argv);
}

COMMON_PROC_PARAM_S s_stCommonProc = {
    .pfnReadProc  = _MI_SYS_Proc_DevCommonRead,
    .pfnWriteProc = _MI_SYS_Proc_DevCommonWrite,
};

void MI_SYS_Proc_DevCommonReg(MI_SYS_ModDev_t *pstModDev, mi_sys_ModuleDevProcfsOps_t *pstModuleProcfsOps,
                              CamProcEntry_t *proc_dir_entry)
{
    u8               aszBuf[16];
    u8               prefix_name[10];
    DRV_PROC_EX_S    pfnOpt;
    DRV_PROC_ITEM_S *pProcItem;

    MI_SYS_BUG_ON(875, !pstModDev);
    MI_SYS_BUG_ON(876, pstModDev->eModuleId >= E_MI_MODULE_ID_MAX);

    memset(aszBuf, 0, sizeof(aszBuf));
    memset(prefix_name, 0, sizeof(prefix_name));
    MI_COMMON_ModuleIdToPrefixName(pstModDev->eModuleId, (char *)prefix_name);
    CamOsSnprintf((char *)aszBuf, sizeof(aszBuf), "%s%d", prefix_name, pstModDev->u32DevId);

    pfnOpt.fnRead  = s_stCommonProc.pfnReadProc;
    pfnOpt.fnWrite = s_stCommonProc.pfnWriteProc;
    pProcItem      = MI_SYS_Proc_DevDrvAddDev(aszBuf, &pfnOpt, pstModuleProcfsOps, proc_dir_entry);
    if (!pProcItem)
    {
        DBG_ERR(895, "%s:%d  \n", __FUNCTION__, 895);
        return;
    }
    /* The file is there already; its functions do nothing until this is set. */
    smp_store_release(&pProcItem->pstModDev, pstModDev);
}

void MI_SYS_Proc_DevCommonUnReg(MI_SYS_ModDev_t *pstModDev)
{
    MI_U8 aszBuf[16];
    u8    prefix_name[10];

    MI_SYS_BUG_ON(933, !pstModDev);
    MI_SYS_BUG_ON(934, pstModDev->eModuleId >= E_MI_MODULE_ID_MAX);

    memset(aszBuf, 0, sizeof(aszBuf));
    memset(prefix_name, 0, sizeof(prefix_name));
    MI_COMMON_ModuleIdToPrefixName(pstModDev->eModuleId, (char *)prefix_name);
    CamOsSnprintf((char *)aszBuf, sizeof(aszBuf), "%s%d", prefix_name, pstModDev->u32DevId);
    MI_SYS_Proc_DevDrvRemoveDev((char *)aszBuf);
}

inline void _MI_SYS_Proc_AllocatorReadProc(CamProcSeqFile_t *q, void *pData)
{
    ALLOCATOR_PROC_ITEM_S *item = (ALLOCATOR_PROC_ITEM_S *)pData;
    MI_SYS_DEBUG_HANDLE_t  handle;

    MI_SYS_BUG_ON(949, item->read != _MI_SYS_Proc_AllocatorReadProc);
    handle.file       = (void *)q;
    handle.OnPrintOut = MI_SYS_Proc_DevOnPrintOutSeqWrite;
    if (item->Ops.OnDumpAllocatorAttr)
    {
        item->Ops.OnDumpAllocatorAttr(handle, item->allocator_private_data);
    }
    else
    {
        MI_SYS_BUG(958);
    }
}

COMMON_PROC_PARAM_S s_stAllocatorProc = {
    .pfnReadProc = _MI_SYS_Proc_AllocatorReadProc,
};
