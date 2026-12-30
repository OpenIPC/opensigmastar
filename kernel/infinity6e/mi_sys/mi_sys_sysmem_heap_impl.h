#ifndef _MI_SYS_SYSMEM_HEAP_IMPL_H_
#define _MI_SYS_SYSMEM_HEAP_IMPL_H_

#include <linux/scatterlist.h>
#include <linux/types.h>
#include "mi_sys_internal.h"

struct sg_table;
struct list_head;

struct mi_sysmem_sgtable_info_s
{
    int magic;
    int used;
    long unsigned int length;
    char task_comm[16];
    char buf_name[16];
    struct sg_table *sg_table;
    struct list_head stl;
};

typedef struct mi_sysmem_sgtable_info_s mi_sysmem_sgtable_info_t;

mi_sys_Allocator_t *mi_sys_sysmem_allocator_get(void);

#endif
