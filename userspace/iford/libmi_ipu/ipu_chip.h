#ifndef _IPU_CHIP_H_
#define _IPU_CHIP_H_

#include "ipu/iford/mi_ipu_datatype.h"

#define IPU_LIB_VERSION   "v1.0.3"
#define IPU_MODEL_VERSION "S02"

/* the driver's answer when another process still uses the channel */
#define IPU_CHN_STILL_SHARED ((MI_S32)0xeeeeaedc)

#define IPU_MODEL_INFO_EXTRA \
    MI_U32 u32NonStackAlign; \
    void * pstCHNShare;
#define IPU_VECTOR_EXTRA MI_PHY u64ArrayTensorsPhyAddr;

#define IPU_FP32_OUT(tensor) ((tensor)->bFp32Out && (tensor)->eElmFormat == MI_IPU_FORMAT_INT16)
#define IPU_FLUSH_SIZE(size) (((size) + 63) & ~63)

typedef struct
{
    MI_U32     u32ThreadId;
    MI_IPU_CHN u32ChnId;
} MI_IPU_CancelInvokeParam_t;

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
    MI_IPU_CHN                    u32ChnId;
    MI_PHY                        u64PhyAddr;
    MI_IPU_InterProcess_ResType_e eResType;
    MI_IPU_InterProcess_OpType_e  eOpType;
} MI_IPU_SyncInterProcessRes_t;

#endif
