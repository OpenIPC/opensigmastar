#include "camera_priv.h"
#include "calibration_api.h"

#define CALI_VERSION 2

#define CALI_OK() HANDLE_OK(strCameraInfo.pCalibrationHandle, "Calibration")
#define CALI_CALL(func, ...) \
	strCameraInfo.pCalibrationHandle->pCalib_API_Cali_##func(strCameraInfo.pCalibrationHandle, ##__VA_ARGS__)

#define VERSION_OK(pData) (((ISP_CALI_HEADER *)(pData))->u4Version == CALI_VERSION)

MS_CAM_S32 MS_CAM_Cali_Set_Min_Gain(MS_CAM_CALI_MIN_GAIN_TYPE *sData)
{
	if (!CALI_OK())
		return -1;
	return CALI_CALL(Set_MinGain, sData->in_init_shutter, sData->in_gain_base, sData->in_gain_interval,
			 &sData->out_min_gain);
}

MS_CAM_S32 MS_CAM_Cali_Get_Min_Gain(MS_CAM_CALI_MIN_GAIN_TYPE *sData)
{
	if (!CALI_OK())
		return -1;
	return CALI_CALL(Get_MinGain, (MS_U32 *)&sData->in_init_shutter, &sData->in_gain_base, &sData->in_gain_interval,
			 &sData->out_min_gain);
}

MS_CAM_S32 MS_CAM_Cali_Set_Shutter_Linearity(MS_CAM_CALI_SHUTTER_LINEARITY_TYPE *sData)
{
	if (!CALI_OK())
		return -1;
	return CALI_CALL(Set_ShutterLinearity, (MS_U32 *)sData->in_shutter_step, (MS_U32 *)sData->out_linearity_info);
}

MS_CAM_S32 MS_CAM_Cali_Get_Shutter_Linearity(MS_CAM_CALI_SHUTTER_LINEARITY_TYPE *sData)
{
	if (!CALI_OK())
		return -1;
	return CALI_CALL(Get_ShutterLinearity, (MS_U32 *)sData->in_shutter_step, (MS_U32 *)sData->out_linearity_info);
}

MS_CAM_S32 MS_CAM_Cali_Set_Gain_Linearity(MS_CAM_CALI_GAIN_LINEARITY_TYPE *sData)
{
	if (!CALI_OK())
		return -1;
	return CALI_CALL(Set_GainLinearity, sData->in_init_shutter, (MS_U32 *)sData->in_gain_step, sData->in_linearity_thd,
			 sData->in_max_y, (MS_U32 *)sData->out_linearity_info, sData->out_gain_skip);
}

MS_CAM_S32 MS_CAM_Cali_Get_Gain_Linearity(MS_CAM_CALI_GAIN_LINEARITY_TYPE *sData)
{
	if (!CALI_OK())
		return -1;
	return CALI_CALL(Get_GainLinearity, (MS_U32 *)&sData->in_init_shutter, (MS_U32 *)sData->in_gain_step, &sData->in_linearity_thd,
			 &sData->in_max_y, (MS_U32 *)sData->out_linearity_info, sData->out_gain_skip);
}

MS_CAM_S32 MS_CAM_Cali_Set_ISO100(MS_CAM_CALI_ISO100_TYPE *sData)
{
	if (!CALI_OK())
		return -1;
	return CALI_CALL(Set_ISO100, sData->in_shutter, sData->in_iso, sData->in_lv, sData->in_luma,
			 sData->in_luma_thd, &sData->out_avoffset, &sData->out_bvoffset, (MS_U32 *)&sData->out_iso100gain,
			 (MS_U32 *)&sData->out_miniso);
}

MS_CAM_S32 MS_CAM_Cali_Get_ISO100(MS_CAM_CALI_ISO100_TYPE *sData)
{
	if (!CALI_OK())
		return -1;
	return CALI_CALL(Get_ISO100, &sData->in_shutter, &sData->in_iso, &sData->in_lv, &sData->in_luma,
			 &sData->in_luma_thd, &sData->out_avoffset, &sData->out_bvoffset, (MS_U32 *)&sData->out_iso100gain,
			 (MS_U32 *)&sData->out_miniso);
}

MS_CAM_S32 MS_CAM_Cali_Set_OBC(MS_CAM_CALI_OBC_TYPE *sData)
{
	if (!CALI_OK())
		return -1;
	return CALI_CALL(Set_OBC, sData->in_target, sData->in_wei, &sData->out_a, &sData->out_b, NULL, NULL, NULL,
			 NULL);
}

MS_CAM_S32 MS_CAM_Cali_Get_OBC(MS_CAM_CALI_OBC_TYPE *sData)
{
	if (!CALI_OK())
		return -1;
	return CALI_CALL(Get_OBC, &sData->in_target, sData->in_wei, &sData->out_a, &sData->out_b);
}

MS_CAM_S32 MS_CAM_Cali_LSC(MS_CAM_CALI_LSC_TYPE *sLsc)
{
	return CALI_OK() ? 0 : -1;
}

MS_CAM_S32 MS_CAM_Cali_Set_LSC(MS_CAM_CALI_LSC_TYPE *sLsc)
{
	if (!CALI_OK())
		return -1;
	return CALI_CALL(Set_ALSC, sLsc->tid, sLsc->target, sLsc->ob, sLsc->ratioTbl);
}

MS_CAM_S32 MS_CAM_Cali_Get_LSC(MS_CAM_CALI_LSC_TYPE *sLsc)
{
	if (!CALI_OK())
		return -1;
	return CALI_CALL(Get_ALSC, &sLsc->tid, &sLsc->target, &sLsc->ob, sLsc->ratioTbl);
}

MS_CAM_S32 MS_CALIv20_BVAV_CaliDataSize(void)
{
	return sizeof(AE_CALI_DATAv2);
}

MS_CAM_S32 MS_CALIv20_BVAV_Cali(void *pCtrl, void *pData)
{
	AE_CALI_CTRL *pCaliCtrl = pCtrl;
	AE_CALI_DATAv2 *pCaliDatav2 = pData;
	u32 gain;

	if (!CALI_OK())
		return -1;
	pCaliCtrl->eRet = eAE_CALI_NG;
	switch (pCaliCtrl->eItem) {
	case eAE_CALI_BV:
		if (CALI_CALL(Set_BV, pCaliCtrl->u4LVx10, pCaliCtrl->u4FNumx10, pCaliDatav2->s4AVOffset,
			      &pCaliDatav2->s4BVOffset, (MS_U32 *)&pCaliDatav2->u4ISO100Gain) == 0) {
			gain = pCaliDatav2->u4ISO100Gain;
			pCaliDatav2->u4LVx10 = pCaliCtrl->u4LVx10;
			pCaliDatav2->u4FNumx10 = pCaliCtrl->u4FNumx10;
			pCaliDatav2->u4MiniISO = (100 * 1024 + gain / 2) / (gain ? gain : 1);
			pCaliDatav2->strHeader.u4Version = CALI_VERSION;
			pCaliCtrl->eRet = eAE_CALI_OK;
		}
		return 0;
	case eAE_CALI_AV:
		return 0;
	default:
		return -1;
	}
}

MS_CAM_S32 MS_CALIv20_BVAV_CaliApply(void *pData)
{
	AE_CALI_DATAv2 *pCaliDatav2 = pData;

	if (pData == NULL)
		return -1;
	if (!VERSION_OK(pData)) {
		ISP_LOG("Wrong BVAV Calibratoin data!!\n");
		return -1;
	}
	cfg_setcfgbyenum(DBG_AE_CALI_AVOFFSET, pCaliDatav2->s4AVOffset);
	cfg_setcfgbyenum(DBG_AE_CALI_BVOFFSET, &pCaliDatav2->s4BVOffset);
	cfg_setcfgbyenum(DBG_AE_CALI_ISO100GAIN, &pCaliDatav2->u4ISO100Gain);
	cfg_setcfgbyenum(DBG_AE_CALI_MINISO, &pCaliDatav2->u4MiniISO);
	return 0;
}

MS_CAM_S32 MS_CALIv20_FPN_CaliDataSize(void)
{
	return CALI_OK() ? (int)sizeof(FPN_CALI_DATA) : -1;
}

MS_CAM_S32 MS_CALIv20_FPN_Cali(void *pCtrl, void *pData)
{
	FPN_CALI_CTRL *pCaliCtrl = pCtrl;
	FPN_CALI_DATA *pCaliData = pData;
	MS_CAM_BypassMode mode;
	int ret;

	if (pCtrl == NULL || pData == NULL)
		return -1;
	pCaliData->srtHeader.u4Version = CALI_VERSION;
	if (!CALI_OK()) {
		pCaliCtrl->eRet = eFPN_CALI_NG;
		return -1;
	}
	MS_CAM_GetAPIBypassMode(MS_API20_FPN, &mode);
	MS_CAM_SetAPIBypassMode(MS_API20_FPN, MS_Bypass_ON);
	ret = CALI_CALL(Set_FPN, pCaliCtrl, pCaliData);
	MS_CAM_SetAPIBypassMode(MS_API20_FPN, mode);
	pCaliCtrl->eRet = ret ? eFPN_CALI_NG : eFPN_CALI_OK;
	return 0;
}

MS_CAM_S32 MS_CALIv20_FPN_CaliApply(void *pData)
{
	if (!CALI_OK() || !HANDLE_OK(strCameraInfo.pIqHandle, "IQ") || pData == NULL)
		return -1;
	if (!VERSION_OK(pData)) {
		ISP_LOG("Wrong FPN Calibratoin data!!\n");
		return -1;
	}
	return CALI_CALL(FPN_Apply, strCameraInfo.pIqHandle, pData);
}

MS_CAM_S32 MS_CALIv20_AWB_CaliDataSize(void)
{
	return HANDLE_OK(strCameraInfo.pAwbHandle, "AWB") ? (int)sizeof(AWB_CALI_UNIT_DATAv2) : -1;
}

static void awb_calib_from_data(AWB_UNIT_CALIB_ATTR_S *attr, const AWB_CALI_UNIT_DATAv2 *data)
{
	attr->u4HighCT = data->u4HighCT;
	attr->u4LowCT = data->u4LowCT;
	attr->u4CaliNum = data->u4CaliNum;
	attr->sGolden.u2HighRg = data->sGolden.u2HighRg;
	attr->sGolden.u2HighBg = data->sGolden.u2HighBg;
	attr->sGolden.u2LowRg = data->sGolden.u2LowRg;
	attr->sGolden.u2LowBg = data->sGolden.u2LowBg;
	attr->sModule.u2HighRg = data->sModule.u2HighRg;
	attr->sModule.u2HighBg = data->sModule.u2HighBg;
	attr->sModule.u2LowRg = data->sModule.u2LowRg;
	attr->sModule.u2LowBg = data->sModule.u2LowBg;
}

static void awb_calib_to_data(AWB_CALI_UNIT_DATAv2 *data, const AWB_UNIT_CALIB_ATTR_S *attr)
{
	data->u4HighCT = attr->u4HighCT;
	data->u4LowCT = attr->u4LowCT;
	data->u4CaliNum = attr->u4CaliNum;
	data->sGolden.u2HighRg = attr->sGolden.u2HighRg;
	data->sGolden.u2HighBg = attr->sGolden.u2HighBg;
	data->sGolden.u2LowRg = attr->sGolden.u2LowRg;
	data->sGolden.u2LowBg = attr->sGolden.u2LowBg;
	data->sModule.u2HighRg = attr->sModule.u2HighRg;
	data->sModule.u2HighBg = attr->sModule.u2HighBg;
	data->sModule.u2LowRg = attr->sModule.u2LowRg;
	data->sModule.u2LowBg = attr->sModule.u2LowBg;
}

MS_CAM_S32 MS_CALIv20_AWB_Cali(void *pCtrl, void *pData)
{
	AWB_CALI_CTRL *pCaliCtrl = pCtrl;
	AWB_CALI_UNIT_DATAv2 *pCaliDatav2 = pData;
	AWB_UNIT_CALIB_ATTR_S sAwbUnitCalib;
	MS_CAM_S32 nSuccess;

	if (!HANDLE_OK(strCameraInfo.pAwbHandle, "AWB") || pCtrl == NULL || pData == NULL)
		return -1;
	pCaliDatav2->u4HighCT = pCaliCtrl->u4HighCT;
	pCaliDatav2->u4LowCT = pCaliCtrl->u4LowCT;
	pCaliDatav2->u4CaliNum = pCaliCtrl->u4CaliNum;
	pCaliDatav2->sGolden.u2HighRg = pCaliCtrl->u2GoldenHighRg;
	pCaliDatav2->sGolden.u2HighBg = pCaliCtrl->u2GoldenHighBg;
	pCaliDatav2->sGolden.u2LowRg = pCaliCtrl->u2GoldenLowRg;
	pCaliDatav2->sGolden.u2LowBg = pCaliCtrl->u2GoldenLowBg;
	awb_calib_from_data(&sAwbUnitCalib, pCaliDatav2);
	nSuccess = strCameraInfo.pAwbHandle->pAWB_DoUnitCalibration(strCameraInfo.pAwbHandle,
				(AWB_UNIT_CALIB_STATE)pCaliCtrl->eCaliState, &sAwbUnitCalib);
	pCaliCtrl->eRet = nSuccess ? eAWB_CALI_NG : eAWB_CALI_OK;
	awb_calib_to_data(pCaliDatav2, &sAwbUnitCalib);
	pCaliDatav2->strHeader.u4Version = CALI_VERSION;
	if (pCaliCtrl->eCaliState == AWB_CALI_UNIT_GOLDEN_H) {
		pCaliCtrl->u2GoldenHighRg = sAwbUnitCalib.sGolden.u2HighRg;
		pCaliCtrl->u2GoldenHighBg = sAwbUnitCalib.sGolden.u2HighBg;
	} else if (pCaliCtrl->eCaliState == AWB_CALI_UNIT_GOLDEN_L) {
		pCaliCtrl->u2GoldenLowRg = sAwbUnitCalib.sGolden.u2LowRg;
		pCaliCtrl->u2GoldenLowBg = sAwbUnitCalib.sGolden.u2LowBg;
	}
	return nSuccess;
}

MS_CAM_S32 MS_CALIv20_AWB_CaliApply(void *pData)
{
	AWB_CALI_UNIT_DATAv2 *pCaliDatav2 = pData;
	AWB_UNIT_CALIB_ATTR_S sAwbUnitCalib;
	MS_CAM_S32 nSuccess;

	if (!HANDLE_OK(strCameraInfo.pAwbHandle, "AWB"))
		return -1;
	if (pData == NULL)
		return 0;
	if (!VERSION_OK(pData)) {
		ISP_LOG("Wrong Awb unit calibratoin version!!\n");
		return -1;
	}
	awb_calib_from_data(&sAwbUnitCalib, pCaliDatav2);
	nSuccess = strCameraInfo.pAwbHandle->pAWB_ApplyUnitCalibration(strCameraInfo.pAwbHandle, &sAwbUnitCalib);
	awb_calib_to_data(pCaliDatav2, &sAwbUnitCalib);
	if (nSuccess == -1)
		ISP_LOG("Wrong Awb unit calibratoin data!!\n");
	return nSuccess;
}

MS_CAM_S32 MS_CALIv20_MinGain_CaliDataSize(void)
{
	return CALI_OK() ? (int)sizeof(CALI_MIN_GAIN_DATA) : -1;
}

MS_CAM_S32 MS_CALIv20_MinGain_Cali(void *pCtrl, void *pData)
{
	CALI_MIN_GAIN_CTRL *pCaliCtrl = pCtrl;
	CALI_MIN_GAIN_DATA *pCaliDatav2 = pData;

	pCaliDatav2->strHeader.u4Version = CALI_VERSION;
	if (!CALI_OK())
		return -1;
	return CALI_CALL(Set_MinGain, pCaliCtrl->in_init_shutter, pCaliCtrl->in_gain_base,
			 pCaliCtrl->in_gain_interval, &pCaliDatav2->out_min_gain);
}

MS_CAM_S32 MS_CALIv20_MinGain_CaliApply(void *pData)
{
	CALI_MIN_GAIN_DATA *pCaliDatav2 = pData;

	if (!CALI_OK() || pData == NULL)
		return -1;
	if (!VERSION_OK(pData)) {
		ISP_LOG("Wrong MinGain Calibratoin data!!\n");
		return -1;
	}
	return CALI_CALL(MinGain_Apply, &pCaliDatav2->out_min_gain);
}

MS_CAM_S32 MS_CALIv20_Shutter_Linearity_CaliDataSize(void)
{
	return CALI_OK() ? (int)sizeof(CALI_SHUTTER_LINEARITY_DATA) : -1;
}

MS_CAM_S32 MS_CALIv20_Shutter_Linearity_Cali(void *pCtrl, void *pData)
{
	CALI_SHUTTER_LINEARITY_CTRL *pCaliCtrl = pCtrl;
	CALI_SHUTTER_LINEARITY_DATA *pCaliDatav2 = pData;

	pCaliDatav2->strHeader.u4Version = CALI_VERSION;
	if (!CALI_OK())
		return -1;
	return CALI_CALL(Set_ShutterLinearity, (MS_U32 *)pCaliCtrl->in_shutter_step, (MS_U32 *)pCaliDatav2->out_linearity_info);
}

/* The result is only for the person who calibrates: there is nothing to apply. */
MS_CAM_S32 MS_CALIv20_Shutter_Linearity_CaliApply(void *pData)
{
	if (pData != NULL && !VERSION_OK(pData))
		ISP_LOG("Wrong Gain Linearity Calibratoin data!!\n");
	return 0;
}

MS_CAM_S32 MS_CALIv20_Gain_Linearity_CaliDataSize(void)
{
	return sizeof(CALI_GAIN_LINEARITY_DATA);
}

MS_CAM_S32 MS_CALIv20_Gain_Linearity_Cali(void *pCtrl, void *pData)
{
	CALI_GAIN_LINEARITY_CTRL *pCaliCtrl = pCtrl;
	CALI_GAIN_LINEARITY_DATA *pCaliDatav2 = pData;

	pCaliDatav2->strHeader.u4Version = CALI_VERSION;
	if (!CALI_OK())
		return -1;
	return CALI_CALL(Set_GainLinearity, pCaliCtrl->in_init_shutter, (MS_U32 *)pCaliCtrl->in_gain_step,
			 pCaliCtrl->in_linearity_thd, pCaliCtrl->in_max_y, (MS_U32 *)pCaliDatav2->out_linearity_info,
			 pCaliDatav2->out_gain_skip);
}

MS_CAM_S32 MS_CALIv20_Gain_Linearity_CaliApply(void *pData)
{
	CALI_GAIN_LINEARITY_DATA *pCaliDatav2 = pData;

	if (!CALI_OK() || pData == NULL)
		return -1;
	if (!VERSION_OK(pData)) {
		ISP_LOG("Wrong Gain Linearity Calibratoin data!!\n");
		return -1;
	}
	return CALI_CALL(GainLinearity_Apply, (MS_U32 *)pCaliDatav2->out_linearity_info, pCaliDatav2->out_gain_skip);
}

MS_CAM_S32 MS_CALIv20_ALSC_CaliDataSize(void)
{
	return CALI_OK() ? (int)sizeof(ALSC_CALI_DATAv2) : -1;
}

MS_CAM_S32 MS_CALIv20_ALSC_Cali(void *pCtrl, void *pData)
{
	ALSC_CALI_CTRL *pCaliCtrl = pCtrl;
	ALSC_CALI_DATAv2 *pCaliDatav2 = pData;
	MS_CAM_S32 nSuccess = -1;

	if (pCtrl == NULL || pData == NULL)
		return -1;
	pCaliDatav2->srtHeader.u4Version = CALI_VERSION;
	if (CALI_OK())
		nSuccess = CALI_CALL(Set_ALSC_v2, pCaliCtrl, pCaliDatav2);
	pCaliCtrl->eRet = nSuccess ? eALSC_CALI_NG : eALSC_CALI_OK;
	return nSuccess;
}

MS_CAM_S32 MS_CALIv20_ALSC_CaliApply(void *pData)
{
	if (!CALI_OK() || !HANDLE_OK(strCameraInfo.pIqHandle, "IQ") || pData == NULL)
		return -1;
	if (!VERSION_OK(pData)) {
		ISP_LOG("Wrong ALSC Calibratoin data!!\n");
		return -1;
	}
	return strCameraInfo.pCalibrationHandle->pCalib_API_Cali_ALSC_Apply(strCameraInfo.pIqHandle,
									    strCameraInfo.pCalibrationHandle, pData);
}

MS_CAM_S32 MS_CALIv20_OB_CaliDataSize(void)
{
	return sizeof(OB_CALI_DATAv2);
}

MS_CAM_S32 MS_CALIv20_OB_Cali(void *pCtrl, void *pData)
{
	OB_CALI_CTRL *pCaliCtrl = pCtrl;
	OB_CALI_DATAv2 *pCaliDatav2 = pData;
	MS_CAM_S32 nSuccess;

	pCaliDatav2->strHeader.u4Version = CALI_VERSION;
	if (!CALI_OK())
		return -1;
	pCaliCtrl->in_FullAuto = MS_FALSE;
	strCameraInfo.pCalibrationHandle->ob_data.CaliGain = pCaliCtrl->in_CaliGain;
	nSuccess = CALI_CALL(Set_OBC, pCaliCtrl->in_Target, pCaliCtrl->in_weight, NULL, NULL, &pCaliDatav2->out_ob_r,
			     &pCaliDatav2->out_ob_gr, &pCaliDatav2->out_ob_gb, &pCaliDatav2->out_ob_b);
	pCaliCtrl->eRet = nSuccess ? eOB_CALI_NG : eOB_CALI_OK;
	pCaliDatav2->in_Target = pCaliCtrl->in_Target;
	memcpy(pCaliDatav2->in_weight, pCaliCtrl->in_weight, sizeof(pCaliDatav2->in_weight));
	pCaliDatav2->in_CaliGain = pCaliCtrl->in_CaliGain;
	return nSuccess;
}

MS_CAM_S32 MS_CALIv20_OB_CaliApply(void *pData)
{
	OB_CALI_DATAv2 *pCaliDatav2 = pData;

	if (!CALI_OK() || !HANDLE_OK(strCameraInfo.pIqHandle, "IQ") || pData == NULL)
		return -1;
	if (!VERSION_OK(pData)) {
		ISP_LOG("Wrong OB Calibratoin data!!\n");
		return -1;
	}
	return CALI_CALL(OBC_Apply, strCameraInfo.pIqHandle, pCaliDatav2->out_ob_r, pCaliDatav2->out_ob_gr,
			 pCaliDatav2->out_ob_gb, pCaliDatav2->out_ob_b);
}

MS_CAM_S32 MS_CALIv20_SDC_CaliDataSize(void)
{
	return CALI_OK() ? (int)sizeof(SDC_CALI_DATAv2) : -1;
}

MS_CAM_S32 MS_CALIv20_SDC_Cali(void *pCtrl, void *pData)
{
	SDC_CALI_CTRL *pCaliCtrl = pCtrl;
	SDC_CALI_DATAv2 *pCaliDatav2 = pData;

	if (!CALI_OK())
		return -1;
	pCaliDatav2->strHeader.u4Version = CALI_VERSION;
	pCaliCtrl->eRet = CALI_CALL(SDC_Apply, pCaliDatav2, pCaliCtrl);
	return pCaliCtrl->eRet == eSDC_CALI_OK ? 0 : -1;
}

MS_CAM_S32 MS_CALIv20_SDC_CaliApply(void *pData)
{
	SDC_CALI_DATAv2 *pCaliDatav2 = pData;
	ISP_CALI_INFO *data = NULL;
	SDC_CALI_CTRL_ITEM item;

	if (!CALI_OK())
		return -1;
	item = pCaliDatav2->param.eItem;
	if (item == eSDC_CALI_WHITE)
		data = pCaliDatav2->sdc_white_table;
	else if (item == eSDC_CALI_BLACK)
		data = pCaliDatav2->sdc_black_table;
	else if (item == eSDC_CALI_MIXER)
		data = pCaliDatav2->sdc_mixer_table;
	printf("[%s] Get calibration SDC table[%s]\n", __FUNCTION__,
	       item == eSDC_CALI_WHITE ? "WHITE" : item == eSDC_CALI_BLACK ? "BLACK" : "MIXER");
	return strCameraInfo.pCalibrationHandle->pCalib_SetSDCData(strCameraInfo.pCalibrationHandle, data);
}
