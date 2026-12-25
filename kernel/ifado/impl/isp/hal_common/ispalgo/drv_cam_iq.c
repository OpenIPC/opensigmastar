#include "../ispalgo_types.h"
#include "cam_os_wrapper.h"
#include "../iq_utility.h"
#include "../ifado/iq_apiset.h"
#include "../ifado/iq_struct.h"
#include "../../../common/hal_common/mhal_common.h"
#include "../../../sys/hal_common/mhal_cmdq.h"
#include "mi_sys_datatype.h"
#include "../drv_ms_isp_general.h"
#include "../ifado/dbg_id.h"
#include "../drv_ms_rwcfg.h"
#include "../ifado/ifado_reg_isp0.h"
#include "../ifado/ifado_reg_isp1.h"
#include "../ifado/ifado_reg_isp2.h"
#include "../ifado/ifado_reg_isp_af1.h"
#include "../ifado/ifado_reg_isp_af.h"
#include "../ifado/ifado_reg_isp_alsc.h"
#include "../ifado/ifado_reg_isp_ci.h"
#include "../ifado/ifado_reg_isp_ct_spk.h"
#include "../ifado/ifado_reg_isp_decomp.h"
#include "../ifado/ifado_reg_isp_dnr00.h"
#include "../ifado/ifado_reg_isp_dnr01.h"
#include "../ifado/ifado_reg_isp_dnr02.h"
#include "../ifado/ifado_reg_isp_dnr03.h"
#include "../ifado/ifado_reg_isp_dnr04.h"
#include "../ifado/ifado_reg_isp_dnr05.h"
#include "../ifado/ifado_reg_isp_dnr06.h"
#include "../ifado/ifado_reg_isp_dnr07.h"
#include "../ifado/ifado_reg_isp_dobc.h"
#include "../ifado/ifado_reg_isp_dpc.h"
#include "../ifado/ifado_reg_isp_ee.h"
#include "../ifado/ifado_reg_isp_fbcd.h"
#include "../ifado/ifado_reg_isp_gain1.h"
#include "../ifado/ifado_reg_isp_hdr1.h"
#include "../ifado/ifado_reg_isp_hdr.h"
#include "../ifado/ifado_reg_isp_tnr.h"
#include "../ifado/ifado_reg_isp_log.h"
#include "../ifado/ifado_reg_isp_lsc.h"
#include "../ifado/ifado_reg_isp_mlnr0.h"
#include "../ifado/ifado_reg_isp_mlnr1.h"
#include "../ifado/ifado_reg_isp_mload.h"
#include "../ifado/ifado_reg_isp_patgen.h"
#include "../ifado/ifado_reg_isp_pxl0.h"
#include "../ifado/ifado_reg_isp_pxl1.h"
#include "../ifado/ifado_reg_isp_rgbir.h"
#include "../ifado/ifado_reg_isp_rot.h"
#include "../ifado/ifado_reg_isp_shp0.h"
#include "../ifado/ifado_reg_isp_sta.h"
#include "../ifado/ifado_reg_isp_tnr_log.h"
#include "../ifado/ifado_reg_isp_wdr0.h"
#include "../ifado/ifado_reg_isp_wdr1.h"
#include "../ifado/ifado_reg_isp_wdr2.h"
#include "../ifado/ifado_reg_isp_wdr3.h"
#include "../ifado/ifado_reg_isp_wdr4.h"
#include "../ifado/ifado_reg_isp_wdr5.h"
#include "../ifado/ifado_reg_isp_wdr6.h"
#include "../ifado/ifado_reg_isp_xnr.h"
#include "../ifado/ifado_reg_isp_xvr2.h"
#include "../ifado/ifado_reg_isp_xvr.h"
#include "../ifado/ifado_reg_isp_yee0.h"
#include "../ifado/ifado_reg_isp_yee10.h"
#include "../ifado/ifado_reg_isp_yee11.h"
#include "../ifado/ifado_reg_isp_yee12.h"
#include "../ifado/ifado_reg_isp_yee1.h"
#include "../ifado/ifado_reg_isp_yee2.h"
#include "../ifado/ifado_reg_isp_yuv0.h"
#include "../ifado/hal_isp.h"
#include "../ifado/hal_isp_shadow.h"
#include "../ifado/hal_mload.h"
#include "../drv_isp_shadow.h"
#include "mi_isp_iq_datatype.h"
#include "mi_isp_ae_datatype.h"
#include "../isp_3a_if.h"
#include "../ifado/iq_regset.h"
#include "../ifado/iq_bin.h"
#include "../ifado/iq_api.h"

#define IQ_MIN(a, b)        (((a) < (b)) ? (a) : (b))
#define IQ_MINMAX(v, lo, hi) (((v) < (lo)) ? (lo) : (((v) > (hi)) ? (hi) : (v)))

MS_S32 pIQ_IQTrigger(iq_handle_t *handle, MS_U8 mod, MS_U8 ip_ind);
MS_S32 pIQ_SetMirrorFlip(iq_handle_t *handle, char MirrorFlip);
MS_S32 pIQ_SetIQVersion(iq_handle_t *handle, MS_U32 *Vendor, MS_U32 *Major, MS_U32 *Minor);
MS_S32 pIQ_GetIQParaInitStatus(iq_handle_t *handle, MS_BOOL *Flag);
MS_S32 pIQ_SetFastMode(iq_handle_t *handle, MS_BOOL *FastMode);
MS_S32 pIQ_GetFastMode(iq_handle_t *handle, MS_BOOL *FastMode);
MS_S32 pIQ_GetParaMode(iq_handle_t *handle, IQ_PARA_MODE *ParaModInd);
MS_S32 pIQ_GetIsoInd(iq_handle_t *handle, IQ_ISO *isoind);
MS_S32 pIQ_GetIQVersion(iq_handle_t *handle, MS_U32 *Vendor, MS_U32 *Major, MS_U32 *Minor);
MS_S32 IQ_SetIQParaInitStatus(iq_handle_t *handle, MS_U8 Flag);
MS_S32 IQ_ResolutionCheck(iq_handle_t *handle);
MS_S32 IQ_ParaModeGet(iq_handle_t *handle);
MS_S32 pIQ_SetParaMode(iq_handle_t *handle, IQ_PARA_MODE *ParaModInd);
int IQ_Temp_Index_Check(iq_handle_t *handle, MS_U8 *iq_para_code);
int IQ_ALSC_Index_Check(iq_handle_t *handle, IQ_AAA_INFO *iq_aaa, MSTAR_IQ *iq, MS_U8 *iq_para_code);
void IQ_ISOIndexUpdate(iq_handle_t *handle, MS_U32 AEGain, IQ_AAA_INFO *iq_aaa);
void IQ_TNR_PercentValueUpdate(iq_handle_t *handle);
MS_S32 IQ_ISOIndexGet(iq_handle_t *handle);
MS_S32 IQ_API20_Trigger_CHK(iq_handle_t *handle);
MS_S32 IQ_API20_IPMode_Update(iq_handle_t *handle);
int IQ_Set_LookUp(iq_handle_t *handle, MS_U8 ip_ind, MS_U8 isoind, MS_U8 cctind, MS_U8 mod);
static int IQ_Trigger_INIT(iq_handle_t *handle);
int IQ_Get_LookUp(iq_handle_t *handle, MS_U8 ip_ind);
int IQ_Trigger_RUNTIME(iq_handle_t *handle);
int IQ_Trigger_API(iq_handle_t *handle);
int IQ_Trigger_Froce(iq_handle_t *handle);
int IQ_ParamSetSwitch(iq_handle_t *handle, MS_U8 CHG_MOD, MS_U8 ip_ind);
int IQ_ParamGetSwitch(iq_handle_t *handle, MS_U8 CHG_MOD, MS_U8 ip_ind);
int IQ_SetParamToCfg(iq_handle_t *handle);
int IQ_GetParamFromCfg(iq_handle_t *handle);
void IQ_InitParameters(iq_handle_t *handle);
void IQ_InitFuncPtr(iq_handle_t *handle);
MS_S32 DoIq(IqCfgHandle pHandle, IqInput_t *input_param, IqOutput_t *output_param);
MS_S32 DoIqPerFrame(IqCfgHandle pHandle, IqInput_t *input_param, IqOutput_t *output_param);
IqCfgHandle IqInit(ISP_CFG_BUF_HANDLE pIqDbgBuf, IqInput_t *input_param, IqOutput_t *output_param);
MS_S32 IqRelease(IqCfgHandle pHandle);
int IspAlgoReadIqBinH(void *pIqBuf, int nIqSize);

MS_S32 pIQ_IQTrigger(iq_handle_t *handle, MS_U8 mod, MS_U8 ip_ind)
{
    int i;

    if (mod < IQ_PA_MAX) {
        handle->iq_info3a.ForceTrig = 1;
        switch (mod) {
            case IQ_PA_ALL:
                for (i = 0; i < handle->doALLCnt; i++)
                    handle->doIPForce[handle->doALL[i]] = IQ_ON;
                break;
            case IQ_PA_ISO:
                for (i = 0; i < handle->doISOCnt; i++)
                    handle->doIPForce[handle->doISO[i]] = IQ_ON;
                break;
            case IQ_PA_CCT:
                for (i = 0; i < handle->doCCTCnt; i++)
                    handle->doIPForce[handle->doCCT[i]] = IQ_ON;
                break;
            case IQ_PA_SEL:
                if (ip_ind < ENU_BLKMAX) {
                    handle->doIPForce[ip_ind] = IQ_ON;
                } else {
                }
                break;
            default:
                break;
        }
    } else if (mod == IQ_PA_MAX) {
        handle->iq_info3a.ForceTrig = 0;
        for (i = 0; i < ENU_BLKMAX; i++)
            handle->doIPForce[i] = IQ_OFF;
    } else {
    }
    return 0;
}

MS_S32 pIQ_SetMirrorFlip(iq_handle_t *handle, char MirrorFlip)
{
    handle->orit_cur = (int)MirrorFlip;
    handle->IspRotate_En = (u32)(IQ_ORIT_M1F0R0 < (u32)(int)MirrorFlip);
    (*handle->pIQ_IQTrigger)(handle, 0x04, '\f');
    (*handle->pIQ_IQTrigger)(handle, 0x04, 0x02);
    (*handle->pIQ_IQTrigger)(handle, 0x04, '\"');
    return 0;
}

MS_S32 pIQ_SetIQVersion(iq_handle_t *handle, MS_U32 *Vendor, MS_U32 *Major, MS_U32 *Minor)
{
    handle->VerInfo_Vendor = *Vendor;
    return 0;
}

MS_S32 pIQ_GetIQParaInitStatus(iq_handle_t *handle, MS_BOOL *Flag)
{
    *Flag = handle->bCheckISPInit;
    return 0;
}

MS_S32 pIQ_SetFastMode(iq_handle_t *handle, MS_BOOL *FastMode)
{
    handle->iq_info3a.IQ_FastMode = *FastMode;
    return 0;
}

MS_S32 pIQ_GetFastMode(iq_handle_t *handle, MS_BOOL *FastMode)
{
    *FastMode = handle->iq_info3a.IQ_FastMode;
    return 0;
}

MS_S32 pIQ_GetParaMode(iq_handle_t *handle, IQ_PARA_MODE *ParaModInd)
{
    *ParaModInd = handle->iq_info3a.IQ_ParaMode;
    return 0;
}

MS_S32 pIQ_GetIsoInd(iq_handle_t *handle, IQ_ISO *isoind)
{
    *isoind = handle->iq_info3a.iq_ind_now;
    return 0;
}

MS_S32 pIQ_GetIQVersion(iq_handle_t *handle, MS_U32 *Vendor, MS_U32 *Major, MS_U32 *Minor)
{
    char *szStr;
    char *szStr_00;
    MS_U32 stMSU32;
    char *pcVal;
    char cVals[10];

    memcpy(cVals, "0.1.0", 6);
    pcVal = cVals;
    CamOsStrsep(&pcVal, ".");
    szStr = CamOsStrsep(&pcVal, ".");
    szStr_00 = CamOsStrsep(&pcVal, ".");
    *Vendor = handle->VerInfo_Vendor;
    stMSU32 = CamOsStrtol(szStr, (char **)0, 0);
    *Major = stMSU32;
    stMSU32 = CamOsStrtol(szStr_00, (char **)0, 0);
    *Minor = stMSU32;
    return 0;
}

MS_S32 IQ_SetIQParaInitStatus(iq_handle_t *handle, MS_U8 Flag)
{
    handle->bCheckISPInit = Flag;
    return 0;
}

MS_S32 IQ_ResolutionCheck(iq_handle_t *handle)
{
    MS_S32 ret = 0;

    if ((handle->InputWidth_pre != handle->IqInput->nCropSizeW) ||
        (handle->InputHeight_pre != handle->IqInput->nCropSizeH)) {
        handle->InputWidth_pre = handle->IqInput->nCropSizeW;
        handle->InputHeight_pre = handle->IqInput->nCropSizeH;
        ret = 1;
    }
    return ret;
}

MS_S32 IQ_ParaModeGet(iq_handle_t *handle)
{
    if (handle->iq_info3a.IQ_ParaMode == IQ_PMOD_NIG) {
        handle->iq_info3a.GainTbl = handle->iq.GainTbl1;
    } else {
        handle->iq_info3a.GainTbl = handle->iq.GainTbl0;
    }

    handle->iq_info3a.IRISOTbl = handle->iq.IRISOTbl;
    return 0;
}

MS_S32 pIQ_SetParaMode(iq_handle_t *handle, IQ_PARA_MODE *ParaModInd)
{
    if (*ParaModInd < IQ_PMOD_MAX) {
        handle->iq_info3a.IQ_ParaMode = *ParaModInd;
    } else {
        handle->iq_info3a.IQ_ParaMode = IQ_PMOD_NOR;
    }

    IQ_ParaModeGet(handle);
    return 0;
}

int IQ_Temp_Index_Check(iq_handle_t *handle, MS_U8 *iq_para_code)
{
    MS_U8 i;

    handle->IQAPI20.TEMP_INFO.u8Temperature = handle->IqInput->nChipTemp;

    if (handle->IQAPI20.TEMP.bEnable == E_SS_IQ_TRUE) {
        if (abs(handle->IqInput->nChipTemp - handle->ChipTemp_pre) > 1) {
            *iq_para_code = IQ_PA_ALL;
            handle->ChipTemp_pre = handle->IqInput->nChipTemp;
        }

        for (i = 0; i < 16; i++) {
            if (handle->IqInput->nChipTemp <= handle->IQAPI20.TEMP.u8TemperatureLut[i]) {
                handle->ChipTemp_ind_now = i;
                break;
            }
        }

        handle->ChipTemp_ind_L = (handle->ChipTemp_ind_now == 0) ? 0 : (handle->ChipTemp_ind_now - 1);
    }
    return 0;
}

int IQ_ALSC_Index_Check(iq_handle_t *handle, IQ_AAA_INFO *iq_aaa, MSTAR_IQ *iq, MS_U8 *iq_para_code)
{
    MS_S16 diff_cct[3];
    MS_S16 alsc_debounce;

    if (handle->IQAPI20.ALSC.bEnable == E_SS_IQ_TRUE) {
        iq_aaa->cct_thr_alsc[0] = *(MS_U16 *)&handle->iq_api20.IQ_ALSC[0].data[66];
        iq_aaa->cct_thr_alsc[1] = *(MS_U16 *)&handle->iq_api20.IQ_ALSC[1].data[66];
        iq_aaa->cct_thr_alsc[2] = *(MS_U16 *)&handle->iq_api20.IQ_ALSC[2].data[66];
    } else {
        iq_aaa->cct_thr_alsc[0] = *(MS_U16 *)&iq->IQ_ALSC[0].data[66];
        iq_aaa->cct_thr_alsc[1] = *(MS_U16 *)&iq->IQ_ALSC[1].data[66];
        iq_aaa->cct_thr_alsc[2] = *(MS_U16 *)&iq->IQ_ALSC[2].data[66];
    }

    diff_cct[0] = iq_aaa->cct_thr_alsc[0] - iq_aaa->cct_now;
    diff_cct[1] = iq_aaa->cct_thr_alsc[1] - iq_aaa->cct_now;
    diff_cct[2] = iq_aaa->cct_thr_alsc[2] - iq_aaa->cct_now;
    diff_cct[0] = abs(diff_cct[0]);
    diff_cct[1] = abs(diff_cct[1]);
    diff_cct[2] = abs(diff_cct[2]);

    if (diff_cct[0] <= diff_cct[1])
        iq_aaa->cct_ind_alsc_now = 0;
    else if (diff_cct[1] <= diff_cct[2])
        iq_aaa->cct_ind_alsc_now = 1;
    else
        iq_aaa->cct_ind_alsc_now = 2;

    if (iq_aaa->cct_ind_alsc_pre > 2) {
        return -1;
    }

    if (iq_aaa->cct_ind_alsc_pre < iq_aaa->cct_ind_alsc_now) {
        alsc_debounce = (iq_aaa->cct_thr_alsc[iq_aaa->cct_ind_alsc_pre + 1] - iq_aaa->cct_thr_alsc[iq_aaa->cct_ind_alsc_pre]) * 60 / 100;
        alsc_debounce = abs(alsc_debounce);
        if ((iq_aaa->cct_now - iq_aaa->cct_thr_alsc[iq_aaa->cct_ind_alsc_pre]) > alsc_debounce) {
            iq_aaa->cct_ind_alsc_pre = iq_aaa->cct_ind_alsc_now;
            *iq_para_code = (*iq_para_code == IQ_PA_KEEP) ? IQ_PA_CCT : IQ_PA_ALL;
        } else {
            iq_aaa->cct_ind_alsc_now = iq_aaa->cct_ind_alsc_pre;
        }
    } else if (iq_aaa->cct_ind_alsc_pre > iq_aaa->cct_ind_alsc_now) {
        alsc_debounce = (iq_aaa->cct_thr_alsc[iq_aaa->cct_ind_alsc_pre] - iq_aaa->cct_thr_alsc[iq_aaa->cct_ind_alsc_pre - 1]) * 60 / 100;
        alsc_debounce = abs(alsc_debounce);
        if ((iq_aaa->cct_thr_alsc[iq_aaa->cct_ind_alsc_pre] - iq_aaa->cct_now) > alsc_debounce) {
            iq_aaa->cct_ind_alsc_pre = iq_aaa->cct_ind_alsc_now;
            *iq_para_code = (*iq_para_code == IQ_PA_KEEP) ? IQ_PA_CCT : IQ_PA_ALL;
        } else {
            iq_aaa->cct_ind_alsc_now = iq_aaa->cct_ind_alsc_pre;
        }
    }
    return 0;
}

void IQ_ISOIndexUpdate(iq_handle_t *handle, MS_U32 AEGain, IQ_AAA_INFO *iq_aaa)
{
    if (handle->iq_info3a.ForceISO == 1) {
        iq_aaa->iso_ind_now = iq_aaa->ForceISOind;
    } else {
        if (AEGain <= iq_aaa->GainTbl[0])
            iq_aaa->iso_ind_now = 0;
        else if (AEGain <= iq_aaa->GainTbl[1])
            iq_aaa->iso_ind_now = 1;
        else if (AEGain <= iq_aaa->GainTbl[2])
            iq_aaa->iso_ind_now = 2;
        else if (AEGain <= iq_aaa->GainTbl[3])
            iq_aaa->iso_ind_now = 3;
        else if (AEGain <= iq_aaa->GainTbl[4])
            iq_aaa->iso_ind_now = 4;
        else if (AEGain <= iq_aaa->GainTbl[5])
            iq_aaa->iso_ind_now = 5;
        else if (AEGain <= iq_aaa->GainTbl[6])
            iq_aaa->iso_ind_now = 6;
        else if (AEGain <= iq_aaa->GainTbl[7])
            iq_aaa->iso_ind_now = 7;
        else if (AEGain <= iq_aaa->GainTbl[8])
            iq_aaa->iso_ind_now = 8;
        else if (AEGain <= iq_aaa->GainTbl[9])
            iq_aaa->iso_ind_now = 9;
        else if (AEGain <= iq_aaa->GainTbl[10])
            iq_aaa->iso_ind_now = 10;
        else if (AEGain <= iq_aaa->GainTbl[11])
            iq_aaa->iso_ind_now = 11;
        else if (AEGain <= iq_aaa->GainTbl[12])
            iq_aaa->iso_ind_now = 12;
        else if (AEGain <= iq_aaa->GainTbl[13])
            iq_aaa->iso_ind_now = 13;
        else if (AEGain <= iq_aaa->GainTbl[14])
            iq_aaa->iso_ind_now = 14;
        else if (AEGain <= iq_aaa->GainTbl[15])
            iq_aaa->iso_ind_now = 15;
        else
            iq_aaa->iso_ind_now = 16;
    }
    iq_aaa->iq_step_now = AEGain;
    if (iq_aaa->iso_ind_now == 16)
        iq_aaa->iso_ind_now = 15;
}

void IQ_TNR_PercentValueUpdate(iq_handle_t *handle)
{
    MS_S32 stMSS32;
    MS_U32 *pVal;
    MS_U32 stMSU32;
    int s32Val;

    stMSU32 = (handle->iq_info3a).iq_ind_now;
    if (stMSU32 == 0)
    {
        s32Val = 0;
    }
    else
    {
        s32Val = stMSU32 - 1;
    }
    pVal = (handle->iq_info3a).GainTbl;
    stMSS32 = MinMaxNormalizationS32((handle->iq_info3a).iq_step_now, pVal[s32Val], pVal[stMSU32],
                                     handle->D3DPercentLUT[s32Val], handle->D3DPercentLUT[stMSU32]);
    if (stMSS32 < 0)
    {
        stMSS32 = 0;
    }
    else
    {
        pVal = (handle->iq_info3a).GainTbl;
        stMSS32 = MinMaxNormalizationS32((handle->iq_info3a).iq_step_now, pVal[s32Val], pVal[stMSU32],
                                         handle->D3DPercentLUT[s32Val], handle->D3DPercentLUT[stMSU32]);
        if (stMSS32 < 0x65)
        {
            pVal = (handle->iq_info3a).GainTbl;
            stMSS32 = MinMaxNormalizationS32((handle->iq_info3a).iq_step_now, pVal[s32Val], pVal[stMSU32],
                                             handle->D3DPercentLUT[s32Val], handle->D3DPercentLUT[stMSU32]);
        }
        else
        {
            stMSS32 = 100;
        }
    }
    handle->D3DPercentValue = stMSS32;
    return;
}

MS_S32 IQ_ISOIndexGet(iq_handle_t *handle)
{
    MSTAR_IQ *iq = &handle->iq;
    IQ_AAA_INFO *iq_aaa = &handle->iq_info3a;
    MS_BOOL *doCheck = &iq_aaa->cct_doCheck;
    MS_BOOL *CheckDn = &iq_aaa->cct_CheckDn;
    MS_BOOL FastMode = iq_aaa->IQ_FastMode;
    MS_S32 diff;
    MS_U32 AEGain;
    MS_U8 iq_para_code = IQ_PA_KEEP;
    MS_S32 j;

    AEGain = handle->IqInput->nTotalGain;

    iq_aaa->AEGain_now = AEGain;
    iq_aaa->IRRef = handle->IqInput->nIrindex;

    iq_aaa->iq_ind_past1 = iq_aaa->iq_ind_now;

    if (iq_aaa->GainTbl[9] <= iq_aaa->GainTbl[0]) {
        return IQ_PA_MISS;
    }

    IQ_ISOIndexUpdate(handle, AEGain, iq_aaa);

    IQ_TNR_PercentValueUpdate(handle);

    iq_aaa->iriso_ind_now = 0;
    iq_aaa->iq_ind_now = iq_aaa->iso_ind_now;

    if (handle->iq_interp.inter3a == 0) {
        if (iq_aaa->iq_ind_past1 != iq_aaa->iq_ind_now) {
            iq_para_code = IQ_PA_ISO;
        }
    } else {
        diff = iq_aaa->AEGain_now - iq_aaa->AEGain_past1;
        diff = abs(diff);
        diff = (diff << 10) / ((iq_aaa->AEGain_past1 < iq_aaa->AEGain_now) ? iq_aaa->AEGain_past1 : iq_aaa->AEGain_now);

        if (abs(diff) > handle->iq_interp.inter3a_step) {
            iq_para_code = IQ_PA_ISO;
            iq_aaa->AEGain_past1 = iq_aaa->AEGain_now;
        }
    }

    iq->present_ind = iq_aaa->iq_ind_now;

    if (handle->IQAPI20.CCM.bEnable == E_SS_IQ_TRUE) {
        for (j = 0; j < 16; j++)
            iq_aaa->cct_thr[j] = handle->IQAPI20.CCM.stAuto.stParaAPI[j].u16CCTthr;
        iq_aaa->cct_newLow = 0;
        *doCheck = 0;
        *CheckDn = 1;
    } else if ((*doCheck == 1) && (*CheckDn == 0)) {
        for (j = 0; j < 16; j++)
            iq_aaa->cct_thr[j] = ((MS_U16 *)&iq->IQ_CCM[0].data[27])[j];
        *doCheck = 0;
        *CheckDn = 1;
    }

    iq_aaa->cct_now = handle->IqInput->nColorTemp;
    iq_aaa->cct_now_WB = iq_aaa->cct_now;

    if (FastMode == 1) {
        iq_aaa->cct_pre = iq_aaa->cct_now;
        iq_aaa->cct_smo = iq_aaa->cct_now;
        iq_para_code = IQ_PA_ALL;
    } else {
        if (iq_aaa->cct_now != iq_aaa->cct_pre) {
            iq_aaa->cct_smo = iq_aaa->cct_now;
            if (iq_para_code == IQ_PA_ISO)
                iq_para_code = IQ_PA_ALL;
            else
                iq_para_code = IQ_PA_CCT;
        }
        iq_aaa->cct_pre = iq_aaa->cct_now;
    }

    if (*CheckDn == 1) {
        if ((iq_aaa->cct_smo > iq_aaa->cct_thr[14]) && (iq_aaa->cct_thr[14] < iq_aaa->cct_thr[15]))
            iq_aaa->cct_ind_now = 15;
        else if ((iq_aaa->cct_smo > iq_aaa->cct_thr[13]) && (iq_aaa->cct_thr[13] < iq_aaa->cct_thr[14]))
            iq_aaa->cct_ind_now = 14;
        else if ((iq_aaa->cct_smo > iq_aaa->cct_thr[12]) && (iq_aaa->cct_thr[12] < iq_aaa->cct_thr[13]))
            iq_aaa->cct_ind_now = 13;
        else if ((iq_aaa->cct_smo > iq_aaa->cct_thr[11]) && (iq_aaa->cct_thr[11] < iq_aaa->cct_thr[12]))
            iq_aaa->cct_ind_now = 12;
        else if ((iq_aaa->cct_smo > iq_aaa->cct_thr[10]) && (iq_aaa->cct_thr[10] < iq_aaa->cct_thr[11]))
            iq_aaa->cct_ind_now = 11;
        else if ((iq_aaa->cct_smo > iq_aaa->cct_thr[9]) && (iq_aaa->cct_thr[9] < iq_aaa->cct_thr[10]))
            iq_aaa->cct_ind_now = 10;
        else if ((iq_aaa->cct_smo > iq_aaa->cct_thr[8]) && (iq_aaa->cct_thr[8] < iq_aaa->cct_thr[9]))
            iq_aaa->cct_ind_now = 9;
        else if ((iq_aaa->cct_smo > iq_aaa->cct_thr[7]) && (iq_aaa->cct_thr[7] < iq_aaa->cct_thr[8]))
            iq_aaa->cct_ind_now = 8;
        else if ((iq_aaa->cct_smo > iq_aaa->cct_thr[6]) && (iq_aaa->cct_thr[6] < iq_aaa->cct_thr[7]))
            iq_aaa->cct_ind_now = 7;
        else if ((iq_aaa->cct_smo > iq_aaa->cct_thr[5]) && (iq_aaa->cct_thr[5] < iq_aaa->cct_thr[6]))
            iq_aaa->cct_ind_now = 6;
        else if ((iq_aaa->cct_smo > iq_aaa->cct_thr[4]) && (iq_aaa->cct_thr[4] < iq_aaa->cct_thr[5]))
            iq_aaa->cct_ind_now = 5;
        else if ((iq_aaa->cct_smo > iq_aaa->cct_thr[3]) && (iq_aaa->cct_thr[3] < iq_aaa->cct_thr[4]))
            iq_aaa->cct_ind_now = 4;
        else if ((iq_aaa->cct_smo > iq_aaa->cct_thr[2]) && (iq_aaa->cct_thr[2] < iq_aaa->cct_thr[3]))
            iq_aaa->cct_ind_now = 3;
        else if ((iq_aaa->cct_smo > iq_aaa->cct_thr[1]) && (iq_aaa->cct_thr[1] < iq_aaa->cct_thr[2]))
            iq_aaa->cct_ind_now = 2;
        else if ((iq_aaa->cct_smo > iq_aaa->cct_thr[0]) && (iq_aaa->cct_thr[0] < iq_aaa->cct_thr[1]))
            iq_aaa->cct_ind_now = 1;
        else
            iq_aaa->cct_ind_now = 0;

        *doCheck = 1;
        *CheckDn = 0;
    } else {
        iq_aaa->cct_ind_now = 2;
    }

    IQ_ALSC_Index_Check(handle, iq_aaa, iq, &iq_para_code);

    IQ_Temp_Index_Check(handle, &iq_para_code);
    return iq_para_code;
}

MS_S32 IQ_API20_Trigger_CHK(iq_handle_t *handle)
{
    MS_S32 ret = 0;
    MS_S32 i;

    for (i = 0; i < E_API20_KERNEL_MAX; i++) {
        if (handle->IQAPI20.APITrigger.APICHK[i] == 1) {
            ret = 1;
        }
    }
    return ret;
}

MS_S32 IQ_API20_IPMode_Update(iq_handle_t *handle)
{
    MS_U16 enArr[4] = {0};
    MS_U8 bEnable;
    MS_U8 APItrig;
    MS_S32 i, j;

    for (i = 0; i < ENU_BLKMAX; i++) {
        bEnable = 0;
        APItrig = 0;
        for (j = 0; j < E_API20_KERNEL_MAX; j++) {
            if ((handle->IP2API[i][j / 32] >> (j % 32)) & 1) {
                bEnable = bEnable | hal_IQ_API20_EnGet(handle, j, enArr) | handle->IQAPI20.BYPASS.BypassCHK[j];
                APItrig = APItrig | handle->IQAPI20.APITrigger.APICHK[j];
            }
        }
        if ((hal_IQ_API20_EnGet(handle, E_API20_EFFECT, enArr) == 1) &&
            ((i == ENU_YEE) || (i == ENU_ADJUV) || (i == ENU_YCUVM10) || (i == ENU_COLORTRANS)))
            APItrig = APItrig | handle->IQAPI20.APITrigger.APICHK[E_API20_EFFECT];
        handle->doIPMode[i] = (bEnable) ? IQ_OP_API20 : IQ_OP_RUN;
        if (APItrig)
            handle->doIPTrig[i] |= IQ_IP_TRIG_API;
    }
    return 0;
}

int IQ_Set_LookUp(iq_handle_t *handle, MS_U8 ip_ind, MS_U8 isoind, MS_U8 cctind, MS_U8 mod)
{
    hal_IQ_Set_ALL(handle, ip_ind, isoind, mod);
    return 0;
}

static int IQ_Trigger_INIT(iq_handle_t *handle)
{
    MS_U8 ip_ind;
    MS_U32 stMSU32;
    MS_U32 stMSU322;
    int s32Val;

    stMSU32 = (handle->iq_info3a).iq_ind_now;
    s32Val = 0;
    stMSU322 = (handle->iq_info3a).cct_ind_now;
    hal_IQ_Set_INIT(handle);
    do
    {
        ip_ind = (MS_U8)s32Val;
        s32Val++;
        IQ_Set_LookUp(handle, ip_ind, (MS_U8)stMSU32, (MS_U8)stMSU322, 0x01);
    } while (s32Val != 0x42);
    return 0;
}

int IQ_Get_LookUp(iq_handle_t *handle, MS_U8 ip_ind)
{
    return -1;
}

int IQ_Trigger_RUNTIME(iq_handle_t *handle)
{
    MS_U8 isoind = handle->iq_info3a.iq_ind_now;
    MS_U8 cctind = handle->iq_info3a.cct_ind_now;
    MS_U8 u8HdrIsoInd;
    MS_U32 u32Step;
    MS_U32 u32Ratio;
    MS_S32 s32Shift;
    u64 u64Step;
    u64 u64Rem;
    int i;

    for (i = 0; i < ENU_BLKMAX; i++) {
        if (handle->doIPTrig[i] != IQ_IP_TRIG_KEEP) {
            if ((i == ENU_NR3D || i == ENU_DPC || i == ENU_GE || i == ENU_RGBIR || i == ENU_SpikeNR || i == ENU_SDC) &&
                handle->IqInput->nMode == IQ_MODE_HDR && handle->uNEHdrIsoIndexEn == 1) {
                u32Step = handle->iq_info3a.iq_step_now;
                u32Ratio = handle->IqInput->nCurHDRRatio[0];
                u64Rem = 0;
                u64Step = (u64)u32Ratio * u32Step + 0x2000;
                handle->iq_info3a.iq_step_now = IQ_MINMAX((MS_U32)CamOsMathDivU64(u64Step, 0x4000, &u64Rem), 0x400, 0x3FFFFFFF);
                s32Shift = 0;
                for (u32Ratio = (u32Ratio - 1) >> 14; u32Ratio != 0; u32Ratio >>= 1) {
                    s32Shift++;
                }
                u8HdrIsoInd = IQ_MIN(isoind + s32Shift, 15);
                IQ_Set_LookUp(handle, i, u8HdrIsoInd, cctind, handle->doIPMode[i]);
                handle->iq_info3a.iq_step_now = u32Step;
            } else {
                IQ_Set_LookUp(handle, i, isoind, cctind, handle->doIPMode[i]);
            }
        }
        handle->doIPTrig[i] = IQ_IP_TRIG_KEEP;
    }
    return 0;
}

int IQ_Trigger_API(iq_handle_t *handle)
{
    MS_U8 isoind = handle->iq_info3a.iq_ind_now;
    int i;

    IQ_API20_IPMode_Update(handle);

    for (i = 0; i < E_API20_KERNEL_MAX; i++) {
        if (handle->IQAPI20.APITrigger.APICHK[i] == 1) {
            hal_IQ_API20_SET_ALL(handle, i, isoind);
        }
        handle->IQAPI20.APITrigger.APICHK[i] = 0;
    }
    return 0;
}

int IQ_Trigger_Froce(iq_handle_t *handle)
{
    int i;

    if (handle->iq_info3a.ForceTrig) {
        for (i = 0; i < ENU_BLKMAX; i++) {
            if (handle->doIPForce[i] == IQ_ON) {
                handle->doIPTrig[i] |= IQ_IP_TRIG_FROCE;
            }
        }
    }

    handle->pIQ_IQTrigger(handle, IQ_PA_MAX, ENU_BLKMAX);
    return 0;
}


int IQ_ParamGetSwitch(iq_handle_t *handle, MS_U8 CHG_MOD, MS_U8 ip_ind)
{
    return -1;
}

int IQ_SetParamToCfg(iq_handle_t *handle)
{
    return -1;
}

int IQ_GetParamFromCfg(iq_handle_t *handle)
{
    MSTAR_IQ *iq = &handle->iq;
    MSTAR_IQ_SUB *iq_sub = &handle->iq_sub;
    MS_U8 ind;

    cfg_getcfgbyenum(handle->IqDbgBuf, DBG_IQ_INFO_CHIP_VER, &iq->chip_version);
    cfg_getcfgbyenum(handle->IqDbgBuf, DBG_IQ_INFO_GAIN_TBL0, iq->GainTbl0);
    cfg_getcfgbyenum(handle->IqDbgBuf, DBG_IQ_INFO_GAIN_TBL1, iq->GainTbl1);
    cfg_getcfgbyenum(handle->IqDbgBuf, DBG_IQ_INFO_EXTEND_ISO_IND, &iq->Use_extend_iso_ind);
    cfg_getcfgbyenum(handle->IqDbgBuf, DBG_IQ_INFO_ISO_IND, &iq->present_ind);
    cfg_getcfgbyenum(handle->IqDbgBuf, DBG_IQ_INFO_IRISO_TBL, iq->IRISOTbl);

    IQ_ParaModeGet(handle);
    IQ_ISOIndexGet(handle);

    ind = handle->iq_info3a.iq_ind_now;

    iq_sub->GainTbl = handle->iq_info3a.GainTbl[ind];

    IQ_ParamSetSwitch(handle, IQ_PA_INIT, ENU_BLKMAX);

    handle->iq_info3a.IQ_OpMode = 0;
    return 0;
}

void IQ_InitParameters(iq_handle_t *handle)
{
    MS_S32 stMSS32;
    MS_S32 stMSS322;
    MS_U32 *pVal;
    MS_U32 *pVal2;
    MS_U32 stMSU32;
    MS_S32 *pVal3;
    int s32Val;
    int a;
    int a_00;
    int s32Val2;
    GAMA_C2A_API_BUFFER *pVal4;
    MS_S32 stMSS32s[17];
    MS_S32 *pVal5;

    stMSS32s[0] = 0x1e;
    stMSS32s[1] = 0x23;
    stMSS32s[2] = 0x28;
    stMSS32s[3] = 0x2d;
    stMSS32s[4] = 0x32;
    stMSS32s[5] = 0x32;
    stMSS32s[6] = 0x32;
    stMSS32s[7] = 0x32;
    stMSS32s[8] = 0x32;
    stMSS32s[9] = 0x32;
    stMSS32s[10] = 0x32;
    stMSS32s[11] = 0x32;
    stMSS32s[12] = 0x32;
    stMSS32s[13] = 0x32;
    stMSS32s[14] = 0x32;
    stMSS32s[15] = 0x32;
    CamOsMemset(handle->IspRegShd->dirty, 0, 0x3e);
    CamOsMemset(handle->MloadShd->dirty, 0, 10);
    CamOsMemset(handle->doIP1st, 0, 0x42);
    hal_IQ_InitTriggerMode(handle);
    (handle->iq_info3a).cct_ind_now = 1;
    (handle->iq_info3a).cct_ind_alsc_pre = 1;
    (handle->iq_info3a).cct_ind_alsc_now = 1;
    (handle->iq_info3a).cct_pre = 5000;
    (handle->iq_info3a).cct_smo = 5000;
    (handle->iq_info3a).cct_now = 5000;
    (handle->iq_info3a).cct_now_WB = 5000;
    (handle->iq_info3a).cct_thr[0] = 0x9c4;
    (handle->iq_info3a).cct_thr[1] = 0xdac;
    (handle->iq_info3a).cct_thr[2] = 6000;
    (handle->iq_info3a).AEGain_now = 0x400;
    (handle->iq_info3a).iq_ind_now = 0;
    (handle->iq_info3a).iq_ind_past1 = 0;
    (handle->iq_info3a).ir_ind_now = 0;
    (handle->iq_info3a).iso_ind_now = 0;
    (handle->iq_info3a).iriso_ind_now = 0;
    (handle->iq_info3a).cct_newLow = 0;
    pVal2 = (handle->iq_info3a).cct_thr + 3;
    do
    {
        pVal = pVal2 + 1;
        *pVal2 = 0;
        pVal2 = pVal;
    } while (pVal != (handle->iq_info3a).cct_thr_alsc);
    stMSU32 = 0;
    pVal2 = (handle->iq_info3a).cct_indm;
    do
    {
        *pVal2 = stMSU32;
        stMSU32++;
        pVal2++;
    } while (stMSU32 != 0x10);
    pVal3 = (handle->iq_info3a).cct_smooth;
    do
    {
        pVal5 = pVal3 + 1;
        *pVal3 = 0;
        pVal3 = pVal5;
    } while (pVal5 != (MS_S32 *)&(handle->iq_info3a).cct_doCheck);
    (handle->iq_info3a).IQ_FastMode = 0;
    (handle->iq_info3a).ForceISO = 0;
    (handle->iq_info3a).ForceISOind = 0;
    (handle->iq_info3a).ForceTrig = 0;
    (handle->iq_info3a).IQ_ParaMode = IQ_PMOD_NOR;
    (handle->iq_info3a).cct_doCheck = 0x01;
    (handle->iq_info3a).cct_CheckDn = 0;
    (handle->iq_info3a).AEGain_past1 = 0x400;
    (handle->iq_info3a).IQ_OpMode = 1;
    (handle->iq_info3a).ForceTrigId = 'B';
    (handle->iq_info3a).IQ_ApiMode = IQ_API_20;
    handle->frameCnt = 0;
    handle->InputWidth_pre = (MS_U16)handle->IqInput->nCropSizeW;
    stMSU32 = handle->IqInput->nCropSizeH;
    handle->PreTotalGain = 0x400;
    handle->PreShutter = 300;
    handle->InputHeight_pre = (MS_U16)stMSU32;
    handle->PreBV = 500000;
    handle->D3DCount = 0;
    handle->D3DCounterThr = 0x03;
    handle->uEnWBGCheckTNRReconverge = 0;
    handle->D3DPercentValue = stMSS32s[0];
    CamOsMemcpy(handle->D3DPercentLUTInit, stMSS32s, 0x40);
    CamOsMemcpy(handle->D3DPercentLUT, stMSS32s, 0x40);
    hal_IQ_API20_InitFuncPtr(&handle->IQAPI20);
    hal_IQ_InitIPstatus(handle);
    IQ_GetParamFromCfg(handle);
    hal_IQ_API20_InitParameters(handle, &handle->IQAPI20);
    IQ_API20_IPMode_Update(handle);
    a_00 = 0;
    CamOsMemcpy(&(handle->iq_sub).GainTbl,
                (handle->iq).GainTbl0 + (u8)(handle->iq_info3a).iq_ind_now, 4);
    hal_IQ_Set_ALL(handle, '1', 0, 0x01);
    (*handle->pIQ_IQTrigger)(handle, IQ_PA_MAX, ENU_BLKMAX);
    pVal4 = &handle->GAMA_BUFF;
    do
    {
        if (a_00 == 0xff)
        {
            (handle->GAMA_BUFF).CstMAXI3[0xff] = 0x3ff;
            (handle->GAMA_BUFF).CstMINI3[0xff] = 0x3ff;
        }
        else if (a_00 == 0)
        {
            (handle->GAMA_BUFF).CstMAXI3[0] = 0;
            (handle->GAMA_BUFF).CstMINI3[0] = 0;
        }
        else
        {
            if (a_00 < 0x80)
            {
                s32Val = 0x80 - a_00;
                _exp(s32Val, 2);
                stMSS32 = _exp(a_00, 2);
                s32Val2 = a_00 * s32Val * 200 + stMSS32 * 0x200;
                _exp(s32Val, 2);
                stMSS32 = _exp(a_00, 2);
                s32Val = a_00 * s32Val * 800 + stMSS32 * 0x200;
            }
            else
            {
                a = 0x100 - a_00;
                stMSS32 = _exp(a, 2);
                s32Val = a_00 + -0x80;
                stMSS322 = _exp(s32Val, 2);
                s32Val2 = a * s32Val * 0x730 + stMSS322 * 0x3ff + stMSS32 * 0x200;
                stMSS32 = _exp(a, 2);
                stMSS322 = _exp(s32Val, 2);
                s32Val = a * s32Val * 0x500 + stMSS322 * 0x3ff + stMSS32 * 0x200;
            }
            pVal4->CstMAXI3[0] = (MS_U16)(s32Val2 >> 14);
            pVal4->CstMINI3[0] = (MS_U16)(s32Val >> 14);
        }
        a_00++;
        pVal4 = (GAMA_C2A_API_BUFFER *)(pVal4->CstMAXI3 + 1);
    } while (a_00 != 0x100);
    handle->uALSCTblW = 0x1b;
    handle->uALSCTblH = 0x11;
    handle->uWDRBg1NumW = 0x10;
    handle->uWDRBg1NumH = '\t';
    handle->VerInfo_Vendor = 0;
    handle->uLogOutputMode = IQ_LOG_MODE_NORMALIZE_UPPER_RATIOBASE;
    handle->uEnLogDebugMsg = 0;
    handle->uNEHdrIsoIndexEn = 0;
    handle->u2LogOutputRatioBase = 0x10;
    cfg_getcfgbyenum(handle->IqDbgBuf, DBG_IQ_YUVGAMA_EN, &handle->bYUVGammaEnInit);
    hal_IQ_InitParameters(handle);
    return;
}

void IQ_InitFuncPtr(iq_handle_t *handle)
{
    handle->pIQ_GetIQVersion = pIQ_GetIQVersion;
    handle->pIQ_SetIQVersion = pIQ_SetIQVersion;
    handle->pIQ_GetIQParaInitStatus = pIQ_GetIQParaInitStatus;
    handle->pIQ_GetIsoInd = pIQ_GetIsoInd;
    handle->pIQ_IQTrigger = pIQ_IQTrigger;
    handle->pIQ_SetParaMode = pIQ_SetParaMode;
    handle->pIQ_GetParaMode = pIQ_GetParaMode;
    handle->pIQ_SetFastMode = pIQ_SetFastMode;
    handle->pIQ_GetFastMode = pIQ_GetFastMode;
    handle->pIQ_SetMirrorFlip = pIQ_SetMirrorFlip;
    handle->pIQ_API_Cali_OBC_Apply = pIQ_Cali_OBC_Apply;
    handle->pIQ_API_Cali_ALSC_Apply = pIQ_Cali_ALSC_Apply;
    handle->pIQ_API_Cali_LSC_Apply = pIQ_Cali_LSC_Apply;
    handle->pIQ_API_Cali_SDC_Apply = pIQ_Cali_SDC_Apply;
    handle->pIQ_API_Cali_AWB_Apply = pIQ_Cali_AWB_Apply;
    handle->pIQ_API_Cali_NE_Apply = pIQ_Cali_NE_Apply;
    handle->pIQ_API_Cali_FPN_Apply = pIQ_Cali_FPN_Apply;
    return;
}

MS_S32 DoIq(IqCfgHandle pHandle, IqInput_t *input_param, IqOutput_t *output_param)
{
    iq_handle_t *handle = (iq_handle_t *)pHandle;
    MS_U8 APIEnable;
    MS_U8 tri_mode;
    MS_U8 doForceTrig;

    if (handle->bCheckISPInit != IQ_ON)
        return 0;

    handle->IqInput = input_param;
    handle->IspRegShd = &output_param->tIsp;
    handle->SclRegShd = (DrvSclShd_t *)&output_param->tMload;
    handle->MloadShd = &output_param->tMload;
    handle->pColorToGrayFlag = &output_param->nColorToGrayFlag;
    handle->pISPPosition = &output_param->nISPPosition;
    handle->pGrayToColorFlag = &output_param->nGrayToColorFlag;
    handle->frameCnt = input_param->nFrameCount;
    if (input_param->nInit == 1)
        hal_IQ_InitParameters(handle);

    doForceTrig = handle->iq_info3a.ForceTrig;
    if (doForceTrig == 1)
        IQ_Trigger_Froce(handle);

    APIEnable = IQ_API20_Trigger_CHK(handle);
    if (APIEnable == 1 && handle->IQGroupHold == 0)
        IQ_Trigger_API(handle);

    tri_mode = IQ_ISOIndexGet(handle);
    if (IQ_ResolutionCheck(handle) == 1)
        tri_mode = IQ_PA_ALL;

    if ((doForceTrig != 1) && (APIEnable != 1) && (tri_mode == IQ_PA_KEEP))
        tri_mode = IQ_PA_SKIP;

    hal_IQ_SetNeMode(handle);
    IQ_ParamSetSwitch(handle, tri_mode, ENU_BLKMAX);
    hal_DoIQ(handle);
    return 0;
}

MS_S32 DoIqPerFrame(IqCfgHandle pHandle, IqInput_t *input_param, IqOutput_t *output_param)
{
    iq_handle_t *handle = (iq_handle_t *)pHandle;

    if (handle->bCheckISPInit != IQ_ON)
        return 0;

    handle->IqInput = input_param;
    handle->IspRegShd = &output_param->tIsp;
    handle->SclRegShd = (DrvSclShd_t *)&output_param->tMload;
    handle->MloadShd = &output_param->tMload;
    handle->pISPPosition = &output_param->nISPPosition;
    handle->frameCnt = input_param->nFrameCount;
    IQ_ISOIndexUpdate(handle, input_param->nTotalGain, &handle->iq_info3a);
    IQ_TNR_PercentValueUpdate(handle);

    hal_DoIQPerFrame(handle);
    return 0;
}

IqCfgHandle IqInit(ISP_CFG_BUF_HANDLE pIqDbgBuf, IqInput_t *input_param, IqOutput_t *output_param)
{
    iq_handle_t *handle;

    handle = CamOsMemCalloc(1, sizeof(iq_handle_t));
    if (handle == NULL)
    {
        return NULL;
    }
    handle->pCfgdata = (MS_U8 *)0;
    handle->IqInput = input_param;
    handle->IspRegShd = &output_param->tIsp;
    handle->SclRegShd = (DrvSclShd_t *)&output_param->tMload;
    handle->MloadShd = &output_param->tMload;
    handle->IqDbgBuf = pIqDbgBuf;
    output_param->nISPPosition = 0;
    handle->pISPPosition = &output_param->nISPPosition;
    IQ_SetIQParaInitStatus(handle, 0);
    IQ_InitFuncPtr(handle);
    IQ_InitParameters(handle);
    IQ_SetIQParaInitStatus(handle, 0x01);
    return handle;
}

MS_S32 IqRelease(IqCfgHandle pHandle)
{
    if (pHandle != (IqCfgHandle)0)
    {
        CamOsMemRelease(pHandle);
    }
    return 0;
}

int IspAlgoReadIqBinH(void *pIqBuf, int nIqSize)
{
    return 0;
}

int IQ_ParamSetSwitch(iq_handle_t *handle, MS_U8 CHG_MOD, MS_U8 ip_ind)
{
    MS_U8 i;

    switch (CHG_MOD)
    {
    case IQ_PA_ALL:
        for (i = 0; i < handle->doALLCnt; i++)
        {
            handle->doIPTrig[handle->doALL[i]] |= IQ_IP_TRIG_ALL;
        }
        break;
    case IQ_PA_ISO:
        for (i = 0; i < handle->doISOCnt; i++)
        {
            handle->doIPTrig[handle->doISO[i]] |= IQ_IP_TRIG_ISO;
        }
        break;
    case IQ_PA_CCT:
        for (i = 0; i < handle->doCCTCnt; i++)
        {
            handle->doIPTrig[handle->doCCT[i]] |= IQ_IP_TRIG_CCT;
        }
        break;
    case IQ_PA_SEL:
        handle->doIPTrig[ip_ind] |= IQ_IP_TRIG_SEL;
        break;
    case IQ_PA_INIT:
    {
        int n;

        for (n = 0; n < ENU_BLKMAX; n++)
        {
            handle->doIPTrig[n] |= IQ_IP_TRIG_INIT;
        }
        IQ_Trigger_INIT(handle);
        return 0;
    }
    case IQ_PA_SKIP:
        return 0;
    default:
        break;
    }
    IQ_Trigger_RUNTIME(handle);
    return 0;
}
