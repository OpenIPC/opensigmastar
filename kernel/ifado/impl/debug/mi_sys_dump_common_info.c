#include <linux/kernel.h>
#include <linux/string.h>

#include "mi_debug_sys_proc.h"
#include "../../interface/include/internal/kernel/mi_common_internal.h"
#include "../sys/mi_sys_cmdq.h"
#include "../sys/mi_sys_mma_heap.h"

#define BUFINFO_MAGIC_NUM 0x4d4e
#define TITLE_LEN         128

typedef enum
{
    E_DUMP_BUF_CHN = 0,
    E_DUMP_BUF_DEV = 1,
} DUMP_BUF_TYPE_e;

#define FOR_EACH_PORT(dev, chn, pass, port, num)                             \
    for (chn = 0; chn < (dev)->u16DevChnNum; chn++)                          \
        for (pass = 0; pass < (dev)->u8DevPassNum; pass++)                   \
            for (port = 0; port < (dev)->pstDevPasses[pass].num; port++)

void MI_SYS_Proc_DevDumpTitle(MI_SYS_DEBUG_HANDLE_t handle, const char *fmt, ...)
{
    char    szLine[TITLE_LEN];
    va_list args;
    int     n;

    CamOsMemset(szLine, '-', sizeof(szLine));
    va_start(args, fmt);
    n = CamOsVsnprintf(szLine, sizeof(szLine), fmt, args);
    va_end(args);
    if (n <= 0 || n >= TITLE_LEN)
    {
        return;
    }
    szLine[n]                       = '-';
    szLine[n + (TITLE_LEN - n) / 2] = '\0';
    DBG_OUT("\n%s%s\n", szLine + n, szLine);
}

static MI_U64 _MI_SYS_Proc_DevBufRefSize(MI_SYS_Buf_Ref_t *pstBufRef)
{
    MI_SYS_BufInfo_t *pstInfo = &pstBufRef->bufinfo;
    MI_U64            u64Size = 0;
    MI_U8             i;

    switch (pstInfo->eBufType)
    {
        case E_MI_SYS_BUFDATA_RAW:
            return pstInfo->stRawData.u32BufSize;
        case E_MI_SYS_BUFDATA_FRAME:
            return pstInfo->stFrameData.u32BufSize;
        case E_MI_SYS_BUFDATA_MULTIPLANE:
            for (i = 0; i < pstInfo->stFrameDataMultiPlane.u8SubPlaneNum && i < MI_SYS_MAX_SUB_PLANE_CNT; i++)
            {
                u64Size += pstInfo->stFrameDataMultiPlane.stSubPlanes[i].u32BufSize;
            }
            return u64Size;
        default:
            return 0;
    }
}

static MI_U64 _MI_SYS_Proc_DevCalcInputportPendingBuflistSize(MI_SYS_InputPort_t *pstInputPort)
{
    MI_SYS_Buf_Ref_t *pstBufRef;
    MI_U64            u64Size = 0;

    CamOsTsemDown(&pstInputPort->pstDevPass->input_workingqueue_semlock);
    CAM_OS_LIST_FOR_EACH_ENTRY(pstBufRef, &pstInputPort->cur_working_input_queue, list_in_port)
    {
        u64Size += _MI_SYS_Proc_DevBufRefSize(pstBufRef);
    }
    CamOsTsemUp(&pstInputPort->pstDevPass->input_workingqueue_semlock);
    return u64Size;
}

static MI_U64 _MI_SYS_Proc_DevCalcBufSizeInQueue(MI_SYS_Buf_Queue_t *pstQueue)
{
    MI_SYS_Buf_Ref_t *pstBufRef;
    MI_U64            u64Size = 0;

    CamOsMutexLock(&pstQueue->mtx);
    CAM_OS_LIST_FOR_EACH_ENTRY(pstBufRef, &pstQueue->list, list)
    {
        u64Size += _MI_SYS_Proc_DevBufRefSize(pstBufRef);
    }
    CamOsMutexUnlock(&pstQueue->mtx);
    return u64Size;
}

static MI_BOOL _MI_SYS_Proc_DevChnPassHasWork(MI_SYS_ChnPass_t *pstChnPass)
{
    MI_U8 i;

    if (CamOsAtomicRead(&pstChnPass->atomDoDirectCnt) > 0)
    {
        return TRUE;
    }
    for (i = 0; i < pstChnPass->u8InputPortNum; i++)
    {
        if (pstChnPass->pstInputPorts[i].pstBindPeerOutputPort)
        {
            return TRUE;
        }
    }
    for (i = 0; i < pstChnPass->u8OutputPortNum; i++)
    {
        if (!CAM_OS_LIST_EMPTY(&pstChnPass->pstOutputPorts[i].stBindPeerInputPortList) || pstChnPass->pstOutputPorts[i].u8UsrFifoCount)
        {
            return TRUE;
        }
    }
    return FALSE;
}

static void _MI_SYS_Proc_DevDumpChunks(MI_SYS_DEBUG_HANDLE_t handle, MI_SYS_Chunk_Mgr_t *pstChunkMgr, DUMP_BUF_TYPE_e eType, void *pOwner)
{
    MI_SYS_Chunk_Info_t *pstChunk;
    void *               p;

    CamOsTsemDown(&pstChunkMgr->semlock);
    for (pstChunk = pstChunkMgr->chunks; pstChunk; pstChunk = pstChunk->next)
    {
        if (pstChunk->used != 1 || (pstChunk->v2Private & 0xffff) != BUFINFO_MAGIC_NUM)
        {
            continue;
        }
        p = NULL;
        if (eType == E_DUMP_BUF_CHN)
        {
            p = g_pstSysModRefDbgParam->MI_SYS_Debug_GetDevChnInfo(pstChunk->v2Private);
        }
        else if (!(pstChunk->v2Private & 0x400000))
        {
            p = (void *)(MI_VIRT)(pstChunk->v2Private >> 32);
        }
        if (p == pOwner)
        {
            DBG_OUT("%20lx%20lx%20x%20s\n", pstChunk->offset, pstChunk->length, pstChunk->used, pstChunk->buf_name[0] ? pstChunk->buf_name : pstChunk->task_comm);
        }
    }
    CamOsTsemUp(&pstChunkMgr->semlock);
}

static void _MI_SYS_Proc_DevDumpHeap(MI_SYS_DEBUG_HANDLE_t handle, MI_SYS_Mma_Allocator_t *pstAllocator, DUMP_BUF_TYPE_e eType, void *pOwner)
{
    MI_SYS_Chunk_Mgr_t *pstChunkMgr;

    CamOsMutexLock(&pstAllocator->semlock);
    _MI_SYS_Proc_DevDumpChunks(handle, &pstAllocator->chunk_mgr, eType, pOwner);
    CAM_OS_LIST_FOR_EACH_ENTRY(pstChunkMgr, &pstAllocator->chunk_mgr.children_list, children_list)
    {
        _MI_SYS_Proc_DevDumpChunks(handle, pstChunkMgr, eType, pOwner);
    }
    CamOsMutexUnlock(&pstAllocator->semlock);
}

static void _MI_SYS_Proc_DevDumpBufInfo(MI_SYS_DEBUG_HANDLE_t handle, DUMP_BUF_TYPE_e eType, void *pOwner)
{
    MI_SYS_Mma_Allocator_t *pstAllocator;
    MI_SYS_Mma_Allocator_t *pstChild;

    DBG_OUT("%20s%20s%20s%20s\n", "offset", "length", "used_flag", "task_name");
    CamOsTsemDown(&g_pstSysModRefDbgParam->g_mmaListSemlock);
    CAM_OS_LIST_FOR_EACH_ENTRY(pstAllocator, g_pstSysModRefDbgParam->p_stmmaHeapList, list)
    {
        _MI_SYS_Proc_DevDumpHeap(handle, pstAllocator, eType, pOwner);
        CAM_OS_LIST_FOR_EACH_ENTRY(pstChild, &pstAllocator->children_list, list)
        {
            _MI_SYS_Proc_DevDumpHeap(handle, pstChild, eType, pOwner);
        }
    }
    CamOsTsemUp(&g_pstSysModRefDbgParam->g_mmaListSemlock);
}

MI_S32 MI_SYS_Proc_DevDumpDevCommonInfo(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData)
{
    MI_SYS_ModDev_t *  pstModDev = pUsrData;
    MI_SYS_DevPass_t * pstPass;
    MI_SYS_Cmdq_Info_t stCmdq;
    MI_BOOL            bCmdq;
    char               szModule[32] = "";
    MI_U32             u32EnChnNum  = 0;
    MI_U32             i;

    MI_COMMON_ModuleIdToPrefixName(pstModDev->eModuleId, szModule);
    MI_SYS_Proc_DevDumpTitle(handle, "Common info for %s", szModule);
    for (i = 0; i < pstModDev->u16DevChnNum; i++)
    {
        if (pstModDev->astDevChn[i].bChnEnable)
        {
            u32EnChnNum++;
        }
    }
    DBG_OUT("%8s%10s%9s%11s%12s\n", "ChnNum", "EnChnNum", "PassNum", "InPortNum", "OutPortNum");
    DBG_OUT("%8d%10d%9d%11d%12d\n", pstModDev->u16DevChnNum, u32EnChnNum, pstModDev->u8DevPassNum, pstModDev->u8DevInputPortNum, pstModDev->u8DevOutputPortNum);

    MI_SYS_Proc_DevDumpTitle(handle, "devpass pm status");
    for (i = 0; i < pstModDev->u8DevPassNum; i++)
    {
        DBG_OUT("%8s%12s\n", "PassId", "PmStatus");
        DBG_OUT("%8d%12d\n", i, pstModDev->pstDevPasses[i].ePmStatus);
    }

    MI_SYS_Proc_DevDumpTitle(handle, "CMDQ kickoff counter");
    for (i = 0; i < pstModDev->u8DevPassNum; i++)
    {
        pstPass = &pstModDev->pstDevPasses[i];
        CamOsTsemDown(&pstPass->stLastBarrierSemlock);
        bCmdq = pstPass->pstLoggedRT && pstPass->pstLoggedRT->pCmdInf;
        if (bCmdq)
        {
            CamOsMemcpy(&stCmdq, pstPass->pstLoggedRT->pCmdInf, sizeof(stCmdq));
        }
        CamOsTsemUp(&pstPass->stLastBarrierSemlock);
        if (!bCmdq)
        {
            continue;
        }
        DBG_OUT("%8s%12s%16s%16s%16s%16s%16s%16s\n", "PassId", "CmdqId", "TotalKickoff", "KickoffFence", "Idle", "CmdqISRCnt", "DevISRCnt", "ISRCnt");
        DBG_OUT("%8d%12d%16d%16d%16d%16d%16d%16d\n", i, stCmdq.s32CmdqId, stCmdq.u32TotalKickoffCnt, stCmdq.u16LastKickOffFence, stCmdq.u32TotalIdleBeforeKickoffCnt, pstPass->u32CMDQISRCnt, pstPass->u32DevISRCnt, pstPass->u32ISRCnt);
    }

    DBG_OUT("%7s%20s%15s\n", "DevId", "current_buf_size", "Peak_buf_size");
    DBG_OUT("%7x%20x%15x\n", pstModDev->u8DevId, CamOsAtomicRead(&pstModDev->s32DevUsdCurrentBufSize), CamOsAtomicRead(&pstModDev->s32DevUsdPeakBufSize));
    DBG_OUT("%7s\n", "each dev buf info:");
    _MI_SYS_Proc_DevDumpBufInfo(handle, E_DUMP_BUF_DEV, pstModDev);

    MI_SYS_Proc_DevDumpTitle(handle, "DevPass Reset Debug");
    DBG_OUT("%7s%16s%16s%16s\n", "PassId", "CmdqResetDelay", "CmdqResetCnt", "DevPassResetCnt");
    for (i = 0; i < pstModDev->u8DevPassNum; i++)
    {
        pstPass = &pstModDev->pstDevPasses[i];
        DBG_OUT("%7d%16d%16d%16d\n", i, pstPass->u16DelayCmdqResetMs, pstPass->pstLastCmdQ ? pstPass->pstLastCmdQ->u16CmdqResetCount : 0, pstPass->u16ResetCount);
    }
    return MI_SUCCESS;
}

static void _MI_SYS_Proc_DevDumpLatency(MI_SYS_DEBUG_HANDLE_t handle, MI_SYS_ChnPass_t *pstChnPass, MI_U32 u32ChnId, MI_U32 u32PassId)
{
    MI_SYS_StatTimeInfo_t *pstStat = pstChnPass->stChnPassPerfStatics.astContentPipeDelayInUS;
    MI_U32                 i;

    MI_SYS_Proc_DevDumpTitle(handle, "chn%u pass%u from buf fire to build task ", u32ChnId, u32PassId);
    DBG_OUT("%45s%15s%15s%15s\n", "Min", "Max", "Avg", "Diff");
    DBG_OUT("%45lld%15lld%15lld%15lld\n", pstStat->u64MinTimeInUS, pstStat->u64MaxTimeInUS, pstStat->u64AvgTimeInUS, pstStat->u64DiffTimeInUS);
    MI_SYS_Proc_DevDumpTitle(handle, "chn%u pass%u pipeline delay in us", u32ChnId, u32PassId);
    DBG_OUT("%30s%15s%15s%15s%15s\n", "Flow", "Min", "Max", "Avg", "Diff");
    for (i = E_MI_SYS_CHNOPS_PREPROCESS_INPUTTASK; i < E_MI_SYS_CHNOPS_MAX; i++)
    {
        DBG_OUT("%30s%15lld%15lld%15lld%15lld\n", _MI_SYS_IMPL_ChnPass_ActionName(i), pstStat[i].u64MinTimeInUS, pstStat[i].u64MaxTimeInUS, pstStat[i].u64AvgTimeInUS, pstStat[i].u64DiffTimeInUS);
    }
}

MI_S32 MI_SYS_Proc_DevDumpChnCommonInfo(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData)
{
    MI_SYS_ModDev_t * pstModDev = pUsrData;
    MI_SYS_DevChn_t * pstChn;
    MI_SYS_ChnPass_t *pstChnPass;
    char              szModule[32] = "";
    MI_U32            u32ChnId;
    MI_U32            u32PassId;
    MI_U32            i;
    MI_U32            u32In;
    MI_U32            u32Out;

    MI_COMMON_ModuleIdToPrefixName(pstModDev->eModuleId, szModule);
    MI_SYS_Proc_DevDumpTitle(handle, "Common info for %s only dump enabled chn", szModule);
    DBG_OUT("%7s%8s%10s%11s%13s\n", "ChnId", "PassNum", "EnInPNum", "EnOutPNum", "MMAHeapName");
    for (u32ChnId = 0; u32ChnId < pstModDev->u16DevChnNum; u32ChnId++)
    {
        pstChn = &pstModDev->astDevChn[u32ChnId];
        if (!pstChn->bChnEnable)
        {
            continue;
        }
        for (u32PassId = 0; u32PassId < pstModDev->u8DevPassNum; u32PassId++)
        {
            pstChnPass = &pstChn->astChnPass[u32PassId];
            for (i = 0, u32In = 0; i < pstChnPass->u8InputPortNum; i++)
            {
                u32In += pstChnPass->pstInputPorts[i].bPortEnable ? 1 : 0;
            }
            for (i = 0, u32Out = 0; i < pstChnPass->u8OutputPortNum; i++)
            {
                u32Out += pstChnPass->pstOutputPorts[i].bPortEnable ? 1 : 0;
            }
            DBG_OUT("%7d%8d%8d%11d%13s\n", u32ChnId, u32PassId, u32In, u32Out, pstChn->pu8MMAHeapName);
        }
    }

    for (u32ChnId = 0; u32ChnId < pstModDev->u16DevChnNum; u32ChnId++)
    {
        pstChn = &pstModDev->astDevChn[u32ChnId];
        if (!pstChn->bChnEnable)
        {
            continue;
        }
        DBG_OUT("%7s%20s%15s%10s\n", "ChnId", "current_buf_size", "Peak_buf_size", "user_pid");
        DBG_OUT("%7x%20x%15x%10d\n", u32ChnId, CamOsAtomicRead(&pstChn->s32ChnUsdCurrentBufSize), CamOsAtomicRead(&pstChn->s32ChnUsdPeakBufSize), pstChn->s32Pid);
        DBG_OUT("%7s\n", "each chn buf info:");
        _MI_SYS_Proc_DevDumpBufInfo(handle, E_DUMP_BUF_CHN, pstChn);
    }

    for (u32ChnId = 0; u32ChnId < pstModDev->u16DevChnNum; u32ChnId++)
    {
        pstChn = &pstModDev->astDevChn[u32ChnId];
        for (u32PassId = 0; pstChn->bChnEnable && u32PassId < pstModDev->u8DevPassNum; u32PassId++)
        {
            if (_MI_SYS_Proc_DevChnPassHasWork(&pstChn->astChnPass[u32PassId]))
            {
                _MI_SYS_Proc_DevDumpLatency(handle, &pstChn->astChnPass[u32PassId], u32ChnId, u32PassId);
            }
        }
    }
    return MI_SUCCESS;
}

static MI_U32 _MI_SYS_Cmd_Fps(MI_SYS_Frc_RateClac_t *pstFrc, MI_U32 *pu32Fraction)
{
    if (!pstFrc->stFR.u32Den)
    {
        *pu32Fraction = 0;
        return 0;
    }
    *pu32Fraction = pstFrc->stFR.u32Num * 100 / pstFrc->stFR.u32Den % 100;
    return pstFrc->stFR.u32Num / pstFrc->stFR.u32Den;
}

static void _MI_SYS_Cmd_DumpInputportFrcInfo(MI_SYS_DEBUG_HANDLE_t handle, MI_SYS_ModDev_t *pstModDev)
{
    MI_SYS_InputPort_t *pstPort;
    MI_U32              u32ChnId;
    MI_U32              u32PassId;
    MI_U32              u32PortId;
    MI_U32              u32Fps;
    MI_U32              u32Fraction;

    DBG_OUT("\n%7s%8s%8s%12s%12s%15s%7s%12s%12s%12s%18s%10s%14s\n", "ChnId", "PassId", "PortId", "SrcFrmrate", "DstFrmrate", "GetFrame/Ms", "FPS", "FinishCnt", "RewindCnt", "DropCnt", "DropNonSyncCnt", "FrcType", "FrcStrategy");
    FOR_EACH_PORT(pstModDev, u32ChnId, u32PassId, u32PortId, u8InputPortNum)
    {
        pstPort = &pstModDev->astDevChn[u32ChnId].astChnPass[u32PassId].pstInputPorts[u32PortId];
        if (!pstPort->bPortEnable)
        {
            continue;
        }
        u32Fps = _MI_SYS_Cmd_Fps(&pstPort->stRtFRC[1], &u32Fraction);
        DBG_OUT("%7d%8d%8d", u32ChnId, u32PassId, u32PortId);
        DBG_OUT("%9d/%2d%9d/%2d%10d/%4d%4d.%02d", pstPort->stSrcFrmrate.u32Num, pstPort->stSrcFrmrate.u32Den, pstPort->stDstFrmrate.u32Num, pstPort->stDstFrmrate.u32Den, pstPort->stRtFRC[1].stFR.u32Num / 1000, pstPort->stRtFRC[1].stFR.u32Den, u32Fps, u32Fraction);
        DBG_OUT("%12d%12d%12d%12d%12d%12d\n", pstPort->u32FinishCnt, pstPort->u32RewindCnt, pstPort->u32DropCnt, pstPort->u32DropNonSyncCnt, pstPort->stFrcAttr.eType, pstPort->stFrcAttr.eStrategy);
    }
}

static void _MI_SYS_Cmd_DumpOutputportFrcInfo(MI_SYS_DEBUG_HANDLE_t handle, MI_SYS_ModDev_t *pstModDev)
{
    MI_SYS_OutputPort_t *pstPort;
    MI_SYS_InputPort_t * pstUserPort;
    MI_BOOL              bUserPort    = FALSE;
    char                 szModule[32] = "";
    MI_U32               u32ChnId;
    MI_U32               u32PassId;
    MI_U32               u32PortId;
    MI_U32               u32Fps;
    MI_U32               u32Fraction;

    DBG_OUT("%7s%8s%8s%15s%7s%12s%12s%13s%12s%17s%19s%18s%15s\n", "ChnId", "PassId", "PortId", "GetFrame/Ms", "FPS", "FinishCnt", "RewindCnt", "GetTotalCnt", "GetOkCnt", "GetIntoMaxCnt", "GetIntoMmaLackCnt", "GetIntoTotalCnt", "GetIntoFrcCnt");
    FOR_EACH_PORT(pstModDev, u32ChnId, u32PassId, u32PortId, u8OutputPortNum)
    {
        pstPort = &pstModDev->astDevChn[u32ChnId].astChnPass[u32PassId].pstOutputPorts[u32PortId];
        if (pstPort->pstUserPort)
        {
            bUserPort = TRUE;
        }
        if (!pstPort->bPortEnable)
        {
            continue;
        }
        u32Fps = _MI_SYS_Cmd_Fps(&pstPort->stRtFRC[1], &u32Fraction);
        DBG_OUT("%7d%8d%8d", u32ChnId, u32PassId, u32PortId);
        DBG_OUT("%10d/%4d%4d.%02d", pstPort->stRtFRC[1].stFR.u32Num / 1000, pstPort->stRtFRC[1].stFR.u32Den, u32Fps, u32Fraction);
        DBG_OUT("%12d%12d%13d%12d%17d%19d%18d%15d\n", pstPort->u32FinishCnt, pstPort->u32RewindCnt, pstPort->u32GetTotalCnt, pstPort->u32GetOkCnt, pstPort->u32GetIntoMaxCnt, pstPort->u32GetIntoMmaLackCnt, pstPort->u32GetIntoTotalCnt, pstPort->u32GetIntoFrcCnt);
    }
    if (!bUserPort)
    {
        return;
    }

    MI_COMMON_ModuleIdToPrefixName(pstModDev->eModuleId, szModule);
    DBG_OUT("\n----------------------Userport common info for %s only for enabled port---------------------\n", szModule);
    DBG_OUT("%7s%8s%8s%12s%12s%15s%7s%14s%10s\n", "ChnId", "PassId", "PortId", "SrcFrmrate", "DstFrmrate", "GetFrame/Ms", "FPS", "FrcStrategy", "FrcType");
    FOR_EACH_PORT(pstModDev, u32ChnId, u32PassId, u32PortId, u8OutputPortNum)
    {
        pstUserPort = pstModDev->astDevChn[u32ChnId].astChnPass[u32PassId].pstOutputPorts[u32PortId].pstUserPort;
        if (!pstUserPort || !pstUserPort->bPortEnable)
        {
            continue;
        }
        u32Fps = _MI_SYS_Cmd_Fps(&pstUserPort->stRtFRC[1], &u32Fraction);
        DBG_OUT("%7d%8d%8d", u32ChnId, u32PassId, u32PortId);
        DBG_OUT("%9d/%2d%9d/%2d%10d/%4d%4d.%02d", pstUserPort->stSrcFrmrate.u32Num, pstUserPort->stSrcFrmrate.u32Den, pstUserPort->stDstFrmrate.u32Num, pstUserPort->stDstFrmrate.u32Den, pstUserPort->stRtFRC[1].stFR.u32Num / 1000, pstUserPort->stRtFRC[1].stFR.u32Den, u32Fps, u32Fraction);
        DBG_OUT("%12d%10d\n", pstUserPort->stFrcAttr.eStrategy, pstUserPort->stFrcAttr.eType);
    }
}

MI_S32 MI_SYS_Proc_DevDumpInputportCommonInfo(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData)
{
    MI_SYS_ModDev_t *    pstModDev = pUsrData;
    MI_SYS_InputPort_t * pstPort;
    MI_SYS_OutputPort_t *pstPeer;
    MI_ModuleId_e        ePeerModule;
    char                 szModule[32] = "";
    MI_U32               u32ChnId;
    MI_U32               u32PassId;
    MI_U32               u32PortId;

    MI_COMMON_ModuleIdToPrefixName(pstModDev->eModuleId, szModule);
    MI_SYS_Proc_DevDumpTitle(handle, "Input port common info for %s  only dump enabled port", szModule);
    DBG_OUT("%7s%8s%8s%16s%16s%13s%25s%20s\n", "ChnId", "PassId", "PortId", "user_buf_quota", "UsrInjectQ_cnt", "BindInQ_cnt", "TotalPendingBuf_size", "usrLockedInjectCnt");
    FOR_EACH_PORT(pstModDev, u32ChnId, u32PassId, u32PortId, u8InputPortNum)
    {
        pstPort = &pstModDev->astDevChn[u32ChnId].astChnPass[u32PassId].pstInputPorts[u32PortId];
        if (pstPort->bPortEnable)
        {
            DBG_OUT("%7d%8d%8d%16d%16d%13d%25lld%20d\n", u32ChnId, u32PassId, u32PortId, 4, CamOsAtomicRead(&pstPort->usrInputPortBufQueueInjectBufCnt), CamOsAtomicRead(&pstPort->usrInputPortBufQueuePipeInBufCnt), _MI_SYS_Proc_DevCalcInputportPendingBuflistSize(pstPort), CamOsAtomicRead(&pstPort->usrLockedInjectBufCnt));
        }
    }

    DBG_OUT("%7s%8s%8s%20s%20s%25s\n", "ChnId", "PassId", "PortId", "curWorkingQ_cnt", "workingTask_cnt", "lazzyRewindTask_cnt");
    FOR_EACH_PORT(pstModDev, u32ChnId, u32PassId, u32PortId, u8InputPortNum)
    {
        pstPort = &pstModDev->astDevChn[u32ChnId].astChnPass[u32PassId].pstInputPorts[u32PortId];
        if (pstPort->bPortEnable)
        {
            DBG_OUT("%7d%8d%8d%20d%20d%25d\n", u32ChnId, u32PassId, u32PortId, g_pstSysModRefDbgParam->MI_SYS_Debug_GetCurWorkingFifoInputQueueCnt(pstPort), g_pstSysModRefDbgParam->MI_SYS_Debug_GetWorkingInputTaskCnt(pstPort), g_pstSysModRefDbgParam->MI_SYS_Debug_GetLazzyRewindInputTaskCnt(pstPort));
        }
    }

    DBG_OUT("\n%7s%8s%8s%8s%16s%18s%12s%12s%13s%10s%8s\n", "ChnId", "PassId", "PortId", "Enable", "bind_module_id", "bind_module_name", "bind_DevId", "bind_ChnId", "bind_PortId", "bind_Type", "enable");
    FOR_EACH_PORT(pstModDev, u32ChnId, u32PassId, u32PortId, u8InputPortNum)
    {
        pstPort = &pstModDev->astDevChn[u32ChnId].astChnPass[u32PassId].pstInputPorts[u32PortId];
        pstPeer = pstPort->pstBindPeerOutputPort;
        if (pstPeer)
        {
            ePeerModule = pstPeer->pstDevPass->pstModDev->eModuleId;
            MI_COMMON_ModuleIdToPrefixName(ePeerModule, szModule);
            DBG_OUT("%7d%8d%8d%8d%16d%18s%12d%12d%13d%10d%8d\n", u32ChnId, u32PassId, u32PortId, pstPort->bPortEnable, ePeerModule, szModule, pstPeer->pstDevPass->pstModDev->u8DevId, pstPeer->pstChnPass->pstDevChn->u16ChannelId, pstPeer->u8PortId, pstPort->eBindType, pstPeer->bPortEnable);
        }
    }

    _MI_SYS_Cmd_DumpInputportFrcInfo(handle, pstModDev);
    return MI_SUCCESS;
}

MI_S32 MI_SYS_Proc_DevDumpOutputportCommonInfo(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData)
{
    MI_SYS_ModDev_t *    pstModDev = pUsrData;
    MI_SYS_OutputPort_t *pstPort;
    MI_SYS_InputPort_t * pstPeer;
    MI_ModuleId_e        ePeerModule;
    char                 szModule[32] = "";
    MI_U32               u32ChnId;
    MI_U32               u32PassId;
    MI_U32               u32PortId;

    MI_COMMON_ModuleIdToPrefixName(pstModDev->eModuleId, szModule);
    MI_SYS_Proc_DevDumpTitle(handle, "Output port common info for %s  only for enabled port", szModule);
    DBG_OUT("%7s%8s%8s%9s%13s%14s%20s%20s%20s\n", "ChnId", "PassId", "PortId", "usrDepth", "BufCntQuota", "usrLockedCnt", "totalOutPortInUsed", "DrvBkRefFifoQ_cnt", "DrvBkRefFifoQ_size");
    FOR_EACH_PORT(pstModDev, u32ChnId, u32PassId, u32PortId, u8OutputPortNum)
    {
        pstPort = &pstModDev->astDevChn[u32ChnId].astChnPass[u32PassId].pstOutputPorts[u32PortId];
        if (pstPort->bPortEnable)
        {
            DBG_OUT("%7d%8d%8d%9d%13d%14d%20d%20d%20lld\n", u32ChnId, u32PassId, u32PortId, pstPort->u8UsrFifoCount, pstPort->u8OutputPortBufCntQuota, CamOsAtomicRead(&pstPort->usrLockedBufCnt), CamOsAtomicRead(&pstPort->totalOutputPortInUsedBuf), pstPort->stDrvBkRefFifoQueue.queue_buf_count, _MI_SYS_Proc_DevCalcBufSizeInQueue(&pstPort->stDrvBkRefFifoQueue));
        }
    }

    DBG_OUT("%7s%8s%8s%17s%17s%20s%24s\n", "ChnId", "PassId", "PortId", "UsrGetFifoQ_cnt", "UsrGetFifoQ_size", "UsrGetFifoQ_seqnum", "UsrGetFifoQ_discardnum");
    FOR_EACH_PORT(pstModDev, u32ChnId, u32PassId, u32PortId, u8OutputPortNum)
    {
        pstPort = &pstModDev->astDevChn[u32ChnId].astChnPass[u32PassId].pstOutputPorts[u32PortId];
        if (pstPort->bPortEnable)
        {
            DBG_OUT("%7d%8d%8d%17d%17lld%20u%24u\n", u32ChnId, u32PassId, u32PortId, pstPort->stUsrGetFifoBufQueue.queue_buf_count, _MI_SYS_Proc_DevCalcBufSizeInQueue(&pstPort->stUsrGetFifoBufQueue), pstPort->u32UsrGetFifoBufQueueAddCnt, pstPort->u32UsrGetFifoBufQueueDiscardCnt);
        }
    }

    DBG_OUT("%7s%8s%8s%17s%17s%13s%13s\n", "ChnId", "PassId", "PortId", "workingTask_cnt", "finishedTask_cnt", "PipeBuf_cnt", "MaxEnqTasks");
    FOR_EACH_PORT(pstModDev, u32ChnId, u32PassId, u32PortId, u8OutputPortNum)
    {
        pstPort = &pstModDev->astDevChn[u32ChnId].astChnPass[u32PassId].pstOutputPorts[u32PortId];
        if (pstPort->bPortEnable)
        {
            DBG_OUT("%7d%8d%8d%17d%17d%13d%13d\n", u32ChnId, u32PassId, u32PortId, g_pstSysModRefDbgParam->MI_SYS_Debug_GetWorkingOutputTaskCnt(pstPort), g_pstSysModRefDbgParam->MI_SYS_Debug_GetFinishedOutputTaskCnt(pstPort), CamOsAtomicRead(&pstPort->usrOutputPortBufQueuePipeBufCnt), pstPort->pstChnPass->u8MaxEnqueueTasks);
        }
    }

    _MI_SYS_Cmd_DumpOutputportFrcInfo(handle, pstModDev);

    MI_SYS_Proc_DevDumpTitle(handle, "BindPeerInputPortList");
    DBG_OUT("%7s%8s%8s%8s%16s%18s%12s%12s%13s%10s%8s\n", "ChnId", "PassId", "PortId", "Enable", "bind_module_id", "bind_module_name", "bind_DevId", "bind_ChnId", "bind_PortId", "bind_Type", "enable");
    FOR_EACH_PORT(pstModDev, u32ChnId, u32PassId, u32PortId, u8OutputPortNum)
    {
        pstPort = &pstModDev->astDevChn[u32ChnId].astChnPass[u32PassId].pstOutputPorts[u32PortId];
        CamOsTsemDown(&pstPort->stBindedInputListSemlock);
        CAM_OS_LIST_FOR_EACH_ENTRY(pstPeer, &pstPort->stBindPeerInputPortList, stBindRelationShipList)
        {
            ePeerModule = pstPeer->pstDevPass->pstModDev->eModuleId;
            MI_COMMON_ModuleIdToPrefixName(ePeerModule, szModule);
            DBG_OUT("%7d%8d%8d%8d%16d%18s%12d%12d%13d%10d%8d\n", u32ChnId, u32PassId, u32PortId, pstPort->bPortEnable, ePeerModule, szModule, pstPeer->pstDevPass->pstModDev->u8DevId, pstPeer->pstChnPass->pstDevChn->u16ChannelId, pstPeer->u8PortId, pstPeer->eBindType, pstPeer->bPortEnable);
        }
        CamOsTsemUp(&pstPort->stBindedInputListSemlock);
    }
    return MI_SUCCESS;
}

MI_S32 MI_SYS_Cmd_DumpAllModuleInfo(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData)
{
    MI_SYS_ModDev_t *pstModDev;
    MI_SYS_DevChn_t *pstChn;
    char             szModule[32];
    MI_BOOL          bTitle;
    MI_U32           i;

    CamOsRwsemDownRead(&g_pstSysModRefDbgParam->g_miSysGlobalDevListRwSemlock);
    CAM_OS_LIST_FOR_EACH_ENTRY(pstModDev, &g_pstSysModRefDbgParam->g_miSysGlobalDevList, listModDev)
    {
        for (i = 0, bTitle = TRUE; i < pstModDev->u16DevChnNum; i++)
        {
            pstChn = &pstModDev->astDevChn[i];
            if (!pstChn->bChnEnable)
            {
                continue;
            }
            if (bTitle)
            {
                bTitle = FALSE;
                CamOsMemset(szModule, 0, sizeof(szModule));
                MI_COMMON_ModuleIdToPrefixName(pstModDev->eModuleId, szModule);
                MI_SYS_Proc_DevDumpTitle(handle, "module: %s   devId:%d", szModule, pstModDev->u8DevId);
                DBG_OUT("chn pre  suc     busy     drop  Enq  run     done    retry    drop(sm,hr)      bar ckin run     done    retry    drop(sm,hr) cko  run     done    retry  drop(sm,hr)\n");
            }
            DBG_OUT("%2d%10x%9x%9x%10x%9x%9x    (%4x,%4x)%9x%9x%9x%9x    (%4x,%4x)%9x%9x%9x  (%4x,%4x)\n", pstChn->u16ChannelId, pstChn->au32PreTaskCnt[0], pstChn->au32PreTaskCnt[1], pstChn->au32PreTaskCnt[2], pstChn->au32EnqTaskCnt[0], pstChn->au32EnqTaskCnt[1], pstChn->au32EnqTaskCnt[2], pstChn->au32EnqTaskCnt[3], pstChn->au32EnqTaskCnt[5], pstChn->u32BarrierTaskCnt,
                    pstChn->au32CheckInputTaskCnt[0], pstChn->au32CheckInputTaskCnt[1], pstChn->au32CheckInputTaskCnt[2], pstChn->au32CheckInputTaskCnt[3], pstChn->au32CheckInputTaskCnt[5], pstChn->au32CheckOutputTaskCnt[0], pstChn->au32CheckOutputTaskCnt[1], pstChn->au32CheckOutputTaskCnt[2], pstChn->au32CheckOutputTaskCnt[3], pstChn->au32CheckOutputTaskCnt[5]);
        }
    }
    CamOsRwsemUpRead(&g_pstSysModRefDbgParam->g_miSysGlobalDevListRwSemlock);
    return MI_SUCCESS;
}
