#ifndef _MI_SYS_VMA_H_
#define _MI_SYS_VMA_H_

typedef struct MI_SYS_BUF_Ref_s MI_SYS_BUF_Ref_t;
typedef struct MI_SYS_BufInfo_s MI_SYS_BufInfo_t;
typedef struct mi_sys_BufferAllocation_s mi_sys_BufferAllocation_t;

#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"

MI_S32 MI_SYS_VMA_Mmap(MI_PHY phyAddr, MI_U32 u32Size, void **ppVirtualAddress, MI_BOOL bCaChe);

MI_S32 MI_SYS_VMA_Munmap(void *pVirtualAddress, MI_U32 u32Size);

MI_S32 MI_SYS_VMA_FlushInvCache(void *va, MI_U32 u32Size);

MI_S32 MI_SYS_VMA_MmapToUserVirAddr(MI_SYS_BUF_Ref_t *pstBufRef, MI_BOOL bFlushCache);

MI_S32 MI_SYS_VMA_UnMmapUserVirAddr(MI_SYS_BUF_Ref_t *pstBufRef, MI_BOOL bFlushCache);

MI_S32 MI_SYS_VMA_MmapBufToUser(MI_SYS_BUF_Ref_t *pstBufRef, MI_BOOL bCache, MI_BOOL bFlushCache);

MI_S32 MI_SYS_VMA_MunmapBufToUser(MI_SYS_BUF_Ref_t *pstBufRef, MI_BOOL bFlushCache);

int MI_SYS_VMA_UserMap(MI_PHY cpu_bus_addr, MI_U32 total_len, void **pp_user_map_ptr, void *key, unsigned int ops_flag);

int MI_SYS_VMA_UserUnmap(void *key, MI_BOOL bForceUnmapAllValue);

MI_S32 MI_SYS_VMA_MapKernVa(mi_sys_BufferAllocation_t *pstBufAllocation, MI_SYS_BufInfo_t *pstBufInfo, MI_BOOL bFlushCache);

int MI_SYS_VMA_VmapKern(MI_PHY cpu_bus_addr, unsigned int size, void **pp_kern_map_ptr, unsigned int ops_flag, MI_BOOL bCache);

int MI_SYS_VMA_VunmapKern(void *va_in_kern);

#endif
