#ifndef _INTERFACE_INCLUDE_SYS_MI_SYS_IMPL_H_
#define _INTERFACE_INCLUDE_SYS_MI_SYS_IMPL_H_

#include "../../../impl/sys/mi_sys_buf_mgr.h"
#include "../../../impl/sys/mi_sys_chunk.h"
#include "../../../impl/sys/mi_sys_frc.h"
#include "../../../impl/sys/mi_sys_inferGraph.h"
#include "../../../impl/sys/mi_sys_mma_heap.h"
#include "../../../mhal/include/common/mhal_common.h"
#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_sys_internal.h"
#include "mi_sys_internal_rel.h"
#include "mi_sys_proc_fs_internal.h"

struct MI_SYS_BufFieldInfo_s
{
    MI_VIRT mMagicNum : 16;
    MI_VIRT mChnId : 6;
    MI_VIRT bChnBuf : 1;
    MI_VIRT mModDev;
};

typedef struct MI_SYS_BufFieldInfo_s MI_SYS_BufFieldInfo_t;

struct MI_SYS_BindParam_s
{
    MI_SYS_BindType_e eBindType;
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
    MI_BOOL bVirtualUserPort;
    mi_sys_FrameRate_t stSrcFrmrate;
    mi_sys_FrameRate_t stDstFrmrate;
    MI_SYS_Frc_RateClac_t stRtFRC[2];
    MI_U32 u32BufRcParamDispatch;
    MI_U32 u32BufRcParamAlloc;
    mi_sys_FrameRate_t stLastPeriodFR;
    MI_U32 u32GetTotalCnt;
    MI_U32 u32GetOkCnt;
    MI_U32 u32FinishCnt;
    MI_U32 u32RewindCnt;
    MI_U32 u32DropCnt;
    MI_BOOL bEnablePattern;
    MI_SYS_Buf_Ref_t *pstPatternBufRef;
    MI_SYS_ChnPortFrcAttr_t stFrcAttr;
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
    CamOsTsem_t stPortSateSemlock;
    CamOsCondition_t stTcondWaitBufClear;
    struct CamOsListHead_t cur_working_input_queue;
    struct CamOsListHead_t direct_input_queue;
    struct MI_SYS_OutputPort_s *pstBindPeerOutputPort;
    struct mi_sys_Allocator_s *pstCusBufAllocator;
    struct MI_SYS_BindParam_s stBindParam;
    MI_SYS_FrameBufExtraConfig_t stInputBufExtraConf;
    MI_BOOL bClearWholeBuf;
    MI_U8 u8PortBufName[16];
    MI_SYS_InputPortInferDAG_Info_t stInferDAGInfo;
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
    CamOsAtomic_t usrOutputPortBufQueuePipeBufCnt;
    MI_SYS_Frc_RateClac_t stRtFRC[2];
    MI_U32 u32GetTotalCnt;
    MI_U32 u32GetOkCnt;
    MI_U32 u32FinishCnt;
    MI_U32 u32RewindCnt;
    struct MI_SYS_InputPort_s *pstUserPort;
    struct MI_SYS_Buf_Queue_s stDrvBkRefFifoQueue;
    struct MI_SYS_Buf_Queue_s stUsrGetFifoBufQueue;
    MI_U64 u64UsrGetFifoBufQueueAddCnt;
    MI_U64 u64UsrGetFifoBufQueueDiscardCnt;
    struct mi_sys_Allocator_s *pstCusBufAllocator;
    struct mi_sys_Allocator_s *pstOutputBufAllocator;
    struct MI_SYS_ChnPass_s *pstChnPass;
    struct MI_SYS_DevPass_s *pstDevPass;
    CamOsTsem_t stBindedInputListSemlock;
    struct CamOsListHead_t stBindPeerInputPortList;
    CamOsTsem_t stPollSemlock;
    CamOsTsem_t stPortSateSemlock;
    CamOsCondition_t stTcondWaitBufClear;
    MI_S32 s32Fd;
    MI_COMMON_PollFile_t *pstPollFile;
    MI_U32 u32SequenceNumber;
    MI_SYS_ChnPort_t stMTtestChnPort;
    MI_SYS_FrameBufExtraConfig_t stOutputBufExtraRequirements;
    MI_SYS_FrameBufExtraConfig_t stUserOutPutBufExtraRequirements;
    MI_BOOL bClearWholeBuf;
    MI_BOOL bForeAlloc;
    MI_BOOL bEnableLowLatency;
    MI_U32 u32LowLatencyParam;
    MI_U8 u8PortBufName[16];
};

typedef struct MI_SYS_OutputPort_s MI_SYS_OutputPort_t;

struct MI_SYS_ChnPass_s
{
    MI_U8 u8MaxEnqueueTasks;
    unsigned int u32MagicNumber;
    MI_S32 s32PassId;
    MI_U32 u32InputPortNum;
    MI_U32 u32OutputPortNum;
    CamOsAtomic_t atomDoDirectCnt;
    struct MI_SYS_DevChn_s *pstDevChn;
    struct MI_SYS_DevPass_s *pstDevPass;
    MI_SYS_InputPort_t *pstInputPorts;
    MI_SYS_OutputPort_t *pstOutputPorts;
    MI_VIRT vLastOutputAllocFailedWarningJiffies;
    MI_VIRT vLastSuccessPreProcessInputTaskJiffies;
};

typedef struct MI_SYS_ChnPass_s MI_SYS_ChnPass_t;

struct MI_SYS_DevChn_s
{
    unsigned int u32MagicNumber;
    MI_BOOL bChnEnable;
    MI_U32 u32ChannelId;
    char *pu8MMAHeapName;
    CamOsAtomic_t chnIsrDone;
    struct MI_SYS_ModDev_s *pstModDev;
    MI_SYS_ChnPass_t astChnPass[4];
    MI_S32 s32Pid;
    CamOsAtomic_t s32ChnUsdCurrentBufSize;
    CamOsAtomic_t s32ChnUsdPeakBufSize;
    MI_U32 u32VirtRunCount;
    MI_U32 au32PreTaskCnt[3];
    MI_U32 au32EnqTaskCnt[5];
    MI_U32 au32CheckInputTaskCnt[5];
    MI_U32 au32DeqInputTaskCnt[5];
    MI_U32 au32CheckOutputTaskCnt[5];
    MI_U32 au32DeqOutputTaskCnt[5];
    MI_U32 u32BarrierTaskCnt;
};

typedef struct MI_SYS_DevChn_s MI_SYS_DevChn_t;

struct mi_sys_DevPassRTInfo_s
{
    struct MI_SYS_Cmdq_Info_s *pCmdInf;
    MI_SYS_DEV_PASS_HANDLE pstBarriedDevPass;
    struct CamOsListHead_t list_of_later_barrier_devpass;
    struct CamOsListHead_t stDMABasedLowLatencyOutputTaskPendingList;
    MI_BOOL bRenderDelayProcDevPassPhase;
    struct MI_SYS_DevPass_s *pstDelayProcDevPass;
    MI_U32 u32InferPulseIndex;
    MI_BOOL bMainWorkerThread;
    char comm_name[16];
};

typedef struct mi_sys_DevPassRTInfo_s mi_sys_DevPassRTInfo_t;

typedef enum
{
    E_MI_SYS_THREAD_NONE = 0,
    E_MI_SYS_THREAD_RUNNING = 1,
    E_MI_SYS_THREAD_EXITING = 2,
} MI_SYS_ThreadStatus_e;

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
    CamOsCondition_t directbuftask_waitqueue;
    CamOsCondition_t input_thread_waitqueue;
    CamOsCondition_t output_thread_waitqueue;
    CamOsCondition_t input_buf_monitor_waitqueue;
    CamOsCondition_t dev_config_sync_waitqueue;
    CamOsTsem_t input_task_semlock;
    struct CamOsListHead_t input_working_tasklist;
    CamOsTsem_t lazzy_rewind_inputtask_semlock;
    struct CamOsListHead_t lazzy_rewind_inputtask_list;
    CamOsTsem_t output_task_semlock;
    struct CamOsListHead_t output_working_tasklist;
    struct CamOsListHead_t output_finished_tasklist;
    CamOsTsem_t input_workingqueue_semlock;
    struct CamOsListHead_t cur_working_input_queue;
    struct CamOsListHead_t direct_input_queue;
    MI_U32 u32CurWorkingSequenceNumber;
    struct CamOsListHead_t listhead_in_later_barrier_list;
    long unsigned int last_inputbuf_process_tick;
    MI_S64 last_async_wakeup_event_NS;
    struct MI_SYS_Cmdq_Info_s *pstLastCmdQ;
    MI_SYS_DevPassInferDAG_Info_t stInferDAGInfo;
    MI_SYS_ChnPass_t *pstLastNeedToBarrierChnPass;
    struct mi_sys_DevPassRTInfo_s *pstLoggedRT;
    MI_U32 *pu32OutputPortsSequenceNumber;
    MI_U32 u32ISRCnt;
    MI_U32 bNewEvent;
    MI_BOOL bInternalInputDequeueEvent;
    MI_SYS_ThreadStatus_e eThreadStatus;
    MI_BOOL bThreadExist;
    MI_BOOL bNeedSyncDevConfig;
    MI_BOOL bWaitCmdqDone;
    CamOsTsem_t stSyncDevSemlock;
    MI_U16 u16CmdqIntLastKickoffFence;
    MI_VIRT vWorkerThreadStartJiffies;
    MI_S64 s64LastKickoffTimeStamp;
    MI_S64 s64LastNextToDoQueueApplyTimeStamp;
    MI_U32 u32CMDQISRCnt;
    MI_U32 u32DevISRCnt;
    mi_sys_ChnInputTaskInfo_t *pstLastBarrierInputTaskInfo;
    mi_sys_ChnOutputTaskInfo_t *pstLastBarrierOutputTaskInfo;
};

typedef struct MI_SYS_DevPass_s MI_SYS_DevPass_t;

struct MI_SYS_UsePreDevSramInfo_s
{
    MI_SYS_SramStatus_e eSramStatus;
    MI_SYS_RAM_e eSram;
    MI_PHY phySramAddr;
    MI_U32 u32SramSize;
};

typedef struct MI_SYS_UsePreDevSramInfo_s MI_SYS_UsePreDevSramInfo_t;

struct MI_SYS_DevSramInfo_s
{
    CamOsTsem_t stDevSramSemlock;
    MI_SYS_SramStatus_e eSramStatus;
    MI_BOOL bIsAllocDev;
    MI_SYS_RAM_e eSram;
    MI_PHY phySramAddr;
    MI_U32 u32SramSize;
    MI_SYS_UsePreDevSramInfo_t stUsePreDevSraminfo;
    struct MI_SYS_ModDev_s *pstShareSramDev;
};

typedef struct MI_SYS_DevSramInfo_s MI_SYS_DevSramInfo_t;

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
    MI_U16 u16CpuMaskAffinity;
    MI_U64 u64DevAddrRange;
    MI_PHY phyDevBaseAddr;
    struct CamOsListHead_t listModDev;
    void *pUsrData;
    mi_sys_ModuleDevOps_t astModuleDevOps;
    MI_SYS_DevPass_t *pstDevPasses;
    CamOsAtomic_t s32DevUsdCurrentBufSize;
    CamOsAtomic_t s32DevUsdPeakBufSize;
    MI_SYS_DevSramInfo_t stDevSramInfo;
    struct mi_sys_Allocator_s *pstHWRingBufCusBufAllocator;
    struct MI_SYS_DevChn_s astDevChn[0];
};

typedef struct MI_SYS_ModDev_s MI_SYS_ModDev_t;

struct mi_sys_InternalChnOutputTaskInfo_s
{
    struct CamOsListHead_t list_in_work_queue;
    MI_SYS_DevPass_t *pstDevPass;
    MI_SYS_ChnPass_t *pstChnPass;
    MI_VIRT vEnqueueJiffies;
    MI_VIRT vLastWarningJiffies;
    MI_U16 u16SWKickOffFence;
    MI_U16 u16CmdqResetCount;
    MI_BOOL bFenceDone;
    struct MI_SYS_Cmdq_Info_s *pKickoffCmdInf;
    mi_sys_ChnOutputTaskInfo_t stOutputTaskInfo;
    struct MI_SYS_DirectBufInfo_s *pstDirecBufInfo;
};

typedef struct mi_sys_InternalChnOutputTaskInfo_s mi_sys_InternalChnOutputTaskInfo_t;

struct mi_sys_InternalChnInputTaskInfo_s
{
    struct CamOsListHead_t list_in_work_queue;
    MI_SYS_DevPass_t *pstDevPass;
    MI_SYS_ChnPass_t *pstChnPass;
    MI_U64 u64InputTaskPTS;
    MI_VIRT vEnqueueJiffies;
    MI_VIRT vLastWarningJiffies;
    MI_U16 u16SWKickOffFence;
    MI_U16 u16CmdqResetCount;
    MI_BOOL bFenceDone;
    struct MI_SYS_Cmdq_Info_s *pKickoffCmdInf;
    mi_sys_ChnInputTaskInfo_t stInputTaskInfo;
    struct MI_SYS_DirectBufInfo_s *pstDirecBufInfo;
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
    MI_SYS_Buf_Ref_t *pstBufRef;
    union
    {
        MI_SYS_ChnPort_t stChnPort;
        MI_SYS_DRV_HANDLE miSysDrvHandle;
    };
    MI_U32 u32ExtraFlags;
    MI_S32 s32Pid;
    MI_PHY phyAddr;
    MI_VIRTx2 v2BufInfo;
    MI_SYS_BUF_HANDLE BufHandle;
};

typedef struct MI_SYS_BufHandleIdrData_s MI_SYS_BufHandleIdrData_t;

struct MI_SYS_DevChnPrivateMMAHeap_s
{
    MI_U32 u32Devid;
    MI_S32 s32ChnId;
    MI_S32 s32Pid;
    MI_SYS_InsidePrivatePoolType_e ePrivatePoolType;
    struct mi_sys_Allocator_s *pstCustAlloc;
    MI_SYS_Chunk_Mgr_t privheap_chunk_mgr;
    MI_PHY u64DevPrivHeapBasePA;
    struct CamOsListHead_t list_dev_chn_heap;
    MI_U8 au8MmaName[32];
};

typedef struct MI_SYS_DevChnPrivateMMAHeap_s MI_SYS_DevChnPrivateMMAHeap_t;

struct MI_SYS_ChnPortOutputPrivateMMAHeap_s
{
    MI_U32 u32Devid;
    MI_U32 u32ChnId;
    MI_U32 u32Port;
    MI_S32 s32Pid;
    MI_SYS_Mma_Allocator_t *pstChnPortBufBufMmaAllocator;
    struct CamOsListHead_t list_dev_chn_port_buf_heap;
};

typedef struct MI_SYS_ChnPortOutputPrivateMMAHeap_s MI_SYS_ChnPortOutputPrivateMMAHeap_t;

typedef MI_S32 (*FreeMemFunc)(MI_U8 **, MI_U32 *);

struct MI_SYS_FreeLxMem_Cmd_s
{
    char *cmd;
    MI_U8 arg_num;
    FreeMemFunc freeMemFunc;
    MI_U8 *arg[3];
};

typedef struct MI_SYS_FreeLxMem_Cmd_s MI_SYS_FreeLxMem_Cmd_t;

struct MI_SYS_DirectBufInfo_s
{
    MI_U32 u32MagicNumber;
    MI_U32 u32SequenceNumber;
    MI_SYS_DevPass_t *pstDevPass;
    CamOsAtomic_t s32DirectBufInfoRefCnt;
    MI_SYS_DirectBufTask_t stDirectBufTask;
    struct CamOsListHead_t list_in_DirectInfoQueue;
    mi_sys_TaskStatus_e eInputTaskStatus;
    mi_sys_TaskStatus_e eOutputTaskStatus;
    MI_BOOL bBlock;
};

typedef struct MI_SYS_DirectBufInfo_s MI_SYS_DirectBufInfo_t;

MI_S32 MI_SYS_IMPL_Init(void);

MI_S32 MI_SYS_IMPL_Exit(void);

void MI_SYS_IMPL_Suspend(void);

MI_S32 MI_SYS_IMPL_Resume(void);

MI_S32 MI_SYS_IMPL_BindChnPort(MI_SYS_ChnPort_t *pstSrcChnPort, MI_SYS_ChnPort_t *pstDstChnPort, MI_SYS_BindType_e eBindType, MI_U32 u32BindParam);

MI_S32 MI_SYS_IMPL_SetChnOutputPortUserFrc(MI_SYS_ChnPort_t *pstChnPort, MI_SYS_ChnPortFrcAttr_t *pstFrcAttr);

MI_S32 MI_SYS_IMPL_GetInputPortFrc(MI_SYS_ChnPort_t *pstChnPort, MI_SYS_ChnPortFrcAttr_t *pstFrcAttr);

MI_S32 MI_SYS_IMPL_SetInputPortFrc(MI_SYS_ChnPort_t *pstChnPort, MI_SYS_ChnPortFrcAttr_t *pstFrcAttr);

MI_S32 MI_SYS_IMPL_UserSetChnOutPortBufExtConf(MI_SYS_ChnPort_t *pstChnPort, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf);

MI_S32 MI_SYS_IMPL_UnBindChnPort(MI_SYS_ChnPort_t *pstSrcChnPort, MI_SYS_ChnPort_t *pstDstChnPort);

MI_S32 MI_SYS_IMPL_GetBindbyDest(MI_SYS_ChnPort_t *pstChnInputPort, MI_SYS_ChnPort_t *pstChnOutputPort, MI_SYS_BindType_e *peBindType);

MI_S32 MI_SYS_IMPL_GetVersion(MI_SYS_Version_t *pstVersion);

MI_S32 MI_SYS_IMPL_GetCurPts(MI_U64 *pu64Pts);

MI_S32 MI_SYS_IMPL_MiPts2BootTimePts(MI_U64 u64MiPts, MI_U64 *pu64BootPts);

MI_S32 MI_SYS_IMPL_InitPtsBase(MI_U64 u64PtsBase);

MI_S32 MI_SYS_IMPL_SyncPts(MI_U64 u64Pts);

MI_S32 MI_SYS_IMPL_Va2Pa(void *pVirAddr, MI_PHY *pPhyAddr);

MI_S32 MI_SYS_IMPL_SetReg(MI_U32 u32RegAddr, MI_U16 u16Value, MI_U16 u16Mask);

MI_S32 MI_SYS_IMPL_GetReg(MI_U32 u32RegAddr, MI_U16 *pu16Value);

MI_S32 MI_SYS_IMPL_SetChnMMAConf(MI_ModuleId_e eModId, MI_U32 u32DevId, MI_U32 u32ChnId, MI_U8 *pu8MMAHeapName);

MI_S32 MI_SYS_IMPL_GetChnMMAConf(MI_ModuleId_e eModId, MI_U32 u32DevId, MI_U32 u32ChnId, void *data, MI_U32 u32Length);

MI_S32 MI_SYS_IMPL_ChnInputPortGetBuf(MI_SYS_ChnPort_t *pstChnPort, MI_SYS_BufConf_t *pstBufConf, MI_SYS_BufInfo_t *pstBufInfo, MI_SYS_BUF_HANDLE *BufHandle, MI_S32 s32TimeOutMS, MI_U32 u32ExtraFlags);

MI_S32 MI_SYS_IMPL_ChnInputPortPutBuf(MI_SYS_BUF_HANDLE BufHandle, MI_SYS_BufInfo_t *pstBufInfo, MI_BOOL bDropBuf);

MI_S32 MI_SYS_IMPL_ChnOutputPortGetBuf(MI_SYS_ChnPort_t *pstChnPort, MI_SYS_BufInfo_t *pstBufInfo, MI_SYS_BUF_HANDLE *BufHandle, MI_U32 u32ExtraFlags);

MI_S32 MI_SYS_IMPL_ChnOutputPortPutBuf(MI_SYS_BUF_HANDLE BufHandle);

MI_S32 MI_SYS_IMPL_InjectBuf(MI_SYS_BUF_HANDLE handle, MI_SYS_ChnPort_t *pstChnInputPort);

MI_S32 MI_SYS_IMPL_SetChnOutputPortDepth(MI_SYS_ChnPort_t *pstChnPort, MI_U32 u32UserFrameDepth, MI_U32 u32BufQueueDepth);

MI_S32 MI_SYS_IMPL_GetChnOutputPortDepth(MI_SYS_ChnPort_t *pstChnPort, MI_U32 *pu32UserFrameDepth, MI_U32 *pu32BufQueueDepth);

MI_SYS_DRV_HANDLE MI_SYS_IMPL_RegisterDev(mi_sys_ModuleDevInfo_t *pstModuleInfo, void *pUsrData, mi_sys_ModuleDevProcfsOps_t *pstModuleProcfsOps, struct proc_dir_entry *proc_dir_entry);

MI_SYS_DRV_HANDLE MI_SYS_IMPL_RegisterDevRel(mi_sys_ModuleDevInfoRel_t *pstModDevInfo, void *pUsrData, mi_sys_ModuleDevProcfsOps_t *pstModuleProcfsOps, struct proc_dir_entry *proc_dir_entry);

MI_S32 MI_SYS_IMPL_UnRegisterDev(MI_SYS_DRV_HANDLE miSysDrvHandle);

MI_SYS_ModDev_t *_MI_SYS_IMPL_GetModDevInfoById(MI_ModuleId_e eModId, MI_U32 u32DevId);

MI_S32 MI_SYS_IMPL_GetChnBufInfo(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_U32 u32PassId, mi_sys_ChnBufInfo_t *pstChnBufInfo);

MI_S32 MI_SYS_IMPL_EnableChannel(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId);

MI_S32 MI_SYS_IMPL_DisableChannel(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId);

MI_S32 MI_SYS_IMPL_EnableOutputPort(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId);

MI_S32 MI_SYS_IMPL_DisableOutputPort(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId, MI_BOOL bIsbBlock, MI_S32 s32TimeOutMs);

MI_S32 MI_SYS_IMPL_SetOutputPortBufExtConf(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf);

MI_S32 MI_SYS_IMPL_GetOutputPortBufExtConf(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf);

MI_S32 MI_SYS_IMPL_SetInputPortBufExtConf(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf);

MI_S32 MI_SYS_IMPL_GetInputPortBufExtConf(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf);

MI_S32 MI_SYS_IMPL_SetOutputPortBufForceAlloc(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_U32 u32PortId, MI_BOOL bForceAlloc);

MI_S32 MI_SYS_IMPL_SetOutputPortBufClearConf(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId, MI_BOOL bClear);

MI_S32 MI_SYS_IMPL_SetInputPortBufClearConf(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId, MI_BOOL bClear);

MI_S32 MI_SYS_IMPL_SetOutputPortUserFIFOBlockMode(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_U32 u32PortId, MI_BOOL mode);

MI_S32 MI_SYS_IMPL_EnableInputPort(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId);

MI_S32 MI_SYS_IMPL_DisableInputPort(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId, MI_BOOL bIsbBlock, MI_S32 s32TimeOutMs);

MI_S32 MI_SYS_IMPL_SetInputPortSidebandMsg(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId, MI_U64 u64SidebandMsg);

MI_S32 MI_SYS_IMPL_GetOutputPortSidebandMsg(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId, MI_U64 *pu64SidebandMsg);

MI_S32 MI_SYS_IMPL_SetOutputPortUsrAllocator(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_U32 u32OutputportId, mi_sys_Allocator_t *pstUserAllocator);

MI_S32 MI_SYS_IMPL_SetInputPortUsrAllocator(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32InputportId, mi_sys_Allocator_t *pstUserAllocator);

MI_S32 MI_SYS_IMPL_SetPeerOutputPortCusAllocator(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32InputportId, mi_sys_Allocator_t *pstUserAllocator);

MI_S32 MI_SYS_IMPL_MmapBufToMultiUserVirAddr(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_SYS_BufInfo_t *pstBufInfo, void **ppBufHandle, MI_BOOL bCache, MI_BOOL bFlushCache);

MI_S32 MI_SYS_IMPL_UnmapBufToMultiUserVirAddr(MI_SYS_DRV_HANDLE miSysDrvHandle, void *pBufHandle, MI_SYS_BufInfo_t **ppstBufInfo, MI_BOOL bFlushCache);

MI_PHY MI_SYS_IMPL_Cpu2MiuBusAddr(MI_PHY cpu_addr);

MI_PHY MI_SYS_IMPL_Miu2CpuBusAddr(MI_PHY miu_phy_addr);

MI_S32 MI_SYS_IMPL_ReadUuid(MI_U64 *u64Uuid);

MI_BOOL MI_SYS_IMPL_bInternalBusExchgmode(MI_SYS_BindType_e eBindType);

MI_BOOL MI_SYS_IMPL_bLowLatencyKickOff(MI_SYS_BindType_e eBindType);

MI_S32 MI_SYS_IMPL_GetPollData(MI_SYS_ChnPort_t *pstChnPort, void **pPrivate);

MI_S32 MI_SYS_IMPL_PutPollData(MI_S32 s32Fd);

MI_S32 MI_SYS_IMPL_GetFdFromChnPort(MI_SYS_ChnPort_t *pstChnPort, MI_S32 *s32Fd);

MI_S32 MI_SYS_IMPL_SetFdToChnPort(MI_SYS_ChnPort_t *pstChnPort, MI_S32 s32Fd);

MI_S32 MI_SYS_IMPL_IsMmuMma(MI_BOOL *pbMmuMma);

MI_S32 MI_SYS_IMPL_GetModuleMMaHeapName(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U8 *pu8MmaHeapName, MS_U32 u32MmaHeapNameSize, MI_U32 u32MmaSize);

MI_S32 MI_SYS_IMPL_GetDeviceBaseAddr(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_PHY *pphyAddr);

MI_S32 MI_SYS_IMPL_EnableChnOutputPortLowLatency(MI_SYS_ChnPort_t *pstChnPort, MI_BOOL bEnable, MI_U32 u32Param);

MI_S32 MI_SYS_IMPL_FreeMMAPReservedArea(MI_U8 *pMMAPReserverAreaName);

MI_S32 MI_SYS_IMPL_ChnGetBufHandleType(MI_SYS_BUF_HANDLE BufHandle, MI_S32 s32Pid, MI_SYS_IDR_BUF_TYPE_e *pBufType);

MI_S32 MI_SYS_IMPL_ChnDupBufHandle(MI_SYS_BUF_HANDLE srcBufHandle, MI_SYS_BUF_HANDLE *pDupTargetBufHandle);

MI_SYS_DevChn_t *MI_SYS_IMPL_GetDevChnInfo(MI_VIRTx2 v2BufInfo);

MI_S32 MI_SYS_Pass_NotifySyncDevConfig(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_S32 s32PassId, MI_S32 bWaitCmdqDone, MI_S32 s32TimeOutMs);

static inline MI_BOOL _MI_SYS_IMPL_RejectCmdq(MI_SYS_DevPass_t *pstDevPass)
{
    MI_U32 u32CmdqBufSize = 0;

    if (!pstDevPass || !pstDevPass->stPassOpsInfo.RejectCmdq)
        return TRUE;
    return pstDevPass->stPassOpsInfo.RejectCmdq(pstDevPass, pstDevPass->s32PassId, &u32CmdqBufSize, pstDevPass->pstModDev->pUsrData) ? TRUE : FALSE;
}

static inline MI_U32 _MI_SYS_IMPL_DevPassCmdqBufSize(MI_SYS_DevPass_t *pstDevPass)
{
    MI_U32 u32CmdqBufSize = 0;

    if (pstDevPass->stPassOpsInfo.RejectCmdq)
        pstDevPass->stPassOpsInfo.RejectCmdq(pstDevPass, pstDevPass->s32PassId, &u32CmdqBufSize, pstDevPass->pstModDev->pUsrData);
    return u32CmdqBufSize;
}

static inline const char *_MI_SYS_IMPL_ChnPass_ActionName(MI_SYS_CHNPASS_OPS_TYPE eOps)
{
    switch (eOps)
    {
        case E_MI_SYS_CHNOPS_PREPROCESS_INPUTTASK:
            return "OnPreProcessInputTask";
        case E_MI_SYS_CHNOPS_ENQUEUE_INPUTTASK:
            return "EnqueueInputTask";
        case E_MI_SYS_CHNOPS_BARRIER_INPUTTASK:
            return "BarrierInputTask";
        case E_MI_SYS_CHNOPS_CHECK_INPUTTASK:
            return "CheckInputTaskStatus";
        case E_MI_SYS_CHNOPS_DEQUEUE_INPUTTASK:
            return "DequeueInputTask";
        case E_MI_SYS_CHNOPS_POLL_ASYNC_OUTPUTTASK:
            return "OnPollingAsyncOutputTaskConfig";
        case E_MI_SYS_CHNOPS_ENQUEUE_ASYNC_OUTPUTTASK:
            return "EnqueueAsyncOutputTask";
        case E_MI_SYS_CHNOPS_BARRIER_ASYNC_OUTPUTTASK:
            return "BarrierAsyncOutputTask";
        case E_MI_SYS_CHNOPS_CHECK_OUTPUTTASK:
            return "CheckOutputTaskStatus";
        case E_MI_SYS_CHNOPS_DEQUEUE_OUTPUTTASK:
            return "DequeueOutputTask";
        default:
            BUG();
    }
    return NULL;
}

static inline MI_U16 _MI_SYS_IMPL_Lcm(MI_U16 value1, MI_U16 value2)
{
    MI_U32 u32Max;
    MI_U32 u32Min;
    MI_U32 u32Temp;

    if (value1 == value2 || value1 == 0)
        return value2;
    if (value2 == 0)
        return value1;
    u32Max = value1 < value2 ? value2 : value1;
    u32Min = value1 < value2 ? value1 : value2;
    do
    {
        u32Temp = u32Max % u32Min;
        u32Max = u32Min;
        u32Min = u32Temp;
    } while (u32Min != 0);
    return CamOsMathDivU64((MI_U64)value1 * value2, u32Max, NULL);
}

static inline void _MI_SYS_IMPL_MergeBufExtraRequirement(MI_SYS_FrameBufExtraConfig_t *pstDstConf, MI_SYS_FrameBufExtraConfig_t *pstSrcConf)
{
    if (!pstDstConf || !pstSrcConf)
    {
        CamOsPrintf("[%d] BUGON!\n", 881);
        BUG();
    }
    pstDstConf->u16BufHAlignment = _MI_SYS_IMPL_Lcm(pstDstConf->u16BufHAlignment, pstSrcConf->u16BufHAlignment);
    pstDstConf->u16BufVAlignment = _MI_SYS_IMPL_Lcm(pstDstConf->u16BufVAlignment, pstSrcConf->u16BufVAlignment);
    pstDstConf->u16BufChromaAlignment = _MI_SYS_IMPL_Lcm(pstDstConf->u16BufChromaAlignment, pstSrcConf->u16BufChromaAlignment);
    pstDstConf->u16BufCompressAlignment = _MI_SYS_IMPL_Lcm(pstDstConf->u16BufCompressAlignment, pstSrcConf->u16BufCompressAlignment);
    pstDstConf->u16BufExtraSize = pstDstConf->u16BufExtraSize > pstSrcConf->u16BufExtraSize ? pstDstConf->u16BufExtraSize : pstSrcConf->u16BufExtraSize;
    if (pstSrcConf->bClearPadding)
        pstDstConf->bClearPadding |= 1;
}

#endif
