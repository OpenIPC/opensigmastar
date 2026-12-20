#ifndef _MI_SYS_RINGBUF_HEAP_IMPL_H_
#define _MI_SYS_RINGBUF_HEAP_IMPL_H_

#include "mi_common_datatype.h"
#include "mi_sys_internal.h"

mi_sys_Allocator_t *mi_sys_ringheap_allocator_create(const char *name_of_heap_to_create, const char *backend_mma_heap_name, MI_U32 u32RingLineCount);

#endif
