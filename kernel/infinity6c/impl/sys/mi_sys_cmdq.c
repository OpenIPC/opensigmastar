#include "../../interface/include/sys/mi_sys_internal.h"
#include "mi_sys_cmdq.h"
#include "../../interface/include/sys/mi_sys_impl.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "cam_os_wrapper.h"
#include "../../mhal/include/common/mhal_common.h"
#include "../../mhal/include/common/mhal_cmdq.h"
#include "../../interface/include/internal/kernel/mi_print.h"
#include "../../interface/include/sys/mi_sys_internal_rel.h"
#include "mi_sys_buf_mgr.h"
#include "../../interface/include/sys/mi_sys_proc_fs_internal.h"
#include "mi_sys_inferGraph.h"
#include "mi_sys_modparam.h"
#include "mi_sys_frc.h"
#include "mi_sys_mprotect.h"
#include "mi_sys_mma.h"
#include "mi_sys_common.h"

#define CMDQ_BUF_ALIGN 0x2000

static MHAL_CMDQ_Mmap_Info_t g_stCmdqMmap;

MI_S32 g_s32CmdqId = -1;

void MI_SYS_Cmdq_ResetIsrNotify(MI_U32 u32CmdqId, void *pData);

void MI_SYS_Cmdq_AllocateBuffer(MHAL_CMDQ_Mmap_Info_t *pCmdqMmapInfo)
{
    CamOsRet_e         eRet;
    void *             pVirtPtr;
    MI_PHY             u64PhysAddr      = 0;
    int                cmdQBufSizeTmp   = gstMiSysModParam.cmdQBufSize;
    MI_SYS_AllocInfo_t stAllocInfo;

    if (cmdQBufSizeTmp == 0)
        return;

    cmdQBufSizeTmp       = ALIGN(cmdQBufSizeTmp * 1024, CMDQ_BUF_ALIGN);
    stAllocInfo.bTail    = FALSE;
    stAllocInfo.u32Align = CMDQ_BUF_ALIGN;

    eRet = MI_SYS_Mma_AllocByChn(NULL, (MI_U8 *)"CMDMEM", cmdQBufSizeTmp, &u64PhysAddr, &stAllocInfo, 0);
    MI_SYS_BUG_ON(69, eRet != 0);

    pVirtPtr = mi_sys_Vmap(u64PhysAddr, cmdQBufSizeTmp, FALSE);
    MI_SYS_BUG_ON(72, !pVirtPtr);

    pCmdqMmapInfo->pCmdqMmapVirAddr = pVirtPtr;
    pCmdqMmapInfo->u32CmdqMmapSize  = cmdQBufSizeTmp;
    pCmdqMmapInfo->nCmdqMmapMiuAddr = u64PhysAddr;
    memset(pVirtPtr, 0, cmdQBufSizeTmp);
}

int MI_SYS_Cmdq_GetBufSize(void)
{
    return g_stCmdqMmap.u32CmdqMmapSize;
}

MI_PHY MI_SYS_Cmdq_GetBufPhyAddr(void)
{
    return g_stCmdqMmap.nCmdqMmapMiuAddr;
}

inline void MI_SYS_Cmdq_FreeBuffer(MHAL_CMDQ_Mmap_Info_t *pCmdqMmapInfo)
{
    CamOsRet_e eRet;

    MI_SYS_BUG_ON(97, !pCmdqMmapInfo->pCmdqMmapVirAddr);
    mi_sys_UnVmap(pCmdqMmapInfo->pCmdqMmapVirAddr);

    MI_SYS_BUG_ON(100, !pCmdqMmapInfo->nCmdqMmapMiuAddr);
    eRet = mi_sys_MMA_Free(pCmdqMmapInfo->nCmdqMmapMiuAddr);
    MI_SYS_BUG_ON(102, eRet != 0);
}

void MI_SYS_Cmdq_InitMmapInfo(void)
{
    memset(&g_stCmdqMmap, 0, sizeof(g_stCmdqMmap));
    MI_SYS_Cmdq_AllocateBuffer(&g_stCmdqMmap);
    MHAL_CMDQ_InitCmdqMmapInfo(&g_stCmdqMmap);
}

void MI_SYS_Cmdq_ExitMmapInfo(void)
{
    MI_S32 ret;

    ret = MHAL_CMDQ_DeinitCmdqMmapInfo();
    MI_SYS_BUG_ON(117, ret != 0);
    MI_SYS_Cmdq_FreeBuffer(&g_stCmdqMmap);
    memset(&g_stCmdqMmap, 0, sizeof(g_stCmdqMmap));
}

static inline void _MI_SYS_Cmdq_UnRefCmdq(MI_SYS_Cmdq_Info_t *pstCMDQ)
{
    MI_S32                     refcnt;
    MHAL_CMDQ_CmdqInterface_t *pstOriginalCMDQ;

    MI_SYS_BUG_ON(130, !pstCMDQ || pstCMDQ->u32MagicNumber != __MI_SYS_CMDQ_MAGIC_NUM__);
    refcnt = CamOsAtomicDecReturn(&pstCMDQ->refCnt);
    MI_SYS_BUG_ON(132, refcnt < 0);
    if (refcnt == 0)
    {
        MI_SYS_BUG_ON(135, pstCMDQ->u32MagicNumber != __MI_SYS_CMDQ_MAGIC_NUM__);
        pstOriginalCMDQ = pstCMDQ->pstInterfaceData;
        MHAL_CMDQ_EnableRunCmdInt(pstOriginalCMDQ, FALSE);
        pstOriginalCMDQ->MHAL_CMDQ_CmdqDeleteRunCmdIsrCallBack(pstOriginalCMDQ);
        pstOriginalCMDQ = pstCMDQ->pstInterfaceData;
        pstOriginalCMDQ->MHAL_CMDQ_CmdqDeleteIsrCallBack(pstOriginalCMDQ);
        MHAL_CMDQ_ReleaseSysCmdqService(pstCMDQ->s32CmdqId);
        MHAL_CMDQ_ReleaseId(pstCMDQ->s32CmdqId);
        MI_SYS_FILL_LINE_NUM(144, pstCMDQ, sizeof(*pstCMDQ));
        CamOsMemRelease(pstCMDQ);
    }
}

static inline void _MI_SYS_Cmdq_RefCmdq(MI_SYS_Cmdq_Info_t *pstCMDQ)
{
    MI_S32 refcnt;

    MI_SYS_BUG_ON(155, !pstCMDQ || pstCMDQ->u32MagicNumber != __MI_SYS_CMDQ_MAGIC_NUM__);
    refcnt = CamOsAtomicIncReturn(&pstCMDQ->refCnt);
    if (refcnt > 100)
    {
        DBG_ERR(159, "Err: CMDQ[%d] refcnt abnormal value %d!!!\n", pstCMDQ->s32CmdqId, refcnt);
        MI_SYS_BUG(161);
    }
}

static inline MI_S32 MI_SYS_Cmdq_GetBridgeFreeCMDQId(MI_SYS_DevPass_t *pstDevPass, MI_S32 s32CmdqHwNum)
{
    MI_S32 s32CmdqFreeId = -1;
    MI_U32 u32Bridge     = 0;
    MI_U32 i             = 0;

    if (s32CmdqHwNum <= 4)
        return -1;

    switch (pstDevPass->pstModDev->eModuleId)
    {
        case E_MI_MODULE_ID_VENC:
        case E_MI_MODULE_ID_DISP:
        case E_MI_MODULE_ID_WBC:
            u32Bridge = 1;
            break;
        case E_MI_MODULE_ID_LDC:
        case E_MI_MODULE_ID_ISP:
        case E_MI_MODULE_ID_SCL:
            u32Bridge = 0;
            break;
        default:
            DBG_ERR(238, "Module (%d, %d, %d) not support cmdq!\n", pstDevPass->pstModDev->eModuleId,
                    pstDevPass->pstModDev->u32DevId, pstDevPass->s32PassId);
            MI_SYS_BUG(240);
            break;
    }

    for (i = u32Bridge * 4; i < (u32Bridge ? 8 : 4); i++)
    {
        s32CmdqFreeId = MHAL_CMDQ_GetSpecificId(i);
        if (s32CmdqFreeId != -1)
            break;
    }

    return s32CmdqFreeId;
}

inline MI_S32 MI_SYS_Cmdq_GetFreeCMDQ(MI_SYS_DevPass_t *pstDevPass)
{
    MI_S32 s32CmdqFreeId;
    MI_S32 s32CmdqHwNum = MHAL_CMDQ_GetCmdqHWNumber();

    s32CmdqFreeId = MI_SYS_Cmdq_GetBridgeFreeCMDQId(pstDevPass, s32CmdqHwNum);
    if (s32CmdqFreeId == -1)
        s32CmdqFreeId = MHAL_CMDQ_GetFreeId();

    MI_SYS_BUG_ON(274, s32CmdqFreeId >= s32CmdqHwNum);
    return s32CmdqFreeId;
}

inline void MI_SYS_Cmdq_DoneNotify(MI_U32 u32CmdqId, MHAL_CMDQ_RunCmdIntSel_e eIntSel, void *pData);

inline MI_S32 _MI_SYS_Cmdq_RegisterIsrCallBack(MI_SYS_Cmdq_Info_t *pstCMDQ, void *pData);

MI_SYS_Cmdq_Info_t *MI_SYS_Cmdq_GetCMDQ(MI_SYS_DevPass_t *pstDevPass)
{
    MI_SYS_ModDev_t *          pstModDev;
    MI_ModuleId_e              eModuleId;
    MI_U32                     u32DevId;
    MI_S32                     s32PassId;
    MI_SYS_Cmdq_Info_t *       pstCmdq = NULL;
    MHAL_CMDQ_BufDescript_t    stReqCmdqBuf;
    MHAL_CMDQ_CmdqInterface_t *pstOriginalCMDQ;
    MI_S32                     s32CmdqId;

    MI_SYS_BUG_ON(291, !pstDevPass);
    MI_SYS_BUG_ON(292, pstDevPass->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__);

    pstModDev = pstDevPass->pstModDev;
    eModuleId = pstModDev->eModuleId;
    u32DevId  = pstModDev->u32DevId;
    s32PassId = pstDevPass->s32PassId;

    memset(&stReqCmdqBuf, 0, sizeof(stReqCmdqBuf));
    if (_MI_SYS_IMPL_RejectCmdq(pstDevPass))
        return NULL;

    pstCmdq = CamOsMemAlloc(sizeof(MI_SYS_Cmdq_Info_t));
    if (!pstCmdq)
    {
        DBG_ERR(307, "cannot malloc cmdq instance\n");
        return NULL;
    }

    stReqCmdqBuf.u32CmdqBufSizeAlign = 4;
    switch (pstDevPass->pstModDev->eModuleId)
    {
        case E_MI_MODULE_ID_VENC:
        case E_MI_MODULE_ID_DISP:
        case E_MI_MODULE_ID_LDC:
        case E_MI_MODULE_ID_JPD:
        case E_MI_MODULE_ID_ISP:
        case E_MI_MODULE_ID_SCL:
        case E_MI_MODULE_ID_WBC:
            stReqCmdqBuf.u32CmdqBufSize = _MI_SYS_IMPL_DevPassCmdqBufSize(pstDevPass);
            break;
        default:
            DBG_ERR(325, "Module (%d, %d, %d) not support cmdq!\n", pstDevPass->pstModDev->eModuleId,
                    pstDevPass->pstModDev->u32DevId, pstDevPass->s32PassId);
            MI_SYS_BUG(327);
            break;
    }

    s32CmdqId = MI_SYS_Cmdq_GetFreeCMDQ(pstDevPass);
    if (s32CmdqId == -1)
    {
        DBG_ERR(333, "mod%u dev%u pass%u Unable to get free cmdq id\n", eModuleId, u32DevId, s32PassId);
        CamOsMemRelease(pstCmdq);
        return NULL;
    }

    pstCmdq->pstInterfaceData = MHAL_CMDQ_GetSysCmdqService(s32CmdqId, &stReqCmdqBuf, FALSE);
    if (!pstCmdq->pstInterfaceData)
    {
        DBG_ERR(340, "MHAL_CMDQ_GetSysCmdqService err cmdq id:%d, module id %d, size %d\n", s32CmdqId,
                pstDevPass->pstModDev->eModuleId, stReqCmdqBuf.u32CmdqBufSize);
        MHAL_CMDQ_ReleaseId(s32CmdqId);
        CamOsMemRelease(pstCmdq);
        return NULL;
    }

    pstCmdq->s32CmdqId           = s32CmdqId;
    pstCmdq->bOnRuning           = FALSE;
    pstCmdq->u16CmdqResetCount   = 0;
    pstCmdq->u16LastKickOffFence = 0;
    pstCmdq->u32MagicNumber      = __MI_SYS_CMDQ_MAGIC_NUM__;
    CamOsAtomicSet(&pstCmdq->refCnt, 1);
    pstCmdq->u32TotalKickoffCnt          = 0;
    pstCmdq->u32TotalIdleBeforeKickoffCnt = 0;

    pstOriginalCMDQ = pstCmdq->pstInterfaceData;
    pstOriginalCMDQ->MHAL_CMDQ_WriteDummyRegCmdq(pstOriginalCMDQ, 0);
    pstOriginalCMDQ->MHAL_CMDQ_KickOffCmdq(pstOriginalCMDQ);
    pstOriginalCMDQ->MHAL_CMDQ_CmdqRegisterIsrCallBack(pstOriginalCMDQ, MI_SYS_Cmdq_ResetIsrNotify, pstDevPass);
    _MI_SYS_Cmdq_RegisterIsrCallBack(pstCmdq, pstDevPass);

    return pstCmdq;
}

MI_SYS_Cmdq_Info_t *MI_SYS_Cmdq_DupCMDQ(MI_SYS_Cmdq_Info_t *pstSrcCMDQ)
{
    MI_SYS_Cmdq_Info_t *pstDstCMDQ = pstSrcCMDQ;

    if (pstSrcCMDQ)
        _MI_SYS_Cmdq_RefCmdq(pstSrcCMDQ);

    return pstDstCMDQ;
}

void MI_SYS_Cmdq_PutCMDQ(MI_SYS_Cmdq_Info_t *pstCMDQ)
{
    if (pstCMDQ)
        _MI_SYS_Cmdq_UnRefCmdq(pstCMDQ);
}

void MI_SYS_Cmdq_KickOffCMDQ(MI_SYS_Cmdq_Info_t *pstCMDQ)
{
    MHAL_CMDQ_CmdqInterface_t *pstOriginalCMDQ;
    MI_U32                     u32SWDummyRegAddr;
    MS_BOOL                    bCMDQEmptyIdle;

    MI_SYS_BUG_ON(399, !pstCMDQ || pstCMDQ->u32MagicNumber != __MI_SYS_CMDQ_MAGIC_NUM__);

    pstOriginalCMDQ = pstCMDQ->pstInterfaceData;

    pstOriginalCMDQ->MHAL_CMDQ_IsCmdqEmptyIdle(pstOriginalCMDQ, &bCMDQEmptyIdle);
    if (bCMDQEmptyIdle)
        pstCMDQ->u32TotalIdleBeforeKickoffCnt++;
    pstCMDQ->u32TotalKickoffCnt++;

    pstCMDQ->u16LastKickOffFence++;
    u32SWDummyRegAddr = _MI_SYS_Cmdq_GetCmdqSWDummyRegAddr(pstCMDQ);
    MHAL_CMDQ_WriteRegCmdqMaskWithInt(pstOriginalCMDQ, u32SWDummyRegAddr, pstCMDQ->u16LastKickOffFence, 0xFFFF, E_MHAL_CMDQ_RUN_CMD_INT_SEL0);

    pstOriginalCMDQ->MHAL_CMDQ_KickOffCmdq(pstOriginalCMDQ);
    pstCMDQ->bOnRuning = TRUE;
}

MI_BOOL MI_SYS_Cmdq_IsSWFenceDone(MI_SYS_Cmdq_Info_t *pstCMDQ, MI_U16 u16SWFence)
{
    MHAL_CMDQ_CmdqInterface_t *pstOriginalCMDQ;
    MI_U16                     u16HWReadBackFence;
    MS_BOOL                    bCMDQEmptyIdle;

    MI_SYS_BUG_ON(428, !pstCMDQ || pstCMDQ->u32MagicNumber != __MI_SYS_CMDQ_MAGIC_NUM__);

    if (!pstCMDQ->bOnRuning)
        return TRUE;

    pstOriginalCMDQ = pstCMDQ->pstInterfaceData;
    pstOriginalCMDQ->MHAL_CMDQ_ReadDummyRegCmdq(pstOriginalCMDQ, &u16HWReadBackFence);
    if (!_MI_SYS_Cmdq_IsFenceGe(u16HWReadBackFence, u16SWFence))
    {
        pstOriginalCMDQ->MHAL_CMDQ_IsCmdqEmptyIdle(pstOriginalCMDQ, &bCMDQEmptyIdle);
        if (!bCMDQEmptyIdle)
            return FALSE;

        pstOriginalCMDQ->MHAL_CMDQ_ReadDummyRegCmdq(pstOriginalCMDQ, &u16HWReadBackFence);
        if (!_MI_SYS_Cmdq_IsFenceGe(u16HWReadBackFence, u16SWFence))
        {
            if (pstCMDQ->u16LastKickOffFence != u16HWReadBackFence)
            {
                if (pstCMDQ->u32RetryCheckCnt < 12)
                {
                    pstCMDQ->u32RetryCheckCnt++;
                    return FALSE;
                }
                DBG_WRN(460, "Abnormal: CMDQ is idle while u16LastKickOffFence is not written out{%08x:%08x:%08x}!!!\n",
                        pstCMDQ->u16LastKickOffFence, u16HWReadBackFence, u16SWFence);
            }
        }
    }
    pstCMDQ->u32RetryCheckCnt = 0;

    return TRUE;
}

inline void MI_SYS_Cmdq_DoneNotify(MI_U32 u32CmdqId, MHAL_CMDQ_RunCmdIntSel_e eIntSel, void *pData)
{
    MI_S32            s32CmdqId  = u32CmdqId;
    MI_SYS_DevPass_t *pstDevPass = (MI_SYS_DevPass_t *)pData;

    if (!pstDevPass)
    {
        DBG_WRN(478, "pData is null\n", s32CmdqId);
        return;
    }

    pstDevPass->u32CMDQISRCnt++;
    if (pstDevPass->stPassOpsInfo.WakeUpBySelf
        && pstDevPass->stPassOpsInfo.WakeUpBySelf(pstDevPass->pstModDev, pstDevPass->s32PassId, pstDevPass->pstModDev->pUsrData))
        return;

    pstDevPass->last_async_wakeup_event_NS = mi_sys_get_boot_time_in_ns();
    pstDevPass->u32ISRCnt++;
    CamOsConditionWakeUpAll(&pstDevPass->input_thread_waitqueue);
    CamOsConditionWakeUpAll(&pstDevPass->output_thread_waitqueue);
}

inline MI_S32 _MI_SYS_Cmdq_RegisterIsrCallBack(MI_SYS_Cmdq_Info_t *pstCMDQ, void *pData)
{
    MHAL_CMDQ_CmdqInterface_t *pstOriginalCMDQ;

    MI_SYS_BUG_ON(497, !pstCMDQ || pstCMDQ->u32MagicNumber != __MI_SYS_CMDQ_MAGIC_NUM__);
    pstOriginalCMDQ = pstCMDQ->pstInterfaceData;
    MHAL_CMDQ_EnableRunCmdInt(pstOriginalCMDQ, TRUE);
    pstOriginalCMDQ->MHAL_CMDQ_CmdqRegisterRunCmdIsrCallBack(pstOriginalCMDQ, MI_SYS_Cmdq_DoneNotify, pData);
    return MI_SUCCESS;
}

MI_S32 MI_SYS_Cmdq_Reset(MI_SYS_Cmdq_Info_t *pstCMDQ)
{
    MHAL_CMDQ_CmdqInterface_t *pstOriginalCMDQ;

    MI_SYS_BUG_ON(508, !pstCMDQ || pstCMDQ->u32MagicNumber != __MI_SYS_CMDQ_MAGIC_NUM__);
    pstOriginalCMDQ = pstCMDQ->pstInterfaceData;
    pstOriginalCMDQ->MHAL_CMDQ_CmdqResetEngine(pstOriginalCMDQ);

    return MI_SUCCESS;
}

void MI_SYS_Cmdq_ResetIsrNotify(MI_U32 u32CmdqId, void *pData)
{
    MI_S32            s32CmdqId  = u32CmdqId;
    MI_SYS_DevPass_t *pstDevPass = (MI_SYS_DevPass_t *)pData;

    if (pstDevPass->pstLastCmdQ && pstDevPass->pstLastCmdQ->s32CmdqId == s32CmdqId && gstMiSysModParam.bEnableCmdqReset)
    {
        pstDevPass->pstLastCmdQ->bDelayReset = TRUE;
        DBG_WRN(524, "CmdqId:%d, LastKickOffFence:%d, CmdqResetCount %d\n", s32CmdqId,
                pstDevPass->pstLastCmdQ->u16LastKickOffFence, pstDevPass->pstLastCmdQ->u16CmdqResetCount);
        CamOsConditionWakeUpAll(&pstDevPass->input_thread_waitqueue);
        CamOsConditionWakeUpAll(&pstDevPass->output_thread_waitqueue);
    }
}
