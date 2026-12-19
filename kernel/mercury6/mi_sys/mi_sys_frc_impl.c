#include <linux/kernel.h>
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

#define MI_SYS_FRMRATE_INVALID(stFrmrate) \
    (((stFrmrate).u32Den == 0xFFFFFFFF && (stFrmrate).u32Num == 0xFFFFFFFF) || (stFrmrate).u32Den == 0 || (stFrmrate).u32Num == 0)

static MI_SYS_DebugFrc_t g_stDebugFrc;

static inline MI_BOOL _MI_SYS_IMPL_IsInputPortEnabled(MI_SYS_InputPort_t *pstInputPort)
{

























    MI_SYS_BUG_ON(__LINE__, !pstInputPort || !pstInputPort->pstChnPass || !pstInputPort->pstChnPass->pstDevChn);
    DBG_INFO(__LINE__, "pstInputPort:%p, pstChnPass%p, pstDevChn%p bChnEnable[%u] bPortEnable[%u]\n", pstInputPort,
             pstInputPort->pstChnPass, pstInputPort->pstChnPass->pstDevChn,
             pstInputPort->pstChnPass->pstDevChn->bChnEnable, pstInputPort->bPortEnable);
    return pstInputPort->pstChnPass->pstDevChn->bChnEnable && pstInputPort->bPortEnable;
}

static inline MI_BOOL _MI_SYS_IMPL_NeedAllocBufAlways(MI_SYS_OutputPort_t *pstOutputPort)
{
    MI_SYS_BUG_ON(__LINE__, !pstOutputPort);

    if (pstOutputPort->pstDevPass->pstModDev->eModuleId == E_MI_MODULE_ID_VDEC)
        return TRUE;

    return FALSE;
}

static inline MI_BOOL _MI_SYS_IMPL_NeedCalcTrueFrmrate(MI_SYS_InputPort_t *pstInputPort)
{
    MI_SYS_OutputPort_t *pstOutputPort;



    pstOutputPort = pstInputPort->pstBindPeerOutputPort;
    MI_SYS_BUG_ON(__LINE__, !pstOutputPort);

    if (pstOutputPort->pstDevPass->pstModDev->eModuleId == E_MI_MODULE_ID_VDEC)
    {
        return TRUE;
    }

    if (pstInputPort->pstDevPass->pstModDev->eModuleId == E_MI_MODULE_ID_ISP
        || pstInputPort->pstDevPass->pstModDev->eModuleId == E_MI_MODULE_ID_VENC)
    {
        return TRUE;
    }

    return FALSE;
}

inline MI_S32 MI_SYS_IMPL_ResetInputPortFRC(MI_SYS_InputPort_t *pstInputPort)
{
    E_MI_SYS_FRC_TYPE_e index;
    MI_S32 s32SrcTmp;
    MI_S32 s32DstTmp;

    MI_SYS_BUG_ON(__LINE__, !pstInputPort);
    MI_SYS_BUG_ON(__LINE__, pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);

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
    pstInputPort->bResetFrc = TRUE;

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

inline MI_S32 MI_SYS_IMPL_ResetOutputPortFRC(MI_SYS_OutputPort_t *pstOutputPort)
{
    E_MI_SYS_FRC_TYPE_e index;





    MI_SYS_BUG_ON(__LINE__, !pstOutputPort);
    MI_SYS_BUG_ON(__LINE__, pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);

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

MI_S32 MI_SYS_IMPL_ResetFrameRate(MI_SYS_InputPort_t *pstInputPort, MI_U32 u32DstFrmrate)
{
    MI_U32 u32OutputPort;

    if (pstInputPort->pstChnPass->u32OutputPortNum == 0)
        return MI_SUCCESS;

    if (pstInputPort->stSrcFrmrate.u32Num != 0xFFFF || pstInputPort->stDstFrmrate.u32Num == 0xFFFF)
    {
        pstInputPort->u32BufRcParamAlloc = 0;
    }

    for (u32OutputPort = 0; u32OutputPort < pstInputPort->pstChnPass->u32OutputPortNum; u32OutputPort++)
    {
        MI_SYS_OutputPort_t *pstOutputPort = &pstInputPort->pstChnPass->pstOutputPorts[u32OutputPort];
        struct CamOsListHead_t *pos;

        CamOsTsemDown(&pstOutputPort->stBindedInputListSemlock);
        CAM_OS_LIST_FOR_EACH(pos, &pstOutputPort->stBindPeerInputPortList)
        {
            MI_SYS_InputPort_t *pstNextInputPort =
                CAM_OS_CONTAINER_OF(pos, MI_SYS_InputPort_t, stBindRelationShipList);





            MI_SYS_BUG_ON(__LINE__, !pstNextInputPort || pstNextInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
            MI_SYS_BUG_ON(__LINE__, pstNextInputPort->pstBindPeerOutputPort != pstOutputPort);
            if (pstNextInputPort->stSrcFrmrate.u32Den == pstNextInputPort->stDstFrmrate.u32Den
                && pstNextInputPort->stSrcFrmrate.u32Num == pstNextInputPort->stDstFrmrate.u32Num)
            {
                if (pstNextInputPort->bNOFrmRate)
                {
                    pstNextInputPort->stDstFrmrate.u32Num = u32DstFrmrate;
                }
                pstNextInputPort->stSrcFrmrate.u32Num = u32DstFrmrate;
                MI_SYS_IMPL_ResetFrameRate(pstNextInputPort, pstNextInputPort->stDstFrmrate.u32Num);
            }
            else
            {
                if (pstInputPort->stDstFrmrate.u32Den == pstInputPort->stSrcFrmrate.u32Den
                    && pstInputPort->stDstFrmrate.u32Num == pstInputPort->stSrcFrmrate.u32Num
                    && MI_SYS_FRMRATE_INVALID(pstInputPort->stDstFrmrate))
                {
                    pstNextInputPort->stSrcFrmrate.u32Num = u32DstFrmrate;
                }
                else
                {
                    pstNextInputPort->stSrcFrmrate = pstInputPort->stDstFrmrate;
                }
                MI_SYS_IMPL_ResetFrameRate(pstNextInputPort, pstNextInputPort->stDstFrmrate.u32Num);
            }
        }
        CamOsTsemUp(&pstOutputPort->stBindedInputListSemlock);
    }

    return MI_SUCCESS;
}

MI_S32 MI_SYS_IMPL_SetFrameRate(MI_SYS_InputPort_t *pstInputPort, MI_U32 u32SrcFrmrate, MI_U32 u32DstFrmrate)
{
    mi_sys_FrameRate_t stSrcFrmrate;
    mi_sys_FrameRate_t stDstFrmrate;

    if (pstInputPort->pstBindPeerOutputPort && pstInputPort->pstBindPeerOutputPort->pstChnPass->u32InputPortNum)
    {
        MI_SYS_InputPort_t *pstPreInputPort = &pstInputPort->pstBindPeerOutputPort->pstChnPass->pstInputPorts[0];

        if (!MI_SYS_FRMRATE_INVALID(pstPreInputPort->stDstFrmrate))
        {
            if (u32SrcFrmrate == u32DstFrmrate)
                u32DstFrmrate = pstPreInputPort->stDstFrmrate.u32Num;
            u32SrcFrmrate = pstPreInputPort->stDstFrmrate.u32Num;
        }
    }

    stSrcFrmrate.u32Num = u32SrcFrmrate & 0xFFFF;
    stSrcFrmrate.u32Den = u32SrcFrmrate >> 16;
    if (stSrcFrmrate.u32Den == 0)
    {
        stSrcFrmrate.u32Den = 1;
    }

    stDstFrmrate.u32Num = u32DstFrmrate & 0xFFFF;
    stDstFrmrate.u32Den = u32DstFrmrate >> 16;
    if (stDstFrmrate.u32Den == 0)
    {
        stDstFrmrate.u32Den = 1;
    }

    if (pstInputPort->stSrcFrmrate.u32Den != stSrcFrmrate.u32Den
        || pstInputPort->stSrcFrmrate.u32Num != stSrcFrmrate.u32Num
        || pstInputPort->stDstFrmrate.u32Den != stDstFrmrate.u32Den
        || pstInputPort->stDstFrmrate.u32Num != stDstFrmrate.u32Num)
    {
        if (stDstFrmrate.u32Den == stSrcFrmrate.u32Den)
            pstInputPort->bNOFrmRate = (stSrcFrmrate.u32Num == stDstFrmrate.u32Num);
        else
            pstInputPort->bNOFrmRate = FALSE;

        pstInputPort->stSrcFrmrate = stSrcFrmrate;
        pstInputPort->stDstFrmrate = stDstFrmrate;

        if (stDstFrmrate.u32Num)
        {
            MI_SYS_IMPL_ResetFrameRate(pstInputPort, u32DstFrmrate);
        }

        pstInputPort->stPrevBindPortFR.u32Num = 0xFFFFFFFF;
        pstInputPort->stPrevBindPortFR.u32Den = 0xFFFFFFFF;
        pstInputPort->u32BufRcParamDispatch = 0;
        pstInputPort->u32BufRcParamAlloc = 0;
        pstInputPort->bResetFrc = TRUE;

        if (pstInputPort->stSrcFrmrate.u32Num == 0xFFFF
            && pstInputPort->stDstFrmrate.u32Num != 0xFFFF)
        {
            pstInputPort->u32BufRcParamAlloc = 0xFFFFFFFF;
        }
    }

    return MI_SUCCESS;
}

static inline void _MI_SYS_IMPL_GetTrueFrmrate(MI_SYS_InputPort_t *pstInputPort, mi_sys_FrameRate_t **ppstSrcFrmrate,
                                               mi_sys_FrameRate_t **ppstDstFrmrate)
{
    if (_MI_SYS_IMPL_NeedCalcTrueFrmrate(pstInputPort))
    {
        *ppstSrcFrmrate = &pstInputPort->stSrcFrmrate;
        *ppstDstFrmrate = &pstInputPort->stDstFrmrate;





        MI_SYS_BUG_ON(__LINE__, !((*ppstSrcFrmrate)->u32Den));
    }
    else
    {
        if (MI_SYS_FRMRATE_INVALID(pstInputPort->stPrevBindPortFR)
            || pstInputPort->u32BufRcParamAlloc == 0xFFFFFFFF)
        {
            *ppstSrcFrmrate = &pstInputPort->stSrcFrmrate;
            *ppstDstFrmrate = &pstInputPort->stDstFrmrate;
            MI_SYS_BUG_ON(__LINE__, !((*ppstSrcFrmrate)->u32Den));
        }
        else
        {
            *ppstSrcFrmrate = &pstInputPort->stPrevBindPortFR;
            *ppstDstFrmrate = &pstInputPort->stDstFrmrate;
        }

        MI_SYS_BUG_ON(__LINE__, !((*ppstDstFrmrate)->u32Den));
    }
}

MI_BOOL MI_SYS_IMPL_RcAcceptBufDispatch(struct MI_SYS_InputPort_s *pstInputPort)
{
    mi_sys_FrameRate_t *pstSrcFrmrate;
    mi_sys_FrameRate_t *pstDstFrmrate;
    DBG_INFO(__LINE__, "pstCurInputPort:%p 0x%x\n", pstInputPort, pstInputPort->u32MagicNumber);
    MI_SYS_BUG_ON(__LINE__, !pstInputPort);
    MI_SYS_BUG_ON(__LINE__, pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);


    MI_SYS_BUG_ON(__LINE__, !pstInputPort || !pstInputPort->pstChnPass || !pstInputPort->pstChnPass->pstDevChn);
    if (!pstInputPort->pstChnPass->pstDevChn->bChnEnable || !pstInputPort->bPortEnable)
    {
        return FALSE;
    }

    if (pstInputPort->bResetFrc)
    {
        goto DISPATCH_OK;
    }

    if (pstInputPort->stSrcFrmrate.u32Num == pstInputPort->stDstFrmrate.u32Num
        && pstInputPort->stSrcFrmrate.u32Den == pstInputPort->stDstFrmrate.u32Den)
    {
        goto DISPATCH_OK;
    }

    _MI_SYS_IMPL_GetTrueFrmrate(pstInputPort, &pstSrcFrmrate, &pstDstFrmrate);

    if (pstInputPort->u32BufRcParamAlloc == 0xFFFFFFFF)
    {
        goto DISPATCH_OK;
    }

    if (pstInputPort->u32BufRcParamDispatch >= pstSrcFrmrate->u32Num * pstDstFrmrate->u32Den)
    {
        pstInputPort->u32BufRcParamDispatch -= pstSrcFrmrate->u32Num * pstDstFrmrate->u32Den;
        goto DISPATCH_OK;
    }

    pstInputPort->u32GetTotalCnt++;
    return FALSE;

DISPATCH_OK:
    pstInputPort->u32GetTotalCnt++;
    pstInputPort->u32GetOkCnt++;
    pstInputPort->bResetFrc = FALSE;
    return TRUE;
}

void MI_SYS_IMPL_StepRcBufDispatch(struct MI_SYS_InputPort_s *pstInputPort)
{
    mi_sys_FrameRate_t *pstSrcFrmrate;
    mi_sys_FrameRate_t *pstDstFrmrate;













    MI_SYS_BUG_ON(__LINE__, !pstInputPort);
    MI_SYS_BUG_ON(__LINE__, pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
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
    pstInputPort->u32BufRcParamDispatch += pstSrcFrmrate->u32Den * pstDstFrmrate->u32Num;
}

MI_BOOL MI_SYS_IMPL_RcAcceptBufAlloc(struct MI_SYS_InputPort_s *pstInputPort)
{
    mi_sys_FrameRate_t *pstSrcFrmrate;
    mi_sys_FrameRate_t *pstDstFrmrate;



    DBG_INFO(__LINE__, "pstCurInputPort:%p 0x%x\n", pstInputPort, pstInputPort->u32MagicNumber);
    MI_SYS_BUG_ON(__LINE__, !pstInputPort);
    MI_SYS_BUG_ON(__LINE__, pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);

    if (!_MI_SYS_IMPL_IsInputPortEnabled(pstInputPort))
    {
        return FALSE;
    }

    if (pstInputPort->u32BufRcParamAlloc != 0xFFFFFFFF)
    {
        if (pstInputPort->bResetFrc)
        {
            return TRUE;
        }

        if (pstInputPort->stSrcFrmrate.u32Num == pstInputPort->stDstFrmrate.u32Num
            && pstInputPort->stSrcFrmrate.u32Den == pstInputPort->stDstFrmrate.u32Den)
        {
            return TRUE;
        }

        _MI_SYS_IMPL_GetTrueFrmrate(pstInputPort, &pstSrcFrmrate, &pstDstFrmrate);

        if (pstInputPort->u32BufRcParamAlloc >= pstSrcFrmrate->u32Num * pstDstFrmrate->u32Den)
        {
            pstInputPort->u32BufRcParamAlloc -= pstSrcFrmrate->u32Num * pstDstFrmrate->u32Den;
            return TRUE;
        }

        return _MI_SYS_IMPL_NeedAllocBufAlways(pstInputPort->pstBindPeerOutputPort);
    }
    else
    {
        MI_U64 u64CurTimeStamp;
        MI_U64 u64LastTimeStamp;
        MI_U32 u32TimeDiffMs;
        MI_U32 u32TimeTargetMs;
        MI_FrameRateClac_t *pstRtFRC;
        MI_SYS_OutputPort_t *pstOutputPort = pstInputPort->pstBindPeerOutputPort;





        MI_SYS_BUG_ON(__LINE__, !pstOutputPort);

        pstRtFRC = &pstOutputPort->stRtFRC[E_MI_SYS_FRC_APPLY];
        if (pstRtFRC->u64LastTimeStamp == 0)
        {
            pstRtFRC->u64LastTimeStamp = mi_sys_get_boot_time_in_ns();
            pstRtFRC->u32SurplusTimeDiffMs = 0;
            pstInputPort->pstBindPeerOutputPort->bForeAlloc = FALSE;
            return TRUE;
        }

        u64CurTimeStamp = mi_sys_get_boot_time_in_ns();
        u64LastTimeStamp = pstRtFRC->u64LastTimeStamp;
        u32TimeTargetMs = 1000 * pstInputPort->stDstFrmrate.u32Den / pstInputPort->stDstFrmrate.u32Num;

        u32TimeDiffMs = CamOsMathDivU64(u64CurTimeStamp - u64LastTimeStamp, 1000000, NULL);
        u32TimeDiffMs += pstRtFRC->u32SurplusTimeDiffMs;

        if (u32TimeDiffMs < u32TimeTargetMs && !pstInputPort->pstBindPeerOutputPort->bForeAlloc)
        {
            return FALSE;
        }

        if (u32TimeDiffMs != u32TimeTargetMs)
        {
            pstRtFRC->u32SurplusTimeDiffMs = (u32TimeDiffMs - u32TimeTargetMs) % u32TimeTargetMs;
        }
        else
        {
            pstRtFRC->u32SurplusTimeDiffMs = 0;
        }

        pstInputPort->pstBindPeerOutputPort->bForeAlloc = FALSE;
        pstRtFRC->u64LastTimeStamp = u64CurTimeStamp;
    }

    return TRUE;
}

void MI_SYS_IMPL_StepRcBufAlloc(struct MI_SYS_InputPort_s *pstInputPort)
{
    mi_sys_FrameRate_t *pstSrcFrmrate;
    mi_sys_FrameRate_t *pstDstFrmrate;


















    MI_SYS_BUG_ON(__LINE__, !pstInputPort);
    MI_SYS_BUG_ON(__LINE__, pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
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

static inline MI_BOOL _MI_SYS_IMPL_CalcFrameRate(MI_FrameRateClac_t *pstRtFRC, struct MI_SYS_InputPort_s *pstInputPort,
                                                 struct MI_SYS_OutputPort_s *pstOutputPort)
{
    MI_U64 u64CurTimeStamp;
    MI_U32 u32TimeDiffMs;
    MI_BOOL bRefresh = FALSE;

















    MI_SYS_BUG_ON(__LINE__, !pstRtFRC);

    if (!pstRtFRC->u32LastJiffies || !pstRtFRC->u64TimeStamp)
    {
        pstRtFRC->u32LastJiffies = CamOsGetJiffies();
        pstRtFRC->u64TimeStamp = mi_sys_get_boot_time_in_ns();
    }
    else if (CamOsJiffiesDiff(pstRtFRC->u32LastJiffies, CamOsGetJiffies()) > CamOsGetHz())
    {
        MI_U32 u32FrmCnt = pstRtFRC->u32CurFrmCnt;

        pstRtFRC->u32CurFrmCnt = 0;

        u64CurTimeStamp = mi_sys_get_boot_time_in_ns();
        if (pstRtFRC->u64TimeStamp)
        {
            u32TimeDiffMs = CamOsMathDivU64(u64CurTimeStamp - pstRtFRC->u64TimeStamp, 1000000, NULL);
            pstRtFRC->stFR.u32Num = u32FrmCnt * 1000;
            pstRtFRC->stFR.u32Den = u32TimeDiffMs ? u32TimeDiffMs : 1000;
        }
        pstRtFRC->u64TimeStamp = u64CurTimeStamp;
        pstRtFRC->u32LastJiffies = CamOsGetJiffies();

        {
            mi_sys_BindChnPort_t stChnPort;
            MI_S32 s32PortMode = pstInputPort ? 0 : 1;
















            if (pstInputPort)
            {
                MI_SYS_BUG_ON(__LINE__, pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);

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
            }
            else
            {
                MI_SYS_BUG_ON(__LINE__, pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);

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
            }




            DBG_INFO(__LINE__, "%s:(%d, %d, %d, %d,%d) stFR(%d / %d)\n", s32PortMode ? "stChnOutputPort" : "stChnInputPort",
                     stChnPort.eModId, stChnPort.u32DevId, stChnPort.u32ChnId, stChnPort.u32PortId, stChnPort.u32PassId,
                     pstRtFRC->stFR.u32Num, pstRtFRC->stFR.u32Den);
        }
        bRefresh = TRUE;
    }

    pstRtFRC->u32CurFrmCnt++;
    return bRefresh;
}

void MI_SYS_IMPL_CalcInputPortFrameRate(struct MI_SYS_InputPort_s *pstInputPort, E_MI_SYS_FRC_TYPE_e index)
{
    MI_FrameRateClac_t *pstRtFRC;
    MI_SYS_BUG_ON(__LINE__, !pstInputPort);
    MI_SYS_BUG_ON(__LINE__, pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);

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


    MI_SYS_BUG_ON(__LINE__, !pstOutputPort);
    MI_SYS_BUG_ON(__LINE__, pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);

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

            if (MI_SYS_FRMRATE_INVALID(pstCur->stPrevBindPortFR) && pstCur->u32BufRcParamAlloc != 0xFFFFFFFF)
            {
                u32Multiple = (pstCur->stDstFrmrate.u32Num * pstRtFRC->stFR.u32Den)
                              / (pstRtFRC->stFR.u32Num * pstCur->stDstFrmrate.u32Den);









                if (u32Multiple > 1)
                {
                    DBG_INFO(__LINE__, "InputPort(%d,%d,%d,%d,%d), FrameRate tolerance is more than twice big,ignore update stPrevBindPortFR. RtSrc:(%d / %d) Dst:(%d / %d)\n",
                             pstCur->pstChnPass->pstDevChn->pstModDev->eModuleId,
                             pstCur->pstChnPass->pstDevChn->pstModDev->u32DevId, pstCur->pstChnPass->s32PassId,
                             pstCur->pstChnPass->pstDevChn->u32ChannelId, pstCur->u32PortId, pstRtFRC->stFR.u32Num,
                             pstRtFRC->stFR.u32Den, pstCur->stDstFrmrate.u32Num, pstCur->stDstFrmrate.u32Den);
                    continue;
                }

                if (!_MI_SYS_IMPL_NeedCalcTrueFrmrate(pstCur))
                {
                    pstCur->u32BufRcParamAlloc /= pstCur->stSrcFrmrate.u32Den;
                    pstCur->u32BufRcParamAlloc *= pstRtFRC->stFR.u32Den;
                    pstCur->u32BufRcParamDispatch /= pstCur->stSrcFrmrate.u32Den;
                    pstCur->u32BufRcParamDispatch *= pstRtFRC->stFR.u32Den;
                }
            }

            pstCur->stPrevBindPortFR = pstRtFRC->stFR;
        }
    }
}

MI_S32 MI_SYS_IMPL_FrameRate_EnableDebugFRC(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv,
                                            void *pUsrData)
{
    g_stDebugFrc.eModId = -1;
    g_stDebugFrc.u32DevId = -1;
    g_stDebugFrc.u32PassId = -1;
    g_stDebugFrc.u32ChnId = -1;
    g_stDebugFrc.u32PortId = -1;
    g_stDebugFrc.u32BufType = -1;

    switch (argc)
    {
        case 8:
            if (!memcmp(argv[7], "in", 2))
            {
                g_stDebugFrc.u32BufType = 0;
            }
            else if (!memcmp(argv[7], "out", 3))
            {
                g_stDebugFrc.u32BufType = 1;
            }
        case 7:
            g_stDebugFrc.u32PortId = CamOsStrtoul((const char *)argv[6], NULL, 10);
        case 6:
            g_stDebugFrc.u32PassId = CamOsStrtoul((const char *)argv[5], NULL, 10);
        case 5:
            g_stDebugFrc.u32ChnId = CamOsStrtoul((const char *)argv[4], NULL, 10);
        case 4:
            g_stDebugFrc.u32DevId = CamOsStrtoul((const char *)argv[3], NULL, 10);
        case 3:
            g_stDebugFrc.eModId = CamOsStrtoul((const char *)argv[2], NULL, 10);
        case 2:
            if (!memcmp(argv[1], "off", 3))
            {
                g_stDebugFrc.bEnableDebugFRC = FALSE;
                handle.OnPrintOut(handle, "Switch disbable debug FRC\n");
            }
            else if (!memcmp(argv[1], "on", 2))
            {
                g_stDebugFrc.bEnableDebugFRC = TRUE;
                handle.OnPrintOut(handle, "Switch enable debug FRC, Modid:%d, Dev:%d, Chn:%d, Pass:%d, Port:%d, BufType:%d\n",
                                  g_stDebugFrc.eModId, g_stDebugFrc.u32DevId, g_stDebugFrc.u32ChnId,
                                  g_stDebugFrc.u32PassId, g_stDebugFrc.u32PortId, g_stDebugFrc.u32BufType);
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
    if (g_stDebugFrc.bEnableDebugFRC
        && g_stDebugFrc.eModId == mod
        && (g_stDebugFrc.u32DevId == dev || g_stDebugFrc.u32DevId == -1)
        && (g_stDebugFrc.u32ChnId == chn || g_stDebugFrc.u32ChnId == -1)
        && (g_stDebugFrc.u32PassId == pass || g_stDebugFrc.u32PassId == -1)
        && (g_stDebugFrc.u32PortId == port || g_stDebugFrc.u32PortId == -1)
        && (g_stDebugFrc.u32BufType == buf_type || g_stDebugFrc.u32BufType == -1))
    {
        return TRUE;
    }

    return FALSE;
}

void MI_SYS_IMPL_DebugBufInfo(struct MI_SYS_OutputPort_s *pstOutputPort, struct MI_SYS_InputPort_s *pstInputPort,
                              const MI_U8 *s8Msg)
{


















    DBG_WRN(__LINE__, "-->%s\n", s8Msg);







































































































    DBG_WRN(__LINE__, "<--\n");
}

MI_S32 MI_SYS_IMPL_DumpInputportFrcInfo(MI_SYS_DEBUG_HANDLE_t handle, void *pUsrData)
{
    MI_SYS_ModDev_t *pstModDev = (MI_SYS_ModDev_t *)pUsrData;
    MI_SYS_InputPort_t *pstInputPort;
    MI_U32 u32ChnId;
    MI_U32 u32PortId;
    MI_U32 u32PassId;

    handle.OnPrintOut(handle, "\n%7s%8s%8s%12s%12s%15s%7s%12s%12s%12s\n", "ChnId", "PassId", "PortId", "SrcFrmrate",
                      "DstFrmrate", "GetFrame/Ms", "FPS", "FinishCnt", "RewindCnt", "DropCnt");
    for (u32ChnId = 0; u32ChnId < pstModDev->u32DevChnNum; u32ChnId++)
    {
        for (u32PassId = 0; u32PassId < pstModDev->u32DevPassNum; u32PassId++)
        {
            for (u32PortId = 0; u32PortId < pstModDev->astDevPass[u32PassId].u32InputPortNum; u32PortId++)
            {
                pstInputPort = &pstModDev->astDevChn[u32ChnId].astChnPass[u32PassId].pstInputPorts[u32PortId];
                MI_SYS_BUG_ON(__LINE__, !pstInputPort);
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

                    handle.OnPrintOut(handle, "%12d%12d%12d\n", pstInputPort->u32FinishCnt, pstInputPort->u32RewindCnt,
                                      pstInputPort->u32DropCnt);
                }
            }
        }
    }

    if (g_stDebugFrc.bEnableDebugFRC)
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
                    MI_SYS_BUG_ON(__LINE__, !pstInputPort);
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
                MI_SYS_BUG_ON(__LINE__, !pstOutputPort);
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

    if (g_stDebugFrc.bEnableDebugFRC)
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
                    MI_SYS_BUG_ON(__LINE__, !pstOutputPort);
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
