#include <linux/string.h>
#include "drv_jpe_dev.h"
#include "drv_jpe_ctx.h"
#include "hal_jpe_ops.h"

static const ven_tag_e ven_log_tag = VEN_LOG_TAG_JPE;

u16 std_luminance_quant_tbl[64] = {
    16, 11, 10, 16, 24, 40, 51, 61, 12, 12, 14, 19, 26, 58, 60, 55,
    14, 13, 16, 24, 40, 57, 69, 56, 14, 17, 22, 29, 51, 87, 80, 62,
    18, 22, 37, 56, 68, 109, 103, 77, 24, 35, 55, 64, 81, 104, 113, 92,
    49, 64, 78, 87, 103, 121, 120, 101, 72, 92, 95, 98, 112, 100, 103, 99,
};

u16 std_chrominance_quant_tbl[64] = {
    17, 18, 24, 47, 99, 99, 99, 99, 18, 21, 26, 66, 99, 99, 99, 99,
    24, 26, 56, 99, 99, 99, 99, 99, 47, 66, 99, 99, 99, 99, 99, 99,
    99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99,
    99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99,
};

void _JpeCtxRelease(void *pCtxIn)
{
    JpeCtx_t *pCtx = (JpeCtx_t *)pCtxIn;
    JpeOpsCB_t *pOpsCB = pCtx->p_handle;
    JpeOps_t *pOps = (JpeOps_t *)pOpsCB;

    CamOsTsemDown(&pCtx->m_stream);
    pCtx->i_state = -1;

    if (pOps->tJpeHalHandle.pJpeHeader)
    {
        MEM_FREE(pOps->tJpeHalHandle.pJpeHeader);
        pOps->tJpeHalHandle.pJpeHeader = NULL;
    }

    if (pOps->tJpeHalHandle.tJpeReg.nCmdqBuf)
    {
        MEM_FREE(pOps->tJpeHalHandle.tJpeReg.nCmdqBuf);
        pOps->tJpeHalHandle.tJpeReg.nCmdqBuf = NULL;
    }

    if (pOps)
    {
        MEM_FREE(pOps);
        pCtx->p_handle = NULL;
    }

    CamOsTsemUp(&pCtx->m_stream);
    CamOsTsemDeinit(&pCtx->m_stream);
    MEM_FREE(pCtx);
}

JPE_IOC_RET_STATUS_e _JpeCtxIoctlInit(JpeCtx_t *pCtxIn, JpeCfg_t *pJpeCfg)
{
    JPE_IOC_RET_STATUS_e eStatus = JPE_IOC_RET_SUCCESS;
    JpeCtx_t *pCtx = pCtxIn;
    JpeOpsCB_t *pOpsCB = pCtx->p_handle;

    CamOsTsemDown(&pCtx->m_stream);
    pCtx->i_state = 0;
    eStatus = pOpsCB->init(pOpsCB, pJpeCfg);
    if (eStatus == JPE_IOC_RET_SUCCESS)
    {
        memcpy(&pCtx->tJpeCfg, pJpeCfg, sizeof(JpeCfg_t));
    }

    pCtx->tEncOutBuf.nOutputSize = 0;
    pCtx->tEncOutBuf.nAddr = pJpeCfg->tOutBuf.nOutBufPhyAddr;
    pCtx->tEncOutBuf.nOrigSize = pJpeCfg->tOutBuf.nOutBufSize;
    pCtx->tJpeCfg.nCmdqEnable = pJpeCfg->nCmdqEnable;
    pCtx->tJpeCfg.nCmdqCount = pJpeCfg->nCmdqCount;
    pCtx->tJpeCfg.nCmdqMultiCmdCount = pJpeCfg->nCmdqMultiCmdCount;
    CamOsTsemUp(&pCtx->m_stream);

    return eStatus;
}

JPE_IOC_RET_STATUS_e JpeCtxEncFireAndReturn(JpeCtx_t *pCtxIn)
{
    JPE_IOC_RET_STATUS_e eStatus = JPE_IOC_RET_FAIL;
    JpeCtx_t *pCtx = pCtxIn;
    JpeDev_t *pDev = pCtx->p_device;
    JpeOpsCB_t *pOpsCB = pCtx->p_handle;
    JpeOps_t *pOps = (JpeOps_t *)pOpsCB;
    JpeCfg_t *pJpeCfg = &pCtx->tJpeCfg;

    CamOsTsemDown(&pCtx->m_stream);

    if (pCtx->i_state == 0)
    {
        pOps->nClkSelect = pCtx->nClkSelect;

        eStatus = pOpsCB->set_conf(pOpsCB, pJpeCfg);
        if (eStatus != JPE_IOC_RET_SUCCESS)
        {
            VEN_ERR("pOpsCB->set_conf err\n");
            goto EXIT;
        }

        eStatus = pOpsCB->enc_buff(pOpsCB);
        if (eStatus != JPE_IOC_RET_SUCCESS)
        {
            VEN_ERR("pOpsCB->enc_buff err\n");
            goto EXIT;
        }

        pCtx->i_state = 1;
        eStatus = JpeDevLockAndFire(pDev, pCtx);
        if (eStatus != JPE_IOC_RET_SUCCESS)
        {
            VEN_ERR("JpeDevLockAndFire err\n");
            pCtx->i_state = 0;
        }
    }

EXIT:
    CamOsTsemUp(&pCtx->m_stream);

    return eStatus;
}

JPE_IOC_RET_STATUS_e JpeCtxEncPostProc(JpeCtx_t *pCtxIn, JpeBitstreamInfo_t *pStreamInfo)
{
    JPE_IOC_RET_STATUS_e eStatus = JPE_IOC_RET_FAIL;
    JpeCtx_t *pCtx = pCtxIn;
    JpeDev_t *pDev = pCtx->p_device;
    JpeOpsCB_t *pOpsCB = pCtx->p_handle;

    memset(pStreamInfo, 0, sizeof(JpeBitstreamInfo_t));
    CamOsTsemDown(&pCtx->m_stream);

    if (pCtx->i_state == 1)
    {
        JpeDevUnlockAfterEncDone(pDev, pCtx);
        pCtx->i_state = 0;

        if (pCtx->tEncOutBuf.eState == CODEC_STATE_DONE && pCtx->tEncOutBuf.nAddr && pCtx->tEncOutBuf.nOutputSize)
        {
            pStreamInfo->nAddr = pCtx->tEncOutBuf.nAddr;
            pStreamInfo->nOrigSize = pCtx->tEncOutBuf.nOrigSize;
            pStreamInfo->nOutputSize = pCtx->tEncOutBuf.nOutputSize;
            pStreamInfo->nHeaderLen = pCtx->tEncOutBuf.nHeaderLen;
            eStatus = pOpsCB->enc_done(pOpsCB, &pCtx->tEncOutBuf);
            if (eStatus != JPE_IOC_RET_SUCCESS)
            {
                VEN_ERR("pOpsCB->enc_done err\n");
            }
        }
        else
        {
            VEN_ERR("OutBuf.addr:0x%x, size:%ld state:%d\n", pCtx->tEncOutBuf.nAddr, pCtx->tEncOutBuf.nOutputSize,
                    pCtx->tEncOutBuf.eState);
            CamOsTsemUp(&pCtx->m_stream);
            return JPE_IOC_RET_HW_IS_RUNNING;
        }
    }
    else
    {
        VEN_WRN("ctx[%d] status: %d, inbufmod:%d\n", pCtx->i_index, pCtx->i_state, pCtx->tJpeCfg.eInBufMode);
    }

    CamOsTsemUp(&pCtx->m_stream);

    return eStatus;
}

JPE_IOC_RET_STATUS_e JpeCtxStreamOn(JpeCtx_t *pCtxIn, int on)
{
    JPE_IOC_RET_STATUS_e eStatus = JPE_IOC_RET_SUCCESS;
    JpeCtx_t *pCtx = pCtxIn;
    JpeOpsCB_t *pOpsCB = pCtx->p_handle;

    if (on)
    {
        pOpsCB->enc_init(pOpsCB);
    }
    else
    {
        memcpy(pCtx->tJpeCfg.tRCCfg.YQTable, std_luminance_quant_tbl, sizeof(std_luminance_quant_tbl));
        memcpy(pCtx->tJpeCfg.tRCCfg.CQTable, std_chrominance_quant_tbl, sizeof(std_chrominance_quant_tbl));
    }

    return eStatus;
}

JpeCtx_t *JpeCtxAcquire(JpeDev_t *pDev)
{
    JpeCtx_t *pCtx = MEM_CALLC(1, sizeof(JpeCtx_t));
    JpeOps_t *pOps;
    JpeOpsCB_t *pOpsCB;
    int id = 0;

    if (!pDev || !pCtx)
    {
        VEN_ERR("> MEM_ALLC Fail \n");
        if (pCtx)
        {
            MEM_FREE(pCtx);
        }
        return NULL;
    }

    pOpsCB = JpeOpsAcquire(id);
    if (!pOpsCB)
    {
        VEN_ERR("> JpeOpsAcquire Fail \n");
        if (pCtx)
        {
            MEM_FREE(pCtx);
        }
        return NULL;
    }

    pOps = (JpeOps_t *)pOpsCB;
    pOps->pEncOutBuf = &pCtx->tEncOutBuf;
    CamOsTsemInit(&pCtx->m_stream, 1);
    pCtx->i_state = -1;
    pCtx->release = _JpeCtxRelease;
    pCtx->p_handle = pOpsCB;
    memset(&pCtx->tJpeCfg, 0, sizeof(JpeCfg_t));

    return pCtx;
}

JPE_IOC_RET_STATUS_e _JpeCtxGetConf(JpeCtx_t *pCtxIn, JpeCfg_t *pJpeCfg)
{
    JPE_IOC_RET_STATUS_e eStatus = JPE_IOC_RET_SUCCESS;
    JpeCtx_t *pCtx = pCtxIn;
    JpeOpsCB_t *pOpsCB = pCtx->p_handle;

    CamOsTsemDown(&pCtx->m_stream);
    eStatus = pOpsCB->get_conf(pOpsCB, pJpeCfg);
    if (eStatus != JPE_IOC_RET_SUCCESS)
    {
        VEN_ERR("pOpsCB->get_conf err\n");
    }
    CamOsTsemUp(&pCtx->m_stream);

    return eStatus;
}

codec_status_e JpeCtxCheckInstanceStatus(void *pCtxIn)
{
    JpeCtx_t *pCtx = (JpeCtx_t *)pCtxIn;
    JpeDev_t *pDev = pCtx->p_device;

    if (pCtx->i_state == 0 || pCtx->i_state == -1)
    {
        return CODEC_STATE_IDLE;
    }

    return JpeDevCheckIosStatus(pDev);
}
