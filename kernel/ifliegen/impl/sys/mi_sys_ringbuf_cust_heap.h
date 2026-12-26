#ifndef _MI_SYS_RINGBUF_CUST_HEAP_H_
#define _MI_SYS_RINGBUF_CUST_HEAP_H_

typedef struct MI_SYS_RINGBUF_Heap_s MI_SYS_RINGBUF_Heap_t;
typedef struct MI_SYS_RINGBUF_RingConfig_s MI_SYS_RINGBUF_RingConfig_t;
typedef struct mi_sys_Allocator_s mi_sys_Allocator_t;
typedef struct mi_sys_BufFrameSpecial_s mi_sys_BufFrameSpecial_t;

#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_internal.h"

struct MI_SYS_RINGBUF_RingConfig_s
{
    MI_U16 u16MaxHeight;
    MI_U16 u16MaxWidth;
    MI_U16 u16RingLineCnt;
};

typedef struct MI_SYS_RINGBUF_RingConfig_s MI_SYS_RINGBUF_RingConfig_t;

struct MI_SYS_RINGBUF_Heap_s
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
    mi_sys_BufFrameSpecial_t stFrameDataInfo;
    char au8CurrentHeapName[32];
    char au8HeapName[32];
    CamOsAtomic_t refcnt;
};

typedef struct MI_SYS_RINGBUF_Heap_s MI_SYS_RINGBUF_Heap_t;

mi_sys_Allocator_t *MI_SYS_RINGBUF_RingHeapAllocatorCreate(const char *heap_name, const char *name_of_heap_to_create, MI_SYS_RINGBUF_RingConfig_t *pstRingConfig);

#endif
