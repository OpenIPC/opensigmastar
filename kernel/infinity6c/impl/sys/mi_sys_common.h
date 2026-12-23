#ifndef _IMPL_SYS_MI_SYS_COMMON_H_
#define _IMPL_SYS_MI_SYS_COMMON_H_

#include "../../interface/include/internal/kernel/mi_print.h"
#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "../../interface/include/sys/mi_sys_internal.h"
#include "../../interface/include/sys/mi_sys_internal_rel.h"
#include "cam_proc_wrapper.h"

#define __MI_SYS_MAGIC_NUM__            0x4d535953
#define __MI_SYS_DEVCHN_MAGIC_NUM__     0x4d43484e
#define __MI_SYS_CHNPASS_MAGIC_NUM__    0x4d434153
#define __MI_SYS_DEVPASS_MAGIC_NUM__    0x4d504153
#define __MI_SYS_OUTPORT_MAGIC_NUM__    0x4d4f5554
#define __MI_SYS_INPUTPORT_MAGIC_NUM__  0x4d5f494e
#define __MI_SYS_BUF_REF_MAGIC_NUM__    0x42554652
#define __MI_SYS_ALLOCATOR_MAGIC_NUM__  0x4d414c43
#define __MI_SYS_CMDQ_MAGIC_NUM__       0x434d4451

extern struct CamOsListHead_t g_miSysGlobalDevList;
extern CamOsTsem_t            g_miSysGlobalDevListSemlock;
extern MI_SYS_DRV_HANDLE      gp_hSysDrv;

void   generic_allocation_on_ref(struct MI_SYS_BufferAllocation_s *pstBufAllocation);
void   generic_allocation_on_unref(struct MI_SYS_BufferAllocation_s *pstBufAllocation);
MI_S32 generic_allocator_on_ref(struct mi_sys_Allocator_s *pstAllocator);
MI_S32 generic_allocator_on_unref(struct mi_sys_Allocator_s *pstAllocator);

MI_BOOL IS_PRINT_MATCH_sys(int level, const char *file, const char *func);

#define MI_SYS_PRINT(level, logv, color, line, fmt, args...) \
    MI_SYS_Proc_Print(level, logv, "", color, fmt, IS_PRINT_MATCH_sys, "", "", line, ##args)

#define DBG_ERR(line, fmt, args...)      MI_SYS_PRINT(1, 1, ASCII_COLOR_RED, line, fmt, ##args)
#define DBG_WRN(line, fmt, args...)      MI_SYS_PRINT(2, 2, ASCII_COLOR_YELLOW, line, fmt, ##args)
#define DBG_ENTER(line, fmt, args...)    MI_SYS_PRINT(3, 8, ASCII_COLOR_BLUE, line, fmt, ##args)
#define DBG_EXIT_OK(line, fmt, args...)  MI_SYS_PRINT(3, 9, ASCII_COLOR_BLUE, line, fmt, ##args)
#define DBG_EXIT_ERR(line, fmt, args...) MI_SYS_PRINT(1, 10, ASCII_COLOR_RED, line, fmt, ##args)

#define MI_SYS_BUG_ON(line, exp)                    \
    do                                              \
    {                                               \
        if (exp)                                    \
        {                                           \
            CamOsPrintf("[%d] BUGON!\n", (int)line); \
            BUG();                                  \
        }                                           \
    } while (0)

#define MI_SYS_BUG(line) MI_SYS_BUG_ON(line, 1)

#define MI_SYS_FILL_LINE_NUM(line, ptr, size)                          \
    do                                                                 \
    {                                                                  \
        int cur_size = size;                                           \
        long unsigned int *local_ptr = (long unsigned int *)(ptr);     \
        while (cur_size > 0)                                           \
        {                                                              \
            *local_ptr++ = line;                                       \
            cur_size -= sizeof(*local_ptr);                            \
        }                                                              \
    } while (0)

extern MI_U16 g_u16PageMode;

#define MI_SYS_MMU_BASE_ADDR 0x40000000
#define MI_SYS_MMU_PAGE_SIZE (0x8000 << g_u16PageMode)

CamProcEntry_t *       MI_DEVICE_GetProcModuleDir(void);
inline CamProcEntry_t *MI_DEVICE_GetSelfDir_sys(void);
void                   MI_SYS_Chunk_StatMemoryUsage(CamProcSeqFile_t *m, void *pData);
MI_BOOL                MI_SYS_Mprotect_IsEnableMiuProtect(void);
void                   MI_SYS_Mprotect_KprotectStatus(CamProcSeqFile_t *m, void *pData);
void                   MI_SYS_Mprotect_MiuProtectWrite(char *pBuf, int nLen, void *pData);
MI_S32                 MI_SYS_Proc_DevOnPrintOutVprintk(MI_SYS_DEBUG_HANDLE_t handle, char *data, ...);
MI_S32 MI_SYS_Cmd_DumpAllModuleInfo(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *private);
MI_S32 MI_SYS_Chunk_ReCountMemPeak(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
MI_S32 MI_SYS_Cmd_ProcShowThreads(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
MI_S32 MI_SYS_Cmd_SetOuputPortDepth(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
MI_S32 MI_SYS_Cmd_SetModuleDevWorkThreadPriority(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
MI_S32 MI_SYS_Cmd_DebugMmu(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
MI_S32 MI_SYS_Cmd_EnablePrintBacktrace(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
MI_S32 MI_SYS_Cmd_ShowPrivMmaChunk(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
MI_S32 MI_SYS_Cmd_SetDevWorkThreadAffinityByPid(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
MI_S32 MI_SYS_Cmd_MprotectSetBugon(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
MI_S32 MI_SYS_Cmd_SetMaxEnqueueTasks(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
MI_S32 MI_SYS_Cmd_FrameRateEnableFrc(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
MI_S32 MI_SYS_Cmd_SramInfo(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);

#endif
