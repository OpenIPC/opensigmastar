#ifndef _MI_SYS_INTERNAL_H_
#define _MI_SYS_INTERNAL_H_

#include "cam_os_wrapper.h"
#include "mhal_cmdq.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include <linux/types.h>
#include <linux/kernel.h>
#include <linux/string.h>
#include "mi_print.h"

typedef void *MI_SYS_DRV_HANDLE;

typedef void *MI_SYS_DEV_PASS_HANDLE;

typedef enum
{
    E_MI_SYS_SRAM = 0,
    E_MI_SYS_DRAM = 1,
    E_MI_SYS_NONE = 2,
} MI_SYS_RAM_e;

typedef enum
{
    E_MI_SYS_SRAM_NONE = 0,
    E_MI_SYS_SRAM_WAIT_BUF_DONE = 1,
    E_MI_SYS_SRAM_CHANGE_BUF_SIZE = 2,
} MI_SYS_SramStatus_e;

struct MI_SYS_DEBUG_HANDLE_s
{
    MI_S32 (*OnPrintOut)(struct MI_SYS_DEBUG_HANDLE_s, char *, ...);
    void *file;
};

typedef struct MI_SYS_DEBUG_HANDLE_s MI_SYS_DEBUG_HANDLE_t;

struct mi_sys_ModuleDevProcfsOps_s
{
    MI_S32 (*OnDumpDevAttr)(MI_SYS_DEBUG_HANDLE_t, MI_U32, void *);
    MI_S32 (*OnDumpChannelAttr)(MI_SYS_DEBUG_HANDLE_t, MI_U32, void *);
    MI_S32 (*OnDumpInputPortAttr)(MI_SYS_DEBUG_HANDLE_t, MI_U32, void *);
    MI_S32 (*OnDumpOutPortAttr)(MI_SYS_DEBUG_HANDLE_t, MI_U32, void *);
    MI_S32 (*OnHelp)(MI_SYS_DEBUG_HANDLE_t, MI_U32, void *);
};

typedef struct mi_sys_ModuleDevProcfsOps_s mi_sys_ModuleDevProcfsOps_t;

struct allocator_echo_cmd_info_s
{
    MI_U8 dir_name[256];
    MI_U32 dir_size;
    MI_U32 offset;
    MI_U32 length;
};

typedef struct allocator_echo_cmd_info_s allocator_echo_cmd_info_t;

struct mi_sys_AllocatorProcfsOps_s
{
    MI_S32 (*OnDumpAllocatorAttr)(MI_SYS_DEBUG_HANDLE_t, void *);
    MI_S32 (*OnAllocatorExecCmd)(MI_SYS_DEBUG_HANDLE_t, allocator_echo_cmd_info_t *, void *);
};

typedef struct mi_sys_AllocatorProcfsOps_s mi_sys_AllocatorProcfsOps_t;

struct mi_sys_ChnInputTaskInfo_s
{
    MI_U32 u32ChnId;
    MI_U32 u32MaxValidInputPortNum;
    void *pInputTaskDrvPrivData;
    MI_SYS_BufInfo_t *pastInputPortBufInfo[16];
    MI_U16 u16TaskFence;
    MI_SYS_RAM_e eRam;
    MI_PHY phyRamAddr;
    MI_U32 u32RamSize;
    MI_BOOL bDirectInputTask;
};

typedef struct mi_sys_ChnInputTaskInfo_s mi_sys_ChnInputTaskInfo_t;

struct mi_sys_ChnTaskOutBufConfig_s
{
    MI_U32 u32ChnId;
    MI_BOOL bNeedAllocOutputBuf[8];
    MI_BOOL bSupportInplaceProcess[8];
    MI_SYS_BufConf_t astOutputPortPerfBufConfig[8];
};

typedef struct mi_sys_ChnTaskOutBufConfig_s mi_sys_ChnTaskOutBufConfig_t;

struct mi_sys_ChnOutputTaskInfo_s
{
    MI_U32 u32ChnId;
    MI_U32 u32MaxValidOutputPortNum;
    void *pOutputTaskDrvPrivData;
    MI_U32 au32LowLatenyParam[8];
    MI_BOOL bOutputPortMaskedByFrmrateCtrl[8];
    MI_SYS_BufInfo_t *pastOutputPortBufInfo[8];
    MI_U16 u16TaskFence;
    MI_BOOL bRewindOutputPortBuf[8];
    MI_BOOL bOutputPortBufPartialDone[8];
    long unsigned int bPartialDone[1];
    MI_SYS_RAM_e eRam;
    MI_PHY phyRamAddr;
    MI_U32 u32RamSize;
    MI_BOOL bDirectOutputTask;
};

typedef struct mi_sys_ChnOutputTaskInfo_s mi_sys_ChnOutputTaskInfo_t;

struct mi_sys_ChnBufInfo_s
{
    MI_U32 u32ChannelId;
    MI_U32 u32InputPortNum;
    MI_U16 au16InputPortBindConnectBufPendingCnt[16];
    MI_U16 au16InputPortUserBufPendingCnt[16];
    MI_U16 au16InputPortBufHoldByDrv[16];
    MI_U32 u32OutputPortNum;
    MI_U16 au16OutputPortBufUsrLockedNum[8];
    MI_U16 au16OutputPortBufInUsrFIFONum[8];
    MI_U16 au16OutputPortBufHoldByDrv[8];
    MI_U16 au16OutputPortBufTotalInUsedNum[8];
};

typedef struct mi_sys_ChnBufInfo_s mi_sys_ChnBufInfo_t;

struct proc_dir_entry;

struct MI_SYS_BufferAllocation_s;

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
    bool bMmuAddr;
};

typedef struct MI_SYS_BufferAllocation_s MI_SYS_BufferAllocation_t;

struct mi_sys_Allocator_s;

struct buf_allocator_ops_s
{
    MI_S32 (*OnRef)(struct mi_sys_Allocator_s *);
    MI_S32 (*OnUnref)(struct mi_sys_Allocator_s *);
    MI_S32 (*OnRelease)(struct mi_sys_Allocator_s *);
    MI_SYS_BufferAllocation_t *(*alloc)(struct mi_sys_Allocator_s *, const char *, MI_SYS_BufConf_t *, MI_SYS_FrameBufExtraConfig_t *);
    int (*suit_bufconfig)(struct mi_sys_Allocator_s *, MI_SYS_BufConf_t *);
};

typedef struct buf_allocator_ops_s buf_allocator_ops_t;

struct mi_sys_Allocator_s
{
    CamOsAtomic_t ref_cnt;
    unsigned int u32MagicNumber;
    struct CamOsListHead_t list;
    buf_allocator_ops_t *ops;
    MI_U64 u64Private;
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

struct mi_sys_PortBindCaps_s
{
    MI_U32 u32PitchAlignment;
    MI_U32 u32HPixelAlignment;
    MI_U32 u32VPixelAlignment;
    MI_U32 u32ExtSupportedBindMode;
    MI_U32 u32RingModeLineCntExpMask;
};

typedef struct mi_sys_PortBindCaps_s mi_sys_PortBindCaps_t;

struct mi_sys_BindSetting_s
{
    MI_U32 u32PitchAlignment;
    MI_U32 u32HPixelAlignment;
    MI_U32 u32VPixelAlignment;
    MI_U32 u32BindMode;
    MI_U32 u32RingLineCnt;
};

typedef struct mi_sys_BindSetting_s mi_sys_BindSetting_t;

struct mi_sys_BindChnPort_s
{
    MI_ModuleId_e eModId;
    MI_U32 u32DevId;
    MI_U32 u32ChnId;
    MI_U32 u32PassId;
    MI_U32 u32PortId;
};

typedef struct mi_sys_BindChnPort_s mi_sys_BindChnPort_t;

struct mi_sys_FrameRate_s
{
    MI_U32 u32Num;
    MI_U32 u32Den;
};

typedef struct mi_sys_FrameRate_s mi_sys_FrameRate_t;

struct mi_sys_DevPassOpsInfo_s
{
    mi_sys_TaskPrepareRes_e (*OnPreProcessInputTask)(struct MHAL_CMDQ_CmdqInterface_s *, mi_sys_ChnInputTaskInfo_t *, mi_sys_ChnTaskOutBufConfig_t *, void *);
    mi_sys_TaskPrepareRes_e (*OnPrepareOutputTaskMetaInfo)(struct MHAL_CMDQ_CmdqInterface_s *, mi_sys_ChnInputTaskInfo_t *, mi_sys_ChnOutputTaskInfo_t *, void *);
    mi_sys_TaskStatus_e (*EnqueueInputTask)(struct MHAL_CMDQ_CmdqInterface_s *, mi_sys_ChnInputTaskInfo_t *, mi_sys_ChnOutputTaskInfo_t *, void *);
    MI_S32 (*BarrierInputTask)(struct MHAL_CMDQ_CmdqInterface_s *, mi_sys_ChnInputTaskInfo_t *, mi_sys_ChnOutputTaskInfo_t *, void *);
    mi_sys_TaskPrepareRes_e (*OnPrepareAsyncOutputTaskMetaInfo)(struct MHAL_CMDQ_CmdqInterface_s *, mi_sys_ChnOutputTaskInfo_t *, void *);
    mi_sys_TaskStatus_e (*EnqueueAsyncOutputTask)(struct MHAL_CMDQ_CmdqInterface_s *, mi_sys_ChnOutputTaskInfo_t *, void *);
    MI_S32 (*BarrierAsyncOutputTask)(struct MHAL_CMDQ_CmdqInterface_s *, mi_sys_ChnOutputTaskInfo_t *, void *);
    mi_sys_TaskStatus_e (*CheckInputTaskStatus)(struct MHAL_CMDQ_CmdqInterface_s *, mi_sys_ChnInputTaskInfo_t *, MI_U32, void *);
    mi_sys_TaskStatus_e (*DequeueInputTask)(struct MHAL_CMDQ_CmdqInterface_s *, mi_sys_ChnInputTaskInfo_t *, void *);
    mi_sys_TaskStatus_e (*CheckOutputTaskStatus)(struct MHAL_CMDQ_CmdqInterface_s *, mi_sys_ChnOutputTaskInfo_t *, MI_U32, void *);
    mi_sys_TaskStatus_e (*DequeueOutputTask)(struct MHAL_CMDQ_CmdqInterface_s *, mi_sys_ChnOutputTaskInfo_t *, void *);
    MI_S32 (*OnPollingAsyncOutputTaskConfig)(struct MHAL_CMDQ_CmdqInterface_s *, mi_sys_ChnTaskOutBufConfig_t *, MI_U32, void *);
    MI_BOOL (*NeedIndividualWorkThread)(MI_SYS_DRV_HANDLE, MI_U32 *, void *);
    MI_BOOL (*RejectCmdq)(MI_SYS_DRV_HANDLE, MI_U32, MI_U32 *, void *);
    MI_BOOL (*BarrierByPass)(struct MHAL_CMDQ_CmdqInterface_s *, MI_U32, void *);
    mi_sys_PassSkipMode_e (*CheckPassSkipMode)(MI_SYS_DRV_HANDLE, MI_U32, void *);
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
    MI_U32 (*OnGetPassInnerBindInputPort)(MI_SYS_DRV_HANDLE, MI_U32, MI_U32, void *);
    MI_U32 (*OnGetPassInnerBindOutputPort)(MI_SYS_DRV_HANDLE, MI_U32, MI_U32, void *);
    MI_BOOL (*OnSupportOutputTaskReorder)(void);
    MI_U32 (*OnInputPortFrcChanged)(MI_SYS_DRV_HANDLE, mi_sys_BindChnPort_t *, mi_sys_FrameRate_t *);
    MI_U32 (*OnOutputPortFrcChanged)(MI_SYS_DRV_HANDLE, mi_sys_BindChnPort_t *, mi_sys_FrameRate_t *);
    MI_U32 (*OnResetDevPass)(MI_SYS_DRV_HANDLE, struct MHAL_CMDQ_CmdqInterface_s *, void *);
    int self_inernal_barrier;
    int force_accept_multi_inputtsk_count;
    MI_U16 u16InputTaskTimeoutMS;
    MI_U16 u16OutputTaskTimeoutMS;
};

typedef struct mi_sys_DevPassOpsInfo_s mi_sys_DevPassOpsInfo_t;

struct mi_sys_ModuleDevOps_s
{
    MI_S32 (*onGetInterBindInputPortPassId)(MI_SYS_DRV_HANDLE, MI_SYS_ChnPort_t *, MI_U32 *, MI_U32 *, void *);
    MI_S32 (*onGetInterBindOutputPortPassId)(MI_SYS_DRV_HANDLE, MI_SYS_ChnPort_t *, MI_U32 *, MI_U32 *, void *);
    MI_S32 (*onConfigSramBuf)(MI_SYS_DRV_HANDLE, MI_U32, MI_BOOL *, MI_U32 *, MI_BOOL *);
    MI_BOOL (*AllowPreemptionSram)(MI_SYS_DRV_HANDLE, MI_U32);
    MI_BOOL (*AllowMoveableSram)(MI_SYS_DRV_HANDLE, MI_U32);
};

typedef struct mi_sys_ModuleDevOps_s mi_sys_ModuleDevOps_t;

struct MI_SYS_DirectBufTask_s
{
    MI_SYS_DRV_HANDLE miSysDrvHandle;
    MI_U32 u32PassId;
    MI_U32 u32ChnId;
    MI_U32 u32InputPortCnt;
    MI_U32 u32OutputPortCnt;
    MI_SYS_BufConf_t stInputPortBufConf[16];
    MI_PHY phyInputAddress[16];
    MI_U32 u32InputBufSize[16];
    MI_SYS_BufConf_t stOutputPortBufConf[8];
    MI_PHY phyOutputAddress[8];
    MI_U32 u32OutputBufSize[8];
};

typedef struct MI_SYS_DirectBufTask_s MI_SYS_DirectBufTask_t;

struct mi_sys_ModuleDevInfo_s
{
    MI_ModuleId_e eModuleId;
    MI_U32 u32DevId;
    MI_U32 u32DevInputPortNum;
    MI_U32 u32DevOutputPortNum;
    MI_U32 u32DevChnNum;
    MI_U32 u32DevPassNum;
    MI_BOOL bEnableMmu;
    MI_U32 u32ThreadPriority;
    MI_BOOL bEnableChnIsrCheck;
    mi_sys_ModuleDevOps_t astModuleDevOps;
    mi_sys_DevPassOpsInfo_t astDevPassOps[1];
};

typedef struct mi_sys_ModuleDevInfo_s mi_sys_ModuleDevInfo_t;

static inline MI_S64 mi_sys_get_boot_time_in_ns(void)
{
    CamOsTimespec_t ts;
    MI_U64 u64_current_boot_ns;

    CamOsGetMonotonicTime(&ts);
    u64_current_boot_ns = (MI_U64)ts.nSec * 1000000000 + ts.nNanoSec;
    return u64_current_boot_ns;
}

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
};

typedef struct MI_SYS_RingPool_Record_s MI_SYS_RingPool_Record_t;

typedef void *MI_SYS_USER_MAP_CTX;

MI_S32 mi_sys_allocator_proc_create(MI_U8 *allocator_proc_name, mi_sys_AllocatorProcfsOps_t *Ops, void *allocator_private_data);

void mi_sys_allocator_proc_remove_allocator(MI_U8 *entry_name);

void generic_allocation_init(MI_SYS_BufferAllocation_t *pstBufAllocation, buf_allocation_ops_t *ops);

void generic_allocator_init(mi_sys_Allocator_t *pstAllocator, buf_allocator_ops_t *ops);

MI_S32 mi_sys_MMA_Alloc(MI_U8 *u8MMAHeapName, MI_U8 *bufName, MI_U32 u32blkSize, MI_PHY *phyAddr);

MI_S32 mi_sys_MMA_Free(MI_PHY phyAddr);

void *mi_sys_Vmap(MI_PHY u64PhyAddr, MI_U32 u32Size, MI_BOOL bCache);

void mi_sys_UnVmap(void *pVirtAddr);

MI_PHY mi_sys_Cpu2Miu_BusAddr(MI_PHY cpu_addr);

MI_PHY mi_sys_Miu2Cpu_BusAddr(MI_PHY miu_phy_addr);

MI_S32 mi_sys_PrivateDevChnHeapAlloc(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_S32 s32ChnId, MI_U8 *u8MmaName, MI_U8 *u8BufName, MI_U32 u32blkSize, MI_PHY *phyAddr, MI_BOOL bTailAlloc);

MI_S32 mi_sys_PrivateDevChnHeapFree(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_S32 s32ChnId, MI_PHY phyAddr);

void mi_sys_RecodeTimeStamp(MI_S32 mark, char *pszName);

extern char *Chip_Get_Platform_Name(void);

static inline char *mi_sys_GetPlatformName(void)
{
    char *szChipName = NULL;

    szChipName = Chip_Get_Platform_Name();
    return szChipName;
}

void mi_sys_ProductHashGuard(void);

#define __MI_SYS_ALLOCATOR_MAGIC_NUM__ 0x4d414c43

extern MI_SYS_DRV_HANDLE g_hSysDrv;

void generic_allocation_on_ref(struct MI_SYS_BufferAllocation_s *pstBufAllocation);
void generic_allocation_on_unref(struct MI_SYS_BufferAllocation_s *pstBufAllocation);
MI_S32 generic_allocator_on_ref(struct mi_sys_Allocator_s *pstAllocator);
MI_S32 generic_allocator_on_unref(struct mi_sys_Allocator_s *pstAllocator);

typedef enum
{
    E_MI_SYS_CHIP_IDX_I5 = 0,
    E_MI_SYS_CHIP_IDX_I6 = 1,
    E_MI_SYS_CHIP_IDX_I2M = 2,
    E_MI_SYS_CHIP_IDX_I6E = 3,
    E_MI_SYS_CHIP_IDX_I6B0 = 4,
    E_MI_SYS_CHIP_IDX_M6 = 5,
    E_MI_SYS_CHIP_IDX_P3 = 6,
    E_MI_SYS_CHIP_IDX_MAX = 7,
} mi_sys_ChipIdx_e;

struct mi_sys_ChipInfo_s
{
    mi_sys_ChipIdx_e eChipIdx;
    char *szChipName;
};

typedef struct mi_sys_ChipInfo_s mi_sys_ChipInfo_t;

MI_SYS_DRV_HANDLE mi_sys_RegisterDev(mi_sys_ModuleDevInfo_t *pstModuleInfo, void *pUsrData, mi_sys_ModuleDevProcfsOps_t *pstModuleProcfsOps, struct proc_dir_entry *proc_dir_entry);

void mi_sys_NotifyWakeupISREvent(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_S32 s32PassId);

MI_S32 mi_sys_UnRegisterDev(MI_SYS_DRV_HANDLE miSysDrvHandle);

MI_S32 mi_sys_RegistCommand(MI_U8 *u8Cmd, MI_U8 u8MaxPara, MI_S32 (*fpExecCmd)(MI_SYS_DEBUG_HANDLE_t, MI_U32, MI_U8, MI_U8 **, void *), MI_SYS_DRV_HANDLE hHandle);

MI_S32 mi_sys_GetChnBufInfo(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_U32 u32PassId, struct mi_sys_ChnBufInfo_s *pstChnBufInfo);

MI_S32 mi_sys_EnableChannel(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId);

MI_S32 mi_sys_DisableChannel(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId);

MI_S32 mi_sys_EnableOutputPort(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId);

MI_S32 mi_sys_DisableOutputPort(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId);
MI_S32 mi_sys_BlockingDisableOutputPort(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId, MI_S32 s32TimeOutMs);

MI_S32 mi_sys_SetOutputPortBufExtConf(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf);

MI_S32 mi_sys_SetOutputPortBufClearConf(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId, MI_BOOL bClear);

MI_S32 mi_sys_SetInputPortBufExtConf(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf);

MI_S32 mi_sys_EnableInputPort(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId);

MI_S32 mi_sys_DisableInputPort(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId);
MI_S32 mi_sys_BlockingDisableInputPort(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId, MI_S32 s32TimeOutMs);

MI_S32 mi_sys_SetInputPortSidebandMsg(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId, MI_U64 u64SidebandMsg);

MI_S32 mi_sys_GetOutputPortSidebandMsg(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId, MI_U64 *pu64SidebandMsg);

MI_S32 mi_sys_DoDirectBufTask(MI_SYS_DirectBufTask_t *pstDirectBufTask, MI_S32 s32TimeOutMs);

MI_S32 mi_sys_VFlushInvCache(void *pVirtAddr, MI_U32 u32Size);

MI_S32 mi_sys_UnBindChnPort(MI_SYS_ChnPort_t *pstSrcChnPort, MI_SYS_ChnPort_t *pstDstChnPort);

MI_S32 mi_sys_MmapBufToMultiUserVirAddr(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_SYS_BufInfo_t *pstBufInfo, void **ppBufHandle, MI_BOOL bCache, MI_BOOL bFlushCache);

MI_S32 mi_sys_UnmapBufToMultiUserVirAddr(MI_SYS_DRV_HANDLE miSysDrvHandle, void *pBufHandle, MI_SYS_BufInfo_t **ppstBufInfo, MI_BOOL bFlushCache);

MI_S32 mi_sys_MemsetPa(MI_PHY pa, MI_U32 u32Val, MI_U32 u32Lenth);

MI_S32 mi_sys_MemcpyPa(MI_PHY paDst, MI_PHY paSrc, MI_U32 u32Lenth);

MI_S32 mi_sys_BufFillPa(MI_SYS_FrameData_t *pstBuf, MI_U32 u32Val, MI_SYS_WindowRect_t *pstRect);

MI_S32 mi_sys_BufBlitPa(MI_SYS_FrameData_t *pstDstBuf, MI_SYS_WindowRect_t *pstDstRect, MI_SYS_FrameData_t *pstSrcBuf, MI_SYS_WindowRect_t *pstSrcRect);

MI_S32 mi_sys_RingPool_Create(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_S32 s32ChnId, MI_U8 *strMMAHeapName, MI_U8 *strRingPoolName, MI_SYS_RingPool_Config_t *pstRingPoolConfig, MI_SYS_RINGPOOL_HANDLE *pHandle);

MI_S32 mi_sys_RingPool_Destroy(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_S32 s32ChnId, MI_SYS_RINGPOOL_HANDLE handle);

MI_S32 mi_sys_RingPool_EnsureTailSpaceInISR(MI_SYS_RINGPOOL_HANDLE handle, MI_SYS_RingPool_Record_t *pNextFreeSpace, MI_SYS_RingPool_Record_t *pPrevFreeSpace, MI_BOOL bPosRest);

MI_S32 mi_sys_RingPool_EnsureTailSpaceTimeout(MI_SYS_RINGPOOL_HANDLE handle, MI_U32 u32MaxMsToWait, MI_SYS_RingPool_Record_t *pNextFreeSpace, MI_SYS_RingPool_Record_t *pPrevFreeSpace, MI_BOOL bPosRest);

MI_S32 mi_sys_RingPool_GetHeadRecordTimeout(MI_SYS_RINGPOOL_HANDLE handle, MI_S32 s32ChnId, MI_SYS_RingPool_Record_t *pNextContentRecord, MI_BOOL bReadFlag, MI_U32 u32MaxMsToWait);

MI_S32 mi_sys_RingPool_ReleaseHeadRecord(MI_SYS_RINGPOOL_HANDLE handle, MI_S32 s32ChnId, MI_BOOL bFromISR);

MI_S32 mi_sys_Ringpool_GetRecordTotalNum(MI_SYS_RINGPOOL_HANDLE handle, MI_S32 s32ChnId, MI_BOOL bFromISR, MI_U32 *pu32Num);

MI_S32 mi_sys_Ringpool_GetRecordUnreadNum(MI_SYS_RINGPOOL_HANDLE handle, MI_S32 s32ChnId, MI_BOOL bFromISR, MI_U32 *pu32Num);

MI_S32 mi_sys_Ringpool_GetHeadRecordTotalNum(MI_SYS_RINGPOOL_HANDLE handle, MI_S32 s32ChnId, MI_BOOL bFromISR, MI_U32 *pu32Num);

MI_S32 mi_sys_RingPool_AppendTailContentTailRecord(MI_SYS_RINGPOOL_HANDLE handle, MI_S32 s32ChnId, MI_BOOL bFromISR, MI_BOOL bContentClosed, MI_SYS_RingPool_Record_t *pNextContentRecord);

MI_S32 mi_sys_RingPool_CancelUnFinishedTailRecord(MI_SYS_RINGPOOL_HANDLE handle, MI_SYS_RingPool_Record_t *pNextFreeSpace, MI_BOOL bFromISR, MI_BOOL bLock);

MI_S32 mi_sys_RingPool_GetRingPoolTotalSpace(MI_SYS_RINGPOOL_HANDLE handle, MI_SYS_RingPool_Record_t *pNextFreeSpace);

MI_S32 mi_sys_RingPool_DumpRecordInfo(MI_SYS_RINGPOOL_HANDLE handle);

MI_S32 mi_sys_RingPool_SetRecordMinAllocSize(MI_SYS_RINGPOOL_HANDLE handle, MI_U32 u32MinAllocSize);

MI_S32 mi_sys_GetCurPts(MI_U64 *pu64Pts);
MI_S32 mi_sys_MiPts2BootTimePts(MI_U64 u64MiPts, MI_U64 *pu64BootPts);

MI_S32 mi_sys_GetChnMMAConf(MI_ModuleId_e eModId, MI_U32 u32DevId, MI_U32 u32ChnId, void *pu8MMAHeapName, MI_U32 u32Length);

MI_S32 mi_sys_IsMmuMma(MI_BOOL *pbMmuMma);

MI_S32 mi_sys_Mmap(MI_PHY phyAddr, MI_U32 u32Size, void **ppVirtualAddress, MI_BOOL bCaChe);

MI_S32 mi_sys_Munmap(void *pVirtualAddress, MI_U32 u32Size);

MI_S32 mi_sys_SetChnOutputPortDepth(MI_SYS_ChnPort_t *pstChnPort, MI_U32 u32UserFrameDepth, MI_U32 u32BufQueueDepth);

MI_S32 mi_sys_GetModuleMMaHeapName(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U8 *pu8MmaHeapName, MS_U32 u32MmaHeapNameSize, MI_U32 u32MmaSize);

static inline mi_sys_ChipIdx_e mi_sys_GetPlatFormIdx(void)
{
    char *szChipName = NULL;
    mi_sys_ChipIdx_e eIdx = E_MI_SYS_CHIP_IDX_I5;
    mi_sys_ChipInfo_t astChipInfo[E_MI_SYS_CHIP_IDX_MAX] = {
        {E_MI_SYS_CHIP_IDX_I5, "I5"},   {E_MI_SYS_CHIP_IDX_I6, "I6"},     {E_MI_SYS_CHIP_IDX_I2M, "I2M"},
        {E_MI_SYS_CHIP_IDX_I6E, "I6E"}, {E_MI_SYS_CHIP_IDX_I6B0, "I6b0"}, {E_MI_SYS_CHIP_IDX_M6, "M6"},
        {E_MI_SYS_CHIP_IDX_P3, "P3"},
    };

    szChipName = mi_sys_GetPlatformName();
    for (eIdx = E_MI_SYS_CHIP_IDX_I5; eIdx < E_MI_SYS_CHIP_IDX_MAX; eIdx++)
    {
        if (!strncasecmp(astChipInfo[eIdx].szChipName, szChipName,
                         max(strlen(astChipInfo[eIdx].szChipName), strlen(szChipName))))
            return eIdx;
    }

    if (MI_DEVICE_GetDebugLevel() >= MI_DBG_ERR || MI_DEVICE_IsDebugFuncMatch(__FUNCTION__)
        || MI_DEVICE_IsDebugFileMatch(__FILE__))
        MI_SYS_LOG_IMPL_PrintLog(ASCII_COLOR_RED "[MI ERR ]: %s[%d]: can't find valid platform id\n" ASCII_COLOR_END,
                                 __FUNCTION__, 876);
    return eIdx;
}

MI_S32 mi_sys_ChnOutputPortGetBufPa(MI_SYS_ChnPort_t *pstChnPort, MI_SYS_BufInfo_t *pstBufInfo, MI_SYS_BUF_HANDLE *BufHandle, MI_U32 u32ExtraFlags);

MI_S32 mi_sys_ChnOutputPortPutBuf(MI_SYS_BUF_HANDLE BufHandle);

MI_S32 mi_sys_ChnOutputPortPutBufPa(MI_SYS_BUF_HANDLE BufHandle);

MI_S32 mi_sys_RegisterHwTimer(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_S32 (*hw_timer)(void *), void *pUsrData, MI_U32 u32TimeMs, void **pHwTimerHandle);

MI_S32 mi_sys_EnableTimer(MI_SYS_DRV_HANDLE miSysDrvHandle, void *pHwTimerHandle);

MI_S32 mi_sys_DisableTimer(MI_SYS_DRV_HANDLE miSysDrvHandle, void *pHwTimerHandle);

MI_S32 mi_sys_ModTimer(MI_SYS_DRV_HANDLE miSysDrvHandle, void *pHwTimerHandle, MI_U32 u32TimeMs);

MI_S32 mi_sys_UnRegisterHwTimer(MI_SYS_DRV_HANDLE miSysDrvHandle, void *pHwTimerHandle);

#endif
