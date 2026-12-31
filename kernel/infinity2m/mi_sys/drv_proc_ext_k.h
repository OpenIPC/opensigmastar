#ifndef _DRV_PROC_EXT_K_H_
#define _DRV_PROC_EXT_K_H_

#include <asm-generic/int-ll64.h>
#include <linux/fs.h>
#include <linux/seq_file.h>
#include <linux/types.h>
#include <linux/workqueue.h>
#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_impl.h"
#include "mi_sys_internal.h"

struct seq_file;
struct file;
struct proc_dir_entry;
struct CamOsListHead_t;
struct delayed_work;

typedef MI_S32 (*DRV_PROC_READ_FN)(struct seq_file *, void *);

typedef MI_S32 (*DRV_PROC_WRITE_FN)(struct file *, const char *, size_t, loff_t *);

struct tagPROCEX
{
    DRV_PROC_READ_FN fnRead;
    DRV_PROC_WRITE_FN fnWrite;
};

typedef struct tagPROCEX DRV_PROC_EX_S;

struct struCMPI_PROC_ITEM
{
    u8 entry_name[32];
    struct proc_dir_entry *entry;
    struct CamOsListHead_t stCmdListHead;
    DRV_PROC_READ_FN read;
    DRV_PROC_WRITE_FN write;
    mi_sys_ModuleDevProcfsOps_t Ops;
    MI_SYS_ModDev_t *pstModDev;
    struct proc_dir_entry *dir_entry;
};

typedef struct struCMPI_PROC_ITEM DRV_PROC_ITEM_S;

struct DRV_PROC_EXEC_CMD_s
{
    MI_U8 *pu8CmdName;
    MI_S32 (*fpExecCmd)(MI_SYS_DEBUG_HANDLE_t, MI_U32, MI_U8, MI_U8 **, void *);
    MI_U8 u8MaxPara;
};

typedef struct DRV_PROC_EXEC_CMD_s DRV_PROC_EXEC_CMD_t;

typedef enum
{
    E_MI_MODULE_DUMP_BUFFER_INVALID = 0,
    E_MI_MODULE_DUMP_BUFFER_START = 1,
    E_MI_MODULE_DUMP_BUFFER_END = 2,
    E_MI_MODULE_DUMP_BUFFER_STATE_MAX = 3,
} MI_DUMP_BUFFER_START_STOP_FLAG;

typedef enum
{
    E_MI_MODULE_DUMP_BUFFER_Queue_UsrInject = 1,
    E_MI_MODULE_DUMP_BUFFER_Queue_BindInput = 2,
    E_MI_MODULE_DUMP_BUFFER_Queue_GetFifo = 3,
    E_MI_MODULE_DUMP_BUFFER_Queue_TYPE_MAX = 4,
} MI_DUMP_BUFFER_Queue_TYPE;

typedef enum
{
    E_MI_MODULE_DUMP_BUFFER_INPUT_PORT = 1,
    E_MI_MODULE_DUMP_BUFFER_OUTPUT_PORT = 2,
    E_MI_MODULE_DUMP_BUFFER_PORT_TYPE_MAX = 3,
} MI_DUMP_BUFFER_PORT_TYPE;

struct queue_dump_buf_cmd_info
{
    struct CamOsListHead_t pos;
    struct delayed_work queue_dump_buf_data_wq;
    int idr_num;
    bool force_stop;
    MI_SYS_ModDev_t *pstModDev;
    char module_name[32];
    MI_U32 u32DevId;
    MI_U32 u32ChnId;
    MI_DUMP_BUFFER_PORT_TYPE port_type;
    MI_U32 port_id;
    MI_DUMP_BUFFER_Queue_TYPE Queue_name;
    char path[256];
    MI_S32 bufnum;
    MI_S32 time;
    MI_DUMP_BUFFER_START_STOP_FLAG start_end;
    void *private;
};

typedef void (*PROC_RemoveDev_Fun)(char *);

typedef DRV_PROC_ITEM_S *(*PROC_AddDev_Fun)(char *, DRV_PROC_EX_S *, mi_sys_ModuleDevProcfsOps_t *, struct proc_dir_entry *);

typedef void (*PROC_AddCommand_Fun)(MI_U8 *, MI_U8, MI_S32 (*)(MI_SYS_DEBUG_HANDLE_t, MI_U32, MI_U8, MI_U8 **, void *), MI_U8 *);

typedef void (*PROC_ClearCommand_Fun)(MI_U8 *);

typedef void (*PROC_FindCommand_Fun)(MI_U8 *, MI_U8 *, DRV_PROC_EXEC_CMD_t *);

struct struCDev_Proc_IntfParam
{
    PROC_AddDev_Fun addDevfun;
    PROC_RemoveDev_Fun rmvDevfun;
    PROC_AddCommand_Fun addDevCmdfun;
    PROC_ClearCommand_Fun clearDevCmdfun;
    PROC_FindCommand_Fun findDevCmdfun;
};

typedef struct struCDev_Proc_IntfParam DRV_PROC_INTFPARAM;

struct tagCOMMON_PROC_PARAM_S
{
    DRV_PROC_READ_FN pfnReadProc;
    DRV_PROC_WRITE_FN pfnWriteProc;
};

typedef struct tagCOMMON_PROC_PARAM_S COMMON_PROC_PARAM_S;

struct struALLOCATOR_PROC_ITEM
{
    u8 entry_name[32];
    struct proc_dir_entry *entry;
    DRV_PROC_READ_FN read;
    DRV_PROC_WRITE_FN write;
    mi_sys_AllocatorProcfsOps_t Ops;
    void *allocator_private_data;
};

typedef struct struALLOCATOR_PROC_ITEM ALLOCATOR_PROC_ITEM_S;

MI_S32 _MI_SYS_IMPL_Drv_Proc_RegisterParam(DRV_PROC_INTFPARAM *param);

void _MI_SYS_IMPL_Drv_Proc_UnRegisterParam(void);

void _MI_SYS_IMPL_Common_RegProc(MI_SYS_ModDev_t *pstModDev, mi_sys_ModuleDevProcfsOps_t *pstModuleProcfsOps, struct proc_dir_entry *proc_dir_entry);

void _MI_SYS_IMPL_Common_UnRegProc(MI_SYS_ModDev_t *pstModDev);

void _MI_SYS_IMPL_CommonRegCmd(MI_U8 *u8Cmd, MI_U8 u8MaxPara, MI_S32 (*fpExecCmd)(MI_SYS_DEBUG_HANDLE_t, MI_U32, MI_U8, MI_U8 **, void *), MI_SYS_ModDev_t *pstModDev);

void _MI_SYS_IMPL_CommonClearCmd(MI_SYS_ModDev_t *pstModDev);

#endif
