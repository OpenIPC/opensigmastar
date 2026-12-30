#ifndef _MI_IPU_DATATYPE_H_
#define _MI_IPU_DATATYPE_H_

#include "mi_sys_datatype.h"

#define MI_IPU_MAX_TENSOR_DIM 8
#define MI_IPU_CHN_MAX 16
#define MI_IPU_MAX_INPUT_TENSOR_CNT 61
#define MI_IPU_MAX_OUTPUT_TENSOR_CNT 61
#define MI_IPU_MAX_TENSOR_CNT ((MI_IPU_MAX_INPUT_TENSOR_CNT>MI_IPU_MAX_OUTPUT_TENSOR_CNT)? MI_IPU_MAX_INPUT_TENSOR_CNT:MI_IPU_MAX_OUTPUT_TENSOR_CNT)
#define MAX_TENSOR_NAME_LEN 256
#define MAX_IPU_INPUT_OUTPUT_BUF_DEPTH 3
#define MI_IPU_MAX_TIMEOUT (20*1000)
#define MI_IPU_BOOT_MAX_TIMEOUT (5*1000)
#define YUV420_W_PITCH_ALIGNMENT 16
#define YUV420_H_PITCH_ALIGNMENT 2
#define XRGB_W_PITCH_ALIGNMENT 16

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
    MI_IPU_FORMAT_UNKNOWN,
    MI_IPU_FORMAT_ARGB8888,
    MI_IPU_FORMAT_ABGR8888,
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
    E_IPU_ERR_NO_AVAILABLE_CHNID = 256,
} IPU_ErrCode_e;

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

typedef struct MI_IPU_DevAttr_s
{
    MI_U32 u32MaxVariableBufSize;
    MI_U32 u32YUV420_W_Pitch_Alignment;
    MI_U32 u32YUV420_H_Pitch_Alignment;
    MI_U32 u32XRGB_W_Pitch_Alignment;
} MI_IPU_DevAttr_t;

typedef struct MI_IPUChnAttr_s
{
    MI_U32 u32SubNetId;
    MI_U32 u32OutputBufDepth;
    MI_U32 u32InputBufDepth;
} MI_IPUChnAttr_t;

typedef struct MI_IPU_OfflineModelStaticInfo_s
{
    MI_U32 u32VariableBufferSize;
    MI_U32 u32OfflineModelSize;
} MI_IPU_OfflineModelStaticInfo_t;

#endif
