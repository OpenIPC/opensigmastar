#include "mi_sys_cmdq.h"
#include "mi_sys_impl.h"
#include "mi_sys_internal.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "cam_os_wrapper.h"
#include "mi_sys_inferGraph.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "mi_print.h"
#include "mi_sys_internal_rel.h"
#include "mi_sys_buf_mgr.h"
#include "mi_sys_proc_fs_internal.h"
#include "mi_sys_chunk.h"
#include "mi_sys_modparam.h"
#include "mi_sys_frc.h"
#include "mi_sys_mprotect.h"
#include "hal_cmdq_reg.h"
#include "hal_cmdq_misc.h"
#include "mi_sys_proc.h"
#include "mi_sys_common_param.h"
#include "mi_sys_mma.h"
#include "hal_cmdq.h"
#include "sys_macros.h"
#include "mi_sys_local.h"

#define CMDQ_BUF_ALIGN 0x2000

static MHAL_CMDQ_Mmap_Info_t g_stCmdqMmap;

MI_S32 g_s32CmdqId = -1;

extern struct CamOsListHead_t g_miSysModulePriMmaHeapDevList[E_MI_MODULE_ID_MAX];
extern CamOsMutex_t           gp_miSysModulePriMmaHeapDevListMute[E_MI_MODULE_ID_MAX];

void MI_SYS_CMDQ_DoneNotify(MI_U32 u32CmdqId, MHAL_CMDQ_RunCmdIntSel_e eIntSel, void *pData);

static MI_S32 _MI_SYS_CMDQ_RegisterIsrCallBack(MI_SYS_CMDQ_Info_t *pstCMDQ, void *pData);

static MI_U32 _MI_SYS_CMDQ_GetCmdqSWDummyRegAddr(MI_SYS_CMDQ_Info_t *pstCMDQ)
{
    MHAL_CMDQ_CmdqInterface_t *pstOriginalCMDQ = pstCMDQ->pstInterfaceData;

    return pstOriginalCMDQ->MHAL_CMDQ_CmdqGetSWDummyRegAddr(pstOriginalCMDQ);
}

MI_S32 MI_SYS_CMDQ_AllocMma(MS_U8 *pu8BufName, MS_U32 u32Size, MS_PHYADDR *phyAddr, MI_VIRT *pVirAddr)
{
    MI_S32 s32Ret;
    mi_sys_AllocInfo_t stAllocInfo;

    stAllocInfo.bTail = FALSE;
    stAllocInfo.u32Align = 16;
    s32Ret = MI_SYS_MMA_PrivateDevChnHeapAlloc2(E_MI_MODULE_ID_SYS, 0, -1, (MI_U8 *)"CMDMEM", pu8BufName, u32Size, phyAddr, &stAllocInfo);
    if (s32Ret == MI_SUCCESS)
    {
        void *pMapVir = g_miSysInternalApis.mi_sys_Vmap(*phyAddr, u32Size, FALSE);

        *pVirAddr = (MI_VIRT)pMapVir;
    }

    return s32Ret;
}

MS_S32 MI_SYS_CMDQ_FreeMma(MS_PHYADDR phyAddr, MI_VIRT *pVirAddr)
{
    if (pVirAddr)
    {
        g_miSysInternalApis.mi_sys_UnVmap(pVirAddr);
    }

    return MI_SYS_MMA_PrivateDevChnHeapFree2(E_MI_MODULE_ID_SYS, 0, -1, phyAddr);
}

void MI_SYS_CMDQ_AllocateBuffer(MHAL_CMDQ_Mmap_Info_t *pCmdqMmapInfo)
{
    MI_S32 s32Ret;
    MI_PHY u64PhysAddr = 0;
    int cmdQBufSizeTmp = g_stMiSysModParam.s32CmdQBufSize;
    struct CamOsListHead_t *pos;
    MI_SYS_IMPL_DevChnPrivateMMAHeap_t *pstDevChnPriMMAHeap;

    if (cmdQBufSizeTmp == 0)
    {
        return;
    }

    cmdQBufSizeTmp = (CMDQ_BUF_ALIGN - 1 + cmdQBufSizeTmp * 1024) / CMDQ_BUF_ALIGN * CMDQ_BUF_ALIGN;
    s32Ret = MI_SYS_MMA_ConfigDevChnPrivateHeap(E_MI_MODULE_ID_SYS, 0, -1, (MI_U8 *)"#CMDMEM", cmdQBufSizeTmp);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(95, "Config Cmdq buf error \n");
        return;
    }

    CamOsMutexLock(&gp_miSysModulePriMmaHeapDevListMute[E_MI_MODULE_ID_SYS]);
    CAM_OS_LIST_FOR_EACH(pos, &g_miSysModulePriMmaHeapDevList[E_MI_MODULE_ID_SYS])
    {
        pstDevChnPriMMAHeap = CAM_OS_CONTAINER_OF(pos, MI_SYS_IMPL_DevChnPrivateMMAHeap_t, stListDevChnHeap);
        if (CamOsStrncmp((char *)pstDevChnPriMMAHeap->au8MmaName, "CMDMEM", sizeof(pstDevChnPriMMAHeap->au8MmaName)) == 0)
        {
            u64PhysAddr = pstDevChnPriMMAHeap->stPrivHeapChunkMgr.phyBaseAddress;
            break;
        }
    }
    CamOsMutexUnlock(&gp_miSysModulePriMmaHeapDevListMute[E_MI_MODULE_ID_SYS]);

    pCmdqMmapInfo->nCmdqMmapMiuAddr = u64PhysAddr;
    pCmdqMmapInfo->u32CmdqMmapSize = cmdQBufSizeTmp;
    pCmdqMmapInfo->AllocMma = MI_SYS_CMDQ_AllocMma;
    pCmdqMmapInfo->FreeMma = (void *)MI_SYS_CMDQ_FreeMma;
}

void MI_SYS_CMDQ_GetBufMap(MI_U32 *u32Size, MI_PHY *phyAddr)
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

void MI_SYS_CMDQ_FreeBuffer(MHAL_CMDQ_Mmap_Info_t *pCmdqMmapInfo)
{
    CamOsRet_e eRet;

    eRet = MI_SYS_MMA_ConfigDevChnPrivateHeap(E_MI_MODULE_ID_SYS, 0, -1, (MI_U8 *)"#CMDMEM", 0);
    pCmdqMmapInfo->AllocMma = NULL;
    pCmdqMmapInfo->FreeMma = NULL;
    MI_SYS_BUG_ON(136, eRet != 0);
}

void MI_SYS_CMDQ_InitMmapInfo(void)
{
    CamOsMemset(&g_stCmdqMmap, 0, sizeof(g_stCmdqMmap));
    MI_SYS_CMDQ_AllocateBuffer(&g_stCmdqMmap);
    MHAL_CMDQ_GetApis()->mhal_cmdq_InitCmdqMmapInfo(&g_stCmdqMmap);
}

void MI_SYS_CMDQ_ExitMmapInfo(void)
{
    MI_S32 ret;

    ret = MHAL_CMDQ_GetApis()->mhal_cmdq_DeinitCmdqMmapInfo();
    MI_SYS_BUG_ON(151, ret != 0);
    MI_SYS_CMDQ_FreeBuffer(&g_stCmdqMmap);
    CamOsMemset(&g_stCmdqMmap, 0, sizeof(g_stCmdqMmap));
}

static void _MI_SYS_CMDQ_UnRefCmdq(MI_SYS_CMDQ_Info_t *pstCMDQ)
{
    MI_S32 refcnt;
    MHAL_CMDQ_CmdqInterface_t *pstOriginalCMDQ;

    MI_SYS_BUG_ON(161, !pstCMDQ || pstCMDQ->u32MagicNumber != __MI_SYS_CMDQ_MAGIC_NUM__);
    refcnt = CamOsAtomicDecReturn(&pstCMDQ->refCnt);
    MI_SYS_BUG_ON(163, refcnt < 0);
    if (refcnt == 0)
    {
        pstOriginalCMDQ = pstCMDQ->pstInterfaceData;
        MHAL_CMDQ_GetApis()->mhal_cmdq_EnableRunCmdInt(pstOriginalCMDQ, FALSE);
        pstOriginalCMDQ->MHAL_CMDQ_DeleteRunCmdIsrCallBack(pstOriginalCMDQ);
        DBG_KMSG(169, "[%s][%d] pstCMDQ[0x%px] s32CmdqId[%u]\n", __FUNCTION__, 169, pstCMDQ, pstCMDQ->s32CmdqId);
        pstOriginalCMDQ = pstCMDQ->pstInterfaceData;
        pstOriginalCMDQ->MHAL_CMDQ_DeleteIsrCallBack(pstOriginalCMDQ);
        MHAL_CMDQ_GetApis()->mhal_cmdq_ReleaseSysCmdqService(pstCMDQ->s32CmdqId);
        MHAL_CMDQ_GetApis()->mhal_cmdq_ReleaseId(pstCMDQ->s32CmdqId);
        CamOsMemRelease(pstCMDQ);
    }
}

static void _MI_SYS_CMDQ_RefCmdq(MI_SYS_CMDQ_Info_t *pstCMDQ)
{
    MI_S32 refcnt;

    MI_SYS_BUG_ON(181, !pstCMDQ || pstCMDQ->u32MagicNumber != __MI_SYS_CMDQ_MAGIC_NUM__);
    refcnt = CamOsAtomicIncReturn(&pstCMDQ->refCnt);
    if (refcnt > 100)
    {
        DBG_ERR(185, "Err: CMDQ[%d] refcnt abnormal value %d!!!\n", pstCMDQ->s32CmdqId, refcnt);
        MI_SYS_BUG(187);
    }
}

static MI_S32 _MI_SYS_CMDQ_GetBridgeFreeCMDQId(MI_SYS_IMPL_DevPass_t *pstDevPass, MI_S32 s32CmdqHwNum)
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
        case E_MI_MODULE_ID_VGE:
            u32Bridge = 0;
            break;
        default:
            DBG_ERR(257, "Module (%d, %d, %d) not support cmdq!\n", pstDevPass->pstModDev->eModuleId,
                    pstDevPass->pstModDev->u8DevId, pstDevPass->u8PassId);
            MI_SYS_BUG(259);
            break;
    }

    for (i = u32Bridge * 4; i < (u32Bridge ? 8 : 4); i++)
    {
        s32CmdqFreeId = MHAL_CMDQ_GetApis()->mhal_cmdq_GetSpecificId(i);
        if (s32CmdqFreeId != -1)
            break;
    }

    return s32CmdqFreeId;
}

MI_S32 MI_SYS_CMDQ_GetFreeCMDQ(MI_SYS_IMPL_DevPass_t *pstDevPass)
{
    MI_S32 s32CmdqFreeId;
    MI_S32 s32CmdqHwNum = MHAL_CMDQ_GetApis()->mhal_cmdq_GetCmdqHwNumber();

    s32CmdqFreeId = _MI_SYS_CMDQ_GetBridgeFreeCMDQId(pstDevPass, s32CmdqHwNum);
    if (s32CmdqFreeId == -1)
        s32CmdqFreeId = MHAL_CMDQ_GetApis()->mhal_cmdq_GetFreeId();

    DBG_INFO(285, "eModuleId:%d u8DevId:%d s32CmdqFreeId:%d\n", pstDevPass->pstModDev->eModuleId, pstDevPass->pstModDev->u8DevId, s32CmdqFreeId);
    MI_SYS_BUG_ON(287, s32CmdqFreeId >= s32CmdqHwNum);
    return s32CmdqFreeId;
}

MI_SYS_CMDQ_Info_t *MI_SYS_CMDQ_GetCMDQ(MI_SYS_IMPL_DevPass_t *pstDevPass)
{
    MI_SYS_IMPL_ModDev_t *          pstModDev;
    MI_ModuleId_e              eModuleId;
    MI_U32                     u8DevId;
    MI_S32                     u8PassId;
    MI_SYS_CMDQ_Info_t *       pstCmdq;
    MHAL_CMDQ_BufDescript_t    stReqCmdqBuf;
    MHAL_CMDQ_CmdqInterface_t *pstOriginalCMDQ;
    MI_S32                     s32CmdqId;

    MI_SYS_BUG_ON(304, !pstDevPass);
    MI_SYS_BUG_ON(305, pstDevPass->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__);

    pstModDev = pstDevPass->pstModDev;
    eModuleId = pstModDev->eModuleId;
    u8DevId = pstModDev->u8DevId;
    u8PassId = pstDevPass->u8PassId;

    CamOsMemset(&stReqCmdqBuf, 0, sizeof(stReqCmdqBuf));
    if (_MI_SYS_IMPL_RejectCmdq(pstDevPass))
        return NULL;

    pstCmdq = CamOsMemAlloc(sizeof(MI_SYS_CMDQ_Info_t));
    if (!pstCmdq)
    {
        DBG_ERR(322, "cannot malloc cmdq instance\n");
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
        case E_MI_MODULE_ID_VGE:
            stReqCmdqBuf.u32CmdqBufSize = _MI_SYS_IMPL_DevPassCmdqBufSize(pstDevPass);
            break;
        default:
            DBG_ERR(344, "Module (%d, %d, %d) not support cmdq!\n", pstDevPass->pstModDev->eModuleId,
                    pstDevPass->pstModDev->u8DevId, pstDevPass->u8PassId);
            MI_SYS_BUG(346);
            break;
    }

    s32CmdqId = MI_SYS_CMDQ_GetFreeCMDQ(pstDevPass);
    if (s32CmdqId == -1)
    {
        DBG_ERR(352, "mod%u dev%u pass%u Unable to get free cmdq id\n", eModuleId, u8DevId, u8PassId);
        CamOsMemRelease(pstCmdq);
        return NULL;
    }

    pstCmdq->pstInterfaceData = MHAL_CMDQ_GetApis()->mhal_cmdq_GetSysCmdqService(s32CmdqId, &stReqCmdqBuf, FALSE);
    if (!pstCmdq->pstInterfaceData)
    {
        DBG_ERR(359, "MHAL_CMDQ_GetSysCmdqService err cmdq id:%d, module id %d, size %d\n", s32CmdqId,
                pstDevPass->pstModDev->eModuleId, stReqCmdqBuf.u32CmdqBufSize);
        MHAL_CMDQ_GetApis()->mhal_cmdq_ReleaseId(s32CmdqId);
        CamOsMemRelease(pstCmdq);
        return NULL;
    }

    DBG_KMSG(366, "[%s][%d] pstCmdq[0x%px] s32CmdqId[%u] eModuleId[%u] u8DevId[%u] u8PassId[%d]\n", __FUNCTION__, 366, pstCmdq, s32CmdqId, eModuleId, u8DevId, u8PassId);

    pstCmdq->s32CmdqId           = s32CmdqId;
    pstCmdq->bOnRuning           = FALSE;
    pstCmdq->u16LastKickOffFence = 0;
    pstCmdq->u32MagicNumber      = __MI_SYS_CMDQ_MAGIC_NUM__;
    CamOsAtomicSet(&pstCmdq->refCnt, 1);
    pstCmdq->u32TotalKickoffCnt          = 0;
    pstCmdq->u32TotalIdleBeforeKickoffCnt = 0;

    pstOriginalCMDQ = pstCmdq->pstInterfaceData;
    pstOriginalCMDQ->MHAL_CMDQ_SetTimeout(pstOriginalCMDQ, g_stMiSysModParam.u32CmdqTimeout);
    pstOriginalCMDQ->MHAL_CMDQ_WriteDummyRegCmdq(pstOriginalCMDQ, 0);
    pstOriginalCMDQ->MHAL_CMDQ_KickOffCmdq(pstOriginalCMDQ);
    pstOriginalCMDQ->MHAL_CMDQ_RegisterIsrCallBack(pstOriginalCMDQ, MI_SYS_CMDQ_ResetIsrNotify, pstDevPass);
    _MI_SYS_CMDQ_RegisterIsrCallBack(pstCmdq, pstDevPass);

    return pstCmdq;
}

MI_SYS_CMDQ_Info_t *MI_SYS_CMDQ_DupCMDQ(MI_SYS_CMDQ_Info_t *pstSrcCMDQ)
{
    MI_SYS_CMDQ_Info_t *pstDstCMDQ = pstSrcCMDQ;

    if (pstSrcCMDQ)
        _MI_SYS_CMDQ_RefCmdq(pstSrcCMDQ);

    return pstDstCMDQ;
}

void MI_SYS_CMDQ_PutCMDQ(MI_SYS_CMDQ_Info_t *pstCMDQ)
{
    if (pstCMDQ)
        _MI_SYS_CMDQ_UnRefCmdq(pstCMDQ);
}

void MI_SYS_CMDQ_KickOffCMDQ(MI_SYS_CMDQ_Info_t *pstCMDQ, MI_BOOL bUpdatePtsFifo)
{
    MHAL_CMDQ_CmdqInterface_t *pstOriginalCMDQ;
    MI_U32 u32SWDummyRegAddr;
    MI_U16 u16Fence;
    MS_BOOL bCMDQEmptyIdle;

    MI_SYS_BUG_ON(418, !pstCMDQ || pstCMDQ->u32MagicNumber != __MI_SYS_CMDQ_MAGIC_NUM__);

    pstOriginalCMDQ = pstCMDQ->pstInterfaceData;

    pstOriginalCMDQ->MHAL_CMDQ_IsCmdqEmptyIdle(pstOriginalCMDQ, &bCMDQEmptyIdle);
    if (bCMDQEmptyIdle)
    {
        pstCMDQ->u32TotalIdleBeforeKickoffCnt++;
    }
    pstCMDQ->u32TotalKickoffCnt++;

    u32SWDummyRegAddr = _MI_SYS_CMDQ_GetCmdqSWDummyRegAddr(pstCMDQ);
    u16Fence = pstCMDQ->u16LastKickOffFence + 1;
    if (bUpdatePtsFifo)
    {
        MHAL_CMDQ_GetApis()->mhal_cmdq_SetPtsFrameIdx(pstOriginalCMDQ, u16Fence);
        MHAL_CMDQ_GetApis()->mhal_cmdq_WriteRegCmdqMaskWithInt(pstOriginalCMDQ, u32SWDummyRegAddr, u16Fence, 0xFFFF, E_MHAL_CMDQ_RUN_CMD_INT_SEL0);
    }
    else
    {
        MHAL_CMDQ_GetApis()->mhal_cmdq_WriteRegCmdqMaskWithInt(pstOriginalCMDQ, u32SWDummyRegAddr, u16Fence, 0xFFFF, E_MHAL_CMDQ_RUN_CMD_INT_SEL1);
    }
    pstOriginalCMDQ->MHAL_CMDQ_KickOffCmdq(pstOriginalCMDQ);
    pstCMDQ->u16LastKickOffFence++;
    if (!pstCMDQ->bOnRuning)
    {
        DBG_KMSG(449, "CMDQ%px start to run!!!\n", pstCMDQ);
    }
    pstCMDQ->bOnRuning = TRUE;

    if (pstCMDQ->bTimeoutByCmd)
    {
        pstCMDQ->bTimeoutByCmd = FALSE;
        pstOriginalCMDQ->MHAL_CMDQ_CmdqPollRegBits(pstOriginalCMDQ, u32SWDummyRegAddr, u16Fence + 1, 0xFFFF, TRUE);
    }
}

MI_BOOL MI_SYS_CMDQ_IsSWFenceDone(MI_SYS_CMDQ_Info_t *pstCMDQ, MI_U16 u16SWFence)
{
    MHAL_CMDQ_CmdqInterface_t *pstOriginalCMDQ;
    MI_U16 u16HWReadBackFence = 0;
    MS_BOOL bCMDQEmptyIdle;

    MI_SYS_BUG_ON(466, !pstCMDQ || pstCMDQ->u32MagicNumber != __MI_SYS_CMDQ_MAGIC_NUM__);

    if (!pstCMDQ->bOnRuning)
    {
        return TRUE;
    }

    if (!_MI_SYS_CMDQ_IsFenceGe(pstCMDQ->u16LastKickOffFence, u16SWFence))
    {
        DBG_INFO(477, "task fence(%08x) > u16LastKickOffFence(%08x)\n", u16SWFence, pstCMDQ->u16LastKickOffFence);
        return FALSE;
    }

    pstOriginalCMDQ = pstCMDQ->pstInterfaceData;
    pstOriginalCMDQ->MHAL_CMDQ_ReadDummyRegCmdq(pstOriginalCMDQ, &u16HWReadBackFence);
    if (!_MI_SYS_CMDQ_IsFenceGe(u16HWReadBackFence, u16SWFence))
    {
        pstOriginalCMDQ->MHAL_CMDQ_IsCmdqEmptyIdle(pstOriginalCMDQ, &bCMDQEmptyIdle);
        if (!bCMDQEmptyIdle)
        {
            return FALSE;
        }

        pstOriginalCMDQ->MHAL_CMDQ_ReadDummyRegCmdq(pstOriginalCMDQ, &u16HWReadBackFence);
        if (!_MI_SYS_CMDQ_IsFenceGe(u16HWReadBackFence, u16SWFence))
        {
            if (pstCMDQ->u16LastKickOffFence != u16HWReadBackFence)
            {
                DBG_WRN(496, "Abnormal: CMDQ is idle while u16LastKickOffFence is not written out{%08x:%08x:%08x}!!!\n", pstCMDQ->u16LastKickOffFence, u16HWReadBackFence, u16SWFence);
            }
        }
    }

    return TRUE;
}

void MI_SYS_CMDQ_DoneNotify(MI_U32 u32CmdqId, MHAL_CMDQ_RunCmdIntSel_e eIntSel, void *pData)
{
    MI_S32            s32CmdqId  = u32CmdqId;
    MI_SYS_IMPL_DevPass_t *pstDevPass = (MI_SYS_IMPL_DevPass_t *)pData;

    if (!pstDevPass)
    {
        DBG_WRN(511, "pData is null\n", s32CmdqId);
        return;
    }

    pstDevPass->u32CMDQISRCnt++;
    if (pstDevPass->stPassOpsInfo.WakeUpBySelf
        && pstDevPass->stPassOpsInfo.WakeUpBySelf(pstDevPass->pstModDev, pstDevPass->u8PassId, pstDevPass->pstModDev->pUsrData))
        return;

    pstDevPass->s64lastAsyncWakeupEventNs = _mi_sys_GetBootTimeInNs();
    pstDevPass->u32ISRCnt++;
    CamOsConditionWakeUpAll(&pstDevPass->pstInputThreadWaitqueue);
    CamOsConditionWakeUpAll(&pstDevPass->pstOutputThreadWaitqueue);
}

MI_S32 _MI_SYS_CMDQ_RegisterIsrCallBack(MI_SYS_CMDQ_Info_t *pstCMDQ, void *pData)
{
    MHAL_CMDQ_CmdqInterface_t *pstOriginalCMDQ;

    MI_SYS_BUG_ON(531, !pstCMDQ || pstCMDQ->u32MagicNumber != __MI_SYS_CMDQ_MAGIC_NUM__);
    pstOriginalCMDQ = pstCMDQ->pstInterfaceData;
    MHAL_CMDQ_GetApis()->mhal_cmdq_EnableRunCmdInt(pstOriginalCMDQ, TRUE);
    pstOriginalCMDQ->MHAL_CMDQ_RegisterRunCmdIsrCallBack(pstOriginalCMDQ, MI_SYS_CMDQ_DoneNotify, pData);
    return MI_SUCCESS;
}

MI_S32 MI_SYS_CMDQ_Reset(MI_SYS_CMDQ_Info_t *pstCMDQ)
{
    MHAL_CMDQ_CmdqInterface_t *pstOriginalCMDQ;

    MI_SYS_BUG_ON(542, !pstCMDQ || pstCMDQ->u32MagicNumber != __MI_SYS_CMDQ_MAGIC_NUM__);
    pstOriginalCMDQ = pstCMDQ->pstInterfaceData;
    pstOriginalCMDQ->MHAL_CMDQ_CmdqResetEngine(pstOriginalCMDQ);

    return MI_SUCCESS;
}

void MI_SYS_CMDQ_ResetIsrNotify(MI_U32 u32CmdqId, void *pData)
{
    MI_S32            s32CmdqId  = u32CmdqId;
    MI_SYS_IMPL_DevPass_t *pstDevPass = (MI_SYS_IMPL_DevPass_t *)pData;

    if (pstDevPass->pstLastCmdQ && pstDevPass->pstLastCmdQ->s32CmdqId == s32CmdqId && g_stMiSysModRefDbgParam.bEnableCmdqReset)
    {
        pstDevPass->pstLastCmdQ->bDelayReset = TRUE;
        pstDevPass->bNewEvent = TRUE;
        pstDevPass->pstLastCmdQ->s64StartResetTimeInNS = _mi_sys_GetBootTimeInNs();
        DBG_WRN(561, "CmdqId:%d, LastKickOffFence:%d, CmdqResetCount %d\n", s32CmdqId,
                pstDevPass->pstLastCmdQ->u16LastKickOffFence, pstDevPass->pstLastCmdQ->u16CmdqResetCount);
        CamOsConditionWakeUpAll(&pstDevPass->pstInputThreadWaitqueue);
        CamOsConditionWakeUpAll(&pstDevPass->pstOutputThreadWaitqueue);
    }
}

MI_S32 MI_SYS_CMDQ_Suspend(void)
{
    if (MHAL_CMDQ_GetApis()->mhal_cmdq_Suspend())
    {
        return MI_ERR_SYS_FAILED;
    }

    return MI_SUCCESS;
}

MI_S32 MI_SYS_CMDQ_Resume(void)
{
    g_miSysInternalApis.mi_sys_RecodeTimeStamp(581, "resume_cmdq_start+");
    if (MHAL_CMDQ_GetApis()->mhal_cmdq_Resume())
    {
        return MI_ERR_SYS_FAILED;
    }
    g_miSysInternalApis.mi_sys_RecodeTimeStamp(586, "resume_cmdq_end+");

    return MI_SUCCESS;
}

MI_S32 MI_SYS_CMDQ_CalculatePts(MI_SYS_CMDQ_Info_t *pstCMDQ, MI_U16 u16Fence, MI_U64 *u64TruePts, MI_BOOL bRoot)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U64 u64Pts = 0;
    MI_U32 u32Offset, u32CurCnt, u32Cnt = 0;
    MI_U8  u8FrameIdx = 0;

    if (!bRoot)
    {
        *u64TruePts = pstCMDQ->u64LastPts;
        return MI_SUCCESS;
    }

    if (!MHAL_CMDQ_GetApis()->hal_cmdq_GetPtsFifoItem(pstCMDQ->s32CmdqId, &u32Cnt, &u8FrameIdx))
    {
        DBG_WRN(612, "fifo(%d) has no item\n", pstCMDQ->s32CmdqId);
        goto ITEM_DROP;
    }

    if (u8FrameIdx != (MI_U8)u16Fence)
    {
        DBG_WRN(619, "index(0x%x) not match fence(0x%x)\n", u8FrameIdx, u16Fence);
        goto ITEM_DROP;
    }

    MHAL_CMDQ_GetApis()->hal_cmdq_PopPtsFifoItem(pstCMDQ->s32CmdqId);
    u32CurCnt = MHAL_CMDQ_GetApis()->hal_cmdq_GetPtsCounterVal(pstCMDQ->s32CmdqId);
    g_miSysInternalApis.mi_sys_GetCurPts(&u64Pts);
    u32Offset   = u32Cnt < u32CurCnt ? u32CurCnt - u32Cnt : 0xFFFFFFFF - (u32Cnt - u32CurCnt);
    *u64TruePts = u64Pts - u32Offset;
    DBG_INFO(632, "idx=%d pts=%llu\n", u8FrameIdx, u64Pts);
    goto EXIT;

ITEM_DROP:
    if (pstCMDQ->u64LastPts > pstCMDQ->u64LastLastPts)
    {
        *u64TruePts = pstCMDQ->u64LastPts + (pstCMDQ->u64LastPts - pstCMDQ->u64LastLastPts);
    }
    else
    {
        g_miSysInternalApis.mi_sys_GetCurPts(u64TruePts);
    }
    s32Ret = MI_ERR_SYS_FAILED;

EXIT:
    pstCMDQ->u64LastLastPts = pstCMDQ->u64LastPts;
    pstCMDQ->u64LastPts     = *u64TruePts;
    return s32Ret;
}
