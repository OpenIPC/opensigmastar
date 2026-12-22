#include "../../../../drv/common/ispalgo_types.h"
#include "../../inc/camalgo/iq_apiset.h"
#include "cam_os_wrapper.h"
#include "../../../../drv/inc/camalgo/iq_utility.h"
#include "../../inc/camalgo/iq_struct.h"
#include "../../../../../isp/common/drv_ms_isp_general.h"
#include "../../inc/common/dbg_id.h"
#include "../../../../drv/pub/drv_ms_rwcfg.h"
#include "../../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_3dnr0.h"
#include "../../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_3dnr1.h"
#include "../../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_3dnr2.h"
#include "../../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_3dnr3.h"
#include "../../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_3dnr4.h"
#include "../../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_3dnr5.h"
#include "../../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_af.h"
#include "../../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_af1.h"
#include "../../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_alsc.h"
#include "../../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_bnr.h"
#include "../../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_bpfc.h"
#include "../../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_ci.h"
#include "../../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_ct_spk.h"
#include "../../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_decomp.h"
#include "../../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_dpc.h"
#include "../../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_gain0.h"
#include "../../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_gain1.h"
#include "../../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_hdr.h"
#include "../../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_log.h"
#include "../../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_lsc.h"
#include "../../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_mlnr0.h"
#include "../../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_mlnr1.h"
#include "../../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_pxl0.h"
#include "../../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_pxl1.h"
#include "../../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_rgbir.h"
#include "../../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_shp.h"
#include "../../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_sta.h"
#include "../../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_wdr0.h"
#include "../../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_wdr1.h"
#include "../../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_xnr.h"
#include "../../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_xvr.h"
#include "../../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_yee0.h"
#include "../../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_yee1.h"
#include "../../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_yee2.h"
#include "../../../../../isp/hal/mercury6/pub/Mercury6_reg_isp_yuv.h"
#include "../../../../../isp/hal/mercury6/pub/Mercury6_reg_isp0.h"
#include "../../../../../isp/hal/mercury6/pub/Mercury6_reg_isp1.h"
#include "../../../../../isp/hal/mercury6/pub/hal_isp.h"
#include "../../../../../isp/hal/mercury6/pub/hal_isp_shadow.h"
#include "../../../../../mload/hal/mercury6/inc/hal_mload.h"
#include "../../../../../isp/drv/pub/drv_isp_shadow.h"
#include "../../../../drv/pub/mi_isp_3a_datatype.h"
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

void WriteRegs(ISP_DBGBUF_HANDLE iq_dbg, HalIspRegShadow_t *handle, HalIspRegShadowPerFrame_t *handle1, MS_U8 *src, MS_U32 tag);
int IspRegSetINIT(iq_handle_t *handle);
int IspRegSetDECOMP(iq_handle_t *handle, IQ_DECOMP_CFG *cfg);
int IspRegSetBNR(iq_handle_t *handle, IQ_BNR_CFG *cfg);
int IspRegSetNR3D(iq_handle_t *handle, IQ_NR3D_CFG *cfg);
inline int IspRegSetNR3D_P1(iq_handle_t *handle, IQ_NR3D_P1_CFG *cfg);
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
int IspRegSetHDR(iq_handle_t *handle, IQ_HDR_CFG *cfg);
int IspRegSetGAMA_16to12(iq_handle_t *handle, IQ_GAMA_16to12_CFG *cfg);
int IspRegSetDPC(iq_handle_t *handle, IQ_DPC_CFG *cfg);
int IspRegSetGE(iq_handle_t *handle, IQ_GE_CFG *cfg);
int IspRegSetANTICT(iq_handle_t *handle, IQ_ANTICT_CFG *cfg);
int IspRegSetRGBIR(iq_handle_t *handle, IQ_RGBIR_CFG *cfg);
void IspRegSetWDRLOC_LocalSizeEX(HalIspRegShadow_t *handle, u16 u16Width, u16 u16Height, u8 u8BoxNum, u8 u8BoxToWinRatio);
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
int IspRegSetSIIR(iq_handle_t *handle, IQ_SIIR_CFG *cfg);
int IspRegSetACLUT(iq_handle_t *handle, IQ_ACLUT_CFG *cfg);
int IspRegSetPFC(iq_handle_t *handle, IQ_PFC_CFG *cfg);
int IspRegSetGNR(iq_handle_t *handle, IQ_GNR_CFG *cfg);
int IspRegSetUVM(iq_handle_t *handle, IQ_UVM_CFG *cfg);
int IspRegSetWDRGBL(iq_handle_t *handle, IQ_WDRGBL_CFG *cfg);
int IspRegSetADJUV(iq_handle_t *handle, IQ_ADJUV_CFG *cfg);
int IspRegSetMXNR(iq_handle_t *handle, IQ_MXNR_CFG *cfg);
int IspRegSetYUVGAMA(iq_handle_t *handle, IQ_YUVGAMA_CFG *cfg);
int IspRegSetYCUVM10(iq_handle_t *handle, IQ_YCUVM10_CFG *cfg);
int IspRegSetCOLORTRANS(iq_handle_t *handle, IQ_COLORTRANS_CFG *cfg);
inline int IspMLoadSetFPN(iq_handle_t *handle);
int IspMLoadSetFPN_P1(iq_handle_t *handle);
int IspMLoadSetGAMA_16to16_ISP(iq_handle_t *handle);
int IspMLoadSetGAMA_C2C_P1_ISP(iq_handle_t *handle);
int IspMLoadSetALSC(iq_handle_t *handle);
int IspMLoadSetALSC_P1(iq_handle_t *handle);
int IspMLoadSetWDRLOC(iq_handle_t *handle);
int IspMLoadSetSDC(iq_handle_t *handle);
int IspMLoadSetGAMA_C2A_ISP(iq_handle_t *handle);
int IspMLoadSetYUVGAMA(iq_handle_t *handle);

Reginfo Regmap[1072] =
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
    {0x28, 0x03, 0x700},
    {0x28, 0x03, 0xF000},
    {0x28, 0x30, 0x1},
    {0x28, 0x30, 0x1E},
    {0x28, 0x30, 0x1E0},
    {0x28, 0x36, 0x3E0},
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
    {0x21, 0x04, 0xFFF},
    {0x21, 0x29, 0x1F},
    {0x21, 0x2A, 0x1F},
    {0x21, 0x2B, 0x1FF},
    {0x21, 0x60, 0xFFF},
    {0x21, 0x61, 0x3},
    {0x21, 0x62, 0xFFF},
    {0x21, 0x63, 0x3},
    {0x22, 0x00, 0x4},
    {0x22, 0x00, 0x18},
    {0x22, 0x10, 0x1FF},
    {0x22, 0x14, 0x1FF},
    {0x22, 0x18, 0x1FF},
    {0x22, 0x1C, 0x1FF},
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
    {0x33, 0x00, 0xFF},
    {0x33, 0x04, 0xFF00},
    {0x33, 0x09, 0xFF},
    {0x33, 0x0C, 0xFF},
    {0x33, 0x12, 0xFF},
    {0x33, 0x16, 0xFF00},
    {0x33, 0x19, 0xFF00},
    {0x33, 0x20, 0xFF},
    {0x33, 0x26, 0xFF00},
    {0x33, 0x2B, 0xFF},
    {0x33, 0x2F, 0xFF00},
    {0x33, 0x32, 0xFF00},
    {0x33, 0x40, 0xF},
    {0x33, 0x40, 0xF0},
    {0x33, 0x40, 0xF00},
    {0x33, 0x40, 0xF000},
    {0x33, 0x41, 0xF},
    {0x33, 0x41, 0xF0},
    {0x33, 0x41, 0xF00},
    {0x33, 0x41, 0xF000},
    {0x33, 0x42, 0xF},
    {0x33, 0x42, 0xF0},
    {0x33, 0x42, 0xF00},
    {0x33, 0x42, 0xF000},
    {0x33, 0x43, 0xFF},
    {0x33, 0x43, 0xFF00},
    {0x33, 0x44, 0xFF},
    {0x33, 0x44, 0xFF00},
    {0x33, 0x45, 0xFF},
    {0x33, 0x45, 0xFF00},
    {0x33, 0x46, 0xFF},
    {0x33, 0x46, 0xFF00},
    {0x33, 0x47, 0xFF},
    {0x33, 0x47, 0xFF00},
    {0x33, 0x48, 0xFF},
    {0x33, 0x48, 0xFF00},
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
    {0x11, 0x0E, 0xFFFF},
    {0x11, 0x0F, 0xFFFF},
    {0x11, 0x10, 0x3},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x26, 0x00, 0x1},
    {0x26, 0x01, 0x1},
    {0x26, 0x10, 0x1},
    {0x26, 0x10, 0x2},
    {0x26, 0x11, 0x3F},
    {0x26, 0x13, 0x7},
    {0x26, 0x14, 0xFF},
    {0x26, 0x15, 0x1FF},
    {0x26, 0x17, 0x1FFFF},
    {0x26, 0x20, 0xFF},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x28, 0x03, 0x1},
    {0x28, 0x05, 0x300},
    {0x28, 0x05, 0x8000},
    {0x28, 0x06, 0xFFF},
    {0x28, 0x06, 0x7000},
    {0x28, 0x20, 0x7F},
    {0x28, 0x20, 0x7F00},
    {0x28, 0x21, 0x1},
    {0x28, 0x22, 0xFFF},
    {0x28, 0x23, 0xFFF},
    {0x28, 0x31, 0x1F},
    {0x28, 0x3C, 0x3},
    {0x28, 0x3C, 0x4},
    {0x28, 0x3C, 0x380},
    {0x28, 0x44, 0x1},
    {0x28, 0x45, 0xFF},
    {0x28, 0x46, 0xFF},
    {0x28, 0x47, 0x1FFF},
    {0x28, 0x48, 0x1FFF},
    {0x28, 0x5A, 0xFF},
    {0x28, 0x62, 0xFF},
    {0x28, 0x70, 0x1},
    {0x28, 0x71, 0xFFF},
    {0x28, 0x72, 0xFF},
    {0x28, 0x73, 0x1FFF},
    {0x28, 0x74, 0xF},
    {0x28, 0x75, 0x1FF},
    {0x28, 0x76, 0x1F},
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
    {0x2A, 0x00, 0x3FFF},
    {0x2A, 0x0D, 0x3FFF},
    {0x2A, 0x1A, 0x3FFF},
    {0x2A, 0x27, 0x1FFF},
    {0x2A, 0x34, 0x1FFF},
    {0x2A, 0x41, 0x1FFF},
    {0x2A, 0x50, 0xFFF},
    {0x2A, 0x60, 0xFFFF},
    {0x2B, 0x30, 0x1},
    {0x2B, 0x31, 0x1},
    {0x2B, 0x31, 0x2},
    {0x2B, 0x31, 0x4},
    {0x2B, 0x31, 0x8},
    {0x2B, 0x31, 0x60},
    {0x2B, 0x31, 0x80},
    {0x2B, 0x31, 0x100},
    {0x2B, 0x31, 0x200},
    {0x2B, 0x31, 0x4000},
    {0x2B, 0x31, 0x8000},
    {0x2B, 0x32, 0xFFF},
    {0x2B, 0x33, 0xFFF},
    {0x2B, 0x34, 0xFF},
    {0x2B, 0x35, 0xFFF},
    {0x2B, 0x36, 0x1},
    {0x2B, 0x36, 0x1000},
    {0x2B, 0x37, 0xF},
    {0x2B, 0x48, 0xFF},
    {0x2B, 0x50, 0xFFFF},
    {0x2B, 0x60, 0xFFFF},
    {0x2B, 0x70, 0xFFFF},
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
    {0x1E, 0x00, 0x2},
    {0x1E, 0x00, 0x4},
    {0x1E, 0x00, 0x8},
    {0x1E, 0x00, 0x10},
    {0x1E, 0x00, 0x20},
    {0x1E, 0x00, 0x100},
    {0xFF, 0x00, 0x0},
    {0x1E, 0x01, 0x1FFF},
    {0x1E, 0x02, 0x1},
    {0x1E, 0x02, 0xE},
    {0x1E, 0x02, 0x7F00},
    {0x1E, 0x03, 0x3FFF},
    {0x1E, 0x04, 0x3FFF},
    {0x1E, 0x05, 0xFFFF},
    {0x1E, 0x06, 0x7FF},
    {0x1E, 0x06, 0x4000},
    {0x1E, 0x06, 0x8000},
    {0x1E, 0x07, 0xFFFF},
    {0x1E, 0x08, 0x1FFF},
    {0x1E, 0x09, 0x1FFF},
    {0x1E, 0x0A, 0x3},
    {0x1E, 0x0A, 0xC},
    {0x1E, 0x0B, 0x7FF},
    {0x1E, 0x2B, 0x3},
    {0x1E, 0x2B, 0x8},
    {0x1E, 0x2B, 0x30},
    {0x1E, 0x2B, 0xC0},
    {0x1E, 0x2B, 0x100},
    {0x1E, 0x2C, 0x3FF},
    {0x1E, 0x2D, 0x3FF},
    {0x1E, 0x2E, 0xFFFF},
    {0x1E, 0x2F, 0x1FF},
    {0x1E, 0x30, 0x3FF},
    {0x1E, 0x40, 0xFFF},
    {0x1E, 0x41, 0x3FF},
    {0x1E, 0x42, 0xF},
    {0x1E, 0x44, 0x7FF},
    {0x1E, 0x4B, 0xF},
    {0x1E, 0x4D, 0x7FF},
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
    {0x1E, 0x62, 0xFFFF},
    {0x1E, 0x63, 0xFFFF},
    {0x1E, 0x64, 0xFFFF},
    {0x1E, 0x65, 0xFFFF},
    {0x1E, 0x66, 0x3FFF},
    {0x1E, 0x67, 0x3FFF},
    {0x1E, 0x68, 0x3FFF},
    {0x1E, 0x69, 0x3FFF},
    {0x1E, 0x6A, 0xFFFF},
    {0x1E, 0x6B, 0xFFFF},
    {0x1E, 0x6C, 0xFFFF},
    {0x1E, 0x6D, 0xFFFF},
    {0x1E, 0x6E, 0xFFFF},
    {0x1E, 0x6F, 0x3FFF},
    {0x1E, 0x70, 0x3FFF},
    {0x1E, 0x71, 0x3FFF},
    {0x1E, 0x72, 0x3FFF},
    {0x1E, 0x73, 0xFFFF},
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
    {0x18, 0x06, 0xFFF},
    {0x18, 0x0C, 0xFFF},
    {0x18, 0x12, 0xFFF},
    {0x18, 0x19, 0xFFF},
    {0x18, 0x19, 0xF000},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x22, 0x00, 0x1},
    {0xFF, 0x00, 0x0},
    {0x21, 0x00, 0x1FF},
    {0x21, 0x01, 0x1FF},
    {0x21, 0x02, 0xFFF},
    {0x21, 0x03, 0xFFF},
    {0x22, 0x00, 0x2},
    {0x22, 0x00, 0x40},
    {0x22, 0x00, 0x200},
    {0x22, 0x00, 0x400},
    {0x22, 0x00, 0x800},
    {0x22, 0x00, 0x1000},
    {0x22, 0x00, 0x2000},
    {0x22, 0x00, 0xC000},
    {0x22, 0x01, 0xFF},
    {0x22, 0x02, 0x1},
    {0x22, 0x05, 0xFF},
    {0x22, 0x06, 0xFFF},
    {0x22, 0x07, 0xFFF},
    {0x22, 0x08, 0x1F},
    {0x22, 0x08, 0x1F00},
    {0x22, 0x09, 0x1FFF},
    {0x22, 0x0A, 0x1FFF},
    {0x22, 0x0B, 0x1FFF},
    {0x22, 0x0C, 0x1FFF},
    {0x22, 0x0D, 0xFFFF},
    {0x22, 0x30, 0xFF},
    {0x22, 0x32, 0xFF},
    {0x22, 0x34, 0xFF},
    {0x22, 0x35, 0xFFF},
    {0x22, 0x36, 0xFFF},
    {0x22, 0x37, 0xFF},
    {0x22, 0x73, 0x1F},
    {0x22, 0x76, 0xFFF},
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
    {0x38, 0x00, 0x10},
    {0x38, 0x01, 0xFFFF},
    {0x38, 0x08, 0x1FFF},
    {0xFF, 0x00, 0x0},
    {0xFF, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x38, 0x20, 0x1},
    {0x38, 0x21, 0xFF},
    {0x38, 0x2D, 0xFF},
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
    {0x33, 0x60, 0x1},
    {0x33, 0x60, 0x2},
    {0x3A, 0x4A, 0xFF},
    {0x3A, 0x4E, 0xF},
    {0x3A, 0x50, 0xFF},
    {0x3A, 0x5C, 0xFF},
    {0x3A, 0x5D, 0x1FFF},
    {0x3A, 0x5E, 0x3FF},
    {0x3A, 0x5F, 0x3FF},
    {0x3A, 0x60, 0xFFF},
    {0x3A, 0x69, 0xFFF},
    {0x3A, 0x72, 0x1},
    {0x3A, 0x72, 0x2},
    {0x3A, 0x72, 0x4},
    {0x3A, 0x72, 0x20},
    {0x33, 0x49, 0xF},
    {0x33, 0x4A, 0xFF00},
    {0x33, 0x4E, 0xFF},
    {0x33, 0x4E, 0xFF00},
    {0x33, 0x4F, 0xFF},
    {0x33, 0x4F, 0xFF00},
    {0x33, 0x50, 0x3FF},
    {0x33, 0x51, 0x3FF},
    {0x33, 0x52, 0xFF},
    {0x33, 0x52, 0xFF00},
    {0x33, 0x53, 0xFF},
    {0x33, 0x53, 0xFF00},
    {0x33, 0x54, 0xFF},
    {0x33, 0x54, 0xFF00},
    {0x33, 0x55, 0x3FF},
    {0x33, 0x56, 0xFF},
    {0x33, 0x56, 0xFF00},
    {0x33, 0x60, 0x4},
    {0x33, 0x60, 0xFF00},
    {0x33, 0x61, 0x3FF},
    {0x33, 0x69, 0x3FF},
    {0x33, 0x71, 0xFF},
    {0x34, 0x00, 0x1F},
    {0x34, 0x01, 0xFF},
    {0x34, 0x09, 0xF},
    {0x34, 0x0A, 0xFF00},
    {0x34, 0x0E, 0xF},
    {0x34, 0x0F, 0xFF00},
    {0x34, 0x13, 0x1},
    {0x34, 0x13, 0x2},
    {0x34, 0x13, 0x4},
    {0x34, 0x15, 0x1},
    {0x34, 0x16, 0xFF},
    {0x34, 0x16, 0x700},
    {0x34, 0x16, 0x3000},
    {0x34, 0x17, 0x1FF},
    {0x34, 0x27, 0x1FF},
    {0x34, 0x37, 0x1FF},
    {0x34, 0x3A, 0x1FF},
    {0x34, 0x3D, 0x1},
    {0x34, 0x3D, 0xF8},
    {0x34, 0x3D, 0xF00},
    {0x34, 0x3E, 0x1FF},
    {0x34, 0x4E, 0x1FF},
    {0x34, 0x57, 0x1FF},
    {0x34, 0x61, 0x7F},
    {0x34, 0x65, 0xFF},
    {0x34, 0x6A, 0xF},
    {0x34, 0x6C, 0xFF},
    {0x35, 0x00, 0x7},
    {0x35, 0x00, 0xF0},
    {0x35, 0x00, 0xF00},
    {0x35, 0x00, 0x3000},
    {0x35, 0x01, 0xF},
    {0x35, 0x02, 0x3FF},
    {0x35, 0x03, 0xFF},
    {0x35, 0x0B, 0xFF},
    {0x35, 0x0F, 0xFF00},
    {0x35, 0x14, 0xFF},
    {0x35, 0x18, 0xFF00},
    {0x35, 0x1D, 0xF},
    {0x35, 0x20, 0x3FF},
    {0x35, 0x27, 0x3FF},
    {0x35, 0x2E, 0x3FF},
    {0x35, 0x2F, 0x3FF},
    {0x35, 0x30, 0xFF},
    {0x35, 0x38, 0xFF},
    {0x35, 0x3C, 0xFF00},
    {0x35, 0x41, 0xF},
    {0x35, 0x43, 0xFF},
    {0x35, 0x50, 0x1},
    {0x35, 0x51, 0xFF},
    {0x35, 0x55, 0x1FF},
    {0x35, 0x65, 0x1FF},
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
    {0x3D, 0x1C, 0x1FF},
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
    {0x27, 0x00, 0x1},
    {0x27, 0x00, 0x100},
    {0x27, 0x01, 0x1},
    {0x27, 0x01, 0x10},
    {0x27, 0x04, 0xFFF},
    {0x27, 0x05, 0xFFF},
    {0x27, 0x06, 0xFFF},
    {0x27, 0x07, 0xFFF},
    {0x27, 0x08, 0x1FFF},
    {0x27, 0x09, 0x1FFF},
    {0x27, 0x0A, 0x1FFF},
    {0x27, 0x0B, 0x1FFF},
    {0x27, 0x0C, 0x1FFF},
    {0x27, 0x0D, 0x1FFF},
    {0x27, 0x0E, 0x1FFF},
    {0x27, 0x0F, 0x1FFF},
    {0x27, 0x10, 0x1},
    {0x27, 0x12, 0xFFFF},
    {0x27, 0x16, 0xFFFF},
    {0x27, 0x20, 0xFF},
    {0x27, 0x28, 0xF},
    {0x27, 0x2A, 0xFF},
    {0x27, 0x30, 0x1},
    {0x27, 0x31, 0xF},
    {0x27, 0x33, 0xFF},
    {0x27, 0x3A, 0x7},
    {0x27, 0x3B, 0x7F},
    {0x27, 0x3C, 0xFF},
    {0x27, 0x3D, 0x7F},
    {0x27, 0x3E, 0x7F},
    {0x27, 0x3F, 0x1},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x30, 0x00, 0x1},
    {0x30, 0x00, 0x2},
    {0x30, 0x00, 0x4},
    {0x30, 0x00, 0x8},
    {0x30, 0x00, 0x30},
    {0x30, 0x00, 0x40},
    {0x30, 0x00, 0x80},
    {0x30, 0x01, 0xF},
    {0x30, 0x02, 0xFF},
    {0x30, 0x0A, 0x3FF},
    {0x30, 0x12, 0x1FF},
    {0x30, 0x14, 0xF},
    {0x30, 0x18, 0xFF},
    {0x30, 0x20, 0x1FFF},
    {0x30, 0x30, 0x3FF},
    {0x30, 0x40, 0xFF},
    {0x30, 0x4C, 0xFF},
    {0x30, 0x4D, 0x1FFF},
    {0x30, 0x4E, 0x3FF},
    {0x30, 0x4F, 0x3FF},
    {0x30, 0x50, 0xFF},
    {0x30, 0x58, 0xFF},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x3D, 0x1B, 0xFF},
    {0x3D, 0x1D, 0x1},
    {0x3D, 0x20, 0xFFFF},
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
    {0x3E, 0x00, 0x1},
    {0x3E, 0x00, 0x2},
    {0x3E, 0x01, 0x7F},
    {0x3E, 0x01, 0xFF00},
    {0x3E, 0x02, 0x3FF},
    {0x3E, 0x03, 0x3FF},
    {0x3E, 0x04, 0x3FF},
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
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
    {0x00, 0x00, 0x0},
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

    switch (bank)
    {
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
        case 0x20:
            dst = (MS_U16 *)&handle->isp_log_cfg + offset;
            break;
        case 0x21:
            dst = (MS_U16 *)&handle->isp_wdr0_cfg + offset;
            break;
        case 0x22:
            dst = (MS_U16 *)&handle->isp_wdr1_cfg + offset;
            break;
        case 0x25:
            dst = (MS_U16 *)&handle->isp_ci_cfg + offset;
            break;
        case 0x26:
            dst = (MS_U16 *)&handle->isp_bnr_cfg + offset;
            break;
        case 0x27:
            dst = (MS_U16 *)&handle->isp_bpfc_cfg + offset;
            break;
        case 0x28:
            dst = (MS_U16 *)&handle->isp_3dnr0_cfg + offset;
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
        case 0x2C:
            dst = (MS_U16 *)&handle->isp_3dnr4_cfg + offset;
            break;
        case 0x2D:
            dst = (MS_U16 *)&handle->isp_3dnr5_cfg + offset;
            break;
        case 0x30:
            dst = (MS_U16 *)&handle->isp_mlnr0_cfg + offset;
            break;
        case 0x31:
            dst = (MS_U16 *)&handle->isp_mlnr1_cfg + offset;
            break;
        case 0x33:
            dst = (MS_U16 *)&handle->isp_yee0_cfg + offset;
            break;
        case 0x34:
            dst = (MS_U16 *)&handle->isp_yee1_cfg + offset;
            break;
        case 0x35:
            dst = (MS_U16 *)&handle->isp_yee2_cfg + offset;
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
        case 0x3D:
            dst = (MS_U16 *)&handle->isp_xnr_cfg + offset;
            break;
        case 0x3E:
            dst = (MS_U16 *)&handle->isp_yuv_cfg + offset;
            break;
        case 0xFF:
            return;
        default:
            break;
    }

    bit = 0;
    tmpMask = mask;
    for (i = 0; i < 16; i++)
    {
        if (tmpMask & 1) bit++;
        tmpMask = tmpMask >> 1;
    }

    tmpMask = mask;
    for (bit_init = 0; bit_init < 16;)
    {
        if (tmpMask & 1)
            break;
        bit_init++;
        tmpMask = tmpMask >> 1;
    }

    size_first = (16 - bit_init) / bit;
    size_general = 16 / bit;
    size_last = (size - size_first) % size_general;

    for (i = 0, reg_written = 0; i < size;)
    {
        if (tag == DBG_IQ_NR3D_PR_RATIO_CONF)
        {
            src16 = src[i] | (src[i + 1] << 5);
            dst[reg_written] = src16;
            i += 2;
            reg_written += 2;
        }
        else if (tag == DBG_IQ_NR3D_NPF_NODE_DIST)
        {
            if (i == 10) reg_written += 12;

            src16 = src[i];
            dst[reg_written] = src16;
            i += 1;
            reg_written += 2;
        }
        else if (tag == DBG_IQ_YEE_MOT_NR_STR)
        {
            if (i == 0)
            {
                src16 = src[0];
                dst[reg_written] = src16;
                i = 1;
                reg_written += 2;
            }
            else if ((i >= 1) && (i < 15))
            {
                src16 = (src[i] << 8) | src[i + 1];
                dst[reg_written] = src16;
                i += 2;
                reg_written += 2;
            }
            else if (i == 15)
            {
                src16 = src[15] << 8;
                dst[reg_written] = src16;
                i = 16;
                reg_written += 2;
            }
        }
        else if (tag == DBG_IQ_YEE_LABELN_WEISTR)
        {
            if (i == 6) reg_written += 2;

            src16 = ((MS_U16 *)src)[i];
            dst[reg_written] = src16;
            i += 1;
            reg_written += 2;
        }
        else if ((bit <= 8) && (size > 1))
        {
            if ((bit_init != 0) && (i == 0))
            {
                for (i = 0, sft = bit_init; i < size_first; i++, sft += bit)
                {
                    src16 = src[i] << sft;
                    tmpMask = 0;
                    for (j = 0; j < bit; j++) tmpMask += (1 << (j + sft));
                    dst[reg_written] = (dst[reg_written] & ~tmpMask) | (src16 & tmpMask);
                }
            }
            else if (i == size - size_last)
            {
                for (aa = 0, sft = 0; aa < size_last; aa++, sft += bit)
                {
                    src16 = src[i + aa] << sft;
                    tmpMask = 0;
                    for (bb = 0; bb < bit; bb++) tmpMask += (1 << (bb + sft));
                    dst[reg_written] = (dst[reg_written] & ~tmpMask) | (src16 & tmpMask);
                }
                i += size_last;
            }
            else
            {
                for (aa = 0, sft = 0; aa < size_general; aa++, sft += bit)
                {
                    src16 = src[i + aa] << sft;
                    tmpMask = 0;
                    for (bb = 0; bb < bit; bb++) tmpMask += (1 << (bb + sft));
                    dst[reg_written] = (dst[reg_written] & ~tmpMask) | (src16 & tmpMask);
                }
                i += size_general;
            }
            reg_written += 2;
        }
        else
        {
            if (mask > 0xFFFF)
            {
                dst[reg_written] = ((MS_U32 *)src)[i] & 0xFFFF;

                dst[reg_written + 2] = ((MS_U32 *)src)[i] >> 16;
                i++;
                reg_written += 4;
            }
            else
            {
                if (byte == 1) src16 = src[i];
                else if (byte == 2) src16 = ((MS_U16 *)src)[i];

                tmpMask = mask;
                for (sft = 0; sft < 16; sft++)
                {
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
    {
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, handle->iq.IQ_INIT[0].data + iq_INIT_offset[i], str + i);
    }
    return 0;
}

int IspRegSetDECOMP(iq_handle_t *handle, IQ_DECOMP_CFG *cfg)
{
    int i;
    int str = DBG_IQ_DECOMP_START + 1;
    int cnt = DBG_IQ_DECOMP_END - DBG_IQ_DECOMP_START - 1;

    for (i = 0; i < cnt; i++)
    {
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_DECOMP_offset[i], str + i);
    }

    handle->IspRegShd->dirty[SHAD_DECOMP] = 1;

    return 0;
}

int IspRegSetBNR(iq_handle_t *handle, IQ_BNR_CFG *cfg)
{
    int i;
    int str = DBG_IQ_BNR_START + 1;
    int cnt = DBG_IQ_BNR_END - DBG_IQ_BNR_START - 1;

    for (i = 0; i < cnt; i++)
    {
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_BNR_offset[i], str + i);
    }
    handle->IspRegShd->dirty[SHAD_BNR] = 1;

    {
        Mercury6_reg_isp_bnr *isp_bnr_cfg = &handle->IspRegShd->Shd.isp_bnr_cfg;
        MS_S32 bnr_weicnt_slope;

        bnr_weicnt_slope = ((isp_bnr_cfg->reg_bnr_weicnt_y2 - isp_bnr_cfg->reg_bnr_weicnt_y1) * 256) / (isp_bnr_cfg->reg_bnr_weicnt_th2 - isp_bnr_cfg->reg_bnr_weicnt_th1);
        bnr_weicnt_slope = MINMAX(bnr_weicnt_slope, -0xFFFF, 0xFFFF);
        isp_bnr_cfg->reg_bnr_weicnt_slope = bnr_weicnt_slope;
        isp_bnr_cfg->reg_bnr_weicnt_slope_1 = bnr_weicnt_slope >> 16;
    }

    return 0;
}

int IspRegSetNR3D(iq_handle_t *handle, IQ_NR3D_CFG *cfg)
{
    int i;
    int str = DBG_IQ_NR3D_START + 1;
    int cnt = DBG_IQ_NR3D_END - DBG_IQ_NR3D_START - 1;

    for (i = 0; i < cnt; i++)
    {
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_NR3D_offset[i], str + i);
    }
    handle->IspRegShd->dirty[SHAD_NR3D] = 1;

    {
        Mercury6_reg_isp_3dnr0 *isp_3dnr0_cfg = &handle->IspRegShd->Shd.isp_3dnr0_cfg;

        isp_3dnr0_cfg->reg_ar_mot_slope = -4096 / MAX(isp_3dnr0_cfg->reg_ar_mot_th1 - isp_3dnr0_cfg->reg_ar_mot_th0, 1);
        isp_3dnr0_cfg->reg_ar_luma_slope = -4096 / MAX(isp_3dnr0_cfg->reg_ar_luma_th1 - isp_3dnr0_cfg->reg_ar_luma_th0, 1);
        isp_3dnr0_cfg->reg_pr_mot_slope = 4096 / MAX(isp_3dnr0_cfg->reg_pr_mot_th1 - isp_3dnr0_cfg->reg_pr_mot_th0, 1);
        isp_3dnr0_cfg->reg_pr_contrast_slope = 256 / MAX(isp_3dnr0_cfg->reg_pr_contrast_th1 - isp_3dnr0_cfg->reg_pr_contrast_th0, 1);

        if (handle->IspRotate_En == IQ_ON)
        {
            isp_3dnr0_cfg->reg_pr_en = 1;
        }

        if ((handle->doIP1st[ENU_NR3D] == 0) && (cfg->data[10] != 0))
        {
            isp_3dnr0_cfg->reg_1st_frame = 1;
            handle->doIP1st[ENU_NR3D] = 1;
            handle->pIQ_IQTrigger(handle, IQ_IP_TRIG_CCT, ENU_NR3D);
        }
        else
        {
            isp_3dnr0_cfg->reg_1st_frame = 0;
        }
    }

    {
        Mercury6_reg_isp_3dnr1 *isp_3dnr1_cfg = &handle->IspRegShd->Shd.isp_3dnr1_cfg;

        isp_3dnr1_cfg->reg_ne_blk_mean_lb = 0;
        isp_3dnr1_cfg->reg_ne_blk_mean_ub = 248;
        isp_3dnr1_cfg->reg_ne_blk_sad_dc_ub = 4;
        isp_3dnr1_cfg->reg_ne_blk_sad_ub = 4095;
        isp_3dnr1_cfg->reg_ne_blk_sad_min_lb = 32;
        isp_3dnr1_cfg->reg_ne_noise_mean_th_gain = 15;
        isp_3dnr1_cfg->reg_ne_noise_std_th_gain = 2;

        isp_3dnr1_cfg->reg_ne_noise_min_r_0 = 32;
        isp_3dnr1_cfg->reg_ne_noise_min_r_1 = 32;
        isp_3dnr1_cfg->reg_ne_noise_min_r_2 = 32;
        isp_3dnr1_cfg->reg_ne_noise_min_r_3 = 32;
        isp_3dnr1_cfg->reg_ne_noise_min_r_4 = 32;
        isp_3dnr1_cfg->reg_ne_noise_min_r_5 = 32;
        isp_3dnr1_cfg->reg_ne_noise_min_r_6 = 32;
        isp_3dnr1_cfg->reg_ne_noise_min_r_7 = 32;
        isp_3dnr1_cfg->reg_ne_noise_min_r_8 = 32;
        isp_3dnr1_cfg->reg_ne_noise_min_r_9 = 32;
        isp_3dnr1_cfg->reg_ne_noise_min_r_10 = 32;
        isp_3dnr1_cfg->reg_ne_noise_min_r_11 = 32;
        isp_3dnr1_cfg->reg_ne_noise_min_g_0 = 32;
        isp_3dnr1_cfg->reg_ne_noise_min_g_1 = 32;
        isp_3dnr1_cfg->reg_ne_noise_min_g_2 = 32;
        isp_3dnr1_cfg->reg_ne_noise_min_g_3 = 32;
        isp_3dnr1_cfg->reg_ne_noise_min_g_4 = 32;
        isp_3dnr1_cfg->reg_ne_noise_min_g_5 = 32;
        isp_3dnr1_cfg->reg_ne_noise_min_g_6 = 32;
        isp_3dnr1_cfg->reg_ne_noise_min_g_7 = 32;
        isp_3dnr1_cfg->reg_ne_noise_min_g_8 = 32;
        isp_3dnr1_cfg->reg_ne_noise_min_g_9 = 32;
        isp_3dnr1_cfg->reg_ne_noise_min_g_10 = 32;
        isp_3dnr1_cfg->reg_ne_noise_min_g_11 = 32;
        isp_3dnr1_cfg->reg_ne_noise_min_b_0 = 32;
        isp_3dnr1_cfg->reg_ne_noise_min_b_1 = 32;
        isp_3dnr1_cfg->reg_ne_noise_min_b_2 = 32;
        isp_3dnr1_cfg->reg_ne_noise_min_b_3 = 32;
        isp_3dnr1_cfg->reg_ne_noise_min_b_4 = 32;
        isp_3dnr1_cfg->reg_ne_noise_min_b_5 = 32;
        isp_3dnr1_cfg->reg_ne_noise_min_b_6 = 32;
        isp_3dnr1_cfg->reg_ne_noise_min_b_7 = 32;
        isp_3dnr1_cfg->reg_ne_noise_min_b_8 = 32;
        isp_3dnr1_cfg->reg_ne_noise_min_b_9 = 32;
        isp_3dnr1_cfg->reg_ne_noise_min_b_10 = 32;
        isp_3dnr1_cfg->reg_ne_noise_min_b_11 = 32;
        isp_3dnr1_cfg->reg_ne_noise_mean_r_0 = 32;
        isp_3dnr1_cfg->reg_ne_noise_mean_r_1 = 32;
        isp_3dnr1_cfg->reg_ne_noise_mean_r_2 = 32;
        isp_3dnr1_cfg->reg_ne_noise_mean_r_3 = 32;
        isp_3dnr1_cfg->reg_ne_noise_mean_r_4 = 32;
        isp_3dnr1_cfg->reg_ne_noise_mean_r_5 = 32;
        isp_3dnr1_cfg->reg_ne_noise_mean_r_6 = 32;
        isp_3dnr1_cfg->reg_ne_noise_mean_r_7 = 32;
        isp_3dnr1_cfg->reg_ne_noise_mean_r_8 = 32;
        isp_3dnr1_cfg->reg_ne_noise_mean_r_9 = 32;
        isp_3dnr1_cfg->reg_ne_noise_mean_r_10 = 32;
        isp_3dnr1_cfg->reg_ne_noise_mean_r_11 = 32;
        isp_3dnr1_cfg->reg_ne_noise_mean_g_0 = 32;
        isp_3dnr1_cfg->reg_ne_noise_mean_g_1 = 32;
        isp_3dnr1_cfg->reg_ne_noise_mean_g_2 = 32;
        isp_3dnr1_cfg->reg_ne_noise_mean_g_3 = 32;
        isp_3dnr1_cfg->reg_ne_noise_mean_g_4 = 32;
        isp_3dnr1_cfg->reg_ne_noise_mean_g_5 = 32;
        isp_3dnr1_cfg->reg_ne_noise_mean_g_6 = 32;
        isp_3dnr1_cfg->reg_ne_noise_mean_g_7 = 32;
        isp_3dnr1_cfg->reg_ne_noise_mean_g_8 = 32;
        isp_3dnr1_cfg->reg_ne_noise_mean_g_9 = 32;
        isp_3dnr1_cfg->reg_ne_noise_mean_g_10 = 32;
        isp_3dnr1_cfg->reg_ne_noise_mean_g_11 = 32;
        isp_3dnr1_cfg->reg_ne_noise_mean_b_0 = 32;
        isp_3dnr1_cfg->reg_ne_noise_mean_b_1 = 32;
        isp_3dnr1_cfg->reg_ne_noise_mean_b_2 = 32;
        isp_3dnr1_cfg->reg_ne_noise_mean_b_3 = 32;
        isp_3dnr1_cfg->reg_ne_noise_mean_b_4 = 32;
        isp_3dnr1_cfg->reg_ne_noise_mean_b_5 = 32;
        isp_3dnr1_cfg->reg_ne_noise_mean_b_6 = 32;
        isp_3dnr1_cfg->reg_ne_noise_mean_b_7 = 32;
        isp_3dnr1_cfg->reg_ne_noise_mean_b_8 = 32;
        isp_3dnr1_cfg->reg_ne_noise_mean_b_9 = 32;
        isp_3dnr1_cfg->reg_ne_noise_mean_b_10 = 32;
        isp_3dnr1_cfg->reg_ne_noise_mean_b_11 = 32;
        isp_3dnr1_cfg->reg_ne_seg_num = 12;
        isp_3dnr1_cfg->reg_ne_seg_node_0 = 1;
        isp_3dnr1_cfg->reg_ne_seg_node_1 = 3;
        isp_3dnr1_cfg->reg_ne_seg_node_2 = 5;
        isp_3dnr1_cfg->reg_ne_seg_node_3 = 7;
        isp_3dnr1_cfg->reg_ne_seg_node_4 = 10;
        isp_3dnr1_cfg->reg_ne_seg_node_5 = 14;
        isp_3dnr1_cfg->reg_ne_seg_node_6 = 20;
        isp_3dnr1_cfg->reg_ne_seg_node_7 = 28;
        isp_3dnr1_cfg->reg_ne_seg_node_8 = 40;
        isp_3dnr1_cfg->reg_ne_seg_node_9 = 64;
        isp_3dnr1_cfg->reg_ne_seg_node_10 = 112;

        if (handle->IqInput->nCropSizeW > 3000)
        {
            isp_3dnr1_cfg->reg_pix_sample_step = 12;
            isp_3dnr1_cfg->reg_line_sample_step = 12;
        }
        else
        {
            isp_3dnr1_cfg->reg_pix_sample_step = 9;
            isp_3dnr1_cfg->reg_line_sample_step = 9;
        }
    }

    return 0;
}

inline int IspRegSetNR3D_P1(iq_handle_t *handle, IQ_NR3D_P1_CFG *cfg)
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
    {
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_OBC_offset[i], str + i);
    }
    handle->IspRegShd->dirty[SHAD_OBC] = 1;

    {
        Mercury6_reg_isp_gain0 *isp_gain0_cfg = &handle->IspRegShd->ShdPerFrame.isp_gain0_cfg;

        MS_U32 OB_remainder;
        MS_U32 ISPGain;
        MS_U8 obc_aft_en;
        MS_U8 obc_bef_en;
        MS_U16 obc_gain_bef[4];
        MS_U16 obc_gain_aft[4];
        MS_U16 obc_offset_cur[4];
        MS_U32 obc_offset_bef[4];
        MS_U32 obc_offset_aft[4];

        if ((handle->IqInput->nMode == IQ_MODE_HDR) || (handle->IqInput->nMode == IQ_MODE_HDR_EMBED) || (handle->IqInput->nMode == IQ_MODE_RGBIR))
        {
            isp_gain0_cfg->reg_isp_obc_en = 0;
        }
        else if (handle->IqInput->nMode == IQ_MODE_NORMAL)
        {
            ISPGain = handle->IqInput->nIspGain;

            obc_aft_en = handle->iq_sub.IQ_OBC.data[0];
            obc_offset_cur[0] = *(MS_U16 *)&handle->iq_sub.IQ_OBC.data[4];
            obc_offset_cur[1] = *(MS_U16 *)&handle->iq_sub.IQ_OBC.data[6];
            obc_offset_cur[2] = *(MS_U16 *)&handle->iq_sub.IQ_OBC.data[8];
            obc_offset_cur[3] = *(MS_U16 *)&handle->iq_sub.IQ_OBC.data[10];

            for (i = 0; i < 4; i++)
            {
                OB_remainder = (obc_offset_cur[i] * ISPGain) >> 10;
                if (OB_remainder > 1024)
                {
                    obc_offset_bef[i] = ((OB_remainder - 1024) << 10) / ISPGain;
                    obc_offset_aft[i] = OB_remainder - ((obc_offset_bef[i] * ISPGain) >> 10);
                }
                else
                {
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

            if (obc_aft_en)
            {
                obc_bef_en = 1;
                obc_aft_en = 1;
            }
            else
            {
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
    }

    return 0;
}

int IspRegSetOBC_P1(iq_handle_t *handle, IQ_OBC_P1_CFG *cfg)
{
    int i;
    int str = DBG_IQ_OBC_P1_START + 1;
    int cnt = DBG_IQ_OBC_P1_END - DBG_IQ_OBC_P1_START - 1;

    for (i = 0; i < cnt; i++)
    {
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_OBC_P1_offset[i], str + i);
    }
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
    {
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_LSC_offset[i], str + i);
    }
    handle->IspRegShd->dirty[SHAD_LSC] = 1;

    {
        Mercury6_reg_isp_lsc *isp_lsc_cfg = &handle->IspRegShd->Shd.isp_lsc_cfg;

        int ImgWidth = handle->IqInput->nCropSizeW;
        int ImgHeight = handle->IqInput->nCropSizeH;
        int Dx, Dy, distance, log2_distance = 0;

        if (handle->iq_sub.IQ_LSC.data[8] == 0)
        {
            Dx = ImgWidth / 2;
            Dy = ImgHeight / 2;
            distance = Dx * Dx + Dy * Dy;
            while (distance > 1)
            {
                distance = distance >> 1;
                log2_distance++;
            }
            isp_lsc_cfg->reg_isp_lsc_center_x = Dx;
            isp_lsc_cfg->reg_isp_lsc_center_y = Dy;
            isp_lsc_cfg->reg_isp_lsc_shift = MINMAX(log2_distance - 8, 0, 31);
        }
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

    if ((orit_cur == IQ_ORIT_M1F0R0) || (orit_cur == IQ_ORIT_M1F1R0) || (orit_cur == IQ_ORIT_M1F0R1) || (orit_cur == IQ_ORIT_M1F1R1))
    {
        for (i = 0; i < tblH; i++)
        {
            for (j = 0; j < tblW; j++)
            {
                pD[i * tblW + j] = pS[i * tblW + (tblW - 1 - j)];
            }
        }
        pTemp = pS;
        pS = pD;
        pD = pTemp;
    }

    if ((orit_cur == IQ_ORIT_M0F1R0) || (orit_cur == IQ_ORIT_M1F1R0) || (orit_cur == IQ_ORIT_M0F1R1) || (orit_cur == IQ_ORIT_M1F1R1))
    {
        for (i = 0; i < tblH; i++)
        {
            for (j = 0; j < tblW; j++)
            {
                pD[i * tblW + j] = pS[(tblH - 1 - i) * tblW + j];
            }
        }
        pTemp = pS;
        pS = pD;
        pD = pTemp;
    }

    if ((orit_cur == IQ_ORIT_M0F0R1) || (orit_cur == IQ_ORIT_M1F0R1) || (orit_cur == IQ_ORIT_M0F1R1) || (orit_cur == IQ_ORIT_M1F1R1))
    {
        for (i = 0; i < tblH; i++)
        {
            for (j = 0; j < tblW; j++)
            {
                pD[j * tblH + i] = pS[i * tblW + j];
            }
        }
        pTemp = pS;
        pS = pD;
        pD = pTemp;
    }

    if (pS != dst)
    {
        memcpy(dst, pS, tblW * tblH * sizeof(MS_U16));
    }

    return 0;
}

MS_S32 IspRegSetALSC_MirrorFlip(iq_handle_t *handle, char MirrorFlip)
{
    MS_U16 *para_u16Arr_src = CamOsMemCalloc(handle->uALSCTblW * handle->uALSCTblH, sizeof(MS_U16));
    MS_U16 *para_u16Arr_dst = CamOsMemCalloc(handle->uALSCTblW * handle->uALSCTblH, sizeof(MS_U16));

    if (MirrorFlip)
    {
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
    {
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_ALSC_offset[i], str + i);
    }
    handle->IspRegShd->dirty[SHAD_ALSC] = 1;

    if ((cfg->data[0] == 1) && (handle->orit_cur != IQ_ORIT_M0F0R0))
    {
        IspRegSetALSC_MirrorFlip(handle, handle->orit_cur);
    }
    if (cfg->data[0] == 1)
    {
        IspMLoadSetALSC(handle);
    }

    {
        Mercury6_reg_isp_alsc *isp_alsc_cfg = &handle->IspRegShd->Shd.isp_alsc_cfg;
        int scale_tbl_w = 0, scale_tbl_h = 0;
        MS_U32 nSizeW = 0, nSizeH = 0;
        MS_U16 i_del_x_lut = iq_ALSC_offset[DBG_IQ_ALSC_DEL_X_LUT - DBG_IQ_ALSC_START - 1];
        MS_U16 i_del_y_lut = iq_ALSC_offset[DBG_IQ_ALSC_DEL_Y_LUT - DBG_IQ_ALSC_START - 1];

        if ((handle->orit_cur == IQ_ORIT_M0F0R1) || (handle->orit_cur == IQ_ORIT_M1F0R1) || (handle->orit_cur == IQ_ORIT_M0F1R1) || (handle->orit_cur == IQ_ORIT_M1F1R1))
        {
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
        }
        else
        {
            isp_alsc_cfg->reg_alsc_portrait_en = 0;
            isp_alsc_cfg->reg_alsc_gtbl_width_m1 = handle->uALSCTblW - 1;
            isp_alsc_cfg->reg_alsc_gtbl_height_m1 = handle->uALSCTblH - 1;
            isp_alsc_cfg->reg_alsc_gtbl_pitch = handle->uALSCTblW;

            for (i = 0; i < isp_alsc_cfg->reg_alsc_gtbl_width_m1; i++)
                scale_tbl_w += cfg->data[i_del_x_lut + i] * 16;
            for (i = 0; i < isp_alsc_cfg->reg_alsc_gtbl_height_m1; i++)
                scale_tbl_h += cfg->data[i_del_y_lut + i] * 16;
        }

        if (handle->IQAPI20.ALSC_OFFSET.bEnable == SS_TRUE)
        {
            MI_ISP_IQ_ALSC_OFFSET_t *ptOffset = &handle->IQAPI20.ALSC_OFFSET;

            nSizeW = isp_alsc_cfg->reg_alsc_portrait_en ? ptOffset->u16Height : ptOffset->u16Width;
            nSizeH = isp_alsc_cfg->reg_alsc_portrait_en ? ptOffset->u16Width : ptOffset->u16Height;
            isp_alsc_cfg->reg_alsc_offsetx = ptOffset->u16OffsetX;
            isp_alsc_cfg->reg_alsc_offsety = ptOffset->u16OffsetY;
        }

        isp_alsc_cfg->reg_asymlsc_scale_x = (scale_tbl_w << 10) / (nSizeW ? nSizeW : handle->IqInput->nCropSizeW);
        isp_alsc_cfg->reg_asymlsc_scale_y = (scale_tbl_h << 10) / (nSizeH ? nSizeH : handle->IqInput->nCropSizeH);
    }

    return 0;
}

int IspRegSetALSC_P1(iq_handle_t *handle, IQ_ALSC_P1_CFG *cfg)
{
    return 0;
}

int IspRegSetHDR(iq_handle_t *handle, IQ_HDR_CFG *cfg)
{
    int i;
    int str = DBG_IQ_HDR_START + 1;
    int cnt = DBG_IQ_HDR_END - DBG_IQ_HDR_START - 1;

    for (i = 0; i < cnt; i++)
    {
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_HDR_offset[i], str + i);
    }
    handle->IspRegShd->dirty[SHAD_HDR] = 1;

    {
        Mercury6_reg_isp_hdr *isp_hdr_cfg = &handle->IspRegShd->Shd.isp_hdr_cfg;

        MS_U16 *dynamic_gain_tbl = handle->IqInput->pHDRDyn->nalignGain;
        MS_U16 sw_hdr_sensor_exp_ratio = MAX(*(MS_U16 *)&cfg->data[14], 1024);
        MS_U16 sw_hdr_bin_x_min;
        MS_U16 sw_hdr_bin_x_max;
        MS_U16 fin_gain = handle->u16HdrFinGain;
        MS_U16 fin_gain_uptol = fin_gain * 3 / 2;
        MS_U16 fin_gain_lotol = fin_gain / 2;
        MS_U16 tmp_gain = 0;

        isp_hdr_cfg->reg_hdr_val_scaling = MIN(0x1000000 / sw_hdr_sensor_exp_ratio, 0x1FFF);

        sw_hdr_bin_x_min = isp_hdr_cfg->reg_hdr_bin_x_th1 = (isp_hdr_cfg->reg_hdr_val_scaling * 10) >> 10;
        sw_hdr_bin_x_max = isp_hdr_cfg->reg_hdr_bin_x_th2 = (isp_hdr_cfg->reg_hdr_val_scaling * 1000) >> 10;
        {
            MS_U16 bin_width;
            bin_width = sw_hdr_bin_x_max - sw_hdr_bin_x_min;
            isp_hdr_cfg->reg_hdr_bin_width_norm = 0x10000 / (bin_width >> 4);
        }

        cnt = 0;
        for (i = 0; i < 16; i++)
        {
            if ((dynamic_gain_tbl[i] > fin_gain_lotol) && (dynamic_gain_tbl[i] < fin_gain_uptol))
            {
                tmp_gain += dynamic_gain_tbl[i];
                cnt++;
            }
        }

        if (cnt != 0)
            tmp_gain = tmp_gain / cnt;
        else
            tmp_gain = 1024;

        fin_gain = (fin_gain * 3 + tmp_gain) >> 2;
        handle->u16HdrFinGain = fin_gain;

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

        isp_hdr_cfg->reg_hdr_nr_blend_norm = MIN(0x10000 / MAX(isp_hdr_cfg->reg_hdr_edge_th2 - isp_hdr_cfg->reg_hdr_edge_th1, 1), 0xFFFF);
        isp_hdr_cfg->reg_hdr_ywt_norm = MIN(0x10000 / MAX(isp_hdr_cfg->reg_hdr_ywt_th2 - isp_hdr_cfg->reg_hdr_ywt_th1, 1), 0xFFFF);
        isp_hdr_cfg->reg_hdr_motion_norm_factor = MIN(0x100000 / isp_hdr_cfg->reg_hdr_val_scaling, 0xFFF);
        isp_hdr_cfg->reg_hdr_exp_ratio = MAX((sw_hdr_sensor_exp_ratio * 64) >> 10, 128);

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
        isp_hdr_cfg->reg_hdr_long_clip_ub = (isp_hdr_cfg->reg_hdr_val_scaling * 0xFFF + 512) >> 10;
        isp_hdr_cfg->reg_hdr_short_clip_ub = MINMAX((fin_gain << 16) / 1024, 0, 0xFFFF);
    }

    return 0;
}

int IspRegSetGAMA_16to12(iq_handle_t *handle, IQ_GAMA_16to12_CFG *cfg)
{
    int i;
    int str = DBG_IQ_GAMA_16to12_START + 1;
    int cnt = DBG_IQ_GAMA_16to12_END - DBG_IQ_GAMA_16to12_START - 1;

    for (i = 0; i < cnt; i++)
    {
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_GAMA_16to12_offset[i], str + i);
    }

    handle->IspRegShd->dirty[SHAD_GAMA_16to12] = 1;

    return 0;
}

int IspRegSetDPC(iq_handle_t *handle, IQ_DPC_CFG *cfg)
{
    int i;
    int str = DBG_IQ_DPC_START + 1;
    int cnt = DBG_IQ_DPC_END - DBG_IQ_DPC_START - 1;

    for (i = 0; i < cnt; i++)
    {
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_DPC_offset[i], str + i);
    }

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
    {
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_ANTICT_offset[i], str + i);
    }

    handle->IspRegShd->dirty[SHAD_ANTICT] = 1;

    return 0;
}

int IspRegSetRGBIR(iq_handle_t *handle, IQ_RGBIR_CFG *cfg)
{
    int i;
    int str = DBG_IQ_RGBIR_START + 1;
    int cnt = DBG_IQ_RGBIR_END - DBG_IQ_RGBIR_START - 1;

    for (i = 0; i < cnt; i++)
    {
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_RGBIR_offset[i], str + i);
    }

    handle->IspRegShd->dirty[SHAD_RGBIR] = 1;

    return 0;
}

void IspRegSetWDRLOC_LocalSizeEX(HalIspRegShadow_t *handle, u16 u16Width, u16 u16Height, u8 u8BoxNum, u8 u8BoxToWinRatio)
{
    u16 u16temp;
    u8 u8Mode;
    u8 u8BoxNumSet[3][4][2] =
    {
        {{8, 5}, {16, 9}, {24, 14}, {30, 17}},
        {{4, 3}, {8, 6}, {16, 12}, {24, 18}},
        {{4, 4}, {8, 8}, {16, 16}, {24, 24}},
    };

    u8BoxNum = (u8BoxNum > 0) ? (MIN(u8BoxNum, 4) - 1) : 0;

    handle->isp_wdr1_cfg.reg_wdr_framew_m1_local = u16Width;
    handle->isp_wdr1_cfg.reg_wdr_frameh_m1_local = u16Height;

    if (u16Width >= u16Height)
    {
        u16temp = (u16Height << 4) / u16Width;
        if (u16temp < 10)
        {
            u8Mode = 0;
        }
        else if (u16temp < 13)
        {
            u8Mode = 1;
        }
        else
        {
            u8Mode = 2;
        }

        handle->isp_wdr1_cfg.reg_wdr_box_xnum_m1 = u8BoxNumSet[u8Mode][u8BoxNum][0] - 1;

        handle->isp_wdr1_cfg.reg_wdr_boxw = (u16Width - 1 + u8BoxNumSet[u8Mode][u8BoxNum][0]) / u8BoxNumSet[u8Mode][u8BoxNum][0];

        handle->isp_wdr1_cfg.reg_wdr_boxh = handle->isp_wdr1_cfg.reg_wdr_boxw;
        handle->isp_wdr1_cfg.reg_wdr_box_ynum_m1 = (u16Height + (handle->isp_wdr1_cfg.reg_wdr_boxw >> 1)) / handle->isp_wdr1_cfg.reg_wdr_boxw - 1;
    }
    else
    {
        u16temp = (u16Width << 4) / u16Height;
        if (u16temp < 10)
        {
            u8Mode = 0;
        }
        else if (u16temp < 13)
        {
            u8Mode = 1;
        }
        else
        {
            u8Mode = 2;
        }

        handle->isp_wdr1_cfg.reg_wdr_box_ynum_m1 = u8BoxNumSet[u8Mode][u8BoxNum][0] - 1;

        handle->isp_wdr1_cfg.reg_wdr_boxh = (u16Height - 1 + u8BoxNumSet[u8Mode][u8BoxNum][0]) / u8BoxNumSet[u8Mode][u8BoxNum][0];
        handle->isp_wdr1_cfg.reg_wdr_boxw = handle->isp_wdr1_cfg.reg_wdr_boxh;
        handle->isp_wdr1_cfg.reg_wdr_box_xnum_m1 = (u16Width + (handle->isp_wdr1_cfg.reg_wdr_boxh >> 1)) / handle->isp_wdr1_cfg.reg_wdr_boxh - 1;
    }

    handle->isp_wdr1_cfg.reg_wdr_reci_mw = 0x10000 / handle->isp_wdr1_cfg.reg_wdr_boxw;
    handle->isp_wdr1_cfg.reg_wdr_reci_mh = 0x10000 / handle->isp_wdr1_cfg.reg_wdr_boxh;

    handle->isp_wdr0_cfg.reg_wdr_winw = handle->isp_wdr1_cfg.reg_wdr_boxw / u8BoxToWinRatio;
    handle->isp_wdr0_cfg.reg_wdr_winh = handle->isp_wdr1_cfg.reg_wdr_boxh / u8BoxToWinRatio;
    handle->isp_wdr0_cfg.reg_wdr_reci_ww = 0x3FFF / handle->isp_wdr0_cfg.reg_wdr_winw;
    handle->isp_wdr0_cfg.reg_wdr_reci_wh = 0x3FFF / handle->isp_wdr0_cfg.reg_wdr_winh;
}

int IspRegSetWDRLOC(iq_handle_t *handle, IQ_WDRLOC_CFG *cfg)
{
    int i;
    int str = DBG_IQ_WDRLOC_START + 1;
    int cnt = DBG_IQ_WDRLOC_END - DBG_IQ_WDRLOC_START - 1;

    for (i = 0; i < cnt; i++)
    {
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_WDRLOC_offset[i], str + i);
    }
    if (cfg->data[0] == 1)
    {
        IspMLoadSetWDRLOC(handle);
    }

    handle->IspRegShd->dirty[SHAD_WDRLOC] = 1;

    {
        int ImgWidth = handle->IqInput->nCropSizeW;
        int ImgHeight = handle->IqInput->nCropSizeH;
        MS_U32 TotalGain = handle->IqInput->nTotalGain;
        MS_U32 Shutter = handle->IqInput->nShutter;
        MS_U32 PreTotalGain = handle->PreTotalGain;
        MS_U32 PreShutter = handle->PreShutter;
        MS_U32 tmp, sft;
        MS_U64 nRemainder = 0;

        IspRegSetWDRLOC_LocalSizeEX(&handle->IspRegShd->Shd, ImgWidth, ImgHeight, cfg->data[2], 3);

        if (handle->frameCnt == 0)
        {
            if ((handle->doIP1st[ENU_WDRLOC] == 0) && (cfg->data[0] == 1))
            {
                handle->IspRegShd->Shd.isp_wdr1_cfg.reg_wdr_frame_1st_en = 1;
            }

            handle->pIQ_IQTrigger(handle, IQ_IP_TRIG_CCT, ENU_WDRLOC);

            handle->IspRegShd->Shd.isp_wdr0_cfg.reg_wdr_ef_ratio = 1024;
            handle->IspRegShd->Shd.isp_wdr0_cfg.reg_wdr_ef_base = 0;
            handle->IspRegShd->Shd.isp_wdr0_cfg.reg_wdr_efr_ratio = 1024;
            handle->IspRegShd->Shd.isp_wdr0_cfg.reg_wdr_efr_base = 0;
        }
        else
        {
            handle->doIP1st[ENU_WDRLOC] = cfg->data[0];
            handle->IspRegShd->Shd.isp_wdr1_cfg.reg_wdr_frame_1st_en = 0;

            if ((TotalGain == PreTotalGain) && (Shutter == PreShutter))
            {
                handle->IspRegShd->Shd.isp_wdr0_cfg.reg_wdr_ef_ratio = 1024;
                handle->IspRegShd->Shd.isp_wdr0_cfg.reg_wdr_ef_base = 0;
                handle->IspRegShd->Shd.isp_wdr0_cfg.reg_wdr_efr_ratio = 1024;
                handle->IspRegShd->Shd.isp_wdr0_cfg.reg_wdr_efr_base = 0;
            }
            else
            {
                tmp = CamOsMathDivU64(((MS_U64)PreTotalGain * PreShutter) << 10, MAX((MS_U64)TotalGain * Shutter, 1), &nRemainder);

                if (tmp >= 0x4000)
                    sft = 3;
                else if (tmp >= 0x2000)
                    sft = 2;
                else if (tmp >= 0x1000)
                    sft = 1;
                else
                    sft = 0;

                handle->IspRegShd->Shd.isp_wdr0_cfg.reg_wdr_ef_ratio = MIN(tmp >> sft, 0xFFF);
                handle->IspRegShd->Shd.isp_wdr0_cfg.reg_wdr_ef_base = sft;

                tmp = CamOsMathDivU64(((MS_U64)TotalGain * Shutter) << 10, MAX((MS_U64)PreTotalGain * PreShutter, 1), &nRemainder);

                if (tmp >= 0x4000)
                    sft = 3;
                else if (tmp >= 0x2000)
                    sft = 2;
                else if (tmp >= 0x1000)
                    sft = 1;
                else
                    sft = 0;

                handle->IspRegShd->Shd.isp_wdr0_cfg.reg_wdr_efr_ratio = MIN(tmp >> sft, 0xFFF);
                handle->IspRegShd->Shd.isp_wdr0_cfg.reg_wdr_efr_base = sft;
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
    {
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_SpikeNR_offset[i], str + i);
    }
    handle->IspRegShd->dirty[SHAD_SpikeNR] = 1;

    {
        Mercury6_reg_isp_ct_spk *isp_ct_spk_cfg = &handle->IspRegShd->Shd.isp_ct_spk_cfg;

        isp_ct_spk_cfg->reg_spk_blend_slope0 = (isp_ct_spk_cfg->reg_spk_blend_out0 * 1024) / MAX(isp_ct_spk_cfg->reg_spk_blend_in0, 1);
        isp_ct_spk_cfg->reg_spk_blend_slope1 = ((isp_ct_spk_cfg->reg_spk_blend_out1 - isp_ct_spk_cfg->reg_spk_blend_out0) * 1024) / MAX(isp_ct_spk_cfg->reg_spk_blend_in1 - isp_ct_spk_cfg->reg_spk_blend_in0, 1);
        isp_ct_spk_cfg->reg_spk_blend_slope2 = ((isp_ct_spk_cfg->reg_spk_blend_out2 - isp_ct_spk_cfg->reg_spk_blend_out1) * 1024) / MAX(isp_ct_spk_cfg->reg_spk_blend_in2 - isp_ct_spk_cfg->reg_spk_blend_in1, 1);
        isp_ct_spk_cfg->reg_spk_blend_slope3 = ((isp_ct_spk_cfg->reg_spk_blend_out3 - isp_ct_spk_cfg->reg_spk_blend_out2) * 1024) / MAX(isp_ct_spk_cfg->reg_spk_blend_in3 - isp_ct_spk_cfg->reg_spk_blend_in2, 1);
        isp_ct_spk_cfg->reg_spk_blend_slope4 = ((isp_ct_spk_cfg->reg_spk_blend_out4 - isp_ct_spk_cfg->reg_spk_blend_out3) * 1024) / MAX(isp_ct_spk_cfg->reg_spk_blend_in4 - isp_ct_spk_cfg->reg_spk_blend_in3, 1);
        isp_ct_spk_cfg->reg_spk_blend_slope5 = ((1024 - isp_ct_spk_cfg->reg_spk_blend_out4) * 1024) / MAX(600 - isp_ct_spk_cfg->reg_spk_blend_in4, 1);
    }

    return 0;
}

int IspRegSetSDC(iq_handle_t *handle, IQ_SDC_CFG *cfg)
{
    int i;
    int str = DBG_IQ_SDC_START + 1;
    int cnt = DBG_IQ_SDC_END - DBG_IQ_SDC_START - 1;

    for (i = 0; i < cnt; i++)
    {
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_SDC_offset[i], str + i);
    }
    handle->IspRegShd->dirty[SHAD_SDC] = 1;

    if (cfg->data[0] == 1)
    {
        IspMLoadSetSDC(handle);
    }

    {
        Mercury6_reg_isp_dpc *isp_dpc_cfg = &handle->IspRegShd->Shd.isp_dpc_cfg;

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
    {
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_DM_offset[i], str + i);
    }

    handle->IspRegShd->dirty[SHAD_DM] = 1;

    return 0;
}

int IspRegSetCCM(iq_handle_t *handle, IQ_CCM_CFG *cfg)
{
    int i;
    int str = DBG_IQ_CCM_START + 1;
    int cnt = DBG_IQ_CCM_END - DBG_IQ_CCM_START - 1;

    for (i = 0; i < cnt; i++)
    {
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_CCM_offset[i], str + i);
    }

    handle->IspRegShd->dirty[SHAD_CCM] = 1;

    return 0;
}

int IspRegSetHSV(iq_handle_t *handle, IQ_HSV_CFG *cfg)
{
    int i;
    int str = DBG_IQ_HSV_START + 1;
    int cnt = DBG_IQ_HSV_END - DBG_IQ_HSV_START - 1;

    for (i = 0; i < cnt; i++)
    {
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_HSV_offset[i], str + i);
    }

    handle->IspRegShd->dirty[SHAD_HSV] = 1;

    return 0;
}

int IspRegSetGAMA_C2A_ISP(iq_handle_t *handle, IQ_GAMA_C2A_ISP_CFG *cfg)
{
    int i;
    int str = DBG_IQ_GAMA_C2A_ISP_START + 1;
    int cnt = DBG_IQ_GAMA_C2A_ISP_END - DBG_IQ_GAMA_C2A_ISP_START - 1;

    for (i = 0; i < cnt; i++)
    {
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_GAMA_C2A_ISP_offset[i], str + i);
    }
    handle->IspRegShd->dirty[SHAD_GAMA_C2A_ISP] = 1;

    if (cfg->data[0] == 1)
    {
        IspMLoadSetGAMA_C2A_ISP(handle);
    }

    return 0;
}

int IspRegSetR2Y(iq_handle_t *handle, IQ_R2Y_CFG *cfg)
{
    int i;
    int str = DBG_IQ_R2Y_START + 1;
    int cnt = DBG_IQ_R2Y_END - DBG_IQ_R2Y_START - 1;

    for (i = 0; i < cnt; i++)
    {
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_R2Y_offset[i], str + i);
    }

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
    {
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_XNR_offset[i], str + i);
    }

    handle->IspRegShd->dirty[SHAD_XNR] = 1;

    return 0;
}

int IspRegSetYEE(iq_handle_t *handle, IQ_YEE_CFG *cfg)
{
    int i;
    int str = DBG_IQ_YEE_START + 1;
    int cnt = DBG_IQ_YEE_END - DBG_IQ_YEE_START - 1;

    for (i = 0; i < cnt; i++)
    {
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_YEE_offset[i], str + i);
    }
    handle->IspRegShd->dirty[SHAD_YEE] = 1;

    {
        Mercury6_reg_isp_shp *isp_shp_cfg = &handle->IspRegShd->Shd.isp_shp_cfg;

        isp_shp_cfg->reg_ee_sat_slope = 4096 / MAX(isp_shp_cfg->reg_ee_sat_th2 - isp_shp_cfg->reg_ee_sat_th1, 1);
    }

    return 0;
}

int IspRegSetSIIR(iq_handle_t *handle, IQ_SIIR_CFG *cfg)
{
    int i;
    int str = DBG_IQ_SIIR_START + 1;
    int cnt = DBG_IQ_SIIR_END - DBG_IQ_SIIR_START - 1;

    for (i = 0; i < cnt; i++)
    {
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_SIIR_offset[i], str + i);
    }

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
    {
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_PFC_offset[i], str + i);
    }
    handle->IspRegShd->dirty[SHAD_PFC] = 1;

    {
        Mercury6_reg_isp_bpfc *isp_bpfc_cfg = &handle->IspRegShd->Shd.isp_bpfc_cfg;
        Mercury6_reg_isp_gain0 *isp_gain0_cfg = &handle->IspRegShd->ShdPerFrame.isp_gain0_cfg;

        if (handle->IqInput->nMode == IQ_MODE_HDR)
        {
            isp_bpfc_cfg->reg_pfc_obc_r = 0;
            isp_bpfc_cfg->reg_pfc_obc_gr = 0;
            isp_bpfc_cfg->reg_pfc_obc_gb = 0;
            isp_bpfc_cfg->reg_pfc_obc_b = 0;
            isp_bpfc_cfg->reg_pfc_wbg_r = 1024;
            isp_bpfc_cfg->reg_pfc_wbg_gr = 1024;
            isp_bpfc_cfg->reg_pfc_wbg_gb = 1024;
            isp_bpfc_cfg->reg_pfc_wbg_b = 1024;
            isp_bpfc_cfg->reg_pfc_div_val_r = 4096;
            isp_bpfc_cfg->reg_pfc_div_val_gr = 4096;
            isp_bpfc_cfg->reg_pfc_div_val_gb = 4096;
            isp_bpfc_cfg->reg_pfc_div_val_b = 4096;
        }
        else
        {
            isp_bpfc_cfg->reg_pfc_obc_r = isp_gain0_cfg->reg_isp_obc_r_ofst >> 4;
            isp_bpfc_cfg->reg_pfc_obc_gr = isp_gain0_cfg->reg_isp_obc_gr_ofst >> 4;
            isp_bpfc_cfg->reg_pfc_obc_gb = isp_gain0_cfg->reg_isp_obc_gb_ofst >> 4;
            isp_bpfc_cfg->reg_pfc_obc_b = isp_gain0_cfg->reg_isp_obc_b_ofst >> 4;
            isp_bpfc_cfg->reg_pfc_wbg_r = handle->IqInput->nAwbRx1024;
            isp_bpfc_cfg->reg_pfc_wbg_gr = handle->IqInput->nAwbGx1024;
            isp_bpfc_cfg->reg_pfc_wbg_gb = handle->IqInput->nAwbGx1024;
            isp_bpfc_cfg->reg_pfc_wbg_b = handle->IqInput->nAwbBx1024;
            isp_bpfc_cfg->reg_pfc_div_val_r = 0x400000 / isp_bpfc_cfg->reg_pfc_wbg_r;
            isp_bpfc_cfg->reg_pfc_div_val_gr = 0x400000 / isp_bpfc_cfg->reg_pfc_wbg_gr;
            isp_bpfc_cfg->reg_pfc_div_val_gb = 0x400000 / isp_bpfc_cfg->reg_pfc_wbg_gb;
            isp_bpfc_cfg->reg_pfc_div_val_b = 0x400000 / isp_bpfc_cfg->reg_pfc_wbg_b;
        }

        if (handle->IspRotate_En == IQ_ON)
        {
            isp_bpfc_cfg->reg_insrc_mode = 0;
            isp_bpfc_cfg->reg_gsat_switch = 0;
        }
        else
        {
            isp_bpfc_cfg->reg_insrc_mode = 1;
        }
    }

    return 0;
}

int IspRegSetGNR(iq_handle_t *handle, IQ_GNR_CFG *cfg)
{
    int i;
    int str = DBG_IQ_GNR_START + 1;
    int cnt = DBG_IQ_GNR_END - DBG_IQ_GNR_START - 1;

    for (i = 0; i < cnt; i++)
    {
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_GNR_offset[i], str + i);
    }
    handle->IspRegShd->dirty[SHAD_GNR] = 1;

    {
        Mercury6_reg_isp_mlnr0 *isp_mlnr0_cfg = &handle->IspRegShd->Shd.isp_mlnr0_cfg;

        isp_mlnr0_cfg->reg_mlnr_str_by_sat_slope = 4096 / MAX(isp_mlnr0_cfg->reg_mlnr_str_by_sat_th2 - isp_mlnr0_cfg->reg_mlnr_str_by_sat_th1, 1);
    }

    return 0;
}

int IspRegSetUVM(iq_handle_t *handle, IQ_UVM_CFG *cfg)
{
    int i;
    int str = DBG_IQ_UVM_START + 1;
    int cnt = DBG_IQ_UVM_END - DBG_IQ_UVM_START - 1;

    for (i = 0; i < cnt; i++)
    {
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_UVM_offset[i], str + i);
    }

    handle->IspRegShd->dirty[SHAD_UVM] = 1;

    return 0;
}

int IspRegSetWDRGBL(iq_handle_t *handle, IQ_WDRGBL_CFG *cfg)
{
    return 0;
}

int IspRegSetADJUV(iq_handle_t *handle, IQ_ADJUV_CFG *cfg)
{
    int i;
    int str = DBG_IQ_ADJUV_START + 1;
    int cnt = DBG_IQ_ADJUV_END - DBG_IQ_ADJUV_START - 1;

    for (i = 0; i < cnt; i++)
    {
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_ADJUV_offset[i], str + i);
    }

    handle->IspRegShd->dirty[SHAD_ADJUV] = 1;

    return 0;
}

int IspRegSetMXNR(iq_handle_t *handle, IQ_MXNR_CFG *cfg)
{
    int i;
    int str = DBG_IQ_MXNR_START + 1;
    int cnt = DBG_IQ_MXNR_END - DBG_IQ_MXNR_START - 1;

    for (i = 0; i < cnt; i++)
    {
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_MXNR_offset[i], str + i);
    }

    handle->IspRegShd->dirty[SHAD_MXNR] = 1;

    return 0;
}

int IspRegSetYUVGAMA(iq_handle_t *handle, IQ_YUVGAMA_CFG *cfg)
{
    int i;
    int str = DBG_IQ_YUVGAMA_START + 1;
    int cnt = DBG_IQ_YUVGAMA_END - DBG_IQ_YUVGAMA_START - 1;

    for (i = 0; i < cnt; i++)
    {
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_YUVGAMA_offset[i], str + i);
    }
    handle->IspRegShd->dirty[SHAD_YUVGAMA] = 1;

    if (cfg->data[0] == 1)
    {
        IspMLoadSetYUVGAMA(handle);
    }

    return 0;
}

int IspRegSetYCUVM10(iq_handle_t *handle, IQ_YCUVM10_CFG *cfg)
{
    int i;
    int str = DBG_IQ_YCUVM10_START + 1;
    int cnt = DBG_IQ_YCUVM10_END - DBG_IQ_YCUVM10_START - 1;

    for (i = 0; i < cnt; i++)
    {
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_YCUVM10_offset[i], str + i);
    }

    handle->IspRegShd->dirty[SHAD_YCUVM10] = 1;

    return 0;
}

int IspRegSetCOLORTRANS(iq_handle_t *handle, IQ_COLORTRANS_CFG *cfg)
{
    int i;
    int str = DBG_IQ_COLORTRANS_START + 1;
    int cnt = DBG_IQ_COLORTRANS_END - DBG_IQ_COLORTRANS_START - 1;

    for (i = 0; i < cnt; i++)
    {
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_COLORTRANS_offset[i], str + i);
    }

    handle->IspRegShd->dirty[SHAD_COLORTRANS] = 1;

    return 0;
}

inline int IspMLoadSetFPN(iq_handle_t *handle)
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

    for (i = 0; i < handle->uALSCTblW * handle->uALSCTblH; i++)
    {
        handle->MloadShd->Shd.m6_alsc_p0[i * 4 + 0] = ((MS_U16 *)&handle->iq_sub.IQ_ALSC.data[74])[i];
        handle->MloadShd->Shd.m6_alsc_p0[i * 4 + 1] = ((MS_U16 *)&handle->iq_sub.IQ_ALSC.data[992])[i];
        handle->MloadShd->Shd.m6_alsc_p0[i * 4 + 2] = ((MS_U16 *)&handle->iq_sub.IQ_ALSC.data[1910])[i];
        handle->MloadShd->Shd.m6_alsc_p0[i * 4 + 3] = 0;
    }
    handle->MloadShd->dirty[eSHAD_MLOAD_ALSC_P0] = 1;

    return 0;
}

int IspMLoadSetALSC_P1(iq_handle_t *handle)
{
    return 0;
}

int IspMLoadSetWDRLOC(iq_handle_t *handle)
{
    int i;

    memcpy(handle->MloadShd->Shd.m6_wdr_fmap_fore, handle->MloadShd->Shd.m6_wdr_fmap_back, sizeof(handle->MloadShd->Shd.m6_wdr_fmap_back));
    handle->MloadShd->dirty[eSHAD_MLOAD_WDR_FMAP_FORE] = 1;

    if (handle->IqInput->nMode == IQ_MODE_HDR)
    {
        for (i = 0; i < 32; i++)
        {
            handle->MloadShd->Shd.m6_wdr_fmap_back[i] =
                ((MS_U16 *)&handle->iq_sub.IQ_WDRLOC.data[216])[i] + (handle->iq_sub.IQ_WDRLOC.data[184 + i] << 12);
        }
    }
    else
    {
        for (i = 0; i < 32; i++)
        {
            handle->MloadShd->Shd.m6_wdr_fmap_back[i] =
                ((MS_U16 *)&handle->iq_sub.IQ_WDRLOC.data[120])[i] + (handle->iq_sub.IQ_WDRLOC.data[88 + i] << 12);
        }
    }

    memcpy(handle->MloadShd->Shd.m6_non_linear, &handle->iq_sub.IQ_WDRLOC.data[412], 66);
    memcpy(handle->MloadShd->Shd.m6_linear, &handle->iq_sub.IQ_WDRLOC.data[346], 66);
    memcpy(handle->MloadShd->Shd.m6_wdr_alpha, &handle->iq_sub.IQ_WDRLOC.data[280], 66);

    for (i = 0; i < 33; i++)
    {
        if ((i & 1) == 0)
        {
            handle->MloadShd->Shd.m6_wdr_sat[i] =
                handle->iq_sub.IQ_WDRLOC.data[478 + i] +
                (handle->iq_sub.IQ_WDRLOC.data[479 + i] << 8);
        }
        else
        {
            handle->MloadShd->Shd.m6_wdr_sat[i] = 0;
        }
    }

    handle->MloadShd->dirty[eSHAD_MLOAD_NON_LINEAR] = 1;
    handle->MloadShd->dirty[eSHAD_MLOAD_LINEAR] = 1;
    handle->MloadShd->dirty[eSHAD_MLOAD_WDR_FMAP_BACK] = 1;
    handle->MloadShd->dirty[eSHAD_MLOAD_WDR_ALPHA] = 1;
    handle->MloadShd->dirty[eSHAD_MLOAD_WDR_SAT] = 1;

    return 0;
}

int IspMLoadSetSDC(iq_handle_t *handle)
{
    int i;

    for (i = 0; i < 512; i++)
    {
        handle->MloadShd->Shd.m6_def[i] = ((MS_U16 *)&handle->iq_sub.IQ_SDC.data[12])[i];
    }
    handle->MloadShd->dirty[eSHAD_MLOAD_DEF] = 1;

    return 0;
}

int IspMLoadSetGAMA_C2A_ISP(iq_handle_t *handle)
{
    int i;

    for (i = 0; i < 256; i++)
    {
        handle->MloadShd->Shd.m6_gm12to10[i * 4 + 0] = ((MS_U16 *)&handle->iq_sub.IQ_GAMA_C2A_ISP.data[2])[i];
        handle->MloadShd->Shd.m6_gm12to10[i * 4 + 1] = ((MS_U16 *)&handle->iq_sub.IQ_GAMA_C2A_ISP.data[514])[i];
        handle->MloadShd->Shd.m6_gm12to10[i * 4 + 2] = ((MS_U16 *)&handle->iq_sub.IQ_GAMA_C2A_ISP.data[1026])[i];
        handle->MloadShd->Shd.m6_gm12to10[i * 4 + 3] = 0;
    }
    handle->MloadShd->dirty[eSHAD_MLOAD_GM12TO10] = 1;

    return 0;
}

int IspMLoadSetYUVGAMA(iq_handle_t *handle)
{
    int i;

    for (i = 0; i < 256; i++)
    {
        handle->MloadShd->Shd.m6_yuv_gm[i * 4 + 2] = ((MS_U16 *)&handle->iq_sub.IQ_YUVGAMA.data[4])[i];
        handle->MloadShd->Shd.m6_yuv_gm[i * 4 + 3] = 0;
    }
    for (i = 0; i < 128; i++)
    {
        handle->MloadShd->Shd.m6_yuv_gm[i * 4 + 0] = ((MS_U16 *)&handle->iq_sub.IQ_YUVGAMA.data[516])[i];
        handle->MloadShd->Shd.m6_yuv_gm[i * 4 + 1] = ((MS_U16 *)&handle->iq_sub.IQ_YUVGAMA.data[772])[i];
        handle->MloadShd->Shd.m6_yuv_gm[i * 4 + 512] = ((MS_U16 *)&handle->iq_sub.IQ_YUVGAMA.data[516])[i];
        handle->MloadShd->Shd.m6_yuv_gm[i * 4 + 513] = ((MS_U16 *)&handle->iq_sub.IQ_YUVGAMA.data[772])[i];
    }
    handle->MloadShd->dirty[eSHAD_MLOAD_YUV_GM] = 1;

    return 0;
}
