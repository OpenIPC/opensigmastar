#include "../../../../drv/common/ispalgo_types.h"
#include "../../inc/camalgo/iq_apiset.h"
#include "cam_os_wrapper.h"
#include "../../../../drv/inc/camalgo/iq_utility.h"
#include "../../inc/camalgo/iq_struct.h"
#include "../../../../../isp/common/drv_ms_isp_general.h"
#include "../../inc/common/dbg_id.h"
#include "../../../../drv/pub/drv_ms_rwcfg.h"
#include "../../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_3dnr00.h"
#include "../../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_3dnr01.h"
#include "../../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_3dnr02.h"
#include "../../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_3dnr03.h"
#include "../../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_af.h"
#include "../../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_af1.h"
#include "../../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_alsc.h"
#include "../../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_ci.h"
#include "../../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_ct_spk.h"
#include "../../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_decomp.h"
#include "../../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_dpc.h"
#include "../../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_ee.h"
#include "../../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_fbcd.h"
#include "../../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_fpn.h"
#include "../../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_gain0.h"
#include "../../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_gain1.h"
#include "../../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_hdr.h"
#include "../../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_hdr1.h"
#include "../../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_ldc.h"
#include "../../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_log.h"
#include "../../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_lsc.h"
#include "../../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_mlnr0.h"
#include "../../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_mlnr1.h"
#include "../../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_mload.h"
#include "../../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_patgen.h"
#include "../../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_pxl0.h"
#include "../../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_pxl1.h"
#include "../../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_rgbir.h"
#include "../../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_rot.h"
#include "../../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_shp.h"
#include "../../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_sta.h"
#include "../../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_tnr.h"
#include "../../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_vif.h"
#include "../../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_wdr0.h"
#include "../../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_wdr1.h"
#include "../../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_wdr2.h"
#include "../../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_xnr_pfc.h"
#include "../../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_xvr.h"
#include "../../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_yee00.h"
#include "../../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_yee01.h"
#include "../../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_yee02.h"
#include "../../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_yee10.h"
#include "../../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_yee11.h"
#include "../../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_yee12.h"
#include "../../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_yuv.h"
#include "../../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp0.h"
#include "../../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp1.h"
#include "../../../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp2.h"
#include "../../../../../isp/hal/infinity6c/pub/hal_isp.h"
#include "../../../../../isp/hal/infinity6c/pub/hal_isp_shadow.h"
#include "../../../../../mload/hal/infinity6c/inc/hal_mload.h"
#include "../../../../../isp/drv/pub/drv_isp_shadow.h"
#include "../../../../drv/pub/isp_3a_if.h"
#include "../../pub/mi_isp_iq_datatype.h"
#include "../../inc/camalgo/iq_regset.h"
#include "../../inc/camalgo/iq_shadow.h"
#include "../../inc/camalgo/iq_api.h"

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
        if (mod == IQ_OP_STOP)                                                              \
            return -1;                                                                      \
        if (mod == IQ_OP_TUN) {                                                             \
            IQ_PARSE_(handle, DBG_IQ_##BLK##_START, DBG_IQ_##BLK##_END,                     \
                      handle->iq.IQ_##BLK[0].data, iq_##BLK##_offset, sizeof(IQ_##BLK##_CFG)); \
            IQ_ITP_EnGet_(handle, DBG_IQ_##BLK##_START, DBG_IQ_##BLK##_END,                 \
                          DBG_IQ_ITP_##BLK, ENU_##BLK, IQ_ITP_##BLK);                       \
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
        int indL = (isoind == 0) ? 0 : isoind - 1;                                          \
                                                                                            \
        IQ_SET_PARSE(BLK, mod)                                                              \
        IQ_INTERPA_DOINTER_(handle, isoind, mod, DBG_IQ_##BLK##_START, DBG_IQ_##BLK##_END,  \
                            handle->iq_api20.IQ_##BLK[indL].data,                           \
                            handle->iq_api20.IQ_##BLK[isoind].data,                         \
                            handle->iq.IQ_##BLK[indL].data,                                 \
                            handle->iq.IQ_##BLK[isoind].data,                               \
                            handle->iq_sub.IQ_##BLK.data, iq_##BLK##_offset);               \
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

inline int IQ_Get_cfgcnt(int tag);
void IQ_Get_cfgdata(ISP_DBGBUF_HANDLE iq_dbg, int tag, MS_U8 *src, void *dst, int offset);
void IQ_Set_cfgdata(ISP_DBGBUF_HANDLE iq_dbg, int tag, void *src, MS_U8 *dst, int offset);
void IQ_PARSE_(iq_handle_t *handle, MS_U16 idStr, MS_U16 idEnd, MS_U8 *cfgData, MS_U16 *idOffset, MS_U16 cfgSize);
inline void IQ_ITP_EnGet_(iq_handle_t *handle, MS_U16 idStr, MS_U16 idEnd, DBG_TAG eDbgIqItp, IQ_BLK_ENUM eIqBlkEnum, IQ_ITP_NAME eIqItpName);
void IQ_INTERPA_DOINTER_(iq_handle_t *handle, MS_U8 isoind, MS_U8 mode, MS_U16 idStr, MS_U16 idEnd, MS_U8 *iqApi20IndLCfgData, MS_U8 *iqApi20CfgData, MS_U8 *iqIndLCfgData, MS_U8 *iqCfgData, MS_U8 *iqSubCfgData, MS_U16 *idOffset);
inline int IQ_CFG_Print(iq_handle_t *handle, MS_U8 blkid, MS_U8 isoind, MS_U8 paralev, MS_U8 mode);
inline int IQ_DoEffect(iq_handle_t *handle, IQ_BLK_ENUM id);
inline MS_U32 IQ_DOINTER_TEMP(iq_handle_t *handle, MS_U32 AutoValL, MS_U32 AutoValR, MS_U32 ManualVal, MS_U32 DefaultValue);
MS_U32 IQ_CCM_inter(MS_U32 showMSG, MS_U32 doInter, MS_U32 xin, MS_U32 xinL, MS_U32 xinR, MS_U32 yinL, MS_U32 yinR);
MS_BOOL IQ_CCM_multiplier(u16 *CcmL, u16 *CcmR, u16 *CcmOut);
int IQ_CCM_SaturctionCalc(IQ_CCM_CFG *ccm, MS_U16 *sat, MS_BOOL doCT);
int IQ_PARSE_CCM(iq_handle_t *handle, MS_U8 mode);
int IQ_INTERPA_CCM(iq_handle_t *handle, INTERPA_CCM_t *pInter, MS_U8 isoind, MS_U8 cctind, MS_U8 mode);
int IQ_DOINTER_CCM(iq_handle_t *handle, INTERPA_CCM_t *pInter, MS_U8 *doInter, IQ_CCM_CFG *para, ISP_DBGBUF_HANDLE iq_dbg);
int IQ_SET_CCM(iq_handle_t *handle, MS_U8 isoind, MS_U8 cctind, MS_U8 mode);
int IQ_INTERPA_HSV(iq_handle_t *handle, INTERPA_HSV_t *pInter, MS_U8 isoind, MS_U8 cctind, MS_U8 mode);
int IQ_DOINTER_HSV(iq_handle_t *handle, INTERPA_HSV_t *pInter, MS_U8 *doInter, IQ_HSV_CFG *para, ISP_DBGBUF_HANDLE iq_dbg);
int IQ_HSV_Update_Iqsub_ByIso(iq_handle_t *handle, INTERPA_HSV_t *pInter, MS_U8 isoind, MS_U8 cctind);
int IQ_SET_HSV(iq_handle_t *handle, MS_U8 isoind, MS_U8 cctind, MS_U8 mode);
int IQ_SET_INIT(iq_handle_t *handle, MS_U8 mode);
int IQ_PARSE_ITP(iq_handle_t *handle, MS_U8 mode);
inline int IQ_SET_ITP(iq_handle_t *handle, MS_U8 mode);
inline int IQ_Patch_DECOMP(iq_handle_t *handle);
int IQ_Patch_BNR(iq_handle_t *handle);
int IQ_Patch_NR3D_calc_noise_profile(iq_handle_t *handle, int id);
void IQ_Patch_NR3D_calc_motion_th_gain(iq_handle_t *handle, int id, int isoind);
int IQ_Patch_NR3D(iq_handle_t *handle);
int IQ_Patch_NR3D_P1(iq_handle_t *handle);
int IQ_Patch_FPN(iq_handle_t *handle);
int IQ_Patch_FPN_P1(iq_handle_t *handle);
int IQ_Patch_OBC(iq_handle_t *handle);
int IQ_Patch_OBC_P1(iq_handle_t *handle);
int IQ_Patch_GAMA_16to16_ISP(iq_handle_t *handle);
int IQ_Patch_GAMA_C2C_P1_ISP(iq_handle_t *handle);
int IQ_Patch_LSC(iq_handle_t *handle);
int IQ_Patch_LSC_P1(iq_handle_t *handle);
int IQ_Patch_ALSC(iq_handle_t *handle);
int IQ_Patch_ALSC_P1(iq_handle_t *handle);
inline int IQ_Patch_HDR(iq_handle_t *handle);
int IQ_Patch_GAMA_16to12(iq_handle_t *handle);
int IQ_Patch_DPC(iq_handle_t *handle);
int IQ_Patch_GE(iq_handle_t *handle);
int IQ_Patch_ANTICT(iq_handle_t *handle);
inline int IQ_Patch_RGBIR(iq_handle_t *handle);
int IQ_Patch_GAMA_12to16(iq_handle_t *handle);
int IQ_Patch_WDRLOC_calc_defog(iq_handle_t *handle);
int IQ_Patch_WDRLOC_calc_nr_th_gain(iq_handle_t *handle);
int IQ_Patch_WDRLOC(iq_handle_t *handle);
int IQ_Patch_SpikeNR(iq_handle_t *handle);
inline int IQ_Patch_SDC(iq_handle_t *handle);
inline int IQ_Patch_DM(iq_handle_t *handle);
inline int IQ_Patch_GAMA_C2A_ISP(iq_handle_t *handle);
inline int IQ_Patch_R2Y(iq_handle_t *handle);
inline int IQ_Patch_YC_CT(iq_handle_t *handle);
inline int IQ_Patch_DARK_SHADING(iq_handle_t *handle);
int IQ_Patch_NLM(iq_handle_t *handle);
inline int IQ_Patch_XNR(iq_handle_t *handle);
int IQ_Patch_ROI(iq_handle_t *handle);
int IQ_Patch_YEE(iq_handle_t *handle);
int IQ_Patch_YEE1(iq_handle_t *handle);
inline int IQ_Patch_SIIR(iq_handle_t *handle);
int IQ_Patch_ACLUT(iq_handle_t *handle);
inline int IQ_Patch_PFC(iq_handle_t *handle);
int IQ_Patch_GNR(iq_handle_t *handle);
int IQ_Patch_UVM(iq_handle_t *handle);
int IQ_Patch_WDRGBL(iq_handle_t *handle);
int IQ_Patch_LCE(iq_handle_t *handle);
int IQ_Patch_DLC(iq_handle_t *handle);
int IQ_Patch_UVC(iq_handle_t *handle);
int IQ_Patch_IXC(iq_handle_t *handle);
int IQ_Patch_FCC(iq_handle_t *handle);
int IQ_Patch_ACK(iq_handle_t *handle);
inline int IQ_Patch_ADJUV(iq_handle_t *handle);
int IQ_Patch_MXNR(iq_handle_t *handle);
inline int IQ_Patch_YUVGAMA(iq_handle_t *handle);
int IQ_Patch_YCUVM10(iq_handle_t *handle);
inline int IQ_Patch_COLORTRANS(iq_handle_t *handle);
int IQ_IP_Bypass_ALL(iq_handle_t *handle, MS_U8 IQ_Debug_Print_Flag, MS_U8 ENU_ID);
int IQ_Yuv2Bayer_Init(iq_handle_t *handle);
int IQ_Yuv2Bayer_UpdateIPStatus(iq_handle_t *handle, MS_U8 ip_ind);
int IQ_Yuv_Init(iq_handle_t *handle);
int IQ_Yuv_UpdateIPStatus(iq_handle_t *handle, MS_U8 ip_ind);
int hal_IQ_InitTriggerMode(iq_handle_t *handle);
int hal_IQ_InitIPstatus(iq_handle_t *handle);
int hal_IQ_SetNeMode(iq_handle_t *handle);
int hal_IQ_InitParameters(iq_handle_t *handle);
int hal_IQ_Set_INIT(iq_handle_t *handle);
int hal_IQ_Set_ALL(iq_handle_t *handle, MS_U8 ip_ind, MS_U8 isoind, MS_U8 mod);
int hal_DoIQ(iq_handle_t *handle);
int hal_DoIQPerFrame(iq_handle_t *handle);

inline int IQ_Get_cfgcnt(int tag)
{
    int cnt;

    if ((tag > DBG_VERSION_START && tag < DBG_VERSION_END) ||
        (tag > DBG_IQ_INIT_START && tag < DBG_IQ_INIT_END) ||
        (tag > DBG_IQ_DECOMP_START && tag < DBG_IQ_DECOMP_END) ||
        (tag > DBG_IQ_GAMA_16to12_START && tag < DBG_IQ_GAMA_16to12_END) ||
        (tag > DBG_IQ_SDC_START && tag < DBG_IQ_SDC_END) ||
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

void IQ_Get_cfgdata(ISP_DBGBUF_HANDLE iq_dbg, int tag, MS_U8 *src, void *dst, int offset)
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
            memcpy(dst, src, info.col);
            dst = (MS_U8 *)dst + offset;
        }
        break;
    case 10:
    case 11:
        for (i = 0; i < cnt; i++) {
            memcpy(dst, src, info.col * 2);
            dst = (MS_U8 *)dst + offset;
        }
        break;
    case 12:
    case 13:
        for (i = 0; i < cnt; i++) {
            memcpy(dst, src, info.col * 4);
            dst = (MS_U8 *)dst + offset;
        }
        break;
    case 15:
    case 16:
        for (i = 0; i < cnt; i++) {
            memcpy(dst, src + info.col * i, info.col);
            dst = (MS_U8 *)dst + offset;
        }
        break;
    case 17:
    case 18:
        for (i = 0; i < cnt; i++) {
            memcpy(dst, src + info.col * 2 * i, info.col * 2);
            dst = (MS_U8 *)dst + offset;
        }
        break;
    case 19:
    case 20:
        for (i = 0; i < cnt; i++) {
            memcpy(dst, src + info.col * 4 * i, info.col * 4);
            dst = (MS_U8 *)dst + offset;
        }
        break;
    default:
        break;
    }
}

void IQ_Set_cfgdata(ISP_DBGBUF_HANDLE iq_dbg, int tag, void *src, MS_U8 *dst, int offset)
{
    int i;
    iq_cfg_info info;

    cfg_getcfg_info_byenum(iq_dbg, tag, src, &info);
    switch (info.type) {
    case 0:
    case 1:
        *dst = *(MS_U8 *)src;
        break;
    case 2:
    case 3:
        *(MS_U16 *)dst = *(MS_U16 *)src;
        break;
    case 4:
    case 5:
        *(MS_U32 *)dst = *(MS_U32 *)src;
        break;
    case 8:
    case 9:
        memcpy(dst, src, info.col);
        break;
    case 10:
    case 11:
        memcpy(dst, src, info.col * 2);
        break;
    case 12:
    case 13:
        memcpy(dst, src, info.col * 4);
        break;
    case 15:
    case 16:
        for (i = 0; i < 16; i++) {
            memcpy(dst + info.col * i, src, info.col);
            src = (MS_U8 *)src + offset;
        }
        break;
    case 17:
    case 18:
        for (i = 0; i < 16; i++) {
            memcpy((MS_U16 *)dst + info.col * 2 * i, src, info.col * 2);
            src = (MS_U8 *)src + offset;
        }
        break;
    case 19:
    case 20:
        for (i = 0; i < 16; i++) {
            memcpy((MS_U32 *)dst + info.col * 4 * i, src, info.col * 4);
            src = (MS_U8 *)src + offset;
        }
        break;
    default:
        break;
    }
    cfg_setcfgbyenum(iq_dbg, tag, dst);
}

void IQ_PARSE_(iq_handle_t *handle, MS_U16 idStr, MS_U16 idEnd, MS_U8 *cfgData, MS_U16 *idOffset, MS_U16 cfgSize)
{
    int i;

    for (i = 0; i < idEnd - idStr - 1; i++)
        IQ_Get_cfgdata(handle->IqDbgBuf, idStr + 1 + i, handle->pCfgdata, cfgData + idOffset[i], cfgSize);
}

inline void IQ_ITP_EnGet_(iq_handle_t *handle, MS_U16 idStr, MS_U16 idEnd, DBG_TAG eDbgIqItp, IQ_BLK_ENUM eIqBlkEnum, IQ_ITP_NAME eIqItpName)
{
    int i;
    MS_U8 IP_size;
    iq_cfg_info info;
    MS_U8 *doInter;

    cfg_getcfg_info_byenum(handle->IqDbgBuf, eDbgIqItp, NULL, &info);
    IP_size = idEnd - idStr - 1;
    for (i = idStr; i <= idEnd; i++)
        handle->doIPInterp[i] = IQ_OFF;
    doInter = handle->iq_interp.interEn.data + iq_ITP_offset[eIqItpName];
    if (doInter[0] == 1) {
        for (i = 0; i < IP_size; i++)
            handle->doIPInterp[idStr + 1 + i] = doInter[i + 1];
    }
}

void IQ_INTERPA_DOINTER_(iq_handle_t *handle, MS_U8 isoind, MS_U8 mode, MS_U16 idStr, MS_U16 idEnd, MS_U8 *iqApi20IndLCfgData, MS_U8 *iqApi20CfgData, MS_U8 *iqIndLCfgData, MS_U8 *iqCfgData, MS_U8 *iqSubCfgData, MS_U16 *idOffset)
{
    iq_cfg_info info;
    int ItemS = idStr + 1;
    int ItemNo = idEnd - idStr - 1;
    int type;
    int j;
    int k;
    MS_U32 offset;
    int indL = (isoind == 0) ? 0 : isoind - 1;
    MS_U32 gL = handle->iq_info3a.GainTbl[indL];
    MS_U32 g = handle->iq_info3a.iq_step_now;
    MS_U32 gR = handle->iq_info3a.GainTbl[isoind];
    MS_U8 *pDataL;
    MS_U8 *pDataR;

    if (mode == IQ_OP_API20) {
        pDataL = iqApi20IndLCfgData;
        pDataR = iqApi20CfgData;
    } else {
        pDataL = iqIndLCfgData;
        pDataR = iqCfgData;
    }
    for (k = 0; k < ItemNo; k++) {
        cfg_getcfg_info_byenum(handle->IqDbgBuf, ItemS + k, NULL, &info);
        for (j = 0; j < info.col; j++) {
            type = IQ_PARAMETER_TYPE(info.type);
            offset = type * j + idOffset[k];
            IQ_INTER_ITEM(iqSubCfgData, handle->doIPInterp[ItemS + k], g, gL, gR, pDataL, pDataR)
        }
    }
}

inline int IQ_CFG_Print(iq_handle_t *handle, MS_U8 blkid, MS_U8 isoind, MS_U8 paralev, MS_U8 mode)
{
    return 0;
}

inline int IQ_DoEffect(iq_handle_t *handle, IQ_BLK_ENUM id)
{
    return 0;
}

inline MS_U32 IQ_DOINTER_TEMP(iq_handle_t *handle, MS_U32 AutoValL, MS_U32 AutoValR, MS_U32 ManualVal, MS_U32 DefaultValue)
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
        memcpy(pD, default_cct_thr, sizeof(default_cct_thr));
    } else {
        for (i = 0; i < 15; i++) {
            if (pD[i + 1] != 0) {
                if (pD[i] >= pD[i + 1]) {
                    memcpy(pD, default_cct_thr, sizeof(default_cct_thr));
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

int IQ_DOINTER_CCM(iq_handle_t *handle, INTERPA_CCM_t *pInter, MS_U8 *doInter, IQ_CCM_CFG *para, ISP_DBGBUF_HANDLE iq_dbg)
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
    MS_U8 i;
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

int IQ_INTERPA_HSV(iq_handle_t *handle, INTERPA_HSV_t *pInter, MS_U8 isoind, MS_U8 cctind, MS_U8 mode)
{
    MSTAR_IQ *iq = &handle->iq;
    API20_IQ_CFG *iq_api = &handle->iq_api20;
    IQ_AAA_INFO *iq3a = &handle->iq_info3a;
    MS_U32 indL = (isoind == 0) ? 0 : isoind - 1;
    MS_U32 cctL = (cctind > iq3a->cct_newLow) ? cctind - 1 : iq3a->cct_newLow;
    MS_U32 cctR2 = iq3a->cct_indm[cctind];
    MS_U32 cctL2 = iq3a->cct_indm[cctL];
    MS_U32 gain_R = iq3a->GainTbl[isoind];
    MS_U32 gain_L = iq3a->GainTbl[indL];
    MS_U32 gain = iq3a->iq_step_now;

    if (mode == IQ_OP_API20) {
        pInter->paraL = iq_api->IQ_HSV[cctL];
        pInter->paraR = iq_api->IQ_HSV[cctind];
    } else {
        pInter->paraL = iq->IQ_HSV[cctL2];
        pInter->paraR = iq->IQ_HSV[cctR2];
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

int IQ_DOINTER_HSV(iq_handle_t *handle, INTERPA_HSV_t *pInter, MS_U8 *doInter, IQ_HSV_CFG *para, ISP_DBGBUF_HANDLE iq_dbg)
{
    iq_cfg_info info;
    int ItemS = DBG_IQ_HSV_START + 1;
    int ItemNo = IQ_NUM(HSV);
    int type;
    int j;
    int k;
    MS_U32 offset;
    MS_S32 Tmp_L;
    MS_S32 Tmp_R;
    MS_U32 gL;
    MS_U32 g;
    MS_U32 gR;

    gL = pInter->CctArr[0];
    g = pInter->CctArr[1];
    gR = pInter->CctArr[2];
    for (k = 0; k < ItemNo; k++) {
        cfg_getcfg_info_byenum(iq_dbg, ItemS + k, NULL, &info);
        for (j = 0; j < info.col; j++) {
            type = IQ_PARAMETER_TYPE(info.type);
            offset = type * j + iq_HSV_offset[k];
            if (type == 2) {
                if (k == IQ_IDX(HSV, DBG_IQ_HSV_HUE_BY_HUE_TABLE_X)) {
                    Tmp_L = TwoComp2Int(*(MS_U16 *)(pInter->paraL.data + offset), 0xFF);
                    Tmp_R = TwoComp2Int(*(MS_U16 *)(pInter->paraR.data + offset), 0xFF);
                    *(MS_U16 *)(para->data + offset) =
                        IQ_para_interS(0, handle->doIPInterp[ItemS + k], g, gL, gR, Tmp_L, Tmp_R);
                } else if (k == IQ_IDX(HSV, DBG_IQ_HSV_LIG_BY_HUE_TABLE_X)) {
                    Tmp_L = TwoComp2Int(*(MS_U16 *)(pInter->paraL.data + offset), 0x3FF);
                    Tmp_R = TwoComp2Int(*(MS_U16 *)(pInter->paraR.data + offset), 0x3FF);
                    *(MS_U16 *)(para->data + offset) =
                        IQ_para_interS(0, handle->doIPInterp[ItemS + k], g, gL, gR, Tmp_L, Tmp_R);
                } else {
                    *(MS_U16 *)(para->data + offset) =
                        IQ_para_inter(0, handle->doIPInterp[ItemS + k], g, gL, gR,
                                      *(MS_U16 *)(pInter->paraL.data + offset), *(MS_U16 *)(pInter->paraR.data + offset));
                }
            } else {
                para->data[offset] = IQ_para_inter(0, handle->doIPInterp[ItemS + k], g, gL, gR,
                                                   pInter->paraL.data[offset], pInter->paraR.data[offset]);
            }
        }
    }
    return 0;
}

int IQ_HSV_Update_Iqsub_ByIso(iq_handle_t *handle, INTERPA_HSV_t *pInter, MS_U8 isoind, MS_U8 cctind)
{
    int j;
    MS_U32 isoind_L;
    MS_U32 gL_byIso;
    MS_U32 g_byIso;
    MS_U32 gR_byIso;
    MS_S32 HbyIso, HbyCct, SbyIso, SbyCct, YbyIso, YbyCct;
    MS_S32 SbySYbyIso, SbySYbyCct;
    MS_S32 H, S, Y, SY;
    IQ_HSV_CFG *para = &handle->iq_sub.IQ_HSV;
    MI_ISP_IQ_HsvParam_t *pL;
    MI_ISP_IQ_HsvParam_t *pR;
    MI_ISP_IQ_HsvParam_t *pM;

    isoind_L = (isoind == 0) ? 0 : isoind - 1;
    gL_byIso = pInter->GainArr[0];
    g_byIso = pInter->GainArr[1];
    gR_byIso = pInter->GainArr[2];
    if (handle->IQAPI20.HSV.bEnable == E_SS_IQ_TRUE) {
        pL = &handle->IQAPI20.HSV.stAuto.stParaAPI[isoind_L];
        pR = &handle->IQAPI20.HSV.stAuto.stParaAPI[isoind];
        pM = &handle->IQAPI20.HSV.stManual.stParaAPI;
        for (j = 0; j < 36; j++) {
            if (handle->IQAPI20.HSV.enOpType == E_SS_IQ_OP_TYP_AUTO) {
                HbyIso = IQ_para_interS(0, 1, g_byIso, gL_byIso, gR_byIso,
                                        IQ_CLIP(pL->s16HueByHueLut_ByIso[j], -127, 127),
                                        IQ_CLIP(pR->s16HueByHueLut_ByIso[j], -127, 127));
                HbyCct = TwoComp2Int(IQ_U16(*para, HSV, DBG_IQ_HSV_HUE_BY_HUE_TABLE_X)[j], 0xFF);
                SbyIso = IQ_para_inter(0, 1, g_byIso, gL_byIso, gR_byIso,
                                       IQ_MIN(pL->u16SatByHueLut_ByIso[j], 255),
                                       IQ_MIN(pR->u16SatByHueLut_ByIso[j], 255));
                SbyCct = IQ_U8(*para, HSV, DBG_IQ_HSV_SAT_BY_HUE_TABLE_X)[j];
                YbyIso = IQ_para_interS(0, 1, g_byIso, gL_byIso, gR_byIso,
                                        IQ_CLIP(pL->s16YByHueLut_ByIso[j], -511, 511),
                                        IQ_CLIP(pR->s16YByHueLut_ByIso[j], -511, 511));
                YbyCct = TwoComp2Int(IQ_U16(*para, HSV, DBG_IQ_HSV_LIG_BY_HUE_TABLE_X)[j], 0x3FF);
            } else {
                HbyIso = IQ_CLIP(pM->s16HueByHueLut_ByIso[j], -127, 127);
                HbyCct = IQ_CLIP(pM->s16HueByHueLut[j], -127, 127);
                SbyIso = IQ_MIN(pM->u16SatByHueLut_ByIso[j], 255);
                SbyCct = IQ_MIN(pM->u16SatByHueLut[j], 255);
                YbyIso = IQ_CLIP(pM->s16YByHueLut_ByIso[j], -511, 511);
                YbyCct = IQ_CLIP(pM->s16YByHueLut[j], -511, 511);
            }
            H = IQ_CLIP(HbyIso + HbyCct, -127, 127);
            S = IQ_CLIP((SbyIso * SbyCct) >> 7, 0, 255);
            Y = IQ_CLIP(YbyIso + YbyCct, -511, 511);
            IQ_U16(*para, HSV, DBG_IQ_HSV_HUE_BY_HUE_TABLE_X)[j] = H;
            IQ_U8(*para, HSV, DBG_IQ_HSV_SAT_BY_HUE_TABLE_X)[j] = S;
            IQ_U16(*para, HSV, DBG_IQ_HSV_LIG_BY_HUE_TABLE_X)[j] = Y;
        }
        for (j = 0; j < 9; j++) {
            if (handle->IQAPI20.HSV.enOpType == E_SS_IQ_OP_TYP_AUTO) {
                HbyIso = IQ_para_inter(0, 1, g_byIso, gL_byIso, gR_byIso,
                                       IQ_MIN(pL->u16HueBySatLut_ByIso[j], 255),
                                       IQ_MIN(pR->u16HueBySatLut_ByIso[j], 255));
                HbyCct = IQ_U8(*para, HSV, DBG_IQ_HSV_HUE_BY_SAT_TABLE_X)[j];
                SbyIso = IQ_para_interS(0, 1, g_byIso, gL_byIso, gR_byIso,
                                        IQ_CLIP(pL->s16SatBySatLut_ByIso[j], -511, 511),
                                        IQ_CLIP(pR->s16SatBySatLut_ByIso[j], -511, 511));
                SbyCct = TwoComp2Int(IQ_U16(*para, HSV, DBG_IQ_HSV_SAT_BY_SAT_TABLE_X)[j], 0x3FF);
                YbyIso = IQ_para_inter(0, 1, g_byIso, gL_byIso, gR_byIso,
                                       IQ_MIN(pL->u16YBySatLut_ByIso[j], 255),
                                       IQ_MIN(pR->u16YBySatLut_ByIso[j], 255));
                YbyCct = IQ_U8(*para, HSV, DBG_IQ_HSV_LIG_BY_SAT_TABLE_X)[j];
                SbySYbyIso = IQ_para_interS(0, 1, g_byIso, gL_byIso, gR_byIso,
                                            IQ_CLIP(pL->s16SatBySYLut_ByIso[j], -511, 511),
                                            IQ_CLIP(pR->s16SatBySYLut_ByIso[j], -511, 511));
                SbySYbyCct = TwoComp2Int(IQ_U16(*para, HSV, DBG_IQ_HSV_SAT_BY_SY_TABLE_X)[j], 0x3FF);
            } else {
                HbyIso = IQ_MIN(pM->u16HueBySatLut_ByIso[j], 255);
                HbyCct = IQ_MIN(pM->u16HueBySatLut[j], 255);
                SbyIso = IQ_CLIP(pM->s16SatBySatLut_ByIso[j], -511, 511);
                SbyCct = IQ_CLIP(pM->s16SatBySatLut[j], -511, 511);
                YbyIso = IQ_MIN(pM->u16YBySatLut_ByIso[j], 255);
                YbyCct = IQ_MIN(pM->u16YBySatLut[j], 255);
                SbySYbyIso = IQ_CLIP(pM->s16SatBySYLut_ByIso[j], -511, 511);
                SbySYbyCct = IQ_CLIP(pM->s16SatBySYLut[j], -511, 511);
            }
            H = IQ_CLIP((HbyIso * HbyCct) >> 7, 0, 255);
            S = IQ_CLIP(SbyIso + SbyCct, -511, 511);
            Y = IQ_CLIP((YbyIso * YbyCct) >> 7, 0, 255);
            SY = IQ_CLIP(SbySYbyIso + SbySYbyCct, -511, 511);
            IQ_U8(*para, HSV, DBG_IQ_HSV_HUE_BY_SAT_TABLE_X)[j] = H;
            IQ_U16(*para, HSV, DBG_IQ_HSV_SAT_BY_SAT_TABLE_X)[j] = S;
            IQ_U8(*para, HSV, DBG_IQ_HSV_LIG_BY_SAT_TABLE_X)[j] = Y;
            IQ_U16(*para, HSV, DBG_IQ_HSV_SAT_BY_SY_TABLE_X)[j] = SY;
        }
        for (j = 0; j < 9; j++) {
            if (handle->IQAPI20.HSV.enOpType == E_SS_IQ_OP_TYP_AUTO) {
                HbyIso = IQ_para_inter(0, 1, g_byIso, gL_byIso, gR_byIso,
                                       IQ_MIN(pL->u16HueByYLut_ByIso[j], 255),
                                       IQ_MIN(pR->u16HueByYLut_ByIso[j], 255));
                HbyCct = IQ_U8(*para, HSV, DBG_IQ_HSV_HUE_BY_LIG_TABLE_X)[j];
                SbyIso = IQ_para_inter(0, 1, g_byIso, gL_byIso, gR_byIso,
                                       IQ_MIN(pL->u16SatByYLut_ByIso[j], 255),
                                       IQ_MIN(pR->u16SatByYLut_ByIso[j], 255));
                SbyCct = IQ_U8(*para, HSV, DBG_IQ_HSV_SAT_BY_LIG_TABLE_X)[j];
                YbyIso = IQ_para_inter(0, 1, g_byIso, gL_byIso, gR_byIso,
                                       IQ_MIN(pL->u16YByYLut_ByIso[j], 255),
                                       IQ_MIN(pR->u16YByYLut_ByIso[j], 255));
                YbyCct = IQ_U8(*para, HSV, DBG_IQ_HSV_LIG_BY_LIG_TABLE_X)[j];
            } else {
                HbyIso = IQ_MIN(pM->u16HueByYLut_ByIso[j], 255);
                HbyCct = IQ_MIN(pM->u16HueByYLut[j], 255);
                SbyIso = IQ_MIN(pM->u16SatByYLut_ByIso[j], 255);
                SbyCct = IQ_MIN(pM->u16SatByYLut[j], 255);
                YbyIso = IQ_MIN(pM->u16YByYLut_ByIso[j], 255);
                YbyCct = IQ_MIN(pM->u16YByYLut[j], 255);
            }
            H = IQ_CLIP((HbyIso * HbyCct) >> 7, 0, 255);
            S = IQ_CLIP((SbyIso * SbyCct) >> 7, 0, 255);
            Y = IQ_CLIP((YbyIso * YbyCct) >> 7, 0, 255);
            IQ_U8(*para, HSV, DBG_IQ_HSV_HUE_BY_LIG_TABLE_X)[j] = H;
            IQ_U8(*para, HSV, DBG_IQ_HSV_SAT_BY_LIG_TABLE_X)[j] = S;
            IQ_U8(*para, HSV, DBG_IQ_HSV_LIG_BY_LIG_TABLE_X)[j] = Y;
        }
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
    IQ_DoEffect(handle, ENU_HSV);
    IQ_HSV_Update_Iqsub_ByIso(handle, &Inter, isoind, cctind);
    IQ_U8(iq_sub->IQ_HSV, HSV, DBG_IQ_HSV_LIG_GP_MIN_STRENGTH)[0] =
        (IQ_U8(iq_sub->IQ_HSV, HSV, DBG_IQ_HSV_LIG_GP_SLOPE)[0] == 63) ? 63 : 20;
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

inline int IQ_SET_ITP(iq_handle_t *handle, MS_U8 mode)
{
    unsigned int i;

    if (mode == IQ_OP_STOP)
        return -1;
    if (mode == IQ_OP_TUN)
        IQ_PARSE_ITP(handle, mode);
    handle->iq_interp.inter3a = 0;
    handle->iq_interp.inter3a_step = 194;
    for (i = 0; i < IQ_NUM(ITP); i++)
        handle->iq_interp.inter3a += handle->iq_interp.interEn.data[iq_ITP_offset[i]];
    IQ_ITP(handle, CCM)[0] = 1;
    IQ_ITP(handle, CCM)[DBG_IQ_CCM_COEFF - DBG_IQ_CCM_START] = 1;
    return 0;
}

inline int IQ_Patch_DECOMP(iq_handle_t *handle)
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
    ISPNoiseEst_t *para;
    MS_U8 i;
    IQ_AAA_INFO *iq3a = &handle->iq_info3a;
    MS_U32 indL = (isoind == 0) ? 0 : isoind - 1;
    MS_U32 sw_k1, sw_k1_x;
    MS_U32 sw_k2, sw_k2_x;
    MS_U8 md_th_by_y;
    MS_U8 md_gain_by_y;
    MS_U32 scaled_noise_mean;
    MS_U32 scaled_noise_std;
    IQNoiseEst_t *pNE;
    MS_U16 *ne_noise_mean_r, *ne_noise_mean_g, *ne_noise_mean_b;
    MS_U16 *ne_noise_std_r, *ne_noise_std_g, *ne_noise_std_b;
    MS_U16 *motion_th_r, *motion_th_g, *motion_th_b;
    MS_U16 *motion_th_r_x, *motion_th_g_x, *motion_th_b_x;
    MS_U16 *motion_gain_r, *motion_gain_g, *motion_gain_b;
    MS_U16 *motion_gain_r_x, *motion_gain_g_x, *motion_gain_b_x;
    MS_U8 ratio_R, ratio_L, ratio;
    IQ_NR3D_CFG *pNR3D = &handle->iq_sub.IQ_NR3D;

    if (id != 0)
        return;
    para = &handle->ne0;
    pNE = handle->IqInput->pNE0;
    if (handle->IqInput->nMode == IQ_MODE_HDR) {
        ne_noise_mean_r = IQ_U16(*pNR3D, NR3D, DBG_IQ_NR3D_NOISE_MEAN_R_HDR);
        ne_noise_mean_g = IQ_U16(*pNR3D, NR3D, DBG_IQ_NR3D_NOISE_MEAN_G_HDR);
        ne_noise_mean_b = IQ_U16(*pNR3D, NR3D, DBG_IQ_NR3D_NOISE_MEAN_B_HDR);
        ne_noise_std_r = IQ_U16(*pNR3D, NR3D, DBG_IQ_NR3D_NOISE_STD_R_HDR);
        ne_noise_std_g = IQ_U16(*pNR3D, NR3D, DBG_IQ_NR3D_NOISE_STD_G_HDR);
        ne_noise_std_b = IQ_U16(*pNR3D, NR3D, DBG_IQ_NR3D_NOISE_STD_B_HDR);
    } else {
        ne_noise_mean_r = IQ_U16(*pNR3D, NR3D, DBG_IQ_NR3D_NOISE_MEAN_R);
        ne_noise_mean_g = IQ_U16(*pNR3D, NR3D, DBG_IQ_NR3D_NOISE_MEAN_G);
        ne_noise_mean_b = IQ_U16(*pNR3D, NR3D, DBG_IQ_NR3D_NOISE_MEAN_B);
        ne_noise_std_r = IQ_U16(*pNR3D, NR3D, DBG_IQ_NR3D_NOISE_STD_R);
        ne_noise_std_g = IQ_U16(*pNR3D, NR3D, DBG_IQ_NR3D_NOISE_STD_G);
        ne_noise_std_b = IQ_U16(*pNR3D, NR3D, DBG_IQ_NR3D_NOISE_STD_B);
    }
    motion_th_r = IQ_U16(*pNR3D, NR3D, DBG_IQ_NR3D_MOTION_TH_R);
    motion_th_g = IQ_U16(*pNR3D, NR3D, DBG_IQ_NR3D_MOTION_TH_G);
    motion_th_b = IQ_U16(*pNR3D, NR3D, DBG_IQ_NR3D_MOTION_TH_B);
    motion_gain_r = IQ_U16(*pNR3D, NR3D, DBG_IQ_NR3D_MOTION_GAIN_R);
    motion_gain_g = IQ_U16(*pNR3D, NR3D, DBG_IQ_NR3D_MOTION_GAIN_G);
    motion_gain_b = IQ_U16(*pNR3D, NR3D, DBG_IQ_NR3D_MOTION_GAIN_B);
    motion_th_r_x = IQ_U16(*pNR3D, NR3D, DBG_IQ_NR3D_MOTION_TH_X_R);
    motion_th_g_x = IQ_U16(*pNR3D, NR3D, DBG_IQ_NR3D_MOTION_TH_X_G);
    motion_th_b_x = IQ_U16(*pNR3D, NR3D, DBG_IQ_NR3D_MOTION_TH_X_B);
    motion_gain_r_x = IQ_U16(*pNR3D, NR3D, DBG_IQ_NR3D_MOTION_GAIN_X_R);
    motion_gain_g_x = IQ_U16(*pNR3D, NR3D, DBG_IQ_NR3D_MOTION_GAIN_X_G);
    motion_gain_b_x = IQ_U16(*pNR3D, NR3D, DBG_IQ_NR3D_MOTION_GAIN_X_B);
    sw_k1 = IQ_U16(*pNR3D, NR3D, DBG_IQ_NR3D_SW_K1)[0];
    sw_k2 = IQ_U16(*pNR3D, NR3D, DBG_IQ_NR3D_SW_K2)[0];
    sw_k1_x = IQ_U16(*pNR3D, NR3D, DBG_IQ_NR3D_SW_K1_X)[0];
    sw_k2_x = IQ_U16(*pNR3D, NR3D, DBG_IQ_NR3D_SW_K2_X)[0];
    if (pNE->dummy0 == 0xdb01) {
        sw_k1 = pNE->dummy1 >> 8;
        sw_k2 = pNE->dummy1 & 0xFF;
    }
    if (handle->IQAPI20.DUMMY.enOpType == E_SS_IQ_OP_TYP_AUTO) {
        ratio_L = (handle->IQAPI20.DUMMY.stAuto.stParaAPI[indL].s16Dummy2[0] < 0) ?
                      64 : IQ_MIN(handle->IQAPI20.DUMMY.stAuto.stParaAPI[indL].s16Dummy2[0], 255);
        ratio_R = (handle->IQAPI20.DUMMY.stAuto.stParaAPI[isoind].s16Dummy2[0] < 0) ?
                      64 : IQ_MIN(handle->IQAPI20.DUMMY.stAuto.stParaAPI[isoind].s16Dummy2[0], 255);
        ratio = IQ_para_inter(0, 1, iq3a->iq_step_now, iq3a->GainTbl[indL], iq3a->GainTbl[isoind], ratio_L, ratio_R);
    } else {
        ratio = (handle->IQAPI20.DUMMY.stManual.stParaAPI.s16Dummy2[0] < 0) ?
                    64 : IQ_MIN(handle->IQAPI20.DUMMY.stManual.stParaAPI.s16Dummy2[0], 255);
    }
    for (i = 0; i < 12; i++) {
        md_th_by_y = IQ_para_inter(0, 1, iq3a->iq_step_now, iq3a->GainTbl[indL], iq3a->GainTbl[isoind],
                                   para->cal_motion_th[indL][i], para->cal_motion_th[isoind][i]);
        md_gain_by_y = IQ_para_inter(0, 1, iq3a->iq_step_now, iq3a->GainTbl[indL], iq3a->GainTbl[isoind],
                                     para->cal_motion_gain[indL][i], para->cal_motion_gain[isoind][i]);
        scaled_noise_mean = (ratio * sw_k1 * md_th_by_y * ne_noise_mean_r[i]) >> 17;
        motion_th_r[i] = IQ_MIN(scaled_noise_mean, 0x3FFF);
        scaled_noise_mean = (sw_k1 * md_th_by_y * ne_noise_mean_g[i]) >> 11;
        motion_th_g[i] = IQ_MIN(scaled_noise_mean, 0x3FFF);
        scaled_noise_mean = (ratio * sw_k1 * md_th_by_y * ne_noise_mean_b[i]) >> 17;
        motion_th_b[i] = IQ_MIN(scaled_noise_mean, 0x3FFF);
        scaled_noise_mean = (ratio * sw_k1_x * md_th_by_y * ne_noise_mean_r[i]) >> 17;
        motion_th_r_x[i] = IQ_MIN(scaled_noise_mean, 0x3FFF);
        scaled_noise_mean = (sw_k1_x * md_th_by_y * ne_noise_mean_g[i]) >> 11;
        motion_th_g_x[i] = IQ_MIN(scaled_noise_mean, 0x3FFF);
        scaled_noise_mean = (ratio * sw_k1_x * md_th_by_y * ne_noise_mean_b[i]) >> 17;
        motion_th_b_x[i] = IQ_MIN(scaled_noise_mean, 0x3FFF);
        scaled_noise_std = (ratio * sw_k2 * md_gain_by_y * ne_noise_std_r[i]) >> 17;
        motion_gain_r[i] = (scaled_noise_std > 4096) ? 1 : (4096 / IQ_MAX(scaled_noise_std, 1));
        scaled_noise_std = (sw_k2 * md_gain_by_y * ne_noise_std_g[i]) >> 11;
        motion_gain_g[i] = (scaled_noise_std > 4096) ? 1 : (4096 / IQ_MAX(scaled_noise_std, 1));
        scaled_noise_std = (ratio * sw_k2 * md_gain_by_y * ne_noise_std_b[i]) >> 17;
        motion_gain_b[i] = (scaled_noise_std > 4096) ? 1 : (4096 / IQ_MAX(scaled_noise_std, 1));
        scaled_noise_std = (ratio * sw_k2_x * md_gain_by_y * ne_noise_std_r[i]) >> 17;
        motion_gain_r_x[i] = (scaled_noise_std > 4096) ? 1 : (4096 / IQ_MAX(scaled_noise_std, 1));
        scaled_noise_std = (sw_k2_x * md_gain_by_y * ne_noise_std_g[i]) >> 11;
        motion_gain_g_x[i] = (scaled_noise_std > 4096) ? 1 : (4096 / IQ_MAX(scaled_noise_std, 1));
        scaled_noise_std = (ratio * sw_k2_x * md_gain_by_y * ne_noise_std_b[i]) >> 17;
        motion_gain_b_x[i] = (scaled_noise_std > 4096) ? 1 : (4096 / IQ_MAX(scaled_noise_std, 1));
    }
}

int IQ_Patch_NR3D(iq_handle_t *handle)
{
    MS_U8 isoind = handle->iq_info3a.iq_ind_now;
    MS_U8 i;
    MS_U8 u8NR3DRatio[2];
    IQ_NR3D_CFG *pNR3D = &handle->iq_sub.IQ_NR3D;

    if (handle->NR3D_CALI_NE_LOADED == IQ_OFF) {
        if (handle->IqInput->nMode == IQ_MODE_HDR) {
            MS_U8 node_tbl[11] = { 2, 2, 2, 3, 3, 4, 5, 5, 5, 5, 5 };

            for (i = 0; i < 11; i++)
                IQ_U8(*pNR3D, NR3D, DBG_IQ_NR3D_NPF_NODE_DIST)[i] = node_tbl[i];
        } else {
            MS_U8 node_tbl[11] = { 4, 3, 3, 3, 4, 4, 4, 4, 4, 5, 5 };

            for (i = 0; i < 11; i++)
                IQ_U8(*pNR3D, NR3D, DBG_IQ_NR3D_NPF_NODE_DIST)[i] = node_tbl[i];
        }
    }
    for (i = 0; i < 2; i++)
        u8NR3DRatio[i] = IQ_TEMP_RATIO(handle, u8NR3DRatio[i], 50);
    IQ_U8(*pNR3D, NR3D, DBG_IQ_NR3D_SW_K1)[0] =
        IQ_MIN(IQ_U8(*pNR3D, NR3D, DBG_IQ_NR3D_SW_K1)[0] * u8NR3DRatio[0] / 50, 255);
    IQ_U16(*pNR3D, NR3D, DBG_IQ_NR3D_SW_K2)[0] =
        IQ_MIN(IQ_U16(*pNR3D, NR3D, DBG_IQ_NR3D_SW_K2)[0] * u8NR3DRatio[1] / 50, 10230);
    if (handle->NR3D_CALI_NE_ENABLE != IQ_OFF)
        IQ_Patch_NR3D_calc_motion_th_gain(handle, 0, isoind);
    memcpy(handle->IQSUB_M2S, IQ_PTR(*pNR3D, NR3D, DBG_IQ_NR3D_HIST_UPDATE_PERIOD_M2S), sizeof(handle->IQSUB_M2S));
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

int IQ_Patch_OBC(iq_handle_t *handle)
{
    MS_S16 s16ObcOffset;
    IQ_OBC_CFG *pOBC = &handle->iq_sub.IQ_OBC;

    s16ObcOffset = IQ_TEMP_RATIO(handle, s16ObcOffset, 0);
    IQ_U16(*pOBC, OBC, DBG_IQ_OBC_R_OFST)[0] = IQ_CLIP(IQ_U16(*pOBC, OBC, DBG_IQ_OBC_R_OFST)[0] + s16ObcOffset, 0, 0xFFFF);
    IQ_U16(*pOBC, OBC, DBG_IQ_OBC_GR_OFST)[0] = IQ_CLIP(IQ_U16(*pOBC, OBC, DBG_IQ_OBC_GR_OFST)[0] + s16ObcOffset, 0, 0xFFFF);
    IQ_U16(*pOBC, OBC, DBG_IQ_OBC_GB_OFST)[0] = IQ_CLIP(IQ_U16(*pOBC, OBC, DBG_IQ_OBC_GB_OFST)[0] + s16ObcOffset, 0, 0xFFFF);
    IQ_U16(*pOBC, OBC, DBG_IQ_OBC_B_OFST)[0] = IQ_CLIP(IQ_U16(*pOBC, OBC, DBG_IQ_OBC_B_OFST)[0] + s16ObcOffset, 0, 0xFFFF);
    if (handle->AWBCalidata.bIsApplied == 1) {
        if (handle->AWBCalidata.uBrightnessCaliMode == 1) {
            IQ_U16(*pOBC, OBC, DBG_IQ_OBC_R_GAIN)[0] = IQ_U16(*pOBC, OBC, DBG_IQ_OBC_R_GAIN)[0] * handle->AWBCalidata.u32RRatio >> 10;
            IQ_U16(*pOBC, OBC, DBG_IQ_OBC_GR_GAIN)[0] = IQ_U16(*pOBC, OBC, DBG_IQ_OBC_GR_GAIN)[0] * handle->AWBCalidata.u32GRatio >> 10;
            IQ_U16(*pOBC, OBC, DBG_IQ_OBC_GB_GAIN)[0] = IQ_U16(*pOBC, OBC, DBG_IQ_OBC_GB_GAIN)[0] * handle->AWBCalidata.u32GRatio >> 10;
            IQ_U16(*pOBC, OBC, DBG_IQ_OBC_B_GAIN)[0] = IQ_U16(*pOBC, OBC, DBG_IQ_OBC_B_GAIN)[0] * handle->AWBCalidata.u32BRatio >> 10;
        } else {
            IQ_U16(*pOBC, OBC, DBG_IQ_OBC_R_GAIN)[0] =
                IQ_U16(*pOBC, OBC, DBG_IQ_OBC_R_GAIN)[0] * handle->AWBCalidata.u32GRatio / handle->AWBCalidata.u32RRatio;
            IQ_U16(*pOBC, OBC, DBG_IQ_OBC_B_GAIN)[0] =
                IQ_U16(*pOBC, OBC, DBG_IQ_OBC_B_GAIN)[0] * handle->AWBCalidata.u32GRatio / handle->AWBCalidata.u32BRatio;
        }
    }
    return 0;
}

int IQ_Patch_OBC_P1(iq_handle_t *handle)
{
    MS_S16 s16ObcOffset;
    IQ_OBC_P1_CFG *pOBC = &handle->iq_sub.IQ_OBC_P1;

    s16ObcOffset = IQ_TEMP_RATIO(handle, s16ObcOffset, 0);
    IQ_U16(*pOBC, OBC_P1, DBG_IQ_OBC_P1_R_OFST)[0] = IQ_CLIP(IQ_U16(*pOBC, OBC_P1, DBG_IQ_OBC_P1_R_OFST)[0] + s16ObcOffset, 0, 0xFFFF);
    IQ_U16(*pOBC, OBC_P1, DBG_IQ_OBC_P1_GR_OFST)[0] = IQ_CLIP(IQ_U16(*pOBC, OBC_P1, DBG_IQ_OBC_P1_GR_OFST)[0] + s16ObcOffset, 0, 0xFFFF);
    IQ_U16(*pOBC, OBC_P1, DBG_IQ_OBC_P1_GB_OFST)[0] = IQ_CLIP(IQ_U16(*pOBC, OBC_P1, DBG_IQ_OBC_P1_GB_OFST)[0] + s16ObcOffset, 0, 0xFFFF);
    IQ_U16(*pOBC, OBC_P1, DBG_IQ_OBC_P1_B_OFST)[0] = IQ_CLIP(IQ_U16(*pOBC, OBC_P1, DBG_IQ_OBC_P1_B_OFST)[0] + s16ObcOffset, 0, 0xFFFF);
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
        memcpy(&tbl, &handle->IQAPI20.LSC_CTRL.RatioByBv, sizeof(INTP_LUT_IQ));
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
    MSTAR_IQ_SUB *iq_sub = &handle->iq_sub;
    int i;
    MS_U32 cct_alsc = handle->iq_info3a.cct_ind_alsc_now;
    int nBV = handle->IqInput->nBV;
    MS_U8 RatioByBv;
    MS_U8 RRatioByCct, GRatioByCct, BRatioByCct;
    MS_U16 RRatioTotal, GRatioTotal, BRatioTotal;
    MS_U16 RGainOri, GGainOri, BGainOri, MinRGBGain, RMin, GMin, BMin;
    INTP_LUT_IQ tbl;

    handle->uALSCTblW = IQ_U8(iq_sub->IQ_ALSC, ALSC, DBG_IQ_ALSC_GTBL_WIDTH_M1)[0] + 1;
    handle->uALSCTblH = IQ_U8(iq_sub->IQ_ALSC, ALSC, DBG_IQ_ALSC_GTBL_HEIGHT_M1)[0] + 1;
    if (handle->IQAPI20.ALSC_CTRL.bEnable == E_SS_IQ_TRUE) {
        memcpy(&tbl, &handle->IQAPI20.ALSC_CTRL.RatioByBv, sizeof(INTP_LUT_IQ));
        RatioByBv = Interp_LUT_IQ(tbl, nBV);
        RRatioByCct = handle->IQAPI20.ALSC_CTRL.u8RRatioByCct[cct_alsc];
        GRatioByCct = handle->IQAPI20.ALSC_CTRL.u8GRatioByCct[cct_alsc];
        BRatioByCct = handle->IQAPI20.ALSC_CTRL.u8BRatioByCct[cct_alsc];
        RRatioTotal = (RatioByBv * RRatioByCct) >> 7;
        GRatioTotal = (RatioByBv * GRatioByCct) >> 7;
        BRatioTotal = (RatioByBv * BRatioByCct) >> 7;
        for (i = 0; i < handle->uALSCTblW * handle->uALSCTblH; i++) {
            RGainOri = IQ_U16(iq_sub->IQ_ALSC, ALSC, DBG_IQ_ALSC_R_GAIN_TABLE)[i];
            GGainOri = IQ_U16(iq_sub->IQ_ALSC, ALSC, DBG_IQ_ALSC_G_GAIN_TABLE)[i];
            BGainOri = IQ_U16(iq_sub->IQ_ALSC, ALSC, DBG_IQ_ALSC_B_GAIN_TABLE)[i];
            MinRGBGain = IQ_MIN(IQ_MIN(RGainOri, GGainOri), BGainOri);
            RMin = (RGainOri << 10) / MinRGBGain;
            GMin = (GGainOri << 10) / MinRGBGain;
            BMin = (BGainOri << 10) / MinRGBGain;
            if (RRatioTotal > 27)
                IQ_U16(iq_sub->IQ_ALSC, ALSC, DBG_IQ_ALSC_R_GAIN_TABLE)[i] =
                    RMin + ((RRatioTotal - 28) * (IQ_U16(iq_sub->IQ_ALSC, ALSC, DBG_IQ_ALSC_R_GAIN_TABLE)[i] - RMin) + 64) / 100;
            else
                IQ_U16(iq_sub->IQ_ALSC, ALSC, DBG_IQ_ALSC_R_GAIN_TABLE)[i] = RRatioTotal * (RMin - 1024) / 28 + 1024;
            if (GRatioTotal > 27)
                IQ_U16(iq_sub->IQ_ALSC, ALSC, DBG_IQ_ALSC_G_GAIN_TABLE)[i] =
                    GMin + ((GRatioTotal - 28) * (IQ_U16(iq_sub->IQ_ALSC, ALSC, DBG_IQ_ALSC_G_GAIN_TABLE)[i] - GMin) + 64) / 100;
            else
                IQ_U16(iq_sub->IQ_ALSC, ALSC, DBG_IQ_ALSC_G_GAIN_TABLE)[i] = GRatioTotal * (GMin - 1024) / 28 + 1024;
            if (BRatioTotal > 27)
                IQ_U16(iq_sub->IQ_ALSC, ALSC, DBG_IQ_ALSC_B_GAIN_TABLE)[i] =
                    BMin + ((BRatioTotal - 28) * (IQ_U16(iq_sub->IQ_ALSC, ALSC, DBG_IQ_ALSC_B_GAIN_TABLE)[i] - BMin) + 64) / 100;
            else
                IQ_U16(iq_sub->IQ_ALSC, ALSC, DBG_IQ_ALSC_B_GAIN_TABLE)[i] = BRatioTotal * (BMin - 1024) / 28 + 1024;
        }
    }
    return 0;
}

int IQ_Patch_ALSC_P1(iq_handle_t *handle)
{
    return 0;
}

inline int IQ_Patch_HDR(iq_handle_t *handle)
{
    return 0;
}

int IQ_Patch_GAMA_16to12(iq_handle_t *handle)
{
    MS_U8 isoind = handle->iq_info3a.iq_ind_now;
    IQ_AAA_INFO *iq3a = &handle->iq_info3a;
    MS_U32 indL = (isoind == 0) ? 0 : isoind - 1;
    MS_U32 gain_R, gain_L, gain;
    MS_U16 GammaIn_L, GammaIn_R, GammaIn;
    MS_U16 GammaOut_L, GammaOut_R, GammaOut;
    MS_U32 Slope;
    int j;
    IQ_GAMA_16to12_CFG *pSub = &handle->iq_sub.IQ_GAMA_16to12;
    IQ_GAMA_16to12_CFG *pIq = &handle->iq.IQ_GAMA_16to12[0];

    if (handle->IqInput->nMode == IQ_MODE_HDR) {
        IQ_U8(*pSub, GAMA_16to12, DBG_IQ_GAMA_16to12_EN)[0] = 1;
        for (j = 0; j < 15; j++) {
            IQ_U16(*pSub, GAMA_16to12, DBG_IQ_GAMA_16to12_IN)[j] = IQ_U16(*pIq, GAMA_16to12, DBG_IQ_GAMA_16to12_IN)[j];
            IQ_U16(*pSub, GAMA_16to12, DBG_IQ_GAMA_16to12_OUT)[j] = IQ_U16(*pIq, GAMA_16to12, DBG_IQ_GAMA_16to12_OUT)[j];
        }
        for (j = 0; j < 16; j++) {
            IQ_U16(*pSub, GAMA_16to12, DBG_IQ_GAMA_16to12_SLOPE)[j] =
                IQ_U16(*pIq, GAMA_16to12, DBG_IQ_GAMA_16to12_SLOPE)[j];
            IQ_U32(*pSub, GAMA_16to12, DBG_IQ_GAMA_16to12_DEGAMA_SLOPE)[j] =
                IQ_U32(*pIq, GAMA_16to12, DBG_IQ_GAMA_16to12_DEGAMA_SLOPE)[j];
        }
    } else if (handle->IQAPI20.DUMMY.bEnable == E_SS_IQ_TRUE) {
        gain_R = iq3a->GainTbl[isoind];
        gain_L = iq3a->GainTbl[indL];
        gain = iq3a->iq_step_now;
        IQ_U8(*pSub, GAMA_16to12, DBG_IQ_GAMA_16to12_EN)[0] = 1;
        GammaIn_L = handle->GammaIn[indL];
        GammaIn_R = handle->GammaIn[isoind];
        GammaOut_L = handle->GammaOut[indL];
        GammaOut_R = handle->GammaOut[isoind];
        GammaIn = IQ_para_inter(0, 1, gain, gain_L, gain_R, GammaIn_L, GammaIn_R);
        GammaOut = IQ_para_inter(0, 1, gain, gain_L, gain_R, GammaOut_L, GammaOut_R);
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
        Slope = 0x100000 / GammaOut;
        IQ_U32(*pSub, GAMA_16to12, DBG_IQ_GAMA_16to12_DEGAMA_SLOPE)[0] = Slope;
    } else {
        IQ_U8(*pSub, GAMA_16to12, DBG_IQ_GAMA_16to12_EN)[0] = 0;
    }
    return 0;
}

int IQ_Patch_DPC(iq_handle_t *handle)
{
    MS_U8 u8DynamicDPRatio;
    IQ_DPC_CFG *pDPC = &handle->iq_sub.IQ_DPC;

    u8DynamicDPRatio = IQ_TEMP_RATIO(handle, u8DynamicDPRatio, 50);
    IQ_U16(*pDPC, DPC, DBG_IQ_DPC_TH_R)[0] =
        IQ_CLIP(4095 - (4095 - IQ_U16(*pDPC, DPC, DBG_IQ_DPC_TH_R)[0]) * u8DynamicDPRatio / 50, 0, 4095);
    IQ_U16(*pDPC, DPC, DBG_IQ_DPC_TH_GR)[0] =
        IQ_CLIP(4095 - (4095 - IQ_U16(*pDPC, DPC, DBG_IQ_DPC_TH_GR)[0]) * u8DynamicDPRatio / 50, 0, 4095);
    IQ_U16(*pDPC, DPC, DBG_IQ_DPC_TH_GB)[0] =
        IQ_CLIP(4095 - (4095 - IQ_U16(*pDPC, DPC, DBG_IQ_DPC_TH_GB)[0]) * u8DynamicDPRatio / 50, 0, 4095);
    IQ_U16(*pDPC, DPC, DBG_IQ_DPC_TH_B)[0] =
        IQ_CLIP(4095 - (4095 - IQ_U16(*pDPC, DPC, DBG_IQ_DPC_TH_B)[0]) * u8DynamicDPRatio / 50, 0, 4095);
    return 0;
}

int IQ_Patch_GE(iq_handle_t *handle)
{
    return 0;
}

int IQ_Patch_ANTICT(iq_handle_t *handle)
{
    MS_U8 u8CrosstalkRatio;

    u8CrosstalkRatio = IQ_TEMP_RATIO(handle, u8CrosstalkRatio, 50);
    IQ_U8(handle->iq_sub.IQ_ANTICT, ANTICT, DBG_IQ_ANTICT_SFT)[0] =
        IQ_CLIP(31 - (31 - IQ_U8(handle->iq_sub.IQ_ANTICT, ANTICT, DBG_IQ_ANTICT_SFT)[0]) * u8CrosstalkRatio / 50, 0, 31);
    return 0;
}

inline int IQ_Patch_RGBIR(iq_handle_t *handle)
{
    if (handle->iq_info3a.IQ_ParaMode == IQ_PMOD_NIG &&
        IQ_U8(handle->iq_sub.IQ_RGBIR, RGBIR, DBG_IQ_RGBIR_EN)[0] != 0)
        memset(IQ_PTR(handle->iq_sub.IQ_RGBIR, RGBIR, DBG_IQ_RGBIR_OFT_R_RATIO_BY_Y), 0,
               iq_RGBIR_offset[IQ_IDX(RGBIR, DBG_IQ_RGBIR_OFT_CMP_RATIO)] -
                   iq_RGBIR_offset[IQ_IDX(RGBIR, DBG_IQ_RGBIR_OFT_R_RATIO_BY_Y)]);
    return 0;
}

int IQ_Patch_GAMA_12to16(iq_handle_t *handle)
{
    return 0;
}

int IQ_Patch_WDRLOC_calc_defog(iq_handle_t *handle)
{
    ISPHistX_t *hist;
    int i;
    int j;
    int k;
    MS_U16 u2fc_v[32];
    int knot_x;
    int hist_index;
    int hist_sum;
    int sum;
    int avg2w;
    int coef[4] = { 56, 50, 50, 0 };
    MS_U16 *in;
    MS_U16 out[32];
    MS_U16 hist_count;
    MS_U16 *pFC_Curve;
    MS_U8 *pFC_CurveSft;
    MS_U16 gamma[256];
    MS_U8 u8Strength;
    int v[7];
    MS_U64 nRemainder = 0;
    MSTAR_IQ_SUB *iq_sub = &handle->iq_sub;

    hist = handle->IqInput->hist1;
    if (handle->IqInput->nMode == IQ_MODE_HDR)
        return 0;
    if (handle->IQAPI20.DEFOG.bEnable != E_SS_IQ_TRUE || hist == NULL) {
        handle->IQAPI20.bDefogInited = 0;
        return 0;
    }
    if (handle->IQAPI20.DEFOG.enOpType == E_SS_IQ_OP_TYP_AUTO)
        u8Strength = handle->IQAPI20.DEFOG.stAuto.stParaAPI[handle->iq_info3a.iq_ind_now].u8Strength;
    else
        u8Strength = handle->IQAPI20.DEFOG.stManual.stParaAPI.u8Strength;
    pFC_CurveSft = IQ_U8(iq_sub->IQ_WDRLOC, WDRLOC, DBG_IQ_WDRLOC_FB_S);
    pFC_Curve = IQ_U16(iq_sub->IQ_WDRLOC, WDRLOC, DBG_IQ_WDRLOC_FB_V);
    memcpy(gamma, IQ_PTR(iq_sub->IQ_GAMA_C2A_ISP, GAMA_C2A_ISP, DBG_IQ_GAMA_C2A_ISP_LUT_G), sizeof(gamma));
    hist_index = 0;
    knot_x = 0;
    hist_sum = hist->u2HistY[0];
    hist_count = 0;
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
        j = j * 4096;
        u2fc_v[i] = (j == 0x100000) ? 4095 : (j >> 8);
    }
    in = u2fc_v;
    for (i = 0; i < 32; i++) {
        for (k = -1; k > -4; k--)
            v[3 + k] = (i + k < 0) ? in[0] : in[i + k];
        for (k = 1; k < 4; k++)
            v[3 + k] = (i + k > 31) ? in[31] : in[i + k];
        avg2w = (coef[0] * in[i] + coef[1] * (v[2] + v[4]) + coef[2] * (v[1] + v[5]) +
                 coef[3] * (v[0] + v[6]) + 128) >> 8;
        out[i] = IQ_CLIP(avg2w, 0, 4095);
    }
    if (handle->IQAPI20.bDefogInited == 0) {
        handle->IQAPI20.bDefogInited = 1;
        memcpy(handle->IQAPI20.u16WDRDefogBackup, out, sizeof(out));
    } else {
        for (i = 0; i < 32; i++)
            handle->IQAPI20.u16WDRDefogBackup[i] = (MS_U32)(handle->IQAPI20.u16WDRDefogBackup[i] * 9 + out[i] + 4) / 10;
    }
    for (i = 0; i < 31; i++)
        u2fc_v[i] = (handle->IQAPI20.u16WDRDefogBackup[i] * u8Strength + pFC_Curve[i] * (100 - u8Strength) + 50) / 100;
    sum = 1 << pFC_CurveSft[30];
    u2fc_v[31] = CamOsMathDivU64((MS_S64)(4095 - u2fc_v[30]) * sum,
                                 (MS_S32)IQ_MAX((MS_U32)(sum + 0xFFFF - knot_x), 1), &nRemainder);
    if (handle->IqInput->nMode == IQ_MODE_HDR)
        memcpy(IQ_PTR(iq_sub->IQ_WDRLOC, WDRLOC, DBG_IQ_WDRLOC_FB_V_HDR), u2fc_v, sizeof(u2fc_v));
    else
        memcpy(IQ_PTR(iq_sub->IQ_WDRLOC, WDRLOC, DBG_IQ_WDRLOC_FB_V), u2fc_v, sizeof(u2fc_v));
    return 0;
}

int IQ_Patch_WDRLOC_calc_nr_th_gain(iq_handle_t *handle)
{
    MS_U8 i;
    MS_U16 sw_k1;
    MS_U16 sw_k2;
    MS_U16 *NorR_Thd, *NorG_Thd, *NorB_Thd;
    MS_U16 *NorR_Gain, *NorG_Gain, *NorB_Gain;
    MS_U8 isoind = handle->iq_info3a.iq_ind_now;
    INTP_LUT_IQ WDRNoiseLevelMapping = { .u2NumOfPoints = 10 };
    IQ_WDRLOC_CFG *pWDR = &handle->iq_sub.IQ_WDRLOC;

    NorR_Thd = IQ_U16(*pWDR, WDRLOC, DBG_IQ_WDRLOC_NOSR_VTH);
    NorG_Thd = IQ_U16(*pWDR, WDRLOC, DBG_IQ_WDRLOC_NOSG_VTH);
    NorB_Thd = IQ_U16(*pWDR, WDRLOC, DBG_IQ_WDRLOC_NOSB_VTH);
    NorR_Gain = IQ_U16(*pWDR, WDRLOC, DBG_IQ_WDRLOC_NOSR_VGN);
    NorG_Gain = IQ_U16(*pWDR, WDRLOC, DBG_IQ_WDRLOC_NOSG_VGN);
    NorB_Gain = IQ_U16(*pWDR, WDRLOC, DBG_IQ_WDRLOC_NOSB_VGN);
    if (handle->IQAPI20.DUMMY.bEnable == E_SS_IQ_TRUE &&
        ((handle->IQAPI20.DUMMY.enOpType == E_SS_IQ_OP_TYP_AUTO &&
          handle->IQAPI20.DUMMY.stAuto.stParaAPI[isoind].s16Dummy1[1] != -1) ||
         (handle->IQAPI20.DUMMY.enOpType == E_SS_IQ_OP_TYP_MANUAL &&
          handle->IQAPI20.DUMMY.stManual.stParaAPI.s16Dummy1[1] != -1))) {
        MS_U8 c;
        MS_U8 nr_slp;
        MS_U16 knotx[10] = { 0, 1, 2, 4, 8, 16, 32, 64, 128, 256 };
        MS_U16 x[10];
        MS_U16 vr_nr_sigma_by_y[10];
        MS_U8 Nor_S[12] = { 0 };
        IQ_AAA_INFO *iq3a = &handle->iq_info3a;
        MS_U32 indL = (isoind == 0) ? 0 : isoind - 1;
        MS_U32 gain_R = iq3a->GainTbl[isoind];
        MS_U32 gain_L = iq3a->GainTbl[indL];
        MS_U32 gain = iq3a->iq_step_now;
        MS_U8 th_st100;
        MS_U8 th_end100;
        MS_U32 vr_nr_k0[3];
        MS_U32 x_cur;
        MS_U32 sigma;
        MS_U8 sft;
        MS_U32 th_xs;
        MS_U32 th_xe;
        MS_U32 slp;
        MS_U16 min_nr_sigma = 0xFFFF;
        MS_U8 s2[12] = { 8, 9, 10, 11, 12, 13, 14, 15, 15, 15, 15, 15 };

        if (handle->IQAPI20.DUMMY.enOpType == E_SS_IQ_OP_TYP_AUTO) {
            nr_slp = handle->IQAPI20.DUMMY.stAuto.stParaAPI[isoind].s16Dummy1[1];
            for (i = 0; i < 10; i++)
                vr_nr_sigma_by_y[i] =
                    IQ_para_inter(0, 1, gain, gain_L, gain_R,
                                  IQ_MAX(handle->IQAPI20.DUMMY.stAuto.stParaAPI[indL].s16Dummy1[2 + i], 1),
                                  IQ_MAX(handle->IQAPI20.DUMMY.stAuto.stParaAPI[isoind].s16Dummy1[2 + i], 1));
        } else {
            nr_slp = handle->IQAPI20.DUMMY.stManual.stParaAPI.s16Dummy1[1];
            for (i = 0; i < 10; i++)
                vr_nr_sigma_by_y[i] = IQ_MAX(handle->IQAPI20.DUMMY.stManual.stParaAPI.s16Dummy1[2 + i], 1);
        }
        if (nr_slp == 1) {
            th_st100 = 15;
            th_end100 = 180;
        } else if (nr_slp == 2) {
            th_st100 = 30;
            th_end100 = 150;
        } else {
            return 0;
        }
        vr_nr_k0[0] = handle->IqInput->nAwbRx1024;
        vr_nr_k0[1] = handle->IqInput->nAwbGx1024;
        vr_nr_k0[2] = handle->IqInput->nAwbBx1024;
        for (i = 0; i < 10; i++) {
            vr_nr_sigma_by_y[i] = (vr_nr_sigma_by_y[i] * vr_nr_k0[1]) >> 10;
            WDRNoiseLevelMapping.i4Y[i] = vr_nr_sigma_by_y[i];
            min_nr_sigma = IQ_MIN(min_nr_sigma, vr_nr_sigma_by_y[i]);
        }
        for (i = 0; i < 3; i++)
            vr_nr_k0[i] = (vr_nr_k0[i] << 10) / vr_nr_k0[1];
        sft = Ceil_Log2(min_nr_sigma);
        for (i = 0; i < 10; i++) {
            x[i] = knotx[i] << 4;
            WDRNoiseLevelMapping.i4X[i] = x[i];
        }
        for (c = 0; c < 3; c++) {
            for (i = 0; i < 10; i++) {
                x_cur = IQ_MIN((x[i] << 10) / vr_nr_k0[c], 4095);
                sigma = Interp_LUT_IQ(WDRNoiseLevelMapping, x_cur);
                sigma = IQ_MIN((sigma * vr_nr_k0[c]) >> 10, 65535);
                th_xs = IQ_MIN(sigma * th_st100 / 100, 4095);
                th_xe = sigma * th_end100 / 100;
                slp = ((0xFFFF << sft) >> 4) / (th_xe - th_xs);
                slp = IQ_MAX(slp, 1);
                switch (c) {
                case 1:
                    NorG_Thd[i] = th_xs;
                    NorG_Gain[i] = slp;
                    break;
                case 2:
                    NorB_Thd[i] = th_xs;
                    NorB_Gain[i] = slp;
                    break;
                default:
                    NorR_Thd[i] = th_xs;
                    NorR_Gain[i] = slp;
                    break;
                }
            }
        }
        for (i = 10; i < 13; i++) {
            NorR_Thd[i] = NorR_Thd[9];
            NorR_Gain[i] = NorR_Gain[9];
            NorG_Thd[i] = NorG_Thd[9];
            NorG_Gain[i] = NorG_Gain[9];
            NorB_Thd[i] = NorB_Thd[9];
            NorB_Gain[i] = NorB_Gain[9];
        }
        for (i = 0; i < 12; i++)
            Nor_S[i] = s2[i];
        memcpy(IQ_PTR(*pWDR, WDRLOC, DBG_IQ_WDRLOC_NOSR_S), Nor_S, sizeof(Nor_S));
        memcpy(IQ_PTR(*pWDR, WDRLOC, DBG_IQ_WDRLOC_NOSG_S), Nor_S, sizeof(Nor_S));
        memcpy(IQ_PTR(*pWDR, WDRLOC, DBG_IQ_WDRLOC_NOSB_S), Nor_S, sizeof(Nor_S));
        return 0;
    }
    sw_k1 = IQ_U16(*pWDR, WDRLOC, DBG_IQ_WDRLOC_SW_K1)[0];
    sw_k2 = IQ_U16(*pWDR, WDRLOC, DBG_IQ_WDRLOC_SW_K2)[0];
    for (i = 0; i < 13; i++) {
        NorR_Thd[i] = IQ_MIN((MS_U32)(NorR_Thd[i] * sw_k1) >> 7, 4095);
        NorG_Thd[i] = IQ_MIN((MS_U32)(NorG_Thd[i] * sw_k1) >> 7, 4095);
        NorB_Thd[i] = IQ_MIN((MS_U32)(NorB_Thd[i] * sw_k1) >> 7, 4095);
        NorR_Gain[i] = IQ_MIN((MS_U32)(NorR_Gain[i] * sw_k2) >> 7, 4095);
        NorG_Gain[i] = IQ_MIN((MS_U32)(NorG_Gain[i] * sw_k2) >> 7, 4095);
        NorB_Gain[i] = IQ_MIN((MS_U32)(NorB_Gain[i] * sw_k2) >> 7, 4095);
    }
    return 0;
}

int IQ_Patch_WDRLOC(iq_handle_t *handle)
{
    if (handle->IqInput->nMode == IQ_MODE_HDR && handle->doIPMode[ENU_WDRLOC] != IQ_OP_API20)
        IQ_U8(handle->iq_sub.IQ_WDRLOC, WDRLOC, DBG_IQ_WDRLOC_EN)[0] = 1;
    IQ_Patch_WDRLOC_calc_nr_th_gain(handle);
    IQ_Patch_WDRLOC_calc_defog(handle);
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

inline int IQ_Patch_SDC(iq_handle_t *handle)
{
    return 0;
}

inline int IQ_Patch_DM(iq_handle_t *handle)
{
    return 0;
}

inline int IQ_Patch_GAMA_C2A_ISP(iq_handle_t *handle)
{
    return 0;
}

inline int IQ_Patch_R2Y(iq_handle_t *handle)
{
    return 0;
}

inline int IQ_Patch_YC_CT(iq_handle_t *handle)
{
    return 0;
}

inline int IQ_Patch_DARK_SHADING(iq_handle_t *handle)
{
    return 0;
}

int IQ_Patch_NLM(iq_handle_t *handle)
{
    return 0;
}

inline int IQ_Patch_XNR(iq_handle_t *handle)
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
    MS_U8 u8SharpnessRatio[2];
    MS_U8 i;

    for (i = 0; i < 2; i++)
        u8SharpnessRatio[i] = IQ_TEMP_RATIO(handle, u8SharpnessRatio[i], 50);
    for (i = 0; i < 9; i++) {
        IQ_U8(handle->iq_sub.IQ_YEE1, YEE1, DBG_IQ_YEE1_SCALE_P)[i] =
            IQ_MIN(IQ_U8(handle->iq_sub.IQ_YEE1, YEE1, DBG_IQ_YEE1_SCALE_P)[i] * u8SharpnessRatio[0] / 50, 255);
        IQ_U8(handle->iq_sub.IQ_YEE1, YEE1, DBG_IQ_YEE1_SCALE_N)[i] =
            IQ_MIN(IQ_U8(handle->iq_sub.IQ_YEE1, YEE1, DBG_IQ_YEE1_SCALE_N)[i] * u8SharpnessRatio[1] / 50, 255);
    }
    return 0;
}

inline int IQ_Patch_SIIR(iq_handle_t *handle)
{
    return 0;
}

int IQ_Patch_ACLUT(iq_handle_t *handle)
{
    return 0;
}

inline int IQ_Patch_PFC(iq_handle_t *handle)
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

inline int IQ_Patch_ADJUV(iq_handle_t *handle)
{
    return 0;
}

int IQ_Patch_MXNR(iq_handle_t *handle)
{
    return 0;
}

inline int IQ_Patch_YUVGAMA(iq_handle_t *handle)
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

inline int IQ_Patch_COLORTRANS(iq_handle_t *handle)
{
    return 0;
}

int IQ_IP_Bypass_ALL(iq_handle_t *handle, MS_U8 IQ_Debug_Print_Flag, MS_U8 ENU_ID)
{
    switch (ENU_ID) {
    case ENU_DECOMP:
        IQ_U8(handle->iq_sub.IQ_DECOMP, DECOMP, DBG_IQ_DECOMP_EN)[0] = 0;
        IQ_IP_BYPASS(DECOMP)
        break;
    case ENU_NR3D:
        IQ_U8(handle->iq_sub.IQ_NR3D, NR3D, DBG_IQ_NR3D_STR)[0] = 0;
        IQ_IP_BYPASS(NR3D)
        break;
    case ENU_OBC:
        IQ_U8(handle->iq_sub.IQ_OBC, OBC, DBG_IQ_OBC_EN)[0] = 0;
        IQ_IP_BYPASS(OBC)
        break;
    case ENU_OBC_P1:
        IQ_U8(handle->iq_sub.IQ_OBC_P1, OBC_P1, DBG_IQ_OBC_P1_EN)[0] = 0;
        IQ_IP_BYPASS(OBC_P1)
        break;
    case ENU_LSC:
        IQ_U8(handle->iq_sub.IQ_LSC, LSC, DBG_IQ_LSC_EN)[0] = 0;
        IQ_IP_BYPASS(LSC)
        break;
    case ENU_ALSC:
        IQ_U8(handle->iq_sub.IQ_ALSC, ALSC, DBG_IQ_ALSC_EN)[0] = 0;
        IQ_IP_BYPASS(ALSC)
        break;
    case ENU_DPC:
        IQ_U8(handle->iq_sub.IQ_DPC, DPC, DBG_IQ_DPC_LIGHT_EN)[0] = 0;
        IQ_U8(handle->iq_sub.IQ_DPC, DPC, DBG_IQ_DPC_DARK_EN)[0] = 0;
        IQ_IP_BYPASS(DPC)
        break;
    case ENU_ANTICT:
        IQ_U8(handle->iq_sub.IQ_ANTICT, ANTICT, DBG_IQ_ANTICT_EN)[0] = 0;
        IQ_IP_BYPASS(ANTICT)
        break;
    case ENU_WDRLOC:
        IQ_U8(handle->iq_sub.IQ_WDRLOC, WDRLOC, DBG_IQ_WDRLOC_EN)[0] = 0;
        IQ_IP_BYPASS(WDRLOC)
        break;
    case ENU_SpikeNR:
        IQ_U8(handle->iq_sub.IQ_SpikeNR, SpikeNR, DBG_IQ_SpikeNR_EN)[0] = 0;
        IQ_IP_BYPASS(SpikeNR)
        break;
    case ENU_SDC:
        IQ_U8(handle->iq_sub.IQ_SDC, SDC, DBG_IQ_SDC_EN)[0] = 0;
        IQ_IP_BYPASS(SDC)
        break;
    case ENU_DM:
        IQ_U8(handle->iq_sub.IQ_DM, DM, DBG_IQ_DM_EN)[0] = 0;
        IQ_IP_BYPASS(DM)
        break;
    case ENU_CCM:
        IQ_U8(handle->iq_sub.IQ_CCM, CCM, DBG_IQ_CCM_EN)[0] = 0;
        IQ_IP_BYPASS(CCM)
        break;
    case ENU_HSV:
        IQ_U8(handle->iq_sub.IQ_HSV, HSV, DBG_IQ_HSV_EN)[0] = 0;
        IQ_IP_BYPASS(HSV)
        break;
    case ENU_GAMA_C2A_ISP:
        IQ_U8(handle->iq_sub.IQ_GAMA_C2A_ISP, GAMA_C2A_ISP, DBG_IQ_GAMA_C2A_ISP_EN)[0] = 0;
        IQ_IP_BYPASS(GAMA_C2A_ISP)
        break;
    case ENU_R2Y:
        IQ_U8(handle->iq_sub.IQ_R2Y, R2Y, DBG_IQ_R2Y_EN)[0] = 0;
        IQ_IP_BYPASS(R2Y)
        break;
    case ENU_XNR:
        IQ_U8(handle->iq_sub.IQ_XNR, XNR, DBG_IQ_XNR_EN)[0] = 0;
        IQ_IP_BYPASS(XNR)
        break;
    case ENU_YEE:
        IQ_U8(handle->iq_sub.IQ_YEE, YEE, DBG_IQ_YEE_EN)[0] = 0;
        IQ_IP_BYPASS(YEE)
        break;
    case ENU_SIIR:
        IQ_U8(handle->iq_sub.IQ_SIIR, SIIR, DBG_IQ_SIIR_EN)[0] = 0;
        IQ_IP_BYPASS(SIIR)
        break;
    case ENU_PFC:
        IQ_U8(handle->iq_sub.IQ_PFC, PFC, DBG_IQ_PFC_EN)[0] = 0;
        IQ_IP_BYPASS(PFC)
        break;
    case ENU_GNR:
        IQ_U8(handle->iq_sub.IQ_GNR, GNR, DBG_IQ_GNR_EN)[0] = 0;
        IQ_IP_BYPASS(GNR)
        break;
    case ENU_ADJUV:
        IQ_U8(handle->iq_sub.IQ_ADJUV, ADJUV, DBG_IQ_ADJUV_UV_BY_Y_EN)[0] = 0;
        IQ_U8(handle->iq_sub.IQ_ADJUV, ADJUV, DBG_IQ_ADJUV_UV_BY_S_OPT)[0] = 0;
        IQ_IP_BYPASS(ADJUV)
        break;
    case ENU_YUVGAMA:
        IQ_U8(handle->iq_sub.IQ_YUVGAMA, YUVGAMA, DBG_IQ_YUVGAMA_EN)[0] = 0;
        IQ_IP_BYPASS(YUVGAMA)
        break;
    case ENU_YCUVM10:
        IQ_U8(handle->iq_sub.IQ_YCUVM10, YCUVM10, DBG_IQ_YC10_EN)[0] = 0;
        IQ_IP_BYPASS(YCUVM10)
        break;
    case ENU_COLORTRANS:
        IQ_U8(handle->iq_sub.IQ_COLORTRANS, COLORTRANS, DBG_IQ_COLORTRANS_MIX_EN)[0] = 0;
        IQ_IP_BYPASS(COLORTRANS)
        break;
    case ENU_YEE1:
        IQ_U8(handle->iq_sub.IQ_YEE1, YEE, DBG_IQ_YEE_EN)[0] = 0;
        IQ_IP_BYPASS(YEE1)
        break;
    case ENU_DARK_SHADING:
        IQ_U8(handle->iq_sub.IQ_DARK_SHADING, DARK_SHADING, DBG_IQ_DARK_SHADING_EN)[0] = 0;
        IQ_IP_BYPASS(DARK_SHADING)
        break;
    case ENU_YC_CT:
        IQ_U16(handle->iq_sub.IQ_YC_CT, YC_CT, DBG_IQ_YC_CT_YUV422IN_Y_GAIN)[0] = 1024;
        IQ_U16(handle->iq_sub.IQ_YC_CT, YC_CT, DBG_IQ_YC_CT_YUV422IN_U_GAIN)[0] = 1024;
        IQ_U16(handle->iq_sub.IQ_YC_CT, YC_CT, DBG_IQ_YC_CT_YUV422IN_V_GAIN)[0] = 1024;
        IQ_U16(handle->iq_sub.IQ_YC_CT, YC_CT, DBG_IQ_YC_CT_YUV422IN_YOUT_OFT)[0] = 0;
        IQ_IP_BYPASS(YC_CT)
        break;
    default:
        break;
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

int IQ_Yuv2Bayer_UpdateIPStatus(iq_handle_t *handle, MS_U8 ip_ind)
{
    if (ip_ind == ENU_BNR || ip_ind == ENU_NR3D || ip_ind == ENU_WDRLOC || ip_ind == ENU_CCM ||
        ip_ind == ENU_HSV || ip_ind == ENU_GAMA_C2A_ISP || ip_ind == ENU_YEE || ip_ind == ENU_GNR ||
        ip_ind == ENU_YEE1) {
        if (handle->doIPMode[ip_ind] == IQ_OP_API20) {
            handle->doIPEn[ip_ind] = IQ_ON;
            if (ip_ind == ENU_NR3D)
                handle->pIQ_IQTrigger(handle, IQ_PA_SEL, ip_ind);
        } else {
            handle->doIPEn[ip_ind] = IQ_OFF;
            IQ_IP_Bypass_ALL(handle, 0, ip_ind);
        }
    } else {
        handle->doIPEn[ip_ind] = IQ_OFF;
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

int IQ_Yuv_UpdateIPStatus(iq_handle_t *handle, MS_U8 ip_ind)
{
    if (ip_ind == ENU_XNR || ip_ind == ENU_YEE || ip_ind == ENU_SIIR || ip_ind == ENU_GNR || ip_ind == ENU_UVM ||
        ip_ind == ENU_ADJUV || ip_ind == ENU_MXNR || ip_ind == ENU_YUVGAMA || ip_ind == ENU_YCUVM10 ||
        ip_ind == ENU_COLORTRANS || ip_ind == ENU_YEE1 || ip_ind == ENU_YC_CT) {
        if (handle->doIPMode[ip_ind] == IQ_OP_API20) {
            handle->doIPEn[ip_ind] = IQ_ON;
        } else {
            handle->doIPEn[ip_ind] = IQ_OFF;
            IQ_IP_Bypass_ALL(handle, 0, ip_ind);
        }
    } else {
        handle->doIPEn[ip_ind] = IQ_OFF;
    }
    return 0;
}

int hal_IQ_InitTriggerMode(iq_handle_t *handle)
{
    MS_S32 i;

    handle->doISOCnt = 0;
    handle->doCCTCnt = 0;
    handle->doIP[ENU_DECOMP] = IQ_PA_ISO;
    handle->doIP[ENU_NR3D] = IQ_PA_ISO;
    handle->doIP[ENU_OBC] = IQ_PA_ISO;
    handle->doIP[ENU_OBC_P1] = IQ_PA_ISO;
    handle->doIP[ENU_LSC] = IQ_PA_CCT;
    handle->doIP[ENU_ALSC] = IQ_PA_CCT;
    handle->doIP[ENU_HDR] = IQ_PA_ALL;
    handle->doIP[ENU_GAMA_16to12] = IQ_PA_ISO;
    handle->doIP[ENU_DPC] = IQ_PA_ISO;
    handle->doIP[ENU_ANTICT] = IQ_PA_ISO;
    handle->doIP[ENU_RGBIR] = IQ_PA_ISO;
    handle->doIP[ENU_WDRLOC] = IQ_PA_ISO;
    handle->doIP[ENU_SpikeNR] = IQ_PA_ISO;
    handle->doIP[ENU_SDC] = IQ_PA_ISO;
    handle->doIP[ENU_DM] = IQ_PA_ISO;
    handle->doIP[ENU_CCM] = IQ_PA_ALL;
    handle->doIP[ENU_HSV] = IQ_PA_ALL;
    handle->doIP[ENU_GAMA_C2A_ISP] = IQ_PA_ISO;
    handle->doIP[ENU_R2Y] = IQ_PA_ISO;
    handle->doIP[ENU_XNR] = IQ_PA_ISO;
    handle->doIP[ENU_YEE] = IQ_PA_ISO;
    handle->doIP[ENU_YEE1] = IQ_PA_ISO;
    handle->doIP[ENU_SIIR] = IQ_PA_ISO;
    handle->doIP[ENU_PFC] = IQ_PA_ALL;
    handle->doIP[ENU_GNR] = IQ_PA_ISO;
    handle->doIP[ENU_ADJUV] = IQ_PA_ISO;
    handle->doIP[ENU_YUVGAMA] = IQ_PA_ISO;
    handle->doIP[ENU_YCUVM10] = IQ_PA_ISO;
    handle->doIP[ENU_COLORTRANS] = IQ_PA_ISO;
    handle->doIP[ENU_DARK_SHADING] = IQ_PA_ISO;
    handle->doIP[ENU_YC_CT] = IQ_PA_ISO;
    handle->doIP[ENU_ITP] = IQ_PA_INIT;
    handle->doIP[ENU_IQINFO] = IQ_PA_INIT;
    handle->doIP[ENU_SHOWLUT] = IQ_PA_INIT;
    handle->doIP[ENU_INDTBL] = IQ_PA_INIT;
    handle->doIP[ENU_TEMPTURE] = IQ_PA_INIT;
    handle->doIP[ENU_PARAINTER] = IQ_PA_INIT;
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
    memset(handle->ne0.cal_motion_th, 64, sizeof(handle->ne0.cal_motion_th));
    memset(handle->ne0.cal_motion_gain, 64, sizeof(handle->ne0.cal_motion_gain));
    handle->bIsRetrigger = 0;
    handle->bIsYEEDbg = 0;
    handle->bIsHSVDbg = 0;
    handle->IQAPI20.bDefogInited = 0;
    if (handle->IqInput->nMode == IQ_MODE_YUV2BAYER)
        IQ_Yuv2Bayer_Init(handle);
    else if (handle->IqInput->nMode == IQ_MODE_YUV)
        IQ_Yuv_Init(handle);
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
    switch (ip_ind) {
    case ENU_DECOMP:
        IQ_SET_PARA_ONE(DECOMP, mod)
        break;
    case ENU_NR3D:
        IQ_SET_PARA_ISO(NR3D, isoind, mod)
        break;
    case ENU_OBC:
        IQ_SET_PARA_ISO(OBC, isoind, mod)
        break;
    case ENU_OBC_P1:
        IQ_SET_PARA_ISO(OBC_P1, isoind, mod)
        break;
    case ENU_LSC:
        IQ_SET_PARA_CCT(LSC, mod)
        break;
    case ENU_ALSC:
        IQ_SET_PARA_CCT(ALSC, mod)
        break;
    case ENU_HDR:
        IQ_SET_PARA_ISO(HDR, isoind, mod)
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
    case ENU_RGBIR:
        IQ_SET_PARA_ISO(RGBIR, isoind, mod)
        break;
    case ENU_WDRLOC:
        IQ_SET_PARA_ISO(WDRLOC, isoind, mod)
        break;
    case ENU_SpikeNR:
        IQ_SET_PARA_ISO(SpikeNR, isoind, mod)
        break;
    case ENU_SDC:
        IQ_SET_PARA_ONE(SDC, mod)
        break;
    case ENU_DM:
        IQ_SET_PARA_ISO(DM, isoind, mod)
        break;
    case ENU_CCM:
        IQ_SET_CCM(handle, isoind, cctind, mod);
        /* fall through */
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
    if (handle->IqInput->nMode == IQ_MODE_HDR)
        hal_IQ_Set_ALL(handle, ENU_HDR, isoind, handle->doIPMode[ENU_HDR]);
    return 0;
}

int hal_DoIQPerFrame(iq_handle_t *handle)
{
    MS_U8 isoind = handle->iq_info3a.iq_ind_now;
    MS_U8 APItrig;

    if (handle->nTotalGain_past != handle->IqInput->nTotalGain || handle->nIspGain_past != handle->IqInput->nIspGain ||
        handle->nIspGainHDR_past != handle->IqInput->nIspGainHDR) {
        hal_IQ_Set_ALL(handle, ENU_OBC, isoind, handle->doIPMode[ENU_OBC]);
        hal_IQ_Set_ALL(handle, ENU_OBC_P1, isoind, handle->doIPMode[ENU_OBC_P1]);
        hal_IQ_Set_ALL(handle, ENU_GAMA_16to12, isoind, handle->doIPMode[ENU_GAMA_16to12]);
    }
    APItrig = handle->IQAPI20.APITrigger.APICHK[E_API20_CCM];
    if (APItrig == 1)
        hal_IQ_Set_ALL(handle, ENU_NR3D, isoind, handle->doIPMode[ENU_NR3D]);
    else if (handle->doIPStatus[ENU_NR3D] != handle->frameCnt && handle->frameCnt != 0)
        IspRegSetNR3D(handle, &handle->iq_sub.IQ_NR3D);
    hal_IQ_Set_ALL(handle, ENU_WDRLOC, isoind, handle->doIPMode[ENU_WDRLOC]);
    if (handle->D3DCount != 0)
        handle->D3DCount--;
    *handle->pISPPosition = (handle->IQAPI20.DUMMY_EX.stManual.stParaAPI.s16DummyEx3 > 0) ? 1 : 0;
    if (handle->IQAPI20.APITrigger.APICHK[E_API20_CTG] == 1) {
        hal_IQ_API20_SET_ALL(handle, E_API20_CTG, isoind);
        IQ_SET_PARA_ISO(YCUVM10, isoind, handle->doIPMode[ENU_YCUVM10])
        handle->IQAPI20.APITrigger.APICHK[E_API20_CTG] = 0;
    }
    if (handle->IQAPI20.ADAPT_GMA.bEnable == E_SS_IQ_TRUE && handle->IQAPI20.GMA.bEnable == E_SS_IQ_TRUE) {
        hal_IQ_API20_SET_ALL(handle, E_API20_GMA, isoind);
        hal_IQ_Set_ALL(handle, ENU_GAMA_C2A_ISP, isoind, handle->doIPMode[ENU_GAMA_C2A_ISP]);
    }
    if (handle->IqInput->nBV > handle->PreBV + 10000 || handle->IqInput->nBV < handle->PreBV - 10000) {
        hal_IQ_Set_ALL(handle, ENU_ALSC, isoind, handle->doIPMode[ENU_ALSC]);
        handle->PreBV = handle->IqInput->nBV;
    }
    handle->nTotalGain_past = handle->IqInput->nTotalGain;
    handle->nIspGain_past = handle->IqInput->nIspGain;
    handle->nIspGainHDR_past = handle->IqInput->nIspGainHDR;
    handle->nShutter_past = handle->IqInput->nShutter;
    return 0;
}

