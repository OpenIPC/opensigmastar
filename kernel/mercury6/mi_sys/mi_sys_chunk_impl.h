#ifndef _MI_SYS_CHUNK_IMPL_H_
#define _MI_SYS_CHUNK_IMPL_H_

#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_internal.h"

typedef enum
{
    E_MI_SYS_EXCHANGE_BUFINFO_FOR_HANDLE = 0,
    E_MI_SYS_EXCHANGE_BUFINFO_FOR_PHY = 1,
} MI_SYS_EXCHANGE_BUFINFO_TYPE_e;

struct mi_sys_chunk_s
{
    int magic;
    long unsigned int offset;
    long unsigned int length;
    int used;
    char task_comm[16];
    char buf_name[16];
    struct mi_sys_chunk_s *prev;
    struct mi_sys_chunk_s *next;
    unsigned char padding[8];
    MI_U64 u64Private;
    struct CamOsListHead_t sort_list;
};

typedef struct mi_sys_chunk_s mi_sys_chunk_t;

struct mi_sys_chunk_mgr_s
{
    int magic;
    mi_sys_chunk_t *chunks;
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
    MI_U64 u64Private;
};

typedef struct mi_sys_chunk_mgr_s mi_sys_chunk_mgr_t;

int mi_sys_init_chunk(mi_sys_chunk_mgr_t *pst_chunk_mgr, long unsigned int size);

void mi_sys_deinit_chunk(mi_sys_chunk_mgr_t *pst_chunk_mgr);

int mi_sys_alloc_chunk(mi_sys_chunk_mgr_t *pst_chunk_mgr, long unsigned int size_to_alloc, long unsigned int *offset_in_heap, const char *name, MI_BOOL bTailAlloc);

void mi_sys_free_chunk(mi_sys_chunk_mgr_t *pst_chunk_mgr, long unsigned int offset_in_heap);

int mi_sys_merge_sram_chunk(mi_sys_chunk_mgr_t *pst_chunk_mgr, MI_U64 *pu64Private, long unsigned int *old_offset_in_heap, long unsigned int *new_offset_in_heap);

void mi_sys_exchange_bufinfo_chunk(mi_sys_chunk_mgr_t *pst_chunk_mgr, MI_SYS_EXCHANGE_BUFINFO_TYPE_e eExchangeBufInfoType, void *pUsrData);

void dump_chunk_mgr(MI_SYS_DEBUG_HANDLE_t handle, mi_sys_chunk_mgr_t *pst_chunk_mgr);

void dump_chunk_mgr_printk(mi_sys_chunk_mgr_t *pst_chunk_mgr);

#endif
