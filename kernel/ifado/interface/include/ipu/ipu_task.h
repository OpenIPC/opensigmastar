#ifndef _INTERFACE_INCLUDE_IPU_IPU_TASK_H_
#define _INTERFACE_INCLUDE_IPU_IPU_TASK_H_

#include "../../../linux/init/ipu/ipu_init.h"
#include "../sys/mi_sys_internal_rel.h"
#include "cam_os_wrapper.h"
#include "hal_ipu_datatype.h"
#include "ipu_ccif_datatype.h"
#include "ipu_common_datatype.h"
#include "ipu_run_queue.h"
#include "ipu_std_datatype.h"
#include "mi_common_datatype.h"
#include "mi_ipu_datatype.h"
#include "mi_ipu_debug.h"
#include "mi_ipu_internal_datatype.h"

#define MI_IPU_MAX_CHN 8

struct CamOsListHead_t;

struct lfw_ipu_riscv_irq_s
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
};

typedef struct lfw_ipu_riscv_irq_s lfw_ipu_riscv_irq_t;

struct lfw_ipu_hw_semaphore_s
{
    volatile unsigned int sem[4];
};

typedef struct lfw_ipu_hw_semaphore_s lfw_ipu_hw_semaphore_t;

struct lfw_ipu_dummy_reg_s
{
    volatile unsigned int dummy[4];
};

typedef struct lfw_ipu_dummy_reg_s lfw_ipu_dummy_reg_t;

struct riscv_reg_s
{
    struct
    {
        volatile unsigned int riscv_core_boot_addr;
        volatile unsigned int riscv_core_latest_addr;
        volatile unsigned int riscv_core_cur_pc;
    } *riscv_pc_info;
};

typedef struct riscv_reg_s riscv_reg_t;

struct ipu_dev_s
{
    lfw_ccif_dev_t ccif_ctrl_block[1];
    lfw_ipu_riscv_irq_t ipu_riscv_irq[1];
    riscv_remap_group *p_riscv_remap_group0[1];
    riscv_remap_group *p_riscv_remap_group1[1];
    lfw_ipu_hw_semaphore_t *p_ipu_hw_sema;
    lfw_ipu_dummy_reg_t *p_ipu_dummy_reg;
    riscv_reg_t riscv_reg[1];
    MI_U32 au32Virq[1];
};

typedef struct ipu_dev_s ipu_dev_t;

typedef struct
{
    volatile MI_U64 u64Val;
    CamOsSpinlock_t spinLock;
} MI_IPU_PrePoint_Entity;

typedef struct
{
    MI_IPU_PrePoint_Entity stReadPrev;
    MI_IPU_PrePoint_Entity stPorcessCntPrev;
} MI_IPU_PrevPoint;

typedef struct
{
    CamOsSpinlock_t writeEntityLock;
} MI_IPU_RW_Lock;

struct MI_IPU_Invoke_s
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
};

typedef struct MI_IPU_Invoke_s MI_IPU_Invoke_t;

struct MI_IPU_FIFO_Wait_s
{
    CamOsTsem_t stWaitFifoSem;
};

typedef struct MI_IPU_FIFO_Wait_s MI_IPU_FIFO_Wait_t;

typedef struct
{
    CamOsSpinlock_t stWaitTaskDoneLock;
    struct CamOsListHead_t stWaitTaskDoneList;
} MI_IPU_WaitTasks_Struct;

struct MI_IPU_LFW_Dev_s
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
    MI_IPU_PrevPoint stPrevPoint;
    MI_IPU_PrevPoint stPrevPoint_RT;
    MI_IPU_RW_Lock stRW;
    MI_IPU_RW_Lock stRW_RT;
    CancelTask_t stCurTask;
};

typedef struct MI_IPU_LFW_Dev_s MI_IPU_LFW_Dev_t;

typedef enum
{
    E_DevInUse_Chn = 0,
    E_DevInUse_Invoke = 1,
    E_DevInUse_Debug = 2,
    E_DevInUse_ProcessErr = 3,
    E_DevInUse_CancelTask = 4,
    E_DevInUse_Max = 5,
} E_DevInUse_Type;

typedef struct
{
    CamOsTsem_t stShutdownTsem;
    MI_S32 flag;
} MI_IPU_Shutdown_Param;

typedef struct
{
    CamOsTsem_t tCancelTask;
    CamOsTsem_t tWaitRiscvDone[1];
    CamOsTsem_t tSem[1];
} MI_IPU_CancelTask_t;

struct MI_IPU_LFW_Global_Var_s
{
    CamOsTsem_t stIpuUnlockTsem[1];
    MI_IPU_FIFO_Wait_t stGlobalFifoWait;
    CamOsTsem_t astDevInUseTsem[5];
    MI_IPU_WaitTasks_Struct stWaitTaskStruct[1];
    MI_IPU_Shutdown_Param astShutdownParam[1];
    MI_IPU_CancelTask_t astCancelTask;
};

typedef struct MI_IPU_LFW_Global_Var_s MI_IPU_LFW_Global_Var_t;

typedef struct
{
    MI_S32 as32VariableRefCnt[1];
} MI_IPU_VariableRef_t;

struct MI_IPU_Task_s
{
    struct CamOsListHead_t entry;
    pid_t tgid;
    struct CamOsListHead_t chn_list_head;
    MI_U32 u32OpenCnt;
    MI_IPU_VariableRef_t astVariableRef[4];
};

typedef struct MI_IPU_Task_s MI_IPU_Task_t;

struct MI_IPU_CHN_List_s
{
    struct CamOsListHead_t entry;
    MI_IPU_CHN channel;
};

typedef struct MI_IPU_CHN_List_s MI_IPU_CHN_List_t;

struct MI_IPU_Device_Thread_s
{
    MI_S32 s32Threads;
    struct CamOsListHead_t stThreadListHead;
    CamOsMutex_t stThreadMutex;
};

typedef struct MI_IPU_Device_Thread_s MI_IPU_Device_Thread_t;

typedef struct
{
    CamOsTsem_t stDeviceTsem;
    pid_t pid;
} device_lock_struct;

struct MI_IPU_MemAlign_s
{
    MI_PHY phyAddr;
    MI_U32 u32MemSize;
    void *pVirtAddr;
    void *pVirtAddrAlign;
    MI_BOOL bIsCurTask;
};

typedef struct MI_IPU_MemAlign_s MI_IPU_MemAlign_t;

struct MI_IPU_SwdispInfo_s
{
    MI_IPU_MemAlign_t stSwdispData;
    MI_IPU_MemAlign_t stVarMem;
    MI_IPU_MemAlign_t stTensorMem[60];
    MI_U32 u32FifoWptr;
};

typedef struct MI_IPU_SwdispInfo_s MI_IPU_SwdispInfo_t;

struct MI_IPU_Drv_Model_Info_s
{
    uint8_t u8ChnId;
    uint8_t u8Valid;
    uint8_t u8IpuAffinity;
    uint8_t u8HeavyTask;
    uint32_t u32ModelPhyAddr;
    uint32_t u32ModelSize;
    uint32_t au32OfflineCmdAddr[10];
    uint32_t au32OfflineCmdSize[10];
    uint32_t u32IpuFwPhyAddrExt;
    uint32_t u32IpuFwSize;
    uint32_t u32SwdispDataPhyAddr;
    uint32_t u32SwdispDataSize;
    uint32_t au32MmuCfgAddr[10];
    uint32_t au32MmuCfgSize[10];
};

typedef struct MI_IPU_Drv_Model_Info_s MI_IPU_Drv_Model_Info_t;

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

struct MI_IPU_Drv_CHN_s
{
    MI_IPU_Drv_Model_Info_t stModelInfo;
    MI_U32 u32TotalBatchTypes;
    MI_U32 u32NonStackSize;
    MI_U32 u32NonStackAlign;
    MI_U32 u32StackSize;
    MI_IPU_SwdispInfo_t stSwdispMem;
    MI_IPU_CHN_TimeConsume_t stTimeConsume;
    MI_IPU_CHN_Share_t *pstCHNShare;
    pid_t s32SharedOwnerTgid;
};

typedef struct MI_IPU_Drv_CHN_s MI_IPU_Drv_CHN_t;

struct MI_IPU_FreqInfo_s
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
};

typedef struct MI_IPU_FreqInfo_s MI_IPU_FreqInfo_t;

typedef struct
{
    MI_U64 au64IpuUtil[1];
    CamOsSpinlock_t astSpinlock[1];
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
    pid_t atgid[1];
    CamOsTsem_t stTsem;
} MI_IPU_SuspendQueue_Record;

typedef struct
{
    CamOsTsem_t astVariablesem[1];
    CamOsTsem_t astResumeSem[1];
    CamOsTsem_t astTaskSem[1];
} MI_IPU_CoreSem_t;

typedef struct
{
    void *pIpuPll;
} MI_IPU_Pll_t;

typedef struct
{
    MI_SYS_DRV_HANDLE ipuSysDrvHandle;
    MI_IPU_Device_Thread_t stDeviceThread;
    MI_IPU_Drv_CHN_t *pastCHN[MI_IPU_MAX_CHN];
    device_lock_struct stDeviceLock;
    MI_U32 u32IpuAliveStatus;
    MI_BOOL baChnBeUsed[MI_IPU_MAX_CHN];
    pid_t as32ChnOwner[MI_IPU_MAX_CHN];
    CamOsMutex_t stChnIdMutex;
    MI_IPU_DevInfo_t stDevInfo;
    void *paTaskStruct[1];
    void *pChipTopSpace;
    void *pIpuSpace;
    MI_BOOL bIpuTopInit;
    MI_BOOL bIpuCoreInit[1];
    MI_BOOL bIpuSchedPolicyInit;
    MI_BOOL bIpuHwSemInit;
    ipu_log_param ipu_log_param;
    MI_IPU_task_rq st_task_rq;
    MI_U32 u32AutoReset;
    MI_U32 u32SerialMode;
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
    MI_IPU_SuspendQueue_Record stSuspendQueueRecord;
    MI_U32 u32MonitorBusClkEn;
    MI_IPU_Pll_t stPll;
    MI_IPU_CoreSem_t stCoreSem;
    CamOsRwsem_t astChnResRWsem[MI_IPU_MAX_CHN];
    MI_IPU_ProcFs_Callback_t stProcFsCallback;
} MI_IPU_drv_struct;

typedef enum
{
    E_DestroyDev_Shutdown = 0,
    E_DestroyDev_Reset = 1,
    E_DestroyDev_Clean = 2,
} E_DestroyDev_Type;

struct IPU_DevInfo_s
{
    IPU_Dev_Info_t stDevInfo;
};

typedef struct IPU_DevInfo_s IPU_DevInfo_t;

void MI_IPU_Init_GlobalVar(void);

void MI_IPU_DevInUse_Lock(E_DevInUse_Type type);

void MI_IPU_DevInUse_Unlock(E_DevInUse_Type type);

void MI_IPU_Mapping_Riu_ChipTop_IPU_Space(ipu_dev_t **ppstIpuDev, IPU_Task_Struct_t **ppastTaskStruct, MI_IPU_drv_struct *pstDrvStruct);

void MI_IPU_Update_IpuLog_Param(ipu_log_param *pIpuLogParam);

void MI_IPU_Update_SerialMode(MI_U32 u32SerialMode);

MI_S32 MI_IPU_Create_Dev(MI_U32 u32DevId, MI_IPU_InitParam_t *pstInitParam, MI_U32 u32TaskDepth, MI_U32 u32TaskDepth_RT);

MI_S32 MI_IPU_Destroy_Dev(MI_U32 u32DevId, MI_U32 u32VariableGroup, E_DestroyDev_Type type);

MI_S32 MI_IPU_Suspend_Dev(MI_U32 u32DevId);

MI_S32 MI_IPU_Resume_Dev(MI_U32 u32DevId);

MI_S32 MI_IPU_Reset_Dev(MI_U32 u32ResetIpu);

void MI_IPU_Shutdown_SysTop(void);

MI_S32 MI_IPU_PostTask(MI_IPU_InOutTensorVector_t *pstVector, void *pInvokeGrp, MI_IPU_Drv_CHN_t *pstCHN);

MI_U64 MI_IPU_Get_Util(MI_U32 u32DevId);

void MI_IPU_SaveDevPower(MI_U32 u32Mask, MI_BOOL bUnlock);

void MI_IPU_RestoreDevPower(MI_U32 u32Mask, MI_BOOL bLock);

MI_S32 MI_IPU_Recover_DevStat(MI_U32 u32ResetIpu);

void MI_IPU_Track_SuspendQueue_Process(pid_t tgid);

MI_S32 MI_IPU_CancelTask(MI_IPU_CancelInvokeParam_t *pstCancelParam);

void MI_IPU_CancelTaskDone(MI_U32 u32DevId);

void MI_IPU_Unmap_ChipTop_IPU_Space(ipu_dev_t **ppstIpuDev, MI_IPU_drv_struct *pstDrvStruct);

void MI_IPU_Deinit_GlobalVar(void);

#endif
