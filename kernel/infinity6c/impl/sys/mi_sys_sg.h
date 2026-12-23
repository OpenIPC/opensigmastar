#ifndef _IMPL_SYS_MI_SYS_SG_H_
#define _IMPL_SYS_MI_SYS_SG_H_

#include "../../interface/include/sys/mi_sys_internal.h"
#include "mi_common_datatype.h"
#include <linux/scatterlist.h>

MI_BOOL MI_SYS_Sg_NeedSgTable(MI_PHY phyAddr);

struct sg_table *MI_SYS_Sg_AllocSgTable(MI_PHY phyAddr, long unsigned int len);

void MI_SYS_Sg_FreeSgTable(struct sg_table *sg_table);

void *MI_SYS_Sg_RemapVmaOnly(MI_SYS_VMA_HANDLE handle, MI_PHY u64PhyAddr, MI_U32 u32Size, MI_BOOL bCache);

void *MI_SYS_Sg_MapSgTableToUser(MI_SYS_VMA_HANDLE handle, struct sg_table *sg_table, MI_BOOL bCache);

void *MI_SYS_Sg_MapSgTableToKernl(struct sg_table *sg_table, MI_BOOL bCache);

#endif
