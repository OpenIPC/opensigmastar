#ifndef _IMPL_SYS_MI_SYS_VMA_H_
#define _IMPL_SYS_MI_SYS_VMA_H_

#include "../../interface/include/sys/mi_sys_internal.h"
#include "mi_common_datatype.h"
#include "mi_sys_buf_mgr.h"
#include "mi_sys_datatype.h"

MI_S32 MI_SYS_Vma_Mmap(MI_PHY phyAddr, MI_U32 u32Size, void **ppVirtualAddress, MI_BOOL bCaChe);

MI_S32 MI_SYS_Vma_Munmap(void *pVirtualAddress, MI_U32 u32Size);

MI_S32 MI_SYS_Vma_FlushInvCache(void *va, MI_U32 u32Size);

void *MI_SYS_Vma_Vmap(MI_PHY u64PhyAddr, MI_U32 u32Size, MI_BOOL bCache);

void MI_SYS_Vma_UnVmap(void *pVirtAddr);

MI_S32 MI_SYS_Vma_MmapToUserVirAddr(MI_SYS_Buf_Ref_t *pstBufRef, MI_BOOL bFlushCache);

MI_S32 MI_SYS_Vma_UnMmapUserVirAddr(MI_SYS_Buf_Ref_t *pstBufRef, MI_BOOL bFlushCache);

MI_S32 MI_SYS_Vma_MmapBufToUser(MI_SYS_Buf_Ref_t *pstBufRef, MI_BOOL bCache, MI_BOOL bFlushCache);

MI_S32 MI_SYS_Vma_MunmapBufToUser(MI_SYS_Buf_Ref_t *pstBufRef, MI_BOOL bFlushCache);

int MI_SYS_Vma_UserMap(MI_PHY cpu_bus_addr, MI_U32 total_len, void **pp_user_map_ptr, void *key, unsigned int ops_flag);

int MI_SYS_Vma_UserUnmap(void *key, MI_BOOL bForceUnmapAllValue);

MI_S32 MI_SYS_Vma_RemapRange(MI_SYS_VMA_HANDLE handle, MI_PHY u64PhyAddr, MI_U32 u32Size, MI_BOOL bCache);

MI_S32 MI_SYS_Vma_MapKernVa(MI_SYS_BufferAllocation_t *pstBufAllocation, MI_SYS_BufInfo_t *pstBufInfo, MI_BOOL bFlushCache);

int MI_SYS_Vma_MapVmapKern(MI_PHY cpu_bus_addr, unsigned int size, void **pp_kern_map_ptr, unsigned int ops_flag);

int MI_SYS_Vma_VunmapKern(void *va_in_kern);

#endif
