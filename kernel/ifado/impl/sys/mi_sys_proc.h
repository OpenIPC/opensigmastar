#ifndef _MI_SYS_PROC_H_
#define _MI_SYS_PROC_H_

#include "../../interface/include/sys/mi_sys_impl.h"
#include "cam_os_wrapper.h"
#include "cam_proc_wrapper.h"
#include "mi_common_datatype.h"

struct CamOsListHead_t;

typedef void (*DRV_PROC_READ_FN)(CamProcSeqFile_t *, void *);

typedef void (*DRV_PROC_WRITE_FN)(char *, int, void *);

struct COMMON_PROC_PARAM_t
{
    DRV_PROC_READ_FN pfnReadProc;
    DRV_PROC_WRITE_FN pfnWriteProc;
};

typedef struct COMMON_PROC_PARAM_t COMMON_PROC_PARAM_S;

struct tagPROCEX
{
    DRV_PROC_READ_FN fnRead;
    DRV_PROC_WRITE_FN fnWrite;
};

typedef struct tagPROCEX DRV_PROC_EX_S;

struct struCMPI_PROC_ITEM
{
    u8 entry_name[32];
    CamProcEntry_t *entry;
    DRV_PROC_READ_FN read;
    DRV_PROC_WRITE_FN write;
    MI_SYS_ModDev_t *pstModDev;
    CamProcEntry_t *dir_entry;
    struct CamOsListHead_t list_in_proc;
};

typedef struct struCMPI_PROC_ITEM DRV_PROC_ITEM_S;

typedef enum
{
    E_ALLOCATOR_PROC_MMA = 0,
    E_ALLOCATOR_PROC_ADAPTOR = 1,
    E_ALLOCATOR_PROC_META = 2,
    E_ALLOCATOR_PROC_MAX = 3,
} ALLOCATOR_PROC_TYPE;

struct struALLOCATOR_PROC_ITEM
{
    u8 entry_name[32];
    void *allocator_private_data;
    struct CamOsListHead_t list_in_proc;
    ALLOCATOR_PROC_TYPE eAllocatorProcType;
};

typedef struct struALLOCATOR_PROC_ITEM ALLOCATOR_PROC_ITEM_S;

MI_S32 MI_SYS_Proc_DrvInit(void);

void MI_SYS_Proc_DrvExit(void);

MI_S32 MI_SYS_Proc_AllocatorCreate(MI_U8 *allocator_proc_name, void *allocator_private_data, ALLOCATOR_PROC_TYPE eType);

void MI_SYS_Proc_AllocatorRemove(MI_U8 *allocator_proc_name);

void MI_SYS_Proc_DebugRegister(void);

void MI_SYS_Proc_DebugUnRegister(void);

MI_U32 MI_SYS_Proc_GetModuleOpsDelay(MI_ModuleId_e eModuleId, MI_U8 u8DevId);

void MI_SYS_Proc_DevCommonReg(MI_SYS_ModDev_t *pstModDev, void *pModuleParam, CamProcEntry_t *proc_dir_entry);

void MI_SYS_Proc_DevCommonUnReg(MI_SYS_ModDev_t *pstModDev);

#endif
