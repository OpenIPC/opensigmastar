#include <math.h>
#include <unistd.h>
#include "camera_priv.h"
#include "iniparser.h"
#include "isp_file_mgr.h"

/*
 * MS_CAM20_*: the picture settings, one value for manual mode and one per
 * ISO step for automatic mode. The structures of libcamera.h are copied to
 * and from the ones of libISP (iq_apiset.h).
 */

#define COPY(d, s) do { \
		_Static_assert(sizeof(d) == sizeof(s), "table size"); \
		memcpy(d, s, sizeof(d)); \
	} while (0)

#define TO_IQ(p, u, conv) do { \
		int i; \
		(p)->APIen = (u)->bEnable; \
		(p)->APImode = (API_MODE)(u)->enOpType; \
		conv(&(p)->paraAPI_M.paraAPI, &(u)->stManual.paraAPI); \
		for (i = 0; i < CAM20_AUTO_NUM; i++) \
			conv(&(p)->paraAPI_A.paraAPI[i], &(u)->stAuto.paraAPI[i]); \
	} while (0)

#define FROM_IQ(u, p, conv) do { \
		int i; \
		(u)->bEnable = (MS_CAM_BOOL)(p)->APIen; \
		(u)->enOpType = (MS_CAM20_OP_TYPE_E)(p)->APImode; \
		conv(&(u)->stManual.paraAPI, &(p)->paraAPI_M.paraAPI); \
		for (i = 0; i < CAM20_AUTO_NUM; i++) \
			conv(&(u)->stAuto.paraAPI[i], &(p)->paraAPI_A.paraAPI[i]); \
	} while (0)

#define IQ_OK() HANDLE_OK(strCameraInfo.pIqHandle, "IQ")
#define IQ_CALL(func, ...) \
	strCameraInfo.pIqHandle->IQAPI20.pIQ_API20_##func(&strCameraInfo.pIqHandle->IQAPI20, ##__VA_ARGS__)

static bool customer_awb(void)
{
	char path[128];
	dictionary *cfg;
	bool on;

	filemgr_get_file_path_name(&g_file_mgr, FILE_ID_MODULE, path);
	cfg = iniparser_load(path);
	on = (bool)iniparser_getint(cfg, "GLOBAL:CUSTOMER_AWB", 0);
	iniparser_freedict(cfg);
	return on;
}

static void restore_white_balance(void)
{
	MS_CAM_ISP_WB_ATTR_S sWBAttr;

	MS_CAM_ISP_GetWBAttr(&sWBAttr);
	MS_CAM_ISP_SetWBAttr(&sWBAttr);
	usleep(500000);
}

static inline void ctg_to_iq(CTG_PARA *d, const MS_CAM20_COLORTOGRAY_ATTR_S *s)
{
	d->bEn = (bool)s->nEn;
}

static inline void ctg_from_iq(MS_CAM20_COLORTOGRAY_ATTR_S *d, const CTG_PARA *s)
{
	d->nEn = (MS_CAM_BOOL)s->bEn;
}

/*
 * Grey picture: the white balance is put into its night state while every
 * step (or the manual value) is grey, and set again when that ends.
 */
MS_CAM_S32 MS_CAM20_SetColorToGray(MS_CAM20_COLORTOGRAY *ColorToGray)
{
	static bool ColorToGrayMWB;
	IQAPI20_CTG strParam;
	int count = 0;
	int ret;
	int i;

	if (!IQ_OK())
		return -1;

	TO_IQ(&strParam, ColorToGray, ctg_to_iq);
	strParam.WBCtrlen = (bool)ColorToGray->bWBCtrlEnable;
	for (i = 0; i < CAM20_AUTO_NUM; i++)
		count += ColorToGray->stAuto.paraAPI[i].nEn;

	if (customer_awb()) {
		strParam.WBCtrlen = FALSE;
		return IQ_CALL(SETColorToGray, &strParam);
	}

	if (strCameraInfo.pIqHandle->IQAPI20.BYPASS.BypassCHK[APIID_CTG] == IQAPI_Bypass_ON ||
	    strParam.WBCtrlen == FALSE ||
	    (strParam.WBCtrlen == TRUE &&
	     (strParam.APIen == FALSE ||
	      (strParam.APImode == M_AUTO && count == 0) ||
	      (strParam.APImode == M_MANUAL && strParam.paraAPI_M.paraAPI.bEn == FALSE)))) {
		if (ColorToGrayMWB == TRUE) {
			restore_white_balance();
			ColorToGrayMWB = FALSE;
		}
	}

	ret = IQ_CALL(SETColorToGray, &strParam);

	if (strCameraInfo.pIqHandle->IQAPI20.BYPASS.BypassCHK[APIID_CTG] == IQAPI_Bypass_OFF &&
	    strParam.WBCtrlen == TRUE && strParam.APIen == TRUE &&
	    ((strParam.APImode == M_AUTO && count == CAM20_AUTO_NUM) ||
	     (strParam.APImode == M_MANUAL && strParam.paraAPI_M.paraAPI.bEn == TRUE))) {
		usleep(500000);
		strCameraInfo.pAwbHandle->eAwbState = AWB_SM_NIGHT;
		ColorToGrayMWB = TRUE;
	}
	return ret;
}

MS_CAM_S32 MS_CAM20_GetColorToGray(MS_CAM20_COLORTOGRAY *ColorToGray)
{
	IQAPI20_CTG strParam;

	if (!IQ_OK())
		return -1;
	IQ_CALL(GETColorToGray, &strParam);
	FROM_IQ(ColorToGray, &strParam, ctg_from_iq);
	ColorToGray->bWBCtrlEnable = (MS_CAM_BOOL)strParam.WBCtrlen;
	return 0;
}

static inline void lev_to_iq(LEV_PARA *d, const MS_CAM20_LEV_ATTR_S *s)
{
	d->u32level = s->nlev;
}

static inline void lev_from_iq(MS_CAM20_LEV_ATTR_S *d, const LEV_PARA *s)
{
	d->nlev = s->u32level;
}

MS_CAM_S32 MS_CAM20_SetContrast(MS_CAM20_CONTRASTTYPE *ContrastType)
{
	IQAPI20_CST strParam;

	if (!IQ_OK())
		return -1;
	TO_IQ(&strParam, ContrastType, lev_to_iq);
	return IQ_CALL(SETContrast, &strParam);
}

MS_CAM_S32 MS_CAM20_GetContrast(MS_CAM20_CONTRASTTYPE *ContrastType)
{
	IQAPI20_CST strParam;

	if (!IQ_OK())
		return -1;
	IQ_CALL(GETContrast, &strParam);
	FROM_IQ(ContrastType, &strParam, lev_from_iq);
	return 0;
}

MS_CAM_S32 MS_CAM20_SetBrightness(MS_CAM20_BRIGHTNESSTYPE *BrightnessType)
{
	IQAPI20_BRI strParam;

	if (!IQ_OK())
		return -1;
	TO_IQ(&strParam, BrightnessType, lev_to_iq);
	return IQ_CALL(SETBrightness, &strParam);
}

MS_CAM_S32 MS_CAM20_GetBrightness(MS_CAM20_BRIGHTNESSTYPE *BrightnessType)
{
	IQAPI20_BRI strParam;

	if (!IQ_OK())
		return -1;
	IQ_CALL(GETBrightness, &strParam);
	FROM_IQ(BrightnessType, &strParam, lev_from_iq);
	return 0;
}

MS_CAM_S32 MS_CAM20_SetLightness(MS_CAM20_LIGHTNESSTYPE *LightnessType)
{
	IQAPI20_LIG strParam;

	if (!IQ_OK())
		return -1;
	TO_IQ(&strParam, LightnessType, lev_to_iq);
	return IQ_CALL(SETLightness, &strParam);
}

MS_CAM_S32 MS_CAM20_GetLightness(MS_CAM20_LIGHTNESSTYPE *LightnessType)
{
	IQAPI20_LIG strParam;

	if (!IQ_OK())
		return -1;
	IQ_CALL(GETLightness, &strParam);
	FROM_IQ(LightnessType, &strParam, lev_from_iq);
	return 0;
}

static inline void gamma_to_iq(GMA_PARA *d, const MS_CAM20_GAMMA_LUT_ATTR_S *s)
{
	COPY(d->u16LUTR, s->nLutR);
	COPY(d->u16LUTG, s->nLutG);
	COPY(d->u16LUTB, s->nLutB);
}

static inline void gamma_from_iq(MS_CAM20_GAMMA_LUT_ATTR_S *d, const GMA_PARA *s)
{
	COPY(d->nLutR, s->u16LUTR);
	COPY(d->nLutG, s->u16LUTG);
	COPY(d->nLutB, s->u16LUTB);
}

MS_CAM_S32 MS_CAM20_SetGammaLUT(MS_CAM20_GAMMA_LUT_TYPE *GamaLutType)
{
	IQAPI20_GMA strParam;

	if (!IQ_OK())
		return -1;
	TO_IQ(&strParam, GamaLutType, gamma_to_iq);
	return IQ_CALL(SETGamma, &strParam);
}

MS_CAM_S32 MS_CAM20_GetGammaLUT(MS_CAM20_GAMMA_LUT_TYPE *GamaLutType)
{
	IQAPI20_GMA strParam;

	if (!IQ_OK())
		return -1;
	IQ_CALL(GETGamma, &strParam);
	FROM_IQ(GamaLutType, &strParam, gamma_from_iq);
	return 0;
}

static inline void yuvgamma_to_iq(YUVGMA_PARA *d, const MS_CAM20_YUVGAMMA_LUT_ATTR_S *s)
{
	COPY(d->u16LUTY, s->nLutY);
	COPY(d->u16LUTU, s->nLutU);
	COPY(d->u16LUTV, s->nLutV);
}

static inline void yuvgamma_from_iq(MS_CAM20_YUVGAMMA_LUT_ATTR_S *d, const YUVGMA_PARA *s)
{
	COPY(d->nLutY, s->u16LUTY);
	COPY(d->nLutU, s->u16LUTU);
	COPY(d->nLutV, s->u16LUTV);
}

MS_CAM_S32 MS_CAM20_SetYUVGammaLUT(MS_CAM20_YUVGAMMA_LUT_TYPE *GamaLutType)
{
	IQAPI20_YUVGMA strParam;

	if (!IQ_OK())
		return -1;
	TO_IQ(&strParam, GamaLutType, yuvgamma_to_iq);
	return IQ_CALL(SETYUVGamma, &strParam);
}

MS_CAM_S32 MS_CAM20_GetYUVGammaLUT(MS_CAM20_YUVGAMMA_LUT_TYPE *GamaLutType)
{
	IQAPI20_YUVGMA strParam;

	if (!IQ_OK())
		return -1;
	IQ_CALL(GETYUVGamma, &strParam);
	FROM_IQ(GamaLutType, &strParam, yuvgamma_from_iq);
	return 0;
}

static inline void sat_to_iq(SAT_PARA *d, const MS_CAM20_SATURATION_ATTR_S *s)
{
	d->u8SatAllStr = s->nSatAllStr;
	d->u8SatByYthr = s->nSatByYthr;
	d->u8SatKillByYstr = s->nSatKillByYstr;
	d->u8SatBySthr = s->nSatBySthr;
	d->u8SatKillBySstr = s->nSatKillBySstr;
	COPY(d->u8SatByY_SFT_Adv, s->nSatByYSFTAdv);
	COPY(d->u8SatByY_LUT_Adv, s->nSatByYLUTAdv);
	COPY(d->u8SatByS_SFT_Adv, s->nSatBySSFTAdv);
	COPY(d->u8SatByS_LUT_Adv, s->nSatBySLUTAdv);
}

static inline void sat_from_iq(MS_CAM20_SATURATION_ATTR_S *d, const SAT_PARA *s)
{
	d->nSatAllStr = s->u8SatAllStr;
	d->nSatByYthr = s->u8SatByYthr;
	d->nSatKillByYstr = s->u8SatKillByYstr;
	d->nSatBySthr = s->u8SatBySthr;
	d->nSatKillBySstr = s->u8SatKillBySstr;
	COPY(d->nSatByYSFTAdv, s->u8SatByY_SFT_Adv);
	COPY(d->nSatByYLUTAdv, s->u8SatByY_LUT_Adv);
	COPY(d->nSatBySSFTAdv, s->u8SatByS_SFT_Adv);
	COPY(d->nSatBySLUTAdv, s->u8SatByS_LUT_Adv);
}

/* The five segments of a curve: four must stay below 256, five reach it. */
static bool sat_segments_ok(const SAT_PARA *p)
{
	int y = 0;
	int s = 0;
	int j;

	for (j = 0; j < 5; j++) {
		y += pow(2, p->u8SatByY_SFT_Adv[j]);
		s += pow(2, p->u8SatByS_SFT_Adv[j]);
		if (j == 3 && (y >= 256 || s >= 256))
			return FALSE;
		if (j == 4 && (y < 256 || s < 256))
			return FALSE;
	}
	return TRUE;
}

MS_CAM_S32 MS_CAM20_SetSaturation(MS_CAM20_SATURATIONTYPE *SaturationType)
{
	IQAPI20_SAT strParam;
	int i;

	if (!IQ_OK())
		return -1;
	TO_IQ(&strParam, SaturationType, sat_to_iq);
	strParam.Advance = (bool)SaturationType->stAdvance;
	if (strParam.Advance) {
		if (!sat_segments_ok(&strParam.paraAPI_M.paraAPI))
			return ERR_SAT_X_FAIL;
		for (i = 0; i < CAM20_AUTO_NUM; i++) {
			if (!sat_segments_ok(&strParam.paraAPI_A.paraAPI[i]))
				return ERR_SAT_X_FAIL;
		}
	}
	return IQ_CALL(SETSAT, &strParam);
}

MS_CAM_S32 MS_CAM20_GetSaturation(MS_CAM20_SATURATIONTYPE *SaturationType)
{
	IQAPI20_SAT strParam;

	if (!IQ_OK())
		return -1;
	IQ_CALL(GETSAT, &strParam);
	FROM_IQ(SaturationType, &strParam, sat_from_iq);
	SaturationType->stAdvance = (MS_CAM_BOOL)strParam.Advance;
	return 0;
}

static inline void shp_local_to_iq(SHP_LOCAL_PARA *d, const MS_CAM20_SHARPNESS_LOCAL_ATTR_S *s)
{
	d->u16GAIN = s->u16ShootGain;
	d->u8STR = s->u16ShootGainLevel;
	d->u16OVER = s->u8OverShootLimit;
	d->u16UNDER = s->u8UnderShootLimit;
	d->u8NOISE_THR = s->u8NoiseThd;
}

static inline void shp_to_iq(SHP_PARA *d, const MS_CAM20_SHARPNESS_ATTR_S *s)
{
	shp_local_to_iq(&d->EDGE, &s->nEdgeCtrl);
	shp_local_to_iq(&d->TEXTURE, &s->nTextureCtrl);
	d->u16GAIN = s->u16ShootGain;
	d->u8NOISE_THR = s->u8NoiseThd;
	d->u8NOISE_STR = s->u8NoiseThdLevel;
	COPY(d->u8GAIN_LUT, s->u8ShootGainLut);
	d->bLUMA_EN = (bool)s->bEnLuma;
	d->u16LUMA_BYPASS_THR = s->u16LumaBypassThd;
	d->u8Luma_LUT_STR = s->u8LumaGain;
	COPY(d->u8LUMA_LUT, s->u8LumaGainLut);
}

static inline void shp_local_from_iq(MS_CAM20_SHARPNESS_LOCAL_ATTR_S *d, const SHP_LOCAL_PARA *s)
{
	d->u16ShootGain = s->u16GAIN;
	d->u16ShootGainLevel = s->u8STR;
	d->u8OverShootLimit = s->u16OVER;
	d->u8UnderShootLimit = s->u16UNDER;
	d->u8NoiseThd = s->u8NOISE_THR;
}

static inline void shp_from_iq(MS_CAM20_SHARPNESS_ATTR_S *d, const SHP_PARA *s)
{
	shp_local_from_iq(&d->nEdgeCtrl, &s->EDGE);
	shp_local_from_iq(&d->nTextureCtrl, &s->TEXTURE);
	d->u16ShootGain = s->u16GAIN;
	d->u8NoiseThd = s->u8NOISE_THR;
	d->u8NoiseThdLevel = s->u8NOISE_STR;
	COPY(d->u8ShootGainLut, s->u8GAIN_LUT);
	d->bEnLuma = (MS_CAM_BOOL)s->bLUMA_EN;
	d->u16LumaBypassThd = s->u16LUMA_BYPASS_THR;
	d->u8LumaGain = s->u8Luma_LUT_STR;
	COPY(d->u8LumaGainLut, s->u8LUMA_LUT);
}

MS_CAM_S32 MS_CAM20_SetSharpness(MS_CAM20_SHARPNESS_TYPE *sSharpness)
{
	IQAPI20_SHP strParam;

	if (!IQ_OK())
		return -1;
	TO_IQ(&strParam, sSharpness, shp_to_iq);
	return IQ_CALL(SETSharpness, &strParam);
}

MS_CAM_S32 MS_CAM20_GetSharpness(MS_CAM20_SHARPNESS_TYPE *sSharpness)
{
	IQAPI20_SHP strParam;

	if (!IQ_OK())
		return -1;
	IQ_CALL(GETSharpness, &strParam);
	FROM_IQ(sSharpness, &strParam, shp_from_iq);
	return 0;
}

static inline void ccm_to_iq(CCM_PARA *d, const MS_CAM20_RGBMARIX_ATTR_S *s)
{
	d->u16CCTthr = s->u16CCTthr;
	COPY(d->u16Coef, s->au16CCM);
	COPY(d->s16HsvHue, s->s16HsvHue);
	COPY(d->u16HsvSat, s->u16HsvSat);
}

static inline void ccm_from_iq(MS_CAM20_RGBMARIX_ATTR_S *d, const CCM_PARA *s)
{
	d->u16CCTthr = s->u16CCTthr;
	COPY(d->au16CCM, s->u16Coef);
	COPY(d->s16HsvHue, s->s16HsvHue);
	COPY(d->u16HsvSat, s->u16HsvSat);
}

MS_CAM_S32 MS_CAM20_SetRGBmatrix(MS_CAM20_RGBMARIX_TYPE *sRGBMatrix)
{
	IQAPI20_CCM strParam;
	int i;

	if (!IQ_OK())
		return -1;
	strParam.APIen = (bool)sRGBMatrix->bEnable;
	strParam.APImode = (API_MODE)sRGBMatrix->enOpType;
	COPY(strParam.paraAPI_M.u16Coef, sRGBMatrix->stManual.au16CCM);
	COPY(strParam.paraAPI_M.s16HsvHue, sRGBMatrix->stManual.s16HsvHue);
	COPY(strParam.paraAPI_M.u16HsvSat, sRGBMatrix->stManual.u16HsvSat);
	strParam.paraAPI_A.ISO_BPen = (bool)sRGBMatrix->stAuto.bISOActEn;
	for (i = 0; i < CAM20_AUTO_NUM; i++)
		ccm_to_iq(&strParam.paraAPI_A.paraAPI[i], &sRGBMatrix->stAuto.paraAPI[i]);
	return IQ_CALL(SETCCM, &strParam);
}

MS_CAM_S32 MS_CAM20_GetRGBmatrix(MS_CAM20_RGBMARIX_TYPE *sRGBMatrix)
{
	IQAPI20_CCM strParam;
	int i;

	if (!IQ_OK())
		return -1;
	IQ_CALL(GETCCM, &strParam);
	sRGBMatrix->bEnable = (MS_CAM_BOOL)strParam.APIen;
	sRGBMatrix->enOpType = (MS_CAM20_OP_TYPE_E)strParam.APImode;
	COPY(sRGBMatrix->stManual.au16CCM, strParam.paraAPI_M.u16Coef);
	COPY(sRGBMatrix->stManual.s16HsvHue, strParam.paraAPI_M.s16HsvHue);
	COPY(sRGBMatrix->stManual.u16HsvSat, strParam.paraAPI_M.u16HsvSat);
	sRGBMatrix->stAuto.bISOActEn = (MS_CAM_BOOL)strParam.paraAPI_A.ISO_BPen;
	for (i = 0; i < CAM20_AUTO_NUM; i++)
		ccm_from_iq(&sRGBMatrix->stAuto.paraAPI[i], &strParam.paraAPI_A.paraAPI[i]);
	return 0;
}

static inline void ccm2_to_iq(CCM2_PARA *d, const MS_CAM20_RGBMARIX2_ATTR_S *s)
{
	d->u16CCTthr = s->u16CCTthr;
	COPY(d->u16Coef, s->au16CCM);
	d->u8CCMSat = s->u8CCMSat;
}

static inline void ccm2_from_iq(MS_CAM20_RGBMARIX2_ATTR_S *d, const CCM2_PARA *s)
{
	d->u16CCTthr = s->u16CCTthr;
	COPY(d->au16CCM, s->u16Coef);
	d->u8CCMSat = s->u8CCMSat;
}

MS_CAM_S32 MS_CAM20_SetRGBmatrix2(MS_CAM20_RGBMARIX2_TYPE *sRGBMatrix2)
{
	IQAPI20_CCM2 strParam;
	int i;

	if (!IQ_OK())
		return -1;
	strParam.APIen = (bool)sRGBMatrix2->bEnable;
	strParam.APImode = (API_MODE)sRGBMatrix2->enOpType;
	COPY(strParam.paraAPI_M.u16Coef, sRGBMatrix2->stManual.au16CCM);
	strParam.paraAPI_M.u8CCMSat = sRGBMatrix2->stManual.u8CCMSat;
	strParam.paraAPI_A.ISO_BPen = (bool)sRGBMatrix2->stAuto.bISOActEn;
	for (i = 0; i < CAM20_AUTO_NUM; i++)
		ccm2_to_iq(&strParam.paraAPI_A.paraAPI[i], &sRGBMatrix2->stAuto.paraAPI[i]);
	return IQ_CALL(SETCCM2, &strParam);
}

MS_CAM_S32 MS_CAM20_GetRGBmatrix2(MS_CAM20_RGBMARIX2_TYPE *sRGBMatrix2)
{
	IQAPI20_CCM2 strParam;
	int i;

	if (!IQ_OK())
		return -1;
	IQ_CALL(GETCCM2, &strParam);
	sRGBMatrix2->bEnable = (MS_CAM_BOOL)strParam.APIen;
	sRGBMatrix2->enOpType = (MS_CAM20_OP_TYPE_E)strParam.APImode;
	COPY(sRGBMatrix2->stManual.au16CCM, strParam.paraAPI_M.u16Coef);
	sRGBMatrix2->stManual.u8CCMSat = strParam.paraAPI_M.u8CCMSat;
	sRGBMatrix2->stAuto.bISOActEn = (MS_CAM_BOOL)strParam.paraAPI_A.ISO_BPen;
	for (i = 0; i < CAM20_AUTO_NUM; i++)
		ccm2_from_iq(&sRGBMatrix2->stAuto.paraAPI[i], &strParam.paraAPI_A.paraAPI[i]);
	return 0;
}

static inline void fcolor_to_iq(FCOLOR_PARA *d, const MS_CAM20_FALSECOLOR_ATTR_S *s)
{
	d->u8STR = s->u8Strength;
}

static inline void fcolor_from_iq(MS_CAM20_FALSECOLOR_ATTR_S *d, const FCOLOR_PARA *s)
{
	d->u8Strength = s->u8STR;
}

MS_CAM_S32 MS_CAM20_SetFalseColor(MS_CAM20_FALSECOLOR_TYPE *sFalseColor)
{
	IQAPI20_FCOLOR strParam;

	if (!IQ_OK())
		return -1;
	TO_IQ(&strParam, sFalseColor, fcolor_to_iq);
	return IQ_CALL(SETFCOLOR, &strParam);
}

MS_CAM_S32 MS_CAM20_GetFalseColor(MS_CAM20_FALSECOLOR_TYPE *sFalseColor)
{
	IQAPI20_FCOLOR strParam;

	if (!IQ_OK())
		return -1;
	IQ_CALL(GETFCOLOR, &strParam);
	FROM_IQ(sFalseColor, &strParam, fcolor_from_iq);
	return 0;
}

static inline void fcolor2_to_iq(FCOLOR2_PARA *d, const MS_CAM20_FALSECOLOR2_ATTR_S *s)
{
	d->u8STR = s->u8Strength;
}

static inline void fcolor2_from_iq(MS_CAM20_FALSECOLOR2_ATTR_S *d, const FCOLOR2_PARA *s)
{
	d->u8Strength = s->u8STR;
}

MS_CAM_S32 MS_CAM20_SetFalseColor2(MS_CAM20_FALSECOLOR2_TYPE *sFalseColor)
{
	IQAPI20_FCOLOR2 strParam;

	if (!IQ_OK())
		return -1;
	TO_IQ(&strParam, sFalseColor, fcolor2_to_iq);
	return IQ_CALL(SETFCOLOR2, &strParam);
}

MS_CAM_S32 MS_CAM20_GetFalseColor2(MS_CAM20_FALSECOLOR2_TYPE *sFalseColor)
{
	IQAPI20_FCOLOR2 strParam;

	if (!IQ_OK())
		return -1;
	IQ_CALL(GETFCOLOR2, &strParam);
	FROM_IQ(sFalseColor, &strParam, fcolor2_from_iq);
	return 0;
}

static inline void nr3d_to_iq(NR_3D_PARA *d, const MS_CAM20_NR3D_ATTR_S *s)
{
	d->u8C_SF_STR = s->nC_SF_STR;
	d->u8C_TF_STR = s->nC_TF_STR;
	d->u8C_TF_STR_BY_LY = s->nC_TF_STR_BY_LY;
	d->u8C_TF_STR_SMOOTH = s->nC_TF_STR_SMOOTH;
	d->u8Y_TF_STR = s->nY_TF_STR;
	d->u8Y_SF_STR = s->nY_SF_STR;
	d->u8Y_TF_STR_BY_LY = s->nY_TF_STR_BY_LY;
	d->u8Y_TF_STR_SMOOTH = s->nY_TF_STR_SMOOTH;
	d->u8Y_SF_ADAP_STR = s->nY_SF_ADAP_STR;
	d->u8Y_BLEND_MOTION_TH = s->nY_BLEND_MOTION_TH;
	d->u8Y_BLEND_STILL_TH = s->nY_BLEND_STILL_TH;
	d->u8Y_BLEND_MOTION_WEI = s->nY_BLEND_MOTION_WEI;
	d->u8Y_BLEND_OTHER_WEI = s->nY_BLEND_OTHER_WEI;
	d->u8Y_BLEND_STILL_WEI = s->nY_BLEND_STILL_WEI;
	d->u8Y_PK_MOTION_TH = s->nY_PK_MOTION_TH;
	d->u8Y_PK_STILL_TH = s->nY_PK_STILL_TH;
	d->u8Y_PK_MOTION_WEI = s->nY_PK_MOTION_WEI;
	d->u8Y_PK_OTHER_WEI = s->nY_PK_OTHER_WEI;
	d->u8Y_PK_STILL_WEI = s->nY_PK_STILL_WEI;
	d->u8Y_TF_STR_Adv = s->nY_TF_STR_Adv;
	COPY(d->u8Y_TF_LUT_Adv, s->nY_TF_LUT_Adv);
	COPY(d->u8Y_TF_STR_BY_LY_Adv, s->nY_TF_STR_BY_LY_Adv);
	d->u8C_TF_STR_Adv = s->nC_TF_STR_Adv;
	COPY(d->u8C_TF_LUT_Adv, s->nC_TF_LUT_Adv);
	COPY(d->u8C_TF_STR_BY_LY_Adv, s->nC_TF_STR_BY_LY_Adv);
	COPY(d->u8Y_BLEND_LUT_Adv, s->nY_BLEND_LUT_Adv);
	COPY(d->u16Y_PK_LUT_Adv, s->nY_PK_LUT_Adv);
}

static inline void nr3d_from_iq(MS_CAM20_NR3D_ATTR_S *d, const NR_3D_PARA *s)
{
	d->nC_SF_STR = s->u8C_SF_STR;
	d->nC_TF_STR = s->u8C_TF_STR;
	d->nC_TF_STR_BY_LY = s->u8C_TF_STR_BY_LY;
	d->nC_TF_STR_SMOOTH = s->u8C_TF_STR_SMOOTH;
	d->nY_TF_STR = s->u8Y_TF_STR;
	d->nY_SF_STR = s->u8Y_SF_STR;
	d->nY_TF_STR_BY_LY = s->u8Y_TF_STR_BY_LY;
	d->nY_TF_STR_SMOOTH = s->u8Y_TF_STR_SMOOTH;
	d->nY_SF_ADAP_STR = s->u8Y_SF_ADAP_STR;
	d->nY_BLEND_MOTION_TH = s->u8Y_BLEND_MOTION_TH;
	d->nY_BLEND_STILL_TH = s->u8Y_BLEND_STILL_TH;
	d->nY_BLEND_MOTION_WEI = s->u8Y_BLEND_MOTION_WEI;
	d->nY_BLEND_OTHER_WEI = s->u8Y_BLEND_OTHER_WEI;
	d->nY_BLEND_STILL_WEI = s->u8Y_BLEND_STILL_WEI;
	d->nY_PK_MOTION_TH = s->u8Y_PK_MOTION_TH;
	d->nY_PK_STILL_TH = s->u8Y_PK_STILL_TH;
	d->nY_PK_MOTION_WEI = s->u8Y_PK_MOTION_WEI;
	d->nY_PK_OTHER_WEI = s->u8Y_PK_OTHER_WEI;
	d->nY_PK_STILL_WEI = s->u8Y_PK_STILL_WEI;
	d->nY_TF_STR_Adv = s->u8Y_TF_STR_Adv;
	COPY(d->nY_TF_LUT_Adv, s->u8Y_TF_LUT_Adv);
	COPY(d->nY_TF_STR_BY_LY_Adv, s->u8Y_TF_STR_BY_LY_Adv);
	d->nC_TF_STR_Adv = s->u8C_TF_STR_Adv;
	COPY(d->nC_TF_LUT_Adv, s->u8C_TF_LUT_Adv);
	COPY(d->nC_TF_STR_BY_LY_Adv, s->u8C_TF_STR_BY_LY_Adv);
	COPY(d->nY_BLEND_LUT_Adv, s->u8Y_BLEND_LUT_Adv);
	COPY(d->nY_PK_LUT_Adv, s->u16Y_PK_LUT_Adv);
}

MS_CAM_S32 MS_CAM20_SetNR3D(MS_CAM20_NR3D_TYPE *sNR3D)
{
	IQAPI20_NR_3D strParam;

	if (!IQ_OK())
		return -1;
	TO_IQ(&strParam, sNR3D, nr3d_to_iq);
	strParam.Advance = (bool)sNR3D->stAdvance;
	return IQ_CALL(SETNR_3D, &strParam);
}

MS_CAM_S32 MS_CAM20_GetNR3D(MS_CAM20_NR3D_TYPE *sNR3D)
{
	IQAPI20_NR_3D strParam;

	if (!IQ_OK())
		return -1;
	IQ_CALL(GETNR_3D, &strParam);
	FROM_IQ(sNR3D, &strParam, nr3d_from_iq);
	sNR3D->stAdvance = (MS_CAM_BOOL)strParam.Advance;
	return 0;
}

static inline void nr_bayer_to_iq(NR_BAYER_PARA *d, const MS_CAM20_NRBayer_ATTR_S *s)
{
	d->u16THRR = s->u16ThresholdR;
	d->u16THRG = s->u16ThresholdG;
	d->u16THRB = s->u16ThresholdB;
	d->u8STRR = s->u8NRStrengthR;
	d->u8STRG = s->u8NRStrengthG;
	d->u8STRB = s->u8NRStrengthB;
	d->u8STEPR = s->u8NRSlopeR;
	d->u8STEPG = s->u8NRSlopeG;
	d->u8STEPB = s->u8NRSlopeB;
}

static inline void nr_bayer_from_iq(MS_CAM20_NRBayer_ATTR_S *d, const NR_BAYER_PARA *s)
{
	d->u16ThresholdR = s->u16THRR;
	d->u16ThresholdG = s->u16THRG;
	d->u16ThresholdB = s->u16THRB;
	d->u8NRStrengthR = s->u8STRR;
	d->u8NRStrengthG = s->u8STRG;
	d->u8NRStrengthB = s->u8STRB;
	d->u8NRSlopeR = s->u8STEPR;
	d->u8NRSlopeG = s->u8STEPG;
	d->u8NRSlopeB = s->u8STEPB;
}

MS_CAM_S32 MS_CAM20_SetNRBayer(MS_CAM20_NRBayer_TYPE *sNRBayer)
{
	IQAPI20_NR_BAYER strParam;

	if (!IQ_OK())
		return -1;
	TO_IQ(&strParam, sNRBayer, nr_bayer_to_iq);
	return IQ_CALL(SETNR_Bayer, &strParam);
}

MS_CAM_S32 MS_CAM20_GetNRBayer(MS_CAM20_NRBayer_TYPE *sNRBayer)
{
	IQAPI20_NR_BAYER strParam;

	if (!IQ_OK())
		return -1;
	IQ_CALL(GETNR_Bayer, &strParam);
	FROM_IQ(sNRBayer, &strParam, nr_bayer_from_iq);
	return 0;
}

static inline void despike_to_iq(NR_DeSpike_PARA *d, const MS_CAM20_NRDeSpike_ATTR_S *s)
{
	d->u8BlendRatio = s->u8BlendRatio;
	d->u8NBR_STR = s->u8StrengthCenterNeighbor;
	d->u8MEAN_STR = s->u8StrengthMeanStd;
	d->u8CENCOR_STR = s->u8StrengthCornerCross;
	d->u8MEAN_GAIN = s->u8DiffGainMeanStd;
	d->u16NBR_THR = s->u16DiffGainCenterNeighbor;
	d->u16CENCOR_THR = s->u16DiffThdCornerCross;
}

static inline void despike_from_iq(MS_CAM20_NRDeSpike_ATTR_S *d, const NR_DeSpike_PARA *s)
{
	d->u8BlendRatio = s->u8BlendRatio;
	d->u8StrengthCenterNeighbor = s->u8NBR_STR;
	d->u8StrengthMeanStd = s->u8MEAN_STR;
	d->u8StrengthCornerCross = s->u8CENCOR_STR;
	d->u8DiffGainMeanStd = s->u8MEAN_GAIN;
	d->u16DiffGainCenterNeighbor = s->u16NBR_THR;
	d->u16DiffThdCornerCross = s->u16CENCOR_THR;
}

MS_CAM_S32 MS_CAM20_SetNRDeSpike(MS_CAM20_NRDeSpike_TYPE *sNRDeSpike)
{
	IQAPI20_NR_DeSpike strParam;

	if (!IQ_OK())
		return -1;
	TO_IQ(&strParam, sNRDeSpike, despike_to_iq);
	return IQ_CALL(SETNR_DeSpike, &strParam);
}

MS_CAM_S32 MS_CAM20_GetNRDeSpike(MS_CAM20_NRDeSpike_TYPE *sNRDeSpike)
{
	IQAPI20_NR_DeSpike strParam;

	if (!IQ_OK())
		return -1;
	IQ_CALL(GETNR_DeSpike, &strParam);
	FROM_IQ(sNRDeSpike, &strParam, despike_from_iq);
	return 0;
}

static inline void nlm_to_iq(NR_NLM_PARA *d, const MS_CAM20_NRLuma_ATTR_S *s)
{
	d->u8STR = s->u8BlendRatio;
	d->bLUMA_EN = (bool)s->bEnLumaCtrl;
	d->bLSCREF_EN = (bool)s->bEnLscReference;
}

static inline void nlm2_to_iq(NR_NLM_PARA2 *d, const MS_CAM20_NRLuma_ATTR2_S *s)
{
	d->u8FilterLevel = s->u8FilterLevel;
	COPY(d->u8StrengthByY, s->u8StrengthByY);
}

static inline void nlm_from_iq(MS_CAM20_NRLuma_ATTR_S *d, const NR_NLM_PARA *s)
{
	d->u8BlendRatio = s->u8STR;
	d->bEnLumaCtrl = (MS_CAM_BOOL)s->bLUMA_EN;
	d->bEnLscReference = (MS_CAM_BOOL)s->bLSCREF_EN;
}

static inline void nlm2_from_iq(MS_CAM20_NRLuma_ATTR2_S *d, const NR_NLM_PARA2 *s)
{
	d->u8FilterLevel = s->u8FilterLevel;
	COPY(d->u8StrengthByY, s->u8StrengthByY);
}

MS_CAM_S32 MS_CAM20_SetNRLuma(MS_CAM20_NRLuma_TYPE *sNRLuma)
{
	IQAPI20_NR_NLM strParam;
	int j;

	if (!IQ_OK())
		return -1;
	TO_IQ(&strParam, sNRLuma, nlm_to_iq);
	nlm2_to_iq(&strParam.paraAPI_M2.paraAPI, &sNRLuma->stManual2.paraAPI);
	for (j = 0; j < CAM20_AUTO_NUM; j++)
		nlm2_to_iq(&strParam.paraAPI_A2.paraAPI[j], &sNRLuma->stAuto2.paraAPI[j]);
	return IQ_CALL(SETNR_Luma, &strParam);
}

MS_CAM_S32 MS_CAM20_GetNRLuma(MS_CAM20_NRLuma_TYPE *sNRLuma)
{
	IQAPI20_NR_NLM strParam;
	int j;

	if (!IQ_OK())
		return -1;
	IQ_CALL(GETNR_Luma, &strParam);
	FROM_IQ(sNRLuma, &strParam, nlm_from_iq);
	nlm2_from_iq(&sNRLuma->stManual2.paraAPI, &strParam.paraAPI_M2.paraAPI);
	for (j = 0; j < CAM20_AUTO_NUM; j++)
		nlm2_from_iq(&sNRLuma->stAuto2.paraAPI[j], &strParam.paraAPI_A2.paraAPI[j]);
	return 0;
}

static inline void crosstalk_to_iq(CR_PARA *d, const MS_CAM20_CROSSTALK_ATTR_S *s)
{
	d->u8STR_L = s->u8StrengthLow;
	d->u16THR_L = s->u16ThresholdLow;
	d->u8STR_H = s->u8StrengthHigh;
	d->u16THR_H = s->u16ThresholdHigh;
	d->u8STR_V2 = s->u8StrengthV2;
	d->u16THR_V2 = s->u16ThresholdV2;
}

static inline void crosstalk_from_iq(MS_CAM20_CROSSTALK_ATTR_S *d, const CR_PARA *s)
{
	d->u8StrengthLow = s->u8STR_L;
	d->u16ThresholdLow = s->u16THR_L;
	d->u8StrengthHigh = s->u8STR_H;
	d->u16ThresholdHigh = s->u16THR_H;
	d->u8StrengthV2 = s->u8STR_V2;
	d->u16ThresholdV2 = s->u16THR_V2;
}

MS_CAM_S32 MS_CAM20_SetCrossTalk(MS_CAM20_CROSSTALK_TYPE *sCrossTalk)
{
	IQAPI20_CR strParam;

	if (!IQ_OK())
		return -1;
	TO_IQ(&strParam, sCrossTalk, crosstalk_to_iq);
	strParam.V2En = (bool)sCrossTalk->enV2;
	return IQ_CALL(SETCR, &strParam);
}

MS_CAM_S32 MS_CAM20_GetCrossTalk(MS_CAM20_CROSSTALK_TYPE *sCrossTalk)
{
	IQAPI20_CR strParam;

	if (!IQ_OK())
		return -1;
	IQ_CALL(GETCR, &strParam);
	FROM_IQ(sCrossTalk, &strParam, crosstalk_from_iq);
	sCrossTalk->enV2 = (MS_CAM_BOOL)strParam.V2En;
	return 0;
}

static inline void obc_to_iq(OBC_PARA *d, const MS_CAM20_OBC_ATTR_S *s)
{
	d->u16ValR = s->u16ValR;
	d->u16ValGr = s->u16ValGr;
	d->u16ValGb = s->u16ValGb;
	d->u16ValB = s->u16ValB;
}

static inline void obc_from_iq(MS_CAM20_OBC_ATTR_S *d, const OBC_PARA *s)
{
	d->u16ValR = s->u16ValR;
	d->u16ValGr = s->u16ValGr;
	d->u16ValGb = s->u16ValGb;
	d->u16ValB = s->u16ValB;
}

MS_CAM_S32 MS_CAM20_SetOBC(MS_CAM20_OBC_TYPE *sOBC)
{
	IQAPI20_OBC strParam;

	if (!IQ_OK())
		return -1;
	TO_IQ(&strParam, sOBC, obc_to_iq);
	return IQ_CALL(SETOBC, &strParam);
}

MS_CAM_S32 MS_CAM20_GetOBC(MS_CAM20_OBC_TYPE *sOBC)
{
	IQAPI20_OBC strParam;

	if (!IQ_OK())
		return -1;
	IQ_CALL(GETOBC, &strParam);
	FROM_IQ(sOBC, &strParam, obc_from_iq);
	return 0;
}

static inline void csa_to_iq(CSA_PARA *d, const MS_CAM20_CSA_ATTR_S *s)
{
	d->CSAmode = (CSA_MODE)s->CSAmode;
	d->u32GainLuma = s->u32GainLuma;
	d->u32GainHue = s->u32GainHue;
	d->u32GainSat = s->u32GainSat;
	COPY(d->u32LumaLut, s->u32LumaLut);
	COPY(d->u32HueLut, s->u32HueLut);
	COPY(d->u32SatLut, s->u32SatLut);
}

static inline void csa_from_iq(MS_CAM20_CSA_ATTR_S *d, const CSA_PARA *s)
{
	d->CSAmode = (MS_CAM20_CSA_Mode)s->CSAmode;
	d->u32GainLuma = s->u32GainLuma;
	d->u32GainHue = s->u32GainHue;
	d->u32GainSat = s->u32GainSat;
	COPY(d->u32LumaLut, s->u32LumaLut);
	COPY(d->u32HueLut, s->u32HueLut);
	COPY(d->u32SatLut, s->u32SatLut);
}

MS_CAM_S32 MS_CAM20_SetCSA(MS_CAM20_CSA_TYPE *sCSA)
{
	IQAPI20_CSA strParam;

	if (!IQ_OK())
		return -1;
	TO_IQ(&strParam, sCSA, csa_to_iq);
	return IQ_CALL(SETColorStyleAdjust, &strParam);
}

MS_CAM_S32 MS_CAM20_GetCSA(MS_CAM20_CSA_TYPE *sCSA)
{
	IQAPI20_CSA strParam;

	if (!IQ_OK())
		return -1;
	IQ_CALL(GETColorStyleAdjust, &strParam);
	FROM_IQ(sCSA, &strParam, csa_from_iq);
	return 0;
}

static inline void shp2_local_to_iq(SHP2_LOCAL_PARA *d, const MS_CAM20_SHARPNESS2_LOCAL_ATTR_S *s)
{
	d->u8OverShootGain = s->u8OverShootGain;
	d->u8UnderShootGain = s->u8UnderShootGain;
	COPY(d->u8CorLUT, s->u8CorLUT);
	COPY(d->u8SclLUT, s->u8SclLUT);
}

static inline void shp2_to_iq(SHP2_PARA *d, const MS_CAM20_SHARPNESS2_ATTR_S *s)
{
	shp2_local_to_iq(&d->nEdgeCtrl, &s->nEdgeCtrl);
	shp2_local_to_iq(&d->nTextureCtrl, &s->nTextureCtrl);
	COPY(d->u8EdgeKillLUT, s->u8EdgeKillLUT);
	d->u8CornerReduce = s->u8CornerReduce;
	d->bDirEn = (bool)s->bDirEn;
	d->u16SharpnessUD = s->u16SharpnessUD;
	d->u16SharpnessD = s->u16SharpnessD;
}

static inline void shp2_local_from_iq(MS_CAM20_SHARPNESS2_LOCAL_ATTR_S *d, const SHP2_LOCAL_PARA *s)
{
	d->u8OverShootGain = s->u8OverShootGain;
	d->u8UnderShootGain = s->u8UnderShootGain;
	COPY(d->u8CorLUT, s->u8CorLUT);
	COPY(d->u8SclLUT, s->u8SclLUT);
}

static inline void shp2_from_iq(MS_CAM20_SHARPNESS2_ATTR_S *d, const SHP2_PARA *s)
{
	shp2_local_from_iq(&d->nEdgeCtrl, &s->nEdgeCtrl);
	shp2_local_from_iq(&d->nTextureCtrl, &s->nTextureCtrl);
	COPY(d->u8EdgeKillLUT, s->u8EdgeKillLUT);
	d->u8CornerReduce = s->u8CornerReduce;
	d->bDirEn = (MS_CAM_BOOL)s->bDirEn;
	d->u16SharpnessUD = s->u16SharpnessUD;
	d->u16SharpnessD = s->u16SharpnessD;
}

MS_CAM_S32 MS_CAM20_SetSharpness2(MS_CAM20_SHARPNESS2_TYPE *sSharpness)
{
	IQAPI20_SHP2 strParam;

	if (!IQ_OK())
		return -1;
	TO_IQ(&strParam, sSharpness, shp2_to_iq);
	return IQ_CALL(SETSharpness2, &strParam);
}

MS_CAM_S32 MS_CAM20_GetSharpness2(MS_CAM20_SHARPNESS2_TYPE *sSharpness)
{
	IQAPI20_SHP2 strParam;

	if (!IQ_OK())
		return -1;
	IQ_CALL(GETSharpness2, &strParam);
	FROM_IQ(sSharpness, &strParam, shp2_from_iq);
	return 0;
}

static inline void wdr_to_iq(WDR_PARA *d, const MS_CAM20_WDR_ATTR_S *s)
{
	d->u8DarkGainLmtY = s->nDarkGainLmtY;
	d->u8DarkGainLmtC = s->nDarkGainLmtC;
	d->u8BrightGainLmtY = s->nBrightGainLmtY;
	d->u8BrightGainLmtC = s->nBrightGainLmtC;
	d->u8GlobalGainLmtY = s->nGlobalGainLmtY;
	d->u16Strength = s->u16Strength;
}

static inline void wdr_from_iq(MS_CAM20_WDR_ATTR_S *d, const WDR_PARA *s)
{
	d->nDarkGainLmtY = s->u8DarkGainLmtY;
	d->nDarkGainLmtC = s->u8DarkGainLmtC;
	d->nBrightGainLmtY = s->u8BrightGainLmtY;
	d->nBrightGainLmtC = s->u8BrightGainLmtC;
	d->nGlobalGainLmtY = s->u8GlobalGainLmtY;
	d->u16Strength = s->u16Strength;
}

MS_CAM_S32 MS_CAM20_SetWDR(MS_CAM20_WDR_TYPE *sWdr)
{
	IQAPI20_WDR strParam;

	if (!IQ_OK())
		return -1;
	TO_IQ(&strParam, sWdr, wdr_to_iq);
	return IQ_CALL(SETWDR, &strParam);
}

MS_CAM_S32 MS_CAM20_GetWDR(MS_CAM20_WDR_TYPE *sWdr)
{
	IQAPI20_WDR strParam;

	if (!IQ_OK())
		return -1;
	IQ_CALL(GETWDR, &strParam);
	FROM_IQ(sWdr, &strParam, wdr_from_iq);
	return 0;
}

static inline void dpc_to_iq(DPC_PARA *d, const MS_CAM20_DYNAMIC_DP_ATTR_S *s)
{
	d->u8HotPixEn = (bool)s->u8HotPixEn;
	d->u16HotPixCompSlpoe = s->u16HotPixCompSlpoe;
	d->u8DarkPixEn = (bool)s->u8DarkPixEn;
	d->u16DakrPixCompSlpoe = s->u16DakrPixCompSlpoe;
	d->u16DPCTH = s->u16DPCTH;
}

static inline void dpc_from_iq(MS_CAM20_DYNAMIC_DP_ATTR_S *d, const DPC_PARA *s)
{
	d->u8HotPixEn = (MS_CAM_BOOL)s->u8HotPixEn;
	d->u16HotPixCompSlpoe = s->u16HotPixCompSlpoe;
	d->u8DarkPixEn = (MS_CAM_BOOL)s->u8DarkPixEn;
	d->u16DakrPixCompSlpoe = s->u16DakrPixCompSlpoe;
	d->u16DPCTH = s->u16DPCTH;
}

MS_CAM_S32 MS_CAM20_SetDynamicDP(MS_CAM20_DYNAMIC_DP_TYPE *sDynamicDP)
{
	IQAPI20_DPC strParam;

	if (!IQ_OK())
		return -1;
	TO_IQ(&strParam, sDynamicDP, dpc_to_iq);
	return IQ_CALL(SETDPC, &strParam);
}

MS_CAM_S32 MS_CAM20_GetDynamicDP(MS_CAM20_DYNAMIC_DP_TYPE *sDynamicDP)
{
	IQAPI20_DPC strParam;

	if (!IQ_OK())
		return -1;
	IQ_CALL(GETDPC, &strParam);
	FROM_IQ(sDynamicDP, &strParam, dpc_from_iq);
	return 0;
}

static inline void hsv_to_iq(HSV_PARA *d, const MS_CAM20_HSV_ATTR_S *s)
{
	COPY(d->Hue, s->HueAngleShiftLut);
	COPY(d->Sat, s->SatGainLut);
}

static inline void hsv_from_iq(MS_CAM20_HSV_ATTR_S *d, const HSV_PARA *s)
{
	COPY(d->HueAngleShiftLut, s->Hue);
	COPY(d->SatGainLut, s->Sat);
}

MS_CAM_S32 MS_CAM20_SetHSV(MS_CAM20_HSV_TYPE *sHsv)
{
	IQAPI20_HSV strParam;

	if (!IQ_OK())
		return -1;
	TO_IQ(&strParam, sHsv, hsv_to_iq);
	return IQ_CALL(SETHSV, &strParam);
}

MS_CAM_S32 MS_CAM20_GetHSV(MS_CAM20_HSV_TYPE *sHsv)
{
	IQAPI20_HSV strParam;

	if (!IQ_OK())
		return -1;
	IQ_CALL(GETHSV, &strParam);
	FROM_IQ(sHsv, &strParam, hsv_from_iq);
	return 0;
}

static inline void hsv2_to_iq(HSV2_PARA *d, const MS_CAM20_HSV2_ATTR_S *s)
{
	COPY(d->Hue, s->HueLut);
	COPY(d->Sat, s->SatLut);
	COPY(d->Hue_byISO, s->HueLut_byISO);
	COPY(d->Sat_byISO, s->SatLut_byISO);
	d->GlobalSat = s->GlobalSat;
}

static inline void hsv2_unit_to_iq(HSV2_UnitCCM *d, const HSV2_UnitCCM_ATTR_S *s)
{
	COPY(d->Hue, s->HueLut);
	COPY(d->Sat, s->SatLut);
}

static inline void hsv2_from_iq(MS_CAM20_HSV2_ATTR_S *d, const HSV2_PARA *s)
{
	COPY(d->HueLut, s->Hue);
	COPY(d->SatLut, s->Sat);
	COPY(d->HueLut_byISO, s->Hue_byISO);
	COPY(d->SatLut_byISO, s->Sat_byISO);
	d->GlobalSat = s->GlobalSat;
}

static inline void hsv2_unit_from_iq(HSV2_UnitCCM_ATTR_S *d, const HSV2_UnitCCM *s)
{
	COPY(d->HueLut, s->Hue);
	COPY(d->SatLut, s->Sat);
}

MS_CAM_S32 MS_CAM20_SetHSV2(MS_CAM20_HSV2_TYPE *sHsv2)
{
	IQAPI20_HSV2 strParam;
	int j;

	if (!IQ_OK())
		return -1;
	TO_IQ(&strParam, sHsv2, hsv2_to_iq);
	hsv2_unit_to_iq(&strParam.M_UnitCCM, &sHsv2->stManual_UnitCCM);
	for (j = 0; j < CAM20_AUTO_NUM; j++)
		hsv2_unit_to_iq(&strParam.A_UnitCCM[j], &sHsv2->stAuto_UnitCCM[j]);
	return IQ_CALL(SETHSV2, &strParam);
}

MS_CAM_S32 MS_CAM20_GetHSV2(MS_CAM20_HSV2_TYPE *sHsv2)
{
	IQAPI20_HSV2 strParam;
	int j;

	if (!IQ_OK())
		return -1;
	IQ_CALL(GETHSV2, &strParam);
	FROM_IQ(sHsv2, &strParam, hsv2_from_iq);
	hsv2_unit_from_iq(&sHsv2->stManual_UnitCCM, &strParam.M_UnitCCM);
	for (j = 0; j < CAM20_AUTO_NUM; j++)
		hsv2_unit_from_iq(&sHsv2->stAuto_UnitCCM[j], &strParam.A_UnitCCM[j]);
	return 0;
}

static inline void rgbir_to_iq(RGBIR_PARA *d, const MS_CAM20_RGBIR_ATTR_S *s)
{
	d->u8IrPosType = s->u8IrPosType;
	d->bRemovelEn = (bool)s->bRemovelEn;
	COPY(d->Ratio_R, s->Ratio_R);
	COPY(d->Ratio_G, s->Ratio_G);
	COPY(d->Ratio_B, s->Ratio_B);
}

static inline void rgbir_from_iq(MS_CAM20_RGBIR_ATTR_S *d, const RGBIR_PARA *s)
{
	d->u8IrPosType = s->u8IrPosType;
	d->bRemovelEn = (MS_CAM_BOOL)s->bRemovelEn;
	COPY(d->Ratio_R, s->Ratio_R);
	COPY(d->Ratio_G, s->Ratio_G);
	COPY(d->Ratio_B, s->Ratio_B);
}

MS_CAM_S32 MS_CAM20_SetRGBIR(MS_CAM20_RGBIR_TYPE *sRGBIR)
{
	IQAPI20_RGBIR strParam;
	iq_handle_t *iq = strCameraInfo.pIqHandle;

	if (!IQ_OK())
		return -1;
	TO_IQ(&strParam, sRGBIR, rgbir_to_iq);
	COPY(iq->u2IRindexThrd, sRGBIR->u2IRindexThrd);
	iq->bAutoDayNightSwitch = (bool)sRGBIR->bAutoDayNightSwitch;
	iq->i4AutoDayNightSwitch_BV_Thrd = sRGBIR->i4BV_Thrd;
	iq->i4AutoDayNightSwitch_AWB_ref_Thrd = sRGBIR->i4AWB_ref_Thrd;
	iq->u2AutoDayNightSwitch_BV_Stable = sRGBIR->u2BVStable;
	iq->u2AutoDayNightSwitch_Count_Stable = sRGBIR->u2CountStable;
	return IQ_CALL(SETRGBIR, &strParam);
}

MS_CAM_S32 MS_CAM20_GetRGBIR(MS_CAM20_RGBIR_TYPE *sRGBIR)
{
	IQAPI20_RGBIR strParam;
	iq_handle_t *iq;

	if (!IQ_OK())
		return -1;
	IQ_CALL(GETRGBIR, &strParam);
	FROM_IQ(sRGBIR, &strParam, rgbir_from_iq);
	iq = strCameraInfo.pIqHandle;
	COPY(sRGBIR->u2IRindexThrd, iq->u2IRindexThrd);
	sRGBIR->bAutoDayNightSwitch = (MS_CAM_BOOL)iq->bAutoDayNightSwitch;
	sRGBIR->i4BV_Thrd = iq->i4AutoDayNightSwitch_BV_Thrd;
	sRGBIR->i4AWB_ref_Thrd = iq->i4AutoDayNightSwitch_AWB_ref_Thrd;
	sRGBIR->u2BVStable = iq->u2AutoDayNightSwitch_BV_Stable;
	sRGBIR->u2CountStable = iq->u2AutoDayNightSwitch_Count_Stable;
	return 0;
}

static inline void fpn_to_iq(FPN_PARA *d, const MS_CAM20_FPN_ATTR_S *s)
{
	d->u16Start_X = s->Start_X;
	d->u16Start_Y = s->Start_Y;
	d->u16Width = s->Width;
	d->u8Height = s->Height;
	d->u16Pre_Offset = s->Pre_Offset;
	d->u8Pre_Offset_Sign = s->Pre_Offset_Sign;
	d->u16Diff_TH = s->Diff_TH;
	d->u16Cmp_Ratio = s->Cmp_Ratio;
	d->u8Frame_Num = s->Frame_Num;
	d->u8SW_Offset_En = s->SW_Offset_En;
	d->u16SW_Cmp_Ratio = s->SW_Cmp_Ratio;
}

static inline void fpn_from_iq(MS_CAM20_FPN_ATTR_S *d, const FPN_PARA *s)
{
	d->Start_X = s->u16Start_X;
	d->Start_Y = s->u16Start_Y;
	d->Width = s->u16Width;
	d->Height = s->u8Height;
	d->Pre_Offset = s->u16Pre_Offset;
	d->Pre_Offset_Sign = s->u8Pre_Offset_Sign;
	d->Diff_TH = s->u16Diff_TH;
	d->Cmp_Ratio = s->u16Cmp_Ratio;
	d->Frame_Num = s->u8Frame_Num;
	d->SW_Offset_En = s->u8SW_Offset_En;
	d->SW_Cmp_Ratio = s->u16SW_Cmp_Ratio;
}

MS_CAM_S32 MS_CAM20_SetFPN(MS_CAM20_FPN_TYPE *sFPN)
{
	static IQAPI20_FPN strParam;

	if (!IQ_OK())
		return -1;
	TO_IQ(&strParam, sFPN, fpn_to_iq);
	return IQ_CALL(SETFPN, &strParam);
}

MS_CAM_S32 MS_CAM20_GetFPN(MS_CAM20_FPN_TYPE *sFPN)
{
	IQAPI20_FPN strParam;

	if (!IQ_OK())
		return -1;
	IQ_CALL(GETFPN, &strParam);
	FROM_IQ(sFPN, &strParam, fpn_from_iq);
	return 0;
}

static inline void bdnr_to_iq(BDNR_PARA *d, const MS_CAM20_BDNR_ATTR_S *s)
{
	d->u8DNR_Gain = s->DNR_Gain;
	COPY(d->u8DNR_TBL_Y, s->DNR_TBL_Y);
	COPY(d->u8DNR_TBL_Luma, s->DNR_TBL_Luma);
}

static inline void bdnr_from_iq(MS_CAM20_BDNR_ATTR_S *d, const BDNR_PARA *s)
{
	d->DNR_Gain = s->u8DNR_Gain;
	COPY(d->DNR_TBL_Y, s->u8DNR_TBL_Y);
	COPY(d->DNR_TBL_Luma, s->u8DNR_TBL_Luma);
}

MS_CAM_S32 MS_CAM20_SetBDNR(MS_CAM20_BDNR_TYPE *sBDNR)
{
	static IQAPI20_BDNR strParam;

	if (!IQ_OK())
		return -1;
	TO_IQ(&strParam, sBDNR, bdnr_to_iq);
	return IQ_CALL(SETBDNR, &strParam);
}

MS_CAM_S32 MS_CAM20_GetBDNR(MS_CAM20_BDNR_TYPE *sBDNR)
{
	IQAPI20_BDNR strParam;

	if (!IQ_OK())
		return -1;
	IQ_CALL(GETBDNR, &strParam);
	FROM_IQ(sBDNR, &strParam, bdnr_from_iq);
	return 0;
}

static inline void hdr_to_iq(HDR16to12_PARA *d, const MS_CAM20_HDR16to12_ATTR_S *s)
{
	d->u16R_OFST = s->R_OFST;
	d->u16G_OFST = s->G_OFST;
	d->u16B_OFST = s->B_OFST;
	d->u16STR = s->STR;
}

static inline void hdr_from_iq(MS_CAM20_HDR16to12_ATTR_S *d, const HDR16to12_PARA *s)
{
	d->R_OFST = s->u16R_OFST;
	d->G_OFST = s->u16G_OFST;
	d->B_OFST = s->u16B_OFST;
	d->STR = s->u16STR;
}

MS_CAM_S32 MS_CAM20_SetHDR16to12(MS_CAM20_HDR16to12_TYPE *sHDR16to12)
{
	static IQAPI20_HDR16to12 strParam;

	if (!IQ_OK())
		return -1;
	TO_IQ(&strParam, sHDR16to12, hdr_to_iq);
	return IQ_CALL(SETHDR16to12, &strParam);
}

MS_CAM_S32 MS_CAM20_GetHDR16to12(MS_CAM20_HDR16to12_TYPE *sHDR16to12)
{
	IQAPI20_HDR16to12 strParam;

	if (!IQ_OK())
		return -1;
	IQ_CALL(GETHDR16to12, &strParam);
	FROM_IQ(sHDR16to12, &strParam, hdr_from_iq);
	return 0;
}

MS_CAM_S32 MS_CAM20_SetCOLORTRANS(MS_CAM20_COLORTRANS_TYPE *sCOLORTRANS)
{
	static IQAPI20_COLORTRANS strParam;

	if (!IQ_OK())
		return -1;
	strParam.APIen = (bool)sCOLORTRANS->bEnable;
	strParam.paraAPI_M.paraAPI.u16Y_OFST = sCOLORTRANS->stManual.paraAPI.Y_OFST;
	strParam.paraAPI_M.paraAPI.u16U_OFST = sCOLORTRANS->stManual.paraAPI.U_OFST;
	strParam.paraAPI_M.paraAPI.u16V_OFST = sCOLORTRANS->stManual.paraAPI.V_OFST;
	COPY(strParam.paraAPI_M.paraAPI.u16Matrix, sCOLORTRANS->stManual.paraAPI.Matrix);
	return IQ_CALL(SETCOLORTRANS, &strParam);
}

MS_CAM_S32 MS_CAM20_GetCOLORTRANS(MS_CAM20_COLORTRANS_TYPE *sCOLORTRANS)
{
	IQAPI20_COLORTRANS strParam;

	if (!IQ_OK())
		return -1;
	IQ_CALL(GETCOLORTRANS, &strParam);
	sCOLORTRANS->bEnable = (MS_CAM_BOOL)strParam.APIen;
	sCOLORTRANS->stManual.paraAPI.Y_OFST = strParam.paraAPI_M.paraAPI.u16Y_OFST;
	sCOLORTRANS->stManual.paraAPI.U_OFST = strParam.paraAPI_M.paraAPI.u16U_OFST;
	sCOLORTRANS->stManual.paraAPI.V_OFST = strParam.paraAPI_M.paraAPI.u16V_OFST;
	COPY(sCOLORTRANS->stManual.paraAPI.Matrix, strParam.paraAPI_M.paraAPI.u16Matrix);
	return 0;
}

MS_CAM_S32 MS_CAM_SetAPIBypassMode(MS_CAM_API_ID APIind, MS_CAM_BypassMode mode)
{
	MS_CAM20_COLORTOGRAY ColorToGray;
	int ret;

	if (!IQ_OK())
		return -1;
	if (customer_awb())
		return IQ_CALL(SETBypassMode, (IQAPI20_ENUM)APIind, (IQAPI_BypassMode)mode);

	if (APIind == MS_API20_CTG && mode == MS_Bypass_ON)
		restore_white_balance();
	ret = IQ_CALL(SETBypassMode, (IQAPI20_ENUM)APIind, (IQAPI_BypassMode)mode);
	if (APIind == MS_API20_CTG && mode == MS_Bypass_OFF) {
		MS_CAM20_GetColorToGray(&ColorToGray);
		MS_CAM20_SetColorToGray(&ColorToGray);
	}
	return ret;
}

MS_CAM_S32 MS_CAM_GetAPIBypassMode(MS_CAM_API_ID APIind, MS_CAM_BypassMode *mode)
{
	IQAPI_BypassMode bMode;

	if (!IQ_OK())
		return -1;
	IQ_CALL(GETBypassMode, (IQAPI20_ENUM)APIind, &bMode);
	*mode = (MS_CAM_BypassMode)bMode;
	return 0;
}
