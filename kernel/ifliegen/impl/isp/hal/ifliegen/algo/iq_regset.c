#include "isp_macros.h"

int IQ_REGSET_IqGetCfgcnt(int tag)
{
    switch (tag)
    {
        case E_DBG_VERSION_VENDOR...E_DBG_VERSION_MINOR:
        case E_DBG_IQ_INIT_NR3D_DIFFBLUR_EN...E_DBG_IQ_INIT_END - 1:
        case E_DBG_IQ_DECOMP_EN...E_DBG_IQ_DECOMP_END - 1:
        case E_DBG_IQ_DECOMP_P1_EN...E_DBG_IQ_DECOMP_P1_END - 1:
        case E_DBG_IQ_LOG_EN...E_DBG_IQ_LOG_END - 1:
        case E_DBG_IQ_R2Y_EN...E_DBG_IQ_R2Y_END - 1:
        case E_DBG_IQ_DARK_SHADING_EN...E_DBG_IQ_DARK_SHADING_END - 1:
        case E_DBG_IQ_COLORTRANS_MIX_EN...E_DBG_IQ_COLORTRANS_END - 1:
        case E_DBG_IQ_YC_CT_YUV422IN_EN...E_DBG_IQ_YC_CT_END - 1:
        case E_DBG_IQ_ITP_AIBNR...E_DBG_IQ_ITP_END - 1:
            return 1;
        case E_DBG_IQ_LSC_EN...E_DBG_IQ_LSC_END - 1:
        case E_DBG_IQ_ALSC_EN...E_DBG_IQ_ALSC_END - 1:
            return 3;
        default:
            return 16;
    }
}

void IQ_Get_cfgdata(ISP_CFG_BUF_HANDLE iq_dbg, int tag, void *src, void *dst, int offset)
{
    int i;
    int cfgcnt;
    iq_cfg_info info;
    u8 *buf = src;
    u8 *out = dst;

    DRV_IQ_RWCFG_GetCfgInfoByEnum(iq_dbg, tag, src, &info);
    DRV_IQ_RWCFG_GetCfgByEnumPtr(iq_dbg, tag, (void **)&buf);
    cfgcnt = IQ_REGSET_IqGetCfgcnt(tag);
    for (i = 0; i < cfgcnt; i++)
    {
        switch (info.type)
        {
            case 0:
            case 1:
                out[i * offset] = *buf;
                break;
            case 2:
            case 3:
                *(u16 *)&out[i * offset] = *(u16 *)buf;
                break;
            case 4:
            case 5:
                *(u32 *)&out[i * offset] = *(u32 *)buf;
                break;
            case 8:
            case 9:
                CamOsMemcpy(&out[i * offset], buf, info.col);
                break;
            case 10:
            case 11:
                CamOsMemcpy(&out[i * offset], buf, info.col * 2);
                break;
            case 12:
            case 13:
                CamOsMemcpy(&out[i * offset], buf, info.col * 4);
                break;
            case 15:
            case 16:
                CamOsMemcpy(&out[i * offset], &buf[info.col * i], info.col);
                break;
            case 17:
            case 18:
                CamOsMemcpy(&out[i * offset], &buf[info.col * 2 * i], info.col * 2);
                break;
            case 19:
            case 20:
                CamOsMemcpy(&out[i * offset], &buf[info.col * 4 * i], info.col * 4);
                break;
            default:
                break;
        }
    }
}

#define IQ_REGSET_CFG(handle, mod, name) \
    ((mod) == E_IQ_OP_API20 ? (handle)->iq_api20.IQ_##name[0].data : (handle)->iq.IQ_##name[0].data)
#define IQ_REGSET_TAGS(name, first) \
    E_DBG_IQ_##first, E_DBG_IQ_##name##_END - E_DBG_IQ_##first
#define IQ_REGSET_LOAD(handle, name, first, offset) \
    _IQ_REGSET_LoadCfg(handle, IQ_REGSET_TAGS(name, first), offset, (handle)->iq.IQ_##name[0].data, sizeof((handle)->iq.IQ_##name[0]), E_DBG_IQ_ITP_##name, &(handle)->iq_interp.interEn.data[IQ_ITP_##name])
#define IQ_REGSET_INTER_GAIN(handle, mod, name, first, offset, idx) \
    _IQ_REGSET_InterGain(handle, IQ_REGSET_TAGS(name, first), offset, idx, IQ_REGSET_CFG(handle, mod, name), sizeof((handle)->iq.IQ_##name[0]), (handle)->iq_sub.IQ_##name.data)
#define IQ_REGSET_INTER_CCT(handle, mod, name, first, offset) \
    _IQ_REGSET_InterCct(handle, IQ_REGSET_TAGS(name, first), offset, (handle)->iq_interp.interEn.data[IQ_ITP_##name], IQ_REGSET_CFG(handle, mod, name), sizeof((handle)->iq.IQ_##name[0]), (handle)->iq_sub.IQ_##name.data)
#define IQ_REGSET_COPY(handle, mod, name) \
    CamOsMemcpy(&(handle)->iq_sub.IQ_##name, IQ_REGSET_CFG(handle, mod, name), sizeof((handle)->iq_sub.IQ_##name))
#define IQ_REGSET_TEMP_RATIO(handle, field, defVal) \
    IQ_REGSET_IqDoInterTemp(handle, (handle)->IQAPI20.TEMP.stAuto.stParaAPI[(handle)->ChipTemp_ind_L].field, (handle)->IQAPI20.TEMP.stAuto.stParaAPI[(handle)->ChipTemp_ind_now].field, (handle)->IQAPI20.TEMP.stManual.stParaAPI.field, defVal)

static void _IQ_REGSET_LoadCfg(iq_handle_t *handle, int firstTag, int cnt, const u16 *offset, MS_U8 *dst, int size, int itpTag, const MS_U8 *interEn)
{
    int i;
    iq_cfg_info info;

    for (i = 0; i < cnt; i++)
    {
        IQ_Get_cfgdata(handle->IqDbgBuf, firstTag + i, handle->pCfgdata, dst + offset[i], size);
    }
    DRV_IQ_RWCFG_GetCfgInfoByEnum(handle->IqDbgBuf, itpTag, NULL, &info);
    for (i = -1; i <= cnt; i++)
    {
        handle->doIPInterp[firstTag + i] = E_IQ_OFF;
    }
    if (interEn[0] == 1)
    {
        for (i = 0; i < cnt; i++)
        {
            handle->doIPInterp[firstTag + i] = interEn[i + 1];
        }
    }
}

static void _IQ_REGSET_InterCfg(iq_handle_t *handle, int firstTag, int cnt, const u16 *offset, MS_U32 x, MS_U32 xL, MS_U32 xR, const MS_U8 *cfgL, const MS_U8 *cfgR, MS_U8 *out)
{
    int i;
    int j;
    int size;
    int ofst;
    MS_U32 doInter;
    iq_cfg_info info;

    for (i = 0; i < cnt; i++)
    {
        doInter = handle->doIPInterp[firstTag + i];
        DRV_IQ_RWCFG_GetCfgInfoByEnum(handle->IqDbgBuf, firstTag + i, NULL, &info);
        for (j = 0; j < info.col; j++)
        {
            size = IQ_PARAMETER_TYPE(info.type);
            ofst = offset[i] + size * j;
            if (size == 4)
            {
                *(u32 *)&out[ofst] = IQ_UTILITY_IqParaInter(0, doInter, x, xL, xR, *(const u32 *)&cfgL[ofst], *(const u32 *)&cfgR[ofst]);
            }
            else if (size == 2)
            {
                *(u16 *)&out[ofst] = IQ_UTILITY_IqParaInter(0, doInter, x, xL, xR, *(const u16 *)&cfgL[ofst], *(const u16 *)&cfgR[ofst]);
            }
            else
            {
                out[ofst] = IQ_UTILITY_IqParaInter(0, doInter, x, xL, xR, cfgL[ofst], cfgR[ofst]);
            }
        }
    }
}

static void _IQ_REGSET_InterGain(iq_handle_t *handle, int firstTag, int cnt, const u16 *offset, MS_U8 idx, const MS_U8 *cfg, int size, MS_U8 *out)
{
    MS_U32 *pGainTbl = handle->iq_info3a.GainTbl;
    int idxL = idx == 0 ? 0 : idx - 1;

    _IQ_REGSET_InterCfg(handle, firstTag, cnt, offset, handle->iq_info3a.iq_step_now, pGainTbl[idxL], pGainTbl[idx], cfg + idxL * size, cfg + idx * size, out);
}

static void _IQ_REGSET_InterCct(iq_handle_t *handle, int firstTag, int cnt, const u16 *offset, MS_U8 interEn, const MS_U8 *cfg, int size, MS_U8 *out)
{
    const MS_U32 *cctThr = handle->iq_info3a.cct_thr_alsc;
    MS_U32 cct = handle->iq_info3a.cct_now;
    int idx = 0;
    int idxL = 0;

    if (interEn != 1)
    {
        CamOsMemcpy(out, cfg + handle->iq_info3a.cct_ind_alsc_now * size, size);
        return;
    }
    if (cct > cctThr[0])
    {
        idx = cct > cctThr[1] ? 2 : 1;
        idxL = idx - 1;
    }
    _IQ_REGSET_InterCfg(handle, firstTag, cnt, offset, cct, cctThr[idxL], cctThr[idx], cfg + idxL * size, cfg + idx * size, out);
}

static int _IQ_REGSET_Clip(int val, int min, int max)
{
    return IQ_CLIP(val, min, max);
}

static MS_U32 _IQ_REGSET_Ratio50(MS_U32 val, MS_U32 ratio, MS_U32 max)
{
    return IQ_MIN(val * ratio / 50, max);
}

int IQ_CFG_Print(iq_handle_t *handle, MS_U8 isoind, MS_U8 mode)
{
    return 0;
}

int IQ_DoEffect(iq_handle_t *handle, IQ_BLK_ENUM id)
{
    return 0;
}

MS_U32 IQ_REGSET_IqDoInterTemp(iq_handle_t *handle, MS_U32 AutoValL, MS_U32 AutoValR, MS_U32 ManualVal, MS_U32 DefaultValue)
{
    const MI_U8 *pTempLut = handle->IQAPI20.TEMP.u8TemperatureLut;

    if (handle->IQAPI20.TEMP.bEnable != E_SS_IQ_TRUE)
    {
        return DefaultValue;
    }
    if (handle->IQAPI20.TEMP.enOpType != E_SS_IQ_OP_TYP_AUTO)
    {
        return ManualVal;
    }
    return IQ_UTILITY_IqParaInter(0, 1, handle->IqInput->nChipTemp << 24, (u32)pTempLut[handle->ChipTemp_ind_L] << 24, (u32)pTempLut[handle->ChipTemp_ind_now] << 24, AutoValL, AutoValR);
}

MS_U32 IQ_REGSET_IqCcmInter(MS_U32 showMSG, MS_U32 doInter, MS_U32 xin, MS_U32 xinL, MS_U32 xinR, MS_U32 yinL, MS_U32 yinR)
{
    MS_U32 coeffL = yinL > 0x1000 ? yinL - 0x2000 : yinL;
    MS_U32 coeffR = yinR > 0x1000 ? yinR - 0x2000 : yinR;
    MS_S32 out;

    if (doInter != 1 || yinR == yinL || xin > xinR)
    {
        return yinR;
    }
    if (xin < xinL)
    {
        return yinL;
    }
    out = (int)((xin - xinL) * (coeffR - coeffL)) / (int)(xinR - xinL) + coeffL;
    return out < 0 ? out + 0x2000 : out;
}

MS_BOOL IQ_REGSET_IqCcmMultiplier(u16 *CcmL, u16 *CcmR, u16 *CcmOut)
{
    MS_S32 ccmL2[9] = {0x400, 0, 0, 0, 0x400, 0, 0, 0, 0x400};
    MS_S32 ccmR2[9] = {0x400, 0, 0, 0, 0x400, 0, 0, 0, 0x400};
    MS_S32 ccmOut2[9];
    int i;

    for (i = 0; i < 9; i++)
    {
        ccmL2[i] = CcmL[i] > 0x1000 ? CcmL[i] - 0x2000 : CcmL[i];
        ccmR2[i] = CcmR[i] > 0x1000 ? CcmR[i] - 0x2000 : CcmR[i];
    }
    ccmOut2[0] = (ccmL2[0] * ccmR2[0] + ccmL2[1] * ccmR2[3] + ccmL2[2] * ccmR2[6]) / 1024;
    ccmOut2[1] = (ccmL2[0] * ccmR2[1] + ccmL2[1] * ccmR2[4] + ccmL2[2] * ccmR2[7]) / 1024;
    ccmOut2[2] = 0x400 - (ccmOut2[0] + ccmOut2[1]);
    ccmOut2[3] = (ccmL2[3] * ccmR2[0] + ccmL2[4] * ccmR2[3] + ccmL2[5] * ccmR2[6]) / 1024;
    ccmOut2[4] = (ccmL2[3] * ccmR2[1] + ccmL2[4] * ccmR2[4] + ccmL2[5] * ccmR2[7]) / 1024;
    ccmOut2[5] = 0x400 - (ccmOut2[3] + ccmOut2[4]);
    ccmOut2[8] = (ccmL2[6] * ccmR2[2] + ccmL2[7] * ccmR2[5] + ccmL2[8] * ccmR2[8]) / 1024;
    ccmOut2[7] = (ccmL2[6] * ccmR2[1] + ccmL2[7] * ccmR2[4] + ccmL2[8] * ccmR2[7]) / 1024;
    ccmOut2[6] = 0x400 - (ccmOut2[8] + ccmOut2[7]);
    for (i = 0; i < 9; i++)
    {
        CcmOut[i] = ccmOut2[i] < 0 ? ccmOut2[i] + 0x2000 : ccmOut2[i];
    }
    return 0;
}

int IQ_REGSET_IqCcmSaturationCalc(IQ_CCM_CFG *ccm, MS_U16 *sat, MS_BOOL doCT)
{
    static const MS_S32 lumaW[3] = {316, 624, 84};
    MS_U32 satNew[3] = {sat[0], sat[1], sat[2]};
    MS_S16 coeff[9];
    MS_S32 satW[3][3];
    MS_U32 maxCoeff = 0;
    MS_U32 maxSat;
    MS_U32 satLimit;
    MS_S32 satPct;
    MS_S32 acc;
    MS_U16 rowSum;
    MS_U16 val;
    int row;
    int col;
    int i;

    for (i = 0; i < 3; i++)
    {
        val = IQCFG_U16(*ccm, IQ_CCM_COEFF + i * 8);
        maxCoeff = IQ_MAX(maxCoeff, val);
    }
    maxSat = IQ_MAX(satNew[0], satNew[1]);
    maxSat = IQ_MAX(maxSat, satNew[2]);
    satLimit = 0x800000 / maxCoeff >> 3;
    if (satLimit < maxSat)
    {
        for (i = 0; i < 3; i++)
        {
            satNew[i] = satLimit & 0xffff;
        }
    }
    for (row = 0; row < 3; row++)
    {
        satPct = satNew[row] * 100 >> 8;
        for (col = 0; col < 3; col++)
        {
            satW[row][col] = lumaW[doCT == 1 ? row : col] * (100 - satPct) >> 10;
        }
        satW[row][row] += satPct;
        if (doCT == 0)
        {
            rowSum = satW[row][0] + satW[row][1] + satW[row][2];
            satW[row][row] += 100 - rowSum;
        }
    }
    for (i = 0; i < 9; i++)
    {
        val = IQCFG_U16(*ccm, IQ_CCM_COEFF + i * 2);
        coeff[i] = val > 0x1000 ? val - 0x2000 : val;
    }
    for (row = 0; row < 3; row++)
    {
        for (col = 0; col < 3; col++)
        {
            acc = 0;
            for (i = 0; i < 3; i++)
            {
                acc += (doCT == 0 ? satW[row][i] : satW[i][row]) * coeff[i * 3 + col];
            }
            coeff[row * 3 + col] = acc / 100;
        }
    }
    for (row = 0; row < 3; row++)
    {
        if (doCT == 0)
        {
            rowSum = coeff[row * 3] + coeff[row * 3 + 1] + coeff[row * 3 + 2];
            coeff[row * 4] += 0x400 - rowSum;
        }
        coeff[row * 4] = IQ_MIN(coeff[row * 4], 0xfff);
    }
    for (i = 0; i < 9; i++)
    {
        IQCFG_S16(*ccm, IQ_CCM_COEFF + i * 2) = coeff[i] < 0 ? coeff[i] + 0x2000 : coeff[i];
    }
    return 0;
}

int IQ_REGSET_IqParseCCM(iq_handle_t *handle, MS_U8 mode)
{
    static const MS_U16 defaultCctThr[16] = {2500, 3000, 5000};
    MS_U8 *src = handle->pCfgdata;
    IQ_CCM_CFG *pCcm = &handle->iq.IQ_CCM[0];
    s16 cctThrSum;
    int i;

    for (i = 0; i < E_DBG_IQ_CCM_END - E_DBG_IQ_CCM_EN; i++)
    {
        IQ_Get_cfgdata(handle->IqDbgBuf, E_DBG_IQ_CCM_EN + i, src, &pCcm->data[g_iqCcmOffset[i]], sizeof(*pCcm));
    }
    cctThrSum = 0;
    for (i = 0; i < 16; i++)
    {
        cctThrSum += IQCFG_S16(*pCcm, IQ_CCM_CCT_THR + i * 2);
    }
    if (cctThrSum == 0)
    {
        CamOsMemcpy(&pCcm->data[IQ_CCM_CCT_THR], defaultCctThr, sizeof(defaultCctThr));
        return 0;
    }
    for (i = 1; i < 16; i++)
    {
        if (IQCFG_U16(*pCcm, IQ_CCM_CCT_THR + i * 2) == 0)
        {
            for (; i < 16; i++)
            {
                IQCFG_U16(*pCcm, IQ_CCM_CCT_THR + i * 2) = 0;
            }
            return 0;
        }
        if (IQCFG_U16(*pCcm, IQ_CCM_CCT_THR + i * 2) <= IQCFG_U16(*pCcm, IQ_CCM_CCT_THR + i * 2 - 2))
        {
            CamOsMemcpy(&pCcm->data[IQ_CCM_CCT_THR], defaultCctThr, sizeof(defaultCctThr));
            return 0;
        }
    }
    return 0;
}

int IQ_REGSET_IqInterpaCcm(iq_handle_t *handle, INTERPA_CCM_t *pInter, MS_U8 isoind, MS_U8 cctind, MS_U8 mode)
{
    static const MS_U16 ucm[9] = {1024, 0, 0, 0, 1024, 0, 0, 0, 1024};
    IQ_AAA_INFO *pInfo = &handle->iq_info3a;
    MS_U32 isoL = isoind == 0 ? 0 : isoind - 1;
    MS_U32 cctL = pInfo->cct_newLow < cctind ? cctind - 1 : pInfo->cct_newLow;
    MS_U32 gain = pInfo->iq_step_now;
    MS_U32 gainL = pInfo->GainTbl[isoL];
    MS_U32 gainR = pInfo->GainTbl[isoind];
    MS_U32 ccmSat = handle->iq_api20.IQ_CCM_CCMSat[isoind];
    MS_U32 ccmSatL = handle->iq_api20.IQ_CCM_CCMSat[isoL];
    IQ_CCM_CFG ccmL;
    IQ_CCM_CFG ccmR;
    int i;

    if (mode == E_IQ_OP_API20)
    {
        if (isoind != isoL)
        {
            ccmSat = (ccmSat - (ccmSat - ccmSatL) * (gainR - gain) / (gainR - gainL)) & 0xff;
            ccmSat = IQ_MIN(ccmSat, 100);
        }
        CamOsMemcpy(&ccmL, &handle->iq_api20.IQ_CCM[cctL], sizeof(ccmL));
        CamOsMemcpy(&ccmR, &handle->iq_api20.IQ_CCM[cctind], sizeof(ccmR));
        if (ccmSat == 0)
        {
            for (i = 0; i < 9; i++)
            {
                IQCFG_U16(ccmL, IQ_CCM_COEFF + i * 2) = ucm[i];
                IQCFG_U16(ccmR, IQ_CCM_COEFF + i * 2) = ucm[i];
            }
        }
        else if (ccmSat != 100)
        {
            for (i = 0; i < 9; i++)
            {
                IQCFG_U16(ccmL, IQ_CCM_COEFF + i * 2) = IQ_REGSET_IqCcmInter(0, 1, ccmSat, 0, 100, ucm[i], IQCFG_U16(handle->iq_api20.IQ_CCM[cctL], IQ_CCM_COEFF + i * 2));
                IQCFG_U16(ccmR, IQ_CCM_COEFF + i * 2) = IQ_REGSET_IqCcmInter(0, 1, ccmSat, 0, 100, ucm[i], IQCFG_U16(handle->iq_api20.IQ_CCM[cctind], IQ_CCM_COEFF + i * 2));
            }
        }
        CamOsMemcpy(&pInter->ccmL, &ccmL, sizeof(ccmL));
        CamOsMemcpy(&pInter->ccmR, &ccmR, sizeof(ccmR));
    }
    else
    {
        CamOsMemcpy(&pInter->ccmL, &handle->iq.IQ_CCM[pInfo->cct_indm[cctL]], sizeof(pInter->ccmL));
        CamOsMemcpy(&pInter->ccmR, &handle->iq.IQ_CCM[pInfo->cct_indm[cctind]], sizeof(pInter->ccmR));
        IQCFG_U16(pInter->ccmL, IQ_CCM_SAT_GAIN) = IQCFG_U16(handle->iq.IQ_CCM[isoL], IQ_CCM_SAT_GAIN);
        IQCFG_U16(pInter->ccmR, IQ_CCM_SAT_GAIN) = IQCFG_U16(handle->iq.IQ_CCM[isoind], IQ_CCM_SAT_GAIN);
    }
    pInter->isoind = isoind;
    pInter->cctind = cctind;
    pInter->cctindNew = pInfo->cct_indm[cctind];
    pInter->CctArr[0] = pInfo->cct_thr[cctL];
    pInter->CctArr[1] = pInfo->cct_smo;
    pInter->CctArr[2] = pInfo->cct_thr[cctind];
    pInter->GainArr[0] = gainL;
    pInter->GainArr[1] = gain;
    pInter->GainArr[2] = gainR;
    return 0;
}

static void _IQ_REGSET_InterCcmItem(iq_handle_t *handle, INTERPA_CCM_t *pInter, const MS_U32 xArr[3], const iq_cfg_info *info, int item, IQ_CCM_CFG *para)
{
    MS_U32 doInter = handle->doIPInterp[E_DBG_IQ_CCM_EN + item];
    int size;
    int ofst;
    int i;

    for (i = 0; i < info->col; i++)
    {
        size = IQ_PARAMETER_TYPE(info->type);
        ofst = g_iqCcmOffset[item] + size * i;
        if (size == 2)
        {
            IQCFG_U16(*para, ofst) = IQ_UTILITY_IqParaInter(0, doInter, xArr[1], xArr[0], xArr[2], IQCFG_U16(pInter->ccmL, ofst), IQCFG_U16(pInter->ccmR, ofst));
        }
        else
        {
            para->data[ofst] = IQ_UTILITY_IqParaInter(0, doInter, xArr[1], xArr[0], xArr[2], pInter->ccmL.data[ofst], pInter->ccmR.data[ofst]);
        }
    }
}

int IQ_REGSET_IqDointerCcm(iq_handle_t *handle, INTERPA_CCM_t *pInter, IQ_CCM_CFG *para, ISP_CFG_BUF_HANDLE iq_dbg)
{
    MS_U16 awbCaliCcm[9];
    MS_U16 interCcm[9] = {1024, 0, 0, 0, 1024, 0, 0, 0, 1024};
    MS_U16 finalCcm[9] = {1024, 0, 0, 0, 1024, 0, 0, 0, 1024};
    iq_cfg_info info;
    int i;
    int j;

    for (i = 0; i < 9; i++)
    {
        awbCaliCcm[i] = handle->IqInput->nMultiLS_CaliCCM[i];
    }
    for (i = 0; i < E_DBG_IQ_CCM_END - E_DBG_IQ_CCM_EN; i++)
    {
        DRV_IQ_RWCFG_GetCfgInfoByEnum(iq_dbg, E_DBG_IQ_CCM_EN + i, NULL, &info);
        if (E_DBG_IQ_CCM_EN + i != E_DBG_IQ_CCM_COEFF)
        {
            _IQ_REGSET_InterCcmItem(handle, pInter, pInter->CctArr, &info, i, para);
            continue;
        }
        for (j = 0; j < info.col; j++)
        {
            interCcm[j] = IQ_REGSET_IqCcmInter(0, handle->doIPInterp[E_DBG_IQ_CCM_COEFF], pInter->CctArr[1], pInter->CctArr[0], pInter->CctArr[2], IQCFG_U16(pInter->ccmL, IQ_CCM_COEFF + j * 2), IQCFG_U16(pInter->ccmR, IQ_CCM_COEFF + j * 2));
        }
        IQ_REGSET_IqCcmMultiplier(awbCaliCcm, interCcm, finalCcm);
        for (j = 0; j < info.col; j++)
        {
            IQCFG_U16(*para, IQ_CCM_COEFF + j * 2) = finalCcm[j];
        }
    }
    DRV_IQ_RWCFG_GetCfgInfoByEnum(iq_dbg, E_DBG_IQ_CCM_SAT_GAIN, NULL, &info);
    _IQ_REGSET_InterCcmItem(handle, pInter, pInter->GainArr, &info, E_DBG_IQ_CCM_SAT_GAIN - E_DBG_IQ_CCM_EN, para);
    return 0;
}

int IQ_REGSET_IqSetCcm(iq_handle_t *handle, MS_U8 isoind, MS_U8 cctind, MS_U8 mode)
{
    IQ_CCM_CFG *para = &handle->iq_sub.IQ_CCM;
    INTERPA_CCM_t inter;
    iq_cfg_info info;
    MS_U16 sat[3];
    MS_U8 toneRatio;
    int i;

    if (mode == E_IQ_OP_STOP)
    {
        return -1;
    }
    if (mode == E_IQ_OP_TUN)
    {
        IQ_REGSET_IqParseCCM(handle, 1);
        DRV_IQ_RWCFG_GetCfgInfoByEnum(handle->IqDbgBuf, E_DBG_IQ_ITP_CCM, NULL, &info);
        for (i = E_DBG_IQ_CCM_START; i <= E_DBG_IQ_CCM_END; i++)
        {
            handle->doIPInterp[i] = E_IQ_OFF;
        }
        if (handle->iq_interp.interEn.data[IQ_ITP_CCM] == 1)
        {
            for (i = 0; i < E_DBG_IQ_CCM_END - E_DBG_IQ_CCM_EN; i++)
            {
                handle->doIPInterp[E_DBG_IQ_CCM_EN + i] = handle->iq_interp.interEn.data[IQ_ITP_CCM + i + 1];
            }
        }
    }
    IQ_REGSET_IqInterpaCcm(handle, &inter, isoind, cctind, mode);
    IQ_REGSET_IqDointerCcm(handle, &inter, para, handle->IqDbgBuf);
    for (i = 0; i < 3; i++)
    {
        toneRatio = IQ_REGSET_TEMP_RATIO(handle, u8ColorToneRatio[i], 50);
        sat[i] = (u32)IQCFG_U16(*para, IQ_CCM_SAT_GAIN) * toneRatio / 50;
    }
    IQ_REGSET_IqCcmSaturationCalc(para, sat, 0);
    IQ_SHADOW_RegSetCcm(handle, para);
    return 0;
}

int IQ_REGSET_IqInterpaHsv(iq_handle_t *handle, INTERPA_HSV_t *pInter, MS_U8 isoind, MS_U8 cctind, MS_U8 mode)
{
    IQ_AAA_INFO *pInfo = &handle->iq_info3a;
    MS_U32 isoL = isoind == 0 ? 0 : isoind - 1;
    MS_U32 cctL = pInfo->cct_newLow < cctind ? cctind - 1 : pInfo->cct_newLow;

    if (mode == E_IQ_OP_API20)
    {
        CamOsMemcpy(&pInter->paraL, &handle->iq_api20.IQ_HSV[cctL], sizeof(pInter->paraL));
        CamOsMemcpy(&pInter->paraR, &handle->iq_api20.IQ_HSV[cctind], sizeof(pInter->paraR));
    }
    else
    {
        CamOsMemcpy(&pInter->paraL, &handle->iq.IQ_HSV[pInfo->cct_indm[cctL]], sizeof(pInter->paraL));
        CamOsMemcpy(&pInter->paraR, &handle->iq.IQ_HSV[pInfo->cct_indm[cctind]], sizeof(pInter->paraR));
    }
    pInter->isoind = isoind;
    pInter->CctArr[0] = pInfo->cct_thr[cctL];
    pInter->CctArr[1] = pInfo->cct_smo;
    pInter->CctArr[2] = pInfo->cct_thr[cctind];
    pInter->GainArr[0] = pInfo->GainTbl[isoL];
    pInter->GainArr[1] = pInfo->iq_step_now;
    pInter->GainArr[2] = pInfo->GainTbl[isoind];
    return 0;
}

int IQ_REGSET_IqDointerHsv(iq_handle_t *handle, INTERPA_HSV_t *pInter, IQ_HSV_CFG *para, ISP_CFG_BUF_HANDLE iq_dbg)
{
    MS_U32 cctL = pInter->CctArr[0];
    MS_U32 cct = pInter->CctArr[1];
    MS_U32 cctR = pInter->CctArr[2];
    MS_U32 doInter;
    MS_S32 hueL;
    MS_S32 hueR;
    iq_cfg_info info;
    int tag;
    int size;
    int ofst;
    int i;

    for (tag = E_DBG_IQ_HSV_EN; tag < E_DBG_IQ_HSV_END; tag++)
    {
        doInter = handle->doIPInterp[tag];
        DRV_IQ_RWCFG_GetCfgInfoByEnum(iq_dbg, tag, NULL, &info);
        for (i = 0; i < info.col; i++)
        {
            size = IQ_PARAMETER_TYPE(info.type);
            ofst = g_iqHsvOffset[tag - E_DBG_IQ_HSV_EN] + size * i;
            if (tag == E_DBG_IQ_HSV_HUE)
            {
                hueL = IQ_UTILITY_TwoComp2Int(pInter->paraL.data[ofst], 127);
                hueR = IQ_UTILITY_TwoComp2Int(pInter->paraR.data[ofst], 127);
                para->data[ofst] = IQ_UTILITY_IqParaInterS(0, doInter, cct, cctL, cctR, hueL, hueR);
            }
            else if (size == 2)
            {
                IQCFG_U16(*para, ofst) = IQ_UTILITY_IqParaInter(0, doInter, cct, cctL, cctR, IQCFG_U16(pInter->paraL, ofst), IQCFG_U16(pInter->paraR, ofst));
            }
            else
            {
                para->data[ofst] = IQ_UTILITY_IqParaInter(0, doInter, cct, cctL, cctR, pInter->paraL.data[ofst], pInter->paraR.data[ofst]);
            }
        }
    }
    return 0;
}

static MS_U32 _IQ_REGSET_InterLuma(const MS_U32 gainArr[3], MS_U32 yinL, MS_U32 yinR)
{
    return IQ_UTILITY_IqParaInter(0, 1, gainArr[1], gainArr[0], gainArr[2], IQ_MIN(yinL, 0xfff), IQ_MIN(yinR, 0xfff));
}

int IQ_REGSET_HsvUpdateIqsubByIso(iq_handle_t *handle, INTERPA_HSV_t *pInter, MS_U8 isoind)
{
    IQ_HSV_CFG *pSub = &handle->iq_sub.IQ_HSV;
    MI_ISP_IQ_HsvParam_t *pManual = &handle->IQAPI20.HSV.stManual.stParaAPI;
    MI_ISP_IQ_HsvParam_t *pAutoL = &handle->IQAPI20.HSV.stAuto.stParaAPI[isoind == 0 ? 0 : isoind - 1];
    MI_ISP_IQ_HsvParam_t *pAutoR = &handle->IQAPI20.HSV.stAuto.stParaAPI[isoind];
    MS_U32 *gainArr = pInter->GainArr;
    MS_S32 hue;
    MS_S32 hueByIso;
    MS_U32 sat;
    MS_U32 satByIso;
    MS_U32 satBySv;
    MS_U32 satBySvByIso;
    MS_U32 yHigh;
    MS_U32 yHighByIso;
    MS_U32 yMed;
    MS_U32 yMedByIso;
    MS_U32 yLow;
    MS_U32 yLowByIso;
    int i;

    if (handle->IQAPI20.HSV.bEnable != E_SS_IQ_TRUE)
    {
        return 0;
    }
    for (i = 0; i < 36; i++)
    {
        if (handle->IQAPI20.HSV.enOpType == E_SS_IQ_OP_TYP_AUTO)
        {
            hueByIso = IQ_UTILITY_IqParaInterS(0, 1, gainArr[1], gainArr[0], gainArr[2], IQ_CLIP(pAutoL->s8HueByHueLutByIso[i], -63, 63), IQ_CLIP(pAutoR->s8HueByHueLutByIso[i], -63, 63));
            hue = IQ_UTILITY_TwoComp2Int(pSub->data[IQ_HSV_HUE + i], 127);
            satByIso = IQ_UTILITY_IqParaInter(0, 1, gainArr[1], gainArr[0], gainArr[2], pAutoL->u8SatByHueLutByIso[i], pAutoR->u8SatByHueLutByIso[i]);
            sat = pSub->data[IQ_HSV_SAT + i];
            yHighByIso = _IQ_REGSET_InterLuma(gainArr, pAutoL->u16YHighbyHueLutByIso[i], pAutoR->u16YHighbyHueLutByIso[i]);
            yHigh = IQCFG_U16(*pSub, IQ_HSV_YBYH_HIGH + i * 2);
            yMedByIso = _IQ_REGSET_InterLuma(gainArr, pAutoL->u16YMedbyHueLutByIso[i], pAutoR->u16YMedbyHueLutByIso[i]);
            yMed = IQCFG_U16(*pSub, IQ_HSV_YBYH_MED + i * 2);
            yLowByIso = _IQ_REGSET_InterLuma(gainArr, pAutoL->u16YLowbyHueLutByIso[i], pAutoR->u16YLowbyHueLutByIso[i]);
            yLow = IQCFG_U16(*pSub, IQ_HSV_YBYH_LOW + i * 2);
        }
        else
        {
            hueByIso = IQ_CLIP(pManual->s8HueByHueLutByIso[i], -63, 63);
            hue = IQ_CLIP(pManual->s8HueByHueLut[i], -63, 63);
            satByIso = pManual->u8SatByHueLutByIso[i];
            sat = pManual->u8SatByHueLut[i];
            yHighByIso = IQ_MIN(pManual->u16YHighbyHueLutByIso[i], 0xfff);
            yHigh = pManual->u16YHighbyHueLut[i];
            yMedByIso = IQ_MIN(pManual->u16YMedbyHueLutByIso[i], 0xfff);
            yMed = pManual->u16YMedbyHueLut[i];
            yLowByIso = IQ_MIN(pManual->u16YLowbyHueLutByIso[i], 0xfff);
            yLow = pManual->u16YLowbyHueLut[i];
        }
        pSub->data[IQ_HSV_HUE + i] = _IQ_REGSET_Clip(hueByIso + hue, -63, 63);
        pSub->data[IQ_HSV_SAT + i] = _IQ_REGSET_Clip((int)(sat * satByIso) >> 6, 0, 255);
        IQCFG_U16(*pSub, IQ_HSV_YBYH_HIGH + i * 2) = _IQ_REGSET_Clip((int)(yHighByIso * IQ_MIN(yHigh, 0xfff)) >> 11, 0, 0xfff);
        IQCFG_U16(*pSub, IQ_HSV_YBYH_MED + i * 2) = _IQ_REGSET_Clip((int)(yMedByIso * IQ_MIN(yMed, 0xfff)) >> 11, 0, 0xfff);
        IQCFG_U16(*pSub, IQ_HSV_YBYH_LOW + i * 2) = _IQ_REGSET_Clip((int)(yLowByIso * IQ_MIN(yLow, 0xfff)) >> 11, 0, 0xfff);
    }
    for (i = 0; i < 9; i++)
    {
        if (handle->IQAPI20.HSV.enOpType == E_SS_IQ_OP_TYP_AUTO)
        {
            satByIso = IQ_UTILITY_IqParaInterS(0, 1, gainArr[1], gainArr[0], gainArr[2], pAutoL->u8SatBySatLutByIso[i], pAutoR->u8SatBySatLutByIso[i]);
            sat = pSub->data[IQ_HSV_SAT_BY_SAT_TABLE + i];
            satBySvByIso = IQ_UTILITY_IqParaInter(0, 1, gainArr[1], gainArr[0], gainArr[2], pAutoL->u8SatBySVLutByIso[i], pAutoR->u8SatBySVLutByIso[i]);
            satBySv = pSub->data[IQ_HSV_SAT_BY_SV_TABLE + i];
        }
        else
        {
            satByIso = pManual->u8SatBySatLutByIso[i];
            sat = pManual->u8SatBySatLut[i];
            satBySvByIso = pManual->u8SatBySVLutByIso[i];
            satBySv = pManual->u8SatBySVLut[i];
        }
        pSub->data[IQ_HSV_SAT_BY_SAT_TABLE + i] = _IQ_REGSET_Clip((int)(sat * satByIso) >> 7, 0, 255);
        pSub->data[IQ_HSV_SAT_BY_SV_TABLE + i] = _IQ_REGSET_Clip((int)(satBySv * satBySvByIso) >> 7, 0, 255);
    }
    return 0;
}

static MS_S16 _IQ_REGSET_HsvSlope(const IQ_HSV_CFG *pSub, int ofst)
{
    return 0x10000 / (IQCFG_U16(*pSub, ofst + 2) - IQCFG_U16(*pSub, ofst));
}

int IQ_REGSET_IqSetHsv(iq_handle_t *handle, MS_U8 isoind, MS_U8 cctind, MS_U8 mode)
{
    IQ_HSV_CFG *pSub = &handle->iq_sub.IQ_HSV;
    INTERPA_HSV_t inter;

    if (mode == E_IQ_OP_STOP)
    {
        return -1;
    }
    if (mode == E_IQ_OP_TUN)
    {
        IQ_REGSET_LOAD(handle, HSV, HSV_EN, g_iqHsvOffset);
    }
    IQ_REGSET_IqInterpaHsv(handle, &inter, isoind, cctind, mode);
    IQ_REGSET_IqDointerHsv(handle, &inter, pSub, handle->IqDbgBuf);
    IQ_REGSET_HsvUpdateIqsubByIso(handle, &inter, isoind);
    IQCFG_S16(*pSub, IQ_HSV_YBYH_SLOPE) = _IQ_REGSET_HsvSlope(pSub, IQ_HSV_YBYH_TH);
    IQCFG_S16(*pSub, IQ_HSV_YBYH_SLOPE + 2) = _IQ_REGSET_HsvSlope(pSub, IQ_HSV_YBYH_TH + 4);
    IQCFG_S16(*pSub, IQ_HSV_GP_SLOPE) = _IQ_REGSET_HsvSlope(pSub, IQ_HSV_GP_TH);
    IQCFG_S16(*pSub, IQ_HSV_LOWYPROTECT_SLOPE) = _IQ_REGSET_HsvSlope(pSub, IQ_HSV_LOWYPROTECT_TH);
    IQ_SHADOW_RegSetHsv(handle, pSub);
    return 0;
}

int IQ_REGSET_IqParseInit(iq_handle_t *handle, MS_U8 mode)
{
    int i;

    if (mode == 4)
    {
        return -1;
    }
    if (mode == 1)
    {
        for (i = 267; i < 358; i++)
        {
            IQ_Get_cfgdata(handle->IqDbgBuf, i, handle->pCfgdata, &handle->iq.IQ_INIT[0].data[IQ_INIT_NR3D_DIFFBLUR_EN + g_iqInitOffset[i - 267]], 0xbc);
        }
    }
    IQ_SHADOW_RegSetInit(handle);
    return 0;
}

int IQ_REGSET_IqParseITP(iq_handle_t *handle)
{
    int i;

    for (i = 0; i < E_DBG_IQ_ITP_END - E_DBG_IQ_ITP_AIBNR; i++)
    {
        IQ_Get_cfgdata(handle->IqDbgBuf, E_DBG_IQ_ITP_AIBNR + i, handle->pCfgdata, &handle->iq_interp.interEn.data[g_iqItpOffset[i]], sizeof(handle->iq_interp.interEn));
    }
    return 0;
}

int IQ_REGSET_IqSetItp(iq_handle_t *handle, MS_U8 mode)
{
    u32 i;
    MS_U32 enableNum;

    if (mode == 4)
    {
        return -1;
    }
    if (mode == 1)
    {
        IQ_REGSET_IqParseITP(handle);
    }
    handle->iq_interp.inter3a_step = 20;
    enableNum = 0;
    for (i = 0; i < 34; i++)
    {
        enableNum += handle->iq_interp.interEn.data[IQ_ITP_AIBNR + g_iqItpOffset[i]];
    }
    handle->iq_interp.inter3a = enableNum;
    handle->iq_interp.interEn.data[IQ_ITP_CCM] = 1;
    handle->iq_interp.interEn.data[IQ_ITP_CCM + 2] = 1;
    return 0;
}

int IQ_REGSET_Decomp(iq_handle_t *handle)
{
    return 0;
}

int IQ_REGSET_DecompP1(iq_handle_t *handle)
{
    return 0;
}

int IQ_REGSET_Bnr(iq_handle_t *handle)
{
    return 0;
}

int IQ_REGSET_Nr3dCalcNoiseProfile(iq_handle_t *handle, int id)
{
    return 0;
}

static MS_U16 _IQ_REGSET_Nr3dMotionGain(MS_U32 noise)
{
    return 0x1000 / IQ_CLIP(noise, 1, 0x1000);
}

void IQ_REGSET_Nr3dCalcMotionThGain(iq_handle_t *handle, int id, int isoind)
{
    IQ_NR3D_CFG *pSub = &handle->iq_sub.IQ_NR3D;
    IqInput_t *pIqInput = handle->IqInput;
    MS_U32 *pGainTbl;
    int isoL = isoind == 0 ? 0 : isoind - 1;
    int hdrOfst = 0;
    MS_U32 swK1;
    MS_U32 swK2;
    MS_U32 swK1X;
    MS_U32 swK2X;
    MS_U32 swK3;
    MS_U8 thNe;
    MS_U8 gainNe;
    MS_U32 th;
    MS_U32 meanR;
    MS_U32 meanG;
    MS_U32 meanB;
    MS_U32 stdR;
    MS_U32 stdG;
    MS_U32 stdB;
    int i;

    if (id != 0)
    {
        return;
    }
    if ((pIqInput->nMode == IQ_MODE_HDR || pIqInput->nMode == IQ_MODE_HDR_EMBED) && pIqInput->bHdrOnlyLongMode == 0)
    {
        hdrOfst = IQ_NR3D_NOISE_MEAN_R_HDR - IQ_NR3D_NOISE_MEAN_R;
    }
    swK1 = pSub->data[IQ_NR3D_SW_K1];
    swK2 = IQCFG_U16(*pSub, IQ_NR3D_SW_K2);
    swK1X = pSub->data[IQ_NR3D_SW_K1_X];
    swK2X = IQCFG_U16(*pSub, IQ_NR3D_SW_K2_X);
    swK3 = pSub->data[IQ_NR3D_SW_K3];
    if (pIqInput->pNE0->dummy0 == 0xdb01)
    {
        swK1 = pIqInput->pNE0->dummy1 >> 8;
        swK2 = pIqInput->pNE0->dummy1 & 0xff;
    }
    for (i = 0; i < 12; i++)
    {
        pGainTbl = handle->iq_info3a.GainTbl;
        thNe = IQ_UTILITY_IqParaInter(0, 1, handle->iq_info3a.iq_step_now, pGainTbl[isoL], pGainTbl[isoind], handle->ne0.cal_motion_th[isoL][i], handle->ne0.cal_motion_th[isoind][i]);
        pGainTbl = handle->iq_info3a.GainTbl;
        gainNe = IQ_UTILITY_IqParaInter(0, 1, handle->iq_info3a.iq_step_now, pGainTbl[isoL], pGainTbl[isoind], handle->ne0.cal_motion_gain[isoL][i], handle->ne0.cal_motion_gain[isoind][i]);
        meanR = IQCFG_U16(*pSub, IQ_NR3D_NOISE_MEAN_R + hdrOfst + i * 2);
        meanG = IQCFG_U16(*pSub, IQ_NR3D_NOISE_MEAN_G + hdrOfst + i * 2);
        meanB = IQCFG_U16(*pSub, IQ_NR3D_NOISE_MEAN_B + hdrOfst + i * 2);
        stdR = IQCFG_U16(*pSub, IQ_NR3D_NOISE_STD_R + hdrOfst + i * 2);
        stdG = IQCFG_U16(*pSub, IQ_NR3D_NOISE_STD_G + hdrOfst + i * 2);
        stdB = IQCFG_U16(*pSub, IQ_NR3D_NOISE_STD_B + hdrOfst + i * 2);
        th = thNe * swK3 * swK1 * meanR >> 17;
        IQCFG_U16(*pSub, IQ_NR3D_MOTION_TH_R + i * 2) = IQ_MIN(th, 0x3fff);
        th = thNe * swK1 * meanG >> 11;
        IQCFG_U16(*pSub, IQ_NR3D_MOTION_TH_G + i * 2) = IQ_MIN(th, 0x3fff);
        th = thNe * swK3 * swK1 * meanB >> 17;
        IQCFG_U16(*pSub, IQ_NR3D_MOTION_TH_B + i * 2) = IQ_MIN(th, 0x3fff);
        th = thNe * swK3 * swK1X * meanR >> 17;
        IQCFG_U16(*pSub, IQ_NR3D_MOTION_TH_X_R + i * 2) = IQ_MIN(th, 0x3fff);
        th = thNe * swK1X * meanG >> 11;
        IQCFG_U16(*pSub, IQ_NR3D_MOTION_TH_X_G + i * 2) = IQ_MIN(th, 0x3fff);
        th = thNe * swK3 * swK1X * meanB >> 17;
        IQCFG_U16(*pSub, IQ_NR3D_MOTION_TH_X_B + i * 2) = IQ_MIN(th, 0x3fff);
        IQCFG_U16(*pSub, IQ_NR3D_MOTION_GAIN_R + i * 2) = _IQ_REGSET_Nr3dMotionGain(gainNe * swK3 * swK2 * stdR >> 17);
        IQCFG_U16(*pSub, IQ_NR3D_MOTION_GAIN_G + i * 2) = _IQ_REGSET_Nr3dMotionGain(gainNe * swK2 * stdG >> 11);
        IQCFG_U16(*pSub, IQ_NR3D_MOTION_GAIN_B + i * 2) = _IQ_REGSET_Nr3dMotionGain(gainNe * swK3 * swK2 * stdB >> 17);
        IQCFG_U16(*pSub, IQ_NR3D_MOTION_GAIN_X_R + i * 2) = _IQ_REGSET_Nr3dMotionGain(gainNe * swK3 * swK2X * stdR >> 17);
        IQCFG_U16(*pSub, IQ_NR3D_MOTION_GAIN_X_G + i * 2) = _IQ_REGSET_Nr3dMotionGain(gainNe * swK2X * stdG >> 11);
        IQCFG_U16(*pSub, IQ_NR3D_MOTION_GAIN_X_B + i * 2) = _IQ_REGSET_Nr3dMotionGain(gainNe * swK3 * swK2X * stdB >> 17);
    }
}

static void _IQ_REGSET_Nr3dLogSlope(IQ_NR3D_CFG *pSub, int xOfst, int yOfst, int slopeOfst, int end)
{
    int xPrev = 0;
    int yPrev = 0;
    int x;
    int y;
    int i;

    for (i = 0; i < 16; i++)
    {
        x = i < 15 ? IQCFG_U16(*pSub, xOfst + i * 2) : end;
        y = i < 15 ? IQCFG_U16(*pSub, yOfst + i * 2) : end;
        IQCFG_U16(*pSub, slopeOfst + i * 2) = (y - yPrev) * 0x400 / (x - xPrev);
        xPrev = x;
        yPrev = y;
    }
}

int IQ_REGSET_Nr3d(iq_handle_t *handle)
{
    static const MS_U8 npfNode[11] = {4, 3, 3, 3, 4, 4, 4, 4, 4, 5, 5};
    static const MS_U8 npfNodeHdr[11] = {2, 2, 2, 3, 3, 4, 5, 5, 5, 5, 5};
    IQ_NR3D_CFG *pSub = &handle->iq_sub.IQ_NR3D;
    IqInput_t *pIqInput = handle->IqInput;
    MS_U8 isoind = handle->iq_info3a.iq_ind_now;
    const MS_U8 *nodeTbl;
    MS_U8 swK1Ratio;
    MS_U8 swK2Ratio;
    int sad;
    int hsadSelX;
    int i;

    if (handle->NR3D_CALI_NE_LOADED == E_IQ_OFF)
    {
        nodeTbl = npfNode;
        if ((pIqInput->nMode == IQ_MODE_HDR || pIqInput->nMode == IQ_MODE_HDR_EMBED) && pIqInput->bHdrOnlyLongMode == 0)
        {
            nodeTbl = npfNodeHdr;
        }
        for (i = 0; i < 11; i++)
        {
            pSub->data[IQ_NR3D_NPF_NODE_DIST + i] = nodeTbl[i];
        }
    }
    if (pIqInput->nAibnrMode == 0)
    {
        sad = 48 - pSub->data[IQ_NR3D_MD_SENSITIVITY];
        hsadSelX = (MS_U8)(sad / 16) - 2;
        pSub->data[IQ_NR3D_SAD_W] = sad % 16;
        pSub->data[IQ_NR3D_NR_HSAD_SEL] = sad / 16;
        pSub->data[IQ_NR3D_SAD_X_W] = hsadSelX < 0 ? 0 : sad % 16;
        pSub->data[IQ_NR3D_NR_HSAD_SEL_X] = IQ_MAX(hsadSelX, 0);
    }
    else
    {
        pSub->data[IQ_NR3D_SAD_W] = 0;
        pSub->data[IQ_NR3D_NR_HSAD_SEL] = 0;
        pSub->data[IQ_NR3D_SAD_X_W] = 16;
        pSub->data[IQ_NR3D_NR_HSAD_SEL_X] = 0;
    }
    swK1Ratio = IQ_REGSET_TEMP_RATIO(handle, u8NR3DRatio[0], 50);
    swK2Ratio = IQ_REGSET_TEMP_RATIO(handle, u8NR3DRatio[1], 50);
    pSub->data[IQ_NR3D_SW_K1] = _IQ_REGSET_Ratio50(pSub->data[IQ_NR3D_SW_K1], swK1Ratio, 255);
    IQCFG_U16(*pSub, IQ_NR3D_SW_K2) = _IQ_REGSET_Ratio50(IQCFG_U16(*pSub, IQ_NR3D_SW_K2), swK2Ratio, 0x27f6);
    if (handle->NR3D_CALI_NE_ENABLE != E_IQ_OFF)
    {
        IQ_REGSET_Nr3dCalcMotionThGain(handle, 0, isoind);
    }
    _IQ_REGSET_Nr3dLogSlope(pSub, IQ_NR3D_TNR_LOGC_IN, IQ_NR3D_TNR_LOGC_OUT, IQ_NR3D_TNR_LOGC_SLOPE, 512);
    _IQ_REGSET_Nr3dLogSlope(pSub, IQ_NR3D_TNR_LOGY_IN, IQ_NR3D_TNR_LOGY_OUT, IQ_NR3D_TNR_LOGY_SLOPE, 1023);
    _IQ_REGSET_Nr3dLogSlope(pSub, IQ_NR3D_TNR_LOGC_OUT, IQ_NR3D_TNR_LOGC_IN, IQ_NR3D_TNR_DELOGC_SLOPE, 512);
    _IQ_REGSET_Nr3dLogSlope(pSub, IQ_NR3D_TNR_LOGY_OUT, IQ_NR3D_TNR_LOGY_IN, IQ_NR3D_TNR_DELOGY_SLOPE, 1023);
    return 0;
}

int IQ_REGSET_Nr3dP1(iq_handle_t *handle)
{
    return 0;
}

int IQ_REGSET_Fpn(iq_handle_t *handle)
{
    IQ_FPN_CFG *pSub = &handle->iq_sub.IQ_FPN;
    MI_U32 strength;
    int i;

    if (handle->IQAPI20.FPN_CTRL.bEnable != E_SS_IQ_TRUE)
    {
        return 0;
    }
    if (handle->IQAPI20.FPN_CTRL.enOpType == E_SS_IQ_OP_TYP_AUTO)
    {
        strength = handle->IQAPI20.FPN_CTRL.stAuto.stParaAPI[(u8)handle->iq_info3a.iq_ind_now].u32Strength;
    }
    else
    {
        strength = handle->IQAPI20.FPN_CTRL.stManual.stParaAPI.u32Strength;
    }
    for (i = 0; i < 3840; i++)
    {
        pSub->data[IQ_FPN_FP_TABLE + i] = strength * pSub->data[IQ_FPN_FP_TABLE + i] / 100;
    }
    return 0;
}

int IQ_REGSET_FpnP1(iq_handle_t *handle)
{
    return 0;
}

int IQ_REGSET_Aibnr(iq_handle_t *handle)
{
    IQ_AIBNR_CFG *pSub = &handle->iq_sub.IQ_AIBNR;
    MI_ISP_IQ_AiBnrCtrlType_t *pCtrl = &handle->IQAPI20.AIBNR_CTRL;
    MI_ISP_IQ_AiBnrCtrlParam_t *pAuto = pCtrl->stAuto.stParaAPI;
    MS_U8 iso = handle->iq_info3a.iq_ind_now;
    int isoL = iso == 0 ? 0 : iso - 1;
    MS_U8 minNoiseRatio = 10;
    MS_U8 maxNoiseRatio = 100;
    MI_U8 dbgMode;
    MS_U32 gain;
    MS_U32 gainL;
    MS_U32 gainR;
    int i;

    if (pCtrl->bEnable == E_SS_IQ_TRUE)
    {
        if (pCtrl->enOpType == E_SS_IQ_OP_TYP_AUTO)
        {
            gain = handle->iq_info3a.iq_step_now;
            gainL = handle->iq_info3a.GainTbl[isoL];
            gainR = handle->iq_info3a.GainTbl[iso];
            minNoiseRatio = IQ_UTILITY_IqParaInter(0, 1, gain, gainL, gainR, pAuto[isoL].u8MinNoiseRatio, pAuto[iso].u8MinNoiseRatio);
            maxNoiseRatio = IQ_UTILITY_IqParaInter(0, 1, gain, gainL, gainR, pAuto[isoL].u8MaxNoiseRatio, pAuto[iso].u8MaxNoiseRatio);
        }
        else
        {
            minNoiseRatio = pCtrl->stManual.stParaAPI.u8MinNoiseRatio;
            maxNoiseRatio = pCtrl->stManual.stParaAPI.u8MaxNoiseRatio;
        }
    }
    handle->IQAPI20.AIBNR_INFO.u8MinNoiseRatio = minNoiseRatio;
    handle->IQAPI20.AIBNR_INFO.u8MaxNoiseRatio = maxNoiseRatio;
    handle->bAIBNR_INFO_Changed = 1;
    dbgMode = handle->IQAPI20.AIBNR.u8DbgMode;
    if (handle->IQAPI20.AIBNR.bEnable != E_SS_IQ_FALSE && (dbgMode == 1 || dbgMode == 2))
    {
        pSub->data[IQ_AIBNR_ANF_SRC_AC_MF_SUB_HF_W] = 0;
        CamOsMemset(&pSub->data[IQ_AIBNR_ANF_SRC_AC_GAIN], dbgMode == 1 ? 0 : 64, 16);
        CamOsMemset(&pSub->data[IQ_AIBNR_ANF_SRC_AC_GAIN_BY_Y], 64, 8);
        CamOsMemset(&pSub->data[IQ_AIBNR_ANF_SRC_AC_GAIN_BY_EDGE], 64, 8);
        CamOsMemset(&pSub->data[IQ_AIBNR_ANF_SRC_AC_FREQ_BY_M], 0, 16);
        CamOsMemset(&pSub->data[IQ_AIBNR_ANF_SRC_AC_FREQ_BY_EDGE], 64, 8);
        CamOsMemset(&pSub->data[IQ_AIBNR_ANF_DC_W], dbgMode == 1 ? 0 : 64, 16);
        CamOsMemset(&pSub->data[IQ_AIBNR_ANF_DC_W_BY_Y], 64, 8);
    }
    if (handle->IQAPI20.AIBNR_EX.bEnable != E_SS_IQ_FALSE)
    {
        return 0;
    }
    for (i = 0; i < 16; i++)
    {
        pSub->data[IQ_AIBNR_ANF_AI_AC_GAIN + i] = 64 - pSub->data[IQ_AIBNR_ANF_DC_W + i];
    }
    return 0;
}

static void _IQ_REGSET_ObcCompensate(iq_handle_t *handle, MS_U8 *ofst, int ofstSize, MS_U8 *gain)
{
    MS_U16 *pGain[4];
    MS_U16 *pOfst;
    MS_S16 tempOfst;
    MS_U32 minGain = 0x400;
    int i;

    tempOfst = IQ_REGSET_TEMP_RATIO(handle, s16ObcOffset, 0);
    for (i = 0; i < 4; i++)
    {
        pOfst = (MS_U16 *)&ofst[i * ofstSize];
        pGain[i] = (MS_U16 *)&gain[i * 2];
        *pOfst = _IQ_REGSET_Clip(*pOfst + tempOfst, 0, 0xffff);
    }
    if (handle->AWBCalidata.bIsApplied != 1)
    {
        return;
    }
    if (handle->AWBCalidata.uBrightnessCaliMode == 1)
    {
        *pGain[0] = *pGain[0] * handle->AWBCalidata.u32RRatio >> 10;
        *pGain[1] = *pGain[1] * handle->AWBCalidata.u32GRatio >> 10;
        *pGain[2] = *pGain[2] * handle->AWBCalidata.u32GRatio >> 10;
        *pGain[3] = *pGain[3] * handle->AWBCalidata.u32BRatio >> 10;
    }
    else
    {
        *pGain[0] = *pGain[0] * handle->AWBCalidata.u32RRatio / handle->AWBCalidata.u32GRatio;
        *pGain[3] = *pGain[3] * handle->AWBCalidata.u32BRatio / handle->AWBCalidata.u32GRatio;
    }
    for (i = 0; i < 4; i++)
    {
        minGain = IQ_MIN(minGain, *pGain[i]);
    }
    if (minGain == 0x400)
    {
        return;
    }
    for (i = 0; i < 4; i++)
    {
        *pGain[i] = ((MS_U32)*pGain[i] << 10) / minGain;
    }
}

int IQ_REGSET_Dobc(iq_handle_t *handle)
{
    IQ_DOBC_CFG *pSub = &handle->iq_sub.IQ_DOBC;

    _IQ_REGSET_ObcCompensate(handle, &pSub->data[IQ_DOBC_R_OFST], IQ_DOBC_GR_OFST - IQ_DOBC_R_OFST, &pSub->data[IQ_DOBC_R_GAIN]);
    return 0;
}

int IQ_REGSET_Ogo(iq_handle_t *handle)
{
    return 0;
}

int IQ_REGSET_ObcP1(iq_handle_t *handle)
{
    IQ_OBC_P1_CFG *pSub = &handle->iq_sub.IQ_OBC_P1;

    _IQ_REGSET_ObcCompensate(handle, &pSub->data[IQ_OBC_P1_R_OFST], IQ_OBC_P1_GR_OFST - IQ_OBC_P1_R_OFST, &pSub->data[IQ_OBC_P1_R_GAIN]);
    return 0;
}

int IQ_REGSET_ObcP2(iq_handle_t *handle)
{
    return 0;
}

int IQ_REGSET_Gama16to16isp(iq_handle_t *handle)
{
    return 0;
}

int IQ_REGSET_Gamac2cp1isp(iq_handle_t *handle)
{
    return 0;
}

int IQ_REGSET_Lsc(iq_handle_t *handle)
{
    MS_U32 cctAlsc;
    int nBV;
    INTP_LUT_IQ tbl;
    u8 rRatioByCct;
    u8 gRatioByCct;
    u8 bRatioByCct;
    u32 bvRatio;
    int i;
    IQ_LSC_CFG *pSub;

    pSub = &handle->iq_sub.IQ_LSC;
    if (handle->IQAPI20.LSC_CTRL.bEnable != E_SS_IQ_TRUE)
    {
        return 0;
    }
    cctAlsc = handle->iq_info3a.cct_ind_alsc_now;
    nBV = handle->IqInput->nBV;
    CamOsMemcpy(&tbl, &handle->IQAPI20.LSC_CTRL.RatioByBv, sizeof(tbl));
    bvRatio = (u8)IQ_UTILITY_InterpLutIq(tbl, nBV);
    rRatioByCct = handle->IQAPI20.LSC_CTRL.u8RRatioByCct[cctAlsc];
    gRatioByCct = handle->IQAPI20.LSC_CTRL.u8GRatioByCct[cctAlsc];
    bRatioByCct = handle->IQAPI20.LSC_CTRL.u8BRatioByCct[cctAlsc];
    for (i = 0; i < 32; i++)
    {
        IQCFG_U16(*pSub, IQ_LSC_R_GAIN_TABLE + i * 2) = (int)(((int)(bvRatio * rRatioByCct) >> 7) * (u32)IQCFG_U16(*pSub, IQ_LSC_R_GAIN_TABLE + i * 2) + 64) >> 7;
        IQCFG_U16(*pSub, IQ_LSC_G_GAIN_TABLE + i * 2) = (int)(((int)(bvRatio * gRatioByCct) >> 7) * (u32)IQCFG_U16(*pSub, IQ_LSC_G_GAIN_TABLE + i * 2) + 64) >> 7;
        IQCFG_U16(*pSub, IQ_LSC_B_GAIN_TABLE + i * 2) = (int)(((int)(bvRatio * bRatioByCct) >> 7) * (u32)IQCFG_U16(*pSub, IQ_LSC_B_GAIN_TABLE + i * 2) + 64) >> 7;
    }
    return 0;
}

int IQ_REGSET_LscP1(iq_handle_t *handle)
{
    return 0;
}

static MS_U16 _IQ_REGSET_AlscScaleGain(MS_U32 gain, MS_U32 minGain, MS_U32 strength)
{
    MS_U16 ratio = (gain << 10) / minGain;

    if (strength < 28)
    {
        return (int)(strength * (ratio - 0x400)) / 28 + 0x400;
    }
    return ratio + (int)((strength - 28) * (gain - ratio) + 64) / 100;
}

static void _IQ_REGSET_AlscApplyCtrl(iq_handle_t *handle, IQ_ALSC_CFG *pSub)
{
    MS_U32 cctAlsc = handle->iq_info3a.cct_ind_alsc_now;
    int nBV = handle->IqInput->nBV;
    INTP_LUT_IQ tbl;
    MS_U8 ratioByBv;
    MS_U32 rStrength;
    MS_U32 gStrength;
    MS_U32 bStrength;
    MS_U32 rGain;
    MS_U32 gGain;
    MS_U32 bGain;
    MS_U32 minGain;
    int i;

    CamOsMemcpy(&tbl, &handle->IQAPI20.ALSC_CTRL.RatioByBv, sizeof(tbl));
    ratioByBv = IQ_UTILITY_InterpLutIq(tbl, nBV);
    rStrength = ratioByBv * handle->IQAPI20.ALSC_CTRL.u8RRatioByCct[cctAlsc] >> 7;
    gStrength = ratioByBv * handle->IQAPI20.ALSC_CTRL.u8GRatioByCct[cctAlsc] >> 7;
    bStrength = ratioByBv * handle->IQAPI20.ALSC_CTRL.u8BRatioByCct[cctAlsc] >> 7;
    for (i = 0; i < handle->uALSCTblW * handle->uALSCTblH; i++)
    {
        rGain = IQCFG_U16(*pSub, IQ_ALSC_R_GAIN_TABLE + i * 2);
        gGain = IQCFG_U16(*pSub, IQ_ALSC_G_GAIN_TABLE + i * 2);
        bGain = IQCFG_U16(*pSub, IQ_ALSC_B_GAIN_TABLE + i * 2);
        minGain = IQ_MIN(rGain, gGain);
        minGain = IQ_MIN(minGain, bGain);
        IQCFG_U16(*pSub, IQ_ALSC_R_GAIN_TABLE + i * 2) = _IQ_REGSET_AlscScaleGain(rGain, minGain, rStrength);
        IQCFG_U16(*pSub, IQ_ALSC_G_GAIN_TABLE + i * 2) = _IQ_REGSET_AlscScaleGain(gGain, minGain, gStrength);
        IQCFG_U16(*pSub, IQ_ALSC_B_GAIN_TABLE + i * 2) = _IQ_REGSET_AlscScaleGain(bGain, minGain, bStrength);
    }
}

static MS_U8 _IQ_REGSET_AlscCheck(iq_handle_t *handle, MS_U16 *rCurr, MS_U16 *bCurr)
{
    MS_U8 searchRange = IQ_CLIP(handle->IQAPI20.ALSC_ADJ.u8CheckRange, 8, 16);

    return IQ_UTILITY_ChkShadPerformance((ISPAESample1_t *)handle->IqInput->tAvgs, handle->R_V, handle->B_V, handle->R_H, handle->B_H, rCurr, bCurr, handle->IQAPI20.ALSC_ADJ.u16ComplexTH, searchRange, handle->IQAPI20.ALSC_ADJ.u8DebugLevel, handle->frameCnt, handle->IQAPI20.ALSC_ADJ.u8UniformLineTH, handle->UlineRatio);
}

static void _IQ_REGSET_AlscDecayRatio(IQ_AUTOSHADING_CTRL *ALSC_adj)
{
    ALSC_adj->AdjustRatioR = (ALSC_adj->AdjustRatioR * 9 + 256) / 10;
    ALSC_adj->AdjustRatioB = (ALSC_adj->AdjustRatioB * 9 + 256) / 10;
}

static void _IQ_REGSET_AlscTrackRatio(IQ_AUTOSHADING_CTRL *ALSC_adj, MS_U16 *adjustRatio, MS_U16 *lastRatio, MS_U8 *inverse, MS_U16 curr)
{
    if (*lastRatio != 0xffff)
    {
        if (curr == 256)
        {
            ALSC_adj->StableCount++;
        }
        else if (curr < 256)
        {
            if (*lastRatio <= curr || *inverse != 2)
            {
                (*adjustRatio)++;
            }
            *inverse = 2;
        }
        else
        {
            if (curr <= *lastRatio || *inverse != 1)
            {
                (*adjustRatio)--;
            }
            *inverse = 1;
        }
    }
    *lastRatio = curr;
}

static void _IQ_REGSET_AlscSetState(IQ_AUTOSHADING_CTRL *ALSC_adj, ALSC_ADJ_STATE state, MS_U8 sleepCnt)
{
    ALSC_adj->ALSCState = state;
    ALSC_adj->ALSCSleepCounter = sleepCnt;
}

static void _IQ_REGSET_AlscRestart(IQ_AUTOSHADING_CTRL *ALSC_adj)
{
    ALSC_adj->ALSCState = E_SHADING_CHK;
    IQ_UTILITY_CheckShadingInit(ALSC_adj, 1);
}

static void _IQ_REGSET_AlscShadingChk(iq_handle_t *handle)
{
    IQ_AUTOSHADING_CTRL *ALSC_adj = &handle->ALSC_adj;
    MS_U16 rCurr;
    MS_U16 bCurr;

    if (_IQ_REGSET_AlscCheck(handle, &rCurr, &bCurr) == 1)
    {
        _IQ_REGSET_AlscTrackRatio(ALSC_adj, &ALSC_adj->AdjustRatioR, &ALSC_adj->LastRatioR, &ALSC_adj->InverseR, rCurr);
        _IQ_REGSET_AlscTrackRatio(ALSC_adj, &ALSC_adj->AdjustRatioB, &ALSC_adj->LastRatioB, &ALSC_adj->InverseB, bCurr);
    }
    else
    {
        ALSC_adj->LastRatioR = 0xffff;
        ALSC_adj->LastRatioB = 0xffff;
        ALSC_adj->InverseR = 0;
        ALSC_adj->InverseB = 0;
        _IQ_REGSET_AlscDecayRatio(ALSC_adj);
        ALSC_adj->ComplexCount++;
    }
    if (ALSC_adj->LastStableFcount == 0)
    {
        if (ALSC_adj->StableCount >= 32)
        {
            _IQ_REGSET_AlscSetState(ALSC_adj, E_STABLE_PAUSE, 15);
        }
        else if (ALSC_adj->ComplexCount > 14)
        {
            _IQ_REGSET_AlscSetState(ALSC_adj, E_COMPLEX_PAUSE, 15);
        }
        else if (++ALSC_adj->NoImproveCount < 5)
        {
            IQ_UTILITY_CheckShadingInit(ALSC_adj, 0);
        }
        else
        {
            _IQ_REGSET_AlscSetState(ALSC_adj, E_NO_IMPROVE_PAUSE, 45);
        }
    }
    ALSC_adj->LastStableFcount--;
}

static void _IQ_REGSET_AlscStateRun(iq_handle_t *handle)
{
    IQ_AUTOSHADING_CTRL *ALSC_adj = &handle->ALSC_adj;
    MS_U16 rCurr;
    MS_U16 bCurr;

    if (handle->IqInput->tAvgs == NULL)
    {
        ALSC_adj->ALSCState = E_STATE_ERR;
        _IQ_REGSET_AlscDecayRatio(ALSC_adj);
        return;
    }
    if (handle->IQAPI20.ALSC_ADJ.u8DebugLevel == 1)
    {
        ALSC_adj->ALSCState = E_STATE_TESTING;
        _IQ_REGSET_AlscCheck(handle, &rCurr, &bCurr);
        ALSC_adj->AdjustRatioR = 256;
        ALSC_adj->AdjustRatioB = 256;
        return;
    }
    switch (ALSC_adj->ALSCState)
    {
        case E_SHADING_CHK:
            _IQ_REGSET_AlscShadingChk(handle);
            break;
        case E_COMPLEX_PAUSE:
            if (--ALSC_adj->ALSCSleepCounter == 0)
            {
                ALSC_adj->ALSCState = E_COMPLEX_WATCH;
            }
            break;
        case E_COMPLEX_WATCH:
            if (_IQ_REGSET_AlscCheck(handle, &rCurr, &bCurr) == 1)
            {
                _IQ_REGSET_AlscRestart(ALSC_adj);
            }
            else
            {
                _IQ_REGSET_AlscSetState(ALSC_adj, E_COMPLEX_PAUSE, 15);
            }
            break;
        case E_STABLE_PAUSE:
            if (--ALSC_adj->ALSCSleepCounter == 0)
            {
                ALSC_adj->ALSCState = E_STABLE_WATCH;
            }
            break;
        case E_STABLE_WATCH:
            if (_IQ_REGSET_AlscCheck(handle, &rCurr, &bCurr) != 1)
            {
                _IQ_REGSET_AlscSetState(ALSC_adj, E_COMPLEX_PAUSE, 15);
            }
            else if (rCurr >= 255 && rCurr <= 257 && bCurr >= 255 && bCurr <= 257)
            {
                _IQ_REGSET_AlscSetState(ALSC_adj, E_STABLE_PAUSE, 15);
            }
            else
            {
                _IQ_REGSET_AlscRestart(ALSC_adj);
            }
            break;
        case E_NO_IMPROVE_PAUSE:
            if (--ALSC_adj->ALSCSleepCounter == 0)
            {
                _IQ_REGSET_AlscRestart(ALSC_adj);
            }
            break;
        case E_STATE_ERR:
        case E_STATE_TESTING:
            _IQ_REGSET_AlscRestart(ALSC_adj);
            break;
        default:
            break;
    }
}

static MS_U16 _IQ_REGSET_AlscLimit(MS_U16 limit, MS_U16 min, MS_U16 max, MS_U8 strength)
{
    return (strength * IQ_CLIP(limit, min, max) + (100 - strength) * 256) / 100;
}

static MS_U16 _IQ_REGSET_AlscClipRatio(MS_U16 ratio, MS_U16 min, MS_U16 max)
{
    if (ratio > max)
    {
        return max;
    }
    return ratio < min ? min : ratio;
}

int IQ_REGSET_Alsc(iq_handle_t *handle)
{
    static const char *state[8] = {
        "SHADING_CHK", "COMPLEX_PAUSE", "COMPLEX_WATCH", "STABLE_PAUSE", "STABLE_WATCH", "NO_IMPROVE_PAUSE", "STATE_ERR", "STATE_TESTING",
    };
    IQ_ALSC_CFG *pSub = &handle->iq_sub.IQ_ALSC;
    IQ_AUTOSHADING_CTRL *ALSC_adj = &handle->ALSC_adj;
    int nBV = handle->IqInput->nBV;
    INTP_LUT_IQ tbl;
    MS_U8 strength;
    MS_U16 maxAdjustR;
    MS_U16 minAdjustR;
    MS_U16 maxAdjustB;
    MS_U16 minAdjustB;
    int i;

    if (pSub->data[IQ_ALSC_GTBL_WIDTH_M1] < 27 && pSub->data[IQ_ALSC_GTBL_HEIGHT_M1] < 17)
    {
        handle->uALSCTblW = pSub->data[IQ_ALSC_GTBL_WIDTH_M1] + 1;
        handle->uALSCTblH = pSub->data[IQ_ALSC_GTBL_HEIGHT_M1] + 1;
    }
    else
    {
        if (pSub->data[IQ_ALSC_EN] == 1 && (handle->frameCnt == 0 || handle->IspRegShd->Shd.isp_alsc_cfg.reg_en_alsc == 1))
        {
            ISP_ERR(__LINE__, "alsc table %dx%d over 27x17, alsc off\n", pSub->data[IQ_ALSC_GTBL_WIDTH_M1] + 1, pSub->data[IQ_ALSC_GTBL_HEIGHT_M1] + 1);
        }
        pSub->data[IQ_ALSC_EN] = 0;
    }
    if (handle->IQAPI20.ALSC_CTRL.bEnable == E_SS_IQ_TRUE)
    {
        _IQ_REGSET_AlscApplyCtrl(handle, pSub);
    }
    if (handle->IQAPI20.ALSC_ADJ.bEnable != E_SS_IQ_TRUE)
    {
        ALSC_adj->ALSCInit = 0;
        return 0;
    }
    CamOsMemcpy(&tbl, &handle->IQAPI20.ALSC_ADJ.GlobalStrengthByBv, sizeof(tbl));
    strength = IQ_UTILITY_InterpLutIq(tbl, nBV);
    if (ALSC_adj->ALSCInit == 0)
    {
        ALSC_adj->ALSCState = E_SHADING_CHK;
        ALSC_adj->AdjustRatioR = 256;
        ALSC_adj->AdjustRatioB = 256;
        ALSC_adj->LastRatioR = 0xffff;
        ALSC_adj->LastRatioB = 0xffff;
        ALSC_adj->ComplexCount = 0;
        ALSC_adj->NoImproveCount = 0;
        ALSC_adj->InverseR = 0;
        ALSC_adj->InverseB = 0;
        ALSC_adj->LastStableFcount = 30;
        ALSC_adj->StableCount = 0;
        ALSC_adj->ALSCInit = 1;
    }
    _IQ_REGSET_AlscStateRun(handle);
    maxAdjustR = _IQ_REGSET_AlscLimit(handle->IQAPI20.ALSC_ADJ.u16MaxAdjustR, 256, 512, strength);
    minAdjustR = _IQ_REGSET_AlscLimit(handle->IQAPI20.ALSC_ADJ.u16MinAdjustR, 128, 256, strength);
    maxAdjustB = _IQ_REGSET_AlscLimit(handle->IQAPI20.ALSC_ADJ.u16MaxAdjustB, 256, 512, strength);
    minAdjustB = _IQ_REGSET_AlscLimit(handle->IQAPI20.ALSC_ADJ.u16MinAdjustB, 128, 256, strength);
    if (handle->IQAPI20.ALSC_ADJ.u8DebugLevel == 240)
    {
        CamOsPrintf("%s  %d %d %d %d %d ", __func__, strength, maxAdjustR, minAdjustR, maxAdjustB, minAdjustB);
    }
    ALSC_adj->AdjustRatioR = _IQ_REGSET_AlscClipRatio(ALSC_adj->AdjustRatioR, minAdjustR, maxAdjustR);
    ALSC_adj->AdjustRatioB = _IQ_REGSET_AlscClipRatio(ALSC_adj->AdjustRatioB, minAdjustB, maxAdjustB);
    if (handle->IQAPI20.ALSC_ADJ.u8DebugLevel == 2)
    {
        CamOsPrintf("[%s][R]Gain= %d,Ratio= %d,[B]Gain= %d, Ratio= %d\n", state[ALSC_adj->ALSCState], ALSC_adj->AdjustRatioR, ALSC_adj->LastRatioR, ALSC_adj->AdjustRatioB, ALSC_adj->LastRatioB);
    }
    for (i = 0; i < handle->uALSCTblW * handle->uALSCTblH; i++)
    {
        IQCFG_U16(*pSub, IQ_ALSC_R_GAIN_TABLE + i * 2) = ((IQCFG_U16(*pSub, IQ_ALSC_R_GAIN_TABLE + i * 2) - 0x400) * ALSC_adj->AdjustRatioR >> 8) + 0x400;
        IQCFG_U16(*pSub, IQ_ALSC_B_GAIN_TABLE + i * 2) = ((IQCFG_U16(*pSub, IQ_ALSC_B_GAIN_TABLE + i * 2) - 0x400) * ALSC_adj->AdjustRatioB >> 8) + 0x400;
    }
    return 0;
}

int IQ_REGSET_AlscP1(iq_handle_t *handle)
{
    return 0;
}

int IQ_REGSET_Hdr(iq_handle_t *handle)
{
    return 0;
}

int IQ_REGSET_Gama16to12(iq_handle_t *handle)
{
    return 0;
}

int IQ_REGSET_Dpc(iq_handle_t *handle)
{
    return 0;
}

int IQ_REGSET_Ge(iq_handle_t *handle)
{
    return 0;
}

int IQ_REGSET_Antict(iq_handle_t *handle)
{
    IQ_ANTICT_CFG *pSub = &handle->iq_sub.IQ_ANTICT;
    MS_U8 ratio = IQ_REGSET_TEMP_RATIO(handle, u8CrosstalkRatio, 50);

    pSub->data[IQ_ANTICT_SFT] = _IQ_REGSET_Clip(31 - (int)((31 - (MS_U32)pSub->data[IQ_ANTICT_SFT]) * ratio) / 50, 0, 31);
    return 0;
}

int IQ_REGSET_Rgbir(iq_handle_t *handle)
{
    return 0;
}

int IQ_REGSET_Gama12to16(iq_handle_t *handle)
{
    return 0;
}

int IQ_REGSET_Log(iq_handle_t *handle)
{
    int i;
    IQ_LOG_CFG *pSub;

    pSub = &handle->iq_sub.IQ_LOG;
    if (handle->IqInput->nMode != IQ_MODE_HDR && handle->IqInput->nMode != IQ_MODE_HDR_EMBED)
    {
        pSub->data[IQ_LOG_EN] = 0;
        pSub->data[IQ_DELOG_EN] = 0;
        return 0;
    }
    if (handle->uLogOutputMode == E_IQ_LOG_MODE_DISABLE)
    {
        return 0;
    }
    pSub->data[IQ_LOG_EN] = 1;
    pSub->data[IQ_DELOG_EN] = 1;
    for (i = 0; i < 36; i++)
    {
        IQCFG_U16(*pSub, IQ_LOG_OUT + i * 2) = IQCFG_U16(handle->iq.IQ_LOG[0], IQ_LOG_OUT + i * 2);
        IQCFG_U32(*pSub, IQ_DELOG_OUT + i * 4) = IQCFG_U32(handle->iq.IQ_LOG[0], IQ_DELOG_OUT + i * 4);
    }
    for (i = 0; i < 35; i++)
    {
        pSub->data[IQ_LOG_S + i] = handle->iq.IQ_LOG[0].data[IQ_LOG_S + i];
        pSub->data[IQ_DELOG_S + i] = handle->iq.IQ_LOG[0].data[IQ_DELOG_S + i];
    }
    return 0;
}

int IQ_REGSET_WdrlocCalcNrThGain(iq_handle_t *handle)
{
    static const MS_U8 s2[12] = {8, 9, 10, 11, 12, 13, 14, 15, 15, 15, 15, 15};
    static const MS_U16 vthOfst[3] = {IQ_WDRLOC_NOSR_VTH, IQ_WDRLOC_NOSG_VTH, IQ_WDRLOC_NOSB_VTH};
    static const MS_U16 vgnOfst[3] = {IQ_WDRLOC_NOSR_VGN, IQ_WDRLOC_NOSG_VGN, IQ_WDRLOC_NOSB_VGN};
    IQ_WDRLOC_CFG *pSub = &handle->iq_sub.IQ_WDRLOC;
    INTP_LUT_IQ wdrNoiseLevelMapping = {.u2NumOfPoints = 10};
    MS_U16 vrNrSigmaByY[10];
    MS_U8 knotx[10];
    MS_U8 norS[12];
    MS_U32 vrNrK0[3];
    MS_U32 minNrSigma = 0xffff;
    MS_U32 thSt100;
    MS_U32 thEnd100;
    MS_U32 satBits;
    MS_U32 lumaIn;
    MS_U32 sigma;
    MS_U32 vth;
    MS_U32 vgn;
    MS_U8 nrSlp;
    int ch;
    int i;

    CamOsMemcpy(vrNrSigmaByY, &pSub->data[IQ_WDRLOC_NOISE_LEVEL_LUT_Y], sizeof(vrNrSigmaByY));
    CamOsMemcpy(knotx, &pSub->data[IQ_WDRLOC_NOISE_LEVEL_LUT_X], sizeof(knotx));
    nrSlp = pSub->data[IQ_WDRLOC_NR_SLP];
    if (nrSlp == 3)
    {
        thSt100 = 30;
        thEnd100 = 150;
    }
    else if (nrSlp == 2)
    {
        thSt100 = 15;
        thEnd100 = 180;
    }
    else
    {
        return 0;
    }
    vrNrK0[0] = handle->IqInput->nAwbRx1024;
    vrNrK0[1] = handle->IqInput->nAwbGx1024;
    vrNrK0[2] = handle->IqInput->nAwbBx1024;
    for (i = 0; i < 10; i++)
    {
        sigma = (vrNrK0[1] * vrNrSigmaByY[i] >> 10) & 0xffff;
        wdrNoiseLevelMapping.i4X[i] = knotx[i] << 4;
        wdrNoiseLevelMapping.i4Y[i] = sigma;
        minNrSigma = IQ_MIN(minNrSigma, sigma);
    }
    for (ch = 0; ch < 3; ch++)
    {
        vrNrK0[ch] = (vrNrK0[ch] << 10) / vrNrK0[1];
    }
    satBits = IQ_UTILITY_CeilLog2(minNrSigma);
    for (ch = 0; ch < 3; ch++)
    {
        for (i = 0; i < 10; i++)
        {
            lumaIn = ((MS_U32)knotx[i] << 14) / vrNrK0[ch];
            sigma = vrNrK0[ch] * IQ_UTILITY_InterpLutIq(wdrNoiseLevelMapping, IQ_MIN(lumaIn, 0xfff)) * 16 >> 10;
            sigma = IQ_MIN(sigma, 0xfffff);
            vth = sigma * thSt100 / 100;
            vth = IQ_MIN(vth, 0xffff);
            vgn = (MS_U32)((0xfffff << satBits) >> 4) / (sigma * thEnd100 / 100 - vth);
            IQCFG_U16(*pSub, vthOfst[ch] + i * 2) = vth;
            IQCFG_U16(*pSub, vgnOfst[ch] + i * 2) = IQ_MAX(vgn, 1);
        }
        for (i = 10; i < 13; i++)
        {
            IQCFG_U16(*pSub, vthOfst[ch] + i * 2) = IQCFG_U16(*pSub, vthOfst[ch] + 18);
            IQCFG_U16(*pSub, vgnOfst[ch] + i * 2) = IQCFG_U16(*pSub, vgnOfst[ch] + 18);
        }
    }
    for (i = 0; i < 12; i++)
    {
        norS[i] = s2[i] + 4;
    }
    CamOsMemcpy(&pSub->data[IQ_WDRLOC_NOS_S], norS, sizeof(norS));
    return 0;
}

int IQ_REGSET_WDRCurveAlignHDRtoLDR(iq_handle_t *handle)
{
    MS_S32 i;
    MS_S32 j;
    MS_S32 ret;
    MS_S32 u4ConvertHDRRatio;
    MS_S16 keeplumaIdxMin = -1;
    MS_S16 arrayIdxMin = -1;
    MS_S16 arrayIdxMax = -1;
    MS_S16 smoWgtCnt;
    INTP_LUT *wdrCompStrLut;
    MS_U16 wdrCompInStr;
    MS_U16 wdrCompOutStr;
    MS_S32 finalHdrRatio;
    MS_U16 hdrRatioCompStr;
    MS_U64 nRemainder;
    MS_U64 nDividend;
    MS_U64 nDivisor;
    INTP_LUT *wdrImproveDrStrLut;
    MS_U16 wdrImproveDrStr;
    MS_S32 *input;
    MS_S32 *output;
    MS_S32 *fcKnots;
    MS_S32 *fcIn;
    MS_S32 *fcOut;
    MS_U32 *linearCurve;
    MS_S8 *smoWgt;
    MS_U32 *wdrCurev2;
    MS_S32 fcSmoothKnotMax;
    MS_U32 wdrCurveKnotValue;

    if (handle->IQAPI20.WDRCurveAlignHDRtoLDR.bEnable == E_SS_IQ_FALSE)
    {
        handle->u2WDRCurveSkipCnt = 0;
        return 0;
    }
    if (handle->IQAPI20.WDRCurveAlignHDRtoLDR.u8CompleteFlag == 0)
    {
        handle->u2WDRCurveSkipCnt++;
    }
    else
    {
        finalHdrRatio = handle->uFCurveSmoEnInit == 0 ? handle->u4FCurveMaxRatio : handle->u4CurTotalHDRRatioVal;
        wdrCompStrLut = (INTP_LUT *)&handle->IQAPI20.WDRCurveAlignHDRtoLDR.strWDRCompStrLut;
        wdrCompInStr = IQ_CLIP(IQ_UTILITY_InterpLut(*wdrCompStrLut, finalHdrRatio), 1, 255);
        nRemainder = 0;
        wdrImproveDrStrLut = (INTP_LUT *)&handle->IQAPI20.WDRCurveAlignHDRtoLDR.strWDRImproveDRStrLut;
        wdrImproveDrStr = IQ_CLIP(IQ_UTILITY_InterpLut(*wdrImproveDrStrLut, finalHdrRatio), 0, 100);
        input = ISP_SYS_MemCalloc(65, sizeof(MS_S32));
        output = ISP_SYS_MemCalloc(65, sizeof(MS_S32));
        fcKnots = ISP_SYS_MemCalloc(64, sizeof(MS_S32));
        fcIn = ISP_SYS_MemCalloc(64, sizeof(MS_S32));
        fcOut = ISP_SYS_MemCalloc(64, sizeof(MS_S32));
        linearCurve = ISP_SYS_MemCalloc(33, sizeof(MS_U32));
        smoWgt = ISP_SYS_MemCalloc(2, sizeof(MS_S8));
        if (input == NULL || output == NULL || fcKnots == NULL || fcIn == NULL || fcOut == NULL || linearCurve == NULL || smoWgt == NULL)
        {
            ISP_SYS_MemRelease(&input);
            ISP_SYS_MemRelease(&output);
            ISP_SYS_MemRelease(&fcKnots);
            ISP_SYS_MemRelease(&fcIn);
            ISP_SYS_MemRelease(&fcOut);
            ISP_SYS_MemRelease(&linearCurve);
            ISP_SYS_MemRelease(&smoWgt);
            return -1;
        }
        handle->u2WDRCurveSkipCnt = 0;
        handle->IQAPI20.WDRCurveAlignHDRtoLDR.u8CompleteFlag = 0;
        for (i = 0; i < 63; i++)
        {
            handle->IQAPI20.WDRCurveAlignHDRtoLDR.u8WDRCurveSft[i] = IQ_MIN(handle->IQAPI20.WDRCurveAlignHDRtoLDR.u8WDRCurveSft[i] + 4, 19);
        }
        handle->IQAPI20.WDRCurveAlignHDRtoLDR.u32HDRRatio = IQ_CLIP(finalHdrRatio, 0x400, 0x80000);
        if (wdrCompInStr <= 128)
        {
            wdrCompOutStr = IQ_UTILITY_MinMaxNormalizationS32(wdrCompInStr, 1, 128, 64, 0x400);
        }
        else
        {
            wdrCompOutStr = IQ_UTILITY_MinMaxNormalizationS32(wdrCompInStr, 128, 255, 0x400, 0x4000);
        }
        if (handle->IQAPI20.WDRCurveAlignHDRtoLDR.u32HDRRatio < 0x800)
        {
            hdrRatioCompStr = IQ_UTILITY_MinMaxNormalizationS32(handle->IQAPI20.WDRCurveAlignHDRtoLDR.u32HDRRatio, 0x400, 0x800, 0x800, 0x400);
        }
        else
        {
            hdrRatioCompStr = 0x400;
        }
        nDividend = (MS_U64)handle->IQAPI20.WDRCurveAlignHDRtoLDR.u32HDRRatio * wdrCompOutStr + 512;
        nDivisor = 0x400;
        u4ConvertHDRRatio = IQ_CLIP((MS_U32)CamOsMathDivU64(nDividend, nDivisor, &nRemainder), 0x400, 0x100000);
        for (i = 0; i < 65; i++)
        {
            input[i] = i << 14;
            if (handle->IQAPI20.WDRCurveAlignHDRtoLDR.u32HDRRatio < 0x800)
            {
                nDividend = (MS_U64)handle->IQAPI20.WDRCurveAlignHDRtoLDR.u32HDRRatio * wdrCompOutStr * hdrRatioCompStr * input[i] + 0x8000000;
                nDivisor = 0x40000000;
            }
            else
            {
                nDividend = (MS_U64)handle->IQAPI20.WDRCurveAlignHDRtoLDR.u32HDRRatio * wdrCompOutStr * input[i] + 0x40000;
                nDivisor = 0x100000;
            }
            output[i] = IQ_CLIP((MS_U32)CamOsMathDivU64(nDividend, nDivisor, &nRemainder), 0, 0xfffff);
        }
        fcKnots[0] = 0;
        for (i = 1; i < 64; i++)
        {
            fcKnots[i] = fcKnots[i - 1] + (1 << handle->IQAPI20.WDRCurveAlignHDRtoLDR.u8WDRCurveSft[i - 1]);
        }
        smoWgtCnt = 0;
        for (i = 0; i <= 1; i++)
        {
            smoWgt[i] = 1;
            smoWgtCnt += i == 0 ? smoWgt[i] : smoWgt[i] * 2;
        }
        wdrCurev2 = handle->uEnInsideWDRCurve2 == 1 ? (MS_U32 *)&handle->iq_sub.IQ_WDRLOC.data[933] : NULL;
        for (i = 0; i < 33; i++)
        {
            wdrCurveKnotValue = handle->uEnInsideWDRCurve2 == 0 ? handle->IQAPI20.WDRCurveAlignHDRtoLDR.u16WDRCurve2[i] * 256 + 255 : wdrCurev2[i];
            linearCurve[i] = IQ_MIN(wdrCurveKnotValue, 0xfffff);
        }
        IQ_UTILITY_WdrInverseDeGammaTo16(output, linearCurve);
        ret = IQ_UTILITY_GenerateWdrCurve(input, output, fcIn, handle->IQAPI20.WDRCurveAlignHDRtoLDR.u8WDRCurveSft);
        if (ret != 0)
        {
            goto RELEASE;
        }
        CamOsMemset(handle->IQAPI20.WDRCurveAlignHDRtoLDR.u32WDRCurve, 0, 32 * sizeof(MI_U32));
        for (i = 0; i < 64; i++)
        {
            if (u4ConvertHDRRatio > 0x8000)
            {
                nDividend = (MS_S64)fcIn[i] * u4ConvertHDRRatio + 0x4000;
                nDivisor = 0x8000;
                fcIn[i] = IQ_CLIP((MS_U32)CamOsMathDivU64(nDividend, nDivisor, &nRemainder), 0, 0xffff);
            }
            else
            {
                fcIn[i] = IQ_CLIP(fcIn[i], 0, 0xffff);
            }
            if (fcIn[i] > 0x7fff && keeplumaIdxMin == -1)
            {
                keeplumaIdxMin = i;
            }
        }
        IQ_UTILITY_FindCurveMinMax(fcIn, &arrayIdxMin, &arrayIdxMax);
        keeplumaIdxMin = IQ_CLIP(keeplumaIdxMin, 0, 63);
        if (arrayIdxMin != keeplumaIdxMin)
        {
            arrayIdxMin = keeplumaIdxMin;
        }
        for (i = 0; i < 64; i++)
        {
            if (i > arrayIdxMin)
            {
                fcOut[i] = IQ_UTILITY_MinMaxNormalizationU64(fcKnots[i], fcKnots[arrayIdxMin], fcKnots[arrayIdxMax], fcIn[arrayIdxMin], fcIn[arrayIdxMax]);
            }
            else
            {
                fcOut[i] = fcIn[i];
            }
            fcOut[i] = IQ_UTILITY_MinMaxNormalizationS32(wdrImproveDrStr, 0, 100, fcIn[i], fcOut[i]);
        }
        for (i = 0; i < 64; i++)
        {
            if (i < 1 || i >= 63)
            {
                handle->IQAPI20.WDRCurveAlignHDRtoLDR.u32WDRCurve[i] = fcOut[i];
            }
            else
            {
                handle->IQAPI20.WDRCurveAlignHDRtoLDR.u32WDRCurve[i] = 0;
                for (j = -1; j <= 1; j++)
                {
                    handle->IQAPI20.WDRCurveAlignHDRtoLDR.u32WDRCurve[i] += fcOut[i + j] * smoWgt[j < 0 ? -j : j];
                }
                handle->IQAPI20.WDRCurveAlignHDRtoLDR.u32WDRCurve[i] = (handle->IQAPI20.WDRCurveAlignHDRtoLDR.u32WDRCurve[i] + smoWgtCnt / 2) / smoWgtCnt;
            }
        }
        if (fcKnots[63] > 0xfffff)
        {
            fcSmoothKnotMax = IQ_UTILITY_MinMaxNormalizationU64(fcKnots[63], fcKnots[62], 0xfffff, handle->IQAPI20.WDRCurveAlignHDRtoLDR.u32WDRCurve[62], handle->IQAPI20.WDRCurveAlignHDRtoLDR.u32WDRCurve[63]);
            handle->IQAPI20.WDRCurveAlignHDRtoLDR.u32WDRCurve[63] = fcSmoothKnotMax - handle->IQAPI20.WDRCurveAlignHDRtoLDR.u32WDRCurve[62];
        }
RELEASE:
        ISP_SYS_MemRelease(&input);
        ISP_SYS_MemRelease(&output);
        ISP_SYS_MemRelease(&fcKnots);
        ISP_SYS_MemRelease(&fcIn);
        ISP_SYS_MemRelease(&fcOut);
        ISP_SYS_MemRelease(&smoWgt);
        ISP_SYS_MemRelease(&linearCurve);
        for (i = 0; i < 63; i++)
        {
            handle->IQAPI20.WDRCurveAlignHDRtoLDR.u8WDRCurveSft[i] = IQ_CLIP(handle->IQAPI20.WDRCurveAlignHDRtoLDR.u8WDRCurveSft[i] - 4, 1, 15);
        }
        handle->IQAPI20.WDRCurveAlignHDRtoLDR.u32HDRRatio = IQ_CLIP(handle->IqInput->nCurHDRRatio[0], 0x400, 0x80000);
        handle->IQAPI20.WDRCurveAlignHDRtoLDR.u8CompleteFlag = 1;
        if (ret != 0)
        {
            return ret;
        }
    }
    if (handle->IQAPI20.WDRCurveAlignHDRtoLDR.bEnable != E_SS_IQ_FALSE)
    {
        for (i = 0; i < 31; i++)
        {
            *(MS_U16 *)&handle->iq_sub.IQ_WDRLOC.data[636 + i * 2] = IQ_MIN(handle->IQAPI20.WDRCurveAlignHDRtoLDR.u32WDRCurve[i] >> 4, 0xfff);
            handle->iq_sub.IQ_WDRLOC.data[573 + i] = IQ_MIN(handle->IQAPI20.WDRCurveAlignHDRtoLDR.u8WDRCurveSft[i] + 4, 19);
        }
        *(MS_U16 *)&handle->iq_sub.IQ_WDRLOC.data[698] = IQ_MIN(handle->IQAPI20.WDRCurveAlignHDRtoLDR.u32WDRCurve[31] >> 4, 0xfff);
        handle->IQAPI20.WDRCurveAlignHDRtoLDR.u8CompleteFlag = 1;
    }
    return 0;
}

int IQ_REGSET_WDRCurveAlignLDRtoHDR(iq_handle_t *handle)
{
    MS_S32 i;
    MS_S32 j;
    MS_S32 ret;
    MS_S32 wdrInputNodeBase;
    MS_S16 arrayIdxMin = -1;
    MS_S16 arrayIdxMax = -1;
    MS_S16 smoWgtCnt;
    MS_U8 firSmoStr;
    MS_U16 hdrAvg;
    MS_U32 linearRatio;
    MS_U64 nRemainder;
    MS_U64 nDividend;
    MS_U64 nDivisor;
    MS_S32 *input;
    MS_S32 *output;
    MS_S32 *fcKnots;
    MS_S32 *fcIn;
    MS_S32 *fcOut;
    MS_S8 *smoWgt;
    MS_S32 fcSmoothKnotMax;
    MS_U32 wdrCurveKnotValue;

    if (handle->IQAPI20.WDRCurveAlignLDRtoHDR.bEnable == E_SS_IQ_FALSE)
    {
        handle->u2WDRCurveSkipCnt = 0;
        return 0;
    }
    if (handle->IQAPI20.WDRCurveAlignLDRtoHDR.u8CompleteFlag == 0)
    {
        handle->u2WDRCurveSkipCnt++;
    }
    else
    {
        firSmoStr = IQ_MIN(handle->IQAPI20.WDRCurveAlignLDRtoHDR.u8ImproveStr, 5);
        hdrAvg = IQ_MAX(handle->IQAPI20.WDRCurveAlignLDRtoHDR.u16HDRAvgYx10, 1);
        linearRatio = (handle->IQAPI20.WDRCurveAlignLDRtoHDR.u16LDRAvgYx10 * 256 + (hdrAvg >> 1)) / hdrAvg;
        nRemainder = 0;
        input = ISP_SYS_MemCalloc(65, sizeof(MS_S32));
        output = ISP_SYS_MemCalloc(65, sizeof(MS_S32));
        fcKnots = ISP_SYS_MemCalloc(64, sizeof(MS_S32));
        fcIn = ISP_SYS_MemCalloc(64, sizeof(MS_S32));
        fcOut = ISP_SYS_MemCalloc(64, sizeof(MS_S32));
        smoWgt = ISP_SYS_MemCalloc(6, sizeof(MS_S8));
        if (input == NULL || output == NULL || fcKnots == NULL || fcIn == NULL || fcOut == NULL || smoWgt == NULL)
        {
            ISP_SYS_MemRelease(&input);
            ISP_SYS_MemRelease(&output);
            ISP_SYS_MemRelease(&fcKnots);
            ISP_SYS_MemRelease(&fcIn);
            ISP_SYS_MemRelease(&fcOut);
            ISP_SYS_MemRelease(&smoWgt);
            return -1;
        }
        handle->u2WDRCurveSkipCnt = 0;
        handle->IQAPI20.WDRCurveAlignLDRtoHDR.u8CompleteFlag = 0;
        for (i = 0; i < 63; i++)
        {
            handle->IQAPI20.WDRCurveAlignLDRtoHDR.u8WDRCurveSft[i] = IQ_MIN(handle->IQAPI20.WDRCurveAlignLDRtoHDR.u8WDRCurveSft[i] + 4, 19);
        }
        handle->IQAPI20.WDRCurveAlignLDRtoHDR.u32HDRRatio = IQ_CLIP(handle->u4CurHDRRatioVal[0], 0x400, 0x80000);
        for (i = 0; i < 65; i++)
        {
            input[i] = i << 14;
            nDividend = (MS_U64)handle->IQAPI20.WDRCurveAlignLDRtoHDR.u32HDRRatio * linearRatio * input[i] + 0x20000;
            nDivisor = 0x40000;
            output[i] = IQ_CLIP((MS_U32)CamOsMathDivU64(nDividend, nDivisor, &nRemainder), 0, 0xfffff);
        }
        CamOsMemcpy(fcIn, handle->IQAPI20.WDRCurveAlignLDRtoHDR.u32HDRWDRCurve, 64 * sizeof(MS_S32));
        fcKnots[0] = 0;
        for (i = 1; i < 64; i++)
        {
            fcKnots[i] = fcKnots[i - 1] + (1 << handle->IQAPI20.WDRCurveAlignLDRtoHDR.u8WDRCurveSft[i - 1]);
        }
        if (fcKnots[63] > 0xfffff)
        {
            fcIn[63] += fcIn[62];
        }
        smoWgtCnt = 0;
        for (i = 0; i <= firSmoStr; i++)
        {
            smoWgt[i] = 1;
            smoWgtCnt += i == 0 ? smoWgt[i] : smoWgt[i] * 2;
        }
        ret = IQ_UTILITY_WdrCurve20To16(input, fcIn, handle->IQAPI20.WDRCurveAlignLDRtoHDR.u8WDRCurveSft);
        if (ret != 0)
        {
            goto RELEASE;
        }
        ret = IQ_UTILITY_GenerateWdrCurve(output, input, fcIn, handle->IQAPI20.WDRCurveAlignLDRtoHDR.u8WDRCurveSft);
        if (ret != 0)
        {
            goto RELEASE;
        }
        CamOsMemset(handle->IQAPI20.WDRCurveAlignLDRtoHDR.u32LDRWDRCurve, 0, 32 * sizeof(MI_U32));
        for (i = 0; i < 64; i++)
        {
            fcOut[i] = IQ_CLIP(fcIn[i], 0, 0xffff);
        }
        IQ_UTILITY_FindCurveMinMax(fcOut, &arrayIdxMin, &arrayIdxMax);
        for (i = 0; i < 64; i++)
        {
            if (i > arrayIdxMin)
            {
                j = (0xffff - fcIn[arrayIdxMin]) * (fcIn[i] - fcIn[arrayIdxMin]) / IQ_MAX(fcIn[arrayIdxMax] - fcIn[arrayIdxMin], 1) + fcIn[arrayIdxMin];
                fcOut[i] = IQ_CLIP(j, 0, 0xffff);
            }
        }
        for (i = 0; i < 64; i++)
        {
            if (fcOut[i] >= 0xffff)
            {
                firSmoStr = i > firSmoStr ? firSmoStr : i;
                break;
            }
        }
        for (i = 0; i < 64; i++)
        {
            if (i < firSmoStr || i >= 64 - firSmoStr)
            {
                handle->IQAPI20.WDRCurveAlignLDRtoHDR.u32LDRWDRCurve[i] = fcOut[i];
            }
            else
            {
                handle->IQAPI20.WDRCurveAlignLDRtoHDR.u32LDRWDRCurve[i] = 0;
                for (j = -firSmoStr; j <= firSmoStr; j++)
                {
                    handle->IQAPI20.WDRCurveAlignLDRtoHDR.u32LDRWDRCurve[i] += fcOut[i + j] * smoWgt[j < 0 ? -j : j];
                }
                handle->IQAPI20.WDRCurveAlignLDRtoHDR.u32LDRWDRCurve[i] = (handle->IQAPI20.WDRCurveAlignLDRtoHDR.u32LDRWDRCurve[i] + smoWgtCnt / 2) / smoWgtCnt;
            }
        }
        if (fcKnots[63] > 0xfffff)
        {
            fcSmoothKnotMax = IQ_UTILITY_MinMaxNormalizationU64(fcKnots[63], fcKnots[62], 0xfffff, handle->IQAPI20.WDRCurveAlignLDRtoHDR.u32LDRWDRCurve[62], handle->IQAPI20.WDRCurveAlignLDRtoHDR.u32LDRWDRCurve[63]);
            handle->IQAPI20.WDRCurveAlignLDRtoHDR.u32LDRWDRCurve[63] = fcSmoothKnotMax - handle->IQAPI20.WDRCurveAlignLDRtoHDR.u32LDRWDRCurve[62];
        }
RELEASE:
        ISP_SYS_MemRelease(&input);
        ISP_SYS_MemRelease(&output);
        ISP_SYS_MemRelease(&fcKnots);
        ISP_SYS_MemRelease(&fcIn);
        ISP_SYS_MemRelease(&fcOut);
        ISP_SYS_MemRelease(&smoWgt);
        for (i = 0; i < 63; i++)
        {
            handle->IQAPI20.WDRCurveAlignLDRtoHDR.u8WDRCurveSft[i] = IQ_CLIP(handle->IQAPI20.WDRCurveAlignLDRtoHDR.u8WDRCurveSft[i] - 4, 1, 15);
        }
        handle->IQAPI20.WDRCurveAlignLDRtoHDR.u8CompleteFlag = 1;
        if (ret != 0)
        {
            return ret;
        }
    }
    if (handle->IQAPI20.WDRCurveAlignLDRtoHDR.bEnable != E_SS_IQ_FALSE)
    {
        wdrInputNodeBase = 0;
        for (i = 0; i < 31; i++)
        {
            *(MS_U16 *)&handle->iq_sub.IQ_WDRLOC.data[445 + i * 2] = IQ_MIN(handle->IQAPI20.WDRCurveAlignLDRtoHDR.u32LDRWDRCurve[i] >> 4, 0xfff);
            handle->iq_sub.IQ_WDRLOC.data[382 + i] = IQ_MIN(handle->IQAPI20.WDRCurveAlignLDRtoHDR.u8WDRCurveSft[i] + 4, 19);
            wdrInputNodeBase += 1 << handle->iq_sub.IQ_WDRLOC.data[382 + i];
        }
        wdrCurveKnotValue = handle->IQAPI20.WDRCurveAlignLDRtoHDR.u32LDRWDRCurve[31];
        if (wdrInputNodeBase > 0xfffff)
        {
            wdrCurveKnotValue += handle->IQAPI20.WDRCurveAlignLDRtoHDR.u32LDRWDRCurve[30];
        }
        *(MS_U16 *)&handle->iq_sub.IQ_WDRLOC.data[507] = IQ_MIN(wdrCurveKnotValue >> 4, 0xfff);
        handle->IQAPI20.WDRCurveAlignLDRtoHDR.u8CompleteFlag = 1;
    }
    return 0;
}

int IQ_REGSET_Wdrloc(iq_handle_t *handle)
{
    MS_U8 en;
    IQMode_e nMode;
    IQ_WDRLOC_CFG *pSub;

    pSub = &handle->iq_sub.IQ_WDRLOC;
    if ((handle->IqInput->nMode == IQ_MODE_HDR || handle->IqInput->nMode == IQ_MODE_HDR_EMBED) && (handle->doIPMode[E_WDRLOC] != E_IQ_OP_API20 || handle->IQAPI20.BYPASS.BypassCHK[E_API20_WDR_LOC] != 1))
    {
        pSub->data[IQ_WDRLOC_EN] = 1;
    }
    if (handle->uFCurveSmoEnInit == 0 && IQ_REGSET_WDRCurveAlignHDRtoLDR(handle) != 0)
    {
        return -1;
    }
    nMode = handle->IqInput->nMode;
    if (nMode == IQ_MODE_HDR && IQ_REGSET_WDRCurveAlignHDRtoLDR(handle) != 0)
    {
        return -1;
    }
    if (nMode == IQ_MODE_NORMAL && IQ_REGSET_WDRCurveAlignLDRtoHDR(handle) != 0)
    {
        return -1;
    }
    IQ_REGSET_WdrlocCalcNrThGain(handle);
    en = pSub->data[IQ_WDRLOC_EN];
    if (en == 0)
    {
        if (handle->iq_sub.IQ_PFC.data[IQ_PFC_EN] != 1 && handle->iq_sub.IQ_DEFOG.data[IQ_DEFOG_EN] != 1)
        {
            return 0;
        }
        pSub->data[IQ_WDRLOC_DEFAULT] = 1;
        return 0;
    }
    if (en != 1)
    {
        return 0;
    }
    pSub->data[IQ_WDRLOC_DEFAULT] = 0;
    return 0;
}

int IQ_REGSET_Spikenr(iq_handle_t *handle)
{
    IQ_SPIKENR_CFG *pSub = &handle->iq_sub.IQ_SPIKENR;
    MS_U8 ratio = IQ_REGSET_TEMP_RATIO(handle, u8NRDeSpikeRatio, 50);

    pSub->data[IQ_SPIKENR_NR_COEF] = _IQ_REGSET_Ratio50(pSub->data[IQ_SPIKENR_NR_COEF], ratio, 16);
    return 0;
}

int IQ_REGSET_Sdc(iq_handle_t *handle)
{
    return 0;
}

int IQ_REGSET_Dm(iq_handle_t *handle)
{
    return 0;
}

int IQ_REGSET_Gamac2aisp(iq_handle_t *handle)
{
    return 0;
}

int IQ_REGSET_R2y(iq_handle_t *handle)
{
    return 0;
}

int IQ_REGSET_Ycct(iq_handle_t *handle)
{
    return 0;
}

int IQ_REGSET_Darkshading(iq_handle_t *handle)
{
    return 0;
}

int IQ_REGSET_InterpaDointerDefog(iq_handle_t *handle, MS_U8 fog_indx, MS_U8 mode)
{
    IQ_DEFOG_CFG *pCfg = mode == E_IQ_OP_API20 ? handle->iq_api20.IQ_DEFOG : handle->iq.IQ_DEFOG;
    MS_U8 fogL = fog_indx == 0 ? 0 : fog_indx - 1;

    _IQ_REGSET_InterCfg(handle, IQ_REGSET_TAGS(DEFOG, DEFOG_EN), g_iqDefogOffset, handle->iq_info3a.fog_th_now, handle->iq_info3a.fog_th[fogL], handle->iq_info3a.fog_th[fog_indx], pCfg[fogL].data, pCfg[fog_indx].data, handle->iq_sub.IQ_DEFOG.data);
    return 0;
}

int IQ_REGSET_IqSetDefog(iq_handle_t *handle, MS_U8 isoind, MS_U8 fog_indx, MS_U8 mode)
{
    MS_U32 fogPast;
    int fogNew = fog_indx;

    if (mode == E_IQ_OP_STOP)
    {
        return -1;
    }
    if (mode == E_IQ_OP_TUN)
    {
        IQ_REGSET_LOAD(handle, DEFOG, DEFOG_EN, g_iqDefogOffset);
    }
    fogPast = handle->iq_info3a.fog_indx_past;
    if (fogPast != fog_indx)
    {
        fogNew = fogPast < fog_indx ? fogPast + 1 : fogPast - 1;
        fogNew = IQ_MIN(fogNew, 15);
    }
    fog_indx = fogNew;
    handle->iq_info3a.fog_indx = fog_indx;
    IQ_REGSET_InterpaDointerDefog(handle, handle->iq_info3a.fog_indx, mode);
    IQ_SHADOW_RegSetDefog(handle, &handle->iq_sub.IQ_DEFOG);
    handle->iq_info3a.fog_indx_past = fog_indx;
    return 0;
}

int IQ_REGSET_Defog(iq_handle_t *handle)
{
    return 0;
}

int IQ_REGSET_Nlm(iq_handle_t *handle)
{
    return 0;
}

int IQ_REGSET_Xnr(iq_handle_t *handle)
{
    return 0;
}

int IQ_REGSET_Roi(iq_handle_t *handle)
{
    return 0;
}

int IQ_REGSET_Yee(iq_handle_t *handle)
{
    IQ_YEE_CFG *pSub = &handle->iq_sub.IQ_YEE;
    MS_U8 ratioP = IQ_REGSET_TEMP_RATIO(handle, u8SharpnessRatio[0], 50);
    MS_U8 ratioN = IQ_REGSET_TEMP_RATIO(handle, u8SharpnessRatio[1], 50);
    int i;

    for (i = 0; i < 9; i++)
    {
        pSub->data[IQ_YEE_SCALE_P + i] = _IQ_REGSET_Ratio50(pSub->data[IQ_YEE_SCALE_P + i], ratioP, 255);
        pSub->data[IQ_YEE_SCALE_N + i] = _IQ_REGSET_Ratio50(pSub->data[IQ_YEE_SCALE_N + i], ratioN, 255);
    }
    return 0;
}

int IQ_REGSET_Yee1(iq_handle_t *handle)
{
    IQ_YEE1_CFG *pSub = &handle->iq_sub.IQ_YEE1;
    MS_U8 ratioP = IQ_REGSET_TEMP_RATIO(handle, u8SharpnessRatio[0], 50);
    MS_U8 ratioN = IQ_REGSET_TEMP_RATIO(handle, u8SharpnessRatio[1], 50);
    int i;

    for (i = 0; i < 9; i++)
    {
        pSub->data[IQ_YEE1_SCALE_P + i] = _IQ_REGSET_Ratio50(pSub->data[IQ_YEE1_SCALE_P + i], ratioP, 255);
        pSub->data[IQ_YEE1_SCALE_N + i] = _IQ_REGSET_Ratio50(pSub->data[IQ_YEE1_SCALE_N + i], ratioN, 255);
    }
    return 0;
}

int IQ_REGSET_Siir(iq_handle_t *handle)
{
    return 0;
}

int IQ_REGSET_Aclut(iq_handle_t *handle)
{
    return 0;
}

int IQ_REGSET_Pfc(iq_handle_t *handle)
{
    return 0;
}

int IQ_REGSET_Gnr(iq_handle_t *handle)
{
    IQ_GNR_CFG *pSub = &handle->iq_sub.IQ_GNR;
    MS_U8 ratio;
    int i;

    for (i = 0; i < 16; i++)
    {
        pSub->data[IQ_GNR_NRSTR_BY_TXT + i] = IQ_MIN(pSub->data[IQ_GNR_NRSTR_BY_TXT + i] - 64, 64);
    }
    ratio = IQ_REGSET_TEMP_RATIO(handle, u8NRLumaRatio, 50);
    for (i = 0; i < 2; i++)
    {
        IQCFG_U16(*pSub, IQ_GNR_SMO_STR + i * 2) = _IQ_REGSET_Clip(0xfff - ratio * (0xfff - IQCFG_U16(*pSub, IQ_GNR_SMO_STR + i * 2)) / 50, 0, 0xfff);
        IQCFG_U16(*pSub, IQ_GNR_NRSTR + i * 2) = _IQ_REGSET_Ratio50(IQCFG_U16(*pSub, IQ_GNR_NRSTR + i * 2), ratio, 256);
    }
    return 0;
}

int IQ_REGSET_Uvm(iq_handle_t *handle)
{
    return 0;
}

int IQ_REGSET_Wdrgbl(iq_handle_t *handle)
{
    return 0;
}

int IQ_REGSET_Lce(iq_handle_t *handle)
{
    return 0;
}

int IQ_REGSET_Dlc(iq_handle_t *handle)
{
    return 0;
}

int IQ_REGSET_Uvc(iq_handle_t *handle)
{
    return 0;
}

int IQ_REGSET_Ixc(iq_handle_t *handle)
{
    return 0;
}

int IQ_REGSET_Fcc(iq_handle_t *handle)
{
    return 0;
}

int IQ_REGSET_Ack(iq_handle_t *handle)
{
    return 0;
}

int IQ_REGSET_Adjuv(iq_handle_t *handle)
{
    return 0;
}

int IQ_REGSET_Mxnr(iq_handle_t *handle)
{
    return 0;
}

int IQ_REGSET_Yuvgama(iq_handle_t *handle)
{
    return 0;
}

static MS_U8 _IQ_REGSET_ScaleUvm(MS_U8 data, MS_U8 ratio)
{
    return _IQ_REGSET_Ratio50(data & 0x7f, ratio, 127) | (data & 0x80);
}

int IQ_REGSET_Ycuvm10(iq_handle_t *handle)
{
    IQ_YCUVM10_CFG *pSub = &handle->iq_sub.IQ_YCUVM10;
    MS_U8 ratio = IQ_REGSET_TEMP_RATIO(handle, u8SaturationRatio, 50);

    pSub->data[IQ_UVM10_M] = _IQ_REGSET_ScaleUvm(pSub->data[IQ_UVM10_M], ratio);
    pSub->data[IQ_UVM10_M + 3] = _IQ_REGSET_ScaleUvm(pSub->data[IQ_UVM10_M + 3], ratio);
    if (handle->IQAPI20.CTG_Flag.uColorToGray == 1)
    {
        pSub->data[IQ_YC10_EN] = 1;
        pSub->data[IQ_UVM10_M] = 0;
        pSub->data[IQ_UVM10_M + 1] = 0;
        pSub->data[IQ_UVM10_M + 2] = 0;
        pSub->data[IQ_UVM10_M + 3] = 0;
    }
    return 0;
}

int IQ_REGSET_Colortrans(iq_handle_t *handle)
{
    return 0;
}

int IQ_REGSET_IqIpBypassAll(iq_handle_t *handle, MS_U8 iqDebugPrintFlag, MS_U8 E_ID)
{
    IQ_DECOMP_CFG *cfg;
    IQ_SPIKENR_CFG *cfg_10;
    IQ_DM_CFG *cfg_11;
    IQ_CCM_CFG *cfg_12;
    IQ_HSV_CFG *cfg_13;
    IQ_GAMA_C2A_ISP_CFG *cfg_14;
    IQ_R2Y_CFG *cfg_15;
    IQ_XNR_CFG *cfg_16;
    IQ_YEE_CFG *cfg_17;
    IQ_YEE1_CFG *cfg_18;
    IQ_SIIR_CFG *cfg_19;
    IQ_PFC_CFG *cfg_20;
    IQ_GNR_CFG *cfg_21;
    IQ_ADJUV_CFG *cfg_22;
    IQ_YUVGAMA_CFG *cfg_23;
    IQ_YCUVM10_CFG *cfg_24;
    IQ_COLORTRANS_CFG *cfg_25;
    IQ_DARK_SHADING_CFG *cfg_26;
    IQ_YC_CT_CFG *cfg_27;

    switch (E_ID)
    {
        case 0:
            cfg = &handle->iq_sub.IQ_DECOMP;
            cfg->data[IQ_DECOMP_EN] = 0;
            IQ_SHADOW_RegSetDecomp(handle, cfg);
            handle->doIPEn[E_DECOMP] = E_IQ_OFF;
            break;
        case 2:
            handle->iq_sub.IQ_NR3D.data[IQ_NR3D_STR] = 0;
            IQ_SHADOW_RegSetNr3d(handle, &handle->iq_sub.IQ_NR3D);
            handle->doIPEn[E_NR3D] = E_IQ_OFF;
            break;
        case 4:
            handle->iq_sub.IQ_FPN.data[IQ_FPN_EN] = 0;
            IQ_SHADOW_RegSetFpn(handle, &handle->iq_sub.IQ_FPN);
            handle->doIPEn[E_FPN] = E_IQ_OFF;
            break;
        case 7:
            handle->iq_sub.IQ_OBC_P1.data[IQ_OBC_P1_EN] = 0;
            IQ_SHADOW_RegSetObcP1(handle, &handle->iq_sub.IQ_OBC_P1);
            handle->doIPEn[E_OBC_P1] = E_IQ_OFF;
            break;
        case 10:
            handle->iq_sub.IQ_LSC.data[IQ_LSC_EN] = 0;
            IQ_SHADOW_RegSetLsc(handle, &handle->iq_sub.IQ_LSC);
            handle->doIPEn[E_LSC] = E_IQ_OFF;
            break;
        case 12:
            handle->iq_sub.IQ_ALSC.data[IQ_ALSC_EN] = 0;
            IQ_SHADOW_RegSetAlsc(handle, &handle->iq_sub.IQ_ALSC);
            handle->doIPEn[E_ALSC] = E_IQ_OFF;
            break;
        case 14:
            handle->iq_sub.IQ_HDR.data[IQ_HDR_EN] = 0;
            IQ_SHADOW_RegSetHdr(handle, &handle->iq_sub.IQ_HDR);
            handle->doIPEn[E_HDR] = E_IQ_OFF;
            break;
        case 16:
            handle->iq_sub.IQ_DPC.data[IQ_DPC_LIGHT_EN] = 0;
            handle->iq_sub.IQ_DPC.data[IQ_DPC_DARK_EN] = 0;
            IQ_SHADOW_RegSetDpc(handle, &handle->iq_sub.IQ_DPC);
            handle->doIPEn[E_DPC] = E_IQ_OFF;
            break;
        case 18:
            handle->iq_sub.IQ_ANTICT.data[IQ_ANTICT_EN] = 0;
            IQ_SHADOW_RegSetAntict(handle, &handle->iq_sub.IQ_ANTICT);
            handle->doIPEn[E_ANTICT] = E_IQ_OFF;
            break;
        case 21:
            handle->iq_sub.IQ_WDRLOC.data[IQ_WDRLOC_EN] = 0;
            IQ_SHADOW_RegSetWdrloc(handle, &handle->iq_sub.IQ_WDRLOC);
            handle->doIPEn[E_WDRLOC] = E_IQ_OFF;
            break;
        case 22:
            cfg_10 = &handle->iq_sub.IQ_SPIKENR;
            cfg_10->data[IQ_SPIKENR_EN] = 0;
            IQ_SHADOW_RegSetSpikenr(handle, cfg_10);
            handle->doIPEn[E_SPIKENR] = E_IQ_OFF;
            break;
        case 24:
            cfg_11 = &handle->iq_sub.IQ_DM;
            cfg_11->data[IQ_DM_EN] = 0;
            IQ_SHADOW_RegSetDm(handle, cfg_11);
            handle->doIPEn[E_DM] = E_IQ_OFF;
            break;
        case 25:
            cfg_12 = &handle->iq_sub.IQ_CCM;
            cfg_12->data[IQ_CCM_EN] = 0;
            IQ_SHADOW_RegSetCcm(handle, cfg_12);
            handle->doIPEn[E_CCM] = E_IQ_OFF;
            break;
        case 26:
            cfg_13 = &handle->iq_sub.IQ_HSV;
            cfg_13->data[IQ_HSV_EN] = 0;
            IQ_SHADOW_RegSetHsv(handle, cfg_13);
            handle->doIPEn[E_HSV] = E_IQ_OFF;
            break;
        case 27:
            cfg_14 = &handle->iq_sub.IQ_GAMA_C2A_ISP;
            cfg_14->data[IQ_GAMA_C2A_ISP_EN] = 0;
            IQ_SHADOW_RegSetGamac2aisp(handle, cfg_14);
            handle->doIPEn[E_GAMA_C2A_ISP] = E_IQ_OFF;
            break;
        case 28:
            cfg_15 = &handle->iq_sub.IQ_R2Y;
            cfg_15->data[IQ_R2Y_EN] = 0;
            IQ_SHADOW_RegSetR2y(handle, cfg_15);
            handle->doIPEn[E_R2Y] = E_IQ_OFF;
            break;
        case 30:
            cfg_16 = &handle->iq_sub.IQ_XNR;
            cfg_16->data[IQ_XNR_EN] = 0;
            IQ_SHADOW_RegSetXnr(handle, cfg_16);
            handle->doIPEn[E_XNR] = E_IQ_OFF;
            break;
        case 31:
            cfg_17 = &handle->iq_sub.IQ_YEE;
            cfg_17->data[IQ_YEE_EN] = 0;
            IQ_SHADOW_RegSetYee(handle, cfg_17);
            handle->doIPEn[E_YEE] = E_IQ_OFF;
            break;
        case 32:
            cfg_19 = &handle->iq_sub.IQ_SIIR;
            cfg_19->data[IQ_SIIR_EN] = 0;
            IQ_SHADOW_RegSetSiir(handle, cfg_19);
            handle->doIPEn[E_SIIR] = E_IQ_OFF;
            break;
        case 34:
            cfg_20 = &handle->iq_sub.IQ_PFC;
            cfg_20->data[IQ_PFC_EN] = 0;
            IQ_SHADOW_RegSetPfc(handle, cfg_20);
            handle->doIPEn[E_PFC] = E_IQ_OFF;
            break;
        case 35:
            cfg_21 = &handle->iq_sub.IQ_GNR;
            cfg_21->data[IQ_GNR_EN] = 0;
            IQ_SHADOW_RegSetGnr(handle, cfg_21);
            handle->doIPEn[E_GNR] = E_IQ_OFF;
            break;
        case 44:
            cfg_22 = &handle->iq_sub.IQ_ADJUV;
            cfg_22->data[IQ_ADJUV_UV_BY_Y_EN] = 0;
            cfg_22->data[IQ_ADJUV_UV_BY_S_OPT] = 0;
            IQ_SHADOW_RegSetAdjuv(handle, cfg_22);
            handle->doIPEn[E_ADJUV] = E_IQ_OFF;
            break;
        case 46:
            cfg_23 = &handle->iq_sub.IQ_YUVGAMA;
            cfg_23->data[IQ_YUVGAMA_EN] = 0;
            IQ_SHADOW_RegSetYuvgama(handle, cfg_23);
            handle->doIPEn[E_YUVGAMA] = E_IQ_OFF;
            break;
        case 47:
            cfg_24 = &handle->iq_sub.IQ_YCUVM10;
            cfg_24->data[IQ_YC10_EN] = 0;
            IQ_SHADOW_RegSetYcuvm10(handle, cfg_24);
            handle->doIPEn[E_YCUVM10] = E_IQ_OFF;
            break;
        case 48:
            cfg_25 = &handle->iq_sub.IQ_COLORTRANS;
            cfg_25->data[IQ_COLORTRANS_MIX_EN] = 0;
            IQ_SHADOW_RegSetColortrans(handle, cfg_25);
            handle->doIPEn[E_COLORTRANS] = E_IQ_OFF;
            break;
        case 57:
            cfg_18 = &handle->iq_sub.IQ_YEE1;
            cfg_18->data[IQ_YEE1_EN] = 0;
            IQ_SHADOW_RegSetYee1(handle, cfg_18);
            handle->doIPEn[E_YEE1] = E_IQ_OFF;
            break;
        case 58:
            cfg_26 = &handle->iq_sub.IQ_DARK_SHADING;
            cfg_26->data[IQ_DARK_SHADING_EN] = 0;
            IQ_SHADOW_RegSetDarkshading(handle, cfg_26);
            handle->doIPEn[E_DARK_SHADING] = E_IQ_OFF;
            break;
        case 59:
            cfg_27 = &handle->iq_sub.IQ_YC_CT;
            cfg_27->data[IQ_YC_CT_YUV422IN_EN] = 0;
            IQ_SHADOW_RegSetYcct(handle, cfg_27);
            handle->doIPEn[E_YC_CT] = E_IQ_OFF;
            break;
        case 61:
            handle->iq_sub.IQ_YC_CT.data[IQ_YC_CT_YUV422IN_EN] = 0;
            IQ_SHADOW_RegSetDefog(handle, &handle->iq_sub.IQ_DEFOG);
            handle->doIPEn[E_DEFOG] = E_IQ_OFF;
            break;
        case 64:
            handle->iq_sub.IQ_DOBC.data[IQ_DOBC_EN] = 0;
            IQ_SHADOW_RegSetDobc(handle, &handle->iq_sub.IQ_DOBC);
            handle->doIPEn[E_DOBC] = E_IQ_OFF;
            break;
        case 66:
            handle->iq_sub.IQ_OGO.data[IQ_OGO_EN] = 0;
            IQ_SHADOW_RegSetOgo(handle, &handle->iq_sub.IQ_OGO);
            handle->doIPEn[E_OGO] = E_IQ_OFF;
            break;
        case 67:
            handle->iq_sub.IQ_AIBNR.data[IQ_AIBNR_ANF_EN] = 0;
            IQ_SHADOW_RegSetAibnr(handle, &handle->iq_sub.IQ_AIBNR);
            handle->doIPEn[E_AIBNR] = E_IQ_OFF;
            break;
        case 68:
            handle->iq_sub.IQ_DECOMP_P1.data[IQ_DECOMP_P1_EN] = 0;
            IQ_SHADOW_RegSetDecompP1(handle, &handle->iq_sub.IQ_DECOMP_P1);
            handle->doIPEn[E_DECOMP_P1] = E_IQ_OFF;
    }
    return 0;
}

int IQ_REGSET_IqYuv2BayerInit(iq_handle_t *handle)
{
    MS_S32 i;

    for (i = 0; i < 69; i++)
    {
        if ((i & 0xfffffffb) != 24)
        {
            IQ_REGSET_IqIpBypassAll(handle, 0, i);
        }
    }
    return 0;
}

int IQ_REGSET_IqYuvInit(iq_handle_t *handle)
{
    MS_S32 i;
    MS_U8 E_ID;

    for (i = 0; i < 69; i++)
    {
        E_ID = i;
        IQ_REGSET_IqIpBypassAll(handle, 0, E_ID);
    }
    return 0;
}

int IQ_REGSET_InitTriggerMode(iq_handle_t *handle)
{
    MS_S32 i;
    IQ_PARA_CODE doIP;

    handle->doIP[E_DECOMP] = IQ_PA_ISO;
    handle->doIP[E_DECOMP_P1] = IQ_PA_ISO;
    handle->doIP[E_NR3D] = IQ_PA_ISO;
    handle->doIP[E_FPN] = IQ_PA_ISO;
    handle->doIP[E_AIBNR] = IQ_PA_ISO;
    handle->doIP[E_DOBC] = IQ_PA_ISO;
    handle->doIP[E_OGO] = IQ_PA_ISO;
    handle->doIP[E_OBC_P1] = IQ_PA_ISO;
    handle->doIP[E_LSC] = IQ_PA_CCT;
    handle->doIP[E_ALSC] = IQ_PA_CCT;
    handle->doIP[E_DPC] = IQ_PA_ISO;
    handle->doIP[E_ANTICT] = IQ_PA_ISO;
    handle->doIP[E_LOG] = IQ_PA_ISO;
    handle->doIP[E_WDRLOC] = IQ_PA_ISO;
    handle->doIP[E_SPIKENR] = IQ_PA_ISO;
    handle->doIP[E_DM] = IQ_PA_ISO;
    handle->doIP[E_GAMA_C2A_ISP] = IQ_PA_ISO;
    handle->doIP[E_R2Y] = IQ_PA_ISO;
    handle->doIP[E_XNR] = IQ_PA_ISO;
    handle->doIP[E_YEE] = IQ_PA_ISO;
    handle->doIP[E_YEE1] = IQ_PA_ISO;
    handle->doIP[E_SIIR] = IQ_PA_ISO;
    handle->doIP[E_GNR] = IQ_PA_ISO;
    handle->doIP[E_ADJUV] = IQ_PA_ISO;
    handle->doIP[E_YUVGAMA] = IQ_PA_ISO;
    handle->doIP[E_YCUVM10] = IQ_PA_ISO;
    handle->doISOCnt = 0;
    handle->doCCTCnt = 0;
    handle->doIP[E_HDR] = IQ_PA_ALL;
    handle->doIP[E_CCM] = IQ_PA_ALL;
    handle->doIP[E_HSV] = IQ_PA_ALL;
    handle->doIP[E_PFC] = IQ_PA_ALL;
    handle->doIP[E_COLORTRANS] = IQ_PA_ISO;
    handle->doIP[E_DARK_SHADING] = IQ_PA_ISO;
    handle->doIP[E_YC_CT] = IQ_PA_ISO;
    handle->doIP[E_DEFOG] = IQ_PA_ISO;
    handle->doIP[E_ITP] = IQ_PA_INIT;
    handle->doIP[E_IQINFO] = IQ_PA_INIT;
    handle->doIP[E_SHOWLUT] = IQ_PA_INIT;
    handle->doIP[E_INDTBL] = IQ_PA_INIT;
    handle->doIP[E_TEMPTURE] = IQ_PA_INIT;
    handle->doIP[E_PARAINTER] = IQ_PA_INIT;
    for (i = 0; i < E_BLKMAX; i++)
    {
        doIP = handle->doIP[i];
        if (doIP != IQ_PA_INIT && doIP != IQ_PA_KEEP)
        {
            handle->doALL[handle->doALLCnt++] = i;
        }
        if (doIP == IQ_PA_ALL || doIP == IQ_PA_ISO)
        {
            handle->doISO[handle->doISOCnt++] = i;
        }
        if (doIP == IQ_PA_ALL || doIP == IQ_PA_CCT)
        {
            handle->doCCT[handle->doCCTCnt++] = i;
        }
        handle->doIPMode[i] = E_IQ_OP_TUN;
        handle->doIPTrig[i] = E_IQ_IP_TRIG_KEEP;
        handle->doIPStatus[i] = 255;
    }
    return 0;
}

int IQ_REGSET_InitIPstatus(iq_handle_t *handle)
{
    int i;

    for (i = 0; i < 69; i++)
    {
        handle->doIPEn[i] = E_IQ_ON;
    }
    return 0;
}

int IQ_REGSET_IqSetNeMode(iq_handle_t *handle)
{
    handle->NR3D_CALI_NE_ENABLE = E_IQ_ON;
    return 0;
}

int IQ_REGSET_InitParameters(iq_handle_t *handle)
{
    IQMode_e nMode;

    CamOsMemset(handle->ne0.cal_motion_th, 64, sizeof(handle->ne0.cal_motion_th));
    CamOsMemset(handle->ne0.cal_motion_gain, 64, 192);
    handle->bIsRetrigger = 0;
    handle->bIsYEEDbg = 0;
    handle->bIsHSVDbg = 0;
    nMode = handle->IqInput->nMode;
    if (nMode == IQ_MODE_YUV2BAYER)
    {
        IQ_REGSET_IqYuv2BayerInit(handle);
        return 0;
    }
    if (nMode == IQ_MODE_YUV)
    {
        IQ_REGSET_IqYuvInit(handle);
    }
    return 0;
}

int IQ_REGSET_IqSetInit(iq_handle_t *handle)
{
    IQ_REGSET_IqParseInit(handle, 1);
    IQ_REGSET_IqSetItp(handle, 1);
    return 0;
}

int IQ_REGSET_IqSetAll(iq_handle_t *handle, MS_U8 ip_ind, MS_U8 isoind, MS_U8 mod)
{
    MS_U8 cct_ind_now;
    MS_U8 fogind;

    if (handle->doIPEn[ip_ind] == E_IQ_OFF)
    {
        return 0;
    }
    if (handle->doIPStatus[ip_ind] == handle->frameCnt && handle->doIPStatus[ip_ind] != 0)
    {
        return 0;
    }
    handle->doIPStatus[ip_ind] = handle->frameCnt;
    if (mod == E_IQ_OP_STOP)
    {
        return -1;
    }
    cct_ind_now = handle->iq_info3a.cct_ind_now;
    fogind = handle->iq_info3a.fog_indx;
    switch (ip_ind)
    {
        case E_DECOMP:
            if (mod == E_IQ_OP_TUN)
            {
                IQ_REGSET_LOAD(handle, DECOMP, DECOMP_EN, g_iqDecompOffset);
            }
            IQ_REGSET_COPY(handle, mod, DECOMP);
            IQ_SHADOW_RegSetDecomp(handle, &handle->iq_sub.IQ_DECOMP);
            break;
        case E_DECOMP_P1:
            if (mod == E_IQ_OP_TUN)
            {
                IQ_REGSET_LOAD(handle, DECOMP_P1, DECOMP_P1_EN, g_iqDecompP1Offset);
            }
            IQ_REGSET_COPY(handle, mod, DECOMP_P1);
            IQ_SHADOW_RegSetDecompP1(handle, &handle->iq_sub.IQ_DECOMP_P1);
            break;
        case E_AIBNR:
            if (mod == E_IQ_OP_TUN)
            {
                IQ_REGSET_LOAD(handle, AIBNR, AIBNR_ANF_EN, g_iqAibnrOffset);
            }
            IQ_REGSET_INTER_GAIN(handle, mod, AIBNR, AIBNR_ANF_EN, g_iqAibnrOffset, isoind);
            IQ_REGSET_Aibnr(handle);
            IQ_SHADOW_RegSetAibnr(handle, &handle->iq_sub.IQ_AIBNR);
            break;
        case E_NR3D:
            if (mod == E_IQ_OP_TUN)
            {
                IQ_REGSET_LOAD(handle, NR3D, NR3D_EN, g_iqNr3dOffset);
            }
            IQ_REGSET_INTER_GAIN(handle, mod, NR3D, NR3D_EN, g_iqNr3dOffset, isoind);
            IQ_REGSET_Nr3d(handle);
            IQ_SHADOW_RegSetNr3d(handle, &handle->iq_sub.IQ_NR3D);
            break;
        case E_FPN:
            if (mod == E_IQ_OP_TUN)
            {
                IQ_REGSET_LOAD(handle, FPN, FPN_EN, g_iqFpnOffset);
            }
            IQ_REGSET_INTER_GAIN(handle, mod, FPN, FPN_EN, g_iqFpnOffset, isoind);
            IQ_REGSET_Fpn(handle);
            IQ_SHADOW_RegSetFpn(handle, &handle->iq_sub.IQ_FPN);
            break;
        case E_DOBC:
            if (mod == E_IQ_OP_TUN)
            {
                IQ_REGSET_LOAD(handle, DOBC, DOBC_EN, g_iqDobcOffset);
            }
            IQ_REGSET_INTER_GAIN(handle, mod, DOBC, DOBC_EN, g_iqDobcOffset, isoind);
            IQ_REGSET_Dobc(handle);
            IQ_SHADOW_RegSetDobc(handle, &handle->iq_sub.IQ_DOBC);
            break;
        case E_OGO:
            if (mod == E_IQ_OP_TUN)
            {
                IQ_REGSET_LOAD(handle, OGO, OGO_EN, g_iqOgoOffset);
            }
            IQ_REGSET_INTER_GAIN(handle, mod, OGO, OGO_EN, g_iqOgoOffset, isoind);
            IQ_SHADOW_RegSetOgo(handle, &handle->iq_sub.IQ_OGO);
            break;
        case E_OBC_P1:
            if (mod == E_IQ_OP_TUN)
            {
                IQ_REGSET_LOAD(handle, OBC_P1, OBC_P1_EN, g_iqObcP1Offset);
            }
            IQ_REGSET_INTER_GAIN(handle, mod, OBC_P1, OBC_P1_EN, g_iqObcP1Offset, isoind);
            IQ_REGSET_ObcP1(handle);
            IQ_SHADOW_RegSetObcP1(handle, &handle->iq_sub.IQ_OBC_P1);
            break;
        case E_LSC:
            if (mod == E_IQ_OP_TUN)
            {
                IQ_REGSET_LOAD(handle, LSC, LSC_EN, g_iqLscOffset);
            }
            IQ_REGSET_INTER_CCT(handle, mod, LSC, LSC_EN, g_iqLscOffset);
            IQ_REGSET_Lsc(handle);
            IQ_SHADOW_RegSetLsc(handle, &handle->iq_sub.IQ_LSC);
            break;
        case E_ALSC:
            if (mod == E_IQ_OP_TUN)
            {
                IQ_REGSET_LOAD(handle, ALSC, ALSC_EN, g_iqAlscOffset);
            }
            IQ_REGSET_INTER_CCT(handle, mod, ALSC, ALSC_EN, g_iqAlscOffset);
            IQ_REGSET_Alsc(handle);
            if (IQ_SHADOW_RegSetAlsc(handle, &handle->iq_sub.IQ_ALSC) != 0)
            {
                handle->IQAPI20.APITrigger.APICHK[E_API20_ALSC] = 1;
            }
            break;
        case E_HDR:
            if (mod == E_IQ_OP_TUN)
            {
                IQ_REGSET_LOAD(handle, HDR, HDR_EN, g_iqHdrOffset);
            }
            IQ_REGSET_INTER_GAIN(handle, mod, HDR, HDR_EN, g_iqHdrOffset, isoind);
            IQ_SHADOW_RegSetHdr(handle, &handle->iq_sub.IQ_HDR);
            break;
        case E_DPC:
            if (mod == E_IQ_OP_TUN)
            {
                IQ_REGSET_LOAD(handle, DPC, DPC_EN, g_iqDpcOffset);
            }
            IQ_REGSET_INTER_GAIN(handle, mod, DPC, DPC_EN, g_iqDpcOffset, isoind);
            IQ_SHADOW_RegSetDpc(handle, &handle->iq_sub.IQ_DPC);
            break;
        case E_ANTICT:
            if (mod == E_IQ_OP_TUN)
            {
                IQ_REGSET_LOAD(handle, ANTICT, ANTICT_EN, g_iqAntictOffset);
            }
            IQ_REGSET_INTER_GAIN(handle, mod, ANTICT, ANTICT_EN, g_iqAntictOffset, isoind);
            IQ_REGSET_Antict(handle);
            IQ_SHADOW_RegSetAntict(handle, &handle->iq_sub.IQ_ANTICT);
            break;
        case E_LOG:
            if (mod == E_IQ_OP_TUN)
            {
                IQ_REGSET_LOAD(handle, LOG, LOG_EN, g_iqLogOffset);
            }
            IQ_REGSET_COPY(handle, mod, LOG);
            IQ_REGSET_Log(handle);
            IQ_SHADOW_RegSetLog(handle, &handle->iq_sub.IQ_LOG);
            break;
        case E_WDRLOC:
            if (mod == E_IQ_OP_TUN)
            {
                IQ_REGSET_LOAD(handle, WDRLOC, WDRLOC_DEFAULT, g_iqWdrlocOffset);
            }
            IQ_REGSET_INTER_GAIN(handle, mod, WDRLOC, WDRLOC_DEFAULT, g_iqWdrlocOffset, isoind);
            if (IQ_REGSET_Wdrloc(handle) == 0)
            {
                IQ_SHADOW_RegSetWdrloc(handle, &handle->iq_sub.IQ_WDRLOC);
            }
            break;
        case E_SPIKENR:
            if (mod == E_IQ_OP_TUN)
            {
                IQ_REGSET_LOAD(handle, SPIKENR, SPIKENR_EN, g_iqSpikenrOffset);
            }
            IQ_REGSET_INTER_GAIN(handle, mod, SPIKENR, SPIKENR_EN, g_iqSpikenrOffset, isoind);
            IQ_REGSET_Spikenr(handle);
            IQ_SHADOW_RegSetSpikenr(handle, &handle->iq_sub.IQ_SPIKENR);
            break;
        case E_DM:
            if (mod == E_IQ_OP_TUN)
            {
                IQ_REGSET_LOAD(handle, DM, DM_EN, g_iqDmOffset);
            }
            IQ_REGSET_INTER_GAIN(handle, mod, DM, DM_EN, g_iqDmOffset, isoind);
            IQ_SHADOW_RegSetDm(handle, &handle->iq_sub.IQ_DM);
            break;
        case E_CCM:
            IQ_REGSET_IqSetCcm(handle, isoind, cct_ind_now, mod);
            IQ_REGSET_IqSetHsv(handle, isoind, cct_ind_now, mod);
            break;
        case E_HSV:
            IQ_REGSET_IqSetHsv(handle, isoind, cct_ind_now, mod);
            break;
        case E_GAMA_C2A_ISP:
            if (mod == E_IQ_OP_TUN)
            {
                IQ_REGSET_LOAD(handle, GAMA_C2A_ISP, GAMA_C2A_ISP_EN, g_iqGamac2aispOffset);
            }
            IQ_REGSET_INTER_GAIN(handle, mod, GAMA_C2A_ISP, GAMA_C2A_ISP_EN, g_iqGamac2aispOffset, isoind);
            IQ_SHADOW_RegSetGamac2aisp(handle, &handle->iq_sub.IQ_GAMA_C2A_ISP);
            break;
        case E_R2Y:
            if (mod == E_IQ_OP_TUN)
            {
                IQ_REGSET_LOAD(handle, R2Y, R2Y_EN, g_iqR2yOffset);
            }
            IQ_REGSET_COPY(handle, mod, R2Y);
            IQ_SHADOW_RegSetR2y(handle, &handle->iq_sub.IQ_R2Y);
            break;
        case E_XNR:
            if (mod == E_IQ_OP_TUN)
            {
                IQ_REGSET_LOAD(handle, XNR, XNR_EN, g_iqXnrOffset);
            }
            IQ_REGSET_INTER_GAIN(handle, mod, XNR, XNR_EN, g_iqXnrOffset, isoind);
            IQ_SHADOW_RegSetXnr(handle, &handle->iq_sub.IQ_XNR);
            break;
        case E_YEE:
            if (mod == E_IQ_OP_TUN)
            {
                IQ_REGSET_LOAD(handle, YEE, YEE_EN, g_iqYeeOffset);
            }
            IQ_REGSET_INTER_GAIN(handle, mod, YEE, YEE_EN, g_iqYeeOffset, isoind);
            IQ_REGSET_Yee(handle);
            IQ_SHADOW_RegSetYee(handle, &handle->iq_sub.IQ_YEE);
            break;
        case E_YEE1:
            if (mod == E_IQ_OP_TUN)
            {
                IQ_REGSET_LOAD(handle, YEE1, YEE1_EN, g_iqYee1Offset);
            }
            IQ_REGSET_INTER_GAIN(handle, mod, YEE1, YEE1_EN, g_iqYee1Offset, isoind);
            IQ_REGSET_Yee1(handle);
            IQ_SHADOW_RegSetYee1(handle, &handle->iq_sub.IQ_YEE1);
            break;
        case E_SIIR:
            if (mod == E_IQ_OP_TUN)
            {
                IQ_REGSET_LOAD(handle, SIIR, SIIR_EN, g_iqSiirOffset);
            }
            IQ_REGSET_INTER_GAIN(handle, mod, SIIR, SIIR_EN, g_iqSiirOffset, isoind);
            IQ_SHADOW_RegSetSiir(handle, &handle->iq_sub.IQ_SIIR);
            break;
        case E_PFC:
            if (mod == E_IQ_OP_TUN)
            {
                IQ_REGSET_LOAD(handle, PFC, PFC_EN, g_iqPfcOffset);
            }
            IQ_REGSET_INTER_GAIN(handle, mod, PFC, PFC_EN, g_iqPfcOffset, isoind);
            IQ_SHADOW_RegSetPfc(handle, &handle->iq_sub.IQ_PFC);
            break;
        case E_GNR:
            if (mod == E_IQ_OP_TUN)
            {
                IQ_REGSET_LOAD(handle, GNR, GNR_EN, g_iqGnrOffset);
            }
            IQ_REGSET_INTER_GAIN(handle, mod, GNR, GNR_EN, g_iqGnrOffset, isoind);
            IQ_REGSET_Gnr(handle);
            IQ_SHADOW_RegSetGnr(handle, &handle->iq_sub.IQ_GNR);
            break;
        case E_ADJUV:
            if (mod == E_IQ_OP_TUN)
            {
                IQ_REGSET_LOAD(handle, ADJUV, ADJUV_UV_BY_Y_EN, g_iqAdjuvOffset);
            }
            IQ_REGSET_INTER_GAIN(handle, mod, ADJUV, ADJUV_UV_BY_Y_EN, g_iqAdjuvOffset, isoind);
            IQ_SHADOW_RegSetAdjuv(handle, &handle->iq_sub.IQ_ADJUV);
            break;
        case E_YUVGAMA:
            if (mod == E_IQ_OP_TUN)
            {
                IQ_REGSET_LOAD(handle, YUVGAMA, YUVGAMA_EN, g_iqYuvgamaOffset);
            }
            IQ_REGSET_INTER_GAIN(handle, mod, YUVGAMA, YUVGAMA_EN, g_iqYuvgamaOffset, isoind);
            IQ_SHADOW_RegSetYuvgama(handle, &handle->iq_sub.IQ_YUVGAMA);
            break;
        case E_YCUVM10:
            if (mod == E_IQ_OP_TUN)
            {
                IQ_REGSET_LOAD(handle, YCUVM10, YC10_EN, g_iqYcuvm10Offset);
            }
            IQ_REGSET_INTER_GAIN(handle, mod, YCUVM10, YC10_EN, g_iqYcuvm10Offset, isoind);
            IQ_REGSET_Ycuvm10(handle);
            IQ_SHADOW_RegSetYcuvm10(handle, &handle->iq_sub.IQ_YCUVM10);
            break;
        case E_COLORTRANS:
            if (mod == E_IQ_OP_TUN)
            {
                IQ_REGSET_LOAD(handle, COLORTRANS, COLORTRANS_MIX_EN, g_iqColortransOffset);
            }
            IQ_REGSET_COPY(handle, mod, COLORTRANS);
            IQ_SHADOW_RegSetColortrans(handle, &handle->iq_sub.IQ_COLORTRANS);
            break;
        case E_DARK_SHADING:
            if (mod == E_IQ_OP_TUN)
            {
                IQ_REGSET_LOAD(handle, DARK_SHADING, DARK_SHADING_EN, g_iqDarkshadingOffset);
            }
            IQ_REGSET_COPY(handle, mod, DARK_SHADING);
            IQ_SHADOW_RegSetDarkshading(handle, &handle->iq_sub.IQ_DARK_SHADING);
            break;
        case E_YC_CT:
            if (mod == E_IQ_OP_TUN)
            {
                IQ_REGSET_LOAD(handle, YC_CT, YC_CT_YUV422IN_EN, g_iqYcctOffset);
            }
            IQ_REGSET_COPY(handle, mod, YC_CT);
            IQ_SHADOW_RegSetYcct(handle, &handle->iq_sub.IQ_YC_CT);
            break;
        case E_DEFOG:
            if (handle->IQAPI20.DUMMY_EX.stManual.stParaAPI.s16DummyEx1[E_DEFOG_INDEX_ENABLE] >= 0)
            {
                IQ_REGSET_IqSetDefog(handle, isoind, fogind, mod);
                break;
            }
            if (mod == E_IQ_OP_TUN)
            {
                IQ_REGSET_LOAD(handle, DEFOG, DEFOG_EN, g_iqDefogOffset);
            }
            IQ_REGSET_INTER_GAIN(handle, mod, DEFOG, DEFOG_EN, g_iqDefogOffset, isoind);
            IQ_SHADOW_RegSetDefog(handle, &handle->iq_sub.IQ_DEFOG);
            break;
        default:
            break;
    }
    return 0;
}

int IQ_REGSET_DoIQ(iq_handle_t *handle)
{
    MS_U8 isoind;

    isoind = handle->iq_info3a.iq_ind_now;
    if (handle->IqInput->nMultiLS_CaliCCMUpdate == E_MS_TRUE)
    {
        IQ_REGSET_IqSetAll(handle, E_CCM, isoind, handle->doIPMode[E_CCM]);
    }
    if (handle->IQAPI20.CTG_Flag.uGrayToColor == 1 || handle->IQAPI20.CTG_Flag.uColorToGray == 1)
    {
        IQ_REGSET_IqSetAll(handle, E_YCUVM10, isoind, handle->doIPMode[E_YCUVM10]);
    }
    if (handle->IqInput->nMode == IQ_MODE_HDR)
    {
        IQ_REGSET_IqSetAll(handle, E_HDR, isoind, handle->doIPMode[E_HDR]);
        IQ_REGSET_IqSetAll(handle, E_GAMA_16TO12, isoind, handle->doIPMode[E_GAMA_16TO12]);
    }
    return 0;
}

void IQ_REGSET_AibnrCalcPrePostGain(iq_handle_t *handle)
{
    MI_ISP_IQ_AiBnrInfoType_t *pInfo = &handle->IQAPI20.AIBNR_INFO;
    MI_ISP_IQ_DummyExType_t *pDummyEx = &handle->IQAPI20.DUMMY_EX;
    IqInput_t *pIqInput = handle->IqInput;
    INTP_LUT_IQ pregainMapping = {
        .u2NumOfPoints = 4,
        .i4Y = {0x400, 0x800, 0x1000, 0x2000},
        .i4X = {0xf000, 0x20000, 0x40000, 0x100000},
    };
    MS_S16 preGainMode;
    int i;

    IQ_UTILITY_SelectKSRangeIndex(pIqInput->nTotalGain * 100 / pIqInput->nIspGain, pInfo->s32KSCurveNode);
    preGainMode = pDummyEx->stManual.stParaAPI.s16DummyEx1[E_RESERVED_4];
    if (preGainMode < 0)
    {
        pregainMapping.u2NumOfPoints = pInfo->u8PreGainNodeNum;
        for (i = 0; i < 7; i++)
        {
            pregainMapping.i4Y[i] = pInfo->u8PreGain[i] << 10;
            pregainMapping.i4X[i] = pInfo->u32TotalGain[i] << 10;
        }
        if (pDummyEx->bLogEn == E_SS_IQ_TRUE)
        {
            CamOsPrintf("[  PreGainNode:%7u %7u %7u %7u %7u %7u %7u]\n", pregainMapping.i4Y[0], pregainMapping.i4Y[1], pregainMapping.i4Y[2], pregainMapping.i4Y[3], pregainMapping.i4Y[4], pregainMapping.i4Y[5], pregainMapping.i4Y[6]);
            CamOsPrintf("[TotalGainNode:%7u %7u %7u %7u %7u %7u %7u]\n", pregainMapping.i4X[0], pregainMapping.i4X[1], pregainMapping.i4X[2], pregainMapping.i4X[3], pregainMapping.i4X[4], pregainMapping.i4X[5], pregainMapping.i4X[6]);
        }
    }
    if (preGainMode == 0 || (preGainMode < 0 && IQ_UTILITY_InterpLutIq(pregainMapping, pIqInput->nTotalGain) <= 0x400))
    {
        handle->nPreGain = 0x400;
    }
    else
    {
        handle->nPreGain = IQ_UTILITY_InterpLutIq(pregainMapping, pIqInput->nTotalGain);
    }
    handle->nPostGain = IQ_MAX((pIqInput->nIspGain << 10) / handle->nPreGain, 0x400);
    if (pDummyEx->bLogEn != E_SS_IQ_TRUE)
    {
        return;
    }
    CamOsPrintf("[Uint8]\n");
    CamOsPrintf("Ak_fixed=%d, Ak_shift=%d\n", (u32)pInfo->s32Uint8AkFixed, (u32)pInfo->s32Uint8AkShift);
    CamOsPrintf("Bk_fixed=%d, Bk_shift=%d\n", (u32)pInfo->s32Uint8BkFixed, (u32)pInfo->s32Uint8BkShift);
    CamOsPrintf("As_fixed=%d, As_shift=%d\n", (u32)pInfo->s32Uint8AsFixed, (u32)pInfo->s32Uint8AsShift);
    CamOsPrintf("Bs_fixed=%d, Bs_shift=%d\n", (u32)pInfo->s32Uint8BsFixed, (u32)pInfo->s32Uint8BsShift);
    CamOsPrintf("[Int16]\n");
    CamOsPrintf("Ak_fixed=%d, Ak_shift=%d\n", (u32)pInfo->s32Int16AkFixed, (u32)pInfo->s32Int16AkShift);
    CamOsPrintf("Bk_fixed=%d, Bk_shift=%d\n", (u32)pInfo->s32Int16BkFixed, (u32)pInfo->s32Int16BkShift);
    CamOsPrintf("As_fixed=%d, As_shift=%d\n", (u32)pInfo->s32Int16AsFixed, (u32)pInfo->s32Int16AsShift);
    CamOsPrintf("Bs_fixed=%d, Bs_shift=%d\n", (u32)pInfo->s32Int16BsFixed, (u32)pInfo->s32Int16BsShift);
    CamOsPrintf("TotalGain=%d, IspGain=%d, PreGain=%d, PostGain=%d\n", pIqInput->nTotalGain, pIqInput->nIspGain, handle->nPreGain, handle->nPostGain);
}

int IQ_REGSET_DoIQPerFrame(iq_handle_t *handle)
{
    IqInput_t *pIqInput = handle->IqInput;
    MS_U8 isoind = handle->iq_info3a.iq_ind_now;
    IQMode_e nMode;
    MS_BOOL gainChanged;
    MS_BOOL obChanged;
    int nBV;

    if (pIqInput->nAibnrMode != 0)
    {
        IQ_REGSET_AibnrCalcPrePostGain(handle);
    }
    pIqInput = handle->IqInput;
    nMode = pIqInput->nMode;
    obChanged = pIqInput->nAibnrMode == 1 && handle->u16AIBNR_OB_OFST != pIqInput->aibnrOB;
    gainChanged = handle->nTotalGain_past != pIqInput->nTotalGain || handle->nIspGain_past != pIqInput->nIspGain || handle->nIspPreGain_past != handle->nPreGain || handle->nIspGainHDR_past != pIqInput->nIspGainHDR;
    if (obChanged || (gainChanged && (nMode == IQ_MODE_NORMAL || nMode == IQ_MODE_AIHDR)))
    {
        handle->u16AIBNR_OB_OFST = pIqInput->aibnrOB;
        IQ_SHADOW_RegSetDobc(handle, &handle->iq_sub.IQ_DOBC);
    }
    else if (gainChanged && nMode == IQ_MODE_HDR)
    {
        IQ_SHADOW_RegSetVifogoP1(handle);
    }
    if (handle->IqInput->nAibnrMode == 1 || handle->IqInput->nAibnrMode == 3)
    {
        IQ_SHADOW_RegSetObcStaPipe(handle);
    }
    if (handle->IqInput->nMode == IQ_MODE_HDR && handle->IqInput->bHdrOnlyLongMode == 0)
    {
        IQ_REGSET_IqSetAll(handle, E_HDR, isoind, handle->doIPMode[E_HDR]);
        IQ_REGSET_IqSetAll(handle, E_LOG, isoind, handle->doIPMode[E_LOG]);
    }
    if (handle->doIPStatus[E_NR3D] != handle->frameCnt && handle->frameCnt != 0)
    {
        IQ_REGSET_IqSetAll(handle, E_NR3D, isoind, handle->doIPMode[E_NR3D]);
    }
    *handle->pISPPosition = handle->IQAPI20.DUMMY_EX.bEnable == E_SS_IQ_TRUE && handle->IQAPI20.DUMMY_EX.stManual.stParaAPI.s16DummyEx3 >= 1;
    if (handle->IQAPI20.APITrigger.APICHK[E_API20_CTG] == 1)
    {
        IQ_API_SetAll(handle, E_API20_CTG, isoind);
        if (handle->doIPMode[E_YCUVM10] == E_IQ_OP_TUN)
        {
            IQ_REGSET_LOAD(handle, YCUVM10, YC10_EN, g_iqYcuvm10Offset);
        }
        IQ_REGSET_INTER_GAIN(handle, handle->doIPMode[E_YCUVM10], YCUVM10, YC10_EN, g_iqYcuvm10Offset, isoind);
        IQ_REGSET_Ycuvm10(handle);
        IQ_SHADOW_RegSetYcuvm10(handle, &handle->iq_sub.IQ_YCUVM10);
        handle->IQAPI20.APITrigger.APICHK[E_API20_CTG] = 0;
    }
    if (handle->IQAPI20.ADAPT_GMA.bEnable == E_SS_IQ_TRUE && handle->IQAPI20.GMA.bEnable == E_SS_IQ_TRUE)
    {
        IQ_API_SetAll(handle, E_API20_GMA, isoind);
        IQ_REGSET_IqSetAll(handle, E_GAMA_C2A_ISP, isoind, handle->doIPMode[E_GAMA_C2A_ISP]);
    }
    if (handle->IQAPI20.ALSC_ADJ.bEnable == E_SS_IQ_TRUE)
    {
        IQ_REGSET_IqSetAll(handle, E_ALSC, isoind, handle->doIPMode[E_ALSC]);
    }
    else
    {
        if (handle->ALSC_adj.ALSCInit == 1)
        {
            IQ_REGSET_IqSetAll(handle, E_ALSC, isoind, handle->doIPMode[E_ALSC]);
        }
        handle->ALSC_adj.ALSCInit = 0;
    }
    nBV = handle->IqInput->nBV;
    if (nBV > handle->PreBV + 10000 || nBV < handle->PreBV - 10000)
    {
        IQ_REGSET_IqSetAll(handle, E_ALSC, isoind, handle->doIPMode[E_ALSC]);
        handle->PreBV = handle->IqInput->nBV;
    }
    pIqInput = handle->IqInput;
    if (handle->uEnWBGCheckTNRReconverge == 1 && (pIqInput->nAwbRx1024 - (u32)handle->AwbStableRGain > 2 || pIqInput->nAwbGx1024 - (u32)handle->AwbStableGGain > 2 || pIqInput->nAwbBx1024 - (u32)handle->AwbStableBGain > 2))
    {
        handle->AwbStableRGain = pIqInput->nAwbRx1024;
        handle->AwbStableGGain = pIqInput->nAwbGx1024;
        handle->AwbStableBGain = pIqInput->nAwbBx1024;
        IQ_API_SetAll(handle, E_API20_WDR_LOC, isoind);
    }
    IQ_REGSET_IqSetAll(handle, E_WDRLOC, isoind, handle->doIPMode[E_WDRLOC]);
    if (handle->D3DCount != 0)
    {
        handle->D3DCount--;
    }
    if (handle->uTNRIncreaseCnt >= 0)
    {
        handle->uTNRIncreaseCnt--;
    }
    if (handle->uTNRMotLutIncreaseCnt >= 0)
    {
        handle->uTNRMotLutIncreaseCnt--;
    }
    pIqInput = handle->IqInput;
    handle->nTotalGain_past = pIqInput->nTotalGain;
    handle->nIspGain_past = pIqInput->nIspGain;
    handle->nIspGainHDR_past = pIqInput->nIspGainHDR;
    handle->nShutter_past = pIqInput->nShutter;
    handle->nIspPreGain_past = handle->nPreGain;
    return 0;
}
