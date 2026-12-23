#include <linux/kernel.h>
#include <linux/string.h>
#include <linux/printk.h>
#include <linux/sched.h>
#include <linux/sched/signal.h>
#include <linux/sched/task.h>

#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "../../mhal/include/common/mhal_common.h"
#include "../../mhal/include/common/mhal_cmdq.h"
#include "../../interface/include/internal/kernel/mi_print.h"
#include "../../interface/include/sys/mi_sys_internal_rel.h"
#include "../../interface/include/sys/mi_sys_internal.h"
#include "mi_sys_buf_mgr.h"
#include "mi_sys_chunk.h"
#include "mi_sys_modparam.h"
#include "mi_sys_mma_heap.h"
#include "../../interface/include/sys/mi_sys_proc_fs_internal.h"
#include "mi_sys_inferGraph.h"
#include "mi_sys_cmdq.h"
#include "mi_sys_frc.h"
#include "../../interface/include/sys/mi_sys_impl.h"
#include "../../mhal/chip_common/cmdq/drv/inc/drv_cmdq.h"
#include "../../interface/include/common/mi_common_process.h"
#include "mi_sys_proc.h"
#include "mi_sys_cmd.h"
#include "mi_sys_common.h"

extern struct CamOsListHead_t g_mmaHeapList;
extern CamOsTsem_t            g_mmaListSemlock;
extern MI_BOOL                g_bEnableMmuCbBugOn;
extern CamOsAtomic_t          g_atomMmuPrintLog;
extern MI_U64                 g_u64ModulePrintLog;
extern MI_BOOL                g_bShowPrivMmaChunk;
extern MI_BOOL                g_bEnablePrintBacktrace;

void   MDrv_MIU_Protect_PanicOnOff(unsigned char u8On);
int    MI_SYS_Cmdq_GetBufSize(void);
MI_PHY MI_SYS_Cmdq_GetBufPhyAddr(void);

static MI_SYS_Frc_Debug_t g_stDebugFrc;

struct MI_SYS_CmdqBufferInfo_s
{
    MI_PHY                          phy_addr;
    MI_U32                          length;
    MI_S32                          s32CmdqId;
    MI_S32                          s32Pid;
    MI_U32                          u32DevId;
    char                            prefix_name[16];
    MI_BOOL                         bUsed;
    struct MI_SYS_CmdqBufferInfo_s *pPrev;
    struct MI_SYS_CmdqBufferInfo_s *pNext;
};
typedef struct MI_SYS_CmdqBufferInfo_s MI_SYS_CmdqBufferInfo_t;

MI_S32 MI_SYS_Cmd_FrameRateEnableFrc(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv,
                                     void *pUsrData)
{
    g_stDebugFrc.eModId     = -1;
    g_stDebugFrc.u32DevId   = -1;
    g_stDebugFrc.u32PassId  = -1;
    g_stDebugFrc.u32ChnId   = -1;
    g_stDebugFrc.u32PortId  = -1;
    g_stDebugFrc.u32BufType = -1;

    if (argc < 2 || argc > 8)
    {
        handle.OnPrintOut(handle, "input parameters are wrong!\n"
                                  "Switch enable debug FRC:echo debug_frc on [Modid] [Devid] [Chnid] [Passid] [Portid] \"in/out\" > /proc/mi_modules/mi_sys0 \n"
                                  "Switch disable debug FRC:echo debug_frc \"off\" > /proc/mi_modules/mi_sys0 \n");
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }

    while (argc)
    {
        switch (argc)
        {
            case 8:
                if (!memcmp(argv[7], "in", 2))
                {
                    g_stDebugFrc.u32BufType = 0;
                }
                else if (!memcmp(argv[7], "out", 3))
                {
                    g_stDebugFrc.u32BufType = 1;
                }
                else
                {
                    g_stDebugFrc.u32BufType = -1;
                }
                break;
            case 7:
                g_stDebugFrc.u32PortId = CamOsStrtoul((const char *)argv[6], NULL, 10);
                break;
            case 6:
                g_stDebugFrc.u32PassId = CamOsStrtoul((const char *)argv[5], NULL, 10);
                break;
            case 5:
                g_stDebugFrc.u32ChnId = CamOsStrtoul((const char *)argv[4], NULL, 10);
                break;
            case 4:
                g_stDebugFrc.u32DevId = CamOsStrtoul((const char *)argv[3], NULL, 10);
                break;
            case 3:
                g_stDebugFrc.eModId = CamOsStrtoul((const char *)argv[2], NULL, 10);
                break;
            case 2:
                if (!memcmp(argv[1], "off", 3))
                {
                    g_stDebugFrc.bEnableDebugFRC = FALSE;
                    handle.OnPrintOut(handle, "Switch disbable debug FRC\n");
                }
                else if (!memcmp(argv[1], "on", 2))
                {
                    g_stDebugFrc.bEnableDebugFRC = TRUE;
                    handle.OnPrintOut(handle,
                                      "Switch enable debug FRC, Modid:%d, Dev:%d, Chn:%d, Pass:%d, Port:%d, BufType:%d\n",
                                      g_stDebugFrc.eModId, g_stDebugFrc.u32DevId, g_stDebugFrc.u32ChnId,
                                      g_stDebugFrc.u32PassId, g_stDebugFrc.u32PortId, g_stDebugFrc.u32BufType);
                }
                break;
            default:
                break;
        }
        argc--;
    }
    return MI_SUCCESS;
}

MI_BOOL MI_SYS_Cmd_NeedFRC(MI_ModuleId_e mod, MI_U32 dev, MI_U32 chn, MI_U32 pass, MI_U32 port, MI_U32 buf_type)
{
    if (g_stDebugFrc.bEnableDebugFRC && g_stDebugFrc.eModId == mod
        && (g_stDebugFrc.u32DevId == dev || g_stDebugFrc.u32DevId == -1)
        && (g_stDebugFrc.u32ChnId == chn || g_stDebugFrc.u32ChnId == -1)
        && (g_stDebugFrc.u32PassId == pass || g_stDebugFrc.u32PassId == -1)
        && (g_stDebugFrc.u32PortId == port || g_stDebugFrc.u32PortId == -1)
        && (g_stDebugFrc.u32BufType == buf_type || g_stDebugFrc.u32BufType == -1))
    {
        return TRUE;
    }
    return FALSE;
}

void MI_SYS_Cmd_BufInfo(struct MI_SYS_OutputPort_s *pstOutputPort, struct MI_SYS_InputPort_s *pstInputPort,
                        const MI_U8 *s8Msg)
{
    DBG_WRN(167, "-->%s\n", s8Msg);
    DBG_WRN(269, "<--\n");
}

MI_S32 MI_SYS_Cmd_DumpInputportFrcInfo(MI_SYS_DEBUG_HANDLE_t handle, void *pUsrData)
{
    MI_SYS_ModDev_t *   pstModDev = (MI_SYS_ModDev_t *)pUsrData;
    MI_SYS_InputPort_t *pstInputPort;
    MI_U32              u32ChnId;
    MI_U32              u32PortId;
    MI_U32              u32PassId;

    handle.OnPrintOut(handle, "\n%7s%8s%8s%12s%12s%15s%7s%12s%12s%12s\n", "ChnId", "PassId", "PortId", "SrcFrmrate",
                      "DstFrmrate", "GetFrame/Ms", "FPS", "FinishCnt", "RewindCnt", "DropCnt");
    for (u32ChnId = 0; u32ChnId < pstModDev->u32DevChnNum; u32ChnId++)
    {
        for (u32PassId = 0; u32PassId < pstModDev->u32DevPassNum; u32PassId++)
        {
            for (u32PortId = 0; u32PortId < pstModDev->pstDevPasses[u32PassId].u32InputPortNum; u32PortId++)
            {
                pstInputPort = &pstModDev->astDevChn[u32ChnId].astChnPass[u32PassId].pstInputPorts[u32PortId];
                MI_SYS_BUG_ON(289, !pstInputPort);
                if (pstInputPort->bPortEnable)
                {
                    handle.OnPrintOut(handle, "%7d%8d%8d", u32ChnId, u32PassId, u32PortId);

                    handle.OnPrintOut(handle, "%9d/%2d%9d/%2d%10d/%4d%4d.%02d", pstInputPort->stSrcFrmrate.u32Num,
                                      pstInputPort->stSrcFrmrate.u32Den, pstInputPort->stDstFrmrate.u32Num,
                                      pstInputPort->stDstFrmrate.u32Den,
                                      pstInputPort->stRtFRC[E_MI_SYS_FRC_OBTAIN].stFR.u32Num / 1000,
                                      pstInputPort->stRtFRC[E_MI_SYS_FRC_OBTAIN].stFR.u32Den,
                                      pstInputPort->stRtFRC[E_MI_SYS_FRC_OBTAIN].stFR.u32Num
                                          / pstInputPort->stRtFRC[E_MI_SYS_FRC_OBTAIN].stFR.u32Den,
                                      (pstInputPort->stRtFRC[E_MI_SYS_FRC_OBTAIN].stFR.u32Num * 100
                                       / pstInputPort->stRtFRC[E_MI_SYS_FRC_OBTAIN].stFR.u32Den)
                                          % 100);

                    handle.OnPrintOut(handle, "%12d%12d%12d\n", pstInputPort->u32FinishCnt, pstInputPort->u32RewindCnt,
                                      pstInputPort->u32DropCnt);
                }
            }
        }
    }

    if (g_stDebugFrc.bEnableDebugFRC)
    {
        MI_SYS_FRC_TYPE_e index;

        handle.OnPrintOut(handle, "%7s%8s%8s", "ChnId", "PassId", "PortId");
        for (index = E_MI_SYS_FRC_APPLY; index < E_MI_SYS_FRC_MAX; index++)
        {
            handle.OnPrintOut(handle, "    Frame[%d]/Ms FPS[%d]", index, index);
        }
        handle.OnPrintOut(handle, "%12s%12s", "RcAlloc", "RcDispatch");
        handle.OnPrintOut(handle, "\n");

        for (u32ChnId = 0; u32ChnId < pstModDev->u32DevChnNum; u32ChnId++)
        {
            for (u32PassId = 0; u32PassId < pstModDev->u32DevPassNum; u32PassId++)
            {
                for (u32PortId = 0; u32PortId < pstModDev->pstDevPasses[u32PassId].u32InputPortNum; u32PortId++)
                {
                    pstInputPort = &pstModDev->astDevChn[u32ChnId].astChnPass[u32PassId].pstInputPorts[u32PortId];
                    MI_SYS_BUG_ON(331, !pstInputPort);
                    if (pstInputPort->bPortEnable)
                    {
                        handle.OnPrintOut(handle, "%7d%8d%8d", u32ChnId, u32PassId, u32PortId);

                        for (index = E_MI_SYS_FRC_APPLY; index < E_MI_SYS_FRC_MAX; index++)
                        {
                            handle.OnPrintOut(handle, "%10d/%4d%4d.%02d",
                                              pstInputPort->stRtFRC[index].stFR.u32Num / 1000,
                                              pstInputPort->stRtFRC[index].stFR.u32Den,
                                              pstInputPort->stRtFRC[index].stFR.u32Num
                                                  / pstInputPort->stRtFRC[index].stFR.u32Den,
                                              (pstInputPort->stRtFRC[index].stFR.u32Num * 100
                                               / pstInputPort->stRtFRC[index].stFR.u32Den)
                                                  % 100);
                        }

                        handle.OnPrintOut(handle, "%12d%12d", pstInputPort->u32BufRcParamAlloc,
                                          pstInputPort->u32BufRcParamDispatch);

                        handle.OnPrintOut(handle, "\n");
                    }
                }
            }
        }
    }
    return MI_SUCCESS;
}

MI_S32 MI_SYS_Cmd_DumpOutputportFrcInfo(MI_SYS_DEBUG_HANDLE_t handle, void *pUsrData)
{
    MI_SYS_ModDev_t *    pstModDev = (MI_SYS_ModDev_t *)pUsrData;
    MI_SYS_OutputPort_t *pstOutputPort;
    MI_U32               u32ChnId;
    MI_U32               u32PortId;
    MI_U32               u32PassId;

    handle.OnPrintOut(handle, "%7s%8s%8s%15s%7s%12s%12s%15s%12s\n", "ChnId", "PassId", "PortId", "GetFrame/Ms", "FPS",
                      "FinishCnt", "RewindCnt", "GetTotalCnt", "GetOkCnt");
    for (u32ChnId = 0; u32ChnId < pstModDev->u32DevChnNum; u32ChnId++)
    {
        for (u32PassId = 0; u32PassId < pstModDev->u32DevPassNum; u32PassId++)
        {
            for (u32PortId = 0; u32PortId < pstModDev->pstDevPasses[u32PassId].u32OutputPortNum; u32PortId++)
            {
                pstOutputPort = &pstModDev->astDevChn[u32ChnId].astChnPass[u32PassId].pstOutputPorts[u32PortId];
                MI_SYS_BUG_ON(374, !pstOutputPort);
                if (pstOutputPort->bPortEnable)
                {
                    handle.OnPrintOut(handle, "%7d%8d%8d", u32ChnId, u32PassId, u32PortId);

                    handle.OnPrintOut(handle, "%10d/%4d%4d.%02d",
                                      pstOutputPort->stRtFRC[E_MI_SYS_FRC_OBTAIN].stFR.u32Num / 1000,
                                      pstOutputPort->stRtFRC[E_MI_SYS_FRC_OBTAIN].stFR.u32Den,
                                      pstOutputPort->stRtFRC[E_MI_SYS_FRC_OBTAIN].stFR.u32Num
                                          / pstOutputPort->stRtFRC[E_MI_SYS_FRC_OBTAIN].stFR.u32Den,
                                      (pstOutputPort->stRtFRC[E_MI_SYS_FRC_OBTAIN].stFR.u32Num * 100
                                       / pstOutputPort->stRtFRC[E_MI_SYS_FRC_OBTAIN].stFR.u32Den)
                                          % 100);

                    handle.OnPrintOut(handle, "%12d%12d%15d%12d\n", pstOutputPort->u32FinishCnt,
                                      pstOutputPort->u32RewindCnt, pstOutputPort->u32GetTotalCnt,
                                      pstOutputPort->u32GetOkCnt);
                }
            }
        }
    }

    if (g_stDebugFrc.bEnableDebugFRC)
    {
        MI_SYS_FRC_TYPE_e index;

        handle.OnPrintOut(handle, "%7s%8s%8s", "ChnId", "PassId", "PortId");
        for (index = E_MI_SYS_FRC_APPLY; index < E_MI_SYS_FRC_MAX; index++)
        {
            handle.OnPrintOut(handle, "    Frame[%d]/Ms FPS[%d]", index, index);
        }
        handle.OnPrintOut(handle, "\n");

        for (u32ChnId = 0; u32ChnId < pstModDev->u32DevChnNum; u32ChnId++)
        {
            for (u32PassId = 0; u32PassId < pstModDev->u32DevPassNum; u32PassId++)
            {
                for (u32PortId = 0; u32PortId < pstModDev->pstDevPasses[u32PassId].u32OutputPortNum; u32PortId++)
                {
                    pstOutputPort = &pstModDev->astDevChn[u32ChnId].astChnPass[u32PassId].pstOutputPorts[u32PortId];
                    MI_SYS_BUG_ON(414, !pstOutputPort);
                    if (pstOutputPort->bPortEnable)
                    {
                        handle.OnPrintOut(handle, "%7d%8d%8d", u32ChnId, u32PassId, u32PortId);

                        for (index = E_MI_SYS_FRC_APPLY; index < E_MI_SYS_FRC_MAX; index++)
                        {
                            handle.OnPrintOut(handle, "%10d/%4d%4d.%02d",
                                              pstOutputPort->stRtFRC[index].stFR.u32Num / 1000,
                                              pstOutputPort->stRtFRC[index].stFR.u32Den,
                                              pstOutputPort->stRtFRC[index].stFR.u32Num
                                                  / pstOutputPort->stRtFRC[index].stFR.u32Den,
                                              (pstOutputPort->stRtFRC[index].stFR.u32Num * 100
                                               / pstOutputPort->stRtFRC[index].stFR.u32Den)
                                                  % 100);
                        }

                        handle.OnPrintOut(handle, "\n");
                    }
                }
            }
        }
    }
    return MI_SUCCESS;
}

MI_S32 MI_SYS_Cmd_SramInfo(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_SYS_ModDev_t *       pstModDev;
    struct CamOsListHead_t *pos;
    MI_U8                   moduleName[24];

    CamOsTsemDown(&g_miSysGlobalDevListSemlock);
    handle.OnPrintOut(handle, "Dump Sram Info:\n");
    handle.OnPrintOut(handle, "%9s%8s%14s%11s%8s%13s%13s\n", "Module", "DevId", "phySramAddr", "SramSize", "eSram",
                      "SramStatus", "IsAllocDev");
    CAM_OS_LIST_FOR_EACH(pos, &g_miSysGlobalDevList)
    {
        pstModDev = CAM_OS_CONTAINER_OF(pos, MI_SYS_ModDev_t, listModDev);
        MI_SYS_BUG_ON(458, !pstModDev);
        if (pstModDev->stDevSramInfo.phySramAddr != (MI_PHY)-1)
        {
            memset(moduleName, 0, sizeof(moduleName));
            MI_COMMON_ModuleIdToPrefixName(pstModDev->eModuleId, moduleName);
            handle.OnPrintOut(handle, "%9s%8d%14llx%11x", moduleName, pstModDev->u32DevId,
                              pstModDev->stDevSramInfo.phySramAddr, pstModDev->stDevSramInfo.u32SramSize);
            handle.OnPrintOut(handle, "%8d%13d%13d\n", pstModDev->stDevSramInfo.eSram,
                              pstModDev->stDevSramInfo.eSramStatus, pstModDev->stDevSramInfo.bIsAllocDev);
        }
    }
    handle.OnPrintOut(handle, "Dump Use PreDevSram Info:\n");
    handle.OnPrintOut(handle, "%9s%8s%14s%11s%8s%13s\n", "Module", "DevId", "phySramAddr", "SramSize", "eSram",
                      "SramStatus");
    CAM_OS_LIST_FOR_EACH(pos, &g_miSysGlobalDevList)
    {
        pstModDev = CAM_OS_CONTAINER_OF(pos, MI_SYS_ModDev_t, listModDev);
        MI_SYS_BUG_ON(476, !pstModDev);
        if (pstModDev->stDevSramInfo.stUsePreDevSraminfo.phySramAddr != (MI_PHY)-1)
        {
            memset(moduleName, 0, sizeof(moduleName));
            MI_COMMON_ModuleIdToPrefixName(pstModDev->eModuleId, moduleName);
            handle.OnPrintOut(handle, "%9s%8d%14llx%11x", moduleName, pstModDev->u32DevId,
                              pstModDev->stDevSramInfo.stUsePreDevSraminfo.phySramAddr,
                              pstModDev->stDevSramInfo.stUsePreDevSraminfo.u32SramSize);
            handle.OnPrintOut(handle, "%8d%13d\n", pstModDev->stDevSramInfo.stUsePreDevSraminfo.eSram,
                              pstModDev->stDevSramInfo.stUsePreDevSraminfo.eSramStatus);
        }
    }
    CamOsTsemUp(&g_miSysGlobalDevListSemlock);
    return MI_SUCCESS;
}

MI_S32 MI_SYS_Cmd_ProcShowThreads(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv,
                                  void *pUsrData)
{
    if (argc != 1)
    {
        handle.OnPrintOut(handle, "input parameters are wrong!\nShow thread info:echo show_threads > /proc/mi_modules/mi_sys/mi_sys0\n");
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    else
    {
        struct task_struct *g, *p;

        printk(KERN_INFO "  task                PC stack   pid father\n");
        for_each_process_thread(g, p)
        {
            MI_SYS_Proc_ShowTask(p);
        }
    }
    return MI_SUCCESS;
}

MI_S32 MI_SYS_Cmd_SetOuputPortDepth(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv,
                                    void *pUsrData)
{
    MI_ModuleId_e        eModuleId     = E_MI_MODULE_ID_MAX;
    MI_SYS_ModDev_t *    pstModDev     = NULL;
    MI_SYS_ChnPass_t *   pstChnPass    = NULL;
    MI_SYS_OutputPort_t *pstOutputPort = NULL;
    MI_U32               u32DebugDevId = 0, u32PassId = 0, u32ChnId = 0, u32OutputId = 0;
    MI_U32               u32UserFrameDepth = 0, u32BufQueueDepth = 0;

    if (argc > 7)
    {
        eModuleId         = (MI_U8)CamOsStrtoul((const char *)argv[1], NULL, 10);
        u32DebugDevId     = CamOsStrtoul((const char *)argv[2], NULL, 10);
        u32ChnId          = CamOsStrtoul((const char *)argv[3], NULL, 10);
        u32PassId         = CamOsStrtoul((const char *)argv[4], NULL, 10);
        u32OutputId       = CamOsStrtoul((const char *)argv[5], NULL, 10);
        u32UserFrameDepth = CamOsStrtoul((const char *)argv[6], NULL, 10);
        u32BufQueueDepth  = CamOsStrtoul((const char *)argv[7], NULL, 10);

        if (eModuleId < E_MI_MODULE_ID_MAX)
        {
            pstModDev = _MI_SYS_IMPL_GetModDevInfoById(eModuleId, u32DebugDevId);
            if (pstModDev && u32ChnId < pstModDev->u32DevChnNum && u32PassId < pstModDev->u32DevPassNum)
            {
                pstChnPass = &pstModDev->astDevChn[u32ChnId].astChnPass[u32PassId];
                if (u32OutputId < pstChnPass->u32OutputPortNum)
                {
                    pstOutputPort                          = &pstChnPass->pstOutputPorts[u32OutputId];
                    pstOutputPort->u32UsrFifoCount         = u32UserFrameDepth;
                    pstOutputPort->u32OutputPortBufCntQuota = u32BufQueueDepth;
                    return MI_SUCCESS;
                }
            }
        }
    }

    handle.OnPrintOut(handle, "input parameters are wrong!\narg[1] = %d ,arg[2] = %d , arg[3] = %d , arg[4] = %d , arg[5] = %d , arg[6] = %d , arg[7] = %d \nEx:echo set_ouputport_depth [Modid] [Devid] [Chnid] [Passid] [Portid] u32UserFrameDepth u32BufQueueDepth > /proc/mi_modules/mi_sys/mi_sys0 \n",
                      eModuleId, u32DebugDevId, u32ChnId, u32PassId, u32OutputId, u32UserFrameDepth, u32BufQueueDepth);
    return MI_ERR_SYS_ILLEGAL_PARAM;
}

MI_S32 MI_SYS_Cmd_SetModuleDevWorkThreadPriority(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc,
                                                 MI_U8 **argv, void *pUsrData)
{
    MI_ModuleId_e    eModuleId     = E_MI_MODULE_ID_MAX;
    MI_U32           u32DebugDevId = 0;
    MI_SYS_ModDev_t *pstModDev     = NULL;
    MI_U32           u32Priority   = 0;
    int              i;

    if (argc > 3)
    {
        eModuleId     = (MI_U8)CamOsStrtoul((const char *)argv[1], NULL, 10);
        u32DebugDevId = CamOsStrtoul((const char *)argv[2], NULL, 10);
        u32Priority   = CamOsStrtoul((const char *)argv[3], NULL, 10);

        if (eModuleId < E_MI_MODULE_ID_MAX)
        {
            if (eModuleId == E_MI_MODULE_ID_SYS)
            {
                struct task_struct *p, *g;
                MI_U32              u32pid = u32DebugDevId;

                for_each_process_thread(g, p)
                {
                    if (p->pid == u32pid)
                    {
                        CamOsThreadChangePriority((CamOsThread)p, u32Priority);
                        break;
                    }
                }
            }
            else
            {
                pstModDev = _MI_SYS_IMPL_GetModDevInfoById(eModuleId, u32DebugDevId);
                if (!pstModDev)
                {
                    goto err;
                }
                u32Priority = u32Priority >= 100 ? 100 : u32Priority;
                for (i = 0; i < pstModDev->u32DevPassNum; i++)
                {
                    CamOsThread thread;

                    thread = pstModDev->pstDevPasses[i].main_worker_thread_handle;
                    if (thread)
                    {
                        CamOsThreadChangePriority(thread, u32Priority);
                    }
                    thread = pstModDev->pstDevPasses[i].async_output_thread_handle;
                    if (thread)
                    {
                        CamOsThreadChangePriority(thread, u32Priority);
                    }
                }
            }
            return MI_SUCCESS;
        }
    }

err:
    handle.OnPrintOut(handle, "input parameters are wrong!\narg[1] = %d ,arg[2] = %d , arg[3] = %d \nEx :echo set_thread_priority [Modid] [Devid] [u32Priority] > /proc/mi_modules/mi_sys/mi_sys0 \n",
                      eModuleId, u32DebugDevId, u32Priority);
    return MI_ERR_SYS_ILLEGAL_PARAM;
}

MI_S32 MI_SYS_Cmd_SetDevWorkThreadAffinityByPid(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv,
                                                void *pUsrData)
{
    MI_S32 s32Pid      = 0;
    MI_U16 u16Affinity = 0;

    if (argc > 2)
    {
        struct task_struct *p, *g;

        s32Pid      = CamOsStrtoul((const char *)argv[1], NULL, 10);
        u16Affinity = CamOsStrtoul((const char *)argv[2], NULL, 10);

        for_each_process_thread(g, p)
        {
            if (p->pid == s32Pid)
            {
                if (u16Affinity)
                {
                    CamOsCpuMask_t stMask;
                    MI_U16         bit      = 0;
                    MI_U16         u16Value = u16Affinity;

                    CamOsCpumaskClearAll(&stMask);
                    while (u16Value)
                    {
                        if (u16Value & 1)
                        {
                            CamOsCpumaskSetCpu(bit, &stMask);
                        }
                        u16Value >>= 1;
                        bit++;
                    }
                    CamOsThreadSetAffinity((CamOsThread)p, &stMask);
                }
                break;
            }
        }
        return MI_SUCCESS;
    }

    handle.OnPrintOut(handle, "input parameters are wrong!\narg[1] = %d ,arg[2] = %d \nEx :echo set_thread_affinity [pid] [u16cpuMask] > /proc/mi_modules/mi_sys/mi_sys0 \n",
                      s32Pid, u16Affinity);
    return MI_ERR_SYS_ILLEGAL_PARAM;
}

MI_S32 MI_SYS_Cmd_DumpAllModuleInfo(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *private)
{
    struct CamOsListHead_t *pos;
    MI_SYS_ModDev_t *       pstModDev;
    MI_SYS_DevChn_t *       pstDevChn;
    MI_U32                  i;
    MI_BOOL                 bPrintModuleInfo;

    CamOsTsemDown(&g_miSysGlobalDevListSemlock);
    CAM_OS_LIST_FOR_EACH(pos, &g_miSysGlobalDevList)
    {
        pstModDev = CAM_OS_CONTAINER_OF(pos, MI_SYS_ModDev_t, listModDev);
        if (!pstModDev)
        {
            continue;
        }
        bPrintModuleInfo = TRUE;
        for (i = 0; i < pstModDev->u32DevChnNum; i++)
        {
            pstDevChn = &pstModDev->astDevChn[i];
            if (!pstDevChn->bChnEnable)
            {
                continue;
            }
            if (bPrintModuleInfo)
            {
                char moduleName[12];

                memset(moduleName, 0, sizeof(moduleName));
                MI_COMMON_ModuleIdToPrefixName(pstModDev->eModuleId, moduleName);
                handle.OnPrintOut(handle, "-------------module: %s   devId:%d  ------------\n", moduleName,
                                  pstModDev->u32DevId);
                handle.OnPrintOut(handle, "chn pre  suc     busy     drop  Enq  run     done    retry     drop      bar checkin  run     done    retry     drop checkout  run     done    retry     drop\n");
            }
            handle.OnPrintOut(handle, "%2d%10x%9x%9x%10x%9x%9x%9x%9x%13x%9x%9x%9x%14x%9x%9x%9x\n",
                              pstDevChn->u32ChannelId, pstDevChn->au32PreTaskCnt[0], pstDevChn->au32PreTaskCnt[1],
                              pstDevChn->au32PreTaskCnt[2], pstDevChn->au32EnqTaskCnt[0], pstDevChn->au32EnqTaskCnt[1],
                              pstDevChn->au32EnqTaskCnt[2], pstDevChn->au32EnqTaskCnt[3], pstDevChn->u32BarrierTaskCnt,
                              pstDevChn->au32CheckInputTaskCnt[0], pstDevChn->au32CheckInputTaskCnt[1],
                              pstDevChn->au32CheckInputTaskCnt[2], pstDevChn->au32CheckInputTaskCnt[3],
                              pstDevChn->au32CheckOutputTaskCnt[0], pstDevChn->au32CheckOutputTaskCnt[1],
                              pstDevChn->au32CheckOutputTaskCnt[2], pstDevChn->au32CheckOutputTaskCnt[3]);
            bPrintModuleInfo = FALSE;
        }
    }
    CamOsTsemUp(&g_miSysGlobalDevListSemlock);
    return MI_SUCCESS;
}

MI_S32 MI_SYS_Cmd_SetMaxEnqueueTasks(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevIdd, MI_U8 argc, MI_U8 **argv,
                                     void *pUsrData)
{
    MI_ModuleId_e     eModuleId;
    MI_U32            u32DevId;
    MI_S32            s32PassId;
    MI_U32            u32ChannelId;
    MI_U32            u32Value;
    MI_SYS_ChnPass_t *pChnPass = NULL;
    MI_BOOL           bFind    = FALSE;

    if (argc == 6)
    {
        struct CamOsListHead_t *pos;
        MI_SYS_ModDev_t *       pstModDev;
        MI_SYS_DevChn_t *       pstDevChn;
        MI_U32                  i;

        eModuleId    = CamOsStrtoul((const char *)argv[1], NULL, 10);
        u32DevId     = CamOsStrtoul((const char *)argv[2], NULL, 10);
        s32PassId    = CamOsStrtoul((const char *)argv[3], NULL, 10);
        u32ChannelId = CamOsStrtoul((const char *)argv[4], NULL, 10);
        u32Value     = CamOsStrtoul((const char *)argv[5], NULL, 10);

        CamOsTsemDown(&g_miSysGlobalDevListSemlock);
        CAM_OS_LIST_FOR_EACH(pos, &g_miSysGlobalDevList)
        {
            pstModDev = CAM_OS_CONTAINER_OF(pos, MI_SYS_ModDev_t, listModDev);
            if (!pstModDev || pstModDev->eModuleId != eModuleId || pstModDev->u32DevId != u32DevId)
            {
                continue;
            }
            for (i = 0; i < pstModDev->u32DevChnNum; i++)
            {
                MI_S32 j;

                if (i != u32ChannelId)
                {
                    continue;
                }
                pstDevChn = &pstModDev->astDevChn[i];
                for (j = 0; j < pstModDev->u32DevPassNum; j++)
                {
                    if (j == s32PassId)
                    {
                        MI_SYS_ChnPass_t *       pstChnPass = &pstDevChn->astChnPass[j];
                        struct MI_SYS_DevPass_s *pstDevPass = pstChnPass->pstDevPass;

                        pstChnPass->u8MaxEnqueueTasks = u32Value;
                        pChnPass                      = pstChnPass;
                        CamOsPrintf("found module id[%u] dev id[%u] pass id[%u] channel id[%d] u8MaxEnqueueTasks[%u]\n",
                                    pstDevPass->pstModDev->eModuleId, pstDevPass->pstModDev->u32DevId,
                                    pstDevPass->s32PassId, pChnPass->pstDevChn->u32ChannelId,
                                    pChnPass->u8MaxEnqueueTasks);
                        bFind = TRUE;
                        goto exit;
                    }
                }
            }
        }
exit:
        CamOsTsemUp(&g_miSysGlobalDevListSemlock);
        handle.OnPrintOut(handle, "eModuleId: %u.\n", eModuleId);
        handle.OnPrintOut(handle, "u32DevId: %u.\n", u32DevId);
        handle.OnPrintOut(handle, "s32PassId: %u.\n", s32PassId);
        handle.OnPrintOut(handle, "u32ChannelId: %u.\n", u32ChannelId);
        handle.OnPrintOut(handle, "u32Value: %u.\n", u32Value);
        if (bFind)
        {
            return MI_SUCCESS;
        }
        handle.OnPrintOut(handle, "not found chnpass.\n");
    }

    handle.OnPrintOut(handle, "input parameters are wrong!\nargc : %d\nEx :echo set_Max_EnqTasks <eModuleId> <u32DevId> <s32PassId> <u32ChannelId> <EnqTasksNum> > /proc/mi_modules/mi_sys/mi_sys0 \n",
                      argc);
    return MI_ERR_SYS_ILLEGAL_PARAM;
}

MI_S32 MI_SYS_Cmd_MprotectSetBugon(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv,
                                   void *pUsrData)
{
    MI_U8 u8FuncId;
    MI_U8 u8Value;

    if (argc == 3)
    {
        u8FuncId = CamOsStrtoul((const char *)argv[1], NULL, 10);
        u8Value  = CamOsStrtoul((const char *)argv[2], NULL, 10);
        switch (u8FuncId)
        {
            case 1:
                handle.OnPrintOut(handle, "\nmiu protect Bugon %s.\n", u8Value ? "on" : "off");
                MDrv_MIU_Protect_PanicOnOff(u8Value);
                return MI_SUCCESS;
            case 2:
                handle.OnPrintOut(handle, "\nmmu irq Bugon %s.\n", u8Value ? "on" : "off");
                g_bEnableMmuCbBugOn = u8Value ? TRUE : FALSE;
                return MI_SUCCESS;
            default:
                break;
        }
    }

    handle.OnPrintOut(handle, "input parameters are wrong!\nargc : %d\nEx disable miu protect bug on :echo mprotect_setBugOn 1 0 > /proc/mi_modules/mi_sys/mi_sys0 \nEx disable mmu irq bug on :echo mprotect_setBugOn 2 0 > /proc/mi_modules/mi_sys/mi_sys0 \n",
                      argc);
    return MI_ERR_SYS_ILLEGAL_PARAM;
}

MI_S32 MI_SYS_Cmd_DebugMmu(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_U32 u32debuglog = 0;

    if (argc <= 2)
    {
        handle.OnPrintOut(handle, "input parameters are wrong!\nEx :echo debug_mmu [addsize_before] or [addsize_after] [size] > /proc/mi_modules/mi_sys/mi_sys0 \n");
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }

    if (!strcmp((char *)argv[1], "debug_log"))
    {
        MI_U32 u32Value = CamOsStrtoul((char *)argv[2], NULL, 0);

        u32debuglog         = u32Value ? 7 : 0;
        g_u64ModulePrintLog = u32Value ? 0xffffffff : 0;
        if (u32debuglog && argc > 3)
        {
            u32Value = CamOsStrtoul((char *)argv[3], NULL, 0);
            if (!u32Value)
            {
                u32debuglog &= ~2;
            }
            if (argc > 4)
            {
                u32Value = CamOsStrtoul((char *)argv[4], NULL, 0);
                if (!u32Value)
                {
                    u32debuglog &= ~4;
                }
                if (argc > 5)
                {
                    MI_U64         u64ModuleId = 0;
                    char *         ps8After    = NULL;
                    char *         dString     = NULL;
                    int            i;
                    unsigned short moduleId;
                    char *         pModuleList = (char *)argv[5];

                    for (i = 0; i < 16; i++)
                    {
                        dString = strsep(&pModuleList, ",");
                        if (!dString)
                        {
                            break;
                        }
                        moduleId = CamOsStrtoul(dString, &ps8After, 0);
                        CamOsPrintf("index: %d module_id :%d\n", i, moduleId);
                        if (moduleId < E_MI_MODULE_ID_MAX)
                        {
                            u64ModuleId |= 1 << moduleId;
                        }
                    }
                    g_u64ModulePrintLog = u64ModuleId;
                }
            }
        }
        CamOsAtomicSet(&g_atomMmuPrintLog, u32debuglog);
    }
    return MI_SUCCESS;
}

MI_S32 MI_SYS_Cmd_EnablePrintBacktrace(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv,
                                       void *pUsrData)
{
    MI_U32 u32Value;

    if (argc != 2)
    {
        handle.OnPrintOut(handle, "input parameters are wrong!\nargc : %d\nEx :echo enable_backtrace 1 or 0 > /proc/mi_modules/mi_sys/mi_sys0 \n",
                          argc);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    u32Value                = CamOsStrtoul((const char *)argv[1], NULL, 10);
    g_bEnablePrintBacktrace = u32Value ? TRUE : FALSE;
    return MI_SUCCESS;
}

MI_S32 MI_SYS_Cmd_CmdqMemDumpInfo(MI_SYS_DEBUG_HANDLE_t handle)
{
    MI_SYS_ModDev_t *        pstModDev = NULL;
    MI_SYS_DevChn_t *        pstDevChn = NULL;
    struct CamOsListHead_t * pos, *q;
    MI_U8                    i;
    char                     prefix_name[16] = "mi_sys";
    int                      cmdqFreeBufSzie;
    int                      cmdqTotalBufSzie;
    MI_U32                   u32CmdqIdMark = 0;
    struct CamOsListHead_t   mi_sys_cmdq_buf_list;
    MI_SYS_CmdqBufferInfo_t *pstCmdqBufInfo       = NULL;
    MI_SYS_CmdqBufferInfo_t *pstCmdqBufInfoHead   = NULL;
    MI_SYS_CmdqBufferInfo_t *pstCmdqBufInfoCursor = NULL;
    MI_BOOL                  bExchange            = FALSE;
    MI_PHY                   cmdqBufPhyAddrStart;
    char                     addr[12]        = {0};
    MI_BOOL                  bEnableMmu      = FALSE;
    MI_SYS_Mma_Allocator_t * pstMmaAllocator = NULL;

    CamOsTsemDown(&g_mmaListSemlock);
    CAM_OS_LIST_FOR_EACH_SAFE(pos, q, &g_mmaHeapList)
    {
        pstMmaAllocator = CAM_OS_CONTAINER_OF(pos, MI_SYS_Mma_Allocator_t, list);
        if (!pstMmaAllocator)
        {
            continue;
        }
        bEnableMmu = pstMmaAllocator->mmu_start_addr ? TRUE : FALSE;
        break;
    }
    CamOsTsemUp(&g_mmaListSemlock);

    sprintf(addr, "%s_start", bEnableMmu ? "vpa" : "pa");
    handle.OnPrintOut(handle, "\n(CMDMEM)sub_chunk_mgr:\n");
    handle.OnPrintOut(handle, "%20s%20s%20s\n", addr, "length", "avail");
    CAM_OS_INIT_LIST_HEAD(&mi_sys_cmdq_buf_list);
    cmdqFreeBufSzie     = MI_SYS_Cmdq_GetBufSize();
    cmdqTotalBufSzie    = MI_SYS_Cmdq_GetBufSize();
    cmdqBufPhyAddrStart = MI_SYS_Cmdq_GetBufPhyAddr();
    pstCmdqBufInfoHead  = (MI_SYS_CmdqBufferInfo_t *)CamOsMemAlloc(sizeof(MI_SYS_CmdqBufferInfo_t));
    memset(pstCmdqBufInfoHead, 0, sizeof(MI_SYS_CmdqBufferInfo_t));
    pstCmdqBufInfoCursor = pstCmdqBufInfoHead;

    CamOsTsemDown(&g_miSysGlobalDevListSemlock);
    CAM_OS_LIST_FOR_EACH(pos, &g_miSysGlobalDevList)
    {
        pstModDev = CAM_OS_CONTAINER_OF(pos, MI_SYS_ModDev_t, listModDev);
        MI_SYS_BUG_ON(1052, !pstModDev);
        for (i = 0; i < pstModDev->u32DevPassNum; i++)
        {
            if (!pstModDev->pstDevPasses[i].pstLastCmdQ)
            {
                continue;
            }
#define CMDQ_PRIV                                                                                            \
    ((CmdqInterfacePriv_t *)((MHAL_CMDQ_CmdqInterface_t *)pstModDev->pstDevPasses[i].pstLastCmdQ->pstInterfaceData) \
         ->pCtx)
            pstCmdqBufInfo = (MI_SYS_CmdqBufferInfo_t *)CamOsMemAlloc(sizeof(MI_SYS_CmdqBufferInfo_t));
            memset(pstCmdqBufInfo, 0, sizeof(MI_SYS_CmdqBufferInfo_t));
            MI_COMMON_ModuleIdToPrefixName(pstModDev->eModuleId, prefix_name);
            strncpy(pstCmdqBufInfo->prefix_name, prefix_name, sizeof(pstCmdqBufInfo->prefix_name));
            if (pstModDev->pstDevPasses[i].pstLastNeedToBarrierChnPass)
            {
                pstDevChn = pstModDev->pstDevPasses[i].pstLastNeedToBarrierChnPass->pstDevChn;
            }
            if (pstDevChn)
            {
                pstCmdqBufInfo->s32Pid = pstDevChn->s32Pid;
            }
            pstCmdqBufInfo->bUsed      = CMDQ_PRIV->bUsed;
            pstCmdqBufInfo->phy_addr   = CMDQ_PRIV->tCmdqBuf.BufPhy;
            pstCmdqBufInfo->length     = CMDQ_PRIV->tCmdqBuf.nBufSize;
            pstCmdqBufInfo->s32CmdqId  = pstModDev->pstDevPasses[i].pstLastCmdQ->s32CmdqId;
            pstCmdqBufInfo->u32DevId   = pstModDev->u32DevId;
            pstCmdqBufInfoCursor->pNext = pstCmdqBufInfo;
            pstCmdqBufInfo->pPrev       = pstCmdqBufInfoCursor;
            pstCmdqBufInfoCursor        = pstCmdqBufInfo;
            if (!(u32CmdqIdMark & (1 << pstModDev->pstDevPasses[i].pstLastCmdQ->s32CmdqId)))
            {
                cmdqFreeBufSzie -= CMDQ_PRIV->tCmdqBuf.nBufSize;
            }
            u32CmdqIdMark |= 1 << pstModDev->pstDevPasses[i].pstLastCmdQ->s32CmdqId;
#undef CMDQ_PRIV
        }
    }
    CamOsTsemUp(&g_miSysGlobalDevListSemlock);

    pstCmdqBufInfoCursor = pstCmdqBufInfoHead->pNext;
    while (pstCmdqBufInfoCursor)
    {
        if (!pstCmdqBufInfoCursor->pNext)
        {
            pstCmdqBufInfoCursor = pstCmdqBufInfoHead->pNext;
            if (!bExchange)
            {
                break;
            }
            bExchange = FALSE;
        }
        pstCmdqBufInfo = pstCmdqBufInfoCursor->pNext;
        if (pstCmdqBufInfoCursor->phy_addr > pstCmdqBufInfo->phy_addr)
        {
            pstCmdqBufInfoCursor->pPrev->pNext = pstCmdqBufInfo;
            pstCmdqBufInfoCursor->pNext        = pstCmdqBufInfo->pNext;
            if (pstCmdqBufInfoCursor->pNext)
            {
                pstCmdqBufInfoCursor->pNext->pPrev = pstCmdqBufInfoCursor;
            }
            pstCmdqBufInfo->pPrev       = pstCmdqBufInfoCursor->pPrev;
            pstCmdqBufInfo->pNext       = pstCmdqBufInfoCursor;
            pstCmdqBufInfoCursor->pPrev = pstCmdqBufInfo;
            bExchange                   = TRUE;
        }
        else
        {
            pstCmdqBufInfoCursor = pstCmdqBufInfo;
        }
    }

    pstCmdqBufInfoCursor = pstCmdqBufInfoHead->pNext;
    while (pstCmdqBufInfoCursor && pstCmdqBufInfoCursor->pNext)
    {
        if (pstCmdqBufInfoCursor->phy_addr + pstCmdqBufInfoCursor->length < pstCmdqBufInfoCursor->pNext->phy_addr
            || cmdqBufPhyAddrStart < pstCmdqBufInfoHead->pNext->phy_addr)
        {
            pstCmdqBufInfo = (MI_SYS_CmdqBufferInfo_t *)CamOsMemAlloc(sizeof(MI_SYS_CmdqBufferInfo_t));
            memset(pstCmdqBufInfo, 0, sizeof(MI_SYS_CmdqBufferInfo_t));
            if (cmdqBufPhyAddrStart < pstCmdqBufInfoHead->pNext->phy_addr)
            {
                pstCmdqBufInfo->length           = pstCmdqBufInfoHead->pNext->phy_addr - cmdqBufPhyAddrStart;
                pstCmdqBufInfo->phy_addr         = cmdqBufPhyAddrStart;
                pstCmdqBufInfo->pPrev            = pstCmdqBufInfoHead;
                pstCmdqBufInfo->pNext            = pstCmdqBufInfoHead->pNext;
                pstCmdqBufInfoHead->pNext->pPrev = pstCmdqBufInfo;
                pstCmdqBufInfoHead->pNext        = pstCmdqBufInfo;
            }
            else
            {
                pstCmdqBufInfo->length = pstCmdqBufInfoCursor->pNext->phy_addr - pstCmdqBufInfoCursor->phy_addr
                                         - pstCmdqBufInfoCursor->length;
                pstCmdqBufInfo->phy_addr           = pstCmdqBufInfoCursor->phy_addr + pstCmdqBufInfoCursor->length;
                pstCmdqBufInfo->pPrev              = pstCmdqBufInfoCursor;
                pstCmdqBufInfo->pNext              = pstCmdqBufInfoCursor->pNext;
                pstCmdqBufInfoCursor->pNext->pPrev = pstCmdqBufInfo;
                pstCmdqBufInfoCursor->pNext        = pstCmdqBufInfo;
                pstCmdqBufInfoCursor               = pstCmdqBufInfo->pNext;
            }
            strncpy(pstCmdqBufInfo->prefix_name, "NA", sizeof(pstCmdqBufInfo->prefix_name));
            pstCmdqBufInfo->s32CmdqId = -1;
            pstCmdqBufInfo->s32Pid    = -1;
        }
        else
        {
            pstCmdqBufInfoCursor = pstCmdqBufInfoCursor->pNext;
        }

        if (!pstCmdqBufInfoCursor->pNext)
        {
            pstCmdqBufInfo = (MI_SYS_CmdqBufferInfo_t *)CamOsMemAlloc(sizeof(MI_SYS_CmdqBufferInfo_t));
            memset(pstCmdqBufInfo, 0, sizeof(MI_SYS_CmdqBufferInfo_t));
            strncpy(pstCmdqBufInfo->prefix_name, "NA", sizeof(pstCmdqBufInfo->prefix_name));
            pstCmdqBufInfo->s32CmdqId = -1;
            pstCmdqBufInfo->s32Pid    = -1;
            pstCmdqBufInfo->length    = cmdqBufPhyAddrStart + cmdqTotalBufSzie - pstCmdqBufInfoCursor->length
                                     - pstCmdqBufInfoCursor->phy_addr;
            pstCmdqBufInfo->phy_addr    = pstCmdqBufInfoCursor->phy_addr + pstCmdqBufInfoCursor->length;
            pstCmdqBufInfoCursor->pNext = pstCmdqBufInfo;
            pstCmdqBufInfo->pPrev       = pstCmdqBufInfoCursor;
            pstCmdqBufInfoCursor        = pstCmdqBufInfo;
        }
    }

    handle.OnPrintOut(handle, "%20llx%20x%20x\n", cmdqBufPhyAddrStart, cmdqTotalBufSzie, cmdqFreeBufSzie);
    pstCmdqBufInfoCursor = pstCmdqBufInfoHead->pNext;
    if (pstCmdqBufInfoCursor)
    {
        handle.OnPrintOut(handle, "\n%20s\n", "          ------------------------------------------------------------------------------------------------------------------");
        handle.OnPrintOut(handle, "%20s%20s%20s%20s%20s%20s\n", "offset", "length", "used_flag", "cmdq_id", "pid",
                          "ModDev");
        while (pstCmdqBufInfoCursor)
        {
            if (!strncmp("NA", pstCmdqBufInfoCursor->prefix_name, strlen(pstCmdqBufInfoCursor->prefix_name)))
            {
                handle.OnPrintOut(handle, "%20llx%20lx%20d%20d%20d%20s\n",
                                  pstCmdqBufInfoCursor->phy_addr - pstCmdqBufInfoHead->pNext->phy_addr,
                                  pstCmdqBufInfoCursor->length, pstCmdqBufInfoCursor->bUsed,
                                  pstCmdqBufInfoCursor->s32CmdqId, pstCmdqBufInfoCursor->s32Pid,
                                  pstCmdqBufInfoCursor->prefix_name);
            }
            else
            {
                handle.OnPrintOut(handle, "%20llx%20lx%20d%20d%20d%20s%d\n",
                                  pstCmdqBufInfoCursor->phy_addr - pstCmdqBufInfoHead->pNext->phy_addr,
                                  pstCmdqBufInfoCursor->length, pstCmdqBufInfoCursor->bUsed,
                                  pstCmdqBufInfoCursor->s32CmdqId, pstCmdqBufInfoCursor->s32Pid,
                                  pstCmdqBufInfoCursor->prefix_name, pstCmdqBufInfoCursor->u32DevId);
            }
            pstCmdqBufInfoCursor = pstCmdqBufInfoCursor->pNext;
        }
    }

    while (pstCmdqBufInfoHead)
    {
        MI_SYS_CmdqBufferInfo_t *pstCmdqBufInfoTemp = pstCmdqBufInfoHead->pNext;

        CamOsMemRelease(pstCmdqBufInfoHead);
        pstCmdqBufInfoHead = pstCmdqBufInfoTemp;
    }
    return MI_SUCCESS;
}

MI_S32 MI_SYS_Cmd_ShowPrivMmaChunk(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv,
                                   void *pUsrData)
{
    MI_U32 u32Value;

    if (argc != 2)
    {
        handle.OnPrintOut(handle, "input parameters are wrong!\nargc : %d\nEx :echo show_privMma 1 or 0 > /proc/mi_modules/mi_sys/mi_sys0 \n",
                          argc);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    u32Value            = CamOsStrtoul((const char *)argv[1], NULL, 10);
    g_bShowPrivMmaChunk = u32Value ? TRUE : FALSE;
    return MI_SUCCESS;
}
