#ifndef _MI_SYS_CHUNK_H_
#define _MI_SYS_CHUNK_H_

typedef struct MI_SYS_CHUNK_Info_s MI_SYS_CHUNK_Info_t;
typedef struct MI_SYS_CHUNK_Mgr_s MI_SYS_CHUNK_Mgr_t;
typedef struct mi_sys_AllocInfo_s mi_sys_AllocInfo_t;
struct CamOsListHead_t;

#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"

struct MI_SYS_CHUNK_Info_s
{
    MI_S32 s32Magic;
    MI_VIRT vOffset;
    MI_VIRT vLength;
    MI_S32 s32Used;
    MI_VIRTx2 v2Private;
    char au8TaskComm[32];
    char au8BufName[32];
    struct MI_SYS_CHUNK_Info_s *prev;
    struct MI_SYS_CHUNK_Info_s *next;
    struct CamOsListHead_t stSortList;
};

typedef struct MI_SYS_CHUNK_Info_s MI_SYS_CHUNK_Info_t;

struct MI_SYS_CHUNK_Mgr_s
{
    MI_S32 s32Magic;
    MI_SYS_CHUNK_Info_t *pstChunks;
    MI_VIRT vOffset;
    MI_VIRT vLength;
    MI_VIRT vAvail;
    CamOsAtomic_t stAtomHighPeakSize;
    CamOsAtomic_t stAtomLowPeakSize;
    CamOsAtomic_t stAtomUserPrintLowPeakSize;
    CamOsAtomic_t stAtomUserPrintHighPeakSize;
    MI_BOOL bPrintLowPeakInfo;
    MI_BOOL bPrintHighPeakInfo;
    CamOsTsem_t pstSemLock;
    struct CamOsListHead_t stChildrenList;
    MI_VIRTx2 v2Private;
    MI_PHY phyBaseAddress;
    MI_U32 u32BaseAlign;
};

typedef struct MI_SYS_CHUNK_Mgr_s MI_SYS_CHUNK_Mgr_t;

int MI_SYS_CHUNK_Init(MI_SYS_CHUNK_Mgr_t *pst_chunk_mgr, long unsigned int size);

void MI_SYS_CHUNK_DeInit(MI_SYS_CHUNK_Mgr_t *pst_chunk_mgr);

int MI_SYS_CHUNK_Alloc(MI_SYS_CHUNK_Mgr_t *pst_chunk_mgr, long unsigned int size_to_alloc, long unsigned int *offset_in_heap, const char *name, mi_sys_AllocInfo_t *pstAllocInfo);

void MI_SYS_CHUNK_Free(MI_SYS_CHUNK_Mgr_t *pst_chunk_mgr, long unsigned int offset_in_heap);

void MI_SYS_CHUNK_ExchangeBufinfo(MI_SYS_CHUNK_Mgr_t *pst_chunk_mgr, void *pUsrData);

#endif
