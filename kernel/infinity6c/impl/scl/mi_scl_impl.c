#include <linux/module.h>
#include <linux/moduleparam.h>
#include <linux/kernel.h>
#include <linux/fs.h>
#include <linux/kmod.h>
#include <linux/string.h>
#include <linux/uaccess.h>
#include <linux/wait.h>
#include <linux/sched.h>
#include <linux/math64.h>

#include "cam_os_wrapper.h"
#include "cam_os_util_list.h"
#include "mi_common_datatype.h"
#include "../../interface/include/internal/kernel/mi_print.h"
#include "../../mhal/include/common/mhal_common.h"
#include "mi_sys_datatype.h"
#include "mi_scl_datatype.h"
#include "../../mhal/include/common/mhal_cmdq.h"
#include "../../mhal/include/vpe/mhal_vpe_common.h"
#include "../../mhal/include/vpe/mhal_vpe.h"
#include "../../interface/include/sys/mi_sys_internal_rel.h"
#include "../../interface/include/sys/mi_sys_internal.h"
#include "../../interface/include/scl/mi_scl_internal_datatype.h"
#include "mi_scl_platform.h"
#include "mi_scl_impl_datatype.h"
#include "mi_scl_impl.h"
#include "mi_rgn_datatype.h"
#include "../../interface/include/rgn/mi_rgn_datatype_internal.h"
#include "../../interface/include/rgn/mi_rgn_internal.h"

#define MI_SCL_IMPL_C

#define MI_SCL_DEV_MAX_NUM         3
#define MI_SCL_CHN_MAX_NUM         34
#define MI_SCL_USER_CHN_MAX_NUM    32
#define MI_SCL_INPUT_PORT_MAX_NUM  1
#define MI_SCL_OUTPUT_PORT_MAX_NUM 4
#define MI_SCL_HWSCL_MAX_NUM       4
#define MI_SCL_ISR_SRC_MAX_NUM     9
#define MI_SCL_DROP_FENCE_MAX_NUM  8
#define MI_SCL_DEFAULT_ATOM_VALUE  4
#define MI_SCL_EXTERN_CHN_START    0x20
#define MI_SCL_INVALID_SCL_ID      0xffffffff
#define MI_SCL_VENC_JPE_DEV_ID     8
#define MI_SCL_STOP_RETRY_NUM      50
#define MI_SCL_PREINIT_WIDTH       512
#define MI_SCL_PREINIT_HEIGHT      8
#define MI_SCL_PREINIT_BUFF_SIZE   (MI_SCL_PREINIT_WIDTH * 2 * MI_SCL_PREINIT_HEIGHT)

#define MI_SCL_DEV_DBG_FLOW 0x2
#define MI_SCL_DEV_DBG_ISR  0x4

#define MI_SCL_CHN_DBG_BUFFER    0x1
#define MI_SCL_CHN_DBG_LOOP      0x2
#define MI_SCL_CHN_DBG_PTS       0x4
#define MI_SCL_CHN_DBG_FENCE     0x8
#define MI_SCL_CHN_DBG_FUNC_TIME 0x10
#define MI_SCL_CHN_DBG_SIDEBAND  0x20
#define MI_SCL_CHN_DBG_TASK_TIME 0x80

#ifndef MAX
#define MAX(a, b) (((a) > (b)) ? (a) : (b))
#endif
#ifndef MIN
#define MIN(a, b) (((a) < (b)) ? (a) : (b))
#endif

#define DBG_ERR(line, fmt, args...) \
    MI_SYS_Proc_Print(1, 1, "", "\033[1;31m", fmt, IS_PRINT_MATCH_scl, "", "", line, ##args)
#define DBG_WRN(line, fmt, args...) \
    MI_SYS_Proc_Print(2, 2, "", "\033[1;33m", fmt, IS_PRINT_MATCH_scl, "", "", line, ##args)
#define DBG_ENTER(line, fmt, args...) \
    MI_SYS_Proc_Print(3, 8, "", "\033[1;36m", fmt, IS_PRINT_MATCH_scl, "", "", line, ##args)
#define DBG_EXIT_OK(line, fmt, args...) \
    MI_SYS_Proc_Print(3, 9, "", "\033[1;36m", fmt, IS_PRINT_MATCH_scl, "", "", line, ##args)
#define DBG_KMSG(fmt, args...) \
    MI_SYS_Proc_Print(4, 0, KERN_CONT KERN_DEBUG, "\033[1;37m", fmt, IS_PRINT_MATCH_scl, "", "", "", ##args)

#define MI_SCL_DBG(u32Dbglev, mask, line, fmt, args...)            \
    do                                                             \
    {                                                              \
        if ((u32Dbglev) & (mask))                                  \
        {                                                          \
            DBG_KMSG("[%s]:[%d]" fmt, __FUNCTION__, line, ##args); \
        }                                                          \
    } while (0)

#define ExecFunc(line, _func_, _ret_)                \
    do                                               \
    {                                                \
        if ((_func_) != (_ret_))                     \
        {                                            \
            DBG_ERR(line, "exec function failed\n"); \
        }                                            \
    } while (0)

#define MI_SCL_BUGON(line, cond)                \
    do                                          \
    {                                           \
        if (cond)                               \
        {                                       \
            CamOsPrintf("[%d] BUGON!\n", line); \
            BUG();                              \
        }                                       \
    } while (0)

#define MI_SCL_GET_TIME_US(u64Time)                                           \
    do                                                                        \
    {                                                                         \
        CamOsTimespec_t stTime1;                                              \
        CamOsGetMonotonicTime(&stTime1);                                      \
        (u64Time) = (MI_U64)stTime1.nSec * 1000000 + stTime1.nNanoSec / 1000; \
    } while (0)

#define MI_SCL_TIME_DIFF(a, b) (((a) > (b)) ? ((a) - (b)) : ((b) - (a)))

#define MI_SCL_ALIGN_UP(x, a)   (((x) + (a)-1) & ~((a)-1))
#define MI_SCL_ALIGN_DOWN(x, a) ((x) & ~((a)-1))

#define MI_SCL_DEV_CREATED(DevId) ((DevId) < MI_SCL_DEV_MAX_NUM && g_stSclModRes.stDevRes[DevId].bCreate == TRUE)
#define MI_SCL_MAIN_DEV_CREATED(DevId) (MI_SCL_DEV_CREATED(DevId) && g_stSclModRes.stDevRes[DevId].mainDevId == (DevId))
#define MI_SCL_CHN_CREATED(DevId, ChnId)                                                                   \
    ((ChnId) < MI_SCL_CHN_MAX_NUM && g_stSclModRes.stDevRes[DevId].pstChnRes[ChnId] != NULL                \
     && g_stSclModRes.stDevRes[DevId].pstChnRes[ChnId]->bCreate == TRUE)

MI_BOOL IS_PRINT_MATCH_scl(int level, const char *file, const char *func);
CamProcEntry_t *MI_DEVICE_GetSelfDir_scl(void);
CamProcEntry_t *MI_SYS_Proc_CommonRealGetSelfDir(CamProcEntry_t *proc_dir_entry);

MI_U16 MI_SCL_DRVCFG_CalcLcm(MI_U16 value1, MI_U16 value2);
MI_S32 MI_SCL_IMPL_LockChn(MI_SCL_IMPL_ChnRes_t *pstChnnInfo);
MI_S32 MI_SCL_IMPL_UnLockChn(MI_SCL_IMPL_ChnRes_t *pstChnnInfo);
void MI_SCL_IMPL_PreDeInitImi(void *pSclCtx);
MI_S32 MI_SCL_IMPL_PreInitImi(MI_SCL_DEV DevId);

MI_SCL_IMPL_ModuleRes_t g_stSclModRes;
static CamOsMemCache_t g_internalCachep;
static MI_BOOL bPreInitDone = FALSE;

#include "mi_scl_platform.c"
#include "mi_scl_trans.c"
#include "mi_scl_debug.c"
#include "mi_scl_check.c"
#include "mi_scl_drvcfg.c"
#include "mi_scl_pass.c"
#include "mi_scl_modparam.c"

static inline MS_S32 _MI_SCL_IMPL_MiSysAlloc(MS_U8 *pu8Name, MS_U32 u32Size, MS_PHYADDR *phyAddr)
{
    MI_S32 s32Ret;

    MI_SCL_BUGON(53, phyAddr == NULL);

    s32Ret = mi_sys_MMA_Alloc((MI_U8 *)"mma_heap_name0", pu8Name ? (MI_U8 *)"scl-mhal" : NULL, u32Size, phyAddr);

    return s32Ret;
}

static MS_S32 _MI_SCL_IMPL_MiSysFree(MS_PHYADDR phyAddr)
{
    MS_S32 s32Ret = mi_sys_MMA_Free(phyAddr);

    return s32Ret;
}

static inline MS_S32 _MI_SCL_IMPL_MiSysFlashCache(void *pVirtAddr, MS_U32 u32Size)
{
    MI_SCL_BUGON(78, pVirtAddr == NULL);

    return mi_sys_VFlushInvCache(pVirtAddr, u32Size);
}

static void *_MI_SCL_IMPL_MiSysMap(MS_PHYADDR u64PhyAddr, MS_U32 u32Size, MS_BOOL bCache)
{
    return mi_sys_Vmap(u64PhyAddr, u32Size, bCache);
}

static inline void _MI_SCL_IMPL_MiSysUnMap(void *pVirtAddr)
{
    MI_SCL_BUGON(90, pVirtAddr == NULL);

    mi_sys_UnVmap(pVirtAddr);
}

static void _MI_SCL_IMPL_Isr(MI_U32 irq, void *data)
{
    MI_SCL_IMPL_IsrAttr_t *pstSclIsrAttr = data;
    MI_SCL_IMPL_DevRes_t *pstDevRes = &g_stSclModRes.stDevRes[pstSclIsrAttr->devId];
    MI_SCL_IMPL_DevDbgAttr_t *pstDevDbgAttr = &g_stSclModRes.pstModuleDbgAttr->stDevDbgAttr[pstSclIsrAttr->devId];
    MI_SCL_IMPL_DevRes_t *pstMainDevRes = NULL;
    MHalVpeIrqStatus_e eIrqStatus = E_MHAL_SCL_IRQ_NONE;
    MI_U8 u8NodeId = 0, i = 0;
    MI_U64 u64Time = 0;

    eIrqStatus = MHalVpeSclCheckIrq(&pstSclIsrAttr->stMhalIrqCfg);
    pstSclIsrAttr->eSclIrqStatus = eIrqStatus;
    MI_SCL_GET_TIME_US(u64Time);
    MI_SCL_DBG(pstDevDbgAttr->u32Dbglev, MI_SCL_DEV_DBG_ISR, 114, "dev%d irqstatus %d time %llu\n", pstDevRes->devId, eIrqStatus, u64Time);

    if (eIrqStatus == E_MHAL_SCL_IRQ_NONE)
    {
        return;
    }

    MHalVpeSclClearIrq(pstSclIsrAttr->stMhalIrqCfg.enIrqMode);
    pstMainDevRes = &g_stSclModRes.stDevRes[pstDevRes->mainDevId];

    if (eIrqStatus & E_MHAL_SCL_IRQ_VSYNC)
    {
        pstSclIsrAttr->u32VsyncCnt++;

        if (pstSclIsrAttr->u32VsyncCnt == 1)
        {
            mi_sys_RecodeTimeStamp(127, "E_MHAL_SCL_IRQ_VSYNC");
        }
    }

    for (u8NodeId = 0; u8NodeId < 4; u8NodeId++)
    {
        if (eIrqStatus & (E_MHAL_SCL_IRQ_MATCHLINE_0 << u8NodeId))
        {
            pstSclIsrAttr->u32LowLatencyIsrCnt[u8NodeId]++;
            mi_sys_GetCurPts(&pstSclIsrAttr->u64FrameDoneTime);
            mi_sys_NotifyWakeupISREvent(pstMainDevRes->hMiDev, 0);
        }
    }

    if (eIrqStatus & E_MHAL_SCL_IRQ_FRAMEDROP)
    {
        if (pstDevRes->pstCmdQInf)
        {
            for (i = 0; i < MI_SCL_DROP_FENCE_MAX_NUM; i++)
            {
                if (pstDevRes->stSclDropFence[i].bStatus == FALSE)
                {
                    pstDevRes->stSclDropFence[i].u16DropFence = MI_SCL_DRVCFG_ReadFence(pstDevRes->pstCmdQInf);
                    pstDevRes->stSclDropFence[i].bStatus = TRUE;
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

    if ((eIrqStatus & (E_MHAL_SCL_IRQ_VSYNC | E_MHAL_SCL_IRQ_FRAMEDONE)) == (E_MHAL_SCL_IRQ_VSYNC | E_MHAL_SCL_IRQ_FRAMEDONE))
    {
        pstSclIsrAttr->u32DoubleVsyncCnt++;
    }

    if (eIrqStatus & (E_MHAL_SCL_IRQ_FRAMEDONE | E_MHAL_SCL_IRQ_FRAMEDROP))
    {
        pstSclIsrAttr->u32FrameDoneCnt++;
        MI_SCL_GET_TIME_US(pstSclIsrAttr->u64FrameDoneTime);
        MI_SCL_DBG(pstDevDbgAttr->u32Dbglev, MI_SCL_DEV_DBG_ISR, 174, "dev%d scl donecnt %d status %d time %llu\n", pstDevRes->devId,
                   pstSclIsrAttr->u32FrameDoneCnt, eIrqStatus, pstSclIsrAttr->u64FrameDoneTime);
        mi_sys_GetCurPts(&pstSclIsrAttr->u64FrameDoneTime);
        mi_sys_NotifyWakeupISREvent(pstMainDevRes->hMiDev, 0);
    }
}

static MI_BOOL _MI_SCL_IMPL_NeedIndividualWorkThread(MI_SYS_DRV_HANDLE hDrvHandle, MI_U32 *pu32DummySyncRegAddr, void *pUsrData)
{
    MI_BOOL bNeedIndividual = FALSE;
    MI_SCL_IMPL_DevRes_t *pstDevRes = pUsrData;

    bNeedIndividual = pstDevRes->bNeedIndividual;

    return bNeedIndividual;
}

static MI_BOOL _MI_SCL_IMPL_RejectCmdq(MI_SYS_DRV_HANDLE hDrvHandle, MI_U32 u32PassId, MI_U32 *pu32CmdqSize, void *pUsrData)
{
    MI_BOOL bRejectCmdq = TRUE;
    MI_SCL_IMPL_DevRes_t *pstDevRes = pUsrData;
    MI_SCL_IMPL_DevDbgAttr_t *pstDevDbgAttr = &g_stSclModRes.pstModuleDbgAttr->stDevDbgAttr[pstDevRes->devId];

    if (pstDevDbgAttr->bUseCmdq == TRUE)
    {
        *pu32CmdqSize = pstDevDbgAttr->u32CMDQ_SIZE;
        bRejectCmdq = FALSE;
    }

    return bRejectCmdq;
}

static MI_S32 _MI_SCL_IMPL_OnGetInputPortBindCapability(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort,
                                                        mi_sys_BindChnPort_t *pstChnPeerOutputPort, mi_sys_PortBindCaps_t *pstPortBindCaps,
                                                        void *pUsrData)
{
    MI_SCL_IMPL_ChnRes_t *pstChnRes = NULL;

    MI_SCL_BUGON(229, pstPortBindCaps == NULL);

    if (!MI_SCL_DEV_CREATED(pstChnCurInputPort->u32DevId) || !MI_SCL_CHN_CREATED(pstChnCurInputPort->u32DevId, pstChnCurInputPort->u32ChnId))
    {
        DBG_ERR(237, "Dev%d chn%d not create\n", pstChnCurInputPort->u32DevId, pstChnCurInputPort->u32ChnId);
        return MI_ERR_SCL_INVALID_DEVID;
    }

    pstChnRes = g_stSclModRes.stDevRes[pstChnCurInputPort->u32DevId].pstChnRes[pstChnCurInputPort->u32ChnId];
    pstPortBindCaps->u32ExtSupportedBindMode = 0;

    if (MI_SCL_PLATFORM_SupportInputImiEmiMode(pstChnRes->eSrcSelect) == TRUE
        || MI_SCL_PLATFORM_SupportInputIspRealTime(pstChnRes->eSrcSelect) == TRUE
        || MI_SCL_PLATFORM_SupportInputYuvRealTime(pstChnRes->eSrcSelect) == TRUE)
    {
        pstPortBindCaps->u32ExtSupportedBindMode |= E_MI_SYS_BIND_TYPE_REALTIME;
    }

    if (MI_SCL_PLATFORM_SupportInputBufferConfig(pstChnRes->eSrcSelect) == TRUE)
    {
        pstPortBindCaps->u32ExtSupportedBindMode |= E_MI_SYS_BIND_TYPE_FRAME_BASE;
    }

    return MI_SUCCESS;
}

static inline MI_S32 _MI_SCL_IMPL_OnGetOutputPortBindCapability(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort,
                                                                mi_sys_BindChnPort_t *pstChnPeerInputPort,
                                                                mi_sys_PortBindCaps_t *pstPortBindCaps, void *pUsrData)
{
    MI_SCL_IMPL_OutputRes_t *pstOutputPortRes = NULL;

    MI_SCL_BUGON(267, pstPortBindCaps == NULL);

    pstOutputPortRes = &g_stSclModRes.stDevRes[pstChnCurOutputPort->u32DevId]
                            .pstChnRes[pstChnCurOutputPort->u32ChnId]
                            ->stOutputPortRes[pstChnCurOutputPort->u32PortId];
    pstPortBindCaps->u32ExtSupportedBindMode = E_MI_SYS_BIND_TYPE_FRAME_BASE | E_MI_SYS_BIND_TYPE_REALTIME | E_MI_SYS_BIND_TYPE_HW_AUTOSYNC;

    if (MI_SCL_PLATFORM_SupportOutputRing(pstOutputPortRes->eMhalDmaPortId) == TRUE)
    {
        pstPortBindCaps->u32ExtSupportedBindMode |= E_MI_SYS_BIND_TYPE_HW_RING;
    }

    return MI_SUCCESS;
}

static MI_U32 _MI_SCL_IMPL_OnGetPassInputPortNum(void)
{
    return MI_SCL_INPUT_PORT_MAX_NUM;
}

static MI_U32 _MI_SCL_IMPL_GetPassOutputPortNum(void)
{
    return MI_SCL_OUTPUT_PORT_MAX_NUM;
}

static inline MI_S32 _MI_SCL_IMPL_ModuleonGetInterBindInputPortPassId(MI_SYS_DRV_HANDLE hDrvHandle, MI_SYS_ChnPort_t *pstChnPort,
                                                                      MI_U32 *u32PassId, MI_U32 *u8PortId, void *pUsrData)
{
    if (u32PassId == NULL)
    {
        DBG_ERR(304, "null pointer err\n");
        return MI_ERR_SCL_NULL_PTR;
    }

    if (u8PortId == NULL)
    {
        DBG_ERR(305, "null pointer err\n");
        return MI_ERR_SCL_NULL_PTR;
    }

    if (pstChnPort == NULL)
    {
        DBG_ERR(306, "null pointer err\n");
        return MI_ERR_SCL_NULL_PTR;
    }

    *u32PassId = 0;
    *u8PortId = 0;

    return MI_SUCCESS;
}

static inline MI_S32 _MI_SCL_IMPL_ModuleonGetInterBindOutputPortPassId(MI_SYS_DRV_HANDLE hDrvHandle, MI_SYS_ChnPort_t *pstChnPort,
                                                                       MI_U32 *u32PassId, MI_U32 *u8PortId, void *pUsrData)
{
    if (u32PassId == NULL)
    {
        DBG_ERR(321, "null pointer err\n");
        return MI_ERR_SCL_NULL_PTR;
    }

    if (u8PortId == NULL)
    {
        DBG_ERR(322, "null pointer err\n");
        return MI_ERR_SCL_NULL_PTR;
    }

    if (pstChnPort == NULL)
    {
        DBG_ERR(323, "null pointer err\n");
        return MI_ERR_SCL_NULL_PTR;
    }

    *u32PassId = 0;
    *u8PortId = pstChnPort->u32PortId;

    return MI_SUCCESS;
}

static MI_S32 _MI_SCL_IMPL_ConfigSramBuf(MI_SYS_DRV_HANDLE hDrvHandle, MI_U32 u32DevId, MI_BOOL *pbNeedSram, MI_U32 *pu32SramSize,
                                         MI_BOOL *pUsePreDevBuf)
{
    MI_SCL_IMPL_DevRes_t *pstDev = &g_stSclModRes.stDevRes[u32DevId];
    MI_U8 u8SclId = 0;

    *pUsePreDevBuf = pstDev->bUsePreDevSram;

    for (u8SclId = 0; u8SclId < MI_SCL_HWSCL_MAX_NUM; u8SclId++)
    {
        *pu32SramSize += pstDev->u32MaxSclSramSize[u8SclId];
    }

    pstDev->bNeedSram = (*pu32SramSize != 0) ? TRUE : FALSE;
    *pbNeedSram = pstDev->bNeedSram;

    return MI_SUCCESS;
}

static inline MI_BOOL _MI_SCL_IMPL_AllowPreemptionSram(MI_SYS_DRV_HANDLE hDrvHandle, MI_U32 u32DevId)
{
    return FALSE;
}

static MI_BOOL _MI_SCL_IMPL_AllowMoveableSram(MI_SYS_DRV_HANDLE hDrvHandle, MI_U32 u32DevId)
{
    return FALSE;
}

static inline MI_S32 _MI_SCL_IMPL_CreatExternChn(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_SYS_ChnPort_t stChnPort;
    MI_SCL_ChannelAttr_t stSclChnAttr;

    memset(&stSclChnAttr, 0, sizeof(MI_SCL_ChannelAttr_t));
    memset(&stChnPort, 0, sizeof(MI_SYS_ChnPort_t));

    s32Ret |= MI_SCL_IMPL_CreateChannel(DevId, ChnId, &stSclChnAttr);
    s32Ret |= MI_SCL_IMPL_StartChannel(DevId, ChnId);
    s32Ret |= MI_SCL_IMPL_EnableOutputPort(DevId, ChnId, 0);
    stChnPort.eModId = E_MI_MODULE_ID_SCL;
    stChnPort.u32DevId = DevId;
    stChnPort.u32ChnId = ChnId;
    stChnPort.u32PortId = 0;
    s32Ret |= mi_sys_SetChnOutputPortDepth(&stChnPort, 1, 2);

    if (s32Ret != MI_SUCCESS)
    {
        DBG_WRN(395, "Dev%d Chn%d CreatExternChn fail\n", DevId, ChnId);
    }

    return s32Ret;
}

static inline MI_S32 _MI_SCL_IMPL_DestroyExternChn(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret |= MI_SCL_IMPL_DisableOutputPort(DevId, ChnId, 0);
    s32Ret |= MI_SCL_IMPL_StopChannel(DevId, ChnId);
    s32Ret |= MI_SCL_IMPL_DestroyChannel(DevId, ChnId, FALSE);

    if (s32Ret != MI_SUCCESS)
    {
        DBG_WRN(411, "Dev%d Chn%d DestroyExternChn fail\n", DevId, ChnId);
    }

    return s32Ret;
}

static inline MI_S32 _MI_SCL_IMPL_SetDevInitParam(MI_SCL_IMPL_DevRes_t *pstDevRes)
{
    MI_SCL_CHANNEL chnId = 0;
    MI_S32 s32Ret = MI_SUCCESS;

    pstDevRes->u32SquenceNumber = 0xffffffff;
    pstDevRes->u32RingSclId = MI_SCL_INVALID_SCL_ID;
    pstDevRes->bNeedIndividual = TRUE;
    pstDevRes->u8InitAtomValue = MI_SCL_DEFAULT_ATOM_VALUE;

    for (chnId = 0; chnId < MI_SCL_CHN_MAX_NUM; chnId++)
    {
        pstDevRes->pstChnnRwMutex[chnId] = CamOsMemAlloc(sizeof(CamOsRwsem_t));
        if (pstDevRes->pstChnnRwMutex[chnId] == NULL)
        {
            DBG_ERR(432, "dev %d chnid %d, Alloc fail\n", pstDevRes->devId, chnId);
            s32Ret = MI_ERR_SCL_NOMEM;
            break;
        }

        CamOsRwsemInit(pstDevRes->pstChnnRwMutex[chnId]);
    }

    return s32Ret;
}

static inline MI_S32 _MI_SCL_IMPL_SetChnInitParam(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId)
{
    MI_SCL_PORT portId = 0;
    MI_U8 u8SclId = 0;
    MI_U8 u8SrcSelectId = 0;
    MI_SCL_IMPL_DevRes_t *pstDevRes = &g_stSclModRes.stDevRes[DevId];
    MI_SCL_IMPL_ChnRes_t *pstChnRes = pstDevRes->pstChnRes[ChnId];
    MI_SCL_IMPL_DevDbgAttr_t *pstDevDbgAttr = &g_stSclModRes.pstModuleDbgAttr->stDevDbgAttr[DevId];

    if (DevId == MI_SCL_DEV_RDMA1)
    {
        pstChnRes->eSrcSelect = E_MI_SCL_SRC_FROM_RDMA1;
    }
    else
    {
        for (u8SrcSelectId = 0; u8SrcSelectId < E_MI_SCL_SRC_FROM_MAX; u8SrcSelectId++)
        {
            MI_U32 u32SrcSelect = 1 << u8SrcSelectId;

            if (u32SrcSelect & pstDevRes->u32SclSrcMask)
            {
                pstChnRes->eSrcSelect = u8SrcSelectId;
                break;
            }
        }
    }

    if (MI_SCL_CHECK_IsExternChn(DevId, ChnId) == TRUE)
    {
        if (!(pstDevRes->stSclDevAttr.u32NeedUseHWOutPortMask & E_MI_SCL_HWSCL3))
        {
            DBG_ERR(477, "check stretch buffer portmask fail,dev %d portmask %d,need use portmask %d", pstDevRes->devId,
                    pstDevRes->stSclDevAttr.u32NeedUseHWOutPortMask, E_MI_SCL_HWSCL3);
            return MI_ERR_SCL_NOT_SUPPORT;
        }

        pstChnRes->u32NeedUseHWOutPortMask = E_MI_SCL_HWSCL3;
    }
    else
    {
        pstChnRes->u32NeedUseHWOutPortMask = pstDevRes->stSclDevAttr.u32NeedUseHWOutPortMask;
    }

    MI_SCL_DRVCFG_ChnAttachScl(pstChnRes, pstChnRes->eSrcSelect);

    pstChnRes->stInputPortRes[0].stMhalSclInputDmaCfg.enFormat = E_MHAL_PIXEL_FRAME_FORMAT_MAX;
    CamOsAtomicSet(&pstChnRes->stAtomTask, 0);
    pstChnRes->stInputPortRes[0].stBindSetting.u32BindMode = E_MI_SYS_BIND_TYPE_FRAME_BASE;

    if (ChnId == pstDevDbgAttr->u32ChnDbgLv[0])
    {
        pstChnRes->stChnDbgInfo.u32Dbglev = pstDevDbgAttr->u32ChnDbgLv[1];
    }

    for (portId = 0; portId < MI_SCL_OUTPUT_PORT_MAX_NUM; portId++)
    {
        MI_BOOL bHaveScl = FALSE;
        MI_SCL_IMPL_OutputRes_t *pstOutputRes = &pstChnRes->stOutputPortRes[portId];

        for (; u8SclId < MI_SCL_HWSCL_MAX_NUM; u8SclId++)
        {
            if ((1 << u8SclId) & pstChnRes->u32NeedUseHWOutPortMask)
            {
                bHaveScl = TRUE;
                break;
            }
        }

        if (bHaveScl == TRUE)
        {
            MI_SCL_IMPL_PortDebugInfo_t *pstPortDebugInfo = &pstOutputRes->stPortDebugInfo;
            MI_SCL_IMPL_HWSclDbgAttr_t *pstHWSclDbgAttr = NULL;

            pstOutputRes->eHWSclId = 1 << u8SclId;
            MI_SCL_TRANS_MISclIdToMhalDmaPort(pstOutputRes->eHWSclId, &pstOutputRes->eMhalDmaPortId);
            pstOutputRes->stBindSetting.u32BindMode = E_MI_SYS_BIND_TYPE_FRAME_BASE;
            pstOutputRes->u8SclId = u8SclId;
            pstOutputRes->stMhalSclDmaConfig.enFormat = E_MHAL_PIXEL_FRAME_FORMAT_MAX;
            pstOutputRes->stBindModeInfo.eModId = E_MI_MODULE_ID_MAX;
            pstHWSclDbgAttr = &g_stSclModRes.pstModuleDbgAttr->stHWSclDbgAttr[u8SclId];
            pstOutputRes->eMhalFilterType = pstHWSclDbgAttr->eMhalFilterType;
            pstOutputRes->bEnableTileMode = pstHWSclDbgAttr->bEnableTileMode;
            pstPortDebugInfo->bCrcCheck = pstHWSclDbgAttr->bCrcCheck;
            pstPortDebugInfo->stByteWriteDbgInfo = pstHWSclDbgAttr->stByteWriteInstall;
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

static inline MI_S32 _MI_SCL_IMPL_StretchBuf(MI_SCL_DirectBuf_t *pstSrcBuf, MI_SYS_WindowRect_t *pstSrcCrop, MI_SCL_DirectBuf_t *pstDstBuf,
                                             MI_SCL_FilterType_e eFilterType)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_SCL_IMPL_ChnRes_t *pstChnRes = NULL;
    MI_SCL_IMPL_OutputRes_t *pstOutputPortRes = NULL;
    MI_SCL_IMPL_DevRes_t *pstDevRes = &g_stSclModRes.stDevRes[MI_SCL_DEV_RDMA0];
    MI_SYS_DirectBufTask_t *pstDirectBuffTask = NULL;
    MI_SCL_OutPortParam_t stOutputParam;
    MI_SYS_WindowRect_t stInputCropWin;

    memset(&stOutputParam, 0, sizeof(MI_SCL_OutPortParam_t));
    memset(&stInputCropWin, 0, sizeof(MI_SYS_WindowRect_t));

    DBG_ENTER(564,
              "src buffer wxh %dx%d, pixel %d, addr 0x%llx,size %d,stride %d, crop(%d,%d,%d,%d), dest buffer wxh %dx%d, pixel %d, addr "
              "0x%llx,size %d, stride %d, filter %d\n",
              pstSrcBuf->u32Width, pstSrcBuf->u32Height, pstSrcBuf->ePixelFormat, pstSrcBuf->phyAddr[0], pstSrcBuf->u32BuffSize,
              pstSrcBuf->u32Stride[0], pstSrcCrop->u16X, pstSrcCrop->u16Y, pstSrcCrop->u16Width, pstSrcCrop->u16Height, pstDstBuf->u32Width,
              pstDstBuf->u32Height, pstDstBuf->ePixelFormat, pstDstBuf->phyAddr[0], pstDstBuf->u32BuffSize, pstDstBuf->u32Stride[0],
              eFilterType);

    pstDirectBuffTask = CamOsMemAlloc(sizeof(MI_SYS_DirectBufTask_t));
    if (pstDirectBuffTask == NULL)
    {
        DBG_ERR(575, "malloc failed!\n");
        return MI_ERR_SCL_NOMEM;
    }

    memset(pstDirectBuffTask, 0, sizeof(MI_SYS_DirectBufTask_t));

    if (MI_SCL_CHECK_StretchParam(MI_SCL_DEV_RDMA0, pstSrcBuf, pstDstBuf, pstSrcCrop, E_MI_SYS_BIND_TYPE_FRAME_BASE,
                                  E_MI_SYS_COMPRESS_MODE_NONE, E_MI_SYS_COMPRESS_MODE_NONE)
        != MI_SUCCESS)
    {
        DBG_ERR(585, "CHECK_StretchParam fail \n");
        s32Ret = MI_ERR_SCL_NOT_SUPPORT;
        goto exit;
    }

    if (pstDevRes->pstChnRes[MI_SCL_EXTERN_CHN_START] == NULL)
    {
        s32Ret = _MI_SCL_IMPL_CreatExternChn(MI_SCL_DEV_RDMA0, MI_SCL_EXTERN_CHN_START);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(596, "ExternChn Creat fail \n");
            goto exit;
        }
    }

    pstChnRes = pstDevRes->pstChnRes[MI_SCL_EXTERN_CHN_START];
    pstOutputPortRes = &pstChnRes->stOutputPortRes[0];

    if (pstSrcCrop->u16Width && pstSrcCrop->u16Height)
    {
        stInputCropWin = *pstSrcCrop;
    }
    else
    {
        stInputCropWin.u16X = 0;
        stInputCropWin.u16Y = 0;
        stInputCropWin.u16Width = pstSrcBuf->u32Width;
        stInputCropWin.u16Height = pstSrcBuf->u32Height;
    }

    if (MI_SCL_IMPL_SetInputPortCrop(MI_SCL_DEV_RDMA0, MI_SCL_EXTERN_CHN_START, &stInputCropWin) != MI_SUCCESS)
    {
        s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
        goto exit;
    }

    stOutputParam.stSCLOutputSize.u16Width = pstDstBuf->u32Width;
    stOutputParam.stSCLOutputSize.u16Height = pstDstBuf->u32Height;
    stOutputParam.ePixelFormat = pstDstBuf->ePixelFormat;

    if (MI_SCL_IMPL_SetOutputPortParam(MI_SCL_DEV_RDMA0, MI_SCL_EXTERN_CHN_START, 0, &stOutputParam) != MI_SUCCESS)
    {
        s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
        goto exit;
    }

    if (MI_SCL_TRANS_MIFiltertypeToMhal(eFilterType, &pstOutputPortRes->eMhalFilterType) != MI_SUCCESS)
    {
        DBG_ERR(636, "Filter type %d no support \n", eFilterType);
        s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
        goto exit;
    }

    pstDirectBuffTask->miSysDrvHandle = pstDevRes->hMiDev;
    pstDirectBuffTask->u32PassId = 0;
    pstDirectBuffTask->u32ChnId = MI_SCL_EXTERN_CHN_START;
    pstDirectBuffTask->u32InputPortCnt = 1;
    pstDirectBuffTask->u32OutputPortCnt = 1;

    pstDirectBuffTask->stInputPortBufConf[0].eBufType = E_MI_SYS_BUFDATA_FRAME;
    pstDirectBuffTask->stInputPortBufConf[0].bDirectBuf = TRUE;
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

    pstDirectBuffTask->stOutputPortBufConf[0].eBufType = E_MI_SYS_BUFDATA_FRAME;
    pstDirectBuffTask->stOutputPortBufConf[0].bDirectBuf = TRUE;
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

    s32Ret = mi_sys_DoDirectBufTask(pstDirectBuffTask, -1);

    pstDstBuf->u32Stride[0] = pstOutputPortRes->stOutputBufferInfo.stPlaneBuffInfo[0].u32Stride[0];
    pstDstBuf->u32Stride[1] = pstOutputPortRes->stOutputBufferInfo.stPlaneBuffInfo[0].u32Stride[1];

    DBG_EXIT_OK(684, "dest buffer stride %d, %d\n", pstDstBuf->u32Stride[0], pstDstBuf->u32Stride[1]);

exit:
    CamOsMemRelease(pstDirectBuffTask);

    return s32Ret;
}

MI_S32 MI_SCL_IMPL_Insmod(void)
{
    MI_SCL_IMPL_ModuleRes_t *pstModuAttr = &g_stSclModRes;

    memset(pstModuAttr, 0, sizeof(MI_SCL_IMPL_ModuleRes_t));

    return MI_SUCCESS;
}

void MI_SCL_IMPL_PreDeInitImi(void *pSclCtx)
{
    MHalVpeSclPatgenConfig_t stPtgenCfg;

    memset(&stPtgenCfg, 0, sizeof(MHalVpeSclPatgenConfig_t));
    stPtgenCfg.bEnable = FALSE;
    stPtgenCfg.eType = E_MHAL_SCL_PATGEN_TYPE_STATIC_TIMEGEN;
    ExecFunc(711, MHalVpeSclPatgenConfig(pSclCtx, &stPtgenCfg), TRUE);

    MHalVpeSclReset(pSclCtx);
    ExecFunc(714, MHalVpeSclInstanceDetach(pSclCtx), TRUE);
    MHalVpeDestroySclInstance(pSclCtx);
}

MI_S32 MI_SCL_IMPL_PreInitImi(MI_SCL_DEV DevId)
{
    MI_U32 s32Ret = MI_SUCCESS;
    MI_SCL_IMPL_DevRes_t *pstDevRes = &g_stSclModRes.stDevRes[DevId];
    void *pSclCtx = NULL;
    MHalVpeSclOutputBufferConfig_t *pstSclOutBuffConfig = NULL;
    MHalVpeDmaPort_e eMhalPort = 0;
    MI_SCL_CHANNEL ChnId = 0;

    DBG_ENTER(732, "PreInitImi Start!!! devid %d\n", DevId);

    pstSclOutBuffConfig = CamOsMemAlloc(sizeof(MHalVpeSclOutputBufferConfig_t));
    if (!pstSclOutBuffConfig)
    {
        return MI_ERR_SCL_NOMEM;
    }
    memset(pstSclOutBuffConfig, 0, sizeof(MHalVpeSclOutputBufferConfig_t));

    if (MHalVpeCreateSclInstance(&pSclCtx) == FALSE)
    {
        DBG_ERR(738, "Chn %d MHalVpeCreateSclInstance Fail.\n", ChnId);
        s32Ret = MI_ERR_SCL_NOMEM;
        goto exit;
    }

    {
        MHalVpeSclAttach_t stSclAttachCfg;

        memset(&stSclAttachCfg, 0, sizeof(MHalVpeSclAttach_t));
        stSclAttachCfg.enInputPortMode = E_MHAL_SCL_INPUT_MODE_ISP;
        stSclAttachCfg.enInputDevNum = E_MHAL_SCL_INPUT_DEVICE_0;
        stSclAttachCfg.enOutmode = 1;
        stSclAttachCfg.stDefaultSize.u16Width = MI_SCL_PREINIT_WIDTH;
        stSclAttachCfg.stDefaultSize.u16Height = MI_SCL_PREINIT_HEIGHT;
        ExecFunc(753, MHalVpeSclInstanceAttach(pSclCtx, &stSclAttachCfg), TRUE);
    }

    {
        MHalVpeSclPatgenConfig_t stPtgenCfg;

        memset(&stPtgenCfg, 0, sizeof(MHalVpeSclPatgenConfig_t));
        stPtgenCfg.bEnable = TRUE;
        stPtgenCfg.eType = E_MHAL_SCL_PATGEN_TYPE_STATIC_TIMEGEN;
        ExecFunc(762, MHalVpeSclPatgenConfig(pSclCtx, &stPtgenCfg), TRUE);
    }

    {
        MHalVpeSclDmaConfig_t stMhalSclDmaConfig;

        memset(&stMhalSclDmaConfig, 0, sizeof(MHalVpeSclDmaConfig_t));
        stMhalSclDmaConfig.enPort = eMhalPort;
        stMhalSclDmaConfig.enWdmaType = E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_IMI;

        if (MHalVpeSclDmaPortConfig(pSclCtx, &stMhalSclDmaConfig) != TRUE)
        {
            DBG_ERR(777, "Ch: %d sclport %d set SclDmaPortConfig fail.\n", ChnId, eMhalPort);
        }
    }

    {
        MHalVpeSclPortSizeConfig_t stMhalSclPortSizeCfg;

        memset(&stMhalSclPortSizeCfg, 0, sizeof(MHalVpeSclPortSizeConfig_t));
        stMhalSclPortSizeCfg.enPort = eMhalPort;
        stMhalSclPortSizeCfg.u16Width = MI_SCL_PREINIT_WIDTH;
        stMhalSclPortSizeCfg.u16Height = MI_SCL_PREINIT_HEIGHT;

        if (MHalVpeSclPortSizeConfig(pSclCtx, &stMhalSclPortSizeCfg) != TRUE)
        {
            DBG_ERR(793, "Ch: %d sclport %d set MHalVpeSclPortSizeConfig fail.\n", ChnId, eMhalPort);
        }
    }

    {
        MI_PHY u64StartAddr = 0;
        MI_U32 u32BuffSize = MI_SCL_PREINIT_BUFF_SIZE;

        mi_sys_SramAllocBufByMod(pstDevRes->hMiDev, u32BuffSize, &u64StartAddr);
        if (u64StartAddr == 0)
        {
            DBG_ERR(804, "mi_sys_SramAllocBufByMod ERR!\n");
            MI_SCL_IMPL_PreDeInitImi(pSclCtx);
            goto exit;
        }

        pstSclOutBuffConfig->stCfg[eMhalPort].stBufferInfo.u64PhyAddr[0] = u64StartAddr;
        pstSclOutBuffConfig->stCfg[eMhalPort].stBufferInfo.u32Stride[0] = MI_SCL_PREINIT_WIDTH * 2;
        pstSclOutBuffConfig->stCfg[eMhalPort].stBufferInfo.u64PhyEndAddr[0] = u64StartAddr + u32BuffSize;
        pstSclOutBuffConfig->stCfg[eMhalPort].stBufferInfo.u64PhyRingStartAddr[0] = u64StartAddr;
        pstSclOutBuffConfig->stCfg[eMhalPort].stBufferInfo.u16RingBufHeight = MI_SCL_PREINIT_HEIGHT;
        pstSclOutBuffConfig->stCfg[eMhalPort].stBufferInfo.u16RingBufStartLine = 0;
        pstSclOutBuffConfig->stCfg[eMhalPort].bEn = TRUE;
    }

    ExecFunc(817, MHalVpeSclProcess(pSclCtx, NULL, pstSclOutBuffConfig), TRUE);
    CamOsUsDelay(30);
    MI_SCL_IMPL_PreDeInitImi(pSclCtx);
    mi_sys_SramFreeBufByMod(pstDevRes->hMiDev);

    DBG_EXIT_OK(825, "PreInitImi End!!! devid %d\n", DevId);

exit:
    CamOsMemRelease(pstSclOutBuffConfig);
    return s32Ret;
}

MI_S32 MI_SCL_IMPL_Init(void)
{
    MI_U8 u8SclSrc = 0;
    CamOsThreadAttrb_t stDumpTaskThreadAttr;
    MHalAllocPhyMem_t stMhalAlloc;
    MI_SCL_IMPL_ModuleRes_t *pstModuAttr = &g_stSclModRes;

    memset(&stDumpTaskThreadAttr, 0, sizeof(CamOsThreadAttrb_t));
    memset(&stMhalAlloc, 0, sizeof(MHalAllocPhyMem_t));

    DBG_ENTER(838, "");

    if (pstModuAttr->u32InitCnt++)
    {
        DBG_WRN(843, "Already Init\n");
        return MI_SUCCESS;
    }

    pstModuAttr->u32ChipRevision = CamOsChipRevision();
    pstModuAttr->eCurrChipIdx = mi_sys_GetPlatFormIdx();
    CamOsPrintf("chipidx %d, revision %d \n", pstModuAttr->eCurrChipIdx, pstModuAttr->u32ChipRevision);

    for (u8SclSrc = 0; u8SclSrc < MI_SCL_ISR_SRC_MAX_NUM; u8SclSrc++)
    {
        MI_SCL_IMPL_IsrAttr_t *pstSclIsrAttr = &pstModuAttr->stSclIsrAttr[u8SclSrc];

        pstSclIsrAttr->devId = MI_SCL_DEV_MAX_NUM;
    }

    pstModuAttr->u32IFCSclId = MI_SCL_INVALID_SCL_ID;
    CamOsTsemInit(&pstModuAttr->stDumpTask_semlock, 1);
    CamOsMemCacheCreate(&g_internalCachep, "mi_scl_internal_cachep", sizeof(MHalVpeSclOutputBufferConfig_t), TRUE);

    stDumpTaskThreadAttr.nPriority = 30;
    stDumpTaskThreadAttr.nStackSize = 2048;
    stDumpTaskThreadAttr.szName = "SCL_DumpTaskThread";

    if (CamOsThreadCreate(&pstModuAttr->hDumptaskThread, &stDumpTaskThreadAttr, (void *)MI_SCL_DEBUG_DumpTaskThread, NULL) != CAM_OS_OK)
    {
        DBG_ERR(869, "create dumptask Thread Fail\n");
    }

    stMhalAlloc.alloc = _MI_SCL_IMPL_MiSysAlloc;
    stMhalAlloc.free = _MI_SCL_IMPL_MiSysFree;
    stMhalAlloc.map = _MI_SCL_IMPL_MiSysMap;
    stMhalAlloc.unmap = _MI_SCL_IMPL_MiSysUnMap;
    stMhalAlloc.flush_cache = _MI_SCL_IMPL_MiSysFlashCache;

    if (MHalVpeSclInit(&stMhalAlloc, NULL) == FALSE)
    {
        DBG_ERR(880, "MHalVpeInit init fail\n");
    }

    MI_SCL_MODPARAM_Init();

    DBG_EXIT_OK(890, "");

    return MI_SUCCESS;
}

MI_S32 MI_SCL_IMPL_DeInit(void)
{
    MI_SCL_DEV devId = 0;
    MI_SCL_CHANNEL chnId = 0;
    MI_SCL_PORT portId = 0;
    MI_SCL_IMPL_ModuleRes_t *pstModeRes = &g_stSclModRes;

    DBG_ENTER(901, "");

    if (pstModeRes->u32InitCnt == 0)
    {
        DBG_ERR(905, "already DeInit\n");
        return MI_SUCCESS;
    }

    if (--pstModeRes->u32InitCnt)
    {
        DBG_WRN(911, "have another bin connect\n");
        return MI_SUCCESS;
    }

    for (devId = 0; devId < MI_SCL_DEV_MAX_NUM; devId++)
    {
        MI_SCL_IMPL_DevRes_t *pstDevRes = &pstModeRes->stDevRes[devId];

        for (chnId = 0; chnId < MI_SCL_USER_CHN_MAX_NUM; chnId++)
        {
            MI_SCL_IMPL_ChnRes_t *pstChnRes = pstDevRes->pstChnRes[chnId];

            if (pstChnRes && pstChnRes->bCreate == TRUE)
            {
                MI_SYS_ChnPort_t stDstChnPort;
                MI_SYS_ChnPort_t stSrcChnPort;

                stDstChnPort.eModId = E_MI_MODULE_ID_SCL;
                stDstChnPort.u32DevId = devId;
                stDstChnPort.u32ChnId = chnId;
                stDstChnPort.u32PortId = 0;
                mi_sys_UnBindChnPort(NULL, &stDstChnPort);

                for (portId = 0; portId < MI_SCL_OUTPUT_PORT_MAX_NUM; portId++)
                {
                    MI_SCL_IMPL_OutputRes_t *pstOutputPortRes = &pstDevRes->pstChnRes[chnId]->stOutputPortRes[portId];

                    if (pstOutputPortRes->bEnable == TRUE)
                    {
                        stSrcChnPort.eModId = E_MI_MODULE_ID_SCL;
                        stSrcChnPort.u32DevId = devId;
                        stSrcChnPort.u32ChnId = chnId;
                        stSrcChnPort.u32PortId = portId;
                        mi_sys_UnBindChnPort(&stSrcChnPort, NULL);
                        MI_SCL_IMPL_DisableOutputPort(devId, chnId, portId);
                    }
                }

                if (pstChnRes->bStart == TRUE)
                {
                    MI_SCL_IMPL_StopChannel(devId, chnId);
                }

                MI_SCL_IMPL_DestroyChannel(devId, chnId, FALSE);
            }
        }

        if (pstDevRes->bCreate == TRUE)
        {
            while (pstDevRes->u32CreateRefCnt)
            {
                if (MI_SCL_IMPL_DestroyDevice(devId) != MI_SUCCESS)
                {
                    break;
                }
            }
        }
    }

    CamOsThreadStop(pstModeRes->hDumptaskThread);
    CamOsTsemDeinit(&pstModeRes->stDumpTask_semlock);
    CamOsMemCacheDestroy(&g_internalCachep);
    ExecFunc(969, MHalVpeSclDeInit(), TRUE);
    MI_SCL_MODPARAM_ModuleDbgDeInit();
    memset(pstModeRes, 0, sizeof(MI_SCL_IMPL_ModuleRes_t));

    DBG_EXIT_OK(974, "");

    return MI_SUCCESS;
}

MI_S32 MI_SCL_IMPL_LockChn(MI_SCL_IMPL_ChnRes_t *pstChnnInfo)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = &g_stSclModRes.stDevRes[pstChnnInfo->devId];

    CamOsRwsemDownWrite(pstDevRes->pstChnnRwMutex[pstChnnInfo->chnId]);

    return MI_SUCCESS;
}

MI_S32 MI_SCL_IMPL_UnLockChn(MI_SCL_IMPL_ChnRes_t *pstChnnInfo)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = &g_stSclModRes.stDevRes[pstChnnInfo->devId];

    CamOsRwsemUpWrite(pstDevRes->pstChnnRwMutex[pstChnnInfo->chnId]);

    return MI_SUCCESS;
}

MI_S32 MI_SCL_IMPL_CreateDevice(MI_SCL_DEV MultiDevId, MI_SCL_DevAttr_t *pstSclDevAttr)
{
    MI_SCL_DEV devId = MultiDevId;
    mi_sys_ModuleDevInfo_t *pstModInfo = NULL;
    MI_SCL_IMPL_DevRes_t *pstDevRes = NULL;
    MI_SCL_IMPL_DevDbgAttr_t *pstDevDbgAttr = NULL;
    MI_S32 s32Ret = MI_SUCCESS;
    MI_SCL_IMPL_ModuleRes_t *pstModRes = &g_stSclModRes;
    MI_U8 u8SrcSelectId = 0;
    MI_U32 u32SubDevNum = 1;
    mi_sys_ModuleDevProcfsOps_t stModuleProcfsOps;

    if (pstSclDevAttr == NULL)
    {
        DBG_ERR(1012, "null pointer err\n");
        return MI_ERR_SCL_NULL_PTR;
    }

    if (MI_SCL_PLATFORM_MultiDevIdSupport(MultiDevId) == FALSE)
    {
        DBG_ERR(1018, "MultiDevId %d not support\n", MultiDevId);
        return MI_ERR_SCL_ILLEGAL_PARAM;
    }

    pstModInfo = CamOsMemAlloc(sizeof(mi_sys_ModuleDevInfo_t));
    if (pstModInfo == NULL)
    {
        DBG_ERR(1032, "Dev%d alloc moduleinfo fail\n", devId);
        return MI_ERR_SCL_NOMEM;
    }

    memset(pstModInfo, 0, sizeof(mi_sys_ModuleDevInfo_t));

    DBG_ENTER(1038, "MultiDevId 0x%x, HWSclUse 0x%x, u32SubDevNum %u\n", MultiDevId, pstSclDevAttr->u32NeedUseHWOutPortMask, u32SubDevNum);

    s32Ret = MI_SCL_CHECK_DevAttr(devId, pstSclDevAttr);
    if (s32Ret != MI_SUCCESS && s32Ret != MI_ERR_SCL_EXIST)
    {
        DBG_ERR(1047, "Dev%d HWPortMask%d Check Fail\n", devId, pstSclDevAttr->u32NeedUseHWOutPortMask);
        s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
        goto exit;
    }

    pstDevRes = &pstModRes->stDevRes[devId];
    pstDevDbgAttr = &pstModRes->pstModuleDbgAttr->stDevDbgAttr[devId];

    if (s32Ret == MI_SUCCESS)
    {
        pstModInfo->eModuleId = E_MI_MODULE_ID_SCL;
        pstModInfo->u32DevId = devId;
        pstModInfo->u32DevInputPortNum = MI_SCL_INPUT_PORT_MAX_NUM;
        pstModInfo->u32DevOutputPortNum = MI_SCL_OUTPUT_PORT_MAX_NUM;
        pstModInfo->u32DevChnNum = MI_SCL_CHN_MAX_NUM;
        pstModInfo->u32DevPassNum = 1;
        pstModInfo->u32ThreadPriority = pstDevDbgAttr->u32threadPriority;
        pstModInfo->u16CpuMaskAffinity = pstDevDbgAttr->u16CpuMaskAffinity;
        pstModInfo->astModuleDevOps.onGetInterBindInputPortPassId = _MI_SCL_IMPL_ModuleonGetInterBindInputPortPassId;
        pstModInfo->astModuleDevOps.onGetInterBindOutputPortPassId = _MI_SCL_IMPL_ModuleonGetInterBindOutputPortPassId;
        pstModInfo->astDevPassOps[0].OnPreProcessInputTask = MI_SCL_PASS_OnPreProcessInputTask;
        pstModInfo->astDevPassOps[0].OnPrepareOutputTaskMetaInfo = MI_SCL_PASS_OnPrepareOutputTaskMetaInfo;
        pstModInfo->astDevPassOps[0].EnqueueInputTask = MI_SCL_PASS_EnqueueInputTask;
        pstModInfo->astDevPassOps[0].BarrierInputTask = MI_SCL_PASS_BarrierInputTask;
        pstModInfo->astDevPassOps[0].CheckInputTaskStatus = MI_SCL_PASS_CheckInputTaskStatus;
        pstModInfo->astDevPassOps[0].DequeueInputTask = MI_SCL_PASS_DequeueInputTask;
        pstModInfo->astDevPassOps[0].CheckOutputTaskStatus = MI_SCL_PASS_CheckOutputTaskStatus;
        pstModInfo->astDevPassOps[0].DequeueOutputTask = MI_SCL_PASS_DequeueOutputTask;
        pstModInfo->astDevPassOps[0].OnGetInputPortBindCapability = _MI_SCL_IMPL_OnGetInputPortBindCapability;
        pstModInfo->astDevPassOps[0].OnGetOutputPortBindCapability = _MI_SCL_IMPL_OnGetOutputPortBindCapability;
        pstModInfo->astDevPassOps[0].OnBindInputPort = MI_SCL_PASS_OnBindInputPort;
        pstModInfo->astDevPassOps[0].OnUnBindInputPortPost = MI_SCL_PASS_OnUnBindInputPort;
        pstModInfo->astDevPassOps[0].OnBindOutputPort = MI_SCL_PASS_OnBindOutputPort;
        pstModInfo->astDevPassOps[0].OnUnBindOutputPortPost = MI_SCL_PASS_OnUnBindOutputPort;
        pstModInfo->astDevPassOps[0].OnGetPassInputPortNum = _MI_SCL_IMPL_OnGetPassInputPortNum;
        pstModInfo->astDevPassOps[0].OnGetPassOutputPortNum = _MI_SCL_IMPL_GetPassOutputPortNum;
        pstModInfo->astDevPassOps[0].RejectCmdq = _MI_SCL_IMPL_RejectCmdq;
        pstModInfo->astDevPassOps[0].OnResetDevPass = MI_SCL_PASS_ResetDevPass;
        pstModInfo->astDevPassOps[0].NeedIndividualWorkThread = _MI_SCL_IMPL_NeedIndividualWorkThread;
        pstModInfo->astModuleDevOps.onConfigSramBuf = _MI_SCL_IMPL_ConfigSramBuf;
        pstModInfo->astModuleDevOps.AllowPreemptionSram = _MI_SCL_IMPL_AllowPreemptionSram;
        pstModInfo->astModuleDevOps.AllowMoveableSram = _MI_SCL_IMPL_AllowMoveableSram;

        if (pstDevDbgAttr->bUseCmdq == TRUE)
        {
            pstModInfo->astDevPassOps[0].force_accept_multi_inputtsk_count = MI_SCL_CHN_MAX_NUM * 4;
        }

        stModuleProcfsOps.OnDumpDevAttr = MI_SCL_DEBUG_OnDumpDevAttr;
        stModuleProcfsOps.OnDumpChannelAttr = MI_SCL_DEBUG_OnDumpChannelAttr;
        stModuleProcfsOps.OnDumpInputPortAttr = MI_SCL_DEBUG_OnDumpInputPortAttr;
        stModuleProcfsOps.OnDumpOutPortAttr = MI_SCL_DEBUG_OnDumpOutPortAttr;
        stModuleProcfsOps.OnExecCmd = MI_SCL_DEBUG_ProcOnExecCmd;
        stModuleProcfsOps.OnHelp = MI_SCL_DEBUG_OnHelp;

        pstDevRes->hMiDev = mi_sys_RegisterDev(pstModInfo, pstDevRes, &stModuleProcfsOps,
                                               MI_SYS_Proc_CommonRealGetSelfDir(MI_DEVICE_GetSelfDir_scl()));
        if (pstDevRes->hMiDev == NULL)
        {
            DBG_ERR(1131, "register dev%d Fail", devId);
            s32Ret = MI_ERR_SCL_NOTREADY;
            goto exit;
        }

        _MI_SCL_IMPL_SetDevInitParam(pstDevRes);
        pstDevRes->u32MultiDevNum = u32SubDevNum;
        pstDevRes->bCreate = TRUE;
        pstDevRes->multiDevId = MultiDevId;
        pstDevRes->mainDevId = devId;
        pstDevRes->devId = devId;
        MI_SCL_PLATFORM_GetDevSrcSelectMask(devId, &pstDevRes->u32SclSrcMask);
        pstDevRes->au32SubDevId[0] = devId;
    }

    pstModRes->u32HaveUsedHWScl |= pstSclDevAttr->u32NeedUseHWOutPortMask;
    pstDevRes->stSclDevAttr.u32NeedUseHWOutPortMask |= pstSclDevAttr->u32NeedUseHWOutPortMask;

    for (u8SrcSelectId = 0; u8SrcSelectId < E_MI_SCL_SRC_FROM_MAX; u8SrcSelectId++)
    {
        MI_U32 u32SrcSelect = 1 << u8SrcSelectId;

        if (u32SrcSelect & pstDevRes->u32SclSrcMask)
        {
            MI_SCL_DRVCFG_RequestEnableIrq(pstDevRes, u8SrcSelectId, _MI_SCL_IMPL_Isr);
        }
    }

    if (bPreInitDone == FALSE)
    {
        if (MI_SCL_IMPL_PreInitImi(devId) == MI_SUCCESS)
        {
            bPreInitDone = TRUE;
        }
    }

    pstDevRes->u32CreateRefCnt++;
    s32Ret = MI_SUCCESS;

    DBG_EXIT_OK(1203, "");

exit:
    CamOsMemRelease(pstModInfo);

    return s32Ret;
}

MI_S32 MI_SCL_IMPL_DestroyDevice(MI_SCL_DEV DevId)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_SCL_IMPL_DevRes_t *pstDevRes = &g_stSclModRes.stDevRes[DevId];
    MI_SCL_IMPL_DevRes_t *pstSubDevRes = NULL;
    MI_U8 u8SrcSelectId = 0;
    MI_SCL_IMPL_ChnRes_t *pstChnRes = NULL;
    MI_SCL_IMPL_ModuleRes_t *pstModRes = &g_stSclModRes;
    MI_U32 u32SubDevIndex = 0, u32MultiDevNum = 0;

    DBG_ENTER(1223, "DevId %d \n", DevId);

    s32Ret = MI_SCL_CHECK_DestroyDev(DevId);
    if (s32Ret == MI_ERR_SCL_EXIST)
    {
        goto exit;
    }

    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(1228, "Dev%d check dev Destroy fail\n", DevId);
        return MI_ERR_SCL_ILLEGAL_PARAM;
    }

    u32MultiDevNum = pstDevRes->u32MultiDevNum;

    pstChnRes = pstModRes->stDevRes[MI_SCL_DEV_RDMA0].pstChnRes[MI_SCL_EXTERN_CHN_START];
    if (pstChnRes)
    {
        _MI_SCL_IMPL_DestroyExternChn(MI_SCL_DEV_RDMA0, MI_SCL_EXTERN_CHN_START);
    }

    pstChnRes = pstModRes->stDevRes[MI_SCL_DEV_RDMA0].pstChnRes[MI_SCL_EXTERN_CHN_START + 1];
    if (pstChnRes)
    {
        _MI_SCL_IMPL_DestroyExternChn(MI_SCL_DEV_RDMA0, MI_SCL_EXTERN_CHN_START + 1);
    }

    pstSubDevRes = &pstModRes->stDevRes[pstDevRes->mainDevId];

    {
        MI_SCL_CHANNEL chnid = 0;

        pstModRes->u32HaveUsedHWScl &= ~pstSubDevRes->stSclDevAttr.u32NeedUseHWOutPortMask;

        if ((1 << pstModRes->u32IFCSclId) & pstSubDevRes->stSclDevAttr.u32NeedUseHWOutPortMask)
        {
            pstModRes->u32IFCSclId = MI_SCL_INVALID_SCL_ID;
        }

        for (u8SrcSelectId = 0; u8SrcSelectId < E_MI_SCL_SRC_FROM_MAX; u8SrcSelectId++)
        {
            MI_U32 u32SrcSelect = 1 << u8SrcSelectId;

            if (u32SrcSelect & pstSubDevRes->u32SclSrcMask)
            {
                MI_SCL_DRVCFG_DisableFreeIrq(pstSubDevRes, u8SrcSelectId);
            }
        }

        for (chnid = 0; chnid < MI_SCL_CHN_MAX_NUM; chnid++)
        {
            if (pstSubDevRes->pstChnnRwMutex[chnid])
            {
                CamOsRwsemDeinit(pstSubDevRes->pstChnnRwMutex[chnid]);
                CamOsMemRelease(pstSubDevRes->pstChnnRwMutex[chnid]);
                pstSubDevRes->pstChnnRwMutex[chnid] = NULL;
            }
        }
    }

    s32Ret = mi_sys_UnRegisterDev(pstDevRes->hMiDev);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(1303, "mi_sys_UnRegisterDev dev%d ret%X\n", DevId, s32Ret);
    }

    for (u32SubDevIndex = 0; u32SubDevIndex < u32MultiDevNum; u32SubDevIndex++)
    {
        memset(&pstModRes->stDevRes[pstDevRes->au32SubDevId[u32SubDevIndex]], 0, sizeof(MI_SCL_IMPL_DevRes_t));
    }

exit:
    DBG_EXIT_OK(1314, "\n");

    return MI_SUCCESS;
}

static inline MI_S32 _MI_SCL_IMPL_AllocChannelMem(MI_SCL_DEV mainDevId, MI_SCL_CHANNEL ChnId)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_SCL_DEV subDevId = g_stSclModRes.stDevRes[mainDevId].mainDevId;
    MI_SCL_IMPL_DevRes_t *pstSubDevRes = &g_stSclModRes.stDevRes[subDevId];
    MI_SCL_IMPL_ChnRes_t *pstSubChnRes = NULL;

    pstSubDevRes->pstChnRes[ChnId] = CamOsMemAlloc(sizeof(MI_SCL_IMPL_ChnRes_t));
    pstSubChnRes = pstSubDevRes->pstChnRes[ChnId];

    if (pstSubChnRes == NULL)
    {
        s32Ret = MI_ERR_SCL_NOMEM;
        goto exit;
    }

    memset(pstSubChnRes, 0, sizeof(MI_SCL_IMPL_ChnRes_t));
    pstSubChnRes->pstSclOutBuffConfig = CamOsMemCacheAlloc(&g_internalCachep);

    if (pstSubChnRes->pstSclOutBuffConfig == NULL)
    {
        s32Ret = MI_ERR_SCL_NOMEM;
        goto exit;
    }

    memset(pstSubChnRes->pstSclOutBuffConfig, 0, sizeof(MHalVpeSclOutputBufferConfig_t));
    pstSubChnRes->devId = subDevId;
    pstSubChnRes->chnId = ChnId;

exit:
    if (pstSubDevRes->pstChnRes[ChnId] == NULL || pstSubChnRes->pstSclOutBuffConfig == NULL)
    {
        DBG_ERR(1360, "dev%d chn%d, Alloc fail\n", subDevId, ChnId);
    }

    return s32Ret;
}

static MI_S32 _MI_SCL_IMPL_FreeChannelMem(MI_SCL_DEV mainDevId, MI_SCL_CHANNEL ChnId)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_SCL_DEV subDevId = g_stSclModRes.stDevRes[mainDevId].mainDevId;
    MI_SCL_IMPL_DevRes_t *pstSubDevRes = &g_stSclModRes.stDevRes[subDevId];

    if (pstSubDevRes->pstChnRes[ChnId])
    {
        if (pstSubDevRes->pstChnRes[ChnId]->pstSclOutBuffConfig)
        {
            CamOsMemCacheFree(&g_internalCachep, pstSubDevRes->pstChnRes[ChnId]->pstSclOutBuffConfig);
            pstSubDevRes->pstChnRes[ChnId]->pstSclOutBuffConfig = NULL;
        }

        CamOsMemRelease(pstSubDevRes->pstChnRes[ChnId]);
        pstSubDevRes->pstChnRes[ChnId] = NULL;
    }

    return s32Ret;
}

MI_S32 MI_SCL_IMPL_CreateChannel(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId, MI_SCL_ChannelAttr_t *pstChnAttr)
{
    MI_SCL_DEV subDevId = 0;
    MI_SCL_IMPL_DevRes_t *pstDevRes = &g_stSclModRes.stDevRes[DevId];
    MI_SCL_IMPL_ChnRes_t *pstChnRes = NULL;
    MI_SCL_IMPL_ChnRes_t *pstSubChnRes = NULL;
    MI_SYS_FrameBufExtraConfig_t stFrameBufExtConfig;
    MI_S32 s32Ret = MI_SUCCESS;

    memset(&stFrameBufExtConfig, 0, sizeof(MI_SYS_FrameBufExtraConfig_t));

    DBG_ENTER(1410, "dev %d, chn%d \n", DevId, ChnId);

    if (MI_SCL_CHECK_ChnAttr(DevId, ChnId, pstChnAttr) != MI_SUCCESS)
    {
        DBG_ERR(1414, "Dev %d chn %d CheckChnAttr Fail \n", DevId, ChnId);
        return MI_ERR_SCL_NOT_SUPPORT;
    }

    s32Ret = _MI_SCL_IMPL_AllocChannelMem(DevId, ChnId);
    if (s32Ret != MI_SUCCESS)
    {
        _MI_SCL_IMPL_FreeChannelMem(DevId, ChnId);
        return s32Ret;
    }

    pstChnRes = pstDevRes->pstChnRes[ChnId];
    MI_SCL_IMPL_LockChn(pstChnRes);

    subDevId = pstDevRes->mainDevId;
    pstSubChnRes = g_stSclModRes.stDevRes[subDevId].pstChnRes[ChnId];

    if (MHalVpeCreateSclInstance(&pstSubChnRes->pSclCtx) == FALSE)
    {
        DBG_ERR(1447, "Chn %d MHalVpeCreateSclInstance Fail.\n", ChnId);
        s32Ret = MI_ERR_SCL_NOMEM;
        goto fail;
    }

    pstSubChnRes->stSclChnAttr = *pstChnAttr;

    s32Ret = _MI_SCL_IMPL_SetChnInitParam(subDevId, ChnId);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(1456, "dev %d,chn %d set chn param err", subDevId, ChnId);
        MHalVpeDestroySclInstance(pstSubChnRes->pSclCtx);
        goto fail;
    }

    if (MI_SCL_CHECK_IsExternChn(DevId, ChnId) == FALSE)
    {
        pstDevRes->u32CreateChnNum++;
    }

    g_stSclModRes.stDevRes[pstDevRes->mainDevId].pstChnRes[ChnId]->bCreate = TRUE;

    stFrameBufExtConfig.u16BufHAlignment = 16;
    stFrameBufExtConfig.u16BufVAlignment = 2;
    stFrameBufExtConfig.u16BufChromaAlignment = 1;
    mi_sys_SetInputPortBufExtConf(pstDevRes->hMiDev, ChnId, 0, 0, &stFrameBufExtConfig);

    DBG_EXIT_OK(1481, "");

    MI_SCL_IMPL_UnLockChn(pstChnRes);

    return s32Ret;

fail:
    MI_SCL_IMPL_UnLockChn(pstChnRes);
    _MI_SCL_IMPL_FreeChannelMem(DevId, ChnId);

    return s32Ret;
}

MI_S32 MI_SCL_IMPL_DestroyChannel(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId, MI_BOOL bForce)
{
    MI_U8 u8PortId = 0;
    MI_SCL_IMPL_DevRes_t *pstDevRes = &g_stSclModRes.stDevRes[DevId];
    MI_SCL_IMPL_ChnRes_t *pstChnRes = NULL;
    MI_SCL_IMPL_ChnRes_t *pstSubChnRes = NULL;

    DBG_ENTER(1504, "Dev %d chnId%d", DevId, ChnId);

    if (MI_SCL_CHECK_DevChnCreate(DevId, ChnId) != MI_SUCCESS)
    {
        DBG_ERR(1508, "Dev%d chn%d err\n", DevId, ChnId);
        return MI_ERR_SCL_INVALID_CHNID;
    }

    pstChnRes = pstDevRes->pstChnRes[ChnId];

    for (u8PortId = 0; u8PortId < MI_SCL_OUTPUT_PORT_MAX_NUM; u8PortId++)
    {
        MI_SCL_IMPL_OutputRes_t *pstPortRes = &pstChnRes->stOutputPortRes[u8PortId];

        if (pstPortRes->bEnable == TRUE)
        {
            if (bForce == TRUE)
            {
                MI_SYS_ChnPort_t stSrcChnPort;

                stSrcChnPort.eModId = E_MI_MODULE_ID_SCL;
                stSrcChnPort.u32DevId = DevId;
                stSrcChnPort.u32ChnId = ChnId;
                stSrcChnPort.u32PortId = u8PortId;
                mi_sys_UnBindChnPort(&stSrcChnPort, NULL);
                MI_SCL_IMPL_DisableOutputPort(DevId, ChnId, u8PortId);
            }
            else
            {
                DBG_WRN(1535, "Dev%d Chn%d port%d not disable \n", DevId, ChnId, u8PortId);
                return MI_ERR_SCL_BUSY;
            }
        }
    }

    if (bForce == TRUE && pstChnRes->bStart == TRUE)
    {
        MI_SCL_IMPL_StopChannel(DevId, ChnId);
    }

    MI_SCL_IMPL_LockChn(pstChnRes);

    for (u8PortId = 0; u8PortId < MI_SCL_OUTPUT_PORT_MAX_NUM; u8PortId++)
    {
        mi_sys_BindChnPort_t *pstBindModeInfo = &pstChnRes->stOutputPortRes[u8PortId].stBindModeInfo;

        if (pstBindModeInfo->eModId > 0 && pstBindModeInfo->eModId < E_MI_MODULE_ID_MAX)
        {
            DBG_ERR(1557, "Dev%d chn%d output%d still bind(%d-%d-%d-%d)\n", DevId, ChnId, u8PortId, pstBindModeInfo->eModId,
                    pstBindModeInfo->u32DevId, pstBindModeInfo->u32ChnId, pstBindModeInfo->u32PortId);

            if (pstChnRes)
            {
                CamOsRwsemUpWrite(pstDevRes->pstChnnRwMutex[ChnId]);
            }

            return MI_ERR_SCL_BUSY;
        }
    }

    pstSubChnRes = g_stSclModRes.stDevRes[pstDevRes->mainDevId].pstChnRes[ChnId];
    MI_SCL_DRVCFG_ChnDetachScl(pstSubChnRes);
    ExecFunc(1572, MHalVpeDestroySclInstance(pstSubChnRes->pSclCtx), TRUE);

    pstChnRes->bCreate = FALSE;
    MI_SCL_IMPL_UnLockChn(pstChnRes);
    _MI_SCL_IMPL_FreeChannelMem(DevId, ChnId);

    if (MI_SCL_CHECK_IsExternChn(DevId, ChnId) == FALSE)
    {
        pstDevRes->u32CreateChnNum--;
    }

    DBG_EXIT_OK(1588, "");

    return MI_SUCCESS;
}

MI_S32 MI_SCL_IMPL_SetChnParam(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId, MI_SCL_ChnParam_t *pstChnParam)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = &g_stSclModRes.stDevRes[DevId];
    MI_SCL_IMPL_ChnRes_t *pstChnRes = NULL;
    MI_S32 s32Ret = MI_SUCCESS;
    MI_SCL_IMPL_ChnRes_t *pstSubChnRes = NULL;
    MI_SCL_DEV subDevId = 0;

    if (pstChnParam == NULL)
    {
        DBG_ERR(1610, "null pointer err\n");
        return MI_ERR_SCL_NULL_PTR;
    }

    DBG_ENTER(1612, "DevId %d, chn%d, rot %d \n", DevId, ChnId, pstChnParam->eRot);

    if (MI_SCL_CHECK_ChnParam(DevId, ChnId, pstChnParam) != MI_SUCCESS)
    {
        DBG_ERR(1616, "Dev%d chn%d CheckChnParam Fail\n", DevId, ChnId);
        return MI_ERR_SCL_NOT_SUPPORT;
    }

    pstChnRes = pstDevRes->pstChnRes[ChnId];
    MI_SCL_IMPL_LockChn(pstChnRes);

    if (pstChnRes->bStart == TRUE)
    {
        DBG_ERR(1627, "dev%d chn%d not stop channel\n", DevId, ChnId);
        s32Ret = MI_ERR_SCL_NOT_SUPPORT;
        goto exit;
    }

    subDevId = pstDevRes->mainDevId;
    pstSubChnRes = g_stSclModRes.stDevRes[subDevId].pstChnRes[ChnId];

    if (pstChnParam->eRot == E_MI_SYS_ROTATE_NONE)
    {
        if (subDevId == MI_SCL_DEV_RDMA1 && pstSubChnRes->eSrcSelect != E_MI_SCL_SRC_FROM_RDMA1)
        {
            MI_SCL_DRVCFG_ChangeMultiChnSrc(pstSubChnRes, pstSubChnRes->stInputPortRes[0].stInputBuffInfo.eCompressMode, pstChnParam->eRot);
        }
    }
    else if (pstChnParam->eRot < E_MI_SYS_ROTATE_NUM)
    {
        if (pstSubChnRes->eSrcSelect != E_MI_SCL_SRC_FROM_RDMA_ROT)
        {
            MI_SCL_DRVCFG_ChangeMultiChnSrc(pstSubChnRes, pstSubChnRes->stInputPortRes[0].stInputBuffInfo.eCompressMode, pstChnParam->eRot);
        }

        pstSubChnRes->stOutputPortRes[0].stOrigOutPutParam.stSCLOutputSize.u16Width =
            MI_SCL_ALIGN_UP(pstSubChnRes->stOutputPortRes[0].stOrigOutPutParam.stSCLOutputSize.u16Width, 2);
        pstSubChnRes->stOutputPortRes[0].stOrigOutPutParam.stSCLOutputSize.u16Height =
            MI_SCL_ALIGN_UP(pstSubChnRes->stOutputPortRes[0].stOrigOutPutParam.stSCLOutputSize.u16Height, 2);
    }

    pstSubChnRes->stSclChnParam = *pstChnParam;

    DBG_EXIT_OK(1666, "");

exit:
    MI_SCL_IMPL_UnLockChn(pstChnRes);

    return s32Ret;
}

MI_S32 MI_SCL_IMPL_GetChnParam(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId, MI_SCL_ChnParam_t *pstChnParam)
{
    MI_SCL_IMPL_ChnRes_t *pstChnRes = NULL;
    MI_S32 s32Ret = MI_SUCCESS;

    if (pstChnParam == NULL)
    {
        DBG_ERR(1679, "null pointer err\n");
        return MI_ERR_SCL_NULL_PTR;
    }

    DBG_ENTER(1681, "Dev %d, chn%d\n", DevId, ChnId);

    if (MI_SCL_CHECK_DevChnCreate(DevId, ChnId) != MI_SUCCESS)
    {
        DBG_ERR(1685, "Dev%d chn%d no create\n", DevId, ChnId);
        return MI_ERR_SCL_NOT_SUPPORT;
    }

    pstChnRes = g_stSclModRes.stDevRes[DevId].pstChnRes[ChnId];
    MI_SCL_IMPL_LockChn(pstChnRes);
    *pstChnParam = pstChnRes->stSclChnParam;
    MI_SCL_IMPL_UnLockChn(pstChnRes);

    DBG_EXIT_OK(1695, "get channel param rot %d \n", pstChnParam->eRot);

    return s32Ret;
}

MI_S32 MI_SCL_IMPL_SetInputPortCrop(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId, MI_SYS_WindowRect_t *pstCropInfo)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = &g_stSclModRes.stDevRes[DevId];
    MI_SCL_IMPL_ChnRes_t *pstChnRes = NULL;
    MI_S32 s32Ret = MI_SUCCESS;
    MI_SCL_IMPL_ChnRes_t *pstSubChnRes = NULL;

    if (pstCropInfo == NULL)
    {
        DBG_ERR(1709, "null pointer err\n");
        return MI_ERR_SCL_NULL_PTR;
    }

    DBG_ENTER(1710, "dev %d, chn %d, inputcrop(%d,%d,%d,%d) \n", DevId, ChnId, pstCropInfo->u16X, pstCropInfo->u16Y, pstCropInfo->u16Width,
              pstCropInfo->u16Height);

    if (MI_SCL_CHECK_DevChnCreate(DevId, ChnId) != MI_SUCCESS)
    {
        DBG_ERR(1715, "Dev%d chn%d no create\n", DevId, ChnId);
        return MI_ERR_SCL_NOT_SUPPORT;
    }

    pstChnRes = pstDevRes->pstChnRes[ChnId];
    MI_SCL_IMPL_LockChn(pstChnRes);

    if (pstCropInfo->u16Width == 0 || pstCropInfo->u16Height == 0)
    {
        pstChnRes->stInputPortRes[0].bSetInputCrop = FALSE;
        goto exit;
    }

    pstSubChnRes = g_stSclModRes.stDevRes[pstDevRes->mainDevId].pstChnRes[ChnId];

    if (MI_SCL_PLATFORM_SupportRdmaCrop(pstSubChnRes->eSrcSelect, pstSubChnRes->stInputPortRes[0].stBindSetting.u32BindMode,
                                        E_MI_SYS_COMPRESS_MODE_NONE)
        != TRUE)
    {
        DBG_ERR(1739, "Dev%d chn%d inbind mode %d no support\n", DevId, ChnId, pstSubChnRes->eSrcSelect);
        s32Ret = MI_ERR_SCL_NOT_SUPPORT;
        goto exit;
    }

    pstSubChnRes->stInputPortRes[0].stOrgInputRect = *pstCropInfo;
    pstSubChnRes->stInputPortRes[0].bSetInputCrop = TRUE;

    DBG_EXIT_OK(1756, "\n");

exit:
    MI_SCL_IMPL_UnLockChn(pstChnRes);

    return s32Ret;
}

MI_S32 MI_SCL_IMPL_GetInputPortCrop(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId, MI_SYS_WindowRect_t *pstCropInfo)
{
    MI_SCL_IMPL_ChnRes_t *pstChnRes = NULL;

    if (pstCropInfo == NULL)
    {
        DBG_ERR(1768, "null pointer err\n");
        return MI_ERR_SCL_NULL_PTR;
    }

    DBG_ENTER(1769, "dev %d, chn %d\n", DevId, ChnId);

    if (MI_SCL_CHECK_DevChnCreate(DevId, ChnId) != MI_SUCCESS)
    {
        DBG_ERR(1773, "Dev%d chn%d no create\n", DevId, ChnId);
        return MI_ERR_SCL_NOT_SUPPORT;
    }

    pstChnRes = g_stSclModRes.stDevRes[DevId].pstChnRes[ChnId];
    MI_SCL_IMPL_LockChn(pstChnRes);

    if (pstChnRes->stInputPortRes[0].stInputRect.u16Width && pstChnRes->stInputPortRes[0].stInputRect.u16Height)
    {
        *pstCropInfo = pstChnRes->stInputPortRes[0].stInputRect;
    }
    else
    {
        *pstCropInfo = pstChnRes->stInputPortRes[0].stOrgInputRect;
    }

    MI_SCL_IMPL_UnLockChn(pstChnRes);

    DBG_EXIT_OK(1791, "get inputcrop(%d,%d,%d,%d)\n", pstCropInfo->u16X, pstCropInfo->u16Y, pstCropInfo->u16Width, pstCropInfo->u16Height);

    return MI_SUCCESS;
}

MI_S32 MI_SCL_IMPL_StartChannel(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId)
{
    MI_SCL_IMPL_ChnRes_t *pstChnRes = NULL;
    MI_SCL_IMPL_DevRes_t *pstDevRes = &g_stSclModRes.stDevRes[DevId];

    DBG_ENTER(1805, "dev %d, chn %d start\n", DevId, ChnId);

    if (MI_SCL_CHECK_DevChnCreate(DevId, ChnId) != MI_SUCCESS)
    {
        DBG_ERR(1809, "Dev%d chn%d no create\n", DevId, ChnId);
        return MI_ERR_SCL_NOT_SUPPORT;
    }

    pstChnRes = pstDevRes->pstChnRes[ChnId];
    MI_SCL_IMPL_LockChn(pstChnRes);

    if (pstChnRes->bStart == FALSE)
    {
        g_stSclModRes.stDevRes[pstDevRes->mainDevId].pstChnRes[ChnId]->bStart = TRUE;

        MI_SCL_BUGON(1827, mi_sys_EnableInputPort(pstDevRes->hMiDev, ChnId, 0, 0) != MI_SUCCESS);
        MI_SCL_BUGON(1828, mi_sys_EnableChannel(pstDevRes->hMiDev, ChnId) != MI_SUCCESS);
        MI_SCL_PASS_SetEnqueueMsg(DevId, ChnId, FALSE);
    }
    else
    {
        DBG_WRN(1834, "Dev%d chn%d have start\n", DevId, ChnId);
    }

    MI_SCL_IMPL_UnLockChn(pstChnRes);

    DBG_EXIT_OK(1839, "\n");

    return MI_SUCCESS;
}

MI_S32 MI_SCL_IMPL_StopChannel(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId)
{
    MI_SCL_IMPL_ChnRes_t *pstChnRes = NULL;
    MI_SCL_IMPL_DevRes_t *pstDevRes = &g_stSclModRes.stDevRes[DevId];
    MI_SCL_IMPL_ChnRes_t *pstSubChnRes = NULL;
    MI_U32 u32SubDevIndex = 0;
    MI_U16 u16RetryCnt = MI_SCL_STOP_RETRY_NUM;

    DBG_ENTER(1855, "dev %d, chn %d stop\n", DevId, ChnId);

    if (MI_SCL_CHECK_DevChnCreate(DevId, ChnId) != MI_SUCCESS)
    {
        DBG_ERR(1859, "Dev%d chn%d no create\n", DevId, ChnId);
        return MI_ERR_SCL_NOT_SUPPORT;
    }

    pstChnRes = pstDevRes->pstChnRes[ChnId];

    if (pstChnRes->bStart == TRUE)
    {
        MI_SCL_IMPL_LockChn(pstChnRes);
        g_stSclModRes.stDevRes[pstDevRes->mainDevId].pstChnRes[ChnId]->bStart = FALSE;
        MI_SCL_IMPL_UnLockChn(pstChnRes);

        if (mi_sys_BlockingDisableInputPort(pstDevRes->hMiDev, ChnId, 0, 0, 1000) != MI_SUCCESS)
        {
            DBG_WRN(1880, "Dev%d chn%d BlockingDisableInPort timeout\n", DevId, ChnId);
        }

        MI_SCL_BUGON(1882, mi_sys_DisableChannel(pstDevRes->hMiDev, ChnId) != MI_SUCCESS);
        MI_SCL_PASS_SetEnqueueMsg(DevId, ChnId, FALSE);

        pstSubChnRes = g_stSclModRes.stDevRes[pstDevRes->mainDevId].pstChnRes[ChnId];

        while (CamOsAtomicRead(&pstSubChnRes->stAtomTask) != 0)
        {
            u16RetryCnt--;

            if (u16RetryCnt == 0)
            {
                DBG_WRN(1901, "dev%d chn%d index%u atom %d\n", DevId, ChnId, u32SubDevIndex, CamOsAtomicRead(&pstSubChnRes->stAtomTask));
                break;
            }

            CamOsMsSleep(20);
        }
    }

    DBG_EXIT_OK(1914, "\n");

    return MI_SUCCESS;
}

MI_S32 MI_SCL_IMPL_SetOutputPortParam(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId, MI_SCL_PORT portId, MI_SCL_OutPortParam_t *pstOutPortParam)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = &g_stSclModRes.stDevRes[DevId];
    MI_SCL_IMPL_ChnRes_t *pstChnRes = NULL;
    MI_SCL_IMPL_OutputRes_t *pstPortRes = NULL;
    MI_S32 s32Ret = MI_SUCCESS;

    if (pstOutPortParam == NULL)
    {
        DBG_ERR(1928, "null pointer err\n");
        return MI_ERR_SCL_NULL_PTR;
    }

    DBG_ENTER(1929,
              "dev %d, chn %d, port%d, croprect(%d,%d,%d,%d), dest(%dx%d), pixel %d, mirror/flip(%d,%d), CompressMode %d\n", DevId, ChnId,
              portId, pstOutPortParam->stSCLOutCropRect.u16X, pstOutPortParam->stSCLOutCropRect.u16Y,
              pstOutPortParam->stSCLOutCropRect.u16Width, pstOutPortParam->stSCLOutCropRect.u16Height, pstOutPortParam->stSCLOutputSize.u16Width,
              pstOutPortParam->stSCLOutputSize.u16Height, pstOutPortParam->ePixelFormat, pstOutPortParam->bMirror, pstOutPortParam->bFlip,
              pstOutPortParam->eCompressMode);

    if (MI_SCL_CHECK_OutputParam(DevId, ChnId, portId, pstOutPortParam) != MI_SUCCESS)
    {
        DBG_ERR(1939, "dev%d chn%d port%d outputparam invaild\n", DevId, ChnId, portId);
        return MI_ERR_SCL_ILLEGAL_PARAM;
    }

    pstChnRes = pstDevRes->pstChnRes[ChnId];
    MI_SCL_IMPL_LockChn(pstChnRes);

    pstPortRes = &g_stSclModRes.stDevRes[pstDevRes->mainDevId].pstChnRes[ChnId]->stOutputPortRes[portId];

    if (pstPortRes->u8SclId >= MI_SCL_HWSCL_MAX_NUM)
    {
        DBG_ERR(1953, "dev%d chn%d port%d bind scl%d err\n", DevId, ChnId, portId, pstPortRes->u8SclId);
        s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
        goto exit;
    }

    pstPortRes->stOrigOutPutParam = *pstOutPortParam;

    if (pstOutPortParam->stSCLOutCropRect.u16Width && pstOutPortParam->stSCLOutCropRect.u16Height)
    {
        pstPortRes->stOrigOutPutParam.stSCLOutCropRect = pstOutPortParam->stSCLOutCropRect;
        pstPortRes->bUserSetOutPortCrop = TRUE;
    }
    else
    {
        pstPortRes->bUserSetOutPortCrop = FALSE;
    }

    pstPortRes->OutputPortId = portId;
    pstPortRes->stOrigOutPutParam.stSCLOutputSize.u16Width = MI_SCL_ALIGN_UP(pstPortRes->stOrigOutPutParam.stSCLOutputSize.u16Width, 2);
    pstPortRes->stOrigOutPutParam.stSCLOutputSize.u16Height = MI_SCL_ALIGN_UP(pstPortRes->stOrigOutPutParam.stSCLOutputSize.u16Height, 2);

    DBG_EXIT_OK(1978, "\n");

    if (pstOutPortParam->eCompressMode == E_MI_SYS_COMPRESS_MODE_IFC)
    {
        MI_SCL_IMPL_ModuleRes_t *pstModRes = &g_stSclModRes;

        pstModRes->u32IFCSclId = pstPortRes->u8SclId;
    }

exit:
    MI_SCL_IMPL_UnLockChn(pstChnRes);

    return s32Ret;
}

MI_S32 MI_SCL_IMPL_GetOutputPortParam(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId, MI_SCL_PORT PortId, MI_SCL_OutPortParam_t *pstOutPortParam)
{
    MI_SCL_IMPL_ChnRes_t *pstChnRes = NULL;
    MI_SCL_IMPL_OutputRes_t *pstPortRes = NULL;
    MI_S32 s32Ret = MI_SUCCESS;

    if (pstOutPortParam == NULL)
    {
        DBG_ERR(1998, "null pointer err\n");
        return MI_ERR_SCL_NULL_PTR;
    }

    DBG_ENTER(1999, "dev %d, chn %d, port%d\n", DevId, ChnId, PortId);

    if (MI_SCL_CHECK_DevChnCreateOutPortSupport(DevId, ChnId, PortId) != MI_SUCCESS)
    {
        DBG_ERR(2003, "Dev%d chn%d port%d no support\n", DevId, ChnId, PortId);
        return MI_ERR_SCL_NOT_SUPPORT;
    }

    pstChnRes = g_stSclModRes.stDevRes[DevId].pstChnRes[ChnId];
    MI_SCL_IMPL_LockChn(pstChnRes);

    pstPortRes = &pstChnRes->stOutputPortRes[PortId];
    *pstOutPortParam = pstPortRes->stOrigOutPutParam;

    if (pstPortRes->bUserSetOutPortCrop == FALSE)
    {
        pstOutPortParam->stSCLOutCropRect = pstPortRes->stOutPutParam.stSCLOutCropRect;
    }

    MI_SCL_IMPL_UnLockChn(pstChnRes);

    DBG_EXIT_OK(2020, "getoutput param croprect(%d,%d,%d,%d), dest(%dx%d), pixel %d, mirror/flip(%d,%d), CompressMode %d\n",
                pstOutPortParam->stSCLOutCropRect.u16X, pstOutPortParam->stSCLOutCropRect.u16Y, pstOutPortParam->stSCLOutCropRect.u16Width,
                pstOutPortParam->stSCLOutCropRect.u16Height, pstOutPortParam->stSCLOutputSize.u16Width,
                pstOutPortParam->stSCLOutputSize.u16Height, pstOutPortParam->ePixelFormat, pstOutPortParam->bMirror, pstOutPortParam->bFlip,
                pstOutPortParam->eCompressMode);

    return s32Ret;
}

MI_S32 MI_SCL_IMPL_EnableOutputPort(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId, MI_SCL_PORT PortId)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = &g_stSclModRes.stDevRes[DevId];
    MI_SCL_IMPL_ChnRes_t *pstChnRes = NULL;
    MI_SCL_IMPL_OutputRes_t *pstPortRes = NULL;
    MI_SYS_FrameBufExtraConfig_t stPortExtAlignCfg;
    MI_S32 s32Ret = MI_SUCCESS;
    MI_SYS_WindowSize_t stOutputBufferWinAlign;

    memset(&stPortExtAlignCfg, 0, sizeof(MI_SYS_FrameBufExtraConfig_t));
    memset(&stOutputBufferWinAlign, 0, sizeof(MI_SYS_WindowSize_t));

    DBG_ENTER(2043, "dev%d, chn%d, port%d Enable\n", DevId, ChnId, PortId);

    if (MI_SCL_CHECK_DevChnCreateOutPortSupport(DevId, ChnId, PortId) != MI_SUCCESS)
    {
        DBG_ERR(2047, "Dev%d chn%d port%d no support\n", DevId, ChnId, PortId);
        return MI_ERR_SCL_NOT_SUPPORT;
    }

    pstChnRes = pstDevRes->pstChnRes[ChnId];
    MI_SCL_IMPL_LockChn(pstChnRes);

    pstPortRes = &pstChnRes->stOutputPortRes[PortId];

    if (pstPortRes->eMhalDmaPortId >= E_MHAL_SCL_PORT_MAX)
    {
        DBG_ERR(2059, "Dev%d chn%d port%d DmaPort %d HwScl %d err\n", DevId, ChnId, PortId, pstPortRes->eMhalDmaPortId,
                pstDevRes->stSclDevAttr.u32NeedUseHWOutPortMask);
        s32Ret = MI_ERR_SCL_INVALID_PORTID;
        goto exit;
    }

    if (pstPortRes->bEnable == FALSE)
    {
        MI_SCL_BUGON(2067, mi_sys_EnableOutputPort(pstDevRes->hMiDev, ChnId, 0, PortId) != MI_SUCCESS);

        pstPortRes = &g_stSclModRes.stDevRes[pstDevRes->mainDevId].pstChnRes[ChnId]->stOutputPortRes[PortId];

        if (MI_SCL_PLATFORM_GetBufferWinAlign(pstPortRes->stBindSetting.u32BindMode, pstPortRes->stOrigOutPutParam.ePixelFormat,
                                              pstPortRes->stOrigOutPutParam.eCompressMode, &stOutputBufferWinAlign)
            != MI_SUCCESS)
        {
            DBG_ERR(2077, "dev%d chn%d Pixel%d Compress%d Get align %d fail\n", DevId, ChnId, pstPortRes->stOrigOutPutParam.ePixelFormat,
                    pstPortRes->stOrigOutPutParam.eCompressMode, stOutputBufferWinAlign.u16Width);
            s32Ret = MI_ERR_SCL_NOT_SUPPORT;
            goto exit;
        }

        pstPortRes->OutputPortId = PortId;
        pstPortRes->bEnable = TRUE;

        stPortExtAlignCfg.u16BufHAlignment = stOutputBufferWinAlign.u16Width;
        stPortExtAlignCfg.u16BufVAlignment = stOutputBufferWinAlign.u16Height;
        stPortExtAlignCfg.u16BufChromaAlignment = 1;
        stPortExtAlignCfg.bClearPadding = FALSE;
        mi_sys_SetOutputPortBufExtConf(pstDevRes->hMiDev, ChnId, 0, PortId, &stPortExtAlignCfg);
    }

    DBG_EXIT_OK(2107, "\n");

exit:
    MI_SCL_IMPL_UnLockChn(pstChnRes);

    return s32Ret;
}

MI_S32 MI_SCL_IMPL_DisableOutputPort(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId, MI_SCL_PORT PortId)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = &g_stSclModRes.stDevRes[DevId];
    MI_SCL_IMPL_ChnRes_t *pstChnRes = NULL;
    MI_SCL_IMPL_OutputRes_t *pstPortRes = NULL;
    MI_S32 s32Ret = MI_SUCCESS;
    MI_SCL_DEV subDevId = 0;

    DBG_ENTER(2123, "dev %d, chn %d, port%d Disable\n", DevId, ChnId, PortId);

    if (MI_SCL_CHECK_DevChnCreateOutPortSupport(DevId, ChnId, PortId) != MI_SUCCESS)
    {
        DBG_ERR(2127, "Dev%d chn%d port%d no support\n", DevId, ChnId, PortId);
        return MI_ERR_SCL_NOT_SUPPORT;
    }

    pstChnRes = pstDevRes->pstChnRes[ChnId];

    if (pstChnRes->stOutputPortRes[PortId].bEnable == FALSE)
    {
        return MI_SUCCESS;
    }

    MI_SCL_IMPL_LockChn(pstChnRes);

    subDevId = pstDevRes->mainDevId;
    pstPortRes = &g_stSclModRes.stDevRes[subDevId].pstChnRes[ChnId]->stOutputPortRes[PortId];
    pstPortRes->bEnable = FALSE;

    if (pstPortRes->stBindSetting.u32BindMode == E_MI_SYS_BIND_TYPE_REALTIME)
    {
        MI_U32 u32SramSize = 0;

        MI_SCL_TRANS_GetSclSramSize(pstPortRes->stOrigOutPutParam.ePixelFormat, pstPortRes->stOrigOutPutParam.stSCLOutputSize.u16Width, 0,
                                    &u32SramSize);

        if (pstDevRes->u32MaxSclSramSize[pstPortRes->u8SclId] == u32SramSize)
        {
            pstDevRes->u32MaxSclSramSize[pstPortRes->u8SclId] = 0;
            MI_SCL_PASS_FindSclJpegSramMaxSize(subDevId, PortId);
        }
    }

    MI_SCL_IMPL_UnLockChn(pstChnRes);

    if (mi_sys_BlockingDisableOutputPort(pstDevRes->hMiDev, ChnId, 0, PortId, 1000) != MI_SUCCESS)
    {
        DBG_WRN(2165, "Dev%d chn%d port%d BlockingDisableOutPort timeout\n", DevId, ChnId, PortId);
    }

    DBG_EXIT_OK(2168, "\n");

    return s32Ret;
}

MI_S32 MI_SCL_IMPL_StretchBuf(MI_SCL_DirectBuf_t *pstSrcBuf, MI_SYS_WindowRect_t *pstSrcCrop, MI_SCL_DirectBuf_t *pstDstBuf,
                              MI_SCL_FilterType_e eFilterType)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (pstSrcBuf == NULL)
    {
        DBG_ERR(2690, "null pointer err\n");
        return MI_ERR_SCL_NULL_PTR;
    }

    if (pstSrcCrop == NULL)
    {
        DBG_ERR(2691, "null pointer err\n");
        return MI_ERR_SCL_NULL_PTR;
    }

    if (pstDstBuf == NULL)
    {
        DBG_ERR(2692, "null pointer err\n");
        return MI_ERR_SCL_NULL_PTR;
    }

    if (MI_SCL_CHECK_AddrValid(pstDstBuf->ePixelFormat, pstDstBuf->phyAddr, 2, TRUE) == FALSE)
    {
        DBG_ERR(2705, "DstAddr %px,addr %llx invalid \n", pstDstBuf, pstDstBuf->phyAddr[0]);
        return MI_ERR_SCL_ILLEGAL_PARAM;
    }

    s32Ret = _MI_SCL_IMPL_StretchBuf(pstSrcBuf, pstSrcCrop, pstDstBuf, eFilterType);

    return s32Ret;
}
