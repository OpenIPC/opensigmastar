#ifndef _MHAL_CHIP_COMMON_VIF_COMMON_ISP_SYS_API_VIF_H_
#define _MHAL_CHIP_COMMON_VIF_COMMON_ISP_SYS_API_VIF_H_


void *VifIspSysGetRegBase(void);

void *VifIspSysMalloc(int size);

void VifIspSysFree(void *ptr);

#endif
