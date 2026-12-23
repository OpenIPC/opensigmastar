#ifndef _IMPL_SYS_MI_SYS_CHUNK_H_
#define _IMPL_SYS_MI_SYS_CHUNK_H_

#include "../../interface/include/sys/mi_sys_internal_rel.h"
#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"

typedef enum
{
    E_MI_SYS_EXCHANGE_BUFINFO_FOR_HANDLE = 0,
    E_MI_SYS_EXCHANGE_BUFINFO_FOR_PHY = 1,
} MI_SYS_EXCHANGE_BUFINFO_TYPE_e;

struct MI_SYS_Chunk_Info_s
{
    int magic;
    long unsigned int offset;
    long unsigned int length;
    int used;
    char task_comm[16];
    char buf_name[16];
    struct MI_SYS_Chunk_Info_s *prev;
    struct MI_SYS_Chunk_Info_s *next;
    MI_VIRTx2 v2Private;
    struct CamOsListHead_t sort_list;
};

typedef struct MI_SYS_Chunk_Info_s MI_SYS_Chunk_Info_t;

struct MI_SYS_Chunk_Mgr_s
{
    int magic;
    MI_SYS_Chunk_Info_t *chunks;
    long unsigned int offset;
    long unsigned int length;
    long unsigned int avail;
    CamOsAtomic_t atomHighPeakSize;
    CamOsAtomic_t atomLowPeakSize;
    CamOsAtomic_t atomUserPrintLowPeakSize;
    CamOsAtomic_t atomUserPrintHighPeakSize;
    MI_BOOL bPrintLowPeakInfo;
    MI_BOOL bPrintHighPeakInfo;
    CamOsTsem_t semlock;
    struct CamOsListHead_t children_list;
    MI_VIRTx2 v2Private;
    MI_PHY phyBaseAddress;
    MI_U32 u32BaseAlign;
};

typedef struct MI_SYS_Chunk_Mgr_s MI_SYS_Chunk_Mgr_t;

int MI_SYS_Chunk_Init(MI_SYS_Chunk_Mgr_t *pst_chunk_mgr, long unsigned int size);

void MI_SYS_Chunk_DeInit(MI_SYS_Chunk_Mgr_t *pst_chunk_mgr);

int MI_SYS_Chunk_Alloc(MI_SYS_Chunk_Mgr_t *pst_chunk_mgr, long unsigned int size_to_alloc, long unsigned int *offset_in_heap, const char *name, MI_SYS_AllocInfo_t *pstAllocInfo);

void MI_SYS_Chunk_Free(MI_SYS_Chunk_Mgr_t *pst_chunk_mgr, long unsigned int offset_in_heap);

void MI_SYS_Chunk_ExchangeBufinfo(MI_SYS_Chunk_Mgr_t *pst_chunk_mgr, MI_SYS_EXCHANGE_BUFINFO_TYPE_e eExchangeBufInfoType, void *pUsrData);

void MI_SYS_Chunk_DumpMgr(MI_SYS_DEBUG_HANDLE_t handle, MI_SYS_Chunk_Mgr_t *pst_chunk_mgr, void *pPrivate);

void MI_SYS_Chunk_DumpMgrPrintk(MI_SYS_Chunk_Mgr_t *pst_chunk_mgr);

#endif
