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
#include "../../interface/include/internal/kernel/mi_common_internal.h"
#include "../../interface/include/internal/kernel/mi_print.h"
#include "../../interface/include/common/mi_common_modparam.h"
#include "../../interface/include/sys/mi_sys_internal.h"
#include "../../interface/include/sys/mi_sys_internal_rel.h"
#include "../../interface/include/isp/mhal_vpe_isp.h"
#include "../../interface/include/isp/mi_isp_internal.h"
#include "../../interface/include/sensor/mi_sensor_internal.h"
#include "../../interface/include/vif/mi_vif_internal.h"
#include "../common/hal_common/mhal_common.h"
#include "../sys/hal_common/mhal_cmdq.h"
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
#include "hal_common/ifado/hal_interrupt_handler.h"

#include "mi_isp_local.h"

#define MI_ISP_IMPL_C

#define MI_ISP_MAX_DEVICE_NUM     1
#define MI_ISP_MAX_CHN_NUM        3
#define MI_ISP_MAX_MHAL_CHN_NUM   7
#define MI_ISP_MAX_PLANE_NUM      2
#define MI_ISP_MAX_SUBCHN_NUM     8
#define MI_ISP_MAX_PORT_NUM       2
#define MI_ISP_MAX_DROP_FENCE_NUM 8
#define MI_ISP_CMDQ_MIN_IDLE_NUM  2420
#define MI_ISP_IQ_API_DATA_SIZE   0x14000

#define MI_PRINT_MATCH IS_PRINT_MATCH_isp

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

MI_BOOL IS_PRINT_MATCH_isp(int level, const char *file, const char *func);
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

static MI_S32 _MI_ISP_IMPL_MapChnInportToPassPortId(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_PORT InportId, MI_ISP_IMPL_PassId_e ePassId, MI_U8 u8PassPortId)
{
    MI_S32 s32Ret = MI_SUCCESS;

    pstChnRes->stInPortRes[InportId].ePassId      = ePassId;
    pstChnRes->stInPortRes[InportId].u8PassPortId = u8PassPortId;

    return s32Ret;
}

static MI_S32 _MI_ISP_IMPL_MapChnOutportToPassPortId(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_PORT OutportId, MI_U8 u8PassPortId)
{
    MI_ISP_IMPL_PassId_e ePassId = E_MI_ISP_PRE_PASSID;

    if (OutportId == E_MI_ISP_OUTPUTPORT2_IR)
    {
        return MI_ERR_ISP_ILLEGAL_PARAM;
    }
    MI_ISP_TRANS_FuncToPassId(E_MI_ISP_FUNC_DMA420, pstChnRes, &ePassId);

    pstChnRes->stOutPortRes[OutportId].ePassId      = ePassId;
    pstChnRes->stOutPortRes[OutportId].u8PassPortId = u8PassPortId;

    return MI_SUCCESS;
}

static MI_S32 _MI_ISP_IMPL_SetChnInitParam(MI_ISP_IMPL_ChnRes_t *pstChnRes)
{
    MI_U32                          u32PortId        = 0;
    MI_U32                          u32SubChnId      = 0;
    MI_ISP_IMPL_PassId_e            ePassId          = E_MI_ISP_PRE_PASSID;
    MI_ISP_IMPL_PassCommonRes_t *   pstPassCommonRes = NULL;
    MI_ISP_IMPL_ModuleDbglAttr_t *  pstModuleDbgAttr = g_stIspModRes.pstModuleDbgAttr;
    MI_ISP_IMPL_DevDbgAttr_t *      pstDevDbgAttr    = &pstModuleDbgAttr->stDevDbgAttr[pstChnRes->devId];
    MI_ISP_IMPL_HWOutPortDbgAttr_t *pstPortDbgAttr   = NULL;

    pstChnRes->u32SkipPass = (1 << E_MI_ISP_USER_PASSID) | (1 << E_MI_ISP_POST_PASSID);
    MI_ISP_TRANS_SegToFuncNodeMaskAndSkipPass(E_MHAL_ISP_SEG_NONE, E_MHAL_ISP_SEG_NONE, E_MI_ISP_CUST_SEG_MODE_NONE, pstChnRes);
    pstChnRes->eLastPass  = E_MI_ISP_PRE_PASSID;
    pstChnRes->eFirstPass = E_MI_ISP_PRE_PASSID;

    if (pstDevDbgAttr->au8SensorPadMap[pstChnRes->chnId][0] || pstDevDbgAttr->au8SensorPadMap[pstChnRes->chnId][1])
    {
        CamOsMemcpy(pstChnRes->u8SensorPadMap, pstDevDbgAttr->au8SensorPadMap[pstChnRes->chnId], sizeof(pstChnRes->u8SensorPadMap));
    }
    if (pstDevDbgAttr->u32ChnDbgLv[pstChnRes->chnId][0] == pstChnRes->chnId)
    {
        pstPassCommonRes                          = MI_ISP_PASS_GetPassCommonRes(pstChnRes, pstDevDbgAttr->u32ChnDbgLv[pstChnRes->chnId][1]);
        pstPassCommonRes->stPassDbgInfo.u32Dbglev = pstDevDbgAttr->u32ChnDbgLv[pstChnRes->chnId][2];
    }

    CamOsMemset(&pstChnRes->stInPortRes[0], 0, sizeof(MI_ISP_IMPL_PortRes_t));
    _MI_ISP_IMPL_MapChnInportToPassPortId(pstChnRes, 0, pstChnRes->eFirstPass, 0);
    for (u32PortId = 0; u32PortId < MI_ISP_MAX_PORT_NUM; u32PortId++)
    {
        CamOsMemset(&pstChnRes->stOutPortRes[u32PortId], 0, sizeof(MI_ISP_IMPL_PortRes_t));
        pstChnRes->stOutPortRes[u32PortId].u8PassPortId = u32PortId;
        _MI_ISP_IMPL_MapChnOutportToPassPortId(pstChnRes, u32PortId, u32PortId);
    }

    for (u32SubChnId = 0; u32SubChnId < pstChnRes->u32TotalMultiChnNum; u32SubChnId++)
    {
        pstChnRes->stSubChnRes[u32SubChnId].u32SubChnId                    = u32SubChnId;
        pstChnRes->stSubChnRes[u32SubChnId].stMhalIspInputCfg.ePixelFormat = RGB_BAYER_PIXEL(E_MI_SYS_DATA_PRECISION_14BPP, E_MI_SYS_PIXEL_BAYERID_GR);
    }

    for (ePassId = E_MI_ISP_PRE_PASSID; ePassId < E_MI_ISP_USER_PASSID; ePassId++)
    {
        pstPassCommonRes = MI_ISP_PASS_GetPassCommonRes(pstChnRes, ePassId);
        CamOsAtomicSet(&pstPassCommonRes->stAtomTask, 0);
        pstPassCommonRes->ePassId                                        = ePassId;
        pstPassCommonRes->stPassDbgInfo.bDumpPort                        = 0xff;
        pstPassCommonRes->chnId                                          = pstChnRes->chnId;
        pstPassCommonRes->devId                                          = pstChnRes->devId;
        pstPassCommonRes->u8InitAtomValue                                = pstDevDbgAttr->au8ChnMaxEnqTasks[pstChnRes->chnId];
        pstPassCommonRes->stInputPortRes[0].stBindSetting.u16BindMode    = E_MI_SYS_BIND_TYPE_FRAME_BASE;
        pstPassCommonRes->stInputPortRes[0].stBindModeInfo.eModId        = E_MI_MODULE_ID_MAX;
        pstPassCommonRes->stInputPortRes[0].stInputBuffInfo.ePixelFormat = E_MI_SYS_PIXEL_FRAME_FORMAT_MAX;
        for (u32PortId = 0; u32PortId < MI_ISP_MAX_PORT_NUM; u32PortId++)
        {
            pstPortDbgAttr = &g_stIspModRes.pstModuleDbgAttr->stHWOutPortDbgAttr[u32PortId];

            pstPassCommonRes->stOutputPortRes[u32PortId].stBindSetting.u16BindMode = u32PortId == 0 ? 0 : E_MI_SYS_BIND_TYPE_FRAME_BASE;
            pstPassCommonRes->stOutputPortRes[u32PortId].stBindModeInfo.eModId     = E_MI_MODULE_ID_MAX;
            pstPassCommonRes->stOutputPortRes[u32PortId].stPortDebugInfo.bCrcCheck = pstPortDbgAttr->bCrcCheck;
            pstPassCommonRes->stOutputPortRes[u32PortId].stPortDebugInfo.u32BaseFrameIdx = pstPortDbgAttr->u32BaseFrameIdx;
        }
        pstPassCommonRes->stPassSeg.eFrom     = E_MHAL_ISP_SEG_NONE;
        pstPassCommonRes->stPassSeg.eTo       = E_MHAL_ISP_SEG_NONE;
        pstPassCommonRes->u32NeedDropFrameCnt = g_stIspModRes.pstModuleDbgAttr->u32DefaultDropNum;
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_ISP_IMPL_GetMhalChnId(MI_ISP_DEV DevId, MI_ISP_CHANNEL MiChnId, MHalVpeSensorID_e eMhalSnrBindId, MI_U32 *pu32MhalChnId)
{
    MI_U32                u32MhalChnId = 0;
    MI_ISP_IMPL_DevRes_t *pstDevRes    = &g_stIspModRes.stDevRes[DevId];

    if (pstDevRes->stMhalIspChnRes[MiChnId].bUsed == FALSE)
    {
        *pu32MhalChnId                                            = MiChnId;
        pstDevRes->stMhalIspChnRes[*pu32MhalChnId].bUsed          = TRUE;
        pstDevRes->stMhalIspChnRes[*pu32MhalChnId].MainChnId      = MiChnId;
        pstDevRes->stMhalIspChnRes[*pu32MhalChnId].eMhalSnrBindId = eMhalSnrBindId;
    }
    else
    {
        for (u32MhalChnId = MI_ISP_MAX_CHN_NUM; u32MhalChnId < MI_ISP_MAX_MHAL_CHN_NUM; u32MhalChnId++)
        {
            if (pstDevRes->stMhalIspChnRes[u32MhalChnId].bUsed == FALSE)
            {
                *pu32MhalChnId                                          = u32MhalChnId;
                pstDevRes->stMhalIspChnRes[u32MhalChnId].bUsed          = TRUE;
                pstDevRes->stMhalIspChnRes[u32MhalChnId].MainChnId      = MiChnId;
                pstDevRes->stMhalIspChnRes[u32MhalChnId].eMhalSnrBindId = eMhalSnrBindId;
                break;
            }
        }
    }
    return MI_SUCCESS;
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
    MS_S32                    s32Ret            = MI_SUCCESS;
    MI_ISP_IMPL_DevRes_t *    pstDevRes         = NULL;
    MI_ISP_IMPL_DevRes_t *    pstMainDevRes     = NULL;
    MI_ISP_IMPL_DevDbgAttr_t *pstMainDevDbgAttr = NULL;

    if (devId >= MI_ISP_MAX_DEVICE_NUM)
    {
        DBG_ERR(904, "dev%d max %d err\n", devId, MI_ISP_MAX_DEVICE_NUM);
        return MI_ERR_ISP_ILLEGAL_PARAM;
    }

    pstDevRes         = &g_stIspModRes.stDevRes[devId];
    pstMainDevRes     = &g_stIspModRes.stDevRes[pstDevRes->mainDevId];
    pstMainDevDbgAttr = &g_stIspModRes.pstModuleDbgAttr->stDevDbgAttr[pstMainDevRes->devId];

    if (pstMainDevDbgAttr->bProtectBuff == TRUE && pstMainDevDbgAttr->phyProtectBuff == phyAddr)
    {
        g_mi_sys_internal_apis.mi_sys_SetMiuProtect(0, 3, pstMainDevDbgAttr->s8IPClientId, (phyAddr + 0x1fff) & 0xffffffffffffe000ULL,
                             (phyAddr + pstMainDevDbgAttr->u32ProtectBuffSize) & 0xffffffffffffe000ULL, 0);
    }

    s32Ret = g_mi_sys_internal_apis.mi_sys_PrivateDevChnHeapFree(pstMainDevRes->hMiDev, 0, phyAddr);

    return s32Ret;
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
            DBG_KMSG(279, "get group id %d\n", eIspChGroup);
            break;
        }
        else if (g_stIspModRes.bUseIspChCroup[eGroupId] == TRUE && u32Sync3aType && g_stIspModRes.u32Sync3aType[eGroupId] == u32Sync3aType)
        {
            g_stIspModRes.u8UseIspChGroupCnt[eGroupId]++;
            eIspChGroup = eGroupId;
            s32Ret      = MI_SUCCESS;
            DBG_KMSG(279, "get group id %d\n", eIspChGroup);
            break;
        }
    }
    *peIspChGroup = eIspChGroup;
    return s32Ret;
}

MS_S32 MI_ISP_IMPL_MiSysFlashCache(void *pVirtAddr, MS_U32 u32Size)
{
    MI_BUG_ON(932, pVirtAddr == NULL);

    return g_mi_sys_internal_apis.mi_sys_VFlushInvCache(pVirtAddr, u32Size);
}

void MI_ISP_IMPL_MiSysUnMap(void *pVirtAddr)
{
    MI_BUG_ON(944, pVirtAddr == NULL);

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
    MI_U32                       u32RetryCnt          = 50;
    MI_BOOL                      bHavePassNotDone     = FALSE;
    MI_ISP_IMPL_PassCommonRes_t *pstPrePassCommonRes  = &pstChnRes->stIspPrePassRes.stPassCommonRes;
    MI_ISP_IMPL_PassCommonRes_t *pstUsrPassCommonRes  = &pstChnRes->stIspUserPassRes.stPassCommonRes;
    MI_ISP_IMPL_PassCommonRes_t *pstPostPassCommonRes = &pstChnRes->stIspPostPassRes.stPassCommonRes;

    do
    {
        bHavePassNotDone = FALSE;
        if (CamOsAtomicRead(&pstDevRes->stDevAtomRealtimeBind) > 1)
        {
            bHavePassNotDone = (CamOsAtomicRead(&pstDevRes->stDevEnqAtom[0]) + CamOsAtomicRead(&pstDevRes->stDevEnqAtom[1])
                                + CamOsAtomicRead(&pstDevRes->stDevEnqAtom[2]))
                               != 0;
        }
        else if (CamOsAtomicRead(&pstPrePassCommonRes->stAtomTask) != 0)
        {
            bHavePassNotDone = TRUE;
            g_mi_sys_internal_apis.mi_sys_NotifyWakeupISREvent(pstDevRes->hMiDev, E_MI_ISP_PRE_PASSID, -1, FALSE);
        }
        if (CamOsAtomicRead(&pstUsrPassCommonRes->stAtomTask) != 0)
        {
            bHavePassNotDone = TRUE;
            g_mi_sys_internal_apis.mi_sys_NotifyWakeupISREvent(pstDevRes->hMiDev, E_MI_ISP_USER_PASSID, -1, FALSE);
        }
        if (CamOsAtomicRead(&pstPostPassCommonRes->stAtomTask) != 0)
        {
            bHavePassNotDone = TRUE;
            g_mi_sys_internal_apis.mi_sys_NotifyWakeupISREvent(pstDevRes->hMiDev, E_MI_ISP_POST_PASSID, -1, FALSE);
        }
        if (!bHavePassNotDone)
        {
            return MI_SUCCESS;
        }
        CamOsMsSleep(20);
        u32RetryCnt--;
    } while (u32RetryCnt);

    DBG_WRN(514, "dev%d, chn%d, try 1s, atom not ==0. pre %d, user %d, post %d\n", pstDevRes->devId, pstChnRes->chnId,
            CamOsAtomicRead(&pstPrePassCommonRes->stAtomTask), CamOsAtomicRead(&pstUsrPassCommonRes->stAtomTask),
            CamOsAtomicRead(&pstPostPassCommonRes->stAtomTask));
    return MI_SUCCESS;
}

MS_S32 MI_ISP_IMPL_MiSysAlloc(MHAL_ISP_DEV devId, MS_U8 *pu8Name, MS_U32 u32Size, MS_PHYADDR *phyAddr)
{
    MI_S32                    s32Ret            = MI_SUCCESS;
    MI_ISP_IMPL_DevRes_t *    pstDevRes         = NULL;
    MI_ISP_IMPL_DevRes_t *    pstMainDevRes     = NULL;
    MI_ISP_IMPL_DevDbgAttr_t *pstDevDbgAttr     = NULL;
    MI_ISP_IMPL_DevDbgAttr_t *pstMainDevDbgAttr = NULL;

    if (devId >= MI_ISP_MAX_DEVICE_NUM)
    {
        DBG_ERR(854, "dev%d max %d err \n", devId, MI_ISP_MAX_DEVICE_NUM);
        return MI_ERR_ISP_ILLEGAL_PARAM;
    }

    pstDevRes         = &g_stIspModRes.stDevRes[devId];
    pstDevDbgAttr     = &g_stIspModRes.pstModuleDbgAttr->stDevDbgAttr[pstDevRes->devId];
    pstMainDevRes     = &g_stIspModRes.stDevRes[pstDevRes->mainDevId];
    pstMainDevDbgAttr = &g_stIspModRes.pstModuleDbgAttr->stDevDbgAttr[pstMainDevRes->devId];
    MI_BUG_ON(864, phyAddr == NULL);

    s32Ret = g_mi_sys_internal_apis.mi_sys_PrivateDevChnHeapAlloc(pstMainDevRes->hMiDev, 0, NULL, pu8Name ? pu8Name : (MS_U8 *)"isp-mhal", u32Size, phyAddr, FALSE);

    if (pstDevDbgAttr->bProtectBuff == TRUE && pu8Name != NULL
        && CamOsStrncmp((char *)pu8Name, (char *)pstMainDevDbgAttr->s8ProtectBuffName, sizeof(pstMainDevDbgAttr->s8ProtectBuffName)) == 0)
    {
        MS_PHYADDR phyprotect = *phyAddr;

        g_mi_sys_internal_apis.mi_sys_SetMiuProtect(0, 3, pstMainDevDbgAttr->s8IPClientId, (phyprotect + 0x1fff) & 0xffffffffffffe000ULL,
                             (phyprotect + u32Size) & 0xffffffffffffe000ULL, 1);
        pstMainDevDbgAttr->u32ProtectBuffSize = u32Size;
        pstMainDevDbgAttr->phyProtectBuff     = phyprotect;
    }

    return s32Ret;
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

    DBG_ENTER(3252, "dev%d, chnl%d, SkipFrameNum %d \n", devId, chnId, u32FrameNum);
    if (MI_ISP_CHECK_DevChnCreate(devId, chnId) != MI_SUCCESS)
    {
        DBG_ERR(3256, "Dev %d, chn %d, not create \n", devId, chnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    pstChnRes = g_stIspModRes.stDevRes[devId].pstChnRes[chnId];
    MI_ISP_IMPL_LockChn(pstChnRes);
    pstPassCommonRes                      = MI_ISP_PASS_GetPassCommonRes(pstChnRes, pstChnRes->eLastConfigPass);
    pstPassCommonRes->u32NeedDropFrameCnt = u32FrameNum;
    MI_ISP_IMPL_UnLockChn(pstChnRes);
    DBG_EXIT_OK(3267, "");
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
    MI_ISP_DBG(pstDevDbgAttr->u32Dbglev, 0x4, 659, "dev%d irqstatus %d time %llu\n", pstDevRes->devId, eIrqStatus, u64Time);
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
                    DBG_ERR(694, "drop list Full\n");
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
            MI_ISP_DBG(pstDevDbgAttr->u32Dbglev, 0x4, 726, "isr dma done cnt %d,status %d, time %llu \n",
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
    MI_ISP_IMPL_DevRes_t *        pstDevRes        = NULL;
    MI_ISP_IMPL_ChnRes_t *        pstChnRes        = NULL;
    MI_ISP_IMPL_ModuleDbglAttr_t *pstModuleDbgAttr = g_stIspModRes.pstModuleDbgAttr;
    MI_S32                        s32Ret           = MI_SUCCESS;
    MI_U64                        u64StartTime     = 0;
    MI_U64                        u64ResetTime     = 0;
    MI_U64                        u64AllDoneTime   = 0;
    MI_U64                        u64EndTime       = 0;
    CamOsTimespec_t               stTime;

    DBG_ENTER(2451, "dev %d, chn %d stop\n", devId, chnId);
    CamOsGetMonotonicTime(&stTime);
    u64StartTime = stTime.nSec * 1000000ULL + stTime.nNanoSec / 1000;
    if (MI_ISP_CHECK_DevChnCreate(devId, chnId) != MI_SUCCESS)
    {
        DBG_ERR(2456, "Dev %d, chn %d, not create \n", devId, chnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    pstDevRes = &g_stIspModRes.stDevRes[devId];
    pstChnRes = pstDevRes->pstChnRes[chnId];
    if (pstChnRes->bStart == TRUE)
    {
        MI_ISP_IMPL_LockChn(pstChnRes);
        CamOsAtomicDecReturn(&pstDevRes->stDevStartAtom);
        pstChnRes->bStart = FALSE;
        if (pstModuleDbgAttr->bFlushBuffer == FALSE)
        {
            pstDevRes->pstCmdQInf->MHAL_CMDQ_CmdqResetEngine(pstDevRes->pstCmdQInf);
            HAL_CMDQ_GetInternalApis()->mhal_cmdq_WriteRegCmdqMaskWithInt(
                pstDevRes->pstCmdQInf, pstDevRes->pstCmdQInf->MHAL_CMDQ_CmdqGetSWDummyRegAddr(pstDevRes->pstCmdQInf),
                pstDevRes->u16TaskFence + 1, 0xffff, E_MHAL_CMDQ_RUN_CMD_INT_SEL0);
            pstDevRes->pstCmdQInf->MHAL_CMDQ_KickOffCmdq(pstDevRes->pstCmdQInf);
        }
        MI_ISP_IMPL_UnLockChn(pstChnRes);
        g_mi_sys_internal_apis.mi_sys_NotifyWakeupISREvent(pstDevRes->hMiDev, E_MI_ISP_PRE_PASSID, -1, FALSE);
        CamOsGetMonotonicTime(&stTime);
        u64ResetTime = stTime.nSec * 1000000ULL + stTime.nNanoSec / 1000;
        _MI_ISP_IMPL_CheckChnAllTaskDone(pstDevRes, pstChnRes);
        CamOsGetMonotonicTime(&stTime);
        u64AllDoneTime = stTime.nSec * 1000000ULL + stTime.nNanoSec / 1000;
        s32Ret         = g_mi_sys_internal_apis.mi_sys_DisableInputPort(pstDevRes->hMiDev, chnId, E_MI_ISP_PRE_PASSID, 0, 1000);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_WRN(2507, "Dev %d, Chn %d, mi_sys_DisableInputPort timeout\n", devId, chnId);
        }
        s32Ret = g_mi_sys_internal_apis.mi_sys_DisableChannel(pstDevRes->hMiDev, chnId);
        MI_BUG_ON(2509, s32Ret != MI_SUCCESS);
        MI_ISP_PASS_SetEnqueueMsg(devId, chnId, pstChnRes->eFirstConfigPass, FALSE);
        CamOsGetMonotonicTime(&stTime);
        u64EndTime = stTime.nSec * 1000000ULL + stTime.nNanoSec / 1000;
    }
    else
    {
        DBG_WRN(2531, "Dev %d, chn %d have stop \n", devId, chnId);
    }
    DBG_EXIT_OK(2536, "stop total %llu, reset %llu, checkalldone %llu, sysdisable %llu \n", u64EndTime - u64StartTime,
                u64ResetTime - u64StartTime, u64AllDoneTime - u64ResetTime, u64EndTime - u64AllDoneTime);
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
        DBG_ERR(2551, "null pointer err\n");
        return MI_ERR_ISP_NULL_PTR;
    }

    DBG_ENTER(2552, "dev %d, chn %d, port%d, croprect(%d,%d,%d,%d), pixel %d Compress %d, layout %d\n", devId, chnId, portId,
              pstOutPortParam->stCropRect.u16X, pstOutPortParam->stCropRect.u16Y, pstOutPortParam->stCropRect.u16Width,
              pstOutPortParam->stCropRect.u16Height, pstOutPortParam->ePixelFormat, pstOutPortParam->eCompressMode,
              pstOutPortParam->eBufLayout);

    if (MI_ISP_CHECK_DevChnCreateOutputPortSupport(devId, chnId, portId) != MI_SUCCESS)
    {
        DBG_ERR(2559, "Dev %d, chn %d, not create \n", devId, chnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    pstMainChnRes = g_stIspModRes.stDevRes[devId].pstChnRes[chnId];
    if (!MI_ISP_CHECK_ModuleOutputParamValid(pstMainChnRes, portId, pstOutPortParam))
    {
        DBG_WRN(2568, "dev %d chnid %d, port %d param invaild \n", devId, chnId, portId);
        return s32Ret;
    }

    MI_ISP_IMPL_LockChn(pstMainChnRes);
    if (MI_ISP_PASS_GetPassOutPortRes(pstMainChnRes, portId, &pstPassOutputPortRes) != MI_SUCCESS)
    {
        DBG_ERR(2576, "dev %d chnid %d, port %d get pass port failed\n", devId, chnId, portId);
        s32Ret = MI_ERR_ISP_NOT_SUPPORT;
        goto EXIT;
    }

    MI_ISP_PLATFORM_GetOutputAlign(pstOutPortParam->ePixelFormat, pstOutPortParam->eCompressMode, &stOutputAlign);
    pstPassOutputPortRes->stOrgOutPutParam.stCropRect.u16X = MI_ISP_ALIGN_UP(pstOutPortParam->stCropRect.u16X, 2);
    pstPassOutputPortRes->stOrgOutPutParam.stCropRect.u16Y = MI_ISP_ALIGN_UP(pstOutPortParam->stCropRect.u16Y, 2);
    pstPassOutputPortRes->stOrgOutPutParam.stCropRect.u16Width =
        pstOutPortParam->stCropRect.u16Width / stOutputAlign.u16Width * stOutputAlign.u16Width;
    pstPassOutputPortRes->stOrgOutPutParam.stCropRect.u16Height =
        pstOutPortParam->stCropRect.u16Height / stOutputAlign.u16Height * stOutputAlign.u16Height;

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
    DBG_EXIT_OK(2606, "IspBufLayout %d\n", pstPassOutputPortRes->eOrgIspBufLayout);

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
        DBG_ERR(2620, "null pointer err\n");
        return MI_ERR_ISP_NULL_PTR;
    }

    DBG_ENTER(2621, "dev %d, chn %d, port%d\n", devId, chnId, portId);

    if (MI_ISP_CHECK_DevChnCreateOutputPortSupport(devId, chnId, portId) != MI_SUCCESS)
    {
        DBG_ERR(2625, "Dev %d, chn %d, not create \n", devId, chnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    pstMainChnRes = g_stIspModRes.stDevRes[devId].pstChnRes[chnId];
    MI_ISP_IMPL_LockChn(pstMainChnRes);
    if (MI_ISP_PASS_GetPassOutPortRes(pstMainChnRes, portId, &pstPassOutputPortRes) != MI_SUCCESS)
    {
        DBG_ERR(2635, "dev %d chnid %d, port %d get pass port failed\n", devId, chnId, portId);
        MI_ISP_IMPL_UnLockChn(pstMainChnRes);
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    *pstOutPortParam = pstPassOutputPortRes->stOrgOutPutParam;
    MI_ISP_IMPL_UnLockChn(pstMainChnRes);

    DBG_EXIT_OK(2644, "getoutput param crop(%d,%d,%d,%d), pixel %d, compress %d, layout %d\n", pstOutPortParam->stCropRect.u16X,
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
    MI_ISP_OutPortParam_t *pstOrgOutPutParam = NULL;
    MI_U16                       u16StrideAlign    = 1;

    CamOsMemset(&stPortExtAlignCfg, 0, sizeof(MI_SYS_FrameBufExtraConfig_t));
    DBG_ENTER(2665, "dev %d, chn %d, port%d Enable\n", devId, chnId, portId);

    if (MI_ISP_CHECK_DevChnCreateOutputPortSupport(devId, chnId, portId) != MI_SUCCESS)
    {
        s32Ret = MI_ERR_ISP_NOT_SUPPORT;
        DBG_ERR(2669, "Dev %d, chn %d, not create \n", devId, chnId);
        return s32Ret;
    }

    pstMainDevRes = &g_stIspModRes.stDevRes[devId];
    pstMainChnRes = pstMainDevRes->pstChnRes[chnId];
    MI_ISP_IMPL_LockChn(pstMainChnRes);

    if (MI_ISP_PASS_GetPassOutPortRes(pstMainChnRes, portId, &pstPassOutputPortRes) != MI_SUCCESS)
    {
        DBG_ERR(2681, "dev %d chnid %d, port %d get pass port failed\n", devId, chnId, portId);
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
        MI_BUG_ON(2702, s32Ret != MI_SUCCESS);

        if (portId != E_MI_ISP_OUTPUTPORT0_REALSCL && portId != E_MI_ISP_OUTPUTPORT3_REALLDC)
        {
            pstOrgOutPutParam = &pstPassOutputPortRes->stOrgOutPutParam;
            MI_ISP_PLATFORM_GetStrideAlign(pstOrgOutPutParam->ePixelFormat, pstOrgOutPutParam->eCompressMode, &u16StrideAlign);
            stPortExtAlignCfg.u16BufHAlignment      = u16StrideAlign;
            stPortExtAlignCfg.u16BufVAlignment      = 2;
            stPortExtAlignCfg.bClearPadding         = FALSE;
            stPortExtAlignCfg.u16BufChromaAlignment = 1;
            g_mi_sys_internal_apis.mi_sys_SetOutputPortBufExtConf(pstMainDevRes->hMiDev, chnId, ePassId, portId, &stPortExtAlignCfg);
        }

        pstPassOutputPortRes->bEnable      = TRUE;
        pstPassOutputPortRes->OutputPortId = portId;
    }
    else
    {
        DBG_WRN(2722, "Dev %d, Chn %d, port %d, have enable \n", devId, chnId, portId);
    }
    DBG_EXIT_OK(2725, "\n");

EXIT:
    MI_ISP_IMPL_UnLockChn(pstMainChnRes);
    return s32Ret;
}

MI_S32 MI_ISP_IMPL_DisableOutputPort(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_ISP_PORT portId)
{
    MI_ISP_IMPL_ChnRes_t *       pstChnRes        = NULL;
    MI_ISP_IMPL_DevRes_t *       pstDevRes        = NULL;
    MI_ISP_IMPL_PassOutputRes_t *pstOutputPortRes = NULL;
    MI_S32                       s32Ret           = MI_SUCCESS;

    DBG_ENTER(2740, "dev %d, chn %d, port%d Disable\n", devId, chnId, portId);
    if (MI_ISP_CHECK_DevChnCreateOutputPortSupport(devId, chnId, portId) != MI_SUCCESS)
    {
        DBG_ERR(2744, "Dev %d, chn %d, not create \n", devId, chnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    pstDevRes = &g_stIspModRes.stDevRes[devId];
    pstChnRes = pstDevRes->pstChnRes[chnId];
    if (MI_ISP_PASS_GetPassOutPortRes(pstChnRes, portId, &pstOutputPortRes) != MI_SUCCESS)
    {
        DBG_ERR(2754, "dev %d chnid %d, port %d get pass port failed\n", devId, chnId, portId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    if (pstOutputPortRes->bEnable == FALSE)
    {
        DBG_WRN(2760, "Dev %d, Chn %d, port %d, have disable \n", devId, chnId, portId);
        return MI_SUCCESS;
    }
    MI_ISP_IMPL_LockChn(pstChnRes);
    pstOutputPortRes->bEnable = FALSE;
    MI_ISP_IMPL_UnLockChn(pstChnRes);
    s32Ret = g_mi_sys_internal_apis.mi_sys_DisableOutputPort(pstDevRes->hMiDev, chnId, E_MI_ISP_PRE_PASSID, portId, 1000);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_WRN(2772, "Dev %d, chnId %d, port %d, mi_sys_DisableOutputPort timeout\n", devId, chnId, portId);
    }
    DBG_EXIT_OK(2775, "\n");
    return MI_SUCCESS;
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
    CamOsPrintf("mhal module [%s] init\n", "isp");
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
    MI_U32                   u32DevId    = 0;
    MI_U32                   u32ChnId    = 0;
    MI_ISP_IMPL_ModuleRes_t *pstModuAttr = &g_stIspModRes;
    MI_ISP_IMPL_DevRes_t *   pstDevRes   = NULL;
    MI_ISP_ProcfsOps_t *     pstProcfsOps;

    CamOsMemset(pstModuAttr, 0, sizeof(MI_ISP_IMPL_ModuleRes_t));
    mhal_isp_insmod();
    for (u32DevId = 0; u32DevId < MI_ISP_MAX_DEVICE_NUM; u32DevId++)
    {
        pstDevRes = &pstModuAttr->stDevRes[u32DevId];
        for (u32ChnId = 0; u32ChnId < MI_ISP_MAX_MHAL_CHN_NUM; u32ChnId++)
        {
            CamOsTsemInit(&pstDevRes->stSetIqApiData[u32ChnId].stIspApiDataMutex, 1);
            CamOsTsemInit(&pstDevRes->stGetIqApiData[u32ChnId].stIspApiDataMutex, 1);
        }
    }

    gp_stIspModDbgParams = CamOsMemAlloc(sizeof(MI_ISP_ModDbgParams_t) + sizeof(MI_ISP_ProcfsOps_t));
    if (gp_stIspModDbgParams == NULL)
    {
        DBG_ERR(1083, "alloc fail \n");
        return MI_ERR_ISP_NOMEM;
    }
    CamOsMemset(gp_stIspModDbgParams, 0, sizeof(MI_ISP_ModDbgParams_t) + sizeof(MI_ISP_ProcfsOps_t));
    gp_stIspModDbgParams->pstIspModRes             = pstModuAttr;
    gp_stIspModDbgParams->pIspRoot                 = g_IspRoot;
    gp_stIspModDbgParams->pstChipInfo              = &g_stChipInfo;
    gp_stIspModDbgParams->pu32IspHalLogFlag        = &g_u32IspHalLogFlag;
    gp_stIspModDbgParams->ptBakMloadHandle         = &g_tBakMloadHandle;
    gp_stIspModDbgParams->pnIspDbgSkipFuncFlag     = &g_nIspDbgSkipFuncFlag;
    gp_stIspModDbgParams->pstCommonIspDev          = g_stCommonIspDev;
    gp_stIspModDbgParams->pstIspInts               = g_stIspInts;
    gp_stIspModDbgParams->pstIspFrameIntervalInfo  = &g_stIspFrameIntervalInfo;
    gp_stIspModDbgParams->pstIspIrqTS              = &g_stIspIrqTS;
    gp_stIspModDbgParams->pu32IspIrqLineCnt        = &g_u32IspIrqLineCnt;
    gp_stIspModDbgParams->pu32IspIrqLineCntStats   = &g_u32IspIrqLineCntStats;
    gp_stIspModDbgParams->pu16IspFrameModeEn       = g_u16IspFrameModeEn;
    gp_stIspModDbgParams->pu16IspChMap             = g_u16IspChMap;
    gp_stIspModDbgParams->pu32IspFrameDoneIntCnt   = &g_u32IspFrameDoneIntCnt;
    gp_stIspModDbgParams->pu32IspFrameDonePeriod   = &g_u32IspFrameDonePeriod;
    gp_stIspModDbgParams->pstDrvIspHnd             = &g_stDrvIspHnd;
    gp_stIspModDbgParams->pstIspDbgRegInfo         = &g_stIspDbgRegInfo;
    pstProcfsOps                                   = (MI_ISP_ProcfsOps_t *)(gp_stIspModDbgParams + 1);
    gp_stIspModDbgParams->pstIspProcfsOps          = pstProcfsOps;
    pstProcfsOps->OnISP_PASS_IsSkip                = MI_ISP_PASS_IsSkip;
    pstProcfsOps->OnISP_PASS_GetPassCommonRes      = MI_ISP_PASS_GetPassCommonRes;
    pstProcfsOps->OnISP_IMPL_StopChannel           = MI_ISP_IMPL_StopChannel;
    pstProcfsOps->OnISP_IMPL_StartChannel          = MI_ISP_IMPL_StartChannel;
    pstProcfsOps->OnISP_IMPL_EnableOutputPort      = MI_ISP_IMPL_EnableOutputPort;
    pstProcfsOps->OnISP_IMPL_DisableOutputPort     = MI_ISP_IMPL_DisableOutputPort;
    pstProcfsOps->OnISP_IMPL_SkipFrame             = MI_ISP_IMPL_SkipFrame;
    pstProcfsOps->OnISP_IMPL_GetChnParam           = MI_ISP_IMPL_GetChnParam;
    pstProcfsOps->OnISP_IMPL_SetChnParam           = MI_ISP_IMPL_SetChnParam;
    pstProcfsOps->OnISP_IMPL_GetOutputPortParam    = MI_ISP_IMPL_GetOutputPortParam;
    pstProcfsOps->OnISP_IMPL_SetOutputPortParam    = MI_ISP_IMPL_SetOutputPortParam;
    pstProcfsOps->OnISP_TRANS_FuncToPassId         = MI_ISP_TRANS_FuncToPassId;
    pstProcfsOps->OnISP_IMPL_LockChn               = MI_ISP_IMPL_LockChn;
    pstProcfsOps->OnISP_IMPL_UnLockChn             = MI_ISP_IMPL_UnLockChn;
    pstProcfsOps->OnCOMMON_ISP_Close               = COMMON_ISP_Close;
    pstProcfsOps->OnCOMMON_ISP_PROC_ConfigDataGen  = COMMON_ISP_PROC_ConfigDataGen;
    pstProcfsOps->DRV_ISP_CLK_GetClkRate           = DRV_ISP_CLK_GetClkRate;
    pstProcfsOps->DRV_ISP_CLK_SetClkRate           = DRV_ISP_CLK_SetClkRate;
    pstProcfsOps->DRV_ISP_PROXY_IpReset            = DRV_ISP_PROXY_IpReset;
    pstProcfsOps->LIBCAMERA_IspMidGetHdrRingDivider = LIBCAMERA_IspMidGetHdrRingDivider;
    pstProcfsOps->LIBCAMERA_IspMidSetHdrRingDivider = LIBCAMERA_IspMidSetHdrRingDivider;
    pstProcfsOps->IspMLoadTableGet                 = IspMLoadTableGet;
    pstProcfsOps->BufPoolGetMaxUsed                = BufPoolGetMaxUsed;
    pstProcfsOps->IspLogSetEn                      = IspLogSetEn;
    pstProcfsOps->CameraDebugSetControlFlag        = CameraDebugSetControlFlag;
    pstProcfsOps->HalIspMaskIntAll                 = HalIspMaskIntAll;
    pstProcfsOps->DrvIspMloadRead                  = DrvIspMloadRead;
    pstProcfsOps->IspHalDbgRegtoStr                = IspHalDbgRegtoStr;
    pstProcfsOps->IspHalDbgRegDump                 = IspHalDbgRegDump;
    pstProcfsOps->IspHalDbgRegRelease              = IspHalDbgRegRelease;
    g_mi_sys_internal_apis.mi_sys_Debug_InitMod(E_MI_MODULE_ID_ISP, gp_stIspModDbgParams);
    return MI_SUCCESS;
}

MI_S32 MI_ISP_IMPL_Rmmod(void)
{
    MI_U32                   u32DevId    = 0;
    MI_U32                   u32ChnId    = 0;
    MI_ISP_IMPL_ModuleRes_t *pstModuAttr = &g_stIspModRes;
    MI_ISP_IMPL_DevRes_t *   pstDevRes   = NULL;

    mhal_isp_rmmod();
    if (gp_stIspModDbgParams->pstIspDbgRegInfo->pRegs)
    {
        CamOsMemRelease(gp_stIspModDbgParams->pstIspDbgRegInfo->pRegs);
    }
    CamOsMemRelease(gp_stIspModDbgParams);
    gp_stIspModDbgParams = NULL;
    for (u32DevId = 0; u32DevId < MI_ISP_MAX_DEVICE_NUM; u32DevId++)
    {
        pstDevRes = &pstModuAttr->stDevRes[u32DevId];
        for (u32ChnId = 0; u32ChnId < MI_ISP_MAX_MHAL_CHN_NUM; u32ChnId++)
        {
            CamOsTsemDeinit(&pstDevRes->stSetIqApiData[u32ChnId].stIspApiDataMutex);
            CamOsTsemDeinit(&pstDevRes->stGetIqApiData[u32ChnId].stIspApiDataMutex);
        }
    }
    return MI_SUCCESS;
}

MI_S32 MI_ISP_IMPL_Init(void)
{
    MI_ISP_DEV               devId                = 0;
    MI_U32                   i                    = 0;
    CamOsThreadAttrb_t       stDumpTaskThreadAttr = {0};
    MI_ISP_IMPL_ModuleRes_t *pstModuAttr          = &g_stIspModRes;

    CamOsMemset(&stDumpTaskThreadAttr, 0, sizeof(CamOsThreadAttrb_t));
    DBG_ENTER(1179, "");
    if (pstModuAttr->u32InitCnt++ > 0)
    {
        DBG_WRN(1185, "Already Initialized\n");
        return MI_SUCCESS;
    }

    pstModuAttr->u32ChipRevision = CamOsChipRevision();
    pstModuAttr->eCurrChipIdx    = mi_sys_GetPlatFormIdx();
    CamOsPrintf("chipidx %d, revision %d \n", pstModuAttr->eCurrChipIdx, pstModuAttr->u32ChipRevision);
    for (devId = 0; devId < MI_ISP_MAX_DEVICE_NUM; devId++)
    {
        MI_ISP_IMPL_DevRes_t *pstDevRes = &pstModuAttr->stDevRes[devId];

        for (i = 0; i < 2; i++)
        {
            if (pstDevRes->stCallBackListHead[i].stCBListHead.pNext == NULL || pstDevRes->stCallBackListHead[i].stCBListHead.pPrev == NULL)
            {
                CAM_OS_INIT_LIST_HEAD(&pstDevRes->stCallBackListHead[i].stCBListHead);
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
        DBG_ERR(1217, "create dumptask Thread Fail.\n");
    }
    if (MI_ISP_MODPARAM_ModuleDbgInit() != MI_SUCCESS)
    {
        DBG_ERR(1223, "ModuleDbg init fail\n");
        CamOsThreadStop(pstModuAttr->hDumptaskThread);
        CamOsTsemDeinit(&pstModuAttr->stDumpTask_semlock);
        CamOsTsemDeinit(&pstModuAttr->stIqApiData_hash_semphore);
        pstModuAttr->u32InitCnt--;
        return MI_ERR_ISP_NOMEM;
    }
    DBG_EXIT_OK(1226, "");
    return MI_SUCCESS;
}

MI_S32 MI_ISP_IMPL_CreateDevice(MI_ISP_DEV MultiDevId, MI_ISP_DevAttr_t *pstDevAttr)
{
    mi_sys_ModuleDevInfo_t *  pstModInfo     = NULL;
    MI_ISP_IMPL_DevRes_t *    pstDevRes      = NULL;
    MI_ISP_IMPL_DevDbgAttr_t *pstDevDbgAttr  = NULL;
    MI_ISP_IMPL_DevRes_t *    pstSubDevRes   = NULL;
    MI_S32                    s32Ret         = MI_SUCCESS;
    MI_ISP_DEV                devId          = 0;
    MI_ISP_DEV                subDevID       = 0;
    MI_ISP_CHANNEL            chnId          = 0;
    MI_U32                    u32SubDevNum   = 1;
    MI_U32                    u32SubDevIndex = 0;
    MI_U32                    i              = 0;
    MI_BOOL                   bAwake         = FALSE;
    MI_BOOL                   bInit          = FALSE;
    MI_BOOL                   bIrq           = FALSE;

    if (pstDevAttr == NULL)
    {
        DBG_ERR(1330, "null pointer err\n");
        return MI_ERR_ISP_NULL_PTR;
    }
    if (!MI_ISP_PLATFORM_MultiDevIdSupport(MultiDevId))
    {
        DBG_ERR(1335, "MultiDevId %d not support \n", MultiDevId);
        return MI_ERR_ISP_ILLEGAL_PARAM;
    }
    devId      = MultiDevId;
    pstModInfo = CamOsMemAlloc(sizeof(mi_sys_ModuleDevInfo_t));
    if (pstModInfo == NULL)
    {
        DBG_ERR(1349, "DEV %d, alloc fail \n", devId);
        return MI_ERR_ISP_NOMEM;
    }
    CamOsMemset(pstModInfo, 0, sizeof(mi_sys_ModuleDevInfo_t));

    s32Ret = MI_ISP_CHECK_DevAttr(devId, pstDevAttr);
    if (s32Ret != MI_SUCCESS && s32Ret != MI_ERR_ISP_EXIST)
    {
        s32Ret = MI_ERR_ISP_NOT_SUPPORT;
        DBG_ERR(1359, "devId %d, no support \n", devId);
        goto EXIT;
    }
    DBG_ENTER(1363, "Dev 0x%x, Device stitch mask %d \n", MultiDevId, pstDevAttr->u32DevStitchMask);
    pstDevRes     = &g_stIspModRes.stDevRes[devId];
    pstDevDbgAttr = &g_stIspModRes.pstModuleDbgAttr->stDevDbgAttr[devId];
    if (s32Ret == MI_SUCCESS)
    {
        pstModInfo->eModuleId          = E_MI_MODULE_ID_ISP;
        pstModInfo->u8DevId            = devId;
        pstModInfo->u8DevInputPortNum  = 1;
        pstModInfo->u8DevOutputPortNum = MI_ISP_MAX_PORT_NUM;
        pstModInfo->u16DevChnNum       = MI_ISP_MAX_CHN_NUM;
        pstModInfo->u8DevPassNum       = MI_ISP_ARRAY_SIZE(g_astAllPassInfo);
        pstModInfo->u8ThreadPriority   = pstDevDbgAttr->u32threadPriority;
        pstModInfo->u16CpuMaskAffinity = pstDevDbgAttr->u16CpuMaskAffinity;
        DBG_KMSG(1378, "dev:%u, ThreadPriority:%u, CpuMaskAffinity:%u\n", pstModInfo->u8DevId, pstModInfo->u8ThreadPriority,
                 pstModInfo->u16CpuMaskAffinity);
        pstModInfo->astModuleDevOps.onGetInterBindInputPortPassId  = MI_ISP_PASS_ModuleonGetInterBindInputPortPassId;
        pstModInfo->astModuleDevOps.onGetInterBindOutputPortPassId = MI_ISP_PASS_ModuleonGetInterBindOutputPortPassId;
        CamOsMemcpy(pstModInfo->astDevPassOps, g_astAllPassInfo, sizeof(g_astAllPassInfo));
        for (i = 0; i < MI_ISP_ARRAY_SIZE(g_astAllPassInfo); i++)
        {
            pstModInfo->astDevPassOps[i].force_accept_multi_inputtsk_count = 12;
            pstModInfo->astDevPassOps[i].u64PmTimeoutLatencyNS             = pstDevDbgAttr->u64PmTimeoutLatencyNS;
        }
        pstDevRes->hMiDev =
            g_mi_sys_internal_apis.mi_sys_RegisterDev(pstModInfo, pstDevRes, gp_stIspModDbgParams, MI_DEVICE_GetSelfDir_isp());
        if (pstDevRes->hMiDev == NULL)
        {
            DBG_ERR(1403, "Fail to register dev[%d].", devId);
            s32Ret = MI_ERR_ISP_NOTREADY;
            goto EXIT;
        }
        g_mi_sys_internal_apis.mi_sys_PmTryWake(pstDevRes->hMiDev, E_MI_ISP_PRE_PASSID);
        bAwake = TRUE;
        for (u32SubDevIndex = 0; u32SubDevIndex < u32SubDevNum; u32SubDevIndex++)
        {
            subDevID     = devId + u32SubDevIndex;
            pstSubDevRes = &g_stIspModRes.stDevRes[subDevID];
            if (MI_ISP_DRVCFG_Init(subDevID) != MI_SUCCESS)
            {
                DBG_ERR(1420, "Dev %d MI_ISP_DRVCFG_Init fail\n", subDevID);
                s32Ret = MI_ERR_ISP_NOTREADY;
                goto FAIL;
            }
            bInit = TRUE;
            if (MI_ISP_DRVCFG_RequestEnableIrq(subDevID, (CamOsIrqHandler)_MI_ISP_IMPL_Isr) != MI_SUCCESS)
            {
                DBG_ERR(1427, "Dev %d, request enableirq fail \n", subDevID);
                s32Ret = MI_ERR_ISP_NOTREADY;
                goto FAIL;
            }
            bIrq = TRUE;
            g_mi_sys_internal_apis.mi_sys_PmTrySleep(pstDevRes->hMiDev, E_MI_ISP_PRE_PASSID);
            bAwake = FALSE;
            CamOsConditionInit(&pstSubDevRes->stIspNoCmdqWaitDone);
            for (chnId = 0; chnId < MI_ISP_MAX_CHN_NUM; chnId++)
            {
                pstSubDevRes->pstIspChnnRwMutex[chnId] = CamOsMemAlloc(sizeof(CamOsRwsem_t));
                if (pstSubDevRes->pstIspChnnRwMutex[chnId] == NULL)
                {
                    DBG_ERR(1439, "dev %d chnid %d, Alloc fail\n", subDevID, chnId);
                    s32Ret = MI_ERR_ISP_NOMEM;
                    goto FAIL;
                }
                CamOsRwsemInit(pstSubDevRes->pstIspChnnRwMutex[chnId]);
            }
            pstSubDevRes->bCreate                   = TRUE;
            pstSubDevRes->devId                     = subDevID;
            pstSubDevRes->mainDevId                 = devId;
            pstDevRes->u32MultiDevNum               = u32SubDevNum;
            pstDevRes->au32SubDevId[u32SubDevIndex] = subDevID;
            DBG_KMSG(1460, "MultiDev 0x%x, subDevID %u, u32SubDevIndex %u, pstDevRes->au32SubDevId[i] %u\n", MultiDevId, subDevID,
                     u32SubDevIndex, pstDevRes->au32SubDevId[u32SubDevIndex]);
        }
        CamOsMemcpy(&pstDevRes->stIspDevAttr, pstDevAttr, sizeof(MI_ISP_DevAttr_t));
    }

    if (pstDevRes->u32CreateRefCnt == 0)
    {
        CamOsAtomicSet(&pstDevRes->stDevAtomRealtimeBind, 0);
        CamOsAtomicSet(&pstDevRes->stDevStartAtom, 0);
        for (i = 0; i < MI_ISP_ARRAY_SIZE(pstDevRes->stDevEnqAtom); i++)
        {
            CamOsAtomicSet(&pstDevRes->stDevEnqAtom[i], 0);
        }
    }
    pstDevRes->u32CreateRefCnt++;
    s32Ret = MI_SUCCESS;
    DBG_EXIT_OK(1480, "");
    goto EXIT;

FAIL:
    for (chnId = 0; chnId < MI_ISP_MAX_CHN_NUM; chnId++)
    {
        if (pstSubDevRes->pstIspChnnRwMutex[chnId])
        {
            CamOsRwsemDeinit(pstSubDevRes->pstIspChnnRwMutex[chnId]);
            CamOsMemRelease(pstSubDevRes->pstIspChnnRwMutex[chnId]);
            pstSubDevRes->pstIspChnnRwMutex[chnId] = NULL;
        }
    }
    if (bIrq)
    {
        if (!bAwake)
        {
            g_mi_sys_internal_apis.mi_sys_PmTryWake(pstDevRes->hMiDev, E_MI_ISP_PRE_PASSID);
            bAwake = TRUE;
        }
        CamOsConditionDeinit(&pstSubDevRes->stIspNoCmdqWaitDone);
        MI_ISP_DRVCFG_DisableFreeIrq(subDevID);
    }
    if (bAwake)
    {
        g_mi_sys_internal_apis.mi_sys_PmTrySleep(pstDevRes->hMiDev, E_MI_ISP_PRE_PASSID);
    }
    if (bInit)
    {
        MI_ISP_DRVCFG_DeInit(subDevID);
    }
    g_mi_sys_internal_apis.mi_sys_UnRegisterDev(pstDevRes->hMiDev);
    pstDevRes->hMiDev = NULL;

EXIT:
    CamOsMemRelease(pstModInfo);
    return s32Ret;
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
    MI_ISP_DEV                    u32MhalDevId     = 0;
    MI_U8                         u8SensorId       = 8;
    MI_ISP_IMPL_ModuleDbglAttr_t *pstModuleDbgAttr = NULL;
    MI_ISP_IMPL_DevRes_t *        pstDevRes        = NULL;
    MI_ISP_IMPL_ChnRes_t *        pstMainChnRes    = NULL;
    MI_S32                        s32Ret           = MI_SUCCESS;
    MI_SYS_FrameBufExtraConfig_t  stIspInputAlign;
    MI_U32                        u32SensorBindId = 0;
    MI_ISP_IMPL_DevRes_t *        pstSubDevRes    = NULL;
    MI_ISP_IMPL_ChnRes_t *        pstSubDevChnRes = NULL;
    MI_ISP_IMPL_SubChnRes_t *     pstSubChnRes    = NULL;
    MI_U32                        u32SubDevIndex  = 0;
    MI_U32                        u32PlaneIndex   = 0;
    MHalVpeIspChGroup_e           eIspChGroup     = E_ISP_GROUP_NONE;
    MI_U32                        u32InstanceNum  = 0;

    if (pstChAttr == NULL)
    {
        DBG_ERR(1730, "null pointer err\n");
        return MI_ERR_ISP_NULL_PTR;
    }
    DBG_ENTER(1732, "Dev%d, chn%d, sensorbindid %d, sync3a %d, ispinit version %d, size %d \n", devId, chnId, pstChAttr->u32SensorBindId,
              pstChAttr->u32Sync3AType, pstChAttr->stIspCustIqParam.stVersion.u32Revision, pstChAttr->stIspCustIqParam.stVersion.u32Size);
    s32Ret = MI_ISP_CHECK_ChnAttr(devId, chnId, pstChAttr);
    if (s32Ret != MI_SUCCESS)
    {
        if (s32Ret != MI_ERR_ISP_EXIST)
        {
            DBG_ERR(1740, "Dev %d, chn %d, check chnattr fail \n", devId, chnId);
            return MI_ERR_ISP_NOT_SUPPORT;
        }
        DBG_EXIT_OK(1747, "");
        return MI_SUCCESS;
    }

    pstDevRes        = &g_stIspModRes.stDevRes[devId];
    pstModuleDbgAttr = g_stIspModRes.pstModuleDbgAttr;
    s32Ret           = _MI_ISP_IMPL_AllocChannelMem(devId, chnId);
    if (s32Ret != MI_SUCCESS)
    {
        _MI_ISP_IMPL_FreeChannelMem(devId, chnId);
        return s32Ret;
    }
    pstMainChnRes = pstDevRes->pstChnRes[chnId];
    MI_ISP_IMPL_LockChn(pstMainChnRes);
    MI_ISP_TRANS_FindSnrFlagAndId(pstChAttr->u32SensorBindId, &u32SensorBindId, &pstMainChnRes->u32SnrFlag);
    MI_ISP_PASS_AllotPlaneIndex(pstDevRes, chnId, u32SensorBindId);
    CamOsPrintf("chn%d, sub channel num %d \n", chnId, pstMainChnRes->u32MultidevTotalPlanenum);
    if (pstMainChnRes->u32MultidevTotalPlanenum > 1)
    {
        if (_MI_ISP_IMPL_GetFreeGroupId(&eIspChGroup, 0) != MI_SUCCESS)
        {
            DBG_ERR(1775, "Dev%d chn%d, plane num %d, eIspChGroup %d, not enough use \n", devId, chnId, pstMainChnRes->u32MultidevTotalPlanenum,
                    eIspChGroup);
            s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
            goto EXIT;
        }
    }
    else if (pstChAttr->u32Sync3AType)
    {
        if (_MI_ISP_IMPL_GetFreeGroupId(&eIspChGroup, pstChAttr->u32Sync3AType) != MI_SUCCESS)
        {
            DBG_ERR(1786, "Dev%d chn%d, eIspChGroup %d, sync3aType %d not enough use \n", devId, chnId, eIspChGroup, pstChAttr->u32Sync3AType);
            s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
            goto EXIT;
        }
    }

    CamOsPrintf("isp chn%d, multi channel num %d \n", chnId, pstMainChnRes->u32TotalMultiChnNum);
    for (u32PlaneIndex = 0; u32PlaneIndex < pstMainChnRes->u32MultidevTotalPlanenum; u32PlaneIndex++)
    {
        MI_U32 u32MhalChnId = 0;

        pstSubDevRes                 = &g_stIspModRes.stDevRes[devId + u32SubDevIndex];
        pstSubDevChnRes              = pstSubDevRes->pstChnRes[chnId];
        pstSubDevChnRes->eIspChGroup = eIspChGroup;
        if (MI_ISP_PASS_GetSubChnResFromPlaneIndex(pstMainChnRes, u32PlaneIndex, &pstSubChnRes) != MI_SUCCESS)
        {
            DBG_ERR(1805, "dev %u, chn %u u32PlaneIndex %u,  FindSucChnResFromPlaneIndex failed\n", devId, chnId, u32PlaneIndex);
            s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
            goto EXIT;
        }
        u32MhalDevId = pstSubDevRes->devId;
        if (_MI_ISP_IMPL_SetSubChnSensorId(&u8SensorId, u32SensorBindId, &pstSubChnRes->eSensorBindId) != MI_SUCCESS)
        {
            DBG_ERR(1814, "Dev%d, Mainchn%d subchn %d, setSnrId Fail \n", devId, chnId, u32SubDevIndex);
            s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
            goto EXIT;
        }
        _MI_ISP_IMPL_GetMhalChnId(pstSubDevRes->devId, chnId, pstSubChnRes->eSensorBindId, &u32MhalChnId);
        if (MI_ISP_DRVCFG_CreateInstance(u32MhalDevId, u32MhalChnId, pstChAttr, pstSubDevChnRes, pstSubChnRes, pstMainChnRes->u32SnrFlag)
            != MI_SUCCESS)
        {
            DBG_ERR(1825, "Dev %d, chn %d u32SnrFlag %u, CreateMhalInstance fail \n", u32MhalDevId, u32MhalChnId, pstMainChnRes->u32SnrFlag);
            s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
            goto EXIT;
        }
        pstSubChnRes->u32PlaneIndex      = u32PlaneIndex;
        pstSubChnRes->u32PlaneIndexShift = u32PlaneIndex;
        u32InstanceNum++;
    }

    for (u32SubDevIndex = 0; u32SubDevIndex < MI_ISP_MAX_DEVICE_NUM; u32SubDevIndex++)
    {
        pstSubDevRes    = &g_stIspModRes.stDevRes[devId + u32SubDevIndex];
        pstSubDevChnRes = pstSubDevRes->pstChnRes[chnId];
        CamOsMemcpy(&pstSubDevChnRes->stIspChnAttr, pstChAttr, sizeof(MI_ISP_ChannelAttr_t));
        pstSubDevRes->u8CreateChnlNum++;
        pstSubDevChnRes->bCreate = TRUE;
        _MI_ISP_IMPL_SetChnInitParam(pstSubDevChnRes);
    }

    CamOsMemset(&stIspInputAlign, 0, sizeof(MI_SYS_FrameBufExtraConfig_t));
    MI_ISP_PLATFORM_GetStrideAlign(E_MI_SYS_PIXEL_FRAME_YUV422_UYVY, E_MI_SYS_COMPRESS_MODE_NONE, &stIspInputAlign.u16BufHAlignment);
    stIspInputAlign.u16BufVAlignment      = 2;
    stIspInputAlign.u16BufChromaAlignment = 1;
    stIspInputAlign.bClearPadding         = FALSE;
    g_mi_sys_internal_apis.mi_sys_SetInputPortBufExtConf(pstDevRes->hMiDev, chnId, E_MI_ISP_PRE_PASSID, 0, &stIspInputAlign);
    g_mi_sys_internal_apis.mi_sys_SetMaxEnqueueTasks(pstDevRes->hMiDev, E_MI_ISP_PRE_PASSID, chnId,
                                                     pstModuleDbgAttr->stDevDbgAttr[devId].au8ChnMaxEnqTasks[chnId]);
    DBG_EXIT_OK(1854, "");

EXIT:
    if (s32Ret != MI_SUCCESS)
    {
        for (u32PlaneIndex = 0; u32PlaneIndex < u32InstanceNum; u32PlaneIndex++)
        {
            MI_ISP_PASS_GetSubChnResFromPlaneIndex(pstMainChnRes, u32PlaneIndex, &pstSubChnRes);
            g_mi_sys_internal_apis.mi_sys_PmTryWake(pstDevRes->hMiDev, E_MI_ISP_PRE_PASSID);
            MI_ISP_DRVCFG_DestroyInstance(pstSubChnRes);
            g_mi_sys_internal_apis.mi_sys_PmTrySleep(pstDevRes->hMiDev, E_MI_ISP_PRE_PASSID);
            pstDevRes->stMhalIspChnRes[pstSubChnRes->u32MhalChnId].bUsed = FALSE;
        }
        if (eIspChGroup != E_ISP_GROUP_NONE)
        {
            _MI_ISP_IMPL_ReleaseGroupId(eIspChGroup, TRUE);
        }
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
    MI_ISP_IMPL_DevRes_t *   pstDevRes     = NULL;
    MI_ISP_IMPL_ChnRes_t *   pstMainChnRes = NULL;
    MI_ISP_IMPL_ChnRes_t *   pstChnRes     = NULL;
    MI_ISP_IMPL_SubChnRes_t *pstSubChnRes  = NULL;
    MI_ISP_PORT              portId        = 0;
    MI_U32                   u32PlaneIndex = 0;
    MI_S32                   s32Ret        = MI_SUCCESS;
    MI_SYS_ChnPort_t         stChnPort;

    DBG_ENTER(1880, "dev %d, chn %d destroy \n", devId, chnId);
    if (MI_ISP_CHECK_DevChnCreate(devId, chnId) != MI_SUCCESS)
    {
        DBG_ERR(1884, "Dev %d, chn %d, not create \n", devId, chnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    pstDevRes     = &g_stIspModRes.stDevRes[devId];
    pstMainChnRes = pstDevRes->pstChnRes[chnId];
    if (bForce == TRUE)
    {
        for (portId = 0; portId < MI_ISP_MAX_PORT_NUM; portId++)
        {
            if (pstMainChnRes->stOutPortRes[portId].bEnable == TRUE)
            {
                stChnPort.eModId    = E_MI_MODULE_ID_ISP;
                stChnPort.u32DevId  = devId;
                stChnPort.u32ChnId  = chnId;
                stChnPort.u32PortId = portId;
                g_mi_sys_internal_apis.mi_sys_UnBindChnPort(&stChnPort, NULL);
                MI_ISP_IMPL_DisableOutputPort(devId, chnId, portId);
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
        DBG_ERR(1918, "dev %d chnid %d bstart %d,Please Stop Channel First\n", devId, chnId, pstMainChnRes->bStart);
        s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
        goto EXIT;
    }
    if (MI_ISP_CHECK_AllOutputUnbind(pstMainChnRes) != MI_SUCCESS)
    {
        DBG_ERR(1925, "Dev %d, chn %d, not unbind output, please unbind output first \n", devId, chnId);
        s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
        goto EXIT;
    }
    for (u32PlaneIndex = 0; u32PlaneIndex < pstMainChnRes->u32MultidevTotalPlanenum; u32PlaneIndex++)
    {
        pstSubChnRes = NULL;
        MI_ISP_PASS_GetSubChnResFromPlaneIndex(pstMainChnRes, u32PlaneIndex, &pstSubChnRes);
        if (pstSubChnRes->stMhalIspInputCfg.eInput == E_MHAL_ISP_INPUT_MODE_REALTIME_CAM_MODE)
        {
            MI_ISP_DRVCFG_VifInputMaskRealtime(devId, TRUE);
        }
        g_mi_sys_internal_apis.mi_sys_PmTryWake(pstDevRes->hMiDev, E_MI_ISP_PRE_PASSID);
        MI_ISP_DRVCFG_DestroyInstance(pstSubChnRes);
        g_mi_sys_internal_apis.mi_sys_PmTrySleep(pstDevRes->hMiDev, E_MI_ISP_PRE_PASSID);
        pstDevRes->stMhalIspChnRes[pstSubChnRes->u32MhalChnId].bUsed = FALSE;
    }
    pstChnRes = pstDevRes->pstChnRes[chnId];
    if (pstChnRes->eIspChGroup != E_ISP_GROUP_NONE)
    {
        _MI_ISP_IMPL_ReleaseGroupId(pstMainChnRes->eIspChGroup, TRUE);
    }
    _MI_ISP_IMPL_FreeZoomTable(devId, pstChnRes);
    CamOsMemset(pstChnRes, 0, sizeof(MI_ISP_IMPL_ChnRes_t));
    CamOsMemRelease(pstChnRes);
    pstDevRes->pstChnRes[chnId] = NULL;
    pstDevRes->u8CreateChnlNum--;
    DBG_EXIT_OK(1984, "");

EXIT:
    CamOsRwsemUpWrite(pstDevRes->pstIspChnnRwMutex[chnId]);
    return s32Ret;
}

MI_S32 MI_ISP_IMPL_DeInit(void)
{
    MI_ISP_DEV               devId       = 0;
    MI_ISP_CHANNEL           chnId       = 0;
    MI_ISP_PORT              portId      = 0;
    MI_ISP_IMPL_ModuleRes_t *pstModuAttr = &g_stIspModRes;
    MI_ISP_IMPL_DevRes_t *   pstDevRes   = NULL;
    MI_ISP_IMPL_ChnRes_t *   pstChnRes   = NULL;

    DBG_ENTER(1239, "");
    if (pstModuAttr->u32InitCnt == 0)
    {
        DBG_ERR(1243, "already DeInit\n");
        return MI_SUCCESS;
    }
    pstModuAttr->u32InitCnt--;
    if (pstModuAttr->u32InitCnt)
    {
        DBG_WRN(1249, "have another bin connect not Deinit\n");
        return MI_SUCCESS;
    }

    for (devId = 0; devId < MI_ISP_MAX_DEVICE_NUM; devId++)
    {
        pstDevRes = &pstModuAttr->stDevRes[devId];
        for (chnId = 0; chnId < MI_ISP_MAX_CHN_NUM; chnId++)
        {
            pstChnRes = pstModuAttr->stDevRes[pstDevRes->devId].pstChnRes[chnId];
            if (pstChnRes && pstChnRes->bCreate == TRUE)
            {
                MI_SYS_ChnPort_t stInputChnPort;

                pstChnRes                = pstDevRes->pstChnRes[chnId];
                stInputChnPort.eModId    = E_MI_MODULE_ID_ISP;
                stInputChnPort.u32DevId  = devId;
                stInputChnPort.u32ChnId  = chnId;
                stInputChnPort.u32PortId = 0;
                g_mi_sys_internal_apis.mi_sys_UnBindChnPort(NULL, &stInputChnPort);
                for (portId = 0; portId < MI_ISP_MAX_PORT_NUM; portId++)
                {
                    MI_ISP_IMPL_PassOutputRes_t *pstOutputPortRes = NULL;

                    MI_ISP_PASS_GetPassOutPortRes(pstChnRes, portId, &pstOutputPortRes);
                    if (pstOutputPortRes->bEnable == TRUE)
                    {
                        MI_SYS_ChnPort_t stOutputChnPort;

                        stOutputChnPort.eModId    = E_MI_MODULE_ID_ISP;
                        stOutputChnPort.u32DevId  = devId;
                        stOutputChnPort.u32ChnId  = chnId;
                        stOutputChnPort.u32PortId = portId;
                        g_mi_sys_internal_apis.mi_sys_UnBindChnPort(&stOutputChnPort, NULL);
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
    CamOsThreadStop(pstModuAttr->hDumptaskThread);
    CamOsTsemDeinit(&pstModuAttr->stDumpTask_semlock);
    CamOsTsemDeinit(&pstModuAttr->stIqApiData_hash_semphore);
    MI_ISP_MODPARAM_ModuleDbgDeInit();
    CamOsMemset(pstModuAttr->bUseIspChCroup, 0, sizeof(MI_ISP_IMPL_ModuleRes_t) - sizeof(pstModuAttr->stDevRes));
    DBG_EXIT_OK(1312, "");
    return MI_SUCCESS;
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
    MI_ISP_IMPL_ChnRes_t *   pstChnRes     = NULL;
    MI_ISP_IMPL_SubChnRes_t *pstSubChnRes  = NULL;
    MI_U32                   u32PlaneIndex = 0;

    if (MI_ISP_CHECK_DevChnCreate(devId, chnId) != MI_SUCCESS)
    {
        DBG_ERR(2247, "Dev %d, chn %d, not create \n", devId, chnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    pstChnRes = g_stIspModRes.stDevRes[devId].pstChnRes[chnId];
    MI_ISP_IMPL_LockChn(pstChnRes);
    for (u32PlaneIndex = 0; u32PlaneIndex < pstChnRes->u32MultidevTotalPlanenum; u32PlaneIndex++)
    {
        MI_ISP_PASS_GetSubChnResFromPlaneIndex(pstChnRes, u32PlaneIndex, &pstSubChnRes);
        pstSubChnRes->stLdcAttr = stLdcParam;
        COMMON_ISP_InsideLdcConfig(devId, chnId, stLdcParam);
    }
    MI_ISP_IMPL_UnLockChn(pstChnRes);
    return MI_SUCCESS;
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
    DBG_ENTER(2791, "size %d, align size %d\n", u32Size, u32AlignSize);
    MI_ISP_IMPL_MiSysAlloc(0, (MS_U8 *)"IspApiDataBuf", u32AlignSize, &phyaddr);
    if (!phyaddr)
    {
        DBG_ERR(2796, "ALLOC fail, size %d \n", u32AlignSize);
        goto alloc_fail;
    }
    g_mi_sys_internal_apis.mi_sys_Mmap(phyaddr, u32AlignSize, &puser, FALSE);
    if (!puser)
    {
        DBG_ERR(2804, "map user fail \n");
        goto map_user_fail;
    }
    pkern = g_mi_sys_internal_apis.mi_sys_Vmap(phyaddr, u32AlignSize, FALSE);
    if (!pkern)
    {
        DBG_ERR(2813, "unvmap pkern fail \n");
        goto map_kern_fail;
    }
    if (!pHashEntry)
    {
        DBG_ERR(2823, "HASH entry is null \n");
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
        MI_BUG_ON(2842, pHashEntry2->user_ptr == puser);
    }
    CAM_OS_HASH_ADD(g_mi_isp_IqApiParam_buf_hash, &pHashEntry->hentry, (unsigned long)pHashEntry->user_ptr);
    *pUserVirAddr = puser;
    CamOsTsemUp(&g_stIspModRes.stIqApiData_hash_semphore);
    DBG_EXIT_OK(2850, "user addr %px \n", *pUserVirAddr);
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

    DBG_ENTER(2859, "user addr %px \n", pUserBuf);
    CamOsTsemDown(&g_stIspModRes.stIqApiData_hash_semphore);
    CAM_OS_HASH_FOR_EACH_POSSIBLE_SAFE(g_mi_isp_IqApiParam_buf_hash, pHashEntry, n, hentry, (unsigned long)pUserBuf)
    {
        if (pHashEntry->user_ptr == pUserBuf)
        {
            g_mi_sys_internal_apis.mi_sys_UnVmap(pHashEntry->kern_ptr);
            g_mi_sys_internal_apis.mi_sys_Munmap(pHashEntry->user_ptr, pHashEntry->u32size);
            MI_ISP_IMPL_MiSysFree(0, pHashEntry->phyaddr);
            pHashEntry->user_ptr = NULL;
            pHashEntry->kern_ptr = NULL;
            CAM_OS_HASH_DEL(&pHashEntry->hentry);
            CamOsMemRelease(pHashEntry);
            break;
        }
    }
    CamOsTsemUp(&g_stIspModRes.stIqApiData_hash_semphore);
    DBG_EXIT_OK(2881, "");
    return MI_SUCCESS;
}

MI_S32 MI_ISP_IMPL_FreeAllIQDataBuf(void)
{
    MI_ISP_IMPL_IqApiBuffHashEntry_t *pHashEntry = NULL;
    struct CamOsHListNode_t *         n          = NULL;
    MI_U32                            u32Bkt     = 0;

    CamOsTsemDown(&g_stIspModRes.stIqApiData_hash_semphore);
    for (u32Bkt = 0; u32Bkt < MI_ISP_ARRAY_SIZE(g_mi_isp_IqApiParam_buf_hash); u32Bkt++)
    {
        CAM_OS_HLIST_FOR_EACH_ENTRY_SAFE(pHashEntry, n, &g_mi_isp_IqApiParam_buf_hash[u32Bkt], hentry)
        {
            g_mi_sys_internal_apis.mi_sys_UnVmap(pHashEntry->kern_ptr);
            MI_ISP_IMPL_MiSysFree(0, pHashEntry->phyaddr);
            pHashEntry->user_ptr = NULL;
            pHashEntry->kern_ptr = NULL;
            CAM_OS_HASH_DEL(&pHashEntry->hentry);
            CamOsMemRelease(pHashEntry);
        }
    }
    CamOsTsemUp(&g_stIspModRes.stIqApiData_hash_semphore);
    DBG_EXIT_OK(2909, "");
    return MI_SUCCESS;
}

MI_S32 MI_ISP_IMPL_SetIQApiData(MI_ISP_IQApiHeader_t *pstIspDataHeader, void *pVirData)
{
    MI_S32                    s32Ret                = MI_SUCCESS;
    void *                    pIspDataKernelViraddr = NULL;
    MI_ISP_IMPL_DevRes_t *    pstDevRes             = NULL;
    MI_ISP_IMPL_DevDbgAttr_t *pstDevDbgAttr         = NULL;
    MI_ISP_IMPL_IqApiData_t * pstSetIqApiData       = NULL;
    MI_U32                    u32BufSize            = MI_ISP_IQ_API_DATA_SIZE;
    MI_ISP_IMPL_IqApiBuffHashEntry_t *pHashEntry    = NULL;

    if (pstIspDataHeader == NULL || pstIspDataHeader->u32DevId >= MI_ISP_MAX_DEVICE_NUM)
    {
        DBG_ERR(2980, "pstIspData null \n");
        return MI_ERR_ISP_EXIST;
    }
    pstDevRes     = &g_stIspModRes.stDevRes[pstIspDataHeader->u32DevId];
    pstDevDbgAttr = &g_stIspModRes.pstModuleDbgAttr->stDevDbgAttr[pstDevRes->devId];
    MI_ISP_DBG(pstDevDbgAttr->u32Dbglev, 0x1, 2928, "Set ispdata %px data viraddr %px, chn %d, len %d, ctrlid %d\n", pstIspDataHeader, pVirData,
               pstIspDataHeader->u32Channel, pstIspDataHeader->u32DataLen, pstIspDataHeader->u32CtrlID);
    if (pstIspDataHeader->u32DevId >= MI_ISP_MAX_DEVICE_NUM || pstIspDataHeader->u32Channel >= MI_ISP_MAX_MHAL_CHN_NUM)
    {
        DBG_ERR(2974, "pstIspData->stHeader.u32Channel %d, not valid (0~%d) \n", pstIspDataHeader->u32Channel, MI_ISP_MAX_CHN_NUM);
        return MI_ERR_ISP_EXIST;
    }
    pstSetIqApiData = &pstDevRes->stSetIqApiData[pstIspDataHeader->u32Channel];
    CamOsTsemDown(&pstSetIqApiData->stIspApiDataMutex);
    pHashEntry = _MI_ISP_IMPL_FindIqApiBuffHashEntry(pVirData);
    if (pHashEntry)
    {
        pIspDataKernelViraddr = pHashEntry->kern_ptr;
        u32BufSize            = pHashEntry->u32size;
    }
    if (pstIspDataHeader->u32DataLen > u32BufSize)
    {
        DBG_ERR(2957, "data len %u over buffer size %u \n", pstIspDataHeader->u32DataLen, u32BufSize);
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
                DBG_ERR(2946, "CamOsMemAlloc %d fail \n", MI_ISP_IQ_API_DATA_SIZE);
                CamOsTsemUp(&pstSetIqApiData->stIspApiDataMutex);
                return MI_ERR_ISP_NOMEM;
            }
        }
        s32Ret = CamOsCopyFromUpperLayer(pstSetIqApiData->pvirIQApiData, pVirData, pstIspDataHeader->u32DataLen);
        if (s32Ret)
        {
            DBG_ERR(2956, "CamOsCopyFromUpperLayer fail,%d\n", s32Ret);
            CamOsTsemUp(&pstSetIqApiData->stIspApiDataMutex);
            return MI_ERR_ISP_EXIST;
        }
        pIspDataKernelViraddr = pstSetIqApiData->pvirIQApiData;
    }
    s32Ret = COMMON_ISP_PROC_ApiSet(pstIspDataHeader->u32DevId, pstIspDataHeader->u32Channel, pstIspDataHeader->u32CtrlID,
                                    pstIspDataHeader->u32DataLen, pIspDataKernelViraddr);
    CamOsTsemUp(&pstSetIqApiData->stIspApiDataMutex);
    return s32Ret;
}

MI_S32 MI_ISP_IMPL_GetIQApiData(MI_ISP_IQApiHeader_t *pstIspDataHeader, void *pVirData)
{
    MI_S32                            s32Ret                = MI_SUCCESS;
    void *                            pIspDataKernelViraddr = NULL;
    MI_BOOL                           bUserMmaBuf           = TRUE;
    MI_ISP_IMPL_DevRes_t *            pstDevRes             = NULL;
    MI_ISP_IMPL_DevDbgAttr_t *        pstDevDbgAttr         = NULL;
    MI_ISP_IMPL_IqApiData_t *         pstGetIqApiData       = NULL;
    MI_ISP_IMPL_IqApiBuffHashEntry_t *pHashEntry            = NULL;
    MI_U32                            u32BufSize            = MI_ISP_IQ_API_DATA_SIZE;

    if (pstIspDataHeader == NULL || pstIspDataHeader->u32DevId >= MI_ISP_MAX_DEVICE_NUM)
    {
        DBG_ERR(3074, "pstIspData null \n");
        return MI_ERR_ISP_EXIST;
    }
    pstDevRes     = &g_stIspModRes.stDevRes[pstIspDataHeader->u32DevId];
    pstDevDbgAttr = &g_stIspModRes.pstModuleDbgAttr->stDevDbgAttr[pstDevRes->devId];
    MI_ISP_DBG(pstDevDbgAttr->u32Dbglev, 0x1, 3000, "Get ispdata %px data viraddr %px, chn %d, len %d, ctrlid %d\n", pstIspDataHeader, pVirData,
               pstIspDataHeader->u32Channel, pstIspDataHeader->u32DataLen, pstIspDataHeader->u32CtrlID);
    if (pstIspDataHeader->u32DevId >= MI_ISP_MAX_DEVICE_NUM || pstIspDataHeader->u32Channel >= MI_ISP_MAX_MHAL_CHN_NUM)
    {
        DBG_ERR(3068, "pstIspData->stHeader.u32Channel %d, not valid (0~%d) \n", pstIspDataHeader->u32Channel, MI_ISP_MAX_CHN_NUM);
        return MI_ERR_ISP_EXIST;
    }
    pstGetIqApiData = &pstDevRes->stGetIqApiData[pstIspDataHeader->u32Channel];
    CamOsTsemDown(&pstGetIqApiData->stIspApiDataMutex);
    pHashEntry = _MI_ISP_IMPL_FindIqApiBuffHashEntry(pVirData);
    if (pHashEntry)
    {
        pIspDataKernelViraddr = pHashEntry->kern_ptr;
        u32BufSize            = pHashEntry->u32size;
    }
    if (pstIspDataHeader->u32DataLen > u32BufSize)
    {
        DBG_ERR(3037, "data len %u over buffer size %u \n", pstIspDataHeader->u32DataLen, u32BufSize);
        CamOsTsemUp(&pstGetIqApiData->stIspApiDataMutex);
        return MI_ERR_ISP_ILLEGAL_PARAM;
    }
    if (!pIspDataKernelViraddr)
    {
        bUserMmaBuf = FALSE;
        if (!pstGetIqApiData->pvirIQApiData)
        {
            pstGetIqApiData->pvirIQApiData = CamOsMemAlloc(MI_ISP_IQ_API_DATA_SIZE);
            if (!pstGetIqApiData->pvirIQApiData)
            {
                DBG_ERR(3018, "CamOsMemAlloc %d fail \n", MI_ISP_IQ_API_DATA_SIZE);
                CamOsTsemUp(&pstGetIqApiData->stIspApiDataMutex);
                return MI_ERR_ISP_NOMEM;
            }
        }
        s32Ret = CamOsCopyFromUpperLayer(pstGetIqApiData->pvirIQApiData, pVirData, pstIspDataHeader->u32DataLen);
        if (s32Ret)
        {
            DBG_ERR(3036, "CamOsCopyFromUpperLayer fail,%d\n", s32Ret);
            CamOsTsemUp(&pstGetIqApiData->stIspApiDataMutex);
            return MI_ERR_ISP_EXIST;
        }
        pIspDataKernelViraddr = pstGetIqApiData->pvirIQApiData;
    }
    s32Ret = COMMON_ISP_PROC_ApiGet(pstIspDataHeader->u32DevId, pstIspDataHeader->u32Channel, pstIspDataHeader->u32CtrlID,
                                    pstIspDataHeader->u32DataLen, pIspDataKernelViraddr);
    if (bUserMmaBuf)
    {
        g_mi_sys_internal_apis.mi_sys_VFlushInvCache(pIspDataKernelViraddr, u32BufSize);
    }
    if (pstGetIqApiData->pvirIQApiData == pIspDataKernelViraddr)
    {
        if (CamOsCopyToUpperLayer(pVirData, pIspDataKernelViraddr, pstIspDataHeader->u32DataLen))
        {
            DBG_ERR(3060, "CamOsCopyToUpperLayer fail, len %u \n", pstIspDataHeader->u32DataLen);
            s32Ret = MI_ERR_ISP_EXIST;
        }
    }
    CamOsTsemUp(&pstGetIqApiData->stIspApiDataMutex);
    return s32Ret;
}

MI_S32 MI_ISP_IMPL_CallBackTaskRegister(MI_ISP_DEV devId, MI_ISP_IMPL_InternalCallBackParam_t *pstCallBackParam)
{
    MI_S32                               s32Ret               = MI_SUCCESS;
    MI_ISP_IMPL_InternalCallBackParam_t *pstCallBackListNode  = NULL;
    MI_ISP_IMPL_CallBackList_t *         pstCallBackList      = NULL;

    if (pstCallBackParam == NULL)
    {
        DBG_ERR(3088, "null pointer err\n");
        return MI_ERR_ISP_NULL_PTR;
    }
    if (devId >= MI_ISP_MAX_DEVICE_NUM)
    {
        DBG_ERR(3091, "devId %d, no SUPPORT \n", devId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    DBG_ENTER(3097, "CallbackMode %d, IsrType %d, CallbackFunc %px, Data %lld \n", pstCallBackParam->stCallBackParam.eCallBackMode,
              pstCallBackParam->stCallBackParam.eIrqType, pstCallBackParam->stCallBackParam.pfnCallBackFunc,
              pstCallBackParam->stCallBackParam.u64Data);
    pstCallBackListNode = CamOsMemAlloc(sizeof(MI_ISP_IMPL_InternalCallBackParam_t));
    if (pstCallBackListNode == NULL)
    {
        DBG_ERR(3105, "Dev %d pCallBackListNode malloc fail ", devId);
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
                DBG_ERR(3126, "isrtype %d no support \n", pstCallBackListNode->stCallBackParam.eIrqType);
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
        DBG_ERR(3148, "CallBackmode %d no support \n", pstCallBackListNode->stCallBackParam.eCallBackMode);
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
        DBG_ERR(3168, "null pointer err\n");
        return MI_ERR_ISP_NULL_PTR;
    }
    if (devId >= MI_ISP_MAX_DEVICE_NUM)
    {
        DBG_ERR(3171, "devId %d, no SUPPORT \n", devId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    DBG_ENTER(3177, "CallbackMode %d, IsrType %d, CallbackFunc %px, Data %lld \n", pCallBackParam->stCallBackParam.eCallBackMode,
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
                DBG_ERR(3195, "isrtype %d no support \n", pCallBackParam->stCallBackParam.eIrqType);
                return MI_ERR_ISP_ILLEGAL_PARAM;
        }
    }
    else
    {
        DBG_ERR(3202, "CallBackmode %d no support \n", pCallBackParam->stCallBackParam.eCallBackMode);
        return MI_ERR_ISP_ILLEGAL_PARAM;
    }
    if (pstCallBackList->stCBListHead.pNext == NULL || pstCallBackList->stCBListHead.pPrev == NULL)
    {
        DBG_ERR(3209, "dev %d, not register isr cannot unregister \n", devId);
        return MI_ERR_ISP_ILLEGAL_PARAM;
    }
    if (!CAM_OS_LIST_EMPTY(&pstCallBackList->stCBListHead))
    {
        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstPos, pstPosN, &pstCallBackList->stCBListHead, stCallBackList)
        {
            if (pstPos)
            {
                DBG_ENTER(3223, "List CallBack func %px, Set func %px \n", pstPos->stCallBackParam.pfnCallBackFunc,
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
    MI_S32                    s32Ret         = MI_SUCCESS;
    MI_U32                    u32BuffSize    = MI_ISP_ALIGN_UP(u32EntryNum * sizeof(MI_ISP_ZoomEntry_t), 64);
    MI_U32                    i              = 0;
    MI_ISP_IMPL_DevRes_t *    pstDevRes      = NULL;
    MI_ISP_IMPL_ChnRes_t *    pstChnRes      = NULL;
    MI_ISP_IMPL_ZoomInfo_t *  pstChnZoomInfo = NULL;
    MI_ISP_IMPL_DevDbgAttr_t *pstDevDbgAttr  = NULL;

    DBG_ENTER(3297, "Dev%d chn %d, zoomtable pointer %px, EntryNum %d \n", devId, chnId, pVirTableAddr, u32EntryNum);
    if (pVirTableAddr == NULL)
    {
        DBG_ERR(3299, "null pointer err\n");
        return MI_ERR_ISP_NULL_PTR;
    }
    if (u32EntryNum > (U32_MAX - 63) / sizeof(MI_ISP_ZoomEntry_t))
    {
        DBG_ERR(3300, "zoom entry num %u over limit\n", u32EntryNum);
        return MI_ERR_ISP_ILLEGAL_PARAM;
    }
    if (MI_ISP_CHECK_DevChnCreate(devId, chnId) != MI_SUCCESS)
    {
        DBG_ERR(3302, "Dev %d, chn %d, not create \n", devId, chnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    pstDevRes      = &g_stIspModRes.stDevRes[devId];
    pstChnRes      = pstDevRes->pstChnRes[chnId];
    pstChnZoomInfo = &pstChnRes->stZoomInfo;
    pstDevDbgAttr  = &g_stIspModRes.pstModuleDbgAttr->stDevDbgAttr[pstDevRes->devId];
    MI_ISP_IMPL_LockChn(pstChnRes);
    if (pstChnZoomInfo->eZoomStatus != E_MI_ISP_ZOOM_STATUS_INVALID && pstChnZoomInfo->eZoomStatus != E_MI_ISP_ZOOM_STATUS_STOP)
    {
        s32Ret = MI_ERR_ISP_NOT_SUPPORT;
        DBG_ERR(3316, "zoom table is running, can't change, need use MI_ISP_StopPortZoom stop \n");
        goto EXIT;
    }
    _MI_ISP_IMPL_FreeZoomTable(devId, pstChnRes);
    MI_ISP_IMPL_MiSysAlloc(devId, (MS_U8 *)"ISPZoomTable", u32BuffSize, &pstChnZoomInfo->phyZoomTableAddr);
    if (!pstChnZoomInfo->phyZoomTableAddr)
    {
        s32Ret = MI_ERR_ISP_NOT_SUPPORT;
        DBG_ERR(3326, "alloc zoom table buffer fail size %d \n", u32BuffSize);
        goto EXIT;
    }
    pstChnZoomInfo->pVirZoomTable = MI_ISP_IMPL_MiSysMap(pstChnZoomInfo->phyZoomTableAddr, u32BuffSize, FALSE);
    if (!pstChnZoomInfo->pVirZoomTable)
    {
        s32Ret = MI_ERR_ISP_NOT_SUPPORT;
        DBG_ERR(3335, "Map zoom table buffer fail size %d phyaddr %llx \n", u32BuffSize, pstChnZoomInfo->phyZoomTableAddr);
        MI_ISP_IMPL_MiSysFree(devId, pstChnZoomInfo->phyZoomTableAddr);
        pstChnZoomInfo->phyZoomTableAddr = 0;
        goto EXIT;
    }
    s32Ret = CamOsCopyFromUpperLayer(pstChnZoomInfo->pVirZoomTable, pVirTableAddr, u32EntryNum * sizeof(MI_ISP_ZoomEntry_t));
    if (s32Ret)
    {
        DBG_ERR(3347, "copy from user Fail ret %d\n", s32Ret);
        s32Ret = MI_ERR_ISP_NOT_SUPPORT;
        _MI_ISP_IMPL_FreeZoomTable(devId, pstChnRes);
        goto EXIT;
    }
    g_mi_sys_internal_apis.mi_sys_VFlushInvCache(pstChnZoomInfo->pVirZoomTable, u32BuffSize);
    pstChnZoomInfo->u32EntryNum     = u32EntryNum;
    pstChnZoomInfo->u32CurZoomIndex = 0;
    MI_ISP_DBG(pstDevDbgAttr->u32Dbglev, 0x40, 3359, "u32ZoomGroupNum %d \n", u32EntryNum);
    for (i = 0; i < pstChnZoomInfo->u32EntryNum; i++)
    {
        MI_ISP_DBG(pstDevDbgAttr->u32Dbglev, 0x40, 3362, "index %d, crop(%d, %d, %d, %d), snrid %d \n", i,
                   pstChnZoomInfo->pVirZoomTable[i].stCropWin.u16X, pstChnZoomInfo->pVirZoomTable[i].stCropWin.u16Y,
                   pstChnZoomInfo->pVirZoomTable[i].stCropWin.u16Width, pstChnZoomInfo->pVirZoomTable[i].stCropWin.u16Height,
                   pstChnZoomInfo->pVirZoomTable[i].u8ZoomSensorId);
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

    if (pstZoomAttr == NULL)
    {
        DBG_ERR(3383, "null pointer err\n");
        return MI_ERR_ISP_NULL_PTR;
    }
    DBG_ENTER(3380, "DevId%d chn %d fromindex %d, toindex %d, curindex %d \n", devId, chnId, pstZoomAttr->u32FromEntryIndex,
              pstZoomAttr->u32ToEntryIndex, pstZoomAttr->u32CurEntryIndex);
    if (MI_ISP_CHECK_DevChnCreate(devId, chnId) != MI_SUCCESS)
    {
        DBG_ERR(3386, "Dev %d, chn %d, not create \n", devId, chnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    pstChnRes      = g_stIspModRes.stDevRes[devId].pstChnRes[chnId];
    pstChnZoomInfo = &pstChnRes->stZoomInfo;
    MI_ISP_IMPL_LockChn(pstChnRes);
    if (pstChnZoomInfo->eZoomStatus != E_MI_ISP_ZOOM_STATUS_INVALID && pstChnZoomInfo->eZoomStatus != E_MI_ISP_ZOOM_STATUS_STOP)
    {
        s32Ret = MI_ERR_ISP_NOT_SUPPORT;
        DBG_ERR(3398, "zoom table is running, can't restart, need use MI_ISP_StopPortZoom stop \n");
        goto EXIT;
    }
    if (pstZoomAttr->u32FromEntryIndex >= pstChnZoomInfo->u32EntryNum || pstZoomAttr->u32ToEntryIndex >= pstChnZoomInfo->u32EntryNum)
    {
        s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
        DBG_ERR(3406, "zoom FromIndex %d ToIndex %d >= max %d \n", pstZoomAttr->u32FromEntryIndex, pstZoomAttr->u32ToEntryIndex,
                pstChnZoomInfo->u32EntryNum);
        goto EXIT;
    }
    CamOsMemcpy(&pstChnZoomInfo->stZoomAttr, pstZoomAttr, sizeof(MI_ISP_ZoomAttr_t));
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
    MI_S32                s32Ret    = MI_SUCCESS;
    MI_ISP_IMPL_ChnRes_t *pstChnRes = NULL;

    DBG_ENTER(3433, "DevId%d chn %d \n", devId, chnId);
    if (MI_ISP_CHECK_DevChnCreate(devId, chnId) != MI_SUCCESS)
    {
        DBG_ERR(3437, "Dev %d, chn %d, not create \n", devId, chnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    pstChnRes = g_stIspModRes.stDevRes[devId].pstChnRes[chnId];
    MI_ISP_IMPL_LockChn(pstChnRes);
    if (pstChnRes->stZoomInfo.eZoomStatus != E_MI_ISP_ZOOM_STATUS_START)
    {
        s32Ret = MI_ERR_ISP_NOT_SUPPORT;
        DBG_ERR(3448, "zoom table not start \n");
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

    DBG_ENTER(3466, "chn %d, port %d \n", devId, chnId);
    if (pstZoomAttr == NULL)
    {
        DBG_ERR(3468, "null pointer err\n");
        return MI_ERR_ISP_NULL_PTR;
    }
    if (MI_ISP_CHECK_DevChnCreate(devId, chnId) != MI_SUCCESS)
    {
        DBG_ERR(3471, "Dev %d, chn %d, not create \n", devId, chnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    pstChnRes = g_stIspModRes.stDevRes[devId].pstChnRes[chnId];
    MI_ISP_IMPL_LockChn(pstChnRes);
    CamOsMemcpy(pstZoomAttr, &pstChnRes->stZoomInfo.stZoomAttr, sizeof(MI_ISP_ZoomAttr_t));
    pstZoomAttr->u32CurEntryIndex = pstChnRes->stZoomInfo.u32CurZoomIndex;
    MI_ISP_IMPL_UnLockChn(pstChnRes);
    DBG_EXIT_OK(3485, "cur from to index(%d,%d,%d)\n", pstZoomAttr->u32CurEntryIndex, pstZoomAttr->u32FromEntryIndex,
                pstZoomAttr->u32ToEntryIndex);
    return MI_SUCCESS;
}

MI_S32 MI_ISP_IMPL_GetAllMhalChnId(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_U32 *pu32MhalChnNum, MI_U32 *pau32MhalChnId)
{
    MI_ISP_IMPL_DevRes_t *pstMainDevRes = NULL;
    MI_S32                s32Ret        = MI_SUCCESS;
    MI_U32                u32SubChnNum = 0, u32MhalChnId = 0, u32MaxSubChnNum = 0;

    if (pu32MhalChnNum == NULL)
    {
        DBG_ERR(3873, "null pointer err\n");
        return MI_ERR_ISP_NULL_PTR;
    }

    if (pau32MhalChnId == NULL)
    {
        DBG_ERR(3874, "null pointer err\n");
        return MI_ERR_ISP_NULL_PTR;
    }

    DBG_ENTER(3876, "Dev%u, ChnId %u\n", devId, chnId);

    if (devId >= MI_ISP_MAX_DEVICE_NUM || g_stIspModRes.stDevRes[devId].bCreate != TRUE)
    {
        DBG_ERR(3880, "Dev %d, check fail \n", devId);
        return MI_ERR_ISP_EXIST;
    }

    pstMainDevRes = &g_stIspModRes.stDevRes[devId];
    if (chnId >= MI_ISP_MAX_CHN_NUM || pstMainDevRes->pstChnRes[chnId] == NULL || pstMainDevRes->pstChnRes[chnId]->bCreate != TRUE)
    {
        DBG_ERR(3887, "Dev %u, ChnId %u, check fail \n", devId, chnId);
        return MI_ERR_ISP_EXIST;
    }

    u32MaxSubChnNum = *pu32MhalChnNum;
    for (u32MhalChnId = 0; u32MhalChnId < MI_ISP_MAX_MHAL_CHN_NUM; u32MhalChnId++)
    {
        if (pstMainDevRes->stMhalIspChnRes[u32MhalChnId].bUsed == TRUE && pstMainDevRes->stMhalIspChnRes[u32MhalChnId].MainChnId == chnId)
        {
            if (u32SubChnNum >= u32MaxSubChnNum)
            {
                DBG_ERR(3907, "Dev%u, ChnId %u, sub chn num larger than max %d\n", devId, chnId, u32MaxSubChnNum);
                return MI_ERR_ISP_ILLEGAL_PARAM;
            }
            pau32MhalChnId[u32SubChnNum] = u32MhalChnId;
            u32SubChnNum++;
        }
    }

    *pu32MhalChnNum = u32SubChnNum;
    DBG_EXIT_OK(3916, "u32SubChnNum %u\n", u32SubChnNum);

    return s32Ret;
}

MI_S32 MI_ISP_IMPL_InitCus3a(MI_ISP_DEV devId)
{
    return MI_SUCCESS;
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

