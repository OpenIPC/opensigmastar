#ifndef _MHAL_CHIP_COMMON_ISPALGO_HAL_INFINITY6C_INC_CAMALGO_IQ_SHADOW_H_
#define _MHAL_CHIP_COMMON_ISPALGO_HAL_INFINITY6C_INC_CAMALGO_IQ_SHADOW_H_

#include "iq_regset.h"
#include "iq_struct.h"

int IspRegSetINIT(iq_handle_t *handle);

int IspRegSetDECOMP(iq_handle_t *handle, IQ_DECOMP_CFG *cfg);

int IspRegSetNR3D(iq_handle_t *handle, IQ_NR3D_CFG *cfg);

int IspRegSetOBC(iq_handle_t *handle, IQ_OBC_CFG *cfg);

int IspRegSetOBC_P1(iq_handle_t *handle, IQ_OBC_P1_CFG *cfg);

int IspRegSetLSC(iq_handle_t *handle, IQ_LSC_CFG *cfg);

int IspRegSetALSC(iq_handle_t *handle, IQ_ALSC_CFG *cfg);

int IspRegSetHDR(iq_handle_t *handle, IQ_HDR_CFG *cfg);

int IspRegSetGAMA_16to12(iq_handle_t *handle, IQ_GAMA_16to12_CFG *cfg);

int IspRegSetDPC(iq_handle_t *handle, IQ_DPC_CFG *cfg);

int IspRegSetANTICT(iq_handle_t *handle, IQ_ANTICT_CFG *cfg);

int IspRegSetRGBIR(iq_handle_t *handle, IQ_RGBIR_CFG *cfg);

int IspRegSetWDRLOC(iq_handle_t *handle, IQ_WDRLOC_CFG *cfg);

int IspRegSetSpikeNR(iq_handle_t *handle, IQ_SpikeNR_CFG *cfg);

int IspRegSetSDC(iq_handle_t *handle, IQ_SDC_CFG *cfg);

int IspRegSetDM(iq_handle_t *handle, IQ_DM_CFG *cfg);

int IspRegSetCCM(iq_handle_t *handle, IQ_CCM_CFG *cfg);

int IspRegSetHSV(iq_handle_t *handle, IQ_HSV_CFG *cfg);

int IspRegSetGAMA_C2A_ISP(iq_handle_t *handle, IQ_GAMA_C2A_ISP_CFG *cfg);

int IspRegSetR2Y(iq_handle_t *handle, IQ_R2Y_CFG *cfg);

int IspRegSetXNR(iq_handle_t *handle, IQ_XNR_CFG *cfg);

int IspRegSetYEE(iq_handle_t *handle, IQ_YEE_CFG *cfg);

int IspRegSetSIIR(iq_handle_t *handle, IQ_SIIR_CFG *cfg);

int IspRegSetPFC(iq_handle_t *handle, IQ_PFC_CFG *cfg);

int IspRegSetGNR(iq_handle_t *handle, IQ_GNR_CFG *cfg);

int IspRegSetADJUV(iq_handle_t *handle, IQ_ADJUV_CFG *cfg);

int IspRegSetYUVGAMA(iq_handle_t *handle, IQ_YUVGAMA_CFG *cfg);

int IspRegSetYCUVM10(iq_handle_t *handle, IQ_YCUVM10_CFG *cfg);

int IspRegSetCOLORTRANS(iq_handle_t *handle, IQ_COLORTRANS_CFG *cfg);

int IspRegSetDARK_SHADING(iq_handle_t *handle, IQ_DARK_SHADING_CFG *cfg);

int IspRegSetYC_CT(iq_handle_t *handle, IQ_YC_CT_CFG *cfg);

int IspRegSetYEE1(iq_handle_t *handle, IQ_YEE1_CFG *cfg);

#endif
