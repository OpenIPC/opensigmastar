#ifndef _IMPL_SYS_MI_SYS_MPROTECT_H_
#define _IMPL_SYS_MI_SYS_MPROTECT_H_

#include "mi_common_datatype.h"
#include <linux/types.h>

int MI_SYS_Mprotect_DeleteKRange(long long unsigned int start_cpu_bus_pa, long unsigned int length);

int MI_SYS_Mprotect_AddKRange(long long unsigned int start_cpu_bus_pa, long unsigned int length);

extern short unsigned int *gp_kernelProtectClientId;

void MI_SYS_Mprotect_InitGlobMiuKranges(void);

int MI_SYS_Mprotect_ExitGlobMiuKranges(void);

int MI_SYS_Mprotect_ResumeMiuProtect(void);

MI_S32 MI_SYS_Mprotect_SetMiuProtect(unsigned char miu_number, unsigned char miu_block_id, char *pu8ProtectId, long long unsigned int start, long long unsigned int end, int flag);

MI_S32 MI_SYS_Mprotect_setMiuProtectMMa(MI_U8 *pu8MmaHeapName, MI_U32 *au32ClientId, MI_U32 u32ClientIdNum, int flag);

int MI_SYS_Mprotect_GetIdleBlockIndx(int miu_index, bool bNeedMmuBlock);

bool MI_SYS_Mprotect_SetAccessFromVpaOnly(int miu_block_id, long long unsigned int start, long long unsigned int end, int flag);

#endif
