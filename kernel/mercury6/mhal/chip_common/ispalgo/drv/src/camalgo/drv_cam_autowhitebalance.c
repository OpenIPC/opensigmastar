#include "cam_os_wrapper.h"
#include "../../../../common/mhal_common.h"
#include "../../../../../include/common/mhal_cmdq.h"
#include "../../../../isp/common/drv_ms_isp_general.h"
#include "../../../hal/mercury6/inc/common/dbg_id.h"
#include "../../pub/drv_ms_rwcfg.h"
#include "../../../../mload/hal/mercury6/inc/hal_mload.h"
#include "../../../../isp/drv/pub/drv_isp_shadow.h"
#include "../../../hal/mercury6/inc/camalgo/iq_apiset.h"
#include "../../pub/mi_isp_3a_datatype.h"
#include "../../pub/isp_3a_if.h"
#include "../../inc/camalgo/drv_cam_autowhitebalance.h"

int Compare(const void *a, const void *b);
MS_U32 _InterpXBase(MS_U32 Xin, MS_U32 XinL, MS_U32 XinR, MS_U32 YinL, MS_U32 YinR, MS_U32 Base, MS_S32 BaseHalf);
MS_S32 pAWB_GetParamFromCfg(cam_awb_handle_t *handle);
inline MS_S32 pAWB_RBgainToXY(cam_awb_handle_t *handle, MS_U16 nRgain, MS_U16 nBgain, MS_S32 *x, MS_S32 *y);
MS_S32 pAWB_UpdateLightAeraHighPrecision(cam_awb_handle_t *handle);
MS_S32 pAWB_GetLightArea(cam_awb_handle_t *handle, AWB_LIGHT_AREA *plightarea, MS_U32 lightnum, MS_S32 x, MS_S32 y, MS_U16 StartIdx, MS_U16 EndIdx);
MS_S32 pAWB_GetLightAreaUser(cam_awb_handle_t *handle, MS_S32 x, MS_S32 y, MS_U8 *nLightIdx, MS_CAM_BOOL *bExclude);
void pAWB_GetLightAreaHighPrecisionCount(cam_awb_handle_t *handle, AWB_LIGHT_AREA *plightarea, MS_U32 lightnum, int x, int y, int index);
MS_S32 pAWB_GetLightWeight(cam_awb_handle_t *handle, MS_U16 lightsouce, MS_U32 lv, MS_U16 *weight);
MS_S32 pAWB_GetWeight(cam_awb_handle_t *handle, MS_U16 *weight_table, MS_U32 lv, MS_U16 *weight);
MS_U32 pAWB_GetBlendValue(cam_awb_handle_t *handle, MS_U32 weight1, MS_U32 weight2, MS_U16 value1, MS_U16 value2);
inline MS_U32 pAWB_GetSmoothBySpeed(cam_awb_handle_t *handle, MS_U8 uSpeed, MS_U32 curr_value, MS_U32 final_value);
MS_U32 pAWB_Ccm_Inter(MS_U32 showMSG, MS_U32 doInter, MS_U32 xin, MS_U32 xinL, MS_U32 xinR, MS_U32 yinL, MS_U32 yinR);
MS_S32 pAWB_ColorTempToGain(cam_awb_handle_t *handle, MS_U32 nCT, MS_U32 *nCtRgain, MS_U32 *nCtBgain);
MS_S32 pAWB_SetBlockValidSize(cam_awb_handle_t *handle);
MS_S32 pAWB_GetStatisticsExt(cam_awb_handle_t *handle);
MS_S32 pAWB_Process(cam_awb_handle_t *handle);
MS_CAM_BOOL pAWB_GetLightSource(cam_awb_handle_t *handle);
inline MS_CAM_BOOL pAWB_GetUserLight(cam_awb_handle_t *handle);
void pAWB_GetLightGain_GrayWorld(cam_awb_handle_t *handle, MS_U32 *rgain, MS_U32 *bgain);
void pAWB_GetLightGain_Balance(cam_awb_handle_t *handle, MS_U32 *rgain, MS_U32 *bgain);
void pAWB_GetLightGain_Normal(cam_awb_handle_t *handle, MS_U32 *rgain, MS_U32 *bgain);
void pAWB_GetUserGain(cam_awb_handle_t *handle, MS_U32 *rgain, MS_U32 *bgain);
inline MS_S32 pAWB_GetDaylightGain(cam_awb_handle_t *handle, MS_U32 *rgain, MS_U32 *bgain);
inline MS_CAM_BOOL pAWB_GetPrevGain(cam_awb_handle_t *handle, MS_U32 *rgain, MS_U32 *bgain);
void pAWB_MixDaylightGain(cam_awb_handle_t *handle, MS_U32 default_rgain, MS_U32 default_bgain, MS_U32 *rgain, MS_U32 *bgain);
void pAWB_MixUserGain(cam_awb_handle_t *handle, MS_U32 *rgain, MS_U32 *bgain);
void pAWB_GetPreferenceGain(cam_awb_handle_t *handle, MS_U32 *rgain, MS_U32 *bgain);
MS_CAM_BOOL pAWB_CalcGain(cam_awb_handle_t *handle);
MS_CAM_BOOL pAWB_isConverged(cam_awb_handle_t *handle);
MS_S32 pAWB_GainStrength(cam_awb_handle_t *handle);
MS_S32 pAWB_CheckGain(cam_awb_handle_t *handle);
MS_S32 pAWB_ApplyGain(cam_awb_handle_t *handle);
MS_CAM_BOOL pAWB_CheckRefWhitePoint(cam_awb_handle_t *handle);
MS_CAM_BOOL pAWB_MultiLS_Check(cam_awb_handle_t *handle);
MS_CAM_BOOL pAWB_MultiLS_CountSmooth(cam_awb_handle_t *handle, MS_U32 *LightCountSmooth);
MS_CAM_BOOL pAWB_MultiLS_PeakCheck(cam_awb_handle_t *handle, MS_U32 *LightCountSmooth, MS_U8 *PeakCount, MS_U8 *PeakFirstInd, MS_U8 *PeakSecondInd, MS_U16 *PeakFirstCount, MS_U16 *PeakSecondCount);
MS_CAM_BOOL pAWB_MultiLS_TargetRatioCalc(cam_awb_handle_t *handle, MS_U8 PeakFirstInd, MS_U8 PeakSecondInd, MS_U16 PeakFirstCount, MS_U16 PeakSecondCount);
MS_CAM_BOOL pAWB_MultiLS_RatioSlowChange(cam_awb_handle_t *handle);
MS_CAM_BOOL pAWB_MultiLS_CaliCcmCalc(cam_awb_handle_t *handle);
MS_U16 pAWB_CalcColorTempByWeight(cam_awb_handle_t *handle);
void pAWB_ManualGain(cam_awb_handle_t *handle);
void pAWB_CTManualGain(cam_awb_handle_t *handle);
static MS_S32 pAWB_SetApiState(cam_awb_handle_t *handle, AWB_API_STATE state);
static MS_S32 pAWB_GetApiState(cam_awb_handle_t *handle, AWB_API_STATE *state);
static inline MS_S32 pAWB_SetApiMode(cam_awb_handle_t *handle, AWB_API_MODE mode);
static MS_S32 pAWB_GetApiMode(cam_awb_handle_t *handle, AWB_API_MODE *mode);
static MS_S32 pAWB_SetMwbAttr(cam_awb_handle_t *handle, MWB_PARAMS *sMwbAttr);
static MS_S32 pAWB_GetMwbAttr(cam_awb_handle_t *handle, MWB_PARAMS *pMwbAttr);
static MS_S32 pAWB_SetConvergeSpeed(cam_awb_handle_t *handle, MS_U8 speed);
static MS_S32 pAWB_GetConvergeSpeed(cam_awb_handle_t *handle, MS_U8 *speed);
static MS_S32 pAWB_SetConvergeThd(cam_awb_handle_t *handle, MS_U8 InThreshold, MS_U8 OutThreshold);
static MS_S32 pAWB_GetConvergeThd(cam_awb_handle_t *handle, MS_U8 *InThreshold, MS_U8 *OutThreshold);
static MS_S32 pAWB_SetAwbAlgMode(cam_awb_handle_t *handle, AWB_ALG_MODE eAwbAlgMode);
static MS_S32 pAWB_GetAwbAlgMode(cam_awb_handle_t *handle, MS_U16 *eAwbAlgMode);
static MS_S32 pAWB_SetAwbAdvMode(cam_awb_handle_t *handle, MS_U16 eAwbAdvMode);
static MS_S32 pAWB_GetAwbAdvMode(cam_awb_handle_t *handle, MS_U16 *eAwbAdvMode);
static MS_S32 pAWB_SetGainStrength(cam_awb_handle_t *handle, MS_U8 RGstreh, MS_U8 BGstreh);
static MS_S32 pAWB_GetGainStrength(cam_awb_handle_t *handle, MS_U8 *RGstreh, MS_U8 *BGstreh);
static MS_S32 pAWB_SetCtLimit(cam_awb_handle_t *handle, AWB_CTLIMIT sCtLimit);
static MS_S32 pAWB_GetCtLimit(cam_awb_handle_t *handle, AWB_CTLIMIT *sCtLimit);
static inline MS_S32 pAWB_SetLvColorTempWeight(cam_awb_handle_t *handle, MS_U16 uLvIndex, MS_U16 *pWeight);
static inline MS_S32 pAWB_GetLvColorTempWeight(cam_awb_handle_t *handle, MS_U16 uLvIndex, MS_U16 *pWeight);
static inline MS_S32 pAWB_SetPreferRRatio(cam_awb_handle_t *handle, MS_U16 uLvIndex, MS_U16 *pRatio);
static inline MS_S32 pAWB_GetPreferRRatio(cam_awb_handle_t *handle, MS_U16 uLvIndex, MS_U16 *pRatio);
static inline MS_S32 pAWB_SetPreferBRatio(cam_awb_handle_t *handle, MS_U16 uLvIndex, MS_U16 *pRatio);
static inline MS_S32 pAWB_GetPreferBRatio(cam_awb_handle_t *handle, MS_U16 uLvIndex, MS_U16 *pRatio);
static inline MS_S32 pAWB_SetWpWeight(cam_awb_handle_t *handle, MS_U16 *pWeight);
static inline MS_S32 pAWB_GetWpWeight(cam_awb_handle_t *handle, MS_U16 *pWeight);
static MS_S32 pAWB_SetWeightWin(cam_awb_handle_t *handle, MS_U32 *pWeight);
static MS_S32 pAWB_GetWeightWin(cam_awb_handle_t *handle, MS_U32 *pWeight);
static MS_S32 pAWB_SetUserExtraArea(cam_awb_handle_t *handle, ADV_PARAMS pExtraAttr);
static MS_S32 pAWB_GetUserExtraArea(cam_awb_handle_t *handle, ADV_PARAMS *pExtraAttr);
static inline MS_S32 pAWB_SetCTMwb(cam_awb_handle_t *handle, CTMWB_PARAMS *sCTMwb);
static MS_S32 pAWB_GetCTMwb(cam_awb_handle_t *handle, CTMWB_PARAMS *pCTMwb);
static MS_S32 pAWB_SetStabilizer(cam_awb_handle_t *handle, AWB_STABILIZER_PARAM *pStabilizer);
static MS_S32 pAWB_GetStabilizer(cam_awb_handle_t *handle, AWB_STABILIZER_PARAM *pStabilizer);
static MS_S32 pAWB_SetDayNightDetectionParam(cam_awb_handle_t *handle, AWB_DAYNIGHT_DETECTION_PARAM *sDNDetectParam);
static MS_S32 pAWB_GetDayNightDetectionParam(cam_awb_handle_t *handle, AWB_DAYNIGHT_DETECTION_PARAM *sDNDetectParam);
static MS_S32 pAWB_SetGoldenLightArea(cam_awb_handle_t *handle, AWB_CT_CALIB_S *pLightArea);
static MS_S32 pAWB_GetGoldenLightArea(cam_awb_handle_t *handle, AWB_CT_CALIB_S *pLightArea);
static MS_S32 pAWB_GetCurLightArea(cam_awb_handle_t *handle, AWB_CT_PARAMS_S *pLightArea);
static inline MS_S32 pAWB_GetCTStatistics(cam_awb_handle_t *handle, MS_U16 *u2Width, MS_U16 *u2Height, MS_U16 *pStatisX, MS_U16 *pStatisY);
MS_S32 pAWB_GetAreaOffset(cam_awb_handle_t *handle, MS_S32 PArea, MS_S32 PDefault, MS_S32 PCali, MS_S32 Ratio);
MS_S32 pAWB_CaliLightArea(cam_awb_handle_t *handle, AWB_LIGHT_AREA *pCaliLightArea, MS_S32 DefaultRG_H, MS_S32 DefaultBG_H, MS_S32 CaliRG_H, MS_S32 CaliBG_H, MS_S32 X_Ratio, MS_S32 Y_Ratio);
MS_S32 pAWB_InitCaliParam(cam_awb_handle_t *handle, MS_CAM_BOOL bLock);
inline MS_S32 pAWB_VerifyUnitCalibration(cam_awb_handle_t *handle, AWB_UNIT_CALIB_ATTR_S *sCalibData);
static MS_S32 pAWB_ApplyUnitCalibration(cam_awb_handle_t *handle, AWB_UNIT_CALIB_ATTR_S *sCalibData);
MS_S32 DoAwb(AwbHandle _handle, AwbInput_t *input_param, AwbOutput_t *output_param);
void pAWB_InitGain(cam_awb_handle_t *handle);
void pAWB_InitFuncPtr(cam_awb_handle_t *handle);
MS_U32 pAWB_InitParameters(cam_awb_handle_t *handle);
AwbHandle AwbInit(ISP_DBGBUF_HANDLE CfgHandle, AwbInput_t *pInput, AwbOutput_t *pOutput);
MS_S32 AwbRelease(AwbHandle Handle);
void pAWB_ShowDebugLog(cam_awb_handle_t *handle);
inline void pAWB_ShowApiParameters(cam_awb_handle_t *handle);
void pAWB_GetDebugLevel(cam_awb_handle_t *handle);
void pAWB_SetDebugParam(cam_awb_handle_t *handle);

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

MS_U16 AwbPreferenceGain[10][18] =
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

AWB_LIGHT_AREA AwbLightUserArea[4] =
{
    {1, 1, 1, 1, 1, 1, 1, 1},
    {1, 1, 1, 1, 1, 1, 1, 1},
    {1, 1, 1, 1, 1, 1, 1, 1},
    {1, 1, 1, 1, 1, 1, 1, 1},
};

AWB_LIGHT_USER AwbLightUserParam[4];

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

MS_S32 pAWB_GetParamFromCfg(cam_awb_handle_t *handle)
{
    MS_S32 i;
    MS_U16 pColorTemp[10];

    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AWB_SPEED, &handle->AwbParam.Awb.uSpeed);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AWB_CONV_THD, &handle->AwbParam.Awb.uConvInThd);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AWB_CONV_OUT_THD, &handle->AwbParam.Awb.uConvOutThd);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AWB_COUNT_THD, &handle->AwbParam.u2CountThd);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AWB_LIGHT_CT, handle->AwbParam.stAwbLightArea);
    handle->pLightArea = handle->AwbParam.stAwbLightArea;
    pAWB_UpdateLightAeraHighPrecision(handle);
    memcpy(handle->AwbParam.stAwbCaliLightArea, handle->AwbParam.stAwbLightArea, sizeof(handle->AwbParam.stAwbCaliLightArea));
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AWB_COLOR_TEMP, pColorTemp);
    for (i = 0; i < 10; i++)
    {
        handle->AwbParam.stAwbCtCurve[i].u2ColorTemp = pColorTemp[i];
        handle->AwbParam.stAwbCtCurve[i].u2Rgain = 204800 / (handle->AwbParam.stAwbLightArea[i].P0_X + handle->AwbParam.stAwbLightArea[i].P3_X);
        handle->AwbParam.stAwbCtCurve[i].u2Bgain = 204800 / (handle->AwbParam.stAwbLightArea[i].P0_Y + handle->AwbParam.stAwbLightArea[i].P1_Y);
    }
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AWB_LIGHT_START, &handle->AwbParam.u2LightStart);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AWB_LIGHT_END, &handle->AwbParam.u2LightEnd);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AWB_LIGHT_WEIGHT, handle->AwbParam.Awb.u2LvWeight);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AWB_PERFER_R_RATIO, handle->AwbParam.Awb.u2PreferRRatio);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AWB_PERFER_B_RATIO, handle->AwbParam.Awb.u2PreferBRatio);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AWB_LUM_MAX, &handle->AwbParam.u2LumMax);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AWB_LUM_MIN, &handle->AwbParam.u2LumMin);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AWB_MIX_THIRD_THD, &handle->AwbParam.uMixThirdThd);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AWB_DEFAULT_RATIO, handle->AwbParam.u2AwbDefaultGainPercent);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AWB_LOW_LUX_THD, &handle->AwbParam.u2LowLuxThd);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AWB_LOW_LUX_BLK_X, &handle->AwbParam.u2StatisBlkValidLowLuxX);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AWB_LOW_LUX_BLK_Y, &handle->AwbParam.u2StatisBlkValidLowLuxY);
    return 0;
}

inline MS_S32 pAWB_RBgainToXY(cam_awb_handle_t *handle, MS_U16 nRgain, MS_U16 nBgain, MS_S32 *x, MS_S32 *y)
{
    MS_S32 nX;
    MS_S32 nY;

    nX = 102400 / nRgain;
    nY = 102400 / nBgain;
    *x = nX;
    *y = nY;
    return 0;
}

MS_S32 pAWB_UpdateLightAeraHighPrecision(cam_awb_handle_t *handle)
{
    int i;
    int j;

    for (i = 0; i < 19; i++)
    {
        j = i / 2;
        if (i % 2 == 0)
        {
            handle->AwbParam.stAwbLightAreaHighPreTotal[i].P0_X = handle->pLightArea[j].P0_X;
            handle->AwbParam.stAwbLightAreaHighPreTotal[i].P0_Y = handle->pLightArea[j].P0_Y;
            handle->AwbParam.stAwbLightAreaHighPreTotal[i].P1_X = handle->pLightArea[j].P1_X;
            handle->AwbParam.stAwbLightAreaHighPreTotal[i].P1_Y = handle->pLightArea[j].P1_Y;
            handle->AwbParam.stAwbLightAreaHighPreTotal[i].P2_X = handle->pLightArea[j].P2_X;
            handle->AwbParam.stAwbLightAreaHighPreTotal[i].P2_Y = handle->pLightArea[j].P2_Y;
            handle->AwbParam.stAwbLightAreaHighPreTotal[i].P3_X = handle->pLightArea[j].P3_X;
            handle->AwbParam.stAwbLightAreaHighPreTotal[i].P3_Y = handle->pLightArea[j].P3_Y;
        }
        else
        {
            handle->AwbParam.stAwbLightAreaHighPreTotal[i].P0_X = (handle->pLightArea[j].P0_X + handle->pLightArea[j + 1].P0_X) / 2;
            handle->AwbParam.stAwbLightAreaHighPreTotal[i].P0_Y = (handle->pLightArea[j].P0_Y + handle->pLightArea[j + 1].P0_Y) / 2;
            handle->AwbParam.stAwbLightAreaHighPreTotal[i].P1_X = (handle->pLightArea[j].P1_X + handle->pLightArea[j + 1].P1_X) / 2;
            handle->AwbParam.stAwbLightAreaHighPreTotal[i].P1_Y = (handle->pLightArea[j].P1_Y + handle->pLightArea[j + 1].P1_Y) / 2;
            handle->AwbParam.stAwbLightAreaHighPreTotal[i].P2_X = (handle->pLightArea[j].P2_X + handle->pLightArea[j + 1].P2_X) / 2;
            handle->AwbParam.stAwbLightAreaHighPreTotal[i].P2_Y = (handle->pLightArea[j].P2_Y + handle->pLightArea[j + 1].P2_Y) / 2;
            handle->AwbParam.stAwbLightAreaHighPreTotal[i].P3_X = (handle->pLightArea[j].P3_X + handle->pLightArea[j + 1].P3_X) / 2;
            handle->AwbParam.stAwbLightAreaHighPreTotal[i].P3_Y = (handle->pLightArea[j].P3_Y + handle->pLightArea[j + 1].P3_Y) / 2;
        }
    }
    return 0;
}

MS_S32 pAWB_GetLightArea(cam_awb_handle_t *handle, AWB_LIGHT_AREA *plightarea, MS_U32 lightnum, MS_S32 x, MS_S32 y, MS_U16 StartIdx, MS_U16 EndIdx)
{
    MS_S32 index;
    MS_S32 light_area = lightnum;
    MS_S32 ratio;
    MS_S32 bound;

    for (index = StartIdx; index <= EndIdx; index++)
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

MS_S32 pAWB_GetLightAreaUser(cam_awb_handle_t *handle, MS_S32 x, MS_S32 y, MS_U8 *nLightIdx, MS_CAM_BOOL *bExclude)
{
    MS_S32 light_area;

    light_area = pAWB_GetLightArea(handle, handle->AwbParam.stAwbLightUserArea, 4, x, y, 0, 3);
    if (light_area < 4)
    {
        *nLightIdx = light_area;
        *bExclude = handle->AwbParam.Adv.stUserArea[light_area].bExclude;
    }
    else
    {
        *nLightIdx = 4;
    }
    return light_area;
}

static void pAWB_CountLightAreaHighPrecision(cam_awb_handle_t *handle, AWB_LIGHT_AREA *plightarea, int x, int y, IspAwbStatis_t *pStatis, int index)
{
    int CtInd;

    for (CtInd = handle->AwbParam.u2LightStart * 2; CtInd <= handle->AwbParam.u2LightEnd * 2; CtInd++)
    {
        if (plightarea[CtInd].P0_X <= x && x <= plightarea[CtInd].P2_X && plightarea[CtInd].P1_Y <= y && y <= plightarea[CtInd].P0_Y)
        {
            handle->sLightCountHighPre[CtInd].u4Count++;
            handle->sLightCountHighPre[CtInd].u4SumR += pStatis->Avgs[index].uAvgR;
            handle->sLightCountHighPre[CtInd].u4SumG += pStatis->Avgs[index].uAvgG;
            handle->sLightCountHighPre[CtInd].u4SumB += pStatis->Avgs[index].uAvgB;
        }
    }
}

void pAWB_GetLightAreaHighPrecisionCount(cam_awb_handle_t *handle, AWB_LIGHT_AREA *plightarea, MS_U32 lightnum, int x, int y, int index)
{
    pAWB_CountLightAreaHighPrecision(handle, plightarea, x, y, handle->AwbInputParameter->pAwbStatis, index);
}

MS_S32 pAWB_GetLightWeight(cam_awb_handle_t *handle, MS_U16 lightsouce, MS_U32 lv, MS_U16 *weight)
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
        if (handle->AwbParam.Awb.u2LvWeight[lightsouce][i] > max_weight)
            max_weight = handle->AwbParam.Awb.u2LvWeight[lightsouce][i];
    }

    if (lv < 170)
    {
        lv_index = lv / 10;
        pointnum = lv % 10;
        weight1 = handle->AwbParam.Awb.u2LvWeight[lightsouce][lv_index];
        if (pointnum == 0)
        {
            *weight = weight1;
        }
        else
        {
            weight2 = handle->AwbParam.Awb.u2LvWeight[lightsouce][lv_index + 1];
            final_weight = (pointnum * (weight2 - weight1)) / 10 + weight1;
            if (final_weight < 0)
                *weight = 0;
            else if (final_weight > max_weight)
                *weight = max_weight;
            else
                *weight = final_weight;
        }
    }
    else
    {
        *weight = handle->AwbParam.Awb.u2LvWeight[lightsouce][17];
    }
    return 0;
}

MS_S32 pAWB_GetWeight(cam_awb_handle_t *handle, MS_U16 *weight_table, MS_U32 lv, MS_U16 *weight)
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

MS_U32 pAWB_GetBlendValue(cam_awb_handle_t *handle, MS_U32 weight1, MS_U32 weight2, MS_U16 value1, MS_U16 value2)
{
    MS_U16 weight;
    MS_U32 total;
    MS_U32 p1;
    MS_U32 p2;

    total = weight1 + weight2;
    p1 = (weight1 * 100) / total;
    p2 = (weight2 * 100) / total;
    weight = (value1 * p1 + value2 * p2) / 100;
    return weight;
}

inline MS_U32 pAWB_GetSmoothBySpeed(cam_awb_handle_t *handle, MS_U8 uSpeed, MS_U32 curr_value, MS_U32 final_value)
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

MS_S32 pAWB_ColorTempToGain(cam_awb_handle_t *handle, MS_U32 nCT, MS_U32 *nCtRgain, MS_U32 *nCtBgain)
{
    MS_S32 nRgain = 1;
    MS_S32 nBgain = 1;
    MS_S32 gain_offset;
    MS_S32 gain_total;
    MS_S32 ct_offset;
    MS_S32 ct_total;
    MS_S32 index;
    MS_S32 nReturn = -1;

    for (index = 0; index < 10; index++)
    {
        if (handle->AwbParam.stAwbCtCurve[index].u2ColorTemp <= nCT)
            break;
    }

    if (index < 10)
    {
        if (index == 0)
        {
            nRgain = handle->AwbParam.stAwbCtCurve[0].u2Rgain;
            nBgain = handle->AwbParam.stAwbCtCurve[0].u2Bgain;
            nReturn = 0;
        }
        else
        {
            ct_total = handle->AwbParam.stAwbCtCurve[index - 1].u2ColorTemp - handle->AwbParam.stAwbCtCurve[index].u2ColorTemp;
            if (ct_total > 0)
            {
                ct_offset = nCT - handle->AwbParam.stAwbCtCurve[index].u2ColorTemp;

                gain_total = handle->AwbParam.stAwbCtCurve[index - 1].u2Rgain - handle->AwbParam.stAwbCtCurve[index].u2Rgain;
                gain_offset = (ct_offset * gain_total) / ct_total;
                nRgain = handle->AwbParam.stAwbCtCurve[index].u2Rgain + gain_offset;
                if (nRgain < 1)
                    nRgain = 1;

                gain_total = handle->AwbParam.stAwbCtCurve[index - 1].u2Bgain - handle->AwbParam.stAwbCtCurve[index].u2Bgain;
                gain_offset = (ct_offset * gain_total) / ct_total;
                nBgain = handle->AwbParam.stAwbCtCurve[index].u2Bgain + gain_offset;
                if (nBgain < 1)
                    nBgain = 1;

                nReturn = 0;
            }
        }
    }

    *nCtRgain = nRgain;
    *nCtBgain = nBgain;
    return nReturn;
}

MS_S32 pAWB_SetBlockValidSize(cam_awb_handle_t *handle)
{
    if (handle->u4LvValue > handle->AwbParam.u2LowLuxThd)
    {
        if (handle->AwbInputParameter->tBlock.u2BlkVaild_x != handle->AwbParam.u2StatisBlkValidX || handle->AwbInputParameter->tBlock.u2BlkVaild_y != handle->AwbParam.u2StatisBlkValidY)
        {
            handle->AwbParam.u2StatisBlkValidX = handle->AwbInputParameter->tBlock.u2BlkVaild_x;
            handle->AwbParam.u2StatisBlkValidY = handle->AwbInputParameter->tBlock.u2BlkVaild_y;
        }
    }
    else
    {
        if (handle->AwbInputParameter->tBlock.u2BlkValidLowLux_x != handle->AwbParam.u2StatisBlkValidX || handle->AwbInputParameter->tBlock.u2BlkValidLowLux_y != handle->AwbParam.u2StatisBlkValidY)
        {
            handle->AwbParam.u2StatisBlkValidX = handle->AwbInputParameter->tBlock.u2BlkValidLowLux_x;
            handle->AwbParam.u2StatisBlkValidY = handle->AwbInputParameter->tBlock.u2BlkValidLowLux_y;
        }
    }

    handle->AwbOutputParameter->nSize = handle->AwbInputParameter->nSize;
    handle->AwbOutputParameter->tCrop = handle->AwbInputParameter->tCrop;
    handle->AwbOutputParameter->tBlock.u2BlkNum_x = handle->AwbInputParameter->tBlock.u2BlkNum_x;
    handle->AwbOutputParameter->tBlock.u2BlkNum_y = handle->AwbInputParameter->tBlock.u2BlkNum_y;
    handle->AwbOutputParameter->tBlock.u2BlkVaild_x = handle->AwbParam.u2StatisBlkValidX;
    handle->AwbOutputParameter->tBlock.u2BlkVaild_y = handle->AwbParam.u2StatisBlkValidY;
    handle->AwbOutputParameter->tBlock.u2BlkValidLowLux_x = handle->AwbInputParameter->tBlock.u2BlkValidLowLux_x;
    handle->AwbOutputParameter->tBlock.u2BlkValidLowLux_y = handle->AwbInputParameter->tBlock.u2BlkValidLowLux_y;
    handle->AwbOutputParameter->tBlock.AccEnhanceRatio = clamp_t(MS_U8, 300 / ((handle->AwbInputParameter->CurYx10 < 1) ? 1 : handle->AwbInputParameter->CurYx10), 1, 20);
    return 0;
}

MS_S32 pAWB_GetStatisticsExt(cam_awb_handle_t *handle)
{
    MS_U32 rg_ratio;
    MS_U32 bg_ratio;
    MS_U32 lightsource;
    MS_U8 user_idx = 4;
    MS_CAM_BOOL bExclude = MS_FALSE;
    MS_U32 DistX;
    MS_U32 DistY;
    MS_S32 x;
    MS_S32 y;
    MS_S32 index = 0;
    MS_S32 offset_y = (handle->AwbParam.u2SubSampleY - 1) * 128;

    memset(&handle->sTotalCount, 0, sizeof(handle->sTotalCount));
    memset(handle->sLightCount, 0, sizeof(handle->sLightCount));
    memset(handle->sLightCountHighPre, 0, sizeof(handle->sLightCountHighPre));
    memset(handle->sUserCount, 0, sizeof(handle->sUserCount));
    handle->u4EffectTotalCount = 0;

    for (y = 0; y < 90; y += handle->AwbParam.u2SubSampleY)
    {
        for (x = 0; x < 128; x += handle->AwbParam.u2SubSampleX)
        {
            handle->sTotalCount.u4SumR += handle->AwbInputParameter->pAwbStatis->Avgs[index].uAvgR;
            handle->sTotalCount.u4SumG += handle->AwbInputParameter->pAwbStatis->Avgs[index].uAvgG;
            handle->sTotalCount.u4SumB += handle->AwbInputParameter->pAwbStatis->Avgs[index].uAvgB;
            handle->sTotalCount.u4Count++;

            if (handle->AwbInputParameter->pAwbStatis->Avgs[index].uAvgR < handle->AwbParam.u2LumMax
                && handle->AwbInputParameter->pAwbStatis->Avgs[index].uAvgR > handle->AwbParam.u2LumMin
                && handle->AwbInputParameter->pAwbStatis->Avgs[index].uAvgG < handle->AwbParam.u2LumMax
                && handle->AwbInputParameter->pAwbStatis->Avgs[index].uAvgG > handle->AwbParam.u2LumMin
                && handle->AwbInputParameter->pAwbStatis->Avgs[index].uAvgB < handle->AwbParam.u2LumMax
                && handle->AwbInputParameter->pAwbStatis->Avgs[index].uAvgB > handle->AwbParam.u2LumMin)
            {
                bExclude = MS_FALSE;
                rg_ratio = (DivGTbl[handle->AwbInputParameter->pAwbStatis->Avgs[index].uAvgG] * handle->AwbInputParameter->pAwbStatis->Avgs[index].uAvgR) >> 8;
                bg_ratio = (DivGTbl[handle->AwbInputParameter->pAwbStatis->Avgs[index].uAvgG] * handle->AwbInputParameter->pAwbStatis->Avgs[index].uAvgB) >> 8;

                if (handle->AwbParam.Awb.eAdvType == AWB_ADV_ADVANCE && handle->AwbParam.Adv.bEnable)
                {
                    pAWB_GetLightAreaUser(handle, rg_ratio, bg_ratio, &user_idx, &bExclude);
                    if (user_idx < 4 && bExclude == MS_FALSE)
                    {
                        handle->sUserCount[user_idx].u4Count++;
                        handle->sUserCount[user_idx].u4RegionCount += handle->AwbParam.Awb.u4WeightWin[MapY_Tbl[y]][MapX_Tbl[x]];
                        handle->sUserCount[user_idx].u4SumR += handle->AwbParam.Awb.u4WeightWin[MapY_Tbl[y]][MapX_Tbl[x]] * handle->AwbInputParameter->pAwbStatis->Avgs[index].uAvgR;
                        handle->sUserCount[user_idx].u4SumG += handle->AwbParam.Awb.u4WeightWin[MapY_Tbl[y]][MapX_Tbl[x]] * handle->AwbInputParameter->pAwbStatis->Avgs[index].uAvgG;
                        handle->sUserCount[user_idx].u4SumB += handle->AwbParam.Awb.u4WeightWin[MapY_Tbl[y]][MapX_Tbl[x]] * handle->AwbInputParameter->pAwbStatis->Avgs[index].uAvgB;
                    }
                }

                if (bExclude == MS_FALSE)
                {
                    lightsource = pAWB_GetLightArea(handle, handle->pLightArea, 10, rg_ratio, bg_ratio, handle->AwbParam.u2LightStart, handle->AwbParam.u2LightEnd);
                    if (lightsource < 10)
                    {
                        handle->sLightCount[lightsource].u4Count++;
                        handle->sLightCount[lightsource].u4RegionCount += handle->AwbParam.Awb.u4WeightWin[MapY_Tbl[y]][MapX_Tbl[x]];
                        handle->sLightCount[lightsource].u4SumR += handle->AwbParam.Awb.u4WeightWin[MapY_Tbl[y]][MapX_Tbl[x]] * handle->AwbInputParameter->pAwbStatis->Avgs[index].uAvgR;
                        handle->sLightCount[lightsource].u4SumG += handle->AwbParam.Awb.u4WeightWin[MapY_Tbl[y]][MapX_Tbl[x]] * handle->AwbInputParameter->pAwbStatis->Avgs[index].uAvgG;
                        handle->sLightCount[lightsource].u4SumB += handle->AwbParam.Awb.u4WeightWin[MapY_Tbl[y]][MapX_Tbl[x]] * handle->AwbInputParameter->pAwbStatis->Avgs[index].uAvgB;
                    }
                    if (handle->AwbParam.Awb.eAlgType == AWB_ALG_FOCUS && handle->sMultiLS.sParam.bEnable == MS_TRUE)
                    {
                        pAWB_GetLightAreaHighPrecisionCount(handle, handle->AwbParam.stAwbLightAreaHighPreTotal, 19, rg_ratio, bg_ratio, index);
                    }
                    handle->u4EffectTotalCount++;
                }
            }
            index += handle->AwbParam.u2SubSampleX;
        }
        index += offset_y;
    }

    if (handle->AwbInputParameter->HDRMode == 1)
    {
        index = 0;
        for (y = 0; y < 90; y += handle->AwbParam.u2SubSampleY)
        {
            for (x = 0; x < 128; x += handle->AwbParam.u2SubSampleX)
            {
                handle->sTotalCount.u4SumR += handle->AwbInputParameter->pAwbStatisShort->Avgs[index].uAvgR;
                handle->sTotalCount.u4SumG += handle->AwbInputParameter->pAwbStatisShort->Avgs[index].uAvgG;
                handle->sTotalCount.u4SumB += handle->AwbInputParameter->pAwbStatisShort->Avgs[index].uAvgB;
                handle->sTotalCount.u4Count++;

                if (handle->AwbInputParameter->pAwbStatisShort->Avgs[index].uAvgR < handle->AwbParam.u2LumMax
                    && handle->AwbInputParameter->pAwbStatisShort->Avgs[index].uAvgR > handle->AwbParam.u2LumMin
                    && handle->AwbInputParameter->pAwbStatisShort->Avgs[index].uAvgG < handle->AwbParam.u2LumMax
                    && handle->AwbInputParameter->pAwbStatisShort->Avgs[index].uAvgG > handle->AwbParam.u2LumMin
                    && handle->AwbInputParameter->pAwbStatisShort->Avgs[index].uAvgB < handle->AwbParam.u2LumMax
                    && handle->AwbInputParameter->pAwbStatisShort->Avgs[index].uAvgB > handle->AwbParam.u2LumMin)
                {
                    bExclude = MS_FALSE;
                    rg_ratio = (DivGTbl[handle->AwbInputParameter->pAwbStatisShort->Avgs[index].uAvgG] * handle->AwbInputParameter->pAwbStatisShort->Avgs[index].uAvgR) >> 8;
                    bg_ratio = (DivGTbl[handle->AwbInputParameter->pAwbStatisShort->Avgs[index].uAvgG] * handle->AwbInputParameter->pAwbStatisShort->Avgs[index].uAvgB) >> 8;

                    if (handle->AwbParam.Awb.eAdvType == AWB_ADV_ADVANCE && handle->AwbParam.Adv.bEnable)
                    {
                        pAWB_GetLightAreaUser(handle, rg_ratio, bg_ratio, &user_idx, &bExclude);
                        if (user_idx < 4 && bExclude == MS_FALSE)
                        {
                            handle->sUserCount[user_idx].u4Count++;
                            handle->sUserCount[user_idx].u4RegionCount += handle->AwbParam.Awb.u4WeightWin[MapY_Tbl[y]][MapX_Tbl[x]];
                            handle->sUserCount[user_idx].u4SumR += handle->AwbParam.Awb.u4WeightWin[MapY_Tbl[y]][MapX_Tbl[x]] * handle->AwbInputParameter->pAwbStatisShort->Avgs[index].uAvgR;
                            handle->sUserCount[user_idx].u4SumG += handle->AwbParam.Awb.u4WeightWin[MapY_Tbl[y]][MapX_Tbl[x]] * handle->AwbInputParameter->pAwbStatisShort->Avgs[index].uAvgG;
                            handle->sUserCount[user_idx].u4SumB += handle->AwbParam.Awb.u4WeightWin[MapY_Tbl[y]][MapX_Tbl[x]] * handle->AwbInputParameter->pAwbStatisShort->Avgs[index].uAvgB;
                        }
                    }

                    if (bExclude == MS_FALSE)
                    {
                        lightsource = pAWB_GetLightArea(handle, handle->pLightArea, 10, rg_ratio, bg_ratio, handle->AwbParam.u2LightStart, handle->AwbParam.u2LightEnd);
                        if (lightsource < 10)
                        {
                            handle->sLightCount[lightsource].u4Count++;
                            handle->sLightCount[lightsource].u4RegionCount += handle->AwbParam.Awb.u4WeightWin[MapY_Tbl[y]][MapX_Tbl[x]];
                            handle->sLightCount[lightsource].u4SumR += handle->AwbParam.Awb.u4WeightWin[MapY_Tbl[y]][MapX_Tbl[x]] * handle->AwbInputParameter->pAwbStatisShort->Avgs[index].uAvgR;
                            handle->sLightCount[lightsource].u4SumG += handle->AwbParam.Awb.u4WeightWin[MapY_Tbl[y]][MapX_Tbl[x]] * handle->AwbInputParameter->pAwbStatisShort->Avgs[index].uAvgG;
                            handle->sLightCount[lightsource].u4SumB += handle->AwbParam.Awb.u4WeightWin[MapY_Tbl[y]][MapX_Tbl[x]] * handle->AwbInputParameter->pAwbStatisShort->Avgs[index].uAvgB;
                        }
                        if (handle->AwbParam.Awb.eAlgType == AWB_ALG_FOCUS && handle->sMultiLS.sParam.bEnable == MS_TRUE)
                        {
                            pAWB_CountLightAreaHighPrecision(handle, handle->AwbParam.stAwbLightAreaHighPreTotal, rg_ratio, bg_ratio, handle->AwbInputParameter->pAwbStatisShort, index);
                        }
                        handle->u4EffectTotalCount++;
                    }
                }
                index += handle->AwbParam.u2SubSampleX;
            }
            index += offset_y;
        }
    }

    if (handle->sDNDetection.strParam.bEnable == MS_TRUE)
    {
        bg_ratio = (handle->sTotalCount.u4SumB * 100) / ((handle->sTotalCount.u4SumG == 0) ? 1 : handle->sTotalCount.u4SumG);
        rg_ratio = (handle->sTotalCount.u4SumR * 100) / ((handle->sTotalCount.u4SumG == 0) ? 1 : handle->sTotalCount.u4SumG);
        DistX = abs((MS_S32)rg_ratio - 100);
        DistY = abs((MS_S32)bg_ratio - 100);
        handle->sDNDetection.strInfo.u4N2D_VsbLtScore = DistX * DistX + DistY * DistY;
        if (handle->sDNDetection.strInfo.u4N2D_VsbLtScore > handle->sDNDetection.strParam.u4N2D_VsbLtScoreThd)
            handle->sDNDetection.strInfo.bNight2Day = MS_TRUE;
        else
            handle->sDNDetection.strInfo.bNight2Day = MS_FALSE;
    }
    else
    {
        handle->sDNDetection.strInfo.bNight2Day = MS_FALSE;
    }
    return 0;
}

MS_S32 pAWB_Process(cam_awb_handle_t *handle)
{
    if (handle->AwbParam.Awb.eAlgType == AWB_ALG_FOCUS)
    {
        pAWB_CheckRefWhitePoint(handle);
        pAWB_MultiLS_Check(handle);
    }
    pAWB_GetLightSource(handle);
    pAWB_GetUserLight(handle);
    pAWB_CalcGain(handle);
    pAWB_GainStrength(handle);
    pAWB_CheckGain(handle);
    pAWB_ApplyGain(handle);
    pAWB_GetDebugLevel(handle);
    pAWB_ShowDebugLog(handle);
    return 0;
}

MS_CAM_BOOL pAWB_GetLightSource(cam_awb_handle_t *handle)
{
    MS_U32 i;
    MS_U32 first_light = 10;
    MS_U32 second_light = 10;
    MS_U32 third_light = 10;
    MS_U16 lv_weight;

    for (i = 0; i < 10; i++)
    {
        handle->sLightCount[i].u4SumR = (handle->sLightCount[i].u4SumR == 0) ? 1 : handle->sLightCount[i].u4SumR;
        handle->sLightCount[i].u4SumG = (handle->sLightCount[i].u4SumG == 0) ? 1 : handle->sLightCount[i].u4SumG;
        handle->sLightCount[i].u4SumB = (handle->sLightCount[i].u4SumB == 0) ? 1 : handle->sLightCount[i].u4SumB;

        if (handle->sLightCount[i].u4Count < handle->AwbParam.u2CountThd)
        {
            handle->sLightCount[i].u4LvWeight = 0;
            handle->sLightCount[i].u4Weight = 0;
        }
        else
        {
            pAWB_GetLightWeight(handle, i, handle->u4LvValue, &lv_weight);
            if (handle->AwbParam.Awb.eAlgType == AWB_ALG_FOCUS)
            {
                MS_U16 change_weight;

                if (handle->AwbParam.Awb.uSpeed < 100)
                    change_weight = ((100 - handle->AwbParam.Awb.uSpeed) * handle->sMultiLS.u2AwbDynamicCTWeight[0][i] + handle->AwbParam.Awb.uSpeed * handle->sMultiLS.u2AwbDynamicCTWeight[1][i]) / 100;
                else
                    change_weight = handle->sMultiLS.u2AwbDynamicCTWeight[1][i];
                handle->sMultiLS.u2AwbDynamicCTWeight[0][i] = change_weight;
                handle->sLightCount[i].u4Weight = (((handle->sLightCount[i].u4RegionCount * lv_weight) / 100) * change_weight) / 100;
            }
            else
            {
                handle->sLightCount[i].u4LvWeight = lv_weight;
                handle->sLightCount[i].u4Weight = (handle->sLightCount[i].u4RegionCount * lv_weight) / 100;
            }
        }
    }

    for (i = 0; i < 10; i++)
    {
        if (handle->sLightCount[i].u4Weight != 0)
        {
            if (first_light == 10)
                first_light = i;
            else if (handle->sLightCount[i].u4Weight > handle->sLightCount[first_light].u4Weight)
                first_light = i;
        }
    }

    for (i = 0; i < 10; i++)
    {
        if (handle->sLightCount[i].u4Weight != 0 && i != first_light)
        {
            if (second_light >= 10)
                second_light = i;
            else if (handle->sLightCount[i].u4Weight > handle->sLightCount[second_light].u4Weight)
                second_light = i;
        }
    }

    for (i = 0; i < 10; i++)
    {
        if (handle->sLightCount[i].u4Weight != 0 && i != first_light && i != second_light)
        {
            if (third_light >= 10)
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

inline MS_CAM_BOOL pAWB_GetUserLight(cam_awb_handle_t *handle)
{
    MS_U8 i;
    MS_U8 first_light;
    MS_CAM_BOOL bEnable;

    if (handle->AwbParam.Awb.eAdvType == AWB_ADV_ADVANCE && handle->AwbParam.Adv.bEnable)
    {
        bEnable = MS_FALSE;
        for (i = 0; i < 4; i++)
        {
            if (handle->AwbParam.stAwbLightUserParam[i].bEnable)
            {
                handle->sUserCount[i].u4SumR = (handle->sUserCount[i].u4SumR == 0) ? 1 : handle->sUserCount[i].u4SumR;
                handle->sUserCount[i].u4SumG = (handle->sUserCount[i].u4SumG == 0) ? 1 : handle->sUserCount[i].u4SumG;
                handle->sUserCount[i].u4SumB = (handle->sUserCount[i].u4SumB == 0) ? 1 : handle->sUserCount[i].u4SumB;
                if (handle->sUserCount[i].u4Count < handle->AwbParam.u2CountThd)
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

void pAWB_GetLightGain_GrayWorld(cam_awb_handle_t *handle, MS_U32 *rgain, MS_U32 *bgain)
{
    MS_U64 SumR;
    MS_U64 SumG;
    MS_U64 SumB;
    MS_U64 nRemainder = 0;

    SumR = handle->sTotalCount.u4SumR + (handle->sTotalCount.u4Count >> 1);
    SumG = handle->sTotalCount.u4SumG + (handle->sTotalCount.u4Count >> 1);
    SumB = handle->sTotalCount.u4SumB + (handle->sTotalCount.u4Count >> 1);
    if (SumG == 0)
        SumG = 1;
    if (SumR == 0)
        SumR = 1;
    if (SumB == 0)
        SumB = 1;
    *rgain = CamOsMathDivU64(SumG << 10, SumR, &nRemainder);
    *bgain = CamOsMathDivU64(SumG << 10, SumB, &nRemainder);
    handle->sLightGain[6].u4Rgain = *rgain;
    handle->sLightGain[6].u4Bgain = *bgain;
}

void pAWB_GetLightGain_Balance(cam_awb_handle_t *handle, MS_U32 *rgain, MS_U32 *bgain)
{
    MS_U8 i;
    MS_U64 SumR = 0;
    MS_U64 SumG = 0;
    MS_U64 SumB = 0;
    MS_U64 nRemainder = 0;
    MS_U64 weight;

    for (i = handle->AwbParam.u2LightStart; i <= handle->AwbParam.u2LightEnd; i++)
    {
        weight = handle->sLightCount[i].u4LvWeight;
        SumR += weight * (handle->sLightCount[i].u4SumR + (handle->sLightCount[i].u4RegionCount >> 1));
        SumG += weight * (handle->sLightCount[i].u4SumG + (handle->sLightCount[i].u4RegionCount >> 1));
        SumB += weight * (handle->sLightCount[i].u4SumB + (handle->sLightCount[i].u4RegionCount >> 1));
    }
    if (SumG == 0)
        SumG = 1;
    if (SumR == 0)
        SumR = 1;
    if (SumB == 0)
        SumB = 1;
    *rgain = CamOsMathDivU64(SumG << 10, SumR, &nRemainder);
    *bgain = CamOsMathDivU64(SumG << 10, SumB, &nRemainder);
    handle->sLightGain[6].u4Rgain = *rgain;
    handle->sLightGain[6].u4Bgain = *bgain;
}

void pAWB_GetLightGain_Normal(cam_awb_handle_t *handle, MS_U32 *rgain, MS_U32 *bgain)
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
    *rgain = first_rgain;
    *bgain = first_bgain;

    if (handle->uLightSecond < 10)
    {
        u8Sec_SumR = handle->sLightCount[handle->uLightSecond].u4SumR + (handle->sLightCount[handle->uLightSecond].u4RegionCount >> 1);
        u8Sec_SumG = handle->sLightCount[handle->uLightSecond].u4SumG + (handle->sLightCount[handle->uLightSecond].u4RegionCount >> 1);
        u8Sec_SumB = handle->sLightCount[handle->uLightSecond].u4SumB + (handle->sLightCount[handle->uLightSecond].u4RegionCount >> 1);
        second_rgain = CamOsMathDivU64(u8Sec_SumG << 10, u8Sec_SumR, &nRemainder);
        second_bgain = CamOsMathDivU64(u8Sec_SumG << 10, u8Sec_SumB, &nRemainder);

        p1 = handle->sLightCount[handle->uLightFirst].u4Weight;
        p2 = handle->sLightCount[handle->uLightSecond].u4Weight;
        total = p1 + p2;
        *rgain = (first_rgain * p1 + second_rgain * p2) / total;
        *bgain = (first_bgain * p1 + second_bgain * p2) / total;

        if (handle->sLightCount[handle->uLightSecond].u4Weight != 0 && handle->uLightFirst > 0 && handle->uLightFirst < 9)
        {
            if ((handle->uLightThird == handle->uLightFirst + 1 && handle->uLightSecond == handle->uLightFirst - 1)
                || (handle->uLightThird == handle->uLightFirst - 1 && handle->uLightSecond == handle->uLightFirst + 1))
            {
                mix_weight = (handle->sLightCount[handle->uLightThird].u4Weight * 100) / handle->sLightCount[handle->uLightSecond].u4Weight;
                if (mix_weight > handle->AwbParam.uMixThirdThd)
                {
                    if (handle->uLightThird < 10 && handle->sLightCount[handle->uLightThird].u4Weight != 0)
                    {
                        u8Sec_SumR = handle->sLightCount[handle->uLightThird].u4SumR + (handle->sLightCount[handle->uLightThird].u4RegionCount >> 1);
                        u8Sec_SumG = handle->sLightCount[handle->uLightThird].u4SumG + (handle->sLightCount[handle->uLightThird].u4RegionCount >> 1);
                        u8Sec_SumB = handle->sLightCount[handle->uLightThird].u4SumB + (handle->sLightCount[handle->uLightThird].u4RegionCount >> 1);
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
    }

    handle->sLightGain[6].u4Rgain = *rgain;
    handle->sLightGain[6].u4Bgain = *bgain;
}

void pAWB_GetUserGain(cam_awb_handle_t *handle, MS_U32 *rgain, MS_U32 *bgain)
{
    MS_U32 user_rgain;
    MS_U32 user_bgain;
    MS_U32 avgR;
    MS_U32 avgG;
    MS_U32 avgB;
    MS_U64 nRemainder = 0;

    handle->sLightGain[5].u4Rgain = 1024;
    handle->sLightGain[5].u4Bgain = 1024;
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
            handle->sLightGain[5].u4Rgain = *rgain;
            handle->sLightGain[5].u4Bgain = *bgain;
        }
    }
}

inline MS_S32 pAWB_GetDaylightGain(cam_awb_handle_t *handle, MS_U32 *rgain, MS_U32 *bgain)
{
    *rgain = handle->AwbParam.stAwbCtCurve[3].u2Rgain;
    *bgain = handle->AwbParam.stAwbCtCurve[3].u2Bgain;
    return 0;
}

inline MS_CAM_BOOL pAWB_GetPrevGain(cam_awb_handle_t *handle, MS_U32 *rgain, MS_U32 *bgain)
{
    MS_U32 prev_rgain;
    MS_U32 prev_bgain;

    prev_rgain = handle->sPreGain[0].u4Rgain;
    prev_bgain = handle->sPreGain[0].u4Bgain;
    handle->sLightGain[8].u4Rgain = prev_rgain;
    handle->sLightGain[8].u4Bgain = prev_bgain;
    *rgain = prev_rgain;
    *bgain = prev_bgain;
    return MS_FALSE;
}

void pAWB_MixDaylightGain(cam_awb_handle_t *handle, MS_U32 default_rgain, MS_U32 default_bgain, MS_U32 *rgain, MS_U32 *bgain)
{
    MS_U16 first_weight;
    MS_U16 second_weight;
    MS_U16 weight;

    pAWB_GetWeight(handle, handle->AwbParam.u2AwbDefaultGainPercent[handle->uLightFirst], handle->u4LvValue, &first_weight);
    weight = first_weight;
    if (handle->uLightSecond < 10)
    {
        pAWB_GetWeight(handle, handle->AwbParam.u2AwbDefaultGainPercent[handle->uLightSecond], handle->u4LvValue, &second_weight);
        if (handle->sLightCount[handle->uLightFirst].u4Weight + handle->sLightCount[handle->uLightSecond].u4Weight)
            weight = pAWB_GetBlendValue(handle, handle->sLightCount[handle->uLightFirst].u4Weight, handle->sLightCount[handle->uLightSecond].u4Weight, first_weight, second_weight);
    }
    *rgain = (*rgain * (100 - weight) + default_rgain * weight) / 100;
    *bgain = (*bgain * (100 - weight) + default_bgain * weight) / 100;
    handle->sLightGain[2].u4Rgain = *rgain;
    handle->sLightGain[2].u4Bgain = *bgain;
}

void pAWB_MixUserGain(cam_awb_handle_t *handle, MS_U32 *rgain, MS_U32 *bgain)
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
            handle->sLightGain[5].u4Rgain = *rgain;
            handle->sLightGain[5].u4Bgain = *bgain;
        }
    }
}

void pAWB_GetPreferenceGain(cam_awb_handle_t *handle, MS_U32 *rgain, MS_U32 *bgain)
{
    MS_U16 first_weight = 0;
    MS_U16 second_weight = 0;
    MS_U16 weight;

    pAWB_GetWeight(handle, handle->AwbParam.Awb.u2PreferRRatio[handle->uLightFirst], handle->u4LvValue, &first_weight);
    weight = first_weight;
    if (handle->uLightSecond < 10)
    {
        pAWB_GetWeight(handle, handle->AwbParam.Awb.u2PreferRRatio[handle->uLightSecond], handle->u4LvValue, &second_weight);
        if (handle->sLightCount[handle->uLightFirst].u4Weight + handle->sLightCount[handle->uLightSecond].u4Weight)
            weight = pAWB_GetBlendValue(handle, handle->sLightCount[handle->uLightFirst].u4Weight, handle->sLightCount[handle->uLightSecond].u4Weight, first_weight, second_weight);
    }
    if (weight != 100)
        *rgain = (weight * *rgain) / 100;

    pAWB_GetWeight(handle, handle->AwbParam.Awb.u2PreferBRatio[handle->uLightFirst], handle->u4LvValue, &first_weight);
    weight = first_weight;
    if (handle->uLightSecond < 10)
    {
        pAWB_GetWeight(handle, handle->AwbParam.Awb.u2PreferBRatio[handle->uLightSecond], handle->u4LvValue, &second_weight);
        if (handle->sLightCount[handle->uLightFirst].u4Weight + handle->sLightCount[handle->uLightSecond].u4Weight)
            weight = pAWB_GetBlendValue(handle, handle->sLightCount[handle->uLightFirst].u4Weight, handle->sLightCount[handle->uLightSecond].u4Weight, first_weight, second_weight);
    }
    if (weight != 100)
        *bgain = (weight * *bgain) / 100;

    handle->sLightGain[4].u4Rgain = *rgain;
    handle->sLightGain[4].u4Bgain = *bgain;
}

MS_CAM_BOOL pAWB_CalcGain(cam_awb_handle_t *handle)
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
    pAWB_GetLightGain_GrayWorld(handle, &handle->sStabilizer.strInfo.CurGW.u4Rgain, &handle->sStabilizer.strInfo.CurGW.u4Bgain);

    if (handle->AwbParam.Awb.eAlgType == AWB_ALG_GRAYWORLD)
    {
        rgain = handle->sStabilizer.strInfo.CurGW.u4Rgain;
        bgain = handle->sStabilizer.strInfo.CurGW.u4Bgain;
    }
    else if (handle->uLightFirst < 10)
    {
        if (handle->AwbParam.Awb.eAlgType == AWB_ALG_BALANCE)
            pAWB_GetLightGain_Balance(handle, &rgain, &bgain);
        else
            pAWB_GetLightGain_Normal(handle, &rgain, &bgain);
        pAWB_MixDaylightGain(handle, default_rgain, default_bgain, &rgain, &bgain);
        pAWB_GetPreferenceGain(handle, &rgain, &bgain);
        if (handle->AwbParam.Awb.eAdvType == AWB_ADV_ADVANCE && handle->AwbParam.Adv.bEnable && handle->uUserLightFirst < 4)
        {
            pAWB_MixUserGain(handle, &rgain, &bgain);
        }
        else
        {
            handle->sLightGain[5].u4Rgain = 1024;
            handle->sLightGain[5].u4Bgain = 1024;
        }
    }
    else
    {
        pAWB_GetPrevGain(handle, &rgain, &bgain);
        if (handle->AwbParam.Awb.eAdvType == AWB_ADV_ADVANCE && handle->AwbParam.Adv.bEnable && handle->uUserLightFirst < 4)
            pAWB_GetUserGain(handle, &rgain, &bgain);
    }

    nColorTemp = pAWB_CalcColorTempByWeight(handle);

    if (rgain > handle->AwbParam.Awb.stCTLimit.u2MaxRgain)
        rgain = handle->AwbParam.Awb.stCTLimit.u2MaxRgain;
    if (rgain < handle->AwbParam.Awb.stCTLimit.u2MinRgain)
        rgain = handle->AwbParam.Awb.stCTLimit.u2MinRgain;
    if (bgain > handle->AwbParam.Awb.stCTLimit.u2MaxBgain)
        bgain = handle->AwbParam.Awb.stCTLimit.u2MaxBgain;
    if (bgain < handle->AwbParam.Awb.stCTLimit.u2MinBgain)
        bgain = handle->AwbParam.Awb.stCTLimit.u2MinBgain;
    handle->sLightGain[9].u4Rgain = rgain;
    handle->sLightGain[9].u4Bgain = bgain;

    for (i = 7; i > 0; i--)
    {
        handle->sPreGain[i].u4Rgain = handle->sPreGain[i - 1].u4Rgain;
        handle->sPreGain[i].u4Bgain = handle->sPreGain[i - 1].u4Bgain;
    }
    handle->sPreGain[0].u4Rgain = rgain;
    handle->sPreGain[0].u4Bgain = bgain;

    if (pAWB_isConverged(handle) == MS_FALSE || handle->bForceUpdate == MS_TRUE)
    {
        if (diff_frame < handle->AwbParam.uDoFastAWBThr)
        {
            handle->sCurGain.u4Rgain = rgain;
            handle->sCurGain.u4Bgain = bgain;
            handle->u2ColorTemp = nColorTemp;
        }
        else
        {
            handle->sCurGain.u4Rgain = pAWB_GetSmoothBySpeed(handle, handle->AwbParam.Awb.uSpeed, handle->sCurGain.u4Rgain, rgain);
            handle->sCurGain.u4Bgain = pAWB_GetSmoothBySpeed(handle, handle->AwbParam.Awb.uSpeed, handle->sCurGain.u4Bgain, bgain);
            handle->u2ColorTemp = pAWB_GetSmoothBySpeed(handle, handle->AwbParam.Awb.uSpeed, handle->u2ColorTemp, nColorTemp);
        }
        handle->uGainStableCount = 0;
        handle->bForceUpdate = MS_FALSE;
    }
    else
    {
        if (handle->uGainStableCount < 3)
        {
            handle->sCurGain.u4Rgain = pAWB_GetSmoothBySpeed(handle, 50, handle->sCurGain.u4Rgain, rgain);
            handle->sCurGain.u4Bgain = pAWB_GetSmoothBySpeed(handle, 50, handle->sCurGain.u4Bgain, bgain);
            handle->u2ColorTemp = pAWB_GetSmoothBySpeed(handle, 50, handle->u2ColorTemp, nColorTemp);
            handle->uGainStableCount++;
        }
        else if (handle->uGainStableCount == 3)
        {
            handle->sStabilizer.strInfo.RefGW.u4Rgain = handle->sStabilizer.strInfo.CurGW.u4Rgain;
            handle->sStabilizer.strInfo.RefGW.u4Bgain = handle->sStabilizer.strInfo.CurGW.u4Bgain;
            handle->uGainStableCount = 4;
        }
    }
    return MS_FALSE;
}

MS_CAM_BOOL pAWB_isConverged(cam_awb_handle_t *handle)
{
    MS_U32 AlgoRgDiff;
    MS_U32 AlgoBgDiff;
    MS_U32 GWRgDiff;
    MS_U32 GWBgDiff;
    AWB_STABILIZER *pStblz = &handle->sStabilizer;

    AlgoRgDiff = abs((MS_S32)(handle->sCurGain.u4Rgain - handle->sLightGain[9].u4Rgain));
    AlgoBgDiff = abs((MS_S32)(handle->sCurGain.u4Bgain - handle->sLightGain[9].u4Bgain));

    if (handle->IsStable == 1)
    {
        if (AlgoRgDiff <= handle->AwbParam.Awb.uConvOutThd && AlgoBgDiff <= handle->AwbParam.Awb.uConvOutThd)
        {
            pStblz->strInfo.u2UnStbCnt = 0;
        }
        else if (pStblz->strParam.bEnable == MS_TRUE)
        {
            GWRgDiff = abs((MS_S32)(pStblz->strInfo.CurGW.u4Rgain - pStblz->strInfo.RefGW.u4Rgain));
            GWBgDiff = abs((MS_S32)(pStblz->strInfo.CurGW.u4Bgain - pStblz->strInfo.RefGW.u4Bgain));
            if (GWRgDiff <= pStblz->strParam.u2GlbGainThd && GWBgDiff <= pStblz->strParam.u2GlbGainThd)
            {
                pStblz->strInfo.u2UnStbCnt = 0;
            }
            else if ((AlgoRgDiff > pStblz->strParam.u2ForceTriGainThd || AlgoBgDiff > pStblz->strParam.u2ForceTriGainThd)
                     && (GWRgDiff > pStblz->strParam.u2ForceTriGainThd || GWBgDiff > pStblz->strParam.u2ForceTriGainThd))
            {
                handle->IsStable = 0;
            }
            else
            {
                pStblz->strInfo.u2UnStbCnt++;
                if (pStblz->strInfo.u2UnStbCnt > pStblz->strParam.u2CountThd)
                    handle->IsStable = 0;
                else
                    handle->IsStable = 1;
            }
        }
        else
        {
            handle->IsStable = 0;
        }
    }
    else
    {
        if (AlgoRgDiff <= handle->AwbParam.Awb.uConvInThd && AlgoBgDiff <= handle->AwbParam.Awb.uConvInThd)
        {
            handle->IsStable = 1;
            pStblz->strInfo.u2UnStbCnt = 0;
        }
        else
        {
            handle->IsStable = 0;
        }
    }
    return handle->IsStable;
}

MS_S32 pAWB_GainStrength(cam_awb_handle_t *handle)
{
    if (handle->AwbParam.Awb.uRGStrength != 128)
        handle->sApplyGain.u4Rgain = (handle->AwbParam.Awb.uRGStrength * handle->sCurGain.u4Rgain) >> 7;
    else
        handle->sApplyGain.u4Rgain = handle->sCurGain.u4Rgain;

    if (handle->AwbParam.Awb.uBGStrength != 128)
        handle->sApplyGain.u4Bgain = (handle->AwbParam.Awb.uBGStrength * handle->sCurGain.u4Bgain) >> 7;
    else
        handle->sApplyGain.u4Bgain = handle->sCurGain.u4Bgain;
    return 0;
}

MS_S32 pAWB_CheckGain(cam_awb_handle_t *handle)
{
    MS_U16 r_gain;
    MS_U16 b_gain;
    MS_U16 g_gain;
    MS_U32 ratio;

    r_gain = handle->sApplyGain.u4Rgain;
    b_gain = handle->sApplyGain.u4Bgain;

    if (r_gain < 1024 && r_gain < b_gain)
    {
        ratio = 1048576 / (r_gain + 1);
        g_gain = ratio;
        r_gain = 1024;
        b_gain = (b_gain * ratio) >> 10;
    }
    else if (b_gain < 1024 && b_gain < r_gain)
    {
        ratio = 1048576 / (b_gain + 1);
        g_gain = ratio;
        b_gain = 1024;
        r_gain = (r_gain * ratio) >> 10;
    }
    else
    {
        g_gain = 1024;
    }

    if (r_gain > 8191)
        r_gain = 8191;
    if (r_gain < 1024)
        r_gain = 1024;
    handle->sApplyGain.u4Rgain = r_gain;
    if (g_gain > 8191)
        g_gain = 8191;
    if (g_gain < 1024)
        g_gain = 1024;
    handle->sApplyGain.u4Grgain = g_gain;
    handle->sApplyGain.u4Gbgain = g_gain;
    if (b_gain > 8191)
        b_gain = 8191;
    if (b_gain < 1024)
        b_gain = 1024;
    handle->sApplyGain.u4Bgain = b_gain;
    return 0;
}

MS_S32 pAWB_ApplyGain(cam_awb_handle_t *handle)
{
    handle->AwbOutputParameter->tGain.nRgain = handle->sApplyGain.u4Rgain;
    handle->AwbOutputParameter->tGain.nGrgain = handle->sApplyGain.u4Grgain;
    handle->AwbOutputParameter->tGain.nGbgain = handle->sApplyGain.u4Gbgain;
    handle->AwbOutputParameter->tGain.nBgain = handle->sApplyGain.u4Bgain;
    handle->AwbOutputParameter->nColorTmp = handle->u2ColorTemp;
    handle->sCurIspGain.u4Rgain = handle->AwbOutputParameter->tGain.nRgain;
    handle->sCurIspGain.u4Grgain = handle->AwbOutputParameter->tGain.nGrgain;
    handle->sCurIspGain.u4Gbgain = handle->AwbOutputParameter->tGain.nGbgain;
    handle->sCurIspGain.u4Bgain = handle->AwbOutputParameter->tGain.nBgain;
    return 0;
}

MS_CAM_BOOL pAWB_CheckRefWhitePoint(cam_awb_handle_t *handle)
{
    MS_U8 index;
    MS_U8 MostWeightInd = 10;
    MS_U32 RatioThd;
    MS_CAM_BOOL nChangeWeight;

    for (index = handle->AwbParam.u2LightStart; index <= handle->AwbParam.u2LightEnd; index++)
    {
        if (handle->sLightCount[index].u4Count < handle->AwbParam.u2CountThd)
        {
            handle->sMultiLS.u4ChkWpWeight[index] = 0;
        }
        else
        {
            handle->sMultiLS.u4ChkWpWeight[index] = handle->sLightCount[index].u4Count * handle->AwbParam.Awb.u2WpWeight[index];
            if (MostWeightInd >= 10)
                MostWeightInd = index;
            else if (handle->sMultiLS.u4ChkWpWeight[index] > handle->sMultiLS.u4ChkWpWeight[MostWeightInd])
                MostWeightInd = index;
        }
    }

    if (MostWeightInd != 10 && handle->sMultiLS.uRefWPInd != MostWeightInd)
    {
        if (MostWeightInd > 2 && abs(MostWeightInd - handle->sMultiLS.uRefWPInd) == 1)
            RatioThd = 100;
        else
            RatioThd = 800;

        if ((handle->sMultiLS.u4ChkWpWeight[MostWeightInd] * 100) / (handle->sMultiLS.u4ChkWpWeight[handle->sMultiLS.uRefWPInd] + 1) > RatioThd)
        {
            handle->sMultiLS.uRefWPStableCount++;
            nChangeWeight = MS_TRUE;
        }
        else
        {
            nChangeWeight = MS_FALSE;
        }

        if (handle->sMultiLS.uRefWPStableCount > 10 && nChangeWeight)
        {
            handle->sMultiLS.uRefWPInd = MostWeightInd;
            for (index = 0; index < 10; index++)
            {
                if (index < handle->AwbParam.u2LightStart || index > handle->AwbParam.u2LightEnd)
                    handle->sMultiLS.u2AwbDynamicCTWeight[1][index] = 10;
                else if (index == handle->sMultiLS.uRefWPInd)
                    handle->sMultiLS.u2AwbDynamicCTWeight[1][index] = 200;
                else if (abs(index - handle->sMultiLS.uRefWPInd) == 1)
                    handle->sMultiLS.u2AwbDynamicCTWeight[1][index] = 100;
                else if (abs(index - handle->sMultiLS.uRefWPInd) == 2)
                    handle->sMultiLS.u2AwbDynamicCTWeight[1][index] = 20;
                else
                    handle->sMultiLS.u2AwbDynamicCTWeight[1][index] = 10;
            }
            handle->sMultiLS.uRefWPStableCount = 0;
        }
    }
    return MS_TRUE;
}

MS_CAM_BOOL pAWB_MultiLS_Check(cam_awb_handle_t *handle)
{
    MS_U32 LightCountSmooth[19] = {0};
    MS_U8 PeakCount = 0;
    MS_U8 PeakFirstInd = 19;
    MS_U8 PeakSecondInd = 19;
    MS_U16 PeakFirstCount = 0;
    MS_U16 PeakSecondCount = 0;

    if (handle->sMultiLS.sParam.bEnable == MS_TRUE)
    {
        pAWB_MultiLS_CountSmooth(handle, LightCountSmooth);
        pAWB_MultiLS_PeakCheck(handle, LightCountSmooth, &PeakCount, &PeakFirstInd, &PeakSecondInd, &PeakFirstCount, &PeakSecondCount);
        if (PeakCount >= 2)
        {
            pAWB_MultiLS_TargetRatioCalc(handle, PeakFirstInd, PeakSecondInd, PeakFirstCount, PeakSecondCount);
        }
        else
        {
            handle->sMultiLS.sInfo.Rratio_Target = 0;
            handle->sMultiLS.sInfo.Bratio_Target = 0;
        }
    }
    else
    {
        handle->sMultiLS.sInfo.Rratio_Target = 0;
        handle->sMultiLS.sInfo.Bratio_Target = 0;
    }

    pAWB_MultiLS_RatioSlowChange(handle);
    pAWB_MultiLS_CaliCcmCalc(handle);

    if (handle->AwbParam.uDbgLevel == 3)
    {
        CamOsPrintf("====[AWB_%04d][%s](S)====\n", handle->u4SyncFrameCnt, __FUNCTION__);
        CamOsPrintf("WPInd = %d\n", handle->sMultiLS.uRefWPInd * 2);
        CamOsPrintf("(PeakFirstInd, PeakFirstCount) = (%d, %d)\n", PeakFirstInd, PeakFirstCount);
        CamOsPrintf("(PeakSecondInd, PeakSecondCount) = (%d, %d)\n", PeakSecondInd, PeakSecondCount);
        CamOsPrintf("(TarRratio, TarBratio) = (%d, %d)\n", handle->sMultiLS.sInfo.Rratio_Target, handle->sMultiLS.sInfo.Bratio_Target);
        CamOsPrintf("(CurRratio, CurBratio) = (%d, %d)\n", handle->sMultiLS.sInfo.Rratio_Current, handle->sMultiLS.sInfo.Bratio_Current);
        CamOsPrintf("====[AWB_%04d][%s](E)====\n", handle->u4SyncFrameCnt, __FUNCTION__);
    }
    return MS_FALSE;
}

MS_CAM_BOOL pAWB_MultiLS_CountSmooth(cam_awb_handle_t *handle, MS_U32 *LightCountSmooth)
{
    MS_U8 i;

    for (i = handle->AwbParam.u2LightStart * 2; i <= handle->AwbParam.u2LightEnd * 2; i++)
    {
        if (i == handle->AwbParam.u2LightStart * 2)
            LightCountSmooth[i] = (handle->sLightCountHighPre[i].u4Count * 18 + handle->sLightCountHighPre[i + 1].u4Count * 2) / 20;
        else if (i == handle->AwbParam.u2LightEnd * 2)
            LightCountSmooth[i] = (handle->sLightCountHighPre[i].u4Count * 18 + handle->sLightCountHighPre[i - 1].u4Count * 2) / 20;
        else
            LightCountSmooth[i] = (handle->sLightCountHighPre[i].u4Count * 18 + handle->sLightCountHighPre[i - 1].u4Count + handle->sLightCountHighPre[i + 1].u4Count) / 20;
    }
    return MS_FALSE;
}

MS_CAM_BOOL pAWB_MultiLS_PeakCheck(cam_awb_handle_t *handle, MS_U32 *LightCountSmooth, MS_U8 *PeakCount, MS_U8 *PeakFirstInd, MS_U8 *PeakSecondInd, MS_U16 *PeakFirstCount, MS_U16 *PeakSecondCount)
{
    MS_U8 i;
    MS_U8 PeakCheck[19] = {0};
    MS_U8 PeakIndex[19] = {0};

    for (i = handle->AwbParam.u2LightStart * 2; i <= handle->AwbParam.u2LightEnd * 2; i++)
    {
        if (LightCountSmooth[i] >= handle->AwbParam.u2CountThd)
        {
            if (i == handle->AwbParam.u2LightStart * 2)
            {
                if (LightCountSmooth[i] >= LightCountSmooth[i + 1])
                {
                    PeakCheck[i] = 1;
                    PeakIndex[*PeakCount] = i;
                }
            }
            else if (i == handle->AwbParam.u2LightEnd * 2)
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
        handle->sMultiLS.sInfo.bMultiLSDetected = MS_FALSE;
    }

    handle->sMultiLS.sInfo.uFisrtLSInd = *PeakFirstInd;
    handle->sMultiLS.sInfo.uSecondLSInd = *PeakSecondInd;
    return MS_FALSE;
}

MS_CAM_BOOL pAWB_MultiLS_TargetRatioCalc(cam_awb_handle_t *handle, MS_U8 PeakFirstInd, MS_U8 PeakSecondInd, MS_U16 PeakFirstCount, MS_U16 PeakSecondCount)
{
    MS_S8 FirstDiff;
    MS_S8 SecondDiff;
    MS_S8 CaliDirection;
    MS_S32 TargetRatioR;
    MS_S32 TargetRatioB;
    MS_U16 MaxRgainDiff;
    MS_U16 MaxBgainDiff;

    if ((PeakSecondCount == 0) || ((MS_U16)(PeakFirstCount / PeakSecondCount) > handle->sMultiLS.sParam.uSensitive))
    {
        handle->sMultiLS.sInfo.bMultiLSDetected = MS_FALSE;
        handle->sMultiLS.sInfo.Rratio_Target = 0;
        handle->sMultiLS.sInfo.Bratio_Target = 0;
        return MS_FALSE;
    }

    handle->sMultiLS.sInfo.bMultiLSDetected = MS_TRUE;
    MaxRgainDiff = abs(handle->AwbParam.stAwbCtCurve[handle->AwbParam.u2LightStart].u2Rgain - handle->AwbParam.stAwbCtCurve[handle->AwbParam.u2LightEnd].u2Rgain);
    MaxBgainDiff = abs(handle->AwbParam.stAwbCtCurve[handle->AwbParam.u2LightStart].u2Bgain - handle->AwbParam.stAwbCtCurve[handle->AwbParam.u2LightEnd].u2Bgain);
    FirstDiff = (MS_S8)(handle->sMultiLS.uRefWPInd * 2) - handle->sMultiLS.sInfo.uFisrtLSInd;
    SecondDiff = (MS_S8)(handle->sMultiLS.uRefWPInd * 2) - handle->sMultiLS.sInfo.uSecondLSInd;

    if (FirstDiff < 0 && SecondDiff < 0)
    {
        CaliDirection = -1;
        TargetRatioR = CaliDirection * 100 * abs(handle->AwbParam.stAwbCtCurve[handle->sMultiLS.sInfo.uFisrtLSInd / 2].u2Rgain - handle->AwbParam.stAwbCtCurve[handle->sMultiLS.sInfo.uSecondLSInd / 2].u2Rgain) / CAM_OS_MAX(MaxRgainDiff, 1);
        TargetRatioB = CaliDirection * 100 * abs(handle->AwbParam.stAwbCtCurve[handle->sMultiLS.sInfo.uFisrtLSInd / 2].u2Bgain - handle->AwbParam.stAwbCtCurve[handle->sMultiLS.sInfo.uSecondLSInd / 2].u2Bgain) / CAM_OS_MAX(MaxBgainDiff, 1);
    }
    else if (FirstDiff > 0 && SecondDiff > 0)
    {
        CaliDirection = 1;
        TargetRatioR = CaliDirection * 100 * abs(handle->AwbParam.stAwbCtCurve[handle->sMultiLS.sInfo.uFisrtLSInd / 2].u2Rgain - handle->AwbParam.stAwbCtCurve[handle->sMultiLS.sInfo.uSecondLSInd / 2].u2Rgain) / CAM_OS_MAX(MaxRgainDiff, 1);
        TargetRatioB = CaliDirection * 100 * abs(handle->AwbParam.stAwbCtCurve[handle->sMultiLS.sInfo.uFisrtLSInd / 2].u2Bgain - handle->AwbParam.stAwbCtCurve[handle->sMultiLS.sInfo.uSecondLSInd / 2].u2Bgain) / CAM_OS_MAX(MaxBgainDiff, 1);
    }
    else if ((MS_U8)abs(FirstDiff) < (MS_U8)abs(SecondDiff))
    {
        if (handle->sMultiLS.sInfo.uFisrtLSInd < handle->sMultiLS.sInfo.uSecondLSInd)
        {
            CaliDirection = -1;
            TargetRatioR = CaliDirection * 100 * abs(handle->AwbParam.stAwbCtCurve[handle->sMultiLS.uRefWPInd].u2Rgain - handle->AwbParam.stAwbCtCurve[handle->sMultiLS.sInfo.uSecondLSInd / 2].u2Rgain) / CAM_OS_MAX(MaxRgainDiff, 1);
            TargetRatioB = CaliDirection * 100 * abs(handle->AwbParam.stAwbCtCurve[handle->sMultiLS.uRefWPInd].u2Bgain - handle->AwbParam.stAwbCtCurve[handle->sMultiLS.sInfo.uSecondLSInd / 2].u2Bgain) / CAM_OS_MAX(MaxBgainDiff, 1);
        }
        else if (handle->sMultiLS.sInfo.uFisrtLSInd > handle->sMultiLS.sInfo.uSecondLSInd)
        {
            CaliDirection = 1;
            TargetRatioR = CaliDirection * 100 * abs(handle->AwbParam.stAwbCtCurve[handle->sMultiLS.uRefWPInd].u2Rgain - handle->AwbParam.stAwbCtCurve[handle->sMultiLS.sInfo.uSecondLSInd / 2].u2Rgain) / CAM_OS_MAX(MaxRgainDiff, 1);
            TargetRatioB = CaliDirection * 100 * abs(handle->AwbParam.stAwbCtCurve[handle->sMultiLS.uRefWPInd].u2Bgain - handle->AwbParam.stAwbCtCurve[handle->sMultiLS.sInfo.uSecondLSInd / 2].u2Bgain) / CAM_OS_MAX(MaxBgainDiff, 1);
        }
        else
        {
            TargetRatioR = 0;
            TargetRatioB = 0;
        }
    }
    else if ((MS_U8)abs(FirstDiff) > (MS_U8)abs(SecondDiff))
    {
        if (handle->sMultiLS.sInfo.uFisrtLSInd > handle->sMultiLS.sInfo.uSecondLSInd)
        {
            CaliDirection = -1;
            TargetRatioR = CaliDirection * 100 * abs(handle->AwbParam.stAwbCtCurve[handle->sMultiLS.uRefWPInd].u2Rgain - handle->AwbParam.stAwbCtCurve[handle->sMultiLS.sInfo.uFisrtLSInd / 2].u2Rgain) / CAM_OS_MAX(MaxRgainDiff, 1);
            TargetRatioB = CaliDirection * 100 * abs(handle->AwbParam.stAwbCtCurve[handle->sMultiLS.uRefWPInd].u2Bgain - handle->AwbParam.stAwbCtCurve[handle->sMultiLS.sInfo.uFisrtLSInd / 2].u2Bgain) / CAM_OS_MAX(MaxBgainDiff, 1);
        }
        else if (handle->sMultiLS.sInfo.uFisrtLSInd < handle->sMultiLS.sInfo.uSecondLSInd)
        {
            CaliDirection = 1;
            TargetRatioR = CaliDirection * 100 * abs(handle->AwbParam.stAwbCtCurve[handle->sMultiLS.uRefWPInd].u2Rgain - handle->AwbParam.stAwbCtCurve[handle->sMultiLS.sInfo.uFisrtLSInd / 2].u2Rgain) / CAM_OS_MAX(MaxRgainDiff, 1);
            TargetRatioB = CaliDirection * 100 * abs(handle->AwbParam.stAwbCtCurve[handle->sMultiLS.uRefWPInd].u2Bgain - handle->AwbParam.stAwbCtCurve[handle->sMultiLS.sInfo.uFisrtLSInd / 2].u2Bgain) / CAM_OS_MAX(MaxBgainDiff, 1);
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

    if (MaxRgainDiff == 0)
        TargetRatioR = 0;
    if (MaxBgainDiff == 0)
        TargetRatioB = 0;

    handle->sMultiLS.sInfo.Rratio_Target = (handle->sMultiLS.sParam.uCaliStrength * TargetRatioR) / 100;
    handle->sMultiLS.sInfo.Bratio_Target = (handle->sMultiLS.sParam.uCaliStrength * TargetRatioB) / 100;
    return MS_FALSE;
}

MS_CAM_BOOL pAWB_MultiLS_RatioSlowChange(cam_awb_handle_t *handle)
{
    MS_S32 TargetRatioR;
    MS_S32 TargetRatioB;
    MS_S32 CurrentRatioR;
    MS_S32 CurrentRatioB;

    TargetRatioR = handle->sMultiLS.sInfo.Rratio_Target;
    TargetRatioB = handle->sMultiLS.sInfo.Bratio_Target;
    CurrentRatioR = handle->sMultiLS.sInfo.Rratio_Current;
    CurrentRatioB = handle->sMultiLS.sInfo.Bratio_Current;
    handle->sMultiLS.sInfo.Rratio_Previous = handle->sMultiLS.sInfo.Rratio_Current;
    handle->sMultiLS.sInfo.Bratio_Previous = handle->sMultiLS.sInfo.Bratio_Current;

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

    handle->sMultiLS.sInfo.Rratio_Current = CurrentRatioR;
    handle->sMultiLS.sInfo.Bratio_Current = CurrentRatioB;
    return MS_FALSE;
}

MS_CAM_BOOL pAWB_MultiLS_CaliCcmCalc(cam_awb_handle_t *handle)
{
    MS_U8 i;
    MS_U32 UnitCCM[9] = {1024, 0, 0, 0, 1024, 0, 0, 0, 1024};
    MS_S32 CurrentRatioR = handle->sMultiLS.sInfo.Rratio_Current;
    MS_S32 CurrentRatioB = handle->sMultiLS.sInfo.Bratio_Current;
    MS_S32 PreRatioR = handle->sMultiLS.sInfo.Rratio_Previous;
    MS_S32 PreRatioB = handle->sMultiLS.sInfo.Bratio_Previous;

    handle->AwbOutputParameter->nMultiLS_CaliCCMUpdate = MS_FALSE;

    if (handle->sMultiLS.sInfo.bApiCcmUpdate == MS_TRUE || CurrentRatioR != PreRatioR)
    {
        if (CurrentRatioR > 0)
        {
            for (i = 0; i < 3; i++)
                handle->AwbOutputParameter->nMultiLS_CaliCCM[i] = pAWB_Ccm_Inter(0, 1, (MS_U8)abs(CurrentRatioR), 0, 100, UnitCCM[i], handle->sMultiLS.sParam.u2CcmForHigh[i]);
        }
        else if (CurrentRatioR < 0)
        {
            for (i = 0; i < 3; i++)
                handle->AwbOutputParameter->nMultiLS_CaliCCM[i] = pAWB_Ccm_Inter(0, 1, (MS_U8)abs(CurrentRatioR), 0, 100, UnitCCM[i], handle->sMultiLS.sParam.u2CcmForLow[i]);
        }
        else
        {
            for (i = 0; i < 3; i++)
                handle->AwbOutputParameter->nMultiLS_CaliCCM[i] = UnitCCM[i];
        }
        handle->AwbOutputParameter->nMultiLS_CaliCCMUpdate = MS_TRUE;
    }

    if (handle->sMultiLS.sInfo.bApiCcmUpdate == MS_TRUE || CurrentRatioB != PreRatioB)
    {
        if (CurrentRatioB > 0)
        {
            for (i = 6; i < 9; i++)
                handle->AwbOutputParameter->nMultiLS_CaliCCM[i] = pAWB_Ccm_Inter(0, 1, (MS_U8)abs(CurrentRatioB), 0, 100, UnitCCM[i], handle->sMultiLS.sParam.u2CcmForHigh[i]);
        }
        else if (CurrentRatioB < 0)
        {
            for (i = 6; i < 9; i++)
                handle->AwbOutputParameter->nMultiLS_CaliCCM[i] = pAWB_Ccm_Inter(0, 1, (MS_U8)abs(CurrentRatioB), 0, 100, UnitCCM[i], handle->sMultiLS.sParam.u2CcmForLow[i]);
        }
        else
        {
            for (i = 6; i < 9; i++)
                handle->AwbOutputParameter->nMultiLS_CaliCCM[i] = UnitCCM[i];
        }
        handle->AwbOutputParameter->nMultiLS_CaliCCMUpdate = MS_TRUE;
    }

    handle->sMultiLS.sInfo.bApiCcmUpdate = MS_FALSE;
    return MS_FALSE;
}

MS_U16 pAWB_CalcColorTempByWeight(cam_awb_handle_t *handle)
{
    MS_U32 color_temp = handle->u2ColorTemp;
    MS_U32 nWeightTotal = 0;
    MS_U32 nColorTempTotal = 0;
    MS_U32 nWeight;

    if (handle->uLightFirst < 10)
    {
        nWeight = handle->sLightCount[handle->uLightFirst].u4Weight;
        if (nWeight != 0)
        {
            nWeightTotal += nWeight;
            nColorTempTotal += nWeight * handle->AwbParam.stAwbCtCurve[handle->uLightFirst].u2ColorTemp;
        }
    }
    if (handle->uLightSecond < 10)
    {
        nWeight = handle->sLightCount[handle->uLightSecond].u4Weight;
        if (nWeight != 0)
        {
            nWeightTotal += nWeight;
            nColorTempTotal += nWeight * handle->AwbParam.stAwbCtCurve[handle->uLightSecond].u2ColorTemp;
        }
    }
    if (handle->uLightThird < 10)
    {
        nWeight = handle->sLightCount[handle->uLightThird].u4Weight;
        if (nWeight != 0)
        {
            nWeightTotal += nWeight;
            nColorTempTotal += nWeight * handle->AwbParam.stAwbCtCurve[handle->uLightThird].u2ColorTemp;
        }
    }
    if (nWeightTotal != 0 && nColorTempTotal != 0)
        color_temp = nColorTempTotal / nWeightTotal;
    return color_temp;
}

void pAWB_ManualGain(cam_awb_handle_t *handle)
{
    if (handle->AwbParam.Mwb.u2Rgain < 8192 && handle->AwbParam.Mwb.u2Grgain < 8192 && handle->AwbParam.Mwb.u2Gbgain < 8192 && handle->AwbParam.Mwb.u2Bgain < 8192)
    {
        handle->sApplyGain.u4Rgain = handle->AwbParam.Mwb.u2Rgain;
        handle->sApplyGain.u4Grgain = handle->AwbParam.Mwb.u2Grgain;
        handle->sApplyGain.u4Gbgain = handle->AwbParam.Mwb.u2Gbgain;
        handle->sApplyGain.u4Bgain = handle->AwbParam.Mwb.u2Bgain;
        pAWB_ApplyGain(handle);
    }
}

void pAWB_CTManualGain(cam_awb_handle_t *handle)
{
    pAWB_ColorTempToGain(handle, handle->AwbParam.CtMwb.u4CT, &handle->sApplyGain.u4Rgain, &handle->sApplyGain.u4Bgain);
    handle->u2ColorTemp = handle->AwbParam.CtMwb.u4CT;
    pAWB_CheckGain(handle);
    pAWB_ApplyGain(handle);
}

static MS_S32 pAWB_SetApiState(cam_awb_handle_t *handle, AWB_API_STATE state)
{
    handle->AwbParam.Awb.eApiState = state;
    if (state == AWB_API_STATE_PAUSE)
        handle->AwbParam.Awb.eAwbState = AWB_SM_PAUSE;
    return 0;
}

static MS_S32 pAWB_GetApiState(cam_awb_handle_t *handle, AWB_API_STATE *state)
{
    *state = handle->AwbParam.Awb.eApiState;
    return 0;
}

static inline MS_S32 pAWB_SetApiMode(cam_awb_handle_t *handle, AWB_API_MODE mode)
{
    handle->AwbParam.Awb.eApiMode = mode;
    if (handle->AwbParam.Awb.eApiState != AWB_API_STATE_PAUSE)
    {
        if (mode == AWB_API_MODE_MANUAL)
            handle->AwbParam.Awb.eAwbState = AWB_SM_MANUAL;
        else if (mode == AWB_API_MODE_CTMANUAL)
            handle->AwbParam.Awb.eAwbState = AWB_SM_CTMANUAL;
        else
            handle->AwbParam.Awb.eAwbState = AWB_SM_CAL;
    }
    return 0;
}

static MS_S32 pAWB_GetApiMode(cam_awb_handle_t *handle, AWB_API_MODE *mode)
{
    *mode = handle->AwbParam.Awb.eApiMode;
    return 0;
}

static MS_S32 pAWB_SetMwbAttr(cam_awb_handle_t *handle, MWB_PARAMS *sMwbAttr)
{
    handle->AwbParam.Mwb = *sMwbAttr;
    return 0;
}

static MS_S32 pAWB_GetMwbAttr(cam_awb_handle_t *handle, MWB_PARAMS *pMwbAttr)
{
    *pMwbAttr = handle->AwbParam.Mwb;
    return 0;
}

static MS_S32 pAWB_SetConvergeSpeed(cam_awb_handle_t *handle, MS_U8 speed)
{
    if (speed < 1)
        speed = 1;
    if (speed > 100)
        speed = 100;
    handle->AwbParam.Awb.uSpeed = speed;
    return 0;
}

static MS_S32 pAWB_GetConvergeSpeed(cam_awb_handle_t *handle, MS_U8 *speed)
{
    *speed = handle->AwbParam.Awb.uSpeed;
    return 0;
}

static MS_S32 pAWB_SetConvergeThd(cam_awb_handle_t *handle, MS_U8 InThreshold, MS_U8 OutThreshold)
{
    handle->AwbParam.Awb.uConvInThd = InThreshold;
    handle->AwbParam.Awb.uConvOutThd = OutThreshold;
    return 0;
}

static MS_S32 pAWB_GetConvergeThd(cam_awb_handle_t *handle, MS_U8 *InThreshold, MS_U8 *OutThreshold)
{
    *InThreshold = handle->AwbParam.Awb.uConvInThd;
    *OutThreshold = handle->AwbParam.Awb.uConvOutThd;
    return 0;
}

static MS_S32 pAWB_SetAwbAlgMode(cam_awb_handle_t *handle, AWB_ALG_MODE eAwbAlgMode)
{
    if (eAwbAlgMode >= AWB_ALG_NUM)
        return -1;
    handle->AwbParam.Awb.eAlgType = eAwbAlgMode;
    return 0;
}

static MS_S32 pAWB_GetAwbAlgMode(cam_awb_handle_t *handle, MS_U16 *eAwbAlgMode)
{
    *eAwbAlgMode = handle->AwbParam.Awb.eAlgType;
    return 0;
}

static MS_S32 pAWB_SetAwbAdvMode(cam_awb_handle_t *handle, MS_U16 eAwbAdvMode)
{
    if (eAwbAdvMode >= AWB_ADV_NUM)
        return -1;
    handle->AwbParam.Awb.eAdvType = eAwbAdvMode;
    return 0;
}

static MS_S32 pAWB_GetAwbAdvMode(cam_awb_handle_t *handle, MS_U16 *eAwbAdvMode)
{
    *eAwbAdvMode = handle->AwbParam.Awb.eAdvType;
    return 0;
}

static MS_S32 pAWB_SetGainStrength(cam_awb_handle_t *handle, MS_U8 RGstreh, MS_U8 BGstreh)
{
    handle->AwbParam.Awb.uRGStrength = RGstreh;
    handle->AwbParam.Awb.uBGStrength = BGstreh;
    return 0;
}

static MS_S32 pAWB_GetGainStrength(cam_awb_handle_t *handle, MS_U8 *RGstreh, MS_U8 *BGstreh)
{
    *RGstreh = handle->AwbParam.Awb.uRGStrength;
    *BGstreh = handle->AwbParam.Awb.uBGStrength;
    return 0;
}

static MS_S32 pAWB_SetCtLimit(cam_awb_handle_t *handle, AWB_CTLIMIT sCtLimit)
{
    AWB_CTLIMIT sCtLimit_local = sCtLimit;

    if (sCtLimit_local.u2MaxRgain > 8191)
        sCtLimit_local.u2MaxRgain = 8191;
    if (sCtLimit_local.u2MaxRgain < 256)
        sCtLimit_local.u2MaxRgain = 256;
    if (sCtLimit_local.u2MinRgain > 8191)
        sCtLimit_local.u2MinRgain = 8191;
    if (sCtLimit_local.u2MinRgain < 256)
        sCtLimit_local.u2MinRgain = 256;
    if (sCtLimit_local.u2MaxBgain > 8191)
        sCtLimit_local.u2MaxBgain = 8191;
    if (sCtLimit_local.u2MaxBgain < 256)
        sCtLimit_local.u2MaxBgain = 256;
    if (sCtLimit_local.u2MinBgain > 8191)
        sCtLimit_local.u2MinBgain = 8191;
    if (sCtLimit_local.u2MinBgain < 256)
        sCtLimit_local.u2MinBgain = 256;

    if (sCtLimit_local.u2MaxRgain < sCtLimit_local.u2MinRgain || sCtLimit_local.u2MaxBgain < sCtLimit_local.u2MinBgain)
    {
        CamOsPrintf("[%s] Set Ct Limit Error: MaxRG=%hu,MinRG=%hu,MaxBG=%hu,MinBG=%hu\n", __FUNCTION__, sCtLimit_local.u2MaxRgain, sCtLimit_local.u2MinRgain, sCtLimit_local.u2MaxBgain, sCtLimit_local.u2MinBgain);
        return -1;
    }
    handle->AwbParam.Awb.stCTLimit = sCtLimit_local;
    return 0;
}

static MS_S32 pAWB_GetCtLimit(cam_awb_handle_t *handle, AWB_CTLIMIT *sCtLimit)
{
    *sCtLimit = handle->AwbParam.Awb.stCTLimit;
    return 0;
}

static inline MS_S32 pAWB_SetLvColorTempWeight(cam_awb_handle_t *handle, MS_U16 uLvIndex, MS_U16 *pWeight)
{
    MS_S32 i;

    if (uLvIndex >= 18 || pWeight == NULL)
    {
        CamOsPrintf("[%s] Set Light Weight Error: LV=%hu,WtAddr=0x%08x\n", __FUNCTION__, uLvIndex, pWeight);
        return -1;
    }
    for (i = 0; i < 10; i++)
        handle->AwbParam.Awb.u2LvWeight[i][uLvIndex] = pWeight[i];
    return 0;
}

static inline MS_S32 pAWB_GetLvColorTempWeight(cam_awb_handle_t *handle, MS_U16 uLvIndex, MS_U16 *pWeight)
{
    MS_S32 i;

    if (uLvIndex >= 18 || pWeight == NULL)
    {
        CamOsPrintf("[%s] Get Light Weight Error: LV=%hu,WtAddr=0x%08x\n", __FUNCTION__, uLvIndex, pWeight);
        return -1;
    }
    for (i = 0; i < 10; i++)
        pWeight[i] = handle->AwbParam.Awb.u2LvWeight[i][uLvIndex];
    return 0;
}

static inline MS_S32 pAWB_SetPreferRRatio(cam_awb_handle_t *handle, MS_U16 uLvIndex, MS_U16 *pRatio)
{
    MS_S32 i;

    if (uLvIndex >= 18 || pRatio == NULL)
    {
        CamOsPrintf("[%s] Set Prefer R Ratio Error: LV=%hu,WtAddr=0x%08x\n", __FUNCTION__, uLvIndex, pRatio);
        return -1;
    }
    for (i = 0; i < 10; i++)
        handle->AwbParam.Awb.u2PreferRRatio[i][uLvIndex] = pRatio[i];
    return 0;
}

static inline MS_S32 pAWB_GetPreferRRatio(cam_awb_handle_t *handle, MS_U16 uLvIndex, MS_U16 *pRatio)
{
    MS_S32 i;

    if (uLvIndex >= 18 || pRatio == NULL)
    {
        CamOsPrintf("[%s] Get Prefer R Ratio Error: LV=%hu,WtAddr=0x%08x\n", __FUNCTION__, uLvIndex, pRatio);
        return -1;
    }
    for (i = 0; i < 10; i++)
        pRatio[i] = handle->AwbParam.Awb.u2PreferRRatio[i][uLvIndex];
    return 0;
}

static inline MS_S32 pAWB_SetPreferBRatio(cam_awb_handle_t *handle, MS_U16 uLvIndex, MS_U16 *pRatio)
{
    MS_S32 i;

    if (uLvIndex >= 18 || pRatio == NULL)
    {
        CamOsPrintf("[%s] Set Prefer R Ratio Error: LV=%hu,WtAddr=0x%08x\n", __FUNCTION__, uLvIndex, pRatio);
        return -1;
    }
    for (i = 0; i < 10; i++)
        handle->AwbParam.Awb.u2PreferBRatio[i][uLvIndex] = pRatio[i];
    return 0;
}

static inline MS_S32 pAWB_GetPreferBRatio(cam_awb_handle_t *handle, MS_U16 uLvIndex, MS_U16 *pRatio)
{
    MS_S32 i;

    if (uLvIndex >= 18 || pRatio == NULL)
    {
        CamOsPrintf("[%s] Get Prefer R Ratio Error: LV=%hu,WtAddr=0x%08x\n", __FUNCTION__, uLvIndex, pRatio);
        return -1;
    }
    for (i = 0; i < 10; i++)
        pRatio[i] = handle->AwbParam.Awb.u2PreferBRatio[i][uLvIndex];
    return 0;
}

static inline MS_S32 pAWB_SetWpWeight(cam_awb_handle_t *handle, MS_U16 *pWeight)
{
    MS_S32 i;

    if (pWeight == NULL)
        return -1;
    for (i = 0; i < 10; i++)
        handle->AwbParam.Awb.u2WpWeight[i] = pWeight[i];
    return 0;
}

static inline MS_S32 pAWB_GetWpWeight(cam_awb_handle_t *handle, MS_U16 *pWeight)
{
    MS_S32 i;

    if (pWeight == NULL)
        return -1;
    for (i = 0; i < 10; i++)
        pWeight[i] = handle->AwbParam.Awb.u2WpWeight[i];
    return 0;
}

static MS_S32 pAWB_SetWeightWin(cam_awb_handle_t *handle, MS_U32 *pWeight)
{
    if (pWeight == NULL)
        return -1;
    memcpy(handle->AwbParam.Awb.u4WeightWin, pWeight, sizeof(handle->AwbParam.Awb.u4WeightWin));
    return 0;
}

static MS_S32 pAWB_GetWeightWin(cam_awb_handle_t *handle, MS_U32 *pWeight)
{
    if (pWeight == NULL)
        return -1;
    memcpy(pWeight, handle->AwbParam.Awb.u4WeightWin, sizeof(handle->AwbParam.Awb.u4WeightWin));
    return 0;
}

static MS_S32 pAWB_SetUserExtraArea(cam_awb_handle_t *handle, ADV_PARAMS pExtraAttr)
{
    MS_S32 nReturn = 0;
    MS_S32 i;
    MS_S32 nX;
    MS_S32 nY;
    MS_S32 StartX;
    MS_S32 EndX;
    MS_S32 StartY;
    MS_S32 EndY;
    MS_S32 nOffset;
    MS_S32 nStart;
    MS_CAM_BOOL bAreaOk;

    handle->AwbParam.Adv = pExtraAttr;
    memset(handle->AwbParam.stAwbLightUserArea, 1, sizeof(handle->AwbParam.stAwbLightUserArea));
    memset(handle->AwbParam.stAwbLightUserParam, 0, sizeof(handle->AwbParam.stAwbLightUserParam));

    for (i = 0; i < 4; i++)
    {
        bAreaOk = MS_FALSE;
        if (pExtraAttr.stUserArea[i].u2WhiteBgain >= 256 && pExtraAttr.stUserArea[i].u2WhiteBgain < 8192
            && pExtraAttr.stUserArea[i].u2WhiteRgain >= 256 && pExtraAttr.stUserArea[i].u2WhiteRgain < 8192
            && pExtraAttr.stUserArea[i].uAreaSize >= 1 && pExtraAttr.stUserArea[i].uAreaSize <= 32)
        {
            bAreaOk = MS_TRUE;
        }

        if (bAreaOk)
        {
            pAWB_RBgainToXY(handle, pExtraAttr.stUserArea[i].u2WhiteRgain, pExtraAttr.stUserArea[i].u2WhiteBgain, &nX, &nY);
            nOffset = pExtraAttr.stUserArea[i].uAreaSize % 2;
            nStart = pExtraAttr.stUserArea[i].uAreaSize / 2;
            StartX = nX - (nOffset + nStart);
            if (StartX < 0)
                StartX = 0;
            EndX = nX + nStart;
            StartY = nY - nStart;
            if (StartY < 0)
                StartY = 0;
            EndY = nY + nOffset + nStart;

            handle->AwbParam.stAwbLightUserArea[i].P0_X = StartX;
            handle->AwbParam.stAwbLightUserArea[i].P0_Y = EndY;
            handle->AwbParam.stAwbLightUserArea[i].P1_X = StartX;
            handle->AwbParam.stAwbLightUserArea[i].P1_Y = StartY;
            handle->AwbParam.stAwbLightUserArea[i].P2_X = EndX;
            handle->AwbParam.stAwbLightUserArea[i].P2_Y = StartY;
            handle->AwbParam.stAwbLightUserArea[i].P3_X = EndX;
            handle->AwbParam.stAwbLightUserArea[i].P3_Y = EndY;
            handle->AwbParam.stAwbLightUserParam[i].bEnable = MS_TRUE;
        }
        else
        {
            handle->AwbParam.stAwbLightUserArea[i].P0_X = 1;
            handle->AwbParam.stAwbLightUserArea[i].P0_Y = 1;
            handle->AwbParam.stAwbLightUserArea[i].P1_X = 1;
            handle->AwbParam.stAwbLightUserArea[i].P1_Y = 1;
            handle->AwbParam.stAwbLightUserArea[i].P2_X = 1;
            handle->AwbParam.stAwbLightUserArea[i].P2_Y = 1;
            handle->AwbParam.stAwbLightUserArea[i].P3_X = 1;
            handle->AwbParam.stAwbLightUserArea[i].P3_Y = 1;
            handle->AwbParam.stAwbLightUserParam[i].bEnable = MS_FALSE;
        }
        handle->AwbParam.stAwbLightUserParam[i].bExclude = pExtraAttr.stUserArea[i].bExclude;
    }
    return nReturn;
}

static MS_S32 pAWB_GetUserExtraArea(cam_awb_handle_t *handle, ADV_PARAMS *pExtraAttr)
{
    *pExtraAttr = handle->AwbParam.Adv;
    return 0;
}

static inline MS_S32 pAWB_SetCTMwb(cam_awb_handle_t *handle, CTMWB_PARAMS *sCTMwb)
{
    handle->AwbParam.CtMwb = *sCTMwb;
    if (handle->AwbParam.Awb.eApiState != AWB_API_STATE_PAUSE && handle->AwbParam.Awb.eApiMode == AWB_API_MODE_CTMANUAL)
        handle->AwbParam.Awb.eAwbState = AWB_SM_CTMANUAL;
    return 0;
}

static MS_S32 pAWB_GetCTMwb(cam_awb_handle_t *handle, CTMWB_PARAMS *pCTMwb)
{
    *pCTMwb = handle->AwbParam.CtMwb;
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

static MS_S32 pAWB_SetDayNightDetectionParam(cam_awb_handle_t *handle, AWB_DAYNIGHT_DETECTION_PARAM *sDNDetectParam)
{
    handle->sDNDetection.strParam = *sDNDetectParam;
    if (handle->sDNDetection.strParam.u4N2D_VsbLtScoreThd > 2000)
        handle->sDNDetection.strParam.u4N2D_VsbLtScoreThd = 2000;
    return 0;
}

static MS_S32 pAWB_GetDayNightDetectionParam(cam_awb_handle_t *handle, AWB_DAYNIGHT_DETECTION_PARAM *sDNDetectParam)
{
    *sDNDetectParam = handle->sDNDetection.strParam;
    return 0;
}

static MS_S32 pAWB_SetGoldenLightArea(cam_awb_handle_t *handle, AWB_CT_CALIB_S *pLightArea)
{
    MS_S32 nRgain;
    MS_S32 nBgain;
    MS_S32 i;
    MS_S32 nReturn = 0;
    MS_U8 uParamNum = 4;
    MS_U16 pStartPx[10];
    MS_U16 pStartPy[10];
    MS_U16 pWidth[10];
    MS_U16 pHeight[10];
    AWB_LIGHT_AREA sLightArea[10];

    for (i = 0; i < 10; i++)
    {
        pStartPx[i] = pLightArea->u2CtParams[i * uParamNum + 0];
        pStartPy[i] = pLightArea->u2CtParams[i * uParamNum + 1];
        pWidth[i] = pLightArea->u2CtParams[i * uParamNum + 2];
        pHeight[i] = pLightArea->u2CtParams[i * uParamNum + 3];
    }

    for (i = 0; i < 9; i++)
    {
        if (i < 5)
        {
            if (pStartPy[i] < pStartPy[i + 1] + 1)
                nReturn = -1;
        }
        else
        {
            if (pStartPx[i + 1] - 1 < pStartPx[i])
                nReturn = -1;
        }
    }

    for (i = 0; i < 10; i++)
    {
        if (pStartPy[i] < pHeight[i])
            nReturn = -1;
        if (pWidth[i] == 0)
            nReturn = -1;
        else if (pHeight[i] == 0)
            nReturn = -1;
    }

    if (pLightArea->u2StartIdx < 10 && pLightArea->u2EndIdx < 10 && pLightArea->u2StartIdx <= pLightArea->u2EndIdx && nReturn == 0)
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
        }
        for (i = 0; i < 10; i++)
        {
            nBgain = 204800 / (sLightArea[i].P0_Y + sLightArea[i].P1_Y);
            nRgain = 204800 / (sLightArea[i].P0_X + sLightArea[i].P3_X);
            handle->AwbParam.stAwbCtCurve[i].u2Bgain = nBgain;
            handle->AwbParam.stAwbCtCurve[i].u2Rgain = nRgain;
        }
        memcpy(handle->AwbParam.stAwbLightArea, sLightArea, sizeof(handle->AwbParam.stAwbLightArea));
        handle->pLightArea = handle->AwbParam.stAwbLightArea;
        pAWB_InitCaliParam(handle, MS_TRUE);
        pAWB_UpdateLightAeraHighPrecision(handle);
        handle->AwbParam.u2LightStart = pLightArea->u2StartIdx;
        handle->AwbParam.u2LightEnd = pLightArea->u2EndIdx;
    }
    else
    {
        nReturn = -1;
    }
    return nReturn;
}

static MS_S32 pAWB_GetGoldenLightArea(cam_awb_handle_t *handle, AWB_CT_CALIB_S *pLightArea)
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
        pStartPx[i] = handle->AwbParam.stAwbLightArea[i].P0_X;
        pStartPy[i] = handle->AwbParam.stAwbLightArea[i].P0_Y;
        pWidth[i] = handle->AwbParam.stAwbLightArea[i].P3_X - handle->AwbParam.stAwbLightArea[i].P0_X;
        pHeight[i] = handle->AwbParam.stAwbLightArea[i].P0_Y - handle->AwbParam.stAwbLightArea[i].P1_Y;
    }
    for (i = 0; i < 10; i++)
    {
        pLightArea->u2CtParams[i * nParamNum + 0] = pStartPx[i];
        pLightArea->u2CtParams[i * nParamNum + 1] = pStartPy[i];
        pLightArea->u2CtParams[i * nParamNum + 2] = pWidth[i];
        pLightArea->u2CtParams[i * nParamNum + 3] = pHeight[i];
    }
    pLightArea->u2StartIdx = handle->AwbParam.u2LightStart;
    pLightArea->u2EndIdx = handle->AwbParam.u2LightEnd;
    return nReturn;
}

static MS_S32 pAWB_GetCurLightArea(cam_awb_handle_t *handle, AWB_CT_PARAMS_S *pLightArea)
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
        pStartPx[i] = handle->AwbParam.stAwbCaliLightArea[i].P0_X;
        pStartPy[i] = handle->AwbParam.stAwbCaliLightArea[i].P0_Y;
        pWidth[i] = handle->AwbParam.stAwbCaliLightArea[i].P3_X - handle->AwbParam.stAwbCaliLightArea[i].P0_X;
        pHeight[i] = handle->AwbParam.stAwbCaliLightArea[i].P0_Y - handle->AwbParam.stAwbCaliLightArea[i].P1_Y;
    }
    for (i = 0; i < 10; i++)
    {
        pLightArea->u2CtParams[i * nParamNum + 0] = pStartPx[i];
        pLightArea->u2CtParams[i * nParamNum + 1] = pStartPy[i];
        pLightArea->u2CtParams[i * nParamNum + 2] = pWidth[i];
        pLightArea->u2CtParams[i * nParamNum + 3] = pHeight[i];
    }
    return nReturn;
}

static inline MS_S32 pAWB_GetCTStatistics(cam_awb_handle_t *handle, MS_U16 *u2Width, MS_U16 *u2Height, MS_U16 *pStatisX, MS_U16 *pStatisY)
{
    MS_S32 x;
    MS_S32 y;
    MS_S32 index;
    MS_S32 ssidx = 0;
    MS_S32 nSuccess = -1;
    MS_U32 rg_ratio;
    MS_U32 bg_ratio;

    if (pStatisX != NULL && pStatisY != NULL)
    {
        *u2Width = ((128 / handle->AwbParam.u2SubSampleX) < 64) ? (128 / handle->AwbParam.u2SubSampleX) : 64;
        *u2Height = 90 / handle->AwbParam.u2SubSampleY;
        for (y = 0; y < *u2Height; y++)
        {
            index = y * handle->AwbParam.u2SubSampleY * 128;
            for (x = 0; x < *u2Width; x++)
            {
                if (handle->AwbInputParameter->pAwbStatis->Avgs[index].uAvgR < handle->AwbParam.u2LumMax
                    && handle->AwbInputParameter->pAwbStatis->Avgs[index].uAvgR > handle->AwbParam.u2LumMin
                    && handle->AwbInputParameter->pAwbStatis->Avgs[index].uAvgG < handle->AwbParam.u2LumMax
                    && handle->AwbInputParameter->pAwbStatis->Avgs[index].uAvgG > handle->AwbParam.u2LumMin
                    && handle->AwbInputParameter->pAwbStatis->Avgs[index].uAvgB < handle->AwbParam.u2LumMax
                    && handle->AwbInputParameter->pAwbStatis->Avgs[index].uAvgB > handle->AwbParam.u2LumMin
                    && handle->AwbInputParameter->pAwbStatis->Avgs[index].uAvgG != 0)
                {
                    rg_ratio = (DivGTbl[handle->AwbInputParameter->pAwbStatis->Avgs[index].uAvgG] * handle->AwbInputParameter->pAwbStatis->Avgs[index].uAvgR) >> 8;
                    bg_ratio = (DivGTbl[handle->AwbInputParameter->pAwbStatis->Avgs[index].uAvgG] * handle->AwbInputParameter->pAwbStatis->Avgs[index].uAvgB) >> 8;
                }
                else
                {
                    rg_ratio = 0;
                    bg_ratio = 0;
                }
                pStatisX[ssidx] = rg_ratio;
                pStatisY[ssidx] = bg_ratio;
                ssidx++;
                index += handle->AwbParam.u2SubSampleX;
            }
        }
        nSuccess = 0;
    }
    return nSuccess;
}

MS_S32 pAWB_GetAreaOffset(cam_awb_handle_t *handle, MS_S32 PArea, MS_S32 PDefault, MS_S32 PCali, MS_S32 Ratio)
{
    MS_S32 PTarget;

    if (PArea > PDefault)
        PTarget = PCali + (Ratio * (PArea - PDefault)) / 100;
    else
        PTarget = PCali - (Ratio * (PDefault - PArea)) / 100;
    return PTarget;
}

MS_S32 pAWB_CaliLightArea(cam_awb_handle_t *handle, AWB_LIGHT_AREA *pCaliLightArea, MS_S32 DefaultRG_H, MS_S32 DefaultBG_H, MS_S32 CaliRG_H, MS_S32 CaliBG_H, MS_S32 X_Ratio, MS_S32 Y_Ratio)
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

MS_S32 pAWB_InitCaliParam(cam_awb_handle_t *handle, MS_CAM_BOOL bLock)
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
    MS_S32 nReturn = -1;
    AWB_LIGHT_AREA pCaliLightArea[10];

    if (handle->sCaliData.bEnable == MS_TRUE && (handle->sCaliData.u2CaliLightNum == 1 || handle->sCaliData.u2CaliLightNum == 2))
    {
        CaliRG_H = 102400 / handle->sCaliData.sCaliGain[1].u4Rgain;
        CaliBG_H = 102400 / handle->sCaliData.sCaliGain[1].u4Bgain;
        DefaultRG_H = 102400 / handle->sCaliData.sCaliGain[0].u4Rgain;
        DefaultBG_H = 102400 / handle->sCaliData.sCaliGain[0].u4Bgain;
        if (handle->sCaliData.u2CaliLightNum == 2)
        {
            DefaultRG_L = 102400 / handle->sCaliData.sCaliGain[2].u4Rgain;
            if (DefaultRG_H != DefaultRG_L)
            {
                DefaultBG_L = 102400 / handle->sCaliData.sCaliGain[2].u4Bgain;
                if (DefaultBG_H != DefaultBG_L)
                {
                    CaliRG_L = 102400 / handle->sCaliData.sCaliGain[3].u4Rgain;
                    X_Ratio = ((CaliRG_L - CaliRG_H) * 100) / (DefaultRG_L - DefaultRG_H);
                    CaliBG_L = 102400 / handle->sCaliData.sCaliGain[3].u4Bgain;
                    Y_Ratio = ((CaliBG_H - CaliBG_L) * 100) / (DefaultBG_H - DefaultBG_L);
                }
            }
        }

        memcpy(pCaliLightArea, handle->AwbParam.stAwbLightArea, sizeof(pCaliLightArea));
        nReturn = 0;
        for (i = 0; i < 10; i++)
        {
            if (handle->AwbParam.stAwbLightArea[i].P0_X > 1 && handle->AwbParam.stAwbLightArea[i].P0_Y > 1
                && handle->AwbParam.stAwbLightArea[i].P1_X > 1 && handle->AwbParam.stAwbLightArea[i].P1_Y > 1
                && handle->AwbParam.stAwbLightArea[i].P2_X > 1 && handle->AwbParam.stAwbLightArea[i].P2_Y > 1
                && handle->AwbParam.stAwbLightArea[i].P3_X > 1 && handle->AwbParam.stAwbLightArea[i].P3_Y > 1)
            {
                nReturn = pAWB_CaliLightArea(handle, &pCaliLightArea[i], DefaultRG_H, DefaultBG_H, CaliRG_H, CaliBG_H, X_Ratio, Y_Ratio);
                if (nReturn == -1)
                    return nReturn;
            }
        }

        if (nReturn == 0)
        {
            memcpy(handle->AwbParam.stAwbCaliLightArea, pCaliLightArea, sizeof(handle->AwbParam.stAwbCaliLightArea));
            for (i = 0; i < 10; i++)
            {
                nBgain = 204800 / (pCaliLightArea[i].P0_Y + pCaliLightArea[i].P1_Y);
                nRgain = 204800 / (pCaliLightArea[i].P0_X + pCaliLightArea[i].P3_X);
                handle->AwbParam.stAwbCtCurve[i].u2Bgain = nBgain;
                handle->AwbParam.stAwbCtCurve[i].u2Rgain = nRgain;
            }
            handle->pLightArea = handle->AwbParam.stAwbCaliLightArea;
            pAWB_UpdateLightAeraHighPrecision(handle);
        }
    }
    else
    {
        memcpy(handle->AwbParam.stAwbCaliLightArea, handle->AwbParam.stAwbLightArea, sizeof(handle->AwbParam.stAwbCaliLightArea));
    }
    return nReturn;
}

inline MS_S32 pAWB_VerifyUnitCalibration(cam_awb_handle_t *handle, AWB_UNIT_CALIB_ATTR_S *sCalibData)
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

static MS_S32 pAWB_ApplyUnitCalibration(cam_awb_handle_t *handle, AWB_UNIT_CALIB_ATTR_S *sCalibData)
{
    MS_S32 nReturn;

    nReturn = pAWB_VerifyUnitCalibration(handle, sCalibData);
    if (nReturn == 0)
    {
        handle->sCaliData.bEnable = MS_TRUE;
        handle->sCaliData.sCaliGain[0].u4Rgain = sCalibData->sGolden.u2HighRg;
        handle->sCaliData.sCaliGain[0].u4Bgain = sCalibData->sGolden.u2HighBg;
        handle->sCaliData.sCaliGain[1].u4Rgain = sCalibData->sModule.u2HighRg;
        handle->sCaliData.sCaliGain[1].u4Bgain = sCalibData->sModule.u2HighBg;
        if (sCalibData->u4CaliNum == 2)
        {
            handle->sCaliData.sCaliGain[2].u4Rgain = sCalibData->sGolden.u2LowRg;
            handle->sCaliData.sCaliGain[2].u4Bgain = sCalibData->sGolden.u2LowBg;
            handle->sCaliData.sCaliGain[3].u4Rgain = sCalibData->sModule.u2LowRg;
            handle->sCaliData.sCaliGain[3].u4Bgain = sCalibData->sModule.u2LowBg;
        }
        else
        {
            handle->sCaliData.sCaliGain[2].u4Rgain = 1024;
            handle->sCaliData.sCaliGain[2].u4Bgain = 1024;
            handle->sCaliData.sCaliGain[3].u4Rgain = 1024;
            handle->sCaliData.sCaliGain[3].u4Bgain = 1024;
        }
        handle->sCaliData.u2CaliLightNum = sCalibData->u4CaliNum;
        nReturn = pAWB_InitCaliParam(handle, MS_TRUE);
    }

    if (nReturn == -1)
    {
        CamOsPrintf("[%s] - Error : %hu,%hu,%hu,%hu,%hu,%hu,%hu,%hu,%hu\n", __FUNCTION__, handle->sCaliData.u2CaliLightNum,
                    sCalibData->sGolden.u2HighRg, sCalibData->sGolden.u2HighBg, sCalibData->sGolden.u2LowRg, sCalibData->sGolden.u2LowBg,
                    sCalibData->sModule.u2HighRg, sCalibData->sModule.u2HighBg, sCalibData->sModule.u2LowRg, sCalibData->sModule.u2LowBg);
    }
    return nReturn;
}

MS_S32 pAWB_CombineMultiDevice(cam_awb_handle_t *handle)
{
    AwbInput_t *pInput = handle->AwbInputParameter;
    MS_U32 u4Num, x, y, i, c, u4Sum;
    MS_U8 *pRow;
    MS_U8 uRow[3][8 * 128];

    if (pInput->nSize < sizeof(AwbInput_t))
        return 0;

    u4Num = pInput->nDevNum;
    if ((u4Num < 2) || (u4Num > 8) || !pInput->pAwbStatis)
        return 0;

    for (y = 0; y < 90; y++)
    {
        pRow = (MS_U8 *)pInput->pAwbStatis + y * 128 * 3;
        for (x = 0; x < 128 * u4Num; x++)
        {
            for (c = 0; c < 3; c++)
                uRow[c][x] = pRow[x / 128 * pInput->nDevStride + x % 128 * 3 + c];
        }

        for (x = 0; x < 128; x++)
        {
            for (c = 0; c < 3; c++)
            {
                for (i = 0, u4Sum = 0; i < u4Num; i++)
                    u4Sum += uRow[c][x * u4Num + i];
                pRow[x * 3 + c] = u4Sum / u4Num;
            }
        }
    }

    return 0;
}

MS_S32 DoAwb(AwbHandle _handle, AwbInput_t *input_param, AwbOutput_t *output_param)
{
    MS_CAM_BOOL bAwbEnable;
    cam_awb_handle_t *awbhandle = (cam_awb_handle_t *)_handle;

    awbhandle->AwbInputParameter = input_param;
    awbhandle->AwbOutputParameter = output_param;
    pAWB_CombineMultiDevice(awbhandle);
    pAWB_GetDebugLevel(awbhandle);
    bAwbEnable = awbhandle->AwbInputParameter->tAWBDebug->AWB_DEBUG_AWB_ENABLE;

    if (awbhandle->bDoInitFrameCnt == MS_TRUE)
    {
        awbhandle->u4InitFrameCnt = awbhandle->AwbInputParameter->nFrameCount;
        awbhandle->bDoInitFrameCnt = MS_FALSE;
    }
    awbhandle->u4SyncFrameCnt = awbhandle->AwbInputParameter->nFrameCount;
    awbhandle->u4LvValue = clamp((awbhandle->AwbInputParameter->nBV * 10 + 8192) / 16384 + 50, 0, 200);
    pAWB_SetBlockValidSize(awbhandle);

    switch (awbhandle->AwbParam.Awb.eAwbState)
    {
        case AWB_SM_CAL:
            if (bAwbEnable == MS_TRUE)
            {
                pAWB_GetStatisticsExt(awbhandle);
                pAWB_Process(awbhandle);
            }
            break;
        case AWB_SM_MANUAL:
            pAWB_ManualGain(awbhandle);
            awbhandle->AwbParam.Awb.eAwbState = AWB_SM_PAUSE;
            break;
        case AWB_SM_CTMANUAL:
            pAWB_CTManualGain(awbhandle);
            awbhandle->AwbParam.Awb.eAwbState = AWB_SM_PAUSE;
            break;
        case AWB_SM_RESUME:
            awbhandle->AwbParam.Awb.eAwbState = AWB_SM_CAL;
            break;
        default:
            break;
    }

    pAWB_ShowApiParameters(awbhandle);
    return 0;
}
EXPORT_SYMBOL(DoAwb);

void pAWB_InitGain(cam_awb_handle_t *handle)
{
    MS_U32 r_gain;
    MS_U32 g_gain;
    MS_U32 b_gain;
    MS_S32 i;

    handle->sMultiLS.uRefWPInd = 3;
    r_gain = handle->sInitGain.u4Rgain;
    g_gain = handle->sInitGain.u4Grgain;
    b_gain = handle->sInitGain.u4Bgain;
    if (handle->sInitGain.u4Rgain == 1024 && handle->sInitGain.u4Grgain == 1024 && handle->sInitGain.u4Gbgain == 1024 && handle->sInitGain.u4Bgain == 1024)
    {
        r_gain = handle->AwbParam.stAwbCtCurve[4].u2Rgain;
        b_gain = handle->AwbParam.stAwbCtCurve[4].u2Bgain;
    }

    handle->sCurGain.u4Grgain = g_gain;
    handle->sCurGain.u4Gbgain = g_gain;
    handle->sApplyGain.u4Grgain = g_gain;
    handle->sApplyGain.u4Gbgain = g_gain;
    handle->sCurGain.u4Rgain = r_gain;
    handle->sCurGain.u4Bgain = b_gain;
    handle->sApplyGain.u4Rgain = r_gain;
    handle->sApplyGain.u4Bgain = b_gain;

    for (i = 0; i < 10; i++)
    {
        handle->sLightGain[i].u4Rgain = r_gain;
        handle->sLightGain[i].u4Bgain = b_gain;
    }
    for (i = 0; i < 8; i++)
    {
        handle->sPreGain[i].u4Rgain = r_gain;
        handle->sPreGain[i].u4Bgain = b_gain;
        handle->sPreGain[i].u4Confidence = 0;
        handle->sPreGain[i].u4FrameCnt = 0;
    }
    pAWB_CheckGain(handle);
    pAWB_ApplyGain(handle);
}

void pAWB_InitFuncPtr(cam_awb_handle_t *handle)
{
    handle->pAWB_SetApiState = pAWB_SetApiState;
    handle->pAWB_GetApiState = pAWB_GetApiState;
    handle->pAWB_SetApiMode = pAWB_SetApiMode;
    handle->pAWB_GetApiMode = pAWB_GetApiMode;
    handle->pAWB_SetMwbAttr = pAWB_SetMwbAttr;
    handle->pAWB_GetMwbAttr = pAWB_GetMwbAttr;
    handle->pAWB_SetConvergeSpeed = pAWB_SetConvergeSpeed;
    handle->pAWB_GetConvergeSpeed = pAWB_GetConvergeSpeed;
    handle->pAWB_SetConvergeThd = pAWB_SetConvergeThd;
    handle->pAWB_GetConvergeThd = pAWB_GetConvergeThd;
    handle->pAWB_SetAwbAlgMode = pAWB_SetAwbAlgMode;
    handle->pAWB_GetAwbAlgMode = pAWB_GetAwbAlgMode;
    handle->pAWB_SetAwbAdvMode = pAWB_SetAwbAdvMode;
    handle->pAWB_GetAwbAdvMode = pAWB_GetAwbAdvMode;
    handle->pAWB_SetGainStrength = pAWB_SetGainStrength;
    handle->pAWB_GetGainStrength = pAWB_GetGainStrength;
    handle->pAWB_SetCtLimit = pAWB_SetCtLimit;
    handle->pAWB_GetCtLimit = pAWB_GetCtLimit;
    handle->pAWB_SetLvColorTempWeight = pAWB_SetLvColorTempWeight;
    handle->pAWB_GetLvColorTempWeight = pAWB_GetLvColorTempWeight;
    handle->pAWB_SetPreferRRatio = pAWB_SetPreferRRatio;
    handle->pAWB_GetPreferRRatio = pAWB_GetPreferRRatio;
    handle->pAWB_SetPreferBRatio = pAWB_SetPreferBRatio;
    handle->pAWB_GetPreferBRatio = pAWB_GetPreferBRatio;
    handle->pAWB_SetWpWeight = pAWB_SetWpWeight;
    handle->pAWB_GetWpWeight = pAWB_GetWpWeight;
    handle->pAWB_SetWeightWin = pAWB_SetWeightWin;
    handle->pAWB_GetWeightWin = pAWB_GetWeightWin;
    handle->pAWB_GetUserExtraArea = pAWB_GetUserExtraArea;
    handle->pAWB_SetUserExtraArea = pAWB_SetUserExtraArea;
    handle->pAWB_SetCTMwb = pAWB_SetCTMwb;
    handle->pAWB_GetCTMwb = pAWB_GetCTMwb;
    handle->pAWB_SetDayNightDetectionParam = pAWB_SetDayNightDetectionParam;
    handle->pAWB_GetDayNightDetectionParam = pAWB_GetDayNightDetectionParam;
    handle->pAWB_SetGoldenLightArea = pAWB_SetGoldenLightArea;
    handle->pAWB_GetGoldenLightArea = pAWB_GetGoldenLightArea;
    handle->pAWB_GetCurLightArea = pAWB_GetCurLightArea;
    handle->pAWB_GetCTStatistics = pAWB_GetCTStatistics;
    handle->pAWB_GetStabilizer = pAWB_GetStabilizer;
    handle->pAWB_SetStabilizer = pAWB_SetStabilizer;
    handle->pAWB_ApplyUnitCalibration = pAWB_ApplyUnitCalibration;
}

MS_U32 pAWB_InitParameters(cam_awb_handle_t *handle)
{
    MS_S32 i;
    MS_U32 UnitCcm[9] = {1024, 0, 0, 0, 1024, 0, 0, 0, 1024};
    MS_U32 CcmForLow[9] = {512, 384, 128, 0, 1024, 0, 52, 102, 870};
    MS_U32 CcmForHigh[9] = {870, 102, 52, 0, 1024, 0, 128, 384, 512};

    pAWB_GetParamFromCfg(handle);

    handle->AwbParam.Awb.eApiState = AWB_API_STATE_NORMAL;
    handle->AwbParam.Awb.eApiMode = AWB_API_MODE_AUTO;
    handle->AwbParam.Awb.eAwbState = AWB_SM_CAL;
    handle->AwbParam.Awb.eAdvType = AWB_ADV_DEFAULT;
    handle->AwbParam.Awb.eAlgType = AWB_ALG_NORMAL;
    handle->AwbParam.Awb.uRGStrength = 128;
    handle->AwbParam.Awb.uBGStrength = 128;
    handle->AwbParam.Awb.stCTLimit.u2MaxRgain = 8191;
    handle->AwbParam.Awb.stCTLimit.u2MinRgain = 256;
    handle->AwbParam.Awb.stCTLimit.u2MaxBgain = 8191;
    handle->AwbParam.Awb.stCTLimit.u2MinBgain = 256;
    memcpy(handle->AwbParam.Awb.u2WpWeight, AwbWpWeight, sizeof(AwbWpWeight));
    memcpy(handle->AwbParam.Awb.u4WeightWin, AwbWeightWin, sizeof(AwbWeightWin));

    handle->AwbParam.Mwb.u2Rgain = 1024;
    handle->AwbParam.Mwb.u2Grgain = 1024;
    handle->AwbParam.Mwb.u2Gbgain = 1024;
    handle->AwbParam.Mwb.u2Bgain = 1024;
    handle->AwbParam.CtMwb.u4CT = 5000;

    handle->AwbParam.Adv.bEnable = MS_FALSE;
    for (i = 0; i < 4; i++)
    {
        handle->AwbParam.Adv.stUserArea[i].u2WhiteRgain = 1024;
        handle->AwbParam.Adv.stUserArea[i].u2WhiteBgain = 1024;
        handle->AwbParam.Adv.stUserArea[i].uAreaSize = 1;
        handle->AwbParam.Adv.stUserArea[i].bExclude = MS_TRUE;
    }
    memcpy(handle->AwbParam.stAwbLightUserArea, AwbLightUserArea, sizeof(AwbLightUserArea));
    memcpy(handle->AwbParam.stAwbLightUserParam, AwbLightUserParam, sizeof(AwbLightUserParam));

    handle->sCaliData.bEnable = MS_FALSE;
    handle->sCaliData.u2CaliLightNum = 0;
    handle->sCaliData.sCaliGain[0].u4Rgain = 1024;
    handle->sCaliData.sCaliGain[0].u4Bgain = 1024;
    handle->sCaliData.sCaliGain[1].u4Rgain = 1024;
    handle->sCaliData.sCaliGain[1].u4Bgain = 1024;
    handle->sCaliData.sCaliGain[2].u4Rgain = 1024;
    handle->sCaliData.sCaliGain[2].u4Bgain = 1024;
    handle->sCaliData.sCaliGain[3].u4Rgain = 1024;
    handle->sCaliData.sCaliGain[3].u4Bgain = 1024;
    pAWB_InitCaliParam(handle, MS_TRUE);

    handle->sMultiLS.sParam.bEnable = MS_FALSE;
    handle->sMultiLS.sParam.uSensitive = 5;
    handle->sMultiLS.sParam.uCaliStrength = 100;
    handle->sMultiLS.sInfo.bMultiLSDetected = MS_FALSE;
    handle->sMultiLS.sInfo.bApiCcmUpdate = MS_FALSE;
    handle->sMultiLS.sInfo.Rratio_Target = 0;
    handle->sMultiLS.sInfo.Bratio_Target = 0;
    handle->sMultiLS.sInfo.Rratio_Current = 0;
    handle->sMultiLS.sInfo.Bratio_Current = 0;
    handle->sMultiLS.sInfo.Rratio_Previous = 0;
    handle->sMultiLS.sInfo.Bratio_Previous = 0;
    for (i = 0; i < 9; i++)
    {
        handle->sMultiLS.sParam.u2CcmForHigh[i] = CcmForHigh[i];
        handle->sMultiLS.sParam.u2CcmForLow[i] = CcmForLow[i];
        handle->AwbOutputParameter->nMultiLS_CaliCCM[i] = UnitCcm[i];
    }
    handle->sMultiLS.uRefWPStableCount = 0;
    memset(handle->sMultiLS.u4ChkWpWeight, 0, sizeof(handle->sMultiLS.u4ChkWpWeight));
    memcpy(handle->sMultiLS.u2AwbDynamicCTWeight, AwbDynamicCTWeight, sizeof(AwbDynamicCTWeight));
    handle->AwbOutputParameter->nMultiLS_CaliCCMUpdate = MS_FALSE;

    handle->sDNDetection.strParam.bEnable = MS_FALSE;
    handle->sDNDetection.strParam.s4D2N_BvThd = -30000;
    handle->sDNDetection.strParam.u4N2D_VsbLtScoreThd = 600;
    handle->sDNDetection.strInfo.bNight2Day = MS_FALSE;
    handle->sDNDetection.strInfo.u4N2D_VsbLtScore = 0;

    handle->sStabilizer.strParam.bEnable = MS_FALSE;
    handle->sStabilizer.strParam.u2GlbGainThd = 64;
    handle->sStabilizer.strParam.u2CountThd = 2;
    handle->sStabilizer.strParam.u2ForceTriGainThd = 150;
    handle->sStabilizer.strInfo.CurGW.u4Rgain = 0;
    handle->sStabilizer.strInfo.CurGW.u4Bgain = 0;
    handle->sStabilizer.strInfo.RefGW.u4Rgain = 8191;
    handle->sStabilizer.strInfo.RefGW.u4Bgain = 8191;

    handle->AwbParam.uDbgLevel = 0;
    handle->bDoInitFrameCnt = MS_TRUE;
    handle->AwbParam.uDoFastAWBThr = 1;
    handle->AwbParam.u2SubSampleX = 2;
    handle->AwbParam.u2SubSampleY = 1;
    handle->u4LvValue = 100;
    handle->bForceUpdate = MS_TRUE;
    handle->IsStable = 0;
    handle->uGainStableCount = 0;
    handle->u2ColorTemp = handle->AwbParam.stAwbCtCurve[4].u2ColorTemp;
    pAWB_InitGain(handle);
    return 0;
}

AwbHandle AwbInit(ISP_DBGBUF_HANDLE CfgHandle, AwbInput_t *pInput, AwbOutput_t *pOutput)
{
    cam_awb_handle_t *awb_handle;

    awb_handle = (cam_awb_handle_t *)CamOsMemCalloc(1, sizeof(cam_awb_handle_t));
    if (awb_handle == NULL)
        return NULL;
    awb_handle->AwbInputParameter = pInput;
    awb_handle->AwbOutputParameter = pOutput;
    awb_handle->isp_dbg_buf_handle = CfgHandle;
    awb_handle->sInitGain.u4Rgain = pInput->InitRgain;
    awb_handle->sInitGain.u4Grgain = pInput->InitGgain;
    awb_handle->sInitGain.u4Gbgain = pInput->InitGgain;
    awb_handle->sInitGain.u4Bgain = pInput->InitBgain;
    pAWB_InitFuncPtr(awb_handle);
    pAWB_InitParameters(awb_handle);
    return (AwbHandle)awb_handle;
}
EXPORT_SYMBOL(AwbInit);

MS_S32 AwbRelease(AwbHandle Handle)
{
    cam_awb_handle_t *awb_handle = (cam_awb_handle_t *)Handle;

    if (awb_handle != NULL)
        CamOsMemRelease(awb_handle);
    return 0;
}
EXPORT_SYMBOL(AwbRelease);

void pAWB_ShowDebugLog(cam_awb_handle_t *handle)
{
    MS_U8 i;

    if (handle->AwbParam.uDbgLevel == 1)
    {
        CamOsPrintf("[AWB_%04u] ALG = %02d, CurrRg = %05hu, CurrBg = %05hu, ApplyRg = %05hu, ApplyBg = %05hu, TRg = %05hu, TBg = %hu,05 1st = %02d, 2nd = %02d, 3rd = %02d, LV = %u, Stable = %01d, CT = %05hu, WP = %02d,",
                    handle->u4SyncFrameCnt, handle->AwbParam.Awb.eAlgType, handle->sCurGain.u4Rgain, handle->sCurGain.u4Bgain,
                    handle->sApplyGain.u4Rgain, handle->sApplyGain.u4Bgain, handle->sLightGain[9].u4Rgain, handle->sLightGain[9].u4Bgain,
                    handle->uLightFirst, handle->uLightSecond, handle->uLightThird, handle->u4LvValue, handle->IsStable,
                    handle->u2ColorTemp, handle->sMultiLS.uRefWPInd);
        for (i = 0; i < 10; i++)
            CamOsPrintf("LT[%02d] : Counts / RegionCount / Weight = %05u / %05u / %05u,", i, handle->sLightCount[i].u4Count, handle->sLightCount[i].u4RegionCount, handle->sLightCount[i].u4Weight);
        for (i = 0; i < 10; i++)
            CamOsPrintf("WpWt[%02d] : WpWeight / ChkWpWeight = %03d / %03u,", i, handle->AwbParam.Awb.u2WpWeight[i], handle->sMultiLS.u4ChkWpWeight[i]);
        for (i = 0; i < 10; i++)
            CamOsPrintf("DynWt[%02d] : Current / Target = %03d / %03d,", i, handle->sMultiLS.u2AwbDynamicCTWeight[0][i], handle->sMultiLS.u2AwbDynamicCTWeight[1][i]);
        CamOsPrintf("EffectTotal : %05u, Speed : %03hu,", handle->u4EffectTotalCount, handle->AwbParam.Awb.uSpeed);
        CamOsPrintf("Conv : %03hu, ConvOut : %03hu, ", handle->AwbParam.Awb.uConvInThd, handle->AwbParam.Awb.uConvOutThd);
    }
    else if (handle->AwbParam.uDbgLevel == 2)
    {
        CamOsPrintf("====GOLEDN LIGHT AREA====\n");
        for (i = 0; i < 10; i++)
            CamOsPrintf("Golden[%02d] : %03d, %03d, %03d, %03d\n", i, handle->AwbParam.stAwbLightArea[i].P0_X, handle->AwbParam.stAwbLightArea[i].P0_Y, handle->AwbParam.stAwbLightArea[i].P2_X, handle->AwbParam.stAwbLightArea[i].P2_Y);
        CamOsPrintf("====APPLY CALIDATA LIGHT AREA====\n");
        for (i = 0; i < 10; i++)
            CamOsPrintf("Cali[%02d] : %03d, %03d, %03d, %03d\n", i, handle->AwbParam.stAwbCaliLightArea[i].P0_X, handle->AwbParam.stAwbCaliLightArea[i].P0_Y, handle->AwbParam.stAwbCaliLightArea[i].P2_X, handle->AwbParam.stAwbCaliLightArea[i].P2_Y);
        CamOsPrintf("====CURRENT USE LIGHT AREA====\n");
        for (i = 0; i < 10; i++)
            CamOsPrintf("Current[%02d] : %03d, %03d, %03d, %03d\n", i, handle->pLightArea[i].P0_X, handle->pLightArea[i].P0_Y, handle->pLightArea[i].P2_X, handle->pLightArea[i].P2_Y);
    }
}

inline void pAWB_ShowApiParameters(cam_awb_handle_t *handle)
{
    MS_S32 i;
    MS_S32 j;

    if (handle->AwbParam.uDbgLevel == 1)
    {
        CamOsPrintf("[AWB_Manual]: u2Rgain=%hu,u2Grgain=%hu,u2Gbgain=%hu,u2Bgain=%hu\n", handle->AwbParam.Mwb.u2Rgain, handle->AwbParam.Mwb.u2Grgain, handle->AwbParam.Mwb.u2Gbgain, handle->AwbParam.Mwb.u2Bgain);
        CamOsPrintf("[AWB_Limit]: MaxRg=%hu,MinRg=%hu,MaxBg=%hu,MinBg=%hu\n", handle->AwbParam.Awb.stCTLimit.u2MaxRgain, handle->AwbParam.Awb.stCTLimit.u2MinRgain, handle->AwbParam.Awb.stCTLimit.u2MaxBgain, handle->AwbParam.Awb.stCTLimit.u2MinBgain);
        CamOsPrintf("[AWB_User]: CnvgInThd=%hu, CnvgOutThd=%hu, ALG=%d, UserEN=%d\n", handle->AwbParam.Awb.uConvInThd, handle->AwbParam.Awb.uConvOutThd, handle->AwbParam.Awb.eAlgType, handle->AwbParam.Adv.bEnable);
        for (i = 0; i < 4; i++)
            CamOsPrintf("[AWB_Aera%u]: RG=%hu,BG=%hu,Size=%d,Exd=%d\n", i, handle->AwbParam.Adv.stUserArea[i].u2WhiteRgain, handle->AwbParam.Adv.stUserArea[i].u2WhiteBgain, handle->AwbParam.Adv.stUserArea[i].uAreaSize, handle->AwbParam.Adv.stUserArea[i].bExclude);
        CamOsPrintf("[AWB_LvWeight]:\n");
        for (i = 0; i < 10; i++)
        {
            for (j = 0; j < 18; j++)
                CamOsPrintf("%hu,", handle->AwbParam.Awb.u2LvWeight[i][j]);
            CamOsPrintf("\n");
        }
    }
}

void pAWB_GetDebugLevel(cam_awb_handle_t *handle)
{
    handle->AwbParam.uDbgLevel = handle->AwbInputParameter->tAWBDebug->AWB_DEBUG_LEVEL;
}

void pAWB_SetDebugParam(cam_awb_handle_t *handle)
{
    pAWB_GetDebugLevel(handle);
}
