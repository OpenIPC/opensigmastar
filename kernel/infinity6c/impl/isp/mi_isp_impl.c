#include <linux/module.h>
#include <linux/moduleparam.h>
#include <linux/kernel.h>
#include <linux/fs.h>
#include <linux/kmod.h>
#include <linux/string.h>
#include <linux/uaccess.h>
#include <linux/wait.h>
#include <linux/sched.h>

#include "cam_os_wrapper.h"
#include "cam_os_util_list.h"
#include "cam_os_util_hash.h"
#include "cam_os_condition.h"
#include "mi_common_datatype.h"
#include "../../interface/include/internal/kernel/mi_print.h"
#include "../../mhal/include/common/mhal_common.h"
#include "mi_sys_datatype.h"
#include "mi_isp_datatype.h"
#include "../../mhal/include/common/mhal_cmdq.h"
#include "../../mhal/include/vpe/mhal_vpe.h"
#include "../../mhal/include/ispmid/mhal_vpe_isp.h"
#include "../../interface/include/sys/mi_sys_internal_rel.h"
#include "../../interface/include/sys/mi_sys_internal.h"
#include "../../interface/include/isp/mi_isp_internal.h"
#include "mi_isp_impl_datatype.h"
#include "mi_isp_platform.h"
#include "mi_isp_impl.h"
#include "../../mhal/include/sensorif/mhal_sensorif_datatype.h"
#include "mi_vif_datatype.h"
#include "../../interface/include/vif/mi_vif_internal.h"
#include "../../interface/include/sensor/mi_sensor_internal.h"

#define MI_ISP_IMPL_C

#define MI_ISP_MAX_DEVICE_NUM     1
#define MI_ISP_MAX_CHN_NUM        4
#define MI_ISP_MAX_PLANE_NUM      8
#define MI_ISP_MAX_DROP_FENCE_NUM 8
#define MI_ISP_CMDQ_MIN_IDLE_NUM  2420
#define MI_ISP_IQ_API_DATA_SIZE   0x14000

#define DBG_ERR(line, fmt, args...) \
    MI_SYS_Proc_Print(1, 1, "", "\033[1;31m", fmt, IS_PRINT_MATCH_isp, "", "", line, ##args)
#define DBG_WRN(line, fmt, args...) \
    MI_SYS_Proc_Print(2, 2, "", "\033[1;33m", fmt, IS_PRINT_MATCH_isp, "", "", line, ##args)
#define DBG_ENTER(line, fmt, args...) \
    MI_SYS_Proc_Print(3, 8, "", "\033[1;36m", fmt, IS_PRINT_MATCH_isp, "", "", line, ##args)
#define DBG_EXIT_OK(line, fmt, args...) \
    MI_SYS_Proc_Print(3, 9, "", "\033[1;36m", fmt, IS_PRINT_MATCH_isp, "", "", line, ##args)
#define DBG_KMSG(fmt, args...) \
    MI_SYS_Proc_Print(4, 0, KERN_CONT KERN_DEBUG, "\033[1;37m", fmt, IS_PRINT_MATCH_isp, "", "", "", ##args)

#define MI_ISP_DBG(u32Dbglev, mask, line, fmt, args...)               \
    do                                                                \
    {                                                                 \
        if ((u32Dbglev) & (mask))                                     \
        {                                                             \
            DBG_KMSG("[%s]:[%d]" fmt, __FUNCTION__, line, ##args);    \
        }                                                             \
    } while (0)

#define ExecFunc(line, _func_, _ret_, _err_)              \
    do                                                    \
    {                                                     \
        if ((_func_) != (_ret_))                          \
        {                                                 \
            DBG_ERR(line, "exec function failed\n");      \
            s32Ret = _err_;                               \
        }                                                 \
        else                                              \
        {                                                 \
            s32Ret = MI_SUCCESS;                          \
        }                                                 \
    } while (0)

#define MI_ISP_ALIGN_UP(x, a)   (((x) + (a)-1) & ~((a)-1))
#define MI_ISP_ALIGN_DOWN(x, a) ((x) & ~((a)-1))

#define MI_ISP_GET_TIME_US(u64Time)                                           \
    do                                                                        \
    {                                                                         \
        CamOsTimespec_t stTime1;                                              \
        CamOsGetMonotonicTime(&stTime1);                                      \
        (u64Time) = (MI_U64)stTime1.nSec * 1000000 + stTime1.nNanoSec / 1000; \
    } while (0)

#define MI_ISP_TIME_DIFF(a, b) (((a) > (b)) ? ((a) - (b)) : ((b) - (a)))

#define MI_ISP_IMPL_BUGON(line, cond)              \
    do                                             \
    {                                              \
        if (cond)                                  \
        {                                          \
            CamOsPrintf("[%d] BUGON!\n", line);    \
            BUG();                                 \
        }                                          \
    } while (0)

MI_BOOL IS_PRINT_MATCH_isp(int level, const char *file, const char *func);
CamProcEntry_t *MI_DEVICE_GetSelfDir_isp(void);
CamProcEntry_t *MI_SYS_Proc_CommonRealGetSelfDir(CamProcEntry_t *proc_dir_entry);
void MDrv_MIU_SetBW(unsigned short level);

MI_BOOL MI_ISP_PLATFORM_SupportDMA420(MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes);
MI_S32 MI_ISP_TRANS_PixelFormatToBayerBitId(MI_SYS_PixelFormat_e eSysPixelFormat, MI_SYS_BayerId_e *peBayerId,
                                            MI_SYS_DataPrecision_e *peBitMode);
MI_S32 MI_ISP_TRANS_OverlapToOffset(MI_ISP_Overlap_e eOverlap, MI_U32 *pu32Offset);
MI_S32 MI_ISP_TRANS_FuncToPassId(MI_ISP_IMPL_FuncNode_e eFuncNode, MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_PassId_e *pePassId);
MI_S32 MI_ISP_TRANS_SensorBindIdToMhal(MI_ISP_BindSnrId_e eSensorBindId, MHalVpeSensorID_e *peMhalSnrBindId);

MI_ISP_IMPL_PassCommonRes_t *MI_ISP_PASS_GetPassCommonRes(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_PassId_e ePassId);
MI_BOOL MI_ISP_PASS_IsSkip(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_PassId_e ePassId);
MI_S32 MI_ISP_PASS_GetPassOutPortRes(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_PORT portId, MI_ISP_IMPL_PassOutputRes_t **pstPassOutputPortRes);
MI_S32 MI_ISP_PASS_GetSubChnResFromPlaneIndex(MI_ISP_IMPL_ChnRes_t *pstMainDevChnRes, MI_U32 u32PlaneIdx,
                                              MI_ISP_IMPL_SubChnRes_t **pstSubChnRes);
void MI_ISP_PASS_SetEnqueueMsg(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_ISP_IMPL_PassId_e ePassId, MI_BOOL bEnqueue);
MI_S32 MI_ISP_PASS_CalcOutputAllocSize(MI_SYS_WindowRect_t *pstOrgRect, MI_SYS_WindowRect_t *pstDstRect, MI_U32 u32MultiNum,
                                       MI_ISP_IMPL_BufLayout_e eIspBufLayout);

MS_S32 MI_ISP_IMPL_MiSysAlloc(MHAL_ISP_DEV devId, MS_U8 *pu8Name, MS_U32 u32Size, MS_PHYADDR *phyAddr);
MS_S32 MI_ISP_IMPL_MiSysFree(MHAL_ISP_DEV devId, MS_PHYADDR phyAddr);
MS_S32 MI_ISP_IMPL_MiSysFlashCache(void *pVirtAddr, MS_U32 u32Size);
void *MI_ISP_IMPL_MiSysMap(MS_PHYADDR u64PhyAddr, MS_U32 u32Size, MS_BOOL bCache);
void MI_ISP_IMPL_MiSysUnMap(void *pVirtAddr);
MI_S32 MI_ISP_IMPL_LockChn(MI_ISP_IMPL_ChnRes_t *pstChnnInfo);
MI_S32 MI_ISP_IMPL_UnLockChn(MI_ISP_IMPL_ChnRes_t *pstChnnInfo);
static void _MI_ISP_IMPL_FreeZoomTable(MHAL_ISP_DEV DevId, MI_ISP_IMPL_ChnRes_t *pstChnRes);

MI_ISP_IMPL_ModuleRes_t g_stIspModRes;
static CAM_OS_DEFINE_HASHTABLE(g_mi_isp_IqApiParam_buf_hash, 4);
bool g_bMultiCamMode = 0;

module_param(g_bMultiCamMode, bool, 0644);
MODULE_PARM_DESC(g_bMultiCamMode, "dual sensor realtime workmode");

#include "mi_isp_platform.c"
#include "mi_isp_trans.c"
#include "mi_isp_debug.c"
#include "mi_isp_check.c"
#include "mi_isp_drvcfg.c"
#include "mi_isp_pass.c"
#include "mi_isp_modparam.c"

static inline MI_S32 _MI_ISP_IMPL_GetMhalChnId(MI_ISP_DEV DevId, MI_ISP_CHANNEL MiChnId, MI_U32 u32SubChnNum,
                                               MHalVpeSensorID_e eMhalSnrBindId, MI_U32 *pu32MhalChnId)
{
    MI_U32                u32SubChnId   = 0;
    MI_ISP_IMPL_DevRes_t *pstMainDevRes = &g_stIspModRes.stDevRes[DevId];

    if (u32SubChnNum > 1)
    {
        for (u32SubChnId = 0; u32SubChnId < MI_ISP_MAX_CHN_NUM; u32SubChnId++)
        {
            if (pstMainDevRes->stMhalIspChnRes[u32SubChnId].bUsed == FALSE)
            {
                *pu32MhalChnId                                             = u32SubChnId;
                pstMainDevRes->stMhalIspChnRes[u32SubChnId].bUsed          = TRUE;
                pstMainDevRes->stMhalIspChnRes[u32SubChnId].MainChnId      = MiChnId;
                pstMainDevRes->stMhalIspChnRes[u32SubChnId].eMhalSnrBindId = eMhalSnrBindId;
                break;
            }
        }
    }
    else
    {
        *pu32MhalChnId                                         = MiChnId;
        pstMainDevRes->stMhalIspChnRes[MiChnId].bUsed          = TRUE;
        pstMainDevRes->stMhalIspChnRes[MiChnId].MainChnId      = MiChnId;
        pstMainDevRes->stMhalIspChnRes[MiChnId].eMhalSnrBindId = eMhalSnrBindId;
    }

    return MI_SUCCESS;
}

static inline MI_S32 _MI_ISP_IMPL_GetFreeGroupId(MHalVpeIspChGroup_e *peIspChGroup)
{
    MI_S32              s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
    MHalVpeIspChGroup_e i = E_ISP_GROUP_ID0, eIspChGroup = E_ISP_GROUP_NONE;

    for (i = E_ISP_GROUP_ID0; i < E_ISP_GROUP_MAX; i++)
    {
        if (g_stIspModRes.bUseIspChCroup[i] == FALSE)
        {
            g_stIspModRes.bUseIspChCroup[i] = TRUE;
            eIspChGroup                     = i;
            s32Ret                          = MI_SUCCESS;
            break;
        }
    }
    *peIspChGroup = eIspChGroup;

    return s32Ret;
}

static inline MI_S32 _MI_ISP_IMPL_ReleaseGroupId(MHalVpeIspChGroup_e eIspChGroup)
{
    if (eIspChGroup < E_ISP_GROUP_MAX)
    {
        g_stIspModRes.bUseIspChCroup[eIspChGroup] = FALSE;
    }

    return MI_SUCCESS;
}

static inline MI_S32 _MI_ISP_IMPL_SetSubChnSensorId(MI_U8 *pu8SensorIdIndex, MI_U32 u32SensorMask, MHalVpeSensorID_e *peMhalSnrBindId)
{
    MI_U8 u8SensorId = *pu8SensorIdIndex;

    if (u32SensorMask & 0xff)
    {
        do
        {
            u8SensorId++;
            if (u8SensorId >= 8)
            {
                u8SensorId = 0;
            }
        } while (!(u32SensorMask & (1 << u8SensorId)));

        *peMhalSnrBindId  = u8SensorId + E_MHAL_VPE_SENSOR0;
        *pu8SensorIdIndex = u8SensorId;
    }
    else
    {
        *peMhalSnrBindId = E_MHAL_VPE_SENSOR_INVALID;
    }

    return MI_SUCCESS;
}

static inline MI_S32 _MI_ISP_IMPL_MapChnInportToPassPortId(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_PORT InportId,
                                                           MI_ISP_IMPL_PassId_e ePassId, MI_U8 u8PassPortId)
{
    MI_S32 s32Ret = MI_SUCCESS;

    pstChnRes->stInPortRes[InportId].ePassId      = ePassId;
    pstChnRes->stInPortRes[InportId].u8PassPortId = u8PassPortId;

    return s32Ret;
}

static inline MI_S32 _MI_ISP_IMPL_MapChnOutportToPassPortId(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_PORT OutportId, MI_U8 u8PassPortId)
{
    MI_ISP_IMPL_PassId_e ePassId = E_MI_ISP_PRE_PASSID;

    if (OutportId == E_MI_ISP_OUTPUTPORT2_IR)
    {
        MI_ISP_TRANS_FuncToPassId(E_MI_ISP_FUNC_RGBIR, pstChnRes, &ePassId);
    }
    else
    {
        MI_ISP_TRANS_FuncToPassId(E_MI_ISP_FUNC_DMA420, pstChnRes, &ePassId);
    }

    pstChnRes->stOutPortRes[OutportId].ePassId      = ePassId;
    pstChnRes->stOutPortRes[OutportId].u8PassPortId = u8PassPortId;

    return MI_SUCCESS;
}

static inline MI_S32 _MI_ISP_IMPL_CheckChnAllTaskDone(MI_ISP_IMPL_DevRes_t *pstDevRes, MI_ISP_IMPL_ChnRes_t *pstChnRes)
{
    MI_U32                       u32RetryCnt          = 50;
    MI_ISP_IMPL_PassCommonRes_t *pstPrePassCommonRes  = &pstChnRes->stIspPrePassRes.stPassCommonRes;
    MI_ISP_IMPL_PassCommonRes_t *pstUsrPassCommonRes  = &pstChnRes->stIspUserPassRes.stPassCommonRes;
    MI_ISP_IMPL_PassCommonRes_t *pstPostPassCommonRes = &pstChnRes->stIspPostPassRes.stPassCommonRes;

    while (u32RetryCnt)
    {
        MI_BOOL bHavePassNotDone = FALSE;

        if (CamOsAtomicRead(&pstPrePassCommonRes->stAtomTask) != 0)
        {
            bHavePassNotDone = TRUE;
            mi_sys_NotifyWakeupISREvent(pstDevRes->hMiDev, E_MI_ISP_PRE_PASSID);
        }

        if (CamOsAtomicRead(&pstUsrPassCommonRes->stAtomTask) != 0)
        {
            bHavePassNotDone = TRUE;
            mi_sys_NotifyWakeupISREvent(pstDevRes->hMiDev, E_MI_ISP_USER_PASSID);
        }

        if (CamOsAtomicRead(&pstPostPassCommonRes->stAtomTask) != 0)
        {
            bHavePassNotDone = TRUE;
            mi_sys_NotifyWakeupISREvent(pstDevRes->hMiDev, E_MI_ISP_POST_PASSID);
        }

        if (!bHavePassNotDone)
        {
            break;
        }

        CamOsMsSleep(20);
        u32RetryCnt--;
    }

    if (u32RetryCnt == 0)
    {
        DBG_WRN(461, "dev%d, chn%d, try 1s, atom not ==0. pre %d, user %d, post %d\n", pstDevRes->devId, pstChnRes->chnId,
                CamOsAtomicRead(&pstPrePassCommonRes->stAtomTask), CamOsAtomicRead(&pstUsrPassCommonRes->stAtomTask),
                CamOsAtomicRead(&pstPostPassCommonRes->stAtomTask));
    }

    return MI_SUCCESS;
}

static inline MI_S32 _MI_ISP_IMPL_SetChnInitParam(MI_ISP_IMPL_ChnRes_t *pstChnRes)
{
    MI_ISP_PORT                  portId           = 0;
    MI_ISP_CHANNEL               u32IspChnId      = 0;
    MI_ISP_IMPL_PassId_e         ePassId          = E_MI_ISP_PRE_PASSID;
    MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes = NULL;
    MI_ISP_IMPL_DevDbgAttr_t *   pstDevDbgAttr    = &g_stIspModRes.pstModuleDbgAttr->stDevDbgAttr[pstChnRes->devId];

    pstChnRes->u32SkipPass = (1 << E_MI_ISP_USER_PASSID) | (1 << E_MI_ISP_POST_PASSID);
    MI_ISP_TRANS_SegToFuncNodeMaskAndSkipPass(E_MHAL_ISP_SEG_NONE, E_MHAL_ISP_SEG_NONE, E_MI_ISP_CUST_SEG_MODE_NONE, pstChnRes);
    pstChnRes->eLastPass  = E_MI_ISP_PRE_PASSID;
    pstChnRes->eFirstPass = E_MI_ISP_PRE_PASSID;

    if (pstDevDbgAttr->u32ChnDbgLv[0] == pstChnRes->chnId)
    {
        pstPassCommonRes                          = MI_ISP_PASS_GetPassCommonRes(pstChnRes, pstDevDbgAttr->u32ChnDbgLv[1]);
        pstPassCommonRes->stPassDbgInfo.u32Dbglev = pstDevDbgAttr->u32ChnDbgLv[2];
    }

    memset(&pstChnRes->stInPortRes[0], 0, sizeof(MI_ISP_IMPL_PortRes_t));
    _MI_ISP_IMPL_MapChnInportToPassPortId(pstChnRes, 0, pstChnRes->eFirstPass, 0);

    for (portId = 0; portId < E_MI_ISP_OUTPUTPOR_MAXNUM; portId++)
    {
        memset(&pstChnRes->stOutPortRes[portId], 0, sizeof(MI_ISP_IMPL_PortRes_t));
        pstChnRes->stOutPortRes[portId].u8PassPortId = portId;
        _MI_ISP_IMPL_MapChnOutportToPassPortId(pstChnRes, portId, portId);
    }

    for (u32IspChnId = 0; u32IspChnId < pstChnRes->u32TotalMultiChnNum; u32IspChnId++)
    {
        MI_ISP_IMPL_SubChnRes_t *pstSubChnRes = &pstChnRes->stSubChnRes[u32IspChnId];

        pstSubChnRes->stMhalIspInputCfg.ePixelFormat = E_MHAL_PIXEL_FRAME_FORMAT_MAX;
        pstSubChnRes->u32SubChnId                    = u32IspChnId;
    }

    for (ePassId = E_MI_ISP_PRE_PASSID; ePassId < E_MI_ISP_USER_PASSID; ePassId++)
    {
        pstPassCommonRes = MI_ISP_PASS_GetPassCommonRes(pstChnRes, ePassId);
        CamOsAtomicSet(&pstPassCommonRes->stAtomTask, 0);
        pstPassCommonRes->stPassDbgInfo.bDumpPort = 0xff;
        pstPassCommonRes->ePassId                 = ePassId;
        pstPassCommonRes->chnId                   = pstChnRes->chnId;
        pstPassCommonRes->devId                   = pstChnRes->devId;
        pstPassCommonRes->u8InitAtomValue         = 4;

        pstPassCommonRes->stInputPortRes[0].stBindSetting.u32BindMode    = E_MI_SYS_BIND_TYPE_FRAME_BASE;
        pstPassCommonRes->stInputPortRes[0].stBindModeInfo.eModId        = E_MI_MODULE_ID_MAX;
        pstPassCommonRes->stInputPortRes[0].stInputBuffInfo.ePixelFormat = E_MI_SYS_PIXEL_FRAME_FORMAT_MAX;

        for (portId = 0; portId < E_MI_ISP_OUTPUTPOR_MAXNUM; portId++)
        {
            MI_ISP_IMPL_HWOutPortDbgAttr_t *pstHWOutPortDbgAttr = &g_stIspModRes.pstModuleDbgAttr->stHWOutPortDbgAttr[portId];

            pstPassCommonRes->stOutputPortRes[portId].stBindSetting.u32BindMode = (portId == 0) ? 0 : E_MI_SYS_BIND_TYPE_FRAME_BASE;
            pstPassCommonRes->stOutputPortRes[portId].stBindModeInfo.eModId     = E_MI_MODULE_ID_MAX;
            pstPassCommonRes->stOutputPortRes[portId].stPortDebugInfo.bCrcCheck = pstHWOutPortDbgAttr->bCrcCheck;
        }

        {
            MI_ISP_IMPL_ModuleDbglAttr_t *pstModuleDbgAttr = g_stIspModRes.pstModuleDbgAttr;

            pstPassCommonRes->stPassSeg.eFrom      = E_MHAL_ISP_SEG_NONE;
            pstPassCommonRes->stPassSeg.eTo        = E_MHAL_ISP_SEG_NONE;
            pstPassCommonRes->u32NeedDropFrameCnt = pstModuleDbgAttr->u32DefaultDropNum;
        }
    }

    return MI_SUCCESS;
}

static void _MI_ISP_IMPL_Isr(MI_U32 irq, void *data)
{
    MI_ISP_IMPL_DevRes_t *    pstDevRes     = data;
    MI_ISP_IMPL_DevDbgAttr_t *pstDevDbgAttr = &g_stIspModRes.pstModuleDbgAttr->stDevDbgAttr[pstDevRes->devId];
    MI_ISP_IMPL_DevRes_t *    pstMainDevRes = &g_stIspModRes.stDevRes[pstDevRes->mainDevId];
    MHalVpeIspIrqStatus_e     eIrqStatus    = E_MHAL_ISP_IRQ_NONE;
    MI_U8                     u8NodeId      = 0;
    MI_U64                    u64Time       = 0;

    eIrqStatus = MHalVpeIspCheckIrq(pstDevRes->devId, pstDevRes->stIspIsrAttr.u32IrqEnMode);
    MI_ISP_GET_TIME_US(u64Time);
    MI_ISP_DBG(pstDevDbgAttr->u32Dbglev, 4, 587, "dev%d irqstatus %d time %llu\n", pstDevRes->devId, eIrqStatus, u64Time);

    if (eIrqStatus != E_MHAL_ISP_IRQ_NONE)
    {
        MHalVpeIspIrqStatus_e eDropStatus =
            E_MHAL_ISP_IRQ_FRAMEDROP | E_MHAL_ISP_IRQ_RDMAVFC_FAIL | E_MHAL_ISP_IRQ_3DNRVFC_FAIL | E_MHAL_ISP_IRQ_FIFOFULL;
        MHalVpeIspIrqStatus_e eWakeupStatus = E_MHAL_ISP_IRQ_FRAMEDONE | eDropStatus;

        MHalVpeIspClearIrq(pstDevRes->devId, pstDevRes->stIspIsrAttr.u32IrqEnMode);

        if (eIrqStatus & E_MHAL_ISP_IRQ_VSYNC)
        {
            pstDevRes->stIspIsrAttr.u32VsyncCnt++;
        }

        if (eIrqStatus & eDropStatus)
        {
            if (pstDevRes->pstCmdQInf)
            {
                for (u8NodeId = 0; u8NodeId < MI_ISP_MAX_DROP_FENCE_NUM; u8NodeId++)
                {
                    if (pstDevRes->stIspDropFence[u8NodeId].bStatus == FALSE)
                    {
                        MI_U16 u16DropFence = MI_ISP_DRVCFG_ReadFence(pstDevRes->pstCmdQInf);

                        pstDevRes->stIspDropFence[u8NodeId].u16DropFence = u16DropFence;
                        pstDevRes->stIspDropFence[u8NodeId].bStatus      = TRUE;
                        break;
                    }
                }

                if (u8NodeId >= MI_ISP_MAX_DROP_FENCE_NUM)
                {
                    DBG_ERR(621, "drop list Full\n");
                }
            }
            pstDevRes->stIspIsrAttr.u32FrameDropCnt++;
        }

        if (eIrqStatus & E_MHAL_ISP_IRQ_CRC_FAIL)
        {
            pstDevRes->stIspIsrAttr.u32CrcFailCnt++;
        }

        if (eIrqStatus & E_MHAL_ISP_IRQ_RDMAVFC_FAIL)
        {
            pstDevRes->stIspIsrAttr.u32RDMAVFCFailCnt++;
        }

        if (eIrqStatus & E_MHAL_ISP_IRQ_3DNRVFC_FAIL)
        {
            pstDevRes->stIspIsrAttr.u323DNRVFCFailCnt++;
        }

        if (eIrqStatus & E_MHAL_ISP_IRQ_FIFOFULL)
        {
            pstDevRes->stIspIsrAttr.u32FifoFullCnt++;
        }

        if (eIrqStatus & eWakeupStatus)
        {
            pstDevRes->stIspIsrAttr.u32FrameDoneCnt++;
            pstDevRes->stIspIsrAttr.eIspIrqStatus = eIrqStatus;
            MI_ISP_GET_TIME_US(pstDevRes->stIspIsrAttr.u64FrameDoneTime);
            MI_ISP_DBG(pstDevDbgAttr->u32Dbglev, 4, 653, "isr dma done cnt %d,status %d, time %llu \n",
                       pstDevRes->stIspIsrAttr.u32FrameDoneCnt, eIrqStatus, pstDevRes->stIspIsrAttr.u64FrameDoneTime);
            mi_sys_GetCurPts(&pstDevRes->stIspIsrAttr.u64FrameDoneTime);

            if (pstDevRes->pstCmdQInf == NULL)
            {
                wake_up_all(&pstDevRes->stIspNoCmdqWaitDone);
            }

            mi_sys_NotifyWakeupISREvent(pstMainDevRes->hMiDev, E_MI_ISP_PRE_PASSID);
        }
    }
}

static mi_sys_DevPassOpsInfo_t g_astAllPassInfo[1] = {
    {
        .OnPreProcessInputTask             = MI_ISP_PASS_OnPreProcessInputTask,
        .OnPrepareOutputTaskMetaInfo       = MI_ISP_PASS_OnPrepareOutputTaskMetaInfo,
        .EnqueueInputTask                  = MI_ISP_PASS_OnEnqueueInputTask,
        .BarrierInputTask                  = MI_ISP_PASS_OnBarrierInputTask,
        .CheckInputTaskStatus              = MI_ISP_PASS_OnCheckInputTaskStatus,
        .DequeueInputTask                  = MI_ISP_PASS_OnDequeueInputTask,
        .CheckOutputTaskStatus             = MI_ISP_PASS_OnCheckOutputTaskStatus,
        .DequeueOutputTask                 = MI_ISP_PASS_OnDequeueOutputTask,
        .RejectCmdq                        = MI_ISP_PASS_RejectCmdq,
        .CheckPassSkipMode                 = MI_ISP_PASS_PrePassOnCheckPassSkipMode,
        .OnGetInputPortBindCapability      = MI_ISP_PASS_OnGetInputPortBindCapability,
        .OnGetOutputPortBindCapability     = MI_ISP_PASS_OnGetOutputPortBindCapability,
        .OnBindInputPort                   = MI_ISP_PASS_OnBindInputPort,
        .OnUnBindInputPortPost             = MI_ISP_PASS_OnUnBindInputPort,
        .OnBindOutputPort                  = MI_ISP_PASS_OnBindOutputPort,
        .OnUnBindOutputPortPost            = MI_ISP_PASS_OnUnBindOutputPort,
        .OnGetPassInputPortNum             = MI_ISP_PASS_OnGetInputPortNum,
        .OnGetPassOutputPortNum            = MI_ISP_PASS_GetOutputPortNum,
        .OnGetCurPassInnerBindInputPortId  = MI_ISP_PASS_OnGetCurPassInnerBindInputPort,
        .OnGetCurPassInnerBindOutputPortId = MI_ISP_PASS_OnGetCurPassInnerBindOutputPort,
        .OnResetDevPass                    = MI_ISP_PASS_ResetDevPass,
    },
};

MS_S32 MI_ISP_IMPL_MiSysAlloc(MHAL_ISP_DEV devId, MS_U8 *pu8Name, MS_U32 u32Size, MS_PHYADDR *phyAddr)
{
    MI_S32                    s32Ret            = MI_SUCCESS;
    MI_ISP_IMPL_DevRes_t *    pstDevRes         = NULL;
    MI_ISP_IMPL_DevRes_t *    pstMainDevRes     = NULL;
    MI_ISP_IMPL_DevDbgAttr_t *pstDevDbgAttr     = NULL;
    MI_ISP_IMPL_DevDbgAttr_t *pstMainDevDbgAttr = NULL;

    if (devId >= MI_ISP_MAX_DEVICE_NUM)
    {
        DBG_ERR(766, "dev%d max %d err \n", devId, MI_ISP_MAX_DEVICE_NUM);
        return MI_ERR_ISP_ILLEGAL_PARAM;
    }

    pstDevRes         = &g_stIspModRes.stDevRes[devId];
    pstDevDbgAttr     = &g_stIspModRes.pstModuleDbgAttr->stDevDbgAttr[pstDevRes->devId];
    pstMainDevRes     = &g_stIspModRes.stDevRes[pstDevRes->mainDevId];
    pstMainDevDbgAttr = &g_stIspModRes.pstModuleDbgAttr->stDevDbgAttr[pstMainDevRes->devId];
    MI_ISP_IMPL_BUGON(776, phyAddr == NULL);

    s32Ret = mi_sys_PrivateDevChnHeapAlloc(pstMainDevRes->hMiDev, 0, NULL, pu8Name ? pu8Name : (MS_U8 *)"isp-mhal", u32Size, phyAddr, FALSE);

    if (pstDevDbgAttr->bProtectBuff == TRUE && pu8Name != NULL
        && !strcmp((char *)pu8Name, (char *)pstMainDevDbgAttr->s8ProtectBuffName))
    {
        MS_PHYADDR phyprotect = *phyAddr;

        mi_sys_SetMiuProtect(0, 3, pstMainDevDbgAttr->s8IPClientId, (phyprotect + 0x1fff) & 0xffffffffffffe000ULL,
                             (phyprotect + u32Size) & 0xffffffffffffe000ULL, 1);
        pstMainDevDbgAttr->u32ProtectBuffSize = u32Size;
        pstMainDevDbgAttr->phyProtectBuff     = phyprotect;
    }

    return s32Ret;
}

inline MS_S32 MI_ISP_IMPL_MiSysFree(MHAL_ISP_DEV devId, MS_PHYADDR phyAddr)
{
    MS_S32                    s32Ret            = MI_SUCCESS;
    MI_ISP_IMPL_DevRes_t *    pstDevRes         = NULL;
    MI_ISP_IMPL_DevRes_t *    pstMainDevRes     = NULL;
    MI_ISP_IMPL_DevDbgAttr_t *pstMainDevDbgAttr = NULL;

    if (devId >= MI_ISP_MAX_DEVICE_NUM)
    {
        DBG_ERR(815, "dev%d max %d err\n", devId, MI_ISP_MAX_DEVICE_NUM);
        return MI_ERR_ISP_ILLEGAL_PARAM;
    }

    pstDevRes         = &g_stIspModRes.stDevRes[devId];
    pstMainDevRes     = &g_stIspModRes.stDevRes[pstDevRes->mainDevId];
    pstMainDevDbgAttr = &g_stIspModRes.pstModuleDbgAttr->stDevDbgAttr[pstMainDevRes->devId];

    if (pstMainDevDbgAttr->bProtectBuff == TRUE && pstMainDevDbgAttr->phyProtectBuff == phyAddr)
    {
        mi_sys_SetMiuProtect(0, 3, pstMainDevDbgAttr->s8IPClientId, (phyAddr + 0x1fff) & 0xffffffffffffe000ULL,
                             (phyAddr + pstMainDevDbgAttr->u32ProtectBuffSize) & 0xffffffffffffe000ULL, 0);
    }

    s32Ret = mi_sys_PrivateDevChnHeapFree(pstMainDevRes->hMiDev, 0, phyAddr);

    return s32Ret;
}

inline MS_S32 MI_ISP_IMPL_MiSysFlashCache(void *pVirtAddr, MS_U32 u32Size)
{
    MI_ISP_IMPL_BUGON(842, pVirtAddr == NULL);

    return mi_sys_VFlushInvCache(pVirtAddr, u32Size);
}

inline void *MI_ISP_IMPL_MiSysMap(MS_PHYADDR u64PhyAddr, MS_U32 u32Size, MS_BOOL bCache)
{
    return mi_sys_Vmap(u64PhyAddr, u32Size, bCache);
}

inline void MI_ISP_IMPL_MiSysUnMap(void *pVirtAddr)
{
    MI_ISP_IMPL_BUGON(854, pVirtAddr == NULL);

    mi_sys_UnVmap(pVirtAddr);
}

void *_MI_ISP_IMPL_TransIspUserBufToKernel(void *puser, MI_U32 *pu32Size)
{
    MI_ISP_IMPL_IqApiBuffHashEntry_t *pHashEntry = NULL;

    CamOsTsemDown(&g_stIspModRes.stIqApiData_hash_semphore);
    CAM_OS_HASH_FOR_EACH_POSSIBLE(g_mi_isp_IqApiParam_buf_hash, pHashEntry, hentry, (unsigned long)puser)
    {
        if (pHashEntry->user_ptr == puser)
        {
            *pu32Size = PAGE_ALIGN(pHashEntry->u32size);
            CamOsTsemUp(&g_stIspModRes.stIqApiData_hash_semphore);
            return pHashEntry->kern_ptr;
        }
    }
    CamOsTsemUp(&g_stIspModRes.stIqApiData_hash_semphore);

    return NULL;
}

MI_S32 MI_ISP_IMPL_Insmod(void)
{
    static MI_ISP_IMPL_ModuleRes_t *pstModuAttr = &g_stIspModRes;

    memset(pstModuAttr, 0, sizeof(MI_ISP_IMPL_ModuleRes_t));

    return MI_SUCCESS;
}

MI_S32 MI_ISP_IMPL_Init(void)
{
    MI_ISP_DEV               devId = 0;
    MI_U32                   i     = 0;
    CamOsThreadAttrb_t       stDumpTaskThreadAttr;
    MI_ISP_IMPL_ModuleRes_t *pstModuAttr = &g_stIspModRes;

    memset(&stDumpTaskThreadAttr, 0, sizeof(CamOsThreadAttrb_t));
    DBG_ENTER(897, "");

    if (pstModuAttr->u32InitCnt++ > 0)
    {
        DBG_WRN(903, "Already Initialized\n");
        return MI_SUCCESS;
    }

    pstModuAttr->u32ChipRevision = CamOsChipRevision();
    pstModuAttr->eCurrChipIdx    = mi_sys_GetPlatFormIdx();
    CamOsPrintf("chipidx %d, revision %d \n", pstModuAttr->eCurrChipIdx, pstModuAttr->u32ChipRevision);

    for (devId = 0; devId < MI_ISP_MAX_DEVICE_NUM; devId++)
    {
        MI_ISP_IMPL_DevRes_t *pstIspDevRes = &pstModuAttr->stDevRes[devId];

        for (i = 0; i < 2; i++)
        {
            if (pstIspDevRes->stCallBackListHead[i].stCBListHead.pNext == NULL
                || pstIspDevRes->stCallBackListHead[i].stCBListHead.pPrev == NULL)
            {
                CAM_OS_INIT_LIST_HEAD(&pstIspDevRes->stCallBackListHead[i].stCBListHead);
            }
        }
    }

    CamOsTsemInit(&pstModuAttr->stIqApiData_hash_semphore, 1);
    CamOsTsemInit(&pstModuAttr->stDumpTask_semlock, 1);
    stDumpTaskThreadAttr.szName     = "Isp_DumpTaskThread";
    stDumpTaskThreadAttr.nPriority  = 30;
    stDumpTaskThreadAttr.nStackSize = 2048;
    if (CamOsThreadCreate(&pstModuAttr->hDumptaskThread, &stDumpTaskThreadAttr, (void *)MI_ISP_DEBUG_DumpTaskThread, NULL) != CAM_OS_OK)
    {
        DBG_ERR(935, "create dumptask Thread Fail.\n");
    }

    MI_ISP_MODPARAM_Init();
    MDrv_MIU_SetBW(1);
    CamOsPrintf("setbw level1 \n");
    DBG_EXIT_OK(951, "");

    return MI_SUCCESS;
}

static inline void _MI_ISP_IMPL_FreeIQDataBuffAll(void)
{
    MI_ISP_IMPL_IqApiBuffHashEntry_t *pHashEntry = NULL;
    struct CamOsHListNode_t *         n          = NULL;
    MI_U32                            u32Index   = 0;

    CamOsTsemDown(&g_stIspModRes.stIqApiData_hash_semphore);
    for (u32Index = 0; u32Index < CAM_OS_HASH_SIZE(g_mi_isp_IqApiParam_buf_hash); u32Index++)
    {
        CAM_OS_HLIST_FOR_EACH_ENTRY_SAFE(pHashEntry, n, &g_mi_isp_IqApiParam_buf_hash[u32Index], hentry)
        {
            if (pHashEntry->user_ptr != NULL)
            {
                mi_sys_UnVmap(pHashEntry->kern_ptr);
                mi_sys_Munmap(pHashEntry->user_ptr, pHashEntry->u32size);
                mi_sys_MMA_Free(pHashEntry->phyaddr);
                pHashEntry->user_ptr = NULL;
                pHashEntry->kern_ptr = NULL;
                CAM_OS_HASH_DEL(&pHashEntry->hentry);
                CamOsMemRelease(pHashEntry);
            }
        }
    }
    CamOsTsemUp(&g_stIspModRes.stIqApiData_hash_semphore);
}

MI_S32 MI_ISP_IMPL_DeInit(void)
{
    MI_ISP_DEV               devId         = 0;
    MI_ISP_CHANNEL           chnId         = 0;
    MI_ISP_PORT              portId        = 0;
    MI_U32                   u32NoRestSize = 0;
    MI_ISP_IMPL_ModuleRes_t *pstModeRes    = &g_stIspModRes;

    DBG_ENTER(992, "");

    if (pstModeRes->u32InitCnt == 0)
    {
        DBG_ERR(996, "already DeInit\n");
        return MI_SUCCESS;
    }

    if (--pstModeRes->u32InitCnt != 0)
    {
        DBG_WRN(1002, "have another bin connect not Deinit\n");
        return MI_SUCCESS;
    }

    for (devId = 0; devId < MI_ISP_MAX_DEVICE_NUM; devId++)
    {
        MI_ISP_IMPL_DevRes_t *pstDevRes = &pstModeRes->stDevRes[devId];

        for (chnId = 0; chnId < MI_ISP_MAX_CHN_NUM; chnId++)
        {
            if (g_stIspModRes.stDevRes[pstDevRes->devId].pstChnRes[chnId] != NULL
                && g_stIspModRes.stDevRes[pstDevRes->devId].pstChnRes[chnId]->bCreate == TRUE)
            {
                MI_ISP_IMPL_ChnRes_t *pstChnRes = pstDevRes->pstChnRes[chnId];
                MI_SYS_ChnPort_t      stDstChnPort;
                MI_SYS_ChnPort_t      stSrcChnPort;

                stDstChnPort.eModId    = E_MI_MODULE_ID_ISP;
                stDstChnPort.u32DevId  = devId;
                stDstChnPort.u32ChnId  = chnId;
                stDstChnPort.u32PortId = 0;
                mi_sys_UnBindChnPort(NULL, &stDstChnPort);

                for (portId = 0; portId < E_MI_ISP_OUTPUTPOR_MAXNUM; portId++)
                {
                    MI_ISP_IMPL_PassOutputRes_t *pstOutputPortRes = NULL;

                    MI_ISP_PASS_GetPassOutPortRes(pstChnRes, portId, &pstOutputPortRes);
                    if (pstOutputPortRes->bEnable == TRUE)
                    {
                        stSrcChnPort.eModId    = E_MI_MODULE_ID_ISP;
                        stSrcChnPort.u32DevId  = devId;
                        stSrcChnPort.u32ChnId  = chnId;
                        stSrcChnPort.u32PortId = portId;
                        mi_sys_UnBindChnPort(&stSrcChnPort, NULL);
                        MI_ISP_IMPL_DisableOutputPort(devId, chnId, portId);
                    }
                }

                if (pstChnRes->bStart == TRUE)
                {
                    MI_ISP_IMPL_StopChannel(devId, chnId);
                }
                MI_ISP_IMPL_DestroyChannel(devId, chnId, FALSE);
            }
        }

        if (pstDevRes->bCreate == TRUE)
        {
            while (pstDevRes->u32CreateRefCnt)
            {
                MI_ISP_IMPL_DestoryDevice(devId);
            }
        }
    }

    CamOsThreadStop(pstModeRes->hDumptaskThread);
    CamOsTsemDeinit(&pstModeRes->stDumpTask_semlock);
    MI_ISP_MODPARAM_ModuleDbgDeInit();
    _MI_ISP_IMPL_FreeIQDataBuffAll();

    u32NoRestSize = sizeof(pstModeRes->stDevRes);
    memset((MI_U8 *)pstModeRes + u32NoRestSize, 0, sizeof(MI_ISP_IMPL_ModuleRes_t) - u32NoRestSize);
    MDrv_MIU_SetBW(0);
    CamOsPrintf("setbw level0 \n");
    DBG_EXIT_OK(1069, "");

    return MI_SUCCESS;
}

MI_S32 MI_ISP_IMPL_CreateDevice(MI_ISP_DEV MultiDevId, MI_ISP_DevAttr_t *pstDevAttr)
{
    mi_sys_ModuleDevInfo_t *    pstModInfo    = NULL;
    MI_ISP_IMPL_DevRes_t *      pstDevRes     = NULL;
    MI_ISP_IMPL_DevDbgAttr_t *  pstDevDbgAttr = NULL;
    MI_ISP_IMPL_DevRes_t *      pstSubDevRes  = NULL;
    MI_S32                      s32Ret = MI_SUCCESS, s32PassId = 0;
    MI_ISP_CHANNEL              chnId = 0;
    MI_ISP_DEV                  devId = 0, subDevID = 0;
    MI_U32                      u32SubDevNum = 1, u32SubDevIndex = 0;
    mi_sys_ModuleDevProcfsOps_t stModuleProcfsOps;

    if (pstDevAttr == NULL)
    {
        DBG_ERR(1090, "null pointer err\n");
        return MI_ERR_ISP_NULL_PTR;
    }

    if (!MI_ISP_PLATFORM_MultiDevIdSupport(MultiDevId))
    {
        s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
        DBG_ERR(1095, "MultiDevId %d not support \n", MultiDevId);
        return s32Ret;
    }

    devId      = MultiDevId;
    pstModInfo = CamOsMemAlloc(sizeof(mi_sys_ModuleDevInfo_t));
    if (pstModInfo == NULL)
    {
        DBG_ERR(1109, "DEV %d, alloc fail \n", devId);
        return MI_ERR_ISP_NOMEM;
    }
    memset(pstModInfo, 0, sizeof(mi_sys_ModuleDevInfo_t));

    s32Ret = MI_ISP_CHECK_DevAttr(devId, pstDevAttr);
    if (s32Ret != MI_SUCCESS && s32Ret != MI_ERR_ISP_EXIST)
    {
        s32Ret = MI_ERR_ISP_NOT_SUPPORT;
        DBG_ERR(1119, "devId %d, no support \n", devId);
        goto EXIT;
    }

    DBG_ENTER(1123, "Dev 0x%x, Device stitch mask %d \n", MultiDevId, pstDevAttr->u32DevStitchMask);
    pstDevRes     = &g_stIspModRes.stDevRes[devId];
    pstDevDbgAttr = &g_stIspModRes.pstModuleDbgAttr->stDevDbgAttr[devId];

    if (s32Ret == MI_SUCCESS)
    {
        pstModInfo->eModuleId          = E_MI_MODULE_ID_ISP;
        pstModInfo->u32DevId           = devId;
        pstModInfo->u32DevInputPortNum = 1;
        pstModInfo->u32DevOutputPortNum = E_MI_ISP_OUTPUTPOR_MAXNUM;
        pstModInfo->u32DevChnNum       = MI_ISP_MAX_CHN_NUM;
        pstModInfo->u32DevPassNum      = CAM_OS_ARRAY_SIZE(g_astAllPassInfo);
        pstModInfo->u32ThreadPriority  = pstDevDbgAttr->u32threadPriority;
        pstModInfo->u16CpuMaskAffinity = pstDevDbgAttr->u16CpuMaskAffinity;
        pstModInfo->astModuleDevOps.onGetInterBindInputPortPassId  = MI_ISP_PASS_ModuleonGetInterBindInputPortPassId;
        pstModInfo->astModuleDevOps.onGetInterBindOutputPortPassId = MI_ISP_PASS_ModuleonGetInterBindOutputPortPassId;

        memcpy(pstModInfo->astDevPassOps, g_astAllPassInfo, sizeof(g_astAllPassInfo));
        for (s32PassId = 0; s32PassId < CAM_OS_ARRAY_SIZE(g_astAllPassInfo); s32PassId++)
        {
            pstModInfo->astDevPassOps[s32PassId].force_accept_multi_inputtsk_count = 16;
        }

        memset(&stModuleProcfsOps, 0, sizeof(mi_sys_ModuleDevProcfsOps_t));
        stModuleProcfsOps.OnDumpDevAttr       = MI_ISP_DEBUG_OnDumpDevAttr;
        stModuleProcfsOps.OnDumpChannelAttr   = MI_ISP_DEBUG_OnDumpChannelAttr;
        stModuleProcfsOps.OnDumpInputPortAttr = MI_ISP_DEBUG_OnDumpInputPortAttr;
        stModuleProcfsOps.OnDumpOutPortAttr   = MI_ISP_DEBUG_OnDumpOutPortAttr;
        stModuleProcfsOps.OnExecCmd           = MI_ISP_DEBUG_ProcOnExecCmd;
        stModuleProcfsOps.OnHelp              = MI_ISP_DEBUG_OnHelp;

        pstDevRes->hMiDev = mi_sys_RegisterDev(pstModInfo, pstDevRes, &stModuleProcfsOps,
                                               MI_SYS_Proc_CommonRealGetSelfDir(MI_DEVICE_GetSelfDir_isp()));
        if (pstDevRes->hMiDev == NULL)
        {
            DBG_ERR(1185, "Fail to register dev[%d].", devId);
            s32Ret = MI_ERR_ISP_NOTREADY;
            goto EXIT;
        }

        for (u32SubDevIndex = 0; u32SubDevIndex < u32SubDevNum; u32SubDevIndex++)
        {
            subDevID     = devId + u32SubDevIndex;
            pstSubDevRes = &g_stIspModRes.stDevRes[subDevID];

            if (MI_ISP_DRVCFG_Init(subDevID) != MI_SUCCESS)
            {
                DBG_ERR(1199, "Dev %d MI_ISP_DRVCFG_Init fail\n", subDevID);
                s32Ret = MI_ERR_ISP_NOTREADY;
                goto UNREGISTER;
            }

            if (MI_ISP_DRVCFG_RequestEnableIrq(subDevID, (CamOsIrqHandler)_MI_ISP_IMPL_Isr) != MI_SUCCESS)
            {
                DBG_ERR(1206, "Dev %d, request enableirq fail \n", subDevID);
                s32Ret = MI_ERR_ISP_NOTREADY;
                goto UNREGISTER;
            }

            CamOsConditionInit(&pstSubDevRes->stIspNoCmdqWaitDone);
            for (chnId = 0; chnId < MI_ISP_MAX_CHN_NUM; chnId++)
            {
                pstSubDevRes->pstIspChnnRwMutex[chnId] = CamOsMemAlloc(sizeof(CamOsRwsem_t));
                if (pstSubDevRes->pstIspChnnRwMutex[chnId] == NULL)
                {
                    DBG_ERR(1217, "dev %d chnid %d, Alloc fail\n", subDevID, chnId);
                    s32Ret = MI_ERR_ISP_NOMEM;
                    goto UNREGISTER;
                }
                CamOsRwsemInit(pstSubDevRes->pstIspChnnRwMutex[chnId]);
            }

            pstSubDevRes->bCreate                = TRUE;
            pstSubDevRes->devId                  = subDevID;
            pstSubDevRes->mainDevId              = devId;
            pstDevRes->u32MultiDevNum            = u32SubDevNum;
            pstDevRes->au32SubDevId[u32SubDevIndex] = subDevID;
        }

        pstDevRes->stIspDevAttr.u32DevStitchMask = pstDevAttr->u32DevStitchMask;
        for (chnId = 0; chnId < MI_ISP_MAX_CHN_NUM; chnId++)
        {
            CamOsTsemInit(&pstDevRes->stSetIqApiData[chnId].stIspApiDataMutex, 1);
            CamOsTsemInit(&pstDevRes->stGetIqApiData[chnId].stIspApiDataMutex, 1);
        }
    }

    CamOsAtomicSet(&pstDevRes->stDevAtom, 0);
    pstDevRes->u32CreateRefCnt++;
    s32Ret = MI_SUCCESS;
    DBG_EXIT_OK(1254, "");
    goto EXIT;

UNREGISTER:
    if (pstDevRes->stIspIsrAttr.bEnIrq)
    {
        MI_ISP_DRVCFG_DisableFreeIrq(devId);
    }
    MI_ISP_DRVCFG_DeInit(devId);
    mi_sys_UnRegisterDev(pstDevRes->hMiDev);
    pstDevRes->hMiDev = NULL;
    for (chnId = 0; chnId < MI_ISP_MAX_CHN_NUM; chnId++)
    {
        if (pstDevRes->pstIspChnnRwMutex[chnId])
        {
            CamOsRwsemDeinit(pstDevRes->pstIspChnnRwMutex[chnId]);
            CamOsMemRelease(pstDevRes->pstIspChnnRwMutex[chnId]);
            pstDevRes->pstIspChnnRwMutex[chnId] = NULL;
        }
    }

EXIT:
    CamOsMemRelease(pstModInfo);
    return s32Ret;
}

MI_S32 MI_ISP_IMPL_DestoryDevice(MI_ISP_DEV devId)
{
    MI_ISP_IMPL_DevRes_t *pstDevRes      = NULL;
    MI_ISP_IMPL_DevRes_t *pstSubDevRes   = NULL;
    MI_S32                s32Ret         = MI_SUCCESS;
    MI_U32                u32NoRestSize  = 0;
    MI_ISP_CHANNEL        chnId          = 0;
    MI_U32                u32SubDevIndex = 0;

    DBG_ENTER(1273, "Dev%d, Destroy\n", devId);

    if (MI_ISP_CHECK_DestroyDev(devId) != MI_SUCCESS)
    {
        DBG_WRN(1277, "devId %d,  MI_ISP_CHECK_DestroyDev err\n", devId);
        s32Ret = MI_ERR_ISP_NOT_SUPPORT;
        goto EXIT;
    }

    pstDevRes = &g_stIspModRes.stDevRes[devId];
    pstDevRes->u32CreateRefCnt--;
    if (pstDevRes->u32CreateRefCnt)
    {
        CamOsPrintf("MI_ISP Dev%d refcnt %d not destroy\n", devId, pstDevRes->u32CreateRefCnt);
        goto EXIT;
    }

    if (pstDevRes->bCreate == FALSE)
    {
        DBG_ENTER(1292, "MI_ISP Dev%d have destroy\n", devId);
        goto EXIT;
    }

    pstSubDevRes = pstDevRes;
    if (MI_ISP_DRVCFG_DisableFreeIrq(pstSubDevRes->devId) != MI_SUCCESS)
    {
        DBG_ERR(1300, "devId %d disableFree irq fail \n", pstSubDevRes->devId);
        s32Ret = MI_ERR_ISP_NOT_SUPPORT;
        goto EXIT;
    }

    if (MI_ISP_DRVCFG_DeInit(pstSubDevRes->devId) != MI_SUCCESS)
    {
        DBG_ERR(1307, "Dev %d, MI_ISP_DRVCFG_DeInit err \n", pstSubDevRes->devId);
        s32Ret = MI_ERR_ISP_NOT_SUPPORT;
        goto EXIT;
    }

    if (mi_sys_UnRegisterDev(pstDevRes->hMiDev) != MI_SUCCESS)
    {
        DBG_ERR(1319, "mi_sys_UnRegisterDev %d %X\n", devId, s32Ret);
        s32Ret = MI_ERR_ISP_NOT_SUPPORT;
        goto EXIT;
    }

    for (chnId = 0; chnId < MI_ISP_MAX_CHN_NUM; chnId++)
    {
        if (pstDevRes->stSetIqApiData[chnId].pvirIQApiData)
        {
            CamOsTsemDeinit(&pstDevRes->stSetIqApiData[chnId].stIspApiDataMutex);
            CamOsMemRelease(pstDevRes->stSetIqApiData[chnId].pvirIQApiData);
            pstDevRes->stSetIqApiData[chnId].pvirIQApiData = NULL;
        }

        if (pstDevRes->stGetIqApiData[chnId].pvirIQApiData)
        {
            CamOsTsemDeinit(&pstDevRes->stGetIqApiData[chnId].stIspApiDataMutex);
            CamOsMemRelease(pstDevRes->stGetIqApiData[chnId].pvirIQApiData);
            pstDevRes->stGetIqApiData[chnId].pvirIQApiData = NULL;
        }

        if (pstDevRes->pstIspChnnRwMutex[chnId])
        {
            CamOsRwsemDeinit(pstDevRes->pstIspChnnRwMutex[chnId]);
            CamOsMemRelease(pstDevRes->pstIspChnnRwMutex[chnId]);
            pstDevRes->pstIspChnnRwMutex[chnId] = NULL;
        }
    }

    for (u32SubDevIndex = 0; u32SubDevIndex < MI_ISP_MAX_DEVICE_NUM; u32SubDevIndex++)
    {
        pstSubDevRes  = &g_stIspModRes.stDevRes[devId + u32SubDevIndex];
        u32NoRestSize = sizeof(pstSubDevRes->stCallBackListHead);
        memset((MI_U8 *)pstSubDevRes + u32NoRestSize, 0, sizeof(MI_ISP_IMPL_DevRes_t) - u32NoRestSize);
    }

EXIT:
    return s32Ret;
}

MI_S32 MI_ISP_IMPL_GetSubChnId(MI_ISP_DEV DevId, MI_ISP_CHANNEL MainChnId, MI_ISP_BindSnrId_e eSensorBindId, MI_U32 *pu32SubChnId)
{
    MI_S32                s32Ret         = MI_ERR_ISP_ILLEGAL_PARAM;
    MI_U32                u32SubChnId    = 0;
    MHalVpeSensorID_e     eMhalSnrBindId = E_MHAL_VPE_SENSOR_INVALID;
    MI_ISP_IMPL_DevRes_t *pstMainDevRes  = NULL;

    DBG_ENTER(1366, "isp devId %d, MainChnid %d, SensorBindId %d, pSubChnId %px\n", DevId, MainChnId, eSensorBindId, pu32SubChnId);

    if (MI_ISP_CHECK_SubDevChnCreate(DevId, MainChnId) != MI_SUCCESS)
    {
        DBG_ERR(1371, "Dev%d chn%d not create\n", DevId, MainChnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    if (MI_ISP_TRANS_SensorBindIdToMhal(eSensorBindId, &eMhalSnrBindId) != MI_SUCCESS)
    {
        DBG_ERR(1378, "Trans SensorBindId %d To Mhal Fail\n", eSensorBindId);
        return MI_ERR_ISP_ILLEGAL_PARAM;
    }

    pstMainDevRes = &g_stIspModRes.stDevRes[DevId];
    for (u32SubChnId = 0; u32SubChnId < MI_ISP_MAX_CHN_NUM; u32SubChnId++)
    {
        if (pstMainDevRes->stMhalIspChnRes[u32SubChnId].bUsed == TRUE && pstMainDevRes->stMhalIspChnRes[u32SubChnId].MainChnId == MainChnId
            && pstMainDevRes->stMhalIspChnRes[u32SubChnId].eMhalSnrBindId == eMhalSnrBindId)
        {
            *pu32SubChnId = u32SubChnId;
            DBG_EXIT_OK(1391, "MainChnid %d, SensorBindId %d, SubChnId %d\n", MainChnId, eSensorBindId, u32SubChnId);
            return MI_SUCCESS;
        }
    }

    DBG_WRN(1398, "MainChnid %d, SensorBindId %d no find SubChnId\n", MainChnId, eSensorBindId);

    return s32Ret;
}

static inline MI_S32 _MI_ISP_IMPL_AllocChannelMem(MI_ISP_DEV mainDevId, MI_ISP_CHANNEL chnId)
{
    MI_S32                s32Ret         = MI_SUCCESS;
    MI_ISP_DEV            subDevId       = 0;
    MI_ISP_IMPL_DevRes_t *pstDevRes      = &g_stIspModRes.stDevRes[mainDevId];
    MI_ISP_IMPL_DevRes_t *pstSubDevRes   = NULL;
    MI_ISP_IMPL_ChnRes_t *pstSubChnRes   = NULL;
    MI_U32                u32SubDevIndex = 0;

    for (u32SubDevIndex = 0; u32SubDevIndex < MI_ISP_MAX_DEVICE_NUM; u32SubDevIndex++)
    {
        pstSubDevRes                   = &g_stIspModRes.stDevRes[mainDevId + u32SubDevIndex];
        subDevId                       = pstDevRes->devId;
        pstSubDevRes->pstChnRes[chnId] = CamOsMemAlloc(sizeof(MI_ISP_IMPL_ChnRes_t));
        pstSubChnRes                   = pstSubDevRes->pstChnRes[chnId];
        if (pstSubChnRes == NULL)
        {
            DBG_ERR(1424, "dev %d chnid %d, Alloc fail\n", subDevId, chnId);
            s32Ret = MI_ERR_ISP_NOMEM;
            break;
        }

        memset(pstSubChnRes, 0, sizeof(MI_ISP_IMPL_ChnRes_t));
        pstSubChnRes->devId = subDevId;
        pstSubChnRes->chnId = chnId;
    }

    return s32Ret;
}

static MI_S32 _MI_ISP_IMPL_FreeChannelMem(MI_ISP_DEV mainDevId, MI_ISP_CHANNEL chnId)
{
    MI_S32                s32Ret         = MI_SUCCESS;
    MI_ISP_IMPL_DevRes_t *pstDevRes      = &g_stIspModRes.stDevRes[mainDevId];
    MI_ISP_IMPL_DevRes_t *pstSubDevRes   = NULL;
    MI_U32                u32SubDevIndex = 0;

    for (u32SubDevIndex = 0; u32SubDevIndex < MI_ISP_MAX_DEVICE_NUM; u32SubDevIndex++)
    {
        pstSubDevRes = pstDevRes + u32SubDevIndex;
        if (pstSubDevRes->pstChnRes[chnId])
        {
            memset(pstSubDevRes->pstChnRes[chnId], 0, sizeof(MI_ISP_IMPL_ChnRes_t));
            CamOsMemRelease(pstSubDevRes->pstChnRes[chnId]);
            pstSubDevRes->pstChnRes[chnId] = NULL;
        }
    }

    return s32Ret;
}

MI_S32 MI_ISP_IMPL_LockChn(MI_ISP_IMPL_ChnRes_t *pstChnnInfo)
{
    MI_ISP_IMPL_DevRes_t *pstDevRes = &g_stIspModRes.stDevRes[pstChnnInfo->devId];

    CamOsRwsemDownWrite(pstDevRes->pstIspChnnRwMutex[pstChnnInfo->chnId]);

    return MI_SUCCESS;
}

MI_S32 MI_ISP_IMPL_UnLockChn(MI_ISP_IMPL_ChnRes_t *pstChnnInfo)
{
    MI_ISP_IMPL_DevRes_t *pstDevRes = &g_stIspModRes.stDevRes[pstChnnInfo->devId];

    CamOsRwsemUpWrite(pstDevRes->pstIspChnnRwMutex[pstChnnInfo->chnId]);

    return MI_SUCCESS;
}

MI_S32 MI_ISP_IMPL_CreateChannel(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_ISP_ChannelAttr_t *pstChAttr)
{
    MI_ISP_DEV                   u32MhalDevId    = 0;
    MI_U8                        u8SensorId      = 8;
    MI_ISP_IMPL_DevRes_t *       pstDevRes       = NULL;
    MI_ISP_IMPL_ChnRes_t *       pstMainChnRes   = NULL;
    MI_S32                       s32Ret          = MI_SUCCESS;
    MI_SYS_FrameBufExtraConfig_t stIspInputAlign;
    MI_U32                       u32SensorBindId = 0;
    MI_ISP_IMPL_DevRes_t *       pstSubDevRes    = NULL;
    MI_ISP_IMPL_ChnRes_t *       pstSubDevChnRes = NULL;
    MI_ISP_IMPL_SubChnRes_t *    pstSubChnRes    = NULL;
    MI_U32                       u32SubDevIndex  = 0;
    MI_U32                       u32PlaneIndex   = 0;
    MHalVpeIspChGroup_e          eIspChGroup     = E_ISP_GROUP_NONE;

    if (pstChAttr == NULL)
    {
        DBG_ERR(1497, "null pointer err\n");
        return MI_ERR_ISP_NULL_PTR;
    }

    DBG_ENTER(1499, "Dev%d, chn%d, sensorbindid %d, sync3a %d, ispinit version %d, size %d \n", devId, chnId, pstChAttr->u32SensorBindId,
              pstChAttr->u32Sync3AType, pstChAttr->stIspCustIqParam.stVersion.u32Revision, pstChAttr->stIspCustIqParam.stVersion.u32Size);

    s32Ret = MI_ISP_CHECK_ChnAttr(devId, chnId, pstChAttr);
    if (s32Ret != MI_SUCCESS)
    {
        if (s32Ret != MI_ERR_ISP_EXIST)
        {
            DBG_ERR(1507, "Dev %d, chn %d, check chnattr fail \n", devId, chnId);
            return MI_ERR_ISP_NOT_SUPPORT;
        }
        DBG_EXIT_OK(1514, "");
        return MI_SUCCESS;
    }

    pstDevRes = &g_stIspModRes.stDevRes[devId];
    s32Ret    = _MI_ISP_IMPL_AllocChannelMem(devId, chnId);
    if (s32Ret != MI_SUCCESS)
    {
        _MI_ISP_IMPL_FreeChannelMem(devId, chnId);
        return s32Ret;
    }

    pstMainChnRes = pstDevRes->pstChnRes[chnId];
    MI_ISP_IMPL_LockChn(pstMainChnRes);
    CamOsPrintf("chn%d, sub channel num %d \n", chnId, pstMainChnRes->u32MultidevTotalPlanenum);
    MI_ISP_TRANS_FindSnrFlagAndId(pstChAttr->u32SensorBindId, &u32SensorBindId, &pstMainChnRes->u32SnrFlag);
    MI_ISP_PASS_AllotPlaneIndex(pstDevRes, chnId, u32SensorBindId);

    if (MI_ISP_CHECK_IsMultiPlane(pstMainChnRes->u32MultidevTotalPlanenum))
    {
        if (_MI_ISP_IMPL_GetFreeGroupId(&eIspChGroup) != MI_SUCCESS)
        {
            DBG_ERR(1541, "Dev%d chn%d, plane num %d, eIspChGroup %d, not enough use \n", devId, chnId,
                    pstMainChnRes->u32MultidevTotalPlanenum, eIspChGroup);
            s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
            goto EXIT;
        }
    }

    CamOsPrintf("isp chn%d, multi channel num %d \n", chnId, pstMainChnRes->u32TotalMultiChnNum);
    for (u32PlaneIndex = 0; u32PlaneIndex < pstMainChnRes->u32MultidevTotalPlanenum; u32PlaneIndex++)
    {
        MI_U32 u32MhalChnId = 0;

        pstSubDevRes                 = &g_stIspModRes.stDevRes[devId];
        pstSubDevChnRes              = pstSubDevRes->pstChnRes[chnId];
        pstSubDevChnRes->eIspChGroup = eIspChGroup;

        if (MI_ISP_PASS_GetSubChnResFromPlaneIndex(pstMainChnRes, u32PlaneIndex, &pstSubChnRes) != MI_SUCCESS)
        {
            DBG_ERR(1559, "dev %u, chn %u u32PlaneIndex %u,  FindSucChnResFromPlaneIndex failed\n", devId, chnId, u32PlaneIndex);
            s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
            goto EXIT;
        }

        u32MhalDevId = pstSubDevRes->devId;
        _MI_ISP_IMPL_SetSubChnSensorId(&u8SensorId, u32SensorBindId, &pstSubChnRes->eSensorBindId);
        _MI_ISP_IMPL_GetMhalChnId(pstSubDevRes->devId, chnId, pstSubDevChnRes->u32TotalMultiChnNum, pstSubChnRes->eSensorBindId,
                                  &u32MhalChnId);

        if (MI_ISP_DRVCFG_CreateInstance(u32MhalDevId, u32MhalChnId, pstChAttr, pstSubChnRes, pstSubDevChnRes) != MI_SUCCESS)
        {
            DBG_ERR(1578, "Dev %d, chn %d CreateMhalInstance fail \n", u32MhalDevId, u32MhalChnId);
            pstSubDevRes->stMhalIspChnRes[u32MhalChnId].bUsed = FALSE;
            s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
            goto EXIT;
        }

        pstSubChnRes->u32MhalDevId  = u32MhalDevId;
        pstSubChnRes->u32MhalChnId  = u32MhalChnId;
        pstSubChnRes->u32PlaneIndex = u32PlaneIndex;
    }

    for (u32SubDevIndex = 0; u32SubDevIndex < MI_ISP_MAX_DEVICE_NUM; u32SubDevIndex++)
    {
        pstSubDevRes    = &g_stIspModRes.stDevRes[devId + u32SubDevIndex];
        pstSubDevChnRes = pstSubDevRes->pstChnRes[chnId];
        memcpy(&pstSubDevChnRes->stIspChnAttr, pstChAttr, sizeof(MI_ISP_ChannelAttr_t));
        pstSubDevRes->u8CreateChnlNum++;
        pstSubDevChnRes->bCreate = TRUE;
        _MI_ISP_IMPL_SetChnInitParam(pstSubDevChnRes);
    }

    memset(&stIspInputAlign, 0, sizeof(MI_SYS_FrameBufExtraConfig_t));
    MI_ISP_PLATFORM_GetStrideAlign(E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420, E_MI_SYS_COMPRESS_MODE_NONE,
                                   &stIspInputAlign.u16BufHAlignment);
    stIspInputAlign.u16BufVAlignment      = 2;
    stIspInputAlign.bClearPadding         = FALSE;
    stIspInputAlign.u16BufChromaAlignment = 1;
    mi_sys_SetInputPortBufExtConf(pstDevRes->hMiDev, chnId, E_MI_ISP_PRE_PASSID, 0, &stIspInputAlign);
    DBG_EXIT_OK(1606, "");

EXIT:
    if (s32Ret != MI_SUCCESS)
    {
        while (u32PlaneIndex > 0)
        {
            u32PlaneIndex--;
            MI_ISP_PASS_GetSubChnResFromPlaneIndex(pstMainChnRes, u32PlaneIndex, &pstSubChnRes);
            MI_ISP_DRVCFG_DestroyInstance(pstSubChnRes->pIspCtx);
            pstDevRes->stMhalIspChnRes[pstSubChnRes->u32MhalChnId].bUsed = FALSE;
        }
        _MI_ISP_IMPL_ReleaseGroupId(eIspChGroup);
    }
    MI_ISP_IMPL_UnLockChn(pstMainChnRes);
    if (s32Ret != MI_SUCCESS)
    {
        _MI_ISP_IMPL_FreeChannelMem(devId, chnId);
    }
    return s32Ret;
}

MI_S32 MI_ISP_IMPL_DestroyChannel(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_BOOL bForce)
{
    MI_ISP_IMPL_DevRes_t *pstDevRes       = NULL;
    MI_ISP_IMPL_ChnRes_t *pstMainChnRes   = NULL;
    MI_S32                s32Ret          = MI_SUCCESS;
    MI_ISP_IMPL_DevRes_t *pstSubDevRes    = NULL;
    MI_ISP_IMPL_ChnRes_t *pstSubDevChnRes = NULL;
    MI_U32                u32SubDevIndex  = 0;
    MI_U32                u32PlaneIndex   = 0;
    MI_ISP_PORT           u32PortId       = 0;

    DBG_ENTER(1632, "dev %d, chn %d destroy \n", devId, chnId);

    if (MI_ISP_CHECK_DevChnCreate(devId, chnId) != MI_SUCCESS)
    {
        DBG_ERR(1636, "Dev %d, chn %d, not create \n", devId, chnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    pstDevRes     = &g_stIspModRes.stDevRes[devId];
    pstMainChnRes = pstDevRes->pstChnRes[chnId];

    if (bForce == TRUE)
    {
        MI_SYS_ChnPort_t stSrcChnPort;

        for (u32PortId = 0; u32PortId < E_MI_ISP_OUTPUTPOR_MAXNUM; u32PortId++)
        {
            if (pstMainChnRes->stOutPortRes[u32PortId].bEnable == TRUE)
            {
                stSrcChnPort.eModId    = E_MI_MODULE_ID_ISP;
                stSrcChnPort.u32DevId  = devId;
                stSrcChnPort.u32ChnId  = chnId;
                stSrcChnPort.u32PortId = u32PortId;
                mi_sys_UnBindChnPort(&stSrcChnPort, NULL);
                MI_ISP_IMPL_DisableOutputPort(devId, chnId, u32PortId);
            }
        }

        if (pstMainChnRes->bStart == TRUE)
        {
            MI_ISP_IMPL_StopChannel(devId, chnId);
        }
    }

    MI_ISP_IMPL_LockChn(pstMainChnRes);
    if (pstMainChnRes->bStart == TRUE)
    {
        DBG_ERR(1670, "dev %d chnid %d bstart %d,Please Stop Channel First\n", devId, chnId, pstMainChnRes->bStart);
        s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
        goto EXIT;
    }

    if (MI_ISP_CHECK_AllOutputUnbind(pstMainChnRes) != MI_SUCCESS)
    {
        DBG_ERR(1677, "Dev %d, chn %d, not unbind output, please unbind output first \n", devId, chnId);
        s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
        goto EXIT;
    }

    if (MI_ISP_CHECK_IsMultiPlane(pstMainChnRes->u32MultidevTotalPlanenum))
    {
        _MI_ISP_IMPL_ReleaseGroupId(pstMainChnRes->eIspChGroup);
    }

    for (u32PlaneIndex = 0; u32PlaneIndex < pstMainChnRes->u32MultidevTotalPlanenum; u32PlaneIndex++)
    {
        MI_ISP_IMPL_DevRes_t *   pstSubDevRes = &g_stIspModRes.stDevRes[devId];
        MI_ISP_IMPL_SubChnRes_t *pstSubChnRes = NULL;

        MI_ISP_PASS_GetSubChnResFromPlaneIndex(pstMainChnRes, u32PlaneIndex, &pstSubChnRes);
        MI_ISP_DRVCFG_DestroyInstance(pstSubChnRes->pIspCtx);
        pstSubDevRes->stMhalIspChnRes[pstSubChnRes->u32MhalChnId].bUsed = FALSE;
    }

    for (u32SubDevIndex = 0; u32SubDevIndex < MI_ISP_MAX_DEVICE_NUM; u32SubDevIndex++)
    {
        pstSubDevRes    = &g_stIspModRes.stDevRes[devId + u32SubDevIndex];
        pstSubDevChnRes = pstSubDevRes->pstChnRes[chnId];
        _MI_ISP_IMPL_FreeZoomTable(devId, pstSubDevChnRes);
        memset(pstSubDevChnRes, 0, sizeof(MI_ISP_IMPL_ChnRes_t));
        CamOsMemRelease(pstSubDevChnRes);
        pstSubDevRes->pstChnRes[chnId] = NULL;
        pstSubDevRes->u8CreateChnlNum--;
    }
    DBG_EXIT_OK(1732, "");

EXIT:
    CamOsRwsemUpWrite(pstDevRes->pstIspChnnRwMutex[chnId]);
    return s32Ret;
}

MI_S32 MI_ISP_IMPL_SetInputPortCrop(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_SYS_WindowRect_t *pstCropInfo)
{
    MI_ISP_IMPL_ChnRes_t *       pstMainChnRes       = NULL;
    MI_S32                       s32Ret              = MI_SUCCESS;
    MI_U32                       u32PassId           = 0;
    MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes    = NULL;
    MI_ISP_IMPL_PassInputRes_t * pstPassInputPortRes = NULL;

    if (pstCropInfo == NULL)
    {
        DBG_ERR(1748, "null pointer err\n");
        return MI_ERR_ISP_NULL_PTR;
    }

    DBG_ENTER(1749, "dev %d, chn %d, inputcrop(%d,%d,%d,%d) \n", devId, chnId, pstCropInfo->u16X, pstCropInfo->u16Y, pstCropInfo->u16Width,
              pstCropInfo->u16Height);

    if (MI_ISP_CHECK_DevChnCreate(devId, chnId) != MI_SUCCESS)
    {
        DBG_ERR(1754, "Dev %d, chn %d, not create \n", devId, chnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    pstMainChnRes = g_stIspModRes.stDevRes[devId].pstChnRes[chnId];
    MI_ISP_IMPL_LockChn(pstMainChnRes);

    if (pstCropInfo->u16Width && pstCropInfo->u16Height)
    {
        if (MI_ISP_TRANS_FuncToPassId(E_MI_ISP_FUNC_RDMA, pstMainChnRes, &u32PassId) != MI_SUCCESS)
        {
            DBG_ERR(1767, "Dev %d, chn %d, no support input crop", devId, chnId);
        }

        pstPassCommonRes = MI_ISP_PASS_GetPassCommonRes(pstMainChnRes, u32PassId);
        if (!MI_ISP_PLATFORM_SupportInputCrop(pstPassCommonRes))
        {
            DBG_ERR(1774, "input crop use passid %d, but pass segfunc is %d, not support input crop \n", u32PassId,
                    pstPassCommonRes->u32PassSegFuncMask);
            s32Ret = MI_ERR_ISP_NOT_SUPPORT;
            goto EXIT;
        }

        pstPassInputPortRes                           = &pstPassCommonRes->stInputPortRes[0];
        pstPassInputPortRes->stOrgInputRect.u16X      = MI_ISP_ALIGN_UP(pstCropInfo->u16X, 2);
        pstPassInputPortRes->stOrgInputRect.u16Y      = MI_ISP_ALIGN_UP(pstCropInfo->u16Y, 2);
        pstPassInputPortRes->stOrgInputRect.u16Width  = MI_ISP_ALIGN_DOWN(pstCropInfo->u16Width, 2);
        pstPassInputPortRes->stOrgInputRect.u16Height = MI_ISP_ALIGN_DOWN(pstCropInfo->u16Height, 2);
        pstPassInputPortRes->bUserSetInputCrop        = TRUE;
    }
    else if (pstCropInfo->u16Width == 0 && pstCropInfo->u16Height == 0)
    {
        CamOsPrintf("Dev%d, chn%d, crop(%d,%d,%d %d), internal adaptation \n", devId, chnId, pstCropInfo->u16X, pstCropInfo->u16Y,
                    pstCropInfo->u16Width, pstCropInfo->u16Height);
    }
    else
    {
        DBG_ERR(1792, "Dev%d, chn%d, crop(%d,%d,%d %d), invalid size \n", devId, chnId, pstCropInfo->u16X, pstCropInfo->u16Y,
                pstCropInfo->u16Width, pstCropInfo->u16Height);
        s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
        goto EXIT;
    }
    DBG_EXIT_OK(1798, "\n");

EXIT:
    MI_ISP_IMPL_UnLockChn(pstMainChnRes);
    return s32Ret;
}

MI_S32 MI_ISP_IMPL_GetInputPortCrop(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_SYS_WindowRect_t *pstCropInfo)
{
    MI_ISP_IMPL_ChnRes_t *       pstMainChnRes    = NULL;
    MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes = NULL;
    MI_S32                       s32Ret           = MI_SUCCESS;

    if (pstCropInfo == NULL)
    {
        DBG_ERR(1813, "null pointer err\n");
        return MI_ERR_ISP_NULL_PTR;
    }

    DBG_ENTER(1814, "dev %d, chn %d\n", devId, chnId);

    if (MI_ISP_CHECK_DevChnCreate(devId, chnId) != MI_SUCCESS)
    {
        DBG_ERR(1818, "Dev %d, chn %d, not create \n", devId, chnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    pstMainChnRes = g_stIspModRes.stDevRes[devId].pstChnRes[chnId];
    MI_ISP_IMPL_LockChn(pstMainChnRes);
    pstPassCommonRes = &pstMainChnRes->stIspPrePassRes.stPassCommonRes;
    *pstCropInfo     = pstPassCommonRes->stInputPortRes[0].stOrgInputRect;
    MI_ISP_IMPL_UnLockChn(pstMainChnRes);

    DBG_EXIT_OK(1835, "get inputcrop(%d,%d,%d,%d)\n", pstCropInfo->u16X, pstCropInfo->u16Y, pstCropInfo->u16Width, pstCropInfo->u16Height);

    return s32Ret;
}

MI_S32 MI_ISP_IMPL_SetChnParam(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_ISP_ChnParam_t *pstChnParam)
{
    MI_S32                   s32Ret        = MI_SUCCESS;
    MI_ISP_IMPL_ChnRes_t *   pstMainChnRes = NULL;
    MI_ISP_IMPL_SubChnRes_t *pstSubChnRes  = NULL;
    MI_U32                   u32PlaneIndex = 0;

    if (pstChnParam == NULL)
    {
        DBG_ERR(1850, "null pointer err\n");
        return MI_ERR_ISP_NULL_PTR;
    }

    DBG_ENTER(1851, "dev %d, chn %d, hdr %d, 3dnr %d, mirror %d, flip %d, rot %d, bY2b %d\n", devId, chnId, pstChnParam->eHDRType,
              pstChnParam->e3DNRLevel, pstChnParam->bMirror, pstChnParam->bFlip, pstChnParam->eRot, pstChnParam->bY2bEnable);

    if (MI_ISP_CHECK_DevChnCreate(devId, chnId) != MI_SUCCESS)
    {
        DBG_ERR(1857, "Dev %d, chn %d, not create \n", devId, chnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    if (MI_ISP_CHECK_ChnParamValid(devId, chnId, pstChnParam) != MI_SUCCESS)
    {
        DBG_ERR(1864, "dev %d chnid %d, param invaild\n", devId, chnId);
        return MI_ERR_ISP_ILLEGAL_PARAM;
    }

    pstMainChnRes = g_stIspModRes.stDevRes[devId].pstChnRes[chnId];
    MI_ISP_IMPL_LockChn(pstMainChnRes);
    if (pstMainChnRes->bStart == TRUE)
    {
        DBG_ERR(1874, "dev %d chnid %d, need stopchannel before SetChnParm \n", devId, chnId);
        s32Ret = MI_ERR_ISP_NOT_SUPPORT;
        goto EXIT;
    }

    for (u32PlaneIndex = 0; u32PlaneIndex < pstMainChnRes->u32MultidevTotalPlanenum; u32PlaneIndex++)
    {
        MHalVpeIspRotationType_e eMhalIspRotType = E_MHAL_ISP_ROTATION_Off;

        MI_ISP_PASS_GetSubChnResFromPlaneIndex(pstMainChnRes, u32PlaneIndex, &pstSubChnRes);
        MI_ISP_TRANS_RotToMhalType(pstChnParam, &eMhalIspRotType);

        if ((pstSubChnRes->stMhalIspInputCfg.u323DNRLevel != 0 && pstChnParam->e3DNRLevel == E_MI_ISP_3DNR_LEVEL_OFF)
            || (pstSubChnRes->stMhalIspRotCfg.enRotType != E_MHAL_ISP_ROTATION_Off && eMhalIspRotType == E_MHAL_ISP_ROTATION_Off))
        {
            pstSubChnRes->stMhalIspRotCfg.enRotType = E_MHAL_ISP_ROTATION_Off;
            MHalVpeIspRotationConfig(pstSubChnRes->pIspCtx, &pstSubChnRes->stMhalIspRotCfg);
            pstSubChnRes->stMhalIspInputCfg.u323DNRLevel = pstChnParam->e3DNRLevel;
            ExecFunc(1913, MHalVpeIspInputConfig(pstSubChnRes->pIspCtx, &pstSubChnRes->stMhalIspInputCfg), TRUE, MI_ERR_ISP_ILLEGAL_PARAM);
        }
        pstSubChnRes->stOrgIspChnParam = *pstChnParam;
    }
    DBG_EXIT_OK(1918, "\n");

EXIT:
    MI_ISP_IMPL_UnLockChn(pstMainChnRes);
    return s32Ret;
}

MI_S32 MI_ISP_IMPL_GetChnParam(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_ISP_ChnParam_t *pstChnParam)
{
    MI_S32                   s32Ret        = MI_SUCCESS;
    MI_ISP_IMPL_ChnRes_t *   pstMainChnRes = NULL;
    MI_ISP_IMPL_SubChnRes_t *pstSubChnRes  = NULL;

    if (pstChnParam == NULL)
    {
        DBG_ERR(1932, "null pointer err\n");
        return MI_ERR_ISP_NULL_PTR;
    }

    DBG_ENTER(1933, "dev %d, chn %d\n", devId, chnId);

    if (MI_ISP_CHECK_DevChnCreate(devId, chnId) != MI_SUCCESS)
    {
        DBG_ERR(1937, "Dev %d, chn %d, not create \n", devId, chnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    pstMainChnRes = g_stIspModRes.stDevRes[devId].pstChnRes[chnId];
    MI_ISP_IMPL_LockChn(pstMainChnRes);
    pstSubChnRes = &pstMainChnRes->stSubChnRes[0];
    *pstChnParam = pstSubChnRes->stOrgIspChnParam;
    MI_ISP_IMPL_UnLockChn(pstMainChnRes);

    DBG_EXIT_OK(1949, "get chnparam hdr %d, 3dnr %d, mirror %d, flip %d, rot %d\n", pstChnParam->eHDRType, pstChnParam->e3DNRLevel,
                pstChnParam->bMirror, pstChnParam->bFlip, pstChnParam->eRot);

    return s32Ret;
}

MI_S32 MI_ISP_IMPL_SetSubChnParam(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_ISP_SUB_CHANNEL subChnId, MI_ISP_ChnParam_t *pstChnParam)
{
    MI_S32                   s32Ret        = MI_SUCCESS;
    MI_ISP_IMPL_ChnRes_t *   pstMainChnRes = NULL;
    MI_ISP_IMPL_SubChnRes_t *pstSubChnRes  = NULL;

    if (pstChnParam == NULL)
    {
        DBG_ERR(1963, "null pointer err\n");
        return MI_ERR_ISP_NULL_PTR;
    }

    DBG_ENTER(1964, "dev %d, chn %d, subChn %u, hdr %d, 3dnr %d, mirror %d, flip %d, rot %d, bY2b %d\n", devId, chnId, subChnId,
              pstChnParam->eHDRType, pstChnParam->e3DNRLevel, pstChnParam->bMirror, pstChnParam->bFlip, pstChnParam->eRot,
              pstChnParam->bY2bEnable);

    if (MI_ISP_CHECK_SubDevChnCreate(devId, chnId) != MI_SUCCESS)
    {
        DBG_ERR(1970, "Dev %d, chn %d, not create \n", devId, chnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    if (MI_ISP_CHECK_ChnParamValid(devId, chnId, pstChnParam) != MI_SUCCESS)
    {
        DBG_ERR(1977, "dev %d chnid %d, param invaild\n", devId, chnId);
        return MI_ERR_ISP_ILLEGAL_PARAM;
    }

    pstMainChnRes = g_stIspModRes.stDevRes[devId].pstChnRes[chnId];
    MI_ISP_IMPL_LockChn(pstMainChnRes);
    if (pstMainChnRes->bStart == TRUE)
    {
        DBG_ERR(1987, "dev %d chnid %d, need stopchannel before SetChnParm \n", devId, chnId);
        s32Ret = MI_ERR_ISP_NOT_SUPPORT;
        goto EXIT;
    }

    if (subChnId >= pstMainChnRes->u32TotalMultiChnNum)
    {
        DBG_WRN(1994, "dev %d chnid %d, subChnId %u, sub channel not invaild\n", devId, chnId, subChnId);
        s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
        goto EXIT;
    }

    pstSubChnRes                   = &pstMainChnRes->stSubChnRes[subChnId];
    pstSubChnRes->stOrgIspChnParam = *pstChnParam;
    DBG_EXIT_OK(2003, "\n");

EXIT:
    MI_ISP_IMPL_UnLockChn(pstMainChnRes);
    return s32Ret;
}

MI_S32 MI_ISP_IMPL_GetSubChnParam(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_ISP_SUB_CHANNEL subChnId, MI_ISP_ChnParam_t *pstChnParam)
{
    MI_S32                   s32Ret        = MI_SUCCESS;
    MI_ISP_IMPL_ChnRes_t *   pstMainChnRes = NULL;
    MI_ISP_IMPL_SubChnRes_t *pstSubChnRes  = NULL;

    if (pstChnParam == NULL)
    {
        DBG_ERR(2018, "null pointer err\n");
        return MI_ERR_ISP_NULL_PTR;
    }

    DBG_ENTER(2019, "dev %d, chn %d, subChnId %u\n", devId, chnId, subChnId);

    if (MI_ISP_CHECK_SubDevChnCreate(devId, chnId) != MI_SUCCESS)
    {
        DBG_ERR(2023, "Dev %d, chn %d, not create \n", devId, chnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    pstMainChnRes = g_stIspModRes.stDevRes[devId].pstChnRes[chnId];
    if (subChnId >= pstMainChnRes->u32TotalMultiChnNum)
    {
        DBG_WRN(2030, "dev %d chnid %d, subChnId %u, sub channel not invaild\n", devId, chnId, subChnId);
        return MI_ERR_ISP_ILLEGAL_PARAM;
    }

    MI_ISP_IMPL_LockChn(pstMainChnRes);
    pstSubChnRes = &pstMainChnRes->stSubChnRes[subChnId];
    *pstChnParam = pstSubChnRes->stOrgIspChnParam;
    MI_ISP_IMPL_UnLockChn(pstMainChnRes);

    DBG_EXIT_OK(2042, "get chnparam hdr %d, 3dnr %d, mirror %d, flip %d, rot %d\n", pstChnParam->eHDRType, pstChnParam->e3DNRLevel,
                pstChnParam->bMirror, pstChnParam->bFlip, pstChnParam->eRot);

    return s32Ret;
}

MI_S32 MI_ISP_IMPL_StartChannel(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId)
{
    MI_ISP_IMPL_ChnRes_t *pstMainChnRes = NULL;
    MI_ISP_IMPL_DevRes_t *pstMainDevRes = NULL;
    MI_S32                s32Ret        = MI_SUCCESS;

    DBG_ENTER(2054, "dev %d, chn %d start\n", devId, chnId);

    if (MI_ISP_CHECK_DevChnCreate(devId, chnId) != MI_SUCCESS)
    {
        DBG_ERR(2058, "Dev %d, chn %d, not create \n", devId, chnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    pstMainDevRes = &g_stIspModRes.stDevRes[devId];
    pstMainChnRes = pstMainDevRes->pstChnRes[chnId];

    if (pstMainChnRes->bStart == FALSE)
    {
        MI_ISP_IMPL_LockChn(pstMainChnRes);
        pstMainChnRes->bStart = TRUE;
        MI_ISP_PASS_SetEnqueueMsg(devId, chnId, pstMainChnRes->eFirstConfigPass, FALSE);
        MI_ISP_IMPL_UnLockChn(pstMainChnRes);

        s32Ret = mi_sys_EnableInputPort(pstMainDevRes->hMiDev, chnId, pstMainChnRes->eFirstPass, 0);
        MI_ISP_IMPL_BUGON(2073, s32Ret != MI_SUCCESS);
        s32Ret = mi_sys_EnableChannel(pstMainDevRes->hMiDev, chnId);
        MI_ISP_IMPL_BUGON(2076, s32Ret != MI_SUCCESS);
    }
    else
    {
        DBG_WRN(2080, "Dev %d, chn %d have start \n", devId, chnId);
    }
    DBG_EXIT_OK(2083, "\n");

    return MI_SUCCESS;
}

MI_S32 MI_ISP_IMPL_StopChannel(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId)
{
    MI_ISP_IMPL_ChnRes_t *pstMainChnRes = NULL;
    MI_ISP_IMPL_DevRes_t *pstMainDevRes = NULL;
    MI_S32                s32Ret        = MI_SUCCESS;

    DBG_ENTER(2094, "dev %d, chn %d stop\n", devId, chnId);

    if (MI_ISP_CHECK_DevChnCreate(devId, chnId) != MI_SUCCESS)
    {
        DBG_ERR(2098, "Dev %d, chn %d, not create \n", devId, chnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    pstMainDevRes = &g_stIspModRes.stDevRes[devId];
    pstMainChnRes = pstMainDevRes->pstChnRes[chnId];

    if (pstMainChnRes->bStart == TRUE)
    {
        MI_ISP_IMPL_LockChn(pstMainChnRes);
        pstMainChnRes->bStart = FALSE;
        MI_ISP_IMPL_UnLockChn(pstMainChnRes);

        s32Ret = mi_sys_BlockingDisableInputPort(pstMainDevRes->hMiDev, chnId, E_MI_ISP_PRE_PASSID, 0, 1000);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_WRN(2125, "Dev %d, Chn %d, mi_sys_BlockingDisableInputPort timeout\n", devId, chnId);
        }

        s32Ret = mi_sys_DisableChannel(pstMainDevRes->hMiDev, chnId);
        MI_ISP_IMPL_BUGON(2127, s32Ret != MI_SUCCESS);

        _MI_ISP_IMPL_CheckChnAllTaskDone(pstMainDevRes, pstMainChnRes);
        MI_ISP_PASS_SetEnqueueMsg(devId, chnId, pstMainChnRes->eFirstConfigPass, FALSE);
    }
    else
    {
        DBG_WRN(2149, "Dev %d, chn %d have stop \n", devId, chnId);
    }
    DBG_EXIT_OK(2154, "\n");

    return MI_SUCCESS;
}

MI_S32 MI_ISP_IMPL_SetOutputPortParam(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_ISP_PORT portId, MI_ISP_OutPortParam_t *pstOutPortParam)
{
    MI_S32                       s32Ret               = MI_SUCCESS;
    MI_ISP_IMPL_ChnRes_t *       pstMainChnRes        = NULL;
    MI_ISP_IMPL_PassOutputRes_t *pstPassOutputPortRes = NULL;
    MI_SYS_WindowSize_t          stOutputAlign        = {0, 0};

    if (pstOutPortParam == NULL)
    {
        DBG_ERR(2167, "null pointer err\n");
        return MI_ERR_ISP_NULL_PTR;
    }

    DBG_ENTER(2168, "dev %d, chn %d, port%d, croprect(%d,%d,%d,%d), pixel %d Compress %d, layout %d\n", devId, chnId, portId,
              pstOutPortParam->stCropRect.u16X, pstOutPortParam->stCropRect.u16Y, pstOutPortParam->stCropRect.u16Width,
              pstOutPortParam->stCropRect.u16Height, pstOutPortParam->ePixelFormat, pstOutPortParam->eCompressMode,
              pstOutPortParam->eBufLayout);

    if (MI_ISP_CHECK_DevChnCreateOutputPortSupport(devId, chnId, portId) != MI_SUCCESS)
    {
        DBG_ERR(2175, "Dev %d, chn %d, not create \n", devId, chnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    pstMainChnRes = g_stIspModRes.stDevRes[devId].pstChnRes[chnId];
    if (!MI_ISP_CHECK_ModuleOutputParamValid(pstMainChnRes, portId, pstOutPortParam))
    {
        DBG_WRN(2184, "dev %d chnid %d, port %d param invaild \n", devId, chnId, portId);
        return s32Ret;
    }

    MI_ISP_IMPL_LockChn(pstMainChnRes);
    if (MI_ISP_PASS_GetPassOutPortRes(pstMainChnRes, portId, &pstPassOutputPortRes) != MI_SUCCESS)
    {
        DBG_ERR(2192, "dev %d chnid %d, port %d get pass port failed\n", devId, chnId, portId);
        s32Ret = MI_ERR_ISP_NOT_SUPPORT;
        goto EXIT;
    }

    MI_ISP_PLATFORM_GetOutputAlign(pstOutPortParam->ePixelFormat, pstOutPortParam->eCompressMode, &stOutputAlign);
    pstPassOutputPortRes->stOrgOutPutParam.stCropRect.u16X = MI_ISP_ALIGN_UP(pstOutPortParam->stCropRect.u16X, 2);
    pstPassOutputPortRes->stOrgOutPutParam.stCropRect.u16Y = MI_ISP_ALIGN_UP(pstOutPortParam->stCropRect.u16Y, 2);
    pstPassOutputPortRes->stOrgOutPutParam.stCropRect.u16Width =
        MI_ISP_ALIGN_DOWN(pstOutPortParam->stCropRect.u16Width, stOutputAlign.u16Width);
    pstPassOutputPortRes->stOrgOutPutParam.stCropRect.u16Height =
        MI_ISP_ALIGN_DOWN(pstOutPortParam->stCropRect.u16Height, stOutputAlign.u16Height);

    if (pstPassOutputPortRes->stOrgOutPutParam.stCropRect.u16Width != 0 && pstPassOutputPortRes->stOrgOutPutParam.stCropRect.u16Height != 0)
    {
        pstPassOutputPortRes->bUserSet = TRUE;
    }
    else
    {
        pstPassOutputPortRes->bUserSet = FALSE;
    }

    pstPassOutputPortRes->stOrgOutPutParam.ePixelFormat  = pstOutPortParam->ePixelFormat;
    pstPassOutputPortRes->stOrgOutPutParam.eCompressMode = pstOutPortParam->eCompressMode;
    pstPassOutputPortRes->stOrgOutPutParam.eBufLayout    = pstOutPortParam->eBufLayout;
    pstPassOutputPortRes->OutputPortId                   = portId;
    MI_ISP_TRANS_ImplBufLayout(pstMainChnRes, portId, pstOutPortParam->eBufLayout, &pstPassOutputPortRes->eOrgIspBufLayout);
    DBG_EXIT_OK(2222, "IspBufLayout %d\n", pstPassOutputPortRes->eOrgIspBufLayout);

EXIT:
    MI_ISP_IMPL_UnLockChn(pstMainChnRes);
    return s32Ret;
}

MI_S32 MI_ISP_IMPL_GetOutputPortParam(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_ISP_PORT portId, MI_ISP_OutPortParam_t *pstOutPortParam)
{
    MI_ISP_IMPL_ChnRes_t *       pstMainChnRes        = NULL;
    MI_ISP_IMPL_PassOutputRes_t *pstPassOutputPortRes = NULL;
    MI_S32                       s32Ret               = MI_SUCCESS;

    if (pstOutPortParam == NULL)
    {
        DBG_ERR(2236, "null pointer err\n");
        return MI_ERR_ISP_NULL_PTR;
    }

    DBG_ENTER(2237, "dev %d, chn %d, port%d\n", devId, chnId, portId);

    if (MI_ISP_CHECK_DevChnCreateOutputPortSupport(devId, chnId, portId) != MI_SUCCESS)
    {
        DBG_ERR(2241, "Dev %d, chn %d, not create \n", devId, chnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    pstMainChnRes = g_stIspModRes.stDevRes[devId].pstChnRes[chnId];
    MI_ISP_IMPL_LockChn(pstMainChnRes);
    if (MI_ISP_PASS_GetPassOutPortRes(pstMainChnRes, portId, &pstPassOutputPortRes) != MI_SUCCESS)
    {
        DBG_ERR(2251, "dev %d chnid %d, port %d get pass port failed\n", devId, chnId, portId);
        MI_ISP_IMPL_UnLockChn(pstMainChnRes);
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    *pstOutPortParam = pstPassOutputPortRes->stOrgOutPutParam;
    MI_ISP_IMPL_UnLockChn(pstMainChnRes);

    DBG_EXIT_OK(2260, "getoutput param crop(%d,%d,%d,%d), pixel %d, compress %d, layout %d\n", pstOutPortParam->stCropRect.u16X,
                pstOutPortParam->stCropRect.u16Y, pstOutPortParam->stCropRect.u16Width, pstOutPortParam->stCropRect.u16Height,
                pstOutPortParam->ePixelFormat, pstOutPortParam->eCompressMode, pstOutPortParam->eBufLayout);

    return s32Ret;
}

MI_S32 MI_ISP_IMPL_EnableOutputPort(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_ISP_PORT portId)
{
    MI_ISP_IMPL_DevRes_t *       pstMainDevRes        = NULL;
    MI_ISP_IMPL_ChnRes_t *       pstMainChnRes        = NULL;
    MI_ISP_IMPL_PassOutputRes_t *pstPassOutputPortRes = NULL;
    MI_SYS_FrameBufExtraConfig_t stPortExtAlignCfg;
    MI_S32                       s32Ret            = MI_SUCCESS;
    MI_ISP_IMPL_PassId_e         ePassId           = E_MI_ISP_PRE_PASSID;
    MI_ISP_OutPortParam_t *      pstOrgOutPutParam = NULL;
    MI_U16                       u16StrideAlign    = 1;

    memset(&stPortExtAlignCfg, 0, sizeof(MI_SYS_FrameBufExtraConfig_t));
    DBG_ENTER(2282, "dev %d, chn %d, port%d Enable\n", devId, chnId, portId);

    if (MI_ISP_CHECK_DevChnCreateOutputPortSupport(devId, chnId, portId) != MI_SUCCESS)
    {
        s32Ret = MI_ERR_ISP_NOT_SUPPORT;
        DBG_ERR(2286, "Dev %d, chn %d, not create \n", devId, chnId);
        return s32Ret;
    }

    pstMainDevRes = &g_stIspModRes.stDevRes[devId];
    pstMainChnRes = pstMainDevRes->pstChnRes[chnId];
    MI_ISP_IMPL_LockChn(pstMainChnRes);

    if (MI_ISP_PASS_GetPassOutPortRes(pstMainChnRes, portId, &pstPassOutputPortRes) != MI_SUCCESS)
    {
        DBG_ERR(2298, "dev %d chnid %d, port %d get pass port failed\n", devId, chnId, portId);
        s32Ret = MI_ERR_ISP_NOT_SUPPORT;
        goto EXIT;
    }

    if (pstPassOutputPortRes->bEnable == FALSE)
    {
        ePassId = pstMainChnRes->stOutPortRes[portId].ePassId;
        if (portId == E_MI_ISP_OUTPUTPORT2_IR)
        {
            mi_sys_SetOutputPortBufClearConf(pstMainDevRes->hMiDev, chnId, ePassId, portId, TRUE);
        }

        s32Ret = mi_sys_EnableOutputPort(pstMainDevRes->hMiDev, chnId, ePassId, portId);
        MI_ISP_IMPL_BUGON(2320, s32Ret != MI_SUCCESS);

        if (portId != E_MI_ISP_OUTPUTPORT0_REALSCL)
        {
            pstOrgOutPutParam = &pstPassOutputPortRes->stOrgOutPutParam;
            MI_ISP_PLATFORM_GetStrideAlign(pstOrgOutPutParam->ePixelFormat, pstOrgOutPutParam->eCompressMode, &u16StrideAlign);
            stPortExtAlignCfg.u16BufHAlignment      = u16StrideAlign;
            stPortExtAlignCfg.u16BufVAlignment      = 2;
            stPortExtAlignCfg.bClearPadding         = FALSE;
            stPortExtAlignCfg.u16BufChromaAlignment = 1;
            mi_sys_SetOutputPortBufExtConf(pstMainDevRes->hMiDev, chnId, ePassId, portId, &stPortExtAlignCfg);
        }

        pstPassOutputPortRes->bEnable      = TRUE;
        pstPassOutputPortRes->OutputPortId = portId;
    }
    else
    {
        DBG_WRN(2340, "Dev %d, Chn %d, port %d, have enable \n", devId, chnId, portId);
    }
    DBG_EXIT_OK(2343, "\n");

EXIT:
    MI_ISP_IMPL_UnLockChn(pstMainChnRes);
    return s32Ret;
}

MI_S32 MI_ISP_IMPL_DisableOutputPort(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_ISP_PORT portId)
{
    MI_ISP_IMPL_DevRes_t *       pstMainDevRes        = NULL;
    MI_ISP_IMPL_ChnRes_t *       pstMainChnRes        = NULL;
    MI_ISP_IMPL_PassOutputRes_t *pstPassOutputPortRes = NULL;
    MI_S32                       s32Ret               = MI_SUCCESS;

    DBG_ENTER(2358, "dev %d, chn %d, port%d Disable\n", devId, chnId, portId);

    if (MI_ISP_CHECK_DevChnCreateOutputPortSupport(devId, chnId, portId) != MI_SUCCESS)
    {
        DBG_ERR(2362, "Dev %d, chn %d, not create \n", devId, chnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    pstMainDevRes = &g_stIspModRes.stDevRes[devId];
    pstMainChnRes = pstMainDevRes->pstChnRes[chnId];

    if (MI_ISP_PASS_GetPassOutPortRes(pstMainChnRes, portId, &pstPassOutputPortRes) != MI_SUCCESS)
    {
        DBG_ERR(2372, "dev %d chnid %d, port %d get pass port failed\n", devId, chnId, portId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    if (pstPassOutputPortRes->bEnable == FALSE)
    {
        DBG_WRN(2378, "Dev %d, Chn %d, port %d, have disable \n", devId, chnId, portId);
        return MI_SUCCESS;
    }

    MI_ISP_IMPL_LockChn(pstMainChnRes);
    pstPassOutputPortRes->bEnable = FALSE;
    MI_ISP_IMPL_UnLockChn(pstMainChnRes);

    s32Ret = mi_sys_BlockingDisableOutputPort(pstMainDevRes->hMiDev, chnId, E_MI_ISP_PRE_PASSID, portId, 1000);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_WRN(2390, "Dev %d, chnId %d, port %d, mi_sys_BlockingDisableOutputPort timeout\n", devId, chnId, portId);
    }
    DBG_EXIT_OK(2393, "\n");

    return MI_SUCCESS;
}

MI_S32 MI_ISP_IMPL_AllocIQDataBuf(MI_U32 u32Size, void **pUserVirAddr)
{
    void *                            puser       = NULL;
    void *                            pkern       = NULL;
    MI_PHY                            phyaddr     = 0;
    MI_ISP_IMPL_IqApiBuffHashEntry_t *pHashEntry  = NULL;
    MI_ISP_IMPL_IqApiBuffHashEntry_t *pHashEntry2 = NULL;

    pHashEntry = CamOsMemAlloc(sizeof(MI_ISP_IMPL_IqApiBuffHashEntry_t));
    DBG_ENTER(2408, "size %d \n", u32Size);

    mi_sys_MMA_Alloc((MI_U8 *)"mma_heap_name0", (MI_U8 *)"IspApiDataBuf", u32Size, &phyaddr);
    if (!phyaddr)
    {
        DBG_ERR(2413, "ALLOC fail, size %d \n", u32Size);
        goto alloc_fail;
    }

    mi_sys_Mmap(phyaddr, u32Size, &puser, FALSE);
    if (!puser)
    {
        DBG_ERR(2421, "map user fail \n");
        goto map_user_fail;
    }

    pkern = mi_sys_Vmap(phyaddr, u32Size, FALSE);
    if (!pkern)
    {
        DBG_ERR(2430, "unvmap pkern fail \n");
        goto map_kern_fail;
    }

    if (!pHashEntry)
    {
        DBG_ERR(2440, "HASH entry is null \n");
        goto hash_entry_fail;
    }

    memset(pHashEntry, 0, sizeof(MI_ISP_IMPL_IqApiBuffHashEntry_t));
    pHashEntry->user_ptr = puser;
    pHashEntry->kern_ptr = pkern;
    pHashEntry->phyaddr  = phyaddr;
    pHashEntry->u32size  = u32Size;

    CamOsTsemDown(&g_stIspModRes.stIqApiData_hash_semphore);
    CAM_OS_HASH_FOR_EACH_POSSIBLE(g_mi_isp_IqApiParam_buf_hash, pHashEntry2, hentry, (unsigned long)puser)
    {
        MI_ISP_IMPL_BUGON(2459, pHashEntry2->user_ptr == puser);
    }
    CAM_OS_HASH_ADD(g_mi_isp_IqApiParam_buf_hash, &pHashEntry->hentry, (unsigned long)pHashEntry->user_ptr);
    *pUserVirAddr = puser;
    CamOsTsemUp(&g_stIspModRes.stIqApiData_hash_semphore);

    DBG_EXIT_OK(2467, "user addr %px \n", *pUserVirAddr);
    return MI_SUCCESS;

hash_entry_fail:
    mi_sys_UnVmap(pkern);
map_kern_fail:
    mi_sys_Munmap(puser, u32Size);
map_user_fail:
    mi_sys_MMA_Free(phyaddr);
alloc_fail:
    CamOsMemRelease(pHashEntry);
    return MI_ERR_ISP_EXIST;
}

MI_S32 MI_ISP_IMPL_FreeIQDataBuf(void *pUserBuf)
{
    MI_ISP_IMPL_IqApiBuffHashEntry_t *pHashEntry = NULL;
    struct CamOsHListNode_t *         n          = NULL;

    DBG_ENTER(2476, "user addr %px \n", pUserBuf);

    CamOsTsemDown(&g_stIspModRes.stIqApiData_hash_semphore);
    CAM_OS_HASH_FOR_EACH_POSSIBLE_SAFE(g_mi_isp_IqApiParam_buf_hash, pHashEntry, n, hentry, (unsigned long)pUserBuf)
    {
        if (pHashEntry->user_ptr == pUserBuf)
        {
            mi_sys_UnVmap(pHashEntry->kern_ptr);
            mi_sys_Munmap(pHashEntry->user_ptr, pHashEntry->u32size);
            mi_sys_MMA_Free(pHashEntry->phyaddr);
            pHashEntry->user_ptr = NULL;
            pHashEntry->kern_ptr = NULL;
            CAM_OS_HASH_DEL(&pHashEntry->hentry);
            CamOsMemRelease(pHashEntry);
            break;
        }
    }
    CamOsTsemUp(&g_stIspModRes.stIqApiData_hash_semphore);

    DBG_EXIT_OK(2498, "");
    return MI_SUCCESS;
}

MI_S32 MI_ISP_IMPL_SetIQApiData(MI_ISP_IQApiHeader_t *pstIspDataHeader, void *pVirData)
{
    MI_S32                    s32Ret                = MI_SUCCESS;
    void *                    pIspDataKernelViraddr = NULL;
    MI_ISP_IMPL_DevRes_t *    pstDevRes             = NULL;
    MI_ISP_IMPL_DevDbgAttr_t *pstDevDbgAttr         = NULL;
    MI_U32                    u32BufSize            = MI_ISP_IQ_API_DATA_SIZE;

    if (pstIspDataHeader && pstIspDataHeader->u32DevId < MI_ISP_MAX_DEVICE_NUM)
    {
        pstDevRes     = &g_stIspModRes.stDevRes[pstIspDataHeader->u32DevId];
        pstDevDbgAttr = &g_stIspModRes.pstModuleDbgAttr->stDevDbgAttr[pstDevRes->devId];
        MI_ISP_DBG(pstDevDbgAttr->u32Dbglev, 1, 2517, "Set ispdata %px data viraddr %px, chn %d, len %d, ctrlid %d\n", pstIspDataHeader,
                   pVirData, pstIspDataHeader->u32Channel, pstIspDataHeader->u32DataLen, pstIspDataHeader->u32CtrlID);

        if (pstIspDataHeader->u32DevId < MI_ISP_MAX_DEVICE_NUM && pstIspDataHeader->u32Channel < MI_ISP_MAX_CHN_NUM)
        {
            MI_ISP_IMPL_IqApiData_t *pstSetIqApiData = &pstDevRes->stSetIqApiData[pstIspDataHeader->u32Channel];

            CamOsTsemDown(&pstSetIqApiData->stIspApiDataMutex);
            pIspDataKernelViraddr = _MI_ISP_IMPL_TransIspUserBufToKernel(pVirData, &u32BufSize);
            if (pstIspDataHeader->u32DataLen > u32BufSize)
            {
                DBG_ERR(2527, "data len %u over buffer size %u \n", pstIspDataHeader->u32DataLen, u32BufSize);
                CamOsTsemUp(&pstSetIqApiData->stIspApiDataMutex);
                return MI_ERR_ISP_ILLEGAL_PARAM;
            }
            if (!pIspDataKernelViraddr)
            {
                if (!pstSetIqApiData->pvirIQApiData)
                {
                    pstSetIqApiData->pvirIQApiData = CamOsMemAlloc(MI_ISP_IQ_API_DATA_SIZE);
                    if (!pstSetIqApiData->pvirIQApiData)
                    {
                        DBG_ERR(2535, "CamOsMemAlloc %d fail \n", MI_ISP_IQ_API_DATA_SIZE);
                        CamOsTsemUp(&pstSetIqApiData->stIspApiDataMutex);
                        return MI_ERR_ISP_NOMEM;
                    }
                }
                memset(pstSetIqApiData->pvirIQApiData, 0, sizeof(pstSetIqApiData->pvirIQApiData));
                if (copy_from_user(pstSetIqApiData->pvirIQApiData, pVirData, pstIspDataHeader->u32DataLen))
                {
                    DBG_ERR(2541, "copy from user fail, len %u \n", pstIspDataHeader->u32DataLen);
                    CamOsTsemUp(&pstSetIqApiData->stIspApiDataMutex);
                    return MI_ERR_ISP_ILLEGAL_PARAM;
                }
                pIspDataKernelViraddr = pstSetIqApiData->pvirIQApiData;
            }

            s32Ret = MHalIspApiSet(pstIspDataHeader->u32DevId, pstIspDataHeader->u32Channel, pstIspDataHeader->u32CtrlID,
                                   pstIspDataHeader->u32DataLen, pIspDataKernelViraddr);
            CamOsTsemUp(&pstSetIqApiData->stIspApiDataMutex);

            return s32Ret;
        }
        else
        {
            DBG_ERR(2555, "pstIspData->stHeader.u32Channel %d, not valid (0~%d) \n", pstIspDataHeader->u32Channel, MI_ISP_MAX_CHN_NUM);
        }
    }
    else
    {
        DBG_ERR(2561, "pstIspData null \n");
    }

    return MI_ERR_ISP_EXIST;
}

MI_S32 MI_ISP_IMPL_GetIQApiData(MI_ISP_IQApiHeader_t *pstIspDataHeader, void *pVirData)
{
    MI_S32                    s32Ret                = MI_SUCCESS;
    void *                    pIspDataKernelViraddr = NULL;
    MI_ISP_IMPL_DevRes_t *    pstDevRes             = NULL;
    MI_ISP_IMPL_DevDbgAttr_t *pstDevDbgAttr         = NULL;
    MI_U32                    u32BufSize            = MI_ISP_IQ_API_DATA_SIZE;

    if (pstIspDataHeader && pstIspDataHeader->u32DevId < MI_ISP_MAX_DEVICE_NUM)
    {
        pstDevRes     = &g_stIspModRes.stDevRes[pstIspDataHeader->u32DevId];
        pstDevDbgAttr = &g_stIspModRes.pstModuleDbgAttr->stDevDbgAttr[pstDevRes->devId];
        MI_ISP_DBG(pstDevDbgAttr->u32Dbglev, 1, 2580, "Get ispdata %px data viraddr %px, chn %d, len %d, ctrlid %d\n", pstIspDataHeader,
                   pVirData, pstIspDataHeader->u32Channel, pstIspDataHeader->u32DataLen, pstIspDataHeader->u32CtrlID);

        if (pstIspDataHeader->u32DevId < MI_ISP_MAX_DEVICE_NUM && pstIspDataHeader->u32Channel < MI_ISP_MAX_CHN_NUM)
        {
            MI_ISP_IMPL_IqApiData_t *pstGetIqApiData = &pstDevRes->stGetIqApiData[pstIspDataHeader->u32Channel];

            CamOsTsemDown(&pstGetIqApiData->stIspApiDataMutex);
            pIspDataKernelViraddr = _MI_ISP_IMPL_TransIspUserBufToKernel(pVirData, &u32BufSize);
            if (pstIspDataHeader->u32DataLen > u32BufSize)
            {
                DBG_ERR(2590, "data len %u over buffer size %u \n", pstIspDataHeader->u32DataLen, u32BufSize);
                CamOsTsemUp(&pstGetIqApiData->stIspApiDataMutex);
                return MI_ERR_ISP_ILLEGAL_PARAM;
            }
            if (!pIspDataKernelViraddr)
            {
                if (!pstGetIqApiData->pvirIQApiData)
                {
                    pstGetIqApiData->pvirIQApiData = CamOsMemAlloc(MI_ISP_IQ_API_DATA_SIZE);
                    if (!pstGetIqApiData->pvirIQApiData)
                    {
                        DBG_ERR(2598, "CamOsMemAlloc %d fail \n", MI_ISP_IQ_API_DATA_SIZE);
                        CamOsTsemUp(&pstGetIqApiData->stIspApiDataMutex);
                        return MI_ERR_ISP_NOMEM;
                    }
                }
                memset(pstGetIqApiData->pvirIQApiData, 0, sizeof(pstGetIqApiData->pvirIQApiData));
                if (copy_from_user(pstGetIqApiData->pvirIQApiData, pVirData, pstIspDataHeader->u32DataLen))
                {
                    DBG_ERR(2604, "copy from user fail, len %u \n", pstIspDataHeader->u32DataLen);
                    CamOsTsemUp(&pstGetIqApiData->stIspApiDataMutex);
                    return MI_ERR_ISP_ILLEGAL_PARAM;
                }
                pIspDataKernelViraddr = pstGetIqApiData->pvirIQApiData;
            }

            s32Ret = MHalIspApiGet(pstIspDataHeader->u32DevId, pstIspDataHeader->u32Channel, pstIspDataHeader->u32CtrlID,
                                   pstIspDataHeader->u32DataLen, pIspDataKernelViraddr);
            mi_sys_VFlushInvCache(pIspDataKernelViraddr, pstIspDataHeader->u32DataLen);
            if (pstGetIqApiData->pvirIQApiData == pIspDataKernelViraddr)
            {
                if (copy_to_user(pVirData, pIspDataKernelViraddr, pstIspDataHeader->u32DataLen))
                {
                    DBG_ERR(2616, "copy to user fail, len %u \n", pstIspDataHeader->u32DataLen);
                    s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
                }
            }
            CamOsTsemUp(&pstGetIqApiData->stIspApiDataMutex);

            return s32Ret;
        }
        else
        {
            DBG_ERR(2635, "pstIspData->stHeader.u32Channel %d, not valid (0~%d) \n", pstIspDataHeader->u32Channel, MI_ISP_MAX_CHN_NUM);
        }
    }
    else
    {
        DBG_ERR(2641, "pstIspData null \n");
    }

    return MI_ERR_ISP_EXIST;
}

inline MI_S32 MI_ISP_IMPL_CallBackTaskRegister(MI_ISP_DEV devId, MI_ISP_IMPL_InternalCallBackParam_t *pstCallBackParam)
{
    MI_S32 s32Ret = MI_SUCCESS;

    return s32Ret;
}

MI_S32 MI_ISP_IMPL_CallBackTaskUnregister(MI_ISP_DEV devId, MI_ISP_IMPL_InternalCallBackParam_t *pCallBackParam)
{
    MI_S32 s32Ret = MI_SUCCESS;

    return s32Ret;
}

MI_S32 MI_ISP_IMPL_SkipFrame(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_U32 u32FrameNum)
{
    MI_S32                       s32Ret           = MI_SUCCESS;
    MI_ISP_IMPL_ChnRes_t *       pstChnRes        = NULL;
    MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes = NULL;

    DBG_ENTER(2821, "dev%d, chnl%d, SkipFrameNum %d \n", devId, chnId, u32FrameNum);

    if (MI_ISP_CHECK_DevChnCreate(devId, chnId) != MI_SUCCESS)
    {
        DBG_ERR(2825, "Dev %d, chn %d, not create \n", devId, chnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    pstChnRes = g_stIspModRes.stDevRes[devId].pstChnRes[chnId];
    MI_ISP_IMPL_LockChn(pstChnRes);
    pstPassCommonRes                      = MI_ISP_PASS_GetPassCommonRes(pstChnRes, pstChnRes->eLastConfigPass);
    pstPassCommonRes->u32NeedDropFrameCnt = u32FrameNum;
    MI_ISP_IMPL_UnLockChn(pstChnRes);

    DBG_EXIT_OK(2836, "");

    return s32Ret;
}

static void _MI_ISP_IMPL_FreeZoomTable(MHAL_ISP_DEV DevId, MI_ISP_IMPL_ChnRes_t *pstChnRes)
{
    MI_ISP_IMPL_ZoomInfo_t *pstChnZoomInfo = &pstChnRes->stZoomInfo;

    if (pstChnZoomInfo->pVirZoomTable)
    {
        MI_ISP_IMPL_MiSysUnMap(pstChnZoomInfo->pVirZoomTable);
        MI_ISP_IMPL_MiSysFree(DevId, pstChnZoomInfo->phyZoomTableAddr);
        pstChnZoomInfo->pVirZoomTable    = NULL;
        pstChnZoomInfo->phyZoomTableAddr = 0;
    }
}

MI_S32 MI_ISP_IMPL_LoadPortZoomTable(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_ISP_ZoomEntry_t *pVirTableAddr, MI_U32 u32EntryNum)
{
    MI_S32                    s32Ret         = MI_SUCCESS;
    MI_ISP_IMPL_DevRes_t *    pstDevRes      = NULL;
    MI_ISP_IMPL_DevDbgAttr_t *pstDevDbgAttr  = NULL;
    MI_ISP_IMPL_ChnRes_t *    pstChnRes      = NULL;
    MI_ISP_IMPL_ZoomInfo_t *  pstChnZoomInfo = NULL;
    MI_U32                    u32TableSize   = u32EntryNum * sizeof(MI_ISP_ZoomEntry_t);

    DBG_ENTER(2866, "Dev%d chn %d, zoomtable pointer %px, EntryNum %d \n", devId, chnId, pVirTableAddr, u32EntryNum);

    if (pVirTableAddr == NULL)
    {
        DBG_ERR(2868, "null pointer err\n");
        return MI_ERR_ISP_NULL_PTR;
    }

    if (u32EntryNum > U32_MAX / sizeof(MI_ISP_ZoomEntry_t))
    {
        DBG_ERR(2869, "zoom entry num %u over limit\n", u32EntryNum);
        return MI_ERR_ISP_ILLEGAL_PARAM;
    }

    if (MI_ISP_CHECK_DevChnCreate(devId, chnId) != MI_SUCCESS)
    {
        DBG_ERR(2871, "Dev %d, chn %d, not create \n", devId, chnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    pstDevRes      = &g_stIspModRes.stDevRes[devId];
    pstDevDbgAttr  = &g_stIspModRes.pstModuleDbgAttr->stDevDbgAttr[pstDevRes->devId];
    pstChnRes      = pstDevRes->pstChnRes[chnId];
    pstChnZoomInfo = &pstChnRes->stZoomInfo;
    MI_ISP_IMPL_LockChn(pstChnRes);

    if (pstChnZoomInfo->eZoomStatus != E_MI_ISP_ZOOM_STATUS_INVALID && pstChnZoomInfo->eZoomStatus != E_MI_ISP_ZOOM_STATUS_STOP)
    {
        DBG_ERR(2885, "zoom table is running, can't change, need use MI_ISP_StopPortZoom stop \n");
        s32Ret = MI_ERR_ISP_NOT_SUPPORT;
        goto EXIT;
    }

    _MI_ISP_IMPL_FreeZoomTable(devId, pstChnRes);
    MI_ISP_IMPL_MiSysAlloc(devId, (MS_U8 *)"ISPZoomTable", u32TableSize, &pstChnZoomInfo->phyZoomTableAddr);
    if (!pstChnZoomInfo->phyZoomTableAddr)
    {
        DBG_ERR(2895, "alloc zoom table buffer fail size %d \n", u32TableSize);
        s32Ret = MI_ERR_ISP_NOT_SUPPORT;
        goto EXIT;
    }

    pstChnZoomInfo->pVirZoomTable = MI_ISP_IMPL_MiSysMap(pstChnZoomInfo->phyZoomTableAddr, u32TableSize, FALSE);
    if (pstChnZoomInfo->pVirZoomTable == NULL)
    {
        DBG_ERR(2904, "Map zoom table buffer fail size %d phyaddr %llx \n", u32TableSize, pstChnZoomInfo->phyZoomTableAddr);
        MI_ISP_IMPL_MiSysFree(devId, pstChnZoomInfo->phyZoomTableAddr);
        pstChnZoomInfo->phyZoomTableAddr = 0;
        s32Ret = MI_ERR_ISP_NOT_SUPPORT;
        goto EXIT;
    }

    s32Ret = CamOsCopyFromUpperLayer(pstChnZoomInfo->pVirZoomTable, pVirTableAddr, u32TableSize);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(2913, "copy from user Fail ret %d\n", s32Ret);
        _MI_ISP_IMPL_FreeZoomTable(devId, pstChnRes);
        s32Ret = MI_ERR_ISP_NOT_SUPPORT;
        goto EXIT;
    }

    pstChnZoomInfo->u32EntryNum     = u32EntryNum;
    pstChnZoomInfo->u32CurZoomIndex = 0;
    {
        MI_U32 i = 0;

        MI_ISP_DBG(pstDevDbgAttr->u32Dbglev, 0x40, 2924, "u32ZoomGroupNum %d \n", u32EntryNum);
        for (i = 0; i < pstChnZoomInfo->u32EntryNum; i++)
        {
            MI_ISP_DBG(pstDevDbgAttr->u32Dbglev, 0x40, 2927, "index %d, crop(%d, %d, %d, %d), snrid %d \n", i,
                       pstChnZoomInfo->pVirZoomTable[i].stCropWin.u16X, pstChnZoomInfo->pVirZoomTable[i].stCropWin.u16Y,
                       pstChnZoomInfo->pVirZoomTable[i].stCropWin.u16Width, pstChnZoomInfo->pVirZoomTable[i].stCropWin.u16Height,
                       pstChnZoomInfo->pVirZoomTable[i].u8ZoomSensorId);
        }
    }

EXIT:
    MI_ISP_IMPL_UnLockChn(pstChnRes);
    return s32Ret;
}

MI_S32 MI_ISP_IMPL_StartPortZoom(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_ISP_ZoomAttr_t *pstZoomAttr)
{
    MI_S32                  s32Ret         = MI_SUCCESS;
    MI_ISP_IMPL_ChnRes_t *  pstChnRes      = NULL;
    MI_ISP_IMPL_ZoomInfo_t *pstChnZoomInfo = NULL;

    DBG_ENTER(2945, "DevId%d chn %d fromindex %d, toindex %d, curindex %d \n", devId, chnId, pstZoomAttr->u32FromEntryIndex,
              pstZoomAttr->u32ToEntryIndex, pstZoomAttr->u32CurEntryIndex);

    if (pstZoomAttr == NULL)
    {
        DBG_ERR(2948, "null pointer err\n");
        return MI_ERR_ISP_NULL_PTR;
    }

    if (MI_ISP_CHECK_DevChnCreate(devId, chnId) != MI_SUCCESS)
    {
        DBG_ERR(2951, "Dev %d, chn %d, not create \n", devId, chnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    pstChnRes      = g_stIspModRes.stDevRes[devId].pstChnRes[chnId];
    pstChnZoomInfo = &pstChnRes->stZoomInfo;
    MI_ISP_IMPL_LockChn(pstChnRes);

    if (pstChnZoomInfo->eZoomStatus != E_MI_ISP_ZOOM_STATUS_INVALID && pstChnZoomInfo->eZoomStatus != E_MI_ISP_ZOOM_STATUS_STOP)
    {
        DBG_ERR(2963, "zoom table is running, can't restart, need use MI_ISP_StopPortZoom stop \n");
        s32Ret = MI_ERR_ISP_NOT_SUPPORT;
        goto EXIT;
    }

    if (pstZoomAttr->u32FromEntryIndex >= pstChnZoomInfo->u32EntryNum || pstZoomAttr->u32ToEntryIndex >= pstChnZoomInfo->u32EntryNum)
    {
        DBG_ERR(2971, "zoom FromIndex %d ToIndex %d >= max %d \n", pstZoomAttr->u32FromEntryIndex, pstZoomAttr->u32ToEntryIndex,
                pstChnZoomInfo->u32EntryNum);
        s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
        goto EXIT;
    }

    memcpy(&pstChnZoomInfo->stZoomAttr, pstZoomAttr, sizeof(MI_ISP_ZoomAttr_t));
    pstChnZoomInfo->eZoomStatus = E_MI_ISP_ZOOM_STATUS_START;
    pstChnZoomInfo->bStartFirst = TRUE;
    if (pstZoomAttr->u32FromEntryIndex > pstZoomAttr->u32ToEntryIndex)
    {
        pstChnZoomInfo->eZoomMode = E_MI_ISP_PORT_ZOOM_DECLINE_MODE;
    }
    else if (pstZoomAttr->u32FromEntryIndex < pstZoomAttr->u32ToEntryIndex)
    {
        pstChnZoomInfo->eZoomMode = E_MI_ISP_PORT_ZOOM_INCREASE_MODE;
    }
    else
    {
        pstChnZoomInfo->eZoomMode = E_MI_ISP_PORT_ZOOM_DIRECT_MODE;
    }

EXIT:
    MI_ISP_IMPL_UnLockChn(pstChnRes);
    return s32Ret;
}

MI_S32 MI_ISP_IMPL_StopPortZoom(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId)
{
    MI_S32                  s32Ret         = MI_SUCCESS;
    MI_ISP_IMPL_ChnRes_t *  pstChnRes      = NULL;
    MI_ISP_IMPL_ZoomInfo_t *pstChnZoomInfo = NULL;
    MI_U64                  u64EnterTime = 0, u64QueryTime = 0;

    DBG_ENTER(3004, "DevId%d chn %d \n", devId, chnId);

    if (MI_ISP_CHECK_DevChnCreate(devId, chnId) != MI_SUCCESS)
    {
        DBG_ERR(3007, "Dev %d, chn %d, not create \n", devId, chnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    pstChnRes = g_stIspModRes.stDevRes[devId].pstChnRes[chnId];
    MI_ISP_GET_TIME_US(u64EnterTime);
    pstChnZoomInfo = &pstChnRes->stZoomInfo;

    while (pstChnZoomInfo->eZoomStatus == E_MI_ISP_ZOOM_STATUS_NEEDCHANGE_SNR
           || pstChnZoomInfo->eZoomStatus == E_MI_ISP_ZOOM_STATUS_CHANGING_SNR)
    {
        MI_ISP_GET_TIME_US(u64QueryTime);
        if (u64QueryTime - u64EnterTime >= 500000)
        {
            DBG_WRN(3024, "wait sensor switch timeout\n");
            break;
        }
        CamOsUsSleep(1000);
    }

    MI_ISP_IMPL_LockChn(pstChnRes);
    if (pstChnZoomInfo->eZoomStatus != E_MI_ISP_ZOOM_STATUS_START)
    {
        DBG_ERR(3032, "zoom table not start statue: %d\n", pstChnZoomInfo->eZoomStatus);
        s32Ret = MI_ERR_ISP_NOT_SUPPORT;
        goto EXIT;
    }
    pstChnZoomInfo->eZoomStatus = E_MI_ISP_ZOOM_STATUS_STOP;

EXIT:
    MI_ISP_IMPL_UnLockChn(pstChnRes);
    return s32Ret;
}

MI_S32 MI_ISP_IMPL_GetPortCurZoomAttr(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_ISP_ZoomAttr_t *pstZoomAttr)
{
    MI_S32                  s32Ret         = MI_SUCCESS;
    MI_ISP_IMPL_ChnRes_t *  pstChnRes      = NULL;
    MI_ISP_IMPL_ZoomInfo_t *pstChnZoomInfo = NULL;

    DBG_ENTER(3049, "chn %d, port %d \n", devId, chnId);

    if (pstZoomAttr == NULL)
    {
        DBG_ERR(3051, "null pointer err\n");
        return MI_ERR_ISP_NULL_PTR;
    }

    if (MI_ISP_CHECK_DevChnCreate(devId, chnId) != MI_SUCCESS)
    {
        DBG_ERR(3054, "Dev %d, chn %d, not create \n", devId, chnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    pstChnRes      = g_stIspModRes.stDevRes[devId].pstChnRes[chnId];
    pstChnZoomInfo = &pstChnRes->stZoomInfo;
    MI_ISP_IMPL_LockChn(pstChnRes);
    memcpy(pstZoomAttr, &pstChnZoomInfo->stZoomAttr, sizeof(MI_ISP_ZoomAttr_t));
    pstZoomAttr->u32CurEntryIndex = pstChnZoomInfo->u32CurZoomIndex;
    MI_ISP_IMPL_UnLockChn(pstChnRes);

    DBG_EXIT_OK(3068, "cur from to index(%d,%d,%d)\n", pstZoomAttr->u32CurEntryIndex, pstZoomAttr->u32FromEntryIndex,
                pstZoomAttr->u32ToEntryIndex);

    return s32Ret;
}

MI_S32 MI_ISP_IMPL_GetAllSubChnId(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_U32 *pu32SubChnNum, MI_U32 *pau32SubChnId)
{
    MI_ISP_IMPL_DevRes_t *pstMainDevRes = NULL;
    MI_S32                s32Ret        = MI_SUCCESS;
    MI_U32                u32SubChnNum = 0, u32MhalChnId = 0, u32MaxSubChnNum = 0;

    if (pu32SubChnNum == NULL)
    {
        DBG_ERR(3455, "null pointer err\n");
        return MI_ERR_ISP_NULL_PTR;
    }

    if (pau32SubChnId == NULL)
    {
        DBG_ERR(3456, "null pointer err\n");
        return MI_ERR_ISP_NULL_PTR;
    }

    DBG_ENTER(3458, "Dev%u, ChnId %u\n", devId, chnId);

    if (devId >= MI_ISP_MAX_DEVICE_NUM || g_stIspModRes.stDevRes[devId].bCreate != TRUE)
    {
        DBG_ERR(3462, "Dev %d, check fail \n", devId);
        return MI_ERR_ISP_EXIST;
    }

    pstMainDevRes = &g_stIspModRes.stDevRes[devId];
    if (chnId >= MI_ISP_MAX_CHN_NUM || pstMainDevRes->pstChnRes[chnId] == NULL || pstMainDevRes->pstChnRes[chnId]->bCreate != TRUE)
    {
        DBG_ERR(3469, "Dev %u, ChnId %u, check fail \n", devId, chnId);
        return MI_ERR_ISP_EXIST;
    }

    u32MaxSubChnNum = *pu32SubChnNum;
    for (u32MhalChnId = 0; u32MhalChnId < MI_ISP_MAX_CHN_NUM; u32MhalChnId++)
    {
        if (pstMainDevRes->stMhalIspChnRes[u32MhalChnId].bUsed == TRUE && pstMainDevRes->stMhalIspChnRes[u32MhalChnId].MainChnId == chnId)
        {
            if (u32SubChnNum >= u32MaxSubChnNum)
            {
                DBG_ERR(3489, "Dev%u, ChnId %u, sub chn num larger than max %d\n", devId, chnId, u32MaxSubChnNum);
                return MI_ERR_ISP_ILLEGAL_PARAM;
            }
            pau32SubChnId[u32SubChnNum] = u32MhalChnId;
            u32SubChnNum++;
        }
    }

    *pu32SubChnNum = u32SubChnNum;
    DBG_EXIT_OK(3498, "u32SubChnNum %u\n", u32SubChnNum);

    return s32Ret;
}
