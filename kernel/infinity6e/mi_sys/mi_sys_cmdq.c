#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/string.h>

#include "mi_sys_impl.h"
#include "mi_sys_cmdq.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "mi_sys_internal.h"
#include "mi_sys_buf_mgr.h"
#include "mi_sys_proc_fs_internal.h"
#include "mi_sys_inferenceGraph.h"
#include "mi_sys_frc_impl.h"
#include "mi_sys_debug.h"

#define __MI_SYS_CMDQ_MAGIC_NUM__ 0x434d4451

extern struct CamOsListHead_t mi_sys_global_dev_list;
extern CamOsTsem_t mi_sys_global_dev_list_semlock;

static MI_BOOL _bEnableDebugRing;

static void MI_SYS_IMPL_UnRefCMDQ(mi_sys_CmdQ_t *pstCMDQ)
{
    MI_S32 refcnt;
    MI_SYS_BUG_ON(98, !pstCMDQ || pstCMDQ->u32MagicNumber!=__MI_SYS_CMDQ_MAGIC_NUM__);
    refcnt = CamOsAtomicDecReturn(&pstCMDQ->refCnt);
    MI_SYS_BUG_ON(100, refcnt < 0);
    if (refcnt == 0)
    {
        DBG_KMSG(103, "[%s][%d] pstCMDQ[0x%p] s32CmdqId[%u]\n", __FUNCTION__, 103, pstCMDQ, pstCMDQ->s32CmdqId);
        MHAL_CMDQ_ReleaseSysCmdqService(pstCMDQ->s32CmdqId);
        MHAL_CMDQ_ReleaseId(pstCMDQ->s32CmdqId);
        MI_SYS_FILL_LINE(106, pstCMDQ);
        CamOsMemRelease(pstCMDQ);
    }
}

static void MI_SYS_IMPL_RefCMDQ(mi_sys_CmdQ_t *pstCMDQ)
{
    MI_S32 refcnt;
    MI_SYS_BUG_ON(114, !pstCMDQ || pstCMDQ->u32MagicNumber!=__MI_SYS_CMDQ_MAGIC_NUM__);
    refcnt = CamOsAtomicIncReturn(&pstCMDQ->refCnt);
    if (refcnt > 100)
    {
        DBG_ERR(118, "Err: CMDQ[%d] refcnt abnormal value %d!!!\n", pstCMDQ->s32CmdqId, refcnt);

        MI_SYS_BUG(121);
    }
}

mi_sys_CmdQ_t *MI_SYS_IMPL_GetCMDQ(MI_SYS_DevPass_t *pstDevPass)
{
    MI_SYS_ModDev_t *pstModDev;
    MI_ModuleId_e eModuleId;
    MI_U32 u32DevId;
    MI_S32 s32PassId;
    mi_sys_CmdQ_t *pstCmdq = NULL;
    MHAL_CMDQ_BufDescript_t stReqCmdqBuf;
    MHAL_CMDQ_CmdqInterface_t *pstAsyncKickOffCMDQ;
    MHAL_CMDQ_CmdqInterface_t *pstBarrierCMDQ;
    MHAL_CMDQ_CmdqInterface_t *pstOriginalCMDQ;
    MI_S32 s32CmdqId;

    MI_SYS_BUG_ON(140, !pstDevPass);
    MI_SYS_BUG_ON(141, pstDevPass->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__);

    pstModDev = pstDevPass->pstModDev;
    eModuleId = pstModDev->eModuleId;
    u32DevId = pstModDev->u32DevId;
    s32PassId = pstDevPass->s32PassId;

    if (pstDevPass->stPassOpsInfo.reject_cmdq)
        return NULL;

    pstCmdq = CamOsMemAlloc(sizeof(mi_sys_CmdQ_t) + 2 * sizeof(MHAL_CMDQ_CmdqInterface_t));
    if (!pstCmdq)
    {
        DBG_ERR(149, "cannot malloc cmdq instance\n");
        return NULL;
    }
    pstBarrierCMDQ = (MHAL_CMDQ_CmdqInterface_t *)(pstCmdq + 1);
    pstAsyncKickOffCMDQ = pstBarrierCMDQ + 1;

    pstCmdq->pstInterfaceData[1] = pstBarrierCMDQ;
    pstCmdq->pstInterfaceData[2] = pstAsyncKickOffCMDQ;

    stReqCmdqBuf.u32CmdqBufSizeAlign = 4;
    stReqCmdqBuf.u32MloadBufSize = 0;
    stReqCmdqBuf.u16MloadBufSizeAlign = 0;

    switch (pstDevPass->pstModDev->eModuleId)
    {
        case E_MI_MODULE_ID_VENC:
        case E_MI_MODULE_ID_VPE:
        case E_MI_MODULE_ID_LDC:
        case E_MI_MODULE_ID_DIVP:
            stReqCmdqBuf.u32CmdqBufSize = pstDevPass->stPassOpsInfo.u32CmdqBufSize;
            break;
        default:
            DBG_ERR(170, "Module (%d, %d, %d) not support cmdq!\n", pstDevPass->pstModDev->eModuleId,
                    pstDevPass->pstModDev->u32DevId, pstDevPass->s32PassId);
            MI_SYS_BUG(171);
            break;
    }
    s32CmdqId = MHAL_CMDQ_GetFreeId();
    if (s32CmdqId == MHAL_CMDQ_GetCmdqHWNumber() || s32CmdqId == -1)
    {
        DBG_ERR(177, "mod%u dev%u pass%u Unable to get free cmdq id\n", eModuleId, u32DevId, s32PassId);
        CamOsMemRelease(pstCmdq);
        return NULL;
    }
    pstCmdq->pstInterfaceData[0] = MHAL_CMDQ_GetSysCmdqService(s32CmdqId, &stReqCmdqBuf, FALSE);
    if (!pstCmdq->pstInterfaceData[0])
    {
        DBG_ERR(184, "MHAL_CMDQ_GetSysCmdqService err cmdq id:%d, module id %d, size %d\n", s32CmdqId,
                pstDevPass->pstModDev->eModuleId, stReqCmdqBuf.u32CmdqBufSize);
        MHAL_CMDQ_ReleaseId(s32CmdqId);
        CamOsMemRelease(pstCmdq);
        return NULL;
    }

    memcpy(pstBarrierCMDQ, pstCmdq->pstInterfaceData[0], sizeof(MHAL_CMDQ_CmdqInterface_t));
    memcpy(pstAsyncKickOffCMDQ, pstCmdq->pstInterfaceData[0], sizeof(MHAL_CMDQ_CmdqInterface_t));

    DBG_KMSG(208, "[%s][%d] pstCmdq[0x%p] s32CmdqId[%u] eModuleId[%u] u32DevId[%u] s32PassId[%d]\n", __FUNCTION__, 208,
             pstCmdq, s32CmdqId, eModuleId, u32DevId, s32PassId);

    pstCmdq->s32CmdqId = s32CmdqId;
    pstCmdq->bOnRuning = FALSE;
    pstCmdq->u16LastKickOffFence = 0;
    pstCmdq->u32MagicNumber = __MI_SYS_CMDQ_MAGIC_NUM__;
    CamOsAtomicSet(&pstCmdq->refCnt, 1);

    pstCmdq->u32TotalKickoffCnt = 0;
    pstCmdq->u32TotalIdleBeforeKickoffCnt = 0;

    pstOriginalCMDQ = (MHAL_CMDQ_CmdqInterface_t *)pstCmdq->pstInterfaceData[0];
    pstOriginalCMDQ->MHAL_CMDQ_WriteDummyRegCmdq(pstOriginalCMDQ, 0);
    pstOriginalCMDQ->MHAL_CMDQ_KickOffCmdq(pstOriginalCMDQ);

    return pstCmdq;
}

mi_sys_CmdQ_t *MI_SYS_IMPL_DupCMDQ(mi_sys_CmdQ_t *pstSrcCMDQ)
{
    mi_sys_CmdQ_t *pstDstCMDQ = pstSrcCMDQ;

    if (pstSrcCMDQ)
    {
        MI_SYS_IMPL_RefCMDQ(pstSrcCMDQ);
    }

    return pstDstCMDQ;
}

void MI_SYS_IMPL_PutCMDQ(mi_sys_CmdQ_t *pstCMDQ)
{
    if (pstCMDQ)
    {
        MI_SYS_IMPL_UnRefCMDQ(pstCMDQ);
    }
}

void MI_SYS_IMPL_UpdateFence(mi_sys_CmdQ_t *pstCMDQ, MI_U16 u16KickOffFence)
{
    MHAL_CMDQ_CmdqInterface_t *pstOriginalCMDQ;

    MI_SYS_BUG_ON(251, !pstCMDQ || pstCMDQ->u32MagicNumber!=__MI_SYS_CMDQ_MAGIC_NUM__);

    pstOriginalCMDQ = (MHAL_CMDQ_CmdqInterface_t *)pstCMDQ->pstInterfaceData[0];
    pstOriginalCMDQ->MHAL_CMDQ_WriteDummyRegCmdq(pstOriginalCMDQ, u16KickOffFence);
}

void MI_SYS_IMPL_KickOffCMDQ(mi_sys_CmdQ_t *pstCMDQ)
{
    MHAL_CMDQ_CmdqInterface_t *pstOriginalCMDQ;
    MS_BOOL bCMDQEmptyIdle;

    MI_SYS_BUG_ON(264, !pstCMDQ || pstCMDQ->u32MagicNumber!=__MI_SYS_CMDQ_MAGIC_NUM__);

    pstOriginalCMDQ = (MHAL_CMDQ_CmdqInterface_t *)pstCMDQ->pstInterfaceData[0];

    pstOriginalCMDQ->MHAL_CMDQ_IsCmdqEmptyIdle(pstOriginalCMDQ, &bCMDQEmptyIdle);
    if (bCMDQEmptyIdle)
    {
        pstCMDQ->u32TotalIdleBeforeKickoffCnt++;
    }
    pstCMDQ->u32TotalKickoffCnt++;

    if (pstOriginalCMDQ->MHAL_CMDQ_GetCurrentCmdqNumber(pstOriginalCMDQ))
    {
        pstOriginalCMDQ->MHAL_CMDQ_KickOffCmdq(pstOriginalCMDQ);
        if (!pstCMDQ->bOnRuning)
            DBG_KMSG(279, "CMDQ%p start to run!!!\n", pstCMDQ);
        pstCMDQ->bOnRuning = TRUE;
    }
}

MI_BOOL MI_SYS_IMPL_CMDQ_IsSWFenceDone(mi_sys_CmdQ_t *pstCMDQ, MI_U16 u16SWFence)
{
    MHAL_CMDQ_CmdqInterface_t *pstOriginalCMDQ;
    MI_U16 u16HWReadBackFence;
    MS_BOOL bCMDQEmptyIdle;
    MI_SYS_BUG_ON(289, !pstCMDQ || pstCMDQ->u32MagicNumber!=__MI_SYS_CMDQ_MAGIC_NUM__);
    pstOriginalCMDQ = (MHAL_CMDQ_CmdqInterface_t *)pstCMDQ->pstInterfaceData[0];
    if (pstCMDQ->bOnRuning)
    {
        pstOriginalCMDQ->MHAL_CMDQ_ReadDummyRegCmdq(pstOriginalCMDQ, &u16HWReadBackFence);
        if (MI_SYS_IMPL_CMDQ_IsFenceGE(u16HWReadBackFence, u16SWFence))
        {
            return TRUE;
        }

        pstOriginalCMDQ->MHAL_CMDQ_IsCmdqEmptyIdle(pstOriginalCMDQ, &bCMDQEmptyIdle);
        if (!bCMDQEmptyIdle)
            return FALSE;

        pstOriginalCMDQ->MHAL_CMDQ_ReadDummyRegCmdq(pstOriginalCMDQ, &u16HWReadBackFence);
        if (MI_SYS_IMPL_CMDQ_IsFenceGE(u16HWReadBackFence, u16SWFence))
        {
            return TRUE;
        }

        if (pstCMDQ->u16LastKickOffFence != u16HWReadBackFence)
        {
            DBG_WRN(308, "Abnormal: CMDQ is idle while u16LastKickOffFence is not written out{%08x:%08x:%08x}!!!\n",
                    pstCMDQ->u16LastKickOffFence, u16HWReadBackFence, u16SWFence);
        }
    }

    return TRUE;
}

MI_S32 MI_SYS_IMPL_CMDQ_EnableDebugRing(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    if (argc != 2)
    {
        handle.OnPrintOut(handle, "input parameters are wrong!\n"
                                  "Enable debug ring mode:echo debug_ring 1\n"
                                  "Disable debug ring mode:echo debug_ring 0\n");
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }

    _bEnableDebugRing = CamOsStrtoul((const char *)argv[1], NULL, 10);
    DBG_WRN(328, "_bEnableDebugRing:[%u]\n", _bEnableDebugRing);
    return MI_SUCCESS;
}
