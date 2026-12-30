#include <linux/string.h>
#include "cam_os_wrapper.h"
#include "../../../hal/i6b0/common/inc/mhve_def.h"
#include "../../../hal/i6b0/jpe/sstar_v2/inc/hal_jpe_ios.h"
#include "../../../hal/i6b0/jpe/sstar_v2/inc/hal_jpe_ops.h"
#include "inc/drv_jpe_ctx.h"
#include "inc/drv_jpe_dev.h"
#include "../../common/inc/drv_venc_sys.h"
#include "../../common/inc/drv_codec_module.h"
#include "../../../hal/i6b0/jpe/sstar_v2/inc/jpe_enc_rc.h"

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

void _JpeCtxRelease(void *pJpeCtxHandle);
int JpeCtxSetCfg(JpeCtx_t *pJpeCtx, JpeCfg *pJpeSetCfg);
int JpeCtxGetCfg(JpeCtx_t *pJpeCtx, JpeCfg *pJpeGetCfg);
int JpeCtxEncFireAndReturn(JpeCtx_t *pJpeCtx);
int JpeCtxEncPostProc(JpeCtx_t *pJpeCtx, JpeBitstreamInfo_t *pStreamInfo);
int JpeCtxStreamOn(JpeCtx_t *pJpeCtxIn, int on);
JpeCtx_t *JpeCtxAcquire(void *pJpeDevHandle);
codec_status_e JpeCtxCheckInstanceStatus(JpeCtx_t *pJpeCtx);

static const ven_tag_e ven_log_tag = VEN_LOG_TAG_JPE_CTX;

void _JpeCtxRelease(void *pJpeCtxHandle)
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
            err = pJpeOpsCB->enc_conf(pJpeOpsCB);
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
    int iVar1;
    JpeDev_t *pJpeDev;
    void *pvVar2;

    pJpeDev = pJpeCtx->pJpeDev;
    pvVar2 = pJpeCtx->pJpeOpsCB;
    (pJpeCtx->tInfoCnt).uDoneIn = (pJpeCtx->tInfoCnt).uDoneIn + 1;
    __memzero(pStreamInfo,8);
    CamOsMutexLock(&pJpeCtx->m_mutex);
    iVar1 = JpeDevUnlockAfterEncDone(pJpeDev,pJpeCtx);
    if ((pJpeCtx->tJpeBitStrmInfo).uOutputSize == 0)
    {
        if (-1 < ven_log_filters[8].log_level)
        {
            CamOsPrintf("[ven-e][%s] call enc done  encsize %x\n",ven_log_filters[8].tag_str,0);
        }
    }
    else
    {
        pStreamInfo->uHeaderLen = (pJpeCtx->tJpeBitStrmInfo).uHeaderLen;
        pStreamInfo->uOutputSize = (pJpeCtx->tJpeBitStrmInfo).uOutputSize;
        ((int (*)())*(void **)((int)pvVar2 + 0x10))(pvVar2,pStreamInfo);
    }
    if (iVar1 != 8)
    {
        (pJpeCtx->tInfoCnt).uInQueueFrames = (pJpeCtx->tInfoCnt).uInQueueFrames - 1;
    }
    CamOsMutexUnlock(&pJpeCtx->m_mutex);
    (pJpeCtx->tInfoCnt).uDoneOut = (pJpeCtx->tInfoCnt).uDoneOut + 1;
    return iVar1;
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
            VEN_ERR("%s:%d JpeDevRegister Fail, id=%d\n", __FUNCTION__, 172, id);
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
    codec_status_e cVar1;
    u32 uVar2;
    JpeIosInfo_t tIosInfo;
    JpeCfg tJpeGetCfg;

    cVar1 = JpeDevCheckIosStatus(pJpeCtx->pJpeDev,pJpeCtx->iIndex,&tIosInfo);
    if (cVar1 != CODEC_STATE_DONE && tIosInfo.bCtxEncoding != false)
    {
        memset(&tJpeGetCfg,0,0x128);
        tJpeGetCfg.type = JPE_CFG_RAWDATA;
        JpeCtxGetCfg(pJpeCtx,&tJpeGetCfg);
        uVar2 = (!((u32)*(u32 *)&tJpeGetCfg.args < VENC_INPUT_HANDSHAKE)) ? tJpeGetCfg.args.tInBufCfg.tInBufY.uMiuAddr >> 4 : tJpeGetCfg.args.tInBufCfg.tInBufY.uMiuAddr >> 3;
        if ((((tIosInfo.uMbPosX != 0 || tIosInfo.uMbPosY != 0) && (uVar2 != tIosInfo.uMbPosY)) && (pJpeCtx->uHisMbPosX == tIosInfo.uMbPosX)) && (pJpeCtx->uHisMbPosY == tIosInfo.uMbPosY))
            cVar1 = CODEC_STATE_HW_TIMEOUT;
        pJpeCtx->uHisMbPosX = tIosInfo.uMbPosX;
        pJpeCtx->uHisMbPosY = tIosInfo.uMbPosY;
    }
    else
    {
        pJpeCtx->uHisMbPosX = 0xffffffff;
        pJpeCtx->uHisMbPosY = 0xffffffff;
    }
    return cVar1;
}
