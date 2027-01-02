#ifndef _MI_SYS_MMA_MIU_PROTECT_IMPL_H_
#define _MI_SYS_MMA_MIU_PROTECT_IMPL_H_

#include <linux/seq_file.h>

struct seq_file;

int deleteKRange(long long unsigned int start_cpu_bus_pa, long unsigned int length);

int addKRange(long long unsigned int start_cpu_bus_pa, long unsigned int length);

extern short unsigned int *g_kernel_protect_client_id;

void init_glob_miu_kranges(void);
void exit_glob_miu_kranges(void);

void dump_miu_and_lx_info(struct seq_file *m);

#endif
