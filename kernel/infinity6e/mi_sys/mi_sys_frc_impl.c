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
#include "mi_sys_proc_fs_internal.h"
#include "mi_sys_inferenceGraph.h"
#include "mi_sys_cmdq.h"
#include "mi_sys_frc_impl.h"
#include "mi_sys_impl.h"
#include "mi_sys_debug.h"

#define MI_SYS_FRMRATE_INVALID(stFrmrate) ((stFrmrate).u32Den == 0xFFFFFFFF && (stFrmrate).u32Num == 0xFFFFFFFF)

MI_SYS_DebugFrc_t gstDebugFrc;

static inline MI_BOOL _MI_SYS_IMPL_IsInputPortEnabled(MI_SYS_InputPort_t *pstInputPort)
{
    if (pstInputPort->bVirtualUserPort)
        return pstInputPort->bPortEnable && pstInputPort->pstBindPeerOutputPort->pstChnPass->pstDevChn->bChnEnable
               && pstInputPort->pstBindPeerOutputPort->bPortEnable;

    MI_SYS_BUG_ON(54, !pstInputPort || !pstInputPort->pstChnPass || !pstInputPort->pstChnPass->pstDevChn);
    DBG_INFO(55, "pstInputPort:%p, pstChnPass%p, pstDevChn%p bChnEnable[%u] bPortEnable[%u]\n", pstInputPort,
             pstInputPort->pstChnPass, pstInputPort->pstChnPass->pstDevChn,
             pstInputPort->pstChnPass->pstDevChn->bChnEnable, pstInputPort->bPortEnable);
    return pstInputPort->pstChnPass->pstDevChn->bChnEnable && pstInputPort->bPortEnable;
}

MI_S32 MI_SYS_IMPL_ResetInputPortFRC(MI_SYS_InputPort_t *pstInputPort)
{
    E_MI_SYS_FRC_TYPE_e index;
    MI_S32 s32SrcTmp;
    MI_S32 s32DstTmp;

    MI_SYS_BUG_ON(67, !pstInputPort);
    MI_SYS_BUG_ON(68, pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);

    for (index = E_MI_SYS_FRC_APPLY; index < E_MI_SYS_FRC_MAX; index++)
    {
        memset(&pstInputPort->stRtFRC[index], 0, sizeof(MI_FrameRateClac_t));
        pstInputPort->stRtFRC[index].stFR.u32Den = 1;
    }

    pstInputPort->u32GetTotalCnt = 0;
    pstInputPort->u32GetOkCnt = 0;
    pstInputPort->u32FinishCnt = 0;
    pstInputPort->u32RewindCnt = 0;
    pstInputPort->u32BufRcParamDispatch = 0;

    s32SrcTmp = (pstInputPort->stSrcFrmrate.u32Den << 16) | pstInputPort->stSrcFrmrate.u32Num;
    s32DstTmp = (pstInputPort->stDstFrmrate.u32Den << 16) | pstInputPort->stDstFrmrate.u32Num;

    if (s32SrcTmp == -1 && s32DstTmp != -1)
        pstInputPort->u32BufRcParamAlloc = 0xFFFFFFFF;
    else
        pstInputPort->u32BufRcParamAlloc = 0;

    if (pstInputPort->stSrcFrmrate.u32Den == 0)
    {
        pstInputPort->stSrcFrmrate.u32Num = 0;
        pstInputPort->stSrcFrmrate.u32Den = 1;
    }

    if (pstInputPort->stDstFrmrate.u32Den == 0)
    {
        pstInputPort->stDstFrmrate.u32Num = 0;
        pstInputPort->stDstFrmrate.u32Den = 1;
    }

    pstInputPort->stPrevBindPortFR.u32Num = 0xFFFFFFFF;
    pstInputPort->stPrevBindPortFR.u32Den = 0xFFFFFFFF;

    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_ResetOutputPortFRC(MI_SYS_OutputPort_t *pstOutputPort)
{
    E_MI_SYS_FRC_TYPE_e index;

    MI_SYS_BUG_ON(113, !pstOutputPort);
    MI_SYS_BUG_ON(114, pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);

    for (index = E_MI_SYS_FRC_APPLY; index < E_MI_SYS_FRC_MAX; index++)
    {
        memset(&pstOutputPort->stRtFRC[index], 0, sizeof(MI_FrameRateClac_t));
        pstOutputPort->stRtFRC[index].stFR.u32Den = 1;
    }

    pstOutputPort->u32GetTotalCnt = 0;
    pstOutputPort->u32GetOkCnt = 0;
    pstOutputPort->u32FinishCnt = 0;
    pstOutputPort->u32RewindCnt = 0;

    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_InitInputPortFRC(MI_SYS_InputPort_t *pstInputPort)
{
    return MI_SYS_IMPL_ResetInputPortFRC(pstInputPort);
}

MI_S32 MI_SYS_IMPL_InitOutputPortFRC(MI_SYS_OutputPort_t *pstOutputPort)
{
    return MI_SYS_IMPL_ResetOutputPortFRC(pstOutputPort);
}

MI_S32 MI_SYS_IMPL_SetFrameRate(MI_SYS_InputPort_t *pstInputPort, MI_U32 u32SrcFrmrate, MI_U32 u32DstFrmrate)
{
    mi_sys_FrameRate_t stSrcFrmrate;
    mi_sys_FrameRate_t stDstFrmrate;

    stSrcFrmrate.u32Num = u32SrcFrmrate & 0xFFFF;
    stSrcFrmrate.u32Den = u32SrcFrmrate >> 16;
    if (stSrcFrmrate.u32Den == 0)
        stSrcFrmrate.u32Den = 1;
    stDstFrmrate.u32Num = u32DstFrmrate & 0xFFFF;
    stDstFrmrate.u32Den = u32DstFrmrate >> 16;
    if (stDstFrmrate.u32Den == 0)
        stDstFrmrate.u32Den = 1;

    pstInputPort->stSrcFrmrate = stSrcFrmrate;
    pstInputPort->stDstFrmrate = stDstFrmrate;

    if (u32SrcFrmrate == -1 && u32DstFrmrate != -1)
        pstInputPort->u32BufRcParamAlloc = 0xFFFFFFFF;

    return MI_SUCCESS;
}

static inline void _MI_SYS_IMPL_GetTrueFrmrate(MI_SYS_InputPort_t *pstInputPort, mi_sys_FrameRate_t **ppstSrcFrmrate,
                                               mi_sys_FrameRate_t **ppstDstFrmrate)
{
    if (MI_SYS_FRMRATE_INVALID(pstInputPort->stPrevBindPortFR))
    {
        *ppstSrcFrmrate = &pstInputPort->stSrcFrmrate;
        *ppstDstFrmrate = &pstInputPort->stDstFrmrate;
    }
    else
    {
        *ppstSrcFrmrate = &pstInputPort->stPrevBindPortFR;
        *ppstDstFrmrate = &pstInputPort->stDstFrmrate;
    }
    MI_SYS_BUG_ON(178, !((*ppstSrcFrmrate)->u32Den));
    MI_SYS_BUG_ON(179, !((*ppstDstFrmrate)->u32Den));
}

int MI_SYS_IMPL_RcAcceptBufDispatch(struct MI_SYS_InputPort_s *pstInputPort)
{
    mi_sys_FrameRate_t *pstSrcFrmrate;
    mi_sys_FrameRate_t *pstDstFrmrate;

    DBG_INFO(187, "pstCurInputPort:%p 0x%x\n", pstInputPort, pstInputPort->u32MagicNumber);
    MI_SYS_BUG_ON(188, !pstInputPort);
    MI_SYS_BUG_ON(189, pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
    if (!_MI_SYS_IMPL_IsInputPortEnabled(pstInputPort))
        return 0;

    if (pstInputPort->stSrcFrmrate.u32Num == pstInputPort->stDstFrmrate.u32Num
        && pstInputPort->stSrcFrmrate.u32Den == pstInputPort->stDstFrmrate.u32Den)
        return 1;

    _MI_SYS_IMPL_GetTrueFrmrate(pstInputPort, &pstSrcFrmrate, &pstDstFrmrate);
    if (pstInputPort->u32BufRcParamDispatch >= pstSrcFrmrate->u32Num * pstDstFrmrate->u32Den)
    {
        pstInputPort->u32BufRcParamDispatch -= pstSrcFrmrate->u32Num * pstDstFrmrate->u32Den;
        return 1;
    }
    return 0;
}

void MI_SYS_IMPL_StepRcBufDispatch(struct MI_SYS_InputPort_s *pstInputPort)
{
    mi_sys_FrameRate_t *pstSrcFrmrate;
    mi_sys_FrameRate_t *pstDstFrmrate;

    MI_SYS_BUG_ON(225, !pstInputPort);
    MI_SYS_BUG_ON(226, pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
    if (!_MI_SYS_IMPL_IsInputPortEnabled(pstInputPort))
    {
        return;
    }

    if (pstInputPort->stSrcFrmrate.u32Num == pstInputPort->stDstFrmrate.u32Num
        && pstInputPort->stSrcFrmrate.u32Den == pstInputPort->stDstFrmrate.u32Den)
    {
        return;
    }

    _MI_SYS_IMPL_GetTrueFrmrate(pstInputPort, &pstSrcFrmrate, &pstDstFrmrate);
    pstInputPort->u32BufRcParamDispatch += pstSrcFrmrate->u32Den * pstDstFrmrate->u32Num;
}

int MI_SYS_IMPL_RcAcceptBufAlloc(struct MI_SYS_InputPort_s *pstInputPort)
{
    mi_sys_FrameRate_t *pstSrcFrmrate;
    mi_sys_FrameRate_t *pstDstFrmrate;

    DBG_INFO(244, "pstCurInputPort:%p 0x%x\n", pstInputPort, pstInputPort->u32MagicNumber);
    MI_SYS_BUG_ON(245, !pstInputPort);
    MI_SYS_BUG_ON(246, pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
    if (!_MI_SYS_IMPL_IsInputPortEnabled(pstInputPort))
        return 0;

    if (pstInputPort->stSrcFrmrate.u32Num == pstInputPort->stDstFrmrate.u32Num
        && pstInputPort->stSrcFrmrate.u32Den == pstInputPort->stDstFrmrate.u32Den)
        return 1;

    if (pstInputPort->u32BufRcParamAlloc != 0xFFFFFFFF)
    {
        _MI_SYS_IMPL_GetTrueFrmrate(pstInputPort, &pstSrcFrmrate, &pstDstFrmrate);
        if (pstInputPort->u32BufRcParamAlloc >= pstSrcFrmrate->u32Num * pstDstFrmrate->u32Den)
        {
            pstInputPort->u32BufRcParamAlloc -= pstSrcFrmrate->u32Num * pstDstFrmrate->u32Den;
            return 1;
        }
    }
    else if (pstInputPort->pstBindPeerOutputPort)
    {
        MI_SYS_OutputPort_t *pstOutputPort = pstInputPort->pstBindPeerOutputPort;

        if (pstOutputPort->stRtFRC[E_MI_SYS_FRC_APPLY].u64LastTimeStamp || pstOutputPort->bForeAlloc)
        {
            MI_U64 u64CurTimeStamp = mi_sys_get_boot_time_in_ns();
            MI_U32 u32TimeDiffMs =
                div_u64(u64CurTimeStamp - pstOutputPort->stRtFRC[E_MI_SYS_FRC_APPLY].u64LastTimeStamp, 1000000);

            if ((u32TimeDiffMs + 1) * pstInputPort->stDstFrmrate.u32Num >= 1000 * pstInputPort->stDstFrmrate.u32Den
                || pstInputPort->pstBindPeerOutputPort->bForeAlloc)
            {
                pstOutputPort->stRtFRC[E_MI_SYS_FRC_APPLY].u64LastTimeStamp = u64CurTimeStamp;
                pstInputPort->pstBindPeerOutputPort->bForeAlloc = FALSE;
                return 1;
            }
        }
        else
        {
            pstOutputPort->stRtFRC[E_MI_SYS_FRC_APPLY].u64LastTimeStamp = mi_sys_get_boot_time_in_ns();
            return 1;
        }
    }
    return 0;
}

void MI_SYS_IMPL_StepRcBufAlloc(struct MI_SYS_InputPort_s *pstInputPort)
{
    mi_sys_FrameRate_t *pstSrcFrmrate;
    mi_sys_FrameRate_t *pstDstFrmrate;

    MI_SYS_BUG_ON(304, !pstInputPort);
    MI_SYS_BUG_ON(305, pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
    if (!_MI_SYS_IMPL_IsInputPortEnabled(pstInputPort))
    {
        return;
    }

    if (pstInputPort->stSrcFrmrate.u32Num == pstInputPort->stDstFrmrate.u32Num
        && pstInputPort->stSrcFrmrate.u32Den == pstInputPort->stDstFrmrate.u32Den)
    {
        return;
    }

    if (pstInputPort->u32BufRcParamAlloc == 0xFFFFFFFF)
    {
        return;
    }

    _MI_SYS_IMPL_GetTrueFrmrate(pstInputPort, &pstSrcFrmrate, &pstDstFrmrate);
    pstInputPort->u32BufRcParamAlloc += pstSrcFrmrate->u32Den * pstDstFrmrate->u32Num;
}

static inline void _MI_SYS_IMPL_NotifyIfFrameRateChange(MI_FrameRateClac_t *pstRtFRC, struct MI_SYS_InputPort_s *pstInputPort,
                                                         struct MI_SYS_OutputPort_s *pstOutputPort)
{
    mi_sys_BindChnPort_t stChnPort;

    memset(&stChnPort, 0, sizeof(stChnPort));
    if (pstInputPort && !pstInputPort->bVirtualUserPort)
    {
        MI_SYS_BUG_ON(343, pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);

        stChnPort.eModId = pstInputPort->pstChnPass->pstDevChn->pstModDev->eModuleId;
        stChnPort.u32DevId = pstInputPort->pstChnPass->pstDevChn->pstModDev->u32DevId;
        stChnPort.u32ChnId = pstInputPort->pstChnPass->pstDevChn->u32ChannelId;
        stChnPort.u32PortId = pstInputPort->u32PortId;
        stChnPort.u32PassId = pstInputPort->pstChnPass->s32PassId;

        if (pstInputPort->pstDevPass->stPassOpsInfo.OnInputPortFrcChanged
            && pstRtFRC == &pstInputPort->stRtFRC[E_MI_SYS_FRC_OBTAIN])
        {
            pstInputPort->pstDevPass->stPassOpsInfo.OnInputPortFrcChanged(
                pstInputPort->pstChnPass->pstDevChn->pstModDev, &stChnPort, &pstRtFRC->stFR);
        }

        DBG_INFO(358, "%s:(%d, %d, %d, %d,%d) stFR(%d / %d)\n", "stChnInputPort",
                 stChnPort.eModId, stChnPort.u32DevId, stChnPort.u32ChnId, stChnPort.u32PortId, stChnPort.u32PassId,
                 pstRtFRC->stFR.u32Num, pstRtFRC->stFR.u32Den);
    }
    else if (pstOutputPort)
    {
        MI_SYS_BUG_ON(366, pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);

        stChnPort.eModId = pstOutputPort->pstChnPass->pstDevChn->pstModDev->eModuleId;
        stChnPort.u32DevId = pstOutputPort->pstChnPass->pstDevChn->pstModDev->u32DevId;
        stChnPort.u32ChnId = pstOutputPort->pstChnPass->pstDevChn->u32ChannelId;
        stChnPort.u32PortId = pstOutputPort->u32PortId;
        stChnPort.u32PassId = pstOutputPort->pstChnPass->s32PassId;

        if (pstOutputPort->pstDevPass->stPassOpsInfo.OnOutputPortFrcChanged
            && pstRtFRC == &pstOutputPort->stRtFRC[E_MI_SYS_FRC_OBTAIN])
        {
            pstOutputPort->pstDevPass->stPassOpsInfo.OnOutputPortFrcChanged(
                pstOutputPort->pstChnPass->pstDevChn->pstModDev, &stChnPort, &pstRtFRC->stFR);
        }

        DBG_INFO(382, "%s:(%d, %d, %d, %d,%d) stFR(%d / %d)\n", "stChnOutputPort",
                 stChnPort.eModId, stChnPort.u32DevId, stChnPort.u32ChnId, stChnPort.u32PortId, stChnPort.u32PassId,
                 pstRtFRC->stFR.u32Num, pstRtFRC->stFR.u32Den);
    }
}

static inline MI_BOOL _MI_SYS_IMPL_CalcFrameRate(MI_FrameRateClac_t *pstRtFRC, struct MI_SYS_InputPort_s *pstInputPort,
                                                 struct MI_SYS_OutputPort_s *pstOutputPort)
{
    MI_U64 u64CurTimeStamp;
    MI_U32 u32TimeDiffMs;
    MI_BOOL bRefresh = FALSE;

    MI_SYS_BUG_ON(398, !pstRtFRC);

    if (!pstRtFRC->u32LastJiffies || !pstRtFRC->u64TimeStamp)
    {
        pstRtFRC->u32LastJiffies = jiffies;
        pstRtFRC->u64TimeStamp = mi_sys_get_boot_time_in_ns();
    }
    else if (_mi_time_diff(pstRtFRC->u32LastJiffies, jiffies) > HZ)
    {
        MI_U32 u32FrmCnt = pstRtFRC->u32CurFrmCnt;

        pstRtFRC->u32CurFrmCnt = 0;

        u64CurTimeStamp = mi_sys_get_boot_time_in_ns();
        if (pstRtFRC->u64TimeStamp)
        {
            u32TimeDiffMs = div_u64(u64CurTimeStamp - pstRtFRC->u64TimeStamp, 1000000);
            pstRtFRC->stFR.u32Num = u32FrmCnt * 1000;
            pstRtFRC->stFR.u32Den = u32TimeDiffMs;
        }
        pstRtFRC->u64TimeStamp = u64CurTimeStamp;
        pstRtFRC->u32LastJiffies = jiffies;

        _MI_SYS_IMPL_NotifyIfFrameRateChange(pstRtFRC, pstInputPort, pstOutputPort);
        bRefresh = TRUE;
    }

    pstRtFRC->u32CurFrmCnt++;
    return bRefresh;
}

void MI_SYS_IMPL_CalcInputPortFrameRate(struct MI_SYS_InputPort_s *pstInputPort, E_MI_SYS_FRC_TYPE_e index)
{
    MI_FrameRateClac_t *pstRtFRC;
    MI_SYS_BUG_ON(448, !pstInputPort);
    MI_SYS_BUG_ON(449, pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);

    pstRtFRC = &pstInputPort->stRtFRC[index % E_MI_SYS_FRC_MAX];
    _MI_SYS_IMPL_CalcFrameRate(pstRtFRC, pstInputPort, NULL);
}

void MI_SYS_IMPL_CalcOutputPortFrameRate(struct MI_SYS_OutputPort_s *pstOutputPort, E_MI_SYS_FRC_TYPE_e index)
{
    MI_FrameRateClac_t *pstRtFRC;
    MI_SYS_InputPort_t *pstCur;
    MI_BOOL bRefresh;
    struct CamOsListHead_t *pos;
    MI_U32 u32Multiple;

    MI_SYS_BUG_ON(464, !pstOutputPort);
    MI_SYS_BUG_ON(465, pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);

    pstRtFRC = &pstOutputPort->stRtFRC[index % E_MI_SYS_FRC_MAX];
    bRefresh = _MI_SYS_IMPL_CalcFrameRate(pstRtFRC, NULL, pstOutputPort);

    if (index == E_MI_SYS_FRC_OBTAIN)
    {
        pstOutputPort->u32GetOkCnt++;
    }

    if (bRefresh && index == E_MI_SYS_FRC_APPLY)
    {
        CAM_OS_LIST_FOR_EACH(pos, &pstOutputPort->stBindPeerInputPortList)
        {
            pstCur = CAM_OS_CONTAINER_OF(pos, MI_SYS_InputPort_t, stBindRelationShipList);

            if (!_MI_SYS_IMPL_IsInputPortEnabled(pstCur))
            {
                continue;
            }

            if (pstCur->stSrcFrmrate.u32Num == pstCur->stDstFrmrate.u32Num
                && pstCur->stSrcFrmrate.u32Den == pstCur->stDstFrmrate.u32Den)
            {
                continue;
            }

            if (MI_SYS_FRMRATE_INVALID(pstCur->stPrevBindPortFR))
            {
                u32Multiple = (pstCur->stDstFrmrate.u32Num * pstRtFRC->stFR.u32Den)
                              / (pstCur->stDstFrmrate.u32Den * pstRtFRC->stFR.u32Num);

                if (u32Multiple > 1)
                {
                    DBG_INFO(501, "InputPort(%d,%d,%d,%d,%d), FrameRate tolerance is more than twice big,ignore update stPrevBindPortFR. RtSrc:(%d / %d) Dst:(%d / %d)\n",
                             pstCur->pstChnPass->pstDevChn->pstModDev->eModuleId,
                             pstCur->pstChnPass->pstDevChn->pstModDev->u32DevId, pstCur->pstChnPass->s32PassId,
                             pstCur->pstChnPass->pstDevChn->u32ChannelId, pstCur->u32PortId, pstRtFRC->stFR.u32Num,
                             pstRtFRC->stFR.u32Den, pstCur->stDstFrmrate.u32Num, pstCur->stDstFrmrate.u32Den);
                    continue;
                }

                pstCur->u32BufRcParamAlloc /= pstCur->stSrcFrmrate.u32Den;
                pstCur->u32BufRcParamAlloc *= pstRtFRC->stFR.u32Den;
                pstCur->u32BufRcParamDispatch /= pstCur->stSrcFrmrate.u32Den;
                pstCur->u32BufRcParamDispatch *= pstRtFRC->stFR.u32Den;
            }

            pstCur->stPrevBindPortFR = pstRtFRC->stFR;
        }
    }
}

MI_S32 MI_SYS_IMPL_FrameRate_EnableDebugFRC(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv,
                                            void *pUsrData)
{
    gstDebugFrc.eModId = -1;
    gstDebugFrc.u32DevId = -1;
    gstDebugFrc.u32PassId = -1;
    gstDebugFrc.u32ChnId = -1;
    gstDebugFrc.u32PortId = -1;
    gstDebugFrc.u32BufType = -1;

    switch (argc)
    {
        case 8:
            if (!memcmp(argv[7], "in", 2))
            {
                gstDebugFrc.u32BufType = 0;
            }
            else if (!memcmp(argv[7], "out", 3))
            {
                gstDebugFrc.u32BufType = 1;
            }
        case 7:
            gstDebugFrc.u32PortId = CamOsStrtoul((const char *)argv[6], NULL, 10);
        case 6:
            gstDebugFrc.u32PassId = CamOsStrtoul((const char *)argv[5], NULL, 10);
        case 5:
            gstDebugFrc.u32ChnId = CamOsStrtoul((const char *)argv[4], NULL, 10);
        case 4:
            gstDebugFrc.u32DevId = CamOsStrtoul((const char *)argv[3], NULL, 10);
        case 3:
            gstDebugFrc.eModId = CamOsStrtoul((const char *)argv[2], NULL, 10);
        case 2:
            if (!memcmp(argv[1], "off", 3))
            {
                gstDebugFrc.bEnableDebugFRC = FALSE;
                handle.OnPrintOut(handle, "Switch disbable debug FRC\n");
            }
            else if (!memcmp(argv[1], "on", 2))
            {
                gstDebugFrc.bEnableDebugFRC = TRUE;
                handle.OnPrintOut(handle, "Switch enable debug FRC, Modid:%d, Dev:%d, Chn:%d, Pass:%d, Port:%d, BufType:%d\n",
                                  gstDebugFrc.eModId, gstDebugFrc.u32DevId, gstDebugFrc.u32ChnId,
                                  gstDebugFrc.u32PassId, gstDebugFrc.u32PortId, gstDebugFrc.u32BufType);
            }
            break;
        default:
            handle.OnPrintOut(handle, "input parameters are wrong!\n"
                                      "Switch enable debug FRC:echo debug_frc on [Modid] [Devid] [Chnid] [Passid] [Portid] \"in/out\" > /proc/mi_modules/mi_sys0 \n"
                                      "Switch disable debug FRC:echo debug_frc \"off\" > /proc/mi_modules/mi_sys0 \n");
            return MI_ERR_SYS_ILLEGAL_PARAM;
    }

    return MI_SUCCESS;
}

MI_BOOL MI_SYS_IMPL_NeedDebugFRC(MI_ModuleId_e mod, MI_U32 dev, MI_U32 chn, MI_U32 pass, MI_U32 port, MI_U32 buf_type)
{
    if (gstDebugFrc.bEnableDebugFRC
        && gstDebugFrc.eModId == mod
        && (gstDebugFrc.u32DevId == dev || gstDebugFrc.u32DevId == -1)
        && (gstDebugFrc.u32ChnId == chn || gstDebugFrc.u32ChnId == -1)
        && (gstDebugFrc.u32PassId == pass || gstDebugFrc.u32PassId == -1)
        && (gstDebugFrc.u32PortId == port || gstDebugFrc.u32PortId == -1)
        && (gstDebugFrc.u32BufType == buf_type || gstDebugFrc.u32BufType == -1))
    {
        return TRUE;
    }

    return FALSE;
}

void MI_SYS_IMPL_DebugBufInfo(struct MI_SYS_OutputPort_s *pstOutputPort, struct MI_SYS_InputPort_s *pstInputPort,
                              const MI_U8 *s8Msg)
{
    struct CamOsListHead_t *pos;
    char u8ModuleName[32] = {0};

    DBG_WRN(600, "-->%s\n", s8Msg);
    if (pstOutputPort)
    {
        MI_SYS_ModDev_t *pstModDev = pstOutputPort->pstDevPass->pstModDev;
        MI_SYS_DevChn_t *pstDevChn = pstOutputPort->pstChnPass->pstDevChn;

        _MI_SYS_IMPL_ModuleIdToPrefixName(pstModDev->eModuleId, u8ModuleName);
        CamOsPrintf("\n----------------------Cur Output port common info for [%s]  only for enabled port---------------------\n",
                    u8ModuleName);
        CamOsPrintf("%7s%7s%7s%8s%8s%9s%13s%14s%20s%20s%20s\n", "ModId", "DevId", "ChnId", "PassId", "PortId", "usrDepth",
                    "BufCntQuota", "usrLockedCnt", "totalOutPortInUsed", "DrvBkRefFifoQ_cnt", "workingTask_cnt",
                    "finishedTask_cnt");
        if (pstOutputPort->bPortEnable)
        {
            CamOsPrintf("%7d%7d%7d%8d%8d%9d%13d%14d%20d%20d%17d%17d\n", pstModDev->eModuleId, pstModDev->u32DevId,
                        pstDevChn->u32ChannelId, pstOutputPort->pstDevPass->s32PassId, pstOutputPort->u32PortId,
                        pstOutputPort->u32UsrFifoCount, pstOutputPort->u32OutputPortBufCntQuota,
                        CamOsAtomicRead(&pstOutputPort->usrLockedBufCnt),
                        CamOsAtomicRead(&pstOutputPort->totalOutputPortInUsedBuf),
                        pstOutputPort->stDrvBkRefFifoQueue.queue_buf_count,
                        MI_SYS_IMPL_GetWorkingOutputTaskCnt(pstOutputPort),
                        MI_SYS_IMPL_GetFinishedOutputTaskCnt(pstOutputPort));
        }
        CamOsPrintf("-------------------------Next Input port common info only dump enabled port---------------------\n");
        CamOsPrintf("%7s%7s%7s%8s%8s%15s%20s%20s%20s%25s\n", "ModId", "DevId", "ChnId", "PassId", "PortId",
                    "newPulseQ_cnt", "nextTodoPulseQ_cnt", "curWorkingQ_cnt", "workingTask_cnt", "lazzyRewindTask_cnt");
        CAM_OS_LIST_FOR_EACH(pos, &pstOutputPort->stBindPeerInputPortList)
        {
            MI_SYS_InputPort_t *pstCurInputPort =
                CAM_OS_CONTAINER_OF(pos, MI_SYS_InputPort_t, stBindRelationShipList);

            MI_SYS_BUG_ON(631, !pstCurInputPort || pstCurInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
            MI_SYS_BUG_ON(632, pstCurInputPort->pstBindPeerOutputPort != pstOutputPort);
            if (pstCurInputPort->bPortEnable)
            {
                pstModDev = pstCurInputPort->pstDevPass->pstModDev;
                pstDevChn = pstCurInputPort->pstChnPass->pstDevChn;
                CamOsPrintf("%7d%7d%7d%8d%8d%15d%20d%20d%20d%25d\n", pstModDev->eModuleId, pstModDev->u32DevId,
                            pstDevChn->u32ChannelId, pstModDev->astDevPass[pstCurInputPort->u32PortId].s32PassId, pstCurInputPort->u32PortId,
                            MI_SYS_IMPL_GetNewPulseFifoInputQueueCnt(pstCurInputPort),
                            MI_SYS_IMPL_GetNextTodoPulseFifoInputQueueCnt(pstCurInputPort),
                            MI_SYS_IMPL_GetCurWorkingFifoInputQueueCnt(pstCurInputPort),
                            MI_SYS_IMPL_GetWorkingInputTaskCnt(pstCurInputPort),
                            MI_SYS_IMPL_GetLazzyRewindInputTaskCnt(pstCurInputPort));
            }
        }
    }
    if (pstInputPort && pstInputPort->bPortEnable)
    {
        MI_SYS_ModDev_t *pstModDev = pstInputPort->pstDevPass->pstModDev;
        MI_SYS_DevChn_t *pstDevChn = pstInputPort->pstChnPass->pstDevChn;

        _MI_SYS_IMPL_ModuleIdToPrefixName(pstModDev->eModuleId, u8ModuleName);
        CamOsPrintf("-------------------------Cur Input port common info for [%s] only dump enabled port---------------------\n",
                    u8ModuleName);
        CamOsPrintf("%7s%7s%7s%8s%8s%15s%20s%20s%20s%25s\n", "ModId", "DevId", "ChnId", "PassId", "PortId",
                    "newPulseQ_cnt", "nextTodoPulseQ_cnt", "curWorkingQ_cnt", "workingTask_cnt", "lazzyRewindTask_cnt");
        if (pstInputPort->bPortEnable)
        {
            CamOsPrintf("%7d%7d%7d%8d%8d%15d%20d%20d%20d%25d\n", pstModDev->eModuleId, pstModDev->u32DevId,
                            pstDevChn->u32ChannelId, pstModDev->astDevPass[pstInputPort->u32PortId].s32PassId, pstInputPort->u32PortId,
                            MI_SYS_IMPL_GetNewPulseFifoInputQueueCnt(pstInputPort),
                            MI_SYS_IMPL_GetNextTodoPulseFifoInputQueueCnt(pstInputPort),
                            MI_SYS_IMPL_GetCurWorkingFifoInputQueueCnt(pstInputPort),
                            MI_SYS_IMPL_GetWorkingInputTaskCnt(pstInputPort),
                            MI_SYS_IMPL_GetLazzyRewindInputTaskCnt(pstInputPort));
        }
        if (pstInputPort->pstBindPeerOutputPort)
        {
            MI_SYS_OutputPort_t *pstOutputPort = pstInputPort->pstBindPeerOutputPort;

            MI_SYS_BUG_ON(676, !pstOutputPort || pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);
            pstModDev = pstOutputPort->pstDevPass->pstModDev;
            pstDevChn = pstOutputPort->pstChnPass->pstDevChn;
            CamOsPrintf("\n----------------------Prev Output port common info for only for enabled port---------------------\n");
            CamOsPrintf("%7s%7s%7s%8s%8s%9s%13s%14s%20s%20s%20s\n", "ModId", "DevId", "ChnId", "PassId", "PortId", "usrDepth",
                    "BufCntQuota", "usrLockedCnt", "totalOutPortInUsed", "DrvBkRefFifoQ_cnt", "workingTask_cnt",
                    "finishedTask_cnt");
            if (pstOutputPort->bPortEnable)
            {
                CamOsPrintf("%7d%7d%7d%8d%8d%9d%13d%14d%20d%20d%17d%17d\n", pstModDev->eModuleId, pstModDev->u32DevId,
                        pstDevChn->u32ChannelId, pstOutputPort->pstDevPass->s32PassId, pstOutputPort->u32PortId,
                        pstOutputPort->u32UsrFifoCount, pstOutputPort->u32OutputPortBufCntQuota,
                        CamOsAtomicRead(&pstOutputPort->usrLockedBufCnt),
                        CamOsAtomicRead(&pstOutputPort->totalOutputPortInUsedBuf),
                        pstOutputPort->stDrvBkRefFifoQueue.queue_buf_count,
                        MI_SYS_IMPL_GetWorkingOutputTaskCnt(pstOutputPort),
                        MI_SYS_IMPL_GetFinishedOutputTaskCnt(pstOutputPort));
            }
        }
    }
    DBG_WRN(698, "<--\n");
}

MI_S32 MI_SYS_IMPL_DumpInputportFrcInfo(MI_SYS_DEBUG_HANDLE_t handle, void *pUsrData)
{
    MI_SYS_ModDev_t *pstModDev = (MI_SYS_ModDev_t *)pUsrData;
    MI_SYS_InputPort_t *pstInputPort;
    MI_U32 u32ChnId;
    MI_U32 u32PortId;
    MI_U32 u32PassId;

    handle.OnPrintOut(handle, "\n%7s%8s%8s%12s%12s%15s%7s%12s%12s\n", "ChnId", "PassId", "PortId", "SrcFrmrate",
                      "DstFrmrate", "GetFrame/Ms", "FPS", "FinishCnt", "RewindCnt");
    for (u32ChnId = 0; u32ChnId < pstModDev->u32DevChnNum; u32ChnId++)
    {
        for (u32PassId = 0; u32PassId < pstModDev->u32DevPassNum; u32PassId++)
        {
            for (u32PortId = 0; u32PortId < pstModDev->astDevPass[u32PassId].u32InputPortNum; u32PortId++)
            {
                pstInputPort = &pstModDev->astDevChn[u32ChnId].astChnPass[u32PassId].pstInputPorts[u32PortId];
                MI_SYS_BUG_ON(718, !pstInputPort);
                if (pstInputPort->bPortEnable)
                {
                    handle.OnPrintOut(handle, "%7d%8d%8d", u32ChnId, u32PassId, u32PortId);

                    handle.OnPrintOut(handle, "%9d/%2d%9d/%2d%10d/%4d%4d.%02d", pstInputPort->stSrcFrmrate.u32Num,
                                      pstInputPort->stSrcFrmrate.u32Den, pstInputPort->stDstFrmrate.u32Num,
                                      pstInputPort->stDstFrmrate.u32Den,
                                      pstInputPort->stRtFRC[E_MI_SYS_FRC_OBTAIN].stFR.u32Num / 1000,
                                      pstInputPort->stRtFRC[E_MI_SYS_FRC_OBTAIN].stFR.u32Den,
                                      pstInputPort->stRtFRC[E_MI_SYS_FRC_OBTAIN].stFR.u32Num
                                          / pstInputPort->stRtFRC[E_MI_SYS_FRC_OBTAIN].stFR.u32Den,
                                      (pstInputPort->stRtFRC[E_MI_SYS_FRC_OBTAIN].stFR.u32Num * 100
                                       / pstInputPort->stRtFRC[E_MI_SYS_FRC_OBTAIN].stFR.u32Den) % 100);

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
            handle.OnPrintOut(handle, "    Frame[%d]/Ms FPS[%d]", index, index);
        handle.OnPrintOut(handle, "%12s%12s", "RcAlloc", "RcDispatch");
        handle.OnPrintOut(handle, "\n");

        for (u32ChnId = 0; u32ChnId < pstModDev->u32DevChnNum; u32ChnId++)
        {
            for (u32PassId = 0; u32PassId < pstModDev->u32DevPassNum; u32PassId++)
            {
                for (u32PortId = 0; u32PortId < pstModDev->astDevPass[u32PassId].u32InputPortNum; u32PortId++)
                {
                    pstInputPort = &pstModDev->astDevChn[u32ChnId].astChnPass[u32PassId].pstInputPorts[u32PortId];
                    MI_SYS_BUG_ON(761, !pstInputPort);
                    if (pstInputPort->bPortEnable)
                    {
                        handle.OnPrintOut(handle, "%7d%8d%8d", u32ChnId, u32PassId, u32PortId);

                        for (index = E_MI_SYS_FRC_APPLY; index < E_MI_SYS_FRC_MAX; index++)
                        {
                            handle.OnPrintOut(handle, "%10d/%4d%4d.%02d", pstInputPort->stRtFRC[index].stFR.u32Num / 1000,
                                              pstInputPort->stRtFRC[index].stFR.u32Den,
                                              pstInputPort->stRtFRC[index].stFR.u32Num
                                                  / pstInputPort->stRtFRC[index].stFR.u32Den,
                                              (pstInputPort->stRtFRC[index].stFR.u32Num * 100
                                               / pstInputPort->stRtFRC[index].stFR.u32Den) % 100);
                        }

                        handle.OnPrintOut(handle, "%12d%12d", pstInputPort->u32BufRcParamAlloc,
                                          pstInputPort->u32BufRcParamDispatch);

                        handle.OnPrintOut(handle, "\n");
                    }
                }
            }
        }
    }

    return MI_SUCCESS;
}
MI_S32 MI_SYS_IMPL_DumpOutputportFrcInfo(MI_SYS_DEBUG_HANDLE_t handle, void *pUsrData)
{
    MI_SYS_ModDev_t *pstModDev = (MI_SYS_ModDev_t *)pUsrData;
    MI_SYS_OutputPort_t *pstOutputPort;
    MI_U32 u32ChnId;
    MI_U32 u32PortId;
    MI_U32 u32PassId;
    handle.OnPrintOut(handle, "%7s%8s%8s%15s%7s%12s%12s%15s%12s\n", "ChnId", "PassId", "PortId", "GetFrame/Ms", "FPS",
                      "FinishCnt", "RewindCnt", "GetTotalCnt", "GetOkCnt");
    for (u32ChnId = 0; u32ChnId < pstModDev->u32DevChnNum; u32ChnId++)
    {
        for (u32PassId = 0; u32PassId < pstModDev->u32DevPassNum; u32PassId++)
        {
            for (u32PortId = 0; u32PortId < pstModDev->astDevPass[u32PassId].u32OutputPortNum; u32PortId++)
            {
                pstOutputPort = &pstModDev->astDevChn[u32ChnId].astChnPass[u32PassId].pstOutputPorts[u32PortId];
                MI_SYS_BUG_ON(811, !pstOutputPort);
                if (pstOutputPort->bPortEnable)
                {
                    handle.OnPrintOut(handle, "%7d%8d%8d", u32ChnId, u32PassId, u32PortId);

                    handle.OnPrintOut(handle, "%10d/%4d%4d.%02d",
                                      pstOutputPort->stRtFRC[E_MI_SYS_FRC_OBTAIN].stFR.u32Num / 1000,
                                      pstOutputPort->stRtFRC[E_MI_SYS_FRC_OBTAIN].stFR.u32Den,
                                      pstOutputPort->stRtFRC[E_MI_SYS_FRC_OBTAIN].stFR.u32Num
                                          / pstOutputPort->stRtFRC[E_MI_SYS_FRC_OBTAIN].stFR.u32Den,
                                      (pstOutputPort->stRtFRC[E_MI_SYS_FRC_OBTAIN].stFR.u32Num * 100
                                       / pstOutputPort->stRtFRC[E_MI_SYS_FRC_OBTAIN].stFR.u32Den) % 100);

                    handle.OnPrintOut(handle, "%12d%12d%15d%12d\n", pstOutputPort->u32FinishCnt,
                                      pstOutputPort->u32RewindCnt, pstOutputPort->u32GetTotalCnt,
                                      pstOutputPort->u32GetOkCnt);
                }
            }
        }
    }

    if (gstDebugFrc.bEnableDebugFRC)
    {
        E_MI_SYS_FRC_TYPE_e index;

        handle.OnPrintOut(handle, "%7s%8s%8s", "ChnId", "PassId", "PortId");
        for (index = E_MI_SYS_FRC_APPLY; index < E_MI_SYS_FRC_MAX; index++)
            handle.OnPrintOut(handle, "    Frame[%d]/Ms FPS[%d]", index, index);
        handle.OnPrintOut(handle, "\n");

        for (u32ChnId = 0; u32ChnId < pstModDev->u32DevChnNum; u32ChnId++)
        {
            for (u32PassId = 0; u32PassId < pstModDev->u32DevPassNum; u32PassId++)
            {
                for (u32PortId = 0; u32PortId < pstModDev->astDevPass[u32PassId].u32OutputPortNum; u32PortId++)
                {
                    pstOutputPort = &pstModDev->astDevChn[u32ChnId].astChnPass[u32PassId].pstOutputPorts[u32PortId];
                    MI_SYS_BUG_ON(851, !pstOutputPort);
                    if (pstOutputPort->bPortEnable)
                    {
                        handle.OnPrintOut(handle, "%7d%8d%8d", u32ChnId, u32PassId, u32PortId);

                        for (index = E_MI_SYS_FRC_APPLY; index < E_MI_SYS_FRC_MAX; index++)
                        {
                            handle.OnPrintOut(handle, "%10d/%4d%4d.%02d", pstOutputPort->stRtFRC[index].stFR.u32Num / 1000,
                                              pstOutputPort->stRtFRC[index].stFR.u32Den,
                                              pstOutputPort->stRtFRC[index].stFR.u32Num
                                                  / pstOutputPort->stRtFRC[index].stFR.u32Den,
                                              (pstOutputPort->stRtFRC[index].stFR.u32Num * 100
                                               / pstOutputPort->stRtFRC[index].stFR.u32Den) % 100);
                        }

                        handle.OnPrintOut(handle, "\n");
                    }
                }
            }
        }
    }

    return MI_SUCCESS;
}
