#ifndef _CHIP_COMMON_VENC_DRV_JPE_SSTAR_V2_INC_DRV_JPE_CTX_H_
#define _CHIP_COMMON_VENC_DRV_JPE_SSTAR_V2_INC_DRV_JPE_CTX_H_

#include "../../../../hal/i6e/common/inc/mhve_def.h"
#include "../../../../hal/i6e/jpe/sstar_v2/inc/hal_jpe_ios.h"
#include "../../../../hal/i6e/jpe/sstar_v2/inc/hal_jpe_ops.h"
#include "cam_os_wrapper.h"
#include <linux/types.h>

typedef struct
{
    CamOsTimespec_t rc_calc_start;
    uint64 total_byte;
    uint64 total_frame;
    uint32 kbps;
    uint32 fps_x100;
    uint64 total_time;
    uint32 av_time_ms;
    uint64 total_fire_time;
    uint32 av_fire_time_ms;
    uint64 total_isr_time;
    uint32 av_isr_time_ms;
    uint64 total_isr_done_time;
    uint32 av_isr_done_time_ms;
    uint64 total_done_time;
    uint32 av_done_time_ms;
    uint32 av_done_start_time_ms;
} JpeCtxRC_t;

typedef struct
{
    uint32 uInQueueFrames;
    uint32 uFireIn;
    uint32 uFireOut;
    uint32 uDoneIn;
    uint32 uDoneOut;
    uint32 uCancelIn;
    uint32 uCancelOut;
} JpeCtxInfoCnt_t;

typedef struct
{
    void (*pRelease)(void *);
    void *pJpeDev;
    void *pJpeOpsCB;
    int user_mode;
    int iIndex;
    uint32 uHisMbPosX;
    uint32 uHisMbPosY;
    CamOsMutex_t m_mutex;
    JpeBitstreamInfo_t tJpeBitStrmInfo;
    JpeCtxRC_t tRCStates[5];
    JpeCtxInfoCnt_t tInfoCnt;
    bool imi_commom_buf_check;
} JpeCtx_t;

int JpeCtxSetCfg(JpeCtx_t *pJpeCtx, JpeCfg *pJpeSetCfg);

int JpeCtxGetCfg(JpeCtx_t *pJpeCtx, JpeCfg *pJpeGetCfg);

int JpeCtxEncFireAndReturn(JpeCtx_t *pJpeCtx);

int JpeCtxEncPostProc(JpeCtx_t *pJpeCtx, JpeBitstreamInfo_t *pStreamInfo);

JpeCtx_t *JpeCtxAcquire(void *pJpeDevHandle);

int JpeCtxStreamOn(JpeCtx_t *pJpeCtxIn, int on);

codec_status_e JpeCtxCheckInstanceStatus(JpeCtx_t *pJpeCtx);

#endif
