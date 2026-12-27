#ifndef _MI_SYS_PROC_H_
#define _MI_SYS_PROC_H_

typedef struct MI_SYS_IMPL_ModDev_s MI_SYS_IMPL_ModDev_t;
typedef struct MI_SYS_PROC_AllocatorItem_s MI_SYS_PROC_AllocatorItem_t;
typedef struct MI_SYS_PROC_CommonProcParam_s MI_SYS_PROC_CommonProcParam_t;
typedef struct MI_SYS_PROC_DRVItem_s MI_SYS_PROC_DRVItem_t;
struct CamOsListHead_t;

#include "cam_os_wrapper.h"
#include "cam_proc_wrapper.h"

typedef void (*DRV_PROC_READ_FN)(CamProcSeqFile_t *, void *);

typedef void (*DRV_PROC_WRITE_FN)(char *, int, void *);

struct MI_SYS_PROC_CommonProcParam_s
{
    DRV_PROC_READ_FN pfnReadProc;
    DRV_PROC_WRITE_FN pfnWriteProc;
};

typedef struct MI_SYS_PROC_CommonProcParam_s MI_SYS_PROC_CommonProcParam_t;

struct MI_SYS_PROC_DRVItem_s
{
    u8 au8EntryName[32];
    CamProcEntry_t *entry;
    DRV_PROC_READ_FN read;
    DRV_PROC_WRITE_FN write;
    MI_SYS_IMPL_ModDev_t *pstModDev;
    CamProcEntry_t *pstDirEntry;
    struct CamOsListHead_t stListInProc;
};

typedef struct MI_SYS_PROC_DRVItem_s MI_SYS_PROC_DRVItem_t;

typedef enum
{
    E_ALLOCATOR_PROC_MMA = 0,
    E_ALLOCATOR_PROC_ADAPTOR = 1,
    E_ALLOCATOR_PROC_META = 2,
    E_ALLOCATOR_PROC_MAX = 3,
} MI_SYS_PROC_AllocatorType_e;

struct MI_SYS_PROC_AllocatorItem_s
{
    u8 au8EntryName[32];
    void *pAllocatorPrivateData;
    struct CamOsListHead_t stListInProc;
    MI_SYS_PROC_AllocatorType_e eAllocatorProcType;
};

typedef struct MI_SYS_PROC_AllocatorItem_s MI_SYS_PROC_AllocatorItem_t;

#endif
