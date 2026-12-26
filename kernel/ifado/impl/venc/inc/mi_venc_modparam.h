#ifndef _IMPL_VENC_INC_MI_VENC_MODPARAM_H_
#define _IMPL_VENC_INC_MI_VENC_MODPARAM_H_

#include "mi_common_datatype.h"

struct MI_VENC_ModuleParam_s
{
    int reencode_dqf;
    int reencode_dqp;
    int reencode_max_cnt;
    int discard_dqf;
    int discard_dqp;
    int discard_max_cnt;
    int frm_lost_win;
    int use_ring_ref;
    int max_jpe_task;
    MI_BOOL mi_timeout_reset;
    MI_BOOL jpeg_timeout_reset;
    int h26x_thread_priority;
    int jpe_thread_priority;
    int max_chn_num;
    int s32JpeHandShakeBlockEn;
    int s32VenHandShakeBlockEn;
    int s32PreloadChnFlag;
    unsigned int u32Chn0PreloadBufSize;
    unsigned int u32Chn1PreloadBufSize;
    unsigned int u32Chn2PreloadBufSize;
    int s32JpePreloadChnFlag;
    unsigned int u32JpeChn0PreloadBufSize;
    unsigned int u32JpeChn1PreloadBufSize;
    unsigned int u32JpeChn2PreloadBufSize;
    unsigned int u32VenClk;
    unsigned int u32VenRiscClk;
    unsigned int u32JpeClk;
    unsigned int u32YBuffRatio;
    unsigned int u32UvBuffRatio;
    MI_BOOL use_bind_frc;
    MI_BOOL h26x_strict_task_seq;
    unsigned int u32H26xThreadRunTime;
    unsigned int u32H26xThreadDeadLine;
};

typedef struct MI_VENC_ModuleParam_s MI_VENC_ModuleParam_t;

extern MI_VENC_ModuleParam_t g_stMiVencModParam;

void MI_VENC_MODPARAM_Init(void);

void *MI_VENC_MODPARAM_GetHandle(void);

#endif
