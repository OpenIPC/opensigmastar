#ifndef _MI_IPU_INTERNAL_DATATYPE_H_
#define _MI_IPU_INTERNAL_DATATYPE_H_

typedef struct MI_IPU_BatchInvokeParam_s MI_IPU_BatchInvokeParam_t;
typedef struct MI_IPU_RuntimeInfo_s MI_IPU_RuntimeInfo_t;
typedef struct MI_IPU_TensorAddr_s MI_IPU_TensorAddr_t;
typedef struct MI_IPU_TensorVector_s MI_IPU_TensorVector_t;

#include "ipu_std_datatype.h"
#include "mi_common_datatype.h"
#include "mi_ipu_datatype.h"
#include "mi_ipu_datatype_aiisp.h"

typedef struct
{
    MI_PHY u64VariableAddr;
    MI_U32 u32MaxVariableBufSize;
} MI_IPU_VarInfo_t;

typedef struct
{
    MI_PHY u64IpuLfwPhyAddr;
    MI_U32 u32FwSize;
} MI_IPU_Fw_Info_t;

typedef struct
{
    MI_S32 as32VariableRefCnt[2];
    MI_IPU_VarInfo_t astVarInfo[2];
} MI_IPU_VariableGroup_Info_t;

typedef struct
{
    MI_U32 au32MaxVariableSize[2];
    MI_U32 au32VariableOwner[2];
    MI_IPU_VariableGroup_Info_t astVariableGroupInfo[4];
    MI_BOOL abResumeTask[2];
} MI_IPU_DevInfo_t;

typedef struct
{
    MI_U32 u32BootArg;
    MI_U32 u32VariableGroup;
    MI_U32 u32VariableSize;
} MI_IPU_DevParam_t;

typedef struct
{
    MI_U32 u32VariableGroup;
    MI_U32 u32MaxVariableBufSize;
    MI_U32 u32DevId;
    MI_BOOL bCreate;
} MI_IPU_VarParam_t;

typedef struct
{
    MI_U32 u32VariableGroup;
    MI_U32 u32MaxVariableBufSize;
} MI_IPU_InitParam_t;

typedef struct
{
    MI_U32 u32Ipu;
    MI_U32 u32VariableGroup;
} MI_IPU_DestroyParam_t;

typedef struct
{
    int pid;
    MI_U32 u32LockedIpu;
    MI_U32 u32VariableGroup;
} MI_IPU_RecLockedIpu_t;

typedef struct
{
    int pid;
    MI_U32 u32UnlockedIpu;
    MI_U32 u32VariableGroup;
} MI_IPU_RecUnlockedIpu_t;

typedef struct
{
    MI_U32 u32TensorDim;
    MI_U32 u32InnerMostStride;
    MI_S32 s32AlignedBufSize;
    MI_IPU_ELEMENT_FORMAT eElmFormat;
    MI_BOOL bFp32Out;
    MI_BOOL bFp2s16;
    float fScalar;
    MI_S64 s64ZeroPoint;
    MI_U32 u32TensorShape[10];
    MI_S8 name[256];
    MI_U32 u32BufSize;
    MI_U32 u32RealBufSize;
    MI_U32 u32InputWidthAlignment;
    MI_U32 u32InputHeightAlignment;
    MI_BOOL bLayoutNCHW;
    MI_S32 s32SharedBufIdx;
    MI_U32 u32RingBufSize;
} MI_IPU_TensorDescInternal_t;

typedef struct
{
    MI_U32 u32InputTensorCount;
    MI_U32 u32OutputTensorCount;
    MI_IPU_TensorDescInternal_t astMI_InputTensorShapes[60];
    MI_IPU_TensorDescInternal_t astMI_OutputTensorShapes[60];
} MI_IPU_SubNet_InputOutputDescInternal_Share_t;

typedef MI_S32 (*FN_GET_PUT_TENSORS)(MI_IPU_CHN, MI_IPU_TensorVector_t *);

typedef MI_S32 (*FN_GET_PUT_TENSORS2)(MI_IPU_CHN, MI_IPU_BatchInvokeParam_t *);

typedef struct
{
    MI_U32 u32ChnId;
    MI_U32 modelFileSize;
    MI_PHY phyAddrModel;
    MI_IPU_SubNet_InputOutputDescInternal_Share_t stChnInOutDesc;
    MI_S32 s32HashAlg;
    MI_U32 u32Hash[8];
    MI_U32 u32TotalBatchTypes;
    MI_U32 au32BatchMode[10];
    MI_U32 u32VariableSize;
    MI_PHY u64UserModelPhyAddr;
    MI_PHY u64IpuFwPhyAddrExt;
    MI_U8 u8Classic;
    MI_BOOL bUseXor;
    MI_U32 u32ModelXorVal;
    FN_GET_PUT_TENSORS getInputTensors;
    FN_GET_PUT_TENSORS putInputTensors;
    FN_GET_PUT_TENSORS getOutputTensors;
    FN_GET_PUT_TENSORS putOutputTensors;
    FN_GET_PUT_TENSORS2 getInputTensors2;
    FN_GET_PUT_TENSORS2 putInputTensors2;
    FN_GET_PUT_TENSORS2 getOutputTensors2;
    FN_GET_PUT_TENSORS2 putOutputTensors2;
} MI_IPU_CHN_Share_t;

typedef struct
{
    uint32_t au32OfflineCmdAddr[10];
    uint32_t au32OfflineCmdSize[10];
    uint32_t au32MmuCfgAddr[10];
    uint32_t au32MmuCfgSize[10];
    uint32_t u32SwdispDataPhyAddr;
    uint32_t u32SwdispDataSize;
    MI_U8 u8Classic;
    MI_U32 u32TotalBatchTypes;
    MI_U32 au32BatchMode[10];
    MI_U32 u32NonStackSize;
    MI_U32 u32StackSize;
} MI_IPU_Model_SubGraph_Info_t;

typedef struct
{
    uint8_t u8ChnId;
    uint8_t u8IpuAffinity;
    uint8_t u8HeavyTask;
    uint8_t u8ExclusiveTask;
    uint32_t u32ModelPhyAddr;
    uint32_t u32ModelSize;
    uint32_t u32IpuFwPhyAddrExt;
    uint32_t u32IpuFwSize;
    uint32_t u32ImgSize;
    int32_t s32HashAlg;
    uint32_t u32Hash[8];
    MI_U32 u32UserModelAddr;
    MI_U32 u32NonStackAlign;
    MI_IPU_CHN_Share_t *pstCHNShare;
    MI_U32 u32ModelType;
    MI_PHY u64ImgPhyAddr;
    MI_U32 u32DataBufL3Size;
    MI_U32 u32SubGraphCnt;
    MI_IPU_Model_SubGraph_Info_t *pstModelSubGraph;
} MI_IPU_Model_Info_t;

typedef struct
{
    MI_U32 u32PhyTensorAddr;
    MI_U32 u32TensorSize;
} MI_IPU_TensorInternal_t;

typedef struct
{
    MI_U32 u32Chn;
    MI_U32 u32SubGraphId;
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
    MI_PHY u64ArrayTensorsPhyAddr;
} MI_IPU_InOutTensorVector_t;

typedef struct
{
    char lib_ver[32];
} MI_IPU_LibVer_t;

typedef enum
{
    E_INTER_PROCESS_CHN_ID = 0,
    E_INTER_PROCESS_INPUT_TENSORS = 1,
    E_INTER_PROCESS_OUTPUT_TENSORS = 2,
    E_INTER_PROCESS_INPUT_TENSORS2 = 3,
    E_INTER_PROCESS_OUTPUT_TENSORS2 = 4,
} MI_IPU_InterProcess_ResType_e;

typedef enum
{
    E_INTER_PROCESS_GET_TENSORS = 0,
    E_INTER_PROCESS_PUT_TENSORS = 1,
} MI_IPU_InterProcess_OpType_e;

typedef struct
{
    MI_IPU_CHN u32ChnId;
    MI_PHY u64PhyAddr;
    MI_IPU_InterProcess_ResType_e eResType;
    MI_IPU_InterProcess_OpType_e eOpType;
} MI_IPU_SyncInterProcessRes_t;

typedef struct
{
    MI_U32 u32ThreadId;
    MI_IPU_CHN u32ChnId;
} MI_IPU_CancelInvokeParam_t;

typedef struct
{
    MI_U32 u32RegAccessMethod;
    MI_U32 u32Cancel;
    MI_U32 u32CancelInterval;
    MI_IPU_RuntimeInfo_t stRuntimeInfo;
} MI_IPU_TestAiispParam_t;

typedef struct
{
    MI_U32 u32ChnId;
    MI_IPU_TensorAddr_t stTensor;
    MI_IPU_TestAiispParam_t stParam;
} MI_IPU_TestAiispInfo_t;

#endif
