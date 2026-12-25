#ifndef _IMPL_DEBUG_MI_DEBUG_H_
#define _IMPL_DEBUG_MI_DEBUG_H_

#undef MI_PRINT_MATCH
#define MI_PRINT_MATCH IS_PRINT_MATCH_debug

#include "mi_common_datatype.h"
#include "../../interface/include/internal/kernel/mi_print.h"
#include "../../interface/include/sys/mi_sys_internal_rel.h"

#define DBG_CONT(fmt, args...) \
    MI_SYS_Proc_Print(4, 0, KERN_CONT KERN_DEBUG, NULL, fmt, IS_PRINT_MATCH_debug, "", "", "", ##args)

MI_BOOL IS_PRINT_MATCH_debug(int level, const char *file, const char *func);

typedef void (*MI_DEBUG_MoniterCbFunc_t)(void *);

MI_U32 MI_DEBUG_RegisterMoniter(MI_DEBUG_MoniterCbFunc_t pCb, void *pData, MI_U32 u32Msec);

MI_U32 MI_DEBUG_UnRegisterMoniter(MI_DEBUG_MoniterCbFunc_t pCb);

void MI_DEBUG_Sys_Init(void);

void MI_DEBUG_Sys_DeInit(void);

void MI_DEBUG_Sensor_Init(void);

void MI_DEBUG_Sensor_DeInit(void);

void MI_DEBUG_VIF_Init(void);

void MI_DEBUG_VIF_DeInit(void);

void MI_DEBUG_Rgn_Init(void);

void MI_DEBUG_Rgn_DeInit(void);

void MI_DEBUG_Venc_Init(void);

void MI_DEBUG_Venc_DeInit(void);

void MI_DEBUG_Ive_Init(void);

void MI_DEBUG_Ive_DeInit(void);

void MI_DEBUG_Ai_Init(void);

void MI_DEBUG_Ai_DeInit(void);

void MI_DEBUG_Ao_Init(void);

void MI_DEBUG_Ao_DeInit(void);

void MI_DEBUG_Scl_Init(void);

void MI_DEBUG_Scl_DeInit(void);

void MI_DEBUG_Isp_Init(void);

void MI_DEBUG_Isp_DeInit(void);

void MI_IPU_Debug_Init(void);

void MI_IPU_Debug_DeInit(void);

#define DBG_BANNER_WIDTH(handle, width, fill, fmt, ...)                                          \
    do                                                                                           \
    {                                                                                            \
        char szBanner_[(width) + 2];                                                             \
        MI_S32 s32Len_;                                                                          \
                                                                                                 \
        CamOsMemset(szBanner_, fill, width);                                                     \
        s32Len_ = CamOsSnprintf(szBanner_, width, fmt, ##__VA_ARGS__);                           \
        if (s32Len_ > 0 && s32Len_ < (width))                                                    \
        {                                                                                        \
            szBanner_[s32Len_] = fill;                                                           \
            szBanner_[s32Len_ + ((width)-s32Len_) / 2] = 0;                                      \
            (handle).OnPrintOut(handle, "\n%s%s\n", &szBanner_[s32Len_], szBanner_);             \
        }                                                                                        \
    } while (0)

#define DBG_BANNER(handle, fill, fmt, ...) DBG_BANNER_WIDTH(handle, 98, fill, fmt, ##__VA_ARGS__)

MI_S32 MI_SYS_Proc_Debug_Register(MI_ModuleId_e eModuleId, mi_sys_ModuleDevProcfsOps_t *pRegFunc, void ***pModParam);

void MI_SYS_Proc_Debug_UnRegister(MI_ModuleId_e eModuleId);

MI_S32 MI_SYS_Proc_Debug_WriteFile(MI_U8 *pu8Name, MI_U8 *pu8Buf, MI_U32 u32Len, MI_U32 u32Offset);

void MI_SYS_Proc_Debug_Init(void);

void MI_SYS_Proc_Debug_Deinit(void);

int mi_debug_init(void);

void mi_debug_exit(void);

#endif
