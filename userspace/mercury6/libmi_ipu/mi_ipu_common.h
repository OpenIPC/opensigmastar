#ifndef _MI_IPU_COMMON_H_
#define _MI_IPU_COMMON_H_

#include "mi_common_datatype.h"
#include "mi_ipu_datatype.h"

struct MI_IPU_TensorDescInternal_s
{
    MI_U32 u32TensorDim;
    MI_U32 u32InnerMostStride;
    int s32AlignedBufSize;
    MI_IPU_ELEMENT_FORMAT eElmFormat;
    MI_BOOL bFP32Out;
    MI_BOOL bFp2s16;
    float fScalar;
    MI_S64 s64ZeroPoint;
    MI_U32 u32TensorShape[8];
    MI_S8 name[256];
    union
    {
        struct
        {
            MI_S32 reserved_0 : 8;
            MI_S32 reserved_1 : 8;
            MI_S32 reserved_2 : 8;
            MI_S32 reserved_3 : 8;
        };
        MI_S32 reserved;
    };
};

typedef struct MI_IPU_TensorDescInternal_s MI_IPU_TensorDescInternal_t;

struct MI_IPU_SubNet_InputOutputDescInternal_s
{
    MI_U32 u32InputTensorCount;
    MI_U32 u32OutputTensorCount;
    MI_IPU_TensorDescInternal_t stMI_InputTensorShapes[61];
    MI_IPU_TensorDescInternal_t stMI_OutputTensorShapes[61];
};

typedef struct MI_IPU_SubNet_InputOutputDescInternal_s MI_IPU_SubNet_InputOutputDescInternal_t;

struct MI_IPU_TensorInternal_s
{
    MI_PHY phyTensorAddr[2];
};

typedef struct MI_IPU_TensorInternal_s MI_IPU_TensorInternal_t;

struct MI_IPU_TensorVectorInternal_s
{
    MI_U32 u32TensorCount;
    MI_IPU_TensorInternal_t stArrayTensors[61];
};

typedef struct MI_IPU_TensorVectorInternal_s MI_IPU_TensorVectorInternal_t;

struct MI_IPU_InOutTensorVector_s
{
    MI_U32 u32Chn;
    MI_IPU_TensorVectorInternal_t inputTensorVentor;
    MI_IPU_TensorVectorInternal_t outputTensorVentor;
    MI_BOOL bForceOnlineMode;
};

typedef struct MI_IPU_InOutTensorVector_s MI_IPU_InOutTensorVector_t;

#endif
