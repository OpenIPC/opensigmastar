#ifndef _MI_IPU_INTERNAL_H_
#define _MI_IPU_INTERNAL_H_

#include <stdint.h>

#include "cam_fs_wrapper.h"
#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_ipu.h"
#include "mi_sys.h"

#define MI_IPU_MAX_CHN_NUM        48
#define MI_IPU_MAX_DEV_NUM        2
#define MI_IPU_MAX_VARIABLE_GROUP 4

MI_S32 MI_SYS_PrivateDevChnHeapAlloc(MI_U16 u16SocId, MI_ModuleId_e eModule, MI_U32 u32Devid, MI_S32 s32ChnId,
                                     MI_U8 *pu8BufName, MI_U32 u32blkSize, MI_PHY *pphyAddr, MI_BOOL bTailAlloc);
MI_S32 MI_SYS_PrivateDevChnHeapFree(MI_U16 u16SocId, MI_ModuleId_e eModule, MI_U32 u32Devid, MI_S32 s32ChnId,
                                    MI_PHY phyAddr);

typedef struct
{
    MI_PHY u64IpuLfwPhyAddr;
    MI_U32 u32FwSize;
} MI_IPU_Fw_Info_t;

typedef struct
{
    MI_U32 u32BootArg;
    MI_U32 u32VariableGroup;
    MI_U32 u32VariableSize;
} MI_IPU_DevParam_t;

typedef struct
{
    MI_U32 u32Ipu;
    MI_U32 u32VariableGroup;
} MI_IPU_DestroyParam_t;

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
    MI_U32 u32InputTensorCount;
    MI_U32 u32OutputTensorCount;
    MI_PHY au64PhyAddr[MI_IPU_MAX_TENSOR_CNT];
} MI_IPU_TensorAddr_t;

typedef struct
{
    MI_U32                  u32ChnId;
    MI_IPU_TensorAddr_t     stTensor;
    MI_IPU_TestAiispParam_t stParam;
} MI_IPU_TestAiispInfo_t;

typedef struct
{
    MI_U32 u32AiispType;
    MI_U32 u32AiispFeedbackType;
    MI_U32 u32RingMode;
    MI_U32 au32Reserve[4];
} MI_IPU_AiispDesc_t;

typedef struct
{
    MI_U32 u32Type;
    MI_U32 u32SubType;
    MI_U32 u32Size;
    void **ppData;
    MI_U32 au32Reserve[4];
} MI_IPU_SubNet_ChannelDesc_t;

typedef struct
{
    MI_U32 u32MaxVariableBufSize;
    MI_U32 u32Ipu;
    MI_U32 u32VariableGroup;
} MI_IPU_DevAttrInternal_t;

typedef struct
{
    MI_U32 u32Ipu;
    MI_U32 u32VariableGroup;
} MI_IPU_DestroyDevAttr_t;

typedef struct
{
    MI_U32 u32SubNetId;
    MI_U32 u32OutputBufDepth;
    MI_U32 u32InputBufDepth;
    MI_U32 u32BatchMax;
    MI_U32 u32IpuAffinity;
    MI_PHY u64UserModelPhyAddr;
} MI_IPU_ChnAttrInternal_t;

typedef struct
{
    MI_U32 au32MaxVariableBufSize[MI_IPU_MAX_DEV_NUM];
    MI_S32 as32VariableRefCnt[MI_IPU_MAX_DEV_NUM];
} MI_IPU_VariableGroup_Size_t;

typedef struct
{
    MI_IPU_DevAttrInternal_t    stDevAttr;
    CamOsMutex_t                stDevLock;
    CamOsMutex_t                CHNLock;
    MI_S32                      as32RefCnt[MI_IPU_MAX_DEV_NUM];
    MI_IPU_Fw_Info_t            stFwInfo;
    MI_IPU_VariableGroup_Size_t astVariableSizeInfo[MI_IPU_MAX_VARIABLE_GROUP];
} MI_IPU_Dev_t;

typedef struct
{
    MI_U32                       u32InputTensorCount;
    MI_U32                       u32OutputTensorCount;
    MI_IPU_TensorDescInternal_t *astMI_InputTensorShapes;
    MI_IPU_TensorDescInternal_t *astMI_OutputTensorShapes;
} MI_IPU_SubNet_InputOutputDescInternal_t;

typedef struct
{
    MI_U32 u32SubType;
    MI_U32 u32Size;
    void  *pData;
} MI_IPU_SubNet_ModelPrivateData_t;

typedef struct
{
    MI_U32                           u32Type;
    MI_IPU_SubNet_ModelPrivateData_t astModelPrivateData[2];
} MI_IPU_SubNet_ChannelDescInternal_t;

typedef struct
{
    MI_PHY u64PhyAddr;
    void  *pVirAddr;
} MI_IPU_TensorBuffer_t;

typedef struct
{
    MI_U32                 u32TotalDepth;
    MI_U32                 u32TotalAvailable;
    MI_BOOL               *pbAvailable;
    MI_IPU_TensorBuffer_t *pstTensorBuffer;
} MI_IPU_PrivatePool_t;

typedef struct
{
    MI_IPU_SubNet_InputOutputDescInternal_t stChnInOutDesc;
    MI_IPU_PrivatePool_t                    privateInputPool;
    MI_IPU_PrivatePool_t                    privateOutputPool;
    MI_U32                                  u32InputBufDepth;
    MI_U32                                  u32OutputBufDepth;
    MI_U32                                  u32BatchMax;
    CamOsMutex_t                            inputBufferLock;
    CamOsMutex_t                            outputBufferLock;
    MI_U32                                  privatePoolSize;
    MI_U8                                   u8Classic;
    MI_U32                                  u32TotalBatchTypes;
    MI_U32                                  au32BatchMode[MI_IPU_MAX_BATCH_TYPE_NUM];
    MI_U32                                  u32VariableSize;
    char                                    name[MAX_TENSOR_NAME_LEN];
} MI_IPU_Chn_SubGraph_t;

typedef struct
{
    MI_U32                              u32ChnId;
    MI_U32                              modelFileSize;
    MI_PHY                              phyAddrModel;
    void                               *pVirtualAddress;
    MI_S32                              s32HashAlg;
    MI_U32                              u32Hash[8];
    MI_PHY                              u64UserModelPhyAddr;
    MI_PHY                              u64IpuFwPhyAddrExt;
    MI_BOOL                             bUseXor;
    MI_U32                              u32ModelXorVal;
    MI_BOOL                             bDupChn;
    MI_U32                              u32ChnAffinity;
    MI_IPU_CHN_Share_t                 *pstCHNShare;
    MI_IPU_SubNet_ChannelDescInternal_t stChnDesc;
    MI_U32                              u32ModelType;
    MI_U32                              u32SubGraphCnt;
    MI_IPU_Chn_SubGraph_t              *pstChnSubGraph;
} MI_IPU_CHN_t;

typedef void (*FN_NEON_VECTOR)(short int *, float *, float *);

typedef struct
{
    int            vector_size;
    int            vector_cnt;
    FN_NEON_VECTOR neon_func;
} vector_struct_t;

typedef struct
{
    void  *pBase;
    void  *pData;
    MI_U32 u32Size;
} MI_IPU_ModelMap_t;

#define MI_IPU_GET_CHANNEL_ID    _IOWR('i', 0, MI_IPU_CHN)
#define MI_IPU_PUT_CHANNEL_ID    _IOWR('i', 1, MI_IPU_CHN)
#define MI_IPU_CREATE_DEV        _IOWR('i', 3, MI_IPU_DevParam_t)
#define MI_IPU_DESTROY_DEV       _IOWR('i', 4, MI_IPU_DestroyParam_t)
#define MI_IPU_RESET_DEV         _IOWR('i', 5, MI_U32)
#define MI_IPU_CREATE_CHN        _IOWR('i', 6, MI_IPU_Model_Info_t)
#define MI_IPU_DESTROY_CHN       _IOWR('i', 7, MI_IPU_CHN)
#define MI_IPU_INVOKE            _IOWR('i', 8, MI_IPU_InOutTensorVector_t)
#define MI_IPU_SET_LIB_VER       _IOWR('i', 9, MI_IPU_LibVer_t)
#define MI_IPU_RECOVER_DEV_STAT  _IOWR('i', 12, MI_U32)
#define MI_IPU_CANCEL_INVOKE     _IOWR('i', 14, MI_IPU_CancelInvokeParam_t)
#define MI_IPU_SYNC_INTERPROCESS _IOWR('i', 15, MI_IPU_SyncInterProcessRes_t)
#define MI_IPU_TEST_AIISP        _IOWR('i', 16, MI_IPU_TestAiispInfo_t)

_Static_assert(sizeof(MI_IPU_Model_Info_t) == 104, "model information");
_Static_assert(sizeof(MI_IPU_Model_SubGraph_Info_t) == 224, "sub graph information");
_Static_assert(sizeof(MI_IPU_InOutTensorVector_t) == 288, "invoke parameters");
_Static_assert(sizeof(MI_IPU_CHN_Share_t) == 43368, "shared channel");
_Static_assert(sizeof(MI_IPU_SyncInterProcessRes_t) == 24, "inter process request");
_Static_assert(sizeof(MI_IPU_TestAiispInfo_t) == 576, "AIISP test");

#endif
