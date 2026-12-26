#ifndef _MI_SYS_INTERNAL_H_
#define _MI_SYS_INTERNAL_H_

struct MHAL_CMDQ_CmdqInterface_s;
typedef struct MI_SYS_BufConf_s MI_SYS_BufConf_t;
typedef struct MI_SYS_BufFrameConfig_s MI_SYS_BufFrameConfig_t;
typedef struct MI_SYS_BufInfo_s MI_SYS_BufInfo_t;
typedef struct MI_SYS_ChnPortFrcAttr_s MI_SYS_ChnPortFrcAttr_t;
typedef struct MI_SYS_ChnPort_s MI_SYS_ChnPort_t;
typedef struct MI_SYS_FrameBufExtraConfig_s MI_SYS_FrameBufExtraConfig_t;
typedef struct MI_SYS_FrameData_s MI_SYS_FrameData_t;
typedef struct MI_SYS_SidebandData_AeInfo_s MI_SYS_SidebandData_AeInfo_t;
typedef struct MI_SYS_WindowRect_s MI_SYS_WindowRect_t;
typedef struct mi_sys_AllocInfo_s mi_sys_AllocInfo_t;
typedef struct mi_sys_AllocatorEchoCmdInfo_s mi_sys_AllocatorEchoCmdInfo_t;
typedef struct mi_sys_Allocator_s mi_sys_Allocator_t;
typedef struct mi_sys_BindChnPort_s mi_sys_BindChnPort_t;
typedef struct mi_sys_BindSetting_s mi_sys_BindSetting_t;
typedef struct mi_sys_BufAllocationOps_s mi_sys_BufAllocationOps_t;
typedef struct mi_sys_BufAllocatorOps_s mi_sys_BufAllocatorOps_t;
typedef struct mi_sys_BufFrameSpecial_s mi_sys_BufFrameSpecial_t;
typedef struct mi_sys_BufferAllocation_s mi_sys_BufferAllocation_t;
typedef struct mi_sys_ChipInfo_s mi_sys_ChipInfo_t;
typedef struct mi_sys_ChnBufInfo_s mi_sys_ChnBufInfo_t;
typedef struct mi_sys_ChnInputTaskInfo_s mi_sys_ChnInputTaskInfo_t;
typedef struct mi_sys_ChnOutputTaskInfo_s mi_sys_ChnOutputTaskInfo_t;
typedef struct mi_sys_ChnTaskOutBufConfig_s mi_sys_ChnTaskOutBufConfig_t;
typedef struct mi_sys_DebugHandle_s mi_sys_DebugHandle_t;
typedef struct mi_sys_DevPassOpsInfo_s mi_sys_DevPassOpsInfo_t;
typedef struct mi_sys_DirectBufTask_s mi_sys_DirectBufTask_t;
typedef struct mi_sys_FrameRate_s mi_sys_FrameRate_t;
typedef struct mi_sys_InternalApis_s mi_sys_InternalApis_t;
typedef struct mi_sys_ModParaInfoArray_s mi_sys_ModParaInfoArray_t;
typedef struct mi_sys_ModParaInfo_s mi_sys_ModParaInfo_t;
typedef struct mi_sys_ModuleDevInfoRel_s mi_sys_ModuleDevInfoRel_t;
typedef struct mi_sys_ModuleDevInfo_s mi_sys_ModuleDevInfo_t;
typedef struct mi_sys_ModuleDevOps_s mi_sys_ModuleDevOps_t;
typedef struct mi_sys_PortBindCaps_s mi_sys_PortBindCaps_t;
typedef struct mi_sys_RingPoolConfig_s mi_sys_RingPoolConfig_t;
typedef struct mi_sys_RingPoolRecord_s mi_sys_RingPoolRecord_t;
struct CamOsListHead_t;

#include "cam_os_wrapper.h"
#include "cam_proc_wrapper.h"
#include "mhal_common.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_sys_internal_rel.h"
#include "mi_sys_sideband_datatype.h"

typedef void *MI_SYS_DEV_PASS_HANDLE;

typedef enum
{
    E_MI_SYS_CHIP_IDX_PRETZEL = 0,
    E_MI_SYS_CHIP_IDX_MACARON = 1,
    E_MI_SYS_CHIP_IDX_TAIYAKI = 2,
    E_MI_SYS_CHIP_IDX_PUDDING = 3,
    E_MI_SYS_CHIP_IDX_ISPAHAN = 4,
    E_MI_SYS_CHIP_IDX_TIRAMISU = 5,
    E_MI_SYS_CHIP_IDX_IKAYAKI = 6,
    E_MI_SYS_CHIP_IDX_MUFFIN = 7,
    E_MI_SYS_CHIP_IDX_MOCHI = 8,
    E_MI_SYS_CHIP_IDX_MARUKO = 9,
    E_MI_SYS_CHIP_IDX_OPERA = 10,
    E_MI_SYS_CHIP_IDX_SOUFFLE = 11,
    E_MI_SYS_CHIP_IDX_IFORD = 12,
    E_MI_SYS_CHIP_IDX_IFADO = 13,
    E_MI_SYS_CHIP_IDX_PCUPID = 14,
    E_MI_SYS_CHIP_IDX_IFACKEL = 15,
    E_MI_SYS_CHIP_IDX_IBOPPER = 16,
    E_MI_SYS_CHIP_IDX_JAGUAR1 = 17,
    E_MI_SYS_CHIP_IDX_IFLIEGEN = 18,
    E_MI_SYS_CHIP_IDX_MAX = 19,
} mi_sys_ChipIdx_e;

struct mi_sys_ChipInfo_s
{
    mi_sys_ChipIdx_e eChipIdx;
    char *szChipName;
};

typedef struct mi_sys_ChipInfo_s mi_sys_ChipInfo_t;

struct mi_sys_AllocatorEchoCmdInfo_s
{
    MI_U8 au8DirName[256];
    MI_U32 u32DirSize;
    MI_U32 offset;
    MI_U32 length;
};

typedef struct mi_sys_AllocatorEchoCmdInfo_s mi_sys_AllocatorEchoCmdInfo_t;

struct mi_sys_ChnInputTaskInfo_s
{
    MI_U8 u8PassId;
    MI_U16 u16ChnId;
    MI_U16 u16MaxValidInputPortNum;
    void *pInputTaskDrvPrivData;
    MI_SYS_BufInfo_t *pastInputPortBufInfo[3];
    MI_U16 u16TaskFence;
    MI_BOOL bDirectInputTask;
    MI_S64 s64TaskBufContentTimeStampInNS;
    MI_U32 u32TaskBufContentPendingInUS;
    MI_U64 u64FencePts;
};

typedef struct mi_sys_ChnInputTaskInfo_s mi_sys_ChnInputTaskInfo_t;

struct mi_sys_ChnTaskOutBufConfig_s
{
    MI_U16 u16ChnId;
    MI_BOOL bAllocModParaInfo;
    MI_BOOL bNeedAllocOutputBuf[9];
    MI_BOOL bSupportInplaceProcess[9];
    MI_U8 u8DupMultiPlaneMask[9];
    MI_SYS_BufConf_t astOutputPortPerfBufConfig[9];
};

typedef struct mi_sys_ChnTaskOutBufConfig_s mi_sys_ChnTaskOutBufConfig_t;

struct mi_sys_ChnOutputTaskInfo_s
{
    MI_U8 u8PassId;
    MI_U16 u16ChnId;
    MI_U16 u16MaxValidOutputPortNum;
    void *pOutputTaskDrvPrivData;
    MI_U32 au32LowLatenyParam[9];
    MI_BOOL bOutputPortMaskedByFrmrateCtrl[9];
    MI_SYS_BufInfo_t *pastOutputPortBufInfo[9];
    MI_U16 u16TaskFence;
    MI_BOOL bRewindOutputPortBuf[9];
    MI_BOOL bOutputPortBufPartialDone[9];
    long unsigned int bPartialDone[1];
    MI_BOOL bDirectOutputTask;
    MI_BOOL bOutputPortBufInplaceProcess[9];
    MI_U64 u64FencePts;
};

typedef struct mi_sys_ChnOutputTaskInfo_s mi_sys_ChnOutputTaskInfo_t;

struct mi_sys_ChnBufInfo_s
{
    MI_U16 u16ChannelId;
    MI_U8 u8InputPortNum;
    MI_U16 au16InputPortBufPendingCnt[3];
    MI_U8 u8OutputPortNum;
    MI_U16 au16InputPortBufMaxCnt[3];
    MI_U16 au16OutputPortBufUsrLockedNum[9];
    MI_U16 au16OutputPortBufInUsrFIFONum[9];
    MI_U16 au16OutputPortBufHoldbySelf[9];
    MI_U16 au16OutputPortBufHoldByDrv[9];
    MI_U16 au16OutputPortBufTotalInUsedNum[9];
};

typedef struct mi_sys_ChnBufInfo_s mi_sys_ChnBufInfo_t;

struct mi_sys_BufAllocationOps_s
{
    void (*OnRef)(struct mi_sys_BufferAllocation_s *);
    void (*OnUnref)(struct mi_sys_BufferAllocation_s *);
    void (*OnRelease)(struct mi_sys_BufferAllocation_s *);
    void *(*map_user)(struct mi_sys_BufferAllocation_s *);
    void (*unmap_user)(struct mi_sys_BufferAllocation_s *);
    void *(*vmap_kern)(struct mi_sys_BufferAllocation_s *);
    void (*vunmap_kern)(struct mi_sys_BufferAllocation_s *);
    void (*shrink_content)(struct mi_sys_BufferAllocation_s *);
};

typedef struct mi_sys_BufAllocationOps_s mi_sys_BufAllocationOps_t;

struct mi_sys_BufferAllocation_s
{
    unsigned int u32MagicNumber;
    CamOsAtomic_t stRefCnt;
    mi_sys_BufAllocationOps_t stOps;
    MI_SYS_BufInfo_t stBufInfo;
    void *private1;
    void *private2;
    void *private3;
    MI_S32 s32DevPassIdr;
    MI_BOOL bInplaceBuf;
};

typedef struct mi_sys_BufferAllocation_s mi_sys_BufferAllocation_t;

struct mi_sys_BufAllocatorOps_s
{
    MI_S32 (*OnRef)(struct mi_sys_Allocator_s *);
    MI_S32 (*OnUnref)(struct mi_sys_Allocator_s *);
    MI_S32 (*OnRelease)(struct mi_sys_Allocator_s *);
    mi_sys_BufferAllocation_t *(*alloc)(struct mi_sys_Allocator_s *, const char *, MI_SYS_BufConf_t *, MI_SYS_FrameBufExtraConfig_t *, struct mi_sys_AllocInfo_s *);
    int (*suit_bufconfig)(struct mi_sys_Allocator_s *, MI_SYS_BufConf_t *);
};

typedef struct mi_sys_BufAllocatorOps_s mi_sys_BufAllocatorOps_t;

struct mi_sys_Allocator_s
{
    CamOsAtomic_t stRefCnt;
    unsigned int u32MagicNumber;
    struct CamOsListHead_t stList;
    mi_sys_BufAllocatorOps_t *pstOps;
    MI_VIRTx2 v2Private;
};

typedef struct mi_sys_Allocator_s mi_sys_Allocator_t;

typedef enum
{
    E_MI_SYS_PASS_SKIP_NONE = 0,
    E_MI_SYS_PASS_SKIP_TEMPORARY = 1,
    E_MI_SYS_PASS_SKIP_PERSISTENT = 2,
} mi_sys_PassSkipMode_e;

typedef enum
{
    E_MI_SYS_TASK_RUNING = 0,
    E_MI_SYS_TASK_DONE = 1,
    E_MI_SYS_TASK_RETRY_LATER = 2,
    E_MI_SYS_TASK_DROP = 3,
    E_MI_SYS_TASK_PARTIAL_DONE = 4,
} mi_sys_TaskStatus_e;

typedef enum
{
    E_MI_SYS_TASK_PREPARE_SUCCESS = 0,
    E_MI_SYS_TASK_PREPARE_BUSY = 1,
    E_MI_SYS_TASK_PREPARE_DROP = 2,
} mi_sys_TaskPrepareRes_e;

typedef enum
{
    E_MI_SYS_NORMAL_STR = 0,
    E_MI_SYS_RUNTIME_PM = 1,
} MI_SYS_PmMode_e;

typedef enum
{
    E_MI_SYS_RECORDSTATUS_NORMAL = 0,
    E_MI_SYS_RECORDSTATUS_DROP = 1,
} mi_sys_RingPoolRecordStatus_e;

struct mi_sys_PortBindCaps_s
{
    MI_U16 u16PitchAlignment;
    MI_U16 u16HPixelAlignment;
    MI_U16 u16VPixelAlignment;
    MI_U16 u16ExtSupportedBindMode;
    MI_U16 u16RingModeLineCntExpMask;
    MI_U16 u16ExtSupportedParallelBindMode;
};

typedef struct mi_sys_PortBindCaps_s mi_sys_PortBindCaps_t;

struct mi_sys_BindSetting_s
{
    MI_U16 u16PitchAlignment;
    MI_U16 u16HPixelAlignment;
    MI_U16 u16VPixelAlignment;
    MI_U16 u16BindMode;
    MI_U16 u16RingLineCnt;
};

typedef struct mi_sys_BindSetting_s mi_sys_BindSetting_t;

struct mi_sys_BindChnPort_s
{
    MI_ModuleId_e eModId;
    MI_U8 u8DevId;
    MI_U16 u16ChnId;
    MI_U8 u8PassId;
    MI_U8 u8PortId;
};

typedef struct mi_sys_BindChnPort_s mi_sys_BindChnPort_t;

struct mi_sys_FrameRate_s
{
    MI_U32 u32Num;
    MI_U32 u32Den;
};

typedef struct mi_sys_FrameRate_s mi_sys_FrameRate_t;

struct mi_sys_BufFrameSpecial_s
{
    MI_U32 u32PhyOffset[3];
    MI_U32 u32Stride[3];
    MI_U32 u32BufSize;
};

typedef struct mi_sys_BufFrameSpecial_s mi_sys_BufFrameSpecial_t;

struct mi_sys_ModParaInfo_s
{
    MI_U32 u32SensorId;
    MI_U32 u32Fps;
    MI_U32 u32Shutter;
    MI_U32 u32Iso;
    MI_U32 u32IsoGain;
    MI_U32 u32SensorGain;
    MI_U32 u32IspGain;
    MI_U32 u32YDc;
    MI_U32 u32HistDelayIndex;
    MI_U32 u32Reserved[2];
};

typedef struct mi_sys_ModParaInfo_s mi_sys_ModParaInfo_t;

struct mi_sys_ModParaInfoArray_s
{
    mi_sys_ModParaInfo_t stParaInfos[4];
    MI_U32 u32FrameId;
    MI_U64 u64FrameStartPts;
    MI_SYS_SidebandData_AeInfo_t stAeInfo[4];
    MI_U32 u8SnrNum : 8;
    MI_U32 bNIRProcessed : 1;
    MI_U32 u32Reserved : 23;
};

typedef struct mi_sys_ModParaInfoArray_s mi_sys_ModParaInfoArray_t;

struct mi_sys_DevPassOpsInfo_s
{
    mi_sys_TaskPrepareRes_e (*OnPreProcessInputTask)(struct MHAL_CMDQ_CmdqInterface_s *, mi_sys_ChnInputTaskInfo_t *, mi_sys_ChnTaskOutBufConfig_t *, void *);
    mi_sys_TaskPrepareRes_e (*OnPrepareOutputTaskMetaInfo)(struct MHAL_CMDQ_CmdqInterface_s *, mi_sys_ChnInputTaskInfo_t *, mi_sys_ChnOutputTaskInfo_t *, void *);
    mi_sys_TaskStatus_e (*EnqueueInputTask)(struct MHAL_CMDQ_CmdqInterface_s *, mi_sys_ChnInputTaskInfo_t *, mi_sys_ChnOutputTaskInfo_t *, void *);
    MI_S32 (*BarrierInputTask)(struct MHAL_CMDQ_CmdqInterface_s *, mi_sys_ChnInputTaskInfo_t *, mi_sys_ChnOutputTaskInfo_t *, void *);
    mi_sys_TaskPrepareRes_e (*OnPrepareAsyncOutputTaskMetaInfo)(struct MHAL_CMDQ_CmdqInterface_s *, mi_sys_ChnOutputTaskInfo_t *, void *);
    mi_sys_TaskStatus_e (*EnqueueAsyncOutputTask)(struct MHAL_CMDQ_CmdqInterface_s *, mi_sys_ChnOutputTaskInfo_t *, void *);
    MI_S32 (*BarrierAsyncOutputTask)(struct MHAL_CMDQ_CmdqInterface_s *, mi_sys_ChnOutputTaskInfo_t *, void *);
    mi_sys_TaskStatus_e (*CheckInputTaskStatus)(struct MHAL_CMDQ_CmdqInterface_s *, mi_sys_ChnInputTaskInfo_t *, MI_U64, void *);
    mi_sys_TaskStatus_e (*DequeueInputTask)(struct MHAL_CMDQ_CmdqInterface_s *, mi_sys_ChnInputTaskInfo_t *, void *);
    mi_sys_TaskStatus_e (*CheckOutputTaskStatus)(struct MHAL_CMDQ_CmdqInterface_s *, mi_sys_ChnOutputTaskInfo_t *, MI_U64, void *);
    mi_sys_TaskStatus_e (*DequeueOutputTask)(struct MHAL_CMDQ_CmdqInterface_s *, mi_sys_ChnOutputTaskInfo_t *, void *);
    MI_S32 (*OnPollingAsyncOutputTaskConfig)(struct MHAL_CMDQ_CmdqInterface_s *, mi_sys_ChnTaskOutBufConfig_t *, MI_U32, void *);
    MI_BOOL (*NeedIndividualWorkThread)(MI_SYS_DRV_HANDLE, MI_U32 *, void *);
    MI_BOOL (*RejectCmdq)(MI_SYS_DRV_HANDLE, MI_U8, MI_U32 *, void *);
    MI_BOOL (*BarrierByPass)(struct MHAL_CMDQ_CmdqInterface_s *, MI_U8, void *);
    MI_S32 (*OnSyncDevConfig)(struct MHAL_CMDQ_CmdqInterface_s *, MI_BOOL *, void *);
    MI_BOOL (*WakeUpBySelf)(MI_SYS_DRV_HANDLE, MI_U8, void *);
    mi_sys_PassSkipMode_e (*CheckPassSkipMode)(MI_SYS_DRV_HANDLE, MI_U16, void *);
    MI_S32 (*OnGetInputPortBindCapability)(MI_SYS_DRV_HANDLE, mi_sys_BindChnPort_t *, mi_sys_BindChnPort_t *, mi_sys_PortBindCaps_t *, void *);
    MI_S32 (*OnGetOutputPortBindCapability)(MI_SYS_DRV_HANDLE, mi_sys_BindChnPort_t *, mi_sys_BindChnPort_t *, mi_sys_PortBindCaps_t *, void *);
    MI_S32 (*OnBindInputPort)(MI_SYS_DRV_HANDLE, mi_sys_BindChnPort_t *, mi_sys_BindChnPort_t *, mi_sys_BindSetting_t *, void *);
    MI_S32 (*OnBindInputPortPost)(MI_SYS_DRV_HANDLE, mi_sys_BindChnPort_t *, mi_sys_BindChnPort_t *, mi_sys_BindSetting_t *, void *);
    MI_S32 (*OnUnBindInputPort)(MI_SYS_DRV_HANDLE, mi_sys_BindChnPort_t *, mi_sys_BindChnPort_t *, void *);
    MI_S32 (*OnUnBindInputPortPost)(MI_SYS_DRV_HANDLE, mi_sys_BindChnPort_t *, mi_sys_BindChnPort_t *, void *);
    MI_S32 (*OnBindOutputPort)(MI_SYS_DRV_HANDLE, mi_sys_BindChnPort_t *, mi_sys_BindChnPort_t *, mi_sys_BindSetting_t *, void *);
    MI_S32 (*OnBindOutputPortPost)(MI_SYS_DRV_HANDLE, mi_sys_BindChnPort_t *, mi_sys_BindChnPort_t *, mi_sys_BindSetting_t *, void *);
    MI_S32 (*OnUnBindOutputPort)(MI_SYS_DRV_HANDLE, mi_sys_BindChnPort_t *, mi_sys_BindChnPort_t *, void *);
    MI_S32 (*OnUnBindOutputPortPost)(MI_SYS_DRV_HANDLE, mi_sys_BindChnPort_t *, mi_sys_BindChnPort_t *, void *);
    MI_S32 (*OnOutputPortBufRelease)(MI_SYS_DRV_HANDLE, mi_sys_BindChnPort_t *, MI_SYS_BufInfo_t *);
    MI_U32 (*OnGetPassInputPortNum)(void);
    MI_U32 (*OnGetPassOutputPortNum)(void);
    MI_U8 (*OnGetCurPassInnerBindInputPortId)(MI_SYS_DRV_HANDLE, MI_U16, MI_U8, MI_U8, void *);
    MI_U8 (*OnGetCurPassInnerBindOutputPortId)(MI_SYS_DRV_HANDLE, MI_U16, MI_U8, MI_U8, void *);
    MI_BOOL (*OnSupportOutputTaskReorder)(void);
    MI_U32 (*OnInputPortFrcChanged)(MI_SYS_DRV_HANDLE, mi_sys_BindChnPort_t *, mi_sys_FrameRate_t *);
    MI_U32 (*OnOutputPortFrcChanged)(MI_SYS_DRV_HANDLE, mi_sys_BindChnPort_t *, mi_sys_FrameRate_t *);
    MI_U32 (*OnResetDevPass)(MI_SYS_DRV_HANDLE, struct MHAL_CMDQ_CmdqInterface_s *, void *);
    MI_U32 (*OnCusFrcChanged)(MI_SYS_DRV_HANDLE, mi_sys_BindChnPort_t *, mi_sys_FrameRate_t *, mi_sys_FrameRate_t *, void *);
    MI_U32 (*OnPmSuspendNotify)(MI_SYS_DRV_HANDLE, MI_U8, void *);
    MI_U32 (*OnPmResumeNotify)(MI_SYS_DRV_HANDLE, MI_U8, void *);
    MI_S32 (*OnSuspend)(MI_SYS_DRV_HANDLE, MI_U8, struct MHAL_CMDQ_CmdqInterface_s *, MI_SYS_PmMode_e, void *);
    MI_S32 (*OnResume)(MI_SYS_DRV_HANDLE, MI_U8, struct MHAL_CMDQ_CmdqInterface_s *, MI_SYS_PmMode_e, void *);
    int s32SelfInernalBarrier;
    int force_accept_multi_inputtsk_count;
    MI_U16 u16InputTaskTimeoutMS;
    MI_U16 u16OutputTaskTimeoutMS;
    MI_U64 u64PmTimeoutLatencyNS;
    MI_S8 as8DevPassName[32];
};

typedef struct mi_sys_DevPassOpsInfo_s mi_sys_DevPassOpsInfo_t;

struct mi_sys_ModuleDevOps_s
{
    MI_S32 (*onGetInterBindInputPortPassId)(MI_SYS_DRV_HANDLE, MI_SYS_ChnPort_t *, MI_U8 *, MI_U8 *, void *);
    MI_S32 (*onGetInterBindOutputPortPassId)(MI_SYS_DRV_HANDLE, MI_SYS_ChnPort_t *, MI_U8 *, MI_U8 *, void *);
};

typedef struct mi_sys_ModuleDevOps_s mi_sys_ModuleDevOps_t;

struct mi_sys_DirectBufTask_s
{
    MI_SYS_DRV_HANDLE miSysDrvHandle;
    MI_U8 u8PassId;
    MI_U16 u16ChnId;
    MI_U8 u8InputPortCnt;
    MI_U8 u8OutputPortCnt;
    MI_SYS_BufConf_t stInputPortBufConf[3];
    MI_SYS_BufConf_t stOutputPortBufConf[9];
};

typedef struct mi_sys_DirectBufTask_s mi_sys_DirectBufTask_t;

struct mi_sys_ModuleDevInfo_s
{
    MI_ModuleId_e eModuleId;
    MI_U8 u8DevId;
    MI_U8 u8DevInputPortNum;
    MI_U8 u8DevOutputPortNum;
    MI_U16 u16DevChnNum;
    MI_U8 u8DevPassNum;
    MI_U8 u8ThreadPriority;
    MI_BOOL bEnableChnIsrCheck;
    MI_BOOL bDisableQueueTaskWhenRetry;
    MI_BOOL bEnableSchedFifo;
    MI_BOOL bUseRingHeapStride;
    MI_U64 u64DevAddrRange;
    MI_U16 u16CpuMaskAffinity;
    mi_sys_ModuleDevOps_t astModuleDevOps;
    mi_sys_DevPassOpsInfo_t astDevPassOps[4];
};

typedef struct mi_sys_ModuleDevInfo_s mi_sys_ModuleDevInfo_t;

static MI_S64 _mi_sys_GetBootTimeInNs(void);

typedef void *MI_SYS_RINGPOOL_HANDLE;

struct mi_sys_RingPoolConfig_s
{
    MI_U32 u32SizeOfPool;
    MI_U32 u32MinAllocSize;
    MI_U32 u32Alignment;
    void (*OnContentAvailable)(MI_SYS_RINGPOOL_HANDLE, void *);
    void (*OnFreeSpaceAvailable)(MI_SYS_RINGPOOL_HANDLE, void *);
    void *pDrvPrivateData;
    MI_U32 u32RingPoolNum;
    MI_BOOL bByFrame;
    MI_BOOL bNonIsrUsageOnly;
};

typedef struct mi_sys_RingPoolConfig_s mi_sys_RingPoolConfig_t;

struct mi_sys_RingPoolRecord_s
{
    MI_U64 u64ExtFlags;
    MI_U64 u64Pts;
    MI_U64 u64SeqNum;
    MI_U64 bEndOfStream;
    MI_PHY PA;
    char *VA_In_Kernel;
    MI_U32 u32Length;
    MI_U8 u8PicQP;
    MI_S32 s32PocNum;
    MI_U32 u32Gradient;
    MI_U16 u16ChnId;
    MI_S64 s64TaskBufContentTimeStampInNS;
    MI_U32 u32TaskBufContentPendingInUS;
    MI_PHY phyStreamStartPa;
    MI_U16 u16SadRangeRatio[16];
    MI_U8 u8MdInfoSadRangeNum;
    MI_U32 u32SkipCount;
    MI_U32 u32Mse;
    mi_sys_RingPoolRecordStatus_e eRecordStatus;
};

typedef struct mi_sys_RingPoolRecord_s mi_sys_RingPoolRecord_t;

typedef void *MI_SYS_USER_MAP_CTX;

static char *_mi_sys_GetPlatformName(void);

static mi_sys_ChipIdx_e _mi_sys_GetPlatFormIdx(void);

struct mi_sys_InternalApis_s
{
    MI_U32 u32MagicNumber;
    MI_S32 (*mi_sys_EnableChannel)(MI_SYS_DRV_HANDLE, MI_U16);
    MI_SYS_DRV_HANDLE (*mi_sys_RegisterDev)(mi_sys_ModuleDevInfo_t *, void *, void *, CamProcEntry_t *);
    MI_SYS_DRV_HANDLE (*mi_sys_RegisterDevRel)(mi_sys_ModuleDevInfoRel_t *, void *, void *, CamProcEntry_t *);
    MI_S32 (*mi_sys_UnRegisterDev)(MI_SYS_DRV_HANDLE);
    MI_S32 (*mi_sys_GetChnBufInfo)(MI_SYS_DRV_HANDLE, MI_U16, MI_U8, mi_sys_ChnBufInfo_t *);
    MI_S32 (*mi_sys_MmaAlloc)(MI_U8 *, MI_U8 *, MI_U32, MI_PHY *);
    MI_S32 (*mi_sys_MmaFree)(MI_PHY);
    void *(*mi_sys_Vmap)(MI_PHY, MI_U32, MI_BOOL);
    void (*mi_sys_UnVmap)(void *);
    MI_S32 (*mi_sys_VFlushInvCache)(void *, MI_U32);
    MI_S32 (*mi_sys_SetPeerOutputPortCusAllocator)(MI_SYS_DRV_HANDLE, MI_U16, MI_U8, MI_U8, mi_sys_Allocator_t *);
    MI_S32 (*mi_sys_MmapBufToMultiUserVirAddr)(MI_SYS_DRV_HANDLE, MI_SYS_BufInfo_t *, void **, MI_BOOL, MI_BOOL);
    MI_S32 (*mi_sys_UnmapBufToMultiUserVirAddr)(MI_SYS_DRV_HANDLE, void *, MI_SYS_BufInfo_t **, MI_BOOL);
    MI_S32 (*mi_sys_DisableChannel)(MI_SYS_DRV_HANDLE, MI_U16);
    MI_S32 (*mi_sys_EnableOutputPort)(MI_SYS_DRV_HANDLE, MI_U16, MI_U8, MI_U8);
    MI_S32 (*mi_sys_DisableOutputPort)(MI_SYS_DRV_HANDLE, MI_U16, MI_U8, MI_U8, MI_S32);
    MI_S32 (*mi_sys_SetMaxEnqueueTasks)(MI_SYS_DRV_HANDLE, MI_U8, MI_U16, MI_U32);
    MI_S32 (*mi_sys_SetOutputPortBufExtConf)(MI_SYS_DRV_HANDLE, MI_U16, MI_U8, MI_U8, MI_SYS_FrameBufExtraConfig_t *);
    MI_S32 (*mi_sys_GetOutputPortBufExtConf)(MI_SYS_DRV_HANDLE, MI_U16, MI_U8, MI_U8, MI_SYS_FrameBufExtraConfig_t *);
    MI_S32 (*mi_sys_SetOutputPortBufClearConf)(MI_SYS_DRV_HANDLE, MI_U16, MI_U8, MI_U8, MI_BOOL);
    MI_S32 (*mi_sys_EnableInputPort)(MI_SYS_DRV_HANDLE, MI_U16, MI_U8, MI_U8);
    MI_S32 (*mi_sys_DisableInputPort)(MI_SYS_DRV_HANDLE, MI_U16, MI_U8, MI_U8, MI_S32);
    MI_S32 (*mi_sys_SetInputPortBufExtConf)(MI_SYS_DRV_HANDLE, MI_U16, MI_U8, MI_U8, MI_SYS_FrameBufExtraConfig_t *);
    MI_S32 (*mi_sys_GetInputPortBufExtConf)(MI_SYS_DRV_HANDLE, MI_U16, MI_U8, MI_U8, MI_SYS_FrameBufExtraConfig_t *);
    MI_S32 (*mi_sys_SetInputPortBufClearConf)(MI_SYS_DRV_HANDLE, MI_U16, MI_U8, MI_U8, MI_BOOL);
    MI_S32 (*mi_sys_UnBindChnPort)(MI_SYS_ChnPort_t *, MI_SYS_ChnPort_t *);
    MI_S32 (*mi_sys_EnsureOutportBkRefFifoDepth)(MI_SYS_DRV_HANDLE, MI_U16, MI_U8, MI_U8, MI_U8);
    MI_S32 (*mi_sys_EnsureInportBkRefFifoDepth)(MI_SYS_DRV_HANDLE, MI_U16, MI_U8, MI_U8, MI_U8);
    MI_S32 (*mi_sys_SetInputPortSidebandMsg)(MI_SYS_DRV_HANDLE, MI_U16, MI_U8, MI_U8, MI_U64);
    MI_S32 (*mi_sys_GetOutputPortSidebandMsg)(MI_SYS_DRV_HANDLE, MI_U16, MI_U8, MI_U8, MI_U64 *);
    MI_S32 (*mi_sys_GetOutputPortSidebandMsgWithClear)(MI_SYS_DRV_HANDLE, MI_U16, MI_U8, MI_U8, MI_U64 *);
    MI_S32 (*mi_sys_NotifySyncDevConfig)(MI_SYS_DRV_HANDLE, MI_U8, MI_S32, MI_S32);
    void (*mi_sys_NotifyWakeupIsrEvent)(MI_SYS_DRV_HANDLE, MI_U8, MI_S16, MI_BOOL);
    MI_S32 (*mi_sys_RegistCommand)(MI_U8 *, MI_U8, MI_S32 (*)(mi_sys_DebugHandle_t, MI_U8, MI_U8, MI_U8 **, void *), MI_SYS_DRV_HANDLE);
    MI_S32 (*mi_sys_MemsetPa)(MI_PHY, MI_U32, MI_U32);
    MI_S32 (*mi_sys_MemcpyPa)(MI_PHY, MI_PHY, MI_U32);
    MI_S32 (*mi_sys_BufFillPa)(MI_SYS_FrameData_t *, MI_U32, MI_SYS_WindowRect_t *);
    MI_S32 (*mi_sys_BufBlitPa)(MI_SYS_FrameData_t *, MI_SYS_WindowRect_t *, MI_SYS_FrameData_t *, MI_SYS_WindowRect_t *);
    MI_S32 (*mi_sys_RingPoolCreate)(MI_SYS_DRV_HANDLE, MI_S16, MI_U8 *, MI_U8 *, mi_sys_RingPoolConfig_t *, MI_SYS_RINGPOOL_HANDLE *);
    MI_S32 (*mi_sys_RingPoolDestroy)(MI_SYS_DRV_HANDLE, MI_S16, MI_SYS_RINGPOOL_HANDLE);
    MI_S32 (*mi_sys_RingPoolEnsureTailSpaceInIsr)(MI_SYS_RINGPOOL_HANDLE, mi_sys_RingPoolRecord_t *, mi_sys_RingPoolRecord_t *, MI_BOOL);
    MI_S32 (*mi_sys_RingPoolEnsureTailSpaceTimeout)(MI_SYS_RINGPOOL_HANDLE, MI_U32, mi_sys_RingPoolRecord_t *, mi_sys_RingPoolRecord_t *, MI_BOOL);
    MI_S32 (*mi_sys_RingpoolGetHeadRecordInIsr)(MI_SYS_RINGPOOL_HANDLE, MI_S16, mi_sys_RingPoolRecord_t *, MI_BOOL);
    MI_S32 (*mi_sys_RingPoolGetHeadRecordTimeout)(MI_SYS_RINGPOOL_HANDLE, MI_S16, mi_sys_RingPoolRecord_t *, MI_BOOL, MI_U32);
    MI_S32 (*mi_sys_RingPoolPutHeadRecordTimeout)(MI_SYS_RINGPOOL_HANDLE, MI_S16, mi_sys_RingPoolRecord_t *, MI_BOOL, MI_U32);
    MI_S32 (*mi_sys_RingPoolPutHeadRecordWithPaTimeout)(MI_SYS_RINGPOOL_HANDLE, MI_S16, MI_U64, MI_BOOL, MI_U32);
    MI_S32 (*mi_sys_RingPoolGetHeadRecordUnrelease)(MI_SYS_RINGPOOL_HANDLE, MI_S16, mi_sys_RingPoolRecord_t *, MI_BOOL, MI_U32);
    MI_S32 (*mi_sys_RingPoolReleaseHeadRecord)(MI_SYS_RINGPOOL_HANDLE, MI_S16, MI_BOOL);
    MI_S32 (*mi_sys_RingpoolGetRecordTotalNum)(MI_SYS_RINGPOOL_HANDLE, MI_S16, MI_BOOL, MI_U32 *);
    MI_S32 (*mi_sys_RingpoolGetRecordUnreadNum)(MI_SYS_RINGPOOL_HANDLE, MI_S16, MI_BOOL, MI_U32 *);
    MI_S32 (*mi_sys_RingpoolGetHeadRecordTotalNum)(MI_SYS_RINGPOOL_HANDLE, MI_S16, MI_BOOL, MI_U32 *);
    MI_S32 (*mi_sys_RingPoolAppendTailContentTailRecord)(MI_SYS_RINGPOOL_HANDLE, MI_S16, MI_BOOL, MI_BOOL, MI_BOOL, mi_sys_RingPoolRecord_t *);
    MI_S32 (*mi_sys_RingPoolCancelUnFinishedTailRecord)(MI_SYS_RINGPOOL_HANDLE, mi_sys_RingPoolRecord_t *, MI_BOOL, MI_BOOL);
    MI_S32 (*mi_sys_RingPoolReleaseTailRecord)(MI_SYS_RINGPOOL_HANDLE, MI_BOOL);
    MI_S32 (*mi_sys_RingPoolGetRingPoolTotalSpace)(MI_SYS_RINGPOOL_HANDLE, mi_sys_RingPoolRecord_t *);
    MI_S32 (*mi_sys_RingPoolDumpRecordInfo)(MI_SYS_RINGPOOL_HANDLE);
    MI_S32 (*mi_sys_RingPoolSetRecordMinAllocSize)(MI_SYS_RINGPOOL_HANDLE, MI_U32);
    MI_S32 (*mi_sys_RingpoolModifyStreamStartPa)(MI_SYS_RINGPOOL_HANDLE, MI_PHY, MI_PHY);
    MI_S32 (*mi_sys_RingPoolModifyAllUnreadRecordStatus)(MI_SYS_RINGPOOL_HANDLE, mi_sys_RingPoolRecordStatus_e, MI_BOOL);
    MI_S32 (*mi_sys_GetCurPts)(MI_U64 *);
    MI_S32 (*mi_sys_PrivateDevChnHeapAlloc)(MI_SYS_DRV_HANDLE, MI_S16, MI_U8 *, MI_U8 *, MI_U32, MI_PHY *, MI_BOOL);
    MI_S32 (*mi_sys_PrivateDevChnHeapAlloc2)(MI_SYS_DRV_HANDLE, MI_S16, MI_U8 *, MI_U8 *, MI_U32, MI_PHY *, mi_sys_AllocInfo_t *);
    MI_S32 (*mi_sys_PrivateDevChnHeapFree)(MI_SYS_DRV_HANDLE, MI_S16, MI_PHY);
    MI_BOOL (*mi_sys_PhyAddrIsInMmaHeapRange)(MI_PHY, MI_U32);
    MI_S32 (*mi_sys_Mmap)(MI_PHY, MI_U32, void **, MI_BOOL);
    MI_S32 (*mi_sys_Munmap)(void *, MI_U32);
    MI_S32 (*mi_sys_SetChnOutputPortDepth)(MI_SYS_ChnPort_t *, MI_U8, MI_U8);
    MI_S32 (*mi_sys_GetModuleMMaHeapName)(MI_SYS_DRV_HANDLE, MI_U8 *, MS_U32, MI_U32);
    MI_S32 (*mi_sys_FreeMmapReservedArea)(MI_U8 *);
    void (*mi_sys_RecodeTimeStamp)(MI_S32, char *);
    MI_S32 (*mi_sys_DoDirectBufTask)(mi_sys_DirectBufTask_t *, MI_S32);
    MI_S32 (*mi_sys_RegisterHwTimer)(MI_SYS_DRV_HANDLE, MI_S32 (*)(void *), void *, MI_U32, void **);
    MI_S32 (*mi_sys_EnableTimer)(MI_SYS_DRV_HANDLE, void *);
    MI_S32 (*mi_sys_DisableTimer)(MI_SYS_DRV_HANDLE, void *);
    MI_S32 (*mi_sys_ModTimer)(MI_SYS_DRV_HANDLE, void *, MI_U32, MI_S32);
    MI_S32 (*mi_sys_UnRegisterHwTimer)(MI_SYS_DRV_HANDLE, void *);
    MI_S32 (*mi_sys_GetDeviceBaseAddr)(MI_SYS_DRV_HANDLE, MI_PHY *);
    MI_S32 (*mi_sys_SetMiuProtectMma)(MI_U8 *, MI_U32 *, MI_U32, int);
    MI_S32 (*mi_sys_SetMiuProtect)(unsigned char, unsigned char, char *, long long unsigned int, long long unsigned int, int);
    MI_S32 (*mi_sys_SetChnOutputPortUserFrc)(MI_SYS_ChnPort_t *, MI_SYS_ChnPortFrcAttr_t *);
    void (*mi_sys_PmTryWake)(MI_SYS_DRV_HANDLE, MI_U8);
    void (*mi_sys_PmTrySleep)(MI_SYS_DRV_HANDLE, MI_U8);
    MI_U32 (*mi_sys_GetFrameBufSize)(MI_SYS_BufFrameConfig_t *, MI_SYS_FrameBufExtraConfig_t *, mi_sys_BufFrameSpecial_t *, MI_BOOL);
    MI_S32 (*mi_sys_GetPeerInputPortsBufExtConf)(mi_sys_BindChnPort_t *, MI_SYS_FrameBufExtraConfig_t *);
    MI_S32 (*mi_sys_PutModParaInfoArray)(MI_SYS_BufInfo_t *, mi_sys_ModParaInfoArray_t *);
    MI_S32 (*mi_sys_GetModParaInfoArray)(MI_SYS_BufInfo_t *, mi_sys_ModParaInfoArray_t *);
    void *(*mi_sys_DebugGetRefDbgParam)(void);
    void (*mi_sys_DebugInitMod)(MI_ModuleId_e, void *);
    void (*mi_sys_DebugOnExecCmd)(MI_ModuleId_e, mi_sys_DebugHandle_t, MI_U8, MI_U8, MI_U8 **, void *);
    void (*mi_sys_NotifyWakeupForceCheck)(MI_SYS_DRV_HANDLE, MI_U8, MI_S16);
    MI_S32 (*mi_sys_SetDevPassDoCmdqReset)(MI_SYS_DRV_HANDLE, MI_U8);
};

typedef struct mi_sys_InternalApis_s mi_sys_InternalApis_t;

extern mi_sys_InternalApis_t g_miSysInternalApis;

#endif
