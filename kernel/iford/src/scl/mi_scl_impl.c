#include <linux/errno.h>
#include "cam_os_wrapper.h"
#include "cam_os_util_list.h"
#include "cam_proc_wrapper.h"
#include "mi_common_datatype.h"
#include "internal/kernel/mi_common_internal.h"
#include "internal/kernel/mi_print.h"
#include "mhal_common.h"
#include "mi_sys_datatype.h"
#include "mi_scl_datatype.h"
#include "mhal_cmdq.h"
#include "sys/mi_sys_internal_rel.h"
#include "sys/mi_sys_internal.h"
#include "scl/mi_scl_internal_datatype.h"
#include "common/mi_common_modparam.h"
#include "rgn/mi_rgn_datatype_internal.h"
#include "rgn/mi_rgn_internal.h"
#include "hal_common/mhal_vpe.h"
#include "hal_common/iford/hal_scl_platform.h"
#include "hal_common/iford/hal_scl_utility.h"
#include "hal_common/iford/hal_scl_irq.h"
#include "hal_common/iford/hal_scl_chip.h"
#include "hal_common/iford/hal_scl_dip.h"
#include "mi_scl_impl_datatype.h"
#include "mi_scl_impl.h"
#include "mi_scl_local.h"

MI_BOOL MI_SCL_DRVCFG_PatgenConfig(MI_SCL_IMPL_ChnRes_t *pstChnRes, const MHalVpeSclPatgenConfig_t *pPtgenCfg);
MI_U32 MI_SCL_DRVCFG_SetClkCfg(MI_SCL_IMPL_ClkType_e eClkType, MI_SCL_IMPL_ClkConfig_t *pstSclClkCfg);

MI_S32 MI_SCL_DRVCFG_ChnAttachScl(MI_SCL_IMPL_ChnRes_t *pstChnRes, MI_SCL_IMPL_SourceSelect_e eSrcSelect);
MI_S32 MI_SCL_MODPARAM_ReleaseModuleDbg(void);
MI_S32 MI_SCL_DRVCFG_DeInit(void);
static void _MI_SCL_DRVCFG_ReleasePlatformAttr(void);
static void _MI_SCL_DRVCFG_ClkDescriptDeInit(void);
void MI_SCL_DRVCFG_ClearDvFifo(MI_SCL_IMPL_DevRes_t *pstDevRes, MI_SCL_IMPL_ChnRes_t *pstChnRes);

#define MI_SCL_IMPL_C

#define MI_SCL_DEV_MAX_NUM         2
#define MI_SCL_USER_CHN_NUM        (gp_stSclModDbgParams->pstModuleDbgAttr->u32MaxChnNum)
#define MI_SCL_EXTERN_CHN_NUM      2
#define MI_SCL_CHN_MAX_NUM         (MI_SCL_USER_CHN_NUM + MI_SCL_EXTERN_CHN_NUM)
#define MI_SCL_EXTERN_CHN_DEV_ID   1
#define MI_SCL_INPUT_PORT_MAX_NUM  1
#define MI_SCL_OUTPUT_PORT_MAX_NUM 3
#define MI_SCL_HWSCL_MAX_NUM       3
#define MI_SCL_ISR_SRC_MAX_NUM     11
#define MI_SCL_DROP_FENCE_MAX_NUM  8
#define MI_SCL_INVALID_SCL_ID      0xffffffff
#define MI_SCL_VENC_JPE_DEV_ID     8
#define MI_SCL_STOP_RETRY_NUM      50
#define MI_SCL_ADDR_ALIGN          16
#define MI_SCL_FAKE_ADDR           0x46414b45ULL
#define MI_SCL_SUPPORT_SRC_MASK    ((1 << E_MI_SCL_SRC_FROM_ISP_REALTIME) | (1 << E_MI_SCL_SRC_FROM_RDMA0))

#define MI_SCL_DEV_DBG_FLOW 0x2
#define MI_SCL_DEV_DBG_ISR  0x4
#define MI_SCL_DEV_DBG_RING 0x8

#define MI_SCL_CHN_DBG_BUFFER    0x1
#define MI_SCL_CHN_DBG_LOOP      0x2
#define MI_SCL_CHN_DBG_PTS       0x4
#define MI_SCL_CHN_DBG_FENCE     0x8
#define MI_SCL_CHN_DBG_FUNC_TIME 0x10
#define MI_SCL_CHN_DBG_SIDEBAND  0x20
#define MI_SCL_CHN_DBG_TASK_TIME 0x80

#define MI_SCL_DBG(u32Dbglev, mask, line, fmt, args...)                                                           \
    do                                                                                                            \
    {                                                                                                             \
        if ((u32Dbglev) & (mask))                                                                                 \
        {                                                                                                         \
            MI_SYS_Proc_Print(4, 0, "\001" "c" "\001" "7", NULL, "[%s]:[%d]" fmt, IS_PRINT_MATCH_scl, "", "", "",   \
                              __FUNCTION__, line, ##args);                                                        \
        }                                                                                                         \
    } while (0)

#define ALIGN_UP_DIV(x, a)   (((x) + (a)-1) / (a) * (a))
#define ALIGN_DOWN_DIV(x, a) ((x) / (a) * (a))

#define MI_SCL_DEV_CREATED(DevId)      ((DevId) < MI_SCL_DEV_MAX_NUM && g_stSclModRes.stDevRes[DevId].bCreate == TRUE)
#define MI_SCL_MAIN_DEV_CREATED(DevId) (MI_SCL_DEV_CREATED(DevId) && g_stSclModRes.stDevRes[DevId].mainDevId == (DevId))
#define MI_SCL_CHN_CREATED(DevId, ChnId)                                                          \
    ((ChnId) < MI_SCL_CHN_MAX_NUM && g_stSclModRes.stDevRes[DevId].pstChnRes[ChnId] != NULL       \
     && g_stSclModRes.stDevRes[DevId].pstChnRes[ChnId]->bCreate == TRUE)

MI_S32 MI_SCL_DRVCFG_GetRingLineCnt(MI_U16 u16RingLineCnt, MI_SYS_RAM_e eRam, MI_SYS_PixelFormat_e ePixelFormat, MI_U16 u16PortBufHeight,
                                    MI_U16 *pu16RingBufHeight);
MI_BOOL MI_SCL_CHECK_IsOutputRealTimeJpeg(MI_U32 u32BindMode, mi_sys_BindChnPort_t *pstBindModeInfo);

MI_SCL_IMPL_ModuleRes_t g_stSclModRes;
MI_SCL_IMPL_ModDbgParams_t *gp_stSclModDbgParams;

MI_S32 MI_SCL_IMPL_LockChn(MI_SCL_IMPL_ChnRes_t *pstChnnInfo);
MI_S32 MI_SCL_IMPL_UnLockChn(MI_SCL_IMPL_ChnRes_t *pstChnnInfo);

#include "mi_scl_trans.c"
#include "mi_scl_check.c"
#include "mi_scl_drvgetcfg.c"
#include "mi_scl_drvcfg.c"
#include "mi_scl_modparam.c"
#include "mi_scl_pass.c"

#define MI_SCL_PLATFORM_SUPPORT_STRETCH 1
#define MI_SCL_DIRECT_OSD_BUF_MAX_NUM   8
#define MI_SCL_DIRECT_STRIDE_ALIGN      16
#define MI_SCL_DIRECT_PLANE_MAX_NUM     2
#define MI_SCL_TIME_STAMP_VSYNC         0x68

#define MI_SCL_CHECK_POINTER(line, pointer)        \
    do                                             \
    {                                              \
        if (!(pointer))                            \
        {                                          \
            DBG_ERR(line, "null pointer err\n");   \
            return MI_ERR_SCL_NULL_PTR;            \
        }                                          \
    } while (0)

static void _MI_SCL_IMPL_Isr(MI_U32 irq, void *data)
{
    u64 uVar1;
    MI_U16 MVar2;
    MHAL_CMDQ_CmdqInterface_t *cmdinf;
    MI_S32 MVar3;
    MI_U32 MVar4;
    MI_SCL_DEV MVar5;
    MI_SCL_DEV MVar6;
    u32 uVar7;
    MI_SCL_IMPL_DropFenceInfo_t *pstSclDropFifo;
    MI_U32 *pMVar8;
    MI_SCL_IMPL_ModuleDbglAttr_t *pMVar9;
    s64 lVar10;
    u64 local_50;
    MHalVpeIrqStatus_e eIrqStatus;
    CamOsTimespec_t stTime1;
    MI_SCL_IMPL_IsrAttr_t *pstSclIsrAttr = data;

    MVar5 = pstSclIsrAttr->devId;
    pMVar9 = gp_stSclModDbgParams->pstModuleDbgAttr;
    CamOsMemset(&eIrqStatus,0,4);
    eIrqStatus = MI_SCL_DRVCFG_CheckIrq(&pstSclIsrAttr->stMhalIrqCfg);
    pstSclIsrAttr->eSclIrqStatus = eIrqStatus;
    CamOsGetMonotonicTime(&stTime1);
    *(u32 *)((char *)&local_50 + 4) = (int)((u64)(u32)stTime1.nSec * 1000000 >> 0x20);
    local_50 = (((u64)(u32)(*(u32 *)((char *)&stTime1.nSec + 4) * 1000000 + *(u32 *)((char *)&local_50 + 4)) << 32) | (u32)((int)((u64)(u32)stTime1.nSec * 1000000)));
    lVar10 = ((s64)(stTime1.nNanoSec) / (s64)(1000));
    if ((int)(pMVar9->stDevDbgAttr[MVar5].u32Dbglev << 0x1d) < 0)
        SCL_DBG_PRINT("[%s]:[%d]dev%d irqstatus %d time %llu\n", __FUNCTION__, 0x44, g_stSclModRes.stDevRes[MVar5].devId, eIrqStatus, lVar10 + local_50);
    if (eIrqStatus != E_MHAL_SCL_IRQ_NONE)
    {
        MVar6 = g_stSclModRes.stDevRes[MVar5].mainDevId;
        if ((int)(pMVar9->stDevDbgAttr[MVar5].u32Dbglev << 0x1c) < 0)
        {
            cmdinf = g_stSclModRes.stDevRes[MVar5].pstCmdQInf;
            if (cmdinf == NULL)
            {
                uVar7 = 0xffff;
            }
            else
            {
                MVar2 = MI_SCL_DRVCFG_ReadFence(cmdinf);
                uVar7 = (u32)MVar2;
            }
            CamOsMemset(&stTime1,0,8);
            HAL_SCL_CHIP_GetMultiRingHwInfo((MI_SCL_IMPL_MultiRingInfoRes_t *)&stTime1);
            if ((int)(pMVar9->stDevDbgAttr[MVar5].u32Dbglev << 0x1c) < 0)
                SCL_DBG_PRINT("[%s]:[%d]t:%llu ISR Dev%d, Stat: %d, Hfs: %u, Lct: 0x%x, Fidx: 0x%x, MFidx: 0x%x, MChnId: 0x%x\n", __FUNCTION__, 0x54, lVar10 + local_50, g_stSclModRes.stDevRes[MVar5].devId, eIrqStatus, uVar7, (u32)stTime1.nSec & 0xffff, (u32)stTime1.nSec >> 0x10, *(u32 *)((char *)&stTime1.nSec + 4) & 0xffff, *(u32 *)((char *)&stTime1.nSec + 4) >> 0x10);
        }
        if (((int)(eIrqStatus << 0x1f) < 0) && (MVar4 = pstSclIsrAttr->u32VsyncCnt + 1, pstSclIsrAttr->u32VsyncCnt = MVar4, MVar4 == 1))
            g_mi_sys_internal_apis.mi_sys_RecodeTimeStamp(0x5e,"E_MHAL_SCL_IRQ_VSYNC");
        pMVar8 = pstSclIsrAttr->u32LowLatencyIsrCnt;
        uVar7 = 0;
        do
        {
            if ((0x20 << (uVar7 & 0xff) & eIrqStatus) != E_MHAL_SCL_IRQ_NONE)
            {
                *pMVar8 = *pMVar8 + 1;
                g_mi_sys_internal_apis.mi_sys_GetCurPts(&pstSclIsrAttr->u64FrameDoneTime);
                g_mi_sys_internal_apis.mi_sys_NotifyWakeupISREvent (g_stSclModRes.stDevRes[MVar6].hMiDev,0,-1,1);
            }
            uVar7 = uVar7 + 1;
            pMVar8 = pMVar8 + 1;
        } while (uVar7 != 3);
        if ((int)(eIrqStatus << 0xf) < 0)
            pstSclIsrAttr->u32DoubleVsyncCnt = pstSclIsrAttr->u32DoubleVsyncCnt + 1;
        if ((int)(eIrqStatus << 0x1d) < 0)
        {
            if (g_stSclModRes.stDevRes[MVar5].pstCmdQInf != NULL)
            {
                pstSclDropFifo = g_stSclModRes.stDevRes[MVar5].stSclDropFence;
                *(u32 *)&stTime1.nSec = (u32)stTime1.nSec & 0xffffff00;
                MVar3 = MI_SCL_PASS_GetDropFifoEmptyNode(pstSclDropFifo,(MI_U8 *)&stTime1);
                if (MVar3 == 0)
                {
                    MVar2 = MI_SCL_DRVCFG_ReadFence(g_stSclModRes.stDevRes[MVar5].pstCmdQInf);
                    MI_SCL_PASS_PushDropFifo(pstSclDropFifo,(MI_U8)stTime1.nSec,MVar2);
                }
            }
            pstSclIsrAttr->u32FrameDropCnt = pstSclIsrAttr->u32FrameDropCnt + 1;
        }
        if ((int)(eIrqStatus << 0x1b) < 0)
            pstSclIsrAttr->u32CrcFailCnt = pstSclIsrAttr->u32CrcFailCnt + 1;
        if ((eIrqStatus & (E_MHAL_SCL_IRQ_FRAMEDROP|E_MHAL_SCL_IRQ_FRAMEDONE)) != E_MHAL_SCL_IRQ_NONE)
        {
            pstSclIsrAttr->u32FrameDoneCnt = pstSclIsrAttr->u32FrameDoneCnt + 1;
            CamOsGetMonotonicTime(&stTime1);
            uVar1 = (u64)(u32)stTime1.nSec;
            lVar10 = ((s64)(stTime1.nNanoSec) / (s64)(1000));
            uVar1 = lVar10 + (((u64)(u32)(*(u32 *)((char *)&stTime1.nSec + 4) * 1000000 + (int)(uVar1 * 1000000 >> 0x20)) << 32) | (u32)((int)(uVar1 * 1000000)));
            pstSclIsrAttr->u64FrameDoneTime = uVar1;
            if ((int)(pMVar9->stDevDbgAttr[MVar5].u32Dbglev << 0x1d) < 0)
                SCL_DBG_PRINT("[%s]:[%d]dev%d scl donecnt %d status %d time %llu\n", __FUNCTION__, 0x8d, g_stSclModRes.stDevRes[MVar5].devId, pstSclIsrAttr->u32FrameDoneCnt, eIrqStatus, uVar1);
            g_mi_sys_internal_apis.mi_sys_GetCurPts(&pstSclIsrAttr->u64FrameDoneTime);
            g_mi_sys_internal_apis.mi_sys_NotifyWakeupISREvent (g_stSclModRes.stDevRes[MVar6].hMiDev,0,-1,0);
        }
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

static MI_S32 _MI_SCL_IMPL_OnGetInputPortBindCapability(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort, mi_sys_BindChnPort_t *pstChnPeerOutputPort, mi_sys_PortBindCaps_t *pstPortBindCaps, void *pUsrData)
{
    MI_BOOL MVar1;
    MI_S32 MVar3;
    u32 uVar4;
    MI_SCL_IMPL_ChnRes_t *pMVar5;

    if (pstPortBindCaps == NULL)
    {
        DBG_ERR(196, "null pointer err\n");
        MVar3 = MI_ERR_SCL_NULL_PTR;
    }
    else
    {
        uVar4 = (u32)pstChnCurInputPort->u8DevId;
        if ((((uVar4 < 2) && (g_stSclModRes.stDevRes[uVar4].bCreate == 1)) && ((u32)pstChnCurInputPort->u16ChnId < gp_stSclModDbgParams->pstModuleDbgAttr->u32MaxChnNum + 2)) && ((pMVar5 = g_stSclModRes.stDevRes[uVar4].pstChnRes[pstChnCurInputPort->u16ChnId], pMVar5 != NULL && (pMVar5->bCreate == 1))))
        {
            pstPortBindCaps->u16ExtSupportedBindMode = 0;
            MVar1 = HAL_SCL_PLATFORM_SupportInputImiEmiMode(pMVar5->eSrcSelect);
            if (((MVar1 == 1) || (MVar1 = HAL_SCL_PLATFORM_SupportInputIspRealTime(pMVar5->eSrcSelect), MVar1 == 1)) || ((MVar1 = HAL_SCL_PLATFORM_SupportInputYuvRealTime(pMVar5->eSrcSelect), MVar1 == 1 || (MVar1 = HAL_SCL_PLATFORM_SupportInputHvpRealTime(pMVar5->eSrcSelect), MVar1 == 1))))
                pstPortBindCaps->u16ExtSupportedBindMode = pstPortBindCaps->u16ExtSupportedBindMode | 4;
            MVar1 = HAL_SCL_PLATFORM_SupportInputBufferConfig(pMVar5->eSrcSelect);
            MVar3 = 0;
            if (MVar1 == 1)
                pstPortBindCaps->u16ExtSupportedBindMode = pstPortBindCaps->u16ExtSupportedBindMode | 9;
        }
        else
        {
            DBG_ERR(204, "Dev%d chn%d not create\n", (u32)pstChnCurInputPort->u8DevId, (u32)pstChnCurInputPort->u16ChnId);
            MVar3 = MI_ERR_SCL_INVALID_DEVID;
        }
    }
    return MVar3;
}

static MI_S32 _MI_SCL_IMPL_OnGetOutputPortBindCapability(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort, mi_sys_BindChnPort_t *pstChnPeerInputPort, mi_sys_PortBindCaps_t *pstPortBindCaps, void *pUsrData)
{
    u8 bVar1;
    MI_BOOL MVar2;
    MI_S32 MVar4;
    u32 uVar5;
    MI_SCL_IMPL_ChnRes_t *pMVar6;

    if (pstPortBindCaps == NULL)
    {
        DBG_ERR(236, "null pointer err\n");
        MVar4 = MI_ERR_SCL_NULL_PTR;
    }
    else
    {
        uVar5 = (u32)pstChnCurOutputPort->u8DevId;
        if ((((uVar5 < 2) && (g_stSclModRes.stDevRes[uVar5].bCreate == 1)) && ((u32)pstChnCurOutputPort->u16ChnId < gp_stSclModDbgParams->pstModuleDbgAttr->u32MaxChnNum + 2)) && ((pMVar6 = g_stSclModRes.stDevRes[uVar5].pstChnRes[pstChnCurOutputPort->u16ChnId], pMVar6 != NULL && (pMVar6->bCreate == 1))))
        {
            bVar1 = pstChnCurOutputPort->u8PortId;
            pstPortBindCaps->u16ExtSupportedBindMode = 0xd;
            MVar2 = HAL_SCL_PLATFORM_SupportOutputRing(pMVar6->stOutputPortRes[bVar1].eMhalDmaPortId);
            if (MVar2 == 1)
                pstPortBindCaps->u16ExtSupportedBindMode = pstPortBindCaps->u16ExtSupportedBindMode | 0x10;
            MVar4 = 0;
        }
        else
        {
            DBG_ERR(245, "Dev%d chn%d not create\n", (u32)pstChnCurOutputPort->u8DevId, (u32)pstChnCurOutputPort->u16ChnId);
            MVar4 = MI_ERR_SCL_INVALID_DEVID;
        }
    }
    return MVar4;
}

static MI_U32 _MI_SCL_IMPL_OnGetPassInputPortNum(void)
{
    return MI_SCL_INPUT_PORT_MAX_NUM;
}

static MI_U32 _MI_SCL_IMPL_GetPassOutputPortNum(void)
{
    return MI_SCL_OUTPUT_PORT_MAX_NUM;
}

static MI_S32 _MI_SCL_IMPL_ModuleonGetInterBindInputPortPassId(MI_SYS_DRV_HANDLE hDrvHandle, MI_SYS_ChnPort_t *pstChnPort, MI_U8 *u8PassId, MI_U8 *u8PortId, void *pUsrData)
{
    if (u8PassId == NULL)
    {
        DBG_ERR(280, "null pointer err\n");
    }
    else if (u8PortId == NULL)
    {
        DBG_ERR(281, "null pointer err\n");
    }
    else
    {
        if (pstChnPort != NULL)
        {
            *u8PassId = 0;
            *u8PortId = 0;
            return 0;
        }
        DBG_ERR(282, "null pointer err\n");
    }
    return -0x5fdddffa;
}

static MI_S32 _MI_SCL_IMPL_ModuleonGetInterBindOutputPortPassId(MI_SYS_DRV_HANDLE hDrvHandle, MI_SYS_ChnPort_t *pstChnPort, MI_U8 *u8PassId, MI_U8 *u8PortId, void *pUsrData)
{
    if (u8PassId == NULL)
    {
        DBG_ERR(297, "null pointer err\n");
    }
    else if (u8PortId == NULL)
    {
        DBG_ERR(298, "null pointer err\n");
    }
    else
    {
        if (pstChnPort != NULL)
        {
            *u8PassId = 0;
            *u8PortId = (MI_U8)pstChnPort->u32PortId;
            return 0;
        }
        DBG_ERR(299, "null pointer err\n");
    }
    return -0x5fdddffa;
}

static MI_S32 _MI_SCL_IMPL_ConfigRamBuf(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u32DevId, mi_sys_RamBufConf_t *pstRamBufCfg)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = &g_stSclModRes.stDevRes[u32DevId];
    MI_SYS_RAM_e eRam;
    MI_U32 i;

    for (i = 0; i < MI_SCL_HWSCL_MAX_NUM; i++)
    {
        pstRamBufCfg->u32RamSize += pstDevRes->u32MaxSclRamSize[i];
    }
    if (pstRamBufCfg->u32RamSize)
    {
        eRam = E_MI_SYS_NONE;
        HAL_SCL_PLATFORM_GetOutPutRealTimeRamType(&eRam);
        pstRamBufCfg->eRamTypeCfg = eRam == E_MI_SYS_SRAM ? E_MI_SYS_NEND_SRAM : E_MI_SYS_NEND_DRAM;
    }
    else
    {
        pstRamBufCfg->eRamTypeCfg = pstDevRes->bUsePreDevSram == TRUE ? E_MI_SYS_NEND_PREDEVBUF : E_MI_SYS_NONEND_RAM;
    }
    DBG_INFO(0x14a, "RamTypeCfg %d, alloc size %d \n", pstRamBufCfg->eRamTypeCfg, pstRamBufCfg->u32RamSize);

    return MI_SUCCESS;
}

static MI_S32 _MI_SCL_IMPL_BdmaCpyDirectOsdBuf(MI_SCL_DirectOsdBuf_t *pstDstOsdBuf, MI_SCL_DirectOsdBuf_t *pstSrcOsdBuf, MI_PHY *aphyNeedFree)
{
    MI_S32 MVar1;
    MI_SCL_DirectOsdBuf_t *pMVar2;
    MI_SCL_DirectOsdBuf_t *pMVar3;
    int iVar4;
    MI_PHY *pMVar5;
    MI_SYS_WindowRect_t stDstRect;
    MI_SYS_WindowRect_t stSrcRect;
    MI_SYS_FrameData_t stDstBuf;
    MI_SYS_FrameData_t stSrcBuf;

    iVar4 = 0;
    pMVar2 = pstDstOsdBuf;
    pMVar3 = pstSrcOsdBuf;
    pMVar5 = aphyNeedFree + -1;
    do
    {
        if (*(int *)((int)pMVar5 + 0xc) != 0 || (int)pMVar5[1] != 0)
        {
            CamOsMemset(&stSrcBuf,0,0xa8);
            CamOsMemset(&stSrcRect,0,8);
            CamOsMemset(&stDstBuf,0,0xa8);
            CamOsMemset(&stDstRect,0,8);
            stSrcRect.u16Height = (MI_U16)pMVar3->astOsdBuf[0].u32Height;
            stSrcRect.u16Width = (MI_U16)pMVar3->astOsdBuf[0].u32Width;
            stSrcRect.u16X = 0;
            stSrcBuf.ePixelFormat = pstSrcOsdBuf->ePixelFormat;
            stSrcBuf.u32Stride[0] = pMVar3->astOsdBuf[0].u32Stride;
            stSrcRect.u16Y = 0;
            stDstRect.u16X = 0;
            stSrcBuf.phyAddr[0] = pMVar3->astOsdBuf[0].phyAddr;
            stDstRect.u16Y = 0;
            stDstRect.u16Height = (MI_U16)pMVar2->astOsdBuf[0].u32Height;
            stDstRect.u16Width = (MI_U16)pMVar2->astOsdBuf[0].u32Width;
            stDstBuf.ePixelFormat = pstDstOsdBuf->ePixelFormat;
            stDstBuf.u32Stride[0] = pMVar2->astOsdBuf[0].u32Stride;
            stDstBuf.phyAddr[0] = pMVar2->astOsdBuf[0].phyAddr;
            stDstBuf.u16Width = stDstRect.u16Width;
            stDstBuf.u16Height = stDstRect.u16Height;
            stSrcBuf.u16Width = stSrcRect.u16Width;
            stSrcBuf.u16Height = stSrcRect.u16Height;
            MVar1 = MI_SCL_DRVCFG_BufBlitPa(&stDstBuf,&stDstRect,&stSrcBuf,&stSrcRect);
            if (MVar1 != 0)
            {
                DBG_ERR(2340, "support %d, OsdNum %d BdmaCpy fail!\n", 1, (int)pstSrcOsdBuf);
                return MVar1;
            }
        }
        iVar4 = iVar4 + 1;
        pMVar3 = (MI_SCL_DirectOsdBuf_t *)&pMVar3->astOsdBuf[0].stOsdAlphaAttr.stAlphaPara;
        pMVar2 = (MI_SCL_DirectOsdBuf_t *)&pMVar2->astOsdBuf[0].stOsdAlphaAttr.stAlphaPara;
        pMVar5 = pMVar5 + 1;
    } while (iVar4 != 8);
    return 0;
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
        DBG_ERR(2389, "support %d, BdmaCpy fail!\n", MI_SCL_PLATFORM_SUPPORT_STRETCH);
    }

    return s32Ret;
}

static MS_S32 _MI_SCL_IMPL_MiSysAlloc(MS_U8 *pu8Name, MS_U32 u32Size, MS_PHYADDR *phyAddr)
{
    MI_S32 MVar1;

    MVar1 = g_mi_sys_internal_apis.mi_sys_MMA_Alloc ((MI_U8 *)"mma_heap_name0",(MI_U8 *)"scl-mhal",(MI_U32)pu8Name,(MI_PHY *)u32Size );
    return MVar1;
}

static MI_S32 _MI_SCL_IMPL_MiSysFree(MI_PHY phyAddr)
{
    return g_mi_sys_internal_apis.mi_sys_MMA_Free(phyAddr);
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
    int iVar2;
    int iVar3;
    MS_PHYADDR *phyAddr;
    u32 uVar4;
    u32 uVar5;
    MS_U8 *pu8Name;
    u32 v2;
    MI_U32 u32Bits;
    MI_U32 u32HwLimitStride;

    uVar4 = 0;
    u32Bits = 0;
    u32HwLimitStride = 0;
    pstDirectOsdBuf = CamOsMemAlloc(0x148);
    if (pstDirectOsdBuf == NULL)
    {
        DBG_ERR(2471, "Alloc error!\n");
    }
    else
    {
        CamOsMemset(pstDirectOsdBuf,0,0x148);
        CamOsMemcpy(pstDirectOsdBuf,pstSrcOsdBuf,0x148);
        HAL_SCL_PLATFORM_GetOsdHwLimitStride(&u32HwLimitStride);
        for (; v2 = uVar4 & 0xff, v2 < pstSrcOsdBuf->u8OsdBufCnt; uVar4 = uVar4 + 1)
        {
            if (u32HwLimitStride < pstDirectOsdBuf->astOsdBuf[v2].u32Stride)
            {
                MI_SCL_TRANS_PixelToBit(pstDirectOsdBuf->ePixelFormat,pstDirectOsdBuf->astOsdBuf[v2].u32Width,&u32Bits);
                phyAddr = (MS_PHYADDR *)pstDirectOsdBuf->astOsdBuf[v2].u32Height;
                uVar5 = (u32Bits + 0x7f) >> 3 & 0x1ffffff0;
                pstDirectOsdBuf->astOsdBuf[v2].u32Stride = uVar5;
                pu8Name = (MS_U8 *)((int)phyAddr * uVar5);
                if (pu8Name == NULL)
                {
                    DBG_ERR(2494, "Alloc size is 0! Stride%d, Height%d", pstDirectOsdBuf->astOsdBuf[v2].u32Stride, pstDirectOsdBuf->astOsdBuf[v2].u32Height);
                }
                else
                {
                    _MI_SCL_IMPL_MiSysAlloc(pu8Name,(MS_U32)&pstDirectOsdBuf->astOsdBuf[v2].phyAddr,phyAddr);
                    iVar2 = (int)pstDirectOsdBuf->astOsdBuf[v2].phyAddr;
                    iVar3 = *(int *)((int)&pstDirectOsdBuf->astOsdBuf[v2].phyAddr + 4);
                    if (iVar2 != 0 || iVar3 != 0)
                    {
                        *(int *)(aphyNeedFree + v2) = iVar2;
                        *(int *)((int)(aphyNeedFree + v2) + 4) = iVar3;
                        DBG_INFO(2508, "u8OsdBufID %d,Alloc Size 0x%x phyAddr 0x%px\n", v2, (u32)pu8Name, pstDirectOsdBuf->astOsdBuf[v2].phyAddr);
                        goto LAB_60008768;
                    }
                    DBG_ERR(2503, "Alloc Fail! Size 0x%x\n", (u32)pu8Name);
                }
                _MI_SCL_IMPL_FreeDirectOsdBuf(pstDirectOsdBuf,aphyNeedFree);
                pstDirectOsdBuf = NULL;
                break;
            }
            LAB_60008768:;
        }
    }
    return pstDirectOsdBuf;
}

static MI_SCL_DirectBuf_t *_MI_SCL_IMPL_AllocDirectValidAddrBuf(MI_SCL_DirectBuf_t *pstDstBuf)
{
    MI_SCL_DirectBuf_t *pstDirectBuf;
    u32 uVar3;
    MS_PHYADDR *phyAddr;
    u32 uVar4;
    int iVar5;
    MI_U32 MVar6;
    MS_U8 *pu8Name;

    pstDirectBuf = CamOsMemAlloc(0x30);
    if (pstDirectBuf == NULL)
    {
        DBG_ERR(2537, "Replaceed buf error!\n");
        return NULL;
    }
    CamOsMemset(pstDirectBuf,0,0x30);
    CamOsMemcpy(pstDirectBuf,pstDstBuf,0x30);
    phyAddr = (MS_PHYADDR *)pstDstBuf->ePixelFormat;
    if (phyAddr == (MS_PHYADDR *)0xb)
    {
        MVar6 = pstDirectBuf->u32Height;
        uVar4 = (pstDirectBuf->u32Width + 0xf) & 0xfffffff0;
        pstDirectBuf->u32Stride[0] = uVar4;
        pstDirectBuf->u32Stride[1] = uVar4;
        pu8Name = (MS_U8 *)(MVar6 * uVar4 * 3 >> 1);
    }
    else
    {
        if (phyAddr != NULL)
        {
            pu8Name = (MS_U8 *)pstDstBuf->ePixelFormat;
            DBG_ERR(2557, "Fmt: %d not support\n", pu8Name);
            _MI_SCL_IMPL_FreeDirectBuf(pstDirectBuf);
            return NULL;
        }
        MVar6 = pstDirectBuf->u32Height;
        uVar4 = (pstDirectBuf->u32Width * 2 + 0xf) & 0xfffffff0;
        pstDirectBuf->u32Stride[0] = uVar4;
        pstDirectBuf->u32Stride[1] = 0;
        pu8Name = (MS_U8 *)(MVar6 * uVar4);
    }
    _MI_SCL_IMPL_MiSysAlloc(pu8Name,(MS_U32)pstDirectBuf->phyAddr,phyAddr);
    uVar4 = (u32)pstDirectBuf->phyAddr[0];
    iVar5 = *(int *)((int)pstDirectBuf->phyAddr + 4);
    if (uVar4 != 0 || iVar5 != 0)
    {
        uVar3 = pstDirectBuf->u32Height * pstDirectBuf->u32Stride[0];
        *(u32 *)(pstDirectBuf->phyAddr + 1) = uVar4 + uVar3;
        *(u32 *)((int)pstDirectBuf->phyAddr + 0xc) = iVar5 + (u32)((u32)(uVar4) + (u32)(uVar3) < (u32)(uVar4));
        DBG_INFO(2571, "Alloc Size: 0x%x,stride %d, phyAddr 0x%px\n", (u32)pu8Name, pstDirectBuf->u32Stride[0], pstDirectBuf->phyAddr[0], pstDirectBuf->phyAddr[1]);
        return pstDirectBuf;
    }
    DBG_ERR(2564, "Alloc Fail! Size: 0x%x\n", pu8Name);
    _MI_SCL_IMPL_FreeDirectBuf(pstDirectBuf);
    return NULL;
}

static MI_S32 _MI_SCL_IMPL_CreatExternChn(MI_SCL_CHANNEL ChnId)
{
    MI_SCL_ChannelAttr_t stChnAttr;
    MI_SYS_ChnPort_t stChnPort;
    MI_S32 s32Ret = MI_SUCCESS;

    CamOsMemset(&stChnPort, 0, sizeof(stChnPort));
    CamOsMemset(&stChnAttr, 0, sizeof(stChnAttr));
    s32Ret |= MI_SCL_IMPL_CreateChannel(MI_SCL_EXTERN_CHN_DEV_ID, ChnId, &stChnAttr);
    s32Ret |= MI_SCL_IMPL_StartChannel(MI_SCL_EXTERN_CHN_DEV_ID, ChnId);
    s32Ret |= MI_SCL_IMPL_EnableOutputPort(MI_SCL_EXTERN_CHN_DEV_ID, ChnId, 0);
    stChnPort.eModId = E_MI_MODULE_ID_SCL;
    stChnPort.u32DevId = MI_SCL_EXTERN_CHN_DEV_ID;
    stChnPort.u32ChnId = ChnId;
    stChnPort.u32PortId = 0;
    s32Ret |= g_mi_sys_internal_apis.mi_sys_SetChnOutputPortDepth(&stChnPort, 1, 2);

    return s32Ret;
}

static MI_S32 _MI_SCL_IMPL_DestroyExternChn(MI_SCL_CHANNEL ChnId)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret |= MI_SCL_IMPL_DisableOutputPort(MI_SCL_EXTERN_CHN_DEV_ID, ChnId, 0);
    s32Ret |= MI_SCL_IMPL_StopChannel(MI_SCL_EXTERN_CHN_DEV_ID, ChnId);
    s32Ret |= MI_SCL_IMPL_DestroyChannel(MI_SCL_EXTERN_CHN_DEV_ID, ChnId, FALSE);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_WRN(0x177, "Dev%d Chn%d DestroyExternChn fail\n", MI_SCL_EXTERN_CHN_DEV_ID, ChnId);
    }

    return s32Ret;
}

static MI_S32 _MI_SCL_IMPL_SetDevInitParam(MI_SCL_IMPL_DevRes_t *pstDevRes)
{
    MI_SCL_IMPL_ModuleDbglAttr_t *pMVar1;
    CamOsRwsem_t *p0;
    u32 v3;
    CamOsRwsem_t **pppvVar2;

    v3 = 0;
    pMVar1 = gp_stSclModDbgParams->pstModuleDbgAttr;
    pstDevRes->u32SquenceNumber = 0xffffffff;
    pstDevRes->u32RingSclId = 0xffffffff;
    pstDevRes->bNeedIndividual = 1;
    pstDevRes->u8InitAtomValue = pMVar1->stDevDbgAttr[pstDevRes->devId].au8ChnMaxEnqTasks[0];
    pppvVar2 = pstDevRes->pstChnnRwMutex;
    while ( 1 )
    {
        if (gp_stSclModDbgParams->pstModuleDbgAttr->u32MaxChnNum + 2 <= v3)
            return 0;
        p0 = CamOsMemAlloc(4);
        *pppvVar2 = p0;
        if (p0 == NULL)
            break;
        CamOsRwsemInit(p0);
        v3 = v3 + 1;
        pppvVar2 = pppvVar2 + 1;
    }
    DBG_ERR(398, "dev %d chnid %d, Alloc fail\n", pstDevRes->devId, v3);
    return MI_ERR_SCL_NOMEM;
}

static MI_S32 _MI_SCL_IMPL_SetChnInitParam(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId)
{
    u32 uVar1;
    MI_BOOL MVar2;
    MI_SCL_HWSclId_e eMISclId;
    MI_SCL_IMPL_SourceSelect_e MVar3;
    u32 uVar4;
    MI_SCL_IMPL_ChnRes_t *pMVar5;
    MI_SCL_IMPL_ChnRes_t *pstChnRes;
    u32 uVar6;
    MI_SCL_IMPL_ModuleDbglAttr_t *pMVar7;
    MI_BOOL bVar8;

    pstChnRes = g_stSclModRes.stDevRes[DevId].pstChnRes[ChnId];
    pMVar7 = gp_stSclModDbgParams->pstModuleDbgAttr;
    if (DevId == 3)
    {
        MVar3 = E_MI_SCL_SRC_FROM_RDMA1;
    LAB_6000c16e:
        pstChnRes->eSrcSelect = MVar3;
    }
    else
    {
        MVar3 = E_MI_SCL_SRC_FROM_INVALID;
        do
        {
            if ((1 << (MVar3 & 0xff) & g_stSclModRes.stDevRes[DevId].u32SclSrcMask) != 0)
                goto LAB_6000c16e;
            MVar3 = MVar3 + E_MI_SCL_SRC_FROM_ISP_REALTIME;
        } while (MVar3 != E_MI_SCL_SRC_FROM_MAX);
    }
    MVar2 = MI_SCL_CHECK_IsExternChn(DevId,ChnId);
    uVar4 = g_stSclModRes.stDevRes[DevId].stSclDevAttr.u32NeedUseHWOutPortMask;
    if (MVar2 == 1)
    {
        if ((uVar4 & 4) == 0)
        {
            DBG_ERR(443, "check stretch buffer portmask fail,dev %d portmask %d,need use portmask %d", g_stSclModRes.stDevRes[DevId].devId, g_stSclModRes.stDevRes[DevId].stSclDevAttr.u32NeedUseHWOutPortMask, 4);
            return MI_ERR_SCL_ILLEGAL_PARAM;
        }
        pstChnRes->u32NeedUseHWOutPortMask = 4;
    }
    else
        pstChnRes->u32NeedUseHWOutPortMask = uVar4;
    MI_SCL_DRVCFG_ChnAttachScl(pstChnRes,pstChnRes->eSrcSelect);
    pstChnRes->astHalPipeRes[10].stAttr.eFormat = E_MI_SYS_PIXEL_FRAME_FORMAT_MAX;
    CamOsAtomicSet(&pstChnRes->stAtomTask,0);
    pstChnRes->stInputPortRes[0].stBindSetting.u16BindMode = 1;
    uVar4 = (u32)pMVar7->stDevDbgAttr[DevId].u8ChnDbgLv[ChnId][0];
    bVar8 = uVar4 == ChnId;
    if (bVar8)
        uVar4 = (u32)pMVar7->stDevDbgAttr[DevId].u8ChnDbgLv[ChnId][1];
    pstChnRes->stChnDbgInfo.bAvgMode = 1;
    uVar1 = 0;
    pMVar5 = pstChnRes;
    if (bVar8)
        pstChnRes->stChnDbgInfo.u32Dbglev = uVar4;
LAB_6000c2e4:
    do
    {
        uVar6 = uVar1;
        uVar4 = uVar6 & 0xff;
        if (uVar4 < 3)
        {
            eMISclId = 1 << (uVar6 & 0xff);
            uVar4 = (uVar4 + 1) & 0xff;
            uVar1 = uVar6 + 1;
            if ((eMISclId & pstChnRes->u32NeedUseHWOutPortMask) == E_MI_SCL_HWSCLID_INVALID)
                goto LAB_6000c2e4;
            pMVar5->stOutputPortRes[0].eHWSclId = eMISclId;
            MI_SCL_TRANS_MISclIdToMhalDmaPort(eMISclId,&pMVar5->stOutputPortRes[0].eMhalDmaPortId);
            pstChnRes->astHalPipeRes[uVar6].stAttr.eFormat = E_MI_SYS_PIXEL_FRAME_FORMAT_MAX;
            pMVar5->stOutputPortRes[0].stBindSetting.u16BindMode = 1;
            pMVar5->stOutputPortRes[0].stBindModeInfo.eModId = E_MI_MODULE_ID_MAX;
            pMVar5->stOutputPortRes[0].u8SclId = (MI_U8)uVar6;
            pMVar7 = gp_stSclModDbgParams->pstModuleDbgAttr;
            pMVar5->stOutputPortRes[0].stOrigOutPutParam.ePixelFormat = E_MI_SYS_PIXEL_FRAME_FORMAT_MAX;
            pMVar5->stOutputPortRes[0].u16RingLineCnt = pMVar7->stHWSclDbgAttr[uVar6].u16RingLineCnt;
            pMVar5->stOutputPortRes[0].eMhalFilterType = pMVar7->stHWSclDbgAttr[uVar6].eMhalFilterType;
            pMVar5->stOutputPortRes[0].bEnableTileMode = pMVar7->stHWSclDbgAttr[uVar6].bEnableTileMode;
            pMVar5->stOutputPortRes[0].stPortDebugInfo.bCrcCheck = pMVar7->stHWSclDbgAttr[uVar6].bCrcCheck ;
            CamOsMemcpy(&pMVar5->stOutputPortRes[0].stPortDebugInfo.stByteWriteDbgInfo, &pMVar7->stHWSclDbgAttr[uVar6].stByteWriteInstall,4);
        }
        else
        {
            pMVar5->stOutputPortRes[0].eHWSclId = E_MI_SCL_HWSCL_MAX;
            pMVar5->stOutputPortRes[0].eMhalDmaPortId = E_MHAL_SCL_PORT_MAX;
            pMVar5->stOutputPortRes[0].u8SclId = 3;
        }
        pMVar5 = (MI_SCL_IMPL_ChnRes_t *) (pMVar5->stOutputPortRes[0].stOutputBufferInfo.stPlaneBuffInfo[4].phyAddr + 2);
        uVar1 = uVar4;
        if (pMVar5 == (MI_SCL_IMPL_ChnRes_t *) (pstChnRes->stOutputPortRes[2].stOutputBufferInfo.stPlaneBuffInfo[4].phyAddr + 2))
            return 0;
    } while ( 1 );
}

static MI_S32 _MI_SCL_IMPL_StretchBuf(MI_SCL_DirectBuf_t *pstSrcBuf, MI_SYS_WindowRect_t *pstSrcCrop, MI_SCL_DirectBuf_t *pstDstBuf, MI_SCL_FilterType_e eFilterType)
{
    MI_SYS_DRV_HANDLE pvVar1;
    MI_SYS_DirectBufTask_t *p0;
    MI_SCL_IMPL_ChnRes_t *pMVar3;
    MI_S32 MVar4;
    MI_SCL_CHANNEL ChnId;
    MI_U32 MVar5;
    u32 uVar6;
    MI_SYS_PixelFormat_e MVar7;
    MI_SYS_WindowRect_t stInputCropWin;
    MI_SCL_OutPortParam_t stOutputParam;

    CamOsMemset(&stOutputParam,0,0x18);
    CamOsMemset(&stInputCropWin,0,8);
    DBG_ENTER(532, "src buffer wxh %dx%d, pixel %d, addr 0x%llx,size %d,stride %d, crop(%d,%d,%d,%d), dest buffer wxh %dx%d, pixel %d, addr 0x%llx,size %d, stride %d, filter %d\n", pstSrcBuf->u32Width, pstSrcBuf->u32Height, pstSrcBuf->ePixelFormat, pstSrcBuf->phyAddr[0], pstSrcBuf->u32BuffSize, pstSrcBuf->u32Stride[0], (u32)pstSrcCrop->u16X, (u32)pstSrcCrop->u16Y, (u32)pstSrcCrop->u16Width, (u32)pstSrcCrop->u16Height, pstDstBuf->u32Width, pstDstBuf->u32Height, pstDstBuf->ePixelFormat, pstDstBuf->phyAddr[0], pstDstBuf->u32BuffSize, pstDstBuf->u32Stride[0], eFilterType);
    p0 = CamOsMemAlloc(0xf10);
    if (p0 == NULL)
    {
        DBG_ERR(543, "malloc failed!\n");
        return MI_ERR_SCL_NOMEM;
    }
    CamOsMemset(p0,0,0xf10);
    ChnId = gp_stSclModDbgParams->pstModuleDbgAttr->u32MaxChnNum;
    pMVar3 = g_stSclModRes.stDevRes[1].pstChnRes[ChnId];
    if (pMVar3 == NULL)
    {
        MVar4 = _MI_SCL_IMPL_CreatExternChn(ChnId);
        if (MVar4 != 0)
            goto LAB_6000e5c4;
        pMVar3 = g_stSclModRes.stDevRes[1].pstChnRes [gp_stSclModDbgParams->pstModuleDbgAttr->u32MaxChnNum];
    }
    MVar4 = MI_SCL_CHECK_StretchParam(pMVar3,pstSrcBuf,pstDstBuf,pstSrcCrop,E_MI_SYS_BIND_TYPE_FRAME_BASE, E_MI_SYS_COMPRESS_MODE_NONE,E_MI_SYS_COMPRESS_MODE_NONE);
    if (MVar4 == 0)
    {
        pMVar3 = g_stSclModRes.stDevRes[1].pstChnRes [gp_stSclModDbgParams->pstModuleDbgAttr->u32MaxChnNum];
        if ((pstSrcCrop->u16Width == 0) || (pstSrcCrop->u16Height == 0))
        {
            stInputCropWin.u16X = 0;
            stInputCropWin.u16Y = 0;
            stInputCropWin.u16Width = (MI_U16)pstSrcBuf->u32Width;
            stInputCropWin.u16Height = (MI_U16)pstSrcBuf->u32Height;
        }
        else
            CamOsMemcpy(&stInputCropWin,pstSrcCrop,8);
        MVar4 = MI_SCL_IMPL_SetInputPortCrop(1,gp_stSclModDbgParams->pstModuleDbgAttr->u32MaxChnNum,&stInputCropWin);
        if (MVar4 == 0)
        {
            stOutputParam.stSCLOutputSize.u16Width = (MI_U16)pstDstBuf->u32Width;
            stOutputParam.stSCLOutputSize.u16Height = (MI_U16)pstDstBuf->u32Height;
            stOutputParam.ePixelFormat = pstDstBuf->ePixelFormat;
            MVar4 = MI_SCL_IMPL_SetOutputPortParam(1,gp_stSclModDbgParams->pstModuleDbgAttr->u32MaxChnNum,0,&stOutputParam);
            if ((MVar4 == 0) && (MVar4 = MI_SCL_TRANS_MIFiltertypeToMhal (eFilterType,&pMVar3->stOutputPortRes[0].eMhalFilterType), pvVar1 = g_stSclModRes.stDevRes[1].hMiDev, MVar4 == 0))
            {
                p0->u8PassId = 0;
                p0->miSysDrvHandle = pvVar1;
                MVar5 = gp_stSclModDbgParams->pstModuleDbgAttr->u32MaxChnNum;
                p0->stInputPortBufConf[0].bDirectBuf = 1;
                p0->stInputPortBufConf[0].eBufType = E_MI_SYS_BUFDATA_FRAME;
                p0->u16ChnId = (MI_U16)MVar5;
                p0->u8InputPortCnt = 1;
                p0->u8OutputPortCnt = 1;
                uVar6 = *(u32 *)((int)pstSrcBuf->phyAddr + 4);
                *(int *)((int)&p0->stInputPortBufConf[0].stFrameCfg + 0x28) = (int)pstSrcBuf->phyAddr[0];
                *(u32 *)((int)&p0->stInputPortBufConf[0].stFrameCfg + 0x2c) = uVar6;
                uVar6 = *(u32 *)((int)pstSrcBuf->phyAddr + 0xc);
                *(int *)((int)&p0->stInputPortBufConf[0].stFrameCfg + 0x30) = (int)pstSrcBuf->phyAddr[1];
                *(u32 *)((int)&p0->stInputPortBufConf[0].stFrameCfg + 0x34) = uVar6;
                p0->stInputPortBufConf[0].stFrameMetaCfg.u32BufSize = pstSrcBuf->u32BuffSize;
                p0->stInputPortBufConf[0].stFrameCfg.u16Width = (MI_U16)pstSrcBuf->u32Width;
                p0->stInputPortBufConf[0].stFrameCfg.u16Height = (MI_U16)pstSrcBuf->u32Height;
                MVar7 = pstSrcBuf->ePixelFormat;
                p0->stInputPortBufConf[0].stFrameCfg.eCompressMode = E_MI_SYS_COMPRESS_MODE_NONE;
                p0->stInputPortBufConf[0].stFrameCfg.eFrameScanMode = E_MI_SYS_FRAME_SCAN_MODE_PROGRESSIVE;
                p0->stInputPortBufConf[0].stFrameCfg.eFormat = MVar7;
                *(short *)(p0->stInputPortBufConf[0].stMultiPlaneCfg.stFrameCfgs[1].u32MetaDataSize + 1) = (short)pstSrcBuf->u32Stride[0];
                MVar5 = pstSrcBuf->u32Stride[1];
                p0->stOutputPortBufConf[0].bDirectBuf = 1;
                p0->stOutputPortBufConf[0].eBufType = E_MI_SYS_BUFDATA_FRAME;
                *(short *)((int)p0->stInputPortBufConf[0].stMultiPlaneCfg.stFrameCfgs[1]. u32MetaDataSize + 6) = (short)MVar5;
                uVar6 = *(u32 *)((int)pstDstBuf->phyAddr + 4);
                *(int *)((int)&p0->stOutputPortBufConf[0].stFrameCfg + 0x28) = (int)pstDstBuf->phyAddr[0];
                *(u32 *)((int)&p0->stOutputPortBufConf[0].stFrameCfg + 0x2c) = uVar6;
                uVar6 = *(u32 *)((int)pstDstBuf->phyAddr + 0xc);
                *(int *)((int)&p0->stOutputPortBufConf[0].stFrameCfg + 0x30) = (int)pstDstBuf->phyAddr[1];
                *(u32 *)((int)&p0->stOutputPortBufConf[0].stFrameCfg + 0x34) = uVar6;
                p0->stOutputPortBufConf[0].stFrameMetaCfg.u32BufSize = pstDstBuf->u32BuffSize;
                p0->stOutputPortBufConf[0].stFrameCfg.u16Width = (MI_U16)pstDstBuf->u32Width;
                p0->stOutputPortBufConf[0].stFrameCfg.u16Height = (MI_U16)pstDstBuf->u32Height;
                MVar7 = pstDstBuf->ePixelFormat;
                p0->stOutputPortBufConf[0].stFrameCfg.eCompressMode = E_MI_SYS_COMPRESS_MODE_NONE;
                p0->stOutputPortBufConf[0].stFrameCfg.eFrameScanMode = E_MI_SYS_FRAME_SCAN_MODE_PROGRESSIVE;
                p0->stOutputPortBufConf[0].stFrameCfg.eFormat = MVar7;
                *(short *)(p0->stOutputPortBufConf[0].stMultiPlaneCfg.stFrameCfgs[1].u32MetaDataSize + 1) = (short)pstDstBuf->u32Stride[0];
                *(short *)((int)p0->stOutputPortBufConf[0].stMultiPlaneCfg.stFrameCfgs[1]. u32MetaDataSize + 6) = (short)pstDstBuf->u32Stride[1];
                DBG_KMSG(643, "mi_sys_DoDirectBufTask\n");
                MVar4 = g_mi_sys_internal_apis.mi_sys_DoDirectBufTask(p0,-1);
                pstDstBuf->u32Stride[0] = pMVar3->stOutputPortRes[0].stOutputBufferInfo.stPlaneBuffInfo[0].u32Stride[0];
                pstDstBuf->u32Stride[1] = *(MI_U32 *) ((int)pMVar3->stOutputPortRes[0].stOutputBufferInfo.stPlaneBuffInfo[0].u32Stride + 4);
                DBG_EXIT_OK(649, "dest buffer stride %d, %d\n", pstDstBuf->u32Stride[0], pstDstBuf->u32Stride[1]);
                goto LAB_6000e5c4;
            }
        }
        MVar4 = MI_ERR_SCL_ILLEGAL_PARAM;
    }
    else
        MVar4 = MI_ERR_SCL_NOT_SUPPORT;
LAB_6000e5c4:
    CamOsMemRelease(p0);
    return MVar4;
}

MI_S32 MI_SCL_IMPL_RegisterDbgCb(MI_SCL_IMPL_DebugfsOps_t *pDebugCb)
{
    gp_stSclModDbgParams->pstSclDebugfsOps = CamOsMemAlloc(sizeof(MI_SCL_IMPL_DebugfsOps_t));
    if (!gp_stSclModDbgParams->pstSclDebugfsOps)
    {
        DBG_ERR(0x29b, "pstSclDebugfsOps alloc fail \n");
        return MI_ERR_SCL_NOMEM;
    }
    CamOsMemset(gp_stSclModDbgParams->pstSclDebugfsOps, 0, sizeof(MI_SCL_IMPL_DebugfsOps_t));
    CamOsMemcpy(gp_stSclModDbgParams->pstSclDebugfsOps, pDebugCb, sizeof(MI_SCL_IMPL_DebugfsOps_t));

    return MI_SUCCESS;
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
    MI_SCL_IMPL_ModDbgParams_t *pMVar1;
    MI_SCL_IMPL_ModDbgParams_t *pMVar2;
    MI_SCL_IMPL_ProcfsOps_t *pMVar4;

    gp_stSclModDbgParams = CamOsMemAlloc(0x10);
    if (gp_stSclModDbgParams == NULL)
    {
        DBG_ERR(695, "gp_stModDbgParams alloc fail \n");
    }
    else
    {
        CamOsMemset(gp_stSclModDbgParams,0,0x10);
        gp_stSclModDbgParams->pstSclModRes = &g_stSclModRes;
        pMVar1 = gp_stSclModDbgParams;
        pMVar4 = CamOsMemAlloc(0x54);
        pMVar2 = gp_stSclModDbgParams;
        pMVar1->pstSclProcfsOps = pMVar4;
        if (pMVar2->pstSclProcfsOps != NULL)
        {
            CamOsMemset(pMVar2->pstSclProcfsOps,0,0x54);
            pMVar1 = gp_stSclModDbgParams;
            gp_stSclModDbgParams->pstSclProcfsOps->OnSCL_IMPL_DisableOutputPort = MI_SCL_IMPL_DisableOutputPort;
            pMVar1->pstSclProcfsOps->OnSCL_IMPL_EnableOutputPort = MI_SCL_IMPL_EnableOutputPort;
            pMVar1->pstSclProcfsOps->OnSCL_IMPL_GetOutputPortParam = MI_SCL_IMPL_GetOutputPortParam;
            pMVar1->pstSclProcfsOps->OnSCL_IMPL_SetOutputPortParam = MI_SCL_IMPL_SetOutputPortParam;
            pMVar1->pstSclProcfsOps->OnSCL_IMPL_StartChannel = MI_SCL_IMPL_StartChannel;
            pMVar1->pstSclProcfsOps->OnSCL_IMPL_StopChannel = MI_SCL_IMPL_StopChannel;
            pMVar1 = gp_stSclModDbgParams;
            gp_stSclModDbgParams->pstSclProcfsOps->OnSCL_IMPL_LockChn = MI_SCL_IMPL_LockChn;
            pMVar1->pstSclProcfsOps->OnSCL_IMPL_UnLockChn = MI_SCL_IMPL_UnLockChn;
            pMVar1->pstSclProcfsOps->OnSCL_TRANS_SysOutputTaskToCommonBufferInfo = MI_SCL_TRANS_SysOutputTaskToCommonBufferInfo;
            pMVar1->pstSclProcfsOps->OnMHalVpeSclReset = MI_SCL_DRVCFG_Reset;
            pMVar1->pstSclProcfsOps->OnSCL_DRVCFG_PatgenConfig = MI_SCL_DRVCFG_PatgenConfig;
            pMVar1->pstSclProcfsOps->OnSCL_HAL_GetMultiRingHwInfo = HAL_SCL_CHIP_GetMultiRingHwInfo;
            pMVar1->pstSclProcfsOps->OnSCL_DRVCFG_ReadFence = MI_SCL_DRVCFG_ReadFence;
            pMVar1->pstSclProcfsOps->OnMI_SCL_RegisterDbgCb = MI_SCL_IMPL_RegisterDbgCb;
            pMVar1->pstSclProcfsOps->OnMI_SCL_UnRegisterDbgCb = MI_SCL_IMPL_UnRegisterDbgCb;
            pMVar1->pstSclProcfsOps->OnMI_SCL_DRVCFG_TsemUp = MI_SCL_DRVCFG_TsemUp;
            pMVar1->pstSclProcfsOps->OnMI_SCL_DRVCFG_TsemDown = MI_SCL_DRVCFG_TsemDown;
            pMVar1->pstSclProcfsOps->OnMI_SCL_DRVCFG_GetClkDescript = MI_SCL_DRVCFG_GetClkDescript;
            pMVar1->pstSclProcfsOps->OnMI_SCL_DRVCFG_SetClkCfg = MI_SCL_DRVCFG_SetClkCfg;
            pMVar1->pstSclProcfsOps->OnHAL_SCL_CHIP_GetProcessCnt = HAL_SCL_CHIP_GetProcessCnt;
            pMVar1->pstSclProcfsOps->OnMI_SCL_CHECK_DevChnCreate = MI_SCL_CHECK_DevChnCreate;
            g_mi_sys_internal_apis.mi_sys_Debug_InitMod(E_MI_MODULE_ID_SCL,pMVar1);
            MI_SCL_MODPARAM_AllocModuleDbg();
            MI_SCL_MODPARAM_UpdateModuleDbg();
            return;
        }
        DBG_ERR(703, "pstSclProcfsOps alloc fail \n");
    }
}

static void _MI_SCL_IMPL_ReleaseModDbgPrams(void)
{
    MI_SCL_IMPL_UnRegisterDbgCb();
    MI_SCL_MODPARAM_ReleaseModuleDbg();
    if ((gp_stSclModDbgParams != NULL) && (gp_stSclModDbgParams->pstSclProcfsOps != NULL))
    {
        CamOsMemRelease(gp_stSclModDbgParams->pstSclProcfsOps);
        gp_stSclModDbgParams->pstSclProcfsOps = NULL;
    }
    if ((gp_stSclModDbgParams != NULL) && (gp_stSclModDbgParams->pstSclDebugfsOps != NULL))
    {
        CamOsMemRelease(gp_stSclModDbgParams->pstSclDebugfsOps);
        gp_stSclModDbgParams->pstSclDebugfsOps = NULL;
    }
    if (gp_stSclModDbgParams != NULL)
    {
        CamOsMemRelease(gp_stSclModDbgParams);
        gp_stSclModDbgParams = NULL;
    }
    g_mi_sys_internal_apis.mi_sys_Debug_InitMod(E_MI_MODULE_ID_SCL,gp_stSclModDbgParams);
}

void MI_SCL_IMPL_Insmod(void)
{
    CamOsMemset(&g_stSclModRes,0,0x7b0);
    MI_SCL_DRVCFG_TsemInit();
    _MI_SCL_IMPL_AllocModDbgPrams();
    MI_SCL_DRVCFG_PlatformInit();
}

void MI_SCL_IMPL_Rmmod(void)
{
    MI_SCL_IMPL_DebugfsOps_t *pMVar1;

    MI_SCL_DRVCFG_PlatformDeInit();
    pMVar1 = MI_SCL_PASS_GetDebugProcfsOps();
    if ((pMVar1 != NULL) && (pMVar1->fpRemoveHvspFilterTbl != NULL))
        (*pMVar1->fpRemoveHvspFilterTbl)();
    _MI_SCL_IMPL_ReleaseModDbgPrams();
    MI_SCL_DRVCFG_TsemDeInit();
}

static void _MI_SCL_IMPL_UpdateModuleParam(void)
{
    MI_U32 *pMVar1;
    MI_SCL_IMPL_ModuleRes_t *pMVar2;
    s8 cVar3;
    int iVar4;
    MI_SCL_IMPL_ModuleDbglAttr_t *pMVar5;

    pMVar5 = gp_stSclModDbgParams->pstModuleDbgAttr;
    g_stSclModRes.u32ChipRevision = CamOsChipRevision();
    g_stSclModRes.eCurrChipIdx = mi_sys_GetPlatFormIdx();
    CamOsPrintf("chipidx %d, revision %d, max user channel %d\n",g_stSclModRes.eCurrChipIdx, g_stSclModRes.u32ChipRevision,gp_stSclModDbgParams->pstModuleDbgAttr->u32MaxChnNum);
    g_stSclModRes.u32IFCSclId = 0xffffffff;
    if (pMVar5->stFclk1Cfg.u32CurClkRateHz != 0)
        MI_SCL_DRVCFG_SetClkCfg(E_MI_SCL_IMPL_CLKTYPE_FCLK1,&pMVar5->stFclk1Cfg);
    pMVar2 = &g_stSclModRes;
    iVar4 = 0;
    do
    {
        iVar4 = iVar4 + 1;
        pMVar2->stSclIsrAttr[0].devId = 2;
        pMVar2 = (MI_SCL_IMPL_ModuleRes_t *)(pMVar2->stDevRes[0].pstChnRes + 5);
    } while (iVar4 != 0xb);
    g_stSclModRes.stJpeEmiLockAttr[0].u32BindRefCnt = 0;
    g_stSclModRes.stJpeEmiLockAttr[1].u32BindRefCnt = 0;
    g_stSclModRes.stJpeEmiLockAttr[2].u32BindRefCnt = 0;
    g_stSclModRes.stJpeEmiLockAttr[0].eLockPixel = E_MI_SYS_PIXEL_FRAME_FORMAT_MAX;
    g_stSclModRes.stJpeEmiLockAttr[1].eLockPixel = E_MI_SYS_PIXEL_FRAME_FORMAT_MAX;
    g_stSclModRes.stJpeEmiLockAttr[2].eLockPixel = E_MI_SYS_PIXEL_FRAME_FORMAT_MAX;
    cVar3 = '\v';
    pMVar1 = g_stSclModRes.au32FilterTblState;
    do
    {
        cVar3 = cVar3 + -1;
        if ((int)(*pMVar1 << 0x1e) < 0)
            *pMVar1 = *pMVar1 | 0xc;
        pMVar1 = pMVar1 + 1;
    } while (cVar3 != 0);
}

MI_S32 MI_SCL_IMPL_Init(void)
{
    DBG_ENTER(829, "");
    if (g_stSclModRes.u32InitCnt == 0)
    {
        g_stSclModRes.u32InitCnt = g_stSclModRes.u32InitCnt + 1;
        CAM_OS_INIT_LIST_HEAD((void *)((u8 *)&g_stSclModRes + 1760));
        CamOsMemCacheCreate(&g_stSclModRes.stInternalCachep,"mi_scl_Internalcachep",0x738,1);
        CamOsTsemInit(&g_stSclModRes.stStretchBuffer_semLock,1);
        CamOsTsemInit(&g_stSclModRes.u32DevCreateCnt_semlock,1);
        MI_SCL_MODPARAM_UpdateModuleDbg();
        _MI_SCL_IMPL_UpdateModuleParam();
        DBG_EXIT_OK(850, "");
    }
    else
    {
        g_stSclModRes.u32InitCnt = g_stSclModRes.u32InitCnt + 1;
        DBG_WRN(833, "Already Init\n");
    }
    return 0;
}

MI_S32 MI_SCL_IMPL_DeInit(void)
{
    u32 uVar3;
    MI_SCL_DEV DevId;
    u32 ChnId;
    MI_U32 *pMVar4;
    MI_SCL_IMPL_DevRes_t *pMVar5;
    MI_SCL_IMPL_ChnRes_t *pMVar6;
    MI_SCL_PORT PortId;
    MI_SYS_ChnPort_t stDstChnPort;
    MI_SYS_ChnPort_t stSrcChnPort;

    DBG_ENTER(862, "");
    if (g_stSclModRes.u32InitCnt == 0)
    {
        DBG_ERR(866, "already DeInit\n");
    }
    else
    {
        g_stSclModRes.u32InitCnt = g_stSclModRes.u32InitCnt - 1;
        if (g_stSclModRes.u32InitCnt == 0)
        {
            pMVar4 = &g_stSclModRes.stDevRes[0].u32CreateRefCnt;
            DevId = 0;
            while ( 1 )
            {
                pMVar5 = (MI_SCL_IMPL_DevRes_t *)(pMVar4 + -2);
                ChnId = 0;
                while ( 1 )
                {
                    uVar3 = gp_stSclModDbgParams->pstModuleDbgAttr->u32MaxChnNum;
                    if (uVar3 <= ChnId)
                        break;
                    if ((((((MI_SCL_IMPL_DevRes_t *)(pMVar4 + -2))->bCreate == 1) && (ChnId < uVar3 + 2)) && (pMVar6 = pMVar5->pstChnRes[0], pMVar6 != NULL)) && (pMVar6->bCreate == 1))
                    {
                        PortId = 0;
                        stDstChnPort.eModId = E_MI_MODULE_ID_SCL;
                        stDstChnPort.u32PortId = 0;
                        stDstChnPort.u32DevId = DevId;
                        stDstChnPort.u32ChnId = ChnId;
                        g_mi_sys_internal_apis.mi_sys_UnBindChnPort(NULL,&stDstChnPort);
                        do
                        {
                            if (pMVar5->pstChnRes[0]->stOutputPortRes[PortId].bEnable == 1)
                            {
                                stSrcChnPort.eModId = E_MI_MODULE_ID_SCL;
                                stSrcChnPort.u32DevId = DevId;
                                stSrcChnPort.u32ChnId = ChnId;
                                stSrcChnPort.u32PortId = PortId;
                                g_mi_sys_internal_apis.mi_sys_UnBindChnPort (&stSrcChnPort,NULL);
                                MI_SCL_IMPL_DisableOutputPort(DevId,ChnId,PortId);
                            }
                            PortId = PortId + 1;
                        } while (PortId != 3);
                        if (pMVar6->bStart == 1)
                            MI_SCL_IMPL_StopChannel(DevId,ChnId);
                        MI_SCL_IMPL_DestroyChannel(DevId,ChnId,0);
                    }
                    ChnId = ChnId + 1;
                    pMVar5 = (MI_SCL_IMPL_DevRes_t *)&pMVar5->u32CreateChnNum;
                }
                if (((MI_SCL_IMPL_DevRes_t *)(pMVar4 + -2))->bCreate == 1)
                {
                    while (*pMVar4 != 0)
                        MI_SCL_IMPL_DestroyDevice(DevId);
                }
                pMVar4 = pMVar4 + 0x2e;
                if (DevId != 0)
                    break;
                DevId = 1;
            }
            CamOsMemCacheDestroy(&g_stSclModRes.stInternalCachep);
            CamOsTsemDeinit(&g_stSclModRes.stStretchBuffer_semLock);
            CamOsTsemDeinit(&g_stSclModRes.u32DevCreateCnt_semlock);
            CamOsMemset(&g_stSclModRes,0,0x6f8);
            DBG_EXIT_OK(930, "");
        }
        else
        {
            DBG_WRN(872, "have another bin connect\n");
        }
    }
    return 0;
}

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

MI_S32 MI_SCL_IMPL_CreateDevice(MI_SCL_DEV MultiDevId, MI_SCL_DevAttr_t *pstSclDevAttr)
{
    MI_SCL_IMPL_ModDbgParams_t *pMVar1;
    void * (*p_Var2)(mi_sys_ModuleDevInfo_t *, void *, void *, CamProcEntry_t *);
    MI_BOOL MVar3;
    mi_sys_ModuleDevInfo_t *p0;
    MI_S32 MVar5;
    CamProcEntry_t *pCVar7;
    MI_SYS_DRV_HANDLE pvVar8;
    MI_SCL_IMPL_ModuleDbglAttr_t *pMVar9;
    MI_U32 MVar10;
    u32 uVar11;
    MI_SCL_IMPL_SourceSelect_e eSrcSelect;
    MI_SCL_IMPL_DevRes_t *pstDevRes;
    MI_SCL_DevAttr_t stCurSclDevAttr;

    MVar3 = HAL_SCL_PLATFORM_MultiDevIdSupport(MultiDevId);
    if (MVar3 == 0)
    {
        DBG_ERR(969, "MultiDevId %d not support\n", MultiDevId);
        return MI_ERR_SCL_ILLEGAL_PARAM;
    }
    p0 = CamOsMemAlloc(0x3a8);
    if (p0 == NULL)
    {
        DBG_ERR(983, "Dev%d alloc moduleinfo fail\n", MultiDevId);
        return MI_ERR_SCL_NOMEM;
    }
    CamOsMemset(p0,0,0x3a8);
    DBG_ENTER(989, "MultiDevId 0x%x, HWSclUse 0x%x, u32SubDevNum %u\n", MultiDevId, pstSclDevAttr->u32NeedUseHWOutPortMask, 1);
    MVar5 = MI_SCL_CHECK_DevAttr(MultiDevId,pstSclDevAttr);
    if ((MVar5 == 0) || (MVar5 == MI_ERR_SCL_EXIST))
    {
        pstDevRes = g_stSclModRes.stDevRes + MultiDevId;
        if (MVar5 == 0)
        {
            pMVar9 = gp_stSclModDbgParams->pstModuleDbgAttr;
            CamOsTsemDown(&g_stSclModRes.u32DevCreateCnt_semlock);
            if (g_stSclModRes.u32DevCreateCnt == 0 && g_stSclModRes.stDevRes[MultiDevId].u32CreateRefCnt == 0)
            {
                DBG_KMSG(1009, "MI_SCL_DRVCFG_Init  \n");
                MVar5 = MI_SCL_DRVCFG_Init();
                if (MVar5 == 0)
                {
                    DBG_INFO(1010, "exec function pass\n");
                }
                else
                    DBG_ERR(1010, "exec function failed\n");
            }
            g_stSclModRes.u32DevCreateCnt = g_stSclModRes.u32DevCreateCnt + 1;
            CamOsTsemUp(&g_stSclModRes.u32DevCreateCnt_semlock);
            p0->eModuleId = E_MI_MODULE_ID_SCL;
            p0->u8DevOutputPortNum = 3;
            pMVar1 = gp_stSclModDbgParams;
            p0->u8DevInputPortNum = 1;
            p0->u8DevId = (MI_U8)MultiDevId;
            MVar10 = pMVar1->pstModuleDbgAttr->u32MaxChnNum;
            p0->u8DevPassNum = 1;
            p0->u16DevChnNum = (short)MVar10 + 2;
            p0->u8ThreadPriority = (MI_U8)pMVar9->stDevDbgAttr[MultiDevId].u32threadPriority;
            p0->u16CpuMaskAffinity = pMVar9->stDevDbgAttr[MultiDevId].u16CpuMaskAffinity;
            p0->astModuleDevOps.onGetInterBindInputPortPassId = _MI_SCL_IMPL_ModuleonGetInterBindInputPortPassId;
            p0->astModuleDevOps.onGetInterBindOutputPortPassId = _MI_SCL_IMPL_ModuleonGetInterBindOutputPortPassId;
            p0->astDevPassOps[0].OnPreProcessInputTask = MI_SCL_PASS_OnPreProcessInputTask;
            p0->astDevPassOps[0].OnPrepareOutputTaskMetaInfo = MI_SCL_PASS_OnPrepareOutputTaskMetaInfo;
            p0->astDevPassOps[0].EnqueueInputTask = MI_SCL_PASS_EnqueueInputTask;
            p0->astDevPassOps[0].BarrierInputTask = MI_SCL_PASS_BarrierInputTask;
            p0->astDevPassOps[0].CheckInputTaskStatus = MI_SCL_PASS_CheckInputTaskStatus;
            p0->astDevPassOps[0].DequeueInputTask = MI_SCL_PASS_DequeueInputTask;
            p0->astDevPassOps[0].CheckOutputTaskStatus = MI_SCL_PASS_CheckOutputTaskStatus;
            p0->astDevPassOps[0].DequeueOutputTask = MI_SCL_PASS_DequeueOutputTask;
            p0->astDevPassOps[0].OnGetInputPortBindCapability = _MI_SCL_IMPL_OnGetInputPortBindCapability;
            p0->astDevPassOps[0].OnGetOutputPortBindCapability = _MI_SCL_IMPL_OnGetOutputPortBindCapability;
            p0->astDevPassOps[0].OnBindInputPort = MI_SCL_PASS_OnBindInputPort;
            p0->astDevPassOps[0].OnUnBindInputPortPost = MI_SCL_PASS_OnUnBindInputPort;
            p0->astDevPassOps[0].OnBindOutputPort = MI_SCL_PASS_OnBindOutputPort;
            p0->astDevPassOps[0].OnUnBindOutputPortPost = MI_SCL_PASS_OnUnBindOutputPort;
            p0->astDevPassOps[0].OnGetPassInputPortNum = _MI_SCL_IMPL_OnGetPassInputPortNum;
            p0->astDevPassOps[0].OnGetPassOutputPortNum = _MI_SCL_IMPL_GetPassOutputPortNum;
            p0->astDevPassOps[0].RejectCmdq = _MI_SCL_IMPL_RejectCmdq;
            p0->astDevPassOps[0].OnResetDevPass = MI_SCL_PASS_ResetDevPass;
            p0->astDevPassOps[0].NeedIndividualWorkThread = _MI_SCL_IMPL_NeedIndividualWorkThread;
            p0->astDevPassOps[0].OnPmSuspendNotify = MI_SCL_PASS_OnPmSuspendNotify;
            p0->astDevPassOps[0].OnPmResumeNotify = MI_SCL_PASS_OnPmResumeNotify;
            p0->astDevPassOps[0].OnSuspend = MI_SCL_PASS_OnSuspend;
            p0->astDevPassOps[0].OnResume = MI_SCL_PASS_OnResume;
            uVar11 = *(u32 *)((int)&pMVar9->stDevDbgAttr[MultiDevId].u64PmTimeoutLatencyNS + 4);
            *(int *)&p0->astDevPassOps[0].u64PmTimeoutLatencyNS = (int)pMVar9->stDevDbgAttr[MultiDevId].u64PmTimeoutLatencyNS;
            *(u32 *)((int)&p0->astDevPassOps[0].u64PmTimeoutLatencyNS + 4) = uVar11;
            CamOsSnprintf((char *)p0->astDevPassOps[0].as8DevPassName,0x20,"SCL-DEV%d",MultiDevId & 0xff);
            p0->astModuleDevOps.onConfigRamBuf = _MI_SCL_IMPL_ConfigRamBuf;
            if (pMVar9->stDevDbgAttr[MultiDevId].bUseCmdq == 1)
                p0->astDevPassOps[0].force_accept_multi_inputtsk_count = (gp_stSclModDbgParams->pstModuleDbgAttr->u32MaxChnNum + 2) * 4;
            p_Var2 = g_mi_sys_internal_apis.mi_sys_RegisterDev;
            pMVar1 = gp_stSclModDbgParams;
            pCVar7 = MI_DEVICE_GetSelfDir_scl();
            pvVar8 = (*p_Var2)(p0,pstDevRes,pMVar1,pCVar7);
            g_stSclModRes.stDevRes[MultiDevId].hMiDev = pvVar8;
            if (pvVar8 == (MI_SYS_DRV_HANDLE)0x0)
            {
                MVar5 = MI_ERR_SCL_NOTREADY;
                goto LAB_6000d5d6;
            }
            _MI_SCL_IMPL_SetDevInitParam(pstDevRes);
            g_stSclModRes.stDevRes[MultiDevId].multiDevId = MultiDevId;
            g_stSclModRes.stDevRes[MultiDevId].mainDevId = MultiDevId;
            g_stSclModRes.stDevRes[MultiDevId].devId = MultiDevId;
            g_stSclModRes.stDevRes[MultiDevId].u32MultiDevNum = 1;
            g_stSclModRes.stDevRes[MultiDevId].bCreate = 1;
            HAL_SCL_PLATFORM_GetDevSrcSelectMask(MultiDevId,&g_stSclModRes.stDevRes[MultiDevId].u32SclSrcMask);
            g_stSclModRes.stDevRes[MultiDevId].au32SubDevId[0] = MultiDevId;
        }
        CamOsMemset(&stCurSclDevAttr,0,4);
        HAL_SCL_PLATFORM_CalcSubDevSclHw(0,pstSclDevAttr,&stCurSclDevAttr);
        eSrcSelect = E_MI_SCL_SRC_FROM_INVALID;
        g_stSclModRes.stDevRes[MultiDevId].stSclDevAttr.u32NeedUseHWOutPortMask = g_stSclModRes.stDevRes[MultiDevId].stSclDevAttr.u32NeedUseHWOutPortMask | stCurSclDevAttr.u32NeedUseHWOutPortMask;
        g_stSclModRes.u32HaveUsedHWScl = stCurSclDevAttr.u32NeedUseHWOutPortMask | g_stSclModRes.u32HaveUsedHWScl;
        do
        {
            if ((1 << (eSrcSelect & 0xff) & g_stSclModRes.stDevRes[MultiDevId].u32SclSrcMask) != 0)
                MI_SCL_DRVCFG_RequestEnableIrq(pstDevRes,eSrcSelect,_MI_SCL_IMPL_Isr);
            eSrcSelect = eSrcSelect + E_MI_SCL_SRC_FROM_ISP_REALTIME;
        } while (eSrcSelect != E_MI_SCL_SRC_FROM_MAX);
        g_stSclModRes.stDevRes[MultiDevId].u32CreateRefCnt = g_stSclModRes.stDevRes[MultiDevId].u32CreateRefCnt + 1;
        MVar5 = 0;
        DBG_EXIT_OK(1139, "");
    }
    else
        MVar5 = MI_ERR_SCL_ILLEGAL_PARAM;
LAB_6000d5d6:
    CamOsMemRelease(p0);
    return MVar5;
}

MI_S32 MI_SCL_IMPL_DestroyDevice(MI_SCL_DEV DevId)
{
    MI_S32 MVar2;
    MI_SCL_CHANNEL ChnId;
    MI_SCL_DEV MVar4;
    MI_U32 MVar5;
    MI_U32 MVar6;
    MI_SCL_IMPL_DevRes_t *pstDevRes;
    MI_SCL_IMPL_SourceSelect_e eSrcSelect;
    u32 uVar7;

    DBG_ENTER(1159, "DevId %d \n", DevId);
    MVar2 = MI_SCL_CHECK_DestroyDev(DevId);
    if (MVar2 != MI_ERR_SCL_EXIST)
    {
        if (MVar2 != 0)
            return MI_ERR_SCL_ILLEGAL_PARAM;
        MVar5 = g_stSclModRes.stDevRes[DevId].u32MultiDevNum;
        ChnId = gp_stSclModDbgParams->pstModuleDbgAttr->u32MaxChnNum;
        if (g_stSclModRes.stDevRes[1].pstChnRes[ChnId] != NULL)
            _MI_SCL_IMPL_DestroyExternChn(ChnId);
        MVar6 = gp_stSclModDbgParams->pstModuleDbgAttr->u32MaxChnNum;
        if (g_stSclModRes.stDevRes[1].pstChnRes[MVar6 + 1] != NULL)
            _MI_SCL_IMPL_DestroyExternChn(MVar6 + 1);
        eSrcSelect = E_MI_SCL_SRC_FROM_INVALID;
        MVar4 = g_stSclModRes.stDevRes[DevId].mainDevId;
        pstDevRes = g_stSclModRes.stDevRes + MVar4;
        g_stSclModRes.u32HaveUsedHWScl = g_stSclModRes.u32HaveUsedHWScl & ~g_stSclModRes.stDevRes[MVar4].stSclDevAttr.u32NeedUseHWOutPortMask;
        do
        {
            if ((1 << (eSrcSelect & 0xff) & g_stSclModRes.stDevRes[MVar4].u32SclSrcMask) != 0)
                MI_SCL_DRVCFG_DisableFreeIrq(pstDevRes,eSrcSelect);
            eSrcSelect = eSrcSelect + E_MI_SCL_SRC_FROM_ISP_REALTIME;
        } while (eSrcSelect != E_MI_SCL_SRC_FROM_MAX);
        for (uVar7 = 0; uVar7 < gp_stSclModDbgParams->pstModuleDbgAttr->u32MaxChnNum + 2; uVar7 = uVar7 + 1)
        {
            if (pstDevRes->pstChnnRwMutex[0] != NULL)
            {
                CamOsRwsemDeinit(pstDevRes->pstChnnRwMutex[0]);
                CamOsMemRelease(pstDevRes->pstChnnRwMutex[0]);
                pstDevRes->pstChnnRwMutex[0] = NULL;
            }
            pstDevRes = (MI_SCL_IMPL_DevRes_t *)&pstDevRes->u32CreateChnNum;
        }
        DBG_KMSG(1228, "mi_sys_unregisterdev handle %px \n", g_stSclModRes.stDevRes[DevId].hMiDev);
        g_mi_sys_internal_apis.mi_sys_UnRegisterDev(g_stSclModRes.stDevRes[DevId].hMiDev);
        for (MVar6 = 0; MVar6 != MVar5; MVar6 = MVar6 + 1)
            CamOsMemset(g_stSclModRes.stDevRes + g_stSclModRes.stDevRes[DevId].au32SubDevId[MVar6],0,0xb8);
        CamOsTsemDown(&g_stSclModRes.u32DevCreateCnt_semlock);
        if (g_stSclModRes.u32DevCreateCnt == 1)
        {
            DBG_KMSG(1240, "MI_SCL_DRVCFG_DeInit \n");
            MVar2 = MI_SCL_DRVCFG_DeInit();
            if (MVar2 == 0)
            {
                DBG_INFO(1241, "exec function pass\n");
            }
            else
                DBG_ERR(1241, "exec function failed\n");
        }
        g_stSclModRes.u32DevCreateCnt = g_stSclModRes.u32DevCreateCnt - 1;
        CamOsTsemUp(&g_stSclModRes.u32DevCreateCnt_semlock);
    }
    DBG_EXIT_OK(1248, "\n");
    return 0;
}

static MI_S32 _MI_SCL_IMPL_AllocChannelMem(MI_SCL_DEV mainDevId, MI_SCL_CHANNEL ChnId)
{
    MI_SCL_IMPL_ChnRes_t *p0;
    MHalVpeSclOutputBufferConfig_t *p0_00;
    MI_SCL_DEV v2;
    MI_S32 MVar1;

    v2 = g_stSclModRes.stDevRes[mainDevId].mainDevId;
    p0 = CamOsMemAlloc(0x1250);
    g_stSclModRes.stDevRes[v2].pstChnRes[ChnId] = p0;
    if (p0 != NULL)
    {
        CamOsMemset(p0,0,0x1250);
        p0_00 = CamOsMemCacheAlloc(&g_stSclModRes.stInternalCachep);
        p0->pstSclOutBuffConfig = p0_00;
        if (p0_00 != NULL)
        {
            MVar1 = 0;
            CamOsMemset(p0_00,0,0x738);
            p0->devId = v2;
            p0->chnId = ChnId;
            goto LAB_60002692;
        }
    }
    MVar1 = MI_ERR_SCL_NOMEM;
LAB_60002692:
    if ((g_stSclModRes.stDevRes[v2].pstChnRes[ChnId] == NULL) || (p0->pstSclOutBuffConfig == NULL))
        DBG_ERR(1294, "dev%d chn%d, Alloc fail\n", v2, ChnId);
    return MVar1;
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
    MI_BOOL MVar1;
    MI_S32 MVar3;
    MI_SCL_IMPL_ModuleDbglAttr_t *pMVar4;
    MI_SCL_IMPL_ChnRes_t *pstChnRes;
    MI_SCL_DEV DevId_00;
    MI_SCL_IMPL_ChnRes_t *pstChnnInfo;
    MI_S32 local_40;
    MI_SYS_FrameBufExtraConfig_t stFrameBufExtConfig;

    CamOsMemset(&stFrameBufExtConfig,0,0xc);
    DBG_ENTER(1344, "dev %d, chn%d \n", DevId, ChnId);
    MVar3 = MI_SCL_CHECK_ChnAttr(DevId,ChnId,pstChnAttr);
    if (MVar3 != 0)
        return MI_ERR_SCL_NOT_SUPPORT;
    MVar3 = _MI_SCL_IMPL_AllocChannelMem(DevId,ChnId);
    if (MVar3 != 0)
    {
        _MI_SCL_IMPL_FreeChannelMem(DevId,ChnId);
        return MVar3;
    }
    pMVar4 = gp_stSclModDbgParams->pstModuleDbgAttr;
    pstChnnInfo = g_stSclModRes.stDevRes[DevId].pstChnRes[ChnId];
    MI_SCL_IMPL_LockChn(pstChnnInfo);
    DevId_00 = g_stSclModRes.stDevRes[DevId].mainDevId;
    pstChnRes = g_stSclModRes.stDevRes[DevId_00].pstChnRes[ChnId];
    MVar3 = MI_SCL_DRVCFG_ChnInit(pstChnRes);
    if (MVar3 == 0)
    {
        DBG_KMSG(1373, "dev %d chn %d \n", DevId_00, ChnId);
        CamOsMemcpy(&pstChnRes->stSclChnAttr,pstChnAttr,4);
        MVar3 = _MI_SCL_IMPL_SetChnInitParam(DevId_00,ChnId);
        if (MVar3 == 0)
        {
            MVar1 = MI_SCL_CHECK_IsExternChn(DevId,ChnId);
            if (MVar1 == 0)
                g_stSclModRes.stDevRes[DevId].u32CreateChnNum = g_stSclModRes.stDevRes[DevId].u32CreateChnNum + 1;
            g_stSclModRes.stDevRes[g_stSclModRes.stDevRes[DevId].mainDevId].pstChnRes[ChnId]->bCreate = 1;
            stFrameBufExtConfig.u16BufVAlignment = 1;
            stFrameBufExtConfig.u16BufChromaAlignment = 1;
            stFrameBufExtConfig.u16BufHAlignment = 0x10;
            g_mi_sys_internal_apis.mi_sys_SetInputPortBufExtConf (g_stSclModRes.stDevRes[DevId].hMiDev,(MI_U16)ChnId,0,0,&stFrameBufExtConfig);
            g_mi_sys_internal_apis.mi_sys_SetMaxEnqueueTasks (g_stSclModRes.stDevRes[DevId].hMiDev,0,(MI_U16)ChnId, (MI_U32)pMVar4->stDevDbgAttr[DevId].au8ChnMaxEnqTasks[ChnId]);
            DBG_EXIT_OK(1405, "");
            local_40 = 0;
            goto LAB_6000d86c;
        }
        DBG_ERR(1378, "dev %d,chn %d set chn param err", DevId_00, ChnId);
    }
    local_40 = 3;
LAB_6000d86c:
    MI_SCL_IMPL_UnLockChn(pstChnnInfo);
    return local_40;
}

MI_S32 MI_SCL_IMPL_DestroyChannel(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId, MI_BOOL bForce)
{
    MI_BOOL MVar1;
    MI_S32 MVar3;
    int iVar5;
    MI_SCL_IMPL_ChnRes_t *pstChnnInfo;
    MI_SCL_IMPL_ChnRes_t *pstChnRes;
    MI_SCL_PORT PortId;
    MI_SYS_ChnPort_t stSrcChnPort;

    DBG_ENTER(1428, "Dev %d chnId%d", DevId, ChnId);
    MVar3 = MI_SCL_CHECK_DevChnCreate(DevId,ChnId);
    if (MVar3 == 0)
    {
        pstChnnInfo = g_stSclModRes.stDevRes[DevId].pstChnRes[ChnId];
        PortId = 0;
        do
        {
            if (pstChnnInfo->stOutputPortRes[PortId].bEnable == 1)
            {
                if (bForce != 1)
                {
                    DBG_WRN(1458, "Dev%d Chn%d port%d not disable \n", DevId, ChnId, PortId);
                    goto LAB_6000daa4;
                }
                stSrcChnPort.eModId = E_MI_MODULE_ID_SCL;
                stSrcChnPort.u32DevId = DevId;
                stSrcChnPort.u32ChnId = ChnId;
                stSrcChnPort.u32PortId = PortId;
                g_mi_sys_internal_apis.mi_sys_UnBindChnPort(&stSrcChnPort,NULL);
                MI_SCL_IMPL_DisableOutputPort(DevId,ChnId,PortId);
            }
            PortId = PortId + 1;
        } while (PortId != 3);
        if ((bForce == 1) && (pstChnnInfo->bStart == 1))
            MI_SCL_IMPL_StopChannel(DevId,ChnId);
        MI_SCL_IMPL_LockChn(pstChnnInfo);
        iVar5 = 0;
        if (0x2c < pstChnnInfo->stOutputPortRes[0].stBindModeInfo.eModId - E_MI_MODULE_ID_VDF)
        {
            if (pstChnnInfo->stOutputPortRes[1].stBindModeInfo.eModId - E_MI_MODULE_ID_VDF < 0x2d)
            {
                iVar5 = 1;
            }
            else
            {
                if (0x2c < pstChnnInfo->stOutputPortRes[2].stBindModeInfo.eModId - E_MI_MODULE_ID_VDF)
                {
                    pstChnRes = g_stSclModRes.stDevRes[g_stSclModRes.stDevRes[DevId].mainDevId].pstChnRes [ChnId];
                    MI_SCL_DRVCFG_ChnDetachScl(pstChnRes);
                    MVar3 = MI_SCL_DRVCFG_ChnDeInit(pstChnRes);
                    if (MVar3 == 0)
                    {
                        iVar5 = 5;
                        DBG_INFO(1495, "exec function pass\n");
                    }
                    else
                    {
                        iVar5 = 1;
                        DBG_ERR(1495, "exec function failed\n");
                    }
                    MVar3 = MI_SCL_DRVCFG_RgnPassDeinit(pstChnRes);
                    if (MVar3 == 0)
                    {
                        iVar5 = 5;
                        DBG_INFO(1496, "exec function pass\n");
                    }
                    else
                    {
                        iVar5 = 1;
                        DBG_ERR(1496, "exec function failed\n");
                    }
                    pstChnnInfo->bCreate = 0;
                    MI_SCL_IMPL_UnLockChn(pstChnnInfo);
                    _MI_SCL_IMPL_FreeChannelMem(DevId,ChnId);
                    MVar1 = MI_SCL_CHECK_IsExternChn(DevId,ChnId);
                    if (MVar1 == 0)
                        g_stSclModRes.stDevRes[DevId].u32CreateChnNum = g_stSclModRes.stDevRes[DevId].u32CreateChnNum - 1;
                    DBG_EXIT_OK(1512, "");
                    return 0;
                }
                iVar5 = 2;
            }
        }
        DBG_ERR(1480, "Dev%d chn%d output%d still bind(%d-%d-%d-%d)\n", DevId, ChnId, iVar5, pstChnnInfo->stOutputPortRes[iVar5].stBindModeInfo.eModId, (u32)pstChnnInfo->stOutputPortRes[iVar5].stBindModeInfo.u8DevId, (u32)pstChnnInfo->stOutputPortRes[iVar5].stBindModeInfo.u16ChnId, (u32)pstChnnInfo->stOutputPortRes[iVar5].stBindModeInfo.u8PortId);
        if (pstChnnInfo != NULL)
            CamOsRwsemUpWrite(g_stSclModRes.stDevRes[DevId].pstChnnRwMutex[ChnId]);
    LAB_6000daa4:
        MVar3 = MI_ERR_SCL_BUSY;
    }
    else
        MVar3 = MI_ERR_SCL_INVALID_CHNID;
    return MVar3;
}

MI_S32 MI_SCL_IMPL_SetChnParam(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId, MI_SCL_ChnParam_t *pstChnParam)
{
    MI_S32 MVar2;
    MI_SYS_Rotate_e eRot;
    MI_SCL_IMPL_ChnRes_t *pstChnRes;
    MI_SCL_IMPL_ChnRes_t *pstChnnInfo;

    DBG_ENTER(1534, "DevId %d, chn%d, rot %d \n", DevId, ChnId, pstChnParam->eRot);
    MVar2 = MI_SCL_CHECK_ChnParam(DevId,ChnId,pstChnParam);
    if (MVar2 == 0)
    {
        pstChnnInfo = g_stSclModRes.stDevRes[DevId].pstChnRes[ChnId];
        MI_SCL_IMPL_LockChn(pstChnnInfo);
        if (pstChnnInfo->bStart == 1)
        {
            MVar2 = MI_ERR_SCL_NOT_SUPPORT;
            DBG_ERR(1548, "dev%d chn%d not stop channel\n", DevId, ChnId);
        }
        else
        {
            eRot = pstChnParam->eRot;
            pstChnRes = g_stSclModRes.stDevRes[g_stSclModRes.stDevRes[DevId].mainDevId].pstChnRes[ChnId];
            if (eRot == E_MI_SYS_ROTATE_NONE)
            {
                if (((int)(g_stSclModRes.stDevRes[DevId].u32SclSrcMask << 0x1b) < 0) && (pstChnRes->eSrcSelect != E_MI_SCL_SRC_FROM_RDMA1))
                    MI_SCL_DRVCFG_ChangeMultiChnSrc(pstChnRes,pstChnRes->stInputPortRes[0].stInputBuffInfo.eCompressMode, E_MI_SYS_ROTATE_NONE);
            }
            else if ((eRot < E_MI_SYS_ROTATE_NUM) && ((int)(g_stSclModRes.stDevRes[DevId].u32SclSrcMask << 0x1a) < 0))
            {
                if (pstChnRes->eSrcSelect != E_MI_SCL_SRC_FROM_RDMA_ROT)
                    MI_SCL_DRVCFG_ChangeMultiChnSrc(pstChnRes,pstChnRes->stInputPortRes[0].stInputBuffInfo.eCompressMode,eRot);
                pstChnRes->stOutputPortRes[0].stOrigOutPutParam.stSCLOutputSize.u16Width = (pstChnRes->stOutputPortRes[0].stOrigOutPutParam.stSCLOutputSize.u16Width + 1) & 0xfffe;
                pstChnRes->stOutputPortRes[0].stOrigOutPutParam.stSCLOutputSize.u16Height = (pstChnRes->stOutputPortRes[0].stOrigOutPutParam.stSCLOutputSize.u16Height + 1) & 0xfffe;
            }
            CamOsMemcpy(&pstChnRes->stSclChnParam,pstChnParam,4);
            DBG_EXIT_OK(1589, "");
            MVar2 = 0;
        }
        MI_SCL_IMPL_UnLockChn(pstChnnInfo);
    }
    else
        MVar2 = MI_ERR_SCL_NOT_SUPPORT;
    return MVar2;
}

MI_S32 MI_SCL_IMPL_GetChnParam(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId, MI_SCL_ChnParam_t *pstChnParam)
{
    MI_SCL_IMPL_ChnRes_t *pstChnRes;

    DBG_ENTER(0x642, "Dev %d, chn%d\n", DevId, ChnId);
    if (MI_SCL_CHECK_DevChnCreate(DevId, ChnId) != MI_SUCCESS)
    {
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    pstChnRes = g_stSclModRes.stDevRes[DevId].pstChnRes[ChnId];
    MI_SCL_IMPL_LockChn(pstChnRes);
    CamOsMemcpy(pstChnParam, &pstChnRes->stSclChnParam, sizeof(MI_SCL_ChnParam_t));
    MI_SCL_IMPL_UnLockChn(pstChnRes);
    DBG_EXIT_OK(0x64f, "get channel param rot %d \n", pstChnParam->eRot);

    return MI_SUCCESS;
}

MI_S32 MI_SCL_IMPL_SetInputPortCrop(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId, MI_SYS_WindowRect_t *pstCropInfo)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = &g_stSclModRes.stDevRes[DevId];
    MI_SCL_IMPL_ChnRes_t *pstMainChnRes;
    MI_SCL_IMPL_ChnRes_t *pstChnRes;
    MI_S32 s32Ret = MI_SUCCESS;

    DBG_ENTER(1629, "dev %d, chn %d, inputcrop(%d,%d,%d,%d) \n", DevId, ChnId, pstCropInfo->u16X, pstCropInfo->u16Y, pstCropInfo->u16Width,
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
            DBG_ERR(1657, "Dev%d chn%d inbind mode %d no support\n", DevId, ChnId, pstMainChnRes->eSrcSelect,
                    pstMainChnRes->stInputPortRes[0].stBindSetting.u16BindMode);
            s32Ret = MI_ERR_SCL_NOT_SUPPORT;
            goto EXIT;
        }
        CamOsMemcpy(&pstMainChnRes->stInputPortRes[0].stOrgInputRect, pstCropInfo, sizeof(MI_SYS_WindowRect_t));
        pstMainChnRes->stInputPortRes[0].bSetInputCrop = TRUE;
        DBG_EXIT_OK(1674, "\n");
    }
    else
    {
        DBG_INFO(1667, "Dev%d, chn%d, crop(%d,%d,%d,%d) \n", DevId, ChnId, pstCropInfo->u16X, pstCropInfo->u16Y, pstCropInfo->u16Width,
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

    DBG_ENTER(0x696, "dev %d, chn %d\n", DevId, ChnId);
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
    DBG_EXIT_OK(0x6ab, "get inputcrop(%d,%d,%d,%d)\n", pstCropInfo->u16X, pstCropInfo->u16Y, pstCropInfo->u16Width, pstCropInfo->u16Height);

    return MI_SUCCESS;
}

MI_S32 MI_SCL_IMPL_StartChannel(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = &g_stSclModRes.stDevRes[DevId];
    MI_SCL_IMPL_ChnRes_t *pstChnRes;

    DBG_ENTER(0x6b9, "dev %d, chn %d start\n", DevId, ChnId);
    if (MI_SCL_CHECK_DevChnCreate(DevId, ChnId) != MI_SUCCESS)
    {
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    pstChnRes = pstDevRes->pstChnRes[ChnId];
    MI_SCL_IMPL_LockChn(pstChnRes);
    if (!pstChnRes->bStart)
    {
        g_stSclModRes.stDevRes[pstDevRes->mainDevId].pstChnRes[ChnId]->bStart = TRUE;
        g_mi_sys_internal_apis.mi_sys_EnableInputPort(pstDevRes->hMiDev, ChnId, 0, 0);
        g_mi_sys_internal_apis.mi_sys_EnableChannel(pstDevRes->hMiDev, ChnId);
        MI_SCL_PASS_SetEnqueueMsg(DevId, ChnId, FALSE);
    }
    else
    {
        DBG_WRN(0x6d5, "Dev%d chn%d have start\n", DevId, ChnId);
    }
    MI_SCL_IMPL_UnLockChn(pstChnRes);
    DBG_EXIT_OK(0x6da, "\n");

    return MI_SUCCESS;
}

MI_S32 MI_SCL_IMPL_StopChannel(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = &g_stSclModRes.stDevRes[DevId];
    MI_SCL_IMPL_ChnRes_t *pstMainChnRes;
    MI_SCL_IMPL_ChnRes_t *pstChnRes;
    MI_U16 u16RetryCnt;

    DBG_ENTER(1770, "dev %d, chn %d stop\n", DevId, ChnId);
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
        g_mi_sys_internal_apis.mi_sys_DisableInputPort(pstDevRes->hMiDev, ChnId, 0, 0, 1000);
        g_mi_sys_internal_apis.mi_sys_DisableChannel(pstDevRes->hMiDev, ChnId);
        MI_SCL_PASS_SetEnqueueMsg(DevId, ChnId, FALSE);
        pstMainChnRes = g_stSclModRes.stDevRes[pstDevRes->mainDevId].pstChnRes[ChnId];
        u16RetryCnt = MI_SCL_STOP_RETRY_NUM;
        while (CamOsAtomicRead(&pstMainChnRes->stAtomTask))
        {
            u16RetryCnt--;
            if (!u16RetryCnt)
            {
                DBG_WRN(1812, "dev%d chn%d index%u atom %d\n", DevId, ChnId, 0, CamOsAtomicRead(&pstMainChnRes->stAtomTask));
                break;
            }
            CamOsMsSleep(20);
        }
    }
    else
    {
        DBG_INFO(1822, "dev%d chn%d have stop \n", DevId, ChnId);
    }
    DBG_EXIT_OK(1825, "\n");

    return MI_SUCCESS;
}

MI_S32 MI_SCL_IMPL_SetOutputPortParam(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId, MI_SCL_PORT portId, MI_SCL_OutPortParam_t *pstOutPortParam)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = &g_stSclModRes.stDevRes[DevId];
    MI_SCL_IMPL_OutputRes_t *pstOutputRes;
    MI_SCL_IMPL_ChnRes_t *pstMainChnRes;
    MI_SCL_IMPL_ChnRes_t *pstChnRes;
    MI_S32 s32Ret = MI_SUCCESS;

    DBG_ENTER(1839, "dev %d, chn %d, port%d, croprect(%d,%d,%d,%d), dest(%dx%d), pixel %d, mirror/flip(%d,%d), CompressMode %d\n", DevId, ChnId,
              portId, pstOutPortParam->stSCLOutCropRect.u16X, pstOutPortParam->stSCLOutCropRect.u16Y, pstOutPortParam->stSCLOutCropRect.u16Width,
              pstOutPortParam->stSCLOutCropRect.u16Height, pstOutPortParam->stSCLOutputSize.u16Width, pstOutPortParam->stSCLOutputSize.u16Height,
              pstOutPortParam->ePixelFormat, pstOutPortParam->bMirror, pstOutPortParam->bFlip, pstOutPortParam->eCompressMode);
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
        DBG_ERR(1862, "dev%d chn%d port%d bind scl%d err\n", DevId, ChnId, portId, pstOutputRes->u8SclId);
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
    DBG_EXIT_OK(1902, "\n");

EXIT:
    MI_SCL_IMPL_UnLockChn(pstChnRes);

    return s32Ret;
}

MI_S32 MI_SCL_IMPL_GetOutputPortParam(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId, MI_SCL_PORT PortId, MI_SCL_OutPortParam_t *pstOutPortParam)
{
    MI_SCL_IMPL_ChnRes_t *pstChnRes;

    DBG_ENTER(0x77c, "dev %d, chn %d, port%d\n", DevId, ChnId, PortId);
    if (MI_SCL_CHECK_DevChnCreateOutPortSupport(DevId, ChnId, PortId) != MI_SUCCESS)
    {
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    pstChnRes = g_stSclModRes.stDevRes[DevId].pstChnRes[ChnId];
    MI_SCL_IMPL_LockChn(pstChnRes);
    CamOsMemcpy(pstOutPortParam, &pstChnRes->stOutputPortRes[PortId].stOrigOutPutParam, sizeof(MI_SCL_OutPortParam_t));
    MI_SCL_IMPL_UnLockChn(pstChnRes);
    DBG_EXIT_OK(0x78b, "getoutput param croprect(%d,%d,%d,%d), dest(%dx%d), pixel %d, mirror/flip(%d,%d), CompressMode %d\n",
                pstOutPortParam->stSCLOutCropRect.u16X, pstOutPortParam->stSCLOutCropRect.u16Y, pstOutPortParam->stSCLOutCropRect.u16Width,
                pstOutPortParam->stSCLOutCropRect.u16Height, pstOutPortParam->stSCLOutputSize.u16Width, pstOutPortParam->stSCLOutputSize.u16Height,
                pstOutPortParam->ePixelFormat, pstOutPortParam->bMirror, pstOutPortParam->bFlip, pstOutPortParam->eCompressMode);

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
    DBG_ENTER(1954, "dev%d, chn%d, port%d Enable\n", DevId, ChnId, PortId);
    if (MI_SCL_CHECK_DevChnCreateOutPortSupport(DevId, ChnId, PortId) != MI_SUCCESS)
    {
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    pstChnRes = pstDevRes->pstChnRes[ChnId];
    MI_SCL_IMPL_LockChn(pstChnRes);
    if (pstChnRes->stOutputPortRes[PortId].eMhalDmaPortId >= E_MHAL_SCL_PORT_MAX)
    {
        DBG_ERR(1969, "Dev%d chn%d port%d DmaPort %d HwScl %d err\n", DevId, ChnId, PortId, pstChnRes->stOutputPortRes[PortId].eMhalDmaPortId,
                pstDevRes->stSclDevAttr.u32NeedUseHWOutPortMask);
        s32Ret = MI_ERR_SCL_INVALID_PORTID;
        goto EXIT;
    }
    if (!pstChnRes->stOutputPortRes[PortId].bEnable)
    {
        g_mi_sys_internal_apis.mi_sys_EnableOutputPort(pstDevRes->hMiDev, ChnId, 0, PortId);
        pstOutputRes = &g_stSclModRes.stDevRes[pstDevRes->mainDevId].pstChnRes[ChnId]->stOutputPortRes[PortId];
        if (HAL_SCL_PLATFORM_GetBufferWinAlign(pstOutputRes->stBindSetting.u16BindMode, pstOutputRes->stOrigOutPutParam.ePixelFormat,
                                               pstOutputRes->stOrigOutPutParam.eCompressMode, &stAlign)
            != MI_SUCCESS)
        {
            s32Ret = MI_ERR_SCL_NOT_SUPPORT;
            goto EXIT;
        }
        pstOutputRes->OutputPortId = PortId;
        pstOutputRes->bEnable = TRUE;
    }
    else
    {
        DBG_INFO(1998, "Dev%d chn%d port%d have enable \n", DevId, ChnId, PortId);
    }
    DBG_EXIT_OK(2001, "\n");

EXIT:
    MI_SCL_IMPL_UnLockChn(pstChnRes);

    return s32Ret;
}

MI_S32 MI_SCL_IMPL_DisableOutputPort(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId, MI_SCL_PORT PortId)
{
    u8 bVar1;
    u16 uVar2;
    MI_BOOL MVar3;
    MI_U32 MVar5;
    MI_SCL_IMPL_ChnRes_t *pMVar6;
    MI_S32 MVar7;
    MI_SCL_IMPL_ChnRes_t *pstChnnInfo;
    MI_SCL_DEV DevId_00;
    MI_U32 u32SramSize;

    DBG_ENTER(2017, "dev %d, chn %d, port%d Disable\n", DevId, ChnId, PortId);
    MVar5 = MI_SCL_CHECK_DevChnCreateOutPortSupport(DevId,ChnId,PortId);
    if (MVar5 == 0)
    {
        pstChnnInfo = g_stSclModRes.stDevRes[DevId].pstChnRes[ChnId];
        MVar7 = 0;
        if (pstChnnInfo->stOutputPortRes[PortId].bEnable == 0)
        {
            DBG_INFO(2031, "Dev %d, chnId %d, port %d, have disable \n", DevId, ChnId, PortId);
        }
        else
        {
            MI_SCL_IMPL_LockChn(pstChnnInfo);
            DevId_00 = g_stSclModRes.stDevRes[DevId].mainDevId;
            pMVar6 = g_stSclModRes.stDevRes[DevId_00].pstChnRes[ChnId];
            uVar2 = pMVar6->stOutputPortRes[PortId].stBindSetting.u16BindMode;
            pMVar6->stOutputPortRes[PortId].bEnable = 0;
            MVar3 = MI_SCL_CHECK_IsOutputRealTimeJpeg((u32)uVar2,&pMVar6->stOutputPortRes[PortId].stBindModeInfo);
            if (MVar3 != 0)
            {
                u32SramSize = MVar5;
                MI_SCL_TRANS_GetSclRamSize(pMVar6->stOutputPortRes[PortId].u16RingLineCnt, pMVar6->stOutputPortRes[PortId].stOrigOutPutParam.ePixelFormat, &pMVar6->stOutputPortRes[PortId].stOrigOutPutParam.stSCLOutputSize,0, &pMVar6->stOutputPortRes[PortId].stOutputSizeBufAlign,&u32SramSize);
                bVar1 = pMVar6->stOutputPortRes[PortId].u8SclId;
                if (g_stSclModRes.stDevRes[DevId_00].u32MaxSclRamSize[bVar1] == u32SramSize)
                {
                    g_stSclModRes.stDevRes[DevId_00].u32MaxSclRamSize[bVar1] = 0;
                    MI_SCL_PASS_FindSclJpegRamMaxSize(DevId_00,PortId);
                }
            }
            MI_SCL_IMPL_UnLockChn(pstChnnInfo);
            g_mi_sys_internal_apis.mi_sys_DisableOutputPort (g_stSclModRes.stDevRes[DevId].hMiDev,(MI_U16)ChnId,0,(MI_U8)PortId,1000);
            DBG_EXIT_OK(2063, "\n");
        }
    }
    else
        MVar7 = MI_ERR_SCL_NOT_SUPPORT;
    return MVar7;
}

MI_S32 MI_SCL_IMPL_StretchBufByVdec(mi_scl_DirectBuff_t *pstSrcBuf, mi_scl_StretchBufParam_t *pStretchParam, mi_scl_DirectBuff_t *pstDstBuf,
                                    MI_SCL_STRETCH_BUFF_CB_FUNC pfnCBFunction, void *pUserData)
{
    MI_SCL_IMPL_StretchBufList_t *pstStretchBuffListNode = NULL;
    MI_SYS_DirectBufTask_t *pstDirectBufTask;
    MI_SYS_BufFrameMetaConfig_t *pstFrameCfg;
    MI_SCL_IMPL_SourceSelect_e eSrcSelect;
    MI_SYS_CompressMode_e eSrcCompress;
    MI_SCL_OutPortParam_t stOutputParam;
    MI_SCL_IMPL_ChnRes_t *pstChnRes;
    MI_SYS_WindowRect_t stCropRect;
    MI_SCL_DirectBuf_t stSrcBuf;
    MI_SCL_DirectBuf_t stDstBuf;
    MI_S32 s32Ret;

    CamOsMemset(&stOutputParam, 0, sizeof(stOutputParam));
    CamOsMemset(&stCropRect, 0, sizeof(stCropRect));
    CamOsMemset(&stSrcBuf, 0, sizeof(stSrcBuf));
    CamOsMemset(&stDstBuf, 0, sizeof(stDstBuf));
    pstDirectBufTask = CamOsMemAlloc(sizeof(MI_SYS_DirectBufTask_t));
    if (!pstDirectBufTask)
    {
        DBG_ERR(2095, "malloc failed!\n");
        return MI_ERR_SCL_NOMEM;
    }
    CamOsMemset(pstDirectBufTask, 0, sizeof(MI_SYS_DirectBufTask_t));
    pstStretchBuffListNode = CamOsMemAlloc(sizeof(MI_SCL_IMPL_StretchBufList_t));
    if (!pstStretchBuffListNode)
    {
        DBG_ERR(2104, "pstStretchBuffListNode malloc failed!\n");
        s32Ret = MI_ERR_SCL_NOMEM;
        goto EXIT;
    }
    CamOsMemset(pstStretchBuffListNode, 0, sizeof(MI_SCL_IMPL_StretchBufList_t));
    if (g_stSclModRes.stDevRes[MI_SCL_EXTERN_CHN_DEV_ID].bCreate != TRUE)
    {
        DBG_ERR(2112, "need create Dev%d\n", MI_SCL_EXTERN_CHN_DEV_ID);
        s32Ret = MI_ERR_SCL_INVALID_DEVID;
        goto EXIT;
    }
    pstChnRes = g_stSclModRes.stDevRes[MI_SCL_EXTERN_CHN_DEV_ID].pstChnRes[MI_SCL_USER_CHN_NUM + 1];
    if (!pstChnRes)
    {
        s32Ret = _MI_SCL_IMPL_CreatExternChn(MI_SCL_USER_CHN_NUM + 1);
        if (s32Ret != MI_SUCCESS)
        {
            goto EXIT;
        }
        pstChnRes = g_stSclModRes.stDevRes[MI_SCL_EXTERN_CHN_DEV_ID].pstChnRes[MI_SCL_USER_CHN_NUM + 1];
    }
    if (pstSrcBuf->eBufType == E_MI_SYS_BUFDATA_FRAME)
    {
        stSrcBuf.u32Stride[0] = pstSrcBuf->stFrameData.u32Stride[0];
        stSrcBuf.u32Stride[1] = pstSrcBuf->stFrameData.u32Stride[1];
        stSrcBuf.phyAddr[0] = pstSrcBuf->stFrameData.phyAddr[0];
        stSrcBuf.phyAddr[1] = pstSrcBuf->stFrameData.phyAddr[1];
        stSrcBuf.u32BuffSize = pstSrcBuf->stFrameData.u32BuffSize;
        stSrcBuf.u32Width = pstSrcBuf->stFrameData.u32Width;
        stSrcBuf.u32Height = pstSrcBuf->stFrameData.u32Height;
        stSrcBuf.ePixelFormat = pstSrcBuf->stFrameData.ePixelFormat;
        eSrcCompress = E_MI_SYS_COMPRESS_MODE_NONE;
        pstChnRes->stInputPortRes[0].stBindSetting.u16BindMode = E_MI_SYS_BIND_TYPE_FRAME_BASE;
        eSrcSelect = E_MI_SCL_SRC_FROM_RDMA0;
    }
    else if (pstSrcBuf->eBufType == E_MI_SYS_BUFDATA_FBC)
    {
        stSrcBuf.u32Stride[0] = pstSrcBuf->stFbcData.u32Stride[0];
        stSrcBuf.u32Stride[1] = pstSrcBuf->stFbcData.u32Stride[1];
        stSrcBuf.phyAddr[0] = pstSrcBuf->stFbcData.phyAddr[0];
        stSrcBuf.phyAddr[1] = pstSrcBuf->stFbcData.phyAddr[1];
        stSrcBuf.u32BuffSize = pstSrcBuf->stFbcData.u32BufSize;
        stSrcBuf.u32Width = pstSrcBuf->stFbcData.u16Width;
        stSrcBuf.u32Height = pstSrcBuf->stFbcData.u16Height;
        stSrcBuf.ePixelFormat = pstSrcBuf->stFbcData.ePixelFormat;
        eSrcCompress = pstSrcBuf->stFbcData.eCompressMode;
        if (pstSrcBuf->stFbcData.ePhylayoutType == RINGBUF_FRAME_DATA)
        {
            pstChnRes->stInputPortRes[0].stBindSetting.u16BindMode = E_MI_SYS_BIND_TYPE_HW_RING;
        }
        else if (pstSrcBuf->stFbcData.ePhylayoutType == NORMAL_FRAME_DATA)
        {
            pstChnRes->stInputPortRes[0].stBindSetting.u16BindMode = E_MI_SYS_BIND_TYPE_FRAME_BASE;
        }
        eSrcSelect = E_MI_SCL_SRC_FROM_RDMA_MAP;
    }
    else
    {
        DBG_WRN(2169, "src eBufType %d not support\n", pstSrcBuf->eBufType);
        s32Ret = MI_ERR_SCL_NOT_SUPPORT;
        goto EXIT;
    }
    if (pstDstBuf->eBufType != E_MI_SYS_BUFDATA_FRAME)
    {
        DBG_WRN(2188, "dst eBufType %d not support\n", pstDstBuf->eBufType);
        s32Ret = MI_ERR_SCL_NOT_SUPPORT;
        goto EXIT;
    }
    stDstBuf.u32Stride[0] = pstDstBuf->stFrameData.u32Stride[0];
    stDstBuf.u32Stride[1] = pstDstBuf->stFrameData.u32Stride[1];
    stDstBuf.phyAddr[0] = pstDstBuf->stFrameData.phyAddr[0];
    stDstBuf.phyAddr[1] = pstDstBuf->stFrameData.phyAddr[1];
    stDstBuf.u32BuffSize = pstDstBuf->stFrameData.u32BuffSize;
    stDstBuf.u32Width = pstDstBuf->stFrameData.u32Width;
    stDstBuf.u32Height = pstDstBuf->stFrameData.u32Height;
    stDstBuf.ePixelFormat = pstDstBuf->stFrameData.ePixelFormat;
    DBG_ENTER(2193,
              "src buffer wxh %dx%d, pixel %d, stride %u, crop(%d,%d,%d,%d), tile %d dest buffer wxh %dx%d, pixel %d, stride %u, callback %px\n",
              stSrcBuf.u32Width, stSrcBuf.u32Height, stSrcBuf.ePixelFormat, stSrcBuf.u32Stride[0], pStretchParam->stCropWinRect.u16X,
              pStretchParam->stCropWinRect.u16Y, pStretchParam->stCropWinRect.u16Width, pStretchParam->stCropWinRect.u16Height,
              pStretchParam->eTileMode, stDstBuf.u32Width, stDstBuf.u32Height, stDstBuf.ePixelFormat, stDstBuf.u32Stride[0], pfnCBFunction);
    s32Ret = MI_SCL_CHECK_StretchParam(pstChnRes, &stSrcBuf, &stDstBuf, &pStretchParam->stCropWinRect,
                                       pstChnRes->stInputPortRes[0].stBindSetting.u16BindMode, eSrcCompress, E_MI_SYS_COMPRESS_MODE_NONE);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(2208, "CHECK_StretchParam fail \n");
        s32Ret = MI_ERR_SCL_NOT_SUPPORT;
        goto EXIT;
    }
    pstStretchBuffListNode->DevId = MI_SCL_EXTERN_CHN_DEV_ID;
    pstStretchBuffListNode->ChnId = MI_SCL_USER_CHN_NUM + 1;
    pstStretchBuffListNode->eSrcSelect = eSrcSelect;
    pstStretchBuffListNode->phyInputBufferAddr = stSrcBuf.phyAddr[0];
    pstStretchBuffListNode->PhyOutputBufferAddr = stDstBuf.phyAddr[0];
    CamOsMemcpy(&pstStretchBuffListNode->stStretchParam, pStretchParam, sizeof(mi_scl_StretchBufParam_t));
    pstStretchBuffListNode->stOutputParam.stSCLOutputSize.u16Width = stDstBuf.u32Width;
    pstStretchBuffListNode->stOutputParam.stSCLOutputSize.u16Height = stDstBuf.u32Height;
    pstStretchBuffListNode->stOutputParam.ePixelFormat = stDstBuf.ePixelFormat;
    pstStretchBuffListNode->stOutputParam.eCompressMode = E_MI_SYS_COMPRESS_MODE_NONE;
    pstStretchBuffListNode->pfnCBFunction = pfnCBFunction;
    pstStretchBuffListNode->pUserData = pUserData;
    CamOsTsemDown(&g_stSclModRes.stStretchBuffer_semLock);
    CAM_OS_LIST_ADD_TAIL(&pstStretchBuffListNode->stListNode, &g_stSclModRes.stretchBufferList);
    CamOsTsemUp(&g_stSclModRes.stStretchBuffer_semLock);
    pstDirectBufTask->miSysDrvHandle = g_stSclModRes.stDevRes[MI_SCL_EXTERN_CHN_DEV_ID].hMiDev;
    pstDirectBufTask->u8PassId = 0;
    pstDirectBufTask->u16ChnId = MI_SCL_USER_CHN_NUM + 1;
    pstDirectBufTask->u8InputPortCnt = 1;
    pstDirectBufTask->u8OutputPortCnt = 1;
    pstDirectBufTask->stInputPortBufConf[0].bDirectBuf = TRUE;
    pstDirectBufTask->stOutputPortBufConf[0].bDirectBuf = TRUE;
    if (pstSrcBuf->eBufType == E_MI_SYS_BUFDATA_FRAME)
    {
        pstFrameCfg = &pstDirectBufTask->stInputPortBufConf[0].stFrameMetaCfg;
        pstDirectBufTask->stInputPortBufConf[0].eBufType = E_MI_SYS_BUFDATA_FRAME;
        pstFrameCfg->phyAddr[0] = pstSrcBuf->stFrameData.phyAddr[0];
        pstFrameCfg->phyAddr[1] = pstSrcBuf->stFrameData.phyAddr[1];
        pstFrameCfg->u32BufSize = pstSrcBuf->stFrameData.u32BuffSize;
        pstFrameCfg->u16Width = pstSrcBuf->stFrameData.u32Width;
        pstFrameCfg->u16Height = pstSrcBuf->stFrameData.u32Height;
        pstFrameCfg->eFormat = pstSrcBuf->stFrameData.ePixelFormat;
        pstFrameCfg->eFrameScanMode = E_MI_SYS_FRAME_SCAN_MODE_PROGRESSIVE;
        pstFrameCfg->eCompressMode = eSrcCompress;
        pstFrameCfg->u32Stride[0] = pstSrcBuf->stFrameData.u32Stride[0];
        pstFrameCfg->u32Stride[1] = pstSrcBuf->stFrameData.u32Stride[1];
    }
    else
    {
        pstDirectBufTask->stInputPortBufConf[0].eBufType = E_MI_SYS_BUFDATA_FBC;
        CamOsMemcpy(&pstDirectBufTask->stInputPortBufConf[0].stFbcCfg, &pstSrcBuf->stFbcData, sizeof(MI_SYS_FbcData_t));
    }
    pstFrameCfg = &pstDirectBufTask->stOutputPortBufConf[0].stFrameMetaCfg;
    pstDirectBufTask->stOutputPortBufConf[0].eBufType = E_MI_SYS_BUFDATA_FRAME;
    pstFrameCfg->phyAddr[0] = pstDstBuf->stFrameData.phyAddr[0];
    pstFrameCfg->phyAddr[1] = pstDstBuf->stFrameData.phyAddr[1];
    pstFrameCfg->u32BufSize = pstDstBuf->stFrameData.u32BuffSize;
    pstFrameCfg->u16Width = pstDstBuf->stFrameData.u32Width;
    pstFrameCfg->u16Height = pstDstBuf->stFrameData.u32Height;
    pstFrameCfg->eFormat = pstDstBuf->stFrameData.ePixelFormat;
    pstFrameCfg->eFrameScanMode = E_MI_SYS_FRAME_SCAN_MODE_PROGRESSIVE;
    pstFrameCfg->eCompressMode = E_MI_SYS_COMPRESS_MODE_NONE;
    pstFrameCfg->u32Stride[0] = pstDstBuf->stFrameData.u32Stride[0];
    pstFrameCfg->u32Stride[1] = pstDstBuf->stFrameData.u32Stride[1];
    DBG_KMSG(2275, "mi_sys_DoDirectBufTask\n");
    s32Ret = g_mi_sys_internal_apis.mi_sys_DoDirectBufTask(pstDirectBufTask, 0);
    if (s32Ret != MI_SUCCESS)
    {
        CamOsTsemDown(&g_stSclModRes.stStretchBuffer_semLock);
        CAM_OS_LIST_DEL(&pstStretchBuffListNode->stListNode);
        CamOsTsemUp(&g_stSclModRes.stStretchBuffer_semLock);
    }
    DBG_EXIT_OK(2278, "\n");

EXIT:
    CamOsMemRelease(pstDirectBufTask);
    if (s32Ret != MI_SUCCESS && pstStretchBuffListNode)
    {
        CamOsMemRelease(pstStretchBuffListNode);
    }

    return s32Ret;
}

MI_S32 MI_SCL_IMPL_StretchBuf(MI_SCL_DirectBuf_t *pstSrcBuf, MI_SYS_WindowRect_t *pstSrcCrop, MI_SCL_DirectBuf_t *pstDstBuf, MI_SCL_FilterType_e eFilterType)
{
    MI_BOOL MVar1;
    MI_SCL_DirectBuf_t *pstDstBuf_00;
    MI_S32 MVar2;
    MI_SCL_DirectBuf_t *pstDstBuf_01;

    MVar1 = MI_SCL_CHECK_OutputAddrValid(pstDstBuf->ePixelFormat,pstDstBuf->phyAddr[0]);
    if (MVar1 == 0)
    {
        pstDstBuf_00 = _MI_SCL_IMPL_AllocDirectValidAddrBuf(pstDstBuf);
        if (pstDstBuf_00 == NULL)
            return MI_ERR_SCL_ILLEGAL_PARAM;
        if (*(int *)((int)pstDstBuf_00->phyAddr + 4) == 0 && (int)pstDstBuf_00->phyAddr[0] == 0)
        {
            MVar2 = MI_ERR_SCL_ILLEGAL_PARAM;
            goto LAB_6000ed82;
        }
        _MI_SCL_IMPL_BdmaCpyDirectBuf(pstDstBuf_00,pstDstBuf);
        pstDstBuf_01 = pstDstBuf_00;
    }
    else
    {
        pstDstBuf_00 = NULL;
        pstDstBuf_01 = pstDstBuf;
    }
    MVar2 = _MI_SCL_IMPL_StretchBuf(pstSrcBuf,pstSrcCrop,pstDstBuf_01,eFilterType);
    if (pstDstBuf_00 == NULL)
        return MVar2;
LAB_6000ed82:
    _MI_SCL_IMPL_BdmaCpyDirectBuf(pstDstBuf,pstDstBuf_00);
    _MI_SCL_IMPL_FreeDirectBuf(pstDstBuf_00);
    return MVar2;
}

MI_S32 MI_SCL_IMPL_StretchBufOsd(MI_SCL_DirectBuf_t *pstSrcBuf, MI_SYS_WindowRect_t *pstSrcCrop, MI_SCL_DirectBuf_t *pstDstBuf, MI_SCL_DirectOsdBuf_t *pstDstOsdBuf, MI_SCL_FilterType_e eFilterType)
{
    MI_BOOL MVar1;
    MI_SCL_DirectOsdBuf_t *pstDstOsdBuf_00;
    MI_S32 MVar3;
    MI_SCL_DirectBuf_t *pstDstBuf_00;
    MI_SCL_DirectBuf_t *pstDstBuf_01;
    MI_SCL_DirectOsdBuf_t *pMVar4;
    MI_SYS_ChnPort_t stChnPort;
    MI_PHY aphyNeedFree[8];

    CamOsMemset(&stChnPort,0,0x10);
    CamOsMemset(aphyNeedFree,0,0x40);
    pstDstBuf_00 = NULL;
    DBG_ENTER(2646, "src buffer wxh %dx%d, pixel %d, addr 0x%llx,size %d,stride %d, crop(%d,%d,%d,%d), dest buffer wxh %dx%d, pixel %d, addr 0x%llx,size %d, stride %d\n", pstSrcBuf->u32Width, pstSrcBuf->u32Height, pstSrcBuf->ePixelFormat, pstSrcBuf->phyAddr[0], pstSrcBuf->u32BuffSize, pstSrcBuf->u32Stride[0], (u32)pstSrcCrop->u16X, (u32)pstSrcCrop->u16Y, (u32)pstSrcCrop->u16Width, (u32)pstSrcCrop->u16Height, pstDstBuf->u32Width, pstDstBuf->u32Height, pstDstBuf->ePixelFormat, pstDstBuf->phyAddr[0], pstDstBuf->u32BuffSize, pstDstBuf->u32Stride[0]);
    DBG_ENTER(2653, "OsdBufCnt %d,OsdPixel %d,filter %d\n", (u32)pstDstOsdBuf->u8OsdBufCnt, pstDstOsdBuf->ePixelFormat, eFilterType);
    stChnPort.eModId = E_MI_MODULE_ID_SCL;
    stChnPort.u32DevId = 1;
    stChnPort.u32ChnId = gp_stSclModDbgParams->pstModuleDbgAttr->u32MaxChnNum;
    stChnPort.u32PortId = 0;
    if (pstDstOsdBuf->u8OsdBufCnt < 8)
    {
        MVar1 = MI_SCL_CHECK_OutputAddrValid(pstDstBuf->ePixelFormat,pstDstBuf->phyAddr[0]);
        pstDstBuf_01 = pstDstBuf;
        if (MVar1 == 0)
        {
            pstDstBuf_00 = _MI_SCL_IMPL_AllocDirectValidAddrBuf(pstDstBuf);
            if (pstDstBuf_00 == NULL)
                goto LAB_6000eeb2;
            if ((*(int *)((int)pstDstBuf_00->phyAddr + 4) != 0 || (int)pstDstBuf_00->phyAddr[0] != 0) && (MVar3 = _MI_SCL_IMPL_BdmaCpyDirectBuf(pstDstBuf_00,pstDstBuf), pstDstBuf_01 = pstDstBuf_00 , MVar3 == 0))
                goto LAB_6000eee4;
            MVar3 = MI_ERR_SCL_ILLEGAL_PARAM;
        }
        else
        {
        LAB_6000eee4:
            MVar1 = MI_SCL_CHECK_DoOsdStridePatch(pstDstOsdBuf);
            if (MVar1 == 1)
            {
                pstDstOsdBuf_00 = _MI_SCL_IMPL_AllocOsdValidStrideBuf(pstDstOsdBuf,aphyNeedFree);
                if (pstDstOsdBuf_00 != NULL)
                {
                    MVar3 = _MI_SCL_IMPL_BdmaCpyDirectOsdBuf(pstDstOsdBuf_00,pstDstOsdBuf,aphyNeedFree);
                    pMVar4 = pstDstOsdBuf_00;
                    if (MVar3 == 0)
                        goto LAB_6000ef0a;
                    MVar3 = MI_ERR_SCL_ILLEGAL_PARAM;
                    goto LAB_6000efba;
                }
                MVar3 = MI_ERR_SCL_ILLEGAL_PARAM;
            }
            else
            {
                pstDstOsdBuf_00 = pstDstOsdBuf;
                pMVar4 = NULL;
            LAB_6000ef0a:
                MVar3 = MI_SCL_DRVCFG_OsdUpdateWmFbInfo(&stChnPort,pstDstOsdBuf_00);
                if (MVar3 == 0)
                {
                    MVar3 = _MI_SCL_IMPL_StretchBuf(pstSrcBuf,pstSrcCrop,pstDstBuf_01,eFilterType);
                    if (MVar3 == 0)
                        DBG_EXIT_OK(2731, "");
                    MI_SCL_DRVCFG_OsdClearWmFbInfo(&stChnPort,pstDstOsdBuf_00);
                }
                else
                {
                    MVar3 = MI_ERR_SCL_ILLEGAL_PARAM;
                    DBG_ERR(2715, "Osd support is %d,ChnPort(%d,%d,%d,%d), Update WmFbInfo Fail\n", 1, stChnPort.eModId, stChnPort.u32DevId, stChnPort.u32ChnId, stChnPort.u32PortId);
                }
                pstDstOsdBuf_00 = pMVar4;
                if (pMVar4 != NULL)
                {
                LAB_6000efba:
                    _MI_SCL_IMPL_FreeDirectOsdBuf(pstDstOsdBuf_00,aphyNeedFree);
                }
            }
            if (pstDstBuf_00 == NULL)
                return MVar3;
        }
        _MI_SCL_IMPL_BdmaCpyDirectBuf(pstDstBuf,pstDstBuf_00);
        _MI_SCL_IMPL_FreeDirectBuf(pstDstBuf_00);
    }
    else
    {
        DBG_ERR(2663, "Osd buf cnt is over range.!\n");
    LAB_6000eeb2:
        MVar3 = MI_ERR_SCL_ILLEGAL_PARAM;
    }
    return MVar3;
}
