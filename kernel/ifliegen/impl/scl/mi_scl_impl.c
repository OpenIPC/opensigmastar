#include <linux/errno.h>
#include "cam_os_wrapper.h"
#include "cam_os_util_list.h"
#include "cam_proc_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_common_internal.h"
#include "mi_print.h"
#include "mhal_common.h"
#include "mi_sys_datatype.h"
#include "mi_scl_datatype.h"
#include "mhal_cmdq.h"
#include "mi_sys_internal_rel.h"
#include "mi_sys_internal.h"
#include "mi_common_modparam.h"
#include "mi_rgn_datatype_internal.h"
#include "mi_rgn_internal.h"
#include "hal_scl_platform.h"
#include "hal_scl_utility.h"
#include "hal_scl_irq.h"
#include "hal_scl_chip.h"
#include "mi_scl_impl_datatype.h"
#include "mi_scl_impl.h"
#include "mi_scl_trans.h"
#include "mi_scl_check.h"
#include "mi_scl_drvcfg.h"
#include "mi_scl_modparam.h"
#include "mi_scl_pass.h"
#include "scl_macros.h"

#define MI_SCL_PLATFORM_SUPPORT_STRETCH 1
#define MI_SCL_DIRECT_OSD_BUF_MAX_NUM   8
#define MI_SCL_DIRECT_STRIDE_ALIGN      16
#define MI_SCL_DIRECT_PLANE_MAX_NUM     2
#define MI_SCL_TIME_STAMP_VSYNC         0x8A

#define MI_SCL_IMPL_TIME_US(time) ((MI_U64)(time).nSec * 1000000 + (time).nNanoSec / 1000)

static void _MI_SCL_IMPL_PrintMultiRingEntryInfo(MI_U32 u32EntryId, MI_SCL_IMPL_MultiRingEntryInfoRes_t *pstEntryInfo)
{
    MI_U32 u32PlaneId;

    MI_SCL_DBG(45, 1, 1, "EntryId %u, Fidx: 0x%x, ChnId: 0x%x, Status: 0x%x,\n", u32EntryId, pstEntryInfo->u32EntryFrameIdx,
               pstEntryInfo->u32EntryChnIdx, pstEntryInfo->eEntryStatus);
    for (u32PlaneId = 0; u32PlaneId < 2; u32PlaneId++)
    {
        MI_SCL_DBG(50, 1, 1, "plane[%u] start 0x%llx, size 0x%x\n", u32PlaneId, pstEntryInfo->au64EntryStart[u32PlaneId],
                   pstEntryInfo->au32EntrySize[u32PlaneId]);
    }
}

static void _MI_SCL_IMPL_PrintMultiRingInfo(MI_SCL_IMPL_MultiRingInfoRes_t *pstMultRingInfo)
{
    MI_U32 u32EntryId;
    MI_SCL_IMPL_ModuleDbglAttr_t *pstModuleDbgAttr = gp_stSclModDbgParams->pstModuleDbgAttr;

    MI_SCL_DBG(59, 1, 1,
               "Port %d, Lct: 0x%x, Fidx: 0x%x, MFidx: 0x%x, ChnId: 0x%x, CurEntryId: 0x%x, CurEntryYAddr: 0x%llx, On: %d, PlaneNum: %u\n",
               pstModuleDbgAttr->u8MultiringRunPort, pstMultRingInfo->u16LineCnt, pstMultRingInfo->u16FrameIdx,
               pstMultRingInfo->u16MultiRingFrameIdx, pstMultRingInfo->u16MultiRingChnIdx, pstMultRingInfo->stCurEntry.u32EntryIdx,
               pstMultRingInfo->stCurEntry.au64EntryAddr[0], pstMultRingInfo->bMultiRingOn, pstMultRingInfo->u32PlaneNum);
    for (u32EntryId = 0; u32EntryId < MI_SCL_MULTI_RING_ENTRY_NUM; u32EntryId++)
    {
        _MI_SCL_IMPL_PrintMultiRingEntryInfo(u32EntryId, &pstMultRingInfo->astEntry[u32EntryId]);
    }
}

static void _MI_SCL_IMPL_GetMultiRingDebugInfo(MI_SCL_DEV devId)
{
    MI_SCL_IMPL_MultiRingInfoRes_t stMultRingInfo;
    MI_SCL_IMPL_ModuleDbglAttr_t *pstModuleDbgAttr = gp_stSclModDbgParams->pstModuleDbgAttr;

    CamOsMemset(&stMultRingInfo, 0, sizeof(stMultRingInfo));
    HAL_SCL_CHIP_GetMultiRingHwInfo(&stMultRingInfo, pstModuleDbgAttr->u8MultiringRunPort);
    _MI_SCL_IMPL_PrintMultiRingInfo(&stMultRingInfo);
}

static void _MI_SCL_IMPL_Isr(MI_U32 irq, void *data)
{
    MI_SCL_IMPL_IsrAttr_t *pstSclIsrAttr = (MI_SCL_IMPL_IsrAttr_t *)data;
    MI_SCL_IMPL_DevRes_t *pstCurDevRes = &g_stSclModRes.stDevRes[pstSclIsrAttr->devId];
    MI_SCL_IMPL_DevDbgAttr_t *pstDevDbgAttr = &gp_stSclModDbgParams->pstModuleDbgAttr->stDevDbgAttr[pstSclIsrAttr->devId];
    MI_SCL_IMPL_ModuleDbglAttr_t *pstModuleDbgAttr = gp_stSclModDbgParams->pstModuleDbgAttr;
    MI_SCL_IMPL_DevRes_t *pstMainDevRes;
    MHalSclIrqStatus_e eIrqStatus;
    MI_U8 i;
    MI_U64 u64Time;
    MI_S32 s32Ret;

    CamOsMemset(&eIrqStatus, 0, sizeof(eIrqStatus));
    eIrqStatus = MI_SCL_DRVCFG_CheckIrq(&pstSclIsrAttr->stMhalIrqCfg);
    pstSclIsrAttr->eSclIrqStatus = eIrqStatus;
    {
        CamOsTimespec_t stTime1;

        CamOsGetMonotonicTime(&stTime1);
        u64Time = MI_SCL_IMPL_TIME_US(stTime1);
    }
    MI_SCL_DBG(104, pstDevDbgAttr->u32Dbglev, MI_SCL_DEV_DBG_ISR, "dev%d irqstatus %d mode:%d time %llu\n", pstCurDevRes->devId, eIrqStatus,
               pstSclIsrAttr->stMhalIrqCfg.enInputMode, u64Time);
    if (eIrqStatus == E_MHAL_SCL_IRQ_NONE)
    {
        return;
    }
    pstMainDevRes = &g_stSclModRes.stDevRes[pstCurDevRes->mainDevId];
    if ((pstCurDevRes->stSclDevAttr.u32NeedUseHWOutPortMask & E_MI_SCL_HWSCL0)
        && (pstModuleDbgAttr->bMultiCheck || (pstDevDbgAttr->u32Dbglev & MI_SCL_DEV_DBG_RING)))
    {
        MI_U16 u16HWfence;
        MI_SCL_IMPL_MultiRingInfoRes_t stMultRingInfo;

        u16HWfence = pstCurDevRes->pstCmdQInf ? MI_SCL_DRVCFG_ReadFence(pstCurDevRes->pstCmdQInf) : 0xffff;
        CamOsMemset(&stMultRingInfo, 0, sizeof(stMultRingInfo));
        MI_SCL_DBG(120, pstDevDbgAttr->u32Dbglev, MI_SCL_DEV_DBG_RING, "t:%llu ISR Dev%d, Stat: %d, Hfs: %u\n", u64Time, pstCurDevRes->devId,
                   eIrqStatus, u16HWfence);
        HAL_SCL_CHIP_GetMultiRingHwInfo(&stMultRingInfo, pstModuleDbgAttr->u8MultiringRunPort);
        s32Ret = MI_SCL_CHECK_MultiRingInfo(MI_SCL_DEV_DBG_RING, &stMultRingInfo);
        if ((pstDevDbgAttr->u32Dbglev & MI_SCL_DEV_DBG_RING) || s32Ret != MI_SUCCESS)
        {
            _MI_SCL_IMPL_PrintMultiRingInfo(&stMultRingInfo);
        }
    }
    if (eIrqStatus & E_MHAL_SCL_IRQ_VSYNC)
    {
        pstSclIsrAttr->u32VsyncCnt++;
        if (pstSclIsrAttr->u32VsyncCnt == 1)
        {
            g_miSysInternalApis.mi_sys_RecodeTimeStamp(MI_SCL_TIME_STAMP_VSYNC, "E_MHAL_SCL_IRQ_VSYNC");
        }
    }
    for (i = 0; i < MI_SCL_OUTPUT_PORT_MAX_NUM; i++)
    {
        if (eIrqStatus & (E_MHAL_SCL_IRQ_MATCHLINE_0 << i))
        {
            pstSclIsrAttr->u32LowLatencyIsrCnt[i]++;
            g_miSysInternalApis.mi_sys_GetCurPts(&pstSclIsrAttr->u64FrameDoneTime);
            g_miSysInternalApis.mi_sys_NotifyWakeupIsrEvent(pstMainDevRes->hMiDev, 0, -1, TRUE);
        }
    }
    if (eIrqStatus & E_MHAL_SCL_IRQ_DOUBLE_VSYNC)
    {
        pstSclIsrAttr->u32DoubleVsyncCnt++;
    }
    if (eIrqStatus & E_MHAL_SCL_IRQ_FRAMEDROP)
    {
        if (pstCurDevRes->pstCmdQInf)
        {
            MI_U8 u8DropFifoNodeId = 0;

            if (MI_SCL_PASS_GetDropFifoEmptyNode(pstCurDevRes->stSclDropFence, &u8DropFifoNodeId) == MI_SUCCESS)
            {
                MI_U16 u16DropFence = MI_SCL_DRVCFG_ReadFence(pstCurDevRes->pstCmdQInf);

                MI_SCL_PASS_PushDropFifo(pstCurDevRes->stSclDropFence, u8DropFifoNodeId, u16DropFence);
            }
        }
        pstSclIsrAttr->u32FrameDropCnt++;
    }
    if (eIrqStatus & E_MHAL_SCL_IRQ_CRC_FAIL)
    {
        pstSclIsrAttr->u32CrcFailCnt++;
    }
    if (eIrqStatus & (E_MHAL_SCL_IRQ_FRAMEDONE | E_MHAL_SCL_IRQ_FRAMEDROP))
    {
        CamOsTimespec_t stTime1;

        pstSclIsrAttr->u32FrameDoneCnt++;
        CamOsGetMonotonicTime(&stTime1);
        pstSclIsrAttr->u64FrameDoneTime = MI_SCL_IMPL_TIME_US(stTime1);
        MI_SCL_DBG(185, pstDevDbgAttr->u32Dbglev, MI_SCL_DEV_DBG_ISR, "dev%d scl donecnt %d status %d time %llu\n", pstCurDevRes->devId,
                   pstSclIsrAttr->u32FrameDoneCnt, eIrqStatus, pstSclIsrAttr->u64FrameDoneTime);
        g_miSysInternalApis.mi_sys_GetCurPts(&pstSclIsrAttr->u64FrameDoneTime);
        g_miSysInternalApis.mi_sys_NotifyWakeupIsrEvent(pstMainDevRes->hMiDev, 0, -1, FALSE);
    }
}

static MI_BOOL _MI_SCL_IMPL_NeedIndividualWorkThread(MI_SYS_DRV_HANDLE hDrvHandle, MI_U32 *pu32DummySyncRegAddr, void *pUsrData)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = (MI_SCL_IMPL_DevRes_t *)pUsrData;

    return pstDevRes->bNeedIndividual;
}

static MI_BOOL _MI_SCL_IMPL_RejectCmdq(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId, MI_U32 *pu32CmdqSize, void *pUsrData)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = (MI_SCL_IMPL_DevRes_t *)pUsrData;
    MI_SCL_IMPL_DevDbgAttr_t *pstDevDbgAttr = &gp_stSclModDbgParams->pstModuleDbgAttr->stDevDbgAttr[pstDevRes->devId];

    if (pstDevDbgAttr->bUseCmdq == TRUE)
    {
        *pu32CmdqSize = pstDevDbgAttr->u32CMDQ_SIZE;
        return FALSE;
    }

    return TRUE;
}

static MI_S32 _MI_SCL_IMPL_OnGetInputPortBindCapability(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort,
                                                        mi_sys_BindChnPort_t *pstChnPeerOutputPort, mi_sys_PortBindCaps_t *pstPortBindCaps,
                                                        void *pUsrData)
{
    MI_SCL_IMPL_ChnRes_t *pstChnRes;

    if (!MI_SCL_DEV_CREATED(pstChnCurInputPort->u8DevId) || !MI_SCL_CHN_CREATED(pstChnCurInputPort->u8DevId, pstChnCurInputPort->u16ChnId))
    {
        DBG_ERR(247, "Dev%d chn%d not create\n", pstChnCurInputPort->u8DevId, pstChnCurInputPort->u16ChnId);
        return MI_ERR_SCL_INVALID_DEVID;
    }
    pstChnRes = g_stSclModRes.stDevRes[pstChnCurInputPort->u8DevId].pstChnRes[pstChnCurInputPort->u16ChnId];
    pstPortBindCaps->u16ExtSupportedBindMode = 0;
    if (HAL_SCL_PLATFORM_SupportInputImiEmiMode(pstChnRes->eSrcSelect) == TRUE
        || HAL_SCL_PLATFORM_SupportInputIspRealTime(pstChnRes->eSrcSelect) == TRUE
        || HAL_SCL_PLATFORM_SupportInputYuvRealTime(pstChnRes->eSrcSelect) == TRUE
        || HAL_SCL_PLATFORM_SupportInputHvpRealTime(pstChnRes->eSrcSelect) == TRUE)
    {
        pstPortBindCaps->u16ExtSupportedBindMode |= E_MI_SYS_BIND_TYPE_REALTIME;
    }
    if (HAL_SCL_PLATFORM_SupportInputBufferConfig(pstChnRes->eSrcSelect) == TRUE)
    {
        pstPortBindCaps->u16ExtSupportedBindMode |= E_MI_SYS_BIND_TYPE_FRAME_BASE | E_MI_SYS_BIND_TYPE_HW_AUTOSYNC;
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_SCL_IMPL_OnGetOutputPortBindCapability(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort,
                                                         mi_sys_BindChnPort_t *pstChnPeerInputPort, mi_sys_PortBindCaps_t *pstPortBindCaps,
                                                         void *pUsrData)
{
    MI_SCL_IMPL_OutputRes_t *pstOutputRes;

    if (MI_SCL_DEV_CREATED(pstChnCurOutputPort->u8DevId) && MI_SCL_CHN_CREATED(pstChnCurOutputPort->u8DevId, pstChnCurOutputPort->u16ChnId))
    {
        pstOutputRes = &g_stSclModRes.stDevRes[pstChnCurOutputPort->u8DevId]
                            .pstChnRes[pstChnCurOutputPort->u16ChnId]
                            ->stOutputPortRes[pstChnCurOutputPort->u8PortId];
        pstPortBindCaps->u16ExtSupportedBindMode = E_MI_SYS_BIND_TYPE_FRAME_BASE | E_MI_SYS_BIND_TYPE_REALTIME | E_MI_SYS_BIND_TYPE_HW_AUTOSYNC;
        if (HAL_SCL_PLATFORM_SupportOutputRing(pstOutputRes->eMhalDmaPortId) == TRUE)
        {
            pstPortBindCaps->u16ExtSupportedBindMode |= E_MI_SYS_BIND_TYPE_HW_RING;
        }

        return MI_SUCCESS;
    }
    DBG_ERR(287, "Dev%d chn%d not create\n", pstChnCurOutputPort->u8DevId, pstChnCurOutputPort->u16ChnId);

    return MI_ERR_SCL_INVALID_DEVID;
}

static MI_U32 _MI_SCL_IMPL_OnGetPassInputPortNum(void)
{
    return MI_SCL_INPUT_PORT_MAX_NUM;
}

static MI_U32 _MI_SCL_IMPL_GetPassOutputPortNum(void)
{
    return MI_SCL_OUTPUT_PORT_MAX_NUM;
}

MI_S32 MI_SCL_IMPL_AllocRamBuf(MI_U8 u8PortId, MI_SCL_IMPL_ChnRes_t *pstChnRes)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U8 u8BufName[128] = {0};
    MI_U32 u32RamSize = 0;
    MI_SCL_IMPL_DevRes_t *pstDevRes = &g_stSclModRes.stDevRes[pstChnRes->devId];
    MI_SCL_IMPL_OutputRes_t *pstOutputPortRes = &pstChnRes->stOutputPortRes[u8PortId];
    MI_PHY phyAddr = 0;
    MI_SYS_WindowSize_t stSCLOutputSize;
    MI_U16 u16RingLine = 0;
    MI_U16 u16RingWidth = 0;
    HAL_SCL_CHIP_RamType_e eRam = HAL_SCL_PLATFORM_SupportEmiImi();

    MI_SCL_DRVCFG_GetRingLineCnt(pstDevRes->au16RingLineCnt[u8PortId], eRam, pstOutputPortRes->stOutputBufferInfo.ePixelFormat,
                                 pstOutputPortRes->stOutputBufferInfo.stBufferRect.u16Height, &u16RingLine);
    u16RingLine = ALIGN_UP_DIV(u16RingLine, pstOutputPortRes->stOutputSizeBufAlign.u16BufVAlignment);
    if (pstDevRes->au16RingLineCnt[u8PortId] != u16RingLine)
    {
        pstDevRes->au16RingLineCnt[u8PortId] = u16RingLine;
        DBG_KMSG(337, "update RingLingCnt[%d] %d\n", u8PortId, u16RingLine);
    }
    if (!MI_SCL_CHECK_RingLineCntValid(&pstOutputPortRes->stBindModeInfo, pstDevRes->au16RingLineCnt[u8PortId]))
    {
        DBG_ERR(342, "ringline cnt %d invalid!\n", u16RingLine);
        goto EXIT;
    }
    MI_SCL_DRVCFG_GetRingMaxWidth(pstDevRes->au16RingMaxWidth[u8PortId], pstOutputPortRes->eHWSclId, &u16RingWidth);
    u16RingWidth = ALIGN_UP_DIV(u16RingWidth, pstOutputPortRes->stOutputSizeBufAlign.u16BufHAlignment);
    if (pstDevRes->au16RingMaxWidth[u8PortId] != u16RingWidth)
    {
        pstDevRes->au16RingMaxWidth[u8PortId] = u16RingWidth;
        DBG_KMSG(352, "update u16RingWidth[%d] %d\n", u8PortId, u16RingWidth);
    }
    if (!MI_SCL_CHECK_RingMaxWidthValid(pstOutputPortRes, pstDevRes->au16RingMaxWidth[u8PortId]))
    {
        DBG_ERR(357, "ring max width %d invalid!\n", pstDevRes->au16RingMaxWidth[u8PortId]);
        goto EXIT;
    }
    CamOsMemset(&stSCLOutputSize, 0, sizeof(stSCLOutputSize));
    stSCLOutputSize.u16Width = pstDevRes->au16RingMaxWidth[u8PortId];
    stSCLOutputSize.u16Height = pstOutputPortRes->stOutputBufferInfo.stBufferRect.u16Height;
    s32Ret = MI_SCL_TRANS_GetSclRamSize(pstDevRes->au16RingLineCnt[u8PortId], pstOutputPortRes->stOutputBufferInfo.ePixelFormat, &stSCLOutputSize,
                                        0, &pstOutputPortRes->stOutputSizeBufAlign, &u32RamSize);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(372, "pixel %d no support\n", pstOutputPortRes->stOutputBufferInfo.ePixelFormat);
        goto EXIT;
    }
    CamOsSprintf(u8BufName, "scl%d_%d_ram", pstChnRes->devId, u8PortId);
    s32Ret = g_miSysInternalApis.mi_sys_MmaAlloc(NULL, u8BufName, u32RamSize, &phyAddr);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(384, "dev%d alloc ram buf size %d fail! ret %x\n", pstChnRes->devId, u32RamSize, s32Ret);
        goto EXIT;
    }
    g_miSysInternalApis.mi_sys_MemsetPa(phyAddr, 0, u32RamSize);
    pstDevRes->aphyRamAddr[u8PortId] = phyAddr;
    pstDevRes->au32RamSize[u8PortId] = u32RamSize;
    DBG_KMSG(392, "phyAddr[%d] 0x%llx   RamSize %d\n", u8PortId, pstDevRes->aphyRamAddr[u8PortId], pstDevRes->au32RamSize[u8PortId]);

EXIT:
    return s32Ret;
}

void MI_SCL_IMPL_FreeRamBuf(MI_SCL_DEV DevId)
{
    MI_U8 u8PortId;
    MI_SCL_IMPL_DevRes_t *pstDevRes = &g_stSclModRes.stDevRes[DevId];

    for (u8PortId = 0; u8PortId < MI_SCL_OUTPUT_PORT_MAX_NUM; u8PortId++)
    {
        if (pstDevRes->aphyRamAddr[u8PortId])
        {
            g_miSysInternalApis.mi_sys_MmaFree(pstDevRes->aphyRamAddr[u8PortId]);
        }
    }
}

static MI_S32 _MI_SCL_IMPL_CreatExternChn(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_SYS_ChnPort_t stChnPort;
    MI_SCL_ChannelAttr_t stSclChnAttr;

    CamOsMemset(&stChnPort, 0, sizeof(stChnPort));
    CamOsMemset(&stSclChnAttr, 0, sizeof(stSclChnAttr));
    s32Ret |= MI_SCL_IMPL_CreateChannel(DevId, ChnId, &stSclChnAttr);
    s32Ret |= MI_SCL_IMPL_StartChannel(DevId, ChnId);
    s32Ret |= MI_SCL_IMPL_EnableOutputPort(DevId, ChnId, 0);
    stChnPort.eModId = E_MI_MODULE_ID_SCL;
    stChnPort.u32DevId = DevId;
    stChnPort.u32ChnId = ChnId;
    stChnPort.u32PortId = 0;
    s32Ret |= g_miSysInternalApis.mi_sys_SetChnOutputPortDepth(&stChnPort, 1, 2);

    return s32Ret;
}

static MI_S32 _MI_SCL_IMPL_DestroyExternChn(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret |= MI_SCL_IMPL_DisableOutputPort(DevId, ChnId, 0);
    s32Ret |= MI_SCL_IMPL_StopChannel(DevId, ChnId);
    s32Ret |= MI_SCL_IMPL_DestroyChannel(DevId, ChnId, FALSE);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_WRN(453, "Dev%d Chn%d DestroyExternChn fail\n", DevId, ChnId);
    }

    return s32Ret;
}

static MI_S32 _MI_SCL_IMPL_SetDevInitParam(MI_SCL_IMPL_DevRes_t *pstDevRes)
{
    MI_SCL_CHANNEL chnId;
    MI_S32 s32Ret = MI_SUCCESS;
    MI_SCL_IMPL_DevDbgAttr_t *pstDevDbgAttr = &gp_stSclModDbgParams->pstModuleDbgAttr->stDevDbgAttr[pstDevRes->devId];
    MI_SCL_PORT portId;

    pstDevRes->u8InitAtomValue = pstDevDbgAttr->au8ChnMaxEnqTasks[0];
    pstDevRes->bNeedIndividual = TRUE;
    pstDevRes->u32SquenceNumber = -1;
    pstDevRes->u32RingSclId = -1;
    pstDevRes->u16LastDequeFenceId = 0;
    for (chnId = 0; chnId < MI_SCL_CHN_MAX_NUM; chnId++)
    {
        pstDevRes->pstChnnRwMutex[chnId] = CamOsMemAlloc(sizeof(CamOsRwsem_t));
        if (!pstDevRes->pstChnnRwMutex[chnId])
        {
            DBG_ERR(478, "dev %d chnid %d, Alloc fail\n", pstDevRes->devId, chnId);
            s32Ret = MI_ERR_SCL_NOMEM;
            goto EXIT;
        }
        CamOsRwsemInit(pstDevRes->pstChnnRwMutex[chnId]);
    }
    for (portId = 0; portId < MI_SCL_OUTPUT_PORT_MAX_NUM; portId++)
    {
        MI_SCL_IMPL_HWSclDbgAttr_t *pstHWSclDbgAttr = &gp_stSclModDbgParams->pstModuleDbgAttr->stHWSclDbgAttr[portId];

        pstDevRes->au16RingLineCnt[portId] = pstHWSclDbgAttr->u16RingLineCnt;
        pstDevRes->au16RingMaxWidth[portId] = pstHWSclDbgAttr->u16RingMaxWidth;
    }

EXIT:
    return s32Ret;
}

static MI_S32 _MI_SCL_IMPL_SetChnInitParam(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId)
{
    MI_SCL_PORT portId;
    MI_U8 u8SclId = 0;
    MI_U8 u8SrcSelectId;
    MI_SCL_IMPL_DevRes_t *pstDevRes = &g_stSclModRes.stDevRes[DevId];
    MI_SCL_IMPL_ChnRes_t *pstChnRes = pstDevRes->pstChnRes[ChnId];
    MI_SCL_IMPL_DevDbgAttr_t *pstDevDbgAttr = &gp_stSclModDbgParams->pstModuleDbgAttr->stDevDbgAttr[DevId];

    for (u8SrcSelectId = 0; u8SrcSelectId < E_MI_SCL_SRC_FROM_MAX; u8SrcSelectId++)
    {
        MI_U32 u32SrcSelect = 1 << u8SrcSelectId;

        if (pstDevRes->u32SclSrcMask & u32SrcSelect)
        {
            pstChnRes->eSrcSelect = u8SrcSelectId;
            break;
        }
    }
    pstChnRes->u32NeedUseHWOutPortMask = pstDevRes->stSclDevAttr.u32NeedUseHWOutPortMask;
    MI_SCL_DRVCFG_ChnAttachScl(pstChnRes, pstChnRes->eSrcSelect);
    pstChnRes->astHalPipeRes[E_MHAL_SCL_PORT_MAX - 1].stAttr.eFormat = E_MI_SYS_PIXEL_FRAME_FORMAT_MAX;
    CamOsAtomicSet(&pstChnRes->stAtomTask, 0);
    pstChnRes->stInputPortRes[0].stBindSetting.u16BindMode = E_MI_SYS_BIND_TYPE_FRAME_BASE;
    if (pstDevDbgAttr->u8ChnDbgLv[ChnId][0] == ChnId)
    {
        pstChnRes->stChnDbgInfo.u32Dbglev = pstDevDbgAttr->u8ChnDbgLv[ChnId][1];
    }
    pstChnRes->stChnDbgInfo.bAvgMode = TRUE;
    for (portId = 0; portId < MI_SCL_OUTPUT_PORT_MAX_NUM; portId++)
    {
        MI_BOOL bUseStretchScl = FALSE;
        MI_BOOL bHaveScl = FALSE;
        MI_SCL_IMPL_OutputRes_t *pstOutputRes = &pstChnRes->stOutputPortRes[portId];

        if (portId == 0 && MI_SCL_CHECK_IsExternChn(DevId, ChnId) == TRUE)
        {
            bUseStretchScl = TRUE;
        }
        for (; u8SclId < MI_SCL_HWSCL_MAX_NUM; u8SclId++)
        {
            if (bUseStretchScl)
            {
                if (E_MI_SCL_HWSCL1 & (1 << u8SclId))
                {
                    bHaveScl = TRUE;
                    break;
                }
            }
            else
            {
                if (pstChnRes->u32NeedUseHWOutPortMask & (1 << u8SclId))
                {
                    bHaveScl = TRUE;
                    break;
                }
            }
        }
        if (bHaveScl)
        {
            MI_SCL_IMPL_PortDebugInfo_t *pstPortDebugInfo = &pstOutputRes->stPortDebugInfo;
            MI_SCL_IMPL_HWSclDbgAttr_t *pstHWSclDbgAttr = &gp_stSclModDbgParams->pstModuleDbgAttr->stHWSclDbgAttr[u8SclId];

            pstOutputRes->eHWSclId = 1 << u8SclId;
            MI_SCL_TRANS_MISclIdToMhalDmaPort(pstOutputRes->eHWSclId, &pstOutputRes->eMhalDmaPortId);
            pstOutputRes->u8SclId = u8SclId;
            pstChnRes->astHalPipeRes[u8SclId].stAttr.eFormat = E_MI_SYS_PIXEL_FRAME_FORMAT_MAX;
            pstOutputRes->stBindSetting.u16BindMode = E_MI_SYS_BIND_TYPE_FRAME_BASE;
            pstOutputRes->stBindModeInfo.eModId = E_MI_MODULE_ID_MAX;
            pstOutputRes->stOrigOutPutParam.ePixelFormat = E_MI_SYS_PIXEL_FRAME_FORMAT_MAX;
            pstOutputRes->eMhalFilterType = pstHWSclDbgAttr->eMhalFilterType;
            pstOutputRes->bEnableTileMode = pstHWSclDbgAttr->bEnableTileMode;
            CamOsMemcpy(&pstPortDebugInfo->stByteWriteDbgInfo, &pstHWSclDbgAttr->stByteWriteInstall, sizeof(MI_SCL_IMPL_ByteWriteInfo_t));
            u8SclId++;
        }
        else
        {
            pstOutputRes->eHWSclId = E_MI_SCL_HWSCL_MAX;
            pstOutputRes->eMhalDmaPortId = E_MHAL_SCL_PORT_MAX;
            pstOutputRes->u8SclId = MI_SCL_HWSCL_MAX_NUM;
        }
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_SCL_IMPL_StretchBuf(MI_SCL_DirectBuf_t *pstSrcBuf, MI_SYS_WindowRect_t *pstSrcCrop, MI_SCL_DirectBuf_t *pstDstBuf,
                                      MI_SCL_FilterType_e eFilterType)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_SCL_IMPL_ChnRes_t *pstMainDevChnRes;
    MI_SCL_IMPL_OutputRes_t *pstOutputPortRes;
    MI_SCL_IMPL_DevRes_t *pstMainDevRes = &g_stSclModRes.stDevRes[MI_SCL_EXTERN_CHN_DEV_ID];
    mi_sys_DirectBufTask_t *pstDirectBuffTask;
    MI_SCL_OutPortParam_t stOutputParam;
    MI_SYS_WindowRect_t stInputCropWin;

    CamOsMemset(&stOutputParam, 0, sizeof(stOutputParam));
    CamOsMemset(&stInputCropWin, 0, sizeof(stInputCropWin));
    DBG_ENTER(625,
              "src buffer wxh %dx%d, pixel %d, addr 0x%llx,size %d,stride %d, crop(%d,%d,%d,%d), dest buffer wxh %dx%d, pixel %d, addr "
              "0x%llx,size %d, stride %d, filter %d\n",
              pstSrcBuf->u32Width, pstSrcBuf->u32Height, pstSrcBuf->ePixelFormat, pstSrcBuf->phyAddr[0], pstSrcBuf->u32BuffSize,
              pstSrcBuf->u32Stride[0], pstSrcCrop->u16X, pstSrcCrop->u16Y, pstSrcCrop->u16Width, pstSrcCrop->u16Height, pstDstBuf->u32Width,
              pstDstBuf->u32Height, pstDstBuf->ePixelFormat, pstDstBuf->phyAddr[0], pstDstBuf->u32BuffSize, pstDstBuf->u32Stride[0], eFilterType);
    pstDirectBuffTask = CamOsMemAlloc(sizeof(mi_sys_DirectBufTask_t));
    if (!pstDirectBuffTask)
    {
        DBG_ERR(636, "malloc failed!\n");
        return MI_ERR_SCL_NOMEM;
    }
    CamOsMemset(pstDirectBuffTask, 0, sizeof(mi_sys_DirectBufTask_t));
    if (!pstMainDevRes->pstChnRes[MI_SCL_USER_CHN_NUM])
    {
        s32Ret = _MI_SCL_IMPL_CreatExternChn(MI_SCL_EXTERN_CHN_DEV_ID, MI_SCL_USER_CHN_NUM);
        if (s32Ret != MI_SUCCESS)
        {
            goto EXIT;
        }
    }
    pstMainDevChnRes = pstMainDevRes->pstChnRes[MI_SCL_USER_CHN_NUM];
    if (MI_SCL_CHECK_StretchParam(pstMainDevChnRes, pstSrcBuf, pstDstBuf, pstSrcCrop, E_MI_SYS_BIND_TYPE_FRAME_BASE, E_MI_SYS_COMPRESS_MODE_NONE,
                                  E_MI_SYS_COMPRESS_MODE_NONE)
        != MI_SUCCESS)
    {
        s32Ret = MI_ERR_SCL_NOT_SUPPORT;
        goto EXIT;
    }
    pstOutputPortRes = &pstMainDevRes->pstChnRes[MI_SCL_USER_CHN_NUM]->stOutputPortRes[0];
    if (pstSrcCrop->u16Width && pstSrcCrop->u16Height)
    {
        CamOsMemcpy(&stInputCropWin, pstSrcCrop, sizeof(MI_SYS_WindowRect_t));
    }
    else
    {
        stInputCropWin.u16X = 0;
        stInputCropWin.u16Y = 0;
        stInputCropWin.u16Width = pstSrcBuf->u32Width;
        stInputCropWin.u16Height = pstSrcBuf->u32Height;
    }
    if (MI_SCL_IMPL_SetInputPortCrop(MI_SCL_EXTERN_CHN_DEV_ID, MI_SCL_USER_CHN_NUM, &stInputCropWin) != MI_SUCCESS)
    {
        s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
        goto EXIT;
    }
    stOutputParam.stSCLOutputSize.u16Width = pstDstBuf->u32Width;
    stOutputParam.stSCLOutputSize.u16Height = pstDstBuf->u32Height;
    stOutputParam.ePixelFormat = pstDstBuf->ePixelFormat;
    if (MI_SCL_IMPL_SetOutputPortParam(MI_SCL_EXTERN_CHN_DEV_ID, MI_SCL_USER_CHN_NUM, 0, &stOutputParam) != MI_SUCCESS)
    {
        s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
        goto EXIT;
    }
    if (MI_SCL_TRANS_MIFiltertypeToMhal(eFilterType, &pstOutputPortRes->eMhalFilterType) != MI_SUCCESS)
    {
        s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
        goto EXIT;
    }
    pstDirectBuffTask->miSysDrvHandle = pstMainDevRes->hMiDev;
    pstDirectBuffTask->u8PassId = 0;
    pstDirectBuffTask->u16ChnId = MI_SCL_USER_CHN_NUM;
    pstDirectBuffTask->u8InputPortCnt = 1;
    pstDirectBuffTask->u8OutputPortCnt = 1;
    pstDirectBuffTask->stInputPortBufConf[0].bDirectBuf = TRUE;
    pstDirectBuffTask->stInputPortBufConf[0].eBufType = E_MI_SYS_BUFDATA_FRAME;
    pstDirectBuffTask->stInputPortBufConf[0].stFrameMetaCfg.phyAddr[0] = pstSrcBuf->phyAddr[0];
    pstDirectBuffTask->stInputPortBufConf[0].stFrameMetaCfg.phyAddr[1] = pstSrcBuf->phyAddr[1];
    pstDirectBuffTask->stInputPortBufConf[0].stFrameMetaCfg.u32BufSize = pstSrcBuf->u32BuffSize;
    pstDirectBuffTask->stInputPortBufConf[0].stFrameMetaCfg.u16Width = pstSrcBuf->u32Width;
    pstDirectBuffTask->stInputPortBufConf[0].stFrameMetaCfg.u16Height = pstSrcBuf->u32Height;
    pstDirectBuffTask->stInputPortBufConf[0].stFrameMetaCfg.eFormat = pstSrcBuf->ePixelFormat;
    pstDirectBuffTask->stInputPortBufConf[0].stFrameMetaCfg.eCompressMode = E_MI_SYS_COMPRESS_MODE_NONE;
    pstDirectBuffTask->stInputPortBufConf[0].stFrameMetaCfg.eFrameScanMode = E_MI_SYS_FRAME_SCAN_MODE_PROGRESSIVE;
    pstDirectBuffTask->stInputPortBufConf[0].stFrameMetaCfg.u32Stride[0] = pstSrcBuf->u32Stride[0];
    pstDirectBuffTask->stInputPortBufConf[0].stFrameMetaCfg.u32Stride[1] = pstSrcBuf->u32Stride[1];
    pstDirectBuffTask->stOutputPortBufConf[0].bDirectBuf = TRUE;
    pstDirectBuffTask->stOutputPortBufConf[0].eBufType = E_MI_SYS_BUFDATA_FRAME;
    pstDirectBuffTask->stOutputPortBufConf[0].stFrameMetaCfg.phyAddr[0] = pstDstBuf->phyAddr[0];
    pstDirectBuffTask->stOutputPortBufConf[0].stFrameMetaCfg.phyAddr[1] = pstDstBuf->phyAddr[1];
    pstDirectBuffTask->stOutputPortBufConf[0].stFrameMetaCfg.u32BufSize = pstDstBuf->u32BuffSize;
    pstDirectBuffTask->stOutputPortBufConf[0].stFrameMetaCfg.u16Width = pstDstBuf->u32Width;
    pstDirectBuffTask->stOutputPortBufConf[0].stFrameMetaCfg.u16Height = pstDstBuf->u32Height;
    pstDirectBuffTask->stOutputPortBufConf[0].stFrameMetaCfg.eFormat = pstDstBuf->ePixelFormat;
    pstDirectBuffTask->stOutputPortBufConf[0].stFrameMetaCfg.eCompressMode = E_MI_SYS_COMPRESS_MODE_NONE;
    pstDirectBuffTask->stOutputPortBufConf[0].stFrameMetaCfg.eFrameScanMode = E_MI_SYS_FRAME_SCAN_MODE_PROGRESSIVE;
    pstDirectBuffTask->stOutputPortBufConf[0].stFrameMetaCfg.u32Stride[0] = pstDstBuf->u32Stride[0];
    pstDirectBuffTask->stOutputPortBufConf[0].stFrameMetaCfg.u32Stride[1] = pstDstBuf->u32Stride[1];
    DBG_KMSG(737, "mi_sys_DoDirectBufTask\n");
    s32Ret = g_miSysInternalApis.mi_sys_DoDirectBufTask(pstDirectBuffTask, -1);
    pstDstBuf->u32Stride[0] = pstOutputPortRes->stOutputBufferInfo.stPlaneBuffInfo[0].u32Stride[0];
    pstDstBuf->u32Stride[1] = pstOutputPortRes->stOutputBufferInfo.stPlaneBuffInfo[0].u32Stride[1];
    DBG_EXIT_OK(743, "dest buffer stride %d, %d\n", pstDstBuf->u32Stride[0], pstDstBuf->u32Stride[1]);

EXIT:
    CamOsMemRelease(pstDirectBuffTask);

    return s32Ret;
}

static char *_mi_sys_GetPlatformName(void)
{
    return "IFLIEGEN";
}

static mi_sys_ChipIdx_e _mi_sys_GetPlatFormIdx(void)
{
    mi_sys_ChipInfo_t astChipInfo[E_MI_SYS_CHIP_IDX_MAX] = {
        {E_MI_SYS_CHIP_IDX_PRETZEL, "PRETZEL"},
        {E_MI_SYS_CHIP_IDX_MACARON, "MACARON"},
        {E_MI_SYS_CHIP_IDX_TAIYAKI, "TAIYAKI"},
        {E_MI_SYS_CHIP_IDX_PUDDING, "PUDDING"},
        {E_MI_SYS_CHIP_IDX_ISPAHAN, "ISPAHAN"},
        {E_MI_SYS_CHIP_IDX_TIRAMISU, "TIRAMISU"},
        {E_MI_SYS_CHIP_IDX_IKAYAKI, "IKAYAKI"},
        {E_MI_SYS_CHIP_IDX_MUFFIN, "MUFFIN"},
        {E_MI_SYS_CHIP_IDX_MOCHI, "MOCHI"},
        {E_MI_SYS_CHIP_IDX_MARUKO, "MARUKO"},
        {E_MI_SYS_CHIP_IDX_OPERA, "OPERA"},
        {E_MI_SYS_CHIP_IDX_SOUFFLE, "SOUFFLE"},
        {E_MI_SYS_CHIP_IDX_IFORD, "IFORD"},
        {E_MI_SYS_CHIP_IDX_IFADO, "IFADO"},
        {E_MI_SYS_CHIP_IDX_PCUPID, "PCUPID"},
        {E_MI_SYS_CHIP_IDX_IFACKEL, "IFACKEL"},
        {E_MI_SYS_CHIP_IDX_IBOPPER, "IBOPPER"},
        {E_MI_SYS_CHIP_IDX_JAGUAR1, "JAGUAR1"},
        {E_MI_SYS_CHIP_IDX_IFLIEGEN, "IFLIEGEN"},
    };
    char *szChipName = _mi_sys_GetPlatformName();
    MI_S32 u32Max;
    mi_sys_ChipIdx_e eIdx;

    for (eIdx = 0; eIdx < E_MI_SYS_CHIP_IDX_MAX; eIdx++)
    {
        u32Max = CamOsStrlen(CamOsStrlen(astChipInfo[eIdx].szChipName) > CamOsStrlen(szChipName) ? astChipInfo[eIdx].szChipName : szChipName);
        if (!CamOsStrncasecmp(astChipInfo[eIdx].szChipName, szChipName, u32Max))
        {
            return eIdx;
        }
    }
    DBG_ERR(779, "can't find valid platform id\n");

    return E_MI_SYS_CHIP_IDX_MAX;
}

MI_S32 MI_SCL_IMPL_RegisterDbgCb(MI_SCL_IMPL_DebugfsOps_t *pDebugCb)
{
    MI_S32 s32Ret = MI_SUCCESS;

    gp_stSclModDbgParams->pstSclDebugfsOps = CamOsMemAlloc(sizeof(MI_SCL_IMPL_DebugfsOps_t));
    if (gp_stSclModDbgParams->pstSclDebugfsOps)
    {
        CamOsMemset(gp_stSclModDbgParams->pstSclDebugfsOps, 0, sizeof(MI_SCL_IMPL_DebugfsOps_t));
        CamOsMemcpy(gp_stSclModDbgParams->pstSclDebugfsOps, pDebugCb, sizeof(MI_SCL_IMPL_DebugfsOps_t));
    }
    else
    {
        DBG_ERR(761, "pstSclDebugfsOps alloc fail \n");
        s32Ret = MI_ERR_SCL_NOMEM;
    }

    return s32Ret;
}

MI_S32 MI_SCL_IMPL_UnRegisterDbgCb(void)
{
    if (gp_stSclModDbgParams && gp_stSclModDbgParams->pstSclDebugfsOps)
    {
        CamOsMemRelease(gp_stSclModDbgParams->pstSclDebugfsOps);
        gp_stSclModDbgParams->pstSclDebugfsOps = NULL;
    }

    return MI_SUCCESS;
}

static void _MI_SCL_IMPL_AllocModDbgPrams(void)
{
    gp_stSclModDbgParams = CamOsMemAlloc(sizeof(MI_SCL_IMPL_ModDbgParams_t));
    if (!gp_stSclModDbgParams)
    {
        DBG_ERR(789, "gp_stModDbgParams alloc fail \n");
        return;
    }
    CamOsMemset(gp_stSclModDbgParams, 0, sizeof(MI_SCL_IMPL_ModDbgParams_t));
    gp_stSclModDbgParams->pstSclModRes = &g_stSclModRes;
    gp_stSclModDbgParams->pstSclProcfsOps = CamOsMemAlloc(sizeof(MI_SCL_IMPL_ProcfsOps_t));
    if (!gp_stSclModDbgParams->pstSclProcfsOps)
    {
        DBG_ERR(798, "pstSclProcfsOps alloc fail \n");
        return;
    }
    CamOsMemset(gp_stSclModDbgParams->pstSclProcfsOps, 0, sizeof(MI_SCL_IMPL_ProcfsOps_t));
    gp_stSclModDbgParams->pstSclProcfsOps->OnSCL_IMPL_DisableOutputPort = MI_SCL_IMPL_DisableOutputPort;
    gp_stSclModDbgParams->pstSclProcfsOps->OnSCL_IMPL_EnableOutputPort = MI_SCL_IMPL_EnableOutputPort;
    gp_stSclModDbgParams->pstSclProcfsOps->OnSCL_IMPL_GetOutputPortParam = MI_SCL_IMPL_GetOutputPortParam;
    gp_stSclModDbgParams->pstSclProcfsOps->OnSCL_IMPL_SetOutputPortParam = MI_SCL_IMPL_SetOutputPortParam;
    gp_stSclModDbgParams->pstSclProcfsOps->OnSCL_IMPL_StartChannel = MI_SCL_IMPL_StartChannel;
    gp_stSclModDbgParams->pstSclProcfsOps->OnSCL_IMPL_StopChannel = MI_SCL_IMPL_StopChannel;
    gp_stSclModDbgParams->pstSclProcfsOps->OnSCL_IMPL_LockChn = MI_SCL_IMPL_LockChn;
    gp_stSclModDbgParams->pstSclProcfsOps->OnSCL_IMPL_UnLockChn = MI_SCL_IMPL_UnLockChn;
    gp_stSclModDbgParams->pstSclProcfsOps->OnSCL_TRANS_SysOutputTaskToCommonBufferInfo = MI_SCL_TRANS_SysOutputTaskToCommonBufferInfo;
    gp_stSclModDbgParams->pstSclProcfsOps->OnMHalSclReset = MI_SCL_DRVCFG_Reset;
    gp_stSclModDbgParams->pstSclProcfsOps->OnSCL_DRVCFG_PatgenConfig = MI_SCL_DRVCFG_PatgenConfig;
    gp_stSclModDbgParams->pstSclProcfsOps->OnMI_SCL_RegisterDbgCb = MI_SCL_IMPL_RegisterDbgCb;
    gp_stSclModDbgParams->pstSclProcfsOps->OnMI_SCL_UnRegisterDbgCb = MI_SCL_IMPL_UnRegisterDbgCb;
    gp_stSclModDbgParams->pstSclProcfsOps->OnMI_SCL_DRVCFG_TsemUp = MI_SCL_DRVCFG_TsemUp;
    gp_stSclModDbgParams->pstSclProcfsOps->OnMI_SCL_DRVCFG_TsemDown = MI_SCL_DRVCFG_TsemDown;
    gp_stSclModDbgParams->pstSclProcfsOps->OnMI_SCL_DRVCFG_GetClkDescript = MI_SCL_DRVCFG_GetClkDescript;
    gp_stSclModDbgParams->pstSclProcfsOps->OnMI_SCL_DRVCFG_SetClkCfg = MI_SCL_DRVCFG_SetClkCfg;
    gp_stSclModDbgParams->pstSclProcfsOps->OnHAL_SCL_CHIP_GetProcessCnt = HAL_SCL_CHIP_GetProcessCnt;
    gp_stSclModDbgParams->pstSclProcfsOps->OnMI_SCL_CHECK_DevChnCreate = MI_SCL_CHECK_DevChnCreate;
    gp_stSclModDbgParams->pstSclProcfsOps->OnSCL_HAL_GetMultiRingHwInfo = _MI_SCL_IMPL_GetMultiRingDebugInfo;
    gp_stSclModDbgParams->pstSclProcfsOps->OnSCL_DRVCFG_ReadFence = MI_SCL_DRVCFG_ReadFence;
    gp_stSclModDbgParams->pstSclProcfsOps->OnHAL_SCL_MODULE_SetPipeDbg = HAL_SCL_CHIP_SetPipeDebug;
    gp_stSclModDbgParams->pstSclProcfsOps->OnHAL_SCL_MODULE_GetPipeDbg = HAL_SCL_CHIP_GetPipeDebug;
    gp_stSclModDbgParams->pstSclProcfsOps->OnSCL_DRVCFG_SetPtsEnable = MI_SCL_DRVCFG_PtsEnable;
    gp_stSclModDbgParams->pstSclProcfsOps->OnMI_SCL_DRVCFG_ReadHvspFilterTblByPath = MI_SCL_DRVCFG_ReadHvspFilterTblByPath;
    gp_stSclModDbgParams->pstSclProcfsOps->OnMI_SCL_DRVCFG_SplitString = MI_SCL_DRVCFG_SplitString;
    gp_stSclModDbgParams->pstSclProcfsOps->OnSCL_DRVCFG_GopDoctorConfig = MI_SCL_DRVCFG_GopDoctorCfg;
    gp_stSclModDbgParams->pstSclProcfsOps->OnHAL_SCL_PlATFORM_SupportEmiImi = HAL_SCL_PLATFORM_SupportEmiImi;
    g_miSysInternalApis.mi_sys_DebugInitMod(E_MI_MODULE_ID_SCL, gp_stSclModDbgParams);
    MI_SCL_MODPARAM_AllocModuleDbg();
    HAL_SCL_CHIP_ModuResDBGParamCfg();
    MI_SCL_MODPARAM_UpdateModuleDbg();
}

static void _MI_SCL_IMPL_ReleaseModDbgPrams(void)
{
    if (gp_stSclModDbgParams && gp_stSclModDbgParams->pstSclProcfsOps)
    {
        CamOsMemRelease(gp_stSclModDbgParams->pstSclProcfsOps);
        gp_stSclModDbgParams->pstSclProcfsOps = NULL;
    }
    if (gp_stSclModDbgParams && gp_stSclModDbgParams->pstSclDebugfsOps)
    {
        CamOsMemRelease(gp_stSclModDbgParams->pstSclDebugfsOps);
        gp_stSclModDbgParams->pstSclDebugfsOps = NULL;
    }
    if (gp_stSclModDbgParams)
    {
        CamOsMemRelease(gp_stSclModDbgParams);
        gp_stSclModDbgParams = NULL;
    }
    g_miSysInternalApis.mi_sys_DebugInitMod(E_MI_MODULE_ID_SCL, gp_stSclModDbgParams);
}

void MI_SCL_IMPL_Insmod(void)
{
    MI_SCL_IMPL_ModuleRes_t *pstModuAttr = &g_stSclModRes;

    CamOsMemset(pstModuAttr, 0, sizeof(MI_SCL_IMPL_ModuleRes_t));
    MI_SCL_DRVCFG_TsemInit();
    _MI_SCL_IMPL_AllocModDbgPrams();
    MI_SCL_DRVCFG_PlatformInit();
}

void MI_SCL_IMPL_Rmmod(void)
{
    MI_SCL_DRVCFG_PlatformDeInit();
    MI_SCL_DRVCFG_RemoveHvspFilterTbl();
    MI_SCL_IMPL_UnRegisterDbgCb();
    MI_SCL_MODPARAM_ReleaseModuleDbg();
    _MI_SCL_IMPL_ReleaseModDbgPrams();
    MI_SCL_DRVCFG_TsemDeInit();
}

static void _MI_SCL_IMPL_UpdateModuleParam(void)
{
    MI_U8 u8Id;
    MI_SCL_IMPL_ModuleRes_t *pstModuAttr = &g_stSclModRes;
    MI_SCL_IMPL_ModuleDbglAttr_t *pstModuleDbgAttr = gp_stSclModDbgParams->pstModuleDbgAttr;

    pstModuAttr->u32ChipRevision = CamOsChipRevision();
    pstModuAttr->eCurrChipIdx = _mi_sys_GetPlatFormIdx();
    CamOsPrintf("chipidx %d, revision %d, max user channel %d\n", pstModuAttr->eCurrChipIdx, pstModuAttr->u32ChipRevision, MI_SCL_USER_CHN_NUM);
    pstModuAttr->u32IFCSclId = MI_SCL_INVALID_SCL_ID;
    if (pstModuleDbgAttr->stFclk1Cfg.u32CurClkRateHz && !pstModuleDbgAttr->stFclk1Cfg.bProcfsSetClk)
    {
        MI_SCL_DRVCFG_SetClkCfg(E_MI_SCL_IMPL_CLKTYPE_FCLK1, &pstModuleDbgAttr->stFclk1Cfg);
    }
    for (u8Id = 0; u8Id < E_MI_SCL_SRC_FROM_MAX; u8Id++)
    {
        MI_SCL_IMPL_IsrAttr_t *pstSclIsrAttr = &pstModuAttr->stSclIsrAttr[u8Id];

        pstSclIsrAttr->devId = MI_SCL_DEV_MAX_NUM;
    }
    for (u8Id = 0; u8Id < MI_SCL_HWSCL_MAX_NUM; u8Id++)
    {
        MI_SCL_IMPL_BindLockAttr_t *pstJpegEmiLockAttr = &pstModuAttr->stJpeEmiLockAttr[u8Id];

        pstJpegEmiLockAttr->u32BindRefCnt = 0;
        pstJpegEmiLockAttr->eLockPixel = E_MI_SYS_PIXEL_FRAME_FORMAT_MAX;
    }
}

static void _MI_SCL_IMPL_LoadModParamFilterTbl(void)
{
    MI_U8 u8HwSclId;
    MI_U16 u16TblIdx;
    MI_U8 u8TblId;

    for (u8HwSclId = 0; u8HwSclId < MI_SCL_HWSCL_MAX_NUM; u8HwSclId++)
    {
        MI_SCL_IMPL_HWSclDbgAttr_t *pstHWSclDbgAttr = &gp_stSclModDbgParams->pstModuleDbgAttr->stHWSclDbgAttr[u8HwSclId];

        for (u8TblId = 0; u8TblId < MI_SCL_FILTER_TABLE_NUM; u8TblId++)
        {
            if (!(g_stSclModRes.au32FilterTblState[u8HwSclId] & 0x2) && pstHWSclDbgAttr->pu8HVsptablePath[u8TblId][0]
                && pstHWSclDbgAttr->pu8HVsptablePath[u8TblId][1])
            {
                MI_SCL_DRVCFG_ReadHvspFilterTblByPath(u8HwSclId, pstHWSclDbgAttr->bUp, pstHWSclDbgAttr->pu8HVsptablePath[u8TblId][0],
                                                      pstHWSclDbgAttr->pu8HVsptablePath[u8TblId][1], u8TblId);
            }
            for (u16TblIdx = 0; u16TblIdx < 2; u16TblIdx++)
            {
                if (pstHWSclDbgAttr->pu8HVsptablePath[u8TblId][u16TblIdx])
                {
                    CamOsMemRelease(pstHWSclDbgAttr->pu8HVsptablePath[u8TblId][u16TblIdx]);
                    pstHWSclDbgAttr->pu8HVsptablePath[u8TblId][u16TblIdx] = NULL;
                }
            }
        }
    }
}

MI_S32 MI_SCL_IMPL_Init(void)
{
    MI_SCL_IMPL_ModuleRes_t *pstModuAttr = &g_stSclModRes;

    DBG_ENTER(968, "");
    if (pstModuAttr->u32InitCnt)
    {
        pstModuAttr->u32InitCnt++;
        DBG_WRN(972, "Already Init\n");
        goto Exit;
    }
    pstModuAttr->u32InitCnt++;
    CAM_OS_INIT_LIST_HEAD(&pstModuAttr->stretchBufferList);
    CamOsMemCacheCreate(&pstModuAttr->stInternalCachep, "mi_scl_internal_cachep", sizeof(MHalSclOutputBufferConfig_t), TRUE);
    CamOsTsemInit(&pstModuAttr->stStretchBuffer_semLock, 1);
    CamOsTsemInit(&pstModuAttr->u32DevCreateCnt_semlock, 1);
    if (MI_SCL_MODPARAM_UpdateModuleDbg() != MI_SUCCESS)
    {
        DBG_ERR(985, "UpdateModuleDbg fail\n");
        goto Exit;
    }
    _MI_SCL_IMPL_UpdateModuleParam();
    _MI_SCL_IMPL_LoadModParamFilterTbl();
    pstModuAttr->u32MultiRingIdleNum = 0;
    pstModuAttr->u32MultiRingDisContinuos = 0;
    CamOsMemset(pstModuAttr->aeEntryLastStatus, 0, sizeof(pstModuAttr->aeEntryLastStatus));
    DBG_EXIT_OK(997, "");

Exit:
    return MI_SUCCESS;
}

MI_S32 MI_SCL_IMPL_DeInit(void)
{
    MI_SCL_IMPL_ChnRes_t *pstChnRes;
    MI_SCL_IMPL_DevRes_t *pstDevRes;
    MI_SYS_ChnPort_t stDstChnPort;
    MI_SYS_ChnPort_t stSrcChnPort;
    MI_U32 PortId;
    MI_U32 DevId;
    MI_U32 ChnId;

    DBG_ENTER(1010, "");
    if (!g_stSclModRes.u32InitCnt)
    {
        DBG_ERR(1014, "already DeInit\n");
        return MI_SUCCESS;
    }
    g_stSclModRes.u32InitCnt--;
    if (g_stSclModRes.u32InitCnt)
    {
        DBG_WRN(1020, "have another bin connect\n");
        return MI_SUCCESS;
    }
    for (DevId = 0; DevId < MI_SCL_DEV_MAX_NUM; DevId++)
    {
        pstDevRes = &g_stSclModRes.stDevRes[DevId];
        for (ChnId = 0; ChnId < MI_SCL_USER_CHN_NUM; ChnId++)
        {
            if (MI_SCL_DEV_CREATED(DevId) && MI_SCL_CHN_CREATED(DevId, ChnId))
            {
                pstChnRes = pstDevRes->pstChnRes[ChnId];
                stDstChnPort.eModId = E_MI_MODULE_ID_SCL;
                stDstChnPort.u32DevId = DevId;
                stDstChnPort.u32ChnId = ChnId;
                stDstChnPort.u32PortId = 0;
                g_miSysInternalApis.mi_sys_UnBindChnPort(NULL, &stDstChnPort);
                for (PortId = 0; PortId < MI_SCL_OUTPUT_PORT_MAX_NUM; PortId++)
                {
                    if (pstDevRes->pstChnRes[ChnId]->stOutputPortRes[PortId].bEnable == TRUE)
                    {
                        stSrcChnPort.eModId = E_MI_MODULE_ID_SCL;
                        stSrcChnPort.u32DevId = DevId;
                        stSrcChnPort.u32ChnId = ChnId;
                        stSrcChnPort.u32PortId = PortId;
                        g_miSysInternalApis.mi_sys_UnBindChnPort(&stSrcChnPort, NULL);
                        MI_SCL_IMPL_DisableOutputPort(DevId, ChnId, PortId);
                    }
                }
                if (pstChnRes->bStart == TRUE)
                {
                    MI_SCL_IMPL_StopChannel(DevId, ChnId);
                }
                MI_SCL_IMPL_DestroyChannel(DevId, ChnId, TRUE);
            }
        }
        if (pstDevRes->bCreate == TRUE)
        {
            while (pstDevRes->u32CreateRefCnt && MI_SCL_IMPL_DestroyDevice(DevId) == MI_SUCCESS)
            {
            }
        }
    }
    CamOsMemCacheDestroy(&g_stSclModRes.stInternalCachep);
    CamOsTsemDeinit(&g_stSclModRes.stStretchBuffer_semLock);
    CamOsTsemDeinit(&g_stSclModRes.u32DevCreateCnt_semlock);
    CamOsMemset(&g_stSclModRes, 0, (MI_U32)&((MI_SCL_IMPL_ModuleRes_t *)0)->abForceUp[0]);
    DBG_EXIT_OK(1078, "");

    return MI_SUCCESS;
}

MI_SCL_IMPL_ModuleRes_t g_stSclModRes;
MI_SCL_IMPL_ModDbgParams_t *gp_stSclModDbgParams;

MI_S32 MI_SCL_IMPL_LockChn(MI_SCL_IMPL_ChnRes_t *pstChnnInfo)
{
    CamOsRwsemDownWrite(g_stSclModRes.stDevRes[pstChnnInfo->devId].pstChnnRwMutex[pstChnnInfo->chnId]);

    return MI_SUCCESS;
}

MI_S32 MI_SCL_IMPL_UnLockChn(MI_SCL_IMPL_ChnRes_t *pstChnnInfo)
{
    CamOsRwsemUpWrite(g_stSclModRes.stDevRes[pstChnnInfo->devId].pstChnnRwMutex[pstChnnInfo->chnId]);

    return MI_SUCCESS;
}

static void _MI_SCL_IMPL_FreeChnnMutex(MI_SCL_IMPL_DevRes_t *pstDevRes)
{
    MI_SCL_CHANNEL chnid;

    for (chnid = 0; chnid < MI_SCL_CHN_MAX_NUM; chnid++)
    {
        if (pstDevRes->pstChnnRwMutex[chnid])
        {
            CamOsRwsemDeinit(pstDevRes->pstChnnRwMutex[chnid]);
            CamOsMemRelease(pstDevRes->pstChnnRwMutex[chnid]);
            pstDevRes->pstChnnRwMutex[chnid] = NULL;
        }
    }
}

static void _MI_SCL_IMPL_PutDevCreateCnt(void)
{
    CamOsTsemDown(&g_stSclModRes.u32DevCreateCnt_semlock);
    if (g_stSclModRes.u32DevCreateCnt == 1)
    {
        DBG_KMSG(1407, "MI_SCL_DRVCFG_DeInit \n");
        MI_SCL_DRVCFG_DeInit();
    }
    g_stSclModRes.u32DevCreateCnt--;
    CamOsTsemUp(&g_stSclModRes.u32DevCreateCnt_semlock);
}

MI_S32 MI_SCL_IMPL_CreateDevice(MI_SCL_DEV MultiDevId, MI_SCL_DevAttr_t *pstSclDevAttr)
{
    MI_SCL_IMPL_ModuleDbglAttr_t *pstModuleDbgAttr;
    mi_sys_ModuleDevInfo_t *pstModuleInfo;
    mi_sys_DevPassOpsInfo_t *pstPassOps;
    MI_SCL_IMPL_DevRes_t *pstDevRes;
    MI_SCL_DevAttr_t stSubDevAttr;
    MI_U32 u32SubDevNum = 1;
    MI_S32 s32Ret;
    MI_U32 i;

    if (!HAL_SCL_PLATFORM_MultiDevIdSupport(MultiDevId))
    {
        DBG_ERR(1117, "MultiDevId %d not support\n", MultiDevId);
        return MI_ERR_SCL_ILLEGAL_PARAM;
    }
    pstModuleInfo = CamOsMemAlloc(sizeof(mi_sys_ModuleDevInfo_t));
    if (!pstModuleInfo)
    {
        DBG_ERR(1131, "Dev%d alloc moduleinfo fail\n", MultiDevId);
        return MI_ERR_SCL_NOMEM;
    }
    CamOsMemset(pstModuleInfo, 0, sizeof(mi_sys_ModuleDevInfo_t));
    DBG_ENTER(1137, "MultiDevId 0x%x, HWSclUse 0x%x, u32SubDevNum %u\n", MultiDevId, pstSclDevAttr->u32NeedUseHWOutPortMask, u32SubDevNum);
    s32Ret = MI_SCL_CHECK_DevAttr(MultiDevId, pstSclDevAttr);
    if (s32Ret != MI_SUCCESS && s32Ret != MI_ERR_SCL_EXIST)
    {
        s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
        goto EXIT;
    }
    pstDevRes = &g_stSclModRes.stDevRes[MultiDevId];
    if (s32Ret == MI_SUCCESS)
    {
        pstModuleDbgAttr = gp_stSclModDbgParams->pstModuleDbgAttr;
        CamOsTsemDown(&g_stSclModRes.u32DevCreateCnt_semlock);
        if (!g_stSclModRes.u32DevCreateCnt && !pstDevRes->u32CreateRefCnt)
        {
            DBG_KMSG(1157, "MI_SCL_DRVCFG_Init  \n");
            MI_SCL_DRVCFG_Init();
        }
        g_stSclModRes.u32DevCreateCnt++;
        CamOsTsemUp(&g_stSclModRes.u32DevCreateCnt_semlock);
        pstModuleInfo->eModuleId = E_MI_MODULE_ID_SCL;
        pstModuleInfo->u8DevId = MultiDevId;
        pstModuleInfo->u8DevInputPortNum = MI_SCL_INPUT_PORT_MAX_NUM;
        pstModuleInfo->u8DevOutputPortNum = MI_SCL_OUTPUT_PORT_MAX_NUM;
        pstModuleInfo->u16DevChnNum = MI_SCL_CHN_MAX_NUM;
        pstModuleInfo->u8DevPassNum = 1;
        pstModuleInfo->u8ThreadPriority = pstModuleDbgAttr->stDevDbgAttr[MultiDevId].u32threadPriority;
        pstModuleInfo->u16CpuMaskAffinity = pstModuleDbgAttr->stDevDbgAttr[MultiDevId].u16CpuMaskAffinity;
        pstPassOps = &pstModuleInfo->astDevPassOps[0];
        pstPassOps->OnPreProcessInputTask = MI_SCL_PASS_OnPreProcessInputTask;
        pstPassOps->OnPrepareOutputTaskMetaInfo = MI_SCL_PASS_OnPrepareOutputTaskMetaInfo;
        pstPassOps->EnqueueInputTask = MI_SCL_PASS_EnqueueInputTask;
        pstPassOps->BarrierInputTask = MI_SCL_PASS_BarrierInputTask;
        pstPassOps->CheckInputTaskStatus = MI_SCL_PASS_CheckInputTaskStatus;
        pstPassOps->DequeueInputTask = MI_SCL_PASS_DequeueInputTask;
        pstPassOps->CheckOutputTaskStatus = MI_SCL_PASS_CheckOutputTaskStatus;
        pstPassOps->DequeueOutputTask = MI_SCL_PASS_DequeueOutputTask;
        pstPassOps->OnGetInputPortBindCapability = _MI_SCL_IMPL_OnGetInputPortBindCapability;
        pstPassOps->OnGetOutputPortBindCapability = _MI_SCL_IMPL_OnGetOutputPortBindCapability;
        pstPassOps->OnBindInputPort = MI_SCL_PASS_OnBindInputPort;
        pstPassOps->OnUnBindInputPortPost = MI_SCL_PASS_OnUnBindInputPort;
        pstPassOps->OnBindOutputPort = MI_SCL_PASS_OnBindOutputPort;
        pstPassOps->OnUnBindOutputPort = MI_SCL_PASS_OnUnBindOutputPortEarly;
        pstPassOps->OnUnBindOutputPortPost = MI_SCL_PASS_OnUnBindOutputPort;
        pstPassOps->OnGetPassInputPortNum = _MI_SCL_IMPL_OnGetPassInputPortNum;
        pstPassOps->OnGetPassOutputPortNum = _MI_SCL_IMPL_GetPassOutputPortNum;
        pstPassOps->RejectCmdq = _MI_SCL_IMPL_RejectCmdq;
        pstPassOps->OnResetDevPass = MI_SCL_PASS_ResetDevPass;
        pstPassOps->NeedIndividualWorkThread = _MI_SCL_IMPL_NeedIndividualWorkThread;
        pstPassOps->OnPmSuspendNotify = MI_SCL_PASS_OnPmSuspendNotify;
        pstPassOps->OnPmResumeNotify = MI_SCL_PASS_OnPmResumeNotify;
        pstPassOps->OnSuspend = MI_SCL_PASS_OnSuspend;
        pstPassOps->OnResume = MI_SCL_PASS_OnResume;
        pstPassOps->u64PmTimeoutLatencyNS = pstModuleDbgAttr->stDevDbgAttr[MultiDevId].u64PmTimeoutLatencyNS;
        CamOsSnprintf(pstPassOps->as8DevPassName, sizeof(pstPassOps->as8DevPassName), "SCL-DEV%d", (MI_U8)MultiDevId);
        if (pstModuleDbgAttr->stDevDbgAttr[MultiDevId].bUseCmdq == TRUE)
        {
            pstPassOps->force_accept_multi_inputtsk_count = MI_SCL_CHN_MAX_NUM * 4;
        }
        pstDevRes->hMiDev = g_miSysInternalApis.mi_sys_RegisterDev(pstModuleInfo, pstDevRes, gp_stSclModDbgParams, MI_DEVICE_GetSelfDir_scl());
        if (!pstDevRes->hMiDev)
        {
            _MI_SCL_IMPL_PutDevCreateCnt();
            s32Ret = MI_ERR_SCL_NOTREADY;
            goto EXIT;
        }
        pstDevRes->devId = MultiDevId;
        s32Ret = _MI_SCL_IMPL_SetDevInitParam(pstDevRes);
        if (s32Ret != MI_SUCCESS)
        {
            g_miSysInternalApis.mi_sys_UnRegisterDev(pstDevRes->hMiDev);
            _MI_SCL_IMPL_FreeChnnMutex(pstDevRes);
            CamOsMemset(pstDevRes, 0, sizeof(MI_SCL_IMPL_DevRes_t));
            _MI_SCL_IMPL_PutDevCreateCnt();
            goto EXIT;
        }
        pstDevRes->multiDevId = MultiDevId;
        pstDevRes->mainDevId = MultiDevId;
        pstDevRes->bCreate = TRUE;
        pstDevRes->u32MultiDevNum = u32SubDevNum;
        HAL_SCL_PLATFORM_GetDevSrcSelectMask(MultiDevId, &pstDevRes->u32SclSrcMask);
        pstDevRes->au32SubDevId[0] = MultiDevId;
    }
    CamOsMemset(&stSubDevAttr, 0, sizeof(stSubDevAttr));
    HAL_SCL_PLATFORM_CalcSubDevSclHw(0, pstSclDevAttr, &stSubDevAttr);
    g_stSclModRes.u32HaveUsedHWScl |= stSubDevAttr.u32NeedUseHWOutPortMask;
    pstDevRes->stSclDevAttr.u32NeedUseHWOutPortMask |= stSubDevAttr.u32NeedUseHWOutPortMask;
    for (i = 0; i < E_MI_SCL_SRC_FROM_MAX; i++)
    {
        if (pstDevRes->u32SclSrcMask & (1 << i))
        {
            MI_SCL_DRVCFG_RequestEnableIrq(pstDevRes, i, _MI_SCL_IMPL_Isr);
        }
    }
    pstDevRes->u32CreateRefCnt++;
    DBG_EXIT_OK(1291, "");
    s32Ret = MI_SUCCESS;

EXIT:
    CamOsMemRelease(pstModuleInfo);

    return s32Ret;
}

MI_S32 MI_SCL_IMPL_DestroyDevice(MI_SCL_DEV DevId)
{
    MI_SCL_DEV subDevId;
    MI_S32 s32Ret;
    MI_SCL_IMPL_DevRes_t *pstMainDevRes = &g_stSclModRes.stDevRes[DevId];
    MI_SCL_IMPL_DevRes_t *pstSubDevRes;
    MI_U8 u8SrcSelectId;
    MI_SCL_IMPL_ModuleRes_t *pstModRes = &g_stSclModRes;
    MI_U32 u32SubDevIndex;
    MI_U32 u32MultiDevNum;

    DBG_ENTER(1311, "DevId %d \n", DevId);
    s32Ret = MI_SCL_CHECK_DestroyDev(DevId);
    if (s32Ret != MI_ERR_SCL_EXIST && s32Ret != MI_SUCCESS)
    {
        return MI_ERR_SCL_ILLEGAL_PARAM;
    }
    pstMainDevRes->u32CreateRefCnt--;
    if (s32Ret != MI_SUCCESS)
    {
        s32Ret = MI_SUCCESS;
        goto EXIT;
    }
    u32MultiDevNum = pstMainDevRes->u32MultiDevNum;
    if (DevId == MI_SCL_EXTERN_CHN_DEV_ID)
    {
        if (pstMainDevRes->pstChnRes[MI_SCL_USER_CHN_NUM])
        {
            _MI_SCL_IMPL_DestroyExternChn(MI_SCL_EXTERN_CHN_DEV_ID, MI_SCL_USER_CHN_NUM);
        }
        if (pstMainDevRes->pstChnRes[MI_SCL_USER_CHN_NUM + 1])
        {
            _MI_SCL_IMPL_DestroyExternChn(MI_SCL_EXTERN_CHN_DEV_ID, MI_SCL_USER_CHN_NUM + 1);
            if (!CAM_OS_LIST_EMPTY(&pstModRes->stretchBufferList))
            {
                MI_SYS_PROC_BugOn(1342);
            }
        }
    }
    MI_SCL_IMPL_FreeRamBuf(DevId);
    pstSubDevRes = &g_stSclModRes.stDevRes[pstMainDevRes->mainDevId];
    pstModRes->u32HaveUsedHWScl &= ~pstSubDevRes->stSclDevAttr.u32NeedUseHWOutPortMask;
    if (pstSubDevRes->stSclDevAttr.u32NeedUseHWOutPortMask & (1 << pstModRes->u32IFCSclId))
    {
        pstModRes->u32IFCSclId = MI_SCL_INVALID_SCL_ID;
    }
    for (u8SrcSelectId = 0; u8SrcSelectId < E_MI_SCL_SRC_FROM_MAX; u8SrcSelectId++)
    {
        MI_U32 u32SrcSelect = 1 << u8SrcSelectId;

        if (pstSubDevRes->u32SclSrcMask & u32SrcSelect)
        {
            MI_SCL_DRVCFG_DisableFreeIrq(pstSubDevRes, u8SrcSelectId);
        }
    }
    DBG_KMSG(1395, "mi_sys_unregisterdev handle %px \n", pstMainDevRes->hMiDev);
    g_miSysInternalApis.mi_sys_UnRegisterDev(pstMainDevRes->hMiDev);
    _MI_SCL_IMPL_FreeChnnMutex(pstSubDevRes);
    for (u32SubDevIndex = 0; u32SubDevIndex < u32MultiDevNum; u32SubDevIndex++)
    {
        subDevId = pstMainDevRes->au32SubDevId[u32SubDevIndex];
        CamOsMemset(&g_stSclModRes.stDevRes[subDevId], 0, sizeof(MI_SCL_IMPL_DevRes_t));
    }
    _MI_SCL_IMPL_PutDevCreateCnt();

EXIT:
    DBG_EXIT_OK(1414, "\n");

    return s32Ret;
}

static MI_S32 _MI_SCL_IMPL_AllocChannelMem(MI_SCL_DEV mainDevId, MI_SCL_CHANNEL ChnId)
{
    MI_SCL_DEV DevId = g_stSclModRes.stDevRes[mainDevId].mainDevId;
    MI_SCL_IMPL_ChnRes_t *pstChnRes;
    MI_S32 s32Ret = MI_SUCCESS;

    pstChnRes = CamOsMemAlloc(sizeof(MI_SCL_IMPL_ChnRes_t));
    g_stSclModRes.stDevRes[DevId].pstChnRes[ChnId] = pstChnRes;
    if (!pstChnRes)
    {
        s32Ret = MI_ERR_SCL_NOMEM;
        goto EXIT;
    }
    CamOsMemset(pstChnRes, 0, sizeof(MI_SCL_IMPL_ChnRes_t));
    pstChnRes->pstSclOutBuffConfig = CamOsMemCacheAlloc(&g_stSclModRes.stInternalCachep);
    if (!pstChnRes->pstSclOutBuffConfig)
    {
        s32Ret = MI_ERR_SCL_NOMEM;
        goto EXIT;
    }
    CamOsMemset(pstChnRes->pstSclOutBuffConfig, 0, sizeof(MHalSclOutputBufferConfig_t));
    pstChnRes->devId = DevId;
    pstChnRes->chnId = ChnId;

EXIT:
    if (!g_stSclModRes.stDevRes[DevId].pstChnRes[ChnId] || !pstChnRes->pstSclOutBuffConfig)
    {
        DBG_ERR(1460, "dev%d chn%d, Alloc fail\n", DevId, ChnId);
    }

    return s32Ret;
}

static MI_S32 _MI_SCL_IMPL_FreeChannelMem(MI_SCL_DEV mainDevId, MI_SCL_CHANNEL ChnId)
{
    MI_SCL_DEV DevId = g_stSclModRes.stDevRes[mainDevId].mainDevId;

    if (g_stSclModRes.stDevRes[DevId].pstChnRes[ChnId])
    {
        if (g_stSclModRes.stDevRes[DevId].pstChnRes[ChnId]->pstSclOutBuffConfig)
        {
            CamOsMemCacheFree(&g_stSclModRes.stInternalCachep, g_stSclModRes.stDevRes[DevId].pstChnRes[ChnId]->pstSclOutBuffConfig);
            g_stSclModRes.stDevRes[DevId].pstChnRes[ChnId]->pstSclOutBuffConfig = NULL;
        }
        CamOsMemRelease(g_stSclModRes.stDevRes[DevId].pstChnRes[ChnId]);
        g_stSclModRes.stDevRes[DevId].pstChnRes[ChnId] = NULL;
    }

    return MI_SUCCESS;
}

MI_S32 MI_SCL_IMPL_CreateChannel(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId, MI_SCL_ChannelAttr_t *pstChnAttr)
{
    MI_SCL_DEV subDevId;
    MI_SCL_IMPL_DevRes_t *pstMainDevRes = &g_stSclModRes.stDevRes[DevId];
    MI_SCL_IMPL_ChnRes_t *pstMainDevChnRes;
    MI_SCL_IMPL_ChnRes_t *pstSubChnRes;
    MI_SYS_FrameBufExtraConfig_t stFrameBufExtConfig;
    MI_S32 s32Ret;
    MI_SCL_IMPL_DevDbgAttr_t *pstDevDbgAttr;

    CamOsMemset(&stFrameBufExtConfig, 0, sizeof(stFrameBufExtConfig));
    DBG_ENTER(1510, "dev %d, chn%d \n", DevId, ChnId);
    if (MI_SCL_CHECK_ChnAttr(DevId, ChnId, pstChnAttr) != MI_SUCCESS)
    {
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    s32Ret = _MI_SCL_IMPL_AllocChannelMem(DevId, ChnId);
    if (s32Ret != MI_SUCCESS)
    {
        goto NOMEM;
    }
    pstMainDevChnRes = pstMainDevRes->pstChnRes[ChnId];
    pstDevDbgAttr = &gp_stSclModDbgParams->pstModuleDbgAttr->stDevDbgAttr[DevId];
    MI_SCL_IMPL_LockChn(pstMainDevChnRes);
    subDevId = pstMainDevRes->mainDevId;
    pstSubChnRes = g_stSclModRes.stDevRes[subDevId].pstChnRes[ChnId];
    s32Ret = MI_SCL_DRVCFG_ChnInit(pstSubChnRes);
    if (s32Ret != MI_SUCCESS)
    {
        MI_SCL_IMPL_UnLockChn(pstMainDevChnRes);
        goto NOMEM;
    }
    DBG_KMSG(1540, "dev %d chn %d \n", subDevId, ChnId);
    CamOsMemcpy(&pstSubChnRes->stSclChnAttr, pstChnAttr, sizeof(MI_SCL_ChannelAttr_t));
    _MI_SCL_IMPL_SetChnInitParam(subDevId, ChnId);
    if (!MI_SCL_CHECK_IsExternChn(DevId, ChnId))
    {
        pstMainDevRes->u32CreateChnNum++;
    }
    g_stSclModRes.stDevRes[pstMainDevRes->mainDevId].pstChnRes[ChnId]->bCreate = TRUE;
    stFrameBufExtConfig.u16BufHAlignment = 16;
    stFrameBufExtConfig.u16BufVAlignment = 1;
    stFrameBufExtConfig.u16BufChromaAlignment = 1;
    g_miSysInternalApis.mi_sys_SetInputPortBufExtConf(pstMainDevRes->hMiDev, ChnId, 0, 0, &stFrameBufExtConfig);
    g_miSysInternalApis.mi_sys_SetMaxEnqueueTasks(pstMainDevRes->hMiDev, 0, ChnId, pstDevDbgAttr->au8ChnMaxEnqTasks[ChnId]);
    DBG_EXIT_OK(1571, "");
    MI_SCL_IMPL_UnLockChn(pstMainDevChnRes);

    return s32Ret;

NOMEM:
    _MI_SCL_IMPL_FreeChannelMem(DevId, ChnId);

    return s32Ret;
}

MI_S32 MI_SCL_IMPL_DestroyChannel(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId, MI_BOOL bForce)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = &g_stSclModRes.stDevRes[DevId];
    MI_SCL_IMPL_ChnRes_t *pstMainChnRes;
    MI_SCL_IMPL_ChnRes_t *pstChnRes;
    MI_SYS_ChnPort_t stSrcChnPort;
    MI_U32 PortId;

    DBG_ENTER(1594, "Dev %d chnId%d", DevId, ChnId);
    if (MI_SCL_CHECK_DevChnCreate(DevId, ChnId) != MI_SUCCESS)
    {
        return MI_ERR_SCL_INVALID_CHNID;
    }
    pstChnRes = pstDevRes->pstChnRes[ChnId];
    for (PortId = 0; PortId < MI_SCL_OUTPUT_PORT_MAX_NUM; PortId++)
    {
        if (pstChnRes->stOutputPortRes[PortId].bEnable == TRUE)
        {
            if (bForce == TRUE)
            {
                stSrcChnPort.eModId = E_MI_MODULE_ID_SCL;
                stSrcChnPort.u32DevId = DevId;
                stSrcChnPort.u32ChnId = ChnId;
                stSrcChnPort.u32PortId = PortId;
                g_miSysInternalApis.mi_sys_UnBindChnPort(&stSrcChnPort, NULL);
                MI_SCL_IMPL_DisableOutputPort(DevId, ChnId, PortId);
            }
            else
            {
                DBG_WRN(1624, "Dev%d Chn%d port%d not disable \n", DevId, ChnId, PortId);
                return MI_ERR_SCL_BUSY;
            }
        }
    }
    if (bForce == TRUE && pstChnRes->bStart == TRUE)
    {
        MI_SCL_IMPL_StopChannel(DevId, ChnId);
    }
    MI_SCL_IMPL_LockChn(pstChnRes);
    for (PortId = 0; PortId < MI_SCL_OUTPUT_PORT_MAX_NUM; PortId++)
    {
        if (pstChnRes->stOutputPortRes[PortId].stBindModeInfo.eModId > 0 && pstChnRes->stOutputPortRes[PortId].stBindModeInfo.eModId < E_MI_MODULE_ID_MAX)
        {
            DBG_ERR(1646, "Dev%d chn%d output%d still bind(%d-%d-%d-%d)\n", DevId, ChnId, PortId,
                    pstChnRes->stOutputPortRes[PortId].stBindModeInfo.eModId, pstChnRes->stOutputPortRes[PortId].stBindModeInfo.u8DevId,
                    pstChnRes->stOutputPortRes[PortId].stBindModeInfo.u16ChnId, pstChnRes->stOutputPortRes[PortId].stBindModeInfo.u8PortId);
            if (pstChnRes)
            {
                CamOsRwsemUpWrite(pstDevRes->pstChnnRwMutex[ChnId]);
            }
            return MI_ERR_SCL_BUSY;
        }
    }
    pstMainChnRes = g_stSclModRes.stDevRes[pstDevRes->mainDevId].pstChnRes[ChnId];
    MI_SCL_DRVCFG_RgnPassDeinit(pstMainChnRes);
    MI_SCL_DRVCFG_ChnDetachScl(pstMainChnRes);
    MI_SCL_DRVCFG_ChnDeInit(pstMainChnRes);
    pstChnRes->bCreate = FALSE;
    _MI_SCL_IMPL_FreeChannelMem(DevId, ChnId);
    CamOsRwsemUpWrite(pstDevRes->pstChnnRwMutex[ChnId]);
    if (!MI_SCL_CHECK_IsExternChn(DevId, ChnId))
    {
        pstDevRes->u32CreateChnNum--;
    }
    DBG_EXIT_OK(1678, "");

    return MI_SUCCESS;
}

MI_S32 MI_SCL_IMPL_SetChnParam(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId, MI_SCL_ChnParam_t *pstChnParam)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = &g_stSclModRes.stDevRes[DevId];
    MI_SCL_IMPL_ChnRes_t *pstMainChnRes;
    MI_SCL_IMPL_ChnRes_t *pstChnRes;
    MI_S32 s32Ret = MI_SUCCESS;
    MI_SCL_DEV subDevId;

    DBG_ENTER(1700, "DevId %d, chn%d, rot %d \n", DevId, ChnId, pstChnParam->eRot);
    if (MI_SCL_CHECK_ChnParam(DevId, ChnId, pstChnParam) != MI_SUCCESS)
    {
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    pstChnRes = pstDevRes->pstChnRes[ChnId];
    MI_SCL_IMPL_LockChn(pstChnRes);
    if (pstChnRes->bStart == TRUE)
    {
        DBG_ERR(1714, "dev%d chn%d not stop channel\n", DevId, ChnId);
        s32Ret = MI_ERR_SCL_NOT_SUPPORT;
        goto EXIT;
    }
    subDevId = pstDevRes->mainDevId;
    pstMainChnRes = g_stSclModRes.stDevRes[subDevId].pstChnRes[ChnId];
    if (MI_SCL_CHECK_IsNeedReAttachScl(subDevId, pstChnParam->eRot, pstMainChnRes->eSrcSelect) == TRUE)
    {
        MI_SCL_DRVCFG_ChangeMultiChnSrc(pstMainChnRes, pstMainChnRes->stInputPortRes[0].stInputBuffInfo.eCompressMode, pstChnParam->eRot);
    }
    if (pstChnParam->eRot == E_MI_SYS_ROTATE_90 || pstChnParam->eRot == E_MI_SYS_ROTATE_180 || pstChnParam->eRot == E_MI_SYS_ROTATE_270)
    {
        pstMainChnRes->stOutputPortRes[0].stOrigOutPutParam.stSCLOutputSize.u16Width =
            ALIGN_UP_DIV(pstMainChnRes->stOutputPortRes[0].stOrigOutPutParam.stSCLOutputSize.u16Width, 2);
        pstMainChnRes->stOutputPortRes[0].stOrigOutPutParam.stSCLOutputSize.u16Height =
            ALIGN_UP_DIV(pstMainChnRes->stOutputPortRes[0].stOrigOutPutParam.stSCLOutputSize.u16Height, 2);
    }
    CamOsMemcpy(&pstMainChnRes->stSclChnParam, pstChnParam, sizeof(MI_SCL_ChnParam_t));
    DBG_EXIT_OK(1740, "");

EXIT:
    MI_SCL_IMPL_UnLockChn(pstChnRes);

    return s32Ret;
}

MI_S32 MI_SCL_IMPL_GetChnParam(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId, MI_SCL_ChnParam_t *pstChnParam)
{
    MI_SCL_IMPL_ChnRes_t *pstChnRes;

    DBG_ENTER(1753, "Dev %d, chn%d\n", DevId, ChnId);
    if (MI_SCL_CHECK_DevChnCreate(DevId, ChnId) != MI_SUCCESS)
    {
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    pstChnRes = g_stSclModRes.stDevRes[DevId].pstChnRes[ChnId];
    MI_SCL_IMPL_LockChn(pstChnRes);
    CamOsMemcpy(pstChnParam, &pstChnRes->stSclChnParam, sizeof(MI_SCL_ChnParam_t));
    MI_SCL_IMPL_UnLockChn(pstChnRes);
    DBG_EXIT_OK(1766, "get channel param rot %d \n", pstChnParam->eRot);

    return MI_SUCCESS;
}

MI_S32 MI_SCL_IMPL_SetInputPortCrop(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId, MI_SYS_WindowRect_t *pstCropInfo)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = &g_stSclModRes.stDevRes[DevId];
    MI_SCL_IMPL_ChnRes_t *pstMainChnRes;
    MI_SCL_IMPL_ChnRes_t *pstChnRes;
    MI_S32 s32Ret = MI_SUCCESS;

    DBG_ENTER(1780, "dev %d, chn %d, inputcrop(%d,%d,%d,%d) \n", DevId, ChnId, pstCropInfo->u16X, pstCropInfo->u16Y, pstCropInfo->u16Width,
              pstCropInfo->u16Height);
    if (MI_SCL_CHECK_DevChnCreate(DevId, ChnId) != MI_SUCCESS)
    {
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    pstChnRes = pstDevRes->pstChnRes[ChnId];
    MI_SCL_IMPL_LockChn(pstChnRes);
    if (pstCropInfo->u16Width && pstCropInfo->u16Height)
    {
        pstMainChnRes = g_stSclModRes.stDevRes[pstDevRes->mainDevId].pstChnRes[ChnId];
        if (HAL_SCL_PLATFORM_SupportRdmaCrop(pstMainChnRes->eSrcSelect, pstMainChnRes->stInputPortRes[0].stBindSetting.u16BindMode,
                                             E_MI_SYS_COMPRESS_MODE_NONE)
            != TRUE)
        {
            DBG_ERR(1808, "Dev%d chn%d src %d inbind mode %d no support\n", DevId, ChnId, pstMainChnRes->eSrcSelect,
                    pstMainChnRes->stInputPortRes[0].stBindSetting.u16BindMode);
            s32Ret = MI_ERR_SCL_NOT_SUPPORT;
            goto EXIT;
        }
        CamOsMemcpy(&pstMainChnRes->stInputPortRes[0].stOrgInputRect, pstCropInfo, sizeof(MI_SYS_WindowRect_t));
        pstMainChnRes->stInputPortRes[0].bSetInputCrop = TRUE;
        DBG_EXIT_OK(1825, "\n");
    }
    else
    {
        DBG_INFO(1818, "Dev%d, chn%d, crop(%d,%d,%d,%d) \n", DevId, ChnId, pstCropInfo->u16X, pstCropInfo->u16Y, pstCropInfo->u16Width,
                 pstCropInfo->u16Height);
        pstChnRes->stInputPortRes[0].bSetInputCrop = FALSE;
    }

EXIT:
    MI_SCL_IMPL_UnLockChn(pstChnRes);

    return s32Ret;
}

MI_S32 MI_SCL_IMPL_GetInputPortCrop(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId, MI_SYS_WindowRect_t *pstCropInfo)
{
    MI_SCL_IMPL_ChnRes_t *pstChnRes;

    DBG_ENTER(1837, "dev %d, chn %d\n", DevId, ChnId);
    if (MI_SCL_CHECK_DevChnCreate(DevId, ChnId) != MI_SUCCESS)
    {
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    pstChnRes = g_stSclModRes.stDevRes[DevId].pstChnRes[ChnId];
    MI_SCL_IMPL_LockChn(pstChnRes);
    if (pstChnRes->stInputPortRes[0].stInputRect.u16Width && pstChnRes->stInputPortRes[0].stInputRect.u16Height)
    {
        CamOsMemcpy(pstCropInfo, &pstChnRes->stInputPortRes[0].stInputRect, sizeof(MI_SYS_WindowRect_t));
    }
    else
    {
        CamOsMemcpy(pstCropInfo, &pstChnRes->stInputPortRes[0].stOrgInputRect, sizeof(MI_SYS_WindowRect_t));
    }
    MI_SCL_IMPL_UnLockChn(pstChnRes);
    DBG_EXIT_OK(1858, "get inputcrop(%d,%d,%d,%d)\n", pstCropInfo->u16X, pstCropInfo->u16Y, pstCropInfo->u16Width, pstCropInfo->u16Height);

    return MI_SUCCESS;
}

MI_S32 MI_SCL_IMPL_StartChannel(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = &g_stSclModRes.stDevRes[DevId];
    MI_SCL_IMPL_ChnRes_t *pstChnRes;
    MI_SCL_IMPL_OutputRes_t *pstPortRes;
    MI_SCL_PORT portId;
    MI_S32 s32Ret = MI_SUCCESS;

    DBG_ENTER(1874, "dev %d, chn %d start\n", DevId, ChnId);
    if (MI_SCL_CHECK_DevChnCreate(DevId, ChnId) != MI_SUCCESS)
    {
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    pstChnRes = pstDevRes->pstChnRes[ChnId];
    MI_SCL_IMPL_LockChn(pstChnRes);
    if (!pstChnRes->bStart)
    {
        g_stSclModRes.stDevRes[pstDevRes->mainDevId].pstChnRes[ChnId]->bStart = TRUE;
        g_miSysInternalApis.mi_sys_EnableInputPort(pstDevRes->hMiDev, ChnId, 0, 0);
        g_miSysInternalApis.mi_sys_EnableChannel(pstDevRes->hMiDev, ChnId);
        MI_SCL_PASS_SetEnqueueMsg(DevId, ChnId, FALSE);
        for (portId = 0; portId < MI_SCL_OUTPUT_PORT_MAX_NUM; portId++)
        {
            pstPortRes = &pstDevRes->pstChnRes[ChnId]->stOutputPortRes[portId];
            if (pstPortRes->bEnable)
            {
                if (g_miSysInternalApis.mi_sys_EnableOutputPort(pstDevRes->hMiDev, ChnId, 0, portId) != MI_SUCCESS)
                {
                    DBG_ERR(1905, "Dev%d chn%d port%d enable fail\n", DevId, ChnId, portId);
                    s32Ret = MI_ERR_SCL_NOT_SUPPORT;
                }
            }
        }
    }
    else
    {
        DBG_WRN(1911, "Dev%d chn%d have start\n", DevId, ChnId);
    }
    MI_SCL_IMPL_UnLockChn(pstChnRes);
    DBG_EXIT_OK(1916, "\n");

    return s32Ret;
}

MI_S32 MI_SCL_IMPL_StopChannel(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = &g_stSclModRes.stDevRes[DevId];
    MI_SCL_IMPL_ChnRes_t *pstMainChnRes;
    MI_SCL_IMPL_ChnRes_t *pstChnRes;
    MI_SCL_IMPL_OutputRes_t *pstPortRes;
    MI_SCL_PORT portId;
    MI_U16 u16RetryCnt;

    DBG_ENTER(1934, "dev %d, chn %d stop\n", DevId, ChnId);
    if (MI_SCL_CHECK_DevChnCreate(DevId, ChnId) != MI_SUCCESS)
    {
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    pstChnRes = pstDevRes->pstChnRes[ChnId];
    if (pstChnRes->bStart == TRUE)
    {
        MI_SCL_IMPL_LockChn(pstChnRes);
        g_stSclModRes.stDevRes[pstDevRes->mainDevId].pstChnRes[ChnId]->bStart = FALSE;
        MI_SCL_IMPL_UnLockChn(pstChnRes);
        for (portId = 0; portId < MI_SCL_OUTPUT_PORT_MAX_NUM; portId++)
        {
            pstPortRes = &pstDevRes->pstChnRes[ChnId]->stOutputPortRes[portId];
            if (pstPortRes->bEnable)
            {
                if (g_miSysInternalApis.mi_sys_DisableOutputPort(pstDevRes->hMiDev, ChnId, 0, portId, 1000) != MI_SUCCESS)
                {
                    DBG_WRN(1963, "Dev %d, chnId %d, port %d, mi_sys_DisableOutputPort timeout\n", DevId, ChnId, portId);
                }
            }
        }
        g_miSysInternalApis.mi_sys_DisableInputPort(pstDevRes->hMiDev, ChnId, 0, 0, 1000);
        g_miSysInternalApis.mi_sys_DisableChannel(pstDevRes->hMiDev, ChnId);
        MI_SCL_PASS_SetEnqueueMsg(DevId, ChnId, FALSE);
        pstMainChnRes = g_stSclModRes.stDevRes[pstDevRes->mainDevId].pstChnRes[ChnId];
        u16RetryCnt = MI_SCL_STOP_RETRY_NUM;
        while (CamOsAtomicRead(&pstMainChnRes->stAtomTask))
        {
            u16RetryCnt--;
            if (!u16RetryCnt)
            {
                DBG_WRN(1988, "dev%d chn%d index%u atom %d\n", DevId, ChnId, 0, CamOsAtomicRead(&pstMainChnRes->stAtomTask));
                break;
            }
            CamOsMsSleep(20);
        }
    }
    else
    {
        DBG_INFO(1998, "dev%d chn%d have stop \n", DevId, ChnId);
    }
    DBG_EXIT_OK(2001, "\n");

    return MI_SUCCESS;
}

MI_S32 MI_SCL_IMPL_SetOutputPortParam(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId, MI_SCL_PORT portId, MI_SCL_OutPortParam_t *pstOutPortParam)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = &g_stSclModRes.stDevRes[DevId];
    MI_SCL_IMPL_OutputRes_t *pstOutputRes;
    MI_SCL_IMPL_ChnRes_t *pstMainChnRes;
    MI_SCL_IMPL_ChnRes_t *pstChnRes;
    MI_S32 s32Ret = MI_SUCCESS;

    DBG_ENTER(2015, "dev %d, chn %d, port%d, croprect(%d,%d,%d,%d), dest(%dx%d), pixel %d, mirror/flip(%d,%d), CompressMode %d, Filter tableId %d, bEn %d\n", DevId, ChnId,
              portId, pstOutPortParam->stSCLOutCropRect.u16X, pstOutPortParam->stSCLOutCropRect.u16Y, pstOutPortParam->stSCLOutCropRect.u16Width,
              pstOutPortParam->stSCLOutCropRect.u16Height, pstOutPortParam->stSCLOutputSize.u16Width, pstOutPortParam->stSCLOutputSize.u16Height,
              pstOutPortParam->ePixelFormat, pstOutPortParam->bMirror, pstOutPortParam->bFlip, pstOutPortParam->eCompressMode, pstOutPortParam->stFilterTableAttr.u8TableId,
              pstOutPortParam->stFilterTableAttr.bEnable);
    if (MI_SCL_CHECK_OutputParam(DevId, ChnId, portId, pstOutPortParam) != MI_SUCCESS)
    {
        return MI_ERR_SCL_ILLEGAL_PARAM;
    }
    pstChnRes = pstDevRes->pstChnRes[ChnId];
    MI_SCL_IMPL_LockChn(pstChnRes);
    pstMainChnRes = g_stSclModRes.stDevRes[pstDevRes->mainDevId].pstChnRes[ChnId];
    pstOutputRes = &pstMainChnRes->stOutputPortRes[portId];
    if (pstOutputRes->u8SclId >= MI_SCL_HWSCL_MAX_NUM)
    {
        DBG_ERR(2039, "dev%d chn%d port%d bind scl%d err\n", DevId, ChnId, portId, pstOutputRes->u8SclId);
        s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
        goto EXIT;
    }
    if (MI_SCL_CHECK_IsOutputRealTimeJpeg(pstOutputRes->stBindSetting.u16BindMode, &pstOutputRes->stBindModeInfo)
        && MI_SCL_CHECK_LockJpeRealTimePixel(pstOutputRes->u8SclId, pstOutPortParam->ePixelFormat) != MI_SUCCESS)
    {
        s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
        goto EXIT;
    }
    CamOsMemcpy(&pstOutputRes->stOrigOutPutParam, pstOutPortParam, sizeof(MI_SCL_OutPortParam_t));
    if (pstOutPortParam->stSCLOutCropRect.u16Width && pstOutPortParam->stSCLOutCropRect.u16Height)
    {
        CamOsMemcpy(&pstOutputRes->stOrigOutPutParam.stSCLOutCropRect, &pstOutPortParam->stSCLOutCropRect, sizeof(MI_SYS_WindowRect_t));
        pstOutputRes->bUserSetOutPortCrop = TRUE;
    }
    else
    {
        pstOutputRes->bUserSetOutPortCrop = FALSE;
    }
    pstOutputRes->OutputPortId = portId;
    pstOutputRes->stOutputSizeAlign.u16Width = 1;
    pstOutputRes->stOutputSizeAlign.u16Height = 1;
    DBG_EXIT_OK(2079, "\n");
    if (pstOutPortParam->eCompressMode == E_MI_SYS_COMPRESS_MODE_IFC)
    {
        g_stSclModRes.u32IFCSclId = pstOutputRes->u8SclId;
    }

EXIT:
    MI_SCL_IMPL_UnLockChn(pstChnRes);

    return s32Ret;
}

MI_S32 MI_SCL_IMPL_GetOutputPortParam(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId, MI_SCL_PORT PortId, MI_SCL_OutPortParam_t *pstOutPortParam)
{
    MI_SCL_IMPL_ChnRes_t *pstChnRes;

    DBG_ENTER(2100, "dev %d, chn %d, port%d\n", DevId, ChnId, PortId);
    if (MI_SCL_CHECK_DevChnCreateOutPortSupport(DevId, ChnId, PortId) != MI_SUCCESS)
    {
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    pstChnRes = g_stSclModRes.stDevRes[DevId].pstChnRes[ChnId];
    MI_SCL_IMPL_LockChn(pstChnRes);
    CamOsMemcpy(pstOutPortParam, &pstChnRes->stOutputPortRes[PortId].stOrigOutPutParam, sizeof(MI_SCL_OutPortParam_t));
    MI_SCL_IMPL_UnLockChn(pstChnRes);
    DBG_EXIT_OK(2115, "getoutput param croprect(%d,%d,%d,%d), dest(%dx%d), pixel %d, mirror/flip(%d,%d), CompressMode %d, Filter tableID %d, bEn %d\n",
                pstOutPortParam->stSCLOutCropRect.u16X, pstOutPortParam->stSCLOutCropRect.u16Y, pstOutPortParam->stSCLOutCropRect.u16Width,
                pstOutPortParam->stSCLOutCropRect.u16Height, pstOutPortParam->stSCLOutputSize.u16Width, pstOutPortParam->stSCLOutputSize.u16Height,
                pstOutPortParam->ePixelFormat, pstOutPortParam->bMirror, pstOutPortParam->bFlip, pstOutPortParam->eCompressMode, pstOutPortParam->stFilterTableAttr.u8TableId,
                pstOutPortParam->stFilterTableAttr.bEnable);

    return MI_SUCCESS;
}

MI_S32 MI_SCL_IMPL_EnableOutputPort(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId, MI_SCL_PORT PortId)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = &g_stSclModRes.stDevRes[DevId];
    MI_SYS_FrameBufExtraConfig_t pstBufExtraConf;
    MI_SCL_IMPL_OutputRes_t *pstOutputRes;
    MI_SCL_IMPL_ChnRes_t *pstChnRes;
    MI_SYS_WindowSize_t stAlign;
    MI_S32 s32Ret = MI_SUCCESS;

    CamOsMemset(&pstBufExtraConf, 0, sizeof(pstBufExtraConf));
    CamOsMemset(&stAlign, 0, sizeof(stAlign));
    DBG_ENTER(2140, "dev%d, chn%d, port%d Enable\n", DevId, ChnId, PortId);
    if (MI_SCL_CHECK_DevChnCreateOutPortSupport(DevId, ChnId, PortId) != MI_SUCCESS)
    {
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    pstChnRes = pstDevRes->pstChnRes[ChnId];
    MI_SCL_IMPL_LockChn(pstChnRes);
    if (pstChnRes->stOutputPortRes[PortId].eMhalDmaPortId >= E_MHAL_SCL_PORT_MAX)
    {
        DBG_ERR(2155, "Dev%d chn%d port%d DmaPort %d HwScl %d err\n", DevId, ChnId, PortId, pstChnRes->stOutputPortRes[PortId].eMhalDmaPortId,
                pstDevRes->stSclDevAttr.u32NeedUseHWOutPortMask);
        s32Ret = MI_ERR_SCL_INVALID_PORTID;
        goto EXIT;
    }
    if (!pstChnRes->stOutputPortRes[PortId].bEnable)
    {
        pstOutputRes = &g_stSclModRes.stDevRes[pstDevRes->mainDevId].pstChnRes[ChnId]->stOutputPortRes[PortId];
        if (HAL_SCL_PLATFORM_GetBufferWinAlign(pstOutputRes->stBindSetting.u16BindMode, pstOutputRes->stOrigOutPutParam.ePixelFormat,
                                               pstOutputRes->stOrigOutPutParam.eCompressMode, &stAlign)
            != MI_SUCCESS)
        {
            s32Ret = MI_ERR_SCL_NOT_SUPPORT;
            goto EXIT;
        }
        g_miSysInternalApis.mi_sys_EnableOutputPort(pstDevRes->hMiDev, ChnId, 0, PortId);
        pstOutputRes->OutputPortId = PortId;
        pstOutputRes->bEnable = TRUE;
    }
    else
    {
        DBG_INFO(2184, "Dev%d chn%d port%d have enable \n", DevId, ChnId, PortId);
    }
    DBG_EXIT_OK(2197, "\n");

EXIT:
    MI_SCL_IMPL_UnLockChn(pstChnRes);

    return s32Ret;
}

MI_S32 MI_SCL_IMPL_DisableOutputPort(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId, MI_SCL_PORT PortId)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = &g_stSclModRes.stDevRes[DevId];
    MI_SCL_IMPL_ChnRes_t *pstChnRes;

    DBG_ENTER(2211, "dev %d, chn %d, port%d Disable\n", DevId, ChnId, PortId);
    if (MI_SCL_CHECK_DevChnCreateOutPortSupport(DevId, ChnId, PortId) != MI_SUCCESS)
    {
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    pstChnRes = pstDevRes->pstChnRes[ChnId];
    if (!pstChnRes->stOutputPortRes[PortId].bEnable)
    {
        DBG_INFO(2225, "Dev %d, chnId %d, port %d, have disable \n", DevId, ChnId, PortId);
        return MI_SUCCESS;
    }
    MI_SCL_IMPL_LockChn(pstChnRes);
    pstChnRes->stOutputPortRes[PortId].bEnable = FALSE;
    MI_SCL_IMPL_UnLockChn(pstChnRes);
    g_miSysInternalApis.mi_sys_DisableOutputPort(pstDevRes->hMiDev, ChnId, 0, PortId, 1000);
    DBG_EXIT_OK(2235, "\n");

    return MI_SUCCESS;
}

static MI_S32 _MI_SCL_IMPL_BdmaCpyDirectOsdBuf(MI_SCL_DirectOsdBuf_t *pstDstOsdBuf, MI_SCL_DirectOsdBuf_t *pstSrcOsdBuf, MI_PHY *aphyNeedFree)
{
    MI_SYS_FrameData_t stSrcFrame;
    MI_SYS_FrameData_t stDstFrame;
    MI_SYS_WindowRect_t stSrcRect;
    MI_SYS_WindowRect_t stDstRect;
    MI_S32 s32Ret;
    MI_U32 i;

    for (i = 0; i < MI_SCL_DIRECT_OSD_BUF_MAX_NUM; i++)
    {
        if (aphyNeedFree[i])
        {
            CamOsMemset(&stSrcFrame, 0, sizeof(stSrcFrame));
            CamOsMemset(&stSrcRect, 0, sizeof(stSrcRect));
            CamOsMemset(&stDstFrame, 0, sizeof(stDstFrame));
            CamOsMemset(&stDstRect, 0, sizeof(stDstRect));
            stSrcFrame.ePixelFormat = pstSrcOsdBuf->ePixelFormat;
            stSrcFrame.phyAddr[0] = pstSrcOsdBuf->astOsdBuf[i].phyAddr;
            stSrcFrame.u16Width = pstSrcOsdBuf->astOsdBuf[i].u32Width;
            stSrcFrame.u16Height = pstSrcOsdBuf->astOsdBuf[i].u32Height;
            stSrcFrame.u32Stride[0] = pstSrcOsdBuf->astOsdBuf[i].u32Stride;
            stSrcRect.u16X = 0;
            stSrcRect.u16Y = 0;
            stSrcRect.u16Width = pstSrcOsdBuf->astOsdBuf[i].u32Width;
            stSrcRect.u16Height = pstSrcOsdBuf->astOsdBuf[i].u32Height;
            stDstFrame.ePixelFormat = pstDstOsdBuf->ePixelFormat;
            stDstFrame.phyAddr[0] = pstDstOsdBuf->astOsdBuf[i].phyAddr;
            stDstFrame.u16Width = pstDstOsdBuf->astOsdBuf[i].u32Width;
            stDstFrame.u16Height = pstDstOsdBuf->astOsdBuf[i].u32Height;
            stDstFrame.u32Stride[0] = pstDstOsdBuf->astOsdBuf[i].u32Stride;
            stDstRect.u16X = 0;
            stDstRect.u16Y = 0;
            stDstRect.u16Width = pstDstOsdBuf->astOsdBuf[i].u32Width;
            stDstRect.u16Height = pstDstOsdBuf->astOsdBuf[i].u32Height;
            s32Ret = MI_SCL_DRVCFG_BufBlitPa(&stDstFrame, &stDstRect, &stSrcFrame, &stSrcRect);
            if (s32Ret != MI_SUCCESS)
            {
                DBG_ERR(2518, "support %d, OsdNum %d BdmaCpy fail!\n", MI_SCL_PLATFORM_SUPPORT_STRETCH, i);
                return s32Ret;
            }
        }
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_SCL_IMPL_BdmaCpyDirectBuf(MI_SCL_DirectBuf_t *pstDstBuf, MI_SCL_DirectBuf_t *pstSrcBuf)
{
    MI_SYS_FrameData_t stSrcFrame;
    MI_SYS_FrameData_t stDstFrame;
    MI_SYS_WindowRect_t stSrcRect;
    MI_SYS_WindowRect_t stDstRect;
    MI_S32 s32Ret;

    CamOsMemset(&stSrcFrame, 0, sizeof(stSrcFrame));
    CamOsMemset(&stSrcRect, 0, sizeof(stSrcRect));
    CamOsMemset(&stDstFrame, 0, sizeof(stDstFrame));
    CamOsMemset(&stDstRect, 0, sizeof(stDstRect));
    stSrcFrame.ePixelFormat = pstSrcBuf->ePixelFormat;
    stSrcFrame.phyAddr[0] = pstSrcBuf->phyAddr[0];
    stSrcFrame.phyAddr[1] = pstSrcBuf->phyAddr[1];
    stSrcFrame.u16Width = pstSrcBuf->u32Width;
    stSrcFrame.u16Height = pstSrcBuf->u32Height;
    stSrcFrame.u32Stride[0] = pstSrcBuf->u32Stride[0];
    stSrcFrame.u32Stride[1] = pstSrcBuf->u32Stride[1];
    stSrcRect.u16X = 0;
    stSrcRect.u16Y = 0;
    stSrcRect.u16Width = pstSrcBuf->u32Width;
    stSrcRect.u16Height = pstSrcBuf->u32Height;
    stDstFrame.ePixelFormat = pstDstBuf->ePixelFormat;
    stDstFrame.phyAddr[0] = pstDstBuf->phyAddr[0];
    stDstFrame.phyAddr[1] = pstDstBuf->phyAddr[1];
    stDstFrame.u16Width = pstDstBuf->u32Width;
    stDstFrame.u16Height = pstDstBuf->u32Height;
    stDstFrame.u32Stride[0] = pstDstBuf->u32Stride[0];
    stDstFrame.u32Stride[1] = pstDstBuf->u32Stride[1];
    stDstRect.u16X = 0;
    stDstRect.u16Y = 0;
    stDstRect.u16Width = pstDstBuf->u32Width;
    stDstRect.u16Height = pstDstBuf->u32Height;
    s32Ret = MI_SCL_DRVCFG_BufBlitPa(&stDstFrame, &stDstRect, &stSrcFrame, &stSrcRect);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(2568, "support %d, BdmaCpy fail!\n", MI_SCL_PLATFORM_SUPPORT_STRETCH);
    }

    return s32Ret;
}

static MI_S32 _MI_SCL_IMPL_MiSysAlloc(MI_U8 *pu8Name, MI_U32 u32Size, MI_PHY *phyAddr)
{
    return g_miSysInternalApis.mi_sys_MmaAlloc("mma_heap_name0", "scl-mhal", u32Size, phyAddr);
}

static MI_S32 _MI_SCL_IMPL_MiSysFree(MI_PHY phyAddr)
{
    return g_miSysInternalApis.mi_sys_MmaFree(phyAddr);
}

static MI_S32 _MI_SCL_IMPL_FreeDirectOsdBuf(MI_SCL_DirectOsdBuf_t *pstDirectOsdBuf, MI_PHY *aphyNeedFree)
{
    MI_U32 i;

    if (pstDirectOsdBuf)
    {
        for (i = 0; i < MI_SCL_DIRECT_OSD_BUF_MAX_NUM; i++)
        {
            if (aphyNeedFree[i])
            {
                _MI_SCL_IMPL_MiSysFree(aphyNeedFree[i]);
            }
        }
        CamOsMemRelease(pstDirectOsdBuf);
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_SCL_IMPL_FreeDirectBuf(MI_SCL_DirectBuf_t *pstDirectBuf)
{
    if (pstDirectBuf)
    {
        if (pstDirectBuf->phyAddr[0])
        {
            _MI_SCL_IMPL_MiSysFree(pstDirectBuf->phyAddr[0]);
        }
        CamOsMemRelease(pstDirectBuf);
    }

    return MI_SUCCESS;
}

static MI_SCL_DirectOsdBuf_t *_MI_SCL_IMPL_AllocOsdValidStrideBuf(MI_SCL_DirectOsdBuf_t *pstSrcOsdBuf, MI_PHY *aphyNeedFree)
{
    MI_SCL_DirectOsdBuf_t *pstDirectOsdBuf;
    MI_U32 u32HwLimitStride = 0;
    MI_U32 u32PixelBit = 0;
    MI_U32 u32AllocSize;
    MI_U8 u8OsdBufID;

    pstDirectOsdBuf = CamOsMemAlloc(sizeof(MI_SCL_DirectOsdBuf_t));
    if (!pstDirectOsdBuf)
    {
        DBG_ERR(2653, "Alloc error!\n");
        return NULL;
    }
    CamOsMemset(pstDirectOsdBuf, 0, sizeof(MI_SCL_DirectOsdBuf_t));
    CamOsMemcpy(pstDirectOsdBuf, pstSrcOsdBuf, sizeof(MI_SCL_DirectOsdBuf_t));
    HAL_SCL_PLATFORM_GetOsdHwLimitStride(&u32HwLimitStride);
    for (u8OsdBufID = 0; u8OsdBufID < pstSrcOsdBuf->u8OsdBufCnt; u8OsdBufID++)
    {
        if (pstDirectOsdBuf->astOsdBuf[u8OsdBufID].u32Stride > u32HwLimitStride)
        {
            MI_SCL_TRANS_PixelToBit(pstDirectOsdBuf->ePixelFormat, pstDirectOsdBuf->astOsdBuf[u8OsdBufID].u32Width, &u32PixelBit);
            pstDirectOsdBuf->astOsdBuf[u8OsdBufID].u32Stride =
                ALIGN_UP_DIV(u32PixelBit, MI_SCL_DIRECT_STRIDE_ALIGN * 8) / 8;
            u32AllocSize = pstDirectOsdBuf->astOsdBuf[u8OsdBufID].u32Height * pstDirectOsdBuf->astOsdBuf[u8OsdBufID].u32Stride;
            if (!u32AllocSize)
            {
                DBG_ERR(2676, "Alloc size is 0! Stride%d, Height%d", pstDirectOsdBuf->astOsdBuf[u8OsdBufID].u32Stride,
                        pstDirectOsdBuf->astOsdBuf[u8OsdBufID].u32Height);
                goto ERROR;
            }
            pstDirectOsdBuf->astOsdBuf[u8OsdBufID].phyAddr = 0;
            _MI_SCL_IMPL_MiSysAlloc("scl-stretch", u32AllocSize, &pstDirectOsdBuf->astOsdBuf[u8OsdBufID].phyAddr);
            if (!pstDirectOsdBuf->astOsdBuf[u8OsdBufID].phyAddr)
            {
                DBG_ERR(2685, "Alloc Fail! Size 0x%x\n", u32AllocSize);
                goto ERROR;
            }
            aphyNeedFree[u8OsdBufID] = pstDirectOsdBuf->astOsdBuf[u8OsdBufID].phyAddr;
            DBG_INFO(2690, "u8OsdBufID %d,Alloc Size 0x%x phyAddr 0x%llx\n", u8OsdBufID, u32AllocSize,
                     pstDirectOsdBuf->astOsdBuf[u8OsdBufID].phyAddr);
        }
    }

    return pstDirectOsdBuf;

ERROR:
    _MI_SCL_IMPL_FreeDirectOsdBuf(pstDirectOsdBuf, aphyNeedFree);

    return NULL;
}

static MI_SCL_DirectBuf_t *_MI_SCL_IMPL_AllocDirectValidAddrBuf(MI_SCL_DirectBuf_t *pstDstBuf)
{
    MI_SCL_DirectBuf_t *pstDirectBuf;
    MI_U32 u32AllocSize;

    pstDirectBuf = CamOsMemAlloc(sizeof(MI_SCL_DirectBuf_t));
    if (!pstDirectBuf)
    {
        DBG_ERR(2720, "Replaceed buf error!\n");
        return NULL;
    }
    CamOsMemset(pstDirectBuf, 0, sizeof(MI_SCL_DirectBuf_t));
    CamOsMemcpy(pstDirectBuf, pstDstBuf, sizeof(MI_SCL_DirectBuf_t));
    CamOsMemset(pstDirectBuf->phyAddr, 0, sizeof(pstDirectBuf->phyAddr));
    if (pstDstBuf->ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
    {
        pstDirectBuf->u32Stride[0] = ALIGN_UP_DIV(pstDirectBuf->u32Width, MI_SCL_DIRECT_STRIDE_ALIGN);
        pstDirectBuf->u32Stride[1] = pstDirectBuf->u32Stride[0];
        u32AllocSize = pstDirectBuf->u32Height * pstDirectBuf->u32Stride[0] * 3 / 2;
    }
    else if (pstDstBuf->ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV)
    {
        pstDirectBuf->u32Stride[0] = ALIGN_UP_DIV(pstDirectBuf->u32Width, MI_SCL_DIRECT_STRIDE_ALIGN) * 2;
        pstDirectBuf->u32Stride[1] = 0;
        u32AllocSize = pstDirectBuf->u32Height * pstDirectBuf->u32Stride[0];
    }
    else
    {
        DBG_ERR(2740, "Fmt: %d not support\n", pstDstBuf->ePixelFormat);
        goto ERROR;
    }
    _MI_SCL_IMPL_MiSysAlloc("scl-stretch", u32AllocSize, pstDirectBuf->phyAddr);
    if (!pstDirectBuf->phyAddr[0])
    {
        DBG_ERR(2747, "Alloc Fail! Size: 0x%x\n", u32AllocSize);
        goto ERROR;
    }
    pstDirectBuf->phyAddr[1] = pstDirectBuf->phyAddr[0] + pstDirectBuf->u32Height * pstDirectBuf->u32Stride[0];
    DBG_INFO(2754, "Alloc Size: 0x%x,stride %d, phyAddr 0x%llx 0x%llx\n", u32AllocSize, pstDirectBuf->u32Stride[0], pstDirectBuf->phyAddr[0],
             pstDirectBuf->phyAddr[1]);

    return pstDirectBuf;

ERROR:
    _MI_SCL_IMPL_FreeDirectBuf(pstDirectBuf);

    return NULL;
}

MI_S32 MI_SCL_IMPL_StretchBuf(MI_SCL_DirectBuf_t *pstSrcBuf, MI_SYS_WindowRect_t *pstSrcCrop, MI_SCL_DirectBuf_t *pstDstBuf,
                              MI_SCL_FilterType_e eFilterType)
{
    MI_SCL_DirectBuf_t *pstReplaceBuf = NULL;
    MI_SCL_DirectBuf_t *pstValidBuf = pstDstBuf;
    MI_U8 u8PlaneNum = 0;
    MI_S32 s32Ret;
    MI_U8 i;

    MI_SCL_CHECK_GetPixelPlaneNum(pstDstBuf->ePixelFormat, &u8PlaneNum);
    if (u8PlaneNum > MI_SCL_DIRECT_PLANE_MAX_NUM)
    {
        DBG_ERR(2787, "pixel plane %d > addr plane %d \n", u8PlaneNum, MI_SCL_DIRECT_PLANE_MAX_NUM);
        return MI_ERR_SCL_ILLEGAL_PARAM;
    }
    for (i = 0; i < u8PlaneNum; i++)
    {
        if (!pstDstBuf->phyAddr[i])
        {
            DBG_ERR(2796, "DstAddr %px, plane:%u addr %llx invalid \n", pstDstBuf, i, pstDstBuf->phyAddr[i]);
            return MI_ERR_SCL_ILLEGAL_PARAM;
        }
    }
    if (!MI_SCL_CHECK_AddrRangeValid(pstSrcBuf->ePixelFormat, pstSrcBuf->phyAddr, MI_SCL_DIRECT_PLANE_MAX_NUM, pstSrcBuf->u32Stride[0],
                                     pstSrcBuf->u32Height))
    {
        DBG_ERR(2810, "input addr 0x%llx,0x%llx, invalid\n", pstSrcBuf->phyAddr[0], pstSrcBuf->phyAddr[1]);
        return MI_ERR_SCL_ILLEGAL_PARAM;
    }
    if (!MI_SCL_CHECK_AddrRangeValid(pstDstBuf->ePixelFormat, pstDstBuf->phyAddr, MI_SCL_DIRECT_PLANE_MAX_NUM, pstDstBuf->u32Stride[0],
                                     pstDstBuf->u32Height))
    {
        DBG_ERR(2818, "output addr 0x%llx,0x%llx, invalid\n", pstDstBuf->phyAddr[0], pstDstBuf->phyAddr[1]);
        return MI_ERR_SCL_ILLEGAL_PARAM;
    }
    if (!MI_SCL_CHECK_AddrValid(pstDstBuf->ePixelFormat, pstDstBuf->phyAddr, MI_SCL_DIRECT_PLANE_MAX_NUM, 1))
    {
        pstReplaceBuf = _MI_SCL_IMPL_AllocDirectValidAddrBuf(pstDstBuf);
        if (!pstReplaceBuf)
        {
            return MI_ERR_SCL_ILLEGAL_PARAM;
        }
        if (!pstReplaceBuf->phyAddr[0])
        {
            s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
            goto EXIT;
        }
        _MI_SCL_IMPL_BdmaCpyDirectBuf(pstReplaceBuf, pstDstBuf);
        pstValidBuf = pstReplaceBuf;
    }
    s32Ret = _MI_SCL_IMPL_StretchBuf(pstSrcBuf, pstSrcCrop, pstValidBuf, eFilterType);

EXIT:
    if (pstReplaceBuf)
    {
        _MI_SCL_IMPL_BdmaCpyDirectBuf(pstDstBuf, pstReplaceBuf);
        _MI_SCL_IMPL_FreeDirectBuf(pstReplaceBuf);
    }

    return s32Ret;
}

MI_S32 MI_SCL_IMPL_StretchBufOsd(MI_SCL_DirectBuf_t *pstSrcBuf, MI_SYS_WindowRect_t *pstSrcCrop, MI_SCL_DirectBuf_t *pstDstBuf,
                                 MI_SCL_DirectOsdBuf_t *pstDstOsdBuf, MI_SCL_FilterType_e eFilterType)
{
    MI_SCL_DirectOsdBuf_t *pstReplaceOsdBuf = NULL;
    MI_SCL_DirectOsdBuf_t *pstValidOsdBuf = pstDstOsdBuf;
    MI_SCL_DirectBuf_t *pstReplaceBuf = NULL;
    MI_SCL_DirectBuf_t *pstValidBuf = pstDstBuf;
    MI_PHY aphyNeedFree[MI_SCL_DIRECT_OSD_BUF_MAX_NUM];
    MI_SYS_ChnPort_t stChnPort;
    MI_U8 u8PlaneNum = 0;
    MI_S32 s32Ret;
    MI_U8 i;

    CamOsMemset(&stChnPort, 0, sizeof(stChnPort));
    CamOsMemset(aphyNeedFree, 0, sizeof(aphyNeedFree));
    DBG_ENTER(2878,
              "src buffer wxh %dx%d, pixel %d, addr 0x%llx,size %d,stride %d, crop(%d,%d,%d,%d), dest buffer wxh %dx%d, pixel %d, addr "
              "0x%llx,size %d, stride %d\n",
              pstSrcBuf->u32Width, pstSrcBuf->u32Height, pstSrcBuf->ePixelFormat, pstSrcBuf->phyAddr[0], pstSrcBuf->u32BuffSize,
              pstSrcBuf->u32Stride[0], pstSrcCrop->u16X, pstSrcCrop->u16Y, pstSrcCrop->u16Width, pstSrcCrop->u16Height, pstDstBuf->u32Width,
              pstDstBuf->u32Height, pstDstBuf->ePixelFormat, pstDstBuf->phyAddr[0], pstDstBuf->u32BuffSize, pstDstBuf->u32Stride[0]);
    DBG_ENTER(2885, "OsdBufCnt %d,OsdPixel %d,filter %d\n", pstDstOsdBuf->u8OsdBufCnt, pstDstOsdBuf->ePixelFormat, eFilterType);
    stChnPort.eModId = E_MI_MODULE_ID_SCL;
    stChnPort.u32DevId = MI_SCL_EXTERN_CHN_DEV_ID;
    stChnPort.u32ChnId = MI_SCL_USER_CHN_NUM;
    stChnPort.u32PortId = 0;
    if (pstDstOsdBuf->u8OsdBufCnt >= MI_SCL_DIRECT_OSD_BUF_MAX_NUM)
    {
        DBG_ERR(2895, "Osd buf cnt is over range.!\n");
        return MI_ERR_SCL_ILLEGAL_PARAM;
    }
    MI_SCL_CHECK_GetPixelPlaneNum(pstDstBuf->ePixelFormat, &u8PlaneNum);
    if (u8PlaneNum > MI_SCL_DIRECT_PLANE_MAX_NUM)
    {
        DBG_ERR(2906, "pixel plane %d > addr plane %d \n", u8PlaneNum, MI_SCL_DIRECT_PLANE_MAX_NUM);
        return MI_ERR_SCL_ILLEGAL_PARAM;
    }
    for (i = 0; i < u8PlaneNum; i++)
    {
        if (!pstDstBuf->phyAddr[i])
        {
            DBG_ERR(2915, "DstAddr %px, plane:%u addr %llx invalid \n", pstDstBuf, i, pstDstBuf->phyAddr[i]);
            return MI_ERR_SCL_ILLEGAL_PARAM;
        }
    }
    if (!MI_SCL_CHECK_AddrRangeValid(pstSrcBuf->ePixelFormat, pstSrcBuf->phyAddr, MI_SCL_DIRECT_PLANE_MAX_NUM, pstSrcBuf->u32Stride[0],
                                     pstSrcBuf->u32Height))
    {
        DBG_ERR(2925, "input addr 0x%llx,0x%llx, invalid\n", pstSrcBuf->phyAddr[0], pstSrcBuf->phyAddr[1]);
        return MI_ERR_SCL_ILLEGAL_PARAM;
    }
    if (!MI_SCL_CHECK_AddrRangeValid(pstDstBuf->ePixelFormat, pstDstBuf->phyAddr, MI_SCL_DIRECT_PLANE_MAX_NUM, pstDstBuf->u32Stride[0],
                                     pstDstBuf->u32Height))
    {
        DBG_ERR(2933, "output addr 0x%llx,0x%llx, invalid\n", pstDstBuf->phyAddr[0], pstDstBuf->phyAddr[1]);
        return MI_ERR_SCL_ILLEGAL_PARAM;
    }
    for (i = 0; i < pstDstOsdBuf->u8OsdBufCnt; i++)
    {
        if (!MI_SCL_CHECK_AddrRangeValid(pstDstOsdBuf->ePixelFormat, &pstDstOsdBuf->astOsdBuf[i].phyAddr, 1, pstDstOsdBuf->astOsdBuf[i].u32Stride,
                                         pstDstOsdBuf->astOsdBuf[i].u32Height))
        {
            DBG_ERR(2945, "osd addr 0x%llx invalid\n", pstDstOsdBuf->astOsdBuf[i].phyAddr);
            return MI_ERR_SCL_ILLEGAL_PARAM;
        }
    }
    if (!MI_SCL_CHECK_AddrValid(pstDstBuf->ePixelFormat, pstDstBuf->phyAddr, MI_SCL_DIRECT_PLANE_MAX_NUM, 1))
    {
        pstReplaceBuf = _MI_SCL_IMPL_AllocDirectValidAddrBuf(pstDstBuf);
        if (!pstReplaceBuf)
        {
            return MI_ERR_SCL_ILLEGAL_PARAM;
        }
        if (!pstReplaceBuf->phyAddr[0] || _MI_SCL_IMPL_BdmaCpyDirectBuf(pstReplaceBuf, pstDstBuf) != MI_SUCCESS)
        {
            s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
            goto EXIT;
        }
        pstValidBuf = pstReplaceBuf;
    }
    if (MI_SCL_CHECK_DoOsdStridePatch(pstDstOsdBuf) == TRUE)
    {
        pstReplaceOsdBuf = _MI_SCL_IMPL_AllocOsdValidStrideBuf(pstDstOsdBuf, aphyNeedFree);
        if (!pstReplaceOsdBuf)
        {
            s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
            goto EXIT;
        }
        if (_MI_SCL_IMPL_BdmaCpyDirectOsdBuf(pstReplaceOsdBuf, pstDstOsdBuf, aphyNeedFree) != MI_SUCCESS)
        {
            s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
            goto EXIT;
        }
        pstValidOsdBuf = pstReplaceOsdBuf;
    }
    s32Ret = MI_SCL_DRVCFG_OsdUpdateWmFbInfo(&stChnPort, pstValidOsdBuf);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(2998, "Osd support is %d,ChnPort(%d,%d,%d,%d), Update WmFbInfo Fail\n", MI_SCL_PLATFORM_SUPPORT_STRETCH, stChnPort.eModId,
                stChnPort.u32DevId, stChnPort.u32ChnId, stChnPort.u32PortId);
        goto CLEAR;
    }
    if (_MI_SCL_IMPL_StretchBuf(pstSrcBuf, pstSrcCrop, pstValidBuf, eFilterType) != MI_SUCCESS)
    {
        s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
        goto CLEAR;
    }
    DBG_EXIT_OK(3015, "");
    s32Ret = MI_SUCCESS;

CLEAR:
    MI_SCL_DRVCFG_OsdClearWmFbInfo(&stChnPort, pstValidOsdBuf);

EXIT:
    if (pstReplaceOsdBuf)
    {
        _MI_SCL_IMPL_FreeDirectOsdBuf(pstReplaceOsdBuf, aphyNeedFree);
    }
    if (pstReplaceBuf)
    {
        _MI_SCL_IMPL_BdmaCpyDirectBuf(pstDstBuf, pstReplaceBuf);
        _MI_SCL_IMPL_FreeDirectBuf(pstReplaceBuf);
    }

    return s32Ret;
}
