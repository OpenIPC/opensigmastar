#ifndef _VDISP_CUSTOMER_ALLOCATOR_USERMAP_H_
#define _VDISP_CUSTOMER_ALLOCATOR_USERMAP_H_

#include <linux/types.h>

void *vdisp_map_usr(phys_addr_t phy, long unsigned int len);

int vdisp_unmap_usr(phys_addr_t phy);

void vdisp_usermap_deinit(void);

#endif
