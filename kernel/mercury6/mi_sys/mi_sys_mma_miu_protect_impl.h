#ifndef _MI_SYS_MMA_MIU_PROTECT_IMPL_H_
#define _MI_SYS_MMA_MIU_PROTECT_IMPL_H_

#include <linux/seq_file.h>
#include <linux/types.h>

int deleteKRange(long long unsigned int start_cpu_bus_pa, long unsigned int length);

int addKRange(long long unsigned int start_cpu_bus_pa, long unsigned int length);

extern short unsigned int *g_kernelProtectClientId;

void init_glob_miu_kranges(void);

int exit_glob_miu_kranges(void);

int mi_sys_ResumeMiuProtect(void);

int mi_sys_GetIdleBlockIndx(int miu_index, bool bNeedMmuBlock);

bool mi_sys_SetAccessFromVpaOnly(int miu_block_id, long unsigned int start, long unsigned int end, int flag);

void dump_miu_and_lx_info(struct seq_file *m);

int mi_sys_SetMiuProtect(unsigned char miu_number, unsigned char miu_block_id, char *pu8ProtectId, long unsigned int start, long unsigned int end, int flag);

int mi_sys_setMiuProtectMMa(MI_U8 *pu8MmaHeapName, MI_U32 *au32ClientId, MI_U32 u32ClientIdNum, int flag);

#endif
