#ifndef _MI_SYS_MPROTECT_H_
#define _MI_SYS_MPROTECT_H_

typedef struct MI_SYS_MPROTECT_Range_s MI_SYS_MPROTECT_Range_t;
typedef struct MI_SYS_MPROTECT_Ranges_s MI_SYS_MPROTECT_Ranges_t;
struct CamOsListHead_t;
struct MMA_BootArgs_Config;

#include "cam_os_wrapper.h"
#include "drv_types.h"
#include "mdrv_mma_heap.h"
#include "mi_common_datatype.h"

extern ss_phys_addr_t lx_mem_size;

extern ss_phys_addr_t lx_mem2_size;

extern ss_phys_addr_t lx_mem3_size;

extern ss_phys_addr_t lx_mem_addr;

extern int sgs_driver_boot_mma_buffer_num;

extern struct MMA_BootArgs_Config mma_config[30];

struct MI_SYS_MPROTECT_Range_s
{
    MI_U8 u8MiuBlockIndex;
    MI_PHY phyStartCpuBusPa;
    MI_U64 u64Length;
    struct CamOsListHead_t stListNode;
    MI_U16 au16ProtectId[33];
};

typedef struct MI_SYS_MPROTECT_Range_s MI_SYS_MPROTECT_Range_t;

struct MI_SYS_MPROTECT_Ranges_s
{
    MI_U8 u8Miu;
    MI_U32 u32KrangeNum;
    struct CamOsListHead_t stListHead;
    CamOsMutex_t pstMutexLock;
};

typedef struct MI_SYS_MPROTECT_Ranges_s MI_SYS_MPROTECT_Ranges_t;

int MI_SYS_MPROTECT_DeleteKRange(long long unsigned int phyStartCpuBusPa, long unsigned int length);

int MI_SYS_MPROTECT_AddKRange(long long unsigned int phyStartCpuBusPa, long unsigned int length);

extern short unsigned int *gp_kernelProtectClientId;

void MI_SYS_MPROTECT_InitGlobMiuKranges(void);

int MI_SYS_MPROTECT_ExitGlobMiuKranges(void);

int MI_SYS_MPROTECT_ResumeMiuProtect(void);

#endif
