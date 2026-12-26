#ifndef _INTERFACE_INCLUDE_IPU_IPU_DEBUG_H_
#define _INTERFACE_INCLUDE_IPU_IPU_DEBUG_H_

#include "ipu_std_datatype.h"

void MI_IPU_CheckIpuTimeout(uint32_t u32DevId, void *pIpuSpace);

void MI_IPU_ShowIpuStatus(uint32_t u32DevId, void *pIpuSpace);

#endif
