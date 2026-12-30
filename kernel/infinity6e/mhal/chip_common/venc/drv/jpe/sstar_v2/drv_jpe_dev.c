#include <linux/string.h>
#include "cam_os_wrapper.h"
#include "../../common/inc/drv_venc_sys.h"
#include "../../../hal/i6e/common/inc/mhve_def.h"
#include "../../../hal/i6e/jpe/sstar_v2/inc/hal_jpe_defs.h"
#include "../../common/inc/drv_codec_module.h"
#include "../../../hal/i6e/jpe/sstar_v2/inc/hal_jpe_ios.h"
#include "../../../hal/i6e/jpe/sstar_v2/inc/jpe_enc_rc.h"
#include "../../../hal/i6e/jpe/sstar_v2/inc/hal_jpe_ops.h"
#include "inc/drv_jpe_ctx.h"
#include "inc/drv_jpe_dev.h"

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

extern bool g_parallel_chn_inq;

static bool JpeDevLockUnlockCheck(JpeOpsCB_t *pJpeOpsCB);
int JpeDevRegister(JpeDev_t *pJpeDev, JpeCtx_t *pJpeCtx);
int JpeDevUnregister(JpeDev_t *pJpeDev, JpeCtx_t *pJpeCtx);
int JpeDevPowerOn(JpeDev_t *pJpeDev, bool bOn);
int JpeDevLockAndFire(JpeDev_t *pJpeDev, JpeCtx_t *pJpeCtx);
int JpeDevUnlockAfterEncDone(JpeDev_t *pJpeDev, JpeCtx_t *pJpeCtx);
codec_status_e JpeDevCheckIosStatus(JpeDev_t *pJpeDev, u32 uCtxId, JpeIosInfo_t *pIosInfo);
int JpeDevGetEngStatus(JpeDev_t *pJpeDev, codec_status_e *pStatus, u32 *phyInAddr, u32 *phyOutAddr, u32 *EncodeBufSize);
int JpeDevAddOutBuff(JpeDev_t *pJpeDev, u32 phyOutAddr, u32 PhyOutSize);
int JpeDevEncodeCancel(JpeDev_t *pJpeDev);

static const ven_tag_e ven_log_tag = VEN_LOG_TAG_JPE_DEV;

static bool JpeDevLockUnlockCheck(JpeOpsCB_t *pJpeOpsCB)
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

int JpeDevPowerOn(JpeDev_t *pJpeDev, bool bOn)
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
    void *pvVar2;
    int iVar3;
    JpeOpsCB_t *pJpeOpsCB;
    JpeIosCB_t *pJVar4;

    pJpeOpsCB = pJpeCtx->pJpeOpsCB;
    pJVar4 = pJpeDev->pJpeIosCB;
    pvVar2 = (*pJpeOpsCB->jpe_job)(pJpeOpsCB);
    CamOsMutexLock((&pJpeDev->m_stream));
    if (((pJpeOpsCB == NULL) || (pvVar2 == NULL)) || (pJVar4 == NULL) )
    {
        if (-1 < ven_log_filters[7].log_level)
            CamOsPrintf("[ven-e][%s] %s, err ptr\n", ven_log_filters[7].tag_str, __FUNCTION__);
        iVar3 = -1;
        CamOsMutexUnlock((&pJpeDev->m_stream));
    }
    else
    {
        JpeDevPowerOn(pJpeDev,true);
        iVar3 = (*pJVar4->encFire)(pJVar4,pvVar2);
        if ((g_parallel_chn_inq != false) && JpeDevLockUnlockCheck(pJpeOpsCB))
            CamOsMutexUnlock((&pJpeDev->m_stream));
    }
    return iVar3;
}

int JpeDevUnlockAfterEncDone(JpeDev_t *pJpeDev, JpeCtx_t *pJpeCtx)
{
    int iVar2;
    JpeIosCB_t *pJVar3;

    pJVar3 = pJpeDev->pJpeIosCB;
    if ((g_parallel_chn_inq) && JpeDevLockUnlockCheck(pJpeCtx->pJpeOpsCB))
        CamOsMutexLock(&pJpeDev->m_stream);
    (pJpeCtx->tJpeBitStrmInfo).uOutputSize = 0;
    (pJpeCtx->tJpeBitStrmInfo).uHeaderLen = 0;
    iVar2 = (*pJVar3->encDone)(pJpeDev->pJpeIosCB,pJpeCtx->iIndex,&pJpeCtx->tJpeBitStrmInfo);
    JpeDevPowerOn(pJpeDev,false);
    CamOsMutexUnlock(&pJpeDev->m_stream);
    return iVar2;
}

codec_status_e JpeDevCheckIosStatus(JpeDev_t *pJpeDev, u32 uCtxId, JpeIosInfo_t *pIosInfo)
{
    JpeIosCB_t *pJpeIosCB = pJpeDev->pJpeIosCB;

    return pJpeIosCB->checkStatus(pJpeIosCB, uCtxId, pIosInfo);
}

int JpeDevGetEngStatus(JpeDev_t *pJpeDev, codec_status_e *pStatus, u32 *phyInAddr, u32 *phyOutAddr, u32 *EncodeBufSize)
{
    int (*p_Var1)();
    JpeIosCB_t *pJVar2;

    pJVar2 = pJpeDev->pJpeIosCB;
    (*pJVar2->isrFunc)(pJVar2,NULL);
    *pStatus = (codec_status_e)pJVar2[4].isrFunc;
    *phyInAddr = pJVar2[1].addOutBuff;
    *EncodeBufSize = pJVar2[4].setBank;
    p_Var1 = (void *)pJVar2[3].addOutBuff;
    if ((void *) (pJVar2[4].encFire + (int)pJVar2[3].addOutBuff) != pJVar2[3].checkStatus)
        p_Var1 = pJVar2[3].checkStatus;
    *phyOutAddr = p_Var1;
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
