#include "mi_sys_cmdq.h"
#include "../../interface/include/sys/mi_sys_impl.h"
#include "../../interface/include/sys/mi_sys_internal.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "cam_os_wrapper.h"
#include "mi_sys_inferGraph.h"
#include "../common/hal_common/mhal_common.h"
#include "hal_common/mhal_cmdq.h"
#include "../../interface/include/internal/kernel/mi_print.h"
#include "../../interface/include/sys/mi_sys_internal_rel.h"
#include "mi_sys_buf_mgr.h"
#include "../../interface/include/sys/mi_sys_proc_fs_internal.h"
#include "mi_sys_chunk.h"
#include "mi_sys_modparam.h"
#include "mi_sys_frc.h"
#include "mi_sys_mprotect.h"
#include "hal_common/hashtable.h"
#include "hal_common/hal_cmdq_reg.h"
#include "hal_common/hal_cmdq_misc.h"
#include "hal_common/drvcmdq_stat.h"
#include "mi_sys_proc.h"
#include "mi_sys_common_param.h"
#include "hal_common/hal_cmdq_internal.h"
#include "mi_sys_mma.h"
#include "hal_common/hal_cmdq.h"
#include "mi_sys_local.h"

#define CMDQ_BUF_ALIGN 0x2000

static MHAL_CMDQ_Mmap_Info_t g_stCmdqMmap;

MI_S32 g_s32CmdqId = -1;

void MI_SYS_Cmdq_DoneNotify(MI_U32 u32CmdqId, MHAL_CMDQ_RunCmdIntSel_e eIntSel, void *pData);

MI_S32 _MI_SYS_Cmdq_RegisterIsrCallBack(MI_SYS_Cmdq_Info_t *pstCMDQ, void *pData);

void MI_SYS_Cmdq_ResetIsrNotify(MI_U32 u32CmdqId, void *pData);

MI_S32 MI_SYS_Cmdq_AllocMma(MS_U8 *pu8BufName, MS_U32 u32Size, MS_PHYADDR *phyAddr, MI_VIRT *pVirAddr)
{
    MI_S32 s32Ret;
    MI_SYS_AllocInfo_t stAllocInfo;

    stAllocInfo.bTail = FALSE;
    stAllocInfo.u32Align = 16;
    s32Ret = MI_SYS_Mma_PrivateDevChnHeapAlloc2(E_MI_MODULE_ID_SYS, 0, -1, (MI_U8 *)"CMDMEM", pu8BufName, u32Size, phyAddr, &stAllocInfo);
    if (s32Ret == MI_SUCCESS)
    {
        void *pMapVir = g_mi_sys_internal_apis.mi_sys_Vmap(*phyAddr, u32Size, FALSE);

        *pVirAddr = (MI_VIRT)pMapVir;
    }

    return s32Ret;
}

MS_S32 MI_SYS_Cmdq_FreeMma(MS_PHYADDR phyAddr, MI_VIRT *pVirAddr)
{
    if (pVirAddr)
    {
        g_mi_sys_internal_apis.mi_sys_UnVmap(pVirAddr);
    }

    return MI_SYS_Mma_PrivateDevChnHeapFree2(E_MI_MODULE_ID_SYS, 0, -1, phyAddr);
}

void MI_SYS_Cmdq_AllocateBuffer(MHAL_CMDQ_Mmap_Info_t *pCmdqMmapInfo)
{
    MI_S32 s32Ret;
    int cmdQBufSizeTmp = gstMiSysModParam.cmdQBufSize;

    if (cmdQBufSizeTmp == 0)
    {
        return;
    }

    cmdQBufSizeTmp = (cmdQBufSizeTmp * 1024 + CMDQ_BUF_ALIGN - 1) / CMDQ_BUF_ALIGN * CMDQ_BUF_ALIGN;
    s32Ret = MI_SYS_Mma_ConfigDevChnPrivateHeap(E_MI_MODULE_ID_SYS, 0, -1, (MI_U8 *)"#CMDMEM", cmdQBufSizeTmp);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(99, "Config Cmdq buf error \n");
        return;
    }

    pCmdqMmapInfo->pCmdqMmapVirAddr = NULL;
    pCmdqMmapInfo->u32CmdqMmapSize = cmdQBufSizeTmp;
    pCmdqMmapInfo->nCmdqMmapMiuAddr = 0;
    pCmdqMmapInfo->AllocMma = MI_SYS_Cmdq_AllocMma;
    pCmdqMmapInfo->FreeMma = (void *)MI_SYS_Cmdq_FreeMma;
}

void MI_SYS_Cmdq_GetBufMap(MI_U32 *u32Size, MI_PHY *phyAddr)
{
    if (u32Size)
    {
        *u32Size = g_stCmdqMmap.u32CmdqMmapSize;
    }
    if (phyAddr)
    {
        *phyAddr = g_stCmdqMmap.nCmdqMmapMiuAddr;
    }
}

void MI_SYS_Cmdq_FreeBuffer(MHAL_CMDQ_Mmap_Info_t *pCmdqMmapInfo)
{
    CamOsRet_e eRet;

    if (pCmdqMmapInfo->pCmdqMmapVirAddr)
    {
        g_mi_sys_internal_apis.mi_sys_UnVmap(pCmdqMmapInfo->pCmdqMmapVirAddr);
    }

    eRet = MI_SYS_Mma_ConfigDevChnPrivateHeap(E_MI_MODULE_ID_SYS, 0, -1, (MI_U8 *)"#CMDMEM", 0);
    pCmdqMmapInfo->AllocMma = NULL;
    pCmdqMmapInfo->FreeMma = NULL;
    MI_SYS_BUG_ON(141, eRet != 0);
}

void MI_SYS_Cmdq_InitMmapInfo(void)
{
    CamOsMemset(&g_stCmdqMmap, 0, sizeof(g_stCmdqMmap));
    MI_SYS_Cmdq_AllocateBuffer(&g_stCmdqMmap);
    HAL_CMDQ_GetInternalApis()->mhal_cmdq_InitCmdqMmapInfo(&g_stCmdqMmap);
}

void MI_SYS_Cmdq_ExitMmapInfo(void)
{
    MI_S32 ret;

    ret = HAL_CMDQ_GetInternalApis()->mhal_cmdq_DeinitCmdqMmapInfo();
    MI_SYS_BUG_ON(156, ret != 0);
    MI_SYS_Cmdq_FreeBuffer(&g_stCmdqMmap);
    CamOsMemset(&g_stCmdqMmap, 0, sizeof(g_stCmdqMmap));
}

static void _MI_SYS_Cmdq_UnRefCmdq(MI_SYS_Cmdq_Info_t *pstCMDQ)
{
    MI_S32 refcnt;
    MHAL_CMDQ_CmdqInterface_t *pstOriginalCMDQ;

    MI_SYS_BUG_ON(166, !pstCMDQ || pstCMDQ->u32MagicNumber != __MI_SYS_CMDQ_MAGIC_NUM__);
    refcnt = CamOsAtomicDecReturn(&pstCMDQ->refCnt);
    MI_SYS_BUG_ON(168, refcnt < 0);
    if (refcnt == 0)
    {
        pstOriginalCMDQ = pstCMDQ->pstInterfaceData;
        HAL_CMDQ_GetInternalApis()->mhal_cmdq_EnableRunCmdInt(pstOriginalCMDQ, FALSE);
        pstOriginalCMDQ->MHAL_CMDQ_CmdqDeleteRunCmdIsrCallBack(pstOriginalCMDQ);
        DBG_KMSG(174, "[%s][%d] pstCMDQ[0x%px] s32CmdqId[%u]\n", __FUNCTION__, 174, pstCMDQ, pstCMDQ->s32CmdqId);
        pstOriginalCMDQ = pstCMDQ->pstInterfaceData;
        pstOriginalCMDQ->MHAL_CMDQ_CmdqDeleteIsrCallBack(pstOriginalCMDQ);
        HAL_CMDQ_GetInternalApis()->mhal_cmdq_ReleaseSysCmdqService(pstCMDQ->s32CmdqId);
        HAL_CMDQ_GetInternalApis()->mhal_cmdq_ReleaseId(pstCMDQ->s32CmdqId);
        CamOsMemRelease(pstCMDQ);
    }
}

static void _MI_SYS_Cmdq_RefCmdq(MI_SYS_Cmdq_Info_t *pstCMDQ)
{
    MI_S32 refcnt;

    MI_SYS_BUG_ON(186, !pstCMDQ || pstCMDQ->u32MagicNumber != __MI_SYS_CMDQ_MAGIC_NUM__);
    refcnt = CamOsAtomicIncReturn(&pstCMDQ->refCnt);
    if (refcnt > 100)
    {
        DBG_ERR(190, "Err: CMDQ[%d] refcnt abnormal value %d!!!\n", pstCMDQ->s32CmdqId, refcnt);
        MI_SYS_BUG(192);
    }
}

static MI_S32 MI_SYS_Cmdq_GetBridgeFreeCMDQId(MI_SYS_DevPass_t *pstDevPass, MI_S32 s32CmdqHwNum)
{
    MI_S32 s32CmdqFreeId = -1;
    MI_U32 u32Bridge     = 0;
    MI_U32 i             = 0;

    if (s32CmdqHwNum <= 4)
        return -1;

    switch (pstDevPass->pstModDev->eModuleId)
    {
        case E_MI_MODULE_ID_VENC:
        case E_MI_MODULE_ID_LDC:
        case E_MI_MODULE_ID_WBC:
        case E_MI_MODULE_ID_NIR:
            u32Bridge = 1;
            break;
        case E_MI_MODULE_ID_DISP:
        case E_MI_MODULE_ID_JPD:
        case E_MI_MODULE_ID_ISP:
        case E_MI_MODULE_ID_SCL:
            u32Bridge = 0;
            break;
        default:
            DBG_ERR(264, "Module (%d, %d, %d) not support cmdq!\n", pstDevPass->pstModDev->eModuleId,
                    pstDevPass->pstModDev->u8DevId, pstDevPass->u8PassId);
            MI_SYS_BUG(266);
            break;
    }

    for (i = u32Bridge * 4; i < (u32Bridge ? 8 : 4); i++)
    {
        s32CmdqFreeId = HAL_CMDQ_GetInternalApis()->mhal_cmdq_GetSpecificId(i);
        if (s32CmdqFreeId != -1)
            break;
    }

    return s32CmdqFreeId;
}

MI_S32 MI_SYS_Cmdq_GetFreeCMDQ(MI_SYS_DevPass_t *pstDevPass)
{
    MI_S32 s32CmdqFreeId;
    MI_S32 s32CmdqHwNum = HAL_CMDQ_GetInternalApis()->mhal_cmdq_GetCmdqHWNumber();

    s32CmdqFreeId = MI_SYS_Cmdq_GetBridgeFreeCMDQId(pstDevPass, s32CmdqHwNum);
    if (s32CmdqFreeId == -1)
        s32CmdqFreeId = HAL_CMDQ_GetInternalApis()->mhal_cmdq_GetFreeId();

    DBG_INFO(292, "eModuleId:%d u8DevId:%d s32CmdqFreeId:%d\n", pstDevPass->pstModDev->eModuleId, pstDevPass->pstModDev->u8DevId, s32CmdqFreeId);
    MI_SYS_BUG_ON(294, s32CmdqFreeId >= s32CmdqHwNum);
    return s32CmdqFreeId;
}

MI_SYS_Cmdq_Info_t *MI_SYS_Cmdq_GetCMDQ(MI_SYS_DevPass_t *pstDevPass)
{
    MI_SYS_ModDev_t *          pstModDev;
    MI_ModuleId_e              eModuleId;
    MI_U32                     u8DevId;
    MI_S32                     u8PassId;
    MI_SYS_Cmdq_Info_t *       pstCmdq = NULL;
    MHAL_CMDQ_BufDescript_t    stReqCmdqBuf;
    MHAL_CMDQ_CmdqInterface_t *pstOriginalCMDQ;
    MI_S32                     s32CmdqId;

    pstModDev = pstDevPass->pstModDev;
    eModuleId = pstModDev->eModuleId;
    u8DevId = pstModDev->u8DevId;
    u8PassId = pstDevPass->u8PassId;

    MI_SYS_BUG_ON(311, !pstDevPass);
    MI_SYS_BUG_ON(312, pstDevPass->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__);

    CamOsMemset(&stReqCmdqBuf, 0, sizeof(stReqCmdqBuf));
    if (_MI_SYS_IMPL_RejectCmdq(pstDevPass))
        return NULL;

    pstCmdq = CamOsMemAlloc(sizeof(MI_SYS_Cmdq_Info_t));
    if (!pstCmdq)
    {
        DBG_ERR(324, "cannot malloc cmdq instance\n");
        return NULL;
    }

    stReqCmdqBuf.u32CmdqBufSizeAlign = 4;
    switch (pstDevPass->pstModDev->eModuleId)
    {
        case E_MI_MODULE_ID_VENC:
        case E_MI_MODULE_ID_DISP:
        case E_MI_MODULE_ID_OS:
        case E_MI_MODULE_ID_LDC:
        case E_MI_MODULE_ID_JPD:
        case E_MI_MODULE_ID_ISP:
        case E_MI_MODULE_ID_SCL:
        case E_MI_MODULE_ID_WBC:
        case E_MI_MODULE_ID_NIR:
        case E_MI_MODULE_ID_PSPI:
            stReqCmdqBuf.u32CmdqBufSize = _MI_SYS_IMPL_DevPassCmdqBufSize(pstDevPass);
            break;
        default:
            DBG_ERR(345, "Module (%d, %d, %d) not support cmdq!\n", pstDevPass->pstModDev->eModuleId,
                    pstDevPass->pstModDev->u8DevId, pstDevPass->u8PassId);
            MI_SYS_BUG(347);
            break;
    }

    s32CmdqId = MI_SYS_Cmdq_GetFreeCMDQ(pstDevPass);
    if (s32CmdqId == -1)
    {
        DBG_ERR(353, "mod%u dev%u pass%u Unable to get free cmdq id\n", eModuleId, u8DevId, u8PassId);
        CamOsMemRelease(pstCmdq);
        return NULL;
    }

    pstCmdq->pstInterfaceData = HAL_CMDQ_GetInternalApis()->mhal_cmdq_GetSysCmdqService(s32CmdqId, &stReqCmdqBuf, FALSE);
    if (!pstCmdq->pstInterfaceData)
    {
        DBG_ERR(360, "MHAL_CMDQ_GetSysCmdqService err cmdq id:%d, module id %d, size %d\n", s32CmdqId,
                pstDevPass->pstModDev->eModuleId, stReqCmdqBuf.u32CmdqBufSize);
        HAL_CMDQ_GetInternalApis()->mhal_cmdq_ReleaseId(s32CmdqId);
        CamOsMemRelease(pstCmdq);
        return NULL;
    }

    DBG_KMSG(368, "[%s][%d] pstCmdq[0x%px] s32CmdqId[%u] eModuleId[%u] u8DevId[%u] u8PassId[%d]\n", __FUNCTION__, 368, pstCmdq, s32CmdqId, eModuleId, u8DevId, u8PassId);

    pstCmdq->s32CmdqId           = s32CmdqId;
    pstCmdq->bOnRuning           = FALSE;
    pstCmdq->u16LastKickOffFence = 0;
    pstCmdq->u32MagicNumber      = __MI_SYS_CMDQ_MAGIC_NUM__;
    CamOsAtomicSet(&pstCmdq->refCnt, 1);
    pstCmdq->u32TotalKickoffCnt          = 0;
    pstCmdq->u32TotalIdleBeforeKickoffCnt = 0;

    pstOriginalCMDQ = pstCmdq->pstInterfaceData;
    pstOriginalCMDQ->MHAL_CMDQ_SetTimeout(pstOriginalCMDQ, gstMiSysModParam.u32CmdqTimeout);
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
    MI_U32 u32SWDummyRegAddr;
    MI_U16 u16Fence;
    MS_BOOL bCMDQEmptyIdle;

    MI_SYS_BUG_ON(420, !pstCMDQ || pstCMDQ->u32MagicNumber != __MI_SYS_CMDQ_MAGIC_NUM__);

    pstOriginalCMDQ = pstCMDQ->pstInterfaceData;

    pstOriginalCMDQ->MHAL_CMDQ_IsCmdqEmptyIdle(pstOriginalCMDQ, &bCMDQEmptyIdle);
    if (bCMDQEmptyIdle)
    {
        pstCMDQ->u32TotalIdleBeforeKickoffCnt++;
    }
    pstCMDQ->u32TotalKickoffCnt++;

    u32SWDummyRegAddr = _MI_SYS_Cmdq_GetCmdqSWDummyRegAddr(pstCMDQ);
    u16Fence = pstCMDQ->u16LastKickOffFence + 1;
    HAL_CMDQ_GetInternalApis()->mhal_cmdq_WriteRegCmdqMaskWithInt(pstOriginalCMDQ, u32SWDummyRegAddr, u16Fence, 0xFFFF, E_MHAL_CMDQ_RUN_CMD_INT_SEL1);
    pstOriginalCMDQ->MHAL_CMDQ_KickOffCmdq(pstOriginalCMDQ);
    pstCMDQ->u16LastKickOffFence++;
    if (!pstCMDQ->bOnRuning)
    {
        DBG_KMSG(451, "CMDQ%px start to run!!!\n", pstCMDQ);
    }
    pstCMDQ->bOnRuning = TRUE;

    if (pstCMDQ->bPollNextFence)
    {
        pstCMDQ->bPollNextFence = FALSE;
        pstOriginalCMDQ->MHAL_CMDQ_CmdqPollRegBits(pstOriginalCMDQ, Hal_cmdq_GetDummyRegisterRiuAddr(pstCMDQ->s32CmdqId), u16Fence + 1, 0xFFFF, TRUE);
    }
}

MI_BOOL MI_SYS_Cmdq_IsSWFenceDone(MI_SYS_Cmdq_Info_t *pstCMDQ, MI_U16 u16SWFence)
{
    MHAL_CMDQ_CmdqInterface_t *pstOriginalCMDQ;
    MI_U16 u16HWReadBackFence;
    MS_BOOL bCMDQEmptyIdle;

    MI_SYS_BUG_ON(472, !pstCMDQ || pstCMDQ->u32MagicNumber != __MI_SYS_CMDQ_MAGIC_NUM__);

    if (!pstCMDQ->bOnRuning)
    {
        return TRUE;
    }

    if (!_MI_SYS_Cmdq_IsFenceGe(pstCMDQ->u16LastKickOffFence, u16SWFence))
    {
        DBG_INFO(483, "task fence(%08x) > u16LastKickOffFence(%08x)\n", u16SWFence, pstCMDQ->u16LastKickOffFence);
        return FALSE;
    }

    pstOriginalCMDQ = pstCMDQ->pstInterfaceData;
    pstOriginalCMDQ->MHAL_CMDQ_ReadDummyRegCmdq(pstOriginalCMDQ, &u16HWReadBackFence);
    if (!_MI_SYS_Cmdq_IsFenceGe(u16HWReadBackFence, u16SWFence))
    {
        pstOriginalCMDQ->MHAL_CMDQ_IsCmdqEmptyIdle(pstOriginalCMDQ, &bCMDQEmptyIdle);
        if (!bCMDQEmptyIdle)
        {
            return FALSE;
        }

        pstOriginalCMDQ->MHAL_CMDQ_ReadDummyRegCmdq(pstOriginalCMDQ, &u16HWReadBackFence);
        if (!_MI_SYS_Cmdq_IsFenceGe(u16HWReadBackFence, u16SWFence))
        {
            if (pstCMDQ->u16LastKickOffFence != u16HWReadBackFence)
            {
                DBG_WRN(502, "Abnormal: CMDQ is idle while u16LastKickOffFence is not written out{%08x:%08x:%08x}!!!\n", pstCMDQ->u16LastKickOffFence, u16HWReadBackFence, u16SWFence);
            }
        }
    }

    return TRUE;
}

void MI_SYS_Cmdq_DoneNotify(MI_U32 u32CmdqId, MHAL_CMDQ_RunCmdIntSel_e eIntSel, void *pData)
{
    MI_S32            s32CmdqId  = u32CmdqId;
    MI_SYS_DevPass_t *pstDevPass = (MI_SYS_DevPass_t *)pData;

    if (!pstDevPass)
    {
        DBG_WRN(518, "pData is null\n", s32CmdqId);
        return;
    }

    pstDevPass->u32CMDQISRCnt++;
    if (pstDevPass->stPassOpsInfo.WakeUpBySelf
        && pstDevPass->stPassOpsInfo.WakeUpBySelf(pstDevPass->pstModDev, pstDevPass->u8PassId, pstDevPass->pstModDev->pUsrData))
        return;

    pstDevPass->last_async_wakeup_event_NS = mi_sys_get_boot_time_in_ns();
    pstDevPass->u32ISRCnt++;
    CamOsConditionWakeUpAll(&pstDevPass->input_thread_waitqueue);
    CamOsConditionWakeUpAll(&pstDevPass->output_thread_waitqueue);
}

MI_S32 _MI_SYS_Cmdq_RegisterIsrCallBack(MI_SYS_Cmdq_Info_t *pstCMDQ, void *pData)
{
    MHAL_CMDQ_CmdqInterface_t *pstOriginalCMDQ;

    MI_SYS_BUG_ON(537, !pstCMDQ || pstCMDQ->u32MagicNumber != __MI_SYS_CMDQ_MAGIC_NUM__);
    pstOriginalCMDQ = pstCMDQ->pstInterfaceData;
    HAL_CMDQ_GetInternalApis()->mhal_cmdq_EnableRunCmdInt(pstOriginalCMDQ, TRUE);
    pstOriginalCMDQ->MHAL_CMDQ_CmdqRegisterRunCmdIsrCallBack(pstOriginalCMDQ, MI_SYS_Cmdq_DoneNotify, pData);
    return MI_SUCCESS;
}

MI_S32 MI_SYS_Cmdq_CalculatePts(MI_SYS_Cmdq_Info_t *pstCMDQ, MI_U16 u16SWFence, MI_U64 *pu64Pts, MI_BOOL bFinalRenderRoot)
{
    return MI_SUCCESS;
}

MI_S32 MI_SYS_Cmdq_Reset(MI_SYS_Cmdq_Info_t *pstCMDQ)
{
    MHAL_CMDQ_CmdqInterface_t *pstOriginalCMDQ;

    MI_SYS_BUG_ON(548, !pstCMDQ || pstCMDQ->u32MagicNumber != __MI_SYS_CMDQ_MAGIC_NUM__);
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
        pstDevPass->bNewEvent = TRUE;
        pstDevPass->pstLastCmdQ->s64StartResetTimeInNS = mi_sys_get_boot_time_in_ns();
        DBG_WRN(566, "CmdqId:%d, LastKickOffFence:%d, CmdqResetCount %d\n", s32CmdqId,
                pstDevPass->pstLastCmdQ->u16LastKickOffFence, pstDevPass->pstLastCmdQ->u16CmdqResetCount);
        CamOsConditionWakeUpAll(&pstDevPass->input_thread_waitqueue);
        CamOsConditionWakeUpAll(&pstDevPass->output_thread_waitqueue);
    }
}

MI_S32 MI_SYS_Cmdq_Suspend(void)
{
    if (HAL_CMDQ_GetInternalApis()->mhal_cmdq_Suspend())
    {
        return MI_ERR_SYS_FAILED;
    }

    return MI_SUCCESS;
}

MI_S32 MI_SYS_Cmdq_Resume(void)
{
    g_mi_sys_internal_apis.mi_sys_RecodeTimeStamp(586, "resume_cmdq_start+");
    if (HAL_CMDQ_GetInternalApis()->mhal_cmdq_Resume())
    {
        return MI_ERR_SYS_FAILED;
    }
    g_mi_sys_internal_apis.mi_sys_RecodeTimeStamp(591, "resume_cmdq_end+");

    return MI_SUCCESS;
}
