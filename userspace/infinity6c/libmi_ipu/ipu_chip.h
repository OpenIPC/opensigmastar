#ifndef _IPU_CHIP_H_
#define _IPU_CHIP_H_

#include "ipu/maruko/mi_ipu_datatype.h"

#define IPU_LIB_VERSION   "v1.0.21"
#define IPU_MODEL_VERSION "S1"
#define IPU_MODEL_HEADER_PACKING __attribute__((packed))
#define IPU_MODEL_HEADER_SIZE    436

#define IPU_CHANNEL_POOL  1

#define IPU_MODEL_INFO_EXTRA
#define IPU_VECTOR_EXTRA

#define IPU_FP32_OUT(tensor) ((tensor)->bFp32Out)
#define IPU_FLUSH_SIZE(size) (size)

#endif
