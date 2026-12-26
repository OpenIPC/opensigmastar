#ifndef _IPU_DATATYPE_INTERNAL_H_
#define _IPU_DATATYPE_INTERNAL_H_

typedef struct MI_IPU_InOutTensorVectorInternal_Lfw_s MI_IPU_InOutTensorVectorInternal_Lfw_t;
typedef struct MI_IPU_TensorInternal_Lfw_s MI_IPU_TensorInternal_Lfw_t;

#include "ipu_std_datatype.h"

struct MI_IPU_TensorInternal_Lfw_s
{
    volatile uint32_t u32PhyTensorAddr;
    volatile uint32_t u32TensorSize;
};

typedef struct MI_IPU_TensorInternal_Lfw_s MI_IPU_TensorInternal_Lfw_t;

struct MI_IPU_InOutTensorVectorInternal_Lfw_s
{
    volatile uint32_t u32InputTensorCount;
    volatile uint32_t u32OutputTensorCount;
    MI_IPU_TensorInternal_Lfw_t astArrayTensors[60];
};

typedef struct MI_IPU_InOutTensorVectorInternal_Lfw_s MI_IPU_InOutTensorVectorInternal_Lfw_t;

#endif
