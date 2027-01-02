#include "ispalgo_types.h"
#include "sigma_isp_general.h"
#include "mi_isp_3a_datatype.h"
#include "isp_3a_if.h"
#include "dbg_id.h"
#include "drv_cam_autowhitebalance.h"
#include "cam_os_wrapper.h"
#include "drv_ms_rwcfg.h"
#include "iq_utility.h"

#define clamp(val, lo, hi) (((val) < (lo)) ? (lo) : (((val) > (hi)) ? (hi) : (val)))
#define clamp_t(type, val, lo, hi) clamp((type)(val), (type)(lo), (type)(hi))
int Compare(const void *a, const void *b);
MS_U32 _InterpXBase(MS_U32 Xin, MS_U32 XinL, MS_U32 XinR, MS_U32 YinL, MS_U32 YinR, MS_U32 Base, MS_S32 BaseHalf);
MS_S32 pAWB_UpdateRegionWeightBase(cam_awb_handle_t *handle);
static int pAWB_UpdateLightAeraHighPrecision(cam_awb_handle_t *handle);
static MS_S32 pAWB_ApplyGain(cam_awb_handle_t *handle);
static MS_S32 pAWB_SetAllGain(cam_awb_handle_t *handle, MWB_GAIN sAwbGain);
static void pAWB_InitGain(cam_awb_handle_t *handle);
MS_U32 pAWB_InitParameters(cam_awb_handle_t *handle);
static MS_S32 pAWB_GetAreaOffset(cam_awb_handle_t *handle, MS_S32 PArea, MS_S32 PDefault, MS_S32 PCali, MS_S32 Ratio);
static MS_S32 pAWB_CaliLightArea(cam_awb_handle_t *handle, AWB_LIGHT_AREA *pCaliLightArea, MS_S32 DefaultRG_H, MS_S32 DefaultBG_H, MS_S32 CaliRG_H, MS_S32 CaliBG_H, MS_S32 X_Ratio, MS_S32 Y_Ratio);
static MS_S32 pAWB_InitCaliParam(cam_awb_handle_t *handle, MS_CAM_BOOL bLock);
static MS_S32 pAWB_CalcSumGain(cam_awb_handle_t *handle);
static MS_S32 pAWB_GetColorTempIndex(cam_awb_handle_t *handle, MS_U16 color_temp);
static MS_S32 pAWB_RBgainToXY(cam_awb_handle_t *handle, MS_U16 nRgain, MS_U16 nBgain, MS_S32 *x, MS_S32 *y);
static MS_S32 pAWB_GetLightAera(cam_awb_handle_t *handle, AWB_LIGHT_AREA *plightarea, MS_U32 lightnum, MS_S32 x, MS_S32 y);
static MS_S32 pAWB_GetLightAreaExt(cam_awb_handle_t *handle, AWB_LIGHT_AREA *plightarea, MS_U32 lightnum, MS_S32 x, MS_S32 y);
static void pAWB_GetLightAreaHighPrecisionCount(cam_awb_handle_t *handle, AWB_LIGHT_AREA *plightarea, MS_U32 lightnum, int x, int y, int index);
static MS_S32 pAWB_GetLightAeraUser(cam_awb_handle_t *handle, MS_S32 x, MS_S32 y, MS_U8 *nLightIdx, MS_CAM_BOOL *bExclude);
static MS_S32 pAWB_CheckIRoff(cam_awb_handle_t *handle);
static MS_S32 pAWB_GetStatisticsExt(cam_awb_handle_t *handle);
static MS_S32 pAWB_GetLightWeight(cam_awb_handle_t *handle, MS_U16 lightsouce, MS_U32 lv, MS_U16 *weight);
static MS_S32 pAWB_GetWeight(cam_awb_handle_t *handle, MS_U16 *weight_table, MS_U32 lv, MS_U16 *weight);
static MS_U32 pAWB_GetMixWeight(cam_awb_handle_t *handle, MS_U16 weight1, MS_U16 weight2);
static MS_CAM_BOOL pAWB_CheckRefWhitePoint(cam_awb_handle_t *handle);
MS_U32 pAWB_Ccm_Inter(MS_U32 showMSG, MS_U32 doInter, MS_U32 xin, MS_U32 xinL, MS_U32 xinR, MS_U32 yinL, MS_U32 yinR);
static MS_CAM_BOOL pAWB_MultiLS_CountSmooth(cam_awb_handle_t *handle, MS_U32 *LightCountSmooth);
static MS_CAM_BOOL pAWB_MultiLS_PeakCheck(cam_awb_handle_t *handle, MS_U32 *LightCountSmooth, MS_U8 *PeakCount, MS_U8 *PeakFirstInd, MS_U8 *PeakSecondInd, MS_U16 *PeakFirstCount, MS_U16 *PeakSecondCount);
static MS_CAM_BOOL pAWB_MultiLS_TargetRatioCalc(cam_awb_handle_t *handle, MS_U8 PeakFirstInd, MS_U8 PeakSecondInd, MS_U16 PeakFirstCount, MS_U16 PeakSecondCount);
static MS_CAM_BOOL pAWB_MultiLS_RatioSlowChange(cam_awb_handle_t *handle);
static MS_CAM_BOOL pAWB_MultiLS_CaliCcmCalc(cam_awb_handle_t *handle);
static MS_CAM_BOOL pAWB_MultiLS_Check(cam_awb_handle_t *handle);
static MS_CAM_BOOL pAWB_GetLightSource(cam_awb_handle_t *handle);
static MS_CAM_BOOL pAWB_GetUserLight(cam_awb_handle_t *handle);
static MS_S32 pAWB_GetDaylightGain(cam_awb_handle_t *handle, MS_U32 *rgain, MS_U32 *bgain);
static void pAWB_GetLightGain_GrayWorld(cam_awb_handle_t *handle, MS_U32 *rgain, MS_U32 *bgain);
static void pAWB_GetLightGain_Balance(cam_awb_handle_t *handle, MS_U32 *rgain, MS_U32 *bgain);
static void pAWB_GetLightGain_Normal(cam_awb_handle_t *handle, MS_U32 *rgain, MS_U32 *bgain);
static void pAWB_MixDaylightGain(cam_awb_handle_t *handle, MS_U32 default_rgain, MS_U32 default_bgain, MS_U32 *rgain, MS_U32 *bgain);
static void pAWB_MixUserGain(cam_awb_handle_t *handle, MS_U32 *rgain, MS_U32 *bgain);
static void pAWB_GetUserGain(cam_awb_handle_t *handle, MS_U32 *rgain, MS_U32 *bgain);
static void pAWB_GetPreferenceGain(cam_awb_handle_t *handle, MS_U32 *rgain, MS_U32 *bgain);
static MS_U32 pAWB_GetSmoothBySpeed(cam_awb_handle_t *handle, MS_U8 uSpeed, MS_U32 curr_value, MS_U32 final_value);
static MS_U16 pAWB_CalcColorTempByWeight(cam_awb_handle_t *handle);
static MS_S32 pAWB_ColorTempToGain(AWB_CT_CURVE *pCtCurve, MS_S32 nLightNum, MS_U32 nCT, MS_U32 *nCtRgain, MS_U32 *nCtBgain);
void pAWB_CheckSpecialCaseCnt(cam_awb_handle_t *handle, MS_S32 x, MS_S32 y);
void pAWB_CheckSpecialCaseRatio(cam_awb_handle_t *handle);
void pAWB_MixSpecialCasePreferGain(cam_awb_handle_t *handle, MS_U32 *rgain, MS_U32 *bgain);
static MS_S32 pAWB_SetSpecialCase(cam_awb_handle_t *handle, AWB_SPECIALCASE_PARAM *sSpecialParam);
static MS_S32 pAWB_GetSpecialCase(cam_awb_handle_t *handle, AWB_SPECIALCASE_PARAM *sSpecialParam);
static MS_S32 pAWB_GetSpecialCaseInfo(cam_awb_handle_t *handle, AWB_SPECIALCASE_INFO *sSpecialInfo);
static MS_CAM_BOOL pAWB_GetPrevGain2(cam_awb_handle_t *handle, MS_U32 *rgain, MS_U32 *bgain);
static void pAWB_ShowDebugLog(cam_awb_handle_t *handle);
static MS_CAM_BOOL pAWB_CalcGain(cam_awb_handle_t *handle);
static MS_CAM_BOOL pAWB_isConverged(cam_awb_handle_t *handle);
static MS_S32 pAWB_GainStrength(cam_awb_handle_t *handle);
static MS_S32 pAWB_Process(cam_awb_handle_t *handle);
static void pAWB_ManualGain(cam_awb_handle_t *handle);
static void pAWB_CTManualGain(cam_awb_handle_t *handle);
static MS_S32 pAWB_GetAwbAlgMode(cam_awb_handle_t *handle, MS_U16 *eAwbAlgMode);
static MS_S32 pAWB_SetAwbAlgMode(cam_awb_handle_t *handle, AWB_ALG_MODE eAwbAlgMode);
static MS_S32 pAWB_SetApiState(cam_awb_handle_t *handle, AWB_API_STATE state);
static MS_S32 pAWB_GetApiState(cam_awb_handle_t *handle, AWB_API_STATE *state);
static MS_S32 pAWB_SetApiMode(cam_awb_handle_t *handle, AWB_API_MODE mode);
static MS_S32 pAWB_GetApiMode(cam_awb_handle_t *handle, AWB_API_MODE *mode);
static MS_S32 pAWB_SetMode(cam_awb_handle_t *handle, AWB_MODE mode);
static MS_S32 pAWB_SetScene(cam_awb_handle_t *handle, AWB_SCENE scene);
static MS_S32 pAWB_SetFastMode(cam_awb_handle_t *handle, MS_CAM_BOOL enable);
static MS_S32 pAWB_SetGain(cam_awb_handle_t *handle, AWB_GAIN awb_gain);
static MS_S32 pAWB_SetCheckingIROff(cam_awb_handle_t *handle, MS_CAM_BOOL enable);
static MS_S32 pAWB_GetGain(cam_awb_handle_t *handle, AWB_GAIN *awb_gain);
MS_CAM_BOOL pAWB_GetLockStatus(cam_awb_handle_t *handle);
MS_CAM_BOOL pAWB_GetLockSupport(cam_awb_handle_t *handle);
static MS_U8 pAWB_IsStable(cam_awb_handle_t *handle);
static MS_S32 pAWB_Enable(cam_awb_handle_t *handle);
static MS_S32 pAWB_Disable(cam_awb_handle_t *handle);
static MS_S32 pAWB_GetSMState(cam_awb_handle_t *handle);
static MS_S32 pAWB_Pause(cam_awb_handle_t *handle);
static MS_S32 pAWB_Resume(cam_awb_handle_t *handle);
static MS_S32 pAWB_GetConvergeSpeed(cam_awb_handle_t *handle, MS_U8 *speed);
static MS_S32 pAWB_SetConvergeSpeed(cam_awb_handle_t *handle, MS_U8 speed);
static MS_S32 pAWB_GetConvergeThd(cam_awb_handle_t *handle, MS_U8 *InThreshold, MS_U8 *OutThreshold);
static MS_S32 pAWB_SetConvergeThd(cam_awb_handle_t *handle, MS_U8 InThreshold, MS_U8 OutThreshold);
static MS_S32 pAWB_GetGainStrength(cam_awb_handle_t *handle, MS_U8 *RGstreh, MS_U8 *BGstreh);
static MS_S32 pAWB_SetGainStrength(cam_awb_handle_t *handle, MS_U8 RGstreh, MS_U8 BGstreh);
static MS_S32 pAWB_GetCTMwb(cam_awb_handle_t *handle, AWB_CTMWB_PARAM *pCTMwb);
static MS_S32 pAWB_SetCTMwb(cam_awb_handle_t *handle, AWB_CTMWB_PARAM *sCTMwb);
static MS_S32 pAWB_SetStabilizer(cam_awb_handle_t *handle, AWB_STABILIZER_PARAM *pStabilizer);
static MS_S32 pAWB_GetStabilizer(cam_awb_handle_t *handle, AWB_STABILIZER_PARAM *pStabilizer);
static MS_S32 pAWB_GetAwbAttr(cam_awb_handle_t *handle, AWB_ATTR_S *pAwbAttr);
static MS_S32 pAWB_SetAwbAttr(cam_awb_handle_t *handle, AWB_ATTR_S *sAwbAttr);
static MS_S32 pAWB_GetAwbAdvMode(cam_awb_handle_t *handle, MS_U16 *eAwbAdvMode);
static MS_S32 pAWB_SetAwbAdvMode(cam_awb_handle_t *handle, MS_U16 eAwbAdvMode);
static MS_S32 pAWB_GetMwbAttr(cam_awb_handle_t *handle, MWB_ATTR_S *pMwbAttr);
static MS_S32 pAWB_SetMwbAttr(cam_awb_handle_t *handle, MWB_ATTR_S *sMwbAttr);
static MS_S32 pAWB_GetUserExtraArea(cam_awb_handle_t *handle, AWB_EXTRA_LT_S *pExtraAttr);
static MS_S32 pAWB_SetUserExtraArea(cam_awb_handle_t *handle, AWB_EXTRA_LT_S pExtraAttr);
static MS_S32 pAWB_LightAreaShift(cam_awb_handle_t *handle, AWB_LIGHT_AREA *pLightArea, MS_S32 nShiftX, MS_S32 nShiftY);
static MS_S32 pAWB_GetCTCalibParam(cam_awb_handle_t *handle, AWB_CT_CALIB_S *pAwbCalib);
static MS_S32 pAWB_SetCTCalibParam(cam_awb_handle_t *handle, AWB_CT_CALIB_S *pAwbCalib);
static MS_S32 pAWB_GetCurCTCalibParam(cam_awb_handle_t *handle, AWB_CT_PARAMS_S *pAwbCalib);
static MS_S32 pAWB_GetUnitCalibGain(cam_awb_handle_t *handle, MS_U16 *Rgain, MS_U16 *Bgain);
static MS_S32 pAWB_VerifyUnitCalibration(cam_awb_handle_t *handle, AWB_UNIT_CALIB_ATTR_S *sCalibData);
static MS_S32 pAWB_DoUnitCalibration(cam_awb_handle_t *handle, AWB_UNIT_CALIB_STATE nCalibState, AWB_UNIT_CALIB_ATTR_S *sCalibData);
static MS_S32 pAWB_ApplyUnitCalibration(cam_awb_handle_t *handle, AWB_UNIT_CALIB_ATTR_S *sCalibData);
static MS_S32 pAWB_GetCtLimit(cam_awb_handle_t *handle, AWB_CT_LIMIT_ATTR_S *sCtLimit);
static MS_S32 pAWB_SetCtLimit(cam_awb_handle_t *handle, AWB_CT_LIMIT_ATTR_S sCtLimit);
static MS_S32 pAWB_GetCtWeight(cam_awb_handle_t *handle, MS_U16 u2ColorTemp, MS_U8 uLvValue, MS_U8 *uWeight);
static MS_S32 pAWB_SetCtWeight(cam_awb_handle_t *handle, MS_U16 u2ColorTemp, MS_U8 uLvValue, MS_U8 uWeight);
static MS_S32 pAWB_GetLvColorTempWeight(cam_awb_handle_t *handle, MS_U16 uLvIndex, MS_U16 *pWeight);
static MS_S32 pAWB_SetLvColorTempWeight(cam_awb_handle_t *handle, MS_U16 uLvIndex, MS_U16 *pWeight);
static MS_S32 pAWB_GetPreferRRatio(cam_awb_handle_t *handle, MS_U16 uLvIndex, MS_U16 *pRatio);
static MS_S32 pAWB_SetPreferRRatio(cam_awb_handle_t *handle, MS_U16 uLvIndex, MS_U16 *pRatio);
static MS_S32 pAWB_GetPreferBRatio(cam_awb_handle_t *handle, MS_U16 uLvIndex, MS_U16 *pRatio);
static MS_S32 pAWB_SetPreferBRatio(cam_awb_handle_t *handle, MS_U16 uLvIndex, MS_U16 *pRatio);
static MS_S32 pAWB_GetWpWeight(cam_awb_handle_t *handle, MS_U16 *pWeight);
static MS_S32 pAWB_SetWpWeight(cam_awb_handle_t *handle, MS_U16 *pWeight);
static MS_S32 pAWB_GetWeightWin(cam_awb_handle_t *handle, MS_U32 *pWeight);
static MS_S32 pAWB_SetWeightWin(cam_awb_handle_t *handle, MS_U32 *pWeight);
static MS_S32 pAWB_GetWBIspGain(cam_awb_handle_t *handle, AWB_ISP_GAIN *IspGain);
static MS_S32 pAWB_GetColorTemp(cam_awb_handle_t *handle, MS_U16 *ColorTemp);
static void pAWB_ShowApiParameters(cam_awb_handle_t *handle);
static MS_S32 pAWB_SetBlockValidSize(cam_awb_handle_t *handle);
MS_S32 DoAwb(AwbHandle _handle, AwbInput_t *input_param, AwbOutput_t *output_param);
static MS_S32 pAWB_SetControlMode(cam_awb_handle_t *handle, MS_U16 mode);
static MS_S32 pAWB_GetControlMode(cam_awb_handle_t *handle, MS_U16 *mode);
static MS_S32 pAWB_GetCTStatistics(cam_awb_handle_t *handle, MS_U16 *u2Width, MS_U16 *u2Height, MS_U16 *pStatisX, MS_U16 *pStatisY);
static MS_S32 pAWB_SetCalibrationData(cam_awb_handle_t *handle, MS_U32 *pData, MS_U16 data_length);
static MS_S32 pAWB_GetDebugInfo(cam_awb_handle_t *handle, void *pDbgInfo);
static MS_S32 pAWB_SetDebugInfoByItem(cam_awb_handle_t *handle, void *pDbgBuf, MS_U32 u4Item);
static MS_S32 pAWB_GetDebugInfoByItem(cam_awb_handle_t *handle, void *pDbgBuf, MS_U32 u4Item);
static MS_S32 pAWB_GetParamFromCfg(cam_awb_handle_t *handle);
static MS_S32 pAWB_SetParamToCfg(cam_awb_handle_t *handle);
static void pAWB_GetDebugLevel(cam_awb_handle_t *handle);
static void pAWB_SetDebugParam(cam_awb_handle_t *handle);
void pAWB_InitFuncPtr(cam_awb_handle_t *handle);
AwbHandle AwbInit(ISP_DBGBUF_HANDLE CfgHandle, AwbInput_t *pInput, AwbOutput_t *pOutput);
MS_S32 AwbRelease(AwbHandle Handle);

MS_CAM_BOOL _gAwbRunOnce = MS_TRUE;
MS_U32 DivGTbl[256] =
{
    25600, 25600, 12800, 8533, 6400, 5120, 4267, 3657,
    3200, 2844, 2560, 2327, 2133, 1969, 1829, 1707,
    1600, 1506, 1422, 1347, 1280, 1219, 1164, 1113,
    1067, 1024, 985, 948, 914, 883, 853, 826,
    800, 776, 753, 731, 711, 692, 674, 656,
    640, 624, 610, 595, 582, 569, 557, 545,
    533, 522, 512, 502, 492, 483, 474, 465,
    457, 449, 441, 434, 427, 420, 413, 406,
    400, 394, 388, 382, 376, 371, 366, 361,
    356, 351, 346, 341, 337, 332, 328, 324,
    320, 316, 312, 308, 305, 301, 298, 294,
    291, 288, 284, 281, 278, 275, 272, 269,
    267, 264, 261, 259, 256, 253, 251, 249,
    246, 244, 242, 239, 237, 235, 233, 231,
    229, 227, 225, 223, 221, 219, 217, 215,
    213, 212, 210, 208, 206, 205, 203, 202,
    200, 198, 197, 195, 194, 192, 191, 190,
    188, 187, 186, 184, 183, 182, 180, 179,
    178, 177, 175, 174, 173, 172, 171, 170,
    168, 167, 166, 165, 164, 163, 162, 161,
    160, 159, 158, 157, 156, 155, 154, 153,
    152, 151, 151, 150, 149, 148, 147, 146,
    145, 145, 144, 143, 142, 141, 141, 140,
    139, 138, 138, 137, 136, 135, 135, 134,
    133, 133, 132, 131, 131, 130, 129, 129,
    128, 127, 127, 126, 125, 125, 124, 124,
    123, 122, 122, 121, 121, 120, 120, 119,
    119, 118, 117, 117, 116, 116, 115, 115,
    114, 114, 113, 113, 112, 112, 111, 111,
    110, 110, 109, 109, 108, 108, 108, 107,
    107, 106, 106, 105, 105, 104, 104, 104,
    103, 103, 102, 102, 102, 101, 101, 100,
};
MS_U8 MapX_Tbl[128] =
{
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 1,
    1, 1, 1, 1, 1, 1, 1, 1,
    1, 1, 1, 1, 1, 2, 2, 2,
    2, 2, 2, 2, 2, 2, 2, 2,
    2, 2, 2, 3, 3, 3, 3, 3,
    3, 3, 3, 3, 3, 3, 3, 3,
    3, 4, 4, 4, 4, 4, 4, 4,
    4, 4, 4, 4, 4, 4, 4, 4,
    5, 5, 5, 5, 5, 5, 5, 5,
    5, 5, 5, 5, 5, 5, 6, 6,
    6, 6, 6, 6, 6, 6, 6, 6,
    6, 6, 6, 6, 7, 7, 7, 7,
    7, 7, 7, 7, 7, 7, 7, 7,
    7, 7, 8, 8, 8, 8, 8, 8,
    8, 8, 8, 8, 8, 8, 8, 8,
};
MS_U8 MapY_Tbl[90] =
{
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 1, 1, 1, 1, 1, 1,
    1, 1, 1, 1, 2, 2, 2, 2,
    2, 2, 2, 2, 2, 2, 3, 3,
    3, 3, 3, 3, 3, 3, 3, 3,
    4, 4, 4, 4, 4, 4, 4, 4,
    4, 4, 5, 5, 5, 5, 5, 5,
    5, 5, 5, 5, 6, 6, 6, 6,
    6, 6, 6, 6, 6, 6, 7, 7,
    7, 7, 7, 7, 7, 7, 7, 7,
    8, 8, 8, 8, 8, 8, 8, 8,
    8, 8,
};
IspAwbStatis_t AwbIspStatis;
AWB_LIGHT_AREA AwbCaliLightArea[10];
AWB_LIGHT_AREA AwbCaliSpecialArea[8];
AWB_LIGHT_AREA AwbSpecialArea[8] =
{
    {54, 36, 54, 28, 68, 28, 68, 36},
    {59, 41, 59, 36, 65, 36, 65, 41},
    {84, 65, 84, 56, 94, 56, 94, 65},
    {105, 55, 105, 49, 125, 49, 125, 55},
    {1, 1, 1, 1, 1, 1, 1, 1},
    {1, 1, 1, 1, 1, 1, 1, 1},
    {1, 1, 1, 1, 1, 1, 1, 1},
    {1, 1, 1, 1, 1, 1, 1, 1},
};
AWB_RBGAIN AwbCaliLightGain[9];
AWB_RBGAIN AwbLightGain[9] =
{
    {1828, 1329},
    {1670, 1623},
    {1468, 1891},
    {1249, 2230},
    {1063, 2505},
    {887, 2706},
    {780, 2600},
    {1500, 1800},
    {1560, 1700},
};
MS_U16 AwbDynamicCTWeight[2][10] =
{
    {10, 20, 100, 200, 100, 20, 10, 10, 10, 10},
    {10, 20, 100, 200, 100, 20, 10, 10, 10, 10},
};
MS_U16 AwbLvWeight[10][18] =
{
    {100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100},
    {100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100},
    {100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100},
    {100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100},
    {100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100},
    {100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100},
    {100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100},
    {100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100},
    {100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100},
    {100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100},
};
MS_U16 AwbDefaultGainPercent[10][18];
MS_U16 AwbPreferenceRGain[10][18] =
{
    {100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100},
    {100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100},
    {100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100},
    {100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100},
    {100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100},
    {100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100},
    {100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100},
    {100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100},
    {100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100},
    {100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100},
};
MS_U16 AwbPreferenceBGain[10][18] =
{
    {100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100},
    {100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100},
    {100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100},
    {100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100},
    {100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100},
    {100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100},
    {100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100},
    {100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100},
    {100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100},
    {100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100},
};
MS_U16 AwbWpWeight[10] =
{
    100, 100, 100, 100, 100, 100, 100, 100,
    100, 100,
};
AWB_LIGHT_AREA AwbLightAreaTotal[10] =
{
    {30, 104, 30, 94, 42, 94, 42, 104},
    {34, 94, 34, 82, 48, 82, 48, 94},
    {38, 82, 38, 72, 54, 72, 54, 82},
    {46, 72, 46, 60, 65, 60, 65, 72},
    {52, 60, 52, 47, 75, 47, 75, 60},
    {65, 47, 65, 35, 90, 35, 90, 47},
    {90, 45, 90, 33, 108, 33, 108, 45},
    {108, 39, 108, 28, 136, 28, 136, 39},
    {136, 37, 136, 26, 140, 26, 140, 37},
    {140, 36, 140, 25, 144, 25, 144, 36},
};
AWB_LIGHT_AREA AwbLightAreaHighPreTotal[19] =
{
    {30, 104, 30, 94, 42, 94, 42, 104},
    {32, 99, 32, 88, 45, 88, 45, 99},
    {34, 94, 34, 82, 48, 82, 48, 94},
    {36, 88, 36, 75, 51, 75, 51, 88},
    {38, 82, 38, 72, 54, 72, 54, 82},
    {42, 75, 42, 66, 59, 66, 59, 75},
    {46, 72, 46, 60, 65, 60, 65, 72},
    {49, 66, 49, 53, 70, 53, 70, 66},
    {52, 60, 52, 47, 75, 47, 75, 60},
    {58, 53, 58, 41, 72, 41, 72, 53},
    {65, 47, 65, 35, 90, 35, 90, 47},
    {77, 46, 77, 34, 99, 34, 99, 46},
    {90, 45, 90, 33, 108, 33, 108, 45},
    {99, 42, 99, 30, 122, 30, 122, 42},
    {108, 39, 108, 28, 136, 28, 136, 39},
    {122, 38, 122, 27, 138, 27, 138, 38},
    {136, 37, 136, 26, 140, 26, 140, 37},
    {138, 36, 138, 25, 142, 25, 142, 36},
    {140, 36, 140, 25, 144, 25, 144, 36},
};
AWB_CT_CURVE AwbCaliCtCurve[10];
AWB_CT_CURVE AwbCtCurve[10] =
{
    {10000, 2275, 1024, 1024, 1329},
    {9000, 2275, 1024, 1024, 1329},
    {8000, 2275, 1024, 1024, 1329},
    {6500, 1530, 1024, 1024, 1864},
    {5000, 1277, 1024, 1024, 2242},
    {4000, 1075, 1024, 1024, 2576},
    {3000, 773, 1024, 1024, 3261},
    {2300, 700, 1024, 1024, 3300},
    {1500, 700, 1024, 1024, 3300},
    {1000, 700, 1024, 1024, 3300},
};
AWB_LIGHT_AREA AwbLightUserArea[4] =
{
    {1, 1, 1, 1, 1, 1, 1, 1},
    {1, 1, 1, 1, 1, 1, 1, 1},
    {1, 1, 1, 1, 1, 1, 1, 1},
    {1, 1, 1, 1, 1, 1, 1, 1},
};
AWB_LIGHT_USER AwbLightUserParam[4];
AWB_PURECOLOR_CFG AwbPureColorCfg[8] =
{
    {0, 20, 100, 0, 255, 0, 170, 3, 255, 255, 255, 0},
    {0, 20, 100, 0, 255, 0, 170, 3, 255, 255, 255, 0},
    {0, 0, 100, 0, 255, 0, 170, 3, 255, 255, 255, 0},
    {0, 6, 100, 0, 255, 0, 170, 3, 255, 255, 255, 0},
    {0, 10, 360, 0, 255, 0, 170, 4, 3, 255, 255, 0},
    {0, 0, 0, 0, 255, 0, 170, 3, 255, 255, 255, 0},
    {0, 0, 0, 0, 255, 0, 170, 3, 255, 255, 255, 0},
    {0, 0, 0, 0, 255, 0, 170, 3, 255, 255, 255, 0},
};

MS_U16 AwbDefaultGainPercent[10][18];

int Compare(const void *a, const void *b)
{
    int c = *(const int *)a;
    int d = *(const int *)b;

    if (c < d)
        return -1;
    else if (c == d)
        return 0;
    else
        return 1;
}

MS_U32 _InterpXBase(MS_U32 Xin, MS_U32 XinL, MS_U32 XinR, MS_U32 YinL, MS_U32 YinR, MS_U32 Base, MS_S32 BaseHalf)
{
    MS_S64 nDividend;
    MS_S64 nDivisor;
    MS_S64 nRemainder = 0;
    MS_S64 first_out;
    MS_U32 nResult;

    nDividend = Base * (Xin - XinL);
    nDivisor = XinR - XinL;
    first_out = CamOsMathDivS64(nDividend, nDivisor, &nRemainder);
    nDividend = first_out * ((MS_S64)YinR - YinL) + (MS_S64)Base * YinL + BaseHalf;
    nResult = CamOsMathDivS64(nDividend, Base, &nRemainder);
    return nResult;
}

static MS_S32 pAWB_RBgainToXY(cam_awb_handle_t *handle, MS_U16 nRgain, MS_U16 nBgain, MS_S32 *x, MS_S32 *y)
{
    MS_S32 nX;
    MS_S32 nY;

    nX = 102400 / nRgain;
    nY = 102400 / nBgain;
    *x = nX;
    *y = nY;
    return 0;
}

static MS_S32 pAWB_GetLightAera(cam_awb_handle_t *handle, AWB_LIGHT_AREA *plightarea, MS_U32 lightnum, MS_S32 x, MS_S32 y)
{
    MS_S32 index;
    MS_S32 light_area = lightnum;
    MS_S32 ratio;
    MS_S32 bound;

    for (index = 0; index < lightnum; index++)
    {
        if (plightarea[index].P0_X == plightarea[index].P1_X)
        {
            bound = plightarea[index].P0_X;
            if (bound > x)
                continue;
        }
        else if (plightarea[index].P1_Y != plightarea[index].P0_Y)
        {
            ratio = ((plightarea[index].P1_X - plightarea[index].P0_X) * 1024) / (plightarea[index].P1_Y - plightarea[index].P0_Y);
            bound = plightarea[index].P0_X + ((y - plightarea[index].P0_Y) * ratio) / 1024;
            if (bound > x)
                continue;
        }

        if (plightarea[index].P2_X == plightarea[index].P3_X)
        {
            bound = plightarea[index].P2_X;
            if (bound < x)
                continue;
        }
        else if (plightarea[index].P3_Y != plightarea[index].P2_Y)
        {
            ratio = ((plightarea[index].P3_X - plightarea[index].P2_X) * 1024) / (plightarea[index].P3_Y - plightarea[index].P2_Y);
            bound = plightarea[index].P2_X + ((y - plightarea[index].P2_Y) * ratio) / 1024;
            if (bound < x)
                continue;
        }

        if (plightarea[index].P1_Y <= y && y <= plightarea[index].P0_Y)
        {
            light_area = index;
            break;
        }
    }
    return light_area;
}

static void pAWB_GetLightAreaHighPrecisionCount(cam_awb_handle_t *handle, AWB_LIGHT_AREA *plightarea, MS_U32 lightnum, int x, int y, int index)
{
    int CtInd;
    int light_area;

    for (CtInd = handle->uLightStart * 2; CtInd <= handle->uLightEnd * 2; CtInd++)
    {
        if ((plightarea[CtInd].P0_X <= x) && (x <= plightarea[CtInd].P2_X) && (plightarea[CtInd].P1_Y <= y) && (y <= plightarea[CtInd].P0_Y))
        {
            light_area = CtInd;
            handle->sLightCountHighPre[light_area].u4SumR += handle->AwbInputParameter->pAwbStatis->Avgs[index].uAvgR;
            handle->sLightCountHighPre[light_area].u4SumG += handle->AwbInputParameter->pAwbStatis->Avgs[index].uAvgG;
            handle->sLightCountHighPre[light_area].u4SumB += handle->AwbInputParameter->pAwbStatis->Avgs[index].uAvgB;
            handle->sLightCountHighPre[light_area].u4Count++;
        }
    }
}

static MS_S32 pAWB_GetWeight(cam_awb_handle_t *handle, MS_U16 *weight_table, MS_U32 lv, MS_U16 *weight)
{
    MS_U32 lv_index;
    MS_U32 i;
    MS_S32 pointnum;
    MS_S32 weight1;
    MS_S32 weight2;
    MS_S32 final_weight;
    MS_U16 max_weight = 0;

    for (i = 0; i < 18; i++)
    {
        if (weight_table[i] > max_weight)
            max_weight = weight_table[i];
    }

    if (lv < 170)
    {
        lv_index = lv / 10;
        pointnum = lv % 10;
        weight1 = weight_table[lv_index];
        if (pointnum == 0)
        {
            *weight = weight1;
        }
        else
        {
            weight2 = weight_table[lv_index + 1];
            final_weight = (pointnum * (weight2 - weight1)) / 10 + weight1;
            if (final_weight < 0 || final_weight > max_weight)
            {
                *weight = (final_weight < 0) ? 0 : max_weight;
                CamOsPrintf("[%s] - pointnum = %03u, weight1 = %03u, weight2 = %03u, final weight= %03u\n", __FUNCTION__, pointnum, weight1, weight2, final_weight);
            }
            else
            {
                *weight = final_weight;
            }
        }
    }
    else
    {
        *weight = weight_table[17];
    }
    return 0;
}

static MS_U32 pAWB_GetMixWeight(cam_awb_handle_t *handle, MS_U16 weight1, MS_U16 weight2)
{
    MS_U16 weight;
    MS_U32 total;
    MS_U32 p1;
    MS_U32 p2;

    total = handle->sLightCount[handle->uLightFirst].u4Weight + handle->sLightCount[handle->uLightSecond].u4Weight;
    p1 = (handle->sLightCount[handle->uLightFirst].u4Weight * 100) / total;
    p2 = (handle->sLightCount[handle->uLightSecond].u4Weight * 100) / total;
    weight = (weight1 * p1 + weight2 * p2) / 100;

    return weight;
}

MS_S32 pAWB_UpdateRegionWeightBase(cam_awb_handle_t *handle)
{
    MS_S32 i, j;
    MS_U8 Min = 255;
    MS_U32 AwbWeightWin[9][9];

    memcpy(AwbWeightWin, handle->AwbWeightWin, sizeof(AwbWeightWin));
    qsort(AwbWeightWin, 81, sizeof(MS_U32), Compare);

    for (i = 0; i < 9; i++)
    {
        for (j = 0; j < 9; j++)
        {
            if ((AwbWeightWin[i][j] != 0) && (AwbWeightWin[i][j] < Min))
                Min = AwbWeightWin[i][j];
        }
    }

    handle->uRegionWeightBase = Min;

    return 0;
}

static int pAWB_UpdateLightAeraHighPrecision(cam_awb_handle_t *handle)
{
    int i, j;

    for (i = 0; i < 19; i++)
    {
        j = i >> 1;
        if ((i & 1) == 0)
        {
            handle->pLightAreaHighPrecision[i].P0_X = handle->pLightArea[j].P0_X;
            handle->pLightAreaHighPrecision[i].P0_Y = handle->pLightArea[j].P0_Y;
            handle->pLightAreaHighPrecision[i].P1_X = handle->pLightArea[j].P1_X;
            handle->pLightAreaHighPrecision[i].P1_Y = handle->pLightArea[j].P1_Y;
            handle->pLightAreaHighPrecision[i].P2_X = handle->pLightArea[j].P2_X;
            handle->pLightAreaHighPrecision[i].P2_Y = handle->pLightArea[j].P2_Y;
            handle->pLightAreaHighPrecision[i].P3_X = handle->pLightArea[j].P3_X;
            handle->pLightAreaHighPrecision[i].P3_Y = handle->pLightArea[j].P3_Y;
        }
        else
        {
            handle->pLightAreaHighPrecision[i].P0_X = (handle->pLightArea[j].P0_X + handle->pLightArea[j + 1].P0_X) / 2;
            handle->pLightAreaHighPrecision[i].P0_Y = (handle->pLightArea[j].P0_Y + handle->pLightArea[j + 1].P0_Y) / 2;
            handle->pLightAreaHighPrecision[i].P1_X = (handle->pLightArea[j].P1_X + handle->pLightArea[j + 1].P1_X) / 2;
            handle->pLightAreaHighPrecision[i].P1_Y = (handle->pLightArea[j].P1_Y + handle->pLightArea[j + 1].P1_Y) / 2;
            handle->pLightAreaHighPrecision[i].P2_X = (handle->pLightArea[j].P2_X + handle->pLightArea[j + 1].P2_X) / 2;
            handle->pLightAreaHighPrecision[i].P2_Y = (handle->pLightArea[j].P2_Y + handle->pLightArea[j + 1].P2_Y) / 2;
            handle->pLightAreaHighPrecision[i].P3_X = (handle->pLightArea[j].P3_X + handle->pLightArea[j + 1].P3_X) / 2;
            handle->pLightAreaHighPrecision[i].P3_Y = (handle->pLightArea[j].P3_Y + handle->pLightArea[j + 1].P3_Y) / 2;
        }
    }

    return 0;
}

static MS_S32 pAWB_ApplyGain(cam_awb_handle_t *handle)
{
    MS_U16 r_gain = handle->sApplyGain.Rgain;
    MS_U16 b_gain = handle->sApplyGain.Bgain;
    MS_U16 g_gain = 1024;
    MS_U32 ratio;

    if ((r_gain < 1024) && (r_gain < b_gain))
    {
        ratio = 1024 * 1024 / (r_gain + 1);
        r_gain = 1024;
        g_gain = ratio;
        b_gain = (b_gain * ratio) >> 10;
    }
    else if ((b_gain < 1024) && (b_gain < r_gain))
    {
        ratio = 1024 * 1024 / (b_gain + 1);
        b_gain = 1024;
        g_gain = ratio;
        r_gain = (r_gain * ratio) >> 10;
    }

    r_gain = CAM_OS_MAX(CAM_OS_MIN(r_gain, 8191), 1024);
    g_gain = CAM_OS_MAX(CAM_OS_MIN(g_gain, 8191), 1024);
    b_gain = CAM_OS_MAX(CAM_OS_MIN(b_gain, 8191), 1024);

    handle->sCurIspGain.Rgain = r_gain;
    handle->sCurIspGain.Grgain = g_gain;
    handle->sCurIspGain.Gbgain = g_gain;
    handle->sCurIspGain.Bgain = b_gain;

    handle->AwbOutputParameter->tGain.nRgain = r_gain;
    handle->AwbOutputParameter->tGain.nGrgain = g_gain;
    handle->AwbOutputParameter->tGain.nGbgain = g_gain;
    handle->AwbOutputParameter->tGain.nBgain = b_gain;
    handle->AwbOutputParameter->nColorTmp = handle->u2ColorTemp;

    return 0;
}

static MS_S32 pAWB_SetAllGain(cam_awb_handle_t *handle, MWB_GAIN sAwbGain)
{
    if ((sAwbGain.u2Rgain >= 0x2000) || (sAwbGain.u2Grgain >= 0x2000) || (sAwbGain.u2Gbgain >= 0x2000) || (sAwbGain.u2Bgain >= 0x2000))
        return -1;

    handle->sCurIspGain.Rgain = sAwbGain.u2Rgain;
    handle->sCurIspGain.Grgain = sAwbGain.u2Grgain;
    handle->sCurIspGain.Gbgain = sAwbGain.u2Gbgain;
    handle->sCurIspGain.Bgain = sAwbGain.u2Bgain;

    handle->AwbOutputParameter->tGain.nRgain = handle->sCurIspGain.Rgain;
    handle->AwbOutputParameter->tGain.nGrgain = handle->sCurIspGain.Grgain;
    handle->AwbOutputParameter->tGain.nGbgain = handle->sCurIspGain.Gbgain;
    handle->AwbOutputParameter->tGain.nBgain = handle->sCurIspGain.Bgain;

    return 0;
}

static void pAWB_InitGain(cam_awb_handle_t *handle)
{
    MS_U32 r_gain, g_gain, b_gain;
    MS_S32 i;

    handle->uRefWPInd = 3;
    r_gain = handle->sInitGain.Rgain;
    g_gain = handle->sInitGain.Ggain;
    b_gain = handle->sInitGain.Bgain;

    if ((r_gain == 1024) && (g_gain == 1024) && (b_gain == 1024))
    {
        r_gain = handle->pCtCurve[4].Rgain;
        b_gain = handle->pCtCurve[4].Bgain;
    }

    handle->sCurGain.Rgain = r_gain;
    handle->sCurGain.Ggain = g_gain;
    handle->sCurGain.Bgain = b_gain;
    handle->sApplyGain.Rgain = r_gain;
    handle->sApplyGain.Ggain = g_gain;
    handle->sApplyGain.Bgain = b_gain;
    handle->sCTGain.Rgain = r_gain;
    handle->sCTGain.Ggain = g_gain;
    handle->sCTGain.Bgain = b_gain;

    for (i = 0; i < 10; i++)
    {
        handle->asLightGain[i].Rgain = r_gain;
        handle->asLightGain[i].Bgain = b_gain;
    }

    for (i = 0; i < 8; i++)
    {
        handle->asPreGain[i].Rgain = r_gain;
        handle->asPreGain[i].Bgain = b_gain;
        handle->asPreGain[i].u4Confidence = 0;
        handle->asPreGain[i].u4FrameCnt = 0;
    }

    pAWB_ApplyGain(handle);
}

MS_U32 pAWB_InitParameters(cam_awb_handle_t *handle)
{
    MS_S32 i, j;
    MS_U32 UnitCcm[9] = {1024, 0, 0, 0, 1024, 0, 0, 0, 1024};
    MS_U32 CcmForLow[9] = {512, 384, 128, 0, 1024, 0, 52, 102, 870};
    MS_U32 CcmForHigh[9] = {870, 102, 52, 0, 1024, 0, 128, 384, 512};
    MS_U32 AwbWeightWin[9][9] =
    {
        {8, 8, 8, 8, 8, 8, 8, 8, 8},
        {8, 8, 8, 8, 8, 8, 8, 8, 8},
        {8, 8, 8, 8, 8, 8, 8, 8, 8},
        {8, 8, 8, 8, 8, 8, 8, 8, 8},
        {8, 8, 8, 8, 8, 8, 8, 8, 8},
        {8, 8, 8, 8, 8, 8, 8, 8, 8},
        {8, 8, 8, 8, 8, 8, 8, 8, 8},
        {8, 8, 8, 8, 8, 8, 8, 8, 8},
        {8, 8, 8, 8, 8, 8, 8, 8, 8},
    };

    memcpy(handle->AwbSpecialArea, AwbSpecialArea, sizeof(handle->AwbSpecialArea));
    memcpy(handle->AwbLightGain, AwbLightGain, sizeof(handle->AwbLightGain));
    memcpy(handle->AwbDynamicCTWeight, AwbDynamicCTWeight, sizeof(handle->AwbDynamicCTWeight));
    memcpy(handle->AwbLvWeight, AwbLvWeight, sizeof(handle->AwbLvWeight));
    memcpy(handle->AwbDefaultGainPercent, AwbDefaultGainPercent, sizeof(handle->AwbDefaultGainPercent));
    memcpy(handle->AwbPreferenceRGain, AwbPreferenceRGain, sizeof(handle->AwbPreferenceRGain));
    memcpy(handle->AwbPreferenceBGain, AwbPreferenceBGain, sizeof(handle->AwbPreferenceBGain));
    memcpy(handle->AwbLightArea, AwbLightAreaTotal, sizeof(handle->AwbLightArea));
    memcpy(handle->AwbLightAreaHighPreTotal, AwbLightAreaHighPreTotal, sizeof(handle->AwbLightAreaHighPreTotal));
    memcpy(handle->AwbCtCurve, AwbCtCurve, sizeof(handle->AwbCtCurve));
    memcpy(handle->AwbLightUserArea, AwbLightUserArea, sizeof(handle->AwbLightUserArea));
    memcpy(handle->AwbLightUserParam, AwbLightUserParam, sizeof(handle->AwbLightUserParam));
    memcpy(handle->AwbPureColorCfg, AwbPureColorCfg, sizeof(handle->AwbPureColorCfg));

    handle->pLightArea = handle->AwbLightArea;
    handle->pLightAreaHighPrecision = handle->AwbLightAreaHighPreTotal;
    handle->pSpecialArea = handle->AwbSpecialArea;
    handle->pPresetGain = handle->AwbLightGain;
    handle->pCtCurve = handle->AwbCtCurve;
    handle->u2LumMax = 224;
    handle->u2LumMin = 4;
    handle->u2CnvgThd = 40;
    handle->u2CnvgOutThd = 64;
    handle->u2CountThd = 20;
    handle->u2StatisBlkValidX = 4;
    handle->u2StatisBlkValidY = 2;
    handle->uSpeed = 20;
    handle->u4FrameCntDiffThd = 20;
    handle->uLightNum = 10;
    handle->uLightStart = 2;
    handle->uLightEnd = 7;
    handle->eAwbState = AWB_SM_CAL;
    handle->eAwbCtrlMode = AWB_CONTROL_AUTO;
    handle->eAwbSceneMode = AWB_SCENE_DAYLIGHT;
    handle->eAwbAlgMode = AWB_ALG_NORMAL;
    handle->eAwbAdvMode = AWB_ADV_DEFAULT;
    handle->sGainConfig.uDither = 0;
    handle->sGainConfig.uBeforeNoise = 0;
    handle->IsStable = 0;
    handle->bEnableAvgRGB = MS_FALSE;
    handle->u2CaliLightNum = 0;
    handle->bForceUpdate = MS_TRUE;
    handle->u4EffectTotalCount = 11520;

    memset(handle->u4ChkWpWeight, 0, sizeof(handle->u4ChkWpWeight));
    for (i = 0; i < 10; i++)
        handle->AwbWpWeight[i] = 100;

    handle->u2IROffYmin = 10;
    handle->u2IROffRatio = 1280;
    handle->u2IROffCountThd = 80;
    handle->u4IROffCount = 0;
    handle->u4IROffTotalCount = 0;
    handle->u2IROffStableThd = 10;
    handle->u2IROffStableCnt = 0;
    handle->IsIROff = MS_TRUE;
    handle->bCheckIROff = MS_FALSE;
    handle->u2SubSampleX = 2;
    handle->u2SubSampleY = 1;
    handle->u2StatisW = 128;
    handle->u2StatisH = 90;
    handle->u2LtCoordXMax = 800;
    handle->u2LtCoordYMax = 800;
    handle->bDoInitFrameCnt = MS_TRUE;
    handle->uDoFastAWBThr = 30;

    handle->bEnableUserArea = MS_FALSE;
    for (i = 0; i < 4; i++)
    {
        handle->sUserArea[i].u2WhiteRgain = 1024;
        handle->sUserArea[i].u2WhiteBgain = 1024;
        handle->sUserArea[i].u2LvValue = 0;
        handle->sUserArea[i].uAreaSize = 1;
        handle->sUserArea[i].bExclude = MS_TRUE;
    }

    handle->sMwbAttr.u2Rgain = 1024;
    handle->sMwbAttr.u2Grgain = 1024;
    handle->sMwbAttr.u2Gbgain = 1024;
    handle->sMwbAttr.u2Bgain = 1024;
    handle->sCTMwbAttr.strParam.u4CT = 5000;
    handle->sCTMwbAttr.strInfo.u2Rgain = handle->AwbCtCurve[4].Rgain;
    handle->sCTMwbAttr.strInfo.u2Grgain = 1024;
    handle->sCTMwbAttr.strInfo.u2Gbgain = 1024;
    handle->sCTMwbAttr.strInfo.u2Bgain = handle->AwbCtCurve[4].Bgain;
    handle->uRGStrength = 128;
    handle->uBGStrength = 128;
    handle->sCtLimitAttr.u2MaxRgain = 8191;
    handle->sCtLimitAttr.u2MinRgain = 256;
    handle->sCtLimitAttr.u2MaxBgain = 8191;
    handle->sCtLimitAttr.u2MinBgain = 256;
    handle->u2ColorTempUnit = 100;
    handle->u2AreaXMax = 800;
    handle->u2AreaXMin = 0;
    handle->u2AreaYMax = 800;
    handle->u2AreaYMin = 0;
    handle->u2AreaSizeMax = 32;
    handle->uAreaScaleMax = 16;
    handle->uAreaScale = 0;
    handle->eAwbApiState = AWB_API_STATE_NORMAL;
    handle->eAwbApiMode = AWB_API_MODE_AUTO;
    memset(&handle->sExtraAttr, 0, sizeof(handle->sExtraAttr));

    handle->pAWB_GetParamFromCfg(handle);

    handle->sCalibGlobalAttr.u2RefColorTemp = handle->pCtCurve[3].ColorTemp;
    handle->sCalibGlobalAttr.Rgain = handle->pCtCurve[3].Rgain;
    handle->sCalibGlobalAttr.Bgain = handle->pCtCurve[3].Bgain;
    handle->u2ColorTemp = handle->pCtCurve[4].ColorTemp;
    handle->pAWB_GetCTCalibParam(handle, &handle->sCtCalibAttr);

    pAWB_InitGain(handle);

    handle->u4IntervalFrameCount = 1;
    handle->u4ProcessFrameCount = 0;
    handle->u4GainStableCount = 0;
    handle->uRefWPStableCount = 0;

    handle->sMultiLSAttr.bEnable = MS_FALSE;
    handle->sMultiLSAttr.bMultiLSDetected = MS_FALSE;
    handle->sMultiLSAttr.bApiCcmUpdate = MS_FALSE;
    handle->sMultiLSAttr.Rratio_Target = 0;
    handle->sMultiLSAttr.Bratio_Target = 0;
    handle->sMultiLSAttr.Rratio_Current = 0;
    handle->sMultiLSAttr.Bratio_Current = 0;
    handle->sMultiLSAttr.Rratio_Previous = 0;
    handle->sMultiLSAttr.Bratio_Previous = 0;
    handle->sMultiLSAttr.uSensitive = 5;
    handle->sMultiLSAttr.uCaliStrength = 100;
    for (i = 0; i < 9; i++)
    {
        handle->sMultiLSAttr.u2CcmForLow[i] = CcmForLow[i];
        handle->sMultiLSAttr.u2CcmForHigh[i] = CcmForHigh[i];
        handle->AwbOutputParameter->nMultiLS_CaliCCM[i] = UnitCcm[i];
    }
    handle->AwbOutputParameter->nMultiLS_CaliCCMUpdate = MS_FALSE;
    handle->AwbInputParameter->nColorToGrayFlag = 0;
    handle->AwbInputParameter->nGrayToColorFlag = 0;

    handle->sStabilizer.strParam.bEnable = MS_FALSE;
    handle->sStabilizer.strParam.u2GlbGainThd = 64;
    handle->sStabilizer.strParam.u2CountThd = 2;
    handle->sStabilizer.strParam.u2ForceTriGainThd = 150;
    handle->sStabilizer.strInfo.RefGW.Rgain = 8191;
    handle->sStabilizer.strInfo.RefGW.Bgain = 8191;
    handle->sStabilizer.strInfo.CurGW.Rgain = 0;
    handle->sStabilizer.strInfo.CurGW.Bgain = 0;

    handle->sSpecial.strParam.u4CaseNum = 0;
    memset(handle->sSpecial.strParam.strCase, 0, sizeof(handle->sSpecial.strParam.strCase));
    for (i = 0; i < 4; i++)
    {
        for (j = 0; j < 10; j++)
        {
            handle->sSpecial.strParam.strCase[i].u2Weight[j] = 100;
            handle->sSpecial.strInfo.u2CaseWeight[i][j] = 100;
        }
        handle->sSpecial.strParam.strCase[i].u4PreferCT = 5000;
        handle->sSpecial.strParam.strCase[i].u2PreferRgain = 1024;
        handle->sSpecial.strParam.strCase[i].u2PreferBgain = 1024;
        handle->sSpecial.strInfo.u2SpecialRgain[i] = 1024;
        handle->sSpecial.strInfo.u2SpecialBgain[i] = 1024;
        handle->sSpecial.u4HistCaseRatio[i] = 0;
    }

    memcpy(handle->AwbWeightWin, AwbWeightWin, sizeof(handle->AwbWeightWin));
    pAWB_UpdateRegionWeightBase(handle);

    return 0;
}

static MS_U32 pAWB_GetSmoothBySpeed(cam_awb_handle_t *handle, MS_U8 uSpeed, MS_U32 curr_value, MS_U32 final_value)
{
    MS_U32 change_gain;

    if (uSpeed < 100)
    {
        change_gain = (curr_value * (100 - uSpeed) + final_value * uSpeed) / 100;
        if (curr_value != final_value && change_gain == curr_value)
        {
            if (final_value > change_gain)
                change_gain++;
            else
                change_gain--;
        }
    }
    else
    {
        change_gain = final_value;
    }
    return change_gain;
}

MS_U32 pAWB_Ccm_Inter(MS_U32 showMSG, MS_U32 doInter, MS_U32 xin, MS_U32 xinL, MS_U32 xinR, MS_U32 yinL, MS_U32 yinR)
{
    MS_U32 out2;
    MS_S32 yinR2;
    MS_S32 yinL2;

    yinR2 = (yinR > 0x1000) ? (MS_S32)(yinR - 0x2000) : (MS_S32)yinR;
    yinL2 = (yinL > 0x1000) ? (MS_S32)(yinL - 0x2000) : (MS_S32)yinL;

    if (doInter == 1 && yinR != yinL)
    {
        if (xin > xinR)
        {
            out2 = yinR;
        }
        else if (xin < xinL)
        {
            out2 = yinL;
        }
        else
        {
            MS_U32 out;

            out = _InterpXBase(xin, xinL, xinR, yinL2, yinR2, 1024, 512);
            out2 = out;
        }
    }
    else
    {
        out2 = yinR;
    }
    return out2;
}

static MS_S32 pAWB_SetSpecialCase(cam_awb_handle_t *handle, AWB_SPECIALCASE_PARAM *sSpecialParam)
{
    MS_U32 i;

    if (sSpecialParam->u4CaseNum > 4)
    {
        CamOsPrintf("[%s] At most 4 cases, not %u\n", __FUNCTION__, sSpecialParam->u4CaseNum);
        return -1;
    }

    for (i = 0; i < sSpecialParam->u4CaseNum; i++)
    {
        const AWB_SPECIALCASE_CASE_S *pCase = &sSpecialParam->strCase[i];

        if ((pCase->uGroup1_ZoneNum > 8) || (pCase->uGroup2_ZoneNum > 8) || (pCase->uGroup1_CntLutNodeNum > 4) ||
            (pCase->uGroup2_CntLutNodeNum > 4) || (pCase->uBvLutNodeNum > 4))
        {
            CamOsPrintf("[%s] Case %u: too many zones or nodes\n", __FUNCTION__, i);
            return -1;
        }
    }

    memcpy(&handle->sSpecial.strParam, sSpecialParam, sizeof(AWB_SPECIALCASE_PARAM));
    return 0;
}

static MS_S32 pAWB_GetSpecialCase(cam_awb_handle_t *handle, AWB_SPECIALCASE_PARAM *sSpecialParam)
{
    memcpy(sSpecialParam, &handle->sSpecial.strParam, sizeof(AWB_SPECIALCASE_PARAM));
    return 0;
}

static MS_S32 pAWB_GetSpecialCaseInfo(cam_awb_handle_t *handle, AWB_SPECIALCASE_INFO *sSpecialInfo)
{
    memcpy(sSpecialInfo, &handle->sSpecial.strInfo, sizeof(AWB_SPECIALCASE_INFO));
    return 0;
}

static MS_S32 pAWB_SetStabilizer(cam_awb_handle_t *handle, AWB_STABILIZER_PARAM *pStabilizer)
{
    handle->sStabilizer.strParam = *pStabilizer;

    return 0;
}

static MS_S32 pAWB_GetStabilizer(cam_awb_handle_t *handle, AWB_STABILIZER_PARAM *pStabilizer)
{
    *pStabilizer = handle->sStabilizer.strParam;

    return 0;
}

static MS_S32 pAWB_GetAreaOffset(cam_awb_handle_t *handle, MS_S32 PArea, MS_S32 PDefault, MS_S32 PCali, MS_S32 Ratio)
{
    MS_S32 PTarget;

    if (PArea > PDefault)
        PTarget = PCali + (Ratio * (PArea - PDefault)) / 100;
    else
        PTarget = PCali - (Ratio * (PDefault - PArea)) / 100;
    return PTarget;
}

static MS_S32 pAWB_CaliLightArea(cam_awb_handle_t *handle, AWB_LIGHT_AREA *pCaliLightArea, MS_S32 DefaultRG_H, MS_S32 DefaultBG_H, MS_S32 CaliRG_H, MS_S32 CaliBG_H, MS_S32 X_Ratio, MS_S32 Y_Ratio)
{
    MS_S32 nReturn = -1;

    pCaliLightArea->P0_X = pAWB_GetAreaOffset(handle, pCaliLightArea->P0_X, DefaultRG_H, CaliRG_H, X_Ratio);
    if (pCaliLightArea->P0_X < 2)
        return nReturn;
    pCaliLightArea->P0_Y = pAWB_GetAreaOffset(handle, pCaliLightArea->P0_Y, DefaultBG_H, CaliBG_H, Y_Ratio);
    if (pCaliLightArea->P0_Y < 2)
        return nReturn;
    pCaliLightArea->P1_X = pAWB_GetAreaOffset(handle, pCaliLightArea->P1_X, DefaultRG_H, CaliRG_H, X_Ratio);
    if (pCaliLightArea->P1_X < 2)
        return nReturn;
    pCaliLightArea->P1_Y = pAWB_GetAreaOffset(handle, pCaliLightArea->P1_Y, DefaultBG_H, CaliBG_H, Y_Ratio);
    if (pCaliLightArea->P1_Y < 2)
        return nReturn;
    pCaliLightArea->P2_X = pAWB_GetAreaOffset(handle, pCaliLightArea->P2_X, DefaultRG_H, CaliRG_H, X_Ratio);
    if (pCaliLightArea->P2_X < 2)
        return nReturn;
    pCaliLightArea->P2_Y = pAWB_GetAreaOffset(handle, pCaliLightArea->P2_Y, DefaultBG_H, CaliBG_H, Y_Ratio);
    if (pCaliLightArea->P2_Y < 2)
        return nReturn;
    pCaliLightArea->P3_X = pAWB_GetAreaOffset(handle, pCaliLightArea->P3_X, DefaultRG_H, CaliRG_H, X_Ratio);
    if (pCaliLightArea->P3_X < 2)
        return nReturn;
    pCaliLightArea->P3_Y = pAWB_GetAreaOffset(handle, pCaliLightArea->P3_Y, DefaultBG_H, CaliBG_H, Y_Ratio);
    if (pCaliLightArea->P3_Y < 2)
        return nReturn;
    nReturn = 0;
    return nReturn;
}

static MS_S32 pAWB_InitCaliParam(cam_awb_handle_t *handle, MS_CAM_BOOL bLock)
{
    MS_U16 i;
    MS_S32 X_Ratio = 100;
    MS_S32 Y_Ratio = 100;
    MS_S32 CaliRG_H;
    MS_S32 CaliBG_H;
    MS_S32 DefaultRG_H;
    MS_S32 DefaultBG_H;
    MS_S32 CaliRG_L;
    MS_S32 CaliBG_L;
    MS_S32 DefaultRG_L;
    MS_S32 DefaultBG_L;
    MS_U32 nRgain;
    MS_U32 nBgain;
    MS_S32 nReturn = 0;
    AWB_LIGHT_AREA pCaliSpecialArea[8];
    AWB_LIGHT_AREA pCaliLightArea[10];

    if ((handle->u2CaliLightNum != 1) && (handle->u2CaliLightNum != 2))
    {
        memcpy(handle->AwbCaliLightArea, handle->AwbLightArea, sizeof(AWB_LIGHT_AREA) * handle->uLightNum);
        return -1;
    }

    CaliRG_H = 102400 / handle->asCaliGain[1].Rgain;
    CaliBG_H = 102400 / handle->asCaliGain[1].Bgain;
    DefaultRG_H = 102400 / handle->asCaliGain[0].Rgain;
    DefaultBG_H = 102400 / handle->asCaliGain[0].Bgain;

    if (handle->u2CaliLightNum == 2)
    {
        DefaultRG_L = 102400 / handle->asCaliGain[2].Rgain;
        DefaultBG_L = 102400 / handle->asCaliGain[2].Bgain;
        if ((DefaultRG_H != DefaultRG_L) && (DefaultBG_H != DefaultBG_L))
        {
            CaliRG_L = 102400 / handle->asCaliGain[3].Rgain;
            X_Ratio = ((CaliRG_L - CaliRG_H) * 100) / (DefaultRG_L - DefaultRG_H);
            CaliBG_L = 102400 / handle->asCaliGain[3].Bgain;
            Y_Ratio = ((CaliBG_H - CaliBG_L) * 100) / (DefaultBG_H - DefaultBG_L);
        }
    }

    memcpy(pCaliLightArea, handle->AwbLightArea, sizeof(AWB_LIGHT_AREA) * handle->uLightNum);
    for (i = 0; i < handle->uLightNum; i++)
    {
        if ((handle->AwbLightArea[i].P0_X > 1) && (handle->AwbLightArea[i].P0_Y > 1) && (handle->AwbLightArea[i].P1_X > 1) && (handle->AwbLightArea[i].P1_Y > 1) &&
            (handle->AwbLightArea[i].P2_X > 1) && (handle->AwbLightArea[i].P2_Y > 1) && (handle->AwbLightArea[i].P3_X > 1) && (handle->AwbLightArea[i].P3_Y > 1))
        {
            nReturn = pAWB_CaliLightArea(handle, &pCaliLightArea[i], DefaultRG_H, DefaultBG_H, CaliRG_H, CaliBG_H, X_Ratio, Y_Ratio);
            if (nReturn == -1)
                return nReturn;
        }
    }

    if (nReturn == 0)
    {
        memcpy(handle->AwbCaliLightArea, pCaliLightArea, sizeof(AWB_LIGHT_AREA) * handle->uLightNum);

        memcpy(pCaliSpecialArea, handle->AwbSpecialArea, sizeof(pCaliSpecialArea));
        for (i = 0; i < 5; i++)
        {
            if ((handle->AwbSpecialArea[i].P0_X > 1) && (handle->AwbSpecialArea[i].P0_Y > 1) && (handle->AwbSpecialArea[i].P1_X > 1) && (handle->AwbSpecialArea[i].P1_Y > 1) &&
                (handle->AwbSpecialArea[i].P2_X > 1) && (handle->AwbSpecialArea[i].P2_Y > 1) && (handle->AwbSpecialArea[i].P3_X > 1) && (handle->AwbSpecialArea[i].P3_Y > 1))
            {
                nReturn = pAWB_CaliLightArea(handle, &pCaliSpecialArea[i], DefaultRG_H, DefaultBG_H, CaliRG_H, CaliBG_H, X_Ratio, Y_Ratio);
                if (nReturn == -1)
                    return nReturn;
            }
        }

        if (nReturn == 0)
        {
            memcpy(handle->AwbCaliSpecialArea, pCaliSpecialArea, sizeof(pCaliSpecialArea));

            for (i = 0; i < 9; i++)
            {
                handle->AwbCaliLightGain[i].Rgain = handle->AwbLightGain[i].Rgain * handle->asCaliGain[1].Rgain / handle->asCaliGain[0].Rgain;
                handle->AwbCaliLightGain[i].Bgain = handle->AwbLightGain[i].Bgain * handle->asCaliGain[1].Bgain / handle->asCaliGain[0].Bgain;
            }

            for (i = 0; i < 10; i++)
            {
                nBgain = 204800 / (pCaliLightArea[i].P0_Y + pCaliLightArea[i].P1_Y);
                nRgain = 204800 / (pCaliLightArea[i].P0_X + pCaliLightArea[i].P3_X);
                handle->pCtCurve[i].Rgain = nRgain;
                handle->pCtCurve[i].Bgain = nBgain;
            }

            handle->pLightArea = handle->AwbCaliLightArea;
            pAWB_UpdateLightAeraHighPrecision(handle);
            handle->pSpecialArea = handle->AwbCaliSpecialArea;
            handle->pPresetGain = handle->AwbCaliLightGain;
        }
    }

    return nReturn;
}

static MS_S32 pAWB_CalcSumGain(cam_awb_handle_t *handle)
{
    MS_U64 SumR = 0;
    MS_U64 SumG = 0;
    MS_U64 SumB = 0;
    MS_U32 i;
    MS_U32 RGain;
    MS_U32 BGain;
    MS_U64 RGainRemainder = 0;
    MS_U64 BGainRemainder = 0;

    for (i = 0; i < 128 * 90; i++)
    {
        if ((handle->AwbInputParameter->pAwbStatis->Avgs[i].uAvgR < handle->u2LumMax) && (handle->AwbInputParameter->pAwbStatis->Avgs[i].uAvgR > handle->u2LumMin) &&
            (handle->AwbInputParameter->pAwbStatis->Avgs[i].uAvgG < handle->u2LumMax) && (handle->AwbInputParameter->pAwbStatis->Avgs[i].uAvgG > handle->u2LumMin) &&
            (handle->AwbInputParameter->pAwbStatis->Avgs[i].uAvgB < handle->u2LumMax) && (handle->AwbInputParameter->pAwbStatis->Avgs[i].uAvgB > handle->u2LumMin))
        {
            SumR += handle->AwbInputParameter->pAwbStatis->Avgs[i].uAvgR;
            SumG += handle->AwbInputParameter->pAwbStatis->Avgs[i].uAvgG;
            SumB += handle->AwbInputParameter->pAwbStatis->Avgs[i].uAvgB;
        }
    }

    SumG = CAM_OS_MAX(SumG, 1);
    RGain = CamOsMathDivU64(SumG << 10, CAM_OS_MAX(SumR, 1), &RGainRemainder);
    BGain = CamOsMathDivU64(SumG << 10, CAM_OS_MAX(SumB, 1), &BGainRemainder);

    handle->sCurGain.Rgain = RGain;
    handle->sCurGain.Bgain = BGain;
    handle->sApplyGain.Rgain = RGain;
    handle->sApplyGain.Bgain = BGain;
    pAWB_ApplyGain(handle);

    return 0;
}

static MS_S32 pAWB_GetColorTempIndex(cam_awb_handle_t *handle, MS_U16 color_temp)
{
    MS_S32 i;

    for (i = 0; i < handle->uLightNum; i++)
    {
        if (color_temp >= handle->pCtCurve[i].ColorTemp)
            break;
    }

    return i;
}

static MS_S32 pAWB_GetLightAreaExt(cam_awb_handle_t *handle, AWB_LIGHT_AREA *plightarea, MS_U32 lightnum, MS_S32 x, MS_S32 y)
{
    MS_S32 index;
    MS_S32 light_area = lightnum;
    MS_S32 ratio;
    MS_S32 bound;

    for (index = handle->uLightStart; index <= handle->uLightEnd; index++)
    {
        if (plightarea[index].P0_X == plightarea[index].P1_X)
        {
            bound = plightarea[index].P0_X;
            if (bound > x)
                continue;
        }
        else if (plightarea[index].P1_Y != plightarea[index].P0_Y)
        {
            ratio = ((plightarea[index].P1_X - plightarea[index].P0_X) * 1024) / (plightarea[index].P1_Y - plightarea[index].P0_Y);
            bound = plightarea[index].P0_X + ((y - plightarea[index].P0_Y) * ratio) / 1024;
            if (bound > x)
                continue;
        }

        if (plightarea[index].P2_X == plightarea[index].P3_X)
        {
            bound = plightarea[index].P2_X;
            if (bound < x)
                continue;
        }
        else if (plightarea[index].P3_Y != plightarea[index].P2_Y)
        {
            ratio = ((plightarea[index].P3_X - plightarea[index].P2_X) * 1024) / (plightarea[index].P3_Y - plightarea[index].P2_Y);
            bound = plightarea[index].P2_X + ((y - plightarea[index].P2_Y) * ratio) / 1024;
            if (bound < x)
                continue;
        }

        if ((plightarea[index].P1_Y <= y) && (y <= plightarea[index].P0_Y))
        {
            light_area = index;
            break;
        }
    }

    return light_area;
}

static MS_S32 pAWB_GetLightAeraUser(cam_awb_handle_t *handle, MS_S32 x, MS_S32 y, MS_U8 *nLightIdx, MS_CAM_BOOL *bExclude)
{
    MS_S32 light_area;

    light_area = pAWB_GetLightAera(handle, handle->AwbLightUserArea, 4, x, y);
    *nLightIdx = 4;
    if (light_area < 4)
    {
        *nLightIdx = light_area;
        *bExclude = handle->AwbLightUserParam[light_area].bExclude;
    }

    return 0;
}

static MS_S32 pAWB_CheckIRoff(cam_awb_handle_t *handle)
{
    MS_S32 x;
    MS_S32 y;
    MS_S32 ss_cnt = 0;
    MS_U32 acc_r;
    MS_U32 acc_g;
    MS_U32 acc_b;
    MS_U32 max_acc;
    MS_U32 min_acc;
    MS_U32 ratio_acc;

    handle->u4IROffCount = 0;
    handle->u4IROffTotalCount = 0;
    for (y = 0; y < 90; y++)
    {
        for (x = 0; x < 128; x++)
        {
            acc_r = handle->AwbInputParameter->pAwbStatis->Avgs[ss_cnt].uAvgR;
            acc_g = handle->AwbInputParameter->pAwbStatis->Avgs[ss_cnt].uAvgG;
            acc_b = handle->AwbInputParameter->pAwbStatis->Avgs[ss_cnt].uAvgB;
            max_acc = CAM_OS_MAX(CAM_OS_MAX(acc_r, acc_g), acc_b);
            min_acc = CAM_OS_MIN(CAM_OS_MIN(acc_r, acc_g), acc_b);
            if (acc_g >= handle->u2IROffYmin)
            {
                min_acc = (min_acc == 0) ? 1 : min_acc;
                ratio_acc = (max_acc << 10) / min_acc;
                if (ratio_acc > handle->u2IROffRatio)
                    handle->u4IROffCount++;
            }
            ss_cnt++;
        }
    }

    if (handle->u4IROffCount > handle->u2IROffCountThd * 11520 / 100)
        handle->u2IROffStableCnt++;
    else
        handle->u2IROffStableCnt = 0;

    if (handle->u2IROffStableCnt >= handle->u2IROffStableThd)
    {
        handle->u2IROffStableCnt = handle->u2IROffStableThd;
        handle->IsIROff = MS_TRUE;
    }
    else
    {
        handle->IsIROff = MS_FALSE;
    }

    return 0;
}

static MS_S32 pAWB_GetStatisticsExt(cam_awb_handle_t *handle)
{
    MS_U32 rg_ratio;
    MS_U32 bg_ratio;
    MS_U32 lightsource;
    MS_U8 user_idx = 4;
    MS_CAM_BOOL bExclude = MS_FALSE;
    MS_S32 x;
    MS_S32 y;
    MS_S32 index = 0;
    MS_S32 offset_y = (handle->u2SubSampleY - 1) * 128;

    memset(&handle->sTotalCount, 0, sizeof(handle->sTotalCount));
    memset(handle->sLightCount, 0, sizeof(handle->sLightCount));
    memset(handle->sLightCountHighPre, 0, sizeof(handle->sLightCountHighPre));
    memset(handle->sUserCount, 0, sizeof(handle->sUserCount));
    memset(handle->sSpecialCount, 0, sizeof(handle->sSpecialCount));
    memset(&handle->sSpecial.strInfo, 0, sizeof(handle->sSpecial.strInfo));
    handle->u4NoFoundCount = 0;
    handle->u4EffectTotalCount = 0;
    handle->u4IROffCount = 0;
    handle->u4IROffTotalCount = 0;

    for (y = 0; y < 90; y += handle->u2SubSampleY)
    {
        for (x = 0; x < 128; x += handle->u2SubSampleX)
        {
            handle->sTotalCount.u4SumR += handle->AwbInputParameter->pAwbStatis->Avgs[index].uAvgR;
            handle->sTotalCount.u4SumG += handle->AwbInputParameter->pAwbStatis->Avgs[index].uAvgG;
            handle->sTotalCount.u4SumB += handle->AwbInputParameter->pAwbStatis->Avgs[index].uAvgB;
            handle->sTotalCount.u4Count++;

            if (handle->AwbInputParameter->pAwbStatis->Avgs[index].uAvgR < handle->u2LumMax
                && handle->AwbInputParameter->pAwbStatis->Avgs[index].uAvgR > handle->u2LumMin
                && handle->AwbInputParameter->pAwbStatis->Avgs[index].uAvgG < handle->u2LumMax
                && handle->AwbInputParameter->pAwbStatis->Avgs[index].uAvgG > handle->u2LumMin
                && handle->AwbInputParameter->pAwbStatis->Avgs[index].uAvgB < handle->u2LumMax
                && handle->AwbInputParameter->pAwbStatis->Avgs[index].uAvgB > handle->u2LumMin)
            {
                bExclude = MS_FALSE;
                rg_ratio = (DivGTbl[handle->AwbInputParameter->pAwbStatis->Avgs[index].uAvgG] * handle->AwbInputParameter->pAwbStatis->Avgs[index].uAvgR) >> 8;
                bg_ratio = (DivGTbl[handle->AwbInputParameter->pAwbStatis->Avgs[index].uAvgG] * handle->AwbInputParameter->pAwbStatis->Avgs[index].uAvgB) >> 8;

                if (handle->eAwbAdvMode == AWB_ADV_ADVANCE && handle->bEnableUserArea)
                {
                    pAWB_GetLightAeraUser(handle, rg_ratio, bg_ratio, &user_idx, &bExclude);
                    if (user_idx < 4 && bExclude == MS_FALSE)
                    {
                        handle->sUserCount[user_idx].u4Count++;
                        handle->sUserCount[user_idx].u4RegionCount += handle->AwbWeightWin[MapY_Tbl[y]][MapX_Tbl[x]];
                        handle->sUserCount[user_idx].u4SumR += handle->AwbWeightWin[MapY_Tbl[y]][MapX_Tbl[x]] * handle->AwbInputParameter->pAwbStatis->Avgs[index].uAvgR;
                        handle->sUserCount[user_idx].u4SumG += handle->AwbWeightWin[MapY_Tbl[y]][MapX_Tbl[x]] * handle->AwbInputParameter->pAwbStatis->Avgs[index].uAvgG;
                        handle->sUserCount[user_idx].u4SumB += handle->AwbWeightWin[MapY_Tbl[y]][MapX_Tbl[x]] * handle->AwbInputParameter->pAwbStatis->Avgs[index].uAvgB;
                    }
                }

                if (bExclude == MS_FALSE)
                {
                    lightsource = pAWB_GetLightAreaExt(handle, handle->pLightArea, handle->uLightNum, rg_ratio, bg_ratio);
                    if (lightsource < handle->uLightNum)
                    {
                        handle->sLightCount[lightsource].u4Count++;
                        handle->sLightCount[lightsource].u4RegionCount += handle->AwbWeightWin[MapY_Tbl[y]][MapX_Tbl[x]];
                        handle->sLightCount[lightsource].u4SumR += handle->AwbWeightWin[MapY_Tbl[y]][MapX_Tbl[x]] * handle->AwbInputParameter->pAwbStatis->Avgs[index].uAvgR;
                        handle->sLightCount[lightsource].u4SumG += handle->AwbWeightWin[MapY_Tbl[y]][MapX_Tbl[x]] * handle->AwbInputParameter->pAwbStatis->Avgs[index].uAvgG;
                        handle->sLightCount[lightsource].u4SumB += handle->AwbWeightWin[MapY_Tbl[y]][MapX_Tbl[x]] * handle->AwbInputParameter->pAwbStatis->Avgs[index].uAvgB;
                    }
                    if (handle->eAwbAlgMode == AWB_ALG_FOCUS && handle->sMultiLSAttr.bEnable == MS_TRUE)
                    {
                        pAWB_GetLightAreaHighPrecisionCount(handle, handle->pLightAreaHighPrecision, 19, rg_ratio, bg_ratio, index);
                    }
                    handle->u4EffectTotalCount++;
                }

                if (handle->sSpecial.strParam.u4CaseNum != 0)
                {
                    pAWB_CheckSpecialCaseCnt(handle, rg_ratio, bg_ratio);
                }
            }
            index += handle->u2SubSampleX;
        }
        index += offset_y;
    }

    if (handle->AwbInputParameter->HDRMode == 1)
    {
        index = 0;
        for (y = 0; y < 90; y += handle->u2SubSampleY)
        {
            for (x = 0; x < 128; x += handle->u2SubSampleX)
            {
                handle->sTotalCount.u4SumR += handle->AwbInputParameter->pAwbStatis->Avgs[index].uAvgR;
                handle->sTotalCount.u4SumG += handle->AwbInputParameter->pAwbStatis->Avgs[index].uAvgG;
                handle->sTotalCount.u4SumB += handle->AwbInputParameter->pAwbStatis->Avgs[index].uAvgB;

                if (handle->AwbInputParameter->pAwbStatisShort->Avgs[index].uAvgR < handle->u2LumMax
                    && handle->AwbInputParameter->pAwbStatisShort->Avgs[index].uAvgR > handle->u2LumMin
                    && handle->AwbInputParameter->pAwbStatisShort->Avgs[index].uAvgG < handle->u2LumMax
                    && handle->AwbInputParameter->pAwbStatisShort->Avgs[index].uAvgG > handle->u2LumMin
                    && handle->AwbInputParameter->pAwbStatisShort->Avgs[index].uAvgB < handle->u2LumMax
                    && handle->AwbInputParameter->pAwbStatisShort->Avgs[index].uAvgB > handle->u2LumMin)
                {
                    bExclude = MS_FALSE;
                    rg_ratio = (DivGTbl[handle->AwbInputParameter->pAwbStatisShort->Avgs[index].uAvgG] * handle->AwbInputParameter->pAwbStatisShort->Avgs[index].uAvgR) >> 8;
                    bg_ratio = (DivGTbl[handle->AwbInputParameter->pAwbStatisShort->Avgs[index].uAvgG] * handle->AwbInputParameter->pAwbStatisShort->Avgs[index].uAvgB) >> 8;

                    if (handle->eAwbAdvMode == AWB_ADV_ADVANCE && handle->bEnableUserArea)
                    {
                        pAWB_GetLightAeraUser(handle, rg_ratio, bg_ratio, &user_idx, &bExclude);
                        if (user_idx < 4 && bExclude == MS_FALSE)
                        {
                            handle->sUserCount[user_idx].u4Count++;
                            handle->sUserCount[user_idx].u4RegionCount += handle->AwbWeightWin[MapY_Tbl[y]][MapX_Tbl[x]];
                            handle->sUserCount[user_idx].u4SumR += handle->AwbWeightWin[MapY_Tbl[y]][MapX_Tbl[x]] * handle->AwbInputParameter->pAwbStatisShort->Avgs[index].uAvgR;
                            handle->sUserCount[user_idx].u4SumG += handle->AwbWeightWin[MapY_Tbl[y]][MapX_Tbl[x]] * handle->AwbInputParameter->pAwbStatisShort->Avgs[index].uAvgG;
                            handle->sUserCount[user_idx].u4SumB += handle->AwbWeightWin[MapY_Tbl[y]][MapX_Tbl[x]] * handle->AwbInputParameter->pAwbStatisShort->Avgs[index].uAvgB;
                        }
                    }

                    if (bExclude == MS_FALSE)
                    {
                        lightsource = pAWB_GetLightAreaExt(handle, handle->pLightArea, handle->uLightNum, rg_ratio, bg_ratio);
                        if (lightsource < handle->uLightNum)
                        {
                            handle->sLightCount[lightsource].u4Count++;
                            handle->sLightCount[lightsource].u4RegionCount += handle->AwbWeightWin[MapY_Tbl[y]][MapX_Tbl[x]];
                            handle->sLightCount[lightsource].u4SumR += handle->AwbWeightWin[MapY_Tbl[y]][MapX_Tbl[x]] * handle->AwbInputParameter->pAwbStatisShort->Avgs[index].uAvgR;
                            handle->sLightCount[lightsource].u4SumG += handle->AwbWeightWin[MapY_Tbl[y]][MapX_Tbl[x]] * handle->AwbInputParameter->pAwbStatisShort->Avgs[index].uAvgG;
                            handle->sLightCount[lightsource].u4SumB += handle->AwbWeightWin[MapY_Tbl[y]][MapX_Tbl[x]] * handle->AwbInputParameter->pAwbStatisShort->Avgs[index].uAvgB;
                        }
                        if (handle->eAwbAlgMode == AWB_ALG_FOCUS && handle->sMultiLSAttr.bEnable == MS_TRUE)
                        {
                            pAWB_GetLightAreaHighPrecisionCount(handle, handle->pLightAreaHighPrecision, 19, rg_ratio, bg_ratio, index);
                        }
                        handle->u4EffectTotalCount++;
                    }

                    if (handle->sSpecial.strParam.u4CaseNum != 0)
                    {
                        pAWB_CheckSpecialCaseCnt(handle, rg_ratio, bg_ratio);
                    }
                }
                index += handle->u2SubSampleX;
            }
            index += offset_y;
        }
    }

    return 0;
}

static MS_S32 pAWB_GetLightWeight(cam_awb_handle_t *handle, MS_U16 lightsouce, MS_U32 lv, MS_U16 *weight)
{
    MS_U32 lv_index;
    MS_U32 i;
    MS_S32 pointnum;
    MS_S32 weight1;
    MS_S32 weight2;
    MS_S32 final_weight;
    MS_U16 max_weight = 0;

    for (i = 0; i < 18; i++)
    {
        if (handle->AwbLvWeight[lightsouce][i] > max_weight)
            max_weight = handle->AwbLvWeight[lightsouce][i];
    }

    if (lv < 170)
    {
        lv_index = lv / 10;
        pointnum = lv % 10;
        weight1 = handle->AwbLvWeight[lightsouce][lv_index];
        if (pointnum == 0)
        {
            *weight = weight1;
        }
        else
        {
            weight2 = handle->AwbLvWeight[lightsouce][lv_index + 1];
            final_weight = (pointnum * (weight2 - weight1)) / 10 + weight1;
            if (final_weight < 0)
            {
                CamOsPrintf("[%s] - pointnum = %03u, weight1 = %03u, weight2 = %03u, final weight = %03u\n", __FUNCTION__, pointnum, weight1, weight2, final_weight);
                *weight = 0;
            }
            else if (final_weight > max_weight)
            {
                CamOsPrintf("[%s] - pointnum = %03u, weight1 = %03u, weight2 = %03u, final weight = %03u\n", __FUNCTION__, pointnum, weight1, weight2, final_weight);
                *weight = max_weight;
            }
            else
            {
                *weight = final_weight;
            }
        }
    }
    else
    {
        *weight = handle->AwbLvWeight[lightsouce][17];
    }
    return 0;
}

static MS_CAM_BOOL pAWB_CheckRefWhitePoint(cam_awb_handle_t *handle)
{
    MS_U8 index;
    MS_U8 MostWeightInd = handle->uLightNum;
    MS_U32 RatioThd;
    MS_CAM_BOOL nChangeWeight;

    for (index = handle->uLightStart; index <= handle->uLightEnd; index++)
    {
        if (handle->sLightCount[index].u4Count < handle->u2CountThd)
        {
            handle->u4ChkWpWeight[index] = 0;
        }
        else
        {
            handle->u4ChkWpWeight[index] = handle->sLightCount[index].u4Count * handle->AwbWpWeight[index];
            if (MostWeightInd >= handle->uLightNum)
                MostWeightInd = index;
            else if (handle->u4ChkWpWeight[index] > handle->u4ChkWpWeight[MostWeightInd])
                MostWeightInd = index;
        }
    }

    if (MostWeightInd != handle->uLightNum && handle->uRefWPInd != MostWeightInd)
    {
        if (MostWeightInd > 2 && abs(MostWeightInd - handle->uRefWPInd) == 1)
            RatioThd = 100;
        else
            RatioThd = 800;

        if ((handle->u4ChkWpWeight[MostWeightInd] * 100) / (handle->u4ChkWpWeight[handle->uRefWPInd] + 1) > RatioThd)
        {
            handle->uRefWPStableCount++;
            nChangeWeight = MS_TRUE;
        }
        else
        {
            nChangeWeight = MS_FALSE;
        }

        if (handle->uRefWPStableCount > 10 && nChangeWeight)
        {
            handle->uRefWPInd = MostWeightInd;
            for (index = 0; index < handle->uLightNum; index++)
            {
                if (index < handle->uLightStart || index > handle->uLightEnd)
                    handle->AwbDynamicCTWeight[1][index] = 10;
                else if (index == handle->uRefWPInd)
                    handle->AwbDynamicCTWeight[1][index] = 200;
                else if (abs(index - handle->uRefWPInd) == 1)
                    handle->AwbDynamicCTWeight[1][index] = 100;
                else if (abs(index - handle->uRefWPInd) == 2)
                    handle->AwbDynamicCTWeight[1][index] = 20;
                else
                    handle->AwbDynamicCTWeight[1][index] = 10;
            }
            handle->uRefWPStableCount = 0;
        }
    }
    return MS_TRUE;
}

static MS_CAM_BOOL pAWB_MultiLS_CountSmooth(cam_awb_handle_t *handle, MS_U32 *LightCountSmooth)
{
    MS_U8 i;

    for (i = handle->uLightStart * 2; i <= handle->uLightEnd * 2; i++)
    {
        if (i == handle->uLightStart * 2)
            LightCountSmooth[i] = (handle->sLightCountHighPre[i].u4Count * 18 + handle->sLightCountHighPre[i + 1].u4Count * 2) / 20;
        else if (i == handle->uLightEnd * 2)
            LightCountSmooth[i] = (handle->sLightCountHighPre[i].u4Count * 18 + handle->sLightCountHighPre[i - 1].u4Count * 2) / 20;
        else
            LightCountSmooth[i] = (handle->sLightCountHighPre[i].u4Count * 18 + handle->sLightCountHighPre[i - 1].u4Count + handle->sLightCountHighPre[i + 1].u4Count) / 20;
    }
    return MS_FALSE;
}

static MS_CAM_BOOL pAWB_MultiLS_PeakCheck(cam_awb_handle_t *handle, MS_U32 *LightCountSmooth, MS_U8 *PeakCount, MS_U8 *PeakFirstInd, MS_U8 *PeakSecondInd, MS_U16 *PeakFirstCount, MS_U16 *PeakSecondCount)
{
    MS_U8 i;
    MS_U8 PeakCheck[19] = {0};
    MS_U8 PeakIndex[19] = {0};

    for (i = handle->uLightStart * 2; i <= handle->uLightEnd * 2; i++)
    {
        if (LightCountSmooth[i] >= handle->u2CountThd)
        {
            if (i == handle->uLightStart * 2)
            {
                if (LightCountSmooth[i] >= LightCountSmooth[i + 1])
                {
                    PeakCheck[i] = 1;
                    PeakIndex[*PeakCount] = i;
                }
            }
            else if (i == handle->uLightEnd * 2)
            {
                if (LightCountSmooth[i] >= LightCountSmooth[i - 1])
                {
                    PeakCheck[i] = 1;
                    PeakIndex[*PeakCount] = i;
                }
            }
            else
            {
                if (LightCountSmooth[i] >= LightCountSmooth[i - 1] && LightCountSmooth[i] >= LightCountSmooth[i + 1])
                {
                    PeakCheck[i] = 1;
                    PeakIndex[*PeakCount] = i;
                }
            }
            *PeakCount = *PeakCount + PeakCheck[i];
        }
    }

    if (*PeakCount >= 2)
    {
        for (i = 0; i < *PeakCount; i++)
        {
            if (LightCountSmooth[PeakIndex[i]] > *PeakFirstCount)
            {
                *PeakFirstInd = PeakIndex[i];
                *PeakFirstCount = LightCountSmooth[PeakIndex[i]];
            }
        }
        for (i = 0; i < *PeakCount; i++)
        {
            if (PeakIndex[i] != *PeakFirstInd && LightCountSmooth[PeakIndex[i]] > *PeakSecondCount)
            {
                *PeakSecondInd = PeakIndex[i];
                *PeakSecondCount = LightCountSmooth[PeakIndex[i]];
            }
        }
    }
    else
    {
        handle->sMultiLSAttr.bMultiLSDetected = MS_FALSE;
    }

    handle->sMultiLSAttr.uFisrtLSInd = *PeakFirstInd;
    handle->sMultiLSAttr.uSecondLSInd = *PeakSecondInd;
    return MS_FALSE;
}

static MS_CAM_BOOL pAWB_MultiLS_TargetRatioCalc(cam_awb_handle_t *handle, MS_U8 PeakFirstInd, MS_U8 PeakSecondInd, MS_U16 PeakFirstCount, MS_U16 PeakSecondCount)
{
    MS_S8 FirstDiff;
    MS_S8 SecondDiff;
    MS_S8 CaliDirection;
    MS_S32 TargetRatioR;
    MS_S32 TargetRatioB;
    MS_U16 MaxRgainDiff;
    MS_U16 MaxBgainDiff;

    if ((MS_U16)(PeakFirstCount / PeakSecondCount) > handle->sMultiLSAttr.uSensitive)
    {
        handle->sMultiLSAttr.bMultiLSDetected = MS_FALSE;
        handle->sMultiLSAttr.Rratio_Target = 0;
        handle->sMultiLSAttr.Bratio_Target = 0;
        return MS_FALSE;
    }

    handle->sMultiLSAttr.bMultiLSDetected = MS_TRUE;
    MaxRgainDiff = abs(handle->pCtCurve[handle->uLightStart].Rgain - handle->pCtCurve[handle->uLightEnd].Rgain);
    MaxBgainDiff = abs(handle->pCtCurve[handle->uLightStart].Bgain - handle->pCtCurve[handle->uLightEnd].Bgain);
    FirstDiff = (MS_S8)(handle->uRefWPInd * 2) - handle->sMultiLSAttr.uFisrtLSInd;
    SecondDiff = (MS_S8)(handle->uRefWPInd * 2) - handle->sMultiLSAttr.uSecondLSInd;

    if (FirstDiff < 0 && SecondDiff < 0)
    {
        CaliDirection = -1;
        TargetRatioR = CaliDirection * 100 * abs(handle->pCtCurve[handle->sMultiLSAttr.uFisrtLSInd / 2].Rgain - handle->pCtCurve[handle->sMultiLSAttr.uSecondLSInd / 2].Rgain) / MaxRgainDiff;
        TargetRatioB = CaliDirection * 100 * abs(handle->pCtCurve[handle->sMultiLSAttr.uFisrtLSInd / 2].Bgain - handle->pCtCurve[handle->sMultiLSAttr.uSecondLSInd / 2].Bgain) / MaxBgainDiff;
    }
    else if (FirstDiff > 0 && SecondDiff > 0)
    {
        CaliDirection = 1;
        TargetRatioR = CaliDirection * 100 * abs(handle->pCtCurve[handle->sMultiLSAttr.uFisrtLSInd / 2].Rgain - handle->pCtCurve[handle->sMultiLSAttr.uSecondLSInd / 2].Rgain) / MaxRgainDiff;
        TargetRatioB = CaliDirection * 100 * abs(handle->pCtCurve[handle->sMultiLSAttr.uFisrtLSInd / 2].Bgain - handle->pCtCurve[handle->sMultiLSAttr.uSecondLSInd / 2].Bgain) / MaxBgainDiff;
    }
    else if ((MS_U8)abs(FirstDiff) < (MS_U8)abs(SecondDiff))
    {
        if (handle->sMultiLSAttr.uFisrtLSInd < handle->sMultiLSAttr.uSecondLSInd)
        {
            CaliDirection = -1;
            TargetRatioR = CaliDirection * 100 * abs(handle->pCtCurve[handle->uRefWPInd].Rgain - handle->pCtCurve[handle->sMultiLSAttr.uSecondLSInd / 2].Rgain) / MaxRgainDiff;
            TargetRatioB = CaliDirection * 100 * abs(handle->pCtCurve[handle->uRefWPInd].Bgain - handle->pCtCurve[handle->sMultiLSAttr.uSecondLSInd / 2].Bgain) / MaxBgainDiff;
        }
        else if (handle->sMultiLSAttr.uFisrtLSInd > handle->sMultiLSAttr.uSecondLSInd)
        {
            CaliDirection = 1;
            TargetRatioR = CaliDirection * 100 * abs(handle->pCtCurve[handle->uRefWPInd].Rgain - handle->pCtCurve[handle->sMultiLSAttr.uSecondLSInd / 2].Rgain) / MaxRgainDiff;
            TargetRatioB = CaliDirection * 100 * abs(handle->pCtCurve[handle->uRefWPInd].Bgain - handle->pCtCurve[handle->sMultiLSAttr.uSecondLSInd / 2].Bgain) / MaxBgainDiff;
        }
        else
        {
            TargetRatioR = 0;
            TargetRatioB = 0;
        }
    }
    else if ((MS_U8)abs(FirstDiff) > (MS_U8)abs(SecondDiff))
    {
        if (handle->sMultiLSAttr.uFisrtLSInd > handle->sMultiLSAttr.uSecondLSInd)
        {
            CaliDirection = -1;
            TargetRatioR = CaliDirection * 100 * abs(handle->pCtCurve[handle->uRefWPInd].Rgain - handle->pCtCurve[handle->sMultiLSAttr.uFisrtLSInd / 2].Rgain) / MaxRgainDiff;
            TargetRatioB = CaliDirection * 100 * abs(handle->pCtCurve[handle->uRefWPInd].Bgain - handle->pCtCurve[handle->sMultiLSAttr.uFisrtLSInd / 2].Bgain) / MaxBgainDiff;
        }
        else if (handle->sMultiLSAttr.uFisrtLSInd < handle->sMultiLSAttr.uSecondLSInd)
        {
            CaliDirection = 1;
            TargetRatioR = CaliDirection * 100 * abs(handle->pCtCurve[handle->uRefWPInd].Rgain - handle->pCtCurve[handle->sMultiLSAttr.uFisrtLSInd / 2].Rgain) / MaxRgainDiff;
            TargetRatioB = CaliDirection * 100 * abs(handle->pCtCurve[handle->uRefWPInd].Bgain - handle->pCtCurve[handle->sMultiLSAttr.uFisrtLSInd / 2].Bgain) / MaxBgainDiff;
        }
        else
        {
            TargetRatioR = 0;
            TargetRatioB = 0;
        }
    }
    else
    {
        TargetRatioR = 0;
        TargetRatioB = 0;
    }

    handle->sMultiLSAttr.Rratio_Target = (handle->sMultiLSAttr.uCaliStrength * TargetRatioR) / 100;
    handle->sMultiLSAttr.Bratio_Target = (handle->sMultiLSAttr.uCaliStrength * TargetRatioB) / 100;
    return MS_FALSE;
}

static MS_CAM_BOOL pAWB_MultiLS_RatioSlowChange(cam_awb_handle_t *handle)
{
    MS_S32 TargetRatioR;
    MS_S32 TargetRatioB;
    MS_S32 CurrentRatioR;
    MS_S32 CurrentRatioB;

    TargetRatioR = handle->sMultiLSAttr.Rratio_Target;
    TargetRatioB = handle->sMultiLSAttr.Bratio_Target;
    CurrentRatioR = handle->sMultiLSAttr.Rratio_Current;
    CurrentRatioB = handle->sMultiLSAttr.Bratio_Current;
    handle->sMultiLSAttr.Rratio_Previous = handle->sMultiLSAttr.Rratio_Current;
    handle->sMultiLSAttr.Bratio_Previous = handle->sMultiLSAttr.Bratio_Current;

    if (CurrentRatioR > TargetRatioR)
    {
        if (CurrentRatioR - TargetRatioR > 2)
            CurrentRatioR -= 3;
        else
            CurrentRatioR = TargetRatioR;
    }
    else
    {
        if (TargetRatioR - CurrentRatioR > 2)
            CurrentRatioR += 3;
        else
            CurrentRatioR = TargetRatioR;
    }

    if (CurrentRatioB > TargetRatioB)
    {
        if (CurrentRatioB - TargetRatioB > 2)
            CurrentRatioB -= 3;
        else
            CurrentRatioB = TargetRatioB;
    }
    else
    {
        if (TargetRatioB - CurrentRatioB > 2)
            CurrentRatioB += 3;
        else
            CurrentRatioB = TargetRatioB;
    }

    handle->sMultiLSAttr.Rratio_Current = CurrentRatioR;
    handle->sMultiLSAttr.Bratio_Current = CurrentRatioB;
    return MS_FALSE;
}

static MS_CAM_BOOL pAWB_MultiLS_CaliCcmCalc(cam_awb_handle_t *handle)
{
    MS_U8 i;
    MS_U32 UnitCCM[9] = {1024, 0, 0, 0, 1024, 0, 0, 0, 1024};
    MS_S32 CurrentRatioR = handle->sMultiLSAttr.Rratio_Current;
    MS_S32 CurrentRatioB = handle->sMultiLSAttr.Bratio_Current;
    MS_S32 PreRatioR = handle->sMultiLSAttr.Rratio_Previous;
    MS_S32 PreRatioB = handle->sMultiLSAttr.Bratio_Previous;

    handle->AwbOutputParameter->nMultiLS_CaliCCMUpdate = MS_FALSE;

    if (handle->sMultiLSAttr.bApiCcmUpdate == MS_TRUE || CurrentRatioR != PreRatioR)
    {
        if (CurrentRatioR > 0)
        {
            for (i = 0; i < 3; i++)
                handle->AwbOutputParameter->nMultiLS_CaliCCM[i] = pAWB_Ccm_Inter(0, 1, (MS_U8)abs(CurrentRatioR), 0, 100, UnitCCM[i], handle->sMultiLSAttr.u2CcmForHigh[i]);
        }
        else if (CurrentRatioR < 0)
        {
            for (i = 0; i < 3; i++)
                handle->AwbOutputParameter->nMultiLS_CaliCCM[i] = pAWB_Ccm_Inter(0, 1, (MS_U8)abs(CurrentRatioR), 0, 100, UnitCCM[i], handle->sMultiLSAttr.u2CcmForLow[i]);
        }
        else
        {
            for (i = 0; i < 3; i++)
                handle->AwbOutputParameter->nMultiLS_CaliCCM[i] = UnitCCM[i];
        }
        handle->AwbOutputParameter->nMultiLS_CaliCCMUpdate = MS_TRUE;
    }

    if (handle->sMultiLSAttr.bApiCcmUpdate == MS_TRUE || CurrentRatioB != PreRatioB)
    {
        if (CurrentRatioB > 0)
        {
            for (i = 6; i < 9; i++)
                handle->AwbOutputParameter->nMultiLS_CaliCCM[i] = pAWB_Ccm_Inter(0, 1, (MS_U8)abs(CurrentRatioB), 0, 100, UnitCCM[i], handle->sMultiLSAttr.u2CcmForHigh[i]);
        }
        else if (CurrentRatioB < 0)
        {
            for (i = 6; i < 9; i++)
                handle->AwbOutputParameter->nMultiLS_CaliCCM[i] = pAWB_Ccm_Inter(0, 1, (MS_U8)abs(CurrentRatioB), 0, 100, UnitCCM[i], handle->sMultiLSAttr.u2CcmForLow[i]);
        }
        else
        {
            for (i = 6; i < 9; i++)
                handle->AwbOutputParameter->nMultiLS_CaliCCM[i] = UnitCCM[i];
        }
        handle->AwbOutputParameter->nMultiLS_CaliCCMUpdate = MS_TRUE;
    }

    handle->sMultiLSAttr.bApiCcmUpdate = MS_FALSE;
    return MS_FALSE;
}

static MS_CAM_BOOL pAWB_MultiLS_Check(cam_awb_handle_t *handle)
{
    MS_U32 LightCountSmooth[19] = {0};
    MS_U8 PeakCount = 0;
    MS_U8 PeakFirstInd = 19;
    MS_U8 PeakSecondInd = 19;
    MS_U16 PeakFirstCount = 0;
    MS_U16 PeakSecondCount = 0;

    if (handle->sMultiLSAttr.bEnable == MS_TRUE)
    {
        pAWB_MultiLS_CountSmooth(handle, LightCountSmooth);
        pAWB_MultiLS_PeakCheck(handle, LightCountSmooth, &PeakCount, &PeakFirstInd, &PeakSecondInd, &PeakFirstCount, &PeakSecondCount);
        if (PeakCount >= 2)
        {
            pAWB_MultiLS_TargetRatioCalc(handle, PeakFirstInd, PeakSecondInd, PeakFirstCount, PeakSecondCount);
        }
        else
        {
            handle->sMultiLSAttr.Rratio_Target = 0;
            handle->sMultiLSAttr.Bratio_Target = 0;
        }
    }
    else
    {
        handle->sMultiLSAttr.Rratio_Target = 0;
        handle->sMultiLSAttr.Bratio_Target = 0;
    }

    pAWB_MultiLS_RatioSlowChange(handle);
    pAWB_MultiLS_CaliCcmCalc(handle);

    if (handle->uDbgLevel == 3)
    {
        CamOsPrintf("====[AWB_%04d][%s](S)====\n", handle->u4SyncFrameCnt, __FUNCTION__);
        CamOsPrintf("WPInd = %d\n", handle->uRefWPInd * 2);
        CamOsPrintf("(PeakFirstInd, PeakFirstCount) = (%d, %d)\n", PeakFirstInd, PeakFirstCount);
        CamOsPrintf("(PeakSecondInd, PeakSecondCount) = (%d, %d)\n", PeakSecondInd, PeakSecondCount);
        CamOsPrintf("(TarRratio, TarBratio) = (%d, %d)\n", handle->sMultiLSAttr.Rratio_Target, handle->sMultiLSAttr.Bratio_Target);
        CamOsPrintf("(CurRratio, CurBratio) = (%d, %d)\n", handle->sMultiLSAttr.Rratio_Current, handle->sMultiLSAttr.Bratio_Current);
        CamOsPrintf("====[AWB_%04d][%s](E)====\n", handle->u4SyncFrameCnt, __FUNCTION__);
    }
    return MS_FALSE;
}

static MS_CAM_BOOL pAWB_GetLightSource(cam_awb_handle_t *handle)
{
    MS_U32 i;
    MS_U32 first_light = handle->uLightNum;
    MS_U32 second_light = handle->uLightNum;
    MS_U32 third_light = handle->uLightNum;
    MS_U16 lv_weight;

    handle->uPreLightFirst = handle->uLightFirst;
    handle->uPreLightSecond = handle->uLightSecond;

    for (i = 0; i < handle->uLightNum; i++)
    {
        handle->sLightCount[i].u4SumR = (handle->sLightCount[i].u4SumR == 0) ? 1 : handle->sLightCount[i].u4SumR;
        handle->sLightCount[i].u4SumG = (handle->sLightCount[i].u4SumG == 0) ? 1 : handle->sLightCount[i].u4SumG;
        handle->sLightCount[i].u4SumB = (handle->sLightCount[i].u4SumB == 0) ? 1 : handle->sLightCount[i].u4SumB;

        if (handle->sLightCount[i].u4Count < handle->u2CountThd)
        {
            handle->sLightCount[i].u4LvWeight = 0;
            handle->sLightCount[i].u4Weight = 0;
        }
        else
        {
            pAWB_GetLightWeight(handle, i, handle->u4LvValue, &lv_weight);
            if (handle->eAwbAlgMode == AWB_ALG_FOCUS)
            {
                MS_U16 change_weight;

                if (handle->uSpeed < 100)
                    change_weight = ((100 - handle->uSpeed) * handle->AwbDynamicCTWeight[0][i] + handle->uSpeed * handle->AwbDynamicCTWeight[1][i]) / 100;
                else
                    change_weight = handle->AwbDynamicCTWeight[1][i];
                handle->AwbDynamicCTWeight[0][i] = change_weight;
                handle->sLightCount[i].u4Weight = (((handle->sLightCount[i].u4RegionCount * lv_weight) / 100) * change_weight) / 100;
            }
            else
            {
                handle->sLightCount[i].u4LvWeight = lv_weight;
                handle->sLightCount[i].u4Weight = (handle->sLightCount[i].u4RegionCount * lv_weight) / 100;
            }
        }

        if (handle->sSpecial.strParam.u4CaseNum != 0)
        {
            handle->sLightCount[i].u4Weight = (handle->sLightCount[i].u4Weight * handle->sSpecial.strInfo.u2SpecialWeight[i]) / 100;
            handle->sLightCount[i].u4LvWeight = (handle->sLightCount[i].u4LvWeight * handle->sSpecial.strInfo.u2SpecialWeight[i]) / 100;
        }
    }

    for (i = 0; i < handle->uLightNum; i++)
    {
        if (handle->sLightCount[i].u4Weight != 0)
        {
            if (first_light >= handle->uLightNum)
                first_light = i;
            else if (handle->sLightCount[i].u4Weight > handle->sLightCount[first_light].u4Weight)
                first_light = i;
        }
    }

    for (i = 0; i < handle->uLightNum; i++)
    {
        if (handle->sLightCount[i].u4Weight != 0 && i != first_light)
        {
            if (second_light >= handle->uLightNum)
                second_light = i;
            else if (handle->sLightCount[i].u4Weight > handle->sLightCount[second_light].u4Weight)
                second_light = i;
        }
    }

    for (i = 0; i < handle->uLightNum; i++)
    {
        if (handle->sLightCount[i].u4Weight != 0 && i != first_light && i != second_light)
        {
            if (third_light >= handle->uLightNum)
                third_light = i;
            else if (handle->sLightCount[i].u4Weight > handle->sLightCount[third_light].u4Weight)
                third_light = i;
        }
    }

    handle->uLightFirst = first_light;
    handle->uLightSecond = second_light;
    handle->uLightThird = third_light;
    return MS_TRUE;
}

static MS_CAM_BOOL pAWB_GetUserLight(cam_awb_handle_t *handle)
{
    MS_U8 i;
    MS_U8 first_light;
    MS_CAM_BOOL bEnable;

    if (handle->eAwbAdvMode == AWB_ADV_ADVANCE && handle->bEnableUserArea)
    {
        bEnable = MS_FALSE;
        for (i = 0; i < 4; i++)
        {
            if (handle->AwbLightUserParam[i].bEnable)
            {
                handle->sUserCount[i].u4SumR = (handle->sUserCount[i].u4SumR == 0) ? 1 : handle->sUserCount[i].u4SumR;
                handle->sUserCount[i].u4SumG = (handle->sUserCount[i].u4SumG == 0) ? 1 : handle->sUserCount[i].u4SumG;
                handle->sUserCount[i].u4SumB = (handle->sUserCount[i].u4SumB == 0) ? 1 : handle->sUserCount[i].u4SumB;
                if (handle->sUserCount[i].u4Count < handle->u2CountThd)
                {
                    handle->sUserCount[i].u4Weight = 0;
                }
                else
                {
                    handle->sUserCount[i].u4Weight = handle->sUserCount[i].u4RegionCount;
                    bEnable = MS_TRUE;
                }
            }
        }

        if (bEnable == MS_FALSE)
        {
            handle->uUserLightFirst = 4;
            return MS_TRUE;
        }

        first_light = 4;
        for (i = 0; i < 4; i++)
        {
            if (handle->sUserCount[i].u4Weight != 0)
            {
                if (first_light == 4)
                    first_light = i;
                else if (handle->sUserCount[i].u4Weight > handle->sUserCount[first_light].u4Weight)
                    first_light = i;
            }
        }
        handle->uUserLightFirst = first_light;
    }
    else
    {
        bEnable = MS_FALSE;
        handle->uUserLightFirst = 4;
    }
    return bEnable;
}

static MS_S32 pAWB_GetDaylightGain(cam_awb_handle_t *handle, MS_U32 *rgain, MS_U32 *bgain)
{
    *rgain = handle->pCtCurve[3].Rgain;
    *bgain = handle->pCtCurve[3].Bgain;
    return 0;
}

static void pAWB_GetLightGain_GrayWorld(cam_awb_handle_t *handle, MS_U32 *rgain, MS_U32 *bgain)
{
    MS_U64 SumR;
    MS_U64 SumG;
    MS_U64 SumB;
    MS_U64 nRemainder = 0;

    SumR = handle->sTotalCount.u4SumR + (handle->sTotalCount.u4Count >> 1);
    SumG = handle->sTotalCount.u4SumG + (handle->sTotalCount.u4Count >> 1);
    SumB = handle->sTotalCount.u4SumB + (handle->sTotalCount.u4Count >> 1);
    *rgain = CamOsMathDivU64(SumG << 10, SumR, &nRemainder);
    *bgain = CamOsMathDivU64(SumG << 10, SumB, &nRemainder);
    handle->asLightGain[6].Rgain = *rgain;
    handle->asLightGain[6].Bgain = *bgain;
}

static void pAWB_GetLightGain_Balance(cam_awb_handle_t *handle, MS_U32 *rgain, MS_U32 *bgain)
{
    MS_U8 i;
    MS_U64 SumR = 0;
    MS_U64 SumG = 0;
    MS_U64 SumB = 0;
    MS_U64 weight;
    MS_U64 nRemainder = 0;

    for (i = handle->uLightStart; i <= handle->uLightEnd; i++)
    {
        weight = handle->sLightCount[i].u4LvWeight;
        SumR += weight * (handle->sLightCount[i].u4SumR + (handle->sLightCount[i].u4RegionCount >> 1));
        SumG += weight * (handle->sLightCount[i].u4SumG + (handle->sLightCount[i].u4RegionCount >> 1));
        SumB += weight * (handle->sLightCount[i].u4SumB + (handle->sLightCount[i].u4RegionCount >> 1));
    }
    SumR = (SumR == 0) ? 1 : SumR;
    SumG = (SumG == 0) ? 1 : SumG;
    SumB = (SumB == 0) ? 1 : SumB;
    *rgain = CamOsMathDivU64(SumG << 10, SumR, &nRemainder);
    *bgain = CamOsMathDivU64(SumG << 10, SumB, &nRemainder);
    handle->asLightGain[6].Rgain = *rgain;
    handle->asLightGain[6].Bgain = *bgain;
}

static void pAWB_GetLightGain_Normal(cam_awb_handle_t *handle, MS_U32 *rgain, MS_U32 *bgain)
{
    MS_U32 p1;
    MS_U32 p2;
    MS_U32 total;
    MS_U32 first_rgain;
    MS_U32 first_bgain;
    MS_U32 second_rgain;
    MS_U32 second_bgain;
    MS_U32 mix_weight;
    MS_U32 final_rgain;
    MS_U32 final_bgain;
    MS_U64 nRemainder = 0;
    MS_U64 u8first_SumR;
    MS_U64 u8first_SumG;
    MS_U64 u8first_SumB;
    MS_U64 u8Sec_SumR;
    MS_U64 u8Sec_SumG;
    MS_U64 u8Sec_SumB;

    u8first_SumR = handle->sLightCount[handle->uLightFirst].u4SumR + (handle->sLightCount[handle->uLightFirst].u4RegionCount >> 1);
    u8first_SumG = handle->sLightCount[handle->uLightFirst].u4SumG + (handle->sLightCount[handle->uLightFirst].u4RegionCount >> 1);
    u8first_SumB = handle->sLightCount[handle->uLightFirst].u4SumB + (handle->sLightCount[handle->uLightFirst].u4RegionCount >> 1);
    first_rgain = CamOsMathDivU64(u8first_SumG << 10, u8first_SumR, &nRemainder);
    first_bgain = CamOsMathDivU64(u8first_SumG << 10, u8first_SumB, &nRemainder);
    handle->asLightGain[0].Rgain = first_rgain;
    handle->asLightGain[0].Bgain = first_bgain;

    if (handle->uLightSecond < handle->uLightNum)
    {
        u8Sec_SumR = handle->sLightCount[handle->uLightSecond].u4SumR + (handle->sLightCount[handle->uLightSecond].u4RegionCount >> 1);
        u8Sec_SumG = handle->sLightCount[handle->uLightSecond].u4SumG + (handle->sLightCount[handle->uLightSecond].u4RegionCount >> 1);
        u8Sec_SumB = handle->sLightCount[handle->uLightSecond].u4SumB + (handle->sLightCount[handle->uLightSecond].u4RegionCount >> 1);
        second_rgain = CamOsMathDivU64(u8Sec_SumG << 10, u8Sec_SumR, &nRemainder);
        second_bgain = CamOsMathDivU64(u8Sec_SumG << 10, u8Sec_SumB, &nRemainder);
        handle->asLightGain[1].Rgain = second_rgain;
        handle->asLightGain[1].Bgain = second_bgain;
    }
    else
    {
        second_rgain = first_rgain;
        second_bgain = first_bgain;
        handle->asLightGain[1].Rgain = first_rgain;
        handle->asLightGain[1].Bgain = first_bgain;
    }

    p1 = handle->sLightCount[handle->uLightFirst].u4Weight;
    p2 = handle->sLightCount[handle->uLightSecond].u4Weight;
    total = p1 + p2;
    *rgain = (first_rgain * p1 + second_rgain * p2) / total;
    *bgain = (first_bgain * p1 + second_bgain * p2) / total;

    handle->asLightGain[3].Rgain = *rgain;
    handle->asLightGain[3].Bgain = *bgain;

    if (handle->sLightCount[handle->uLightSecond].u4Weight != 0 && handle->uLightFirst > 0 && handle->uLightFirst < handle->uLightNum - 1)
    {
        if ((handle->uLightThird == handle->uLightFirst + 1 && handle->uLightSecond == handle->uLightFirst - 1)
            || (handle->uLightThird == handle->uLightFirst - 1 && handle->uLightSecond == handle->uLightFirst + 1))
        {
            mix_weight = (handle->sLightCount[handle->uLightThird].u4Weight * 100) / handle->sLightCount[handle->uLightSecond].u4Weight;
            if (mix_weight > handle->uMixThirdThd)
            {
                if (handle->uLightThird < handle->uLightNum && handle->sLightCount[handle->uLightThird].u4Weight != 0)
                {
                    u8Sec_SumR = handle->sLightCount[handle->uLightThird].u4SumR + (handle->sLightCount[handle->uLightThird].u4Count >> 1);
                    u8Sec_SumG = handle->sLightCount[handle->uLightThird].u4SumG + (handle->sLightCount[handle->uLightThird].u4Count >> 1);
                    u8Sec_SumB = handle->sLightCount[handle->uLightThird].u4SumB + (handle->sLightCount[handle->uLightThird].u4Count >> 1);
                    second_rgain = CamOsMathDivU64(u8Sec_SumG << 10, u8Sec_SumR, &nRemainder);
                    second_bgain = CamOsMathDivU64(u8Sec_SumG << 10, u8Sec_SumB, &nRemainder);

                    p1 = handle->sLightCount[handle->uLightFirst].u4Weight + handle->sLightCount[handle->uLightSecond].u4Weight;
                    p2 = handle->sLightCount[handle->uLightThird].u4Weight;
                    total = p1 + p2;
                    final_rgain = (*rgain * p1 + second_rgain * p2) / total;
                    final_bgain = (*bgain * p1 + second_bgain * p2) / total;
                }
                else
                {
                    final_rgain = *rgain;
                    final_bgain = *bgain;
                }
                *rgain = final_rgain;
                *bgain = final_bgain;
            }
        }
    }

    handle->asLightGain[6].Rgain = *rgain;
    handle->asLightGain[6].Bgain = *bgain;
}

static void pAWB_MixDaylightGain(cam_awb_handle_t *handle, MS_U32 default_rgain, MS_U32 default_bgain, MS_U32 *rgain, MS_U32 *bgain)
{
    MS_U16 weight;
    MS_U16 first_weight;
    MS_U16 second_weight;

    pAWB_GetWeight(handle, handle->AwbDefaultGainPercent[handle->uLightFirst], handle->u4LvValue, &first_weight);
    if (handle->uLightSecond < handle->uLightNum)
        pAWB_GetWeight(handle, handle->AwbDefaultGainPercent[handle->uLightSecond], handle->u4LvValue, &second_weight);
    weight = first_weight;
    *rgain = (*rgain * (100 - weight) + default_rgain * weight) / 100;
    *bgain = (*bgain * (100 - weight) + default_bgain * weight) / 100;
    handle->asLightGain[2].Rgain = *rgain;
    handle->asLightGain[2].Bgain = *bgain;
}

static void pAWB_MixUserGain(cam_awb_handle_t *handle, MS_U32 *rgain, MS_U32 *bgain)
{
    if (handle->uUserLightFirst < 4)
    {
        MS_U32 avgR;
        MS_U32 avgG;
        MS_U32 avgB;
        MS_U64 nRemainder = 0;

        avgR = handle->sUserCount[handle->uUserLightFirst].u4SumR;
        avgG = handle->sUserCount[handle->uUserLightFirst].u4SumG;
        avgB = handle->sUserCount[handle->uUserLightFirst].u4SumB;
        if (avgR != 0 && avgG != 0 && avgB != 0)
        {
            MS_U32 user_rgain;
            MS_U32 user_bgain;
            MS_U16 weight_light;
            MS_U16 weight_user;
            MS_U32 total;
            MS_U32 p1;
            MS_U32 p2;

            user_rgain = CamOsMathDivU64((MS_U64)avgG << 10, avgR, &nRemainder);
            user_bgain = CamOsMathDivU64((MS_U64)avgG << 10, avgB, &nRemainder);
            weight_light = handle->sLightCount[handle->uLightFirst].u4Weight + handle->sLightCount[handle->uLightSecond].u4Weight;
            weight_user = handle->sUserCount[handle->uUserLightFirst].u4Weight;
            total = weight_light + weight_user;
            p1 = (weight_light * 100) / total;
            p2 = (weight_user * 100) / total;
            *rgain = (*rgain * p1 + user_rgain * p2) / 100;
            *bgain = (*bgain * p1 + user_bgain * p2) / 100;
            handle->asLightGain[5].Rgain = *rgain;
            handle->asLightGain[5].Bgain = *bgain;
        }
    }
}

static void pAWB_GetUserGain(cam_awb_handle_t *handle, MS_U32 *rgain, MS_U32 *bgain)
{
    MS_U32 user_rgain;
    MS_U32 user_bgain;
    MS_U32 avgR;
    MS_U32 avgG;
    MS_U32 avgB;
    MS_U64 nRemainder = 0;

    handle->asLightGain[5].Rgain = 1024;
    handle->asLightGain[5].Bgain = 1024;
    if (handle->uUserLightFirst < 4)
    {
        avgR = handle->sUserCount[handle->uUserLightFirst].u4SumR + (handle->sUserCount[handle->uUserLightFirst].u4Count >> 1);
        avgG = handle->sUserCount[handle->uUserLightFirst].u4SumG + (handle->sUserCount[handle->uUserLightFirst].u4Count >> 1);
        avgB = handle->sUserCount[handle->uUserLightFirst].u4SumB + (handle->sUserCount[handle->uUserLightFirst].u4Count >> 1);
        if (avgR != 0 && avgG != 0 && avgB != 0)
        {
            user_rgain = CamOsMathDivU64((MS_U64)avgG << 10, avgR, &nRemainder);
            user_bgain = CamOsMathDivU64((MS_U64)avgG << 10, avgB, &nRemainder);
            *rgain = user_rgain;
            *bgain = user_bgain;
            handle->asLightGain[5].Rgain = *rgain;
            handle->asLightGain[5].Bgain = *bgain;
        }
    }
}

static void pAWB_GetPreferenceGain(cam_awb_handle_t *handle, MS_U32 *rgain, MS_U32 *bgain)
{
    MS_U16 first_weight = 0;
    MS_U16 second_weight = 0;
    MS_U16 weight;

    pAWB_GetWeight(handle, handle->AwbPreferenceRGain[handle->uLightFirst], handle->u4LvValue, &first_weight);
    if (handle->uLightSecond < handle->uLightNum)
    {
        pAWB_GetWeight(handle, handle->AwbPreferenceRGain[handle->uLightSecond], handle->u4LvValue, &second_weight);
    }
    weight = pAWB_GetMixWeight(handle, first_weight, second_weight);
    if (weight != 100)
        *rgain = (weight * *rgain) / 100;

    pAWB_GetWeight(handle, handle->AwbPreferenceBGain[handle->uLightFirst], handle->u4LvValue, &first_weight);
    if (handle->uLightSecond < handle->uLightNum)
    {
        pAWB_GetWeight(handle, handle->AwbPreferenceBGain[handle->uLightSecond], handle->u4LvValue, &second_weight);
    }
    weight = pAWB_GetMixWeight(handle, first_weight, second_weight);
    if (weight != 100)
        *bgain = (weight * *bgain) / 100;

    handle->asLightGain[4].Rgain = *rgain;
    handle->asLightGain[4].Bgain = *bgain;
}

static MS_U16 pAWB_CalcColorTempByWeight(cam_awb_handle_t *handle)
{
    MS_U32 color_temp = handle->u2ColorTemp;
    MS_U32 nWeightTotal = 0;
    MS_U32 nColorTempTotal = 0;
    MS_U32 nWeight;

    if (handle->uLightFirst < handle->uLightNum)
    {
        nWeight = handle->sLightCount[handle->uLightFirst].u4Weight / 100;
        if (nWeight != 0)
        {
            nWeightTotal += nWeight;
            nColorTempTotal += nWeight * handle->pCtCurve[handle->uLightFirst].ColorTemp;
        }
    }
    if (handle->uLightSecond < handle->uLightNum)
    {
        nWeight = handle->sLightCount[handle->uLightSecond].u4Weight / 100;
        if (nWeight != 0)
        {
            nWeightTotal += nWeight;
            nColorTempTotal += nWeight * handle->pCtCurve[handle->uLightSecond].ColorTemp;
        }
    }
    if (handle->uLightThird < handle->uLightNum)
    {
        nWeight = handle->sLightCount[handle->uLightThird].u4Weight / 100;
        if (nWeight != 0)
        {
            nWeightTotal += nWeight;
            nColorTempTotal += nWeight * handle->pCtCurve[handle->uLightThird].ColorTemp;
        }
    }
    if (nWeightTotal != 0 && nColorTempTotal != 0)
        color_temp = nColorTempTotal / nWeightTotal;

    return color_temp;
}

static MS_S32 pAWB_ColorTempToGain(AWB_CT_CURVE *pCtCurve, MS_S32 nLightNum, MS_U32 nCT, MS_U32 *nCtRgain, MS_U32 *nCtBgain)
{
    MS_S32 nRgain, nBgain;
    MS_S32 gain_offset, gain_total;
    MS_S32 ct_offset, ct_total;
    MS_S32 index;

    for (index = 0; index < nLightNum; index++)
    {
        if (nCT >= pCtCurve[index].ColorTemp)
            break;
    }

    if (index < nLightNum)
    {
        if (index == 0)
        {
            *nCtRgain = pCtCurve[0].Rgain;
            *nCtBgain = pCtCurve[0].Bgain;
            return 0;
        }

        ct_total = pCtCurve[index - 1].ColorTemp - pCtCurve[index].ColorTemp;
        if (ct_total > 0)
        {
            ct_offset = nCT - pCtCurve[index].ColorTemp;
            gain_total = pCtCurve[index - 1].Rgain - pCtCurve[index].Rgain;
            gain_offset = ct_offset * gain_total / ct_total;
            nRgain = pCtCurve[index].Rgain + gain_offset;
            nRgain = CAM_OS_MAX(nRgain, 1);

            gain_total = pCtCurve[index - 1].Bgain - pCtCurve[index].Bgain;
            gain_offset = ct_offset * gain_total / ct_total;
            nBgain = pCtCurve[index].Bgain + gain_offset;
            nBgain = CAM_OS_MAX(nBgain, 1);

            *nCtRgain = nRgain;
            *nCtBgain = nBgain;
            return 0;
        }
    }

    *nCtRgain = 1;
    *nCtBgain = 1;
    return -1;
}

static MS_CAM_BOOL pAWB_GetPrevGain2(cam_awb_handle_t *handle, MS_U32 *rgain, MS_U32 *bgain)
{
    MS_U32 prev_rgain;
    MS_U32 prev_bgain;

    prev_rgain = handle->asPreGain[0].Rgain;
    prev_bgain = handle->asPreGain[0].Bgain;
    handle->asLightGain[8].Rgain = prev_rgain;
    handle->asLightGain[8].Bgain = prev_bgain;
    *rgain = prev_rgain;
    *bgain = prev_bgain;
    return 0;
}

static void pAWB_ShowDebugLog(cam_awb_handle_t *handle)
{
    MS_U8 i;

    if (handle->uDbgLevel == 1)
    {
        CamOsPrintf("[AWB_%04u] ALG = %02d, CurrRg = %05hu, CurrBg = %05hu, ApplyRg = %05hu, ApplyBg = %05hu, TRg = %05hu, TBg = %hu,05 1st = %02d, 2nd = %02d, 3rd = %02d, LV = %u, Stable = %01d, CT = %05hu, WP = %02d,",
            handle->u4SyncFrameCnt, handle->eAwbAlgMode, handle->sCurGain.Rgain, handle->sCurGain.Bgain, handle->sApplyGain.Rgain, handle->sApplyGain.Bgain,
            handle->asLightGain[9].Rgain, handle->asLightGain[9].Bgain, handle->uLightFirst, handle->uLightSecond, handle->uLightThird, handle->u4LvValue,
            handle->IsStable, handle->u2ColorTemp, handle->uRefWPInd);
        for (i = 0; i < handle->uLightNum; i++)
            CamOsPrintf("LT[%02d] : Counts / RegionCount / Weight = %05u / %05u / %05u,", i, handle->sLightCount[i].u4Count, handle->sLightCount[i].u4RegionCount, handle->sLightCount[i].u4Weight);
        for (i = 0; i < handle->uLightNum; i++)
            CamOsPrintf("WpWt[%02d] : WpWeight / ChkWpWeight = %03d / %03u,", i, handle->AwbWpWeight[i], handle->u4ChkWpWeight[i]);
        for (i = 0; i < handle->uLightNum; i++)
            CamOsPrintf("DynWt[%02d] : Current / Target = %03d / %03d,", i, handle->AwbDynamicCTWeight[0][i], handle->AwbDynamicCTWeight[1][i]);
        CamOsPrintf("NoFound : %05u, EffectTotal : %05u, Speed : %03hu,", handle->u4NoFoundCount, handle->u4EffectTotalCount, handle->uSpeed);
        CamOsPrintf("Conv : %03hu, ConvOut : %03hu, ", handle->u2CnvgThd, handle->u2CnvgOutThd);
        CamOsPrintf("Rg1 = %05hu, Bg1 = %05hu, Rg2 = %05hu, Bg2 = %05hu, Rg3 = %05hu, Bg3 = %05hu, Rg4 = %05hu, Bg4 = %05hu\n",
            handle->asLightGain[6].Rgain, handle->asLightGain[6].Bgain, handle->asLightGain[7].Rgain, handle->asLightGain[7].Bgain,
            handle->asLightGain[5].Rgain, handle->asLightGain[5].Bgain, handle->asLightGain[3].Rgain, handle->asLightGain[3].Bgain);
    }
    else if (handle->uDbgLevel == 2)
    {
        CamOsPrintf("====GOLEDN LIGHT AREA====\n");
        for (i = 0; i < handle->uLightNum; i++)
            CamOsPrintf("Golden[%02d] : %03d, %03d, %03d, %03d\n", i, handle->AwbLightArea[i].P0_X, handle->AwbLightArea[i].P0_Y, handle->AwbLightArea[i].P2_X, handle->AwbLightArea[i].P2_Y);
        CamOsPrintf("====APPLY CALIDATA LIGHT AREA====\n");
        for (i = 0; i < handle->uLightNum; i++)
            CamOsPrintf("Cali[%02d] : %03d, %03d, %03d, %03d\n", i, handle->AwbCaliLightArea[i].P0_X, handle->AwbCaliLightArea[i].P0_Y, handle->AwbCaliLightArea[i].P2_X, handle->AwbCaliLightArea[i].P2_Y);
        CamOsPrintf("====CURRENT USE LIGHT AREA====\n");
        for (i = 0; i < handle->uLightNum; i++)
            CamOsPrintf("Current[%02d] : %03d, %03d, %03d, %03d\n", i, handle->pLightArea[i].P0_X, handle->pLightArea[i].P0_Y, handle->pLightArea[i].P2_X, handle->pLightArea[i].P2_Y);
    }
}

static MS_CAM_BOOL pAWB_CalcGain(cam_awb_handle_t *handle)
{
    MS_U32 rgain = 1024;
    MS_U32 bgain = 1024;
    MS_U32 default_rgain;
    MS_U32 default_bgain;
    MS_U16 diff_frame;
    MS_S32 i;
    MS_U32 nColorTemp;

    pAWB_GetDaylightGain(handle, &default_rgain, &default_bgain);
    diff_frame = handle->u4SyncFrameCnt - handle->u4InitFrameCnt;
    pAWB_GetLightGain_GrayWorld(handle, &handle->sStabilizer.strInfo.CurGW.Rgain, &handle->sStabilizer.strInfo.CurGW.Bgain);

    if (handle->eAwbAlgMode == AWB_ALG_GRAYWORLD)
    {
        rgain = handle->sStabilizer.strInfo.CurGW.Rgain;
        bgain = handle->sStabilizer.strInfo.CurGW.Bgain;
    }
    else if (handle->uLightFirst >= handle->uLightNum)
    {
        pAWB_GetPrevGain2(handle, &rgain, &bgain);
        if (handle->eAwbAdvMode == AWB_ADV_ADVANCE && handle->bEnableUserArea && handle->uUserLightFirst < 4)
            pAWB_GetUserGain(handle, &rgain, &bgain);
    }
    else
    {
        if (handle->eAwbAlgMode == AWB_ALG_BALANCE)
            pAWB_GetLightGain_Balance(handle, &rgain, &bgain);
        else
            pAWB_GetLightGain_Normal(handle, &rgain, &bgain);

        pAWB_MixDaylightGain(handle, default_rgain, default_bgain, &rgain, &bgain);
        pAWB_GetPreferenceGain(handle, &rgain, &bgain);

        if (handle->eAwbAdvMode == AWB_ADV_ADVANCE && handle->bEnableUserArea && handle->uUserLightFirst < 4)
        {
            pAWB_MixUserGain(handle, &rgain, &bgain);
        }
        else
        {
            handle->asLightGain[5].Rgain = 1024;
            handle->asLightGain[5].Bgain = 1024;
        }

        pAWB_MixSpecialCasePreferGain(handle, &rgain, &bgain);
    }

    nColorTemp = pAWB_CalcColorTempByWeight(handle);

    rgain = CAM_OS_MIN(rgain, handle->sCtLimitAttr.u2MaxRgain);
    rgain = CAM_OS_MAX(rgain, handle->sCtLimitAttr.u2MinRgain);
    bgain = CAM_OS_MIN(bgain, handle->sCtLimitAttr.u2MaxBgain);
    bgain = CAM_OS_MAX(bgain, handle->sCtLimitAttr.u2MinBgain);

    handle->asLightGain[9].Rgain = rgain;
    handle->asLightGain[9].Bgain = bgain;

    for (i = 7; i > 0; i--)
    {
        handle->asPreGain[i].Rgain = handle->asPreGain[i - 1].Rgain;
        handle->asPreGain[i].Bgain = handle->asPreGain[i - 1].Bgain;
        handle->asPreGain[i].u4Confidence = handle->asPreGain[i - 1].u4Confidence;
        handle->asPreGain[i].u4FrameCnt = handle->asPreGain[i - 1].u4FrameCnt;
    }
    handle->asPreGain[0].Rgain = rgain;
    handle->asPreGain[0].Bgain = bgain;
    handle->asPreGain[0].u4Confidence = (handle->sLightCount[handle->uLightFirst].u4Count + handle->sLightCount[handle->uLightSecond].u4Count) * 100 / (handle->u4EffectTotalCount + 1);
    handle->asPreGain[0].u4FrameCnt = handle->u4SyncFrameCnt;

    if (handle->pAWB_isConverged(handle) == MS_FALSE || handle->bForceUpdate == MS_TRUE)
    {
        if (diff_frame > handle->uDoFastAWBThr)
        {
            handle->sCurGain.Rgain = pAWB_GetSmoothBySpeed(handle, handle->uSpeed, handle->sCurGain.Rgain, rgain);
            handle->sCurGain.Bgain = pAWB_GetSmoothBySpeed(handle, handle->uSpeed, handle->sCurGain.Bgain, bgain);
            handle->u2ColorTemp = pAWB_GetSmoothBySpeed(handle, handle->uSpeed, handle->u2ColorTemp, nColorTemp);
        }
        else
        {
            handle->sCurGain.Rgain = rgain;
            handle->sCurGain.Bgain = bgain;
            handle->u2ColorTemp = nColorTemp;
        }
        handle->sCTGain.Rgain = handle->asLightGain[7].Rgain;
        handle->sCTGain.Ggain = 1024;
        handle->sCTGain.Bgain = handle->asLightGain[7].Bgain;
        handle->u4GainStableCount = 0;
        handle->bForceUpdate = MS_FALSE;
    }
    else if (handle->u4GainStableCount < 3)
    {
        if (handle->u4GainStableCount == 0)
        {
            handle->sStabilizer.strInfo.RefGW.Rgain = handle->sStabilizer.strInfo.CurGW.Rgain;
            handle->sStabilizer.strInfo.RefGW.Bgain = handle->sStabilizer.strInfo.CurGW.Bgain;
        }
        handle->sCurGain.Rgain = pAWB_GetSmoothBySpeed(handle, 50, handle->sCurGain.Rgain, rgain);
        handle->sCurGain.Bgain = pAWB_GetSmoothBySpeed(handle, 50, handle->sCurGain.Bgain, bgain);
        handle->u2ColorTemp = pAWB_GetSmoothBySpeed(handle, 50, handle->u2ColorTemp, nColorTemp);
        handle->u4GainStableCount++;
    }

    if (handle->uDbgLevel == 6)
        CamOsPrintf("[AWb Stblz] CurRgain = %lu, CurBgain = %lu\n", handle->sCurGain.Rgain, handle->sCurGain.Bgain);

    return 0;
}

static MS_CAM_BOOL pAWB_isConverged(cam_awb_handle_t *handle)
{
    MS_U32 AlgoRgDiff = abs((MS_S32)handle->sCurGain.Rgain - (MS_S32)handle->asLightGain[9].Rgain);
    MS_U32 AlgoBgDiff = abs((MS_S32)handle->sCurGain.Bgain - (MS_S32)handle->asLightGain[9].Bgain);
    MS_U32 GWRgDiff;
    MS_U32 GWBgDiff;
    AWB_STABILIZER *pStblz = &handle->sStabilizer;

    if (handle->uDbgLevel == 6)
    {
        CamOsPrintf("======== Frame:%lu =========\n", handle->u4SyncFrameCnt);
        CamOsPrintf("[AWb Stblz] Enable:%d, GlbGainThd:%lu, CountThd:%lu, ForceTriGainThd:%lu\n", pStblz->strParam.bEnable, pStblz->strParam.u2GlbGainThd, pStblz->strParam.u2CountThd, pStblz->strParam.u2ForceTriGainThd);
        CamOsPrintf("[AWb Stblz] RefGlb_Rgain:%lu, RefGlb_Bgain:%lu\n", pStblz->strInfo.RefGW.Rgain, pStblz->strInfo.RefGW.Bgain);
        CamOsPrintf("[AWb Stblz] CurGlb_Rgain:%lu, CurGlb_Bgain:%lu\n", pStblz->strInfo.CurGW.Rgain, pStblz->strInfo.CurGW.Bgain);
    }

    if (handle->IsStable == 1)
    {
        if (CAM_OS_MAX(AlgoRgDiff, AlgoBgDiff) > handle->u2CnvgOutThd)
        {
            if (pStblz->strParam.bEnable == MS_TRUE)
            {
                GWRgDiff = abs((MS_S32)pStblz->strInfo.CurGW.Rgain - (MS_S32)pStblz->strInfo.RefGW.Rgain);
                GWBgDiff = abs((MS_S32)pStblz->strInfo.CurGW.Bgain - (MS_S32)pStblz->strInfo.RefGW.Bgain);
                if (handle->uDbgLevel == 6)
                    CamOsPrintf("[AWb Stblz] Diff_Rgain:%lu, Diff_Rgain:%lu\n", GWRgDiff, GWBgDiff);

                if (CAM_OS_MAX(GWRgDiff, GWBgDiff) > pStblz->strParam.u2GlbGainThd)
                {
                    if ((CAM_OS_MAX(AlgoRgDiff, AlgoBgDiff) > pStblz->strParam.u2ForceTriGainThd) && (CAM_OS_MAX(GWRgDiff, GWBgDiff) > pStblz->strParam.u2ForceTriGainThd))
                    {
                        handle->IsStable = 0;
                        return MS_FALSE;
                    }

                    pStblz->strInfo.u2UnStbCnt++;
                    if (pStblz->strInfo.u2UnStbCnt > pStblz->strParam.u2CountThd)
                    {
                        handle->IsStable = 0;
                        return MS_FALSE;
                    }

                    handle->IsStable = 1;
                    return MS_TRUE;
                }

                pStblz->strInfo.u2UnStbCnt = 0;
                handle->IsStable = 1;
                return MS_TRUE;
            }

            handle->IsStable = 0;
            return MS_FALSE;
        }

        pStblz->strInfo.u2UnStbCnt = 0;
        return MS_TRUE;
    }

    if (CAM_OS_MAX(AlgoRgDiff, AlgoBgDiff) <= handle->u2CnvgThd)
    {
        pStblz->strInfo.u2UnStbCnt = 0;
        handle->IsStable = 1;
        return MS_TRUE;
    }

    handle->IsStable = 0;
    return MS_FALSE;
}

static MS_S32 pAWB_GainStrength(cam_awb_handle_t *handle)
{
    if (handle->uRGStrength != 128)
        handle->sApplyGain.Rgain = (handle->sCurGain.Rgain * handle->uRGStrength) >> 7;
    else
        handle->sApplyGain.Rgain = handle->sCurGain.Rgain;

    if (handle->uBGStrength != 128)
        handle->sApplyGain.Bgain = (handle->sCurGain.Bgain * handle->uBGStrength) >> 7;
    else
        handle->sApplyGain.Bgain = handle->sCurGain.Bgain;

    return 0;
}

void pAWB_CheckSpecialCaseCnt(cam_awb_handle_t *handle, MS_S32 x, MS_S32 y)
{
    MS_U8 CaseIndex;
    MS_U8 ZoneIndex;
    MS_S32 Dist;
    MS_S32 CenterX;
    MS_S32 CenterY;
    MS_U32 Radius;

    for (CaseIndex = 0; CaseIndex < handle->sSpecial.strParam.u4CaseNum; CaseIndex++)
    {
        for (ZoneIndex = 0; ZoneIndex < handle->sSpecial.strParam.strCase[CaseIndex].uGroup1_ZoneNum; ZoneIndex++)
        {
            CenterX = handle->sSpecial.strParam.strCase[CaseIndex].u2Group1_CenterX[ZoneIndex];
            CenterY = handle->sSpecial.strParam.strCase[CaseIndex].u2Group1_CenterY[ZoneIndex];
            Radius = handle->sSpecial.strParam.strCase[CaseIndex].uGroup1_Radius[ZoneIndex];
            Dist = (x - CenterX) * (x - CenterX) + (y - CenterY) * (y - CenterY);
            if (Dist <= Radius * Radius)
            {
                handle->sSpecial.strInfo.u4Group1Cnt[CaseIndex]++;
                break;
            }
        }

        for (ZoneIndex = 0; ZoneIndex < handle->sSpecial.strParam.strCase[CaseIndex].uGroup2_ZoneNum; ZoneIndex++)
        {
            CenterX = handle->sSpecial.strParam.strCase[CaseIndex].u2Group2_CenterX[ZoneIndex];
            CenterY = handle->sSpecial.strParam.strCase[CaseIndex].u2Group2_CenterY[ZoneIndex];
            Radius = handle->sSpecial.strParam.strCase[CaseIndex].uGroup2_Radius[ZoneIndex];
            Dist = (x - CenterX) * (x - CenterX) + (y - CenterY) * (y - CenterY);
            if (Dist <= Radius * Radius)
            {
                handle->sSpecial.strInfo.u4Group2Cnt[CaseIndex]++;
                break;
            }
        }
    }
}

void pAWB_CheckSpecialCaseRatio(cam_awb_handle_t *handle)
{
    MS_U8 CaseIndex;
    MS_U8 CtIndex;
    MS_S32 Percent;
    MS_S32 BV = handle->AwbInputParameter->nBV;
    MS_S32 TargetRatio;
    MS_S32 CurRatio;
    INTP_LUT_P temp;

    for (CaseIndex = 0; CaseIndex < handle->sSpecial.strParam.u4CaseNum; CaseIndex++)
    {
        Percent = CAM_OS_MIN(handle->sSpecial.strInfo.u4Group1Cnt[CaseIndex] * 100 / ((handle->AwbInputParameter->HDRMode == 1) ? 128 * 90 : 128 * 90 / 2), 100);
        if (handle->sSpecial.strParam.strCase[CaseIndex].uGroup1_CntLutNodeNum == 0)
        {
            handle->sSpecial.strInfo.u4Group1CntRatio[CaseIndex] = 100;
        }
        else
        {
            temp.u2NumOfPoints = handle->sSpecial.strParam.strCase[CaseIndex].uGroup1_CntLutNodeNum;
            temp.i4X = handle->sSpecial.strParam.strCase[CaseIndex].s4Group1_CntLutX;
            temp.i4Y = handle->sSpecial.strParam.strCase[CaseIndex].s4Group1_CntLutY;
            handle->sSpecial.strInfo.u4Group1CntRatio[CaseIndex] = Interp_LUT_P(temp, Percent);
        }

        Percent = CAM_OS_MIN(handle->sSpecial.strInfo.u4Group2Cnt[CaseIndex] * 100 / ((handle->AwbInputParameter->HDRMode == 1) ? 128 * 90 : 128 * 90 / 2), 100);
        if (handle->sSpecial.strParam.strCase[CaseIndex].uGroup2_CntLutNodeNum == 0)
        {
            handle->sSpecial.strInfo.u4Group2CntRatio[CaseIndex] = 100;
        }
        else
        {
            temp.u2NumOfPoints = handle->sSpecial.strParam.strCase[CaseIndex].uGroup2_CntLutNodeNum;
            temp.i4X = handle->sSpecial.strParam.strCase[CaseIndex].s4Group2_CntLutX;
            temp.i4Y = handle->sSpecial.strParam.strCase[CaseIndex].s4Group2_CntLutY;
            handle->sSpecial.strInfo.u4Group2CntRatio[CaseIndex] = Interp_LUT_P(temp, Percent);
        }

        if (handle->sSpecial.strParam.strCase[CaseIndex].uBvLutNodeNum == 0)
        {
            handle->sSpecial.strInfo.u4BvRatio[CaseIndex] = 1024;
        }
        else
        {
            temp.u2NumOfPoints = handle->sSpecial.strParam.strCase[CaseIndex].uBvLutNodeNum;
            temp.i4X = handle->sSpecial.strParam.strCase[CaseIndex].s4BvLutX;
            temp.i4Y = handle->sSpecial.strParam.strCase[CaseIndex].s4BvLutY;
            handle->sSpecial.strInfo.u4BvRatio[CaseIndex] = Interp_LUT_P(temp, BV);
        }

        TargetRatio = handle->sSpecial.strInfo.u4Group1CntRatio[CaseIndex] * handle->sSpecial.strInfo.u4Group2CntRatio[CaseIndex] * handle->sSpecial.strInfo.u4BvRatio[CaseIndex] / 1024 / 100;
        CurRatio = (handle->sSpecial.u4HistCaseRatio[CaseIndex] * 80 + TargetRatio * 20 + 50) / 100;
        if (CurRatio == handle->sSpecial.u4HistCaseRatio[CaseIndex])
        {
            if ((MS_U32)CurRatio < (MS_U32)TargetRatio)
                CurRatio++;
            else if ((MS_U32)CurRatio > (MS_U32)TargetRatio)
                CurRatio--;
        }
        handle->sSpecial.u4HistCaseRatio[CaseIndex] = CurRatio;
        handle->sSpecial.strInfo.u4CaseRatio[CaseIndex] = CurRatio;

        for (CtIndex = 0; CtIndex < 10; CtIndex++)
        {
            if (handle->sSpecial.strParam.strCase[CaseIndex].eMode == AWB_SPECIAL_WEIGHTCTRL)
                handle->sSpecial.strInfo.u2CaseWeight[CaseIndex][CtIndex] = Interp(0, 100, 100, handle->sSpecial.strParam.strCase[CaseIndex].u2Weight[CtIndex], CurRatio);
            else
                handle->sSpecial.strInfo.u2CaseWeight[CaseIndex][CtIndex] = 100;

            if (CaseIndex == 0)
                handle->sSpecial.strInfo.u2SpecialWeight[CtIndex] = handle->sSpecial.strInfo.u2CaseWeight[0][CtIndex];
            else
                handle->sSpecial.strInfo.u2SpecialWeight[CtIndex] = handle->sSpecial.strInfo.u2SpecialWeight[CtIndex] * handle->sSpecial.strInfo.u2CaseWeight[CaseIndex][CtIndex] / 100;
        }
    }
}

void pAWB_MixSpecialCasePreferGain(cam_awb_handle_t *handle, MS_U32 *rgain, MS_U32 *bgain)
{
    MS_U8 CaseIndex;
    MS_BOOL PreferGainEn;
    MS_U32 TmpRgain;
    MS_U32 TmpBgain;

    for (CaseIndex = 0; CaseIndex < handle->sSpecial.strParam.u4CaseNum; CaseIndex++)
    {
        PreferGainEn = 0;
        handle->sSpecial.strInfo.u2SpecialRgain[CaseIndex] = 1024;
        handle->sSpecial.strInfo.u2SpecialBgain[CaseIndex] = 1024;
        if (handle->sSpecial.strParam.strCase[CaseIndex].eMode == AWB_SPECIAL_PREFER_CT)
        {
            pAWB_ColorTempToGain(handle->pCtCurve, handle->uLightNum, handle->sSpecial.strParam.strCase[CaseIndex].u4PreferCT, &TmpRgain, &TmpBgain);
            handle->sSpecial.strInfo.u2SpecialRgain[CaseIndex] = TmpRgain;
            handle->sSpecial.strInfo.u2SpecialBgain[CaseIndex] = TmpBgain;
            PreferGainEn = 1;
        }
        else if (handle->sSpecial.strParam.strCase[CaseIndex].eMode == AWB_SPECIAL_PREFER_GAIN)
        {
            handle->sSpecial.strInfo.u2SpecialRgain[CaseIndex] = handle->sSpecial.strParam.strCase[CaseIndex].u2PreferRgain;
            handle->sSpecial.strInfo.u2SpecialBgain[CaseIndex] = handle->sSpecial.strParam.strCase[CaseIndex].u2PreferBgain;
            PreferGainEn = 1;
        }

        if (PreferGainEn)
        {
            *rgain = Interp(0, 100, *rgain, handle->sSpecial.strInfo.u2SpecialRgain[CaseIndex], handle->sSpecial.strInfo.u4CaseRatio[CaseIndex]);
            *bgain = Interp(0, 100, *bgain, handle->sSpecial.strInfo.u2SpecialBgain[CaseIndex], handle->sSpecial.strInfo.u4CaseRatio[CaseIndex]);
        }
    }
}

static MS_S32 pAWB_Process(cam_awb_handle_t *handle)
{
    handle->pAWB_SetDebugParam(handle);
    if (handle->eAwbAlgMode == AWB_ALG_FOCUS)
    {
        pAWB_CheckRefWhitePoint(handle);
        pAWB_MultiLS_Check(handle);
    }
    pAWB_GetLightSource(handle);
    pAWB_GetUserLight(handle);
    handle->pAWB_GetDebugLevel(handle);
    pAWB_CalcGain(handle);
    pAWB_GainStrength(handle);
    pAWB_ApplyGain(handle);
    pAWB_ShowDebugLog(handle);

    return 0;
}

static void pAWB_ManualGain(cam_awb_handle_t *handle)
{
    MWB_GAIN sWBGain;

    if (handle->eAwbCtrlMode == AWB_CONTROL_MANUAL)
    {
        sWBGain.u2Rgain = handle->sMwbAttr.u2Rgain;
        sWBGain.u2Grgain = handle->sMwbAttr.u2Grgain;
        sWBGain.u2Gbgain = handle->sMwbAttr.u2Gbgain;
        sWBGain.u2Bgain = handle->sMwbAttr.u2Bgain;
        handle->pAWB_SetAllGain(handle, sWBGain);
        return;
    }

    switch (handle->eAwbCtrlMode)
    {
    case AWB_CONTROL_SUNLIGHT:
        handle->sApplyGain.Rgain = handle->pPresetGain[1].Rgain;
        handle->sApplyGain.Bgain = handle->pPresetGain[1].Bgain;
        break;
    case AWB_CONTROL_CLOUDY:
        handle->sApplyGain.Rgain = handle->pPresetGain[8].Rgain;
        handle->sApplyGain.Bgain = handle->pPresetGain[8].Bgain;
        break;
    case AWB_CONTROL_SHADE:
        handle->sApplyGain.Rgain = handle->pPresetGain[0].Rgain;
        handle->sApplyGain.Bgain = handle->pPresetGain[0].Bgain;
        break;
    case AWB_CONTROL_TUNGSTEN:
        handle->sApplyGain.Rgain = handle->pPresetGain[4].Rgain;
        handle->sApplyGain.Bgain = handle->pPresetGain[4].Bgain;
        break;
    case AWB_CONTROL_FLUORESCENT:
        handle->sApplyGain.Rgain = handle->pPresetGain[3].Rgain;
        handle->sApplyGain.Bgain = handle->pPresetGain[3].Bgain;
        break;
    case AWB_CONTROL_INCANDESCENT:
        handle->sApplyGain.Rgain = handle->pPresetGain[5].Rgain;
        handle->sApplyGain.Bgain = handle->pPresetGain[5].Bgain;
        break;
    case AWB_CONTROL_HORIZON:
        handle->sApplyGain.Rgain = handle->pPresetGain[6].Rgain;
        handle->sApplyGain.Bgain = handle->pPresetGain[6].Bgain;
        break;
    default:
        return;
    }
    pAWB_ApplyGain(handle);
}

static void pAWB_CTManualGain(cam_awb_handle_t *handle)
{
    pAWB_ColorTempToGain(handle->pCtCurve, handle->uLightNum, handle->sCTMwbAttr.strParam.u4CT, (MS_U32 *)&handle->sCTMwbAttr.strInfo.u2Rgain,
                         (MS_U32 *)&handle->sCTMwbAttr.strInfo.u2Bgain);
    handle->sCTMwbAttr.strInfo.u2Grgain = 1024;
    handle->sCTMwbAttr.strInfo.u2Gbgain = 1024;
    handle->sApplyGain.Rgain = handle->sCTMwbAttr.strInfo.u2Rgain;
    handle->sApplyGain.Bgain = handle->sCTMwbAttr.strInfo.u2Bgain;
    handle->u2ColorTemp = handle->sCTMwbAttr.strParam.u4CT;
    pAWB_ApplyGain(handle);
}

static MS_S32 pAWB_GetAwbAlgMode(cam_awb_handle_t *handle, MS_U16 *eAwbAlgMode)
{
    *eAwbAlgMode = handle->eAwbAlgMode;

    return 0;
}

static MS_S32 pAWB_SetAwbAlgMode(cam_awb_handle_t *handle, AWB_ALG_MODE eAwbAlgMode)
{
    if (eAwbAlgMode >= AWB_ALG_NUM)
        return -1;

    handle->eAwbAlgMode = eAwbAlgMode;

    return 0;
}

static MS_S32 pAWB_SetApiState(cam_awb_handle_t *handle, AWB_API_STATE state)
{
    handle->eAwbApiState = state;
    if (state == AWB_API_STATE_PAUSE)
        handle->eAwbState = AWB_SM_PAUSE;
    else
        handle->eAwbState = AWB_SM_RESUME;

    return 0;
}

static MS_S32 pAWB_GetApiState(cam_awb_handle_t *handle, AWB_API_STATE *state)
{
    *state = handle->eAwbApiState;

    return 0;
}

static MS_S32 pAWB_SetApiMode(cam_awb_handle_t *handle, AWB_API_MODE mode)
{
    handle->eAwbApiMode = mode;
    if (handle->eAwbApiState != AWB_API_STATE_PAUSE)
    {
        if (mode == AWB_API_MODE_MANUAL)
        {
            handle->eAwbMode = AWB_MODE_MANUAL;
            handle->eAwbCtrlMode = AWB_CONTROL_MANUAL;
            handle->eAwbState = AWB_SM_MANUAL;
        }
        else if (mode == AWB_API_MODE_CTMANUAL)
        {
            handle->eAwbState = AWB_SM_CTMANUAL;
        }
        else
        {
            handle->eAwbMode = AWB_MODE_AUTO;
            handle->eAwbCtrlMode = AWB_CONTROL_AUTO;
            handle->eAwbState = AWB_SM_CAL;
        }
    }

    return 0;
}

static MS_S32 pAWB_GetApiMode(cam_awb_handle_t *handle, AWB_API_MODE *mode)
{
    *mode = handle->eAwbApiMode;

    return 0;
}

static MS_S32 pAWB_SetMode(cam_awb_handle_t *handle, AWB_MODE mode)
{
    handle->eAwbMode = mode;
    if (mode == AWB_MODE_MANUAL)
    {
        handle->eAwbCtrlMode = AWB_CONTROL_MANUAL;
        handle->eAwbState = AWB_SM_MANUAL;
    }
    else
    {
        handle->eAwbCtrlMode = AWB_CONTROL_AUTO;
        handle->eAwbState = AWB_SM_RESUME;
    }

    return 0;
}

static MS_S32 pAWB_SetScene(cam_awb_handle_t *handle, AWB_SCENE scene)
{
    handle->eAwbSceneMode = scene;
    handle->eAwbState = AWB_SM_MANUAL;

    return 0;
}

static MS_S32 pAWB_SetFastMode(cam_awb_handle_t *handle, MS_CAM_BOOL enable)
{
    handle->bFastMode = enable;
    handle->uSpeed = 100;

    return 0;
}

static MS_S32 pAWB_SetGain(cam_awb_handle_t *handle, AWB_GAIN awb_gain)
{
    MS_S32 state = 0;

    if (handle->eAwbMode == AWB_MODE_MANUAL)
    {
        handle->sApplyGain.Rgain = awb_gain.Rgain;
        handle->sApplyGain.Bgain = awb_gain.Bgain;
        pAWB_ApplyGain(handle);
    }
    else
    {
        state = -1;
    }

    return state;
}

static MS_S32 pAWB_SetCheckingIROff(cam_awb_handle_t *handle, MS_CAM_BOOL enable)
{
    handle->bCheckIROff = enable;

    return 0;
}

static MS_S32 pAWB_GetGain(cam_awb_handle_t *handle, AWB_GAIN *awb_gain)
{
    awb_gain->Rgain = handle->sApplyGain.Rgain;
    awb_gain->Ggain = handle->sApplyGain.Ggain;
    awb_gain->Bgain = handle->sApplyGain.Bgain;

    return 0;
}

MS_CAM_BOOL pAWB_GetLockStatus(cam_awb_handle_t *handle)
{
    MS_CAM_BOOL status;

    if (handle->eAwbState == AWB_SM_RESUME)
        status = MS_TRUE;
    else
        status = MS_FALSE;

    return status;
}

MS_CAM_BOOL pAWB_GetLockSupport(cam_awb_handle_t *handle)
{
    return MS_TRUE;
}

static MS_U8 pAWB_IsStable(cam_awb_handle_t *handle)
{
    MS_U8 stable;

    stable = handle->IsStable;

    return stable;
}

static MS_S32 pAWB_Enable(cam_awb_handle_t *handle)
{
    handle->eAwbState = AWB_SM_START;

    return 0;
}

static MS_S32 pAWB_Disable(cam_awb_handle_t *handle)
{
    handle->eAwbState = AWB_SM_STOP;

    return 0;
}

static MS_S32 pAWB_GetSMState(cam_awb_handle_t *handle)
{
    return handle->eAwbState;
}

static MS_S32 pAWB_Pause(cam_awb_handle_t *handle)
{
    handle->eAwbState = AWB_SM_PAUSE;

    return 0;
}

static MS_S32 pAWB_Resume(cam_awb_handle_t *handle)
{
    if (handle->eAwbMode == AWB_MODE_AUTO)
        handle->eAwbState = AWB_SM_RESUME;
    else
        handle->eAwbState = AWB_SM_PAUSE;

    return 0;
}

static MS_S32 pAWB_GetConvergeSpeed(cam_awb_handle_t *handle, MS_U8 *speed)
{
    *speed = handle->uSpeed;

    return 0;
}

static MS_S32 pAWB_SetConvergeSpeed(cam_awb_handle_t *handle, MS_U8 speed)
{
    if ((speed > 100) || (speed == 0))
        return -1;

    handle->uSpeed = speed;

    return 0;
}

static MS_S32 pAWB_GetConvergeThd(cam_awb_handle_t *handle, MS_U8 *InThreshold, MS_U8 *OutThreshold)
{
    *InThreshold = handle->u2CnvgThd;
    *OutThreshold = handle->u2CnvgOutThd;

    return 0;
}

static MS_S32 pAWB_SetConvergeThd(cam_awb_handle_t *handle, MS_U8 InThreshold, MS_U8 OutThreshold)
{
    handle->u2CnvgThd = InThreshold;
    handle->u2CnvgOutThd = OutThreshold;

    return 0;
}

static MS_S32 pAWB_GetGainStrength(cam_awb_handle_t *handle, MS_U8 *RGstreh, MS_U8 *BGstreh)
{
    *RGstreh = handle->uRGStrength;
    *BGstreh = handle->uBGStrength;

    return 0;
}

static MS_S32 pAWB_SetGainStrength(cam_awb_handle_t *handle, MS_U8 RGstreh, MS_U8 BGstreh)
{
    handle->uRGStrength = RGstreh;
    handle->uBGStrength = BGstreh;

    return 0;
}

static MS_S32 pAWB_GetCTMwb(cam_awb_handle_t *handle, AWB_CTMWB_PARAM *pCTMwb)
{
    memcpy(pCTMwb, &handle->sCTMwbAttr.strParam, sizeof(AWB_CTMWB_PARAM));

    return 0;
}

static MS_S32 pAWB_SetCTMwb(cam_awb_handle_t *handle, AWB_CTMWB_PARAM *sCTMwb)
{
    memcpy(&handle->sCTMwbAttr.strParam, sCTMwb, sizeof(AWB_CTMWB_PARAM));
    if (handle->eAwbApiMode == AWB_API_MODE_CTMANUAL)
        handle->eAwbState = AWB_SM_CTMANUAL;

    return 0;
}

static MS_S32 pAWB_GetAwbAttr(cam_awb_handle_t *handle, AWB_ATTR_S *pAwbAttr)
{
    handle->sAwbAttr.uSpeed = handle->uSpeed;
    memcpy(pAwbAttr, &handle->sAwbAttr, sizeof(AWB_ATTR_S));

    return 0;
}

static MS_S32 pAWB_SetAwbAttr(cam_awb_handle_t *handle, AWB_ATTR_S *sAwbAttr)
{
    MS_S32 nReturn;

    memcpy(&handle->sAwbAttr, sAwbAttr, sizeof(AWB_ATTR_S));
    nReturn = handle->pAWB_SetConvergeSpeed(handle, sAwbAttr->uSpeed);

    return nReturn;
}

static MS_S32 pAWB_GetAwbAdvMode(cam_awb_handle_t *handle, MS_U16 *eAwbAdvMode)
{
    *eAwbAdvMode = handle->eAwbAdvMode;

    return 0;
}

static MS_S32 pAWB_SetAwbAdvMode(cam_awb_handle_t *handle, MS_U16 eAwbAdvMode)
{
    if (eAwbAdvMode >= AWB_ADV_NUM)
        return -1;

    handle->eAwbAdvMode = eAwbAdvMode;

    return 0;
}

static MS_S32 pAWB_GetMwbAttr(cam_awb_handle_t *handle, MWB_ATTR_S *pMwbAttr)
{
    memcpy(pMwbAttr, &handle->sMwbAttr, sizeof(MWB_ATTR_S));

    return 0;
}

static MS_S32 pAWB_SetMwbAttr(cam_awb_handle_t *handle, MWB_ATTR_S *sMwbAttr)
{
    memcpy(&handle->sMwbAttr, sMwbAttr, sizeof(MWB_ATTR_S));

    return 0;
}

static MS_S32 pAWB_GetUserExtraArea(cam_awb_handle_t *handle, AWB_EXTRA_LT_S *pExtraAttr)
{
    MS_S32 i;

    pExtraAttr->bEnable = handle->bEnableUserArea;
    for (i = 0; i < 4; i++)
    {
        pExtraAttr->pUserArea[i].u2WhiteRgain = handle->sUserArea[i].u2WhiteRgain;
        pExtraAttr->pUserArea[i].u2WhiteBgain = handle->sUserArea[i].u2WhiteBgain;
        pExtraAttr->pUserArea[i].u2LvValue = handle->sUserArea[i].u2LvValue;
        pExtraAttr->pUserArea[i].uAreaSize = handle->sUserArea[i].uAreaSize;
        pExtraAttr->pUserArea[i].bExclude = handle->sUserArea[i].bExclude;
    }

    return 0;
}

static MS_S32 pAWB_SetUserExtraArea(cam_awb_handle_t *handle, AWB_EXTRA_LT_S pExtraAttr)
{
    MS_S32 nReturn = 0;
    MS_S32 i;

    handle->bEnableUserArea = pExtraAttr.bEnable;
    for (i = 0; i < 4; i++)
    {
        handle->sUserArea[i].u2WhiteRgain = pExtraAttr.pUserArea[i].u2WhiteRgain;
        handle->sUserArea[i].u2WhiteBgain = pExtraAttr.pUserArea[i].u2WhiteBgain;
        handle->sUserArea[i].u2LvValue = pExtraAttr.pUserArea[i].u2LvValue;
        handle->sUserArea[i].uAreaSize = pExtraAttr.pUserArea[i].uAreaSize;
        handle->sUserArea[i].bExclude = pExtraAttr.pUserArea[i].bExclude;
    }

    memset(handle->AwbLightUserArea, 1, sizeof(handle->AwbLightUserArea));
    memset(handle->AwbLightUserParam, 0, sizeof(handle->AwbLightUserParam));

    for (i = 0; i < 4; i++)
    {
        MS_S32 nX, nY;
        MS_S32 StartX, EndX, StartY, EndY;
        MS_S32 nOffset;
        MS_S32 nStart;
        MS_CAM_BOOL bAreaOk = MS_TRUE;

        if ((pExtraAttr.pUserArea[i].u2WhiteBgain < 256) || (pExtraAttr.pUserArea[i].u2WhiteBgain > 8191) ||
            (pExtraAttr.pUserArea[i].u2WhiteRgain < 256) || (pExtraAttr.pUserArea[i].u2WhiteRgain > 8191) ||
            (pExtraAttr.pUserArea[i].uAreaSize == 0) || (pExtraAttr.pUserArea[i].uAreaSize > handle->u2AreaSizeMax))
            bAreaOk = MS_FALSE;

        if (bAreaOk)
        {
            nX = 102400 / pExtraAttr.pUserArea[i].u2WhiteRgain;
            nY = 102400 / pExtraAttr.pUserArea[i].u2WhiteBgain;
            nStart = pExtraAttr.pUserArea[i].uAreaSize >> 1;
            nOffset = pExtraAttr.pUserArea[i].uAreaSize & 1;

            StartX = CAM_OS_MAX(nX - nStart - nOffset, 0);
            EndX = nX + nStart;
            StartY = CAM_OS_MAX(nY - nStart, 0);
            EndY = nY + nStart + nOffset;

            handle->AwbLightUserArea[i].P0_X = StartX;
            handle->AwbLightUserArea[i].P0_Y = EndY;
            handle->AwbLightUserArea[i].P1_X = StartX;
            handle->AwbLightUserArea[i].P1_Y = StartY;
            handle->AwbLightUserArea[i].P2_X = EndX;
            handle->AwbLightUserArea[i].P2_Y = StartY;
            handle->AwbLightUserArea[i].P3_X = EndX;
            handle->AwbLightUserArea[i].P3_Y = EndY;
            handle->AwbLightUserParam[i].bEnable = MS_TRUE;
            handle->AwbLightUserParam[i].bExclude = pExtraAttr.pUserArea[i].bExclude;
        }
        else
        {
            handle->AwbLightUserArea[i].P0_X = 1;
            handle->AwbLightUserArea[i].P0_Y = 1;
            handle->AwbLightUserArea[i].P1_X = 1;
            handle->AwbLightUserArea[i].P1_Y = 1;
            handle->AwbLightUserArea[i].P2_X = 1;
            handle->AwbLightUserArea[i].P2_Y = 1;
            handle->AwbLightUserArea[i].P3_X = 1;
            handle->AwbLightUserArea[i].P3_Y = 1;
            handle->AwbLightUserParam[i].bEnable = MS_FALSE;
            handle->AwbLightUserParam[i].bExclude = pExtraAttr.pUserArea[i].bExclude;
        }
    }

    return nReturn;
}

static MS_S32 pAWB_LightAreaShift(cam_awb_handle_t *handle, AWB_LIGHT_AREA *pLightArea, MS_S32 nShiftX, MS_S32 nShiftY)
{
    pLightArea->P0_X = pLightArea->P0_X + nShiftX;
    pLightArea->P0_Y = pLightArea->P0_Y + nShiftY;
    pLightArea->P1_X = pLightArea->P1_X + nShiftX;
    pLightArea->P1_Y = pLightArea->P1_Y + nShiftY;
    pLightArea->P2_X = pLightArea->P2_X + nShiftX;
    pLightArea->P2_Y = pLightArea->P2_Y + nShiftY;
    pLightArea->P3_X = pLightArea->P3_X + nShiftX;
    pLightArea->P3_Y = pLightArea->P3_Y + nShiftY;

    if (pLightArea->P0_X < 1)
        pLightArea->P0_X = 1;
    if (pLightArea->P1_X < 1)
        pLightArea->P1_X = 1;
    if (pLightArea->P2_X < 1)
        pLightArea->P2_X = 1;
    if (pLightArea->P3_X < 1)
        pLightArea->P3_X = 1;
    if (pLightArea->P0_Y < 1)
        pLightArea->P0_Y = 1;
    if (pLightArea->P1_Y < 1)
        pLightArea->P1_Y = 1;
    if (pLightArea->P2_Y < 1)
        pLightArea->P2_Y = 1;
    if (pLightArea->P3_Y < 1)
        pLightArea->P3_Y = 1;

    return 0;
}

static MS_S32 pAWB_GetCTCalibParam(cam_awb_handle_t *handle, AWB_CT_CALIB_S *pAwbCalib)
{
    MS_S32 i;
    MS_S32 nReturn = 0;
    MS_S32 nParamNum = 4;
    MS_U16 pStartPx[10];
    MS_U16 pStartPy[10];
    MS_U16 pWidth[10];
    MS_U16 pHeight[10];

    for (i = 0; i < 10; i++)
    {
        pStartPx[i] = handle->AwbLightArea[i].P0_X;
        pStartPy[i] = handle->AwbLightArea[i].P0_Y;
        pWidth[i] = handle->AwbLightArea[i].P3_X - handle->AwbLightArea[i].P0_X;
        pHeight[i] = handle->AwbLightArea[i].P0_Y - handle->AwbLightArea[i].P1_Y;
    }

    for (i = 0; i < 10; i++)
    {
        pAwbCalib->u2CtParams[i * nParamNum] = pStartPx[i];
        pAwbCalib->u2CtParams[i * nParamNum + 1] = pStartPy[i];
        pAwbCalib->u2CtParams[i * nParamNum + 2] = pWidth[i];
        pAwbCalib->u2CtParams[i * nParamNum + 3] = pHeight[i];
    }

    pAwbCalib->u2StartIdx = handle->uLightStart;
    pAwbCalib->u2EndIdx = handle->uLightEnd;

    return nReturn;
}

static MS_S32 pAWB_SetCTCalibParam(cam_awb_handle_t *handle, AWB_CT_CALIB_S *pAwbCalib)
{
    MS_S32 nRgain;
    MS_S32 nBgain;
    MS_S32 i;
    MS_S32 index;
    MS_S32 nReturn = 0;
    MS_S32 nXoffset;
    MS_S32 nYoffset;
    MS_S32 nParamNum = 4;
    MS_CAM_BOOL bDoCalib = MS_FALSE;
    MS_U16 pStartPx[10];
    MS_U16 pStartPy[10];
    MS_U16 pWidth[10];
    MS_U16 pHeight[10];
    AWB_LIGHT_AREA sLightArea[10];

    for (i = 0; i < 10; i++)
    {
        pStartPx[i] = pAwbCalib->u2CtParams[i * nParamNum];
        pStartPy[i] = pAwbCalib->u2CtParams[i * nParamNum + 1];
        pWidth[i] = pAwbCalib->u2CtParams[i * nParamNum + 2];
        pHeight[i] = pAwbCalib->u2CtParams[i * nParamNum + 3];
    }

    for (i = 0; i < 9; i++)
    {
        if (i < 5)
        {
            if (pStartPy[i] <= pStartPy[i + 1])
                nReturn = -1;
        }
        else
        {
            if (pStartPx[i] >= pStartPx[i + 1])
                nReturn = -1;
        }
    }

    for (i = 0; i < 10; i++)
    {
        if (pStartPy[i] < pHeight[i])
            nReturn = -1;
        if ((pWidth[i] == 0) || (pHeight[i] == 0))
            nReturn = -1;
    }

    if ((pAwbCalib->u2StartIdx >= 10) || (pAwbCalib->u2EndIdx >= 10) || (pAwbCalib->u2StartIdx > pAwbCalib->u2EndIdx) || (nReturn != 0))
        return -1;

    for (i = 0; i < 10; i++)
    {
        sLightArea[i].P0_X = pStartPx[i];
        sLightArea[i].P0_Y = pStartPy[i];
        sLightArea[i].P1_X = pStartPx[i];
        sLightArea[i].P1_Y = pStartPy[i] - pHeight[i];
        sLightArea[i].P2_X = pStartPx[i] + pWidth[i];
        sLightArea[i].P2_Y = pStartPy[i] - pHeight[i];
        sLightArea[i].P3_X = pStartPx[i] + pWidth[i];
        sLightArea[i].P3_Y = pStartPy[i];

        if ((sLightArea[i].P0_X != handle->AwbLightArea[i].P0_X) || (sLightArea[i].P0_Y != handle->AwbLightArea[i].P0_Y) ||
            (sLightArea[i].P1_X != handle->AwbLightArea[i].P1_X) || (sLightArea[i].P1_Y != handle->AwbLightArea[i].P1_Y) ||
            (sLightArea[i].P2_X != handle->AwbLightArea[i].P2_X) || (sLightArea[i].P2_Y != handle->AwbLightArea[i].P2_Y) ||
            (sLightArea[i].P3_X != handle->AwbLightArea[i].P3_X) || (sLightArea[i].P3_Y != handle->AwbLightArea[i].P3_Y))
            bDoCalib = MS_TRUE;
    }

    if (bDoCalib)
    {
        memcpy(&handle->sCtCalibAttr, pAwbCalib, sizeof(AWB_CT_CALIB_S));

        nXoffset = sLightArea[4].P0_X - handle->AwbLightArea[4].P0_X;
        nYoffset = sLightArea[4].P0_Y - handle->AwbLightArea[4].P0_Y;
        if ((nXoffset != 0) || (nYoffset != 0))
        {
            for (index = 0; index < 3; index++)
            {
                if ((handle->AwbSpecialArea[index].P0_X > 1) && (handle->AwbSpecialArea[index].P0_Y > 1) && (handle->AwbSpecialArea[index].P1_X > 1) && (handle->AwbSpecialArea[index].P1_Y > 1) &&
                    (handle->AwbSpecialArea[index].P2_X > 1) && (handle->AwbSpecialArea[index].P2_Y > 1) && (handle->AwbSpecialArea[index].P3_X > 1) && (handle->AwbSpecialArea[index].P3_Y > 1))
                    pAWB_LightAreaShift(handle, &handle->AwbSpecialArea[index], nXoffset, nYoffset);
            }
        }

        nXoffset = sLightArea[7].P0_X - handle->AwbLightArea[7].P0_X;
        nYoffset = sLightArea[7].P0_Y - handle->AwbLightArea[7].P0_Y;
        if ((nXoffset != 0) || (nYoffset != 0))
        {
            index = 3;
            if ((handle->AwbSpecialArea[index].P0_X > 1) && (handle->AwbSpecialArea[index].P0_Y > 1) && (handle->AwbSpecialArea[index].P1_X > 1) && (handle->AwbSpecialArea[index].P1_Y > 1) &&
                (handle->AwbSpecialArea[index].P2_X > 1) && (handle->AwbSpecialArea[index].P2_Y > 1) && (handle->AwbSpecialArea[index].P3_X > 1) && (handle->AwbSpecialArea[index].P3_Y > 1))
                pAWB_LightAreaShift(handle, &handle->AwbSpecialArea[index], nXoffset, nYoffset);
        }

        nXoffset = sLightArea[1].P0_X - handle->AwbLightArea[1].P0_X;
        nYoffset = sLightArea[1].P0_Y - handle->AwbLightArea[1].P0_Y;
        if ((nXoffset != 0) || (nYoffset != 0))
        {
            index = 4;
            if ((handle->AwbSpecialArea[index].P0_X > 1) && (handle->AwbSpecialArea[index].P0_Y > 1) && (handle->AwbSpecialArea[index].P1_X > 1) && (handle->AwbSpecialArea[index].P1_Y > 1) &&
                (handle->AwbSpecialArea[index].P2_X > 1) && (handle->AwbSpecialArea[index].P2_Y > 1) && (handle->AwbSpecialArea[index].P3_X > 1) && (handle->AwbSpecialArea[index].P3_Y > 1))
                pAWB_LightAreaShift(handle, &handle->AwbSpecialArea[index], nXoffset, nYoffset);
        }

        for (i = 0; i < 10; i++)
        {
            nBgain = 204800 / (sLightArea[i].P0_Y + sLightArea[i].P1_Y);
            nRgain = 204800 / (sLightArea[i].P0_X + sLightArea[i].P3_X);
            handle->pCtCurve[i].Rgain = nRgain;
            handle->pCtCurve[i].Bgain = nBgain;
        }

        memcpy(handle->AwbLightArea, sLightArea, sizeof(AWB_LIGHT_AREA) * handle->uLightNum);
        handle->pLightArea = handle->AwbLightArea;
        handle->pSpecialArea = handle->AwbSpecialArea;
        handle->pAWB_InitCaliParam(handle, MS_TRUE);
        pAWB_UpdateLightAeraHighPrecision(handle);

        handle->uAreaScale = 0;
        handle->sCalibGlobalAttr.u2RefColorTemp = handle->pCtCurve[3].ColorTemp;
        handle->sCalibGlobalAttr.Rgain = handle->pCtCurve[3].Rgain;
        handle->sCalibGlobalAttr.Bgain = handle->pCtCurve[3].Bgain;
    }

    handle->uLightStart = pAwbCalib->u2StartIdx;
    handle->uLightEnd = pAwbCalib->u2EndIdx;
    handle->bForceUpdate = MS_TRUE;

    return 0;
}

static MS_S32 pAWB_GetCurCTCalibParam(cam_awb_handle_t *handle, AWB_CT_PARAMS_S *pAwbCalib)
{
    MS_S32 i;
    MS_S32 nReturn = 0;
    MS_S32 nParamNum = 4;
    MS_U16 pStartPx[10];
    MS_U16 pStartPy[10];
    MS_U16 pWidth[10];
    MS_U16 pHeight[10];

    for (i = 0; i < 10; i++)
    {
        pStartPx[i] = handle->AwbCaliLightArea[i].P0_X;
        pStartPy[i] = handle->AwbCaliLightArea[i].P0_Y;
        pWidth[i] = handle->AwbCaliLightArea[i].P3_X - handle->AwbCaliLightArea[i].P0_X;
        pHeight[i] = handle->AwbCaliLightArea[i].P0_Y - handle->AwbCaliLightArea[i].P1_Y;
    }

    for (i = 0; i < 10; i++)
    {
        pAwbCalib->u2CtParams[i * nParamNum] = pStartPx[i];
        pAwbCalib->u2CtParams[i * nParamNum + 1] = pStartPy[i];
        pAwbCalib->u2CtParams[i * nParamNum + 2] = pWidth[i];
        pAwbCalib->u2CtParams[i * nParamNum + 3] = pHeight[i];
    }

    return nReturn;
}

static MS_S32 pAWB_GetUnitCalibGain(cam_awb_handle_t *handle, MS_U16 *Rgain, MS_U16 *Bgain)
{
    MS_U64 SumR = 0;
    MS_U64 SumG = 0;
    MS_U64 SumB = 0;
    MS_U32 i;
    MS_U32 SumRGain;
    MS_U32 SumBGain;
    MS_U64 RGainRemainder = 0;
    MS_U64 BGainRemainder = 0;

    for (i = 0; i < 128 * 90; i++)
    {
        if ((handle->AwbInputParameter->pAwbStatis->Avgs[i].uAvgR < handle->u2LumMax) && (handle->AwbInputParameter->pAwbStatis->Avgs[i].uAvgR > handle->u2LumMin) &&
            (handle->AwbInputParameter->pAwbStatis->Avgs[i].uAvgG < handle->u2LumMax) && (handle->AwbInputParameter->pAwbStatis->Avgs[i].uAvgG > handle->u2LumMin) &&
            (handle->AwbInputParameter->pAwbStatis->Avgs[i].uAvgB < handle->u2LumMax) && (handle->AwbInputParameter->pAwbStatis->Avgs[i].uAvgB > handle->u2LumMin))
        {
            SumR += handle->AwbInputParameter->pAwbStatis->Avgs[i].uAvgR;
            SumG += handle->AwbInputParameter->pAwbStatis->Avgs[i].uAvgG;
            SumB += handle->AwbInputParameter->pAwbStatis->Avgs[i].uAvgB;
        }
    }

    SumG = CAM_OS_MAX(SumG, 1);
    SumRGain = CamOsMathDivU64(SumG << 10, CAM_OS_MAX(SumR, 1), &RGainRemainder);
    SumBGain = CamOsMathDivU64(SumG << 10, CAM_OS_MAX(SumB, 1), &BGainRemainder);

    *Rgain = SumRGain;
    *Bgain = SumBGain;

    return 0;
}

static MS_S32 pAWB_VerifyUnitCalibration(cam_awb_handle_t *handle, AWB_UNIT_CALIB_ATTR_S *sCalibData)
{
    MS_S32 nReturn = 0;

    if (sCalibData->u4CaliNum == 2)
    {
        if (sCalibData->sGolden.u2HighRg < sCalibData->sGolden.u2LowRg || sCalibData->sGolden.u2LowBg < sCalibData->sGolden.u2HighBg
            || sCalibData->sModule.u2HighRg < sCalibData->sModule.u2LowRg || sCalibData->sModule.u2LowBg < sCalibData->sModule.u2HighBg)
        {
            nReturn = -1;
        }
    }
    return nReturn;
}

static MS_S32 pAWB_DoUnitCalibration(cam_awb_handle_t *handle, AWB_UNIT_CALIB_STATE nCalibState, AWB_UNIT_CALIB_ATTR_S *sCalibData)
{
    MS_S32 nReturn = 0;
    MS_U16 nCalibRgain, nCalibBgain;

    switch (nCalibState)
    {
        case AWB_UNIT_CALIB_GOLDEN_H:
            pAWB_GetUnitCalibGain(handle, &nCalibRgain, &nCalibBgain);
            handle->asCaliGain[0].Rgain = nCalibRgain;
            handle->asCaliGain[0].Bgain = nCalibBgain;
            sCalibData->sGolden.u2HighRg = nCalibRgain;
            sCalibData->sGolden.u2HighBg = nCalibBgain;
            break;
        case AWB_UNIT_CALIB_GOLDEN_L:
            pAWB_GetUnitCalibGain(handle, &nCalibRgain, &nCalibBgain);
            handle->asCaliGain[2].Rgain = nCalibRgain;
            handle->asCaliGain[2].Bgain = nCalibBgain;
            sCalibData->sGolden.u2LowRg = nCalibRgain;
            sCalibData->sGolden.u2LowBg = nCalibBgain;
            break;
        case AWB_UNIT_CALIB_H:
            pAWB_GetUnitCalibGain(handle, &nCalibRgain, &nCalibBgain);
            handle->asCaliGain[1].Rgain = nCalibRgain;
            handle->asCaliGain[1].Bgain = nCalibBgain;
            sCalibData->sModule.u2HighRg = nCalibRgain;
            sCalibData->sModule.u2HighBg = nCalibBgain;
            break;
        case AWB_UNIT_CALIB_L:
            pAWB_GetUnitCalibGain(handle, &nCalibRgain, &nCalibBgain);
            handle->asCaliGain[3].Rgain = nCalibRgain;
            handle->asCaliGain[3].Bgain = nCalibBgain;
            sCalibData->sModule.u2LowRg = nCalibRgain;
            sCalibData->sModule.u2LowBg = nCalibBgain;
            break;
        case AWB_UNIT_CALIB_VERIFY:
            nReturn = handle->pAWB_VerifyUnitCalibration(handle, sCalibData);
            break;
        default:
            nReturn = -1;
            break;
    }

    return nReturn;
}

static MS_S32 pAWB_ApplyUnitCalibration(cam_awb_handle_t *handle, AWB_UNIT_CALIB_ATTR_S *sCalibData)
{
    switch (sCalibData->u4CaliNum)
    {
        case 2:
            if ((sCalibData->sGolden.u2HighRg < sCalibData->sGolden.u2LowRg) || (sCalibData->sGolden.u2HighBg > sCalibData->sGolden.u2LowBg) ||
                (sCalibData->sModule.u2HighRg < sCalibData->sModule.u2LowRg) || (sCalibData->sModule.u2HighBg > sCalibData->sModule.u2LowBg))
                goto error;

            handle->asCaliGain[0].Rgain = sCalibData->sGolden.u2HighRg;
            handle->asCaliGain[0].Bgain = sCalibData->sGolden.u2HighBg;
            handle->asCaliGain[1].Rgain = sCalibData->sModule.u2HighRg;
            handle->asCaliGain[1].Bgain = sCalibData->sModule.u2HighBg;
            handle->asCaliGain[2].Rgain = sCalibData->sGolden.u2LowRg;
            handle->asCaliGain[2].Bgain = sCalibData->sGolden.u2LowBg;
            handle->asCaliGain[3].Rgain = sCalibData->sModule.u2LowRg;
            handle->asCaliGain[3].Bgain = sCalibData->sModule.u2LowBg;
            break;
        case 1:
        default:
            handle->asCaliGain[0].Rgain = sCalibData->sGolden.u2HighRg;
            handle->asCaliGain[0].Bgain = sCalibData->sGolden.u2HighBg;
            handle->asCaliGain[1].Rgain = sCalibData->sModule.u2HighRg;
            handle->asCaliGain[1].Bgain = sCalibData->sModule.u2HighBg;
            handle->asCaliGain[2].Rgain = 1024;
            handle->asCaliGain[2].Bgain = 1024;
            handle->asCaliGain[3].Rgain = 1024;
            handle->asCaliGain[3].Bgain = 1024;
            break;
    }

    handle->u2CaliLightNum = sCalibData->u4CaliNum;
    {
        MS_S32 nReturn;

        nReturn = handle->pAWB_InitCaliParam(handle, MS_TRUE);
        if (nReturn != -1)
            return nReturn;
    }

error:
    CamOsPrintf("[%s] - Error : %hu,%hu,%hu,%hu,%hu,%hu,%hu,%hu,%hu\n", __FUNCTION__, handle->u2CaliLightNum,
                sCalibData->sGolden.u2HighRg, sCalibData->sGolden.u2HighBg, sCalibData->sGolden.u2LowRg, sCalibData->sGolden.u2LowBg,
                sCalibData->sModule.u2HighRg, sCalibData->sModule.u2HighBg, sCalibData->sModule.u2LowRg, sCalibData->sModule.u2LowBg);

    return -1;
}

static MS_S32 pAWB_GetCtLimit(cam_awb_handle_t *handle, AWB_CT_LIMIT_ATTR_S *sCtLimit)
{
    memcpy(sCtLimit, &handle->sCtLimitAttr, sizeof(AWB_CT_LIMIT_ATTR_S));

    return 0;
}

static MS_S32 pAWB_SetCtLimit(cam_awb_handle_t *handle, AWB_CT_LIMIT_ATTR_S sCtLimit)
{
    sCtLimit.u2MaxRgain = CAM_OS_MAX(CAM_OS_MIN(sCtLimit.u2MaxRgain, 8191), 256);
    sCtLimit.u2MinRgain = CAM_OS_MAX(CAM_OS_MIN(sCtLimit.u2MinRgain, 8191), 256);
    sCtLimit.u2MaxBgain = CAM_OS_MAX(CAM_OS_MIN(sCtLimit.u2MaxBgain, 8191), 256);
    sCtLimit.u2MinBgain = CAM_OS_MAX(CAM_OS_MIN(sCtLimit.u2MinBgain, 8191), 256);

    if ((sCtLimit.u2MaxRgain < sCtLimit.u2MinRgain) || (sCtLimit.u2MaxBgain < sCtLimit.u2MinBgain))
    {
        CamOsPrintf("[%s] Set Ct Limit Error: MaxRG=%hu,MinRG=%hu,MaxBG=%hu,MinBG=%hu\n", __FUNCTION__, sCtLimit.u2MaxRgain, sCtLimit.u2MinRgain, sCtLimit.u2MaxBgain, sCtLimit.u2MinBgain);
        return -1;
    }

    memcpy(&handle->sCtLimitAttr, &sCtLimit, sizeof(AWB_CT_LIMIT_ATTR_S));

    return 0;
}

static MS_S32 pAWB_GetCtWeight(cam_awb_handle_t *handle, MS_U16 u2ColorTemp, MS_U8 uLvValue, MS_U8 *uWeight)
{
    MS_S32 ct_index;

    ct_index = pAWB_GetColorTempIndex(handle, u2ColorTemp);
    /* below the lowest light the index is one past the table */
    ct_index = CAM_OS_MIN(ct_index, 9);
    if (uLvValue >= 18)
    {
        CamOsPrintf("[%s] Get Light Weight Error: CT=%hu,LV=%d\n", __FUNCTION__, u2ColorTemp, uLvValue);
        return -1;
    }
    *uWeight = handle->AwbLvWeight[ct_index][uLvValue];

    return 0;
}

static MS_S32 pAWB_SetCtWeight(cam_awb_handle_t *handle, MS_U16 u2ColorTemp, MS_U8 uLvValue, MS_U8 uWeight)
{
    MS_S32 ct_index;

    ct_index = pAWB_GetColorTempIndex(handle, u2ColorTemp);
    /* below the lowest light the index is one past the table */
    ct_index = CAM_OS_MIN(ct_index, 9);
    if (uLvValue >= 18)
    {
        CamOsPrintf("[%s] Set Light Weight Error: CT=%hu,LV=%d,Weight=%d\n", __FUNCTION__, u2ColorTemp, uLvValue, uWeight);
        return -1;
    }
    handle->AwbLvWeight[ct_index][uLvValue] = uWeight;

    return 0;
}

static MS_S32 pAWB_GetLvColorTempWeight(cam_awb_handle_t *handle, MS_U16 uLvIndex, MS_U16 *pWeight)
{
    MS_S32 i;

    if (uLvIndex >= 18 || pWeight == NULL)
    {
        CamOsPrintf("[%s] Get Light Weight Error: LV=%hu,WtAddr=0x%08x\n", __FUNCTION__, uLvIndex, pWeight);
        return -1;
    }

    for (i = 0; i < 10; i++)
        pWeight[i] = handle->AwbLvWeight[i][uLvIndex];

    return 0;
}

static MS_S32 pAWB_SetLvColorTempWeight(cam_awb_handle_t *handle, MS_U16 uLvIndex, MS_U16 *pWeight)
{
    MS_S32 i;

    if (uLvIndex >= 18 || pWeight == NULL)
    {
        CamOsPrintf("[%s] Set Light Weight Error: LV=%hu,WtAddr=0x%08x\n", __FUNCTION__, uLvIndex, pWeight);
        return -1;
    }

    for (i = 0; i < 10; i++)
        handle->AwbLvWeight[i][uLvIndex] = pWeight[i];

    return 0;
}

static MS_S32 pAWB_GetPreferRRatio(cam_awb_handle_t *handle, MS_U16 uLvIndex, MS_U16 *pRatio)
{
    MS_S32 i;

    if (uLvIndex >= 18 || pRatio == NULL)
    {
        CamOsPrintf("[%s] Get Prefer R Ratio Error: LV=%hu,WtAddr=0x%08x\n", __FUNCTION__, uLvIndex, pRatio);
        return -1;
    }

    for (i = 0; i < 10; i++)
        pRatio[i] = handle->AwbPreferenceRGain[i][uLvIndex];

    return 0;
}

static MS_S32 pAWB_SetPreferRRatio(cam_awb_handle_t *handle, MS_U16 uLvIndex, MS_U16 *pRatio)
{
    MS_S32 i;

    if (uLvIndex >= 18 || pRatio == NULL)
    {
        CamOsPrintf("[%s] Set Prefer R Ratio Error: LV=%hu,WtAddr=0x%08x\n", __FUNCTION__, uLvIndex, pRatio);
        return -1;
    }

    for (i = 0; i < 10; i++)
        handle->AwbPreferenceRGain[i][uLvIndex] = pRatio[i];

    return 0;
}

static MS_S32 pAWB_GetPreferBRatio(cam_awb_handle_t *handle, MS_U16 uLvIndex, MS_U16 *pRatio)
{
    MS_S32 i;

    if (uLvIndex >= 18 || pRatio == NULL)
    {
        CamOsPrintf("[%s] Get Prefer R Ratio Error: LV=%hu,WtAddr=0x%08x\n", __FUNCTION__, uLvIndex, pRatio);
        return -1;
    }

    for (i = 0; i < 10; i++)
        pRatio[i] = handle->AwbPreferenceBGain[i][uLvIndex];

    return 0;
}

static MS_S32 pAWB_SetPreferBRatio(cam_awb_handle_t *handle, MS_U16 uLvIndex, MS_U16 *pRatio)
{
    MS_S32 i;

    if (uLvIndex >= 18 || pRatio == NULL)
    {
        CamOsPrintf("[%s] Set Prefer R Ratio Error: LV=%hu,WtAddr=0x%08x\n", __FUNCTION__, uLvIndex, pRatio);
        return -1;
    }

    for (i = 0; i < 10; i++)
        handle->AwbPreferenceBGain[i][uLvIndex] = pRatio[i];

    return 0;
}

static MS_S32 pAWB_GetWpWeight(cam_awb_handle_t *handle, MS_U16 *pWeight)
{
    MS_S32 i;

    if (pWeight == NULL)
        return -1;

    for (i = 0; i < 10; i++)
        pWeight[i] = handle->AwbWpWeight[i];

    return 0;
}

static MS_S32 pAWB_SetWpWeight(cam_awb_handle_t *handle, MS_U16 *pWeight)
{
    MS_S32 i;

    if (pWeight == NULL)
        return -1;

    for (i = 0; i < 10; i++)
        handle->AwbWpWeight[i] = pWeight[i];

    return 0;
}

static MS_S32 pAWB_GetWeightWin(cam_awb_handle_t *handle, MS_U32 *pWeight)
{
    if (pWeight != NULL)
    {
        memcpy(pWeight, handle->AwbWeightWin, sizeof(handle->AwbWeightWin));
        return 0;
    }

    return -1;
}

static MS_S32 pAWB_SetWeightWin(cam_awb_handle_t *handle, MS_U32 *pWeight)
{
    if (pWeight != NULL)
    {
        memcpy(handle->AwbWeightWin, pWeight, sizeof(handle->AwbWeightWin));
        pAWB_UpdateRegionWeightBase(handle);
        return 0;
    }

    return -1;
}

static MS_S32 pAWB_GetWBIspGain(cam_awb_handle_t *handle, AWB_ISP_GAIN *IspGain)
{
    IspGain->Rgain = handle->sCurIspGain.Rgain;
    IspGain->Grgain = handle->sCurIspGain.Grgain;
    IspGain->Gbgain = handle->sCurIspGain.Gbgain;
    IspGain->Bgain = handle->sCurIspGain.Bgain;

    return 0;
}

static MS_S32 pAWB_GetColorTemp(cam_awb_handle_t *handle, MS_U16 *ColorTemp)
{
    *ColorTemp = handle->u2ColorTemp;

    return 0;
}

static MS_S32 pAWB_SetBlockValidSize(cam_awb_handle_t *handle)
{
    if (handle->u4LvValue > handle->u2LowLuxThd)
    {
        if (handle->AwbInputParameter->tBlock.u2BlkVaild_x != handle->u2StatisBlkValidX || handle->AwbInputParameter->tBlock.u2BlkVaild_y != handle->u2StatisBlkValidY)
        {
            handle->u2StatisBlkValidX = handle->AwbInputParameter->tBlock.u2BlkVaild_x;
            handle->u2StatisBlkValidY = handle->AwbInputParameter->tBlock.u2BlkVaild_y;
        }
    }
    else
    {
        if (handle->AwbInputParameter->tBlock.u2BlkValidLowLux_x != handle->u2StatisBlkValidX || handle->AwbInputParameter->tBlock.u2BlkValidLowLux_y != handle->u2StatisBlkValidY)
        {
            handle->u2StatisBlkValidX = handle->AwbInputParameter->tBlock.u2BlkValidLowLux_x;
            handle->u2StatisBlkValidY = handle->AwbInputParameter->tBlock.u2BlkValidLowLux_y;
        }
    }

    handle->AwbOutputParameter->nSize = handle->AwbInputParameter->nSize;
    handle->AwbOutputParameter->tCrop = handle->AwbInputParameter->tCrop;
    handle->AwbOutputParameter->tBlock.u2BlkNum_x = handle->AwbInputParameter->tBlock.u2BlkNum_x;
    handle->AwbOutputParameter->tBlock.u2BlkNum_y = handle->AwbInputParameter->tBlock.u2BlkNum_y;
    handle->AwbOutputParameter->tBlock.u2BlkVaild_x = handle->u2StatisBlkValidX;
    handle->AwbOutputParameter->tBlock.u2BlkVaild_y = handle->u2StatisBlkValidY;
    handle->AwbOutputParameter->tBlock.u2BlkValidLowLux_x = handle->AwbInputParameter->tBlock.u2BlkValidLowLux_x;
    handle->AwbOutputParameter->tBlock.u2BlkValidLowLux_y = handle->AwbInputParameter->tBlock.u2BlkValidLowLux_y;
    handle->AwbOutputParameter->tBlock.AccEnhanceRatio = clamp_t(MS_U8, 300 / ((handle->AwbInputParameter->CurYx10 < 1) ? 1 : handle->AwbInputParameter->CurYx10), 1, 20);
    return 0;
}

static void pAWB_ShowApiParameters(cam_awb_handle_t *handle)
{
    handle->uDbgApi = 0;
}

MS_S32 DoAwb(AwbHandle _handle, AwbInput_t *input_param, AwbOutput_t *output_param)
{
    MS_CAM_BOOL bAwbEnable;
    cam_awb_handle_t *awbhandle = (cam_awb_handle_t *)_handle;

    awbhandle->AwbInputParameter = input_param;
    awbhandle->AwbOutputParameter = output_param;
    bAwbEnable = awbhandle->AwbInputParameter->tAWBDebug->AWB_DEBUG_AWB_ENABLE;

    if (awbhandle->bDoInitFrameCnt == MS_TRUE)
    {
        awbhandle->u4InitFrameCnt = awbhandle->AwbInputParameter->nFrameCount;
        awbhandle->bDoInitFrameCnt = MS_FALSE;
    }
    awbhandle->u4SyncFrameCnt = awbhandle->AwbInputParameter->nFrameCount;
    awbhandle->u4LvValue = clamp((awbhandle->AwbInputParameter->nBV * 10 + 8192) / 16384 + 50, 0, 200);
    awbhandle->uDbgLevel = awbhandle->AwbInputParameter->tAWBDebug->AWB_DEBUG_LEVEL;

    pAWB_SetBlockValidSize(awbhandle);

    if (awbhandle->bCheckIROff)
    {
        pAWB_CheckIRoff(awbhandle);
        awbhandle->pAWB_GetDebugLevel(awbhandle);
    }

    switch (awbhandle->eAwbState)
    {
    case AWB_SM_START:
        pAWB_InitGain(awbhandle);
        awbhandle->eAwbState = AWB_SM_CAL;
        break;
    case AWB_SM_CAL:
        if (bAwbEnable == MS_TRUE)
        {
            pAWB_GetStatisticsExt(awbhandle);
            pAWB_CheckSpecialCaseRatio(awbhandle);
            pAWB_Process(awbhandle);
        }
        if (awbhandle->uDbgApi == 2 && awbhandle->u4SyncFrameCnt % 100 < 4)
            CamOsPrintf("[AWB_Manual] Auto Mode Go\n");
        break;
    case AWB_SM_MANUAL:
        pAWB_ManualGain(awbhandle);
        awbhandle->eAwbState = AWB_SM_PAUSE;
        break;
    case AWB_SM_CTMANUAL:
        pAWB_CTManualGain(awbhandle);
        awbhandle->eAwbState = AWB_SM_PAUSE;
        break;
    case AWB_SM_RESUME:
        awbhandle->eAwbState = AWB_SM_CAL;
        break;
    default:
        break;
    }

    pAWB_ShowApiParameters(awbhandle);

    return 0;
}

static MS_S32 pAWB_SetControlMode(cam_awb_handle_t *handle, MS_U16 mode)
{
    if (mode >= AWB_CONTROL_NUM)
    {
        CamOsPrintf("[%s] No support mode!!\n", __FUNCTION__);
        return -1;
    }

    if (mode == AWB_CONTROL_OFF)
    {
        handle->pAWB_Disable(handle);
    }
    else if (mode == AWB_CONTROL_AUTO)
    {
        if (handle->eAwbCtrlMode == AWB_CONTROL_OFF)
            handle->pAWB_Enable(handle);
        else
            handle->pAWB_SetMode(handle, AWB_MODE_AUTO);
    }
    else if (mode == AWB_CONTROL_MANUAL)
    {
        handle->pAWB_SetMode(handle, AWB_MODE_MANUAL);
    }
    else
    {
        handle->pAWB_SetScene(handle, mode - 1);
        handle->pAWB_SetMode(handle, AWB_MODE_MANUAL);
    }

    handle->eAwbCtrlMode = mode;

    return 0;
}

static MS_S32 pAWB_GetControlMode(cam_awb_handle_t *handle, MS_U16 *mode)
{
    *mode = handle->eAwbCtrlMode;

    return 0;
}

static MS_S32 pAWB_GetCTStatistics(cam_awb_handle_t *handle, MS_U16 *u2Width, MS_U16 *u2Height, MS_U16 *pStatisX, MS_U16 *pStatisY)
{
    MS_S32 x;
    MS_S32 y;
    MS_S32 index;
    MS_S32 ssidx;
    MS_S32 nSuccess;
    MS_U32 rg_ratio;
    MS_U32 bg_ratio;

    if (pStatisX == NULL || pStatisY == NULL || handle->AwbInputParameter->pAwbStatis == NULL)
        return -1;

    *u2Width = CAM_OS_MIN(128 / handle->u2SubSampleX, 64);
    *u2Height = 90 / handle->u2SubSampleY;

    index = 0;
    for (y = 0; y < *u2Height; y++)
    {
        ssidx = y * 128;
        for (x = 0; x < *u2Width; x++)
        {
            nSuccess = 0;
            if (handle->AwbInputParameter->pAwbStatis->Avgs[ssidx].uAvgR < handle->u2LumMax && handle->AwbInputParameter->pAwbStatis->Avgs[ssidx].uAvgR > handle->u2LumMin
                && handle->AwbInputParameter->pAwbStatis->Avgs[ssidx].uAvgG < handle->u2LumMax && handle->AwbInputParameter->pAwbStatis->Avgs[ssidx].uAvgG > handle->u2LumMin
                && handle->AwbInputParameter->pAwbStatis->Avgs[ssidx].uAvgB < handle->u2LumMax && handle->AwbInputParameter->pAwbStatis->Avgs[ssidx].uAvgB > handle->u2LumMin)
            {
                if (handle->AwbInputParameter->pAwbStatis->Avgs[ssidx].uAvgG != 0)
                {
                    rg_ratio = (DivGTbl[handle->AwbInputParameter->pAwbStatis->Avgs[ssidx].uAvgG] * handle->AwbInputParameter->pAwbStatis->Avgs[ssidx].uAvgR) >> 8;
                    bg_ratio = (DivGTbl[handle->AwbInputParameter->pAwbStatis->Avgs[ssidx].uAvgG] * handle->AwbInputParameter->pAwbStatis->Avgs[ssidx].uAvgB) >> 8;
                    pStatisX[index] = rg_ratio;
                    pStatisY[index] = bg_ratio;
                    nSuccess = 1;
                }
            }
            if (nSuccess == 0)
            {
                pStatisX[index] = 0;
                pStatisY[index] = 0;
            }
            index++;
            ssidx += handle->u2SubSampleX;
        }
    }

    return 0;
}

static MS_S32 pAWB_SetCalibrationData(cam_awb_handle_t *handle, MS_U32 *pData, MS_U16 data_length)
{
    return 0;
}

static MS_S32 pAWB_GetDebugInfo(cam_awb_handle_t *handle, void *pDbgInfo)
{
    return 0;
}

static MS_S32 pAWB_SetDebugInfoByItem(cam_awb_handle_t *handle, void *pDbgBuf, MS_U32 u4Item)
{
    return 0;
}

static MS_S32 pAWB_GetDebugInfoByItem(cam_awb_handle_t *handle, void *pDbgBuf, MS_U32 u4Item)
{
    return 0;
}

static MS_S32 pAWB_GetParamFromCfg(cam_awb_handle_t *handle)
{
    MS_S32 i, j;
    MS_U16 calibArray[9];
    MS_U16 pColorTemp[10];

    /* no settings file: the defaults stay */
    if (handle->isp_dbg_buf_handle == NULL)
        return -1;

    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AWB_CALI_PREGAIN, calibArray);
    j = 0;
    handle->u2CaliLightNum = calibArray[j++];
    for (i = 0; i < 4; i++)
    {
        handle->asCaliGain[i].Rgain = calibArray[j++];
        handle->asCaliGain[i].Bgain = calibArray[j++];
    }

    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AWB_LIGHT_EXTRA, handle->pSpecialArea);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AWB_LIGHT_CT, handle->AwbLightArea);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AWB_COLOR_TEMP, pColorTemp);
    for (i = 0; i < 10; i++)
    {
        handle->pCtCurve[i].ColorTemp = pColorTemp[i];
        handle->pCtCurve[i].Rgain = 204800 / (handle->AwbLightArea[i].P0_X + handle->AwbLightArea[i].P3_X);
        handle->pCtCurve[i].Bgain = 204800 / (handle->AwbLightArea[i].P0_Y + handle->AwbLightArea[i].P1_Y);
    }
    pAWB_UpdateLightAeraHighPrecision(handle);

    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AWB_LIGHT_START, &handle->uLightStart);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AWB_LIGHT_END, &handle->uLightEnd);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AWB_LIGHT_WEIGHT, handle->AwbLvWeight);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AWB_DEFAULT_RATIO, handle->AwbDefaultGainPercent);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AWB_PERFER_R_RATIO, handle->AwbPreferenceRGain);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AWB_PERFER_B_RATIO, handle->AwbPreferenceBGain);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AWB_PRESET_GAIN, handle->AwbLightGain);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AWB_PURECOLOR_CFG, handle->AwbPureColorCfg);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AWB_LUM_MAX, &handle->u2LumMax);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AWB_LUM_MIN, &handle->u2LumMin);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AWB_COUNT_THD, &handle->u2CountThd);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AWB_SPEED, &handle->uSpeed);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AWB_CONV_THD, &handle->u2CnvgThd);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AWB_CONV_OUT_THD, &handle->u2CnvgOutThd);
    if (handle->u2CnvgOutThd < handle->u2CnvgThd)
        handle->u2CnvgOutThd = handle->u2CnvgThd + 32;
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AWB_AREA_USER_MAX, &handle->u2AreaSizeMax);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AWB_AREA_SCALE_MAX, &handle->uAreaScaleMax);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AWB_MIX_THIRD_THD, &handle->uMixThirdThd);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AWB_LOW_LUX_THD, &handle->u2LowLuxThd);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AWB_LOW_LUX_BLK_X, &handle->u2StatisBlkValidLowLuxX);
    if (handle->u2StatisBlkValidLowLuxX < 4)
        handle->u2StatisBlkValidLowLuxX = 10;
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AWB_LOW_LUX_BLK_Y, &handle->u2StatisBlkValidLowLuxY);
    if (handle->u2StatisBlkValidLowLuxY < 4)
        handle->u2StatisBlkValidLowLuxY = 8;

    memcpy(handle->AwbCaliLightArea, handle->AwbLightArea, sizeof(AWB_LIGHT_AREA) * handle->uLightNum);
    memcpy(handle->AwbCaliSpecialArea, handle->AwbSpecialArea, sizeof(handle->AwbCaliSpecialArea));
    memcpy(handle->AwbCaliLightGain, handle->AwbLightGain, sizeof(handle->AwbCaliLightGain));
    handle->bForceUpdate = MS_TRUE;

    return 0;
}

static MS_S32 pAWB_SetParamToCfg(cam_awb_handle_t *handle)
{
    MS_S32 idx = 0;
    MS_S32 i;
    MS_U16 calibArray[9];

    cfg_setcfgbyenum(handle->isp_dbg_buf_handle, DBG_AWB_STATISTICS_W, &handle->u2StatisW);
    cfg_setcfgbyenum(handle->isp_dbg_buf_handle, DBG_AWB_STATISTICS_H, &handle->u2StatisH);

    calibArray[idx++] = handle->u2CaliLightNum;
    for (i = 0; i < 4; i++)
    {
        calibArray[idx++] = handle->asCaliGain[i].Rgain;
        calibArray[idx++] = handle->asCaliGain[i].Bgain;
    }
    cfg_setcfgbyenum(handle->isp_dbg_buf_handle, DBG_AWB_CALI_PREGAIN, calibArray);

    cfg_setcfgbyenum(handle->isp_dbg_buf_handle, DBG_AWB_LIGHT_START, &handle->uLightStart);
    cfg_setcfgbyenum(handle->isp_dbg_buf_handle, DBG_AWB_LIGHT_END, &handle->uLightEnd);
    cfg_setcfgbyenum(handle->isp_dbg_buf_handle, DBG_AWB_LIGHT_CT, handle->pLightArea);
    cfg_setcfgbyenum(handle->isp_dbg_buf_handle, DBG_AWB_LIGHT_EXTRA, handle->pSpecialArea);
    cfg_setcfgbyenum(handle->isp_dbg_buf_handle, DBG_AWB_COUNT_THD, &handle->u2CountThd);
    cfg_setcfgbyenum(handle->isp_dbg_buf_handle, DBG_AWB_SPEED, &handle->uSpeed);
    cfg_setcfgbyenum(handle->isp_dbg_buf_handle, DBG_AWB_CONV_THD, &handle->u2CnvgThd);
    cfg_setcfgbyenum(handle->isp_dbg_buf_handle, DBG_AWB_CONV_OUT_THD, &handle->u2CnvgOutThd);
    cfg_setcfgbyenum(handle->isp_dbg_buf_handle, DBG_AWB_LOW_LUX_THD, &handle->u2LowLuxThd);
    cfg_setcfgbyenum(handle->isp_dbg_buf_handle, DBG_AWB_LOW_LUX_BLK_X, &handle->u2StatisBlkValidLowLuxX);
    cfg_setcfgbyenum(handle->isp_dbg_buf_handle, DBG_AWB_LOW_LUX_BLK_Y, &handle->u2StatisBlkValidLowLuxY);
    cfg_setcfgbyenum(handle->isp_dbg_buf_handle, DBG_AWB_IMAGE_GAIN, &handle->sCurIspGain);
    cfg_setcfgbyenum(handle->isp_dbg_buf_handle, DBG_AWB_GAIN, handle->asLightGain);
    cfg_setcfgbyenum(handle->isp_dbg_buf_handle, DBG_AWB_FIRST_LIGHT, &handle->uLightFirst);
    cfg_setcfgbyenum(handle->isp_dbg_buf_handle, DBG_AWB_SECOND_LIGHT, &handle->uLightSecond);
    cfg_setcfgbyenum(handle->isp_dbg_buf_handle, DBG_AWB_PRE_FIRST_LIGHT, &handle->uPreLightFirst);
    cfg_setcfgbyenum(handle->isp_dbg_buf_handle, DBG_AWB_PRE_SECOND_LIGHT, &handle->uPreLightSecond);
    cfg_setcfgbyenum(handle->isp_dbg_buf_handle, DBG_AWB_LVVALUE, &handle->u4LvValue);

    return 0;
}

static void pAWB_GetDebugLevel(cam_awb_handle_t *handle)
{
    handle->uDbgLevel = handle->AwbInputParameter->tAWBDebug->AWB_DEBUG_LEVEL;
}

MS_S32 AwbRelease(AwbHandle Handle)
{
    cam_awb_handle_t *awb_handle = (cam_awb_handle_t *)Handle;

    if (awb_handle != NULL)
        CamOsMemRelease(awb_handle);
    return 0;
}

static void pAWB_SetDebugParam(cam_awb_handle_t *handle)
{
    pAWB_GetDebugLevel(handle);
}

void pAWB_InitFuncPtr(cam_awb_handle_t *handle)
{
    handle->pAWB_SetMode = pAWB_SetMode;
    handle->pAWB_GetAwbAlgMode = pAWB_GetAwbAlgMode;
    handle->pAWB_SetAwbAlgMode = pAWB_SetAwbAlgMode;
    handle->pAWB_SetScene = pAWB_SetScene;
    handle->pAWB_SetControlMode = pAWB_SetControlMode;
    handle->pAWB_GetControlMode = pAWB_GetControlMode;
    handle->pAWB_SetFastMode = pAWB_SetFastMode;
    handle->pAWB_SetApiState = pAWB_SetApiState;
    handle->pAWB_GetApiState = pAWB_GetApiState;
    handle->pAWB_SetApiMode = pAWB_SetApiMode;
    handle->pAWB_GetApiMode = pAWB_GetApiMode;
    handle->pAWB_SetConvergeSpeed = pAWB_SetConvergeSpeed;
    handle->pAWB_GetConvergeSpeed = pAWB_GetConvergeSpeed;
    handle->pAWB_SetCheckingIROff = pAWB_SetCheckingIROff;
    handle->pAWB_isConverged = pAWB_isConverged;
    handle->pAWB_IsStable = pAWB_IsStable;
    handle->pAWB_Pause = pAWB_Pause;
    handle->pAWB_Resume = pAWB_Resume;
    handle->pAWB_Enable = pAWB_Enable;
    handle->pAWB_Disable = pAWB_Disable;
    handle->pAWB_GetSMState = pAWB_GetSMState;
    handle->pAWB_SetGain = pAWB_SetGain;
    handle->pAWB_GetGain = pAWB_GetGain;
    handle->pAWB_InitCaliParam = pAWB_InitCaliParam;
    handle->pAWB_Process = pAWB_Process;
    handle->pAWB_GetLockStatus = pAWB_GetLockStatus;
    handle->pAWB_CalcSumGain = pAWB_CalcSumGain;
    handle->pAWB_GetLockSupport = pAWB_GetLockSupport;
    handle->pAWB_SetCalibrationData = pAWB_SetCalibrationData;
    handle->pAWB_GetConvergeThd = pAWB_GetConvergeThd;
    handle->pAWB_SetConvergeThd = pAWB_SetConvergeThd;
    handle->pAWB_SetAllGain = pAWB_SetAllGain;
    handle->pAWB_GetCTMwb = pAWB_GetCTMwb;
    handle->pAWB_SetCTMwb = pAWB_SetCTMwb;
    handle->pAWB_GetAwbAttr = pAWB_GetAwbAttr;
    handle->pAWB_SetAwbAttr = pAWB_SetAwbAttr;
    handle->pAWB_GetMwbAttr = pAWB_GetMwbAttr;
    handle->pAWB_SetMwbAttr = pAWB_SetMwbAttr;
    handle->pAWB_GetColorTemp = pAWB_GetColorTemp;
    handle->pAWB_GetWBIspGain = pAWB_GetWBIspGain;
    handle->pAWB_GetGainStrength = pAWB_GetGainStrength;
    handle->pAWB_SetGainStrength = pAWB_SetGainStrength;
    handle->pAWB_GetUserExtraArea = pAWB_GetUserExtraArea;
    handle->pAWB_SetUserExtraArea = pAWB_SetUserExtraArea;
    handle->pAWB_GetAwbAdvMode = pAWB_GetAwbAdvMode;
    handle->pAWB_SetAwbAdvMode = pAWB_SetAwbAdvMode;
    handle->pAWB_GetCtLimit = pAWB_GetCtLimit;
    handle->pAWB_SetCtLimit = pAWB_SetCtLimit;
    handle->pAWB_GetCtWeight = pAWB_GetCtWeight;
    handle->pAWB_SetCtWeight = pAWB_SetCtWeight;
    handle->pAWB_GetCTCalibParam = pAWB_GetCTCalibParam;
    handle->pAWB_SetCTCalibParam = pAWB_SetCTCalibParam;
    handle->pAWB_GetCurCTCalibParam = pAWB_GetCurCTCalibParam;
    handle->pAWB_GetUnitCalibGain = pAWB_GetUnitCalibGain;
    handle->pAWB_DoUnitCalibration = pAWB_DoUnitCalibration;
    handle->pAWB_ApplyUnitCalibration = pAWB_ApplyUnitCalibration;
    handle->pAWB_VerifyUnitCalibration = pAWB_VerifyUnitCalibration;
    handle->pAWB_GetCTStatistics = pAWB_GetCTStatistics;
    handle->pAWB_GetLvColorTempWeight = pAWB_GetLvColorTempWeight;
    handle->pAWB_SetLvColorTempWeight = pAWB_SetLvColorTempWeight;
    handle->pAWB_GetPreferRRatio = pAWB_GetPreferRRatio;
    handle->pAWB_SetPreferRRatio = pAWB_SetPreferRRatio;
    handle->pAWB_GetPreferBRatio = pAWB_GetPreferBRatio;
    handle->pAWB_SetPreferBRatio = pAWB_SetPreferBRatio;
    handle->pAWB_GetWpWeight = pAWB_GetWpWeight;
    handle->pAWB_SetWpWeight = pAWB_SetWpWeight;
    handle->pAWB_GetWeightWin = pAWB_GetWeightWin;
    handle->pAWB_SetWeightWin = pAWB_SetWeightWin;
    handle->pAWB_GetStabilizer = pAWB_GetStabilizer;
    handle->pAWB_SetSpecialCase = pAWB_SetSpecialCase;
    handle->pAWB_GetSpecialCase = pAWB_GetSpecialCase;
    handle->pAWB_GetSpecialCaseInfo = pAWB_GetSpecialCaseInfo;
    handle->pAWB_SetStabilizer = pAWB_SetStabilizer;
    handle->pAWB_GetDebugInfo = pAWB_GetDebugInfo;
    handle->pAWB_SetDebugInfoByItem = pAWB_SetDebugInfoByItem;
    handle->pAWB_GetDebugInfoByItem = pAWB_GetDebugInfoByItem;
    handle->pAWB_GetParamFromCfg = pAWB_GetParamFromCfg;
    handle->pAWB_SetParamToCfg = pAWB_SetParamToCfg;
    handle->pAWB_GetDebugLevel = pAWB_GetDebugLevel;
    handle->pAWB_SetDebugParam = pAWB_SetDebugParam;
}

AwbHandle AwbInit(ISP_DBGBUF_HANDLE CfgHandle, AwbInput_t *pInput, AwbOutput_t *pOutput)
{
    cam_awb_handle_t *awb_handle;

    awb_handle = (cam_awb_handle_t *)CamOsMemCalloc(1, sizeof(cam_awb_handle_t));

    awb_handle->AwbInputParameter = pInput;
    awb_handle->AwbOutputParameter = pOutput;
    awb_handle->isp_dbg_buf_handle = CfgHandle;
    awb_handle->sInitGain.Rgain = pInput->InitRgain;
    awb_handle->sInitGain.Ggain = pInput->InitGgain;
    awb_handle->sInitGain.Bgain = pInput->InitBgain;

    pAWB_InitFuncPtr(awb_handle);
    pAWB_InitParameters(awb_handle);

    return (AwbHandle)awb_handle;
}
