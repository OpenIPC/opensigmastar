#include <linux/kernel.h>
#include <linux/string.h>
#include "cam_fs_wrapper.h"
#include "cam_os_wrapper.h"
#include "drv_miu.h"
#include "hal_debug.h"
#include "mi_common_datatype.h"
#include "mi_common_internal.h"
#include "mi_debug.h"
#include "mi_debug_sys.h"
#include "mi_debug_util.h"
#include "mi_sys_buf_mgr.h"
#include "mi_sys_chunk.h"
#include "mi_sys_cmdq.h"
#include "mi_sys_common_param.h"
#include "mi_sys_datatype.h"
#include "mi_sys_frc.h"
#include "mi_sys_impl.h"
#include "mi_sys_inferGraph.h"
#include "mi_sys_internal.h"
#include "mi_sys_internal_rel.h"
#include "mi_sys_mma_heap.h"
#include "mi_sys_proc.h"
#include "ms_msys.h"

#define SYS_DEBUG_NAME_LEN       32
#define SYS_DEBUG_MIU_BIST_MB    512
#define SYS_DEBUG_IRQ_OFF_US_MAX 1000000
#define SYS_DEBUG_OPS_DELAY_MS   10000
#define SYS_DEBUG_PORT_ARGS      5
#define SYS_DEBUG_DELAY_OFF      U16_MAX
#define SYS_DEBUG_MOD_NAME_LEN   20
#define SYS_DEBUG_MMU_LOG_ENABLE 0x1
#define SYS_DEBUG_MMU_LOG_FREE   0x2
#define SYS_DEBUG_MMU_LOG_ALLOC  0x4

typedef struct
{
    MI_DEBUG_MoniterCbFunc_t pCb;
    void *pData;
    MI_U32 u32Msec;
    MI_U32 u32Tick;
    struct CamOsListHead_t stNode;
} MI_DEBUG_MoniterCbNode_t;

typedef struct
{
    CamOsThread stThread;
    struct CamOsListHead_t stHead;
    CamOsAtomic_t bWakeUp;
    CamOsMutex_t stStateLock;
    CamOsMutex_t stLock;
    CamOsCondition_t stCond;
    void *pHwTimerHandle;
} MI_DEBUG_MoniterCbList_t;

MI_SYS_FRC_Debug_t g_stDebugFrc;

static MI_DEBUG_MoniterCbList_t *g_pstMoniterCbList;

static MI_PHY g_phyMiuBistAddr;

static MI_U32 g_u32MiuBistSize;

static MI_U32 g_u32AllocBufCnt;

static inline MI_SYS_IMPL_ModDev_t *_MI_SYS_DEBUG_NodeToModDev(struct CamOsListHead_t *pstNode)
{
    return CAM_OS_CONTAINER_OF(pstNode, MI_SYS_IMPL_ModDev_t, stListModDev);
}

static MI_SYS_IMPL_ModDev_t *_MI_SYS_DEBUG_GetModDev(MI_ModuleId_e eModId, MI_U32 u32DevId)
{
    MI_SYS_IMPL_ModDev_t *pstFound = NULL;
    MI_SYS_IMPL_ModDev_t *pstModDev;
    struct CamOsListHead_t *pstNode;

    CamOsRwsemDownRead(&g_pstSysModRefDbgParam->pstMiSysGlobalDevListRwSemlock);
    CAM_OS_LIST_FOR_EACH(pstNode, &g_pstSysModRefDbgParam->stMiSysGlobalDevList)
    {
        pstModDev = _MI_SYS_DEBUG_NodeToModDev(pstNode);
        MI_BUG_ON(199, pstModDev->u32MagicNumber != MI_DEBUG_MODDEV_MAGIC);
        if (pstModDev->eModuleId == eModId && pstModDev->u8DevId == u32DevId)
        {
            pstFound = pstModDev;
            break;
        }
    }
    CamOsRwsemUpRead(&g_pstSysModRefDbgParam->pstMiSysGlobalDevListRwSemlock);
    return pstFound;
}

static MI_SYS_IMPL_ModDev_t *_MI_SYS_DEBUG_ArgModDev(mi_sys_DebugHandle_t handle, MI_U8 **argv)
{
    static const MI_U32 au32Max[] = {E_MI_MODULE_ID_MAX - 1, U8_MAX};
    MI_SYS_IMPL_ModDev_t *pstModDev;
    MI_U32 au32Val[ARRAY_SIZE(au32Max)];

    pstModDev = MI_DEBUG_ParseNums(argv, ARRAY_SIZE(au32Max), au32Max, au32Val) ? _MI_SYS_DEBUG_GetModDev(au32Val[0], au32Val[1]) : NULL;
    if (!pstModDev)
    {
        handle.OnPrintOut(handle, "there is no module [%s] device [%s]\n", argv[0], argv[1]);
    }
    return pstModDev;
}

static MI_SYS_IMPL_DevPass_t *_MI_SYS_DEBUG_ArgDevPass(mi_sys_DebugHandle_t handle, MI_SYS_IMPL_ModDev_t *pstModDev, MI_U8 *pu8Pass)
{
    MI_U32 u32Pass;

    if (pstModDev && MI_DEBUG_ParseNum((char *)pu8Pass, U8_MAX, &u32Pass) && u32Pass < pstModDev->u8DevPassNum)
    {
        return &pstModDev->pstDevPasses[u32Pass];
    }
    handle.OnPrintOut(handle, "there is no pass [%s]\n", pu8Pass);
    return NULL;
}

static MI_SYS_IMPL_ChnPass_t *_MI_SYS_DEBUG_ArgChnPass(mi_sys_DebugHandle_t handle, MI_SYS_IMPL_ModDev_t *pstModDev, MI_U8 *pu8Chn, MI_U8 *pu8Pass)
{
    MI_U32 u32Chn;
    MI_U32 u32Pass;

    if (pstModDev && MI_DEBUG_ParseNum((char *)pu8Chn, U16_MAX, &u32Chn) && MI_DEBUG_ParseNum((char *)pu8Pass, U8_MAX, &u32Pass)
        && u32Chn < pstModDev->u16DevChnNum && u32Pass < pstModDev->u8DevPassNum)
    {
        return &pstModDev->astDevChn[u32Chn].pastChnPass[u32Pass];
    }
    handle.OnPrintOut(handle, "there is no channel [%s] pass [%s]\n", pu8Chn, pu8Pass);
    return NULL;
}

static MI_BOOL _MI_SYS_DEBUG_ArgPort(mi_sys_DebugHandle_t handle, MI_U8 *pu8Port, MI_U32 u32PortNum, MI_U32 *pu32Port)
{
    if (MI_DEBUG_ParseNum((char *)pu8Port, U8_MAX, pu32Port) && *pu32Port < u32PortNum)
    {
        return TRUE;
    }
    handle.OnPrintOut(handle, "there is no port [%s]\n", pu8Port);
    return FALSE;
}

static MI_SYS_IMPL_InputPort_t *_MI_SYS_DEBUG_ArgInputPort(mi_sys_DebugHandle_t handle, MI_U8 **argv)
{
    MI_SYS_IMPL_ChnPass_t *pstChnPass = _MI_SYS_DEBUG_ArgChnPass(handle, _MI_SYS_DEBUG_ArgModDev(handle, argv), argv[2], argv[3]);
    MI_U32 u32Port;

    if (!pstChnPass || !_MI_SYS_DEBUG_ArgPort(handle, argv[4], pstChnPass->u8InputPortNum, &u32Port))
    {
        return NULL;
    }
    return &pstChnPass->pstInputPorts[u32Port];
}

static MI_SYS_IMPL_OutputPort_t *_MI_SYS_DEBUG_ArgOutputPort(mi_sys_DebugHandle_t handle, MI_U8 **argv)
{
    MI_SYS_IMPL_ChnPass_t *pstChnPass = _MI_SYS_DEBUG_ArgChnPass(handle, _MI_SYS_DEBUG_ArgModDev(handle, argv), argv[2], argv[3]);
    MI_U32 u32Port;

    if (!pstChnPass || !_MI_SYS_DEBUG_ArgPort(handle, argv[4], pstChnPass->u8OutputPortNum, &u32Port))
    {
        return NULL;
    }
    return &pstChnPass->pstOutputPorts[u32Port];
}

static MI_BOOL _MI_SYS_DEBUG_ArgSize(mi_sys_DebugHandle_t handle, MI_U8 *pu8Arg, MI_U32 *pu32Size)
{
    char szNum[16];
    MI_U32 u32Len = CamOsSnprintf(szNum, sizeof(szNum), "%s", pu8Arg);
    MI_U32 u32Shift = 0;

    if (u32Len > 1 && u32Len < sizeof(szNum))
    {
        switch (szNum[u32Len - 1])
        {
            case 'k':
            case 'K':
                u32Shift = 10;
                break;
            case 'm':
            case 'M':
                u32Shift = 20;
                break;
            default:
                break;
        }
        szNum[u32Len - (u32Shift ? 1 : 0)] = '\0';
    }
    if (u32Len >= sizeof(szNum) || !MI_DEBUG_ParseNum(szNum, S32_MAX >> u32Shift, pu32Size) || !*pu32Size)
    {
        handle.OnPrintOut(handle, "[%s] is not a size\n", pu8Arg);
        return FALSE;
    }
    *pu32Size <<= u32Shift;
    return TRUE;
}

static MI_BOOL _MI_SYS_DEBUG_ArgName(mi_sys_DebugHandle_t handle, MI_U8 *pu8Arg, MI_U8 *pu8Name)
{
    if (CamOsSnprintf((char *)pu8Name, SYS_DEBUG_NAME_LEN, "%s", pu8Arg) < SYS_DEBUG_NAME_LEN)
    {
        return TRUE;
    }
    handle.OnPrintOut(handle, "a name has up to %d characters\n", SYS_DEBUG_NAME_LEN - 1);
    return FALSE;
}

static MI_S32 _MI_SYS_Cmd_SetBufAlign(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    static const MI_U32 au32Max[] = {1, U16_MAX, U16_MAX};
    MI_SYS_FrameBufExtraConfig_t *pstBufExtra;
    MI_SYS_IMPL_OutputPort_t *pstOutput;
    MI_SYS_IMPL_InputPort_t *pstInput;
    MI_U32 au32Val[ARRAY_SIZE(au32Max)];

    if (!MI_DEBUG_ParseNums(&argv[1 + SYS_DEBUG_PORT_ARGS], ARRAY_SIZE(au32Max), au32Max, au32Val))
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    if (au32Val[0])
    {
        pstInput    = _MI_SYS_DEBUG_ArgInputPort(handle, &argv[1]);
        pstBufExtra = pstInput ? &pstInput->stInputBufExtraConf : NULL;
    }
    else
    {
        pstOutput   = _MI_SYS_DEBUG_ArgOutputPort(handle, &argv[1]);
        pstBufExtra = pstOutput ? &pstOutput->stOutputBufExtraRequirements : NULL;
    }
    if (!pstBufExtra)
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    pstBufExtra->u16BufHAlignment = au32Val[1];
    pstBufExtra->u16BufVAlignment = au32Val[2];
    handle.OnPrintOut(handle, "Success! BufExtraCfg:\n [BufHalignment = %d, BufValignment = %d]\n", au32Val[1], au32Val[2]);
    return MI_SUCCESS;
}

static MI_S32 _MI_SYS_DEBUG_SwitchDebugFrc(mi_sys_DebugHandle_t handle, MI_U8 argc, MI_U8 **argv)
{
    static const MI_U32 au32Max[] = {E_MI_MODULE_ID_MAX - 1, U8_MAX, U16_MAX, U8_MAX, U8_MAX};
    MI_SYS_FRC_Debug_t stFrc      = {.u32BufType = U32_MAX, .bEnableDebugFRC = TRUE};
    MI_U32 au32Val[ARRAY_SIZE(au32Max)];

    if (!strcmp((char *)argv[1], "off"))
    {
        g_stDebugFrc.bEnableDebugFRC = FALSE;
        handle.OnPrintOut(handle, "Switch disbable debug FRC\n");
        return MI_SUCCESS;
    }
    if (strcmp((char *)argv[1], "on") || argc < 7 || !MI_DEBUG_ParseNums(&argv[2], ARRAY_SIZE(au32Max), au32Max, au32Val))
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    if (argc > 7)
    {
        stFrc.u32BufType = !strcmp((char *)argv[7], "in") ? 0 : !strcmp((char *)argv[7], "out") ? 1 : U32_MAX;
    }
    stFrc.eModId   = au32Val[0];
    stFrc.u8DevId  = au32Val[1];
    stFrc.u16ChnId = au32Val[2];
    stFrc.u8PassId = au32Val[3];
    stFrc.u8PortId = au32Val[4];
    g_stDebugFrc   = stFrc;
    handle.OnPrintOut(handle, "Switch enable debug FRC, Modid:%d, Dev:%d, Chn:%d, Pass:%d, Port:%d, BufType:%d\n", stFrc.eModId,
                      stFrc.u8DevId, stFrc.u16ChnId, stFrc.u8PassId, stFrc.u8PortId, stFrc.u32BufType);
    return MI_SUCCESS;
}

static MI_S32 _MI_SYS_DEBUG_SwitchInputPortFrc(mi_sys_DebugHandle_t handle, MI_U8 argc, MI_U8 **argv, MI_BOOL bDisable)
{
    MI_SYS_IMPL_InputPort_t *pstInputPort = argc == 2 + SYS_DEBUG_PORT_ARGS ? _MI_SYS_DEBUG_ArgInputPort(handle, &argv[2]) : NULL;

    if (!pstInputPort)
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    pstInputPort->bDisableFrc = bDisable;
    handle.OnPrintOut(handle, "%s inputPort Src FRC, Modid:%s, Dev:%s, Chn:%s, Port:%s\n", bDisable ? "disable" : "enable", argv[2], argv[3],
                      argv[4], argv[6]);
    return MI_SUCCESS;
}

static MI_S32 _MI_SYS_DEBUG_SetFrcAttr(mi_sys_DebugHandle_t handle, MI_U8 argc, MI_U8 **argv)
{
    static const MI_U32 au32PortMax[] = {E_MI_MODULE_ID_MAX - 1, U8_MAX, U16_MAX, U8_MAX, U8_MAX};
    static const MI_U32 au32AttrMax[] = {E_MI_SYS_FRC_TYPE_MAX - 1, E_MI_SYS_FRC_STRATEGY_MAX - 1, U32_MAX, U32_MAX};
    MI_SYS_ChnPortFrcAttr_t stFrcAttr = {0};
    MI_SYS_ChnPort_t stChnPort        = {0};
    MI_U32 au32Port[ARRAY_SIZE(au32PortMax)];
    MI_U32 au32Attr[ARRAY_SIZE(au32AttrMax)];
    MI_BOOL bInput = !strcmp((char *)argv[2], "in");
    MI_S32 s32Ret;

    if (argc != 12 || (!bInput && strcmp((char *)argv[2], "out"))
        || !MI_DEBUG_ParseNums(&argv[3], ARRAY_SIZE(au32PortMax), au32PortMax, au32Port)
        || !MI_DEBUG_ParseNums(&argv[8], ARRAY_SIZE(au32AttrMax), au32AttrMax, au32Attr)
        || (bInput ? !_MI_SYS_DEBUG_ArgInputPort(handle, &argv[3]) : !_MI_SYS_DEBUG_ArgOutputPort(handle, &argv[3])))
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    stChnPort.eModId          = au32Port[0];
    stChnPort.u32DevId        = au32Port[1];
    stChnPort.u32ChnId        = au32Port[2];
    stChnPort.u32PortId       = au32Port[4];
    stFrcAttr.eType           = au32Attr[0];
    stFrcAttr.eStrategy       = au32Attr[1];
    stFrcAttr.u32SrcFrameRate = au32Attr[2];
    stFrcAttr.u32DstFrameRate = au32Attr[3];
    s32Ret = bInput ? g_pstSysModRefDbgParam->MI_SYS_DEBUG_SetInputPortFrc(&stChnPort, &stFrcAttr)
                    : g_pstSysModRefDbgParam->MI_SYS_DEBUG_SetChnOutputPortUserFrc(&stChnPort, &stFrcAttr);
    handle.OnPrintOut(handle, "set %sputPort FRC, Modid:%d, Dev:%d, Chn:%d, Port:%d, eType:%d, eStrategy:%d, u32SrcFrameRate:%d, "
                      "u32DstFrameRate:%d %s\n", argv[2], stChnPort.eModId, stChnPort.u32DevId, stChnPort.u32ChnId, stChnPort.u32PortId,
                      stFrcAttr.eType, stFrcAttr.eStrategy, stFrcAttr.u32SrcFrameRate, stFrcAttr.u32DstFrameRate,
                      s32Ret ? "fail" : "success");
    return s32Ret;
}

static MI_S32 _MI_SYS_Cmd_DebugFrc(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_BOOL bDisable = !strcmp((char *)argv[1], "disable");
    MI_S32 s32Ret;

    if (bDisable || !strcmp((char *)argv[1], "enable"))
    {
        s32Ret = _MI_SYS_DEBUG_SwitchInputPortFrc(handle, argc, argv, bDisable);
    }
    else if (!strcmp((char *)argv[1], "attr"))
    {
        s32Ret = _MI_SYS_DEBUG_SetFrcAttr(handle, argc, argv);
    }
    else
    {
        s32Ret = _MI_SYS_DEBUG_SwitchDebugFrc(handle, argc, argv);
    }
    if (s32Ret)
    {
        handle.OnPrintOut(handle, "one of these is needed:\n"
                          " debug_frc on [Modid] [Devid] [Chnid] [Passid] [Portid] [in/out]\n"
                          " debug_frc off\n"
                          " debug_frc disable/enable [Modid] [Devid] [Chnid] [Passid] [Portid]\n"
                          " debug_frc attr in/out [Modid] [Devid] [Chnid] [Passid] [Portid] [eType] [eStrategy] [SrcFrameRate] [DstFrameRate]\n");
    }
    return s32Ret;
}

static MI_S32 _MI_SYS_Cmd_ProcShowThreads(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_SYS_ShowAllTask();
    return MI_SUCCESS;
}

static MI_S32 _MI_SYS_Cmd_MaskLocalIrq(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    CamOsTimespec_t stStart;
    CamOsTimespec_t stNow;
    CamOsSpinlock_t stLock;
    MI_U32 u32DelayUs;

    if (!MI_DEBUG_ParseNum((char *)argv[1], SYS_DEBUG_IRQ_OFF_US_MAX, &u32DelayUs))
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    CamOsSpinInit(&stLock);
    CamOsGetMonotonicTime(&stStart);
    CamOsSpinLockIrqSave(&stLock);
    do
    {
        CamOsGetMonotonicTime(&stNow);
    } while (CamOsTimeDiff(&stStart, &stNow, CAM_OS_TIME_DIFF_US) <= u32DelayUs);
    CamOsSpinUnlockIrqRestore(&stLock);
    return MI_SUCCESS;
}

static MI_S32 _MI_SYS_Cmd_SetOuputPortDepth(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    static const MI_U32 au32Max[]   = {U8_MAX, U8_MAX};
    MI_SYS_IMPL_OutputPort_t *pstOutput = _MI_SYS_DEBUG_ArgOutputPort(handle, &argv[1]);
    MI_U32 au32Val[ARRAY_SIZE(au32Max)];

    if (!pstOutput || !MI_DEBUG_ParseNums(&argv[1 + SYS_DEBUG_PORT_ARGS], ARRAY_SIZE(au32Max), au32Max, au32Val))
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    pstOutput->u8UsrFifoCount          = au32Val[0];
    pstOutput->u8OutputPortBufCntQuota = au32Val[1];
    return MI_SUCCESS;
}

static MI_S32 _MI_SYS_Cmd_SetModuleDevWorkThreadPriority(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    static const MI_U32 au32Max[] = {E_MI_MODULE_ID_MAX - 1, S32_MAX, 100};
    MI_SYS_IMPL_ModDev_t *pstModDev;
    MI_SYS_IMPL_DevPass_t *pstDevPass;
    MI_U32 au32Val[ARRAY_SIZE(au32Max)];
    MI_U32 i;

    if (!MI_DEBUG_ParseNums(&argv[1], ARRAY_SIZE(au32Max), au32Max, au32Val))
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    if (au32Val[0] == E_MI_MODULE_ID_SYS)
    {
        return CamOsThreadChangePriorityByPid(au32Val[1], au32Val[2]) == CAM_OS_OK ? MI_SUCCESS : MI_ERR_SYS_ILLEGAL_PARAM;
    }
    pstModDev = _MI_SYS_DEBUG_ArgModDev(handle, &argv[1]);
    for (i = 0; pstModDev && i < pstModDev->u8DevPassNum; i++)
    {
        pstDevPass = &pstModDev->pstDevPasses[i];
        if (pstDevPass->pstMainWorkerThreadHandle)
        {
            CamOsThreadChangePriority(pstDevPass->pstMainWorkerThreadHandle, au32Val[2]);
        }
        if (pstDevPass->pstAsyncOutputThreadHandle)
        {
            CamOsThreadChangePriority(pstDevPass->pstAsyncOutputThreadHandle, au32Val[2]);
        }
    }
    return MI_SUCCESS;
}

static MI_BOOL _MI_SYS_DEBUG_ParseModuleMask(MI_U8 *pu8List, MI_U64 *pu64Mask)
{
    char *szList = (char *)pu8List;
    char *szItem;
    MI_U32 u32ModId;

    *pu64Mask = 0;
    while ((szItem = CamOsStrsep(&szList, ",")) != NULL)
    {
        if (!MI_DEBUG_ParseNum(szItem, E_MI_MODULE_ID_MAX - 1, &u32ModId))
        {
            return FALSE;
        }
        *pu64Mask |= 1ULL << u32ModId;
    }
    return TRUE;
}

static MI_S32 _MI_SYS_Cmd_DebugMmu(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    static const MI_U32 au32Max[] = {1, 1, 1};
    MI_U32 au32Val[]              = {0, 1, 1};
    MI_U64 u64Mask                = U32_MAX;
    MI_U32 u32Flag                = 0;

    if (strcmp((char *)argv[1], "debug_log")
        || !MI_DEBUG_ParseNums(&argv[2], min_t(MI_U32, argc - 2, ARRAY_SIZE(au32Max)), au32Max, au32Val)
        || (argc > 5 && !_MI_SYS_DEBUG_ParseModuleMask(argv[5], &u64Mask)))
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    if (au32Val[0])
    {
        u32Flag = SYS_DEBUG_MMU_LOG_ENABLE | (au32Val[1] ? SYS_DEBUG_MMU_LOG_FREE : 0) | (au32Val[2] ? SYS_DEBUG_MMU_LOG_ALLOC : 0);
    }
    g_pstSysModRefDbgParam->u64ModulePrintLog = u32Flag ? u64Mask : 0;
    CamOsAtomicSet(&g_pstSysModRefDbgParam->stAtomMmuPrintLog, u32Flag);
    return MI_SUCCESS;
}

static MI_BOOL _MI_SYS_DEBUG_FindChunk(MI_SYS_CHUNK_Mgr_t *pstMgr, const char *szName, const MI_U32 *pu32Offset, MI_U32 u32Skip,
                                       unsigned long *pulOffset)
{
    MI_SYS_CHUNK_Info_t *pstChunk;
    MI_BOOL bFound = FALSE;

    CamOsTsemDown(&pstMgr->pstSemLock);
    for (pstChunk = pstMgr->pstChunks; pstChunk && !bFound; pstChunk = pstChunk->next)
    {
        if (!pstChunk->s32Used || strcmp(pstChunk->au8BufName, szName) || (pu32Offset && pstChunk->vOffset != *pu32Offset) || u32Skip-- > 0)
        {
            continue;
        }
        *pulOffset = pstChunk->vOffset;
        bFound     = TRUE;
    }
    CamOsTsemUp(&pstMgr->pstSemLock);
    return bFound;
}

static void _MI_SYS_DEBUG_DropPoolBufHandle(MI_SYS_IMPL_DevChnPrivateMMAHeap_t *pstHeap, MI_PHY phyAddr)
{
    struct CamOsListHead_t *pstNode, *pstNext;
    MI_SYS_IMPL_BufHandleIdrData_t *pstHandleData;

    CAM_OS_LIST_FOR_EACH_SAFE(pstNode, pstNext, &pstHeap->stListOfAllocBuffinfo)
    {
        pstHandleData = CAM_OS_CONTAINER_OF(pstNode, MI_SYS_IMPL_BufHandleIdrData_t, stList);
        if (pstHandleData->eBufType == E_MI_SYS_IDR_BUF_TYPE_USER_PRIVATE_POOL_ALLOC && pstHandleData->phyAddr == phyAddr)
        {
            CAM_OS_LIST_DEL(&pstHandleData->stList);
            CamOsMemCacheFree(&g_pstSysModRefDbgParam->pstMiSysBufhandledataCachep, pstHandleData);
            break;
        }
    }
}

static MI_U32 _MI_SYS_DEBUG_FreeFromPool(MI_SYS_CHUNK_Mgr_t *pstMgr, const char *szName, const MI_U32 *pu32Offset)
{
    MI_SYS_IMPL_DevChnPrivateMMAHeap_t *pstHeap = CAM_OS_CONTAINER_OF(pstMgr, MI_SYS_IMPL_DevChnPrivateMMAHeap_t, stPrivHeapChunkMgr);
    unsigned long ulOffset;
    MI_U32 u32Cnt;

    for (u32Cnt = 0; _MI_SYS_DEBUG_FindChunk(pstMgr, szName, pu32Offset, 0, &ulOffset); u32Cnt++)
    {
        _MI_SYS_DEBUG_DropPoolBufHandle(pstHeap, pstHeap->u64DevPrivHeapBasePA + ulOffset);
        g_pstSysModRefDbgParam->MI_SYS_DEBUG_ChunkFree(pstMgr, ulOffset);
    }
    return u32Cnt;
}

static MI_U32 _MI_SYS_DEBUG_FreeFromHeap(MI_SYS_MMA_Allocator_t *pstAllocator, const char *szName, const MI_U32 *pu32Offset)
{
    MI_SYS_CHUNK_Mgr_t *pstChildMgr;
    struct CamOsListHead_t *pstNode;
    unsigned long ulOffset;
    MI_U32 u32Failed = 0;
    MI_U32 u32Cnt    = 0;

    while (_MI_SYS_DEBUG_FindChunk(&pstAllocator->stChunkMgr, szName, pu32Offset, u32Failed, &ulOffset))
    {
        if (g_miSysInternalApis.mi_sys_MmaFree(CamOsMemPhysToMiu(pstAllocator->phyHeapBaseCpuBusAddr + ulOffset)))
        {
            u32Failed++;
            continue;
        }
        u32Cnt++;
    }
    CAM_OS_LIST_FOR_EACH(pstNode, &pstAllocator->stChunkMgr.stChildrenList)
    {
        pstChildMgr = CAM_OS_CONTAINER_OF(pstNode, MI_SYS_CHUNK_Mgr_t, stChildrenList);
        MI_BUG_ON(911, pstChildMgr->s32Magic != MI_DEBUG_CHUNK_MAGIC);
        u32Cnt += _MI_SYS_DEBUG_FreeFromPool(pstChildMgr, szName, pu32Offset);
    }
    return u32Cnt;
}

static MI_S32 _MI_SYS_Cmd_FreeBuf(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    const char *szName = (char *)argv[1];
    MI_SYS_MMA_Allocator_t *pstAllocator;
    struct CamOsListHead_t *pstNode;
    struct CamOsListHead_t *pstChild;
    MI_U32 *pu32Offset = NULL;
    MI_U32 u32Cnt      = 0;
    MI_U32 u32Offset;

    if (argc > 2)
    {
        if (!MI_DEBUG_ParseNum((char *)argv[2], U32_MAX, &u32Offset))
        {
            return MI_ERR_SYS_ILLEGAL_PARAM;
        }
        pu32Offset = &u32Offset;
    }
    CamOsTsemDown(&g_pstSysModRefDbgParam->pstMmaListSemlock);
    CAM_OS_LIST_FOR_EACH(pstNode, g_pstSysModRefDbgParam->pstMmaHeapList)
    {
        pstAllocator = CAM_OS_CONTAINER_OF(pstNode, MI_SYS_MMA_Allocator_t, stList);
        u32Cnt += _MI_SYS_DEBUG_FreeFromHeap(pstAllocator, szName, pu32Offset);
        CAM_OS_LIST_FOR_EACH(pstChild, &pstAllocator->stChildrenList)
        {
            u32Cnt += _MI_SYS_DEBUG_FreeFromHeap(CAM_OS_CONTAINER_OF(pstChild, MI_SYS_MMA_Allocator_t, stList), szName, pu32Offset);
        }
    }
    CamOsTsemUp(&g_pstSysModRefDbgParam->pstMmaListSemlock);
    handle.OnPrintOut(handle, "%d buffers freed\n", u32Cnt);
    return MI_SUCCESS;
}

static MI_S32 _MI_SYS_DEBUG_AllocFromHeap(mi_sys_DebugHandle_t handle, MI_SYS_IMPL_ModDev_t *pstModDev, MI_S32 s32ChnId, MI_U8 *pu8Heap,
                                          MI_U8 *pu8Name, MI_U8 *pu8Size)
{
    mi_sys_AllocInfo_t stAllocInfo;
    MI_U8 au8Heap[SYS_DEBUG_NAME_LEN];
    MI_U8 au8Name[SYS_DEBUG_NAME_LEN];
    MI_BOOL bAnyHeap = !strcmp((char *)pu8Heap, "NULL");
    MI_PHY phyAddr   = 0;
    MI_U32 u32Size;
    MI_S32 s32Ret;

    if (!pstModDev || !_MI_SYS_DEBUG_ArgName(handle, pu8Heap, au8Heap) || !_MI_SYS_DEBUG_ArgName(handle, pu8Name, au8Name)
        || !_MI_SYS_DEBUG_ArgSize(handle, pu8Size, &u32Size))
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    CamOsMemset(&stAllocInfo, 0, sizeof(stAllocInfo));
    stAllocInfo.u32Align = 0x1000;
    s32Ret = g_miSysInternalApis.mi_sys_PrivateDevChnHeapAlloc2(pstModDev, s32ChnId, bAnyHeap ? NULL : au8Heap, au8Name, u32Size, &phyAddr,
                                                                  &stAllocInfo);
    if (s32Ret)
    {
        handle.OnPrintOut(handle, "buf alloc error:%x.\n", s32Ret);
    }
    return s32Ret;
}

static MI_S32 _MI_SYS_Cmd_AllocBuf(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_U8 au8Name[SYS_DEBUG_NAME_LEN];
    MI_PHY phyAddr = 0;
    MI_U32 u32Size;
    MI_S32 s32Ret;

    if (argc > 3)
    {
        return _MI_SYS_DEBUG_AllocFromHeap(handle, _MI_SYS_DEBUG_GetModDev(E_MI_MODULE_ID_SYS, 0), 0, argv[1], argv[2], argv[3]);
    }
    CamOsSnprintf((char *)au8Name, sizeof(au8Name), "DebugBuf_%d", g_u32AllocBufCnt);
    if (!_MI_SYS_DEBUG_ArgSize(handle, argv[argc - 1], &u32Size) || (argc == 3 && !_MI_SYS_DEBUG_ArgName(handle, argv[1], au8Name)))
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    s32Ret = g_miSysInternalApis.mi_sys_MmaAlloc(NULL, au8Name, u32Size, &phyAddr);
    if (s32Ret)
    {
        handle.OnPrintOut(handle, "buf alloc error:%x.\n", s32Ret);
        return s32Ret;
    }
    if (argc == 2)
    {
        g_u32AllocBufCnt++;
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_SYS_Cmd_PrivateDevChnHeapAlloc(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_SYS_IMPL_ModDev_t *pstModDev = _MI_SYS_DEBUG_ArgModDev(handle, &argv[1]);
    MI_S32 s32ChnId;

    if (!pstModDev || !MI_DEBUG_ParseInt((char *)argv[3], -1, pstModDev->u16DevChnNum - 1, &s32ChnId))
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    return _MI_SYS_DEBUG_AllocFromHeap(handle, pstModDev, s32ChnId, argv[4], argv[5], argv[6]);
}

static MI_S32 _MI_SYS_Chunk_ReCountMemPeak(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    static const MI_U32 au32Max[] = {S32_MAX, S32_MAX};
    MI_SYS_MMA_Allocator_t *pstAllocator;
    struct CamOsListHead_t *pstNode;
    MI_SYS_CHUNK_Mgr_t *pstMgr;
    MI_BOOL bFound = FALSE;
    MI_U32 au32Peak[ARRAY_SIZE(au32Max)];

    if (!MI_DEBUG_ParseNums(&argv[2], ARRAY_SIZE(au32Max), au32Max, au32Peak))
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    CamOsTsemDown(&g_pstSysModRefDbgParam->pstMmaListSemlock);
    CAM_OS_LIST_FOR_EACH(pstNode, g_pstSysModRefDbgParam->pstMmaHeapList)
    {
        pstAllocator = CAM_OS_CONTAINER_OF(pstNode, MI_SYS_MMA_Allocator_t, stList);
        if (strcmp(pstAllocator->au8HeapName, (char *)argv[1]))
        {
            continue;
        }
        bFound = TRUE;
        pstMgr = &pstAllocator->stChunkMgr;
        CamOsTsemDown(&pstMgr->pstSemLock);
        CamOsAtomicSet(&pstMgr->stAtomHighPeakSize, 0);
        CamOsAtomicSet(&pstMgr->stAtomLowPeakSize, 0);
        if (au32Peak[0])
        {
            CamOsAtomicSet(&pstMgr->stAtomUserPrintLowPeakSize, au32Peak[0]);
            pstMgr->bPrintLowPeakInfo = TRUE;
        }
        if (au32Peak[1])
        {
            CamOsAtomicSet(&pstMgr->stAtomUserPrintHighPeakSize, au32Peak[1]);
            pstMgr->bPrintHighPeakInfo = TRUE;
        }
        CamOsTsemUp(&pstMgr->pstSemLock);
        break;
    }
    CamOsTsemUp(&g_pstSysModRefDbgParam->pstMmaListSemlock);
    if (!bFound)
    {
        handle.OnPrintOut(handle, "there is no heap [%s]\n", argv[1]);
    }
    return bFound ? MI_SUCCESS : MI_ERR_SYS_ILLEGAL_PARAM;
}

static MI_S32 _MI_SYS_Cmd_EnablePrintBacktrace(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_U32 u32Enable;

    if (!MI_DEBUG_ParseNum((char *)argv[1], 1, &u32Enable))
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    g_pstSysModRefDbgParam->bEnablePrintBacktrace = u32Enable;
    return MI_SUCCESS;
}

static MI_S32 _MI_SYS_Cmd_SetInputPortPatternMode(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_SYS_IMPL_InputPort_t *pstInputPort = _MI_SYS_DEBUG_ArgInputPort(handle, &argv[1]);
    MI_U32 u32Enable;

    if (!pstInputPort || !MI_DEBUG_ParseNum((char *)argv[6], 1, &u32Enable))
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    pstInputPort->bEnablePattern = u32Enable;
    return MI_SUCCESS;
}

static MI_S32 _MI_SYS_Cmd_ShowPrivMmaChunk(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_U32 u32Enable;

    if (!MI_DEBUG_ParseNum((char *)argv[1], 1, &u32Enable))
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    g_pstSysModRefDbgParam->bShowPrivMmaChunk = u32Enable;
    return MI_SUCCESS;
}

static MI_BOOL _MI_SYS_DEBUG_TimeoutCmdq(mi_sys_DebugHandle_t handle, MI_SYS_IMPL_ModDev_t *pstModDev, MI_U32 u32PassId, const MI_U32 *pu32CmdqId)
{
    MI_SYS_CMDQ_Info_t *pstCmdq;
    MI_BOOL bMatch;

    CamOsTsemDown(&g_pstSysModRefDbgParam->pstLastCmdqSemLock);
    pstCmdq = pstModDev->pstDevPasses[u32PassId].pstLastCmdQ;
    bMatch  = pstCmdq && (!pu32CmdqId || pstCmdq->s32CmdqId == *pu32CmdqId);
    if (bMatch)
    {
        pstCmdq->bTimeoutByCmd = TRUE;
    }
    CamOsTsemUp(&g_pstSysModRefDbgParam->pstLastCmdqSemLock);
    if (bMatch)
    {
        handle.OnPrintOut(handle, "Mod %d Dev %d Pass %d will cause CMDQ Timeout\n", pstModDev->eModuleId, pstModDev->u8DevId, u32PassId);
    }
    return bMatch;
}

static MI_BOOL _MI_SYS_DEBUG_TimeoutCmdqById(mi_sys_DebugHandle_t handle, MI_U32 u32CmdqId)
{
    MI_SYS_IMPL_ModDev_t *pstModDev;
    MI_BOOL bFound = FALSE;
    MI_U32 i;

    CamOsRwsemDownRead(&g_pstSysModRefDbgParam->pstMiSysGlobalDevListRwSemlock);
    CAM_OS_LIST_FOR_EACH_ENTRY(pstModDev, &g_pstSysModRefDbgParam->stMiSysGlobalDevList, stListModDev)
    {
        for (i = 0; i < pstModDev->u8DevPassNum && !bFound; i++)
        {
            bFound = _MI_SYS_DEBUG_TimeoutCmdq(handle, pstModDev, i, &u32CmdqId);
        }
        if (bFound)
        {
            break;
        }
    }
    CamOsRwsemUpRead(&g_pstSysModRefDbgParam->pstMiSysGlobalDevListRwSemlock);
    return bFound;
}

static MI_S32 _MI_SYS_Cmd_SetCmdqTimeout(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_SYS_IMPL_ModDev_t *pstModDev;
    MI_SYS_IMPL_DevPass_t *pstDevPass;
    MI_U32 u32CmdqId;

    if (argc < 4)
    {
        if (MI_DEBUG_ParseNum((char *)argv[1], U8_MAX, &u32CmdqId) && _MI_SYS_DEBUG_TimeoutCmdqById(handle, u32CmdqId))
        {
            return MI_SUCCESS;
        }
        handle.OnPrintOut(handle, "Not found CMDQ [%s]\n", argv[1]);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    pstModDev  = _MI_SYS_DEBUG_ArgModDev(handle, &argv[1]);
    pstDevPass = _MI_SYS_DEBUG_ArgDevPass(handle, pstModDev, argv[3]);
    if (!pstDevPass)
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    if (!_MI_SYS_DEBUG_TimeoutCmdq(handle, pstModDev, pstDevPass - pstModDev->pstDevPasses, NULL))
    {
        handle.OnPrintOut(handle, "Mod %s Dev %s Pass %s does not use CMDQ, or maybe it shares CMDQ with other modules\n", argv[1], argv[2],
                          argv[3]);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    return MI_SUCCESS;
}

static void _MI_SYS_DEBUG_RunMiuBist(const char *szCmd)
{
    msys_set_miubist(szCmd, CamOsMemMiuToPhys(g_phyMiuBistAddr), g_u32MiuBistSize);
    CamOsPrintf("msys_set_miubist(%s, %llx, %x)\n", szCmd, (MI_U64)CamOsMemMiuToPhys(g_phyMiuBistAddr), g_u32MiuBistSize);
}

static MI_S32 _MI_SYS_DEBUG_StartMiuBist(mi_sys_DebugHandle_t handle, const char *szCmd, MI_U32 u32Size)
{
    if (!g_u32MiuBistSize)
    {
        if (g_miSysInternalApis.mi_sys_MmaAlloc(NULL, (MI_U8 *)"miu_bist", u32Size, &g_phyMiuBistAddr))
        {
            handle.OnPrintOut(handle, "alloc buf %s, size:%x fail\n", "miu_bist", u32Size);
            return MI_ERR_SYS_NOMEM;
        }
        g_u32MiuBistSize = u32Size;
    }
    _MI_SYS_DEBUG_RunMiuBist("MIU_BIST_OFF");
    _MI_SYS_DEBUG_RunMiuBist(szCmd);
    return MI_SUCCESS;
}

static void _MI_SYS_DEBUG_StopMiuBist(void)
{
    if (!g_u32MiuBistSize)
    {
        return;
    }
    _MI_SYS_DEBUG_RunMiuBist("MIU_BIST_OFF");
    g_miSysInternalApis.mi_sys_MmaFree(g_phyMiuBistAddr);
    g_u32MiuBistSize = 0;
}

static MI_S32 _MI_SYS_Cmd_MiuBist(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_U32 u32Mb = 1;

    if (!strcmp((char *)argv[1], "off"))
    {
        _MI_SYS_DEBUG_StopMiuBist();
        return MI_SUCCESS;
    }
    if (strcmp((char *)argv[1], "on") || (argc > 3 && !MI_DEBUG_ParseNum((char *)argv[3], SYS_DEBUG_MIU_BIST_MB, &u32Mb)) || !u32Mb)
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    return _MI_SYS_DEBUG_StartMiuBist(handle, argc > 2 ? (char *)argv[2] : "MIU_BIST_ALL", u32Mb << 20);
}

static MI_S32 _MI_SYS_Cmd_SetDevWorkThreadAffinityByPid(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_U32 au32Max[] = {S32_MAX, (1U << CONFIG_NR_CPUS) - 1};
    CamOsCpuMask_t stCpuMask;
    MI_U32 au32Val[ARRAY_SIZE(au32Max)];
    MI_U32 i;

    if (!MI_DEBUG_ParseNums(&argv[1], ARRAY_SIZE(au32Max), au32Max, au32Val) || !au32Val[1])
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    CamOsCpumaskClearAll(&stCpuMask);
    for (i = 0; i < CONFIG_NR_CPUS; i++)
    {
        if (au32Val[1] & BIT(i))
        {
            CamOsCpumaskSetCpu(i, &stCpuMask);
        }
    }
    return CamOsThreadSetAffinityByPid(au32Val[0], &stCpuMask) ? MI_ERR_SYS_ILLEGAL_PARAM : MI_SUCCESS;
}

static MI_S32 _MI_SYS_Cmd_MprotectSetBugon(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    static const MI_U32 au32Max[] = {1, 1};
    MI_U32 au32Val[ARRAY_SIZE(au32Max)];

    if (!MI_DEBUG_ParseNums(&argv[1], ARRAY_SIZE(au32Max), au32Max, au32Val) || !au32Val[0])
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    handle.OnPrintOut(handle, "\nmiu protect Bugon %s.\n", au32Val[1] ? "on" : "off");
    drv_miu_protect_set_panic(au32Val[1]);
    return MI_SUCCESS;
}

static MI_S32 _MI_SYS_Cmd_SetMaxEnqueueTasks(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_SYS_IMPL_ChnPass_t *pstChnPass = _MI_SYS_DEBUG_ArgChnPass(handle, _MI_SYS_DEBUG_ArgModDev(handle, &argv[1]), argv[4], argv[3]);
    MI_U32 u32Tasks;

    if (!pstChnPass || !MI_DEBUG_ParseNum((char *)argv[5], U8_MAX, &u32Tasks))
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    pstChnPass->u8MaxEnqueueTasks = u32Tasks;
    handle.OnPrintOut(handle, "eModuleId: %s.\nu8DevId: %s.\nu8PassId: %s.\nu16ChannelId: %s.\nu32Value: %u.\n", argv[1], argv[2], argv[3],
                      argv[4], u32Tasks);
    return MI_SUCCESS;
}

static inline MI_BOOL _MI_SYS_DEBUG_HasPrefix(const char *szName, const char *szPrefix)
{
    return CamOsStrncmp(szPrefix, szName, CamOsStrlen(szPrefix)) == 0;
}

static MI_ModuleId_e _MI_SYS_DEBUG_GetChunkOwner(MI_SYS_CHUNK_Info_t *pstChunk)
{
    MI_SYS_IMPL_DevChn_t *pstDevChn;
    MI_SYS_IMPL_ModDev_t *pstModDev;

    if (!pstChunk->v2Private)
    {
        if (_MI_SYS_DEBUG_HasPrefix(pstChunk->au8BufName, "mma_heap_codec"))
            return E_MI_MODULE_ID_VENC;
        if (_MI_SYS_DEBUG_HasPrefix(pstChunk->au8BufName, "mma_heap_ipu"))
            return E_MI_MODULE_ID_IPU;
        if (_MI_SYS_DEBUG_HasPrefix(pstChunk->au8BufName, "mma_heap_dsp"))
            return E_MI_MODULE_ID_DSP;
        return E_MI_MODULE_ID_SYS;
    }
    MI_BUG_ON(1680, MI_DEBUG_BUFINFO_ID(pstChunk->v2Private) != MI_DEBUG_BUFINFO_MAGIC);
    pstDevChn = g_pstSysModRefDbgParam->MI_SYS_DEBUG_GetDevChnInfo(pstChunk->v2Private);
    if (pstDevChn)
    {
        MI_BUG_ON(1684, pstDevChn->u32MagicNumber != MI_DEBUG_DEVCHN_MAGIC);
        return pstDevChn->pstModDev->eModuleId;
    }
    MI_BUG_ON(1689, MI_DEBUG_BUFINFO_ID(pstChunk->v2Private) != MI_DEBUG_BUFINFO_MAGIC);
    pstModDev = MI_DEBUG_BUFINFO_MODDEV(pstChunk->v2Private);
    return pstModDev ? pstModDev->eModuleId : E_MI_MODULE_ID_MAX;
}

static void _MI_SYS_DEBUG_SortChunk(struct CamOsListHead_t *stHead, MI_SYS_CHUNK_Info_t *pstChunk)
{
    struct CamOsListHead_t *pstNode;
    MI_SYS_CHUNK_Info_t *pstPos;

    CAM_OS_LIST_FOR_EACH(pstNode, stHead)
    {
        pstPos = CAM_OS_CONTAINER_OF(pstNode, MI_SYS_CHUNK_Info_t, stSortList);
        if (CamOsStrlen(pstPos->au8BufName) > CamOsStrlen(pstChunk->au8BufName))
            break;
        if (CamOsStrlen(pstPos->au8BufName) == CamOsStrlen(pstChunk->au8BufName) && CamOsStrncmp(pstPos->au8BufName, pstChunk->au8BufName, CamOsStrlen(pstChunk->au8BufName) + 1) >= 0)
            break;
    }
    CAM_OS_LIST_ADD_TAIL(&pstChunk->stSortList, pstNode);
}

static MI_U64 _MI_SYS_DEBUG_StatModule(mi_sys_DebugHandle_t handle, MI_ModuleId_e eModId, const char *szModName, MI_ModuleId_e *peOwner)
{
    struct CamOsListHead_t stSorted;
    struct CamOsListHead_t *pstNode, *pstNext;
    MI_SYS_MMA_Allocator_t *pstAllocator;
    MI_SYS_CHUNK_Info_t *pstChunk;
    MI_ModuleId_e eOwner;
    MI_BOOL bUsed = FALSE;
    MI_U64 u64Size = 0;

    CAM_OS_INIT_LIST_HEAD(&stSorted);
    CAM_OS_LIST_FOR_EACH(pstNode, g_pstSysModRefDbgParam->pstMmaHeapList)
    {
        pstAllocator = CAM_OS_CONTAINER_OF(pstNode, MI_SYS_MMA_Allocator_t, stList);
        if (_MI_SYS_DEBUG_HasPrefix(pstAllocator->au8HeapName, "imi_mma_heap"))
            continue;
        for (pstChunk = pstAllocator->stChunkMgr.pstChunks; pstChunk; pstChunk = pstChunk->next)
        {
            if (pstChunk->s32Used != 1)
                continue;
            eOwner = _MI_SYS_DEBUG_GetChunkOwner(pstChunk);
            if (eOwner != E_MI_MODULE_ID_MAX)
                *peOwner = eOwner;
            if (*peOwner != eModId)
                continue;
            if (!bUsed)
                handle.OnPrintOut(handle, "%20s\n", szModName);
            _MI_SYS_DEBUG_SortChunk(&stSorted, pstChunk);
            bUsed = TRUE;
            u64Size += pstChunk->vLength;
        }
    }
    if (bUsed)
    {
        CAM_OS_LIST_FOR_EACH_SAFE(pstNode, pstNext, &stSorted)
        {
            pstChunk = CAM_OS_CONTAINER_OF(pstNode, MI_SYS_CHUNK_Info_t, stSortList);
            handle.OnPrintOut(handle, "%40s%20lx\n", pstChunk->au8BufName, pstChunk->vLength);
            CAM_OS_LIST_DEL(pstNode);
        }
        handle.OnPrintOut(handle, "%40s%20llx\n", "TotalSize", u64Size);
    }
    return u64Size;
}

static MI_S32 _MI_SYS_Chunk_StatMemoryUsage(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    char szModName[SYS_DEBUG_MOD_NAME_LEN] = "mi_sys";
    MI_ModuleId_e eOwner = E_MI_MODULE_ID_MAX;
    MI_ModuleId_e eModId;
    MI_U64 u64Total = 0;

    for (eModId = 0; eModId < E_MI_MODULE_ID_MAX; eModId++)
    {
        CamOsTsemDown(&g_pstSysModRefDbgParam->pstMmaListSemlock);
        MI_COMMON_ModuleIdToPrefixName(eModId, szModName);
        u64Total += _MI_SYS_DEBUG_StatModule(handle, eModId, szModName, &eOwner);
        CamOsTsemUp(&g_pstSysModRefDbgParam->pstMmaListSemlock);
    }
    handle.OnPrintOut(handle, "%40s%20llx\n", "AllTotalSize", u64Total);
    return MI_SUCCESS;
}

static MI_S32 _MI_SYS_Cmd_SetCmdqReset(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_U32 u32Enable;

    if (!MI_DEBUG_ParseNum((char *)argv[1], 1, &u32Enable))
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    g_pstSysModRefDbgParam->bEnableCmdqReset = u32Enable;
    return MI_SUCCESS;
}

static MI_S32 _MI_SYS_Cmd_SetCmdqDelayReset(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    static const MI_U32 au32Max[] = {U16_MAX - 1, 1};
    MI_SYS_IMPL_DevPass_t *pstDevPass  = _MI_SYS_DEBUG_ArgDevPass(handle, _MI_SYS_DEBUG_ArgModDev(handle, &argv[1]), argv[3]);
    MI_U32 au32Val[ARRAY_SIZE(au32Max)];

    if (!pstDevPass || !MI_DEBUG_ParseNums(&argv[4], ARRAY_SIZE(au32Max), au32Max, au32Val))
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    pstDevPass->u16DelayCmdqResetMs = au32Val[1] ? au32Val[0] : U16_MAX;
    return MI_SUCCESS;
}

static MI_S32 _MI_SYS_Cmd_SetModuleOpsDelay(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    static const MI_U32 au32Max[] = {SYS_DEBUG_OPS_DELAY_MS, SYS_DEBUG_OPS_DELAY_MS};
    MI_SYS_IMPL_ModDev_t *pstModDev;
    MI_U32 au32Val[ARRAY_SIZE(au32Max)];

    if (!strcmp((char *)argv[1], "close"))
    {
        CamOsAtomicSet(&g_pstSysModRefDbgParam->stAtomInited, 0);
        return MI_SUCCESS;
    }
    pstModDev = argc > 4 ? _MI_SYS_DEBUG_ArgModDev(handle, &argv[1]) : NULL;
    if (!pstModDev || !MI_DEBUG_ParseNums(&argv[3], ARRAY_SIZE(au32Max), au32Max, au32Val) || au32Val[0] > au32Val[1])
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    pstModDev->stModuleOpsDelay.u16DelayMsMin = au32Val[0];
    pstModDev->stModuleOpsDelay.u16DelayMsMax = au32Val[1];
    CamOsAtomicSet(&g_pstSysModRefDbgParam->stAtomInited, 1);
    return MI_SUCCESS;
}

static MI_S32 _MI_SYS_Debug_OnHelp(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_SYS_PROC_DRVItem_t *pstItem = handle.file;
    MI_SYS_IMPL_ModDev_t *pstModDev = pstItem->pstModDev;
    char szModName[SYS_DEBUG_MOD_NAME_LEN];

    MI_COMMON_ModuleIdToPrefixName(pstModDev->eModuleId, szModName);
    handle.OnPrintOut(handle, "-------------------------------%s start----------------------------------\n", __FUNCTION__);
    pstModDev = pstItem->pstModDev;
    handle.OnPrintOut(handle, "entry_name=%s  eModuleId=0x%x  DevId=0x%x   InputPortNum=0x%x   OutputPortNum=0x%x\n", pstItem->au8EntryName, pstModDev->eModuleId, pstModDev->u8DevId, pstModDev->u8DevInputPortNum, pstModDev->u8DevOutputPortNum);
    handle.OnPrintOut(handle, "use     cat /proc/mi_modules/%s/%s     to get attr supported by MI_SYS and this module\n", szModName, pstItem->au8EntryName);
    handle.OnPrintOut(handle, "use     echo help > /proc/mi_modules/%s/%s     to get help\n", szModName, pstItem->au8EntryName);
    handle.OnPrintOut(handle, "use     echo dump_buffer parameter1 parameter2 parameter3 parameter4  parameter5 parameter6 > /proc/mi_modules/%s/%s     to dump buffer by MI_SYS\n", szModName, pstItem->au8EntryName);
    handle.OnPrintOut(handle, "                         parameter1  chn_id: means channel id.\n");
    handle.OnPrintOut(handle, "                         parameter2  port_type: value is \"iport\" or \"oport\".\n");
    handle.OnPrintOut(handle, "                         parameter3  port_id: means port id of this channel.\n");
    handle.OnPrintOut(handle, "                         parameter4  Queue_name:for input port ,only can be \"UsrInject\" or  \"BindInput\";for output port ,only support \"UsrGetFifo\".\n");
    handle.OnPrintOut(handle, "                         parameter5  path:result file is stored in which dir,should be absolute path.\n");
    handle.OnPrintOut(handle, "                         parameter6  end_method:When will end dump process.only support \"bufnum=xxx\" ,or \"time=xxx\"(here unit is ms) or \"start/end\" pair.\n");
    handle.OnPrintOut(handle, "\n");
    handle.OnPrintOut(handle, "-------------------------------%s end----------------------------------\n", __FUNCTION__);
    return MI_SUCCESS;
}

static MI_S32 _MI_SYS_Debug_ClearStatTimeInfo(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_SYS_IMPL_ChnPass_t *pstChnPass = _MI_SYS_DEBUG_ArgChnPass(handle, _MI_SYS_DEBUG_ArgModDev(handle, &argv[1]), argv[3], argv[4]);

    if (!pstChnPass)
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    CamOsMemset(pstChnPass->stChnPassPerfStatics.astContentPipeDelayInUS, 0, sizeof(pstChnPass->stChnPassPerfStatics.astContentPipeDelayInUS));
    return MI_SUCCESS;
}

static MI_S32 _MI_SYS_Debug_DmaFillInfo(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    handle.OnPrintOut(handle, "dma_fill_conut=%u \n", g_pstSysModRefDbgParam->u32DmaFillConut);
    return MI_SUCCESS;
}

static MI_S32 _MI_SYS_Cmd_EnableMiuPanic(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_U32 u32Enable;

    if (!MI_DEBUG_ParseNum((char *)argv[1], 1, &u32Enable))
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    g_pstSysModRefDbgParam->bEnableMiuPanic = u32Enable;
    drv_miu_protect_set_panic(u32Enable);
    return MI_SUCCESS;
}

static MI_S32 _MI_SYS_Cmd_EnableStrDebug(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_U32 u32Enable;

    if (!MI_DEBUG_ParseNum((char *)argv[1], 1, &u32Enable))
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    g_pstSysModRefDbgParam->bEnableStrDebug = u32Enable;
    return MI_SUCCESS;
}

#define SYS_PORT_USAGE "[Modid] [Devid] [Chnid] [Passid] [Portid]"

static const MI_DEBUG_Cmd_t g_astSysCmd[] = {
    {"set_buf_align", SYS_PORT_USAGE " [in(1)/out(0)] [BufHalignment] [BufValignment]", 8, _MI_SYS_Cmd_SetBufAlign},
    {"debug_frc", "[on/off/disable/enable/attr] ...", 1, _MI_SYS_Cmd_DebugFrc},
    {"show_threads", "", 0, _MI_SYS_Cmd_ProcShowThreads},
    {"mask_local_irq", "[DelayTimeUs]", 1, _MI_SYS_Cmd_MaskLocalIrq},
    {"set_ouputport_depth", SYS_PORT_USAGE " [UserFrameDepth] [BufQueueDepth]", 7, _MI_SYS_Cmd_SetOuputPortDepth},
    {"set_thread_priority", "[Modid] [Devid, or the pid for Modid 0] [Priority]", 3, _MI_SYS_Cmd_SetModuleDevWorkThreadPriority},
    {"debug_mmu", "debug_log [enable] [log free] [log alloc] [module id,module id,...]", 2, _MI_SYS_Cmd_DebugMmu},
    {"free_buf", "[BufName] [offset]", 1, _MI_SYS_Cmd_FreeBuf},
    {"alloc_buf", "[[HeapName] BufName] [size, k or m may follow]", 1, _MI_SYS_Cmd_AllocBuf},
    {"alloc_buf2", "[Modid] [Devid] [Chnid] [HeapName/NULL] [BufName] [size, k or m may follow]", 6, _MI_SYS_Cmd_PrivateDevChnHeapAlloc},
    {"debug_mem_peak", "[HeapName] [LowPeak] [HighPeak]", 3, _MI_SYS_Chunk_ReCountMemPeak},
    {"enable_backtrace", "[1/0]", 1, _MI_SYS_Cmd_EnablePrintBacktrace},
    {"set_inputport_pattern", SYS_PORT_USAGE " [bEnable]", 6, _MI_SYS_Cmd_SetInputPortPatternMode},
    {"show_privMma", "[1/0]", 1, _MI_SYS_Cmd_ShowPrivMmaChunk},
    {"set_cmdq_timeout", "[Modid] [Devid] [Passid], or [Cmdqid]", 1, _MI_SYS_Cmd_SetCmdqTimeout},
    {"miu_bist", "[on/off] [MIU_BIST_ALL] [size(MB)]", 1, _MI_SYS_Cmd_MiuBist},
    {"set_thread_affinity", "[pid] [cpuMask]", 2, _MI_SYS_Cmd_SetDevWorkThreadAffinityByPid},
    {"mprotect_setBugOn", "1 [1/0]", 2, _MI_SYS_Cmd_MprotectSetBugon},
    {"set_Max_EnqTasks", "[Modid] [Devid] [Passid] [Chnid] [EnqTasksNum]", 5, _MI_SYS_Cmd_SetMaxEnqueueTasks},
    {"mem_stat", "", 0, _MI_SYS_Chunk_StatMemoryUsage},
    {"cmdq_reset", "[1/0]", 1, _MI_SYS_Cmd_SetCmdqReset},
    {"cmdq_reset_delay", "[Modid] [Devid] [Passid] [DelayTime] [1/0]", 5, _MI_SYS_Cmd_SetCmdqDelayReset},
    {"module_ops_delay", "[Modid] [Devid] [DelayMsMin] [DelayMsMax], or close", 1, _MI_SYS_Cmd_SetModuleOpsDelay},
    {"clear_stattime", "[Modid] [Devid] [Chnid] [Passid]", 4, _MI_SYS_Debug_ClearStatTimeInfo},
    {"dma_fill_conut", "", 0, _MI_SYS_Debug_DmaFillInfo},
    {"enable_miu_panic", "[1/0]", 1, _MI_SYS_Cmd_EnableMiuPanic},
    {"enable_str_debug", "[1/0]", 1, _MI_SYS_Cmd_EnableStrDebug},
    {"help", "", 0, _MI_SYS_Debug_OnHelp},
};

static MI_S32 _MI_SYS_DEBUG_ProcOnExecCmd(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    return MI_DEBUG_RunCmd(g_astSysCmd, ARRAY_SIZE(g_astSysCmd), handle, u8DevId, argc, argv, pUsrData);
}

static void _MI_SYS_DEBUG_PrintTaskCnt(mi_sys_DebugHandle_t handle, MI_SYS_IMPL_DevChn_t *pstDevChn, MI_SYS_IMPL_ChnPass_t *pstChnPass)
{
    handle.OnPrintOut(handle, "%3d%9d%14x%9x%9x", pstDevChn->u16ChannelId, pstChnPass->u8PassId, pstChnPass->au32PreTaskCnt[0],
                      pstChnPass->au32PreTaskCnt[1], pstChnPass->au32PreTaskCnt[2]);
    handle.OnPrintOut(handle, "%13x%9x%9x", pstChnPass->au32PrepareTaskMetaInfoCnt[0], pstChnPass->au32PrepareTaskMetaInfoCnt[1],
                      pstChnPass->au32PrepareTaskMetaInfoCnt[2]);
    handle.OnPrintOut(handle, "%12x%9x%10x     (%4x,%4x)%7x", pstChnPass->au32EnqTaskCnt[0], pstChnPass->au32EnqTaskCnt[1],
                      pstChnPass->au32EnqTaskCnt[2], pstChnPass->au32EnqTaskCnt[3], pstChnPass->au32EnqTaskCnt[5], pstChnPass->u32BarrierTaskCnt);
    handle.OnPrintOut(handle, "%13x%9x%10x     (%4x,%4x)", pstChnPass->au32CheckInputTaskCnt[0], pstChnPass->au32CheckInputTaskCnt[1],
                      pstChnPass->au32CheckInputTaskCnt[2], pstChnPass->au32CheckInputTaskCnt[3], pstChnPass->au32CheckInputTaskCnt[5]);
    handle.OnPrintOut(handle, "%11x%10x%9x      (%4x,%4x)\n", pstChnPass->au32CheckOutputTaskCnt[0], pstChnPass->au32CheckOutputTaskCnt[1],
                      pstChnPass->au32CheckOutputTaskCnt[2], pstChnPass->au32CheckOutputTaskCnt[3], pstChnPass->au32CheckOutputTaskCnt[5]);
}

static void _MI_SYS_DEBUG_PrintModuleTasks(mi_sys_DebugHandle_t handle, MI_SYS_IMPL_ModDev_t *pstModDev)
{
    char szModName[SYS_DEBUG_MOD_NAME_LEN] = "";
    MI_SYS_IMPL_ChnPass_t *pstChnPass;
    MI_SYS_IMPL_DevChn_t *pstDevChn;
    MI_BOOL bFirst  = TRUE;
    MI_U32 u32Enque = 0;
    MI_U32 u32Deque = 0;
    MI_U64 u64Loop  = 0;
    MI_U32 i;
    MI_U32 j;

    for (i = 0; i < pstModDev->u16DevChnNum; i++)
    {
        pstDevChn = &pstModDev->astDevChn[i];
        if (!pstDevChn->bChnEnable)
        {
            continue;
        }
        if (bFirst)
        {
            MI_COMMON_ModuleIdToPrefixName(pstModDev->eModuleId, szModName);
            DBG_BANNER_WIDTH(handle, 128, '-', "module: %s   devId:%d", szModName, pstModDev->u8DevId);
            handle.OnPrintOut(handle, "chn id  pass id   pre   suc     busy     drop   Meta   suc     busy     drop   Enq   run     done     "
                              "retry    drop(sm,hr)    bar   ckin   run     done     retry    drop(sm,hr)   cko  run     done     retry     "
                              "drop(sm,hr)\n");
            bFirst = FALSE;
        }
        for (j = 0; j < pstModDev->u8DevPassNum; j++)
        {
            pstChnPass = &pstDevChn->pastChnPass[j];
            _MI_SYS_DEBUG_PrintTaskCnt(handle, pstDevChn, pstChnPass);
            u32Enque += pstChnPass->au32EnqTaskCnt[0];
            u32Deque += pstChnPass->au32CheckInputTaskCnt[1] ? pstChnPass->au32CheckInputTaskCnt[1] : pstChnPass->au32CheckOutputTaskCnt[1];
        }
    }
    if (!u32Enque)
    {
        return;
    }
    for (j = 0; j < pstModDev->u8DevPassNum; j++)
    {
        u64Loop += pstModDev->pstDevPasses[j].u64LoopCnt;
    }
    handle.OnPrintOut(handle, "enque: %u, deque: %u, loop: %llu\n", u32Enque, u32Deque, u64Loop);
}

static MI_S32 _MI_SYS_Cmd_DumpAllModuleInfo(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, void *private)
{
    MI_SYS_IMPL_ModDev_t *pstModDev;

    CamOsRwsemDownRead(&g_pstSysModRefDbgParam->pstMiSysGlobalDevListRwSemlock);
    CAM_OS_LIST_FOR_EACH_ENTRY(pstModDev, &g_pstSysModRefDbgParam->stMiSysGlobalDevList, stListModDev)
    {
        _MI_SYS_DEBUG_PrintModuleTasks(handle, pstModDev);
    }
    CamOsRwsemUpRead(&g_pstSysModRefDbgParam->pstMiSysGlobalDevListRwSemlock);
    return MI_SUCCESS;
}

static MI_S32 MI_DEBUG_TimerMoniter(void *pData)
{
    MI_DEBUG_MoniterCbList_t *pstList = pData;

    CamOsAtomicSet(&pstList->bWakeUp, TRUE);
    CamOsConditionWakeUpAll(&pstList->stCond);
    return MI_SUCCESS;
}

static void _MI_DEBUG_RunMoniters(MI_DEBUG_MoniterCbList_t *pstList)
{
    MI_DEBUG_MoniterCbNode_t *pstCbNode;
    struct CamOsListHead_t *pstNode;

    CamOsMutexLock(&pstList->stLock);
    CAM_OS_LIST_FOR_EACH(pstNode, &pstList->stHead)
    {
        pstCbNode = CAM_OS_CONTAINER_OF(pstNode, MI_DEBUG_MoniterCbNode_t, stNode);
        if (++pstCbNode->u32Tick % pstCbNode->u32Msec == 0)
        {
            pstCbNode->pCb(pstCbNode->pData);
        }
    }
    CamOsMutexUnlock(&pstList->stLock);
}

static void *MI_DEBUG_ThreadMoniter(void *pData)
{
    MI_DEBUG_MoniterCbList_t *pstList = pData;

    while (CamOsThreadShouldStop() != CAM_OS_OK)
    {
        if (CamOsAtomicRead(&pstList->bWakeUp))
        {
            CamOsAtomicSet(&pstList->bWakeUp, FALSE);
            _MI_DEBUG_RunMoniters(pstList);
        }
        CamOsConditionTimedWait(&pstList->stCond, CamOsAtomicRead(&pstList->bWakeUp), 1000);
    }
    return NULL;
}

static MI_S32 _MI_DEBUG_StartMoniter(MI_DEBUG_MoniterCbList_t *pstList)
{
    CamOsThreadAttrb_t stAttr = {.nPriority = 95, .szName = "debug_moniter"};

    if (g_miSysInternalApis.mi_sys_RegisterHwTimer(NULL, MI_DEBUG_TimerMoniter, pstList, 1, &pstList->pHwTimerHandle))
    {
        DBG_ERR(83, "mi_sys_RegisterHwTimer failed\n");
        return MI_ERR_SYS_FAILED;
    }
    if (CamOsThreadCreate(&pstList->stThread, &stAttr, MI_DEBUG_ThreadMoniter, pstList) != CAM_OS_OK)
    {
        DBG_ERR(155, "debug moniter thread create fail\n");
        g_miSysInternalApis.mi_sys_UnRegisterHwTimer(NULL, pstList->pHwTimerHandle);
        return MI_ERR_SYS_FAILED;
    }
    if (g_miSysInternalApis.mi_sys_EnableTimer(NULL, pstList->pHwTimerHandle))
    {
        DBG_ERR(89, "mi_sys_EnableTimer failed\n");
        CamOsThreadStop(pstList->stThread);
        g_miSysInternalApis.mi_sys_UnRegisterHwTimer(NULL, pstList->pHwTimerHandle);
        return MI_ERR_SYS_FAILED;
    }
    return MI_SUCCESS;
}

static void _MI_DEBUG_StopMoniter(MI_DEBUG_MoniterCbList_t *pstList)
{
    g_miSysInternalApis.mi_sys_DisableTimer(NULL, pstList->pHwTimerHandle);
    g_miSysInternalApis.mi_sys_UnRegisterHwTimer(NULL, pstList->pHwTimerHandle);
    CamOsThreadStop(pstList->stThread);
}

static MI_DEBUG_MoniterCbNode_t *_MI_DEBUG_FindMoniter(MI_DEBUG_MoniterCbList_t *pstList, MI_DEBUG_MoniterCbFunc_t pCb)
{
    MI_DEBUG_MoniterCbNode_t *pstCbNode;
    struct CamOsListHead_t *pstNode;

    CAM_OS_LIST_FOR_EACH(pstNode, &pstList->stHead)
    {
        pstCbNode = CAM_OS_CONTAINER_OF(pstNode, MI_DEBUG_MoniterCbNode_t, stNode);
        if (pstCbNode->pCb == pCb)
        {
            return pstCbNode;
        }
    }
    return NULL;
}

MI_U32 MI_DEBUG_RegisterMoniter(MI_DEBUG_MoniterCbFunc_t pCb, void *pData, MI_U32 u32Msec)
{
    MI_DEBUG_MoniterCbList_t *pstList = g_pstMoniterCbList;
    MI_DEBUG_MoniterCbNode_t *pstCbNode;
    MI_BOOL bFirst;

    if (!u32Msec || !pCb || !pstList)
    {
        return MI_ERR_SYS_FAILED;
    }
    pstCbNode = CamOsMemCalloc(1, sizeof(*pstCbNode));
    if (!pstCbNode)
    {
        return MI_ERR_SYS_NOMEM;
    }
    pstCbNode->pCb     = pCb;
    pstCbNode->pData   = pData;
    pstCbNode->u32Msec = u32Msec;
    CamOsMutexLock(&pstList->stStateLock);
    bFirst = CAM_OS_LIST_EMPTY(&pstList->stHead);
    if (_MI_DEBUG_FindMoniter(pstList, pCb) || (bFirst && _MI_DEBUG_StartMoniter(pstList)))
    {
        CamOsMutexUnlock(&pstList->stStateLock);
        CamOsMemRelease(pstCbNode);
        return MI_ERR_SYS_FAILED;
    }
    CamOsMutexLock(&pstList->stLock);
    CAM_OS_LIST_ADD_TAIL(&pstCbNode->stNode, &pstList->stHead);
    CamOsMutexUnlock(&pstList->stLock);
    CamOsMutexUnlock(&pstList->stStateLock);
    return MI_SUCCESS;
}

MI_U32 MI_DEBUG_UnRegisterMoniter(MI_DEBUG_MoniterCbFunc_t pCb)
{
    MI_DEBUG_MoniterCbList_t *pstList = g_pstMoniterCbList;
    MI_DEBUG_MoniterCbNode_t *pstCbNode;

    if (!pstList)
    {
        return MI_ERR_SYS_FAILED;
    }
    CamOsMutexLock(&pstList->stStateLock);
    pstCbNode = _MI_DEBUG_FindMoniter(pstList, pCb);
    if (pstCbNode)
    {
        CamOsMutexLock(&pstList->stLock);
        CAM_OS_LIST_DEL(&pstCbNode->stNode);
        CamOsMutexUnlock(&pstList->stLock);
        CamOsMemRelease(pstCbNode);
        if (CAM_OS_LIST_EMPTY(&pstList->stHead))
        {
            _MI_DEBUG_StopMoniter(pstList);
        }
    }
    CamOsMutexUnlock(&pstList->stStateLock);
    return MI_SUCCESS;
}

static void _MI_DEBUG_FreeMoniters(MI_DEBUG_MoniterCbList_t *pstList)
{
    MI_DEBUG_MoniterCbNode_t *pstCbNode;

    CamOsMutexLock(&pstList->stStateLock);
    if (!CAM_OS_LIST_EMPTY(&pstList->stHead))
    {
        _MI_DEBUG_StopMoniter(pstList);
    }
    while (!CAM_OS_LIST_EMPTY(&pstList->stHead))
    {
        pstCbNode = CAM_OS_CONTAINER_OF(pstList->stHead.pNext, MI_DEBUG_MoniterCbNode_t, stNode);
        CAM_OS_LIST_DEL(&pstCbNode->stNode);
        CamOsMemRelease(pstCbNode);
    }
    CamOsMutexUnlock(&pstList->stStateLock);
}

static const mi_sys_ModuleDevProcfsOps_t g_stSysOps = {
    .OnDumpDevAttr  = _MI_SYS_Cmd_DumpAllModuleInfo,
    .OnExecCmd      = _MI_SYS_DEBUG_ProcOnExecCmd,
    .OnDbgHalInit   = CmdqProcInit,
    .OnDbgHalDeInit = CmdqProcDeInit,
};

void MI_DEBUG_Sys_Init(void)
{
    MI_DEBUG_MoniterCbList_t *pstList = CamOsMemCalloc(1, sizeof(*pstList));

    MI_DEBUG_RegisterModule(E_MI_MODULE_ID_SYS, "sys", &g_stSysOps, NULL);
    if (!pstList)
    {
        DBG_ERR(2129, "fail to alloc mem\n");
        return;
    }
    CamOsMutexInit(&pstList->stLock);
    CamOsMutexInit(&pstList->stStateLock);
    CamOsConditionInit(&pstList->stCond);
    CAM_OS_INIT_LIST_HEAD(&pstList->stHead);
    g_pstMoniterCbList = pstList;
}

void MI_DEBUG_Sys_DeInit(void)
{
    MI_DEBUG_MoniterCbList_t *pstList = g_pstMoniterCbList;

    MI_SYS_Proc_Debug_UnRegister(E_MI_MODULE_ID_SYS);
    _MI_SYS_DEBUG_StopMiuBist();
    g_pstMoniterCbList = NULL;
    if (pstList)
    {
        _MI_DEBUG_FreeMoniters(pstList);
        CamOsConditionDeinit(&pstList->stCond);
        CamOsMutexDestroy(&pstList->stStateLock);
        CamOsMutexDestroy(&pstList->stLock);
        CamOsMemRelease(pstList);
    }
    CamOsPrintf("mi sys debug deinit success\n");
}
