#include "../../ispalgo_types.h"
#include "cam_os_wrapper.h"
#include "../../iq_utility.h"
#include "../iq_apiset.h"
#include "../iq_struct.h"
#include "../../../../common/hal_common/mhal_common.h"
#include "../../drv_ms_isp_general.h"
#include "../dbg_id.h"
#include "../../drv_ms_rwcfg.h"
#include "../ifado_reg_isp0.h"
#include "../ifado_reg_isp1.h"
#include "../ifado_reg_isp2.h"
#include "../ifado_reg_isp_af1.h"
#include "../ifado_reg_isp_af.h"
#include "../ifado_reg_isp_alsc.h"
#include "../ifado_reg_isp_ci.h"
#include "../ifado_reg_isp_ct_spk.h"
#include "../ifado_reg_isp_decomp.h"
#include "../ifado_reg_isp_dnr00.h"
#include "../ifado_reg_isp_dnr01.h"
#include "../ifado_reg_isp_dnr02.h"
#include "../ifado_reg_isp_dnr03.h"
#include "../ifado_reg_isp_dnr04.h"
#include "../ifado_reg_isp_dnr05.h"
#include "../ifado_reg_isp_dnr06.h"
#include "../ifado_reg_isp_dnr07.h"
#include "../ifado_reg_isp_dobc.h"
#include "../ifado_reg_isp_dpc.h"
#include "../ifado_reg_isp_ee.h"
#include "../ifado_reg_isp_fbcd.h"
#include "../ifado_reg_isp_gain1.h"
#include "../ifado_reg_isp_hdr1.h"
#include "../ifado_reg_isp_hdr.h"
#include "../ifado_reg_isp_tnr.h"
#include "../ifado_reg_isp_log.h"
#include "../ifado_reg_isp_lsc.h"
#include "../ifado_reg_isp_mlnr0.h"
#include "../ifado_reg_isp_mlnr1.h"
#include "../ifado_reg_isp_mload.h"
#include "../ifado_reg_isp_patgen.h"
#include "../ifado_reg_isp_pxl0.h"
#include "../ifado_reg_isp_pxl1.h"
#include "../ifado_reg_isp_rgbir.h"
#include "../ifado_reg_isp_rot.h"
#include "../ifado_reg_isp_shp0.h"
#include "../ifado_reg_isp_sta.h"
#include "../ifado_reg_isp_tnr_log.h"
#include "../ifado_reg_isp_wdr0.h"
#include "../ifado_reg_isp_wdr1.h"
#include "../ifado_reg_isp_wdr2.h"
#include "../ifado_reg_isp_wdr3.h"
#include "../ifado_reg_isp_wdr4.h"
#include "../ifado_reg_isp_wdr5.h"
#include "../ifado_reg_isp_wdr6.h"
#include "../ifado_reg_isp_xnr.h"
#include "../ifado_reg_isp_xvr2.h"
#include "../ifado_reg_isp_xvr.h"
#include "../ifado_reg_isp_yee0.h"
#include "../ifado_reg_isp_yee10.h"
#include "../ifado_reg_isp_yee11.h"
#include "../ifado_reg_isp_yee12.h"
#include "../ifado_reg_isp_yee1.h"
#include "../ifado_reg_isp_yee2.h"
#include "../ifado_reg_isp_yuv0.h"
#include "../hal_isp.h"
#include "../hal_isp_shadow.h"
#include "../hal_mload.h"
#include "../../drv_isp_shadow.h"
#include "mi_isp_iq_datatype.h"
#include "../../isp_3a_if.h"
#include "../iq_regset.h"
#include "../iq_shadow.h"
#include "../iq_api.h"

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

static MS_U32 s_u32DefogKnotX;

static const MS_U16 s_u16DefogCurve[256] = {
    0, 0, 0, 0, 0, 0, 1, 1, 1, 2, 2, 3, 4, 4, 5, 6,
    7, 8, 9, 10, 11, 12, 13, 15, 16, 18, 19, 21, 22, 24, 26, 27,
    29, 31, 33, 35, 37, 39, 42, 44, 46, 49, 51, 53, 56, 59, 61, 64,
    67, 70, 73, 76, 79, 82, 85, 88, 92, 95, 98, 102, 105, 109, 113, 116,
    120, 124, 128, 132, 136, 140, 144, 149, 153, 157, 162, 166, 171, 175, 180, 185,
    190, 195, 199, 204, 210, 215, 220, 225, 230, 236, 241, 247, 252, 258, 264, 270,
    275, 281, 287, 293, 299, 306, 312, 318, 324, 331, 337, 344, 351, 357, 364, 371,
    378, 385, 392, 399, 406, 413, 421, 428, 435, 443, 450, 458, 466, 473, 481, 489,
    497, 505, 513, 521, 530, 538, 546, 555, 563, 572, 581, 589, 598, 607, 616, 625,
    634, 643, 652, 662, 671, 680, 690, 699, 709, 719, 728, 738, 748, 758, 768, 778,
    788, 799, 809, 819, 830, 840, 851, 862, 872, 883, 894, 905, 916, 929, 944, 963,
    986, 1011, 1039, 1070, 1104, 1140, 1179, 1220, 1263, 1308, 1356, 1405, 1456, 1509, 1563, 1619,
    1676, 1734, 1794, 1854, 1915, 1977, 2040, 2103, 2166, 2230, 2294, 2358, 2422, 2485, 2549, 2612,
    2674, 2736, 2797, 2857, 2917, 2975, 3032, 3087, 3141, 3194, 3245, 3294, 3341, 3386, 3429, 3470,
    3508, 3544, 3577, 3608, 3635, 3660, 3682, 3702, 3721, 3738, 3755, 3770, 3785, 3800, 3814, 3828,
    3842, 3857, 3872, 3888, 3904, 3920, 3936, 3952, 3968, 3984, 4000, 4016, 4032, 4048, 4064, 4095,
};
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
u32 IQ_HSV_hue_inter(u32 param_1, int param_2, u32 param_3, u32 param_4, u32 param_5, u32 param_6, u32 param_7);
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
    int cnt;

    if ((tag > DBG_VERSION_START && tag < DBG_VERSION_END) ||
        (tag > DBG_IQ_INIT_START && tag < DBG_IQ_INIT_END) ||
        (tag > DBG_IQ_DECOMP_START && tag < DBG_IQ_DECOMP_END) ||
        (tag > DBG_IQ_GAMA_16to12_START && tag < DBG_IQ_GAMA_16to12_END) ||
        (tag > DBG_IQ_DOBC_START && tag < DBG_IQ_DOBC_END) ||
        (tag > DBG_IQ_R2Y_START && tag < DBG_IQ_R2Y_END) ||
        (tag > DBG_IQ_COLORTRANS_START && tag < DBG_IQ_COLORTRANS_END) ||
        (tag > DBG_IQ_ITP_START && tag < DBG_IQ_ITP_END))
        cnt = 1;
    else if ((tag > DBG_IQ_LSC_START && tag < DBG_IQ_LSC_END) ||
             (tag > DBG_IQ_ALSC_START && tag < DBG_IQ_ALSC_END))
        cnt = 3;
    else if ((tag > DBG_IQ_DARK_SHADING_START && tag < DBG_IQ_DARK_SHADING_END) ||
             (tag > DBG_IQ_YC_CT_START && tag < DBG_IQ_YC_CT_END))
        cnt = 1;
    else
        cnt = 16;
    return cnt;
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
    MS_S32 out;
    MS_U32 out2;
    MS_S32 yinR2;
    MS_S32 yinL2;

    yinR2 = (yinR > 0x1000) ? (MS_S32)(yinR - 0x2000) : (MS_S32)yinR;
    yinL2 = (yinL > 0x1000) ? (MS_S32)(yinL - 0x2000) : (MS_S32)yinL;
    if (doInter != 1 || yinR == yinL || xin > xinR) {
        out2 = yinR;
    } else if (xin < xinL) {
        out2 = yinL;
    } else {
        out = (MS_S32)((xin - xinL) * (yinR2 - yinL2)) / (MS_S32)(xinR - xinL) + yinL2;
        if (out < 0)
            out = out + 0x2000;
        out2 = out;
    }
    return out2;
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
            CcmOut2[i] = CcmOut2[i] + 0x2000;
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
            if (i == 0)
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
            CMNew3[i] = CMNew3[i] + 8192;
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
    MSTAR_IQ *iq = &handle->iq;
    API20_IQ_CFG *iq_api = &handle->iq_api20;
    IQ_AAA_INFO *iq3a = &handle->iq_info3a;
    MS_U32 indL = (isoind == 0) ? 0 : isoind - 1;
    MS_U32 cctL = (cctind > iq3a->cct_newLow) ? cctind - 1 : iq3a->cct_newLow;
    MS_U32 cctR2 = iq3a->cct_indm[cctind];
    MS_U32 cctL2 = iq3a->cct_indm[cctL];
    MS_U8 sat_R = iq_api->IQ_CCM_CCMSat[isoind];
    MS_U8 sat_L = iq_api->IQ_CCM_CCMSat[indL];
    MS_U8 sat_inter = sat_R;
    MS_U32 gain_R = iq3a->GainTbl[isoind];
    MS_U32 gain_L = iq3a->GainTbl[indL];
    MS_U32 gain = iq3a->iq_step_now;
    int i;
    MS_U16 UCM[9] = { 1024, 0, 0, 0, 1024, 0, 0, 0, 1024 };
    IQ_CCM_CFG CCML;
    IQ_CCM_CFG CCMR;

    if (mode == IQ_OP_API20) {
        if (isoind != indL) {
            sat_inter = sat_R - (gain_R - gain) * (sat_R - sat_L) / (gain_R - gain_L);
            if (sat_inter > 100)
                sat_inter = 100;
        }
        CCML = iq_api->IQ_CCM[cctL];
        CCMR = iq_api->IQ_CCM[cctind];
        if (sat_inter != 100) {
            if (sat_inter == 0) {
                for (i = 0; i < 9; i++) {
                    IQ_U16(CCML, CCM, DBG_IQ_CCM_COEFF)[i] = UCM[i];
                    IQ_U16(CCMR, CCM, DBG_IQ_CCM_COEFF)[i] = UCM[i];
                }
            } else {
                for (i = 0; i < 9; i++) {
                    IQ_U16(CCML, CCM, DBG_IQ_CCM_COEFF)[i] =
                        IQ_CCM_inter(0, 1, sat_inter, 0, 100, UCM[i],
                                     IQ_U16(iq_api->IQ_CCM[cctL], CCM, DBG_IQ_CCM_COEFF)[i]);
                    IQ_U16(CCMR, CCM, DBG_IQ_CCM_COEFF)[i] =
                        IQ_CCM_inter(0, 1, sat_inter, 0, 100, UCM[i],
                                     IQ_U16(iq_api->IQ_CCM[cctind], CCM, DBG_IQ_CCM_COEFF)[i]);
                }
            }
        }
        pInter->ccmL = CCML;
        pInter->ccmR = CCMR;
    } else {
        pInter->ccmL = iq->IQ_CCM[cctL2];
        pInter->ccmR = iq->IQ_CCM[cctR2];
        IQ_U16(pInter->ccmL, CCM, DBG_IQ_CCM_SAT_GAIN)[0] = IQ_U16(iq->IQ_CCM[indL], CCM, DBG_IQ_CCM_SAT_GAIN)[0];
        IQ_U16(pInter->ccmR, CCM, DBG_IQ_CCM_SAT_GAIN)[0] = IQ_U16(iq->IQ_CCM[isoind], CCM, DBG_IQ_CCM_SAT_GAIN)[0];
    }
    pInter->CctArr[0] = iq3a->cct_thr[cctL];
    pInter->CctArr[1] = iq3a->cct_smo;
    pInter->CctArr[2] = iq3a->cct_thr[cctind];
    pInter->GainArr[0] = gain_L;
    pInter->GainArr[1] = gain;
    pInter->GainArr[2] = gain_R;
    pInter->isoind = isoind;
    pInter->cctind = cctind;
    pInter->cctindNew = cctR2;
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
    MSTAR_IQ_SUB *iq_sub = &handle->iq_sub;
    INTERPA_CCM_t Inter;
    MS_U16 sat_tmp[3] = { 256, 256, 256 };
    int i;
    MS_U8 u8ColorToneRatio[3];

    if (mode == IQ_OP_STOP)
        return -1;
    if (mode == IQ_OP_TUN) {
        IQ_PARSE_CCM(handle, mode);
        IQ_CHECK_ITP(CCM)
    }
    IQ_INTERPA_CCM(handle, &Inter, isoind, cctind, mode);
    IQ_DOINTER_CCM(handle, &Inter, IQ_ITP(handle, CCM), &iq_sub->IQ_CCM, handle->IqDbgBuf);
    IQ_DoEffect(handle, ENU_CCM);
    sat_tmp[0] = (sat_tmp[0] * IQ_U16(iq_sub->IQ_CCM, CCM, DBG_IQ_CCM_SAT_GAIN)[0]) >> 8;
    sat_tmp[1] = (sat_tmp[1] * IQ_U16(iq_sub->IQ_CCM, CCM, DBG_IQ_CCM_SAT_GAIN)[0]) >> 8;
    sat_tmp[2] = (sat_tmp[2] * IQ_U16(iq_sub->IQ_CCM, CCM, DBG_IQ_CCM_SAT_GAIN)[0]) >> 8;
    for (i = 0; i < 3; i++) {
        u8ColorToneRatio[i] = IQ_TEMP_RATIO(handle, u8ColorToneRatio[i], 50);
        sat_tmp[i] = sat_tmp[i] * u8ColorToneRatio[i] / 50;
    }
    IQ_CCM_SaturctionCalc(&iq_sub->IQ_CCM, sat_tmp, 0);
    IspRegSetCCM(handle, &iq_sub->IQ_CCM);
    return 0;
}

u32 IQ_HSV_hue_inter(u32 param_1, int param_2, u32 param_3, u32 param_4, u32 param_5, u32 param_6, u32 param_7)
{
    int s32Val;
    u32 u32Val;
    u32 u32Val2;

    u32Val2 = param_7;
    if (param_7 > 0x80)
    {
        u32Val2 = 0x80 - param_7;
    }
    u32Val = param_6;
    if (param_6 > 0x80)
    {
        u32Val = 0x80 - param_6;
    }
    if ((((param_2 == 1) && (param_7 != param_6)) && (param_3 <= param_5)) &&
        (param_7 = param_6, param_4 <= param_3))
    {
        s32Val = (((param_3 - param_4) * (u32Val2 - u32Val)) / (param_5 - param_4));
        param_7 = s32Val + u32Val;
        if ((int)param_7 < 0)
        {
            param_7 = -param_7 | 0x80;
        }
    }
    return param_7;
}

static MS_U8 IQ_HSV_HueToReg(MI_S16 s16Hue)
{
    int s32Hue = IQ_CLIP(s16Hue, -64, 64);

    return (s32Hue < 0) ? (-s32Hue) | 0x80 : s32Hue;
}

static MS_U8 IQ_HSV_SatToReg(MS_U32 u32GlobalSat, MI_U16 u16Sat)
{
    return IQ_MIN((int)(u32GlobalSat * u16Sat) >> 6, 255);
}

int IQ_INTERPA_HSV(iq_handle_t *handle, INTERPA_HSV_t *pInter, MS_U8 isoind, MS_U8 cctind, MS_U8 mode)
{
    MSTAR_IQ *iq = &handle->iq;
    API20_IQ_CFG *iq_api = &handle->iq_api20;
    IQ_AAA_INFO *iq3a = &handle->iq_info3a;
    MI_ISP_IQ_HsvType_t *pHsv = &handle->IQAPI20.HSV;
    MI_ISP_IQ_HsvParam_t *pPara;
    MS_U32 indL = (isoind == 0) ? 0 : isoind - 1;
    MS_U32 cctL = (cctind > iq3a->cct_newLow) ? cctind - 1 : iq3a->cct_newLow;
    MS_U32 gain_R = iq3a->GainTbl[isoind];
    MS_U32 gain_L = iq3a->GainTbl[indL];
    MS_U32 gain = iq3a->iq_step_now;
    MS_U32 u32GlobalSat, u32CcmSat, u32CcmSatL;
    MS_U8 *pUnitL, *pUnitR, *pHsvL, *pHsvR, *pOutL, *pOutR;
    int i, j;

    if (pHsv->bEnable == E_SS_IQ_TRUE) {
        u32CcmSat = iq_api->IQ_CCM_CCMSat[isoind];
        u32CcmSatL = iq_api->IQ_CCM_CCMSat[indL];
        u32GlobalSat = (pHsv->enOpType == E_SS_IQ_OP_TYP_AUTO) ? pHsv->stAuto.stParaAPI[isoind].u8GlobalSat : pHsv->stManual.stParaAPI.u8GlobalSat;
        for (i = 0; i < MI_ISP_AUTO_NUM; i++) {
            pPara = (pHsv->enOpType == E_SS_IQ_OP_TYP_AUTO) ? &pHsv->stAuto.stParaAPI[i] : &pHsv->stManual.stParaAPI;
            for (j = 0; j < 24; j++) {
                iq_api->IQ_HSV[i].data[1 + j] = IQ_HSV_HueToReg(pPara->s16HueLut[j]);
                iq_api->IQ_HSV[i].data[25 + j] = IQ_HSV_SatToReg(u32GlobalSat, pPara->u16SatLut[j]);
                iq_api->IQ_HSV_UnitCCM[i].data[1 + j] = IQ_HSV_HueToReg(pPara->s16HueLut_ForUnitCCM[j]);
                iq_api->IQ_HSV_UnitCCM[i].data[25 + j] = IQ_HSV_SatToReg(u32GlobalSat, pPara->u16SatLut_ForUnitCCM[j]);
            }
        }
        if (isoind != indL) {
            u32CcmSat = (u32CcmSat - (gain_R - gain) * (u32CcmSat - u32CcmSatL) / (gain_R - gain_L)) & 0xFF;
            u32CcmSat = IQ_MIN(u32CcmSat, 100);
        }
        pUnitL = iq_api->IQ_HSV_UnitCCM[cctL].data;
        pUnitR = iq_api->IQ_HSV_UnitCCM[cctind].data;
        pHsvL = iq_api->IQ_HSV[cctL].data;
        pHsvR = iq_api->IQ_HSV[cctind].data;
        pOutL = pInter->paraL.data;
        pOutR = pInter->paraR.data;
        for (j = 1; j < 25; j++) {
            if (u32CcmSat == 100) {
                pOutL[j] = pHsvL[j];
                pOutL[j + 24] = pHsvL[j + 24];
                pOutR[j] = pHsvR[j];
                pOutR[j + 24] = pHsvR[j + 24];
            } else if (u32CcmSat == 0) {
                pOutL[j] = pUnitL[j];
                pOutL[j + 24] = pUnitL[j + 24];
                pOutR[j] = pUnitR[j];
                pOutR[j + 24] = pUnitR[j + 24];
            } else {
                pOutR[j] = IQ_HSV_hue_inter(0, 1, u32CcmSat, 0, 100, pUnitR[j], pHsvR[j]);
                pOutL[j] = IQ_HSV_hue_inter(0, 1, u32CcmSat, 0, 100, pUnitL[j], pHsvL[j]);
                pOutR[j + 24] = IQ_para_inter(0, 1, u32CcmSat, 0, 100, pUnitR[j + 24], pHsvR[j + 24]);
                pOutL[j + 24] = IQ_para_inter(0, 1, u32CcmSat, 0, 100, pUnitL[j + 24], pHsvL[j + 24]);
            }
        }
        pInter->paraL.data[0] = iq_api->IQ_HSV[cctind].data[0];
        pInter->paraR.data[0] = iq_api->IQ_HSV[cctL].data[0];
    } else {
        CamOsMemcpy(&pInter->paraL, &iq->IQ_HSV[iq3a->cct_indm[cctL]], sizeof(IQ_HSV_CFG));
        CamOsMemcpy(&pInter->paraR, &iq->IQ_HSV[iq3a->cct_indm[cctind]], sizeof(IQ_HSV_CFG));
    }
    pInter->CctArr[0] = iq3a->cct_thr[cctL];
    pInter->CctArr[1] = iq3a->cct_smo;
    pInter->CctArr[2] = iq3a->cct_thr[cctind];
    pInter->GainArr[0] = gain_L;
    pInter->GainArr[1] = gain;
    pInter->GainArr[2] = gain_R;
    pInter->isoind = isoind;
    return 0;
}

int IQ_DOINTER_HSV(iq_handle_t *handle, INTERPA_HSV_t *pInter, MS_U8 *doInter, IQ_HSV_CFG *para, ISP_CFG_BUF_HANDLE iq_dbg)
{
    iq_cfg_info info;
    int ItemS = DBG_IQ_HSV_START + 1;
    int type;
    int j;
    int k;
    MS_U32 offset;
    MS_U32 gL = pInter->CctArr[0];
    MS_U32 g = pInter->CctArr[1];
    MS_U32 gR = pInter->CctArr[2];

    for (k = 0; k < IQ_NUM(HSV); k++) {
        cfg_getcfg_info_byenum(iq_dbg, ItemS + k, NULL, &info);
        for (j = 0; j < info.col; j++) {
            type = IQ_PARAMETER_TYPE(info.type);
            offset = type * j + iq_HSV_offset[k];
            if (type == 2)
                *(MS_U16 *)(para->data + offset) =
                    IQ_para_inter(0, handle->doIPInterp[ItemS + k], g, gL, gR,
                                  *(MS_U16 *)(pInter->paraL.data + offset), *(MS_U16 *)(pInter->paraR.data + offset));
            else if (k == IQ_IDX(HSV, DBG_IQ_HSV_HUE_LUT))
                para->data[offset] = IQ_HSV_hue_inter(0, handle->doIPInterp[ItemS + k], g, gL, gR,
                                                      pInter->paraL.data[offset], pInter->paraR.data[offset]);
            else
                para->data[offset] = IQ_para_inter(0, handle->doIPInterp[ItemS + k], g, gL, gR,
                                                   pInter->paraL.data[offset], pInter->paraR.data[offset]);
        }
    }
    return 0;
}

int IQ_HSV_Update_Iqsub_ByIso(iq_handle_t *handle, INTERPA_HSV_t *pInter, MS_U8 isoind, MS_U8 cctind)
{
    MS_U8 stMSU8;
    MS_U32 xin;
    MS_U32 stMSU32;
    u32 u32Val;
    MS_U32 xinL;
    MS_U32 xin_00;
    MS_U32 xinR;
    MS_U32 xinL_00;
    MS_U32 xin_01;
    MS_U32 xinR_00;
    MS_U32 stMSU322;
    MS_U32 yinL;
    u32 u32Val2;
    MS_U8 *pVal;
    MS_U32 stMSU323;
    u32 u32Val3;
    int s32Val;
    MS_U32 stMSU324;
    u32 u32Val4;
    MS_U32 stMSU325;
    MS_U32 stMSU326;
    MS_U32 yinR;
    MI_ISP_IQ_HsvManualAttr_t *pVal2;
    MI_ISP_IQ_HsvParam_t *pVal3;
    MI_ISP_IQ_HsvParam_t *pVal4;
    MI_ISP_IQ_HsvByIsoParam_t *pVal5;
    MI_ISP_IQ_HsvByIsoParam_t *pVal6;
    MS_U8 *pVal7;
    MS_U32 stMSU327;
    MS_U32 stMSU328;

    u32Val3 = (u32)cctind;
    u32Val2 = (u32)isoind;
    if (u32Val2 == 0)
    {
        s32Val = 0;
    }
    else
    {
        s32Val = u32Val2 - 1;
    }
    u32Val4 = (handle->iq_info3a).cct_newLow;
    if (u32Val4 < u32Val3)
    {
        u32Val4 = u32Val3 - 1;
    }
    if ((handle->IQAPI20).HSV.bEnable == E_SS_IQ_TRUE)
    {
        xinL = pInter->GainArr[0];
        xin_00 = pInter->GainArr[1];
        xinR = pInter->GainArr[2];
        xinL_00 = pInter->CctArr[0];
        xin_01 = pInter->CctArr[1];
        xinR_00 = pInter->CctArr[2];
        xin = IQ_para_inter(0, 1, xin_00, xinL, xinR, (u32)(handle->iq_api20).IQ_CCM_CCMSat[s32Val],
                            (u32)(handle->iq_api20).IQ_CCM_CCMSat[u32Val2]);
        if ((handle->IQAPI20).HSV.enOpType == E_SS_IQ_OP_TYP_AUTO)
        {
            stMSU327 = IQ_para_inter(0, 1, xin_00, xinL, xinR,
                                     (u32)(handle->IQAPI20).HSV.stAuto.stParaAPI[s32Val].u8GlobalSat,
                                     (u32)(handle->IQAPI20).HSV.stAuto.stParaAPI[u32Val2].u8GlobalSat);
        }
        else
        {
            stMSU327 = (MS_U32)(handle->IQAPI20).HSV.stManual.stParaAPI.u8GlobalSat;
        }
        pVal6 = (handle->IQAPI20).HSV_BY_ISO.stParaAPI + s32Val;
        pVal2 = &(handle->IQAPI20).HSV.stManual;
        pVal5 = (handle->IQAPI20).HSV_BY_ISO.stParaAPI + u32Val2;
        pVal3 = (handle->IQAPI20).HSV.stAuto.stParaAPI + u32Val3;
        pVal4 = (handle->IQAPI20).HSV.stAuto.stParaAPI + u32Val4;
        pVal7 = (handle->iq_sub).IQ_HSV.data + 1;
        do
        {
            if ((handle->IQAPI20).HSV.enOpType == E_SS_IQ_OP_TYP_AUTO)
            {
                stMSU322 = (MS_U32)pVal6->s16HueLut[0];
                if ((int)stMSU322 < -0x40)
                {
                    stMSU322 = 0xffffffc0;
                }
                else if (0x3f < (int)stMSU322)
                {
                    stMSU322 = 0x40;
                }
                stMSU325 = (MS_U32)pVal4->s16HueLut[0];
                if ((int)stMSU325 < -0x40)
                {
                    stMSU325 = 0xffffffc0;
                }
                else if (0x3f < (int)stMSU325)
                {
                    stMSU325 = 0x40;
                }
                stMSU323 = (MS_U32)pVal4->s16HueLut_ForUnitCCM[0];
                if ((int)stMSU323 < -0x40)
                {
                    stMSU323 = 0xffffffc0;
                }
                else if (0x3f < (int)stMSU323)
                {
                    stMSU323 = 0x40;
                }
                stMSU32 = (MS_U32)pVal5->s16HueLut[0];
                if ((int)stMSU32 < -0x40)
                {
                    stMSU32 = 0xffffffc0;
                }
                else if (0x3f < (int)stMSU32)
                {
                    stMSU32 = 0x40;
                }
                stMSU326 = (MS_U32)pVal3->s16HueLut[0];
                if ((int)stMSU326 < -0x40)
                {
                    stMSU326 = 0xffffffc0;
                }
                else if (0x3f < (int)stMSU326)
                {
                    stMSU326 = 0x40;
                }
                stMSU324 = (MS_U32)pVal3->s16HueLut_ForUnitCCM[0];
                if ((int)stMSU324 < -0x40)
                {
                    stMSU324 = 0xffffffc0;
                }
                else if (0x3f < (int)stMSU324)
                {
                    stMSU324 = 0x40;
                }
                stMSU32 = IQ_para_inter(0, 1, xin_00, xinL, xinR, stMSU322, stMSU32);
                stMSU328 = IQ_para_inter(0, 1, xin_01, xinL_00, xinR_00, stMSU325, stMSU326);
                stMSU322 = IQ_para_inter(0, 1, xin_01, xinL_00, xinR_00, stMSU323, stMSU324);
                stMSU323 = (MS_U32)pVal4->u16SatLut[0];
                stMSU326 = (MS_U32)pVal4->u16SatLut_ForUnitCCM[0];
                if (stMSU323 > 0xfe)
                {
                    stMSU323 = 0xff;
                }
                stMSU324 = (MS_U32)pVal3->u16SatLut[0];
                if (stMSU326 > 0xfe)
                {
                    stMSU326 = 0xff;
                }
                if (stMSU324 > 0xfe)
                {
                    stMSU324 = 0xff;
                }
                yinR = (MS_U32)pVal3->u16SatLut_ForUnitCCM[0];
                stMSU325 = (MS_U32)pVal5->u16SatLut[0];
                if (yinR > 0xfe)
                {
                    yinR = 0xff;
                }
                if (stMSU325 > 0xfe)
                {
                    stMSU325 = 0xff;
                }
                yinL = (MS_U32)pVal6->u16SatLut[0];
                if (yinL > 0xfe)
                {
                    yinL = 0xff;
                }
                stMSU325 = IQ_para_inter(0, 1, xin_00, xinL, xinR, yinL, stMSU325);
                stMSU323 = IQ_para_inter(0, 1, xin_01, xinL_00, xinR_00, stMSU323, stMSU324);
                stMSU326 = IQ_para_inter(0, 1, xin_01, xinL_00, xinR_00, stMSU326, yinR);
            }
            else
            {
                stMSU328 = (MS_U32)(pVal2->stParaAPI).s16HueLut[0];
                if ((int)stMSU328 < -0x40)
                {
                    stMSU328 = 0xffffffc0;
                }
                else if (0x3f < (int)stMSU328)
                {
                    stMSU328 = 0x40;
                }
                stMSU322 = (MS_U32)(pVal2->stParaAPI).s16HueLut_ForUnitCCM[0];
                if ((int)stMSU322 < -0x40)
                {
                    stMSU322 = 0xffffffc0;
                }
                else if (0x3f < (int)stMSU322)
                {
                    stMSU322 = 0x40;
                }
                stMSU323 = (MS_U32)(pVal2->stParaAPI).u16SatLut[0];
                stMSU325 = 0x40;
                stMSU326 = (MS_U32)(pVal2->stParaAPI).u16SatLut_ForUnitCCM[0];
                stMSU32 = 0;
                if (stMSU323 > 0xfe)
                {
                    stMSU323 = 0xff;
                }
                if (stMSU326 > 0xfe)
                {
                    stMSU326 = 0xff;
                }
            }
            u32Val3 = stMSU322 + stMSU32;
            u32Val4 = stMSU32 + stMSU328;
            u32Val2 = u32Val3;
            if (0x3f < (int)u32Val3)
            {
                u32Val2 = 0x40;
            }
            pVal2 = (MI_ISP_IQ_HsvManualAttr_t *)((pVal2->stParaAPI).s16HueLut + 1);
            if ((int)u32Val2 < -0x40)
            {
                u32Val2 = 0xffffffc0;
            }
            u32Val = u32Val4;
            if (0x3f < (int)u32Val4)
            {
                u32Val = 0x40;
            }
            if ((int)u32Val < -0x40)
            {
                u32Val = 0xffffffc0;
            }
            if ((int)u32Val3 < 0)
            {
                u32Val2 = -u32Val2 | 0x80;
            }
            if ((int)u32Val4 < 0)
            {
                u32Val = -u32Val | 0x80;
            }
            stMSU8 = IQ_HSV_hue_inter(0, 1, xin, 0, 100, u32Val2, u32Val);
            stMSU322 = stMSU327 * stMSU323 * stMSU325 >> 12;
            stMSU32 = stMSU327 * stMSU326 * stMSU325 >> 12;
            if (stMSU322 > 0xfe)
            {
                stMSU322 = 0xff;
            }
            if (stMSU32 > 0xfe)
            {
                stMSU32 = 0xff;
            }
            stMSU322 = IQ_para_inter(0, 1, xin, 0, 100, stMSU32, stMSU322);
            pVal = pVal7 + 1;
            *pVal7 = stMSU8;
            pVal7[0x18] = (MS_U8)stMSU322;
            pVal6 = (MI_ISP_IQ_HsvByIsoParam_t *)(pVal6->s16HueLut + 1);
            pVal4 = (MI_ISP_IQ_HsvParam_t *)(pVal4->s16HueLut + 1);
            pVal5 = (MI_ISP_IQ_HsvByIsoParam_t *)(pVal5->s16HueLut + 1);
            pVal3 = (MI_ISP_IQ_HsvParam_t *)(pVal3->s16HueLut + 1);
            pVal7 = pVal;
        } while (pVal != (handle->iq_sub).IQ_HSV.data + 0x19);
    }
    return 0;
}

int IQ_SET_HSV(iq_handle_t *handle, MS_U8 isoind, MS_U8 cctind, MS_U8 mode)
{
    MSTAR_IQ_SUB *iq_sub = &handle->iq_sub;
    INTERPA_HSV_t Inter;
    int i;

    if (mode == IQ_OP_STOP)
        return -1;
    if (mode == IQ_OP_TUN) {
        for (i = 0; i < IQ_NUM(HSV); i++)
            IQ_Get_cfgdata(handle->IqDbgBuf, DBG_IQ_HSV_START + 1 + i, handle->pCfgdata,
                           handle->iq.IQ_HSV[0].data + iq_HSV_offset[i], sizeof(IQ_HSV_CFG));
        IQ_CHECK_ITP(HSV)
    }
    IQ_INTERPA_HSV(handle, &Inter, isoind, cctind, mode);
    IQ_DOINTER_HSV(handle, &Inter, IQ_ITP(handle, HSV), &iq_sub->IQ_HSV, handle->IqDbgBuf);
    IQ_HSV_Update_Iqsub_ByIso(handle, &Inter, isoind, cctind);
    IspRegSetHSV(handle, &iq_sub->IQ_HSV);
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
    MS_U8 *pVal;
    u8 u8Val;
    u8 u8Val2;
    u16 u16Val;
    u16 u16Val2;
    MS_U32 stMSU32;
    MS_U32 stMSU322;
    u16 u16Val3;
    IQNoiseEst_t *pVal2;
    u32 u32Val;
    u16 u16Val4;
    int s32Val;
    u32 u32Val2;
    MS_U32 *pVal3;
    MS_U8 *pVal4;

    MS_U8(*paMVar16)
    [12];
    int iVar17;
    MS_U8(*paMVar18)
    [12];
    u32 uVar19;
    u32 uVar20;
    u32 uVar21;
    u32 uVar22;
    u32 local_58;
    u32 local_54;

    if (isoind == 0)
    {
        iVar17 = 0;
    }
    else
    {
        iVar17 = isoind + -1;
    }
    if (id == 0)
    {
        pVal2 = handle->IqInput->pNE0;
        u8Val = (handle->iq_sub).IQ_NR3D.data[0x288];
        local_54 = (u32) * (u16 *)((handle->iq_sub).IQ_NR3D.data + 0x286);
        uVar19 = (u32) * (u16 *)((handle->iq_sub).IQ_NR3D.data + 0x289);
        local_58 = (u32)(handle->iq_sub).IQ_NR3D.data[0x285];
        u8Val2 = (handle->iq_sub).IQ_NR3D.data[0x28b];
        u32Val2 = (u32)u8Val2;
        if (pVal2->dummy0 == 0xdb01)
        {
            u16Val3 = pVal2->dummy1;
            local_58 = (u32)(u16Val3 >> 8);
            local_54 = u16Val3 & 0xff;
        }
        pVal4 = (handle->iq_sub).IQ_NR3D.data + 0x73;
        paMVar16 = (handle->ne0).cal_motion_gain + isoind;
        paMVar18 = (handle->ne0).cal_motion_gain + iVar17;
        do
        {
            pVal3 = (handle->iq_info3a).GainTbl;
            stMSU32 = IQ_para_inter(0, 1, (handle->iq_info3a).iq_step_now, pVal3[iVar17], pVal3[isoind],
                                    (u32)paMVar18[0x10][0], (u32)paMVar16[0x10][0]);
            pVal3 = (handle->iq_info3a).GainTbl;
            stMSU322 = IQ_para_inter(0, 1, (handle->iq_info3a).iq_step_now, pVal3[iVar17], pVal3[isoind],
                                     (u32)(*paMVar18)[0], (u32)(*paMVar16)[0]);
            uVar21 = stMSU32 & 0xff;
            s32Val = uVar21 * u32Val2 * local_58;
            u32Val = (u32) * (u16 *)(pVal4 + 0x182) * s32Val;
            u16Val3 = (u16)(u32Val >> 0x11);
            if (0x3ffe < u32Val >> 0x11)
            {
                u16Val3 = 0x3fff;
            }
            *(u16 *)(pVal4 + 0xd2) = u16Val3;
            u32Val = (u32) * (u16 *)(pVal4 + 0x1b2) * s32Val;
            uVar22 = (u32) * (u16 *)(pVal4 + 0x19a) * uVar21 * local_58 >> 11;
            uVar20 = stMSU322 & 0xff;
            if (uVar22 > 0x3ffe)
            {
                uVar22 = 0x3fff;
            }
            *(s16 *)(pVal4 + 0xea) = (s16)uVar22;
            u16Val3 = (u16)(u32Val >> 0x11);
            if (0x3ffe < u32Val >> 0x11)
            {
                u16Val3 = 0x3fff;
            }
            *(u16 *)(pVal4 + 0x102) = u16Val3;
            s32Val = uVar21 * (int)(s16)(u16)u8Val * (int)(s16)(u16)u8Val2;
            u32Val = s32Val * (u32) * (u16 *)(pVal4 + 0x182);
            u16Val3 = (u16)(u32Val >> 0x11);
            if (0x3ffe < u32Val >> 0x11)
            {
                u16Val3 = 0x3fff;
            }
            pVal = pVal4 + 2;
            *(u16 *)pVal = u16Val3;
            u16Val3 = *(u16 *)(pVal4 + 0x1ca);
            u32Val = (u32) * (u16 *)(pVal4 + 0x1b2) * s32Val;
            uVar21 = u8Val * uVar21 * (u32) * (u16 *)(pVal4 + 0x19a) >> 11;
            s32Val = uVar20 * u32Val2 * local_54;
            if (uVar21 > 0x3ffe)
            {
                uVar21 = 0x3fff;
            }
            u16Val4 = (u16)(u32Val >> 0x11);
            *(s16 *)(pVal4 + 0x1a) = (s16)uVar21;
            if (0x3ffe < u32Val >> 0x11)
            {
                u16Val4 = 0x3fff;
            }
            *(u16 *)(pVal4 + 0x32) = u16Val4;
            u32Val = s32Val * (u32)u16Val3 >> 0x11;
            if (u32Val < 0x1001)
            {
                if (u32Val == 0)
                {
                    u32Val = 1;
                }
                u16Val2 = ((0x1000) / (u32Val));
            }
            else
            {
                u16Val2 = 1;
            }
            u16Val4 = *(u16 *)(pVal4 + 0x1e2);
            *(u16 *)(pVal4 + 0x11a) = u16Val2;
            u32Val = (u32)u16Val4 * uVar20 * local_54 >> 11;
            if (u32Val < 0x1001)
            {
                if (u32Val == 0)
                {
                    u32Val = 1;
                }
                u16Val2 = ((0x1000) / (u32Val));
            }
            else
            {
                u16Val2 = 1;
            }
            u16Val = *(u16 *)(pVal4 + 0x1fa);
            *(u16 *)(pVal4 + 0x132) = u16Val2;
            u32Val = s32Val * (u32)u16Val >> 0x11;
            if (u32Val < 0x1001)
            {
                if (u32Val == 0)
                {
                    u32Val = 1;
                }
                u16Val2 = ((0x1000) / (u32Val));
            }
            else
            {
                u16Val2 = 1;
            }
            *(u16 *)(pVal4 + 0x14a) = u16Val2;
            s32Val = uVar20 * uVar19 * u32Val2;
            u32Val = (u32)u16Val3 * s32Val >> 0x11;
            if (u32Val < 0x1001)
            {
                if (u32Val == 0)
                {
                    u32Val = 1;
                }
                u16Val2 = ((0x1000) / (u32Val));
            }
            else
            {
                u16Val2 = 1;
            }
            *(u16 *)(pVal4 + 0x4a) = u16Val2;
            u32Val = (u32)u16Val4 * uVar20 * uVar19 >> 11;
            if (u32Val < 0x1001)
            {
                if (u32Val == 0)
                {
                    u32Val = 1;
                }
                u16Val2 = ((0x1000) / (u32Val));
            }
            else
            {
                u16Val2 = 1;
            }
            *(u16 *)(pVal4 + 0x62) = u16Val2;
            u32Val = (u32)u16Val * s32Val >> 0x11;
            if (u32Val < 0x1001)
            {
                if (u32Val == 0)
                {
                    u32Val = 1;
                }
                u16Val2 = ((0x1000) / (u32Val));
            }
            else
            {
                u16Val2 = 1;
            }
            *(u16 *)(pVal4 + 0x7a) = u16Val2;
            pVal4 = pVal;
            paMVar16 = (MS_U8(*)[12])(*paMVar16 + 1);
            paMVar18 = (MS_U8(*)[12])(*paMVar18 + 1);
        } while (pVal != (handle->iq_sub).IQ_NR3D.data + 0x8b);
    }
    return;
}

int IQ_Patch_NR3D(iq_handle_t *handle)
{
    static const MS_U8 au8NodeHdr[11] = { 2, 2, 2, 3, 3, 4, 5, 5, 5, 5, 5 };
    static const MS_U8 au8NodeLinear[11] = { 4, 3, 3, 3, 4, 4, 4, 4, 4, 5, 5 };
    const MS_U8 *pNode;
    MS_U8 isoind = handle->iq_info3a.iq_ind_now;
    MS_U8 u8NR3DRatio[2];
    IQ_NR3D_CFG *pNR3D = &handle->iq_sub.IQ_NR3D;
    int i;

    if (handle->NR3D_CALI_NE_LOADED == IQ_OFF) {
        pNode = (handle->IqInput->nMode == IQ_MODE_HDR) ? au8NodeHdr : au8NodeLinear;
        for (i = 0; i < 11; i++)
            pNR3D->data[469 + i] = pNode[i];
    }
    for (i = 0; i < 2; i++)
        u8NR3DRatio[i] = IQ_TEMP_RATIO(handle, u8NR3DRatio[i], 50);
    pNR3D->data[645] = IQ_MIN(pNR3D->data[645] * u8NR3DRatio[0] / 50, 255);
    *(MS_U16 *)&pNR3D->data[646] = IQ_MIN(*(MS_U16 *)&pNR3D->data[646] * u8NR3DRatio[1] / 50, 10230);
    if (handle->NR3D_CALI_NE_ENABLE != IQ_OFF)
        IQ_Patch_NR3D_calc_motion_th_gain(handle, 0, isoind);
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
    u16 u16Val;
    u16 u16Val2;
    MS_U32 stMSU32;
    int s32Val;
    u32 u32Val;
    u16 u16Val3;
    int s32Val2;
    u16 u16Val4;
    u32 u32Val2;

    u16Val2 = 0;
    stMSU32 = IQ_DOINTER_TEMP(handle, (int)(handle->IQAPI20).TEMP.stAuto.stParaAPI[handle->ChipTemp_ind_L].s16ObcOffset,
                              (int)(handle->IQAPI20).TEMP.stAuto.stParaAPI[handle->ChipTemp_ind_now].s16ObcOffset,
                              (int)(handle->IQAPI20).TEMP.stManual.stParaAPI.s16ObcOffset, 0);
    s32Val2 = (int)(s16)stMSU32;
    s32Val = (int)(s16)stMSU32 + (u32) * (u16 *)((handle->iq_sub).IQ_DOBC.data + 3);
    if (s32Val > -1)
    {
        if (s32Val > 0xfffe)
        {
            s32Val = 0xffff;
        }
        u16Val2 = (u16)s32Val;
    }
    u16Val4 = *(u16 *)((handle->iq_sub).IQ_DOBC.data + 5);
    *(u16 *)((handle->iq_sub).IQ_DOBC.data + 3) = u16Val2;
    s32Val = (u32)u16Val4 + s32Val2;
    if (s32Val < 0)
    {
        u16Val2 = 0;
    }
    else
    {
        if (s32Val > 0xfffe)
        {
            s32Val = 0xffff;
        }
        u16Val2 = (u16)s32Val;
    }
    *(u16 *)((handle->iq_sub).IQ_DOBC.data + 5) = u16Val2;
    s32Val = (u32) * (u16 *)((handle->iq_sub).IQ_DOBC.data + 7) + s32Val2;
    if (s32Val < 0)
    {
        u16Val2 = 0;
    }
    else
    {
        if (s32Val > 0xfffe)
        {
            s32Val = 0xffff;
        }
        u16Val2 = (u16)s32Val;
    }
    u16Val4 = *(u16 *)((handle->iq_sub).IQ_DOBC.data + 9);
    *(u16 *)((handle->iq_sub).IQ_DOBC.data + 7) = u16Val2;
    s32Val2 = (u32)u16Val4 + s32Val2;
    if (s32Val2 < 0)
    {
        u16Val2 = 0;
    }
    else
    {
        if (s32Val2 > 0xfffe)
        {
            s32Val2 = 0xffff;
        }
        u16Val2 = (u16)s32Val2;
    }
    *(u16 *)((handle->iq_sub).IQ_DOBC.data + 9) = u16Val2;
    if ((handle->AWBCalidata).bIsApplied == 0x01)
    {
        stMSU32 = (handle->AWBCalidata).u32GRatio;
        u32Val = (u32) * (u16 *)((handle->iq_sub).IQ_DOBC.data + 11) * (handle->AWBCalidata).u32RRatio;
        u32Val2 = (u32) * (u16 *)((handle->iq_sub).IQ_DOBC.data + 0x11) *
                  (handle->AWBCalidata).u32BRatio;
        if ((handle->AWBCalidata).uBrightnessCaliMode == 0x01)
        {
            u16Val4 = *(u16 *)((handle->iq_sub).IQ_DOBC.data + 13);
            u16Val = *(u16 *)((handle->iq_sub).IQ_DOBC.data + 15);
            *(s16 *)((handle->iq_sub).IQ_DOBC.data + 11) = (s16)(u32Val >> 10);
            *(s16 *)((handle->iq_sub).IQ_DOBC.data + 0x11) = (s16)(u32Val2 >> 10);
            *(s16 *)((handle->iq_sub).IQ_DOBC.data + 13) = (s16)(stMSU32 * u16Val4 >> 10);
            *(s16 *)((handle->iq_sub).IQ_DOBC.data + 15) = (s16)(stMSU32 * u16Val >> 10);
        }
        else
        {
            u16Val2 = ((u32Val) / (stMSU32));
            *(u16 *)((handle->iq_sub).IQ_DOBC.data + 11) = u16Val2;
            u16Val2 = ((u32Val2) / (stMSU32));
            *(u16 *)((handle->iq_sub).IQ_DOBC.data + 0x11) = u16Val2;
        }
        u16Val3 = *(u16 *)((handle->iq_sub).IQ_DOBC.data + 11);
        u16Val4 = *(u16 *)((handle->iq_sub).IQ_DOBC.data + 13);
        u16Val = *(u16 *)((handle->iq_sub).IQ_DOBC.data + 15);
        if (u16Val4 <= u16Val3)
        {
            u16Val3 = u16Val4;
        }
        if (u16Val3 > 0x3ff)
        {
            u16Val3 = 0x400;
        }
        if (u16Val <= u16Val3)
        {
            u16Val3 = u16Val;
        }
        u16Val4 = *(u16 *)((handle->iq_sub).IQ_DOBC.data + 0x11);
        if (u16Val3 <= u16Val4)
        {
            u16Val4 = u16Val3;
        }
        if (u16Val4 != 0x400)
        {
            s32Val = 7;
            do
            {
                u16Val = iq_DOBC_offset[s32Val];
                s32Val++;
                u16Val2 = (((u32) * (u16 *)((handle->iq_sub).IQ_DOBC.data + u16Val) << 10) / (u16Val4));
                *(u16 *)((handle->iq_sub).IQ_DOBC.data + u16Val) = u16Val2;
            } while (s32Val != 11);
        }
    }
    return 0;
}

int IQ_Patch_OBC_P1(iq_handle_t *handle)
{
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

static void IQ_ALSC_ScaleRatio(MS_U16 *pGain, MS_U16 u16Min, int s32Ratio)
{
    if (s32Ratio > 27)
        *pGain = u16Min + ((s32Ratio - 28) * (*pGain - u16Min) + 64) / 100;
    else
        *pGain = s32Ratio * (u16Min - 1024) / 28 + 1024;
}

static void IQ_ALSC_UpdateRatio(IQ_autoshading_ctrl *ctrl, MS_U16 *pAdjust, MS_U16 *pLast, MS_U8 *pInverse, MS_U16 u16Curr)
{
    if (*pLast != 0xFFFF) {
        if (u16Curr > 1024) {
            if (u16Curr <= *pLast || *pInverse != 1)
                (*pAdjust)--;
            *pInverse = 1;
        } else if (u16Curr == 1024) {
            ctrl->StableCount++;
        } else {
            if (*pLast <= u16Curr || *pInverse != 2)
                (*pAdjust)++;
            *pInverse = 2;
        }
    }
    *pLast = u16Curr;
}

static MS_U16 IQ_ALSC_BlendLimit(MS_U16 u16Limit, MS_U16 u16Min, MS_U16 u16Max, MS_U8 u8Strength)
{
    int s32Limit = IQ_CLIP(u16Limit, u16Min, u16Max);

    return (u8Strength * s32Limit + (100 - u8Strength) * 256) / 100;
}

int IQ_Patch_ALSC(iq_handle_t *handle)
{
    static const char *const apszState[] = {
        "SHADING_CHK", "COMPLEX_PAUSE", "COMPLEX_WATCH", "STABLE_PAUSE",
        "STABLE_WATCH", "NO_IMPROVE_PAUSE", "STATE_ERR", "STATE_TESTING",
    };
    IQ_autoshading_ctrl *ctrl = &handle->ALSC_adj;
    MI_ISP_IQ_AlscCtrlType_t *pCtrl = &handle->IQAPI20.ALSC_CTRL;
    MI_ISP_IQ_AlscAdjType_t *pAdj = &handle->IQAPI20.ALSC_ADJ;
    IQ_AAA_INFO *iq3a = &handle->iq_info3a;
    MS_U16 *pGainR = IQ_U16(handle->iq_sub.IQ_ALSC, ALSC, DBG_IQ_ALSC_R_GAIN_TABLE);
    MS_U16 *pGainG = IQ_U16(handle->iq_sub.IQ_ALSC, ALSC, DBG_IQ_ALSC_G_GAIN_TABLE);
    MS_U16 *pGainB = IQ_U16(handle->iq_sub.IQ_ALSC, ALSC, DBG_IQ_ALSC_B_GAIN_TABLE);
    MS_S32 nBV = handle->IqInput->nBV;
    MS_U32 cct = iq3a->cct_now;
    MS_U32 cctL, cctR;
    MS_U8 RatioByBv, RRatioByCct, GRatioByCct, BRatioByCct;
    MS_U8 u8CheckRange, u8DebugLevel, u8Strength;
    MS_U16 u16ComplexTH;
    MS_U8 u8UniformLineTH;
    MS_U16 MinRGBGain, RMin, GMin, BMin;
    MS_U16 u16MaxR, u16MinR, u16MaxB, u16MinB;
    MS_U16 RCurr, BCurr;
    INTP_LUT_IQ tbl;
    int ind, indL, i;

#define CHECK_SHADING()                                                                                        \
    Check_Shading_Performance((ISPAESample1_t *)handle->IqInput->tAvgs, handle->R_V, handle->B_V, handle->R_H, \
                              handle->B_H, &RCurr, &BCurr, u16ComplexTH, u8CheckRange, u8DebugLevel,           \
                              handle->frameCnt, u8UniformLineTH, handle->UlineRatio)

    if (cct <= iq3a->cct_thr_alsc[0])
        ind = 0;
    else if (cct <= iq3a->cct_thr_alsc[1])
        ind = 1;
    else
        ind = 2;
    indL = (ind == 0) ? 0 : ind - 1;
    cctL = iq3a->cct_thr_alsc[indL];
    cctR = iq3a->cct_thr_alsc[ind];

    handle->uALSCTblW = IQ_U8(handle->iq_sub.IQ_ALSC, ALSC, DBG_IQ_ALSC_GTBL_WIDTH_M1)[0] + 1;
    handle->uALSCTblH = IQ_U8(handle->iq_sub.IQ_ALSC, ALSC, DBG_IQ_ALSC_GTBL_HEIGHT_M1)[0] + 1;

    if (pCtrl->bEnable == E_SS_IQ_TRUE) {
        CamOsMemcpy(&tbl, &pCtrl->RatioByBv, sizeof(tbl));
        RatioByBv = Interp_LUT_IQ(tbl, nBV);
        RRatioByCct = IQ_para_inter(0, 1, cct, cctL, cctR, pCtrl->u8RRatioByCct[indL], pCtrl->u8RRatioByCct[ind]);
        GRatioByCct = IQ_para_inter(0, 1, cct, cctL, cctR, pCtrl->u8GRatioByCct[indL], pCtrl->u8GRatioByCct[ind]);
        BRatioByCct = IQ_para_inter(0, 1, cct, cctL, cctR, pCtrl->u8BRatioByCct[indL], pCtrl->u8BRatioByCct[ind]);
        for (i = 0; i < handle->uALSCTblW * handle->uALSCTblH; i++) {
            MinRGBGain = IQ_MIN(IQ_MIN(pGainR[i], pGainG[i]), pGainB[i]);
            RMin = (pGainR[i] << 10) / MinRGBGain;
            GMin = (pGainG[i] << 10) / MinRGBGain;
            BMin = (pGainB[i] << 10) / MinRGBGain;
            IQ_ALSC_ScaleRatio(&pGainR[i], RMin, (RatioByBv * RRatioByCct) >> 7);
            IQ_ALSC_ScaleRatio(&pGainG[i], GMin, (RatioByBv * GRatioByCct) >> 7);
            IQ_ALSC_ScaleRatio(&pGainB[i], BMin, (RatioByBv * BRatioByCct) >> 7);
        }
    }

    if (pAdj->bEnable != E_SS_IQ_TRUE) {
        ctrl->ALSCInit = 0;
        return 0;
    }

    CamOsMemcpy(&tbl, &pAdj->GlobalStrengthByBv, sizeof(tbl));
    u8Strength = Interp_LUT_IQ(tbl, nBV);
    u8CheckRange = IQ_CLIP(pAdj->u8CheckRange, 8, 16);
    u16ComplexTH = pAdj->u16ComplexTH;
    u8DebugLevel = pAdj->u8DebugLevel;
    u8UniformLineTH = pAdj->u8UniformLineTH;

    if (ctrl->ALSCInit == 0) {
        ctrl->ALSCState = SHADING_CHK;
        ctrl->AdjustRatioR = 256;
        ctrl->AdjustRatioB = 256;
        ctrl->LastRatioR = 0xFFFF;
        ctrl->LastRatioB = 0xFFFF;
        ctrl->InverseR = 0;
        ctrl->InverseB = 0;
        ctrl->LastStableFcount = 30;
        ctrl->StableCount = 0;
        ctrl->ComplexCount = 0;
        ctrl->NoImproveCount = 0;
        ctrl->ALSCInit = 1;
    }
    if (handle->IqInput->tAvgs == NULL) {
        ctrl->ALSCState = STATE_ERR;
        if (u8DebugLevel == 1 && handle->frameCnt % 5 == 0)
            CamOsPrintf("Invalid statistic, Can't analysis \n");
    }
    if (pAdj->u8DebugLevel == 1 && handle->IqInput->tAvgs != NULL)
        ctrl->ALSCState = STATE_TESTING;

    switch (ctrl->ALSCState) {
    case SHADING_CHK:
        if (CHECK_SHADING() == 1) {
            IQ_ALSC_UpdateRatio(ctrl, &ctrl->AdjustRatioR, &ctrl->LastRatioR, &ctrl->InverseR, RCurr);
            IQ_ALSC_UpdateRatio(ctrl, &ctrl->AdjustRatioB, &ctrl->LastRatioB, &ctrl->InverseB, BCurr);
        } else {
            ctrl->LastRatioR = 0xFFFF;
            ctrl->LastRatioB = 0xFFFF;
            ctrl->InverseR = 0;
            ctrl->InverseB = 0;
            ctrl->AdjustRatioR = (ctrl->AdjustRatioR * 9 + 256) / 10;
            ctrl->AdjustRatioB = (ctrl->AdjustRatioB * 9 + 256) / 10;
            ctrl->ComplexCount++;
        }
        if (ctrl->LastStableFcount == 0) {
            if (ctrl->StableCount >= 32) {
                ctrl->ALSCState = STABLE_PAUSE;
                ctrl->ALSCSleepCounter = 15;
            } else if (ctrl->ComplexCount >= 15) {
                ctrl->ALSCState = COMPLEX_PAUSE;
                ctrl->ALSCSleepCounter = 15;
            } else {
                ctrl->NoImproveCount++;
                if (ctrl->NoImproveCount < 5) {
                    Check_Shading_Init(ctrl, 0);
                } else {
                    ctrl->ALSCState = NO_IMPROVE_PAUSE;
                    ctrl->ALSCSleepCounter = 45;
                }
            }
        }
        ctrl->LastStableFcount--;
        break;
    case COMPLEX_PAUSE:
        ctrl->ALSCSleepCounter--;
        if (ctrl->ALSCSleepCounter == 0)
            ctrl->ALSCState = COMPLEX_WATCH;
        break;
    case COMPLEX_WATCH:
        if (CHECK_SHADING() == 1) {
            ctrl->ALSCState = SHADING_CHK;
            Check_Shading_Init(ctrl, 1);
        } else {
            ctrl->ALSCSleepCounter = 15;
            ctrl->ALSCState = COMPLEX_PAUSE;
        }
        break;
    case STABLE_PAUSE:
        ctrl->ALSCSleepCounter--;
        if (ctrl->ALSCSleepCounter == 0)
            ctrl->ALSCState = STABLE_WATCH;
        break;
    case STABLE_WATCH:
        if (CHECK_SHADING() != 1) {
            ctrl->ALSCSleepCounter = 15;
            ctrl->ALSCState = COMPLEX_PAUSE;
        } else if (RCurr < 1023 || RCurr > 1025 || BCurr < 1023 || BCurr > 1025) {
            ctrl->ALSCState = SHADING_CHK;
            Check_Shading_Init(ctrl, 1);
        } else {
            ctrl->ALSCSleepCounter = 15;
            ctrl->ALSCState = STABLE_PAUSE;
        }
        break;
    case NO_IMPROVE_PAUSE:
        ctrl->ALSCSleepCounter--;
        if (ctrl->ALSCSleepCounter == 0) {
            ctrl->ALSCState = SHADING_CHK;
            Check_Shading_Init(ctrl, 1);
        }
        break;
    case STATE_ERR:
        if (handle->IqInput->tAvgs == NULL) {
            ctrl->AdjustRatioR = (ctrl->AdjustRatioR * 9 + 256) / 10;
            ctrl->AdjustRatioB = (ctrl->AdjustRatioB * 9 + 256) / 10;
        } else {
            ctrl->ALSCState = SHADING_CHK;
            Check_Shading_Init(ctrl, 1);
        }
        break;
    case STATE_TESTING:
        if (pAdj->u8DebugLevel == 1) {
            CHECK_SHADING();
            ctrl->AdjustRatioR = 256;
            ctrl->AdjustRatioB = 256;
        } else {
            ctrl->ALSCState = SHADING_CHK;
            Check_Shading_Init(ctrl, 1);
        }
        break;
    default:
        break;
    }
#undef CHECK_SHADING

    u16MaxR = IQ_ALSC_BlendLimit(pAdj->u16MaxAdjustR, 256, 512, u8Strength);
    u16MinR = IQ_ALSC_BlendLimit(pAdj->u16MinAdjustR, 128, 256, u8Strength);
    u16MaxB = IQ_ALSC_BlendLimit(pAdj->u16MaxAdjustB, 256, 512, u8Strength);
    u16MinB = IQ_ALSC_BlendLimit(pAdj->u16MinAdjustB, 128, 256, u8Strength);
    if (pAdj->u8DebugLevel == 0xF0)
        CamOsPrintf("%s  %d %d %d %d %d ", __FUNCTION__, u8Strength, u16MaxR, u16MinR, u16MaxB, u16MinB);
    if (ctrl->AdjustRatioR > u16MaxR)
        ctrl->AdjustRatioR = u16MaxR;
    else if (ctrl->AdjustRatioR < u16MinR)
        ctrl->AdjustRatioR = u16MinR;
    if (ctrl->AdjustRatioB > u16MaxB)
        ctrl->AdjustRatioB = u16MaxB;
    else if (ctrl->AdjustRatioB < u16MinB)
        ctrl->AdjustRatioB = u16MinB;
    if (pAdj->u8DebugLevel == 2)
        CamOsPrintf("[%s][R]Gain= %d,Ratio= %d,[B]Gain= %d, Ratio= %d\n", apszState[ctrl->ALSCState],
                    ctrl->AdjustRatioR, ctrl->LastRatioR, ctrl->AdjustRatioB, ctrl->LastRatioB);

    for (i = 0; i < handle->uALSCTblW * handle->uALSCTblH; i++) {
        pGainR[i] = (((pGainR[i] - 1024) * ctrl->AdjustRatioR) >> 8) + 1024;
        pGainB[i] = (((pGainB[i] - 1024) * ctrl->AdjustRatioB) >> 8) + 1024;
    }
    return 0;
}

int IQ_Patch_ALSC_P1(iq_handle_t *handle)
{
    return 0;
}

int IQ_Patch_HDR(iq_handle_t *handle)
{
    return 0;
}

int IQ_Patch_GAMA_16to12(iq_handle_t *handle)
{
    MS_U8 isoind = handle->iq_info3a.iq_ind_now;
    IQ_AAA_INFO *iq3a = &handle->iq_info3a;
    MS_U32 indL = (isoind == 0) ? 0 : isoind - 1;
    MS_U32 gain_R, gain_L, gain;
    MS_U16 GammaIn, GammaOut;
    int j;
    IQ_GAMA_16to12_CFG *pSub = &handle->iq_sub.IQ_GAMA_16to12;

    if (handle->IQAPI20.DUMMY.bEnable == E_SS_IQ_TRUE) {
        gain_R = iq3a->GainTbl[isoind];
        gain_L = iq3a->GainTbl[indL];
        gain = iq3a->iq_step_now;
        IQ_U8(*pSub, GAMA_16to12, DBG_IQ_GAMA_16to12_EN)[0] = 1;
        GammaIn = IQ_para_inter(0, 1, gain, gain_L, gain_R, handle->GammaIn[indL], handle->GammaIn[isoind]);
        GammaOut = IQ_para_inter(0, 1, gain, gain_L, gain_R, handle->GammaOut[indL], handle->GammaOut[isoind]);
        IQ_U16(*pSub, GAMA_16to12, DBG_IQ_GAMA_16to12_IN)[0] = GammaIn;
        IQ_U16(*pSub, GAMA_16to12, DBG_IQ_GAMA_16to12_OUT)[0] = GammaOut;
        IQ_U16(*pSub, GAMA_16to12, DBG_IQ_GAMA_16to12_SLOPE)[0] = 64;
        for (j = 1; j < 15; j++) {
            IQ_U16(*pSub, GAMA_16to12, DBG_IQ_GAMA_16to12_IN)[j] = j * 4096;
            IQ_U16(*pSub, GAMA_16to12, DBG_IQ_GAMA_16to12_OUT)[j] = j * 256;
        }
        for (j = 0; j < 16; j++) {
            IQ_U16(*pSub, GAMA_16to12, DBG_IQ_GAMA_16to12_SLOPE)[j] = 64;
            IQ_U32(*pSub, GAMA_16to12, DBG_IQ_GAMA_16to12_DEGAMA_SLOPE)[j] = 16384;
        }
        IQ_U32(*pSub, GAMA_16to12, DBG_IQ_GAMA_16to12_DEGAMA_SLOPE)[0] = 0x100000 / GammaOut;
    } else {
        IQ_U8(*pSub, GAMA_16to12, DBG_IQ_GAMA_16to12_EN)[0] = 0;
    }
    return 0;
}

int IQ_Patch_DPC(iq_handle_t *handle)
{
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

static MS_U8 IQ_Defog_GetStrength(iq_handle_t *handle)
{
    MI_ISP_IQ_DefogType_t *pDefog = &handle->IQAPI20.DEFOG;
    IQ_AAA_INFO *iq3a = &handle->iq_info3a;
    MS_U8 isoind = iq3a->iq_ind_now;
    MS_U8 indL = (isoind == 0) ? 0 : isoind - 1;

    if (pDefog->enOpType != E_SS_IQ_OP_TYP_AUTO)
        return pDefog->stManual.stParaAPI.u8Strength;
    return IQ_para_inter(0, 1, iq3a->iq_step_now, iq3a->GainTbl[indL], iq3a->GainTbl[isoind],
                         pDefog->stAuto.stParaAPI[indL].u8Strength, pDefog->stAuto.stParaAPI[isoind].u8Strength);
}

int IQ_Patch_WDRLOC_calc_defog_FixedCurve(iq_handle_t *handle)
{
    WDR_DEFOG_CURVE *pCurve = &handle->DefogCurve;
    MS_U8 *pFC_CurveSft = IQ_U8(handle->iq_sub.IQ_WDRLOC, WDRLOC, DBG_IQ_WDRLOC_FB_S);
    MS_U8 u8Strength = IQ_Defog_GetStrength(handle);
    MS_U64 nRemainder = 0;
    MS_U16 u2fc_v[32];
    int i, idx, step, range;

    if (!pCurve->bFixedInit) {
        s_u32DefogKnotX = 0;
        for (i = 0; i < 32; i++) {
            if (i == 0) {
                pCurve->u16FixedCurve[0] = 0;
                continue;
            }
            s_u32DefogKnotX += 1 << pFC_CurveSft[i - 1];
            idx = (int)s_u32DefogKnotX >> 8;
            pCurve->u16FixedCurve[i] =
                IQ_para_inter(0, 1, s_u32DefogKnotX, s_u32DefogKnotX & 0xFFFFFF00, (idx + 1) * 256,
                              (idx < 255) ? s_u16DefogCurve[idx] : s_u16DefogCurve[255],
                              (idx < 255) ? s_u16DefogCurve[idx + 1] : 4095);
        }
        pCurve->bFixedInit = 1;
    }
    for (i = 0; i < 31; i++)
        u2fc_v[i] = (MS_U32)((100 - u8Strength) * pCurve->u16Target[i] + u8Strength * pCurve->u16FixedCurve[i]) / 100;
    step = 1 << pFC_CurveSft[30];
    range = 0xFFFF - s_u32DefogKnotX + step;
    if (range == 0)
        range = 1;
    u2fc_v[31] = CamOsMathDivU64((MS_S64)(4095 - u2fc_v[30]) * step, (MS_S64)range, &nRemainder);
    CamOsMemcpy(IQ_PTR(handle->iq_sub.IQ_WDRLOC, WDRLOC, DBG_IQ_WDRLOC_FB_V), u2fc_v, sizeof(u2fc_v));
    return 0;
}

int IQ_Patch_WDRLOC_calc_defog(iq_handle_t *handle)
{
    static const int coef[4] = { 56, 50, 50, 0 };
    WDR_DEFOG_CURVE *pCurve = &handle->DefogCurve;
    MS_U8 *pFC_CurveSft = IQ_U8(handle->iq_sub.IQ_WDRLOC, WDRLOC, DBG_IQ_WDRLOC_FB_S);
    MS_U16 *gamma = IQ_U16(handle->iq_sub.IQ_GAMA_C2A_ISP, GAMA_C2A_ISP, DBG_IQ_GAMA_C2A_ISP_LUT_G);
    ISPHistX_t *hist = handle->IqInput->tHistStatis;
    MS_U8 u8Strength = IQ_Defog_GetStrength(handle);
    MS_U64 nRemainder = 0;
    MS_U16 hist_count = 0;
    MS_U16 u2fc_v[32];
    int v[7];
    int knot_x = 0;
    int hist_index = 0;
    int hist_sum = hist->u2HistY[0];
    int avg2w, step, range, sum;
    int i, j, k;

    for (i = 0; i < 128; i++)
        hist_count += hist->u2HistY[i];
    for (i = 0; i < 32; i++) {
        if (i == 0) {
            u2fc_v[i] = 0;
            continue;
        }
        knot_x += 1 << pFC_CurveSft[i - 1];
        while (knot_x > hist_index * 512 && hist_index != 127) {
            hist_index++;
            hist_sum += hist->u2HistY[hist_index];
        }
        sum = (hist_sum << 10) / hist_count;
        for (j = 0; j < 256; j++) {
            if (gamma[j] >= sum)
                break;
        }
        u2fc_v[i] = (j == 256) ? 4095 : (j * 4096) >> 8;
    }
    for (i = 0; i < 32; i++) {
        for (k = -1; k > -4; k--)
            v[3 + k] = (i + k < 0) ? u2fc_v[0] : u2fc_v[i + k];
        for (k = 1; k < 4; k++)
            v[3 + k] = (i + k > 31) ? u2fc_v[31] : u2fc_v[i + k];
        avg2w = (coef[0] * u2fc_v[i] + coef[1] * (v[2] + v[4]) + coef[2] * (v[1] + v[5]) +
                 coef[3] * (v[0] + v[6]) + 128) >> 8;
        pCurve->u16FixedCurve[i] = IQ_CLIP(avg2w, 0, 4095);
    }
    if (!pCurve->bAutoInit) {
        pCurve->bAutoInit = 1;
        CamOsMemcpy(pCurve->u16AutoCurve, pCurve->u16FixedCurve, sizeof(pCurve->u16AutoCurve));
    } else {
        for (i = 0; i < 32; i++)
            pCurve->u16AutoCurve[i] = (pCurve->u16AutoCurve[i] * 9 + pCurve->u16FixedCurve[i] + 4) / 10;
    }
    for (i = 0; i < 31; i++)
        u2fc_v[i] = (MS_U32)((100 - u8Strength) * pCurve->u16Target[i] + u8Strength * pCurve->u16AutoCurve[i] + 50) / 100;
    step = 1 << pFC_CurveSft[30];
    range = step + 0xFFFF - knot_x;
    if (range == 0)
        range = 1;
    u2fc_v[31] = CamOsMathDivU64((MS_S64)(4095 - u2fc_v[30]) * step, (MS_S64)range, &nRemainder);
    CamOsMemcpy(IQ_PTR(handle->iq_sub.IQ_WDRLOC, WDRLOC, DBG_IQ_WDRLOC_FB_V), u2fc_v, sizeof(u2fc_v));
    pCurve->bFixedInit = 0;
    return 0;
}

int IQ_Patch_WDRLOC_calc_nr_th_gain(iq_handle_t *handle)
{
    static const MS_U8 s2[12] = { 8, 9, 10, 11, 12, 13, 14, 15, 15, 15, 15, 15 };
    IQ_WDRLOC_CFG *pWDR = &handle->iq_sub.IQ_WDRLOC;
    INTP_LUT_IQ WDRNoiseLevelMapping = { .u2NumOfPoints = 10 };
    MS_U16 *Thd[3] = { IQ_U16(*pWDR, WDRLOC, DBG_IQ_WDRLOC_NOSR_VTH), IQ_U16(*pWDR, WDRLOC, DBG_IQ_WDRLOC_NOSG_VTH),
                       IQ_U16(*pWDR, WDRLOC, DBG_IQ_WDRLOC_NOSB_VTH) };
    MS_U16 *Gain[3] = { IQ_U16(*pWDR, WDRLOC, DBG_IQ_WDRLOC_NOSR_VGN), IQ_U16(*pWDR, WDRLOC, DBG_IQ_WDRLOC_NOSG_VGN),
                        IQ_U16(*pWDR, WDRLOC, DBG_IQ_WDRLOC_NOSB_VGN) };
    MS_U8 Nor_S[12] = { 0 };
    MS_U16 vr_nr_sigma_by_y[10];
    MS_U8 knotx[10];
    MS_U16 x[10];
    MS_U32 vr_nr_k0[3];
    MS_U32 th_st100, th_end100;
    MS_U32 x_cur, sigma, th_xs, slp, num;
    int c, i;

    CamOsMemcpy(vr_nr_sigma_by_y, IQ_PTR(*pWDR, WDRLOC, DBG_IQ_WDRLOC_NR_SIGMA), sizeof(vr_nr_sigma_by_y));
    CamOsMemcpy(knotx, IQ_PTR(*pWDR, WDRLOC, DBG_IQ_WDRLOC_NR_KNOT), sizeof(knotx));
    switch (IQ_U8(*pWDR, WDRLOC, DBG_IQ_WDRLOC_NR_SLP)[0]) {
    case 3:
        th_st100 = 30;
        th_end100 = 150;
        break;
    case 2:
        th_st100 = 15;
        th_end100 = 180;
        break;
    default:
        return 0;
    }
    vr_nr_k0[0] = handle->IqInput->nAwbRx1024;
    vr_nr_k0[1] = handle->IqInput->nAwbGx1024;
    vr_nr_k0[2] = handle->IqInput->nAwbBx1024;
    for (i = 0; i < 10; i++) {
        vr_nr_sigma_by_y[i] = (vr_nr_k0[1] * vr_nr_sigma_by_y[i]) >> 10;
        WDRNoiseLevelMapping.i4Y[i] = vr_nr_sigma_by_y[i];
    }
    for (i = 0; i < 3; i++)
        vr_nr_k0[i] = (vr_nr_k0[i] << 10) / vr_nr_k0[1];
    num = (0xFFFF << IQ_U8(*pWDR, WDRLOC, DBG_IQ_WDRLOC_22_50_7)[0]) >> 4;
    for (c = 0; c < 3; c++) {
        for (i = 0; i < 10; i++) {
            x[i] = knotx[i] << 4;
            WDRNoiseLevelMapping.i4X[i] = x[i];
        }
        for (i = 0; i < 10; i++) {
            x_cur = IQ_MIN((x[i] << 10) / vr_nr_k0[c], 4095);
            sigma = Interp_LUT_IQ(WDRNoiseLevelMapping, x_cur);
            sigma = IQ_MIN((sigma * vr_nr_k0[c]) >> 10, 65535);
            th_xs = IQ_MIN(sigma * th_st100 / 100, 4095);
            slp = sigma * th_end100 / 100 - th_xs;
            slp = (slp > num) ? 1 : IQ_MIN(num / slp, 4095);
            Thd[c][i] = th_xs;
            Gain[c][i] = slp;
        }
    }
    for (i = 10; i < 13; i++) {
        for (c = 0; c < 3; c++) {
            Thd[c][i] = Thd[c][9];
            Gain[c][i] = Gain[c][9];
        }
    }
    for (i = 0; i < 12; i++)
        Nor_S[i] = s2[i];
    CamOsMemcpy(IQ_PTR(*pWDR, WDRLOC, DBG_IQ_WDRLOC_NOSR_S), Nor_S, sizeof(Nor_S));
    CamOsMemcpy(IQ_PTR(*pWDR, WDRLOC, DBG_IQ_WDRLOC_NOSG_S), Nor_S, sizeof(Nor_S));
    CamOsMemcpy(IQ_PTR(*pWDR, WDRLOC, DBG_IQ_WDRLOC_NOSB_S), Nor_S, sizeof(Nor_S));
    return 0;
}

int IQ_Patch_WDRCurveAlignHDRtoLDR(iq_handle_t *handle)
{
    return 0;
}

int IQ_Patch_WDRCurveAlignLDRtoHDR(iq_handle_t *handle)
{
    return 0;
}

int IQ_Patch_WDRLOC(iq_handle_t *handle)
{
    IQ_WDRLOC_CFG *pWDR = &handle->iq_sub.IQ_WDRLOC;

    IQ_Patch_WDRLOC_calc_nr_th_gain(handle);
    if (!handle->DefogCurve.bTargetInit) {
        CamOsMemcpy(handle->DefogCurve.u16Target, IQ_PTR(*pWDR, WDRLOC, DBG_IQ_WDRLOC_FB_V), sizeof(handle->DefogCurve.u16Target));
        handle->DefogCurve.bTargetInit = 1;
    }
    if (handle->IQAPI20.DEFOG.bEnable == E_SS_IQ_TRUE) {
        IQ_U8(*pWDR, WDRLOC, DBG_IQ_WDRLOC_STRENGTH)[0] = 255;
        if (handle->IQAPI20.DUMMY_EX.stManual.stParaAPI.s16DummyEx4 != -1)
            IQ_Patch_WDRLOC_calc_defog_FixedCurve(handle);
    }
    IQ_U8(*pWDR, WDRLOC, DBG_IQ_WDRLOC_DEFAULT)[0] =
        IQ_U8(*pWDR, WDRLOC, DBG_IQ_WDRLOC_EN)[0] == 0 && handle->IQAPI20.PFC.bEnable == E_SS_IQ_TRUE &&
        handle->IQAPI20.BYPASS.BypassCHK[E_API20_PFC] == 0;
    return 0;
}

int IQ_Patch_SpikeNR(iq_handle_t *handle)
{
    MS_U8 u8NRDeSpikeRatio;

    u8NRDeSpikeRatio = IQ_TEMP_RATIO(handle, u8NRDeSpikeRatio, 50);
    IQ_U8(handle->iq_sub.IQ_SpikeNR, SpikeNR, DBG_IQ_SpikeNR_NR_COEF)[0] =
        IQ_MIN(IQ_U8(handle->iq_sub.IQ_SpikeNR, SpikeNR, DBG_IQ_SpikeNR_NR_COEF)[0] * u8NRDeSpikeRatio / 50, 15);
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
    MS_U8 u8SaturationRatio;
    IQ_YCUVM10_CFG *pYC = &handle->iq_sub.IQ_YCUVM10;

    u8SaturationRatio = IQ_TEMP_RATIO(handle, u8SaturationRatio, 50);
    IQ_U8(*pYC, YCUVM10, DBG_IQ_UVM10_M)[0] = IQ_MIN(IQ_U8(*pYC, YCUVM10, DBG_IQ_UVM10_M)[0] * u8SaturationRatio / 50, 127);
    IQ_U8(*pYC, YCUVM10, DBG_IQ_UVM10_M)[3] = IQ_MIN(IQ_U8(*pYC, YCUVM10, DBG_IQ_UVM10_M)[3] * u8SaturationRatio / 50, 127);
    if (handle->IQAPI20.CTG_Flag.uColorToGray == 1) {
        IQ_U8(*pYC, YCUVM10, DBG_IQ_UVM10_M)[0] = 0;
        IQ_U8(*pYC, YCUVM10, DBG_IQ_UVM10_M)[1] = 0;
        IQ_U8(*pYC, YCUVM10, DBG_IQ_UVM10_M)[2] = 0;
        IQ_U8(*pYC, YCUVM10, DBG_IQ_UVM10_M)[3] = 0;
        IQ_U8(*pYC, YCUVM10, DBG_IQ_YC10_EN)[0] = 1;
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
    IQ_LSC_CFG *cfg_01;
    IQ_ALSC_CFG *cfg_02;
    IQ_GAMA_16to12_CFG *cfg_03;
    IQ_ANTICT_CFG *cfg_04;
    IQ_SpikeNR_CFG *cfg_05;
    IQ_DM_CFG *cfg_06;
    IQ_CCM_CFG *cfg_07;
    IQ_HSV_CFG *cfg_08;
    IQ_GAMA_C2A_ISP_CFG *cfg_09;
    IQ_R2Y_CFG *cfg_10;
    IQ_XNR_CFG *cfg_11;
    IQ_YEE_CFG *cfg_12;
    IQ_YEE1_CFG *cfg_13;
    IQ_SIIR_CFG *cfg_14;
    IQ_PFC_CFG *cfg_15;
    IQ_GNR_CFG *cfg_16;
    IQ_ADJUV_CFG *cfg_17;
    IQ_YUVGAMA_CFG *cfg_18;
    IQ_YCUVM10_CFG *cfg_19;
    IQ_COLORTRANS_CFG *cfg_20;
    IQ_DARK_SHADING_CFG *cfg_21;
    IQ_YC_CT_CFG *cfg_22;

    switch (ENU_ID)
    {
    case 0:
        cfg = &(handle->iq_sub).IQ_DECOMP;
        cfg->data[0] = 0;
        IspRegSetDECOMP(handle, cfg);
        handle->doIPEn[0] = IQ_OFF;
        break;
    case 0x02:
        (handle->iq_sub).IQ_NR3D.data[6] = 0;
        IspRegSetNR3D(handle, &(handle->iq_sub).IQ_NR3D);
        handle->doIPEn[2] = IQ_OFF;
        break;
    case '\n':
        cfg_01 = &(handle->iq_sub).IQ_LSC;
        cfg_01->data[0] = 0;
        IspRegSetLSC(handle, cfg_01);
        handle->doIPEn[10] = IQ_OFF;
        break;
    case '\f':
        cfg_02 = &(handle->iq_sub).IQ_ALSC;
        cfg_02->data[0] = 0;
        IspRegSetALSC(handle, cfg_02);
        handle->doIPEn[12] = IQ_OFF;
        break;
    case 0x0f:
        cfg_03 = &(handle->iq_sub).IQ_GAMA_16to12;
        cfg_03->data[0] = 0;
        IspRegSetGAMA_16to12(handle, cfg_03);
        handle->doIPEn[15] = IQ_OFF;
        break;
    case 0x10:
        (handle->iq_sub).IQ_DPC.data[1] = 0;
        (handle->iq_sub).IQ_DPC.data[2] = 0;
        IspRegSetDPC(handle, &(handle->iq_sub).IQ_DPC);
        handle->doIPEn[0x10] = IQ_OFF;
        break;
    case 0x12:
        cfg_04 = &(handle->iq_sub).IQ_ANTICT;
        cfg_04->data[0] = 0;
        IspRegSetANTICT(handle, cfg_04);
        handle->doIPEn[0x12] = IQ_OFF;
        break;
    case 0x15:
        (handle->iq_sub).IQ_WDRLOC.data[1] = 0;
        IspRegSetWDRLOC(handle, &(handle->iq_sub).IQ_WDRLOC);
        handle->doIPEn[0x15] = IQ_OFF;
        break;
    case 0x16:
        cfg_05 = &(handle->iq_sub).IQ_SpikeNR;
        cfg_05->data[0] = 0;
        IspRegSetSpikeNR(handle, cfg_05);
        handle->doIPEn[0x16] = IQ_OFF;
        break;
    case 0x18:
        cfg_06 = &(handle->iq_sub).IQ_DM;
        cfg_06->data[0] = 0;
        IspRegSetDM(handle, cfg_06);
        handle->doIPEn[0x18] = IQ_OFF;
        break;
    case 0x19:
        cfg_07 = &(handle->iq_sub).IQ_CCM;
        cfg_07->data[0] = 0;
        IspRegSetCCM(handle, cfg_07);
        handle->doIPEn[0x19] = IQ_OFF;
        break;
    case 0x1a:
        cfg_08 = &(handle->iq_sub).IQ_HSV;
        cfg_08->data[0] = 0;
        IspRegSetHSV(handle, cfg_08);
        handle->doIPEn[0x1a] = IQ_OFF;
        break;
    case 0x1b:
        cfg_09 = &(handle->iq_sub).IQ_GAMA_C2A_ISP;
        cfg_09->data[0] = 0;
        IspRegSetGAMA_C2A_ISP(handle, cfg_09);
        handle->doIPEn[0x1b] = IQ_OFF;
        break;
    case 0x1c:
        cfg_10 = &(handle->iq_sub).IQ_R2Y;
        cfg_10->data[0] = 0;
        IspRegSetR2Y(handle, cfg_10);
        handle->doIPEn[0x1c] = IQ_OFF;
        break;
    case 0x1e:
        cfg_11 = &(handle->iq_sub).IQ_XNR;
        cfg_11->data[0] = 0;
        IspRegSetXNR(handle, cfg_11);
        handle->doIPEn[0x1e] = IQ_OFF;
        break;
    case 0x1f:
        cfg_12 = &(handle->iq_sub).IQ_YEE;
        cfg_12->data[0] = 0;
        IspRegSetYEE(handle, cfg_12);
        handle->doIPEn[0x1f] = IQ_OFF;
        break;
    case ' ':
        cfg_14 = &(handle->iq_sub).IQ_SIIR;
        cfg_14->data[0] = 0;
        IspRegSetSIIR(handle, cfg_14);
        handle->doIPEn[0x20] = IQ_OFF;
        break;
    case '\"':
        cfg_15 = &(handle->iq_sub).IQ_PFC;
        cfg_15->data[0] = 0;
        IspRegSetPFC(handle, cfg_15);
        handle->doIPEn[0x22] = IQ_OFF;
        break;
    case '#':
        cfg_16 = &(handle->iq_sub).IQ_GNR;
        cfg_16->data[0] = 0;
        IspRegSetGNR(handle, cfg_16);
        handle->doIPEn[0x23] = IQ_OFF;
        break;
    case ',':
        cfg_17 = &(handle->iq_sub).IQ_ADJUV;
        cfg_17->data[0] = 0;
        (handle->iq_sub).IQ_ADJUV.data[1] = 0;
        IspRegSetADJUV(handle, cfg_17);
        handle->doIPEn[0x2c] = IQ_OFF;
        break;
    case '.':
        cfg_18 = &(handle->iq_sub).IQ_YUVGAMA;
        cfg_18->data[0] = 0;
        IspRegSetYUVGAMA(handle, cfg_18);
        handle->doIPEn[0x2e] = IQ_OFF;
        break;
    case '/':
        cfg_19 = &(handle->iq_sub).IQ_YCUVM10;
        cfg_19->data[0] = 0;
        IspRegSetYCUVM10(handle, cfg_19);
        handle->doIPEn[0x2f] = IQ_OFF;
        break;
    case '0':
        cfg_20 = &(handle->iq_sub).IQ_COLORTRANS;
        cfg_20->data[0] = 0;
        IspRegSetCOLORTRANS(handle, cfg_20);
        handle->doIPEn[0x30] = IQ_OFF;
        break;
    case '9':
        cfg_13 = &(handle->iq_sub).IQ_YEE1;
        cfg_13->data[0] = 0;
        IspRegSetYEE1(handle, cfg_13);
        handle->doIPEn[0x39] = IQ_OFF;
        break;
    case ':':
        cfg_21 = &(handle->iq_sub).IQ_DARK_SHADING;
        cfg_21->data[0] = 0;
        IspRegSetDARK_SHADING(handle, cfg_21);
        handle->doIPEn[0x3a] = IQ_OFF;
        break;
    case ';':
        cfg_22 = &(handle->iq_sub).IQ_YC_CT;
        cfg_22->data[0] = 0;
        IspRegSetYC_CT(handle, cfg_22);
        handle->doIPEn[0x3b] = IQ_OFF;
        break;
    case '@':
        cfg_00 = &(handle->iq_sub).IQ_DOBC;
        cfg_00->data[0] = 0;
        IspRegSetDOBC(handle, cfg_00);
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
    static const MS_U8 au8Iso[] = {
        ENU_DECOMP, ENU_NR3D, ENU_DOBC, ENU_GAMA_16to12, ENU_DPC, ENU_ANTICT, ENU_WDRLOC, ENU_SpikeNR, ENU_DM,
        ENU_GAMA_C2A_ISP, ENU_R2Y, ENU_XNR, ENU_YEE, ENU_YEE1, ENU_SIIR, ENU_GNR, ENU_ADJUV, ENU_YUVGAMA,
        ENU_YCUVM10, ENU_COLORTRANS, ENU_DARK_SHADING, ENU_YC_CT,
    };
    MS_S32 i;

    handle->doISOCnt = 0;
    handle->doCCTCnt = 0;
    for (i = 0; i < sizeof(au8Iso); i++)
        handle->doIP[au8Iso[i]] = IQ_PA_ISO;
    handle->doIP[ENU_LSC] = IQ_PA_CCT;
    handle->doIP[ENU_ALSC] = IQ_PA_CCT;
    handle->doIP[ENU_CCM] = IQ_PA_ALL;
    handle->doIP[ENU_HSV] = IQ_PA_ALL;
    handle->doIP[ENU_PFC] = IQ_PA_ALL;
    for (i = ENU_ITP; i <= ENU_PARAINTER; i++)
        handle->doIP[i] = IQ_PA_INIT;
    for (i = 0; i < ENU_BLKMAX; i++) {
        if (handle->doIP[i] != IQ_PA_INIT && handle->doIP[i] != IQ_PA_KEEP) {
            handle->doALL[handle->doALLCnt] = i;
            handle->doALLCnt++;
            if (handle->doIP[i] == IQ_PA_ALL || handle->doIP[i] == IQ_PA_ISO) {
                handle->doISO[handle->doISOCnt] = i;
                handle->doISOCnt++;
            }
            if (handle->doIP[i] == IQ_PA_ALL || handle->doIP[i] == IQ_PA_CCT) {
                handle->doCCT[handle->doCCTCnt] = i;
                handle->doCCTCnt++;
            }
        }
        handle->doIPMode[i] = IQ_OP_TUN;
        handle->doIPTrig[i] = IQ_IP_TRIG_KEEP;
        handle->doIPStatus[i] = 255;
    }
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

int hal_IQ_InitParameters(iq_handle_t *handle)
{
    IQMode_e stIQModee;

    CamOsMemset((handle->ne0).cal_motion_th, 0x40, 0xc0);
    CamOsMemset(&handle->ne0, 0x40, 0xc0);
    handle->bIsRetrigger = 0;
    handle->bIsYEEDbg = 0;
    (handle->DefogCurve).bAutoInit = 0;
    stIQModee = handle->IqInput->nMode;
    if (stIQModee == IQ_MODE_YUV2BAYER)
    {
        IQ_Yuv2Bayer_Init(handle);
    }
    else if (stIQModee == IQ_MODE_YUV)
    {
        IQ_Yuv_Init(handle);
    }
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
    MS_U8 cctind = handle->iq_info3a.cct_ind_now;

    if (handle->doIPEn[ip_ind] == IQ_OFF)
        return 0;
    if (handle->doIPStatus[ip_ind] == handle->frameCnt && handle->doIPStatus[ip_ind] != 0)
        return 0;
    handle->doIPStatus[ip_ind] = handle->frameCnt;
    if (mod == IQ_OP_STOP)
        return -1;

    switch (ip_ind) {
    case ENU_DECOMP:
        IQ_SET_PARA_ONE(DECOMP, mod)
        break;
    case ENU_NR3D:
        IQ_SET_PARA_ISO(NR3D, isoind, mod)
        break;
    case ENU_DOBC:
        IQ_SET_PARA_ISO(DOBC, isoind, mod)
        break;
    case ENU_LSC:
        IQ_SET_PARA_CCT(LSC, mod)
        break;
    case ENU_ALSC:
        IQ_SET_PARA_CCT(ALSC, mod)
        break;
    case ENU_GAMA_16to12:
        IQ_SET_PARA_ONE(GAMA_16to12, mod)
        break;
    case ENU_DPC:
        IQ_SET_PARA_ISO(DPC, isoind, mod)
        break;
    case ENU_ANTICT:
        IQ_SET_PARA_ISO(ANTICT, isoind, mod)
        break;
    case ENU_WDRLOC:
        IQ_SET_PARA_ISO(WDRLOC, isoind, mod)
        break;
    case ENU_SpikeNR:
        IQ_SET_PARA_ISO(SpikeNR, isoind, mod)
        break;
    case ENU_DM:
        IQ_SET_PARA_ISO(DM, isoind, mod)
        break;
    case ENU_CCM:
        IQ_SET_CCM(handle, isoind, cctind, mod);
        IQ_SET_HSV(handle, isoind, cctind, handle->doIPMode[ENU_HSV]);
        break;
    case ENU_HSV:
        IQ_SET_HSV(handle, isoind, cctind, mod);
        break;
    case ENU_GAMA_C2A_ISP:
        IQ_SET_PARA_ISO(GAMA_C2A_ISP, isoind, mod)
        break;
    case ENU_R2Y:
        IQ_SET_PARA_ONE(R2Y, mod)
        break;
    case ENU_XNR:
        IQ_SET_PARA_ISO(XNR, isoind, mod)
        break;
    case ENU_YEE:
        IQ_SET_PARA_ISO(YEE, isoind, mod)
        break;
    case ENU_YEE1:
        IQ_SET_PARA_ISO(YEE1, isoind, mod)
        break;
    case ENU_SIIR:
        IQ_SET_PARA_ISO(SIIR, isoind, mod)
        break;
    case ENU_PFC:
        IQ_SET_PARA_ISO(PFC, isoind, mod)
        break;
    case ENU_GNR:
        IQ_SET_PARA_ISO(GNR, isoind, mod)
        break;
    case ENU_ADJUV:
        IQ_SET_PARA_ISO(ADJUV, isoind, mod)
        break;
    case ENU_YUVGAMA:
        IQ_SET_PARA_ISO(YUVGAMA, isoind, mod)
        break;
    case ENU_YCUVM10:
        IQ_SET_PARA_ISO(YCUVM10, isoind, mod)
        break;
    case ENU_COLORTRANS:
        IQ_SET_PARA_ONE(COLORTRANS, mod)
        break;
    case ENU_DARK_SHADING:
        IQ_SET_PARA_ONE(DARK_SHADING, mod)
        break;
    case ENU_YC_CT:
        IQ_SET_PARA_ONE(YC_CT, mod)
        break;
    default:
        break;
    }
    return 0;
}

int hal_DoIQ(iq_handle_t *handle)
{
    MS_U8 isoind = handle->iq_info3a.iq_ind_now;

    if (handle->IqInput->nMultiLS_CaliCCMUpdate == MS_TRUE)
        hal_IQ_Set_ALL(handle, ENU_CCM, isoind, handle->doIPMode[ENU_CCM]);
    if (handle->IQAPI20.CTG_Flag.uGrayToColor == 1 || handle->IQAPI20.CTG_Flag.uColorToGray == 1)
        hal_IQ_Set_ALL(handle, ENU_YCUVM10, isoind, handle->doIPMode[ENU_YCUVM10]);
    return 0;
}

static int IQ_Set_YCUVM10(iq_handle_t *handle, MS_U8 isoind, MS_U8 mod)
{
    IQ_SET_PARA_ISO(YCUVM10, isoind, mod)
    return 0;
}

int hal_DoIQPerFrame(iq_handle_t *handle)
{
    MS_U8 isoind = handle->iq_info3a.iq_ind_now;
    MI_ISP_IQ_DummyExType_t *pDummyEx = &handle->IQAPI20.DUMMY_EX;

    if (handle->nTotalGain_past != handle->IqInput->nTotalGain || handle->nIspGain_past != handle->IqInput->nIspGain) {
        hal_IQ_Set_ALL(handle, ENU_DOBC, isoind, handle->doIPMode[ENU_DOBC]);
        hal_IQ_Set_ALL(handle, ENU_GAMA_16to12, isoind, handle->doIPMode[ENU_GAMA_16to12]);
    }
    handle->IspRegShd->dirty[SHAD_NR3D] = 1;
    IspPerframeRegSetNR3D(handle);
    if ((handle->AwbStableRGain == handle->IqInput->nAwbRx1024 && handle->AwbStableGGain == handle->IqInput->nAwbGx1024 &&
         handle->AwbStableBGain == handle->IqInput->nAwbBx1024) ||
        IQ_U8(handle->iq_sub.IQ_WDRLOC, WDRLOC, DBG_IQ_WDRLOC_EN)[0] != 1) {
        handle->IspRegShd->dirty[SHAD_WDRLOC] = 1;
        IspRegSetWDRLOC_ef_efr(handle);
    } else {
        IQ_Patch_WDRLOC(handle);
        IspRegSetWDRLOC(handle, &handle->iq_sub.IQ_WDRLOC);
        handle->AwbStableRGain = handle->IqInput->nAwbRx1024;
        handle->AwbStableGGain = handle->IqInput->nAwbGx1024;
        handle->AwbStableBGain = handle->IqInput->nAwbBx1024;
    }
    if (handle->IQAPI20.DEFOG.bEnable == E_SS_IQ_TRUE && handle->IqInput->tHistStatis != NULL &&
        pDummyEx->stManual.stParaAPI.s16DummyEx4 == -1) {
        IQ_Patch_WDRLOC_calc_defog(handle);
        IspMLoadSetWDRLOC(handle);
    } else {
        handle->DefogCurve.bAutoInit = 0;
    }
    *handle->pISPPosition = pDummyEx->bEnable == E_SS_IQ_TRUE && pDummyEx->stManual.stParaAPI.s16DummyEx3 > 0;
    if (handle->IQAPI20.APITrigger.APICHK[E_API20_CTG] == 1) {
        hal_IQ_API20_SET_ALL(handle, E_API20_CTG, isoind);
        IQ_Set_YCUVM10(handle, isoind, handle->doIPMode[ENU_YCUVM10]);
        handle->IQAPI20.APITrigger.APICHK[E_API20_CTG] = 0;
    }
    if (handle->IQAPI20.ADAPT_GMA.bEnable == E_SS_IQ_TRUE && handle->IQAPI20.GMA.bEnable == E_SS_IQ_TRUE) {
        hal_IQ_API20_SET_ALL(handle, E_API20_GMA, isoind);
        hal_IQ_Set_ALL(handle, ENU_GAMA_C2A_ISP, isoind, handle->doIPMode[ENU_GAMA_C2A_ISP]);
    }
    if (handle->IQAPI20.ALSC_ADJ.bEnable == E_SS_IQ_TRUE) {
        hal_IQ_Set_ALL(handle, ENU_ALSC, isoind, handle->doIPMode[ENU_ALSC]);
    } else {
        if (handle->ALSC_adj.ALSCInit == 1)
            hal_IQ_Set_ALL(handle, ENU_ALSC, isoind, handle->doIPMode[ENU_ALSC]);
        handle->ALSC_adj.ALSCInit = 0;
    }
    if (handle->IqInput->nBV > handle->PreBV + 10000 || handle->IqInput->nBV < handle->PreBV - 10000) {
        hal_IQ_Set_ALL(handle, ENU_ALSC, isoind, handle->doIPMode[ENU_ALSC]);
        handle->PreBV = handle->IqInput->nBV;
    }
    if (handle->D3DCount != 0)
        handle->D3DCount--;
    handle->nTotalGain_past = handle->IqInput->nTotalGain;
    handle->nIspGain_past = handle->IqInput->nIspGain;
    handle->nIspGainHDR_past = handle->IqInput->nShutter;
    return 0;
}

int IQ_Patch_StitchFIRVert(iq_handle_t *handle)
{
    return 0;
}
