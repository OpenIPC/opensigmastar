#ifndef _ISP_SYS_INTERFACE_H_
#define _ISP_SYS_INTERFACE_H_


#include "cam_os_wrapper.h"

void *ISP_SYS_MemAlloc(u32 nSize);

void *ISP_SYS_MemCalloc(u32 nNum, u32 nSize);

void ISP_SYS_MemRelease(void *pPtr);

void ISP_SYS_SetAllocCount(int count);

int ISP_SYS_GetAllocCount(void);

#endif
