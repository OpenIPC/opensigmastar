#ifndef _MI_SYS_INTERNAL_H_
#define _MI_SYS_INTERNAL_H_

#include <linux/kernel.h>
#include <linux/string.h>
#include <linux/types.h>
#include "cam_os_wrapper.h"
#include "mhal_cmdq.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_sys_debug.h"

struct proc_dir_entry;

typedef void *MI_SYS_DRV_HANDLE;

typedef enum
{
    E_MI_SYS_CHIP_IDX_I5 = 0,
    E_MI_SYS_CHIP_IDX_I6 = 1,
    E_MI_SYS_CHIP_IDX_I2M = 2,
    E_MI_SYS_CHIP_IDX_I6E = 3,
    E_MI_SYS_CHIP_IDX_I6B0 = 4,
    E_MI_SYS_CHIP_IDX_MAX = 5,
} mi_sys_ChipIdx_e;

struct mi_sys_ChipInfo_s
{
    mi_sys_ChipIdx_e eChipIdx;
    char *szChipName;
};

typedef struct mi_sys_ChipInfo_s mi_sys_ChipInfo_t;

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

MI_SYS_DRV_HANDLE mi_sys_RegisterDev(mi_sys_ModuleDevInfo_t *pstModuleInfo, void *pUsrData, mi_sys_ModuleDevProcfsOps_t *pstModuleProcfsOps, struct proc_dir_entry *proc_dir_entry);

void mi_sys_NotifyWakeupISREvent(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_S32 s32PassId);

MI_S32 mi_sys_UnRegisterDev(MI_SYS_DRV_HANDLE miSysDrvHandle);

MI_S32 mi_sys_RegistCommand(MI_U8 *u8Cmd, MI_U8 u8MaxPara, MI_S32 (*fpExecCmd)(MI_SYS_DEBUG_HANDLE_t, MI_U32, MI_U8, MI_U8 **, void *), MI_SYS_DRV_HANDLE hHandle);

MI_S32 mi_sys_GetChnBufInfo(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_U32 u32PassId, struct mi_sys_ChnBufInfo_s *pstChnBufInfo);

MI_S32 mi_sys_EnableChannel(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId);

MI_S32 mi_sys_DisableChannel(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId);

MI_S32 mi_sys_SetInputPortBufExtConf(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf);

MI_S32 mi_sys_EnableInputPort(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId);

MI_S32 mi_sys_DisableInputPort(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U32 u32ChnId, MI_S32 s32PassId, MI_U32 u32PortId);

void *mi_sys_Vmap(MI_PHY u64PhyAddr, MI_U32 u32Size, MI_BOOL bCache);

void mi_sys_UnVmap(void *pVirtAddr);

MI_S32 mi_sys_VFlushInvCache(void *pVirtAddr, MI_U32 u32Size);

MI_S32 mi_sys_RingPool_Create(MI_ModuleId_e eModule, MI_U32 u32Devid, MI_S32 s32ChnId, MI_U8 *strMMAHeapName, MI_U8 *strRingPoolName, MI_SYS_RingPool_Config_t *pstRingPoolConfig, MI_SYS_RINGPOOL_HANDLE *pHandle);

MI_S32 mi_sys_RingPool_Destroy(MI_ModuleId_e eModule, MI_U32 u32Devid, MI_S32 s32ChnId, MI_SYS_RINGPOOL_HANDLE handle);

MI_S32 mi_sys_RingPool_EnsureTailSpaceInISR(MI_SYS_RINGPOOL_HANDLE handle, MI_SYS_RingPool_Record_t *pNextFreeSpace, MI_BOOL bPosRest);

MI_S32 mi_sys_RingPool_EnsureTailSpaceTimeout(MI_SYS_RINGPOOL_HANDLE handle, MI_U32 u32MaxMsToWait, MI_SYS_RingPool_Record_t *pNextFreeSpace, MI_BOOL bPosRest);

MI_S32 mi_sys_RingPool_GetHeadRecordTimeout(MI_SYS_RINGPOOL_HANDLE handle, MI_SYS_RingPool_Record_t *pNextContentRecord, MI_BOOL bReadFlag, MI_U32 u32MaxMsToWait);

MI_S32 mi_sys_RingPool_ReleaseHeadRecord(MI_SYS_RINGPOOL_HANDLE handle, MI_BOOL bFromISR);

MI_S32 mi_sys_Ringpool_GetRecordTotalNum(MI_SYS_RINGPOOL_HANDLE handle, MI_BOOL bFromISR, MI_U32 *pu32Num);

MI_S32 mi_sys_Ringpool_GetRecordUnreadNum(MI_SYS_RINGPOOL_HANDLE handle, MI_BOOL bFromISR, MI_U32 *pu32Num);

MI_S32 mi_sys_Ringpool_GetHeadRecordTotalNum(MI_SYS_RINGPOOL_HANDLE handle, MI_BOOL bFromISR, MI_U32 *pu32Num);

MI_S32 mi_sys_RingPool_AppendTailContentTailRecord(MI_SYS_RINGPOOL_HANDLE handle, MI_BOOL bFromISR, MI_BOOL bContentClosed, MI_SYS_RingPool_Record_t *pNextContentRecord);

MI_S32 mi_sys_RingPool_CancelUnFinishedTailRecord(MI_SYS_RINGPOOL_HANDLE handle, MI_BOOL bFromISR);

MI_S32 mi_sys_RingPool_GetRingPoolTotalSpace(MI_SYS_RINGPOOL_HANDLE handle, MI_SYS_RingPool_Record_t *pNextFreeSpace);

MI_S32 mi_sys_RingPool_DumpRecordInfo(MI_SYS_RINGPOOL_HANDLE handle);

MI_S32 mi_sys_GetCurPts(MI_U64 *pu64Pts);

MI_S32 mi_sys_GetChnMMAConf(MI_ModuleId_e eModId, MI_U32 u32DevId, MI_U32 u32ChnId, void *pu8MMAHeapName, MI_U32 u32Length);

MI_S32 mi_sys_MMA_Alloc(MI_U8 *u8MMAHeapName, MI_U8 *bufName, MI_U32 u32blkSize, MI_PHY *phyAddr);

MI_S32 mi_sys_MMA_Free(MI_PHY phyAddr);

MI_S32 mi_sys_PrivateDevChnHeapAlloc(MI_ModuleId_e eModule, MI_U32 u32Devid, MI_S32 s32ChnId, MI_U8 *u8BufName, MI_U32 u32blkSize, MI_PHY *phyAddr, MI_BOOL bTailAlloc);

MI_S32 mi_sys_PrivateDevChnHeapFree(MI_ModuleId_e eModule, MI_U32 u32Devid, MI_S32 s32ChnId, MI_PHY phyAddr);

MI_S32 mi_sys_IsMmuMma(MI_BOOL *pbMmuMma);

extern char *Chip_Get_Platform_Name(void);

static inline long unsigned int _mi_time_diff(long unsigned int start, long unsigned int end)
{
    return end - start;
}

static inline MI_S64 mi_sys_get_boot_time_in_ns(void)
{
    CamOsTimespec_t ts;
    MI_U64 u64_current_boot_ns;

    CamOsGetMonotonicTime(&ts);
    u64_current_boot_ns = (MI_U64)ts.nSec * 1000000000 + ts.nNanoSec;
    return u64_current_boot_ns;
}

static inline char *mi_sys_GetPlatformName(void)
{
    char *szChipName = NULL;

    szChipName = Chip_Get_Platform_Name();
    return szChipName;
}

static inline mi_sys_ChipIdx_e mi_sys_GetPlatFormIdx(void)
{
    char *szChipName = NULL;
    mi_sys_ChipIdx_e eIdx = E_MI_SYS_CHIP_IDX_I5;
    mi_sys_ChipInfo_t astChipInfo[E_MI_SYS_CHIP_IDX_MAX] = {
        {E_MI_SYS_CHIP_IDX_I5, "I5"},   {E_MI_SYS_CHIP_IDX_I6, "I6"},     {E_MI_SYS_CHIP_IDX_I2M, "I2M"},
        {E_MI_SYS_CHIP_IDX_I6E, "I6E"}, {E_MI_SYS_CHIP_IDX_I6B0, "I6b0"},
    };

    szChipName = mi_sys_GetPlatformName();
    for (eIdx = E_MI_SYS_CHIP_IDX_I5; eIdx < E_MI_SYS_CHIP_IDX_MAX; eIdx++)
    {
        if (!strncasecmp(astChipInfo[eIdx].szChipName, szChipName,
                         max(strlen(astChipInfo[eIdx].szChipName), strlen(szChipName))))
            return eIdx;
    }

    DBG_ERR(743, "can't find valid platform id\n");
    return eIdx;
}

#endif
