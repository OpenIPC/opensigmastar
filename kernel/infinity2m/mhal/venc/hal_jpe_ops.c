#include <linux/kernel.h>
#include <linux/string.h>
#include "cam_os_wrapper.h"
#include "hal_jpe_defs.h"
#include "hal_jpe_ios.h"
#include "hal_jpe_ops.h"
#include "hal_jpe_st.h"
#include "hal_math.h"
#include "jpegenc_marker.h"
#include "mhve_def.h"

#define JPE_HEADER_BUF_SIZE 1024
#define JPE_CMDQ_BUF_SIZE   0x2000
#define JPE_IMI_C_ADDR      0xE000
#define JPE_MIN_QFACTOR     1
#define JPE_MAX_QFACTOR     90
#define JPE_MID_QFACTOR     75
#define JPE_INVALID_QFACTOR (JPE_MAX_QFACTOR + 1)

static const ven_tag_e ven_log_tag = VEN_LOG_TAG_JPE;

static int JpegQuality2Scaling(int quality)
{
    int scaling;

    if (quality <= 0)
        quality = 1;
    if (quality > 100)
        quality = 100;

    if (quality < 50)
        scaling = 5000 / quality;
    else
        scaling = 200 - quality * 2;

    return scaling;
}

/* A straight line through the frame sizes seen so far, by least squares */
static int JpegFitBitWithQFactor(int *pIntercept, int *pGradient, int iStartQp, int iEndQp, JpeHalHistQBit *pHistQBit)
{
    long long u11, u12, u21, u22, c1, c2;
    int i, qp_idx, valid_num = 0;

    u11 = u12 = c1 = c2 = 0;
    for (i = iStartQp; i < iEndQp; i++)
    {
        qp_idx = i - 1;
        if (pHistQBit->nHistEncBit[qp_idx])
        {
            u12 += i;
            u11 += i * i;
            c1 += pHistQBit->nHistEncBit[qp_idx];
            c2 += i * pHistQBit->nHistEncBit[qp_idx];
            valid_num++;
        }
    }
    if (valid_num < 2)
        return -1;

    u22 = valid_num;
    u21 = u12;
    *pIntercept = (u11 * c1 - u12 * c2) / (u11 * u22 - u12 * u21);
    *pGradient = (u12 * c1 - c2 * u22) / (u12 * u21 - u11 * u22);

    return 0;
}

static int JpegTargetBit2QFactor(int iTargetBit, JpeHalRCEncParam *pRCEncParam)
{
    int iTargetQfactor[3] = {JPE_INVALID_QFACTOR, JPE_INVALID_QFACTOR, JPE_INVALID_QFACTOR};
    int intercept, gradient;
    int middle_q = JPE_MID_QFACTOR;
    int ret;

    if (!JpegFitBitWithQFactor(&intercept, &gradient, JPE_MIN_QFACTOR, middle_q, &pRCEncParam->tHistQBit))
        iTargetQfactor[0] = (iTargetBit - intercept) / gradient;

    if (!JpegFitBitWithQFactor(&intercept, &gradient, middle_q + 1, JPE_MAX_QFACTOR, &pRCEncParam->tHistQBit))
        iTargetQfactor[1] = (iTargetBit - intercept) / gradient;

    if (iTargetQfactor[0] == JPE_INVALID_QFACTOR && iTargetQfactor[1] == JPE_INVALID_QFACTOR)
        return -1;

    ret = min(iTargetQfactor[0], iTargetQfactor[1]);

    return iClip3(JPE_MIN_QFACTOR, JPE_MAX_QFACTOR, ret);
}

static JPE_IOC_RET_STATUS_e _JpeCheckCfg(JpeCfg_t *pCfg)
{
    if (pCfg->nPitchWidth & 0xF)
    {
        VEN_ERR("source yuv is not aligned to %d\n", 16);
        return JPE_IOC_RET_BAD_INBUF;
    }
    if (pCfg->nWidth & 0x7)
    {
        VEN_ERR("width is not aligned to %d\n", 8);
        return JPE_IOC_RET_BAD_INBUF;
    }
    if (pCfg->nHeight & 0x1)
    {
        VEN_ERR("height is not aligned to %d\n", 2);
        return JPE_IOC_RET_BAD_INBUF;
    }

    if ((pCfg->eInBufMode == VENC_INPUT_NORMAL || pCfg->eInBufMode == VENC_INPUT_EMI)
        && (!pCfg->tInBuf.nInBufYAddr || !pCfg->tInBuf.nInBufYSize))
    {
        VEN_ERR("Input buffer is not assigned\n");
        return JPE_IOC_RET_BAD_INBUF;
    }

    if (!pCfg->tOutBuf.nOutBufPhyAddr || !pCfg->tOutBuf.nOutBufSize)
    {
        VEN_ERR("Output buffer is not assigned\n");
        return JPE_IOC_RET_BAD_OUTBUF;
    }

    return JPE_IOC_RET_SUCCESS;
}

static JPE_IOC_RET_STATUS_e _JpeSetInBuf(JpeHalHandle_t *pJpeHalHandle, JpeCfg_t *pJpeCfg)
{
    JpeInBufCfg_t *pInBufCfg = &pJpeHalHandle->tJpeHalInBufCfg;

    VEN_DBG("set 0x%08lX, size %ld as input buffer\n", pJpeCfg->tInBuf.nInBufYAddr, pJpeCfg->tInBuf.nInBufYSize);

    switch (pJpeCfg->eRawFormat)
    {
        case JPE_RAW_YUYV:
        case JPE_RAW_YVYU:
            if (pJpeCfg->eInBufMode == VENC_INPUT_NORMAL)
            {
                pInBufCfg->nInBufYAddr = pJpeCfg->tInBuf.nInBufYAddr;
                pInBufCfg->nInBufCAddr = 0;
                pInBufCfg->uFrameIdx = 0;
            }
            else if (pJpeCfg->eInBufMode == VENC_INPUT_IMI)
            {
                pInBufCfg->nInBufYAddr = 0;
                pInBufCfg->nInBufCAddr = 0;
                pInBufCfg->uFrameIdx = pJpeCfg->tInBuf.uFrameIdx;
            }
            else if (pJpeCfg->eInBufMode == VENC_INPUT_EMI)
            {
                pInBufCfg->nInBufYAddr = pJpeCfg->tInBuf.nInBufYAddr;
                pInBufCfg->nInBufCAddr = 0;
                pInBufCfg->uFrameIdx = pJpeCfg->tInBuf.uFrameIdx;
            }
            break;

        case JPE_RAW_NV12:
        case JPE_RAW_NV21:
            if (pJpeCfg->eInBufMode == VENC_INPUT_NORMAL)
            {
                pInBufCfg->nInBufYAddr = pJpeCfg->tInBuf.nInBufYAddr;
                pInBufCfg->nInBufCAddr = pJpeCfg->tInBuf.nInBufCAddr;
                pInBufCfg->uFrameIdx = 0;
            }
            else if (pJpeCfg->eInBufMode == VENC_INPUT_IMI)
            {
                pInBufCfg->nInBufYAddr = 0;
                pInBufCfg->nInBufCAddr = JPE_IMI_C_ADDR;
                pInBufCfg->uFrameIdx = pJpeCfg->tInBuf.uFrameIdx;
            }
            else if (pJpeCfg->eInBufMode == VENC_INPUT_EMI)
            {
                pInBufCfg->nInBufYAddr = pJpeCfg->tInBuf.nInBufYAddr;
                pInBufCfg->nInBufCAddr = pJpeCfg->tInBuf.nInBufCAddr;
                pInBufCfg->uFrameIdx = pJpeCfg->tInBuf.uFrameIdx;
            }
            break;

        default:
            break;
    }

    return JPE_IOC_RET_SUCCESS;
}

static JPE_IOC_RET_STATUS_e _JpeSetQTable(JpeHalHandle_t *pJpeHalHandle)
{
    JPE_IOC_RET_STATUS_e ret = JPE_IOC_RET_SUCCESS;
    int i, size = 64;

    for (i = 0; i < size; i++)
    {
        pJpeHalHandle->tRCCfg.YQTable[i] = (pJpeHalHandle->tRCCfg.YQTable[i] * pJpeHalHandle->tRCCfg.nQScale + 50U) / 100;
        pJpeHalHandle->tRCCfg.YQTable[i] = max_t(u16, min_t(u16, pJpeHalHandle->tRCCfg.YQTable[i], 255), 1);
        pJpeHalHandle->tRCCfg.CQTable[i] = (pJpeHalHandle->tRCCfg.CQTable[i] * pJpeHalHandle->tRCCfg.nQScale + 50U) / 100;
        pJpeHalHandle->tRCCfg.CQTable[i] = max_t(u16, min_t(u16, pJpeHalHandle->tRCCfg.CQTable[i], 255), 1);
    }

    return ret;
}

static void *_JpeJob(JpeOpsCB_t *mops)
{
    JpeOps_t *pJpeOps = (JpeOps_t *)mops;

    return &pJpeOps->tJpeHalHandle.tJpeReg;
}

static void _OpsFree(JpeOpsCB_t *mops)
{
    MEM_FREE(mops);
}

static JPE_IOC_RET_STATUS_e _Init(JpeOpsCB_t *pJpeOpsCBIn, JpeCfg_t *pJpeCfgIn)
{
    JPE_IOC_RET_STATUS_e eStatus;

    if (!pJpeCfgIn)
        return JPE_IOC_RET_FAIL;

    eStatus = _JpeCheckCfg(pJpeCfgIn);
    if (eStatus != JPE_IOC_RET_SUCCESS && eStatus != JPE_IOC_RET_BAD_OUTBUF)
    {
        VEN_ERR("some parameter settings are wrong...\n");
        return eStatus;
    }

    return JPE_IOC_RET_SUCCESS;
}

static JPE_IOC_RET_STATUS_e _SetConf(JpeOpsCB_t *pJpeOpsIn, JpeCfg_t *pJpeCfgIn)
{
    JPE_IOC_RET_STATUS_e ret;
    JpeOps_t *pJpeOps = (JpeOps_t *)pJpeOpsIn;
    JpeHalHandle_t *pJpeHalHandle = &pJpeOps->tJpeHalHandle;
    JpeOutBufCfg_t *pJpeHalOutBufCfg = &pJpeHalHandle->tJpeHalOutBufCfg;
    JpeReg_t *pJpeReg = &pJpeHalHandle->tJpeReg;

    if (!pJpeOpsIn || !pJpeCfgIn)
    {
        VEN_ERR("wrong parameters, pJpeOpsIn=%p, pJpeCfgIn=%p\n", pJpeOpsIn, pJpeCfgIn);
        return JPE_IOC_RET_FAIL;
    }

    ret = _JpeCheckCfg(pJpeCfgIn);
    if (ret != JPE_IOC_RET_SUCCESS)
    {
        VEN_ERR("_JpeCheckCfg fail fail ret: %d\n", ret);
        return ret;
    }

    pJpeReg->regClk_jpe_clock_setting = 0;
    pJpeReg->regClk_clock_source = pJpeOps->nClkSelect;

    pJpeReg->nCmdqEnable = pJpeCfgIn->nCmdqEnable;
    pJpeReg->nCmdqCount = pJpeCfgIn->nCmdqCount;
    pJpeReg->nCmdqMultiCmdCount = pJpeCfgIn->nCmdqMultiCmdCount;
    if (pJpeReg->nCmdqEnable && !pJpeReg->nCmdqBuf)
    {
        pJpeReg->nCmdqBuf = MEM_CALLC(1, JPE_CMDQ_BUF_SIZE);
        if (!pJpeReg->nCmdqBuf)
        {
            VEN_ERR("alloc CmdQBuf fail\n");
            return JPE_IOC_RET_FAIL;
        }
    }

    pJpeHalHandle->nInBufMode = pJpeCfgIn->eInBufMode;
    pJpeHalHandle->nRawFormat = pJpeCfgIn->eRawFormat;
    pJpeHalHandle->nWidth = pJpeCfgIn->nCropW;
    pJpeHalHandle->nHeight = pJpeCfgIn->nCropH;
    pJpeHalHandle->nPitchWidth = pJpeCfgIn->nPitchWidth;
    pJpeHalHandle->nRestartInterval = pJpeCfgIn->nRestartInterval;
    pJpeHalHandle->bHeaderRemove = pJpeCfgIn->bHeaderRemove;
    pJpeHalHandle->bHeaderEncodeFlag = pJpeHalHandle->bHeaderRemove ? pJpeCfgIn->bHeaderEncodeFlag : 1;

    if (pJpeCfgIn->tRCCfg.eRCMod == JPE_RCMOD_CQP)
    {
        pJpeHalHandle->tRCCfg.nQFactor = pJpeCfgIn->tRCCfg.nQFactor;
        pJpeHalHandle->tRCCfg.nMaxQFactor = 100;
        pJpeHalHandle->tRCCfg.nMinQFactor = 1;
        pJpeHalHandle->tRCCfg.nQScale = 0;
        pJpeHalHandle->tRCCfg.nBitRate = 0;
        pJpeHalHandle->tRCCfg.nFrmRateNum = 0;
        pJpeHalHandle->tRCCfg.nFrmRateDen = 0;
    }
    else if (pJpeCfgIn->tRCCfg.eRCMod == JPE_RCMOD_CBR)
    {
        pJpeHalHandle->tRCCfg.nMaxQFactor = pJpeCfgIn->tRCCfg.nMaxQFactor;
        pJpeHalHandle->tRCCfg.nMinQFactor = pJpeCfgIn->tRCCfg.nMinQFactor;
        pJpeHalHandle->tRCCfg.nQScale = 0;
        pJpeHalHandle->tRCCfg.nBitRate = pJpeCfgIn->tRCCfg.nBitRate;
        pJpeHalHandle->tRCCfg.nFrmRateNum = pJpeCfgIn->tRCCfg.nFrmRateNum;
        pJpeHalHandle->tRCCfg.nFrmRateDen = pJpeCfgIn->tRCCfg.nFrmRateDen;
    }
    pJpeHalHandle->tRCCfg.i_qfoffset = pJpeCfgIn->tRCCfg.i_qfoffset;
    pJpeHalHandle->tRCCfg.eRCMod = pJpeCfgIn->tRCCfg.eRCMod;
    memcpy(pJpeHalHandle->tRCCfg.YQTable, pJpeCfgIn->tRCCfg.YQTable, sizeof(pJpeHalHandle->tRCCfg.YQTable));
    memcpy(pJpeHalHandle->tRCCfg.CQTable, pJpeCfgIn->tRCCfg.CQTable, sizeof(pJpeHalHandle->tRCCfg.CQTable));

    pJpeHalHandle->pFlushCache = (int (*)(void *, u32))pJpeCfgIn->pFlushCache;
    pJpeHalHandle->miuidx = pJpeCfgIn->miuidx;

    if (pJpeCfgIn->eInBufMode == VENC_INPUT_IMI || (pJpeCfgIn->tInBuf.nInBufYAddr && pJpeCfgIn->tInBuf.nInBufYSize))
    {
        _JpeSetInBuf(pJpeHalHandle, pJpeCfgIn);
    }
    else
    {
        VEN_DBG("Illegal input buffer addr 0x%08lX, size %ld\n", pJpeCfgIn->tInBuf.nInBufYAddr, pJpeCfgIn->tInBuf.nInBufYSize);
        return JPE_IOC_RET_BAD_INBUF;
    }

    pJpeHalOutBufCfg->nOutBufVirAddr = pJpeCfgIn->tOutBuf.nOutBufVirAddr;
    pJpeHalOutBufCfg->nOutBufPhyAddr = pJpeCfgIn->tOutBuf.nOutBufPhyAddr;
    pJpeHalOutBufCfg->nOutBufSize = pJpeCfgIn->tOutBuf.nOutBufSize;
    pJpeHalOutBufCfg->nPartialNotifySize = pJpeCfgIn->tOutBuf.nPartialNotifySize;
    pJpeHalOutBufCfg->nPartialOffset = 0;
    pJpeHalOutBufCfg->notifyFunc = pJpeCfgIn->tOutBuf.notifyFunc;

    return ret;
}

static JPE_IOC_RET_STATUS_e _GetConf(JpeOpsCB_t *pJpeOpsCB, JpeCfg_t *pJpeCfgOut)
{
    JpeOps_t *pJpeOps = (JpeOps_t *)pJpeOpsCB;
    JpeHalHandle_t *pJpeHalHandle = &pJpeOps->tJpeHalHandle;

    pJpeCfgOut->nCmdqBuf = pJpeHalHandle->tJpeReg.nCmdqBuf;
    pJpeCfgOut->nCmdqCount = pJpeHalHandle->tJpeReg.nCmdqCount;
    pJpeCfgOut->nCmdqMultiCmdCount = pJpeHalHandle->tJpeReg.nCmdqMultiCmdCount;

    pJpeCfgOut->eInBufMode = pJpeHalHandle->nInBufMode;
    pJpeCfgOut->eRawFormat = pJpeHalHandle->nRawFormat;
    pJpeCfgOut->nWidth = pJpeHalHandle->nWidth;
    pJpeCfgOut->nHeight = pJpeHalHandle->nHeight;

    pJpeCfgOut->tRCCfg.eRCMod = pJpeHalHandle->tRCCfg.eRCMod;
    pJpeCfgOut->tRCCfg.nQFactor = pJpeHalHandle->tRCCfg.nQFactor;
    pJpeCfgOut->tRCCfg.nQScale = pJpeHalHandle->tRCCfg.nQScale;
    pJpeCfgOut->tRCCfg.nMaxQFactor = pJpeHalHandle->tRCCfg.nMaxQFactor;
    pJpeCfgOut->tRCCfg.nMinQFactor = pJpeHalHandle->tRCCfg.nMinQFactor;
    pJpeCfgOut->tRCCfg.nBitRate = pJpeHalHandle->tRCCfg.nBitRate;
    pJpeCfgOut->tRCCfg.nFrmRateNum = pJpeHalHandle->tRCCfg.nFrmRateNum;
    pJpeCfgOut->tRCCfg.nFrmRateDen = pJpeHalHandle->tRCCfg.nFrmRateDen;
    memcpy(pJpeCfgOut->tRCCfg.YQTable, pJpeHalHandle->tRCCfg.YQTable, sizeof(pJpeCfgOut->tRCCfg.YQTable));
    memcpy(pJpeCfgOut->tRCCfg.CQTable, pJpeHalHandle->tRCCfg.CQTable, sizeof(pJpeCfgOut->tRCCfg.CQTable));

    pJpeCfgOut->tInBuf.nInBufYAddr = pJpeHalHandle->tJpeHalInBufCfg.nInBufYAddr;
    pJpeCfgOut->tInBuf.nInBufCAddr = pJpeHalHandle->tJpeHalInBufCfg.nInBufCAddr;

    pJpeCfgOut->tOutBuf.nOutBufVirAddr = pJpeHalHandle->tJpeHalOutBufCfg.nOutBufVirAddr;
    pJpeCfgOut->tOutBuf.nOutBufPhyAddr = pJpeHalHandle->tJpeHalOutBufCfg.nOutBufPhyAddr;
    pJpeCfgOut->tOutBuf.nOutBufSize = pJpeHalHandle->tJpeHalOutBufCfg.nOutBufSize;
    pJpeCfgOut->tOutBuf.nPartialNotifySize = pJpeHalHandle->tJpeHalOutBufCfg.nPartialNotifySize;
    pJpeCfgOut->tOutBuf.nJpeOutBitOffset = pJpeHalHandle->tJpeHalOutBufCfg.nJpeOutBitOffset;
    pJpeCfgOut->tOutBuf.notifyFunc = pJpeHalHandle->tJpeHalOutBufCfg.notifyFunc;

    pJpeCfgOut->pFlushCache = (int32(*)(void *, u32))pJpeHalHandle->pFlushCache;

    return JPE_IOC_RET_SUCCESS;
}

/* Bits for one picture; the frame rate counts in whole pictures from one a second on */
static int _JpeTargetBit(JpeRCCfg_t *pRCCfg)
{
    u32 nNum = pRCCfg->nFrmRateNum;
    u32 nDen = pRCCfg->nFrmRateDen ? pRCCfg->nFrmRateDen : 1;
    u64 nBit, nRemainder;

    if (nNum >= nDen)
        return pRCCfg->nBitRate / (nNum / nDen);

    nBit = (u64)pRCCfg->nBitRate * nDen;
    if (nNum)
        nBit = CamOsMathDivU64(nBit, nNum, &nRemainder);

    return min_t(u64, nBit, INT_MAX);
}

static JPE_IOC_RET_STATUS_e _EncBuff(JpeOpsCB_t *pJpeOpsIn)
{
    JPE_IOC_RET_STATUS_e ret = JPE_IOC_RET_SUCCESS;
    JpeOps_t *pJpeOps = (JpeOps_t *)pJpeOpsIn;
    JpeHalHandle_t *pJpeHalHandle = &pJpeOps->tJpeHalHandle;
    int iTargetQFactor;

    if (pJpeHalHandle->tRCCfg.eRCMod == JPE_RCMOD_CBR)
    {
        if (pJpeHalHandle->nFrameNum == 0)
        {
            pJpeHalHandle->tRCCfg.nQFactor = 50;
        }
        else
        {
            int iTargetBit = _JpeTargetBit(&pJpeHalHandle->tRCCfg);

            iTargetQFactor = JpegTargetBit2QFactor(iTargetBit, &pJpeHalHandle->tRCEncParam);
            if (iTargetQFactor == -1)
            {
                if (iTargetBit <= pJpeHalHandle->tRCEncParam.nLastEncBit)
                    pJpeHalHandle->tRCCfg.nQFactor = pJpeHalHandle->tRCCfg.nQFactor - 1;
                else
                    pJpeHalHandle->tRCCfg.nQFactor = pJpeHalHandle->tRCCfg.nQFactor + 1;
            }
            else
                pJpeHalHandle->tRCCfg.nQFactor =
                    iClip3(pJpeHalHandle->tRCCfg.nQFactor - 4, pJpeHalHandle->tRCCfg.nQFactor + 4, iTargetQFactor);
        }
        pJpeHalHandle->tRCCfg.nQFactor =
            iClip3(pJpeHalHandle->tRCCfg.nMinQFactor, pJpeHalHandle->tRCCfg.nMaxQFactor, pJpeHalHandle->tRCCfg.nQFactor);
        pJpeHalHandle->tRCCfg.nQFactor = iClip3(JPE_MIN_QFACTOR, JPE_MAX_QFACTOR, pJpeHalHandle->tRCCfg.nQFactor);
        if (pJpeHalHandle->tRCEncParam.nLastFactor != pJpeHalHandle->tRCCfg.nQFactor)
            pJpeHalHandle->bHeaderEncodeFlag = 1;
    }

    if (pJpeHalHandle->tRCCfg.nQFactor == 0)
    {
        pJpeHalHandle->tRCCfg.nQScale = 75;
    }
    else
    {
        if (pJpeHalHandle->tRCCfg.i_qfoffset)
        {
            pJpeHalHandle->tRCCfg.nQFactor -= pJpeHalHandle->tRCCfg.i_qfoffset;
            pJpeHalHandle->tRCCfg.nQFactor = iClip3(JPE_MIN_QFACTOR, JPE_MAX_QFACTOR, pJpeHalHandle->tRCCfg.nQFactor);
            pJpeHalHandle->bHeaderEncodeFlag = 1;
        }
        pJpeHalHandle->tRCCfg.nQScale = JpegQuality2Scaling(pJpeHalHandle->tRCCfg.nQFactor);
    }

    _JpeSetQTable(pJpeHalHandle);

    VEN_DBG("bHeaderRemove %d; bHeaderEncodeFlag %d\n", pJpeHalHandle->bHeaderRemove, pJpeHalHandle->bHeaderEncodeFlag);

    if (pJpeHalHandle->bHeaderEncodeFlag)
    {
        ret = drv_jpegenc_encoder_HwJpegMarkerInit(pJpeHalHandle);
        if (ret != JPE_IOC_RET_SUCCESS)
        {
            VEN_ERR("drv_jpegenc_encoder_HwJpegMarkerInit() fail\n");
            return ret;
        }
        pJpeHalHandle->bHeaderEncodeFlag = 0;
    }
    else
        pJpeHalHandle->tJpeHalOutBufCfg.nHeaderLen = 0;

    pJpeHalHandle->tJpeHalOutBufCfg.nOutBufPhyAddr += pJpeHalHandle->tJpeHalOutBufCfg.nHeaderLen;
    pJpeHalHandle->tJpeHalOutBufCfg.nOutBufSize -= pJpeHalHandle->tJpeHalOutBufCfg.nHeaderLen;

    return JPE_IOC_RET_SUCCESS;
}

static JPE_IOC_RET_STATUS_e _EncDone(JpeOpsCB_t *pJpeOpsIn, JpeEncOutbuf_t *pEncOutBuf)
{
    JpeOps_t *pJpeOps = (JpeOps_t *)pJpeOpsIn;
    JpeHalHandle_t *pJpeHalHandle = &pJpeOps->tJpeHalHandle;
    JpeRCCfg_t *pRCCfg = &pJpeHalHandle->tRCCfg;
    JpeHalRCEncParam *pRCEncParam = &pJpeHalHandle->tRCEncParam;

    if (pRCCfg->eRCMod == JPE_RCMOD_CBR)
    {
        pRCEncParam->nLastFactor = pRCCfg->nQFactor;
        pRCEncParam->nLastEncBit = pEncOutBuf->nOutputSize * 8;
        pRCEncParam->tHistQBit.nHistEncBit[pRCCfg->nQFactor - 1] = pEncOutBuf->nOutputSize * 8;
    }
    pJpeHalHandle->nFrameNum++;

    return JPE_IOC_RET_SUCCESS;
}

static JPE_IOC_RET_STATUS_e _EncInit(JpeOpsCB_t *pJpeOpsIn)
{
    JpeOps_t *pJpeOps = (JpeOps_t *)pJpeOpsIn;
    JpeHalHandle_t *pJpeHalHandle = &pJpeOps->tJpeHalHandle;

    pJpeHalHandle->nFrameNum = 0;
    memset(&pJpeHalHandle->tRCEncParam, 0, sizeof(JpeHalRCEncParam));

    return JPE_IOC_RET_SUCCESS;
}

JpeOpsCB_t *JpeOpsAcquire(int id)
{
    JpeOpsCB_t *pJpeOpsCB;
    JpeOps_t *pJpeOps;

    pJpeOps = MEM_CALLC(1, sizeof(JpeOps_t));
    pJpeOpsCB = (JpeOpsCB_t *)pJpeOps;
    if (pJpeOpsCB)
    {
        pJpeOpsCB->init = _Init;
        pJpeOpsCB->release = _OpsFree;
        pJpeOpsCB->set_conf = _SetConf;
        pJpeOpsCB->get_conf = _GetConf;
        pJpeOpsCB->jpe_job = _JpeJob;
        pJpeOpsCB->enc_buff = _EncBuff;
        pJpeOpsCB->enc_done = _EncDone;
        pJpeOpsCB->enc_init = _EncInit;

        memset(&pJpeOps->tJpeHalHandle, 0, sizeof(JpeHalHandle_t));

        pJpeOps->tJpeHalHandle.pJpeHeader = MEM_CALLC(1, JPE_HEADER_BUF_SIZE);
        if (!pJpeOps->tJpeHalHandle.pJpeHeader)
        {
            MEM_FREE(pJpeOps);
            return NULL;
        }

        pJpeOps->tJpeHalHandle.tJpeHalOutBufCfg.nHeaderLen = JPE_HEADER_BUF_SIZE;
    }

    return pJpeOpsCB;
}
