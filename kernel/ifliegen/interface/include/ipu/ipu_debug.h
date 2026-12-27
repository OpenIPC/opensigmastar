#ifndef _IPU_DEBUG_H_
#define _IPU_DEBUG_H_


#include "ipu_std_datatype.h"

void IPU_DEBUG_CheckIpuTimeout(uint32_t u32DevId, void *pIpuSpace);

void IPU_DEBUG_ShowIpuStatus(uint32_t u32DevId, void *pIpuSpace);

#endif
