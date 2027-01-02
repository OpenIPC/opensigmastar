#ifndef _MI_IPU_COMMON_H_
#define _MI_IPU_COMMON_H_

typedef struct MI_IPU_TensorDescInternal_s
{
    MI_U32 u32TensorDim;
    MI_U32 u32InnerMostStride;
    int s32AlignedBufSize;
    MI_IPU_ELEMENT_FORMAT eElmFormat;
    MI_BOOL bFP32Out;
    float fScalar;
    MI_S64 s64ZeroPoint;
    MI_U32 u32TensorShape[8];
    MI_S8 name[256];
} MI_IPU_TensorDescInternal_t;

typedef struct MI_IPU_SubNet_InputOutputDescInternal_s
{
    MI_U32 u32InputTensorCount;
    MI_U32 u32OutputTensorCount;
    MI_IPU_TensorDescInternal_t stMI_InputTensorShapes[61];
    MI_IPU_TensorDescInternal_t stMI_OutputTensorShapes[61];
} MI_IPU_SubNet_InputOutputDescInternal_t;

typedef struct MI_IPU_TensorInternal_s
{
    MI_PHY phyTensorAddr[2];
} MI_IPU_TensorInternal_t;

typedef struct MI_IPU_TensorVectorInternal_s
{
    MI_U32 u32TensorCount;
    MI_IPU_TensorInternal_t stArrayTensors[61];
} MI_IPU_TensorVectorInternal_t;

typedef struct MI_IPU_InOutTensorVector_s
{
    MI_U32 u32Chn;
    MI_IPU_TensorVectorInternal_t inputTensorVentor;
    MI_IPU_TensorVectorInternal_t outputTensorVentor;
    MI_BOOL bForceOnlineMode;
} MI_IPU_InOutTensorVector_t;

#endif
