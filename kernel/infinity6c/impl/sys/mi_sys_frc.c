#include <linux/kernel.h>
#include <linux/string.h>

#include "../../interface/include/sys/mi_sys_internal.h"
#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "../../mhal/include/common/mhal_common.h"
#include "../../mhal/include/common/mhal_cmdq.h"
#include "../../interface/include/internal/kernel/mi_print.h"
#include "../../interface/include/sys/mi_sys_internal_rel.h"
#include "mi_sys_buf_mgr.h"
#include "../../interface/include/sys/mi_sys_proc_fs_internal.h"
#include "mi_sys_inferGraph.h"
#include "mi_sys_modparam.h"
#include "mi_sys_cmdq.h"
#include "mi_sys_frc.h"
#include "../../interface/include/sys/mi_sys_impl.h"
#include "mi_sys_common.h"

#define MI_SYS_FRMRATE_INVALID(stFrmrate)                                                              \
    (((stFrmrate).u32Den == 0xFFFFFFFF && (stFrmrate).u32Num == 0xFFFFFFFF) || (stFrmrate).u32Den == 0 \
     || (stFrmrate).u32Num == 0)
#define MI_SYS_FRMRATE_EQUAL(stA, stB) ((stA).u32Num == (stB).u32Num && (stA).u32Den == (stB).u32Den)

inline MI_S32 MI_SYS_Frc_ResetInputPort(MI_SYS_InputPort_t *pstInputPort);
inline MI_S32 MI_SYS_Frc_ResetOutputPort(MI_SYS_OutputPort_t *pstOutputPort);

static inline MI_BOOL _MI_SYS_Frc_IsInputPortEnabled(MI_SYS_InputPort_t *pstInputPort)
{
    MI_SYS_BUG_ON(49, !pstInputPort);
    if (pstInputPort->bVirtualUserPort)
    {
        return pstInputPort->bPortEnable && pstInputPort->pstBindPeerOutputPort->pstChnPass->pstDevChn->bChnEnable
               && pstInputPort->pstBindPeerOutputPort->bPortEnable;
    }
    MI_SYS_BUG_ON(49, !pstInputPort->pstChnPass || !pstInputPort->pstChnPass->pstDevChn);
    return pstInputPort->pstChnPass->pstDevChn->bChnEnable && pstInputPort->bPortEnable;
}

inline MI_S32 MI_SYS_Frc_ResetInputPort(MI_SYS_InputPort_t *pstInputPort)
{
    MI_SYS_FRC_TYPE_e index;
    MI_S32            s32SrcTmp;
    MI_S32            s32DstTmp;

    MI_SYS_BUG_ON(62, !pstInputPort);
    MI_SYS_BUG_ON(63, pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);

    for (index = E_MI_SYS_FRC_APPLY; index < E_MI_SYS_FRC_MAX; index++)
    {
        memset(&pstInputPort->stRtFRC[index], 0, sizeof(MI_SYS_Frc_RateClac_t));
        pstInputPort->stRtFRC[index].stFR.u32Den = 1;
    }

    pstInputPort->u32GetTotalCnt        = 0;
    pstInputPort->u32GetOkCnt           = 0;
    pstInputPort->u32FinishCnt          = 0;
    pstInputPort->u32RewindCnt          = 0;
    pstInputPort->u32BufRcParamDispatch = 0;

    s32SrcTmp = (pstInputPort->stSrcFrmrate.u32Den << 16) | pstInputPort->stSrcFrmrate.u32Num;
    s32DstTmp = (pstInputPort->stDstFrmrate.u32Den << 16) | pstInputPort->stDstFrmrate.u32Num;
    if (s32SrcTmp == -1 && s32DstTmp != -1)
    {
        pstInputPort->u32BufRcParamAlloc = 0xFFFFFFFF;
    }
    else
    {
        pstInputPort->u32BufRcParamAlloc = 0;
    }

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

inline MI_S32 MI_SYS_Frc_ResetOutputPort(MI_SYS_OutputPort_t *pstOutputPort)
{
    MI_SYS_FRC_TYPE_e index;

    MI_SYS_BUG_ON(111, !pstOutputPort);
    MI_SYS_BUG_ON(112, pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);

    for (index = E_MI_SYS_FRC_APPLY; index < E_MI_SYS_FRC_MAX; index++)
    {
        memset(&pstOutputPort->stRtFRC[index], 0, sizeof(MI_SYS_Frc_RateClac_t));
        pstOutputPort->stRtFRC[index].stFR.u32Den = 1;
    }
    pstOutputPort->u32GetTotalCnt = 0;
    pstOutputPort->u32GetOkCnt    = 0;
    pstOutputPort->u32FinishCnt   = 0;
    pstOutputPort->u32RewindCnt   = 0;
    return MI_SUCCESS;
}

MI_S32 MI_SYS_Frc_InitInputPort(MI_SYS_InputPort_t *pstInputPort)
{
    return MI_SYS_Frc_ResetInputPort(pstInputPort);
}

MI_S32 MI_SYS_Frc_InitOutputPort(MI_SYS_OutputPort_t *pstOutputPort)
{
    return MI_SYS_Frc_ResetOutputPort(pstOutputPort);
}

MI_S32 MI_SYS_Frc_SetFrameRate(MI_SYS_InputPort_t *pstInputPort, MI_U32 u32SrcFrmrate, MI_U32 u32DstFrmrate)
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

    if (pstInputPort->pstDevPass && pstInputPort->pstDevPass->stPassOpsInfo.OnCusFrcChanged)
    {
        mi_sys_BindChnPort_t stChnPort;

        stChnPort.eModId    = pstInputPort->pstChnPass->pstDevChn->pstModDev->eModuleId;
        stChnPort.u32DevId  = pstInputPort->pstChnPass->pstDevChn->pstModDev->u32DevId;
        stChnPort.u32ChnId  = pstInputPort->pstChnPass->pstDevChn->u32ChannelId;
        stChnPort.u32PortId = pstInputPort->u32PortId;
        stChnPort.u32PassId = pstInputPort->pstChnPass->s32PassId;
        pstInputPort->pstDevPass->stPassOpsInfo.OnCusFrcChanged(
            pstInputPort->pstChnPass->pstDevChn->pstModDev, &stChnPort, &pstInputPort->stSrcFrmrate,
            &pstInputPort->stDstFrmrate, pstInputPort->pstChnPass->pstDevChn->pstModDev->pUsrData);
    }

    if (u32SrcFrmrate == 0xFFFFFFFF && u32DstFrmrate != 0xFFFFFFFF)
    {
        pstInputPort->u32BufRcParamAlloc = 0xFFFFFFFF;
    }
    return MI_SUCCESS;
}

MI_S32 MI_SYS_Frc_StopReceivedFrame(MI_SYS_InputPort_t *pstInputPort)
{
    return MI_SYS_Frc_SetFrameRate(pstInputPort, 1, 0);
}

MI_S32 MI_SYS_Frc_StartReceivedFrame(MI_SYS_InputPort_t *pstInputPort)
{
    MI_SYS_BUG_ON(189, !pstInputPort || pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
    return MI_SYS_Frc_SetFrameRate(pstInputPort, pstInputPort->stFrcAttr.u32SrcFrameRate,
                                   pstInputPort->stFrcAttr.u32DstFrameRate);
}

MI_S32 MI_SYS_Frc_SetFrcAttr(MI_SYS_InputPort_t *pstInputPort, MI_SYS_ChnPortFrcAttr_t *pstFrcAttr)
{
    MI_BOOL bResetCalc = FALSE;

    MI_SYS_BUG_ON(199, !pstFrcAttr);
    MI_SYS_BUG_ON(200, !pstInputPort || pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);

    if (pstFrcAttr->eStrategy >= E_MI_SYS_FRC_STRATEGY_MAX)
    {
        DBG_ERR(212, "Unkown pstFrcAttr->eStrategy:%d!\n", pstFrcAttr->eStrategy);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    if (pstFrcAttr->eType >= E_MI_SYS_FRC_TYPE_MAX)
    {
        DBG_ERR(226, "Unkown pstFrcAttr->eType:%d!\n", pstFrcAttr->eType);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }

    if (pstFrcAttr->eType != pstInputPort->stFrcAttr.eType || pstFrcAttr->eStrategy != pstInputPort->stFrcAttr.eStrategy)
    {
        bResetCalc = TRUE;
    }
    pstInputPort->stFrcAttr = *pstFrcAttr;
    MI_SYS_Frc_SetFrameRate(pstInputPort, pstFrcAttr->u32SrcFrameRate, pstFrcAttr->u32DstFrameRate);
    if (bResetCalc)
    {
        MI_SYS_Frc_ResetInputPort(pstInputPort);
    }
    return MI_SUCCESS;
}

MI_S32 MI_SYS_Frc_GetFrcAttr(struct MI_SYS_InputPort_s *pstInputPort, MI_SYS_ChnPortFrcAttr_t *pstFrcAttr)
{
    MI_SYS_BUG_ON(243, !pstInputPort || pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
    MI_SYS_BUG_ON(244, !pstFrcAttr);
    *pstFrcAttr = pstInputPort->stFrcAttr;
    return MI_SUCCESS;
}

static inline void _MI_SYS_Frc_GetTrueFrmrate(MI_SYS_InputPort_t *pstInputPort, mi_sys_FrameRate_t **ppstSrcFrmrate,
                                              mi_sys_FrameRate_t **ppstDstFrmrate)
{
    if (MI_SYS_FRMRATE_INVALID(pstInputPort->stLastPeriodFR) || pstInputPort->u32BufRcParamAlloc == 0xFFFFFFFF
        || pstInputPort->stFrcAttr.eStrategy == E_MI_SYS_FRC_STRATEGY_BY_RATIO)
    {
        *ppstSrcFrmrate = &pstInputPort->stSrcFrmrate;
        *ppstDstFrmrate = &pstInputPort->stDstFrmrate;
        MI_SYS_BUG_ON(261, !((*ppstSrcFrmrate)->u32Den));
    }
    else
    {
        *ppstSrcFrmrate = &pstInputPort->stLastPeriodFR;
        *ppstDstFrmrate = &pstInputPort->stDstFrmrate;
        MI_SYS_BUG_ON(267, !((*ppstSrcFrmrate)->u32Den));
    }
    MI_SYS_BUG_ON(270, !((*ppstDstFrmrate)->u32Den));
}

MI_BOOL MI_SYS_Frc_RcAcceptBufDispatch(struct MI_SYS_InputPort_s *pstInputPort)
{
    mi_sys_FrameRate_t *pstSrcFrmrate;
    mi_sys_FrameRate_t *pstDstFrmrate;

    MI_SYS_BUG_ON(279, !pstInputPort);
    MI_SYS_BUG_ON(280, pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
    if (!_MI_SYS_Frc_IsInputPortEnabled(pstInputPort))
    {
        return FALSE;
    }

    if (pstInputPort->u32GetTotalCnt == 0)
    {
        goto DISPATCH_OK;
    }
    if (MI_SYS_FRMRATE_EQUAL(pstInputPort->stSrcFrmrate, pstInputPort->stDstFrmrate))
    {
        goto DISPATCH_OK;
    }

    _MI_SYS_Frc_GetTrueFrmrate(pstInputPort, &pstSrcFrmrate, &pstDstFrmrate);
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
    return TRUE;
}

void MI_SYS_Frc_StepRcBufDispatch(struct MI_SYS_InputPort_s *pstInputPort)
{
    mi_sys_FrameRate_t *pstSrcFrmrate;
    mi_sys_FrameRate_t *pstDstFrmrate;

    MI_SYS_BUG_ON(338, !pstInputPort);
    MI_SYS_BUG_ON(339, pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
    if (!_MI_SYS_Frc_IsInputPortEnabled(pstInputPort))
    {
        return;
    }
    if (MI_SYS_FRMRATE_EQUAL(pstInputPort->stSrcFrmrate, pstInputPort->stDstFrmrate))
    {
        return;
    }
    if (pstInputPort->u32BufRcParamAlloc == 0xFFFFFFFF)
    {
        return;
    }
    _MI_SYS_Frc_GetTrueFrmrate(pstInputPort, &pstSrcFrmrate, &pstDstFrmrate);
    pstInputPort->u32BufRcParamDispatch += pstSrcFrmrate->u32Den * pstDstFrmrate->u32Num;
}

MI_BOOL MI_SYS_Frc_RcAcceptBufAlloc(struct MI_SYS_InputPort_s *pstInputPort)
{
    mi_sys_FrameRate_t *pstSrcFrmrate;
    mi_sys_FrameRate_t *pstDstFrmrate;

    MI_SYS_BUG_ON(368, !pstInputPort);
    MI_SYS_BUG_ON(369, pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
    if (!_MI_SYS_Frc_IsInputPortEnabled(pstInputPort))
    {
        return FALSE;
    }

    if (pstInputPort->u32BufRcParamAlloc != 0xFFFFFFFF)
    {
        if (pstInputPort->u32GetTotalCnt == 0)
        {
            return TRUE;
        }
        if (MI_SYS_FRMRATE_EQUAL(pstInputPort->stSrcFrmrate, pstInputPort->stDstFrmrate))
        {
            return TRUE;
        }
        _MI_SYS_Frc_GetTrueFrmrate(pstInputPort, &pstSrcFrmrate, &pstDstFrmrate);
        if (pstInputPort->u32BufRcParamAlloc >= pstSrcFrmrate->u32Num * pstDstFrmrate->u32Den)
        {
            pstInputPort->u32BufRcParamAlloc -= pstSrcFrmrate->u32Num * pstDstFrmrate->u32Den;
            return TRUE;
        }
        return FALSE;
    }
    else
    {
        MI_U64                 u64CurTimeStamp;
        MI_U64                 u64LastTimeStamp;
        MI_U32                 u32TimeDiffMs;
        MI_U32                 u32TimeTargetMs;
        MI_SYS_Frc_RateClac_t *pstRtFRC;
        MI_SYS_OutputPort_t *  pstOutputPort;

        if (pstInputPort->pstDevPass && pstInputPort->pstDevPass->stPassOpsInfo.OnCusFrcChanged)
        {
            return TRUE;
        }

        pstOutputPort = pstInputPort->pstBindPeerOutputPort;
        MI_SYS_BUG_ON(412, !pstOutputPort);

        pstRtFRC         = &pstOutputPort->stRtFRC[E_MI_SYS_FRC_APPLY];
        u64LastTimeStamp = pstRtFRC->u64LastTimeStamp;
        if (u64LastTimeStamp == 0)
        {
            pstRtFRC->u64LastTimeStamp                      = mi_sys_get_boot_time_in_ns();
            pstRtFRC->u32SurplusTimeDiffMs                  = 0;
            pstInputPort->pstBindPeerOutputPort->bForeAlloc = FALSE;
            return TRUE;
        }

        u64CurTimeStamp = mi_sys_get_boot_time_in_ns();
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
    }
    return TRUE;
}

void MI_SYS_Frc_StepRcBufAlloc(struct MI_SYS_InputPort_s *pstInputPort)
{
    mi_sys_FrameRate_t *pstSrcFrmrate;
    mi_sys_FrameRate_t *pstDstFrmrate;

    MI_SYS_BUG_ON(473, !pstInputPort);
    MI_SYS_BUG_ON(474, pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
    if (!_MI_SYS_Frc_IsInputPortEnabled(pstInputPort))
    {
        return;
    }
    if (MI_SYS_FRMRATE_EQUAL(pstInputPort->stSrcFrmrate, pstInputPort->stDstFrmrate))
    {
        return;
    }
    if (pstInputPort->u32BufRcParamAlloc == 0xFFFFFFFF)
    {
        return;
    }
    _MI_SYS_Frc_GetTrueFrmrate(pstInputPort, &pstSrcFrmrate, &pstDstFrmrate);
    pstInputPort->u32BufRcParamAlloc += pstSrcFrmrate->u32Den * pstDstFrmrate->u32Num;
}

static inline void _MI_SYS_Frc_NotifyIfFrameRateChange(MI_SYS_Frc_RateClac_t *    pstRtFRC,
                                                       struct MI_SYS_InputPort_s * pstInputPort,
                                                       struct MI_SYS_OutputPort_s *pstOutputPort)
{
    mi_sys_BindChnPort_t stChnPort;

    memset(&stChnPort, 0, sizeof(stChnPort));
    if (pstInputPort && !pstInputPort->bVirtualUserPort)
    {
        MI_SYS_BUG_ON(522, pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);
        stChnPort.eModId    = pstInputPort->pstChnPass->pstDevChn->pstModDev->eModuleId;
        stChnPort.u32DevId  = pstInputPort->pstChnPass->pstDevChn->pstModDev->u32DevId;
        stChnPort.u32ChnId  = pstInputPort->pstChnPass->pstDevChn->u32ChannelId;
        stChnPort.u32PortId = pstInputPort->u32PortId;
        stChnPort.u32PassId = pstInputPort->pstChnPass->s32PassId;
        if (pstInputPort->pstDevPass->stPassOpsInfo.OnInputPortFrcChanged
            && pstRtFRC == &pstInputPort->stRtFRC[E_MI_SYS_FRC_OBTAIN])
        {
            pstInputPort->pstDevPass->stPassOpsInfo.OnInputPortFrcChanged(
                pstInputPort->pstChnPass->pstDevChn->pstModDev, &stChnPort, &pstRtFRC->stFR);
        }
    }
    if (pstOutputPort)
    {
        MI_SYS_BUG_ON(545, pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);
        stChnPort.eModId    = pstOutputPort->pstChnPass->pstDevChn->pstModDev->eModuleId;
        stChnPort.u32DevId  = pstOutputPort->pstChnPass->pstDevChn->pstModDev->u32DevId;
        stChnPort.u32ChnId  = pstOutputPort->pstChnPass->pstDevChn->u32ChannelId;
        stChnPort.u32PortId = pstOutputPort->u32PortId;
        stChnPort.u32PassId = pstOutputPort->pstChnPass->s32PassId;
        if (pstOutputPort->pstDevPass->stPassOpsInfo.OnOutputPortFrcChanged
            && pstRtFRC == &pstOutputPort->stRtFRC[E_MI_SYS_FRC_OBTAIN])
        {
            pstOutputPort->pstDevPass->stPassOpsInfo.OnOutputPortFrcChanged(
                pstOutputPort->pstChnPass->pstDevChn->pstModDev, &stChnPort, &pstRtFRC->stFR);
        }
    }
}

static inline MI_BOOL _MI_SYS_Frc_CalcFrameRate(MI_SYS_Frc_RateClac_t *pstRtFRC, struct MI_SYS_InputPort_s *pstInputPort,
                                                struct MI_SYS_OutputPort_s *pstOutputPort)
{
    MI_U64  u64CurTimeStamp;
    MI_U32  u32TimeDiffMs;
    MI_BOOL bRefresh = FALSE;

    MI_SYS_BUG_ON(577, !pstRtFRC);
    MI_SYS_BUG_ON(578, pstInputPort && pstOutputPort);
    MI_SYS_BUG_ON(579, !pstInputPort && !pstOutputPort);

    if (!pstRtFRC->vLastJiffies || !pstRtFRC->u64TimeStamp)
    {
        pstRtFRC->vLastJiffies     = CamOsGetJiffies();
        pstRtFRC->u64TimeStamp     = mi_sys_get_boot_time_in_ns();
        pstRtFRC->u64RefreshJitter = 0;
    }
    else if (CamOsJiffiesDiff(pstRtFRC->vLastJiffies, CamOsGetJiffies()) > CamOsGetHz())
    {
        MI_U32 u32FrmCnt = pstRtFRC->u32CurFrmCnt;

        pstRtFRC->u32CurFrmCnt = 0;
        u64CurTimeStamp        = mi_sys_get_boot_time_in_ns();
        if (pstRtFRC->u64TimeStamp)
        {
            MI_U64 u64DivMod;
            MI_U8  u8JitterMs;

            u32TimeDiffMs = CamOsMathDivU64(u64CurTimeStamp - pstRtFRC->u64TimeStamp, 1000000, &u64DivMod);
            pstRtFRC->u64RefreshJitter += u64DivMod;
            u8JitterMs = pstRtFRC->u64RefreshJitter / 1000000;
            pstRtFRC->u64RefreshJitter -= u8JitterMs * 1000000;
            u32TimeDiffMs += u8JitterMs;
            pstRtFRC->stFR.u32Num = u32FrmCnt * 1000;
            pstRtFRC->stFR.u32Den = u32TimeDiffMs ? u32TimeDiffMs : 1000;
        }
        pstRtFRC->u64TimeStamp = u64CurTimeStamp;
        pstRtFRC->vLastJiffies = CamOsGetJiffies();
        _MI_SYS_Frc_NotifyIfFrameRateChange(pstRtFRC, pstInputPort, pstOutputPort);
        bRefresh = TRUE;
    }

    pstRtFRC->u32CurFrmCnt++;
    return bRefresh;
}

void _MI_SYS_Frc_UpdateLastPeriodFR(MI_SYS_InputPort_t *pstInputPort, MI_SYS_Frc_RateClac_t *pstRtFRC)
{
    if (MI_SYS_FRMRATE_EQUAL(pstInputPort->stSrcFrmrate, pstInputPort->stDstFrmrate))
    {
        return;
    }
    if (MI_SYS_FRMRATE_INVALID(pstInputPort->stLastPeriodFR) && pstInputPort->u32BufRcParamAlloc != 0xFFFFFFFF
        && pstInputPort->stFrcAttr.eStrategy != E_MI_SYS_FRC_STRATEGY_BY_RATIO)
    {
        pstInputPort->u32BufRcParamAlloc /= pstInputPort->stSrcFrmrate.u32Den;
        pstInputPort->u32BufRcParamAlloc *= pstRtFRC->stFR.u32Den;
        pstInputPort->u32BufRcParamDispatch /= pstInputPort->stSrcFrmrate.u32Den;
        pstInputPort->u32BufRcParamDispatch *= pstRtFRC->stFR.u32Den;
    }
    pstInputPort->stLastPeriodFR = pstRtFRC->stFR;
}

void MI_SYS_Frc_CalcInputPortFrameRate(struct MI_SYS_InputPort_s *pstInputPort, MI_SYS_FRC_TYPE_e index)
{
    MI_SYS_Frc_RateClac_t *pstRtFRC;
    MI_BOOL                bRefresh;

    MI_SYS_BUG_ON(656, !pstInputPort);
    MI_SYS_BUG_ON(657, pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__);

    pstRtFRC = &pstInputPort->stRtFRC[index % E_MI_SYS_FRC_MAX];
    bRefresh = _MI_SYS_Frc_CalcFrameRate(pstRtFRC, pstInputPort, NULL);
    if (pstInputPort->stFrcAttr.eType == E_MI_SYS_FRC_TYPE_USERINJECT && bRefresh && index == E_MI_SYS_FRC_APPLY)
    {
        if (pstInputPort->pstBindPeerOutputPort)
        {
            DBG_ERR(671, "stFrcAttr.eType conflict InputPort MOD%d, DEV%d, PASS%d, CHN%d, PORT%d\n",
                    pstInputPort->pstChnPass->pstDevChn->pstModDev->eModuleId,
                    pstInputPort->pstChnPass->pstDevChn->pstModDev->u32DevId, pstInputPort->pstChnPass->s32PassId,
                    pstInputPort->pstChnPass->pstDevChn->u32ChannelId, pstInputPort->u32PortId);
            return;
        }
        _MI_SYS_Frc_UpdateLastPeriodFR(pstInputPort, pstRtFRC);
    }
}

void MI_SYS_Frc_CalcOutputPortFrameRate(struct MI_SYS_OutputPort_s *pstOutputPort, MI_SYS_FRC_TYPE_e index)
{
    MI_SYS_Frc_RateClac_t * pstRtFRC;
    MI_SYS_InputPort_t *    pstCur;
    MI_BOOL                 bRefresh;
    struct CamOsListHead_t *pos;

    MI_SYS_BUG_ON(692, !pstOutputPort);
    MI_SYS_BUG_ON(693, pstOutputPort->u32MagicNumber != __MI_SYS_OUTPORT_MAGIC_NUM__);

    pstRtFRC = &pstOutputPort->stRtFRC[index % E_MI_SYS_FRC_MAX];
    bRefresh = _MI_SYS_Frc_CalcFrameRate(pstRtFRC, NULL, pstOutputPort);
    if (index == E_MI_SYS_FRC_OBTAIN)
    {
        pstOutputPort->u32GetOkCnt++;
    }

    if (bRefresh && index == E_MI_SYS_FRC_APPLY)
    {
        CAM_OS_LIST_FOR_EACH(pos, &pstOutputPort->stBindPeerInputPortList)
        {
            pstCur = CAM_OS_CONTAINER_OF(pos, MI_SYS_InputPort_t, stBindRelationShipList);
            if (!_MI_SYS_Frc_IsInputPortEnabled(pstCur))
            {
                continue;
            }
            if (pstCur->stFrcAttr.eType == E_MI_SYS_FRC_TYPE_PIPELINE)
            {
                _MI_SYS_Frc_UpdateLastPeriodFR(pstCur, pstRtFRC);
            }
        }
        if (pstOutputPort->pstUserPort && pstOutputPort->pstUserPort->stFrcAttr.eType == E_MI_SYS_FRC_TYPE_PIPELINE)
        {
            _MI_SYS_Frc_UpdateLastPeriodFR(pstOutputPort->pstUserPort, pstRtFRC);
        }
    }
}
