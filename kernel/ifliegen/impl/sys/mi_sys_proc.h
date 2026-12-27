#ifndef _MI_SYS_PROC_H_
#define _MI_SYS_PROC_H_

typedef struct MI_SYS_IMPL_ModDev_s MI_SYS_IMPL_ModDev_t;
typedef struct MI_SYS_PROC_AllocatorItem_s MI_SYS_PROC_AllocatorItem_t;
typedef struct MI_SYS_PROC_CommonProcParam_s MI_SYS_PROC_CommonProcParam_t;
typedef struct MI_SYS_PROC_DRVItem_s MI_SYS_PROC_DRVItem_t;
typedef struct MI_SYS_PROC_TagProcEx_s MI_SYS_PROC_TagProcEx_t;
struct CamOsListHead_t;

#include "cam_os_wrapper.h"
#include "cam_proc_wrapper.h"
#include "mi_common_datatype.h"

typedef void (*DRV_PROC_READ_FN)(CamProcSeqFile_t *, void *);

typedef void (*DRV_PROC_WRITE_FN)(char *, int, void *);

struct MI_SYS_PROC_CommonProcParam_s
{
    DRV_PROC_READ_FN pfnReadProc;
    DRV_PROC_WRITE_FN pfnWriteProc;
};

typedef struct MI_SYS_PROC_CommonProcParam_s MI_SYS_PROC_CommonProcParam_t;

struct MI_SYS_PROC_TagProcEx_s
{
    DRV_PROC_READ_FN fnRead;
    DRV_PROC_WRITE_FN fnWrite;
};

typedef struct MI_SYS_PROC_TagProcEx_s MI_SYS_PROC_TagProcEx_t;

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

MI_S32 MI_SYS_PROC_DrvInit(void);

void MI_SYS_PROC_DrvExit(void);

MI_S32 MI_SYS_PROC_AllocatorCreate(MI_U8 *allocator_proc_name, void *allocator_private_data, MI_SYS_PROC_AllocatorType_e eType);

void MI_SYS_PROC_AllocatorDestroy(MI_U8 *allocator_proc_name);

void MI_SYS_PROC_DebugRegister(void);

void MI_SYS_PROC_DebugUnRegister(void);

MI_U32 MI_SYS_PROC_GetModuleOpsDelay(MI_ModuleId_e eModuleId, MI_U8 u8DevId);

void MI_SYS_PROC_DevCommonReg(MI_SYS_IMPL_ModDev_t *pstModDev, void *pModuleParam, CamProcEntry_t *proc_dir_entry);

void MI_SYS_PROC_DevCommonUnReg(MI_SYS_IMPL_ModDev_t *pstModDev);

#endif
