#ifndef _IMPL_SYS_MI_SYS_PROC_DEV_H_
#define _IMPL_SYS_MI_SYS_PROC_DEV_H_

#include "../../interface/include/sys/mi_sys_impl.h"
#include "../../interface/include/sys/mi_sys_internal.h"
#include "../../interface/include/sys/mi_sys_internal_rel.h"
#include "cam_proc_wrapper.h"
#include "mi_common_datatype.h"
#include <linux/types.h>

typedef void (*DRV_PROC_READ_FN)(CamProcSeqFile_t *, void *);

typedef void (*DRV_PROC_WRITE_FN)(char *, int, void *);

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
    mi_sys_ModuleDevProcfsOps_t Ops;
    MI_SYS_ModDev_t *pstModDev;
    CamProcEntry_t *dir_entry;
};

typedef struct struCMPI_PROC_ITEM DRV_PROC_ITEM_S;

struct tagCOMMON_PROC_PARAM_S
{
    DRV_PROC_READ_FN pfnReadProc;
    DRV_PROC_WRITE_FN pfnWriteProc;
};

typedef struct tagCOMMON_PROC_PARAM_S COMMON_PROC_PARAM_S;

struct struALLOCATOR_PROC_ITEM
{
    u8 entry_name[32];
    CamProcEntry_t *entry;
    DRV_PROC_READ_FN read;
    DRV_PROC_WRITE_FN write;
    mi_sys_AllocatorProcfsOps_t Ops;
    void *allocator_private_data;
};

typedef struct struALLOCATOR_PROC_ITEM ALLOCATOR_PROC_ITEM_S;

MI_S32 MI_SYS_Proc_DevOnPrintOutSeqWrite(MI_SYS_DEBUG_HANDLE_t handle, char *data, ...);

void MI_SYS_Proc_DevCommonReg(MI_SYS_ModDev_t *pstModDev, mi_sys_ModuleDevProcfsOps_t *pstModuleProcfsOps, CamProcEntry_t *proc_dir_entry);

void MI_SYS_Proc_DevCommonUnReg(MI_SYS_ModDev_t *pstModDev);

#endif
