#include "camera_priv.h"

#define IQ_OK() HANDLE_OK(strCameraInfo.pIqHandle, "IQ")
#define IQ_CALL(func, ...) strCameraInfo.pIqHandle->pIQ_##func(strCameraInfo.pIqHandle, ##__VA_ARGS__)

#define AF_WIN_NUM 10
#define AF_WIN_MAX 1023
#define AF_WIN_MIN_START 2

/* Interfaces this chip does not have: some report success, the others an error. */
#define API_IGNORED(func, type) MS_CAM_S32 func(type arg) { return 0; }
#define API_UNSUPPORTED(func, type) MS_CAM_S32 func(type arg) { return -1; }

API_IGNORED(MS_CAM_SetScale, MS_CAM_SCALEFACTORTYPE *)
API_IGNORED(MS_CAM_GetScale, MS_CAM_SCALEFACTORTYPE *)
API_IGNORED(MS_CAM_SetFrameStabilisation, MS_CAM_FRAMESTABTYPE *)
API_IGNORED(MS_CAM_GetFrameStabilisation, MS_CAM_FRAMESTABTYPE *)
API_IGNORED(MS_CAM_SetOutputPosition, MS_CAM_POINTTYPE *)
API_IGNORED(MS_CAM_GetOutputPosition, MS_CAM_POINTTYPE *)
API_IGNORED(MS_CAM_SetInputCrop, MS_CAM_RECTTYPE *)
API_IGNORED(MS_CAM_GetInputCrop, MS_CAM_RECTTYPE *)
API_IGNORED(MS_CAM_SetOutputCrop, MS_CAM_RECTTYPE *)
API_IGNORED(MS_CAM_GetOutputCrop, MS_CAM_RECTTYPE *)
API_IGNORED(MS_CAM_SetOpticalZoom, MS_CAM_SCALEFACTORTYPE *)
API_IGNORED(MS_CAM_GetOpticalZoom, MS_CAM_SCALEFACTORTYPE *)
API_IGNORED(MS_CAM_SetDigitalZoom, MS_CAM_SCALEFACTORTYPE *)
API_IGNORED(MS_CAM_GetDigitalZoom, MS_CAM_SCALEFACTORTYPE *)
API_IGNORED(MS_CAM_SetExclusionRect, MS_CAM_RECTTYPE *)
API_IGNORED(MS_CAM_GetExclusionRect, MS_CAM_RECTTYPE *)
API_IGNORED(MS_CAM_SetDithering, MS_CAM_DITHERTYPE *)
API_IGNORED(MS_CAM_GetDithering, MS_CAM_DITHERTYPE *)
API_IGNORED(MS_CAM_SetAEShutter, MS_CAM_SHUTTER *)
API_IGNORED(MS_CAM_GetAEShutter, MS_CAM_SHUTTER *)
API_IGNORED(MS_CAM_SetOuputSize, MS_FRAMESIZETYPE *)
API_IGNORED(MS_CAM_GetOuputSize, MS_FRAMESIZETYPE *)
API_IGNORED(MS_CAM_SetFocusRegion, MS_CAM_FOCUSREGIONTYPE *)
API_IGNORED(MS_CAM_GetFocusRegion, MS_CAM_FOCUSREGIONTYPE *)
API_IGNORED(MS_CAM_SetFocusStatus, MS_CAM_FOCUSSTATUSTYPE *)
API_IGNORED(MS_CAM_GetFocusStatus, MS_CAM_FOCUSSTATUSTYPE *)
API_IGNORED(MS_CAM_SetHue, MS_CAM_S32)
API_IGNORED(MS_CAM_GetHue, MS_CAM_S32 *)
API_IGNORED(MS_CAM_SetBacklightCompensation, MS_CAM_BOOL)
API_IGNORED(MS_CAM_GetBacklightCompensation, MS_CAM_BOOL *)

API_UNSUPPORTED(MS_CAM_SetColorEnhancement, MS_CAM_COLORENHANCEMENTTYPE *)
API_UNSUPPORTED(MS_CAM_GetColorEnhancement, MS_CAM_COLORENHANCEMENTTYPE *)
API_UNSUPPORTED(MS_CAM_SetContrast, MS_CAM_CONTRASTTYPE *)
API_UNSUPPORTED(MS_CAM_GetContrast, MS_CAM_CONTRASTTYPE *)
API_UNSUPPORTED(MS_CAM_SetBrightness, MS_CAM_BRIGHTNESSTYPE *)
API_UNSUPPORTED(MS_CAM_GetBrightness, MS_CAM_BRIGHTNESSTYPE *)
API_UNSUPPORTED(MS_CAM_SetGammaLUT, MS_CAM_GAMMA_LUT_TYPE *)
API_UNSUPPORTED(MS_CAM_GetGammaLUT, MS_CAM_GAMMA_LUT_TYPE *)
API_UNSUPPORTED(MS_CAM_SetSaturation, MS_CAM_SATURATIONTYPE *)
API_UNSUPPORTED(MS_CAM_GetSaturation, MS_CAM_SATURATIONTYPE *)
API_UNSUPPORTED(MS_CAM_SetLightness, MS_CAM_LIGHTNESSTYPE *)
API_UNSUPPORTED(MS_CAM_GetLightness, MS_CAM_LIGHTNESSTYPE *)
API_UNSUPPORTED(MS_CAM_SetSharpness, MS_CAM_SHARPNESS_TYPE *)
API_UNSUPPORTED(MS_CAM_GetSharpness, MS_CAM_SHARPNESS_TYPE *)
API_UNSUPPORTED(MS_CAM_SetDefog, MS_CAM_DEFOGTYPE *)
API_UNSUPPORTED(MS_CAM_GetDefog, MS_CAM_DEFOGTYPE *)
API_UNSUPPORTED(MS_CAM_SetDRC, MS_CAM_DRCTYPE *)
API_UNSUPPORTED(MS_CAM_GetDRC, MS_CAM_DRCTYPE *)
API_UNSUPPORTED(MS_SetRGBmatrix, MS_CAM_RGBMARIX_TYPE *)
API_UNSUPPORTED(MS_GetRGBmatrix, MS_CAM_RGBMARIX_TYPE *)
API_UNSUPPORTED(MS_SetFalseColor, MS_CAM_FALSECOLOR_TYPE *)
API_UNSUPPORTED(MS_GetFalseColor, MS_CAM_FALSECOLOR_TYPE *)
API_UNSUPPORTED(MS_SetNR3D, MS_CAM_NR3D_TYPE *)
API_UNSUPPORTED(MS_GetNR3D, MS_CAM_NR3D_TYPE *)
API_UNSUPPORTED(MS_SetNR2D, MS_CAM_NR2D_TYPE *)
API_UNSUPPORTED(MS_GetNR2D, MS_CAM_NR2D_TYPE *)
API_UNSUPPORTED(MS_SetCrossTalk, MS_CAM_CROSSTALK_TYPE *)
API_UNSUPPORTED(MS_GetCrossTalk, MS_CAM_CROSSTALK_TYPE *)
API_UNSUPPORTED(MS_SetOBC, MS_CAM_OBC_TYPE *)
API_UNSUPPORTED(MS_GetOBC, MS_CAM_OBC_TYPE *)
API_UNSUPPORTED(MS_SetCSA, MS_CAM_CSA_TYPE *)
API_UNSUPPORTED(MS_GetCSA, MS_CAM_CSA_TYPE *)

MS_CAM_S32 MS_CAM_SetColorFormatConversion(MS_CAM_COLORCONVERSIONTYPE *ColorConversionType)
{
	if (!IQ_OK())
		return -1;
	return IQ_CALL(SetUVmatrix, (u32 *)ColorConversionType->xColorMatrix, (u32 *)ColorConversionType->xColorOffset);
}

MS_CAM_S32 MS_CAM_GetColorFormatConversion(MS_CAM_COLORCONVERSIONTYPE *ColorConversionType)
{
	if (!IQ_OK())
		return -1;
	return IQ_CALL(GetUVmatrix, (u32 *)ColorConversionType->xColorMatrix, (u32 *)ColorConversionType->xColorOffset);
}

MS_CAM_S32 MS_CAM20_GetIQVersionInfo(MS_CAM_U16 *Major, MS_CAM_U16 *Minor)
{
	if (!IQ_OK())
		return 6;
	IQ_CALL(GetAPIVersion, Major, Minor);
	return 0;
}

MS_CAM_S32 MS_CAM20_GetIQParaInitStatus(MS_CAM_U8 *Flag)
{
	if (!IQ_OK())
		return 6;
	IQ_CALL(GetIQParaInitStatus, Flag);
	return 0;
}

/* Both hand over the address of the pointer, not the pointer: SigmaStar's mistake. */
MS_CAM_S32 MS_CAM20_SetIQParaInter(MS_CAM_U8 *Sel)
{
	if (!IQ_OK())
		return 6;
	IQ_CALL(SetIQParaInter, (u8 *)&Sel);
	return 0;
}

MS_CAM_S32 MS_CAM20_GetIQParaInter(MS_CAM_U8 *Sel)
{
	if (!IQ_OK())
		return 6;
	IQ_CALL(GetIQParaInter, (u8 *)&Sel);
	return 0;
}

MS_CAM_S32 MS_CAM_SetGamma(MS_CAM_GAMMATYPE *GamaType)
{
	if (!IQ_OK())
		return -1;
	return IQ_CALL(SetGamma, GamaType->nGamma);
}

MS_CAM_S32 MS_CAM_GetGamma(MS_CAM_GAMMATYPE *GamaType)
{
	if (!IQ_OK())
		return -1;
	return IQ_CALL(GetGamma, (int *)&GamaType->nGamma);
}

MS_CAM_S32 MS_CAM_GetLinearityLUT(MS_CAM_GAMMA_LUT_TYPE *GamaLutType)
{
	if (!IQ_OK())
		return -1;
	return IQ_CALL(GetLINEARLUT, GamaLutType->nLutR, GamaLutType->nLutG, GamaLutType->nLutB);
}

MS_CAM_S32 MS_CAM20_SetDefog(MS_CAM20_DEFOGTYPE *attr)
{
	if (!IQ_OK())
		return -1;
	return IQ_CALL(SetDefog, attr->nEnable, attr->nMode, attr->uManualLevel, attr->nAutoLevel);
}

MS_CAM_S32 MS_CAM20_GetDefog(MS_CAM20_DEFOGTYPE *attr)
{
	if (!IQ_OK())
		return -1;
	return IQ_CALL(GetDefog, &attr->nEnable, &attr->nMode, &attr->uManualLevel, &attr->nAutoLevel);
}

MS_CAM_S32 MS_CAM20_SetDRC(MS_CAM20_DRCTYPE *attr)
{
	if (!IQ_OK())
		return -1;
	return IQ_CALL(SetDRC, attr->bEnable, attr->u32WhiteLevel, attr->u32BlackLevel, attr->u32Asymmetry,
		       attr->u32BrigntEnhance, attr->eMode, attr->u32ManualLevel, attr->u32AutoLevel);
}

MS_CAM_S32 MS_CAM20_GetDRC(MS_CAM20_DRCTYPE *attr)
{
	if (!IQ_OK())
		return -1;
	return IQ_CALL(GetDRC, &attr->bEnable, (MS_U32 *)&attr->u32WhiteLevel, (MS_U32 *)&attr->u32BlackLevel,
		       (MS_U32 *)&attr->u32Asymmetry, (MS_U32 *)&attr->u32BrigntEnhance, (MS_U32 *)&attr->eMode,
		       (MS_U32 *)&attr->u32ManualLevel, (MS_U32 *)&attr->u32AutoLevel);
}

MS_CAM_S32 MS_CAM20_GetYUVHisto(MS_CAM20_YUVHISTOTYPE *attr)
{
	if (!IQ_OK())
		return -1;
	return IQ_CALL(GetYUVHisto, attr->u16YUVHistogram);
}

MS_CAM_S32 MS_SetColorTone(MS_CAM_COLOR_TONE_TYPE *eColorTone)
{
	if (!IQ_OK())
		return -1;
	return IQ_CALL(SetColorTone, (int *)eColorTone->clorTonLevel);
}

MS_CAM_S32 MS_GetColorTone(MS_CAM_COLOR_TONE_TYPE *eColorTone)
{
	if (!IQ_OK())
		return -1;
	return IQ_CALL(GetColorTone, (int *)eColorTone->clorTonLevel);
}

MS_CAM_S32 MS_SetDynamicDP(MS_CAM_DYNAMIC_DP_TYPE *sDynamicDP)
{
	if (!IQ_OK())
		return -1;
	return IQ_CALL(SetDynamicDP, sDynamicDP->nDynamicDP);
}

MS_CAM_S32 MS_GetDynamicDP(MS_CAM_DYNAMIC_DP_TYPE *sDynamicDP)
{
	if (!IQ_OK())
		return -1;
	return IQ_CALL(GetDynamicDP, (int *)&sDynamicDP->nDynamicDP);
}

MS_CAM_S32 MS_GetOBCCALIB(MS_CAM_OBC4Ch_TYPE *sOBC)
{
	if (!IQ_OK())
		return -1;
	return IQ_CALL(GetOBCCALIB, sOBC->nOBC4Ch);
}

MS_CAM_S32 MS_CAM_GetLSC(MS_CAM_LSC_TYPE *sLsc)
{
	unsigned char enable;
	int ret;

	if (!IQ_OK())
		return -1;
	ret = IQ_CALL(GetALSC, &enable, sLsc->table_r, sLsc->table_g, sLsc->table_b);
	sLsc->enable = enable;
	return ret;
}

MS_CAM_S32 MS_CAM_SetLSC(MS_CAM_LSC_TYPE *sLsc)
{
	if (!IQ_OK())
		return -1;
	return IQ_CALL(SetALSC, sLsc->enable, sLsc->table_r, sLsc->table_g, sLsc->table_b);
}

MS_CAM_S32 MS_CAM_SetIQMode(MS_CAM_IQ_PARA_MODE ParaModInd)
{
	if (!IQ_OK())
		return -1;
	return IQ_CALL(SetParaMode, ParaModInd);
}

MS_CAM_S32 MS_CAM_GetIQMode(MS_CAM_IQ_PARA_MODE *ParaModInd)
{
	if (!IQ_OK())
		return -1;
	return IQ_CALL(GetParaMode, ParaModInd);
}

MS_CAM_S32 MS_CAM_SetApiMode(MS_CAM_IQ_API_MODE ApiModInd)
{
	if (!IQ_OK())
		return -1;
	return IQ_CALL(SetApiMode, ApiModInd);
}

MS_CAM_S32 MS_CAM_GetApiMode(MS_CAM_IQ_API_MODE *ApiModInd)
{
	if (!IQ_OK())
		return -1;
	return IQ_CALL(GetApiMode, ApiModInd);
}

MS_CAM_S32 MS_CAM_GetIQind(MS_CAM_U8 *iqind)
{
	if (!IQ_OK())
		return -1;
	return IQ_CALL(GetIsoInd, iqind);
}

MS_CAM_S32 MS_CAM_SetAFWindow(MS_CAM_AF_WIN AFWin, int Win_id)
{
	ISP_AF_WIN win;

	if (!HANDLE_OK(strCameraInfo.pIspHalHandle, "ISP HAL"))
		return -1;
	if (Win_id < 0 || Win_id >= AF_WIN_NUM)
		return -1;
	if (AFWin.end_x > AF_WIN_MAX) {
		AFWin.end_x = AF_WIN_MAX;
		puts("af win over range!!");
	}
	if (AFWin.end_y > AF_WIN_MAX) {
		AFWin.end_y = AF_WIN_MAX;
		puts("af win over range!!");
	}
	if (AFWin.start_x >= AFWin.end_x || AFWin.start_y >= AFWin.end_y)
		return -1;

	/* The caller's window is in 1/1024 of the picture. */
	win.x_start = AFWin.start_x * strCameraInfo.pSupportRes->width >> 10;
	win.y_start = AFWin.start_y * strCameraInfo.pSupportRes->height >> 10;
	win.x_end = AFWin.end_x * strCameraInfo.pSupportRes->width >> 10;
	win.y_end = AFWin.end_y * strCameraInfo.pSupportRes->height >> 10;
	if (win.x_start < AF_WIN_MIN_START)
		win.x_start = AF_WIN_MIN_START;
	if (win.y_start < AF_WIN_MIN_START)
		win.y_start = AF_WIN_MIN_START;
	strCameraInfo.Afwin_start_x[Win_id] = AFWin.start_x;
	strCameraInfo.Afwin_start_y[Win_id] = AFWin.start_y;
	strCameraInfo.Afwin_end_x[Win_id] = AFWin.end_x;
	strCameraInfo.Afwin_end_y[Win_id] = AFWin.end_y;
	return strCameraInfo.pIspHalHandle->pHal_AF_SetWins(strCameraInfo.pIspHalHandle, win, Win_id);
}

MS_CAM_S32 MS_CAM_GetAFWindow(MS_CAM_AF_WIN *AFWin, int Win_id)
{
	if (!HANDLE_OK(strCameraInfo.pIspHalHandle, "ISP HAL"))
		return -1;
	if (Win_id < 0 || Win_id >= AF_WIN_NUM)
		return -1;
	AFWin->start_x = strCameraInfo.Afwin_start_x[Win_id];
	AFWin->start_y = strCameraInfo.Afwin_start_y[Win_id];
	AFWin->end_x = strCameraInfo.Afwin_end_x[Win_id];
	AFWin->end_y = strCameraInfo.Afwin_end_y[Win_id];
	return 0;
}

MS_CAM_S32 MS_CAM_QueryAFInfo(MS_CAM_AF_INFO *AFInfo)
{
	if (!HANDLE_OK(strCameraInfo.pIspHalHandle, "ISP HAL"))
		return -1;
	strCameraInfo.pIspHalHandle->pHal_WaitVEndSR(strCameraInfo.pIspHalHandle, 1000);
	strCameraInfo.pIspHalHandle->pHal_AF_GetStats(strCameraInfo.pIspHalHandle, (ISP_AF_STATS *)AFInfo, 0);
	return 0;
}

MS_CAM_S32 MS_CAM_SetAFAttr(MS_CAM_AF_ATTR AFAttr)
{
	if (!HANDLE_OK(strCameraInfo.pIspHalHandle, "ISP HAL"))
		return -1;
	strCameraInfo.pIspHalHandle->pHal_AF_StatsEnable(strCameraInfo.pIspHalHandle, AFAttr.af_statistic_en);
	return 0;
}

#define AF_FILTER_COPY(d, s) do { \
	(d)->iir1_a0 = (s)->iir1_a0; \
	(d)->iir1_a1 = (s)->iir1_a1; \
	(d)->iir1_a2 = (s)->iir1_a2; \
	(d)->iir1_b1 = (s)->iir1_b1; \
	(d)->iir1_b2 = (s)->iir1_b2; \
	(d)->iir1_1st_low_clip = (s)->iir1_1st_low_clip; \
	(d)->iir1_1st_high_clip = (s)->iir1_1st_high_clip; \
	(d)->iir1_2nd_low_clip = (s)->iir1_2nd_low_clip; \
	(d)->iir1_2nd_high_clip = (s)->iir1_2nd_high_clip; \
	(d)->iir2_a0 = (s)->iir2_a0; \
	(d)->iir2_a1 = (s)->iir2_a1; \
	(d)->iir2_a2 = (s)->iir2_a2; \
	(d)->iir2_b1 = (s)->iir2_b1; \
	(d)->iir2_b2 = (s)->iir2_b2; \
	(d)->iir2_1st_low_clip = (s)->iir2_1st_low_clip; \
	(d)->iir2_1st_high_clip = (s)->iir2_1st_high_clip; \
	(d)->iir2_2nd_low_clip = (s)->iir2_2nd_low_clip; \
	(d)->iir2_2nd_high_clip = (s)->iir2_2nd_high_clip; \
} while (0)

MS_CAM_S32 MS_CAM_SetAFFilter(MS_CAM_AF_FILTER_ATTR AFAttr)
{
	ISP_AF_FILTER_ATTR attr;

	if (!HANDLE_OK(strCameraInfo.pIspHalHandle, "ISP HAL"))
		return -1;
	AF_FILTER_COPY(&attr, &AFAttr);
	strCameraInfo.pIspHalHandle->pHal_AF_SetFilterAttr(strCameraInfo.pIspHalHandle, attr);
	return 0;
}

MS_CAM_S32 MS_CAM_GetAFFilter(MS_CAM_AF_FILTER_ATTR *AFAttr)
{
	ISP_AF_FILTER_ATTR attr;

	if (!HANDLE_OK(strCameraInfo.pIspHalHandle, "ISP HAL"))
		return -1;
	strCameraInfo.pIspHalHandle->pHal_AF_GetFilterAttr(strCameraInfo.pIspHalHandle, &attr);
	AF_FILTER_COPY(AFAttr, &attr);
	return 0;
}
