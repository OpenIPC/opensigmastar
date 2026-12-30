#ifndef _MHAL_CHIP_COMMON_VENC_DRV_JPE_SSTAR_V2_INC_DRV_JPE_DEV_H_
#define _MHAL_CHIP_COMMON_VENC_DRV_JPE_SSTAR_V2_INC_DRV_JPE_DEV_H_

#include "../../../../hal/i6b0/common/inc/mhve_def.h"
#include "../../../../hal/i6b0/jpe/sstar_v2/inc/hal_jpe_ios.h"
#include "cam_os_wrapper.h"
#include "drv_jpe_ctx.h"

typedef struct
{
    int32 (*Alloc)(void *, uchar *, uchar *, uint32, uint64 *);
    int32 (*Free)(void *, uint64);
    void *(*Map)(uint64, uint32, uchar);
    void (*Unmap)(void *);
    int32 (*Flush)(void *, uint32);
} JpeMMACB_t;

typedef struct
{
    uint32 uIsrCnt;
    uint32 uIsrDoneCnt;
    uint32 uIsrBufFullCnt;
    uint32 uIsrRingFullCnt;
} JpeDevIsrCnt_t;

typedef struct
{
    struct clk *pClock[6];
    int nClockIdx;
    int nClockRate;
    int nRefCount;
    unsigned int uIrqNum;
    unsigned int uClkEnabled;
    CamOsMutex_t m_mutex;
    CamOsMutex_t m_stream;
    JpeIosCB_t *pJpeIosCB;
    JpeCtx_t *pJpeCtx[16];
    int iState;
    int iDevUsers;
    JpeDevIsrCnt_t tIsrCnt;
    CamOsTimespec_t utilization_calc_end;
    CamOsTimespec_t encode_start_time;
    CamOsTimespec_t isr_end_time;
    long long unsigned int encode_total_ns;
} JpeDev_t;

int JpeDevRegister(JpeDev_t *pJpeDev, JpeCtx_t *pJpeCtx);

int JpeDevUnregister(JpeDev_t *pJpeDev, JpeCtx_t *pJpeCtx);

int JpeDevLockAndFire(JpeDev_t *pJpeDev, JpeCtx_t *pJpeCtx);

int JpeDevUnlockAfterEncDone(JpeDev_t *pJpeDev, JpeCtx_t *pJpeCtx);

codec_status_e JpeDevCheckIosStatus(JpeDev_t *pJpeDev, unsigned int uCtxId, JpeIosInfo_t *pIosInfo);

int JpeDevGetEngStatus(JpeDev_t *pJpeDev, codec_status_e *pStatus, unsigned int *phyInAddr, unsigned int *phyOutAddr, unsigned int *EncodeBufSize);

int JpeDevAddOutBuff(JpeDev_t *pJpeDev, unsigned int phyOutAddr, unsigned int PhyOutSize);

int JpeDevEncodeCancel(JpeDev_t *pJpeDev);

int JpeDevClkOn(JpeDev_t *pJpeDev, int bOn);

int JpeDevClkInit(JpeDev_t *pJpeDev, unsigned int uDevId, unsigned int clk_rate);

int JpeDevClkDeinit(JpeDev_t *pJpeDev);

int JpeDevGetResourceIrq(unsigned int uDevId, int *pIrq);

int jpe_dev_init(JpeDev_t *dev);

int jpe_dev_deinit(JpeDev_t *dev);

#endif
