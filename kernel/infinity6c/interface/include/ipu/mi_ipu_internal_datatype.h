#ifndef _INTERFACE_INCLUDE_IPU_MI_IPU_INTERNAL_DATATYPE_H_
#define _INTERFACE_INCLUDE_IPU_MI_IPU_INTERNAL_DATATYPE_H_

#include "mi_common_datatype.h"
#include "mi_ipu_datatype.h"
#include <linux/types.h>

struct MI_IPU_VarInfo_s
{
    MI_PHY u64VariableAddr;
    MI_U32 u32MaxVariableBufSize;
};

typedef struct MI_IPU_VarInfo_s MI_IPU_VarInfo_t;

typedef struct
{
    MI_PHY u64IpuLfwPhyAddr;
    MI_U32 u32FwSize;
} MI_IPU_Fw_Info_t;

typedef struct
{
    MI_S32 as32VariableRefCnt[1];
    MI_IPU_VarInfo_t astVarInfo[1];
} MI_IPU_VariableGroup_Info_t;

struct MI_IPU_DevInfo_s
{
    MI_U32 au32MaxVariableSize[1];
    MI_U32 au32VariableOwner[1];
    MI_IPU_VariableGroup_Info_t astVariableGroupInfo[4];
    MI_BOOL abResumeTask[1];
};

typedef struct MI_IPU_DevInfo_s MI_IPU_DevInfo_t;

struct MI_IPU_DevParam_s
{
    MI_U32 u32BootArg;
    MI_U32 u32VariableGroup;
    MI_U32 u32VariableSize;
};

typedef struct MI_IPU_DevParam_s MI_IPU_DevParam_t;

typedef struct
{
    MI_U32 u32VariableGroup;
    MI_U32 u32MaxVariableBufSize;
    MI_U32 u32DevId;
    MI_BOOL bCreate;
} MI_IPU_VarParam_t;

struct MI_IPU_InitParam_s
{
    MI_U32 u32VariableGroup;
    MI_U32 u32MaxVariableBufSize;
};

typedef struct MI_IPU_InitParam_s MI_IPU_InitParam_t;

struct MI_IPU_DestroyParam_s
{
    MI_U32 u32Ipu;
    MI_U32 u32VariableGroup;
};

typedef struct MI_IPU_DestroyParam_s MI_IPU_DestroyParam_t;

struct MI_IPU_RecLockedIpu_s
{
    int pid;
    MI_U32 u32LockedIpu;
    MI_U32 u32VariableGroup;
};

typedef struct MI_IPU_RecLockedIpu_s MI_IPU_RecLockedIpu_t;

struct MI_IPU_RecUnlockedIpu_s
{
    int pid;
    MI_U32 u32UnlockedIpu;
    MI_U32 u32VariableGroup;
};

typedef struct MI_IPU_RecUnlockedIpu_s MI_IPU_RecUnlockedIpu_t;

struct MI_IPU_Model_Info_s
{
    uint8_t u8ChnId;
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
    uint32_t u32ImgSize;
    int32_t s32HashAlg;
    uint32_t u32Hash[8];
    MI_U32 u32TotalBatchTypes;
    MI_U32 au32BatchMode[10];
    MI_U32 u32NonStackSize;
    MI_U32 u32StackSize;
    MI_U32 u32UserModelAddr;
    MI_U8 u8Classic;
};

typedef struct MI_IPU_Model_Info_s MI_IPU_Model_Info_t;

struct MI_IPU_TensorInternal_s
{
    MI_U32 u32PhyTensorAddr;
    MI_U32 u32TensorSize;
};

typedef struct MI_IPU_TensorInternal_s MI_IPU_TensorInternal_t;

struct MI_IPU_InOutTensorVector_s
{
    MI_U32 u32Chn;
    MI_S32 s32TaskPrio;
    MI_U32 u32IpuAffinity;
    MI_U32 u32ResetIpu;
    MI_U32 u32TaskCnt;
    MI_U32 u32TotalInputTensors;
    MI_U32 u32TotalOutputTensors;
    MI_U32 au32InputTensorCnt[10];
    MI_U32 au32OutputTensorCnt[10];
    MI_U32 au32BatchGroup[10];
    MI_U32 au32BatchModeIndex[10];
    MI_IPU_TensorInternal_t *pstArrayTensors;
    MI_IPU_RuntimeInfo_t stRuntimeInfo;
    MI_U32 u32VariableAddr;
    MI_U32 u32VariableSize;
    MI_U32 u32BatchN;
};

typedef struct MI_IPU_InOutTensorVector_s MI_IPU_InOutTensorVector_t;

typedef struct
{
    char lib_ver[32];
} MI_IPU_LibVer_t;

#endif
