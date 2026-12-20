#include "cam_os_wrapper.h"
#include "../../common/inc/drv_venc_sys.h"
#include "../../../hal/m6/common/inc/mhve_def.h"
#include "../../../hal/m6/jpe/sstar_v2/inc/hal_jpe_defs.h"
#include "../../sstar_v2/inc/drv_codec40_common.h"
#include "../../common/inc/drv_vcodec_common.h"
#include "../../../hal/m6/jpe/sstar_v2/inc/hal_jpe_ios.h"
#include "../../../hal/m6/jpe/sstar_v2/inc/jpe_enc_rc.h"
#include "../../../hal/m6/jpe/sstar_v2/inc/hal_jpe_ops.h"
#include "inc/drv_jpe_ctx.h"
#include "inc/drv_jpe_dev.h"
#include <linux/string.h>

#define VEN_ERR(fmt, args...)                                                              \
    do                                                                                     \
    {                                                                                      \
        if (ven_log_filters[ven_log_tag].log_level >= 0)                                   \
            CamOsPrintf("[ven-e][%s] " fmt, ven_log_filters[ven_log_tag].tag_str, ##args); \
    } while (0)

#define VEN_DBG(fmt, args...)                                                              \
    do                                                                                     \
    {                                                                                      \
        if (ven_log_filters[ven_log_tag].log_level > 3)                                    \
            CamOsPrintf("[ven-d][%s] " fmt, ven_log_filters[ven_log_tag].tag_str, ##args); \
    } while (0)

extern ushort g_parallel_chn_inq;

static inline uint8 JpeDevLockUnlockCheck(JpeOpsCB_t *pJpeOpsCB);
int JpeDevRegister(JpeDev_t *pJpeDev, JpeCtx_t *pJpeCtx);
int JpeDevUnregister(JpeDev_t *pJpeDev, JpeCtx_t *pJpeCtx);
inline int JpeDevPowerOn(JpeDev_t *pJpeDev, uint8 bOn);
int JpeDevLockAndFire(JpeDev_t *pJpeDev, JpeCtx_t *pJpeCtx);
int JpeDevUnlockAfterEncDone(JpeDev_t *pJpeDev, JpeCtx_t *pJpeCtx);
codec_status_e JpeDevCheckIosStatus(JpeDev_t *pJpeDev, u32 uCtxId, JpeIosInfo_t *pIosInfo);
int JpeDevGetEngStatus(JpeDev_t *pJpeDev, codec_status_e *pStatus, u32 *phyInAddr, u32 *phyOutAddr, u32 *EncodeBufSize, u32 *pu32CtxId);
int JpeDevAddOutBuff(JpeDev_t *pJpeDev, u32 phyOutAddr, u32 PhyOutSize);
int JpeDevEncodeCancel(JpeDev_t *pJpeDev);

static const ven_tag_e ven_log_tag = VEN_LOG_TAG_JPE_DEV;

static inline uint8 JpeDevLockUnlockCheck(JpeOpsCB_t *pJpeOpsCB)
{
    uint8 cmdqEnable;
    uint8 dumpregEnable;
    JpeCfg tJpeGetCfg;

    if (!g_parallel_chn_inq)
        return 0;

    memset(&tJpeGetCfg, 0, sizeof(JpeCfg));
    tJpeGetCfg.type = JPE_CFG_CMDQ;
    pJpeOpsCB->get_conf(pJpeOpsCB, &tJpeGetCfg);

    cmdqEnable = tJpeGetCfg.args.tCmdqCfg.bCmdqEnable;

    memset(&tJpeGetCfg, 0, sizeof(JpeCfg));
    tJpeGetCfg.type = JPE_CFG_QUERY_INTERNALBUF;
    pJpeOpsCB->get_conf(pJpeOpsCB, &tJpeGetCfg);

    dumpregEnable = tJpeGetCfg.args.tInternalBufCfg.tTotalBuf.uBufSize ? 1 : 0;

    return cmdqEnable && dumpregEnable;
}

int JpeDevRegister(JpeDev_t *pJpeDev, JpeCtx_t *pJpeCtx)
{
    int i;

    CamOsMutexLock(&pJpeDev->m_mutex);

    pJpeCtx->iIndex = -1;
    for (i = 0; i < 16; i++)
    {
        if (!pJpeDev->pJpeCtx[i])
        {
            pJpeDev->pJpeCtx[i] = pJpeCtx;
            pJpeCtx->pJpeDev = pJpeDev;
            pJpeCtx->iIndex = i;
            break;
        }
    }

    CamOsMutexUnlock(&pJpeDev->m_mutex);

    return pJpeCtx->iIndex;
}

int JpeDevUnregister(JpeDev_t *pJpeDev, JpeCtx_t *pJpeCtx)
{
    if (!pJpeDev || !pJpeCtx)
        return -1;

    CamOsMutexLock(&pJpeDev->m_mutex);
    pJpeDev->pJpeCtx[pJpeCtx->iIndex] = NULL;
    pJpeCtx->pJpeDev = NULL;
    pJpeCtx->iIndex = -1;
    CamOsMutexUnlock(&pJpeDev->m_mutex);

    return 0;
}

inline int JpeDevPowerOn(JpeDev_t *pJpeDev, uint8 bOn)
{
    JpeIosCB_t *pJpeIosCB = pJpeDev->pJpeIosCB;
    JpeIosInfo_t tIosInfo;

    if (bOn)
    {
        if (!pJpeDev->uClkEnabled)
        {
            VEN_DBG("%s, power on", __func__);
            JpeDevClkOn(pJpeDev, 1);
        }
    }
    else
    {
        pJpeIosCB->checkStatus(pJpeIosCB, -1, &tIosInfo);
        if (clk_gating && !tIosInfo.bDevEncoding && pJpeDev->uClkEnabled)
        {
            VEN_DBG("%s, power off", __func__);
            JpeDevClkOn(pJpeDev, 0);
        }
    }

    return 0;
}

int JpeDevLockAndFire(JpeDev_t *pJpeDev, JpeCtx_t *pJpeCtx)
{
    int err;
    JpeOpsCB_t *pJpeOpsCB = pJpeCtx->pJpeOpsCB;
    JpeIosCB_t *pJpeIosCB = pJpeDev->pJpeIosCB;
    void *pJob;

    pJob = pJpeOpsCB->jpe_job(pJpeOpsCB);

    CamOsMutexLock(&pJpeDev->m_stream);

    if (!pJpeOpsCB || !pJob || !pJpeIosCB)
    {
        VEN_ERR("%s, err ptr\n", __func__);
        CamOsMutexUnlock(&pJpeDev->m_stream);
        return -1;
    }

    JpeDevPowerOn(pJpeDev, 1);
    err = pJpeIosCB->encFire(pJpeIosCB, pJob);

    if (JpeDevLockUnlockCheck(pJpeOpsCB))
    {
        CamOsMutexUnlock(&pJpeDev->m_stream);
    }

    return err;
}

int JpeDevUnlockAfterEncDone(JpeDev_t *pJpeDev, JpeCtx_t *pJpeCtx)
{
    JpeIosCB_t *pJpeIosCB = pJpeDev->pJpeIosCB;
    JpeOpsCB_t *pJpeOpsCB = pJpeCtx->pJpeOpsCB;
    int ret;

    if (JpeDevLockUnlockCheck(pJpeOpsCB))
    {
        CamOsMutexLock(&pJpeDev->m_stream);
    }

    pJpeCtx->tJpeBitStrmInfo.uOutputSize = pJpeCtx->tJpeBitStrmInfo.uHeaderLen = 0;
    ret = pJpeIosCB->encDone(pJpeDev->pJpeIosCB, pJpeCtx->iIndex, &pJpeCtx->tJpeBitStrmInfo);

    JpeDevPowerOn(pJpeDev, 0);

    CamOsMutexUnlock(&pJpeDev->m_stream);

    return ret;
}

codec_status_e JpeDevCheckIosStatus(JpeDev_t *pJpeDev, u32 uCtxId, JpeIosInfo_t *pIosInfo)
{
    JpeIosCB_t *pJpeIosCB = pJpeDev->pJpeIosCB;

    return pJpeIosCB->checkStatus(pJpeIosCB, uCtxId, pIosInfo);
}

int JpeDevGetEngStatus(JpeDev_t *pJpeDev, codec_status_e *pStatus, u32 *phyInAddr, u32 *phyOutAddr, u32 *EncodeBufSize, u32 *pu32CtxId)
{
    JpeIosCB_t *pJpeIosCB = pJpeDev->pJpeIosCB;
    JpeIos_t *pIos = (JpeIos_t *)pJpeIosCB;
    const JpeIrqInfo_t *pIrqInfo = &pIos->tIrqInfo;
    uint8 bheaderFlushBuffer;

    pJpeIosCB->isrFunc(pJpeIosCB, NULL);

    *pStatus = pIrqInfo->eJpeDevStatus;
    *phyInAddr = pIrqInfo->tInBufCfg.tInBufY.uMiuAddr;
    *EncodeBufSize = pIrqInfo->uOutputSize;
    bheaderFlushBuffer = (pIrqInfo->tOutBufCfg.tOutBuf.uMiuAddr + pIrqInfo->uHeaderLen == pIrqInfo->tOutBufCfg.tCurOutBuf.uMiuAddr);
    *phyOutAddr = bheaderFlushBuffer ? pIrqInfo->tOutBufCfg.tOutBuf.uMiuAddr : pIrqInfo->tOutBufCfg.tCurOutBuf.uMiuAddr;
    *pu32CtxId = pIrqInfo->u32CtxId;

    return 0;
}

int JpeDevAddOutBuff(JpeDev_t *pJpeDev, u32 phyOutAddr, u32 PhyOutSize)
{
    int err = 0;
    JpeIosCB_t *pJpeIosCB = pJpeDev->pJpeIosCB;
    JpeIos_t *pIos = (JpeIos_t *)pJpeIosCB;

    if (pIos->tIrqInfo.eJpeDevStatus == CODEC_STATE_OUTBUF_FULL || pIos->tIrqInfo.eJpeDevStatus == CODEC_STATE_SLICE_DONE)
    {
        pJpeIosCB->addOutBuff(pJpeIosCB, phyOutAddr, PhyOutSize);
    }
    else
    {
        VEN_ERR("add outbuffer ignore, status = %d \n", pIos->tIrqInfo.eJpeDevStatus);
        err = -1;
    }

    return err;
}

int JpeDevEncodeCancel(JpeDev_t *pJpeDev)
{
    int err;
    JpeIosCB_t *pJpeIosCB = pJpeDev->pJpeIosCB;

    err = pJpeIosCB->encCancel(pJpeIosCB);

    return err;
}
