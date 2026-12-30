#include "../../../../common/mhal_common.h"
#include "../../../../../include/common/mhal_cmdq.h"
#include "../../../../isp/common/drv_ms_isp_general.h"
#include "../../../hal/infinity6e/inc/common/dbg_id.h"
#include "../../pub/drv_ms_rwcfg.h"
#include "../../../../mload/hal/infinity6e/inc/hal_mload.h"
#include "../../../../isp/drv/pub/drv_isp_shadow.h"
#include "../../../hal/infinity6e/inc/camalgo/iq_apiset.h"
#include "../../pub/isp_3a_if.h"
#include "../../../hal/infinity6e/inc/camalgo/calibration_api.h"
#include "../../inc/camalgo/drv_cam_autowhitebalance.h"
#include "../../inc/camalgo/iq_utility.h"
#include "cam_os_wrapper.h"
#include "../../pub/mi_isp_3a_datatype.h"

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
static MS_S32 pAWB_GetLightAera(cam_awb_handle_t *handle, AWB_LIGHT_AREA *plightarea, MS_U32 lightnum, MS_S32 x, MS_S32 y);
static MS_S32 pAWB_GetLightAreaExt(cam_awb_handle_t *handle, AWB_LIGHT_AREA *plightarea, MS_U32 lightnum, MS_S32 x, MS_S32 y);
static MS_S32 pAWB_GetLightAeraUser(cam_awb_handle_t *handle, MS_S32 x, MS_S32 y, MS_U8 *nLightIdx, MS_CAM_BOOL *bExclude);
static MS_S32 pAWB_CheckIRoff(cam_awb_handle_t *handle);
static MS_S32 pAWB_GetWeight(cam_awb_handle_t *handle, MS_U16 *weight_table, MS_U32 lv, MS_U16 *weight);
MS_U32 pAWB_Ccm_Inter(MS_U32 showMSG, MS_U32 doInter, MS_U32 xin, MS_U32 xinL, MS_U32 xinR, MS_U32 yinL, MS_U32 yinR);
static MS_CAM_BOOL pAWB_MultiLS_PeakCheck(cam_awb_handle_t *handle, MS_U32 *LightCountSmooth, MS_U8 *PeakCount, MS_U8 *PeakFirstInd, MS_U8 *PeakSecondInd, MS_U16 *PeakFirstCount, MS_U16 *PeakSecondCount);
static MS_CAM_BOOL pAWB_MultiLS_CaliCcmCalc(cam_awb_handle_t *handle);
static MS_U32 pAWB_GetSmoothBySpeed(cam_awb_handle_t *handle, MS_U8 uSpeed, MS_U32 curr_value, MS_U32 final_value);
static MS_S32 pAWB_ColorTempToGain(cam_awb_handle_t *handle, MS_U32 nCT, MS_U32 *nCtRgain, MS_U32 *nCtBgain);
static MS_CAM_BOOL pAWB_isConverged(cam_awb_handle_t *handle);
static MS_S32 pAWB_Process(cam_awb_handle_t *handle);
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
static MS_S32 pAWB_SetSpecialCase(cam_awb_handle_t *handle, AWB_SPECIAL_CASE_S *pSpecialCase);
static MS_S32 pAWB_GetSpecialCase(cam_awb_handle_t *handle, AWB_SPECIAL_CASE_S *pSpecialCase);
static MS_S32 pAWB_GetSpecialCaseInfo(cam_awb_handle_t *handle, AWB_SPECIAL_CASE_INFO_S *pInfo);
void pAWB_CheckSpecialCaseCnt(cam_awb_handle_t *handle, MS_S32 nX, MS_S32 nY);
void pAWB_CheckSpecialCaseRatio(cam_awb_handle_t *handle);
void pAWB_MixSpecialCasePreferGain(cam_awb_handle_t *handle, MS_U32 *pRgain, MS_U32 *pBgain);
static MS_S32 pAWB_GetAwbAttr(cam_awb_handle_t *handle, AWB_ATTR_S *pAwbAttr);
static MS_S32 pAWB_SetAwbAttr(cam_awb_handle_t *handle, AWB_ATTR_S *sAwbAttr);
static MS_S32 pAWB_GetAwbAdvMode(cam_awb_handle_t *handle, MS_U16 *eAwbAdvMode);
static MS_S32 pAWB_SetAwbAdvMode(cam_awb_handle_t *handle, MS_U16 eAwbAdvMode);
static MS_S32 pAWB_GetMwbAttr(cam_awb_handle_t *handle, MWB_ATTR_S *pMwbAttr);
static MS_S32 pAWB_SetMwbAttr(cam_awb_handle_t *handle, MWB_ATTR_S *sMwbAttr);
static MS_S32 pAWB_GetUserExtraArea(cam_awb_handle_t *handle, AWB_EXTRA_LT_S *pExtraAttr);
static MS_S32 pAWB_SetUserExtraArea(cam_awb_handle_t *handle, AWB_EXTRA_LT_S pExtraAttr);
static MS_S32 pAWB_LightAreaShift(cam_awb_handle_t *handle, AWB_LIGHT_AREA *pLightArea, MS_S32 nShiftX, MS_S32 nShiftY);
static MS_S32 pAWB_GetGoldenLightArea(cam_awb_handle_t *handle, AWB_CT_CALIB_S *pAwbCalib);
static MS_S32 pAWB_SetGoldenLightArea(cam_awb_handle_t *handle, AWB_CT_CALIB_S *pAwbCalib);
static MS_S32 pAWB_GetCurLightArea(cam_awb_handle_t *handle, AWB_CT_PARAMS_S *pAwbCalib);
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
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1,
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 2, 2, 2,
    2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 3, 3, 3, 3, 3,
    3, 3, 3, 3, 3, 3, 3, 3, 3, 4, 4, 4, 4, 4, 4, 4,
    4, 4, 4, 4, 4, 4, 4, 4, 5, 5, 5, 5, 5, 5, 5, 5,
    5, 5, 5, 5, 5, 5, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6,
    6, 6, 6, 6, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7,
    7, 7, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8,
};

MS_U8 MapY_Tbl[90] =
{
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1,
    1, 1, 1, 1, 1, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2,
    3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 4, 4, 4, 4, 4,
    4, 4, 4, 4, 4, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5,
    6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 7, 7, 7, 7, 7,
    7, 7, 7, 7, 7, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8,
};

ISP_AWB_AVGS AwbIspStatis[11520];

AWB_LIGHT_AREA AwbCaliLightArea[10];

AWB_LIGHT_AREA AwbCaliSpecialArea[8];

AWB_LIGHT_AREA AwbSpecialArea[8] = {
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

AWB_RBGAIN AwbLightGain[9] = {{1828, 1329}, {1670, 1623}, {1468, 1891}, {1249, 2230}, {1063, 2505}, {887, 2706}, {780, 2600}, {1500, 1800}, {1560, 1700}};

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

MS_U16 AwbWpWeight[10] =
{
    100, 100, 100, 100, 100, 100, 100, 100, 100, 100,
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

AWB_LIGHT_AREA AwbLightUserArea[4] =
{
    {1, 1, 1, 1, 1, 1, 1, 1},
    {1, 1, 1, 1, 1, 1, 1, 1},
    {1, 1, 1, 1, 1, 1, 1, 1},
    {1, 1, 1, 1, 1, 1, 1, 1},
};

AWB_LIGHT_USER AwbLightUserParam[4];

AWB_PURECOLOR_CFG AwbPureColorCfg[8] = {
    {0, 20, 100, 0, 255, 0, 170, 3, 255, 255, 255},
    {0, 20, 100, 0, 255, 0, 170, 3, 255, 255, 255},
    {0, 0, 100, 0, 255, 0, 170, 3, 255, 255, 255},
    {0, 6, 100, 0, 255, 0, 170, 3, 255, 255, 255},
    {0, 10, 360, 0, 255, 0, 170, 4, 3, 255, 255},
    {0, 0, 0, 0, 255, 0, 170, 3, 255, 255, 255},
    {0, 0, 0, 0, 255, 0, 170, 3, 255, 255, 255},
    {0, 0, 0, 0, 255, 0, 170, 3, 255, 255, 255},
};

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

MS_U16 AwbDefaultGainPercent[10][18];

MS_U16 AwbPreferenceRGain[10][18] = {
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

MS_U16 AwbPreferenceBGain[10][18] = {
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

MS_S32 pAWB_UpdateRegionWeightBase(cam_awb_handle_t *handle)
{
    int iVar1;
    u32 uVar2;
    int iVar3;
    MS_U32 *pMVar4;
    u32 uVar5;
    MS_U32 *pMVar6;
    MS_U32 AwbWeightWin[9][9];

    memcpy(AwbWeightWin,handle->AwbWeightWin,0x144);
    sort(AwbWeightWin,0x51,4,Compare,0);
    pMVar4 = AwbWeightWin[0];
    uVar2 = 0xff;
    iVar3 = 0;
    do
    {
        iVar1 = 0;
        pMVar6 = pMVar4;
        do
        {
            uVar5 = *pMVar6;
            if ((uVar5 != 0) && (uVar5 < uVar2))
                uVar2 = uVar5 & 0xff;
            iVar1 = iVar1 + 1;
            pMVar6 = pMVar6 + 1;
        } while (iVar1 != 9);
        iVar3 = iVar3 + 1;
        pMVar4 = pMVar4 + 9;
    } while (iVar3 != 9);
    handle->uRegionWeightBase = (MS_U8)uVar2;
    return 0;
}

static int pAWB_UpdateLightAeraHighPrecision(cam_awb_handle_t *handle)
{
    int iVar1;
    u32 uVar2;

    for (uVar2 = 0; uVar2 < 0x13; uVar2++)
    {
        iVar1 = (int)uVar2 >> 1;
        if ((uVar2 & 1) == 0)
        {
            handle->pLightAreaHighPrecision[uVar2].P0_X = handle->pLightArea[iVar1].P0_X;
            handle->pLightAreaHighPrecision[uVar2].P0_Y = handle->pLightArea[iVar1].P0_Y;
            handle->pLightAreaHighPrecision[uVar2].P1_X = handle->pLightArea[iVar1].P1_X;
            handle->pLightAreaHighPrecision[uVar2].P1_Y = handle->pLightArea[iVar1].P1_Y;
            handle->pLightAreaHighPrecision[uVar2].P2_X = handle->pLightArea[iVar1].P2_X;
            handle->pLightAreaHighPrecision[uVar2].P2_Y = handle->pLightArea[iVar1].P2_Y;
            handle->pLightAreaHighPrecision[uVar2].P3_X = handle->pLightArea[iVar1].P3_X;
            handle->pLightAreaHighPrecision[uVar2].P3_Y = handle->pLightArea[iVar1].P3_Y;
        }
        else
        {
            handle->pLightAreaHighPrecision[uVar2].P0_X = (handle->pLightArea[iVar1].P0_X + handle->pLightArea[iVar1 + 1].P0_X) / 2;
            handle->pLightAreaHighPrecision[uVar2].P0_Y = (handle->pLightArea[iVar1].P0_Y + handle->pLightArea[iVar1 + 1].P0_Y) / 2;
            handle->pLightAreaHighPrecision[uVar2].P1_X = (handle->pLightArea[iVar1].P1_X + handle->pLightArea[iVar1 + 1].P1_X) / 2;
            handle->pLightAreaHighPrecision[uVar2].P1_Y = (handle->pLightArea[iVar1].P1_Y + handle->pLightArea[iVar1 + 1].P1_Y) / 2;
            handle->pLightAreaHighPrecision[uVar2].P2_X = (handle->pLightArea[iVar1].P2_X + handle->pLightArea[iVar1 + 1].P2_X) / 2;
            handle->pLightAreaHighPrecision[uVar2].P2_Y = (handle->pLightArea[iVar1].P2_Y + handle->pLightArea[iVar1 + 1].P2_Y) / 2;
            handle->pLightAreaHighPrecision[uVar2].P3_X = (handle->pLightArea[iVar1].P3_X + handle->pLightArea[iVar1 + 1].P3_X) / 2;
            handle->pLightAreaHighPrecision[uVar2].P3_Y = (handle->pLightArea[iVar1].P3_Y + handle->pLightArea[iVar1 + 1].P3_Y) / 2;
        }
    }
    return 0;
}

static MS_S32 pAWB_ApplyGain(cam_awb_handle_t *handle)
{
    u32 uVar1;
    MS_U16 MVar2;
    u32 uVar3;
    u32 uVar5;
    MS_U16 MVar6;
    u32 uVar7;

    uVar7 = (u32)(handle->sApplyGain).Rgain;
    uVar5 = (u32)(handle->sApplyGain).Bgain;
    if ((uVar7 < 0x400) && (uVar7 < uVar5))
    {
        uVar1 = ((int)(0x100000) / (int)(uVar7 + 1));
        uVar3 = uVar1 & 0xffff;
        uVar7 = 0x400;
        uVar5 = (uVar1 * uVar5 & 0x3ffffff) >> 10;
    }
    else if ((uVar5 < 0x400) && (uVar5 < uVar7))
    {
        uVar1 = ((int)(0x100000) / (int)(uVar5 + 1));
        uVar3 = uVar1 & 0xffff;
        uVar5 = 0x400;
        uVar7 = (uVar1 * uVar7 & 0x3ffffff) >> 10;
    }
    else
        uVar3 = 0x400;
    if (0x1ffe < uVar5)
        uVar5 = 0x1fff;
    MVar2 = (MS_U16)uVar5;
    if (uVar5 < 0x400)
        MVar2 = 0x400;
    (handle->AwbOutputParameter->tGain).nBgain = MVar2;
    if (0x1ffe < uVar3)
        uVar3 = 0x1fff;
    MVar2 = (MS_U16)uVar3;
    if (uVar3 < 0x400)
        MVar2 = 0x400;
    if (0x1ffe < uVar7)
        uVar7 = 0x1fff;
    MVar6 = (MS_U16)uVar7;
    (handle->AwbOutputParameter->tGain).nGbgain = MVar2;
    if (uVar7 < 0x400)
        MVar6 = 0x400;
    (handle->AwbOutputParameter->tGain).nGrgain = MVar2;
    (handle->AwbOutputParameter->tGain).nRgain = MVar6;
    handle->AwbOutputParameter->nColorTmp = handle->u2ColorTemp;
    (handle->sCurIspGain).Rgain = (u32)(handle->AwbOutputParameter->tGain).nRgain;
    (handle->sCurIspGain).Grgain = (u32)(handle->AwbOutputParameter->tGain).nGrgain;
    (handle->sCurIspGain).Gbgain = (u32)(handle->AwbOutputParameter->tGain).nGbgain;
    (handle->sCurIspGain).Bgain = (u32)(handle->AwbOutputParameter->tGain).nBgain;
    return 0;
}

static MS_S32 pAWB_SetAllGain(cam_awb_handle_t *handle, MWB_GAIN sAwbGain)
{
    u32 uVar2;
    u32 uVar3;
    MS_U16 local_14;
    u16 local_12;

    uVar3 = *(u32 *)&sAwbGain & 0xffff;
    local_14 = sAwbGain.u2Gbgain;
    uVar2 = *(u32 *)((char *)&sAwbGain + 4) & 0xffff;
    local_12 = sAwbGain.u2Bgain;
    if (uVar3 >= 0x2000 || sAwbGain.u2Grgain >= 0x2000 || local_12 >= 0x2000 || uVar2 >= 0x2000)
        return -1;
    (handle->sCurIspGain).Rgain = uVar3;
    (handle->sCurIspGain).Grgain = sAwbGain.u2Grgain;
    (handle->sCurIspGain).Gbgain = uVar2;
    (handle->sCurIspGain).Bgain = local_12;
    (handle->AwbOutputParameter->tGain).nRgain = sAwbGain.u2Rgain;
    (handle->AwbOutputParameter->tGain).nGrgain = sAwbGain.u2Grgain;
    (handle->AwbOutputParameter->tGain).nGbgain = local_14;
    (handle->AwbOutputParameter->tGain).nBgain = local_12;
    return 0;
}

static void pAWB_InitGain(cam_awb_handle_t *handle)
{
    MS_U32 r_gain;
    MS_U32 g_gain;
    MS_U32 b_gain;
    MS_S32 i;

    handle->uRefWPInd = 3;
    if (handle->sInitGain.Rgain == 1024 && handle->sInitGain.Ggain == 1024 && handle->sInitGain.Bgain == 1024)
    {
        r_gain = handle->pCtCurve[4].Rgain;
        g_gain = 1024;
        b_gain = handle->pCtCurve[4].Bgain;
    }
    else
    {
        r_gain = handle->sInitGain.Rgain;
        g_gain = handle->sInitGain.Ggain;
        b_gain = handle->sInitGain.Bgain;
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
    MS_U16 MVar1;
    int iVar3;
    int i;
    MS_U32 *pMVar6;

    MS_U16 *pMVar8;
    MS_U32 *pMVar9;
    MS_U16 *pMVar10;
    AWB_CT_CURVE *pAVar14;
    AWB_LIGHT_AREA *__dest;
    MS_U32 *pMVar16;
    MS_U32 UnitCcm [9];
    MS_U32 CcmForLow [9];
    MS_U32 CcmForHigh [9];
    MS_U32 AwbWeightWin[9][9] = {[0 ... 8] = {[0 ... 8] = 8}};
    UnitCcm[0] = 0x400;
    UnitCcm[1] = 0;
    UnitCcm[2] = 0;
    UnitCcm[3] = 0;
    UnitCcm[4] = 0x400;
    UnitCcm[5] = 0;
    UnitCcm[6] = 0;
    UnitCcm[7] = 0;
    UnitCcm[8] = 0x400;
    CcmForLow[0] = 0x200;
    CcmForLow[1] = 0x180;
    CcmForLow[2] = 0x80;
    CcmForLow[3] = 0;
    CcmForLow[4] = 0x400;
    CcmForLow[5] = 0;
    CcmForLow[6] = 0x34;
    CcmForLow[7] = 0x66;
    CcmForLow[8] = 0x366;
    CcmForHigh[0] = 0x366;
    CcmForHigh[1] = 0x66;
    CcmForHigh[2] = 0x34;
    CcmForHigh[3] = 0;
    CcmForHigh[4] = 0x400;
    CcmForHigh[5] = 0;
    CcmForHigh[6] = 0x80;
    CcmForHigh[7] = 0x180;
    CcmForHigh[8] = 0x200;
    memcpy(handle->AwbSpecialArea,AwbSpecialArea,0x100);
    memcpy(handle->AwbLightGain,AwbLightGain,0x48);
    memcpy(handle->AwbDynamicCTWeight, AwbDynamicCTWeight, sizeof(AwbDynamicCTWeight));
    memcpy(handle->AwbLvWeight,AwbLvWeight,0x168);
    memcpy(handle->AwbDefaultGainPercent,AwbDefaultGainPercent,0x168);
    memcpy(handle->AwbPreferenceRGain,AwbPreferenceRGain,0x168);
    memcpy(handle->AwbPreferenceBGain,AwbPreferenceBGain,0x168);
    __dest = handle->AwbLightAreaHighPreTotal;
    memcpy(handle->AwbLightArea,AwbLightAreaTotal,0x140);
    memcpy(__dest,AwbLightAreaHighPreTotal,0x260);
    memcpy(handle->AwbCtCurve,AwbCtCurve,100);
    memcpy(handle->AwbLightUserArea,AwbLightUserArea,0x80);
    memcpy(handle->AwbLightUserParam, AwbLightUserParam, sizeof(handle->AwbLightUserParam));
    memcpy(handle->AwbPureColorCfg,AwbPureColorCfg,0xc0);
    handle->u2LumMax = 0xe0;
    handle->uSpeed = 20;
    handle->eAwbSceneMode = AWB_SCENE_DAYLIGHT;
    handle->u2LumMin = 4;
    handle->u2CnvgThd = 0x28;
    handle->eAwbAdvMode = AWB_ADV_DEFAULT;
    (handle->sGainConfig).uDither = 0;
    (handle->sGainConfig).uBeforeNoise = 0;
    handle->u2CnvgOutThd = 0x40;
    handle->u2CountThd = 0x14;
    handle->uLightNum = '\n';
    handle->uLightStart = 2;
    handle->uLightEnd = '\a';
    handle->eAwbState = AWB_SM_CAL;
    handle->eAwbCtrlMode = AWB_CONTROL_AUTO;
    handle->eAwbAlgMode = AWB_ALG_NORMAL;
    handle->bForceUpdate = MS_TRUE;
    handle->IsStable = 0;
    handle->bEnableAvgRGB = MS_FALSE;
    handle->u2StatisBlkValidX = 4;
    handle->u2StatisBlkValidY = 2;
    handle->u4EffectTotalCount = 0x2d00;
    handle->u4FrameCntDiffThd = 0x14;
    handle->u2CaliLightNum = 0;
    handle->pLightArea = handle->AwbLightArea;
    handle->pLightAreaHighPrecision = __dest;
    handle->pSpecialArea = handle->AwbSpecialArea;
    handle->pPresetGain = handle->AwbLightGain;
    handle->pCtCurve = handle->AwbCtCurve;
    memset(handle->u4ChkWpWeight,0,0x28);
    pMVar8 = handle->AwbWpWeight;
    do
    {
        pMVar10 = pMVar8 + 1;
        *pMVar8 = 100;
        pMVar8 = pMVar10;
    } while ((AWB_LIGHT_AREA *)pMVar10 != __dest);
    handle->uDoFastAWBThr = 30;
    handle->u2IROffRatio = 0x500;
    handle->u2IROffCountThd = 0x50;
    handle->bDoInitFrameCnt = MS_TRUE;
    handle->u2LtCoordXMax = 800;
    handle->u2LtCoordYMax = 800;
    handle->u2IROffYmin = 10;
    handle->u2IROffStableThd = 10;
    handle->u2IROffStableCnt = 0;
    handle->u4IROffCount = 0;
    handle->u4IROffTotalCount = 0;
    handle->u2SubSampleX = 2;
    handle->u2SubSampleY = 1;
    handle->IsIROff = MS_TRUE;
    handle->bCheckIROff = MS_FALSE;
    handle->u2StatisW = 0x80;
    handle->u2StatisH = 0x5a;
    handle->bEnableUserArea = MS_FALSE;
    for (i = 0; i < 4; i++)
    {
        handle->sUserArea[i].u2WhiteRgain = 0x400;
        handle->sUserArea[i].u2WhiteBgain = 0x400;
        handle->sUserArea[i].u2LvValue = 0;
        handle->sUserArea[i].uAreaSize = 1;
        handle->sUserArea[i].bExclude = MS_TRUE;
    }
    handle->eAwbApiState = AWB_API_STATE_NORMAL;
    (handle->sMwbAttr).u2Grgain = 0x400;
    (handle->sMwbAttr).u2Gbgain = 0x400;
    (handle->sCTMwbAttr).strParam.u4CT = 5000;
    handle->eAwbApiMode = AWB_API_MODE_AUTO;
    (handle->sMwbAttr).u2Rgain = 0x400;
    (handle->sMwbAttr).u2Bgain = 0x400;
    MVar1 = handle->AwbCtCurve[4].Rgain;
    (handle->sCTMwbAttr).strInfo.u2Grgain = 0x400;
    (handle->sCTMwbAttr).strInfo.u2Gbgain = 0x400;
    (handle->sCTMwbAttr).strInfo.u2Rgain = MVar1;
    (handle->sCTMwbAttr).strInfo.u2Bgain = handle->AwbCtCurve[4].Bgain;
    handle->uRGStrength = 0x80;
    handle->uBGStrength = 0x80;
    (handle->sCtLimitAttr).u2MaxRgain = 0x1fff;
    (handle->sCtLimitAttr).u2MinRgain = 0x100;
    (handle->sCtLimitAttr).u2MaxBgain = 0x1fff;
    (handle->sCtLimitAttr).u2MinBgain = 0x100;
    handle->u2ColorTempUnit = 100;
    handle->u2AreaXMax = 800;
    handle->u2AreaXMin = 0;
    handle->u2AreaYMax = 800;
    handle->u2AreaYMin = 0;
    handle->u2AreaSizeMax = 0x20;
    handle->uAreaScaleMax = 16;
    handle->uAreaScale = 0;
    memset(&handle->sExtraAttr,0,0x34);
    (*handle->pAWB_GetParamFromCfg)(handle);
    pAVar14 = handle->pCtCurve;
    handle->u2ColorTemp = pAVar14[4].ColorTemp;
    (handle->sCalibGlobalAttr).u2RefColorTemp = pAVar14[3].ColorTemp;
    (handle->sCalibGlobalAttr).Rgain = pAVar14[3].Rgain;
    (handle->sCalibGlobalAttr).Bgain = pAVar14[3].Bgain;
    (*handle->pAWB_GetGoldenLightArea)(handle,&handle->sCtCalibAttr);
    pAWB_InitGain(handle);
    handle->u4ProcessFrameCount = 0;
    handle->u4GainStableCount = 0;
    (handle->sMultiLSAttr).bEnable = MS_FALSE;
    (handle->sMultiLSAttr).bMultiLSDetected = MS_FALSE;
    (handle->sMultiLSAttr).bApiCcmUpdate = MS_FALSE;
    (handle->sMultiLSAttr).Rratio_Target = 0;
    (handle->sMultiLSAttr).Bratio_Target = 0;
    (handle->sMultiLSAttr).Rratio_Current = 0;
    (handle->sMultiLSAttr).Bratio_Current = 0;
    (handle->sMultiLSAttr).Rratio_Previous = 0;
    (handle->sMultiLSAttr).Bratio_Previous = 0;
    handle->uRefWPStableCount = 0;
    handle->u4IntervalFrameCount = 1;
    (handle->sMultiLSAttr).uSensitive = 5;
    (handle->sMultiLSAttr).uCaliStrength = 'd';
    pMVar6 = CcmForHigh;
    pMVar9 = CcmForLow;
    pMVar8 = (handle->sMultiLSAttr).u2CcmForLow;
    pMVar16 = UnitCcm;
    for (iVar3 = 0; iVar3 < 9; iVar3++)
    {
        pMVar8[9] = (MS_U16)*pMVar6;
        *pMVar8 = (MS_U16)*pMVar9;
        handle->AwbOutputParameter->nMultiLS_CaliCCM[iVar3] = (MS_U16)*pMVar16;
        pMVar6 = pMVar6 + 1;
        pMVar9 = pMVar9 + 1;
        pMVar8 = pMVar8 + 1;
        pMVar16 = pMVar16 + 1;
    }
    handle->AwbOutputParameter->nMultiLS_CaliCCMUpdate = MS_FALSE;
    handle->AwbInputParameter->nColorToGrayFlag = 0;
    handle->AwbInputParameter->nGrayToColorFlag = 0;
    (handle->sStabilizer).strParam.bEnable = MS_FALSE;
    (handle->sStabilizer).strInfo.CurGW.Rgain = 0;
    (handle->sStabilizer).strParam.u2GlbGainThd = 0x40;
    (handle->sStabilizer).strParam.u2CountThd = 2;
    (handle->sStabilizer).strParam.u2ForceTriGainThd = 0x96;
    (handle->sStabilizer).strInfo.RefGW.Rgain = 0x1fff;
    (handle->sStabilizer).strInfo.RefGW.Bgain = 0x1fff;
    (handle->sStabilizer).strInfo.CurGW.Bgain = 0;
    handle->sSpecialCase.u4CaseNum = 0;
    memset(handle->sSpecialCase.stCase, 0, sizeof(handle->sSpecialCase.stCase));
    for (iVar3 = 0; iVar3 < 4; iVar3++)
    {
        for (i = 0; i < 10; i++)
        {
            handle->sSpecialCase.stCase[iVar3].u2Weight[i] = 100;
            handle->sSpecialCaseInfo.u2CaseWeight[iVar3][i] = 100;
        }
        handle->sSpecialCase.stCase[iVar3].u4PreferCT = 5000;
        handle->sSpecialCase.stCase[iVar3].u2PreferRgain = 0x400;
        handle->sSpecialCase.stCase[iVar3].u2PreferBgain = 0x400;
        handle->sSpecialCaseInfo.u2SpecialRgain[iVar3] = 0x400;
        handle->sSpecialCaseInfo.u2SpecialBgain[iVar3] = 0x400;
        handle->u4PreCaseRatio[iVar3] = 0;
    }
    memcpy(handle->AwbWeightWin,AwbWeightWin,0x144);
    pAWB_UpdateRegionWeightBase(handle);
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

// not found []

static MS_S32 pAWB_InitCaliParam(cam_awb_handle_t *handle, MS_CAM_BOOL bLock)
{
    u16 uVar2;
    int iVar4;
    int iVar5;
    int DefaultRG_H;
    int DefaultBG_H;
    int iVar6;
    int iVar7;
    MS_S32 X_Ratio;
    MS_S32 Y_Ratio;
    MS_U32 MVar9;
    AWB_CT_CURVE *pAVar10;
    MS_U32 MVar11;
    size_t __n;
    AWB_RBGAIN *pAVar13;
    AWB_RBGAIN *pAVar14;
    AWB_LIGHT_AREA *pAVar15;
    MS_U32 MVar16;
    u32 uVar17;
    MS_U32 MVar18;
    MS_U32 MVar19;
    MS_S32 MVar20;
    int local_278;
    AWB_LIGHT_AREA pCaliSpecialArea[8];
    AWB_LIGHT_AREA pCaliLightArea[10];

    __n = handle->uLightNum << 5;
    if (1 >= (u32)(handle->u2CaliLightNum - 1))
    {
        iVar4 = ((0x19000) / (handle->asCaliGain[1].Rgain));
        iVar5 = ((0x19000) / (handle->asCaliGain[1].Bgain));
        DefaultRG_H = ((0x19000) / (handle->asCaliGain[0].Rgain));
        DefaultBG_H = ((0x19000) / (handle->asCaliGain[0].Bgain));
        MVar16 = handle->asCaliGain[3].Rgain;
        MVar19 = handle->asCaliGain[3].Bgain;
        MVar11 = handle->asCaliGain[2].Bgain;
        if (((handle->u2CaliLightNum == 2) && (iVar6 = ((0x19000) / (handle->asCaliGain[2].Rgain)), DefaultRG_H != iVar6)) && (iVar7 = ((0x19000) / (MVar11)), DefaultBG_H != iVar7))
        {
            X_Ratio = (int)((0x19000 / MVar16 - iVar4) * 100) / (iVar6 - DefaultRG_H);
            iVar6 = ((0x19000) / (MVar19));
            Y_Ratio = (((iVar5 - iVar6) * 100) / (DefaultBG_H - iVar7));
        }
        else
        {
            Y_Ratio = 100;
            X_Ratio = 100;
        }
        MVar20 = 0;
        memcpy(pCaliLightArea,handle->AwbLightArea,__n);
        for (uVar17 = 0; (uVar17 & 0xffff) < handle->uLightNum; uVar17 = uVar17 + 1)
        {
            if ((((1 < handle->AwbLightArea[uVar17].P0_X) && (1 < handle->AwbLightArea[uVar17].P0_Y)) && ((1 < handle->AwbLightArea[uVar17].P1_X && ((1 < handle->AwbLightArea[uVar17].P1_Y && (1 < handle->AwbLightArea[uVar17].P2_X)))))) && ((1 < handle->AwbLightArea[uVar17].P2_Y && (((1 < handle->AwbLightArea[uVar17].P3_X && (1 < handle->AwbLightArea[uVar17].P3_Y)) && (MVar20 = pAWB_CaliLightArea(handle,pCaliLightArea + uVar17,DefaultRG_H,DefaultBG_H,iVar4, iVar5,X_Ratio,Y_Ratio), MVar20 == -1))))))
                return -1;
        }
        if (MVar20 == 0)
        {
            pAVar15 = handle->AwbSpecialArea;
            memcpy(handle->AwbCaliLightArea,pCaliLightArea,handle->uLightNum << 5);
            memcpy(pCaliSpecialArea,pAVar15,0x100);
            for (local_278 = 0; local_278 < 5; local_278++)
            {
                if ((((1 < pAVar15->P0_X) && (1 < pAVar15->P0_Y)) && (((1 < pAVar15->P1_X && ((1 < pAVar15->P1_Y && (1 < pAVar15->P2_X)))) && (1 < pAVar15->P2_Y)))) && (((1 < pAVar15->P3_X && (1 < pAVar15->P3_Y)) && (MVar20 = pAWB_CaliLightArea(handle,pCaliSpecialArea + local_278,DefaultRG_H,DefaultBG_H, iVar4,iVar5,X_Ratio,Y_Ratio), MVar20 == -1))))
                    return -1;
                pAVar15 = pAVar15 + 1;
            }
            if (MVar20 == 0)
            {
                memcpy(handle->AwbCaliSpecialArea,pCaliSpecialArea,0x100);
                MVar18 = handle->asCaliGain[1].Rgain;
                MVar11 = handle->asCaliGain[0].Rgain;
                MVar16 = handle->asCaliGain[1].Bgain;
                MVar19 = handle->asCaliGain[0].Bgain;
                pAVar13 = handle->AwbLightGain;
                do
                {
                    pAVar14 = pAVar13 + 1;
                    MVar9 = ((pAVar13->Rgain * MVar18) / (MVar11));
                    pAVar13[9].Rgain = MVar9;
                    MVar9 = ((MVar16 * pAVar13->Bgain) / (MVar19));
                    pAVar13[9].Bgain = MVar9;
                    pAVar13 = pAVar14;
                } while (handle->AwbCaliLightGain != pAVar14);
                pAVar15 = pCaliLightArea;
                for (iVar4 = 0; iVar4 < 100; iVar4 += 10)
                {
                    uVar2 = 0x32000 / (int)(pAVar15->P0_Y + pAVar15->P1_Y);
                    pAVar10 = handle->pCtCurve;
                    *(u16 *)((int)&pAVar10->Rgain + iVar4) = 0x32000 / (int)(pAVar15->P0_X + pAVar15->P3_X);
                    *(u16 *)((int)&handle->pCtCurve->Bgain + iVar4) = uVar2;
                    pAVar15 = pAVar15 + 1;
                }
                handle->pLightArea = handle->AwbCaliLightArea;
                pAWB_UpdateLightAeraHighPrecision(handle);
                handle->pSpecialArea = handle->AwbCaliSpecialArea;
                handle->pPresetGain = handle->AwbCaliLightGain;
                return MVar20;
            }
            return MVar20;
        }
        return MVar20;
    }
    memcpy(handle->AwbCaliLightArea,handle->AwbLightArea,__n);
    return -1;
}

static MS_S32 pAWB_CalcSumGain(cam_awb_handle_t *handle)
{
    u32 uVar1;
    u32 uVar2;
    u32 uVar3;
    ISP_AWB_AVGS *pIVar4;
    u32 uVar5;
    int iVar6;
    u32 uVar7;
    int iVar8;
    u32 uVar9;
    u32 uVar10;
    int iVar11;
    u8 *puVar12;
    u32 uVar13;
    bool bVar14;
    u64 uVar15;
    u64 uVar16;
    u64 local_38;
    u64 local_30;

    uVar7 = 0;
    iVar8 = 0;
    uVar3 = handle->u2LumMax;
    uVar5 = 0;
    pIVar4 = handle->AwbInputParameter->pAwbStatis->Avgs;
    iVar6 = 0;
    uVar10 = 0;
    iVar11 = 0;
    puVar12 = &pIVar4[0x2d00].uAvgR;
    local_38 = 0;
    local_30 = 0;
    do
    {
        uVar1 = (u32)((ISP_AWB_AVGS *)&pIVar4->uAvgR)->uAvgR;
        if ((((uVar1 < uVar3) && (uVar2 = handle->u2LumMin, uVar2 < uVar1)) && (uVar9 = pIVar4->uAvgG, uVar9 < uVar3)) && (((uVar2 < uVar9 && (uVar13 = pIVar4->uAvgB, uVar13 < uVar3)) && (uVar2 < uVar13))))
        {
            bVar14 = ((uVar10) + (uVar1) < (uVar10));
            uVar10 = uVar10 + uVar1;
            iVar11 = iVar11 + bVar14;
            bVar14 = ((uVar5) + (uVar9) < (uVar5));
            uVar5 = uVar5 + uVar9;
            iVar6 = iVar6 + bVar14;
            bVar14 = ((uVar7) + (uVar13) < (uVar7));
            uVar7 = uVar7 + uVar13;
            iVar8 = iVar8 + bVar14;
        }
        pIVar4 = pIVar4 + 1;
    } while (pIVar4 != (ISP_AWB_AVGS *)puVar12);
    if (uVar5 == 0 && iVar6 == 0)
    {
        iVar6 = 0;
        uVar5 = 1;
    }
    uVar3 = iVar6 << 10 | uVar5 >> 0x16;
    if (uVar10 == 0 && iVar11 == 0)
    {
        uVar10 = 1;
        iVar11 = 0;
    }
    uVar15 = CamOsMathDivU64((((u64)(uVar3) << 32) | (uVar5 << 10)),(((u64)(iVar11) << 32) | (uVar10)),&local_38);
    if (uVar7 == 0 && iVar8 == 0)
    {
        uVar7 = 1;
        iVar8 = 0;
    }
    uVar16 = CamOsMathDivU64((((u64)(uVar3) << 32) | (uVar5 << 10)),(((u64)(iVar8) << 32) | (uVar7)),&local_30);
    (handle->sCurGain).Rgain = (MS_U16)uVar15;
    (handle->sCurGain).Bgain = (MS_U16)uVar16;
    (handle->sApplyGain).Bgain = (MS_U16)uVar16;
    (handle->sApplyGain).Rgain = (MS_U16)uVar15;
    pAWB_ApplyGain(handle);
    return 0;
}

static MS_S32 pAWB_GetLightAera(cam_awb_handle_t *handle, AWB_LIGHT_AREA *plightarea, MS_U32 lightnum, MS_S32 x, MS_S32 y)
{
    MS_S32 index;
    MS_S32 light_area = lightnum;
    MS_S32 ratio;
    MS_S32 bound;

    for (index = 0; index <= (MS_S32)lightnum - 1; index++)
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

    for (CtInd = handle->uLightStart * 2; CtInd <= handle->uLightEnd * 2; CtInd++)
    {
        if (plightarea[CtInd].P0_X <= x && x <= plightarea[CtInd].P2_X && plightarea[CtInd].P1_Y <= y && y <= plightarea[CtInd].P0_Y)
        {
            handle->sLightCountHighPre[CtInd].u4Count++;
            handle->sLightCountHighPre[CtInd].u4SumR += handle->AwbInputParameter->pAwbStatis->Avgs[index].uAvgR;
            handle->sLightCountHighPre[CtInd].u4SumG += handle->AwbInputParameter->pAwbStatis->Avgs[index].uAvgG;
            handle->sLightCountHighPre[CtInd].u4SumB += handle->AwbInputParameter->pAwbStatis->Avgs[index].uAvgB;
        }
    }
}

static MS_S32 pAWB_GetLightAeraUser(cam_awb_handle_t *handle, MS_S32 x, MS_S32 y, MS_U8 *nLightIdx, MS_CAM_BOOL *bExclude)
{
    MS_S32 light_area;

    light_area = pAWB_GetLightAera(handle, handle->AwbLightUserArea, 4, x, y);
    *nLightIdx = light_area;
    if (light_area < 4)
    {
        *bExclude = handle->AwbLightUserParam[light_area].bExclude;
        return light_area;
    }
    return light_area;
}

static MS_S32 pAWB_CheckIRoff(cam_awb_handle_t *handle)
{
    MS_S32 x;
    MS_S32 y;
    MS_S32 index = 0;
    MS_U32 r;
    MS_U32 g;
    MS_U32 b;

    handle->u4IROffCount = 0;
    handle->u4IROffTotalCount = 0;
    for (y = 0; y < 90; y++)
    {
        for (x = 0; x < 128; x++)
        {
            r = handle->AwbInputParameter->pAwbStatis->Avgs[index].uAvgR;
            g = handle->AwbInputParameter->pAwbStatis->Avgs[index].uAvgG;
            b = handle->AwbInputParameter->pAwbStatis->Avgs[index].uAvgB;
            if (g >= handle->u2IROffYmin)
            {
                if ((max3(r, g, b) << 10) / max_t(MS_U32, min3(r, g, b), 1) > handle->u2IROffRatio)
                    handle->u4IROffCount++;
            }
            index++;
        }
    }

    if (handle->u4IROffCount > handle->u2IROffCountThd * 11520 / 100)
        handle->u2IROffStableCnt++;
    else
        handle->u2IROffStableCnt = 0;

    if (handle->u2IROffStableCnt >= handle->u2IROffStableThd)
    {
        handle->IsIROff = MS_TRUE;
        handle->u2IROffStableCnt = handle->u2IROffStableThd;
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
    memset(handle->sSpecialCount, 0, sizeof(handle->sSpecialCount));
    memset(handle->sUserCount, 0, sizeof(handle->sUserCount));
    memset(&handle->sSpecialCaseInfo, 0, sizeof(handle->sSpecialCaseInfo));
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

            if (handle->AwbInputParameter->pAwbStatis->Avgs[index].uAvgR < handle->u2LumMax && handle->AwbInputParameter->pAwbStatis->Avgs[index].uAvgR > handle->u2LumMin
                && handle->AwbInputParameter->pAwbStatis->Avgs[index].uAvgG < handle->u2LumMax && handle->AwbInputParameter->pAwbStatis->Avgs[index].uAvgG > handle->u2LumMin
                && handle->AwbInputParameter->pAwbStatis->Avgs[index].uAvgB < handle->u2LumMax && handle->AwbInputParameter->pAwbStatis->Avgs[index].uAvgB > handle->u2LumMin)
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
                        handle->sUserCount[user_idx].u4SumR += handle->AwbInputParameter->pAwbStatis->Avgs[index].uAvgR * handle->AwbWeightWin[MapY_Tbl[y]][MapX_Tbl[x]];
                        handle->sUserCount[user_idx].u4SumG += handle->AwbInputParameter->pAwbStatis->Avgs[index].uAvgG * handle->AwbWeightWin[MapY_Tbl[y]][MapX_Tbl[x]];
                        handle->sUserCount[user_idx].u4SumB += handle->AwbInputParameter->pAwbStatis->Avgs[index].uAvgB * handle->AwbWeightWin[MapY_Tbl[y]][MapX_Tbl[x]];
                    }
                }

                if (bExclude == MS_FALSE)
                {
                    lightsource = pAWB_GetLightAreaExt(handle, handle->pLightArea, handle->uLightNum, rg_ratio, bg_ratio);
                    if (lightsource < handle->uLightNum)
                    {
                        handle->sLightCount[lightsource].u4Count++;
                        handle->sLightCount[lightsource].u4RegionCount += handle->AwbWeightWin[MapY_Tbl[y]][MapX_Tbl[x]];
                        handle->sLightCount[lightsource].u4SumR += handle->AwbInputParameter->pAwbStatis->Avgs[index].uAvgR * handle->AwbWeightWin[MapY_Tbl[y]][MapX_Tbl[x]];
                        handle->sLightCount[lightsource].u4SumG += handle->AwbInputParameter->pAwbStatis->Avgs[index].uAvgG * handle->AwbWeightWin[MapY_Tbl[y]][MapX_Tbl[x]];
                        handle->sLightCount[lightsource].u4SumB += handle->AwbInputParameter->pAwbStatis->Avgs[index].uAvgB * handle->AwbWeightWin[MapY_Tbl[y]][MapX_Tbl[x]];
                    }
                    if (handle->eAwbAlgMode == AWB_ALG_FOCUS && handle->sMultiLSAttr.bEnable == MS_TRUE)
                        pAWB_GetLightAreaHighPrecisionCount(handle, handle->pLightAreaHighPrecision, 19, rg_ratio, bg_ratio, index);
                    handle->u4EffectTotalCount++;
                }
                if (handle->sSpecialCase.u4CaseNum != 0)
                    pAWB_CheckSpecialCaseCnt(handle, rg_ratio, bg_ratio);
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

                if (handle->AwbInputParameter->pAwbStatisShort->Avgs[index].uAvgR < handle->u2LumMax && handle->AwbInputParameter->pAwbStatisShort->Avgs[index].uAvgR > handle->u2LumMin
                    && handle->AwbInputParameter->pAwbStatisShort->Avgs[index].uAvgG < handle->u2LumMax && handle->AwbInputParameter->pAwbStatisShort->Avgs[index].uAvgG > handle->u2LumMin
                    && handle->AwbInputParameter->pAwbStatisShort->Avgs[index].uAvgB < handle->u2LumMax && handle->AwbInputParameter->pAwbStatisShort->Avgs[index].uAvgB > handle->u2LumMin)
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
                            handle->sUserCount[user_idx].u4SumR += handle->AwbInputParameter->pAwbStatisShort->Avgs[index].uAvgR * handle->AwbWeightWin[MapY_Tbl[y]][MapX_Tbl[x]];
                            handle->sUserCount[user_idx].u4SumG += handle->AwbInputParameter->pAwbStatisShort->Avgs[index].uAvgG * handle->AwbWeightWin[MapY_Tbl[y]][MapX_Tbl[x]];
                            handle->sUserCount[user_idx].u4SumB += handle->AwbInputParameter->pAwbStatisShort->Avgs[index].uAvgB * handle->AwbWeightWin[MapY_Tbl[y]][MapX_Tbl[x]];
                        }
                    }

                    if (bExclude == MS_FALSE)
                    {
                        lightsource = pAWB_GetLightAreaExt(handle, handle->pLightArea, handle->uLightNum, rg_ratio, bg_ratio);
                        if (lightsource < handle->uLightNum)
                        {
                            handle->sLightCount[lightsource].u4Count++;
                            handle->sLightCount[lightsource].u4RegionCount += handle->AwbWeightWin[MapY_Tbl[y]][MapX_Tbl[x]];
                            handle->sLightCount[lightsource].u4SumR += handle->AwbInputParameter->pAwbStatisShort->Avgs[index].uAvgR * handle->AwbWeightWin[MapY_Tbl[y]][MapX_Tbl[x]];
                            handle->sLightCount[lightsource].u4SumG += handle->AwbInputParameter->pAwbStatisShort->Avgs[index].uAvgG * handle->AwbWeightWin[MapY_Tbl[y]][MapX_Tbl[x]];
                            handle->sLightCount[lightsource].u4SumB += handle->AwbInputParameter->pAwbStatisShort->Avgs[index].uAvgB * handle->AwbWeightWin[MapY_Tbl[y]][MapX_Tbl[x]];
                        }
                        if (handle->eAwbAlgMode == AWB_ALG_FOCUS && handle->sMultiLSAttr.bEnable == MS_TRUE)
                            pAWB_GetLightAreaHighPrecisionCount(handle, handle->pLightAreaHighPrecision, 19, rg_ratio, bg_ratio, index);
                        handle->u4EffectTotalCount++;
                    }
                    if (handle->sSpecialCase.u4CaseNum != 0)
                        pAWB_CheckSpecialCaseCnt(handle, rg_ratio, bg_ratio);
                }
                index += handle->u2SubSampleX;
            }
            index += offset_y;
        }
    }
    return 0;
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

MS_U32 pAWB_Ccm_Inter(MS_U32 showMSG, MS_U32 doInter, MS_U32 xin, MS_U32 xinL, MS_U32 xinR, MS_U32 yinL, MS_U32 yinR)
{
    MS_U32 MVar1;
    MS_U32 YinL;

    MVar1 = yinR;
    if (0x1000 < yinR)
    {
        MVar1 = yinR - 0x2000;
    }
    YinL = yinL;
    if (0x1000 < yinL)
    {
        YinL = yinL - 0x2000;
    }
    if ((((doInter == 1) && (yinR != yinL)) && (xin <= xinR)) && (yinR = yinL, xinL <= xin))
    {
        MVar1 = _InterpXBase(xin,xinL,xinR,YinL,MVar1,0x400,0x200);
        return MVar1;
    }
    return yinR;
}

static MS_CAM_BOOL pAWB_MultiLS_PeakCheck(cam_awb_handle_t *handle, MS_U32 *LightCountSmooth, MS_U8 *PeakCount, MS_U8 *PeakFirstInd, MS_U8 *PeakSecondInd, MS_U16 *PeakFirstCount, MS_U16 *PeakSecondCount)
{
    u8 bVar1;
    u32 uVar2;
    u8 bVar4;
    u32 uVar5;
    MS_U8 PeakCheck[19];
    MS_U8 PeakIndex[19];

    PeakCheck[0] = 0;
    PeakCheck[1] = 0;
    memset(PeakCheck + 2,0,0x11);
    PeakIndex[0] = 0;
    PeakIndex[1] = 0;
    memset(PeakIndex + 2,0,0x11);
    bVar4 = handle->uLightStart << 1;
    do
    {
        uVar5 = bVar4;
        bVar1 = *PeakCount;
        if (handle->uLightEnd * 2 < uVar5)
        {
            bVar4 = 0;
            if (bVar1 >= 2)
            {
                do
                {
                    uVar5 = bVar4;
                    bVar4 = bVar4 + 1;
                    bVar1 = PeakIndex[uVar5];
                    if ((u32)*PeakFirstCount < LightCountSmooth[bVar1])
                    {
                        *PeakFirstInd = bVar1;
                        *PeakFirstCount = (MS_U16)LightCountSmooth[bVar1];
                    }
                } while (bVar4 < *PeakCount);
                bVar4 = 0;
                while ( true )
                {
                    if ((u32)*PeakCount <= bVar4)
                        break;
                    bVar1 = PeakIndex[bVar4];
                    if ((bVar1 != *PeakFirstInd) && ((u32)*PeakSecondCount < LightCountSmooth[(short)bVar1]))
                    {
                        *PeakSecondInd = bVar1;
                        *PeakSecondCount = (MS_U16)LightCountSmooth[(short)bVar1];
                    }
                    bVar4 = bVar4 + 1;
                }
            }
            else
                (handle->sMultiLSAttr).bMultiLSDetected = MS_FALSE;
            (handle->sMultiLSAttr).uFisrtLSInd = *PeakFirstInd;
            (handle->sMultiLSAttr).uSecondLSInd = *PeakSecondInd;
            return MS_FALSE;
        }
        if (handle->u2CountThd <= LightCountSmooth[uVar5])
        {
            if (uVar5 == handle->uLightStart * 2)
            {
            LAB_00090a56:
                uVar2 = LightCountSmooth[uVar5 + 1];
            LAB_00090a6a:
                if (uVar2 <= LightCountSmooth[uVar5])
                {
                    PeakCheck[uVar5] = 1;
                    PeakIndex[bVar1] = bVar4;
                }
            }
            else
            {
                uVar2 = LightCountSmooth[uVar5 - 1];
                if (uVar5 == handle->uLightEnd << 1)
                    goto LAB_00090a6a;
                if (uVar2 <= LightCountSmooth[uVar5])
                    goto LAB_00090a56;
            }
            *PeakCount = bVar1 + PeakCheck[uVar5];
        }
        bVar4 = bVar4 + 1;
    } while ( true );
}

static MS_CAM_BOOL pAWB_MultiLS_CaliCcmCalc(cam_awb_handle_t *handle)
{
    s8 cVar1;
    s8 cVar2;
    MS_U32 MVar4;
    u32 uVar5;
    int iVar7;
    u32 uVar8;
    MS_U16 *pMVar9;
    MS_U32 UnitCCM[9];

    cVar1 = (handle->sMultiLSAttr).Bratio_Previous;
    UnitCCM[0] = 0x400;
    UnitCCM[1] = 0;
    UnitCCM[2] = 0;
    UnitCCM[3] = 0;
    UnitCCM[4] = 0x400;
    UnitCCM[5] = 0;
    UnitCCM[6] = 0;
    UnitCCM[7] = 0;
    cVar2 = (handle->sMultiLSAttr).Rratio_Current;
    uVar5 = (u32)cVar2;
    uVar8 = (u32)(handle->sMultiLSAttr).Bratio_Current;
    UnitCCM[8] = 0x400;
    handle->AwbOutputParameter->nMultiLS_CaliCCMUpdate = MS_FALSE;
    if ((handle->sMultiLSAttr).bApiCcmUpdate == MS_TRUE || uVar5 != (int)((handle->sMultiLSAttr).Rratio_Previous))
    {
        if ((int)uVar5 >= 1)
        {
            if ((int)uVar5 < 0)
                uVar5 = -uVar5;
            pMVar9 = (handle->sMultiLSAttr).u2CcmForHigh;
            for (iVar7 = 0; iVar7 < 3; iVar7++)
            {
                MVar4 = pAWB_Ccm_Inter(0,1,uVar5 & 0xff,0,100,UnitCCM[iVar7],(u32)*pMVar9);
                handle->AwbOutputParameter->nMultiLS_CaliCCM[iVar7] = (MS_U16)MVar4;
                pMVar9 = pMVar9 + 1;
            }
        }
        else if (uVar5 == 0)
        {
            handle->AwbOutputParameter->nMultiLS_CaliCCM[0] = 0x400;
            handle->AwbOutputParameter->nMultiLS_CaliCCM[1] = (short)cVar2;
            handle->AwbOutputParameter->nMultiLS_CaliCCM[2] = (short)cVar2;
        }
        else
        {
            if ((int)uVar5 < 0)
                uVar5 = -uVar5;
            pMVar9 = (handle->sMultiLSAttr).u2CcmForLow;
            for (iVar7 = 0; iVar7 < 3; iVar7++)
            {
                MVar4 = pAWB_Ccm_Inter(0,1,uVar5 & 0xff,0,100,UnitCCM[iVar7],(u32)*pMVar9);
                handle->AwbOutputParameter->nMultiLS_CaliCCM[iVar7] = (MS_U16)MVar4;
                pMVar9 = pMVar9 + 1;
            }
        }
        handle->AwbOutputParameter->nMultiLS_CaliCCMUpdate = MS_TRUE;
        if ((handle->sMultiLSAttr).bApiCcmUpdate != MS_TRUE)
            goto LAB_00092d3a;
    }
    else
    {
    LAB_00092d3a:
        if (uVar8 == (int)cVar1)
        {
            (handle->sMultiLSAttr).bApiCcmUpdate = MS_FALSE;
            return MS_FALSE;
        }
    }
    if ((int)uVar8 >= 1)
    {
        if ((int)uVar8 < 0)
            uVar8 = -uVar8;
        pMVar9 = (handle->sMultiLSAttr).u2CcmForHigh + 6;
        for (iVar7 = 6; iVar7 < 9; iVar7++)
        {
            MVar4 = pAWB_Ccm_Inter(0,1,uVar8 & 0xff,0,100,UnitCCM[iVar7],(u32)*pMVar9);
            handle->AwbOutputParameter->nMultiLS_CaliCCM[iVar7] = (MS_U16)MVar4;
            pMVar9 = pMVar9 + 1;
        }
    }
    else if (uVar8 != 0)
    {
        if ((int)uVar8 < 0)
            uVar8 = -uVar8;
        pMVar9 = (handle->sMultiLSAttr).u2CcmForLow + 6;
        for (iVar7 = 6; iVar7 < 9; iVar7++)
        {
            MVar4 = pAWB_Ccm_Inter(0,1,uVar8 & 0xff,0,100,UnitCCM[iVar7],(u32)*pMVar9);
            handle->AwbOutputParameter->nMultiLS_CaliCCM[iVar7] = (MS_U16)MVar4;
            pMVar9 = pMVar9 + 1;
        }
    }
    else
    {
        handle->AwbOutputParameter->nMultiLS_CaliCCM[6] = (MS_U16)UnitCCM[6];
        handle->AwbOutputParameter->nMultiLS_CaliCCM[7] = (MS_U16)UnitCCM[7];
        handle->AwbOutputParameter->nMultiLS_CaliCCM[8] = (MS_U16)UnitCCM[8];
    }
    handle->AwbOutputParameter->nMultiLS_CaliCCMUpdate = MS_TRUE;
    (handle->sMultiLSAttr).bApiCcmUpdate = MS_FALSE;
    return MS_FALSE;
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

static MS_S32 pAWB_SetSpecialCase(cam_awb_handle_t *handle, AWB_SPECIAL_CASE_S *pSpecialCase)
{
    memcpy(&handle->sSpecialCase, pSpecialCase, sizeof(AWB_SPECIAL_CASE_S));
    return 0;
}

static MS_S32 pAWB_GetSpecialCase(cam_awb_handle_t *handle, AWB_SPECIAL_CASE_S *pSpecialCase)
{
    memcpy(pSpecialCase, &handle->sSpecialCase, sizeof(AWB_SPECIAL_CASE_S));
    return 0;
}

static MS_S32 pAWB_GetSpecialCaseInfo(cam_awb_handle_t *handle, AWB_SPECIAL_CASE_INFO_S *pInfo)
{
    memcpy(pInfo, &handle->sSpecialCaseInfo, sizeof(AWB_SPECIAL_CASE_INFO_S));
    return 0;
}

void pAWB_CheckSpecialCaseCnt(cam_awb_handle_t *handle, MS_S32 nX, MS_S32 nY)
{
    MS_U8 c;
    MS_U8 z;

    for (c = 0; c < handle->sSpecialCase.u4CaseNum; c++)
    {
        AWB_SPECIAL_CASE_PARAM_S *pCase = &handle->sSpecialCase.stCase[c];

        for (z = 0; z < pCase->uGroup1_ZoneNum; z++)
        {
            MS_S32 nDiffX = nX - pCase->u2Group1_CenterX[z];
            MS_S32 nDiffY = nY - pCase->u2Group1_CenterY[z];
            MS_U32 nRadius = pCase->uGroup1_Radius[z] * pCase->uGroup1_Radius[z];

            if ((MS_U32)(nDiffX * nDiffX + nDiffY * nDiffY) <= nRadius)
            {
                handle->sSpecialCaseInfo.u4Group1Cnt[c]++;
                break;
            }
        }
        for (z = 0; z < pCase->uGroup2_ZoneNum; z++)
        {
            MS_S32 nDiffX = nX - pCase->u2Group2_CenterX[z];
            MS_S32 nDiffY = nY - pCase->u2Group2_CenterY[z];
            MS_U32 nRadius = pCase->uGroup2_Radius[z] * pCase->uGroup2_Radius[z];

            if ((MS_U32)(nDiffX * nDiffX + nDiffY * nDiffY) <= nRadius)
            {
                handle->sSpecialCaseInfo.u4Group2Cnt[c]++;
                break;
            }
        }
    }
}

static MS_S32 pAWB_SpecialCaseLut(MS_U8 uNodeNum, MS_S32 *pX, MS_S32 *pY, MS_S32 nValue, MS_S32 nDefault)
{
    INTP_LUT_P strLut;

    if (uNodeNum == 0)
        return nDefault;
    strLut.u2NumOfPoints = uNodeNum;
    strLut.i4Y = pY;
    strLut.i4X = pX;
    return Interp_LUT_P(strLut, nValue);
}

static MS_U32 pAWB_SpecialCaseCntRatio(cam_awb_handle_t *handle, MS_U32 nCnt)
{
    MS_U32 nTotal = handle->AwbInputParameter->HDRMode == 1 ? 11520 : 5760;
    MS_U32 nRatio = nCnt * 100;

    return nRatio < nTotal * 100 ? nRatio / nTotal : 100;
}

void pAWB_CheckSpecialCaseRatio(cam_awb_handle_t *handle)
{
    AWB_SPECIAL_CASE_INFO_S *pInfo = &handle->sSpecialCaseInfo;
    MS_S32 nBV = handle->AwbInputParameter->nBV;
    MS_U32 nRatio;
    MS_U32 nSmooth;
    MS_U8 c;
    MS_S32 i;

    for (c = 0; c < handle->sSpecialCase.u4CaseNum; c++)
    {
        AWB_SPECIAL_CASE_PARAM_S *pCase = &handle->sSpecialCase.stCase[c];

        pInfo->s4Group1CntRatio[c] = pAWB_SpecialCaseLut(pCase->uGroup1_CntLutNodeNum, pCase->s4Group1_CntLutX, pCase->s4Group1_CntLutY, pAWB_SpecialCaseCntRatio(handle, pInfo->u4Group1Cnt[c]), 100);
        pInfo->s4Group2CntRatio[c] = pAWB_SpecialCaseLut(pCase->uGroup2_CntLutNodeNum, pCase->s4Group2_CntLutX, pCase->s4Group2_CntLutY, pAWB_SpecialCaseCntRatio(handle, pInfo->u4Group2Cnt[c]), 100);
        pInfo->s4BvRatio[c] = pAWB_SpecialCaseLut(pCase->uBvLutNodeNum, pCase->s4BvLutX, pCase->s4BvLutY, nBV, 1024);
        nRatio = (MS_U32)(pInfo->s4Group1CntRatio[c] * pInfo->s4Group2CntRatio[c] * pInfo->s4BvRatio[c]) / 102400;
        nSmooth = (nRatio * 20 + handle->u4PreCaseRatio[c] * 80 + 50) / 100;
        if (handle->u4PreCaseRatio[c] == nSmooth)
        {
            if (nRatio > nSmooth)
                nSmooth++;
            else if (nRatio < nSmooth)
                nSmooth--;
        }
        handle->u4PreCaseRatio[c] = nSmooth;
        pInfo->u4CaseRatio[c] = nSmooth;
        for (i = 0; i < 10; i++)
        {
            if (pCase->eMode == AWB_SPECIAL_WEIGHTCTRL)
                pInfo->u2CaseWeight[c][i] = Interp(0, 100, 100, pCase->u2Weight[i], nSmooth);
            else
                pInfo->u2CaseWeight[c][i] = 100;
            if (c == 0)
                pInfo->u2SpecialWeight[i] = pInfo->u2CaseWeight[0][i];
            else
                pInfo->u2SpecialWeight[i] = pInfo->u2SpecialWeight[i] * pInfo->u2CaseWeight[c][i] / 100;
        }
    }
}

void pAWB_MixSpecialCasePreferGain(cam_awb_handle_t *handle, MS_U32 *pRgain, MS_U32 *pBgain)
{
    AWB_SPECIAL_CASE_INFO_S *pInfo = &handle->sSpecialCaseInfo;
    MS_U32 nCtRgain;
    MS_U32 nCtBgain;
    MS_U8 c;

    for (c = 0; c < handle->sSpecialCase.u4CaseNum; c++)
    {
        AWB_SPECIAL_CASE_PARAM_S *pCase = &handle->sSpecialCase.stCase[c];

        pInfo->u2SpecialRgain[c] = 0x400;
        pInfo->u2SpecialBgain[c] = 0x400;
        if (pCase->eMode == AWB_SPECIAL_PREFER_CT)
        {
            pAWB_ColorTempToGain(handle, pCase->u4PreferCT, &nCtRgain, &nCtBgain);
            pInfo->u2SpecialRgain[c] = nCtRgain;
            pInfo->u2SpecialBgain[c] = nCtBgain;
        }
        else if (pCase->eMode == AWB_SPECIAL_PREFER_GAIN)
        {
            pInfo->u2SpecialRgain[c] = pCase->u2PreferRgain;
            pInfo->u2SpecialBgain[c] = pCase->u2PreferBgain;
        }
        else
        {
            continue;
        }
        *pRgain = Interp(0, 100, *pRgain, pInfo->u2SpecialRgain[c], pInfo->u4CaseRatio[c]);
        *pBgain = Interp(0, 100, *pBgain, pInfo->u2SpecialBgain[c], pInfo->u4CaseRatio[c]);
    }
}

static MS_S32 pAWB_ColorTempToGain(cam_awb_handle_t *handle, MS_U32 nCT, MS_U32 *nCtRgain, MS_U32 *nCtBgain)
{
    u16 uVar1;
    u16 uVar2;
    int iVar3;
    MS_S32 MVar4;
    int iVar5;
    MS_U16 MVar6;
    u32 uVar7;
    MS_U16 MVar8;
    int iVar9;
    AWB_CT_CURVE *pAVar10;
    int iVar11;

    iVar3 = 0;
    do
    {
        if ((int)(u32)handle->uLightNum <= iVar3)
        {
LAB_00090ae8:
            MVar6 = 1;
            MVar4 = -1;
            MVar8 = 1;
LAB_00090b0c:
            *nCtRgain = MVar8;
            *nCtBgain = MVar6;
            return MVar4;
        }
        pAVar10 = handle->pCtCurve;
        uVar7 = (u32)pAVar10[iVar3].ColorTemp;
        if (uVar7 <= nCT)
        {
            if (iVar3 == 0)
            {
                MVar8 = pAVar10->Rgain;
                MVar6 = pAVar10->Bgain;
                MVar4 = 0;
                goto LAB_00090b0c;
            }
            iVar11 = pAVar10[iVar3 + -1].ColorTemp - uVar7;
            if (0 < iVar11)
            {
                uVar1 = pAVar10[iVar3].Rgain;
                iVar9 = nCT - uVar7;
                iVar5 = iVar9 * (pAVar10[iVar3 - 1].Rgain - uVar1) / iVar11;
                uVar2 = pAVar10[iVar3].Bgain;
                iVar5 = (u32)uVar1 + iVar5;
                if (iVar5 < 1)
                {
                    iVar5 = 1;
                }
                MVar8 = (MS_U16)iVar5;
                iVar3 = iVar9 * (pAVar10[iVar3 - 1].Bgain - uVar2) / iVar11;
                iVar3 = iVar3 + (u32)uVar2;
                MVar4 = 0;
                if (iVar3 < 1)
                {
                    iVar3 = 1;
                }
                MVar6 = (MS_U16)iVar3;
                goto LAB_00090b0c;
            }
            goto LAB_00090ae8;
        }
        iVar3 = iVar3 + 1;
    } while( true );
}

static MS_CAM_BOOL pAWB_isConverged(cam_awb_handle_t *handle)
{
    u32 uVar2;
    MS_U8 MVar3;
    cam_awb_handle_t *pcVar5;
    int uVar6;
    int uVar7;
    int uVar8;
    int uVar9;

    uVar7 = (handle->sCurGain).Rgain - handle->asLightGain[9].Rgain;
    if (uVar7 < 0)
        uVar7 = -uVar7;
    uVar6 = (handle->sCurGain).Bgain - handle->asLightGain[9].Bgain;
    if (uVar6 < 0)
        uVar6 = -uVar6;
    pcVar5 = handle;
    if (handle->uDbgLevel == 6)
    {
        CamOsPrintf("======== Frame:%lu =========\n", handle->u4SyncFrameCnt);
        pcVar5 = (cam_awb_handle_t *)(u32)(handle->sStabilizer).strParam.u2ForceTriGainThd;
        CamOsPrintf("[AWb Stblz] Enable:%d, GlbGainThd:%lu, CountThd:%lu, ForceTriGainThd:%lu\n", (handle->sStabilizer).strParam.bEnable, (handle->sStabilizer).strParam.u2GlbGainThd, (handle->sStabilizer).strParam.u2CountThd, pcVar5);
        CamOsPrintf("[AWb Stblz] RefGlb_Rgain:%lu, RefGlb_Bgain:%lu\n", (handle->sStabilizer).strInfo.RefGW.Rgain, (handle->sStabilizer).strInfo.RefGW.Bgain) ;
        CamOsPrintf("[AWb Stblz] CurGlb_Rgain:%lu, CurGlb_Bgain:%lu\n", (handle->sStabilizer).strInfo.CurGW.Rgain, (handle->sStabilizer).strInfo.CurGW.Bgain) ;
    }
    if (handle->IsStable == 1)
    {
        if ((handle->u2CnvgOutThd < uVar7) || (handle->u2CnvgOutThd < uVar6))
        {
            if ((handle->sStabilizer).strParam.bEnable == MS_TRUE)
            {
                uVar2 = (handle->sStabilizer).strInfo.CurGW.Rgain - (handle->sStabilizer).strInfo.RefGW.Rgain;
                uVar9 = abs((int)uVar2);
                uVar8 = (handle->sStabilizer).strInfo.CurGW.Bgain - (handle->sStabilizer).strInfo.RefGW.Bgain;
                if (uVar8 < 0)
                    uVar8 = -uVar8;
                if (handle->uDbgLevel == 6)
                    CamOsPrintf("[AWb Stblz] Diff_Rgain:%lu, Diff_Rgain:%lu\n", uVar9, uVar8);
                uVar2 = (handle->sStabilizer).strParam.u2GlbGainThd;
                if ((uVar9 <= uVar2) && (uVar8 <= uVar2))
                    goto LAB_000911e8;
                uVar2 = (handle->sStabilizer).strParam.u2ForceTriGainThd;
                if (((uVar2 < uVar7 || uVar2 < uVar6) && (uVar2 < uVar9 || uVar2 < uVar8)) || (handle->sStabilizer).strParam.u2CountThd < ++(handle->sStabilizer).strInfo.u2UnStbCnt)
                    goto LAB_00091204;
                MVar3 = 1;
            }
            else
            {
            LAB_00091204:
                MVar3 = 0;
            }
            handle->IsStable = MVar3;
            return handle->IsStable;
        }
    }
    else
    {
        if ((handle->u2CnvgThd < uVar7) || (handle->u2CnvgThd < uVar6))
            goto LAB_00091204;
    LAB_000911e8:
        handle->IsStable = 1;
    }
    (handle->sStabilizer).strInfo.u2UnStbCnt = 0;
    return handle->IsStable;
}

static MS_S32 pAWB_Process(cam_awb_handle_t *handle)
{
    u16 uVar1;
    u8 bVar2;
    MS_U16 MVar3;
    s8 cVar4;
    s64 lVar5;
    s8 cVar6;
    MS_S8 MVar7;
    int iVar8;
    int iVar10;
    u32 uVar11;
    MS_U16 *pMVar12;
    MS_U16 *pMVar13;
    MS_U32 MVar14;
    u32 uVar15;
    s8 cVar16;
    int iVar17;
    u32 uVar18;
    AWB_ALG_MODE AVar19;
    u32 uVar20;
    AWB_LIGHT_AREA *pAVar21;
    s8 cVar22;
    MS_U16 MVar23;
    u16 uVar24;
    u32 uVar25;
    MS_U32 MVar26;
    MS_U32 MVar27;
    AWB_ADV_MODE AVar28;

    MS_U16 (*paMVar29) [18];
    MS_U32 MVar30;
    u32 uVar31;
    MS_S8 MVar33;
    MS_U8 uSpeed;
    u8 bVar34;
    u32 uVar35;
    AWB_CT_CURVE *pAVar36;
    AWB_CT_CURVE *pAVar37;
    MS_U32 MVar38;
    u32 uVar39;
    MS_U16 (*paMVar40) [10];
    u32 uVar41;
    MS_U32 MVar42;
    MS_U16 *pMVar43;
    int iVar44;
    MS_U16 (*paMVar45) [18];
    MS_U32 MVar46;
    u32 uVar47;
    bool bVar48;
    bool bVar49;
    u64 uVar50;
    u64 uVar51;
    u8 local_7f;
    MS_U8 local_7e;
    MS_U8 local_7d;
    MS_U16 local_7c;
    MS_U16 local_7a;
    MS_U32 LightCountSmooth [19];
    MS_U32 uMixRgain;
    MS_U32 uMixBgain;
    (*handle->pAWB_SetDebugParam)(handle);
    if (handle->eAwbAlgMode == AWB_ALG_FOCUS)
    {
        uVar35 = (u32)handle->uLightNum;
        bVar2 = handle->uLightEnd;
        uVar18 = uVar35;
        for (bVar34 = handle->uLightStart; uVar25 = (u32)bVar34, uVar25 <= bVar2; bVar34 = bVar34 + 1)
        {
            uVar39 = handle->sLightCount[uVar25].u4Count;
            if (uVar39 >= handle->u2CountThd)
            {
                uVar39 = uVar39 * handle->AwbWpWeight[uVar25];
                handle->u4ChkWpWeight[uVar25] = uVar39;
                uVar47 = uVar25;
                if ((uVar18 < uVar35) && (uVar47 = uVar18, handle->u4ChkWpWeight[uVar18] <= uVar39 && uVar39 - handle->u4ChkWpWeight[uVar18] != 0))
                    uVar47 = uVar25;
            }
            else
            {
                handle->u4ChkWpWeight[uVar25] = 0;
                uVar47 = uVar18;
            }
            uVar18 = uVar47;
        }
        if ((uVar35 != uVar18) && (uVar25 = (u32)handle->uRefWPInd, uVar18 != uVar25))
        {
            if (uVar18 >= 3)
            {
                iVar17 = uVar18 - uVar25;
                if (iVar17 < 0)
                    iVar17 = -iVar17;
                uVar39 = (iVar17 == 1) ? 100 : 800;
            }
            else
                uVar39 = 800;
            uVar25 = ((u32)(handle->u4ChkWpWeight[uVar18] * 100) / (u32)(handle->u4ChkWpWeight[uVar25] + 1));
            if (uVar39 < uVar25)
                handle->uRefWPStableCount = handle->uRefWPStableCount + 1;
            if ((10 < handle->uRefWPStableCount) && (uVar39 < uVar25))
            {
                handle->uRefWPInd = (MS_U8)uVar18;
                for (uVar18 = 0; uVar25 = uVar18 & 0xff, (int)uVar18 <= (int)(uVar35 - 1); uVar18 = uVar18 + 1)
                {
                    if ((uVar25 < handle->uLightStart) || (handle->uLightEnd < uVar25))
                    {
                        handle->AwbDynamicCTWeight[1][uVar18] = 10;
                    }
                    else if (handle->uRefWPInd != uVar25)
                    {
                        iVar17 = uVar18 - handle->uRefWPInd;
                        if (iVar17 < 0)
                            iVar17 = -iVar17;
                        if (iVar17 != 1)
                        {
                            MVar23 = (iVar17 == 2) ? 0x14 : 10;
                            handle->AwbDynamicCTWeight[1][uVar18] = MVar23;
                        }
                        else
                            handle->AwbDynamicCTWeight[1][uVar18] = 100;
                    }
                    else
                        handle->AwbDynamicCTWeight[1][uVar18] = 200;
                }
                handle->uRefWPStableCount = 0;
            }
        }
        memset(LightCountSmooth,0,0x4c);
        local_7f = 0;
        local_7c = 0;
        local_7a = 0;
        local_7e = 19;
        local_7d = 19;
        if ((handle->sMultiLSAttr).bEnable == MS_TRUE)
        {
            uVar18 = (u32)handle->uLightEnd;
            uVar25 = (u32)handle->uLightStart;
            for (uVar35 = (uVar25 & 0x7f) << 1; uVar35 <= uVar18 * 2; uVar35 = uVar35 + 1 & 0xff)
            {
                if (uVar25 * 2 == uVar35)
                {
                    MVar26 = handle->sLightCountHighPre[uVar25 * 2].u4Count;
                    MVar27 = handle->sLightCountHighPre[uVar35 + 1].u4Count;
                LAB_00093158:
                    uVar39 = (MVar26 * 9 + MVar27) * 2;
                }
                else
                {
                    if (uVar35 == uVar18 * 2)
                    {
                        MVar26 = handle->sLightCountHighPre[uVar18 * 2].u4Count;
                        MVar27 = handle->sLightCountHighPre[uVar18 * 2 - 1].u4Count;
                        goto LAB_00093158;
                    }
                    uVar39 = handle->sLightCountHighPre[uVar35].u4Count * 0x12 + handle->sLightCountHighPre[uVar35 - 1].u4Count + handle->sLightCountHighPre[uVar35 + 1].u4Count;
                }
                LightCountSmooth[(short)uVar35] = uVar39 / 0x14;
            }
            pAWB_MultiLS_PeakCheck (handle,LightCountSmooth,&local_7f,&local_7e,&local_7d,&local_7c,&local_7a);
            if (local_7f < 2)
                goto LAB_000932e6;
            uVar18 = ((u32)((u32)local_7c) / (u32)((u32)local_7a));
            if ((u32)(handle->sMultiLSAttr).uSensitive >= (uVar18 & 0xffff))
            {
                bVar34 = handle->uRefWPInd;
                uVar25 = (u32)bVar34;
                (handle->sMultiLSAttr).bMultiLSDetected = MS_TRUE;
                bVar2 = (handle->sMultiLSAttr).uFisrtLSInd;
                cVar6 = bVar34 * 2;
                pAVar36 = handle->pCtCurve;
                bVar34 = (handle->sMultiLSAttr).uSecondLSInd;
                uVar47 = (u32)(s8)(cVar6 - bVar2);
                uVar35 = (u32)(s8)(cVar6 - bVar34);
                uVar39 = (u32)pAVar36[handle->uLightStart].Rgain - (u32)pAVar36[handle->uLightEnd].Rgain;
                uVar18 = (int)uVar39 >> 0x1f;
                iVar10 = (uVar39 ^ uVar18) - uVar18;
                iVar17 = (u32)pAVar36[handle->uLightStart].Bgain - (u32)pAVar36[handle->uLightEnd].Bgain;
                if (iVar17 < 0)
                    iVar17 = -iVar17;
                if ((int)uVar47 >= 0)
                {
                    if ((uVar47 == 0) || ((int)uVar35 < 1))
                        goto LAB_000931d0;
                    uVar25 = (u32)(bVar2 >> 1);
                    bVar2 = bVar34;
                LAB_000931bc:
                    pAVar37 = pAVar36 + uVar25;
                    pAVar36 = pAVar36 + (bVar2 >> 1);
                    iVar44 = 100;
                    iVar8 = (u32)pAVar37->Rgain - (u32)pAVar36->Rgain;
                    if (iVar8 < 0)
                        iVar8 = -iVar8;
                LAB_00093082:
                    iVar8 = ((int)(iVar44 * iVar8) / (int)(iVar10));
                    iVar10 = (u32)pAVar37->Bgain - (u32)pAVar36->Bgain;
                    if (iVar10 < 0)
                        iVar10 = -iVar10;
                    iVar44 = iVar44 * iVar10;
                LAB_00093256:
                    iVar17 = ((int)(iVar44) / (int)(iVar17));
                }
                else
                {
                    if ((int)uVar35 < 0)
                    {
                        pAVar37 = pAVar36 + (bVar2 >> 1);
                        pAVar36 = pAVar36 + (bVar34 >> 1);
                        iVar44 = -100;
                        iVar8 = (u32)pAVar37->Rgain - (u32)pAVar36->Rgain;
                        if (iVar8 < 0)
                            iVar8 = -iVar8;
                        goto LAB_00093082;
                    }
                LAB_000931d0:
                    if ((int)uVar35 < 0)
                        uVar35 = -uVar35;
                    uVar18 = (uVar47 ^ (int)uVar47 >> 0x1f) - ((int)uVar47 >> 0x1f) & 0xff;
                    if (uVar18 < (uVar35 & 0xff))
                    {
                        bVar49 = bVar2 < bVar34;
                        bVar48 = bVar2 == bVar34;
                        bVar2 = bVar34;
                        if (bVar49)
                        {
                        LAB_000931fe:
                            pAVar37 = pAVar36 + (bVar2 >> 1);
                            iVar44 = -100;
                            iVar8 = (u32)pAVar36[uVar25].Rgain - (u32)pAVar37->Rgain;
                            if (iVar8 < 0)
                                iVar8 = -iVar8;
                        }
                        else
                        {
                            if (bVar48)
                                goto LAB_000932d6;
                            pAVar37 = pAVar36 + (bVar34 >> 1);
                            iVar44 = 100;
                            iVar8 = (u32)pAVar36[uVar25].Rgain - (u32)pAVar37->Rgain;
                            if (iVar8 < 0)
                                iVar8 = -iVar8;
                        }
                        iVar8 = ((int)(iVar44 * iVar8) / (int)(iVar10));
                        iVar10 = (u32)pAVar36[uVar25].Bgain - (u32)pAVar37->Bgain;
                        if (iVar10 < 0)
                            iVar10 = -iVar10;
                        iVar44 = iVar44 * iVar10;
                        goto LAB_00093256;
                    }
                    if (uVar18 != (uVar35 & 0xff))
                    {
                        if (bVar2 >= bVar34 && bVar2 != bVar34)
                            goto LAB_000931fe;
                        if (bVar2 < bVar34)
                            goto LAB_000931bc;
                    }
                LAB_000932d6:
                    iVar17 = 0;
                    iVar8 = iVar17;
                }
                uVar18 = (u32)(handle->sMultiLSAttr).uCaliStrength;
                MVar33 = (MS_S8)((int)(uVar18 * iVar8) / 100);
                MVar7 = (MS_S8)((int)(uVar18 * iVar17) / 100);
            }
            else
            {
                MVar7 = 0;
                MVar33 = 0;
                (handle->sMultiLSAttr).bMultiLSDetected = MS_FALSE;
            }
            (handle->sMultiLSAttr).Rratio_Target = MVar33;
            (handle->sMultiLSAttr).Bratio_Target = MVar7;
        }
        else
        {
        LAB_000932e6:
            (handle->sMultiLSAttr).Rratio_Target = 0;
            (handle->sMultiLSAttr).Bratio_Target = 0;
        }
        cVar6 = (handle->sMultiLSAttr).Rratio_Current;
        iVar17 = (int)cVar6;
        cVar16 = (handle->sMultiLSAttr).Rratio_Target;
        iVar44 = (int)cVar16;
        cVar4 = (handle->sMultiLSAttr).Bratio_Current;
        iVar10 = (int)cVar4;
        cVar22 = (handle->sMultiLSAttr).Bratio_Target;
        iVar8 = (int)cVar22;
        (handle->sMultiLSAttr).Rratio_Previous = cVar6;
        (handle->sMultiLSAttr).Bratio_Previous = cVar4;
        if (iVar44 < iVar17)
        {
            if (2 < iVar17 - iVar44)
                cVar16 = cVar6 + -3;
        }
        else if (2 < iVar44 - iVar17)
            cVar16 = cVar6 + 3;
        if (iVar8 >= iVar10)
        {
            if (2 < iVar8 - iVar10)
                cVar22 = cVar4 + 3;
        }
        else if (2 < iVar10 - iVar8)
            cVar22 = cVar4 + -3;
        (handle->sMultiLSAttr).Bratio_Current = cVar22;
        (handle->sMultiLSAttr).Rratio_Current = cVar16;
        pAWB_MultiLS_CaliCcmCalc(handle);
        if (handle->uDbgLevel == 3)
        {
            CamOsPrintf("====[AWB_%04d][%s](S)====\n", handle->u4SyncFrameCnt, "pAWB_MultiLS_Check");
            CamOsPrintf("WPInd = %d\n", (u32)handle->uRefWPInd << 1);
            CamOsPrintf("(PeakFirstInd, PeakFirstCount) = (%d, %d)\n", local_7e, local_7c);
            CamOsPrintf("(PeakSecondInd, PeakSecondCount) = (%d, %d)\n", local_7d, local_7a);
            CamOsPrintf("(TarRratio, TarBratio) = (%d, %d)\n", (int)(handle->sMultiLSAttr).Rratio_Target, (int)(handle->sMultiLSAttr).Bratio_Target);
            CamOsPrintf("(CurRratio, CurBratio) = (%d, %d)\n", (int)(handle->sMultiLSAttr).Rratio_Current, (int)(handle->sMultiLSAttr).Bratio_Current);
            CamOsPrintf("====[AWB_%04d][%s](E)====\n", handle->u4SyncFrameCnt, "pAWB_MultiLS_Check");
        }
    }
    paMVar40 = handle->AwbDynamicCTWeight;
    paMVar45 = handle->AwbLvWeight;
    handle->uPreLightFirst = handle->uLightFirst;
    handle->uPreLightSecond = handle->uLightSecond;
    for (uVar18 = 0; uVar35 = (u32)handle->uLightNum, uVar18 < uVar35; uVar18 = uVar18 + 1)
    {
        MVar26 = handle->sLightCount[uVar18].u4SumR;
        uVar35 = 0;
        if (MVar26 == 0)
            MVar26 = 1;
        handle->sLightCount[uVar18].u4SumR = MVar26;
        MVar26 = handle->sLightCount[uVar18].u4SumG;
        if (MVar26 == 0)
            MVar26 = 1;
        handle->sLightCount[uVar18].u4SumG = MVar26;
        MVar26 = handle->sLightCount[uVar18].u4SumB;
        if (MVar26 == 0)
            MVar26 = 1;
        handle->sLightCount[uVar18].u4SumB = MVar26;
        if (handle->sLightCount[uVar18].u4Count < (u32)handle->u2CountThd)
        {
            handle->sLightCount[uVar18].u4Weight = 0;
            handle->sLightCount[uVar18].u4FinalWeight = 0;
        }
        else
        {
            uVar25 = handle->u4LvValue;
            iVar17 = 0;
            paMVar29 = paMVar45;
            do
            {
                iVar17 = iVar17 + 1;
                if (uVar35 < (*paMVar29)[0])
                    uVar35 = (u32)(*paMVar29)[0];
                paMVar29 = (MS_U16 (*) [18])(*paMVar29 + 1);
            } while (iVar17 != 0x12);
            if (uVar25 < 0xaa)
            {
                uVar47 = uVar25 % 10;
                uVar39 = (u32)handle->AwbLvWeight[uVar18][uVar25 / 10];
                if (uVar47 != 0)
                {
                    uVar11 = (u32)handle->AwbLvWeight[uVar18][uVar25 / 10 + 1];
                    uVar25 = (int)(uVar47 * (uVar11 - uVar39)) / 10 + uVar39;
                    if ((int)uVar25 < 0)
                    {
                        CamOsPrintf("[%s] - pointnum = %03u, weight1 = %03u, weight2 = %03u, final weight = %03u\n", "pAWB_GetLightWeight", uVar47, uVar39, uVar11, uVar25);
                        uVar39 = 0;
                    }
                    else if ((int)uVar35 < (int)uVar25)
                    {
                        CamOsPrintf("[%s] - pointnum = %03u, weight1 = %03u, weight2 = %03u, final weight = %03u\n", "pAWB_GetLightWeight", uVar47, uVar39, uVar11, uVar25);
                        uVar39 = uVar35;
                    }
                    else
                        uVar39 = uVar25 & 0xffff;
                }
            }
            else
                uVar39 = (u32)(*paMVar45)[0x11];
            if (handle->eAwbAlgMode == AWB_ALG_FOCUS)
            {
                uVar35 = (u32)handle->uSpeed;
                MVar26 = (MS_U32)paMVar40[1][0];
                if (uVar35 < 100)
                    MVar26 = ((u32)((u64)((100 - uVar35) * (u32)(*paMVar40)[0] + uVar35 * MVar26) * 0x51eb851f >> 0x20) & 0x1fffff) >> 5;
                (*paMVar40)[0] = (MS_U16)MVar26;
                uVar39 = (uVar39 * handle->sLightCount[uVar18].u4RegionCount) / 100;
            }
            else
            {
                MVar26 = handle->sLightCount[uVar18].u4RegionCount;
                handle->sLightCount[uVar18].u4FinalWeight = uVar39;
            }
            handle->sLightCount[uVar18].u4Weight = (uVar39 * MVar26) / 100;
        }
        if (handle->sSpecialCase.u4CaseNum != 0)
        {
            handle->sLightCount[uVar18].u4FinalWeight = handle->sSpecialCaseInfo.u2SpecialWeight[uVar18] * handle->sLightCount[uVar18].u4FinalWeight / 100;
            handle->sLightCount[uVar18].u4Weight = handle->sSpecialCaseInfo.u2SpecialWeight[uVar18] * handle->sLightCount[uVar18].u4Weight / 100;
        }
        paMVar40 = (MS_U16 (*) [10])(*paMVar40 + 1);
        paMVar45 = paMVar45 + 1;
    }
    uVar18 = uVar35;
    for (uVar25 = 0; uVar35 != uVar25; uVar25 = uVar25 + 1)
    {
        uVar47 = handle->sLightCount[uVar25].u4Weight;
        uVar39 = uVar18;
        if (((uVar47 != 0) && (uVar39 = uVar25, uVar18 < uVar35)) && (uVar39 = uVar18, handle->sLightCount[uVar18].u4Weight < uVar47))
            uVar39 = uVar25;
        uVar18 = uVar39;
    }
    uVar25 = uVar35;
    for (uVar39 = 0; uVar35 != uVar39; uVar39 = uVar39 + 1)
    {
        uVar11 = handle->sLightCount[uVar39].u4Weight;
        uVar47 = uVar25;
        if (((uVar11 != 0) && (uVar18 != uVar39)) && ((uVar47 = uVar39, uVar25 < uVar35 && (uVar47 = uVar25, handle->sLightCount[uVar25].u4Weight < uVar11))))
            uVar47 = uVar39;
        uVar25 = uVar47;
    }
    uVar39 = uVar35;
    for (uVar47 = 0; uVar35 != uVar47; uVar47 = uVar47 + 1)
    {
        uVar41 = handle->sLightCount[uVar47].u4Weight;
        uVar11 = uVar39;
        if (((uVar41 != 0) && (uVar18 != uVar47)) && ((uVar25 != uVar47 && ((uVar11 = uVar47, uVar39 < uVar35 && (uVar11 = uVar39, handle->sLightCount[uVar39].u4Weight < uVar41))))))
            uVar11 = uVar47;
        uVar39 = uVar11;
    }
    handle->uLightFirst = (MS_U8)uVar18;
    handle->uLightSecond = (MS_U8)uVar25;
    handle->uLightThird = (MS_U8)uVar39;
    if ((handle->eAwbAdvMode == AWB_ADV_ADVANCE) && (handle->bEnableUserArea != MS_FALSE))
    {
        iVar17 = 0;
        bVar48 = false;
        do
        {
            if (handle->AwbLightUserParam[iVar17].bEnable != 0)
            {
                MVar26 = handle->sUserCount[iVar17].u4SumR;
                if (MVar26 == 0)
                    MVar26 = 1;
                handle->sUserCount[iVar17].u4SumR = MVar26;
                MVar26 = handle->sUserCount[iVar17].u4SumG;
                if (MVar26 == 0)
                    MVar26 = 1;
                handle->sUserCount[iVar17].u4SumG = MVar26;
                MVar26 = handle->sUserCount[iVar17].u4SumB;
                if (MVar26 == 0)
                    MVar26 = 1;
                handle->sUserCount[iVar17].u4SumB = MVar26;
                if (handle->sUserCount[iVar17].u4Count < (u32)handle->u2CountThd)
                {
                    handle->sUserCount[iVar17].u4Weight = 0;
                }
                else
                {
                    bVar48 = true;
                    handle->sUserCount[iVar17].u4Weight = handle->sUserCount[iVar17].u4RegionCount;
                }
            }
            iVar17++;
        } while (iVar17 != 4);
        if (!bVar48)
            goto LAB_0009340c;
        uVar25 = 0;
        uVar35 = 4;
        do
        {
            uVar39 = handle->sUserCount[uVar25].u4Weight;
            uVar18 = uVar35;
            if (((uVar39 != 0) && (uVar18 = uVar25 & 0xff, uVar35 != 4)) && (uVar18 = uVar35, handle->sUserCount[uVar35].u4Weight < uVar39))
                uVar18 = uVar25 & 0xff;
            uVar25 = uVar25 + 1;
            uVar35 = uVar18;
        } while (uVar25 != 4);
    }
    else
    {
    LAB_0009340c:
        uVar18 = 4;
    }
    handle->uUserLightFirst = (MS_U8)uVar18;
    (*handle->pAWB_GetDebugLevel)(handle);
    uVar51 = 0;
    MVar38 = (handle->sTotalCount).u4SumB;
    uVar24 = handle->pCtCurve[3].Rgain;
    uVar1 = handle->pCtCurve[3].Bgain;
    MVar26 = handle->u4SyncFrameCnt;
    LightCountSmooth[0] = 0;
    LightCountSmooth[1] = 0;
    MVar27 = handle->u4InitFrameCnt;
    uVar18 = (handle->sTotalCount).u4Count;
    uVar35 = (handle->sTotalCount).u4SumG + (uVar18 >> 1);
    uVar25 = uVar35 >> 0x16;
    iVar17 = uVar35 * 0x400;
    uVar50 = CamOsMathDivU64((((u64)(u32)(uVar25) << 32) | (u32)(iVar17)), (u64)((handle->sTotalCount).u4SumR + (uVar18 >> 1)), (u64 *)LightCountSmooth);
    (handle->sStabilizer).strInfo.CurGW.Rgain = (MS_U32)uVar50;
    uVar50 = CamOsMathDivU64((((u64)(u32)(uVar25) << 32) | (u32)(iVar17)),(u64)(MVar38 + (uVar18 >> 1)), (u64 *)LightCountSmooth);
    uVar18 = (u32)uVar50;
    AVar19 = handle->eAwbAlgMode;
    uVar35 = (handle->sStabilizer).strInfo.CurGW.Rgain;
    (handle->sStabilizer).strInfo.CurGW.Bgain = uVar18;
    handle->asLightGain[6].Rgain = uVar35;
    handle->asLightGain[6].Bgain = uVar18;
    if (AVar19 != AWB_ALG_GRAYWORLD)
    {
        uVar18 = (u32)handle->uLightFirst;
        if (uVar18 < handle->uLightNum)
        {
            LightCountSmooth[0] = 0;
            LightCountSmooth[1] = 0;
            if (AVar19 == AWB_ALG_BALANCE)
            {
                uVar50 = 0;
                lVar5 = 0;
                for (bVar34 = handle->uLightStart; uVar18 = (u32)bVar34, uVar18 <= handle->uLightEnd; bVar34 = bVar34 + 1)
                {
                    uVar25 = handle->sLightCount[uVar18].u4RegionCount;
                    uVar35 = handle->sLightCount[uVar18].u4FinalWeight;
                    uVar51 = (u64)(handle->sLightCount[uVar18].u4SumR + (uVar25 >> 1)) * (u64)uVar35 + uVar51;
                    lVar5 = (u64)(handle->sLightCount[uVar18].u4SumG + (uVar25 >> 1)) * (u64)uVar35 + lVar5;
                    uVar50 = (u64)(handle->sLightCount[uVar18].u4SumB + (uVar25 >> 1)) * (u64)uVar35 + uVar50;
                }
                if (lVar5 == 0)
                    lVar5 = 1;
                if (uVar51 == 0)
                    uVar51 = 1;
                uVar51 = CamOsMathDivU64(lVar5 << 10,uVar51,(u64 *)LightCountSmooth);
                uVar18 = (u32)uVar51;
                if (uVar50 == 0)
                    uVar50 = 1;
                uVar51 = CamOsMathDivU64(lVar5 << 10,uVar50,(u64 *)LightCountSmooth);
                uVar25 = (u32)uVar51;
            }
            else
            {
                uVar35 = handle->sLightCount[uVar18].u4RegionCount;
                MVar46 = handle->sLightCount[uVar18].u4SumB;
                uVar25 = handle->sLightCount[uVar18].u4SumG + (uVar35 >> 1);
                uVar39 = uVar25 >> 0x16;
                iVar17 = uVar25 * 0x400;
                uVar51 = CamOsMathDivU64((((u64)(u32)(uVar39) << 32) | (u32)(iVar17)), (u64)(handle->sLightCount[uVar18].u4SumR + (uVar35 >> 1)), (u64 *)LightCountSmooth);
                MVar38 = (MS_U32)uVar51;
                uVar51 = CamOsMathDivU64((((u64)(u32)(uVar39) << 32) | (u32)(iVar17)),(u64)(MVar46 + (uVar35 >> 1)), (u64 *)LightCountSmooth);
                MVar46 = (MS_U32)uVar51;
                uVar18 = (u32)handle->uLightSecond;
                bVar34 = handle->uLightNum;
                handle->asLightGain[0].Rgain = MVar38;
                handle->asLightGain[0].Bgain = MVar46;
                if (uVar18 < bVar34)
                {
                    uVar35 = handle->sLightCount[uVar18].u4RegionCount;
                    MVar14 = handle->sLightCount[uVar18].u4SumB;
                    uVar25 = handle->sLightCount[uVar18].u4SumG + (uVar35 >> 1);
                    uVar39 = uVar25 >> 0x16;
                    iVar17 = uVar25 * 0x400;
                    uVar51 = CamOsMathDivU64((((u64)(u32)(uVar39) << 32) | (u32)(iVar17)), (u64)(handle->sLightCount[uVar18].u4SumR + (uVar35 >> 1)), (u64 *)LightCountSmooth);
                    uVar50 = CamOsMathDivU64((((u64)(u32)(uVar39) << 32) | (u32)(iVar17)),(u64)(MVar14 + (uVar35 >> 1)), (u64 *)LightCountSmooth);
                    handle->asLightGain[1].Rgain = (MS_U32)uVar51;
                    handle->asLightGain[1].Bgain = (MS_U32)uVar50;
                    MVar14 = (MS_U32)uVar51;
                    MVar42 = (MS_U32)uVar50;
                }
                else
                {
                    handle->asLightGain[1].Rgain = MVar38;
                    handle->asLightGain[1].Bgain = MVar46;
                    MVar14 = MVar38;
                    MVar42 = MVar46;
                }
                uVar35 = (u32)handle->uLightFirst;
                pMVar12 = (MS_U16 *)(u32)handle->uLightSecond;
                MVar30 = handle->sLightCount[uVar35].u4Weight;
                uVar39 = handle->sLightCount[(int)pMVar12].u4Weight;
                uVar18 = ((u32)(MVar30 * MVar38 + MVar14 * uVar39) / (u32)(MVar30 + uVar39));
                uVar25 = ((u32)(MVar30 * MVar46 + MVar42 * uVar39) / (u32)(MVar30 + uVar39));
                handle->asLightGain[3].Rgain = uVar18;
                handle->asLightGain[3].Bgain = uVar25;
                if ((uVar39 != 0) && (uVar35 != 0))
                {
                    bVar34 = handle->uLightNum;
                    pMVar13 = (MS_U16 *)((int)(u32)bVar34 + -1);
                    if ((int)uVar35 < (int)pMVar13)
                    {
                        pMVar43 = (MS_U16 *)(u32)handle->uLightThird;
                        pMVar13 = (MS_U16 *)(uVar35 + 1);
                        if (((pMVar43 == pMVar13) && (pMVar12 == (MS_U16 *)(uVar35 - 1))) || ((pMVar43 == (MS_U16 *)(uVar35 - 1) && (pMVar12 == pMVar13))))
                        {
                            MVar38 = handle->sLightCount[(int)pMVar43].u4Weight;
                            pMVar12 = (MS_U16 *)((u32)(MVar38 * 100) / (u32)(uVar39));
                            pMVar13 = (MS_U16 *)(u32)handle->uMixThirdThd;
                            if (((pMVar13 < pMVar12) && (pMVar43 < (MS_U16 *)(u32)bVar34)) && (MVar38 != 0))
                            {
                                uVar35 = handle->sLightCount[(int)pMVar43].u4Count;
                                MVar38 = handle->sLightCount[(int)pMVar43].u4SumB;
                                uVar39 = handle->sLightCount[(int)pMVar43].u4SumG + (uVar35 >> 1);
                                uVar47 = uVar39 >> 0x16;
                                iVar17 = uVar39 * 0x400;
                                uVar51 = CamOsMathDivU64((((u64)(u32)(uVar47) << 32) | (u32)(iVar17)), (u64) (handle->sLightCount[(int)pMVar43].u4SumR + (uVar35 >> 1)), (u64 *)LightCountSmooth);
                                uVar50 = CamOsMathDivU64((((u64)(u32)(uVar47) << 32) | (u32)(iVar17)),(u64)(MVar38 + (uVar35 >> 1)) ,(u64 *)LightCountSmooth);
                                iVar17 = handle->sLightCount[handle->uLightFirst].u4Weight + handle->sLightCount[handle->uLightSecond].u4Weight;
                                MVar38 = handle->sLightCount[handle->uLightThird].u4Weight;
                                uVar18 = ((u32)(iVar17 * uVar18 + (int)uVar51 * MVar38) / (u32)(iVar17 + MVar38));
                                uVar25 = ((u32)(iVar17 * uVar25 + (int)uVar50 * MVar38) / (u32)(iVar17 + MVar38));
                            }
                        }
                    }
                }
            }
            bVar34 = handle->uLightFirst;
            pMVar12 = (MS_U16 *)handle->u4LvValue;
            handle->asLightGain[6].Rgain = uVar18;
            handle->asLightGain[6].Bgain = uVar25;
            pAWB_GetWeight(handle, handle->AwbDefaultGainPercent[bVar34], handle->u4LvValue, &local_7a);
            if ((MS_U16 *)(u32)handle->uLightSecond < (MS_U16 *)(u32)handle->uLightNum)
                pAWB_GetWeight(handle, handle->AwbDefaultGainPercent[handle->uLightSecond], handle->u4LvValue, (MS_U16 *)LightCountSmooth);
            uVar39 = (u32)local_7a;
            uVar35 = (uVar18 * (100 - uVar39) + uVar39 * uVar24) / 100;
            bVar34 = handle->uLightFirst;
            local_7a = 0;
            LightCountSmooth[0] = LightCountSmooth[0] & 0xffff0000;
            uVar18 = (uVar25 * (100 - uVar39) + uVar39 * uVar1) / 100;
            pMVar13 = (MS_U16 *)handle->u4LvValue;
            handle->asLightGain[2].Rgain = uVar35;
            handle->asLightGain[2].Bgain = uVar18;
            pAWB_GetWeight(handle, handle->AwbPreferenceRGain[bVar34], handle->u4LvValue, &local_7a);
            if ((MS_U16 *)(u32)handle->uLightSecond < (MS_U16 *)(u32)handle->uLightNum)
                pAWB_GetWeight(handle, handle->AwbPreferenceRGain[handle->uLightSecond], handle->u4LvValue, (MS_U16 *)LightCountSmooth);
            bVar34 = handle->uLightFirst;
            MVar38 = handle->sLightCount[bVar34].u4Weight;
            MVar46 = handle->sLightCount[handle->uLightSecond].u4Weight;
            uVar39 = MVar38 + MVar46;
            uVar25 = ((u32)(MVar38 * 100) / (u32)(uVar39));
            uVar47 = (u32)local_7a;
            uVar39 = ((u32)(MVar46 * 100) / (u32)(uVar39));
            uVar25 = (LightCountSmooth[0] & 0xffff) * uVar39 + uVar25 * uVar47;
            pMVar13 = (MS_U16 *)(((u32)((u64)uVar25 * 0x51eb851f >> 0x20) & 0x1fffff) >> 5);
            if (pMVar13 != (MS_U16 *)(void *)0x00064)
                uVar35 = ((uVar25 / 100 & 0xffff) * uVar35) / 100;
            pAWB_GetWeight(handle, handle->AwbPreferenceBGain[bVar34], handle->u4LvValue, &local_7a);
            if ((MS_U16 *)(u32)handle->uLightSecond < (MS_U16 *)(u32)handle->uLightNum)
                pAWB_GetWeight(handle, handle->AwbPreferenceBGain[handle->uLightSecond], handle->u4LvValue, (MS_U16 *)LightCountSmooth);
            MVar38 = handle->sLightCount[handle->uLightFirst].u4Weight;
            MVar46 = handle->sLightCount[handle->uLightSecond].u4Weight;
            uVar39 = MVar38 + MVar46;
            uVar25 = ((u32)(MVar38 * 100) / (u32)(uVar39));
            uVar47 = (u32)local_7a;
            uVar39 = ((u32)(MVar46 * 100) / (u32)(uVar39));
            uVar25 = (LightCountSmooth[0] & 0xffff) * uVar39 + uVar25 * uVar47;
            AVar28 = handle->eAwbAdvMode;
            if (((u32)((u64)uVar25 * 0x51eb851f >> 0x20) & 0x1fffff) >> 5 != 100)
                uVar18 = (uVar18 * (uVar25 / 100 & 0xffff)) / 100;
            handle->asLightGain[4].Rgain = uVar35;
            handle->asLightGain[4].Bgain = uVar18;
            if (((AVar28 == AWB_ADV_ADVANCE) && (handle->bEnableUserArea != MS_FALSE)) && (uVar25 = (u32)handle->uUserLightFirst, uVar25 < 4))
            {
                LightCountSmooth[0] = 0;
                LightCountSmooth[1] = 0;
                uVar47 = handle->sUserCount[uVar25].u4SumR;
                uVar39 = handle->sUserCount[uVar25].u4SumG;
                uVar25 = handle->sUserCount[uVar25].u4SumB;
                if (((uVar47 != 0) && (uVar39 != 0)) && (uVar25 != 0))
                {
                    uVar51 = CamOsMathDivU64((((u64)(u32)(uVar39 >> 0x16) << 32) | (u32)(uVar39 << 10)),(u64)uVar47, (u64 *)LightCountSmooth);
                    uVar50 = CamOsMathDivU64((((u64)(u32)(uVar39 >> 0x16) << 32) | (u32)(uVar39 << 10)),(u64)uVar25, (u64 *)LightCountSmooth);
                    uVar24 = (short)handle->sLightCount[handle->uLightFirst].u4Weight + (short)handle->sLightCount[handle->uLightSecond].u4Weight;
                    uVar47 = (u32)(u16)handle->sUserCount[handle->uUserLightFirst].u4Weight;
                    uVar39 = uVar47 + uVar24;
                    uVar25 = ((u32)((u32)uVar24 * 100) / (u32)(uVar39));
                    uVar39 = ((u32)(uVar47 * 100) / (u32)(uVar39));
                    uVar35 = (uVar35 * uVar25 + uVar39 * (int)uVar51) / 100;
                    uVar18 = (uVar18 * uVar25 + (int)uVar50 * uVar39) / 100;
                    handle->asLightGain[5].Rgain = uVar35;
                    handle->asLightGain[5].Bgain = uVar18;
                }
            }
            else
            {
                handle->asLightGain[5].Rgain = 0x400;
                handle->asLightGain[5].Bgain = 0x400;
            }
            uMixRgain = uVar35;
            uMixBgain = uVar18;
            pAWB_MixSpecialCasePreferGain(handle, &uMixRgain, &uMixBgain);
            uVar35 = uMixRgain;
            uVar18 = uMixBgain;
        }
        else
        {
            AVar28 = handle->eAwbAdvMode;
            uVar35 = handle->asPreGain[0].Rgain;
            uVar18 = handle->asPreGain[0].Bgain;
            handle->asLightGain[8].Rgain = uVar35;
            handle->asLightGain[8].Bgain = uVar18;
            if (((AVar28 == AWB_ADV_ADVANCE) && (handle->bEnableUserArea != MS_FALSE)) && (uVar25 = (u32)handle->uUserLightFirst, uVar25 < 4))
            {
                LightCountSmooth[0] = 0;
                LightCountSmooth[1] = 0;
                handle->asLightGain[5].Rgain = 0x400;
                handle->asLightGain[5].Bgain = 0x400;
                uVar39 = handle->sUserCount[uVar25].u4Count;
                uVar47 = uVar39 >> 1;
                uVar39 = handle->sUserCount[uVar25].u4SumR + (uVar39 >> 1);
                if (((uVar39 != 0) && (uVar11 = uVar47 + handle->sUserCount[uVar25].u4SumG, uVar11 != 0)) && (uVar47 = uVar47 + handle->sUserCount[uVar25].u4SumB, uVar47 != 0))
                {
                    uVar51 = CamOsMathDivU64((((u64)(u32)(uVar11 >> 0x16) << 32) | (u32)(uVar11 * 0x400)),(u64)uVar39, (u64 *)LightCountSmooth);
                    uVar35 = (u32)uVar51;
                    uVar51 = CamOsMathDivU64((((u64)(u32)(uVar11 >> 0x16) << 32) | (u32)(uVar11 * 0x400)),(u64)uVar47, (u64 *)LightCountSmooth);
                    uVar18 = (u32)uVar51;
                    handle->asLightGain[5].Rgain = uVar35;
                    handle->asLightGain[5].Bgain = uVar18;
                }
            }
        }
    }
    uVar25 = (u32)handle->uLightFirst;
    uVar39 = (u32)handle->uLightNum;
    MVar23 = handle->u2ColorTemp;
    if ((uVar25 < uVar39) && (uVar47 = handle->sLightCount[uVar25].u4Weight, 99 < uVar47))
    {
        uVar47 = uVar47 / 100;
        uVar11 = uVar47 * handle->pCtCurve[uVar25].ColorTemp;
    }
    else
    {
        uVar11 = 0;
        uVar47 = uVar11;
    }
    uVar41 = (u32)handle->uLightSecond;
    if ((uVar41 < uVar39) && (uVar20 = handle->sLightCount[uVar41].u4Weight, 99 < uVar20))
    {
        uVar47 = uVar47 + uVar20 / 100;
        uVar11 = (uVar20 / 100) * (u32)handle->pCtCurve[uVar41].ColorTemp + uVar11;
    }
    uVar20 = (u32)handle->uLightThird;
    if ((uVar20 < uVar39) && (uVar39 = handle->sLightCount[uVar20].u4Weight, 99 < uVar39))
    {
        uVar47 = uVar47 + uVar39 / 100;
        uVar11 = (uVar39 / 100) * (u32)handle->pCtCurve[uVar20].ColorTemp + uVar11;
    }
    else if (uVar47 == 0)
        goto LAB_00093d32;
    if (uVar11 != 0)
    {
        uVar39 = ((u32)(uVar11) / (u32)(uVar47));
        MVar23 = (MS_U16)uVar39;
    }
LAB_00093d32:
    uVar47 = (u32)(handle->sCtLimitAttr).u2MaxRgain;
    uVar39 = (u32)(handle->sCtLimitAttr).u2MinRgain;
    if (uVar47 <= uVar35)
        uVar35 = uVar47;
    if (uVar35 < uVar39)
        uVar35 = uVar39;
    uVar39 = (u32)(handle->sCtLimitAttr).u2MaxBgain;
    if (uVar39 <= uVar18)
        uVar18 = uVar39;
    uVar39 = (u32)(handle->sCtLimitAttr).u2MinBgain;
    if (uVar18 < uVar39)
        uVar18 = uVar39;
    handle->asLightGain[9].Rgain = uVar35;
    handle->asLightGain[9].Bgain = uVar18;
    for (iVar17 = 7; iVar17 > 0; iVar17--)
        handle->asPreGain[iVar17] = handle->asPreGain[iVar17 - 1];
    handle->asPreGain[0].Rgain = uVar35;
    handle->asPreGain[0].Bgain = uVar18;
    uVar25 = ((u32)((handle->sLightCount[uVar25].u4Count + handle->sLightCount[uVar41].u4Count) * 100) / (u32)(handle->u4EffectTotalCount + 1));
    MVar38 = handle->u4SyncFrameCnt;
    handle->asPreGain[0].u4Confidence = uVar25;
    handle->asPreGain[0].u4FrameCnt = MVar38;
    if ((((*handle->pAWB_isConverged)(handle)) == MS_FALSE) || (handle->bForceUpdate == MS_TRUE))
    {
        if ((u32)handle->uDoFastAWBThr < (MVar26 - MVar27 & 0xffff))
        {
            uSpeed = handle->uSpeed;
            uVar35 = pAWB_GetSmoothBySpeed(handle, uSpeed, (handle->sCurGain).Rgain, uVar35);
            (handle->sCurGain).Rgain = (MS_U16)uVar35;
            uVar18 = pAWB_GetSmoothBySpeed(handle, uSpeed, (handle->sCurGain).Bgain, uVar18);
            MVar3 = handle->u2ColorTemp;
            (handle->sCurGain).Bgain = (MS_U16)uVar18;
            MVar23 = pAWB_GetSmoothBySpeed(handle, uSpeed, MVar3, MVar23);
            handle->u2ColorTemp = MVar23;
        }
        else
        {
            (handle->sCurGain).Rgain = (MS_U16)uVar35;
            (handle->sCurGain).Bgain = (MS_U16)uVar18;
            handle->u2ColorTemp = MVar23;
        }
        (handle->sCTGain).Rgain = (MS_U16)handle->asLightGain[7].Rgain;
        (handle->sCTGain).Ggain = 0x400;
        (handle->sCTGain).Bgain = (MS_U16)handle->asLightGain[7].Bgain;
        handle->u4GainStableCount = 0;
        handle->bForceUpdate = MS_FALSE;
    }
    else
    {
        MVar26 = handle->u4GainStableCount;
        if (MVar26 < 3)
        {
            if (MVar26 == 0)
            {
                (handle->sStabilizer).strInfo.RefGW.Rgain = (handle->sStabilizer).strInfo.CurGW.Rgain;
                (handle->sStabilizer).strInfo.RefGW.Bgain = (handle->sStabilizer).strInfo.CurGW.Bgain;
            }
            handle->sCurGain.Rgain = pAWB_GetSmoothBySpeed(handle, 50, handle->sCurGain.Rgain, uVar35);
            handle->sCurGain.Bgain = pAWB_GetSmoothBySpeed(handle, 50, handle->sCurGain.Bgain, uVar18);
            handle->u2ColorTemp = pAWB_GetSmoothBySpeed(handle, 50, handle->u2ColorTemp, MVar23);
            handle->u4GainStableCount++;
        }
    }
    if (handle->uDbgLevel == 6)
        CamOsPrintf("[AWb Stblz] CurRgain = %lu, CurBgain = %lu\n", (handle->sCurGain).Rgain, (handle->sCurGain).Bgain);
    uVar35 = (u32)(handle->sCurGain).Rgain;
    uVar18 = (u32)handle->uRGStrength;
    if (uVar18 != 0x80)
        uVar35 = uVar18 * uVar35;
    bVar34 = handle->uBGStrength;
    if (uVar18 != 0x80)
        uVar35 = (uVar35 & 0x7fffff) >> 7;
    (handle->sApplyGain).Rgain = (MS_U16)uVar35;
    uVar24 = (handle->sCurGain).Bgain;
    if (bVar34 != 0x80)
        uVar24 = (u16)(((u32)bVar34 * (u32)uVar24 & 0x7fffff) >> 7);
    (handle->sApplyGain).Bgain = uVar24;
    pAWB_ApplyGain(handle);
    if (handle->uDbgLevel == 1)
    {
        uVar18 = (u32)handle->uRefWPInd;
        uVar35 = (u32)handle->u2ColorTemp;
        uVar25 = (u32)handle->IsStable;
        MVar26 = handle->u4LvValue;
        uVar39 = (u32)handle->uLightThird;
        uVar47 = (u32)handle->uLightSecond;
        uVar11 = (u32)handle->uLightFirst;
        MVar27 = handle->asLightGain[9].Bgain;
        MVar38 = handle->asLightGain[9].Rgain;
        uVar41 = (u32)(handle->sApplyGain).Bgain;
        uVar20 = (u32)(handle->sApplyGain).Rgain;
        uVar31 = (u32)(handle->sCurGain).Bgain;
        CamOsPrintf("[AWB_%04u] ALG = %02d, CurrRg = %05hu, CurrBg = %05hu, ApplyRg = %05hu, ApplyBg = %05hu, TRg = %05hu, TBg = %hu,05 1st = %02d, 2nd = %02d, 3rd = %02d, LV = %u, Stable = %01d, CT = %05hu, WP = %02d,", handle->u4SyncFrameCnt, handle->eAwbAlgMode, (handle->sCurGain).Rgain, uVar31, uVar20, uVar41, MVar38, MVar27, uVar11, uVar47, uVar39, MVar26, uVar25, uVar35, uVar18);
        for (bVar34 = 0; uVar15 = (u32)bVar34, uVar15 < handle->uLightNum; bVar34 = bVar34 + 1)
        {
            uVar31 = handle->sLightCount[uVar15].u4Weight;
            CamOsPrintf("LT[%02d] : Counts / RegionCount / Weight = %05u / %05u / %05u,", uVar15, handle->sLightCount[uVar15].u4Count, handle->sLightCount[uVar15].u4RegionCount, uVar31);
        }
        for (bVar34 = 0; uVar15 = (u32)bVar34, uVar15 < handle->uLightNum; bVar34 = bVar34 + 1)
            CamOsPrintf("WpWt[%02d] : WpWeight / ChkWpWeight = %03d / %03u,", uVar15, handle->AwbWpWeight[uVar15], handle->u4ChkWpWeight[uVar15]);
        for (bVar34 = 0; uVar15 = (u32)bVar34, uVar15 < handle->uLightNum; bVar34 = bVar34 + 1)
            CamOsPrintf("DynWt[%02d] : Current / Target = %03d / %03d,", uVar15, handle->AwbDynamicCTWeight[0][uVar15], handle->AwbDynamicCTWeight[1][uVar15]);
        CamOsPrintf("NoFound : %05u, EffectTotal : %05u, Speed : %03hu,", handle->u4NoFoundCount, handle->u4EffectTotalCount, handle->uSpeed);
        CamOsPrintf("Conv : %03hu, ConvOut : %03hu, ", handle->u2CnvgThd, handle->u2CnvgOutThd);
        CamOsPrintf("Rg1 = %05hu, Bg1 = %05hu, Rg2 = %05hu, Bg2 = %05hu, Rg3 = %05hu, Bg3 = %05hu, Rg4 = %05hu, Bg4 = %05hu\n", handle->asLightGain[6].Rgain, handle->asLightGain[6].Bgain, handle->asLightGain[7].Rgain, handle->asLightGain[7].Bgain, handle->asLightGain[5].Rgain, handle->asLightGain[5].Bgain, handle->asLightGain[3].Rgain, handle->asLightGain[3].Bgain);
    }
    else if (handle->uDbgLevel == 2)
    {
        CamOsPrintf("====GOLEDN LIGHT AREA====\n");
        for (bVar34 = 0; uVar18 = (u32)bVar34, uVar18 < handle->uLightNum; bVar34 = bVar34 + 1)
            CamOsPrintf("Golden[%02d] : %03d, %03d, %03d, %03d\n", uVar18, handle->AwbLightArea[uVar18].P0_X, handle->AwbLightArea[uVar18].P0_Y, handle->AwbLightArea[uVar18].P2_X, handle->AwbLightArea[uVar18].P2_Y);
        CamOsPrintf("====APPLY CALIDATA LIGHT AREA====\n");
        for (bVar34 = 0; uVar18 = (u32)bVar34, uVar18 < handle->uLightNum; bVar34 = bVar34 + 1)
            CamOsPrintf("Cali[%02d] : %03d, %03d, %03d, %03d\n", uVar18, handle->AwbCaliLightArea[uVar18].P0_X, handle->AwbCaliLightArea[uVar18].P0_Y, handle->AwbCaliLightArea[uVar18].P2_X, handle->AwbCaliLightArea[uVar18].P2_Y);
        CamOsPrintf("====CURRENT USE LIGHT AREA====\n");
        for (bVar34 = 0; uVar18 = (u32)bVar34, uVar18 < handle->uLightNum; bVar34 = bVar34 + 1)
        {
            pAVar21 = handle->pLightArea;
            CamOsPrintf("Current[%02d] : %03d, %03d, %03d, %03d\n", uVar18, pAVar21[uVar18].P0_X, pAVar21[uVar18].P0_Y, pAVar21[uVar18].P2_X, pAVar21[uVar18].P2_Y);
        }
    }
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
    }
    else
    {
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
}

static void pAWB_CTManualGain(cam_awb_handle_t *handle)
{
    pAWB_ColorTempToGain(handle, handle->sCTMwbAttr.strParam.u4CT, (MS_U32 *)&handle->sCTMwbAttr.strInfo.u2Rgain, (MS_U32 *)&handle->sCTMwbAttr.strInfo.u2Bgain);
    handle->sCTMwbAttr.strInfo.u2Grgain = 1024;
    handle->sCTMwbAttr.strInfo.u2Gbgain = 1024;
    handle->sApplyGain.Rgain = handle->sCTMwbAttr.strInfo.u2Rgain;
    handle->sApplyGain.Bgain = handle->sCTMwbAttr.strInfo.u2Bgain;
    handle->u2ColorTemp = handle->sCTMwbAttr.strParam.u4CT;
    pAWB_ApplyGain(handle);
}

static MS_S32 pAWB_GetAwbAlgMode(cam_awb_handle_t *handle, MS_U16 *eAwbAlgMode)
{
    *eAwbAlgMode = (MS_U16)handle->eAwbAlgMode;
    return 0;
}

static MS_S32 pAWB_SetAwbAlgMode(cam_awb_handle_t *handle, AWB_ALG_MODE eAwbAlgMode)
{
    MS_S32 MVar1;

    if (eAwbAlgMode < AWB_ALG_NUM)
    {
        handle->eAwbAlgMode = eAwbAlgMode;
        MVar1 = 0;
    }
    else
    {
        MVar1 = -1;
    }
    return MVar1;
}

static MS_S32 pAWB_SetApiState(cam_awb_handle_t *handle, AWB_API_STATE state)
{
    AWB_SM AVar1;

    handle->eAwbApiState = state;
    if (state == AWB_API_STATE_PAUSE)
    {
        AVar1 = AWB_SM_PAUSE;
    }
    else
    {
        AVar1 = AWB_SM_RESUME;
    }
    handle->eAwbState = AVar1;
    return 0;
}

static MS_S32 pAWB_GetApiState(cam_awb_handle_t *handle, AWB_API_STATE *state)
{
    *state = handle->eAwbApiState;
    return 0;
}

static MS_S32 pAWB_SetApiMode(cam_awb_handle_t *handle, AWB_API_MODE mode)
{
    AWB_SM AVar1;

    handle->eAwbApiMode = mode;
    if (handle->eAwbApiState != AWB_API_STATE_PAUSE)
    {
        if (mode == AWB_API_MODE_MANUAL)
        {
            handle->eAwbMode = AWB_MODE_MANUAL;
            handle->eAwbCtrlMode = AWB_CONTROL_MANUAL;
            AVar1 = AWB_SM_MANUAL;
        }
        else if (mode == AWB_API_MODE_CTMANUAL)
        {
            AVar1 = AWB_SM_CTMANUAL;
        }
        else
        {
            handle->eAwbMode = AWB_MODE_AUTO;
            AVar1 = AWB_SM_CAL;
            handle->eAwbCtrlMode = AWB_CONTROL_AUTO;
        }
        handle->eAwbState = AVar1;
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
    AWB_SM AVar1;

    handle->eAwbMode = mode;
    if (mode == AWB_MODE_MANUAL)
    {
        handle->eAwbCtrlMode = AWB_CONTROL_MANUAL;
        AVar1 = AWB_SM_MANUAL;
    }
    else
    {
        handle->eAwbCtrlMode = AWB_CONTROL_AUTO;
        AVar1 = AWB_SM_RESUME;
    }
    handle->eAwbState = AVar1;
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
    handle->uSpeed = 'd';
    return 0;
}

static MS_S32 pAWB_SetGain(cam_awb_handle_t *handle, AWB_GAIN awb_gain)
{
    MS_S32 MVar1;
    AWB_GAIN awb_gain_local;

    if (handle->eAwbMode == AWB_MODE_MANUAL)
    {
        awb_gain_local.Rgain = awb_gain.Rgain;
        (handle->sApplyGain).Rgain = awb_gain_local.Rgain;
        (handle->sApplyGain).Bgain = awb_gain.Bgain;
        pAWB_ApplyGain(handle);
        MVar1 = 0;
    }
    else
    {
        MVar1 = -1;
    }
    return MVar1;
}

static MS_S32 pAWB_SetCheckingIROff(cam_awb_handle_t *handle, MS_CAM_BOOL enable)
{
    handle->bCheckIROff = enable;
    return 0;
}

static MS_S32 pAWB_GetGain(cam_awb_handle_t *handle, AWB_GAIN *awb_gain)
{
    awb_gain->Rgain = (handle->sApplyGain).Rgain;
    awb_gain->Ggain = (handle->sApplyGain).Ggain;
    awb_gain->Bgain = (handle->sApplyGain).Bgain;
    return 0;
}

MS_CAM_BOOL pAWB_GetLockStatus(cam_awb_handle_t *handle)
{
    return (u32)(handle->eAwbState == AWB_SM_RESUME);
}

MS_CAM_BOOL pAWB_GetLockSupport(cam_awb_handle_t *handle)
{
    return MS_TRUE;
}

static MS_U8 pAWB_IsStable(cam_awb_handle_t *handle)
{
    return handle->IsStable;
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
    AWB_SM AVar1;

    if (handle->eAwbMode == AWB_MODE_AUTO)
    {
        AVar1 = AWB_SM_RESUME;
    }
    else
    {
        AVar1 = AWB_SM_PAUSE;
    }
    handle->eAwbState = AVar1;
    return 0;
}

static MS_S32 pAWB_GetConvergeSpeed(cam_awb_handle_t *handle, MS_U8 *speed)
{
    *speed = handle->uSpeed;
    return 0;
}

static MS_S32 pAWB_SetConvergeSpeed(cam_awb_handle_t *handle, MS_U8 speed)
{
    if ((u32)(speed - 1) >= 100)
        return -1;
    handle->uSpeed = speed;
    return 0;
}

static MS_S32 pAWB_GetConvergeThd(cam_awb_handle_t *handle, MS_U8 *InThreshold, MS_U8 *OutThreshold)
{
    *InThreshold = (MS_U8)handle->u2CnvgThd;
    *OutThreshold = (MS_U8)handle->u2CnvgOutThd;
    return 0;
}

static MS_S32 pAWB_SetConvergeThd(cam_awb_handle_t *handle, MS_U8 InThreshold, MS_U8 OutThreshold)
{
    handle->u2CnvgThd = (u16)InThreshold;
    handle->u2CnvgOutThd = (u16)OutThreshold;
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
    pCTMwb->u4CT = (handle->sCTMwbAttr).strParam.u4CT;
    return 0;
}

static MS_S32 pAWB_SetCTMwb(cam_awb_handle_t *handle, AWB_CTMWB_PARAM *sCTMwb)
{
    (handle->sCTMwbAttr).strParam.u4CT = sCTMwb->u4CT;
    if (handle->eAwbApiMode == AWB_API_MODE_CTMANUAL)
    {
        handle->eAwbState = AWB_SM_CTMANUAL;
    }
    return 0;
}

static MS_S32 pAWB_SetStabilizer(cam_awb_handle_t *handle, AWB_STABILIZER_PARAM *pStabilizer)
{
    MS_U16 MVar1;
    u16 uVar2;

    (handle->sStabilizer).strParam.bEnable = pStabilizer->bEnable;
    MVar1 = pStabilizer->u2CountThd;
    (handle->sStabilizer).strParam.u2GlbGainThd = pStabilizer->u2GlbGainThd;
    (handle->sStabilizer).strParam.u2CountThd = MVar1;
    uVar2 = *(u16 *)((u8 *)pStabilizer + 0xa);
    (handle->sStabilizer).strParam.u2ForceTriGainThd = pStabilizer->u2ForceTriGainThd;
    *(u16 *)((u8 *)&(handle->sStabilizer).strParam + 0xa) = uVar2;
    return 0;
}

static MS_S32 pAWB_GetStabilizer(cam_awb_handle_t *handle, AWB_STABILIZER_PARAM *pStabilizer)
{
    MS_U16 MVar1;
    u16 uVar2;

    pStabilizer->bEnable = (handle->sStabilizer).strParam.bEnable;
    MVar1 = (handle->sStabilizer).strParam.u2CountThd;
    pStabilizer->u2GlbGainThd = (handle->sStabilizer).strParam.u2GlbGainThd;
    pStabilizer->u2CountThd = MVar1;
    uVar2 = *(u16 *)((u8 *)&(handle->sStabilizer).strParam + 0xa);
    pStabilizer->u2ForceTriGainThd = (handle->sStabilizer).strParam.u2ForceTriGainThd;
    *(u16 *)((u8 *)pStabilizer + 0xa) = uVar2;
    return 0;
}

static MS_S32 pAWB_GetAwbAttr(cam_awb_handle_t *handle, AWB_ATTR_S *pAwbAttr)
{
    (handle->sAwbAttr).uSpeed = handle->uSpeed;
    memcpy(pAwbAttr,&handle->sAwbAttr,0x43e);
    return 0;
}

static MS_S32 pAWB_SetAwbAttr(cam_awb_handle_t *handle, AWB_ATTR_S *sAwbAttr)
{
    MS_S32 MVar1;

    memcpy(&handle->sAwbAttr,sAwbAttr,0x43e);
    MVar1 = (*handle->pAWB_SetConvergeSpeed)(handle,sAwbAttr->uSpeed);
    return MVar1;
}

static MS_S32 pAWB_GetAwbAdvMode(cam_awb_handle_t *handle, MS_U16 *eAwbAdvMode)
{
    *eAwbAdvMode = (MS_U16)handle->eAwbAdvMode;
    return 0;
}

static MS_S32 pAWB_SetAwbAdvMode(cam_awb_handle_t *handle, MS_U16 eAwbAdvMode)
{
    MS_S32 MVar1;

    if (eAwbAdvMode < AWB_ADV_NUM)
    {
        handle->eAwbAdvMode = (u32)eAwbAdvMode;
        MVar1 = 0;
    }
    else
    {
        MVar1 = -1;
    }
    return MVar1;
}

static MS_S32 pAWB_GetMwbAttr(cam_awb_handle_t *handle, MWB_ATTR_S *pMwbAttr)
{
    MS_U16 MVar1;

    MVar1 = (handle->sMwbAttr).u2Grgain;
    pMwbAttr->u2Rgain = (handle->sMwbAttr).u2Rgain;
    pMwbAttr->u2Grgain = MVar1;
    MVar1 = (handle->sMwbAttr).u2Bgain;
    pMwbAttr->u2Gbgain = (handle->sMwbAttr).u2Gbgain;
    pMwbAttr->u2Bgain = MVar1;
    return 0;
}

static MS_S32 pAWB_SetMwbAttr(cam_awb_handle_t *handle, MWB_ATTR_S *sMwbAttr)
{
    MS_U16 MVar1;

    MVar1 = sMwbAttr->u2Grgain;
    (handle->sMwbAttr).u2Rgain = sMwbAttr->u2Rgain;
    (handle->sMwbAttr).u2Grgain = MVar1;
    MVar1 = sMwbAttr->u2Bgain;
    (handle->sMwbAttr).u2Gbgain = sMwbAttr->u2Gbgain;
    (handle->sMwbAttr).u2Bgain = MVar1;
    return 0;
}

static MS_S32 pAWB_GetUserExtraArea(cam_awb_handle_t *handle, AWB_EXTRA_LT_S *pExtraAttr)
{
    int i;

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
    AWB_LIGHT_AREA *pArea = handle->AwbLightUserArea;
    AWB_LIGHT_USER *pParam = handle->AwbLightUserParam;
    MS_S32 Rx, By, uHalf, uOdd;
    MS_S32 x0, x1, y0, y1;
    int i;

    handle->bEnableUserArea = pExtraAttr.bEnable;
    for (i = 0; i < 4; i++)
    {
        handle->sUserArea[i].u2WhiteRgain = pExtraAttr.pUserArea[i].u2WhiteRgain;
        handle->sUserArea[i].u2WhiteBgain = pExtraAttr.pUserArea[i].u2WhiteBgain;
        handle->sUserArea[i].u2LvValue = pExtraAttr.pUserArea[i].u2LvValue;
        handle->sUserArea[i].uAreaSize = pExtraAttr.pUserArea[i].uAreaSize;
        handle->sUserArea[i].bExclude = pExtraAttr.pUserArea[i].bExclude;
    }
    memset(pArea, 1, sizeof(handle->AwbLightUserArea));
    memset(pParam, 0, sizeof(handle->AwbLightUserParam));
    for (i = 0; i < 4; i++)
    {
        u16 uRgain = pExtraAttr.pUserArea[i].u2WhiteRgain;
        u16 uBgain = pExtraAttr.pUserArea[i].u2WhiteBgain;
        u8 uSize = pExtraAttr.pUserArea[i].uAreaSize;

        if (uBgain >= 0x100 && uBgain < 0x2000 && uRgain >= 0x100 && uRgain < 0x2000
            && uSize != 0 && uSize <= handle->u2AreaSizeMax)
        {
            uHalf = uSize >> 1;
            uOdd = uSize & 1;
            Rx = 0x19000 / uRgain;
            By = 0x19000 / uBgain;
            y1 = By + uHalf + uOdd;
            y0 = By - uHalf;
            x0 = Rx - (uHalf + uOdd);
            x1 = Rx + uHalf;
            if (x0 < 0)
                x0 = 0;
            if (y0 < 0)
                y0 = 0;
            pArea[i].P0_X = x0;
            pArea[i].P0_Y = y1;
            pArea[i].P1_X = x0;
            pArea[i].P1_Y = y0;
            pArea[i].P2_X = x1;
            pArea[i].P2_Y = y0;
            pArea[i].P3_X = x1;
            pArea[i].P3_Y = y1;
            pParam[i].bEnable = MS_TRUE;
        }
        else
        {
            pArea[i].P0_X = 1;
            pArea[i].P0_Y = 1;
            pArea[i].P1_X = 1;
            pArea[i].P1_Y = 1;
            pArea[i].P2_X = 1;
            pArea[i].P2_Y = 1;
            pArea[i].P3_X = 1;
            pArea[i].P3_Y = 1;
            pParam[i].bEnable = MS_FALSE;
        }
        pParam[i].bExclude = pExtraAttr.pUserArea[i].bExclude;
    }
    return 0;
}

static MS_S32 pAWB_LightAreaShift(cam_awb_handle_t *handle, AWB_LIGHT_AREA *pLightArea, MS_S32 nShiftX, MS_S32 nShiftY)
{
    pLightArea->P0_X += nShiftX;
    if (pLightArea->P0_X < 1)
        pLightArea->P0_X = 1;
    pLightArea->P0_Y += nShiftY;
    if (pLightArea->P0_Y < 1)
        pLightArea->P0_Y = 1;
    pLightArea->P1_X += nShiftX;
    if (pLightArea->P1_X < 1)
        pLightArea->P1_X = 1;
    pLightArea->P1_Y += nShiftY;
    if (pLightArea->P1_Y < 1)
        pLightArea->P1_Y = 1;
    pLightArea->P2_X += nShiftX;
    if (pLightArea->P2_X < 1)
        pLightArea->P2_X = 1;
    pLightArea->P2_Y += nShiftY;
    if (pLightArea->P2_Y < 1)
        pLightArea->P2_Y = 1;
    pLightArea->P3_X += nShiftX;
    if (pLightArea->P3_X < 1)
        pLightArea->P3_X = 1;
    pLightArea->P3_Y += nShiftY;
    if (pLightArea->P3_Y < 1)
        pLightArea->P3_Y = 1;
    return 0;
}

static MS_S32 pAWB_GetGoldenLightArea(cam_awb_handle_t *handle, AWB_CT_CALIB_S *pAwbCalib)
{
    MS_U16 pStartPx[10];
    MS_U16 pStartPy[10];
    MS_U16 pWidth[10];
    MS_U16 pHeight[10];
    int i;

    for (i = 0; i < 10; i++)
    {
        pStartPx[i] = handle->AwbLightArea[i].P0_X;
        pStartPy[i] = handle->AwbLightArea[i].P0_Y;
        pWidth[i] = handle->AwbLightArea[i].P3_X - handle->AwbLightArea[i].P0_X;
        pHeight[i] = handle->AwbLightArea[i].P0_Y - handle->AwbLightArea[i].P1_Y;
    }
    for (i = 0; i < 10; i++)
    {
        pAwbCalib->u2CtParams[i * 4] = pStartPx[i];
        pAwbCalib->u2CtParams[i * 4 + 1] = pStartPy[i];
        pAwbCalib->u2CtParams[i * 4 + 2] = pWidth[i];
        pAwbCalib->u2CtParams[i * 4 + 3] = pHeight[i];
    }
    pAwbCalib->u2StartIdx = handle->uLightStart;
    pAwbCalib->u2EndIdx = handle->uLightEnd;
    return 0;
}

static MS_S32 pAWB_SetGoldenLightArea(cam_awb_handle_t *handle, AWB_CT_CALIB_S *pAwbCalib)
{
    MS_U16 pStartPx[10];
    MS_U16 pStartPy[10];
    MS_U16 pWidth[10];
    MS_U16 pHeight[10];
    MS_U16 nBgain;
    MS_S32 i;
    MS_S32 nReturn = 0;
    MS_S32 nXoffset;
    MS_S32 nYoffset;
    AWB_LIGHT_AREA sLightArea[10];
    MS_CAM_BOOL bDoCalib = MS_FALSE;

    for (i = 0; i < 10; i++)
    {
        pStartPx[i] = pAwbCalib->u2CtParams[i * 4];
        pStartPy[i] = pAwbCalib->u2CtParams[i * 4 + 1];
        pWidth[i] = pAwbCalib->u2CtParams[i * 4 + 2];
        pHeight[i] = pAwbCalib->u2CtParams[i * 4 + 3];
    }
    for (i = 0; i < 9; i++)
    {
        if (i < 5)
        {
            if (pStartPy[i] < pStartPy[i + 1] + 1)
                nReturn = -1;
        }
        else if (pStartPx[i] > pStartPx[i + 1] - 1)
            nReturn = -1;
    }
    for (i = 0; i < 10; i++)
    {
        if (pStartPy[i] < pHeight[i])
            nReturn = -1;
        if (pWidth[i] == 0 || pHeight[i] == 0)
            nReturn = -1;
    }
    if (pAwbCalib->u2StartIdx < 10 && pAwbCalib->u2EndIdx < 10 && pAwbCalib->u2StartIdx <= pAwbCalib->u2EndIdx && nReturn == 0)
    {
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
            if (sLightArea[i].P0_X != handle->AwbLightArea[i].P0_X || sLightArea[i].P0_Y != handle->AwbLightArea[i].P0_Y || sLightArea[i].P1_X != handle->AwbLightArea[i].P1_X || sLightArea[i].P1_Y != handle->AwbLightArea[i].P1_Y || sLightArea[i].P2_X != handle->AwbLightArea[i].P2_X || sLightArea[i].P2_Y != handle->AwbLightArea[i].P2_Y || sLightArea[i].P3_X != handle->AwbLightArea[i].P3_X || sLightArea[i].P3_Y != handle->AwbLightArea[i].P3_Y)
                bDoCalib = MS_TRUE;
        }
        if (bDoCalib)
        {
            memcpy(&handle->sCtCalibAttr, pAwbCalib, sizeof(AWB_CT_CALIB_S));
            nXoffset = sLightArea[4].P0_X - handle->AwbLightArea[4].P0_X;
            nYoffset = sLightArea[4].P0_Y - handle->AwbLightArea[4].P0_Y;
            if (nXoffset != 0 || nYoffset != 0)
            {
                if (handle->AwbSpecialArea[0].P0_X > 1 && handle->AwbSpecialArea[0].P0_Y > 1 && handle->AwbSpecialArea[0].P1_X > 1 && handle->AwbSpecialArea[0].P1_Y > 1 && handle->AwbSpecialArea[0].P2_X > 1 && handle->AwbSpecialArea[0].P2_Y > 1 && handle->AwbSpecialArea[0].P3_X > 1 && handle->AwbSpecialArea[0].P3_Y > 1)
                    pAWB_LightAreaShift(handle, &handle->AwbSpecialArea[0], nXoffset, nYoffset);
                if (handle->AwbSpecialArea[1].P0_X > 1 && handle->AwbSpecialArea[1].P0_Y > 1 && handle->AwbSpecialArea[1].P1_X > 1 && handle->AwbSpecialArea[1].P1_Y > 1 && handle->AwbSpecialArea[1].P2_X > 1 && handle->AwbSpecialArea[1].P2_Y > 1 && handle->AwbSpecialArea[1].P3_X > 1 && handle->AwbSpecialArea[1].P3_Y > 1)
                    pAWB_LightAreaShift(handle, &handle->AwbSpecialArea[1], nXoffset, nYoffset);
                if (handle->AwbSpecialArea[2].P0_X > 1 && handle->AwbSpecialArea[2].P0_Y > 1 && handle->AwbSpecialArea[2].P1_X > 1 && handle->AwbSpecialArea[2].P1_Y > 1 && handle->AwbSpecialArea[2].P2_X > 1 && handle->AwbSpecialArea[2].P2_Y > 1 && handle->AwbSpecialArea[2].P3_X > 1 && handle->AwbSpecialArea[2].P3_Y > 1)
                    pAWB_LightAreaShift(handle, &handle->AwbSpecialArea[2], nXoffset, nYoffset);
            }
            nXoffset = sLightArea[7].P0_X - handle->AwbLightArea[7].P0_X;
            nYoffset = sLightArea[7].P0_Y - handle->AwbLightArea[7].P0_Y;
            if (nXoffset != 0 || nYoffset != 0)
            {
                if (handle->AwbSpecialArea[3].P0_X > 1 && handle->AwbSpecialArea[3].P0_Y > 1 && handle->AwbSpecialArea[3].P1_X > 1 && handle->AwbSpecialArea[3].P1_Y > 1 && handle->AwbSpecialArea[3].P2_X > 1 && handle->AwbSpecialArea[3].P2_Y > 1 && handle->AwbSpecialArea[3].P3_X > 1 && handle->AwbSpecialArea[3].P3_Y > 1)
                    pAWB_LightAreaShift(handle, &handle->AwbSpecialArea[3], nXoffset, nYoffset);
            }
            nXoffset = sLightArea[1].P0_X - handle->AwbLightArea[1].P0_X;
            nYoffset = sLightArea[1].P0_Y - handle->AwbLightArea[1].P0_Y;
            if (nXoffset != 0 || nYoffset != 0)
            {
                if (handle->AwbSpecialArea[4].P0_X > 1 && handle->AwbSpecialArea[4].P0_Y > 1 && handle->AwbSpecialArea[4].P1_X > 1 && handle->AwbSpecialArea[4].P1_Y > 1 && handle->AwbSpecialArea[4].P2_X > 1 && handle->AwbSpecialArea[4].P2_Y > 1 && handle->AwbSpecialArea[4].P3_X > 1 && handle->AwbSpecialArea[4].P3_Y > 1)
                    pAWB_LightAreaShift(handle, &handle->AwbSpecialArea[4], nXoffset, nYoffset);
            }
            for (i = 0; i < 10; i++)
            {
                nBgain = 204800 / (sLightArea[i].P0_Y + sLightArea[i].P1_Y);
                handle->pCtCurve[i].Rgain = 204800 / (sLightArea[i].P0_X + sLightArea[i].P3_X);
                handle->pCtCurve[i].Bgain = nBgain;
            }
            memcpy(handle->AwbLightArea, sLightArea, sizeof(AWB_LIGHT_AREA) * handle->uLightNum);
            handle->pLightArea = handle->AwbLightArea;
            handle->pSpecialArea = handle->AwbSpecialArea;
            handle->pAWB_InitCaliParam(handle, MS_TRUE);
            pAWB_UpdateLightAeraHighPrecision(handle);
            handle->sCalibGlobalAttr.u2RefColorTemp = handle->pCtCurve[3].ColorTemp;
            handle->sCalibGlobalAttr.Rgain = handle->pCtCurve[3].Rgain;
            handle->sCalibGlobalAttr.Bgain = handle->pCtCurve[3].Bgain;
            handle->uAreaScale = 0;
        }
        handle->uLightStart = pAwbCalib->u2StartIdx;
        handle->uLightEnd = pAwbCalib->u2EndIdx;
        handle->bForceUpdate = MS_TRUE;
        return 0;
    }
    return -1;
}

static MS_S32 pAWB_GetCurLightArea(cam_awb_handle_t *handle, AWB_CT_PARAMS_S *pLightArea)
{
    MS_U16 pStartPx[10];
    MS_U16 pStartPy[10];
    MS_U16 pWidth[10];
    MS_U16 pHeight[10];
    int i;

    for (i = 0; i < 10; i++)
    {
        pStartPx[i] = handle->AwbCaliLightArea[i].P0_X;
        pStartPy[i] = handle->AwbCaliLightArea[i].P0_Y;
        pWidth[i] = handle->AwbCaliLightArea[i].P3_X - handle->AwbCaliLightArea[i].P0_X;
        pHeight[i] = handle->AwbCaliLightArea[i].P0_Y - handle->AwbCaliLightArea[i].P1_Y;
    }
    for (i = 0; i < 10; i++)
    {
        pLightArea->u2CtParams[i * 4] = pStartPx[i];
        pLightArea->u2CtParams[i * 4 + 1] = pStartPy[i];
        pLightArea->u2CtParams[i * 4 + 2] = pWidth[i];
        pLightArea->u2CtParams[i * 4 + 3] = pHeight[i];
    }
    return 0;
}

static MS_S32 pAWB_GetUnitCalibGain(cam_awb_handle_t *handle, MS_U16 *Rgain, MS_U16 *Bgain)
{
    u32 uVar1;
    u32 uVar2;
    u32 uVar3;
    ISP_AWB_AVGS *pIVar4;
    u32 uVar5;
    int iVar6;
    u32 uVar7;
    u32 uVar8;
    u32 uVar9;
    int iVar10;
    u32 uVar11;
    int iVar12;
    u8 *puVar13;
    bool bVar14;
    u64 uVar15;
    u64 uVar16;
    u64 local_38;
    u64 local_30;

    uVar5 = 0;
    iVar6 = 0;
    pIVar4 = handle->AwbInputParameter->pAwbStatis->Avgs;
    uVar9 = 0;
    uVar3 = handle->u2LumMax;
    iVar10 = 0;
    uVar11 = 0;
    iVar12 = 0;
    puVar13 = &pIVar4[0x2d00].uAvgR;
    local_38 = 0;
    local_30 = 0;
    do
    {
        uVar1 = (u32)((ISP_AWB_AVGS *)&pIVar4->uAvgR)->uAvgR;
        if ((((uVar1 < uVar3) && (uVar2 = handle->u2LumMin, uVar2 < uVar1)) && (uVar7 = pIVar4->uAvgG, uVar7 < uVar3)) && (((uVar2 < uVar7 && (uVar8 = pIVar4->uAvgB, uVar8 < uVar3)) && (uVar2 < uVar8))))
        {
            bVar14 = ((uVar11) + (uVar1) < (uVar11));
            uVar11 = uVar11 + uVar1;
            iVar12 = iVar12 + bVar14;
            bVar14 = ((uVar9) + (uVar7) < (uVar9));
            uVar9 = uVar9 + uVar7;
            iVar10 = iVar10 + bVar14;
            bVar14 = ((uVar5) + (uVar8) < (uVar5));
            uVar5 = uVar5 + uVar8;
            iVar6 = iVar6 + bVar14;
        }
        pIVar4 = pIVar4 + 1;
    } while (pIVar4 != (ISP_AWB_AVGS *)puVar13);
    if (uVar9 == 0 && iVar10 == 0)
    {
        iVar10 = 0;
        uVar9 = 1;
    }
    uVar3 = iVar10 << 10 | uVar9 >> 0x16;
    if (uVar11 == 0 && iVar12 == 0)
    {
        uVar11 = 1;
        iVar12 = 0;
    }
    uVar15 = CamOsMathDivU64((((u64)(uVar3) << 32) | (uVar9 << 10)),(((u64)(iVar12) << 32) | (uVar11)),&local_38);
    if (uVar5 == 0 && iVar6 == 0)
    {
        iVar6 = 0;
        uVar5 = 1;
    }
    uVar16 = CamOsMathDivU64((((u64)(uVar3) << 32) | (uVar9 << 10)),(((u64)(iVar6) << 32) | (uVar5)),&local_30);
    *Rgain = (MS_U16)uVar15;
    *Bgain = (MS_U16)uVar16;
    return 0;
}

static MS_S32 pAWB_VerifyUnitCalibration(cam_awb_handle_t *handle, AWB_UNIT_CALIB_ATTR_S *sCalibData)
{
    MS_S32 nReturn = 0;

    if (sCalibData->u4CaliNum != 2)
        return nReturn;
    if (sCalibData->sGolden.u2HighRg >= sCalibData->sGolden.u2LowRg && sCalibData->sGolden.u2LowBg >= sCalibData->sGolden.u2HighBg && sCalibData->sModule.u2HighRg >= sCalibData->sModule.u2LowRg && sCalibData->sModule.u2LowBg >= sCalibData->sModule.u2HighBg)
        return nReturn;
    return -1;
}

static MS_S32 pAWB_DoUnitCalibration(cam_awb_handle_t *handle, AWB_UNIT_CALIB_STATE nCalibState, AWB_UNIT_CALIB_ATTR_S *sCalibData)
{
    u32 uStack_14;

    switch (nCalibState)
    {
        case AWB_UNIT_CALIB_GOLDEN_H:
            pAWB_GetUnitCalibGain(handle,(MS_U16 *)&uStack_14,(MS_U16 *)((int)&uStack_14 + 2));
            handle->asCaliGain[0].Rgain = uStack_14 & 0xffff;
            handle->asCaliGain[0].Bgain = (u32)*(u16 *)((char *)&uStack_14 + 2);
            (sCalibData->sGolden).u2HighRg = (MS_U16)uStack_14;
            (sCalibData->sGolden).u2HighBg = *(u16 *)((char *)&uStack_14 + 2);
            break;
        case AWB_UNIT_CALIB_GOLDEN_L:
            pAWB_GetUnitCalibGain(handle,(MS_U16 *)&uStack_14,(MS_U16 *)((int)&uStack_14 + 2));
            handle->asCaliGain[2].Rgain = uStack_14 & 0xffff;
            handle->asCaliGain[2].Bgain = (u32)*(u16 *)((char *)&uStack_14 + 2);
            (sCalibData->sGolden).u2LowRg = (MS_U16)uStack_14;
            (sCalibData->sGolden).u2LowBg = *(u16 *)((char *)&uStack_14 + 2);
            break;
        case AWB_UNIT_CALIB_H:
            pAWB_GetUnitCalibGain(handle,(MS_U16 *)&uStack_14,(MS_U16 *)((int)&uStack_14 + 2));
            handle->asCaliGain[1].Rgain = uStack_14 & 0xffff;
            handle->asCaliGain[1].Bgain = (u32)*(u16 *)((char *)&uStack_14 + 2);
            (sCalibData->sModule).u2HighRg = (MS_U16)uStack_14;
            (sCalibData->sModule).u2HighBg = *(u16 *)((char *)&uStack_14 + 2);
            break;
        case AWB_UNIT_CALIB_L:
            pAWB_GetUnitCalibGain(handle,(MS_U16 *)&uStack_14,(MS_U16 *)((int)&uStack_14 + 2));
            handle->asCaliGain[3].Rgain = uStack_14 & 0xffff;
            handle->asCaliGain[3].Bgain = (u32)*(u16 *)((char *)&uStack_14 + 2);
            (sCalibData->sModule).u2LowRg = (MS_U16)uStack_14;
            (sCalibData->sModule).u2LowBg = *(u16 *)((char *)&uStack_14 + 2);
            break;
        case AWB_UNIT_CALIB_VERIFY:
            return (*handle->pAWB_VerifyUnitCalibration)(handle,sCalibData);
        default:
            return -1;
    }
    return 0;
}

static MS_S32 pAWB_ApplyUnitCalibration(cam_awb_handle_t *handle, AWB_UNIT_CALIB_ATTR_S *sCalibData)
{
    MS_S32 MVar1;
    MS_U32 MVar2;

    MVar1 = pAWB_VerifyUnitCalibration(handle,sCalibData);
    if (MVar1 == 0)
    {
        handle->asCaliGain[0].Rgain = (u32)*(u16 *)((int)sCalibData + 0xc);
        handle->asCaliGain[0].Bgain = (u32)*(u16 *)((int)sCalibData + 0xe);
        handle->asCaliGain[1].Rgain = (u32)*(u16 *)((int)sCalibData + 0x14);
        handle->asCaliGain[1].Bgain = (u32)*(u16 *)((int)sCalibData + 0x16);
        if (*(int *)((int)sCalibData + 8) == 2)
        {
            handle->asCaliGain[2].Rgain = (u32)*(u16 *)((int)sCalibData + 0x10);
            handle->asCaliGain[2].Bgain = (u32)*(u16 *)((int)sCalibData + 0x12);
            handle->asCaliGain[3].Rgain = (u32)*(u16 *)((int)sCalibData + 0x18);
            MVar2 = (MS_U32)*(u16 *)((int)sCalibData + 0x1a);
        }
        else
        {
            MVar2 = 0x400;
            handle->asCaliGain[2].Rgain = 0x400;
            handle->asCaliGain[2].Bgain = 0x400;
            handle->asCaliGain[3].Rgain = 0x400;
        }
        handle->asCaliGain[3].Bgain = MVar2;
        handle->u2CaliLightNum = (MS_U16)sCalibData->u4CaliNum;
        MVar1 = (*handle->pAWB_InitCaliParam)(handle,MS_TRUE);
    }
    if (MVar1 == -1)
    {
        CamOsPrintf("[%s] - Error : %hu,%hu,%hu,%hu,%hu,%hu,%hu,%hu,%hu\n", __FUNCTION__, handle->u2CaliLightNum, (sCalibData->sGolden).u2HighRg, (sCalibData->sGolden).u2HighBg, (sCalibData->sGolden).u2LowRg, (sCalibData->sGolden).u2LowBg, (sCalibData->sModule).u2HighRg, (sCalibData->sModule).u2HighBg, (sCalibData->sModule).u2LowRg, (sCalibData->sModule).u2LowBg);
        return MVar1;
    }
    return MVar1;
}

static MS_S32 pAWB_GetCtLimit(cam_awb_handle_t *handle, AWB_CT_LIMIT_ATTR_S *sCtLimit)
{
    MS_U16 MVar1;

    MVar1 = (handle->sCtLimitAttr).u2MinRgain;
    sCtLimit->u2MaxRgain = (handle->sCtLimitAttr).u2MaxRgain;
    sCtLimit->u2MinRgain = MVar1;
    MVar1 = (handle->sCtLimitAttr).u2MinBgain;
    sCtLimit->u2MaxBgain = (handle->sCtLimitAttr).u2MaxBgain;
    sCtLimit->u2MinBgain = MVar1;
    return 0;
}

static MS_S32 pAWB_SetCtLimit(cam_awb_handle_t *handle, AWB_CT_LIMIT_ATTR_S sCtLimit)
{
    u32 uVar1;
    u32 uVar3;
    u32 uVar4;
    u32 uVar5;

    uVar4 = *(u32 *)&sCtLimit & 0xffff;
    uVar5 = *(u32 *)&sCtLimit >> 0x10;
    uVar3 = *(u32 *)((char *)&sCtLimit + 4) & 0xffff;
    uVar1 = *(u32 *)((char *)&sCtLimit + 4) >> 0x10;
    if (0x1ffe < uVar4)
        uVar4 = 0x1fff;
    if (uVar4 < 0x100)
        uVar4 = 0x100;
    if (0x1ffe < uVar5)
        uVar5 = 0x1fff;
    if (uVar5 < 0x100)
        uVar5 = 0x100;
    if (0x1ffe < uVar3)
        uVar3 = 0x1fff;
    if (uVar3 < 0x100)
        uVar3 = 0x100;
    if (0x1ffe < uVar1)
        uVar1 = 0x1fff;
    if (uVar1 < 0x100)
        uVar1 = 0x100;
    if (uVar4 >= uVar5 && uVar3 >= uVar1)
    {
        (handle->sCtLimitAttr).u2MaxRgain = (MS_U16)uVar4;
        (handle->sCtLimitAttr).u2MinRgain = (MS_U16)uVar5;
        (handle->sCtLimitAttr).u2MaxBgain = (MS_U16)uVar3;
        (handle->sCtLimitAttr).u2MinBgain = (MS_U16)uVar1;
        return 0;
    }
    CamOsPrintf("[%s] Set Ct Limit Error: MaxRG=%hu,MinRG=%hu,MaxBG=%hu,MinBG=%hu\n", __FUNCTION__, uVar4, uVar5, uVar3, uVar1);
    return -1;
}

static MS_S32 pAWB_GetCtWeight(cam_awb_handle_t *handle, MS_U16 u2ColorTemp, MS_U8 uLvValue, MS_U8 *uWeight)
{
    u32 uVar3;
    u32 uVar4;

    for (uVar3 = 0; (uVar4 = (u32)handle->uLightNum, (int)uVar3 < (int)(u32)handle->uLightNum && (uVar4 = uVar3, u2ColorTemp < handle->pCtCurve[uVar3].ColorTemp)); uVar3 = uVar3 + 1)
        ;
    if (((u32)uLvValue) < 0x12)
    {
        *uWeight = (MS_U8)handle->AwbLvWeight[uVar4][((u32)uLvValue)];
        return 0;
    }
    CamOsPrintf("[%s] Get Light Weight Error: CT=%hu,LV=%d\n", __FUNCTION__, u2ColorTemp, ((u32)uLvValue));
    return -1;
}

static MS_S32 pAWB_SetCtWeight(cam_awb_handle_t *handle, MS_U16 u2ColorTemp, MS_U8 uLvValue, MS_U8 uWeight)
{
    u32 uVar3;
    u32 uVar4;

    for (uVar3 = 0; (uVar4 = (u32)handle->uLightNum, (int)uVar3 < (int)(u32)handle->uLightNum && (uVar4 = uVar3, u2ColorTemp < handle->pCtCurve[uVar3].ColorTemp)); uVar3 = uVar3 + 1)
        ;
    if (((u32)uLvValue) < 0x12)
    {
        handle->AwbLvWeight[uVar4][((u32)uLvValue)] = (u16)uWeight;
        return 0;
    }
    CamOsPrintf("[%s] Set Light Weight Error: CT=%hu,LV=%d,Weight=%d\n", __FUNCTION__, u2ColorTemp, ((u32)uLvValue), uWeight);
    return -1;
}

static MS_S32 pAWB_GetLvColorTempWeight(cam_awb_handle_t *handle, MS_U16 uLvIndex, MS_U16 *pWeight)
{
    int iVar3;

    if (((uLvIndex) < 0x12) && (pWeight != NULL))
    {
        for (iVar3 = 0; iVar3 < 10; iVar3++)
            pWeight[iVar3] = handle->AwbLvWeight[iVar3][(uLvIndex)];
        return 0;
    }
    CamOsPrintf("[%s] Get Light Weight Error: LV=%hu,WtAddr=0x%08x\n", __FUNCTION__, uLvIndex, pWeight);
    return -1;
}

static MS_S32 pAWB_SetLvColorTempWeight(cam_awb_handle_t *handle, MS_U16 uLvIndex, MS_U16 *pWeight)
{
    int iVar3;

    if (((uLvIndex) < 0x12) && (pWeight != NULL))
    {
        for (iVar3 = 0; iVar3 < 10; iVar3++)
            handle->AwbLvWeight[iVar3][(uLvIndex)] = pWeight[iVar3];
        return 0;
    }
    CamOsPrintf("[%s] Set Light Weight Error: LV=%hu,WtAddr=0x%08x\n", __FUNCTION__, uLvIndex, pWeight);
    return -1;
}

static MS_S32 pAWB_GetPreferRRatio(cam_awb_handle_t *handle, MS_U16 uLvIndex, MS_U16 *pRatio)
{
    int iVar3;

    if (((uLvIndex) < 0x12) && (pRatio != NULL))
    {
        for (iVar3 = 0; iVar3 < 10; iVar3++)
            pRatio[iVar3] = handle->AwbPreferenceRGain[iVar3][(uLvIndex)];
        return 0;
    }
    CamOsPrintf("[%s] Get Prefer R Ratio Error: LV=%hu,WtAddr=0x%08x\n", __FUNCTION__, uLvIndex, pRatio);
    return -1;
}

static MS_S32 pAWB_SetPreferRRatio(cam_awb_handle_t *handle, MS_U16 uLvIndex, MS_U16 *pRatio)
{
    int iVar3;

    if (((uLvIndex) < 0x12) && (pRatio != NULL))
    {
        for (iVar3 = 0; iVar3 < 10; iVar3++)
            handle->AwbPreferenceRGain[iVar3][(uLvIndex)] = pRatio[iVar3];
        return 0;
    }
    CamOsPrintf("[%s] Set Prefer R Ratio Error: LV=%hu,WtAddr=0x%08x\n", __FUNCTION__, uLvIndex, pRatio);
    return -1;
}

static MS_S32 pAWB_GetPreferBRatio(cam_awb_handle_t *handle, MS_U16 uLvIndex, MS_U16 *pRatio)
{
    int iVar3;

    if (((uLvIndex) < 0x12) && (pRatio != NULL))
    {
        for (iVar3 = 0; iVar3 < 10; iVar3++)
            pRatio[iVar3] = handle->AwbPreferenceBGain[iVar3][(uLvIndex)];
        return 0;
    }
    CamOsPrintf("[%s] Get Prefer R Ratio Error: LV=%hu,WtAddr=0x%08x\n", __FUNCTION__, uLvIndex, pRatio);
    return -1;
}

static MS_S32 pAWB_SetPreferBRatio(cam_awb_handle_t *handle, MS_U16 uLvIndex, MS_U16 *pRatio)
{
    int iVar3;

    if (((uLvIndex) < 0x12) && (pRatio != NULL))
    {
        for (iVar3 = 0; iVar3 < 10; iVar3++)
            handle->AwbPreferenceBGain[iVar3][(uLvIndex)] = pRatio[iVar3];
        return 0;
    }
    CamOsPrintf("[%s] Set Prefer R Ratio Error: LV=%hu,WtAddr=0x%08x\n", __FUNCTION__, uLvIndex, pRatio);
    return -1;
}

static MS_S32 pAWB_GetWpWeight(cam_awb_handle_t *handle, MS_U16 *pWeight)
{
    MS_U16 *pMVar1;
    MS_U16 *pMVar2;
    MS_U16 *pMVar3;

    if (pWeight != NULL)
    {
        pMVar1 = pWeight + -1;
        pMVar2 = handle->AwbWpWeight;
        do
        {
            pMVar3 = pMVar2 + 1;
            pMVar1 = pMVar1 + 1;
            *pMVar1 = *pMVar2;
            pMVar2 = pMVar3;
        } while ((AWB_LIGHT_AREA *)pMVar3 != handle->AwbLightAreaHighPreTotal);
        return 0;
    }
    return -1;
}

static MS_S32 pAWB_SetWpWeight(cam_awb_handle_t *handle, MS_U16 *pWeight)
{
    MS_U16 *pMVar1;
    MS_U16 *pMVar2;

    if (pWeight != NULL)
    {
        pMVar2 = pWeight + -1;
        pMVar1 = handle->AwbWpWeight;
        do
        {
            pMVar2 = pMVar2 + 1;
            *pMVar1 = *pMVar2;
            pMVar1 = pMVar1 + 1;
        } while (pMVar2 != pWeight + 9);
        return 0;
    }
    return -1;
}

static MS_S32 pAWB_GetWeightWin(cam_awb_handle_t *handle, MS_U32 *pWeight)
{
    MS_S32 MVar1;

    if (pWeight == NULL)
    {
        MVar1 = -1;
    }
    else
    {
        memcpy(pWeight,handle->AwbWeightWin,0x144);
        MVar1 = 0;
    }
    return MVar1;
}

static MS_S32 pAWB_SetWeightWin(cam_awb_handle_t *handle, MS_U32 *pWeight)
{
    MS_S32 MVar1;

    if (pWeight == NULL)
    {
        MVar1 = -1;
    }
    else
    {
        memcpy(handle->AwbWeightWin,pWeight,0x144);
        pAWB_UpdateRegionWeightBase(handle);
        MVar1 = 0;
    }
    return MVar1;
}

static MS_S32 pAWB_GetWBIspGain(cam_awb_handle_t *handle, AWB_ISP_GAIN *IspGain)
{
    IspGain->Rgain = (handle->sCurIspGain).Rgain;
    IspGain->Grgain = (handle->sCurIspGain).Grgain;
    IspGain->Gbgain = (handle->sCurIspGain).Gbgain;
    IspGain->Bgain = (handle->sCurIspGain).Bgain;
    return 0;
}

static MS_S32 pAWB_GetColorTemp(cam_awb_handle_t *handle, MS_U16 *ColorTemp)
{
    *ColorTemp = handle->u2ColorTemp;
    return 0;
}

static void pAWB_ShowApiParameters(cam_awb_handle_t *handle)
{
    handle->uDbgApi = 0;
}

static void pAWB_SetBlockValidSize(cam_awb_handle_t *handle)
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
}

MS_S32 DoAwb(AwbHandle _handle, AwbInput_t *input_param, AwbOutput_t *output_param)
{
    MS_CAM_BOOL bAwbEnable;
    cam_awb_handle_t *awbhandle = (cam_awb_handle_t *)_handle;

    awbhandle->AwbInputParameter = input_param;
    awbhandle->AwbOutputParameter = output_param;
    bAwbEnable = awbhandle->AwbInputParameter->tAWBDebug->AWB_DEBUG_AWB_ENABLE;
    awbhandle->u4SyncFrameCnt = awbhandle->AwbInputParameter->nFrameCount;

    if (awbhandle->bDoInitFrameCnt == MS_TRUE)
    {
        awbhandle->u4InitFrameCnt = awbhandle->u4SyncFrameCnt;
        awbhandle->bDoInitFrameCnt = MS_FALSE;
    }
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
    AWB_MODE AVar2;
    AWB_Disable p_Var3;
    AWB_SetMode p_Var4;

    if (AWB_CONTROL_MANUAL >= ((AWB_CONTROL_MODE)mode))
    {
        if (((AWB_CONTROL_MODE)mode) == AWB_CONTROL_OFF)
        {
            p_Var3 = handle->pAWB_Disable;
        LAB_00091256:
            (*p_Var3)(handle);
        }
        else
        {
            if (((AWB_CONTROL_MODE)mode) == AWB_CONTROL_AUTO)
            {
                if (handle->eAwbCtrlMode == AWB_CONTROL_OFF)
                {
                    p_Var3 = handle->pAWB_Enable;
                    goto LAB_00091256;
                }
                p_Var4 = handle->pAWB_SetMode;
                AVar2 = AWB_MODE_AUTO;
            }
            else if (((AWB_CONTROL_MODE)mode) == AWB_CONTROL_MANUAL)
            {
                p_Var4 = handle->pAWB_SetMode;
                AVar2 = AWB_MODE_MANUAL;
            }
            else
            {
                (*handle->pAWB_SetScene)(handle,((AWB_CONTROL_MODE)mode) - AWB_CONTROL_AUTO);
                p_Var4 = handle->pAWB_SetMode;
                AVar2 = AWB_MODE_MANUAL;
            }
            (*p_Var4)(handle,AVar2);
        }
        handle->eAwbCtrlMode = ((AWB_CONTROL_MODE)mode);
        return 0;
    }
    CamOsPrintf("[%s] No support mode!!\n", __FUNCTION__);
    return -1;
}

static MS_S32 pAWB_GetControlMode(cam_awb_handle_t *handle, MS_U16 *mode)
{
    *mode = (MS_U16)handle->eAwbCtrlMode;
    return 0;
}

static MS_S32 pAWB_GetCTStatistics(cam_awb_handle_t *handle, MS_U16 *u2Width, MS_U16 *u2Height, MS_U16 *pStatisX, MS_U16 *pStatisY)
{
    int iVar1;
    int iVar3;
    int iVar4;
    MS_U16 MVar5;
    u32 uVar6;
    MS_U16 MVar7;
    int iVar9;
    u32 uVar10;
    u32 uVar12;

    if (pStatisX == NULL || pStatisY == NULL)
        return -1;
    iVar1 = ((int)(0x80) / (int)(handle->u2SubSampleX));
    if (0x3f < iVar1)
        iVar1 = 0x40;
    *u2Width = (MS_U16)iVar1;
    iVar1 = ((int)(0x5a) / (int)(handle->u2SubSampleY));
    *u2Height = (MS_U16)iVar1;
    iVar1 = 0;
    for (iVar9 = 0; iVar9 < (int)(u32)*u2Height; iVar9 = iVar9 + 1)
    {
        iVar4 = iVar9 << 7;
        for (iVar3 = iVar1; iVar3 - iVar1 < (int)(u32)*u2Width; iVar3 = iVar3 + 1)
        {
            if (((((handle->AwbInputParameter->pAwbStatis->Avgs[iVar4].uAvgR) < (handle->u2LumMax)) && (uVar12 = handle->u2LumMin, uVar12 < (handle->AwbInputParameter->pAwbStatis->Avgs[iVar4].uAvgR))) && (uVar6 = handle->AwbInputParameter->pAwbStatis->Avgs[iVar4].uAvgG, uVar6 < (handle->u2LumMax))) && (((uVar12 < uVar6 && (uVar10 = handle->AwbInputParameter->pAwbStatis->Avgs[iVar4].uAvgB, uVar10 < (handle->u2LumMax))) && ((uVar12 < uVar10 && (uVar6 != 0))))))
            {
                MVar7 = (MS_U16)(DivGTbl[uVar6] * (handle->AwbInputParameter->pAwbStatis->Avgs[iVar4].uAvgR) >> 8);
                MVar5 = (MS_U16)(DivGTbl[uVar6] * uVar10 >> 8);
            }
            else
            {
                MVar7 = 0;
                MVar5 = MVar7;
            }
            pStatisX[iVar3] = MVar7;
            pStatisY[iVar3] = MVar5;
            iVar4 = iVar4 + handle->u2SubSampleX;
        }
        iVar1 = iVar3;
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
    int i;
    MS_U16 calibArray[9];
    MS_U16 pColorTemp[10];

    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AWB_CALI_PREGAIN,calibArray);
    handle->u2CaliLightNum = calibArray[0];
    handle->asCaliGain[0].Rgain = calibArray[1];
    handle->asCaliGain[0].Bgain = calibArray[2];
    handle->asCaliGain[1].Rgain = calibArray[3];
    handle->asCaliGain[1].Bgain = calibArray[4];
    handle->asCaliGain[2].Rgain = calibArray[5];
    handle->asCaliGain[2].Bgain = calibArray[6];
    handle->asCaliGain[3].Rgain = calibArray[7];
    handle->asCaliGain[3].Bgain = calibArray[8];
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AWB_LIGHT_EXTRA,handle->pSpecialArea);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AWB_LIGHT_CT,handle->AwbLightArea);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AWB_COLOR_TEMP,pColorTemp);
    for (i = 0; i < 10; i++)
    {
        handle->pCtCurve[i].ColorTemp = pColorTemp[i];
        handle->pCtCurve[i].Rgain = 0x32000 / (handle->AwbLightArea[i].P0_X + handle->AwbLightArea[i].P3_X);
        handle->pCtCurve[i].Bgain = 0x32000 / (handle->AwbLightArea[i].P0_Y + handle->AwbLightArea[i].P1_Y);
    }
    pAWB_UpdateLightAeraHighPrecision(handle);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AWB_LIGHT_START,&handle->uLightStart);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AWB_LIGHT_END,&handle->uLightEnd);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AWB_LIGHT_WEIGHT,handle->AwbLvWeight);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AWB_DEFAULT_RATIO,handle->AwbDefaultGainPercent);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AWB_PERFER_R_RATIO,handle->AwbPreferenceRGain);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AWB_PERFER_B_RATIO,handle->AwbPreferenceBGain);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AWB_PRESET_GAIN,handle->AwbLightGain);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AWB_PURECOLOR_CFG,handle->AwbPureColorCfg);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AWB_LUM_MAX,&handle->u2LumMax);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AWB_LUM_MIN,&handle->u2LumMin);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AWB_COUNT_THD,&handle->u2CountThd);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AWB_SPEED,&handle->uSpeed);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AWB_CONV_THD,&handle->u2CnvgThd);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AWB_CONV_OUT_THD,&handle->u2CnvgOutThd);
    if (handle->u2CnvgOutThd < handle->u2CnvgThd)
        handle->u2CnvgOutThd = handle->u2CnvgThd + 0x20;
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AWB_AREA_USER_MAX,&handle->u2AreaSizeMax);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AWB_AREA_SCALE_MAX,&handle->uAreaScaleMax);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AWB_MIX_THIRD_THD,&handle->uMixThirdThd);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AWB_LOW_LUX_THD,&handle->u2LowLuxThd);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AWB_LOW_LUX_BLK_X,&handle->u2StatisBlkValidLowLuxX );
    if (handle->u2StatisBlkValidLowLuxX < 4)
        handle->u2StatisBlkValidLowLuxX = 10;
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AWB_LOW_LUX_BLK_Y,&handle->u2StatisBlkValidLowLuxY );
    if (handle->u2StatisBlkValidLowLuxY < 4)
        handle->u2StatisBlkValidLowLuxY = 8;
    memcpy(handle->AwbCaliLightArea,handle->AwbLightArea,handle->uLightNum << 5);
    memcpy(handle->AwbCaliSpecialArea,handle->AwbSpecialArea,0x100);
    memcpy(handle->AwbCaliLightGain,handle->AwbLightGain,0x48);
    handle->bForceUpdate = MS_TRUE;
    return 0;
}

static MS_S32 pAWB_SetParamToCfg(cam_awb_handle_t *handle)
{
    MS_U16 calibArray[9];

    cfg_setcfgbyenum(handle->isp_dbg_buf_handle,DBG_AWB_STATISTICS_W,&handle->u2StatisW);
    cfg_setcfgbyenum(handle->isp_dbg_buf_handle,DBG_AWB_STATISTICS_H,&handle->u2StatisH);
    calibArray[0] = handle->u2CaliLightNum;
    calibArray[1] = (MS_U16)handle->asCaliGain[0].Rgain;
    calibArray[2] = (MS_U16)handle->asCaliGain[0].Bgain;
    calibArray[3] = (MS_U16)handle->asCaliGain[1].Rgain;
    calibArray[4] = (MS_U16)handle->asCaliGain[1].Bgain;
    calibArray[5] = (MS_U16)handle->asCaliGain[2].Rgain;
    calibArray[6] = (MS_U16)handle->asCaliGain[2].Bgain;
    calibArray[7] = (MS_U16)handle->asCaliGain[3].Rgain;
    calibArray[8] = (MS_U16)handle->asCaliGain[3].Bgain;
    cfg_setcfgbyenum(handle->isp_dbg_buf_handle,DBG_AWB_CALI_PREGAIN,calibArray);
    cfg_setcfgbyenum(handle->isp_dbg_buf_handle,DBG_AWB_LIGHT_START,&handle->uLightStart);
    cfg_setcfgbyenum(handle->isp_dbg_buf_handle,DBG_AWB_LIGHT_END,&handle->uLightEnd);
    cfg_setcfgbyenum(handle->isp_dbg_buf_handle,DBG_AWB_LIGHT_CT,handle->pLightArea);
    cfg_setcfgbyenum(handle->isp_dbg_buf_handle,DBG_AWB_LIGHT_EXTRA,handle->pSpecialArea);
    cfg_setcfgbyenum(handle->isp_dbg_buf_handle,DBG_AWB_COUNT_THD,&handle->u2CountThd);
    cfg_setcfgbyenum(handle->isp_dbg_buf_handle,DBG_AWB_SPEED,&handle->uSpeed);
    cfg_setcfgbyenum(handle->isp_dbg_buf_handle,DBG_AWB_CONV_THD,&handle->u2CnvgThd);
    cfg_setcfgbyenum(handle->isp_dbg_buf_handle,DBG_AWB_CONV_OUT_THD,&handle->u2CnvgOutThd);
    cfg_setcfgbyenum(handle->isp_dbg_buf_handle,DBG_AWB_LOW_LUX_THD,&handle->u2LowLuxThd);
    cfg_setcfgbyenum(handle->isp_dbg_buf_handle,DBG_AWB_LOW_LUX_BLK_X,&handle->u2StatisBlkValidLowLuxX );
    cfg_setcfgbyenum(handle->isp_dbg_buf_handle,DBG_AWB_LOW_LUX_BLK_Y,&handle->u2StatisBlkValidLowLuxY );
    cfg_setcfgbyenum(handle->isp_dbg_buf_handle,DBG_AWB_IMAGE_GAIN,&handle->sCurIspGain);
    cfg_setcfgbyenum(handle->isp_dbg_buf_handle,DBG_AWB_GAIN,handle->asLightGain);
    cfg_setcfgbyenum(handle->isp_dbg_buf_handle,DBG_AWB_FIRST_LIGHT,&handle->uLightFirst);
    cfg_setcfgbyenum(handle->isp_dbg_buf_handle,DBG_AWB_SECOND_LIGHT,&handle->uLightSecond);
    cfg_setcfgbyenum(handle->isp_dbg_buf_handle,DBG_AWB_PRE_FIRST_LIGHT,&handle->uPreLightFirst);
    cfg_setcfgbyenum(handle->isp_dbg_buf_handle,DBG_AWB_PRE_SECOND_LIGHT,&handle->uPreLightSecond);
    cfg_setcfgbyenum(handle->isp_dbg_buf_handle,DBG_AWB_LVVALUE,&handle->u4LvValue);
    return 0;
}

static void pAWB_GetDebugLevel(cam_awb_handle_t *handle)
{
    handle->uDbgLevel = (MS_U8)handle->AwbInputParameter->tAWBDebug->AWB_DEBUG_LEVEL;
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
    handle->pAWB_InitCaliParam = pAWB_InitCaliParam;
    handle->pAWB_Process = pAWB_Process;
    handle->pAWB_SetGain = pAWB_SetGain;
    handle->pAWB_GetGain = pAWB_GetGain;
    handle->pAWB_GetLockStatus = pAWB_GetLockStatus;
    handle->pAWB_GetLockSupport = pAWB_GetLockSupport;
    handle->pAWB_CalcSumGain = pAWB_CalcSumGain;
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
    handle->pAWB_GetGoldenLightArea = pAWB_GetGoldenLightArea;
    handle->pAWB_SetGoldenLightArea = pAWB_SetGoldenLightArea;
    handle->pAWB_GetCurLightArea = pAWB_GetCurLightArea;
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
    cam_awb_handle_t *handle;

    handle = (cam_awb_handle_t *)CamOsMemCalloc(1,sizeof(cam_awb_handle_t));
    handle->AwbInputParameter = pInput;
    handle->AwbOutputParameter = pOutput;
    handle->isp_dbg_buf_handle = CfgHandle;
    (handle->sInitGain).Rgain = pInput->InitRgain;
    (handle->sInitGain).Ggain = pInput->InitGgain;
    (handle->sInitGain).Bgain = pInput->InitBgain;
    pAWB_InitFuncPtr(handle);
    pAWB_InitParameters(handle);
    return handle;
}

MS_S32 AwbRelease(AwbHandle Handle)
{
    cam_awb_handle_t *awb_handle = (cam_awb_handle_t *)Handle;

    if (awb_handle != NULL)
        CamOsMemRelease(awb_handle);
    return 0;
}
