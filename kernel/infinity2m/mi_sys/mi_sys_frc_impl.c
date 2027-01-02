#include <linux/kernel.h>
#include <linux/jiffies.h>
#include <linux/math64.h>
#include <linux/string.h>

#include "mi_sys_internal.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "mi_sys_buf_mgr.h"
#include "mi_sys_inferenceGraph.h"
#include "mi_sys_cmdq.h"
#include "mi_sys_frc_impl.h"
#include "mi_sys_impl.h"
#include "mi_sys_debug.h"

static struct
{
    MI_BOOL bEnable;
    MI_U32 u32ModId, u32DevId, u32ChnId, u32PassId, u32PortId, u32BufType; /* -1: all */
} mi_sys_debug_frc;

static mi_sys_FrameRate_t _MI_SYS_IMPL_UnpackFrameRate(MI_U32 u32Frmrate)
{
    mi_sys_FrameRate_t stRate = { .u32Num = u32Frmrate & 0xffff, .u32Den = u32Frmrate >> 16 };

    if (!stRate.u32Den)
        stRate.u32Den = 1;
    return stRate;
}

static MI_BOOL _MI_SYS_IMPL_IsInputPortOpen(MI_SYS_InputPort_t *pstInputPort)
{
    MI_SYS_BUG_ON(52, !pstInputPort || pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
    MI_SYS_BUG_ON(53, !pstInputPort->pstChnPass || !pstInputPort->pstChnPass->pstDevChn);
    return pstInputPort->pstChnPass->pstDevChn->bChnEnable && pstInputPort->bPortEnable;
}

static MI_BOOL _MI_SYS_IMPL_SameRate(const mi_sys_FrameRate_t *pstA, const mi_sys_FrameRate_t *pstB)
{
    return pstA->u32Num == pstB->u32Num && pstA->u32Den == pstB->u32Den;
}

static void _MI_SYS_IMPL_ResetCalc(MI_FrameRateClac_t *pstRtFRC)
{
    int i;

    memset(pstRtFRC, 0, E_MI_SYS_FRC_MAX * sizeof(*pstRtFRC));
    for (i = 0; i < E_MI_SYS_FRC_MAX; i++)
        pstRtFRC[i].stFR.u32Den = 1;
}

void MI_SYS_IMPL_ResetInputPortFRC(MI_SYS_InputPort_t *pstInputPort)
{
    _MI_SYS_IMPL_ResetCalc(pstInputPort->stRtFRC);
    pstInputPort->u32GetTotalCnt = 0;
    pstInputPort->u32GetOkCnt = 0;
    pstInputPort->u32FinishCnt = 0;
    pstInputPort->u32RewindCnt = 0;
    pstInputPort->u32DropCnt = 0;
    pstInputPort->u32BufRcParamDispatch = 0;
    pstInputPort->u64LastGivenNs = 0;
    pstInputPort->u32SurplusMs = 0;
    if (pstInputPort->u32BufRcParamAlloc != MI_SYS_FRC_BY_CLOCK)
        pstInputPort->u32BufRcParamAlloc = 0;
}

void MI_SYS_IMPL_ResetOutputPortFRC(MI_SYS_OutputPort_t *pstOutputPort)
{
    _MI_SYS_IMPL_ResetCalc(pstOutputPort->stRtFRC);
    pstOutputPort->u32GetTotalCnt = 0;
    pstOutputPort->u32GetOkCnt = 0;
    pstOutputPort->u32FinishCnt = 0;
    pstOutputPort->u32RewindCnt = 0;
}

/* A rate is numerator | denominator << 16. Source -1: the clock keeps the destination rate, whatever the source makes. */
void MI_SYS_IMPL_SetFrameRate(MI_SYS_InputPort_t *pstInputPort, MI_U32 u32SrcFrmrate, MI_U32 u32DstFrmrate)
{
    mi_sys_FrameRate_t stSrc = _MI_SYS_IMPL_UnpackFrameRate(u32SrcFrmrate);
    mi_sys_FrameRate_t stDst = _MI_SYS_IMPL_UnpackFrameRate(u32DstFrmrate);
    MI_SYS_DevPass_t *pstDevPass = pstInputPort->pstDevPass;

    if (!_MI_SYS_IMPL_SameRate(&pstInputPort->stSrcFrmrate, &stSrc) || !_MI_SYS_IMPL_SameRate(&pstInputPort->stDstFrmrate, &stDst))
    {
        pstInputPort->stSrcFrmrate = stSrc;
        pstInputPort->stDstFrmrate = stDst;
        pstInputPort->u32BufRcParamDispatch = 0;
        pstInputPort->u64LastGivenNs = 0;
        pstInputPort->u32SurplusMs = 0;
        pstInputPort->u32BufRcParamAlloc = u32SrcFrmrate == (MI_U32)-1 && u32DstFrmrate != (MI_U32)-1 ? MI_SYS_FRC_BY_CLOCK : 0;
    }

    if (pstDevPass->pfnOnCusFrcChanged)
    {
        mi_sys_BindChnPort_t stChnPort = {
            .eModId = pstDevPass->pstModDev->eModuleId,
            .u32DevId = pstDevPass->pstModDev->u32DevId,
            .u32ChnId = pstInputPort->pstChnPass->pstDevChn->u32ChannelId,
            .u32PassId = pstInputPort->pstChnPass->s32PassId,
            .u32PortId = pstInputPort->u32PortId,
        };

        pstDevPass->pfnOnCusFrcChanged(pstDevPass->pstModDev, &stChnPort, &stSrc, &stDst);
    }
}

/* the first picture of a port always passes, unless the port wants none */
static MI_BOOL _MI_SYS_IMPL_FirstPicture(MI_SYS_InputPort_t *pstInputPort)
{
    return !pstInputPort->u32GetTotalCnt && pstInputPort->stDstFrmrate.u32Num;
}

static MI_BOOL _MI_SYS_IMPL_TakeByRatio(MI_SYS_InputPort_t *pstInputPort, MI_U32 *pu32Param)
{
    MI_U32 u32Need = pstInputPort->stSrcFrmrate.u32Num * pstInputPort->stDstFrmrate.u32Den;

    if (*pu32Param < u32Need)
        return FALSE;
    *pu32Param -= u32Need;
    return TRUE;
}

static void _MI_SYS_IMPL_StepRatio(MI_SYS_InputPort_t *pstInputPort, MI_U32 *pu32Param)
{
    if (_MI_SYS_IMPL_IsInputPortOpen(pstInputPort) && pstInputPort->u32BufRcParamAlloc != MI_SYS_FRC_BY_CLOCK
        && !_MI_SYS_IMPL_SameRate(&pstInputPort->stSrcFrmrate, &pstInputPort->stDstFrmrate))
        *pu32Param += pstInputPort->stDstFrmrate.u32Num * pstInputPort->stSrcFrmrate.u32Den;
}

MI_BOOL MI_SYS_IMPL_RcAcceptBufDispatch(MI_SYS_InputPort_t *pstInputPort)
{
    MI_BOOL bAccept;

    if (!_MI_SYS_IMPL_IsInputPortOpen(pstInputPort))
        return FALSE;

    bAccept = pstInputPort->u32BufRcParamAlloc == MI_SYS_FRC_BY_CLOCK
              || _MI_SYS_IMPL_SameRate(&pstInputPort->stSrcFrmrate, &pstInputPort->stDstFrmrate)
              || _MI_SYS_IMPL_TakeByRatio(pstInputPort, &pstInputPort->u32BufRcParamDispatch)
              || _MI_SYS_IMPL_FirstPicture(pstInputPort);
    pstInputPort->u32GetTotalCnt++;
    if (bAccept)
        pstInputPort->u32GetOkCnt++;
    return bAccept;
}

void MI_SYS_IMPL_StepRcBufDispatch(MI_SYS_InputPort_t *pstInputPort)
{
    _MI_SYS_IMPL_StepRatio(pstInputPort, &pstInputPort->u32BufRcParamDispatch);
}

static MI_BOOL _MI_SYS_IMPL_TakeByClock(MI_SYS_InputPort_t *pstInputPort, MI_BOOL bForce)
{
    const mi_sys_FrameRate_t *pstDst = &pstInputPort->stDstFrmrate;
    MI_U64 u64Now = mi_sys_get_boot_time_in_ns();

    if (!pstDst->u32Num)
        return FALSE;
    if (pstInputPort->u64LastGivenNs)
    {
        MI_U32 u32Period = max(pstDst->u32Den * 1000 / pstDst->u32Num, 1U);
        MI_U32 u32Passed = div_u64(u64Now - pstInputPort->u64LastGivenNs, 1000000) + pstInputPort->u32SurplusMs;

        if (u32Passed < u32Period && !bForce)
            return FALSE;
        pstInputPort->u32SurplusMs = u32Passed < u32Period ? 0 : (u32Passed - u32Period) % u32Period;
    }
    pstInputPort->u64LastGivenNs = u64Now;
    return TRUE;
}

/* bForce makes a picture come early for a port that goes by the clock; a ratio keeps its rhythm */
MI_BOOL MI_SYS_IMPL_RcAcceptBufAlloc(MI_SYS_InputPort_t *pstInputPort, MI_BOOL bForce)
{
    if (!_MI_SYS_IMPL_IsInputPortOpen(pstInputPort))
        return FALSE;
    if (_MI_SYS_IMPL_SameRate(&pstInputPort->stSrcFrmrate, &pstInputPort->stDstFrmrate))
        return TRUE;
    if (pstInputPort->u32BufRcParamAlloc != MI_SYS_FRC_BY_CLOCK)
        return _MI_SYS_IMPL_TakeByRatio(pstInputPort, &pstInputPort->u32BufRcParamAlloc) || _MI_SYS_IMPL_FirstPicture(pstInputPort);
    if (pstInputPort->pstDevPass->pfnOnCusFrcChanged)
        return TRUE; /* the driver keeps the rate itself */
    return _MI_SYS_IMPL_TakeByClock(pstInputPort, bForce);
}

void MI_SYS_IMPL_StepRcBufAlloc(MI_SYS_InputPort_t *pstInputPort)
{
    _MI_SYS_IMPL_StepRatio(pstInputPort, &pstInputPort->u32BufRcParamAlloc);
}

static void _MI_SYS_IMPL_CalcFrameRate(MI_FrameRateClac_t *pstRtFRC)
{
    MI_U64 u64Now;
    MI_U32 u32Ms;

    if (!pstRtFRC->u64TimeStamp)
    {
        pstRtFRC->u32LastJiffies = jiffies;
        pstRtFRC->u64TimeStamp = mi_sys_get_boot_time_in_ns();
    }
    else if ((MI_U32)jiffies - pstRtFRC->u32LastJiffies > HZ)
    {
        u64Now = mi_sys_get_boot_time_in_ns();
        u32Ms = div_u64(u64Now - pstRtFRC->u64TimeStamp, 1000000);
        if (u32Ms)
        {
            pstRtFRC->stFR.u32Num = pstRtFRC->u32CurFrmCnt * 1000;
            pstRtFRC->stFR.u32Den = u32Ms;
        }
        pstRtFRC->u32CurFrmCnt = 0;
        pstRtFRC->u64TimeStamp = u64Now;
        pstRtFRC->u32LastJiffies = jiffies;
    }
    pstRtFRC->u32CurFrmCnt++;
}

void MI_SYS_IMPL_CalcInputPortFrameRate(MI_SYS_InputPort_t *pstInputPort, E_MI_SYS_FRC_TYPE_e eType)
{
    _MI_SYS_IMPL_CalcFrameRate(&pstInputPort->stRtFRC[eType]);
}

void MI_SYS_IMPL_CalcOutputPortFrameRate(MI_SYS_OutputPort_t *pstOutputPort, E_MI_SYS_FRC_TYPE_e eType)
{
    _MI_SYS_IMPL_CalcFrameRate(&pstOutputPort->stRtFRC[eType]);
    if (eType == E_MI_SYS_FRC_OBTAIN)
        pstOutputPort->u32GetOkCnt++;
}

/* debug_frc on <module> [device] [channel] [pass] [port] [in|out], debug_frc off */
MI_S32 MI_SYS_IMPL_FrameRate_EnableDebugFRC(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_U32 au32Id[5] = { -1, -1, -1, -1, -1 };
    MI_U32 u32BufType = -1;
    int i;

    if (argc == 2 && !strcmp((char *)argv[1], "off"))
    {
        mi_sys_debug_frc.bEnable = FALSE;
        handle.OnPrintOut(handle, "debug_frc off\n");
        return MI_SUCCESS;
    }
    if (argc < 3 || argc > 8 || strcmp((char *)argv[1], "on"))
        goto WRONG;
    for (i = 2; i < argc && i < 7; i++)
    {
        if (kstrtouint((char *)argv[i], 0, &au32Id[i - 2]))
            goto WRONG;
    }
    if (argc == 8)
    {
        if (!strcmp((char *)argv[7], "in"))
            u32BufType = 0;
        else if (!strcmp((char *)argv[7], "out"))
            u32BufType = 1;
        else
            goto WRONG;
    }

    mi_sys_debug_frc.bEnable = FALSE;
    mi_sys_debug_frc.u32ModId = au32Id[0];
    mi_sys_debug_frc.u32DevId = au32Id[1];
    mi_sys_debug_frc.u32ChnId = au32Id[2];
    mi_sys_debug_frc.u32PassId = au32Id[3];
    mi_sys_debug_frc.u32PortId = au32Id[4];
    mi_sys_debug_frc.u32BufType = u32BufType;
    mi_sys_debug_frc.bEnable = TRUE;
    handle.OnPrintOut(handle, "debug_frc on, module %d device %d channel %d pass %d port %d type %d\n", au32Id[0], au32Id[1], au32Id[2],
                      au32Id[3], au32Id[4], u32BufType);
    return MI_SUCCESS;

WRONG:
    handle.OnPrintOut(handle, "debug_frc on <module id> [device] [channel] [pass] [port] [in|out]\ndebug_frc off\n");
    return MI_ERR_SYS_ILLEGAL_PARAM;
}

static MI_BOOL _MI_SYS_IMPL_NeedDebugFRC(MI_SYS_ChnPass_t *pstChnPass, MI_U32 u32PortId, MI_U32 u32BufType)
{
#define MI_SYS_FRC_MATCH(want, is) ((want) == (MI_U32)-1 || (want) == (is))
    return mi_sys_debug_frc.bEnable
           && MI_SYS_FRC_MATCH(mi_sys_debug_frc.u32ModId, pstChnPass->pstDevPass->pstModDev->eModuleId)
           && MI_SYS_FRC_MATCH(mi_sys_debug_frc.u32DevId, pstChnPass->pstDevPass->pstModDev->u32DevId)
           && MI_SYS_FRC_MATCH(mi_sys_debug_frc.u32ChnId, pstChnPass->pstDevChn->u32ChannelId)
           && MI_SYS_FRC_MATCH(mi_sys_debug_frc.u32PassId, pstChnPass->s32PassId)
           && MI_SYS_FRC_MATCH(mi_sys_debug_frc.u32PortId, u32PortId)
           && MI_SYS_FRC_MATCH(mi_sys_debug_frc.u32BufType, u32BufType);
}

void MI_SYS_IMPL_DebugOutputPortFull(MI_SYS_OutputPort_t *pstOutputPort)
{
    MI_SYS_ModDev_t *pstModDev = pstOutputPort->pstDevPass->pstModDev;

    if (!_MI_SYS_IMPL_NeedDebugFRC(pstOutputPort->pstChnPass, pstOutputPort->u32PortId, 1))
        return;
    DBG_WRN(600, "output port mod %d dev %d chn %d pass %d port %d is full: used %d of %d, in the driver %d, for the user %d of %d, held by the user %d\n",
            pstModDev->eModuleId, pstModDev->u32DevId, pstOutputPort->pstChnPass->pstDevChn->u32ChannelId, pstOutputPort->pstChnPass->s32PassId,
            pstOutputPort->u32PortId, CamOsAtomicRead(&pstOutputPort->totalOutputPortInUsedBuf), pstOutputPort->u32OutputPortBufCntQuota,
            CamOsAtomicRead(&pstOutputPort->pipeBufCnt), pstOutputPort->stUsrGetFifoBufQueue.queue_buf_count, pstOutputPort->u32UsrFifoCount,
            CamOsAtomicRead(&pstOutputPort->usrLockedBufCnt));
}

static void _MI_SYS_IMPL_PrintRate(MI_SYS_DEBUG_HANDLE_t handle, const mi_sys_FrameRate_t *pstRate)
{
    handle.OnPrintOut(handle, "%10d/%4d%4d.%02d", pstRate->u32Num / 1000, pstRate->u32Den, pstRate->u32Num / pstRate->u32Den,
                      pstRate->u32Num % pstRate->u32Den * 100 / pstRate->u32Den);
}

static void _MI_SYS_IMPL_PrintDebugHead(MI_SYS_DEBUG_HANDLE_t handle, MI_BOOL bInput)
{
    handle.OnPrintOut(handle, "\n%7s%8s%8s%15s%7s%15s%7s%15s%15s%9s\n", "ChnId", "PassId", "PortId", bInput ? "Offered/Ms" : "Asked/Ms", "FPS", "Got/Ms", "FPS",
                      bInput ? "RcAlloc" : "", bInput ? "RcDispatch" : "", bInput ? "DropCnt" : "");
}

MI_S32 MI_SYS_IMPL_DumpInputportFrcInfo(MI_SYS_DEBUG_HANDLE_t handle, void *pUsrData)
{
    MI_SYS_ModDev_t *pstModDev = (MI_SYS_ModDev_t *)pUsrData;
    MI_U32 u32ChnId, u32PassId, u32PortId;
    int bDebug;

    handle.OnPrintOut(handle, "\n%7s%8s%8s%12s%12s%15s%7s%12s%12s\n", "ChnId", "PassId", "PortId", "SrcFrmrate", "DstFrmrate", "GetFrame/Ms", "FPS", "FinishCnt", "RewindCnt");

    for (bDebug = 0; bDebug <= mi_sys_debug_frc.bEnable; bDebug++)
    {
        if (bDebug)
            _MI_SYS_IMPL_PrintDebugHead(handle, TRUE);
        for (u32ChnId = 0; u32ChnId < pstModDev->u32DevChnNum; u32ChnId++)
        {
            for (u32PassId = 0; u32PassId < pstModDev->u32DevPassNum; u32PassId++)
            {
                for (u32PortId = 0; u32PortId < pstModDev->astDevPass[u32PassId].u32InputPortNum; u32PortId++)
                {
                    MI_SYS_InputPort_t *pstInputPort = &pstModDev->astDevChn[u32ChnId].astChnPass[u32PassId].pstInputPorts[u32PortId];

                    if (!pstInputPort->bPortEnable || (bDebug && !_MI_SYS_IMPL_NeedDebugFRC(pstInputPort->pstChnPass, u32PortId, 0)))
                        continue;
                    handle.OnPrintOut(handle, "%7d%8d%8d", u32ChnId, u32PassId, u32PortId);
                    if (bDebug)
                    {
                        _MI_SYS_IMPL_PrintRate(handle, &pstInputPort->stRtFRC[E_MI_SYS_FRC_APPLY].stFR);
                        _MI_SYS_IMPL_PrintRate(handle, &pstInputPort->stRtFRC[E_MI_SYS_FRC_OBTAIN].stFR);
                        handle.OnPrintOut(handle, "%15d%15d%9d\n", pstInputPort->u32BufRcParamAlloc, pstInputPort->u32BufRcParamDispatch, pstInputPort->u32DropCnt);
                        continue;
                    }
                    handle.OnPrintOut(handle, "%9d/%2d%9d/%2d", pstInputPort->stSrcFrmrate.u32Num, pstInputPort->stSrcFrmrate.u32Den,
                                      pstInputPort->stDstFrmrate.u32Num, pstInputPort->stDstFrmrate.u32Den);
                    _MI_SYS_IMPL_PrintRate(handle, &pstInputPort->stRtFRC[E_MI_SYS_FRC_OBTAIN].stFR);
                    handle.OnPrintOut(handle, "%12d%12d\n", pstInputPort->u32FinishCnt, pstInputPort->u32RewindCnt);
                }
            }
        }
    }
    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_DumpOutputportFrcInfo(MI_SYS_DEBUG_HANDLE_t handle, void *pUsrData)
{
    MI_SYS_ModDev_t *pstModDev = (MI_SYS_ModDev_t *)pUsrData;
    MI_U32 u32ChnId, u32PassId, u32PortId;
    int bDebug;

    handle.OnPrintOut(handle, "%7s%8s%8s%15s%7s%12s%12s%15s%12s\n", "ChnId", "PassId", "PortId", "GetFrame/Ms", "FPS", "FinishCnt", "RewindCnt", "GetTotalCnt", "GetOkCnt");

    for (bDebug = 0; bDebug <= mi_sys_debug_frc.bEnable; bDebug++)
    {
        if (bDebug)
            _MI_SYS_IMPL_PrintDebugHead(handle, FALSE);
        for (u32ChnId = 0; u32ChnId < pstModDev->u32DevChnNum; u32ChnId++)
        {
            for (u32PassId = 0; u32PassId < pstModDev->u32DevPassNum; u32PassId++)
            {
                for (u32PortId = 0; u32PortId < pstModDev->astDevPass[u32PassId].u32OutputPortNum; u32PortId++)
                {
                    MI_SYS_OutputPort_t *pstOutputPort = &pstModDev->astDevChn[u32ChnId].astChnPass[u32PassId].pstOutputPorts[u32PortId];

                    if (!pstOutputPort->bPortEnable || (bDebug && !_MI_SYS_IMPL_NeedDebugFRC(pstOutputPort->pstChnPass, u32PortId, 1)))
                        continue;
                    handle.OnPrintOut(handle, "%7d%8d%8d", u32ChnId, u32PassId, u32PortId);
                    if (bDebug)
                        _MI_SYS_IMPL_PrintRate(handle, &pstOutputPort->stRtFRC[E_MI_SYS_FRC_APPLY].stFR);
                    _MI_SYS_IMPL_PrintRate(handle, &pstOutputPort->stRtFRC[E_MI_SYS_FRC_OBTAIN].stFR);
                    if (bDebug)
                        handle.OnPrintOut(handle, "\n");
                    else
                        handle.OnPrintOut(handle, "%12d%12d%15d%12d\n", pstOutputPort->u32FinishCnt, pstOutputPort->u32RewindCnt, pstOutputPort->u32GetTotalCnt, pstOutputPort->u32GetOkCnt);
                }
            }
        }
    }
    return MI_SUCCESS;
}
