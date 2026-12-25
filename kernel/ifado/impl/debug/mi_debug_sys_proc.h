#ifndef _IMPL_DEBUG_MI_DEBUG_SYS_PROC_H_
#define _IMPL_DEBUG_MI_DEBUG_SYS_PROC_H_

#include "../../interface/include/sys/mi_sys_impl.h"
#include "../sys/mi_sys_common_param.h"

#define DBG_OUT(fmt, args...) handle.OnPrintOut(handle, fmt, ##args)

#define DBG_NAME(table, value) MI_SYS_Proc_Name(table, sizeof(table) / sizeof(table[0]), value)

#define DBG_STAGE(stage) (stage).u64Cnt, (stage).u64MaxIntervalEnterTime[0], (stage).u64MinIntervalEnterTime[0]

extern MI_SYS_ModRefDbgParam_t *g_pstSysModRefDbgParam;

void MI_SYS_Proc_Debug_Init(void);

void MI_SYS_Proc_Debug_Deinit(void);

void MI_SYS_Proc_DevDumpTitle(MI_SYS_DEBUG_HANDLE_t handle, const char *fmt, ...);

const char *MI_SYS_Proc_Name(const char *const *apszName, MI_U32 u32Count, MI_U32 u32Value);

const char *MI_SYS_Proc_BayerName(MI_U32 eBayer);

const char *MI_SYS_Proc_PrecisionName(MI_U32 ePrecision);

const char *MI_SYS_Proc_PixelName(MI_U32 ePixel, char *pszBuf, MI_U32 u32Size);

const char *MI_SYS_Proc_BindName(MI_U32 u32BindMode);

MI_S32 MI_SYS_Proc_DevOnPrintOutVprintk(MI_SYS_DEBUG_HANDLE_t handle, char *fmt, ...);

MI_S32 MI_SYS_Proc_DevDumpDevCommonInfo(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData);

MI_S32 MI_SYS_Proc_DevDumpChnCommonInfo(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData);

MI_S32 MI_SYS_Proc_DevDumpInputportCommonInfo(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData);

MI_S32 MI_SYS_Proc_DevDumpOutputportCommonInfo(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData);

MI_S32 MI_SYS_Cmd_DumpAllModuleInfo(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData);

void MI_SYS_Chunk_DumpMgr(MI_SYS_DEBUG_HANDLE_t handle, MI_SYS_Chunk_Mgr_t *pstChunkMgr, MI_SYS_Mma_Allocator_t *pstParent);

MI_S32 MI_SYS_Mma_AllocatorProcDumpAttr(MI_SYS_DEBUG_HANDLE_t handle, void *pPrivate);

#endif
