#ifndef _MI_IPU_COMMON_H_
#define _MI_IPU_COMMON_H_

#include "mi_common_datatype.h"

typedef enum
{
    CREATE_CHANNEL = 0,
    DESTROY_CHANNEL = 1,
    INVOKE = 2,
    SET_MALLOC_REGION = 3,
    SET_IPU_PARAMETER = 4,
    GET_IPU_STATISTIC = 5,
    GET_IPU_VERSION = 6,
    SET_IPU_LOG_MODE = 7,
    GET_HEAP_STAT = 8,
} IPU_Operation;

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

struct MI_IPU_LogInfo_s
{
    MI_U32 read;
    MI_U32 write;
};

typedef struct MI_IPU_LogInfo_s MI_IPU_LogInfo_t;

#endif
