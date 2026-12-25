#ifndef _MI_SYS_MPROTECT_H_
#define _MI_SYS_MPROTECT_H_

#include "cam_os_wrapper.h"
#include "mdrv_mma_heap.h"
#include "mi_common_datatype.h"

struct CamOsListHead_t;
struct MMA_BootArgs_Config;

extern phys_addr_t lx_mem_size;

extern phys_addr_t lx_mem_addr;

extern int mstar_driver_boot_mma_buffer_num;

extern struct MMA_BootArgs_Config mma_config[30];

struct MI_SYS_Mprotect_Range_s
{
    unsigned char miuBlockIndex;
    long long unsigned int start_cpu_bus_pa;
    long long unsigned int length;
    struct CamOsListHead_t list_node;
    MI_U16 au16ProtectId[65];
};

typedef struct MI_SYS_Mprotect_Range_s MI_SYS_Mprotect_Range_t;

struct MI_SYS_Mprotect_Ranges_s
{
    unsigned char miu;
    unsigned int krange_num;
    struct CamOsListHead_t list_head;
    CamOsMutex_t lock;
};

typedef struct MI_SYS_Mprotect_Ranges_s MI_SYS_Mprotect_Ranges_t;

int MI_SYS_Mprotect_DeleteKRange(long long unsigned int start_cpu_bus_pa, long unsigned int length);

int MI_SYS_Mprotect_AddKRange(long long unsigned int start_cpu_bus_pa, long unsigned int length);

extern short unsigned int *gp_kernelProtectClientId;

void MI_SYS_Mprotect_InitGlobMiuKranges(void);

int MI_SYS_Mprotect_ExitGlobMiuKranges(void);

int MI_SYS_Mprotect_ResumeMiuProtect(void);

int MI_SYS_Mprotect_GetIdleBlockIndx(int miu_index, MI_BOOL bNeedMmuBlock);

MI_BOOL MI_SYS_Mprotect_SetAccessFromVpaOnly(int miu_block_id, long long unsigned int start, long long unsigned int end, int flag);

#endif
