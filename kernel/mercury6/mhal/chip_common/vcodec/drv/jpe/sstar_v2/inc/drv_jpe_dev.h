#ifndef _CHIP_COMMON_VCODEC_DRV_JPE_SSTAR_V2_INC_DRV_JPE_DEV_H_
#define _CHIP_COMMON_VCODEC_DRV_JPE_SSTAR_V2_INC_DRV_JPE_DEV_H_

#include "../../../../hal/m6/common/inc/mhve_def.h"
#include "../../../../hal/m6/jpe/sstar_v2/inc/hal_jpe_ios.h"
#include "cam_os_wrapper.h"
#include "drv_jpe_ctx.h"
#include "int-ll64.h"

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

struct JpeDev_t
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
    u64 encode_total_ns;
    u8 u8SpecCheckNeed;
};

typedef struct JpeDev_t JpeDev_t;

int JpeDevRegister(JpeDev_t *pJpeDev, JpeCtx_t *pJpeCtx);

int JpeDevUnregister(JpeDev_t *pJpeDev, JpeCtx_t *pJpeCtx);

int JpeDevLockAndFire(JpeDev_t *pJpeDev, JpeCtx_t *pJpeCtx);

int JpeDevUnlockAfterEncDone(JpeDev_t *pJpeDev, JpeCtx_t *pJpeCtx);

codec_status_e JpeDevCheckIosStatus(JpeDev_t *pJpeDev, u32 uCtxId, JpeIosInfo_t *pIosInfo);

int JpeDevGetEngStatus(JpeDev_t *pJpeDev, codec_status_e *pStatus, u32 *phyInAddr, u32 *phyOutAddr, u32 *EncodeBufSize, u32 *pu32CtxId);

int JpeDevAddOutBuff(JpeDev_t *pJpeDev, u32 phyOutAddr, u32 PhyOutSize);

int JpeDevEncodeCancel(JpeDev_t *pJpeDev);

int JpeDevClkOn(JpeDev_t *pJpeDev, int bOn);

int JpeDevClkInit(JpeDev_t *pJpeDev, u32 uDevId, u32 clk_rate);

int JpeDevClkDeinit(JpeDev_t *pJpeDev);

int JpeDevGetResourceIrq(u32 uDevId, int *pIrq);

int jpe_dev_init(JpeDev_t *dev);

int jpe_dev_deinit(JpeDev_t *dev);

#endif
