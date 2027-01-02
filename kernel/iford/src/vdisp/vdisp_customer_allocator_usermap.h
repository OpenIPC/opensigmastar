#ifndef _IMPL_VDISP_VDISP_CUSTOMER_ALLOCATOR_USERMAP_H_
#define _IMPL_VDISP_VDISP_CUSTOMER_ALLOCATOR_USERMAP_H_

#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"

struct CamOsHListNode_t;

typedef void *VDISP_USER_MAP_CTX;

typedef struct
{
    struct CamOsHListNode_t node;
    MI_PHY phy;
    void *user_va;
    long unsigned int len;
    VDISP_USER_MAP_CTX usr_process_ctx;
    int refcnt;
} vdisp_user_map_record_t;

void *VDISP_CUSTOMER_ALLOCATOR_MapUsr(MI_PHY phy, long unsigned int len);

int VDISP_CUSTOMER_ALLOCATOR_UnmapUsr(MI_PHY phy);

#endif
