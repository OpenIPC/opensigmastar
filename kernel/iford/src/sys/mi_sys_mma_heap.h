#ifndef _MI_SYS_MMA_HEAP_H_
#define _MI_SYS_MMA_HEAP_H_

#include "sys/mi_sys_internal.h"
#include "sys/mi_sys_internal_rel.h"
#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_chunk.h"
#include "mi_sys_datatype.h"

#define MI_SYS_MMU_BASE_ADDR 0x40000000

#define __MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__ 0x484d4d41

struct CamOsHListNode_t;
struct CamOsListHead_t;
struct MI_SYS_Mma_Allocator_s;

extern struct CamOsListHead_t g_mmaHeapList;

struct MI_SYS_Mma_MmuPaSlice_s
{
    struct CamOsListHead_t list;
    unsigned long phy_addr;
    int current_mmu_index;
};

typedef struct MI_SYS_Mma_MmuPaSlice_s MI_SYS_Mma_MmuPaSlice_t;

struct MI_SYS_Mma_MmuInfo_s
{
    unsigned short first_entry;
    unsigned int real_entry_num;
    int free_list_length;
    struct CamOsListHead_t free_mmu_pa_slice_list;
    MI_SYS_Mma_MmuPaSlice_t *pstmmu_pa_slices;
    CamOsAtomic_t *pstmmu_va_entry_refcnt;
    MI_SYS_Mma_MmuPaSlice_t **ppstmmu_va2pa_map;
    int miu_block_id;
};

typedef struct MI_SYS_Mma_MmuInfo_s MI_SYS_Mma_MmuInfo_t;

struct MI_SYS_Mma_BufAllocation_s
{
    unsigned long offset_in_heap[8];
    unsigned long length[8];
    struct MI_SYS_Mma_Allocator_s *pstMMAAllocator;
    MI_SYS_BufferAllocation_t stdBufAllocation;
    struct CamOsHListNode_t hentry;
    unsigned long kern_vmap_ptr[8];
    unsigned long user_map_ptr[8];
    unsigned char padding[8];
    char bufCnt;
    MI_BOOL bMmuMap;
    unsigned long real_size[8];
};

typedef struct MI_SYS_Mma_BufAllocation_s MI_SYS_Mma_BufAllocation_t;

struct MI_SYS_Mma_Allocator_s
{
    struct CamOsListHead_t list;
    unsigned int u32MagicNumber;
    unsigned long length;
    unsigned long long heap_base_cpu_bus_addr;
    unsigned long long mmu_start_addr;
    MI_SYS_Chunk_Mgr_t chunk_mgr;
    mi_sys_Allocator_t stdAllocator;
    char heap_name[32];
    CamOsTsem_t semlock;
    struct CamOsListHead_t children_list;
    MI_BOOL bEnableMmu;
    MI_SYS_Mma_MmuInfo_t *pstMmaMmuInfo;
    struct MI_SYS_Mma_Allocator_s *pstFatherMmaAllocator;
    MI_BOOL bEnableMmuDebug;
};

typedef struct MI_SYS_Mma_Allocator_s MI_SYS_Mma_Allocator_t;

MI_SYS_BufferAllocation_t *MI_SYS_Mma_AllocFromMmaAllocators(const char *mma_heap_name, const char *buf_name, MI_SYS_BufConf_t *pstBufConfig, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf, MI_SYS_AllocInfo_t *pstAllocInfo, MI_VIRTx2 v2Private);

MI_SYS_BufferAllocation_t *MI_SYS_Mma_FindAllocationByPa(MI_PHY phy_addr);

MI_SYS_Mma_Allocator_t *MI_SYS_Mma_AllocatorCreate(const char *mma_heap_name, long long unsigned int cpu_bus_addr, long unsigned int length);

MI_S32 MI_SYS_Mma_AllocatorDestory(MI_SYS_Mma_Allocator_t *pst_mma_allocator);

MI_S32 MI_SYS_Mma_ExchangeBufInfo(MI_SYS_BufferAllocation_t *pstBufferAllocation, MI_VIRTx2 v2Private);

MI_SYS_Mma_Allocator_t *MI_SYS_Mma_FindAllocatorByPa(MI_PHY phy_addr, MI_BOOL bVpa);

MI_U64 MI_SYS_Mma_MmapTotalSize(void);

void MI_SYS_Mma_AllocatorAssignEarlyInitOps(MI_SYS_Mma_Allocator_t *pstMmaAllocator);

extern MI_BOOL g_bHwSupportMmu;

extern MI_BOOL g_mmuMmaEnable;

extern MI_U16 g_u16PageMode;

extern unsigned int g_mmu_entry_real_num;

void MI_SYS_Mma_MmuCallback(unsigned int status, unsigned short u16PhyAddrEntry, unsigned short u16ClientId, unsigned char u8IsWriteCmd);

MI_BOOL MI_SYS_Mma_IsEnableMMU(void);
MI_BOOL MI_SYS_Mma_IsEnableDebugMMU(void);
MI_SYS_Mma_Allocator_t *MI_SYS_Mma_GetMainMmuAllocator(void);
MI_S32 MI_SYS_Mma_MapVpaToPa(MI_PHY VpaAddr, MI_U32 u32Size);
MI_S32 MI_SYS_Mma_UnMapVpaToPa(MI_PHY VpaAddr, MI_U32 u32Size);

#endif
