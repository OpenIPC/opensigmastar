#include "camera_priv.h"

/* What the algorithm library asks the camera library for. */

#define MV_NUM 25
#define AVG_BLK_X 128
#define AVG_BLK_Y 80
#define AVG_BLK_NUM (AVG_BLK_X * AVG_BLK_Y)

#define AE strCameraInfo.pAeHandle
#define AWB strCameraInfo.pAwbHandle
#define IQ strCameraInfo.pIqHandle

u32 AlgoMgr_GetISO(void)
{
	u32 u4ISO = 100;

	if (AE != NULL && AE->pAE_GetISO != NULL)
		AE->pAE_GetISO(AE, &u4ISO);
	return u4ISO;
}

u32 AlgoMgr_GetAEWin(ISP_AEAWB_WIN *pWIN)
{
	ISP_AEAWB_WIN win;

	if (strCameraInfo.pIspHalHandle != NULL && strCameraInfo.pIspHalHandle->pHal_AE_GetWin != NULL)
		strCameraInfo.pIspHalHandle->pHal_AE_GetWin(strCameraInfo.pIspHalHandle, &win);
	*pWIN = win;
	return 0;
}

u32 AlgoMgr_GetGain(u32 *u4ReachTargetGain, bool *bBoundary)
{
	u32 u4Gain = 1024;

	if (property_get_int("algomgr.debug.fixgain", 0) == 1) {
		*u4ReachTargetGain = u4Gain;
		*bBoundary = FALSE;
		return u4Gain;
	}
	if (AE != NULL && AE->pAE_GetGain != NULL) {
		AE->pAE_GetGain(AE, &u4Gain);
		if (u4ReachTargetGain != NULL)
			*u4ReachTargetGain = AE->u4SceneTarget * u4Gain / (AE->u4CurY ? AE->u4CurY : 1);
	}
	if (AE != NULL && AE->pAE_isReachBoundary != NULL)
		*bBoundary = AE->pAE_isReachBoundary(AE);
	return u4Gain;
}

u16 AlgoMgr_GetIRReference(void)
{
	return AE != NULL ? AE->u2IR_idx : 0;
}

u32 AlgoMgr_GetExpoValue(u32 *u4FNx10, u32 *u4SenosrGain, u32 *u4ISPGain, u32 *u4US)
{
	u32 u4Gain = 1024;

	if (AE != NULL && AE->pAE_GetGain != NULL)
		AE->pAE_GetCurExpoWGain(AE, u4FNx10, u4SenosrGain, u4ISPGain, u4US);
	return u4Gain;
}

u32 AlgoMgr_GetWBGains(u32 *u4RGain, u32 *u4GGain, u32 *u4BGain)
{
	PCameraInfo_t caminfo = libcamera_GetCameraInfo(NULL);
	AWB_ISP_GAIN awb_gain;

	if (caminfo->pAwbHandle == NULL)
		return -1;
	caminfo->pAwbHandle->pAWB_GetWBIspGain(caminfo->pAwbHandle, &awb_gain);
	*u4RGain = awb_gain.Rgain;
	*u4GGain = (awb_gain.Grgain + awb_gain.Gbgain + 1) >> 1;
	*u4BGain = awb_gain.Bgain;
	return 0;
}

u32 AlgoMgr_GetLV(void)
{
	if (AE != NULL && AE->pAE_GetISO != NULL)
		return AE->pAE_GetCurLV(AE);
	return 0;
}

s32 AlgoMgr_GetBV(void)
{
	if (AE != NULL && AE->pAE_GetISO != NULL)
		return AE->pAE_GetCurBV(AE);
	return 0;
}

u32 AlgoMgr_SetAEScene(AE_SCENE scene)
{
	if (AE != NULL)
		AE->pAE_SetScene(AE, scene);
	return 0;
}

u8 AlgoMgr_GetAEHistMaxY(void)
{
	return AE != NULL ? AE->uHistMaxY : 0;
}

/* The exposure control gives X, X's confidence, Y, Y's confidence per window. */
u32 AlgoMgr_GetMVN(AlgoMV *pVector, u32 u4NumWin)
{
	s32 u4Vector[u4NumWin * 4];
	u32 i;

	if (pVector == NULL)
		return -1;
	if (AE != NULL && AE->pAE_GetMV != NULL)
		AE->pAE_GetMV(AE, u4Vector);
	for (i = 0; i < u4NumWin; i++) {
		pVector[i].i4XVector = u4Vector[i * 4];
		pVector[i].u4XConf = u4Vector[i * 4 + 1];
		pVector[i].i4YVector = u4Vector[i * 4 + 2];
		pVector[i].u4YConf = u4Vector[i * 4 + 3];
	}
	return 0;
}

u32 AlgoMgr_GetMV(AlgoMV *pVector)
{
	AlgoMgr_GetMVN(pVector, MV_NUM);
	return 0;
}

u32 AlgoMgr_GetMVGrid(void)
{
	return AE != NULL ? AE->u4GridNum : 0;
}

u32 AlgoMgr_GetModuleFN(u32 *pFN)
{
	PCameraInfo_t caminfo = libcamera_GetCameraInfo(NULL);

	if (caminfo->pCamsensorHandle == NULL)
		return -1;
	*pFN = caminfo->pCamsensorHandle->f_number;
	return 0;
}

u32 AlgoMgr_GetColorTemp(void)
{
	u16 color_temp;

	if (AWB == NULL)
		return 0;
	AWB->pAWB_GetColorTemp(AWB, &color_temp);
	return color_temp;
}

s32 AlgoMgr_GetColorTempRange(u16 *HighCT, u16 *LowCT)
{
	u16 high_ct = 0;
	u16 low_ct = 0;

	if (AWB != NULL)
		AWB->pAWB_GetCtHighLow(AWB, &high_ct, &low_ct);
	*HighCT = high_ct * 100;
	*LowCT = low_ct * 100;
	return 0;
}

s32 AlgoMgr_GetDayNightSwitchIndex(void)
{
	s32 s4DayNightSwitchIndex;

	if (AWB == NULL)
		return 0;
	AWB->pAWB_GetDayNightSwitchIndex(AWB, &s4DayNightSwitchIndex);
	return s4DayNightSwitchIndex;
}

u32 AlgoMgr_SetAWBApiMode(AWB_API_MODE mode)
{
	if (AWB != NULL)
		AWB->pAWB_SetApiMode(AWB, mode);
	return 0;
}

u32 AlgoMgr_GetIQIsoInd(void)
{
	u8 uIsoInd = 0;

	if (IQ != NULL && IQ->pIQ_GetIsoInd != NULL)
		IQ->pIQ_GetIsoInd(IQ, &uIsoInd);
	return uIsoInd;
}

u32 AlgoMgr_SetIQIsoInd(u8 uIsoInd)
{
	if (IQ != NULL && IQ->pIQ_SetIsoInd != NULL)
		IQ->pIQ_SetIsoInd(IQ, uIsoInd);
	return 0;
}

u32 AlgoMgr_GetParaMode(void)
{
	IQ_PARA_MODE uParaMod = IQ_PMOD_NOR;

	if (IQ != NULL && IQ->pIQ_GetParaMode != NULL)
		IQ->pIQ_GetParaMode(IQ, &uParaMod);
	return uParaMod;
}

u32 AlgoMgr_SetParaMode(IQ_PARA_MODE paraMod)
{
	if (IQ != NULL && IQ->pIQ_SetParaMode != NULL)
		IQ->pIQ_SetParaMode(IQ, paraMod);
	return 0;
}

u32 AlgoMgr_GetApiMode(void)
{
	IQ_API_MODE uApiMod = IQ_API_10;

	if (IQ != NULL && IQ->pIQ_GetApiMode != NULL)
		IQ->pIQ_GetApiMode(IQ, &uApiMod);
	return uApiMod;
}

u32 AlgoMgr_SetApiMode(IQ_API_MODE uApiMod)
{
	if (IQ != NULL && IQ->pIQ_SetApiMode != NULL)
		IQ->pIQ_SetApiMode(IQ, uApiMod);
	return 0;
}

u32 AlgoMgr_PQTOOL_IQTrigger(ALGOIQ IQSET)
{
	if (IQ != NULL && IQ->pIQ_SetIsoInd != NULL)
		IQ->pIQ_IQTrigger(IQ, IQSET.mod, IQSET.ip_ind);
	return 0;
}

u32 AlgoMgr_IQApiReset(IQ_OMX_ENUM omxInd)
{
	if (IQ != NULL && IQ->pIQ_ApiReset != NULL)
		IQ->pIQ_ApiReset(IQ, omxInd);
	return 0;
}

u32 AlgoMgr_GetAvgRGB(AlgoAvgRGB *pAvgRGB)
{
	u8 uAvgRGB[AVG_BLK_NUM * 3];
	int i, j;

	memset(uAvgRGB, 0, sizeof(uAvgRGB));
	if (AE != NULL)
		AE->pAE_GetAvgRGB(AE, uAvgRGB);
	for (i = 0; i < AVG_BLK_Y; i++) {
		for (j = 0; j < AVG_BLK_X; j++) {
			pAvgRGB[i * AVG_BLK_X + j].uAvgR = uAvgRGB[i * AVG_BLK_X + j];
			pAvgRGB[i * AVG_BLK_X + j].uAvgG = uAvgRGB[i * AVG_BLK_X + j + AVG_BLK_NUM];
			pAvgRGB[i * AVG_BLK_X + j].uAvgB = uAvgRGB[i * AVG_BLK_X + j + AVG_BLK_NUM * 2];
		}
	}
	return 0;
}

u32 AlgoMgr_GetAE_WDRRatio(u32 *pRatio)
{
	if (AE == NULL)
		return 0;
	return AE->pAE_GetWDRRatio(AE, pRatio);
}

bool AlgoMgr_Check3ATrigger(Algo3A e3AID)
{
	PCameraInfo_t caminfo = libcamera_GetCameraInfo(NULL);
	u32 u4ID = 0;

	switch (e3AID) {
	case eALGO3A_AE:
		u4ID = INT_TASK_AE;
		break;
	case eALGO3A_AWB:
		u4ID = INT_TASK_AWB;
		break;
	case eALGO3A_AF:
		u4ID = INT_TASK_AF;
		break;
	}
	return caminfo->pIspHalHandle->pHal_Check3ATrigger(caminfo->pIspHalHandle, (INT_TASK_TYPE)u4ID);
}
