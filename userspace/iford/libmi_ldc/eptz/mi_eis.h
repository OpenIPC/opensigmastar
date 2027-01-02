#ifndef _MI_EIS_H_
#define _MI_EIS_H_

#include "mi_eptz_linux.h"

int mi_eis_status_check(void *pdata, int is_handle);

int mi_eis_get_buffer_info(mi_eptz_para *ptconfig_para);

EPTZ_DEV_HANDLE mi_eis_runtime_init(void *pWorkingBuffer, int working_buf_len, mi_eptz_para *ptconfig_para);

int mi_eis_runtime_bin_size(EPTZ_DEV_HANDLE eptz_handle, mi_eptz_para *ptconfig_para, int *pbin_size);

int mi_eis_runtime_bin_gen(EPTZ_DEV_HANDLE eptz_handle, void **ppbin_buf, int *pbin_size);

int mi_panini_runtime_map_gen(EPTZ_DEV_HANDLE eptz_handle, mi_eptz_para *ptconfig_para, void **ppbin_buf, int *pbin_size);

int mi_get_eis_map_boundary(EPTZ_DEV_HANDLE eptz_handle, boundary_info *ptboundary);

#endif
