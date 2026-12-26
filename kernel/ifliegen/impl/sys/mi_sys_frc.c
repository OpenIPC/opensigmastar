#include "mi_sys_internal.h"
#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "mi_print.h"
#include "mi_sys_internal_rel.h"
#include "mi_sys_inferGraph.h"
#include "mi_sys_buf_mgr.h"
#include "mi_sys_proc_fs_internal.h"
#include "mi_sys_modparam.h"
#include "mi_sys_cmdq.h"
#include "mi_sys_frc.h"
#include "mi_sys_impl.h"
#include "mi_sys_pass.h"
#include "mi_sys_local.h"
#include "sys_macros.h"

#define MI_SYS_FRMRATE_INVALID(stFrmrate)                                                              \
    (((stFrmrate).u32Den == 0xFFFFFFFF && (stFrmrate).u32Num == 0xFFFFFFFF) || (stFrmrate).u32Den == 0 \
     || (stFrmrate).u32Num == 0)
#define MI_SYS_FRMRATE_EQUAL(stA, stB) ((stA).u32Num == (stB).u32Num && (stA).u32Den == (stB).u32Den)

MI_S32 MI_SYS_FRC_ResetInputPort(MI_SYS_IMPL_InputPort_t *pstInputPort)
{
    MI_SYS_FRC_Type_e index;

    MI_SYS_BUG_ON(37, !pstInputPort);
    MI_SYS_BUG_ON(38, pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);

    for (index = E_MI_SYS_FRC_APPLY; index < E_MI_SYS_FRC_MAX; index++)
    {
        CamOsMemset(&pstInputPort->stRtFRC[index], 0, sizeof(MI_SYS_FRC_RateClac_t));
        pstInputPort->stRtFRC[index].stFR.u32Den = 1;
    }

    pstInputPort->u32GetTotalCnt        = 0;
    pstInputPort->u32GetOkCnt           = 0;
    pstInputPort->u32DropCnt            = 0;
    pstInputPort->u32DropNonSyncCnt     = 0;
    pstInputPort->u32FinishCnt          = 0;
    pstInputPort->u32RewindCnt          = 0;
    pstInputPort->u32BufRcParamDispatch = 0;
    pstInputPort->u32BufRcParamAlloc    = 0;
    pstInputPort->u64LastEnqueuePts     = 0;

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
    pstInputPort->stLastPeriodFR.u32Num = 0xFFFFFFFF;
    pstInputPort->stLastPeriodFR.u32Den = 0xFFFFFFFF;
    return MI_SUCCESS;
}

MI_S32 MI_SYS_FRC_ResetOutputPort(MI_SYS_IMPL_OutputPort_t *pstOutputPort)
{
    MI_SYS_FRC_Type_e index;

    MI_SYS_BUG_ON(79, !pstOutputPort);
    MI_SYS_BUG_ON(80, pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);

    for (index = E_MI_SYS_FRC_APPLY; index < E_MI_SYS_FRC_MAX; index++)
    {
        CamOsMemset(&pstOutputPort->stRtFRC[index], 0, sizeof(MI_SYS_FRC_RateClac_t));
        pstOutputPort->stRtFRC[index].stFR.u32Den = 1;
    }
    pstOutputPort->u32GetTotalCnt       = 0;
    pstOutputPort->u32GetOkCnt          = 0;
    pstOutputPort->u32FinishCnt         = 0;
    pstOutputPort->u32RewindCnt         = 0;
    pstOutputPort->u32GetIntoMaxCnt     = 0;
    pstOutputPort->u32GetIntoMmaLackCnt = 0;
    pstOutputPort->u32GetIntoTotalCnt   = 0;
    pstOutputPort->u32GetIntoFrcCnt     = 0;
    pstOutputPort->u32GetNonConsumeCnt  = 0;
    return MI_SUCCESS;
}

MI_S32 MI_SYS_FRC_InitInputPort(MI_SYS_IMPL_InputPort_t *pstInputPort)
{
    return MI_SYS_FRC_ResetInputPort(pstInputPort);
}

MI_S32 MI_SYS_FRC_InitOutputPort(MI_SYS_IMPL_OutputPort_t *pstOutputPort)
{
    return MI_SYS_FRC_ResetOutputPort(pstOutputPort);
}

MI_S32 MI_SYS_FRC_SetFrameRate(MI_SYS_IMPL_InputPort_t *pstInputPort, MI_U32 u32SrcFrmrate, MI_U32 u32DstFrmrate)
{
    mi_sys_FrameRate_t stSrcFrmrate;
    mi_sys_FrameRate_t stDstFrmrate;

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
    pstInputPort->stSrcFrmrate = stSrcFrmrate;
    pstInputPort->stDstFrmrate = stDstFrmrate;

    if (pstInputPort->pstDevPass && pstInputPort->pstDevPass->stPassOpsInfo.OnCusFrcChanged
        && !pstInputPort->bVirtualUserPort)
    {
        mi_sys_BindChnPort_t stChnPort;

        stChnPort.eModId   = pstInputPort->pstChnPass->pstDevChn->pstModDev->eModuleId;
        stChnPort.u8DevId  = pstInputPort->pstChnPass->pstDevChn->pstModDev->u8DevId;
        stChnPort.u16ChnId = pstInputPort->pstChnPass->pstDevChn->u16ChannelId;
        stChnPort.u8PortId = pstInputPort->u8PortId;
        stChnPort.u8PassId = pstInputPort->pstChnPass->u8PassId;
        pstInputPort->pstDevPass->stPassOpsInfo.OnCusFrcChanged(
            pstInputPort->pstChnPass->pstDevChn->pstModDev, &stChnPort, &pstInputPort->stSrcFrmrate,
            &pstInputPort->stDstFrmrate, pstInputPort->pstChnPass->pstDevChn->pstModDev->pUsrData);
    }
    return MI_SUCCESS;
}

MI_S32 MI_SYS_FRC_StopReceivedFrame(MI_SYS_IMPL_InputPort_t *pstInputPort)
{
    return MI_SYS_FRC_SetFrameRate(pstInputPort, 1, 0);
}

MI_S32 MI_SYS_FRC_StartReceivedFrame(MI_SYS_IMPL_InputPort_t *pstInputPort)
{
    MI_SYS_BUG_ON(157, !pstInputPort || pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
    return MI_SYS_FRC_SetFrameRate(pstInputPort, pstInputPort->stFrcAttr.u32SrcFrameRate,
                                   pstInputPort->stFrcAttr.u32DstFrameRate);
}

MI_S32 MI_SYS_FRC_SetFrcAttr(MI_SYS_IMPL_InputPort_t *pstInputPort, MI_SYS_ChnPortFrcAttr_t *pstFrcAttr)
{
    MI_BOOL bResetCalc = FALSE;

    MI_SYS_BUG_ON(167, !pstFrcAttr);
    MI_SYS_BUG_ON(168, !pstInputPort || pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);

    if (pstFrcAttr->eStrategy >= E_MI_SYS_FRC_STRATEGY_MAX || pstFrcAttr->eType >= E_MI_SYS_FRC_TYPE_MAX)
    {
        goto set_strategy_failed;
    }

    if (pstFrcAttr->u32SrcFrameRate == pstFrcAttr->u32DstFrameRate)
    {
        if (pstFrcAttr->eStrategy == E_MI_SYS_FRC_STRATEGY_BY_DUP)
        {
            goto set_strategy_failed;
        }
        pstFrcAttr->eStrategy = E_MI_SYS_FRC_STRATEGY_NONE;
    }
    else if (pstFrcAttr->u32SrcFrameRate == 0xFFFFFFFF && pstFrcAttr->u32DstFrameRate != 0xFFFFFFFF)
    {
        if (pstFrcAttr->eStrategy == E_MI_SYS_FRC_STRATEGY_BY_DUP)
        {
            goto set_strategy_failed;
        }
        pstFrcAttr->eStrategy = E_MI_SYS_FRC_STRATEGY_BY_PTS;
    }
    else if (pstFrcAttr->u32SrcFrameRate != 0xFFFFFFFF && pstFrcAttr->u32SrcFrameRate < pstFrcAttr->u32DstFrameRate
             && pstFrcAttr->u32DstFrameRate != 0xFFFFFFFF)
    {
        if (pstFrcAttr->eStrategy != E_MI_SYS_FRC_STRATEGY_BY_DUP
            && pstFrcAttr->eStrategy != E_MI_SYS_FRC_STRATEGY_BY_PERIOD)
        {
            goto set_strategy_failed;
        }
    }

    if (pstFrcAttr->eStrategy == E_MI_SYS_FRC_STRATEGY_BY_DUP
        && (pstFrcAttr->u32DstFrameRate == 0xFFFFFFFF
            || pstFrcAttr->u32DstFrameRate > pstFrcAttr->u32SrcFrameRate * 20))
    {
        goto set_strategy_failed;
    }
    if (pstFrcAttr->u32SrcFrameRate != 0xFFFFFFFF && pstFrcAttr->u32SrcFrameRate > pstFrcAttr->u32DstFrameRate
        && pstFrcAttr->eStrategy != E_MI_SYS_FRC_STRATEGY_BY_RATIO
        && pstFrcAttr->eStrategy != E_MI_SYS_FRC_STRATEGY_BY_PERIOD)
    {
        goto set_strategy_failed;
    }
    if ((pstInputPort->eBindType == E_MI_SYS_BIND_TYPE_REALTIME
         || pstInputPort->eBindType == E_MI_SYS_BIND_TYPE_HW_AUTOSYNC
         || pstInputPort->eBindType == E_MI_SYS_BIND_TYPE_HW_RING)
        && pstFrcAttr->eStrategy == E_MI_SYS_FRC_STRATEGY_BY_DUP)
    {
        goto set_strategy_failed;
    }

    if (pstFrcAttr->eStrategy != pstInputPort->stFrcAttr.eStrategy || pstInputPort->stFrcAttr.eType != pstFrcAttr->eType)
    {
        bResetCalc = TRUE;
    }
    CamOsMemcpy(&pstInputPort->stFrcAttr, pstFrcAttr, sizeof(MI_SYS_ChnPortFrcAttr_t));
    MI_SYS_FRC_SetFrameRate(pstInputPort, pstFrcAttr->u32SrcFrameRate, pstFrcAttr->u32DstFrameRate);
    if (bResetCalc)
    {
        MI_SYS_FRC_ResetInputPort(pstInputPort);
    }
    return MI_SUCCESS;

set_strategy_failed:
    DBG_ERR(238, "set frc strategy failed, eStrategy:%d, eType:%d, srcFrm:%d, dstFrm:%d\n", pstFrcAttr->eStrategy,
            pstFrcAttr->eType, pstFrcAttr->u32SrcFrameRate, pstFrcAttr->u32DstFrameRate);
    return MI_ERR_SYS_ILLEGAL_PARAM;
}

MI_S32 MI_SYS_FRC_GetFrcAttr(struct MI_SYS_IMPL_InputPort_s *pstInputPort, MI_SYS_ChnPortFrcAttr_t *pstFrcAttr)
{
    MI_SYS_BUG_ON(245, !pstInputPort || pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
    MI_SYS_BUG_ON(246, !pstFrcAttr);
    CamOsMemcpy(pstFrcAttr, &pstInputPort->stFrcAttr, sizeof(MI_SYS_ChnPortFrcAttr_t));
    return MI_SUCCESS;
}

static void _MI_SYS_FRC_GetTrueFrmrate(MI_SYS_IMPL_InputPort_t *pstInputPort, mi_sys_FrameRate_t **ppstSrcFrmrate,
                                       mi_sys_FrameRate_t **ppstDstFrmrate)
{
    MI_SYS_BUG_ON(255, !pstInputPort);
    if (MI_SYS_FRMRATE_INVALID(pstInputPort->stLastPeriodFR)
        || pstInputPort->stFrcAttr.eStrategy != E_MI_SYS_FRC_STRATEGY_BY_PERIOD)
    {
        *ppstSrcFrmrate = &pstInputPort->stSrcFrmrate;
        *ppstDstFrmrate = &pstInputPort->stDstFrmrate;
        MI_SYS_BUG_ON(262, !((*ppstSrcFrmrate)->u32Den));
    }
    else
    {
        *ppstSrcFrmrate = &pstInputPort->stLastPeriodFR;
        *ppstDstFrmrate = &pstInputPort->stDstFrmrate;

    }
    MI_SYS_BUG_ON(270, !((*ppstDstFrmrate)->u32Den));
}

MI_S32 MI_SYS_FRC_RcAcceptBufDispatch(struct MI_SYS_IMPL_InputPort_s *pstInputPort)
{
    MI_S32              s32BufNum = 1;
    mi_sys_FrameRate_t *pstSrcFrmrate;
    mi_sys_FrameRate_t *pstDstFrmrate;
    MI_U32              u32SrcFrameCnt, u32DstFrameCnt;

    MI_SYS_BUG_ON(280, !pstInputPort);
    MI_SYS_BUG_ON(281, pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
    DBG_INFO(283, "pstCurInputPort:%px 0x%x\n", pstInputPort, pstInputPort->u32MagicNumber);
    if (!MI_SYS_PASS_IsInputPortEnabled(pstInputPort))
    {
        return 0;
    }
    if (pstInputPort->bDisableFrc)
    {
        goto DISPATCH_OK;
    }

    _MI_SYS_FRC_GetTrueFrmrate(pstInputPort, &pstSrcFrmrate, &pstDstFrmrate);
    u32SrcFrameCnt = pstSrcFrmrate->u32Num * pstDstFrmrate->u32Den;
    u32DstFrameCnt = pstSrcFrmrate->u32Den * pstDstFrmrate->u32Num;
    if (!pstInputPort->u32GetTotalCnt)
    {
        pstInputPort->u32BufRcParamDispatch = pstSrcFrmrate->u32Num * pstDstFrmrate->u32Den;
    }

    switch (pstInputPort->stFrcAttr.eStrategy)
    {
        case E_MI_SYS_FRC_STRATEGY_NONE:
        case E_MI_SYS_FRC_STRATEGY_BY_PTS:
            break;
        case E_MI_SYS_FRC_STRATEGY_BY_RATIO:
        case E_MI_SYS_FRC_STRATEGY_BY_PERIOD:
            if (pstInputPort->u32BufRcParamDispatch >= u32SrcFrameCnt)
            {
                pstInputPort->u32BufRcParamDispatch -= u32SrcFrameCnt;
                break;
            }
            pstInputPort->u32GetTotalCnt++;
            return 0;
        case E_MI_SYS_FRC_STRATEGY_BY_DUP:
            s32BufNum = u32DstFrameCnt / u32SrcFrameCnt
                        + (pstInputPort->u32BufRcParamDispatch <= u32DstFrameCnt % u32SrcFrameCnt ? 1 : 0);
            break;
        default:
            DBG_ERR(328, "eStrategy:%d", pstInputPort->stFrcAttr.eStrategy);
            pstInputPort->u32GetTotalCnt++;
            return 0;
    }

DISPATCH_OK:
    pstInputPort->u32GetTotalCnt += s32BufNum;
    pstInputPort->u32GetOkCnt += s32BufNum;
    return s32BufNum;
}

void MI_SYS_FRC_StepRcBufDispatch(struct MI_SYS_IMPL_InputPort_s *pstInputPort)
{
    mi_sys_FrameRate_t *pstSrcFrmrate;
    mi_sys_FrameRate_t *pstDstFrmrate;

    MI_SYS_BUG_ON(346, !pstInputPort);
    MI_SYS_BUG_ON(347, pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
    if (!MI_SYS_PASS_IsInputPortEnabled(pstInputPort))
    {
        return;
    }
    if (pstInputPort->bDisableFrc)
    {
        return;
    }
    _MI_SYS_FRC_GetTrueFrmrate(pstInputPort, &pstSrcFrmrate, &pstDstFrmrate);
    switch (pstInputPort->stFrcAttr.eStrategy)
    {
        case E_MI_SYS_FRC_STRATEGY_NONE:
        case E_MI_SYS_FRC_STRATEGY_BY_PTS:
            break;
        case E_MI_SYS_FRC_STRATEGY_BY_RATIO:
        case E_MI_SYS_FRC_STRATEGY_BY_PERIOD:
            pstInputPort->u32BufRcParamDispatch += pstDstFrmrate->u32Num * pstSrcFrmrate->u32Den;
            break;
        case E_MI_SYS_FRC_STRATEGY_BY_DUP:
            pstInputPort->u32BufRcParamDispatch--;
            if (pstInputPort->u32BufRcParamDispatch == 0)
            {
                pstInputPort->u32BufRcParamDispatch = pstSrcFrmrate->u32Num;
            }
            break;
        default:
            DBG_ERR(380, "eStrategy:%d", pstInputPort->stFrcAttr.eStrategy);
            break;
    }
}

static void _MI_SYS_FRC_RevertRcBufAlloc(struct MI_SYS_IMPL_InputPort_s *pstInputPort)
{
    mi_sys_FrameRate_t *pstSrcFrmrate;
    mi_sys_FrameRate_t *pstDstFrmrate;

    MI_SYS_BUG_ON(390, !pstInputPort);
    MI_SYS_BUG_ON(391, pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
    if (!MI_SYS_PASS_IsInputPortEnabled(pstInputPort))
    {
        return;
    }
    if (MI_SYS_FRMRATE_EQUAL(pstInputPort->stSrcFrmrate, pstInputPort->stDstFrmrate))
    {
        return;
    }
    if (pstInputPort->bDisableFrc)
    {
        return;
    }
    if (pstInputPort->u32BufRcParamAlloc == 0xFFFFFFFF)
    {
        return;
    }
    _MI_SYS_FRC_GetTrueFrmrate(pstInputPort, &pstSrcFrmrate, &pstDstFrmrate);
    pstInputPort->u32BufRcParamAlloc += pstSrcFrmrate->u32Num * pstDstFrmrate->u32Den;
}

MI_BOOL MI_SYS_FRC_RcAcceptBufAlloc(struct MI_SYS_IMPL_InputPort_s *pstInputPort)
{
    mi_sys_FrameRate_t *pstSrcFrmrate;
    mi_sys_FrameRate_t *pstDstFrmrate;

    MI_SYS_BUG_ON(420, !pstInputPort);
    MI_SYS_BUG_ON(421, pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
    DBG_INFO(423, "pstCurInputPort:%px 0x%x\n", pstInputPort, pstInputPort->u32MagicNumber);
    if (!MI_SYS_PASS_IsInputPortEnabled(pstInputPort))
    {
        return FALSE;
    }
    if (pstInputPort->bDisableFrc)
    {
        return TRUE;
    }

    _MI_SYS_FRC_GetTrueFrmrate(pstInputPort, &pstSrcFrmrate, &pstDstFrmrate);
    switch (pstInputPort->stFrcAttr.eStrategy)
    {
        case E_MI_SYS_FRC_STRATEGY_NONE:
        case E_MI_SYS_FRC_STRATEGY_BY_DUP:
            break;
        case E_MI_SYS_FRC_STRATEGY_BY_RATIO:
        case E_MI_SYS_FRC_STRATEGY_BY_PERIOD:
            if (pstInputPort->u32GetTotalCnt == 0)
            {
                return TRUE;
            }
            if (pstInputPort->u32BufRcParamAlloc >= pstSrcFrmrate->u32Num * pstDstFrmrate->u32Den)
            {
                pstInputPort->u32BufRcParamAlloc -= pstSrcFrmrate->u32Num * pstDstFrmrate->u32Den;
                return TRUE;
            }
            return FALSE;
        case E_MI_SYS_FRC_STRATEGY_BY_PTS:
        {
            MI_U64                    u64CurTimeStamp;
            MI_U64                    u64LastTimeStamp;
            MI_U32                    u32TimeDiffMs;
            MI_U32                    u32TimeTargetMs;
            MI_SYS_FRC_RateClac_t *   pstRtFRC;
            MI_SYS_IMPL_OutputPort_t *pstOutputPort;

            if (pstInputPort->pstDevPass && pstInputPort->pstDevPass->stPassOpsInfo.OnCusFrcChanged)
            {
                return TRUE;
            }

            pstOutputPort = pstInputPort->pstBindPeerOutputPort;
            MI_SYS_BUG_ON(470, !pstOutputPort);

            pstRtFRC         = &pstOutputPort->stRtFRC[E_MI_SYS_FRC_APPLY];
            u64LastTimeStamp = pstRtFRC->u64LastTimeStamp;
            if (u64LastTimeStamp == 0)
            {
                pstRtFRC->u64LastTimeStamp                      = _mi_sys_GetBootTimeInNs();
                pstRtFRC->u32SurplusTimeDiffMs                  = 0;
                pstInputPort->pstBindPeerOutputPort->bForeAlloc = FALSE;
                return TRUE;
            }

            if (!pstInputPort->stDstFrmrate.u32Num)
            {
                return FALSE;
            }
            u64CurTimeStamp = _mi_sys_GetBootTimeInNs();
            u32TimeTargetMs = 1000 * pstInputPort->stDstFrmrate.u32Den / pstInputPort->stDstFrmrate.u32Num;
            u32TimeDiffMs   = CamOsMathDivU64(u64CurTimeStamp - pstRtFRC->u64LastTimeStamp, 1000000, NULL);
            u32TimeDiffMs += pstRtFRC->u32SurplusTimeDiffMs;
            if (u32TimeDiffMs < u32TimeTargetMs && !pstInputPort->pstBindPeerOutputPort->bForeAlloc)
            {
                return FALSE;
            }
            if (u32TimeDiffMs == u32TimeTargetMs)
            {
                pstRtFRC->u32SurplusTimeDiffMs = 0;
            }
            else
            {
                pstRtFRC->u32SurplusTimeDiffMs = (u32TimeDiffMs - u32TimeTargetMs) % u32TimeTargetMs;
            }
            pstInputPort->pstBindPeerOutputPort->bForeAlloc = FALSE;
            pstRtFRC->u64LastTimeStamp                      = u64CurTimeStamp;
            break;
        }
        default:
            DBG_ERR(507, "eStrategy:%d", pstInputPort->stFrcAttr.eStrategy);
            return FALSE;
    }
    return TRUE;
}

void MI_SYS_FRC_StepRcBufAlloc(struct MI_SYS_IMPL_InputPort_s *pstInputPort)
{
    mi_sys_FrameRate_t *pstSrcFrmrate;
    mi_sys_FrameRate_t *pstDstFrmrate;

    MI_SYS_BUG_ON(518, !pstInputPort);
    MI_SYS_BUG_ON(519, pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
    if (!MI_SYS_PASS_IsInputPortEnabled(pstInputPort))
    {
        return;
    }
    if (pstInputPort->bDisableFrc)
    {
        return;
    }
    switch (pstInputPort->stFrcAttr.eStrategy)
    {
        case E_MI_SYS_FRC_STRATEGY_NONE:
        case E_MI_SYS_FRC_STRATEGY_BY_PTS:
        case E_MI_SYS_FRC_STRATEGY_BY_DUP:
            break;
        case E_MI_SYS_FRC_STRATEGY_BY_RATIO:
        case E_MI_SYS_FRC_STRATEGY_BY_PERIOD:
            _MI_SYS_FRC_GetTrueFrmrate(pstInputPort, &pstSrcFrmrate, &pstDstFrmrate);
            pstInputPort->u32BufRcParamAlloc += pstDstFrmrate->u32Num * pstSrcFrmrate->u32Den;
            break;
        default:
            DBG_ERR(545, "eStrategy:%d", pstInputPort->stFrcAttr.eStrategy);
            break;
    }
}

static void _MI_SYS_FRC_NotifyIfFrameRateChange(MI_SYS_FRC_RateClac_t *    pstRtFRC,
                                                       struct MI_SYS_IMPL_InputPort_s * pstInputPort,
                                                       struct MI_SYS_IMPL_OutputPort_s *pstOutputPort)
{
    mi_sys_BindChnPort_t stChnPort;

    CamOsMemset(&stChnPort, 0, sizeof(stChnPort));
    if (pstInputPort && !pstInputPort->bVirtualUserPort)
    {
        MI_SYS_BUG_ON(560, pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
        stChnPort.eModId    = pstInputPort->pstChnPass->pstDevChn->pstModDev->eModuleId;
        stChnPort.u8DevId  = pstInputPort->pstChnPass->pstDevChn->pstModDev->u8DevId;
        stChnPort.u16ChnId  = pstInputPort->pstChnPass->pstDevChn->u16ChannelId;
        stChnPort.u8PortId = pstInputPort->u8PortId;
        stChnPort.u8PassId = pstInputPort->pstChnPass->u8PassId;
        if (pstInputPort->pstDevPass->stPassOpsInfo.OnInputPortFrcChanged
            && pstRtFRC == &pstInputPort->stRtFRC[E_MI_SYS_FRC_OBTAIN])
        {
            pstInputPort->pstDevPass->stPassOpsInfo.OnInputPortFrcChanged(
                pstInputPort->pstChnPass->pstDevChn->pstModDev, &stChnPort, &pstRtFRC->stFR);
        }
        DBG_INFO(575, "%s:(%d, %d, %d, %d,%d) stFR(%d / %d)\n", "stChnInputPort", stChnPort.eModId, stChnPort.u8DevId,
                 stChnPort.u16ChnId, stChnPort.u8PortId, stChnPort.u8PassId, pstRtFRC->stFR.u32Num,
                 pstRtFRC->stFR.u32Den);
    }
    if (pstOutputPort)
    {
        MI_SYS_BUG_ON(582, pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);
        stChnPort.eModId    = pstOutputPort->pstChnPass->pstDevChn->pstModDev->eModuleId;
        stChnPort.u8DevId  = pstOutputPort->pstChnPass->pstDevChn->pstModDev->u8DevId;
        stChnPort.u16ChnId  = pstOutputPort->pstChnPass->pstDevChn->u16ChannelId;
        stChnPort.u8PortId = pstOutputPort->u8PortId;
        stChnPort.u8PassId = pstOutputPort->pstChnPass->u8PassId;
        if (pstOutputPort->pstDevPass->stPassOpsInfo.OnOutputPortFrcChanged
            && pstRtFRC == &pstOutputPort->stRtFRC[E_MI_SYS_FRC_OBTAIN])
        {
            pstOutputPort->pstDevPass->stPassOpsInfo.OnOutputPortFrcChanged(
                pstOutputPort->pstChnPass->pstDevChn->pstModDev, &stChnPort, &pstRtFRC->stFR);
        }
        DBG_INFO(597, "%s:(%d, %d, %d, %d,%d) stFR(%d / %d)\n", "stChnOutputPort", stChnPort.eModId, stChnPort.u8DevId,
                 stChnPort.u16ChnId, stChnPort.u8PortId, stChnPort.u8PassId, pstRtFRC->stFR.u32Num,
                 pstRtFRC->stFR.u32Den);
    }
}

static MI_BOOL _MI_SYS_FRC_CalcFrameRate(MI_SYS_FRC_RateClac_t *pstRtFRC, struct MI_SYS_IMPL_InputPort_s *pstInputPort,
                                                struct MI_SYS_IMPL_OutputPort_s *pstOutputPort)
{
    MI_U64  u64CurTimeStamp;
    MI_U32  u32TimeDiffMs;
    MI_BOOL bRefresh = FALSE;

    MI_SYS_BUG_ON(613, !pstRtFRC);
    MI_SYS_BUG_ON(614, pstInputPort && pstOutputPort);
    MI_SYS_BUG_ON(615, !pstInputPort && !pstOutputPort);

    if (!pstRtFRC->u64LastJiffies || !pstRtFRC->u64TimeStamp)
    {
        pstRtFRC->u64LastJiffies     = CamOsGetJiffies();
        pstRtFRC->u64TimeStamp     = _mi_sys_GetBootTimeInNs();
        pstRtFRC->u64RefreshJitter = 0;
    }
    else if (CamOsJiffiesDiff(pstRtFRC->u64LastJiffies, CamOsGetJiffies()) > CamOsGetHz())
    {
        MI_U32 u32FrmCnt = pstRtFRC->u32CurFrmCnt;
        MI_U64 u64DivMod = 0;
        MI_U8  u8JitterMs;

        pstRtFRC->u32CurFrmCnt = 0;
        u64CurTimeStamp        = _mi_sys_GetBootTimeInNs();
        u32TimeDiffMs = CamOsMathDivU64(u64CurTimeStamp - pstRtFRC->u64TimeStamp, 1000000, &u64DivMod);
        pstRtFRC->u64RefreshJitter += u64DivMod;
        u8JitterMs = pstRtFRC->u64RefreshJitter / 1000000;
        pstRtFRC->u64TimeStamp = u64CurTimeStamp;
        u32TimeDiffMs += u8JitterMs;
        pstRtFRC->u64RefreshJitter -= u8JitterMs * 1000000;
        pstRtFRC->stFR.u32Num = u32FrmCnt * 1000;
        pstRtFRC->stFR.u32Den = u32TimeDiffMs ? u32TimeDiffMs : 1000;
        pstRtFRC->u64LastJiffies = CamOsGetJiffies();
        _MI_SYS_FRC_NotifyIfFrameRateChange(pstRtFRC, pstInputPort, pstOutputPort);
        bRefresh = TRUE;
    }

    pstRtFRC->u32CurFrmCnt++;
    return bRefresh;
}

static void _MI_SYS_FRC_UpdateLastPeriodFR(MI_SYS_IMPL_InputPort_t *pstInputPort, MI_SYS_FRC_RateClac_t *pstRtFRC)
{
    if (MI_SYS_FRMRATE_EQUAL(pstInputPort->stSrcFrmrate, pstInputPort->stDstFrmrate))
    {
        return;
    }
    if (MI_SYS_FRMRATE_INVALID(pstInputPort->stLastPeriodFR)
        && pstInputPort->stFrcAttr.eStrategy == E_MI_SYS_FRC_STRATEGY_BY_PERIOD)
    {
        pstInputPort->u32BufRcParamAlloc /= pstInputPort->stSrcFrmrate.u32Den;
        pstInputPort->u32BufRcParamAlloc *= pstRtFRC->stFR.u32Den;
        pstInputPort->u32BufRcParamDispatch /= pstInputPort->stSrcFrmrate.u32Den;
        pstInputPort->u32BufRcParamDispatch *= pstRtFRC->stFR.u32Den;
    }
    pstInputPort->stLastPeriodFR = pstRtFRC->stFR;
}

void MI_SYS_FRC_CalcInputPortFrameRate(struct MI_SYS_IMPL_InputPort_s *pstInputPort, MI_SYS_FRC_Type_e index)
{
    MI_SYS_FRC_RateClac_t *pstRtFRC;
    MI_BOOL                bRefresh;

    MI_SYS_BUG_ON(686, !pstInputPort);
    MI_SYS_BUG_ON(687, pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);

    pstRtFRC = &pstInputPort->stRtFRC[index % E_MI_SYS_FRC_MAX];
    bRefresh = _MI_SYS_FRC_CalcFrameRate(pstRtFRC, pstInputPort, NULL);
    if (pstInputPort->stFrcAttr.eType == E_MI_SYS_FRC_TYPE_USERINJECT && bRefresh && index == E_MI_SYS_FRC_APPLY)
    {
        if (pstInputPort->pstBindPeerOutputPort)
        {
            DBG_ERR(700, "stFrcAttr.eType conflict InputPort MOD%d, DEV%d, PASS%d, CHN%d, PORT%d\n",
                    pstInputPort->pstChnPass->pstDevChn->pstModDev->eModuleId,
                    pstInputPort->pstChnPass->pstDevChn->pstModDev->u8DevId, pstInputPort->pstChnPass->u8PassId,
                    pstInputPort->pstChnPass->pstDevChn->u16ChannelId, pstInputPort->u8PortId);
            return;
        }
        _MI_SYS_FRC_UpdateLastPeriodFR(pstInputPort, pstRtFRC);
    }
}

void MI_SYS_FRC_CalcOutputPortFrameRate(struct MI_SYS_IMPL_OutputPort_s *pstOutputPort, MI_SYS_FRC_Type_e index)
{
    MI_SYS_FRC_RateClac_t * pstRtFRC;
    MI_SYS_IMPL_InputPort_t *    pstCur;
    MI_BOOL                 bRefresh;
    struct CamOsListHead_t *pos;

    MI_SYS_BUG_ON(719, !pstOutputPort);
    MI_SYS_BUG_ON(720, pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);

    pstRtFRC = &pstOutputPort->stRtFRC[index % E_MI_SYS_FRC_MAX];
    bRefresh = _MI_SYS_FRC_CalcFrameRate(pstRtFRC, NULL, pstOutputPort);
    if (index == E_MI_SYS_FRC_OBTAIN)
    {
        pstOutputPort->u32GetOkCnt++;
    }

    if (bRefresh && index == E_MI_SYS_FRC_APPLY)
    {
        CAM_OS_LIST_FOR_EACH(pos, &pstOutputPort->stBindPeerInputPortList)
        {
            pstCur = CAM_OS_CONTAINER_OF(pos, MI_SYS_IMPL_InputPort_t, stBindRelationShipList);
            if (!MI_SYS_PASS_IsInputPortEnabled(pstCur))
            {
                continue;
            }
            if (pstCur->stFrcAttr.eType == E_MI_SYS_FRC_TYPE_PIPELINE)
            {
                _MI_SYS_FRC_UpdateLastPeriodFR(pstCur, pstRtFRC);
            }
        }
        if (pstOutputPort->pstUserPort && pstOutputPort->pstUserPort->stFrcAttr.eType == E_MI_SYS_FRC_TYPE_PIPELINE)
        {
            _MI_SYS_FRC_UpdateLastPeriodFR(pstOutputPort->pstUserPort, pstRtFRC);
        }
    }
}

void MI_SYS_FRC_RevertOutputPortFrameRate(struct MI_SYS_IMPL_OutputPort_s *pstOutputPort, MI_SYS_FRC_Type_e index)
{
    MI_SYS_FRC_RateClac_t * pstRtFRC;
    struct CamOsListHead_t *pos;

    MI_SYS_BUG_ON(762, !pstOutputPort);
    MI_SYS_BUG_ON(763, pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);

    pstRtFRC = &pstOutputPort->stRtFRC[index % E_MI_SYS_FRC_MAX];
    MI_SYS_BUG_ON(766, !pstRtFRC);

    CamOsTsemDown(&pstOutputPort->pstBindedInputListSemlock);
    CAM_OS_LIST_FOR_EACH(pos, &pstOutputPort->stBindPeerInputPortList)
    {
        MI_SYS_IMPL_InputPort_t *pstCurInputPort =
            CAM_OS_CONTAINER_OF(pos, MI_SYS_IMPL_InputPort_t, stBindRelationShipList);
        _MI_SYS_FRC_RevertRcBufAlloc(pstCurInputPort);
    }
    CamOsTsemUp(&pstOutputPort->pstBindedInputListSemlock);
    if (pstRtFRC->u32CurFrmCnt)
    {
        pstRtFRC->u32CurFrmCnt--;
    }
}
