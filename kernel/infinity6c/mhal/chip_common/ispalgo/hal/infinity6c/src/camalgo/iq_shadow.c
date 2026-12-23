#include "../../../../drv/common/ispalgo_types.h"
#include "../../inc/camalgo/iq_apiset.h"
#include "cam_os_wrapper.h"
#include "../../../../drv/inc/camalgo/iq_utility.h"
#include "../../inc/camalgo/iq_struct.h"
#include "../../../../../../include/common/mhal_cmdq.h"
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
#include "../../inc/common/iq_reg_map.h"
#include "../../inc/camalgo/iq_shadow.h"

#ifndef MIN
#define MIN(a, b) (((a) < (b)) ? (a) : (b))
#endif
#ifndef MAX
#define MAX(a, b) (((a) > (b)) ? (a) : (b))
#endif
#ifndef MINMAX
#define MINMAX(v, a, b) (((v) < (a)) ? (a) : (((v) > (b)) ? (b) : (v)))
#endif

#define WDR_U8(ofs)  (handle->iq_sub.IQ_WDRLOC.data[ofs])
#define WDR_U16(ofs) (*(MS_U16 *)&handle->iq_sub.IQ_WDRLOC.data[ofs])
#define WDR_NIB4(ofs) \
    (WDR_U8(ofs) + (WDR_U8((ofs) + 1) << 4) + (WDR_U8((ofs) + 2) << 8) + (WDR_U8((ofs) + 3) << 12))
#define WDR_PACK0(v0, v1) ((v0) + ((v1) << 12))
#define WDR_PACK1(v1, v2) ((((v1) >> 4) & 0xFF) + ((v2) << 8))
#define WDR_PACK2(v2, v3) ((((v2) >> 8) & 0xF) + ((v3) << 4))

#define WDR_GROUP(tbl, n, ofs)                                                    \
    do {                                                                          \
        (tbl)[(n) + 0] = WDR_PACK0(WDR_U16(ofs), WDR_U16((ofs) + 2));             \
        (tbl)[(n) + 1] = WDR_PACK1(WDR_U16((ofs) + 2), WDR_U16((ofs) + 4));       \
        (tbl)[(n) + 2] = WDR_PACK2(WDR_U16((ofs) + 4), WDR_U16((ofs) + 6));       \
        (tbl)[(n) + 3] = 0;                                                       \
    } while (0)

#define WDR_GROUP_LAST(tbl, n, ofs)                                               \
    do {                                                                          \
        (tbl)[(n) + 0] = WDR_PACK0(WDR_U16(ofs), WDR_U16((ofs) + 2));             \
        (tbl)[(n) + 1] = WDR_PACK1(WDR_U16((ofs) + 2), WDR_U16((ofs) + 4));       \
        (tbl)[(n) + 2] = WDR_PACK2(WDR_U16((ofs) + 4), 0);                        \
        (tbl)[(n) + 3] = 0;                                                       \
    } while (0)

#define WDR_TBL0_HEAD(n, ofs)                                                                                              \
    do {                                                                                                                   \
        handle->MloadShd->Shd.i6c_wdr_tbl0[(n) + 0] = WDR_PACK0(WDR_U16(ofs), WDR_U8((ofs) + 2));                          \
        handle->MloadShd->Shd.i6c_wdr_tbl0[(n) + 1] = WDR_NIB4((ofs) + 3);                                                 \
        handle->MloadShd->Shd.i6c_wdr_tbl0[(n) + 2] = WDR_NIB4((ofs) + 7);                                                 \
        handle->MloadShd->Shd.i6c_wdr_tbl0[(n) + 3] = 0;                                                                   \
        handle->MloadShd->Shd.i6c_wdr_tbl0[(n) + 4] = WDR_U8((ofs) + 11) + (WDR_U8((ofs) + 12) << 4) +                     \
                                                      (WDR_U8((ofs) + 13) << 8) + (WDR_U16((ofs) + 14) << 12);             \
        handle->MloadShd->Shd.i6c_wdr_tbl0[(n) + 5] = WDR_PACK1(WDR_U16((ofs) + 14), WDR_U16((ofs) + 16));                 \
        handle->MloadShd->Shd.i6c_wdr_tbl0[(n) + 6] = WDR_PACK2(WDR_U16((ofs) + 16), WDR_U16((ofs) + 18));                 \
        handle->MloadShd->Shd.i6c_wdr_tbl0[(n) + 7] = 0;                                                                   \
        WDR_GROUP(handle->MloadShd->Shd.i6c_wdr_tbl0, (n) + 8, (ofs) + 20);                                                \
        WDR_GROUP(handle->MloadShd->Shd.i6c_wdr_tbl0, (n) + 12, (ofs) + 28);                                               \
    } while (0)

#define WDR_TBL0_33(n, ofs)                                                      \
    do {                                                                         \
        WDR_TBL0_HEAD(n, ofs);                                                   \
        WDR_GROUP(handle->MloadShd->Shd.i6c_wdr_tbl0, (n) + 16, (ofs) + 36);     \
        WDR_GROUP(handle->MloadShd->Shd.i6c_wdr_tbl0, (n) + 20, (ofs) + 44);     \
        WDR_GROUP(handle->MloadShd->Shd.i6c_wdr_tbl0, (n) + 24, (ofs) + 52);     \
        WDR_GROUP_LAST(handle->MloadShd->Shd.i6c_wdr_tbl0, (n) + 28, (ofs) + 60); \
    } while (0)

#define WDR_TBL0_20(n, ofs)                                                                                       \
    do {                                                                                                          \
        WDR_TBL0_HEAD(n, ofs);                                                                                    \
        handle->MloadShd->Shd.i6c_wdr_tbl0[(n) + 16] = WDR_PACK0(WDR_U16((ofs) + 36), WDR_U16((ofs) + 38));       \
        handle->MloadShd->Shd.i6c_wdr_tbl0[(n) + 17] = WDR_PACK1(WDR_U16((ofs) + 38), 0);                         \
    } while (0)

#define WDR_TBL1(ofs_s, ofs_v)                                                                                    \
    do {                                                                                                          \
        handle->MloadShd->Shd.i6c_wdr_tbl1[44] = WDR_NIB4((ofs_s) + 0);                                           \
        handle->MloadShd->Shd.i6c_wdr_tbl1[45] = WDR_NIB4((ofs_s) + 4);                                           \
        handle->MloadShd->Shd.i6c_wdr_tbl1[46] = WDR_NIB4((ofs_s) + 8);                                           \
        handle->MloadShd->Shd.i6c_wdr_tbl1[47] = 0;                                                               \
        handle->MloadShd->Shd.i6c_wdr_tbl1[48] = WDR_NIB4((ofs_s) + 12);                                          \
        handle->MloadShd->Shd.i6c_wdr_tbl1[49] = WDR_NIB4((ofs_s) + 16);                                          \
        handle->MloadShd->Shd.i6c_wdr_tbl1[50] = WDR_NIB4((ofs_s) + 20);                                          \
        handle->MloadShd->Shd.i6c_wdr_tbl1[51] = 0;                                                               \
        handle->MloadShd->Shd.i6c_wdr_tbl1[52] = WDR_NIB4((ofs_s) + 24);                                          \
        handle->MloadShd->Shd.i6c_wdr_tbl1[53] =                                                                  \
            WDR_U8((ofs_s) + 28) + (WDR_U8((ofs_s) + 29) << 4) + (WDR_U8((ofs_s) + 30) << 8);                     \
        handle->MloadShd->Shd.i6c_wdr_tbl1[54] = WDR_U16(ofs_v) << 4;                                             \
        handle->MloadShd->Shd.i6c_wdr_tbl1[55] = 0;                                                               \
        for (i = 0; i < 7; i++)                                                                                   \
            WDR_GROUP(handle->MloadShd->Shd.i6c_wdr_tbl1, 56 + i * 4, (ofs_v) + 2 + i * 8);                       \
        WDR_GROUP_LAST(handle->MloadShd->Shd.i6c_wdr_tbl1, 84, (ofs_v) + 58);                                     \
    } while (0)

void WriteRegs(ISP_DBGBUF_HANDLE iq_dbg, HalIspRegShadow_t *handle, HalIspRegShadowPerFrame_t *handle1, MS_U8 *src, MS_U32 tag);
int IspRegSetINIT(iq_handle_t *handle);
int IspRegSetDECOMP(iq_handle_t *handle, IQ_DECOMP_CFG *cfg);
inline int IspRegSetBNR(iq_handle_t *handle, IQ_BNR_CFG *cfg);
int IspRegSetNR3D(iq_handle_t *handle, IQ_NR3D_CFG *cfg);
int IspRegSetNR3D_P1(iq_handle_t *handle, IQ_NR3D_P1_CFG *cfg);
int IspRegSetFPN(iq_handle_t *handle, IQ_FPN_CFG *cfg);
int IspRegSetFPN_P1(iq_handle_t *handle, IQ_FPN_P1_CFG *cfg);
int IspRegSetOBC(iq_handle_t *handle, IQ_OBC_CFG *cfg);
int IspRegSetOBC_P1(iq_handle_t *handle, IQ_OBC_P1_CFG *cfg);
int IspRegSetGAMA_16to16_ISP(iq_handle_t *handle, IQ_GAMA_16to16_ISP_CFG *cfg);
int IspRegSetGAMA_C2C_P1_ISP(iq_handle_t *handle, IQ_GAMA_C2C_P1_ISP_CFG *cfg);
int IspRegSetLSC(iq_handle_t *handle, IQ_LSC_CFG *cfg);
int IspRegSetLSC_P1(iq_handle_t *handle, IQ_LSC_P1_CFG *cfg);
int IspRegSetALSC_MirrorFlipTbl(MS_U16 *src, MS_U16 *dst, IQ_ORIT orit_cur, MS_U8 tblW, MS_U8 tblH);
MS_S32 IspRegSetALSC_MirrorFlip(iq_handle_t *handle, char MirrorFlip);
int IspRegSetALSC(iq_handle_t *handle, IQ_ALSC_CFG *cfg);
int IspRegSetALSC_P1(iq_handle_t *handle, IQ_ALSC_P1_CFG *cfg);
int IspRegSetUVM(iq_handle_t *handle, IQ_UVM_CFG *cfg);
int IspRegSetDARK_SHADING(iq_handle_t *handle, IQ_DARK_SHADING_CFG *cfg);
int IspRegSetYC_CT(iq_handle_t *handle, IQ_YC_CT_CFG *cfg);
int IspRegSetHDR(iq_handle_t *handle, IQ_HDR_CFG *cfg);
int IspRegSetGAMA_16to12(iq_handle_t *handle, IQ_GAMA_16to12_CFG *cfg);
int IspRegSetDPC(iq_handle_t *handle, IQ_DPC_CFG *cfg);
int IspRegSetGE(iq_handle_t *handle, IQ_GE_CFG *cfg);
int IspRegSetANTICT(iq_handle_t *handle, IQ_ANTICT_CFG *cfg);
int IspRegSetRGBIR(iq_handle_t *handle, IQ_RGBIR_CFG *cfg);
int IspRegSetGAMA_12to16(iq_handle_t *handle, IQ_GAMA_12to16_CFG *cfg);
void IspRegSetWDRLOC_LocalSizeEX(HalIspRegShadowPerFrame_t *handle, u16 u16Width, u16 u16Height, u16 u16Bg1Num, u8 u8Bg2Num);
int IspRegSetWDRLOC(iq_handle_t *handle, IQ_WDRLOC_CFG *cfg);
int IspRegSetSpikeNR(iq_handle_t *handle, IQ_SpikeNR_CFG *cfg);
int IspRegSetSDC(iq_handle_t *handle, IQ_SDC_CFG *cfg);
int IspRegSetDM(iq_handle_t *handle, IQ_DM_CFG *cfg);
int IspRegSetCCM(iq_handle_t *handle, IQ_CCM_CFG *cfg);
int IspRegSetHSV(iq_handle_t *handle, IQ_HSV_CFG *cfg);
int IspRegSetGAMA_C2A_ISP(iq_handle_t *handle, IQ_GAMA_C2A_ISP_CFG *cfg);
int IspRegSetR2Y(iq_handle_t *handle, IQ_R2Y_CFG *cfg);
int IspRegSetNLM(iq_handle_t *handle, IQ_NLM_CFG *cfg);
int IspRegSetXNR(iq_handle_t *handle, IQ_XNR_CFG *cfg);
int IspRegSetYEE(iq_handle_t *handle, IQ_YEE_CFG *cfg);
int IspRegSetYEE1(iq_handle_t *handle, IQ_YEE1_CFG *cfg);
int IspRegSetSIIR(iq_handle_t *handle, IQ_SIIR_CFG *cfg);
int IspRegSetACLUT(iq_handle_t *handle, IQ_ACLUT_CFG *cfg);
int IspRegSetPFC(iq_handle_t *handle, IQ_PFC_CFG *cfg);
int IspRegSetGNR(iq_handle_t *handle, IQ_GNR_CFG *cfg);
int IspRegSetWDRGBL(iq_handle_t *handle, IQ_WDRGBL_CFG *cfg);
int IspRegSetLCE(iq_handle_t *handle, IQ_LCE_CFG *cfg);
int IspRegSetDLC(iq_handle_t *handle, IQ_DLC_CFG *cfg);
int IspRegSetUVC(iq_handle_t *handle, IQ_UVC_CFG *cfg);
int IspRegSetIXC(iq_handle_t *handle, IQ_IXC_CFG *cfg);
int IspRegSetFCC(iq_handle_t *handle, IQ_FCC_CFG *cfg);
int IspRegSetACK(iq_handle_t *handle, IQ_ACK_CFG *cfg);
int IspRegSetADJUV(iq_handle_t *handle, IQ_ADJUV_CFG *cfg);
int IspRegSetMXNR(iq_handle_t *handle, IQ_MXNR_CFG *cfg);
int IspRegSetYUVGAMA(iq_handle_t *handle, IQ_YUVGAMA_CFG *cfg);
int IspRegSetYCUVM10(iq_handle_t *handle, IQ_YCUVM10_CFG *cfg);
inline int IspRegSetROI(iq_handle_t *handle);
int IspRegSetCOLORTRANS(iq_handle_t *handle, IQ_COLORTRANS_CFG *cfg);
int IspMLoadSetFPN_DF(iq_handle_t *handle);
int IspMLoadSetFPN(iq_handle_t *handle);
int IspMLoadSetFPN_P1(iq_handle_t *handle);
int IspMLoadSetGAMA_16to16_ISP(iq_handle_t *handle);
int IspMLoadSetGAMA_C2C_P1_ISP(iq_handle_t *handle);
int IspMLoadSetALSC(iq_handle_t *handle);
int IspMLoadSetALSC_P1(iq_handle_t *handle);
int IspMLoadSetWDRLOC(iq_handle_t *handle);
int IspMLoadSetSDC(iq_handle_t *handle);
int IspMLoadSetGAMA_C2A_ISP(iq_handle_t *handle);
int IspMLoadSetROIGAMA(iq_handle_t *handle);
int IspMLoadSetYUVGAMA(iq_handle_t *handle);

Reginfo Regmap[1398] =
{
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x28, 0x03, 0x10},
    {0x28, 0x03, 0x300},
    {0x28, 0x03, 0xF000},
    {0x28, 0x30, 0x1},
    {0x28, 0x30, 0x1E},
    {0x16, 0x05, 0x1},
    {0x16, 0x05, 0x2},
    {0x16, 0x05, 0x4},
    {0x16, 0x05, 0x8},
    {0x16, 0x05, 0x10},
    {0x16, 0x05, 0x100},
    {0x16, 0x05, 0x200},
    {0x16, 0x05, 0x400},
    {0x16, 0x05, 0x800},
    {0x16, 0x05, 0x1000},
    {0x38, 0x03, 0x1},
    {0x38, 0x03, 0x10},
    {0x38, 0x03, 0x100},
    {0x38, 0x04, 0x1},
    {0x38, 0x04, 0x10},
    {0x38, 0x04, 0x100},
    {0x38, 0x05, 0x1},
    {0x38, 0x05, 0x10},
    {0x38, 0x06, 0x1},
    {0x38, 0x06, 0x10},
    {0x38, 0x06, 0x100},
    {0x39, 0x11, 0x1},
    {0x39, 0x11, 0x10},
    {0x39, 0x11, 0x100},
    {0x39, 0x12, 0x10},
    {0x39, 0x12, 0x100},
    {0x39, 0x13, 0x1},
    {0x39, 0x13, 0x10},
    {0x39, 0x14, 0x1},
    {0x39, 0x14, 0x10},
    {0x39, 0x14, 0x100},
    {0x33, 0x01, 0xFF},
    {0x33, 0x01, 0xFF00},
    {0x33, 0x02, 0xFF},
    {0x33, 0x02, 0xFF00},
    {0x33, 0x03, 0xFF},
    {0x33, 0x03, 0xFF00},
    {0x33, 0x04, 0xFF},
    {0x33, 0x04, 0xFF00},
    {0x33, 0x05, 0xFF},
    {0x33, 0x05, 0xFF00},
    {0x33, 0x06, 0xFF},
    {0x33, 0x06, 0xFF00},
    {0x33, 0x10, 0xFF},
    {0x33, 0x14, 0xFF},
    {0x33, 0x18, 0xFF},
    {0x33, 0x1C, 0xFF},
    {0x33, 0x20, 0xFF},
    {0x33, 0x24, 0xFF},
    {0x33, 0x28, 0xFF},
    {0x33, 0x30, 0xFF},
    {0x33, 0x38, 0xFF},
    {0x33, 0x3C, 0xFF},
    {0x33, 0x40, 0xFF},
    {0x33, 0x48, 0xFF},
    {0x33, 0x4B, 0x7},
    {0x33, 0x4B, 0x70},
    {0x33, 0x4B, 0x700},
    {0x33, 0x4B, 0x7000},
    {0x33, 0x4C, 0x7},
    {0x33, 0x4C, 0x70},
    {0x33, 0x4C, 0x700},
    {0x33, 0x4C, 0x7000},
    {0x33, 0x4D, 0x7},
    {0x33, 0x4D, 0x70},
    {0x33, 0x4D, 0x700},
    {0x33, 0x4D, 0x7000},
    {0x33, 0x4E, 0x7F},
    {0x33, 0x4E, 0x7F00},
    {0x33, 0x4F, 0x7F},
    {0x33, 0x4F, 0x7F00},
    {0x33, 0x50, 0x7F},
    {0x33, 0x50, 0x7F00},
    {0x33, 0x51, 0x7F},
    {0x33, 0x51, 0x7F00},
    {0x33, 0x52, 0x7F},
    {0x33, 0x52, 0x7F00},
    {0x33, 0x53, 0x7F},
    {0x33, 0x53, 0x7F00},
    {0x44, 0x02, 0xFF00},
    {0x44, 0x04, 0xFF00},
    {0x44, 0x18, 0xFF},
    {0x44, 0x24, 0xFF},
    {0x44, 0x4C, 0x700},
    {0x44, 0x4C, 0x7000},
    {0x44, 0x51, 0x7F},
    {0x44, 0x51, 0x7F00},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x11, 0x00, 0x1},
    {0x11, 0x01, 0xFFFF},
    {0x11, 0x02, 0xF},
    {0x11, 0x03, 0xFFFF},
    {0x11, 0x04, 0xFFFF},
    {0x11, 0x05, 0xF},
    {0x11, 0x06, 0xFFFF},
    {0x11, 0x07, 0xFFFF},
    {0x11, 0x08, 0xF},
    {0x11, 0x09, 0xFFFF},
    {0x11, 0x0A, 0xFFFF},
    {0x11, 0x0B, 0xF},
    {0x11, 0x0C, 0xFFFF},
    {0x11, 0x0D, 0xFFFF},
    {0x11, 0x0E, 0xF},
    {0x11, 0x0F, 0xFFFF},
    {0x11, 0x10, 0xFFFF},
    {0x11, 0x11, 0xF},
    {0x11, 0x12, 0xFFFF},
    {0x11, 0x13, 0xFFFF},
    {0x11, 0x14, 0xF},
    {0x11, 0x15, 0xFFFF},
    {0x11, 0x16, 0xFFFF},
    {0x11, 0x17, 0xF},
    {0x11, 0x18, 0xFFFF},
    {0x11, 0x19, 0xFFFF},
    {0x11, 0x1A, 0xF},
    {0x11, 0x1B, 0xFFFF},
    {0x11, 0x1C, 0xFFFF},
    {0x11, 0x1D, 0xF},
    {0x11, 0x1E, 0xFFFF},
    {0x11, 0x1F, 0xFFFF},
    {0x11, 0x20, 0xF},
    {0x11, 0x21, 0xFFFF},
    {0x11, 0x22, 0xFFFF},
    {0x11, 0x23, 0xF},
    {0x11, 0x24, 0xFFFF},
    {0x11, 0x25, 0xFFFF},
    {0x11, 0x26, 0xF},
    {0x11, 0x27, 0xFFFF},
    {0x11, 0x28, 0xFFFF},
    {0x11, 0x29, 0xF},
    {0x11, 0x2A, 0xFFFF},
    {0x11, 0x2B, 0xFFFF},
    {0x11, 0x2C, 0xF},
    {0x11, 0x2D, 0xFFFF},
    {0x11, 0x2E, 0xFFFF},
    {0x11, 0x2F, 0xFFFF},
    {0x11, 0x30, 0xFFFF},
    {0x11, 0x31, 0xFFFF},
    {0x11, 0x32, 0xFFFF},
    {0x11, 0x33, 0xFFFF},
    {0x11, 0x34, 0xFFFF},
    {0x11, 0x35, 0xFFFF},
    {0x11, 0x36, 0xFFFF},
    {0x11, 0x37, 0xFFFF},
    {0x11, 0x38, 0xFFFF},
    {0x11, 0x39, 0xFFFF},
    {0x11, 0x3A, 0xFFFF},
    {0x11, 0x3B, 0xFFFF},
    {0x11, 0x10, 0x3},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x14, 0x40, 0x1},
    {0x14, 0x40, 0x2},
    {0x14, 0x40, 0x4},
    {0x14, 0x40, 0x18},
    {0x14, 0x41, 0xFFF},
    {0x14, 0x42, 0xFFF},
    {0x14, 0x43, 0xFF},
    {0x14, 0x43, 0xFF00},
    {0x14, 0x44, 0xFF},
    {0x14, 0x4A, 0xFFF},
    {0x14, 0x4B, 0xFFF},
    {0x14, 0x4F, 0x7},
    {0x14, 0x4F, 0x30},
    {0x14, 0x50, 0xFF},
    {0x14, 0x60, 0xFF},
    {0x14, 0x6D, 0x1},
    {0x14, 0x6E, 0xFF},
    {0x14, 0x6F, 0xF},
    {0x14, 0x70, 0xFFFF},
    {0x14, 0x71, 0xFF},
    {0x14, 0x72, 0xF},
    {0x14, 0x73, 0xFFFF},
    {0x14, 0x74, 0xFF},
    {0x14, 0x75, 0xF},
    {0x14, 0x76, 0xFFFF},
    {0x14, 0x77, 0xFF},
    {0x14, 0x78, 0xF},
    {0x14, 0x79, 0xFFFF},
    {0x14, 0x7A, 0xFF},
    {0x14, 0x7B, 0xFF},
    {0x14, 0x7C, 0xFF},
    {0xFF, 0x00, 0x0},
    {0xFF, 0x00, 0x0},
    {0xFF, 0x00, 0x0},
    {0xFF, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x28, 0x03, 0x1},
    {0x28, 0x03, 0x8},
    {0x28, 0x03, 0x20},
    {0x28, 0x03, 0x40},
    {0x28, 0x03, 0x80},
    {0x28, 0x26, 0x1F},
    {0x28, 0x27, 0x3E0},
    {0x28, 0x20, 0x7F},
    {0x28, 0x31, 0xFF},
    {0x28, 0x3F, 0x3},
    {0x28, 0x3F, 0x4},
    {0x28, 0x3F, 0x10},
    {0x28, 0x3F, 0xF00},
    {0x28, 0x43, 0x38},
    {0x28, 0x47, 0xFF},
    {0x28, 0x4E, 0xFF00},
    {0x28, 0x56, 0xF},
    {0x28, 0x58, 0xF},
    {0x28, 0x5F, 0xFFF},
    {0x28, 0x60, 0x3FFF},
    {0x28, 0x61, 0x3FFF},
    {0x28, 0x62, 0x3FFF},
    {0x28, 0x63, 0x3FFF},
    {0x28, 0x64, 0xF},
    {0x28, 0x66, 0xF},
    {0x28, 0x68, 0x3},
    {0x28, 0x74, 0x1},
    {0x28, 0x75, 0xFF},
    {0x28, 0x76, 0xFF},
    {0x28, 0x77, 0xFF},
    {0x28, 0x78, 0xFFF},
    {0x28, 0x79, 0xFFF},
    {0x29, 0x00, 0x3FFF},
    {0x29, 0x0D, 0x3FFF},
    {0x29, 0x1A, 0x3FFF},
    {0x29, 0x27, 0x1FFF},
    {0x29, 0x34, 0x1FFF},
    {0x29, 0x41, 0x1FFF},
    {0x2A, 0x00, 0x3FFF},
    {0x2A, 0x0D, 0x3FFF},
    {0x2A, 0x1A, 0x3FFF},
    {0x2A, 0x27, 0x1FFF},
    {0x2A, 0x34, 0x1FFF},
    {0x2A, 0x41, 0x1FFF},
    {0x2A, 0x50, 0xFFF},
    {0x2A, 0x60, 0xF},
    {0x75, 0x30, 0x1},
    {0x75, 0x30, 0x2},
    {0x75, 0x31, 0x7F},
    {0x75, 0x31, 0x7F00},
    {0x75, 0x3C, 0x300},
    {0x75, 0x40, 0xFF},
    {0xFF, 0x64, 0x3FFF},
    {0xFF, 0x7C, 0x3FFF},
    {0xFF, 0x94, 0x3FFF},
    {0xFF, 0x00, 0x3FFF},
    {0xFF, 0x00, 0x3FFF},
    {0xFF, 0x00, 0x3FFF},
    {0xFF, 0x64, 0x3FFF},
    {0xFF, 0x7C, 0x3FFF},
    {0xFF, 0x94, 0x3FFF},
    {0xFF, 0x00, 0x3FFF},
    {0xFF, 0x00, 0x3FFF},
    {0xFF, 0x00, 0x3FFF},
    {0xFF, 0x00, 0xFF},
    {0xFF, 0x00, 0xFF},
    {0xFF, 0x00, 0xFF},
    {0xFF, 0x00, 0xFF},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x12, 0x00, 0x1},
    {0x12, 0x00, 0x2},
    {0x12, 0x01, 0xFFFF},
    {0x12, 0x02, 0xFFFF},
    {0x12, 0x03, 0xFFFF},
    {0x12, 0x04, 0xFFFF},
    {0x12, 0x05, 0x3FFF},
    {0x12, 0x06, 0x3FFF},
    {0x12, 0x07, 0x3FFF},
    {0x12, 0x08, 0x3FFF},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x13, 0x00, 0x1},
    {0x13, 0x00, 0x2},
    {0x13, 0x01, 0xFFFF},
    {0x13, 0x02, 0xFFFF},
    {0x13, 0x03, 0xFFFF},
    {0x13, 0x04, 0xFFFF},
    {0x13, 0x05, 0x3FFF},
    {0x13, 0x06, 0x3FFF},
    {0x13, 0x07, 0x3FFF},
    {0x13, 0x08, 0x3FFF},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x19, 0x00, 0x1},
    {0x19, 0x00, 0x2},
    {0x19, 0x01, 0x1FFF},
    {0x19, 0x02, 0x1FFF},
    {0x19, 0x03, 0x1F},
    {0x19, 0x04, 0xFF},
    {0x19, 0x05, 0x7FF},
    {0x19, 0x06, 0x7FF},
    {0x19, 0x10, 0x3FF},
    {0x19, 0x30, 0x3FF},
    {0x19, 0x50, 0x3FF},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x1D, 0x40, 0x1},
    {0x1D, 0x40, 0x2},
    {0x1D, 0x40, 0x4},
    {0x1D, 0x41, 0xFFF},
    {0x1D, 0x42, 0xFFF},
    {0x1D, 0x43, 0xFF},
    {0x1D, 0x43, 0xFF00},
    {0x1D, 0x44, 0xFF},
    {0x1D, 0x4A, 0xFFF},
    {0x1D, 0x4B, 0xFFF},
    {0x1D, 0x50, 0xFF},
    {0x1D, 0x60, 0xFF},
    {0xFF, 0x00, 0x0},
    {0xFF, 0x00, 0x0},
    {0xFF, 0x00, 0x0},
    {0xFF, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x1E, 0x00, 0x1},
    {0x1E, 0x00, 0x4},
    {0x1E, 0x00, 0x8},
    {0x1E, 0x00, 0x10},
    {0x1E, 0x00, 0x20},
    {0x1E, 0x00, 0x40},
    {0x1E, 0x00, 0x80},
    {0x1E, 0x00, 0x100},
    {0xFF, 0x00, 0x0},
    {0x1E, 0x01, 0x1FFF},
    {0x1E, 0x02, 0xFF},
    {0x1E, 0x02, 0xFF00},
    {0x1E, 0x06, 0x7FF},
    {0x1E, 0x06, 0x4000},
    {0x1E, 0x06, 0x8000},
    {0x1E, 0x07, 0xFFFF},
    {0x1E, 0x08, 0x1FFF},
    {0x1E, 0x09, 0x1FFF},
    {0x1E, 0x0A, 0x3},
    {0x1E, 0x0A, 0xC},
    {0x1E, 0x0B, 0x7FF},
    {0x1E, 0x2B, 0x1},
    {0x1E, 0x2B, 0x7000},
    {0x1E, 0x2B, 0xC0},
    {0x1E, 0x2C, 0x3FF},
    {0x1E, 0x2D, 0x3FF},
    {0x1E, 0x2E, 0xFFFF},
    {0x1E, 0x30, 0x3FFF},
    {0x1E, 0x42, 0xF},
    {0x1E, 0x44, 0x1FF},
    {0x1E, 0x4B, 0xF},
    {0x1E, 0x4D, 0x1FF},
    {0x1E, 0x54, 0xFFF},
    {0x1E, 0x55, 0xFFFF},
    {0x1E, 0x56, 0xFFFF},
    {0x1E, 0x57, 0xFFFF},
    {0x1E, 0x58, 0xFFFF},
    {0x1E, 0x59, 0xFFF},
    {0x1E, 0x5A, 0x3FFFF},
    {0x1E, 0x5C, 0x3FFFF},
    {0x1E, 0x5E, 0x3FFFF},
    {0x1E, 0x60, 0x3FFFF},
    {0x1E, 0x62, 0xFFF},
    {0x1E, 0x63, 0xFFF},
    {0x1E, 0x64, 0xFFF},
    {0x1E, 0x65, 0xFFF},
    {0x1E, 0x66, 0x3FFF},
    {0x1E, 0x67, 0x3FFF},
    {0x1E, 0x68, 0x3FFF},
    {0x1E, 0x69, 0x3FFF},
    {0x1E, 0x6A, 0xFFFF},
    {0x1E, 0x6B, 0xFFF},
    {0x1E, 0x6C, 0xFFF},
    {0x1E, 0x6D, 0xFFF},
    {0x1E, 0x6E, 0xFFF},
    {0x1E, 0x6F, 0x3FFF},
    {0x1E, 0x70, 0x3FFF},
    {0x1E, 0x71, 0x3FFF},
    {0x1E, 0x72, 0x3FFF},
    {0x1E, 0x73, 0xFFF},
    {0x1E, 0x74, 0x3FF},
    {0x1E, 0x75, 0x3FF},
    {0x1E, 0x76, 0xFFFF},
    {0x1F, 0x00, 0xF},
    {0x1F, 0x02, 0x1FF},
    {0x1F, 0x10, 0x3FF},
    {0x1F, 0x11, 0x1FF},
    {0x1F, 0x12, 0xF},
    {0x1F, 0x13, 0x1FF},
    {0x1F, 0x14, 0x1FF},
    {0x1F, 0x15, 0x1FF},
    {0x1F, 0x18, 0x7FF},
    {0x1F, 0x19, 0x7FF},
    {0x1F, 0x1A, 0x7FF},
    {0x1F, 0x1B, 0x7FF},
    {0x1F, 0x1C, 0x7FF},
    {0x1F, 0x1D, 0x7FF},
    {0x1F, 0x1E, 0x7FF},
    {0x1F, 0x1F, 0x7FF},
    {0x1F, 0x20, 0xF},
    {0x1F, 0x22, 0x1FF},
    {0x1F, 0x40, 0x1},
    {0x1F, 0x41, 0x3F},
    {0x1F, 0x41, 0x3F00},
    {0x1F, 0x42, 0xF},
    {0x1F, 0x44, 0xFF},
    {0x1F, 0x48, 0xF},
    {0x1F, 0x4A, 0xFF},
    {0x1F, 0x4E, 0x7},
    {0x1F, 0x50, 0xFF},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x20, 0x00, 0x1},
    {0x20, 0x01, 0xFFFF},
    {0x20, 0x10, 0xFFF},
    {0x20, 0x20, 0x7FF},
    {0x20, 0x30, 0xFFFFF},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x16, 0x00, 0x1},
    {0x16, 0x00, 0x6},
    {0x16, 0x00, 0x10},
    {0x16, 0x00, 0x20},
    {0x16, 0x00, 0x40},
    {0x16, 0x00, 0x100},
    {0x16, 0x01, 0xFFF},
    {0x16, 0x02, 0xFFF},
    {0x16, 0x03, 0xFFF},
    {0x16, 0x04, 0xFFF},
    {0x16, 0x08, 0xFF},
    {0x16, 0x09, 0xFFF},
    {0x16, 0x0A, 0xFF},
    {0x16, 0x0D, 0xFF},
    {0x16, 0x10, 0xFFF},
    {0x16, 0x11, 0xFFF},
    {0x16, 0x12, 0xFFF},
    {0x16, 0x13, 0xFFF},
    {0x16, 0x14, 0xFFF},
    {0x16, 0x15, 0xFFF},
    {0x16, 0x16, 0xFFF},
    {0x16, 0x17, 0xFFF},
    {0x16, 0x18, 0xFFF},
    {0x16, 0x19, 0xFFF},
    {0x16, 0x1A, 0xFFF},
    {0x16, 0x1F, 0x7FF},
    {0x16, 0x24, 0xFFFF},
    {0x16, 0x2A, 0xFFF},
    {0x16, 0x2F, 0x7FF},
    {0x16, 0x34, 0xFFFF},
    {0x16, 0x50, 0x1},
    {0x16, 0x50, 0x2},
    {0x16, 0x50, 0x4},
    {0x16, 0x50, 0x8},
    {0x16, 0x50, 0x10},
    {0x16, 0x50, 0x20},
    {0x16, 0x51, 0xF},
    {0x16, 0x53, 0xFFF},
    {0x16, 0x59, 0xFFF},
    {0x16, 0x5F, 0xFFF},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x17, 0x00, 0x1},
    {0x17, 0x00, 0x2},
    {0x17, 0x00, 0x4},
    {0x17, 0x04, 0xFF},
    {0x17, 0x05, 0xFF},
    {0x17, 0x06, 0xFFF},
    {0x17, 0x07, 0xF},
    {0x17, 0x08, 0xFF},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x18, 0x00, 0x1},
    {0x18, 0x00, 0x2},
    {0x18, 0x00, 0x4},
    {0x18, 0x00, 0x8},
    {0x18, 0x00, 0x10},
    {0x18, 0x00, 0x20},
    {0x18, 0x04, 0xF},
    {0x18, 0x04, 0xF},
    {0x18, 0x06, 0xFFF},
    {0x18, 0x0C, 0xFFF},
    {0x18, 0x12, 0xFFF},
    {0x18, 0x19, 0xFFF},
    {0x18, 0x19, 0xF000},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x15, 0x00, 0x1},
    {0x15, 0x01, 0xFFFF},
    {0x15, 0x10, 0xFFF},
    {0x15, 0x20, 0x7FF},
    {0x15, 0x30, 0xFFFFF},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x21, 0x00, 0x1},
    {0x21, 0x00, 0x2},
    {0x21, 0x00, 0xC},
    {0x21, 0x00, 0x40},
    {0x21, 0x00, 0x80},
    {0x21, 0x00, 0x400},
    {0x21, 0x00, 0x800},
    {0x21, 0x00, 0x1000},
    {0x21, 0x00, 0x2000},
    {0x21, 0x00, 0xC000},
    {0x21, 0x01, 0x1},
    {0x21, 0x01, 0x2},
    {0x21, 0x01, 0x4},
    {0x21, 0x01, 0x8},
    {0x21, 0x01, 0x10},
    {0x21, 0x01, 0x20},
    {0x21, 0x01, 0xFF00},
    {0x21, 0x02, 0xFFF},
    {0x21, 0x02, 0xC000},
    {0x21, 0x03, 0xFFF},
    {0x21, 0x03, 0xC000},
    {0x21, 0x04, 0xFF00},
    {0x21, 0x07, 0xFF},
    {0x21, 0x07, 0x7F00},
    {0x21, 0x08, 0xF},
    {0x21, 0x08, 0xF0},
    {0x21, 0x08, 0xF00},
    {0x21, 0x0C, 0x1},
    {0x21, 0x0C, 0x2},
    {0x21, 0x0C, 0x4},
    {0x21, 0x0C, 0xFF00},
    {0x21, 0x12, 0xFF},
    {0x21, 0x14, 0xFF},
    {0x21, 0x16, 0xFF},
    {0x21, 0x17, 0xFFF},
    {0x21, 0x18, 0xFFF},
    {0x21, 0x1A, 0x3FF},
    {0x21, 0x30, 0xFF},
    {0x21, 0x38, 0xFF},
    {0xFF, 0x00, 0x0},
    {0xFF, 0x00, 0x0},
    {0x22, 0x00, 0xFFF},
    {0x22, 0x09, 0xFFF},
    {0x22, 0x0A, 0xFFF},
    {0x22, 0x0B, 0x1FFF},
    {0x22, 0x0C, 0x1FFF},
    {0x22, 0x0D, 0x1F},
    {0x22, 0x0D, 0x1F00},
    {0x22, 0x0E, 0xFF},
    {0x22, 0x10, 0x1FF},
    {0x22, 0x20, 0x1FF},
    {0x23, 0x00, 0xF},
    {0x23, 0x00, 0xFF00},
    {0x23, 0x01, 0x1FF},
    {0x23, 0x02, 0x1FF},
    {0x23, 0x00, 0x7},
    {0x23, 0x00, 0x3F00},
    {0x23, 0x01, 0x1FF},
    {0x23, 0x02, 0x1FF},
    {0x23, 0x06, 0xFF},
    {0xFF, 0x00, 0x0},
    {0xFF, 0x00, 0x0},
    {0xFF, 0x00, 0x0},
    {0xFF, 0x00, 0x0},
    {0xFF, 0x00, 0x0},
    {0xFF, 0x00, 0x0},
    {0xFF, 0x00, 0x0},
    {0xFF, 0x00, 0x0},
    {0xFF, 0x00, 0x0},
    {0xFF, 0x00, 0x0},
    {0xFF, 0x00, 0x0},
    {0xFF, 0x00, 0x0},
    {0xFF, 0x00, 0x0},
    {0xFF, 0x00, 0x0},
    {0xFF, 0x00, 0x0},
    {0xFF, 0x00, 0x0},
    {0xFF, 0x00, 0x0},
    {0xFF, 0x00, 0x0},
    {0xFF, 0x00, 0x0},
    {0xFF, 0x00, 0x0},
    {0xFF, 0x00, 0x0},
    {0xFF, 0x00, 0x0},
    {0xFF, 0x00, 0x0},
    {0xFF, 0x00, 0x0},
    {0xFF, 0x00, 0x0},
    {0xFF, 0x00, 0x0},
    {0xFF, 0x00, 0x0},
    {0xFF, 0x00, 0x0},
    {0xFF, 0x00, 0x0},
    {0xFF, 0x00, 0x0},
    {0xFF, 0x00, 0x0},
    {0xFF, 0x00, 0x0},
    {0xFF, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x17, 0x20, 0x1},
    {0x17, 0x20, 0x2},
    {0x17, 0x21, 0xF},
    {0x17, 0x22, 0x3FF},
    {0x17, 0x23, 0x1F},
    {0x17, 0x24, 0x3FF},
    {0x17, 0x25, 0x7},
    {0x17, 0x26, 0x7},
    {0x17, 0x27, 0x7},
    {0x17, 0x28, 0x3FF},
    {0x17, 0x30, 0xFFF},
    {0x17, 0x35, 0x7FF},
    {0x17, 0x3A, 0xFFFF},
    {0x17, 0x40, 0xF},
    {0x17, 0x41, 0xFF},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x16, 0x6A, 0x1},
    {0x16, 0x6B, 0x1FF},
    {0x16, 0x6C, 0x1FFF},
    {0x16, 0x6D, 0x1FFF},
    {0x16, 0x6E, 0x1FFF},
    {0x16, 0x6F, 0x1FFF},
    {0xFF, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x25, 0x00, 0x1},
    {0x25, 0x00, 0x10},
    {0x25, 0x00, 0x100},
    {0x25, 0x00, 0x200},
    {0x25, 0x00, 0x400},
    {0x25, 0x00, 0x3000},
    {0x25, 0x00, 0x8000},
    {0x25, 0x01, 0xFFFF},
    {0x25, 0x02, 0x3F},
    {0x25, 0x03, 0x7F},
    {0x25, 0x04, 0x3F},
    {0x25, 0x05, 0x1},
    {0x25, 0x05, 0x3F00},
    {0x25, 0x06, 0xFF},
    {0x25, 0x07, 0xF},
    {0x25, 0x09, 0xFF},
    {0x25, 0x0D, 0xFF},
    {0x25, 0x11, 0xF},
    {0x25, 0x13, 0xFF},
    {0x25, 0x17, 0xFF},
    {0x25, 0x1B, 0x7},
    {0x25, 0x1C, 0xFF},
    {0x25, 0x1D, 0x1},
    {0x25, 0x1D, 0x2},
    {0x25, 0x1D, 0x4},
    {0x25, 0x1D, 0x70},
    {0x25, 0x1E, 0xFF},
    {0x25, 0x1F, 0x1F},
    {0x25, 0x20, 0x7},
    {0x25, 0x21, 0xFF},
    {0x25, 0x22, 0x1F},
    {0x25, 0x23, 0xF},
    {0x25, 0x24, 0xFF},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x38, 0x00, 0x1},
    {0x38, 0x08, 0x1FFF},
    {0xFF, 0x00, 0x0},
    {0xFF, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x38, 0x20, 0x1},
    {0x38, 0x20, 0x2},
    {0x38, 0x20, 0x4},
    {0x38, 0x20, 0x8},
    {0x38, 0x20, 0x30},
    {0x38, 0x20, 0xC0},
    {0x38, 0x20, 0x300},
    {0x38, 0x20, 0xC00},
    {0x38, 0x20, 0x3000},
    {0x38, 0x20, 0x4000},
    {0x38, 0x20, 0x8000},
    {0x38, 0x21, 0x1},
    {0x38, 0x21, 0x2},
    {0x38, 0x21, 0x4},
    {0x38, 0x21, 0x8},
    {0x38, 0x21, 0x10},
    {0x38, 0x21, 0x20},
    {0x38, 0x21, 0x40},
    {0x38, 0x21, 0x80},
    {0x38, 0x21, 0x100},
    {0x38, 0x21, 0x200},
    {0x38, 0x21, 0x400},
    {0x38, 0x21, 0x800},
    {0x38, 0x21, 0x1000},
    {0x38, 0x21, 0x2000},
    {0x38, 0x21, 0x4000},
    {0x38, 0x34, 0xFF},
    {0x38, 0x38, 0xFF},
    {0x38, 0x3D, 0xF},
    {0x38, 0x3F, 0xF},
    {0x38, 0x41, 0x3FF},
    {0x38, 0x41, 0xE000},
    {0x38, 0x42, 0xFF},
    {0x38, 0x54, 0x3FF},
    {0x38, 0x5D, 0x3FF},
    {0x38, 0x66, 0x3FF},
    {0x38, 0x6F, 0x3FF},
    {0x38, 0x78, 0xF},
    {0x38, 0x7A, 0x1FF},
    {0x38, 0x7A, 0xFC00},
    {0x38, 0x7B, 0xFF},
    {0x38, 0x7F, 0xFF00},
    {0x39, 0x40, 0xF},
    {0x39, 0x42, 0xF},
    {0x39, 0x44, 0x3FF},
    {0x39, 0x66, 0xFC00},
    {0x39, 0x67, 0xFC00},
    {0x39, 0x68, 0xFF},
    {0x39, 0x6C, 0xFF},
    {0x39, 0x71, 0xF},
    {0x39, 0x73, 0xF},
    {0x39, 0x75, 0x3F},
    {0x39, 0x75, 0xFF80},
    {0x39, 0x76, 0x3F},
    {0x39, 0x76, 0xFF80},
    {0x39, 0x77, 0x3F},
    {0x39, 0x77, 0xFF80},
    {0x39, 0x78, 0x3F},
    {0x39, 0x78, 0xFF00},
    {0x39, 0x79, 0x3FF},
    {0x39, 0x79, 0xF000},
    {0x39, 0x7A, 0x3F},
    {0x39, 0x7B, 0xFF},
    {0x39, 0x7A, 0xFF00},
    {0x39, 0x7B, 0xFF00},
    {0x38, 0x22, 0xFF},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x39, 0x00, 0x1},
    {0xFF, 0x00, 0xFFF},
    {0xFF, 0x00, 0xFFF},
    {0xFF, 0x00, 0xFFF},
    {0x39, 0x02, 0x1},
    {0x39, 0x03, 0x3FF},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x39, 0x10, 0x1},
    {0x39, 0x15, 0x1FFF},
    {0x39, 0x12, 0x1},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x33, 0x00, 0x1},
    {0x33, 0x00, 0x2},
    {0x33, 0x00, 0x4},
    {0x33, 0x00, 0x8},
    {0x33, 0x00, 0x10},
    {0x33, 0x00, 0x20},
    {0x33, 0x00, 0x80},
    {0x33, 0x00, 0x300},
    {0x33, 0x54, 0x7F},
    {0x33, 0x54, 0x7F00},
    {0x33, 0x55, 0x7F},
    {0x33, 0x55, 0x7F00},
    {0x33, 0x56, 0xF},
    {0x33, 0x57, 0xF},
    {0x33, 0x58, 0x3F},
    {0x33, 0x58, 0x3F00},
    {0x33, 0x59, 0x3F},
    {0x33, 0x59, 0x3F00},
    {0x33, 0x5A, 0x7F},
    {0x33, 0x5A, 0x7F00},
    {0x33, 0x5B, 0xF},
    {0x33, 0x5C, 0x3F},
    {0x33, 0x5C, 0x3F00},
    {0x33, 0x60, 0x1FF},
    {0x33, 0x70, 0x1FF},
    {0x34, 0x00, 0xFF},
    {0x34, 0x01, 0x1F00},
    {0x34, 0x02, 0x3},
    {0x34, 0x03, 0xFF},
    {0x34, 0x04, 0x1F00},
    {0x34, 0x05, 0x3},
    {0x34, 0x06, 0x1FF},
    {0x34, 0x08, 0x1FF},
    {0x34, 0x0A, 0x1FF},
    {0x34, 0x0C, 0x1FF},
    {0x34, 0x0E, 0xF},
    {0x34, 0x0F, 0x1FF},
    {0x34, 0x18, 0xFF},
    {0x34, 0x20, 0x3FF},
    {0x34, 0x30, 0xFF},
    {0x34, 0x36, 0xF},
    {0x34, 0x37, 0x1F00},
    {0x34, 0x38, 0xFF},
    {0x34, 0x3B, 0xFF},
    {0x34, 0x40, 0xF},
    {0x34, 0x42, 0xFF},
    {0x34, 0x46, 0xF},
    {0x34, 0x48, 0xFF},
    {0x34, 0x4C, 0xF},
    {0x34, 0x4E, 0xFF},
    {0x34, 0x60, 0xF},
    {0x34, 0x62, 0x3FF},
    {0x34, 0x69, 0x7FF},
    {0x34, 0x70, 0xF},
    {0x34, 0x72, 0x3FF},
    {0x34, 0x79, 0x7FF},
    {0x35, 0x00, 0xFF},
    {0x35, 0x05, 0xFF},
    {0x35, 0x0A, 0x3FF},
    {0x35, 0x10, 0xFF},
    {0x35, 0x18, 0xFF},
    {0x35, 0x1E, 0x1FFF},
    {0x35, 0x1F, 0x1FFF},
    {0x35, 0x20, 0x7FF},
    {0x35, 0x21, 0x7FF},
    {0x35, 0x23, 0xF},
    {0x35, 0x25, 0xFF},
    {0x35, 0x28, 0xF},
    {0x35, 0x2A, 0x3FF},
    {0x35, 0x31, 0x7FF},
    {0x35, 0x38, 0x7FF},
    {0x35, 0x41, 0x7FF},
    {0x35, 0x4A, 0xF},
    {0x35, 0x4C, 0xF},
    {0x35, 0x4E, 0xFF},
    {0x35, 0x52, 0xFF},
    {0x35, 0x56, 0xFF},
    {0x35, 0x5E, 0xF},
    {0x35, 0x5E, 0xF0},
    {0x35, 0x60, 0xFF},
    {0x35, 0x68, 0xFF},
    {0x35, 0x70, 0xFF},
    {0x35, 0x76, 0xF},
    {0x35, 0x78, 0xFF},
    {0x3C, 0x00, 0x2},
    {0x3C, 0x00, 0x4},
    {0x3C, 0x00, 0x8},
    {0x3C, 0x00, 0x10},
    {0x3C, 0x10, 0xFF},
    {0x3C, 0x14, 0xF},
    {0x3C, 0x17, 0xFF},
    {0x3C, 0x23, 0x7F},
    {0x3C, 0x24, 0x1FFF},
    {0x3C, 0x25, 0x3FF},
    {0x3C, 0x26, 0x3FF},
    {0x3C, 0x27, 0xFF},
    {0x3C, 0x28, 0xF},
    {0x3C, 0x2A, 0xFF},
    {0x3C, 0x30, 0xFFF},
    {0x3C, 0x39, 0xFFF},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x3D, 0x00, 0x1},
    {0x3D, 0x04, 0x3FF},
    {0x3D, 0x05, 0x3FF},
    {0x3D, 0x06, 0x3FF},
    {0x3D, 0x07, 0x3FF},
    {0x3D, 0x08, 0x3FF},
    {0x3D, 0x09, 0x3FF},
    {0x3D, 0x0A, 0x3FF},
    {0x3D, 0x0B, 0x3FF},
    {0x3D, 0x0C, 0x3FF},
    {0x3D, 0x0D, 0x3FF},
    {0x3D, 0x10, 0x3},
    {0x3D, 0x12, 0x3FF},
    {0x3D, 0x13, 0xF},
    {0x3D, 0x16, 0x7F},
    {0x3D, 0x17, 0x7F},
    {0x3D, 0x18, 0x7F},
    {0x3D, 0x1B, 0xFF},
    {0x3D, 0x1C, 0x1FF},
    {0x3D, 0x1D, 0x1},
    {0x3D, 0x20, 0xFF},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x3A, 0x00, 0x1},
    {0x3A, 0x01, 0x1},
    {0x3A, 0x01, 0x30},
    {0x3A, 0x02, 0xFF},
    {0x3A, 0x03, 0xFF},
    {0x3A, 0x03, 0x3F00},
    {0x3A, 0x04, 0xFF},
    {0x3A, 0x05, 0xFF},
    {0x3A, 0x05, 0x3F00},
    {0x3A, 0x06, 0x7FF},
    {0x3A, 0x07, 0xFF},
    {0x3A, 0x08, 0xFFFF},
    {0x3A, 0x10, 0xFFFF},
    {0x3A, 0x18, 0xFFFF},
    {0x3A, 0x20, 0xFFFF},
    {0x3A, 0x28, 0xFFFF},
    {0x3A, 0x30, 0xFF},
    {0x3A, 0x38, 0xFF},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x3D, 0x40, 0x1},
    {0x3D, 0x40, 0x2},
    {0x3D, 0x40, 0x4},
    {0x3D, 0x40, 0x8},
    {0x3D, 0x40, 0x10},
    {0x3D, 0x44, 0xFF},
    {0x3D, 0x45, 0xFF00},
    {0x3D, 0x48, 0xFF},
    {0x3D, 0x50, 0xF},
    {0x3D, 0x52, 0xFF},
    {0x3D, 0x58, 0xF},
    {0x3D, 0x5A, 0xFF},
    {0x3D, 0x60, 0xF},
    {0x3D, 0x62, 0xFF},
    {0x3D, 0x68, 0x7},
    {0x3D, 0x68, 0x7F00},
    {0x3D, 0x69, 0xFF},
    {0x3D, 0x6A, 0x7F},
    {0x3D, 0x6A, 0x7F00},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x30, 0x00, 0x1},
    {0x30, 0x00, 0x2},
    {0x30, 0x00, 0x4},
    {0x30, 0x00, 0x8},
    {0x30, 0x00, 0x30},
    {0x30, 0x00, 0x40},
    {0x30, 0x00, 0x80},
    {0x30, 0x00, 0x100},
    {0x30, 0x00, 0x200},
    {0x30, 0x00, 0x400},
    {0x30, 0x00, 0x800},
    {0x30, 0x00, 0x1000},
    {0x30, 0x00, 0x2000},
    {0x30, 0x00, 0x4000},
    {0x30, 0x01, 0xF},
    {0x30, 0x02, 0xFF},
    {0x30, 0x0A, 0xFF},
    {0x30, 0x0E, 0x7FF},
    {0x30, 0x0F, 0x7FF},
    {0x30, 0x10, 0x1FFF},
    {0x30, 0x11, 0x1FFF},
    {0x30, 0x12, 0x1FF},
    {0x30, 0x14, 0xF},
    {0x30, 0x18, 0xFF},
    {0x30, 0x20, 0xFF},
    {0x30, 0x28, 0xFF},
    {0x30, 0x30, 0xFF},
    {0x30, 0x32, 0xFF},
    {0x30, 0x34, 0xF},
    {0x30, 0x38, 0xFF},
    {0x30, 0x40, 0xFF},
    {0x30, 0x4C, 0xFF},
    {0x30, 0x4D, 0x1FFF},
    {0x30, 0x4E, 0x3FF},
    {0x30, 0x4F, 0x3FF},
    {0x30, 0x50, 0xFF},
    {0x30, 0x54, 0xF},
    {0x30, 0x54, 0xF0},
    {0x30, 0x55, 0x1F},
    {0x30, 0x56, 0xF},
    {0x30, 0x58, 0xFF},
    {0x30, 0x60, 0xFF},
    {0x30, 0x68, 0xFF},
    {0x30, 0x69, 0xF},
    {0x30, 0x6C, 0xFF},
    {0x30, 0x70, 0x1FFF},
    {0x30, 0x78, 0xF},
    {0x31, 0x40, 0xFF},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x44, 0x00, 0x1},
    {0x44, 0x00, 0x2},
    {0x44, 0x00, 0x8},
    {0x44, 0x00, 0x10},
    {0x44, 0x00, 0x20},
    {0x44, 0x00, 0x300},
    {0x44, 0x54, 0x7F00},
    {0x44, 0x55, 0x7F00},
    {0x44, 0x56, 0xF},
    {0x44, 0x57, 0xF},
    {0x44, 0x58, 0x3F00},
    {0x44, 0x59, 0x3F00},
    {0x44, 0x70, 0x1FF},
    {0x45, 0x00, 0xFF},
    {0x45, 0x01, 0x1F00},
    {0x45, 0x02, 0x3},
    {0x45, 0x0A, 0x1FF},
    {0x45, 0x0C, 0x1FF},
    {0x45, 0x18, 0xFF},
    {0x45, 0x20, 0x3FF},
    {0x45, 0x30, 0xFF},
    {0x45, 0x36, 0xF},
    {0x45, 0x37, 0x1F00},
    {0x45, 0x38, 0xFF},
    {0x45, 0x3B, 0xFF},
    {0x45, 0x4C, 0xF},
    {0x45, 0x4E, 0xFF},
    {0x46, 0x00, 0xFF},
    {0x46, 0x05, 0xFF},
    {0x46, 0x0A, 0x3FF},
    {0x46, 0x10, 0xFF},
    {0x46, 0x18, 0xFF},
    {0x46, 0x1E, 0x1FFF},
    {0x46, 0x1F, 0x1FFF},
    {0x46, 0x20, 0x7FF},
    {0x46, 0x21, 0x7FF},
    {0x46, 0x23, 0xF},
    {0x46, 0x25, 0xFF},
    {0x46, 0x28, 0xF},
    {0x46, 0x2A, 0x3FF},
    {0x46, 0x31, 0x7FF},
    {0x46, 0x38, 0x7FF},
    {0x46, 0x41, 0x7FF},
    {0x46, 0x4A, 0xF},
    {0x46, 0x4C, 0xF},
    {0x46, 0x4E, 0xFF},
    {0x46, 0x52, 0xFF},
    {0x46, 0x56, 0xFF},
    {0x46, 0x60, 0xFF},
    {0x46, 0x68, 0xFF},
    {0x46, 0x70, 0xFF},
    {0x46, 0x76, 0xF},
    {0x46, 0x78, 0xFF},
    {0x3C, 0x08, 0x2},
    {0x3C, 0x08, 0x4},
    {0x3C, 0x08, 0x8},
    {0x3C, 0x50, 0xFF},
    {0x3C, 0x54, 0xF},
    {0x3C, 0x57, 0xFF},
    {0x3C, 0x63, 0x7F},
    {0x3C, 0x64, 0x1FFF},
    {0x3C, 0x65, 0x3FF},
    {0x3C, 0x66, 0x3FF},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x3C, 0x08, 0x10},
    {0x3C, 0x67, 0x1FFF},
    {0x3C, 0x68, 0x1FFF},
    {0x3C, 0x69, 0x7FF},
    {0x3C, 0x6A, 0x7FF},
    {0x3C, 0x6B, 0xFFFF},
    {0x3C, 0x6C, 0x3FF},
    {0x3C, 0x6D, 0x3FF},
    {0x3C, 0x6E, 0x3FF},
    {0x3C, 0x6F, 0x1F},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x3E, 0x20, 0x1},
    {0x3E, 0x20, 0x2},
    {0x3E, 0x20, 0xC},
    {0x3E, 0x20, 0x10},
    {0x3E, 0x20, 0x60},
    {0x3E, 0x20, 0x80},
    {0x3E, 0x21, 0xF},
    {0x3E, 0x22, 0xF0},
    {0x3E, 0x23, 0xF00},
    {0x3E, 0x24, 0xF000},
    {0x3E, 0x26, 0xFF},
    {0x3E, 0x29, 0xFF},
    {0x3E, 0x2C, 0xFF},
    {0x3E, 0x2F, 0xFF},
    {0x3E, 0x32, 0xFF},
    {0x3E, 0x35, 0xFF},
    {0x3E, 0x38, 0xFF},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x3E, 0x40, 0x1},
    {0x3E, 0x40, 0x2},
    {0xFF, 0x00, 0x3FF},
    {0xFF, 0x00, 0x1FF},
    {0xFF, 0x00, 0x1FF},
    {0x3E, 0x4B, 0x1},
    {0x3E, 0x4C, 0x3FF},
    {0x3E, 0x4D, 0x1FF},
    {0x3E, 0x4E, 0x1FF},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x3E, 0x60, 0x1},
    {0x3E, 0x60, 0x2},
    {0x3E, 0x61, 0xFF},
    {0x3E, 0x62, 0x7F},
    {0x3E, 0x63, 0xFFFF},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x3E, 0x68, 0x1},
    {0x3E, 0x68, 0x2},
    {0x3E, 0x68, 0x4},
    {0x3E, 0x69, 0x3FF},
    {0x3E, 0x72, 0x7FF},
    {0x3E, 0x73, 0x7FF},
    {0x3E, 0x74, 0x7FF},
    {0x3E, 0x76, 0x3FF},
    {0x3E, 0x77, 0x3FF},
    {0x3E, 0x78, 0x3FF},
    {0x3E, 0x79, 0x3FF},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x39, 0x30, 0x1},
    {0x39, 0x31, 0x3FF},
    {0x39, 0x32, 0x3FF},
    {0x39, 0x33, 0x3FF},
    {0x39, 0x34, 0xFFF},
    {0x39, 0x35, 0xFFF},
    {0x39, 0x36, 0xFFF},
    {0x39, 0x37, 0x3FF},
    {0x39, 0x38, 0x3FF},
    {0x39, 0x39, 0x3FF},
    {0x39, 0x3A, 0x3FF},
    {0x39, 0x3B, 0x3FF},
    {0x39, 0x3C, 0x3FF},
    {0x39, 0x3D, 0x3FF},
    {0x39, 0x3E, 0x3FF},
    {0x39, 0x3F, 0x3FF},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
};

void WriteRegs(ISP_DBGBUF_HANDLE iq_dbg, HalIspRegShadow_t *handle, HalIspRegShadowPerFrame_t *handle1, MS_U8 *src, MS_U32 tag)
{
    MS_U16 *dst = NULL;
    MS_U16 src16 = 0;
    iq_cfg_info info;
    int bank, offset, mask, byte, size;
    int tmpMask, i, j, sft;
    int bit, bit_init;
    int size_first, size_general, size_last;
    int reg_written;
    int aa, bb;

    bank = Regmap[tag].bank;
    mask = Regmap[tag].mask;
    offset = Regmap[tag].offset * 2;

    cfg_getcfg_info_byenum(iq_dbg, tag, NULL, &info);
    byte = IQ_PARAMETER_TYPE(info.type);
    size = info.col;

    switch (bank) {
    case 0x02:
        dst = (MS_U16 *)&handle->isp0_cfg + offset;
        break;
    case 0x11:
        dst = (MS_U16 *)&handle->isp_decomp_cfg + offset;
        break;
    case 0x12:
        dst = (MS_U16 *)&handle1->isp_gain0_cfg + offset;
        break;
    case 0x13:
        dst = (MS_U16 *)&handle1->isp_gain1_cfg + offset;
        break;
    case 0x14:
        dst = (MS_U16 *)&handle->isp_fpn_cfg + offset;
        break;
    case 0x16:
        dst = (MS_U16 *)&handle->isp_dpc_cfg + offset;
        break;
    case 0x17:
        dst = (MS_U16 *)&handle->isp_ct_spk_cfg + offset;
        break;
    case 0x18:
        dst = (MS_U16 *)&handle->isp_rgbir_cfg + offset;
        break;
    case 0x19:
        dst = (MS_U16 *)&handle->isp_lsc_cfg + offset;
        break;
    case 0x1A:
        dst = (MS_U16 *)&handle->isp_af_cfg + offset;
        break;
    case 0x1B:
        dst = (MS_U16 *)&handle->isp_sta_cfg + offset;
        break;
    case 0x1C:
        dst = (MS_U16 *)&handle->isp_af1_cfg + offset;
        break;
    case 0x1D:
        dst = (MS_U16 *)&handle->isp_alsc_cfg + offset;
        break;
    case 0x1E:
        dst = (MS_U16 *)&handle->isp_hdr_cfg + offset;
        break;
    case 0x1F:
        dst = (MS_U16 *)&handle->isp_hdr1_cfg + offset;
        break;
    case 0x20:
        dst = (MS_U16 *)&handle1->isp_log_cfg + offset;
        break;
    case 0x21:
        dst = (MS_U16 *)&handle1->isp_wdr0_cfg + offset;
        break;
    case 0x22:
        dst = (MS_U16 *)&handle1->isp_wdr1_cfg + offset;
        break;
    case 0x23:
        dst = (MS_U16 *)&handle1->isp_wdr2_cfg + offset;
        break;
    case 0x25:
        dst = (MS_U16 *)&handle->isp_ci_cfg + offset;
        break;
    case 0x28:
        dst = (MS_U16 *)&handle1->isp_3dnr0_cfg + offset;
        break;
    case 0x29:
        dst = (MS_U16 *)&handle->isp_3dnr1_cfg + offset;
        break;
    case 0x2A:
        dst = (MS_U16 *)&handle->isp_3dnr2_cfg + offset;
        break;
    case 0x2B:
        dst = (MS_U16 *)&handle->isp_3dnr3_cfg + offset;
        break;
    case 0x30:
        dst = (MS_U16 *)&handle1->isp_mlnr0_cfg + offset;
        break;
    case 0x31:
        dst = (MS_U16 *)&handle->isp_mlnr1_cfg + offset;
        break;
    case 0x33:
        dst = (MS_U16 *)&handle->isp_yee00_cfg + offset;
        break;
    case 0x34:
        dst = (MS_U16 *)&handle->isp_yee01_cfg + offset;
        break;
    case 0x35:
        dst = (MS_U16 *)&handle1->isp_yee02_cfg + offset;
        break;
    case 0x38:
        dst = (MS_U16 *)&handle->isp_pxl0_cfg + offset;
        break;
    case 0x39:
        dst = (MS_U16 *)&handle->isp_pxl1_cfg + offset;
        break;
    case 0x3A:
        dst = (MS_U16 *)&handle->isp_shp_cfg + offset;
        break;
    case 0x3C:
        dst = (MS_U16 *)&handle->isp_ee_cfg + offset;
        break;
    case 0x3D:
        dst = (MS_U16 *)&handle->isp_xnr_cfg + offset;
        break;
    case 0x3E:
        dst = (MS_U16 *)&handle->isp_yuv_cfg + offset;
        break;
    case 0x44:
        dst = (MS_U16 *)&handle->isp_yee10_cfg + offset;
        break;
    case 0x45:
        dst = (MS_U16 *)&handle->isp_yee11_cfg + offset;
        break;
    case 0x46:
        dst = (MS_U16 *)&handle1->isp_yee12_cfg + offset;
        break;
    case 0x75:
        dst = (MS_U16 *)&handle->isp_tnr_cfg + offset;
        break;
    case 0xFF:
        return;
    default:
        break;
    }

    bit = 0;
    tmpMask = mask;
    for (i = 0; i < 16; i++) {
        if (tmpMask & 1)
            bit++;
        tmpMask = tmpMask >> 1;
    }

    tmpMask = mask;
    for (bit_init = 0; bit_init < 16;) {
        if (tmpMask & 1)
            break;
        bit_init++;
        tmpMask = tmpMask >> 1;
    }

    size_first = (16 - bit_init) / bit;
    size_general = 16 / bit;
    size_last = (size - size_first) % size_general;

    for (i = 0, reg_written = 0; i < size;) {
        if (tag == DBG_IQ_NR3D_NPF_NODE_DIST) {
            if (i == 10)
                reg_written += 12;
            src16 = src[i];
            dst[reg_written] = src16;
            i += 1;
            reg_written += 2;
        } else if (tag == DBG_IQ_HSV_HUE_BY_HUE_TABLE_X) {
            src16 = src[i * 2] | (((MS_U16 *)src)[i + 1] << 8);
            dst[reg_written] = src16;
            i += 2;
            reg_written += 2;
        } else if (tag == DBG_IQ_XNR_DESAT_BYMOT) {
            src16 = src[i];
            dst[reg_written] = src16;
            i += 1;
            reg_written += 2;
        } else if (tag == DBG_IQ_HSV_LIG_GRAY_TABLE_X) {
            if (i == 0) {
                src16 = (dst[reg_written] & 0xFF) | (((MS_U16 *)src)[0] << 8);
                dst[reg_written] = src16;
                i = 1;
            } else {
                src16 = src[i * 2] | (((MS_U16 *)src)[i + 1] << 8);
                dst[reg_written] = src16;
                i += 2;
            }
            reg_written += 2;
        } else if ((tag == DBG_IQ_HSV_HUE_BY_LIG_TABLE_X) || (tag == DBG_IQ_HSV_LIG_BY_LIG_TABLE_X)) {
            if (i == 0) {
                src16 = (dst[reg_written] & 0xFF) | (src[0] << 8);
                dst[reg_written] = src16;
                i = 1;
            } else {
                src16 = src[i] | (src[i + 1] << 8);
                dst[reg_written] = src16;
                i += 2;
            }
            reg_written += 2;
        } else if ((tag == DBG_IQ_HSV_HUE_LPF_TH) || (tag == DBG_IQ_HSV_SAT_LPF_TH) || (tag == DBG_IQ_HSV_LIG_LPF_TH)) {
            dst[reg_written] = (dst[reg_written] & 0x3F) | (((MS_U16 *)src)[i] << 9);
            return;
        } else if ((tag == DBG_IQ_HSV_LIG_GAIN) || (tag == DBG_IQ_HSV_HUE_GRAY)) {
            dst[reg_written] = (dst[reg_written] & 0x3F) | (((MS_U16 *)src)[i] << 8);
            return;
        } else if (tag == DBG_IQ_HSV_SAT_GAIN_BY_DELTA_Y_LIMIT) {
            dst[reg_written] = (dst[reg_written] & 0x3FF) | (((MS_U16 *)src)[i] << 12);
            return;
        } else if ((tag == DBG_IQ_YEE_EE_SAT_TH) || (tag == DBG_IQ_YEE1_EE_SAT_TH)) {
            dst[reg_written] = (src[i] & 0x7F) | ((src[i + 1] & 0x7F) << 8);
            return;
        } else if ((tag == DBG_IQ_YEE_EE_STDV_GAIN_SFT_X) || (tag == DBG_IQ_YEE1_EE_STDV_GAIN_SFT_X)) {
            if (i == 0) {
                src16 = src[0] & 0xF;
                dst[reg_written] = src16;
                i = 1;
            } else if (i <= 3) {
                src16 = ((src[i] & 0xF) << 4) | ((src[i + 1] & 0xF) << 8) | ((src[i + 2] & 0xF) << 12);
                dst[reg_written] = src16;
                i += 3;
            } else {
                src16 = (src[i] & 0xF) | ((src[i + 1] & 0xF) << 4);
                dst[reg_written] = src16;
                i += 2;
            }
            reg_written += 2;
        } else if (tag == DBG_IQ_NR3D_HIST_UPDATE_PERIOD_M2S) {
            if (i < 4) {
                src16 = (dst[reg_written] & 0x7) | ((src[i] & 0x7) << 3) | ((src[i + 1] & 0x7) << 6) | ((src[i + 2] & 0x7) << 9) |
                        ((src[i + 3] & 0x7) << 12);
                dst[reg_written] = src16;
                i += 4;
            } else if (i < 15) {
                src16 = (src[i] & 0x7) | ((src[i + 1] & 0x7) << 3) | ((src[i + 2] & 0x7) << 6) | ((src[i + 3] & 0x7) << 9) |
                        ((src[i + 4] & 0x7) << 12);
                dst[reg_written] = src16;
                i += 5;
            } else {
                src16 = (src[i] & 0x7) | ((src[i + 1] & 0x7) << 3);
                dst[reg_written] = src16;
                i += 2;
            }
            reg_written += 2;
        } else if ((bit <= 8) && (size > 1)) {
            if ((bit_init != 0) && (i == 0)) {
                for (i = 0, sft = bit_init; i < size_first; i++, sft += bit) {
                    src16 = src[i] << sft;
                    tmpMask = 0;
                    for (j = 0; j < bit; j++)
                        tmpMask += (1 << (j + sft));
                    dst[reg_written] = (dst[reg_written] & ~tmpMask) | (src16 & tmpMask);
                }
            } else if (i == size - size_last) {
                for (aa = 0, sft = 0; aa < size_last; aa++, sft += bit) {
                    src16 = src[i + aa] << sft;
                    tmpMask = 0;
                    for (bb = 0; bb < bit; bb++)
                        tmpMask += (1 << (bb + sft));
                    dst[reg_written] = (dst[reg_written] & ~tmpMask) | (src16 & tmpMask);
                }
                i += size_last;
            } else {
                for (aa = 0, sft = 0; aa < size_general; aa++, sft += bit) {
                    src16 = src[i + aa] << sft;
                    tmpMask = 0;
                    for (bb = 0; bb < bit; bb++)
                        tmpMask += (1 << (bb + sft));
                    dst[reg_written] = (dst[reg_written] & ~tmpMask) | (src16 & tmpMask);
                }
                i += size_general;
            }
            reg_written += 2;
        } else {
            if (mask > 0xFFFF) {
                src16 = ((MS_U32 *)src)[i] & 0xFFFF;
                dst[reg_written] = src16;
                src16 = ((MS_U32 *)src)[i] >> 16;
                dst[reg_written + 2] = src16;
                i++;
                reg_written += 4;
            } else {
                if (byte == 1)
                    src16 = src[i];
                else if (byte == 2)
                    src16 = ((MS_U16 *)src)[i];

                tmpMask = mask;
                for (sft = 0; sft < 16; sft++) {
                    if (tmpMask & 1)
                        break;
                    src16 = src16 << 1;
                    tmpMask = tmpMask >> 1;
                }
                dst[reg_written] = (dst[reg_written] & ~mask) | (src16 & mask);
                i++;
                reg_written += 2;
            }
        }
    }
}

int IspRegSetINIT(iq_handle_t *handle)
{
    int i;
    int str = DBG_IQ_INIT_START + 1;
    int cnt = DBG_IQ_INIT_END - DBG_IQ_INIT_START - 1;

    for (i = 0; i < cnt; i++)
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, handle->iq.IQ_INIT[0].data + iq_INIT_offset[i], str + i);

    return 0;
}

int IspRegSetDECOMP(iq_handle_t *handle, IQ_DECOMP_CFG *cfg)
{
    int i;
    int str = DBG_IQ_DECOMP_START + 1;
    int cnt = DBG_IQ_DECOMP_END - DBG_IQ_DECOMP_START - 1;

    for (i = 0; i < cnt; i++)
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_DECOMP_offset[i], str + i);

    handle->IspRegShd->dirty[SHAD_DECOMP] = 1;

    return 0;
}

inline int IspRegSetBNR(iq_handle_t *handle, IQ_BNR_CFG *cfg)
{
    return 0;
}

int IspRegSetNR3D(iq_handle_t *handle, IQ_NR3D_CFG *cfg)
{
    int i;
    int str = DBG_IQ_NR3D_START + 1;
    int cnt = DBG_IQ_NR3D_END - DBG_IQ_NR3D_START - 1;
    MS_U16 obc_offset_cur[4];
    MS_U32 node_tbl_obc[11] = {5, 3, 3, 3, 4, 4, 4, 4, 4, 5, 5};

    for (i = 0; i < 16; i++) {
        int period = 1 << handle->IQSUB_M2S[i];
        int fcnt = (int)handle->IqInput->nFrameCount % period;

        cfg->data[42 + i] = (fcnt == 0) ? 0 : 7;
    }

    for (i = 0; i < cnt; i++)
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_NR3D_offset[i], str + i);

    handle->IspRegShd->dirty[SHAD_NR3D] = 1;

    {
        Infinity6c_reg_isp_3dnr00 *isp_3dnr0_cfg = &handle->IspRegShd->ShdPerFrame.isp_3dnr0_cfg;
        Infinity6c_reg_isp_tnr *isp_tnr_cfg = &handle->IspRegShd->Shd.isp_tnr_cfg;
        Infinity6c_reg_isp0 *isp0_cfg = &handle->IspRegShd->Shd.isp0_cfg;

        isp_3dnr0_cfg->reg_bm_luma_slope = 4096 / MAX(isp_3dnr0_cfg->reg_bm_luma_th1 - isp_3dnr0_cfg->reg_bm_luma_th0, 1);
        isp_3dnr0_cfg->reg_bm_mot_slope = 4096 / MAX(isp_3dnr0_cfg->reg_bm_mot_th1 - isp_3dnr0_cfg->reg_bm_mot_th0, 1);

        isp0_cfg->reg_mask_isp_misc_frame_done = (isp_tnr_cfg->reg_tnr_dbg == 1) ? 1 : 0;

        if (handle->doIP1st[ENU_NR3D] == 0) {
            isp_3dnr0_cfg->reg_nr_str = 0;
            handle->doIP1st[ENU_NR3D] = 1;
            handle->pIQ_IQTrigger(handle, IQ_IP_TRIG_CCT, ENU_NR3D);
        } else {
            isp_3dnr0_cfg->reg_1st_frame = 0;
        }

        if (handle->bIsRetrigger == 1) {
            isp_3dnr0_cfg->reg_ob_r = 0xFFF;
            isp_3dnr0_cfg->reg_ob_gr = 0xFFF;
            isp_3dnr0_cfg->reg_ob_gb = 0xFFF;
            isp_3dnr0_cfg->reg_ob_b = 0xFFF;
            handle->pIQ_IQTrigger(handle, IQ_IP_TRIG_CCT, ENU_NR3D);
            handle->bIsRetrigger = 0;
        } else {
            if ((handle->IqInput->nMode == IQ_MODE_NORMAL) && (handle->IQAPI20.DUMMY_EX.stManual.stParaAPI.s16DummyEx3 > 0)) {
                if (handle->IQAPI20.DUMMY_EX.stManual.stParaAPI.s16DummyEx3 == 1) {
                    MS_U32 *node_dist = (MS_U32 *)&handle->IspRegShd->Shd.isp_3dnr2_cfg + Regmap[DBG_IQ_NR3D_NPF_NODE_DIST].offset;

                    for (i = 0; i < 10; i++)
                        node_dist[i] = node_tbl_obc[i];
                    handle->IspRegShd->Shd.isp_3dnr2_cfg.reg_npf_node_dist_10 = node_tbl_obc[10];

                    obc_offset_cur[0] = 0;
                    obc_offset_cur[1] = 0;
                    obc_offset_cur[2] = 0;
                    obc_offset_cur[3] = 0;
                } else {
                    obc_offset_cur[0] = (*(MS_U16 *)&handle->iq_sub.IQ_OBC.data[4] >> 2) * 7 / 10;
                    obc_offset_cur[1] = (*(MS_U16 *)&handle->iq_sub.IQ_OBC.data[6] >> 2) * 7 / 10;
                    obc_offset_cur[2] = (*(MS_U16 *)&handle->iq_sub.IQ_OBC.data[8] >> 2) * 7 / 10;
                    obc_offset_cur[3] = (*(MS_U16 *)&handle->iq_sub.IQ_OBC.data[10] >> 2) * 7 / 10;
                }
                isp_3dnr0_cfg->reg_ob_r = obc_offset_cur[0];
                isp_3dnr0_cfg->reg_ob_gr = obc_offset_cur[1];
                isp_3dnr0_cfg->reg_ob_gb = obc_offset_cur[2];
                isp_3dnr0_cfg->reg_ob_b = obc_offset_cur[3];
            } else {
                isp_3dnr0_cfg->reg_ob_r = 0;
                isp_3dnr0_cfg->reg_ob_gr = 0;
                isp_3dnr0_cfg->reg_ob_gb = 0;
                isp_3dnr0_cfg->reg_ob_b = 0;
            }
        }

        if (handle->D3DCount != 0) {
            handle->IspRegShd->dirty[SHAD_YEE] = 1;
            handle->IspRegShd->dirty[SHAD_YEE1] = 1;
            handle->IspRegShd->dirty[SHAD_GNR] = 1;

            handle->IspRegShd->ShdPerFrame.isp_yee02_cfg.reg_yee_edge_gain =
                *(MS_U16 *)&handle->iq_sub.IQ_YEE.data[368] * (8 - handle->D3DCount) / 8;
            handle->IspRegShd->ShdPerFrame.isp_yee12_cfg.reg_yee_edge_gain =
                *(MS_U16 *)&handle->iq_sub.IQ_YEE1.data[184] * (8 - handle->D3DCount) / 8;
            handle->IspRegShd->ShdPerFrame.isp_mlnr0_cfg.reg_mlnr_nrstr0 =
                MIN(*(MS_U16 *)&handle->iq_sub.IQ_GNR.data[62] + (256 - *(MS_U16 *)&handle->iq_sub.IQ_GNR.data[62]) * handle->D3DCount / 8, 256);
            handle->IspRegShd->ShdPerFrame.isp_mlnr0_cfg.reg_mlnr_nrstr1 =
                MIN(*(MS_U16 *)&handle->iq_sub.IQ_GNR.data[64] + (256 - *(MS_U16 *)&handle->iq_sub.IQ_GNR.data[62]) * handle->D3DCount / 8, 256);

            if (handle->D3DCount == 1) {
                handle->pIQ_IQTrigger(handle, IQ_IP_TRIG_CCT, ENU_YEE);
                handle->pIQ_IQTrigger(handle, IQ_IP_TRIG_CCT, ENU_YEE1);
                handle->pIQ_IQTrigger(handle, IQ_IP_TRIG_CCT, ENU_GNR);
            } else if (handle->D3DCount == 8) {
                isp_3dnr0_cfg->reg_ob_r = 0xFFF;
                isp_3dnr0_cfg->reg_ob_gr = 0xFFF;
                isp_3dnr0_cfg->reg_ob_gb = 0xFFF;
                isp_3dnr0_cfg->reg_ob_b = 0xFFF;
            }
        }
    }

    return 0;
}

int IspRegSetNR3D_P1(iq_handle_t *handle, IQ_NR3D_P1_CFG *cfg)
{
    return 0;
}

int IspRegSetFPN(iq_handle_t *handle, IQ_FPN_CFG *cfg)
{
    return 0;
}

int IspRegSetFPN_P1(iq_handle_t *handle, IQ_FPN_P1_CFG *cfg)
{
    return 0;
}

int IspRegSetOBC(iq_handle_t *handle, IQ_OBC_CFG *cfg)
{
    int i;
    int str = DBG_IQ_OBC_START + 1;
    int cnt = DBG_IQ_OBC_END - DBG_IQ_OBC_START - 1;

    for (i = 0; i < cnt; i++)
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_OBC_offset[i], str + i);

    handle->IspRegShd->dirty[SHAD_OBC] = 1;

    {
        Infinity6c_reg_isp_gain0 *isp_gain0_cfg = &handle->IspRegShd->ShdPerFrame.isp_gain0_cfg;
        MS_U32 OB_remainder;
        MS_U32 ISPGain;
        MS_U8 obc_aft_en;
        MS_U8 obc_bef_en;
        MS_U16 obc_gain_bef[4];
        MS_U16 obc_gain_aft[4];
        MS_U16 obc_offset_cur[4];
        MS_U32 obc_offset_bef[4];
        MS_U32 obc_offset_aft[4];

        if ((handle->IqInput->nMode == IQ_MODE_HDR) || (handle->IqInput->nMode == IQ_MODE_HDR_EMBED) || (handle->IqInput->nMode == IQ_MODE_RGBIR)) {
            isp_gain0_cfg->reg_isp_obc_en = 0;
        } else if (handle->IqInput->nMode == IQ_MODE_NORMAL) {
            if (handle->IQAPI20.DUMMY_EX.stManual.stParaAPI.s16DummyEx3 > 0) {
                isp_gain0_cfg->reg_isp_obc0_en = 0;

                isp_gain0_cfg->reg_isp_obc_en = handle->iq_sub.IQ_OBC.data[0];
                isp_gain0_cfg->reg_isp_obc_r_ofst = *(MS_U16 *)&handle->iq_sub.IQ_OBC.data[4];
                isp_gain0_cfg->reg_isp_obc_gr_ofst = *(MS_U16 *)&handle->iq_sub.IQ_OBC.data[6];
                isp_gain0_cfg->reg_isp_obc_gb_ofst = *(MS_U16 *)&handle->iq_sub.IQ_OBC.data[8];
                isp_gain0_cfg->reg_isp_obc_b_ofst = *(MS_U16 *)&handle->iq_sub.IQ_OBC.data[10];
                isp_gain0_cfg->reg_isp_obc_r_gain = *(MS_U16 *)&handle->iq_sub.IQ_OBC.data[12];
                isp_gain0_cfg->reg_isp_obc_gr_gain = *(MS_U16 *)&handle->iq_sub.IQ_OBC.data[14];
                isp_gain0_cfg->reg_isp_obc_gb_gain = *(MS_U16 *)&handle->iq_sub.IQ_OBC.data[16];
                isp_gain0_cfg->reg_isp_obc_b_gain = *(MS_U16 *)&handle->iq_sub.IQ_OBC.data[18];
            } else {
                ISPGain = handle->IqInput->nIspGain;
                obc_aft_en = handle->iq_sub.IQ_OBC.data[0];
                obc_offset_cur[0] = *(MS_U16 *)&handle->iq_sub.IQ_OBC.data[4];
                obc_offset_cur[1] = *(MS_U16 *)&handle->iq_sub.IQ_OBC.data[6];
                obc_offset_cur[2] = *(MS_U16 *)&handle->iq_sub.IQ_OBC.data[8];
                obc_offset_cur[3] = *(MS_U16 *)&handle->iq_sub.IQ_OBC.data[10];

                for (i = 0; i < 4; i++) {
                    OB_remainder = (obc_offset_cur[i] * ISPGain) >> 10;
                    if (OB_remainder > 1024) {
                        obc_offset_bef[i] = ((OB_remainder - 1024) << 10) / ISPGain;
                        obc_offset_aft[i] = OB_remainder - ((obc_offset_bef[i] * ISPGain) >> 10);
                    } else {
                        obc_offset_bef[i] = 0;
                        obc_offset_aft[i] = OB_remainder;
                    }
                }

                obc_gain_bef[0] = 1024;
                obc_gain_bef[1] = 1024;
                obc_gain_bef[2] = 1024;
                obc_gain_bef[3] = 1024;
                obc_gain_aft[0] = *(MS_U16 *)&handle->iq_sub.IQ_OBC.data[12];
                obc_gain_aft[1] = *(MS_U16 *)&handle->iq_sub.IQ_OBC.data[14];
                obc_gain_aft[2] = *(MS_U16 *)&handle->iq_sub.IQ_OBC.data[16];
                obc_gain_aft[3] = *(MS_U16 *)&handle->iq_sub.IQ_OBC.data[18];

                if (obc_aft_en) {
                    obc_bef_en = 1;
                    obc_aft_en = 1;
                } else {
                    obc_bef_en = 0;
                    obc_aft_en = 0;
                }

                isp_gain0_cfg->reg_isp_obc0_en = obc_bef_en;
                isp_gain0_cfg->reg_isp_obc0_r_ofst = obc_offset_bef[0];
                isp_gain0_cfg->reg_isp_obc0_gr_ofst = obc_offset_bef[1];
                isp_gain0_cfg->reg_isp_obc0_gb_ofst = obc_offset_bef[2];
                isp_gain0_cfg->reg_isp_obc0_b_ofst = obc_offset_bef[3];
                isp_gain0_cfg->reg_isp_obc0_r_gain = obc_gain_bef[0];
                isp_gain0_cfg->reg_isp_obc0_gr_gain = obc_gain_bef[1];
                isp_gain0_cfg->reg_isp_obc0_gb_gain = obc_gain_bef[2];
                isp_gain0_cfg->reg_isp_obc0_b_gain = obc_gain_bef[3];

                isp_gain0_cfg->reg_isp_obc_en = obc_aft_en;
                isp_gain0_cfg->reg_isp_obc_r_ofst = obc_offset_aft[0];
                isp_gain0_cfg->reg_isp_obc_gr_ofst = obc_offset_aft[1];
                isp_gain0_cfg->reg_isp_obc_gb_ofst = obc_offset_aft[2];
                isp_gain0_cfg->reg_isp_obc_b_ofst = obc_offset_aft[3];
                isp_gain0_cfg->reg_isp_obc_r_gain = obc_gain_aft[0];
                isp_gain0_cfg->reg_isp_obc_gr_gain = obc_gain_aft[1];
                isp_gain0_cfg->reg_isp_obc_gb_gain = obc_gain_aft[2];
                isp_gain0_cfg->reg_isp_obc_b_gain = obc_gain_aft[3];
            }
            handle->pIQ_IQTrigger(handle, IQ_IP_TRIG_CCT, ENU_NR3D);
        }
    }

    return 0;
}

int IspRegSetOBC_P1(iq_handle_t *handle, IQ_OBC_P1_CFG *cfg)
{
    int i;
    int str = DBG_IQ_OBC_P1_START + 1;
    int cnt = DBG_IQ_OBC_P1_END - DBG_IQ_OBC_P1_START - 1;

    for (i = 0; i < cnt; i++)
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_OBC_P1_offset[i], str + i);

    handle->IspRegShd->dirty[SHAD_OBC_P1] = 1;

    return 0;
}

int IspRegSetGAMA_16to16_ISP(iq_handle_t *handle, IQ_GAMA_16to16_ISP_CFG *cfg)
{
    return 0;
}

int IspRegSetGAMA_C2C_P1_ISP(iq_handle_t *handle, IQ_GAMA_C2C_P1_ISP_CFG *cfg)
{
    return 0;
}

int IspRegSetLSC(iq_handle_t *handle, IQ_LSC_CFG *cfg)
{
    int i;
    int str = DBG_IQ_LSC_START + 1;
    int cnt = DBG_IQ_LSC_END - DBG_IQ_LSC_START - 1;

    for (i = 0; i < cnt; i++)
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_LSC_offset[i], str + i);

    handle->IspRegShd->dirty[SHAD_LSC] = 1;

    if (handle->iq_sub.IQ_LSC.data[8] == 0) {
        Infinity6c_reg_isp_lsc *isp_lsc_cfg = &handle->IspRegShd->Shd.isp_lsc_cfg;
        int ImgWidth = handle->IqInput->nCropSizeW;
        int ImgHeight = handle->IqInput->nCropSizeH;
        int Dx = ImgWidth / 2;
        int Dy = ImgHeight / 2;
        int distance = Dx * Dx + Dy * Dy;
        int log2_distance = 0;

        while (distance > 1) {
            distance = distance >> 1;
            log2_distance++;
        }

        isp_lsc_cfg->reg_isp_lsc_center_x = Dx;
        isp_lsc_cfg->reg_isp_lsc_center_y = Dy;
        isp_lsc_cfg->reg_isp_lsc_shift = MINMAX(log2_distance - 8, 0, 31);
    }

    return 0;
}

int IspRegSetLSC_P1(iq_handle_t *handle, IQ_LSC_P1_CFG *cfg)
{
    return 0;
}

int IspRegSetALSC_MirrorFlipTbl(MS_U16 *src, MS_U16 *dst, IQ_ORIT orit_cur, MS_U8 tblW, MS_U8 tblH)
{
    int i, j;
    MS_U16 *pS = src, *pD = dst, *pTemp;

    if ((orit_cur == IQ_ORIT_M1F0R0) || (orit_cur == IQ_ORIT_M1F1R0) || (orit_cur == IQ_ORIT_M1F0R1) || (orit_cur == IQ_ORIT_M1F1R1)) {
        for (i = 0; i < tblH; i++)
            for (j = 0; j < tblW; j++)
                pD[i * tblW + j] = pS[i * tblW + (tblW - 1 - j)];
        pTemp = pS;
        pS = pD;
        pD = pTemp;
    }
    if ((orit_cur == IQ_ORIT_M0F1R0) || (orit_cur == IQ_ORIT_M1F1R0) || (orit_cur == IQ_ORIT_M0F1R1) || (orit_cur == IQ_ORIT_M1F1R1)) {
        for (i = 0; i < tblH; i++)
            for (j = 0; j < tblW; j++)
                pD[i * tblW + j] = pS[(tblH - 1 - i) * tblW + j];
        pTemp = pS;
        pS = pD;
        pD = pTemp;
    }
    if ((orit_cur == IQ_ORIT_M0F0R1) || (orit_cur == IQ_ORIT_M1F0R1) || (orit_cur == IQ_ORIT_M0F1R1) || (orit_cur == IQ_ORIT_M1F1R1)) {
        for (i = 0; i < tblH; i++)
            for (j = 0; j < tblW; j++)
                pD[j * tblH + i] = pS[i * tblW + j];
        pTemp = pS;
        pS = pD;
        pD = pTemp;
    }

    if (pS != dst)
        memcpy(dst, pS, tblW * tblH * sizeof(MS_U16));

    return 0;
}

MS_S32 IspRegSetALSC_MirrorFlip(iq_handle_t *handle, char MirrorFlip)
{
    MS_U16 *para_u16Arr_src = CamOsMemCalloc(handle->uALSCTblW * handle->uALSCTblH, sizeof(MS_U16));
    MS_U16 *para_u16Arr_dst = CamOsMemCalloc(handle->uALSCTblW * handle->uALSCTblH, sizeof(MS_U16));

    if (MirrorFlip) {
        memcpy(para_u16Arr_src, &handle->iq_sub.IQ_ALSC.data[74], handle->uALSCTblW * handle->uALSCTblH * sizeof(MS_U16));
        IspRegSetALSC_MirrorFlipTbl(para_u16Arr_src, para_u16Arr_dst, MirrorFlip, handle->uALSCTblW, handle->uALSCTblH);
        memcpy(&handle->iq_sub.IQ_ALSC.data[74], para_u16Arr_dst, handle->uALSCTblW * handle->uALSCTblH * sizeof(MS_U16));
        memcpy(para_u16Arr_src, &handle->iq_sub.IQ_ALSC.data[992], handle->uALSCTblW * handle->uALSCTblH * sizeof(MS_U16));
        IspRegSetALSC_MirrorFlipTbl(para_u16Arr_src, para_u16Arr_dst, MirrorFlip, handle->uALSCTblW, handle->uALSCTblH);
        memcpy(&handle->iq_sub.IQ_ALSC.data[992], para_u16Arr_dst, handle->uALSCTblW * handle->uALSCTblH * sizeof(MS_U16));
        memcpy(para_u16Arr_src, &handle->iq_sub.IQ_ALSC.data[1910], handle->uALSCTblW * handle->uALSCTblH * sizeof(MS_U16));
        IspRegSetALSC_MirrorFlipTbl(para_u16Arr_src, para_u16Arr_dst, MirrorFlip, handle->uALSCTblW, handle->uALSCTblH);
        memcpy(&handle->iq_sub.IQ_ALSC.data[1910], para_u16Arr_dst, handle->uALSCTblW * handle->uALSCTblH * sizeof(MS_U16));
    }

    CamOsMemRelease(para_u16Arr_src);
    CamOsMemRelease(para_u16Arr_dst);

    return 0;
}

int IspRegSetALSC(iq_handle_t *handle, IQ_ALSC_CFG *cfg)
{
    int i;
    int str = DBG_IQ_ALSC_START + 1;
    int cnt = DBG_IQ_ALSC_END - DBG_IQ_ALSC_START - 1;

    for (i = 0; i < cnt; i++)
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_ALSC_offset[i], str + i);

    handle->IspRegShd->dirty[SHAD_ALSC] = 1;

    if ((cfg->data[0] == 1) && (handle->orit_cur != IQ_ORIT_M0F0R0))
        IspRegSetALSC_MirrorFlip(handle, handle->orit_cur);
    if (cfg->data[0] == 1)
        IspMLoadSetALSC(handle);

    {
        Infinity6c_reg_isp_alsc *isp_alsc_cfg = &handle->IspRegShd->Shd.isp_alsc_cfg;
        MS_U16 i_del_x_lut = iq_ALSC_offset[DBG_IQ_ALSC_DEL_X_LUT - DBG_IQ_ALSC_START - 1];
        MS_U16 i_del_y_lut = iq_ALSC_offset[DBG_IQ_ALSC_DEL_Y_LUT - DBG_IQ_ALSC_START - 1];
        int scale_tbl_w = 0;
        int scale_tbl_h = 0;

        if ((handle->orit_cur == IQ_ORIT_M0F0R1) || (handle->orit_cur == IQ_ORIT_M1F0R1) || (handle->orit_cur == IQ_ORIT_M0F1R1) || (handle->orit_cur == IQ_ORIT_M1F1R1)) {
            isp_alsc_cfg->reg_alsc_portrait_en = 1;
            isp_alsc_cfg->reg_alsc_gtbl_width_m1 = handle->uALSCTblH - 1;
            isp_alsc_cfg->reg_alsc_gtbl_height_m1 = handle->uALSCTblW - 1;
            isp_alsc_cfg->reg_alsc_gtbl_pitch = handle->uALSCTblH;
            WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, &cfg->data[i_del_x_lut], DBG_IQ_ALSC_DEL_Y_LUT);
            WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, &cfg->data[i_del_y_lut], DBG_IQ_ALSC_DEL_X_LUT);
            for (i = 0; i < isp_alsc_cfg->reg_alsc_gtbl_width_m1; i++)
                scale_tbl_w += cfg->data[i_del_y_lut + i] * 16;
            for (i = 0; i < isp_alsc_cfg->reg_alsc_gtbl_height_m1; i++)
                scale_tbl_h += cfg->data[i_del_x_lut + i] * 16;
        } else {
            isp_alsc_cfg->reg_alsc_portrait_en = 0;
            isp_alsc_cfg->reg_alsc_gtbl_width_m1 = handle->uALSCTblW - 1;
            isp_alsc_cfg->reg_alsc_gtbl_height_m1 = handle->uALSCTblH - 1;
            isp_alsc_cfg->reg_alsc_gtbl_pitch = handle->uALSCTblW;
            for (i = 0; i < isp_alsc_cfg->reg_alsc_gtbl_width_m1; i++)
                scale_tbl_w += cfg->data[i_del_x_lut + i] * 16;
            for (i = 0; i < isp_alsc_cfg->reg_alsc_gtbl_height_m1; i++)
                scale_tbl_h += cfg->data[i_del_y_lut + i] * 16;
        }

        isp_alsc_cfg->reg_asymlsc_scale_x = (scale_tbl_w << 10) / handle->IqInput->nCropSizeW;
        isp_alsc_cfg->reg_asymlsc_scale_y = (scale_tbl_h << 10) / handle->IqInput->nCropSizeH;
    }

    return 0;
}

int IspRegSetALSC_P1(iq_handle_t *handle, IQ_ALSC_P1_CFG *cfg)
{
    return 0;
}

int IspRegSetUVM(iq_handle_t *handle, IQ_UVM_CFG *cfg)
{
    return 0;
}

int IspRegSetDARK_SHADING(iq_handle_t *handle, IQ_DARK_SHADING_CFG *cfg)
{
    int i;
    int str = DBG_IQ_DARK_SHADING_START + 1;
    int cnt = DBG_IQ_DARK_SHADING_END - DBG_IQ_DARK_SHADING_START - 1;
    Infinity6c_reg_isp_ee *isp_ee_cfg = &handle->IspRegShd->Shd.isp_ee_cfg;

    for (i = 0; i < cnt; i++)
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_DARK_SHADING_offset[i], str + i);

    isp_ee_cfg->reg_ee_dark_shading_center_x = handle->IqInput->nCropSizeW >> 1;
    isp_ee_cfg->reg_ee_dark_shading_center_y = handle->IqInput->nCropSizeH >> 1;
    isp_ee_cfg->reg_ee_dark_shading_y_val = 0;

    handle->IspRegShd->dirty[SHAD_DARKSHADING] = 1;

    return 0;
}

int IspRegSetYC_CT(iq_handle_t *handle, IQ_YC_CT_CFG *cfg)
{
    int i;
    int str = DBG_IQ_YC_CT_START + 1;
    int cnt = DBG_IQ_YC_CT_END - DBG_IQ_YC_CT_START - 1;

    for (i = 0; i < cnt; i++)
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_YC_CT_offset[i], str + i);

    handle->IspRegShd->dirty[SHAD_YCCT] = 1;

    return 0;
}

int IspRegSetHDR(iq_handle_t *handle, IQ_HDR_CFG *cfg)
{
    int i;
    int str = DBG_IQ_HDR_START + 1;
    int cnt = DBG_IQ_HDR_END - DBG_IQ_HDR_START - 1;

    if (handle->IQAPI20.DUMMY_EX.stManual.stParaAPI.s16DummyEx0[2] >= 0) {
        MS_U16 blendRatio = MIN(handle->IQAPI20.DUMMY_EX.stManual.stParaAPI.s16DummyEx0[2], 256);

        for (i = 0; i < 7; i++) {
            ((MS_U16 *)&handle->iq_sub.IQ_HDR.data[280])[i] = 256;
            ((MS_U16 *)&handle->iq_sub.IQ_HDR.data[232])[i] = 256;
            ((MS_U16 *)&handle->iq_sub.IQ_HDR.data[122])[i] = blendRatio;
            ((MS_U16 *)&handle->iq_sub.IQ_HDR.data[142])[i] = blendRatio;
        }
    }

    for (i = 0; i < cnt; i++)
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_HDR_offset[i], str + i);

    handle->IspRegShd->dirty[SHAD_HDR] = 1;

    {
        Infinity6c_reg_isp_hdr *isp_hdr_cfg = &handle->IspRegShd->Shd.isp_hdr_cfg;
        MS_U16 *dynamic_gain_tbl = handle->IqInput->pHDRDyn->nalignGain;
        MS_U16 sw_hdr_sensor_exp_ratio = *(MS_U16 *)&cfg->data[16];
        MS_U16 sw_hdr_bin_x_min;
        MS_U16 sw_hdr_bin_x_max;
        static MS_U16 fin_gain = 1024;
        MS_U16 fin_gain_uptol = fin_gain * 3 / 2;
        MS_U16 fin_gain_lotol = fin_gain / 2;
        MS_U16 tmp_gain = 0;

        isp_hdr_cfg->reg_hdr_l_val_scaling = MIN(0x1000000 / sw_hdr_sensor_exp_ratio, 0x1FFF);
        sw_hdr_bin_x_min = isp_hdr_cfg->reg_hdr_bin_x_th1 = (isp_hdr_cfg->reg_hdr_l_val_scaling * 10) >> 10;
        sw_hdr_bin_x_max = isp_hdr_cfg->reg_hdr_bin_x_th2 = (isp_hdr_cfg->reg_hdr_l_val_scaling * 1000) >> 10;
        isp_hdr_cfg->reg_hdr_bin_width_norm = 0x10000 / ((sw_hdr_bin_x_max - sw_hdr_bin_x_min) >> 4);

        cnt = 0;
        for (i = 0; i < 16; i++) {
            if ((dynamic_gain_tbl[i] > fin_gain_lotol) && (dynamic_gain_tbl[i] < fin_gain_uptol)) {
                tmp_gain += dynamic_gain_tbl[i];
                cnt++;
            }
        }
        if (cnt != 0)
            tmp_gain = tmp_gain / cnt;
        else
            tmp_gain = 1024;
        fin_gain = (fin_gain * 3 + tmp_gain) >> 2;
        if (handle->iq_sub.IQ_HDR.data[28] == 0)
            fin_gain = 1024;

        isp_hdr_cfg->reg_hdr_dyn_ratio0 = fin_gain;
        isp_hdr_cfg->reg_hdr_dyn_ratio1 = fin_gain;
        isp_hdr_cfg->reg_hdr_dyn_ratio2 = fin_gain;
        isp_hdr_cfg->reg_hdr_dyn_ratio3 = fin_gain;
        isp_hdr_cfg->reg_hdr_dyn_ratio4 = fin_gain;
        isp_hdr_cfg->reg_hdr_dyn_ratio5 = fin_gain;
        isp_hdr_cfg->reg_hdr_dyn_ratio6 = fin_gain;
        isp_hdr_cfg->reg_hdr_dyn_ratio7 = fin_gain;
        isp_hdr_cfg->reg_hdr_dyn_ratio8 = fin_gain;
        isp_hdr_cfg->reg_hdr_dyn_ratio9 = fin_gain;
        isp_hdr_cfg->reg_hdr_dyn_ratio10 = fin_gain;
        isp_hdr_cfg->reg_hdr_dyn_ratio11 = fin_gain;
        isp_hdr_cfg->reg_hdr_dyn_ratio12 = fin_gain;
        isp_hdr_cfg->reg_hdr_dyn_ratio13 = fin_gain;
        isp_hdr_cfg->reg_hdr_dyn_ratio14 = fin_gain;
        isp_hdr_cfg->reg_hdr_dyn_ratio15 = fin_gain;

        isp_hdr_cfg->reg_hdr_ywt_norm = MIN(0x10000 / MAX(isp_hdr_cfg->reg_hdr_ywt_th2 - isp_hdr_cfg->reg_hdr_ywt_th1, 1), 0xFFFF);
        isp_hdr_cfg->reg_hdr_ywt_nr_norm = MIN(0x10000 / MAX(isp_hdr_cfg->reg_hdr_ywt_nr_th2 - isp_hdr_cfg->reg_hdr_ywt_nr_th1, 1), 0xFFFF);
        isp_hdr_cfg->reg_hdr_exp_ratio = MAX((sw_hdr_sensor_exp_ratio >> 10) * 64, 128);

        isp_hdr_cfg->reg_hdr_ob_add_oft_r = 0;
        isp_hdr_cfg->reg_hdr_ob_add_oft_gr = 0;
        isp_hdr_cfg->reg_hdr_ob_add_oft_gb = 0;
        isp_hdr_cfg->reg_hdr_ob_add_oft_b = 0;
        isp_hdr_cfg->reg_hdr_luma_ob_minus_oft_r = 0;
        isp_hdr_cfg->reg_hdr_luma_ob_minus_oft_r_1 = 0;
        isp_hdr_cfg->reg_hdr_luma_ob_minus_oft_gr = 0;
        isp_hdr_cfg->reg_hdr_luma_ob_minus_oft_gr_1 = 0;
        isp_hdr_cfg->reg_hdr_luma_ob_minus_oft_gb = 0;
        isp_hdr_cfg->reg_hdr_luma_ob_minus_oft_gb_1 = 0;
        isp_hdr_cfg->reg_hdr_luma_ob_minus_oft_b = 0;
        isp_hdr_cfg->reg_hdr_luma_ob_minus_oft_b_1 = 0;
        isp_hdr_cfg->reg_hdr_long_obc_en = 0;
        isp_hdr_cfg->reg_hdr_short_obc_en = 0;
        isp_hdr_cfg->reg_hdr_long_wbg_en = 1;
        isp_hdr_cfg->reg_hdr_short_wbg_en = 1;
        isp_hdr_cfg->reg_hdr_long_wbg_gain_r = handle->IqInput->nAwbRx1024;
        isp_hdr_cfg->reg_hdr_long_wbg_gain_gr = handle->IqInput->nAwbGx1024;
        isp_hdr_cfg->reg_hdr_long_wbg_gain_gb = handle->IqInput->nAwbGx1024;
        isp_hdr_cfg->reg_hdr_long_wbg_gain_b = handle->IqInput->nAwbBx1024;
        isp_hdr_cfg->reg_hdr_short_wbg_gain_r = handle->IqInput->nAwbRx1024;
        isp_hdr_cfg->reg_hdr_short_wbg_gain_gr = handle->IqInput->nAwbGx1024;
        isp_hdr_cfg->reg_hdr_short_wbg_gain_gb = handle->IqInput->nAwbGx1024;
        isp_hdr_cfg->reg_hdr_short_wbg_gain_b = handle->IqInput->nAwbBx1024;
        isp_hdr_cfg->reg_hdr_short_yc_up = 0x3FFC00 / sw_hdr_sensor_exp_ratio;
        isp_hdr_cfg->reg_hdr_long_clip_ub = (isp_hdr_cfg->reg_hdr_l_val_scaling * 0xFFF + 512) >> 10;
        isp_hdr_cfg->reg_hdr_short_clip_ub = 0xFFF;
    }

    return 0;
}

int IspRegSetGAMA_16to12(iq_handle_t *handle, IQ_GAMA_16to12_CFG *cfg)
{
    int i;
    int str = DBG_IQ_GAMA_16to12_START + 1;
    int cnt = DBG_IQ_GAMA_16to12_END - DBG_IQ_GAMA_16to12_START - 1;

    for (i = 0; i < cnt; i++)
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_GAMA_16to12_offset[i], str + i);

    handle->IspRegShd->dirty[SHAD_GAMA_16to12] = 1;

    return 0;
}

int IspRegSetDPC(iq_handle_t *handle, IQ_DPC_CFG *cfg)
{
    int i;
    int str = DBG_IQ_DPC_START + 1;
    int cnt = DBG_IQ_DPC_END - DBG_IQ_DPC_START - 1;

    for (i = 0; i < cnt; i++)
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_DPC_offset[i], str + i);

    handle->IspRegShd->dirty[SHAD_DPC] = 1;

    return 0;
}

int IspRegSetGE(iq_handle_t *handle, IQ_GE_CFG *cfg)
{
    return 0;
}

int IspRegSetANTICT(iq_handle_t *handle, IQ_ANTICT_CFG *cfg)
{
    int i;
    int str = DBG_IQ_ANTICT_START + 1;
    int cnt = DBG_IQ_ANTICT_END - DBG_IQ_ANTICT_START - 1;

    for (i = 0; i < cnt; i++)
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_ANTICT_offset[i], str + i);

    handle->IspRegShd->dirty[SHAD_ANTICT] = 1;

    return 0;
}

int IspRegSetRGBIR(iq_handle_t *handle, IQ_RGBIR_CFG *cfg)
{
    int i;
    int str = DBG_IQ_RGBIR_START + 1;
    int cnt = DBG_IQ_RGBIR_END - DBG_IQ_RGBIR_START - 1;

    for (i = 0; i < cnt; i++)
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_RGBIR_offset[i], str + i);

    handle->IspRegShd->dirty[SHAD_RGBIR] = 1;

    return 0;
}

int IspRegSetGAMA_12to16(iq_handle_t *handle, IQ_GAMA_12to16_CFG *cfg)
{
    return 0;
}

void IspRegSetWDRLOC_LocalSizeEX(HalIspRegShadowPerFrame_t *handle, u16 u16Width, u16 u16Height, u16 u16Bg1Num, u8 u8Bg2Num)
{
    int i;
    u16 u16WHlimitation;
    u16 u16temp;
    u8 u8WdrEn = 0;
    u16 u16BoxW, u16BoxNum, u16Mode;
    u16 u16Bg1NumSet[3][4][2] = {
        {{16, 9}, {21, 12}, {25, 14}, {28, 16}},
        {{12, 9}, {16, 12}, {20, 15}, {24, 18}},
        {{10, 10}, {12, 12}, {15, 15}, {18, 18}},
    };
    u16 u16ly2_xnum, u16ly2_ynum, ly2_width;
    u16 u16ly2_s;
    u8 u8Max_ly2_s;

    u16Bg1Num = (u16Bg1Num > 0) ? (MIN(u16Bg1Num, 4) - 1) : 0;

    if (u16Width >= u16Height) {
        u16temp = (u16Height << 4) / u16Width;
        if (u16temp < 10)
            u16Mode = 0;
        else if (u16temp < 13)
            u16Mode = 1;
        else
            u16Mode = 2;

        u16BoxNum = u16Bg1NumSet[u16Mode][u16Bg1Num][0];
        u16BoxW = (u16Width - 1 + u16BoxNum) / u16BoxNum;

        if ((u16BoxW > 8) && (u16BoxW >= (u16Width >> 5)) && (u16BoxW <= (u32)(u16Width * 2) / 11) &&
            (u16BoxW >= (u16Height >> 5)) && (u16BoxW <= (u32)(u16Height * 2) / 11) && (u16Width >= 640)) {
            while ((u16BoxW * u16BoxNum - u16Width) > (u16BoxW >> 1))
                u16BoxNum--;
            u8WdrEn = 1;
        }

        handle->isp_wdr1_cfg.reg_wdr_bg1_xnum_m1 = u16BoxNum - 1;
        handle->isp_wdr1_cfg.reg_wdr_bg1_boxw = u16BoxW;
        handle->isp_wdr1_cfg.reg_wdr_bg1_boxh = u16BoxW;
        handle->isp_wdr1_cfg.reg_wdr_bg1_ynum_m1 = (u16Height + (u16BoxW >> 1)) / u16BoxW - 1;
    } else {
        u16temp = (u16Width << 4) / u16Height;
        if (u16temp < 10)
            u16Mode = 0;
        else if (u16temp < 13)
            u16Mode = 1;
        else
            u16Mode = 2;

        u16BoxNum = u16Bg1NumSet[u16Mode][u16Bg1Num][0];
        u16BoxW = (u16Height - 1 + u16BoxNum) / u16BoxNum;

        if ((u16BoxW > 8) && (u16BoxW >= (u16Width >> 5)) && (u16BoxW <= (u32)(u16Width * 2) / 11) &&
            (u16BoxW >= (u16Height >> 5)) && (u16BoxW <= (u32)(u16Height * 2) / 11) && (u16Height >= 640)) {
            while ((u16BoxW * u16BoxNum - u16Height) > (u16BoxW >> 1))
                u16BoxNum--;
            u8WdrEn = 1;
        }

        handle->isp_wdr1_cfg.reg_wdr_bg1_ynum_m1 = u16BoxNum - 1;
        handle->isp_wdr1_cfg.reg_wdr_bg1_boxh = u16BoxW;
        handle->isp_wdr1_cfg.reg_wdr_bg1_boxw = u16BoxW;
        handle->isp_wdr1_cfg.reg_wdr_bg1_xnum_m1 = (u16Width + (u16BoxW >> 1)) / u16BoxW - 1;
    }

    handle->isp_wdr1_cfg.reg_wdr_bg1_reci_mw = 0x10000 / handle->isp_wdr1_cfg.reg_wdr_bg1_boxw;
    handle->isp_wdr1_cfg.reg_wdr_bg1_reci_mh = 0x10000 / handle->isp_wdr1_cfg.reg_wdr_bg1_boxh;

    u16WHlimitation = MIN(u16Width, u16Height);
    if (u16WHlimitation >= 40) {
        u16WHlimitation = u16WHlimitation / 40;
        for (i = 0; i < 6;) {
            i++;
            u16WHlimitation = u16WHlimitation >> 1;
            if ((i == 6) || (u16WHlimitation == 0))
                break;
        }
        u8Max_ly2_s = MIN(i + 3, 8);

        if (9 - u8Bg2Num <= 3)
            u16ly2_s = 4;
        else
            u16ly2_s = MIN(u8Max_ly2_s, 9 - u8Bg2Num);

        ly2_width = 1 << u16ly2_s;
        u16ly2_xnum = (u16Width + (ly2_width >> 1)) / (1 << u16ly2_s);
        u16ly2_ynum = (u16Height + (ly2_width >> 1)) / (1 << u16ly2_s);

        handle->isp_wdr2_cfg.reg_wdr_bg2_ly2_s = u16ly2_s;
        handle->isp_wdr2_cfg.reg_wdr_bg2_ly2_wm1 = ly2_width - 1;
        handle->isp_wdr2_cfg.reg_wdr_bg2_ly2_xm1 = u16ly2_xnum - 1;
        handle->isp_wdr2_cfg.reg_wdr_bg2_ly2_ym1 = u16ly2_ynum - 1;
        handle->isp_wdr2_cfg.reg_wdr_bg2_ly3_wm1 = 0;
        handle->isp_wdr2_cfg.reg_wdr_bg2_ly3_xm1 = 0;
        handle->isp_wdr2_cfg.reg_wdr_bg2_ly3_ym1 = 0;
    } else {
        u8WdrEn = 0;
    }

    if (((handle->isp_wdr1_cfg.reg_wdr_bg1_xnum_m1 + 1) * (handle->isp_wdr1_cfg.reg_wdr_bg1_ynum_m1 + 1) > 512) ||
        ((handle->isp_wdr1_cfg.reg_wdr_bg1_xnum_m1 + 1) > (handle->isp_wdr1_cfg.reg_wdr_bg1_ynum_m1 + 1) * 3) ||
        ((handle->isp_wdr1_cfg.reg_wdr_bg1_ynum_m1 + 1) > (handle->isp_wdr1_cfg.reg_wdr_bg1_xnum_m1 + 1) * 3) ||
        (handle->isp_wdr1_cfg.reg_wdr_bg1_xnum_m1 < 5) || (handle->isp_wdr1_cfg.reg_wdr_bg1_ynum_m1 < 5) || (u8WdrEn == 0))
        handle->isp_wdr0_cfg.reg_wdr_en = 0;
}

int IspRegSetWDRLOC(iq_handle_t *handle, IQ_WDRLOC_CFG *cfg)
{
    int i;
    int str = DBG_IQ_WDRLOC_START + 1;
    int cnt = DBG_IQ_WDRLOC_END - DBG_IQ_WDRLOC_START - 1;

    if (handle->D3DCount != 0) {
        for (i = 0; i < 4; i++)
            ((MS_U16 *)&handle->iq_sub.IQ_WDRLOC.data[76])[i] = ((MS_U16 *)&handle->iq_sub.IQ_WDRLOC.data[76])[i] * (8 - handle->D3DCount) / 8;
    }

    for (i = 0; i < cnt; i++)
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_WDRLOC_offset[i], str + i);

    if (cfg->data[0] == 1)
        IspMLoadSetWDRLOC(handle);

    handle->IspRegShd->dirty[SHAD_WDRLOC] = 1;

    if ((handle->IqInput->nMode == IQ_MODE_HDR) || (handle->IqInput->nMode == IQ_MODE_HDR_EMBED)) {
        handle->IspRegShd->ShdPerFrame.isp_wdr0_cfg.reg_wdr_blend_v = 0;
        handle->IspRegShd->ShdPerFrame.isp_wdr0_cfg.reg_wdr_coer = 6;
        handle->IspRegShd->ShdPerFrame.isp_wdr0_cfg.reg_wdr_coeg = 10;
        handle->IspRegShd->ShdPerFrame.isp_wdr0_cfg.reg_wdr_coeb = 0;
        handle->IspRegShd->ShdPerFrame.isp_wdr0_cfg.reg_wdr_trunc_en = 0;
    } else {
        handle->IspRegShd->ShdPerFrame.isp_wdr0_cfg.reg_wdr_blend_v = 64;
        handle->IspRegShd->ShdPerFrame.isp_wdr0_cfg.reg_wdr_coer = 4;
        handle->IspRegShd->ShdPerFrame.isp_wdr0_cfg.reg_wdr_coeg = 8;
        handle->IspRegShd->ShdPerFrame.isp_wdr0_cfg.reg_wdr_coeb = 4;
        handle->IspRegShd->ShdPerFrame.isp_wdr0_cfg.reg_wdr_trunc_en = 1;
    }

    {
        int ImgWidth = handle->IqInput->nCropSizeW;
        int ImgHeight = handle->IqInput->nCropSizeH;
        MS_U32 TotalGain = handle->IqInput->nTotalGain;
        MS_U32 Shutter = handle->IqInput->nShutter;
        MS_U32 PreTotalGain = handle->PreTotalGain;
        MS_U32 PreShutter = handle->PreShutter;
        MS_U32 tmp, sft;
        MS_U64 nRemainder = 0;
        MS_U16 Bg1BoxNum, Bg2BoxNum;

        IspRegSetWDRLOC_LocalSizeEX(&handle->IspRegShd->ShdPerFrame, ImgWidth, ImgHeight, cfg->data[116], cfg->data[118]);

        Bg1BoxNum = handle->IspRegShd->ShdPerFrame.isp_wdr1_cfg.reg_wdr_bg1_xnum_m1;
        Bg2BoxNum = handle->IspRegShd->ShdPerFrame.isp_wdr2_cfg.reg_wdr_bg2_ly2_wm1;
        if ((handle->bg1_boxnum != Bg1BoxNum) || (handle->bg2_boxnum != Bg2BoxNum)) {
            if (handle->bg1_boxnum != 0) {
                handle->IspRegShd->dirty[SHAD_NR3D] = 1;
                handle->IspRegShd->Shd.isp_tnr_cfg.reg_tnr_str_y = 127;
                handle->IspRegShd->Shd.isp_tnr_cfg.reg_tnr_str_c = 127;
                handle->IspRegShd->ShdPerFrame.isp_wdr0_cfg.reg_wdr_syn_c1_1 = 0;
                handle->IspRegShd->ShdPerFrame.isp_wdr0_cfg.reg_wdr_syn_c1_2 = 0;
                handle->IspRegShd->ShdPerFrame.isp_wdr0_cfg.reg_wdr_syn_c1_4 = 0;
                handle->IspRegShd->ShdPerFrame.isp_wdr0_cfg.reg_wdr_syn_c1_3 = 0;
                handle->IspRegShd->ShdPerFrame.isp_wdr0_cfg.reg_wdr_syn_c2_1 = 0;
                handle->IspRegShd->ShdPerFrame.isp_wdr0_cfg.reg_wdr_syn_c2_2 = 0;
                handle->IspRegShd->ShdPerFrame.isp_wdr0_cfg.reg_wdr_syn_c2_3 = 0;
                handle->IspRegShd->ShdPerFrame.isp_wdr0_cfg.reg_wdr_syn_c2_4 = 0;
                handle->pIQ_IQTrigger(handle, IQ_IP_TRIG_CCT, ENU_NR3D);
                handle->pIQ_IQTrigger(handle, IQ_IP_TRIG_CCT, ENU_WDRLOC);
            }
            handle->bg1_boxnum = Bg1BoxNum;
            handle->bg2_boxnum = Bg2BoxNum;
        }

        if (handle->frameCnt == 0) {
            if ((handle->doIP1st[ENU_WDRLOC] == 0) && (cfg->data[0] == 1))
                handle->IspRegShd->ShdPerFrame.isp_wdr0_cfg.reg_wdr_frame_1st_en = 1;
            handle->IspRegShd->ShdPerFrame.isp_wdr0_cfg.reg_wdr_ef_ratio = 1024;
            handle->IspRegShd->ShdPerFrame.isp_wdr0_cfg.reg_wdr_ef_base = 0;
            handle->IspRegShd->ShdPerFrame.isp_wdr0_cfg.reg_wdr_efr_ratio = 1024;
            handle->IspRegShd->ShdPerFrame.isp_wdr0_cfg.reg_wdr_efr_base = 0;
        } else {
            handle->doIP1st[ENU_WDRLOC] = cfg->data[0];
            handle->IspRegShd->ShdPerFrame.isp_wdr0_cfg.reg_wdr_frame_1st_en = 0;
            if (((TotalGain == PreTotalGain) && (Shutter == PreShutter)) ||
                ((handle->IQAPI20.DUMMY_EX.stManual.stParaAPI.s16DummyEx1[0] >= 0) && (handle->IQAPI20.DUMMY_EX.bEnable == E_SS_IQ_TRUE))) {
                handle->IspRegShd->ShdPerFrame.isp_wdr0_cfg.reg_wdr_ef_ratio = 1024;
                handle->IspRegShd->ShdPerFrame.isp_wdr0_cfg.reg_wdr_ef_base = 0;
                handle->IspRegShd->ShdPerFrame.isp_wdr0_cfg.reg_wdr_efr_ratio = 1024;
                handle->IspRegShd->ShdPerFrame.isp_wdr0_cfg.reg_wdr_efr_base = 0;
            } else {
                handle->IspRegShd->ShdPerFrame.isp_3dnr0_cfg.reg_bn_log_out_5 = 9;

                tmp = CamOsMathDivU64(((MS_U64)PreTotalGain * PreShutter) << 10, MAX((MS_U64)TotalGain * Shutter, 1), &nRemainder);
                if (tmp >= 0x4000)
                    sft = 3;
                else if (tmp >= 0x2000)
                    sft = 2;
                else if (tmp >= 0x1000)
                    sft = 1;
                else
                    sft = 0;
                handle->IspRegShd->ShdPerFrame.isp_wdr0_cfg.reg_wdr_ef_ratio = MIN(tmp >> sft, 0xFFF);
                handle->IspRegShd->ShdPerFrame.isp_wdr0_cfg.reg_wdr_ef_base = sft;

                tmp = CamOsMathDivU64(((MS_U64)TotalGain * Shutter) << 10, MAX((MS_U64)PreTotalGain * PreShutter, 1), &nRemainder);
                if (tmp >= 0x4000)
                    sft = 3;
                else if (tmp >= 0x2000)
                    sft = 2;
                else if (tmp >= 0x1000)
                    sft = 1;
                else
                    sft = 0;
                handle->IspRegShd->ShdPerFrame.isp_wdr0_cfg.reg_wdr_efr_ratio = MIN(tmp >> sft, 0xFFF);
                handle->IspRegShd->ShdPerFrame.isp_wdr0_cfg.reg_wdr_efr_base = sft;
            }
        }

        handle->PreTotalGain = TotalGain;
        handle->PreShutter = Shutter;
    }

    return 0;
}

int IspRegSetSpikeNR(iq_handle_t *handle, IQ_SpikeNR_CFG *cfg)
{
    int i;
    int str = DBG_IQ_SpikeNR_START + 1;
    int cnt = DBG_IQ_SpikeNR_END - DBG_IQ_SpikeNR_START - 1;

    for (i = 0; i < cnt; i++)
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_SpikeNR_offset[i], str + i);

    handle->IspRegShd->dirty[SHAD_SpikeNR] = 1;

    {
        Infinity6c_reg_isp_ct_spk *isp_ct_spk_cfg = &handle->IspRegShd->Shd.isp_ct_spk_cfg;

        isp_ct_spk_cfg->reg_spk_blend_slope0 = (isp_ct_spk_cfg->reg_spk_blend_out0 * 1024) / isp_ct_spk_cfg->reg_spk_blend_in0;
        isp_ct_spk_cfg->reg_spk_blend_slope1 = ((isp_ct_spk_cfg->reg_spk_blend_out1 - isp_ct_spk_cfg->reg_spk_blend_out0) * 1024) /
                                               (isp_ct_spk_cfg->reg_spk_blend_in1 - isp_ct_spk_cfg->reg_spk_blend_in0);
        isp_ct_spk_cfg->reg_spk_blend_slope2 = ((isp_ct_spk_cfg->reg_spk_blend_out2 - isp_ct_spk_cfg->reg_spk_blend_out1) * 1024) /
                                               (isp_ct_spk_cfg->reg_spk_blend_in2 - isp_ct_spk_cfg->reg_spk_blend_in1);
        isp_ct_spk_cfg->reg_spk_blend_slope3 = ((isp_ct_spk_cfg->reg_spk_blend_out3 - isp_ct_spk_cfg->reg_spk_blend_out2) * 1024) /
                                               (isp_ct_spk_cfg->reg_spk_blend_in3 - isp_ct_spk_cfg->reg_spk_blend_in2);
        isp_ct_spk_cfg->reg_spk_blend_slope4 = ((isp_ct_spk_cfg->reg_spk_blend_out4 - isp_ct_spk_cfg->reg_spk_blend_out3) * 1024) /
                                               (isp_ct_spk_cfg->reg_spk_blend_in4 - isp_ct_spk_cfg->reg_spk_blend_in3);
        isp_ct_spk_cfg->reg_spk_blend_slope5 = ((1024 - isp_ct_spk_cfg->reg_spk_blend_out4) * 1024) / (600 - isp_ct_spk_cfg->reg_spk_blend_in4);
    }

    return 0;
}

int IspRegSetSDC(iq_handle_t *handle, IQ_SDC_CFG *cfg)
{
    int i;
    int str = DBG_IQ_SDC_START + 1;
    int cnt = DBG_IQ_SDC_END - DBG_IQ_SDC_START - 1;

    for (i = 0; i < cnt; i++)
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_SDC_offset[i], str + i);

    handle->IspRegShd->dirty[SHAD_SDC] = 1;

    if (cfg->data[0] == 1)
        IspMLoadSetSDC(handle);

    {
        Infinity6c_reg_isp_dpc *isp_dpc_cfg = &handle->IspRegShd->Shd.isp_dpc_cfg;

        isp_dpc_cfg->reg_def_pix_crop_x_end = handle->IqInput->nCropSizeW - 1;
        isp_dpc_cfg->reg_def_pix_crop_y_end = handle->IqInput->nCropSizeH - 1;
    }

    return 0;
}

int IspRegSetDM(iq_handle_t *handle, IQ_DM_CFG *cfg)
{
    int i;
    int str = DBG_IQ_DM_START + 1;
    int cnt = DBG_IQ_DM_END - DBG_IQ_DM_START - 1;

    for (i = 0; i < cnt; i++)
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_DM_offset[i], str + i);

    handle->IspRegShd->dirty[SHAD_DM] = 1;

    return 0;
}

int IspRegSetCCM(iq_handle_t *handle, IQ_CCM_CFG *cfg)
{
    int i;
    int str = DBG_IQ_CCM_START + 1;
    int cnt = DBG_IQ_CCM_END - DBG_IQ_CCM_START - 1;

    for (i = 0; i < cnt; i++)
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_CCM_offset[i], str + i);

    handle->IspRegShd->dirty[SHAD_CCM] = 1;

    return 0;
}

int IspRegSetHSV(iq_handle_t *handle, IQ_HSV_CFG *cfg)
{
    int i;
    int str = DBG_IQ_HSV_START + 1;
    int cnt = DBG_IQ_HSV_END - DBG_IQ_HSV_START - 1;

    for (i = 0; i < cnt; i++)
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_HSV_offset[i], str + i);

    handle->IspRegShd->dirty[SHAD_HSV] = 1;

    return 0;
}

int IspRegSetGAMA_C2A_ISP(iq_handle_t *handle, IQ_GAMA_C2A_ISP_CFG *cfg)
{
    int i;
    int str = DBG_IQ_GAMA_C2A_ISP_START + 1;
    int cnt = DBG_IQ_GAMA_C2A_ISP_END - DBG_IQ_GAMA_C2A_ISP_START - 1;

    for (i = 0; i < cnt; i++)
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_GAMA_C2A_ISP_offset[i], str + i);

    handle->IspRegShd->dirty[SHAD_GAMA_C2A_ISP] = 1;

    if (cfg->data[0] == 1)
        IspMLoadSetGAMA_C2A_ISP(handle);

    return 0;
}

int IspRegSetR2Y(iq_handle_t *handle, IQ_R2Y_CFG *cfg)
{
    int i;
    int str = DBG_IQ_R2Y_START + 1;
    int cnt = DBG_IQ_R2Y_END - DBG_IQ_R2Y_START - 1;

    for (i = 0; i < cnt; i++)
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_R2Y_offset[i], str + i);

    handle->IspRegShd->dirty[SHAD_R2Y] = 1;

    return 0;
}

int IspRegSetNLM(iq_handle_t *handle, IQ_NLM_CFG *cfg)
{
    return 0;
}

int IspRegSetXNR(iq_handle_t *handle, IQ_XNR_CFG *cfg)
{
    int i;
    int str = DBG_IQ_XNR_START + 1;
    int cnt = DBG_IQ_XNR_END - DBG_IQ_XNR_START - 1;

    for (i = 0; i < cnt; i++)
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_XNR_offset[i], str + i);

    handle->IspRegShd->dirty[SHAD_XNR] = 1;

    return 0;
}

int IspRegSetYEE(iq_handle_t *handle, IQ_YEE_CFG *cfg)
{
    int i;
    int str = DBG_IQ_YEE_START + 1;
    int cnt = DBG_IQ_YEE_END - DBG_IQ_YEE_START - 1;
    MS_U8 flt_choose;

    if ((handle->IQAPI20.DUMMY_EX.stManual.stParaAPI.s16DummyEx1[1] > 0) && (handle->iq_sub.IQ_YEE.data[578] == 1))
        handle->iq_sub.IQ_YEE.data[14] = MIN(handle->IQAPI20.DUMMY_EX.stManual.stParaAPI.s16DummyEx1[1], 3);

    for (i = 0; i < cnt; i++)
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_YEE_offset[i], str + i);

    handle->IspRegShd->dirty[SHAD_YEE] = 1;

    if (handle->YEE_Copied == 0) {
        Infinity6c_reg_isp_yee00 *isp_yee00_cfg = &handle->IspRegShd->Shd.isp_yee00_cfg;

        for (i = 0; i < 2; i++)
            handle->YEE_FLT[0 + i] = ((MS_U32 *)isp_yee00_cfg)[Regmap[DBG_IQ_INIT_YEE_FLT_H_VH_CEN].offset + i];
        for (i = 0; i < 11; i++)
            handle->YEE_FLT[2 + i] = ((MS_U32 *)isp_yee00_cfg)[Regmap[DBG_IQ_INIT_YEE_FLT_H_VH].offset + i];
        for (i = 0; i < 6; i++)
            handle->YEE_FLT[13 + i] = ((MS_U32 *)isp_yee00_cfg)[Regmap[DBG_IQ_INIT_YEE_FLT_H_EI].offset + i];
        handle->YEE_FLT[19] = isp_yee00_cfg->reg_yee_flt_h_vh_sft;
        handle->YEE_FLT[20] = isp_yee00_cfg->reg_yee_flt_h_vh_gain;
        handle->YEE_FLT[21] = isp_yee00_cfg->reg_yee_flt_h_nz_sft;
        handle->YEE_FLT[22] = isp_yee00_cfg->reg_yee_flt_h_nz_gain;
        handle->YEE_FLT[23] = isp_yee00_cfg->reg_yee_flt_h_ei_sft;
        handle->YEE_FLT[24] = isp_yee00_cfg->reg_yee_flt_h_ei_gain;
        handle->YEE_FLT[25] = isp_yee00_cfg->reg_yee_flt_h_all_sft;
        handle->YEE_FLT[26] = isp_yee00_cfg->reg_yee_flt_h_all_gain;

        for (i = 0; i < 2; i++)
            handle->YEE_FLT[27 + i] = ((MS_U32 *)isp_yee00_cfg)[Regmap[DBG_IQ_INIT_YEE_FLT_M_VH_CEN].offset + i];
        for (i = 0; i < 11; i++)
            handle->YEE_FLT[29 + i] = ((MS_U32 *)isp_yee00_cfg)[Regmap[DBG_IQ_INIT_YEE_FLT_M_VH].offset + i];
        for (i = 0; i < 6; i++)
            handle->YEE_FLT[40 + i] = ((MS_U32 *)isp_yee00_cfg)[Regmap[DBG_IQ_INIT_YEE_FLT_M_EI].offset + i];
        handle->YEE_FLT[46] = isp_yee00_cfg->reg_yee_flt_m_vh_sft;
        handle->YEE_FLT[47] = isp_yee00_cfg->reg_yee_flt_m_vh_gain;
        handle->YEE_FLT[48] = isp_yee00_cfg->reg_yee_flt_m_nz_sft;
        handle->YEE_FLT[49] = isp_yee00_cfg->reg_yee_flt_m_nz_gain;
        handle->YEE_FLT[50] = isp_yee00_cfg->reg_yee_flt_m_ei_sft;
        handle->YEE_FLT[51] = isp_yee00_cfg->reg_yee_flt_m_ei_gain;
        handle->YEE_FLT[52] = isp_yee00_cfg->reg_yee_flt_m_all_sft;
        handle->YEE_FLT[53] = isp_yee00_cfg->reg_yee_flt_m_all_gain;

        for (i = 0; i < 2; i++)
            handle->YEE_FLT[54 + i] = ((MS_U32 *)isp_yee00_cfg)[Regmap[DBG_IQ_INIT_YEE_FLT_ML_VH_CEN].offset + i];
        for (i = 0; i < 8; i++)
            handle->YEE_FLT[56 + i] = ((MS_U32 *)isp_yee00_cfg)[Regmap[DBG_IQ_INIT_YEE_FLT_ML_VH].offset + i];
        for (i = 0; i < 3; i++)
            handle->YEE_FLT[64 + i] = ((MS_U32 *)isp_yee00_cfg)[Regmap[DBG_IQ_INIT_YEE_FLT_ML_ALL].offset + i];
        for (i = 0; i < 6; i++)
            handle->YEE_FLT[67 + i] = ((MS_U32 *)isp_yee00_cfg)[Regmap[DBG_IQ_INIT_YEE_FLT_ML_EI].offset + i];
        handle->YEE_FLT[73] = isp_yee00_cfg->reg_yee_flt_ml_vh_sft;
        handle->YEE_FLT[74] = isp_yee00_cfg->reg_yee_flt_ml_vh_gain;
        handle->YEE_FLT[75] = isp_yee00_cfg->reg_yee_flt_ml_nz_sft;
        handle->YEE_FLT[76] = isp_yee00_cfg->reg_yee_flt_ml_nz_gain;
        handle->YEE_FLT[77] = isp_yee00_cfg->reg_yee_flt_ml_ei_sft;
        handle->YEE_FLT[78] = isp_yee00_cfg->reg_yee_flt_ml_ei_gain;
        handle->YEE_FLT[79] = isp_yee00_cfg->reg_yee_flt_ml_all_sft;
        handle->YEE_FLT[80] = isp_yee00_cfg->reg_yee_flt_ml_all_gain;

        handle->YEE_Copied = 1;
    }

    flt_choose = 0;
    if ((handle->IQAPI20.DUMMY_EX.bEnable == E_SS_IQ_TRUE) && (handle->IQAPI20.DUMMY_EX.stManual.stParaAPI.s16DummyEx0[4] >= 0) &&
        (handle->IQAPI20.DUMMY_EX.stManual.stParaAPI.s16DummyEx0[4] < 3))
        flt_choose = handle->IQAPI20.DUMMY_EX.stManual.stParaAPI.s16DummyEx0[4];
    for (i = 0; i < 2; i++)
        ((MS_U32 *)&handle->IspRegShd->Shd.isp_yee00_cfg)[Regmap[DBG_IQ_INIT_YEE_FLT_H_VH_CEN].offset + i] = handle->YEE_FLT[flt_choose * 27 + 0 + i];
    for (i = 0; i < 11; i++)
        ((MS_U32 *)&handle->IspRegShd->Shd.isp_yee00_cfg)[Regmap[DBG_IQ_INIT_YEE_FLT_H_VH].offset + i] = handle->YEE_FLT[flt_choose * 27 + 2 + i];
    for (i = 0; i < 6; i++)
        ((MS_U32 *)&handle->IspRegShd->Shd.isp_yee00_cfg)[Regmap[DBG_IQ_INIT_YEE_FLT_H_EI].offset + i] = handle->YEE_FLT[flt_choose * 27 + 13 + i];
    handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_h_vh_sft = handle->YEE_FLT[flt_choose * 27 + 19];
    handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_h_vh_gain = handle->YEE_FLT[flt_choose * 27 + 20];
    handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_h_nz_sft = handle->YEE_FLT[flt_choose * 27 + 21];
    handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_h_nz_gain = handle->YEE_FLT[flt_choose * 27 + 22];
    handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_h_ei_sft = handle->YEE_FLT[flt_choose * 27 + 23];
    handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_h_ei_gain = handle->YEE_FLT[flt_choose * 27 + 24];
    handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_h_all_sft = handle->YEE_FLT[flt_choose * 27 + 25];
    handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_h_all_gain = handle->YEE_FLT[flt_choose * 27 + 26];

    flt_choose = 1;
    if ((handle->IQAPI20.DUMMY_EX.bEnable == E_SS_IQ_TRUE) && (handle->IQAPI20.DUMMY_EX.stManual.stParaAPI.s16DummyEx0[5] >= 0) &&
        (handle->IQAPI20.DUMMY_EX.stManual.stParaAPI.s16DummyEx0[5] < 3))
        flt_choose = handle->IQAPI20.DUMMY_EX.stManual.stParaAPI.s16DummyEx0[5];
    for (i = 0; i < 2; i++)
        ((MS_U32 *)&handle->IspRegShd->Shd.isp_yee00_cfg)[Regmap[DBG_IQ_INIT_YEE_FLT_M_VH_CEN].offset + i] = handle->YEE_FLT[flt_choose * 27 + 0 + i];
    for (i = 0; i < 11; i++)
        ((MS_U32 *)&handle->IspRegShd->Shd.isp_yee00_cfg)[Regmap[DBG_IQ_INIT_YEE_FLT_M_VH].offset + i] = handle->YEE_FLT[flt_choose * 27 + 2 + i];
    for (i = 0; i < 6; i++)
        ((MS_U32 *)&handle->IspRegShd->Shd.isp_yee00_cfg)[Regmap[DBG_IQ_INIT_YEE_FLT_M_EI].offset + i] = handle->YEE_FLT[flt_choose * 27 + 13 + i];
    handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_m_vh_sft = handle->YEE_FLT[flt_choose * 27 + 19];
    handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_m_vh_gain = handle->YEE_FLT[flt_choose * 27 + 20];
    handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_m_nz_sft = handle->YEE_FLT[flt_choose * 27 + 21];
    handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_m_nz_gain = handle->YEE_FLT[flt_choose * 27 + 22];
    handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_m_ei_sft = handle->YEE_FLT[flt_choose * 27 + 23];
    handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_m_ei_gain = handle->YEE_FLT[flt_choose * 27 + 24];
    handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_m_all_sft = handle->YEE_FLT[flt_choose * 27 + 25];
    handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_m_all_gain = handle->YEE_FLT[flt_choose * 27 + 26];

    flt_choose = 2;
    if ((handle->IQAPI20.DUMMY_EX.bEnable == E_SS_IQ_TRUE) && (handle->IQAPI20.DUMMY_EX.stManual.stParaAPI.s16DummyEx0[6] >= 0) &&
        (handle->IQAPI20.DUMMY_EX.stManual.stParaAPI.s16DummyEx0[6] < 3))
        flt_choose = handle->IQAPI20.DUMMY_EX.stManual.stParaAPI.s16DummyEx0[6];
    for (i = 0; i < 2; i++)
        ((MS_U32 *)&handle->IspRegShd->Shd.isp_yee00_cfg)[Regmap[DBG_IQ_INIT_YEE_FLT_ML_VH_CEN].offset + i] = handle->YEE_FLT[flt_choose * 27 + 0 + i];
    for (i = 0; i < 8; i++)
        ((MS_U32 *)&handle->IspRegShd->Shd.isp_yee00_cfg)[Regmap[DBG_IQ_INIT_YEE_FLT_ML_VH].offset + i] = handle->YEE_FLT[flt_choose * 27 + 2 + i];
    for (i = 0; i < 3; i++)
        ((MS_U32 *)&handle->IspRegShd->Shd.isp_yee00_cfg)[Regmap[DBG_IQ_INIT_YEE_FLT_ML_ALL].offset + i] = handle->YEE_FLT[flt_choose * 27 + 10 + i];
    for (i = 0; i < 6; i++)
        ((MS_U32 *)&handle->IspRegShd->Shd.isp_yee00_cfg)[Regmap[DBG_IQ_INIT_YEE_FLT_ML_EI].offset + i] = handle->YEE_FLT[flt_choose * 27 + 13 + i];
    handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_ml_vh_sft = handle->YEE_FLT[flt_choose * 27 + 19];
    handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_ml_vh_gain = handle->YEE_FLT[flt_choose * 27 + 20];
    handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_ml_nz_sft = handle->YEE_FLT[flt_choose * 27 + 21];
    handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_ml_nz_gain = handle->YEE_FLT[flt_choose * 27 + 22];
    handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_ml_ei_sft = handle->YEE_FLT[flt_choose * 27 + 23];
    handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_ml_ei_gain = handle->YEE_FLT[flt_choose * 27 + 24];
    handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_ml_all_sft = handle->YEE_FLT[flt_choose * 27 + 25];
    handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_ml_all_gain = handle->YEE_FLT[flt_choose * 27 + 26];

    {
        Infinity6c_reg_isp_ee *isp_ee_cfg = &handle->IspRegShd->Shd.isp_ee_cfg;

        isp_ee_cfg->reg_ee_sat_slope = 4096 / MAX(isp_ee_cfg->reg_ee_sat_th2 - isp_ee_cfg->reg_ee_sat_th1, 1);
    }

    return 0;
}

int IspRegSetYEE1(iq_handle_t *handle, IQ_YEE1_CFG *cfg)
{
    int i;
    int str = DBG_IQ_YEE1_START + 1;
    int cnt = DBG_IQ_YEE1_END - DBG_IQ_YEE1_START - 1;

    if ((handle->IQAPI20.DUMMY_EX.stManual.stParaAPI.s16DummyEx1[2] > 0) && (handle->iq_sub.IQ_YEE1.data[390] == 1))
        handle->iq_sub.IQ_YEE1.data[10] = MIN(handle->IQAPI20.DUMMY_EX.stManual.stParaAPI.s16DummyEx1[2], 2);

    for (i = 0; i < cnt; i++)
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_YEE1_offset[i], str + i);

    handle->IspRegShd->dirty[SHAD_YEE1] = 1;

    {
        Infinity6c_reg_isp_ee *isp_ee_cfg = &handle->IspRegShd->Shd.isp_ee_cfg;

        isp_ee_cfg->reg_ee1_sat_slope = 4096 / MAX(isp_ee_cfg->reg_ee1_sat_th2 - isp_ee_cfg->reg_ee1_sat_th1, 1);
    }

    return 0;
}

int IspRegSetSIIR(iq_handle_t *handle, IQ_SIIR_CFG *cfg)
{
    int i;
    int str = DBG_IQ_SIIR_START + 1;
    int cnt = DBG_IQ_SIIR_END - DBG_IQ_SIIR_START - 1;

    for (i = 0; i < cnt; i++)
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_SIIR_offset[i], str + i);

    handle->IspRegShd->dirty[SHAD_SIIR] = 1;

    return 0;
}

int IspRegSetACLUT(iq_handle_t *handle, IQ_ACLUT_CFG *cfg)
{
    return 0;
}

int IspRegSetPFC(iq_handle_t *handle, IQ_PFC_CFG *cfg)
{
    int i;
    int str = DBG_IQ_PFC_START + 1;
    int cnt = DBG_IQ_PFC_END - DBG_IQ_PFC_START - 1;

    for (i = 0; i < cnt; i++)
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_PFC_offset[i], str + i);

    handle->IspRegShd->dirty[SHAD_PFC] = 1;

    return 0;
}

int IspRegSetGNR(iq_handle_t *handle, IQ_GNR_CFG *cfg)
{
    int i;
    int str = DBG_IQ_GNR_START + 1;
    int cnt = DBG_IQ_GNR_END - DBG_IQ_GNR_START - 1;
    int cenX, cenY, DistSft;

    for (i = 0; i < cnt; i++)
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_GNR_offset[i], str + i);

    handle->IspRegShd->dirty[SHAD_GNR] = 1;

    cenX = handle->IqInput->nCropSizeW >> 1;
    cenY = handle->IqInput->nCropSizeH >> 1;
    DistSft = Ceil_Log2(cenX * cenX + cenY * cenY);

    {
        Infinity6c_reg_isp_mlnr0 *isp_mlnr0_cfg = &handle->IspRegShd->ShdPerFrame.isp_mlnr0_cfg;

        isp_mlnr0_cfg->reg_mlnr_cen_x = cenX;
        isp_mlnr0_cfg->reg_mlnr_cen_y = cenY;
        isp_mlnr0_cfg->reg_mlnr_dist_sft = DistSft - 10;
        isp_mlnr0_cfg->reg_mlnr_str_by_sat_slope = 4096 / MAX(isp_mlnr0_cfg->reg_mlnr_str_by_sat_th2 - isp_mlnr0_cfg->reg_mlnr_str_by_sat_th1, 1);
    }

    return 0;
}

int IspRegSetWDRGBL(iq_handle_t *handle, IQ_WDRGBL_CFG *cfg)
{
    return 0;
}

int IspRegSetLCE(iq_handle_t *handle, IQ_LCE_CFG *cfg)
{
    return 0;
}

int IspRegSetDLC(iq_handle_t *handle, IQ_DLC_CFG *cfg)
{
    return 0;
}

int IspRegSetUVC(iq_handle_t *handle, IQ_UVC_CFG *cfg)
{
    return 0;
}

int IspRegSetIXC(iq_handle_t *handle, IQ_IXC_CFG *cfg)
{
    return 0;
}

int IspRegSetFCC(iq_handle_t *handle, IQ_FCC_CFG *cfg)
{
    return 0;
}

int IspRegSetACK(iq_handle_t *handle, IQ_ACK_CFG *cfg)
{
    return 0;
}

int IspRegSetADJUV(iq_handle_t *handle, IQ_ADJUV_CFG *cfg)
{
    int i;
    int str = DBG_IQ_ADJUV_START + 1;
    int cnt = DBG_IQ_ADJUV_END - DBG_IQ_ADJUV_START - 1;

    for (i = 0; i < cnt; i++)
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_ADJUV_offset[i], str + i);

    handle->IspRegShd->dirty[SHAD_ADJUV] = 1;

    return 0;
}

int IspRegSetMXNR(iq_handle_t *handle, IQ_MXNR_CFG *cfg)
{
    return 0;
}

int IspRegSetYUVGAMA(iq_handle_t *handle, IQ_YUVGAMA_CFG *cfg)
{
    int i;
    int str = DBG_IQ_YUVGAMA_START + 1;
    int cnt = DBG_IQ_YUVGAMA_END - DBG_IQ_YUVGAMA_START - 1;

    for (i = 0; i < cnt; i++)
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_YUVGAMA_offset[i], str + i);

    handle->IspRegShd->dirty[SHAD_YUVGAMA] = 1;

    if (cfg->data[0] == 1)
        IspMLoadSetYUVGAMA(handle);

    return 0;
}

int IspRegSetYCUVM10(iq_handle_t *handle, IQ_YCUVM10_CFG *cfg)
{
    int i;
    int str = DBG_IQ_YCUVM10_START + 1;
    int cnt = DBG_IQ_YCUVM10_END - DBG_IQ_YCUVM10_START - 1;

    for (i = 0; i < cnt; i++)
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_YCUVM10_offset[i], str + i);

    handle->IspRegShd->dirty[SHAD_YCUVM10] = 1;

    return 0;
}

inline int IspRegSetROI(iq_handle_t *handle)
{
    return 0;
}

int IspRegSetCOLORTRANS(iq_handle_t *handle, IQ_COLORTRANS_CFG *cfg)
{
    int i;
    int str = DBG_IQ_COLORTRANS_START + 1;
    int cnt = DBG_IQ_COLORTRANS_END - DBG_IQ_COLORTRANS_START - 1;

    for (i = 0; i < cnt; i++)
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_COLORTRANS_offset[i], str + i);

    handle->pIQ_IQTrigger(handle, IQ_IP_TRIG_CCT, ENU_YCUVM10);
    handle->IspRegShd->dirty[SHAD_COLORTRANS] = 1;

    return 0;
}

int IspMLoadSetFPN_DF(iq_handle_t *handle)
{
    return 0;
}

int IspMLoadSetFPN(iq_handle_t *handle)
{
    return 0;
}

int IspMLoadSetFPN_P1(iq_handle_t *handle)
{
    return 0;
}

int IspMLoadSetGAMA_16to16_ISP(iq_handle_t *handle)
{
    return 0;
}

int IspMLoadSetGAMA_C2C_P1_ISP(iq_handle_t *handle)
{
    return 0;
}

int IspMLoadSetALSC(iq_handle_t *handle)
{
    int i;

    for (i = 0; i < handle->uALSCTblW * handle->uALSCTblH; i++) {
        handle->MloadShd->Shd.i6c_alsc_p0[i * 4 + 0] = ((MS_U16 *)&handle->iq_sub.IQ_ALSC.data[74])[i];
        handle->MloadShd->Shd.i6c_alsc_p0[i * 4 + 1] = ((MS_U16 *)&handle->iq_sub.IQ_ALSC.data[992])[i];
        handle->MloadShd->Shd.i6c_alsc_p0[i * 4 + 2] = ((MS_U16 *)&handle->iq_sub.IQ_ALSC.data[1910])[i];
        handle->MloadShd->Shd.i6c_alsc_p0[i * 4 + 3] = 0;
    }

    handle->MloadShd->dirty[E_SHAD_MLOAD_ALSC_P0] = 1;

    return 0;
}

int IspMLoadSetALSC_P1(iq_handle_t *handle)
{
    return 0;
}

int IspMLoadSetWDRLOC(iq_handle_t *handle)
{
    int i;

    WDR_TBL0_33(0, 178);
    WDR_TBL0_33(32, 244);
    WDR_TBL0_33(64, 310);
    WDR_TBL0_20(96, 634);
    WDR_TBL0_20(128, 674);

    handle->MloadShd->Shd.i6c_wdr_tbl0[160] = WDR_PACK0(WDR_U16(978), WDR_U8(980));
    handle->MloadShd->Shd.i6c_wdr_tbl0[161] = WDR_NIB4(981);
    handle->MloadShd->Shd.i6c_wdr_tbl0[162] = WDR_U8(985) + (WDR_U8(986) << 4) + (WDR_U8(987) << 8);
    handle->MloadShd->Shd.i6c_wdr_tbl0[163] = 0;
    handle->MloadShd->Shd.i6c_wdr_tbl0[164] = WDR_U16(988) << 12;
    handle->MloadShd->Shd.i6c_wdr_tbl0[165] = WDR_PACK1(WDR_U16(988), WDR_U16(990));
    handle->MloadShd->Shd.i6c_wdr_tbl0[166] = WDR_PACK2(WDR_U16(990), WDR_U16(992));
    handle->MloadShd->Shd.i6c_wdr_tbl0[167] = 0;
    WDR_GROUP(handle->MloadShd->Shd.i6c_wdr_tbl0, 168, 994);
    handle->MloadShd->Shd.i6c_wdr_tbl0[172] = WDR_PACK0(WDR_U16(1002), WDR_U16(1004));
    handle->MloadShd->Shd.i6c_wdr_tbl0[173] = WDR_PACK1(WDR_U16(1004), 0);
    handle->MloadShd->Shd.i6c_wdr_tbl0[174] = 0;
    handle->MloadShd->Shd.i6c_wdr_tbl0[175] = 0;
    handle->MloadShd->Shd.i6c_wdr_tbl0[176] = 0;
    handle->MloadShd->Shd.i6c_wdr_tbl0[177] = WDR_U16(1006) << 8;
    handle->MloadShd->Shd.i6c_wdr_tbl0[178] = WDR_PACK2(WDR_U16(1006), WDR_U16(1008));
    handle->MloadShd->Shd.i6c_wdr_tbl0[179] = 0;
    WDR_GROUP(handle->MloadShd->Shd.i6c_wdr_tbl0, 180, 1010);
    handle->MloadShd->Shd.i6c_wdr_tbl0[184] = WDR_PACK0(WDR_U16(1018), WDR_U16(1020));
    handle->MloadShd->Shd.i6c_wdr_tbl0[185] = WDR_PACK1(WDR_U16(1020), WDR_U16(1022));
    handle->MloadShd->Shd.i6c_wdr_tbl0[186] = WDR_PACK2(WDR_U16(1022), 0);

    if (handle->frameCnt != 0) {
        for (i = 0; i < 44; i++)
            handle->MloadShd->Shd.i6c_wdr_tbl1[i] = handle->MloadShd->Shd.i6c_wdr_tbl1[i + 44];
    }

    if (handle->IqInput->nMode == IQ_MODE_HDR)
        WDR_TBL1(472, 504);
    else
        WDR_TBL1(376, 408);

    for (i = 0; i < 11; i++) {
        handle->MloadShd->Shd.i6c_wdr_tbl2[0 + i * 4 + 0] = WDR_U16(568 + i * 6);
        handle->MloadShd->Shd.i6c_wdr_tbl2[0 + i * 4 + 1] = WDR_U16(570 + i * 6);
        handle->MloadShd->Shd.i6c_wdr_tbl2[0 + i * 4 + 2] = WDR_U16(572 + i * 6);
        handle->MloadShd->Shd.i6c_wdr_tbl2[0 + i * 4 + 3] = 0;
    }
    for (i = 0; i < 11; i++) {
        handle->MloadShd->Shd.i6c_wdr_tbl2[44 + i * 4 + 0] = WDR_U16(714 + i * 6);
        handle->MloadShd->Shd.i6c_wdr_tbl2[44 + i * 4 + 1] = WDR_U16(716 + i * 6);
        handle->MloadShd->Shd.i6c_wdr_tbl2[44 + i * 4 + 2] = WDR_U16(718 + i * 6);
        handle->MloadShd->Shd.i6c_wdr_tbl2[44 + i * 4 + 3] = 0;
    }
    for (i = 0; i < 11; i++) {
        handle->MloadShd->Shd.i6c_wdr_tbl2[88 + i * 4 + 0] = WDR_U16(780 + i * 6);
        handle->MloadShd->Shd.i6c_wdr_tbl2[88 + i * 4 + 1] = WDR_U16(782 + i * 6);
        handle->MloadShd->Shd.i6c_wdr_tbl2[88 + i * 4 + 2] = WDR_U16(784 + i * 6);
        handle->MloadShd->Shd.i6c_wdr_tbl2[88 + i * 4 + 3] = 0;
    }
    for (i = 0; i < 11; i++) {
        handle->MloadShd->Shd.i6c_wdr_tbl2[132 + i * 4 + 0] = WDR_U16(846 + i * 6);
        handle->MloadShd->Shd.i6c_wdr_tbl2[132 + i * 4 + 1] = WDR_U16(848 + i * 6);
        handle->MloadShd->Shd.i6c_wdr_tbl2[132 + i * 4 + 2] = WDR_U16(850 + i * 6);
        handle->MloadShd->Shd.i6c_wdr_tbl2[132 + i * 4 + 3] = 0;
    }
    for (i = 0; i < 11; i++) {
        handle->MloadShd->Shd.i6c_wdr_tbl2[176 + i * 4 + 0] = WDR_U16(912 + i * 6);
        handle->MloadShd->Shd.i6c_wdr_tbl2[176 + i * 4 + 1] = WDR_U16(914 + i * 6);
        handle->MloadShd->Shd.i6c_wdr_tbl2[176 + i * 4 + 2] = WDR_U16(916 + i * 6);
        handle->MloadShd->Shd.i6c_wdr_tbl2[176 + i * 4 + 3] = 0;
    }

    handle->MloadShd->dirty[E_SHAD_MLOAD_WDR_TBL0] = 1;
    handle->MloadShd->dirty[E_SHAD_MLOAD_WDR_TBL1] = 1;
    handle->MloadShd->dirty[E_SHAD_MLOAD_WDR_TBL2] = 1;

    return 0;
}

int IspMLoadSetSDC(iq_handle_t *handle)
{
    int i;

    for (i = 0; i < 512; i++)
        handle->MloadShd->Shd.i6c_def[i] = ((MS_U16 *)&handle->iq_sub.IQ_SDC.data[12])[i];

    handle->MloadShd->dirty[E_SHAD_MLOAD_DEF] = 1;

    return 0;
}

int IspMLoadSetGAMA_C2A_ISP(iq_handle_t *handle)
{
    int i;

    for (i = 0; i < 256; i++) {
        handle->MloadShd->Shd.i6c_gm12to10[i * 4 + 0] = ((MS_U16 *)&handle->iq_sub.IQ_GAMA_C2A_ISP.data[2])[i];
        handle->MloadShd->Shd.i6c_gm12to10[i * 4 + 1] = ((MS_U16 *)&handle->iq_sub.IQ_GAMA_C2A_ISP.data[514])[i];
        handle->MloadShd->Shd.i6c_gm12to10[i * 4 + 2] = ((MS_U16 *)&handle->iq_sub.IQ_GAMA_C2A_ISP.data[1026])[i];
        handle->MloadShd->Shd.i6c_gm12to10[i * 4 + 3] = 0;
    }

    handle->MloadShd->dirty[E_SHAD_MLOAD_GM12TO10] = 1;

    return 0;
}

int IspMLoadSetROIGAMA(iq_handle_t *handle)
{
    return 0;
}

int IspMLoadSetYUVGAMA(iq_handle_t *handle)
{
    int i;

    for (i = 0; i < 256; i++) {
        handle->MloadShd->Shd.i6c_yuv_gm[i * 4 + 2] = ((MS_U16 *)&handle->iq_sub.IQ_YUVGAMA.data[4])[i];
        handle->MloadShd->Shd.i6c_yuv_gm[i * 4 + 3] = 0;
    }
    for (i = 0; i < 128; i++) {
        handle->MloadShd->Shd.i6c_yuv_gm[i * 4 + 0] = ((MS_U16 *)&handle->iq_sub.IQ_YUVGAMA.data[516])[i];
        handle->MloadShd->Shd.i6c_yuv_gm[i * 4 + 1] = ((MS_U16 *)&handle->iq_sub.IQ_YUVGAMA.data[772])[i];
        handle->MloadShd->Shd.i6c_yuv_gm[i * 4 + 512] = ((MS_U16 *)&handle->iq_sub.IQ_YUVGAMA.data[516])[i];
        handle->MloadShd->Shd.i6c_yuv_gm[i * 4 + 513] = ((MS_U16 *)&handle->iq_sub.IQ_YUVGAMA.data[772])[i];
    }

    handle->MloadShd->dirty[E_SHAD_MLOAD_YUV_GM] = 1;

    return 0;
}
