#ifndef _IMPL_VDISP_VDISP_CUSTOM_ALLOCATOR_H_
#define _IMPL_VDISP_VDISP_CUSTOM_ALLOCATOR_H_

#include <linux/types.h>
#include "sys/mi_sys_internal.h"
#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "sub_buf_allocator.h"

struct CamOsHListNode_t;

typedef enum
{
    E_VDISP_PORT_INPUT = 0,
    E_VDISP_PORT_OUTPUT = 1,
} vdisp_port_type_e;

typedef struct
{
    mi_sys_Allocator_t sys_allocator;
    vdisp_port_type_e porttype;
    MI_SYS_ChnPort_t *port;
    CamOsMutex_t mtx;
    int breleased;
    int allocation_cnt;
} vdisp_allocator_t;

typedef struct
{
    struct CamOsHListNode_t node;
    MI_U32 magic;
    MI_SYS_BufferAllocation_t sys_allocation;
    vdisp_allocator_t *allocator;
    sba_subbufhead_t *subbufhd;
    phys_addr_t phys[3];
    char *kern_vmap_ptr;
    unsigned char padding[16];
} vdisp_allocation_t;

int VDISP_CUSTOM_ALLOCATOR_AllcatorInit(void);

void VDISP_CUSTOM_ALLOCATOR_AllcatorDeinit(void);

vdisp_allocator_t *VDISP_CUSTOM_ALLOCATOR_AllcatorCreate(vdisp_port_type_e porttype, MI_SYS_ChnPort_t *port);

vdisp_allocation_t *VDISP_CUSTOM_ALLOCATOR_Bufinfo2allocation(MI_SYS_BufInfo_t *bufinfo);

void VDISP_CUSTOM_ALLOCATOR_AllcatorRelease(vdisp_allocator_t *allocator);

static inline int _VDISP_CUSTOM_ALLOCATOR_IsCorrectAllocation(vdisp_allocation_t *allocation)
{
    return (u32)(allocation->magic == 0x56445000);
}

#endif
