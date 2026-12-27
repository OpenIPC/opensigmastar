#ifndef _MI_SYS_INIT_H_
#define _MI_SYS_INIT_H_

#include "cam_os_wrapper.h"
#include "mi_common.h"
#include "mi_sys.h"

void    MI_SYS_SetFreezable(void);
MI_S32  MI_SYS_TryToFreeze(void);
MI_S32  MI_SYS_IMPL_InitPmNotify(void);
MI_S32  MI_SYS_IMPL_DeInitPmNotify(void);
MI_U32  MI_SYS_FreeReservedArea(ss_phys_addr_t start, ss_phys_addr_t end, int poison, const char *s);
void *  MI_SYS_Buf_GetCurUserMapCtx(void);
void    MI_SYS_ShowAllTask(void);
MI_BOOL MI_SYS_Vma_Is_Va_Invalid(void *va, MI_U32 u32Size);
MI_BOOL MI_SYS_Is_KernVa_Invalid(void *va, MI_U32 u32Size);
MI_BOOL MI_SYS_Pass_IsUnmapVmallocAddr(void *pVirtAddr);
void *  MI_SYS_FileGet(MI_S32 s32Fd);
void *  MI_SYS_FilePrivGet(void *filp);
void    MI_SYS_FilePut(void *filp);

#endif
