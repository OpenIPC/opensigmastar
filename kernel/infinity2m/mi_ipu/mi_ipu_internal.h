#ifndef _MI_IPU_INTERNAL_H_
#define _MI_IPU_INTERNAL_H_

#include "mi_common_datatype.h"
#include "mi_ipu.h"

typedef enum
{
    CREATE_CHANNEL = 0,
    DESTROY_CHANNEL = 1,
    INVOKE = 2,
    SET_MALLOC_REGION = 3,
    SET_IPU_PARAMETER = 4,
    GET_IPU_STATISTIC = 5,
} IPU_Operation;

typedef struct IPU_info_s
{
    int count;
    unsigned int info[8];
} IPU_info_t;

typedef struct MI_IPU_InitFirmware_s
{
    MI_PHY phyFirmware;
    MI_PHY firmware_heap_start;
    MI_PHY firmware_heap_end;
    MI_PHY firmware_code_addr;
    MI_PHY firmware_data_addr;
    MI_U32 firmware_code_size;
    MI_U32 firmware_data_size;
} MI_IPU_InitFirmware_t;

typedef struct MI_IPU_TensorInternal_s
{
    MI_PHY phyTensorAddr[2];
} MI_IPU_TensorInternal_t;

typedef struct MI_IPU_TensorVectorInternal_s
{
    MI_U32 u32TensorCount;
    MI_IPU_TensorInternal_t stArrayTensors[16];
} MI_IPU_TensorVectorInternal_t;

typedef struct MI_IPU_InOutTensorVector_s
{
    MI_U32 u32Chn;
    MI_IPU_TensorVectorInternal_t inputTensorVentor;
    MI_IPU_TensorVectorInternal_t outputTensorVentor;
    MI_BOOL bForceOnlineMode;
} MI_IPU_InOutTensorVector_t;

#endif
