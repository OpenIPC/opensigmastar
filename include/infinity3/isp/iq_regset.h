#ifndef _IQ_REGSET_H_
#define _IQ_REGSET_H_

#include <time.h>
#include "iq_struct.h"
#include "drv_ms_cus_sensor.h"
#include "drv_cam_iq.h"
#include "MsTypes.h"

typedef struct
{
    u32 u4TSIdx;
    struct timespec ts[2];
} PROF_t;

void pIQ_Profiling(PROF_t *, char *);
int getMirrorFlipTable(u16 *src, u16 *dst, CUS_CAMSENSOR_ORIT orit);
int interto_twos_complement(int in);
int IQ_PARAMETER_TYPE(int type);
int IQ_Set_InterpSet_CFG(iq_handle_t *handle, IQPARA_INTERP paInter, u8 mode);
int IQ_Set_TempCtrl_CFG(iq_handle_t *handle, IQ2_TEMPTURE_CFG tempture, u8 tind, u8 mode);
int IQ_Set_DECOMP_CFG(iq_handle_t *handle, IQ_DECOMP_CFG decomp, u8 isoind, u8 blkind, u8 mode);
int IQ_Set_HDR16to12_CFG(iq_handle_t *handle, IQ_HDR16to12_CFG hdr16to12, u8 isoind, u8 blkind, u8 mode);
int IQ_Set_FPN_CFG(iq_handle_t *handle, IQ_FPN_CFG fpn, u8 isoind, u8 blkind, u8 mode);
int IQ_Set_SDC_CFG(iq_handle_t *handle, IQ_SDC_CFG sdc, u8 isoind, u8 blkind, u8 mode);
int IQ_Set_DPC_CFG(iq_handle_t *handle, IQ_DPC_CFG dpc, u8 isoind, u8 blkind, u8 mode);
int IQ_Set_GE_CFG(iq_handle_t *handle, IQ_GE_CFG ge, u8 isoind, u8 blkind, u8 mode);
int IQ_Set_ANTICT_CFG(iq_handle_t *handle, IQ_ANTICT_CFG antict, u8 isoind, u8 blkind, u8 mode);
int IQ_Set_RGBIR_CFG(iq_handle_t *handle, IQ_RGBIR_CFG RGBIR, u8 isoind, u8 blkind, u8 mode);
int IQ_Set_OBC_CFG(iq_handle_t *handle, IQ_OBC_CFG obc, u8 isoind, u8 blkind, u8 mode);
int IQ_Set_GAMA_C2A_ISP_CFG(iq_handle_t *handle, IQ_GAMA_C2A_ISP_CFG gama, u8 isoind, u8 blkind, u8 mode);
int IQ_Set_LSC_CFG(iq_handle_t *handle, IQ_LSC_CFG lsc, u8 isoind, u8 blkind, u8 cctind, u8 mode);
int IQ_Set_ALSC_CFG(iq_handle_t *handle, IQ_ALSC_CFG alsc, u8 isoind, u8 blkind, u8 cctind, u8 mode);
int IQ_Set_BDNR_CFG(iq_handle_t *handle, IQ_BDNR_CFG bdnr, u8 isoind, u8 blkind, u8 mode);
int IQ_Set_SpikeNR_CFG(iq_handle_t *handle, IQ_SpikeNR_CFG spike, u8 isoind, u8 blkind, u8 mode);
int IQ_Set_BSNR_CFG(iq_handle_t *handle, IQ_BSNR_CFG bsnr, u8 isoind, u8 blkind, u8 mode);
int IQ_Set_NM_CFG(iq_handle_t *handle, IQ_NM_CFG nm, u8 isoind, u8 blkind, u8 mode);
int IQ_Set_DM_CFG(iq_handle_t *handle, IQ_DM_CFG dm, u8 isoind, u8 blkind, u8 mode);
int IQ_Set_PostDN_CFG(iq_handle_t *handle, IQ_PostDN_CFG postdn, u8 isoind, u8 blkind, u8 mode);
int IQ_Set_FalseColor_CFG(iq_handle_t *handle, IQ_FalseColor_CFG falsecolor, u8 isoind, u8 blkind, u8 mode);
int IQ_Set_GAMA_A2A_ISP_CFG(iq_handle_t *handle, IQ_GAMA_A2A_ISP_CFG cfg, u8 isoind, u8 blkind, u8 mode);
int IQ_Set_MCNR_CFG(iq_handle_t *handle, IQ_MCNR_CFG cfg, u8 isoind, u8 blkind, u8 mode);
int IQ_Set_NLM_CFG(iq_handle_t *handle, IQ_NLM_CFG cfg, u8 isoind, u8 blkind, u8 mode);
int IQ_Set_XNR_CFG(iq_handle_t *handle, IQ_XNR_CFG cfg, u8 isoind, u8 blkind, u8 mode);
int IQ_Set_LDC_CFG(iq_handle_t *handle, IQ_LDC_CFG cfg, u8 isoind, u8 blkind, u8 mode);
int IQ_Set_CCM_CFG(iq_handle_t *handle, IQ_CCM_CFG cfg, u8 isoind, u8 blkind, u8 cctind, u8 mode);
int IQ_Set_CCM2_CFG(iq_handle_t *handle, IQ_CCM_CFG cfg, u8 isoind, u8 blkind, u8 cctind, u8 mode);
int IQ_Set_HSV_CFG(iq_handle_t *handle, IQ_HSV_CFG cfg, u8 isoind, u8 blkind, u8 cctind, u8 mode);
int IQ_Set_HSV2_CFG(iq_handle_t *handle, IQ_HSV_CFG cfg, u8 isoind, u8 blkind, u8 cctind, u8 mode);
int IQ_Set_GAMA_C2A_SC_CFG(iq_handle_t *handle, IQ_GAMA_C2A_SC_CFG cfg, u8 isoind, u8 blkind, u8 mode);
int IQ_Set_GAMA_A2C_SC_CFG(iq_handle_t *handle, IQ_GAMA_A2C_SC_CFG cfg, u8 isoind, u8 blkind, u8 mode);
int IQ_Set_R2Y_CFG(iq_handle_t *handle, IQ_R2Y_CFG cfg, u8 isoind, u8 blkind, u8 mode);
int IQ_Set_TwoDPK_CFG(iq_handle_t *handle, IQ_TwoDPK_CFG cfg, u8 isoind, u8 blkind, u8 mode);
int IQ_Set_LCE_CFG(iq_handle_t *handle, IQ_LCE_CFG cfg, u8 isoind, u8 blkind, u8 mode);
int IQ_Set_DLC_CFG(iq_handle_t *handle, IQ_DLC_CFG cfg, u8 isoind, u8 blkind, u8 mode);
int IQ_Set_HIST_CFG(iq_handle_t *handle, IQ_DLC_CFG dlc, u8 isoind, u8 blkind, u8 mode);
int IQ_Set_UVC_CFG(iq_handle_t *handle, IQ_UVC_CFG cfg, u8 isoind, u8 blkind, u8 mode);
int IQ_Set_IHC_CFG(iq_handle_t *handle, IQ_IHC_CFG cfg, IQ_IHCICC_CFG cfg1, u8 isoind, u8 blkind, u8 mode);
int IQ_Set_ICC_CFG(iq_handle_t *handle, IQ_ICC_CFG cfg, u8 isoind, u8 blkind, u8 mode, u8 forceICC);
int IQ_Set_IBC_CFG(iq_handle_t *handle, IQ_IBC_CFG cfg, u8 isoind, u8 blkind, u8 mode);
int IQ_Set_FCC_CFG(iq_handle_t *handle, IQ_FCC_CFG cfg, u8 isoind, u8 blkind, u8 mode);
int IQ_Set_ACK_CFG(iq_handle_t *handle, IQ_ACK_CFG cfg, u8 isoind, u8 blkind, u8 mode);
int IQ_Set_YEE_CFG(iq_handle_t *handle, IQ_YEE_CFG cfg, u8 isoind, u8 blkind, u8 mode);
int IQ_Set_ACLUT_CFG(iq_handle_t *handle, IQ_ACLUT_CFG cfg, u8 isoind, u8 blkind, u8 mode);
int IQ_Set_WDR_GBL_CFG(iq_handle_t *handle, IQ_WDR_GBL_CFG cfg, u8 isoind, u8 blkind, u8 mode);
int IQ_Set_WDR_LOC_CFG(iq_handle_t *handle, IQ_WDR_LOC_CFG cfg, u8 isoind, u8 blkind, u8 mode);
int IQ_Set_ADJUV_CFG(iq_handle_t *handle, IQ_ADJUV_CFG cfg, u8 isoind, u8 blkind, u8 mode);
int IQ_Set_MXNR_CFG(iq_handle_t *handle, IQ_MXNR_CFG cfg, u8 isoind, u8 blkind, u8 mode);
int IQ_Set_YUVGAMA_CFG(iq_handle_t *handle, IQ_YUVGAMA_CFG cfg, u8 isoind, u8 blkind, u8 mode);
int IQ_Set_YCUVM10_CFG(iq_handle_t *handle, IQ_YCUVM10_CFG cfg, u8 isoind, u8 blkind, u8 mode);
int IQ_Set_COLORTRANS_CFG(iq_handle_t *handle, IQ_COLORTRANS_CFG cfg, u8 isoind, u8 blkind, u8 mode);
int IQ_Get_DECOMP_CFG(iq_handle_t *handle, IQ_DECOMP_CFG *cfg, u8 blkind, u8 mode);
int IQ_Get_HDR16to12_CFG(iq_handle_t *handle, IQ_HDR16to12_CFG *cfg, u8 blkind, u8 mode);
int IQ_Get_FPN_CFG(iq_handle_t *handle, IQ_FPN_CFG *cfg, u8 blkind, u8 mode);
int IQ_Get_DPC_CFG(iq_handle_t *handle, IQ_DPC_CFG *cfg, u8 blkind, u8 mode);
int IQ_Get_GE_CFG(iq_handle_t *handle, IQ_GE_CFG *cfg, u8 blkind, u8 mode);
int IQ_Get_ANTICT_CFG(iq_handle_t *handle, IQ_ANTICT_CFG *cfg, u8 blkind, u8 mode);
int IQ_Get_OBC_CFG(iq_handle_t *handle, IQ_OBC_CFG *cfg, u8 blkind, u8 mode);
int IQ_Get_GAMA_C2A_ISP_CFG(iq_handle_t *handle, IQ_GAMA_C2A_ISP_CFG *cfg, u8 blkind, u8 mode);
int IQ_Get_LSC_CFG(iq_handle_t *handle, IQ_LSC_CFG *cfg, u8 blkind, u8 cctind, u8 mode);
int IQ_Get_ALSC_CFG(iq_handle_t *handle, IQ_ALSC_CFG *cfg, u8 blkind, u8 cctind, u8 mode);
int IQ_Get_BDNR_CFG(iq_handle_t *handle, IQ_BDNR_CFG *cfg, u8 blkind, u8 mode);
int IQ_Get_SpikeNR_CFG(iq_handle_t *handle, IQ_SpikeNR_CFG *cfg, u8 blkind, u8 mode);
int IQ_Get_BSNR_CFG(iq_handle_t *handle, IQ_BSNR_CFG *cfg, u8 blkind, u8 mode);
int IQ_Get_NM_CFG(iq_handle_t *handle, IQ_NM_CFG *cfg, u8 blkind, u8 mode);
int IQ_Get_DM_CFG(iq_handle_t *handle, IQ_DM_CFG *cfg, u8 blkind, u8 mode);
int IQ_Get_PostDN_CFG(iq_handle_t *handle, IQ_PostDN_CFG *cfg, u8 blkind, u8 mode);
int IQ_Get_FalseColor_CFG(iq_handle_t *handle, IQ_FalseColor_CFG *cfg, u8 blkind, u8 mode);
int IQ_Get_GAMA_A2A_ISP_CFG(iq_handle_t *handle, IQ_GAMA_A2A_ISP_CFG *cfg, u8 blkind, u8 mode);
int IQ_Get_MCNR_CFG(iq_handle_t *handle, IQ_MCNR_CFG *cfg, u8 blkind, u8 mode);
int IQ_Get_NLM_CFG(iq_handle_t *handle, IQ_NLM_CFG *cfg, u8 blkind, u8 mode);
int IQ_Get_CCM_CFG(iq_handle_t *handle, IQ_CCM_CFG *cfg, u8 blkind, u8 mode);
int IQ_Get_GAMA_C2A_SC_CFG(iq_handle_t *handle, IQ_GAMA_C2A_SC_CFG *cfg, u8 blkind, u8 mode);
int IQ_Get_GAMA_A2C_SC_CFG(iq_handle_t *handle, IQ_GAMA_A2C_SC_CFG *cfg, u8 blkind, u8 mode);
int IQ_Get_R2Y_CFG(iq_handle_t *handle, IQ_R2Y_CFG *cfg, u8 blkind, u8 mode);
int IQ_Get_TwoDPK_CFG(iq_handle_t *handle, IQ_TwoDPK_CFG *cfg, u8 blkind, u8 mode);
int IQ_Get_LCE_CFG(iq_handle_t *handle, IQ_LCE_CFG *cfg, u8 blkind, u8 mode);
int IQ_Get_DLC_CFG(iq_handle_t *handle, IQ_DLC_CFG *cfg, u8 blkind, u8 mode);
int IQ_Get_UVC_CFG(iq_handle_t *handle, IQ_UVC_CFG *cfg, u8 blkind, u8 mode);
int IQ_Get_IHC_CFG(iq_handle_t *handle, IQ_IHC_CFG *cfg, IQ_IHCICC_CFG *cfg1, u8 blkind, u8 mode);
int IQ_Get_ICC_CFG(iq_handle_t *handle, IQ_ICC_CFG *cfg, u8 blkind, u8 mode);
int IQ_Get_IBC_CFG(iq_handle_t *handle, IQ_IBC_CFG *cfg, u8 blkind, u8 mode);
int IQ_Get_FCC_CFG(iq_handle_t *handle, IQ_FCC_CFG *cfg, u8 blkind, u8 mode);
int IQ_Get_ACK_CFG(iq_handle_t *handle, IQ_ACK_CFG *cfg, u8 blkind, u8 mode);
int IQ_Get_YEE_CFG(iq_handle_t *handle, IQ_YEE_CFG *cfg, u8 blkind, u8 mode);
int IQ_Get_ACLUT_CFG(iq_handle_t *handle, IQ_ACLUT_CFG *cfg, u8 blkind, u8 mode);

#endif
