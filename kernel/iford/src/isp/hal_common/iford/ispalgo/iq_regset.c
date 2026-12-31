#include <linux/compiler.h>
#include <linux/string.h>
#include "../../ispalgo_types.h"
#include "cam_os_wrapper.h"
#include "../../iq_utility.h"
#include "../iq_apiset.h"
#include "../iq_struct.h"
#include "mhal_common.h"
#include "../../drv_ms_isp_general.h"
#include "../dbg_id.h"
#include "../../drv_ms_rwcfg.h"
#include "../iford_reg_isp0.h"
#include "../iford_reg_isp1.h"
#include "../iford_reg_isp2.h"
#include "../iford_reg_isp_af1.h"
#include "../iford_reg_isp_af.h"
#include "../iford_reg_isp_alsc.h"
#include "../iford_reg_isp_ci.h"
#include "../iford_reg_isp_ct_spk.h"
#include "../iford_reg_isp_decomp.h"
#include "../iford_reg_isp_dnr00.h"
#include "../iford_reg_isp_dnr01.h"
#include "../iford_reg_isp_dnr02.h"
#include "../iford_reg_isp_dnr03.h"
#include "../iford_reg_isp_dnr04.h"
#include "../iford_reg_isp_dnr05.h"
#include "../iford_reg_isp_dnr06.h"
#include "../iford_reg_isp_dnr07.h"
#include "../iford_reg_isp_dobc.h"
#include "../iford_reg_isp_dpc.h"
#include "../iford_reg_isp_ee.h"
#include "../iford_reg_isp_fbcd.h"
#include "../iford_reg_isp_gain1.h"
#include "../iford_reg_isp_hdr1.h"
#include "../iford_reg_isp_hdr.h"
#include "../iford_reg_isp_tnr.h"
#include "../iford_reg_isp_log.h"
#include "../iford_reg_isp_lsc.h"
#include "../iford_reg_isp_mlnr0.h"
#include "../iford_reg_isp_mlnr1.h"
#include "../iford_reg_isp_mload.h"
#include "../iford_reg_isp_patgen.h"
#include "../iford_reg_isp_pxl0.h"
#include "../iford_reg_isp_pxl1.h"
#include "../iford_reg_isp_rgbir.h"
#include "../iford_reg_isp_rot.h"
#include "../iford_reg_isp_shp0.h"
#include "../iford_reg_isp_sta.h"
#include "../iford_reg_isp_tnr_log.h"
#include "../iford_reg_isp_wdr0.h"
#include "../iford_reg_isp_wdr1.h"
#include "../iford_reg_isp_wdr2.h"
#include "../iford_reg_isp_wdr3.h"
#include "../iford_reg_isp_wdr4.h"
#include "../iford_reg_isp_wdr5.h"
#include "../iford_reg_isp_wdr6.h"
#include "../iford_reg_isp_xnr.h"
#include "../iford_reg_isp_xvr2.h"
#include "../iford_reg_isp_xvr.h"
#include "../iford_reg_isp_yee0.h"
#include "../iford_reg_isp_yee10.h"
#include "../iford_reg_isp_yee11.h"
#include "../iford_reg_isp_yee12.h"
#include "../iford_reg_isp_yee1.h"
#include "../iford_reg_isp_yee2.h"
#include "../iford_reg_isp_yuv0.h"
#include "../hal_isp.h"
#include "../hal_isp_shadow.h"
#include "../hal_mload.h"
#include "../../drv_isp_shadow.h"
#include "mi_isp_iq_datatype.h"
#include "../../isp_3a_if.h"
#include "../iq_regset.h"
#include "../iq_shadow.h"
#include "../iq_api.h"
#include "../../drv_isp.h"

void IQ_Get_cfgdata(ISP_CFG_BUF_HANDLE iq_dbg, int tag, MS_U8 *src, void *dst, int offset);
int IQ_DoEffect(iq_handle_t *handle, IQ_BLK_ENUM id);
MS_U32 IQ_DOINTER_TEMP(iq_handle_t *handle, MS_U32 AutoValL, MS_U32 AutoValR, MS_U32 ManualVal, MS_U32 DefaultValue);

#define IQ_IDX(BLK, TAG) ((TAG) - DBG_IQ_##BLK##_START - 1)
#define IQ_NUM(BLK)      (DBG_IQ_##BLK##_END - DBG_IQ_##BLK##_START - 1)
#define IQ_PTR(cfg, BLK, TAG) ((cfg).data + iq_##BLK##_offset[IQ_IDX(BLK, TAG)])
#define IQ_U8(cfg, BLK, TAG)  ((MS_U8 *)IQ_PTR(cfg, BLK, TAG))
#define IQ_U16(cfg, BLK, TAG) ((MS_U16 *)IQ_PTR(cfg, BLK, TAG))
#define IQ_U32(cfg, BLK, TAG) ((MS_U32 *)IQ_PTR(cfg, BLK, TAG))
#define IQ_ITP(handle, BLK)   IQ_U8((handle)->iq_interp.interEn, ITP, DBG_IQ_ITP_##BLK)

#define IQ_MIN(a, b)      (((a) < (b)) ? (a) : (b))
#define IQ_MAX(a, b)      (((a) > (b)) ? (a) : (b))
#define IQ_CLIP(x, lo, hi) (((x) < (lo)) ? (lo) : (((x) > (hi)) ? (hi) : (x)))

#define IQ_TEMP_RATIO(handle, field, def)                                                   \
    IQ_DOINTER_TEMP(handle,                                                                 \
                    (handle)->IQAPI20.TEMP.stAuto.stParaAPI[(handle)->ChipTemp_ind_L].field,   \
                    (handle)->IQAPI20.TEMP.stAuto.stParaAPI[(handle)->ChipTemp_ind_now].field, \
                    (handle)->IQAPI20.TEMP.stManual.stParaAPI.field, def)

#define IQ_CHECK_ITP(BLK)                                                                   \
    {                                                                                       \
        int i;                                                                              \
        MS_U8 IP_size;                                                                      \
        iq_cfg_info info;                                                                   \
        MS_U8 *doInter;                                                                     \
                                                                                            \
        cfg_getcfg_info_byenum(handle->IqDbgBuf, DBG_IQ_ITP_##BLK, NULL, &info);            \
        IP_size = IQ_NUM(BLK);                                                              \
        for (i = DBG_IQ_##BLK##_START; i <= DBG_IQ_##BLK##_END; i++)                        \
            handle->doIPInterp[i] = IQ_OFF;                                                 \
        doInter = IQ_ITP(handle, BLK);                                                      \
        if (doInter[0] == 1) {                                                              \
            for (i = 0; i < IP_size; i++)                                                   \
                handle->doIPInterp[DBG_IQ_##BLK##_START + 1 + i] = doInter[i + 1];          \
        }                                                                                   \
    }

#define IQ_SET_PARSE(BLK, mod)                                                              \
    {                                                                                       \
        if (mod == IQ_OP_TUN) {                                                             \
            int tag;                                                                        \
                                                                                            \
            for (tag = DBG_IQ_##BLK##_START + 1; tag < DBG_IQ_##BLK##_END; tag++)           \
                IQ_Get_cfgdata(handle->IqDbgBuf, tag, handle->pCfgdata,                     \
                               handle->iq.IQ_##BLK[0].data + iq_##BLK##_offset[IQ_IDX(BLK, tag)],\
                               sizeof(IQ_##BLK##_CFG));                                     \
            IQ_CHECK_ITP(BLK)                                                               \
        }                                                                                   \
    }

#define IQ_SET_APPLY(BLK)                                                                   \
    {                                                                                       \
        IQ_DoEffect(handle, ENU_##BLK);                                                     \
        IQ_Patch_##BLK(handle);                                                             \
        IspRegSet##BLK(handle, &handle->iq_sub.IQ_##BLK);                                   \
    }

#define IQ_SET_PARA_ONE(BLK, mod)                                                           \
    {                                                                                       \
        IQ_SET_PARSE(BLK, mod)                                                              \
        if (mod == IQ_OP_API20)                                                             \
            handle->iq_sub.IQ_##BLK = handle->iq_api20.IQ_##BLK[0];                         \
        else                                                                                \
            handle->iq_sub.IQ_##BLK = handle->iq.IQ_##BLK[0];                               \
        IQ_SET_APPLY(BLK)                                                                   \
    }

#define IQ_SET_PARA_ISO(BLK, isoind, mod)                                                   \
    {                                                                                       \
        iq_cfg_info info;                                                                   \
        int ItemS = DBG_IQ_##BLK##_START + 1;                                               \
        int ItemNo = IQ_NUM(BLK);                                                           \
        int indL = (isoind == 0) ? 0 : isoind - 1;                                          \
        int type;                                                                           \
        int j;                                                                              \
        int k;                                                                              \
        MS_U32 offset;                                                                      \
        MS_U32 gL;                                                                          \
        MS_U32 g;                                                                           \
        MS_U32 gR;                                                                          \
        MS_U8 *pDataL;                                                                      \
        MS_U8 *pDataR;                                                                      \
        MS_U8 *pData = handle->iq_sub.IQ_##BLK.data;                                        \
                                                                                            \
        IQ_SET_PARSE(BLK, mod)                                                              \
        gL = handle->iq_info3a.GainTbl[indL];                                               \
        g = handle->iq_info3a.iq_step_now;                                                  \
        gR = handle->iq_info3a.GainTbl[isoind];                                             \
        if (mod == IQ_OP_API20) {                                                           \
            pDataL = handle->iq_api20.IQ_##BLK[indL].data;                                  \
            pDataR = handle->iq_api20.IQ_##BLK[isoind].data;                                \
        } else {                                                                            \
            pDataL = handle->iq.IQ_##BLK[indL].data;                                        \
            pDataR = handle->iq.IQ_##BLK[isoind].data;                                      \
        }                                                                                   \
        for (k = 0; k < ItemNo; k++) {                                                      \
            cfg_getcfg_info_byenum(handle->IqDbgBuf, ItemS + k, NULL, &info);               \
            for (j = 0; j < info.col; j++) {                                                \
                type = IQ_PARAMETER_TYPE(info.type);                                        \
                offset = type * j + iq_##BLK##_offset[k];                                   \
                IQ_INTER_ITEM(pData, handle->doIPInterp[ItemS + k], g, gL, gR, pDataL, pDataR)\
            }                                                                               \
        }                                                                                   \
        IQ_SET_APPLY(BLK)                                                                   \
    }

#define IQ_SET_PARA_CCT(BLK, mod)                                                           \
    {                                                                                       \
        IQ_SET_PARSE(BLK, mod)                                                              \
        if (IQ_ITP(handle, BLK)[0] == 1) {                                                  \
            iq_cfg_info info;                                                               \
            int ItemS = DBG_IQ_##BLK##_START + 1;                                           \
            int ItemNo = IQ_NUM(BLK);                                                       \
            int type;                                                                       \
            int j;                                                                          \
            int k;                                                                          \
            MS_U32 offset;                                                                  \
            int indL;                                                                       \
            MS_U32 gL;                                                                      \
            MS_U32 g;                                                                       \
            MS_U32 gR;                                                                      \
            MS_U8 *pDataL;                                                                  \
            MS_U8 *pDataR;                                                                  \
            MS_U8 *pData = handle->iq_sub.IQ_##BLK.data;                                    \
            MS_U8 cctind;                                                                   \
            MS_U32 cct_alsc = handle->iq_info3a.cct_now;                                    \
                                                                                            \
            if (cct_alsc <= handle->iq_info3a.cct_thr_alsc[0])                              \
                cctind = 0;                                                                 \
            else if (cct_alsc <= handle->iq_info3a.cct_thr_alsc[1])                         \
                cctind = 1;                                                                 \
            else                                                                            \
                cctind = 2;                                                                 \
            indL = (cctind == 0) ? 0 : cctind - 1;                                          \
            gL = handle->iq_info3a.cct_thr_alsc[indL];                                      \
            g = cct_alsc;                                                                   \
            gR = handle->iq_info3a.cct_thr_alsc[cctind];                                    \
            if (mod == IQ_OP_API20) {                                                       \
                pDataL = handle->iq_api20.IQ_##BLK[indL].data;                              \
                pDataR = handle->iq_api20.IQ_##BLK[cctind].data;                            \
            } else {                                                                        \
                pDataL = handle->iq.IQ_##BLK[indL].data;                                    \
                pDataR = handle->iq.IQ_##BLK[cctind].data;                                  \
            }                                                                               \
            for (k = 0; k < ItemNo; k++) {                                                  \
                cfg_getcfg_info_byenum(handle->IqDbgBuf, ItemS + k, NULL, &info);           \
                for (j = 0; j < info.col; j++) {                                            \
                    type = IQ_PARAMETER_TYPE(info.type);                                    \
                    offset = type * j + iq_##BLK##_offset[k];                               \
                    IQ_INTER_ITEM(pData, handle->doIPInterp[ItemS + k], g, gL, gR, pDataL, pDataR) \
                }                                                                           \
            }                                                                               \
        } else if (mod == IQ_OP_API20) {                                                    \
            handle->iq_sub.IQ_##BLK = handle->iq_api20.IQ_##BLK[handle->iq_info3a.cct_ind_alsc_now]; \
        } else {                                                                            \
            handle->iq_sub.IQ_##BLK = handle->iq.IQ_##BLK[handle->iq_info3a.cct_ind_alsc_now]; \
        }                                                                                   \
        IQ_SET_APPLY(BLK)                                                                   \
    }

#define IQ_INTER_ITEM(pData, en, g, gL, gR, pDataL, pDataR)                                 \
    if (type == 4)                                                                          \
        *(MS_U32 *)(pData + offset) = IQ_para_inter(0, en, g, gL, gR,                       \
                                                    *(MS_U32 *)(pDataL + offset),           \
                                                    *(MS_U32 *)(pDataR + offset));          \
    else if (type == 2)                                                                     \
        *(MS_U16 *)(pData + offset) = IQ_para_inter(0, en, g, gL, gR,                       \
                                                    *(MS_U16 *)(pDataL + offset),           \
                                                    *(MS_U16 *)(pDataR + offset));          \
    else                                                                                    \
        *(MS_U8 *)(pData + offset) = IQ_para_inter(0, en, g, gL, gR,                        \
                                                   *(MS_U8 *)(pDataL + offset),             \
                                                   *(MS_U8 *)(pDataR + offset));

#define IQ_IP_BYPASS(BLK)                                                                   \
    IspRegSet##BLK(handle, &handle->iq_sub.IQ_##BLK);                                       \
    handle->doIPEn[ENU_##BLK] = IQ_OFF;

int IQ_Get_cfgcnt(int tag);
void IQ_Get_cfgdata(ISP_CFG_BUF_HANDLE iq_dbg, int tag, MS_U8 *src, void *dst, int offset);
int IQ_CFG_Print(iq_handle_t *handle, MS_U8 isoind, MS_U8 mode);
int IQ_DoEffect(iq_handle_t *handle, IQ_BLK_ENUM id);
MS_U32 IQ_DOINTER_TEMP(iq_handle_t *handle, MS_U32 AutoValL, MS_U32 AutoValR, MS_U32 ManualVal, MS_U32 DefaultValue);
MS_U32 IQ_CCM_inter(MS_U32 showMSG, MS_U32 doInter, MS_U32 xin, MS_U32 xinL, MS_U32 xinR, MS_U32 yinL, MS_U32 yinR);
MS_BOOL IQ_CCM_multiplier(u16 *CcmL, u16 *CcmR, u16 *CcmOut);
int IQ_CCM_SaturctionCalc(IQ_CCM_CFG *ccm, MS_U16 *sat, MS_BOOL doCT);
int IQ_PARSE_CCM(iq_handle_t *handle, MS_U8 mode);
int IQ_INTERPA_CCM(iq_handle_t *handle, INTERPA_CCM_t *pInter, MS_U8 isoind, MS_U8 cctind, MS_U8 mode);
int IQ_DOINTER_CCM(iq_handle_t *handle, INTERPA_CCM_t *pInter, MS_U8 *doInter, IQ_CCM_CFG *para, ISP_CFG_BUF_HANDLE iq_dbg);
int IQ_SET_CCM(iq_handle_t *handle, MS_U8 isoind, MS_U8 cctind, MS_U8 mode);
int IQ_INTERPA_HSV(iq_handle_t *handle, INTERPA_HSV_t *pInter, MS_U8 isoind, MS_U8 cctind, MS_U8 mode);
int IQ_DOINTER_HSV(iq_handle_t *handle, INTERPA_HSV_t *pInter, MS_U8 *doInter, IQ_HSV_CFG *para, ISP_CFG_BUF_HANDLE iq_dbg);
int IQ_HSV_Update_Iqsub_ByIso(iq_handle_t *handle, INTERPA_HSV_t *pInter, MS_U8 isoind, MS_U8 cctind);
int IQ_SET_HSV(iq_handle_t *handle, MS_U8 isoind, MS_U8 cctind, MS_U8 mode);
int IQ_SET_INIT(iq_handle_t *handle, MS_U8 mode);
int IQ_PARSE_ITP(iq_handle_t *handle, MS_U8 mode);
int IQ_SET_ITP(iq_handle_t *handle, MS_U8 mode);
int IQ_Patch_DECOMP(iq_handle_t *handle);
int IQ_Patch_BNR(iq_handle_t *handle);
int IQ_Patch_NR3D_calc_noise_profile(iq_handle_t *handle, int id);
void IQ_Patch_NR3D_calc_motion_th_gain(iq_handle_t *handle, int id, int isoind);
int IQ_Patch_NR3D(iq_handle_t *handle);
int IQ_Patch_NR3D_P1(iq_handle_t *handle);
int IQ_Patch_FPN(iq_handle_t *handle);
int IQ_Patch_FPN_P1(iq_handle_t *handle);
int IQ_Patch_DOBC(iq_handle_t *handle);
int IQ_Patch_OBC_P1(iq_handle_t *handle);
int IQ_Patch_OBC_P2(iq_handle_t *handle);
int IQ_Patch_GAMA_16to16_ISP(iq_handle_t *handle);
int IQ_Patch_GAMA_C2C_P1_ISP(iq_handle_t *handle);
int IQ_Patch_LSC(iq_handle_t *handle);
int IQ_Patch_LSC_P1(iq_handle_t *handle);
int IQ_Patch_ALSC(iq_handle_t *handle);
int IQ_Patch_ALSC_P1(iq_handle_t *handle);
int IQ_Patch_HDR(iq_handle_t *handle);
int IQ_Patch_GAMA_16to12(iq_handle_t *handle);
int IQ_Patch_DPC(iq_handle_t *handle);
int IQ_Patch_GE(iq_handle_t *handle);
int IQ_Patch_ANTICT(iq_handle_t *handle);
int IQ_Patch_RGBIR(iq_handle_t *handle);
int IQ_Patch_GAMA_12to16(iq_handle_t *handle);
int IQ_Patch_LOG(iq_handle_t *handle);
int IQ_Patch_WDRLOC_calc_defog_FixedCurve(iq_handle_t *handle);
int IQ_Patch_WDRLOC_calc_defog(iq_handle_t *handle);
int IQ_Patch_WDRLOC_calc_nr_th_gain(iq_handle_t *handle);
int IQ_Patch_WDRCurveAlignHDRtoLDR(iq_handle_t *handle);
int IQ_Patch_WDRCurveAlignLDRtoHDR(iq_handle_t *handle);
int IQ_Patch_WDRLOC(iq_handle_t *handle);
int IQ_Patch_SpikeNR(iq_handle_t *handle);
int IQ_Patch_SDC(iq_handle_t *handle);
int IQ_Patch_DM(iq_handle_t *handle);
int IQ_Patch_GAMA_C2A_ISP(iq_handle_t *handle);
int IQ_Patch_R2Y(iq_handle_t *handle);
int IQ_Patch_YC_CT(iq_handle_t *handle);
int IQ_Patch_DARK_SHADING(iq_handle_t *handle);
int IQ_Patch_DEFOG(iq_handle_t *handle);
int IQ_Patch_NLM(iq_handle_t *handle);
int IQ_Patch_XNR(iq_handle_t *handle);
int IQ_Patch_ROI(iq_handle_t *handle);
int IQ_Patch_YEE(iq_handle_t *handle);
int IQ_Patch_YEE1(iq_handle_t *handle);
int IQ_Patch_SIIR(iq_handle_t *handle);
int IQ_Patch_ACLUT(iq_handle_t *handle);
int IQ_Patch_PFC(iq_handle_t *handle);
int IQ_Patch_GNR(iq_handle_t *handle);
int IQ_Patch_UVM(iq_handle_t *handle);
int IQ_Patch_WDRGBL(iq_handle_t *handle);
int IQ_Patch_LCE(iq_handle_t *handle);
int IQ_Patch_DLC(iq_handle_t *handle);
int IQ_Patch_UVC(iq_handle_t *handle);
int IQ_Patch_IXC(iq_handle_t *handle);
int IQ_Patch_FCC(iq_handle_t *handle);
int IQ_Patch_ACK(iq_handle_t *handle);
int IQ_Patch_ADJUV(iq_handle_t *handle);
int IQ_Patch_MXNR(iq_handle_t *handle);
int IQ_Patch_YUVGAMA(iq_handle_t *handle);
int IQ_Patch_YCUVM10(iq_handle_t *handle);
int IQ_Patch_COLORTRANS(iq_handle_t *handle);
int IQ_IP_Bypass_ALL(iq_handle_t *handle, MS_U8 IQ_Debug_Print_Flag, MS_U8 ENU_ID);
int IQ_Yuv2Bayer_Init(iq_handle_t *handle);
int IQ_Yuv_Init(iq_handle_t *handle);
int hal_IQ_InitTriggerMode(iq_handle_t *handle);
int hal_IQ_InitIPstatus(iq_handle_t *handle);
int hal_IQ_SetNeMode(iq_handle_t *handle);
int hal_IQ_InitParameters(iq_handle_t *handle);
int hal_IQ_Set_INIT(iq_handle_t *handle);
int hal_IQ_Set_ALL(iq_handle_t *handle, MS_U8 ip_ind, MS_U8 isoind, MS_U8 mod);
int hal_DoIQ(iq_handle_t *handle);
int hal_DoIQPerFrame(iq_handle_t *handle);
int IQ_Patch_StitchFIRVert(iq_handle_t *handle);

int hal_DoIqStitchLPF(iq_handle_t *handle)
{
    return 0;
}

int IQ_Get_cfgcnt(int tag)
{
    int iVar1;

    if (((((0x5a < tag - 0x10bU) && (0x3c < tag - 0x168U)) && (4 < tag - 0x289U)) && ((2 < tag - 0x3dcU && (10 < tag - 0x520U)))) && ((0x1e < tag - 0x53fU && (2 < tag - 1U))))
    {
        if ((tag - 0x20eU < 0xb) || (tag - 0x21bU < 0x10))
            return 3;
        if (9 < tag - 0x4f5U)
        {
            if (tag - 0x52dU < 0x10)
            {
                iVar1 = 1;
            }
            else
                iVar1 = 0x10;
            return iVar1;
        }
    }
    return 1;
}

void IQ_Get_cfgdata(ISP_CFG_BUF_HANDLE iq_dbg, int tag, MS_U8 *src, void *dst, int offset)
{
    int i;
    int cnt;
    iq_cfg_info info;

    cfg_getcfg_info_byenum(iq_dbg, tag, src, &info);
    cfg_getcfgbyenum_ptr(iq_dbg, tag, (void **)&src);
    cnt = IQ_Get_cfgcnt(tag);
    switch (info.type) {
    case 0:
    case 1:
        for (i = 0; i < cnt; i++) {
            *(MS_U8 *)dst = *src;
            dst = (MS_U8 *)dst + offset;
        }
        break;
    case 2:
    case 3:
        for (i = 0; i < cnt; i++) {
            *(MS_U16 *)dst = *(MS_U16 *)src;
            dst = (MS_U8 *)dst + offset;
        }
        break;
    case 4:
    case 5:
        for (i = 0; i < cnt; i++) {
            *(MS_U32 *)dst = *(MS_U32 *)src;
            dst = (MS_U8 *)dst + offset;
        }
        break;
    case 8:
    case 9:
        for (i = 0; i < cnt; i++) {
            CamOsMemcpy(dst, src, info.col);
            dst = (MS_U8 *)dst + offset;
        }
        break;
    case 10:
    case 11:
        for (i = 0; i < cnt; i++) {
            CamOsMemcpy(dst, src, info.col * 2);
            dst = (MS_U8 *)dst + offset;
        }
        break;
    case 12:
    case 13:
        for (i = 0; i < cnt; i++) {
            CamOsMemcpy(dst, src, info.col * 4);
            dst = (MS_U8 *)dst + offset;
        }
        break;
    case 15:
    case 16:
        for (i = 0; i < cnt; i++) {
            CamOsMemcpy(dst, src + info.col * i, info.col);
            dst = (MS_U8 *)dst + offset;
        }
        break;
    case 17:
    case 18:
        for (i = 0; i < cnt; i++) {
            CamOsMemcpy(dst, src + info.col * 2 * i, info.col * 2);
            dst = (MS_U8 *)dst + offset;
        }
        break;
    case 19:
    case 20:
        for (i = 0; i < cnt; i++) {
            CamOsMemcpy(dst, src + info.col * 4 * i, info.col * 4);
            dst = (MS_U8 *)dst + offset;
        }
        break;
    default:
        break;
    }
}

int IQ_CFG_Print(iq_handle_t *handle, MS_U8 isoind, MS_U8 mode)
/* PARAMS inline int IQ_CFG_Print(iq_handle_t *handle, MS_U8 blkid, MS_U8 isoind, MS_U8 paralev, MS_U8 mode) */
{
    return 0;
}

int IQ_DoEffect(iq_handle_t *handle, IQ_BLK_ENUM id)
{
    return 0;
}

MS_U32 IQ_DOINTER_TEMP(iq_handle_t *handle, MS_U32 AutoValL, MS_U32 AutoValR, MS_U32 ManualVal, MS_U32 DefaultValue)
{
    MS_U32 ret;

    if (handle->IQAPI20.TEMP.bEnable == E_SS_IQ_TRUE) {
        if (handle->IQAPI20.TEMP.enOpType == E_SS_IQ_OP_TYP_AUTO)
            ret = IQ_para_inter(0, 1, handle->IqInput->nChipTemp << 24,
                                handle->IQAPI20.TEMP.u8TemperatureLut[handle->ChipTemp_ind_L] << 24,
                                handle->IQAPI20.TEMP.u8TemperatureLut[handle->ChipTemp_ind_now] << 24,
                                AutoValL, AutoValR);
        else
            ret = ManualVal;
    } else {
        ret = DefaultValue;
    }
    return ret;
}

MS_U32 IQ_CCM_inter(MS_U32 showMSG, MS_U32 doInter, MS_U32 xin, MS_U32 xinL, MS_U32 xinR, MS_U32 yinL, MS_U32 yinR)
{
    int iVar1;
    MS_U32 MVar2;
    MS_U32 MVar3;
    MS_U32 MVar4;

    MVar4 = yinR;
    if (0x1000 < yinR)
        MVar4 = yinR - 0x2000;
    MVar3 = yinL;
    if (0x1000 < yinL)
        MVar3 = yinL - 0x2000;
    MVar2 = yinR;
    if ((((doInter == 1) && (MVar2 = yinL, yinR != yinL)) && (MVar2 = yinR, xin <= xinR)) && (MVar2 = yinL, xinL <= xin))
    {
        iVar1 = ((int)((xin - xinL) * (MVar4 - MVar3)) / (int)(xinR - xinL));
        MVar2 = iVar1 + MVar3;
        if ((int)MVar2 < 0)
            MVar2 = MVar2 + 0x2000;
    }
    return MVar2;
}

MS_BOOL IQ_CCM_multiplier(u16 *CcmL, u16 *CcmR, u16 *CcmOut)
{
    MS_S32 CcmL2[9] = { 1024, 0, 0, 0, 1024, 0, 0, 0, 1024 };
    MS_S32 CcmR2[9] = { 1024, 0, 0, 0, 1024, 0, 0, 0, 1024 };
    MS_S32 CcmOut2[9];
    int i;

    for (i = 0; i < 9; i++) {
        CcmL2[i] = (CcmL[i] > 0x1000) ? (CcmL[i] - 0x2000) : CcmL[i];
        CcmR2[i] = (CcmR[i] > 0x1000) ? (CcmR[i] - 0x2000) : CcmR[i];
    }
    CcmOut2[0] = (CcmL2[0] * CcmR2[0] + CcmL2[1] * CcmR2[3] + CcmL2[2] * CcmR2[6]) / 1024;
    CcmOut2[1] = (CcmL2[0] * CcmR2[1] + CcmL2[1] * CcmR2[4] + CcmL2[2] * CcmR2[7]) / 1024;
    CcmOut2[2] = 1024 - (CcmOut2[0] + CcmOut2[1]);
    CcmOut2[3] = (CcmL2[3] * CcmR2[0] + CcmL2[4] * CcmR2[3] + CcmL2[5] * CcmR2[6]) / 1024;
    CcmOut2[4] = (CcmL2[3] * CcmR2[1] + CcmL2[4] * CcmR2[4] + CcmL2[5] * CcmR2[7]) / 1024;
    CcmOut2[5] = 1024 - (CcmOut2[3] + CcmOut2[4]);
    CcmOut2[8] = (CcmL2[6] * CcmR2[2] + CcmL2[7] * CcmR2[5] + CcmL2[8] * CcmR2[8]) / 1024;
    CcmOut2[7] = (CcmL2[6] * CcmR2[1] + CcmL2[7] * CcmR2[4] + CcmL2[8] * CcmR2[7]) / 1024;
    CcmOut2[6] = 1024 - (CcmOut2[8] + CcmOut2[7]);
    for (i = 0; i < 9; i++) {
        if (CcmOut2[i] < 0)
            CcmOut2[i] += 0x2000;
        CcmOut[i] = CcmOut2[i];
    }
    return 0;
}

int IQ_CCM_SaturctionCalc(IQ_CCM_CFG *ccm, MS_U16 *sat, MS_BOOL doCT)
{
    MS_S32 w[9] = { 316, 624, 84, 316, 624, 84, 316, 624, 84 };
    MS_S32 w2[9] = { 316, 316, 316, 624, 624, 624, 84, 84, 84 };
    MS_S32 SatW[9] = { 0 };
    MS_U16 sat2[3];
    MS_U16 CMNew1[9] = { 0 };
    MS_S16 CMNew2[9] = { 0 };
    MS_S16 CMNew3[9] = { 0 };
    MS_S32 CMinF;
    MS_U16 CheckSum;
    MS_U16 *pD;
    MS_U32 coeftemp;
    MS_U16 satin;
    MS_U32 newsat;
    MS_U16 colsum;
    MS_U32 newsat_base;
    MS_U8 i;

    pD = IQ_U16(*ccm, CCM, DBG_IQ_CCM_COEFF);
    sat2[0] = sat[0];
    sat2[1] = sat[1];
    sat2[2] = sat[2];
    coeftemp = IQ_MAX(IQ_MAX(pD[0], pD[4]), pD[8]);
    satin = IQ_MAX(IQ_MAX(sat[0], sat[1]), sat[2]);
    newsat_base = (0x800000 / coeftemp) * 256 / 2048;
    if (satin > newsat_base)
        sat2[0] = sat2[1] = sat2[2] = newsat_base;
    for (i = 0; i < 9; i++)
        CMNew1[i] = pD[i];
    if (doCT == 1) {
        for (i = 0; i < 9; i++)
            w[i] = w2[i];
    }
    for (i = 0; i < 9; i++) {
        if (i > 5) {
            newsat = (sat2[2] * 100) >> 8;
            if (i == 8)
                SatW[i] = newsat + ((w[i] * (100 - (MS_S32)newsat)) >> 10);
            else
                SatW[i] = (w[i] * (100 - (MS_S32)newsat)) >> 10;
        } else if (i > 2) {
            newsat = (sat2[1] * 100) >> 8;
            if (i == 4)
                SatW[i] = newsat + ((w[i] * (100 - (MS_S32)newsat)) >> 10);
            else
                SatW[i] = (w[i] * (100 - (MS_S32)newsat)) >> 10;
        } else {
            newsat = (sat2[0] * 100) >> 8;
            if (!i)
                SatW[i] = newsat + ((w[i] * (100 - (MS_S32)newsat)) >> 10);
            else
                SatW[i] = (w[i] * (100 - (MS_S32)newsat)) >> 10;
        }
        CMNew2[i] = (CMNew1[i] > 4096) ? (CMNew1[i] - 8192) : CMNew1[i];
    }
    if (doCT == 0) {
        for (i = 0; i < 3; i++) {
            colsum = SatW[i * 3] + SatW[i * 3 + 1] + SatW[i * 3 + 2];
            if (colsum < 100)
                SatW[i * 4] = SatW[i * 4] + (100 - colsum);
            else if (colsum > 100)
                SatW[i * 4] = SatW[i * 4] - (colsum - 100);
        }
    }
    for (i = 0; i < 9; i++) {
        if (doCT == 0) {
            if (i > 5)
                CMinF = SatW[6] * CMNew2[i - 6] + SatW[7] * CMNew2[i - 3] + SatW[8] * CMNew2[i];
            else if (i > 2)
                CMinF = SatW[3] * CMNew2[i - 3] + SatW[4] * CMNew2[i] + SatW[5] * CMNew2[i + 3];
            else
                CMinF = SatW[0] * CMNew2[i] + SatW[1] * CMNew2[i + 3] + SatW[2] * CMNew2[i + 6];
        } else {
            if (i > 5)
                CMinF = SatW[2] * CMNew2[i - 6] + SatW[5] * CMNew2[i - 3] + SatW[8] * CMNew2[i];
            else if (i > 2)
                CMinF = SatW[1] * CMNew2[i - 3] + SatW[4] * CMNew2[i] + SatW[7] * CMNew2[i + 3];
            else
                CMinF = SatW[0] * CMNew2[i] + SatW[3] * CMNew2[i + 3] + SatW[6] * CMNew2[i + 6];
        }
        CMinF = CMinF / 100;
        CMNew2[i] = CMinF;
    }
    for (i = 0; i < 9; i++)
        CMNew3[i] = CMNew2[i];
    if (doCT == 0) {
        for (i = 0; i < 3; i++) {
            CheckSum = CMNew3[i * 3] + CMNew3[i * 3 + 1] + CMNew3[i * 3 + 2];
            if (CheckSum < 1024)
                CMNew3[i * 4] = CMNew3[i * 4] + (1024 - CheckSum);
            else if (CheckSum > 1024)
                CMNew3[i * 4] = CMNew3[i * 4] - (CheckSum - 1024);
        }
    }
    if (CMNew3[0] > 4095)
        CMNew3[0] = 4095;
    if (CMNew3[4] > 4095)
        CMNew3[4] = 4095;
    if (CMNew3[8] > 4095)
        CMNew3[8] = 4095;
    for (i = 0; i < 9; i++) {
        if (CMNew3[i] < 0)
            CMNew3[i] += 8192;
        pD[i] = CMNew3[i];
    }
    return 0;
}

int IQ_PARSE_CCM(iq_handle_t *handle, MS_U8 mode)
{
    int i;
    int j;
    int offset;
    MS_U16 *pD;
    MS_U8 *src = handle->pCfgdata;
    MS_U16 sumThr = 0;
    MS_U16 default_cct_thr[16] = { 2500, 3000, 5000 };

    for (i = DBG_IQ_CCM_START + 1; i < DBG_IQ_CCM_END; i++) {
        offset = iq_CCM_offset[i - DBG_IQ_CCM_START - 1];
        IQ_Get_cfgdata(handle->IqDbgBuf, i, src, handle->iq.IQ_CCM[0].data + offset, sizeof(IQ_CCM_CFG));
    }
    pD = IQ_U16(handle->iq.IQ_CCM[0], CCM, DBG_IQ_CCM_CCT_THR);
    for (j = 0; j < 16; j++)
        sumThr += pD[j];
    if (sumThr == 0) {
        CamOsMemcpy(pD, default_cct_thr, sizeof(default_cct_thr));
    } else {
        for (i = 0; i < 15; i++) {
            if (pD[i + 1] != 0) {
                if (pD[i] >= pD[i + 1]) {
                    CamOsMemcpy(pD, default_cct_thr, sizeof(default_cct_thr));
                    break;
                }
            } else {
                for (j = i + 1; j < 16; j++)
                    pD[j] = 0;
                break;
            }
        }
    }
    return 0;
}

int IQ_INTERPA_CCM(iq_handle_t *handle, INTERPA_CCM_t *pInter, MS_U8 isoind, MS_U8 cctind, MS_U8 mode)
{
    static const u32 s_au32Init[] = {0x400, 0, 0x400, 0, 0x400};
    u16 uVar1;
    u8 bVar2;
    MS_U16 MVar3;
    u16 uVar4;
    u32 uVar5;
    MS_U16 *pMVar6;
    MS_U32 MVar7;
    u32 uVar8;
    MS_U32 *pMVar9;
    MS_U32 MVar10;
    u32 uVar11;
    MS_U32 MVar12;
    MS_U32 MVar13;
    MS_U32 MVar14;
    u32 *puVar15;
    u32 *puVar16;
    int iVar17;
    int iVar18;
    u32 uVar19;
    MS_U32 xin;
    MS_U8 *pMVar20;
    u32 local_e4;
    u16 *local_c0;
    MS_U16 UCM[9];
    IQ_CCM_CFG CCML;
    IQ_CCM_CFG CCMR;

    uVar11 = (u32)cctind;
    uVar5 = (u32)isoind;
    if (uVar5 == 0)
    {
        uVar19 = 0;
    }
    else
        uVar19 = uVar5 - 1;
    local_e4 = handle->iq_info3a.cct_newLow;
    if (local_e4 < uVar11)
        local_e4 = uVar11 - 1;
    MVar12 = handle->iq_info3a.cct_indm[uVar11];
    MVar13 = handle->iq_info3a.cct_indm[local_e4];
    xin = (MS_U32)handle->iq_api20.IQ_CCM_CCMSat[uVar5];
    bVar2 = handle->iq_api20.IQ_CCM_CCMSat[uVar19];
    pMVar9 = handle->iq_info3a.GainTbl;
    MVar14 = handle->iq_info3a.iq_step_now;
    MVar7 = pMVar9[uVar5];
    MVar10 = pMVar9[uVar19];
    pMVar6 = UCM;
    puVar15 = (void *)s_au32Init;
    do
    {
        puVar16 = puVar15 + 2;
        uVar8 = puVar15[1];
        *(u32 *)pMVar6 = *puVar15;
        *(u32 *)(pMVar6 + 2) = uVar8;
        pMVar6 = pMVar6 + 4;
        puVar15 = puVar16;
    } while (puVar16 != (u32 *)(void *)((u8 *)s_au32Init + 16));
    *pMVar6 = 0x400;
    if (mode == 3)
    {
        if (uVar5 != uVar19)
        {
            uVar5 = ((u32)((xin - bVar2) * (MVar7 - MVar14)) / (u32)(MVar7 - MVar10));
            xin = (xin - uVar5) & 0xff;
            if (99 < xin)
                xin = 100;
        }
        CamOsMemcpy(&CCML,handle->iq_api20.IQ_CCM + local_e4,0x3d);
        CamOsMemcpy(&CCMR,handle->iq_api20.IQ_CCM + uVar11,0x3d);
        if (xin != 100)
        {
            if (xin == 0)
            {
                pMVar6 = UCM;
                iVar17 = 1;
                do
                {
                    MVar3 = *pMVar6;
                    iVar18 = iVar17 + 2;
                    *(MS_U16 *)(CCML.data + iVar17) = MVar3;
                    *(MS_U16 *)(CCMR.data + iVar17) = MVar3;
                    pMVar6 = pMVar6 + 1;
                    iVar17 = iVar18;
                } while (iVar18 != 0x13);
            }
            else
            {
                pMVar20 = handle->iq_api20.IQ_CCM[local_e4 - 1].data + 0x3c;
                iVar17 = 1;
                local_c0 = UCM;
                do
                {
                    uVar4 = *local_c0;
                    pMVar20 = pMVar20 + 2;
                    MVar13 = IQ_CCM_inter(0,1,xin,0,100,(u32)uVar4,(u32)*(u16 *)pMVar20);
                    iVar18 = iVar17 + 2;
                    uVar1 = *(u16 *)(pMVar20 + uVar11 * 0x3d + local_e4 * -0x3d);
                    *(short *)(CCML.data + iVar17) = (short)MVar13;
                    MVar13 = IQ_CCM_inter(0,1,xin,0,100,(u32)uVar4,(u32)uVar1);
                    *(short *)(CCMR.data + iVar17) = (short)MVar13;
                    iVar17 = iVar18;
                    local_c0 = local_c0 + 1;
                } while (iVar18 != 0x13);
            }
        }
        CamOsMemcpy(pInter,&CCML,0x3d);
        CamOsMemcpy(&pInter->ccmR,&CCMR,0x3d);
    }
    else
    {
        CamOsMemcpy(pInter,handle->iq.IQ_CCM + MVar13,0x3d);
        CamOsMemcpy(&pInter->ccmR,handle->iq.IQ_CCM + MVar12,0x3d);
        *(u16 *)(pInter->ccmL.data + 0x19) = *(u16 *)(handle->iq.IQ_CCM[uVar19].data + 0x19);
        *(u16 *)(pInter->ccmR.data + 0x19) = *(u16 *)(handle->iq.IQ_CCM[(short)(u16)isoind].data + 0x19);
    }
    pInter->CctArr[0] = handle->iq_info3a.cct_thr[local_e4];
    pInter->CctArr[1] = handle->iq_info3a.cct_smo;
    MVar13 = handle->iq_info3a.cct_thr[uVar11];
    pInter->isoind = isoind;
    pInter->cctind = cctind;
    pInter->CctArr[2] = MVar13;
    pInter->GainArr[0] = MVar10;
    pInter->GainArr[1] = MVar14;
    pInter->GainArr[2] = MVar7;
    pInter->cctindNew = (MS_U8)MVar12;
    return 0;
}

int IQ_DOINTER_CCM(iq_handle_t *handle, INTERPA_CCM_t *pInter, MS_U8 *doInter, IQ_CCM_CFG *para, ISP_CFG_BUF_HANDLE iq_dbg)
{
    iq_cfg_info info;
    int ItemS = DBG_IQ_CCM_START + 1;
    int ItemNo = IQ_NUM(CCM);
    int type;
    int j;
    int k;
    MS_U32 offset;
    MS_U16 AwbCaliCcm[9] = { 1024, 0, 0, 0, 1024, 0, 0, 0, 1024 };
    MS_U16 InterCcm[9] = { 1024, 0, 0, 0, 1024, 0, 0, 0, 1024 };
    MS_U16 FinalCcm[9] = { 1024, 0, 0, 0, 1024, 0, 0, 0, 1024 };
    MS_U32 hL;
    MS_U32 h;
    MS_U32 hR;

    hL = pInter->CctArr[0];
    h = pInter->CctArr[1];
    hR = pInter->CctArr[2];
    for (j = 0; j < 9; j++)
        AwbCaliCcm[j] = handle->IqInput->nMultiLS_CaliCCM[j];
    for (k = 0; k < ItemNo; k++) {
        cfg_getcfg_info_byenum(iq_dbg, ItemS + k, NULL, &info);
        if (k == IQ_IDX(CCM, DBG_IQ_CCM_COEFF)) {
            for (j = 0; j < info.col; j++)
                InterCcm[j] = IQ_CCM_inter(0, handle->doIPInterp[ItemS + k], h, hL, hR,
                                           IQ_U16(pInter->ccmL, CCM, DBG_IQ_CCM_COEFF)[j],
                                           IQ_U16(pInter->ccmR, CCM, DBG_IQ_CCM_COEFF)[j]);
            IQ_CCM_multiplier(AwbCaliCcm, InterCcm, FinalCcm);
            for (j = 0; j < info.col; j++)
                IQ_U16(*para, CCM, DBG_IQ_CCM_COEFF)[j] = FinalCcm[j];
        } else {
            for (j = 0; j < info.col; j++) {
                type = IQ_PARAMETER_TYPE(info.type);
                offset = type * j + iq_CCM_offset[k];
                if (type == 2)
                    *(MS_U16 *)(para->data + offset) =
                        IQ_para_inter(0, handle->doIPInterp[ItemS + k], h, hL, hR,
                                      *(MS_U16 *)(pInter->ccmL.data + offset), *(MS_U16 *)(pInter->ccmR.data + offset));
                else
                    para->data[offset] = IQ_para_inter(0, handle->doIPInterp[ItemS + k], h, hL, hR,
                                                       pInter->ccmL.data[offset], pInter->ccmR.data[offset]);
            }
        }
    }
    hL = pInter->GainArr[0];
    h = pInter->GainArr[1];
    hR = pInter->GainArr[2];
    k = IQ_IDX(CCM, DBG_IQ_CCM_SAT_GAIN);
    cfg_getcfg_info_byenum(iq_dbg, ItemS + k, NULL, &info);
    for (j = 0; j < info.col; j++) {
        type = IQ_PARAMETER_TYPE(info.type);
        offset = type * j + iq_CCM_offset[k];
        if (type == 2)
            *(MS_U16 *)(para->data + offset) =
                IQ_para_inter(0, handle->doIPInterp[ItemS + k], h, hL, hR,
                              *(MS_U16 *)(pInter->ccmL.data + offset), *(MS_U16 *)(pInter->ccmR.data + offset));
        else
            para->data[offset] = IQ_para_inter(0, handle->doIPInterp[ItemS + k], h, hL, hR,
                                               pInter->ccmL.data[offset], pInter->ccmR.data[offset]);
    }
    return 0;
}

int IQ_SET_CCM(iq_handle_t *handle, MS_U8 isoind, MS_U8 cctind, MS_U8 mode)
{
    MS_U32 MVar3;
    IQ_EN *pIVar4;
    MS_U8 *pMVar6;
    u32 uVar7;
    IQ_CCM_CFG *para;
    int iVar8;
    MS_U16 *pMVar9;
    MS_U8 *doInter;
    MI_U8 *pMVar10;
    iq_cfg_info info;
    MS_U16 sat_tmp[3];
    INTERPA_CCM_t Inter;
    IQ_EN *pIVar5;

    sat_tmp[0] = 0x100;
    sat_tmp[1] = 0x100;
    sat_tmp[2] = 0x100;
    if (mode == 4)
    {
        iVar8 = -1;
    }
    else
    {
        doInter = handle->iq_interp.interEn.data + 0x210;
        if (mode == 1)
        {
            IQ_PARSE_CCM(handle,1);
            cfg_getcfg_info_byenum(handle->IqDbgBuf,DBG_IQ_ITP_CCM,NULL,&info);
            pIVar4 = handle->doIPInterp + 0x386;
            do
            {
                pIVar5 = pIVar4 + 1;
                *pIVar4 = IQ_OFF;
                pIVar4 = pIVar5;
            } while (pIVar5 != handle->doIPInterp + 0x38f);
            if (handle->iq_interp.interEn.data[0x210] == 1)
            {
                pMVar6 = doInter;
                pIVar4 = handle->doIPInterp + 0x387;
                do
                {
                    pMVar6 = pMVar6 + 1;
                    *pIVar4 = (u32)*pMVar6;
                    pIVar4 = pIVar4 + 1;
                } while (pMVar6 != handle->iq_interp.interEn.data + 0x217);
            }
        }
        IQ_INTERPA_CCM(handle,&Inter,isoind,cctind,mode);
        para = &handle->iq_sub.IQ_CCM;
        IQ_DOINTER_CCM(handle,&Inter,doInter,para,handle->IqDbgBuf);
        uVar7 = (u32)*(u16 *)(handle->iq_sub.IQ_CCM.data + 0x19);
        iVar8 = 0;
        sat_tmp[0] = (MS_U16)(uVar7 * sat_tmp[0] >> 8);
        sat_tmp[1] = (MS_U16)(uVar7 * sat_tmp[1] >> 8);
        sat_tmp[2] = (MS_U16)(sat_tmp[2] * uVar7 >> 8);
        pMVar9 = sat_tmp;
        pMVar10 = handle->IQAPI20.TEMP.stManual.stParaAPI.u8ColorToneRatio;
        do
        {
            MVar3 = IQ_DOINTER_TEMP(handle,(u32)handle->IQAPI20.TEMP.stAuto.stParaAPI[handle->ChipTemp_ind_L].u8ColorToneRatio[iVar8], (u32)handle->IQAPI20.TEMP.stAuto.stParaAPI[handle->ChipTemp_ind_now].u8ColorToneRatio[iVar8], (u32)*pMVar10,0x32);
            iVar8 = iVar8 + 1;
            *pMVar9 = (u16)(((u32)*pMVar9 * (MVar3 & 0xff)) / 0x32);
            pMVar9 = pMVar9 + 1;
            pMVar10 = pMVar10 + 1;
        } while (iVar8 != 3);
        IQ_CCM_SaturctionCalc(para,sat_tmp,0);
        IspRegSetCCM(handle,para);
        iVar8 = 0;
    }
    return iVar8;
}

int IQ_INTERPA_HSV(iq_handle_t *handle, INTERPA_HSV_t *pInter, MS_U8 isoind, MS_U8 cctind, MS_U8 mode)
{
    MS_U32 MVar1;
    int iVar2;
    u32 uVar3;
    MS_U32 *pMVar4;
    MS_U32 MVar5;
    u32 uVar6;
    MS_U32 MVar7;
    MS_U32 MVar8;
    iq_handle_t *piVar9;
    u32 uVar10;

    uVar6 = (u32)cctind;
    uVar3 = (u32)isoind;
    if (uVar3 == 0)
    {
        iVar2 = 0;
    }
    else
        iVar2 = uVar3 - 1;
    MVar7 = handle->iq_info3a.iq_step_now;
    pMVar4 = handle->iq_info3a.GainTbl;
    uVar10 = handle->iq_info3a.cct_newLow;
    MVar1 = pMVar4[uVar3];
    if (uVar10 < uVar6)
        uVar10 = uVar6 - 1;
    MVar5 = pMVar4[iVar2];
    if (mode == 3)
    {
        CamOsMemcpy(pInter,(void *)((int)handle->iq_api20.IQ_LEV_BRI + uVar10 * 0x1ab + 0xf61c),0x1ab) ;
        iVar2 = uVar6 * 0x1ab + 0xf61c;
        piVar9 = (iq_handle_t *)&handle->iq_api20;
    }
    else
    {
        MVar8 = handle->iq_info3a.cct_indm[uVar6];
        CamOsMemcpy(pInter,handle->iq.IQ_HSV + handle->iq_info3a.cct_indm[uVar10],0x1ab);
        iVar2 = MVar8 * 0x1ab + 0xddbd;
        piVar9 = handle;
    }
    CamOsMemcpy(&pInter->paraR,(void *)((int)(piVar9->iq.IRISOTbl + -1) + 0xe + iVar2),0x1ab);
    pInter->CctArr[0] = handle->iq_info3a.cct_thr[uVar10];
    pInter->CctArr[1] = handle->iq_info3a.cct_smo;
    MVar8 = handle->iq_info3a.cct_thr[uVar6];
    pInter->isoind = isoind;
    pInter->CctArr[2] = MVar8;
    pInter->GainArr[0] = MVar5;
    pInter->GainArr[1] = MVar7;
    pInter->GainArr[2] = MVar1;
    return 0;
}

int IQ_DOINTER_HSV(iq_handle_t *handle, INTERPA_HSV_t *pInter, MS_U8 *doInter, IQ_HSV_CFG *para, ISP_CFG_BUF_HANDLE iq_dbg)
{
    u16 uVar1;
    int iVar2;
    u32 yinL;
    MS_S32 yinR;
    IQ_EN doInter_00;
    MS_U32 xinR;
    int iVar4;
    int iVar5;
    IQ_EN *pIVar6;
    MS_U32 xinL;
    MS_U32 xin;
    int iVar7;
    const u16 *local_54;
    MS_S32 local_48;
    iq_cfg_info info;
    MS_U32 MVar3;

    pIVar6 = handle->doIPInterp + 0x390;
    xinL = pInter->CctArr[0];
    xin = pInter->CctArr[1];
    iVar5 = 0;
    xinR = pInter->CctArr[2];
    local_54 = iq_HSV_offset;
    do
    {
        cfg_getcfg_info_byenum(iq_dbg,iVar5 + DBG_IQ_HSV_EN,NULL,&info);
        for (iVar7 = 0; iVar7 < info.col; iVar7 = iVar7 + 1)
        {
            iVar2 = IQ_PARAMETER_TYPE(info.type);
            iVar4 = iVar2 * iVar7 + (u32)*local_54;
            if (iVar2 == 2)
            {
                yinL = (u32)*(u16 *)(pInter->paraL.data + iVar4);
                if (iVar5 == 0x41)
                {
                    local_48 = TwoComp2Int(yinL,0xff);
                    yinR = TwoComp2Int((u32)*(u16 *)(pInter->paraR.data + iVar4),0xff);
                    doInter_00 = handle->doIPInterp[0x3d1];
                LAB_6004aff0:
                    MVar3 = IQ_para_interS(0,doInter_00,xin,xinL,xinR,local_48,yinR);
                    uVar1 = (u16)MVar3;
                }
                else
                {
                    if (iVar5 == 0x2c)
                    {
                        local_48 = TwoComp2Int(yinL,0x3ff);
                        yinR = TwoComp2Int((u32)*(u16 *)(pInter->paraR.data + iVar4),0x3ff);
                        doInter_00 = handle->doIPInterp[0x3bc];
                        goto LAB_6004aff0;
                    }
                    MVar3 = IQ_para_inter(0,*pIVar6,xin,xinL,xinR,yinL, (u32)*(u16 *)(pInter->paraR.data + iVar4));
                    uVar1 = (u16)MVar3;
                }
                *(u16 *)(para->data + iVar4) = uVar1;
            }
            else
            {
                MVar3 = IQ_para_inter(0,*pIVar6,xin,xinL,xinR,(u32)pInter->paraL.data[iVar4], (u32)pInter->paraR.data[iVar4]);
                para->data[iVar4] = (MS_U8)MVar3;
            }
        }
        iVar5 = iVar5 + 1;
        pIVar6 = pIVar6 + 1;
        local_54 = local_54 + 1;
        if (iVar5 == 0x42)
            return 0;
    } while ( 1 );
}

int IQ_HSV_Update_Iqsub_ByIso(iq_handle_t *handle, INTERPA_HSV_t *pInter, MS_U8 isoind, MS_U8 cctind)
{
    int iVar1;
    u32 uVar2;
    u32 uVar3;
    MS_S32 MVar4;
    MS_S32 MVar5;
    int iVar6;
    MS_U32 xinR;
    MI_ISP_IQ_OpType_e *pMVar7;
    MS_S32 MVar8;
    MS_U32 MVar9;
    MS_U32 MVar10;
    int iVar11;
    MS_U32 MVar12;
    MS_U32 xin;
    MS_U32 xinL;
    MI_ISP_IQ_HsvManualAttr_t *pMVar13;
    MI_U16 *pMVar14;
    int iVar15;
    u32 uVar16;
    MI_U16 *pMVar17;
    MI_S16 *pMVar18;
    MS_U8 *pMVar19;
    MS_U8 *pMVar20;
    MI_U16 *pMVar21;
    u32 uVar22;
    MI_S16 *pMVar23;
    MS_U8 *pMVar24;
    MI_U16 *local_5c;
    MI_U16 *local_58;
    MS_U8 *local_54;
    MS_U32 local_40;
    u32 local_3c;
    MS_U32 local_38;
    u32 local_34;

    uVar22 = (u32)isoind;
    if (uVar22 == 0)
    {
        iVar15 = 0;
    }
    else
        iVar15 = uVar22 - 1;
    if (handle->IQAPI20.HSV.bEnable == E_SS_IQ_TRUE)
    {
        xinL = pInter->GainArr[0];
        xin = pInter->GainArr[1];
        xinR = pInter->GainArr[2];
        pMVar18 = handle->IQAPI20.HSV.stAuto.stParaAPI[uVar22].s16HueByHueLut_ByIso;
        pMVar19 = handle->iq_sub.IQ_HSV.data + 0xce;
        pMVar7 = &handle->IQAPI20.HSV.enOpType;
        pMVar23 = handle->IQAPI20.HSV.stAuto.stParaAPI[iVar15].s16HueByHueLut_ByIso;
        pMVar13 = &handle->IQAPI20.HSV.stManual;
        local_5c = (MI_U16 *)(handle->iq_sub.IQ_HSV.data + 0x3f);
        do
        {
            if (*pMVar7 == E_SS_IQ_OP_TYP_AUTO)
            {
                MVar8 = (MS_S32)*pMVar23;
                if (MVar8 < -0x7f)
                {
                    MVar8 = -0x7f;
                }
                else if (0x7e < MVar8)
                    MVar8 = 0x7f;
                MVar4 = (MS_S32)*pMVar18;
                if (MVar4 < -0x7f)
                {
                    MVar4 = -0x7f;
                }
                else if (0x7e < MVar4)
                    MVar4 = 0x7f;
                local_58 = (MI_U16 *)IQ_para_interS(0,1,xin,xinL,xinR,MVar8,MVar4);
                MVar8 = TwoComp2Int((u32)*(u16 *)(pMVar19 + 0x93),0xff);
                MVar9 = (MS_U32)(u16)pMVar18[0x36];
                if (0xfe < MVar9)
                    MVar9 = 0xff;
                MVar10 = (MS_U32)(u16)pMVar23[0x36];
                if (0xfe < MVar10)
                    MVar10 = 0xff;
                local_54 = (MS_U8 *)IQ_para_inter(0,1,xin,xinL,xinR,MVar10,MVar9);
                MVar4 = (MS_S32)pMVar23[0x75];
                uVar16 = (u32)(u8)*local_5c;
                if (MVar4 < -0x1ff)
                {
                    MVar4 = -0x1ff;
                }
                else if (0x1fe < MVar4)
                    MVar4 = 0x1ff;
                MVar5 = (MS_S32)pMVar18[0x75];
                if (MVar5 < -0x1ff)
                {
                    MVar5 = -0x1ff;
                }
                else if (0x1fe < MVar5)
                    MVar5 = 0x1ff;
                MVar9 = IQ_para_interS(0,1,xin,xinL,xinR,MVar4,MVar5);
                iVar6 = TwoComp2Int((u32)*(u16 *)(pMVar19 + 2),0x3ff);
            }
            else
            {
                local_58 = (MI_U16 *)(int)pMVar13->stParaAPI.s16HueByHueLut_ByIso[0];
                if ((int)local_58 < -0x7f)
                {
                    local_58 = (MI_U16 *)0xffffff81;
                }
                else if (0x7e < (int)local_58)
                    local_58 = (MI_U16 *)0x7f;
                MVar8 = (MS_S32)pMVar13->stParaAPI.s16HueByHueLut[0];
                if (MVar8 < -0x7f)
                {
                    MVar8 = -0x7f;
                }
                else if (0x7e < MVar8)
                    MVar8 = 0x7f;
                local_54 = (MS_U8 *)(u32)pMVar13->stParaAPI.u16SatByHueLut_ByIso[0];
                uVar16 = (u32)pMVar13->stParaAPI.u16SatByHueLut[0];
                MVar9 = (MS_U32)pMVar13->stParaAPI.s16YByHueLut_ByIso[0];
                if (0xfe < (u32)local_54)
                    local_54 = (MS_U8 *)0xff;
                if (0xfe < uVar16)
                    uVar16 = 0xff;
                if ((int)MVar9 < -0x1ff)
                {
                    MVar9 = 0xfffffe01;
                }
                else if (0x1fe < (int)MVar9)
                    MVar9 = 0x1ff;
                iVar6 = (int)pMVar13->stParaAPI.s16YByHueLut[0];
                if (iVar6 < -0x1ff)
                {
                    iVar6 = -0x1ff;
                }
                else if (0x1fe < iVar6)
                    iVar6 = 0x1ff;
            }
            iVar6 = MVar9 + iVar6;
            pMVar18 = pMVar18 + 1;
            pMVar23 = pMVar23 + 1;
            iVar11 = (int)local_58 + MVar8;
            pMVar13 = (MI_ISP_IQ_HsvManualAttr_t *)(pMVar13->stParaAPI.s16HueByHueLut + 1);
            if (0x7e < iVar11)
                iVar11 = 0x7f;
            if (iVar11 < -0x7f)
                iVar11 = -0x7f;
            *(short *)(pMVar19 + 0x93) = (short)iVar11;
            iVar11 = (int)((int)local_54 * uVar16) >> 7;
            uVar2 = ((int)(iVar11) < 0 ? 0 : (int)(iVar11) > 0xff ? 0xff : (int)(iVar11));
            *(u8 *)local_5c = (u8)uVar2;
            if (0x1fe < iVar6)
                iVar6 = 0x1ff;
            if (iVar6 < -0x1ff)
                iVar6 = -0x1ff;
            pMVar19 = pMVar19 + 2;
            *(short *)pMVar19 = (short)iVar6;
            local_5c = (MI_U16 *)((int)local_5c + 1);
        } while (pMVar19 != handle->iq_sub.IQ_HSV.data + 0x116);
        pMVar14 = handle->IQAPI20.HSV.stManual.stParaAPI.u16HueBySatLut;
        local_58 = handle->IQAPI20.HSV.stAuto.stParaAPI[uVar22].u16HueBySatLut_ByIso;
        local_5c = handle->IQAPI20.HSV.stAuto.stParaAPI[iVar15].u16HueBySatLut_ByIso;
        pMVar19 = handle->iq_sub.IQ_HSV.data + 0x23;
        pMVar20 = handle->iq_sub.IQ_HSV.data + 0x1a;
        local_54 = handle->iq_sub.IQ_HSV.data + 0x61;
        do
        {
            if (*pMVar7 == E_SS_IQ_OP_TYP_AUTO)
            {
                MVar9 = (MS_U32)*local_58;
                if (0xfe < MVar9)
                    MVar9 = 0xff;
                MVar10 = (MS_U32)*local_5c;
                if (0xfe < MVar10)
                    MVar10 = 0xff;
                local_40 = IQ_para_inter(0,1,xin,xinL,xinR,MVar10,MVar9);
                local_3c = (u32)*pMVar20;
                MVar8 = (MS_S32)(short)local_5c[0x36];
                if (MVar8 < -0x1ff)
                {
                    MVar8 = -0x1ff;
                }
                else if (0x1fe < MVar8)
                    MVar8 = 0x1ff;
                MVar4 = (MS_S32)(short)local_58[0x36];
                if (MVar4 < -0x1ff)
                {
                    MVar4 = -0x1ff;
                }
                else if (0x1fe < MVar4)
                    MVar4 = 0x1ff;
                MVar9 = IQ_para_interS(0,1,xin,xinL,xinR,MVar8,MVar4);
                MVar8 = TwoComp2Int((u32)*(u16 *)(local_54 + 2),0x3ff);
                MVar10 = (MS_U32)local_58[0x75];
                if (0xfe < MVar10)
                    MVar10 = 0xff;
                MVar12 = (MS_U32)local_5c[0x75];
                if (0xfe < MVar12)
                    MVar12 = 0xff;
                local_38 = IQ_para_inter(0,1,xin,xinL,xinR,MVar12,MVar10);
                local_34 = (u32)pMVar20[0x100];
                MVar4 = (MS_S32)(short)local_5c[0x48];
                if (MVar4 < -0x1ff)
                {
                    MVar4 = -0x1ff;
                }
                else if (0x1fe < MVar4)
                    MVar4 = 0x1ff;
                MVar5 = (MS_S32)(short)local_58[0x48];
                if (MVar5 < -0x1ff)
                {
                    MVar5 = -0x1ff;
                }
                else if (0x1fe < MVar5)
                    MVar5 = 0x1ff;
                MVar10 = IQ_para_interS(0,1,xin,xinL,xinR,MVar4,MVar5);
                iVar6 = TwoComp2Int((u32)*(u16 *)(local_54 + 0x38),0x3ff);
            }
            else
            {
                local_40 = (MS_U32)pMVar14[0xab];
                MVar9 = (MS_U32)(short)pMVar14[0xe1];
                if (0xfe < local_40)
                    local_40 = 0xff;
                local_3c = (u32)*pMVar14;
                if (0xfe < local_3c)
                    local_3c = 0xff;
                if ((int)MVar9 < -0x1ff)
                {
                    MVar9 = 0xfffffe01;
                }
                else if (0x1fe < (int)MVar9)
                    MVar9 = 0x1ff;
                MVar8 = (MS_S32)(short)pMVar14[0x36];
                if (MVar8 < -0x1ff)
                {
                    MVar8 = -0x1ff;
                }
                else if (0x1fe < MVar8)
                    MVar8 = 0x1ff;
                local_38 = (MS_U32)pMVar14[0x120];
                local_34 = (u32)pMVar14[0x75];
                MVar10 = (MS_U32)(short)pMVar14[0xf3];
                if (0xfe < local_38)
                    local_38 = 0xff;
                if (0xfe < local_34)
                    local_34 = 0xff;
                if ((int)MVar10 < -0x1ff)
                {
                    MVar10 = 0xfffffe01;
                }
                else if (0x1fe < (int)MVar10)
                    MVar10 = 0x1ff;
                iVar6 = (int)(short)pMVar14[0x48];
                if (iVar6 < -0x1ff)
                {
                    iVar6 = -0x1ff;
                }
                else if (0x1fe < iVar6)
                    iVar6 = 0x1ff;
            }
            iVar11 = MVar9 + MVar8;
            iVar6 = MVar10 + iVar6;
            pMVar14 = pMVar14 + 1;
            if (0x1fe < iVar11)
                iVar11 = 0x1ff;
            if (iVar11 < -0x1ff)
                iVar11 = -0x1ff;
            iVar1 = (int)(local_3c * local_40) >> 7;
            uVar2 = ((int)(iVar1) < 0 ? 0 : (int)(iVar1) > 0xff ? 0xff : (int)(iVar1));
            pMVar24 = pMVar20 + 1;
            *pMVar20 = (u8)uVar2;
            if (0x1fe < iVar6)
                iVar6 = 0x1ff;
            *(short *)(local_54 + 2) = (short)iVar11;
            if (iVar6 < -0x1ff)
                iVar6 = -0x1ff;
            iVar11 = (int)(local_38 * local_34) >> 7;
            uVar2 = ((int)(iVar11) < 0 ? 0 : (int)(iVar11) > 0xff ? 0xff : (int)(iVar11));
            pMVar20[0x100] = (u8)uVar2;
            *(short *)(local_54 + 0x38) = (short)iVar6;
            local_58 = local_58 + 1;
            local_5c = local_5c + 1;
            pMVar20 = pMVar24;
            local_54 = local_54 + 2;
        } while (pMVar19 != pMVar24);
        pMVar21 = handle->IQAPI20.HSV.stManual.stParaAPI.u16HueByYLut;
        pMVar17 = handle->IQAPI20.HSV.stAuto.stParaAPI[iVar15].u16HueByYLut_ByIso;
        pMVar14 = handle->IQAPI20.HSV.stAuto.stParaAPI[uVar22].u16HueByYLut_ByIso;
        do
        {
            if (*pMVar7 == E_SS_IQ_OP_TYP_AUTO)
            {
                MVar9 = (MS_U32)*pMVar14;
                if (0xfe < MVar9)
                    MVar9 = 0xff;
                MVar10 = (MS_U32)*pMVar17;
                if (0xfe < MVar10)
                    MVar10 = 0xff;
                local_5c = (MI_U16 *)IQ_para_inter(0,1,xin,xinL,xinR,MVar10,MVar9);
                MVar9 = (MS_U32)pMVar14[0x36];
                local_58 = (MI_U16 *)(u32)*pMVar19;
                if (0xfe < MVar9)
                    MVar9 = 0xff;
                MVar10 = (MS_U32)pMVar17[0x36];
                if (0xfe < MVar10)
                    MVar10 = 0xff;
                MVar9 = IQ_para_inter(0,1,xin,xinL,xinR,MVar10,MVar9);
                MVar10 = (MS_U32)pMVar14[0x75];
                uVar22 = (u32)pMVar19[0x93];
                if (0xfe < MVar10)
                    MVar10 = 0xff;
                MVar12 = (MS_U32)pMVar17[0x75];
                if (0xfe < MVar12)
                    MVar12 = 0xff;
                MVar10 = IQ_para_inter(0,1,xin,xinL,xinR,MVar12,MVar10);
                uVar16 = (u32)pMVar19[0x100];
            }
            else
            {
                local_5c = (MI_U16 *)(u32)pMVar21[0xab];
                MVar9 = (MS_U32)pMVar21[0xe1];
                uVar22 = (u32)pMVar21[0x36];
                MVar10 = (MS_U32)pMVar21[0x120];
                if (0xfe < (u32)local_5c)
                    local_5c = (MI_U16 *)0xff;
                local_58 = (MI_U16 *)(u32)*pMVar21;
                if (0xfe < (u32)local_58)
                    local_58 = (MI_U16 *)0xff;
                if (0xfe < MVar9)
                    MVar9 = 0xff;
                if (0xfe < uVar22)
                    uVar22 = 0xff;
                if (0xfe < MVar10)
                    MVar10 = 0xff;
                uVar16 = (u32)pMVar21[0x75];
                if (0xfe < uVar16)
                    uVar16 = 0xff;
            }
            pMVar17 = pMVar17 + 1;
            pMVar14 = pMVar14 + 1;
            pMVar21 = pMVar21 + 1;
            iVar15 = (int)(uVar22 * MVar9) >> 7;
            uVar2 = ((int)(iVar15) < 0 ? 0 : (int)(iVar15) > 0xff ? 0xff : (int)(iVar15));
            iVar15 = (int)local_58 * (int)local_5c >> 7;
            uVar3 = ((int)(iVar15) < 0 ? 0 : (int)(iVar15) > 0xff ? 0xff : (int)(iVar15));
            pMVar20 = pMVar19 + 1;
            *pMVar19 = (u8)uVar3;
            pMVar19[0x93] = (u8)uVar2;
            iVar15 = (int)(uVar16 * MVar10) >> 7;
            uVar2 = ((int)(iVar15) < 0 ? 0 : (int)(iVar15) > 0xff ? 0xff : (int)(iVar15));
            pMVar19[0x100] = (u8)uVar2;
            pMVar19 = pMVar20;
        } while (handle->iq_sub.IQ_HSV.data + 0x2c != pMVar20);
    }
    return 0;
}

int IQ_SET_HSV(iq_handle_t *handle, MS_U8 isoind, MS_U8 cctind, MS_U8 mode)
{
    INTERPA_HSV_t *pInter;
    int tag;
    IQ_EN *pIVar1;
    MS_U8 MVar3;
    MS_U8 *pMVar4;
    IQ_HSV_CFG *para;
    const u16 *puVar5;
    iq_cfg_info info;
    IQ_EN *pIVar2;

    pInter = CamOsMemCalloc(1,0x370);
    if (mode == 1)
    {
        tag = 0x390;
        puVar5 = iq_HSV_offset;
        do
        {
            IQ_Get_cfgdata(handle->IqDbgBuf,tag,handle->pCfgdata,handle->iq.IQ_HSV[0].data + *puVar5, 0x1ab);
            tag = tag + 1;
            puVar5 = puVar5 + 1;
        } while (tag != 0x3d2);
        cfg_getcfg_info_byenum(handle->IqDbgBuf,DBG_IQ_ITP_HSV,NULL,&info);
        pIVar1 = handle->doIPInterp + 0x38f;
        do
        {
            pIVar2 = pIVar1 + 1;
            *pIVar1 = IQ_OFF;
            pIVar1 = pIVar2;
        } while (pIVar2 != handle->doIPInterp + 0x3d3);
        pMVar4 = handle->iq_interp.interEn.data + 0x218;
        if (handle->iq_interp.interEn.data[0x218] == 1)
        {
            pIVar1 = handle->doIPInterp + 0x390;
            do
            {
                pMVar4 = pMVar4 + 1;
                *pIVar1 = (u32)*pMVar4;
                pIVar1 = pIVar1 + 1;
            } while (pMVar4 != handle->iq_interp.interEn.data + 0x25a);
        }
    }
    IQ_INTERPA_HSV(handle,pInter,isoind,cctind,mode);
    para = &handle->iq_sub.IQ_HSV;
    IQ_DOINTER_HSV(handle,pInter,handle->iq_interp.interEn.data + 0x218,para,handle->IqDbgBuf);
    IQ_HSV_Update_Iqsub_ByIso(handle,pInter,isoind,cctind);
    MVar3 = handle->iq_sub.IQ_HSV.data[0x14a];
    if (MVar3 != '?')
        MVar3 = 20;
    handle->iq_sub.IQ_HSV.data[0xb5] = MVar3;
    IspRegSetHSV(handle,para);
    CamOsMemRelease(pInter);
    return 0;
}

int IQ_SET_INIT(iq_handle_t *handle, MS_U8 mode)
{
    int i;

    if (mode == IQ_OP_STOP)
        return -1;
    if (mode == IQ_OP_TUN) {
        for (i = 0; i < IQ_NUM(INIT); i++)
            IQ_Get_cfgdata(handle->IqDbgBuf, DBG_IQ_INIT_START + 1 + i, handle->pCfgdata,
                           handle->iq.IQ_INIT[0].data + iq_INIT_offset[i], sizeof(IQ_INIT_CFG));
    }
    IspRegSetINIT(handle);
    return 0;
}

int IQ_PARSE_ITP(iq_handle_t *handle, MS_U8 mode)
{
    int i;

    for (i = 0; i < IQ_NUM(ITP); i++)
        IQ_Get_cfgdata(handle->IqDbgBuf, DBG_IQ_ITP_START + 1 + i, handle->pCfgdata,
                       handle->iq_interp.interEn.data + iq_ITP_offset[i], sizeof(IQ_ITP_CFG));
    return 0;
}

int IQ_SET_ITP(iq_handle_t *handle, MS_U8 mode)
{
    unsigned int i;

    if (mode == IQ_OP_STOP)
        return -1;
    if (mode == IQ_OP_TUN)
        IQ_PARSE_ITP(handle, mode);
    handle->iq_interp.inter3a = 0;
    handle->iq_interp.inter3a_step = 20;
    for (i = 0; i < IQ_NUM(ITP); i++)
        handle->iq_interp.inter3a += handle->iq_interp.interEn.data[iq_ITP_offset[i]];
    IQ_ITP(handle, CCM)[0] = 1;
    IQ_ITP(handle, CCM)[DBG_IQ_CCM_COEFF - DBG_IQ_CCM_START] = 1;
    return 0;
}

int IQ_Patch_DECOMP(iq_handle_t *handle)
{
    return 0;
}

int IQ_Patch_BNR(iq_handle_t *handle)
{
    return 0;
}

int IQ_Patch_NR3D_calc_noise_profile(iq_handle_t *handle, int id)
{
    return 0;
}

void IQ_Patch_NR3D_calc_motion_th_gain(iq_handle_t *handle, int id, int isoind)
{
    MS_U8 *pMVar1;
    u8 bVar2;
    u8 bVar3;
    u16 uVar4;
    short sVar5;
    MS_U32 *pMVar6;
    int iVar7;
    u16 uVar8;
    IQNoiseEst_t *pIVar9;
    u32 uVar10;
    MS_U32 MVar11;
    u32 uVar12;
    u32 uVar13;
    MS_U32 MVar14;
    u32 uVar15;
    u32 uVar16;

    MS_U8(*paMVar17) [12];
    int iVar18;
    MS_U8 *pMVar19;
    MS_U8 *pMVar20;
    MS_U8(*local_6c) [12];
    MS_U8 *local_68;
    MS_U8 *local_64;
    MS_U8 *local_60;
    MS_U8 *local_5c;
    MS_U8 *local_58;
    u32 local_54;
    u32 local_50;
    if (isoind == 0)
    {
        iVar18 = 0;
    }
    else
        iVar18 = isoind + -1;
    if (id != 0)
        return;
    pIVar9 = handle->IqInput->pNE0;
    if (handle->IqInput->nMode == IQ_MODE_HDR)
    {
        local_5c = handle->iq_sub.IQ_NR3D.data + 0x3d0;
        pMVar20 = handle->iq_sub.IQ_NR3D.data + 0x370;
        local_68 = handle->iq_sub.IQ_NR3D.data + 0x388;
        local_58 = handle->iq_sub.IQ_NR3D.data + 0x3a0;
        local_64 = handle->iq_sub.IQ_NR3D.data + 0x3b8;
        local_60 = handle->iq_sub.IQ_NR3D.data + 1000;
    }
    else
    {
        local_5c = handle->iq_sub.IQ_NR3D.data + 0x340;
        pMVar20 = handle->iq_sub.IQ_NR3D.data + 0x2e0;
        local_68 = handle->iq_sub.IQ_NR3D.data + 0x2f8;
        local_58 = handle->iq_sub.IQ_NR3D.data + 0x310;
        local_64 = handle->iq_sub.IQ_NR3D.data + 0x328;
        local_60 = handle->iq_sub.IQ_NR3D.data + 0x358;
    }
    bVar2 = handle->iq_sub.IQ_NR3D.data[0x403];
    local_54 = (u32)handle->iq_sub.IQ_NR3D.data[0x400];
    local_50 = (u32)*(u16 *)(handle->iq_sub.IQ_NR3D.data + 0x401);
    uVar13 = (u32)*(u16 *)(handle->iq_sub.IQ_NR3D.data + 0x404);
    if (pIVar9->dummy0 == 0xdb01)
    {
        uVar8 = pIVar9->dummy1;
        local_54 = (u32)(uVar8 >> 8);
        local_50 = uVar8 & 0xff;
    }
    if (handle->IQAPI20.DUMMY.enOpType == E_SS_IQ_OP_TYP_AUTO)
    {
        uVar10 = (u32)handle->IQAPI20.DUMMY.stAuto.stParaAPI[iVar18].s16Dummy2[0];
        if ((int)uVar10 < 0)
        {
            MVar11 = 0x40;
        }
        else
        {
            if (0xfe < (int)uVar10)
                uVar10 = 0xff;
            MVar11 = uVar10 & 0xff;
        }
        uVar10 = (u32)handle->IQAPI20.DUMMY.stAuto.stParaAPI[isoind].s16Dummy2[0];
        if ((int)uVar10 < 0)
        {
            MVar14 = 0x40;
        }
        else
        {
            if (0xfe < (int)uVar10)
                uVar10 = 0xff;
            MVar14 = uVar10 & 0xff;
        }
        pMVar6 = handle->iq_info3a.GainTbl;
        MVar11 = IQ_para_inter(0,1,handle->iq_info3a.iq_step_now,pMVar6[iVar18],pMVar6[isoind],MVar11, MVar14);
        bVar3 = (u8)MVar11;
    }
    else
    {
        sVar5 = handle->IQAPI20.DUMMY.stManual.stParaAPI.s16Dummy2[0];
        if (sVar5 < 0)
        {
            uVar10 = 0x40;
            goto LAB_6004b976;
        }
        if (0xfe < sVar5)
            sVar5 = 0xff;
        bVar3 = (u8)sVar5;
    }
    uVar10 = (u32)bVar3;
LAB_6004b976:
    pMVar20 = pMVar20 + -2;
    local_6c = handle->ne0.cal_motion_gain + iVar18;
    local_68 = local_68 + -2;
    local_58 = local_58 + -2;
    local_64 = local_64 + -2;
    local_60 = local_60 + -2;
    local_5c = local_5c + -2;
    paMVar17 = handle->ne0.cal_motion_gain + isoind;
    pMVar19 = handle->iq_sub.IQ_NR3D.data + 100;
    do
    {
        pMVar6 = handle->iq_info3a.GainTbl;
        MVar11 = IQ_para_inter(0,1,handle->iq_info3a.iq_step_now,pMVar6[iVar18],pMVar6[isoind], (u32)local_6c[0x10][0],(u32)paMVar17[0x10][0]);
        pMVar6 = handle->iq_info3a.GainTbl;
        pMVar1 = *local_6c;
        local_6c = (MS_U8 (*) [12])(*local_6c + 1);
        MVar14 = IQ_para_inter(0,1,handle->iq_info3a.iq_step_now,pMVar6[iVar18],pMVar6[isoind], (u32)*pMVar1,(u32)(*paMVar17)[0]);
        uVar15 = MVar11 & 0xff;
        iVar7 = uVar15 * uVar10 * local_54;
        pMVar20 = pMVar20 + 2;
        uVar12 = iVar7 * (u32)*(u16 *)pMVar20;
        uVar8 = (u16)(uVar12 >> 0x11);
        if (0x3ffe < uVar12 >> 0x11)
            uVar8 = 0x3fff;
        *(u16 *)(pMVar19 + 0xd2) = uVar8;
        local_68 = local_68 + 2;
        uVar12 = uVar15 * local_54 * *(u16 *)local_68 >> 0xb;
        if (0x3ffe < uVar12)
            uVar12 = 0x3fff;
        *(short *)(pMVar19 + 0xea) = (short)uVar12;
        local_58 = local_58 + 2;
        uVar12 = (u32)*(u16 *)local_58 * iVar7;
        iVar7 = uVar15 * (int)(short)uVar10 * (int)(short)(u16)bVar2;
        uVar8 = (u16)(uVar12 >> 0x11);
        if (0x3ffe < uVar12 >> 0x11)
            uVar8 = 0x3fff;
        *(u16 *)(pMVar19 + 0x102) = uVar8;
        uVar12 = iVar7 * (u32)*(u16 *)pMVar20;
        uVar8 = (u16)(uVar12 >> 0x11);
        if (0x3ffe < uVar12 >> 0x11)
            uVar8 = 0x3fff;
        pMVar1 = pMVar19 + 2;
        *(u16 *)pMVar1 = uVar8;
        uVar16 = MVar14 & 0xff;
        uVar12 = (u32)bVar2 * (u32)*(u16 *)local_68 * uVar15 >> 0xb;
        if (0x3ffe < uVar12)
            uVar12 = 0x3fff;
        *(short *)(pMVar19 + 0x1a) = (short)uVar12;
        uVar12 = iVar7 * (u32)*(u16 *)local_58;
        uVar8 = (u16)(uVar12 >> 0x11);
        if (0x3ffe < uVar12 >> 0x11)
            uVar8 = 0x3fff;
        *(u16 *)(pMVar19 + 0x32) = uVar8;
        iVar7 = uVar16 * uVar10 * local_50;
        local_64 = local_64 + 2;
        uVar12 = iVar7 * (u32)*(u16 *)local_64 >> 0x11;
        if (uVar12 < 0x1001)
        {
            if (uVar12 == 0)
                uVar12 = 1;
            uVar12 = ((u32)(0x1000) / (u32)(uVar12));
            uVar4 = (u16)uVar12;
        }
        else
            uVar4 = 1;
        *(u16 *)(pMVar19 + 0x11a) = uVar4;
        uVar12 = (u32)*(u16 *)(local_5c + 2) * uVar16 * local_50 >> 0xb;
        if (uVar12 < 0x1001)
        {
            if (uVar12 == 0)
                uVar12 = 1;
            uVar12 = ((u32)(0x1000) / (u32)(uVar12));
            uVar4 = (u16)uVar12;
        }
        else
            uVar4 = 1;
        *(u16 *)(pMVar19 + 0x132) = uVar4;
        uVar12 = iVar7 * (u32)*(u16 *)(local_60 + 2) >> 0x11;
        if (uVar12 < 0x1001)
        {
            if (uVar12 == 0)
                uVar12 = 1;
            uVar12 = ((u32)(0x1000) / (u32)(uVar12));
            uVar4 = (u16)uVar12;
        }
        else
            uVar4 = 1;
        *(u16 *)(pMVar19 + 0x14a) = uVar4;
        iVar7 = uVar16 * uVar10 * uVar13;
        uVar12 = iVar7 * (u32)*(u16 *)local_64 >> 0x11;
        if (uVar12 < 0x1001)
        {
            if (uVar12 == 0)
                uVar12 = 1;
            uVar12 = ((u32)(0x1000) / (u32)(uVar12));
            uVar4 = (u16)uVar12;
        }
        else
            uVar4 = 1;
        *(u16 *)(pMVar19 + 0x4a) = uVar4;
        local_5c = local_5c + 2;
        uVar12 = uVar13 * uVar16 * (u32)*(u16 *)local_5c >> 0xb;
        if (uVar12 < 0x1001)
        {
            if (uVar12 == 0)
                uVar12 = 1;
            uVar12 = ((u32)(0x1000) / (u32)(uVar12));
            uVar4 = (u16)uVar12;
        }
        else
            uVar4 = 1;
        *(u16 *)(pMVar19 + 0x62) = uVar4;
        local_60 = local_60 + 2;
        uVar12 = iVar7 * (u32)*(u16 *)local_60 >> 0x11;
        if (uVar12 < 0x1001)
        {
            if (uVar12 == 0)
                uVar12 = 1;
            uVar12 = ((u32)(0x1000) / (u32)(uVar12));
            uVar4 = (u16)uVar12;
        }
        else
            uVar4 = 1;
        *(u16 *)(pMVar19 + 0x7a) = uVar4;
        paMVar17 = (MS_U8 (*) [12])(*paMVar17 + 1);
        pMVar19 = pMVar1;
    } while (handle->iq_sub.IQ_NR3D.data + 0x7c != pMVar1);
}

int IQ_Patch_NR3D(iq_handle_t *handle)
{
    MS_U32 MVar1;
    MS_U32 MVar2;
    int iVar3;
    MS_U8 *pMVar4;
    MS_U8 MVar5;
    u16 uVar6;
    MS_U8 *pMVar7;
    MS_U8 *pMVar8;
    MS_U8 *pMVar9;
    int b;
    int b_00;
    u32 uVar10;
    int b_01;
    u32 b_02;
    int b_03;
    u32 uVar11;
    u32 b_04;
    MS_U8 node_tbl[11];

    uVar10 = handle->iq_info3a.iq_ind_now;
    if (handle->NR3D_CALI_NE_LOADED == IQ_OFF)
    {
        pMVar9 = handle->iq_sub.IQ_NR3D.data + 0x1d1;
        pMVar8 = handle->iq_sub.IQ_NR3D.data + 0x1c6;
        if (handle->IqInput->nMode == IQ_MODE_HDR)
        {
            memcpy(node_tbl,"\x02\x02\x02\x03\x03\x04\x05\x05\x05\x05\x05",0xb);
            pMVar4 = node_tbl;
            do
            {
                pMVar7 = pMVar8 + 1;
                *pMVar8 = *pMVar4;
                pMVar4 = pMVar4 + 1;
                pMVar8 = pMVar7;
            } while (pMVar9 != pMVar7);
        }
        else
        {
            memcpy(node_tbl,"\x04\x03\x03\x03\x04\x04\x04\x04\x04\x05\x05",0xb);
            pMVar4 = node_tbl;
            do
            {
                pMVar7 = pMVar8 + 1;
                *pMVar8 = *pMVar4;
                pMVar4 = pMVar4 + 1;
                pMVar8 = pMVar7;
            } while (pMVar9 != pMVar7);
        }
    }
    MVar1 = IQ_DOINTER_TEMP(handle,(u32)handle->IQAPI20.TEMP.stAuto.stParaAPI[handle->ChipTemp_ind_L].u8NR3DRatio[0], (u32)handle->IQAPI20.TEMP.stAuto.stParaAPI[handle->ChipTemp_ind_now].u8NR3DRatio[0], (u32)handle->IQAPI20.TEMP.stManual.stParaAPI.u8NR3DRatio[0],0x32);
    MVar2 = IQ_DOINTER_TEMP(handle,(u32)handle->IQAPI20.TEMP.stAuto.stParaAPI[handle->ChipTemp_ind_L].u8NR3DRatio[1], (u32)handle->IQAPI20.TEMP.stAuto.stParaAPI[handle->ChipTemp_ind_now].u8NR3DRatio[1], (u32)handle->IQAPI20.TEMP.stManual.stParaAPI.u8NR3DRatio[1],0x32);
    uVar11 = (MVar1 & 0xff) * (u32)handle->iq_sub.IQ_NR3D.data[0x400];
    if (uVar11 < 0x3200)
    {
        MVar5 = (MS_U8)(((u32)((u64)uVar11 * 0x51eb851f >> 0x20) & 0xfff) >> 4);
    }
    else
        MVar5 = 0xff;
    handle->iq_sub.IQ_NR3D.data[0x400] = MVar5;
    uVar11 = (u32)*(u16 *)(handle->iq_sub.IQ_NR3D.data + 0x401) * (MVar2 & 0xff);
    if (uVar11 < 0x7ce3e)
    {
        uVar6 = (u16)(((u32)((u64)uVar11 * 0x51eb851f >> 0x20) & 0xfffff) >> 4);
    }
    else
        uVar6 = 0x27f6;
    *(u16 *)(handle->iq_sub.IQ_NR3D.data + 0x401) = uVar6;
    if (handle->NR3D_CALI_NE_ENABLE != IQ_OFF)
        IQ_Patch_NR3D_calc_motion_th_gain(handle,0,uVar10 & 0xff);
    b_04 = (u32)*(u16 *)(handle->iq_sub.IQ_NR3D.data + 0x282);
    b_02 = (u32)*(u16 *)(handle->iq_sub.IQ_NR3D.data + 0x264);
    iVar3 = ((int)(b_04 << 10) / (int)(b_02));
    uVar10 = (u32)*(u16 *)(handle->iq_sub.IQ_NR3D.data + 0x1e8);
    uVar11 = (u32)*(u16 *)(handle->iq_sub.IQ_NR3D.data + 0x206);
    *(short *)(handle->iq_sub.IQ_NR3D.data + 0x2a0) = (short)iVar3;
    iVar3 = ((int)(uVar11 << 10) / (int)(uVar10));
    *(short *)(handle->iq_sub.IQ_NR3D.data + 0x224) = (short)iVar3;
    iVar3 = ((int)(b_02 << 10) / (int)(b_04));
    *(short *)(handle->iq_sub.IQ_NR3D.data + 0x2c0) = (short)iVar3;
    iVar3 = ((int)(uVar10 << 10) / (int)(uVar11));
    *(short *)(handle->iq_sub.IQ_NR3D.data + 0x244) = (short)iVar3;
    pMVar8 = handle->iq_sub.IQ_NR3D.data + 0x1e8;
    do
    {
        pMVar9 = pMVar8 + 2;
        iVar3 = ((int)(((u32)*(u16 *)(pMVar8 + 0x9c) - (u32)*(u16 *)(pMVar8 + 0x9a)) * 0x400) / (int)((u32)*(u16 *)(pMVar8 + 0x7e) - (u32)*(u16 *)(pMVar8 + 0x7c)));
        *(u16 *)(pMVar8 + 0xba) = (u16)iVar3;
        iVar3 = ((int)(((u32)*(u16 *)(pMVar8 + 0x20) - (u32)*(u16 *)(pMVar8 + 0x1e)) * 0x400) / (int)((u32)*(u16 *)(pMVar8 + 2) - (u32)*(u16 *)pMVar8));
        *(u16 *)(pMVar8 + 0x3e) = (u16)iVar3;
        iVar3 = ((int)(((u32)*(u16 *)(pMVar8 + 0x7e) - (u32)*(u16 *)(pMVar8 + 0x7c)) * 0x400) / (int)((u32)*(u16 *)(pMVar8 + 0x9c) - (u32)*(u16 *)(pMVar8 + 0x9a)));
        *(u16 *)(pMVar8 + 0xda) = (u16)iVar3;
        iVar3 = ((int)(((u32)*(u16 *)pMVar9 - (u32)*(u16 *)pMVar8) * 0x400) / (int)((u32)*(u16 *)(pMVar8 + 0x20) - (u32)*(u16 *)(pMVar8 + 0x1e)));
        *(u16 *)(pMVar8 + 0x5e) = (u16)iVar3;
        pMVar8 = pMVar9;
    } while (handle->iq_sub.IQ_NR3D.data + 0x204 != pMVar9);
    b_03 = 0x200 - (u32)*(u16 *)(handle->iq_sub.IQ_NR3D.data + 0x29e);
    b_01 = 0x200 - (u32)*(u16 *)(handle->iq_sub.IQ_NR3D.data + 0x280);
    iVar3 = ((int)(b_03 * 0x400) / (int)(b_01));
    b_00 = 0x3ff - (u32)*(u16 *)(handle->iq_sub.IQ_NR3D.data + 0x222);
    b = 0x3ff - (u32)*(u16 *)(handle->iq_sub.IQ_NR3D.data + 0x204);
    *(short *)(handle->iq_sub.IQ_NR3D.data + 0x2be) = (short)iVar3;
    iVar3 = ((int)(b_00 * 0x400) / (int)(b));
    *(short *)(handle->iq_sub.IQ_NR3D.data + 0x242) = (short)iVar3;
    iVar3 = ((int)(b_01 * 0x400) / (int)(b_03));
    *(short *)(handle->iq_sub.IQ_NR3D.data + 0x2de) = (short)iVar3;
    iVar3 = ((int)(b * 0x400) / (int)(b_00));
    *(short *)(handle->iq_sub.IQ_NR3D.data + 0x262) = (short)iVar3;
    return 0;
}

int IQ_Patch_NR3D_P1(iq_handle_t *handle)
{
    return 0;
}

int IQ_Patch_FPN(iq_handle_t *handle)
{
    return 0;
}

int IQ_Patch_FPN_P1(iq_handle_t *handle)
{
    return 0;
}

int IQ_Patch_DOBC(iq_handle_t *handle)
{
    u16 uVar1;
    u16 uVar2;
    MS_U32 MVar3;
    int iVar4;
    u32 uVar5;
    int iVar6;
    u16 uVar7;
    u32 uVar8;
    u32 uVar9;

    uVar7 = 0;
    MVar3 = IQ_DOINTER_TEMP(handle,(int)handle->IQAPI20.TEMP.stAuto.stParaAPI [handle->ChipTemp_ind_L].s16ObcOffset, (int)handle->IQAPI20.TEMP.stAuto.stParaAPI[handle->ChipTemp_ind_now]. s16ObcOffset, (int)handle->IQAPI20.TEMP.stManual.stParaAPI.s16ObcOffset,0);
    iVar6 = (int)(short)MVar3;
    iVar4 = (int)(short)MVar3 + (u32)*(u16 *)(handle->iq_sub.IQ_DOBC.data + 3);
    if (-1 < iVar4)
    {
        if (0xfffe < iVar4)
            iVar4 = 0xffff;
        uVar7 = (u16)iVar4;
    }
    uVar1 = *(u16 *)(handle->iq_sub.IQ_DOBC.data + 5);
    *(u16 *)(handle->iq_sub.IQ_DOBC.data + 3) = uVar7;
    iVar4 = (u32)uVar1 + iVar6;
    if (iVar4 < 0)
    {
        uVar7 = 0;
    }
    else
    {
        if (0xfffe < iVar4)
            iVar4 = 0xffff;
        uVar7 = (u16)iVar4;
    }
    *(u16 *)(handle->iq_sub.IQ_DOBC.data + 5) = uVar7;
    iVar4 = (u32)*(u16 *)(handle->iq_sub.IQ_DOBC.data + 7) + iVar6;
    if (iVar4 < 0)
    {
        uVar7 = 0;
    }
    else
    {
        if (0xfffe < iVar4)
            iVar4 = 0xffff;
        uVar7 = (u16)iVar4;
    }
    uVar1 = *(u16 *)(handle->iq_sub.IQ_DOBC.data + 9);
    *(u16 *)(handle->iq_sub.IQ_DOBC.data + 7) = uVar7;
    iVar6 = (u32)uVar1 + iVar6;
    if (iVar6 < 0)
    {
        uVar7 = 0;
    }
    else
    {
        if (0xfffe < iVar6)
            iVar6 = 0xffff;
        uVar7 = (u16)iVar6;
    }
    *(u16 *)(handle->iq_sub.IQ_DOBC.data + 9) = uVar7;
    if (handle->AWBCalidata.bIsApplied == 1)
    {
        uVar9 = handle->AWBCalidata.u32GRatio;
        uVar5 = (u32)*(u16 *)(handle->iq_sub.IQ_DOBC.data + 0xb) * handle->AWBCalidata.u32RRatio ;
        uVar8 = (u32)*(u16 *)(handle->iq_sub.IQ_DOBC.data + 0x11) * handle->AWBCalidata.u32BRatio;
        if (handle->AWBCalidata.uBrightnessCaliMode == 1)
        {
            uVar1 = *(u16 *)(handle->iq_sub.IQ_DOBC.data + 0xd);
            uVar2 = *(u16 *)(handle->iq_sub.IQ_DOBC.data + 0xf);
            *(short *)(handle->iq_sub.IQ_DOBC.data + 0xb) = (short)(uVar5 >> 10);
            *(short *)(handle->iq_sub.IQ_DOBC.data + 0x11) = (short)(uVar8 >> 10);
            *(short *)(handle->iq_sub.IQ_DOBC.data + 0xd) = (short)(uVar9 * uVar1 >> 10);
            *(short *)(handle->iq_sub.IQ_DOBC.data + 0xf) = (short)(uVar9 * uVar2 >> 10);
        }
        else
        {
            uVar5 = ((u32)(uVar5) / (u32)(uVar9));
            *(short *)(handle->iq_sub.IQ_DOBC.data + 0xb) = (short)uVar5;
            uVar5 = ((u32)(uVar8) / (u32)(uVar9));
            *(short *)(handle->iq_sub.IQ_DOBC.data + 0x11) = (short)uVar5;
        }
        uVar5 = (u32)*(u16 *)(handle->iq_sub.IQ_DOBC.data + 0xb);
        uVar8 = (u32)*(u16 *)(handle->iq_sub.IQ_DOBC.data + 0xd);
        uVar9 = (u32)*(u16 *)(handle->iq_sub.IQ_DOBC.data + 0xf);
        if (uVar8 <= uVar5)
            uVar5 = uVar8;
        if (0x3ff < uVar5)
            uVar5 = 0x400;
        if (uVar9 <= uVar5)
            uVar5 = uVar9;
        uVar8 = (u32)*(u16 *)(handle->iq_sub.IQ_DOBC.data + 0x11);
        if (uVar5 <= uVar8)
            uVar8 = uVar5;
        if (uVar8 != 0x400)
        {
            iVar4 = 7;
            do
            {
                uVar1 = iq_DOBC_offset[iVar4];
                iVar4 = iVar4 + 1;
                iVar6 = ((int)((u32)*(u16 *)(handle->iq_sub.IQ_DOBC.data + uVar1) << 10) / (int)(uVar8));
                *(short *)(handle->iq_sub.IQ_DOBC.data + uVar1) = (short)iVar6;
            } while (iVar4 != 0xb);
        }
    }
    return 0;
}

int IQ_Patch_OBC_P1(iq_handle_t *handle)
{
    u16 uVar1;
    u16 uVar2;
    MS_U32 MVar3;
    int iVar4;
    u32 uVar5;
    int iVar6;
    u16 uVar7;
    u32 uVar8;
    u32 uVar9;

    uVar7 = 0;
    MVar3 = IQ_DOINTER_TEMP(handle,(int)handle->IQAPI20.TEMP.stAuto.stParaAPI [handle->ChipTemp_ind_L].s16ObcOffset, (int)handle->IQAPI20.TEMP.stAuto.stParaAPI[handle->ChipTemp_ind_now]. s16ObcOffset, (int)handle->IQAPI20.TEMP.stManual.stParaAPI.s16ObcOffset,0);
    iVar6 = (int)(short)MVar3;
    iVar4 = (int)(short)MVar3 + (u32)*(u16 *)(handle->iq_sub.IQ_OBC_P1.data + 2);
    if (-1 < iVar4)
    {
        if (0xfffe < iVar4)
            iVar4 = 0xffff;
        uVar7 = (u16)iVar4;
    }
    uVar1 = *(u16 *)(handle->iq_sub.IQ_OBC_P1.data + 4);
    *(u16 *)(handle->iq_sub.IQ_OBC_P1.data + 2) = uVar7;
    iVar4 = (u32)uVar1 + iVar6;
    if (iVar4 < 0)
    {
        uVar7 = 0;
    }
    else
    {
        if (0xfffe < iVar4)
            iVar4 = 0xffff;
        uVar7 = (u16)iVar4;
    }
    *(u16 *)(handle->iq_sub.IQ_OBC_P1.data + 4) = uVar7;
    iVar4 = (u32)*(u16 *)(handle->iq_sub.IQ_OBC_P1.data + 6) + iVar6;
    if (iVar4 < 0)
    {
        uVar7 = 0;
    }
    else
    {
        if (0xfffe < iVar4)
            iVar4 = 0xffff;
        uVar7 = (u16)iVar4;
    }
    uVar1 = *(u16 *)(handle->iq_sub.IQ_OBC_P1.data + 8);
    *(u16 *)(handle->iq_sub.IQ_OBC_P1.data + 6) = uVar7;
    iVar6 = (u32)uVar1 + iVar6;
    if (iVar6 < 0)
    {
        uVar7 = 0;
    }
    else
    {
        if (0xfffe < iVar6)
            iVar6 = 0xffff;
        uVar7 = (u16)iVar6;
    }
    *(u16 *)(handle->iq_sub.IQ_OBC_P1.data + 8) = uVar7;
    if (handle->AWBCalidata.bIsApplied == 1)
    {
        uVar9 = handle->AWBCalidata.u32GRatio;
        uVar5 = (u32)*(u16 *)(handle->iq_sub.IQ_OBC_P1.data + 10) * handle->AWBCalidata.u32RRatio;
        uVar8 = (u32)*(u16 *)(handle->iq_sub.IQ_OBC_P1.data + 0x10) * handle->AWBCalidata.u32BRatio;
        if (handle->AWBCalidata.uBrightnessCaliMode == 1)
        {
            uVar1 = *(u16 *)(handle->iq_sub.IQ_OBC_P1.data + 0xc);
            uVar2 = *(u16 *)(handle->iq_sub.IQ_OBC_P1.data + 0xe);
            *(short *)(handle->iq_sub.IQ_OBC_P1.data + 10) = (short)(uVar5 >> 10);
            *(short *)(handle->iq_sub.IQ_OBC_P1.data + 0x10) = (short)(uVar8 >> 10);
            *(short *)(handle->iq_sub.IQ_OBC_P1.data + 0xc) = (short)(uVar9 * uVar1 >> 10);
            *(short *)(handle->iq_sub.IQ_OBC_P1.data + 0xe) = (short)(uVar9 * uVar2 >> 10);
        }
        else
        {
            uVar5 = ((u32)(uVar5) / (u32)(uVar9));
            *(short *)(handle->iq_sub.IQ_OBC_P1.data + 10) = (short)uVar5;
            uVar5 = ((u32)(uVar8) / (u32)(uVar9));
            *(short *)(handle->iq_sub.IQ_OBC_P1.data + 0x10) = (short)uVar5;
        }
        uVar5 = (u32)*(u16 *)(handle->iq_sub.IQ_OBC_P1.data + 10);
        uVar8 = (u32)*(u16 *)(handle->iq_sub.IQ_OBC_P1.data + 0xc);
        uVar9 = (u32)*(u16 *)(handle->iq_sub.IQ_OBC_P1.data + 0xe);
        if (uVar8 <= uVar5)
            uVar5 = uVar8;
        if (0x3ff < uVar5)
            uVar5 = 0x400;
        if (uVar9 <= uVar5)
            uVar5 = uVar9;
        uVar8 = (u32)*(u16 *)(handle->iq_sub.IQ_OBC_P1.data + 0x10);
        if (uVar5 <= uVar8)
            uVar8 = uVar5;
        if (uVar8 != 0x400)
        {
            iVar4 = 6;
            do
            {
                uVar1 = iq_OBC_P1_offset[iVar4];
                iVar4 = iVar4 + 1;
                iVar6 = ((int)((u32)*(u16 *)(handle->iq_sub.IQ_OBC_P1.data + uVar1) << 10) / (int)(uVar8)) ;
                *(short *)(handle->iq_sub.IQ_OBC_P1.data + uVar1) = (short)iVar6;
            } while (iVar4 != 10);
        }
    }
    return 0;
}

int IQ_Patch_OBC_P2(iq_handle_t *handle)
{
    return 0;
}

int IQ_Patch_GAMA_16to16_ISP(iq_handle_t *handle)
{
    return 0;
}

int IQ_Patch_GAMA_C2C_P1_ISP(iq_handle_t *handle)
{
    return 0;
}

int IQ_Patch_LSC(iq_handle_t *handle)
{
    MSTAR_IQ_SUB *iq_sub = &handle->iq_sub;
    int i;
    MS_U32 cct_alsc = handle->iq_info3a.cct_ind_alsc_now;
    int nBV = handle->IqInput->nBV;
    MS_U8 RatioByBv;
    MS_U8 RRatioByCct, GRatioByCct, BRatioByCct;
    MS_U16 RRatioTotal, GRatioTotal, BRatioTotal;
    INTP_LUT_IQ tbl;

    if (handle->IQAPI20.LSC_CTRL.bEnable == E_SS_IQ_TRUE) {
        CamOsMemcpy(&tbl, &handle->IQAPI20.LSC_CTRL.RatioByBv, sizeof(INTP_LUT_IQ));
        RatioByBv = Interp_LUT_IQ(tbl, nBV);
        RRatioByCct = handle->IQAPI20.LSC_CTRL.u8RRatioByCct[cct_alsc];
        GRatioByCct = handle->IQAPI20.LSC_CTRL.u8GRatioByCct[cct_alsc];
        BRatioByCct = handle->IQAPI20.LSC_CTRL.u8BRatioByCct[cct_alsc];
        RRatioTotal = (RatioByBv * RRatioByCct) >> 7;
        GRatioTotal = (RatioByBv * GRatioByCct) >> 7;
        BRatioTotal = (RatioByBv * BRatioByCct) >> 7;
        for (i = 0; i < 32; i++) {
            IQ_U16(iq_sub->IQ_LSC, LSC, DBG_IQ_LSC_R_GAIN_TABLE)[i] =
                (RRatioTotal * IQ_U16(iq_sub->IQ_LSC, LSC, DBG_IQ_LSC_R_GAIN_TABLE)[i] + 64) >> 7;
            IQ_U16(iq_sub->IQ_LSC, LSC, DBG_IQ_LSC_G_GAIN_TABLE)[i] =
                (GRatioTotal * IQ_U16(iq_sub->IQ_LSC, LSC, DBG_IQ_LSC_G_GAIN_TABLE)[i] + 64) >> 7;
            IQ_U16(iq_sub->IQ_LSC, LSC, DBG_IQ_LSC_B_GAIN_TABLE)[i] =
                (BRatioTotal * IQ_U16(iq_sub->IQ_LSC, LSC, DBG_IQ_LSC_B_GAIN_TABLE)[i] + 64) >> 7;
        }
    }
    return 0;
}

int IQ_Patch_LSC_P1(iq_handle_t *handle)
{
    return 0;
}

int IQ_Patch_ALSC(iq_handle_t *handle)
{
    MS_U8 *pMVar1;
    MS_U8 UniformLineTH;
    MS_U16 ComplexTH;
    u16 uVar2;
    MS_U8 MVar3;
    u32 uVar4;
    ISPAESample1_t *tAvgs;
    u32 uVar5;
    u32 uVar6;
    int iVar7;
    u8 bVar8;
    short sVar9;
    MS_S32 XX;
    u32 uVar10;
    MS_U8 *pMVar11;
    ALSCAdjState AVar12;
    MS_U32 MVar13;
    IqInput_t *pIVar14;
    u32 uVar15;
    u32 uVar16;
    u32 uVar17;
    int iVar18;
    u32 uVar19;
    int iStack_fc;
    MS_U16 RCurr;
    MS_U16 BCurr;
    char *State[8];
    INTP_LUT_IQ tbl;

    MVar13 = handle->iq_info3a.cct_ind_alsc_now;
    XX = handle->IqInput->nBV;
    State[0] = "SHADING_CHK";
    State[1] = "COMPLEX_PAUSE";
    State[2] = "COMPLEX_WATCH";
    State[3] = "STABLE_PAUSE";
    State[4] = "STABLE_WATCH";
    State[5] = "NO_IMPROVE_PAUSE";
    State[6] = "STATE_ERR";
    State[7] = "STATE_TESTING";
    handle->uALSCTblW = handle->iq_sub.IQ_ALSC.data[7] + 1;
    handle->uALSCTblH = handle->iq_sub.IQ_ALSC.data[8] + 1;
    if (handle->IQAPI20.ALSC_CTRL.bEnable == E_SS_IQ_TRUE)
    {
        CamOsMemcpy(&tbl,&handle->IQAPI20.ALSC_CTRL.RatioByBv,0x84);
        uVar4 = Interp_LUT_IQ(tbl,XX);
        uVar4 = uVar4 & 0xff;
        uVar10 = (int)(uVar4 * handle->IQAPI20.ALSC_CTRL.u8RRatioByCct[MVar13]) >> 7;
        uVar15 = (int)(uVar4 * handle->IQAPI20.ALSC_CTRL.u8GRatioByCct[MVar13]) >> 7;
        uVar4 = (int)(handle->IQAPI20.ALSC_CTRL.u8BRatioByCct[MVar13] * uVar4) >> 7;
        pMVar11 = handle->iq_sub.IQ_ALSC.data + 0x42;
        for (iStack_fc = 0; iVar18 = (int)(short)(u16)handle->uALSCTblW * (int)(short)(u16)handle->uALSCTblH, iVar18 - iStack_fc != 0 && iStack_fc <= iVar18; iStack_fc = iStack_fc + 1)
        {
            uVar16 = (u32)*(u16 *)(pMVar11 + 0x398);
            uVar6 = (u32)*(u16 *)(pMVar11 + 2);
            uVar17 = (u32)*(u16 *)(pMVar11 + 0x72e);
            uVar19 = uVar16;
            if (uVar6 <= uVar16)
                uVar19 = uVar6;
            if (uVar17 <= uVar19)
                uVar19 = uVar17;
            uVar5 = ((int)(uVar6 << 10) / (int)(uVar19));
            uVar16 = ((int)(uVar16 << 10) / (int)(uVar19));
            uVar19 = ((int)(uVar17 << 10) / (int)(uVar19));
            if (uVar10 < 0x1c)
            {
                iVar18 = ((int)(uVar10 * ((uVar5 & 0xffff) - 0x400)) / (int)(0x1c));
                sVar9 = (short)iVar18 + 0x400;
            }
            else
                sVar9 = (short)uVar5 + (short)((int)((uVar10 - 0x1c) * (uVar6 - (uVar5 & 0xffff)) + 0x40) / 100);
            *(short *)(pMVar11 + 2) = sVar9;
            if (uVar15 < 0x1c)
            {
                iVar18 = ((int)(uVar15 * ((uVar16 & 0xffff) - 0x400)) / (int)(0x1c));
                sVar9 = (short)iVar18 + 0x400;
            }
            else
                sVar9 = (short)uVar16 + (short)((int)((uVar15 - 0x1c) * ((u32)*(u16 *)(pMVar11 + 0x398) - (uVar16 & 0xffff)) + 0x40) / 100 );
            *(short *)(pMVar11 + 0x398) = sVar9;
            if (uVar4 < 0x1c)
            {
                iVar18 = ((int)(uVar4 * ((uVar19 & 0xffff) - 0x400)) / (int)(0x1c));
                sVar9 = (short)iVar18 + 0x400;
            }
            else
                sVar9 = (short)uVar19 + (short)((int)((uVar4 - 0x1c) * ((u32)*(u16 *)(pMVar11 + 0x72e) - (uVar19 & 0xffff)) + 0x40) / 100 );
            *(short *)(pMVar11 + 0x72e) = sVar9;
            pMVar11 = pMVar11 + 2;
        }
    }
    if (handle->IQAPI20.ALSC_ADJ.bEnable != E_SS_IQ_TRUE)
    {
        handle->ALSC_adj.ALSCInit = 0;
        return 0;
    }
    CamOsMemcpy(&tbl,&handle->IQAPI20.ALSC_ADJ.GlobalStrengthByBv,0x84);
    uVar4 = Interp_LUT_IQ(tbl,XX);
    bVar8 = handle->IQAPI20.ALSC_ADJ.u8CheckRange;
    ComplexTH = handle->IQAPI20.ALSC_ADJ.u16ComplexTH;
    MVar3 = handle->IQAPI20.ALSC_ADJ.u8DebugLevel;
    if (0xf < bVar8)
        bVar8 = 0x10;
    UniformLineTH = handle->IQAPI20.ALSC_ADJ.u8UniformLineTH;
    if (bVar8 < 8)
        bVar8 = 8;
    if (handle->ALSC_adj.ALSCInit == 0)
    {
        handle->ALSC_adj.ALSCState = SHADING_CHK;
        handle->ALSC_adj.AdjustRatioR = 0x100;
        handle->ALSC_adj.AdjustRatioB = 0x100;
        handle->ALSC_adj.ComplexCount = 0;
        handle->ALSC_adj.NoImproveCount = 0;
        handle->ALSC_adj.LastRatioR = 0xffff;
        handle->ALSC_adj.LastRatioB = 0xffff;
        handle->ALSC_adj.ALSCInit = 1;
        handle->ALSC_adj.InverseR = 0;
        handle->ALSC_adj.InverseB = 0;
        handle->ALSC_adj.LastStableFcount = 30;
        handle->ALSC_adj.StableCount = 0;
    }
    pIVar14 = handle->IqInput;
    tAvgs = (ISPAESample1_t *)pIVar14->tAvgs;
    if (tAvgs == NULL)
    {
        handle->ALSC_adj.ALSCState = STATE_ERR;
        if (MVar3 != 1)
        {
        LAB_0005c9a4:
            if (pIVar14->tAvgs == NULL)
            {
                handle->ALSC_adj.AdjustRatioR = (MS_U16)(((u32)handle->ALSC_adj.AdjustRatioR * 9 + 0x100) / 10);
                handle->ALSC_adj.AdjustRatioB = (MS_U16)(((u32)handle->ALSC_adj.AdjustRatioB * 9 + 0x100) / 10);
                goto LAB_0005c65e;
            }
            goto LAB_0005c8f4;
        }
    LAB_0005c396:
        handle->ALSC_adj.ALSCState = STATE_TESTING;
    LAB_0005c39c:
        Check_Shading_Performance((ISPAESample1_t *)pIVar14->tAvgs,handle->R_V,handle->B_V,handle->R_H,handle->B_H, &RCurr,&BCurr,ComplexTH,bVar8,1,handle->frameCnt,UniformLineTH, handle->UlineRatio);
        handle->ALSC_adj.AdjustRatioR = 0x100;
        handle->ALSC_adj.AdjustRatioB = 0x100;
    }
    else
    {
        if (MVar3 == 1)
            goto LAB_0005c396;
        switch (handle->ALSC_adj.ALSCState)
        {
            case SHADING_CHK:
                MVar3 = Check_Shading_Performance(tAvgs,handle->R_V,handle->B_V,handle->R_H,handle->B_H,&RCurr,&BCurr, ComplexTH,bVar8,MVar3,handle->frameCnt,UniformLineTH,handle->UlineRatio);
                if (MVar3 == 1)
                {
                    uVar2 = handle->ALSC_adj.LastRatioR;
                    if (uVar2 != 0xffff)
                    {
                        if (RCurr < 0x101)
                        {
                            if (RCurr == 0x100)
                            {
                                handle->ALSC_adj.StableCount = handle->ALSC_adj.StableCount + 1;
                                goto LAB_0005c600;
                            }
                            if ((uVar2 <= RCurr) || (handle->ALSC_adj.InverseR != 2))
                                handle->ALSC_adj.AdjustRatioR = handle->ALSC_adj.AdjustRatioR + 1;
                            MVar3 = 2;
                        }
                        else
                        {
                            if ((RCurr <= uVar2) || (handle->ALSC_adj.InverseR != 1))
                                handle->ALSC_adj.AdjustRatioR = handle->ALSC_adj.AdjustRatioR - 1;
                            MVar3 = 1;
                        }
                        handle->ALSC_adj.InverseR = MVar3;
                    }
                LAB_0005c600:
                    uVar2 = handle->ALSC_adj.LastRatioB;
                    handle->ALSC_adj.LastRatioR = RCurr;
                    if (uVar2 != 0xffff)
                    {
                        if (BCurr < 0x101)
                        {
                            if (BCurr == 0x100)
                            {
                                handle->ALSC_adj.StableCount = handle->ALSC_adj.StableCount + 1;
                                goto LAB_0005c62e;
                            }
                            if ((uVar2 <= BCurr) || (handle->ALSC_adj.InverseB != 2))
                                handle->ALSC_adj.AdjustRatioB = handle->ALSC_adj.AdjustRatioB + 1;
                            MVar3 = 2;
                        }
                        else
                        {
                            if ((BCurr <= uVar2) || (handle->ALSC_adj.InverseB != 1))
                                handle->ALSC_adj.AdjustRatioB = handle->ALSC_adj.AdjustRatioB - 1;
                            MVar3 = 1;
                        }
                        handle->ALSC_adj.InverseB = MVar3;
                    }
                LAB_0005c62e:
                    handle->ALSC_adj.LastRatioB = BCurr;
                }
                else
                {
                    handle->ALSC_adj.LastRatioR = 0xffff;
                    handle->ALSC_adj.LastRatioB = 0xffff;
                    handle->ALSC_adj.InverseR = 0;
                    handle->ALSC_adj.InverseB = 0;
                    handle->ALSC_adj.AdjustRatioR = (MS_U16)(((u32)handle->ALSC_adj.AdjustRatioR * 9 + 0x100) / 10);
                    handle->ALSC_adj.AdjustRatioB = (MS_U16)(((u32)handle->ALSC_adj.AdjustRatioB * 9 + 0x100) / 10);
                    handle->ALSC_adj.ComplexCount = handle->ALSC_adj.ComplexCount + 1;
                }
                pMVar11 = &handle->ALSC_adj.LastStableFcount;
                if (*pMVar11 == 0)
                {
                    if (handle->ALSC_adj.StableCount < 0x20)
                    {
                        if (0xe < handle->ALSC_adj.ComplexCount)
                        {
                            AVar12 = COMPLEX_PAUSE;
                            goto LAB_0005c64e;
                        }
                        bVar8 = handle->ALSC_adj.NoImproveCount + 1;
                        handle->ALSC_adj.NoImproveCount = bVar8;
                        if (bVar8 < 5)
                        {
                            Check_Shading_Init(&handle->ALSC_adj,0);
                            goto LAB_0005c658;
                        }
                        handle->ALSC_adj.ALSCState = NO_IMPROVE_PAUSE;
                        MVar3 = '-';
                    }
                    else
                    {
                        AVar12 = STABLE_PAUSE;
                    LAB_0005c64e:
                        handle->ALSC_adj.ALSCState = AVar12;
                        MVar3 = 15;
                    }
                    handle->ALSC_adj.ALSCSleepCounter = MVar3;
                }
            LAB_0005c658:
                *pMVar11 = *pMVar11 + 0xff;
                goto LAB_0005c65e;
            case COMPLEX_PAUSE:
                MVar3 = handle->ALSC_adj.ALSCSleepCounter + 0xff;
                handle->ALSC_adj.ALSCSleepCounter = MVar3;
                if (MVar3 != 0)
                    goto LAB_0005c65e;
                AVar12 = COMPLEX_WATCH;
                break;
            case COMPLEX_WATCH:
                MVar3 = Check_Shading_Performance(tAvgs,handle->R_V,handle->B_V,handle->R_H,handle->B_H,&RCurr,&BCurr, ComplexTH,bVar8,MVar3,handle->frameCnt,UniformLineTH,handle->UlineRatio);
                if (MVar3 == 1)
                    goto LAB_0005c8f4;
            LAB_0005c906:
                handle->ALSC_adj.ALSCSleepCounter = 15;
                AVar12 = COMPLEX_PAUSE;
                break;
            case STABLE_PAUSE:
                MVar3 = handle->ALSC_adj.ALSCSleepCounter + 0xff;
                handle->ALSC_adj.ALSCSleepCounter = MVar3;
                if (MVar3 != 0)
                    goto LAB_0005c65e;
                AVar12 = STABLE_WATCH;
                break;
            case STABLE_WATCH:
                MVar3 = Check_Shading_Performance(tAvgs,handle->R_V,handle->B_V,handle->R_H,handle->B_H,&RCurr,&BCurr, ComplexTH,bVar8,MVar3,handle->frameCnt,UniformLineTH,handle->UlineRatio);
                if (MVar3 != 1)
                    goto LAB_0005c906;
                if ((2 < RCurr - 0xffU) || (2 < BCurr - 0xffU))
                    goto LAB_0005c8f4;
                handle->ALSC_adj.ALSCSleepCounter = 15;
                AVar12 = STABLE_PAUSE;
                break;
            case NO_IMPROVE_PAUSE:
                MVar3 = handle->ALSC_adj.ALSCSleepCounter + 0xff;
                handle->ALSC_adj.ALSCSleepCounter = MVar3;
                if (MVar3 != 0)
                    goto LAB_0005c65e;
            LAB_0005c8f4:
                handle->ALSC_adj.ALSCState = SHADING_CHK;
                Check_Shading_Init(&handle->ALSC_adj,1);
                goto LAB_0005c65e;
            case STATE_ERR:
                goto LAB_0005c9a4;
            case STATE_TESTING:
                if (MVar3 != 1)
                    goto LAB_0005c8f4;
                goto LAB_0005c39c;
            default:
                goto LAB_0005c65e;
        }
        handle->ALSC_adj.ALSCState = AVar12;
    }
LAB_0005c65e:
    uVar10 = (u32)handle->IQAPI20.ALSC_ADJ.u16MaxAdjustR;
    uVar4 = uVar4 & 0xff;
    uVar15 = (u32)handle->IQAPI20.ALSC_ADJ.u16MinAdjustR;
    iVar18 = 100 - uVar4;
    uVar19 = (u32)handle->IQAPI20.ALSC_ADJ.u16MaxAdjustB;
    if (0x1ff < uVar10)
        uVar10 = 0x200;
    if (uVar10 < 0x100)
        uVar10 = 0x100;
    if (0xff < uVar15)
        uVar15 = 0x100;
    if (uVar15 < 0x80)
        uVar15 = 0x80;
    if (0x1ff < uVar19)
        uVar19 = 0x200;
    if (uVar19 < 0x100)
        uVar19 = 0x100;
    uVar10 = (int)(uVar4 * uVar10 + iVar18 * 0x100) / 100;
    uVar17 = uVar10 & 0xffff;
    uVar15 = (int)(uVar4 * uVar15 + iVar18 * 0x100) / 100;
    uVar6 = (u32)handle->IQAPI20.ALSC_ADJ.u16MinAdjustB;
    if (0xff < uVar6)
        uVar6 = 0x100;
    uVar19 = (int)(uVar4 * uVar19 + iVar18 * 0x100) / 100;
    if (uVar6 < 0x80)
        uVar6 = 0x80;
    uVar6 = (int)(uVar4 * uVar6 + iVar18 * 0x100) / 100;
    if (handle->IQAPI20.ALSC_ADJ.u8DebugLevel == 0xf0)
        CamOsPrintf("%s  %d %d %d %d %d ","IQ_Patch_ALSC", uVar4, uVar17, uVar15 & 0xffff, uVar19 & 0xffff, uVar6 & 0xffff);
    uVar4 = (u32)handle->ALSC_adj.AdjustRatioR;
    if (uVar17 < uVar4)
    {
        handle->ALSC_adj.AdjustRatioR = (MS_U16)uVar10;
    }
    else if (uVar4 < (uVar15 & 0xffff))
        handle->ALSC_adj.AdjustRatioR = (MS_U16)uVar15;
    uVar4 = (u32)handle->ALSC_adj.AdjustRatioB;
    if ((uVar19 & 0xffff) < uVar4)
    {
        handle->ALSC_adj.AdjustRatioB = (MS_U16)uVar19;
    }
    else if (uVar4 < (uVar6 & 0xffff))
        handle->ALSC_adj.AdjustRatioB = (MS_U16)uVar6;
    if (handle->IQAPI20.ALSC_ADJ.u8DebugLevel == 2)
        CamOsPrintf("[%s][R]Gain= %d,Ratio= %d,[B]Gain= %d, Ratio= %d\n", State[handle->ALSC_adj.ALSCState],handle->ALSC_adj.AdjustRatioR, handle->ALSC_adj.LastRatioR, handle->ALSC_adj.AdjustRatioB, handle->ALSC_adj.LastRatioB);
    pMVar11 = handle->iq_sub.IQ_ALSC.data + 0x42;
    for (iVar18 = 0; iVar7 = (int)(short)(u16)handle->uALSCTblW * (int)(short)(u16)handle->uALSCTblH, iVar7 - iVar18 != 0 && iVar18 <= iVar7; iVar18 = iVar18 + 1)
    {
        pMVar1 = pMVar11 + 2;
        *(u16 *)pMVar1 = (short)((*(u16 *)pMVar1 - 0x400) * (u32)handle->ALSC_adj.AdjustRatioR >> 8) + 0x400;
        *(u16 *)(pMVar11 + 0x72e) = (short)((*(u16 *)(pMVar11 + 0x72e) - 0x400) * (u32)handle->ALSC_adj.AdjustRatioB >> 8 ) + 0x400;
        pMVar11 = pMVar1;
    }
    return 0;
}

int IQ_Patch_ALSC_P1(iq_handle_t *handle)
{
    return 0;
}

int IQ_Patch_HDR(iq_handle_t *handle)
{
    u16 uVar1;
    u16 uVar2;
    u32 uVar3;
    MS_S32 MVar4;
    MS_U8 *pMVar5;

    if ((handle->IqInput->nMode == IQ_MODE_HDR) && (handle->IQAPI20.WDRCurveAlignHDRtoLDR.bEnable != E_SS_IQ_FALSE))
    {
        handle->iq_sub.IQ_HDR.data[0] = 1;
        MinMaxNormalizationS32((u32)handle->u2HDRStrIncreaseCnt,0,0x1e,0x3ff, (u32)*(u16 *)(handle->iq_sub.IQ_HDR.data + 0x3d));
        uVar3 = MinMaxNormalizationS32((u32)handle->u2HDRStrIncreaseCnt,0,0x1e,0x3ff, (u32)*(u16 *)(handle->iq_sub.IQ_HDR.data + 0x3d));
        if ((uVar3 & 0xffff) < 0x400)
        {
            MVar4 = MinMaxNormalizationS32((u32)handle->u2HDRStrIncreaseCnt,0,0x1e,0x3ff, (u32)*(u16 *)(handle->iq_sub.IQ_HDR.data + 0x3d));
            uVar2 = (u16)MVar4;
        }
        else
            uVar2 = 0x3ff;
        uVar1 = *(u16 *)(handle->iq_sub.IQ_HDR.data + 0x3f);
        *(u16 *)(handle->iq_sub.IQ_HDR.data + 0x3d) = uVar2;
        MinMaxNormalizationS32((u32)handle->u2HDRStrIncreaseCnt,0,0x1e,0x3ff,(u32)uVar1);
        uVar3 = MinMaxNormalizationS32((u32)handle->u2HDRStrIncreaseCnt,0,0x1e,0x3ff, (u32)*(u16 *)(handle->iq_sub.IQ_HDR.data + 0x3f));
        if ((uVar3 & 0xffff) < 0x400)
        {
            MVar4 = MinMaxNormalizationS32((u32)handle->u2HDRStrIncreaseCnt,0,0x1e,0x3ff, (u32)*(u16 *)(handle->iq_sub.IQ_HDR.data + 0x3f));
            uVar2 = (u16)MVar4;
        }
        else
            uVar2 = 0x3ff;
        pMVar5 = handle->iq_sub.IQ_HDR.data + 0xd5;
        *(u16 *)(handle->iq_sub.IQ_HDR.data + 0x3f) = uVar2;
        do
        {
            pMVar5 = pMVar5 + 2;
            MVar4 = MinMaxNormalizationS32((u32)handle->u2HDRStrIncreaseCnt,0,0x1e,0,(u32)*(u16 *)pMVar5);
            *(u16 *)pMVar5 = (u16)MVar4;
        } while (handle->iq_sub.IQ_GAMA_16to12.data + 1 != pMVar5);
        handle->u2HDRStrDecreaseCnt = 0;
        uVar3 = handle->u2HDRStrIncreaseCnt + 1;
        if (0x1d < uVar3)
            uVar3 = 0x1e;
        handle->u2HDRStrIncreaseCnt = (MS_U16)uVar3;
    }
    return 0;
}

int IQ_Patch_GAMA_16to12(iq_handle_t *handle)
{
    u16 uVar1;
    s64 lVar2;
    u16 uVar3;
    u32 uVar4;
    int iVar5;
    MS_S32 MVar6;
    MS_U32 MVar7;
    MS_U8 *pMVar8;
    MS_U16 *pMVar9;
    u32 uVar10;
    MS_U32 *pMVar11;
    MS_U8 *pMVar12;
    u16 uVar13;
    MS_U16 MVar14;
    short sVar15;
    IQ_LOG_MODE IVar16;
    MS_U8 *pMVar17;
    int iVar18;
    MS_U8 *pMVar19;
    u32 uVar20;
    MS_U8 *pMVar21;
    MS_U8 *pMVar22;
    u32 uVar23;
    MS_U32 MVar24;
    MS_U32 xinR;
    MS_U32 xinL;
    u32 uVar25;
    u64 uVar26;
    MS_U64 nRemainder;
    MS_U16 gamma_16to12_out_tmp[15];

    uVar4 = (u32)(u8)handle->iq_info3a.iq_ind_now;
    if (uVar4 == 0)
    {
        iVar18 = 0;
    }
    else
        iVar18 = uVar4 - 1;
    if (handle->IqInput->nMode == IQ_MODE_HDR)
    {
        if (handle->uLogOutputMode != IQ_LOG_MODE_DISABLE)
        {
            uVar4 = handle->IqInput->nCurHDRRatio[0];
            if (0xfffe < uVar4)
                uVar4 = 0xffff;
            if (uVar4 < 0x400)
                uVar4 = 0x400;
            memset(gamma_16to12_out_tmp,0,0x1e);
            nRemainder = 0;
            handle->iq_sub.IQ_GAMA_16to12.data[0] = 1;
            pMVar17 = handle->iq_sub.IQ_HDR.data + 0x153;
            pMVar22 = pMVar17;
            pMVar12 = handle->iq.IQ_HDR[0xf].data + 0x153;
            do
            {
                pMVar8 = pMVar12 + 2;
                *(u16 *)(pMVar22 + 2) = *(u16 *)pMVar8;
                *(u16 *)(pMVar22 + 0x20) = *(u16 *)(pMVar12 + 0x20);
                pMVar22 = pMVar22 + 2;
                pMVar12 = pMVar8;
            } while (pMVar8 != handle->iq.IQ_GAMA_16to12[0].data + 0x1d);
            pMVar22 = handle->iq.IQ_GAMA_16to12[0].data + 0x3b;
            pMVar8 = handle->iq.IQ_GAMA_16to12[0].data + 0x59;
            pMVar21 = handle->iq_sub.IQ_GAMA_16to12.data + 0x59;
            pMVar19 = handle->iq_sub.IQ_GAMA_16to12.data + 0x3b;
            pMVar12 = pMVar19;
            do
            {
                pMVar22 = pMVar22 + 2;
                pMVar12 = pMVar12 + 2;
                *(u16 *)pMVar12 = *(u16 *)pMVar22;
                pMVar8 = pMVar8 + 4;
                pMVar21 = pMVar21 + 4;
                *(u32 *)pMVar21 = *(u32 *)pMVar8;
            } while (handle->iq.IQ_GAMA_16to12[0].data + 0x5b != pMVar22);
            uVar26 = (s64)(int)handle->u2LogOutputRatioBase * (s64)(int)(u32)*(u16 *)(handle->iq_sub.IQ_GAMA_16to12.data + 1);
            lVar2 = (uVar26 & 0xffffffff) * 0x7ff;
            uVar20 = (u32)lVar2;
            iVar18 = (int)(uVar26 >> 0x20) * 0x7ff + (int)((u64)lVar2 >> 0x20);
            uVar10 = (u32)*(u16 *)(handle->iq_sub.IQ_GAMA_16to12.data + 0x1f);
            CamOsMathDivU64((((u64)(u32)(iVar18) << 32) | (u32)(uVar20)),(u64)uVar10,&nRemainder);
            uVar26 = CamOsMathDivU64((((u64)(u32)(iVar18) << 32) | (u32)(uVar20)),(u64)uVar10,&nRemainder);
            if ((u32)uVar26 < 0x80001)
            {
                uVar26 = CamOsMathDivU64((((u64)(u32)(iVar18) << 32) | (u32)(uVar20)),(u64)uVar10,&nRemainder);
                uVar10 = (u32)(u16)uVar26;
            }
            else
                uVar10 = 0;
            pMVar22 = handle->iq_sub.IQ_GAMA_16to12.data + 0x1d;
            pMVar9 = gamma_16to12_out_tmp;
            if (uVar4 <= uVar10)
                uVar10 = uVar4;
            do
            {
                pMVar22 = pMVar22 + 2;
                *pMVar9 = (MS_U16)((uVar10 * *(u16 *)pMVar22 + 0x2000) >> 0xe);
                pMVar9 = pMVar9 + 1;
            } while (handle->iq_sub.IQ_GAMA_16to12.data + 0x3b != pMVar22);
            iVar18 = 0;
            pMVar12 = handle->iq_sub.IQ_GAMA_16to12.data + 0x1f;
            pMVar22 = pMVar12;
            do
            {
                IVar16 = handle->uLogOutputMode;
                if (IVar16 == IQ_LOG_MODE_TRUNCATE_ALL)
                {
                LAB_6004ccd6:
                    uVar13 = gamma_16to12_out_tmp[iVar18];
                    if (0xffe < uVar13)
                        uVar13 = 0xfff;
                    *(u16 *)pMVar22 = uVar13;
                }
                else if (IVar16 == IQ_LOG_MODE_NORMALIZE_ALL)
                {
                    if (iVar18 == 0)
                    {
                        MVar14 = gamma_16to12_out_tmp[0];
                        if (0xffe < gamma_16to12_out_tmp[0])
                            MVar14 = 0xfff;
                        *(MS_U16 *)pMVar12 = MVar14;
                    }
                    else
                    {
                    LAB_6004cd7e:
                        MVar6 = MinMaxNormalizationS32((u32)gamma_16to12_out_tmp[iVar18],(u32)gamma_16to12_out_tmp[0], (u32)gamma_16to12_out_tmp[0xe],(u32)gamma_16to12_out_tmp[0], (u32)*(u16 *)pMVar19);
                        *(u16 *)pMVar22 = (u16)MVar6;
                    }
                }
                else if (IVar16 == IQ_LOG_MODE_NORMALIZE_UPPER_RATIOBASE)
                {
                    if ((iVar18 != 0) && ((u32)(handle->u2LogOutputRatioBase * 0x400) < uVar10))
                        goto LAB_6004cd7e;
                    goto LAB_6004ccd6;
                }
                iVar18 = iVar18 + 1;
                pMVar22 = pMVar22 + 2;
            } while (iVar18 != 0xf);
            pMVar22 = handle->iq_sub.IQ_GAMA_16to12.data + 0x5d;
            iVar18 = 0;
            do
            {
                if (iVar18 == 0)
                {
                    uVar1 = *(u16 *)(handle->iq_sub.IQ_GAMA_16to12.data + 1);
                    uVar10 = (u32)uVar1;
                    uVar13 = *(u16 *)pMVar12;
                    uVar4 = (u32)uVar13;
                    if (uVar10 == 0)
                    {
                        uVar3 = 0;
                    }
                    else
                    {
                        iVar5 = ((int)(uVar4 * 0x400 + (u32)(uVar1 >> 1)) / (int)(uVar10));
                        if (0x7fe < iVar5)
                            iVar5 = 0x7ff;
                        uVar3 = (u16)iVar5;
                    }
                    *(u16 *)(handle->iq_sub.IQ_GAMA_16to12.data + 0x3d) = uVar3;
                    if (uVar4 == 0)
                    {
                        pMVar22[0] = 0;
                        pMVar22[1] = 0;
                        pMVar22[2] = 0;
                        pMVar22[3] = 0;
                    }
                    else
                    {
                        iVar5 = ((int)((u32)(uVar13 >> 1) + uVar10 * 0x400) / (int)(uVar4));
                        if (iVar5 < 0x100000)
                        {
                            *(int *)pMVar22 = iVar5;
                        }
                        else
                        {
                            pMVar22[0] = 0xff;
                            pMVar22[1] = 0xff;
                            pMVar22[2] = 15;
                            pMVar22[3] = 0;
                        }
                    }
                }
                else
                {
                    uVar23 = (u32)*(u16 *)(pMVar17 + 2);
                    uVar25 = (u32)*(u16 *)pMVar17;
                    uVar10 = (u32)*(u16 *)(pMVar17 + 0x20);
                    uVar4 = (u32)*(u16 *)(pMVar17 + 0x1e);
                    if (uVar23 == uVar25)
                    {
                        *(u16 *)(pMVar17 + 0x3e) = 0;
                    }
                    else
                    {
                        iVar5 = ((int)(((int)(uVar23 - uVar25) >> 1) + (uVar10 - uVar4) * 0x400) / (int)(uVar23 - uVar25));
                        if (iVar5 < 0)
                        {
                            uVar13 = 0;
                        }
                        else
                        {
                            if (0x7fe < iVar5)
                                iVar5 = 0x7ff;
                            uVar13 = (u16)iVar5;
                        }
                        *(u16 *)(pMVar17 + 0x3e) = uVar13;
                    }
                    if (uVar10 == uVar4)
                    {
                        pMVar8 = pMVar22 + iVar18 * 4;
                        pMVar8[0] = 0;
                        pMVar8[1] = 0;
                        pMVar8[2] = 0;
                        pMVar8[3] = 0;
                    }
                    else
                    {
                        iVar5 = ((int)(((int)(uVar10 - uVar4) >> 1) + (uVar23 - uVar25) * 0x400) / (int)(uVar10 - uVar4));
                        if (iVar5 < 0)
                        {
                            iVar5 = 0;
                        }
                        else if (0xffffe < iVar5)
                            iVar5 = 0xfffff;
                        *(int *)(pMVar22 + iVar18 * 4) = iVar5;
                    }
                }
                iVar18 = iVar18 + 1;
                pMVar17 = pMVar17 + 2;
            } while (iVar18 != 0x10);
        }
    }
    else if (handle->IQAPI20.DUMMY.bEnable == E_SS_IQ_TRUE)
    {
        pMVar11 = handle->iq_info3a.GainTbl;
        MVar24 = handle->iq_info3a.iq_step_now;
        xinL = pMVar11[iVar18];
        xinR = pMVar11[uVar4];
        handle->iq_sub.IQ_GAMA_16to12.data[0] = 1;
        uVar13 = handle->GammaOut[iVar18];
        uVar1 = handle->GammaOut[uVar4];
        MVar7 = IQ_para_inter(0,1,MVar24,xinL,xinR,(u32)handle->GammaIn[iVar18], (u32)handle->GammaIn[uVar4]);
        MVar24 = IQ_para_inter(0,1,MVar24,xinL,xinR,(u32)uVar13,(u32)uVar1);
        handle->iq_sub.IQ_GAMA_16to12.data[0x3d] = '@';
        handle->iq_sub.IQ_GAMA_16to12.data[0x3e] = 0;
        sVar15 = 0x100;
        *(short *)(handle->iq_sub.IQ_GAMA_16to12.data + 1) = (short)MVar7;
        *(short *)(handle->iq_sub.IQ_GAMA_16to12.data + 0x1f) = (short)MVar24;
        pMVar22 = handle->iq_sub.IQ_GAMA_16to12.data + 1;
        do
        {
            *(short *)(pMVar22 + 2) = sVar15 << 4;
            *(short *)(pMVar22 + 0x20) = sVar15;
            sVar15 = sVar15 + 0x100;
            pMVar22 = pMVar22 + 2;
        } while (sVar15 != 0xf00);
        pMVar22 = handle->iq_sub.IQ_GAMA_16to12.data + 0x3b;
        pMVar12 = handle->iq_sub.IQ_GAMA_16to12.data + 0x59;
        do
        {
            pMVar22 = pMVar22 + 2;
            pMVar22[0] = '@';
            pMVar22[1] = 0;
            pMVar12 = pMVar12 + 4;
            pMVar12[0] = 0;
            pMVar12[1] = '@';
            pMVar12[2] = 0;
            pMVar12[3] = 0;
        } while (pMVar22 != handle->iq_sub.IQ_GAMA_16to12.data + 0x5b);
        iVar18 = ((int)(0x100000) / (int)(MVar24 & 0xffff));
        *(int *)(handle->iq_sub.IQ_GAMA_16to12.data + 0x5d) = iVar18;
    }
    else
        handle->iq_sub.IQ_GAMA_16to12.data[0] = 0;
    return 0;
}

int IQ_Patch_DPC(iq_handle_t *handle)
{
    u16 uVar1;
    MS_U32 MVar2;
    u16 uVar3;
    int iVar4;
    u32 uVar5;

    MVar2 = IQ_DOINTER_TEMP(handle,(u32)handle->IQAPI20.TEMP.stAuto.stParaAPI[handle->ChipTemp_ind_L].u8DynamicDPRatio, (u32)handle->IQAPI20.TEMP.stAuto.stParaAPI[handle->ChipTemp_ind_now].u8DynamicDPRatio, (u32)handle->IQAPI20.TEMP.stManual.stParaAPI.u8DynamicDPRatio,0x32);
    uVar5 = MVar2 & 0xff;
    iVar4 = 0xfff - (int)(uVar5 * (0xfff - (u32)*(u16 *)(handle->iq_sub.IQ_DPC.data + 6))) / 0x32;
    if (iVar4 < 0)
    {
        uVar3 = 0;
    }
    else
    {
        if (0xffe < iVar4)
            iVar4 = 0xfff;
        uVar3 = (u16)iVar4;
    }
    uVar1 = *(u16 *)(handle->iq_sub.IQ_DPC.data + 8);
    *(u16 *)(handle->iq_sub.IQ_DPC.data + 6) = uVar3;
    iVar4 = 0xfff - (int)(uVar5 * (0xfff - (u32)uVar1)) / 0x32;
    if (iVar4 < 0)
    {
        uVar3 = 0;
    }
    else
    {
        if (0xffe < iVar4)
            iVar4 = 0xfff;
        uVar3 = (u16)iVar4;
    }
    uVar1 = *(u16 *)(handle->iq_sub.IQ_DPC.data + 10);
    *(u16 *)(handle->iq_sub.IQ_DPC.data + 8) = uVar3;
    iVar4 = 0xfff - (int)(uVar5 * (0xfff - (u32)uVar1)) / 0x32;
    if (iVar4 < 0)
    {
        uVar3 = 0;
    }
    else
    {
        if (0xffe < iVar4)
            iVar4 = 0xfff;
        uVar3 = (u16)iVar4;
    }
    uVar1 = *(u16 *)(handle->iq_sub.IQ_DPC.data + 0xc);
    *(u16 *)(handle->iq_sub.IQ_DPC.data + 10) = uVar3;
    iVar4 = 0xfff - (int)(uVar5 * (0xfff - (u32)uVar1)) / 0x32;
    if (iVar4 < 0)
    {
        uVar3 = 0;
    }
    else
    {
        if (0xffe < iVar4)
            iVar4 = 0xfff;
        uVar3 = (u16)iVar4;
    }
    *(u16 *)(handle->iq_sub.IQ_DPC.data + 0xc) = uVar3;
    return 0;
}

int IQ_Patch_GE(iq_handle_t *handle)
{
    return 0;
}

int IQ_Patch_ANTICT(iq_handle_t *handle)
{
    IQ_ANTICT_CFG *pSub = &handle->iq_sub.IQ_ANTICT;
    MS_U8 u8CrosstalkRatio;

    u8CrosstalkRatio = IQ_TEMP_RATIO(handle, u8CrosstalkRatio, 50);
    IQ_U8(*pSub, ANTICT, DBG_IQ_ANTICT_SFT)[0] =
        IQ_CLIP(31 - (31 - IQ_U8(*pSub, ANTICT, DBG_IQ_ANTICT_SFT)[0]) * u8CrosstalkRatio / 50, 0, 31);
    IQ_U8(*pSub, ANTICT, DBG_IQ_ANTICT_CENW_EN)[0] = 0;
    return 0;
}

int IQ_Patch_RGBIR(iq_handle_t *handle)
{
    if ((handle->iq_info3a.IQ_ParaMode == IQ_PMOD_NIG) && (handle->iq_sub.IQ_RGBIR.data[0] != 0))
        CamOsMemset(handle->iq_sub.IQ_RGBIR.data + 0xb,0,0x24);
    return 0;
}

int IQ_Patch_GAMA_12to16(iq_handle_t *handle)
{
    return 0;
}

int IQ_Patch_LOG(iq_handle_t *handle)
{
    return 0;
}

int IQ_Patch_WDRLOC_calc_nr_th_gain(iq_handle_t *handle)
{
    MS_U8 *pMVar1;
    MS_U8 MVar2;
    u8 bVar3;
    u16 uVar4;
    u16 uVar5;
    u32 uVar6;
    u8 *pbVar7;
    MS_S32 MVar8;
    MS_S32 *pMVar9;
    u16 *puVar10;
    s8 cVar11;
    IqInput_t *pIVar12;
    u32 uVar13;
    u32 uVar14;
    MS_U8 *pMVar15;
    s8 cVar16;
    u32 uVar17;
    u32 *puVar18;
    MS_U8 *pMVar19;
    u32 *puVar20;
    int iVar21;
    int local_118;
    MS_U32 vr_nr_k0[3];
    MS_U16 x[10];
    MS_U16 vr_nr_sigma_by_y[10];
    INTP_LUT_IQ WDRNoiseLevelMapping;
    MS_U8 knotx[10];
    MS_U8 Nor_S[12];
    MS_U8 s2[12];

    Nor_S[0] = 0;
    Nor_S[1] = 0;
    Nor_S[2] = 0;
    Nor_S[3] = 0;
    Nor_S[4] = 0;
    Nor_S[5] = 0;
    Nor_S[6] = 0;
    Nor_S[7] = 0;
    Nor_S[8] = 0;
    Nor_S[9] = 0;
    Nor_S[10] = 0;
    Nor_S[0xb] = 0;
    memset(&WDRNoiseLevelMapping,0,0x84);
    WDRNoiseLevelMapping.u2NumOfPoints = 10;
    memcpy(s2,"\b\t\n\v\f\r\x0e\x0f\x0f\x0f\x0f\x0f",0xc);
    CamOsMemcpy(vr_nr_sigma_by_y,handle->iq_sub.IQ_WDRLOC.data + 0x85,0x14);
    CamOsMemcpy(knotx,handle->iq_sub.IQ_WDRLOC.data + 0x7b,10);
    MVar2 = handle->iq_sub.IQ_WDRLOC.data[0x7a];
    if (MVar2 == 3)
    {
        iVar21 = 0x1e;
        local_118 = 0x96;
    }
    else
    {
        if (MVar2 != 2)
            return 0;
        iVar21 = 0xf;
        local_118 = 0xb4;
    }
    cVar11 = '\n';
    uVar17 = 0xffff;
    pIVar12 = handle->IqInput;
    vr_nr_k0[1] = pIVar12->nAwbGx1024;
    vr_nr_k0[0] = pIVar12->nAwbRx1024;
    vr_nr_k0[2] = pIVar12->nAwbBx1024;
    puVar10 = vr_nr_sigma_by_y;
    pMVar9 = WDRNoiseLevelMapping.i4Y;
    do
    {
        uVar13 = vr_nr_k0[1] * *puVar10;
        uVar6 = (uVar13 & 0x3ffffff) >> 10;
        cVar11 = cVar11 + -1;
        *puVar10 = (u16)(uVar13 * 0x40 >> 0x10);
        *pMVar9 = uVar6;
        if (uVar6 <= uVar17)
            uVar17 = uVar6;
        puVar10 = puVar10 + 1;
        pMVar9 = pMVar9 + 1;
    } while (cVar11 != 0);
    puVar20 = vr_nr_k0;
    cVar11 = 3;
    puVar18 = puVar20;
    do
    {
        cVar11 = cVar11 + -1;
        uVar6 = ((u32)(*puVar18 << 10) / (u32)(vr_nr_k0[1]));
        *puVar18 = uVar6;
        puVar18 = puVar18 + 1;
    } while (cVar11 != 0);
    uVar17 = Ceil_Log2(uVar17);
    cVar11 = 0;
    do
    {
        cVar16 = '\n';
        pbVar7 = knotx;
        pMVar9 = WDRNoiseLevelMapping.i4X;
        puVar10 = x;
        do
        {
            bVar3 = *pbVar7;
            cVar16 = cVar16 + -1;
            *puVar10 = (u16)((u32)bVar3 << 4);
            *pMVar9 = (u32)bVar3 << 4;
            pbVar7 = pbVar7 + 1;
            pMVar9 = pMVar9 + 1;
            puVar10 = puVar10 + 1;
        } while (cVar16 != 0);
        pMVar19 = handle->iq_sub.IQ_WDRLOC.data + 0xe3;
        puVar10 = x;
        do
        {
            uVar13 = *puVar20;
            uVar6 = ((u32)((u32)*puVar10 << 10) / (u32)(uVar13));
            if (0xffe < uVar6)
                uVar6 = 0xfff;
            MVar8 = Interp_LUT_IQ(WDRNoiseLevelMapping,uVar6);
            uVar13 = uVar13 * MVar8;
            if (uVar13 < 0x3fffc00)
            {
                uVar13 = uVar13 >> 10;
            }
            else
                uVar13 = 0xffff;
            uVar6 = uVar13 * iVar21;
            if (uVar6 < 0x63f9c)
            {
                uVar14 = (u32)((u64)uVar6 * 0x51eb851f >> 0x20);
            }
            else
                uVar14 = 0xfff;
            if (uVar6 < 0x63f9c)
                uVar14 = uVar14 >> 5;
            uVar4 = (u16)uVar14;
            uVar6 = ((u32)((0xffff << (uVar17 & 0xff)) >> 4) / (u32)((uVar13 * local_118) / 100 - uVar14));
            OPTIMIZER_HIDE_VAR(uVar6); /* the divisor can be 0, the result is 1 then */
            uVar5 = (u16)(uVar6 < 1 ? 1 : uVar6);
            if (cVar11 == 1)
            {
                *(u16 *)(pMVar19 + 0x42) = uVar4;
                *(u16 *)(pMVar19 + 0x5c) = uVar5;
            }
            else if (cVar11 == 2)
            {
                *(u16 *)(pMVar19 + 0x84) = uVar4;
                *(u16 *)(pMVar19 + 0x9e) = uVar5;
            }
            else
            {
                *(u16 *)pMVar19 = uVar4;
                *(u16 *)(pMVar19 + 0x1a) = uVar5;
            }
            pMVar19 = pMVar19 + 2;
            puVar10 = puVar10 + 1;
        } while (handle->iq_sub.IQ_WDRLOC.data + 0xf7 != pMVar19);
        cVar11 = cVar11 + 1;
        puVar20 = puVar20 + 1;
    } while (cVar11 != 3);
    pMVar15 = handle->iq_sub.IQ_WDRLOC.data + 0xf5;
    pMVar19 = pMVar15;
    do
    {
        pMVar1 = pMVar19 + 2;
        *(u16 *)pMVar1 = *(u16 *)pMVar15;
        *(u16 *)(pMVar19 + 0x1c) = *(u16 *)(handle->iq_sub.IQ_WDRLOC.data + 0x10f);
        *(u16 *)(pMVar19 + 0x44) = *(u16 *)(handle->iq_sub.IQ_WDRLOC.data + 0x137);
        *(u16 *)(pMVar19 + 0x5e) = *(u16 *)(handle->iq_sub.IQ_WDRLOC.data + 0x151);
        *(u16 *)(pMVar19 + 0x86) = *(u16 *)(handle->iq_sub.IQ_WDRLOC.data + 0x179);
        *(u16 *)(pMVar19 + 0xa0) = *(u16 *)(handle->iq_sub.IQ_WDRLOC.data + 0x193);
        pMVar19 = pMVar1;
    } while (handle->iq_sub.IQ_WDRLOC.data + 0xfb != pMVar1);
    cVar11 = 0;
    pMVar19 = s2;
    pMVar15 = Nor_S;
    do
    {
        cVar11 = cVar11 + 1;
        *pMVar15 = *pMVar19;
        pMVar19 = pMVar19 + 1;
        pMVar15 = pMVar15 + 1;
    } while (cVar11 != '\f');
    CamOsMemcpy(handle->iq_sub.IQ_WDRLOC.data + 0xd7,Nor_S,0xc);
    CamOsMemcpy(handle->iq_sub.IQ_WDRLOC.data + 0x119,Nor_S,0xc);
    CamOsMemcpy(handle->iq_sub.IQ_WDRLOC.data + 0x15b,Nor_S,0xc);
    return 0;
}

int IQ_Patch_WDRCurveAlignHDRtoLDR(iq_handle_t *handle)
{
    MS_S32 i;
    MS_S32 j;
    MS_U32 u4ConvertHDRRatio;
    MS_S16 keeplumaIdxMin = -1;
    MS_S16 arrayIdxMin = -1;
    MS_S16 arrayIdxMax = -1;
    MS_U16 wdrCompInStr;
    MS_U16 wdrCompOutStr;
    MS_U16 hdrRatioCompStr;
    MS_U16 wdrImproveDrStr;
    MS_U64 nRemainder = 0;
    MS_U64 nDividend;
    MS_U64 nDivisor;
    MS_S32 *input;
    MS_S32 *output;
    MS_S32 *fcKnots;
    MS_S16 *fcIn;
    MS_S16 *fcOut;
    MS_U16 *linearCurve;
    MS_S8 *smoWgt;
    MS_U32 *wdrCurev2;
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
        wdrCompInStr = IQ_CLIP(Interp_LUT(*(INTP_LUT *)&handle->IQAPI20.WDRCurveAlignHDRtoLDR.strWDRCompStrLut, handle->IQAPI20.WDRCurveAlignHDRtoLDR.u16HDRRatio), 1, 0xff);
        wdrImproveDrStr = IQ_CLIP(Interp_LUT(*(INTP_LUT *)&handle->IQAPI20.WDRCurveAlignHDRtoLDR.strWDRImproveDRStrLut, handle->IQAPI20.WDRCurveAlignHDRtoLDR.u16HDRRatio), 0, 100);
        input = CamOsMemCalloc(33, sizeof(MS_S32));
        output = CamOsMemCalloc(33, sizeof(MS_S32));
        fcKnots = CamOsMemCalloc(32, sizeof(MS_S32));
        fcIn = CamOsMemCalloc(32, sizeof(MS_S32));
        fcOut = CamOsMemCalloc(32, sizeof(MS_S32));
        linearCurve = CamOsMemCalloc(33, sizeof(MS_U16));
        smoWgt = CamOsMemCalloc(2, sizeof(MS_S8));
        handle->u2WDRCurveSkipCnt = 0;
        handle->IQAPI20.WDRCurveAlignHDRtoLDR.u8CompleteFlag = 0;
        for (i = 0; i < 31; i++)
            handle->IQAPI20.WDRCurveAlignHDRtoLDR.u8WDRCurveSft[i] = IQ_CLIP(handle->IQAPI20.WDRCurveAlignHDRtoLDR.u8WDRCurveSft[i], 1, 15);
        handle->IQAPI20.WDRCurveAlignHDRtoLDR.u16HDRRatio = IQ_CLIP(handle->IqInput->nCurHDRRatio[0], 0x400, 0xffff);
        if (wdrCompInStr <= 0x80)
            wdrCompOutStr = MinMaxNormalizationS32(wdrCompInStr, 1, 0x80, 0x40, 0x400);
        else
            wdrCompOutStr = MinMaxNormalizationS32(wdrCompInStr, 0x80, 0xff, 0x400, 0x4000);
        if (handle->IQAPI20.WDRCurveAlignHDRtoLDR.u16HDRRatio < 0x800)
            hdrRatioCompStr = MinMaxNormalizationS32(handle->IQAPI20.WDRCurveAlignHDRtoLDR.u16HDRRatio, 0x400, 0x800, 0x800, 0x400);
        else
            hdrRatioCompStr = 0x400;
        nDividend = (MS_U64)handle->IQAPI20.WDRCurveAlignHDRtoLDR.u16HDRRatio * wdrCompOutStr + 0x200;
        nDivisor = 0x400;
        u4ConvertHDRRatio = IQ_CLIP((MS_U32)CamOsMathDivU64(nDividend, nDivisor, &nRemainder), 0x400, 0x1fffe);
        for (i = 0; i < 33; i++)
        {
            input[i] = i << 11;
            if (handle->IQAPI20.WDRCurveAlignHDRtoLDR.u16HDRRatio < 0x800)
            {
                nDividend = (MS_U64)handle->IQAPI20.WDRCurveAlignHDRtoLDR.u16HDRRatio * wdrCompOutStr * hdrRatioCompStr * input[i] + 0x8000000;
                nDivisor = 0x40000000;
            }
            else
            {
                nDividend = (MS_U64)handle->IQAPI20.WDRCurveAlignHDRtoLDR.u16HDRRatio * wdrCompOutStr * input[i] + 0x40000;
                nDivisor = 0x100000;
            }
            output[i] = IQ_CLIP((MS_U32)CamOsMathDivU64(nDividend, nDivisor, &nRemainder), 0, 0xffff);
        }
        fcKnots[0] = 0;
        for (i = 1; i < 32; i++)
            fcKnots[i] = fcKnots[i - 1] + (1 << handle->IQAPI20.WDRCurveAlignHDRtoLDR.u8WDRCurveSft[i - 1]);
        for (i = 0; i <= 1; i++)
            smoWgt[i] = 1;
        wdrCurev2 = handle->uEnInsideWDRCurve2 == 1 ? (MS_U32 *)&handle->iq_sub.IQ_WDRLOC.data[0x302] : NULL;
        for (i = 0; i < 33; i++)
        {
            wdrCurveKnotValue = handle->uEnInsideWDRCurve2 == 0 ? handle->IQAPI20.WDRCurveAlignHDRtoLDR.u16WDRCurve2[i] * 16 + 15 : wdrCurev2[i];
            linearCurve[i] = IQ_MIN(wdrCurveKnotValue, 0xffff);
        }
        CamOsMemset(handle->IQAPI20.WDRCurveAlignHDRtoLDR.u16WDRCurve, 0, 32 * sizeof(MI_U16));
        WDRInverseDeGammaTo12(output, linearCurve);
        GenerateWDRCurve(input, output, fcIn, handle->IQAPI20.WDRCurveAlignHDRtoLDR.u8WDRCurveSft);
        for (i = 0; i < 32; i++)
        {
            if (u4ConvertHDRRatio > 0x8000)
            {
                nDividend = (MS_S64)fcIn[i] * u4ConvertHDRRatio + 0x4000;
                nDivisor = 0x8000;
                fcIn[i] = IQ_CLIP((MS_U32)CamOsMathDivU64(nDividend, nDivisor, &nRemainder), 0, 0xfff);
            }
            else
                fcIn[i] = IQ_CLIP(fcIn[i], 0, 0xfff);
            if (fcIn[i] > 0x7ff && keeplumaIdxMin == -1)
                keeplumaIdxMin = i;
        }
        FindCurveMinMax(fcIn, &arrayIdxMin, &arrayIdxMax);
        keeplumaIdxMin = IQ_CLIP(keeplumaIdxMin, 0, 31);
        if (arrayIdxMin != keeplumaIdxMin)
            arrayIdxMin = keeplumaIdxMin;
        for (i = 0; i < 32; i++)
        {
            if (i > arrayIdxMin)
                fcOut[i] = MinMaxNormalizationS32(fcKnots[i], fcKnots[arrayIdxMin], fcKnots[arrayIdxMax], fcIn[arrayIdxMin], fcIn[arrayIdxMax]);
            else
                fcOut[i] = fcIn[i];
            fcOut[i] = MinMaxNormalizationS32(wdrImproveDrStr, 0, 100, fcIn[i], fcOut[i]);
        }
        for (i = 0; i < 32; i++)
        {
            if (i < 1 || i >= 31)
                handle->IQAPI20.WDRCurveAlignHDRtoLDR.u16WDRCurve[i] = fcOut[i];
            else
            {
                handle->IQAPI20.WDRCurveAlignHDRtoLDR.u16WDRCurve[i] = 0;
                for (j = -1; j <= 1; j++)
                    handle->IQAPI20.WDRCurveAlignHDRtoLDR.u16WDRCurve[i] += fcOut[i + j] * smoWgt[j < 0 ? -j : j];
                handle->IQAPI20.WDRCurveAlignHDRtoLDR.u16WDRCurve[i] = (handle->IQAPI20.WDRCurveAlignHDRtoLDR.u16WDRCurve[i] + 1) / 3;
            }
        }
        if (fcKnots[31] > 0xffff)
            handle->IQAPI20.WDRCurveAlignHDRtoLDR.u16WDRCurve[31] = MinMaxNormalizationS32(fcKnots[31], fcKnots[30], 0xffff, handle->IQAPI20.WDRCurveAlignHDRtoLDR.u16WDRCurve[30], handle->IQAPI20.WDRCurveAlignHDRtoLDR.u16WDRCurve[31]) - handle->IQAPI20.WDRCurveAlignHDRtoLDR.u16WDRCurve[30];
        CamOsMemRelease(input);
        CamOsMemRelease(output);
        CamOsMemRelease(fcKnots);
        CamOsMemRelease(fcIn);
        CamOsMemRelease(fcOut);
        CamOsMemRelease(smoWgt);
        CamOsMemRelease(linearCurve);
        for (i = 0; i < 31; i++)
            handle->IQAPI20.WDRCurveAlignHDRtoLDR.u8WDRCurveSft[i] = IQ_CLIP(handle->IQAPI20.WDRCurveAlignHDRtoLDR.u8WDRCurveSft[i], 1, 15);
        handle->IQAPI20.WDRCurveAlignHDRtoLDR.u16HDRRatio = IQ_CLIP(handle->IqInput->nCurHDRRatio[0], 0x400, 0xffff);
        handle->IQAPI20.WDRCurveAlignHDRtoLDR.u8CompleteFlag = 1;
    }
    if (handle->IQAPI20.WDRCurveAlignHDRtoLDR.bEnable != E_SS_IQ_FALSE)
    {
        for (i = 0; i < 31; i++)
        {
            *(MS_U16 *)&handle->iq_sub.IQ_WDRLOC.data[0x219 + i * 2] = IQ_MIN(handle->IQAPI20.WDRCurveAlignHDRtoLDR.u16WDRCurve[i], 0xfff);
            handle->iq_sub.IQ_WDRLOC.data[0x1fa + i] = IQ_CLIP(handle->IQAPI20.WDRCurveAlignHDRtoLDR.u8WDRCurveSft[i], 1, 15);
        }
        *(MS_U16 *)&handle->iq_sub.IQ_WDRLOC.data[0x257] = IQ_MIN(handle->IQAPI20.WDRCurveAlignHDRtoLDR.u16WDRCurve[31], 0xfff);
        handle->IQAPI20.WDRCurveAlignHDRtoLDR.u8CompleteFlag = 1;
    }
    return 0;
}

int IQ_Patch_WDRCurveAlignLDRtoHDR(iq_handle_t *handle)
{
    s64 lVar1;
    u16 uVar2;
    int iVar3;
    MS_S32 *Input;
    MS_S32 *Input_00;
    int *p0;
    MS_S16 *f_curve_y;
    MS_S16 *Input_01;
    void *p0_00;
    MS_S32 MVar4;
    u32 uVar5;
    int *piVar6;
    u32 uVar7;
    MI_U8 *pMVar8;
    int iVar9;
    MI_U8 *pMVar10;
    u8 bVar11;
    MI_U16 MVar12;
    MI_U8 *pMVar13;
    u32 uVar14;
    MS_U8 *pMVar15;
    MI_U8 *f_curve_x_node;
    MS_U8 *pMVar16;
    MI_U16 *pMVar17;
    short sVar18;
    MS_S16 MVar19;
    int iVar20;
    int iVar21;
    MI_BOOL bVar22;
    u64 uVar23;
    u32 local_6c;
    MI_U8 *local_64;
    u32 *local_50;
    MS_S32 *local_4c;
    MS_S16 arrayIdxMin;
    MS_S16 arrayIdxMax;
    MS_U64 nRemainder;

    if (handle->IQAPI20.WDRCurveAlignLDRtoHDR.bEnable == E_SS_IQ_FALSE)
    {
        handle->u2WDRCurveSkipCnt = 0;
    }
    else
    {
        f_curve_x_node = handle->IQAPI20.WDRCurveAlignLDRtoHDR.u8WDRCurveSft;
        if (handle->IQAPI20.WDRCurveAlignLDRtoHDR.u8CompleteFlag == 0)
        {
            handle->u2WDRCurveSkipCnt = handle->u2WDRCurveSkipCnt + 1;
        }
        else
        {
            arrayIdxMin = -1;
            arrayIdxMax = -1;
            local_6c = (u32)handle->IQAPI20.WDRCurveAlignLDRtoHDR.u8ImproveStr;
            uVar5 = (u32)handle->IQAPI20.WDRCurveAlignLDRtoHDR.u16HDRAvgYx10;
            if (4 < local_6c)
                local_6c = 5;
            if (uVar5 == 0)
                uVar5 = 1;
            iVar3 = ((int)(((int)uVar5 >> 1) + (u32)handle->IQAPI20.WDRCurveAlignLDRtoHDR.u16LDRAvgYx10 * 0x100) / (int)(uVar5));
            nRemainder = 0;
            Input = CamOsMemCalloc(0x21,4);
            Input_00 = CamOsMemCalloc(0x21,4);
            p0 = CamOsMemCalloc(0x20,4);
            f_curve_y = CamOsMemCalloc(0x20,2);
            Input_01 = CamOsMemCalloc(0x20,2);
            p0_00 = CamOsMemCalloc(2,1);
            handle->u2WDRCurveSkipCnt = 0;
            handle->IQAPI20.WDRCurveAlignLDRtoHDR.u8CompleteFlag = 0;
            pMVar13 = &handle->IQAPI20.WDRCurveAlignLDRtoHDR.u8Reserve;
            pMVar10 = f_curve_x_node;
            do
            {
                bVar11 = *pMVar10;
                if (0xe < bVar11)
                    bVar11 = 0xf;
                if (bVar11 == 0)
                    bVar11 = 1;
                pMVar8 = pMVar10 + 1;
                *pMVar10 = bVar11;
                pMVar10 = pMVar8;
            } while (pMVar8 != pMVar13);
            uVar5 = handle->IqInput->nCurHDRRatio[0];
            if (uVar5 < 0x400)
            {
                MVar12 = 0x400;
            }
            else
            {
                if (0xfffe < uVar5)
                    uVar5 = 0xffff;
                MVar12 = (MI_U16)uVar5;
            }
            handle->IQAPI20.WDRCurveAlignLDRtoHDR.u16HDRRatio = MVar12;
            uVar5 = 0;
            iVar20 = 0;
            local_50 = (u32 *)(Input + -1);
            local_4c = Input_00 + -1;
            do
            {
                local_50 = local_50 + 1;
                *local_50 = uVar5;
                lVar1 = (s64)(int)(u32)handle->IQAPI20.WDRCurveAlignLDRtoHDR.u16HDRRatio * (s64)iVar3 * (((u64)(u32)(iVar20) << 32) | (u32)(uVar5));
                CamOsMathDivU64(lVar1 + 0x20000,0x40000,&nRemainder);
                uVar23 = CamOsMathDivU64(lVar1 + 0x20000,0x40000,&nRemainder);
                if ((u32)uVar23 < 0x10000)
                {
                    uVar23 = CamOsMathDivU64(lVar1 + 0x20000,0x40000,&nRemainder);
                    MVar4 = (MS_S32)uVar23;
                }
                else
                    MVar4 = 0xffff;
                bVar22 = 0xfffff7ff < uVar5;
                uVar5 = uVar5 + 0x800;
                iVar20 = iVar20 + (u32)bVar22;
                local_4c = local_4c + 1;
                *local_4c = MVar4;
            } while (iVar20 != 0 || uVar5 != 0x10800);
            CamOsMemcpy(f_curve_y,handle->IQAPI20.WDRCurveAlignLDRtoHDR.u16HDRWDRCurve,0x40);
            *p0 = 0;
            piVar6 = p0;
            pMVar10 = f_curve_x_node;
            do
            {
                pMVar8 = pMVar10 + 1;
                iVar3 = (1 << *pMVar10) + *piVar6;
                piVar6 = piVar6 + 1;
                *piVar6 = iVar3;
                pMVar10 = pMVar8;
            } while (pMVar8 != pMVar13);
            iVar20 = 0;
            if (0xffff < iVar3)
                f_curve_y[0x1f] = f_curve_y[0x1f] + f_curve_y[0x1e];
            for (iVar3 = 0; iVar3 <= (int)local_6c; iVar3 = iVar3 + 1)
            {
                *(u8 *)((int)p0_00 + iVar3) = 1;
                if (iVar3 == 0)
                {
                    sVar18 = (short)iVar20 + 1;
                }
                else
                    sVar18 = (short)iVar20 + 2;
                iVar20 = (int)sVar18;
            }
            pMVar17 = handle->IQAPI20.WDRCurveAlignLDRtoHDR.u16LDRWDRCurve;
            CamOsMemset(pMVar17,0,0x40);
            WDRCurve16To12(Input,f_curve_y,f_curve_x_node);
            GenerateWDRCurve(Input_00,Input,f_curve_y,f_curve_x_node);
            iVar3 = 0;
            do
            {
                iVar9 = (int)f_curve_y[iVar3];
                if (0xffe < iVar9)
                    iVar9 = 0xfff;
                Input_01[iVar3] = (u16)iVar9 & ~(u16)(iVar9 >> 0x1f);
                iVar3 = iVar3 + 1;
            } while (iVar3 != 0x20);
            iVar3 = 0;
            FindCurveMinMax(Input_01,&arrayIdxMin,&arrayIdxMax);
            do
            {
                if (arrayIdxMin < iVar3)
                {
                    iVar21 = (int)f_curve_y[arrayIdxMin];
                    iVar9 = f_curve_y[arrayIdxMax] - iVar21;
                    if (iVar9 < 1)
                        iVar9 = 1;
                    iVar9 = ((int)((0xfff - iVar21) * (f_curve_y[iVar3] - iVar21)) / (int)(iVar9));
                    iVar9 = iVar9 + iVar21;
                    if (iVar9 < 0)
                    {
                        MVar19 = 0;
                    }
                    else
                    {
                        if (0xffe < iVar9)
                            iVar9 = 0xfff;
                        MVar19 = (MS_S16)iVar9;
                    }
                }
                else
                    MVar19 = Input_01[iVar3];
                Input_01[iVar3] = MVar19;
                iVar3 = iVar3 + 1;
            } while (iVar3 != 0x20);
            uVar5 = 0;
            do
            {
                if (0xffe < Input_01[uVar5])
                {
                    if ((int)uVar5 <= (int)local_6c)
                        local_6c = uVar5 & 0xff;
                    break;
                }
                uVar5 = uVar5 + 1;
            } while (uVar5 != 0x20);
            iVar3 = 0;
            do
            {
                if ((iVar3 < (int)local_6c) || ((int)(0x20 - local_6c) <= iVar3))
                {
                    *pMVar17 = Input_01[iVar3];
                }
                else
                {
                    *pMVar17 = 0;
                    uVar5 = -local_6c;
                    do
                    {
                        uVar14 = (int)uVar5 >> 0x1f;
                        uVar7 = uVar5 ^ uVar14;
                        iVar9 = iVar3 + uVar5;
                        uVar5 = uVar5 + 1;
                        uVar2 = Input_01[iVar9] * (short)*(char *)((int)p0_00 + (uVar7 - uVar14)) + *pMVar17;
                        *pMVar17 = uVar2;
                    } while ((int)uVar5 <= (int)local_6c);
                    iVar9 = ((int)((u32)uVar2 + ((iVar20 - (iVar20 >> 0x1f)) * 0x8000 >> 0x10)) / (int)(iVar20));
                    *pMVar17 = (u16)iVar9;
                }
                iVar3 = iVar3 + 1;
                pMVar17 = pMVar17 + 1;
            } while (iVar3 != 0x20);
            if (0xffff < p0[0x1f])
            {
                MVar4 = MinMaxNormalizationS32(p0[0x1f],p0[0x1e],0xffff, (u32)handle->IQAPI20.WDRCurveAlignLDRtoHDR.u16LDRWDRCurve[0x1e], (u32)handle->IQAPI20.WDRCurveAlignLDRtoHDR.u16LDRWDRCurve[0x1f]);
                handle->IQAPI20.WDRCurveAlignLDRtoHDR.u16LDRWDRCurve[0x1f] = (short)MVar4 - handle->IQAPI20.WDRCurveAlignLDRtoHDR.u16LDRWDRCurve[0x1e];
            }
            CamOsMemRelease(Input);
            CamOsMemRelease(Input_00);
            CamOsMemRelease(p0);
            CamOsMemRelease(f_curve_y);
            CamOsMemRelease(Input_01);
            CamOsMemRelease(p0_00);
            local_64 = f_curve_x_node;
            do
            {
                bVar11 = *local_64;
                if (0xe < bVar11)
                    bVar11 = 0xf;
                if (bVar11 == 0)
                    bVar11 = 1;
                pMVar10 = local_64 + 1;
                *local_64 = bVar11;
                local_64 = pMVar10;
            } while (pMVar10 != pMVar13);
            handle->IQAPI20.WDRCurveAlignLDRtoHDR.u8CompleteFlag = 1;
            if (handle->IQAPI20.WDRCurveAlignLDRtoHDR.bEnable == E_SS_IQ_FALSE)
                goto LAB_6004dd1a;
        }
        pMVar15 = handle->iq_sub.IQ_WDRLOC.data + 0x1b8;
        uVar5 = 0;
        pMVar16 = handle->iq_sub.IQ_WDRLOC.data + 0x19b;
        pMVar17 = handle->IQAPI20.WDRCurveAlignLDRtoHDR.u16LDRWDRCurve;
        do
        {
            uVar2 = *pMVar17;
            if (0xffe < uVar2)
                uVar2 = 0xfff;
            pMVar15 = pMVar15 + 2;
            *(u16 *)pMVar15 = uVar2;
            uVar14 = (u32)*f_curve_x_node;
            if (0xe < uVar14)
                uVar14 = 0xf;
            if (uVar14 == 0)
                uVar14 = 1;
            *pMVar16 = (MS_U8)uVar14;
            uVar5 = uVar5 + (1 << uVar14);
            f_curve_x_node = f_curve_x_node + 1;
            pMVar16 = pMVar16 + 1;
            pMVar17 = pMVar17 + 1;
        } while (handle->iq_sub.IQ_WDRLOC.data + 0x1f6 != pMVar15);
        uVar2 = handle->IQAPI20.WDRCurveAlignLDRtoHDR.u16LDRWDRCurve[0x1f];
        if (uVar5 < 0x10000)
        {
            if (0xffe < uVar2)
                uVar2 = 0xfff;
        }
        else
        {
            uVar5 = (u32)uVar2 + (u32)handle->IQAPI20.WDRCurveAlignLDRtoHDR.u16LDRWDRCurve[0x1e];
            if (0xffe < uVar5)
                uVar5 = 0xfff;
            uVar2 = (u16)uVar5;
        }
        *(u16 *)(handle->iq_sub.IQ_WDRLOC.data + 0x1f8) = uVar2;
        handle->IQAPI20.WDRCurveAlignLDRtoHDR.u8CompleteFlag = 1;
    }
LAB_6004dd1a:
    return 0;
}

int IQ_Patch_WDRLOC(iq_handle_t *handle)
{
    MS_U8 *pMVar1;
    MS_U8 MVar2;
    IqInput_t *pIVar3;
    IQMode_e IVar4;
    MS_U8 *pMVar5;
    MS_U8 *pMVar6;

    pIVar3 = handle->IqInput;
    if ((pIVar3->nMode == IQ_MODE_HDR) && (handle->doIPMode[0x15] != IQ_OP_API20))
        handle->iq_sub.IQ_WDRLOC.data[1] = 1;
    IVar4 = pIVar3->nMode;
    if (IVar4 == IQ_MODE_HDR)
    {
        IQ_Patch_WDRCurveAlignHDRtoLDR(handle);
    }
    else if (IVar4 == IQ_MODE_NORMAL)
        IQ_Patch_WDRCurveAlignLDRtoHDR(handle);
    IQ_Patch_WDRLOC_calc_nr_th_gain(handle);
    MVar2 = handle->iq_sub.IQ_WDRLOC.data[1];
    if (MVar2 == 0)
    {
        if ((handle->iq_sub.IQ_PFC.data[0] != 1) && (handle->iq_sub.IQ_DEFOG.data[0] != 1) )
            goto LAB_6004de9c;
        MVar2 = 1;
    }
    else
    {
        if (MVar2 != 1)
            goto LAB_6004de9c;
        MVar2 = 0;
    }
    handle->iq_sub.IQ_WDRLOC.data[0] = MVar2;
LAB_6004de9c:
    handle->iq_sub.IQ_WDRLOC.data[0x6f] = handle->iq_api20.IQ_WDRLOC[0].data[0x6f];
    pMVar1 = handle->iq_api20.IQ_WDRLOC[0].data + 0x72;
    pMVar5 = handle->iq_sub.IQ_WDRLOC.data + 0x72;
    do
    {
        pMVar6 = pMVar5 + 1;
        *pMVar5 = *pMVar1;
        pMVar1 = pMVar1 + 1;
        pMVar5 = pMVar6;
    } while (pMVar6 != handle->iq_sub.IQ_WDRLOC.data + 0x7a);
    *(u16 *)(handle->iq_sub.IQ_WDRLOC.data + 0x70) = *(u16 *)(handle->iq_api20.IQ_WDRLOC[0].data + 0x70);
    return 0;
}

int IQ_Patch_WDR_Parser_BG1(iq_handle_t *handle, MS_U8 *pBufL, MS_U8 LIdx, MS_U8 *pBufR, MS_U8 RIdx, MS_U8 HoriCnt, MS_U8 BoxWNum, MS_U8 BoxHIdx, MS_U8 BoundaryCnt)
{
    u8 bVar1;
    short sVar2;
    short sVar3;
    u16 uVar4;
    short sVar5;
    int iVar6;
    int *piVar7;
    short sVar8;
    MS_U8 *pMVar9;
    int iVar10;
    short sVar11;

    MS_S32(*paMVar12) [3];
    int iVar13;
    MS_S32 *pMVar14;
    int iVar15;
    u32 uVar16;
    MS_S32 StatisLPFIn [14] [3];
    MS_S32 StatisLPFOut [14] [3];
    uVar16 = (u32)BoundaryCnt;
    memset(StatisLPFIn,0,0xa8);
    memset(StatisLPFOut,0,0xa8);
    sVar2 = (u16)BoxWNum * 5;
    sVar11 = (u16)BoxWNum * -5 + ((sVar2 + 0xfU) & 0xff0);
    sVar2 = sVar2 + sVar11;
    sVar3 = (u16)BoxHIdx * sVar2;
    sVar5 = sVar3 + (u16)BoxWNum * 5;
    uVar4 = (u16)BoundaryCnt;
    sVar8 = sVar5 + (u16)BoundaryCnt + (u16)BoundaryCnt * 4 + -0x23;
    iVar15 = 6;
    while ( 1 )
    {
        sVar5 = sVar5 + -5;
        iVar6 = (int)sVar5;
        if (iVar6 < sVar8)
            break;
        bVar1 = pBufL[iVar6 + 1];
        StatisLPFIn[iVar15][0] = (u32)pBufL[iVar6] + (bVar1 & 0xf) * 0x100;
        StatisLPFIn[iVar15][1] = (u32)(bVar1 >> 4) | (u32)pBufL[iVar6 + 2] << 4;
        StatisLPFIn[iVar15][2] = (pBufL[iVar6 + 4] & 0xf) * 0x100 + (u32)pBufL[iVar6 + 3];
        iVar15 = (int)(short)((short)iVar15 + -1);
    }
    iVar15 = 7;
    for (sVar5 = sVar3; iVar6 = (int)sVar5, iVar6 < (short)(uVar4 * -5 + 0x23 + sVar3); sVar5 = sVar5 + 5)
    {
        bVar1 = pBufR[iVar6 + 1];
        StatisLPFIn[iVar15][0] = (u32)pBufR[iVar6] + (bVar1 & 0xf) * 0x100;
        StatisLPFIn[iVar15][1] = (u32)(bVar1 >> 4) | (u32)pBufR[iVar6 + 2] << 4;
        StatisLPFIn[iVar15][2] = (pBufR[iVar6 + 4] & 0xf) * 0x100 + (u32)pBufR[iVar6 + 3];
        iVar15 = (int)(short)((short)iVar15 + 1);
    }
    sVar5 = 0;
    pMVar14 = StatisLPFIn[6];
    do
    {
        sVar5 = sVar5 + 1;
        iVar15 = (pMVar14[3] + *pMVar14) >> 1;
        *pMVar14 = iVar15;
        pMVar14[3] = iVar15;
        pMVar14 = pMVar14 + 1;
    } while (sVar5 != 3);
    sVar5 = 0xe - uVar4;
    sVar2 = (u16)BoxHIdx * sVar2 + sVar2 + (-0x23 - sVar11);
    iVar15 = uVar16 * 0xc;
    paMVar12 = StatisLPFOut + uVar16;
    do
    {
        if (sVar5 <= (short)uVar4)
            return 0;
        sVar8 = 0;
        piVar7 = (int *)((int)StatisLPFIn[0] + iVar15);
        iVar6 = iVar15;
        do
        {
            if ((u16)(uVar4 - 3) < 8)
            {
                *(int *)((int)StatisLPFOut[0] + iVar6) = (int)((u32)handle->StitchParam.stParam.u16Coeff[3] * (piVar7[-9] + piVar7[9]) + *piVar7 * (u32)handle->StitchParam.stParam.u16Coeff[0] + (u32)handle->StitchParam.stParam.u16Coeff[1] * (piVar7[3] + piVar7[-3]) + (u32)handle->StitchParam.stParam.u16Coeff[2] * (piVar7[-6] + piVar7[6])) >> 8;
            }
            else
                *(int *)((int)StatisLPFOut[0] + iVar6) = *piVar7;
            sVar8 = sVar8 + 1;
            iVar6 = iVar6 + 4;
            piVar7 = piVar7 + 1;
        } while (sVar8 != 3);
        if ((short)uVar4 < 7)
        {
            if (handle->StitchParam.stParam.u8EnRefreshBuf0[LIdx] == 1)
            {
                sVar8 = (u16)BoundaryCnt * 5 + sVar2;
                if (uVar16 == 0)
                    sVar8 = sVar2;
                sVar8 = uVar4 * 5 + sVar8;
                iVar6 = (*paMVar12)[0];
                pMVar9 = pBufL;
            LAB_6004e0fe:
                iVar10 = (int)sVar8;
                pMVar9[iVar10] = (MS_U8)iVar6;
                iVar13 = (*paMVar12)[1];
                pMVar9[iVar10 + 1] = (u8)((u32)(iVar6 << 0x14) >> 0x1c) + (s8)(iVar13 << 4);
                pMVar9[iVar10 + 2] = (MS_U8)(iVar13 >> 4);
                iVar6 = (*paMVar12)[2];
                pMVar9[iVar10 + 3] = (MS_U8)iVar6;
                pMVar9[iVar10 + 4] = (u8)((u32)(iVar6 << 0x14) >> 0x1c);
            }
        }
        else if (handle->StitchParam.stParam.u8EnRefreshBuf1[RIdx] == 1)
        {
            iVar6 = (*paMVar12)[0];
            sVar8 = uVar4 * 5 + sVar3 + -0x23;
            pMVar9 = pBufR;
            goto LAB_6004e0fe;
        }
        paMVar12 = paMVar12 + 1;
        iVar15 = iVar15 + 0xc;
        uVar4 = uVar4 + 1;
    } while ( 1 );
}

int IQ_Patch_WDR_Parser_BG2(iq_handle_t *handle, MS_U32 *pBufL, MS_U8 LIdx, MS_U32 *pBufR, MS_U8 RIdx, MS_U8 HoriCnt, MS_U8 BoxWNum, MS_U8 BoxHIdx, MS_U8 BoundaryCnt)
{
    void *p0;
    void *p0_00;
    int iVar1;
    int *piVar2;
    int *piVar3;
    int *piVar4;
    int iVar5;
    u8 *pbVar6;
    int iVar7;
    MS_U32 *pMVar8;
    u32 uVar9;
    u32 uVar10;
    int iVar11;
    int *local_50;

    uVar10 = (u32)BoundaryCnt;
    p0 = CamOsMemCalloc(1,0x230);
    p0_00 = CamOsMemCalloc(1,0x230);
    if ((p0 != NULL) && (p0_00 != NULL))
    {
        uVar9 = (BoxWNum + 1) * 0xf;
        iVar5 = uVar9 - 0xf;
        iVar11 = (uVar9 & 0xfffffff0) + (u32)BoxWNum * -0xf;
        iVar1 = iVar5 + iVar11;
        iVar7 = iVar1 * (u32)BoxHIdx;
        iVar5 = iVar5 + iVar7;
        piVar3 = (int *)((int)p0 + 0x150);
        pbVar6 = (u8 *)(iVar5 + (int)pBufL);
        while ((int)(uVar10 * 0xf + -0x69 + iVar5) <= (int)(pbVar6 + (-0xf - (int)pBufL)))
        {
            *piVar3 = (pbVar6[-0xe] & 0xf) * 0x100 + (u32)pbVar6[-0xf];
            piVar3[1] = (u32)pbVar6[-0xd] << 4 | (u32)(pbVar6[-0xe] >> 4);
            piVar3[2] = (pbVar6[-0xb] & 0xf) * 0x100 + (u32)pbVar6[-0xc];
            piVar3[3] = (u32)pbVar6[-10] << 4 | (u32)(pbVar6[-0xb] >> 4);
            piVar3[4] = (pbVar6[-8] & 0xf) * 0x100 + (u32)pbVar6[-9];
            piVar3[5] = (u32)pbVar6[-7] << 4 | (u32)(pbVar6[-8] >> 4);
            piVar3[6] = (pbVar6[-5] & 0xf) * 0x100 + (u32)pbVar6[-6];
            piVar3[7] = (u32)pbVar6[-4] << 4 | (u32)(pbVar6[-5] >> 4);
            piVar3[8] = (pbVar6[-2] & 0xf) * 0x100 + (u32)pbVar6[-3];
            piVar3[9] = (u32)pbVar6[-1] << 4 | (u32)(pbVar6[-2] >> 4);
            piVar3 = piVar3 + -0xe;
            pbVar6 = pbVar6 + -0xf;
        }
        piVar3 = (int *)((int)p0 + 0x188);
        pMVar8 = (MS_U32 *)((int)pBufR + iVar7);
        while ( 1 )
        {
            if ((int)(uVar10 * -0xf + 0x69 + iVar7) <= (int)pMVar8 - (int)pBufR)
                break;
            *piVar3 = (*(u8 *)((int)pMVar8 + 1) & 0xf) * 0x100 + (u32)(u8)*pMVar8;
            piVar3[1] = (u32)*(u8 *)((int)pMVar8 + 2) << 4 | (u32)(*(u8 *)((int)pMVar8 + 1) >> 4);
            piVar3[2] = ((u8)pMVar8[1] & 0xf) * 0x100 + (u32)*(u8 *)((int)pMVar8 + 3);
            piVar3[3] = (u32)*(u8 *)((int)pMVar8 + 5) << 4 | (u32)(u8)((u8)pMVar8[1] >> 4);
            piVar3[4] = (*(u8 *)((int)pMVar8 + 7) & 0xf) * 0x100 + (u32)*(u8 *)((int)pMVar8 + 6);
            piVar3[5] = (u32)(u8)pMVar8[2] << 4 | (u32)(*(u8 *)((int)pMVar8 + 7) >> 4);
            piVar3[6] = (*(u8 *)((int)pMVar8 + 10) & 0xf) * 0x100 + (u32)*(u8 *)((int)pMVar8 + 9);
            piVar3[7] = (u32)*(u8 *)((int)pMVar8 + 0xb) << 4 | (u32)(*(u8 *)((int)pMVar8 + 10) >> 4) ;
            piVar3[8] = (*(u8 *)((int)pMVar8 + 0xd) & 0xf) * 0x100 + (u32)(u8)pMVar8[3];
            piVar3[9] = (u32)*(u8 *)((int)pMVar8 + 0xe) << 4 | (u32)(*(u8 *)((int)pMVar8 + 0xd) >> 4);
            piVar3 = piVar3 + 0xe;
            pMVar8 = (MS_U32 *)((int)pMVar8 + 0xf);
        }
        piVar3 = (int *)((int)p0 + 0x14c);
        do
        {
            piVar4 = piVar3 + 1;
            iVar5 = (piVar3[0xf] + *piVar4) >> 1;
            *piVar4 = iVar5;
            piVar3[0xf] = iVar5;
            piVar3 = piVar4;
        } while (piVar4 != (int *)((int)p0 + 0x174));
        iVar11 = (iVar1 + iVar7) - iVar11;
        piVar4 = (int *)((int)p0_00 + uVar10 * 0x38);
        iVar1 = uVar10 * 0xf + iVar7 + (int)pBufR;
        piVar3 = (int *)((uVar10 - 1) * 0x38 + (int)p0);
        for (uVar9 = uVar10 - 3; (int)(uVar9 + 3) < (int)(0xe - uVar10); uVar9 = uVar9 + 1)
        {
            iVar5 = 0;
            piVar2 = piVar3 + 0xe;
            local_50 = piVar4;
            do
            {
                if (uVar9 < 8)
                {
                    *local_50 = (int)((u32)handle->StitchParam.stParam.u16Coeff[3] * (piVar2[-0x2a] + piVar2[0x2a]) + (u32)handle->StitchParam.stParam.u16Coeff[2] * (piVar2[-0x1c] + piVar2[0x1c]) + (u32)handle->StitchParam.stParam.u16Coeff[1] * (piVar3[iVar5 + 0x1c] + piVar3[iVar5]) + (u32)handle->StitchParam.stParam.u16Coeff[0] * *piVar2) >> 8;
                }
                else
                    *local_50 = *piVar2;
                iVar5 = iVar5 + 1;
                local_50 = local_50 + 1;
                piVar2 = piVar2 + 1;
            } while (iVar5 != 10);
            if ((int)(uVar9 + 3) < 7)
            {
                if (handle->StitchParam.stParam.u8EnRefreshBuf0[LIdx] == 1)
                {
                    iVar5 = (short)(u16)BoundaryCnt * 0xf + iVar11;
                    if (uVar10 == 0)
                        iVar5 = iVar11;
                    iVar5 = uVar9 * 0xf + iVar5 + -0x3c;
                    *(s8 *)((int)pBufL + iVar5) = (s8)*piVar4;
                    *(u8 *)((int)pBufL + iVar5 + 1) = (u8)((u32)(*piVar4 << 0x14) >> 0x1c) + (s8)(piVar4[1] << 4);
                    *(s8 *)((int)pBufL + iVar5 + 2) = (s8)(piVar4[1] >> 4);
                    *(s8 *)((int)pBufL + iVar5 + 3) = (s8)piVar4[2];
                    *(u8 *)((int)pBufL + iVar5 + 4) = (u8)((u32)(piVar4[2] << 0x14) >> 0x1c) + (s8)(piVar4[3] << 4);
                    *(s8 *)((int)pBufL + iVar5 + 5) = (s8)(piVar4[3] >> 4);
                    *(s8 *)((int)pBufL + iVar5 + 6) = (s8)piVar4[4];
                    *(u8 *)((int)pBufL + iVar5 + 7) = (u8)((u32)(piVar4[4] << 0x14) >> 0x1c) + (s8)(piVar4[5] << 4);
                    *(s8 *)((int)pBufL + iVar5 + 8) = (s8)(piVar4[5] >> 4);
                    *(s8 *)((int)pBufL + iVar5 + 9) = (s8)piVar4[6];
                    *(u8 *)((int)pBufL + iVar5 + 10) = (u8)((u32)(piVar4[6] << 0x14) >> 0x1c) + (s8)(piVar4[7] << 4);
                    *(s8 *)((int)pBufL + iVar5 + 0xb) = (s8)(piVar4[7] >> 4);
                    *(s8 *)((int)pBufL + iVar5 + 0xc) = (s8)piVar4[8];
                    *(u8 *)((int)pBufL + iVar5 + 0xd) = (u8)((u32)(piVar4[8] << 0x14) >> 0x1c) + (s8)(piVar4[9] << 4);
                    *(s8 *)((int)pBufL + iVar5 + 0xe) = (s8)(piVar4[9] >> 4);
                }
            }
            else if (handle->StitchParam.stParam.u8EnRefreshBuf1[RIdx] == 1)
            {
                *(s8 *)(iVar1 + -0x69) = (s8)*piVar4;
                *(u8 *)(iVar1 + -0x68) = (u8)((u32)(*piVar4 << 0x14) >> 0x1c) + (s8)(piVar4[1] << 4);
                *(s8 *)(iVar1 + -0x67) = (s8)(piVar4[1] >> 4);
                *(s8 *)(iVar1 + -0x66) = (s8)piVar4[2];
                *(u8 *)(iVar1 + -0x65) = (u8)((u32)(piVar4[2] << 0x14) >> 0x1c) + (s8)(piVar4[3] << 4);
                *(s8 *)(iVar1 + -100) = (s8)(piVar4[3] >> 4);
                *(s8 *)(iVar1 + -99) = (s8)piVar4[4];
                *(u8 *)(iVar1 + -0x62) = (u8)((u32)(piVar4[4] << 0x14) >> 0x1c) + (s8)(piVar4[5] << 4);
                *(s8 *)(iVar1 + -0x61) = (s8)(piVar4[5] >> 4);
                *(s8 *)(iVar1 + -0x60) = (s8)piVar4[6];
                *(u8 *)(iVar1 + -0x5f) = (u8)((u32)(piVar4[6] << 0x14) >> 0x1c) + (s8)(piVar4[7] << 4);
                *(s8 *)(iVar1 + -0x5e) = (s8)(piVar4[7] >> 4);
                *(s8 *)(iVar1 + -0x5d) = (s8)piVar4[8];
                *(u8 *)(iVar1 + -0x5c) = (u8)((u32)(piVar4[8] << 0x14) >> 0x1c) + (s8)(piVar4[9] << 4);
                *(s8 *)(iVar1 + -0x5b) = (s8)(piVar4[9] >> 4);
            }
            piVar4 = piVar4 + 0xe;
            iVar1 = iVar1 + 0xf;
            piVar3 = piVar3 + 0xe;
        }
    }
    CamOsMemRelease(p0_00);
    CamOsMemRelease(p0);
    return 0;
}

int IQ_Patch_StitchFIRHori(iq_handle_t *handle)
{
    return hal_DoIqStitchLPF(handle);
}


int IQ_Patch_SpikeNR(iq_handle_t *handle)
{
    MS_U32 MVar1;
    u32 uVar2;
    MS_U8 MVar3;

    MVar1 = IQ_DOINTER_TEMP(handle,(u32)handle->IQAPI20.TEMP.stAuto.stParaAPI[handle->ChipTemp_ind_L].u8NRDeSpikeRatio, (u32)handle->IQAPI20.TEMP.stAuto.stParaAPI[handle->ChipTemp_ind_now].u8NRDeSpikeRatio, (u32)handle->IQAPI20.TEMP.stManual.stParaAPI.u8NRDeSpikeRatio,0x32);
    uVar2 = (u32)handle->iq_sub.IQ_SpikeNR.data[2] * (MVar1 & 0xff);
    if (uVar2 < 800)
    {
        MVar3 = (MS_U8)(((u32)((u64)uVar2 * 0x51eb851f >> 0x20) & 0xfff) >> 4);
    }
    else
        MVar3 = 15;
    handle->iq_sub.IQ_SpikeNR.data[2] = MVar3;
    return 0;
}

int IQ_Patch_SDC(iq_handle_t *handle)
{
    return 0;
}

int IQ_Patch_DM(iq_handle_t *handle)
{
    return 0;
}

int IQ_Patch_GAMA_C2A_ISP(iq_handle_t *handle)
{
    return 0;
}

int IQ_Patch_R2Y(iq_handle_t *handle)
{
    return 0;
}

int IQ_Patch_YC_CT(iq_handle_t *handle)
{
    return 0;
}

int IQ_Patch_DARK_SHADING(iq_handle_t *handle)
{
    return 0;
}

int IQ_Patch_DEFOG(iq_handle_t *handle)
{
    return 0;
}

int IQ_Patch_NLM(iq_handle_t *handle)
{
    return 0;
}

int IQ_Patch_XNR(iq_handle_t *handle)
{
    return 0;
}

int IQ_Patch_ROI(iq_handle_t *handle)
{
    MS_U8 *pMVar1;
    MS_U8 *pMVar2;
    MS_U8 *pMVar3;
    MS_U8 *pMVar4;
    MS_U8 *pMVar5;

    handle->iq_sub.IQ_YEE.data[6] = handle->iq_api20.IQ_YEE[0].data[6];
    handle->iq_sub.IQ_YEE1.data[5] = handle->iq_api20.IQ_YEE1[0].data[5];
    handle->iq_sub.IQ_GNR.data[5] = handle->iq_api20.IQ_GNR[0].data[5];
    pMVar1 = handle->iq_api20.IQ_GNR[0].data + 0x9f;
    pMVar2 = handle->iq_api20.IQ_YEE1[0].data + 0x5a;
    pMVar3 = handle->iq_sub.IQ_YEE.data + 0x9d;
    pMVar5 = handle->iq_api20.IQ_YEE[0].data + 0x9d;
    do
    {
        pMVar4 = pMVar3 + 1;
        *pMVar3 = *pMVar5;
        pMVar3[0x1c2] = *pMVar2;
        pMVar3[0x490] = *pMVar1;
        pMVar1 = pMVar1 + 1;
        pMVar2 = pMVar2 + 1;
        pMVar3 = pMVar4;
        pMVar5 = pMVar5 + 1;
    } while (pMVar4 != handle->iq_sub.IQ_YEE.data + 0xa5);
    return 0;
}

int IQ_Patch_YEE(iq_handle_t *handle)
{
    MS_U8 u8SharpnessRatio[2];
    MS_U8 i;

    for (i = 0; i < 2; i++)
        u8SharpnessRatio[i] = IQ_TEMP_RATIO(handle, u8SharpnessRatio[i], 50);
    for (i = 0; i < 9; i++) {
        IQ_U8(handle->iq_sub.IQ_YEE, YEE, DBG_IQ_YEE_SCALE_P)[i] =
            IQ_MIN(IQ_U8(handle->iq_sub.IQ_YEE, YEE, DBG_IQ_YEE_SCALE_P)[i] * u8SharpnessRatio[0] / 50, 255);
        IQ_U8(handle->iq_sub.IQ_YEE, YEE, DBG_IQ_YEE_SCALE_N)[i] =
            IQ_MIN(IQ_U8(handle->iq_sub.IQ_YEE, YEE, DBG_IQ_YEE_SCALE_N)[i] * u8SharpnessRatio[1] / 50, 255);
    }
    return 0;
}

int IQ_Patch_YEE1(iq_handle_t *handle)
{
    MS_U8 *pScaleP = IQ_U8(handle->iq_sub.IQ_YEE1, YEE1, DBG_IQ_YEE1_SCALE_P);
    MS_U8 *pScaleN = IQ_U8(handle->iq_sub.IQ_YEE1, YEE1, DBG_IQ_YEE1_SCALE_N);
    MS_U8 u8SharpnessRatio[2];
    int i;

    for (i = 0; i < 2; i++)
        u8SharpnessRatio[i] = IQ_TEMP_RATIO(handle, u8SharpnessRatio[i], 50);
    for (i = 0; i < 9; i++) {
        pScaleP[i] = IQ_MIN(pScaleP[i] * u8SharpnessRatio[0] / 50, 255);
        pScaleN[i] = IQ_MIN(pScaleN[i] * u8SharpnessRatio[1] / 50, 255);
    }
    return 0;
}

int IQ_Patch_SIIR(iq_handle_t *handle)
{
    return 0;
}

int IQ_Patch_ACLUT(iq_handle_t *handle)
{
    return 0;
}

int IQ_Patch_PFC(iq_handle_t *handle)
{
    return 0;
}

int IQ_Patch_GNR(iq_handle_t *handle)
{
    MS_U8 u8NRLumaRatio;
    IQ_GNR_CFG *pGNR = &handle->iq_sub.IQ_GNR;

    u8NRLumaRatio = IQ_TEMP_RATIO(handle, u8NRLumaRatio, 50);
    IQ_U8(*pGNR, GNR, DBG_IQ_GNR_SMO_STR)[0] =
        IQ_CLIP(128 - (128 - IQ_U8(*pGNR, GNR, DBG_IQ_GNR_SMO_STR)[0]) * u8NRLumaRatio / 50, 0, 128);
    IQ_U8(*pGNR, GNR, DBG_IQ_GNR_SMO_STR)[1] =
        IQ_CLIP(128 - (128 - IQ_U8(*pGNR, GNR, DBG_IQ_GNR_SMO_STR)[1]) * u8NRLumaRatio / 50, 0, 128);
    IQ_U16(*pGNR, GNR, DBG_IQ_GNR_NRSTR)[0] = IQ_MIN(IQ_U16(*pGNR, GNR, DBG_IQ_GNR_NRSTR)[0] * u8NRLumaRatio / 50, 256);
    IQ_U16(*pGNR, GNR, DBG_IQ_GNR_NRSTR)[1] = IQ_MIN(IQ_U16(*pGNR, GNR, DBG_IQ_GNR_NRSTR)[1] * u8NRLumaRatio / 50, 256);
    return 0;
}

int IQ_Patch_UVM(iq_handle_t *handle)
{
    return 0;
}

int IQ_Patch_WDRGBL(iq_handle_t *handle)
{
    return 0;
}

int IQ_Patch_LCE(iq_handle_t *handle)
{
    return 0;
}

int IQ_Patch_DLC(iq_handle_t *handle)
{
    return 0;
}

int IQ_Patch_UVC(iq_handle_t *handle)
{
    return 0;
}

int IQ_Patch_IXC(iq_handle_t *handle)
{
    return 0;
}

int IQ_Patch_FCC(iq_handle_t *handle)
{
    return 0;
}

int IQ_Patch_ACK(iq_handle_t *handle)
{
    return 0;
}

int IQ_Patch_ADJUV(iq_handle_t *handle)
{
    return 0;
}

int IQ_Patch_MXNR(iq_handle_t *handle)
{
    return 0;
}

int IQ_Patch_YUVGAMA(iq_handle_t *handle)
{
    return 0;
}

int IQ_Patch_YCUVM10(iq_handle_t *handle)
{
    MS_U32 MVar1;
    u32 uVar2;
    u8 bVar3;
    u32 uVar4;

    MVar1 = IQ_DOINTER_TEMP(handle,(u32)handle->IQAPI20.TEMP.stAuto.stParaAPI[handle->ChipTemp_ind_L].u8SaturationRatio, (u32)handle->IQAPI20.TEMP.stAuto.stParaAPI[handle->ChipTemp_ind_now].u8SaturationRatio, (u32)handle->IQAPI20.TEMP.stManual.stParaAPI.u8SaturationRatio,0x32);
    uVar4 = (u32)handle->iq_sub.IQ_YCUVM10.data[4];
    uVar2 = MVar1 & 0xff;
    if ((s8)handle->iq_sub.IQ_YCUVM10.data[4] < 0)
    {
        uVar4 = uVar2 * (uVar4 - 0x80);
        if ((int)uVar4 < 0x1900)
        {
            bVar3 = (u8)(((u32)((u64)uVar4 * 0x51eb851f >> 0x20) & 0xfff) >> 4) ^ 0x80;
        }
        else
            bVar3 = 0xff;
    }
    else
    {
        uVar4 = uVar2 * uVar4;
        if (uVar4 < 0x1900)
        {
            bVar3 = (u8)(((u32)((u64)uVar4 * 0x51eb851f >> 0x20) & 0xfff) >> 4);
        }
        else
            bVar3 = 0x7f;
    }
    handle->iq_sub.IQ_YCUVM10.data[4] = bVar3;
    uVar4 = (u32)handle->iq_sub.IQ_YCUVM10.data[7];
    if ((s8)handle->iq_sub.IQ_YCUVM10.data[7] < 0)
    {
        uVar2 = uVar2 * (uVar4 - 0x80);
        if ((int)uVar2 < 0x1900)
        {
            bVar3 = (u8)(((u32)((u64)uVar2 * 0x51eb851f >> 0x20) & 0xfff) >> 4) ^ 0x80;
        }
        else
            bVar3 = 0xff;
    }
    else
    {
        uVar2 = uVar2 * uVar4;
        if (uVar2 < 0x1900)
        {
            bVar3 = (u8)(((u32)((u64)uVar2 * 0x51eb851f >> 0x20) & 0xfff) >> 4);
        }
        else
            bVar3 = 0x7f;
    }
    handle->iq_sub.IQ_YCUVM10.data[7] = bVar3;
    if (handle->IQAPI20.CTG_Flag.uColorToGray == 1)
    {
        handle->iq_sub.IQ_YCUVM10.data[0] = 1;
        handle->iq_sub.IQ_YCUVM10.data[4] = 0;
        handle->iq_sub.IQ_YCUVM10.data[5] = 0;
        handle->iq_sub.IQ_YCUVM10.data[6] = 0;
        handle->iq_sub.IQ_YCUVM10.data[7] = 0;
    }
    return 0;
}

int IQ_Patch_COLORTRANS(iq_handle_t *handle)
{
    return 0;
}

int IQ_IP_Bypass_ALL(iq_handle_t *handle, MS_U8 IQ_Debug_Print_Flag, MS_U8 ENU_ID)
{
    IQ_DECOMP_CFG *cfg;
    IQ_DOBC_CFG *cfg_00;
    IQ_OBC_P1_CFG *cfg_01;
    IQ_LSC_CFG *cfg_02;
    IQ_ALSC_CFG *cfg_03;
    IQ_HDR_CFG *cfg_04;
    IQ_GAMA_16to12_CFG *cfg_05;
    IQ_ANTICT_CFG *cfg_06;
    IQ_RGBIR_CFG *cfg_07;
    IQ_SpikeNR_CFG *cfg_08;
    IQ_DM_CFG *cfg_09;
    IQ_CCM_CFG *cfg_10;
    IQ_HSV_CFG *cfg_11;
    IQ_GAMA_C2A_ISP_CFG *cfg_12;
    IQ_R2Y_CFG *cfg_13;
    IQ_XNR_CFG *cfg_14;
    IQ_YEE_CFG *cfg_15;
    IQ_YEE1_CFG *cfg_16;
    IQ_SIIR_CFG *cfg_17;
    IQ_PFC_CFG *cfg_18;
    IQ_GNR_CFG *cfg_19;
    IQ_ADJUV_CFG *cfg_20;
    IQ_YUVGAMA_CFG *cfg_21;
    IQ_YCUVM10_CFG *cfg_22;
    IQ_COLORTRANS_CFG *cfg_23;
    IQ_DARK_SHADING_CFG *cfg_24;
    IQ_YC_CT_CFG *cfg_25;

    switch (ENU_ID)
    {
        case 0:
            cfg = &handle->iq_sub.IQ_DECOMP;
            cfg->data[0] = 0;
            IspRegSetDECOMP(handle,cfg);
            handle->doIPEn[0] = IQ_OFF;
            break;
        case 2:
            handle->iq_sub.IQ_NR3D.data[0xc] = 0;
            IspRegSetNR3D(handle,&handle->iq_sub.IQ_NR3D);
            handle->doIPEn[2] = IQ_OFF;
            break;
        case '\a':
            cfg_01 = &handle->iq_sub.IQ_OBC_P1;
            cfg_01->data[0] = 0;
            IspRegSetOBC_P1(handle,cfg_01);
            handle->doIPEn[7] = IQ_OFF;
            break;
        case '\n':
            cfg_02 = &handle->iq_sub.IQ_LSC;
            cfg_02->data[0] = 0;
            IspRegSetLSC(handle,cfg_02);
            handle->doIPEn[10] = IQ_OFF;
            break;
        case '\f':
            cfg_03 = &handle->iq_sub.IQ_ALSC;
            cfg_03->data[0] = 0;
            IspRegSetALSC(handle,cfg_03);
            handle->doIPEn[0xc] = IQ_OFF;
            break;
        case 14:
            cfg_04 = &handle->iq_sub.IQ_HDR;
            cfg_04->data[0] = 0;
            IspRegSetHDR(handle,cfg_04);
            handle->doIPEn[0xe] = IQ_OFF;
            break;
        case 15:
            cfg_05 = &handle->iq_sub.IQ_GAMA_16to12;
            cfg_05->data[0] = 0;
            IspRegSetGAMA_16to12(handle,cfg_05);
            handle->doIPEn[0xf] = IQ_OFF;
            break;
        case 16:
            handle->iq_sub.IQ_DPC.data[3] = 0;
            handle->iq_sub.IQ_DPC.data[4] = 0;
            IspRegSetDPC(handle,&handle->iq_sub.IQ_DPC);
            handle->doIPEn[0x10] = IQ_OFF;
            break;
        case 18:
            cfg_06 = &handle->iq_sub.IQ_ANTICT;
            cfg_06->data[0] = 0;
            IspRegSetANTICT(handle,cfg_06);
            handle->doIPEn[0x12] = IQ_OFF;
            break;
        case 19:
            cfg_07 = &handle->iq_sub.IQ_RGBIR;
            cfg_07->data[0] = 0;
            IspRegSetRGBIR(handle,cfg_07);
            handle->doIPEn[0x13] = IQ_OFF;
            break;
        case 21:
            handle->iq_sub.IQ_WDRLOC.data[1] = 0;
            IspRegSetWDRLOC(handle,&handle->iq_sub.IQ_WDRLOC);
            handle->doIPEn[0x15] = IQ_OFF;
            break;
        case 22:
            cfg_08 = &handle->iq_sub.IQ_SpikeNR;
            cfg_08->data[0] = 0;
            IspRegSetSpikeNR(handle,cfg_08);
            handle->doIPEn[0x16] = IQ_OFF;
            break;
        case 24:
            cfg_09 = &handle->iq_sub.IQ_DM;
            cfg_09->data[0] = 0;
            IspRegSetDM(handle,cfg_09);
            handle->doIPEn[0x18] = IQ_OFF;
            break;
        case 25:
            cfg_10 = &handle->iq_sub.IQ_CCM;
            cfg_10->data[0] = 0;
            IspRegSetCCM(handle,cfg_10);
            handle->doIPEn[0x19] = IQ_OFF;
            break;
        case 26:
            cfg_11 = &handle->iq_sub.IQ_HSV;
            cfg_11->data[0] = 0;
            IspRegSetHSV(handle,cfg_11);
            handle->doIPEn[0x1a] = IQ_OFF;
            break;
        case 27:
            cfg_12 = &handle->iq_sub.IQ_GAMA_C2A_ISP;
            cfg_12->data[0] = 0;
            IspRegSetGAMA_C2A_ISP(handle,cfg_12);
            handle->doIPEn[0x1b] = IQ_OFF;
            break;
        case 28:
            cfg_13 = &handle->iq_sub.IQ_R2Y;
            cfg_13->data[0] = 0;
            IspRegSetR2Y(handle,cfg_13);
            handle->doIPEn[0x1c] = IQ_OFF;
            break;
        case 30:
            cfg_14 = &handle->iq_sub.IQ_XNR;
            cfg_14->data[0] = 0;
            IspRegSetXNR(handle,cfg_14);
            handle->doIPEn[0x1e] = IQ_OFF;
            break;
        case 31:
            cfg_15 = &handle->iq_sub.IQ_YEE;
            cfg_15->data[0] = 0;
            IspRegSetYEE(handle,cfg_15);
            handle->doIPEn[0x1f] = IQ_OFF;
            break;
        case ' ':
            cfg_17 = &handle->iq_sub.IQ_SIIR;
            cfg_17->data[0] = 0;
            IspRegSetSIIR(handle,cfg_17);
            handle->doIPEn[0x20] = IQ_OFF;
            break;
        case '\"':
            cfg_18 = &handle->iq_sub.IQ_PFC;
            cfg_18->data[0] = 0;
            IspRegSetPFC(handle,cfg_18);
            handle->doIPEn[0x22] = IQ_OFF;
            break;
        case '#':
            cfg_19 = &handle->iq_sub.IQ_GNR;
            cfg_19->data[0] = 0;
            IspRegSetGNR(handle,cfg_19);
            handle->doIPEn[0x23] = IQ_OFF;
            break;
        case ',':
            cfg_20 = &handle->iq_sub.IQ_ADJUV;
            cfg_20->data[0] = 0;
            cfg_20->data[1] = 0;
            IspRegSetADJUV(handle,cfg_20);
            handle->doIPEn[0x2c] = IQ_OFF;
            break;
        case '.':
            cfg_21 = &handle->iq_sub.IQ_YUVGAMA;
            cfg_21->data[0] = 0;
            IspRegSetYUVGAMA(handle,cfg_21);
            handle->doIPEn[0x2e] = IQ_OFF;
            break;
        case '/':
            cfg_22 = &handle->iq_sub.IQ_YCUVM10;
            cfg_22->data[0] = 0;
            IspRegSetYCUVM10(handle,cfg_22);
            handle->doIPEn[0x2f] = IQ_OFF;
            break;
        case '0':
            cfg_23 = &handle->iq_sub.IQ_COLORTRANS;
            cfg_23->data[0] = 0;
            IspRegSetCOLORTRANS(handle,cfg_23);
            handle->doIPEn[0x30] = IQ_OFF;
            break;
        case '9':
            cfg_16 = &handle->iq_sub.IQ_YEE1;
            cfg_16->data[0] = 0;
            IspRegSetYEE1(handle,cfg_16);
            handle->doIPEn[0x39] = IQ_OFF;
            break;
        case ':':
            cfg_24 = &handle->iq_sub.IQ_DARK_SHADING;
            cfg_24->data[0] = 0;
            IspRegSetDARK_SHADING(handle,cfg_24);
            handle->doIPEn[0x3a] = IQ_OFF;
            break;
        case ';':
            cfg_25 = &handle->iq_sub.IQ_YC_CT;
            cfg_25->data[0] = 0;
            IspRegSetYC_CT(handle,cfg_25);
            handle->doIPEn[0x3b] = IQ_OFF;
            break;
        case '=':
            handle->iq_sub.IQ_YC_CT.data[0] = 0;
            IspRegSetDEFOG(handle,&handle->iq_sub.IQ_DEFOG);
            handle->doIPEn[0x3d] = IQ_OFF;
            break;
        case '@':
            cfg_00 = &handle->iq_sub.IQ_DOBC;
            cfg_00->data[0] = 0;
            IspRegSetDOBC(handle,cfg_00);
            handle->doIPEn[0x40] = IQ_OFF;
    }
    return 0;
}

int IQ_Yuv2Bayer_Init(iq_handle_t *handle)
{
    MS_S32 i;

    for (i = 0; i < ENU_BLKMAX; i++) {
        if (i != ENU_DM && i != ENU_R2Y)
            IQ_IP_Bypass_ALL(handle, 0, i);
    }
    return 0;
}

int IQ_Yuv_Init(iq_handle_t *handle)
{
    MS_S32 i;

    for (i = 0; i < ENU_BLKMAX; i++)
        IQ_IP_Bypass_ALL(handle, 0, i);
    return 0;
}

int hal_IQ_InitTriggerMode(iq_handle_t *handle)
{
    u8 bVar1;
    MS_U8 MVar2;
    IQ_PARA_CODE IVar3;
    int iVar4;
    IQ_PARA_CODE *pIVar5;
    MI_BOOL bVar6;

    handle->doIP[0] = IQ_PA_ISO;
    handle->doIP[2] = IQ_PA_ISO;
    handle->doIP[0x40] = IQ_PA_ISO;
    handle->doIP[7] = IQ_PA_ISO;
    handle->doIP[10] = IQ_PA_CCT;
    handle->doIP[0xc] = IQ_PA_CCT;
    handle->doIP[0xe] = IQ_PA_ALL;
    handle->doIP[0xf] = IQ_PA_ISO;
    handle->doIP[0x10] = IQ_PA_ISO;
    handle->doIP[0x12] = IQ_PA_ISO;
    handle->doIP[0x13] = IQ_PA_ISO;
    handle->doIP[0x15] = IQ_PA_ISO;
    handle->doIP[0x16] = IQ_PA_ISO;
    handle->doIP[0x18] = IQ_PA_ISO;
    handle->doIP[0x19] = IQ_PA_ALL;
    handle->doIP[0x1a] = IQ_PA_ALL;
    handle->doIP[0x1b] = IQ_PA_ISO;
    handle->doIP[0x1c] = IQ_PA_ISO;
    handle->doIP[0x1e] = IQ_PA_ISO;
    handle->doIP[0x1f] = IQ_PA_ISO;
    handle->doIP[0x39] = IQ_PA_ISO;
    handle->doIP[0x20] = IQ_PA_ISO;
    handle->doIP[0x22] = IQ_PA_ALL;
    handle->doIP[0x23] = IQ_PA_ISO;
    handle->doIP[0x2c] = IQ_PA_ISO;
    handle->doIP[0x2e] = IQ_PA_ISO;
    handle->doIP[0x2f] = IQ_PA_ISO;
    handle->doIP[0x30] = IQ_PA_ISO;
    handle->doISOCnt = 0;
    handle->doCCTCnt = 0;
    handle->doIP[0x3a] = IQ_PA_ISO;
    handle->doIP[0x3b] = IQ_PA_ISO;
    handle->doIP[0x3d] = IQ_PA_ISO;
    iVar4 = 0;
    handle->doIP[0x31] = IQ_PA_INIT;
    handle->doIP[0x32] = IQ_PA_INIT;
    handle->doIP[0x33] = IQ_PA_INIT;
    handle->doIP[0x34] = IQ_PA_INIT;
    handle->doIP[0x35] = IQ_PA_INIT;
    handle->doIP[0x36] = IQ_PA_INIT;
    pIVar5 = handle->doIP;
    do
    {
        IVar3 = *pIVar5;
        if ((IVar3 != IQ_PA_INIT) && (IVar3 != IQ_PA_KEEP))
        {
            bVar1 = handle->doALLCnt;
            MVar2 = (MS_U8)iVar4;
            handle->doALL[bVar1] = MVar2;
            handle->doALLCnt = bVar1 + 1;
            if (IVar3 - IQ_PA_ALL < 2)
            {
                bVar1 = handle->doISOCnt;
                bVar6 = IVar3 == IQ_PA_ALL;
                handle->doISO[bVar1] = MVar2;
                handle->doISOCnt = bVar1 + 1;
            }
            else
                bVar6 = IVar3 == IQ_PA_CCT;
            if (bVar6)
            {
                bVar1 = handle->doCCTCnt;
                handle->doCCT[bVar1] = MVar2;
                handle->doCCTCnt = bVar1 + 1;
            }
        }
        iVar4 = iVar4 + 1;
        pIVar5[200] = IQ_OP_TUN;
        pIVar5[0x14c] = IQ_IP_TRIG_KEEP;
        pIVar5[0x18e] = 0xff;
        pIVar5 = pIVar5 + 1;
    } while (iVar4 != 0x42);
    return 0;
}

int hal_IQ_InitIPstatus(iq_handle_t *handle)
{
    MS_S32 i;

    for (i = 0; i < ENU_BLKMAX; i++)
        handle->doIPEn[i] = IQ_ON;
    return 0;
}

int hal_IQ_SetNeMode(iq_handle_t *handle)
{
    handle->NR3D_CALI_NE_ENABLE = IQ_ON;
    return 0;
}

int hal_IQ_Set_INIT(iq_handle_t *handle)
{
    IQ_SET_INIT(handle, IQ_OP_TUN);
    IQ_SET_ITP(handle, IQ_OP_TUN);
    return 0;
}

int hal_IQ_Set_ALL(iq_handle_t *handle, MS_U8 ip_ind, MS_U8 isoind, MS_U8 mod)
{
    u16 uVar1;
    u16 uVar2;
    u32 uVar3;
    int iVar4;
    MS_U32 MVar5;
    IQ_DECOMP_CFG *p1;
    int iVar6;
    IQ_GAMA_16to12_CFG *p1_00;
    IQ_R2Y_CFG *p1_01;
    IQ_COLORTRANS_CFG *p1_02;
    IQ_DARK_SHADING_CFG *p1_03;
    IQ_YC_CT_CFG *p1_04;
    MS_U8 cctind;
    u32 uVar7;
    MS_U32 *pMVar8;
    MS_U8 *pMVar9;
    IQ_EN *pIVar10;
    IQ_EN *pIVar11;
    IQPARA_INTERP *pIVar12;
    ISP_CFG_BUF_HANDLE *ppvVar13;
    u16 *puVar14;
    int iVar15;
    IQ_DECOMP_CFG *cfg;
    IQ_GAMA_16to12_CFG *cfg_00;
    IQ_R2Y_CFG *cfg_01;
    IQ_COLORTRANS_CFG *cfg_02;
    const u16 *puVar16;
    IQ_DARK_SHADING_CFG *cfg_03;
    IQ_YC_CT_CFG *cfg_04;
    MS_U32 MVar17;
    MS_U32 MVar18;
    IQ_LSC_CFG *cfg_05;
    IQ_ALSC_CFG *cfg_06;
    int iVar19;
    DBG_TAG DVar20;
    u32 uVar21;
    u32 uVar22;
    int iVar23;
    MS_U32 MVar24;
    IQ_EN *local_58;
    IQ_EN *pIStack_54;
    const u16 *puStack_50;
    const u16 *puStack_4c;
    iq_cfg_info info;

    uVar7 = (u32)isoind;
    uVar22 = (u32)ip_ind;
    if (handle->doIPEn[uVar22] == IQ_OFF)
        return 0;
    if ((handle->doIPStatus[uVar22] == handle->frameCnt) && (handle->IqInput->n1stFrame == MS_FALSE))
        return 0;
    uVar3 = handle->iq_info3a.bv_ind_now;
    MVar24 = handle->iq_info3a.cct_ind_now;
    handle->doIPStatus[uVar22] = handle->frameCnt;
    if (mod == 4)
        return -1;
    uVar21 = uVar3 & 0xff;
    if (0x40 < uVar22)
        return 0;
    uVar1 = (u16)isoind;
    uVar2 = (u16)isoind;
    cctind = (MS_U8)MVar24;
    switch (uVar22)
    {
        case 0:
            cfg = &handle->iq_sub.IQ_DECOMP;
            if (mod == 1)
            {
                puVar16 = iq_DECOMP_offset;
                iVar6 = 0x168;
                do
                {
                    iVar23 = iVar6 + 1;
                    IQ_Get_cfgdata(handle->IqDbgBuf,iVar6,handle->pCfgdata, handle->iq.IQ_DECOMP[0].data + *puVar16,0x7a);
                    puVar16 = puVar16 + 1;
                    iVar6 = iVar23;
                } while (iVar23 != 0x1a5);
                cfg_getcfg_info_byenum(handle->IqDbgBuf,DBG_IQ_ITP_DECOMP,NULL,&info);
                pIVar10 = handle->doIPInterp + 0x167;
                do
                {
                    pIVar11 = pIVar10 + 1;
                    *pIVar10 = IQ_OFF;
                    pIVar10 = pIVar11;
                } while (handle->doIPInterp + 0x1a6 != pIVar11);
                pIVar12 = &handle->iq_interp;
                if (handle->iq_interp.interEn.data[0] == 1)
                {
                    pIVar10 = handle->doIPInterp + 0x168;
                    do
                    {
                        pIVar12 = (IQPARA_INTERP *)(pIVar12->interEn.data + 1);
                        *pIVar10 = (u32)pIVar12->interEn.data[0];
                        pIVar10 = pIVar10 + 1;
                    } while ((IQPARA_INTERP *)(handle->iq_interp.interEn.data + 0x3d) != pIVar12);
                }
            LAB_6004f156:
                p1 = handle->iq.IQ_DECOMP;
            }
            else
            {
                if (mod != 3)
                    goto LAB_6004f156;
                p1 = handle->iq_api20.IQ_DECOMP;
            }
            CamOsMemcpy(cfg,p1,0x7a);
            IspRegSetDECOMP(handle,cfg);
            break;
        case 2:
            ppvVar13 = &handle->IqDbgBuf;
            if (handle->doIPbyBV[2] == 1)
            {
                if (mod == 1)
                {
                    puVar16 = iq_NR3D_offset;
                    iVar6 = 0x1a7;
                    do
                    {
                        iVar23 = iVar6 + 1;
                        IQ_Get_cfgdata(*ppvVar13,iVar6,handle->pCfgdata,handle->iq.IQ_NR3D[0].data + *puVar16, 0x408);
                        puVar16 = puVar16 + 1;
                        iVar6 = iVar23;
                    } while (iVar23 != 0x1ed);
                    cfg_getcfg_info_byenum(*ppvVar13,DBG_IQ_ITP_NR3D,NULL,&info);
                    pIVar10 = handle->doIPInterp + 0x1a6;
                    do
                    {
                        pIVar11 = pIVar10 + 1;
                        *pIVar10 = IQ_OFF;
                        pIVar10 = pIVar11;
                    } while (handle->doIPInterp + 0x1ee != pIVar11);
                    pMVar9 = handle->iq_interp.interEn.data + 0x3e;
                    if (handle->iq_interp.interEn.data[0x3e] == 1)
                    {
                        pIVar10 = handle->doIPInterp + 0x1a7;
                        do
                        {
                            pMVar9 = pMVar9 + 1;
                            *pIVar10 = (u32)*pMVar9;
                            pIVar10 = pIVar10 + 1;
                        } while (handle->iq_interp.interEn.data + 0x84 != pMVar9);
                    }
                }
                if (uVar21 == 0)
                {
                    iVar6 = 0;
                }
                else
                    iVar6 = uVar21 - 1;
                DVar20 = DBG_IQ_NR3D_EN;
                MVar17 = handle->iq.BvTbl[iVar6];
                pIVar10 = handle->doIPInterp + 0x1a7;
                MVar18 = handle->IqInput->nBV;
                MVar24 = handle->iq.BvTbl[uVar21];
                if (mod == 3)
                {
                    iVar23 = uVar21 * 0x408 + 0x24352;
                    iVar6 = iVar6 * 0x408 + 0x24352;
                }
                else
                {
                    iVar23 = uVar21 * 0x408 + 0x2fc;
                    iVar6 = iVar6 * 0x408 + 0x2fc;
                }
                puStack_4c = iq_NR3D_offset;
                do
                {
                    cfg_getcfg_info_byenum(*ppvVar13,DVar20,NULL,&info);
                    for (iVar19 = 0; iVar19 < info.col; iVar19 = iVar19 + 1)
                    {
                        iVar4 = IQ_PARAMETER_TYPE(info.type);
                        iVar15 = iVar4 * iVar19 + (u32)*puStack_4c;
                        puVar14 = (u16 *)((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar6);
                        puVar16 = (u16 *)((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar23);
                        if (iVar4 == 4)
                        {
                            MVar5 = IQ_para_interS(0,*pIVar10,MVar18,MVar17,MVar24, *(MS_S32 *) ((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar6), *(MS_S32 *) ((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar23));
                            *(MS_U32 *)(handle->iq_sub.IQ_NR3D.data + iVar15) = MVar5;
                        }
                        else if (iVar4 == 2)
                        {
                            MVar5 = IQ_para_interS(0,*pIVar10,MVar18,MVar17,MVar24,(u32)*puVar14,(u32)*puVar16);
                            *(short *)(handle->iq_sub.IQ_NR3D.data + iVar15) = (short)MVar5;
                        }
                        else
                        {
                            MVar5 = IQ_para_interS(0,*pIVar10,MVar18,MVar17,MVar24,(u32)*(u8 *)puVar14, (u32)*(u8 *)puVar16);
                            handle->iq_sub.IQ_NR3D.data[iVar15] = (MS_U8)MVar5;
                        }
                    }
                    DVar20 = DVar20 + DBG_VERSION_VENDOR;
                    pIVar10 = pIVar10 + 1;
                    puStack_4c = puStack_4c + 1;
                } while (DVar20 != DBG_IQ_NR3D_END);
            }
            else
            {
                if (mod == 1)
                {
                    iVar6 = 0x1a7;
                    puVar16 = iq_NR3D_offset;
                    do
                    {
                        IQ_Get_cfgdata(*ppvVar13,iVar6,handle->pCfgdata,handle->iq.IQ_NR3D[0].data + *puVar16, 0x408);
                        iVar6 = iVar6 + 1;
                        puVar16 = puVar16 + 1;
                    } while (iVar6 != 0x1ed);
                    cfg_getcfg_info_byenum(*ppvVar13,DBG_IQ_ITP_NR3D,NULL,&info);
                    pIVar10 = handle->doIPInterp + 0x1a6;
                    do
                    {
                        pIVar11 = pIVar10 + 1;
                        *pIVar10 = IQ_OFF;
                        pIVar10 = pIVar11;
                    } while (handle->doIPInterp + 0x1ee != pIVar11);
                    pMVar9 = handle->iq_interp.interEn.data + 0x3e;
                    if (handle->iq_interp.interEn.data[0x3e] == 1)
                    {
                        pIVar10 = handle->doIPInterp + 0x1a7;
                        do
                        {
                            pMVar9 = pMVar9 + 1;
                            *pIVar10 = (u32)*pMVar9;
                            pIVar10 = pIVar10 + 1;
                        } while (handle->iq_interp.interEn.data + 0x84 != pMVar9);
                    }
                }
                if (uVar7 == 0)
                {
                    iVar6 = 0;
                }
                else
                    iVar6 = uVar7 - 1;
                pMVar8 = handle->iq_info3a.GainTbl;
                MVar18 = handle->iq_info3a.iq_step_now;
                pIVar10 = handle->doIPInterp + 0x1a7;
                DVar20 = DBG_IQ_NR3D_EN;
                MVar17 = pMVar8[iVar6];
                MVar24 = pMVar8[uVar7];
                if (mod == 3)
                {
                    iVar23 = uVar7 * 0x408 + 0x24352;
                    iVar6 = iVar6 * 0x408 + 0x24352;
                }
                else
                {
                    iVar23 = uVar7 * 0x408 + 0x2fc;
                    iVar6 = iVar6 * 0x408 + 0x2fc;
                }
                puStack_50 = iq_NR3D_offset;
                do
                {
                    cfg_getcfg_info_byenum(*ppvVar13,DVar20,NULL,&info);
                    for (iVar19 = 0; iVar19 < info.col; iVar19 = iVar19 + 1)
                    {
                        iVar4 = IQ_PARAMETER_TYPE(info.type);
                        iVar15 = iVar4 * iVar19 + (u32)*puStack_50;
                        puVar14 = (u16 *)((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar6);
                        puVar16 = (u16 *)((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar23);
                        if (iVar4 == 4)
                        {
                            MVar5 = IQ_para_inter(0,*pIVar10,MVar18,MVar17,MVar24, *(MS_U32 *) ((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar6), *(MS_U32 *) ((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar23));
                            *(MS_U32 *)(handle->iq_sub.IQ_NR3D.data + iVar15) = MVar5;
                        }
                        else if (iVar4 == 2)
                        {
                            MVar5 = IQ_para_inter(0,*pIVar10,MVar18,MVar17,MVar24,(u32)*puVar14,(u32)*puVar16);
                            *(short *)(handle->iq_sub.IQ_NR3D.data + iVar15) = (short)MVar5;
                        }
                        else
                        {
                            MVar5 = IQ_para_inter(0,*pIVar10,MVar18,MVar17,MVar24,(u32)*(u8 *)puVar14, (u32)*(u8 *)puVar16);
                            handle->iq_sub.IQ_NR3D.data[iVar15] = (MS_U8)MVar5;
                        }
                    }
                    DVar20 = DVar20 + DBG_VERSION_VENDOR;
                    pIVar10 = pIVar10 + 1;
                    puStack_50 = puStack_50 + 1;
                } while (DVar20 != DBG_IQ_NR3D_END);
            }
            IQ_Patch_NR3D(handle);
            IspRegSetNR3D(handle,&handle->iq_sub.IQ_NR3D);
            break;
        case 7:
            ppvVar13 = &handle->IqDbgBuf;
            if (mod == 1)
            {
                iVar6 = 0x202;
                puVar16 = iq_OBC_P1_offset;
                do
                {
                    IQ_Get_cfgdata(*ppvVar13,iVar6,handle->pCfgdata,handle->iq.IQ_OBC_P1[0].data + *puVar16, 0x14);
                    iVar6 = iVar6 + 1;
                    puVar16 = puVar16 + 1;
                } while (iVar6 != 0x20c);
                cfg_getcfg_info_byenum(*ppvVar13,DBG_IQ_ITP_OBC_P1,NULL,&info);
                pIVar10 = handle->doIPInterp + 0x201;
                do
                {
                    pIVar11 = pIVar10 + 1;
                    *pIVar10 = IQ_OFF;
                    pIVar10 = pIVar11;
                } while (handle->doIPInterp + 0x20d != pIVar11);
                pMVar9 = handle->iq_interp.interEn.data + 0x97;
                if (handle->iq_interp.interEn.data[0x97] == 1)
                {
                    pIVar10 = handle->doIPInterp + 0x202;
                    do
                    {
                        pMVar9 = pMVar9 + 1;
                        *pIVar10 = (u32)*pMVar9;
                        pIVar10 = pIVar10 + 1;
                    } while (pMVar9 != handle->iq_interp.interEn.data + 0xa1);
                }
            }
            if (uVar7 == 0)
            {
                iVar6 = 0;
            }
            else
                iVar6 = uVar7 - 1;
            pMVar8 = handle->iq_info3a.GainTbl;
            MVar17 = handle->iq_info3a.iq_step_now;
            MVar18 = pMVar8[iVar6];
            MVar24 = pMVar8[(short)uVar1];
            iVar23 = ((int)(short)uVar1 + uVar7 * 4) * 4;
            if (mod == 3)
            {
                iVar6 = iVar6 * 0x14 + 0x28972;
                iVar23 = iVar23 + 0x28972;
            }
            else
            {
                iVar6 = iVar6 * 0x14 + 0x491c;
                iVar23 = iVar23 + 0x491c;
            }
            pIVar10 = handle->doIPInterp + 0x202;
            puStack_50 = iq_OBC_P1_offset;
            pIStack_54 = (IQ_EN *)0x202;
            do
            {
                cfg_getcfg_info_byenum(*ppvVar13,(DBG_TAG)pIStack_54,NULL,&info);
                for (iVar19 = 0; iVar19 < info.col; iVar19 = iVar19 + 1)
                {
                    iVar4 = IQ_PARAMETER_TYPE(info.type);
                    iVar15 = iVar4 * iVar19 + (u32)*puStack_50;
                    puVar16 = (u16 *)((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar6);
                    puVar14 = (u16 *)((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar23);
                    if (iVar4 == 4)
                    {
                        MVar5 = IQ_para_inter(0,*pIVar10,MVar17,MVar18,MVar24, *(MS_U32 *) ((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar6), *(MS_U32 *) ((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar23));
                        *(MS_U32 *)(handle->iq_sub.IQ_OBC_P1.data + iVar15) = MVar5;
                    }
                    else if (iVar4 == 2)
                    {
                        MVar5 = IQ_para_inter(0,*pIVar10,MVar17,MVar18,MVar24,(u32)*puVar16,(u32)*puVar14);
                        *(short *)(handle->iq_sub.IQ_OBC_P1.data + iVar15) = (short)MVar5;
                    }
                    else
                    {
                        MVar5 = IQ_para_inter(0,*pIVar10,MVar17,MVar18,MVar24,(u32)*(u8 *)puVar16, (u32)*(u8 *)puVar14);
                        handle->iq_sub.IQ_OBC_P1.data[iVar15] = (MS_U8)MVar5;
                    }
                }
                pIVar10 = pIVar10 + 1;
                pIStack_54 = (IQ_EN *)((int)pIStack_54 + DBG_VERSION_VENDOR);
                puStack_50 = puStack_50 + 1;
            } while (pIStack_54 != (IQ_EN *)0x20c);
            IQ_Patch_OBC_P1(handle);
            IspRegSetOBC_P1(handle,&handle->iq_sub.IQ_OBC_P1);
            break;
        case 10:
            if (mod == 1)
            {
                iVar6 = 0x20e;
                puVar16 = iq_LSC_offset;
                do
                {
                    IQ_Get_cfgdata(handle->IqDbgBuf,iVar6,handle->pCfgdata, handle->iq.IQ_LSC[0].data + *puVar16,0xce);
                    iVar6 = iVar6 + 1;
                    puVar16 = puVar16 + 1;
                } while (iVar6 != 0x219);
                cfg_getcfg_info_byenum(handle->IqDbgBuf,DBG_IQ_ITP_LSC,NULL,&info);
                pIVar10 = handle->doIPInterp + 0x20d;
                do
                {
                    pIVar11 = pIVar10 + 1;
                    *pIVar10 = IQ_OFF;
                    pIVar10 = pIVar11;
                } while (handle->doIPInterp + 0x21a != pIVar11);
                pMVar9 = handle->iq_interp.interEn.data + 0xa2;
                if (handle->iq_interp.interEn.data[0xa2] == 1)
                {
                    pIVar10 = handle->doIPInterp + 0x20e;
                    do
                    {
                        pMVar9 = pMVar9 + 1;
                        *pIVar10 = (u32)*pMVar9;
                        pIVar10 = pIVar10 + 1;
                    } while (pMVar9 != handle->iq_interp.interEn.data + 0xad);
                }
            }
            cfg_05 = &handle->iq_sub.IQ_LSC;
            if (handle->iq_interp.interEn.data[0xa2] == 1)
            {
                uVar22 = handle->iq_info3a.cct_now;
                if (handle->iq_info3a.cct_thr_alsc[0] < uVar22)
                {
                    iVar6 = 1;
                    if (handle->iq_info3a.cct_thr_alsc[1] < uVar22)
                        iVar6 = 2;
                    iVar23 = iVar6 + -1;
                }
                else
                {
                    iVar23 = 0;
                    iVar6 = iVar23;
                }
                MVar17 = handle->iq_info3a.cct_thr_alsc[iVar23];
                MVar24 = handle->iq_info3a.cct_thr_alsc[iVar6];
                iVar6 = (short)iVar6 * 0xce;
                if (mod == 3)
                {
                    iVar23 = iVar23 * 0xce + 0x28ab2;
                    iVar6 = iVar6 + 0x28ab2;
                }
                else
                {
                    iVar23 = iVar23 * 0xce + 0x4a5c;
                    iVar6 = iVar6 + 0x4a5c;
                }
                pIVar10 = handle->doIPInterp + 0x20e;
                DVar20 = DBG_IQ_LSC_EN;
                pIStack_54 = (IQ_EN *)iq_LSC_offset;
                do
                {
                    cfg_getcfg_info_byenum(handle->IqDbgBuf,DVar20,NULL,&info);
                    for (iVar19 = 0; iVar19 < info.col; iVar19 = iVar19 + 1)
                    {
                        iVar4 = IQ_PARAMETER_TYPE(info.type);
                        iVar15 = iVar4 * iVar19 + (u32)*(u16 *)pIStack_54;
                        puVar14 = (u16 *)((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar23);
                        puVar16 = (u16 *)((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar6);
                        if (iVar4 == 4)
                        {
                            MVar18 = IQ_para_inter(0,*pIVar10,uVar22,MVar17,MVar24, *(MS_U32 *) ((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar23), *(MS_U32 *) ((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar6));
                            *(MS_U32 *)(handle->iq_sub.IQ_LSC.data + iVar15) = MVar18;
                        }
                        else if (iVar4 == 2)
                        {
                            MVar18 = IQ_para_inter(0,*pIVar10,uVar22,MVar17,MVar24,(u32)*puVar14,(u32)*puVar16);
                            *(short *)(handle->iq_sub.IQ_LSC.data + iVar15) = (short)MVar18;
                        }
                        else
                        {
                            MVar18 = IQ_para_inter(0,*pIVar10,uVar22,MVar17,MVar24,(u32)*(u8 *)puVar14, (u32)*(u8 *)puVar16);
                            handle->iq_sub.IQ_LSC.data[iVar15] = (MS_U8)MVar18;
                        }
                    }
                    DVar20 = DVar20 + DBG_VERSION_VENDOR;
                    pIVar10 = pIVar10 + 1;
                    pIStack_54 = (IQ_EN *)((int)pIStack_54 + 2);
                } while (DVar20 != DBG_IQ_LSC_END);
            }
            else
            {
                iVar6 = handle->iq_info3a.cct_ind_alsc_now * 0xce;
                if (mod == 3)
                {
                    iVar6 = iVar6 + 0x28ab2;
                }
                else
                    iVar6 = iVar6 + 0x4a5c;
                CamOsMemcpy(cfg_05,(void *)((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar6),0xce);
            }
            IQ_Patch_LSC(handle);
            IspRegSetLSC(handle,cfg_05);
            break;
        case 0xc:
            if (mod == 1)
            {
                iVar6 = 0x21b;
                puVar16 = iq_ALSC_offset;
                do
                {
                    IQ_Get_cfgdata(handle->IqDbgBuf,iVar6,handle->pCfgdata, handle->iq.IQ_ALSC[0].data + *puVar16,0xb08);
                    iVar6 = iVar6 + 1;
                    puVar16 = puVar16 + 1;
                } while (iVar6 != 0x22b);
                cfg_getcfg_info_byenum(handle->IqDbgBuf,DBG_IQ_ITP_ALSC,NULL,&info);
                pIVar10 = handle->doIPInterp + 0x21a;
                do
                {
                    pIVar11 = pIVar10 + 1;
                    *pIVar10 = IQ_OFF;
                    pIVar10 = pIVar11;
                } while (handle->doIPInterp + 0x22c != pIVar11);
                pMVar9 = handle->iq_interp.interEn.data + 0xae;
                if (handle->iq_interp.interEn.data[0xae] == 1)
                {
                    pIVar10 = handle->doIPInterp + 0x21b;
                    do
                    {
                        pMVar9 = pMVar9 + 1;
                        *pIVar10 = (u32)*pMVar9;
                        pIVar10 = pIVar10 + 1;
                    } while (pMVar9 != handle->iq_interp.interEn.data + 0xbe);
                }
            }
            cfg_06 = &handle->iq_sub.IQ_ALSC;
            if (handle->iq_interp.interEn.data[0xae] == 1)
            {
                uVar22 = handle->iq_info3a.cct_now;
                if (handle->iq_info3a.cct_thr_alsc[0] < uVar22)
                {
                    iVar6 = 1;
                    if (handle->iq_info3a.cct_thr_alsc[1] < uVar22)
                        iVar6 = 2;
                    iVar23 = iVar6 + -1;
                }
                else
                {
                    iVar23 = 0;
                    iVar6 = iVar23;
                }
                MVar17 = handle->iq_info3a.cct_thr_alsc[iVar23];
                MVar24 = handle->iq_info3a.cct_thr_alsc[iVar6];
                if (mod == 3)
                {
                    iVar23 = iVar23 * 0xb08 + 0x28d1c;
                    iVar6 = iVar6 * 0xb08 + 0x28d1c;
                }
                else
                {
                    iVar23 = iVar23 * 0xb08 + 0x4cc6;
                    iVar6 = iVar6 * 0xb08 + 0x4cc6;
                }
                pIVar10 = handle->doIPInterp + 0x21b;
                DVar20 = DBG_IQ_ALSC_EN;
                pIStack_54 = (IQ_EN *)iq_ALSC_offset;
                do
                {
                    cfg_getcfg_info_byenum(handle->IqDbgBuf,DVar20,NULL,&info);
                    for (iVar19 = 0; iVar19 < info.col; iVar19 = iVar19 + 1)
                    {
                        iVar4 = IQ_PARAMETER_TYPE(info.type);
                        iVar15 = iVar4 * iVar19 + (u32)*(u16 *)pIStack_54;
                        puVar14 = (u16 *)((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar23);
                        puVar16 = (u16 *)((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar6);
                        if (iVar4 == 4)
                        {
                            MVar18 = IQ_para_inter(0,*pIVar10,uVar22,MVar17,MVar24, *(MS_U32 *) ((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar23), *(MS_U32 *) ((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar6));
                            *(MS_U32 *)(handle->iq_sub.IQ_ALSC.data + iVar15) = MVar18;
                        }
                        else if (iVar4 == 2)
                        {
                            MVar18 = IQ_para_inter(0,*pIVar10,uVar22,MVar17,MVar24,(u32)*puVar14,(u32)*puVar16);
                            *(short *)(handle->iq_sub.IQ_ALSC.data + iVar15) = (short)MVar18;
                        }
                        else
                        {
                            MVar18 = IQ_para_inter(0,*pIVar10,uVar22,MVar17,MVar24,(u32)*(u8 *)puVar14, (u32)*(u8 *)puVar16);
                            handle->iq_sub.IQ_ALSC.data[iVar15] = (MS_U8)MVar18;
                        }
                    }
                    DVar20 = DVar20 + DBG_VERSION_VENDOR;
                    pIVar10 = pIVar10 + 1;
                    pIStack_54 = (IQ_EN *)((int)pIStack_54 + 2);
                } while (DVar20 != DBG_IQ_ALSC_END);
            }
            else
            {
                iVar6 = handle->iq_info3a.cct_ind_alsc_now * 0xb08;
                if (mod == 3)
                {
                    iVar6 = iVar6 + 0x28d1c;
                }
                else
                    iVar6 = iVar6 + 0x4cc6;
                CamOsMemcpy(cfg_06,(void *)((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar6),0xb08);
            }
            IQ_Patch_ALSC(handle);
            IspRegSetALSC(handle,cfg_06);
            break;
        case 0xe:
            ppvVar13 = &handle->IqDbgBuf;
            if (mod == 1)
            {
                iVar6 = 0x22d;
                puVar16 = iq_HDR_offset;
                do
                {
                    IQ_Get_cfgdata(*ppvVar13,iVar6,handle->pCfgdata,handle->iq.IQ_HDR[0].data + *puVar16,0x154 );
                    iVar6 = iVar6 + 1;
                    puVar16 = puVar16 + 1;
                } while (iVar6 != 0x287);
                cfg_getcfg_info_byenum(*ppvVar13,DBG_IQ_ITP_HDR,NULL,&info);
                pIVar10 = handle->doIPInterp + 0x22c;
                do
                {
                    pIVar11 = pIVar10 + 1;
                    *pIVar10 = IQ_OFF;
                    pIVar10 = pIVar11;
                } while (handle->doIPInterp + 0x288 != pIVar11);
                pMVar9 = handle->iq_interp.interEn.data + 0xbf;
                if (handle->iq_interp.interEn.data[0xbf] == 1)
                {
                    pIVar10 = handle->doIPInterp + 0x22d;
                    do
                    {
                        pMVar9 = pMVar9 + 1;
                        *pIVar10 = (u32)*pMVar9;
                        pIVar10 = pIVar10 + 1;
                    } while (pMVar9 != handle->iq_interp.interEn.data + 0x119);
                }
            }
            if (uVar7 == 0)
            {
                iVar6 = 0;
            }
            else
                iVar6 = uVar7 - 1;
            pMVar8 = handle->iq_info3a.GainTbl;
            MVar18 = handle->iq_info3a.iq_step_now;
            MVar17 = pMVar8[iVar6];
            MVar24 = pMVar8[uVar7];
            if (mod == 3)
            {
                iVar6 = iVar6 * 0x154 + 0x2ae34;
                iVar23 = uVar7 * 0x154 + 0x2ae34;
            }
            else
            {
                iVar6 = iVar6 * 0x154 + 0x6dde;
                iVar23 = uVar7 * 0x154 + 0x6dde;
            }
            pIVar10 = handle->doIPInterp + 0x22d;
            DVar20 = DBG_IQ_HDR_EN;
            puStack_50 = iq_HDR_offset;
            do
            {
                cfg_getcfg_info_byenum(*ppvVar13,DVar20,NULL,&info);
                for (iVar19 = 0; iVar19 < info.col; iVar19 = iVar19 + 1)
                {
                    iVar4 = IQ_PARAMETER_TYPE(info.type);
                    iVar15 = iVar4 * iVar19 + (u32)*puStack_50;
                    puVar14 = (u16 *)((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar6);
                    puVar16 = (u16 *)((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar23);
                    if (iVar4 == 4)
                    {
                        MVar5 = IQ_para_inter(0,*pIVar10,MVar18,MVar17,MVar24, *(MS_U32 *) ((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar6), *(MS_U32 *) ((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar23));
                        *(MS_U32 *)(handle->iq_sub.IQ_HDR.data + iVar15) = MVar5;
                    }
                    else if (iVar4 == 2)
                    {
                        MVar5 = IQ_para_inter(0,*pIVar10,MVar18,MVar17,MVar24,(u32)*puVar14,(u32)*puVar16);
                        *(short *)(handle->iq_sub.IQ_HDR.data + iVar15) = (short)MVar5;
                    }
                    else
                    {
                        MVar5 = IQ_para_inter(0,*pIVar10,MVar18,MVar17,MVar24,(u32)*(u8 *)puVar14, (u32)*(u8 *)puVar16);
                        handle->iq_sub.IQ_HDR.data[iVar15] = (MS_U8)MVar5;
                    }
                }
                DVar20 = DVar20 + DBG_VERSION_VENDOR;
                pIVar10 = pIVar10 + 1;
                puStack_50 = puStack_50 + 1;
            } while (DVar20 != DBG_IQ_HDR_END);
            IQ_Patch_HDR(handle);
            IspRegSetHDR(handle,&handle->iq_sub.IQ_HDR);
            break;
        case 0xf:
            cfg_00 = &handle->iq_sub.IQ_GAMA_16to12;
            if (mod == 1)
            {
                puVar16 = iq_GAMA_16to12_offset;
                iVar6 = 0x289;
                do
                {
                    iVar23 = iVar6 + 1;
                    IQ_Get_cfgdata(handle->IqDbgBuf,iVar6,handle->pCfgdata, handle->iq.IQ_GAMA_16to12[0].data + *puVar16,0x9f);
                    puVar16 = puVar16 + 1;
                    iVar6 = iVar23;
                } while (iVar23 != 0x28e);
                cfg_getcfg_info_byenum(handle->IqDbgBuf,DBG_IQ_ITP_GAMA_16to12,NULL,&info);
                handle->doIPInterp[0x288] = IQ_OFF;
                handle->doIPInterp[0x289] = IQ_OFF;
                handle->doIPInterp[0x28a] = IQ_OFF;
                handle->doIPInterp[0x28b] = IQ_OFF;
                handle->doIPInterp[0x28c] = IQ_OFF;
                handle->doIPInterp[0x28d] = IQ_OFF;
                handle->doIPInterp[0x28e] = IQ_OFF;
                pMVar9 = handle->iq_interp.interEn.data + 0x11a;
                if (handle->iq_interp.interEn.data[0x11a] == 1)
                {
                    pIVar10 = handle->doIPInterp + 0x289;
                    do
                    {
                        pMVar9 = pMVar9 + 1;
                        *pIVar10 = (u32)*pMVar9;
                        pIVar10 = pIVar10 + 1;
                    } while (pMVar9 != handle->iq_interp.interEn.data + 0x11f);
                }
            LAB_6004ff14:
                p1_00 = handle->iq.IQ_GAMA_16to12;
            }
            else
            {
                if (mod != 3)
                    goto LAB_6004ff14;
                p1_00 = handle->iq_api20.IQ_GAMA_16to12;
            }
            CamOsMemcpy(cfg_00,p1_00,0x9f);
            IQ_Patch_GAMA_16to12(handle);
            IspRegSetGAMA_16to12(handle,cfg_00);
            break;
        case 0x10:
            ppvVar13 = &handle->IqDbgBuf;
            if (handle->doIPbyBV[0x10] == 1)
            {
                if (mod == 1)
                {
                    puVar16 = iq_DPC_offset;
                    iVar6 = 0x290;
                    do
                    {
                        iVar23 = iVar6 + 1;
                        IQ_Get_cfgdata(*ppvVar13,iVar6,handle->pCfgdata,handle->iq.IQ_DPC[0].data + *puVar16, 0xa1);
                        puVar16 = puVar16 + 1;
                        iVar6 = iVar23;
                    } while (iVar23 != 0x2b8);
                    cfg_getcfg_info_byenum(*ppvVar13,DBG_IQ_ITP_DPC,NULL,&info);
                    pIVar10 = handle->doIPInterp + 0x28f;
                    do
                    {
                        pIVar11 = pIVar10 + 1;
                        *pIVar10 = IQ_OFF;
                        pIVar10 = pIVar11;
                    } while (pIVar11 != handle->doIPInterp + 0x2b9);
                    pMVar9 = handle->iq_interp.interEn.data + 0x120;
                    if (handle->iq_interp.interEn.data[0x120] == 1)
                    {
                        pIVar10 = handle->doIPInterp + 0x290;
                        do
                        {
                            pMVar9 = pMVar9 + 1;
                            *pIVar10 = (u32)*pMVar9;
                            pIVar10 = pIVar10 + 1;
                        } while (handle->iq_interp.interEn.data + 0x148 != pMVar9);
                    }
                }
                if (uVar21 == 0)
                {
                    iVar6 = 0;
                }
                else
                    iVar6 = uVar21 - 1;
                MVar18 = handle->iq.BvTbl[iVar6];
                MVar17 = handle->IqInput->nBV;
                MVar24 = handle->iq.BvTbl[uVar21];
                if (mod == 3)
                {
                    iVar23 = iVar6 * 0xa1 + 0x2c374;
                    iVar6 = uVar21 * 0xa1 + 0x2c374;
                }
                else
                {
                    iVar23 = iVar6 * 0xa1 + 0x83bd;
                    iVar6 = uVar21 * 0xa1 + 0x83bd;
                }
                pIVar10 = handle->doIPInterp + 0x290;
                puStack_50 = iq_DPC_offset;
                pIStack_54 = (IQ_EN *)0x290;
                do
                {
                    cfg_getcfg_info_byenum(*ppvVar13,(DBG_TAG)pIStack_54,NULL,&info);
                    for (iVar19 = 0; iVar19 < info.col; iVar19 = iVar19 + 1)
                    {
                        iVar4 = IQ_PARAMETER_TYPE(info.type);
                        iVar15 = iVar4 * iVar19 + (u32)*puStack_50;
                        puVar16 = (u16 *)((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar23);
                        puVar14 = (u16 *)((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar6);
                        if (iVar4 == 4)
                        {
                            MVar5 = IQ_para_interS(0,*pIVar10,MVar17,MVar18,MVar24, *(MS_S32 *) ((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar23), *(MS_S32 *) ((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar6));
                            *(MS_U32 *)(handle->iq_sub.IQ_DPC.data + iVar15) = MVar5;
                        }
                        else if (iVar4 == 2)
                        {
                            MVar5 = IQ_para_interS(0,*pIVar10,MVar17,MVar18,MVar24,(u32)*puVar16,(u32)*puVar14);
                            *(short *)(handle->iq_sub.IQ_DPC.data + iVar15) = (short)MVar5;
                        }
                        else
                        {
                            MVar5 = IQ_para_interS(0,*pIVar10,MVar17,MVar18,MVar24,(u32)*(u8 *)puVar16, (u32)*(u8 *)puVar14);
                            handle->iq_sub.IQ_DPC.data[iVar15] = (MS_U8)MVar5;
                        }
                    }
                    pIVar10 = pIVar10 + 1;
                    pIStack_54 = (IQ_EN *)((int)pIStack_54 + DBG_VERSION_VENDOR);
                    puStack_50 = puStack_50 + 1;
                } while (pIStack_54 != (IQ_EN *)0x2b8);
            }
            else
            {
                if (mod == 1)
                {
                    iVar6 = 0x290;
                    puVar16 = iq_DPC_offset;
                    do
                    {
                        IQ_Get_cfgdata(*ppvVar13,iVar6,handle->pCfgdata,handle->iq.IQ_DPC[0].data + *puVar16, 0xa1);
                        iVar6 = iVar6 + 1;
                        puVar16 = puVar16 + 1;
                    } while (iVar6 != 0x2b8);
                    cfg_getcfg_info_byenum(*ppvVar13,DBG_IQ_ITP_DPC,NULL,&info);
                    pIVar10 = handle->doIPInterp + 0x28f;
                    do
                    {
                        pIVar11 = pIVar10 + 1;
                        *pIVar10 = IQ_OFF;
                        pIVar10 = pIVar11;
                    } while (pIVar11 != handle->doIPInterp + 0x2b9);
                    pMVar9 = handle->iq_interp.interEn.data + 0x120;
                    if (handle->iq_interp.interEn.data[0x120] == 1)
                    {
                        pIVar10 = handle->doIPInterp + 0x290;
                        do
                        {
                            pMVar9 = pMVar9 + 1;
                            *pIVar10 = (u32)*pMVar9;
                            pIVar10 = pIVar10 + 1;
                        } while (pMVar9 != handle->iq_interp.interEn.data + 0x148);
                    }
                }
                if (uVar7 == 0)
                {
                    iVar6 = 0;
                }
                else
                    iVar6 = uVar7 - 1;
                pMVar8 = handle->iq_info3a.GainTbl;
                MVar17 = handle->iq_info3a.iq_step_now;
                MVar18 = pMVar8[iVar6];
                iVar23 = (short)uVar2 * 0x21 + uVar7 * 0x80;
                MVar24 = pMVar8[(short)uVar2];
                if (mod == 3)
                {
                    iVar6 = iVar6 * 0xa1 + 0x2c374;
                    iVar23 = iVar23 + 0x2c374;
                }
                else
                {
                    iVar6 = iVar6 * 0xa1 + 0x83bd;
                    iVar23 = iVar23 + 0x83bd;
                }
                pIVar10 = handle->doIPInterp + 0x290;
                puStack_4c = iq_DPC_offset;
                pIStack_54 = (IQ_EN *)0x290;
                do
                {
                    cfg_getcfg_info_byenum(*ppvVar13,(DBG_TAG)pIStack_54,NULL,&info);
                    for (iVar19 = 0; iVar19 < info.col; iVar19 = iVar19 + 1)
                    {
                        iVar4 = IQ_PARAMETER_TYPE(info.type);
                        iVar15 = iVar4 * iVar19 + (u32)*puStack_4c;
                        puVar16 = (u16 *)((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar6);
                        puVar14 = (u16 *)((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar23);
                        if (iVar4 == 4)
                        {
                            MVar5 = IQ_para_inter(0,*pIVar10,MVar17,MVar18,MVar24, *(MS_U32 *) ((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar6), *(MS_U32 *) ((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar23));
                            *(MS_U32 *)(handle->iq_sub.IQ_DPC.data + iVar15) = MVar5;
                        }
                        else if (iVar4 == 2)
                        {
                            MVar5 = IQ_para_inter(0,*pIVar10,MVar17,MVar18,MVar24,(u32)*puVar16,(u32)*puVar14);
                            *(short *)(handle->iq_sub.IQ_DPC.data + iVar15) = (short)MVar5;
                        }
                        else
                        {
                            MVar5 = IQ_para_inter(0,*pIVar10,MVar17,MVar18,MVar24,(u32)*(u8 *)puVar16, (u32)*(u8 *)puVar14);
                            handle->iq_sub.IQ_DPC.data[iVar15] = (MS_U8)MVar5;
                        }
                    }
                    pIVar10 = pIVar10 + 1;
                    pIStack_54 = (IQ_EN *)((int)pIStack_54 + DBG_VERSION_VENDOR);
                    puStack_4c = puStack_4c + 1;
                } while (pIStack_54 != (IQ_EN *)0x2b8);
            }
            IQ_Patch_DPC(handle);
            IspRegSetDPC(handle,&handle->iq_sub.IQ_DPC);
            break;
        case 0x12:
            ppvVar13 = &handle->IqDbgBuf;
            if (mod == 1)
            {
                iVar6 = 0x2ba;
                puVar16 = iq_ANTICT_offset;
                do
                {
                    IQ_Get_cfgdata(*ppvVar13,iVar6,handle->pCfgdata,handle->iq.IQ_ANTICT[0].data + *puVar16, 0x1a);
                    iVar6 = iVar6 + 1;
                    puVar16 = puVar16 + 1;
                } while (iVar6 != 0x2c3);
                cfg_getcfg_info_byenum(*ppvVar13,DBG_IQ_ITP_ANTICT,NULL,&info);
                pIVar10 = handle->doIPInterp + 0x2b9;
                do
                {
                    pIVar11 = pIVar10 + 1;
                    *pIVar10 = IQ_OFF;
                    pIVar10 = pIVar11;
                } while (pIVar11 != handle->doIPInterp + 0x2c4);
                pMVar9 = handle->iq_interp.interEn.data + 0x149;
                if (handle->iq_interp.interEn.data[0x149] == 1)
                {
                    pIVar10 = handle->doIPInterp + 0x2ba;
                    do
                    {
                        pMVar9 = pMVar9 + 1;
                        *pIVar10 = (u32)*pMVar9;
                        pIVar10 = pIVar10 + 1;
                    } while (handle->iq_interp.interEn.data + 0x152 != pMVar9);
                }
            }
            if (uVar7 == 0)
            {
                iVar6 = 0;
            }
            else
                iVar6 = uVar7 - 1;
            pMVar8 = handle->iq_info3a.GainTbl;
            MVar18 = handle->iq_info3a.iq_step_now;
            MVar17 = pMVar8[iVar6];
            MVar24 = pMVar8[uVar7];
            if (mod == 3)
            {
                iVar6 = iVar6 * 0x1a + 0x2cd84;
                iVar23 = (short)uVar2 * 0x1a + 0x2cd84;
            }
            else
            {
                iVar6 = iVar6 * 0x1a + 0x8dcd;
                iVar23 = (short)uVar2 * 0x1a + 0x8dcd;
            }
            pIVar10 = handle->doIPInterp + 0x2ba;
            DVar20 = DBG_IQ_ANTICT_EN;
            puStack_50 = iq_ANTICT_offset;
            do
            {
                cfg_getcfg_info_byenum(*ppvVar13,DVar20,NULL,&info);
                for (iVar19 = 0; iVar19 < info.col; iVar19 = iVar19 + 1)
                {
                    iVar4 = IQ_PARAMETER_TYPE(info.type);
                    iVar15 = iVar4 * iVar19 + (u32)*puStack_50;
                    puVar14 = (u16 *)((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar6);
                    puVar16 = (u16 *)((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar23);
                    if (iVar4 == 4)
                    {
                        MVar5 = IQ_para_inter(0,*pIVar10,MVar18,MVar17,MVar24, *(MS_U32 *) ((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar6), *(MS_U32 *) ((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar23));
                        *(MS_U32 *)(handle->iq_sub.IQ_ANTICT.data + iVar15) = MVar5;
                    }
                    else if (iVar4 == 2)
                    {
                        MVar5 = IQ_para_inter(0,*pIVar10,MVar18,MVar17,MVar24,(u32)*puVar14,(u32)*puVar16);
                        *(short *)(handle->iq_sub.IQ_ANTICT.data + iVar15) = (short)MVar5;
                    }
                    else
                    {
                        MVar5 = IQ_para_inter(0,*pIVar10,MVar18,MVar17,MVar24,(u32)*(u8 *)puVar14, (u32)*(u8 *)puVar16);
                        handle->iq_sub.IQ_ANTICT.data[iVar15] = (MS_U8)MVar5;
                    }
                }
                DVar20 = DVar20 + DBG_VERSION_VENDOR;
                pIVar10 = pIVar10 + 1;
                puStack_50 = puStack_50 + 1;
            } while (DVar20 != DBG_IQ_ANTICT_END);
            IQ_Patch_ANTICT(handle);
            IspRegSetANTICT(handle,&handle->iq_sub.IQ_ANTICT);
            break;
        case 0x13:
            ppvVar13 = &handle->IqDbgBuf;
            if (mod == 1)
            {
                iVar6 = 0x2c5;
                puVar16 = iq_RGBIR_offset;
                do
                {
                    IQ_Get_cfgdata(*ppvVar13,iVar6,handle->pCfgdata,handle->iq.IQ_RGBIR[0].data + *puVar16, 0x34);
                    iVar6 = iVar6 + 1;
                    puVar16 = puVar16 + 1;
                } while (iVar6 != 0x2d1);
                cfg_getcfg_info_byenum(*ppvVar13,DBG_IQ_ITP_RGBIR,NULL,&info);
                pIVar10 = handle->doIPInterp + 0x2c4;
                do
                {
                    pIVar11 = pIVar10 + 1;
                    *pIVar10 = IQ_OFF;
                    pIVar10 = pIVar11;
                } while (pIVar11 != handle->doIPInterp + 0x2d2);
                pMVar9 = handle->iq_interp.interEn.data + 0x153;
                if (handle->iq_interp.interEn.data[0x153] == 1)
                {
                    pIVar10 = handle->doIPInterp + 0x2c5;
                    do
                    {
                        pMVar9 = pMVar9 + 1;
                        *pIVar10 = (u32)*pMVar9;
                        pIVar10 = pIVar10 + 1;
                    } while (pMVar9 != handle->iq_interp.interEn.data + 0x15f);
                }
            }
            if (uVar7 == 0)
            {
                iVar6 = 0;
            }
            else
                iVar6 = uVar7 - 1;
            pMVar8 = handle->iq_info3a.GainTbl;
            MVar18 = handle->iq_info3a.iq_step_now;
            MVar17 = pMVar8[iVar6];
            MVar24 = pMVar8[uVar7];
            if (mod == 3)
            {
                iVar6 = iVar6 * 0x34 + 0x2cf24;
                iVar23 = (short)uVar2 * 0x34 + 0x2cf24;
            }
            else
            {
                iVar6 = iVar6 * 0x34 + 0x8f6d;
                iVar23 = (short)uVar2 * 0x34 + 0x8f6d;
            }
            pIVar10 = handle->doIPInterp + 0x2c5;
            DVar20 = DBG_IQ_RGBIR_EN;
            puStack_50 = iq_RGBIR_offset;
            do
            {
                cfg_getcfg_info_byenum(*ppvVar13,DVar20,NULL,&info);
                for (iVar19 = 0; iVar19 < info.col; iVar19 = iVar19 + 1)
                {
                    iVar4 = IQ_PARAMETER_TYPE(info.type);
                    iVar15 = iVar4 * iVar19 + (u32)*puStack_50;
                    puVar14 = (u16 *)((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar6);
                    puVar16 = (u16 *)((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar23);
                    if (iVar4 == 4)
                    {
                        MVar5 = IQ_para_inter(0,*pIVar10,MVar18,MVar17,MVar24, *(MS_U32 *) ((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar6), *(MS_U32 *) ((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar23));
                        *(MS_U32 *)(handle->iq_sub.IQ_RGBIR.data + iVar15) = MVar5;
                    }
                    else if (iVar4 == 2)
                    {
                        MVar5 = IQ_para_inter(0,*pIVar10,MVar18,MVar17,MVar24,(u32)*puVar14,(u32)*puVar16);
                        *(short *)(handle->iq_sub.IQ_RGBIR.data + iVar15) = (short)MVar5;
                    }
                    else
                    {
                        MVar5 = IQ_para_inter(0,*pIVar10,MVar18,MVar17,MVar24,(u32)*(u8 *)puVar14, (u32)*(u8 *)puVar16);
                        handle->iq_sub.IQ_RGBIR.data[iVar15] = (MS_U8)MVar5;
                    }
                }
                DVar20 = DVar20 + DBG_VERSION_VENDOR;
                pIVar10 = pIVar10 + 1;
                puStack_50 = puStack_50 + 1;
            } while (DVar20 != DBG_IQ_RGBIR_END);
            IQ_Patch_RGBIR(handle);
            IspRegSetRGBIR(handle,&handle->iq_sub.IQ_RGBIR);
            break;
        case 0x15:
            ppvVar13 = &handle->IqDbgBuf;
            if (handle->doIPbyBV[0x15] == 1)
            {
                if (mod == 1)
                {
                    puVar16 = iq_WDRLOC_offset;
                    iVar6 = 0x2d3;
                    do
                    {
                        iVar23 = iVar6 + 1;
                        IQ_Get_cfgdata(*ppvVar13,iVar6,handle->pCfgdata,handle->iq.IQ_WDRLOC[0].data + *puVar16, 0x407);
                        puVar16 = puVar16 + 1;
                        iVar6 = iVar23;
                    } while (iVar23 != 0x34f);
                    cfg_getcfg_info_byenum(*ppvVar13,DBG_IQ_ITP_WDRLOC,NULL,&info);
                    pIVar10 = handle->doIPInterp + 0x2d2;
                    do
                    {
                        pIVar11 = pIVar10 + 1;
                        *pIVar10 = IQ_OFF;
                        pIVar10 = pIVar11;
                    } while (pIVar11 != handle->doIPInterp + 0x350);
                    pMVar9 = handle->iq_interp.interEn.data + 0x160;
                    if (handle->iq_interp.interEn.data[0x160] == 1)
                    {
                        pIVar10 = handle->doIPInterp + 0x2d3;
                        do
                        {
                            pMVar9 = pMVar9 + 1;
                            *pIVar10 = (u32)*pMVar9;
                            pIVar10 = pIVar10 + 1;
                        } while (handle->iq_interp.interEn.data + 0x1dc != pMVar9);
                    }
                }
                if (uVar21 == 0)
                {
                    iVar6 = 0;
                }
                else
                    iVar6 = uVar21 - 1;
                MVar17 = handle->iq.BvTbl[iVar6];
                MVar18 = handle->IqInput->nBV;
                MVar24 = handle->iq.BvTbl[uVar21];
                if (mod == 3)
                {
                    iVar6 = iVar6 * 0x407 + 0x2d264;
                    iVar23 = uVar21 * 0x407 + 0x2d264;
                }
                else
                {
                    iVar6 = iVar6 * 0x407 + 0x92ad;
                    iVar23 = uVar21 * 0x407 + 0x92ad;
                }
                pIVar10 = handle->doIPInterp + 0x2d3;
                DVar20 = DBG_IQ_WDRLOC_DEFAULT;
                puStack_50 = iq_WDRLOC_offset;
                do
                {
                    cfg_getcfg_info_byenum(*ppvVar13,DVar20,NULL,&info);
                    for (iVar19 = 0; iVar19 < info.col; iVar19 = iVar19 + 1)
                    {
                        iVar4 = IQ_PARAMETER_TYPE(info.type);
                        iVar15 = iVar4 * iVar19 + (u32)*puStack_50;
                        puVar14 = (u16 *)((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar6);
                        puVar16 = (u16 *)((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar23);
                        if (iVar4 == 4)
                        {
                            MVar5 = IQ_para_interS(0,*pIVar10,MVar18,MVar17,MVar24, *(MS_S32 *) ((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar6), *(MS_S32 *) ((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar23));
                            *(MS_U32 *)(handle->iq_sub.IQ_WDRLOC.data + iVar15) = MVar5;
                        }
                        else if (iVar4 == 2)
                        {
                            MVar5 = IQ_para_interS(0,*pIVar10,MVar18,MVar17,MVar24,(u32)*puVar14,(u32)*puVar16);
                            *(short *)(handle->iq_sub.IQ_WDRLOC.data + iVar15) = (short)MVar5;
                        }
                        else
                        {
                            MVar5 = IQ_para_interS(0,*pIVar10,MVar18,MVar17,MVar24,(u32)*(u8 *)puVar14, (u32)*(u8 *)puVar16);
                            handle->iq_sub.IQ_WDRLOC.data[iVar15] = (MS_U8)MVar5;
                        }
                    }
                    DVar20 = DVar20 + DBG_VERSION_VENDOR;
                    pIVar10 = pIVar10 + 1;
                    puStack_50 = puStack_50 + 1;
                } while (DVar20 != DBG_IQ_WDRLOC_END);
            }
            else
            {
                if (mod == 1)
                {
                    iVar6 = 0x2d3;
                    puVar16 = iq_WDRLOC_offset;
                    do
                    {
                        IQ_Get_cfgdata(*ppvVar13,iVar6,handle->pCfgdata,handle->iq.IQ_WDRLOC[0].data + *puVar16, 0x407);
                        iVar6 = iVar6 + 1;
                        puVar16 = puVar16 + 1;
                    } while (iVar6 != 0x34f);
                    cfg_getcfg_info_byenum(*ppvVar13,DBG_IQ_ITP_WDRLOC,NULL,&info);
                    pIVar10 = handle->doIPInterp + 0x2d2;
                    do
                    {
                        pIVar11 = pIVar10 + 1;
                        *pIVar10 = IQ_OFF;
                        pIVar10 = pIVar11;
                    } while (pIVar11 != handle->doIPInterp + 0x350);
                    pMVar9 = handle->iq_interp.interEn.data + 0x160;
                    if (handle->iq_interp.interEn.data[0x160] == 1)
                    {
                        pIVar10 = handle->doIPInterp + 0x2d3;
                        do
                        {
                            pMVar9 = pMVar9 + 1;
                            *pIVar10 = (u32)*pMVar9;
                            pIVar10 = pIVar10 + 1;
                        } while (pMVar9 != handle->iq_interp.interEn.data + 0x1dc);
                    }
                }
                if (uVar7 == 0)
                {
                    iVar6 = 0;
                }
                else
                    iVar6 = uVar7 - 1;
                pMVar8 = handle->iq_info3a.GainTbl;
                MVar18 = handle->iq_info3a.iq_step_now;
                MVar17 = pMVar8[iVar6];
                MVar24 = pMVar8[uVar7];
                if (mod == 3)
                {
                    iVar6 = iVar6 * 0x407 + 0x2d264;
                    iVar23 = uVar7 * 0x407 + 0x2d264;
                }
                else
                {
                    iVar6 = iVar6 * 0x407 + 0x92ad;
                    iVar23 = uVar7 * 0x407 + 0x92ad;
                }
                pIVar10 = handle->doIPInterp + 0x2d3;
                DVar20 = DBG_IQ_WDRLOC_DEFAULT;
                puStack_4c = iq_WDRLOC_offset;
                do
                {
                    cfg_getcfg_info_byenum(*ppvVar13,DVar20,NULL,&info);
                    for (iVar19 = 0; iVar19 < info.col; iVar19 = iVar19 + 1)
                    {
                        iVar4 = IQ_PARAMETER_TYPE(info.type);
                        iVar15 = iVar4 * iVar19 + (u32)*puStack_4c;
                        puVar14 = (u16 *)((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar6);
                        puVar16 = (u16 *)((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar23);
                        if (iVar4 == 4)
                        {
                            MVar5 = IQ_para_inter(0,*pIVar10,MVar18,MVar17,MVar24, *(MS_U32 *) ((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar6), *(MS_U32 *) ((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar23));
                            *(MS_U32 *)(handle->iq_sub.IQ_WDRLOC.data + iVar15) = MVar5;
                        }
                        else if (iVar4 == 2)
                        {
                            MVar5 = IQ_para_inter(0,*pIVar10,MVar18,MVar17,MVar24,(u32)*puVar14,(u32)*puVar16);
                            *(short *)(handle->iq_sub.IQ_WDRLOC.data + iVar15) = (short)MVar5;
                        }
                        else
                        {
                            MVar5 = IQ_para_inter(0,*pIVar10,MVar18,MVar17,MVar24,(u32)*(u8 *)puVar14, (u32)*(u8 *)puVar16);
                            handle->iq_sub.IQ_WDRLOC.data[iVar15] = (MS_U8)MVar5;
                        }
                    }
                    DVar20 = DVar20 + DBG_VERSION_VENDOR;
                    pIVar10 = pIVar10 + 1;
                    puStack_4c = puStack_4c + 1;
                } while (DVar20 != DBG_IQ_WDRLOC_END);
            }
            IQ_Patch_WDRLOC(handle);
            IspRegSetWDRLOC(handle,&handle->iq_sub.IQ_WDRLOC);
            break;
        case 0x16:
            ppvVar13 = &handle->IqDbgBuf;
            if (handle->doIPbyBV[0x16] == 1)
            {
                if (mod == 1)
                {
                    puVar16 = iq_SpikeNR_offset;
                    iVar6 = 0x35b;
                    do
                    {
                        iVar23 = iVar6 + 1;
                        IQ_Get_cfgdata(*ppvVar13,iVar6,handle->pCfgdata,handle->iq.IQ_SpikeNR[0].data + *puVar16 ,0x3f);
                        puVar16 = puVar16 + 1;
                        iVar6 = iVar23;
                    } while (iVar23 != 0x36a);
                    cfg_getcfg_info_byenum(*ppvVar13,DBG_IQ_ITP_SpikeNR,NULL,&info);
                    pIVar10 = handle->doIPInterp + 0x35a;
                    do
                    {
                        pIVar11 = pIVar10 + 1;
                        *pIVar10 = IQ_OFF;
                        pIVar10 = pIVar11;
                    } while (pIVar11 != handle->doIPInterp + 0x36b);
                    pMVar9 = handle->iq_interp.interEn.data + 0x1e6;
                    if (handle->iq_interp.interEn.data[0x1e6] == 1)
                    {
                        pIVar10 = handle->doIPInterp + 0x35b;
                        do
                        {
                            pMVar9 = pMVar9 + 1;
                            *pIVar10 = (u32)*pMVar9;
                            pIVar10 = pIVar10 + 1;
                        } while (handle->iq_interp.interEn.data + 0x1f5 != pMVar9);
                    }
                }
                if (uVar21 == 0)
                {
                    iVar6 = 0;
                }
                else
                    iVar6 = uVar21 - 1;
                MVar17 = handle->iq.BvTbl[iVar6];
                MVar18 = handle->IqInput->nBV;
                MVar24 = handle->iq.BvTbl[uVar21];
                if (mod == 3)
                {
                    iVar6 = iVar6 * 0x3f + 0x312d4;
                    iVar23 = uVar21 * 0x3f + 0x312d4;
                }
                else
                {
                    iVar6 = iVar6 * 0x3f + 0xd31d;
                    iVar23 = uVar21 * 0x3f + 0xd31d;
                }
                pIVar10 = handle->doIPInterp + 0x35b;
                DVar20 = DBG_IQ_SpikeNR_EN;
                puStack_50 = iq_SpikeNR_offset;
                do
                {
                    cfg_getcfg_info_byenum(*ppvVar13,DVar20,NULL,&info);
                    for (iVar19 = 0; iVar19 < info.col; iVar19 = iVar19 + 1)
                    {
                        iVar4 = IQ_PARAMETER_TYPE(info.type);
                        iVar15 = iVar4 * iVar19 + (u32)*puStack_50;
                        puVar14 = (u16 *)((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar6);
                        puVar16 = (u16 *)((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar23);
                        if (iVar4 == 4)
                        {
                            MVar5 = IQ_para_interS(0,*pIVar10,MVar18,MVar17,MVar24, *(MS_S32 *) ((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar6), *(MS_S32 *) ((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar23));
                            *(MS_U32 *)(handle->iq_sub.IQ_SpikeNR.data + iVar15) = MVar5;
                        }
                        else if (iVar4 == 2)
                        {
                            MVar5 = IQ_para_interS(0,*pIVar10,MVar18,MVar17,MVar24,(u32)*puVar14,(u32)*puVar16);
                            *(short *)(handle->iq_sub.IQ_SpikeNR.data + iVar15) = (short)MVar5;
                        }
                        else
                        {
                            MVar5 = IQ_para_interS(0,*pIVar10,MVar18,MVar17,MVar24,(u32)*(u8 *)puVar14, (u32)*(u8 *)puVar16);
                            handle->iq_sub.IQ_SpikeNR.data[iVar15] = (MS_U8)MVar5;
                        }
                    }
                    DVar20 = DVar20 + DBG_VERSION_VENDOR;
                    pIVar10 = pIVar10 + 1;
                    puStack_50 = puStack_50 + 1;
                } while (DVar20 != DBG_IQ_SpikeNR_END);
            }
            else
            {
                if (mod == 1)
                {
                    iVar6 = 0x35b;
                    puVar16 = iq_SpikeNR_offset;
                    do
                    {
                        IQ_Get_cfgdata(*ppvVar13,iVar6,handle->pCfgdata,handle->iq.IQ_SpikeNR[0].data + *puVar16 ,0x3f);
                        iVar6 = iVar6 + 1;
                        puVar16 = puVar16 + 1;
                    } while (iVar6 != 0x36a);
                    cfg_getcfg_info_byenum(*ppvVar13,DBG_IQ_ITP_SpikeNR,NULL,&info);
                    pIVar10 = handle->doIPInterp + 0x35a;
                    do
                    {
                        pIVar11 = pIVar10 + 1;
                        *pIVar10 = IQ_OFF;
                        pIVar10 = pIVar11;
                    } while (handle->doIPInterp + 0x36b != pIVar11);
                    pMVar9 = handle->iq_interp.interEn.data + 0x1e6;
                    if (handle->iq_interp.interEn.data[0x1e6] == 1)
                    {
                        pIVar10 = handle->doIPInterp + 0x35b;
                        do
                        {
                            pMVar9 = pMVar9 + 1;
                            *pIVar10 = (u32)*pMVar9;
                            pIVar10 = pIVar10 + 1;
                        } while (pMVar9 != handle->iq_interp.interEn.data + 0x1f5);
                    }
                }
                if (uVar7 == 0)
                {
                    iVar6 = 0;
                }
                else
                    iVar6 = uVar7 - 1;
                pMVar8 = handle->iq_info3a.GainTbl;
                MVar18 = handle->iq_info3a.iq_step_now;
                MVar17 = pMVar8[iVar6];
                MVar24 = pMVar8[(short)uVar2];
                iVar23 = (short)uVar2 * 0x3f;
                if (mod == 3)
                {
                    iVar6 = iVar6 * 0x3f + 0x312d4;
                    iVar23 = iVar23 + 0x312d4;
                }
                else
                {
                    iVar6 = iVar6 * 0x3f + 0xd31d;
                    iVar23 = iVar23 + 0xd31d;
                }
                pIVar10 = handle->doIPInterp + 0x35b;
                DVar20 = DBG_IQ_SpikeNR_EN;
                puStack_50 = iq_SpikeNR_offset;
                do
                {
                    cfg_getcfg_info_byenum(*ppvVar13,DVar20,NULL,&info);
                    for (iVar19 = 0; iVar19 < info.col; iVar19 = iVar19 + 1)
                    {
                        iVar4 = IQ_PARAMETER_TYPE(info.type);
                        iVar15 = iVar4 * iVar19 + (u32)*puStack_50;
                        puVar14 = (u16 *)((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar6);
                        puVar16 = (u16 *)((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar23);
                        if (iVar4 == 4)
                        {
                            MVar5 = IQ_para_inter(0,*pIVar10,MVar18,MVar17,MVar24, *(MS_U32 *) ((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar6), *(MS_U32 *) ((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar23));
                            *(MS_U32 *)(handle->iq_sub.IQ_SpikeNR.data + iVar15) = MVar5;
                        }
                        else if (iVar4 == 2)
                        {
                            MVar5 = IQ_para_inter(0,*pIVar10,MVar18,MVar17,MVar24,(u32)*puVar14,(u32)*puVar16);
                            *(short *)(handle->iq_sub.IQ_SpikeNR.data + iVar15) = (short)MVar5;
                        }
                        else
                        {
                            MVar5 = IQ_para_inter(0,*pIVar10,MVar18,MVar17,MVar24,(u32)*(u8 *)puVar14, (u32)*(u8 *)puVar16);
                            handle->iq_sub.IQ_SpikeNR.data[iVar15] = (MS_U8)MVar5;
                        }
                    }
                    DVar20 = DVar20 + DBG_VERSION_VENDOR;
                    pIVar10 = pIVar10 + 1;
                    puStack_50 = puStack_50 + 1;
                } while (DVar20 != DBG_IQ_SpikeNR_END);
            }
            IQ_Patch_SpikeNR(handle);
            IspRegSetSpikeNR(handle,&handle->iq_sub.IQ_SpikeNR);
            break;
        case 0x18:
            ppvVar13 = &handle->IqDbgBuf;
            if (mod == 1)
            {
                iVar6 = 0x36c;
                puVar16 = iq_DM_offset;
                do
                {
                    IQ_Get_cfgdata(*ppvVar13,iVar6,handle->pCfgdata,handle->iq.IQ_DM[0].data + *puVar16,0x2e);
                    iVar6 = iVar6 + 1;
                    puVar16 = puVar16 + 1;
                } while (iVar6 != 0x385);
                cfg_getcfg_info_byenum(*ppvVar13,DBG_IQ_ITP_DM,NULL,&info);
                pIVar10 = handle->doIPInterp + 0x36b;
                do
                {
                    pIVar11 = pIVar10 + 1;
                    *pIVar10 = IQ_OFF;
                    pIVar10 = pIVar11;
                } while (pIVar11 != handle->doIPInterp + 0x386);
                pMVar9 = handle->iq_interp.interEn.data + 0x1f6;
                if (handle->iq_interp.interEn.data[0x1f6] == 1)
                {
                    pIVar10 = handle->doIPInterp + 0x36c;
                    do
                    {
                        pMVar9 = pMVar9 + 1;
                        *pIVar10 = (u32)*pMVar9;
                        pIVar10 = pIVar10 + 1;
                    } while (pMVar9 != handle->iq_interp.interEn.data + 0x20f);
                }
            }
            if (uVar7 == 0)
            {
                iVar6 = 0;
            }
            else
                iVar6 = uVar7 - 1;
            pMVar8 = handle->iq_info3a.GainTbl;
            MVar18 = handle->iq_info3a.iq_step_now;
            MVar17 = pMVar8[iVar6];
            MVar24 = pMVar8[uVar7];
            if (mod == 3)
            {
                iVar6 = iVar6 * 0x2e + 0x316c4;
                iVar23 = (short)uVar1 * 0x2e + 0x316c4;
            }
            else
            {
                iVar6 = iVar6 * 0x2e + 0xd70d;
                iVar23 = (short)uVar1 * 0x2e + 0xd70d;
            }
            pIVar10 = handle->doIPInterp + 0x36c;
            DVar20 = DBG_IQ_DM_EN;
            puStack_4c = iq_DM_offset;
            do
            {
                cfg_getcfg_info_byenum(*ppvVar13,DVar20,NULL,&info);
                for (iVar19 = 0; iVar19 < info.col; iVar19 = iVar19 + 1)
                {
                    iVar4 = IQ_PARAMETER_TYPE(info.type);
                    iVar15 = iVar4 * iVar19 + (u32)*puStack_4c;
                    puVar14 = (u16 *)((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar6);
                    puVar16 = (u16 *)((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar23);
                    if (iVar4 == 4)
                    {
                        MVar5 = IQ_para_inter(0,*pIVar10,MVar18,MVar17,MVar24, *(MS_U32 *) ((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar6), *(MS_U32 *) ((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar23));
                        *(MS_U32 *)(handle->iq_sub.IQ_DM.data + iVar15) = MVar5;
                    }
                    else if (iVar4 == 2)
                    {
                        MVar5 = IQ_para_inter(0,*pIVar10,MVar18,MVar17,MVar24,(u32)*puVar14,(u32)*puVar16);
                        *(short *)(handle->iq_sub.IQ_DM.data + iVar15) = (short)MVar5;
                    }
                    else
                    {
                        MVar5 = IQ_para_inter(0,*pIVar10,MVar18,MVar17,MVar24,(u32)*(u8 *)puVar14, (u32)*(u8 *)puVar16);
                        handle->iq_sub.IQ_DM.data[iVar15] = (MS_U8)MVar5;
                    }
                }
                DVar20 = DVar20 + DBG_VERSION_VENDOR;
                pIVar10 = pIVar10 + 1;
                puStack_4c = puStack_4c + 1;
            } while (DVar20 != DBG_IQ_DM_END);
            IspRegSetDM(handle,&handle->iq_sub.IQ_DM);
            break;
        case 0x19:
            IQ_SET_CCM(handle,isoind,cctind,mod);
            mod = (MS_U8)handle->doIPMode[0x1a];
            goto LAB_60050f14;
        case 0x1a:
        LAB_60050f14:
            IQ_SET_HSV(handle,isoind,cctind,mod);
            break;
        case 0x1b:
            if (handle->doIPbyBV[0x1b] == 1)
            {
                if (mod == 1)
                {
                    iVar6 = 0x3d4;
                    puVar16 = iq_GAMA_C2A_ISP_offset;
                    do
                    {
                        IQ_Get_cfgdata(handle->IqDbgBuf,iVar6,handle->pCfgdata, handle->iq.IQ_GAMA_C2A_ISP[0].data + *puVar16,0x606);
                        iVar6 = iVar6 + 1;
                        puVar16 = puVar16 + 1;
                    } while (iVar6 != 0x3da);
                    cfg_getcfg_info_byenum(handle->IqDbgBuf,DBG_IQ_ITP_GAMA_C2A_ISP,NULL,&info);
                    handle->doIPInterp[0x3d3] = IQ_OFF;
                    handle->doIPInterp[0x3d4] = IQ_OFF;
                    handle->doIPInterp[0x3d5] = IQ_OFF;
                    handle->doIPInterp[0x3d6] = IQ_OFF;
                    handle->doIPInterp[0x3d7] = IQ_OFF;
                    handle->doIPInterp[0x3d8] = IQ_OFF;
                    handle->doIPInterp[0x3d9] = IQ_OFF;
                    handle->doIPInterp[0x3da] = IQ_OFF;
                    pMVar9 = handle->iq_interp.interEn.data + 0x25b;
                    if (handle->iq_interp.interEn.data[0x25b] == 1)
                    {
                        pIVar10 = handle->doIPInterp + 0x3d4;
                        do
                        {
                            pMVar9 = pMVar9 + 1;
                            *pIVar10 = (u32)*pMVar9;
                            pIVar10 = pIVar10 + 1;
                        } while (pMVar9 != handle->iq_interp.interEn.data + 0x261);
                    }
                }
                uVar3 = uVar3 & 0xff;
                iVar6 = 0;
                if (uVar21 != 0)
                    iVar6 = uVar3 - 1;
                MVar18 = handle->iq.BvTbl[iVar6];
                MVar17 = handle->IqInput->nBV;
                MVar24 = handle->iq.BvTbl[uVar3];
                if (mod == 3)
                {
                    iVar6 = iVar6 * 0x606 + 0x33824;
                    iVar23 = uVar3 * 0x606 + 0x33824;
                }
                else
                {
                    iVar6 = iVar6 * 0x606 + 0xf86d;
                    iVar23 = uVar3 * 0x606 + 0xf86d;
                }
                local_58 = handle->doIPInterp + 0x3d4;
                DVar20 = DBG_IQ_GAMA_C2A_ISP_EN;
                puStack_4c = iq_GAMA_C2A_ISP_offset;
                do
                {
                    cfg_getcfg_info_byenum(handle->IqDbgBuf,DVar20,NULL,&info);
                    for (iVar19 = 0; iVar19 < info.col; iVar19 = iVar19 + 1)
                    {
                        iVar4 = IQ_PARAMETER_TYPE(info.type);
                        iVar15 = iVar4 * iVar19 + (u32)*puStack_4c;
                        puVar14 = (u16 *)((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar6);
                        puVar16 = (u16 *)((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar23);
                        if (iVar4 == 4)
                        {
                            MVar5 = IQ_para_interS(0,*local_58,MVar17,MVar18,MVar24, *(MS_S32 *) ((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar6), *(MS_S32 *) ((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar23));
                            *(MS_U32 *)(handle->iq_sub.IQ_GAMA_C2A_ISP.data + iVar15) = MVar5;
                        }
                        else if (iVar4 == 2)
                        {
                            MVar5 = IQ_para_interS(0,*local_58,MVar17,MVar18,MVar24,(u32)*puVar14,(u32)*puVar16);
                            *(short *)(handle->iq_sub.IQ_GAMA_C2A_ISP.data + iVar15) = (short)MVar5;
                        }
                        else
                        {
                            MVar5 = IQ_para_interS(0,*local_58,MVar17,MVar18,MVar24,(u32)*(u8 *)puVar14, (u32)*(u8 *)puVar16);
                            handle->iq_sub.IQ_GAMA_C2A_ISP.data[iVar15] = (MS_U8)MVar5;
                        }
                    }
                    DVar20 = DVar20 + DBG_VERSION_VENDOR;
                    local_58 = local_58 + 1;
                    puStack_4c = puStack_4c + 1;
                } while (DVar20 != DBG_IQ_GAMA_C2A_ISP_END);
            }
            else
            {
                if (mod == 1)
                {
                    iVar6 = 0x3d4;
                    puVar16 = iq_GAMA_C2A_ISP_offset;
                    do
                    {
                        IQ_Get_cfgdata(handle->IqDbgBuf,iVar6,handle->pCfgdata, handle->iq.IQ_GAMA_C2A_ISP[0].data + *puVar16,0x606);
                        iVar6 = iVar6 + 1;
                        puVar16 = puVar16 + 1;
                    } while (iVar6 != 0x3da);
                    cfg_getcfg_info_byenum(handle->IqDbgBuf,DBG_IQ_ITP_GAMA_C2A_ISP,NULL,&info);
                    handle->doIPInterp[0x3d3] = IQ_OFF;
                    handle->doIPInterp[0x3d4] = IQ_OFF;
                    handle->doIPInterp[0x3d5] = IQ_OFF;
                    handle->doIPInterp[0x3d6] = IQ_OFF;
                    handle->doIPInterp[0x3d7] = IQ_OFF;
                    handle->doIPInterp[0x3d8] = IQ_OFF;
                    handle->doIPInterp[0x3d9] = IQ_OFF;
                    handle->doIPInterp[0x3da] = IQ_OFF;
                    pMVar9 = handle->iq_interp.interEn.data + 0x25b;
                    if (handle->iq_interp.interEn.data[0x25b] == 1)
                    {
                        pIVar10 = handle->doIPInterp + 0x3d4;
                        do
                        {
                            pMVar9 = pMVar9 + 1;
                            *pIVar10 = (u32)*pMVar9;
                            pIVar10 = pIVar10 + 1;
                        } while (pMVar9 != handle->iq_interp.interEn.data + 0x261);
                    }
                }
                if (uVar7 == 0)
                {
                    iVar6 = 0;
                }
                else
                    iVar6 = uVar7 - 1;
                pMVar8 = handle->iq_info3a.GainTbl;
                MVar18 = handle->iq_info3a.iq_step_now;
                MVar17 = pMVar8[iVar6];
                MVar24 = pMVar8[uVar7];
                if (mod == 3)
                {
                    iVar23 = iVar6 * 0x606 + 0x33824;
                    iVar6 = uVar7 * 0x606 + 0x33824;
                }
                else
                {
                    iVar23 = iVar6 * 0x606 + 0xf86d;
                    iVar6 = uVar7 * 0x606 + 0xf86d;
                }
                pIVar10 = handle->doIPInterp + 0x3d4;
                DVar20 = DBG_IQ_GAMA_C2A_ISP_EN;
                puStack_4c = iq_GAMA_C2A_ISP_offset;
                do
                {
                    cfg_getcfg_info_byenum(handle->IqDbgBuf,DVar20,NULL,&info);
                    for (iVar19 = 0; iVar19 < info.col; iVar19 = iVar19 + 1)
                    {
                        iVar4 = IQ_PARAMETER_TYPE(info.type);
                        iVar15 = iVar4 * iVar19 + (u32)*puStack_4c;
                        puVar14 = (u16 *)((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar23);
                        puVar16 = (u16 *)((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar6);
                        if (iVar4 == 4)
                        {
                            MVar5 = IQ_para_inter(0,*pIVar10,MVar18,MVar17,MVar24, *(MS_U32 *) ((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar23), *(MS_U32 *) ((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar6));
                            *(MS_U32 *)(handle->iq_sub.IQ_GAMA_C2A_ISP.data + iVar15) = MVar5;
                        }
                        else if (iVar4 == 2)
                        {
                            MVar5 = IQ_para_inter(0,*pIVar10,MVar18,MVar17,MVar24,(u32)*puVar14,(u32)*puVar16);
                            *(short *)(handle->iq_sub.IQ_GAMA_C2A_ISP.data + iVar15) = (short)MVar5;
                        }
                        else
                        {
                            MVar5 = IQ_para_inter(0,*pIVar10,MVar18,MVar17,MVar24,(u32)*(u8 *)puVar14, (u32)*(u8 *)puVar16);
                            handle->iq_sub.IQ_GAMA_C2A_ISP.data[iVar15] = (MS_U8)MVar5;
                        }
                    }
                    DVar20 = DVar20 + DBG_VERSION_VENDOR;
                    pIVar10 = pIVar10 + 1;
                    puStack_4c = puStack_4c + 1;
                } while (DVar20 != DBG_IQ_GAMA_C2A_ISP_END);
            }
            IspRegSetGAMA_C2A_ISP(handle,&handle->iq_sub.IQ_GAMA_C2A_ISP);
            break;
        case 0x1c:
            cfg_01 = &handle->iq_sub.IQ_R2Y;
            if (mod == 1)
            {
                iVar6 = 0x3dc;
                puVar16 = iq_R2Y_offset;
                do
                {
                    IQ_Get_cfgdata(handle->IqDbgBuf,iVar6,handle->pCfgdata, handle->iq.IQ_R2Y[0].data + *puVar16,0x16);
                    iVar6 = iVar6 + 1;
                    puVar16 = puVar16 + 1;
                } while (iVar6 != 0x3df);
                cfg_getcfg_info_byenum(handle->IqDbgBuf,DBG_IQ_ITP_R2Y,NULL,&info);
                handle->doIPInterp[0x3db] = IQ_OFF;
                handle->doIPInterp[0x3dc] = IQ_OFF;
                handle->doIPInterp[0x3dd] = IQ_OFF;
                handle->doIPInterp[0x3de] = IQ_OFF;
                handle->doIPInterp[0x3df] = IQ_OFF;
                if (handle->iq_interp.interEn.data[0x262] == 1)
                {
                    handle->doIPInterp[0x3dc] = (u32)handle->iq_interp.interEn.data[0x263];
                    handle->doIPInterp[0x3dd] = (u32)handle->iq_interp.interEn.data[0x264];
                    handle->doIPInterp[0x3de] = (u32)handle->iq_interp.interEn.data[0x265];
                }
            LAB_6005131c:
                p1_01 = handle->iq.IQ_R2Y;
            }
            else
            {
                if (mod != 3)
                    goto LAB_6005131c;
                p1_01 = handle->iq_api20.IQ_R2Y;
            }
            CamOsMemcpy(cfg_01,p1_01,0x16);
            IspRegSetR2Y(handle,cfg_01);
            break;
        case 0x1e:
            ppvVar13 = &handle->IqDbgBuf;
            if (handle->doIPbyBV[0x1e] == 1)
            {
                if (mod == 1)
                {
                    iVar6 = 0x437;
                    puVar16 = iq_XNR_offset;
                    do
                    {
                        IQ_Get_cfgdata(*ppvVar13,iVar6,handle->pCfgdata,handle->iq.IQ_XNR[0].data + *puVar16, 0x32);
                        iVar6 = iVar6 + 1;
                        puVar16 = puVar16 + 1;
                    } while (iVar6 != 0x44c);
                    cfg_getcfg_info_byenum(*ppvVar13,DBG_IQ_ITP_XNR,NULL,&info);
                    pIVar10 = handle->doIPInterp + 0x436;
                    do
                    {
                        pIVar11 = pIVar10 + 1;
                        *pIVar10 = IQ_OFF;
                        pIVar10 = pIVar11;
                    } while (pIVar11 != handle->doIPInterp + 0x44d);
                    pMVar9 = handle->iq_interp.interEn.data + 699;
                    if (handle->iq_interp.interEn.data[699] == 1)
                    {
                        pIVar10 = handle->doIPInterp + 0x437;
                        do
                        {
                            pMVar9 = pMVar9 + 1;
                            *pIVar10 = (u32)*pMVar9;
                            pIVar10 = pIVar10 + 1;
                        } while (pMVar9 != handle->iq_interp.interEn.data + 0x2d0);
                    }
                }
                if (uVar21 == 0)
                {
                    iVar6 = 0;
                }
                else
                    iVar6 = uVar21 - 1;
                MVar18 = handle->iq.BvTbl[iVar6];
                MVar17 = handle->IqInput->nBV;
                MVar24 = handle->iq.BvTbl[uVar21];
                if (mod == 3)
                {
                    iVar6 = iVar6 * 0x32 + 0x3989a;
                    iVar23 = uVar21 * 0x32 + 0x3989a;
                }
                else
                {
                    iVar6 = iVar6 * 0x32 + 0x158e3;
                    iVar23 = uVar21 * 0x32 + 0x158e3;
                }
                pIStack_54 = handle->doIPInterp + 0x437;
                DVar20 = DBG_IQ_XNR_EN;
                puStack_4c = iq_XNR_offset;
                do
                {
                    cfg_getcfg_info_byenum(*ppvVar13,DVar20,NULL,&info);
                    for (iVar19 = 0; iVar19 < info.col; iVar19 = iVar19 + 1)
                    {
                        iVar4 = IQ_PARAMETER_TYPE(info.type);
                        iVar15 = iVar4 * iVar19 + (u32)*puStack_4c;
                        puVar14 = (u16 *)((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar6);
                        puVar16 = (u16 *)((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar23);
                        if (iVar4 == 4)
                        {
                            MVar5 = IQ_para_interS(0,*pIStack_54,MVar17,MVar18,MVar24, *(MS_S32 *) ((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar6), *(MS_S32 *) ((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar23));
                            *(MS_U32 *)(handle->iq_sub.IQ_XNR.data + iVar15) = MVar5;
                        }
                        else if (iVar4 == 2)
                        {
                            MVar5 = IQ_para_interS(0,*pIStack_54,MVar17,MVar18,MVar24,(u32)*puVar14,(u32)*puVar16) ;
                            *(short *)(handle->iq_sub.IQ_XNR.data + iVar15) = (short)MVar5;
                        }
                        else
                        {
                            MVar5 = IQ_para_interS(0,*pIStack_54,MVar17,MVar18,MVar24,(u32)*(u8 *)puVar14, (u32)*(u8 *)puVar16);
                            handle->iq_sub.IQ_XNR.data[iVar15] = (MS_U8)MVar5;
                        }
                    }
                    DVar20 = DVar20 + DBG_VERSION_VENDOR;
                    pIStack_54 = pIStack_54 + 1;
                    puStack_4c = puStack_4c + 1;
                } while (DVar20 != DBG_IQ_XNR_END);
            }
            else
            {
                if (mod == 1)
                {
                    iVar6 = 0x437;
                    puVar16 = iq_XNR_offset;
                    do
                    {
                        IQ_Get_cfgdata(*ppvVar13,iVar6,handle->pCfgdata,handle->iq.IQ_XNR[0].data + *puVar16, 0x32);
                        iVar6 = iVar6 + 1;
                        puVar16 = puVar16 + 1;
                    } while (iVar6 != 0x44c);
                    cfg_getcfg_info_byenum(*ppvVar13,DBG_IQ_ITP_XNR,NULL,&info);
                    pIVar10 = handle->doIPInterp + 0x436;
                    do
                    {
                        pIVar11 = pIVar10 + 1;
                        *pIVar10 = IQ_OFF;
                        pIVar10 = pIVar11;
                    } while (pIVar11 != handle->doIPInterp + 0x44d);
                    pMVar9 = handle->iq_interp.interEn.data + 699;
                    if (handle->iq_interp.interEn.data[699] == 1)
                    {
                        pIVar10 = handle->doIPInterp + 0x437;
                        do
                        {
                            pMVar9 = pMVar9 + 1;
                            *pIVar10 = (u32)*pMVar9;
                            pIVar10 = pIVar10 + 1;
                        } while (pMVar9 != handle->iq_interp.interEn.data + 0x2d0);
                    }
                }
                if (uVar7 == 0)
                {
                    iVar6 = 0;
                }
                else
                    iVar6 = uVar7 - 1;
                pMVar8 = handle->iq_info3a.GainTbl;
                MVar18 = handle->iq_info3a.iq_step_now;
                MVar17 = pMVar8[iVar6];
                MVar24 = pMVar8[uVar7];
                if (mod == 3)
                {
                    iVar23 = iVar6 * 0x32 + 0x3989a;
                    iVar6 = (short)uVar1 * 0x32 + 0x3989a;
                }
                else
                {
                    iVar23 = iVar6 * 0x32 + 0x158e3;
                    iVar6 = (short)uVar1 * 0x32 + 0x158e3;
                }
                pIVar10 = handle->doIPInterp + 0x437;
                DVar20 = DBG_IQ_XNR_EN;
                puStack_4c = iq_XNR_offset;
                do
                {
                    cfg_getcfg_info_byenum(*ppvVar13,DVar20,NULL,&info);
                    for (iVar19 = 0; iVar19 < info.col; iVar19 = iVar19 + 1)
                    {
                        iVar4 = IQ_PARAMETER_TYPE(info.type);
                        iVar15 = iVar4 * iVar19 + (u32)*puStack_4c;
                        puVar14 = (u16 *)((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar23);
                        puVar16 = (u16 *)((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar6);
                        if (iVar4 == 4)
                        {
                            MVar5 = IQ_para_inter(0,*pIVar10,MVar18,MVar17,MVar24, *(MS_U32 *) ((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar23), *(MS_U32 *) ((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar6));
                            *(MS_U32 *)(handle->iq_sub.IQ_XNR.data + iVar15) = MVar5;
                        }
                        else if (iVar4 == 2)
                        {
                            MVar5 = IQ_para_inter(0,*pIVar10,MVar18,MVar17,MVar24,(u32)*puVar14,(u32)*puVar16);
                            *(short *)(handle->iq_sub.IQ_XNR.data + iVar15) = (short)MVar5;
                        }
                        else
                        {
                            MVar5 = IQ_para_inter(0,*pIVar10,MVar18,MVar17,MVar24,(u32)*(u8 *)puVar14, (u32)*(u8 *)puVar16);
                            handle->iq_sub.IQ_XNR.data[iVar15] = (MS_U8)MVar5;
                        }
                    }
                    DVar20 = DVar20 + DBG_VERSION_VENDOR;
                    pIVar10 = pIVar10 + 1;
                    puStack_4c = puStack_4c + 1;
                } while (DVar20 != DBG_IQ_XNR_END);
            }
            IspRegSetXNR(handle,&handle->iq_sub.IQ_XNR);
            break;
        case 0x1f:
            ppvVar13 = &handle->IqDbgBuf;
            if (handle->doIPbyBV[0x1f] == 1)
            {
                if (mod == 1)
                {
                    iVar6 = 0x3e1;
                    puVar16 = iq_YEE_offset;
                    do
                    {
                        IQ_Get_cfgdata(*ppvVar13,iVar6,handle->pCfgdata,handle->iq.IQ_YEE[0].data + *puVar16, 0x205);
                        iVar6 = iVar6 + 1;
                        puVar16 = puVar16 + 1;
                    } while (iVar6 != 0x435);
                    cfg_getcfg_info_byenum(*ppvVar13,DBG_IQ_ITP_YEE,NULL,&info);
                    pIVar10 = handle->doIPInterp + 0x3e0;
                    do
                    {
                        pIVar11 = pIVar10 + 1;
                        *pIVar10 = IQ_OFF;
                        pIVar10 = pIVar11;
                    } while (pIVar11 != handle->doIPInterp + 0x436);
                    pMVar9 = handle->iq_interp.interEn.data + 0x266;
                    if (handle->iq_interp.interEn.data[0x266] == 1)
                    {
                        pIVar10 = handle->doIPInterp + 0x3e1;
                        do
                        {
                            pMVar9 = pMVar9 + 1;
                            *pIVar10 = (u32)*pMVar9;
                            pIVar10 = pIVar10 + 1;
                        } while (pMVar9 != handle->iq_interp.interEn.data + 0x2ba);
                    }
                }
                if (uVar21 == 0)
                {
                    iVar6 = 0;
                }
                else
                    iVar6 = uVar21 - 1;
                MVar18 = handle->iq.BvTbl[iVar6];
                MVar17 = handle->IqInput->nBV;
                MVar24 = handle->iq.BvTbl[uVar21];
                if (mod == 3)
                {
                    iVar6 = iVar6 * 0x205 + 0x39bba;
                    iVar23 = uVar21 * 0x205 + 0x39bba;
                }
                else
                {
                    iVar6 = iVar6 * 0x205 + 0x15c03;
                    iVar23 = uVar21 * 0x205 + 0x15c03;
                }
                pIStack_54 = handle->doIPInterp + 0x3e1;
                DVar20 = DBG_IQ_YEE_EN;
                puStack_4c = iq_YEE_offset;
                do
                {
                    cfg_getcfg_info_byenum(*ppvVar13,DVar20,NULL,&info);
                    for (iVar19 = 0; iVar19 < info.col; iVar19 = iVar19 + 1)
                    {
                        iVar4 = IQ_PARAMETER_TYPE(info.type);
                        iVar15 = iVar4 * iVar19 + (u32)*puStack_4c;
                        puVar14 = (u16 *)((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar6);
                        puVar16 = (u16 *)((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar23);
                        if (iVar4 == 4)
                        {
                            MVar5 = IQ_para_interS(0,*pIStack_54,MVar17,MVar18,MVar24, *(MS_S32 *) ((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar6), *(MS_S32 *) ((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar23));
                            *(MS_U32 *)(handle->iq_sub.IQ_YEE.data + iVar15) = MVar5;
                        }
                        else if (iVar4 == 2)
                        {
                            MVar5 = IQ_para_interS(0,*pIStack_54,MVar17,MVar18,MVar24,(u32)*puVar14,(u32)*puVar16) ;
                            *(short *)(handle->iq_sub.IQ_YEE.data + iVar15) = (short)MVar5;
                        }
                        else
                        {
                            MVar5 = IQ_para_interS(0,*pIStack_54,MVar17,MVar18,MVar24,(u32)*(u8 *)puVar14, (u32)*(u8 *)puVar16);
                            handle->iq_sub.IQ_YEE.data[iVar15] = (MS_U8)MVar5;
                        }
                    }
                    DVar20 = DVar20 + DBG_VERSION_VENDOR;
                    pIStack_54 = pIStack_54 + 1;
                    puStack_4c = puStack_4c + 1;
                } while (DVar20 != DBG_IQ_YEE_END);
            }
            else
            {
                if (mod == 1)
                {
                    iVar6 = 0x3e1;
                    puVar16 = iq_YEE_offset;
                    do
                    {
                        IQ_Get_cfgdata(*ppvVar13,iVar6,handle->pCfgdata,handle->iq.IQ_YEE[0].data + *puVar16, 0x205);
                        iVar6 = iVar6 + 1;
                        puVar16 = puVar16 + 1;
                    } while (iVar6 != 0x435);
                    cfg_getcfg_info_byenum(*ppvVar13,DBG_IQ_ITP_YEE,NULL,&info);
                    pIVar10 = handle->doIPInterp + 0x3e0;
                    do
                    {
                        pIVar11 = pIVar10 + 1;
                        *pIVar10 = IQ_OFF;
                        pIVar10 = pIVar11;
                    } while (pIVar11 != handle->doIPInterp + 0x436);
                    pMVar9 = handle->iq_interp.interEn.data + 0x266;
                    if (handle->iq_interp.interEn.data[0x266] == 1)
                    {
                        pIVar10 = handle->doIPInterp + 0x3e1;
                        do
                        {
                            pMVar9 = pMVar9 + 1;
                            *pIVar10 = (u32)*pMVar9;
                            pIVar10 = pIVar10 + 1;
                        } while (pMVar9 != handle->iq_interp.interEn.data + 0x2ba);
                    }
                }
                if (uVar7 == 0)
                {
                    iVar6 = 0;
                }
                else
                    iVar6 = uVar7 - 1;
                pMVar8 = handle->iq_info3a.GainTbl;
                MVar18 = handle->iq_info3a.iq_step_now;
                MVar17 = pMVar8[iVar6];
                MVar24 = pMVar8[uVar7];
                if (mod == 3)
                {
                    iVar23 = iVar6 * 0x205 + 0x39bba;
                    iVar6 = uVar7 * 0x205 + 0x39bba;
                }
                else
                {
                    iVar23 = iVar6 * 0x205 + 0x15c03;
                    iVar6 = uVar7 * 0x205 + 0x15c03;
                }
                pIVar10 = handle->doIPInterp + 0x3e1;
                DVar20 = DBG_IQ_YEE_EN;
                puStack_4c = iq_YEE_offset;
                do
                {
                    cfg_getcfg_info_byenum(*ppvVar13,DVar20,NULL,&info);
                    for (iVar19 = 0; iVar19 < info.col; iVar19 = iVar19 + 1)
                    {
                        iVar4 = IQ_PARAMETER_TYPE(info.type);
                        iVar15 = iVar4 * iVar19 + (u32)*puStack_4c;
                        puVar14 = (u16 *)((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar23);
                        puVar16 = (u16 *)((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar6);
                        if (iVar4 == 4)
                        {
                            MVar5 = IQ_para_inter(0,*pIVar10,MVar18,MVar17,MVar24, *(MS_U32 *) ((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar23), *(MS_U32 *) ((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar6));
                            *(MS_U32 *)(handle->iq_sub.IQ_YEE.data + iVar15) = MVar5;
                        }
                        else if (iVar4 == 2)
                        {
                            MVar5 = IQ_para_inter(0,*pIVar10,MVar18,MVar17,MVar24,(u32)*puVar14,(u32)*puVar16);
                            *(short *)(handle->iq_sub.IQ_YEE.data + iVar15) = (short)MVar5;
                        }
                        else
                        {
                            MVar5 = IQ_para_inter(0,*pIVar10,MVar18,MVar17,MVar24,(u32)*(u8 *)puVar14, (u32)*(u8 *)puVar16);
                            handle->iq_sub.IQ_YEE.data[iVar15] = (MS_U8)MVar5;
                        }
                    }
                    DVar20 = DVar20 + DBG_VERSION_VENDOR;
                    pIVar10 = pIVar10 + 1;
                    puStack_4c = puStack_4c + 1;
                } while (DVar20 != DBG_IQ_YEE_END);
            }
            IQ_Patch_YEE(handle);
            IspRegSetYEE(handle,&handle->iq_sub.IQ_YEE);
            break;
        case 0x20:
            ppvVar13 = &handle->IqDbgBuf;
            if (handle->doIPbyBV[0x20] == 1)
            {
                if (mod == 1)
                {
                    puVar16 = iq_SIIR_offset;
                    iVar6 = 0x44e;
                    do
                    {
                        iVar23 = iVar6 + 1;
                        IQ_Get_cfgdata(*ppvVar13,iVar6,handle->pCfgdata,handle->iq.IQ_SIIR[0].data + *puVar16, 0x56);
                        puVar16 = puVar16 + 1;
                        iVar6 = iVar23;
                    } while (iVar23 != 0x460);
                    cfg_getcfg_info_byenum(*ppvVar13,DBG_IQ_ITP_SIIR,NULL,&info);
                    pIVar10 = handle->doIPInterp + 0x44d;
                    do
                    {
                        pIVar11 = pIVar10 + 1;
                        *pIVar10 = IQ_OFF;
                        pIVar10 = pIVar11;
                    } while (pIVar11 != handle->doIPInterp + 0x461);
                    pMVar9 = handle->iq_interp.interEn.data + 0x2d1;
                    if (handle->iq_interp.interEn.data[0x2d1] == 1)
                    {
                        pIVar10 = handle->doIPInterp + 0x44e;
                        do
                        {
                            pMVar9 = pMVar9 + 1;
                            *pIVar10 = (u32)*pMVar9;
                            pIVar10 = pIVar10 + 1;
                        } while (pMVar9 != handle->iq_interp.interEn.data + 0x2e3);
                    }
                }
                if (uVar21 == 0)
                {
                    iVar6 = 0;
                }
                else
                    iVar6 = uVar21 - 1;
                MVar18 = handle->iq.BvTbl[iVar6];
                MVar17 = handle->IqInput->nBV;
                MVar24 = handle->iq.BvTbl[uVar21];
                if (mod == 3)
                {
                    iVar6 = iVar6 * 0x56 + 0x3d12e;
                    iVar23 = uVar21 * 0x56 + 0x3d12e;
                }
                else
                {
                    iVar6 = iVar6 * 0x56 + 0x19177;
                    iVar23 = uVar21 * 0x56 + 0x19177;
                }
                pIStack_54 = handle->doIPInterp + 0x44e;
                DVar20 = DBG_IQ_SIIR_EN;
                puStack_4c = iq_SIIR_offset;
                do
                {
                    cfg_getcfg_info_byenum(*ppvVar13,DVar20,NULL,&info);
                    for (iVar19 = 0; iVar19 < info.col; iVar19 = iVar19 + 1)
                    {
                        iVar4 = IQ_PARAMETER_TYPE(info.type);
                        iVar15 = iVar4 * iVar19 + (u32)*puStack_4c;
                        puVar16 = (u16 *)((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar6);
                        puVar14 = (u16 *)((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar23);
                        if (iVar4 == 4)
                        {
                            MVar5 = IQ_para_interS(0,*pIStack_54,MVar17,MVar18,MVar24, *(MS_S32 *) ((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar6), *(MS_S32 *) ((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar23));
                            *(MS_U32 *)(handle->iq_sub.IQ_SIIR.data + iVar15) = MVar5;
                        }
                        else if (iVar4 == 2)
                        {
                            MVar5 = IQ_para_interS(0,*pIStack_54,MVar17,MVar18,MVar24,(u32)*puVar16,(u32)*puVar14) ;
                            *(short *)(handle->iq_sub.IQ_SIIR.data + iVar15) = (short)MVar5;
                        }
                        else
                        {
                            MVar5 = IQ_para_interS(0,*pIStack_54,MVar17,MVar18,MVar24,(u32)*(u8 *)puVar16, (u32)*(u8 *)puVar14);
                            handle->iq_sub.IQ_SIIR.data[iVar15] = (MS_U8)MVar5;
                        }
                    }
                    DVar20 = DVar20 + DBG_VERSION_VENDOR;
                    pIStack_54 = pIStack_54 + 1;
                    puStack_4c = puStack_4c + 1;
                } while (DVar20 != DBG_IQ_SIIR_END);
            }
            else
            {
                if (mod == 1)
                {
                    iVar6 = 0x44e;
                    puVar16 = iq_SIIR_offset;
                    do
                    {
                        IQ_Get_cfgdata(*ppvVar13,iVar6,handle->pCfgdata,handle->iq.IQ_SIIR[0].data + *puVar16, 0x56);
                        iVar6 = iVar6 + 1;
                        puVar16 = puVar16 + 1;
                    } while (iVar6 != 0x460);
                    cfg_getcfg_info_byenum(*ppvVar13,DBG_IQ_ITP_SIIR,NULL,&info);
                    pIVar10 = handle->doIPInterp + 0x44d;
                    do
                    {
                        pIVar11 = pIVar10 + 1;
                        *pIVar10 = IQ_OFF;
                        pIVar10 = pIVar11;
                    } while (pIVar11 != handle->doIPInterp + 0x461);
                    pMVar9 = handle->iq_interp.interEn.data + 0x2d1;
                    if (handle->iq_interp.interEn.data[0x2d1] == 1)
                    {
                        pIVar10 = handle->doIPInterp + 0x44e;
                        do
                        {
                            pMVar9 = pMVar9 + 1;
                            *pIVar10 = (u32)*pMVar9;
                            pIVar10 = pIVar10 + 1;
                        } while (pMVar9 != handle->iq_interp.interEn.data + 0x2e3);
                    }
                }
                if (uVar7 == 0)
                {
                    iVar6 = 0;
                }
                else
                    iVar6 = uVar7 - 1;
                pMVar8 = handle->iq_info3a.GainTbl;
                MVar18 = handle->iq_info3a.iq_step_now;
                MVar17 = pMVar8[iVar6];
                MVar24 = pMVar8[uVar7];
                if (mod == 3)
                {
                    iVar23 = iVar6 * 0x56 + 0x3d12e;
                    iVar6 = (short)uVar1 * 0x56 + 0x3d12e;
                }
                else
                {
                    iVar23 = iVar6 * 0x56 + 0x19177;
                    iVar6 = (short)uVar1 * 0x56 + 0x19177;
                }
                pIStack_54 = handle->doIPInterp + 0x44e;
                DVar20 = DBG_IQ_SIIR_EN;
                puStack_4c = iq_SIIR_offset;
                do
                {
                    cfg_getcfg_info_byenum(*ppvVar13,DVar20,NULL,&info);
                    for (iVar19 = 0; iVar19 < info.col; iVar19 = iVar19 + 1)
                    {
                        iVar4 = IQ_PARAMETER_TYPE(info.type);
                        iVar15 = iVar4 * iVar19 + (u32)*puStack_4c;
                        puVar16 = (u16 *)((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar23);
                        puVar14 = (u16 *)((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar6);
                        if (iVar4 == 4)
                        {
                            MVar5 = IQ_para_inter(0,*pIStack_54,MVar18,MVar17,MVar24, *(MS_U32 *) ((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar23), *(MS_U32 *) ((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar6));
                            *(MS_U32 *)(handle->iq_sub.IQ_SIIR.data + iVar15) = MVar5;
                        }
                        else if (iVar4 == 2)
                        {
                            MVar5 = IQ_para_inter(0,*pIStack_54,MVar18,MVar17,MVar24,(u32)*puVar16,(u32)*puVar14);
                            *(short *)(handle->iq_sub.IQ_SIIR.data + iVar15) = (short)MVar5;
                        }
                        else
                        {
                            MVar5 = IQ_para_inter(0,*pIStack_54,MVar18,MVar17,MVar24,(u32)*(u8 *)puVar16, (u32)*(u8 *)puVar14);
                            handle->iq_sub.IQ_SIIR.data[iVar15] = (MS_U8)MVar5;
                        }
                    }
                    DVar20 = DVar20 + DBG_VERSION_VENDOR;
                    pIStack_54 = pIStack_54 + 1;
                    puStack_4c = puStack_4c + 1;
                } while (DVar20 != DBG_IQ_SIIR_END);
            }
            IspRegSetSIIR(handle,&handle->iq_sub.IQ_SIIR);
            break;
        case 0x22:
            ppvVar13 = &handle->IqDbgBuf;
            if (mod == 1)
            {
                iVar6 = 0x462;
                puVar16 = iq_PFC_offset;
                do
                {
                    IQ_Get_cfgdata(*ppvVar13,iVar6,handle->pCfgdata,handle->iq.IQ_PFC[0].data + *puVar16,0xce) ;
                    iVar6 = iVar6 + 1;
                    puVar16 = puVar16 + 1;
                } while (iVar6 != 0x47e);
                cfg_getcfg_info_byenum(*ppvVar13,DBG_IQ_ITP_PFC,NULL,&info);
                pIVar10 = handle->doIPInterp + 0x461;
                do
                {
                    pIVar11 = pIVar10 + 1;
                    *pIVar10 = IQ_OFF;
                    pIVar10 = pIVar11;
                } while (pIVar11 != handle->doIPInterp + 0x47f);
                pMVar9 = handle->iq_interp.interEn.data + 0x2e4;
                if (handle->iq_interp.interEn.data[0x2e4] == 1)
                {
                    pIVar10 = handle->doIPInterp + 0x462;
                    do
                    {
                        pMVar9 = pMVar9 + 1;
                        *pIVar10 = (u32)*pMVar9;
                        pIVar10 = pIVar10 + 1;
                    } while (pMVar9 != handle->iq_interp.interEn.data + 0x300);
                }
            }
            if (uVar7 == 0)
            {
                iVar6 = 0;
            }
            else
                iVar6 = uVar7 - 1;
            pMVar8 = handle->iq_info3a.GainTbl;
            MVar18 = handle->iq_info3a.iq_step_now;
            MVar17 = pMVar8[iVar6];
            MVar24 = pMVar8[uVar7];
            if (mod == 3)
            {
                iVar23 = iVar6 * 0xce + 0x3d68e;
                iVar6 = (short)uVar1 * 0xce + 0x3d68e;
            }
            else
            {
                iVar23 = iVar6 * 0xce + 0x196d7;
                iVar6 = (short)uVar1 * 0xce + 0x196d7;
            }
            pIVar10 = handle->doIPInterp + 0x462;
            DVar20 = DBG_IQ_PFC_EN;
            puStack_4c = iq_PFC_offset;
            do
            {
                cfg_getcfg_info_byenum(*ppvVar13,DVar20,NULL,&info);
                for (iVar19 = 0; iVar19 < info.col; iVar19 = iVar19 + 1)
                {
                    iVar4 = IQ_PARAMETER_TYPE(info.type);
                    iVar15 = iVar4 * iVar19 + (u32)*puStack_4c;
                    puVar14 = (u16 *)((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar23);
                    puVar16 = (u16 *)((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar6);
                    if (iVar4 == 4)
                    {
                        MVar5 = IQ_para_inter(0,*pIVar10,MVar18,MVar17,MVar24, *(MS_U32 *) ((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar23), *(MS_U32 *) ((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar6));
                        *(MS_U32 *)(handle->iq_sub.IQ_PFC.data + iVar15) = MVar5;
                    }
                    else if (iVar4 == 2)
                    {
                        MVar5 = IQ_para_inter(0,*pIVar10,MVar18,MVar17,MVar24,(u32)*puVar14,(u32)*puVar16);
                        *(short *)(handle->iq_sub.IQ_PFC.data + iVar15) = (short)MVar5;
                    }
                    else
                    {
                        MVar5 = IQ_para_inter(0,*pIVar10,MVar18,MVar17,MVar24,(u32)*(u8 *)puVar14, (u32)*(u8 *)puVar16);
                        handle->iq_sub.IQ_PFC.data[iVar15] = (MS_U8)MVar5;
                    }
                }
                DVar20 = DVar20 + DBG_VERSION_VENDOR;
                pIVar10 = pIVar10 + 1;
                puStack_4c = puStack_4c + 1;
            } while (DVar20 != DBG_IQ_PFC_END);
            IspRegSetPFC(handle,&handle->iq_sub.IQ_PFC);
            break;
        case 0x23:
            ppvVar13 = &handle->IqDbgBuf;
            if (handle->doIPbyBV[0x23] == 1)
            {
                if (mod == 1)
                {
                    iVar6 = 0x480;
                    puVar16 = iq_GNR_offset;
                    do
                    {
                        IQ_Get_cfgdata(*ppvVar13,iVar6,handle->pCfgdata,handle->iq.IQ_GNR[0].data + *puVar16, 0x126);
                        iVar6 = iVar6 + 1;
                        puVar16 = puVar16 + 1;
                    } while (iVar6 != 0x4b9);
                    cfg_getcfg_info_byenum(*ppvVar13,DBG_IQ_ITP_GNR,NULL,&info);
                    pIVar10 = handle->doIPInterp + 0x47f;
                    do
                    {
                        pIVar11 = pIVar10 + 1;
                        *pIVar10 = IQ_OFF;
                        pIVar10 = pIVar11;
                    } while (pIVar11 != handle->doIPInterp + 0x4ba);
                    pMVar9 = handle->iq_interp.interEn.data + 0x301;
                    if (handle->iq_interp.interEn.data[0x301] == 1)
                    {
                        pIVar10 = handle->doIPInterp + 0x480;
                        do
                        {
                            pMVar9 = pMVar9 + 1;
                            *pIVar10 = (u32)*pMVar9;
                            pIVar10 = pIVar10 + 1;
                        } while (pMVar9 != handle->iq_interp.interEn.data + 0x33a);
                    }
                }
                if (uVar21 == 0)
                {
                    iVar6 = 0;
                }
                else
                    iVar6 = uVar21 - 1;
                MVar18 = handle->iq.BvTbl[iVar6];
                MVar17 = handle->IqInput->nBV;
                MVar24 = handle->iq.BvTbl[uVar21];
                if (mod == 3)
                {
                    iVar6 = iVar6 * 0x126 + 0x3e36e;
                    iVar23 = uVar21 * 0x126 + 0x3e36e;
                }
                else
                {
                    iVar6 = iVar6 * 0x126 + 0x1a3b7;
                    iVar23 = uVar21 * 0x126 + 0x1a3b7;
                }
                pIVar10 = handle->doIPInterp + 0x480;
                DVar20 = DBG_IQ_GNR_EN;
                puStack_4c = iq_GNR_offset;
                do
                {
                    cfg_getcfg_info_byenum(*ppvVar13,DVar20,NULL,&info);
                    for (iVar19 = 0; iVar19 < info.col; iVar19 = iVar19 + 1)
                    {
                        iVar4 = IQ_PARAMETER_TYPE(info.type);
                        iVar15 = iVar4 * iVar19 + (u32)*puStack_4c;
                        puVar14 = (u16 *)((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar6);
                        puVar16 = (u16 *)((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar23);
                        if (iVar4 == 4)
                        {
                            MVar5 = IQ_para_interS(0,*pIVar10,MVar17,MVar18,MVar24, *(MS_S32 *) ((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar6), *(MS_S32 *) ((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar23));
                            *(MS_U32 *)(handle->iq_sub.IQ_GNR.data + iVar15) = MVar5;
                        }
                        else if (iVar4 == 2)
                        {
                            MVar5 = IQ_para_interS(0,*pIVar10,MVar17,MVar18,MVar24,(u32)*puVar14,(u32)*puVar16);
                            *(short *)(handle->iq_sub.IQ_GNR.data + iVar15) = (short)MVar5;
                        }
                        else
                        {
                            MVar5 = IQ_para_interS(0,*pIVar10,MVar17,MVar18,MVar24,(u32)*(u8 *)puVar14, (u32)*(u8 *)puVar16);
                            handle->iq_sub.IQ_GNR.data[iVar15] = (MS_U8)MVar5;
                        }
                    }
                    DVar20 = DVar20 + DBG_VERSION_VENDOR;
                    pIVar10 = pIVar10 + 1;
                    puStack_4c = puStack_4c + 1;
                } while (DVar20 != DBG_IQ_GNR_END);
            }
            else
            {
                if (mod == 1)
                {
                    iVar6 = 0x480;
                    puVar16 = iq_GNR_offset;
                    do
                    {
                        IQ_Get_cfgdata(*ppvVar13,iVar6,handle->pCfgdata,handle->iq.IQ_GNR[0].data + *puVar16, 0x126);
                        iVar6 = iVar6 + 1;
                        puVar16 = puVar16 + 1;
                    } while (iVar6 != 0x4b9);
                    cfg_getcfg_info_byenum(*ppvVar13,DBG_IQ_ITP_GNR,NULL,&info);
                    pIVar10 = handle->doIPInterp + 0x47f;
                    do
                    {
                        pIVar11 = pIVar10 + 1;
                        *pIVar10 = IQ_OFF;
                        pIVar10 = pIVar11;
                    } while (handle->doIPInterp + 0x4ba != pIVar11);
                    pMVar9 = handle->iq_interp.interEn.data + 0x301;
                    if (handle->iq_interp.interEn.data[0x301] == 1)
                    {
                        pIVar10 = handle->doIPInterp + 0x480;
                        do
                        {
                            pMVar9 = pMVar9 + 1;
                            *pIVar10 = (u32)*pMVar9;
                            pIVar10 = pIVar10 + 1;
                        } while (handle->iq_interp.interEn.data + 0x33a != pMVar9);
                    }
                }
                if (uVar7 == 0)
                {
                    iVar6 = 0;
                }
                else
                    iVar6 = uVar7 - 1;
                pMVar8 = handle->iq_info3a.GainTbl;
                MVar18 = handle->iq_info3a.iq_step_now;
                MVar17 = pMVar8[iVar6];
                MVar24 = pMVar8[uVar7];
                if (mod == 3)
                {
                    iVar23 = iVar6 * 0x126 + 0x3e36e;
                    iVar6 = uVar7 * 0x126 + 0x3e36e;
                }
                else
                {
                    iVar23 = iVar6 * 0x126 + 0x1a3b7;
                    iVar6 = uVar7 * 0x126 + 0x1a3b7;
                }
                pIVar10 = handle->doIPInterp + 0x480;
                DVar20 = DBG_IQ_GNR_EN;
                puStack_4c = iq_GNR_offset;
                do
                {
                    cfg_getcfg_info_byenum(*ppvVar13,DVar20,NULL,&info);
                    for (iVar19 = 0; iVar19 < info.col; iVar19 = iVar19 + 1)
                    {
                        iVar4 = IQ_PARAMETER_TYPE(info.type);
                        iVar15 = iVar4 * iVar19 + (u32)*puStack_4c;
                        puVar14 = (u16 *)((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar23);
                        puVar16 = (u16 *)((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar6);
                        if (iVar4 == 4)
                        {
                            MVar5 = IQ_para_inter(0,*pIVar10,MVar18,MVar17,MVar24, *(MS_U32 *) ((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar23), *(MS_U32 *) ((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar6));
                            *(MS_U32 *)(handle->iq_sub.IQ_GNR.data + iVar15) = MVar5;
                        }
                        else if (iVar4 == 2)
                        {
                            MVar5 = IQ_para_inter(0,*pIVar10,MVar18,MVar17,MVar24,(u32)*puVar14,(u32)*puVar16);
                            *(short *)(handle->iq_sub.IQ_GNR.data + iVar15) = (short)MVar5;
                        }
                        else
                        {
                            MVar5 = IQ_para_inter(0,*pIVar10,MVar18,MVar17,MVar24,(u32)*(u8 *)puVar14, (u32)*(u8 *)puVar16);
                            handle->iq_sub.IQ_GNR.data[iVar15] = (MS_U8)MVar5;
                        }
                    }
                    DVar20 = DVar20 + DBG_VERSION_VENDOR;
                    pIVar10 = pIVar10 + 1;
                    puStack_4c = puStack_4c + 1;
                } while (DVar20 != DBG_IQ_GNR_END);
            }
            IQ_Patch_GNR(handle);
            IspRegSetGNR(handle,&handle->iq_sub.IQ_GNR);
            break;
        case 0x2c:
            ppvVar13 = &handle->IqDbgBuf;
            if (handle->doIPbyBV[0x2c] == 1)
            {
                if (mod == 1)
                {
                    iVar6 = 0x501;
                    puVar16 = iq_ADJUV_offset;
                    do
                    {
                        IQ_Get_cfgdata(*ppvVar13,iVar6,handle->pCfgdata,handle->iq.IQ_ADJUV[0].data + *puVar16, 0x2d);
                        iVar6 = iVar6 + 1;
                        puVar16 = puVar16 + 1;
                    } while (iVar6 != 0x50b);
                    cfg_getcfg_info_byenum(*ppvVar13,DBG_IQ_ITP_ADJUV,NULL,&info);
                    pIVar10 = handle->doIPInterp + 0x500;
                    do
                    {
                        pIVar11 = pIVar10 + 1;
                        *pIVar10 = IQ_OFF;
                        pIVar10 = pIVar11;
                    } while (pIVar11 != handle->doIPInterp + 0x50c);
                    pMVar9 = handle->iq_interp.interEn.data + 0x37f;
                    if (handle->iq_interp.interEn.data[0x37f] == 1)
                    {
                        pIVar10 = handle->doIPInterp + 0x501;
                        do
                        {
                            pMVar9 = pMVar9 + 1;
                            *pIVar10 = (u32)*pMVar9;
                            pIVar10 = pIVar10 + 1;
                        } while (pMVar9 != handle->iq_interp.interEn.data + 0x389);
                    }
                }
                if (uVar21 == 0)
                {
                    iVar6 = 0;
                }
                else
                    iVar6 = uVar21 - 1;
                MVar18 = handle->iq.BvTbl[iVar6];
                MVar17 = handle->IqInput->nBV;
                MVar24 = handle->iq.BvTbl[uVar21];
                if (mod == 3)
                {
                    iVar6 = iVar6 * 0x2d + 0x3f5ce;
                    iVar23 = uVar21 * 0x2d + 0x3f5ce;
                }
                else
                {
                    iVar6 = iVar6 * 0x2d + 0x1b617;
                    iVar23 = uVar21 * 0x2d + 0x1b617;
                }
                pIVar10 = handle->doIPInterp + 0x501;
                DVar20 = DBG_IQ_ADJUV_UV_BY_Y_EN;
                puStack_4c = iq_ADJUV_offset;
                do
                {
                    cfg_getcfg_info_byenum(*ppvVar13,DVar20,NULL,&info);
                    for (iVar19 = 0; iVar19 < info.col; iVar19 = iVar19 + 1)
                    {
                        iVar4 = IQ_PARAMETER_TYPE(info.type);
                        iVar15 = iVar4 * iVar19 + (u32)*puStack_4c;
                        puVar14 = (u16 *)((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar6);
                        puVar16 = (u16 *)((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar23);
                        if (iVar4 == 4)
                        {
                            MVar5 = IQ_para_interS(0,*pIVar10,MVar17,MVar18,MVar24, *(MS_S32 *) ((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar6), *(MS_S32 *) ((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar23));
                            *(MS_U32 *)(handle->iq_sub.IQ_ADJUV.data + iVar15) = MVar5;
                        }
                        else if (iVar4 == 2)
                        {
                            MVar5 = IQ_para_interS(0,*pIVar10,MVar17,MVar18,MVar24,(u32)*puVar14,(u32)*puVar16);
                            *(short *)(handle->iq_sub.IQ_ADJUV.data + iVar15) = (short)MVar5;
                        }
                        else
                        {
                            MVar5 = IQ_para_interS(0,*pIVar10,MVar17,MVar18,MVar24,(u32)*(u8 *)puVar14, (u32)*(u8 *)puVar16);
                            handle->iq_sub.IQ_ADJUV.data[iVar15] = (MS_U8)MVar5;
                        }
                    }
                    DVar20 = DVar20 + DBG_VERSION_VENDOR;
                    pIVar10 = pIVar10 + 1;
                    puStack_4c = puStack_4c + 1;
                } while (DVar20 != DBG_IQ_ADJUV_END);
            }
            else
            {
                if (mod == 1)
                {
                    iVar6 = 0x501;
                    puVar16 = iq_ADJUV_offset;
                    do
                    {
                        IQ_Get_cfgdata(*ppvVar13,iVar6,handle->pCfgdata,handle->iq.IQ_ADJUV[0].data + *puVar16, 0x2d);
                        iVar6 = iVar6 + 1;
                        puVar16 = puVar16 + 1;
                    } while (iVar6 != 0x50b);
                    cfg_getcfg_info_byenum(*ppvVar13,DBG_IQ_ITP_ADJUV,NULL,&info);
                    pIVar10 = handle->doIPInterp + 0x500;
                    do
                    {
                        pIVar11 = pIVar10 + 1;
                        *pIVar10 = IQ_OFF;
                        pIVar10 = pIVar11;
                    } while (pIVar11 != handle->doIPInterp + 0x50c);
                    pMVar9 = handle->iq_interp.interEn.data + 0x37f;
                    if (handle->iq_interp.interEn.data[0x37f] == 1)
                    {
                        pIVar10 = handle->doIPInterp + 0x501;
                        do
                        {
                            pMVar9 = pMVar9 + 1;
                            *pIVar10 = (u32)*pMVar9;
                            pIVar10 = pIVar10 + 1;
                        } while (pMVar9 != handle->iq_interp.interEn.data + 0x389);
                    }
                }
                if (uVar7 == 0)
                {
                    iVar6 = 0;
                }
                else
                    iVar6 = uVar7 - 1;
                pMVar8 = handle->iq_info3a.GainTbl;
                MVar17 = pMVar8[iVar6];
                MVar24 = pMVar8[(short)uVar1];
                MVar18 = handle->iq_info3a.iq_step_now;
                iVar23 = (short)uVar1 * 0x2d;
                if (mod == 3)
                {
                    iVar6 = iVar6 * 0x2d + 0x3f5ce;
                    iVar23 = iVar23 + 0x3f5ce;
                }
                else
                {
                    iVar6 = iVar6 * 0x2d + 0x1b617;
                    iVar23 = iVar23 + 0x1b617;
                }
                pIVar10 = handle->doIPInterp + 0x501;
                DVar20 = DBG_IQ_ADJUV_UV_BY_Y_EN;
                puStack_4c = iq_ADJUV_offset;
                do
                {
                    cfg_getcfg_info_byenum(*ppvVar13,DVar20,NULL,&info);
                    for (iVar19 = 0; iVar19 < info.col; iVar19 = iVar19 + 1)
                    {
                        iVar4 = IQ_PARAMETER_TYPE(info.type);
                        iVar15 = iVar4 * iVar19 + (u32)*puStack_4c;
                        puVar14 = (u16 *)((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar6);
                        puVar16 = (u16 *)((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar23);
                        if (iVar4 == 4)
                        {
                            MVar5 = IQ_para_inter(0,*pIVar10,MVar18,MVar17,MVar24, *(MS_U32 *) ((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar6), *(MS_U32 *) ((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar23));
                            *(MS_U32 *)(handle->iq_sub.IQ_ADJUV.data + iVar15) = MVar5;
                        }
                        else if (iVar4 == 2)
                        {
                            MVar5 = IQ_para_inter(0,*pIVar10,MVar18,MVar17,MVar24,(u32)*puVar14,(u32)*puVar16);
                            *(short *)(handle->iq_sub.IQ_ADJUV.data + iVar15) = (short)MVar5;
                        }
                        else
                        {
                            MVar5 = IQ_para_inter(0,*pIVar10,MVar18,MVar17,MVar24,(u32)*(u8 *)puVar14, (u32)*(u8 *)puVar16);
                            handle->iq_sub.IQ_ADJUV.data[iVar15] = (MS_U8)MVar5;
                        }
                    }
                    DVar20 = DVar20 + DBG_VERSION_VENDOR;
                    pIVar10 = pIVar10 + 1;
                    puStack_4c = puStack_4c + 1;
                } while (DVar20 != DBG_IQ_ADJUV_END);
            }
            IspRegSetADJUV(handle,&handle->iq_sub.IQ_ADJUV);
            break;
        case 0x2e:
            ppvVar13 = &handle->IqDbgBuf;
            if (mod == 1)
            {
                iVar6 = 0x50d;
                puVar16 = iq_YUVGAMA_offset;
                do
                {
                    IQ_Get_cfgdata(*ppvVar13,iVar6,handle->pCfgdata,handle->iq.IQ_YUVGAMA[0].data + *puVar16, 0x40c);
                    iVar6 = iVar6 + 1;
                    puVar16 = puVar16 + 1;
                } while (iVar6 != 0x517);
                cfg_getcfg_info_byenum(*ppvVar13,DBG_IQ_ITP_YUVGAMA,NULL,&info);
                pIVar10 = handle->doIPInterp + 0x50c;
                do
                {
                    pIVar11 = pIVar10 + 1;
                    *pIVar10 = IQ_OFF;
                    pIVar10 = pIVar11;
                } while (handle->doIPInterp + 0x518 != pIVar11);
                pMVar9 = handle->iq_interp.interEn.data + 0x38a;
                if (handle->iq_interp.interEn.data[0x38a] == 1)
                {
                    pIVar10 = handle->doIPInterp + 0x50d;
                    do
                    {
                        pMVar9 = pMVar9 + 1;
                        *pIVar10 = (u32)*pMVar9;
                        pIVar10 = pIVar10 + 1;
                    } while (handle->iq_interp.interEn.data + 0x394 != pMVar9);
                }
            }
            if (uVar7 == 0)
            {
                iVar6 = 0;
            }
            else
                iVar6 = uVar7 - 1;
            pMVar8 = handle->iq_info3a.GainTbl;
            MVar18 = handle->iq_info3a.iq_step_now;
            MVar17 = pMVar8[iVar6];
            MVar24 = pMVar8[uVar7];
            if (mod == 3)
            {
                iVar23 = iVar6 * 0x40c + 0x3f89e;
                iVar6 = uVar7 * 0x40c + 0x3f89e;
            }
            else
            {
                iVar23 = iVar6 * 0x40c + 0x1b8e7;
                iVar6 = uVar7 * 0x40c + 0x1b8e7;
            }
            pIStack_54 = handle->doIPInterp + 0x50d;
            DVar20 = DBG_IQ_YUVGAMA_EN;
            puStack_50 = iq_YUVGAMA_offset;
            do
            {
                cfg_getcfg_info_byenum(*ppvVar13,DVar20,NULL,&info);
                for (iVar19 = 0; iVar19 < info.col; iVar19 = iVar19 + 1)
                {
                    iVar4 = IQ_PARAMETER_TYPE(info.type);
                    iVar15 = iVar4 * iVar19 + (u32)*puStack_50;
                    puVar14 = (u16 *)((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar23);
                    puVar16 = (u16 *)((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar6);
                    if (iVar4 == 4)
                    {
                        MVar5 = IQ_para_inter(0,*pIStack_54,MVar18,MVar17,MVar24, *(MS_U32 *) ((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar23), *(MS_U32 *) ((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar6));
                        *(MS_U32 *)(handle->iq_sub.IQ_YUVGAMA.data + iVar15) = MVar5;
                    }
                    else if (iVar4 == 2)
                    {
                        MVar5 = IQ_para_inter(0,*pIStack_54,MVar18,MVar17,MVar24,(u32)*puVar14,(u32)*puVar16);
                        *(short *)(handle->iq_sub.IQ_YUVGAMA.data + iVar15) = (short)MVar5;
                    }
                    else
                    {
                        MVar5 = IQ_para_inter(0,*pIStack_54,MVar18,MVar17,MVar24,(u32)*(u8 *)puVar14, (u32)*(u8 *)puVar16);
                        handle->iq_sub.IQ_YUVGAMA.data[iVar15] = (MS_U8)MVar5;
                    }
                }
                DVar20 = DVar20 + DBG_VERSION_VENDOR;
                pIStack_54 = pIStack_54 + 1;
                puStack_50 = puStack_50 + 1;
            } while (DVar20 != DBG_IQ_YUVGAMA_END);
            IspRegSetYUVGAMA(handle,&handle->iq_sub.IQ_YUVGAMA);
            break;
        case 0x2f:
            if (handle->doIPbyBV[0x2f] == 1)
            {
                if (mod == 1)
                {
                    iVar6 = 0x519;
                    puVar16 = iq_YCUVM10_offset;
                    do
                    {
                        IQ_Get_cfgdata(handle->IqDbgBuf,iVar6,handle->pCfgdata, handle->iq.IQ_YCUVM10[0].data + *puVar16,10);
                        iVar6 = iVar6 + 1;
                        puVar16 = puVar16 + 1;
                    } while (iVar6 != 0x51e);
                    cfg_getcfg_info_byenum(handle->IqDbgBuf,DBG_IQ_ITP_YCUVM10,NULL,&info);
                    handle->doIPInterp[0x518] = IQ_OFF;
                    handle->doIPInterp[0x519] = IQ_OFF;
                    handle->doIPInterp[0x51a] = IQ_OFF;
                    handle->doIPInterp[0x51b] = IQ_OFF;
                    handle->doIPInterp[0x51c] = IQ_OFF;
                    handle->doIPInterp[0x51d] = IQ_OFF;
                    handle->doIPInterp[0x51e] = IQ_OFF;
                    pMVar9 = handle->iq_interp.interEn.data + 0x395;
                    if (handle->iq_interp.interEn.data[0x395] == 1)
                    {
                        pIVar10 = handle->doIPInterp + 0x519;
                        do
                        {
                            pMVar9 = pMVar9 + 1;
                            *pIVar10 = (u32)*pMVar9;
                            pIVar10 = pIVar10 + 1;
                        } while (pMVar9 != handle->iq_interp.interEn.data + 0x39a);
                    }
                }
                uVar3 = uVar3 & 0xff;
                iVar6 = 0;
                if (uVar21 != 0)
                    iVar6 = uVar3 - 1;
                MVar18 = handle->iq.BvTbl[iVar6];
                MVar17 = handle->IqInput->nBV;
                MVar24 = handle->iq.BvTbl[uVar3];
                if (mod == 3)
                {
                    iVar6 = iVar6 * 10 + 0x4395e;
                    iVar23 = uVar3 * 10 + 0x4395e;
                }
                else
                {
                    iVar6 = iVar6 * 10 + 0x1f9a7;
                    iVar23 = uVar3 * 10 + 0x1f9a7;
                }
                local_58 = handle->doIPInterp + 0x519;
                DVar20 = DBG_IQ_YC10_EN;
                puStack_50 = iq_YCUVM10_offset;
                do
                {
                    cfg_getcfg_info_byenum(handle->IqDbgBuf,DVar20,NULL,&info);
                    for (iVar19 = 0; iVar19 < info.col; iVar19 = iVar19 + 1)
                    {
                        iVar4 = IQ_PARAMETER_TYPE(info.type);
                        iVar15 = iVar4 * iVar19 + (u32)*puStack_50;
                        puVar14 = (u16 *)((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar6);
                        puVar16 = (u16 *)((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar23);
                        if (iVar4 == 4)
                        {
                            MVar5 = IQ_para_interS(0,*local_58,MVar17,MVar18,MVar24, *(MS_S32 *) ((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar6), *(MS_S32 *) ((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar23));
                            *(MS_U32 *)(handle->iq_sub.IQ_YCUVM10.data + iVar15) = MVar5;
                        }
                        else if (iVar4 == 2)
                        {
                            MVar5 = IQ_para_interS(0,*local_58,MVar17,MVar18,MVar24,(u32)*puVar14,(u32)*puVar16);
                            *(short *)(handle->iq_sub.IQ_YCUVM10.data + iVar15) = (short)MVar5;
                        }
                        else
                        {
                            MVar5 = IQ_para_interS(0,*local_58,MVar17,MVar18,MVar24,(u32)*(u8 *)puVar14, (u32)*(u8 *)puVar16);
                            handle->iq_sub.IQ_YCUVM10.data[iVar15] = (MS_U8)MVar5;
                        }
                    }
                    DVar20 = DVar20 + DBG_VERSION_VENDOR;
                    local_58 = local_58 + 1;
                    puStack_50 = puStack_50 + 1;
                } while (DVar20 != DBG_IQ_YCUVM10_END);
            }
            else
            {
                if (mod == 1)
                {
                    iVar6 = 0x519;
                    puVar16 = iq_YCUVM10_offset;
                    do
                    {
                        IQ_Get_cfgdata(handle->IqDbgBuf,iVar6,handle->pCfgdata, handle->iq.IQ_YCUVM10[0].data + *puVar16,10);
                        iVar6 = iVar6 + 1;
                        puVar16 = puVar16 + 1;
                    } while (iVar6 != 0x51e);
                    cfg_getcfg_info_byenum(handle->IqDbgBuf,DBG_IQ_ITP_YCUVM10,NULL,&info);
                    handle->doIPInterp[0x518] = IQ_OFF;
                    handle->doIPInterp[0x519] = IQ_OFF;
                    handle->doIPInterp[0x51a] = IQ_OFF;
                    handle->doIPInterp[0x51b] = IQ_OFF;
                    handle->doIPInterp[0x51c] = IQ_OFF;
                    handle->doIPInterp[0x51d] = IQ_OFF;
                    handle->doIPInterp[0x51e] = IQ_OFF;
                    pMVar9 = handle->iq_interp.interEn.data + 0x395;
                    if (handle->iq_interp.interEn.data[0x395] == 1)
                    {
                        pIVar10 = handle->doIPInterp + 0x519;
                        do
                        {
                            pMVar9 = pMVar9 + 1;
                            *pIVar10 = (u32)*pMVar9;
                            pIVar10 = pIVar10 + 1;
                        } while (handle->iq_interp.interEn.data + 0x39a != pMVar9);
                    }
                }
                if (uVar7 == 0)
                {
                    iVar6 = 0;
                }
                else
                    iVar6 = uVar7 - 1;
                pMVar8 = handle->iq_info3a.GainTbl;
                MVar18 = handle->iq_info3a.iq_step_now;
                MVar17 = pMVar8[iVar6];
                iVar23 = ((int)(short)uVar1 + uVar7 * 4) * 2;
                MVar24 = pMVar8[(short)uVar1];
                if (mod == 3)
                {
                    iVar6 = iVar6 * 10 + 0x4395e;
                    iVar23 = iVar23 + 0x4395e;
                }
                else
                {
                    iVar6 = iVar6 * 10 + 0x1f9a7;
                    iVar23 = iVar23 + 0x1f9a7;
                }
                pIVar10 = handle->doIPInterp + 0x519;
                DVar20 = DBG_IQ_YC10_EN;
                puStack_50 = iq_YCUVM10_offset;
                do
                {
                    cfg_getcfg_info_byenum(handle->IqDbgBuf,DVar20,NULL,&info);
                    for (iVar19 = 0; iVar19 < info.col; iVar19 = iVar19 + 1)
                    {
                        iVar4 = IQ_PARAMETER_TYPE(info.type);
                        iVar15 = iVar4 * iVar19 + (u32)*puStack_50;
                        puVar14 = (u16 *)((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar6);
                        puVar16 = (u16 *)((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar23);
                        if (iVar4 == 4)
                        {
                            MVar5 = IQ_para_inter(0,*pIVar10,MVar18,MVar17,MVar24, *(MS_U32 *) ((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar6), *(MS_U32 *) ((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar23));
                            *(MS_U32 *)(handle->iq_sub.IQ_YCUVM10.data + iVar15) = MVar5;
                        }
                        else if (iVar4 == 2)
                        {
                            MVar5 = IQ_para_inter(0,*pIVar10,MVar18,MVar17,MVar24,(u32)*puVar14,(u32)*puVar16);
                            *(short *)(handle->iq_sub.IQ_YCUVM10.data + iVar15) = (short)MVar5;
                        }
                        else
                        {
                            MVar5 = IQ_para_inter(0,*pIVar10,MVar18,MVar17,MVar24,(u32)*(u8 *)puVar14, (u32)*(u8 *)puVar16);
                            handle->iq_sub.IQ_YCUVM10.data[iVar15] = (MS_U8)MVar5;
                        }
                    }
                    DVar20 = DVar20 + DBG_VERSION_VENDOR;
                    pIVar10 = pIVar10 + 1;
                    puStack_50 = puStack_50 + 1;
                } while (DVar20 != DBG_IQ_YCUVM10_END);
            }
            IQ_Patch_YCUVM10(handle);
            IspRegSetYCUVM10(handle,&handle->iq_sub.IQ_YCUVM10);
            break;
        case 0x30:
            cfg_02 = &handle->iq_sub.IQ_COLORTRANS;
            if (mod == 1)
            {
                iVar6 = 0x520;
                puVar16 = iq_COLORTRANS_offset;
                do
                {
                    IQ_Get_cfgdata(handle->IqDbgBuf,iVar6,handle->pCfgdata, handle->iq.IQ_COLORTRANS[0].data + *puVar16,0x25);
                    iVar6 = iVar6 + 1;
                    puVar16 = puVar16 + 1;
                } while (iVar6 != 0x52b);
                cfg_getcfg_info_byenum(handle->IqDbgBuf,DBG_IQ_ITP_COLORTRANS,NULL,&info);
                pIVar10 = handle->doIPInterp + 0x51f;
                do
                {
                    pIVar11 = pIVar10 + 1;
                    *pIVar10 = IQ_OFF;
                    pIVar10 = pIVar11;
                } while (pIVar11 != handle->doIPInterp + 0x52c);
                pMVar9 = handle->iq_interp.interEn.data + 0x39b;
                if (handle->iq_interp.interEn.data[0x39b] == 1)
                {
                    pIVar10 = handle->doIPInterp + 0x520;
                    do
                    {
                        pMVar9 = pMVar9 + 1;
                        *pIVar10 = (u32)*pMVar9;
                        pIVar10 = pIVar10 + 1;
                    } while (handle->iq_interp.interEn.data + 0x3a6 != pMVar9);
                }
            LAB_60052c78:
                p1_02 = handle->iq.IQ_COLORTRANS;
            }
            else
            {
                if (mod != 3)
                    goto LAB_60052c78;
                p1_02 = handle->iq_api20.IQ_COLORTRANS;
            }
            CamOsMemcpy(cfg_02,p1_02,0x25);
            IspRegSetCOLORTRANS(handle,cfg_02);
            break;
        case 0x39:
            ppvVar13 = &handle->IqDbgBuf;
            if (handle->doIPbyBV[0x39] == 1)
            {
                if (mod == 1)
                {
                    iVar6 = 0x4bb;
                    puVar16 = iq_YEE1_offset;
                    do
                    {
                        IQ_Get_cfgdata(*ppvVar13,iVar6,handle->pCfgdata,handle->iq.IQ_YEE1[0].data + *puVar16, 0x151);
                        iVar6 = iVar6 + 1;
                        puVar16 = puVar16 + 1;
                    } while (iVar6 != 0x4f3);
                    cfg_getcfg_info_byenum(*ppvVar13,DBG_IQ_ITP_YEE1,NULL,&info);
                    pIVar10 = handle->doIPInterp + 0x4ba;
                    do
                    {
                        pIVar11 = pIVar10 + 1;
                        *pIVar10 = IQ_OFF;
                        pIVar10 = pIVar11;
                    } while (handle->doIPInterp + 0x4f4 != pIVar11);
                    pMVar9 = handle->iq_interp.interEn.data + 0x33b;
                    if (handle->iq_interp.interEn.data[0x33b] == 1)
                    {
                        pIVar10 = handle->doIPInterp + 0x4bb;
                        do
                        {
                            pMVar9 = pMVar9 + 1;
                            *pIVar10 = (u32)*pMVar9;
                            pIVar10 = pIVar10 + 1;
                        } while (pMVar9 != handle->iq_interp.interEn.data + 0x373);
                    }
                }
                if (uVar21 == 0)
                {
                    iVar6 = 0;
                }
                else
                    iVar6 = uVar21 - 1;
                MVar18 = handle->iq.BvTbl[iVar6];
                MVar17 = handle->IqInput->nBV;
                MVar24 = handle->iq.BvTbl[uVar21];
                if (mod == 3)
                {
                    iVar6 = iVar6 * 0x151 + 0x3bc0a;
                    iVar23 = uVar21 * 0x151 + 0x3bc0a;
                }
                else
                {
                    iVar6 = iVar6 * 0x151 + 0x17c53;
                    iVar23 = uVar21 * 0x151 + 0x17c53;
                }
                pIVar10 = handle->doIPInterp + 0x4bb;
                DVar20 = DBG_IQ_YEE1_EN;
                puStack_50 = iq_YEE1_offset;
                do
                {
                    cfg_getcfg_info_byenum(*ppvVar13,DVar20,NULL,&info);
                    for (iVar19 = 0; iVar19 < info.col; iVar19 = iVar19 + 1)
                    {
                        iVar4 = IQ_PARAMETER_TYPE(info.type);
                        iVar15 = iVar4 * iVar19 + (u32)*puStack_50;
                        puVar14 = (u16 *)((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar6);
                        puVar16 = (u16 *)((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar23);
                        if (iVar4 == 4)
                        {
                            MVar5 = IQ_para_interS(0,*pIVar10,MVar17,MVar18,MVar24, *(MS_S32 *) ((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar6), *(MS_S32 *) ((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar23));
                            *(MS_U32 *)(handle->iq_sub.IQ_YEE1.data + iVar15) = MVar5;
                        }
                        else if (iVar4 == 2)
                        {
                            MVar5 = IQ_para_interS(0,*pIVar10,MVar17,MVar18,MVar24,(u32)*puVar14,(u32)*puVar16);
                            *(short *)(handle->iq_sub.IQ_YEE1.data + iVar15) = (short)MVar5;
                        }
                        else
                        {
                            MVar5 = IQ_para_interS(0,*pIVar10,MVar17,MVar18,MVar24,(u32)*(u8 *)puVar14, (u32)*(u8 *)puVar16);
                            handle->iq_sub.IQ_YEE1.data[iVar15] = (MS_U8)MVar5;
                        }
                    }
                    DVar20 = DVar20 + DBG_VERSION_VENDOR;
                    pIVar10 = pIVar10 + 1;
                    puStack_50 = puStack_50 + 1;
                } while (DVar20 != DBG_IQ_YEE1_END);
            }
            else
            {
                if (mod == 1)
                {
                    iVar6 = 0x4bb;
                    puVar16 = iq_YEE1_offset;
                    do
                    {
                        IQ_Get_cfgdata(*ppvVar13,iVar6,handle->pCfgdata,handle->iq.IQ_YEE1[0].data + *puVar16, 0x151);
                        iVar6 = iVar6 + 1;
                        puVar16 = puVar16 + 1;
                    } while (iVar6 != 0x4f3);
                    cfg_getcfg_info_byenum(*ppvVar13,DBG_IQ_ITP_YEE1,NULL,&info);
                    pIVar10 = handle->doIPInterp + 0x4ba;
                    do
                    {
                        pIVar11 = pIVar10 + 1;
                        *pIVar10 = IQ_OFF;
                        pIVar10 = pIVar11;
                    } while (handle->doIPInterp + 0x4f4 != pIVar11);
                    pMVar9 = handle->iq_interp.interEn.data + 0x33b;
                    if (handle->iq_interp.interEn.data[0x33b] == 1)
                    {
                        pIVar10 = handle->doIPInterp + 0x4bb;
                        do
                        {
                            pMVar9 = pMVar9 + 1;
                            *pIVar10 = (u32)*pMVar9;
                            pIVar10 = pIVar10 + 1;
                        } while (pMVar9 != handle->iq_interp.interEn.data + 0x373);
                    }
                }
                if (uVar7 == 0)
                {
                    iVar6 = 0;
                }
                else
                    iVar6 = uVar7 - 1;
                pMVar8 = handle->iq_info3a.GainTbl;
                MVar18 = handle->iq_info3a.iq_step_now;
                MVar17 = pMVar8[iVar6];
                MVar24 = pMVar8[uVar7];
                if (mod == 3)
                {
                    iVar23 = iVar6 * 0x151 + 0x3bc0a;
                    iVar6 = uVar7 * 0x151 + 0x3bc0a;
                }
                else
                {
                    iVar23 = iVar6 * 0x151 + 0x17c53;
                    iVar6 = uVar7 * 0x151 + 0x17c53;
                }
                pIVar10 = handle->doIPInterp + 0x4bb;
                DVar20 = DBG_IQ_YEE1_EN;
                puStack_50 = iq_YEE1_offset;
                do
                {
                    cfg_getcfg_info_byenum(*ppvVar13,DVar20,NULL,&info);
                    for (iVar19 = 0; iVar19 < info.col; iVar19 = iVar19 + 1)
                    {
                        iVar4 = IQ_PARAMETER_TYPE(info.type);
                        iVar15 = iVar4 * iVar19 + (u32)*puStack_50;
                        puVar14 = (u16 *)((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar23);
                        puVar16 = (u16 *)((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar6);
                        if (iVar4 == 4)
                        {
                            MVar5 = IQ_para_inter(0,*pIVar10,MVar18,MVar17,MVar24, *(MS_U32 *) ((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar23), *(MS_U32 *) ((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar6));
                            *(MS_U32 *)(handle->iq_sub.IQ_YEE1.data + iVar15) = MVar5;
                        }
                        else if (iVar4 == 2)
                        {
                            MVar5 = IQ_para_inter(0,*pIVar10,MVar18,MVar17,MVar24,(u32)*puVar14,(u32)*puVar16);
                            *(short *)(handle->iq_sub.IQ_YEE1.data + iVar15) = (short)MVar5;
                        }
                        else
                        {
                            MVar5 = IQ_para_inter(0,*pIVar10,MVar18,MVar17,MVar24,(u32)*(u8 *)puVar14, (u32)*(u8 *)puVar16);
                            handle->iq_sub.IQ_YEE1.data[iVar15] = (MS_U8)MVar5;
                        }
                    }
                    DVar20 = DVar20 + DBG_VERSION_VENDOR;
                    pIVar10 = pIVar10 + 1;
                    puStack_50 = puStack_50 + 1;
                } while (DVar20 != DBG_IQ_YEE1_END);
            }
            IQ_Patch_YEE1(handle);
            IspRegSetYEE1(handle,&handle->iq_sub.IQ_YEE1);
            break;
        case 0x3a:
            cfg_03 = &handle->iq_sub.IQ_DARK_SHADING;
            if (mod == 1)
            {
                iVar6 = 0x4f5;
                puVar16 = iq_DARK_SHADING_offset;
                do
                {
                    IQ_Get_cfgdata(handle->IqDbgBuf,iVar6,handle->pCfgdata, handle->iq.IQ_DARK_SHADING[0].data + *puVar16,0x14);
                    iVar6 = iVar6 + 1;
                    puVar16 = puVar16 + 1;
                } while (iVar6 != 0x4ff);
                cfg_getcfg_info_byenum(handle->IqDbgBuf,DBG_IQ_ITP_DARK_SHADING,NULL,&info);
                pIVar10 = handle->doIPInterp + 0x4f4;
                do
                {
                    pIVar11 = pIVar10 + 1;
                    *pIVar10 = IQ_OFF;
                    pIVar10 = pIVar11;
                } while (handle->doIPInterp + 0x500 != pIVar11);
                pMVar9 = handle->iq_interp.interEn.data + 0x374;
                if (handle->iq_interp.interEn.data[0x374] == 1)
                {
                    pIVar10 = handle->doIPInterp + 0x4f5;
                    do
                    {
                        pMVar9 = pMVar9 + 1;
                        *pIVar10 = (u32)*pMVar9;
                        pIVar10 = pIVar10 + 1;
                    } while (handle->iq_interp.interEn.data + 0x37e != pMVar9);
                }
            LAB_600530aa:
                p1_03 = handle->iq.IQ_DARK_SHADING;
            }
            else
            {
                if (mod != 3)
                    goto LAB_600530aa;
                p1_03 = handle->iq_api20.IQ_DARK_SHADING;
            }
            CamOsMemcpy(cfg_03,p1_03,0x14);
            IspRegSetDARK_SHADING(handle,cfg_03);
            break;
        case 0x3b:
            cfg_04 = &handle->iq_sub.IQ_YC_CT;
            if (mod == 1)
            {
                iVar6 = 0x52d;
                puVar16 = iq_YC_CT_offset;
                do
                {
                    IQ_Get_cfgdata(handle->IqDbgBuf,iVar6,handle->pCfgdata, handle->iq.IQ_YC_CT[0].data + *puVar16,0x21);
                    iVar6 = iVar6 + 1;
                    puVar16 = puVar16 + 1;
                } while (iVar6 != 0x53d);
                cfg_getcfg_info_byenum(handle->IqDbgBuf,DBG_IQ_ITP_YC_CT,NULL,&info);
                pIVar10 = handle->doIPInterp + 0x52c;
                do
                {
                    pIVar11 = pIVar10 + 1;
                    *pIVar10 = IQ_OFF;
                    pIVar10 = pIVar11;
                } while (handle->doIPInterp + 0x53e != pIVar11);
                pMVar9 = handle->iq_interp.interEn.data + 0x3a7;
                if (handle->iq_interp.interEn.data[0x3a7] == 1)
                {
                    pIVar10 = handle->doIPInterp + 0x52d;
                    do
                    {
                        pMVar9 = pMVar9 + 1;
                        *pIVar10 = (u32)*pMVar9;
                        pIVar10 = pIVar10 + 1;
                    } while (handle->iq_interp.interEn.data + 0x3b7 != pMVar9);
                }
            LAB_60053158:
                p1_04 = handle->iq.IQ_YC_CT;
            }
            else
            {
                if (mod != 3)
                    goto LAB_60053158;
                p1_04 = handle->iq_api20.IQ_YC_CT;
            }
            CamOsMemcpy(cfg_04,p1_04,0x21);
            IspRegSetYC_CT(handle,cfg_04);
            break;
        case 0x3c:
            IQ_Patch_ROI(handle);
            IspRegSetROI(handle);
            break;
        case 0x3d:
            ppvVar13 = &handle->IqDbgBuf;
            if (mod == 1)
            {
                iVar6 = 0x351;
                puVar16 = iq_DEFOG_offset;
                do
                {
                    IQ_Get_cfgdata(*ppvVar13,iVar6,handle->pCfgdata,handle->iq.IQ_DEFOG[0].data + *puVar16, 0x21);
                    iVar6 = iVar6 + 1;
                    puVar16 = puVar16 + 1;
                } while (iVar6 != 0x359);
                cfg_getcfg_info_byenum(*ppvVar13,DBG_IQ_ITP_DEFOG,NULL,&info);
                pIVar10 = handle->doIPInterp + 0x350;
                do
                {
                    pIVar11 = pIVar10 + 1;
                    *pIVar10 = IQ_OFF;
                    pIVar10 = pIVar11;
                } while (handle->doIPInterp + 0x35a != pIVar11);
                pMVar9 = handle->iq_interp.interEn.data + 0x1dd;
                if (handle->iq_interp.interEn.data[0x1dd] == 1)
                {
                    pIVar10 = handle->doIPInterp + 0x351;
                    do
                    {
                        pMVar9 = pMVar9 + 1;
                        *pIVar10 = (u32)*pMVar9;
                        pIVar10 = pIVar10 + 1;
                    } while (pMVar9 != handle->iq_interp.interEn.data + 0x1e5);
                }
            }
            if (uVar7 == 0)
            {
                iVar6 = 0;
            }
            else
                iVar6 = uVar7 - 1;
            pMVar8 = handle->iq_info3a.GainTbl;
            MVar18 = handle->iq_info3a.iq_step_now;
            MVar17 = pMVar8[iVar6];
            MVar24 = pMVar8[(short)uVar1];
            iVar23 = (short)uVar1 * 0x21;
            if (mod == 3)
            {
                iVar6 = iVar6 * 0x21 + 0x43a44;
                iVar23 = iVar23 + 0x43a44;
            }
            else
            {
                iVar6 = iVar6 * 0x21 + 0x1fa8d;
                iVar23 = iVar23 + 0x1fa8d;
            }
            pIVar10 = handle->doIPInterp + 0x351;
            DVar20 = DBG_IQ_DEFOG_EN;
            puStack_50 = iq_DEFOG_offset;
            do
            {
                cfg_getcfg_info_byenum(*ppvVar13,DVar20,NULL,&info);
                for (iVar19 = 0; iVar19 < info.col; iVar19 = iVar19 + 1)
                {
                    iVar4 = IQ_PARAMETER_TYPE(info.type);
                    iVar15 = iVar4 * iVar19 + (u32)*puStack_50;
                    puVar14 = (u16 *)((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar6);
                    puVar16 = (u16 *)((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar23);
                    if (iVar4 == 4)
                    {
                        MVar5 = IQ_para_inter(0,*pIVar10,MVar18,MVar17,MVar24, *(MS_U32 *) ((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar6), *(MS_U32 *) ((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar23));
                        *(MS_U32 *)(handle->iq_sub.IQ_DEFOG.data + iVar15) = MVar5;
                    }
                    else if (iVar4 == 2)
                    {
                        MVar5 = IQ_para_inter(0,*pIVar10,MVar18,MVar17,MVar24,(u32)*puVar14,(u32)*puVar16);
                        *(short *)(handle->iq_sub.IQ_DEFOG.data + iVar15) = (short)MVar5;
                    }
                    else
                    {
                        MVar5 = IQ_para_inter(0,*pIVar10,MVar18,MVar17,MVar24,(u32)*(u8 *)puVar14, (u32)*(u8 *)puVar16);
                        handle->iq_sub.IQ_DEFOG.data[iVar15] = (MS_U8)MVar5;
                    }
                }
                DVar20 = DVar20 + DBG_VERSION_VENDOR;
                pIVar10 = pIVar10 + 1;
                puStack_50 = puStack_50 + 1;
            } while (DVar20 != DBG_IQ_DEFOG_END);
            IspRegSetDEFOG(handle,&handle->iq_sub.IQ_DEFOG);
            break;
        case 0x40:
            ppvVar13 = &handle->IqDbgBuf;
            if (mod == 1)
            {
                iVar6 = 0x1ef;
                puVar16 = iq_DOBC_offset;
                do
                {
                    IQ_Get_cfgdata(*ppvVar13,iVar6,handle->pCfgdata,handle->iq.IQ_DOBC[0].data + *puVar16,0x5a );
                    iVar6 = iVar6 + 1;
                    puVar16 = puVar16 + 1;
                } while (iVar6 != 0x200);
                cfg_getcfg_info_byenum(*ppvVar13,DBG_IQ_ITP_DOBC,NULL,&info);
                pIVar10 = handle->doIPInterp + 0x1ee;
                do
                {
                    pIVar11 = pIVar10 + 1;
                    *pIVar10 = IQ_OFF;
                    pIVar10 = pIVar11;
                } while (handle->doIPInterp + 0x201 != pIVar11);
                pMVar9 = handle->iq_interp.interEn.data + 0x85;
                if (handle->iq_interp.interEn.data[0x85] == 1)
                {
                    pIVar10 = handle->doIPInterp + 0x1ef;
                    do
                    {
                        pMVar9 = pMVar9 + 1;
                        *pIVar10 = (u32)*pMVar9;
                        pIVar10 = pIVar10 + 1;
                    } while (handle->iq_interp.interEn.data + 0x96 != pMVar9);
                }
            }
            if (uVar7 == 0)
            {
                iVar6 = 0;
            }
            else
                iVar6 = uVar7 - 1;
            pMVar8 = handle->iq_info3a.GainTbl;
            MVar17 = handle->iq_info3a.iq_step_now;
            MVar18 = pMVar8[iVar6];
            MVar24 = pMVar8[uVar7];
            if (mod == 3)
            {
                iVar23 = iVar6 * 0x5a + 0x283d2;
                iVar6 = (short)uVar1 * 0x5a + 0x283d2;
            }
            else
            {
                iVar23 = iVar6 * 0x5a + 0x437c;
                iVar6 = (short)uVar1 * 0x5a + 0x437c;
            }
            pIVar10 = handle->doIPInterp + 0x1ef;
            puStack_50 = iq_DOBC_offset;
            pIStack_54 = (IQ_EN *)0x1ef;
            do
            {
                cfg_getcfg_info_byenum(*ppvVar13,(DBG_TAG)pIStack_54,NULL,&info);
                for (iVar19 = 0; iVar19 < info.col; iVar19 = iVar19 + 1)
                {
                    iVar4 = IQ_PARAMETER_TYPE(info.type);
                    iVar15 = iVar4 * iVar19 + (u32)*puStack_50;
                    puVar16 = (u16 *)((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar23);
                    puVar14 = (u16 *)((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar6);
                    if (iVar4 == 4)
                    {
                        MVar5 = IQ_para_inter(0,*pIVar10,MVar17,MVar18,MVar24, *(MS_U32 *) ((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar23), *(MS_U32 *) ((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar15 + iVar6));
                        *(MS_U32 *)(handle->iq_sub.IQ_DOBC.data + iVar15) = MVar5;
                    }
                    else if (iVar4 == 2)
                    {
                        MVar5 = IQ_para_inter(0,*pIVar10,MVar17,MVar18,MVar24,(u32)*puVar16,(u32)*puVar14);
                        *(short *)(handle->iq_sub.IQ_DOBC.data + iVar15) = (short)MVar5;
                    }
                    else
                    {
                        MVar5 = IQ_para_inter(0,*pIVar10,MVar17,MVar18,MVar24,(u32)*(u8 *)puVar16, (u32)*(u8 *)puVar14);
                        handle->iq_sub.IQ_DOBC.data[iVar15] = (MS_U8)MVar5;
                    }
                }
                pIVar10 = pIVar10 + 1;
                pIStack_54 = (IQ_EN *)((int)pIStack_54 + DBG_VERSION_VENDOR);
                puStack_50 = puStack_50 + 1;
            } while (pIStack_54 != (IQ_EN *)0x200);
            IQ_Patch_DOBC(handle);
            IspRegSetDOBC(handle,&handle->iq_sub.IQ_DOBC);
    }
    return 0;
}

int hal_DoIQ(iq_handle_t *handle)
{
    MS_U8 isoind;

    isoind = (MS_U8)handle->iq_info3a.iq_ind_now;
    if (handle->IqInput->nMultiLS_CaliCCMUpdate == MS_TRUE)
        hal_IQ_Set_ALL(handle,25,isoind,(char)handle->doIPMode[0x19]);
    if ((handle->IQAPI20.CTG_Flag.uGrayToColor == 1) || (handle->IQAPI20.CTG_Flag.uColorToGray == 1))
        hal_IQ_Set_ALL(handle,'/',isoind,(char)handle->doIPMode[0x2f]);
    if (handle->IqInput->nMode == IQ_MODE_HDR)
    {
        hal_IQ_Set_ALL(handle,14,isoind,(char)handle->doIPMode[0xe]);
        hal_IQ_Set_ALL(handle,15,isoind,(char)handle->doIPMode[0xf]);
    }
    return 0;
}

int IQ_Patch_StitchFIRVert(iq_handle_t *handle)
{
    return 0xffffffff;
}

int IQ_Patch_StitchFIRHoriVert(iq_handle_t *handle)
{
    return IQ_Patch_StitchFIRVert(handle);
}


int IQ_Patch_StitchLPF(iq_handle_t *handle)
{
    return hal_DoIqStitchLPF(handle);
}



int hal_IQ_InitParameters(iq_handle_t *handle)
{
    IQMode_e IVar1;

    CamOsMemset(handle->ne0.cal_motion_th,0x40,0xc0);
    CamOsMemset(&handle->ne0,0x40,0xc0);
    handle->bIsRetrigger = 0;
    handle->bIsYEEDbg = 0;
    handle->bIsHSVDbg = 0;
    IVar1 = handle->IqInput->nMode;
    if (IVar1 == IQ_MODE_YUV2BAYER)
    {
        IQ_Yuv2Bayer_Init(handle);
    }
    else if (IVar1 == IQ_MODE_YUV)
        IQ_Yuv_Init(handle);
    return 0;
}

int hal_DoIQPerFrame(iq_handle_t *handle)
{
    u8 isoind;
    int iVar1;
    MS_U32 MVar2;
    int iVar3;
    IQ_EN *pIVar4;
    MS_U32 *pMVar5;
    MS_U32 xinR;
    IqInput_t *pIVar6;
    MS_U8 *pMVar7;
    int iVar8;
    u16 *puVar9;
    int iVar10;
    const u16 *puVar11;
    DBG_TAG dbg_item_tag;
    int iVar12;
    MS_U32 xinL;
    MS_U32 xin;
    u32 uVar13;
    const u16 *local_4c;
    iq_cfg_info info;

    pIVar6 = handle->IqInput;
    isoind = (u8)handle->iq_info3a.iq_ind_now;
    uVar13 = (u32)isoind;
    if (((handle->nTotalGain_past != pIVar6->nTotalGain) || (handle->nIspGain_past != pIVar6->nIspGain)) || (handle->nIspGainHDR_past != pIVar6->nIspGainHDR))
    {
        hal_IQ_Set_ALL(handle,'@',isoind,(s8)handle->doIPMode[0x40]);
        hal_IQ_Set_ALL(handle,'\a',isoind,(s8)handle->doIPMode[7]);
        hal_IQ_Set_ALL(handle,'>',isoind,(s8)handle->doIPMode[0x3e]);
        hal_IQ_Set_ALL(handle,15,isoind,(s8)handle->doIPMode[0xf]);
    }
    if ((s8)handle->IQAPI20.APITrigger.APICHK[0x2e] == 1)
        IspRegSetWDRLOC(handle,&handle->iq_sub.IQ_WDRLOC);
    if (handle->IqInput->nMode == IQ_MODE_HDR)
    {
        hal_IQ_Set_ALL(handle,14,isoind,(s8)handle->doIPMode[0xe]);
        hal_IQ_Set_ALL(handle,15,isoind,(s8)handle->doIPMode[0xf]);
    }
    if ((handle->doIPStatus[2] != handle->frameCnt) && (handle->frameCnt != 0))
        IspRegSetNR3D(handle,&handle->iq_sub.IQ_NR3D);
    hal_IQ_Set_ALL(handle,21,isoind,(s8)handle->doIPMode[0x15]);
    if ((handle->IQAPI20.DUMMY_EX.bEnable == E_SS_IQ_TRUE) && (0 < handle->IQAPI20.DUMMY_EX.stManual.stParaAPI.s16DummyEx3))
    {
        *handle->pISPPosition = 1;
    }
    else
        *handle->pISPPosition = 0;
    if (handle->IQAPI20.APITrigger.APICHK[0xf] == 1)
    {
        hal_IQ_API20_SET_ALL(handle,15,isoind);
        if (handle->doIPMode[0x2f] == IQ_OP_TUN)
        {
            iVar3 = 0x519;
            puVar11 = iq_YCUVM10_offset;
            do
            {
                IQ_Get_cfgdata(handle->IqDbgBuf,iVar3,handle->pCfgdata, handle->iq.IQ_YCUVM10[0].data + *puVar11,10);
                iVar3 = iVar3 + 1;
                puVar11 = puVar11 + 1;
            } while (iVar3 != 0x51e);
            cfg_getcfg_info_byenum(handle->IqDbgBuf,DBG_IQ_ITP_YCUVM10,NULL,&info);
            handle->doIPInterp[0x518] = IQ_OFF;
            handle->doIPInterp[0x519] = IQ_OFF;
            handle->doIPInterp[0x51a] = IQ_OFF;
            handle->doIPInterp[0x51b] = IQ_OFF;
            handle->doIPInterp[0x51c] = IQ_OFF;
            handle->doIPInterp[0x51d] = IQ_OFF;
            handle->doIPInterp[0x51e] = IQ_OFF;
            pMVar7 = handle->iq_interp.interEn.data + 0x395;
            if (handle->iq_interp.interEn.data[0x395] == 1)
            {
                pIVar4 = handle->doIPInterp + 0x519;
                do
                {
                    pMVar7 = pMVar7 + 1;
                    *pIVar4 = (u32)*pMVar7;
                    pIVar4 = pIVar4 + 1;
                } while (handle->iq_interp.interEn.data + 0x39a != pMVar7);
            }
        }
        if (uVar13 == 0)
        {
            iVar3 = 0;
        }
        else
            iVar3 = uVar13 - 1;
        pMVar5 = handle->iq_info3a.GainTbl;
        xin = handle->iq_info3a.iq_step_now;
        xinL = pMVar5[iVar3];
        xinR = pMVar5[uVar13];
        if (handle->doIPMode[0x2f] == IQ_OP_API20)
        {
            iVar3 = iVar3 * 10 + 0x4395e;
            iVar8 = uVar13 * 10 + 0x4395e;
        }
        else
        {
            iVar3 = iVar3 * 10 + 0x1f9a7;
            iVar8 = uVar13 * 10 + 0x1f9a7;
        }
        pIVar4 = handle->doIPInterp + 0x519;
        dbg_item_tag = DBG_IQ_YC10_EN;
        local_4c = iq_YCUVM10_offset;
        do
        {
            cfg_getcfg_info_byenum(handle->IqDbgBuf,dbg_item_tag,NULL,&info);
            for (iVar12 = 0; iVar12 < info.col; iVar12 = iVar12 + 1)
            {
                iVar1 = IQ_PARAMETER_TYPE(info.type);
                iVar10 = iVar1 * iVar12 + (u32)*local_4c;
                puVar9 = (u16 *)((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar10 + iVar3);
                puVar11 = (u16 *)((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar10 + iVar8);
                if (iVar1 == 4)
                {
                    MVar2 = IQ_para_inter(0,*pIVar4,xin,xinL,xinR, *(MS_U32 *) ((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar10 + iVar3), *(MS_U32 *) ((int)(handle->iq.IRISOTbl + -1) + 0xe + iVar10 + iVar8));
                    *(MS_U32 *)(handle->iq_sub.IQ_YCUVM10.data + iVar10) = MVar2;
                }
                else if (iVar1 == 2)
                {
                    MVar2 = IQ_para_inter(0,*pIVar4,xin,xinL,xinR,(u32)*puVar9,(u32)*puVar11);
                    *(short *)(handle->iq_sub.IQ_YCUVM10.data + iVar10) = (short)MVar2;
                }
                else
                {
                    MVar2 = IQ_para_inter(0,*pIVar4,xin,xinL,xinR,(u32)*(u8 *)puVar9,(u32)*(u8 *)puVar11);
                    handle->iq_sub.IQ_YCUVM10.data[iVar10] = (MS_U8)MVar2;
                }
            }
            dbg_item_tag = dbg_item_tag + DBG_VERSION_VENDOR;
            pIVar4 = pIVar4 + 1;
            local_4c = local_4c + 1;
        } while (dbg_item_tag != DBG_IQ_YCUVM10_END);
        IQ_Patch_YCUVM10(handle);
        IspRegSetYCUVM10(handle,&handle->iq_sub.IQ_YCUVM10);
        handle->IQAPI20.APITrigger.APICHK[0xf] = 0;
    }
    if ((handle->IQAPI20.ADAPT_GMA.bEnable == E_SS_IQ_TRUE) && (handle->IQAPI20.GMA.bEnable == E_SS_IQ_TRUE))
    {
        hal_IQ_API20_SET_ALL(handle,14,isoind);
        hal_IQ_Set_ALL(handle,27,isoind,(s8)handle->doIPMode[0x1b]);
    }
    if (handle->IQAPI20.ALSC_ADJ.bEnable == E_SS_IQ_TRUE)
    {
        hal_IQ_Set_ALL(handle,'\f',isoind,(s8)handle->doIPMode[0xc]);
    }
    else
    {
        if (handle->ALSC_adj.ALSCInit == 1)
            hal_IQ_Set_ALL(handle,'\f',isoind,(s8)handle->doIPMode[0xc]);
        handle->ALSC_adj.ALSCInit = 0;
    }
    iVar3 = handle->IqInput->nBV;
    if ((handle->PreBV + 10000 < iVar3) || (iVar3 < handle->PreBV + -10000))
    {
        hal_IQ_Set_ALL(handle,'\f',isoind,(s8)handle->doIPMode[0xc]);
        handle->PreBV = handle->IqInput->nBV;
    }
    if (handle->uEnWBGCheckTNRReconverge == 1)
    {
        pIVar6 = handle->IqInput;
        if (((2 < pIVar6->nAwbRx1024 - (u32)handle->AwbStableRGain) || (2 < pIVar6->nAwbGx1024 - (u32)handle->AwbStableGGain)) || (2 < pIVar6->nAwbBx1024 - (u32)handle->AwbStableBGain))
        {
            handle->AwbStableRGain = (MS_U16)pIVar6->nAwbRx1024;
            handle->AwbStableGGain = (MS_U16)pIVar6->nAwbGx1024;
            handle->AwbStableBGain = (MS_U16)pIVar6->nAwbBx1024;
            hal_IQ_API20_SET_ALL(handle,21,isoind);
            hal_IQ_Set_ALL(handle,21,isoind,(s8)handle->doIPMode[0x15]);
        }
    }
    if (handle->D3DCount != 0)
        handle->D3DCount = handle->D3DCount + 0xff;
    pIVar6 = handle->IqInput;
    handle->nTotalGain_past = pIVar6->nTotalGain;
    handle->nIspGain_past = pIVar6->nIspGain;
    handle->nIspGainHDR_past = pIVar6->nIspGainHDR;
    handle->nShutter_past = pIVar6->nShutter;
    return 0;
}
