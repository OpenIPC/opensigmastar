#ifndef _MI_SYS_IMPL_H_
#define _MI_SYS_IMPL_H_

#include <linux/types.h>
#include "cam_os_condition.h"
#include "cam_os_wrapper.h"
#include "mhal_common.h"
#include "mi_common_datatype.h"
#include "mi_sys_debug.h"
#include "mi_sys_buf_mgr.h"
#include "mi_sys_chunk_impl.h"
#include "mi_sys_datatype.h"
#include "mi_sys_ext_gfx.h"
#include "mi_sys_frc_impl.h"
#include "mi_sys_inferenceGraph.h"
#include "mi_sys_internal.h"
#include "mi_sys_mma_heap_impl.h"
#include "mi_sys_proc_fs_internal.h"

struct CamOsListHead_t;
struct MI_SYS_ChnPass_s;
struct MI_SYS_DevPass_s;
struct MI_SYS_OutputPort_s;
struct mi_sys_Allocator_s;
struct MI_SYS_BufferQueue_s;
struct MI_SYS_DevChn_s;
struct MI_SYS_Allocator_Collection_s;
struct MI_SYS_ModDev_s;
struct mi_sys_CmdQ_s;
struct proc_dir_entry;

#define __MI_SYS_MAGIC_NUM__ 0x4d535953
#define __MI_SYS_DEVCHN_MAGIC_NUM__ 0x4d43484e
#define __MI_SYS_CHNPASS_MAGIC_NUM__ 0x4d434153
#define __MI_SYS_DEVPASS_MAGIC_NUM__ 0x4d504153
#define __MI_SYS_OUTPORT_MAGIC_NUM__ 0x4d4f5554
#define __MI_SYS_BUF_REF_MAGIC_NUM__ 0x42554652
#define __MI_SYS_INPUTPORT_MAGIC_NUM__ 0x4d5f494e

struct MI_SYS_BindParam_s
{
    MI_SYS_BindType_e eBindType;
    MI_U32 u32BindParam;
    MI_BOOL bDropIfAllocFail;
    MI_BOOL bCalcTrueFrc;
    MI_BOOL bOnlyCtrlDispatch;
};
typedef struct MI_SYS_BindParam_s MI_SYS_BindParam_t;

struct MI_SYS_InputPort_s
{
    MI_U32 u32MagicNumber;
    MI_BOOL bPortEnable;
    MI_U32 u32PortId;
    MI_U64 u64SidebandMsg;
    mi_sys_FrameRate_t stSrcFrmrate;
    mi_sys_FrameRate_t stDstFrmrate;
    MI_BOOL bVirtualUserPort;
    MI_FrameRateClac_t stRtFRC[2];
    MI_U32 u32BufRcParamDispatch;
    MI_U32 u32BufRcParamAlloc;
    mi_sys_FrameRate_t stPrevBindPortFR;
    MI_U32 u32GetTotalCnt;
    MI_U32 u32GetOkCnt;
    MI_U32 u32FinishCnt;
    MI_U32 u32RewindCnt;
    CamOsAtomic_t usrLockedInjectBufCnt;
    CamOsAtomic_t usrInputPortBufQueueInjectBufCnt;
    CamOsAtomic_t usrInputPortBufQueuePipeInBufCnt;
    MI_BOOL bNeedLockBindIn;
    MI_BOOL bNeedLockInject;
    CamOsCondition_t inputBufCntWaitqueue;
    struct CamOsListHead_t stBindRelationShipList;
    MI_SYS_BindType_e eBindType;
    MI_BOOL bBindValid;
    mi_sys_PortBindCaps_t stBindCapability;
    struct MI_SYS_ChnPass_s *pstChnPass;
    struct MI_SYS_DevPass_s *pstDevPass;
    struct CamOsListHead_t cur_working_input_queue;
    struct MI_SYS_OutputPort_s *pstBindPeerOutputPort;
    struct mi_sys_Allocator_s *pstCusBufAllocator;
    struct mi_sys_Allocator_s *pstHWRingBufCusBufAllocator;
    struct MI_SYS_BindParam_s stBindParam;
    MI_SYS_FrameBufExtraConfig_t stInputBufExtraConf;
    MI_BOOL bClearWholeBuf;
    MI_U8 u8PortBufName[16];
    MI_SYS_InputPortInferDAG_Info_t stInferDAGInfo;
    struct MI_SYS_BufferQueue_s stDumpInjectBufQueue;
    struct MI_SYS_BufferQueue_s stDumpBindInBufQueue;
};

typedef struct MI_SYS_InputPort_s MI_SYS_InputPort_t;

struct MI_SYS_OutputPort_s
{
    MI_U32 u32MagicNumber;
    MI_BOOL bPortEnable;
    MI_U32 u32PortId;
    MI_U32 u32UsrFifoCount;
    MI_U32 u32DrvBkRefFifoDepth;
    MI_U32 u32OutputPortBufCntQuota;
    MI_BOOL bUserFIFOBlockMode;
    CamOsAtomic_t usrLockedBufCnt;
    CamOsAtomic_t totalOutputPortInUsedBuf;
    MI_FrameRateClac_t stRtFRC[2];
    MI_U32 u32GetTotalCnt;
    MI_U32 u32GetOkCnt;
    MI_U32 u32FinishCnt;
    MI_U32 u32RewindCnt;
    struct MI_SYS_InputPort_s *pstUserPort;
    struct MI_SYS_BufferQueue_s stDrvBkRefFifoQueue;
    struct MI_SYS_BufferQueue_s stUsrGetFifoBufQueue;
    MI_U64 u64UsrGetFifoBufQueueAddCnt;
    MI_U64 u64UsrGetFifoBufQueueDiscardCnt;
    struct mi_sys_Allocator_s *pstCusBufAllocator;
    struct mi_sys_Allocator_s *pstOutputBufAllocator;
    struct MI_SYS_ChnPass_s *pstChnPass;
    struct MI_SYS_DevPass_s *pstDevPass;
    CamOsTsem_t stBindedInputListSemlock;
    struct CamOsListHead_t stBindPeerInputPortList;
    CamOsTsem_t stPollSemlock;
    MI_S32 s32Fd;
    MI_COMMON_PollFile_t *pstPollFile;
    MI_U32 u32SequenceNumber;
    MI_SYS_ChnPort_t stMTtestChnPort;
    MI_SYS_FrameBufExtraConfig_t stOutputBufExtraRequirements;
    MI_BOOL bClearWholeBuf;
    MI_BOOL bForeAlloc;
    MI_BOOL bEnableLowLatency;
    MI_U32 u32LowLatencyParam;
    MI_U8 u8PortBufName[16];
};

typedef struct MI_SYS_OutputPort_s MI_SYS_OutputPort_t;

struct MI_SYS_StatTimeInfo_s
{
    MI_U64 u64StatCnt;
    MI_U64 u64PreTimeInUS;
    MI_U64 u64CurTimeInUS;
    MI_U64 u64DiffTimeInUS;
    MI_U64 u64MinTimeInUS;
    MI_U64 u64MaxTimeInUS;
    MI_U64 u64SumTimeInUS;
    MI_U64 u64AvgTimeInUS;
};

typedef struct MI_SYS_StatTimeInfo_s MI_SYS_StatTimeInfo_t;

struct MI_SYS_ChnPass_StaticInfo_s
{
    MI_U32 u32LastUpdateFPSJiffies[11];
    MI_U32 u32LastUpdatedFPS[11];
    MI_U32 u32LastUpdatedVariance[11];
    MI_U32 u32LastUpdatedAverage[11];
    MI_U32 u32LastUpdatedMaxVal[11];
    MI_U32 u32CurAccumVariance[11];
    MI_U32 u32CurAccumFPS[11];
    MI_U32 u32AccumMaxVal[11];
    MI_U32 u32CurAccumTimeInNS[11];
    MI_SYS_StatTimeInfo_t astContentPipeDelayInUS[11];
};

typedef struct MI_SYS_ChnPass_StaticInfo_s MI_SYS_ChnPass_StaticInfo_t;

struct MI_SYS_ChnPass_s
{
    unsigned int u32MagicNumber;
    MI_S32 s32PassId;
    MI_U32 u32InputPortNum;
    MI_U32 u32OutputPortNum;
    struct MI_SYS_DevChn_s *pstDevChn;
    struct MI_SYS_DevPass_s *pstDevPass;
    MI_SYS_InputPort_t *pstInputPorts;
    MI_SYS_OutputPort_t *pstOutputPorts;
    MI_SYS_ChnPassInfDAG_Info_t stInferDAGInfo;
    MI_U32 u32LastOutputAllocFailedWarningJiffies;
    MI_U32 u32LastSuccessPreProcessInputTaskJiffies;
    MI_SYS_ChnPass_StaticInfo_t stChnPassPerfStatics;
};

typedef struct MI_SYS_ChnPass_s MI_SYS_ChnPass_t;

struct MI_SYS_DevChn_s
{
    unsigned int u32MagicNumber;
    MI_BOOL bChnEnable;
    MI_U32 u32ChannelId;
    char *pu8MMAHeapName;
    CamOsAtomic_t chnIsrDone;
    struct MI_SYS_Allocator_Collection_s stAllocatorCollection;
    struct MI_SYS_ModDev_s *pstModDev;
    MI_SYS_ChnPass_t astChnPass[4];
    MI_S32 s32Pid;
    CamOsAtomic_t s32ChnUsdCurrentBufSize;
    CamOsAtomic_t s32ChnUsdPeakBufSize;
};

typedef struct MI_SYS_DevChn_s MI_SYS_DevChn_t;

struct mi_sys_DevPassRTInfo_s
{
    struct mi_sys_CmdQ_s *pCmdInf;
    MI_SYS_DEV_PASS_HANDLE pstBarriedDevPass;
    struct CamOsListHead_t list_of_later_barrier_devpass;
    struct CamOsListHead_t stDMABasedLowLatencyOutputTaskPendingList;
    MI_BOOL bRenderDelayProcDevPassPhase;
    struct MI_SYS_DevPass_s *pstDelayProcDevPass;
    MI_U32 u32InferPulseIndex;
    MI_U32 u32AsyncOutputAccumFrameNumber;
    MI_U32 u32InferSequenceNumber;
    MI_BOOL bMainWorkerThread;
    char comm_name[16];
};

typedef struct mi_sys_DevPassRTInfo_s mi_sys_DevPassRTInfo_t;

typedef enum
{
    MI_SYS_DEVOPS_ASYNC_PULSE_KICKOFF_DELAY = 0,
    MI_SYS_DEVOPS_KICKOFF_INTERVAL = 1,
    MI_SYS_DEVOPS_NEXTQUEUE_PENDING_DELAY = 2,
    MI_SYS_DEVOPS_MAX = 3,
} MI_SYS_DEVPASS_OPS_TYPE;

struct MI_SYS_DEVPass_StaticInfo_s
{
    MI_U32 u32LastUpdateFPSJiffies[3];
    MI_U32 u32LastUpdatedFPS[3];
    MI_U32 u32LastUpdatedVariance[3];
    MI_U32 u32LastUpdatedAverage[3];
    MI_U32 u32LastUpdatedMaxVal[3];
    MI_U32 u32CurAccumVariance[3];
    MI_U32 u32CurAccumFPS[3];
    MI_U32 u32AccumMaxVal[3];
    MI_U32 u32CurAccumTimeInNS[11];
};

typedef struct MI_SYS_DEVPass_StaticInfo_s MI_SYS_DEVPass_StaticInfo_t;

struct MI_SYS_DevPass_s
{
    MI_U32 u32MagicNumber;
    struct MI_SYS_ModDev_s *pstModDev;
    MI_S32 s32PassId;
    mi_sys_DevPassOpsInfo_t stPassOpsInfo;
    MI_U32 u32InputPortNum;
    MI_U32 u32OutputPortNum;
    CamOsThread main_worker_thread_handle;
    CamOsThread async_output_thread_handle;
    CamOsCondition_t input_thread_waitqueue;
    CamOsCondition_t output_thread_waitqueue;
    CamOsCondition_t input_buf_monitor_waitqueue;
    CamOsTsem_t input_task_semlock;
    struct CamOsListHead_t input_working_tasklist;
    CamOsTsem_t lazzy_rewind_inputtask_semlock;
    struct CamOsListHead_t lazzy_rewind_inputtask_list;
    CamOsTsem_t output_task_semlock;
    struct CamOsListHead_t output_working_tasklist;
    struct CamOsListHead_t output_finished_tasklist;
    CamOsTsem_t input_workingqueue_semlock;
    struct CamOsListHead_t cur_working_input_queue;
    CamOsTsem_t new_pulse_fifo_inputqueque_semlock;
    struct CamOsListHead_t new_pulse_fifo_inputqueue;
    CamOsTsem_t next_todo_pulse_inputqueque_semlock;
    struct CamOsListHead_t next_todo_pulse_inputqueue;
    MI_U32 u32NextToDoQueueSequenceNumber;
    struct CamOsListHead_t listhead_in_later_barrier_list;
    long unsigned int last_inputbuf_process_tick;
    MI_S64 last_async_wakeup_event_NS;
    struct mi_sys_CmdQ_s *pstLastCmdQ;
    MI_SYS_DevPassInferDAG_Info_t stInferDAGInfo;
    MI_SYS_ChnPass_t *pstLastNeedToBarrierChnPass;
    struct mi_sys_DevPassRTInfo_s *pstLoggedRT;
    MI_U32 u32LastBarrierInferFrameNumber;
    MI_S64 s64LastTaskBufContentTimeStampInNS;
    MI_U32 u32LastTaskBufContentPendingInUS;
    MI_U32 u32ISRCnt;
    MI_U32 bNewInputEnqueueEvent;
    MI_BOOL bInternalInputDequeueEvent;
    MI_BOOL bThreadExist;
    MI_U32 u32WorkerThreadStartJiffies;
    MI_S64 s64LastKickoffTimeStamp;
    MI_S64 s64LastNextToDoQueueApplyTimeStamp;
    MI_U16 u16LastSWKickOffFence;
    MI_SYS_DEVPass_StaticInfo_t stDevPassPerfStatics;
};

typedef struct MI_SYS_DevPass_s MI_SYS_DevPass_t;

struct MI_SYS_ModDev_s
{
    MI_U32 u32MagicNumber;
    MI_ModuleId_e eModuleId;
    MI_U32 u32DevId;
    MI_U32 u32DevPassNum;
    MI_U32 u32DevChnNum;
    MI_U32 u32DevInputPortNum;
    MI_U32 u32DevOutputPortNum;
    MI_BOOL bEnableMmu;
    MI_BOOL bEnableChnIsrCheck;
    MI_U32 u32ThreadPriority;
    CamOsCondition_t inputWaitqueue;
    struct CamOsListHead_t listModDev;
    struct MI_SYS_Allocator_Collection_s stAllocatorCollection;
    void *pUsrData;
    mi_sys_ModuleDevOps_t astModuleDevOps;
    MI_SYS_DevPass_t astDevPass[4];
    CamOsAtomic_t s32DevUsdCurrentBufSize;
    CamOsAtomic_t s32DevUsdPeakBufSize;
    struct MI_SYS_DevChn_s astDevChn[0];
};

typedef struct MI_SYS_ModDev_s MI_SYS_ModDev_t;

struct mi_sys_InternalChnOutputTaskInfo_s
{
    struct CamOsListHead_t list_in_work_queue;
    MI_SYS_DevPass_t *pstDevPass;
    MI_SYS_ChnPass_t *pstChnPass;
    uint32_t u32EnqueueJiffies;
    uint32_t u32LastWarningJiffies;
    MI_U32 u32InferFrameNumber;
    MI_S64 s64TaskBufContentTimeStampInNS;
    MI_U32 u32TaskBufContentPendingInUS;
    MI_U16 u16SWKickOffFence;
    struct mi_sys_CmdQ_s *pKickoffCmdInf;
    mi_sys_ChnOutputTaskInfo_t stOutputTaskInfo;
};

typedef struct mi_sys_InternalChnOutputTaskInfo_s mi_sys_InternalChnOutputTaskInfo_t;

struct mi_sys_InternalChnInputTaskInfo_s
{
    struct CamOsListHead_t list_in_work_queue;
    MI_SYS_DevPass_t *pstDevPass;
    MI_SYS_ChnPass_t *pstChnPass;
    MI_U64 u64InputTaskPTS;
    uint32_t u32EnqueueJiffies;
    uint32_t u32LastWarningJiffies;
    MI_U32 u32InferFrameNumber;
    MI_S64 s64TaskBufContentTimeStampInNS;
    MI_U32 u32TaskBufContentPendingInUS;
    MI_U16 u16SWKickOffFence;
    struct mi_sys_CmdQ_s *pKickoffCmdInf;
    mi_sys_ChnInputTaskInfo_t stInputTaskInfo;
};

typedef struct mi_sys_InternalChnInputTaskInfo_s mi_sys_InternalChnInputTaskInfo_t;

typedef enum
{
    E_MI_SYS_IDR_BUF_TYPE_INPUT_PORT = 0,
    E_MI_SYS_IDR_BUF_TYPE_OUTPUT_PORT = 1,
    E_MI_SYS_IDR_BUF_TYPE_MMAP_TO_USER_SPACE = 2,
    E_MI_SYS_IDR_BUF_TYPE_USER_MMA_ALLOC = 3,
    E_MI_SYS_IDR_BUF_TYPE_USER_PRIVATE_POOL_ALLOC = 4,
} MI_SYS_IDR_BUF_TYPE_e;

struct MI_SYS_BufHandleIdrData_s
{
    struct CamOsListHead_t list;
    MI_SYS_IDR_BUF_TYPE_e eBufType;
    MI_SYS_BufRef_t *pstBufRef;
    union
    {
        MI_SYS_ChnPort_t stChnPort;
        MI_SYS_DRV_HANDLE miSysDrvHandle;
    };
    MI_U32 u32ExtraFlags;
    MI_S32 s32Pid;
    MI_PHY phyAddr;
    MI_U32 u32BufInfo;
};

typedef struct MI_SYS_BufHandleIdrData_s MI_SYS_BufHandleIdrData_t;

struct MI_SYS_DevChnPrivateMMAHeap_s
{
    MI_U32 u32Devid;
    MI_S32 s32ChnId;
    MI_S32 s32Pid;
    mi_sys_chunk_mgr_t privheap_chunk_mgr;
    MI_PHY u64DevPrivHeapBasePA;
    struct CamOsListHead_t list_dev_chn_heap;
};

typedef struct MI_SYS_DevChnPrivateMMAHeap_s MI_SYS_DevChnPrivateMMAHeap_t;

struct MI_SYS_ChnPortOutputPrivateMMAHeap_s
{
    MI_U32 u32Devid;
    MI_U32 u32ChnId;
    MI_U32 u32Port;
    MI_S32 s32Pid;
    mi_sys_mma_allocator_t *pstChnPortBufBufMmaAllocator;
    struct CamOsListHead_t list_dev_chn_port_buf_heap;
};

typedef struct MI_SYS_ChnPortOutputPrivateMMAHeap_s MI_SYS_ChnPortOutputPrivateMMAHeap_t;

MI_S32 MI_SYS_IMPL_Init(void);

MI_S32 MI_SYS_IMPL_InitEarly(void);

MI_S32 MI_SYS_IMPL_Exit(void);

void MI_SYS_IMPL_Suspend(void);

MI_S32 MI_SYS_IMPL_Resume(void);

MI_S32 MI_SYS_IMPL_BindChnPort(MI_SYS_ChnPort_t *pstSrcChnPort, MI_SYS_ChnPort_t *pstDstChnPort, MI_U32 u32SrcFrmrate, MI_U32 u32DstFrmrate);

MI_S32 MI_SYS_IMPL_BindChnPort2(MI_SYS_ChnPort_t *pstSrcChnPort, MI_SYS_ChnPort_t *pstDstChnPort, MI_U32 u32SrcFrmrate, MI_U32 u32DstFrmrate, MI_SYS_BindType_e eBindType, MI_U32 u32BindParam);

MI_S32 MI_SYS_IMPL_BindChnPortWithParam(MI_SYS_ChnPort_t *pstSrcChnPort, MI_SYS_ChnPort_t *pstDstChnPort, MI_U32 u32SrcFrmrate, MI_U32 u32DstFrmrate, MI_SYS_BindParam_t *pstBindParam);
MI_S32 MI_SYS_IMPL_SetChnOutputPortUserFrc(MI_SYS_ChnPort_t *pstChnPort, MI_U32 u32Frmrate);
MI_S32 MI_SYS_IMPL_UnBindChnPort(MI_SYS_ChnPort_t *pstSrcChnPort, MI_SYS_ChnPort_t *pstDstChnPort);

MI_S32 MI_SYS_IMPL_GetBindbyDest(MI_SYS_ChnPort_t *pstChnInputPort, MI_SYS_ChnPort_t *pstChnOutputPort);

MI_S32 MI_SYS_IMPL_GetVersion(MI_SYS_Version_t *pstVersion);

MI_S32 MI_SYS_IMPL_GetCurPts(MI_U64 *pu64Pts);

MI_S32 MI_SYS_IMPL_InitPtsBase(MI_U64 u64PtsBase);

MI_S32 MI_SYS_IMPL_SyncPts(MI_U64 u64Pts);

MI_S32 MI_SYS_IMPL_Mmap(MI_PHY phyAddr, MI_U32 u32Size, void **ppVirtualAddress, MI_BOOL bCaChe);

MI_S32 MI_SYS_IMPL_Munmap(void *pVirtualAddress, MI_U32 u32Size);

MI_S32 MI_SYS_IMPL_FlushInvCache(void *va, MI_U32 u32Size);

MI_S32 MI_SYS_IMPL_Va2Pa(void *pVirAddr, MI_PHY *pPhyAddr);

MI_S32 MI_SYS_IMPL_SetChnMMAConf(MI_ModuleId_e eModId, MI_U32 u32DevId, MI_U32 u32ChnId, MI_U8 *pu8MMAHeapName);

MI_S32 MI_SYS_IMPL_GetChnMMAConf(MI_ModuleId_e eModId, MI_U32 u32DevId, MI_U32 u32ChnId, void *data, MI_U32 u32Length);

MI_BOOL MI_SYS_IMPL_IsInputPortFull(MI_SYS_ChnPort_t *pstChnPort);
MI_S32 MI_SYS_IMPL_ChnInputPortGetBuf(MI_SYS_ChnPort_t *pstChnPort, MI_SYS_BufConf_t *pstBufConf, MI_SYS_BufInfo_t *pstBufInfo, MI_SYS_BUF_HANDLE *BufHandle, MI_S32 s32TimeOutMS, MI_U32 u32ExtraFlags);

MI_S32 MI_SYS_IMPL_ChnInputPortPutBuf(MI_SYS_BUF_HANDLE BufHandle, MI_SYS_BufInfo_t *pstBufInfo, MI_BOOL bDropBuf);

MI_S32 MI_SYS_IMPL_ChnOutputPortGetBuf(MI_SYS_ChnPort_t *pstChnPort, MI_SYS_BufInfo_t *pstBufInfo, MI_SYS_BUF_HANDLE *BufHandle, MI_U32 u32ExtraFlags);

MI_S32 MI_SYS_IMPL_ChnOutputPortPutBuf(MI_SYS_BUF_HANDLE BufHandle);

MI_S32 MI_SYS_IMPL_InjectBuf(MI_SYS_BUF_HANDLE handle, MI_SYS_ChnPort_t *pstChnInputPort);

MI_S32 MI_SYS_IMPL_SetChnOutputPortDepth(MI_SYS_ChnPort_t *pstChnPort, MI_U32 u32UserFrameDepth, MI_U32 u32BufQueueDepth);

MI_S32 MI_SYS_IMPL_GetChnOutputPortDepth(MI_SYS_ChnPort_t *pstChnPort, MI_U32 *pu32UserFrameDepth, MI_U32 *pu32BufQueueDepth);

MI_SYS_DRV_HANDLE MI_SYS_IMPL_RegisterDev(mi_sys_ModuleDevInfo_t *pstModuleInfo, void *pUsrData, mi_sys_ModuleDevProcfsOps_t *pstModuleProcfsOps, struct proc_dir_entry *proc_dir_entry);

MI_S32 MI_SYS_IMPL_UnRegisterDev(MI_SYS_DRV_HANDLE miSysDrvHandle);

MI_S32 MI_SYS_IMPL_RegistCommand(MI_U8 *u8Cmd, MI_U8 u8MaxPara, MI_S32 (*fpExecCmd)(MI_SYS_DEBUG_HANDLE_t, MI_U32, MI_U8, MI_U8 **, void *), MI_SYS_DRV_HANDLE hHandle);

MI_S32 MI_SYS_IMPL_GetChnBufInfo(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_U32 u32PassId, mi_sys_ChnBufInfo_t *pstChnBufInfo);

MI_S32 MI_SYS_IMPL_EnableChannel(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId);

MI_S32 MI_SYS_IMPL_DisableChannel(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId);

MI_S32 MI_SYS_IMPL_EnableOutputPort(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId);

MI_S32 MI_SYS_IMPL_DisableOutputPort(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId);

MI_S32 MI_SYS_IMPL_SetOutputPortBufExtConf(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf);

MI_S32 MI_SYS_IMPL_GetOutputPortBufExtConf(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf);

MI_S32 MI_SYS_IMPL_SetInputPortBufExtConf(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf);

MI_S32 MI_SYS_IMPL_GetInputPortBufExtConf(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf);

MI_S32 MI_SYS_IMPL_SetOutputPortBufClearConf(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId, MI_BOOL bClear);

MI_S32 MI_SYS_IMPL_SetInputPortBufClearConf(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId, MI_BOOL bClear);

MI_S32 MI_SYS_IMPL_SetOutputPortUserFIFOBlockMode(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_U32 u32PortId, MI_BOOL mode);

MI_S32 MI_SYS_IMPL_EnableInputPort(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId);

MI_S32 MI_SYS_IMPL_DisableInputPort(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId);

MI_S32 MI_SYS_IMPL_SetInputPortSidebandMsg(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId, MI_U64 u64SidebandMsg);

MI_S32 MI_SYS_IMPL_GetOutputPortSidebandMsg(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId, MI_U64 *pu64SidebandMsg);

MI_S32 MI_SYS_IMPL_SetReg(MI_U32 u32RegAddr, MI_U16 u16Value, MI_U16 u16Mask);

MI_S32 MI_SYS_IMPL_GetReg(MI_U32 u32RegAddr, MI_U16 *pu16Value);

MI_S32 MI_SYS_IMPL_MmaAlloc(MI_U8 *u8MMAHeapName, MI_U8 *u8BufName, MI_U32 u32blkSize, MI_PHY *phyAddr);

MI_S32 MI_SYS_IMPL_MmaAlloc_Timeout(MI_U8 *u8MMAHeapName, MI_U8 *u8BufName, MI_U32 u32blkSize, MI_PHY *phyAddr, MI_U32 u32TimeMs);

MI_S32 MI_SYS_IMPL_MmaFree(MI_PHY phyAddr);

void *MI_SYS_IMPL_Vmap(MI_PHY u64PhyAddr, MI_U32 u32Size, MI_BOOL bCache);

void MI_SYS_IMPL_UnVmap(void *pVirtAddr);

MI_S32 MI_SYS_IMPL_ConfGloPubPools(MI_VB_PoolListConf_t stPoolListConf);

MI_S32 MI_SYS_IMPL_RelGloPubPools(void);

MI_S32 MI_SYS_IMPL_SetOutputPortUsrAllocator(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_U32 u32OutputportId, mi_sys_Allocator_t *pstUserAllocator);

mi_sys_Allocator_t *MI_SYS_IMPL_SysmemAllocatorGet(void);

MI_S32 MI_SYS_IMPL_SetInputPortUsrAllocator(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32InputportId, mi_sys_Allocator_t *pstUserAllocator);

MI_S32 MI_SYS_IMPL_SetPeerOutputPortCusAllocator(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32InputportId, mi_sys_Allocator_t *pstUserAllocator);

MI_S32 MI_SYS_IMPL_EnsureOutportBKRefFifoDepth(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId, MI_U32 u32BkRefFifoDepth);

MI_S32 MI_SYS_IMPL_MmapBufToMultiUserVirAddr(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_SYS_BufInfo_t *pstBufInfo, void **ppBufHandle, MI_BOOL bCache);

MI_S32 MI_SYS_IMPL_UnmapBufToMultiUserVirAddr(MI_SYS_DRV_HANDLE miSysDrvHandle, void *pBufHandle, MI_SYS_BufInfo_t **ppstBufInfo, MI_BOOL bFlushCache);

MI_PHY MI_SYS_IMPL_Cpu2Miu_BusAddr(MI_PHY cpu_addr);

MI_PHY MI_SYS_IMPL_Miu2Cpu_BusAddr(MI_PHY miu_phy_addr);

MI_SYS_BufferAllocation_t *MI_SYS_IMPL_AllocMMALowLevelBufAllocation(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_SYS_BufConf_t *pstBufConfig);

MI_SYS_BufInfo_t *MI_SYS_IMPL_InnerAllocBufFromVbPool(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_U32 u32blkSize, MI_PHY *phyAddr);

MI_S32 MI_SYS_IMPL_FreeInnerVbPool(MI_SYS_BufInfo_t *stBufInfo);

MI_S32 MI_SYS_IMPL_ConfDevPubPools(MI_ModuleId_e eModule, MI_U32 u32DevId, MI_VB_PoolListConf_t stPoolListConf);

MI_S32 MI_SYS_IMPL_RelDevPubPools(MI_ModuleId_e eModule, MI_U32 u32DevId);

MI_S32 MI_SYS_IMPL_Set_VDEC_VBPool_Flag(MI_U32 VdecVbPoolFlag);

MI_U32 MI_SYS_IMPL_Get_VDEC_VBPool_Flag(void);

MI_U32 MI_SYS_IMPL_Gfx_Ops_Callback(mi_sys_ModuleDevGfxOps_t *ops);

MI_S32 MI_SYS_IMPL_MemsetPa(MI_PHY pa, MI_U32 u32Val, MI_U32 u32Lenth);

MI_S32 MI_SYS_IMPL_MemcpyPa(MI_PHY paDst, MI_PHY paSrc, MI_U32 u32Lenth);

MI_S32 MI_SYS_IMPL_BufFillPa(MI_SYS_FrameData_t *pstBuf, MI_U32 u32Val, MI_SYS_WindowRect_t *pstRect);

MI_S32 MI_SYS_IMPL_BufBlitPa(MI_SYS_FrameData_t *pstDstBuf, MI_SYS_WindowRect_t *pstDstRect, MI_SYS_FrameData_t *pstSrcBuf, MI_SYS_WindowRect_t *pstSrcRect);

MI_S32 MI_SYS_IMPL_Read_Uuid(MI_U64 *u64Uuid);

MI_S32 MI_SYS_IMPL_EnqueueBufToInputPort(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_BufRef_t *pstBufRef, MI_SYS_InputPort_t *pstCurInputPort, MI_SYS_OutputPort_t *pstPearOutputPort, MI_BOOL bFromUsrInject);

MI_BOOL MI_IMPL_KickOff_SyncInferenced_DevPassInputBufs(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_DevPass_t *pstDevPass, MI_U32 u32TargetChannelId);

MI_BOOL bInternalBusExchgmode(MI_SYS_BindType_e eBindType);

MI_BOOL bLowLatencyKickOff(MI_SYS_BindType_e eBindType);

MI_BOOL bRecurKickOffNextStage(MI_SYS_BindType_e eBindType);

void MI_SYS_IMPL_NotifyWakeupISREvent(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_S32 s32PassId, MI_S32 s32ChnId);

void MI_SYS_IMPL_DequeueInputOutputTasks(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_DevPass_t *pstDevPass);

void MI_SYS_IMPL_FinishOutputTasks(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_DevPass_t *pstDevPass, MI_U32 u32TargetChannelId);

void _MI_SYS_IMPL_ModuleIdToPrefixName(MI_ModuleId_e eModuleId, char *prefix_name);

MI_U32 MI_SYS_IMPL_GetNewPulseFifoInputQueueCnt(MI_SYS_InputPort_t *pstInputPort);

MI_U32 MI_SYS_IMPL_GetNextTodoPulseFifoInputQueueCnt(MI_SYS_InputPort_t *pstInputPort);

MI_U32 MI_SYS_IMPL_GetCurWorkingFifoInputQueueCnt(MI_SYS_InputPort_t *pstInputPort);

MI_U32 MI_SYS_IMPL_GetWorkingInputTaskCnt(MI_SYS_InputPort_t *pstInputPort);

MI_U32 MI_SYS_IMPL_GetLazzyRewindInputTaskCnt(MI_SYS_InputPort_t *pstInputPort);

MI_U32 MI_SYS_IMPL_GetWorkingOutputTaskCnt(MI_SYS_OutputPort_t *pstOutputPort);

MI_U32 MI_SYS_IMPL_GetFinishedOutputTaskCnt(MI_SYS_OutputPort_t *pstOutputPort);

MI_S32 MI_SYS_IMPL_GetPollData(MI_SYS_ChnPort_t *pstChnPort, void **pPrivate);

MI_S32 MI_SYS_IMPL_PutPollData(MI_S32 s32Fd);

MI_S32 MI_SYS_IMPL_GetFdFromChnPort(MI_SYS_ChnPort_t *pstChnPort, MI_S32 *s32Fd);

MI_S32 MI_SYS_IMPL_SetFdToChnPort(MI_SYS_ChnPort_t *pstChnPort, MI_S32 s32Fd);

MI_S32 MI_SYS_IMPL_ConfigPrivateMMAPool(MI_SYS_GlobalPrivPoolConfig_t *pstGlobalPrivPoolConf);

MI_S32 MI_SYS_IMPL_PrivateDevChnHeapAlloc(MI_ModuleId_e eModule, MI_U32 u32Devid, MI_S32 s32ChnId, MI_U8 *u8BufName, MI_U32 u32blkSize, MI_PHY *phyAddr, MI_BOOL bTailAlloc);

MI_S32 MI_SYS_IMPL_PrivateDevChnHeapAlloc2(MI_ModuleId_e eModule, MI_U32 u32Devid, MI_S32 s32ChnId, MI_U8 *u8MmaName, MI_U8 *u8BufName, MI_U32 u32blkSize, MI_PHY *phyAddr, MI_BOOL bTailAlloc);

MI_S32 MI_SYS_IMPL_PrivateDevChnHeapFree(MI_ModuleId_e eModule, MI_U32 u32Devid, MI_S32 s32ChnId, MI_PHY phyAddr);

MI_S32 MI_SYS_IMPL_IsMmuMma(MI_BOOL *pbMmuMma);

MI_S32 MI_SYS_IMPL_FreeUsrProcessBufById(MI_S32 s32Pid);

MI_S32 MI_SYS_IMPL_MmaAlloc_ByChn(MI_U8 *u8MMAHeapName, MI_U8 *u8BufName, MI_U32 u32blkSize, MI_PHY *phyAddr, void *pPrivate);

MI_S32 MI_SYS_IMPL_GetModuleMMaHeapName(MI_ModuleId_e eModuleId, MI_U8 *pu8MmaHeapName, MS_U32 u32MmaHeapNameSize);

MI_S32 MI_SYS_IMPL_EnableChnOutputPortLowLatency(MI_SYS_ChnPort_t *pstChnPort, MI_BOOL bEnable, MI_U32 u32Param);

MI_S32 MI_SYS_IMPL_ChnDupBufHandle(MI_SYS_BUF_HANDLE srcBufHandle, MI_SYS_BUF_HANDLE *pDupTargetBufHandle);

static inline void _MI_SYS_IMPL_StaticChnPassPerf(MI_SYS_ChnPass_t *pstChnPass, MI_SYS_CHNPASS_OPS_TYPE eOps, MI_U32 u32TimeCostInNs)
{
    MI_SYS_BUG_ON(786, !pstChnPass || pstChnPass->u32MagicNumber!=__MI_SYS_CHNPASS_MAGIC_NUM__);

    pstChnPass->stChnPassPerfStatics.u32CurAccumFPS[eOps]++;
    pstChnPass->stChnPassPerfStatics.u32CurAccumVariance[eOps] +=
        abs(u32TimeCostInNs - pstChnPass->stChnPassPerfStatics.u32LastUpdatedAverage[eOps]);
    pstChnPass->stChnPassPerfStatics.u32AccumMaxVal[eOps] = max(pstChnPass->stChnPassPerfStatics.u32AccumMaxVal[eOps], u32TimeCostInNs);
    pstChnPass->stChnPassPerfStatics.u32CurAccumTimeInNS[eOps] += u32TimeCostInNs;
    if (_mi_time_diff(pstChnPass->stChnPassPerfStatics.u32LastUpdateFPSJiffies[eOps], jiffies) >= HZ) {
        pstChnPass->stChnPassPerfStatics.u32LastUpdatedFPS[eOps] = pstChnPass->stChnPassPerfStatics.u32CurAccumFPS[eOps];
        if (pstChnPass->stChnPassPerfStatics.u32CurAccumFPS[eOps]) {
            pstChnPass->stChnPassPerfStatics.u32LastUpdatedVariance[eOps] =
                pstChnPass->stChnPassPerfStatics.u32CurAccumVariance[eOps] / pstChnPass->stChnPassPerfStatics.u32CurAccumFPS[eOps];
            pstChnPass->stChnPassPerfStatics.u32LastUpdatedAverage[eOps] =
                pstChnPass->stChnPassPerfStatics.u32CurAccumTimeInNS[eOps] / pstChnPass->stChnPassPerfStatics.u32CurAccumFPS[eOps];
        } else {
            pstChnPass->stChnPassPerfStatics.u32LastUpdatedVariance[eOps] = 0;
            pstChnPass->stChnPassPerfStatics.u32LastUpdatedAverage[eOps] = 0;
        }
        pstChnPass->stChnPassPerfStatics.u32LastUpdatedMaxVal[eOps] = pstChnPass->stChnPassPerfStatics.u32AccumMaxVal[eOps];
        pstChnPass->stChnPassPerfStatics.u32AccumMaxVal[eOps] = 0;
        pstChnPass->stChnPassPerfStatics.u32CurAccumVariance[eOps] = 0;
        pstChnPass->stChnPassPerfStatics.u32CurAccumFPS[eOps] = 0;
        pstChnPass->stChnPassPerfStatics.u32CurAccumTimeInNS[eOps] = 0;
        pstChnPass->stChnPassPerfStatics.u32LastUpdateFPSJiffies[eOps] = jiffies;
    }
}

static inline void _MI_SYS_IMPL_DevChnPassPerf(MI_SYS_DevPass_t *pstDevPass, MI_SYS_DEVPASS_OPS_TYPE eOps, MI_U32 u32TimeCostInNs)
{
    MI_SYS_BUG_ON(817, !pstDevPass || pstDevPass->u32MagicNumber != __MI_SYS_DEVPASS_MAGIC_NUM__);

    pstDevPass->stDevPassPerfStatics.u32CurAccumFPS[eOps]++;
    pstDevPass->stDevPassPerfStatics.u32CurAccumVariance[eOps] +=
        abs(u32TimeCostInNs - pstDevPass->stDevPassPerfStatics.u32LastUpdatedAverage[eOps]);
    pstDevPass->stDevPassPerfStatics.u32AccumMaxVal[eOps] = max(pstDevPass->stDevPassPerfStatics.u32AccumMaxVal[eOps], u32TimeCostInNs);
    pstDevPass->stDevPassPerfStatics.u32CurAccumTimeInNS[eOps] += u32TimeCostInNs;
    if (_mi_time_diff(pstDevPass->stDevPassPerfStatics.u32LastUpdateFPSJiffies[eOps], jiffies) >= HZ) {
        pstDevPass->stDevPassPerfStatics.u32LastUpdatedFPS[eOps] = pstDevPass->stDevPassPerfStatics.u32CurAccumFPS[eOps];
        if (pstDevPass->stDevPassPerfStatics.u32CurAccumFPS[eOps]) {
            pstDevPass->stDevPassPerfStatics.u32LastUpdatedVariance[eOps] =
                pstDevPass->stDevPassPerfStatics.u32CurAccumVariance[eOps] / pstDevPass->stDevPassPerfStatics.u32CurAccumFPS[eOps];
            pstDevPass->stDevPassPerfStatics.u32LastUpdatedAverage[eOps] =
                pstDevPass->stDevPassPerfStatics.u32CurAccumTimeInNS[eOps] / pstDevPass->stDevPassPerfStatics.u32CurAccumFPS[eOps];
        } else {
            pstDevPass->stDevPassPerfStatics.u32LastUpdatedVariance[eOps] = 0;
            pstDevPass->stDevPassPerfStatics.u32LastUpdatedAverage[eOps] = 0;
        }
        pstDevPass->stDevPassPerfStatics.u32LastUpdatedMaxVal[eOps] = pstDevPass->stDevPassPerfStatics.u32AccumMaxVal[eOps];
        pstDevPass->stDevPassPerfStatics.u32AccumMaxVal[eOps] = 0;
        pstDevPass->stDevPassPerfStatics.u32CurAccumVariance[eOps] = 0;
        pstDevPass->stDevPassPerfStatics.u32CurAccumFPS[eOps] = 0;
        pstDevPass->stDevPassPerfStatics.u32CurAccumTimeInNS[eOps] = 0;
        pstDevPass->stDevPassPerfStatics.u32LastUpdateFPSJiffies[eOps] = jiffies;
    }
}

static inline const char *_MI_SYS_IMPL_ChnPass_ActionName(MI_SYS_CHNPASS_OPS_TYPE eOps)
{
    switch (eOps)
    {
        case MI_SYS_CHNOPS_PREPROCESS_INPUTTASK:
            return "OnPreProcessInputTask";
        case MI_SYS_CHNOPS_ENQUEUE_INPUTTASK:
            return "EnqueueInputTask";
        case MI_SYS_CHNOPS_BARRIER_INPUTTASK:
            return "BarrierInputTask";
        case MI_SYS_CHNOPS_CHECK_INPUTTASK:
            return "CheckInputTaskStatus";
        case MI_SYS_CHNOPS_DEQUEUE_INPUTTASK:
            return "DequeueInputTask";
        case MI_SYS_CHNOPS_POLL_ASYNC_OUTPUTTASK:
            return "OnPollingAsyncOutputTaskConfig";
        case MI_SYS_CHNOPS_ENQUEUE_ASYNC_OUTPUTTASK:
            return "EnqueueAsyncOutputTask";
        case MI_SYS_CHNOPS_BARRIER_ASYNC_OUTPUTTASK:
            return "BarrierAsyncOutputTask";
        case MI_SYS_CHNOPS_CHECK_OUTPUTTASK:
            return "CheckOutputTaskStatus";
        case MI_SYS_CHNOPS_DEQUEUE_OUTPUTTASK:
            return "DequeueOutputTask";
        case MI_SYS_CHNOPS_FINISH_DMA_DISPATCH:
            return "FinDMADispatch";
        default:
            MI_SYS_BUG_ON(872, 1);
    }
    return NULL;
}

static inline const char *_MI_SYS_IMPL_DEVPass_ActionName(MI_SYS_DEVPASS_OPS_TYPE eOps)
{
    switch (eOps)
    {
        case MI_SYS_DEVOPS_ASYNC_PULSE_KICKOFF_DELAY:
            return "PulseBufTransferDelay";
        case MI_SYS_DEVOPS_KICKOFF_INTERVAL:
            return "KickoffInterval";
        case MI_SYS_DEVOPS_NEXTQUEUE_PENDING_DELAY:
            return "NextQueuePendingTime";
        default:
            MI_SYS_BUG_ON(865, 1);
    }
    return NULL;
}

MI_S32 MI_COMMON_CreatePoll(MI_COMMON_PollFile_t **ppstPollFile,
                            MI_COMMON_PollFlag_e (*fState)(MI_COMMON_PollFile_t *),
                            void (*fRelease)(MI_COMMON_PollFile_t *));
int MI_COMMON_PollRelease(MI_COMMON_PollFile_t **ppstPollFile);
int MI_COMMON_PollPut(struct file *filp);
void MI_COMMON_PollDetach(MI_COMMON_PollFile_t **ppstPollFile);

#endif
