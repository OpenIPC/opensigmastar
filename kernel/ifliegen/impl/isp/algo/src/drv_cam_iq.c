#include "isp_macros.h"

int IQ_API_CaliAibnrApply(iq_handle_t *iq_handle, void *pData, MS_U32 u32Size);
int IQ_API_CaliAlscApply(iq_handle_t *iq_handle, void *pData, MS_U32 u32Size);
int IQ_API_CaliAwbApply(iq_handle_t *iq_handle, void *pData, MS_U32 u32Size);
int IQ_API_CaliFpnApply(iq_handle_t *iq_handle, void *pData, MS_U32 u32Size);
int IQ_API_CaliLscApply(iq_handle_t *iq_handle, void *pData, MS_U32 u32Size);
int IQ_API_CaliNeApply(iq_handle_t *iq_handle, void *pData, MS_U32 u32Size);
int IQ_API_CaliObcApply(iq_handle_t *iq_handle, void *pData, MS_U32 u32Size);
int IQ_API_CaliSdcApply(iq_handle_t *iq_handle, void *pData, MS_U32 u32Size);

static const MS_U16 g_gamma[256] = {
    0, 11, 23, 35, 46, 58, 69, 80, 91, 102, 112, 123, 133, 143, 153, 163, 173, 183, 192, 202, 211, 220, 229, 238, 247, 256, 265, 273, 282, 290, 298, 306,
    314, 322, 330, 338, 345, 353, 360, 368, 375, 382, 390, 397, 404, 411, 417, 424, 431, 438, 444, 451, 457, 464, 470, 476, 483, 489, 495, 501, 507, 513,
    520, 526, 532, 538, 543, 549, 554, 560, 565, 570, 575, 580, 585, 590, 595, 600, 605, 609, 614, 619, 623, 628, 632, 636, 641, 645, 649, 654, 658, 662,
    666, 670, 674, 678, 682, 686, 689, 693, 697, 701, 704, 708, 712, 715, 719, 722, 726, 729, 733, 736, 739, 743, 746, 750, 753, 756, 759, 763, 766, 769,
    772, 776, 779, 782, 785, 789, 791, 794, 796, 799, 802, 804, 807, 809, 811, 814, 816, 819, 821, 823, 826, 828, 830, 832, 835, 837, 839, 841, 843, 845,
    848, 850, 852, 854, 856, 858, 860, 862, 864, 866, 868, 870, 871, 873, 875, 877, 879, 881, 883, 884, 886, 888, 890, 892, 893, 895, 897, 899, 900, 902,
    904, 905, 907, 909, 910, 912, 914, 916, 917, 919, 921, 922, 924, 926, 928, 929, 931, 933, 934, 936, 938, 939, 941, 943, 944, 946, 948, 949, 951, 952,
    954, 955, 957, 958, 960, 962, 963, 965, 966, 968, 969, 971, 972, 974, 975, 977, 978, 980, 981, 983, 985, 986, 988, 989, 991, 992, 994, 995, 997, 999,
    1000, 1002, 1004, 1005, 1007, 1009, 1010, 1012, 1014, 1015, 1017, 1019, 1021, 1023,
};
static int g_stbcnt;

MS_S32 DRV_CAM_IQ_SetIQParaInitStatus(iq_handle_t *handle, MS_U8 Flag)
{
    handle->bCheckISPInit = Flag;
    return 0;
}

MS_S32 DRV_CAM_IQ_ResolutionCheck(iq_handle_t *handle)
{
    IqInput_t *pIqInput;

    pIqInput = handle->IqInput;
    if (handle->InputWidth_pre == pIqInput->nCropSizeW && handle->InputHeight_pre == pIqInput->nCropSizeH)
    {
        return 0;
    }
    handle->InputWidth_pre = pIqInput->nCropSizeW;
    handle->InputHeight_pre = pIqInput->nCropSizeH;
    return 1;
}

int DRV_CAM_IQ_PropertyGet(IqInput_t *IqInput, DBG_PROP dbg_ind, MS_U32 val)
{
    return (&IqInput->tIQDebug->IQ_DEBUG_ENABLE_IQ)[dbg_ind];
}

MS_S32 DRV_CAM_IQ_ParaModeGet(iq_handle_t *handle)
{
    MS_U32 *pGainTbl1;

    if (handle->iq_info3a.IQ_ParaMode == E_IQ_PMOD_NIG)
    {
        pGainTbl1 = handle->iq.GainTbl1;
    }
    else
    {
        pGainTbl1 = handle->iq.GainTbl0;
    }
    handle->iq_info3a.GainTbl = pGainTbl1;
    handle->iq_info3a.IRISOTbl = handle->iq.IRISOTbl;
    return 0;
}

int DRV_CAM_IQ_TempIndexCheck(iq_handle_t *handle, MS_U8 *iq_para_code)
{
    MS_U8 i;

    handle->IQAPI20.TEMP_INFO.u8Temperature = handle->IqInput->nChipTemp;
    if (handle->IQAPI20.TEMP.bEnable == E_SS_IQ_TRUE)
    {
        if (abs(handle->IqInput->nChipTemp - handle->ChipTemp_pre) > 1)
        {
            *iq_para_code = IQ_PA_ALL;
            handle->ChipTemp_pre = handle->IqInput->nChipTemp;
        }
        for (i = 0; i < 16; i++)
        {
            if (handle->IqInput->nChipTemp <= handle->IQAPI20.TEMP.u8TemperatureLut[i])
            {
                handle->ChipTemp_ind_now = i;
                break;
            }
        }
        handle->ChipTemp_ind_L = handle->ChipTemp_ind_now == 0 ? 0 : handle->ChipTemp_ind_now - 1;
    }
    return 0;
}

int DRV_CAM_IQ_AlscIndexCheck(iq_handle_t *handle, IQ_AAA_INFO *iq_aaa, SGS_IQ *iq, MS_U8 *iq_para_code)
{
    MS_S16 diffCct[3];
    MS_S16 alscDebounce;
    int i;

    for (i = 0; i < 3; i++)
    {
        if (handle->IQAPI20.ALSC.bEnable == E_SS_IQ_TRUE)
        {
            iq_aaa->cct_thr_alsc[i] = IQCFG_U16(handle->iq_api20.IQ_ALSC[i], IQ_ALSC_CCT_THR);
        }
        else
        {
            iq_aaa->cct_thr_alsc[i] = IQCFG_U16(iq->IQ_ALSC[i], IQ_ALSC_CCT_THR);
        }
    }
    for (i = 0; i < 3; i++)
    {
        diffCct[i] = iq_aaa->cct_thr_alsc[i] - iq_aaa->cct_now;
        diffCct[i] = abs(diffCct[i]);
    }
    if (diffCct[0] <= diffCct[1])
    {
        iq_aaa->cct_ind_alsc_now = 0;
    }
    else if (diffCct[1] <= diffCct[2])
    {
        iq_aaa->cct_ind_alsc_now = 1;
    }
    else
    {
        iq_aaa->cct_ind_alsc_now = 2;
    }
    if (iq_aaa->cct_ind_alsc_pre > 2)
    {
        return -1;
    }
    if (iq_aaa->cct_ind_alsc_pre < iq_aaa->cct_ind_alsc_now)
    {
        alscDebounce = (iq_aaa->cct_thr_alsc[iq_aaa->cct_ind_alsc_pre + 1] - iq_aaa->cct_thr_alsc[iq_aaa->cct_ind_alsc_pre]) * 60 / 100;
        alscDebounce = abs(alscDebounce);
        if (iq_aaa->cct_now - iq_aaa->cct_thr_alsc[iq_aaa->cct_ind_alsc_pre] > alscDebounce)
        {
            iq_aaa->cct_ind_alsc_pre = iq_aaa->cct_ind_alsc_now;
            *iq_para_code = *iq_para_code == IQ_PA_KEEP ? IQ_PA_CCT : IQ_PA_ALL;
        }
        else
        {
            iq_aaa->cct_ind_alsc_now = iq_aaa->cct_ind_alsc_pre;
        }
    }
    else if (iq_aaa->cct_ind_alsc_pre > iq_aaa->cct_ind_alsc_now)
    {
        alscDebounce = (iq_aaa->cct_thr_alsc[iq_aaa->cct_ind_alsc_pre] - iq_aaa->cct_thr_alsc[iq_aaa->cct_ind_alsc_pre - 1]) * 60 / 100;
        alscDebounce = abs(alscDebounce);
        if (iq_aaa->cct_thr_alsc[iq_aaa->cct_ind_alsc_pre] - iq_aaa->cct_now > alscDebounce)
        {
            iq_aaa->cct_ind_alsc_pre = iq_aaa->cct_ind_alsc_now;
            *iq_para_code = *iq_para_code == IQ_PA_KEEP ? IQ_PA_CCT : IQ_PA_ALL;
        }
        else
        {
            iq_aaa->cct_ind_alsc_now = iq_aaa->cct_ind_alsc_pre;
        }
    }
    return 0;
}

void DRV_CAM_IQ_ISOIndexUpdate(iq_handle_t *handle, MS_U32 AEGain, IQ_AAA_INFO *iq_aaa)
{
    MS_U32 isoInd;

    if (handle->iq_info3a.ForceISO == 1)
    {
        isoInd = iq_aaa->ForceISOind;
    }
    else
    {
        for (isoInd = 0; isoInd < 16; isoInd++)
        {
            if (AEGain <= iq_aaa->GainTbl[isoInd])
            {
                break;
            }
        }
    }
    iq_aaa->iso_ind_now = isoInd == 16 ? 15 : isoInd;
    iq_aaa->iq_step_now = AEGain;
}

void DRV_CAM_IQ_TnrPercentValueUpdate(iq_handle_t *handle)
{
    IQ_AAA_INFO *iqInfo3A;
    MS_U32 ind;
    MS_U32 indL;

    iqInfo3A = &handle->iq_info3a;
    ind = iqInfo3A->iq_ind_now;
    indL = ind == 0 ? 0 : ind - 1;
    handle->D3DPercentValue = IQ_CLIP(IQ_UTILITY_MinMaxNormalizationS32(iqInfo3A->iq_step_now, iqInfo3A->GainTbl[indL], iqInfo3A->GainTbl[ind], handle->D3DPercentLUT[indL], handle->D3DPercentLUT[ind]), 0, 100);
}

MS_U8 DRV_CAM_IQ_DefogCalcIndex(iq_handle_t *handle)
{
    MI_ISP_IQ_DummyExAttr_t *pManual;
    MI_ISP_AWB_AVGS *pAwbStatis;
    int i;
    int j;
    int x;
    int index = 0;
    int index1;
    int sumDR = 0;
    int dccnt = 0;
    int blkx;
    int blky;
    int blkDR;
    int blkMeanDC;
    MS_U8 fogCnt = 0;
    MS_U8 fogCnt1 = 0;
    MS_U8 fogStrength = 0;
    MS_U8 yratio;
    MS_U8 xratio;
    MS_U8 avgB;
    MS_U8 avgG;
    MS_U8 avgR;
    MS_U16 blkdc;
    MS_U16 minL;
    MS_U16 maxL;
    MS_U16 histIndx = 0;
    MS_U16 histIndx1;
    MS_U16 fogTh1 = 0;
    MS_U16 fogTh2 = 0;
    MS_U32 pBlkDcSum = 0;
    MS_U32 sumdc;
    MS_U32 sum;
    MS_U32 r = 0;
    MS_U32 g = 0;
    MS_U32 b = 0;
    MS_U32 maxCnt;
    MS_U32 minCnt;

    pManual = &handle->IQAPI20.DUMMY_EX.stManual.stParaAPI;
    if (handle->IqInput->nAwbAvgBlkY != 0 && handle->IqInput->pAwbStatis != NULL)
    {
        for (i = 0; i < handle->IqInput->nAwbAvgBlkX * handle->IqInput->nAwbAvgBlkY; i++)
        {
            pAwbStatis = &handle->IqInput->pAwbStatis[i];
            avgB = IQ_MIN(pAwbStatis->uAvgB * handle->IqInput->nAwbBx1024 >> 10, 255);
            avgG = IQ_MIN(pAwbStatis->uAvgG * handle->IqInput->nAwbGx1024 >> 10, 255);
            avgR = IQ_MIN(pAwbStatis->uAvgR * handle->IqInput->nAwbRx1024 >> 10, 255);
            handle->m_pDC[i] = IQ_MIN(IQ_MIN(avgG, avgB), avgR);
            handle->m_pDR[i] = IQ_MAX(IQ_MAX(avgG, avgB), avgR);
            handle->m_pDM[i] = (avgB + avgG + avgR) / 3;
            if (avgB > avgR && avgB > avgG)
            {
                b++;
            }
            if (avgR > avgG && avgR > avgB)
            {
                r++;
            }
            if (avgG > avgB && avgG > avgR)
            {
                g++;
            }
        }
        xratio = handle->IqInput->nAwbAvgBlkX < 128 ? 16 : handle->IqInput->nAwbAvgBlkX / 8;
        yratio = handle->IqInput->nAwbAvgBlkY < 90 ? 15 : handle->IqInput->nAwbAvgBlkY / 6;
        for (blky = 0; blky < handle->IqInput->nAwbAvgBlkY; blky += yratio)
        {
            for (blkx = 0; blkx < handle->IqInput->nAwbAvgBlkX; blkx += xratio)
            {
                sum = 0;
                sumdc = 0;
                index1 = 0;
                blkdc = 255;
                minL = 255;
                maxL = 0;
                for (j = blky; j < blky + yratio; j++)
                {
                    for (x = blkx; x < blkx + xratio; x++)
                    {
                        sum += handle->m_pDM[j * 128 + x];
                        sumdc += handle->m_pDC[j * 128 + x];
                        blkdc = IQ_MIN(blkdc, handle->m_pDC[j * 128 + x]);
                        minL = IQ_MIN(minL, handle->m_pDR[j * 128 + x]);
                        maxL = IQ_MAX(maxL, handle->m_pDR[j * 128 + x]);
                        index1++;
                    }
                }
                handle->pBlkMeanDC[index] = sumdc / index1;
                handle->pBlkMean[index] = sum / index1;
                handle->pBlkDC[index] = blkdc;
                handle->pBlkDR[index] = IQ_CLIP((g_gamma[maxL] - g_gamma[minL]) >> 2, 0, 255);
                blkDR = handle->pBlkDR[index];
                blkMeanDC = handle->pBlkMeanDC[index];
                sumDR += blkDR;
                if (abs(blkMeanDC - handle->pBlkDC[index]) * 100 / blkMeanDC > 12)
                {
                    dccnt++;
                }
                if (blkDR < pManual->s16DummyEx1[E_DEFOG_INDEX_DRTH2] && blkDR > pManual->s16DummyEx1[E_DEFOG_INDEX_DRTH1])
                {
                    handle->fog_hist[blkMeanDC]++;
                    histIndx++;
                }
                index++;
            }
        }
        for (i = 255, histIndx1 = histIndx; histIndx1 > histIndx * 60 / 100; i--)
        {
            histIndx1 -= handle->fog_hist[i];
            fogTh2 = i;
        }
        for (i = 255, histIndx1 = histIndx; histIndx1 > histIndx * 20 / 100; i--)
        {
            histIndx1 -= handle->fog_hist[i];
            fogTh1 = i;
        }
        for (i = 0; i < index; i++)
        {
            blkDR = handle->pBlkDR[i];
            if (blkDR > pManual->s16DummyEx1[E_DEFOG_INDEX_DRTH2])
            {
                if (handle->pBlkMeanDC[i] >= fogTh1 && handle->pBlkMeanDC[i] <= fogTh2)
                {
                    fogCnt++;
                    pBlkDcSum += IQ_CLIP(pManual->s16DummyEx1[E_DEFOG_INDEX_DRTH2] - blkDR + 127, 0, 127) * handle->pBlkDC[i] / 127;
                }
            }
            else if (blkDR >= pManual->s16DummyEx1[E_DEFOG_INDEX_DRTH1] && handle->pBlkMeanDC[i] >= fogTh1 && handle->pBlkMeanDC[i] <= fogTh2)
            {
                fogCnt++;
                fogCnt1++;
                pBlkDcSum += handle->pBlkDC[i];
            }
        }
        CamOsMemset(handle->fog_hist, 0, 256 * sizeof(MS_U16));
        if (fogCnt != 0 && fogCnt1 >= pManual->s16DummyEx1[E_DEFOG_INDEX_FOGCNTTH])
        {
            fogStrength = IQ_CLIP(90 - sumDR / index, 0, 45) * (pBlkDcSum / fogCnt) / 45;
        }
    }
    if (dccnt < 30)
    {
        maxCnt = IQ_MAX(IQ_MAX(r, g), b);
        minCnt = IQ_MIN(IQ_MIN(r, g), b);
        if (minCnt == 0)
        {
            minCnt = 1;
        }
        if (maxCnt / minCnt < 4)
        {
            handle->iq_info3a.fog_th_now = 0;
            g_stbcnt = 0;
        }
    }
    if (handle->iq_info3a.fog_th_past == (g_gamma[fogStrength] >> 2))
    {
        g_stbcnt++;
        if (g_stbcnt > 50)
        {
            g_stbcnt = 50;
        }
        if (g_stbcnt >= 10)
        {
            handle->iq_info3a.fog_th_now = g_gamma[fogStrength] >> 2;
        }
    }
    else
    {
        g_stbcnt = 0;
    }
    handle->iq_info3a.fog_th_past = g_gamma[fogStrength] >> 2;
    return 0;
}

MS_S32 DRV_CAM_IQ_ISOIndexGet(iq_handle_t *handle)
{
    IQ_AAA_INFO *iqInfo3A;
    MS_BOOL fastMode;
    MS_U32 aeGain;
    MS_U8 iqParaCode = IQ_PA_KEEP;
    MS_S32 j;
    MS_S32 diff;

    iqInfo3A = &handle->iq_info3a;
    fastMode = iqInfo3A->IQ_FastMode;
    aeGain = handle->IqInput->nTotalGain;
    iqInfo3A->AEGain_now = aeGain;
    iqInfo3A->IRRef = handle->IqInput->nIrindex;
    iqInfo3A->iq_ind_past1 = iqInfo3A->iq_ind_now;
    if (iqInfo3A->GainTbl[9] <= iqInfo3A->GainTbl[0])
    {
        return IQ_PA_MISS;
    }
    DRV_CAM_IQ_ISOIndexUpdate(handle, aeGain, iqInfo3A);
    DRV_CAM_IQ_TnrPercentValueUpdate(handle);
    iqInfo3A->iriso_ind_now = 0;
    iqInfo3A->iq_ind_now = iqInfo3A->iso_ind_now;
    if (handle->iq_interp.inter3a == 0)
    {
        if (iqInfo3A->iq_ind_now != iqInfo3A->iq_ind_past1)
        {
            iqParaCode = IQ_PA_ISO;
        }
    }
    else
    {
        diff = iqInfo3A->AEGain_now - iqInfo3A->AEGain_past1;
        diff = abs(diff);
        diff = (diff << 10) / IQ_MIN(iqInfo3A->AEGain_past1, iqInfo3A->AEGain_now);
        if (abs(diff) > handle->iq_interp.inter3a_step)
        {
            iqParaCode = IQ_PA_ISO;
            iqInfo3A->AEGain_past1 = iqInfo3A->AEGain_now;
        }
    }
    handle->iq.present_ind = iqInfo3A->iq_ind_now;
    if (handle->IQAPI20.CCM.bEnable == E_SS_IQ_TRUE)
    {
        for (j = 0; j < 16; j++)
        {
            iqInfo3A->cct_thr[j] = handle->IQAPI20.CCM.stAuto.stParaAPI[j].u16CCTthr;
        }
        iqInfo3A->cct_newLow = 0;
        iqInfo3A->cct_doCheck = 0;
        iqInfo3A->cct_CheckDn = 1;
    }
    else if (iqInfo3A->cct_doCheck == 1 && iqInfo3A->cct_CheckDn == 0)
    {
        for (j = 0; j < 16; j++)
        {
            iqInfo3A->cct_thr[j] = IQCFG_U16(handle->iq.IQ_CCM[0], IQ_CCM_CCT_THR + j * 2);
        }
        iqInfo3A->cct_doCheck = 0;
        iqInfo3A->cct_CheckDn = 1;
    }
    iqInfo3A->cct_now = handle->IqInput->nColorTemp;
    iqInfo3A->cct_now_WB = iqInfo3A->cct_now;
    if (fastMode == 1)
    {
        iqInfo3A->cct_pre = iqInfo3A->cct_now;
        iqInfo3A->cct_smo = iqInfo3A->cct_now;
        iqParaCode = IQ_PA_ALL;
    }
    else
    {
        if (iqInfo3A->cct_now != iqInfo3A->cct_pre)
        {
            iqInfo3A->cct_smo = iqInfo3A->cct_now;
            iqParaCode = iqParaCode == IQ_PA_ISO ? IQ_PA_ALL : IQ_PA_CCT;
        }
        iqInfo3A->cct_pre = iqInfo3A->cct_now;
    }
    if (iqInfo3A->cct_CheckDn == 1)
    {
        for (j = 15; j > 0; j--)
        {
            if (iqInfo3A->cct_smo > iqInfo3A->cct_thr[j - 1] && iqInfo3A->cct_thr[j - 1] < iqInfo3A->cct_thr[j])
            {
                break;
            }
        }
        iqInfo3A->cct_ind_now = j;
        iqInfo3A->cct_doCheck = 1;
        iqInfo3A->cct_CheckDn = 0;
    }
    else
    {
        iqInfo3A->cct_ind_now = 2;
    }
    DRV_CAM_IQ_AlscIndexCheck(handle, iqInfo3A, &handle->iq, &iqParaCode);
    DRV_CAM_IQ_TempIndexCheck(handle, &iqParaCode);
    DRV_CAM_IQ_DefogCalcIndex(handle);
    for (j = 0; j < 16; j++)
    {
        iqInfo3A->fog_th[j] = j == 0 ? 0 : j * 16 - 1;
    }
    for (j = 15; j > 0; j--)
    {
        if (iqInfo3A->fog_th_now <= iqInfo3A->fog_th[j] && iqInfo3A->fog_th_now > iqInfo3A->fog_th[j - 1])
        {
            break;
        }
    }
    iqInfo3A->fog_indx = j;
    handle->IQAPI20.DEFOG_INFO.u8FogIndx = iqInfo3A->fog_indx;
    return iqParaCode;
}

MS_S32 DRV_CAM_IQ_API20TriggerCHK(iq_handle_t *handle)
{
    MS_U8 ret = 0;
    int i;

    for (i = 0; i < E_API20_MAX; i++)
    {
        if (handle->IQAPI20.APITrigger.APICHK[i] == 1)
        {
            ret = 1;
        }
    }
    return ret;
}

MS_S32 DRV_CAM_IQ_API20IPModeUpdate(iq_handle_t *handle)
{
    MS_U16 enArr[4] = {0};
    MS_U8 bEnable;
    MS_U8 apiTrig;
    MS_S32 i;
    MS_S32 j;

    for (i = 0; i < E_BLKMAX; i++)
    {
        bEnable = 0;
        apiTrig = 0;
        for (j = 0; j < E_API20_MAX; j++)
        {
            if ((handle->IP2API[i][j / 32] >> j % 32) & 1)
            {
                bEnable |= IQ_API_EnGet(handle, j, enArr) | handle->IQAPI20.BYPASS.BypassCHK[j];
                apiTrig |= handle->IQAPI20.APITrigger.APICHK[j];
            }
        }
        if (IQ_API_EnGet(handle, E_API20_EFFECT, enArr) == 1 && (i == E_YEE || i == E_ADJUV || i == E_YCUVM10 || i == E_COLORTRANS))
        {
            apiTrig |= handle->IQAPI20.APITrigger.APICHK[E_API20_EFFECT];
        }
        handle->doIPMode[i] = bEnable ? E_IQ_OP_API20 : E_IQ_OP_RUN;
        if (apiTrig)
        {
            handle->doIPTrig[i] |= E_IQ_IP_TRIG_API;
        }
    }
    return 0;
}

MS_S32 DRV_CAM_IQ_IQTrigger(iq_handle_t *handle, MS_U8 mod, MS_U8 ip_ind)
{
    int i;

    if (mod > IQ_PA_MAX)
    {
        return 0;
    }
    if (mod == IQ_PA_MAX)
    {
        handle->iq_info3a.ForceTrig = 0;
        for (i = 0; i < E_BLKMAX; i++)
        {
            handle->doIPForce[i] = E_IQ_OFF;
        }
        return 0;
    }
    handle->iq_info3a.ForceTrig = 1;
    switch (mod)
    {
        case IQ_PA_ALL:
            for (i = 0; i < handle->doALLCnt; i++)
            {
                handle->doIPForce[handle->doALL[i]] = E_IQ_ON;
            }
            break;
        case IQ_PA_ISO:
            for (i = 0; i < handle->doISOCnt; i++)
            {
                handle->doIPForce[handle->doISO[i]] = E_IQ_ON;
            }
            break;
        case IQ_PA_CCT:
            for (i = 0; i < handle->doCCTCnt; i++)
            {
                handle->doIPForce[handle->doCCT[i]] = E_IQ_ON;
            }
            break;
        case IQ_PA_SEL:
            if (ip_ind < E_BLKMAX)
            {
                handle->doIPForce[ip_ind] = E_IQ_ON;
            }
            break;
        default:
            break;
    }
    return 0;
}

MS_S32 DRV_CAM_IQ_SetMirrorFlip(iq_handle_t *handle, char MirrorFlip)
{
    IQ_ORIT orit_cur;

    switch (MirrorFlip)
    {
        case 1:
            orit_cur = E_IQ_ORIT_M0F1R1;
            break;
        case 2:
            orit_cur = E_IQ_ORIT_M1F1R0;
            break;
        case 3:
            orit_cur = E_IQ_ORIT_M1F0R1;
            break;
        case 4:
            orit_cur = E_IQ_ORIT_M1F0R0;
            break;
        case 5:
            orit_cur = E_IQ_ORIT_M0F1R0;
            break;
        case 6:
            orit_cur = E_IQ_ORIT_M0F0R1;
            break;
        case 7:
            orit_cur = E_IQ_ORIT_M1F1R1;
            break;
        default:
            orit_cur = E_IQ_ORIT_M0F0R0;
    }
    handle->orit_cur = orit_cur;
    handle->IspRotate_En = E_IQ_ORIT_M1F0R0 < handle->orit_cur;
    handle->pIQ_IQTrigger(handle, IQ_PA_SEL, E_ALSC);
    handle->pIQ_IQTrigger(handle, IQ_PA_SEL, E_NR3D);
    handle->pIQ_IQTrigger(handle, IQ_PA_SEL, E_PFC);
    return 0;
}

MS_S32 DRV_CAM_IQ_GetIQVersion(iq_handle_t *handle, MS_U32 *Vendor, MS_U32 *Major, MS_U32 *Minor)
{
    char tmpStr[6];
    char *token;
    char *xmlMajorVer;
    char *xmlMinorVer;

    strcpy(tmpStr, "0.1.0");
    token = tmpStr;
    CamOsStrsep(&token, ".");
    xmlMajorVer = CamOsStrsep(&token, ".");
    xmlMinorVer = CamOsStrsep(&token, ".");
    *Vendor = handle->VerInfo_Vendor;
    *Major = CamOsStrtol(xmlMajorVer, NULL, 0);
    *Minor = CamOsStrtol(xmlMinorVer, NULL, 0);
    return 0;
}

MS_S32 DRV_CAM_IQ_SetIQVersion(iq_handle_t *handle, MS_U32 *Vendor, MS_U32 *Major, MS_U32 *Minor)
{
    handle->VerInfo_Vendor = *Vendor;
    return 0;
}

MS_S32 DRV_CAM_IQ_GetIQParaInitStatus(iq_handle_t *handle, MS_BOOL *Flag)
{
    *Flag = handle->bCheckISPInit;
    return 0;
}

MS_S32 DRV_CAM_IQ_SetFastMode(iq_handle_t *handle, MS_BOOL *fastMode)
{
    handle->iq_info3a.IQ_FastMode = *fastMode;
    return 0;
}

MS_S32 DRV_CAM_IQ_GetFastMode(iq_handle_t *handle, MS_BOOL *fastMode)
{
    *fastMode = handle->iq_info3a.IQ_FastMode;
    return 0;
}

MS_S32 DRV_CAM_IQ_SetParaMode(iq_handle_t *handle, IQ_PARA_MODE *ParaModInd)
{
    IQ_PARA_MODE iq_ParaMode;

    iq_ParaMode = *ParaModInd;
    if (E_IQ_PMOD_NIG < iq_ParaMode)
    {
        iq_ParaMode = E_IQ_PMOD_NOR;
    }
    handle->iq_info3a.IQ_ParaMode = iq_ParaMode;
    DRV_CAM_IQ_ParaModeGet(handle);
    return 0;
}

MS_S32 DRV_CAM_IQ_GetParaMode(iq_handle_t *handle, IQ_PARA_MODE *ParaModInd)
{
    *ParaModInd = handle->iq_info3a.IQ_ParaMode;
    return 0;
}

MS_S32 DRV_CAM_IQ_GetIsoInd(iq_handle_t *handle, IQ_ISO *isoind)
{
    *isoind = handle->iq_info3a.iq_ind_now;
    return 0;
}

int DRV_CAM_IQ_SetLookUp(iq_handle_t *handle, MS_U8 ip_ind, MS_U8 isoind, MS_U8 cctind, MS_U8 mod)
{
    IQ_REGSET_IqSetAll(handle, ip_ind, isoind, mod);
    return 0;
}

int DRV_CAM_IQ_TriggerRuntime(iq_handle_t *handle)
{
    MS_U8 isoind;
    int i;
    MS_U32 curHDRRatioTmp;
    MS_U32 curHDRRatioIsoIdx;
    MS_U32 curIqStepNow;
    u64 nRemainder;
    u64 nDividend;

    isoind = handle->iq_info3a.iq_ind_now;
    for (i = 0; i < E_BLKMAX; i++)
    {
        if (handle->doIPTrig[i] != E_IQ_IP_TRIG_KEEP)
        {
            if ((i == E_NR3D || i == E_DPC || i == E_GE || i == E_RGBIR || i == E_SPIKENR || i == E_SDC) && handle->IqInput->nMode == IQ_MODE_HDR && handle->uNEHdrIsoIndexEn == 1)
            {
                curIqStepNow = handle->iq_info3a.iq_step_now;
                nRemainder = 0;
                nDividend = (u64)handle->u4CurHDRRatioVal[0] * curIqStepNow + 0x2000;
                handle->iq_info3a.iq_step_now = IQ_CLIP((MS_U32)CamOsMathDivU64(nDividend, 0x4000, &nRemainder), 0x400, 0x3fffffff);
                curHDRRatioIsoIdx = 0;
                for (curHDRRatioTmp = (handle->u4CurHDRRatioVal[0] - 1) >> 14; curHDRRatioTmp != 0; curHDRRatioTmp >>= 1)
                {
                    curHDRRatioIsoIdx++;
                }
                IQ_REGSET_IqSetAll(handle, i, IQ_MIN(curHDRRatioIsoIdx + isoind, 15), handle->doIPMode[i]);
                handle->iq_info3a.iq_step_now = curIqStepNow;
            }
            else
            {
                IQ_REGSET_IqSetAll(handle, i, isoind, handle->doIPMode[i]);
            }
        }
        handle->doIPTrig[i] = E_IQ_IP_TRIG_KEEP;
    }
    return 0;
}

int DRV_CAM_IQ_TriggerApi(iq_handle_t *handle)
{
    int i;
    MS_U32 isoind;

    isoind = handle->iq_info3a.iq_ind_now;
    DRV_CAM_IQ_API20IPModeUpdate(handle);
    for (i = 0; i < 82; i++)
    {
        if (handle->IQAPI20.APITrigger.APICHK[i] == 1)
        {
            IQ_API_SetAll(handle, i, isoind);
        }
        handle->IQAPI20.APITrigger.APICHK[i] = 0;
    }
    return 0;
}

int DRV_CAM_IQ_TriggerForce(iq_handle_t *handle)
{
    int i;

    if (handle->iq_info3a.ForceTrig != 0)
    {
        for (i = 0; i < 69; i++)
        {
            if (handle->doIPForce[i] == E_IQ_ON)
            {
                handle->doIPTrig[i] |= E_IQ_IP_TRIG_FROCE;
            }
        }
    }
    handle->pIQ_IQTrigger(handle, IQ_PA_MAX, E_BLKMAX);
    return 0;
}

static int _DRV_CAM_IQ_TriggerInit(iq_handle_t *handle)
{
    MS_U8 isoind;
    int i;

    isoind = handle->iq_info3a.iq_ind_now;
    IQ_REGSET_IqSetInit(handle);
    for (i = 0; i < E_BLKMAX; i++)
    {
        IQ_REGSET_IqSetAll(handle, i, isoind, E_IQ_OP_TUN);
    }
    return 0;
}

int DRV_CAM_IQ_ParamSetSwitch(iq_handle_t *handle, MS_U8 CHG_MOD, MS_U8 ip_ind)
{
    MS_U8 i;

    switch (CHG_MOD)
    {
        case IQ_PA_ALL:
            for (i = 0; i < handle->doALLCnt; i++)
            {
                handle->doIPTrig[handle->doALL[i]] |= E_IQ_IP_TRIG_ALL;
            }
            break;
        case IQ_PA_ISO:
            for (i = 0; i < handle->doISOCnt; i++)
            {
                handle->doIPTrig[handle->doISO[i]] |= E_IQ_IP_TRIG_ISO;
            }
            break;
        case IQ_PA_CCT:
            for (i = 0; i < handle->doCCTCnt; i++)
            {
                handle->doIPTrig[handle->doCCT[i]] |= E_IQ_IP_TRIG_CCT;
            }
            break;
        case IQ_PA_SEL:
            handle->doIPTrig[ip_ind] |= E_IQ_IP_TRIG_SEL;
            break;
        case IQ_PA_INIT:
            for (i = 0; i < E_BLKMAX; i++)
            {
                handle->doIPTrig[i] |= E_IQ_IP_TRIG_INIT;
            }
            _DRV_CAM_IQ_TriggerInit(handle);
            return 0;
        case IQ_PA_SKIP:
            return 0;
        default:
            break;
    }
    DRV_CAM_IQ_TriggerRuntime(handle);
    return 0;
}

int DRV_CAM_IQ_GetParamFromCfg(iq_handle_t *handle)
{
    DRV_IQ_RWCFG_GetCfgByEnum(handle->IqDbgBuf, E_DBG_IQ_INFO_CHIP_VER, handle);
    DRV_IQ_RWCFG_GetCfgByEnum(handle->IqDbgBuf, E_DBG_IQ_INFO_GAIN_TBL0, handle->iq.GainTbl0);
    DRV_IQ_RWCFG_GetCfgByEnum(handle->IqDbgBuf, E_DBG_IQ_INFO_GAIN_TBL1, handle->iq.GainTbl1);
    DRV_IQ_RWCFG_GetCfgByEnum(handle->IqDbgBuf, E_DBG_IQ_INFO_EXTEND_ISO_IND, &handle->iq.Use_extend_iso_ind);
    DRV_IQ_RWCFG_GetCfgByEnum(handle->IqDbgBuf, E_DBG_IQ_INFO_ISO_IND, &handle->iq.present_ind);
    DRV_IQ_RWCFG_GetCfgByEnum(handle->IqDbgBuf, E_DBG_IQ_INFO_IRISO_TBL, handle->iq.IRISOTbl);
    DRV_CAM_IQ_ParaModeGet(handle);
    DRV_CAM_IQ_ISOIndexGet(handle);
    CamOsMemcpy(&handle->iq_sub.GainTbl, handle->iq_info3a.GainTbl + (u8)handle->iq_info3a.iq_ind_now, 4);
    DRV_CAM_IQ_ParamSetSwitch(handle, 6, E_BLKMAX);
    handle->iq_info3a.IQ_OpMode = 0;
    return 0;
}

static MS_S32 _DRV_CAM_IQ_Bezier(MS_S32 t, MS_S32 start, MS_S32 ctrl, MS_S32 end)
{
    MS_S32 inv = 128 - t;

    return IQ_UTILITY_Exp(inv, 2) * start + t * inv * ctrl * 2 + IQ_UTILITY_Exp(t, 2) * end;
}

void DRV_CAM_IQ_InitParameters(iq_handle_t *handle)
{
    MS_U32 j;
    int i;
    MS_U32 nCropSizeH;
    int cstMax;
    int cstMin;
    MS_S32 d3dPercentLUTInit[16] = {30, 35, 40, 45, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50};
    INTP_LUT_IQ wdrCurveKeepLumaLutInit = {
        .u2NumOfPoints = 16,
        .i4Y = {0x8000, 0x8000, 0x8000, 0x8000, 0x8000, 0x8000, 0x8000, 0x8000, 0x8000, 0x8000, 0x8000, 0x8000, 0x8000, 0x8000, 0x8000, 0x8000},
        .i4X = {1024, 2048, 0x1000, 0x2000, 0x4000, 0x8000, 0x10000, 0x20000, 0x40000, 0x80000, 0x100000, 0x200000, 0x400000, 0x800000, 0x1000000, 0x2000000},
    };

    IQ_REGSET_InitTriggerMode(handle);
    handle->iq_info3a.AEGain_now = 0x400;
    handle->iq_info3a.cct_ind_now = 1;
    handle->iq_info3a.cct_ind_alsc_pre = 1;
    handle->iq_info3a.cct_ind_alsc_now = 1;
    handle->iq_info3a.cct_pre = 5000;
    handle->iq_info3a.cct_smo = 5000;
    handle->iq_info3a.cct_now = 5000;
    handle->iq_info3a.cct_now_WB = 5000;
    handle->iq_info3a.cct_thr[0] = 0x9c4;
    handle->iq_info3a.cct_thr[1] = 0xdac;
    handle->iq_info3a.cct_thr[2] = 6000;
    handle->iq_info3a.iq_ind_now = 0;
    handle->iq_info3a.iq_ind_past1 = 0;
    handle->iq_info3a.ir_ind_now = 0;
    handle->iq_info3a.iso_ind_now = 0;
    handle->iq_info3a.iriso_ind_now = 0;
    handle->iq_info3a.cct_newLow = 0;
    for (i = 0; i < 13; i++)
    {
        handle->iq_info3a.cct_thr[i + 3] = 0;
    }
    for (j = 0; j < 16; j++)
    {
        handle->iq_info3a.cct_indm[j] = j;
    }
    for (i = 0; i < 32; i++)
    {
        handle->iq_info3a.cct_smooth[i] = 0;
    }
    handle->iq_info3a.cct_doCheck = 1;
    handle->iq_info3a.cct_CheckDn = 0;
    for (i = 0; i < 16; i++)
    {
        handle->iq_info3a.fog_th[i] = 0;
    }
    handle->iq_info3a.fog_th_now = 0;
    handle->iq_info3a.fog_th_past = 0;
    handle->iq_info3a.fog_indx = 0;
    handle->iq_info3a.fog_indx_past = 0;
    handle->iq_info3a.IQ_OpMode = 1;
    handle->iq_info3a.IQ_FastMode = 0;
    handle->iq_info3a.ForceISO = 0;
    handle->iq_info3a.ForceISOind = 0;
    handle->iq_info3a.ForceTrig = 0;
    handle->iq_info3a.IQ_ParaMode = E_IQ_PMOD_NOR;
    handle->iq_info3a.IQ_ApiMode = E_IQ_API_20;
    handle->iq_info3a.AEGain_past1 = 0x400;
    handle->iq_info3a.ForceTrigId = E_BLKMAX;
    handle->frameCnt = 0;
    handle->InputWidth_pre = handle->IqInput->nCropSizeW;
    nCropSizeH = handle->IqInput->nCropSizeH;
    handle->PreTotalGain = 0x400;
    handle->PreShutter = 300;
    handle->uEnWBGCheckTNRReconverge = 0;
    handle->PreBV = 500000;
    handle->bEnTNRIncrease = 0;
    handle->bEnTNRIncreaseDebugMsg = 0;
    handle->uTNRIncreaseCnt = 0;
    handle->uTNRIncreaseCntThr = 1;
    handle->D3DPercentValue = d3dPercentLUTInit[0];
    handle->InputHeight_pre = nCropSizeH;
    handle->uTNRMotLutIncreaseCnt = 0;
    handle->uTNRMotLutIncreaseCntThr = 10;
    handle->uTNRMotLutIdx = 0;
    handle->uHistwM2SSmoCnt = 16;
    handle->D3DCount = 0;
    handle->D3DCounterThr = 3;
    CamOsMemcpy(handle->D3DPercentLUTInit, d3dPercentLUTInit, sizeof(handle->D3DPercentLUTInit));
    CamOsMemcpy(handle->D3DPercentLUT, d3dPercentLUTInit, sizeof(handle->D3DPercentLUT));
    handle->bIsUpdateHDRRatio = 1;
    handle->u4CurHDRRatioVal[0] = 0x4000;
    handle->u4PreHDRRatioVal[0] = 0x4000;
    handle->u4CurTotalHDRRatioVal = 0x4000;
    handle->u4KeepTotalHDRRatioVal = 0x4000;
    CamOsMemcpy(&handle->strWDRCurveKeepLumaLUT, &wdrCurveKeepLumaLutInit, sizeof(INTP_LUT_IQ));
    CamOsMemcpy(&handle->strWDRCurveKeepLumaInitLUT, &wdrCurveKeepLumaLutInit, sizeof(INTP_LUT_IQ));
    handle->u4WDRCurveKeepLuma = IQ_CLIP(IQ_UTILITY_InterpLutIq(handle->strWDRCurveKeepLumaLUT, handle->u4CurTotalHDRRatioVal), 0, 0xffff);
    handle->uALSCTblW = 27;
    handle->uALSCTblH = 17;
    IQ_REGSET_InitIPstatus(handle);
    if (handle->IqDbgBuf == NULL)
    {
        CamOsPrintf("[Warning] IQ Init Parameter - load cfg handle is Null pointer.\r\n");
    }
    else
    {
        DRV_CAM_IQ_GetParamFromCfg(handle);
    }
    IQ_API_InitParameters(handle, &handle->IQAPI20);
    DRV_CAM_IQ_API20IPModeUpdate(handle);
    CamOsMemcpy(&handle->iq_sub.GainTbl, handle->iq.GainTbl0 + (u8)handle->iq_info3a.iq_ind_now, 4);
    IQ_REGSET_IqSetAll(handle, E_ITP, 0, 1);
    handle->pIQ_IQTrigger(handle, IQ_PA_MAX, E_BLKMAX);
    for (i = 0; i < 256; i++)
    {
        if (i == 255)
        {
            handle->GAMA_BUFF.CstMAXI3[255] = 1023;
            handle->GAMA_BUFF.CstMINI3[255] = 1023;
        }
        else if (i == 0)
        {
            handle->GAMA_BUFF.CstMAXI3[0] = 0;
            handle->GAMA_BUFF.CstMINI3[0] = 0;
        }
        else
        {
            if (i < 128)
            {
                cstMax = _DRV_CAM_IQ_Bezier(i, 0, 100, 512);
                cstMin = _DRV_CAM_IQ_Bezier(i, 0, 400, 512);
            }
            else
            {
                cstMax = _DRV_CAM_IQ_Bezier(i - 128, 512, 920, 1023);
                cstMin = _DRV_CAM_IQ_Bezier(i - 128, 512, 640, 1023);
            }
            handle->GAMA_BUFF.CstMAXI3[i] = cstMax >> 14;
            handle->GAMA_BUFF.CstMINI3[i] = cstMin >> 14;
        }
    }
    handle->VerInfo_Vendor = 0;
    handle->u2WDRCurveSkipCnt = 0;
    handle->u2WDRStrIncreaseCnt = 0;
    handle->u2WDRKeepLocalStr = 0;
    handle->u2HDRStrIncreaseCnt = 0;
    handle->u2HDRStrDecreaseCnt = 0;
    handle->uWDRBg1NumW = 16;
    handle->uWDRBg1NumH = 9;
    handle->uWDRBg2Ly2NumW = 80;
    handle->uWDRBg2Ly2NumH = 45;
    handle->uFCurveSmoIndexP0 = 0;
    handle->uWDRBg2Ly3NumW = 80;
    handle->uWDRBg2Ly3NumH = 45;
    handle->uFCurveSmoIndexP1 = 31;
    handle->uFCurveSmoIndexP2 = 63;
    handle->uLogOutputMode = E_IQ_LOG_MODE_NORMALIZE_UPPER_RATIOBASE;
    handle->u4FCurveMaxRatio = 0x10000;
    handle->uEnLogDebugMsg = 0;
    handle->uNEHdrIsoIndexEn = 0;
    handle->u2LogOutputRatioBase = 16;
    handle->uEnInsideWDRCurve2 = 1;
    handle->uFCurveSmoEnInit = 0;
    DRV_IQ_RWCFG_GetCfgByEnum(handle->IqDbgBuf, E_DBG_IQ_YUVGAMA_EN, &handle->bYUVGammaEnInit);
    handle->AwbStableRGain = 0x400;
    handle->AwbStableGGain = 0x400;
    handle->AwbStableBGain = 0x400;
    handle->u8AIWDR_Scope = 4;
    handle->u8AIWDR_Sigma_6 = 7;
    handle->u8AIWDR_Sigma_1 = 2;
    IQ_REGSET_InitParameters(handle);
}

void DRV_CAM_IQ_InitFuncPtr(iq_handle_t *handle)
{
    handle->pIQ_GetIQVersion = DRV_CAM_IQ_GetIQVersion;
    handle->pIQ_SetIQVersion = DRV_CAM_IQ_SetIQVersion;
    handle->pIQ_GetIQParaInitStatus = DRV_CAM_IQ_GetIQParaInitStatus;
    handle->pIQ_GetIsoInd = DRV_CAM_IQ_GetIsoInd;
    handle->pIQ_IQTrigger = DRV_CAM_IQ_IQTrigger;
    handle->pIQ_SetParaMode = DRV_CAM_IQ_SetParaMode;
    handle->pIQ_GetParaMode = DRV_CAM_IQ_GetParaMode;
    handle->pIQ_SetFastMode = DRV_CAM_IQ_SetFastMode;
    handle->pIQ_GetFastMode = DRV_CAM_IQ_GetFastMode;
    handle->pIQ_SetMirrorFlip = DRV_CAM_IQ_SetMirrorFlip;
    handle->pIQ_API_Cali_OBC_Apply = IQ_API_CaliObcApply;
    handle->pIQ_API_Cali_ALSC_Apply = IQ_API_CaliAlscApply;
    handle->pIQ_API_Cali_LSC_Apply = IQ_API_CaliLscApply;
    handle->pIQ_API_Cali_SDC_Apply = IQ_API_CaliSdcApply;
    handle->pIQ_API_Cali_AWB_Apply = IQ_API_CaliAwbApply;
    handle->pIQ_API_Cali_NE_Apply = IQ_API_CaliNeApply;
    handle->pIQ_API_Cali_FPN_Apply = IQ_API_CaliFpnApply;
    handle->pIQ_API_Cali_AIBNR_Apply = IQ_API_CaliAibnrApply;
}

static void _DRV_CAM_IQ_InputDropFrameRefs(iq_handle_t *handle)
{
    handle->IqInput->tAvgs = NULL;
    handle->IqInput->pAwbStatis = NULL;
    handle->IqInput->pHdrStats = NULL;
    handle->IqInput->splitInfo.blks = NULL;
}

MS_S32 DoIq(IqCfgHandle pHandle, IqInput_t *input_param, IqOutput_t *output_param)
{
    MS_U32 nCurHDRRatio;
    MS_U32 sensorExpRatio;
    iq_handle_t *handle = pHandle;
    MS_U8 triMode;
    MS_U8 doForceTrig;
    MS_U8 apiTrig;

    if (handle->bCheckISPInit != E_IQ_ON)
    {
        return 0;
    }
    handle->MloadShd = &output_param->tMload;
    CamOsMemcpy(handle->IqInput, input_param, sizeof(IqInput_t));
    handle->IspRegShd = &output_param->tIsp;
    handle->pColorToGrayFlag = &output_param->nColorToGrayFlag;
    handle->pGrayToColorFlag = &output_param->nGrayToColorFlag;
    handle->pISPPosition = &output_param->nISPPosition;
    handle->frameCnt = input_param->nFrameCount;
    handle->bIsUpdateHDRRatio = 0;
    sensorExpRatio = IQCFG_U16(handle->iq_sub.IQ_HDR, IQ_HDR_SENSOR_EXP_RATIO);
    handle->u4CurHDRRatioVal[0] = sensorExpRatio;
    if (sensorExpRatio < 0x400)
    {
        sensorExpRatio = 0x400;
    }
    handle->u4CurTotalHDRRatioVal = sensorExpRatio;
    if (input_param->nInit == 1)
    {
        IQ_REGSET_InitParameters(handle);
    }
    doForceTrig = handle->iq_info3a.ForceTrig;
    if (doForceTrig == 1)
    {
        DRV_CAM_IQ_TriggerForce(handle);
    }
    apiTrig = DRV_CAM_IQ_API20TriggerCHK(handle);
    if (apiTrig == 1 && handle->IQGroupHold == 0)
    {
        DRV_CAM_IQ_TriggerApi(handle);
    }
    triMode = DRV_CAM_IQ_ISOIndexGet(handle);
    if (DRV_CAM_IQ_ResolutionCheck(handle) == 1)
    {
        triMode = 1;
    }
    if (doForceTrig != 1 && apiTrig != 1 && triMode == 0)
    {
        triMode = 8;
    }
    IQ_REGSET_IqSetNeMode(handle);
    DRV_CAM_IQ_ParamSetSwitch(handle, triMode, E_BLKMAX);
    IQ_REGSET_DoIQ(handle);
    nCurHDRRatio = IQ_MIN(input_param->nCurHDRRatio[0], 0x80000);
    if (nCurHDRRatio < 0x400)
    {
        nCurHDRRatio = 0x400;
    }
    output_param->u32HDRExpRatio[0] = nCurHDRRatio;
    nCurHDRRatio = IQ_MIN(input_param->nCurHDRRatio[1], 0x40000);
    if (nCurHDRRatio < 0x400)
    {
        nCurHDRRatio = 0x400;
    }
    output_param->u32HDRExpRatio[1] = nCurHDRRatio;
    _DRV_CAM_IQ_InputDropFrameRefs(handle);
    return 0;
}

static MS_S16 _DRV_CAM_IQ_AibnrRatioClip(MS_S16 ratio)
{
    if (ratio >= 200)
    {
        return 200;
    }
    return ratio < 0 ? 100 : ratio;
}

MS_S32 DoIqPerFrame(IqCfgHandle pHandle, IqInput_t *input_param, IqOutput_t *output_param)
{
    iq_handle_t *handle = pHandle;
    MS_U16 simgaTbl[11] = {2949, 3440, 3932, 4095, 4915, 5898, 6881, 7864, 9864, 11864, 13864};
    DrvIspShd_t *pIspShd;
    ISP_AiBnrCtrlParamInfo_t *pAibnrInfo;
    MI_ISP_IQ_ObcParam_t *pObcL;
    MI_ISP_IQ_ObcParam_t *pObcR;
    MI_ISP_IQ_ObcParam_t *pObcManual;
    MI_U8 uKsCurveIndex;
    MS_U8 isoind;
    MS_U8 indL;
    MS_S16 ratioK = 100;
    MS_S16 ratioS = 100;
    MS_S16 ratioSByTemp;
    MS_S16 ratioSByTempSel;
    MS_U32 gL;
    MS_U32 g;
    MS_U32 gR;
    MS_U32 temp;
    INTP_LUT ratioSLut;
    int i;
    int j;

    if (handle->bCheckISPInit != E_IQ_ON)
    {
        return 0;
    }
    CamOsMemcpy(handle->IqInput, input_param, sizeof(IqInput_t));
    handle->IspRegShd = &output_param->tIsp;
    handle->MloadShd = &output_param->tMload;
    handle->pISPPosition = &output_param->nISPPosition;
    handle->frameCnt = input_param->nFrameCount;
    isoind = handle->iq_info3a.iq_ind_now;
    pIspShd = &output_param->tIsp;
    if (handle->bIsUpdateHDRRatio == 1)
    {
        handle->u4CurHDRRatioVal[0] = IQCFG_U16(handle->iq_sub.IQ_HDR, IQ_HDR_SENSOR_EXP_RATIO);
        handle->u4CurTotalHDRRatioVal = IQ_MAX(handle->u4CurHDRRatioVal[0], 0x400);
    }
    DRV_CAM_IQ_ISOIndexUpdate(handle, input_param->nTotalGain, &handle->iq_info3a);
    DRV_CAM_IQ_TnrPercentValueUpdate(handle);
    IQ_REGSET_DoIQPerFrame(handle);
    if (handle->bIsUpdateHDRRatio == 1)
    {
        output_param->u32HDRExpRatio[0] = IQ_CLIP(handle->u4CurHDRRatioVal[0], 0x400, 0x80000);
        output_param->u32HDRExpRatio[1] = IQ_CLIP(handle->u4CurHDRRatioVal[1], 0x400, 0x40000);
    }
    handle->u4PreHDRRatioVal[0] = handle->u4CurHDRRatioVal[0];
    handle->u4PreHDRRatioVal[1] = handle->u4CurHDRRatioVal[1];
    handle->bIsUpdateHDRRatio = 1;
    handle->IQAPI20.AIWDR_FINE_INFO.u8Scope = handle->u8AIWDR_Scope;
    handle->IQAPI20.AIWDR_FINE_INFO.u8ScopeMax = 6;
    handle->IQAPI20.AIWDR_FINE_INFO.u16Sigma6 = simgaTbl[handle->u8AIWDR_Sigma_6];
    handle->IQAPI20.AIWDR_FINE_INFO.u16Sigma6Max = 13864;
    handle->IQAPI20.AIWDR_FINE_INFO.u16Sigma1 = simgaTbl[handle->u8AIWDR_Sigma_1];
    handle->IQAPI20.AIWDR_FINE_INFO.u16Sigma1Max = 13864;
    pIspShd->Shd.u8AIWDR_Scope = handle->IQAPI20.AIWDR_FINE_INFO.u8Scope;
    pIspShd->Shd.u8AIWDR_ScopeMax = handle->IQAPI20.AIWDR_FINE_INFO.u8ScopeMax;
    pIspShd->Shd.u16AIWDR_Sigma6 = handle->IQAPI20.AIWDR_FINE_INFO.u16Sigma6;
    pIspShd->Shd.u16AIWDR_Sigma6Max = handle->IQAPI20.AIWDR_FINE_INFO.u16Sigma6Max;
    pIspShd->Shd.u16AIWDR_Sigma1 = handle->IQAPI20.AIWDR_FINE_INFO.u16Sigma1;
    pIspShd->Shd.u16AIWDR_Sigma1Max = handle->IQAPI20.AIWDR_FINE_INFO.u16Sigma1Max;
    _DRV_CAM_IQ_InputDropFrameRefs(handle);
    if (input_param->nAibnrMode == 0)
    {
        return 0;
    }
    indL = isoind == 0 ? 0 : isoind - 1;
    gL = handle->iq_info3a.GainTbl[indL];
    g = handle->iq_info3a.iq_step_now;
    gR = handle->iq_info3a.GainTbl[isoind];
    CamOsMemcpy(&pIspShd->Shd.CUS_AIBNR_INFO, &handle->IQAPI20.AIBNR_CUST_PARAM, sizeof(ISP_CustomAiBnrInfo_t));
    uKsCurveIndex = IQ_UTILITY_SelectKSRangeIndex(handle->IqInput->nTotalGain * 100 / handle->IqInput->nIspGain, handle->IQAPI20.AIBNR_INFO.s32KSCurveNode);
    pIspShd->Shd.isp_pre_gain = handle->nPreGain;
    pIspShd->Shd.isp_post_gain = handle->nPostGain;
    pAibnrInfo = &pIspShd->Shd.AIBNR_INFO;
    if (handle->IQAPI20.AIBNR_OBC.bEnable != E_SS_IQ_TRUE)
    {
        pAibnrInfo->uint16AiBnrObcR = 0;
        pAibnrInfo->uint16AiBnrObcGr = 0;
        pAibnrInfo->uint16AiBnrObcGb = 0;
        pAibnrInfo->uint16AiBnrObcB = 0;
    }
    else if (handle->IQAPI20.AIBNR_OBC.enOpType == E_SS_IQ_OP_TYP_AUTO)
    {
        pObcL = &handle->IQAPI20.AIBNR_OBC.stAuto.stParaAPI[indL];
        pObcR = &handle->IQAPI20.AIBNR_OBC.stAuto.stParaAPI[isoind];
        pAibnrInfo->uint16AiBnrObcR = IQ_MIN(IQ_UTILITY_IqParaInter(0, 1, g, gL, gR, pObcL->u16ValR, pObcR->u16ValR), 0x1fff);
        pAibnrInfo->uint16AiBnrObcGb = IQ_MIN(IQ_UTILITY_IqParaInter(0, 1, g, gL, gR, pObcL->u16ValGb, pObcR->u16ValGb), 0x1fff);
        pAibnrInfo->uint16AiBnrObcGr = IQ_MIN(IQ_UTILITY_IqParaInter(0, 1, g, gL, gR, pObcL->u16ValGr, pObcR->u16ValGr), 0x1fff);
        pAibnrInfo->uint16AiBnrObcB = IQ_MIN(IQ_UTILITY_IqParaInter(0, 1, g, gL, gR, pObcL->u16ValB, pObcR->u16ValB), 0x1fff);
    }
    else
    {
        pObcManual = &handle->IQAPI20.AIBNR_OBC.stManual.stParaAPI;
        pAibnrInfo->uint16AiBnrObcR = IQ_MIN(pObcManual->u16ValR, 0x1fff);
        pAibnrInfo->uint16AiBnrObcGr = IQ_MIN(pObcManual->u16ValGr, 0x1fff);
        pAibnrInfo->uint16AiBnrObcGb = IQ_MIN(pObcManual->u16ValGb, 0x1fff);
        pAibnrInfo->uint16AiBnrObcB = IQ_MIN(pObcManual->u16ValB, 0x1fff);
    }
    if (handle->IQAPI20.DUMMY.bEnable == E_SS_IQ_TRUE)
    {
        if (handle->IQAPI20.DUMMY.enOpType == E_SS_IQ_OP_TYP_AUTO)
        {
            ratioK = IQ_UTILITY_IqParaInter(0, 1, g, gL, gR, _DRV_CAM_IQ_AibnrRatioClip(handle->IQAPI20.DUMMY.stAuto.stParaAPI[indL].s16Dummy1[E_K_RATIO]), _DRV_CAM_IQ_AibnrRatioClip(handle->IQAPI20.DUMMY.stAuto.stParaAPI[isoind].s16Dummy1[E_K_RATIO]));
            ratioS = IQ_UTILITY_IqParaInter(0, 1, g, gL, gR, _DRV_CAM_IQ_AibnrRatioClip(handle->IQAPI20.DUMMY.stAuto.stParaAPI[indL].s16Dummy1[E_S_RATIO]), _DRV_CAM_IQ_AibnrRatioClip(handle->IQAPI20.DUMMY.stAuto.stParaAPI[isoind].s16Dummy1[E_S_RATIO]));
            temp = 40;
            ratioSByTemp = 100;
            ratioSByTempSel = handle->IQAPI20.DUMMY.stAuto.stParaAPI[0].s16Dummy1[E_S_RATIO_BY_TEMP_SEL];
            if (ratioSByTempSel == 1 || ratioSByTempSel == 2)
            {
                j = 0;
                for (i = 0; i < 16; i++)
                {
                    if (handle->IQAPI20.DUMMY.stAuto.stParaAPI[i].s16Dummy1[E_S_RATIO_BY_TEMP_X] >= 0 && handle->IQAPI20.DUMMY.stAuto.stParaAPI[i].s16Dummy1[E_S_RATIO_BY_TEMP_Y] >= 0)
                    {
                        ratioSLut.i4X[j] = IQ_MIN(handle->IQAPI20.DUMMY.stAuto.stParaAPI[i].s16Dummy1[E_S_RATIO_BY_TEMP_X], 200);
                        ratioSLut.i4Y[j] = IQ_MIN(handle->IQAPI20.DUMMY.stAuto.stParaAPI[i].s16Dummy1[E_S_RATIO_BY_TEMP_Y], 200);
                        j++;
                    }
                }
                ratioSLut.u2NumOfPoints = j;
                temp = ratioSByTempSel == 1 ? handle->IqInput->nChipTemp : handle->IqInput->nSensorTemp;
                if (j != 0)
                {
                    ratioSByTemp = IQ_UTILITY_InterpLut(ratioSLut, temp);
                    ratioS = ratioSByTemp * ratioS / 100;
                }
            }
            if (handle->IQAPI20.DUMMY.bLogEn == E_SS_IQ_TRUE)
            {
                CamOsPrintf("[%s] Auto ratio_k = %d, ratio_s = %d\n", __FUNCTION__, ratioK, ratioS);
                CamOsPrintf("[%s] temp = %d, ratio_s = %d\n", __FUNCTION__, temp, ratioSByTemp);
            }
        }
        else
        {
            ratioK = _DRV_CAM_IQ_AibnrRatioClip(handle->IQAPI20.DUMMY.stManual.stParaAPI.s16Dummy1[E_K_RATIO]);
            ratioS = _DRV_CAM_IQ_AibnrRatioClip(handle->IQAPI20.DUMMY.stManual.stParaAPI.s16Dummy1[E_S_RATIO]);
            if (handle->IQAPI20.DUMMY.bLogEn == E_SS_IQ_TRUE)
            {
                CamOsPrintf("[%s] Manual ratio_k = %d, ratio_s = %d\n", __FUNCTION__, ratioK, ratioS);
            }
        }
    }
    pAibnrInfo->uint8AkFixed = handle->IQAPI20.AIBNR_INFO.s32Uint8AkFixed[uKsCurveIndex];
    pAibnrInfo->uint8AkShift = handle->IQAPI20.AIBNR_INFO.s32Uint8AkShift[uKsCurveIndex];
    pAibnrInfo->uint8BkFixed = handle->IQAPI20.AIBNR_INFO.s32Uint8BkFixed[uKsCurveIndex];
    pAibnrInfo->uint8BkShift = handle->IQAPI20.AIBNR_INFO.s32Uint8BkShift[uKsCurveIndex];
    pAibnrInfo->uint8AsFixed = handle->IQAPI20.AIBNR_INFO.s32Uint8AsFixed[uKsCurveIndex];
    pAibnrInfo->uint8AsShift = handle->IQAPI20.AIBNR_INFO.s32Uint8AsShift[uKsCurveIndex];
    pAibnrInfo->uint8BsFixed = handle->IQAPI20.AIBNR_INFO.s32Uint8BsFixed[uKsCurveIndex];
    pAibnrInfo->uint8BsShift = handle->IQAPI20.AIBNR_INFO.s32Uint8BsShift[uKsCurveIndex];
    pAibnrInfo->int16AkFixed = handle->IQAPI20.AIBNR_INFO.s32Int16AkFixed[uKsCurveIndex];
    pAibnrInfo->int16AkShift = handle->IQAPI20.AIBNR_INFO.s32Int16AkShift[uKsCurveIndex];
    pAibnrInfo->int16BkFixed = handle->IQAPI20.AIBNR_INFO.s32Int16BkFixed[uKsCurveIndex];
    pAibnrInfo->int16BkShift = handle->IQAPI20.AIBNR_INFO.s32Int16BkShift[uKsCurveIndex];
    pAibnrInfo->int16AsFixed = handle->IQAPI20.AIBNR_INFO.s32Int16AsFixed[uKsCurveIndex];
    pAibnrInfo->int16AsShift = handle->IQAPI20.AIBNR_INFO.s32Int16AsShift[uKsCurveIndex];
    pAibnrInfo->int16BsFixed = handle->IQAPI20.AIBNR_INFO.s32Int16BsFixed[uKsCurveIndex];
    pAibnrInfo->int16BsShift = handle->IQAPI20.AIBNR_INFO.s32Int16BsShift[uKsCurveIndex];
    pAibnrInfo->ratioK = ratioK;
    pAibnrInfo->ratioS = ratioS;
    pAibnrInfo->minNoiseRatio = handle->IQAPI20.AIBNR_INFO.u8MinNoiseRatio;
    pAibnrInfo->maxNoiseRatio = handle->IQAPI20.AIBNR_INFO.u8MaxNoiseRatio;
    handle->uAIBNR_KSCurveIndex_Pre = uKsCurveIndex;
    handle->bAIBNR_INFO_Changed = 0;
    return 0;
}

MS_S32 DoIqStitchLPF(IqCfgHandle pHandle, IqStitchInput_t *input_param)
{
    return 0;
}

IqCfgHandle IqInit(ISP_CFG_BUF_HANDLE pIqDbgBuf, IqInput_t *input_param, IqOutput_t *output_param)
{
    MS_U16 aibnrOB;
    iq_handle_t *handle;

    handle = CamOsMemCalloc(1, sizeof(iq_handle_t));
    if (handle == NULL)
    {
        return handle;
    }
    handle->MloadShd = &output_param->tMload;
    handle->IqDbgBuf = pIqDbgBuf;
    handle->IqInput = CamOsMemAlloc(sizeof(IqInput_t));
    handle->IspRegShd = &output_param->tIsp;
    handle->pBlkDC = CamOsMemCalloc(0x2d00, 2);
    handle->pBlkDR = (MS_U16 *)CamOsMemCalloc(0x2d00, 2);
    handle->pBlkMeanDC = (MS_U16 *)CamOsMemCalloc(0x2d00, 2);
    handle->pBlkMean = (MS_U16 *)CamOsMemCalloc(0x2d00, 2);
    handle->m_pDC = (MS_U16 *)CamOsMemCalloc(0x2d00, 2);
    handle->m_pDR = (MS_U16 *)CamOsMemCalloc(0x2d00, 2);
    handle->m_pDM = (MS_U16 *)CamOsMemCalloc(0x2d00, 2);
    handle->fog_hist = (MS_U16 *)CamOsMemCalloc(256, 2);
    if (handle->IqInput == NULL || handle->pBlkDC == NULL || handle->pBlkDR == NULL || handle->pBlkMeanDC == NULL || handle->pBlkMean == NULL || handle->m_pDC == NULL || handle->m_pDR == NULL || handle->m_pDM == NULL || handle->fog_hist == NULL)
    {
        IqRelease(handle);
        return NULL;
    }
    CamOsMemcpy(handle->IqInput, input_param, sizeof(IqInput_t));
    handle->pCfgdata = NULL;
    output_param->nISPPosition = 0;
    handle->pISPPosition = &output_param->nISPPosition;
    aibnrOB = handle->IqInput->aibnrOB;
    handle->bCheckISPInit = E_IQ_OFF;
    handle->u16AIBNR_OB_OFST = aibnrOB;
    DRV_CAM_IQ_InitFuncPtr(handle);
    DRV_CAM_IQ_InitParameters(handle);
    _DRV_CAM_IQ_InputDropFrameRefs(handle);
    handle->bCheckISPInit = E_IQ_ON;
    return handle;
}

MS_S32 IqRelease(IqCfgHandle pHandle)
{
    iq_handle_t *handle = pHandle;

    if (handle == NULL)
    {
        return 0;
    }
    CamOsMemRelease(handle->pBlkDC);
    CamOsMemRelease(handle->pBlkDR);
    CamOsMemRelease(handle->pBlkMeanDC);
    CamOsMemRelease(handle->pBlkMean);
    CamOsMemRelease(handle->m_pDC);
    CamOsMemRelease(handle->m_pDR);
    CamOsMemRelease(handle->m_pDM);
    CamOsMemRelease(handle->fog_hist);
    CamOsMemRelease(handle->IqInput);
    CamOsMemRelease(handle);
    return 0;
}

int IspAlgoReadIqBinH(void *pIqBuf, int nIqSize)
{
    return 0;
}
