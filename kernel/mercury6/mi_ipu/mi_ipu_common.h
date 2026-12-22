#ifndef _MI_IPU_COMMON_H_
#define _MI_IPU_COMMON_H_

#include "mi_common_datatype.h"
#include "mi_ipu_datatype.h"

typedef enum
{
    CREATE_CHANNEL,
    DESTROY_CHANNEL,
    INVOKE,
    SET_MALLOC_REGION,
    SET_IPU_PARAMETER,
    GET_IPU_STATISTIC,
    GET_IPU_VERSION,
    SET_IPU_LOG_MODE,
    GET_HEAP_STAT,
} IPU_Operation;

struct MI_IPU_TensorInternal_s
{
    MI_PHY phyTensorAddr[2];
};

typedef struct MI_IPU_TensorInternal_s MI_IPU_TensorInternal_t;

struct MI_IPU_TensorVectorInternal_s
{
    MI_U32 u32TensorCount;
    MI_IPU_TensorInternal_t stArrayTensors[MI_IPU_MAX_TENSOR_CNT];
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

struct MI_IPU_LogInfo_s
{
    MI_U32 read;
    MI_U32 write;
};

typedef struct MI_IPU_LogInfo_s MI_IPU_LogInfo_t;

#endif
