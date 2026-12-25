#include <linux/errno.h>
#include "cam_os_wrapper.h"
#include "cam_os_util_list.h"
#include "cam_proc_wrapper.h"
#include "mi_common_datatype.h"
#include "../../interface/include/internal/kernel/mi_common_internal.h"
#include "../../interface/include/internal/kernel/mi_print.h"
#include "../common/hal_common/mhal_common.h"
#include "mi_sys_datatype.h"
#include "mi_scl_datatype.h"
#include "../sys/hal_common/mhal_cmdq.h"
#include "../../interface/include/sys/mi_sys_internal_rel.h"
#include "../../interface/include/sys/mi_sys_internal.h"
#include "../../interface/include/scl/mi_scl_internal_datatype.h"
#include "../../interface/include/common/mi_common_modparam.h"
#include "../../interface/include/rgn/mi_rgn_datatype_internal.h"
#include "../../interface/include/rgn/mi_rgn_internal.h"
#include "hal_common/mhal_vpe.h"
#include "hal_common/ifado/hal_scl_platform.h"
#include "hal_common/ifado/hal_scl_utility.h"
#include "hal_common/ifado/hal_scl_irq.h"
#include "hal_common/ifado/hal_scl_chip.h"
#include "hal_common/ifado/hal_scl_dip.h"
#include "mi_scl_impl_datatype.h"
#include "mi_scl_impl.h"
#include "mi_scl_local.h"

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
            MI_SYS_Proc_Print(4, 0, "\001" "c" "\001" "7", NULL, "[%s %d]" fmt, IS_PRINT_MATCH_scl, "", "", "",   \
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

MI_S32 MI_SCL_IMPL_LockChn(MI_SCL_IMPL_ChnRes_t *pstChnRes);
MI_S32 MI_SCL_IMPL_UnLockChn(MI_SCL_IMPL_ChnRes_t *pstChnRes);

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
    MI_SCL_IMPL_IsrAttr_t *pstSclIsrAttr = (MI_SCL_IMPL_IsrAttr_t *)data;
    MI_SCL_DEV DevId = pstSclIsrAttr->devId;
    MI_SCL_IMPL_ModuleDbglAttr_t *pstModuleDbgAttr = gp_stSclModDbgParams->pstModuleDbgAttr;
    MI_SCL_IMPL_MultiRingInfoRes_t stMultiRingInfo;
    MHalVpeIrqStatus_e eIrqStatus;
    CamOsTimespec_t stTime;
    MI_SCL_DEV mainDevId;
    MI_U32 u32Fence;
    MI_U64 u64Time;
    MI_U32 i;

    CamOsMemset(&eIrqStatus, 0, sizeof(eIrqStatus));
    eIrqStatus = MI_SCL_DRVCFG_CheckIrq(&pstSclIsrAttr->stMhalIrqCfg);
    pstSclIsrAttr->eSclIrqStatus = eIrqStatus;
    CamOsGetMonotonicTime(&stTime);
    u64Time = MI_SCL_PASS_TIME_US(stTime);
    MI_SCL_DBG(pstModuleDbgAttr->stDevDbgAttr[DevId].u32Dbglev, MI_SCL_DEV_DBG_ISR, 63, "dev%d irqstatus %d time %llu\n",
               g_stSclModRes.stDevRes[DevId].devId, eIrqStatus, u64Time);
    if (eIrqStatus == E_MHAL_SCL_IRQ_NONE)
    {
        return;
    }
    mainDevId = g_stSclModRes.stDevRes[DevId].mainDevId;
    if (pstModuleDbgAttr->stDevDbgAttr[DevId].u32Dbglev & MI_SCL_DEV_DBG_RING)
    {
        u32Fence = g_stSclModRes.stDevRes[DevId].pstCmdQInf ? MI_SCL_DRVCFG_ReadFence(g_stSclModRes.stDevRes[DevId].pstCmdQInf) : 0xffff;
        CamOsMemset(&stMultiRingInfo, 0, sizeof(stMultiRingInfo));
        HAL_SCL_CHIP_GetMultiRingHwInfo(&stMultiRingInfo);
        if (stMultiRingInfo.bValid == TRUE)
        {
            MI_SCL_DBG(pstModuleDbgAttr->stDevDbgAttr[DevId].u32Dbglev, MI_SCL_DEV_DBG_RING, 81,
                       "[%llu] dev%d, irqstatus %d, Fence %u, entryIdx %d, chnIdx 0x%x, frmIdx 0x%x, status 0x%x, YAddr 0x%x, YStart 0x%x, "
                       "YSize 0x%x, CAddr 0x%x, CStart 0x%x, CSize 0x%x, LineCnt %d\n",
                       u64Time, g_stSclModRes.stDevRes[DevId].devId, eIrqStatus, u32Fence, stMultiRingInfo.u32EntryIdx, stMultiRingInfo.u32ChnIdx,
                       stMultiRingInfo.u32FrmIdx, stMultiRingInfo.u32Status, stMultiRingInfo.u32YAddr, stMultiRingInfo.u32YStart,
                       stMultiRingInfo.u32YSize, stMultiRingInfo.u32CAddr, stMultiRingInfo.u32CStart, stMultiRingInfo.u32CSize,
                       stMultiRingInfo.u16LineCnt);
        }
        else
        {
            MI_SCL_DBG(pstModuleDbgAttr->stDevDbgAttr[DevId].u32Dbglev, MI_SCL_DEV_DBG_RING, 93,
                       "[%llu] Dev%d, irqstatus %d, Fence %u, Lct: 0x%x, MFidx: 0x%x, MChnId: 0x%x\n", u64Time,
                       g_stSclModRes.stDevRes[DevId].devId, eIrqStatus, u32Fence, stMultiRingInfo.u16LineCnt, stMultiRingInfo.u32FrmIdx,
                       stMultiRingInfo.u32ChnIdx);
        }
    }
    if (eIrqStatus & E_MHAL_SCL_IRQ_VSYNC)
    {
        pstSclIsrAttr->u32VsyncCnt++;
        if (pstSclIsrAttr->u32VsyncCnt == 1)
        {
            g_mi_sys_internal_apis.mi_sys_RecodeTimeStamp(MI_SCL_TIME_STAMP_VSYNC, "E_MHAL_SCL_IRQ_VSYNC");
        }
    }
    for (i = 0; i < MI_SCL_OUTPUT_PORT_MAX_NUM; i++)
    {
        if (eIrqStatus & (E_MHAL_SCL_IRQ_MATCHLINE_0 << i))
        {
            pstSclIsrAttr->u32LowLatencyIsrCnt[i]++;
            g_mi_sys_internal_apis.mi_sys_GetCurPts(&pstSclIsrAttr->u64FrameDoneTime);
            g_mi_sys_internal_apis.mi_sys_NotifyWakeupISREvent(g_stSclModRes.stDevRes[mainDevId].hMiDev, 0, -1, TRUE);
        }
    }
    if ((eIrqStatus & (E_MHAL_SCL_IRQ_VSYNC | E_MHAL_SCL_IRQ_FRAMEDONE)) == (E_MHAL_SCL_IRQ_VSYNC | E_MHAL_SCL_IRQ_FRAMEDONE))
    {
        pstSclIsrAttr->u32DoubleVsyncCnt++;
        if (pstModuleDbgAttr->stDevDbgAttr[DevId].bDoubleVsyncDrop == TRUE)
        {
            eIrqStatus = E_MHAL_SCL_IRQ_FRAMEDROP;
        }
    }
    if (eIrqStatus & E_MHAL_SCL_IRQ_FRAMEDROP)
    {
        if (g_stSclModRes.stDevRes[DevId].pstCmdQInf)
        {
            for (i = 0; i < MI_SCL_DROP_FENCE_MAX_NUM; i++)
            {
                if (!g_stSclModRes.stDevRes[DevId].stSclDropFence[i].bStatus)
                {
                    g_stSclModRes.stDevRes[DevId].stSclDropFence[i].u16DropFence =
                        MI_SCL_DRVCFG_ReadFence(g_stSclModRes.stDevRes[DevId].pstCmdQInf);
                    g_stSclModRes.stDevRes[DevId].stSclDropFence[i].bStatus = TRUE;
                    break;
                }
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
        pstSclIsrAttr->u32FrameDoneCnt++;
        CamOsGetMonotonicTime(&stTime);
        pstSclIsrAttr->u64FrameDoneTime = MI_SCL_PASS_TIME_US(stTime);
        MI_SCL_DBG(pstModuleDbgAttr->stDevDbgAttr[DevId].u32Dbglev, MI_SCL_DEV_DBG_ISR, 155, "dev%d scl donecnt %d status %d time %llu\n",
                   g_stSclModRes.stDevRes[DevId].devId, pstSclIsrAttr->u32FrameDoneCnt, eIrqStatus, pstSclIsrAttr->u64FrameDoneTime);
        g_mi_sys_internal_apis.mi_sys_GetCurPts(&pstSclIsrAttr->u64FrameDoneTime);
        g_mi_sys_internal_apis.mi_sys_NotifyWakeupISREvent(g_stSclModRes.stDevRes[mainDevId].hMiDev, 0, -1, FALSE);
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
        DBG_ERR(217, "Dev%d chn%d not create\n", pstChnCurInputPort->u8DevId, pstChnCurInputPort->u16ChnId);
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
        if (pstOutputRes->eHWSclId == E_MI_SCL_HWSCL2)
        {
            pstPortBindCaps->u16ExtSupportedBindMode = E_MI_SYS_BIND_TYPE_FRAME_BASE;
        }
        else
        {
            pstPortBindCaps->u16ExtSupportedBindMode =
                E_MI_SYS_BIND_TYPE_FRAME_BASE | E_MI_SYS_BIND_TYPE_REALTIME | E_MI_SYS_BIND_TYPE_HW_AUTOSYNC;
        }
        if (HAL_SCL_PLATFORM_SupportOutputRing(pstOutputRes->eMhalDmaPortId) == TRUE)
        {
            pstPortBindCaps->u16ExtSupportedBindMode |= E_MI_SYS_BIND_TYPE_HW_RING;
        }

        return MI_SUCCESS;
    }
    DBG_ERR(257, "Dev%d chn%d not create\n", pstChnCurOutputPort->u8DevId, pstChnCurOutputPort->u16ChnId);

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
    DBG_INFO(315, "RamTypeCfg %d, alloc size %d \n", pstRamBufCfg->eRamTypeCfg, pstRamBufCfg->u32RamSize);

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
                DBG_ERR(375, "support %d, OsdNum %d BdmaCpy fail!\n", MI_SCL_PLATFORM_SUPPORT_STRETCH, i);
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
    if (stSrcFrame.ePixelFormat == E_MI_SYS_PIXEL_FRAME_GRAY8)
    {
        s32Ret = g_mi_sys_internal_apis.mi_sys_MemcpyPa(pstDstBuf->phyAddr[0], pstSrcBuf->phyAddr[0], stSrcFrame.u32Stride[0] * pstSrcBuf->u32Height);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(427, "support %d, MemcpyPa fail!\n", MI_SCL_PLATFORM_SUPPORT_STRETCH);
        }
    }
    else
    {
        s32Ret = MI_SCL_DRVCFG_BufBlitPa(&stDstFrame, &stDstRect, &stSrcFrame, &stSrcRect);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(436, "support %d, BdmaCpy fail!\n", MI_SCL_PLATFORM_SUPPORT_STRETCH);
        }
    }

    return s32Ret;
}

static MI_S32 _MI_SCL_IMPL_MiSysAlloc(MI_U8 *pu8Name, MI_U32 u32Size, MI_PHY *phyAddr)
{
    return g_mi_sys_internal_apis.mi_sys_MMA_Alloc("mma_heap_name0", "scl-mhal", u32Size, phyAddr);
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
    MI_U32 u32HwLimitStride = 0;
    MI_U32 u32PixelBit = 0;
    MI_U32 u32AllocSize;
    MI_U8 u8OsdBufId;

    pstDirectOsdBuf = CamOsMemAlloc(sizeof(MI_SCL_DirectOsdBuf_t));
    if (!pstDirectOsdBuf)
    {
        DBG_ERR(516, "Alloc error!\n");
        return NULL;
    }
    CamOsMemset(pstDirectOsdBuf, 0, sizeof(MI_SCL_DirectOsdBuf_t));
    CamOsMemcpy(pstDirectOsdBuf, pstSrcOsdBuf, sizeof(MI_SCL_DirectOsdBuf_t));
    HAL_SCL_PLATFORM_GetOsdHwLimitStride(&u32HwLimitStride);
    for (u8OsdBufId = 0; u8OsdBufId < pstSrcOsdBuf->u8OsdBufCnt; u8OsdBufId++)
    {
        if (pstDirectOsdBuf->astOsdBuf[u8OsdBufId].u32Stride > u32HwLimitStride)
        {
            MI_SCL_TRANS_PixelToBit(pstDirectOsdBuf->ePixelFormat, pstDirectOsdBuf->astOsdBuf[u8OsdBufId].u32Width, &u32PixelBit);
            pstDirectOsdBuf->astOsdBuf[u8OsdBufId].u32Stride =
                ALIGN_UP_DIV(u32PixelBit, MI_SCL_DIRECT_STRIDE_ALIGN * 8) / 8;
            u32AllocSize = pstDirectOsdBuf->astOsdBuf[u8OsdBufId].u32Height * pstDirectOsdBuf->astOsdBuf[u8OsdBufId].u32Stride;
            if (!u32AllocSize)
            {
                DBG_ERR(539, "Alloc size is 0! Stride%d, Height%d\n", pstDirectOsdBuf->astOsdBuf[u8OsdBufId].u32Stride,
                        pstDirectOsdBuf->astOsdBuf[u8OsdBufId].u32Height);
                goto ERROR;
            }
            _MI_SCL_IMPL_MiSysAlloc("scl-stretch", u32AllocSize, &pstDirectOsdBuf->astOsdBuf[u8OsdBufId].phyAddr);
            if (!pstDirectOsdBuf->astOsdBuf[u8OsdBufId].phyAddr)
            {
                DBG_ERR(548, "Alloc Fail! Size 0x%x\n", u32AllocSize);
                goto ERROR;
            }
            aphyNeedFree[u8OsdBufId] = pstDirectOsdBuf->astOsdBuf[u8OsdBufId].phyAddr;
            DBG_INFO(553, "u8OsdBufID %d,Alloc Size 0x%x phyAddr 0x%llx\n", u8OsdBufId, u32AllocSize,
                     pstDirectOsdBuf->astOsdBuf[u8OsdBufId].phyAddr);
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

    if (pstDstBuf->u32Width % 2 || pstDstBuf->u32Height % 2)
    {
        DBG_ERR(575, "W(%d)/H(%d) not 2 align\n", pstDstBuf->u32Width, pstDstBuf->u32Height);
        return NULL;
    }
    pstDirectBuf = CamOsMemAlloc(sizeof(MI_SCL_DirectBuf_t));
    if (!pstDirectBuf)
    {
        DBG_ERR(582, "Replaceed buf error!\n");
        return NULL;
    }
    CamOsMemset(pstDirectBuf, 0, sizeof(MI_SCL_DirectBuf_t));
    CamOsMemcpy(pstDirectBuf, pstDstBuf, sizeof(MI_SCL_DirectBuf_t));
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
    else if (pstDstBuf->ePixelFormat == E_MI_SYS_PIXEL_FRAME_GRAY8)
    {
        pstDirectBuf->u32Stride[0] = ALIGN_UP_DIV(pstDirectBuf->u32Width, MI_SCL_DIRECT_STRIDE_ALIGN);
        pstDirectBuf->u32Stride[1] = 0;
        u32AllocSize = pstDirectBuf->u32Height * pstDirectBuf->u32Stride[0];
    }
    else
    {
        DBG_ERR(608, "Fmt: %d not support\n", pstDstBuf->ePixelFormat);
        goto ERROR;
    }
    _MI_SCL_IMPL_MiSysAlloc("scl-stretch", u32AllocSize, pstDirectBuf->phyAddr);
    if (!pstDirectBuf->phyAddr[0])
    {
        DBG_ERR(615, "Alloc Fail! Size: 0x%x\n", u32AllocSize);
        goto ERROR;
    }
    pstDirectBuf->phyAddr[1] = pstDirectBuf->phyAddr[0] + pstDirectBuf->u32Height * pstDirectBuf->u32Stride[0];
    DBG_INFO(622, "Alloc Size: 0x%x,stride %d, phyAddr 0x%llx 0x%llx\n", u32AllocSize, pstDirectBuf->u32Stride[0], pstDirectBuf->phyAddr[0],
             pstDirectBuf->phyAddr[1]);

    return pstDirectBuf;

ERROR:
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
        DBG_WRN(669, "Dev%d Chn%d DestroyExternChn fail\n", MI_SCL_EXTERN_CHN_DEV_ID, ChnId);
    }

    return s32Ret;
}

static MI_S32 _MI_SCL_IMPL_SetDevInitParam(MI_SCL_IMPL_DevRes_t *pstDevRes)
{
    MI_SCL_IMPL_ModuleDbglAttr_t *pstModuleDbgAttr = gp_stSclModDbgParams->pstModuleDbgAttr;
    MI_U32 ChnId;

    pstDevRes->u8InitAtomValue = pstModuleDbgAttr->stDevDbgAttr[pstDevRes->devId].au8ChnMaxEnqTasks[0];
    pstDevRes->bNeedIndividual = TRUE;
    pstDevRes->u32SquenceNumber = -1;
    pstDevRes->u32RingSclId = -1;
    for (ChnId = 0; ChnId < MI_SCL_CHN_MAX_NUM; ChnId++)
    {
        pstDevRes->pstChnnRwMutex[ChnId] = CamOsMemAlloc(sizeof(CamOsRwsem_t));
        if (!pstDevRes->pstChnnRwMutex[ChnId])
        {
            DBG_ERR(692, "dev %d chnid %d, Alloc fail\n", pstDevRes->devId, ChnId);
            return MI_ERR_SCL_NOMEM;
        }
        CamOsRwsemInit(pstDevRes->pstChnnRwMutex[ChnId]);
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_SCL_IMPL_SetChnInitParam(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = &g_stSclModRes.stDevRes[DevId];
    MI_SCL_IMPL_ChnRes_t *pstChnRes = pstDevRes->pstChnRes[ChnId];
    MI_SCL_IMPL_DevDbgAttr_t *pstDevDbgAttr = &gp_stSclModDbgParams->pstModuleDbgAttr->stDevDbgAttr[DevId];
    MI_SCL_IMPL_HWSclDbgAttr_t *pstHWSclDbgAttr;
    MI_SCL_IMPL_OutputRes_t *pstOutputRes;
    MI_SCL_PORT PortId;
    MI_U8 u8SclId = 0;
    MI_BOOL bHaveScl;
    MI_U32 i;

    if (DevId == 3)
    {
        pstChnRes->eSrcSelect = E_MI_SCL_SRC_FROM_RDMA1;
    }
    else
    {
        for (i = 0; i < E_MI_SCL_SRC_FROM_MAX; i++)
        {
            if (pstDevRes->u32SclSrcMask & (1 << i))
            {
                pstChnRes->eSrcSelect = i;
                break;
            }
        }
    }
    if (MI_SCL_CHECK_IsExternChn(DevId, ChnId) == TRUE)
    {
        pstChnRes->u32NeedUseHWOutPortMask = E_MI_SCL_HWSCL2;
    }
    else
    {
        pstChnRes->u32NeedUseHWOutPortMask = pstDevRes->stSclDevAttr.u32NeedUseHWOutPortMask;
    }
    MI_SCL_DRVCFG_ChnAttachScl(pstChnRes, pstChnRes->eSrcSelect);
    pstChnRes->astHalPipeRes[E_MHAL_SCL_PORT_MAX - 1].stAttr.eFormat = E_MHAL_PIXEL_FRAME_FORMAT_MAX;
    CamOsAtomicSet(&pstChnRes->stAtomTask, 0);
    pstChnRes->stInputPortRes[0].stBindSetting.u16BindMode = E_MI_SYS_BIND_TYPE_FRAME_BASE;
    if (pstDevDbgAttr->u8ChnDbgLv[ChnId][0] == ChnId)
    {
        pstChnRes->stChnDbgInfo.u32Dbglev = pstDevDbgAttr->u8ChnDbgLv[ChnId][1];
    }
    for (PortId = 0; PortId < MI_SCL_OUTPUT_PORT_MAX_NUM; PortId++)
    {
        pstOutputRes = &pstChnRes->stOutputPortRes[PortId];
        bHaveScl = FALSE;
        for (; u8SclId < MI_SCL_HWSCL_MAX_NUM; u8SclId++)
        {
            if (pstChnRes->u32NeedUseHWOutPortMask & (1 << u8SclId))
            {
                bHaveScl = TRUE;
                break;
            }
        }
        if (bHaveScl == TRUE)
        {
            pstOutputRes->eHWSclId = 1 << u8SclId;
            MI_SCL_TRANS_MISclIdToMhalDmaPort(pstChnRes->eSrcSelect, pstOutputRes->eHWSclId, &pstOutputRes->eMhalDmaPortId);
            pstOutputRes->u8SclId = u8SclId;
            pstChnRes->astHalPipeRes[u8SclId].stAttr.eFormat = E_MHAL_PIXEL_FRAME_FORMAT_MAX;
            pstOutputRes->stBindSetting.u16BindMode = E_MI_SYS_BIND_TYPE_FRAME_BASE;
            pstOutputRes->stBindModeInfo.eModId = E_MI_MODULE_ID_MAX;
            pstOutputRes->stOrigOutPutParam.ePixelFormat = E_MI_SYS_PIXEL_FRAME_FORMAT_MAX;
            pstHWSclDbgAttr = &gp_stSclModDbgParams->pstModuleDbgAttr->stHWSclDbgAttr[u8SclId];
            pstOutputRes->u16RingLineCnt = pstHWSclDbgAttr->u16RingLineCnt;
            pstOutputRes->eMhalFilterType = pstHWSclDbgAttr->eMhalFilterType;
            pstOutputRes->bEnableTileMode = pstHWSclDbgAttr->bEnableTileMode;
            pstOutputRes->stPortDebugInfo.bCrcCheck = pstHWSclDbgAttr->bCrcCheck;
            CamOsMemcpy(&pstOutputRes->stPortDebugInfo.stByteWriteDbgInfo, &pstHWSclDbgAttr->stByteWriteInstall, sizeof(MI_SCL_IMPL_ByteWriteInfo_t));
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
    MI_SYS_DirectBufTask_t *pstDirectBufTask;
    MI_SYS_BufFrameMetaConfig_t *pstFrameCfg;
    MI_SCL_IMPL_OutputRes_t *pstOutputRes;
    MI_SCL_OutPortParam_t stOutputParam;
    MI_SCL_IMPL_ChnRes_t *pstChnRes;
    MI_SYS_WindowRect_t stCropRect;
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 u32AllocSize;
    MI_PHY phyGray8 = 0;

    CamOsMemset(&stOutputParam, 0, sizeof(stOutputParam));
    CamOsMemset(&stCropRect, 0, sizeof(stCropRect));
    DBG_ENTER(817,
              "src buf wxh %dx%d,pixel %d,addr[0x%llx,0x%llx],size %d,stride[%d,%d],crop(%d,%d,%d,%d), dst buf wxh %dx%d,pixel "
              "%d,addr[0x%llx,0x%llx],size %d,stride[%d,%d],filter %d\n",
              pstSrcBuf->u32Width, pstSrcBuf->u32Height, pstSrcBuf->ePixelFormat, pstSrcBuf->phyAddr[0], pstSrcBuf->phyAddr[1],
              pstSrcBuf->u32BuffSize, pstSrcBuf->u32Stride[0], pstSrcBuf->u32Stride[1], pstSrcCrop->u16X, pstSrcCrop->u16Y, pstSrcCrop->u16Width,
              pstSrcCrop->u16Height, pstDstBuf->u32Width, pstDstBuf->u32Height, pstDstBuf->ePixelFormat, pstDstBuf->phyAddr[0],
              pstDstBuf->phyAddr[1], pstDstBuf->u32BuffSize, pstDstBuf->u32Stride[0], pstDstBuf->u32Stride[1], eFilterType);
    pstDirectBufTask = CamOsMemAlloc(sizeof(MI_SYS_DirectBufTask_t));
    if (!pstDirectBufTask)
    {
        DBG_ERR(830, "malloc failed!\n");
        return MI_ERR_SCL_NOMEM;
    }
    CamOsMemset(pstDirectBufTask, 0, sizeof(MI_SYS_DirectBufTask_t));
    pstChnRes = g_stSclModRes.stDevRes[MI_SCL_EXTERN_CHN_DEV_ID].pstChnRes[MI_SCL_USER_CHN_NUM];
    if (!pstChnRes)
    {
        s32Ret = _MI_SCL_IMPL_CreatExternChn(MI_SCL_USER_CHN_NUM);
        if (s32Ret != MI_SUCCESS)
        {
            goto EXIT;
        }
        pstChnRes = g_stSclModRes.stDevRes[MI_SCL_EXTERN_CHN_DEV_ID].pstChnRes[MI_SCL_USER_CHN_NUM];
    }
    if (MI_SCL_CHECK_StretchParam(pstChnRes, pstSrcBuf, pstDstBuf, pstSrcCrop, E_MI_SYS_BIND_TYPE_FRAME_BASE, E_MI_SYS_COMPRESS_MODE_NONE,
                                  E_MI_SYS_COMPRESS_MODE_NONE)
        != MI_SUCCESS)
    {
        s32Ret = MI_ERR_SCL_NOT_SUPPORT;
        goto EXIT;
    }
    pstOutputRes = &g_stSclModRes.stDevRes[MI_SCL_EXTERN_CHN_DEV_ID].pstChnRes[MI_SCL_USER_CHN_NUM]->stOutputPortRes[0];
    if (pstSrcCrop->u16Width && pstSrcCrop->u16Height)
    {
        CamOsMemcpy(&stCropRect, pstSrcCrop, sizeof(MI_SYS_WindowRect_t));
    }
    else
    {
        stCropRect.u16X = 0;
        stCropRect.u16Y = 0;
        stCropRect.u16Width = pstSrcBuf->u32Width;
        stCropRect.u16Height = pstSrcBuf->u32Height;
    }
    if (MI_SCL_IMPL_SetInputPortCrop(MI_SCL_EXTERN_CHN_DEV_ID, MI_SCL_USER_CHN_NUM, &stCropRect) != MI_SUCCESS)
    {
        s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
        goto EXIT;
    }
    stOutputParam.ePixelFormat = pstDstBuf->ePixelFormat;
    stOutputParam.stSCLOutputSize.u16Width = pstDstBuf->u32Width;
    stOutputParam.stSCLOutputSize.u16Height = pstDstBuf->u32Height;
    if (MI_SCL_IMPL_SetOutputPortParam(MI_SCL_EXTERN_CHN_DEV_ID, MI_SCL_USER_CHN_NUM, 0, &stOutputParam) != MI_SUCCESS)
    {
        s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
        goto EXIT;
    }
    if (MI_SCL_TRANS_MIFiltertypeToMhal(eFilterType, &pstOutputRes->eMhalFilterType) != MI_SUCCESS)
    {
        s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
        goto EXIT;
    }
    pstDirectBufTask->miSysDrvHandle = g_stSclModRes.stDevRes[MI_SCL_EXTERN_CHN_DEV_ID].hMiDev;
    pstDirectBufTask->u8PassId = 0;
    pstDirectBufTask->u16ChnId = MI_SCL_USER_CHN_NUM;
    pstDirectBufTask->u8InputPortCnt = 1;
    pstDirectBufTask->u8OutputPortCnt = 1;
    pstFrameCfg = &pstDirectBufTask->stInputPortBufConf[0].stFrameMetaCfg;
    pstDirectBufTask->stInputPortBufConf[0].bDirectBuf = TRUE;
    pstDirectBufTask->stInputPortBufConf[0].eBufType = E_MI_SYS_BUFDATA_FRAME;
    pstFrameCfg->u32BufSize = pstSrcBuf->u32BuffSize;
    pstFrameCfg->u16Width = pstSrcBuf->u32Width;
    pstFrameCfg->u16Height = pstSrcBuf->u32Height;
    pstFrameCfg->eFormat = pstSrcBuf->ePixelFormat;
    pstFrameCfg->eFrameScanMode = E_MI_SYS_FRAME_SCAN_MODE_PROGRESSIVE;
    pstFrameCfg->eCompressMode = E_MI_SYS_COMPRESS_MODE_NONE;
    pstFrameCfg = &pstDirectBufTask->stOutputPortBufConf[0].stFrameMetaCfg;
    pstDirectBufTask->stOutputPortBufConf[0].bDirectBuf = TRUE;
    pstDirectBufTask->stOutputPortBufConf[0].eBufType = E_MI_SYS_BUFDATA_FRAME;
    pstFrameCfg->u32BufSize = pstDstBuf->u32BuffSize;
    pstFrameCfg->u16Width = pstDstBuf->u32Width;
    pstFrameCfg->u16Height = pstDstBuf->u32Height;
    pstFrameCfg->eFormat = pstDstBuf->ePixelFormat;
    pstFrameCfg->eFrameScanMode = E_MI_SYS_FRAME_SCAN_MODE_PROGRESSIVE;
    pstFrameCfg->eCompressMode = E_MI_SYS_COMPRESS_MODE_NONE;
    pstFrameCfg = &pstDirectBufTask->stInputPortBufConf[0].stFrameMetaCfg;
    if (pstSrcBuf->ePixelFormat == E_MI_SYS_PIXEL_FRAME_GRAY8)
    {
        pstFrameCfg->phyAddr[0] = pstSrcBuf->phyAddr[0];
        pstFrameCfg->phyAddr[1] = pstSrcBuf->phyAddr[0];
        pstFrameCfg->u32Stride[0] = pstSrcBuf->u32Stride[0];
        pstFrameCfg->u32Stride[1] = pstSrcBuf->u32Stride[0];
    }
    else
    {
        pstFrameCfg->phyAddr[0] = pstSrcBuf->phyAddr[0];
        pstFrameCfg->phyAddr[1] = pstSrcBuf->phyAddr[1];
        pstFrameCfg->u32Stride[0] = pstSrcBuf->u32Stride[0];
        pstFrameCfg->u32Stride[1] = pstSrcBuf->u32Stride[1];
    }
    pstFrameCfg = &pstDirectBufTask->stOutputPortBufConf[0].stFrameMetaCfg;
    if (pstDstBuf->ePixelFormat == E_MI_SYS_PIXEL_FRAME_GRAY8)
    {
        pstFrameCfg->u32Stride[0] = pstDstBuf->u32Stride[0];
        pstFrameCfg->u32Stride[1] = pstDstBuf->u32Stride[0];
        u32AllocSize = pstDstBuf->u32Stride[0] * pstDstBuf->u32Height / 2;
        _MI_SCL_IMPL_MiSysAlloc("scl-stretch-gray8", u32AllocSize, &phyGray8);
        if (!phyGray8)
        {
            DBG_ERR(947, "Alloc Fail! Size: 0x%x\n", u32AllocSize);
            s32Ret = MI_ERR_SCL_NOMEM;
            goto EXIT;
        }
        pstFrameCfg->phyAddr[0] = pstDstBuf->phyAddr[0];
        pstFrameCfg->phyAddr[1] = phyGray8;
    }
    else
    {
        pstFrameCfg->phyAddr[0] = pstDstBuf->phyAddr[0];
        pstFrameCfg->phyAddr[1] = pstDstBuf->phyAddr[1];
        pstFrameCfg->u32Stride[0] = pstDstBuf->u32Stride[0];
        pstFrameCfg->u32Stride[1] = pstDstBuf->u32Stride[1];
    }
    DBG_KMSG(962, "mi_sys_DoDirectBufTask\n");
    s32Ret = g_mi_sys_internal_apis.mi_sys_DoDirectBufTask(pstDirectBufTask, -1);
    pstDstBuf->u32Stride[0] = pstOutputRes->stOutputBufferInfo.stPlaneBuffInfo[0].u32Stride[0];
    pstDstBuf->u32Stride[1] = pstOutputRes->stOutputBufferInfo.stPlaneBuffInfo[0].u32Stride[1];
    DBG_EXIT_OK(968, "dest buffer stride %d, %d\n", pstDstBuf->u32Stride[0], pstDstBuf->u32Stride[1]);

EXIT:
    CamOsMemRelease(pstDirectBufTask);
    if (phyGray8)
    {
        _MI_SCL_IMPL_MiSysFree(phyGray8);
    }

    return s32Ret;
}

MI_S32 MI_SCL_IMPL_RegisterDbgCb(MI_SCL_IMPL_DebugfsOps_t *pDebugCb)
{
    gp_stSclModDbgParams->pstSclDebugfsOps = CamOsMemAlloc(sizeof(MI_SCL_IMPL_DebugfsOps_t));
    if (!gp_stSclModDbgParams->pstSclDebugfsOps)
    {
        DBG_ERR(991, "pstSclDebugfsOps alloc fail \n");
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
    gp_stSclModDbgParams = CamOsMemAlloc(sizeof(MI_SCL_IMPL_ModDbgParams_t));
    if (!gp_stSclModDbgParams)
    {
        DBG_ERR(1019, "gp_stModDbgParams alloc fail \n");
        return;
    }
    CamOsMemset(gp_stSclModDbgParams, 0, sizeof(MI_SCL_IMPL_ModDbgParams_t));
    gp_stSclModDbgParams->pstSclModRes = &g_stSclModRes;
    gp_stSclModDbgParams->pstSclProcfsOps = CamOsMemAlloc(sizeof(MI_SCL_IMPL_ProcfsOps_t));
    if (!gp_stSclModDbgParams->pstSclProcfsOps)
    {
        DBG_ERR(1028, "pstSclProcfsOps alloc fail \n");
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
    gp_stSclModDbgParams->pstSclProcfsOps->OnMHalVpeSclReset = MI_SCL_DRVCFG_Reset;
    gp_stSclModDbgParams->pstSclProcfsOps->OnMI_SCL_RegisterDbgCb = MI_SCL_IMPL_RegisterDbgCb;
    gp_stSclModDbgParams->pstSclProcfsOps->OnMI_SCL_UnRegisterDbgCb = MI_SCL_IMPL_UnRegisterDbgCb;
    gp_stSclModDbgParams->pstSclProcfsOps->OnMI_SCL_DRVCFG_TsemUp = MI_SCL_DRVCFG_TsemUp;
    gp_stSclModDbgParams->pstSclProcfsOps->OnMI_SCL_DRVCFG_TsemDown = MI_SCL_DRVCFG_TsemDown;
    gp_stSclModDbgParams->pstSclProcfsOps->OnMI_SCL_DRVCFG_GetClkCfg = MI_SCL_DRVCFG_GetClkCfg;
    gp_stSclModDbgParams->pstSclProcfsOps->OnMI_SCL_DRVCFG_SetClkGear = MI_SCL_DRVCFG_SetClkGear;
    gp_stSclModDbgParams->pstSclProcfsOps->OnHAL_SCL_CHIP_GetProcessCnt = HAL_SCL_CHIP_GetProcessCnt;
    gp_stSclModDbgParams->pstSclProcfsOps->OnMI_SCL_CHECK_DevChnCreate = MI_SCL_CHECK_DevChnCreate;
    gp_stSclModDbgParams->pstSclProcfsOps->OnSCL_HAL_GetMultiRingHwInfo = HAL_SCL_CHIP_GetMultiRingHwInfo;
    gp_stSclModDbgParams->pstSclProcfsOps->OnSCL_DRVCFG_ReadFence = MI_SCL_DRVCFG_ReadFence;
    gp_stSclModDbgParams->pstSclProcfsOps->OnMI_SCL_DRVCFG_ReadHvspFilterTblByPath = MI_SCL_DRVCFG_ReadHvspFilterTblByPath;
    g_mi_sys_internal_apis.mi_sys_Debug_InitMod(E_MI_MODULE_ID_SCL, gp_stSclModDbgParams);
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
    g_mi_sys_internal_apis.mi_sys_Debug_InitMod(E_MI_MODULE_ID_SCL, gp_stSclModDbgParams);
}

void MI_SCL_IMPL_Insmod(void)
{
    CamOsMemset(&g_stSclModRes, 0, sizeof(g_stSclModRes));
    MI_SCL_DRVCFG_TsemInit();
    _MI_SCL_IMPL_AllocModDbgPrams();
    MI_SCL_MODPARAM_AllocModuleDbg();
    MI_SCL_MODPARAM_UpdateModuleDbg();
    MI_SCL_DRVCFG_PlatformInit();
}

void MI_SCL_IMPL_Rmmod(void)
{
    MI_SCL_DRVCFG_RemoveHvspFilterTbl();
    MI_SCL_IMPL_UnRegisterDbgCb();
    MI_SCL_MODPARAM_ReleaseModuleDbg();
    _MI_SCL_IMPL_ReleaseModDbgPrams();
    MI_SCL_DRVCFG_TsemDeInit();
    MI_SCL_DRVCFG_PlatformDeInit();
}

static void _MI_SCL_IMPL_InitJpeEmiLockAttr(void)
{
    MI_U32 i;

    for (i = 0; i < MI_SCL_HWSCL_MAX_NUM; i++)
    {
        g_stSclModRes.stJpeEmiLockAttr[i].u32BindRefCnt = 0;
        g_stSclModRes.stJpeEmiLockAttr[i].eLockPixel = E_MI_SYS_PIXEL_FRAME_FORMAT_MAX;
    }
}

static void _MI_SCL_IMPL_LoadModParamFilterTbl(void)
{
    MI_SCL_IMPL_HWSclDbgAttr_t *pstHWSclDbgAttr;
    MI_U32 i;
    MI_U32 j;

    for (i = 0; i < MI_SCL_HWSCL_MAX_NUM; i++)
    {
        pstHWSclDbgAttr = &gp_stSclModDbgParams->pstModuleDbgAttr->stHWSclDbgAttr[i];
        if (!(g_stSclModRes.au32FilterTblState[i] & 0x2) && pstHWSclDbgAttr->apHvspFilePath[0] && pstHWSclDbgAttr->apHvspFilePath[1])
        {
            DBG_WRN(1137, "hvsp %d, load filter table. bUp %d\n", i, pstHWSclDbgAttr->bHvspUp);
            MI_SCL_DRVCFG_ReadHvspFilterTblByPath(i, pstHWSclDbgAttr->bHvspUp, pstHWSclDbgAttr->apHvspFilePath[0], pstHWSclDbgAttr->apHvspFilePath[1]);
        }
        for (j = 0; j < 2; j++)
        {
            if (pstHWSclDbgAttr->apHvspFilePath[j])
            {
                CamOsMemRelease(pstHWSclDbgAttr->apHvspFilePath[j]);
                pstHWSclDbgAttr->apHvspFilePath[j] = NULL;
            }
        }
    }
}

MI_S32 MI_SCL_IMPL_Init(void)
{
    MI_U32 i;

    DBG_ENTER(1160, "");
    if (g_stSclModRes.u32InitCnt)
    {
        g_stSclModRes.u32InitCnt++;
        DBG_WRN(1163, "Already Init\n");
        return MI_SUCCESS;
    }
    g_stSclModRes.u32InitCnt++;
    CAM_OS_INIT_LIST_HEAD(&g_stSclModRes.stretchBufferList);
    g_stSclModRes.u32ChipRevision = CamOsChipRevision();
    g_stSclModRes.eCurrChipIdx = mi_sys_GetPlatFormIdx();
    for (i = 0; i < MI_SCL_ISR_SRC_MAX_NUM; i++)
    {
        g_stSclModRes.stSclIsrAttr[i].devId = MI_SCL_DEV_MAX_NUM;
    }
    g_stSclModRes.u32IFCSclId = MI_SCL_INVALID_SCL_ID;
    CamOsMemCacheCreate(&g_stSclModRes.stInternalCachep, "mi_scl_internal_cachep", sizeof(MHalVpeSclOutputBufferConfig_t), TRUE);
    CamOsTsemInit(&g_stSclModRes.stStretchBuffer_semLock, 1);
    CamOsTsemInit(&g_stSclModRes.u32DevCreateCnt_semlock, 1);
    MI_SCL_MODPARAM_UpdateModuleDbg();
    _MI_SCL_IMPL_InitJpeEmiLockAttr();
    _MI_SCL_IMPL_LoadModParamFilterTbl();
    DBG_EXIT_OK(1189, "");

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

    DBG_ENTER(1200, "");
    if (!g_stSclModRes.u32InitCnt)
    {
        DBG_ERR(1204, "already DeInit\n");
        return MI_SUCCESS;
    }
    g_stSclModRes.u32InitCnt--;
    if (g_stSclModRes.u32InitCnt)
    {
        DBG_WRN(1210, "have another bin connect\n");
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
                g_mi_sys_internal_apis.mi_sys_UnBindChnPort(NULL, &stDstChnPort);
                for (PortId = 0; PortId < MI_SCL_OUTPUT_PORT_MAX_NUM; PortId++)
                {
                    if (pstDevRes->pstChnRes[ChnId]->stOutputPortRes[PortId].bEnable == TRUE)
                    {
                        stSrcChnPort.eModId = E_MI_MODULE_ID_SCL;
                        stSrcChnPort.u32DevId = DevId;
                        stSrcChnPort.u32ChnId = ChnId;
                        stSrcChnPort.u32PortId = PortId;
                        g_mi_sys_internal_apis.mi_sys_UnBindChnPort(&stSrcChnPort, NULL);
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
    CamOsMemset(&g_stSclModRes, 0, offsetof(MI_SCL_IMPL_ModuleRes_t, abForceUp));
    DBG_EXIT_OK(1268, "");

    return MI_SUCCESS;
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

static void _MI_SCL_IMPL_FreeChnnMutex(MI_SCL_IMPL_DevRes_t *pstDevRes)
{
    MI_U32 i;

    for (i = 0; i < MI_SCL_CHN_MAX_NUM; i++)
    {
        if (pstDevRes->pstChnnRwMutex[i])
        {
            CamOsRwsemDeinit(pstDevRes->pstChnnRwMutex[i]);
            CamOsMemRelease(pstDevRes->pstChnnRwMutex[i]);
            pstDevRes->pstChnnRwMutex[i] = NULL;
        }
    }
}

static void _MI_SCL_IMPL_PutDevCreateCnt(void)
{
    CamOsTsemDown(&g_stSclModRes.u32DevCreateCnt_semlock);
    if (g_stSclModRes.u32DevCreateCnt == 1)
    {
        DBG_KMSG(1581, "MI_SCL_DRVCFG_DeInit \n");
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
        DBG_ERR(1307, "MultiDevId %d not support\n", MultiDevId);
        return MI_ERR_SCL_ILLEGAL_PARAM;
    }
    pstModuleInfo = CamOsMemAlloc(sizeof(mi_sys_ModuleDevInfo_t));
    if (!pstModuleInfo)
    {
        DBG_ERR(1321, "Dev%d alloc moduleinfo fail\n", MultiDevId);
        return MI_ERR_SCL_NOMEM;
    }
    CamOsMemset(pstModuleInfo, 0, sizeof(mi_sys_ModuleDevInfo_t));
    DBG_ENTER(1327, "MultiDevId 0x%x, HWSclUse 0x%x, u32SubDevNum %u\n", MultiDevId, pstSclDevAttr->u32NeedUseHWOutPortMask, u32SubDevNum);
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
            DBG_KMSG(1347, "MI_SCL_DRVCFG_Init  \n");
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
        pstModuleInfo->astModuleDevOps.onConfigRamBuf = _MI_SCL_IMPL_ConfigRamBuf;
        if (pstModuleDbgAttr->stDevDbgAttr[MultiDevId].bUseCmdq == TRUE)
        {
            pstPassOps->force_accept_multi_inputtsk_count = MI_SCL_CHN_MAX_NUM * 4;
        }
        pstDevRes->hMiDev = g_mi_sys_internal_apis.mi_sys_RegisterDev(pstModuleInfo, pstDevRes, gp_stSclModDbgParams, MI_DEVICE_GetSelfDir_scl());
        if (!pstDevRes->hMiDev)
        {
            s32Ret = MI_ERR_SCL_NOTREADY;
            goto UNDO;
        }
        pstDevRes->devId = MultiDevId;
        s32Ret = _MI_SCL_IMPL_SetDevInitParam(pstDevRes);
        if (s32Ret != MI_SUCCESS)
        {
            g_mi_sys_internal_apis.mi_sys_UnRegisterDev(pstDevRes->hMiDev);
            _MI_SCL_IMPL_FreeChnnMutex(pstDevRes);
            CamOsMemset(pstDevRes, 0, sizeof(*pstDevRes));
            goto UNDO;
        }
        pstDevRes->multiDevId = MultiDevId;
        pstDevRes->mainDevId = MultiDevId;
        pstDevRes->bCreate = TRUE;
        pstDevRes->devId = MultiDevId;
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
    DBG_EXIT_OK(1473, "");
    s32Ret = MI_SUCCESS;

EXIT:
    CamOsMemRelease(pstModuleInfo);

    return s32Ret;

UNDO:
    _MI_SCL_IMPL_PutDevCreateCnt();
    goto EXIT;
}

MI_S32 MI_SCL_IMPL_DestroyDevice(MI_SCL_DEV DevId)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes;
    MI_SCL_DEV mainDevId;
    MI_U32 u32SubDevNum;
    MI_S32 s32Ret;
    MI_U32 i;

    DBG_ENTER(1493, "DevId %d \n", DevId);
    s32Ret = MI_SCL_CHECK_DestroyDev(DevId);
    if (s32Ret != MI_ERR_SCL_EXIST)
    {
        if (s32Ret != MI_SUCCESS)
        {
            return MI_ERR_SCL_ILLEGAL_PARAM;
        }
        u32SubDevNum = g_stSclModRes.stDevRes[DevId].u32MultiDevNum;
        if (g_stSclModRes.stDevRes[MI_SCL_EXTERN_CHN_DEV_ID].pstChnRes[MI_SCL_USER_CHN_NUM])
        {
            _MI_SCL_IMPL_DestroyExternChn(MI_SCL_USER_CHN_NUM);
        }
        if (g_stSclModRes.stDevRes[MI_SCL_EXTERN_CHN_DEV_ID].pstChnRes[MI_SCL_USER_CHN_NUM + 1])
        {
            _MI_SCL_IMPL_DestroyExternChn(MI_SCL_USER_CHN_NUM + 1);
        }
        mainDevId = g_stSclModRes.stDevRes[DevId].mainDevId;
        pstDevRes = &g_stSclModRes.stDevRes[mainDevId];
        g_stSclModRes.u32HaveUsedHWScl &= ~pstDevRes->stSclDevAttr.u32NeedUseHWOutPortMask;
        if (pstDevRes->stSclDevAttr.u32NeedUseHWOutPortMask & (1 << g_stSclModRes.u32IFCSclId))
        {
            g_stSclModRes.u32IFCSclId = MI_SCL_INVALID_SCL_ID;
        }
        for (i = 0; i < E_MI_SCL_SRC_FROM_MAX; i++)
        {
            if (pstDevRes->u32SclSrcMask & (1 << i))
            {
                MI_SCL_DRVCFG_DisableFreeIrq(pstDevRes, i);
            }
        }
        DBG_KMSG(1568, "mi_sys_unregisterdev handle %px \n", g_stSclModRes.stDevRes[DevId].hMiDev);
        g_mi_sys_internal_apis.mi_sys_UnRegisterDev(g_stSclModRes.stDevRes[DevId].hMiDev);
        _MI_SCL_IMPL_FreeChnnMutex(pstDevRes);
        for (i = 0; i < u32SubDevNum; i++)
        {
            CamOsMemset(&g_stSclModRes.stDevRes[g_stSclModRes.stDevRes[DevId].au32SubDevId[i]], 0, sizeof(MI_SCL_IMPL_DevRes_t));
        }
        _MI_SCL_IMPL_PutDevCreateCnt();
    }
    DBG_EXIT_OK(1588, "\n");

    return MI_SUCCESS;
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
    CamOsMemset(pstChnRes->pstSclOutBuffConfig, 0, sizeof(MHalVpeSclOutputBufferConfig_t));
    pstChnRes->devId = DevId;
    pstChnRes->chnId = ChnId;

EXIT:
    if (!g_stSclModRes.stDevRes[DevId].pstChnRes[ChnId] || !pstChnRes->pstSclOutBuffConfig)
    {
        DBG_ERR(1634, "dev%d chn%d, Alloc fail\n", DevId, ChnId);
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
    MI_SCL_IMPL_DevRes_t *pstDevRes = &g_stSclModRes.stDevRes[DevId];
    MI_SYS_FrameBufExtraConfig_t stBufExtraConf;
    MI_SCL_IMPL_DevDbgAttr_t *pstDevDbgAttr;
    MI_SCL_IMPL_ChnRes_t *pstMainChnRes;
    MI_SCL_IMPL_ChnRes_t *pstChnRes;
    MI_SYS_WindowSize_t stAlign;
    MI_SCL_DEV mainDevId;
    MI_S32 s32Ret;

    CamOsMemset(&stBufExtraConf, 0, sizeof(stBufExtraConf));
    DBG_ENTER(1685, "dev %d, chn%d \n", DevId, ChnId);
    if (MI_SCL_CHECK_ChnAttr(DevId, ChnId, pstChnAttr) != MI_SUCCESS)
    {
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    s32Ret = _MI_SCL_IMPL_AllocChannelMem(DevId, ChnId);
    if (s32Ret != MI_SUCCESS)
    {
        _MI_SCL_IMPL_FreeChannelMem(DevId, ChnId);
        return s32Ret;
    }
    pstChnRes = pstDevRes->pstChnRes[ChnId];
    pstDevDbgAttr = &gp_stSclModDbgParams->pstModuleDbgAttr->stDevDbgAttr[DevId];
    MI_SCL_IMPL_LockChn(pstChnRes);
    if (HAL_SCL_PLATFORM_GetBufferWinAlign(E_MI_SYS_BIND_TYPE_FRAME_BASE, E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420, E_MI_SYS_COMPRESS_MODE_NONE,
                                           &stAlign)
        != MI_SUCCESS)
    {
        s32Ret = MI_ERR_SCL_NOT_SUPPORT;
        goto EXIT;
    }
    mainDevId = pstDevRes->mainDevId;
    pstMainChnRes = g_stSclModRes.stDevRes[mainDevId].pstChnRes[ChnId];
    s32Ret = MI_SCL_DRVCFG_ChnInit(pstMainChnRes);
    if (s32Ret != MI_SUCCESS)
    {
        goto EXIT;
    }
    DBG_KMSG(1723, "dev %d chn %d \n", mainDevId, ChnId);
    CamOsMemcpy(&pstMainChnRes->stSclChnAttr, pstChnAttr, sizeof(MI_SCL_ChannelAttr_t));
    _MI_SCL_IMPL_SetChnInitParam(mainDevId, ChnId);
    if (!MI_SCL_CHECK_IsExternChn(DevId, ChnId))
    {
        pstDevRes->u32CreateChnNum++;
    }
    g_stSclModRes.stDevRes[pstDevRes->mainDevId].pstChnRes[ChnId]->bCreate = TRUE;
    stBufExtraConf.u16BufHAlignment = stAlign.u16Width;
    stBufExtraConf.u16BufVAlignment = stAlign.u16Height;
    stBufExtraConf.u16BufChromaAlignment = 1;
    g_mi_sys_internal_apis.mi_sys_SetInputPortBufExtConf(pstDevRes->hMiDev, ChnId, 0, 0, &stBufExtraConf);
    g_mi_sys_internal_apis.mi_sys_SetMaxEnqueueTasks(pstDevRes->hMiDev, 0, ChnId, pstDevDbgAttr->au8ChnMaxEnqTasks[ChnId]);
    DBG_EXIT_OK(1749, "");

EXIT:
    MI_SCL_IMPL_UnLockChn(pstChnRes);
    if (s32Ret != MI_SUCCESS)
    {
        _MI_SCL_IMPL_FreeChannelMem(DevId, ChnId);
    }

    return s32Ret;
}

MI_S32 MI_SCL_IMPL_DestroyChannel(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId, MI_BOOL bForce)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = &g_stSclModRes.stDevRes[DevId];
    MI_SCL_IMPL_ChnRes_t *pstMainChnRes;
    MI_SCL_IMPL_ChnRes_t *pstChnRes;
    MI_SYS_ChnPort_t stSrcChnPort;
    MI_U32 PortId;

    DBG_ENTER(1772, "Dev %d chnId%d", DevId, ChnId);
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
                g_mi_sys_internal_apis.mi_sys_UnBindChnPort(&stSrcChnPort, NULL);
                MI_SCL_IMPL_DisableOutputPort(DevId, ChnId, PortId);
            }
            else
            {
                DBG_WRN(1802, "Dev%d Chn%d port%d not disable \n", DevId, ChnId, PortId);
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
            DBG_ERR(1824, "Dev%d chn%d output%d still bind(%d-%d-%d-%d)\n", DevId, ChnId, PortId,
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
    MI_SCL_DRVCFG_ChnDetachScl(pstMainChnRes);
    MI_SCL_DRVCFG_ChnDeInit(pstMainChnRes);
    MI_SCL_DRVCFG_RgnPassDeinit(pstMainChnRes);
    pstChnRes->bCreate = FALSE;
    MI_SCL_IMPL_UnLockChn(pstChnRes);
    _MI_SCL_IMPL_FreeChannelMem(DevId, ChnId);
    if (!MI_SCL_CHECK_IsExternChn(DevId, ChnId))
    {
        pstDevRes->u32CreateChnNum--;
    }
    DBG_EXIT_OK(1856, "");

    return MI_SUCCESS;
}

MI_S32 MI_SCL_IMPL_SetChnParam(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId, MI_SCL_ChnParam_t *pstChnParam)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = &g_stSclModRes.stDevRes[DevId];
    MI_SCL_IMPL_ChnRes_t *pstMainChnRes;
    MI_SCL_IMPL_ChnRes_t *pstChnRes;
    MI_S32 s32Ret = MI_SUCCESS;

    DBG_ENTER(1878, "DevId %d, chn%d, rot %d \n", DevId, ChnId, pstChnParam->eRot);
    if (MI_SCL_CHECK_ChnParam(DevId, ChnId, pstChnParam) != MI_SUCCESS)
    {
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    pstChnRes = pstDevRes->pstChnRes[ChnId];
    MI_SCL_IMPL_LockChn(pstChnRes);
    if (pstChnRes->bStart == TRUE)
    {
        DBG_ERR(1892, "dev%d chn%d not stop channel\n", DevId, ChnId);
        s32Ret = MI_ERR_SCL_NOT_SUPPORT;
        goto EXIT;
    }
    pstMainChnRes = g_stSclModRes.stDevRes[pstDevRes->mainDevId].pstChnRes[ChnId];
    CamOsMemcpy(&pstMainChnRes->stSclChnParam, pstChnParam, sizeof(MI_SCL_ChnParam_t));
    DBG_EXIT_OK(1935, "");

EXIT:
    MI_SCL_IMPL_UnLockChn(pstChnRes);

    return s32Ret;
}

MI_S32 MI_SCL_IMPL_GetChnParam(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId, MI_SCL_ChnParam_t *pstChnParam)
{
    MI_SCL_IMPL_ChnRes_t *pstChnRes;

    DBG_ENTER(1948, "Dev %d, chn%d\n", DevId, ChnId);
    if (MI_SCL_CHECK_DevChnCreate(DevId, ChnId) != MI_SUCCESS)
    {
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    pstChnRes = g_stSclModRes.stDevRes[DevId].pstChnRes[ChnId];
    MI_SCL_IMPL_LockChn(pstChnRes);
    CamOsMemcpy(pstChnParam, &pstChnRes->stSclChnParam, sizeof(MI_SCL_ChnParam_t));
    MI_SCL_IMPL_UnLockChn(pstChnRes);
    DBG_EXIT_OK(1961, "get channel param rot %d \n", pstChnParam->eRot);

    return MI_SUCCESS;
}

MI_S32 MI_SCL_IMPL_SetInputPortCrop(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId, MI_SYS_WindowRect_t *pstCropInfo)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = &g_stSclModRes.stDevRes[DevId];
    MI_SCL_IMPL_ChnRes_t *pstMainChnRes;
    MI_SCL_IMPL_ChnRes_t *pstChnRes;
    MI_S32 s32Ret = MI_SUCCESS;

    DBG_ENTER(1975, "dev %d, chn %d, inputcrop(%d,%d,%d,%d) \n", DevId, ChnId, pstCropInfo->u16X, pstCropInfo->u16Y, pstCropInfo->u16Width,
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
            DBG_ERR(2003, "Dev%d chn%d src %d inbind mode %d no support\n", DevId, ChnId, pstMainChnRes->eSrcSelect,
                    pstMainChnRes->stInputPortRes[0].stBindSetting.u16BindMode);
            s32Ret = MI_ERR_SCL_NOT_SUPPORT;
            goto EXIT;
        }
        CamOsMemcpy(&pstMainChnRes->stInputPortRes[0].stOrgInputRect, pstCropInfo, sizeof(MI_SYS_WindowRect_t));
        pstMainChnRes->stInputPortRes[0].bSetInputCrop = TRUE;
        DBG_EXIT_OK(2020, "\n");
    }
    else
    {
        DBG_INFO(2013, "Dev%d, chn%d, crop(%d,%d,%d,%d) \n", DevId, ChnId, pstCropInfo->u16X, pstCropInfo->u16Y, pstCropInfo->u16Width,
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

    DBG_ENTER(2032, "dev %d, chn %d\n", DevId, ChnId);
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
    DBG_EXIT_OK(2053, "get inputcrop(%d,%d,%d,%d)\n", pstCropInfo->u16X, pstCropInfo->u16Y, pstCropInfo->u16Width, pstCropInfo->u16Height);

    return MI_SUCCESS;
}

MI_S32 MI_SCL_IMPL_StartChannel(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = &g_stSclModRes.stDevRes[DevId];
    MI_SCL_IMPL_ChnRes_t *pstChnRes;

    DBG_ENTER(2067, "dev %d, chn %d start\n", DevId, ChnId);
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
        DBG_WRN(2095, "Dev%d chn%d have start\n", DevId, ChnId);
    }
    MI_SCL_IMPL_UnLockChn(pstChnRes);
    DBG_EXIT_OK(2100, "\n");

    return MI_SUCCESS;
}

MI_S32 MI_SCL_IMPL_StopChannel(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = &g_stSclModRes.stDevRes[DevId];
    MI_SCL_IMPL_ChnRes_t *pstMainChnRes;
    MI_SCL_IMPL_ChnRes_t *pstChnRes;
    MI_U16 u16RetryCnt;

    DBG_ENTER(2116, "dev %d, chn %d stop\n", DevId, ChnId);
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
                DBG_WRN(2158, "dev%d chn%d index%u atom %d\n", DevId, ChnId, 0, CamOsAtomicRead(&pstMainChnRes->stAtomTask));
                break;
            }
            CamOsMsSleep(20);
        }
    }
    else
    {
        DBG_INFO(2168, "dev%d chn%d have stop \n", DevId, ChnId);
    }
    DBG_EXIT_OK(2171, "\n");

    return MI_SUCCESS;
}

MI_S32 MI_SCL_IMPL_SetOutputPortParam(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId, MI_SCL_PORT portId, MI_SCL_OutPortParam_t *pstOutPortParam)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = &g_stSclModRes.stDevRes[DevId];
    MI_SCL_IMPL_OutputRes_t *pstOutputRes;
    MI_SCL_IMPL_ChnRes_t *pstMainChnRes;
    MI_SCL_IMPL_ChnRes_t *pstChnRes;
    MI_S32 s32Ret = MI_SUCCESS;

    DBG_ENTER(2185, "dev %d, chn %d, port%d, croprect(%d,%d,%d,%d), dest(%dx%d), pixel %d, mirror/flip(%d,%d), CompressMode %d\n", DevId, ChnId,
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
        DBG_ERR(2208, "dev%d chn%d port%d bind scl%d err\n", DevId, ChnId, portId, pstOutputRes->u8SclId);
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
    pstOutputRes->stOrigOutPutParam.stSCLOutputSize.u16Width = ALIGN_UP_DIV(pstOutputRes->stOrigOutPutParam.stSCLOutputSize.u16Width, 2);
    pstOutputRes->stOrigOutPutParam.stSCLOutputSize.u16Height = ALIGN_UP_DIV(pstOutputRes->stOrigOutPutParam.stSCLOutputSize.u16Height, 2);
    pstOutputRes->stOutputSizeAlign.u16Width = 2;
    pstOutputRes->stOutputSizeAlign.u16Height = 2;
    DBG_EXIT_OK(2245, "\n");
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

    DBG_ENTER(2266, "dev %d, chn %d, port%d\n", DevId, ChnId, PortId);
    if (MI_SCL_CHECK_DevChnCreateOutPortSupport(DevId, ChnId, PortId) != MI_SUCCESS)
    {
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    pstChnRes = g_stSclModRes.stDevRes[DevId].pstChnRes[ChnId];
    MI_SCL_IMPL_LockChn(pstChnRes);
    CamOsMemcpy(pstOutPortParam, &pstChnRes->stOutputPortRes[PortId].stOrigOutPutParam, sizeof(MI_SCL_OutPortParam_t));
    MI_SCL_IMPL_UnLockChn(pstChnRes);
    DBG_EXIT_OK(2281, "getoutput param croprect(%d,%d,%d,%d), dest(%dx%d), pixel %d, mirror/flip(%d,%d), CompressMode %d\n",
                pstOutPortParam->stSCLOutCropRect.u16X, pstOutPortParam->stSCLOutCropRect.u16Y, pstOutPortParam->stSCLOutCropRect.u16Width,
                pstOutPortParam->stSCLOutCropRect.u16Height, pstOutPortParam->stSCLOutputSize.u16Width, pstOutPortParam->stSCLOutputSize.u16Height,
                pstOutPortParam->ePixelFormat, pstOutPortParam->bMirror, pstOutPortParam->bFlip, pstOutPortParam->eCompressMode);

    return MI_SUCCESS;
}

MI_S32 MI_SCL_IMPL_EnableOutputPort(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId, MI_SCL_PORT PortId)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = &g_stSclModRes.stDevRes[DevId];
    MI_SYS_FrameBufExtraConfig_t stBufExtraConf;
    MI_SCL_IMPL_OutputRes_t *pstOutputRes;
    MI_SCL_IMPL_ChnRes_t *pstChnRes;
    MI_SYS_WindowSize_t stAlign;
    MI_S32 s32Ret = MI_SUCCESS;

    CamOsMemset(&stBufExtraConf, 0, sizeof(stBufExtraConf));
    CamOsMemset(&stAlign, 0, sizeof(stAlign));
    DBG_ENTER(2304, "dev%d, chn%d, port%d Enable\n", DevId, ChnId, PortId);
    if (MI_SCL_CHECK_DevChnCreateOutPortSupport(DevId, ChnId, PortId) != MI_SUCCESS)
    {
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    pstChnRes = pstDevRes->pstChnRes[ChnId];
    MI_SCL_IMPL_LockChn(pstChnRes);
    if (pstChnRes->stOutputPortRes[PortId].eMhalDmaPortId >= E_MHAL_SCL_PORT_MAX)
    {
        DBG_ERR(2319, "Dev%d chn%d port%d DmaPort %d HwScl %d err\n", DevId, ChnId, PortId, pstChnRes->stOutputPortRes[PortId].eMhalDmaPortId,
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
        g_mi_sys_internal_apis.mi_sys_EnableOutputPort(pstDevRes->hMiDev, ChnId, 0, PortId);
        pstOutputRes->OutputPortId = PortId;
        pstOutputRes->bEnable = TRUE;
        pstChnRes->astHalPipeRes[pstOutputRes->eMhalDmaPortId].bPortEn = TRUE;
    }
    else
    {
        DBG_INFO(2349, "Dev%d chn%d port%d have enable \n", DevId, ChnId, PortId);
    }
    DBG_EXIT_OK(2352, "\n");

EXIT:
    MI_SCL_IMPL_UnLockChn(pstChnRes);

    return s32Ret;
}

MI_S32 MI_SCL_IMPL_DisableOutputPort(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId, MI_SCL_PORT PortId)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = &g_stSclModRes.stDevRes[DevId];
    MI_SCL_IMPL_OutputRes_t *pstOutputRes;
    MI_SCL_IMPL_ChnRes_t *pstChnRes;
    MI_SCL_DEV mainDevId;
    MI_U32 u32RamSize;

    DBG_ENTER(2368, "dev %d, chn %d, port%d Disable\n", DevId, ChnId, PortId);
    if (MI_SCL_CHECK_DevChnCreateOutPortSupport(DevId, ChnId, PortId) != MI_SUCCESS)
    {
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    pstChnRes = pstDevRes->pstChnRes[ChnId];
    if (!pstChnRes->stOutputPortRes[PortId].bEnable)
    {
        DBG_INFO(2382, "Dev %d, chnId %d, port %d, have disable \n", DevId, ChnId, PortId);
        return MI_SUCCESS;
    }
    MI_SCL_IMPL_LockChn(pstChnRes);
    mainDevId = pstDevRes->mainDevId;
    pstOutputRes = &g_stSclModRes.stDevRes[mainDevId].pstChnRes[ChnId]->stOutputPortRes[PortId];
    pstOutputRes->bEnable = FALSE;
    pstChnRes->astHalPipeRes[pstOutputRes->eMhalDmaPortId].bPortEn = FALSE;
    if (MI_SCL_CHECK_IsOutputRealTimeJpeg(pstOutputRes->stBindSetting.u16BindMode, &pstOutputRes->stBindModeInfo))
    {
        u32RamSize = 0;
        MI_SCL_TRANS_GetSclRamSize(pstOutputRes->u16RingLineCnt, pstOutputRes->stOrigOutPutParam.ePixelFormat,
                                   &pstOutputRes->stOrigOutPutParam.stSCLOutputSize, 0, &pstOutputRes->stOutputSizeBufAlign, &u32RamSize);
        if (g_stSclModRes.stDevRes[mainDevId].u32MaxSclRamSize[pstOutputRes->u8SclId] == u32RamSize)
        {
            g_stSclModRes.stDevRes[mainDevId].u32MaxSclRamSize[pstOutputRes->u8SclId] = 0;
            MI_SCL_PASS_FindSclJpegRamMaxSize(mainDevId, PortId);
        }
    }
    MI_SCL_IMPL_UnLockChn(pstChnRes);
    g_mi_sys_internal_apis.mi_sys_DisableOutputPort(pstDevRes->hMiDev, ChnId, 0, PortId, 1000);
    DBG_EXIT_OK(2415, "\n");

    return MI_SUCCESS;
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
    MI_SCL_CHECK_POINTER(2444, pstSrcBuf);
    MI_SCL_CHECK_POINTER(2445, pStretchParam);
    MI_SCL_CHECK_POINTER(2446, pstDstBuf);
    MI_SCL_CHECK_POINTER(2447, pfnCBFunction);
    pstDirectBufTask = CamOsMemAlloc(sizeof(MI_SYS_DirectBufTask_t));
    if (!pstDirectBufTask)
    {
        DBG_ERR(2452, "malloc failed!\n");
        return MI_ERR_SCL_NOMEM;
    }
    CamOsMemset(pstDirectBufTask, 0, sizeof(MI_SYS_DirectBufTask_t));
    pstStretchBuffListNode = CamOsMemAlloc(sizeof(MI_SCL_IMPL_StretchBufList_t));
    if (!pstStretchBuffListNode)
    {
        DBG_ERR(2461, "pstStretchBuffListNode malloc failed!\n");
        s32Ret = MI_ERR_SCL_NOMEM;
        goto EXIT;
    }
    CamOsMemset(pstStretchBuffListNode, 0, sizeof(MI_SCL_IMPL_StretchBufList_t));
    if (g_stSclModRes.stDevRes[MI_SCL_EXTERN_CHN_DEV_ID].bCreate != TRUE)
    {
        DBG_ERR(2469, "need create Dev%d\n", MI_SCL_EXTERN_CHN_DEV_ID);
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
        eSrcSelect = E_MI_SCL_SRC_FROM_INVALID;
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
        DBG_WRN(2526, "src eBufType %d not support\n", pstSrcBuf->eBufType);
        s32Ret = MI_ERR_SCL_NOT_SUPPORT;
        goto EXIT;
    }
    if (pstDstBuf->eBufType != E_MI_SYS_BUFDATA_FRAME)
    {
        DBG_WRN(2545, "dst eBufType %d not support\n", pstDstBuf->eBufType);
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
    DBG_ENTER(2550,
              "src buffer wxh %dx%d, pixel %d, stride %u, crop(%d,%d,%d,%d), tile %d dest buffer wxh %dx%d, pixel %d, stride %u, callback %px\n",
              stSrcBuf.u32Width, stSrcBuf.u32Height, stSrcBuf.ePixelFormat, stSrcBuf.u32Stride[0], pStretchParam->stCropWinRect.u16X,
              pStretchParam->stCropWinRect.u16Y, pStretchParam->stCropWinRect.u16Width, pStretchParam->stCropWinRect.u16Height,
              pStretchParam->eTileMode, stDstBuf.u32Width, stDstBuf.u32Height, stDstBuf.ePixelFormat, stDstBuf.u32Stride[0], pfnCBFunction);
    s32Ret = MI_SCL_CHECK_StretchParam(pstChnRes, &stSrcBuf, &stDstBuf, &pStretchParam->stCropWinRect,
                                       pstChnRes->stInputPortRes[0].stBindSetting.u16BindMode, eSrcCompress, E_MI_SYS_COMPRESS_MODE_NONE);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(2565, "CHECK_StretchParam fail \n");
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
    DBG_KMSG(2632, "mi_sys_DoDirectBufTask\n");
    s32Ret = g_mi_sys_internal_apis.mi_sys_DoDirectBufTask(pstDirectBufTask, 0);
    if (s32Ret != MI_SUCCESS)
    {
        CamOsTsemDown(&g_stSclModRes.stStretchBuffer_semLock);
        CAM_OS_LIST_DEL(&pstStretchBuffListNode->stListNode);
        CamOsTsemUp(&g_stSclModRes.stStretchBuffer_semLock);
    }
    DBG_EXIT_OK(2635, "\n");

EXIT:
    CamOsMemRelease(pstDirectBufTask);
    if (s32Ret != MI_SUCCESS && pstStretchBuffListNode)
    {
        CamOsMemRelease(pstStretchBuffListNode);
    }

    return s32Ret;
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
        DBG_ERR(2668, "pixel plane %d > addr plane %d \n", u8PlaneNum, MI_SCL_DIRECT_PLANE_MAX_NUM);
        return MI_ERR_SCL_ILLEGAL_PARAM;
    }
    for (i = 0; i < u8PlaneNum; i++)
    {
        if (!pstDstBuf->phyAddr[i])
        {
            DBG_ERR(2677, "DstAddr %px, plane:%u addr %llx invalid \n", pstDstBuf, i, pstDstBuf->phyAddr[i]);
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
    DBG_ENTER(2742,
              "src buffer wxh %dx%d, pixel %d, addr 0x%llx,size %d,stride %d, crop(%d,%d,%d,%d), dest buffer wxh %dx%d, pixel %d, addr "
              "0x%llx,size %d, stride %d\n",
              pstSrcBuf->u32Width, pstSrcBuf->u32Height, pstSrcBuf->ePixelFormat, pstSrcBuf->phyAddr[0], pstSrcBuf->u32BuffSize,
              pstSrcBuf->u32Stride[0], pstSrcCrop->u16X, pstSrcCrop->u16Y, pstSrcCrop->u16Width, pstSrcCrop->u16Height, pstDstBuf->u32Width,
              pstDstBuf->u32Height, pstDstBuf->ePixelFormat, pstDstBuf->phyAddr[0], pstDstBuf->u32BuffSize, pstDstBuf->u32Stride[0]);
    DBG_ENTER(2749, "OsdBufCnt %d,OsdPixel %d,filter %d\n", pstDstOsdBuf->u8OsdBufCnt, pstDstOsdBuf->ePixelFormat, eFilterType);
    stChnPort.eModId = E_MI_MODULE_ID_SCL;
    stChnPort.u32DevId = MI_SCL_EXTERN_CHN_DEV_ID;
    stChnPort.u32ChnId = MI_SCL_USER_CHN_NUM;
    stChnPort.u32PortId = 0;
    if (pstDstOsdBuf->u8OsdBufCnt >= MI_SCL_DIRECT_OSD_BUF_MAX_NUM)
    {
        DBG_ERR(2759, "Osd buf cnt is over range.!\n");
        return MI_ERR_SCL_ILLEGAL_PARAM;
    }
    MI_SCL_CHECK_GetPixelPlaneNum(pstDstBuf->ePixelFormat, &u8PlaneNum);
    if (u8PlaneNum > MI_SCL_DIRECT_PLANE_MAX_NUM)
    {
        DBG_ERR(2769, "pixel plane %d > addr plane %d \n", u8PlaneNum, MI_SCL_DIRECT_PLANE_MAX_NUM);
        return MI_ERR_SCL_ILLEGAL_PARAM;
    }
    for (i = 0; i < u8PlaneNum; i++)
    {
        if (!pstDstBuf->phyAddr[i])
        {
            DBG_ERR(2778, "DstAddr %px, plane:%u addr %llx invalid \n", pstDstBuf, i, pstDstBuf->phyAddr[i]);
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
    if (MI_SCL_DRVCFG_OsdUpdateWmFbInfo(&stChnPort, pstValidOsdBuf) != MI_SUCCESS)
    {
        DBG_ERR(2831, "Osd support is %d,ChnPort(%d,%d,%d,%d), Update WmFbInfo Fail\n", MI_SCL_PLATFORM_SUPPORT_STRETCH, stChnPort.eModId,
                stChnPort.u32DevId, stChnPort.u32ChnId, stChnPort.u32PortId);
        s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
        goto CLEAR;
    }
    if (_MI_SCL_IMPL_StretchBuf(pstSrcBuf, pstSrcCrop, pstValidBuf, eFilterType) != MI_SUCCESS)
    {
        s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
        goto CLEAR;
    }
    DBG_EXIT_OK(2846, "");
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
