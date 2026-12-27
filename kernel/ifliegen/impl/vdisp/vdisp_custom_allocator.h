#ifndef _VDISP_CUSTOM_ALLOCATOR_H_
#define _VDISP_CUSTOM_ALLOCATOR_H_

typedef struct MI_VDISP_CUSTOM_AllocatorInfo_s MI_VDISP_CUSTOM_AllocatorInfo_t;
typedef struct mi_sys_Allocator_s mi_sys_Allocator_t;
typedef struct mi_sys_BufferAllocation_s mi_sys_BufferAllocation_t;
struct CamOsHListNode_t;

#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_internal.h"
#include "vdisp_customer_allocator_usermap.h"

struct MI_VDISP_CUSTOM_AllocatorInfo_s
{
    MI_U32 u32DevId;
    MI_U32 u32ChnId;
    MI_BOOL bRelease;
    MI_U32 u32AllocationCnt;
    mi_sys_Allocator_t stSysAllocator;
    CamOsMutex_t stAllocatorMutex;
    MI_U32 u32DevGeneration;
};

typedef struct MI_VDISP_CUSTOM_AllocatorInfo_s MI_VDISP_CUSTOM_AllocatorInfo_t;

typedef struct
{
    MI_U32 magic;
    MI_U32 u32ReadRecord;
    mi_sys_BufferAllocation_t stSysAllocation;
    MI_PHY phyAddr;
    MI_VDISP_CUSTOM_AllocatorInfo_t *pstAllocatorInfo;
    void *kern_vmap_ptr;
    struct CamOsHListNode_t node;
    vdisp_user_map_record_t *pstUserMap;
    MI_VIRT aUserVirAddr[1];
} MI_VDISP_CUSTOM_AllocationInfo_t;

MI_VDISP_CUSTOM_AllocatorInfo_t *VDISP_CUSTOM_AllcatorCreate(MI_U32 u32DevId, MI_U32 u32ChnId);

MI_S32 VDISP_CUSTOM_AllcatorInit(void);

void VDISP_CUSTOM_AllcatorDeinit(void);

void VDISP_CUSTOM_AllcatorDeviceGone(MI_U32 u32DevId);

void VDISP_CUSTOM_AllcatorDestroy(MI_VDISP_CUSTOM_AllocatorInfo_t *pstAllocatorInfo);

#endif
