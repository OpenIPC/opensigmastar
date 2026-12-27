#ifndef _MI_IPU_TASK_H_
#define _MI_IPU_TASK_H_

typedef struct IPU_Dev_Info_s IPU_Dev_Info_t;
typedef struct IPU_Model_Info_s IPU_Model_Info_t;
typedef struct IPU_Task_Struct_s IPU_Task_Struct_t;
typedef struct MI_IPU_Freq_Vol_s MI_IPU_Freq_Vol_t;
typedef struct MI_IPU_RuntimeInfo_s MI_IPU_RuntimeInfo_t;
typedef struct lfw_ccif_dev_s lfw_ccif_dev_t;
struct CamOsListHead_t;

#include "cam_os_wrapper.h"
#include "hal_ipu_datatype.h"
#include "ipu_ccif_datatype.h"
#include "ipu_common_datatype.h"
#include "ipu_run_queue.h"
#include "ipu_std_datatype.h"
#include "mi_common_datatype.h"
#include "mi_ipu_datatype.h"
#include "mi_ipu_datatype_aiisp.h"
#include "mi_ipu_debug.h"
#include "mi_ipu_internal_datatype.h"
#include "mi_sys_internal_rel.h"

static void _MI_IPU_TASK_WriteOnceSize(volatile void *p, void *res, int size);

typedef struct
{
    struct
    {
        volatile unsigned int mask;
        volatile unsigned int raw_sts;
        volatile unsigned int sts;
    } *ipu_int_irq;
    struct
    {
        volatile unsigned int mask;
        volatile unsigned int raw_sts;
        volatile unsigned int sts;
    } *int_irq;
} lfw_ipu_riscv_irq_t;

typedef struct
{
    volatile unsigned int sem[4];
} lfw_ipu_hw_semaphore_t;

typedef struct
{
    volatile unsigned int dummy[4];
} lfw_ipu_dummy_reg_t;

typedef struct
{
    struct
    {
        volatile unsigned int riscv_core_boot_addr;
        volatile unsigned int riscv_core_latest_addr;
        volatile unsigned int riscv_core_cur_pc;
    } *riscv_pc_info;
} riscv_reg_t;

typedef struct
{
    lfw_ccif_dev_t ccif_ctrl_block[2];
    lfw_ipu_riscv_irq_t ipu_riscv_irq[2];
    riscv_remap_group *p_riscv_remap_group0[2];
    riscv_remap_group *p_riscv_remap_group1[2];
    lfw_ipu_hw_semaphore_t *p_ipu_hw_sema;
    lfw_ipu_dummy_reg_t *p_ipu_dummy_reg;
    riscv_reg_t riscv_reg[2];
    MI_U32 au32Virq[2];
} ipu_dev_t;

typedef struct
{
    volatile MI_U64 u64Val;
    CamOsSpinlock_t spinLock;
} MI_IPU_PrePoint_Entity_t;

typedef struct
{
    MI_IPU_PrePoint_Entity_t stReadPrev;
    MI_IPU_PrePoint_Entity_t stPorcessCntPrev;
} MI_IPU_PrevPoint_t;

typedef struct
{
    CamOsSpinlock_t writeEntityLock;
} MI_IPU_RW_Lock_t;

typedef struct
{
    struct CamOsListHead_t stEntry;
    MI_U32 u32DevId;
    MI_U64 u64TaskId;
    MI_U64 u64TaskIdInGrp;
    MI_U32 *pu32PublicDoneCnt;
    CamOsTsem_t *pstWaitDoneTsem;
    MI_S32 s32Status;
    MI_S32 s32ErrCode;
    MI_U64 u64Cycle;
    MI_U32 u32DMAChannel[4][3];
    MI_U32 u32L3DMAChannel[8];
    MI_U32 u32BwRead;
    MI_U32 u32BwWrite;
    MI_U32 u32HeavyTask;
    MI_U32 u32ChnId;
    MI_S32 *ps32CancelWakened;
} MI_IPU_Invoke_t;

typedef struct
{
    CamOsTsem_t stWaitFifoSem;
} MI_IPU_FIFO_Wait_t;

typedef struct
{
    CamOsSpinlock_t stWaitTaskDoneLock;
    struct CamOsListHead_t stWaitTaskDoneList;
} MI_IPU_WaitTasks_Struct_t;

typedef struct
{
    volatile MI_U64 u64TaskId;
    volatile MI_U64 u64TaskCnt;
    volatile MI_U64 u64TaskCnt_RT;
    MI_U32 u32DevId;
    MI_U32 u32Actived;
    MI_U32 u32Reset;
    MI_U32 u32FifoDepth;
    MI_U32 u32FifoDepth_RT;
    IPU_Task_Struct_t *pstTaskStruct;
    MI_PHY u64TaskStructPhyAddr;
    MI_IPU_PrevPoint_t stPrevPoint;
    MI_IPU_PrevPoint_t stPrevPoint_RT;
    MI_IPU_RW_Lock_t stRW;
    MI_IPU_RW_Lock_t stRW_RT;
    CancelTask_t stCurTask;
} MI_IPU_LFW_Dev_t;

typedef enum
{
    E_DEV_IN_USE_CHN = 0,
    E_DEV_IN_USE_INVOKE = 1,
    E_DEV_IN_USE_DEBUG = 2,
    E_DEV_IN_USE_PROCESS_ERR = 3,
    E_DEV_IN_USE_CANCEL_TASK = 4,
    E_DEV_IN_USE_MAX = 5,
} DevInUse_Type_e;

typedef struct
{
    CamOsTsem_t stShutdownTsem;
    MI_S32 flag;
} MI_IPU_Shutdown_Param_t;

typedef struct
{
    CamOsTsem_t tCancelTask;
    CamOsTsem_t tWaitRiscvDone[2];
    CamOsTsem_t tSem[2];
} MI_IPU_CancelTask_t;

typedef struct
{
    CamOsTsem_t stIpuUnlockTsem[2];
    MI_IPU_FIFO_Wait_t stGlobalFifoWait;
    CamOsTsem_t astDevInUseTsem[5];
    MI_IPU_WaitTasks_Struct_t stWaitTaskStruct[2];
    MI_IPU_Shutdown_Param_t astShutdownParam[2];
    MI_IPU_CancelTask_t astCancelTask;
} MI_IPU_LFW_Global_Var_t;

typedef struct
{
    MI_S32 as32VariableRefCnt[2];
} MI_IPU_VariableRef_t;

typedef struct
{
    struct CamOsListHead_t entry;
    pid_t tgid;
    struct CamOsListHead_t chn_list_head;
    MI_U32 u32OpenCnt;
    MI_IPU_VariableRef_t astVariableRef[4];
} MI_IPU_Task_t;

typedef struct
{
    struct CamOsListHead_t entry;
    MI_IPU_CHN channel;
} MI_IPU_CHN_List_t;

typedef struct
{
    MI_S32 s32Threads;
    struct CamOsListHead_t stThreadListHead;
    CamOsMutex_t stThreadMutex;
} MI_IPU_Device_Thread_t;

typedef struct
{
    CamOsTsem_t stDeviceTsem;
    pid_t pid;
} device_lock_struct_t;

typedef struct
{
    MI_PHY phyAddr;
    MI_U32 u32MemSize;
    void *pVirtAddr;
    void *pVirtAddrAlign;
    MI_BOOL bIsCurTask;
} MI_IPU_MemAlign_t;

typedef struct
{
    MI_IPU_MemAlign_t stSwdispData;
    MI_IPU_MemAlign_t stVarMem;
    MI_IPU_MemAlign_t stTensorMem[60];
    MI_U32 u32FifoWptr;
} MI_IPU_SwdispInfo_t;

typedef struct
{
    MI_U32 u32InputTensorCount;
    MI_U32 u32OutputTensorCount;
    MI_U64 u64ConstBufOffset;
    MI_U32 u32ConstBufSizeToL3;
    MI_U64 u64BiasParamOffset;
    MI_S32 s32PrevTensorIndex;
    MI_U32 u32Direct;
    MI_BOOL bFirstFrame;
} MI_IPU_DrvModelInfoExt_t;

typedef struct
{
    uint32_t au32OfflineCmdAddr[10];
    uint32_t au32OfflineCmdSize[10];
    uint32_t u32SwdispDataPhyAddr;
    uint32_t u32SwdispDataSize;
    uint32_t au32MmuCfgAddr[10];
    uint32_t au32MmuCfgSize[10];
    MI_U32 u32TotalBatchTypes;
    MI_U32 u32NonStackSize;
    MI_U32 u32StackSize;
} MI_IPU_Drv_Model_SubGraph_Info_t;

typedef struct
{
    uint8_t u8ChnId;
    uint8_t u8Valid;
    uint8_t u8IpuAffinity;
    uint8_t u8HeavyTask;
    uint8_t u8ExclusiveTask;
    uint32_t u32ModelPhyAddr;
    uint32_t u32ModelSize;
    uint32_t u32IpuFwPhyAddrExt;
    uint32_t u32IpuFwSize;
    uint32_t u32SubGraphCnt;
    MI_IPU_Drv_Model_SubGraph_Info_t *pstDrvSubGraph;
    MI_U32 u32ImgSize;
    MI_U32 u32ModelType;
    MI_PHY u64ImgPhyAddr;
    void *pstModelPrivate;
    MI_U32 u32DataBufL3Size;
} MI_IPU_Drv_Model_Info_t;

typedef struct
{
    MI_U64 u64Avg;
    MI_U64 u64Min;
    MI_U64 u64Max;
    MI_U64 u64Total;
    MI_U32 u32Cnt;
    CamOsSpinlock_t stSpinlock;
    CamOsTimespec_t tv;
} MI_IPU_CHN_TimeConsume_t;

typedef struct
{
    MI_IPU_Drv_Model_Info_t stModelInfo;
    MI_U32 u32NonStackAlign;
    MI_IPU_SwdispInfo_t astSwdispMem[32];
    MI_U32 au32Width[7];
    MI_U32 au32Height[7];
    MI_IPU_AiIspRingDesc_t stRingDesc;
    MI_BOOL bGeneralAiIspModel;
    MI_IPU_AiIspGeneralTensorInfo_t *pstAsaiTensorGeneralInfo;
    MI_IPU_CHN_TimeConsume_t stTimeConsume;
    MI_IPU_CHN_Share_t *pstCHNShare;
    pid_t s32SharedOwnerTgid;
} MI_IPU_Drv_CHN_t;

typedef struct
{
    CamOsTsem_t freq_scaling_sem;
    MI_IPU_Freq_Vol_t *ipu_opp_tb;
    unsigned int ipu_opp_tb_len;
    unsigned int ipu_cur_freq;
    unsigned int ipu_max_safe_freq;
    unsigned int min_mhz;
    unsigned int max_mhz;
    unsigned int min_voltage;
    unsigned int max_voltage;
} MI_IPU_FreqInfo_t;

typedef struct
{
    MI_U64 au64IpuUtil[2];
    CamOsSpinlock_t astSpinlock[2];
} MI_IPU_Util_t;

typedef struct
{
    MI_U32 u32Online;
    CamOsTsem_t stTsem;
    MI_U32 u32Lock;
    pid_t aTid[2];
} MI_IPU_PowerManage_t;

typedef struct
{
    pid_t atgid[2];
    CamOsTsem_t stTsem;
} MI_IPU_SuspendQueue_Record_t;

typedef struct
{
    CamOsTsem_t astVariablesem[2];
    CamOsTsem_t astResumeSem[2];
    CamOsTsem_t astTaskSem[2];
} MI_IPU_CoreSem_t;

typedef enum
{
    E_ASAI_MODEL_TYPE_AIISP = 0,
    E_ASAI_MODEL_TYPE_AIAUDIO = 1,
    E_ASAI_MODEL_TYPE_MAX = 2,
} E_ASAI_MODEL_TYPE;

typedef struct
{
    MI_U32 u32AiispSizeMax;
    MI_U32 u32CommonSizeMax;
    MI_U32 au32AiispSize[48];
    MI_U32 au32CommonSize[48];
    CamOsSpinlock_t stSpinLock;
    MI_U32 au32ModelCntByType[2];
} MI_IPU_L3SizeManage_t;

typedef struct
{
    CamOsSpinlock_t stSpinLock;
    CamOsTsem_t stLockRegWMethod;
    CamOsTsem_t stSem;
    MI_U32 u32PendingReq;
    MI_U32 u32LockOwner;
    MI_U64 u64Cycle;
    IPU_DmaStat_t stDmaStat;
} MI_IPU_LockASAI_t;

typedef enum
{
    E_RING_HANDLE_NA = 0,
    E_RING_HANDLE_SKIP_END_CORE = 1,
    E_RING_HANDLE_RESET_END_CORE = 2,
    E_RING_HANDLE_SKIP_END_RING = 3,
    E_RING_HANDLE_RESET_END_RING = 4,
} MI_IPU_RingErrHandle_e;

typedef struct
{
    CamOsSpinlock_t stSpinLock;
    MI_IPU_RingErrHandle_e eRingErrHandleSt;
    MI_U32 u32SkipPipoId;
    MI_U64 au64SkipCnt[4];
    MI_BOOL abLastSkipInfoValid[4];
    MI_U32 au32LastSkipRxFrameIdx[4];
    MI_U32 au32LastSkipIpuFrameIdx[4];
    MI_U64 au64WaitCnt[4];
    MI_U32 au32LastWaitRxFrameIdx[4];
    MI_U32 au32LastWaitIpuFrameIdx[4];
} MI_IPU_RingStatistic_t;

typedef struct
{
    MI_SYS_DRV_HANDLE ipuSysDrvHandle;
    MI_IPU_Device_Thread_t stDeviceThread;
    MI_IPU_Drv_CHN_t *pastCHN[48];
    device_lock_struct_t stDeviceLock;
    MI_U32 u32IpuAliveStatus;
    MI_BOOL baChnBeUsed[48];
    pid_t as32ChnOwner[48];
    CamOsMutex_t stChnIdMutex;
    MI_IPU_DevInfo_t stDevInfo;
    void *paTaskStruct[2];
    void *pChipTopSpace;
    void *pIpuSpace;
    MI_BOOL bIpuTopInit;
    MI_BOOL bIpuCoreInit[2];
    MI_BOOL bIpuSchedPolicyInit;
    MI_BOOL bIpuHwSemInit;
    ipu_log_param ipu_log_param;
    MI_IPU_task_rq_t st_task_rq;
    MI_U32 u32AutoReset;
    MI_U32 u32SerialMode[2];
    MI_U32 u32ReleaseDla;
    MI_IPU_FreqInfo_t stFreqInfo;
    MI_IPU_LibVer_t stIpuLibVer;
    char lfw_ver[16];
    MI_IPU_Fw_Info_t stFwInfo;
    MI_IPU_Util_t stIpuUtil;
    MI_U32 u32Debug;
    MI_U32 u32ChnTimeConsumeRange;
    CamOsTsem_t stChnTsem;
    MI_IPU_PowerManage_t stPowerManage;
    MI_IPU_SuspendQueue_Record_t stSuspendQueueRecord;
    MI_U32 u32MonitorBusClkEn;
    void *pstIpuPllClk;
    MI_IPU_CoreSem_t stCoreSem;
    CamOsRwsem_t astChnResRWsem[48];
    MI_IPU_ProcFs_Callback_t stProcFsCallback;
    MI_S32 s32PerfTimeout;
    MI_S32 s32EngineTimeout;
    CamOsRwsem_t stDevResetRWsem;
    MI_IPU_L3SizeManage_t stL3SizeManage;
    CamOsTsem_t stAiispTestSem;
    MI_IPU_LockASAI_t stASAILock;
    MI_IPU_RingStatistic_t stRingStatistic;
    IpuOverFlowHandleFunc pOvHandleFunc;
    void *pIpuCmdqInterface;
} MI_IPU_drv_struct_t;

typedef enum
{
    E_DESTROY_DEV_SHUTDOWN = 0,
    E_DESTROY_DEV_RESET = 1,
    E_DESTROY_DEV_CLEAN = 2,
} DestroyDev_Type_e;

typedef struct
{
    IPU_Dev_Info_t stDevInfo;
} IPU_DevInfo_t;

void MI_IPU_TASK_InitGlobalVar(void);

void MI_IPU_TASK_DeinitGlobalVar(void);

void MI_IPU_TASK_DevInUseLock(DevInUse_Type_e type);

void MI_IPU_TASK_DevInUseUnlock(DevInUse_Type_e type);

void MI_IPU_TASK_MappingChipTopIpuSpace(ipu_dev_t **ppstIpuDev, IPU_Task_Struct_t **ppastTaskStruct, MI_IPU_drv_struct_t *pstDrvStruct);

void MI_IPU_TASK_UpdateIpuLogParam(ipu_log_param *pIpuLogParam);

void MI_IPU_TASK_UpdateSerialMode(MI_U32 u32SerialMode, MI_U32 u32DevId);

MI_S32 MI_IPU_TASK_CreateDev(MI_U32 u32DevId, MI_IPU_InitParam_t *pstInitParam, MI_U32 u32TaskDepth, MI_U32 u32TaskDepth_RT);

MI_S32 MI_IPU_TASK_DestroyDev(MI_U32 u32DevId, MI_U32 u32VariableGroup, DestroyDev_Type_e type);

MI_S32 MI_IPU_TASK_SuspendDev(MI_U32 u32DevId);

MI_S32 MI_IPU_TASK_ResumeDev(MI_U32 u32DevId);

MI_S32 MI_IPU_TASK_ResetDev(MI_U32 u32ResetIpu);

void MI_IPU_TASK_ShutdownSysTop(void);

MI_S32 MI_IPU_TASK_PostTask(MI_IPU_InOutTensorVector_t *pstVector, void *pInvokeGrp, MI_IPU_Drv_CHN_t *pstCHN);

MI_U64 MI_IPU_TASK_GetUtil(MI_U32 u32DevId);

void MI_IPU_TASK_SaveDevPower(MI_U32 u32Mask, MI_BOOL bUnlock);

void MI_IPU_TASK_RestoreDevPower(MI_U32 u32Mask, MI_BOOL bLock);

MI_S32 MI_IPU_TASK_RecoverDevStat(MI_U32 u32ResetIpu);

void MI_IPU_TASK_TrackSuspendQueueProcess(pid_t tgid);

MI_S32 MI_IPU_TASK_CancelTask(MI_IPU_CancelInvokeParam_t *pstCancelParam, MI_S32 s32Mode);

void MI_IPU_TASK_CancelTaskDone(MI_U32 u32DevId);

void MI_IPU_TASK_UnmapChipTopIpuSpace(ipu_dev_t **ppstIpuDev, MI_IPU_drv_struct_t *pstDrvStruct);

void MI_IPU_TASK_EnableGlobalResetProtect(void);

void MI_IPU_TASK_DisableGlobalResetProtect(void);

void MI_IPU_TASK_CopyModelInfo(IPU_Model_Info_t *pDest, MI_IPU_Drv_Model_Info_t *pSrc, MI_U32 u32BatchModeIndex, MI_U32 u32SubGraphId);

void MI_IPU_TASK_ClearVariableBuffer(MI_U32 u32VarAddr, MI_U32 u32NonStackSize, MI_U32 u32StackSize);

void MI_IPU_TASK_StopIpuLog(MI_U32 u32DevId);

int MI_IPU_TASK_IpuDoneIsrHandle(uint32_t dev_id);

int MI_IPU_TASK_SwdispIsrHandle(uint32_t dev_id);

MI_U32 MI_IPU_TASK_GetDevId4Pipeline(void);

MI_U32 MI_IPU_TASK_GetDevId4Common(void);

void MI_IPU_TASK_GetRuntimeInfo(uint32_t dev_id, MI_IPU_RuntimeInfo_t *pstRuntimeInfo);

void MI_IPU_TASK_LockRegWriteMethod(MI_U32 u32DevId);

void MI_IPU_TASK_UnlockRegWriteMethod(MI_U32 u32DevId);

int MI_IPU_TASK_CmdqIpuDoneIsrHandle(uint32_t dev_id);

int MI_IPU_TASK_RingSkipFrameIrqHandle(uint32_t u32RxChn);

int MI_IPU_TASK_RingWaitFrameIrqHandle(uint32_t u32RxChn);

int MI_IPU_TASK_RingOverFlowIrqHandle(uint32_t u32RxChn);

#endif
