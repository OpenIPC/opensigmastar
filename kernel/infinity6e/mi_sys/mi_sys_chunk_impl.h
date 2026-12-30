#ifndef _MI_SYS_CHUNK_IMPL_H_
#define _MI_SYS_CHUNK_IMPL_H_

#include <linux/types.h>
#include "cam_os_wrapper.h"
#include "mi_sys_internal.h"

struct CamOsListHead_t;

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
    void *pPrivate;
};

typedef struct mi_sys_chunk_s mi_sys_chunk_t;

struct mi_sys_chunk_mgr_s
{
    int magic;
    mi_sys_chunk_t *chunks;
    long unsigned int offset;
    long unsigned int length;
    long unsigned int avail;
    CamOsTsem_t semlock;
    struct CamOsListHead_t children_list;
    void *pPrivate;
};

typedef struct mi_sys_chunk_mgr_s mi_sys_chunk_mgr_t;

int mi_sys_init_chunk(mi_sys_chunk_mgr_t *pst_chunk_mgr, long unsigned int size);

void mi_sys_deinit_chunk(mi_sys_chunk_mgr_t *pst_chunk_mgr);

int mi_sys_alloc_chunk(mi_sys_chunk_mgr_t *pst_chunk_mgr, long unsigned int size_to_alloc, long unsigned int *offset_in_heap, const char *name, bool bTailAlloc);

void mi_sys_free_chunk(mi_sys_chunk_mgr_t *pst_chunk_mgr, long unsigned int offset_in_heap);

void dump_chunk_mgr(MI_SYS_DEBUG_HANDLE_t handle, mi_sys_chunk_mgr_t *pst_chunk_mgr);

void dump_chunk_mgr_printk(mi_sys_chunk_mgr_t *pst_chunk_mgr);

#endif
