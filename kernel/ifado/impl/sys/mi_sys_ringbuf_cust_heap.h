#ifndef _IMPL_SYS_MI_SYS_RINGBUF_CUST_HEAP_H_
#define _IMPL_SYS_MI_SYS_RINGBUF_CUST_HEAP_H_

#include "../../interface/include/sys/mi_sys_internal.h"
#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"

struct MI_SYS_RingConfig_s
{
    MI_U16 u16MaxHeight;
    MI_U16 u16MaxWidth;
    MI_U16 u16RingLineCnt;
};

typedef struct MI_SYS_RingConfig_s MI_SYS_RingConfig_t;

struct MI_SYS_Ringbuf_Heap_s
{
    MI_U32 u32MagicNumber;
    MI_U32 u32HeapSize;
    MI_PHY phyAddr;
    MI_U32 u16RingLineCount;
    MI_U32 u16OrigRingLineCount;
    MI_U32 u16LastAllocationStartLine;
    MI_U16 u16MaxWidth;
    MI_U16 u16MaxHeight;
    MI_BOOL bUseRingHeapStride;
    MI_SYS_Buf_FrameSpecial_t stFrameDataInfo;
    char current_heap_name[32];
    char heap_name[32];
    CamOsAtomic_t refcnt;
};

typedef struct MI_SYS_Ringbuf_Heap_s MI_SYS_Ringbuf_Heap_t;

mi_sys_Allocator_t *mi_sys_ringheap_allocator_create(const char *heap_name, const char *name_of_heap_to_create, MI_SYS_RingConfig_t *pstRingConfig);

#endif
