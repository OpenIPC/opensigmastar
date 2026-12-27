#ifndef _IQ_SHADOW_H_
#define _IQ_SHADOW_H_

typedef struct IQ_REGSET_HANDLE_s iq_handle_t;

#include "iq_struct.h"

int IQ_SHADOW_RegSetInit(iq_handle_t *handle);

int IQ_SHADOW_RegSetDecomp(iq_handle_t *handle, IQ_DECOMP_CFG *cfg);

int IQ_SHADOW_RegSetDecompP1(iq_handle_t *handle, IQ_DECOMP_P1_CFG *cfg);

int IQ_SHADOW_RegSetNr3d(iq_handle_t *handle, IQ_NR3D_CFG *cfg);

int IQ_SHADOW_RegSetFpn(iq_handle_t *handle, IQ_FPN_CFG *cfg);

int IQ_SHADOW_RegSetAibnr(iq_handle_t *handle, IQ_AIBNR_CFG *cfg);

int IQ_SHADOW_RegSetDobc(iq_handle_t *handle, IQ_DOBC_CFG *cfg);

int IQ_SHADOW_RegSetOgo(iq_handle_t *handle, IQ_OGO_CFG *cfg);

void IQ_SHADOW_RegSetObcStaPipe(iq_handle_t *handle);

int IQ_SHADOW_RegSetVifogoP1(iq_handle_t *handle);

int IQ_SHADOW_RegSetObcP1(iq_handle_t *handle, IQ_OBC_P1_CFG *cfg);

int IQ_SHADOW_RegSetLsc(iq_handle_t *handle, IQ_LSC_CFG *cfg);

int IQ_SHADOW_RegSetAlsc(iq_handle_t *handle, IQ_ALSC_CFG *cfg);

int IQ_SHADOW_RegSetHdr(iq_handle_t *handle, IQ_HDR_CFG *cfg);

int IQ_SHADOW_RegSetDpc(iq_handle_t *handle, IQ_DPC_CFG *cfg);

int IQ_SHADOW_RegSetAntict(iq_handle_t *handle, IQ_ANTICT_CFG *cfg);

int IQ_SHADOW_RegSetLog(iq_handle_t *handle, IQ_LOG_CFG *cfg);

int IQ_SHADOW_RegSetWdrloc(iq_handle_t *handle, IQ_WDRLOC_CFG *cfg);

int IQ_SHADOW_RegSetSpikenr(iq_handle_t *handle, IQ_SPIKENR_CFG *cfg);

int IQ_SHADOW_RegSetDm(iq_handle_t *handle, IQ_DM_CFG *cfg);

int IQ_SHADOW_RegSetCcm(iq_handle_t *handle, IQ_CCM_CFG *cfg);

int IQ_SHADOW_RegSetHsv(iq_handle_t *handle, IQ_HSV_CFG *cfg);

int IQ_SHADOW_RegSetGamac2aisp(iq_handle_t *handle, IQ_GAMA_C2A_ISP_CFG *cfg);

int IQ_SHADOW_RegSetR2y(iq_handle_t *handle, IQ_R2Y_CFG *cfg);

int IQ_SHADOW_RegSetXnr(iq_handle_t *handle, IQ_XNR_CFG *cfg);

int IQ_SHADOW_RegSetYee(iq_handle_t *handle, IQ_YEE_CFG *cfg);

int IQ_SHADOW_RegSetSiir(iq_handle_t *handle, IQ_SIIR_CFG *cfg);

int IQ_SHADOW_RegSetPfc(iq_handle_t *handle, IQ_PFC_CFG *cfg);

int IQ_SHADOW_RegSetGnr(iq_handle_t *handle, IQ_GNR_CFG *cfg);

int IQ_SHADOW_RegSetAdjuv(iq_handle_t *handle, IQ_ADJUV_CFG *cfg);

int IQ_SHADOW_RegSetYuvgama(iq_handle_t *handle, IQ_YUVGAMA_CFG *cfg);

int IQ_SHADOW_RegSetYcuvm10(iq_handle_t *handle, IQ_YCUVM10_CFG *cfg);

int IQ_SHADOW_RegSetColortrans(iq_handle_t *handle, IQ_COLORTRANS_CFG *cfg);

int IQ_SHADOW_RegSetDarkshading(iq_handle_t *handle, IQ_DARK_SHADING_CFG *cfg);

int IQ_SHADOW_RegSetDefog(iq_handle_t *handle, IQ_DEFOG_CFG *cfg);

int IQ_SHADOW_RegSetYcct(iq_handle_t *handle, IQ_YC_CT_CFG *cfg);

int IQ_SHADOW_RegSetYee1(iq_handle_t *handle, IQ_YEE1_CFG *cfg);

#endif
