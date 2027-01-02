#ifndef _VDISP_CUSTOM_ALLOCATOR_H_
#define _VDISP_CUSTOM_ALLOCATOR_H_

#include <linux/types.h>
#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_sys_internal.h"
#include "sub_buf_allocator.h"

typedef enum
{
    VDISP_PORT_INPUT = 0,
    VDISP_PORT_OUTPUT = 1, /* the output port that is bound to an input of ours */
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

#define VDISP_DEV_NUM 4

/* pictures of each device that the modules in front of us write to */
extern atomic_t vdisp_peer_cnt[VDISP_DEV_NUM];

int vdisp_allcator_init(void);

void vdisp_allcator_deinit(void);

vdisp_allocator_t *vdisp_allcator_create(vdisp_port_type_e porttype, MI_SYS_ChnPort_t *port);

vdisp_allocation_t *vdisp_bufinfo2allocation(MI_SYS_BufInfo_t *bufinfo);

void vdisp_allcator_release(vdisp_allocator_t *allocator);

#endif
