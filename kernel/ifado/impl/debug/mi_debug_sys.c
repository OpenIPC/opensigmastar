#include <linux/kernel.h>
#include <linux/math64.h>
#include "cam_fs_wrapper.h"
#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "../sys/mi_sys_local.h"
#include "mi_debug.h"
#include "../../interface/include/internal/kernel/mi_print.h"
#include "mi_sys_datatype.h"
#include "../common/hal_common/mhal_common.h"
#include "../sys/hal_common/mhal_cmdq.h"
#include "../../interface/include/sys/mi_sys_internal_rel.h"
#include "../../interface/include/sys/mi_sys_internal.h"
#include "../sys/mi_sys_inferGraph.h"
#include "../sys/mi_sys_buf_mgr.h"
#include "../../interface/include/sys/mi_sys_proc_fs_internal.h"
#include "../sys/mi_sys_chunk.h"
#include "../sys/mi_sys_modparam.h"
#include "../sys/mi_sys_mma_heap.h"
#include "../sys/mi_sys_cmdq.h"
#include "../sys/mi_sys_frc.h"
#include "../../interface/include/sys/mi_sys_impl.h"
#include "../sys/mi_sys_proc.h"
#include "../sys/hal_common/hashtable.h"
#include "../sys/hal_common/hal_cmdq_reg.h"
#include "../sys/hal_common/hal_cmdq_misc.h"
#include "../sys/hal_common/drvcmdq_stat.h"
#include "../sys/mi_sys_mprotect.h"
#include "../sys/mi_sys_common_param.h"
#include "../../interface/include/internal/kernel/mi_common_internal.h"
#include "drv_miu.h"
#include "ms_msys.h"
#include "hal_debug.h"

#define SYS_DEBUG_NAME_LEN       32
#define SYS_DEBUG_FRAME_SIZE     0x1000
#define SYS_DEBUG_MIU_BIST_SIZE  0x100000
#define SYS_DEBUG_MMU_LOG_ENABLE 0x1
#define SYS_DEBUG_MMU_LOG_FREE   0x2
#define SYS_DEBUG_MMU_LOG_ALLOC  0x4
#define SYS_DEBUG_MMU_MOD_MAX    16

extern MI_SYS_ModRefDbgParam_t *g_pstSysModRefDbgParam;

void MI_SYS_ShowAllTask(void);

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
    MI_U32 u32Ref;
    CamOsThread stThread;
    struct CamOsListHead_t stHead;
    CamOsAtomic_t bWakeUp;
    CamOsMutex_t stLock;
    CamOsCondition_t stCond;
    void *pHwTimerHandle;
} MI_DEBUG_MoniterCbList_t;

MI_SYS_Frc_Debug_t g_stDebugFrc;

static MI_DEBUG_MoniterCbList_t *g_pstMoniterCbList;

static MI_PHY g_phyMiuBistAddr;

static MI_U32 g_u32MiuBistSize;

static MI_U32 g_u32AllocBufCnt;

static inline MI_U32 _MI_SYS_DEBUG_ArgToU32(MI_U8 *pu8Arg)
{
    return CamOsStrtoul((char *)pu8Arg, NULL, 10);
}

static inline MI_BOOL _MI_SYS_DEBUG_ArgIs(MI_U8 *pu8Arg, const char *szName)
{
    return CamOsMemcmp(pu8Arg, szName, CamOsStrlen(szName)) == 0;
}

static inline void _MI_SYS_DEBUG_CopyArg(MI_U8 *pu8Dst, MI_U8 *pu8Arg)
{
    CamOsStrncpy((char *)pu8Dst, (char *)pu8Arg, CamOsStrlen((char *)pu8Arg) + 1);
}

static inline MI_SYS_ModDev_t *_MI_SYS_DEBUG_NodeToModDev(struct CamOsListHead_t *pstNode)
{
    return CAM_OS_CONTAINER_OF(pstNode, MI_SYS_ModDev_t, listModDev);
}

static MI_SYS_ModDev_t *_MI_SYS_DEBUG_GetModDevInfoById(MI_ModuleId_e eModId, MI_U8 u8DevId)
{
    struct CamOsListHead_t *pstNode;
    MI_SYS_ModDev_t *pstModDev;

    CamOsRwsemDownRead(&g_pstSysModRefDbgParam->g_miSysGlobalDevListRwSemlock);
    CAM_OS_LIST_FOR_EACH(pstNode, &g_pstSysModRefDbgParam->g_miSysGlobalDevList)
    {
        pstModDev = _MI_SYS_DEBUG_NodeToModDev(pstNode);
        if (!pstModDev)
            continue;
        MI_BUG_ON(199, pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
        if (pstModDev->eModuleId == eModId && pstModDev->u8DevId == u8DevId)
        {
            CamOsRwsemUpRead(&g_pstSysModRefDbgParam->g_miSysGlobalDevListRwSemlock);
            return pstModDev;
        }
    }
    CamOsRwsemUpRead(&g_pstSysModRefDbgParam->g_miSysGlobalDevListRwSemlock);
    return NULL;
}

static MI_S32 _MI_SYS_Cmd_SetBufAlign(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_ModuleId_e eModId;
    MI_U32 u32DevId, u32ChnId, u32PassId, u32PortId;
    MI_U8 bInput;
    MI_U16 u16BufHAlign, u16BufVAlign;
    MI_SYS_ModDev_t *pstModDev;
    MI_SYS_ChnPass_t *pstChnPass;
    MI_SYS_FrameBufExtraConfig_t *pstBufExtra;

    if (argc < 9)
        goto usage;
    eModId = _MI_SYS_DEBUG_ArgToU32(argv[1]);
    u32DevId = _MI_SYS_DEBUG_ArgToU32(argv[2]);
    u32ChnId = _MI_SYS_DEBUG_ArgToU32(argv[3]);
    u32PassId = _MI_SYS_DEBUG_ArgToU32(argv[4]);
    u32PortId = _MI_SYS_DEBUG_ArgToU32(argv[5]);
    bInput = _MI_SYS_DEBUG_ArgToU32(argv[6]);
    u16BufHAlign = _MI_SYS_DEBUG_ArgToU32(argv[7]);
    u16BufVAlign = _MI_SYS_DEBUG_ArgToU32(argv[8]);

    if (eModId >= E_MI_MODULE_ID_MAX)
        goto usage;
    pstModDev = _MI_SYS_DEBUG_GetModDevInfoById(eModId, u32DevId);
    if (!pstModDev || u32ChnId >= pstModDev->u16DevChnNum || u32PassId >= pstModDev->u8DevPassNum)
        goto usage;
    pstChnPass = &pstModDev->astDevChn[u32ChnId].astChnPass[u32PassId];
    if (bInput)
    {
        if (u32PortId >= pstChnPass->u8InputPortNum)
            goto usage;
        pstBufExtra = &pstChnPass->pstInputPorts[u32PortId].stInputBufExtraConf;
    }
    else
    {
        if (u32PortId >= pstChnPass->u8OutputPortNum)
            goto usage;
        pstBufExtra = &pstChnPass->pstOutputPorts[u32PortId].stOutputBufExtraRequirements;
    }
    pstBufExtra->u16BufHAlignment = u16BufHAlign;
    pstBufExtra->u16BufVAlignment = u16BufVAlign;
    handle.OnPrintOut(handle, "Success! BufExtraCfg:\n [BufHalignment = %d, BufValignment = %d\n", u16BufHAlign, u16BufVAlign);
    return MI_SUCCESS;

usage:
    handle.OnPrintOut(handle, "\n Parameter Error! \n Set Buf Alignment:echo set_buf_align [Modid] [Devid] [Chnid] [PassId] [Portid] [in/out]\n [BufHalignment] [BufValignment] > /proc/mi_modules/mi_sys0\n");
    return MI_ERR_SYS_ILLEGAL_PARAM;
}

MI_SYS_InputPort_t *_MI_SYS_Cmd_GetInputPortFromArg(MI_U8 argc, MI_U8 **argv, MI_SYS_ChnPort_t *pstChnPort, MI_BOOL onlyGetChnPort)
{
    MI_SYS_ChnPort_t stChnPort = {0};
    MI_U32 u32PassId;
    MI_SYS_ModDev_t *pstModDev;
    MI_SYS_InputPort_t *pstInputPort = NULL;

    if (argc < 5)
    {
        DBG_ERR(391, "input parameters are wrong!\ncat\'t get inputPort\n");
        return NULL;
    }
    stChnPort.u32PortId = _MI_SYS_DEBUG_ArgToU32(argv[argc]);
    u32PassId = _MI_SYS_DEBUG_ArgToU32(argv[argc - 1]);
    stChnPort.u32ChnId = _MI_SYS_DEBUG_ArgToU32(argv[argc - 2]);
    stChnPort.u32DevId = _MI_SYS_DEBUG_ArgToU32(argv[argc - 3]);
    stChnPort.eModId = _MI_SYS_DEBUG_ArgToU32(argv[argc - 4]);
    if (pstChnPort)
        CamOsMemcpy(pstChnPort, &stChnPort, sizeof(stChnPort));
    if (onlyGetChnPort)
        return NULL;

    pstModDev = _MI_SYS_DEBUG_GetModDevInfoById(stChnPort.eModId, stChnPort.u32DevId);
    if (pstModDev)
        pstInputPort = &pstModDev->astDevChn[stChnPort.u32ChnId].astChnPass[u32PassId].pstInputPorts[stChnPort.u32PortId];
    if (!pstInputPort || pstInputPort->u32MagicNumber != __MI_SYS_INPUTPORT_MAGIC_NUM__)
        DBG_ERR(418, "InputPort(%d %d %d %d) not exits\n", stChnPort.eModId, stChnPort.u32DevId, stChnPort.u32ChnId, stChnPort.u32PortId);
    return pstInputPort;
}

static MI_S32 _MI_SYS_Cmd_FrameRateEnableFrc(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    g_stDebugFrc.eModId = -1;
    g_stDebugFrc.u8DevId = 0xff;
    g_stDebugFrc.u8PassId = 0xff;
    g_stDebugFrc.u16ChnId = 0xffff;
    g_stDebugFrc.u8PortId = 0xff;
    g_stDebugFrc.u32BufType = -1;

    if (argc < 2 || argc > 8)
    {
        handle.OnPrintOut(handle, "input parameters are wrong!\nSwitch enable debug FRC:echo debug_frc on [Modid] [Devid] [Chnid] [Passid] [Portid] \"in/out\" > /proc/mi_modules/mi_sys0 \nSwitch disable debug FRC:echo debug_frc \"off\" > /proc/mi_modules/mi_sys0 \n");
        return MI_SUCCESS;
    }

    for (; argc; argc--)
    {
        switch (argc)
        {
            case 8:
                if (_MI_SYS_DEBUG_ArgIs(argv[7], "in"))
                    g_stDebugFrc.u32BufType = 0;
                else if (_MI_SYS_DEBUG_ArgIs(argv[7], "out"))
                    g_stDebugFrc.u32BufType = 1;
                else
                    g_stDebugFrc.u32BufType = -1;
                break;
            case 7:
                g_stDebugFrc.u8PortId = _MI_SYS_DEBUG_ArgToU32(argv[6]);
                break;
            case 6:
                g_stDebugFrc.u8PassId = _MI_SYS_DEBUG_ArgToU32(argv[5]);
                break;
            case 5:
                g_stDebugFrc.u16ChnId = _MI_SYS_DEBUG_ArgToU32(argv[4]);
                break;
            case 4:
                g_stDebugFrc.u8DevId = _MI_SYS_DEBUG_ArgToU32(argv[3]);
                break;
            case 3:
                g_stDebugFrc.eModId = _MI_SYS_DEBUG_ArgToU32(argv[2]);
                break;
            case 2:
                if (_MI_SYS_DEBUG_ArgIs(argv[1], "off"))
                {
                    g_stDebugFrc.bEnableDebugFRC = FALSE;
                    handle.OnPrintOut(handle, "Switch disbable debug FRC\n");
                }
                else if (_MI_SYS_DEBUG_ArgIs(argv[1], "on"))
                {
                    g_stDebugFrc.bEnableDebugFRC = TRUE;
                    handle.OnPrintOut(handle, "Switch enable debug FRC, Modid:%d, Dev:%d, Chn:%d, Pass:%d, Port:%d, BufType:%d\n", g_stDebugFrc.eModId, g_stDebugFrc.u8DevId, g_stDebugFrc.u16ChnId, g_stDebugFrc.u8PassId, g_stDebugFrc.u8PortId, g_stDebugFrc.u32BufType);
                }
                break;
            default:
                break;
        }
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_SYS_DEBUG_SwitchInputPortFrc(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 argc, MI_U8 **argv)
{
    MI_SYS_ChnPort_t stChnPort = {0};
    MI_SYS_InputPort_t *pstInputPort;

    pstInputPort = _MI_SYS_Cmd_GetInputPortFromArg(argc - 1, argv, &stChnPort, FALSE);
    if (!pstInputPort || argc != 7)
    {
        handle.OnPrintOut(handle, "input parameters are wrong!\nSwitch disable/enable inputPort Src FRC:echo debug_frc \"disable/enable\"  [Modid] [Devid] [Chnid] [Passid] [Portid]  > /proc/mi_modules/mi_sys0 \n");
        return MI_SUCCESS;
    }
    if (_MI_SYS_DEBUG_ArgIs(argv[1], "enable"))
    {
        pstInputPort->bDisableFrc = FALSE;
        handle.OnPrintOut(handle, "enable inputPort Src FRC\n");
    }
    else
    {
        pstInputPort->bDisableFrc = TRUE;
        handle.OnPrintOut(handle, "disable inputPort Src FRC, Modid:%d, Dev:%d, Chn:%d, Port:%d\n", stChnPort.eModId, stChnPort.u32DevId, stChnPort.u32ChnId, stChnPort.u32PortId);
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_SYS_DEBUG_SetFrcAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 argc, MI_U8 **argv)
{
    MI_SYS_ChnPort_t stChnPort = {0};
    MI_SYS_ChnPortFrcAttr_t stFrcAttr = {0};
    MI_S32 s32Ret;

    _MI_SYS_Cmd_GetInputPortFromArg(argc - 5, argv, &stChnPort, TRUE);
    if (argc != 12)
    {
        handle.OnPrintOut(handle, "input parameters are wrong!\nSet inputPort/outputPort FRC Attr:echo debug_frc attr \"in/out\" [Modid] [Devid] [Chnid] [Passid] [Portid] [eType] [eStrategy] [u32SrcFrameRate] [u32DstFrameRate] > /proc/mi_modules/mi_sys0 \n");
        return MI_SUCCESS;
    }
    stFrcAttr.eType = _MI_SYS_DEBUG_ArgToU32(argv[8]);
    stFrcAttr.eStrategy = _MI_SYS_DEBUG_ArgToU32(argv[9]);
    stFrcAttr.u32SrcFrameRate = _MI_SYS_DEBUG_ArgToU32(argv[10]);
    stFrcAttr.u32DstFrameRate = _MI_SYS_DEBUG_ArgToU32(argv[11]);
    if (_MI_SYS_DEBUG_ArgIs(argv[2], "in"))
        s32Ret = g_pstSysModRefDbgParam->MI_SYS_Debug_SetInputPortFrc(&stChnPort, &stFrcAttr);
    else
        s32Ret = g_pstSysModRefDbgParam->MI_SYS_Debug_SetChnOutputPortUserFrc(&stChnPort, &stFrcAttr);
    handle.OnPrintOut(handle, "set %sputPort FRC, Modid:%d, Dev:%d, Chn:%d, Port:%d, eType:%d, eStrategy:%d, u32SrcFrameRate:%d, u32DstFrameRate:%d %s\n", argv[2], stChnPort.eModId, stChnPort.u32DevId, stChnPort.u32ChnId, stChnPort.u32PortId, stFrcAttr.eType, stFrcAttr.eStrategy, stFrcAttr.u32SrcFrameRate, stFrcAttr.u32DstFrameRate, s32Ret ? "fail" : "success");
    return s32Ret;
}

MI_S32 _MI_SYS_Cmd_DebugFrc(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    if (_MI_SYS_DEBUG_ArgIs(argv[1], "disable") || _MI_SYS_DEBUG_ArgIs(argv[1], "enable"))
        return _MI_SYS_DEBUG_SwitchInputPortFrc(handle, argc, argv);
    if (_MI_SYS_DEBUG_ArgIs(argv[1], "attr"))
        return _MI_SYS_DEBUG_SetFrcAttr(handle, argc, argv);
    return _MI_SYS_Cmd_FrameRateEnableFrc(handle, u8DevId, argc, argv, pUsrData);
}

static MI_S32 _MI_SYS_Cmd_ProcShowThreads(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    if (argc != 1)
    {
        handle.OnPrintOut(handle, "input parameters are wrong!\nShow thread info:echo show_threads > /proc/mi_modules/mi_sys/mi_sys0\n");
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    MI_SYS_ShowAllTask();
    return MI_SUCCESS;
}

static MI_S32 _MI_SYS_Cmd_MaskLocalIrq(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_U32 u32DelayUs;
    CamOsSpinlock_t stLock;
    CamOsTimespec_t stStart, stNow;

    if (argc < 2)
    {
        handle.OnPrintOut(handle, "input parameters are wrong!\nEx:echo mask_local_irq [DelayTimeUs] > /proc/mi_modules/mi_sys/mi_sys0\n");
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    u32DelayUs = _MI_SYS_DEBUG_ArgToU32(argv[1]);
    CamOsSpinInit(&stLock);
    CamOsGetMonotonicTime(&stStart);
    CamOsSpinLockIrqSave(&stLock);
    do
        CamOsGetMonotonicTime(&stNow);
    while ((MI_U32)((MI_S32)(stNow.nSec - stStart.nSec) * 1000000 + (MI_S32)div64_s64(stNow.nNanoSec, 1000) - (MI_S32)div64_s64(stStart.nNanoSec, 1000)) <= u32DelayUs);
    CamOsSpinUnlockIrqRestore(&stLock);
    return MI_SUCCESS;
}

static MI_S32 _MI_SYS_Cmd_SramInfo(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    struct CamOsListHead_t *pstNode;
    MI_SYS_ModDev_t *pstModDev;
    MI_SYS_DevRamInfo_t *pstRam;
    char szModName[24];

    CamOsRwsemDownRead(&g_pstSysModRefDbgParam->g_miSysGlobalDevListRwSemlock);
    handle.OnPrintOut(handle, "Dump Sram Info:\n");
    handle.OnPrintOut(handle, "%9s%8s%14s%11s%8s%13s%13s\n", "Module", "DevId", "phyRamAddr", "SramSize", "eRam", "SramStatus", "IsAllocDev");
    CAM_OS_LIST_FOR_EACH(pstNode, &g_pstSysModRefDbgParam->g_miSysGlobalDevList)
    {
        pstModDev = _MI_SYS_DEBUG_NodeToModDev(pstNode);
        MI_BUG_ON(591, !pstModDev);
        pstRam = &pstModDev->stDevRamInfo;
        if (pstRam->phyRamAddr == (MI_PHY)-1)
            continue;
        CamOsMemset(szModName, 0, sizeof(szModName));
        MI_COMMON_ModuleIdToPrefixName(pstModDev->eModuleId, szModName);
        handle.OnPrintOut(handle, "%9s%8d%14llx%11x", szModName, pstModDev->u8DevId, pstRam->phyRamAddr, pstRam->u32RamSize);
        handle.OnPrintOut(handle, "%8d%13d%13d\n", pstRam->eRam, pstRam->eRamStatus, pstRam->bIsAllocDev);
    }
    handle.OnPrintOut(handle, "Dump Use PreDevSram Info:\n");
    handle.OnPrintOut(handle, "%9s%8s%14s%11s%8s%13s\n", "Module", "DevId", "phyRamAddr", "SramSize", "eRam", "SramStatus");
    CAM_OS_LIST_FOR_EACH(pstNode, &g_pstSysModRefDbgParam->g_miSysGlobalDevList)
    {
        pstModDev = _MI_SYS_DEBUG_NodeToModDev(pstNode);
        MI_BUG_ON(610, !pstModDev);
        pstRam = &pstModDev->stDevRamInfo;
        if (pstRam->stUsePreDevRaminfo.phyRamAddr == (MI_PHY)-1)
            continue;
        CamOsMemset(szModName, 0, sizeof(szModName));
        MI_COMMON_ModuleIdToPrefixName(pstModDev->eModuleId, szModName);
        handle.OnPrintOut(handle, "%9s%8d%14llx%11x", szModName, pstModDev->u8DevId, pstRam->stUsePreDevRaminfo.phyRamAddr, pstRam->stUsePreDevRaminfo.u32RamSize);
        handle.OnPrintOut(handle, "%8d%13d\n", pstRam->stUsePreDevRaminfo.eRam, pstRam->stUsePreDevRaminfo.eRamStatus);
    }
    CamOsRwsemUpRead(&g_pstSysModRefDbgParam->g_miSysGlobalDevListRwSemlock);
    return MI_SUCCESS;
}

static MI_S32 _MI_SYS_Cmd_SetOuputPortDepth(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_U8 u8ModId = E_MI_MODULE_ID_MAX;
    MI_U32 u32DevId = 0, u32ChnId = 0, u32PassId = 0, u32PortId = 0;
    MI_U32 u32UserFrameDepth = 0, u32BufQueueDepth = 0;
    MI_SYS_ModDev_t *pstModDev;
    MI_SYS_ChnPass_t *pstChnPass;

    if (argc < 8)
        goto usage;
    u8ModId = _MI_SYS_DEBUG_ArgToU32(argv[1]);
    u32DevId = _MI_SYS_DEBUG_ArgToU32(argv[2]);
    u32ChnId = _MI_SYS_DEBUG_ArgToU32(argv[3]);
    u32PassId = _MI_SYS_DEBUG_ArgToU32(argv[4]);
    u32PortId = _MI_SYS_DEBUG_ArgToU32(argv[5]);
    u32UserFrameDepth = _MI_SYS_DEBUG_ArgToU32(argv[6]);
    u32BufQueueDepth = _MI_SYS_DEBUG_ArgToU32(argv[7]);

    if (u8ModId >= E_MI_MODULE_ID_MAX)
        goto usage;
    pstModDev = _MI_SYS_DEBUG_GetModDevInfoById(u8ModId, u32DevId);
    if (!pstModDev || u32ChnId >= pstModDev->u16DevChnNum || u32PassId >= pstModDev->u8DevPassNum)
        goto usage;
    pstChnPass = &pstModDev->astDevChn[u32ChnId].astChnPass[u32PassId];
    if (u32PortId >= pstChnPass->u8OutputPortNum)
        goto usage;
    pstChnPass->pstOutputPorts[u32PortId].u8UsrFifoCount = u32UserFrameDepth;
    pstChnPass->pstOutputPorts[u32PortId].u8OutputPortBufCntQuota = u32BufQueueDepth;
    return MI_SUCCESS;

usage:
    handle.OnPrintOut(handle, "input parameters are wrong!\narg[1] = %d ,arg[2] = %d , arg[3] = %d , arg[4] = %d , arg[5] = %d , arg[6] = %d , arg[7] = %d \nEx:echo set_ouputport_depth [Modid] [Devid] [Chnid] [Passid] [Portid] u32UserFrameDepth u32BufQueueDepth > /proc/mi_modules/mi_sys/mi_sys0 \n", u8ModId, u32DevId, u32ChnId, u32PassId, u32PortId, u32UserFrameDepth, u32BufQueueDepth);
    return MI_ERR_SYS_ILLEGAL_PARAM;
}

static MI_S32 _MI_SYS_Cmd_SetModuleDevWorkThreadPriority(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_U8 u8ModId = E_MI_MODULE_ID_MAX;
    MI_U32 u32DevId = 0;
    MI_U32 u32Priority = 0;
    MI_SYS_ModDev_t *pstModDev;
    MI_SYS_DevPass_t *pstDevPass;
    MI_S32 i;

    if (argc < 4)
        goto usage;
    u8ModId = _MI_SYS_DEBUG_ArgToU32(argv[1]);
    u32DevId = _MI_SYS_DEBUG_ArgToU32(argv[2]);
    u32Priority = _MI_SYS_DEBUG_ArgToU32(argv[3]);

    if (u8ModId >= E_MI_MODULE_ID_MAX)
        goto usage;
    if (u8ModId == E_MI_MODULE_ID_SYS)
    {
        CamOsThreadChangePriorityByPid(u32DevId, u32Priority);
        return MI_SUCCESS;
    }
    pstModDev = _MI_SYS_DEBUG_GetModDevInfoById(u8ModId, u32DevId);
    if (!pstModDev)
        goto usage;
    if (u32Priority >= 100)
        u32Priority = 100;
    for (i = 0; i < pstModDev->u8DevPassNum; i++)
    {
        pstDevPass = &pstModDev->pstDevPasses[i];
        if (pstDevPass->main_worker_thread_handle)
            CamOsThreadChangePriority(pstDevPass->main_worker_thread_handle, u32Priority);
        pstDevPass = &pstModDev->pstDevPasses[i];
        if (pstDevPass->async_output_thread_handle)
            CamOsThreadChangePriority(pstDevPass->async_output_thread_handle, u32Priority);
    }
    return MI_SUCCESS;

usage:
    handle.OnPrintOut(handle, "input parameters are wrong!\narg[1] = %d ,arg[2] = %d , arg[3] = %d \nEx :echo set_thread_priority [Modid] [Devid] [u32Priority] > /proc/mi_modules/mi_sys/mi_sys0 \n", u8ModId, u32DevId, u32Priority);
    return MI_ERR_SYS_ILLEGAL_PARAM;
}

static MI_U64 _MI_SYS_DEBUG_ParseModuleMask(MI_U8 *pu8List)
{
    char *szList = (char *)pu8List;
    char *szItem;
    char *szEnd = NULL;
    MI_U64 u64Mask = 0;
    MI_U64 u64ModId;
    MI_S32 i;

    for (i = 0; i < SYS_DEBUG_MMU_MOD_MAX; i++)
    {
        szItem = CamOsStrsep(&szList, ",");
        if (!szItem)
            break;
        u64ModId = CamOsStrtoul(szItem, &szEnd, 0);
        CamOsPrintf("index: %d module_id :%llu\n", i, u64ModId);
        if (u64ModId < E_MI_MODULE_ID_MAX)
            u64Mask |= 1ULL << u64ModId;
    }
    return u64Mask;
}

static MI_S32 _MI_SYS_Cmd_DebugMmu(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_U32 u32Flag = 0;

    if (argc < 3)
    {
        handle.OnPrintOut(handle, "input parameters are wrong!\nEx :echo debug_mmu debug_log [enable/disable] [enable/disable free] [enable/disable alloc] [module id list] > /proc/mi_modules/mi_sys/mi_sys0\n");
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    if (CamOsStrncmp((char *)argv[1], "debug_log", sizeof("debug_log")))
        return MI_SUCCESS;

    if (CamOsStrtoul((char *)argv[2], NULL, 0))
        u32Flag = SYS_DEBUG_MMU_LOG_ENABLE | SYS_DEBUG_MMU_LOG_FREE | SYS_DEBUG_MMU_LOG_ALLOC;
    g_pstSysModRefDbgParam->g_u64ModulePrintLog = u32Flag ? 0xffffffff : 0;
    if (u32Flag)
    {
        if (argc > 3 && !CamOsStrtoul((char *)argv[3], NULL, 0))
            u32Flag &= ~SYS_DEBUG_MMU_LOG_FREE;
        if (argc > 4 && !CamOsStrtoul((char *)argv[4], NULL, 0))
            u32Flag &= ~SYS_DEBUG_MMU_LOG_ALLOC;
        if (argc > 5)
            g_pstSysModRefDbgParam->g_u64ModulePrintLog = _MI_SYS_DEBUG_ParseModuleMask(argv[5]);
    }
    CamOsAtomicSet(&g_pstSysModRefDbgParam->g_atomMmuPrintLog, u32Flag);
    return MI_SUCCESS;
}

static inline MI_BOOL _MI_SYS_DEBUG_IsChunkNamed(MI_SYS_Chunk_Info_t *pstChunk, char *bufName)
{
    return pstChunk->used && CamOsStrncmp(pstChunk->buf_name, bufName, CamOsStrlen(bufName) + 1) == 0;
}

static void _MI_SYS_DEBUG_DropPoolBufHandle(MI_SYS_DevChnPrivateMMAHeap_t *pstHeap, MI_PHY phyAddr)
{
    struct CamOsListHead_t *pstNode, *pstNext;
    MI_SYS_BufHandleIdrData_t *pstHandleData;

    CAM_OS_LIST_FOR_EACH_SAFE(pstNode, pstNext, &pstHeap->list_of_alloc_buffinfo)
    {
        pstHandleData = CAM_OS_CONTAINER_OF(pstNode, MI_SYS_BufHandleIdrData_t, list);
        if (pstHandleData->eBufType == E_MI_SYS_IDR_BUF_TYPE_USER_PRIVATE_POOL_ALLOC && pstHandleData->phyAddr == phyAddr)
        {
            CAM_OS_LIST_DEL(&pstHandleData->list);
            CamOsMemCacheFree(&g_pstSysModRefDbgParam->g_miSysBufhandledataCachep, pstHandleData);
            break;
        }
    }
}

static MI_S32 _FreeFromChunkMgr(MI_SYS_Chunk_Mgr_t *pst_chunk_mgr, char *bufName, MI_BOOL bDevChnPool)
{
    MI_SYS_Chunk_Info_t *pstChunk;

    if (bDevChnPool)
    {
        for (pstChunk = pst_chunk_mgr->chunks; pstChunk; pstChunk = pstChunk->next)
        {
            MI_SYS_DevChnPrivateMMAHeap_t *pstHeap = CAM_OS_CONTAINER_OF(pst_chunk_mgr, MI_SYS_DevChnPrivateMMAHeap_t, privheap_chunk_mgr);
            MI_PHY phyAddr;

            if (!_MI_SYS_DEBUG_IsChunkNamed(pstChunk, bufName))
                continue;
            phyAddr = pstHeap->u64DevPrivHeapBasePA + pstChunk->offset;
            _MI_SYS_DEBUG_DropPoolBufHandle(pstHeap, phyAddr);
            g_pstSysModRefDbgParam->MI_SYS_Debug_Chunk_Free(pst_chunk_mgr, phyAddr - pstHeap->u64DevPrivHeapBasePA);
        }
    }
    else
    {
        for (pstChunk = pst_chunk_mgr->chunks; pstChunk; pstChunk = pstChunk->next)
        {
            MI_SYS_Mma_Allocator_t *pstAllocator = CAM_OS_CONTAINER_OF(pst_chunk_mgr, MI_SYS_Mma_Allocator_t, chunk_mgr);
            MI_PHY phyAddr;

            if (!_MI_SYS_DEBUG_IsChunkNamed(pstChunk, bufName))
                continue;
            phyAddr = CamOsMemPhysToMiu(pstAllocator->heap_base_cpu_bus_addr + pstChunk->offset);
            DBG_INFO(859, "ready to free:phyAddr = 0x%llx, chunk->offset = 0x%lx.\n", phyAddr, pstChunk->offset);
            g_mi_sys_internal_apis.mi_sys_MMA_Free(phyAddr);
            DBG_ENTER(861, "");
        }
    }
    return MI_SUCCESS;
}

static MI_S32 _FreeFromAllocator(MI_SYS_Mma_Allocator_t *pst_mma_allocator, char *bufName)
{
    struct CamOsListHead_t *pstNode;
    MI_SYS_Chunk_Mgr_t *pstChildMgr;

    DBG_INFO(906, "heap_name:%s.\n", pst_mma_allocator->heap_name);
    _FreeFromChunkMgr(&pst_mma_allocator->chunk_mgr, bufName, FALSE);
    CAM_OS_LIST_FOR_EACH(pstNode, &pst_mma_allocator->chunk_mgr.children_list)
    {
        pstChildMgr = CAM_OS_CONTAINER_OF(pstNode, MI_SYS_Chunk_Mgr_t, children_list);
        MI_BUG_ON(911, pstChildMgr->magic != __MI_SYS_CHUNK_MAGIC_NUM__);
        MI_BUG_ON(912, !pstChildMgr->length);
        _FreeFromChunkMgr(pstChildMgr, bufName, TRUE);
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_SYS_Cmd_FreeBufFromMma(char *bufName, long unsigned int offset)
{
    struct CamOsListHead_t *pstNode, *pstNext, *pstChild;
    MI_SYS_Mma_Allocator_t *pstAllocator;

    CamOsTsemDown(&g_pstSysModRefDbgParam->g_mmaListSemlock);
    DBG_INFO(924, "free buf[%s].\n", bufName);
    CAM_OS_LIST_FOR_EACH_SAFE(pstNode, pstNext, g_pstSysModRefDbgParam->p_stmmaHeapList)
    {
        pstAllocator = CAM_OS_CONTAINER_OF(pstNode, MI_SYS_Mma_Allocator_t, list);
        MI_BUG_ON(928, !pstAllocator);
        DBG_INFO(929, "%s %d, %s\n", __FUNCTION__, 929, pstAllocator->heap_name);
        _FreeFromAllocator(pstAllocator, bufName);
        CAM_OS_LIST_FOR_EACH(pstChild, &pstAllocator->children_list)
            _FreeFromAllocator(CAM_OS_CONTAINER_OF(pstChild, MI_SYS_Mma_Allocator_t, list), bufName);
    }
    CamOsTsemUp(&g_pstSysModRefDbgParam->g_mmaListSemlock);
    return MI_SUCCESS;
}

static MI_S32 _MI_SYS_Cmd_FreeBuf(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    unsigned long offset = 0;

    if (argc != 2 && argc != 3)
    {
        handle.OnPrintOut(handle, "input parameters are wrong!\nargc : %d\nEx :\n1. echo free_buf CmdBuf@0 > /proc/mi_modules/mi_sys/mi_sys0 \n2. echo echo free_buf CmdBuf@0  0x341000 > /proc/mi_modules/mi_sys/mi_sys0\n", argc);
        return MI_SUCCESS;
    }
    if (argc == 3)
    {
        offset = CamOsStrtoul((char *)argv[2], NULL, 0);
        DBG_INFO(962, "offset:0x%lx.\n", offset);
    }
    return _MI_SYS_Cmd_FreeBufFromMma((char *)argv[1], offset);
}

static MI_U32 _AllocSzie_Change(MI_U32 u32AllocSize, char c)
{
    if (c == 'k' || c == 'K')
        return u32AllocSize << 10;
    if (c == 'm' || c == 'M')
        return u32AllocSize << 20;
    return u32AllocSize;
}

static inline MI_U32 _MI_SYS_DEBUG_ArgToSize(MI_U8 *pu8Arg)
{
    char *szEnd = NULL;
    MI_U32 u32Size = CamOsStrtoul((char *)pu8Arg, &szEnd, 0);

    return _AllocSzie_Change(u32Size, *szEnd);
}

static MI_S32 _MI_SYS_Mma_PrivateDevChnHeapAlloc2(MI_ModuleId_e eModule, MI_U8 u8DevId, MI_S32 s32ChnId, MI_U8 *u8MmaName, MI_U8 *u8BufName, MI_U32 u32blkSize, MI_PHY *phyAddr, MI_SYS_AllocInfo_t *pstAllocInfo)
{
    MI_SYS_ModDev_t *pstModDev = _MI_SYS_DEBUG_GetModDevInfoById(eModule, u8DevId);

    if (!pstModDev)
    {
        DBG_ERR(1002, "The pstModDev is NULL!!!\n");
        return MI_ERR_SYS_UNEXIST;
    }
    MI_BUG_ON(1005, pstModDev->u32MagicNumber != __MI_SYS_MAGIC_NUM__);
    return g_mi_sys_internal_apis.mi_sys_PrivateDevChnHeapAlloc2(pstModDev, s32ChnId, u8MmaName, u8BufName, u32blkSize, phyAddr, pstAllocInfo);
}

static MI_S32 _MI_SYS_Cmd_AllocBuf(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_U8 au8BufName[SYS_DEBUG_NAME_LEN] = {0};
    MI_U8 au8MmaName[SYS_DEBUG_NAME_LEN] = {0};
    MI_PHY phyAddr = 0;
    char *szEnd = NULL;
    MI_SYS_AllocInfo_t stAllocInfo;
    MI_U32 u32AllocSize;
    MI_S32 s32Ret;

    CamOsMemset(&stAllocInfo, 0, sizeof(stAllocInfo));
    stAllocInfo.u32Align = 0x1000;
    switch (argc)
    {
        case 2:
            u32AllocSize = CamOsStrtoul((char *)argv[1], &szEnd, 0);
            u32AllocSize = _AllocSzie_Change(u32AllocSize, *szEnd);
            DBG_INFO(1037, "u32AllocSize = 0x%lx, endptr[0] = %d.\n", (unsigned long)u32AllocSize, *szEnd);
            CamOsSprintf((char *)au8BufName, "%s%d", "DebugBuf_", g_u32AllocBufCnt);
            s32Ret = g_mi_sys_internal_apis.mi_sys_MMA_Alloc(NULL, au8BufName, u32AllocSize, &phyAddr);
            if (s32Ret)
                handle.OnPrintOut(handle, "buf alloc error:%lx.\n", (unsigned long)s32Ret);
            else
                g_u32AllocBufCnt++;
            return s32Ret;
        case 3:
            if (CamOsStrlen((char *)argv[1]) > SYS_DEBUG_NAME_LEN)
                return MI_SUCCESS;
            _MI_SYS_DEBUG_CopyArg(au8BufName, argv[1]);
            u32AllocSize = _MI_SYS_DEBUG_ArgToSize(argv[2]);
            s32Ret = g_mi_sys_internal_apis.mi_sys_MMA_Alloc(NULL, au8BufName, u32AllocSize, &phyAddr);
            if (s32Ret)
                handle.OnPrintOut(handle, "buf alloc error:%lx.\n", (unsigned long)s32Ret);
            return s32Ret;
        case 4:
            if (CamOsStrlen((char *)argv[1]) > SYS_DEBUG_NAME_LEN || CamOsStrlen((char *)argv[2]) > SYS_DEBUG_NAME_LEN)
                return MI_SUCCESS;
            _MI_SYS_DEBUG_CopyArg(au8MmaName, argv[1]);
            _MI_SYS_DEBUG_CopyArg(au8BufName, argv[2]);
            u32AllocSize = _MI_SYS_DEBUG_ArgToSize(argv[3]);
            s32Ret = _MI_SYS_Mma_PrivateDevChnHeapAlloc2(E_MI_MODULE_ID_SYS, 0, 0, au8MmaName, au8BufName, u32AllocSize, &phyAddr, &stAllocInfo);
            if (s32Ret)
                handle.OnPrintOut(handle, "buf alloc error:%d.\n", s32Ret);
            return s32Ret;
        default:
            handle.OnPrintOut(handle, "input parameters are wrong!\nargc : %d\nEx :\n1. echo alloc_buf 1024 > /proc/mi_modules/mi_sys/mi_sys0 \n2. echo alloc_buf CmdBuf@0 1024 > /proc/mi_modules/mi_sys/mi_sys0\n3. echo alloc_buf mma_heap_name0 CmdBuf@0 1024 > /proc/mi_modules/mi_sys/mi_sys0\n", argc);
            return MI_SUCCESS;
    }
}

static MI_S32 _MI_SYS_Cmd_PrivateDevChnHeapAlloc(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_PHY phyAddr = 0;
    char *szEnd = NULL;
    MI_U8 au8BufName[SYS_DEBUG_NAME_LEN] = {0};
    MI_U8 au8MmaName[SYS_DEBUG_NAME_LEN] = {0};
    MI_SYS_AllocInfo_t stAllocInfo;
    MI_ModuleId_e eModId;
    MI_U8 u8Dev;
    MI_S16 s16ChnId;
    MI_U32 u32AllocSize;

    if (argc != 7)
        return E_MI_ERR_FAILED;
    eModId = CamOsStrtoul((char *)argv[1], &szEnd, 0);
    u8Dev = CamOsStrtoul((char *)argv[2], &szEnd, 0);
    s16ChnId = CamOsStrtoul((char *)argv[3], &szEnd, 0);
    if (CamOsStrncmp((char *)argv[4], "NULL", sizeof("NULL")) && CamOsStrlen((char *)argv[4]) < SYS_DEBUG_NAME_LEN)
        _MI_SYS_DEBUG_CopyArg(au8MmaName, argv[4]);
    if (CamOsStrlen((char *)argv[5]) > SYS_DEBUG_NAME_LEN)
        return E_MI_ERR_FAILED;
    _MI_SYS_DEBUG_CopyArg(au8BufName, argv[5]);
    u32AllocSize = CamOsStrtoul((char *)argv[6], &szEnd, 0);
    u32AllocSize = _AllocSzie_Change(u32AllocSize, *szEnd);
    CamOsMemset(&stAllocInfo, 0, sizeof(stAllocInfo));
    stAllocInfo.u32Align = 0x1000;
    DBG_INFO(1132, "eModuleId: %d, u8Devid: %d, s16ChnId:%d, phyAddr:0x%llx\n", eModId, u8Dev, s16ChnId, phyAddr);
    DBG_INFO(1133, "MMAHeapName: %s, BufName: %s, u32AllocSize:%d.\n", au8MmaName, au8BufName, u32AllocSize);
    return _MI_SYS_Mma_PrivateDevChnHeapAlloc2(eModId, u8Dev, s16ChnId, au8MmaName[0] ? au8MmaName : NULL, au8BufName, u32AllocSize, &phyAddr, &stAllocInfo);
}

static MI_S32 _MI_SYS_Chunk_ReCountMemPeak(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    struct CamOsListHead_t *pstNode, *pstNext;
    MI_SYS_Mma_Allocator_t *pstAllocator;
    MI_SYS_Chunk_Mgr_t *pstMgr;
    MI_U32 u32LowPeak = CamOsStrtoul((char *)argv[2], NULL, 0);
    MI_U32 u32HighPeak = CamOsStrtoul((char *)argv[3], NULL, 0);

    CamOsTsemDown(&g_pstSysModRefDbgParam->g_mmaListSemlock);
    CAM_OS_LIST_FOR_EACH_SAFE(pstNode, pstNext, g_pstSysModRefDbgParam->p_stmmaHeapList)
    {
        pstAllocator = CAM_OS_CONTAINER_OF(pstNode, MI_SYS_Mma_Allocator_t, list);
        if (CamOsStrncmp(pstAllocator->heap_name, (char *)argv[1], CamOsStrlen((char *)argv[1]) + 1) == 0)
            continue;
        pstMgr = &pstAllocator->chunk_mgr;
        CamOsTsemDown(&pstMgr->semlock);
        CamOsAtomicSet(&pstMgr->atomHighPeakSize, 0);
        CamOsAtomicSet(&pstMgr->atomLowPeakSize, 0);
        if (u32LowPeak)
        {
            CamOsAtomicSet(&pstMgr->atomUserPrintLowPeakSize, u32LowPeak);
            pstMgr->bPrintLowPeakInfo = TRUE;
        }
        if (u32HighPeak)
        {
            CamOsAtomicSet(&pstMgr->atomUserPrintHighPeakSize, u32HighPeak);
            pstMgr->bPrintHighPeakInfo = TRUE;
        }
        CamOsTsemUp(&pstMgr->semlock);
        break;
    }
    CamOsTsemUp(&g_pstSysModRefDbgParam->g_mmaListSemlock);
    return MI_SUCCESS;
}

static MI_S32 _MI_SYS_Cmd_EnablePrintBacktrace(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    if (argc != 2)
    {
        handle.OnPrintOut(handle, "input parameters are wrong!\nargc : %d\nEx :echo enable_backtrace 1 or 0 > /proc/mi_modules/mi_sys/mi_sys0 \n", argc);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    g_pstSysModRefDbgParam->g_bEnablePrintBacktrace = _MI_SYS_DEBUG_ArgToU32(argv[1]) ? TRUE : FALSE;
    return MI_SUCCESS;
}

static MI_S32 _MI_SYS_Cmd_SetInputPortPatternMode(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_U8 u8ModId = E_MI_MODULE_ID_MAX;
    MI_U32 u32DevId = 0, u32ChnId = 0, u32PassId = 0, u32PortId = 0;
    MI_U8 bEnable = FALSE;
    MI_SYS_ModDev_t *pstModDev;

    if (argc >= 7)
    {
        u8ModId = _MI_SYS_DEBUG_ArgToU32(argv[1]);
        u32DevId = _MI_SYS_DEBUG_ArgToU32(argv[2]);
        u32ChnId = _MI_SYS_DEBUG_ArgToU32(argv[3]);
        u32PassId = _MI_SYS_DEBUG_ArgToU32(argv[4]);
        u32PortId = _MI_SYS_DEBUG_ArgToU32(argv[5]);
        bEnable = _MI_SYS_DEBUG_ArgToU32(argv[6]);
        pstModDev = _MI_SYS_DEBUG_GetModDevInfoById(u8ModId, u32DevId);
        if (pstModDev)
        {
            pstModDev->astDevChn[u32ChnId].astChnPass[u32PassId].pstInputPorts[u32PortId].bEnablePattern = bEnable ? TRUE : FALSE;
            return MI_SUCCESS;
        }
    }
    handle.OnPrintOut(handle, "input parameters are wrong argc num =%d!\narg[1] = %d ,arg[2] = %d , arg[3] = %d ,arg[4] = %d,arg[5] = %d,arg[6] = %d \nEx :echo set_inputport_pattern [Modid] [Devid] [ChnId] [PassId] [InputPortId] [bEnable] > /proc/mi_modules/mi_sys/mi_sys0 \n", argc, u8ModId, u32DevId, u32ChnId, u32PassId, u32PortId, bEnable);
    return MI_ERR_SYS_ILLEGAL_PARAM;
}

static MI_S32 _MI_SYS_Cmd_ShowPrivMmaChunk(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    if (argc != 2)
    {
        handle.OnPrintOut(handle, "input parameters are wrong!\nargc : %d\nEx :echo show_privMma 1 or 0 > /proc/mi_modules/mi_sys/mi_sys0 \n", argc);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    g_pstSysModRefDbgParam->g_bShowPrivMmaChunk = _MI_SYS_DEBUG_ArgToU32(argv[1]) ? TRUE : FALSE;
    return MI_SUCCESS;
}

static MI_BOOL _MI_SYS_DEBUG_TimeoutCmdqById(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8CmdqId)
{
    struct CamOsListHead_t *pstNode;
    MI_SYS_ModDev_t *pstModDev;
    struct MI_SYS_Cmdq_Info_s *pstCmdq;
    MI_BOOL bFound = FALSE;
    MI_U32 i;

    CamOsRwsemDownRead(&g_pstSysModRefDbgParam->g_miSysGlobalDevListRwSemlock);
    CAM_OS_LIST_FOR_EACH(pstNode, &g_pstSysModRefDbgParam->g_miSysGlobalDevList)
    {
        pstModDev = _MI_SYS_DEBUG_NodeToModDev(pstNode);
        MI_BUG_ON(1334, !pstModDev);
        for (i = 0; i < pstModDev->u8DevPassNum; i++)
        {
            pstCmdq = pstModDev->pstDevPasses[i].pstLastCmdQ;
            if (pstCmdq && pstCmdq->s32CmdqId == u8CmdqId)
            {
                pstCmdq->bPollNextFence = TRUE;
                handle.OnPrintOut(handle, "Mod %d Dev %d Pass %d will cause CMDQ Timeout\n", pstModDev->eModuleId, pstModDev->u8DevId, i);
                bFound = TRUE;
                goto out;
            }
        }
    }
out:
    CamOsRwsemUpRead(&g_pstSysModRefDbgParam->g_miSysGlobalDevListRwSemlock);
    return bFound;
}

static MI_S32 _MI_SYS_Cmd_SetCmdqTimeout(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_SYS_ModDev_t *pstModDev;
    struct MI_SYS_Cmdq_Info_s *pstCmdq;

    if (argc == 4)
    {
        MI_U8 u8ModId = _MI_SYS_DEBUG_ArgToU32(argv[1]);
        MI_U8 u8Dev = _MI_SYS_DEBUG_ArgToU32(argv[2]);
        MI_U8 u8PassId = _MI_SYS_DEBUG_ArgToU32(argv[3]);

        pstModDev = _MI_SYS_DEBUG_GetModDevInfoById(u8ModId, u8Dev);
        if (!pstModDev)
        {
            DBG_WRN(1311, "Not found Mod %d Dev %d\n", u8ModId, u8Dev);
            goto usage;
        }
        pstCmdq = pstModDev->pstDevPasses[u8PassId].pstLastCmdQ;
        if (!pstCmdq)
        {
            DBG_ERR(1318, "Mod %d Dev %d Pass %d does not use CMDQ, or maybe it shares CMDQ with other modules\n", u8ModId, u8Dev, u8PassId);
            goto usage;
        }
        pstCmdq->bPollNextFence = TRUE;
        handle.OnPrintOut(handle, "Mod %d Dev %d Pass %d will cause CMDQ Timeout\n", u8ModId, u8Dev, u8PassId);
        return MI_SUCCESS;
    }
    if (argc == 2)
    {
        MI_U8 u8CmdqId = _MI_SYS_DEBUG_ArgToU32(argv[1]);

        if (_MI_SYS_DEBUG_TimeoutCmdqById(handle, u8CmdqId))
            return MI_SUCCESS;
        DBG_ERR(1358, "Not found CMDQ %d\n", u8CmdqId);
    }

usage:
    handle.OnPrintOut(handle, "input parameters are wrong!\nargc : %d\nEx0 :echo set_cmdq_timeout [Mod ID] [Dev ID] [Pass ID] > /proc/mi_modules/mi_sys/mi_sys0 \nEx1 :echo set_cmdq_timeout [Cmdq ID] > /proc/mi_modules/mi_sys/mi_sys0 \n", argc);
    return MI_ERR_SYS_ILLEGAL_PARAM;
}

static void _MI_SYS_DEBUG_StartMiuBist(MI_U8 argc, MI_U8 **argv)
{
    char *szCmd;

    if (!g_phyMiuBistAddr && !g_u32MiuBistSize)
    {
        g_u32MiuBistSize = SYS_DEBUG_MIU_BIST_SIZE;
        if (argc > 3)
            g_u32MiuBistSize *= _MI_SYS_DEBUG_ArgToU32(argv[3]);
        g_mi_sys_internal_apis.mi_sys_MMA_Alloc(NULL, (MI_U8 *)"miu_bist", g_u32MiuBistSize, &g_phyMiuBistAddr);
    }
    if (!g_phyMiuBistAddr)
    {
        g_u32MiuBistSize = 0;
        CamOsPrintf("alloc buf %s, size:%x fail\n", "miu_bist", g_u32MiuBistSize);
        return;
    }
    szCmd = argc == 2 ? "MIU_BIST_ALL" : (char *)argv[2];
    msys_set_miubist("MIU_BIST_OFF", CamOsMemMiuToPhys(g_phyMiuBistAddr), g_u32MiuBistSize);
    msys_set_miubist(szCmd, CamOsMemMiuToPhys(g_phyMiuBistAddr), g_u32MiuBistSize);
    CamOsPrintf("msys_set_miubist(%s, %llx, %x)\n", szCmd, (MI_U64)CamOsMemMiuToPhys(g_phyMiuBistAddr), g_u32MiuBistSize);
}

static MI_S32 _MI_SYS_Cmd_MiuBist(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_BOOL bOn;

    if (argc < 2)
    {
        handle.OnPrintOut(handle, "input parameters are wrong!\nargc : %d\n", argc);
        handle.OnPrintOut(handle, "command: echo miu_bist on/off MIU_BIST_CMD [size(MB)] > /proc/mi_modules/mi_sys/mi_sys0\n");
        handle.OnPrintOut(handle, "Ex :echo miu_bist on MIU_BIST_ALL 16 > /proc/mi_modules/mi_sys/mi_sys0 \n");
        handle.OnPrintOut(handle, "Ex :echo miu_bist on MIU_BIST_ALL  > /proc/mi_modules/mi_sys/mi_sys0 \n");
        handle.OnPrintOut(handle, "Ex :echo miu_bist off > /proc/mi_modules/mi_sys/mi_sys0 \n");
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    bOn = CamOsStrncmp((char *)argv[1], "on", sizeof("on")) == 0;
    MI_BUG_ON(1401, (g_phyMiuBistAddr != 0) != (g_u32MiuBistSize != 0));
    if (bOn)
    {
        _MI_SYS_DEBUG_StartMiuBist(argc, argv);
        return MI_SUCCESS;
    }
    MI_BUG_ON(1437, (g_phyMiuBistAddr != 0) != (g_u32MiuBistSize != 0));
    if (g_phyMiuBistAddr && g_u32MiuBistSize)
    {
        msys_set_miubist("MIU_BIST_OFF", CamOsMemMiuToPhys(g_phyMiuBistAddr), g_u32MiuBistSize);
        g_mi_sys_internal_apis.mi_sys_MMA_Free(g_phyMiuBistAddr);
        CamOsPrintf("msys_set_miubist(%s, %llx, %x)\n", "MIU_BIST_OFF", (MI_U64)CamOsMemMiuToPhys(g_phyMiuBistAddr), g_u32MiuBistSize);
        g_phyMiuBistAddr = 0;
        g_u32MiuBistSize = 0;
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_SYS_Cmd_SetDevWorkThreadAffinityByPid(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    CamOsCpuMask_t stCpuMask;
    MI_U32 u32Pid;
    MI_U16 u16CpuMask;
    MI_U16 u16Cpu;

    if (argc < 3)
    {
        handle.OnPrintOut(handle, "input parameters are wrong!\narg[1] = %d ,arg[2] = %d \nEx :echo set_thread_affinity [pid] [u16cpuMask] > /proc/mi_modules/mi_sys/mi_sys0 \n", 0, 0);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    u32Pid = _MI_SYS_DEBUG_ArgToU32(argv[1]);
    u16CpuMask = _MI_SYS_DEBUG_ArgToU32(argv[2]);
    if (!u16CpuMask)
        return MI_SUCCESS;
    CamOsCpumaskClearAll(&stCpuMask);
    for (u16Cpu = 0; u16CpuMask; u16Cpu++, u16CpuMask >>= 1)
    {
        if (u16CpuMask & 1)
            CamOsCpumaskSetCpu(u16Cpu, &stCpuMask);
    }
    CamOsThreadSetAffinityByPid(u32Pid, &stCpuMask);
    return MI_SUCCESS;
}

static MI_S32 _MI_SYS_Cmd_MprotectSetBugon(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    if (argc == 3)
    {
        MI_U8 u8Cmd = _MI_SYS_DEBUG_ArgToU32(argv[1]);
        MI_U8 bBugOn = _MI_SYS_DEBUG_ArgToU32(argv[2]);

        if (u8Cmd == 1)
        {
            handle.OnPrintOut(handle, "\nmiu protect Bugon %s.\n", bBugOn ? "on" : "off");
            sstar_miu_protect_set_panic(bBugOn);
            return MI_SUCCESS;
        }
    }
    handle.OnPrintOut(handle, "input parameters are wrong!\nargc : %d\nEx disable miu protect bug on :echo mprotect_setBugOn 1 0 > /proc/mi_modules/mi_sys/mi_sys0 \n", argc);
    return MI_ERR_SYS_ILLEGAL_PARAM;
}

static MI_BOOL _MI_SYS_DEBUG_SetMaxEnqTasks(MI_ModuleId_e eModId, MI_U8 u8DevId, MI_U8 u8PassId, MI_U16 u16ChnId, MI_U8 u8Tasks)
{
    struct CamOsListHead_t *pstNode;
    MI_SYS_ModDev_t *pstModDev;
    MI_SYS_ChnPass_t *pstChnPass;
    MI_BOOL bFound = FALSE;

    CamOsRwsemDownRead(&g_pstSysModRefDbgParam->g_miSysGlobalDevListRwSemlock);
    CAM_OS_LIST_FOR_EACH(pstNode, &g_pstSysModRefDbgParam->g_miSysGlobalDevList)
    {
        pstModDev = _MI_SYS_DEBUG_NodeToModDev(pstNode);
        if (!pstModDev || pstModDev->eModuleId != eModId || pstModDev->u8DevId != u8DevId)
            continue;
        if (u16ChnId >= pstModDev->u16DevChnNum || u8PassId >= pstModDev->u8DevPassNum)
            continue;
        pstChnPass = &pstModDev->astDevChn[u16ChnId].astChnPass[u8PassId];
        pstChnPass->u8MaxEnqueueTasks = u8Tasks;
        CamOsPrintf("found module id[%u] dev id[%u] pass id[%u] channel id[%d] u8MaxEnqueueTasks[%u]\n", pstChnPass->pstDevPass->pstModDev->eModuleId, pstChnPass->pstDevPass->pstModDev->u8DevId, pstChnPass->pstDevPass->u8PassId, pstChnPass->pstDevChn->u16ChannelId, u8Tasks);
        bFound = TRUE;
        break;
    }
    CamOsRwsemUpRead(&g_pstSysModRefDbgParam->g_miSysGlobalDevListRwSemlock);
    return bFound;
}

static MI_S32 _MI_SYS_Cmd_SetMaxEnqueueTasks(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevIdd, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    if (argc == 6)
    {
        MI_ModuleId_e eModId = _MI_SYS_DEBUG_ArgToU32(argv[1]);
        MI_U8 u8DevId = _MI_SYS_DEBUG_ArgToU32(argv[2]);
        MI_U8 u8PassId = _MI_SYS_DEBUG_ArgToU32(argv[3]);
        MI_U16 u16ChnId = _MI_SYS_DEBUG_ArgToU32(argv[4]);
        MI_U32 u32Value = _MI_SYS_DEBUG_ArgToU32(argv[5]);
        MI_BOOL bFound = _MI_SYS_DEBUG_SetMaxEnqTasks(eModId, u8DevId, u8PassId, u16ChnId, u32Value);

        handle.OnPrintOut(handle, "eModuleId: %u.\n", eModId);
        handle.OnPrintOut(handle, "u8DevId: %u.\n", u8DevId);
        handle.OnPrintOut(handle, "u8PassId: %u.\n", u8PassId);
        handle.OnPrintOut(handle, "u16ChannelId: %u.\n", u16ChnId);
        handle.OnPrintOut(handle, "u32Value: %u.\n", u32Value);
        if (bFound)
            return MI_SUCCESS;
        handle.OnPrintOut(handle, "not found chnpass.\n");
    }
    handle.OnPrintOut(handle, "input parameters are wrong!\nargc : %d\nEx :echo set_Max_EnqTasks <eModuleId> <u8DevId> <u8PassId> <u16ChannelId> <EnqTasksNum> > /proc/mi_modules/mi_sys/mi_sys0 \n", argc);
    return MI_ERR_SYS_ILLEGAL_PARAM;
}

static inline MI_BOOL _MI_SYS_DEBUG_HasPrefix(const char *szName, const char *szPrefix)
{
    return CamOsStrncmp(szPrefix, szName, CamOsStrlen(szPrefix)) == 0;
}

static MI_ModuleId_e _MI_SYS_DEBUG_GetChunkOwner(MI_SYS_Chunk_Info_t *pstChunk)
{
    MI_SYS_DevChn_t *pstDevChn;
    MI_SYS_ModDev_t *pstModDev;

    if (!pstChunk->v2Private)
    {
        if (_MI_SYS_DEBUG_HasPrefix(pstChunk->buf_name, "mma_heap_codec"))
            return E_MI_MODULE_ID_VENC;
        if (_MI_SYS_DEBUG_HasPrefix(pstChunk->buf_name, "mma_heap_ipu"))
            return E_MI_MODULE_ID_IPU;
        if (_MI_SYS_DEBUG_HasPrefix(pstChunk->buf_name, "mma_heap_dsp"))
            return E_MI_MODULE_ID_DSP;
        return E_MI_MODULE_ID_SYS;
    }
    MI_BUG_ON(1680, MI_SYS_BUFINFO_MAGIC(pstChunk->v2Private) != __MI_SYS_BUFINFO_MAGIC_NUM__);
    pstDevChn = g_pstSysModRefDbgParam->MI_SYS_Debug_GetDevChnInfo(pstChunk->v2Private);
    if (pstDevChn)
    {
        MI_BUG_ON(1684, pstDevChn->u32MagicNumber != __MI_SYS_DEVCHN_MAGIC_NUM__);
        return pstDevChn->pstModDev->eModuleId;
    }
    MI_BUG_ON(1689, MI_SYS_BUFINFO_MAGIC(pstChunk->v2Private) != __MI_SYS_BUFINFO_MAGIC_NUM__);
    pstModDev = MI_SYS_BUFINFO_MODDEV(pstChunk->v2Private);
    return pstModDev ? pstModDev->eModuleId : E_MI_MODULE_ID_MAX;
}

static void _MI_SYS_DEBUG_SortChunk(struct CamOsListHead_t *pstHead, MI_SYS_Chunk_Info_t *pstChunk)
{
    struct CamOsListHead_t *pstNode;
    MI_SYS_Chunk_Info_t *pstPos;

    CAM_OS_LIST_FOR_EACH(pstNode, pstHead)
    {
        pstPos = CAM_OS_CONTAINER_OF(pstNode, MI_SYS_Chunk_Info_t, sort_list);
        if (CamOsStrlen(pstPos->buf_name) > CamOsStrlen(pstChunk->buf_name))
            break;
        if (CamOsStrlen(pstPos->buf_name) == CamOsStrlen(pstChunk->buf_name) && CamOsStrncmp(pstPos->buf_name, pstChunk->buf_name, CamOsStrlen(pstChunk->buf_name) + 1) >= 0)
            break;
    }
    CAM_OS_LIST_ADD_TAIL(&pstChunk->sort_list, pstNode);
}

static MI_U64 _MI_SYS_DEBUG_StatModule(MI_SYS_DEBUG_HANDLE_t handle, MI_ModuleId_e eModId, const char *szModName, MI_ModuleId_e *peOwner)
{
    struct CamOsListHead_t stSorted;
    struct CamOsListHead_t *pstNode, *pstNext;
    MI_SYS_Mma_Allocator_t *pstAllocator;
    MI_SYS_Chunk_Info_t *pstChunk;
    MI_ModuleId_e eOwner;
    MI_BOOL bUsed = FALSE;
    MI_U64 u64Size = 0;

    CAM_OS_INIT_LIST_HEAD(&stSorted);
    CAM_OS_LIST_FOR_EACH(pstNode, g_pstSysModRefDbgParam->p_stmmaHeapList)
    {
        pstAllocator = CAM_OS_CONTAINER_OF(pstNode, MI_SYS_Mma_Allocator_t, list);
        MI_BUG_ON(1665, !pstAllocator);
        if (_MI_SYS_DEBUG_HasPrefix(pstAllocator->heap_name, "imi_mma_heap"))
            continue;
        for (pstChunk = pstAllocator->chunk_mgr.chunks; pstChunk; pstChunk = pstChunk->next)
        {
            if (pstChunk->used != 1)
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
            u64Size += pstChunk->length;
        }
    }
    if (bUsed)
    {
        CAM_OS_LIST_FOR_EACH_SAFE(pstNode, pstNext, &stSorted)
        {
            pstChunk = CAM_OS_CONTAINER_OF(pstNode, MI_SYS_Chunk_Info_t, sort_list);
            handle.OnPrintOut(handle, "%40s%20lx\n", pstChunk->buf_name, pstChunk->length);
            CAM_OS_LIST_DEL(pstNode);
        }
        handle.OnPrintOut(handle, "%40s%20llx\n", "TotalSize", u64Size);
    }
    return u64Size;
}

static MI_S32 _MI_SYS_Chunk_StatMemoryUsage(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    char szModName[16] = "mi_sys";
    MI_ModuleId_e eOwner = E_MI_MODULE_ID_MAX;
    MI_ModuleId_e eModId;
    MI_U64 u64Total = 0;

    for (eModId = 0; eModId < E_MI_MODULE_ID_MAX; eModId++)
    {
        CamOsTsemDown(&g_pstSysModRefDbgParam->g_mmaListSemlock);
        MI_COMMON_ModuleIdToPrefixName(eModId, szModName);
        u64Total += _MI_SYS_DEBUG_StatModule(handle, eModId, szModName, &eOwner);
        CamOsTsemUp(&g_pstSysModRefDbgParam->g_mmaListSemlock);
    }
    handle.OnPrintOut(handle, "%40s%20llx\n", "AllTotalSize", u64Total);
    return MI_SUCCESS;
}

static MI_S32 _MI_SYS_Cmd_SetCmdqDelayReset(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_SYS_ModDev_t *pstModDev;
    MI_SYS_DevPass_t *pstDevPass;

    if (argc >= 6)
    {
        MI_U8 u8ModId = _MI_SYS_DEBUG_ArgToU32(argv[1]);
        MI_U8 u8Dev = _MI_SYS_DEBUG_ArgToU32(argv[2]);
        MI_U8 u8PassId = _MI_SYS_DEBUG_ArgToU32(argv[3]);
        MI_U8 u8DelayMs = _MI_SYS_DEBUG_ArgToU32(argv[4]);
        MI_U8 bEnable = _MI_SYS_DEBUG_ArgToU32(argv[5]);

        pstModDev = _MI_SYS_DEBUG_GetModDevInfoById(u8ModId, u8Dev);
        if (!pstModDev)
        {
            DBG_WRN(1787, "Not Found pstModDev.\n");
            goto usage;
        }
        pstDevPass = &pstModDev->pstDevPasses[u8PassId];
        if (pstDevPass->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__)
        {
            DBG_WRN(1793, "pstDevPass magic num not match.\n");
            goto usage;
        }
        pstDevPass->u16DelayCmdqResetMs = bEnable ? u8DelayMs : 0xffff;
    }

usage:
    handle.OnPrintOut(handle, "input parameters are wrong!\nEx:echo cmdq_reset_delay [ModId] [DevId] [PassId] [DelayTime] [1/0] > /proc/mi_modules/mi_sys/mi_sys0\n");
    return MI_ERR_SYS_ILLEGAL_PARAM;
}

static MI_S32 _MI_SYS_Cmd_SetModuleOpsDelay(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_SYS_ModDev_t *pstModDev;

    if (argc >= 5)
    {
        MI_U8 u8ModId = _MI_SYS_DEBUG_ArgToU32(argv[1]);
        MI_U8 u8Dev = _MI_SYS_DEBUG_ArgToU32(argv[2]);
        MI_U16 u16DelayMsMin = _MI_SYS_DEBUG_ArgToU32(argv[3]);
        MI_U16 u16DelayMsMax = _MI_SYS_DEBUG_ArgToU32(argv[4]);

        if (u8ModId >= E_MI_MODULE_ID_MAX && u16DelayMsMin > u16DelayMsMax)
            goto usage;
        pstModDev = _MI_SYS_DEBUG_GetModDevInfoById(u8ModId, u8Dev);
        if (!pstModDev)
            goto usage;
        pstModDev->stModuleOpsDelay.u16DelayMsMin = u16DelayMsMin;
        pstModDev->stModuleOpsDelay.u16DelayMsMax = u16DelayMsMax;
        CamOsAtomicSet(&g_pstSysModRefDbgParam->g_Inited, 1);
        return MI_SUCCESS;
    }
    if (argc == 2)
    {
        CamOsAtomicSet(&g_pstSysModRefDbgParam->g_Inited, 0);
        return MI_SUCCESS;
    }

usage:
    handle.OnPrintOut(handle, "input parameters are wrong!\nEx:echo module_ops_delay [Modid] [Devid] [DelayMsMin] [DelayMsMax] > /proc/mi_modules/mi_sys/mi_sys0\nor\nEx:echo module_ops_delay close > /proc/mi_modules/mi_sys/mi_sys0\n");
    return MI_ERR_SYS_ILLEGAL_PARAM;
}

static MI_S32 _MI_SYS_Debug_OnHelp(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    DRV_PROC_ITEM_S *pstItem = handle.file;
    MI_SYS_ModDev_t *pstModDev = pstItem->pstModDev;
    char szModName[20];

    MI_COMMON_ModuleIdToPrefixName(pstModDev->eModuleId, szModName);
    handle.OnPrintOut(handle, "-------------------------------%s start----------------------------------\n", __FUNCTION__);
    pstModDev = pstItem->pstModDev;
    handle.OnPrintOut(handle, "entry_name=%s  eModuleId=0x%x  DevId=0x%x   InputPortNum=0x%x   OutputPortNum=0x%x\n", pstItem->entry_name, pstModDev->eModuleId, pstModDev->u8DevId, pstModDev->u8DevInputPortNum, pstModDev->u8DevOutputPortNum);
    handle.OnPrintOut(handle, "use     cat /proc/mi_modules/%s/%s     to get attr supported by MI_SYS and this module\n", szModName, pstItem->entry_name);
    handle.OnPrintOut(handle, "use     echo help > /proc/mi_modules/%s/%s     to get help\n", szModName, pstItem->entry_name);
    handle.OnPrintOut(handle, "use     echo dump_buffer parameter1 parameter2 parameter3 parameter4  parameter5 parameter6 > /proc/mi_modules/%s/%s     to dump buffer by MI_SYS\n", szModName, pstItem->entry_name);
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

static MI_S32 _MI_SYS_Debug_ClearStatTimeInfo(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_SYS_ModDev_t *pstModDev;
    MI_SYS_ChnPass_t *pstChnPass;

    if (argc != 5)
    {
        handle.OnPrintOut(handle, "argc must be 5\n");
    }
    else
    {
        MI_ModuleId_e eModId = _MI_SYS_DEBUG_ArgToU32(argv[1]);
        MI_U8 u8Dev = _MI_SYS_DEBUG_ArgToU32(argv[2]);
        MI_U16 u16ChnId = _MI_SYS_DEBUG_ArgToU32(argv[3]);
        MI_U8 u8PassId = _MI_SYS_DEBUG_ArgToU32(argv[4]);

        pstModDev = _MI_SYS_DEBUG_GetModDevInfoById(eModId, u8Dev);
        if (!pstModDev)
        {
            handle.OnPrintOut(handle, "ModDev not found\n");
        }
        else
        {
            pstChnPass = &pstModDev->astDevChn[u16ChnId].astChnPass[u8PassId];
            if (pstChnPass)
            {
                CamOsMemset(pstChnPass->stChnPassPerfStatics.astContentPipeDelayInUS, 0, sizeof(pstChnPass->stChnPassPerfStatics.astContentPipeDelayInUS));
                return MI_SUCCESS;
            }
            handle.OnPrintOut(handle, "ChnPass not found\n");
        }
    }
    handle.OnPrintOut(handle, "Usage:echo clear_stattime [module] [dev] [chn] [pass] > /proc/mi_modules/mi_sys/mi_sys0\n");
    return MI_ERR_SYS_ILLEGAL_PARAM;
}

static MI_S32 _MI_SYS_Debug_DmaFillInfo(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    handle.OnPrintOut(handle, "dma_fill_conut=%u \n", g_pstSysModRefDbgParam->g_dma_fill_conut);
    return MI_SUCCESS;
}

static mi_sys_ModuleDevProcDbgFsCmd_t g_astSysDbgFsCmds[] = {
    {"set_buf_align", _MI_SYS_Cmd_SetBufAlign},
    {"debug_frc", _MI_SYS_Cmd_DebugFrc},
    {"show_sram", _MI_SYS_Cmd_SramInfo},
    {"show_threads", _MI_SYS_Cmd_ProcShowThreads},
    {"mask_local_irq", _MI_SYS_Cmd_MaskLocalIrq},
    {"set_ouputport_depth", _MI_SYS_Cmd_SetOuputPortDepth},
    {"set_thread_priority", _MI_SYS_Cmd_SetModuleDevWorkThreadPriority},
    {"debug_mmu", _MI_SYS_Cmd_DebugMmu},
    {"free_buf", _MI_SYS_Cmd_FreeBuf},
    {"alloc_buf", _MI_SYS_Cmd_AllocBuf},
    {"alloc_buf2", _MI_SYS_Cmd_PrivateDevChnHeapAlloc},
    {"debug_mem_peak", _MI_SYS_Chunk_ReCountMemPeak},
    {"enable_backtrace", _MI_SYS_Cmd_EnablePrintBacktrace},
    {"set_inputport_pattern", _MI_SYS_Cmd_SetInputPortPatternMode},
    {"show_privMma", _MI_SYS_Cmd_ShowPrivMmaChunk},
    {"set_cmdq_timeout", _MI_SYS_Cmd_SetCmdqTimeout},
    {"miu_bist", _MI_SYS_Cmd_MiuBist},
    {"set_thread_affinity", _MI_SYS_Cmd_SetDevWorkThreadAffinityByPid},
    {"mprotect_setBugOn", _MI_SYS_Cmd_MprotectSetBugon},
    {"set_Max_EnqTasks", _MI_SYS_Cmd_SetMaxEnqueueTasks},
    {"mem_stat", _MI_SYS_Chunk_StatMemoryUsage},
    {"cmdq_reset_delay", _MI_SYS_Cmd_SetCmdqDelayReset},
    {"module_ops_delay", _MI_SYS_Cmd_SetModuleOpsDelay},
    {"clear_stattime", _MI_SYS_Debug_ClearStatTimeInfo},
    {"dma_fill_conut", _MI_SYS_Debug_DmaFillInfo},
    {"help", _MI_SYS_Debug_OnHelp},
};

static MI_S32 _MI_SYS_DEBUG_ProcOnExecCmd(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    mi_sys_ModuleDevProcDbgFsCmd_t *pstCmd;
    MI_U32 i;

    for (i = 0; i < ARRAY_SIZE(g_astSysDbgFsCmds); i++)
    {
        pstCmd = &g_astSysDbgFsCmds[i];
        if (pstCmd->fpExecCmd && CamOsStrncmp((char *)argv[0], pstCmd->pu8Cmd, CamOsStrlen(pstCmd->pu8Cmd) + 1) == 0)
        {
            pstCmd->fpExecCmd(handle, u8DevId, argc, argv, pUsrData);
            return MI_SUCCESS;
        }
    }
    DBG_ERR(2019, "no parsed cmd \n");
    _MI_SYS_Debug_OnHelp(handle, u8DevId, argc, argv, pUsrData);
    return MI_SUCCESS;
}

static MI_S32 _MI_SYS_Cmd_DumpAllModuleInfo(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *private)
{
    struct CamOsListHead_t *pstNode;
    MI_SYS_ModDev_t *pstModDev;
    MI_SYS_DevChn_t *pstDevChn;
    MI_BOOL bFirst;
    MI_U32 i;

    CamOsRwsemDownRead(&g_pstSysModRefDbgParam->g_miSysGlobalDevListRwSemlock);
    CAM_OS_LIST_FOR_EACH(pstNode, &g_pstSysModRefDbgParam->g_miSysGlobalDevList)
    {
        pstModDev = _MI_SYS_DEBUG_NodeToModDev(pstNode);
        if (!pstModDev)
            continue;
        bFirst = TRUE;
        for (i = 0; i < pstModDev->u16DevChnNum; i++)
        {
            pstDevChn = &pstModDev->astDevChn[i];
            if (!pstDevChn->bChnEnable)
                continue;
            if (bFirst)
            {
                char szModName[12] = "";

                MI_COMMON_ModuleIdToPrefixName(pstModDev->eModuleId, szModName);
                DBG_BANNER_WIDTH(handle, 128, '-', "module: %s   devId:%d", szModName, pstModDev->u8DevId);
                handle.OnPrintOut(handle, "chn pre  suc     busy     drop  Enq  run     done    retry    drop(sm,hr)      bar ckin run     done    retry    drop(sm,hr) cko  run     done    retry  drop(sm,hr)\n");
            }
            handle.OnPrintOut(handle, "%2d%10x%9x%9x%10x%9x%9x    (%4x,%4x)%9x%9x%9x%9x    (%4x,%4x)%9x%9x%9x  (%4x,%4x)\n", pstDevChn->u16ChannelId,
                              pstDevChn->au32PreTaskCnt[0], pstDevChn->au32PreTaskCnt[1], pstDevChn->au32PreTaskCnt[2],
                              pstDevChn->au32EnqTaskCnt[0], pstDevChn->au32EnqTaskCnt[1], pstDevChn->au32EnqTaskCnt[2], pstDevChn->au32EnqTaskCnt[3], pstDevChn->au32EnqTaskCnt[5],
                              pstDevChn->u32BarrierTaskCnt,
                              pstDevChn->au32CheckInputTaskCnt[0], pstDevChn->au32CheckInputTaskCnt[1], pstDevChn->au32CheckInputTaskCnt[2], pstDevChn->au32CheckInputTaskCnt[3], pstDevChn->au32CheckInputTaskCnt[5],
                              pstDevChn->au32CheckOutputTaskCnt[0], pstDevChn->au32CheckOutputTaskCnt[1], pstDevChn->au32CheckOutputTaskCnt[2], pstDevChn->au32CheckOutputTaskCnt[3], pstDevChn->au32CheckOutputTaskCnt[5]);
            bFirst = FALSE;
        }
    }
    CamOsRwsemUpRead(&g_pstSysModRefDbgParam->g_miSysGlobalDevListRwSemlock);
    return MI_SUCCESS;
}

static MI_S32 MI_DEBUG_TimerMoniter(void *pData)
{
    MI_DEBUG_MoniterCbList_t *pstList = pData;

    CamOsAtomicSet(&pstList->bWakeUp, TRUE);
    CamOsConditionWakeUpAll(&pstList->stCond);
    return MI_SUCCESS;
}

static void *MI_DEBUG_ThreadMoniter(void *pData)
{
    MI_DEBUG_MoniterCbList_t *pstList = pData;
    MI_DEBUG_MoniterCbNode_t *pstCbNode;
    struct CamOsListHead_t *pstNode;

    CamOsConditionInit(&pstList->stCond);
    if (g_mi_sys_internal_apis.mi_sys_RegisterHwTimer(NULL, MI_DEBUG_TimerMoniter, pstList, 1, &pstList->pHwTimerHandle))
    {
        DBG_ERR(83, "mi_sys_RegisterHwTimer failed");
        return NULL;
    }
    if (g_mi_sys_internal_apis.mi_sys_EnableTimer(NULL, pstList->pHwTimerHandle))
    {
        DBG_ERR(89, "mi_sys_EnableTimer failed");
        g_mi_sys_internal_apis.mi_sys_UnRegisterHwTimer(NULL, pstList->pHwTimerHandle);
        return NULL;
    }
    while (CamOsThreadShouldStop() != CAM_OS_OK)
    {
        if (CamOsAtomicRead(&pstList->bWakeUp))
        {
            CamOsAtomicSet(&pstList->bWakeUp, FALSE);
            CamOsMutexLock(&pstList->stLock);
            CAM_OS_LIST_FOR_EACH(pstNode, &pstList->stHead)
            {
                pstCbNode = CAM_OS_CONTAINER_OF(pstNode, MI_DEBUG_MoniterCbNode_t, stNode);
                if (++pstCbNode->u32Tick % pstCbNode->u32Msec == 0)
                    pstCbNode->pCb(pstCbNode->pData);
            }
            CamOsMutexUnlock(&pstList->stLock);
        }
        CamOsConditionTimedWait(&pstList->stCond, CamOsAtomicRead(&pstList->bWakeUp), 1000);
    }
    g_mi_sys_internal_apis.mi_sys_DisableTimer(NULL, pstList->pHwTimerHandle);
    g_mi_sys_internal_apis.mi_sys_UnRegisterHwTimer(NULL, pstList->pHwTimerHandle);
    CamOsConditionDeinit(&pstList->stCond);
    return NULL;
}

MI_U32 MI_DEBUG_RegisterMoniter(MI_DEBUG_MoniterCbFunc_t pCb, void *pData, MI_U32 u32Msec)
{
    MI_DEBUG_MoniterCbNode_t *pstCbNode;
    CamOsThreadAttrb_t stAttr = {0};
    MI_U32 u32Ret = MI_SUCCESS;

    if (!u32Msec || !pCb)
    {
        DBG_ERR(129, "invalid parameter\n");
        return MI_ERR_SYS_FAILED;
    }
    CamOsMutexLock(&g_pstMoniterCbList->stLock);
    pstCbNode = CamOsMemAlloc(sizeof(*pstCbNode));
    if (!pstCbNode)
    {
        DBG_ERR(137, "fail to alloc mem\n");
        u32Ret = MI_ERR_SYS_NOMEM;
        goto out;
    }
    CamOsMemset(pstCbNode, 0, sizeof(*pstCbNode));
    pstCbNode->pCb = pCb;
    pstCbNode->pData = pData;
    pstCbNode->u32Msec = u32Msec;
    CAM_OS_LIST_ADD_TAIL(&pstCbNode->stNode, &g_pstMoniterCbList->stHead);
    if (++g_pstMoniterCbList->u32Ref == 1)
    {
        stAttr.nPriority = 95;
        stAttr.szName = "debug_moniter";
        if (CamOsThreadCreate(&g_pstMoniterCbList->stThread, &stAttr, MI_DEBUG_ThreadMoniter, g_pstMoniterCbList) != CAM_OS_OK)
        {
            DBG_ERR(155, "debug moniter thread create fail\n");
            u32Ret = MI_ERR_SYS_FAILED;
        }
    }
out:
    CamOsMutexUnlock(&g_pstMoniterCbList->stLock);
    return u32Ret;
}

MI_U32 MI_DEBUG_UnRegisterMoniter(MI_DEBUG_MoniterCbFunc_t pCb)
{
    MI_DEBUG_MoniterCbNode_t *pstCbNode;
    struct CamOsListHead_t *pstNode, *pstNext;

    CamOsMutexLock(&g_pstMoniterCbList->stLock);
    CAM_OS_LIST_FOR_EACH_SAFE(pstNode, pstNext, &g_pstMoniterCbList->stHead)
    {
        pstCbNode = CAM_OS_CONTAINER_OF(pstNode, MI_DEBUG_MoniterCbNode_t, stNode);
        if (pstCbNode->pCb == pCb)
        {
            CAM_OS_LIST_DEL(&pstCbNode->stNode);
            CamOsMemRelease(pstCbNode);
            break;
        }
    }
    if (--g_pstMoniterCbList->u32Ref == 0)
        CamOsThreadStop(g_pstMoniterCbList->stThread);
    CamOsMutexUnlock(&g_pstMoniterCbList->stLock);
    return MI_SUCCESS;
}

void MI_DEBUG_Sys_Init(void)
{
    mi_sys_ModuleDevProcfsOps_t *pstOps = CamOsMemAlloc(sizeof(*pstOps));

    if (!pstOps)
    {
        DBG_ERR(2091, "fail to alloc mem\n");
        return;
    }
    CamOsMemset(pstOps, 0, sizeof(*pstOps));
    pstOps->OnDumpDevAttr = _MI_SYS_Cmd_DumpAllModuleInfo;
    pstOps->OnExecCmd = _MI_SYS_DEBUG_ProcOnExecCmd;
    pstOps->OnDbgHalInit = CmdqProcInit;
    pstOps->OnDbgHalDeInit = CmdqProcDeInit;
    if (MI_SYS_Proc_Debug_Register(E_MI_MODULE_ID_SYS, pstOps, NULL) != MI_SUCCESS)
    {
        CamOsMemRelease(pstOps);
        DBG_ERR(2118, "sys debug ops register fail\n");
        return;
    }
    CamOsMemRelease(pstOps);
    g_pstMoniterCbList = CamOsMemAlloc(sizeof(*g_pstMoniterCbList));
    if (!g_pstMoniterCbList)
    {
        DBG_ERR(2129, "fail to alloc mem\n");
        return;
    }
    CamOsMutexInit(&g_pstMoniterCbList->stLock);
    CAM_OS_INIT_LIST_HEAD(&g_pstMoniterCbList->stHead);
    CamOsPrintf("mi sys debug init success\n");
}

void MI_DEBUG_Sys_DeInit(void)
{
    CamOsMutexDestroy(&g_pstMoniterCbList->stLock);
    CamOsMemRelease(g_pstMoniterCbList);
    MI_SYS_Proc_Debug_UnRegister(E_MI_MODULE_ID_SYS);
    CamOsPrintf("mi sys debug deinit success\n");
}
