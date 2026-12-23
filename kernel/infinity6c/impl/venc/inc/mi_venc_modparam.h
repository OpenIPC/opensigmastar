#ifndef _IMPL_VENC_INC_MI_VENC_MODPARAM_H_
#define _IMPL_VENC_INC_MI_VENC_MODPARAM_H_

#include <linux/types.h>

struct MI_VENC_ModuleParam_s
{
    int reencode_dqf;
    int reencode_dqp;
    int reencode_max_cnt;
    int discard_dqf;
    int discard_dqp;
    int discard_max_cnt;
    int frm_lost_win;
    char mock_in[64];
    char mock_out[64];
    bool use_anti_tamper;
    bool h264_height_16x;
    int use_ring_ref;
    int max_h26x_width;
    int max_h26x_height;
    int max_jpe_width;
    int max_jpe_height;
    int max_h26x_task;
    int max_jpe_task;
    char fw_path[128];
    bool mi_timeout_reset;
    bool jpeg_timeout_reset;
    int max_ring_pool_size;
    int thread_priority;
    int jpeg_thread_priority;
    bool enable_mem_cmdq;
    int compress_mode;
    int max_chn_num;
};

typedef struct MI_VENC_ModuleParam_s MI_VENC_ModuleParam_t;

extern MI_VENC_ModuleParam_t g_stMiVencModParam;

#endif
