#include "drv_jpe_dev.h"
#include "drv_jpe_ctx.h"
#include "drv_venc_sys.h"
#include "hal_jpe_ios.h"
#include "hal_jpe_ops.h"

static const ven_tag_e ven_log_tag = VEN_LOG_TAG_JPE;

int JpeDevRegister(JpeDev_t *pDev, JpeCtx_t *pCtx)
{
    int i;

    CamOsMutexLock(&pDev->m_mutex);
    pCtx->i_index = -1;
    for (i = 0; i < 16; i++)
    {
        if (!pDev->user[i].pCtx)
        {
            pDev->user[i].pCtx = pCtx;
            pCtx->p_device = pDev;
            pCtx->i_index = i;
            break;
        }
    }
    CamOsMutexUnlock(&pDev->m_mutex);

    return pCtx->i_index;
}

JPE_IOC_RET_STATUS_e JpeDevUnregister(JpeDev_t *pDev, JpeCtx_t *pCtx)
{
    if (!pDev || !pCtx)
    {
        return JPE_IOC_RET_FAIL;
    }

    CamOsMutexLock(&pDev->m_mutex);
    pDev->user[pCtx->i_index].pCtx = NULL;
    pCtx->i_index = -1;
    pCtx->p_device = NULL;
    CamOsMutexUnlock(&pDev->m_mutex);

    return JPE_IOC_RET_SUCCESS;
}

JPE_IOC_RET_STATUS_e JpeDevPowerOn(JpeDev_t *pDev, bool bOn)
{
    if (bOn)
    {
        if (CamOsAtomicIncReturn(&pDev->tPendingFrmCnt) == 1 && !pDev->clk_enabled)
        {
            JpeDevClkOn(pDev, 1);
        }
    }
    else
    {
        if (CamOsAtomicDecAndTest(&pDev->tPendingFrmCnt) && clk_gating && pDev->clk_enabled == 1)
        {
            JpeDevClkOn(pDev, 0);
        }
    }

    return JPE_IOC_RET_SUCCESS;
}

JPE_IOC_RET_STATUS_e JpeDevLockAndFire(JpeDev_t *pDev, JpeCtx_t *pCtxIn)
{
    JpeOpsCB_t *pOpsCB = pCtxIn->p_handle;
    JpeOps_t *pOps = (JpeOps_t *)pOpsCB;
    JpeIosCB_t *pIosCB = pDev->p_asicip;
    JpeJob_t *pJob;
    JPE_IOC_RET_STATUS_e eStatus = JPE_IOC_RET_FAIL;

    if (!pOpsCB || !pIosCB)
    {
        return eStatus;
    }
    pJob = pOpsCB->jpe_job(pOpsCB);

    CamOsTsemDown(&pDev->tGetBitsSem);
    pDev->u_firecnt++;
    JpeDevPowerOn(pDev, 1);
    pDev->i_state = 1;
    pDev->i_usersidx = pCtxIn->i_index;
    eStatus = pIosCB->encFire(pIosCB, &pOps->tJpeHalHandle, pJob);
    if (eStatus != JPE_IOC_RET_SUCCESS)
    {
        JpeDevPowerOn(pDev, 0);
        pDev->i_state = 0;
        CamOsTsemUp(&pDev->tGetBitsSem);
    }

    return eStatus;
}

JPE_IOC_RET_STATUS_e JpeDevUnlockAfterEncDone(JpeDev_t *pDev, JpeCtx_t *pCtxIn)
{
    JpeIosCB_t *pIosCB = pDev->p_asicip;
    JpeIos_t *pIos = (JpeIos_t *)pIosCB;

    if (pDev->i_state == 1)
    {
        /* a picture that is given up must not run on without its clock; nothing to do after a finished one */
        pIosCB->encCancel(pIosCB);
        pCtxIn->tEncOutBuf.nOutputSize = pIos->nTotalEncodeSize;
        pCtxIn->tEncOutBuf.eState = pIos->eJpeDevStatus;
        pCtxIn->tEncOutBuf.nHeaderLen = pIos->nHeaderLen;
        JpeDevPowerOn(pDev, 0);
        CamOsTsemUp(&pDev->tGetBitsSem);
        pDev->i_state = 0;
    }
    else
    {
        VEN_ERR("invdlid pDev->i_state:%d\n", pDev->i_state);
    }
    pDev->u_donecnt++;

    return JPE_IOC_RET_SUCCESS;
}

codec_status_e JpeDevCheckIosStatus(JpeDev_t *pDev)
{
    JpeIos_t *pIos = pDev->p_asicip;

    if (pIos->eJpeDevStatus == CODEC_STATE_DONE)
    {
        return CODEC_STATE_DONE;
    }

    return CODEC_STATE_BUSY;
}

int JpeDevIsrFnx(JpeDev_t *pDev)
{
    JpeIosCB_t *pIosCB = pDev->p_asicip;
    JpeIos_t *pIos = (JpeIos_t *)pIosCB;

    if (pIosCB->isrFunc(pIosCB, 0) == JPE_IOC_RET_SUCCESS)
    {
        if (pIos->eJpeDevStatus == CODEC_STATE_BUSY)
        {
            return 1;
        }
        pDev->u_done_isrCnt++;
    }
    pDev->u_isrcnt++;

    return 0;
}

int JpeDevGetEngStatus(JpeDev_t *pDev, int *pStatus, u32 *phyInAddr, u32 *phyOutAddr, u32 *EncodeBufSize)
{
    JpeIosCB_t *pIosCB = pDev->p_asicip;
    JpeIos_t *pIos = (JpeIos_t *)pIosCB;
    JpeInBufCfg_t *pJpeHalInBufCfg = &pIos->tJpeHalInBufCfg;
    JpeOutBufCfg_t *pJpeHalOutBufCfg = &pIos->tJpeHalOutBufCfg;

    if (pIosCB->isrFunc(pIosCB, 0) == JPE_IOC_RET_SUCCESS)
    {
        if (pIos->eJpeDevStatus == CODEC_STATE_DONE)
        {
            pDev->u_done_isrCnt++;
        }
    }
    else
    {
        pDev->u_isrcnt++;
        return -1;
    }
    *pStatus = pIos->eJpeDevStatus;
    *phyInAddr = pJpeHalInBufCfg->nInBufYAddr;
    *phyOutAddr = pJpeHalOutBufCfg->nOutBufPhyAddr;
    *EncodeBufSize = pIos->nEncodeSize;
    pDev->u_isrcnt++;

    return 0;
}

JPE_IOC_RET_STATUS_e JpeDevAddOutBuff(JpeDev_t *pDev, u32 phyOutAddr, u32 PhyOutSize)
{
    JpeIosCB_t *pIosCB = pDev->p_asicip;
    JPE_IOC_RET_STATUS_e eStatus;

    eStatus = pIosCB->addOutBuff(pIosCB, phyOutAddr, PhyOutSize);

    return eStatus;
}

JPE_IOC_RET_STATUS_e JpeDevEncodeCancel(JpeDev_t *pDev)
{
    JpeIosCB_t *pIosCB = pDev->p_asicip;
    JpeIos_t *pIos = (JpeIos_t *)pIosCB;
    JPE_IOC_RET_STATUS_e eStatus = JPE_IOC_RET_FAIL;

    if (pIos->eJpeDevStatus == CODEC_STATE_BUSY || pIos->eJpeDevStatus == CODEC_STATE_OUTBUF_FULL || pIos->eJpeDevStatus == CODEC_STATE_RING_FULL)
    {
        eStatus = pIosCB->encCancel(pIosCB);
    }

    return eStatus;
}

/* No picture may run or raise an interrupt after this */
void JpeDevQuiet(JpeDev_t *pDev)
{
    JpeIosCB_t *pIosCB = pDev->p_asicip;
    bool bClkOn = pDev->clk_enabled;

    if (!pIosCB || !pDev->u_firecnt || !pDev->pClock[0])
    {
        return;
    }

    if (!bClkOn)
    {
        JpeDevClkOn(pDev, 1);
    }
    pIosCB->encCancel(pIosCB);
    pIosCB->irqMask(pIosCB, JPE_HAL_IRQ_ALL);
    if (!bClkOn)
    {
        JpeDevClkOn(pDev, 0);
    }
}
