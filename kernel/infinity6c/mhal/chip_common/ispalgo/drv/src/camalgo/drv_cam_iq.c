#include "../../common/ispalgo_types.h"
#include "../../../hal/infinity6c/inc/camalgo/iq_apiset.h"
#include "cam_os_wrapper.h"
#include "../../inc/camalgo/iq_utility.h"
#include "../../../hal/infinity6c/inc/camalgo/iq_struct.h"
#include "../../../../isp/common/drv_ms_isp_general.h"
#include "../../../hal/infinity6c/inc/common/dbg_id.h"
#include "../../pub/drv_ms_rwcfg.h"
#include "../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_3dnr00.h"
#include "../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_3dnr01.h"
#include "../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_3dnr02.h"
#include "../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_3dnr03.h"
#include "../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_af.h"
#include "../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_af1.h"
#include "../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_alsc.h"
#include "../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_ci.h"
#include "../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_ct_spk.h"
#include "../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_decomp.h"
#include "../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_dpc.h"
#include "../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_ee.h"
#include "../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_fbcd.h"
#include "../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_fpn.h"
#include "../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_gain0.h"
#include "../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_gain1.h"
#include "../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_hdr.h"
#include "../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_hdr1.h"
#include "../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_ldc.h"
#include "../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_log.h"
#include "../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_lsc.h"
#include "../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_mlnr0.h"
#include "../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_mlnr1.h"
#include "../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_mload.h"
#include "../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_patgen.h"
#include "../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_pxl0.h"
#include "../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_pxl1.h"
#include "../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_rgbir.h"
#include "../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_rot.h"
#include "../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_shp.h"
#include "../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_sta.h"
#include "../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_tnr.h"
#include "../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_vif.h"
#include "../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_wdr0.h"
#include "../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_wdr1.h"
#include "../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_wdr2.h"
#include "../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_xnr_pfc.h"
#include "../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_xvr.h"
#include "../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_yee00.h"
#include "../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_yee01.h"
#include "../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_yee02.h"
#include "../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_yee10.h"
#include "../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_yee11.h"
#include "../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_yee12.h"
#include "../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_yuv.h"
#include "../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp0.h"
#include "../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp1.h"
#include "../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp2.h"
#include "../../../../isp/hal/infinity6c/pub/hal_isp.h"
#include "../../../../isp/hal/infinity6c/pub/hal_isp_shadow.h"
#include "../../../../mload/hal/infinity6c/inc/hal_mload.h"
#include "../../../../isp/drv/pub/drv_isp_shadow.h"
#include "../../pub/isp_3a_if.h"
#include "../../../hal/infinity6c/pub/mi_isp_iq_datatype.h"
#include "../../../hal/infinity6c/inc/camalgo/iq_regset.h"
#include "../../inc/camalgo/drv_cam_iq.h"
#include "../../../hal/infinity6c/inc/camalgo/iq_api.h"

inline MS_S32 IQ_SetIQParaInitStatus(iq_handle_t *handle, MS_U8 Flag);
MS_S32 IQ_ResolutionCheck(iq_handle_t *handle);
int IQ_Property_Set(IqInput_t *IqInput, DBG_PROP dbg_ind, MS_U32 val);
inline int IQ_Property_Get(IqInput_t *IqInput, DBG_PROP dbg_ind, MS_U32 val);
MS_S32 IQ_ParaModeGet(iq_handle_t *handle);
MS_S32 IQ_CCM_smooth(iq_handle_t *handle, MS_U32 cctp, MS_U32 cctn);
inline int IQ_Temp_Index_Check(iq_handle_t *handle, MS_U8 *iq_para_code);
int IQ_ALSC_Index_Check(iq_handle_t *handle, IQ_AAA_INFO *iq_aaa, MSTAR_IQ *iq, MS_U8 *iq_para_code);
static void IQ_ISOIndexUpdate(iq_handle_t *handle, MS_U32 AEGain, IQ_AAA_INFO *iq_aaa);
MS_S32 IQ_ISOIndexGet(iq_handle_t *handle);
MS_S32 IQ_API20_Trigger_CHK(iq_handle_t *handle);
MS_S32 IQ_API20_IPMode_Update(iq_handle_t *handle);
int IQ_Debug_TriggerIQ(iq_handle_t *handle, MS_U8 *ip_ind);
inline int IQ_ApiReset(iq_handle_t *handle, MS_U8 ip_ind);
int IQ_Debug_ApiReset(iq_handle_t *handle);
int IQ_Debug_Check(iq_handle_t *handle, MS_U8 *ip_ind);
inline MS_S32 pIQ_IQTrigger(iq_handle_t *handle, MS_U8 mod, MS_U8 ip_ind);
MS_S32 pIQ_SetMirrorFlip(iq_handle_t *handle, char MirrorFlip);
MS_S32 pIQ_GetIQVersion(iq_handle_t *handle, MS_U32 *Vendor, MS_U32 *Major, MS_U32 *Minor);
MS_S32 pIQ_SetIQVersion(iq_handle_t *handle, MS_U32 *Vendor, MS_U32 *Major, MS_U32 *Minor);
MS_S32 pIQ_GetIQParaInitStatus(iq_handle_t *handle, MS_BOOL *Flag);
MS_S32 pIQ_SetFastMode(iq_handle_t *handle, MS_BOOL *FastMode);
MS_S32 pIQ_GetFastMode(iq_handle_t *handle, MS_BOOL *FastMode);
MS_S32 pIQ_SetParaMode(iq_handle_t *handle, IQ_PARA_MODE *ParaModInd);
MS_S32 pIQ_GetParaMode(iq_handle_t *handle, IQ_PARA_MODE *ParaModInd);
MS_S32 pIQ_GetIsoInd(iq_handle_t *handle, IQ_ISO *isoind);
inline int IQ_Set_LookUp(iq_handle_t *handle, MS_U8 ip_ind, MS_U8 isoind, MS_U8 cctind, MS_U8 mod);
int IQ_Get_LookUp(iq_handle_t *handle, MS_U8 ip_ind);
int IQ_Trigger_INIT(iq_handle_t *handle);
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
IqCfgHandle IqInit(ISP_DBGBUF_HANDLE pIqDbgBuf, IqInput_t *input_param, IqOutput_t *output_param);
MS_S32 IqRelease(IqCfgHandle pHandle);
int IspAlgoReadIqBinH(void *pIqBuf, int nIqSize);

int pIQ_Cali_OBC_Apply(iq_handle_t *handle, void *data);
int pIQ_Cali_ALSC_Apply(iq_handle_t *handle, void *data);
int pIQ_Cali_LSC_Apply(iq_handle_t *handle, void *data);
int pIQ_Cali_SDC_Apply(iq_handle_t *handle, void *data);
int pIQ_Cali_AWB_Apply(iq_handle_t *handle, void *data);
int pIQ_Cali_FPN_Apply(iq_handle_t *handle, void *data);
int pIQ_Cali_NE_Apply(iq_handle_t *handle, void *data);

inline MS_S32 IQ_SetIQParaInitStatus(iq_handle_t *handle, MS_U8 Flag)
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

int IQ_Property_Set(IqInput_t *IqInput, DBG_PROP dbg_ind, MS_U32 val)
{
    MS_S32 *ptr = (MS_S32 *)IqInput->tIQDebug;

    ptr[dbg_ind] = val;
    return 0;
}

inline int IQ_Property_Get(IqInput_t *IqInput, DBG_PROP dbg_ind, MS_U32 val)
{
    MS_S32 *ptr = (MS_S32 *)IqInput->tIQDebug;
    return ptr[dbg_ind];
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

MS_S32 IQ_CCM_smooth(iq_handle_t *handle, MS_U32 cctp, MS_U32 cctn)
{
    MS_S32 cct_diff = cctn - cctp;
    MS_S32 cct_step = ((cct_diff >> 5) >= 1000) ? 1000 : (((cct_diff >> 5) < -1000) ? -1000 : (cct_diff >> 5));
    MS_S32 cct_smo;
    int i;

    if (cctn == cctp)
        return cctn;

    cct_smo = handle->iq_info3a.cct_smo + handle->iq_info3a.cct_smooth[0];

    if (handle->iq_info3a.cct_smo == cctp)
        for (i = 0; i < 31; i++)
            handle->iq_info3a.cct_smooth[i] = cct_step;
    else
        for (i = 0; i < 31; i++)
            handle->iq_info3a.cct_smooth[i] = handle->iq_info3a.cct_smooth[i + 1];

    if (cctn < cctp) {
        if (cct_smo >= cctn) {
            if (cct_smo > cctp) {
                for (i = 0; i < 32; i++) {
                    handle->iq_info3a.cct_smooth[i] = 0;
                }
                return cctp;
            }
        } else {
            for (i = 0; i < 32; i++) {
                handle->iq_info3a.cct_smooth[i] = 0;
            }
            return cctn;
        }
    } else {
        if (cct_smo <= cctn) {
            if (cct_smo < cctp) {
                for (i = 0; i < 32; i++) {
                    handle->iq_info3a.cct_smooth[i] = 0;
                }
                return cctp;
            }
        } else {
            for (i = 0; i < 32; i++) {
                handle->iq_info3a.cct_smooth[i] = 0;
            }
            return cctn;
        }
    }

    handle->iq_info3a.cct_smooth[31] = cct_step;
    return cct_smo;
}

inline int IQ_Temp_Index_Check(iq_handle_t *handle, MS_U8 *iq_para_code)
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
        iq_aaa->cct_thr_alsc[0] = *(MS_U16 *)&handle->iq_api20.IQ_ALSC[0].data[72];
        iq_aaa->cct_thr_alsc[1] = *(MS_U16 *)&handle->iq_api20.IQ_ALSC[1].data[72];
        iq_aaa->cct_thr_alsc[2] = *(MS_U16 *)&handle->iq_api20.IQ_ALSC[2].data[72];
    } else {
        iq_aaa->cct_thr_alsc[0] = *(MS_U16 *)&iq->IQ_ALSC[0].data[72];
        iq_aaa->cct_thr_alsc[1] = *(MS_U16 *)&iq->IQ_ALSC[1].data[72];
        iq_aaa->cct_thr_alsc[2] = *(MS_U16 *)&iq->IQ_ALSC[2].data[72];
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

static void IQ_ISOIndexUpdate(iq_handle_t *handle, MS_U32 AEGain, IQ_AAA_INFO *iq_aaa)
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

MS_S32 IQ_ISOIndexGet(iq_handle_t *handle)
{
    MSTAR_IQ *iq = &handle->iq;
    IQ_AAA_INFO *iq_aaa = &handle->iq_info3a;
    MS_BOOL *doCheck = &iq_aaa->cct_doCheck;
    MS_BOOL *CheckDn = &iq_aaa->cct_CheckDn;
    MS_BOOL FastMode = iq_aaa->IQ_FastMode;
    MS_S32 diff;
    MS_U32 AEGain;
    MS_U16 i2IRIdxTH[5];
    MS_U8 iq_para_code = IQ_PA_KEEP;
    MS_S8 IRIsoIndexdiff;
    MS_S32 j;

    AEGain = handle->IqInput->nTotalGain;

    iq_aaa->AEGain_now = AEGain;
    iq_aaa->IRRef = handle->IqInput->nIrindex;

    iq_aaa->iq_ind_past1 = iq_aaa->iq_ind_now;

    if (iq_aaa->GainTbl[9] <= iq_aaa->GainTbl[0]) {
        return IQ_PA_MISS;
    }

    IQ_ISOIndexUpdate(handle, AEGain, iq_aaa);

    if ((iq->IQ_RGBIR[0].data[0] == 1) && (iq_aaa->IQ_ParaMode != IQ_PMOD_NIG)) {
        i2IRIdxTH[0] = IQ_Property_Get(handle->IqInput, DEBUG_IRIDX_THRD_0, 0);
        i2IRIdxTH[1] = IQ_Property_Get(handle->IqInput, DEBUG_IRIDX_THRD_1, 0);
        i2IRIdxTH[2] = IQ_Property_Get(handle->IqInput, DEBUG_IRIDX_THRD_2, 0);
        i2IRIdxTH[3] = IQ_Property_Get(handle->IqInput, DEBUG_IRIDX_THRD_3, 0);
        i2IRIdxTH[4] = IQ_Property_Get(handle->IqInput, DEBUG_IRIDX_THRD_4, 0);

        if (iq_aaa->IRRef <= i2IRIdxTH[0])
            iq_aaa->ir_ind_now = 0;
        else if (iq_aaa->IRRef <= i2IRIdxTH[1])
            iq_aaa->ir_ind_now = 1;
        else if (iq_aaa->IRRef <= i2IRIdxTH[2])
            iq_aaa->ir_ind_now = 2;
        else if (iq_aaa->IRRef <= i2IRIdxTH[3])
            iq_aaa->ir_ind_now = 3;
        else if (iq_aaa->IRRef <= i2IRIdxTH[4])
            iq_aaa->ir_ind_now = 4;
        else
            iq_aaa->ir_ind_now = 5;

        iq_aaa->iriso_ind_now = iq_aaa->IRISOTbl[iq_aaa->ir_ind_now][iq_aaa->iso_ind_now];

        iq_aaa->iq_ind_now = iq_aaa->iriso_ind_now;
        IRIsoIndexdiff = iq_aaa->iq_ind_now - iq_aaa->iso_ind_now;
        IRIsoIndexdiff = abs(IRIsoIndexdiff);

        iq_aaa->iq_step_now = AEGain * (((1 << IRIsoIndexdiff) < 1) ? 1 : (1 << IRIsoIndexdiff));
    } else {
        iq_aaa->iriso_ind_now = 0;
        iq_aaa->iq_ind_now = iq_aaa->iso_ind_now;
    }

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
            iq_aaa->cct_thr[j] = ((MS_U16 *)&iq->IQ_CCM[0].data[22])[j];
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
    MS_U16 LevArr[4] = {0};
    MS_U8 ret = 0;
    MS_S32 i;

    for (i = 0; i < E_API20_MAX; i++) {
        if (handle->IQAPI20.APITrigger.APICHK[i] == 1) {
            hal_IQ_API20_EnGet(handle, i, LevArr);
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
        for (j = 0; j < E_API20_MAX; j++) {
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

int IQ_Debug_TriggerIQ(iq_handle_t *handle, MS_U8 *ip_ind)
{
    MS_U8 ForceTrig;
    MS_U8 doForceTrig = 0;
    int mod = IQ_PA_MAX;

    ForceTrig = IQ_Property_Get(handle->IqInput, DEBUG_IQ_TRIGGER, 0);
    if (ForceTrig == 1) {
        mod = IQ_Property_Get(handle->IqInput, DEBUG_IQ_TRIGMOD, 0);
        *ip_ind = handle->uIQPPdo_BlkId;
        doForceTrig = 1;
    }

    handle->pIQ_IQTrigger(handle, mod, *ip_ind);
    return doForceTrig;
}

inline int IQ_ApiReset(iq_handle_t *handle, MS_U8 ip_ind)
{
    if (ip_ind < E_API20_MAX) {
        handle->uIQapi_reset = ip_ind;
        return 1;
    } else {
        handle->uIQapi_reset = 0;
        return 0;
    }
}

int IQ_Debug_ApiReset(iq_handle_t *handle)
{
    MS_U8 resetind;
    int ret;

    resetind = IQ_Property_Get(handle->IqInput, DEBUG_APIRESET, 0);
    if (resetind < E_API20_MAX) {
        ret = IQ_ApiReset(handle, resetind);
    } else {
        ret = IQ_ApiReset(handle, 0);
    }
    return ret;
}

int IQ_Debug_Check(iq_handle_t *handle, MS_U8 *ip_ind)
{
    MS_BOOL bIQParaShow;
    IQ_AAA_INFO *iq3a = &handle->iq_info3a;
    MS_U8 doSetProp;
    MS_U8 doForceTrig;

    handle->uIQDbgLev = IQ_Property_Get(handle->IqInput, DEBUG_LEVEL, 0);
    handle->uIQPPen_PROP = (handle->uIQDbgLev == 1);
    handle->uIQPPdo_BlkId_PROP = IQ_Property_Get(handle->IqInput, DEBUG_BLKID, 0);
    handle->uIQPPara_lev_PROP = IQ_Property_Get(handle->IqInput, DEBUG_PARALEV, 0);

    bIQParaShow = (handle->uIQPPen_PROP == 1) || (handle->uIQPPen_CFG == 1);

    handle->uIQPPen = bIQParaShow;
    handle->uIQPPdo_BlkId = handle->uIQPPdo_BlkId_PROP;
    handle->uIQPPara_lev = handle->uIQPPara_lev_PROP;

    handle->uIQPPShowAPI = IQ_Property_Get(handle->IqInput, DEBUG_APISHOW, 0);
    handle->uIQapi_reset = IQ_Property_Get(handle->IqInput, DEBUG_APIRESET, 0);
    handle->uTblScale = IQ_Property_Get(handle->IqInput, DEBUG_TBLSCAL, 0);

    doSetProp = IQ_Property_Get(handle->IqInput, DEBUG_SETPROPEN, 0);
    doForceTrig = iq3a->ForceTrig;
    *ip_ind = iq3a->ForceTrigId;
    if (doSetProp == 1) {
        doForceTrig = IQ_Debug_TriggerIQ(handle, ip_ind);
        IQ_Debug_ApiReset(handle);
    }
    return doForceTrig;
}

inline MS_S32 pIQ_IQTrigger(iq_handle_t *handle, MS_U8 mod, MS_U8 ip_ind)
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
    handle->orit_cur = MirrorFlip;

    handle->IspRotate_En = (handle->orit_cur > IQ_ORIT_M1F0R0) ? IQ_ON : IQ_OFF;

    handle->pIQ_IQTrigger(handle, IQ_PA_SEL, ENU_ALSC);
    handle->pIQ_IQTrigger(handle, IQ_PA_SEL, ENU_NR3D);
    handle->pIQ_IQTrigger(handle, IQ_PA_SEL, ENU_PFC);
    return 0;
}

MS_S32 pIQ_GetIQVersion(iq_handle_t *handle, MS_U32 *Vendor, MS_U32 *Major, MS_U32 *Minor)
{
    char tmp_str[6] = "0.1.4";
    char *token;
    char *delimit = ".";
    char *xml_major_ver;
    char *xml_minor_ver;

    token = tmp_str;

    strsep(&token, delimit);

    xml_major_ver = strsep(&token, delimit);
    xml_minor_ver = strsep(&token, delimit);

    *Vendor = handle->VerInfo_Vendor;
    *Major = simple_strtol(xml_major_ver, NULL, 10);
    *Minor = simple_strtol(xml_minor_ver, NULL, 10);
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

inline int IQ_Set_LookUp(iq_handle_t *handle, MS_U8 ip_ind, MS_U8 isoind, MS_U8 cctind, MS_U8 mod)
{
    hal_IQ_Set_ALL(handle, ip_ind, isoind, mod);
    return 0;
}

int IQ_Get_LookUp(iq_handle_t *handle, MS_U8 ip_ind)
{
    return -1;
}

int IQ_Trigger_INIT(iq_handle_t *handle)
{
    MS_U8 isoind = handle->iq_info3a.iq_ind_now;
    MS_U8 cctind = handle->iq_info3a.cct_ind_now;
    int i;


    hal_IQ_Set_INIT(handle);

    for (i = 0; i < ENU_BLKMAX; i++)
        IQ_Set_LookUp(handle, i, isoind, cctind, 1);
    return 0;
}

int IQ_Trigger_RUNTIME(iq_handle_t *handle)
{
    MS_U8 isoind = handle->iq_info3a.iq_ind_now;
    MS_U8 cctind = handle->iq_info3a.cct_ind_now;
    int i;

    for (i = 0; i < ENU_BLKMAX; i++) {
        if (handle->doIPTrig[i] != IQ_IP_TRIG_KEEP) {
            IQ_Set_LookUp(handle, i, isoind, cctind, handle->doIPMode[i]);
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

    for (i = 0; i < E_API20_MAX; i++) {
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

int IQ_ParamSetSwitch(iq_handle_t *handle, MS_U8 CHG_MOD, MS_U8 ip_ind)
{
    MS_U8 i;

    if (handle->uIQPPen == 1) {
    }

    switch (CHG_MOD) {
        case IQ_PA_INIT:
            for (i = 0; i < ENU_BLKMAX; i++)
                handle->doIPTrig[i] |= IQ_IP_TRIG_INIT;
            break;
        case IQ_PA_ALL:
            for (i = 0; i < handle->doALLCnt; i++)
                handle->doIPTrig[handle->doALL[i]] |= IQ_IP_TRIG_ALL;
            break;
        case IQ_PA_ISO:
            for (i = 0; i < handle->doISOCnt; i++)
                handle->doIPTrig[handle->doISO[i]] |= IQ_IP_TRIG_ISO;
            break;
        case IQ_PA_CCT:
            for (i = 0; i < handle->doCCTCnt; i++)
                handle->doIPTrig[handle->doCCT[i]] |= IQ_IP_TRIG_CCT;
            break;
        case IQ_PA_SEL:
            handle->doIPTrig[ip_ind] |= IQ_IP_TRIG_SEL;
            break;
        default:
            break;
    }

    if (CHG_MOD == IQ_PA_INIT)
        IQ_Trigger_INIT(handle);
    else if (CHG_MOD == IQ_PA_SKIP)
        ;
    else
        IQ_Trigger_RUNTIME(handle);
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
    MSTAR_IQ *iq = &handle->iq;
    MSTAR_IQ_SUB *iq_sub = &handle->iq_sub;
    MS_U8 ind;
    int i;
    int base = 128;
    int Temp1, Temp2;
    MS_U16 CstMaxTBL[5] = {0, 100, 512, 920, 1023};
    MS_U16 CstMinTBL[5] = {0, 400, 512, 640, 1023};
    MS_U16 *CstMAXI3 = handle->GAMA_BUFF.CstMAXI3;
    MS_U16 *CstMINI3 = handle->GAMA_BUFF.CstMINI3;

    memset(handle->IspRegShd->dirty, 0, sizeof(handle->IspRegShd->dirty));

    memset(handle->MloadShd->dirty, 0, sizeof(handle->MloadShd->dirty));

    memset(handle->doIP1st, 0, sizeof(handle->doIP1st));

    hal_IQ_InitTriggerMode(handle);

    handle->iq_info3a.AEGain_now = 1024;
    handle->iq_info3a.iq_ind_now = 0;
    handle->iq_info3a.iq_ind_past1 = 0;
    handle->iq_info3a.ir_ind_now = 0;
    handle->iq_info3a.iso_ind_now = 0;
    handle->iq_info3a.iriso_ind_now = 0;
    handle->iq_info3a.cct_ind_now = 1;
    handle->iq_info3a.cct_ind_alsc_pre = 1;
    handle->iq_info3a.cct_ind_alsc_now = 1;
    handle->iq_info3a.cct_pre = 5000;
    handle->iq_info3a.cct_smo = 5000;
    handle->iq_info3a.cct_now = 5000;
    handle->iq_info3a.cct_now_WB = 5000;
    handle->iq_info3a.cct_thr[0] = 2500;
    handle->iq_info3a.cct_thr[1] = 3500;
    handle->iq_info3a.cct_thr[2] = 6000;
    handle->iq_info3a.cct_newLow = 0;
    for (i = 3; i < 16; i++) handle->iq_info3a.cct_thr[i] = 0;
    for (i = 0; i < 16; i++) handle->iq_info3a.cct_indm[i] = i;
    for (i = 0; i < 32; i++) handle->iq_info3a.cct_smooth[i] = 0;
    handle->iq_info3a.cct_doCheck = 1;
    handle->iq_info3a.cct_CheckDn = 0;
    handle->iq_info3a.AEGain_past1 = 1024;
    handle->iq_info3a.IQ_OpMode = 1;
    handle->iq_info3a.IQ_FastMode = 0;
    handle->iq_info3a.ForceISO = 0;
    handle->iq_info3a.ForceISOind = 0;
    handle->iq_info3a.ForceTrig = 0;
    handle->iq_info3a.ForceTrigId = ENU_BLKMAX;
    handle->iq_info3a.IQ_ParaMode = IQ_PMOD_NOR;
    handle->iq_info3a.IQ_ApiMode = IQ_API_20;

    handle->uIQDbgLev = 0;
    handle->uIQPPShowAPI = 0;
    handle->uIQPPen = 0;
    handle->uIQPPen_CFG = 0;
    handle->uIQPPen_PROP = 0;
    handle->uIQPPdo_BlkId = ENU_BLKMAX;
    handle->uIQPPdo_BlkId_PROP = ENU_BLKMAX;
    handle->uIQPPdo_BlkId_CFG = ENU_BLKMAX;
    handle->uIQPPara_lev = 0;
    handle->uIQapi_reset = 0;
    handle->uTblScale = 16;
    handle->frameCnt = 0;
    handle->InputWidth_pre = handle->IqInput->nCropSizeW;
    handle->InputHeight_pre = handle->IqInput->nCropSizeH;
    handle->PreTotalGain = 1024;
    handle->PreShutter = 300;
    handle->PreBV = 500000;

    memset(handle->doAPIen, 0, sizeof(handle->doAPIen));
    hal_IQ_API20_InitFuncPtr(&handle->IQAPI20);

    hal_IQ_InitIPstatus(handle);

    IQ_GetParamFromCfg(handle);

    hal_IQ_API20_InitParameters(handle, &handle->IQAPI20);

    IQ_API20_IPMode_Update(handle);

    ind = handle->iq_info3a.iq_ind_now;

    iq_sub->GainTbl = iq->GainTbl0[ind];

    hal_IQ_Set_ALL(handle, ENU_ITP, 0, 1);

    handle->pIQ_IQTrigger(handle, IQ_PA_MAX, ENU_BLKMAX);

    for (i = 0; i < 256; i++) {
        if (i == 255) {
            CstMAXI3[i] = 1023;
            CstMINI3[i] = 1023;
        } else if (i == 0) {
            CstMAXI3[i] = 0;
            CstMINI3[i] = 0;
        } else {
            if (i < base) {
                Temp1 = CstMaxTBL[0] * _exp(base - i, 2) + 2 * CstMaxTBL[1] * i * (base - i) + CstMaxTBL[2] * _exp(i, 2);
                Temp2 = CstMinTBL[0] * _exp(base - i, 2) + 2 * CstMinTBL[1] * i * (base - i) + CstMinTBL[2] * _exp(i, 2);
            } else {
                Temp1 = CstMaxTBL[2] * _exp(2 * base - i, 2) + 2 * CstMaxTBL[3] * (2 * base - i) * (i - base) + CstMaxTBL[4] * _exp(i - base, 2);
                Temp2 = CstMinTBL[2] * _exp(2 * base - i, 2) + 2 * CstMinTBL[3] * (2 * base - i) * (i - base) + CstMinTBL[4] * _exp(i - base, 2);
            }

            CstMAXI3[i] = Temp1 >> 14;
            CstMINI3[i] = Temp2 >> 14;
        }
    }

    handle->uALSCTblW = 27;
    handle->uALSCTblH = 17;

    handle->VerInfo_Vendor = 0;

    hal_IQ_InitParameters(handle);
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
    handle->pIQ_API_Cali_FPN_Apply = pIQ_Cali_FPN_Apply;
    handle->pIQ_API_Cali_NE_Apply = pIQ_Cali_NE_Apply;
}

MS_S32 DoIq(IqCfgHandle pHandle, IqInput_t *input_param, IqOutput_t *output_param)
{
    iq_handle_t *handle = (iq_handle_t *)pHandle;
    MS_U8 IQEnable;
    MS_U8 APIEnable;
    MS_U8 tri_mode;
    MS_U8 doForceTrig;
    MS_U8 ip_ind = ENU_BLKMAX;

    if (handle->bCheckISPInit != IQ_ON)
        return 0;

    handle->IqInput = input_param;
    handle->IspRegShd = &output_param->tIsp;
    handle->SclRegShd = &output_param->tScl;
    handle->MloadShd = &output_param->tMload;
    handle->pColorToGrayFlag = &output_param->nColorToGrayFlag;
    handle->pGrayToColorFlag = &output_param->nGrayToColorFlag;
    handle->pISPPosition = &output_param->nISPPosition;
    handle->frameCnt = input_param->nFrameCount;
    if (input_param->nInit == 1)
        hal_IQ_InitParameters(handle);

    IQEnable = IQ_Property_Get(handle->IqInput, DEBUG_ENABLE_IQ, 0);
    if (IQEnable) {
        doForceTrig = IQ_Debug_Check(handle, &ip_ind);
        if (doForceTrig == 1) IQ_Trigger_Froce(handle);

        APIEnable = IQ_API20_Trigger_CHK(handle);
        if (APIEnable == 1) IQ_Trigger_API(handle);

        tri_mode = IQ_ISOIndexGet(handle);

        if (IQ_ResolutionCheck(handle) == 1)
            tri_mode = IQ_PA_ALL;

        if ((doForceTrig != 1) && (APIEnable != 1) && (tri_mode == IQ_PA_KEEP))
            tri_mode = IQ_PA_SKIP;

        hal_IQ_SetNeMode(handle);

        IQ_ParamSetSwitch(handle, tri_mode, ip_ind);

        hal_DoIQ(handle);

        output_param->u16HDRExpRatio = *(MS_U16 *)&handle->iq_sub.IQ_HDR.data[16];
    }
    return 0;
}

MS_S32 DoIqPerFrame(IqCfgHandle pHandle, IqInput_t *input_param, IqOutput_t *output_param)
{
    iq_handle_t *handle = (iq_handle_t *)pHandle;

    if (handle->bCheckISPInit != IQ_ON)
        return 0;

    handle->IqInput = input_param;
    handle->IspRegShd = &output_param->tIsp;
    handle->SclRegShd = &output_param->tScl;
    handle->MloadShd = &output_param->tMload;
    handle->pISPPosition = &output_param->nISPPosition;
    handle->frameCnt = input_param->nFrameCount;
    IQ_ISOIndexUpdate(handle, input_param->nTotalGain, &handle->iq_info3a);

    hal_DoIQPerFrame(handle);
    return 0;
}

IqCfgHandle IqInit(ISP_DBGBUF_HANDLE pIqDbgBuf, IqInput_t *input_param, IqOutput_t *output_param)
{
    iq_handle_t *handle = (iq_handle_t *)CamOsMemCalloc(1, sizeof(iq_handle_t));

    handle->IqInput = input_param;
    handle->IspRegShd = &output_param->tIsp;
    handle->SclRegShd = &output_param->tScl;
    handle->MloadShd = &output_param->tMload;

    handle->IqDbgBuf = pIqDbgBuf;

    handle->pMLTBL = (MS_U16 *)CamOsMemCalloc(1, 1);
    handle->pCfgdata = NULL;
    handle->bg1_boxnum = 0;
    handle->bg2_boxnum = 0;
    handle->pISPPosition = &output_param->nISPPosition;
    *handle->pISPPosition = 0;
    handle->D3DCount = 0;

    IQ_SetIQParaInitStatus(handle, IQ_OFF);
    IQ_InitFuncPtr(handle);
    IQ_InitParameters(handle);
    IQ_SetIQParaInitStatus(handle, IQ_ON);
    return handle;
}

MS_S32 IqRelease(IqCfgHandle pHandle)
{
    iq_handle_t *handle = (iq_handle_t *)pHandle;

    if (handle != NULL) {
        CamOsMemRelease(handle->pMLTBL);

        CamOsMemRelease(handle);
    }
    return 0;
}

int IspAlgoReadIqBinH(void *pIqBuf, int nIqSize)
{
    return 0;
}

