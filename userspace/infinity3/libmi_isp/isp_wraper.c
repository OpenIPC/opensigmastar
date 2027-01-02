#include <dlfcn.h>
#include <string.h>

#include "isp_wraper.h"
#include "mi_common_debug.h"

/* libcamera is opened at the first call; its functions are used through this table */

__typeof__(MS_IQ_ERR_CODE) MS_IQ_ERR_CODE;
static IspWraperContext IspWraperContest;

#define LOAD_FUNC(name) do { \
	IspWraperContest.name = dlsym(IspWraperContest.IspLibHandle, #name); \
	if (IspWraperContest.name == NULL) \
		LOG_ERROR(DBG_MODULE_WRAPER, " %s: dlsym " #name " failed, %s\n", __func__, dlerror()); \
} while (0)

#define GET_CONTEXT(action) do { \
	ctxt = _IspWraper_GetContext(); \
	if (ctxt == NULL) { \
		LOG_ERROR(DBG_MODULE_WRAPER, " %s: " action " isp interface failed\n", __func__); \
		return -1; \
	} \
} while (0)

#define CHECK_FUNC(name) do { \
	if (ctxt->name == NULL) { \
		LOG_ERROR(DBG_MODULE_WRAPER, "not support %s now.\n", __func__); \
		return -1; \
	} \
} while (0)

static BOOL _IspWraper_Init(void)
{
	if (IspWraperContest.loaded == TRUE)
		return TRUE;

	IspWraperContest.IspLibHandle = dlopen("libcamera.so", RTLD_NOW);
	if (IspWraperContest.IspLibHandle == NULL) {
		LOG_ERROR(DBG_MODULE_WRAPER, " %s: load libcamera.so error \n", __func__);
		return FALSE;
	}

	LOAD_FUNC(MS_CAM20_GetIQParaInitStatus);
	LOAD_FUNC(MS_CAM_GetLinearityLUT);
	LOAD_FUNC(MS_GetOBCCALIB);
	LOAD_FUNC(MS_CAM_SetAFWindow);
	LOAD_FUNC(MS_CAM_GetAFWindow);
	LOAD_FUNC(MS_CAM_QueryAFInfo);
	LOAD_FUNC(MS_CAM_WriteI2C);
	LOAD_FUNC(MS_CAM_ReadI2C);
	LOAD_FUNC(MS_CAM_Sensor_Reset);
	LOAD_FUNC(MS_CAM_GetSensorID);
	LOAD_FUNC(MS_CAM_ISP_QuerySensorInfo);
	LOAD_FUNC(MS_CAM_Sensor_CustDefineFunction);
	LOAD_FUNC(MS_CAM_SetRotate);
	LOAD_FUNC(MS_CAM_GetRotate);
	LOAD_FUNC(MS_CAM_SetMirror);
	LOAD_FUNC(MS_CAM_GetMirror);
	LOAD_FUNC(MS_CAM_SetWhiteBalance);
	LOAD_FUNC(MS_CAM_GetWhiteBalance);
	LOAD_FUNC(MS_CAM_SetAwbSampling);
	LOAD_FUNC(MS_CAM_GetLSC);
	LOAD_FUNC(MS_CAM_SetLSC);
	LOAD_FUNC(MS_ISP_AeLibSwitch);
	LOAD_FUNC(MS_CAM_SetExposure);
	LOAD_FUNC(MS_CAM_GetExposure);
	LOAD_FUNC(MS_CAM_ISP_SetWBAttr);
	LOAD_FUNC(MS_CAM_ISP_GetWBAttr);
	LOAD_FUNC(MS_CAM_ISP_SetWBAttrEx);
	LOAD_FUNC(MS_CAM_ISP_GetWBAttrEx);
	LOAD_FUNC(MS_CAM_ISP_QueryWBInfo);
	LOAD_FUNC(MS_CAM_ISP_GetAWBHWStats);
	LOAD_FUNC(MS_CAM_ISP_SetExposureAttr);
	LOAD_FUNC(MS_CAM_ISP_GetExposureAttr);
	LOAD_FUNC(MS_CAM_ISP_SetRGBIRExposureAttr);
	LOAD_FUNC(MS_CAM_ISP_GetRGBIRExposureAttr);
	LOAD_FUNC(MS_CAM_ISP_QueryExposureInfo);
	LOAD_FUNC(MS_CAM_ISP_GetAEHWStats);
	LOAD_FUNC(MS_ISP_AeLibRegInterface);
	LOAD_FUNC(MS_ISP_AwbLibRegInterface);
	LOAD_FUNC(MS_ISP_AfLibRegInterface);
	LOAD_FUNC(MS_CAM_SetIQMode);
	LOAD_FUNC(MS_CAM_GetIQMode);
	LOAD_FUNC(MS_CAM_GetIQind);
	LOAD_FUNC(MS_CAM_ISP_SetExposureStgyProp);
	LOAD_FUNC(MS_CAM_ISP_GetExposureStgyProp);
	LOAD_FUNC(MS_CAM_SetAEWindowBlockNumber);
	LOAD_FUNC(MS_CAM_SetHistogramWindow);
	LOAD_FUNC(MS_CAM_SetAPIBypassMode);
	LOAD_FUNC(MS_CAM_GetAPIBypassMode);
	LOAD_FUNC(MS_CAM20_SetContrast);
	LOAD_FUNC(MS_CAM20_GetContrast);
	LOAD_FUNC(MS_CAM20_SetBrightness);
	LOAD_FUNC(MS_CAM20_GetBrightness);
	LOAD_FUNC(MS_CAM20_SetGammaLUT);
	LOAD_FUNC(MS_CAM20_GetGammaLUT);
	LOAD_FUNC(MS_CAM20_SetColorToGray);
	LOAD_FUNC(MS_CAM20_GetColorToGray);
	LOAD_FUNC(MS_CAM20_SetSaturation);
	LOAD_FUNC(MS_CAM20_GetSaturation);
	LOAD_FUNC(MS_CAM20_SetLightness);
	LOAD_FUNC(MS_CAM20_GetLightness);
	LOAD_FUNC(MS_CAM20_SetSharpness);
	LOAD_FUNC(MS_CAM20_GetSharpness);
	LOAD_FUNC(MS_CAM20_SetSharpness2);
	LOAD_FUNC(MS_CAM20_GetSharpness2);
	LOAD_FUNC(MS_CAM20_SetDefog);
	LOAD_FUNC(MS_CAM20_GetDefog);
	LOAD_FUNC(MS_CAM20_SetDRC);
	LOAD_FUNC(MS_CAM20_GetDRC);
	LOAD_FUNC(MS_CAM20_SetRGBmatrix);
	LOAD_FUNC(MS_CAM20_GetRGBmatrix);
	LOAD_FUNC(MS_CAM20_SetRGBmatrix2);
	LOAD_FUNC(MS_CAM20_GetRGBmatrix2);
	LOAD_FUNC(MS_CAM20_SetFalseColor);
	LOAD_FUNC(MS_CAM20_GetFalseColor);
	LOAD_FUNC(MS_CAM20_SetFalseColor2);
	LOAD_FUNC(MS_CAM20_GetFalseColor2);
	LOAD_FUNC(MS_CAM20_SetNR3D);
	LOAD_FUNC(MS_CAM20_GetNR3D);
	LOAD_FUNC(MS_CAM20_SetNRBayer);
	LOAD_FUNC(MS_CAM20_GetNRBayer);
	LOAD_FUNC(MS_CAM20_SetNRDeSpike);
	LOAD_FUNC(MS_CAM20_GetNRDeSpike);
	LOAD_FUNC(MS_CAM20_SetNRLuma);
	LOAD_FUNC(MS_CAM20_GetNRLuma);
	LOAD_FUNC(MS_CAM20_SetCrossTalk);
	LOAD_FUNC(MS_CAM20_GetCrossTalk);
	LOAD_FUNC(MS_CAM20_SetOBC);
	LOAD_FUNC(MS_CAM20_GetOBC);
	LOAD_FUNC(MS_CAM20_SetCSA);
	LOAD_FUNC(MS_CAM20_GetCSA);
	LOAD_FUNC(MS_CAM20_SetYUVGammaLUT);
	LOAD_FUNC(MS_CAM20_GetYUVGammaLUT);
	LOAD_FUNC(MS_CAM20_SetWDR);
	LOAD_FUNC(MS_CAM20_GetWDR);
	LOAD_FUNC(MS_CAM20_SetHSV);
	LOAD_FUNC(MS_CAM20_GetHSV);
	LOAD_FUNC(MS_CAM20_SetHSV2);
	LOAD_FUNC(MS_CAM20_GetHSV2);
	LOAD_FUNC(MS_CAM20_SetRGBIR);
	LOAD_FUNC(MS_CAM20_GetRGBIR);
	LOAD_FUNC(MS_CAM20_SetDynamicDP);
	LOAD_FUNC(MS_CAM20_GetDynamicDP);
	LOAD_FUNC(MS_CAM20_SetFPN);
	LOAD_FUNC(MS_CAM20_GetFPN);
	LOAD_FUNC(MS_CAM_SetAFFilter);
	LOAD_FUNC(MS_CAM_GetAFFilter);
	LOAD_FUNC(MS_CAM_ISP_SetWBCTCaliAttr);
	LOAD_FUNC(MS_CAM_ISP_GetWBCTCaliAttr);
	LOAD_FUNC(MS_CAM_ISP_GetAWBCTStats);
	LOAD_FUNC(MS_CALIv20_BVAV_CaliDataSize);
	LOAD_FUNC(MS_CALIv20_BVAV_Cali);
	LOAD_FUNC(MS_CALIv20_BVAV_CaliApply);
	LOAD_FUNC(MS_CALIv20_AWB_CaliDataSize);
	LOAD_FUNC(MS_CALIv20_AWB_Cali);
	LOAD_FUNC(MS_CALIv20_AWB_CaliApply);
	LOAD_FUNC(MS_CALIv20_MinGain_CaliDataSize);
	LOAD_FUNC(MS_CALIv20_MinGain_Cali);
	LOAD_FUNC(MS_CALIv20_MinGain_CaliApply);
	LOAD_FUNC(MS_CALIv20_Shutter_Linearity_CaliDataSize);
	LOAD_FUNC(MS_CALIv20_Shutter_Linearity_Cali);
	LOAD_FUNC(MS_CALIv20_Shutter_Linearity_CaliApply);
	LOAD_FUNC(MS_CALIv20_Gain_Linearity_CaliDataSize);
	LOAD_FUNC(MS_CALIv20_Gain_Linearity_Cali);
	LOAD_FUNC(MS_CALIv20_Gain_Linearity_CaliApply);
	LOAD_FUNC(MS_CALIv20_ALSC_CaliDataSize);
	LOAD_FUNC(MS_CALIv20_ALSC_Cali);
	LOAD_FUNC(MS_CALIv20_ALSC_CaliApply);
	LOAD_FUNC(MS_CALIv20_OB_CaliDataSize);
	LOAD_FUNC(MS_CALIv20_OB_Cali);
	LOAD_FUNC(MS_CALIv20_OB_CaliApply);
	LOAD_FUNC(MS_CALIv20_SDC_CaliDataSize);
	LOAD_FUNC(MS_CALIv20_SDC_Cali);
	LOAD_FUNC(MS_CALIv20_SDC_CaliApply);
	LOAD_FUNC(MS_CALIv20_FPN_CaliDataSize);
	LOAD_FUNC(MS_CALIv20_FPN_Cali);
	LOAD_FUNC(MS_CALIv20_FPN_CaliApply);
	LOAD_FUNC(MS_CAM20_GetIQVersionInfo);
	LOAD_FUNC(MS_CAM_ISP_Regist_ApertureCallBack);
	LOAD_FUNC(MS_CAM_ISP_WaitFrameSync);
	LOAD_FUNC(MS_CAM20_SetBDNR);
	LOAD_FUNC(MS_CAM20_GetBDNR);
	LOAD_FUNC(MS_CAM20_SetHDR16to12);
	LOAD_FUNC(MS_CAM20_GetHDR16to12);
	LOAD_FUNC(MS_CAM20_SetCOLORTRANS);
	LOAD_FUNC(MS_CAM20_GetCOLORTRANS);
	LOAD_FUNC(MS_CAM20_GetYUVHisto);

	IspWraperContest.loaded = TRUE;
	LOG_DEBUG(DBG_MODULE_WRAPER, " %s: success\n", __func__);

	return TRUE;
}

S32 ISP_Wraper_deinit(void)
{
	if (IspWraperContest.loaded != TRUE)
		return 0;

	if (IspWraperContest.IspLibHandle != NULL)
		dlclose(IspWraperContest.IspLibHandle);
	memset(&IspWraperContest, 0, sizeof(IspWraperContest));

	return 0;
}

S32 ISP_Wraper_init(void)
{
	LOG_INFO(DBG_MODULE_ISP, "%s\n", __func__);
	if (IspWraperContest.loaded == FALSE) {
		if (_IspWraper_Init() == FALSE)
			return -1;
		else
			return 0;
	}

	return 0;
}

static IspWraperContext *_IspWraper_GetContext(void)
{
	if (IspWraperContest.loaded == FALSE && _IspWraper_Init() == FALSE)
		return NULL;

	return &IspWraperContest;
}

 S32 ISP_Wraper_MS_CAM_GetLinearityLUT(MS_CAM_GAMMA_LUT_TYPE *GamaLutType)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("set");
	CHECK_FUNC(MS_CAM_GetLinearityLUT);

	return ctxt->MS_CAM_GetLinearityLUT(GamaLutType);
}

 S32 ISP_Wraper_MS_GetOBCCALIB(MS_CAM_OBC4Ch_TYPE *sOBC)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("set");
	CHECK_FUNC(MS_GetOBCCALIB);

	return ctxt->MS_GetOBCCALIB(sOBC);
}

 S32 ISP_Wraper_MS_CAM_SetAFWindow(MS_CAM_AF_WIN AFWin, int Win_id)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("set");
	CHECK_FUNC(MS_CAM_SetAFWindow);

	return ctxt->MS_CAM_SetAFWindow(AFWin, Win_id);
}

 S32 ISP_Wraper_MS_CAM_GetAFWindow(MS_CAM_AF_WIN *AFWin, int Win_id)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("set");
	CHECK_FUNC(MS_CAM_GetAFWindow);

	return ctxt->MS_CAM_GetAFWindow(AFWin, Win_id);
}

 S32 ISP_Wraper_MS_CAM_QueryAFInfo(MS_CAM_AF_INFO *AFInfo)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("set");
	CHECK_FUNC(MS_CAM_QueryAFInfo);

	return ctxt->MS_CAM_QueryAFInfo(AFInfo);
}

 S32 ISP_Wraper_MS_CAM_ISP_SetExposureStgyProp(U32 u4Strength, U32 u4Sensitivity)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("set");
	CHECK_FUNC(MS_CAM_ISP_SetExposureStgyProp);

	return ctxt->MS_CAM_ISP_SetExposureStgyProp(u4Strength, u4Sensitivity);
}

 S32 ISP_Wraper_MS_CAM_ISP_GetExposureStgyProp(U32 *u4Strength, U32 *u4Sensitivity)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CAM_ISP_GetExposureStgyProp);

	return ctxt->MS_CAM_ISP_GetExposureStgyProp(u4Strength, u4Sensitivity);
}

 S32 ISP_Wraper_MS_CAM_SetAEWindowBlockNumber(MS_CAM_AE_WIN_BLOCK_NUM eBlkNum)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CAM_SetAEWindowBlockNumber);

	return ctxt->MS_CAM_SetAEWindowBlockNumber(eBlkNum);
}

 S32 ISP_Wraper_MS_CAM_SetHistogramWindow(const MS_CAM_HIST_WIN *HistWin, int WinIdx)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CAM_SetHistogramWindow);

	return ctxt->MS_CAM_SetHistogramWindow(HistWin, WinIdx);
}

 S32 ISP_Wraper_MS_CAM_GetSensorID(MS_CAM_SENSOR_IDTYPE *SensorID)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CAM_GetSensorID);

	return ctxt->MS_CAM_GetSensorID(SensorID);
}

 S32 ISP_Wraper_MS_CAM_SetRotate(MS_CAM_ROTATIONTYPE *RotateType)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("set");
	CHECK_FUNC(MS_CAM_SetRotate);

	return ctxt->MS_CAM_SetRotate(RotateType);
}

 S32 ISP_Wraper_MS_CAM_GetRotate(MS_CAM_ROTATIONTYPE *RotateType)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CAM_GetRotate);

	return ctxt->MS_CAM_GetRotate(RotateType);
}

 S32 ISP_Wraper_MS_CAM_SetMirror(MS_CAM_MIRRORTYPE *MirrorType)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("set");
	CHECK_FUNC(MS_CAM_SetMirror);

	return ctxt->MS_CAM_SetMirror(MirrorType);
}

 S32 ISP_Wraper_MS_CAM_GetMirror(MS_CAM_MIRRORTYPE *MirrorType)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CAM_GetMirror);

	return ctxt->MS_CAM_GetMirror(MirrorType);
}

 S32 ISP_Wraper_MS_CAM_SetWhiteBalance(MS_CAM_WHITEBALCONTROLTYPE *WBType)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("set");
	CHECK_FUNC(MS_CAM_SetWhiteBalance);

	return ctxt->MS_CAM_SetWhiteBalance(WBType);
}

 S32 ISP_Wraper_MS_CAM_GetWhiteBalance(MS_CAM_WHITEBALCONTROLTYPE *WBType)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CAM_GetWhiteBalance);

	return ctxt->MS_CAM_GetWhiteBalance(WBType);
}

 S32 ISP_Wraper_MS_CAM_SetAwbSampling(MS_CAM_U32 SizeX, MS_CAM_U32 SizeY)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CAM_SetAwbSampling);

	return ctxt->MS_CAM_SetAwbSampling(SizeX, SizeY);
}

 S32 ISP_Wraper_MS_CAM_GetLSC(MS_CAM_LSC_TYPE *sLsc)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CAM_GetLSC);

	return ctxt->MS_CAM_GetLSC(sLsc);
}

 S32 ISP_Wraper_MS_CAM_SetLSC(MS_CAM_LSC_TYPE *sLsc)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("set");
	CHECK_FUNC(MS_CAM_SetLSC);

	return ctxt->MS_CAM_SetLSC(sLsc);
}

 S32 ISP_Wraper_MS_CAM_ISP_GetAEHWStats(void *pBuffer, MS_CAM_U32 u4BuffSize)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CAM_ISP_GetAEHWStats);

	return ctxt->MS_CAM_ISP_GetAEHWStats(pBuffer, u4BuffSize);
}

 S32 ISP_Wraper_MS_CAM_ISP_GetAWBHWStats(void *pBuffer, MS_CAM_U32 u4BuffSize)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CAM_ISP_GetAWBHWStats);

	return ctxt->MS_CAM_ISP_GetAWBHWStats(pBuffer, u4BuffSize);
}

 S32 ISP_Wraper_MS_CAM_SetExposure(MS_CAM_EXPOSURECONTROLTYPE *ExposureType)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("set");
	CHECK_FUNC(MS_CAM_SetExposure);

	return ctxt->MS_CAM_SetExposure(ExposureType);
}

 S32 ISP_Wraper_MS_CAM_GetExposure(MS_CAM_EXPOSURECONTROLTYPE *ExposureType)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CAM_GetExposure);

	return ctxt->MS_CAM_GetExposure(ExposureType);
}

 S32 ISP_Wraper_MS_CAM_ISP_SetWBAttr(MS_CAM_ISP_WB_ATTR_S *sWBAttr)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("set");
	CHECK_FUNC(MS_CAM_ISP_SetWBAttr);

	return ctxt->MS_CAM_ISP_SetWBAttr(sWBAttr);
}

 S32 ISP_Wraper_MS_CAM_ISP_GetWBAttr(MS_CAM_ISP_WB_ATTR_S *sWBAttr)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CAM_ISP_GetWBAttr);

	return ctxt->MS_CAM_ISP_GetWBAttr(sWBAttr);
}

 S32 ISP_Wraper_MS_CAM_ISP_SetWBAttrEx(MS_CAM_ISP_AWB_ATTR_EX_S *sWBAttrEx)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("set");
	CHECK_FUNC(MS_CAM_ISP_SetWBAttrEx);

	return ctxt->MS_CAM_ISP_SetWBAttrEx(sWBAttrEx);
}

 S32 ISP_Wraper_MS_CAM_ISP_GetWBAttrEx(MS_CAM_ISP_AWB_ATTR_EX_S *sWBAttrEx)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CAM_ISP_GetWBAttrEx);

	return ctxt->MS_CAM_ISP_GetWBAttrEx(sWBAttrEx);
}

 S32 ISP_Wraper_MS_CAM_ISP_SetExposureAttr(MS_CAM_ISP_EXPOSURE_ATTR_S *sExpAttr)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("set");
	CHECK_FUNC(MS_CAM_ISP_SetExposureAttr);

	return ctxt->MS_CAM_ISP_SetExposureAttr(sExpAttr);
}

 S32 ISP_Wraper_MS_CAM_ISP_GetExposureAttr(MS_CAM_ISP_EXPOSURE_ATTR_S *sExpAttr)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CAM_ISP_GetExposureAttr);

	return ctxt->MS_CAM_ISP_GetExposureAttr(sExpAttr);
}

 S32 ISP_Wraper_MS_CAM_ISP_SetRGBIRExposureAttr(MS_CAM_ISP_RGBIR_EXPOSURE_ATTR_S *sRGBIRExpAttr)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("set");
	CHECK_FUNC(MS_CAM_ISP_SetRGBIRExposureAttr);

	return ctxt->MS_CAM_ISP_SetRGBIRExposureAttr(sRGBIRExpAttr);
}

 S32 ISP_Wraper_MS_CAM_ISP_GetRGBIRExposureAttr(MS_CAM_ISP_RGBIR_EXPOSURE_ATTR_S *sRGBIRExpAttr)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CAM_ISP_GetRGBIRExposureAttr);

	return ctxt->MS_CAM_ISP_GetRGBIRExposureAttr(sRGBIRExpAttr);
}

 S32 ISP_Wraper_MS_CAM_ISP_QueryWBInfo(MS_CAM_ISP_AWB_INFO_S *sWBInfo)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("Query");
	CHECK_FUNC(MS_CAM_ISP_QueryWBInfo);

	return ctxt->MS_CAM_ISP_QueryWBInfo(sWBInfo);
}

 S32 ISP_Wraper_MS_CAM_ISP_QueryExposureInfo(MS_ISP_EXP_INFO_S *sExpInfo)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("Query");
	CHECK_FUNC(MS_CAM_ISP_QueryExposureInfo);

	return ctxt->MS_CAM_ISP_QueryExposureInfo(sExpInfo);
}

 S32 ISP_Wraper_MS_CAM_ISP_AeLibRegInterface(ISP_AE_INTERFACE *ae)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("Reg");
	CHECK_FUNC(MS_ISP_AeLibRegInterface);

	return ctxt->MS_ISP_AeLibRegInterface(ae);
}

 S32 ISP_Wraper_MS_ISP_AwbLibRegInterface(ISP_AWB_INTERFACE *awb)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("Reg");
	CHECK_FUNC(MS_ISP_AwbLibRegInterface);

	return ctxt->MS_ISP_AwbLibRegInterface(awb);
}

 S32 ISP_Wraper_MS_ISP_AfLibRegInterface(ISP_AF_INTERFACE *af)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("Reg");
	CHECK_FUNC(MS_ISP_AfLibRegInterface);

	return ctxt->MS_ISP_AfLibRegInterface(af);
}

 S32 ISP_Wraper_MS_CAM_SetIQMode(MS_CAM_IQ_PARA_MODE ParaModInd)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("set");
	CHECK_FUNC(MS_CAM_SetIQMode);

	return ctxt->MS_CAM_SetIQMode(ParaModInd);
}

 S32 ISP_Wraper_MS_CAM_GetIQMode(MS_CAM_IQ_PARA_MODE *ParaModInd)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CAM_GetIQMode);

	return ctxt->MS_CAM_GetIQMode(ParaModInd);
}

 S32 ISP_Wrapper_MS_CAM_GetIQind(MS_CAM_U8 *iqind)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CAM_GetIQind);

	return ctxt->MS_CAM_GetIQind(iqind);
}

 S32 ISP_Wrapper_MS_CAM_WriteI2C(U32 SlaveAddr, U32 AddrWidth, U32 DataWidth, U32 I2CSpeed, U32 Addr, U32 Data)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CAM_WriteI2C);

	return ctxt->MS_CAM_WriteI2C(SlaveAddr, AddrWidth, DataWidth, I2CSpeed, Addr, Data);
}

 S32 ISP_Wrapper_MS_CAM_ReadI2C(U32 SlaveAddr, U32 AddrWidth, U32 DataWidth, U32 I2CSpeed, U32 Addr, U32 *data)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CAM_ReadI2C);

	return ctxt->MS_CAM_ReadI2C(SlaveAddr, AddrWidth, DataWidth, I2CSpeed, Addr, data);
}

 S32 ISP_Wraper_MS_CAM_ISP_SetWBCTCaliAttr(MS_CAM_AWB_CT_CALI_ATTR *sCtAttr)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CAM_ISP_SetWBCTCaliAttr);

	return ctxt->MS_CAM_ISP_SetWBCTCaliAttr(sCtAttr);
}

 S32 ISP_Wraper_MS_CAM_ISP_GetWBCTCaliAttr(MS_CAM_AWB_CT_CALI_ATTR *sCtAttr)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CAM_ISP_GetWBCTCaliAttr);

	return ctxt->MS_CAM_ISP_GetWBCTCaliAttr(sCtAttr);
}

 S32 ISP_Wraper_MS_CAM_ISP_GetAWBCTStats(MS_CAM_AWB_CT_STATISTICS *pCtStatis)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CAM_ISP_GetAWBCTStats);

	return ctxt->MS_CAM_ISP_GetAWBCTStats(pCtStatis);
}

 S32 ISP_Wrapper_MS_CAM_ISP_QuerySensorInfo(MS_CAM_SENSORINFO *SensorInfo)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CAM_ISP_QuerySensorInfo);

	return ctxt->MS_CAM_ISP_QuerySensorInfo(SensorInfo);
}

 S32 ISP_Wrapper_MS_CAM_Sensor_Reset(void)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CAM_Sensor_Reset);

	return ctxt->MS_CAM_Sensor_Reset();
}

 S32 ISP_Wrapper_MS_ISP_AeLibSwitch(MS_CAM_BOOL enableCus)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_ISP_AeLibSwitch);

	return ctxt->MS_ISP_AeLibSwitch(enableCus);
}

 S32 ISP_Wrapper_MS_CAM20_SetContrast(MS_CAM20_CONTRASTTYPE *ContrastType)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CAM20_SetContrast);

	return ctxt->MS_CAM20_SetContrast(ContrastType);
}

 S32 ISP_Wrapper_MS_CAM20_GetContrast(MS_CAM20_CONTRASTTYPE *ContrastType)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CAM20_GetContrast);

	return ctxt->MS_CAM20_GetContrast(ContrastType);
}

 S32 ISP_Wrapper_MS_CAM20_SetBrightness(MS_CAM20_BRIGHTNESSTYPE *BrightnessType)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CAM20_SetBrightness);

	return ctxt->MS_CAM20_SetBrightness(BrightnessType);
}

 S32 ISP_Wrapper_MS_CAM20_GetBrightness(MS_CAM20_BRIGHTNESSTYPE *BrightnessType)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CAM20_GetBrightness);

	return ctxt->MS_CAM20_GetBrightness(BrightnessType);
}

 S32 ISP_Wrapper_MS_CAM20_SetGammaLUT(MS_CAM20_GAMMA_LUT_TYPE *GamaLutType)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CAM20_SetGammaLUT);

	return ctxt->MS_CAM20_SetGammaLUT(GamaLutType);
}

 S32 ISP_Wrapper_MS_CAM20_GetGammaLUT(MS_CAM20_GAMMA_LUT_TYPE *GamaLutType)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CAM20_GetGammaLUT);

	return ctxt->MS_CAM20_GetGammaLUT(GamaLutType);
}

 S32 ISP_Wrapper_MS_CAM20_SetColorToGray(MS_CAM20_COLORTOGRAY *ColorToGray)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CAM20_SetColorToGray);

	return ctxt->MS_CAM20_SetColorToGray(ColorToGray);
}

 S32 ISP_Wrapper_MS_CAM20_GetColorToGray(MS_CAM20_COLORTOGRAY *ColorToGray)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CAM20_GetColorToGray);

	return ctxt->MS_CAM20_GetColorToGray(ColorToGray);
}

 S32 ISP_Wrapper_MS_CAM20_SetSaturation(MS_CAM20_SATURATIONTYPE *SaturationType)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CAM20_SetSaturation);

	return ctxt->MS_CAM20_SetSaturation(SaturationType);
}

 S32 ISP_Wrapper_MS_CAM20_GetSaturation(MS_CAM20_SATURATIONTYPE *SaturationType)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CAM20_GetSaturation);

	return ctxt->MS_CAM20_GetSaturation(SaturationType);
}

 S32 ISP_Wrapper_MS_CAM20_SetLightness(MS_CAM20_LIGHTNESSTYPE *LightnessType)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CAM20_SetLightness);

	return ctxt->MS_CAM20_SetLightness(LightnessType);
}

 S32 ISP_Wrapper_MS_CAM20_GetLightness(MS_CAM20_LIGHTNESSTYPE *LightnessType)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CAM20_GetLightness);

	return ctxt->MS_CAM20_GetLightness(LightnessType);
}

 S32 ISP_Wrapper_MS_CAM20_SetSharpness(MS_CAM20_SHARPNESS_TYPE *sSharpness)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CAM20_SetSharpness);

	return ctxt->MS_CAM20_SetSharpness(sSharpness);
}

 S32 ISP_Wrapper_MS_CAM20_GetSharpness(MS_CAM20_SHARPNESS_TYPE *sSharpness)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CAM20_GetSharpness);

	return ctxt->MS_CAM20_GetSharpness(sSharpness);
}

 S32 ISP_Wrapper_MS_CAM20_SetDefog(MS_CAM20_DEFOGTYPE *attr)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CAM20_SetDefog);

	return ctxt->MS_CAM20_SetDefog(attr);
}

 S32 ISP_Wrapper_MS_CAM20_GetDefog(MS_CAM20_DEFOGTYPE *attr)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CAM20_GetDefog);

	return ctxt->MS_CAM20_GetDefog(attr);
}

 S32 ISP_Wrapper_MS_CAM20_SetDRC(MS_CAM20_DRCTYPE *attr)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CAM20_SetDRC);

	return ctxt->MS_CAM20_SetDRC(attr);
}

 S32 ISP_Wrapper_MS_CAM20_GetDRC(MS_CAM20_DRCTYPE *attr)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CAM20_GetDRC);

	return ctxt->MS_CAM20_GetDRC(attr);
}

 S32 ISP_Wrapper_MS_CAM20_SetRGBmatrix(MS_CAM20_RGBMARIX_TYPE *sRGBMatrix)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CAM20_SetRGBmatrix);

	return ctxt->MS_CAM20_SetRGBmatrix(sRGBMatrix);
}

 S32 ISP_Wrapper_MS_CAM20_GetRGBmatrix(MS_CAM20_RGBMARIX_TYPE *sRGBMatrix)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CAM20_GetRGBmatrix);

	return ctxt->MS_CAM20_GetRGBmatrix(sRGBMatrix);
}

 S32 ISP_Wrapper_MS_CAM20_SetRGBmatrix2(MS_CAM20_RGBMARIX2_TYPE *sRGBMatrix2)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CAM20_SetRGBmatrix2);

	return ctxt->MS_CAM20_SetRGBmatrix2(sRGBMatrix2);
}

 S32 ISP_Wrapper_MS_CAM20_GetRGBmatrix2(MS_CAM20_RGBMARIX2_TYPE *sRGBMatrix2)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CAM20_GetRGBmatrix2);

	return ctxt->MS_CAM20_GetRGBmatrix2(sRGBMatrix2);
}

 S32 ISP_Wrapper_MS_CAM20_SetFalseColor(MS_CAM20_FALSECOLOR_TYPE *sFalseColor)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CAM20_SetFalseColor);

	return ctxt->MS_CAM20_SetFalseColor(sFalseColor);
}

 S32 ISP_Wrapper_MS_CAM20_GetFalseColor(MS_CAM20_FALSECOLOR_TYPE *sFalseColor)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CAM20_GetFalseColor);

	return ctxt->MS_CAM20_GetFalseColor(sFalseColor);
}

 S32 ISP_Wrapper_MS_CAM20_SetFalseColor2(MS_CAM20_FALSECOLOR2_TYPE *sFalseColor)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CAM20_SetFalseColor2);

	return ctxt->MS_CAM20_SetFalseColor2(sFalseColor);
}

 S32 ISP_Wrapper_MS_CAM20_GetFalseColor2(MS_CAM20_FALSECOLOR2_TYPE *sFalseColor)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CAM20_GetFalseColor2);

	return ctxt->MS_CAM20_GetFalseColor2(sFalseColor);
}

 S32 ISP_Wrapper_MS_CAM20_SetNR3D(MS_CAM20_NR3D_TYPE *sNR3D)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CAM20_SetNR3D);

	return ctxt->MS_CAM20_SetNR3D(sNR3D);
}

 S32 ISP_Wrapper_MS_CAM20_GetNR3D(MS_CAM20_NR3D_TYPE *sNR3D)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CAM20_GetNR3D);

	return ctxt->MS_CAM20_GetNR3D(sNR3D);
}

 S32 ISP_Wrapper_MS_CAM20_SetNRBayer(MS_CAM20_NRBayer_TYPE *sNR2D)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CAM20_SetNRBayer);

	return ctxt->MS_CAM20_SetNRBayer(sNR2D);
}

 S32 ISP_Wrapper_MS_CAM20_GetNRBayer(MS_CAM20_NRBayer_TYPE *sNR2D)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CAM20_GetNRBayer);

	return ctxt->MS_CAM20_GetNRBayer(sNR2D);
}

 S32 ISP_Wrapper_MS_CAM20_SetNRDeSpike(MS_CAM20_NRDeSpike_TYPE *sNR2D)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CAM20_SetNRDeSpike);

	return ctxt->MS_CAM20_SetNRDeSpike(sNR2D);
}

 S32 ISP_Wrapper_MS_CAM20_GetNRDeSpike(MS_CAM20_NRDeSpike_TYPE *sNR2D)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CAM20_GetNRDeSpike);

	return ctxt->MS_CAM20_GetNRDeSpike(sNR2D);
}

 S32 ISP_Wrapper_MS_CAM20_SetNRLuma(MS_CAM20_NRLuma_TYPE *sNR2D)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CAM20_SetNRLuma);

	return ctxt->MS_CAM20_SetNRLuma(sNR2D);
}

 S32 ISP_Wrapper_MS_CAM20_GetNRLuma(MS_CAM20_NRLuma_TYPE *sNR2D)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CAM20_GetNRLuma);

	return ctxt->MS_CAM20_GetNRLuma(sNR2D);
}

 S32 ISP_Wrapper_MS_CAM20_SetCrossTalk(MS_CAM20_CROSSTALK_TYPE *sCrossTalk)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CAM20_SetCrossTalk);

	return ctxt->MS_CAM20_SetCrossTalk(sCrossTalk);
}

 S32 ISP_Wrapper_MS_CAM20_GetCrossTalk(MS_CAM20_CROSSTALK_TYPE *sCrossTalk)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CAM20_GetCrossTalk);

	return ctxt->MS_CAM20_GetCrossTalk(sCrossTalk);
}

 S32 ISP_Wrapper_MS_CAM20_SetOBC(MS_CAM20_OBC_TYPE *sOBC)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CAM20_SetOBC);

	return ctxt->MS_CAM20_SetOBC(sOBC);
}

 S32 ISP_Wrapper_MS_CAM20_GetOBC(MS_CAM20_OBC_TYPE *sOBC)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CAM20_GetOBC);

	return ctxt->MS_CAM20_GetOBC(sOBC);
}

 S32 ISP_Wrapper_MS_CAM20_SetCSA(MS_CAM20_CSA_TYPE *sCSA)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CAM20_SetCSA);

	return ctxt->MS_CAM20_SetCSA(sCSA);
}

 S32 ISP_Wrapper_MS_CAM20_GetCSA(MS_CAM20_CSA_TYPE *sCSA)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CAM20_GetCSA);

	return ctxt->MS_CAM20_GetCSA(sCSA);
}

 S32 ISP_Wrapper_MS_CAM20_SetYUVGammaLut(MS_CAM20_YUVGAMMA_LUT_TYPE *YUVGamaLutType)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CAM20_SetYUVGammaLUT);

	return ctxt->MS_CAM20_SetYUVGammaLUT(YUVGamaLutType);
}

 S32 ISP_Wrapper_MS_CAM20_GetYUVGammaLut(MS_CAM20_YUVGAMMA_LUT_TYPE *YUVGamaLutType)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CAM20_GetYUVGammaLUT);

	return ctxt->MS_CAM20_GetYUVGammaLUT(YUVGamaLutType);
}

 S32 ISP_Wrapper_MS_CAM20_SetSharpness2(MS_CAM20_SHARPNESS2_TYPE *sSharpness2)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CAM20_SetSharpness2);

	return ctxt->MS_CAM20_SetSharpness2(sSharpness2);
}

 S32 ISP_Wrapper_MS_CAM20_GetSharpness2(MS_CAM20_SHARPNESS2_TYPE *sSharpness2)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CAM20_GetSharpness2);

	return ctxt->MS_CAM20_GetSharpness2(sSharpness2);
}

 S32 ISP_Wrapper_MS_CAM20_SetWDR(MS_CAM20_WDR_TYPE *sWdr)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CAM20_SetWDR);

	return ctxt->MS_CAM20_SetWDR(sWdr);
}

 S32 ISP_Wrapper_MS_CAM20_GetWDR(MS_CAM20_WDR_TYPE *sWdr)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CAM20_GetWDR);

	return ctxt->MS_CAM20_GetWDR(sWdr);
}

 S32 ISP_Wrapper_MS_CAM20_SetDynamicDP(MS_CAM20_DYNAMIC_DP_TYPE *sDynamicDP)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CAM20_SetDynamicDP);

	return ctxt->MS_CAM20_SetDynamicDP(sDynamicDP);
}

 S32 ISP_Wrapper_MS_CAM20_GetDynamicDP(MS_CAM20_DYNAMIC_DP_TYPE *sDynamicDP)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CAM20_GetDynamicDP);

	return ctxt->MS_CAM20_GetDynamicDP(sDynamicDP);
}

 S32 ISP_Wrapper_MS_CAM20_SetHSV(MS_CAM20_HSV_TYPE *sHsv)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CAM20_SetHSV);

	return ctxt->MS_CAM20_SetHSV(sHsv);
}

 S32 ISP_Wrapper_MS_CAM20_GetHSV(MS_CAM20_HSV_TYPE *sHsv)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CAM20_GetHSV);

	return ctxt->MS_CAM20_GetHSV(sHsv);
}

 S32 ISP_Wrapper_MS_CAM20_SetHSV2(MS_CAM20_HSV2_TYPE *sHsv2)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CAM20_SetHSV2);

	return ctxt->MS_CAM20_SetHSV2(sHsv2);
}

 S32 ISP_Wrapper_MS_CAM20_GetHSV2(MS_CAM20_HSV2_TYPE *sHsv2)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CAM20_GetHSV2);

	return ctxt->MS_CAM20_GetHSV2(sHsv2);
}

 S32 ISP_Wrapper_MS_CAM20_SetRGBIR(MS_CAM20_RGBIR_TYPE *sRGBIR)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CAM20_SetRGBIR);

	return ctxt->MS_CAM20_SetRGBIR(sRGBIR);
}

 S32 ISP_Wrapper_MS_CAM20_GetRGBIR(MS_CAM20_RGBIR_TYPE *sRGBIR)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CAM20_GetRGBIR);

	return ctxt->MS_CAM20_GetRGBIR(sRGBIR);
}

 S32 ISP_Wrapper_MS_CAM20_SetFPN(MS_CAM20_FPN_TYPE *sFPN)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CAM20_SetFPN);

	return ctxt->MS_CAM20_SetFPN(sFPN);
}

 S32 ISP_Wrapper_MS_CAM20_GetFPN(MS_CAM20_FPN_TYPE *sFPN)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CAM20_GetFPN);

	return ctxt->MS_CAM20_GetFPN(sFPN);
}

 S32 ISP_Wrapper_MS_CAM20_SetAFFilter(MS_CAM_AF_FILTER_ATTR AFFilter)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CAM_SetAFFilter);

	return ctxt->MS_CAM_SetAFFilter(AFFilter);
}

 S32 ISP_Wrapper_MS_CAM20_GetAFFilter(MS_CAM_AF_FILTER_ATTR *pAFFilter)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CAM_GetAFFilter);

	return ctxt->MS_CAM_GetAFFilter(pAFFilter);
}

 S32 ISP_Wrapper_MS_CALIv20_BVAV_CaliDataSize(void)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CALIv20_BVAV_CaliDataSize);

	return ctxt->MS_CALIv20_BVAV_CaliDataSize();
}

 S32 ISP_Wrapper_MS_CALIv20_BVAV_Cali(void *pCtrl, void *pData)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CALIv20_BVAV_Cali);

	return ctxt->MS_CALIv20_BVAV_Cali(pCtrl, pData);
}

 S32 ISP_Wrapper_MS_CALIv20_BVAV_CaliApply(void *pData)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CALIv20_BVAV_CaliApply);

	return ctxt->MS_CALIv20_BVAV_CaliApply(pData);
}

 S32 ISP_Wrapper_MS_CALIv20_AWB_CaliDataSize(void)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CALIv20_AWB_CaliDataSize);

	return ctxt->MS_CALIv20_AWB_CaliDataSize();
}

 S32 ISP_Wrapper_MS_CALIv20_AWB_Cali(void *pCtrl, void *pData)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CALIv20_AWB_Cali);

	return ctxt->MS_CALIv20_AWB_Cali(pCtrl, pData);
}

 S32 ISP_Wrapper_MS_CALIv20_AWB_CaliApply(void *pData)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CALIv20_AWB_CaliApply);

	return ctxt->MS_CALIv20_AWB_CaliApply(pData);
}

 S32 ISP_Wrapper_MS_CALIv20_MinGain_CaliDataSize(void)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CALIv20_MinGain_CaliDataSize);

	return ctxt->MS_CALIv20_MinGain_CaliDataSize();
}

 S32 ISP_Wrapper_MS_CALIv20_MinGain_Cali(void *pCtrl, void *pData)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CALIv20_MinGain_Cali);

	return ctxt->MS_CALIv20_MinGain_Cali(pCtrl, pData);
}

 S32 ISP_Wrapper_MS_CALIv20_MinGain_CaliApply(void *pData)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CALIv20_MinGain_CaliApply);

	return ctxt->MS_CALIv20_MinGain_CaliApply(pData);
}

 S32 ISP_Wrapper_MS_CALIv20_Shutter_Linearity_CaliDataSize(void)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CALIv20_Shutter_Linearity_CaliDataSize);

	return ctxt->MS_CALIv20_Shutter_Linearity_CaliDataSize();
}

 S32 ISP_Wrapper_MS_CALIv20_Shutter_Linearity_Cali(void *pCtrl, void *pData)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CALIv20_Shutter_Linearity_Cali);

	return ctxt->MS_CALIv20_Shutter_Linearity_Cali(pCtrl, pData);
}

 S32 ISP_Wrapper_MS_CALIv20_Shutter_Linearity_CaliApply(void *pData)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CALIv20_Shutter_Linearity_CaliApply);

	return ctxt->MS_CALIv20_Shutter_Linearity_CaliApply(pData);
}

 S32 ISP_Wrapper_MS_CALIv20_Gain_Linearity_CaliDataSize(void)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CALIv20_Gain_Linearity_CaliDataSize);

	return ctxt->MS_CALIv20_Gain_Linearity_CaliDataSize();
}

 S32 ISP_Wrapper_MS_CALIv20_Gain_Linearity_Cali(void *pCtrl, void *pData)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CALIv20_Gain_Linearity_Cali);

	return ctxt->MS_CALIv20_Gain_Linearity_Cali(pCtrl, pData);
}

 S32 ISP_Wrapper_MS_CALIv20_Gain_Linearity_CaliApply(void *pData)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CALIv20_Gain_Linearity_CaliApply);

	return ctxt->MS_CALIv20_Gain_Linearity_CaliApply(pData);
}

 S32 ISP_Wrapper_MS_CALIv20_ALSC_CaliDataSize(void)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CALIv20_ALSC_CaliDataSize);

	return ctxt->MS_CALIv20_ALSC_CaliDataSize();
}

 S32 ISP_Wrapper_MS_CALIv20_ALSC_Cali(void *pCtrl, void *pData)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CALIv20_ALSC_Cali);

	return ctxt->MS_CALIv20_ALSC_Cali(pCtrl, pData);
}

 S32 ISP_Wrapper_MS_CALIv20_ALSC_CaliApply(void *pData)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CALIv20_ALSC_CaliApply);

	return ctxt->MS_CALIv20_ALSC_CaliApply(pData);
}

 S32 ISP_Wrapper_MS_CALIv20_OB_CaliDataSize(void)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CALIv20_OB_CaliDataSize);

	return ctxt->MS_CALIv20_OB_CaliDataSize();
}

 S32 ISP_Wrapper_MS_CALIv20_OB_Cali(void *pCtrl, void *pData)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CALIv20_OB_Cali);

	return ctxt->MS_CALIv20_OB_Cali(pCtrl, pData);
}

 S32 ISP_Wrapper_MS_CALIv20_OB_CaliApply(void *pData)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CALIv20_OB_CaliApply);

	return ctxt->MS_CALIv20_OB_CaliApply(pData);
}

 S32 ISP_Wrapper_MS_CALIv20_SDC_CaliDataSize(void)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CALIv20_SDC_CaliDataSize);

	return ctxt->MS_CALIv20_SDC_CaliDataSize();
}

 S32 ISP_Wrapper_MS_CALIv20_SDC_Cali(void *pCtrl, void *pData)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CALIv20_SDC_Cali);

	return ctxt->MS_CALIv20_SDC_Cali(pCtrl, pData);
}

 S32 ISP_Wrapper_MS_CALIv20_SDC_CaliApply(void *pData)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CALIv20_SDC_CaliApply);

	return ctxt->MS_CALIv20_SDC_CaliApply(pData);
}

 S32 ISP_Wrapper_MS_CALIv20_FPN_CaliDataSize(void)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CALIv20_FPN_CaliDataSize);

	return ctxt->MS_CALIv20_FPN_CaliDataSize();
}

 S32 ISP_Wrapper_MS_CALIv20_FPN_Cali(void *pCtrl, void *pData)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CALIv20_FPN_Cali);

	return ctxt->MS_CALIv20_FPN_Cali(pCtrl, pData);
}

 S32 ISP_Wrapper_MS_CALIv20_FPN_CaliApply(void *pData)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CALIv20_FPN_CaliApply);

	return ctxt->MS_CALIv20_FPN_CaliApply(pData);
}

 S32 ISP_Wrapper_MS_CAM_SetAPIBypassMode(MS_CAM_API_ID APIind, MS_CAM_BypassMode mode)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CAM_SetAPIBypassMode);

	return ctxt->MS_CAM_SetAPIBypassMode(APIind, mode);
}

 S32 ISP_Wrapper_MS_CAM_GetAPIBypassMode(MS_CAM_API_ID APIind, MS_CAM_BypassMode *mode)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CAM_GetAPIBypassMode);

	return ctxt->MS_CAM_GetAPIBypassMode(APIind, mode);
}

 S32 ISP_Wrapper_MS_CAM20_GetIQVersionInfo(MS_CAM_U16 *Major, MS_CAM_U16 *Minor)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CAM20_GetIQVersionInfo);

	return ctxt->MS_CAM20_GetIQVersionInfo(Major, Minor);
}

 S32 ISP_Wrapper_Regist_ApertureCallBack(MS_CAM_APERTURE_CB fun, void *data)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CAM_ISP_Regist_ApertureCallBack);

	return ctxt->MS_CAM_ISP_Regist_ApertureCallBack(fun, data);
}

 S32 ISP_Wrapper_MS_CAM_ISP_WaitFrameSync(MS_CAM_U32 timeout)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CAM_ISP_WaitFrameSync);

	return ctxt->MS_CAM_ISP_WaitFrameSync(timeout);
}

 S32 ISP_Wrapper_MS_CAM20_SetBDNR(MS_CAM20_BDNR_TYPE *sBDNR)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CAM20_SetBDNR);

	return ctxt->MS_CAM20_SetBDNR(sBDNR);
}

 S32 ISP_Wrapper_MS_CAM20_GetBDNR(MS_CAM20_BDNR_TYPE *sBDNR)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CAM20_GetBDNR);

	return ctxt->MS_CAM20_GetBDNR(sBDNR);
}

 S32 ISP_Wrapper_MS_CAM20_SetHDR16to12(MS_CAM20_HDR16to12_TYPE *sHDR16to12)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CAM20_SetHDR16to12);

	return ctxt->MS_CAM20_SetHDR16to12(sHDR16to12);
}

 S32 ISP_Wrapper_MS_CAM20_GetHDR16to12(MS_CAM20_HDR16to12_TYPE *sHDR16to12)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CAM20_GetHDR16to12);

	return ctxt->MS_CAM20_GetHDR16to12(sHDR16to12);
}

 S32 ISP_Wrapper_MS_CAM20_SetCOLORTRANS(MS_CAM20_COLORTRANS_TYPE *sCOLORTRANS)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CAM20_SetCOLORTRANS);

	return ctxt->MS_CAM20_SetCOLORTRANS(sCOLORTRANS);
}

 S32 ISP_Wrapper_MS_CAM20_GetCOLORTRANS(MS_CAM20_COLORTRANS_TYPE *sCOLORTRANS)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CAM20_GetCOLORTRANS);

	return ctxt->MS_CAM20_GetCOLORTRANS(sCOLORTRANS);
}

 S32 ISP_Wrapper_MS_CAM_SensorCusDefFunction(MS_CAM_U32 cmd_id, void *param)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CAM_Sensor_CustDefineFunction);

	return ctxt->MS_CAM_Sensor_CustDefineFunction(cmd_id, param);
}

 S32 ISP_Wrapper_MS_CAM20_GetIQParaInitStatus(MS_CAM_U8 *Flag)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CAM20_GetIQParaInitStatus);

	return ctxt->MS_CAM20_GetIQParaInitStatus(Flag);
}

 S32 ISP_Wraper_MS_CAM_ISP_GetIQYUVHisto(MS_CAM20_YUVHISTOTYPE *pBuffer)
{
	IspWraperContext *ctxt;

	GET_CONTEXT("get");
	CHECK_FUNC(MS_CAM20_GetYUVHisto);

	return ctxt->MS_CAM20_GetYUVHisto(pBuffer);
}
