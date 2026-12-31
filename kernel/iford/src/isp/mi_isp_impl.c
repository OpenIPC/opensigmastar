#include <linux/fs.h>
#include <linux/kernel.h>
#include <linux/kmod.h>
#include <linux/module.h>
#include <linux/moduleparam.h>
#include <linux/sched.h>
#include <linux/string.h>
#include <linux/uaccess.h>
#include <linux/wait.h>

#include "cam_os_wrapper.h"
#include "cam_fs_wrapper.h"
#include "cam_os_util_list.h"
#include "cam_os_util_hash.h"
#include "cam_os_condition.h"
#include "mi_common_datatype.h"
#include "internal/kernel/mi_common_internal.h"
#include "internal/kernel/mi_print.h"
#include "common/mi_common_modparam.h"
#include "sys/mi_sys_internal.h"
#include "sys/mi_sys_internal_rel.h"
#include "isp/mhal_vpe_isp.h"
#include "isp/mi_isp_internal.h"
#include "sensor/mi_sensor_internal.h"
#include "vif/mi_vif_internal.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "../sys/hal_common/hal_cmdq_internal.h"
#include "mi_isp_datatype.h"
#include "mi_isp_impl_datatype.h"
#include "mi_isp_impl.h"
#include "hal_common/common_isp.h"
#include "hal_common/drv_isp_clk.h"
#include "hal_common/isplog.h"
#include "hal_common/libcamera_module.h"
#include "hal_common/libcamera_private.h"
#include "hal_common/mdrv_mload.h"
#include "hal_common/iford/hal_interrupt_handler.h"

#include "mi_isp_local.h"
#include "mi_isp_log.h"

#define MI_ISP_IMPL_C

#define MI_ISP_MAX_DEVICE_NUM     1
#define MI_ISP_MAX_CHN_NUM        4
#define MI_ISP_MAX_MHAL_CHN_NUM   8
#define MI_ISP_MAX_PLANE_NUM      2
#define MI_ISP_MAX_SUBCHN_NUM     8
#define MI_ISP_MAX_PORT_NUM       3
#define MI_ISP_MAX_DROP_FENCE_NUM 8
#define MI_ISP_CMDQ_MIN_IDLE_NUM  2420
#define MI_ISP_IQ_API_DATA_SIZE   0x14000

#define MI_ISP_KMSG(fmt, args...) \
    MI_SYS_Proc_Print(4, 0, KERN_CONT KERN_DEBUG, NULL, fmt, IS_PRINT_MATCH_isp, "", "", "", ##args)

#define MI_ISP_DBG(u32Dbglev, mask, line, fmt, args...)               \
    do                                                                \
    {                                                                 \
        if ((u32Dbglev) & (mask))                                     \
        {                                                             \
            MI_ISP_KMSG("[%s]:[%d]" fmt, __FUNCTION__, line, ##args);    \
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
            DBG_INFO(line, "exec function pass\n");       \
            s32Ret = MI_SUCCESS;                          \
        }                                                 \
    } while (0)

#define MI_ISP_IRQ_DROP_MASK \
    (E_COMMON_ISP_IRQ_FRAMEDROP | E_COMMON_ISP_IRQ_RDMAVFC_FAIL | E_COMMON_ISP_IRQ_3DNRVFC_FAIL | E_COMMON_ISP_IRQ_FIFOFULL)
#define MI_ISP_ARRAY_SIZE(a)      (sizeof(a) / sizeof((a)[0]))

#define MI_ISP_SIDEBAND_TYPE(u64Msg) ((u64Msg) >> 60)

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

CamProcEntry_t *MI_DEVICE_GetSelfDir_isp(void);
CamProcEntry_t *MI_SYS_Proc_CommonRealGetSelfDir(CamProcEntry_t *proc_dir_entry);
void MDrv_MIU_SetBW(unsigned short level);

MI_ISP_IMPL_ModuleRes_t g_stIspModRes;
char                    g_IspRoot[128];
MI_ISP_ModDbgParams_t * gp_stIspModDbgParams;
static CAM_OS_DEFINE_HASHTABLE(g_mi_isp_IqApiParam_buf_hash, 4);

#include "mi_isp_platform.c"
#include "mi_isp_trans.c"
#include "mi_isp_debug.c"
#include "mi_isp_check.c"
#include "mi_isp_drvcfg.c"
#include "mi_isp_pass.c"
#include "mi_isp_modparam.c"

int DRV_ISP_MODULE_IspDriverInit(void);
void DRV_ISP_MODULE_IspDriverExit(void);
extern u32 g_u32IspIrqLineCntStats[1][7][16][16];
extern u32 g_u32IspIrqLineCnt[1][7][16];
extern u32 g_u32IspFrameDonePeriod[1][4];
extern u32 g_u32IspFrameDoneIntCnt[1][4];
extern u16 g_u16IspFrameModeEn[1];
extern u16 g_u16IspChMap[1];
extern IspIrqTimeStamp_t g_stIspIrqTS[1][7];
extern IspIsrStatis_t g_stIspInts[1];
extern IspFrameIntervalInfo_t g_stIspFrameIntervalInfo[1][7][16];
extern DrvIspHandle_t g_stDrvIspHnd[1];
MS_S32 DRV_ISP_PROXY_IpReset(MS_U32 u32DevId, MS_U32 u32Flag);
MS_BOOL COMMON_ISP_PROC_ConfigDataGen(MS_U32 uDevId, MS_U32 uChnId, MS_BOOL bEnable);

static mi_sys_DevPassOpsInfo_t g_astAllPassInfo[1] = {
    {
        .OnPreProcessInputTask = MI_ISP_PASS_OnPreProcessInputTask,
        .OnPrepareOutputTaskMetaInfo = MI_ISP_PASS_OnPrepareOutputTaskMetaInfo,
        .EnqueueInputTask = MI_ISP_PASS_OnEnqueueInputTask,
        .BarrierInputTask = MI_ISP_PASS_OnBarrierInputTask,
        .CheckInputTaskStatus = MI_ISP_PASS_OnCheckInputTaskStatus,
        .DequeueInputTask = MI_ISP_PASS_OnDequeueInputTask,
        .CheckOutputTaskStatus = MI_ISP_PASS_OnCheckOutputTaskStatus,
        .DequeueOutputTask = MI_ISP_PASS_OnDequeueOutputTask,
        .RejectCmdq = MI_ISP_PASS_RejectCmdq,
        .CheckPassSkipMode = MI_ISP_PASS_PrePassOnCheckPassSkipMode,
        .OnGetInputPortBindCapability = MI_ISP_PASS_OnGetInputPortBindCapability,
        .OnGetOutputPortBindCapability = MI_ISP_PASS_OnGetOutputPortBindCapability,
        .OnBindInputPort = MI_ISP_PASS_OnBindInputPort,
        .OnUnBindInputPortPost = MI_ISP_PASS_OnUnBindInputPort,
        .OnBindOutputPort = MI_ISP_PASS_OnBindOutputPort,
        .OnUnBindOutputPortPost = MI_ISP_PASS_OnUnBindOutputPort,
        .OnGetPassInputPortNum = MI_ISP_PASS_OnGetInputPortNum,
        .OnGetPassOutputPortNum = MI_ISP_PASS_GetOutputPortNum,
        .OnGetCurPassInnerBindInputPortId = MI_ISP_PASS_OnGetCurPassInnerBindInputPort,
        .OnGetCurPassInnerBindOutputPortId = MI_ISP_PASS_OnGetCurPassInnerBindOutputPort,
        .OnResetDevPass = MI_ISP_PASS_ResetDevPass,
        .OnPmSuspendNotify = MI_ISP_PASS_OnPmSuspendNotify,
        .OnPmResumeNotify = MI_ISP_PASS_OnPmResumeNotify,
        .OnSuspend = MI_ISP_PASS_OnSuspend,
        .OnResume = MI_ISP_PASS_OnResume,
        .as8DevPassName = {73, 83, 80, 45, 68, 69, 86, 48},
    },
};

static struct CamOsHListHead_t g_mi_isp_IqApiParam_buf_hash[16];

static MI_S32 _MI_ISP_IMPL_MapChnInportToPassPortId(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_PassId_e ePassId)
{
    MI_S32 s32Ret = MI_SUCCESS;

    pstChnRes->stInPortRes[0].ePassId      = ePassId;
    pstChnRes->stInPortRes[0].u8PassPortId = 0;

    return s32Ret;
}

static MI_S32 _MI_ISP_IMPL_MapChnOutportToPassPortId(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_PORT OutportId, MI_U8 u8PassPortId)
{
    MI_ISP_IMPL_FuncNode_e eFuncNode;
    MI_ISP_IMPL_PassId_e ePassId;

    ePassId = E_MI_ISP_PRE_PASSID;
    if ((OutportId < 2) || (OutportId == 3))
    {
        eFuncNode = E_MI_ISP_FUNC_DMA420;
    }
    else
        eFuncNode = E_MI_ISP_FUNC_RGBIR;
    MI_ISP_TRANS_FuncToPassId(eFuncNode,pstChnRes,&ePassId);
    pstChnRes->stOutPortRes[OutportId].ePassId = ePassId;
    pstChnRes->stOutPortRes[OutportId].u8PassPortId = u8PassPortId;
    return 0;
}

static MI_S32 _MI_ISP_IMPL_SetChnInitParam(MI_ISP_IMPL_ChnRes_t *pstChnRes)
{
    MI_ISP_IMPL_ModuleDbglAttr_t *pMVar1;
    MI_ISP_IMPL_PassCommonRes_t *pMVar2;
    MI_ISP_IMPL_PassCommonRes_t *pMVar3;
    MI_U32 MVar4;
    MI_ISP_IMPL_ChnRes_t *pMVar5;
    int iVar6;
    MI_U32 MVar7;
    MI_ISP_IMPL_ModuleDbglAttr_t *pMVar8;
    MI_ISP_PORT OutportId;
    MI_ISP_PORT MVar9;
    MI_ISP_DEV MVar10;
    MI_ISP_IMPL_PortRes_t *p0;

    MVar10 = pstChnRes->devId;
    pstChnRes->u32SkipPass = 6;
    pMVar8 = g_stIspModRes.pstModuleDbgAttr;
    MI_ISP_TRANS_SegToFuncNodeMaskAndSkipPass(E_MHAL_ISP_SEG_NONE,E_MHAL_ISP_SEG_NONE,E_MI_ISP_CUST_SEG_MODE_NONE,pstChnRes);
    pstChnRes->eLastPass = E_MI_ISP_PRE_PASSID;
    pstChnRes->eFirstPass = E_MI_ISP_PRE_PASSID;
    iVar6 = MVar10 * 0x62 + pstChnRes->chnId;
    if ((pMVar8->stHWOutPortDbgAttr[iVar6 + -0xb].bCrcCheck != 0) || (*((u8 *)&pMVar8->stHWOutPortDbgAttr[iVar6 + -0xb] + 0x1) != 0))
        CamOsMemcpy(pstChnRes->u8SensorPadMap, pMVar8->stDevDbgAttr[MVar10].au8SensorPadMap + pstChnRes->chnId,8);
    MVar4 = pstChnRes->chnId;
    if (MVar4 == pMVar8->stDevDbgAttr[MVar10].u32ChnDbgLv[MVar4][0])
    {
        pMVar2 = MI_ISP_PASS_GetPassCommonRes(pstChnRes,pMVar8->stDevDbgAttr[MVar10].u32ChnDbgLv[MVar4][1]);
        pMVar2->stPassDbgInfo.u32Dbglev = pMVar8->stDevDbgAttr[MVar10].u32ChnDbgLv[MVar4][2];
    }
    CamOsMemset(pstChnRes->stInPortRes,0,0xc);
    _MI_ISP_IMPL_MapChnInportToPassPortId(pstChnRes,pstChnRes->eFirstPass);
    OutportId = 0;
    p0 = pstChnRes->stOutPortRes;
    do
    {
        CamOsMemset(p0,0,0xc);
        p0->u8PassPortId = (MI_U8)OutportId;
        MVar9 = OutportId + 1;
        _MI_ISP_IMPL_MapChnOutportToPassPortId(pstChnRes,OutportId,(MI_U8)OutportId);
        OutportId = MVar9;
        p0 = p0 + 1;
    } while (MVar9 != 3);
    MVar4 = pstChnRes->u32TotalMultiChnNum;
    pMVar5 = pstChnRes;
    for (MVar7 = 0; MVar7 != MVar4; MVar7 = MVar7 + 1)
    {
        pMVar5->stSubChnRes[0].u32SubChnId = MVar7;
        pMVar5->stSubChnRes[0].stMhalIspInputCfg.ePixelFormat = 0x39;
        pMVar5 = (MI_ISP_IMPL_ChnRes_t *)&pMVar5->stSubChnRes[0].stMhalIspInputCfg.eChGroupID;
    }
    pMVar3 = MI_ISP_PASS_GetPassCommonRes(pstChnRes,E_MI_ISP_PRE_PASSID);
    CamOsAtomicSet(&pMVar3->stAtomTask,0);
    pMVar3->stPassDbgInfo.bDumpPort = 0xff;
    iVar6 = 0;
    pMVar3->ePassId = E_MI_ISP_PRE_PASSID;
    pMVar3->chnId = pstChnRes->chnId;
    pMVar3->devId = pstChnRes->devId;
    pMVar3->u8InitAtomValue = pMVar8->stDevDbgAttr[MVar10].au8ChnMaxEnqTasks[pstChnRes->chnId];
    pMVar3->stInputPortRes[0].stInputBuffInfo.ePixelFormat = E_MI_SYS_PIXEL_FRAME_FORMAT_MAX;
    pMVar8 = g_stIspModRes.pstModuleDbgAttr;
    pMVar3->stInputPortRes[0].stBindSetting.u16BindMode = 1;
    pMVar3->stInputPortRes[0].stBindModeInfo.eModId = E_MI_MODULE_ID_MAX;
    pMVar2 = pMVar3;
    do
    {
        if (iVar6 == 0)
        {
            pMVar3->stOutputPortRes[0].stBindSetting.u16BindMode = 0;
        }
        else
            pMVar2->stOutputPortRes[0].stBindSetting.u16BindMode = 1;
        pMVar2->stOutputPortRes[0].stBindModeInfo.eModId = E_MI_MODULE_ID_MAX;
        iVar6 = iVar6 + 1;
        pMVar2->stOutputPortRes[0].stPortDebugInfo.bCrcCheck = pMVar8->stHWOutPortDbgAttr[0].bCrcCheck;
        pMVar2->stOutputPortRes[0].stPortDebugInfo.u32BaseFrameIdx = pMVar8->stHWOutPortDbgAttr[0].u32BaseFrameIdx;
        pMVar1 = g_stIspModRes.pstModuleDbgAttr;
        pMVar2 = (MI_ISP_IMPL_PassCommonRes_t *) pMVar2->stOutputPortRes[0].stOutputBuffInfo.stPlaneBuffInfo[1].phyAddr;
        pMVar8 = (MI_ISP_IMPL_ModuleDbglAttr_t *)&pMVar8->s32ForceOverlap;
    } while (iVar6 != 3);
    pMVar3->stPassSeg.eFrom = E_MHAL_ISP_SEG_NONE;
    pMVar3->stPassSeg.eTo = E_MHAL_ISP_SEG_NONE;
    pMVar3->u32NeedDropFrameCnt = pMVar1->u32DefaultDropNum;
    return 0;
}

static MI_S32 _MI_ISP_IMPL_GetMhalChnId(MI_ISP_DEV DevId, MI_ISP_CHANNEL MiChnId, MHalVpeSensorID_e eMhalSnrBindId, MI_U32 *pu32MhalChnId)
{
    MI_U32 MVar1;
    MI_ISP_IMPL_DevRes_t *pMVar2;

    if (g_stIspModRes.stDevRes[DevId].stMhalIspChnRes[MiChnId].bUsed == 0)
    {
        *pu32MhalChnId = MiChnId;
        g_stIspModRes.stDevRes[DevId].stMhalIspChnRes[MiChnId].bUsed = 1;
        g_stIspModRes.stDevRes[DevId].stMhalIspChnRes[*pu32MhalChnId].MainChnId = MiChnId;
        g_stIspModRes.stDevRes[DevId].stMhalIspChnRes[*pu32MhalChnId].eMhalSnrBindId = eMhalSnrBindId;
    }
    else
    {
        pMVar2 = g_stIspModRes.stDevRes + DevId;
        MVar1 = 4;
        do
        {
            if (pMVar2->stMhalIspChnRes[4].bUsed == 0)
            {
                *pu32MhalChnId = MVar1;
                g_stIspModRes.stDevRes[DevId].stMhalIspChnRes[MVar1].bUsed = 1;
                g_stIspModRes.stDevRes[DevId].stMhalIspChnRes[MVar1].eMhalSnrBindId = eMhalSnrBindId;
                g_stIspModRes.stDevRes[DevId].stMhalIspChnRes[MVar1].MainChnId = MiChnId;
                return 0;
            }
            MVar1 = MVar1 + 1;
            pMVar2 = (MI_ISP_IMPL_DevRes_t *)(pMVar2->stCallBackListHead + 1);
        } while (MVar1 != 8);
    }
    return 0;
}

static MI_S32 _MI_ISP_IMPL_ReleaseGroupId(MHalVpeIspChGroup_e eIspChGroup, MI_BOOL bCheckGroupCnt)
{
    if (eIspChGroup < E_ISP_GROUP_MAX)
    {
        g_stIspModRes.u8UseIspChGroupCnt[eIspChGroup]--;
        if (!bCheckGroupCnt)
        {
            g_stIspModRes.bUseIspChCroup[eIspChGroup] = FALSE;
        }
        else if (g_stIspModRes.u8UseIspChGroupCnt[eIspChGroup] == 0)
        {
            g_stIspModRes.bUseIspChCroup[eIspChGroup] = FALSE;
            g_stIspModRes.u32Sync3aType[eIspChGroup]  = 0;
        }
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_ISP_IMPL_SetSubChnSensorId(MI_U8 *pu8SensorIdIndex, MI_U32 u32SensorMask, MHalVpeSensorID_e *peMhalSnrBindId)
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

void *MI_ISP_IMPL_MiSysMap(MS_PHYADDR u64PhyAddr, MS_U32 u32Size, MS_BOOL bCache)
{
    return g_mi_sys_internal_apis.mi_sys_Vmap(u64PhyAddr, u32Size, bCache);
}

MS_S32 MI_ISP_IMPL_MiSysFree(MHAL_ISP_DEV devId, MS_PHYADDR phyAddr)
{
    MI_ISP_DEV MVar1;
    MI_S32 MVar2;
    MI_ISP_DEV MVar3;

    MVar1 = g_stIspModRes.stDevRes[0].mainDevId;
    if (devId == 0)
    {
        MVar3 = g_stIspModRes.stDevRes[g_stIspModRes.stDevRes[0].mainDevId].devId;
        if (((g_stIspModRes.pstModuleDbgAttr)->stDevDbgAttr[MVar3].bProtectBuff == 1) && (phyAddr == (g_stIspModRes.pstModuleDbgAttr)->stDevDbgAttr[MVar3].phyProtectBuff))
            g_mi_sys_internal_apis.mi_sys_SetMiuProtect (0,3,(g_stIspModRes.pstModuleDbgAttr)->stDevDbgAttr[MVar3].s8IPClientId, (phyAddr + 0x1fff) & 0xffffffffffffe000, (phyAddr + (g_stIspModRes.pstModuleDbgAttr)->stDevDbgAttr[MVar3].u32ProtectBuffSize) & 0xffffffffffffe000,0);
        MVar2 = g_mi_sys_internal_apis.mi_sys_PrivateDevChnHeapFree (g_stIspModRes.stDevRes[MVar1].hMiDev,0,phyAddr);
        return MVar2;
    }
    DBG_ERR(898, "dev%d max %d err\n", devId, 1);
    return -0x5ff87ffd;
}

static MI_S32 _MI_ISP_IMPL_GetFreeGroupId(MHalVpeIspChGroup_e *peIspChGroup, MI_U32 u32Sync3aType)
{
    MI_S32              s32Ret      = MI_ERR_ISP_BUSY;
    MHalVpeIspChGroup_e eGroupId    = E_ISP_GROUP_NONE;
    MHalVpeIspChGroup_e eIspChGroup = E_ISP_GROUP_NONE;

    for (eGroupId = E_ISP_GROUP_ID0; eGroupId < E_ISP_GROUP_MAX; eGroupId++)
    {
        if (g_stIspModRes.bUseIspChCroup[eGroupId] == FALSE)
        {
            g_stIspModRes.bUseIspChCroup[eGroupId] = TRUE;
            g_stIspModRes.u32Sync3aType[eGroupId]  = u32Sync3aType;
            g_stIspModRes.u8UseIspChGroupCnt[eGroupId]++;
            eIspChGroup = eGroupId;
            s32Ret      = MI_SUCCESS;
            DBG_KMSG(279, "get croup id %d\n", eIspChGroup);
            break;
        }
        else if (g_stIspModRes.bUseIspChCroup[eGroupId] == TRUE && u32Sync3aType && g_stIspModRes.u32Sync3aType[eGroupId] == u32Sync3aType)
        {
            g_stIspModRes.u8UseIspChGroupCnt[eGroupId]++;
            eIspChGroup = eGroupId;
            s32Ret      = MI_SUCCESS;
            DBG_KMSG(279, "get croup id %d\n", eIspChGroup);
            break;
        }
    }
    *peIspChGroup = eIspChGroup;
    return s32Ret;
}

MS_S32 MI_ISP_IMPL_MiSysFlashCache(void *pVirtAddr, MS_U32 u32Size)
{
    MI_BUG_ON(0x39e, pVirtAddr == NULL);

    return g_mi_sys_internal_apis.mi_sys_VFlushInvCache(pVirtAddr, u32Size);
}

void MI_ISP_IMPL_MiSysUnMap(void *pVirtAddr)
{
    MI_BUG_ON(0x3aa, pVirtAddr == NULL);

    g_mi_sys_internal_apis.mi_sys_UnVmap(pVirtAddr);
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

static MI_S32 _MI_ISP_IMPL_FreeChannelMem(MI_ISP_DEV mainDevId, MI_ISP_CHANNEL chnId)
{
    MI_S32                s32Ret         = MI_SUCCESS;
    MI_ISP_IMPL_DevRes_t *pstDevRes      = &g_stIspModRes.stDevRes[mainDevId];
    MI_ISP_IMPL_DevRes_t *pstSubDevRes   = NULL;
    MI_U32 u32SubDevIndex = 0;

    for (u32SubDevIndex = 0; u32SubDevIndex < MI_ISP_MAX_DEVICE_NUM; u32SubDevIndex++)
    {
        pstSubDevRes = pstDevRes + u32SubDevIndex;
        if (pstSubDevRes->pstChnRes[chnId])
        {
            CamOsMemset(pstSubDevRes->pstChnRes[chnId], 0, sizeof(MI_ISP_IMPL_ChnRes_t));
            CamOsMemRelease(pstSubDevRes->pstChnRes[chnId]);
            pstSubDevRes->pstChnRes[chnId] = NULL;
        }
    }

    return s32Ret;
}

static MI_S32 _MI_ISP_IMPL_AllocChannelMem(MI_ISP_DEV mainDevId, MI_ISP_CHANNEL chnId)
{
    MI_S32                s32Ret         = MI_SUCCESS;
    MI_ISP_DEV            subDevId       = 0;
    MI_ISP_IMPL_DevRes_t *pstDevRes      = &g_stIspModRes.stDevRes[mainDevId];
    MI_ISP_IMPL_DevRes_t *pstSubDevRes   = NULL;
    MI_ISP_IMPL_ChnRes_t *pstSubChnRes   = NULL;
    MI_U32 u32SubDevIndex = 0;

    for (u32SubDevIndex = 0; u32SubDevIndex < MI_ISP_MAX_DEVICE_NUM; u32SubDevIndex++)
    {
        pstSubDevRes                   = &g_stIspModRes.stDevRes[mainDevId + u32SubDevIndex];
        subDevId                       = pstDevRes->devId;
        pstSubDevRes->pstChnRes[chnId] = CamOsMemAlloc(sizeof(MI_ISP_IMPL_ChnRes_t));
        pstSubChnRes                   = pstSubDevRes->pstChnRes[chnId];
        if (pstSubChnRes == NULL)
        {
            DBG_ERR(1656, "dev %d chnid %d, Alloc fail\n", subDevId, chnId);
            s32Ret = MI_ERR_ISP_NOMEM;
            break;
        }

        CamOsMemset(pstSubChnRes, 0, sizeof(MI_ISP_IMPL_ChnRes_t));
        pstSubChnRes->devId = subDevId;
        pstSubChnRes->chnId = chnId;
    }

    return s32Ret;
}

static MI_S32 _MI_ISP_IMPL_CheckChnAllTaskDone(MI_ISP_IMPL_DevRes_t *pstDevRes, MI_ISP_IMPL_ChnRes_t *pstChnRes)
{
    MI_BOOL bVar1;
    int iVar2;
    int iVar3;
    CamOsAtomic_t *p0;
    CamOsAtomic_t *p0_00;
    CamOsAtomic_t *p0_01;
    int iVar4;

    p0_00 = &pstChnRes->stIspUserPassRes.stPassCommonRes.stAtomTask;
    p0_01 = &pstChnRes->stIspPostPassRes.stPassCommonRes.stAtomTask;
    iVar4 = 0x32;
    do
    {
        iVar2 = CamOsAtomicRead(&pstDevRes->stDevAtomRealtimeBind);
        if (iVar2 < 2)
        {
            iVar2 = CamOsAtomicRead(&pstChnRes->stIspPrePassRes.stPassCommonRes.stAtomTask);
            bVar1 = 0;
            if (iVar2 != 0)
            {
                g_mi_sys_internal_apis.mi_sys_NotifyWakeupISREvent(pstDevRes->hMiDev,0,-1,0);
                bVar1 = 1;
            }
        }
        else
        {
            p0 = pstDevRes->stDevEnqAtom;
            iVar2 = 0;
            do
            {
                iVar3 = CamOsAtomicRead(p0);
                p0 = p0 + 1;
                iVar2 = iVar2 + iVar3;
            } while (p0 != (CamOsAtomic_t *)&pstDevRes->bMultiSnrDrop);
            bVar1 = 0;
            if (iVar2 != 0)
                bVar1 = 1;
        }
        iVar2 = CamOsAtomicRead(p0_00);
        if (iVar2 != 0)
        {
            g_mi_sys_internal_apis.mi_sys_NotifyWakeupISREvent(pstDevRes->hMiDev,1,-1,0);
            bVar1 = 1;
        }
        iVar2 = CamOsAtomicRead(p0_01);
        if (iVar2 == 0)
        {
            if (!bVar1)
                return 0;
        }
        else
            g_mi_sys_internal_apis.mi_sys_NotifyWakeupISREvent(pstDevRes->hMiDev,2,-1,0);
        CamOsMsSleep(0x14);
        iVar4 = iVar4 + -1;
    } while (iVar4 != 0);
    iVar4 = CamOsAtomicRead(&pstChnRes->stIspPrePassRes.stPassCommonRes.stAtomTask);
    iVar2 = CamOsAtomicRead(p0_00);
    iVar3 = CamOsAtomicRead(p0_01);
    DBG_WRN(508, "dev%d, chn%d, try 1s, atom not ==0. pre %d, user %d, post %d\n", pstDevRes->devId, pstChnRes->chnId, iVar4, iVar2, iVar3);
    return 0;
}

MS_S32 MI_ISP_IMPL_MiSysAlloc(MHAL_ISP_DEV devId, MS_U8 *pu8Name, MS_U32 u32Size, MS_PHYADDR *phyAddr)
{
    MI_ISP_DEV MVar1;
    MI_ISP_DEV MVar2;
    MI_ISP_IMPL_ModuleDbglAttr_t *pMVar3;
    char *pcVar4;
    int iVar5;
    MI_S32 MVar6;
    u32 uVar7;
    MI_ISP_DEV MVar8;

    pMVar3 = g_stIspModRes.pstModuleDbgAttr;
    MVar2 = g_stIspModRes.stDevRes[0].mainDevId;
    MVar1 = g_stIspModRes.stDevRes[0].devId;
    if (devId == 0)
    {
        MVar8 = g_stIspModRes.stDevRes[g_stIspModRes.stDevRes[0].mainDevId].devId;
        if (phyAddr == NULL)
            MI_SYS_Proc_BugOn(0x35a);
        pcVar4 = (char *)pu8Name;
        if (pu8Name == NULL)
            pcVar4 = "isp-mhal";
        MVar6 = g_mi_sys_internal_apis.mi_sys_PrivateDevChnHeapAlloc (g_stIspModRes.stDevRes[MVar2].hMiDev,0,NULL,(MI_U8 *)pcVar4,u32Size, phyAddr,0);
        if ((pMVar3->stDevDbgAttr[MVar1].bProtectBuff == 1) && (pu8Name != NULL))
        {
            iVar5 = CamOsStrncmp((char *)pu8Name,(char *)pMVar3->stDevDbgAttr[MVar8].s8ProtectBuffName,0x80);
            if (iVar5 == 0)
            {
                uVar7 = (u32)*phyAddr;
                iVar5 = *(int *)((int)phyAddr + 4);
                g_mi_sys_internal_apis.mi_sys_SetMiuProtect (0,3,pMVar3->stDevDbgAttr[MVar8].s8IPClientId, (((u64)(u32)(iVar5 + (u32)(0xffffe000 < uVar7)) << 32) | (u32)(uVar7 + 0x1fff)) & 0xffffffffffffe000, (((u64)(u32)(iVar5 + (u32)((u32)(uVar7) + (u32)(u32Size) < (u32)(uVar7))) << 32) | (u32)(uVar7 + u32Size)) & 0xffffffffffffe000,1);
                pMVar3->stDevDbgAttr[MVar8].u32ProtectBuffSize = u32Size;
                *(u32 *)&pMVar3->stDevDbgAttr[MVar8].phyProtectBuff = uVar7;
                *(int *)((int)&pMVar3->stDevDbgAttr[MVar8].phyProtectBuff + 4) = iVar5;
            }
        }
    }
    else
    {
        MVar6 = -0x5ff87ffd;
        DBG_ERR(848, "dev%d max %d err \n", devId, 1);
    }
    return MVar6;
}

static MI_S32 _MI_ISP_IMPL_PerformCallBackList(MI_ISP_IMPL_DevRes_t *pstDevRes, MI_ISP_IMPL_CallBackList_t *pstCallBackList)
{
    MI_ISP_IMPL_InternalCallBackParam_t *pstPos        = NULL;
    MI_ISP_IMPL_InternalCallBackParam_t *pstPosN       = NULL;
    MI_ISP_IMPL_DevDbgAttr_t *           pstDevDbgAttr = NULL;

    if (!CAM_OS_LIST_EMPTY(&pstCallBackList->stCBListHead))
    {
        pstDevDbgAttr = &g_stIspModRes.pstModuleDbgAttr->stDevDbgAttr[pstDevRes->devId];
        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstPos, pstPosN, &pstCallBackList->stCBListHead, stCallBackList)
        {
            if (pstPos)
            {
                CamOsSpinLockIrqSave(&pstCallBackList->stCBSpinLock);
                MI_ISP_DBG(pstDevDbgAttr->u32Dbglev, 0x4, 208, "pfnCallBackFunc %px, data %llu\n", pstPos->stCallBackParam.pfnCallBackFunc,
                           pstPos->stCallBackParam.u64Data);
                pstPos->stCallBackParam.pfnCallBackFunc(pstPos->stCallBackParam.u64Data);
                CamOsSpinUnlockIrqRestore(&pstCallBackList->stCBSpinLock);
            }
        }
    }
    return MI_SUCCESS;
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

MI_S32 MI_ISP_IMPL_GetChnParam(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_ISP_ChnParam_t *pstChnParam)
{
    MI_S32                   s32Ret        = MI_SUCCESS;
    MI_ISP_IMPL_ChnRes_t *pstMainChnRes = NULL;
    MI_ISP_IMPL_SubChnRes_t *pstSubChnRes  = NULL;

    if (pstChnParam == NULL)
    {
        DBG_ERR(2215, "null pointer err\n");
        return MI_ERR_ISP_NULL_PTR;
    }

    DBG_ENTER(2216, "dev %d, chn %d\n", devId, chnId);

    if (MI_ISP_CHECK_DevChnCreate(devId, chnId) != MI_SUCCESS)
    {
        DBG_ERR(2220, "Dev %d, chn %d, not create \n", devId, chnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    pstMainChnRes = g_stIspModRes.stDevRes[devId].pstChnRes[chnId];
    MI_ISP_IMPL_LockChn(pstMainChnRes);
    pstSubChnRes = &pstMainChnRes->stSubChnRes[0];
    CamOsMemcpy(pstChnParam, &pstSubChnRes->stOrgIspChnParam, sizeof(MI_ISP_ChnParam_t));
    MI_ISP_IMPL_UnLockChn(pstMainChnRes);

    DBG_EXIT_OK(2232, "get chnparam hdr %d, 3dnr %d, mirror %d, flip %d, rot %d\n", pstChnParam->eHDRType, pstChnParam->e3DNRLevel,
                pstChnParam->bMirror, pstChnParam->bFlip, pstChnParam->eRot);

    return s32Ret;
}

MI_S32 MI_ISP_IMPL_SkipFrame(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_U32 u32FrameNum)
{
    MI_ISP_IMPL_ChnRes_t *       pstChnRes        = NULL;
    MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes = NULL;

    DBG_ENTER(0xcab, "dev%d, chnl%d, SkipFrameNum %d \n", devId, chnId, u32FrameNum);
    if (MI_ISP_CHECK_DevChnCreate(devId, chnId) != MI_SUCCESS)
    {
        DBG_ERR(0xcaf, "Dev %d, chn %d, not create \n", devId, chnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    pstChnRes = g_stIspModRes.stDevRes[devId].pstChnRes[chnId];
    MI_ISP_IMPL_LockChn(pstChnRes);
    pstPassCommonRes                      = MI_ISP_PASS_GetPassCommonRes(pstChnRes, pstChnRes->eLastConfigPass);
    pstPassCommonRes->u32NeedDropFrameCnt = u32FrameNum;
    MI_ISP_IMPL_UnLockChn(pstChnRes);
    DBG_EXIT_OK(0xcba, "");
    return MI_SUCCESS;
}

static void _MI_ISP_IMPL_Isr(MI_U32 irq, void *data)
{
    MI_ISP_IMPL_DevRes_t *    pstDevRes     = data;
    MI_ISP_IMPL_DevDbgAttr_t *pstDevDbgAttr = &g_stIspModRes.pstModuleDbgAttr->stDevDbgAttr[pstDevRes->devId];
    MI_ISP_IMPL_DevRes_t *    pstMainDevRes = &g_stIspModRes.stDevRes[pstDevRes->mainDevId];
    CommonIspIrqStatus_e      eIrqStatus;
    MI_U32                    u32NodeId = 0;
    MI_U64                    u64Time   = 0;
    CamOsTimespec_t           stTime;

    CamOsMemset(&eIrqStatus, 0, sizeof(CommonIspIrqStatus_e));
    eIrqStatus = CommonIspCheckIrq(pstDevRes->devId, pstDevRes->stIspIsrAttr.u32IrqEnMode);
    CamOsGetMonotonicTime(&stTime);
    u64Time = stTime.nSec * 1000000ULL + stTime.nNanoSec / 1000;
    MI_ISP_DBG(pstDevDbgAttr->u32Dbglev, 0x4, 0x28d, "dev%d irqstatus %d time %llu\n", pstDevRes->devId, eIrqStatus, u64Time);
    if (eIrqStatus != E_COMMON_ISP_IRQ_NONE)
    {
        if (eIrqStatus & E_COMMON_ISP_IRQ_VSYNC)
        {
            pstDevRes->stIspIsrAttr.u32VsyncCnt++;
            _MI_ISP_IMPL_PerformCallBackList(pstDevRes, &pstDevRes->stCallBackListHead[0]);
        }
        if (eIrqStatus & MI_ISP_IRQ_DROP_MASK)
        {
            if (pstDevRes->pstCmdQInf)
            {
                for (u32NodeId = 0; u32NodeId < MI_ISP_MAX_DROP_FENCE_NUM; u32NodeId++)
                {
                    if (pstDevRes->stIspDropFence[u32NodeId].bStatus == FALSE)
                    {
                        MI_U16 u16DropFence = MI_ISP_DRVCFG_ReadFence(pstDevRes->pstCmdQInf);

                        pstDevRes->stIspDropFence[u32NodeId].u16DropFence = u16DropFence;
                        pstDevRes->stIspDropFence[u32NodeId].bStatus      = TRUE;
                        break;
                    }
                }
                if (u32NodeId >= MI_ISP_MAX_DROP_FENCE_NUM)
                {
                    DBG_ERR(0x2b0, "drop list Full\n");
                }
            }
            pstDevRes->stIspIsrAttr.u32FrameDropCnt++;
        }
        if (eIrqStatus & E_COMMON_ISP_IRQ_CRC_FAIL)
        {
            pstDevRes->stIspIsrAttr.u32CrcFailCnt++;
        }
        if (eIrqStatus & E_COMMON_ISP_IRQ_RDMAVFC_FAIL)
        {
            pstDevRes->stIspIsrAttr.u32RDMAVFCFailCnt++;
        }
        if (eIrqStatus & E_COMMON_ISP_IRQ_3DNRVFC_FAIL)
        {
            pstDevRes->stIspIsrAttr.u323DNRVFCFailCnt++;
        }
        if (eIrqStatus & E_COMMON_ISP_IRQ_FIFOFULL)
        {
            pstDevRes->stIspIsrAttr.u32FifoFullCnt++;
        }
        if (eIrqStatus & (E_COMMON_ISP_IRQ_FRAMEDONE | MI_ISP_IRQ_DROP_MASK))
        {
            pstDevRes->stIspIsrAttr.u32FrameDoneCnt++;
            pstDevRes->stIspIsrAttr.eIspIrqStatus = eIrqStatus;
            CamOsGetMonotonicTime(&stTime);
            pstDevRes->stIspIsrAttr.u64FrameDoneTime = stTime.nSec * 1000000ULL + stTime.nNanoSec / 1000;
            _MI_ISP_IMPL_PerformCallBackList(pstDevRes, &pstDevRes->stCallBackListHead[1]);
            MI_ISP_DBG(pstDevDbgAttr->u32Dbglev, 0x4, 0x2d0, "isr dma done cnt %d,status %d, time %llu \n",
                       pstDevRes->stIspIsrAttr.u32FrameDoneCnt, eIrqStatus, pstDevRes->stIspIsrAttr.u64FrameDoneTime);
            g_mi_sys_internal_apis.mi_sys_GetCurPts(&pstDevRes->stIspIsrAttr.u64FrameDoneTime);
            if (pstDevRes->pstCmdQInf == NULL)
            {
                CamOsConditionWakeUpAll(&pstDevRes->stIspNoCmdqWaitDone);
            }
            g_mi_sys_internal_apis.mi_sys_NotifyWakeupISREvent(pstMainDevRes->hMiDev, E_MI_ISP_PRE_PASSID, -1, FALSE);
        }
    }
}

MI_S32 MI_ISP_IMPL_StartChannel(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId)
{
    MI_ISP_IMPL_ChnRes_t *pstChnRes = NULL;
    MI_ISP_IMPL_DevRes_t *pstDevRes = NULL;
    MI_S32                s32Ret    = MI_SUCCESS;

    DBG_ENTER(2407, "dev %d, chn %d start\n", devId, chnId);
    if (MI_ISP_CHECK_DevChnCreate(devId, chnId) != MI_SUCCESS)
    {
        DBG_ERR(2411, "Dev %d, chn %d, not create \n", devId, chnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    pstDevRes = &g_stIspModRes.stDevRes[devId];
    pstChnRes = pstDevRes->pstChnRes[chnId];
    if (pstChnRes->bStart == FALSE)
    {
        MI_ISP_IMPL_LockChn(pstChnRes);
        CamOsAtomicIncReturn(&pstDevRes->stDevStartAtom);
        pstChnRes->bStart = TRUE;
        MI_ISP_PASS_SetEnqueueMsg(devId, chnId, pstChnRes->eFirstConfigPass, FALSE);
        MI_ISP_IMPL_UnLockChn(pstChnRes);
        s32Ret = g_mi_sys_internal_apis.mi_sys_EnableInputPort(pstDevRes->hMiDev, chnId, pstChnRes->eFirstPass, 0);
        MI_BUG_ON(2429, s32Ret != MI_SUCCESS);
        s32Ret = g_mi_sys_internal_apis.mi_sys_EnableChannel(pstDevRes->hMiDev, chnId);
        MI_BUG_ON(2432, s32Ret != MI_SUCCESS);
    }
    else
    {
        DBG_WRN(2436, "Dev %d, chn %d have start \n", devId, chnId);
    }
    DBG_EXIT_OK(2439, "\n");
    return MI_SUCCESS;
}

MI_S32 MI_ISP_IMPL_StopChannel(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId)
{
    u64 uVar1;
    s64 lVar2;
    MI_ISP_IMPL_ModuleDbglAttr_t *pMVar3;
    MI_S32 MVar5;
    MHAL_CMDQ_CmdqInterface_t *pMVar6;
    MS_S32 MVar7;
    void *pvVar8;
    int iVar9;
    MI_ISP_IMPL_ChnRes_t *pstChnnInfo;
    u32 uVar10;
    s64 lVar11;
    s64 lVar12;
    s64 lVar13;
    s64 lVar14;
    MI_ISP_DEV MVar15;
    MI_S32 local_5c;
    u64 local_58;
    u32 local_48;
    int local_44;
    CamOsTimespec_t stTime1;

    pMVar3 = g_stIspModRes.pstModuleDbgAttr;
    MVar15 = devId;
    DBG_ENTER(2451, "dev %d, chn %d stop\n", devId, chnId);
    CamOsGetMonotonicTime(&stTime1);
    uVar1 = (u64)(u32)stTime1.nSec;
    iVar9 = *(u32 *)((char *)&stTime1.nSec + 4) * 1000000;
    lVar11 = ((s64)(stTime1.nNanoSec) / (s64)(1000));
    lVar11 = lVar11 + (((u64)(u32)(iVar9 + (int)(uVar1 * 1000000 >> 0x20)) << 32) | (u32)((int)(uVar1 * 1000000)));
    MVar5 = MI_ISP_CHECK_DevChnCreate(devId,chnId);
    if (MVar5 == 0)
    {
        pstChnnInfo = g_stIspModRes.stDevRes[devId].pstChnRes[chnId];
        if (pstChnnInfo->bStart == 1)
        {
            MI_ISP_IMPL_LockChn(pstChnnInfo);
            CamOsAtomicDecReturn(&g_stIspModRes.stDevRes[devId].stDevStartAtom);
            pstChnnInfo->bStart = 0;
            if (pMVar3->bFlushBuffer == 0)
            {
                pMVar6 = g_stIspModRes.stDevRes[devId].pstCmdQInf;
                (*pMVar6->MHAL_CMDQ_CmdqResetEngine)(pMVar6);
                pMVar6 = g_stIspModRes.stDevRes[devId].pstCmdQInf;
                MVar7 = (*pMVar6->MHAL_CMDQ_CmdqGetSWDummyRegAddr)(pMVar6);
                pvVar8 = HAL_CMDQ_GetInternalApis();
                ((int (*)(MHAL_CMDQ_CmdqInterface_t *, u32, u32, u32, u32))*(void **)((int)pvVar8 + 0x54)) (g_stIspModRes.stDevRes[devId].pstCmdQInf,MVar7, g_stIspModRes.stDevRes[devId].u16TaskFence + 1,0xffff,0);
                pMVar6 = g_stIspModRes.stDevRes[devId].pstCmdQInf;
                (*pMVar6->MHAL_CMDQ_KickOffCmdq)(pMVar6);
            }
            MI_ISP_IMPL_UnLockChn(pstChnnInfo);
            g_mi_sys_internal_apis.mi_sys_NotifyWakeupISREvent (g_stIspModRes.stDevRes[devId].hMiDev,0,-1,0);
            CamOsGetMonotonicTime(&stTime1);
            *(u32 *)((char *)&local_58 + 4) = (int)((u64)(u32)stTime1.nSec * 1000000 >> 0x20);
            *(u32 *)&local_58 = (u32)((u64)(u32)stTime1.nSec * 1000000);
            local_58 = (((u64)(u32)(*(u32 *)((char *)&stTime1.nSec + 4) * 1000000 + *(u32 *)((char *)&local_58 + 4)) << 32) | (u32)((u32)local_58));
            lVar12 = ((s64)(stTime1.nNanoSec) / (s64)(1000));
            lVar12 = lVar12 + local_58;
            _MI_ISP_IMPL_CheckChnAllTaskDone(g_stIspModRes.stDevRes + devId,pstChnnInfo);
            CamOsGetMonotonicTime(&stTime1);
            *(u32 *)((char *)&local_58 + 4) = (int)((u64)(u32)stTime1.nSec * 1000000 >> 0x20);
            *(u32 *)&local_58 = (u32)((u64)(u32)stTime1.nSec * 1000000);
            local_58 = (((u64)(u32)(*(u32 *)((char *)&stTime1.nSec + 4) * 1000000 + *(u32 *)((char *)&local_58 + 4)) << 32) | (u32)((u32)local_58));
            lVar13 = ((s64)(stTime1.nNanoSec) / (s64)(1000));
            lVar13 = lVar13 + local_58;
            MVar5 = g_mi_sys_internal_apis.mi_sys_DisableInputPort (g_stIspModRes.stDevRes[devId].hMiDev,(MI_U16)chnId,0,0,1000);
            if (MVar5 != 0)
            {
                MVar15 = devId;
                DBG_WRN(2506, "Dev %d, Chn %d, mi_sys_DisableInputPort timeout\n", devId, chnId);
            }
            MVar5 = g_mi_sys_internal_apis.mi_sys_DisableChannel (g_stIspModRes.stDevRes[devId].hMiDev,(MI_U16)chnId);
            if (MVar5 != 0)
                MI_SYS_Proc_BugOn(0x9cc);
            MI_ISP_PASS_SetEnqueueMsg(devId,chnId,pstChnnInfo->eFirstConfigPass,0);
            CamOsGetMonotonicTime(&stTime1);
            lVar14 = ((s64)(stTime1.nNanoSec) / (s64)(1000));
            lVar2 = (u64)(u32)stTime1.nSec * 1000000 + (((u64)(u32)(*(u32 *)((char *)&stTime1.nSec + 4) * 1000000) << 32) | (u32)((int)lVar14));
            uVar10 = (u32)lVar2;
            iVar9 = (int)((u64)lVar14 >> 0x20) + (int)((u64)lVar2 >> 0x20);
            devId = MVar15;
        }
        else
        {
            uVar10 = 0;
            iVar9 = 0;
            lVar13 = 0;
            DBG_WRN(2530, "Dev %d, chn %d have stop \n", devId, chnId);
            lVar12 = 0;
        }
        local_48 = (u32)lVar11;
        local_44 = (int)((u64)lVar11 >> 0x20);
        DBG_EXIT_OK(2535, "stop total %llu, reset %llu, checkalldone %llu, sysdisable %llu \n", (((u64)(u32)((iVar9 - local_44) - (u32)(uVar10 < local_48)) << 32) | (u32)(uVar10 - local_48)), lVar12 - lVar11, lVar13 - lVar12, (((u64)(u32)((iVar9 - (int)((u64)lVar13 >> 0x20)) - (u32)(uVar10 < (u32)lVar13)) << 32) | (u32)(uVar10 - (u32)lVar13)));
        local_5c = 0;
    }
    else
    {
        DBG_ERR(2456, "Dev %d, chn %d, not create \n", devId, chnId);
        local_5c = -0x5ff87ff8;
    }
    return local_5c;
}

MI_S32 MI_ISP_IMPL_SetOutputPortParam(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_ISP_PORT portId, MI_ISP_OutPortParam_t *pstOutPortParam)
{
    MI_ISP_IMPL_PassOutputRes_t *pMVar1;
    MI_U16 MVar2;
    u32 uVar4;
    MI_BOOL MVar5;
    MI_U16 MVar6;
    MI_ISP_BufferLayout_e MVar7;
    MI_S32 MVar8;
    MI_ISP_IMPL_ChnRes_t *pstChnRes;
    MI_ISP_IMPL_PassOutputRes_t *pstPassOutputPortRes;
    MI_SYS_WindowSize_t stOutputAlign;

    pstPassOutputPortRes = NULL;
    CamOsMemset(&stOutputAlign,0,4);
    if (pstOutPortParam == NULL)
    {
        MVar8 = -0x5ff87ffa;
        DBG_ERR(2550, "null pointer err\n");
    }
    else
    {
        DBG_ENTER(2551, "dev %d, chn %d, port%d, croprect(%d,%d,%d,%d), pixel %d Compress %d, layout %d\n", devId, chnId, portId, (u32)pstOutPortParam->stCropRect.u16X, (u32)pstOutPortParam->stCropRect.u16Y, (u32)pstOutPortParam->stCropRect.u16Width, (u32)pstOutPortParam->stCropRect.u16Height, pstOutPortParam->ePixelFormat, pstOutPortParam->eCompressMode, pstOutPortParam->eBufLayout);
        MVar8 = MI_ISP_CHECK_DevChnCreateOutputPortSupport(devId,chnId,portId);
        if (MVar8 == 0)
        {
            pstChnRes = g_stIspModRes.stDevRes[devId].pstChnRes[chnId];
            MVar8 = MI_ISP_CHECK_ModuleOutputParamValid(pstChnRes,portId,pstOutPortParam);
            if (MVar8 == 0)
            {
                DBG_WRN(2567, "dev %d chnid %d, port %d param invaild \n", devId, chnId, portId);
                MVar8 = 0;
            }
            else
            {
                MI_ISP_IMPL_LockChn(pstChnRes);
                MVar8 = MI_ISP_PASS_GetPassOutPortRes(pstChnRes,portId,&pstPassOutputPortRes);
                if (MVar8 == 0)
                {
                    MI_ISP_PLATFORM_GetOutputAlign(pstOutPortParam->ePixelFormat,pstOutPortParam->eCompressMode,&stOutputAlign);
                    pMVar1 = pstPassOutputPortRes;
                    pstPassOutputPortRes->stOrgOutPutParam.stCropRect.u16X = (pstOutPortParam->stCropRect.u16X + 1) & 0xfffe;
                    pstPassOutputPortRes->stOrgOutPutParam.stCropRect.u16Y = (pstOutPortParam->stCropRect.u16Y + 1) & 0xfffe;
                    uVar4 = ((u32)((u32)pstOutPortParam->stCropRect.u16Width) / (u32)((u32)stOutputAlign.u16Width));
                    MVar2 = (short)uVar4 * stOutputAlign.u16Width;
                    pMVar1->stOrgOutPutParam.stCropRect.u16Width = MVar2;
                    uVar4 = ((u32)((u32)pstOutPortParam->stCropRect.u16Height) / (u32)((u32)stOutputAlign.u16Height));
                    MVar6 = (short)uVar4 * stOutputAlign.u16Height;
                    pMVar1->stOrgOutPutParam.stCropRect.u16Height = MVar6;
                    if (MVar2 == 0)
                    {
                        MVar5 = 0;
                    }
                    else
                    {
                        MVar5 = 0;
                        if (MVar6 != 0)
                            MVar5 = 1;
                    }
                    pMVar1->bUserSet = MVar5;
                    pMVar1->stOrgOutPutParam.ePixelFormat = pstOutPortParam->ePixelFormat;
                    pMVar1->stOrgOutPutParam.eCompressMode = pstOutPortParam->eCompressMode;
                    MVar7 = pstOutPortParam->eBufLayout;
                    pMVar1->OutputPortId = portId;
                    pMVar1->stOrgOutPutParam.eBufLayout = MVar7;
                    MI_ISP_TRANS_ImplBufLayout(pstChnRes,portId,pstOutPortParam->eBufLayout,&pMVar1->eOrgIspBufLayout);
                    DBG_EXIT_OK(2605, "IspBufLayout %d\n", pstPassOutputPortRes->eOrgIspBufLayout);
                    MVar8 = 0;
                }
                else
                {
                    MVar8 = -0x5ff87ff8;
                    DBG_ERR(2575, "dev %d chnid %d, port %d get pass port failed\n", devId, chnId, portId);
                }
                MI_ISP_IMPL_UnLockChn(pstChnRes);
            }
        }
        else
        {
            MVar8 = -0x5ff87ff8;
            DBG_ERR(2558, "Dev %d, chn %d, not create \n", devId, chnId);
        }
    }
    return MVar8;
}

MI_S32 MI_ISP_IMPL_GetOutputPortParam(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_ISP_PORT portId, MI_ISP_OutPortParam_t *pstOutPortParam)
{
    MI_S32 MVar2;
    MI_ISP_IMPL_ChnRes_t *pstChnnInfo;
    MI_ISP_IMPL_PassOutputRes_t *pstPassOutputPortRes;

    pstPassOutputPortRes = NULL;
    if (pstOutPortParam == NULL)
    {
        MVar2 = -0x5ff87ffa;
        DBG_ERR(2619, "null pointer err\n");
    }
    else
    {
        DBG_ENTER(2620, "dev %d, chn %d, port%d\n", devId, chnId, portId);
        MVar2 = MI_ISP_CHECK_DevChnCreateOutputPortSupport(devId,chnId,portId);
        if (MVar2 == 0)
        {
            pstChnnInfo = g_stIspModRes.stDevRes[devId].pstChnRes[chnId];
            MI_ISP_IMPL_LockChn(pstChnnInfo);
            MVar2 = MI_ISP_PASS_GetPassOutPortRes(pstChnnInfo,portId,&pstPassOutputPortRes);
            if (MVar2 == 0)
            {
                CamOsMemcpy(pstOutPortParam,&pstPassOutputPortRes->stOrgOutPutParam,0x14);
                MI_ISP_IMPL_UnLockChn(pstChnnInfo);
                DBG_EXIT_OK(2643, "getoutput param crop(%d,%d,%d,%d), pixel %d, compress %d, layout %d\n", (u32)pstOutPortParam->stCropRect.u16X, (u32)pstOutPortParam->stCropRect.u16Y, (u32)pstOutPortParam->stCropRect.u16Width, (u32)pstOutPortParam->stCropRect.u16Height, pstOutPortParam->ePixelFormat, pstOutPortParam->eCompressMode, pstOutPortParam->eBufLayout);
                MVar2 = 0;
                goto LAB_6000b1f4;
            }
            DBG_ERR(2634, "dev %d chnid %d, port %d get pass port failed\n", devId, chnId, portId);
        }
        else
            DBG_ERR(2624, "Dev %d, chn %d, not create \n", devId, chnId);
        MVar2 = -0x5ff87ff8;
    }
LAB_6000b1f4:
    return MVar2;
}

MI_S32 MI_ISP_IMPL_EnableOutputPort(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_ISP_PORT portId)
{
    MI_ISP_IMPL_DevRes_t *       pstMainDevRes        = NULL;
    MI_ISP_IMPL_ChnRes_t *       pstMainChnRes        = NULL;
    MI_ISP_IMPL_PassOutputRes_t *pstPassOutputPortRes = NULL;
    MI_SYS_FrameBufExtraConfig_t stPortExtAlignCfg;
    MI_S32                       s32Ret            = MI_SUCCESS;
    MI_ISP_IMPL_PassId_e         ePassId           = E_MI_ISP_PRE_PASSID;
    MI_ISP_OutPortParam_t *pstOrgOutPutParam = NULL;
    MI_U16                       u16StrideAlign    = 1;

    CamOsMemset(&stPortExtAlignCfg, 0, sizeof(MI_SYS_FrameBufExtraConfig_t));
    DBG_ENTER(2664, "dev %d, chn %d, port%d Enable\n", devId, chnId, portId);

    if (MI_ISP_CHECK_DevChnCreateOutputPortSupport(devId, chnId, portId) != MI_SUCCESS)
    {
        s32Ret = MI_ERR_ISP_NOT_SUPPORT;
        DBG_ERR(2668, "Dev %d, chn %d, not create \n", devId, chnId);
        return s32Ret;
    }

    pstMainDevRes = &g_stIspModRes.stDevRes[devId];
    pstMainChnRes = pstMainDevRes->pstChnRes[chnId];
    MI_ISP_IMPL_LockChn(pstMainChnRes);

    if (MI_ISP_PASS_GetPassOutPortRes(pstMainChnRes, portId, &pstPassOutputPortRes) != MI_SUCCESS)
    {
        DBG_ERR(2680, "dev %d chnid %d, port %d get pass port failed\n", devId, chnId, portId);
        s32Ret = MI_ERR_ISP_NOT_SUPPORT;
        goto EXIT;
    }

    if (pstPassOutputPortRes->bEnable == FALSE)
    {
        ePassId = pstMainChnRes->stOutPortRes[portId].ePassId;
        if (portId == E_MI_ISP_OUTPUTPORT2_IR)
        {
            g_mi_sys_internal_apis.mi_sys_SetOutputPortBufClearConf(pstMainDevRes->hMiDev, chnId, ePassId, E_MI_ISP_OUTPUTPORT2_IR, TRUE);
        }

        s32Ret = g_mi_sys_internal_apis.mi_sys_EnableOutputPort(pstMainDevRes->hMiDev, chnId, ePassId, portId);
        MI_BUG_ON(2701, s32Ret != MI_SUCCESS);

        if (portId != E_MI_ISP_OUTPUTPORT0_REALSCL && portId != E_MI_ISP_OUTPUTPORT3_REALLDC)
        {
            pstOrgOutPutParam = &pstPassOutputPortRes->stOrgOutPutParam;
            MI_ISP_PLATFORM_GetStrideAlign(pstOrgOutPutParam->ePixelFormat, pstOrgOutPutParam->eCompressMode, &u16StrideAlign);
            stPortExtAlignCfg.u16BufHAlignment      = u16StrideAlign;
            stPortExtAlignCfg.u16BufVAlignment      = 2;
            stPortExtAlignCfg.bClearPadding         = FALSE;
            stPortExtAlignCfg.u16BufChromaAlignment = 0;
            g_mi_sys_internal_apis.mi_sys_SetOutputPortBufExtConf(pstMainDevRes->hMiDev, chnId, ePassId, portId, &stPortExtAlignCfg);
        }

        pstPassOutputPortRes->bEnable      = TRUE;
        pstPassOutputPortRes->OutputPortId = portId;
    }
    else
    {
        DBG_WRN(2721, "Dev %d, Chn %d, port %d, have enable \n", devId, chnId, portId);
    }
    DBG_EXIT_OK(2724, "\n");

EXIT:
    MI_ISP_IMPL_UnLockChn(pstMainChnRes);
    return s32Ret;
}

MI_S32 MI_ISP_IMPL_DisableOutputPort(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_ISP_PORT portId)
{
    MI_S32 MVar2;
    MI_S32 MVar3;
    MI_ISP_IMPL_ChnRes_t *pstChnRes;
    MI_ISP_IMPL_PassOutputRes_t *pstPassOutputPortRes;

    pstPassOutputPortRes = NULL;
    DBG_ENTER(2739, "dev %d, chn %d, port%d Disable\n", devId, chnId, portId);
    MVar2 = MI_ISP_CHECK_DevChnCreateOutputPortSupport(devId,chnId,portId);
    if (MVar2 == 0)
    {
        pstChnRes = g_stIspModRes.stDevRes[devId].pstChnRes[chnId];
        MVar2 = MI_ISP_PASS_GetPassOutPortRes(pstChnRes,portId,&pstPassOutputPortRes);
        if (MVar2 == 0)
        {
            MVar2 = 0;
            if (pstPassOutputPortRes->bEnable == 0)
            {
                DBG_WRN(2759, "Dev %d, Chn %d, port %d, have disable \n", devId, chnId, portId);
            }
            else
            {
                MI_ISP_IMPL_LockChn(pstChnRes);
                pstPassOutputPortRes->bEnable = 0;
                MI_ISP_IMPL_UnLockChn(pstChnRes);
                MVar3 = g_mi_sys_internal_apis.mi_sys_DisableOutputPort (g_stIspModRes.stDevRes[devId].hMiDev,(MI_U16)chnId,0,(MI_U8)portId, 1000);
                if (MVar3 != 0)
                    DBG_WRN(2771, "Dev %d, chnId %d, port %d, mi_sys_DisableOutputPort timeout\n", devId, chnId, portId);
                DBG_EXIT_OK(2774, "\n");
            }
            goto LAB_6000b5fa;
        }
        DBG_ERR(2753, "dev %d chnid %d, port %d get pass port failed\n", devId, chnId, portId);
    }
    else
        DBG_ERR(2743, "Dev %d, chn %d, not create \n", devId, chnId);
    MVar2 = -0x5ff87ff8;
LAB_6000b5fa:
    return MVar2;
}

MI_S32 MI_ISP_IMPL_SetChnParam(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_ISP_ChnParam_t *pstChnParam)
{
    MI_S32                       s32Ret           = MI_SUCCESS;
    MI_ISP_IMPL_ChnRes_t *       pstMainChnRes    = NULL;
    MI_ISP_IMPL_ChnRes_t *       pstChnRes        = NULL;
    MI_ISP_IMPL_SubChnRes_t *    pstSubChnRes     = NULL;
    MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes = NULL;
    MI_U32                       u32PlaneIndex    = 0;

    if (pstChnParam == NULL)
    {
        DBG_ERR(2104, "null pointer err\n");
        return MI_ERR_ISP_NULL_PTR;
    }
    DBG_ENTER(2105,
              "dev %d, chn %d, hdr %d, 3dnr %d, mirror %d, flip %d, rot %d, bY2b %d, HDRFusionType %d, HDRExposureMask %d\n", devId, chnId,
              pstChnParam->eHDRType, pstChnParam->e3DNRLevel, pstChnParam->bMirror, pstChnParam->bFlip, pstChnParam->eRot,
              pstChnParam->bY2bEnable, pstChnParam->eHDRFusionType, pstChnParam->u16HDRExposureMask);
    if (MI_ISP_CHECK_DevChnCreate(devId, chnId) != MI_SUCCESS)
    {
        DBG_ERR(2112, "Dev %d, chn %d, not create \n", devId, chnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    if (MI_ISP_CHECK_ChnParamValid(devId, chnId, pstChnParam) != MI_SUCCESS)
    {
        DBG_ERR(2119, "dev %d chnid %d, param invaild\n", devId, chnId);
        return MI_ERR_ISP_ILLEGAL_PARAM;
    }

    pstMainChnRes = g_stIspModRes.stDevRes[devId].pstChnRes[chnId];
    MI_ISP_IMPL_LockChn(pstMainChnRes);
    if (pstMainChnRes->bStart == TRUE)
    {
        DBG_ERR(2129, "dev %d chnid %d, need stopchannel before SetChnParm \n", devId, chnId);
        s32Ret = MI_ERR_ISP_NOT_SUPPORT;
        goto EXIT;
    }
    for (u32PlaneIndex = 0; u32PlaneIndex < pstMainChnRes->u32MultidevTotalPlanenum; u32PlaneIndex++)
    {
        MHalVpeIspRotationType_e enRotType = E_MHAL_ISP_ROTATION_Off;

        MI_ISP_PASS_GetSubChnResFromPlaneIndex(pstMainChnRes, u32PlaneIndex, &pstSubChnRes);
        MI_ISP_TRANS_RotToMhalType(pstChnParam, &enRotType);
        if ((pstSubChnRes->stMhalIspInputCfg.u323DNRLevel && pstChnParam->e3DNRLevel == E_MI_ISP_3DNR_LEVEL_OFF)
            || (pstSubChnRes->stMhalIspRotCfg.enRotType && enRotType == E_MHAL_ISP_ROTATION_Off))
        {
            pstChnRes        = g_stIspModRes.stDevRes[devId].pstChnRes[chnId];
            pstPassCommonRes = MI_ISP_PASS_GetPassCommonRes(pstChnRes, E_MI_ISP_PRE_PASSID);
            CamOsMemcpy(&pstSubChnRes->stIspChnParam, pstChnParam, sizeof(MI_ISP_ChnParam_t));
            MI_ISP_DRVCFG_InputCfg(pstChnRes, pstSubChnRes, &pstPassCommonRes->stInputPortRes[0].stInputBuffInfo,
                                   &pstPassCommonRes->stInputPortRes[0]);
        }
        CamOsMemcpy(&pstSubChnRes->stOrgIspChnParam, pstChnParam, sizeof(MI_ISP_ChnParam_t));
    }
    DBG_EXIT_OK(2200, "\n");

EXIT:
    MI_ISP_IMPL_UnLockChn(pstMainChnRes);
    return s32Ret;
}

void *_MI_ISP_IMPL_TransIspUserBufToKernel(void *puser)
{
    MI_ISP_IMPL_IqApiBuffHashEntry_t *pHashEntry = NULL;

    CamOsTsemDown(&g_stIspModRes.stIqApiData_hash_semphore);
    CAM_OS_HASH_FOR_EACH_POSSIBLE(g_mi_isp_IqApiParam_buf_hash, pHashEntry, hentry, (unsigned long)puser)
    {
        if (pHashEntry->user_ptr == puser)
        {
            CamOsTsemUp(&g_stIspModRes.stIqApiData_hash_semphore);
            return pHashEntry->kern_ptr;
        }
    }
    CamOsTsemUp(&g_stIspModRes.stIqApiData_hash_semphore);

    return NULL;
}

MI_ISP_IMPL_IqApiBuffHashEntry_t *_MI_ISP_IMPL_FindIqApiBuffHashEntry(void *puser)
{
    MI_ISP_IMPL_IqApiBuffHashEntry_t *pHashEntry = NULL;

    CamOsTsemDown(&g_stIspModRes.stIqApiData_hash_semphore);
    CAM_OS_HASH_FOR_EACH_POSSIBLE(g_mi_isp_IqApiParam_buf_hash, pHashEntry, hentry, (unsigned long)puser)
    {
        if (pHashEntry->user_ptr == puser)
        {
            CamOsTsemUp(&g_stIspModRes.stIqApiData_hash_semphore);
            return pHashEntry;
        }
    }
    CamOsTsemUp(&g_stIspModRes.stIqApiData_hash_semphore);
    return NULL;
}

int mhal_isp_insmod(void)
{
    CamOsPrintf("mhal module [%s] init\n","isp");
    DRV_ISRCB_EarlyInit();
    DRV_ISP_MODULE_IspDriverInit();
    LIBCAMERA_MODULE_DriverInit();
    return 0;
}

void mhal_isp_rmmod(void)
{
    IspMLoadReleaseModule();
    LIBCAMERA_MODULE_DriverExit();
    DRV_ISP_MODULE_IspDriverExit();
}

MI_S32 MI_ISP_IMPL_Insmod(void)
{
    MI_ISP_ModDbgParams_t *pMVar1;
    MI_S32 MVar2;
    MI_ISP_IMPL_IqApiData_t *p0;
    int iVar3;
    MI_U32 u32ClkRate;

    u32ClkRate = 0;
    CamOsMemset(&g_stIspModRes,0,0x230);
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_ISP","isp_clk",2,&u32ClkRate);
    if (u32ClkRate != 0)
        DRV_ISP_CLK_PreSetClkRate(u32ClkRate);
    mhal_isp_insmod();
    p0 = g_stIspModRes.stDevRes[0].stSetIqApiData;
    iVar3 = 0;
    do
    {
        CamOsTsemInit((void **)p0,1);
        iVar3 = iVar3 + 1;
        CamOsTsemInit((void **)(p0 + 8),1);
        p0 = p0 + 1;
    } while (iVar3 != 8);
    gp_stIspModDbgParams = CamOsMemAlloc(0xbc);
    if (gp_stIspModDbgParams == NULL)
    {
        DBG_ERR(1091, "alloc fail \n");
        MVar2 = -0x5ff87ff4;
    }
    else
    {
        CamOsMemset(gp_stIspModDbgParams,0,0xbc);
        gp_stIspModDbgParams->pstIspModRes = &g_stIspModRes;
        pMVar1 = gp_stIspModDbgParams;
        gp_stIspModDbgParams->pIspRoot = g_IspRoot;
        pMVar1->pstChipInfo = &g_stChipInfo;
        pMVar1->pu32IspHalLogFlag = &g_u32IspHalLogFlag;
        pMVar1->ptBakMloadHandle = &g_tBakMloadHandle;
        pMVar1->pnIspDbgSkipFuncFlag = &g_nIspDbgSkipFuncFlag;
        pMVar1->pstCommonIspDev = g_stCommonIspDev;
        pMVar1->pstIspInts = g_stIspInts;
        pMVar1->pstIspFrameIntervalInfo = &g_stIspFrameIntervalInfo;
        pMVar1->pstIspIrqTS = &g_stIspIrqTS;
        pMVar1->pu32IspIrqLineCnt = (MI_U32 (*) [1] [7] [16])g_u32IspIrqLineCnt;
        pMVar1->pu32IspIrqLineCntStats = (MI_U32 (*) [1] [7] [16] [16])g_u32IspIrqLineCntStats;
        pMVar1->pu16IspFrameModeEn = g_u16IspFrameModeEn;
        pMVar1->pu16IspChMap = g_u16IspChMap;
        pMVar1->pu32IspFrameDoneIntCnt = (MI_U32 (*) [1] [4])g_u32IspFrameDoneIntCnt;
        pMVar1->pu32IspFrameDonePeriod = (MI_U32 (*) [1] [4])g_u32IspFrameDonePeriod;
        pMVar1->pstDrvIspHnd = &g_stDrvIspHnd;
        pMVar1->pstIspProcfsOps = (MI_ISP_ProcfsOps_t *)(pMVar1 + 1);
        pMVar1[1].pstIspModRes = (MI_ISP_IMPL_ModuleRes_t *)MI_ISP_PASS_IsSkip;
        pMVar1[1].pstIspProcfsOps = (MI_ISP_ProcfsOps_t *)MI_ISP_PASS_GetPassCommonRes;
        pMVar1[1].pstDrvIspHnd = (DrvIspHandle_t (*) [1])MI_ISP_IMPL_StopChannel;
        pMVar1[1].pstChipInfo = (ChipInfo_t *)MI_ISP_IMPL_StartChannel;
        pMVar1[1].pIspRoot = (char *)MI_ISP_IMPL_EnableOutputPort;
        pMVar1[1].pu32IspHalLogFlag = (MI_U32 *)MI_ISP_IMPL_DisableOutputPort;
        pMVar1[1].pnIspDbgSkipFuncFlag = (MI_U32 *)MI_ISP_IMPL_SkipFrame;
        pMVar1[1].ptBakMloadHandle = (MLOAD_HANDLE (*) [32])MI_ISP_IMPL_GetChnParam;
        pMVar1[1].pstCommonIspDev = (CommonIspDev_t *)MI_ISP_IMPL_SetChnParam;
        pMVar1[1].pstIspInts = (IspIsrStatis_t *)MI_ISP_IMPL_GetOutputPortParam;
        pMVar1[1].pstIspFrameIntervalInfo = (IspFrameIntervalInfo_t (*) [1] [7] [16])MI_ISP_IMPL_SetOutputPortParam;
        pMVar1[1].pstIspIrqTS = (IspIrqTimeStamp_t (*) [1] [7])MI_ISP_TRANS_FuncToPassId;
        pMVar1[1].pu32IspIrqLineCnt = (MI_U32 (*) [1] [7] [16])MI_ISP_IMPL_LockChn;
        pMVar1[1].pu32IspIrqLineCntStats = (MI_U32 (*) [1] [7] [16] [16])MI_ISP_IMPL_UnLockChn;
        pMVar1[1].pu16IspFrameModeEn = (MI_U16 *)COMMON_ISP_Close;
        pMVar1[1].pu16IspChMap = (MI_U16 *)COMMON_ISP_PROC_ConfigDataGen;
        pMVar1[1].pu32IspFrameDoneIntCnt = (MI_U32 (*) [1] [4])DRV_ISP_CLK_GetClkRate;
        pMVar1[1].pu32IspFrameDonePeriod = (MI_U32 (*) [1] [4])DRV_ISP_CLK_GetRateByIdx;
        pMVar1[2].pstIspModRes = (MI_ISP_IMPL_ModuleRes_t *)DRV_ISP_CLK_GetClkDfs;
        pMVar1[2].pstIspProcfsOps = (MI_ISP_ProcfsOps_t *)DRV_ISP_CLK_SetClkRate;
        pMVar1[2].pstDrvIspHnd = (DrvIspHandle_t (*) [1])DRV_ISP_PROXY_IpReset;
        pMVar1[2].pstChipInfo = (ChipInfo_t *)LIBCAMERA_IspMidGetHdrRingDivider;
        pMVar1[2].pIspRoot = (char *)LIBCAMERA_IspMidSetHdrRingDivider;
        pMVar1[2].pu32IspHalLogFlag = (MI_U32 *)IspMLoadTableGet;
        pMVar1[2].ptBakMloadHandle = (MLOAD_HANDLE (*) [32])BufPoolGetMaxUsed;
        pMVar1[2].pnIspDbgSkipFuncFlag = (MI_U32 *)IspLogSetEn;
        pMVar1[2].pstCommonIspDev = (CommonIspDev_t *)CameraDebugSetControlFlag;
        pMVar1[2].pstIspInts = (IspIsrStatis_t *)HalIspMaskIntAll;
        pMVar1[2].pstIspFrameIntervalInfo = (IspFrameIntervalInfo_t (*) [1] [7] [16])DrvIspMloadRead;
        g_mi_sys_internal_apis.mi_sys_Debug_InitMod(E_MI_MODULE_ID_ISP,pMVar1);
        MVar2 = 0;
    }
    return MVar2;
}

MI_S32 MI_ISP_IMPL_Rmmod(void)
{
    MI_ISP_IMPL_IqApiData_t *p0;
    int iVar1;

    mhal_isp_rmmod();
    iVar1 = 0;
    p0 = g_stIspModRes.stDevRes[0].stSetIqApiData;
    CamOsMemRelease(gp_stIspModDbgParams);
    gp_stIspModDbgParams = NULL;
    do
    {
        iVar1 = iVar1 + 1;
        CamOsTsemDeinit((void **)p0);
        CamOsTsemDeinit((void **)(p0 + 8));
        p0 = p0 + 1;
    } while (iVar1 != 8);
    return 0;
}

MI_S32 MI_ISP_IMPL_Init(void)
{
    u32 uVar3;
    MI_S32 MVar4;
    CamOsThreadAttrb_t stDumpTaskThreadAttr;

    CamOsMemset(&stDumpTaskThreadAttr,0,0x14);
    DBG_ENTER(1181, "");
    if (g_stIspModRes.u32InitCnt == 0)
    {
        g_stIspModRes.u32InitCnt = g_stIspModRes.u32InitCnt + 1;
        g_stIspModRes.u32ChipRevision = CamOsChipRevision();
        g_stIspModRes.eCurrChipIdx = mi_sys_GetPlatFormIdx();
        CamOsPrintf("chipidx %d, revision %d \n", g_stIspModRes.eCurrChipIdx, g_stIspModRes.u32ChipRevision);
        if ((g_stIspModRes.stDevRes[0].stCallBackListHead[0].stCBListHead.pNext == NULL) || (g_stIspModRes.stDevRes[0].stCallBackListHead[0].stCBListHead.pPrev == NULL ))
            CAM_OS_INIT_LIST_HEAD((struct CamOsListHead_t *)&g_stIspModRes);
        if ((g_stIspModRes.stDevRes[0].stCallBackListHead[1].stCBListHead.pNext == NULL) || (g_stIspModRes.stDevRes[0].stCallBackListHead[1].stCBListHead.pPrev == NULL ))
            CAM_OS_INIT_LIST_HEAD(&g_stIspModRes.stDevRes[0].stCallBackListHead[1].stCBListHead);
        CamOsTsemInit(&g_stIspModRes.stIqApiData_hash_semphore,1);
        CamOsTsemInit(&g_stIspModRes.stDumpTask_semlock,1);
        CamOsMemCacheCreate(&g_stIspModRes.stBuffInfoCachep,"mi_isp_buff_info_cachep",0x380,1);
        stDumpTaskThreadAttr.szName = "Isp_DumpTaskThread";
        stDumpTaskThreadAttr.nPriority = 0x1e;
        stDumpTaskThreadAttr.nStackSize = 0x800;
        uVar3 = CamOsThreadCreate(&g_stIspModRes.hDumptaskThread,&stDumpTaskThreadAttr, MI_ISP_DEBUG_DumpTaskThread,NULL);
        if (uVar3 != 0)
            DBG_ERR(1220, "create dumptask Thread Fail.\n");
        MVar4 = MI_ISP_MODPARAM_ModuleDbgInit();
        if (MVar4 != 0)
            DBG_ERR(1226, "ModuleDbg init fail\n");
        DBG_EXIT_OK(1229, "");
    }
    else
    {
        g_stIspModRes.u32InitCnt = g_stIspModRes.u32InitCnt + 1;
        DBG_WRN(1187, "Already Initialized\n");
    }
    return 0;
}

MI_S32 MI_ISP_IMPL_CreateDevice(MI_ISP_DEV MultiDevId, MI_ISP_DevAttr_t *pstDevAttr)
{
    MI_ISP_IMPL_ModuleDbglAttr_t *pMVar1;
    MI_ISP_ModDbgParams_t *pMVar2;
    void * (*p_Var3)(mi_sys_ModuleDevInfo_t *, void *, void *, CamProcEntry_t *);
    MI_BOOL MVar4;
    mi_sys_ModuleDevInfo_t *p0;
    MI_S32 MVar6;
    CamProcEntry_t *pCVar7;
    MI_SYS_DRV_HANDLE pvVar8;
    CamOsRwsem_t *p0_00;
    u32 uVar10;
    int iVar11;
    CamOsAtomic_t *p0_01;
    CamOsRwsem_t **pppvVar12;

    if (pstDevAttr == NULL)
    {
        DBG_ERR(1334, "null pointer err\n");
        return -0x5ff87ffa;
    }
    MVar4 = MI_ISP_PLATFORM_MultiDevIdSupport(MultiDevId);
    if (MVar4 == 0)
    {
        DBG_ERR(1339, "MultiDevId %d not support \n", MultiDevId);
        return -0x5ff87ffd;
    }
    p0 = CamOsMemAlloc(0x3a8);
    if (p0 == NULL)
    {
        DBG_ERR(1353, "DEV %d, alloc fail \n", MultiDevId);
        return -0x5ff87ff4;
    }
    CamOsMemset(p0,0,0x3a8);
    MVar6 = MI_ISP_CHECK_DevAttr(MultiDevId,pstDevAttr);
    if ((MVar6 != 0) && (MVar6 != -0x5ff87ffc))
    {
        MVar6 = -0x5ff87ff8;
        DBG_ERR(1363, "devId %d, no support \n", MultiDevId);
        goto LAB_6000f1f6;
    }
    DBG_ENTER(1367, "Dev 0x%x, Device stitch mask %d \n", MultiDevId, pstDevAttr->u32DevStitchMask);
    pMVar1 = g_stIspModRes.pstModuleDbgAttr;
    if (MVar6 == 0)
    {
        p0->eModuleId = E_MI_MODULE_ID_ISP;
        p0->u16DevChnNum = 4;
        p0->u8DevOutputPortNum = 3;
        p0->u8DevId = (MI_U8)MultiDevId;
        p0->u8DevInputPortNum = 1;
        p0->u8DevPassNum = 1;
        p0->u8ThreadPriority = (MI_U8)pMVar1->stDevDbgAttr[MultiDevId].u32threadPriority;
        p0->u16CpuMaskAffinity = pMVar1->stDevDbgAttr[MultiDevId].u16CpuMaskAffinity;
        DBG_KMSG(1382, "dev:%u, ThreadPriority:%u, CpuMaskAffinity:%u\n", (u32)p0->u8DevId, (u32)p0->u8ThreadPriority, (u32)p0->u16CpuMaskAffinity);
        p0->astModuleDevOps.onGetInterBindInputPortPassId = MI_ISP_PASS_ModuleonGetInterBindInputPortPassId;
        p0->astModuleDevOps.onGetInterBindOutputPortPassId = MI_ISP_PASS_ModuleonGetInterBindOutputPortPassId;
        CamOsMemcpy(p0->astDevPassOps,g_astAllPassInfo,0xe0);
        p0->astDevPassOps[0].force_accept_multi_inputtsk_count = 0x10;
        uVar10 = *(u32 *)((int)&pMVar1->stDevDbgAttr[MultiDevId].u64PmTimeoutLatencyNS + 4);
        *(int *)&p0->astDevPassOps[0].u64PmTimeoutLatencyNS = (int)pMVar1->stDevDbgAttr[MultiDevId].u64PmTimeoutLatencyNS;
        *(u32 *)((int)&p0->astDevPassOps[0].u64PmTimeoutLatencyNS + 4) = uVar10;
        p_Var3 = g_mi_sys_internal_apis.mi_sys_RegisterDev;
        pMVar2 = gp_stIspModDbgParams;
        pCVar7 = MI_DEVICE_GetSelfDir_isp();
        pvVar8 = (*p_Var3)(p0,g_stIspModRes.stDevRes + MultiDevId,pMVar2,pCVar7);
        g_stIspModRes.stDevRes[MultiDevId].hMiDev = pvVar8;
        if (pvVar8 == (MI_SYS_DRV_HANDLE)0x0)
        {
            DBG_ERR(1407, "Fail to register dev[%d].", MultiDevId);
        }
        else
        {
            g_mi_sys_internal_apis.mi_sys_PmTryWake(pvVar8,0);
            MVar6 = MI_ISP_DRVCFG_Init(MultiDevId);
            if (MVar6 == 0)
            {
                MVar6 = MI_ISP_DRVCFG_RequestEnableIrq(MultiDevId,_MI_ISP_IMPL_Isr);
                if (MVar6 == 0)
                {
                    g_mi_sys_internal_apis.mi_sys_PmTrySleep (g_stIspModRes.stDevRes[MultiDevId].hMiDev,0);
                    CamOsConditionInit(&g_stIspModRes.stDevRes[MultiDevId].stIspNoCmdqWaitDone);
                    iVar11 = 0;
                    pppvVar12 = g_stIspModRes.stDevRes[MultiDevId].pstIspChnnRwMutex;
                    do
                    {
                        p0_00 = CamOsMemAlloc(4);
                        *pppvVar12 = p0_00;
                        if (p0_00 == NULL)
                        {
                            MVar6 = -0x5ff87ff4;
                            DBG_ERR(1443, "dev %d chnid %d, Alloc fail\n", MultiDevId, iVar11);
                            goto LAB_6000f1f6;
                        }
                        iVar11 = iVar11 + 1;
                        CamOsRwsemInit(p0_00);
                        pppvVar12 = pppvVar12 + 1;
                    } while (iVar11 != 4);
                    g_stIspModRes.stDevRes[MultiDevId].bCreate = 1;
                    g_stIspModRes.stDevRes[MultiDevId].u32MultiDevNum = 1;
                    g_stIspModRes.stDevRes[MultiDevId].devId = MultiDevId;
                    g_stIspModRes.stDevRes[MultiDevId].mainDevId = MultiDevId;
                    g_stIspModRes.stDevRes[MultiDevId].au32SubDevId[0] = MultiDevId;
                    DBG_KMSG(1464, "MultiDev 0x%x, subDevID %u, u32SubDevIndex %u, pstDevRes->au32SubDevId[i] %u\n", MultiDevId, MultiDevId, 0, g_stIspModRes.stDevRes[MultiDevId].au32SubDevId[0]);
                    CamOsMemcpy(&g_stIspModRes.stDevRes[MultiDevId].stIspDevAttr,pstDevAttr,4);
                    goto LAB_6000f466;
                }
                DBG_ERR(1431, "Dev %d, request enableirq fail \n", MultiDevId);
            }
            else
            {
                DBG_ERR(1424, "Dev %d MI_ISP_DRVCFG_Init fail\n", MultiDevId);
            }
        }
        MVar6 = -0x5ff87ff0;
    }
    else
    {
    LAB_6000f466:
        iVar11 = 0;
        CamOsAtomicSet(&g_stIspModRes.stDevRes[MultiDevId].stDevAtomRealtimeBind,0);
        CamOsAtomicSet(&g_stIspModRes.stDevRes[MultiDevId].stDevStartAtom,0);
        p0_01 = g_stIspModRes.stDevRes[MultiDevId].stDevEnqAtom;
        do
        {
            iVar11 = iVar11 + 1;
            CamOsAtomicSet(p0_01,0);
            p0_01 = p0_01 + 1;
        } while (iVar11 != 4);
        g_stIspModRes.stDevRes[MultiDevId].u32CreateRefCnt = g_stIspModRes.stDevRes[MultiDevId].u32CreateRefCnt + 1;
        MVar6 = 0;
        DBG_EXIT_OK(1480, "");
    }
LAB_6000f1f6:
    CamOsMemRelease(p0);
    return MVar6;
}

MI_S32 MI_ISP_IMPL_DestoryDevice(MI_ISP_DEV devId)
{
    MI_U32                i         = 0;
    MI_S32                s32Ret    = MI_SUCCESS;
    MI_ISP_CHANNEL        chnId     = 0;
    MI_ISP_IMPL_DevRes_t *pstDevRes = NULL;

    DBG_ENTER(1499, "Dev%d, Destroy\n", devId);
    if (MI_ISP_CHECK_DestroyDev(devId) != MI_SUCCESS)
    {
        DBG_WRN(1503, "devId %d,  MI_ISP_CHECK_DestroyDev err\n", devId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    pstDevRes = &g_stIspModRes.stDevRes[devId];
    pstDevRes->u32CreateRefCnt--;
    if (pstDevRes->u32CreateRefCnt)
    {
        CamOsPrintf("MI_ISP Dev%d refcnt %d not destroy\n", devId, pstDevRes->u32CreateRefCnt);
        return MI_SUCCESS;
    }
    if (pstDevRes->bCreate == FALSE)
    {
        DBG_ENTER(1518, "MI_ISP Dev%d have destroy\n", devId);
        return MI_SUCCESS;
    }

    g_mi_sys_internal_apis.mi_sys_PmTryWake(pstDevRes->hMiDev, E_MI_ISP_PRE_PASSID);
    if (MI_ISP_DRVCFG_DisableFreeIrq(pstDevRes->devId) != MI_SUCCESS)
    {
        DBG_ERR(1527, "devId %d disableFree irq fail \n", pstDevRes->devId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    g_mi_sys_internal_apis.mi_sys_PmTrySleep(pstDevRes->hMiDev, E_MI_ISP_PRE_PASSID);
    if (MI_ISP_DRVCFG_DeInit(pstDevRes->devId) != MI_SUCCESS)
    {
        DBG_ERR(1535, "Dev %d, MI_ISP_DRVCFG_DeInit err \n", pstDevRes->devId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    CamOsConditionDeinit(&pstDevRes->stIspNoCmdqWaitDone);
    DBG_KMSG(1544, "mi_sys_unregisterdev handle %px \n", pstDevRes->hMiDev);
    if (g_mi_sys_internal_apis.mi_sys_UnRegisterDev(pstDevRes->hMiDev) != MI_SUCCESS)
    {
        DBG_ERR(1547, "mi_sys_UnRegisterDev %d %X\n", devId, s32Ret);
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    for (i = 0; i < MI_ISP_MAX_MHAL_CHN_NUM; i++)
    {
        if (pstDevRes->stSetIqApiData[i].pvirIQApiData)
        {
            CamOsMemRelease(pstDevRes->stSetIqApiData[i].pvirIQApiData);
            pstDevRes->stSetIqApiData[i].pvirIQApiData = NULL;
        }
        if (pstDevRes->stGetIqApiData[i].pvirIQApiData)
        {
            CamOsMemRelease(pstDevRes->stGetIqApiData[i].pvirIQApiData);
            pstDevRes->stGetIqApiData[i].pvirIQApiData = NULL;
        }
    }
    for (chnId = 0; chnId < MI_ISP_MAX_CHN_NUM; chnId++)
    {
        if (pstDevRes->pstIspChnnRwMutex[chnId])
        {
            CamOsRwsemDeinit(pstDevRes->pstIspChnnRwMutex[chnId]);
            CamOsMemRelease(pstDevRes->pstIspChnnRwMutex[chnId]);
            pstDevRes->pstIspChnnRwMutex[chnId] = NULL;
        }
    }
    CamOsMemset(&pstDevRes->bCreate, 0, sizeof(MI_ISP_IMPL_DevRes_t) - offsetof(MI_ISP_IMPL_DevRes_t, bCreate));
    return MI_SUCCESS;
}

MI_S32 MI_ISP_IMPL_GetSubChnId(MI_ISP_DEV DevId, MI_ISP_CHANNEL MainChnId, MI_ISP_BindSnrId_e eSensorBindId, MI_U32 *pu32SubChnId)
{
    MI_S32                s32Ret         = MI_ERR_ISP_ILLEGAL_PARAM;
    MI_U32                u32SubChnId    = 0;
    MHalVpeSensorID_e eMhalSnrBindId = E_MHAL_VPE_SENSOR_INVALID;
    MI_ISP_IMPL_DevRes_t *pstMainDevRes  = NULL;

    DBG_ENTER(1598, "isp devId %d, MainChnid %d, SensorBindId %d, pSubChnId %px\n", DevId, MainChnId, eSensorBindId, pu32SubChnId);

    if (MI_ISP_CHECK_SubDevChnCreate(DevId, MainChnId) != MI_SUCCESS)
    {
        DBG_ERR(1603, "Dev%d chn%d not create\n", DevId, MainChnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    if (MI_ISP_TRANS_SensorBindIdToMhal(eSensorBindId, &eMhalSnrBindId) != MI_SUCCESS)
    {
        DBG_ERR(1610, "Trans SensorBindId %d To Mhal Fail\n", eSensorBindId);
        return MI_ERR_ISP_ILLEGAL_PARAM;
    }

    pstMainDevRes = &g_stIspModRes.stDevRes[DevId];
    for (u32SubChnId = 0; u32SubChnId < MI_ISP_MAX_MHAL_CHN_NUM; u32SubChnId++)
    {
        if (pstMainDevRes->stMhalIspChnRes[u32SubChnId].bUsed == TRUE && pstMainDevRes->stMhalIspChnRes[u32SubChnId].MainChnId == MainChnId
            && pstMainDevRes->stMhalIspChnRes[u32SubChnId].eMhalSnrBindId == eMhalSnrBindId)
        {
            *pu32SubChnId = u32SubChnId;
            DBG_EXIT_OK(1623, "MainChnid %d, SensorBindId %d, SubChnId %d\n", MainChnId, eSensorBindId, *pu32SubChnId);
            return MI_SUCCESS;
        }
    }

    DBG_WRN(1630, "MainChnid %d, SensorBindId %d no find SubChnId\n", MainChnId, eSensorBindId);

    return s32Ret;
}

MI_S32 MI_ISP_IMPL_CreateChannel(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_ISP_ChannelAttr_t *pstChAttr)
{
    MI_ISP_IMPL_ModuleDbglAttr_t *pMVar1;
    MI_S32 MVar3;
    MI_S32 MVar4;
    MI_ISP_DEV u32MhalDevId;
    MI_ISP_IMPL_ChnRes_t *pstChnRes;
    MI_ISP_IMPL_ChnRes_t *pstChnnInfo;
    MI_U32 u32PlaneIdx;
    MI_U32 *pu32SnrFlag;
    MI_ISP_CHANNEL MVar8;
    MI_U8 u8SensorId;
    MI_U32 u32SensorBindId;
    MI_ISP_IMPL_SubChnRes_t *pstSubChnRes;
    MHalVpeIspChGroup_e eIspChGroup;
    MI_SYS_FrameBufExtraConfig_t stIspInputAlign;

    u8SensorId = '\b';
    u32SensorBindId = 0;
    pstSubChnRes = NULL;
    eIspChGroup = E_ISP_GROUP_NONE;
    if (pstChAttr == NULL)
    {
        DBG_ERR(1730, "null pointer err\n");
        return -0x5ff87ffa;
    }
    DBG_ENTER(1732, "Dev%d, chn%d, sensorbindid %d, sync3a %d, ispinit version %d, size %d \n", devId, chnId, pstChAttr->u32SensorBindId, pstChAttr->u32Sync3AType, pstChAttr->stIspCustIqParam.stVersion.u32Revision, pstChAttr->stIspCustIqParam.stVersion.u32Size);
    MVar3 = MI_ISP_CHECK_ChnAttr(devId,chnId,pstChAttr);
    pMVar1 = g_stIspModRes.pstModuleDbgAttr;
    if (MVar3 != 0)
    {
        if (MVar3 != -0x5ff87ffc)
        {
            DBG_ERR(1740, "Dev %d, chn %d, check chnattr fail \n", devId, chnId);
            return -0x5ff87ff8;
        }
        DBG_EXIT_OK(1747, "");
        return 0;
    }
    MVar3 = _MI_ISP_IMPL_AllocChannelMem(devId,chnId);
    if (MVar3 != 0)
        goto LAB_6000fa14;
    pstChnnInfo = g_stIspModRes.stDevRes[devId].pstChnRes[chnId];
    pu32SnrFlag = &pstChnnInfo->u32SnrFlag;
    MI_ISP_IMPL_LockChn(pstChnnInfo);
    MI_ISP_TRANS_FindSnrFlagAndId(pstChAttr->u32SensorBindId,&u32SensorBindId,pu32SnrFlag);
    MI_ISP_PASS_AllotPlaneIndex(g_stIspModRes.stDevRes + devId,chnId,u32SensorBindId);
    CamOsPrintf("chn%d, sub channel num %d \n", chnId, pstChnnInfo->u32MultidevTotalPlanenum);
    if (pstChnnInfo->u32MultidevTotalPlanenum < 2)
    {
        if ((pstChAttr->u32Sync3AType != 0) && (MVar4 = _MI_ISP_IMPL_GetFreeGroupId(&eIspChGroup,pstChAttr->u32Sync3AType), MVar4 != 0))
        {
            DBG_ERR(1786, "Dev%d chn%d, eIspChGroup %d, sync3aType %d not enough use \n", devId, chnId, eIspChGroup, pstChAttr->u32Sync3AType);
            goto LAB_6000faac;
        }
    LAB_6000faf0:
        CamOsPrintf("isp chn%d, multi channel num %d \n", chnId, pstChnnInfo->u32TotalMultiChnNum);
        for (u32PlaneIdx = 0; pstChnRes = g_stIspModRes.stDevRes[devId].pstChnRes[chnId], u32PlaneIdx < pstChnnInfo->u32MultidevTotalPlanenum; u32PlaneIdx = u32PlaneIdx + 1)
        {
            stIspInputAlign.u16BufHAlignment = 0;
            stIspInputAlign.u16BufVAlignment = 0;
            pstChnRes->eIspChGroup = eIspChGroup;
            MVar4 = MI_ISP_PASS_GetSubChnResFromPlaneIndex(pstChnnInfo,u32PlaneIdx,&pstSubChnRes);
            MVar8 = chnId;
            if (MVar4 != 0)
            {
                u32MhalDevId = devId;
                DBG_ERR(1805, "dev %u, chn %u u32PlaneIndex %u,  FindSucChnResFromPlaneIndex failed\n", devId, MVar8, u32PlaneIdx);
                goto LAB_6000faac;
            }
            u32MhalDevId = g_stIspModRes.stDevRes[devId].devId;
            MVar4 = _MI_ISP_IMPL_SetSubChnSensorId(&u8SensorId,u32SensorBindId,&pstSubChnRes->eSensorBindId);
            if (MVar4 != 0)
            {
                u32PlaneIdx = 0;
                u32MhalDevId = devId;
                DBG_ERR(1814, "Dev%d, Mainchn%d subchn %d, setSnrId Fail \n", devId, MVar8, 0);
                goto LAB_6000faac;
            }
            _MI_ISP_IMPL_GetMhalChnId(g_stIspModRes.stDevRes[devId].devId,chnId,pstSubChnRes->eSensorBindId, (MI_U32 *)&stIspInputAlign);
            MVar4 = MI_ISP_DRVCFG_CreateInstance(u32MhalDevId,*(u32 *)&stIspInputAlign,pstChAttr,pstChnRes,pstSubChnRes, *pu32SnrFlag);
            if (MVar4 != 0)
            {
                u32PlaneIdx = *pu32SnrFlag;
                MVar8 = *(u32 *)&stIspInputAlign;
                DBG_ERR(1825, "Dev %d, chn %d u32SnrFlag %u, CreateMhalInstance fail \n", u32MhalDevId, MVar8, u32PlaneIdx);
                goto LAB_6000faac;
            }
            pstSubChnRes->u32PlaneIndex = u32PlaneIdx;
            pstSubChnRes->u32PlaneIndexShift = u32PlaneIdx;
        }
        CamOsMemcpy(&pstChnRes->stIspChnAttr,pstChAttr,0x50);
        g_stIspModRes.stDevRes[devId].u8CreateChnlNum = g_stIspModRes.stDevRes[devId].u8CreateChnlNum + 1;
        pstChnRes->bCreate = 1;
        _MI_ISP_IMPL_SetChnInitParam(pstChnRes);
        CamOsMemset(&stIspInputAlign,0,0xc);
        MI_ISP_PLATFORM_GetStrideAlign(E_MI_SYS_PIXEL_FRAME_YUV422_UYVY,E_MI_SYS_COMPRESS_MODE_NONE, &stIspInputAlign.u16BufHAlignment);
        stIspInputAlign.u16BufChromaAlignment = 1;
        stIspInputAlign.u16BufVAlignment = 2;
        stIspInputAlign.bClearPadding = 0;
        g_mi_sys_internal_apis.mi_sys_SetInputPortBufExtConf (g_stIspModRes.stDevRes[devId].hMiDev,(MI_U16)chnId,0,0,&stIspInputAlign);
        g_mi_sys_internal_apis.mi_sys_SetMaxEnqueueTasks (g_stIspModRes.stDevRes[devId].hMiDev,0,(MI_U16)chnId, (MI_U32)pMVar1->stDevDbgAttr[devId].au8ChnMaxEnqTasks[chnId]);
        DBG_EXIT_OK(1854, "");
    }
    else
    {
        MVar4 = _MI_ISP_IMPL_GetFreeGroupId(&eIspChGroup,0);
        if (MVar4 == 0)
            goto LAB_6000faf0;
        DBG_ERR(1775, "Dev%d chn%d, plane num %d, eIspChGroup %d, not enough use \n", devId, chnId, pstChnnInfo->u32MultidevTotalPlanenum, eIspChGroup);
    LAB_6000faac:
        MVar3 = -0x5ff87ffd;
    }
    MI_ISP_IMPL_UnLockChn(pstChnnInfo);
    if (MVar3 == 0)
        return 0;
LAB_6000fa14:
    _MI_ISP_IMPL_FreeChannelMem(devId,chnId);
    return MVar3;
}

MI_S32 MI_ISP_IMPL_DestroyChannel(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_BOOL bForce)
{
    MI_S32 MVar2;
    MI_ISP_IMPL_ChnRes_t *pstChnnInfo;
    MI_ISP_IMPL_ChnRes_t *pstChnRes;
    u32 u32PlaneIdx;
    MI_ISP_PORT portId;
    MI_SYS_ChnPort_t stSrcChnPort;

    DBG_ENTER(1880, "dev %d, chn %d destroy \n", devId, chnId);
    MVar2 = MI_ISP_CHECK_DevChnCreate(devId,chnId);
    if (MVar2 != 0)
    {
        DBG_ERR(1884, "Dev %d, chn %d, not create \n", devId, chnId);
        return -0x5ff87ff8;
    }
    pstChnnInfo = g_stIspModRes.stDevRes[devId].pstChnRes[chnId];
    if (bForce == 1)
    {
        portId = 0;
        do
        {
            if (pstChnnInfo->stOutPortRes[portId].bEnable == 1)
            {
                stSrcChnPort.eModId = E_MI_MODULE_ID_ISP;
                stSrcChnPort.u32DevId = devId;
                stSrcChnPort.u32ChnId = chnId;
                stSrcChnPort.u32PortId = portId;
                g_mi_sys_internal_apis.mi_sys_UnBindChnPort(&stSrcChnPort,NULL);
                MI_ISP_IMPL_DisableOutputPort(devId,chnId,portId);
            }
            portId = portId + 1;
        } while (portId != 3);
        if (pstChnnInfo->bStart == 1)
            MI_ISP_IMPL_StopChannel(devId,chnId);
    }
    MI_ISP_IMPL_LockChn(pstChnnInfo);
    if (pstChnnInfo->bStart == 1)
    {
        DBG_ERR(1918, "dev %d chnid %d bstart %d,Please Stop Channel First\n", devId, chnId, (u32)pstChnnInfo->bStart);
    }
    else
    {
        MVar2 = MI_ISP_CHECK_AllOutputUnbind(pstChnnInfo);
        if (MVar2 == 0)
        {
            if (1 < pstChnnInfo->u32MultidevTotalPlanenum)
                _MI_ISP_IMPL_ReleaseGroupId(pstChnnInfo->eIspChGroup,0);
            for (u32PlaneIdx = 0; u32PlaneIdx < pstChnnInfo->u32MultidevTotalPlanenum; u32PlaneIdx = u32PlaneIdx + 1)
            {
                stSrcChnPort.eModId = E_MI_MODULE_ID_IVE;
                MI_ISP_PASS_GetSubChnResFromPlaneIndex(pstChnnInfo,u32PlaneIdx,(MI_ISP_IMPL_SubChnRes_t **)&stSrcChnPort);
                if (*(int *)(stSrcChnPort.eModId + 0x80) == 3)
                    MI_ISP_DRVCFG_VifInputMaskRealtime((MI_U8)devId,1);
                g_mi_sys_internal_apis.mi_sys_PmTryWake(g_stIspModRes.stDevRes[devId].hMiDev,0);
                MI_ISP_DRVCFG_DestroyInstance((MI_ISP_IMPL_SubChnRes_t *)stSrcChnPort.eModId);
                g_mi_sys_internal_apis.mi_sys_PmTrySleep(g_stIspModRes.stDevRes[devId].hMiDev,0);
                g_stIspModRes.stDevRes[devId].stMhalIspChnRes [*(int *)(stSrcChnPort.eModId + E_MI_MODULE_ID_VDEC)].bUsed = 0;
            }
            pstChnRes = g_stIspModRes.stDevRes[devId].pstChnRes[chnId];
            if (pstChnRes->eIspChGroup != E_ISP_GROUP_NONE)
                _MI_ISP_IMPL_ReleaseGroupId(pstChnnInfo->eIspChGroup,1);
            _MI_ISP_IMPL_FreeZoomTable(devId,pstChnRes);
            CamOsMemset(pstChnRes,0,0x5600);
            CamOsMemRelease(pstChnRes);
            g_stIspModRes.stDevRes[devId].pstChnRes[chnId] = NULL;
            g_stIspModRes.stDevRes[devId].u8CreateChnlNum = g_stIspModRes.stDevRes[devId].u8CreateChnlNum + 0xff;
            DBG_EXIT_OK(1984, "");
            MVar2 = 0;
            goto LAB_6000fe4c;
        }
        DBG_ERR(1925, "Dev %d, chn %d, not unbind output, please unbind output first \n", devId, chnId);
    }
    MVar2 = -0x5ff87ffd;
LAB_6000fe4c:
    CamOsRwsemUpWrite(g_stIspModRes.stDevRes[devId].pstIspChnnRwMutex[chnId]);
    return MVar2;
}

MI_S32 MI_ISP_IMPL_DeInit(void)
{
    MI_ISP_IMPL_ChnRes_t *pMVar3;
    MI_ISP_CHANNEL chnId;
    MI_ISP_PORT portId;
    MI_ISP_IMPL_PassOutputRes_t *pstOutputPortRes;
    MI_SYS_ChnPort_t stDstChnPort;
    MI_SYS_ChnPort_t stSrcChnPort;

    DBG_ENTER(1242, "");
    if (g_stIspModRes.u32InitCnt == 0)
    {
        DBG_ERR(1246, "already DeInit\n");
    }
    else
    {
        g_stIspModRes.u32InitCnt = g_stIspModRes.u32InitCnt - 1;
        if (g_stIspModRes.u32InitCnt == 0)
        {
            chnId = 0;
            do
            {
                pMVar3 = g_stIspModRes.stDevRes[g_stIspModRes.stDevRes[0].devId].pstChnRes[chnId];
                if ((pMVar3 != NULL) && (pMVar3->bCreate == 1))
                {
                    portId = 0;
                    stDstChnPort.eModId = E_MI_MODULE_ID_ISP;
                    stDstChnPort.u32DevId = 0;
                    stDstChnPort.u32PortId = 0;
                    pMVar3 = g_stIspModRes.stDevRes[0].pstChnRes[chnId];
                    stDstChnPort.u32ChnId = chnId;
                    g_mi_sys_internal_apis.mi_sys_UnBindChnPort(NULL,&stDstChnPort);
                    do
                    {
                        pstOutputPortRes = NULL;
                        MI_ISP_PASS_GetPassOutPortRes(pMVar3,portId,&pstOutputPortRes);
                        if (pstOutputPortRes->bEnable == 1)
                        {
                            stSrcChnPort.eModId = E_MI_MODULE_ID_ISP;
                            stSrcChnPort.u32DevId = 0;
                            stSrcChnPort.u32ChnId = chnId;
                            stSrcChnPort.u32PortId = portId;
                            g_mi_sys_internal_apis.mi_sys_UnBindChnPort(&stSrcChnPort,NULL);
                            MI_ISP_IMPL_DisableOutputPort(0,chnId,portId);
                        }
                        portId = portId + 1;
                    } while (portId != 3);
                    if (pMVar3->bStart == 1)
                        MI_ISP_IMPL_StopChannel(0,chnId);
                    MI_ISP_IMPL_DestroyChannel(0,chnId,0);
                }
                chnId = chnId + 1;
            } while (chnId != 4);
            if (g_stIspModRes.stDevRes[0].bCreate == 1)
            {
                while (g_stIspModRes.stDevRes[0].u32CreateRefCnt != 0)
                    MI_ISP_IMPL_DestoryDevice(0);
            }
            CamOsThreadStop(g_stIspModRes.hDumptaskThread);
            CamOsTsemDeinit(&g_stIspModRes.stDumpTask_semlock);
            CamOsTsemDeinit(&g_stIspModRes.stIqApiData_hash_semphore);
            CamOsMemCacheDestroy(&g_stIspModRes.stBuffInfoCachep);
            MI_ISP_MODPARAM_ModuleDbgDeInit();
            CamOsMemset(g_stIspModRes.bUseIspChCroup,0,0x60);
            DBG_EXIT_OK(1316, "");
        }
        else
        {
            DBG_WRN(1252, "have another bin connect not Deinit\n");
        }
    }
    return 0;
}

MI_S32 MI_ISP_IMPL_SetInputPortCrop(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_SYS_WindowRect_t *pstCropInfo)
{
    MI_ISP_IMPL_ChnRes_t *       pstMainChnRes       = NULL;
    MI_S32                       s32Ret              = MI_SUCCESS;
    MI_U32                       u32PassId           = 0;
    MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes    = NULL;
    MI_ISP_IMPL_PassInputRes_t *pstPassInputPortRes = NULL;

    if (pstCropInfo == NULL)
    {
        DBG_ERR(2000, "null pointer err\n");
        return MI_ERR_ISP_NULL_PTR;
    }

    DBG_ENTER(2001, "dev %d, chn %d, inputcrop(%d,%d,%d,%d) \n", devId, chnId, pstCropInfo->u16X, pstCropInfo->u16Y, pstCropInfo->u16Width,
              pstCropInfo->u16Height);

    if (MI_ISP_CHECK_DevChnCreate(devId, chnId) != MI_SUCCESS)
    {
        DBG_ERR(2006, "Dev %d, chn %d, not create \n", devId, chnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    pstMainChnRes = g_stIspModRes.stDevRes[devId].pstChnRes[chnId];
    MI_ISP_IMPL_LockChn(pstMainChnRes);

    if (pstCropInfo->u16Width && pstCropInfo->u16Height)
    {
        if (MI_ISP_TRANS_FuncToPassId(E_MI_ISP_FUNC_RDMA, pstMainChnRes, &u32PassId) != MI_SUCCESS)
        {
            DBG_ERR(2019, "Dev %d, chn %d, no support input crop", devId, chnId);
        }

        pstPassCommonRes = MI_ISP_PASS_GetPassCommonRes(pstMainChnRes, u32PassId);
        if (!MI_ISP_PLATFORM_SupportInputCrop(pstPassCommonRes))
        {
            DBG_ERR(2026, "input crop use passid %d, but pass segfunc is %d, not support input crop \n", u32PassId,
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
        DBG_ERR(2046, "Dev%d, chn%d, crop(%d,%d,%d %d), invalid size \n", devId, chnId, pstCropInfo->u16X, pstCropInfo->u16Y,
                pstCropInfo->u16Width, pstCropInfo->u16Height);
        s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
        goto EXIT;
    }
    DBG_EXIT_OK(2052, "\n");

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
        DBG_ERR(2067, "null pointer err\n");
        return MI_ERR_ISP_NULL_PTR;
    }

    DBG_ENTER(2068, "dev %d, chn %d\n", devId, chnId);

    if (MI_ISP_CHECK_DevChnCreate(devId, chnId) != MI_SUCCESS)
    {
        DBG_ERR(2072, "Dev %d, chn %d, not create \n", devId, chnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    pstMainChnRes = g_stIspModRes.stDevRes[devId].pstChnRes[chnId];
    pstPassCommonRes = MI_ISP_PASS_GetPassCommonRes(pstMainChnRes, E_MI_ISP_PRE_PASSID);
    MI_ISP_IMPL_LockChn(pstMainChnRes);
    CamOsMemcpy(pstCropInfo, &pstPassCommonRes->stInputPortRes[0].stOrgInputRect, sizeof(MI_SYS_WindowRect_t));
    MI_ISP_IMPL_UnLockChn(pstMainChnRes);

    DBG_EXIT_OK(2089, "get inputcrop(%d,%d,%d,%d)\n", pstCropInfo->u16X, pstCropInfo->u16Y, pstCropInfo->u16Width, pstCropInfo->u16Height);

    return s32Ret;
}

MI_S32 MI_ISP_IMPL_SetInsideLdcParam(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_ISP_LdcAttr_t stLdcParam)
{
    MI_S32 MVar2;
    MI_ISP_IMPL_ChnRes_t *pstChnnInfo;
    u32 u32PlaneIdx;
    MI_ISP_IMPL_SubChnRes_t *pstSubChnRes;

    pstSubChnRes = NULL;
    MVar2 = MI_ISP_CHECK_DevChnCreate(devId,chnId);
    if (MVar2 == 0)
    {
        pstChnnInfo = g_stIspModRes.stDevRes[devId].pstChnRes[chnId];
        MI_ISP_IMPL_LockChn(pstChnnInfo);
        for (u32PlaneIdx = 0; u32PlaneIdx < pstChnnInfo->u32MultidevTotalPlanenum; u32PlaneIdx = u32PlaneIdx + 1)
        {
            MI_ISP_PASS_GetSubChnResFromPlaneIndex(pstChnnInfo,u32PlaneIdx,&pstSubChnRes);
            COMMON_ISP_InsideLdcConfig(devId,chnId,stLdcParam);
        }
        MI_ISP_IMPL_UnLockChn(pstChnnInfo);
        MVar2 = 0;
    }
    else
    {
        MVar2 = -0x5ff87ff8;
        DBG_ERR(2247, "Dev %d, chn %d, not create \n", devId, chnId);
    }
    return MVar2;
}

MI_S32 MI_ISP_IMPL_SetSubChnParam(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_ISP_SUB_CHANNEL subChnId, MI_ISP_ChnParam_t *pstChnParam)
{
    MI_S32                   s32Ret        = MI_SUCCESS;
    MI_ISP_IMPL_DevRes_t *   pstDevRes     = NULL;
    MI_ISP_IMPL_ChnRes_t *   pstMainChnRes = NULL;
    MI_ISP_IMPL_SubChnRes_t *pstSubChnRes  = NULL;
    MI_U32                   u32SubChnId   = 0;

    if (pstChnParam == NULL)
    {
        DBG_ERR(2291, "null pointer err\n");
        return MI_ERR_ISP_NULL_PTR;
    }
    DBG_ENTER(2292, "dev %d, chn %d, subChn %u, hdr %d, 3dnr %d, mirror %d, flip %d, rot %d, bY2b %d\n", devId, chnId, subChnId,
              pstChnParam->eHDRType, pstChnParam->e3DNRLevel, pstChnParam->bMirror, pstChnParam->bFlip, pstChnParam->eRot,
              pstChnParam->bY2bEnable);
    if (MI_ISP_CHECK_SubDevChnCreate(devId, chnId) != MI_SUCCESS)
    {
        DBG_ERR(2298, "Dev %d, chn %d, not create \n", devId, chnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    if (MI_ISP_CHECK_ChnParamValid(devId, chnId, pstChnParam) != MI_SUCCESS)
    {
        DBG_ERR(2305, "dev %d chnid %d, param invaild\n", devId, chnId);
        return MI_ERR_ISP_ILLEGAL_PARAM;
    }
    if (subChnId >= MI_ISP_MAX_MHAL_CHN_NUM)
    {
        DBG_WRN(2311, "dev %d chnid %d, subChnId %u, sub channel not invaild\n", devId, chnId, subChnId);
        return MI_ERR_ISP_ILLEGAL_PARAM;
    }

    pstDevRes     = &g_stIspModRes.stDevRes[devId];
    pstMainChnRes = g_stIspModRes.stDevRes[pstDevRes->mainDevId].pstChnRes[chnId];
    MI_ISP_IMPL_LockChn(pstMainChnRes);
    if (pstMainChnRes->bStart == TRUE)
    {
        DBG_ERR(2323, "dev %d chnid %d, need stopchannel before SetChnParm \n", devId, chnId);
        s32Ret = MI_ERR_ISP_NOT_SUPPORT;
        goto EXIT;
    }
    if (MI_ISP_TRANS_MhalChnIdToSubChnId(pstMainChnRes, devId, subChnId, &u32SubChnId) != MI_SUCCESS)
    {
        DBG_ERR(2331, "dev %d chnid %d, subChnID %d, trans fail \n", devId, chnId, subChnId);
        s32Ret = MI_ERR_ISP_NOT_SUPPORT;
        goto EXIT;
    }
    pstSubChnRes = &pstMainChnRes->stSubChnRes[u32SubChnId];
    CamOsMemcpy(&pstSubChnRes->stOrgIspChnParam, pstChnParam, sizeof(MI_ISP_ChnParam_t));
    DBG_EXIT_OK(2339, "\n");

EXIT:
    MI_ISP_IMPL_UnLockChn(pstMainChnRes);
    return s32Ret;
}

MI_S32 MI_ISP_IMPL_GetSubChnParam(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_ISP_SUB_CHANNEL subChnId, MI_ISP_ChnParam_t *pstChnParam)
{
    MI_ISP_IMPL_DevRes_t *   pstDevRes     = NULL;
    MI_ISP_IMPL_ChnRes_t *   pstMainChnRes = NULL;
    MI_ISP_IMPL_SubChnRes_t *pstSubChnRes  = NULL;
    MI_U32                   u32SubChnId   = 0;

    if (pstChnParam == NULL)
    {
        DBG_ERR(2357, "null pointer err\n");
        return MI_ERR_ISP_NULL_PTR;
    }
    DBG_ENTER(2358, "dev %d, chn %d, subChnId %u\n", devId, chnId, subChnId);
    if (MI_ISP_CHECK_SubDevChnCreate(devId, chnId) != MI_SUCCESS)
    {
        DBG_ERR(2362, "Dev %d, chn %d, not create \n", devId, chnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    if (subChnId >= MI_ISP_MAX_MHAL_CHN_NUM)
    {
        DBG_WRN(2369, "dev %d chnid %d, subChnId %u, sub channel not invaild\n", devId, chnId, subChnId);
        return MI_ERR_ISP_ILLEGAL_PARAM;
    }

    pstDevRes     = &g_stIspModRes.stDevRes[devId];
    pstMainChnRes = g_stIspModRes.stDevRes[pstDevRes->mainDevId].pstChnRes[chnId];
    MI_ISP_IMPL_LockChn(pstMainChnRes);
    if (MI_ISP_TRANS_MhalChnIdToSubChnId(pstMainChnRes, devId, subChnId, &u32SubChnId) != MI_SUCCESS)
    {
        DBG_ERR(2383, "dev %d chnid %d, subChnID %d, trans fail \n", devId, chnId, subChnId);
        MI_ISP_IMPL_UnLockChn(pstMainChnRes);
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    pstSubChnRes = &pstMainChnRes->stSubChnRes[u32SubChnId];
    CamOsMemcpy(pstChnParam, &pstSubChnRes->stOrgIspChnParam, sizeof(MI_ISP_ChnParam_t));
    MI_ISP_IMPL_UnLockChn(pstMainChnRes);
    DBG_EXIT_OK(2395, "get chnparam hdr %d, 3dnr %d, mirror %d, flip %d, rot %d\n", pstChnParam->eHDRType, pstChnParam->e3DNRLevel,
                pstChnParam->bMirror, pstChnParam->bFlip, pstChnParam->eRot);
    return MI_SUCCESS;
}

MI_S32 MI_ISP_IMPL_AllocIQDataBuf(MI_U32 u32Size, void **pUserVirAddr)
{
    void *                            puser       = NULL;
    void *                            pkern       = NULL;
    MI_PHY                            phyaddr     = 0;
    MI_U32                            u32AlignSize = 0;
    MI_ISP_IMPL_IqApiBuffHashEntry_t *pHashEntry  = NULL;
    MI_ISP_IMPL_IqApiBuffHashEntry_t *pHashEntry2 = NULL;

    pHashEntry   = CamOsMemAlloc(sizeof(MI_ISP_IMPL_IqApiBuffHashEntry_t));
    u32AlignSize = MI_ISP_ALIGN_UP(u32Size, 64);
    DBG_ENTER(2790, "size %d, align size %d\n", u32Size, u32AlignSize);
    if (g_stIspModRes.u32InitCnt == 0)
    {
        DBG_ERR(2794, "%s, ISP already DeInit\n", __FUNCTION__);
        CamOsMemRelease(pHashEntry);
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    g_mi_sys_internal_apis.mi_sys_MMA_Alloc((MI_U8 *)"mma_heap_name0", (MI_U8 *)"IspApiDataBuf", u32AlignSize, &phyaddr);
    if (!phyaddr)
    {
        DBG_ERR(2802, "ALLOC fail, size %d \n", u32AlignSize);
        goto alloc_fail;
    }
    g_mi_sys_internal_apis.mi_sys_Mmap(phyaddr, u32AlignSize, &puser, FALSE);
    if (!puser)
    {
        DBG_ERR(2810, "map user fail \n");
        goto map_user_fail;
    }
    pkern = g_mi_sys_internal_apis.mi_sys_Vmap(phyaddr, u32AlignSize, FALSE);
    if (!pkern)
    {
        DBG_ERR(2819, "unvmap pkern fail \n");
        goto map_kern_fail;
    }
    if (!pHashEntry)
    {
        DBG_ERR(2829, "HASH entry is null \n");
        goto hash_entry_fail;
    }
    CamOsMemset(pHashEntry, 0, sizeof(MI_ISP_IMPL_IqApiBuffHashEntry_t));
    pHashEntry->user_ptr = puser;
    pHashEntry->kern_ptr = pkern;
    pHashEntry->phyaddr  = phyaddr;
    pHashEntry->u32size  = u32AlignSize;

    CamOsTsemDown(&g_stIspModRes.stIqApiData_hash_semphore);
    CAM_OS_HASH_FOR_EACH_POSSIBLE(g_mi_isp_IqApiParam_buf_hash, pHashEntry2, hentry, (unsigned long)puser)
    {
        MI_BUG_ON(2848, pHashEntry2->user_ptr == puser);
    }
    CAM_OS_HASH_ADD(g_mi_isp_IqApiParam_buf_hash, &pHashEntry->hentry, (unsigned long)pHashEntry->user_ptr);
    *pUserVirAddr = puser;
    CamOsTsemUp(&g_stIspModRes.stIqApiData_hash_semphore);
    DBG_EXIT_OK(2856, "user addr %px \n", *pUserVirAddr);
    return MI_SUCCESS;

hash_entry_fail:
    g_mi_sys_internal_apis.mi_sys_UnVmap(pkern);
map_kern_fail:
    g_mi_sys_internal_apis.mi_sys_Munmap(puser, u32AlignSize);
map_user_fail:
    g_mi_sys_internal_apis.mi_sys_MMA_Free(phyaddr);
alloc_fail:
    CamOsMemRelease(pHashEntry);
    return MI_ERR_ISP_EXIST;
}

MI_S32 MI_ISP_IMPL_FreeIQDataBuf(void *pUserBuf)
{
    MI_ISP_IMPL_IqApiBuffHashEntry_t *pHashEntry = NULL;
    struct CamOsHListNode_t *         n          = NULL;

    DBG_ENTER(2865, "user addr %px \n", pUserBuf);
    if (g_stIspModRes.u32InitCnt == 0)
    {
        DBG_ERR(2869, "%s, ISP already DeInit\n", "MI_ISP_IMPL_FreeIQDataBuf");
        return -0x5ff87ff8;
    }
    CamOsTsemDown(&g_stIspModRes.stIqApiData_hash_semphore);
    CAM_OS_HASH_FOR_EACH_POSSIBLE_SAFE(g_mi_isp_IqApiParam_buf_hash, pHashEntry, n, hentry, (unsigned long)pUserBuf)
    {
        if (pHashEntry->user_ptr == pUserBuf)
        {
            g_mi_sys_internal_apis.mi_sys_UnVmap(pHashEntry->kern_ptr);
            g_mi_sys_internal_apis.mi_sys_Munmap(pHashEntry->user_ptr, pHashEntry->u32size);
            g_mi_sys_internal_apis.mi_sys_MMA_Free(pHashEntry->phyaddr);
            pHashEntry->user_ptr = NULL;
            pHashEntry->kern_ptr = NULL;
            CAM_OS_HASH_DEL(&pHashEntry->hentry);
            CamOsMemRelease(pHashEntry);
            break;
        }
    }
    CamOsTsemUp(&g_stIspModRes.stIqApiData_hash_semphore);
    DBG_EXIT_OK(0xb4d, "");
    return MI_SUCCESS;
}

MI_S32 MI_ISP_IMPL_SetIQApiData(MI_ISP_IQApiHeader_t *pstIspDataHeader, void *pVirData)
{
    void *pvVar2;
    u32 v2;
    u32 uVar3;
    MS_S32 MVar4;
    MI_ISP_IMPL_IqApiData_t *p0;

    if ((pstIspDataHeader == NULL) || (pstIspDataHeader->u32DevId != 0))
    {
        DBG_ERR(2971, "pstIspData null \n");
        return -0x5ff87ffc;
    }
    if ((((int)((g_stIspModRes.pstModuleDbgAttr)->stDevDbgAttr[g_stIspModRes.stDevRes[0].devId]. u32Dbglev << 0x1f) < 0) && (MI_SYS_Proc_Print(4,0,"\001c\0017",NULL, "[%s]:[%d]Set ispdata %px data viraddr %px, chn %d, len %d, ctrlid %d\n", IS_PRINT_MATCH_isp,"","","","MI_ISP_IMPL_SetIQApiData",0xb60, pstIspDataHeader,pVirData,pstIspDataHeader->u32Channel, pstIspDataHeader->u32DataLen,pstIspDataHeader->u32CtrlID), pstIspDataHeader->u32DevId != 0)) || (uVar3 = pstIspDataHeader->u32Channel, 7 < uVar3))
    {
        DBG_ERR(2965, "pstIspData->stHeader.u32Channel %d, not valid (0~%d) \n", pstIspDataHeader->u32Channel, 4);
        return -0x5ff87ffc;
    }
    p0 = g_stIspModRes.stDevRes[0].stSetIqApiData + uVar3;
    CamOsTsemDown((void **)p0);
    pvVar2 = _MI_ISP_IMPL_TransIspUserBufToKernel(pVirData);
    if (pvVar2 == NULL)
    {
        if (g_stIspModRes.stDevRes[0].stSetIqApiData[uVar3].pvirIQApiData == NULL)
        {
            pvVar2 = CamOsMemAlloc(0x14000);
            g_stIspModRes.stDevRes[0].stSetIqApiData[uVar3].pvirIQApiData = pvVar2;
            if (pvVar2 == NULL)
            {
                DBG_ERR(2930, "CamOsMemAlloc %d fail \n", 0x14000);
                CamOsTsemUp((void **)p0);
                return -0x5ff87ff4;
            }
        }
        CamOsMemset(g_stIspModRes.stDevRes[0].stSetIqApiData[uVar3].pvirIQApiData,0,0x14000);
        if (0x14000 < pstIspDataHeader->u32DataLen)
        {
            MVar4 = -0x5ff87ffc;
            DBG_ERR(2938, "Data length exceed max size,%d\n", -0x5ff87ffc);
            goto LAB_60010f1e;
        }
        v2 = CamOsCopyFromUpperLayer(g_stIspModRes.stDevRes[0].stSetIqApiData[uVar3].pvirIQApiData,pVirData, pstIspDataHeader->u32DataLen);
        if (v2 != 0)
        {
            DBG_ERR(2947, "CamOsCopyFromUpperLayer fail,%d\n", v2);
            CamOsTsemUp((void **)p0);
            return -0x5ff87ffc;
        }
        pvVar2 = g_stIspModRes.stDevRes[0].stSetIqApiData[uVar3].pvirIQApiData;
    }
    MVar4 = COMMON_ISP_PROC_ApiSet(pstIspDataHeader->u32DevId,pstIspDataHeader->u32Channel, pstIspDataHeader->u32CtrlID,pstIspDataHeader->u32DataLen,pvVar2);
LAB_60010f1e:
    CamOsTsemUp((void **)p0);
    return MVar4;
}

MI_S32 MI_ISP_IMPL_GetIQApiData(MI_ISP_IQApiHeader_t *pstIspDataHeader, void *pVirData)
{
    MI_BOOL bVar1;
    void *pvVar3;
    u32 v2;
    MS_S32 MVar4;
    MI_ISP_IMPL_IqApiBuffHashEntry_t *pMVar5;
    u32 uVar6;
    MI_ISP_IMPL_IqApiData_t *p0;

    if ((pstIspDataHeader == NULL) || (pstIspDataHeader->u32DevId != 0))
    {
        DBG_ERR(3065, "pstIspData null \n");
    }
    else
    {
        if (((-1 < (int)((g_stIspModRes.pstModuleDbgAttr)->stDevDbgAttr[g_stIspModRes.stDevRes[0].devId] .u32Dbglev << 0x1f)) || (MI_SYS_Proc_Print(4,0,"\001c\0017",NULL, "[%s]:[%d]Get ispdata %px data viraddr %px, chn %d, len %d, ctrlid %d\n", IS_PRINT_MATCH_isp,"","","","MI_ISP_IMPL_GetIQApiData",0xbaf, pstIspDataHeader,pVirData,pstIspDataHeader->u32Channel, pstIspDataHeader->u32DataLen,pstIspDataHeader->u32CtrlID), pstIspDataHeader->u32DevId == 0)) && (uVar6 = pstIspDataHeader->u32Channel, uVar6 < 8))
        {
            p0 = g_stIspModRes.stDevRes[0].stGetIqApiData + uVar6;
            CamOsTsemDown((void **)p0);
            pvVar3 = _MI_ISP_IMPL_TransIspUserBufToKernel(pVirData);
            if (pvVar3 == NULL)
            {
                if (g_stIspModRes.stDevRes[0].stGetIqApiData[uVar6].pvirIQApiData == NULL)
                {
                    pvVar3 = CamOsMemAlloc(0x14000);
                    g_stIspModRes.stDevRes[0].stGetIqApiData[uVar6].pvirIQApiData = pvVar3;
                    if (pvVar3 == NULL)
                    {
                        DBG_ERR(3009, "CamOsMemAlloc %d fail \n", 0x14000);
                        CamOsTsemUp((void **)p0);
                        return -0x5ff87ff4;
                    }
                }
                CamOsMemset(g_stIspModRes.stDevRes[0].stGetIqApiData[uVar6].pvirIQApiData,0,0x14000);
                v2 = CamOsCopyFromUpperLayer(g_stIspModRes.stDevRes[0].stGetIqApiData[uVar6].pvirIQApiData,pVirData, pstIspDataHeader->u32DataLen);
                if (v2 != 0)
                {
                    DBG_ERR(3027, "CamOsCopyFromUpperLayer fail,%d\n", v2);
                    CamOsTsemUp((void **)p0);
                    return -0x5ff87ffc;
                }
                pvVar3 = g_stIspModRes.stDevRes[0].stGetIqApiData[uVar6].pvirIQApiData;
                bVar1 = 0;
            }
            else
                bVar1 = 1;
            MVar4 = COMMON_ISP_PROC_ApiGet(pstIspDataHeader->u32DevId,pstIspDataHeader->u32Channel, pstIspDataHeader->u32CtrlID,pstIspDataHeader->u32DataLen,pvVar3);
            if (bVar1)
            {
                pMVar5 = _MI_ISP_IMPL_FindIqApiBuffHashEntry(pVirData);
                if (pMVar5 == NULL)
                    MI_SYS_Proc_BugOn(0xbe6);
                g_mi_sys_internal_apis.mi_sys_VFlushInvCache(pvVar3,pMVar5->u32size);
            }
            if (g_stIspModRes.stDevRes[0].stGetIqApiData[uVar6].pvirIQApiData == pvVar3)
                CamOsCopyToUpperLayer(pVirData,pvVar3,pstIspDataHeader->u32DataLen);
            CamOsTsemUp((void **)p0);
            return MVar4;
        }
        DBG_ERR(3059, "pstIspData->stHeader.u32Channel %d, not valid (0~%d) \n", pstIspDataHeader->u32Channel, 4);
    }
    return -0x5ff87ffc;
}

MI_S32 MI_ISP_IMPL_CallBackTaskRegister(MI_ISP_DEV devId, MI_ISP_IMPL_InternalCallBackParam_t *pstCallBackParam)
{
    MI_S32                               s32Ret               = MI_SUCCESS;
    MI_ISP_IMPL_InternalCallBackParam_t *pstCallBackListNode  = NULL;
    MI_ISP_IMPL_CallBackList_t *         pstCallBackList      = NULL;

    if (pstCallBackParam == NULL)
    {
        DBG_ERR(0xc07, "null pointer err\n");
        return MI_ERR_ISP_NULL_PTR;
    }
    if (devId >= MI_ISP_MAX_DEVICE_NUM)
    {
        DBG_ERR(0xc0a, "devId %d, no SUPPORT \n", devId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    DBG_ENTER(0xc10, "CallbackMode %d, IsrType %d, CallbackFunc %px, Data %lld \n", pstCallBackParam->stCallBackParam.eCallBackMode,
              pstCallBackParam->stCallBackParam.eIrqType, pstCallBackParam->stCallBackParam.pfnCallBackFunc,
              pstCallBackParam->stCallBackParam.u64Data);
    pstCallBackListNode = CamOsMemAlloc(sizeof(MI_ISP_IMPL_InternalCallBackParam_t));
    if (pstCallBackListNode == NULL)
    {
        DBG_ERR(0xc18, "Dev %d pCallBackListNode malloc fail ", devId);
        return MI_ERR_ISP_NOMEM;
    }
    CamOsMemset(pstCallBackListNode, 0, sizeof(MI_ISP_IMPL_InternalCallBackParam_t));
    CamOsMemcpy(pstCallBackListNode, pstCallBackParam, sizeof(MI_ISP_IMPL_InternalCallBackParam_t));
    if (pstCallBackListNode->stCallBackParam.eCallBackMode == E_MI_ISP_CALLBACK_ISR)
    {
        switch (pstCallBackListNode->stCallBackParam.eIrqType)
        {
            case E_MI_ISP_IRQ_ISPVSYNC:
                pstCallBackList = &g_stIspModRes.stDevRes[devId].stCallBackListHead[0];
                break;
            case E_MI_ISP_IRQ_ISPFRAMEDONE:
                pstCallBackList = &g_stIspModRes.stDevRes[devId].stCallBackListHead[1];
                break;
            default:
                DBG_ERR(0xc2d, "isrtype %d no support \n", pstCallBackListNode->stCallBackParam.eIrqType);
                s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
                goto EXIT;
        }
        if (pstCallBackList->stCBListHead.pNext == NULL || pstCallBackList->stCBListHead.pPrev == NULL)
        {
            CAM_OS_INIT_LIST_HEAD(&pstCallBackList->stCBListHead);
        }
        if (CAM_OS_LIST_EMPTY(&pstCallBackList->stCBListHead))
        {
            CamOsSpinInit(&pstCallBackList->stCBSpinLock);
        }
        CamOsSpinLockIrqSave(&pstCallBackList->stCBSpinLock);
        CAM_OS_LIST_ADD_TAIL(&pstCallBackListNode->stCallBackList, &pstCallBackList->stCBListHead);
        CamOsSpinUnlockIrqRestore(&pstCallBackList->stCBSpinLock);
    }
    else
    {
        DBG_ERR(0xc43, "CallBackmode %d no support \n", pstCallBackListNode->stCallBackParam.eCallBackMode);
        s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
        goto EXIT;
    }
    return s32Ret;

EXIT:
    CamOsMemRelease(pstCallBackListNode);
    return s32Ret;
}

MI_S32 MI_ISP_IMPL_CallBackTaskUnregister(MI_ISP_DEV devId, MI_ISP_IMPL_InternalCallBackParam_t *pCallBackParam)
{
    MI_ISP_IMPL_InternalCallBackParam_t *pstPos          = NULL;
    MI_ISP_IMPL_InternalCallBackParam_t *pstPosN         = NULL;
    MI_ISP_IMPL_CallBackList_t *         pstCallBackList = NULL;

    if (pCallBackParam == NULL)
    {
        DBG_ERR(0xc57, "null pointer err\n");
        return MI_ERR_ISP_NULL_PTR;
    }
    if (devId >= MI_ISP_MAX_DEVICE_NUM)
    {
        DBG_ERR(0xc5a, "devId %d, no SUPPORT \n", devId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    DBG_ENTER(0xc60, "CallbackMode %d, IsrType %d, CallbackFunc %px, Data %lld \n", pCallBackParam->stCallBackParam.eCallBackMode,
              pCallBackParam->stCallBackParam.eIrqType, pCallBackParam->stCallBackParam.pfnCallBackFunc,
              pCallBackParam->stCallBackParam.u64Data);
    if (pCallBackParam->stCallBackParam.eCallBackMode == E_MI_ISP_CALLBACK_ISR)
    {
        switch (pCallBackParam->stCallBackParam.eIrqType)
        {
            case E_MI_ISP_IRQ_ISPVSYNC:
                pstCallBackList = &g_stIspModRes.stDevRes[devId].stCallBackListHead[0];
                break;
            case E_MI_ISP_IRQ_ISPFRAMEDONE:
                pstCallBackList = &g_stIspModRes.stDevRes[devId].stCallBackListHead[1];
                break;
            default:
                DBG_ERR(0xc72, "isrtype %d no support \n", pCallBackParam->stCallBackParam.eIrqType);
                return MI_ERR_ISP_ILLEGAL_PARAM;
        }
    }
    else
    {
        DBG_ERR(0xc79, "CallBackmode %d no support \n", pCallBackParam->stCallBackParam.eCallBackMode);
        return MI_ERR_ISP_ILLEGAL_PARAM;
    }
    if (pstCallBackList->stCBListHead.pNext == NULL || pstCallBackList->stCBListHead.pPrev == NULL)
    {
        DBG_ERR(0xc80, "dev %d, not register isr cannot unregister \n", devId);
        return MI_ERR_ISP_ILLEGAL_PARAM;
    }
    if (!CAM_OS_LIST_EMPTY(&pstCallBackList->stCBListHead))
    {
        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstPos, pstPosN, &pstCallBackList->stCBListHead, stCallBackList)
        {
            if (pstPos)
            {
                DBG_ENTER(0xc8e, "List CallBack func %px, Set func %px \n", pstPos->stCallBackParam.pfnCallBackFunc,
                          pCallBackParam->stCallBackParam.pfnCallBackFunc);
                if (pstPos->stCallBackParam.pfnCallBackFunc == pCallBackParam->stCallBackParam.pfnCallBackFunc)
                {
                    CamOsSpinLockIrqSave(&pstCallBackList->stCBSpinLock);
                    CAM_OS_LIST_DEL(&pstPos->stCallBackList);
                    CamOsSpinUnlockIrqRestore(&pstCallBackList->stCBSpinLock);
                    CamOsMemRelease(pstPos);
                }
            }
        }
        if (!CAM_OS_LIST_EMPTY(&pstCallBackList->stCBListHead))
        {
            return MI_SUCCESS;
        }
    }
    CamOsSpinDeinit(&pstCallBackList->stCBSpinLock);
    return MI_SUCCESS;
}

MI_S32 MI_ISP_IMPL_LoadPortZoomTable(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_ISP_ZoomEntry_t *pVirTableAddr, MI_U32 u32EntryNum)
{
    MI_ISP_IMPL_ModuleDbglAttr_t *pMVar1;
    MI_S32 MVar3;
    MI_ISP_ZoomEntry_t *pMVar4;
    u32 uVar5;
    MI_ISP_DEV MVar6;
    MI_ISP_IMPL_PortZoomStatus_e MVar7;
    MI_ISP_IMPL_ZoomInfo_t *phyAddr;
    MS_U32 u32Size;
    MI_ISP_IMPL_ChnRes_t *pstChnnInfo;

    u32Size = u32EntryNum * 10;
    DBG_ENTER(3288, "Dev%d chn %d, zoomtable pointer %px, EntryNum %d \n", devId, chnId, pVirTableAddr, u32EntryNum);
    if (pVirTableAddr == NULL)
    {
        DBG_ERR(3290, "null pointer err\n");
        return -0x5ff87ffa;
    }
    MVar3 = MI_ISP_CHECK_DevChnCreate(devId,chnId);
    pMVar1 = g_stIspModRes.pstModuleDbgAttr;
    if (MVar3 != 0)
    {
        DBG_ERR(3293, "Dev %d, chn %d, not create \n", devId, chnId);
        return -0x5ff87ff8;
    }
    pstChnnInfo = g_stIspModRes.stDevRes[devId].pstChnRes[chnId];
    MVar6 = g_stIspModRes.stDevRes[devId].devId;
    phyAddr = &pstChnnInfo->stZoomInfo;
    MI_ISP_IMPL_LockChn(pstChnnInfo);
    MVar7 = pstChnnInfo->stZoomInfo.eZoomStatus;
    if ((MVar7 == E_MI_ISP_ZOOM_STATUS_INVALID) || (MVar7 == E_MI_ISP_ZOOM_STATUS_STOP))
    {
        _MI_ISP_IMPL_FreeZoomTable(devId,pstChnnInfo);
        MI_ISP_IMPL_MiSysAlloc(devId,(MS_U8 *)"ISPZoomTable",u32Size,&phyAddr->phyZoomTableAddr);
        if ((int)phyAddr->phyZoomTableAddr == 0 && *(int *)((int)&pstChnnInfo->stZoomInfo.phyZoomTableAddr + 4) == 0)
        {
            DBG_ERR(3317, "alloc zoom table buffer fail size %d \n", u32Size);
        }
        else
        {
            pMVar4 = MI_ISP_IMPL_MiSysMap(phyAddr->phyZoomTableAddr,u32Size,0);
            pstChnnInfo->stZoomInfo.pVirZoomTable = pMVar4;
            if (pMVar4 == NULL)
            {
                DBG_ERR(3326, "Map zoom table buffer fail size %d phyaddr %llx \n", u32Size, phyAddr->phyZoomTableAddr);
                MI_ISP_IMPL_MiSysFree(devId,phyAddr->phyZoomTableAddr);
            }
            else
            {
                uVar5 = CamOsCopyFromUpperLayer(pMVar4,pVirTableAddr,u32Size);
                if (uVar5 == 0)
                {
                    g_mi_sys_internal_apis.mi_sys_VFlushInvCache (pstChnnInfo->stZoomInfo.pVirZoomTable,u32Size);
                    pstChnnInfo->stZoomInfo.u32EntryNum = u32EntryNum;
                    pstChnnInfo->stZoomInfo.u32CurZoomIndex = 0;
                    if ((int)(pMVar1->stDevDbgAttr[MVar6].u32Dbglev << 0x19) < 0)
                        ISP_DBG_PRINT("[%s]:[%d]u32ZoomGroupNum %d \n", __FUNCTION__, 0xd16, u32EntryNum);
                    for (uVar5 = 0; MVar3 = 0, uVar5 < pstChnnInfo->stZoomInfo.u32EntryNum; uVar5 = uVar5 + 1)
                    {
                        if ((int)(pMVar1->stDevDbgAttr[MVar6].u32Dbglev << 0x19) < 0)
                        {
                            pMVar4 = pstChnnInfo->stZoomInfo.pVirZoomTable;
                            ISP_DBG_PRINT("[%s]:[%d]index %d, crop(%d, %d, %d, %d), snrid %d \n", __FUNCTION__, 0xd19, uVar5, (u32)pMVar4[uVar5].stCropWin.u16X, (u32)pMVar4[uVar5].stCropWin.u16Y, (u32)pMVar4[uVar5].stCropWin.u16Width, (u32)pMVar4[uVar5].stCropWin.u16Height, (u32)pMVar4[uVar5].u8ZoomSensorId);
                        }
                    }
                    goto LAB_60011684;
                }
                DBG_ERR(3338, "copy from user Fail ret %d\n", uVar5);
                _MI_ISP_IMPL_FreeZoomTable(devId,pstChnnInfo);
            }
        }
    }
    else
        DBG_ERR(3307, "zoom table is running, can\'t change, need use MI_ISP_StopPortZoom stop \n");
    MVar3 = -0x5ff87ff8;
LAB_60011684:
    MI_ISP_IMPL_UnLockChn(pstChnnInfo);
    return MVar3;
}

MI_S32 MI_ISP_IMPL_StartPortZoom(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_ISP_ZoomAttr_t *pstZoomAttr)
{
    MI_ISP_IMPL_PortZoomStatus_e MVar2;
    u32 uVar3;
    MI_ISP_IMPL_PortZoomMode_e MVar4;
    MI_S32 MVar5;
    MI_ISP_IMPL_ChnRes_t *pstChnnInfo;

    DBG_ENTER(3371, "DevId%d chn %d fromindex %d, toindex %d, curindex %d \n", devId, chnId, pstZoomAttr->u32FromEntryIndex, pstZoomAttr->u32ToEntryIndex, pstZoomAttr->u32CurEntryIndex);
    if (pstZoomAttr == NULL)
    {
        MVar5 = -0x5ff87ffa;
        DBG_ERR(3374, "null pointer err\n");
    }
    else
    {
        MVar5 = MI_ISP_CHECK_DevChnCreate(devId,chnId);
        if (MVar5 == 0)
        {
            pstChnnInfo = g_stIspModRes.stDevRes[devId].pstChnRes[chnId];
            MI_ISP_IMPL_LockChn(pstChnnInfo);
            MVar2 = pstChnnInfo->stZoomInfo.eZoomStatus;
            if ((MVar2 == E_MI_ISP_ZOOM_STATUS_INVALID) || (MVar2 == E_MI_ISP_ZOOM_STATUS_STOP))
            {
                uVar3 = pstChnnInfo->stZoomInfo.u32EntryNum;
                if ((pstZoomAttr->u32FromEntryIndex < uVar3) && (pstZoomAttr->u32ToEntryIndex < uVar3))
                {
                    CamOsMemcpy(&pstChnnInfo->stZoomInfo.stZoomAttr,pstZoomAttr,0xc);
                    MVar4 = E_MI_ISP_PORT_ZOOM_INCREASE_MODE;
                    pstChnnInfo->stZoomInfo.eZoomStatus = E_MI_ISP_ZOOM_STATUS_START;
                    pstChnnInfo->stZoomInfo.bStartFirst = 1;
                    if (pstZoomAttr->u32ToEntryIndex < pstZoomAttr->u32FromEntryIndex)
                    {
                        MVar4 = E_MI_ISP_PORT_ZOOM_DECLINE_MODE;
                    }
                    else if (pstZoomAttr->u32ToEntryIndex <= pstZoomAttr->u32FromEntryIndex)
                        MVar4 = E_MI_ISP_PORT_ZOOM_DIRECT_MODE;
                    pstChnnInfo->stZoomInfo.eZoomMode = MVar4;
                    MVar5 = 0;
                }
                else
                {
                    MVar5 = -0x5ff87ffd;
                    DBG_ERR(3397, "zoom FromIndex %d ToIndex %d >= max %d \n", pstZoomAttr->u32FromEntryIndex, pstZoomAttr->u32ToEntryIndex, pstChnnInfo->stZoomInfo.u32EntryNum);
                }
            }
            else
            {
                MVar5 = -0x5ff87ff8;
                DBG_ERR(3389, "zoom table is running, can\'t restart, need use MI_ISP_StopPortZoom stop \n");
            }
            MI_ISP_IMPL_UnLockChn(pstChnnInfo);
        }
        else
        {
            MVar5 = -0x5ff87ff8;
            DBG_ERR(3377, "Dev %d, chn %d, not create \n", devId, chnId);
        }
    }
    return MVar5;
}

MI_S32 MI_ISP_IMPL_StopPortZoom(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId)
{
    MI_S32                s32Ret    = MI_SUCCESS;
    MI_ISP_IMPL_ChnRes_t *pstChnRes = NULL;

    DBG_ENTER(0xd60, "DevId%d chn %d \n", devId, chnId);
    if (MI_ISP_CHECK_DevChnCreate(devId, chnId) != MI_SUCCESS)
    {
        DBG_ERR(0xd64, "Dev %d, chn %d, not create \n", devId, chnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    pstChnRes = g_stIspModRes.stDevRes[devId].pstChnRes[chnId];
    MI_ISP_IMPL_LockChn(pstChnRes);
    if (pstChnRes->stZoomInfo.eZoomStatus != E_MI_ISP_ZOOM_STATUS_START)
    {
        s32Ret = MI_ERR_ISP_NOT_SUPPORT;
        DBG_ERR(0xd6f, "zoom table not start \n");
        goto EXIT;
    }
    pstChnRes->stZoomInfo.eZoomStatus = E_MI_ISP_ZOOM_STATUS_STOP;

EXIT:
    MI_ISP_IMPL_UnLockChn(pstChnRes);
    return s32Ret;
}

MI_S32 MI_ISP_IMPL_GetPortCurZoomAttr(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_ISP_ZoomAttr_t *pstZoomAttr)
{
    MI_ISP_IMPL_ChnRes_t *pstChnRes = NULL;

    DBG_ENTER(0xd81, "chn %d, port %d \n", devId, chnId);
    if (pstZoomAttr == NULL)
    {
        DBG_ERR(0xd83, "null pointer err\n");
        return MI_ERR_ISP_NULL_PTR;
    }
    if (MI_ISP_CHECK_DevChnCreate(devId, chnId) != MI_SUCCESS)
    {
        DBG_ERR(0xd86, "Dev %d, chn %d, not create \n", devId, chnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    pstChnRes = g_stIspModRes.stDevRes[devId].pstChnRes[chnId];
    MI_ISP_IMPL_LockChn(pstChnRes);
    CamOsMemcpy(pstZoomAttr, &pstChnRes->stZoomInfo.stZoomAttr, sizeof(MI_ISP_ZoomAttr_t));
    pstZoomAttr->u32CurEntryIndex = pstChnRes->stZoomInfo.u32CurZoomIndex;
    MI_ISP_IMPL_UnLockChn(pstChnRes);
    DBG_EXIT_OK(0xd94, "cur from to index(%d,%d,%d)\n", pstZoomAttr->u32CurEntryIndex, pstZoomAttr->u32FromEntryIndex,
                pstZoomAttr->u32ToEntryIndex);
    return MI_SUCCESS;
}

MI_S32 MI_ISP_IMPL_GetAllMhalChnId(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_U32 *pu32MhalChnNum, MI_U32 *pau32MhalChnId)
{
    MI_ISP_IMPL_ModuleRes_t *pMVar2;
    MI_U32 MVar3;
    MI_ISP_IMPL_ChnRes_t *pMVar4;
    u32 v2;
    u32 v4;

    if (pu32MhalChnNum == NULL)
    {
        DBG_ERR(3864, "null pointer err\n");
    }
    else
    {
        if (pau32MhalChnId != NULL)
        {
            DBG_ENTER(3867, "Dev%u, ChnId %u\n", devId, chnId);
            if ((devId == 0) && (pMVar2 = &g_stIspModRes, g_stIspModRes.stDevRes[0].bCreate == 1))
            {
                if (((chnId < 4) && (pMVar4 = g_stIspModRes.stDevRes[0].pstChnRes[chnId], pMVar4 != NULL)) && (pMVar4->bCreate == 1))
                {
                    v4 = *pu32MhalChnNum;
                    MVar3 = 0;
                    v2 = 0;
                    do
                    {
                        if ((pMVar2->stDevRes[0].stMhalIspChnRes[0].bUsed == 1) && (pMVar2->stDevRes[0].stMhalIspChnRes[0].MainChnId == chnId))
                        {
                            if (v4 <= v2)
                            {
                                DBG_ERR(3898, "Dev%u, ChnId %u, sub chn num larger than max %d\n", 0, chnId, v4);
                                return -0x5ff87ffd;
                            }
                            pau32MhalChnId[v2] = MVar3;
                            v2 = v2 + 1;
                        }
                        MVar3 = MVar3 + 1;
                        pMVar2 = (MI_ISP_IMPL_ModuleRes_t *)(pMVar2->stDevRes[0].stCallBackListHead + 1);
                    } while (MVar3 != 8);
                    *pu32MhalChnNum = v2;
                    DBG_EXIT_OK(3907, "u32SubChnNum %u\n", v2);
                    return 0;
                }
                DBG_ERR(3878, "Dev %u, ChnId %u, check fail \n", 0, chnId);
            }
            else
                DBG_ERR(3871, "Dev %d, check fail \n", devId);
            return -0x5ff87ffc;
        }
        DBG_ERR(3865, "null pointer err\n");
    }
    return -0x5ff87ffa;
}

MI_S32 MI_ISP_IMPL_InitCus3a(MI_ISP_DEV devId)
{
    return 0;
}

MI_S32 MI_ISP_IMPL_ReleaseCus3a(MI_ISP_DEV devId)
{
    return MI_SUCCESS;
}


MI_S32 MI_ISP_IMPL_Cus3aEnUsrAE(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_BOOL bEn)
{
    return MI_SUCCESS;
}

MI_S32 MI_ISP_IMPL_Cus3aEnUsrAWB(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_BOOL bEn)
{
    return MI_SUCCESS;
}

MI_S32 MI_ISP_IMPL_Cus3aEnUsrAF(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_BOOL bEn)
{
    return MI_SUCCESS;
}

MI_S32 MI_ISP_IMPL_Cus3aCondUpdate(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_U32 u32AlgoType, MI_U8 bEnable)
{
    return MI_SUCCESS;
}

MI_S32 MI_ISP_IMPL_Cus3aCondWait(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_U32 u32AlgoType, MI_U8 bEnable, MI_U32 u32TimeWait)
{
    return MI_SUCCESS;
}

MI_S32 MI_ISP_IMPL_Cus3aTriggerEvent(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_U32 u32AlgoType, MI_U8 bEnable)
{
    return MI_SUCCESS;
}

