#ifndef _CHIP_COMMON_ISP_COMMON_ISP_MEM_API_H_
#define _CHIP_COMMON_ISP_COMMON_ISP_MEM_API_H_

#include <asm-generic/int-ll64.h>

void *IspSysGetRegBase(void);

u32 IspSysRegV2R(void *virt);

#endif
