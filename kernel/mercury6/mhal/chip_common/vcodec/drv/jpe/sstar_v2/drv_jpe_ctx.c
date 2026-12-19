#include "cam_os_wrapper.h"
#include "../../common/inc/drv_venc_sys.h"
#include "../../../hal/m6/common/inc/mhve_def.h"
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

#define VEN_WRN(fmt, args...)                                                              \
    do                                                                                     \
    {                                                                                      \
        if (ven_log_filters[ven_log_tag].log_level > 0)                                    \
            CamOsPrintf("[ven-w][%s] " fmt, ven_log_filters[ven_log_tag].tag_str, ##args); \
    } while (0)
#define VEN_KMSG(fmt, args...)                                                                  \
    do                                                                                          \
    {                                                                                           \
        if (ven_log_filters[ven_log_tag].log_level > 1)                                         \
            CamOsPrintf("[ven-w][%s] " fmt, ven_log_filters[ven_log_tag].tag_str, ##args);      \
        else if (ven_log_filters[ven_log_tag].log_level == 1)                                   \
            CamOsPrintf("\0017[ven-k][%s] " fmt, ven_log_filters[ven_log_tag].tag_str, ##args); \
    } while (0)

#define MEM_CALLOC(n, s)              \
    ({                                \
        ven_mem_allc_release_cnt++;   \
        CamOsMemCalloc(n, s);         \
    })

#define MEM_FREE(p)                   \
    do                                \
    {                                 \
        CamOsMemRelease(p);           \
        ven_mem_allc_release_cnt--;   \
    } while (0)

inline void _JpeCtxRelease(void *pJpeCtxHandle);
int JpeCtxSetCfg(JpeCtx_t *pJpeCtx, JpeCfg *pJpeSetCfg);
int JpeCtxGetCfg(JpeCtx_t *pJpeCtx, JpeCfg *pJpeGetCfg);
int JpeCtxEncFireAndReturn(JpeCtx_t *pJpeCtx);
int JpeCtxEncPostProc(JpeCtx_t *pJpeCtx, JpeBitstreamInfo_t *pStreamInfo);
int JpeCtxStreamOn(JpeCtx_t *pJpeCtxIn, int on);
JpeCtx_t *JpeCtxAcquire(void *pJpeDevHandle);
codec_status_e JpeCtxCheckInstanceStatus(JpeCtx_t *pJpeCtx);

static const ven_tag_e ven_log_tag = VEN_LOG_TAG_JPE_CTX;

inline void _JpeCtxRelease(void *pJpeCtxHandle)
{
    JpeCtx_t *pJpeCtx = (JpeCtx_t *)pJpeCtxHandle;
    JpeOpsCB_t *pJpeOpsCB = pJpeCtx->pJpeOpsCB;

    CamOsMutexLock(&pJpeCtx->m_mutex);

    if (pJpeCtx->tInfoCnt.uInQueueFrames == 0)
    {
        if (pJpeOpsCB)
        {
            if (pJpeOpsCB->release)
                pJpeOpsCB->release(pJpeOpsCB);

            pJpeCtx->pJpeOpsCB = NULL;
        }
        CamOsMutexUnlock(&pJpeCtx->m_mutex);
        CamOsMutexDestroy(&pJpeCtx->m_mutex);

        JpeDevUnregister(pJpeCtx->pJpeDev, pJpeCtx);
        MEM_FREE(pJpeCtx);
    }
    else
    {
        CamOsMutexUnlock(&pJpeCtx->m_mutex);
        VEN_ERR("release ctx(%d) with fired task:%d\n", pJpeCtx->iIndex, pJpeCtx->tInfoCnt.uInQueueFrames);
    }
}

int JpeCtxSetCfg(JpeCtx_t *pJpeCtx, JpeCfg *pJpeSetCfg)
{
    JpeOpsCB_t *pJpeOpsCB = pJpeCtx->pJpeOpsCB;
    int error;

    CamOsMutexLock(&pJpeCtx->m_mutex);
    error = pJpeOpsCB->set_conf(pJpeOpsCB, pJpeSetCfg);
    CamOsMutexUnlock(&pJpeCtx->m_mutex);

    return error;
}

int JpeCtxGetCfg(JpeCtx_t *pJpeCtx, JpeCfg *pJpeGetCfg)
{
    JpeOpsCB_t *pJpeOpsCB = pJpeCtx->pJpeOpsCB;
    int error;

    CamOsMutexLock(&pJpeCtx->m_mutex);
    error = pJpeOpsCB->get_conf(pJpeOpsCB, pJpeGetCfg);
    CamOsMutexUnlock(&pJpeCtx->m_mutex);

    return error;
}

int JpeCtxEncFireAndReturn(JpeCtx_t *pJpeCtx)
{
    int err;
    JpeDev_t *pJpeDev = pJpeCtx->pJpeDev;
    JpeOpsCB_t *pJpeOpsCB = pJpeCtx->pJpeOpsCB;

    pJpeCtx->tInfoCnt.uFireIn++;

    CamOsMutexLock(&pJpeCtx->m_mutex);

    do
    {
        err = pJpeOpsCB->enc_buff(pJpeOpsCB);
        if (!err)
        {
            err = pJpeOpsCB->enc_conf(pJpeOpsCB);
        }
        if (err)
        {
            VEN_ERR("pJpeOpsCB->enc_buff err\n");
            break;
        }

        err = JpeDevLockAndFire(pJpeDev, pJpeCtx);
        if (err)
        {
            VEN_ERR("JpeDevLockAndFire err\n");
            break;
        }

        pJpeCtx->tInfoCnt.uInQueueFrames++;
    } while (0);

    CamOsMutexUnlock(&pJpeCtx->m_mutex);

    pJpeCtx->tInfoCnt.uFireOut++;

    return err;
}

int JpeCtxEncPostProc(JpeCtx_t *pJpeCtx, JpeBitstreamInfo_t *pStreamInfo)
{
    int err;
    JpeDev_t *pJpeDev = pJpeCtx->pJpeDev;
    JpeOpsCB_t *pJpeOpsCB = pJpeCtx->pJpeOpsCB;

    pJpeCtx->tInfoCnt.uDoneIn++;

    pStreamInfo->uOutputSize = pStreamInfo->uHeaderLen = 0;
    CamOsMutexLock(&pJpeCtx->m_mutex);

    err = JpeDevUnlockAfterEncDone(pJpeDev, pJpeCtx);
    if (pJpeCtx->tJpeBitStrmInfo.uOutputSize)
    {
        pStreamInfo->uHeaderLen = pJpeCtx->tJpeBitStrmInfo.uHeaderLen;
        pStreamInfo->uOutputSize = pJpeCtx->tJpeBitStrmInfo.uOutputSize;
        pJpeOpsCB->enc_done(pJpeOpsCB, pStreamInfo);
    }
    else
    {
        VEN_ERR("call enc done  encsize %x\n", pJpeCtx->tJpeBitStrmInfo.uOutputSize);
    }

    if (err != 10)
    {
        pJpeCtx->tInfoCnt.uInQueueFrames--;
    }

    CamOsMutexUnlock(&pJpeCtx->m_mutex);

    pJpeCtx->tInfoCnt.uDoneOut++;

    return err;
}

int JpeCtxStreamOn(JpeCtx_t *pJpeCtxIn, int on)
{
    return 0;
}

JpeCtx_t *JpeCtxAcquire(void *pJpeDevHandle)
{
    JpeDev_t *pJpeDev = (JpeDev_t *)pJpeDevHandle;
    JpeCtx_t *pJpeCtx;
    JpeOpsCB_t *pJpeOpsCB;
    int id;

    pJpeCtx = MEM_CALLOC(1, sizeof(JpeCtx_t));
    if (!pJpeCtx)
    {
        VEN_ERR("> MEM_ALLC Fail \n");
        return NULL;
    }

    do
    {
        memset(pJpeCtx, 0, sizeof(JpeCtx_t));
        CamOsMutexInit(&pJpeCtx->m_mutex);

        id = JpeDevRegister(pJpeDev, pJpeCtx);
        if (id < 0)
        {
            VEN_ERR("%s:%d JpeDevRegister Fail, id=%d\n", __FUNCTION__, 173, id);
            break;
        }

        pJpeOpsCB = JpeOpsAcquire(id);
        if (!pJpeOpsCB)
        {
            VEN_ERR("> JpeOpsAcquire Fail \n");
            break;
        }

        pJpeCtx->pRelease = _JpeCtxRelease;
        pJpeCtx->pJpeOpsCB = pJpeOpsCB;
        pJpeCtx->uHisMbPosX = 0xFFFFFFFF;
        pJpeCtx->uHisMbPosY = 0xFFFFFFFF;

        return pJpeCtx;
    } while (0);

    _JpeCtxRelease(pJpeCtx);
    return NULL;
}

codec_status_e JpeCtxCheckInstanceStatus(JpeCtx_t *pJpeCtx)
{
    JpeDev_t *pJpeDev = pJpeCtx->pJpeDev;
    uint32 uMbPosX, uMbPosY, uRawDataMbY;
    JpeCfg tJpeGetCfg;
    const JpeRawData_t *pRawDataCfg;
    JpeIosInfo_t tIosInfo;
    codec_status_e eStatus;

    eStatus = JpeDevCheckIosStatus(pJpeDev, pJpeCtx->iIndex, &tIosInfo);

    uMbPosX = tIosInfo.uMbPosX;
    uMbPosY = tIosInfo.uMbPosY;

    if (eStatus != CODEC_STATE_DONE && eStatus != CODEC_STATE_BSBUF_EMPTY && tIosInfo.bCtxEncoding)
    {
        memset(&tJpeGetCfg, 0, sizeof(JpeCfg));
        tJpeGetCfg.type = JPE_CFG_RAWDATA;
        JpeCtxGetCfg(pJpeCtx, &tJpeGetCfg);
        pRawDataCfg = &tJpeGetCfg.args.tRawDataCfg;
        uRawDataMbY = (pRawDataCfg->eRawFormat == JPE_RAW_YUYV || pRawDataCfg->eRawFormat == JPE_RAW_YVYU) ? ((pRawDataCfg->uCropH + 7) >> 3)
                                                                                                          : ((pRawDataCfg->uCropH + 15) >> 4);

        if ((uMbPosX || uMbPosY) && uMbPosY != uRawDataMbY && pJpeCtx->uHisMbPosX == uMbPosX && pJpeCtx->uHisMbPosY == uMbPosY)
        {
            VEN_KMSG("JpeCtxCheckInstanceStatus Timeout MbPosX %d MbPosY %d CtxMbX %d CtxMby %d\n", uMbPosX, uMbPosY, pJpeCtx->uHisMbPosX,
                     pJpeCtx->uHisMbPosY);
            eStatus = CODEC_STATE_HW_TIMEOUT;
        }

        pJpeCtx->uHisMbPosX = uMbPosX;
        pJpeCtx->uHisMbPosY = uMbPosY;
    }
    else
    {
        pJpeCtx->uHisMbPosX = 0xFFFFFFFF;
        pJpeCtx->uHisMbPosY = 0xFFFFFFFF;
    }

    return eStatus;
}
