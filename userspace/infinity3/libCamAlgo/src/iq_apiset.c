/*
 * The image quality settings an application asks for (IQ API 2.0). They are
 * limited to what the hardware takes and kept here; iq_feature.c turns them
 * into register settings.
 */
#include <string.h>
#include "iq_apiset.h"

#define LIMIT_MAX(x, max) ((u32)(x) > (max) ? (max) : (x))
#define LIMIT_RANGE(x, min, max) ((x) < (min) ? (min) : (x) > (max) ? (max) : (x))

/* The next lower power of two, 1 to 16. */
static inline u8 limit_power(u8 x)
{
	return x >= 16 ? 16 : x >= 8 ? 8 : x >= 4 ? 4 : x >= 2 ? 2 : 1;
}

static inline void set_nr_bayer_para(NR_BAYER_PARA *to, const NR_BAYER_PARA *from)
{
	to->u16THRR = LIMIT_MAX(from->u16THRR, 255);
	to->u16THRG = LIMIT_MAX(from->u16THRG, 255);
	to->u16THRB = LIMIT_MAX(from->u16THRB, 255);
	to->u8STRR = LIMIT_MAX(from->u8STRR, 15);
	to->u8STRG = LIMIT_MAX(from->u8STRG, 15);
	to->u8STRB = LIMIT_MAX(from->u8STRB, 15);
	to->u8STEPR = LIMIT_MAX(from->u8STEPR, 7);
	to->u8STEPG = LIMIT_MAX(from->u8STEPG, 7);
	to->u8STEPB = LIMIT_MAX(from->u8STEPB, 7);
}

static int pIQ_API20_NR_Bayer_set(IQAPI20_t *handle, IQAPI20_NR_BAYER *paraAPI)
{
	int i;

	handle->NRBayer.APIen = LIMIT_MAX(paraAPI->APIen, 1);
	handle->NRBayer.APImode = LIMIT_MAX(paraAPI->APImode, 1);
	set_nr_bayer_para(&handle->NRBayer.paraAPI_M.paraAPI, &paraAPI->paraAPI_M.paraAPI);
	for (i = 0; i < 16; i++)
		set_nr_bayer_para(&handle->NRBayer.paraAPI_A.paraAPI[i], &paraAPI->paraAPI_A.paraAPI[i]);
	handle->APITrigger.APICHK[APIID_NR_BAYER] = 1;
	return 0;
}

static int pIQ_API20_NR_Bayer_get(IQAPI20_t *handle, IQAPI20_NR_BAYER *paraAPI)
{
	memcpy(paraAPI, &handle->NRBayer, sizeof(IQAPI20_NR_BAYER));
	return 0;
}

static inline void set_nr_despike_para(NR_DeSpike_PARA *to, const NR_DeSpike_PARA *from)
{
	to->u8BlendRatio = LIMIT_MAX(from->u8BlendRatio, 15);
	to->u8NBR_STR = LIMIT_MAX(from->u8NBR_STR, 5);
	to->u8MEAN_STR = LIMIT_MAX(from->u8MEAN_STR, 5);
	to->u8CENCOR_STR = LIMIT_MAX(from->u8CENCOR_STR, 5);
	to->u8MEAN_GAIN = LIMIT_MAX(from->u8MEAN_GAIN, 31);
	to->u16NBR_THR = LIMIT_MAX(from->u16NBR_THR, 255);
	to->u16CENCOR_THR = LIMIT_MAX(from->u16CENCOR_THR, 255);
}

static int pIQ_API20_NR_DeSpike_set(IQAPI20_t *handle, IQAPI20_NR_DeSpike *paraAPI)
{
	int i;

	handle->NRDeSpike.APIen = LIMIT_MAX(paraAPI->APIen, 1);
	handle->NRDeSpike.APImode = LIMIT_MAX(paraAPI->APImode, 1);
	set_nr_despike_para(&handle->NRDeSpike.paraAPI_M.paraAPI, &paraAPI->paraAPI_M.paraAPI);
	for (i = 0; i < 16; i++)
		set_nr_despike_para(&handle->NRDeSpike.paraAPI_A.paraAPI[i], &paraAPI->paraAPI_A.paraAPI[i]);
	handle->APITrigger.APICHK[APIID_NR_DeSpike] = 1;
	return 0;
}

static int pIQ_API20_NR_DeSpike_get(IQAPI20_t *handle, IQAPI20_NR_DeSpike *paraAPI)
{
	memcpy(paraAPI, &handle->NRDeSpike, sizeof(IQAPI20_NR_DeSpike));
	return 0;
}

static inline void set_nr_nlm_para(NR_NLM_PARA *to, const NR_NLM_PARA *from)
{
	to->u8STR = LIMIT_MAX(from->u8STR, 63);
	to->bLUMA_EN = LIMIT_MAX(from->bLUMA_EN, 1);
	to->bLSCREF_EN = LIMIT_MAX(from->bLSCREF_EN, 1);
}

static inline void set_nr_nlm_para2(NR_NLM_PARA2 *to, const NR_NLM_PARA2 *from)
{
	int i;

	to->u8FilterLevel = LIMIT_MAX(from->u8FilterLevel, 5);
	for (i = 0; i < 16; i++)
		to->u8StrengthByY[i] = LIMIT_MAX(from->u8StrengthByY[i], 63);
}

static int pIQ_API20_NR_Luma_set(IQAPI20_t *handle, IQAPI20_NR_NLM *paraAPI)
{
	int i;

	handle->NRNlm.APIen = LIMIT_MAX(paraAPI->APIen, 1);
	handle->NRNlm.APImode = LIMIT_MAX(paraAPI->APImode, 1);
	set_nr_nlm_para(&handle->NRNlm.paraAPI_M.paraAPI, &paraAPI->paraAPI_M.paraAPI);
	set_nr_nlm_para2(&handle->NRNlm.paraAPI_M2.paraAPI, &paraAPI->paraAPI_M2.paraAPI);
	for (i = 0; i < 16; i++)
		set_nr_nlm_para(&handle->NRNlm.paraAPI_A.paraAPI[i], &paraAPI->paraAPI_A.paraAPI[i]);
	for (i = 0; i < 16; i++)
		set_nr_nlm_para2(&handle->NRNlm.paraAPI_A2.paraAPI[i], &paraAPI->paraAPI_A2.paraAPI[i]);
	handle->APITrigger.APICHK[APIID_NR_NLM] = 1;
	return 0;
}

static int pIQ_API20_NR_Luma_get(IQAPI20_t *handle, IQAPI20_NR_NLM *paraAPI)
{
	memcpy(paraAPI, &handle->NRNlm, sizeof(IQAPI20_NR_NLM));
	return 0;
}

static inline void set_nr_3d_para(NR_3D_PARA *to, const NR_3D_PARA *from)
{
	int i;

	to->u8C_SF_STR = from->u8C_SF_STR;
	to->u8C_TF_STR = from->u8C_TF_STR;
	to->u8C_TF_STR_BY_LY = LIMIT_MAX(from->u8C_TF_STR_BY_LY, 15);
	to->u8C_TF_STR_SMOOTH = LIMIT_MAX(from->u8C_TF_STR_SMOOTH, 15);
	to->u8Y_TF_STR = from->u8Y_TF_STR;
	to->u8Y_SF_STR = from->u8Y_SF_STR;
	to->u8Y_TF_STR_BY_LY = LIMIT_MAX(from->u8Y_TF_STR_BY_LY, 15);
	to->u8Y_TF_STR_SMOOTH = LIMIT_MAX(from->u8Y_TF_STR_SMOOTH, 15);
	to->u8Y_SF_ADAP_STR = from->u8Y_SF_ADAP_STR;
	to->u8Y_BLEND_MOTION_TH = LIMIT_MAX(from->u8Y_BLEND_MOTION_TH, 15);
	to->u8Y_BLEND_STILL_TH = LIMIT_MAX(from->u8Y_BLEND_STILL_TH, 15);
	to->u8Y_BLEND_MOTION_WEI = LIMIT_MAX(from->u8Y_BLEND_MOTION_WEI, 31);
	to->u8Y_BLEND_OTHER_WEI = LIMIT_MAX(from->u8Y_BLEND_OTHER_WEI, 31);
	to->u8Y_BLEND_STILL_WEI = LIMIT_MAX(from->u8Y_BLEND_STILL_WEI, 31);
	to->u8Y_PK_MOTION_TH = LIMIT_MAX(from->u8Y_PK_MOTION_TH, 15);
	to->u8Y_PK_STILL_TH = LIMIT_MAX(from->u8Y_PK_STILL_TH, 15);
	to->u8Y_PK_MOTION_WEI = from->u8Y_PK_MOTION_WEI;
	to->u8Y_PK_OTHER_WEI = from->u8Y_PK_OTHER_WEI;
	to->u8Y_PK_STILL_WEI = from->u8Y_PK_STILL_WEI;
	to->u8Y_TF_STR_Adv = from->u8Y_TF_STR_Adv;
	for (i = 0; i < 16; i++)
		to->u8Y_TF_LUT_Adv[i] = from->u8Y_TF_LUT_Adv[i];
	for (i = 0; i < 8; i++)
		to->u8Y_TF_STR_BY_LY_Adv[i] = from->u8Y_TF_STR_BY_LY_Adv[i];
	to->u8C_TF_STR_Adv = from->u8C_TF_STR_Adv;
	for (i = 0; i < 16; i++)
		to->u8C_TF_LUT_Adv[i] = from->u8C_TF_LUT_Adv[i];
	for (i = 0; i < 8; i++)
		to->u8C_TF_STR_BY_LY_Adv[i] = from->u8C_TF_STR_BY_LY_Adv[i];
	for (i = 0; i < 16; i++) {
		to->u8Y_BLEND_LUT_Adv[i] = from->u8Y_BLEND_LUT_Adv[i];
		to->u16Y_PK_LUT_Adv[i] = from->u16Y_PK_LUT_Adv[i];
	}
}

static int pIQ_API20_NR_3D_set(IQAPI20_t *handle, IQAPI20_NR_3D *paraAPI)
{
	int i;

	handle->NR3D.APIen = LIMIT_MAX(paraAPI->APIen, 1);
	handle->NR3D.Advance = LIMIT_MAX(paraAPI->Advance, 1);
	handle->NR3D.APImode = LIMIT_MAX(paraAPI->APImode, 1);
	set_nr_3d_para(&handle->NR3D.paraAPI_M.paraAPI, &paraAPI->paraAPI_M.paraAPI);
	for (i = 0; i < 16; i++)
		set_nr_3d_para(&handle->NR3D.paraAPI_A.paraAPI[i], &paraAPI->paraAPI_A.paraAPI[i]);
	handle->APITrigger.APICHK[APIID_NR_3D] = 1;
	return 0;
}

static int pIQ_API20_NR_3D_get(IQAPI20_t *handle, IQAPI20_NR_3D *paraAPI)
{
	memcpy(paraAPI, &handle->NR3D, sizeof(IQAPI20_NR_3D));
	return 0;
}

static inline void set_ccm_para(CCM_PARA *to, const CCM_PARA *from)
{
	int i;

	to->u16CCTthr = LIMIT_MAX(from->u16CCTthr, 10000);
	for (i = 0; i < 9; i++)
		to->u16Coef[i] = LIMIT_MAX(from->u16Coef[i], 8191);
	for (i = 0; i < 24; i++) {
		to->s16HsvHue[i] = LIMIT_RANGE(from->s16HsvHue[i], -64, 64);
		to->u16HsvSat[i] = LIMIT_MAX(from->u16HsvSat[i], 255);
	}
}

static int pIQ_API20_CCM_set(IQAPI20_t *handle, IQAPI20_CCM *paraAPI)
{
	int i;

	handle->CCM.APIen = LIMIT_MAX(paraAPI->APIen, 1);
	handle->CCM.APImode = LIMIT_MAX(paraAPI->APImode, 1);
	handle->CCM.paraAPI_A.ISO_BPen = LIMIT_MAX(paraAPI->paraAPI_A.ISO_BPen, 1);
	for (i = 0; i < 9; i++)
		handle->CCM.paraAPI_M.u16Coef[i] = LIMIT_MAX(paraAPI->paraAPI_M.u16Coef[i], 8191);
	for (i = 0; i < 24; i++)
		handle->CCM.paraAPI_M.s16HsvHue[i] = LIMIT_RANGE(paraAPI->paraAPI_M.s16HsvHue[i], -64, 64);
	for (i = 0; i < 24; i++)
		handle->CCM.paraAPI_M.u16HsvSat[i] = LIMIT_MAX(paraAPI->paraAPI_M.u16HsvSat[i], 255);
	for (i = 0; i < 16; i++)
		set_ccm_para(&handle->CCM.paraAPI_A.paraAPI[i], &paraAPI->paraAPI_A.paraAPI[i]);
	handle->APITrigger.APICHK[APIID_CCM] = 1;
	handle->APITrigger.APICHK[APIID_HSV] = 1;
	return 0;
}

static int pIQ_API20_CCM_get(IQAPI20_t *handle, IQAPI20_CCM *paraAPI)
{
	memcpy(paraAPI, &handle->CCM, sizeof(IQAPI20_CCM));
	return 0;
}

static inline void set_ccm2_para(CCM2_PARA *to, const CCM2_PARA *from)
{
	int i;

	to->u16CCTthr = LIMIT_MAX(from->u16CCTthr, 10000);
	for (i = 0; i < 9; i++)
		to->u16Coef[i] = LIMIT_MAX(from->u16Coef[i], 8191);
	to->u8CCMSat = LIMIT_MAX(from->u8CCMSat, 100);
}

static int pIQ_API20_CCM2_set(IQAPI20_t *handle, IQAPI20_CCM2 *paraAPI)
{
	int i;

	handle->CCM2.APIen = LIMIT_MAX(paraAPI->APIen, 1);
	handle->CCM2.APImode = LIMIT_MAX(paraAPI->APImode, 1);
	handle->CCM2.paraAPI_A.ISO_BPen = LIMIT_MAX(paraAPI->paraAPI_A.ISO_BPen, 1);
	for (i = 0; i < 9; i++)
		handle->CCM2.paraAPI_M.u16Coef[i] = LIMIT_MAX(paraAPI->paraAPI_M.u16Coef[i], 8191);
	handle->CCM2.paraAPI_M.u8CCMSat = LIMIT_MAX(paraAPI->paraAPI_M.u8CCMSat, 100);
	for (i = 0; i < 16; i++)
		set_ccm2_para(&handle->CCM2.paraAPI_A.paraAPI[i], &paraAPI->paraAPI_A.paraAPI[i]);
	handle->APITrigger.APICHK[APIID_CCM2] = 1;
	return 0;
}

static int pIQ_API20_CCM2_get(IQAPI20_t *handle, IQAPI20_CCM2 *paraAPI)
{
	memcpy(paraAPI, &handle->CCM2, sizeof(IQAPI20_CCM2));
	return 0;
}

static inline void set_sat_para(SAT_PARA *to, const SAT_PARA *from)
{
	int i;

	to->u8SatAllStr = LIMIT_MAX(from->u8SatAllStr, 127);
	to->u8SatByYthr = LIMIT_MAX(from->u8SatByYthr, 4);
	to->u8SatKillByYstr = LIMIT_MAX(from->u8SatKillByYstr, 128);
	to->u8SatBySthr = LIMIT_MAX(from->u8SatBySthr, 4);
	to->u8SatKillBySstr = LIMIT_MAX(from->u8SatKillBySstr, 128);
	for (i = 0; i < 5; i++)
		to->u8SatByY_SFT_Adv[i] = from->u8SatByY_SFT_Adv[i];
	for (i = 0; i < 6; i++)
		to->u8SatByY_LUT_Adv[i] = from->u8SatByY_LUT_Adv[i];
	for (i = 0; i < 5; i++)
		to->u8SatByS_SFT_Adv[i] = from->u8SatByS_SFT_Adv[i];
	for (i = 0; i < 6; i++)
		to->u8SatByS_LUT_Adv[i] = from->u8SatByS_LUT_Adv[i];
}

static int pIQ_API20_SAT_set(IQAPI20_t *handle, IQAPI20_SAT *paraAPI)
{
	int i;

	handle->SAT.APIen = LIMIT_MAX(paraAPI->APIen, 1);
	handle->SAT.Advance = LIMIT_MAX(paraAPI->Advance, 1);
	handle->SAT.APImode = LIMIT_MAX(paraAPI->APImode, 1);
	set_sat_para(&handle->SAT.paraAPI_M.paraAPI, &paraAPI->paraAPI_M.paraAPI);
	for (i = 0; i < 16; i++)
		set_sat_para(&handle->SAT.paraAPI_A.paraAPI[i], &paraAPI->paraAPI_A.paraAPI[i]);
	handle->APITrigger.APICHK[APIID_SAT] = 1;
	handle->APITrigger.APICHK[APIID_HSV] = 1;
	return 0;
}

static int pIQ_API20_SAT_get(IQAPI20_t *handle, IQAPI20_SAT *paraAPI)
{
	memcpy(paraAPI, &handle->SAT, sizeof(IQAPI20_SAT));
	return 0;
}

static inline void set_obc_para(OBC_PARA *to, const OBC_PARA *from)
{
	to->u16ValR = LIMIT_MAX(from->u16ValR, 255);
	to->u16ValGr = LIMIT_MAX(from->u16ValGr, 255);
	to->u16ValGb = LIMIT_MAX(from->u16ValGb, 255);
	to->u16ValB = LIMIT_MAX(from->u16ValB, 255);
}

static int pIQ_API20_OBC_set(IQAPI20_t *handle, IQAPI20_OBC *paraAPI)
{
	int i;

	handle->OBC.APIen = LIMIT_MAX(paraAPI->APIen, 1);
	handle->OBC.APImode = LIMIT_MAX(paraAPI->APImode, 1);
	set_obc_para(&handle->OBC.paraAPI_M.paraAPI, &paraAPI->paraAPI_M.paraAPI);
	for (i = 0; i < 16; i++)
		set_obc_para(&handle->OBC.paraAPI_A.paraAPI[i], &paraAPI->paraAPI_A.paraAPI[i]);
	handle->APITrigger.APICHK[APIID_OBC] = 1;
	return 0;
}

static int pIQ_API20_OBC_get(IQAPI20_t *handle, IQAPI20_OBC *paraAPI)
{
	memcpy(paraAPI, &handle->OBC, sizeof(IQAPI20_OBC));
	return 0;
}

static inline void set_fcolor_para(FCOLOR_PARA *to, const FCOLOR_PARA *from)
{
	to->u8STR = LIMIT_MAX(from->u8STR, 7);
}

static int pIQ_API20_FCOLOR_set(IQAPI20_t *handle, IQAPI20_FCOLOR *paraAPI)
{
	int i;

	handle->FCOLOR.APIen = LIMIT_MAX(paraAPI->APIen, 1);
	handle->FCOLOR.APImode = LIMIT_MAX(paraAPI->APImode, 1);
	set_fcolor_para(&handle->FCOLOR.paraAPI_M.paraAPI, &paraAPI->paraAPI_M.paraAPI);
	for (i = 0; i < 16; i++)
		set_fcolor_para(&handle->FCOLOR.paraAPI_A.paraAPI[i], &paraAPI->paraAPI_A.paraAPI[i]);
	handle->APITrigger.APICHK[APIID_FCOLOR] = 1;
	return 0;
}

static int pIQ_API20_FCOLOR_get(IQAPI20_t *handle, IQAPI20_FCOLOR *paraAPI)
{
	memcpy(paraAPI, &handle->FCOLOR, sizeof(IQAPI20_FCOLOR));
	return 0;
}

static inline void set_fcolor2_para(FCOLOR2_PARA *to, const FCOLOR2_PARA *from)
{
	to->u8STR = from->u8STR;
}

static int pIQ_API20_FCOLOR2_set(IQAPI20_t *handle, IQAPI20_FCOLOR2 *paraAPI)
{
	int i;

	handle->FCOLOR2.APIen = LIMIT_MAX(paraAPI->APIen, 1);
	handle->FCOLOR2.APImode = LIMIT_MAX(paraAPI->APImode, 1);
	set_fcolor2_para(&handle->FCOLOR2.paraAPI_M.paraAPI, &paraAPI->paraAPI_M.paraAPI);
	for (i = 0; i < 16; i++)
		set_fcolor2_para(&handle->FCOLOR2.paraAPI_A.paraAPI[i], &paraAPI->paraAPI_A.paraAPI[i]);
	handle->APITrigger.APICHK[APIID_FCOLOR2] = 1;
	return 0;
}

static int pIQ_API20_FCOLOR2_get(IQAPI20_t *handle, IQAPI20_FCOLOR2 *paraAPI)
{
	memcpy(paraAPI, &handle->FCOLOR2, sizeof(IQAPI20_FCOLOR2));
	return 0;
}

static inline void set_cr_para(CR_PARA *to, const CR_PARA *from)
{
	to->u8STR_L = LIMIT_MAX(from->u8STR_L, 7);
	to->u16THR_L = LIMIT_MAX(from->u16THR_L, 255);
	to->u8STR_H = LIMIT_MAX(from->u8STR_H, 7);
	to->u16THR_H = LIMIT_MAX(from->u16THR_H, 255);
	to->u8STR_V2 = LIMIT_MAX(from->u8STR_V2, 31);
	to->u16THR_V2 = LIMIT_MAX(from->u16THR_V2, 255);
}

static int pIQ_API20_CR_set(IQAPI20_t *handle, IQAPI20_CR *paraAPI)
{
	int i;

	handle->CR.APIen = LIMIT_MAX(paraAPI->APIen, 1);
	handle->CR.APImode = LIMIT_MAX(paraAPI->APImode, 1);
	handle->CR.V2En = LIMIT_MAX(paraAPI->V2En, 1);
	set_cr_para(&handle->CR.paraAPI_M.paraAPI, &paraAPI->paraAPI_M.paraAPI);
	for (i = 0; i < 16; i++)
		set_cr_para(&handle->CR.paraAPI_A.paraAPI[i], &paraAPI->paraAPI_A.paraAPI[i]);
	handle->APITrigger.APICHK[APIID_CR] = 1;
	return 0;
}

static int pIQ_API20_CR_get(IQAPI20_t *handle, IQAPI20_CR *paraAPI)
{
	memcpy(paraAPI, &handle->CR, sizeof(IQAPI20_CR));
	return 0;
}

static inline void set_shp_para(SHP_PARA *to, const SHP_PARA *from)
{
	int i;

	to->EDGE.u16GAIN = LIMIT_MAX(from->EDGE.u16GAIN, 55);
	to->EDGE.u8STR = LIMIT_MAX(from->EDGE.u8STR, 3);
	to->EDGE.u16OVER = LIMIT_MAX(from->EDGE.u16OVER, 255);
	to->EDGE.u16UNDER = LIMIT_MAX(from->EDGE.u16UNDER, 255);
	to->EDGE.u8NOISE_THR = LIMIT_MAX(from->EDGE.u8NOISE_THR, 15);
	to->TEXTURE.u16GAIN = LIMIT_MAX(from->TEXTURE.u16GAIN, 55);
	to->TEXTURE.u8STR = LIMIT_MAX(from->TEXTURE.u8STR, 3);
	to->TEXTURE.u16OVER = LIMIT_MAX(from->TEXTURE.u16OVER, 255);
	to->TEXTURE.u16UNDER = LIMIT_MAX(from->TEXTURE.u16UNDER, 255);
	to->TEXTURE.u8NOISE_THR = LIMIT_MAX(from->TEXTURE.u8NOISE_THR, 15);
	to->u16GAIN = LIMIT_MAX(from->u16GAIN, 63);
	to->u8NOISE_THR = LIMIT_MAX(from->u8NOISE_THR, 15);
	to->u8NOISE_STR = LIMIT_MAX(from->u8NOISE_STR, 3);
	for (i = 0; i < 16; i++)
		to->u8GAIN_LUT[i] = LIMIT_MAX(from->u8GAIN_LUT[i], 63);
	to->bLUMA_EN = LIMIT_MAX(from->bLUMA_EN, 1);
	to->u16LUMA_BYPASS_THR = LIMIT_MAX(from->u16LUMA_BYPASS_THR, 255);
	to->u8Luma_LUT_STR = LIMIT_MAX(from->u8Luma_LUT_STR, 3);
	for (i = 0; i < 8; i++)
		to->u8LUMA_LUT[i] = LIMIT_MAX(from->u8LUMA_LUT[i], 15);
}

static int pIQ_API20_Sharpness_set(IQAPI20_t *handle, IQAPI20_SHP *paraAPI)
{
	int i;

	handle->SHP.APIen = LIMIT_MAX(paraAPI->APIen, 1);
	handle->SHP.APImode = LIMIT_MAX(paraAPI->APImode, 1);
	set_shp_para(&handle->SHP.paraAPI_M.paraAPI, &paraAPI->paraAPI_M.paraAPI);
	for (i = 0; i < 16; i++)
		set_shp_para(&handle->SHP.paraAPI_A.paraAPI[i], &paraAPI->paraAPI_A.paraAPI[i]);
	handle->APITrigger.APICHK[APIID_SHP] = 1;
	return 0;
}

static int pIQ_API20_Sharpness_get(IQAPI20_t *handle, IQAPI20_SHP *paraAPI)
{
	memcpy(paraAPI, &handle->SHP, sizeof(IQAPI20_SHP));
	return 0;
}

static inline void set_shp2_para(SHP2_PARA *to, const SHP2_PARA *from)
{
	int i;

	to->nEdgeCtrl.u8OverShootGain = from->nEdgeCtrl.u8OverShootGain;
	to->nEdgeCtrl.u8UnderShootGain = from->nEdgeCtrl.u8UnderShootGain;
	for (i = 0; i < 6; i++) {
		to->nEdgeCtrl.u8CorLUT[i] = from->nEdgeCtrl.u8CorLUT[i];
		to->nEdgeCtrl.u8SclLUT[i] = from->nEdgeCtrl.u8SclLUT[i];
	}
	to->nTextureCtrl.u8OverShootGain = from->nTextureCtrl.u8OverShootGain;
	to->nTextureCtrl.u8UnderShootGain = from->nTextureCtrl.u8UnderShootGain;
	for (i = 0; i < 6; i++) {
		to->nTextureCtrl.u8CorLUT[i] = from->nTextureCtrl.u8CorLUT[i];
		to->nTextureCtrl.u8SclLUT[i] = from->nTextureCtrl.u8SclLUT[i];
	}
	for (i = 0; i < 6; i++)
		to->u8EdgeKillLUT[i] = from->u8EdgeKillLUT[i];
	to->u8CornerReduce = LIMIT_MAX(from->u8CornerReduce, 32);
	to->bDirEn = LIMIT_MAX(from->bDirEn, 255);
	to->u16SharpnessUD = LIMIT_MAX(from->u16SharpnessUD, 1023);
	to->u16SharpnessD = LIMIT_MAX(from->u16SharpnessD, 1023);
}

static int pIQ_API20_Sharpness2_set(IQAPI20_t *handle, IQAPI20_SHP2 *paraAPI)
{
	int i;

	handle->SHP2.APIen = LIMIT_MAX(paraAPI->APIen, 1);
	handle->SHP2.APImode = LIMIT_MAX(paraAPI->APImode, 1);
	set_shp2_para(&handle->SHP2.paraAPI_M.paraAPI, &paraAPI->paraAPI_M.paraAPI);
	for (i = 0; i < 16; i++)
		set_shp2_para(&handle->SHP2.paraAPI_A.paraAPI[i], &paraAPI->paraAPI_A.paraAPI[i]);
	handle->APITrigger.APICHK[APIID_SHP2] = 1;
	return 0;
}

static int pIQ_API20_Sharpness2_get(IQAPI20_t *handle, IQAPI20_SHP2 *paraAPI)
{
	memcpy(paraAPI, &handle->SHP2, sizeof(IQAPI20_SHP2));
	return 0;
}

static inline void set_lev_para(LEV_PARA *to, const LEV_PARA *from)
{
	to->u32level = LIMIT_MAX(from->u32level, 100);
}

static int pIQ_API20_Brightness_set(IQAPI20_t *handle, IQAPI20_BRI *paraAPI)
{
	int i;

	handle->BRI.APIen = LIMIT_MAX(paraAPI->APIen, 1);
	handle->BRI.APImode = LIMIT_MAX(paraAPI->APImode, 1);
	set_lev_para(&handle->BRI.paraAPI_M.paraAPI, &paraAPI->paraAPI_M.paraAPI);
	for (i = 0; i < 16; i++)
		set_lev_para(&handle->BRI.paraAPI_A.paraAPI[i], &paraAPI->paraAPI_A.paraAPI[i]);
	handle->APITrigger.APICHK[APIID_BRI] = 1;
	return 0;
}

static int pIQ_API20_Brightness_get(IQAPI20_t *handle, IQAPI20_BRI *paraAPI)
{
	memcpy(paraAPI, &handle->BRI, sizeof(IQAPI20_BRI));
	return 0;
}

static int pIQ_API20_Lightness_set(IQAPI20_t *handle, IQAPI20_LIG *paraAPI)
{
	int i;

	handle->LIG.APIen = LIMIT_MAX(paraAPI->APIen, 1);
	handle->LIG.APImode = LIMIT_MAX(paraAPI->APImode, 1);
	set_lev_para(&handle->LIG.paraAPI_M.paraAPI, &paraAPI->paraAPI_M.paraAPI);
	for (i = 0; i < 16; i++)
		set_lev_para(&handle->LIG.paraAPI_A.paraAPI[i], &paraAPI->paraAPI_A.paraAPI[i]);
	handle->APITrigger.APICHK[APIID_LIG] = 1;
	return 0;
}

static int pIQ_API20_Lightness_get(IQAPI20_t *handle, IQAPI20_LIG *paraAPI)
{
	memcpy(paraAPI, &handle->LIG, sizeof(IQAPI20_LIG));
	return 0;
}

static int pIQ_API20_Contrast_set(IQAPI20_t *handle, IQAPI20_CST *paraAPI)
{
	int i;

	handle->CST.APIen = LIMIT_MAX(paraAPI->APIen, 1);
	handle->CST.APImode = LIMIT_MAX(paraAPI->APImode, 1);
	set_lev_para(&handle->CST.paraAPI_M.paraAPI, &paraAPI->paraAPI_M.paraAPI);
	for (i = 0; i < 16; i++)
		set_lev_para(&handle->CST.paraAPI_A.paraAPI[i], &paraAPI->paraAPI_A.paraAPI[i]);
	handle->APITrigger.APICHK[APIID_CST] = 1;
	return 0;
}

static int pIQ_API20_Contrast_get(IQAPI20_t *handle, IQAPI20_CST *paraAPI)
{
	memcpy(paraAPI, &handle->CST, sizeof(IQAPI20_CST));
	return 0;
}

static inline void set_gma_para(GMA_PARA *to, const GMA_PARA *from)
{
	int i;

	for (i = 0; i < 256; i++) {
		to->u16LUTR[i] = LIMIT_MAX(from->u16LUTR[i], 1023);
		to->u16LUTG[i] = LIMIT_MAX(from->u16LUTG[i], 1023);
		to->u16LUTB[i] = LIMIT_MAX(from->u16LUTB[i], 1023);
	}
}

static int pIQ_API20_Gamma_set(IQAPI20_t *handle, IQAPI20_GMA *paraAPI)
{
	int i;

	handle->GMA.APIen = LIMIT_MAX(paraAPI->APIen, 1);
	handle->GMA.APImode = LIMIT_MAX(paraAPI->APImode, 1);
	set_gma_para(&handle->GMA.paraAPI_M.paraAPI, &paraAPI->paraAPI_M.paraAPI);
	for (i = 0; i < 16; i++)
		set_gma_para(&handle->GMA.paraAPI_A.paraAPI[i], &paraAPI->paraAPI_A.paraAPI[i]);
	handle->APITrigger.APICHK[APIID_GMA] = 1;
	return 0;
}

static int pIQ_API20_Gamma_get(IQAPI20_t *handle, IQAPI20_GMA *paraAPI)
{
	memcpy(paraAPI, &handle->GMA, sizeof(IQAPI20_GMA));
	return 0;
}

static inline void set_yuvgma_para(YUVGMA_PARA *to, const YUVGMA_PARA *from)
{
	int i;

	for (i = 0; i < 256; i++)
		to->u16LUTY[i] = LIMIT_MAX(from->u16LUTY[i], 1023);
	for (i = 0; i < 128; i++) {
		to->u16LUTU[i] = LIMIT_MAX(from->u16LUTU[i], 511);
		to->u16LUTV[i] = LIMIT_MAX(from->u16LUTV[i], 511);
	}
}

static int pIQ_API20_YUVGamma_set(IQAPI20_t *handle, IQAPI20_YUVGMA *paraAPI)
{
	int i;

	handle->YUVGMA.APIen = LIMIT_MAX(paraAPI->APIen, 1);
	handle->YUVGMA.APImode = LIMIT_MAX(paraAPI->APImode, 1);
	set_yuvgma_para(&handle->YUVGMA.paraAPI_M.paraAPI, &paraAPI->paraAPI_M.paraAPI);
	for (i = 0; i < 16; i++)
		set_yuvgma_para(&handle->YUVGMA.paraAPI_A.paraAPI[i], &paraAPI->paraAPI_A.paraAPI[i]);
	handle->APITrigger.APICHK[APIID_YUVGMA] = 1;
	return 0;
}

static int pIQ_API20_YUVGamma_get(IQAPI20_t *handle, IQAPI20_YUVGMA *paraAPI)
{
	memcpy(paraAPI, &handle->YUVGMA, sizeof(IQAPI20_YUVGMA));
	return 0;
}

static inline void set_ctg_para(CTG_PARA *to, const CTG_PARA *from)
{
	to->bEn = LIMIT_MAX(from->bEn, 1);
}

static int pIQ_API20_ColorToGray_set(IQAPI20_t *handle, IQAPI20_CTG *paraAPI)
{
	int i;

	handle->CTG.APIen = LIMIT_MAX(paraAPI->APIen, 1);
	handle->CTG.WBCtrlen = LIMIT_MAX(paraAPI->WBCtrlen, 1);
	handle->CTG.APImode = LIMIT_MAX(paraAPI->APImode, 1);
	set_ctg_para(&handle->CTG.paraAPI_M.paraAPI, &paraAPI->paraAPI_M.paraAPI);
	for (i = 0; i < 16; i++)
		set_ctg_para(&handle->CTG.paraAPI_A.paraAPI[i], &paraAPI->paraAPI_A.paraAPI[i]);
	handle->APITrigger.APICHK[APIID_CTG] = 1;
	return 0;
}

static int pIQ_API20_ColorToGray_get(IQAPI20_t *handle, IQAPI20_CTG *paraAPI)
{
	memcpy(paraAPI, &handle->CTG, sizeof(IQAPI20_CTG));
	return 0;
}

static inline void set_csa_para(CSA_PARA *to, const CSA_PARA *from)
{
	int i;

	to->CSAmode = LIMIT_MAX(from->CSAmode, 5);
	to->u32GainLuma = LIMIT_MAX(from->u32GainLuma, 63);
	to->u32GainHue = LIMIT_MAX(from->u32GainHue, 127);
	to->u32GainSat = LIMIT_MAX(from->u32GainSat, 31);
	for (i = 0; i < 16; i++) {
		to->u32LumaLut[i] = LIMIT_MAX(from->u32LumaLut[i], 63);
		to->u32HueLut[i] = LIMIT_MAX(from->u32HueLut[i], 127);
		to->u32SatLut[i] = LIMIT_MAX(from->u32SatLut[i], 31);
	}
}

static int pIQ_API20_ColorStyleAdjust_set(IQAPI20_t *handle, IQAPI20_CSA *paraAPI)
{
	int i;

	handle->CSA.APIen = LIMIT_MAX(paraAPI->APIen, 1);
	handle->CSA.APImode = LIMIT_MAX(paraAPI->APImode, 1);
	set_csa_para(&handle->CSA.paraAPI_M.paraAPI, &paraAPI->paraAPI_M.paraAPI);
	for (i = 0; i < 16; i++)
		set_csa_para(&handle->CSA.paraAPI_A.paraAPI[i], &paraAPI->paraAPI_A.paraAPI[i]);
	handle->APITrigger.APICHK[APIID_CSA] = 1;
	return 0;
}

static int pIQ_API20_ColorStyleAdjust_get(IQAPI20_t *handle, IQAPI20_CSA *paraAPI)
{
	memcpy(paraAPI, &handle->CSA, sizeof(IQAPI20_CSA));
	return 0;
}

static inline void set_dpc_para(DPC_PARA *to, const DPC_PARA *from)
{
	to->u8HotPixEn = LIMIT_MAX(from->u8HotPixEn, 1);
	to->u16HotPixCompSlpoe = LIMIT_MAX(from->u16HotPixCompSlpoe, 255);
	to->u8DarkPixEn = LIMIT_MAX(from->u8DarkPixEn, 1);
	to->u16DakrPixCompSlpoe = LIMIT_MAX(from->u16DakrPixCompSlpoe, 255);
	to->u16DPCTH = LIMIT_MAX(from->u16DPCTH, 255);
}

static int pIQ_API20_DPC_set(IQAPI20_t *handle, IQAPI20_DPC *paraAPI)
{
	int i;

	handle->DPC.APIen = LIMIT_MAX(paraAPI->APIen, 1);
	handle->DPC.APImode = LIMIT_MAX(paraAPI->APImode, 1);
	set_dpc_para(&handle->DPC.paraAPI_M.paraAPI, &paraAPI->paraAPI_M.paraAPI);
	for (i = 0; i < 16; i++)
		set_dpc_para(&handle->DPC.paraAPI_A.paraAPI[i], &paraAPI->paraAPI_A.paraAPI[i]);
	handle->APITrigger.APICHK[APIID_DPC] = 1;
	return 0;
}

static int pIQ_API20_DPC_get(IQAPI20_t *handle, IQAPI20_DPC *paraAPI)
{
	memcpy(paraAPI, &handle->DPC, sizeof(IQAPI20_DPC));
	return 0;
}

static inline void set_hsv_para(HSV_PARA *to, const HSV_PARA *from)
{
	int i;

	for (i = 0; i < 24; i++) {
		to->Hue[i] = LIMIT_RANGE(from->Hue[i], -64, 64);
		to->Sat[i] = LIMIT_MAX(from->Sat[i], 255);
	}
}

static int pIQ_API20_HSV_set(IQAPI20_t *handle, IQAPI20_HSV *paraAPI)
{
	int i;

	handle->HSV.APIen = LIMIT_MAX(paraAPI->APIen, 1);
	handle->HSV.APImode = LIMIT_MAX(paraAPI->APImode, 1);
	set_hsv_para(&handle->HSV.paraAPI_M.paraAPI, &paraAPI->paraAPI_M.paraAPI);
	for (i = 0; i < 16; i++)
		set_hsv_para(&handle->HSV.paraAPI_A.paraAPI[i], &paraAPI->paraAPI_A.paraAPI[i]);
	handle->APITrigger.APICHK[APIID_HSV] = 1;
	return 0;
}

static int pIQ_API20_HSV_get(IQAPI20_t *handle, IQAPI20_HSV *paraAPI)
{
	memcpy(paraAPI, &handle->HSV, sizeof(IQAPI20_HSV));
	return 0;
}

static inline void set_hsv2_para(HSV2_PARA *to, const HSV2_PARA *from)
{
	int i;

	for (i = 0; i < 24; i++) {
		to->Hue[i] = LIMIT_RANGE(from->Hue[i], -64, 64);
		to->Sat[i] = LIMIT_MAX(from->Sat[i], 255);
		to->Hue_byISO[i] = LIMIT_RANGE(from->Hue_byISO[i], -64, 64);
		to->Sat_byISO[i] = LIMIT_MAX(from->Sat_byISO[i], 255);
	}
	to->GlobalSat = from->GlobalSat;
}

static inline void set_hsv2_unitccm(HSV2_UnitCCM *to, const HSV2_UnitCCM *from)
{
	int i;

	for (i = 0; i < 24; i++) {
		to->Hue[i] = LIMIT_RANGE(from->Hue[i], -64, 64);
		to->Sat[i] = LIMIT_MAX(from->Sat[i], 255);
	}
}

static int pIQ_API20_HSV2_set(IQAPI20_t *handle, IQAPI20_HSV2 *paraAPI)
{
	int i;

	handle->HSV2.APIen = LIMIT_MAX(paraAPI->APIen, 1);
	handle->HSV2.APImode = LIMIT_MAX(paraAPI->APImode, 1);
	set_hsv2_para(&handle->HSV2.paraAPI_M.paraAPI, &paraAPI->paraAPI_M.paraAPI);
	set_hsv2_unitccm(&handle->HSV2.M_UnitCCM, &paraAPI->M_UnitCCM);
	for (i = 0; i < 16; i++)
		set_hsv2_para(&handle->HSV2.paraAPI_A.paraAPI[i], &paraAPI->paraAPI_A.paraAPI[i]);
	for (i = 0; i < 16; i++)
		set_hsv2_unitccm(&handle->HSV2.A_UnitCCM[i], &paraAPI->A_UnitCCM[i]);
	handle->APITrigger.APICHK[APIID_HSV2] = 1;
	return 0;
}

static int pIQ_API20_HSV2_get(IQAPI20_t *handle, IQAPI20_HSV2 *paraAPI)
{
	memcpy(paraAPI, &handle->HSV2, sizeof(IQAPI20_HSV2));
	return 0;
}

static inline void set_wdr_para(WDR_PARA *to, const WDR_PARA *from)
{
	to->u8DarkGainLmtY = from->u8DarkGainLmtY;
	to->u8DarkGainLmtC = from->u8DarkGainLmtC;
	to->u8BrightGainLmtY = from->u8BrightGainLmtY;
	to->u8BrightGainLmtC = from->u8BrightGainLmtC;
	to->u8GlobalGainLmtY = from->u8GlobalGainLmtY;
	to->u16Strength = LIMIT_MAX(from->u16Strength, 256);
}

static int pIQ_API20_WDR_set(IQAPI20_t *handle, IQAPI20_WDR *paraAPI)
{
	int i;

	handle->WDR_LOC.APIen = LIMIT_MAX(paraAPI->APIen, 1);
	handle->WDR_LOC.APImode = LIMIT_MAX(paraAPI->APImode, 1);
	set_wdr_para(&handle->WDR_LOC.paraAPI_M.paraAPI, &paraAPI->paraAPI_M.paraAPI);
	for (i = 0; i < 16; i++)
		set_wdr_para(&handle->WDR_LOC.paraAPI_A.paraAPI[i], &paraAPI->paraAPI_A.paraAPI[i]);
	handle->APITrigger.APICHK[APIID_WDR_LOC] = 1;
	return 0;
}

static int pIQ_API20_WDR_get(IQAPI20_t *handle, IQAPI20_WDR *paraAPI)
{
	memcpy(paraAPI, &handle->WDR_LOC, sizeof(IQAPI20_WDR));
	return 0;
}

static inline void set_rgbir_para(RGBIR_PARA *to, const RGBIR_PARA *from)
{
	int i;

	to->u8IrPosType = LIMIT_MAX(from->u8IrPosType, 7);
	to->bRemovelEn = LIMIT_MAX(from->bRemovelEn, 1);
	for (i = 0; i < 6; i++) {
		to->Ratio_R[i] = LIMIT_MAX(from->Ratio_R[i], 4096);
		to->Ratio_G[i] = LIMIT_MAX(from->Ratio_G[i], 4096);
		to->Ratio_B[i] = LIMIT_MAX(from->Ratio_B[i], 4096);
	}
}

static int pIQ_API20_RGBIR_set(IQAPI20_t *handle, IQAPI20_RGBIR *paraAPI)
{
	int i;

	handle->RGBIR.APIen = LIMIT_MAX(paraAPI->APIen, 1);
	handle->RGBIR.APImode = LIMIT_MAX(paraAPI->APImode, 1);
	set_rgbir_para(&handle->RGBIR.paraAPI_M.paraAPI, &paraAPI->paraAPI_M.paraAPI);
	for (i = 0; i < 16; i++)
		set_rgbir_para(&handle->RGBIR.paraAPI_A.paraAPI[i], &paraAPI->paraAPI_A.paraAPI[i]);
	handle->APITrigger.APICHK[APIID_RGBIR] = 1;
	return 0;
}

static int pIQ_API20_RGBIR_get(IQAPI20_t *handle, IQAPI20_RGBIR *paraAPI)
{
	memcpy(paraAPI, &handle->RGBIR, sizeof(IQAPI20_RGBIR));
	return 0;
}

static inline void set_fpn_para(FPN_PARA *to, const FPN_PARA *from)
{
	to->u16Start_X = LIMIT_MAX(from->u16Start_X, 4095);
	to->u16Start_Y = LIMIT_MAX(from->u16Start_Y, 4095);
	to->u16Width = LIMIT_MAX(from->u16Width, 4095);
	to->u8Height = limit_power(from->u8Height);
	to->u16Pre_Offset = LIMIT_MAX(from->u16Pre_Offset, 32767);
	to->u8Pre_Offset_Sign = LIMIT_MAX(from->u8Pre_Offset_Sign, 1);
	to->u16Diff_TH = from->u16Diff_TH;
	to->u16Cmp_Ratio = LIMIT_MAX(from->u16Cmp_Ratio, 4095);
	to->u8Frame_Num = limit_power(from->u8Frame_Num);
	to->u8SW_Offset_En = LIMIT_MAX(from->u8SW_Offset_En, 1);
	to->u16SW_Cmp_Ratio = LIMIT_MAX(from->u16SW_Cmp_Ratio, 4095);
}

static int pIQ_API20_FPN_set(IQAPI20_t *handle, IQAPI20_FPN *paraAPI)
{
	int i;

	handle->FPN.APIen = LIMIT_MAX(paraAPI->APIen, 1);
	handle->FPN.APImode = LIMIT_MAX(paraAPI->APImode, 1);
	set_fpn_para(&handle->FPN.paraAPI_M.paraAPI, &paraAPI->paraAPI_M.paraAPI);
	for (i = 0; i < 16; i++)
		set_fpn_para(&handle->FPN.paraAPI_A.paraAPI[i], &paraAPI->paraAPI_A.paraAPI[i]);
	handle->APITrigger.APICHK[APIID_FPN] = 1;
	return 0;
}

static int pIQ_API20_FPN_get(IQAPI20_t *handle, IQAPI20_FPN *paraAPI)
{
	memcpy(paraAPI, &handle->FPN, sizeof(IQAPI20_FPN));
	return 0;
}

static inline void set_bdnr_para(BDNR_PARA *to, const BDNR_PARA *from)
{
	int i;

	to->u8DNR_Gain = LIMIT_MAX(from->u8DNR_Gain, 23);
	for (i = 0; i < 16; i++)
		to->u8DNR_TBL_Y[i] = LIMIT_MAX(from->u8DNR_TBL_Y[i], 15);
	for (i = 0; i < 8; i++)
		to->u8DNR_TBL_Luma[i] = LIMIT_MAX(from->u8DNR_TBL_Luma[i], 15);
}

static int pIQ_API20_BDNR_set(IQAPI20_t *handle, IQAPI20_BDNR *paraAPI)
{
	int i;

	handle->BDNR.APIen = LIMIT_MAX(paraAPI->APIen, 1);
	handle->BDNR.APImode = LIMIT_MAX(paraAPI->APImode, 1);
	set_bdnr_para(&handle->BDNR.paraAPI_M.paraAPI, &paraAPI->paraAPI_M.paraAPI);
	for (i = 0; i < 16; i++)
		set_bdnr_para(&handle->BDNR.paraAPI_A.paraAPI[i], &paraAPI->paraAPI_A.paraAPI[i]);
	handle->APITrigger.APICHK[APIID_BDNR] = 1;
	return 0;
}

static int pIQ_API20_BDNR_get(IQAPI20_t *handle, IQAPI20_BDNR *paraAPI)
{
	memcpy(paraAPI, &handle->BDNR, sizeof(IQAPI20_BDNR));
	return 0;
}

static inline void set_hdr16to12_para(HDR16to12_PARA *to, const HDR16to12_PARA *from)
{
	to->u16R_OFST = from->u16R_OFST;
	to->u16G_OFST = from->u16G_OFST;
	to->u16B_OFST = from->u16B_OFST;
	to->u16STR = LIMIT_MAX(from->u16STR, 100);
}

static int pIQ_API20_HDR16to12_set(IQAPI20_t *handle, IQAPI20_HDR16to12 *paraAPI)
{
	int i;

	handle->HDR16to12.APIen = LIMIT_MAX(paraAPI->APIen, 1);
	handle->HDR16to12.APImode = LIMIT_MAX(paraAPI->APImode, 1);
	set_hdr16to12_para(&handle->HDR16to12.paraAPI_M.paraAPI, &paraAPI->paraAPI_M.paraAPI);
	for (i = 0; i < 16; i++)
		set_hdr16to12_para(&handle->HDR16to12.paraAPI_A.paraAPI[i], &paraAPI->paraAPI_A.paraAPI[i]);
	handle->APITrigger.APICHK[APIID_HDR16to12] = 1;
	return 0;
}

static int pIQ_API20_HDR16to12_get(IQAPI20_t *handle, IQAPI20_HDR16to12 *paraAPI)
{
	memcpy(paraAPI, &handle->HDR16to12, sizeof(IQAPI20_HDR16to12));
	return 0;
}

static inline void set_colortrans_para(COLORTRANS_PARA *to, const COLORTRANS_PARA *from)
{
	int i;

	to->u16Y_OFST = LIMIT_MAX(from->u16Y_OFST, 2047);
	to->u16U_OFST = LIMIT_MAX(from->u16U_OFST, 2047);
	to->u16V_OFST = LIMIT_MAX(from->u16V_OFST, 2047);
	for (i = 0; i < 9; i++)
		to->u16Matrix[i] = from->u16Matrix[i];
}

static int pIQ_API20_COLORTRANS_set(IQAPI20_t *handle, IQAPI20_COLORTRANS *paraAPI)
{
	handle->COLORTRANS.APIen = LIMIT_MAX(paraAPI->APIen, 1);
	set_colortrans_para(&handle->COLORTRANS.paraAPI_M.paraAPI, &paraAPI->paraAPI_M.paraAPI);
	handle->APITrigger.APICHK[APIID_COLORTRANS] = 1;
	return 0;
}

static int pIQ_API20_COLORTRANS_get(IQAPI20_t *handle, IQAPI20_COLORTRANS *paraAPI)
{
	memcpy(paraAPI, &handle->COLORTRANS, sizeof(IQAPI20_COLORTRANS));
	return 0;
}

static int pIQ_API20_SETBypassMode(IQAPI20_t *handle, IQAPI20_ENUM APIID, IQAPI_BypassMode mode)
{
	handle->APITrigger.APICHK[APIID] = 1;
	handle->BYPASS.BypassCHK[APIID] = mode;
	return 0;
}

static int pIQ_API20_GETBypassMode(IQAPI20_t *handle, IQAPI20_ENUM APIID, IQAPI_BypassMode *bMode)
{
	*bMode = handle->BYPASS.BypassCHK[APIID];
	return 0;
}

void IQAPI20_iq_init(IQAPI20_t *handle)
{
	handle->pIQ_API20_SETNR_Bayer = pIQ_API20_NR_Bayer_set;
	handle->pIQ_API20_GETNR_Bayer = pIQ_API20_NR_Bayer_get;
	handle->pIQ_API20_SETNR_DeSpike = pIQ_API20_NR_DeSpike_set;
	handle->pIQ_API20_GETNR_DeSpike = pIQ_API20_NR_DeSpike_get;
	handle->pIQ_API20_SETNR_Luma = pIQ_API20_NR_Luma_set;
	handle->pIQ_API20_GETNR_Luma = pIQ_API20_NR_Luma_get;
	handle->pIQ_API20_SETNR_3D = pIQ_API20_NR_3D_set;
	handle->pIQ_API20_GETNR_3D = pIQ_API20_NR_3D_get;
	handle->pIQ_API20_SETCCM = pIQ_API20_CCM_set;
	handle->pIQ_API20_GETCCM = pIQ_API20_CCM_get;
	handle->pIQ_API20_SETCCM2 = pIQ_API20_CCM2_set;
	handle->pIQ_API20_GETCCM2 = pIQ_API20_CCM2_get;
	handle->pIQ_API20_SETSAT = pIQ_API20_SAT_set;
	handle->pIQ_API20_GETSAT = pIQ_API20_SAT_get;
	handle->pIQ_API20_SETOBC = pIQ_API20_OBC_set;
	handle->pIQ_API20_GETOBC = pIQ_API20_OBC_get;
	handle->pIQ_API20_SETFCOLOR = pIQ_API20_FCOLOR_set;
	handle->pIQ_API20_GETFCOLOR = pIQ_API20_FCOLOR_get;
	handle->pIQ_API20_SETFCOLOR2 = pIQ_API20_FCOLOR2_set;
	handle->pIQ_API20_GETFCOLOR2 = pIQ_API20_FCOLOR2_get;
	handle->pIQ_API20_SETCR = pIQ_API20_CR_set;
	handle->pIQ_API20_GETCR = pIQ_API20_CR_get;
	handle->pIQ_API20_SETSharpness = pIQ_API20_Sharpness_set;
	handle->pIQ_API20_GETSharpness = pIQ_API20_Sharpness_get;
	handle->pIQ_API20_SETSharpness2 = pIQ_API20_Sharpness2_set;
	handle->pIQ_API20_GETSharpness2 = pIQ_API20_Sharpness2_get;
	handle->pIQ_API20_SETBrightness = pIQ_API20_Brightness_set;
	handle->pIQ_API20_GETBrightness = pIQ_API20_Brightness_get;
	handle->pIQ_API20_SETLightness = pIQ_API20_Lightness_set;
	handle->pIQ_API20_GETLightness = pIQ_API20_Lightness_get;
	handle->pIQ_API20_SETContrast = pIQ_API20_Contrast_set;
	handle->pIQ_API20_GETContrast = pIQ_API20_Contrast_get;
	handle->pIQ_API20_SETGamma = pIQ_API20_Gamma_set;
	handle->pIQ_API20_GETGamma = pIQ_API20_Gamma_get;
	handle->pIQ_API20_SETYUVGamma = pIQ_API20_YUVGamma_set;
	handle->pIQ_API20_GETYUVGamma = pIQ_API20_YUVGamma_get;
	handle->pIQ_API20_SETColorToGray = pIQ_API20_ColorToGray_set;
	handle->pIQ_API20_GETColorToGray = pIQ_API20_ColorToGray_get;
	handle->pIQ_API20_SETColorStyleAdjust = pIQ_API20_ColorStyleAdjust_set;
	handle->pIQ_API20_GETColorStyleAdjust = pIQ_API20_ColorStyleAdjust_get;
	handle->pIQ_API20_SETDPC = pIQ_API20_DPC_set;
	handle->pIQ_API20_GETDPC = pIQ_API20_DPC_get;
	handle->pIQ_API20_SETHSV = pIQ_API20_HSV_set;
	handle->pIQ_API20_GETHSV = pIQ_API20_HSV_get;
	handle->pIQ_API20_SETHSV2 = pIQ_API20_HSV2_set;
	handle->pIQ_API20_GETHSV2 = pIQ_API20_HSV2_get;
	handle->pIQ_API20_SETWDR = pIQ_API20_WDR_set;
	handle->pIQ_API20_GETWDR = pIQ_API20_WDR_get;
	handle->pIQ_API20_SETRGBIR = pIQ_API20_RGBIR_set;
	handle->pIQ_API20_GETRGBIR = pIQ_API20_RGBIR_get;
	handle->pIQ_API20_SETFPN = pIQ_API20_FPN_set;
	handle->pIQ_API20_GETFPN = pIQ_API20_FPN_get;
	handle->pIQ_API20_SETBDNR = pIQ_API20_BDNR_set;
	handle->pIQ_API20_GETBDNR = pIQ_API20_BDNR_get;
	handle->pIQ_API20_SETHDR16to12 = pIQ_API20_HDR16to12_set;
	handle->pIQ_API20_GETHDR16to12 = pIQ_API20_HDR16to12_get;
	handle->pIQ_API20_SETCOLORTRANS = pIQ_API20_COLORTRANS_set;
	handle->pIQ_API20_GETCOLORTRANS = pIQ_API20_COLORTRANS_get;
	handle->pIQ_API20_SETBypassMode = pIQ_API20_SETBypassMode;
	handle->pIQ_API20_GETBypassMode = pIQ_API20_GETBypassMode;
}

void IQAPI20_iq_buf_init(IQAPI20_t *handle)
{
	memset(&handle->NRBayer, 0, sizeof(handle->NRBayer));
	memset(&handle->NRDeSpike, 0, sizeof(handle->NRDeSpike));
	memset(&handle->NRNlm, 0, sizeof(handle->NRNlm));
	memset(&handle->NR3D, 0, sizeof(handle->NR3D));
	memset(&handle->CCM, 0, sizeof(handle->CCM));
	memset(&handle->SAT, 0, sizeof(handle->SAT));
	memset(&handle->OBC, 0, sizeof(handle->OBC));
	memset(&handle->FCOLOR, 0, sizeof(handle->FCOLOR));
	memset(&handle->FCOLOR2, 0, sizeof(handle->FCOLOR2));
	memset(&handle->CR, 0, sizeof(handle->CR));
	memset(&handle->SHP, 0, sizeof(handle->SHP));
	memset(&handle->SHP2, 0, sizeof(handle->SHP2));
	memset(&handle->BRI, 0, sizeof(handle->BRI));
	memset(&handle->LIG, 0, sizeof(handle->LIG));
	memset(&handle->CST, 0, sizeof(handle->CST));
	memset(&handle->GMA, 0, sizeof(handle->GMA));
	memset(&handle->YUVGMA, 0, sizeof(handle->YUVGMA));
	memset(&handle->CTG, 0, sizeof(handle->CTG));
	memset(&handle->CSA, 0, sizeof(handle->CSA));
	memset(&handle->DPC, 0, sizeof(handle->DPC));
	memset(&handle->HSV, 0, sizeof(handle->HSV));
	memset(&handle->WDR_LOC, 0, sizeof(handle->WDR_LOC));
	memset(&handle->RGBIR, 0, sizeof(handle->RGBIR));
	memset(&handle->FPN, 0, sizeof(handle->FPN));
	memset(&handle->BDNR, 0, sizeof(handle->BDNR));
	memset(&handle->HDR16to12, 0, sizeof(handle->HDR16to12));
	memset(&handle->COLORTRANS, 0, sizeof(handle->COLORTRANS));
}
