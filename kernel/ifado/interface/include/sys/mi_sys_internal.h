#ifndef _INTERFACE_INCLUDE_SYS_MI_SYS_INTERNAL_H_
#define _INTERFACE_INCLUDE_SYS_MI_SYS_INTERNAL_H_

#include "../../../impl/common/hal_common/mhal_common.h"
#include "../../../impl/sys/hal_common/mhal_cmdq.h"
#include "cam_os_wrapper.h"
#include "cam_proc_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_sys_internal_rel.h"

struct CamOsListHead_t;
struct MHAL_CMDQ_CmdqInterface_s;
struct MI_SYS_AllocInfo_s;
struct MI_SYS_BufferAllocation_s;
struct mi_sys_Allocator_s;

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
    E_MI_SYS_CHIP_IDX_MAX = 14,
} mi_sys_ChipIdx_e;

typedef enum
{
    E_MI_SYS_SRAM = 0,
    E_MI_SYS_DRAM = 1,
    E_MI_SYS_NONE = 2,
} MI_SYS_RAM_e;

typedef enum
{
    E_MI_SYS_RAM_NONE = 0,
    E_MI_SYS_RAM_WAIT_BUF_DONE = 1,
    E_MI_SYS_RAM_CHANGE_BUF_SIZE = 2,
} MI_SYS_RamStatus_e;

typedef enum
{
    E_MI_SYS_NONEND_RAM = 0,
    E_MI_SYS_NEND_SRAM = 1,
    E_MI_SYS_NEND_DRAM = 2,
    E_MI_SYS_NEND_PREDEVBUF = 3,
} MI_SYS_RamTypeConf_e;

struct mi_sys_RamBufConf_s
{
    MI_SYS_RamTypeConf_e eRamTypeCfg;
    MI_U32 u32RamSize;
};

typedef struct mi_sys_RamBufConf_s mi_sys_RamBufConf_t;

struct mi_sys_ChipInfo_s
{
    mi_sys_ChipIdx_e eChipIdx;
    char *szChipName;
};

typedef struct mi_sys_ChipInfo_s mi_sys_ChipInfo_t;

struct allocator_echo_cmd_info_s
{
    MI_U8 dir_name[256];
    MI_U32 dir_size;
    MI_U32 offset;
    MI_U32 length;
};

typedef struct allocator_echo_cmd_info_s allocator_echo_cmd_info_t;

struct mi_sys_ChnInputTaskInfo_s
{
    MI_U8 u8PassId;
    MI_U16 u16ChnId;
    MI_U16 u16MaxValidInputPortNum;
    void *pInputTaskDrvPrivData;
    MI_SYS_BufInfo_t *pastInputPortBufInfo[MI_SYS_MAX_INPUT_PORT_CNT];
    MI_U16 u16TaskFence;
    MI_SYS_RAM_e eRam;
    MI_PHY phyRamAddr;
    MI_U32 u32RamSize;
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
    MI_BOOL bNeedAllocOutputBuf[MI_SYS_MAX_OUTPUT_PORT_CNT];
    MI_BOOL bSupportInplaceProcess[MI_SYS_MAX_OUTPUT_PORT_CNT];
    MI_U8 u8DupMultiPlaneMask[MI_SYS_MAX_OUTPUT_PORT_CNT];
    MI_SYS_BufConf_t astOutputPortPerfBufConfig[MI_SYS_MAX_OUTPUT_PORT_CNT];
};

typedef struct mi_sys_ChnTaskOutBufConfig_s mi_sys_ChnTaskOutBufConfig_t;

struct mi_sys_ChnOutputTaskInfo_s
{
    MI_U8 u8PassId;
    MI_U16 u16ChnId;
    MI_U16 u16MaxValidOutputPortNum;
    void *pOutputTaskDrvPrivData;
    MI_U32 au32LowLatenyParam[MI_SYS_MAX_OUTPUT_PORT_CNT];
    MI_BOOL bOutputPortMaskedByFrmrateCtrl[MI_SYS_MAX_OUTPUT_PORT_CNT];
    MI_SYS_BufInfo_t *pastOutputPortBufInfo[MI_SYS_MAX_OUTPUT_PORT_CNT];
    MI_U16 u16TaskFence;
    MI_BOOL bRewindOutputPortBuf[MI_SYS_MAX_OUTPUT_PORT_CNT];
    MI_BOOL bOutputPortBufPartialDone[MI_SYS_MAX_OUTPUT_PORT_CNT];
    long unsigned int bPartialDone[1];
    MI_SYS_RAM_e eRam;
    MI_PHY phyRamAddr;
    MI_U32 u32RamSize;
    MI_BOOL bDirectOutputTask;
    MI_BOOL bOutputPortBufInplaceProcess[MI_SYS_MAX_OUTPUT_PORT_CNT];
    MI_U64 u64FencePts;
};

typedef struct mi_sys_ChnOutputTaskInfo_s mi_sys_ChnOutputTaskInfo_t;

struct mi_sys_ChnBufInfo_s
{
    MI_U16 u16ChannelId;
    MI_U8 u8InputPortNum;
    MI_U16 au16InputPortBufPendingCnt[MI_SYS_MAX_INPUT_PORT_CNT];
    MI_U8 u8OutputPortNum;
    MI_U16 au16OutputPortBufUsrLockedNum[MI_SYS_MAX_OUTPUT_PORT_CNT];
    MI_U16 au16OutputPortBufInUsrFIFONum[MI_SYS_MAX_OUTPUT_PORT_CNT];
    MI_U16 au16OutputPortBufHoldbySelf[MI_SYS_MAX_OUTPUT_PORT_CNT];
    MI_U16 au16OutputPortBufHoldByDrv[MI_SYS_MAX_OUTPUT_PORT_CNT];
    MI_U16 au16OutputPortBufTotalInUsedNum[MI_SYS_MAX_OUTPUT_PORT_CNT];
};

typedef struct mi_sys_ChnBufInfo_s mi_sys_ChnBufInfo_t;

struct buf_allocation_ops_s
{
    void (*OnRef)(struct MI_SYS_BufferAllocation_s *);
    void (*OnUnref)(struct MI_SYS_BufferAllocation_s *);
    void (*OnRelease)(struct MI_SYS_BufferAllocation_s *);
    void *(*map_user)(struct MI_SYS_BufferAllocation_s *);
    void (*unmap_user)(struct MI_SYS_BufferAllocation_s *);
    void *(*vmap_kern)(struct MI_SYS_BufferAllocation_s *);
    void (*vunmap_kern)(struct MI_SYS_BufferAllocation_s *);
    void (*shrink_content)(struct MI_SYS_BufferAllocation_s *);
};

typedef struct buf_allocation_ops_s buf_allocation_ops_t;

struct MI_SYS_BufferAllocation_s
{
    unsigned int u32MagicNumber;
    CamOsAtomic_t ref_cnt;
    buf_allocation_ops_t ops;
    MI_SYS_BufInfo_t stBufInfo;
    void *private1;
    void *private2;
    void *private3;
    MI_S32 s32DevPassIdr;
    MI_BOOL bInplaceBuf;
};

typedef struct MI_SYS_BufferAllocation_s MI_SYS_BufferAllocation_t;

struct buf_allocator_ops_s
{
    MI_S32 (*OnRef)(struct mi_sys_Allocator_s *);
    MI_S32 (*OnUnref)(struct mi_sys_Allocator_s *);
    MI_S32 (*OnRelease)(struct mi_sys_Allocator_s *);
    MI_SYS_BufferAllocation_t *(*alloc)(struct mi_sys_Allocator_s *, const char *, MI_SYS_BufConf_t *, MI_SYS_FrameBufExtraConfig_t *, struct MI_SYS_AllocInfo_s *);
    int (*suit_bufconfig)(struct mi_sys_Allocator_s *, MI_SYS_BufConf_t *);
};

typedef struct buf_allocator_ops_s buf_allocator_ops_t;

struct mi_sys_Allocator_s
{
    CamOsAtomic_t ref_cnt;
    unsigned int u32MagicNumber;
    struct CamOsListHead_t list;
    buf_allocator_ops_t *ops;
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

struct MI_SYS_Buf_FrameSpecial_s
{
    MI_U32 u32PhyOffset[3];
    MI_U32 u32Stride[3];
    MI_U32 u32BufSize;
};

typedef struct MI_SYS_Buf_FrameSpecial_s MI_SYS_Buf_FrameSpecial_t;

struct MI_SYS_ModParaInfo_s
{
    MI_U32 u32SensorId;
    MI_U32 u32Fps;
    MI_U32 u32Shutter;
    MI_U32 u32Iso;
    MI_U32 u32IsoGain;
    MI_U32 u32SensorGain;
    MI_U32 u32IspGain;
    MI_U32 u32Reserved0;
    MI_U32 u32HistDelayIdx;
    MI_U32 u32Reserved1[2];
};

typedef struct MI_SYS_ModParaInfo_s MI_SYS_ModParaInfo_t;

struct MI_SYS_ModParaInfoArray_s
{
    MI_SYS_ModParaInfo_t stParaInfos[MI_SYS_MAX_SUB_PLANE_CNT];
    MI_U32 u8SnrNum : 8;
    MI_U32 bNIRProcessed : 1;
    MI_U32 u32Reserved : 23;
};

typedef struct MI_SYS_ModParaInfoArray_s MI_SYS_ModParaInfoArray_t;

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
    int self_inernal_barrier;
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
    MI_S32 (*onConfigRamBuf)(MI_SYS_DRV_HANDLE, MI_U8, mi_sys_RamBufConf_t *);
};

typedef struct mi_sys_ModuleDevOps_s mi_sys_ModuleDevOps_t;

struct MI_SYS_DirectBufTask_s
{
    MI_SYS_DRV_HANDLE miSysDrvHandle;
    MI_U8 u8PassId;
    MI_U16 u16ChnId;
    MI_U8 u8InputPortCnt;
    MI_U8 u8OutputPortCnt;
    MI_SYS_BufConf_t stInputPortBufConf[MI_SYS_MAX_INPUT_PORT_CNT];
    MI_SYS_BufConf_t stOutputPortBufConf[MI_SYS_MAX_OUTPUT_PORT_CNT];
};

typedef struct MI_SYS_DirectBufTask_s MI_SYS_DirectBufTask_t;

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
    MI_BOOL bCountDelayTask;
    MI_BOOL bSchedFifo;
    MI_BOOL bUseRingHeapStride;
    MI_U32 u32SchedRuntime;
    MI_U32 u32SchedDeadline;
    MI_U64 u64DevAddrRange;
    MI_U16 u16CpuMaskAffinity;
    mi_sys_ModuleDevOps_t astModuleDevOps;
    mi_sys_DevPassOpsInfo_t astDevPassOps[4];
};

typedef struct mi_sys_ModuleDevInfo_s mi_sys_ModuleDevInfo_t;

typedef void *MI_SYS_RINGPOOL_HANDLE;

struct MI_SYS_RingPool_Config_s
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

typedef struct MI_SYS_RingPool_Config_s MI_SYS_RingPool_Config_t;

struct MI_SYS_RingPool_Record_s
{
    MI_U64 u64ExtFlags;
    MI_U64 u64Pts;
    MI_U64 u64SeqNum;
    MI_U64 bEndOfStream;
    MI_U64 PA;
    char *VA_In_Kernel;
    MI_U32 u32Length;
    MI_U8 u8PicQP;
    MI_S32 s32PocNum;
    MI_U32 u32Gradient;
    MI_U16 u16ChnId;
    MI_S64 s64TaskBufContentTimeStampInNS;
    MI_U32 u32TaskBufContentPendingInUS;
    MI_PHY phyStreamStartPa;
};

typedef struct MI_SYS_RingPool_Record_s MI_SYS_RingPool_Record_t;

typedef void *MI_SYS_USER_MAP_CTX;

struct mi_sys_internal_apis_s
{
    MI_U32 MagicNumber;
    MI_S32 (*mi_sys_EnableChannel)(MI_SYS_DRV_HANDLE, MI_U16);
    MI_SYS_DRV_HANDLE (*mi_sys_RegisterDev)(mi_sys_ModuleDevInfo_t *, void *, void *, CamProcEntry_t *);
    MI_SYS_DRV_HANDLE (*mi_sys_RegisterDevRel)(mi_sys_ModuleDevInfoRel_t *, void *, void *, CamProcEntry_t *);
    MI_S32 (*mi_sys_UnRegisterDev)(MI_SYS_DRV_HANDLE);
    MI_S32 (*mi_sys_GetChnBufInfo)(MI_SYS_DRV_HANDLE, MI_U16, MI_U8, mi_sys_ChnBufInfo_t *);
    MI_S32 (*mi_sys_MMA_Alloc)(MI_U8 *, MI_U8 *, MI_U32, MI_PHY *);
    MI_S32 (*mi_sys_MMA_Free)(MI_PHY);
    void *(*mi_sys_Vmap)(MI_PHY, MI_U32, MI_BOOL);
    void (*mi_sys_UnVmap)(void *);
    MI_S32 (*mi_sys_VFlushInvCache)(void *, MI_U32);
    MI_S32 (*mi_sys_SetInputPortUsrAllocator)(MI_SYS_DRV_HANDLE, MI_U16, MI_U8, MI_U8, mi_sys_Allocator_t *);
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
    void (*mi_sys_NotifyWakeupISREvent)(MI_SYS_DRV_HANDLE, MI_U8, MI_S16, MI_BOOL);
    MI_S32 (*mi_sys_RegistCommand)(MI_U8 *, MI_U8, MI_S32 (*)(MI_SYS_DEBUG_HANDLE_t, MI_U8, MI_U8, MI_U8 **, void *), MI_SYS_DRV_HANDLE);
    MI_S32 (*mi_sys_MemsetPa)(MI_PHY, MI_U32, MI_U32);
    MI_S32 (*mi_sys_MemcpyPa)(MI_PHY, MI_PHY, MI_U32);
    MI_S32 (*mi_sys_BufFillPa)(MI_SYS_FrameData_t *, MI_U32, MI_SYS_WindowRect_t *);
    MI_S32 (*mi_sys_BufBlitPa)(MI_SYS_FrameData_t *, MI_SYS_WindowRect_t *, MI_SYS_FrameData_t *, MI_SYS_WindowRect_t *);
    MI_S32 (*mi_sys_RingPool_Create)(MI_SYS_DRV_HANDLE, MI_S16, MI_U8 *, MI_U8 *, MI_SYS_RingPool_Config_t *, MI_SYS_RINGPOOL_HANDLE *);
    MI_S32 (*mi_sys_RingPool_Destroy)(MI_SYS_DRV_HANDLE, MI_S16, MI_SYS_RINGPOOL_HANDLE);
    MI_S32 (*mi_sys_RingPool_EnsureTailSpaceInISR)(MI_SYS_RINGPOOL_HANDLE, MI_SYS_RingPool_Record_t *, MI_SYS_RingPool_Record_t *, MI_BOOL);
    MI_S32 (*mi_sys_RingPool_EnsureTailSpaceTimeout)(MI_SYS_RINGPOOL_HANDLE, MI_U32, MI_SYS_RingPool_Record_t *, MI_SYS_RingPool_Record_t *, MI_BOOL);
    MI_S32 (*mi_sys_Ringpool_GetHeadRecordInISR)(MI_SYS_RINGPOOL_HANDLE, MI_S16, MI_SYS_RingPool_Record_t *, MI_BOOL);
    MI_S32 (*mi_sys_RingPool_GetHeadRecordTimeout)(MI_SYS_RINGPOOL_HANDLE, MI_S16, MI_SYS_RingPool_Record_t *, MI_BOOL, MI_U32);
    MI_S32 (*mi_sys_RingPool_PutHeadRecordTimeout)(MI_SYS_RINGPOOL_HANDLE, MI_S16, MI_SYS_RingPool_Record_t *, MI_BOOL, MI_U32);
    MI_S32 (*mi_sys_RingPool_PutHeadRecordWithPATimeout)(MI_SYS_RINGPOOL_HANDLE, MI_S16, MI_U64, MI_BOOL, MI_U32);
    MI_S32 (*mi_sys_RingPool_GetHeadRecordUnrelease)(MI_SYS_RINGPOOL_HANDLE, MI_S16, MI_SYS_RingPool_Record_t *, MI_BOOL, MI_U32);
    MI_S32 (*mi_sys_RingPool_ReleaseHeadRecord)(MI_SYS_RINGPOOL_HANDLE, MI_S16, MI_BOOL);
    MI_S32 (*mi_sys_Ringpool_GetRecordTotalNum)(MI_SYS_RINGPOOL_HANDLE, MI_S16, MI_BOOL, MI_U32 *);
    MI_S32 (*mi_sys_Ringpool_GetRecordUnreadNum)(MI_SYS_RINGPOOL_HANDLE, MI_S16, MI_BOOL, MI_U32 *);
    MI_S32 (*mi_sys_Ringpool_GetHeadRecordTotalNum)(MI_SYS_RINGPOOL_HANDLE, MI_S16, MI_BOOL, MI_U32 *);
    MI_S32 (*mi_sys_RingPool_AppendTailContentTailRecord)(MI_SYS_RINGPOOL_HANDLE, MI_S16, MI_BOOL, MI_BOOL, MI_SYS_RingPool_Record_t *);
    MI_S32 (*mi_sys_RingPool_CancelUnFinishedTailRecord)(MI_SYS_RINGPOOL_HANDLE, MI_SYS_RingPool_Record_t *, MI_BOOL, MI_BOOL);
    MI_S32 (*mi_sys_RingPool_ReleaseTailRecord)(MI_SYS_RINGPOOL_HANDLE, MI_BOOL);
    MI_S32 (*mi_sys_RingPool_GetRingPoolTotalSpace)(MI_SYS_RINGPOOL_HANDLE, MI_SYS_RingPool_Record_t *);
    MI_S32 (*mi_sys_RingPool_DumpRecordInfo)(MI_SYS_RINGPOOL_HANDLE);
    MI_S32 (*mi_sys_RingPool_SetRecordMinAllocSize)(MI_SYS_RINGPOOL_HANDLE, MI_U32);
    MI_S32 (*mi_sys_Ringpool_ModifyStreamStartPa)(MI_SYS_RINGPOOL_HANDLE, MI_PHY, MI_PHY);
    MI_S32 (*mi_sys_GetCurPts)(MI_U64 *);
    MI_S32 (*mi_sys_PrivateDevChnHeapAlloc)(MI_SYS_DRV_HANDLE, MI_S16, MI_U8 *, MI_U8 *, MI_U32, MI_PHY *, MI_BOOL);
    MI_S32 (*mi_sys_PrivateDevChnHeapAlloc2)(MI_SYS_DRV_HANDLE, MI_S16, MI_U8 *, MI_U8 *, MI_U32, MI_PHY *, MI_SYS_AllocInfo_t *);
    MI_S32 (*mi_sys_PrivateDevChnHeapFree)(MI_SYS_DRV_HANDLE, MI_S16, MI_PHY);
    MI_BOOL (*mi_sys_PhyAddrIsInMmaHeapRange)(MI_PHY, MI_U32);
    MI_S32 (*mi_sys_Mmap)(MI_PHY, MI_U32, void **, MI_BOOL);
    MI_S32 (*mi_sys_Munmap)(void *, MI_U32);
    MI_S32 (*mi_sys_SetChnOutputPortDepth)(MI_SYS_ChnPort_t *, MI_U8, MI_U8);
    MI_S32 (*mi_sys_GetModuleMMaHeapName)(MI_SYS_DRV_HANDLE, MI_U8 *, MS_U32, MI_U32);
    MI_S32 (*mi_sys_FreeMMAPReservedArea)(MI_U8 *);
    void (*mi_sys_RecodeTimeStamp)(MI_S32, char *);
    MI_S32 (*mi_sys_DoDirectBufTask)(MI_SYS_DirectBufTask_t *, MI_S32);
    MI_S32 (*mi_sys_RegisterHwTimer)(MI_SYS_DRV_HANDLE, MI_S32 (*)(void *), void *, MI_U32, void **);
    MI_S32 (*mi_sys_EnableTimer)(MI_SYS_DRV_HANDLE, void *);
    MI_S32 (*mi_sys_DisableTimer)(MI_SYS_DRV_HANDLE, void *);
    MI_S32 (*mi_sys_ModTimer)(MI_SYS_DRV_HANDLE, void *, MI_U32, MI_S32);
    MI_S32 (*mi_sys_UnRegisterHwTimer)(MI_SYS_DRV_HANDLE, void *);
    MI_S32 (*mi_sys_GetDeviceBaseAddr)(MI_SYS_DRV_HANDLE, MI_PHY *);
    MI_S32 (*mi_sys_setMiuProtectMMa)(MI_U8 *, MI_U32 *, MI_U32, int);
    MI_S32 (*mi_sys_SetMiuProtect)(unsigned char, unsigned char, char *, long long unsigned int, long long unsigned int, int);
    MI_S32 (*mi_sys_SetChnOutputPortUserFrc)(MI_SYS_ChnPort_t *, MI_SYS_ChnPortFrcAttr_t *);
    void (*mi_sys_PmTryWake)(MI_SYS_DRV_HANDLE, MI_U8);
    void (*mi_sys_PmTrySleep)(MI_SYS_DRV_HANDLE, MI_U8);
    MI_U32 (*mi_sys_GetFrameBufSize)(MI_SYS_BufFrameConfig_t *, MI_SYS_FrameBufExtraConfig_t *, MI_SYS_Buf_FrameSpecial_t *, MI_BOOL);
    MI_S32 (*mi_sys_GetPeerInputPortsBufExtConf)(mi_sys_BindChnPort_t *, MI_SYS_FrameBufExtraConfig_t *);
    MI_S32 (*mi_sys_PutModParaInfoArray)(MI_SYS_BufInfo_t *, MI_SYS_ModParaInfoArray_t *);
    MI_S32 (*mi_sys_GetModParaInfoArray)(MI_SYS_BufInfo_t *, MI_SYS_ModParaInfoArray_t *);
    void *(*mi_sys_Debug_GetRefDbgParam)(void);
    void (*mi_sys_Debug_InitMod)(MI_ModuleId_e, void *);
    void (*mi_sys_Debug_OnExecCmd)(MI_ModuleId_e, MI_SYS_DEBUG_HANDLE_t, MI_U8, MI_U8, MI_U8 **, void *);
    void (*mi_sys_NotifyWakeupForceCheck)(MI_SYS_DRV_HANDLE, MI_U8, MI_S16);
};

typedef struct mi_sys_internal_apis_s mi_sys_internal_apis_t;

extern mi_sys_internal_apis_t g_mi_sys_internal_apis;

static inline MI_S64 mi_sys_get_boot_time_in_ns(void)
{
    CamOsTimespec_t stTime;

    CamOsGetMonotonicTime(&stTime);
    return (MI_S64)stTime.nSec * 1000000000 + stTime.nNanoSec;
}

static inline char *mi_sys_GetPlatformName(void)
{
    return "IFADO";
}

static inline mi_sys_ChipIdx_e mi_sys_GetPlatFormIdx(void)
{
    struct
    {
        mi_sys_ChipIdx_e eChipIdx;
        char *szName;
    } astPlatform[E_MI_SYS_CHIP_IDX_MAX] = {
        {E_MI_SYS_CHIP_IDX_PRETZEL, "PRETZEL"},   {E_MI_SYS_CHIP_IDX_MACARON, "MACARON"},
        {E_MI_SYS_CHIP_IDX_TAIYAKI, "TAIYAKI"},   {E_MI_SYS_CHIP_IDX_PUDDING, "PUDDING"},
        {E_MI_SYS_CHIP_IDX_ISPAHAN, "ISPAHAN"},   {E_MI_SYS_CHIP_IDX_TIRAMISU, "TIRAMISU"},
        {E_MI_SYS_CHIP_IDX_IKAYAKI, "IKAYAKI"},   {E_MI_SYS_CHIP_IDX_MUFFIN, "MUFFIN"},
        {E_MI_SYS_CHIP_IDX_MOCHI, "MOCHI"},       {E_MI_SYS_CHIP_IDX_MARUKO, "MARUKO"},
        {E_MI_SYS_CHIP_IDX_OPERA, "OPERA"},       {E_MI_SYS_CHIP_IDX_SOUFFLE, "SOUFFLE"},
        {E_MI_SYS_CHIP_IDX_IFORD, "IFORD"},       {E_MI_SYS_CHIP_IDX_IFADO, "IFADO"},
    };
    char *szName = mi_sys_GetPlatformName();
    MI_U32 i;

    for (i = 0; i < E_MI_SYS_CHIP_IDX_MAX; i++)
    {
        if (!CamOsStrncasecmp(astPlatform[i].szName, szName,
                              CamOsStrlen(CamOsStrlen(astPlatform[i].szName) > CamOsStrlen(szName) ? astPlatform[i].szName
                                                                                                    : szName)))
        {
            return i;
        }
    }
    CamOsPrintf("can't find valid platform id\n");

    return E_MI_SYS_CHIP_IDX_MAX;
}

MI_U32 MI_SYS_GetFrameBufSize(MI_SYS_BufFrameConfig_t *pstFrameConfig, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf, MI_SYS_Buf_FrameSpecial_t *pstFrameDataInfo, MI_BOOL bCrcCheck);

MI_S32 MI_SYS_PutModParaInfoArray(MI_SYS_BufInfo_t *pstBufInfo, MI_SYS_ModParaInfoArray_t *pstArray);

MI_S32 MI_SYS_GetModParaInfoArray(MI_SYS_BufInfo_t *pstBufInfo, MI_SYS_ModParaInfoArray_t *pstArray);

void *MI_SYS_Debug_GetRefDbgParam(void);

void MI_SYS_Proc_Debug_InitMod(MI_ModuleId_e eModuleId, void *pstModuleParam);

#endif
