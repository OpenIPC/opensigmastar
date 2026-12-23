#ifndef _MHAL_CHIP_COMMON_ISP_COMMON_ISP_MEM_API_H_
#define _MHAL_CHIP_COMMON_ISP_COMMON_ISP_MEM_API_H_

#include <linux/types.h>

void *IspSysGetRegBase(void);

u32 IspSysRegV2R(void *virt);

#endif
