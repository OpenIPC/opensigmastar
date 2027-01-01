#ifndef _MI_SYS_INTERNAL_H_
#define _MI_SYS_INTERNAL_H_

#include <linux/fs.h>
#include <linux/kernel.h>
#include <linux/string.h>
#include <linux/types.h>
#include "cam_os_wrapper.h"
#include "mhal_cmdq.h"
#include "ms_platform.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_sys_debug.h"

struct MI_SYS_BufferAllocation_s;
struct mi_sys_Allocator_s;
struct CamOsListHead_t;
struct MHAL_CMDQ_CmdqInterface_s;
struct proc_dir_entry;
struct file;

typedef void *MI_SYS_DRV_HANDLE;

typedef void *MI_SYS_DEV_PASS_HANDLE;

static inline unsigned long _mi_time_diff(unsigned long start, unsigned long end)
{
    return (long)end - (long)start;
}

extern MI_U32 SSTAR_CONFIG_HZ;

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
};

typedef struct mi_sys_ChnInputTaskInfo_s mi_sys_ChnInputTaskInfo_t;

struct mi_sys_ChnTaskOutBufConfig_s
{
    MI_U32 u32ChnId;
    MI_BOOL bNeedAllocOutputBuf[5];
    MI_BOOL bSupportInplaceProcess[5];
    MI_SYS_BufConf_t astOutputPortPerfBufConfig[5];
};

typedef struct mi_sys_ChnTaskOutBufConfig_s mi_sys_ChnTaskOutBufConfig_t;

struct mi_sys_ChnOutputTaskInfo_s
{
    MI_U32 u32ChnId;
    MI_U32 u32MaxValidOutputPortNum;
    void *pOutputTaskDrvPrivData;
    MI_BOOL bOutputPortMaskedByFrmrateCtrl[5];
    MI_SYS_BufInfo_t *pastOutputPortBufInfo[5];
    MI_U16 u16TaskFence;
    MI_BOOL bRewindOutputPortBuf[5];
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
    MI_U16 au16OutputPortBufUsrLockedNum[5];
    MI_U16 au16OutputPortBufInUsrFIFONum[5];
    MI_U16 au16OutputPortBufHoldByDrv[5];
    MI_U16 au16OutputPortBufTotalInUsedNum[5];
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
    bool bMmuAddr;
};

typedef struct MI_SYS_BufferAllocation_s MI_SYS_BufferAllocation_t;

struct buf_allocator_ops_s
{
    MI_S32 (*OnRef)(struct mi_sys_Allocator_s *);
    MI_S32 (*OnUnref)(struct mi_sys_Allocator_s *);
    MI_S32 (*OnRelease)(struct mi_sys_Allocator_s *);
    MI_SYS_BufferAllocation_t *(*alloc)(struct mi_sys_Allocator_s *, const char *, MI_SYS_BufConf_t *);
    int (*suit_bufconfig)(struct mi_sys_Allocator_s *, MI_SYS_BufConf_t *);
};

typedef struct buf_allocator_ops_s buf_allocator_ops_t;

struct mi_sys_Allocator_s
{
    CamOsAtomic_t ref_cnt;
    unsigned int u32MagicNumber;
    struct CamOsListHead_t list;
    buf_allocator_ops_t *ops;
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

typedef struct mi_sys_FrameRate_s
{
    MI_U32 u32Num;
    MI_U32 u32Den;
} mi_sys_FrameRate_t;

typedef MI_S32 (*mi_sys_OnCusFrcChanged)(MI_SYS_DRV_HANDLE, mi_sys_BindChnPort_t *pstChnPort, mi_sys_FrameRate_t *pstSrc, mi_sys_FrameRate_t *pstDst);

struct mi_sys_DevPassOpsInfo_s
{
    mi_sys_TaskPrepareRes_e (*OnPreProcessInputTask)(struct MHAL_CMDQ_CmdqInterface_s *, mi_sys_ChnInputTaskInfo_t *, mi_sys_ChnTaskOutBufConfig_t *, void *);
    mi_sys_TaskPrepareRes_e (*OnPrepareOutputTaskMetaInfo)(struct MHAL_CMDQ_CmdqInterface_s *, mi_sys_ChnInputTaskInfo_t *, mi_sys_ChnOutputTaskInfo_t *, void *);
    mi_sys_TaskStatus_e (*EnqueueInputTask)(struct MHAL_CMDQ_CmdqInterface_s *, mi_sys_ChnInputTaskInfo_t *, mi_sys_ChnOutputTaskInfo_t *, void *);
    MI_S32 (*BarrierInputTask)(struct MHAL_CMDQ_CmdqInterface_s *, MI_U32, void *);
    mi_sys_TaskPrepareRes_e (*OnPrepareAsyncOutputTaskMetaInfo)(struct MHAL_CMDQ_CmdqInterface_s *, mi_sys_ChnOutputTaskInfo_t *, void *);
    mi_sys_TaskStatus_e (*EnqueueAsyncOutputTask)(struct MHAL_CMDQ_CmdqInterface_s *, mi_sys_ChnOutputTaskInfo_t *, void *);
    MI_S32 (*BarrierAsyncOutputTask)(struct MHAL_CMDQ_CmdqInterface_s *, MI_U32, void *);
    mi_sys_TaskStatus_e (*CheckInputTaskStatus)(struct MHAL_CMDQ_CmdqInterface_s *, mi_sys_ChnInputTaskInfo_t *, MI_U32, void *);
    mi_sys_TaskStatus_e (*DequeueInputTask)(struct MHAL_CMDQ_CmdqInterface_s *, mi_sys_ChnInputTaskInfo_t *, void *);
    mi_sys_TaskStatus_e (*CheckOutputTaskStatus)(struct MHAL_CMDQ_CmdqInterface_s *, mi_sys_ChnOutputTaskInfo_t *, MI_U32, void *);
    mi_sys_TaskStatus_e (*DequeueOutputTask)(struct MHAL_CMDQ_CmdqInterface_s *, mi_sys_ChnOutputTaskInfo_t *, void *);
    MI_S32 (*OnPollingAsyncOutputTaskConfig)(struct MHAL_CMDQ_CmdqInterface_s *, mi_sys_ChnTaskOutBufConfig_t *, MI_U32, void *);
    MI_BOOL (*NeedIndividualWorkThread)(MI_SYS_DRV_HANDLE, MI_U32 *, void *);
    mi_sys_PassSkipMode_e (*CheckPassSkipMode)(MI_SYS_DRV_HANDLE, MI_U32, void *);
    MI_S32 (*OnGetInputPortBindCapability)(MI_SYS_DRV_HANDLE, mi_sys_BindChnPort_t *, mi_sys_BindChnPort_t *, mi_sys_PortBindCaps_t *, void *);
    MI_S32 (*OnGetOutputPortBindCapability)(MI_SYS_DRV_HANDLE, mi_sys_BindChnPort_t *, mi_sys_BindChnPort_t *, mi_sys_PortBindCaps_t *, void *);
    MI_S32 (*OnBindInputPort)(MI_SYS_DRV_HANDLE, mi_sys_BindChnPort_t *, mi_sys_BindChnPort_t *, mi_sys_BindSetting_t *, void *);
    MI_S32 (*OnUnBindInputPort)(MI_SYS_DRV_HANDLE, mi_sys_BindChnPort_t *, mi_sys_BindChnPort_t *, void *);
    MI_S32 (*OnBindOutputPort)(MI_SYS_DRV_HANDLE, mi_sys_BindChnPort_t *, mi_sys_BindChnPort_t *, mi_sys_BindSetting_t *, void *);
    MI_S32 (*OnUnBindOutputPort)(MI_SYS_DRV_HANDLE, mi_sys_BindChnPort_t *, mi_sys_BindChnPort_t *, void *);
    MI_S32 (*OnOutputPortBufRelease)(MI_SYS_DRV_HANDLE, mi_sys_BindChnPort_t *, MI_SYS_BufInfo_t *);
    MI_U32 (*OnGetPassInputPortNum)(void);
    MI_U32 (*OnGetPassOutputPortNum)(void);
    MI_U32 (*OnGetPassInnerBindInputPort)(MI_SYS_DRV_HANDLE, MI_U32, MI_U32, void *);
    MI_U32 (*OnGetPassInnerBindOutputPort)(MI_SYS_DRV_HANDLE, MI_U32, MI_U32, void *);
    MI_BOOL (*OnSupportOutputTaskReorder)(void);
    int self_inernal_barrier;
    int reject_cmdq;
    int force_accept_multi_inputtsk_count;
    MI_U16 u16InputTaskTimeoutMS;
    MI_U16 u16OutputTaskTimeoutMS;
    MI_U32 u32CmdqBufSize;
};

typedef struct mi_sys_DevPassOpsInfo_s mi_sys_DevPassOpsInfo_t;

struct mi_sys_ModuleDevOps_s
{
    MI_S32 (*onGetInterBindInputPortPassId)(MI_SYS_DRV_HANDLE, MI_SYS_ChnPort_t *, MI_U32 *, MI_U32 *, void *);
    MI_S32 (*onGetInterBindOutputPortPassId)(MI_SYS_DRV_HANDLE, MI_SYS_ChnPort_t *, MI_U32 *, MI_U32 *, void *);
};

typedef struct mi_sys_ModuleDevOps_s mi_sys_ModuleDevOps_t;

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
    mi_sys_DevPassOpsInfo_t astDevPassOps[4];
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

typedef void *MI_SYS_USER_MAP_CTX;

MI_S32 mi_sys_allocator_proc_create(MI_U8 *allocator_proc_name, mi_sys_AllocatorProcfsOps_t *Ops, void *allocator_private_data);

void mi_sys_allocator_proc_remove_allocator(MI_U8 *entry_name);

void generic_allocation_on_ref(struct MI_SYS_BufferAllocation_s *pstBufAllocation);

void generic_allocation_on_unref(struct MI_SYS_BufferAllocation_s *pstBufAllocation);

void generic_allocation_init(MI_SYS_BufferAllocation_t *pstBufAllocation, buf_allocation_ops_t *ops);

MI_S32 generic_allocator_on_ref(struct mi_sys_Allocator_s *pstAllocator);

MI_S32 generic_allocator_on_unref(struct mi_sys_Allocator_s *pstAllocator);

void generic_allocator_init(mi_sys_Allocator_t *pstAllocator, buf_allocator_ops_t *ops);

MI_S32 mi_sys_RegistCommand(MI_U8 *u8Cmd, MI_U8 u8MaxPara, MI_S32 (*fpExecCmd)(MI_SYS_DEBUG_HANDLE_t, MI_U32, MI_U8, MI_U8 **, void *), MI_SYS_DRV_HANDLE hHandle);

MI_S32 mi_sys_MMA_Alloc(MI_U8 *u8MMAHeapName, MI_U8 *bufName, MI_U32 u32blkSize, MI_PHY *phyAddr);

MI_S32 mi_sys_MMA_Free(MI_PHY phyAddr);

/* gives the kernel the pages of a boot-reserved mmap area, once */
MI_S32 mi_sys_FreeMMAPReservedArea(MI_U8 *pMMAPReserverAreaName);

/* The next output buffer comes even if the frame rate of the bind would leave this picture out. Once, last pass. */
MI_S32 mi_sys_SetOutputPortBufForceAlloc(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_U32 u32PortId, MI_BOOL bForceAlloc);

/* Called at every bind to an input port of the pass with the rates the user gave, under a lock of the bind: do not call mi_sys there.
   With it a source rate of -1 is left to the driver: it gets every picture. NULL: none. */
MI_S32 mi_sys_SetCusFrcChangedCallback(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_S32 s32PassId, mi_sys_OnCusFrcChanged pfnOnCusFrcChanged);

/* As the plain calls, and wait until the driver has given back every buffer of the port. s32TimeOutMs < 0: 100 ms.
   E_MI_ERR_BUSY: it still has some, and the port is open again. */
MI_S32 mi_sys_BlockingDisableInputPort(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId, MI_S32 s32TimeOutMs);

MI_S32 mi_sys_BlockingDisableOutputPort(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId, MI_S32 s32TimeOutMs);

void *mi_sys_Vmap(MI_PHY u64PhyAddr, MI_U32 u32Size, MI_BOOL bCache);

void mi_sys_UnVmap(void *pVirtAddr);

MI_PHY mi_sys_Cpu2Miu_BusAddr(MI_PHY cpu_addr);

MI_PHY mi_sys_Miu2Cpu_BusAddr(MI_PHY miu_phy_addr);

MI_S32 mi_sys_PrivateDevChnHeapAlloc(MI_ModuleId_e eModule, MI_U32 u32Devid, MI_S32 s32ChnId, MI_U8 *u8BufName, MI_U32 u32blkSize, MI_PHY *phyAddr, MI_BOOL bTailAlloc);

MI_S32 mi_sys_PrivateDevChnHeapFree(MI_ModuleId_e eModule, MI_U32 u32Devid, MI_S32 s32ChnId, MI_PHY phyAddr);

MI_S32 mi_sys_IsMmuMma(MI_BOOL *pbMmuMma);

static inline char *mi_sys_GetPlatformName(void)
{
    char *szChipName = NULL;

    szChipName = Chip_Get_Platform_Name();
    return szChipName;
}

void mi_sys_ProductHashGuard(void);

typedef struct file *FILE_HANDLE;

#endif
