#ifndef _MI_IPU_DATATYPE_H_
#define _MI_IPU_DATATYPE_H_

#include "mi_common_datatype.h"

#define MI_IPU_HEAD_VER "v1.0.2"
#define MI_IPU_MAX_TENSOR_DIM 10
#define MI_IPU_MAX_INPUT_TENSOR_CNT 60
#define MI_IPU_MAX_OUTPUT_TENSOR_CNT 60
#define MI_IPU_MAX_TENSOR_CNT ((MI_IPU_MAX_INPUT_TENSOR_CNT>MI_IPU_MAX_OUTPUT_TENSOR_CNT)? MI_IPU_MAX_INPUT_TENSOR_CNT:MI_IPU_MAX_OUTPUT_TENSOR_CNT)
#define MAX_TENSOR_NAME_LEN 256
#define MAX_IPU_INPUT_OUTPUT_BUF_DEPTH 3
#define MI_IPU_MAX_TIMEOUT (20*1000)
#define MI_IPU_BOOT_MAX_TIMEOUT (5*1000)
#define MI_IPU_MAX_BATCH_TYPE_NUM 10
#define YUV420_W_PITCH_ALIGNMENT 2
#define YUV420_H_PITCH_ALIGNMENT 2
#define XRGB_W_PITCH_ALIGNMENT 1
#define MI_IPU_MAX_SUBNET_COUNT 32
#define MI_IPU_MAX_BATCH_TENSOR_CNT 256

typedef MI_U32 MI_IPU_CHN;

typedef int (*SerializedReadFunc)(void *, int, int, char *);

typedef enum
{
    MI_IPU_FORMAT_U8,
    MI_IPU_FORMAT_NV12,
    MI_IPU_FORMAT_INT16,
    MI_IPU_FORMAT_INT32,
    MI_IPU_FORMAT_INT8,
    MI_IPU_FORMAT_FP32,
    MI_IPU_FORMAT_RESERVED,
    MI_IPU_FORMAT_ARGB8888,
    MI_IPU_FORMAT_ABGR8888,
    MI_IPU_FORMAT_GRAY,
    MI_IPU_FORMAT_COMPLEX64,
    MI_IPU_FORMAT_UINT16,
    MI_IPU_FORMAT_UNKNOWN = 255,
} MI_IPU_ELEMENT_FORMAT;

typedef enum
{
    E_IPU_ERR_INVALID_CHNID = 1,
    E_IPU_ERR_CHNID_EXIST,
    E_IPU_ERR_CHNID_UNEXIST,
    E_IPU_ERR_NOMEM,
    E_IPU_ERR_NOBUF,
    E_IPU_ERR_BADADDR,
    E_IPU_ERR_SYS_TIMEOUT,
    E_IPU_ERR_FILE_OPERATION,
    E_IPU_ERR_ILLEGAL_TENSOR_BUFFER_SIZE,
    E_IPU_ERR_ILLEGAL_BUFFER_DEPTH,
    E_IPU_ERR_ILLEGAL_INPUT_OUTPUT_DESC,
    E_IPU_ERR_ILLEGAL_INPUT_OUTPUT_PARAM,
    E_IPU_ERR_MAP,
    E_IPU_ERR_INIT_FIRMWARE,
    E_IPU_ERR_CREATE_CHANNEL,
    E_IPU_ERR_DESTROY_CHANNEL,
    E_IPU_ERR_INVOKE,
    E_IPU_ERR_SET_MALLOC_REGION,
    E_IPU_ERR_SET_IPU_PARAMETER,
    E_IPU_ERR_INVALID_PITCH_ALIGNMENT,
    E_IPU_ERR_NO_CREATED_IPU_DEVICE,
    E_IPU_ERR_GET_IPU_VERSION,
    E_IPU_ERR_MISMATCH_IPU_HEAD_FILE,
    E_IPU_ERR_NO_SUPPORT_REQ,
    E_IPU_ERR_FAILED,
    E_IPU_ERR_SEND_REQUEST,
    E_IPU_ERR_GET_FIRMWARE_INFO,
    E_IPU_ERR_INVALID_IPUCORE_BOOTING_PARAM,
    E_IPU_ERR_INVALID_IPUCORE_SHUTDOWNING_PARAM,
    E_IPU_ERR_NO_MULTICORE_ENV,
    E_IPU_ERR_INVALID_TASK_PRIORITY,
    E_IPU_ERR_DEV_SHUTDOWN,
    E_IPU_ERR_DEV_FAIL_RESET,
    E_IPU_ERR_DEV_FAIL_SHUTDOWN,
    E_IPU_ERR_NO_AVAILABLE_DEV,
    E_IPU_ERR_RESET_OFF,
    E_IPU_ERR_INVALID_BATCH_NUM,
    E_IPU_ERR_BATCH_TYPE,
    E_IPU_ERR_BATCH_MODE,
    E_IPU_ERR_NO_AVAILABLE_BATCH_MODE,
    E_IPU_ERR_IPU_HANG,
    E_IPU_ERR_NO_RESET_DEV,
    E_IPU_ERR_NO_BATCH_PARAM,
    E_IPU_ERR_INVALID_MODEL_BUFFER,
    E_IPU_ERR_INVALID_VARIABLE_BUFFER,
    E_IPU_ERR_NOT_ASSIGN_CORE,
    E_IPU_ERR_SWDISP_NOT_REGISTER,
    E_IPU_ERR_SWDISP_NOT_FIND_TASKID,
    E_IPU_ERR_SWDISP_INVALID_PARAM,
    E_IPU_ERR_SWDISP_UNEXPECTED,
    E_IPU_ERR_SWDISP_UNKNOWN,
    E_IPU_ERR_BAD_PHY_ADDR_ALIGNMENT,
    E_IPU_ERR_MISMATCH_INVOKE_FUNC,
    E_IPU_ERR_MISMATCH_MODEL,
    E_IPU_ERR_INVOKE_CANCELED,
    E_IPU_ERR_INVOKE_CANCEL_FAIL,
    E_IPU_ERR_NOT_SUPPORT_CANCELINVOKE,
    E_IPU_ERR_PERMISSION_DENIED,
    E_IPU_ERR_INVOKE_INTERRUPT,
    E_IPU_ERR_RESOURCE_CONFLICT,
    E_IPU_ERR_INVALID_SUBNET_ID,
    E_IPU_ERR_NO_AVAILABLE_CHNID = 256,
} IPU_ErrCode_e;

typedef enum
{
    E_IPU_BATCH_N_BUF_MODE,
    E_IPU_BATCH_ONE_BUF_MODE,
} MI_IPU_BatchMode_e;

typedef enum
{
    E_IPU_LAYOUT_TYPE_NHWC,
    E_IPU_LAYOUT_TYPE_NCHW,
} MI_IPU_LayoutType_e;

typedef enum
{
    E_IPU_IPU_WORK_MODE_SINGLECORE,
    E_IPU_IPU_WORK_MODE_MULTICORE,
    E_IPU_IPU_WORK_MODE_SINGLECORE_SHARE,
    E_IPU_IPU_WORK_MODE_SINGLECORE_EXCLUSIVE,
    E_IPU_IPU_WORK_MODE_MULTICORE_SHARE,
    E_IPU_IPU_WORK_MODE_MULTICORE_EXCLUSIVE,
} MI_IPU_IpuWorkMode_e;

typedef enum
{
    E_IPU_MODEL_TYPE_NA,
    E_IPU_MODEL_TYPE_AICOMMON,
    E_IPU_MODEL_TYPE_AIISP,
    E_IPU_MODEL_TYPE_AIISP_MULTI_BLOCK,
    E_IPU_MODEL_TYPE_RESERVED,
    E_IPU_MODEL_TYPE_ASAI,
    E_IPU_MODEL_TYPE_AICOMMON_MULTI_SUB_NET,
    E_IPU_MODEL_TYPE_MAX,
} MI_IPU_ModelType_e;

typedef struct MI_IPU_TensorDesc_s
{
    MI_U32 u32TensorDim;
    MI_IPU_ELEMENT_FORMAT eElmFormat;
    MI_U32 u32TensorShape[MI_IPU_MAX_TENSOR_DIM];
    char name[MAX_TENSOR_NAME_LEN];
    MI_U32 u32InnerMostStride;
    MI_FLOAT fScalar;
    MI_S64 s64ZeroPoint;
    MI_S32 s32AlignedBufSize;
    MI_U32 u32BufSize;
    MI_U32 u32InputWidthAlignment;
    MI_U32 u32InputHeightAlignment;
    MI_IPU_LayoutType_e eLayoutType;
    MI_S32 s32SharedBufIdx;
    MI_U32 au32Reserve[4];
} MI_IPU_TensorDesc_t;

typedef struct MI_IPU_SubNet_InputOutputDesc_s
{
    MI_U32 u32InputTensorCount;
    MI_U32 u32OutputTensorCount;
    MI_IPU_TensorDesc_t astMI_InputTensorDescs[MI_IPU_MAX_INPUT_TENSOR_CNT];
    MI_IPU_TensorDesc_t astMI_OutputTensorDescs[MI_IPU_MAX_OUTPUT_TENSOR_CNT];
} MI_IPU_SubNet_InputOutputDesc_t;

typedef struct MI_IPU_Tensor_s
{
    void *ptTensorData[2];
    MI_PHY phyTensorAddr[2];
} MI_IPU_Tensor_t;

typedef struct MI_IPU_TensorVector_s
{
    MI_U32 u32TensorCount;
    MI_IPU_Tensor_t astArrayTensors[MI_IPU_MAX_TENSOR_CNT];
} MI_IPU_TensorVector_t;

typedef enum
{
    IPU_DEV_0 = 1,
    IPU_DEV_1,
} IPU_DEV_ID;

typedef struct MI_IPU_DevAttr_s
{
    MI_U32 u32MaxVariableBufSize;
    MI_U32 u32YUV420_W_Pitch_Alignment;
    MI_U32 u32YUV420_H_Pitch_Alignment;
    MI_U32 u32XRGB_W_Pitch_Alignment;
    MI_U32 u32VariableGroup;
    MI_U32 u32CoreMask;
    MI_U32 au32Reserve[6];
} MI_IPU_DevAttr_t;

typedef struct MI_IPUChnAttr_s
{
    MI_U32 u32SubNetId;
    MI_U32 u32OutputBufDepth;
    MI_U32 u32InputBufDepth;
    MI_U32 u32BatchMax;
    MI_U32 au32Reserve[8];
} MI_IPUChnAttr_t;

typedef struct MI_IPU_BatchInvokeParam_s
{
    MI_PHY u64VarBufPhyAddr;
    MI_U32 u32VarBufSize;
    MI_U32 u32BatchN;
    MI_S32 s32TaskPrio;
    MI_U32 u32IpuAffinity;
    MI_IPU_Tensor_t astArrayTensors[MI_IPU_MAX_BATCH_TENSOR_CNT];
    MI_U32 au32Reserve[8];
} MI_IPU_BatchInvokeParam_t;

typedef struct MI_IPU_RuntimeInfo_s
{
    MI_U64 u64BandWidth;
    MI_U64 u64IpuTime;
    MI_U64 u64BandWidthRead;
    MI_U64 u64BandWidthWrite;
    MI_U32 au32Reserve[8];
} MI_IPU_RuntimeInfo_t;

typedef struct MI_IPU_OfflineModelStaticInfo_s
{
    MI_U32 u32VariableBufferSize;
    MI_U32 u32OfflineModelSize;
    MI_IPU_BatchMode_e eBatchMode;
    MI_U32 u32TotalBatchNumTypes;
    MI_U32 au32BatchNumTypes[MI_IPU_MAX_BATCH_TYPE_NUM];
    MI_IPU_IpuWorkMode_e eIpuWorkMode;
    MI_IPU_ModelType_e eIpuModelType;
    MI_U32 u32SubNetNum;
    MI_U32 au32Reserve[6];
} MI_IPU_OfflineModelStaticInfo_t;

typedef struct MI_IPU_SubNet_Desc_s
{
    MI_U32 u32SubNetId;
    char name[MAX_TENSOR_NAME_LEN];
    MI_IPU_SubNet_InputOutputDesc_t stSubNetInputOutputDesc;
    MI_U32 au32Reserve[8];
} MI_IPU_SubNet_Desc_t;

typedef struct MI_IPU_ModelDesc_s
{
    MI_U32 u32SubNetNum;
    MI_IPU_SubNet_Desc_t astSubNetDesc[MI_IPU_MAX_SUBNET_COUNT];
    MI_U32 au32Reserve[8];
} MI_IPU_ModelDesc_t;

typedef struct MI_IPU_SubNetBatchInvokeParam_s
{
    MI_IPU_BatchMode_e eBatchMode;
    MI_IPU_BatchInvokeParam_t stInvokeParam;
    MI_U32 au32Reserve[8];
} MI_IPU_SubNetBatchInvokeParam_t;

#endif
