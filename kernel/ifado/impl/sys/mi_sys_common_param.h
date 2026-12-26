#ifndef _MI_SYS_COMMON_PARAM_H_
#define _MI_SYS_COMMON_PARAM_H_

#include "../../interface/include/sys/mi_sys_impl.h"
#include "cam_os_wrapper.h"
#include "cam_proc_wrapper.h"
#include "hal_common/drvcmdq_stat.h"
#include "mi_common_datatype.h"
#include "mi_sys_chunk.h"
#include "mi_sys_datatype.h"
#include "mi_sys_mprotect.h"
#include "mi_sys_proc.h"

struct CamOsListHead_t;

struct MI_SYS_ModRefDbgParam_s
{
    struct CamOsListHead_t g_miSysGlobalDevList;
    CamOsRwsem_t g_miSysGlobalDevListRwSemlock;
    CamOsAtomic_t g_Inited;
    MI_BOOL g_bEnablePrintBacktrace;
    CamOsAtomic_t g_atomMmuPrintLog;
    MI_U64 g_u64ModulePrintLog;
    MI_U32 g_dma_fill_conut;
    CamOsTsem_t g_mmaListSemlock;
    MI_BOOL g_bShowPrivMmaChunk;
    MI_BOOL g_bEnableMmuCbBugOn;
    CamOsMemCache_t g_miSysBufhandledataCachep;
    struct CamOsListHead_t *p_stmmaHeapList;
    int *g_pSysInitCnt;
    void (*MI_SYS_Debug_Chunk_Free)(MI_SYS_Chunk_Mgr_t *, long unsigned int);
    MI_U32 (*MI_SYS_Debug_GetCurWorkingFifoInputQueueCnt)(MI_SYS_InputPort_t *);
    MI_U32 (*MI_SYS_Debug_GetWorkingInputTaskCnt)(MI_SYS_InputPort_t *);
    MI_U32 (*MI_SYS_Debug_GetLazzyRewindInputTaskCnt)(MI_SYS_InputPort_t *);
    MI_U32 (*MI_SYS_Debug_GetWorkingOutputTaskCnt)(MI_SYS_OutputPort_t *);
    MI_U32 (*MI_SYS_Debug_GetFinishedOutputTaskCnt)(MI_SYS_OutputPort_t *);
    MI_SYS_DevChn_t *(*MI_SYS_Debug_GetDevChnInfo)(MI_VIRTx2);
    int (*MI_SYS_Vma_VmapKern)(MI_PHY, unsigned int, void **, unsigned int, MI_BOOL);
    int (*MI_SYS_Vma_VunmapKern)(void *);
    CamProcEntry_t *g_pCMPI_proc;
    CamProcEntry_t *g_pMma_proc;
    CamProcEntry_t *g_pSysDev_proc;
    MI_S32 (*MI_SYS_Debug_SetInputPortFrc)(MI_SYS_ChnPort_t *, MI_SYS_ChnPortFrcAttr_t *);
    MI_S32 (*MI_SYS_Debug_SetChnOutputPortUserFrc)(MI_SYS_ChnPort_t *, MI_SYS_ChnPortFrcAttr_t *);
    void (*MI_SYS_Debug_Cmdq_GetBufMap)(MI_U32 *, MI_PHY *);
    void (*MI_SYS_Debug_MProtect_GetMiuInfo)(MI_BOOL *, MI_BOOL *, MI_SYS_Mprotect_Ranges_t **);
    void (*MI_SYS_Debug_CpuBusAddrToMiuOffset)(long long unsigned int, unsigned int *, long unsigned int *);
    void (*MI_SYS_Stop_Dump_Queuebuf)(MI_SYS_ModDev_t *);
    void (*MI_SYS_Dump_Frc_Inputport)(MI_SYS_InputPort_t *);
    void (*MI_SYS_Dump_Frc_Outputport)(MI_SYS_OutputPort_t *);
    void (*MI_SYS_Dump_ChunkMgrPrintk)(MI_SYS_Chunk_Mgr_t *);
    DrvCmdqDbgParam_t *pstCmdqDbgParam;
    COMMON_PROC_PARAM_S *pstAllocatorProc;
    COMMON_PROC_PARAM_S *pstCommonProc;
    void *pModParam[46];
};

typedef struct MI_SYS_ModRefDbgParam_s MI_SYS_ModRefDbgParam_t;

extern MI_SYS_ModRefDbgParam_t g_stMiSysModRefDbgParam;

#endif
