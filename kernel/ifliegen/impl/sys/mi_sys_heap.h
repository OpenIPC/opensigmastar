#ifndef _MI_SYS_HEAP_H_
#define _MI_SYS_HEAP_H_

#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_sys_impl.h"
#include "mi_sys_buf_mgr.h"
#include "mi_sys_mma_heap.h"

#define __MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__ 0x484d4d41

extern MI_SYS_DRV_HANDLE      gp_hSysDrv;
extern struct CamOsListHead_t g_mmaHeapList;
extern int                    g_kprotectEnabled;

void   MI_SYS_BUF_GenericAllocationOnRef(struct mi_sys_BufferAllocation_s *pstBufAllocation);
void   MI_SYS_BUF_GenericAllocationOnUnref(struct mi_sys_BufferAllocation_s *pstBufAllocation);
void   MI_SYS_BUF_GenericAllocationOnRelease(mi_sys_BufferAllocation_t *pstBufAllocation);
MI_S32 MI_SYS_BUF_GenericAllocatorOnRef(struct mi_sys_Allocator_s *pstAllocator);
MI_S32 MI_SYS_BUF_GenericAllocatorOnUnref(struct mi_sys_Allocator_s *pstAllocator);

MI_BOOL MI_SYS_IMPL_MprotectIsEnableMiuProtect(void);

MI_BOOL MI_SYS_MMA_IsDramRange(MI_PHY phyAddr, MI_U64 u64Size);

#endif
