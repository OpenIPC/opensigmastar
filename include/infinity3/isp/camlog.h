#ifndef _CAMLOG_H_
#define _CAMLOG_H_

#include <stdio.h>
#include "drv_ms_isp_hal.h"
#include "MsTypes.h"

void init_isp_log();
void uninit_isp_log();
int property_get_int(char *, int);
int property_set_int(char *, int);
void init_global_info(isp_hal_handle_t *);
void update_global_info();
void uninit_global_info();
u64 get_global_fcount();
void print_kmsg(const char *);
extern FILE *g_log_fd;

#endif
