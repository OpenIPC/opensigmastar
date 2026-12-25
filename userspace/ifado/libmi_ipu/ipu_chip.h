#ifndef _IPU_CHIP_H_
#define _IPU_CHIP_H_

#include "ipu/ifado/mi_ipu_datatype.h"

#define IPU_LIB_VERSION   "v1.0.0"
#define IPU_MODEL_VERSION "L10"
#define IPU_MODEL_HEADER_PACKING
#define IPU_MODEL_HEADER_SIZE 448

#define IPU_CHANNEL_POOL  0
#define IPU_HAS_CANCEL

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

#endif
