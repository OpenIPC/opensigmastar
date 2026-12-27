#ifndef _VDISP_CUSTOMER_ALLOCATOR_USERMAP_H_
#define _VDISP_CUSTOMER_ALLOCATOR_USERMAP_H_

struct CamOsHListNode_t;

#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"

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

void VDISP_CUSTOMER_ALLOCATOR_Init(void);

void VDISP_CUSTOMER_ALLOCATOR_Deinit(void);

vdisp_user_map_record_t *VDISP_CUSTOMER_ALLOCATOR_MapUsr(MI_PHY phy, unsigned long len, void **ppVa);

void VDISP_CUSTOMER_ALLOCATOR_UnmapUsr(vdisp_user_map_record_t *pmaprecd);

#endif
