#ifndef _IPU_COMMON_DATATYPE_H_
#define _IPU_COMMON_DATATYPE_H_

typedef struct IPU_Dev_Info_s IPU_Dev_Info_t;
typedef struct IPU_Model_Info_s IPU_Model_Info_t;
typedef struct IPU_Task_Struct_s IPU_Task_Struct_t;
typedef struct IPU_Task_s IPU_Task_t;
typedef struct MI_IPU_InOutTensorVectorInternal_Lfw_s MI_IPU_InOutTensorVectorInternal_Lfw_t;
typedef struct lfw_cur_task_s lfw_cur_task_t;

#include "ipu_datatype_internal.h"
#include "ipu_std_datatype.h"

enum LFW_Message_Type_s
{
    E_LFW_MSG_TYPE_HEARTBREAK = 0,
    E_LFW_MSG_TYPE_SET_TASK_BLOCK = 1,
    E_LFW_MSG_TYPE_INVOKE = 2,
    E_LFW_MSG_TYPE_INVOKE_DONE = 3,
    E_LFW_MSG_TYPE_UNLOCK_SEMAPHORE = 4,
    E_LFW_MSG_TYPE_ERROR = 5,
    E_LFW_MSG_TYPE_DEBUG = 6,
    E_LFW_MSG_TYPE_SHUTDOWN = 7,
    E_LFW_MSG_TYPE_RESET = 8,
    E_LFW_MSG_TYPE_SHUTDOWN_READY = 9,
    E_LFW_MSG_TYPE_SHUTDOWN_WAIT_IPU = 10,
    E_LFW_MSG_TYPE_SHUTDOWN_IPU_DONE = 11,
    E_LFW_MSG_TYPE_IPU_TIMEOUT = 12,
    E_LFW_MSG_TYPE_FIFO_AVAILABLE = 13,
    E_LFW_MSG_TYPE_LFW_VERSION = 14,
    E_LFW_MSG_TYPE_SWDISP_ERR = 15,
    E_LFW_MSG_TYPE_CANCEL_TASK = 16,
};

typedef union
{
    struct
    {
        volatile uint32_t u32Low;
        volatile uint32_t u32High;
    };
    volatile uint64_t u64Val;
} TCM_U64;

typedef struct
{
    volatile uint32_t addr;
    volatile uint32_t size;
    volatile uint32_t used_size;
} ipu_log_addr_param;

typedef struct
{
    volatile uint32_t addr;
    volatile uint32_t size;
    volatile uint32_t used_size;
} corectrl_log_addr_param;

typedef struct
{
    volatile uint32_t u32IpuLogEnable;
    volatile uint32_t ipu_ctrl_crc_cfg;
    volatile uint32_t ipu_cctrl_crc_cfg;
    ipu_log_addr_param addr_param[2];
    corectrl_log_addr_param corectrl_log_param[2];
} ipu_log_param;

struct IPU_Model_Info_s
{
    volatile uint8_t u8ChnId;
    volatile uint8_t u8Valid;
    volatile uint8_t u8IpuAffinity;
    volatile uint8_t u8HeavyTask;
    volatile uint8_t u8ExclusiveTask;
    volatile uint32_t u32ModelPhyAddr;
    volatile uint32_t u32ModelSize;
    volatile uint32_t au32OfflineCmdAddr[1];
    volatile uint32_t au32OfflineCmdSize[1];
    volatile uint32_t u32IpuFwPhyAddrExt;
    volatile uint32_t u32IpuFwSize;
    volatile uint32_t u32SwdispDataPhyAddr;
    volatile uint32_t u32SwdispDataSize;
    volatile uint32_t au32MmuCfgAddr[1];
    volatile uint32_t au32MmuCfgSize[1];
    volatile uint32_t u32DataBufL3Size;
};

typedef struct IPU_Model_Info_s IPU_Model_Info_t;

typedef struct
{
    volatile uint32_t u32SwdispDataPhyAddr;
    volatile uint32_t u32SwdispDataSize;
} IPU_Model_Info_Simple_t;

struct IPU_Task_s
{
    TCM_U64 tcm_u64TaskId;
    volatile uint32_t u32ChnId;
    volatile uint32_t u32BatchModeIndex;
    volatile uint32_t u32NonStackSize;
    volatile uint32_t u32StackSize;
    volatile uint32_t u32VarAddr;
    MI_IPU_InOutTensorVectorInternal_Lfw_t stInOutTensor;
    IPU_Model_Info_t stModelInfo;
    volatile uint32_t u32ThreadId;
    volatile uint32_t u32Cancel;
};

typedef struct IPU_Task_s IPU_Task_t;

struct IPU_Dev_Info_s
{
    uint32_t u32DevId;
    volatile uint32_t u32VarPhyAddr;
    ipu_log_param ipu_log_param;
    volatile uint32_t u32SerialMode;
};

typedef struct IPU_Dev_Info_s IPU_Dev_Info_t;

typedef struct
{
    TCM_U64 tcm_u64Read;
    TCM_U64 tcm_u64Write;
    TCM_U64 tcm_u64ProcessCnt;
    TCM_U64 tcm_u64WritePrev;
    IPU_Task_t astTask[3];
} IPU_Task_Grp;

typedef struct
{
    TCM_U64 tcm_u64Read;
    TCM_U64 tcm_u64Write;
    TCM_U64 tcm_u64ProcessCnt;
    TCM_U64 tcm_u64WritePrev;
    IPU_Task_t astTask[2];
} IPU_Task_Grp_RT;

typedef struct
{
    volatile unsigned int u32DMAChannel[4][3];
    volatile unsigned int u32L3DMAChannel[8];
    volatile unsigned int u32BwRead;
    volatile unsigned int u32BwWrite;
} IPU_DmaStat_t;

typedef struct
{
    volatile unsigned int type;
    volatile unsigned int data;
    volatile unsigned int dev_id;
    TCM_U64 tcm_taskId;
    TCM_U64 tcm_cycle;
} Cpu_Msg_t;

typedef struct
{
    volatile unsigned int type;
    volatile unsigned int data;
    volatile unsigned int dev_id;
    TCM_U64 tcm_taskId;
    TCM_U64 tcm_cycle;
    IPU_DmaStat_t stDmaStat;
} Riscv_Msg_t;

struct lfw_cur_task_s
{
    TCM_U64 tcm_cur_task_id;
    volatile unsigned int heavy_task;
    TCM_U64 tcm_cycle;
    volatile unsigned int task_policy;
    IPU_Model_Info_Simple_t stCurModelInfoSimple;
    volatile uint32_t u32ThreadId;
    volatile uint32_t u32ChnId;
    union
    {
        struct
        {
            volatile uint16_t u16InvokeDone;
            volatile uint16_t u16Cancel;
        };
        volatile uint32_t u32Status;
    };
};

typedef struct lfw_cur_task_s lfw_cur_task_t;

typedef struct
{
    volatile unsigned int u32ThreadId;
    volatile unsigned int u32ChnId;
    union
    {
        volatile unsigned int u32CancelTaskCnt;
        volatile uint64_t u64TaskId;
    };
} CancelTask_t;

typedef struct
{
    volatile char version[16];
    CancelTask_t stCancelTask;
} Extension_Struct_t;

struct IPU_Task_Struct_s
{
    IPU_Dev_Info_t stDevInfo;
    IPU_Task_Grp stTaskGrp;
    IPU_Task_Grp_RT stTaskGrpRT;
    Cpu_Msg_t stCpuMsg;
    Riscv_Msg_t stRiscMsg;
    lfw_cur_task_t stCurTask;
    Extension_Struct_t stExtension;
};

typedef struct IPU_Task_Struct_s IPU_Task_Struct_t;

#endif
