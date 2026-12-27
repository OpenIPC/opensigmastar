#ifndef _MI_IPU_DEBUG_H_
#define _MI_IPU_DEBUG_H_


#include "cam_proc_wrapper.h"

typedef int (*procfs_show)(CamProcSeqFile_t *);

typedef int (*procfs_store)(const char *, int);

typedef struct
{
    procfs_show serial_mode_show;
    procfs_store serial_mode_store;
    procfs_show auto_reset_show;
    procfs_store auto_reset_store;
    procfs_show ipu_log_show;
    procfs_store ipu_log_store;
    procfs_show ipu_status_show;
    procfs_store ipu_status_store;
    procfs_show freq_show;
    procfs_store freq_store;
    procfs_show version_show;
    procfs_store version_store;
    procfs_show debug_show;
    procfs_store debug_store;
    procfs_show time_stat_show;
    procfs_store time_stat_store;
    procfs_show monitor_bus_clk_show;
    procfs_store monitor_bus_clk_store;
    procfs_show perf_timeout_show;
    procfs_store perf_timeout_store;
    procfs_show engine_timeout_show;
    procfs_store engine_timeout_store;
} MI_IPU_ProcFs_Callback_t;

#endif
