#ifndef _MI_SYS_COMMON_PARAM_H_
#define _MI_SYS_COMMON_PARAM_H_

typedef struct DRV_CMDQ_STAT_DbgParam_s DRV_CMDQ_STAT_DbgParam_t;
typedef struct MI_SYS_CHUNK_Mgr_s MI_SYS_CHUNK_Mgr_t;
typedef struct MI_SYS_COMMON_ModRefDbgParam_s MI_SYS_COMMON_ModRefDbgParam_t;
typedef struct MI_SYS_ChnPortFrcAttr_s MI_SYS_ChnPortFrcAttr_t;
typedef struct MI_SYS_ChnPort_s MI_SYS_ChnPort_t;
typedef struct MI_SYS_IMPL_DevChn_s MI_SYS_IMPL_DevChn_t;
typedef struct MI_SYS_IMPL_InputPort_s MI_SYS_IMPL_InputPort_t;
typedef struct MI_SYS_IMPL_ModDev_s MI_SYS_IMPL_ModDev_t;
typedef struct MI_SYS_IMPL_OutputPort_s MI_SYS_IMPL_OutputPort_t;
typedef struct MI_SYS_MPROTECT_Ranges_s MI_SYS_MPROTECT_Ranges_t;
typedef struct MI_SYS_PROC_CommonProcParam_s MI_SYS_PROC_CommonProcParam_t;
struct CamOsListHead_t;

#include "cam_os_wrapper.h"
#include "cam_proc_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"

struct MI_SYS_COMMON_ModRefDbgParam_s
{
    struct CamOsListHead_t stMiSysGlobalDevList;
    CamOsRwsem_t pstMiSysGlobalDevListRwSemlock;
    CamOsAtomic_t stAtomInited;
    MI_BOOL bEnablePrintBacktrace;
    CamOsAtomic_t stAtomMmuPrintLog;
    MI_U64 u64ModulePrintLog;
    MI_U32 u32DmaFillConut;
    CamOsTsem_t pstMmaListSemlock;
    CamOsTsem_t pstLastCmdqSemLock;
    MI_BOOL bShowPrivMmaChunk;
    MI_BOOL bEnableCmdqReset;
    MI_BOOL bEnableMiuPanic;
    MI_BOOL bEnableStrDebug;
    CamOsMemCache_t pstMiSysBufhandledataCachep;
    struct CamOsListHead_t *pstMmaHeapList;
    MI_S32 *ps32SysInitCnt;
    void (*MI_SYS_DEBUG_ChunkFree)(MI_SYS_CHUNK_Mgr_t *, long unsigned int);
    MI_U32 (*MI_SYS_DEBUG_GetCurWorkingFifoInputQueueCnt)(MI_SYS_IMPL_InputPort_t *);
    MI_U32 (*MI_SYS_DEBUG_GetWorkingInputTaskCnt)(MI_SYS_IMPL_InputPort_t *);
    MI_U32 (*MI_SYS_DEBUG_GetLazzyRewindInputTaskCnt)(MI_SYS_IMPL_InputPort_t *);
    MI_U32 (*MI_SYS_DEBUG_GetWorkingOutputTaskCnt)(MI_SYS_IMPL_OutputPort_t *);
    MI_U32 (*MI_SYS_DEBUG_GetFinishedOutputTaskCnt)(MI_SYS_IMPL_OutputPort_t *);
    MI_SYS_IMPL_DevChn_t *(*MI_SYS_DEBUG_GetDevChnInfo)(MI_VIRTx2);
    int (*MI_SYS_DEBUG_VmaVmapKern)(MI_PHY, unsigned int, void **, unsigned int, MI_BOOL);
    int (*MI_SYS_DEBUG_VmaVunmapKern)(void *);
    CamProcEntry_t *pstCmpiProc;
    CamProcEntry_t *pstMmaProc;
    CamProcEntry_t *pstSysDevProc;
    MI_S32 (*MI_SYS_DEBUG_SetInputPortFrc)(MI_SYS_ChnPort_t *, MI_SYS_ChnPortFrcAttr_t *);
    MI_S32 (*MI_SYS_DEBUG_SetChnOutputPortUserFrc)(MI_SYS_ChnPort_t *, MI_SYS_ChnPortFrcAttr_t *);
    void (*MI_SYS_DEBUG_CmdqGetBufMap)(MI_U32 *, MI_PHY *);
    void (*MI_SYS_DEBUG_MProtectGetMiuInfo)(MI_BOOL *, MI_BOOL *, MI_SYS_MPROTECT_Ranges_t **);
    void (*MI_SYS_DEBUG_CpuBusAddrToMiuOffset)(long long unsigned int, unsigned int *, long unsigned int *);
    void (*MI_SYS_DUMP_StopDumpQueueBuf)(MI_SYS_IMPL_ModDev_t *);
    void (*MI_SYS_DUMP_FrcInputport)(MI_SYS_IMPL_InputPort_t *);
    void (*MI_SYS_DUMP_FrcOutputport)(MI_SYS_IMPL_OutputPort_t *);
    void (*MI_SYS_DUMP_ChunkMgrPrintk)(MI_SYS_CHUNK_Mgr_t *);
    DRV_CMDQ_STAT_DbgParam_t *pstCmdqDbgParam;
    MI_SYS_PROC_CommonProcParam_t *pstAllocatorProc;
    MI_SYS_PROC_CommonProcParam_t *pstCommonProc;
    void *pModParam[47];
    CamOsRwsem_t stProcSem;
};

typedef struct MI_SYS_COMMON_ModRefDbgParam_s MI_SYS_COMMON_ModRefDbgParam_t;

extern MI_SYS_COMMON_ModRefDbgParam_t g_stMiSysModRefDbgParam;

#endif
