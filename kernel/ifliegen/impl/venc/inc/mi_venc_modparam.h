#ifndef _MI_VENC_MODPARAM_H_
#define _MI_VENC_MODPARAM_H_

typedef struct MI_VENC_MODPARAM_Param_s MI_VENC_MODPARAM_Param_t;

#include "mi_common_datatype.h"

struct MI_VENC_MODPARAM_Param_s
{
    int reencode_dqf;
    int reencode_dqp;
    int reencode_max_cnt;
    int discard_dqf;
    int discard_dqp;
    int discard_max_cnt;
    int use_ring_ref;
    int max_jpe_task;
    MI_BOOL mi_timeout_reset;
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
    MI_BOOL fixed_realtime_fps;
    unsigned int u32JpeIfbcChnBitMask;
    int s32VenWatchdogMode;
};

typedef struct MI_VENC_MODPARAM_Param_s MI_VENC_MODPARAM_Param_t;

extern MI_VENC_MODPARAM_Param_t g_stMiVencModParam;

void MI_VENC_MODPARAM_Init(void);

void *MI_VENC_MODPARAM_GetHandle(void);

#endif
