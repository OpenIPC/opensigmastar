#ifndef _CHIP_COMMON_JPD_HAL_COMMON_INC_JPEG_MEMORY_H_
#define _CHIP_COMMON_JPD_HAL_COMMON_INC_JPEG_MEMORY_H_

#include "MsCommon.h"

MS_BOOL JPEG_MEMORY_init_mempool(void *pool, MS_U32 size);

void *JPEG_MEMORY_malloc(MS_U32 size);

void JPEG_MEMORY_free(void *memp);

#endif
