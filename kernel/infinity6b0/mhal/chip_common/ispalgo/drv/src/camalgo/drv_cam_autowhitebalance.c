#include "../../../../common/mhal_common.h"
#include "../../../../../include/common/mhal_cmdq.h"
#include "../../../../isp/common/drv_ms_isp_general.h"
#include "../../../hal/infinity6b0/inc/common/dbg_id.h"
#include "../../pub/drv_ms_rwcfg.h"
#include "../../../../mload/hal/infinity6b0/inc/hal_mload.h"
#include "../../../../isp/drv/pub/drv_isp_shadow.h"
#include "../../../hal/infinity6b0/inc/camalgo/iq_apiset.h"
#include "../../pub/isp_3a_if.h"
#include "../../../hal/infinity6b0/inc/camalgo/calibration_api.h"
#include "../../inc/camalgo/drv_cam_autowhitebalance.h"
#include "cam_os_wrapper.h"
#include "../../pub/mi_isp_3a_datatype.h"

int Compare(const void *a, const void *b);
unsigned int _InterpXBase(unsigned int Xin, unsigned int XinL, unsigned int XinR, unsigned int YinL, unsigned int YinR, unsigned int Base, int BaseHalf);
int pAWB_UpdateRegionWeightBase(cam_awb_handle_t *handle);
static int pAWB_UpdateLightAeraHighPrecision(cam_awb_handle_t *handle);
static int pAWB_ApplyGain(cam_awb_handle_t *handle);
static int pAWB_SetAllGain(cam_awb_handle_t *handle, MWB_GAIN sAwbGain);
static void pAWB_InitGain(cam_awb_handle_t *handle);
unsigned int pAWB_InitParameters(cam_awb_handle_t *handle);
static int pAWB_GetAreaOffset(cam_awb_handle_t *handle, int PArea, int PDefault, int PCali, int Ratio);
static int pAWB_CaliLightArea(cam_awb_handle_t *handle, AWB_LIGHT_AREA *pCaliLightArea, int DefaultRG_H, int DefaultBG_H, int CaliRG_H, int CaliBG_H, int X_Ratio, int Y_Ratio);
static int pAWB_InitCaliParam(cam_awb_handle_t *handle, MS_CAM_BOOL bLock);
static int pAWB_CalcSumGain(cam_awb_handle_t *handle);
static inline int pAWB_GetColorTempIndex(cam_awb_handle_t *handle, short unsigned int color_temp);
static inline int pAWB_GetLightAera(cam_awb_handle_t *handle, AWB_LIGHT_AREA *plightarea, unsigned int lightnum, int x, int y);
static int pAWB_GetLightAreaExt(cam_awb_handle_t *handle, AWB_LIGHT_AREA *plightarea, unsigned int lightnum, int x, int y);
static void pAWB_GetLightAreaHighPrecisionCount(cam_awb_handle_t *handle, AWB_LIGHT_AREA *plightarea, unsigned int lightnum, int x, int y, int index);
static int pAWB_GetLightAeraUser(cam_awb_handle_t *handle, int x, int y, unsigned char *nLightIdx, MS_CAM_BOOL *bExclude);
static inline int pAWB_CheckIRoff(cam_awb_handle_t *handle);
static inline int pAWB_GetStatisticsExt(cam_awb_handle_t *handle);
static inline int pAWB_GetLightWeight(cam_awb_handle_t *handle, short unsigned int lightsouce, unsigned int lv, short unsigned int *weight);
static int pAWB_GetWeight(cam_awb_handle_t *handle, short unsigned int *weight_table, unsigned int lv, short unsigned int *weight);
static inline MS_CAM_BOOL pAWB_CheckRefWhitePoint(cam_awb_handle_t *handle);
unsigned int pAWB_Ccm_Inter(unsigned int showMSG, unsigned int doInter, unsigned int xin, unsigned int xinL, unsigned int xinR, unsigned int yinL, unsigned int yinR);
static inline MS_CAM_BOOL pAWB_MultiLS_CountSmooth(cam_awb_handle_t *handle, unsigned int *LightCountSmooth);
static MS_CAM_BOOL pAWB_MultiLS_PeakCheck(cam_awb_handle_t *handle, unsigned int *LightCountSmooth, unsigned char *PeakCount, unsigned char *PeakFirstInd, unsigned char *PeakSecondInd, short unsigned int *PeakFirstCount, short unsigned int *PeakSecondCount);
static inline MS_CAM_BOOL pAWB_MultiLS_TargetRatioCalc(cam_awb_handle_t *handle, unsigned char PeakFirstInd, unsigned char PeakSecondInd, short unsigned int PeakFirstCount, short unsigned int PeakSecondCount);
static inline MS_CAM_BOOL pAWB_MultiLS_RatioSlowChange(cam_awb_handle_t *handle);
static MS_CAM_BOOL pAWB_MultiLS_CaliCcmCalc(cam_awb_handle_t *handle);
static inline MS_CAM_BOOL pAWB_MultiLS_Check(cam_awb_handle_t *handle);
static inline MS_CAM_BOOL pAWB_GetLightSource(cam_awb_handle_t *handle);
static inline MS_CAM_BOOL pAWB_GetUserLight(cam_awb_handle_t *handle);
static inline int pAWB_GetDaylightGain(cam_awb_handle_t *handle, unsigned int *rgain, unsigned int *bgain);
static inline void pAWB_GetLightGain_GrayWorld(cam_awb_handle_t *handle, unsigned int *rgain, unsigned int *bgain);
static inline void pAWB_GetLightGain_Balance(cam_awb_handle_t *handle, unsigned int *rgain, unsigned int *bgain);
static inline void pAWB_GetLightGain_Normal(cam_awb_handle_t *handle, unsigned int *rgain, unsigned int *bgain);
static inline void pAWB_MixDaylightGain(cam_awb_handle_t *handle, unsigned int default_rgain, unsigned int default_bgain, unsigned int *rgain, unsigned int *bgain);
static inline void pAWB_MixUserGain(cam_awb_handle_t *handle, unsigned int *rgain, unsigned int *bgain);
static inline void pAWB_GetUserGain(cam_awb_handle_t *handle, unsigned int *rgain, unsigned int *bgain);
static inline void pAWB_GetPreferenceGain(cam_awb_handle_t *handle, unsigned int *rgain, unsigned int *bgain);
static unsigned int pAWB_GetSlowChange(cam_awb_handle_t *handle, unsigned int curr_gain, unsigned int final_gain);
static inline short unsigned int pAWB_CalcColorTempByWeight(cam_awb_handle_t *handle);
static int pAWB_ColorTempToGain(cam_awb_handle_t *handle, short unsigned int nCT, short unsigned int *nCtRgain, short unsigned int *nCtBgain);
static inline MS_CAM_BOOL pAWB_GetPrevGain2(cam_awb_handle_t *handle, unsigned int *rgain, unsigned int *bgain);
static inline void pAWB_ShowDebugLog(cam_awb_handle_t *handle);
static inline MS_CAM_BOOL pAWB_CalcGain(cam_awb_handle_t *handle);
static MS_CAM_BOOL pAWB_isConverged(cam_awb_handle_t *handle);
static inline int pAWB_GainStrength(cam_awb_handle_t *handle);
static int pAWB_Process(cam_awb_handle_t *handle);
static inline void pAWB_ManualGain(cam_awb_handle_t *handle);
static inline void pAWB_CTManualGain(cam_awb_handle_t *handle);
static int pAWB_GetAwbAlgMode(cam_awb_handle_t *handle, short unsigned int *eAwbAlgMode);
static int pAWB_SetAwbAlgMode(cam_awb_handle_t *handle, AWB_ALG_MODE eAwbAlgMode);
static int pAWB_SetApiState(cam_awb_handle_t *handle, AWB_API_STATE state);
static int pAWB_GetApiState(cam_awb_handle_t *handle, AWB_API_STATE *state);
static inline int pAWB_SetApiMode(cam_awb_handle_t *handle, AWB_API_MODE mode);
static int pAWB_GetApiMode(cam_awb_handle_t *handle, AWB_API_MODE *mode);
static int pAWB_SetMode(cam_awb_handle_t *handle, AWB_MODE mode);
static int pAWB_SetScene(cam_awb_handle_t *handle, AWB_SCENE scene);
static int pAWB_SetFastMode(cam_awb_handle_t *handle, MS_CAM_BOOL enable);
static int pAWB_SetGain(cam_awb_handle_t *handle, AWB_GAIN awb_gain);
static int pAWB_SetCheckingIROff(cam_awb_handle_t *handle, MS_CAM_BOOL enable);
static int pAWB_GetGain(cam_awb_handle_t *handle, AWB_GAIN *awb_gain);
MS_CAM_BOOL pAWB_GetLockStatus(cam_awb_handle_t *handle);
MS_CAM_BOOL pAWB_GetLockSupport(cam_awb_handle_t *handle);
static unsigned char pAWB_IsStable(cam_awb_handle_t *handle);
static int pAWB_Enable(cam_awb_handle_t *handle);
static int pAWB_Disable(cam_awb_handle_t *handle);
static int pAWB_GetSMState(cam_awb_handle_t *handle);
static int pAWB_Pause(cam_awb_handle_t *handle);
static int pAWB_Resume(cam_awb_handle_t *handle);
static int pAWB_GetConvergeSpeed(cam_awb_handle_t *handle, unsigned char *speed);
static int pAWB_SetConvergeSpeed(cam_awb_handle_t *handle, unsigned char speed);
static int pAWB_GetConvergeThd(cam_awb_handle_t *handle, unsigned char *InThreshold, unsigned char *OutThreshold);
static int pAWB_SetConvergeThd(cam_awb_handle_t *handle, unsigned char InThreshold, unsigned char OutThreshold);
static int pAWB_GetGainStrength(cam_awb_handle_t *handle, unsigned char *RGstreh, unsigned char *BGstreh);
static int pAWB_SetGainStrength(cam_awb_handle_t *handle, unsigned char RGstreh, unsigned char BGstreh);
static int pAWB_GetCTMwb(cam_awb_handle_t *handle, AWB_CTMWB_PARAM *pCTMwb);
static int pAWB_SetCTMwb(cam_awb_handle_t *handle, AWB_CTMWB_PARAM *sCTMwb);
static int pAWB_GetAwbAttr(cam_awb_handle_t *handle, AWB_ATTR_S *pAwbAttr);
static int pAWB_SetAwbAttr(cam_awb_handle_t *handle, AWB_ATTR_S *sAwbAttr);
static int pAWB_GetAwbAdvMode(cam_awb_handle_t *handle, short unsigned int *eAwbAdvMode);
static int pAWB_SetAwbAdvMode(cam_awb_handle_t *handle, short unsigned int eAwbAdvMode);
static int pAWB_GetMwbAttr(cam_awb_handle_t *handle, MWB_ATTR_S *pMwbAttr);
static int pAWB_SetMwbAttr(cam_awb_handle_t *handle, MWB_ATTR_S *sMwbAttr);
static int pAWB_GetUserExtraArea(cam_awb_handle_t *handle, AWB_EXTRA_LT_S *pExtraAttr);
static int pAWB_SetUserExtraArea(cam_awb_handle_t *handle, AWB_EXTRA_LT_S pExtraAttr);
static int pAWB_LightAreaShift(cam_awb_handle_t *handle, AWB_LIGHT_AREA *pLightArea, int nShiftX, int nShiftY);
static int pAWB_GetCTCalibParam(cam_awb_handle_t *handle, AWB_CT_CALIB_S *pAwbCalib);
static int pAWB_SetCTCalibParam(cam_awb_handle_t *handle, AWB_CT_CALIB_S *pAwbCalib);
static int pAWB_GetCurCTCalibParam(cam_awb_handle_t *handle, AWB_CT_PARAMS_S *pAwbCalib);
static int pAWB_GetUnitCalibGain(cam_awb_handle_t *handle, short unsigned int *Rgain, short unsigned int *Bgain);
static int pAWB_VerifyUnitCalibration(cam_awb_handle_t *handle, AWB_UNIT_CALIB_ATTR_S *sCalibData);
static int pAWB_DoUnitCalibration(cam_awb_handle_t *handle, AWB_UNIT_CALIB_STATE nCalibState, AWB_UNIT_CALIB_ATTR_S *sCalibData);
static inline int pAWB_ApplyUnitCalibration(cam_awb_handle_t *handle, AWB_UNIT_CALIB_ATTR_S *sCalibData);
static int pAWB_GetCtLimit(cam_awb_handle_t *handle, AWB_CT_LIMIT_ATTR_S *sCtLimit);
static int pAWB_SetCtLimit(cam_awb_handle_t *handle, AWB_CT_LIMIT_ATTR_S sCtLimit);
static inline int pAWB_GetCtWeight(cam_awb_handle_t *handle, short unsigned int u2ColorTemp, unsigned char uLvValue, unsigned char *uWeight);
static inline int pAWB_SetCtWeight(cam_awb_handle_t *handle, short unsigned int u2ColorTemp, unsigned char uLvValue, unsigned char uWeight);
static inline int pAWB_GetLvColorTempWeight(cam_awb_handle_t *handle, short unsigned int uLvIndex, short unsigned int *pWeight);
static inline int pAWB_SetLvColorTempWeight(cam_awb_handle_t *handle, short unsigned int uLvIndex, short unsigned int *pWeight);
static inline int pAWB_GetPreferRRatio(cam_awb_handle_t *handle, short unsigned int uLvIndex, short unsigned int *pRatio);
static inline int pAWB_SetPreferRRatio(cam_awb_handle_t *handle, short unsigned int uLvIndex, short unsigned int *pRatio);
static inline int pAWB_GetPreferBRatio(cam_awb_handle_t *handle, short unsigned int uLvIndex, short unsigned int *pRatio);
static inline int pAWB_SetPreferBRatio(cam_awb_handle_t *handle, short unsigned int uLvIndex, short unsigned int *pRatio);
static int pAWB_GetWpWeight(cam_awb_handle_t *handle, short unsigned int *pWeight);
static int pAWB_SetWpWeight(cam_awb_handle_t *handle, short unsigned int *pWeight);
static int pAWB_GetWeightWin(cam_awb_handle_t *handle, unsigned int *pWeight);
static int pAWB_SetWeightWin(cam_awb_handle_t *handle, unsigned int *pWeight);
static int pAWB_GetWBIspGain(cam_awb_handle_t *handle, AWB_ISP_GAIN *IspGain);
static int pAWB_GetColorTemp(cam_awb_handle_t *handle, short unsigned int *ColorTemp);
static inline void pAWB_ShowApiParameters(cam_awb_handle_t *handle);
static inline void pAWB_SetBlockValidSize(cam_awb_handle_t *handle);
int DoAwb(AwbHandle _handle, AwbInput_t *input_param, AwbOutput_t *output_param);
static int pAWB_SetControlMode(cam_awb_handle_t *handle, short unsigned int mode);
static int pAWB_GetControlMode(cam_awb_handle_t *handle, short unsigned int *mode);
static int pAWB_GetCTStatistics(cam_awb_handle_t *handle, short unsigned int *u2Width, short unsigned int *u2Height, short unsigned int *pStatisX, short unsigned int *pStatisY);
static int pAWB_SetCalibrationData(cam_awb_handle_t *handle, unsigned int *pData, short unsigned int data_length);
static int pAWB_GetDebugInfo(cam_awb_handle_t *handle, void *pDbgInfo);
static int pAWB_SetDebugInfoByItem(cam_awb_handle_t *handle, void *pDbgBuf, unsigned int u4Item);
static int pAWB_GetDebugInfoByItem(cam_awb_handle_t *handle, void *pDbgBuf, unsigned int u4Item);
static int pAWB_GetParamFromCfg(cam_awb_handle_t *handle);
static int pAWB_SetParamToCfg(cam_awb_handle_t *handle);
static void pAWB_GetDebugLevel(cam_awb_handle_t *handle);
static void pAWB_SetDebugParam(cam_awb_handle_t *handle);
void pAWB_InitFuncPtr(cam_awb_handle_t *handle);
AwbHandle AwbInit(ISP_DBGBUF_HANDLE CfgHandle, AwbInput_t *pInput, AwbOutput_t *pOutput);
int AwbRelease(AwbHandle Handle);
static MS_U32 pAWB_GetMixWeight(cam_awb_handle_t *handle, MS_U16 weight1, MS_U16 weight2);

MS_CAM_BOOL _gAwbRunOnce = MS_TRUE;

unsigned int DivGTbl[256] = {
    0x6400, 0x6400, 0x3200, 0x2155, 0x1900, 0x1400, 0x10AB, 3657, 3200, 2844, 2560, 2327, 2133, 1969, 1829, 1707,
    1600, 1506, 1422, 1347, 1280, 1219, 1164, 1113, 1067, 1024, 985, 948, 914, 883, 853, 826, 800, 776, 753, 731, 711,
    692, 674, 656, 640, 624, 610, 595, 582, 569, 557, 545, 533, 522, 512, 502, 492, 483, 474, 465, 457, 449, 441, 434,
    427, 420, 413, 406, 400, 394, 388, 382, 376, 371, 366, 361, 356, 351, 346, 341, 337, 332, 328, 324, 320, 316, 312,
    308, 305, 301, 298, 294, 291, 288, 284, 281, 278, 275, 272, 269, 267, 264, 261, 259, 256, 253, 251, 249, 246, 244,
    242, 239, 237, 235, 233, 231, 229, 227, 225, 223, 221, 219, 217, 215, 213, 212, 210, 208, 206, 205, 203, 202, 200,
    198, 197, 195, 194, 192, 191, 190, 188, 187, 186, 184, 183, 182, 180, 179, 178, 177, 175, 174, 173, 172, 171, 170,
    168, 167, 166, 165, 164, 163, 162, 161, 160, 159, 158, 157, 156, 155, 154, 153, 152, 151, 151, 150, 149, 148, 147,
    146, 145, 145, 144, 143, 142, 141, 141, 140, 139, 138, 138, 137, 136, 135, 135, 134, 133, 133, 132, 131, 131, 130,
    129, 129, 128, 127, 127, 126, 125, 125, 124, 124, 123, 122, 122, 121, 121, 120, 120, 119, 119, 118, 117, 117, 116,
    116, 115, 115, 114, 114, 113, 113, 112, 112, 111, 111, 110, 110, 109, 109, 108, 108, 108, 107, 107, 106, 106, 105,
    105, 104, 104, 104, 103, 103, 102, 102, 102, 101, 101, 100,
};

unsigned char MapX_Tbl[128] = {
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 2, 2, 2, 2, 2, 2, 2, 2, 2,
    2, 2, 2, 2, 2, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 5, 5, 5, 5,
    5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7,
    8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8,
};

unsigned char MapY_Tbl[90] = {
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 3, 3, 3, 3, 3, 3, 3, 3,
    3, 3, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 7, 7, 7, 7, 7, 7,
    7, 7, 7, 7, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8,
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

short unsigned int AwbDynamicCTWeight[2][10] = {{10, 20, 100, 200, 100, 20, 10, 10, 10, 10}, {10, 20, 100, 200, 100, 20, 10, 10, 10, 10}};

short unsigned int AwbLvWeight[10][18] = {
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

short unsigned int AwbWpWeight[10] = {100, 100, 100, 100, 100, 100, 100, 100, 100, 100};

AWB_LIGHT_AREA AwbLightAreaTotal[10] = {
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

AWB_LIGHT_AREA AwbLightAreaHighPreTotal[19] = {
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

AWB_LIGHT_AREA AwbLightUserArea[4] = {{1, 1, 1, 1, 1, 1, 1, 1}, {1, 1, 1, 1, 1, 1, 1, 1}, {1, 1, 1, 1, 1, 1, 1, 1}, {1, 1, 1, 1, 1, 1, 1, 1}};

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

AWB_CT_CURVE AwbCtCurve[10] = {
    {0x2710, 2275, 1024, 1024, 1329},
    {0x2328, 2275, 1024, 1024, 1329},
    {0x1F40, 2275, 1024, 1024, 1329},
    {0x1964, 1530, 1024, 1024, 1864},
    {0x1388, 1277, 1024, 1024, 2242},
    {4000, 1075, 1024, 1024, 2576},
    {3000, 773, 1024, 1024, 3261},
    {2300, 700, 1024, 1024, 3300},
    {1500, 700, 1024, 1024, 3300},
    {1000, 700, 1024, 1024, 3300},
};

short unsigned int AwbDefaultGainPercent[10][18];

short unsigned int AwbPreferenceRGain[10][18] = {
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

short unsigned int AwbPreferenceBGain[10][18] = {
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

unsigned int _InterpXBase(unsigned int Xin, unsigned int XinL, unsigned int XinR, unsigned int YinL, unsigned int YinR, unsigned int Base, int BaseHalf)
{
    MS_S64 nDividend;
    MS_S64 nDivisor;
    u64 nRemainder = 0;
    MS_S64 first_out;
    MS_U32 nResult;

    nDividend = Base * (Xin - XinL);
    nDivisor = XinR - XinL;
    first_out = CamOsMathDivS64(nDividend, nDivisor, &nRemainder);
    nDividend = first_out * ((MS_S64)YinR - YinL) + (MS_S64)Base * YinL + BaseHalf;
    nResult = CamOsMathDivS64(nDividend, Base, &nRemainder);
    return nResult;
}

int pAWB_UpdateRegionWeightBase(cam_awb_handle_t *handle)
{
    u32 uVar1;
    int iVar2;
    int iVar3;
    u32 uVar4;
    u32 AwbWeightWin[9][9];

    memcpy(AwbWeightWin,handle->AwbWeightWin,0x144);
    sort(AwbWeightWin,0x51,4,Compare,NULL);
    uVar1 = 0xff;
    iVar3 = 0;
    do
    {
        iVar2 = 0;
        do
        {
            uVar4 = *(u32 *)((int)AwbWeightWin[0] + iVar2 * 4 + iVar3);
            if ((uVar4 != 0) && (uVar4 < uVar1))
            {
                uVar1 = uVar4 & 0xff;
            }
            iVar2 = iVar2 + 1;
        } while (iVar2 != 9);
        iVar3 = iVar3 + 0x24;
    } while (iVar3 != 0x144);
    handle->uRegionWeightBase = (u8)uVar1;
    return 0;
}

static int pAWB_UpdateLightAeraHighPrecision(cam_awb_handle_t *handle)
{
    int iVar1;
    u32 uVar2;
    AWB_LIGHT_AREA *pAVar3;

    uVar2 = 0;
    do
    {
        iVar1 = (int)uVar2 >> 1;
        pAVar3 = handle->pLightArea;
        if ((uVar2 & 1) == 0)
        {
            handle->pLightAreaHighPrecision[uVar2].P0_X = pAVar3[iVar1].P0_X;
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
            handle->pLightAreaHighPrecision[uVar2].P0_X = (pAVar3[iVar1 + 1].P0_X + pAVar3[iVar1].P0_X) / 2;
            handle->pLightAreaHighPrecision[uVar2].P0_Y = (handle->pLightArea[iVar1 + 1].P0_Y + handle->pLightArea[iVar1].P0_Y) / 2;
            handle->pLightAreaHighPrecision[uVar2].P1_X = (handle->pLightArea[iVar1 + 1].P1_X + handle->pLightArea[iVar1].P1_X) / 2;
            handle->pLightAreaHighPrecision[uVar2].P1_Y = (handle->pLightArea[iVar1 + 1].P1_Y + handle->pLightArea[iVar1].P1_Y) / 2;
            handle->pLightAreaHighPrecision[uVar2].P2_X = (handle->pLightArea[iVar1 + 1].P2_X + handle->pLightArea[iVar1].P2_X) / 2;
            handle->pLightAreaHighPrecision[uVar2].P2_Y = (handle->pLightArea[iVar1 + 1].P2_Y + handle->pLightArea[iVar1].P2_Y) / 2;
            handle->pLightAreaHighPrecision[uVar2].P3_X = (handle->pLightArea[iVar1 + 1].P3_X + handle->pLightArea[iVar1].P3_X) / 2;
            handle->pLightAreaHighPrecision[uVar2].P3_Y = (handle->pLightArea[iVar1 + 1].P3_Y + handle->pLightArea[iVar1].P3_Y) / 2;
        }
        uVar2 = uVar2 + 1;
    } while (uVar2 != 0x13);
    return 0;
}

static int pAWB_ApplyGain(cam_awb_handle_t *handle)
{
    MS_U16 r_gain = handle->sApplyGain.Rgain;
    MS_U16 b_gain = handle->sApplyGain.Bgain;
    MS_U16 g_gain = 0x400;
    unsigned int ratio;

    if (r_gain < 0x400 && r_gain < b_gain)
    {
        ratio = 0x100000 / (r_gain + 1);
        r_gain = 0x400;
        b_gain = (b_gain * ratio) >> 10;
        g_gain = ratio;
    }
    else if (b_gain < 0x400 && b_gain < r_gain)
    {
        ratio = 0x100000 / (b_gain + 1);
        b_gain = 0x400;
        r_gain = (r_gain * ratio) >> 10;
        g_gain = ratio;
    }

    handle->AwbOutputParameter->tGain.nBgain = (b_gain < 0x400) ? 0x400 : ((b_gain >= 0x1fff) ? 0x1fff : b_gain);
    handle->AwbOutputParameter->tGain.nGbgain = (g_gain < 0x400) ? 0x400 : ((g_gain >= 0x1fff) ? 0x1fff : g_gain);
    handle->AwbOutputParameter->tGain.nGrgain = (g_gain < 0x400) ? 0x400 : ((g_gain >= 0x1fff) ? 0x1fff : g_gain);
    handle->AwbOutputParameter->tGain.nRgain = (r_gain < 0x400) ? 0x400 : ((r_gain >= 0x1fff) ? 0x1fff : r_gain);
    handle->AwbOutputParameter->nColorTmp = handle->u2ColorTemp;
    (handle->sCurIspGain).Rgain = (u32)(handle->AwbOutputParameter->tGain).nRgain;
    (handle->sCurIspGain).Grgain = (u32)(handle->AwbOutputParameter->tGain).nGrgain;
    (handle->sCurIspGain).Gbgain = (u32)(handle->AwbOutputParameter->tGain).nGbgain;
    (handle->sCurIspGain).Bgain = (u32)(handle->AwbOutputParameter->tGain).nBgain;
    return 0;
}

static int pAWB_SetAllGain(cam_awb_handle_t *handle, MWB_GAIN sAwbGain)
{
    int iVar1;
    u32 uVar2;
    u32 uVar3;
    AwbOutput_t *pAVar4;
    u16 local_18;
    u16 local_16;
    u16 local_14;
    u16 local_12;

    local_18 = sAwbGain.u2Rgain;
    uVar3 = *(u32 *)&sAwbGain & 0xffff;
    local_16 = sAwbGain.u2Grgain;
    local_14 = sAwbGain.u2Gbgain;
    uVar2 = *(u32 *)((char *)&sAwbGain + 4) & 0xffff;
    local_12 = sAwbGain.u2Bgain;
    if ((((uVar3 < 0x2000) && (local_16 < 0x2000)) && (local_12 < 0x2000)) && (uVar2 < 0x2000))
    {
        pAVar4 = handle->AwbOutputParameter;
        (handle->sCurIspGain).Rgain = uVar3;
        (handle->sCurIspGain).Grgain = (u32)local_16;
        (handle->sCurIspGain).Gbgain = uVar2;
        (handle->sCurIspGain).Bgain = (u32)local_12;
        (pAVar4->tGain).nRgain = local_18;
        (handle->AwbOutputParameter->tGain).nGrgain = local_16;
        (handle->AwbOutputParameter->tGain).nGbgain = local_14;
        iVar1 = 0;
        (handle->AwbOutputParameter->tGain).nBgain = local_12;
    }
    else
    {
        iVar1 = -1;
    }
    return iVar1;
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

unsigned int pAWB_InitParameters(cam_awb_handle_t *handle)
{
    static const u32 au32Initebf0[] = {0x8, 0x8, 0x8, 0x8, 0x8, 0x8, 0x8, 0x8, 0x8, 0x8, 0x8, 0x8, 0x8, 0x8, 0x8, 0x8, 0x8, 0x8, 0x8, 0x8, 0x8, 0x8, 0x8, 0x8, 0x8, 0x8, 0x8, 0x8, 0x8, 0x8, 0x8, 0x8, 0x8, 0x8, 0x8, 0x8, 0x8, 0x8, 0x8, 0x8, 0x8, 0x8, 0x8, 0x8, 0x8, 0x8, 0x8, 0x8, 0x8, 0x8, 0x8, 0x8, 0x8, 0x8, 0x8, 0x8, 0x8, 0x8, 0x8, 0x8, 0x8, 0x8, 0x8, 0x8, 0x8, 0x8, 0x8, 0x8, 0x8, 0x8, 0x8, 0x8, 0x8, 0x8, 0x8, 0x8, 0x8, 0x8, 0x8, 0x8, 0x8};
    u16 uVar1;
    MS_CAM_BOOL *pMVar2;
    MS_CAM_BOOL MVar3;
    u32 uVar4;
    AWB_RBGAIN *pAVar5;

    u16 (*pauVar6) [10];
    AWB_RBGAIN *pAVar7;
    u16 *puVar9;
    AWB_LIGHT_USER *pAVar10;
    u16 *puVar11;
    cam_awb_handle_t *pcVar12;
    AWB_SetApiMode *pp_Var13;
    AWB_CT_CURVE *pAVar14;
    int iVar15;
    int iVar16;
    AWB_LIGHT_USER *pAVar17;
    u32 UnitCcm [9];
    u32 CcmForLow [9];
    u32 CcmForHigh [9];
    u32 AwbWeightWin [9] [9];
    AWB_RBGAIN *pAVar8;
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
    memcpy(AwbWeightWin,au32Initebf0,0x144);
    memcpy(handle->AwbSpecialArea,AwbSpecialArea,0x100);
    memcpy(handle->AwbLightGain,AwbLightGain,sizeof(AwbLightGain));
    memcpy(handle->AwbDynamicCTWeight,AwbDynamicCTWeight,sizeof(AwbDynamicCTWeight));
    memcpy(handle->AwbLvWeight,AwbLvWeight,0x168);
    memcpy(handle->AwbDefaultGainPercent,AwbDefaultGainPercent,0x168);
    memcpy(handle->AwbPreferenceRGain,AwbPreferenceRGain,0x168);
    memcpy(handle->AwbPreferenceBGain,AwbPreferenceBGain,0x168);
    memcpy(handle->AwbLightArea,AwbLightAreaTotal,0x140);
    memcpy(handle->AwbLightAreaHighPreTotal,AwbLightAreaHighPreTotal,0x260);
    memcpy(handle->AwbCtCurve,AwbCtCurve,100);
    memcpy(handle->AwbLightUserArea,AwbLightUserArea,0x80);
    memcpy(handle->AwbLightUserParam,AwbLightUserParam,sizeof(AwbLightUserParam));
    memcpy(handle->AwbPureColorCfg,AwbPureColorCfg,0xc0);
    handle->uLightStart = 2;
    handle->u2LumMin = 4;
    handle->uLightEnd = '\a';
    handle->u2CnvgThd = 0x28;
    handle->u2LumMax = 0xe0;
    handle->u2StatisBlkValidX = 4;
    handle->u2CountThd = 0x14;
    handle->uSpeed = 20;
    handle->u2StatisBlkValidY = 2;
    handle->eAwbAlgMode = AWB_ALG_NORMAL;
    handle->uLightNum = '\n';
    handle->eAwbState = AWB_SM_CAL;
    handle->eAwbSceneMode = AWB_SCENE_DAYLIGHT;
    handle->eAwbAdvMode = AWB_ADV_DEFAULT;
    handle->eAwbCtrlMode = AWB_CONTROL_AUTO;
    (handle->sGainConfig).uBeforeNoise = 0;
    (handle->sGainConfig).uDither = 0;
    handle->IsStable = 0;
    handle->bEnableAvgRGB = MS_FALSE;
    handle->bForceUpdate = MS_FALSE;
    handle->u4EffectTotalCount = 0x2d00;
    handle->u4FrameCntDiffThd = 0x14;
    handle->u2CaliLightNum = 0;
    handle->u2CnvgOutThd = 0x40;
    handle->pLightArea = handle->AwbLightArea;
    handle->pLightAreaHighPrecision = handle->AwbLightAreaHighPreTotal;
    handle->pSpecialArea = handle->AwbSpecialArea;
    handle->pPresetGain = handle->AwbLightGain;
    handle->pCtCurve = handle->AwbCtCurve;
    __memzero(handle->u4ChkWpWeight,0x28);
    puVar11 = handle->AwbPreferenceBGain[9] + 0x11;
    do
    {
        puVar11 = puVar11 + 1;
        *puVar11 = 100;
    } while (puVar11 != handle->AwbWpWeight + 9);
    handle->uDoFastAWBThr = 30;
    handle->u2IROffYmin = 10;
    handle->u2IROffStableThd = 10;
    handle->u2SubSampleX = 2;
    handle->u2LtCoordXMax = 800;
    handle->u2LtCoordYMax = 800;
    handle->u2StatisW = 0x80;
    handle->u2StatisH = 0x5a;
    handle->bDoInitFrameCnt = MS_TRUE;
    handle->u2IROffRatio = 0x500;
    handle->IsIROff = MS_TRUE;
    handle->bCheckIROff = MS_FALSE;
    handle->u4IROffCount = 0;
    handle->u4IROffTotalCount = 0;
    handle->u2IROffCountThd = 0x50;
    handle->u2IROffStableCnt = 0;
    handle->u2SubSampleY = 1;
    handle->bEnableUserArea = MS_FALSE;
    pcVar12 = handle;
    do
    {
        pcVar12->sUserArea[0].u2WhiteRgain = 0x400;
        pp_Var13 = &pcVar12->pAWB_SetApiMode;
        pcVar12->sUserArea[0].u2WhiteBgain = 0x400;
        pcVar12->sUserArea[0].u2LvValue = 0;
        pcVar12->sUserArea[0].uAreaSize = 1;
        pcVar12->sUserArea[0].bExclude = MS_TRUE;
        pcVar12 = (cam_awb_handle_t *)pp_Var13;
    } while (pp_Var13 != (AWB_SetApiMode *)&handle->pAWB_WaitAWBStable);
    (handle->sCTMwbAttr).strParam.u4CT = 5000;
    (handle->sMwbAttr).u2Rgain = 0x400;
    (handle->sMwbAttr).u2Grgain = 0x400;
    (handle->sMwbAttr).u2Gbgain = 0x400;
    (handle->sMwbAttr).u2Bgain = 0x400;
    handle->eAwbApiState = AWB_API_STATE_NORMAL;
    handle->eAwbApiMode = AWB_API_MODE_AUTO;
    uVar1 = handle->AwbCtCurve[4].Rgain;
    (handle->sCTMwbAttr).strInfo.u2Grgain = 0x400;
    (handle->sCTMwbAttr).strInfo.u2Gbgain = 0x400;
    (handle->sCTMwbAttr).strInfo.u2Rgain = uVar1;
    uVar1 = handle->AwbCtCurve[4].Bgain;
    (handle->sCtLimitAttr).u2MaxRgain = 0x1fff;
    (handle->sCtLimitAttr).u2MaxBgain = 0x1fff;
    (handle->sCTMwbAttr).strInfo.u2Bgain = uVar1;
    handle->u2ColorTempUnit = 100;
    handle->uRGStrength = 0x80;
    handle->uBGStrength = 0x80;
    handle->u2AreaXMin = 0;
    (handle->sCtLimitAttr).u2MinRgain = 0x100;
    (handle->sCtLimitAttr).u2MinBgain = 0x100;
    handle->u2AreaYMin = 0;
    handle->u2AreaXMax = 800;
    handle->u2AreaYMax = 800;
    handle->uAreaScale = 0;
    handle->u2AreaSizeMax = 0x20;
    handle->uAreaScaleMax = 16;
    __memzero(&handle->sExtraAttr,0x34);
    (*handle->pAWB_GetParamFromCfg)(handle);
    pAVar14 = handle->pCtCurve;
    handle->u2ColorTemp = pAVar14[4].ColorTemp;
    (handle->sCalibGlobalAttr).u2RefColorTemp = pAVar14[3].ColorTemp;
    (handle->sCalibGlobalAttr).Rgain = pAVar14[3].Rgain;
    (handle->sCalibGlobalAttr).Bgain = pAVar14[3].Bgain;
    (*handle->pAWB_GetCTCalibParam)(handle,&handle->sCtCalibAttr);
    pAWB_InitGain(handle);
    handle->u4ProcessFrameCount = 0;
    handle->u4IntervalFrameCount = 1;
    handle->uGainStableCount = 0;
    handle->uRefWPStableCount = 0;
    (handle->sMultiLSAttr).bEnable = MS_FALSE;
    (handle->sMultiLSAttr).uSensitive = 5;
    (handle->sMultiLSAttr).uCaliStrength = 'd';
    (handle->sMultiLSAttr).bMultiLSDetected = MS_FALSE;
    (handle->sMultiLSAttr).bApiCcmUpdate = MS_FALSE;
    (handle->sMultiLSAttr).Rratio_Target = 0;
    (handle->sMultiLSAttr).Bratio_Target = 0;
    (handle->sMultiLSAttr).Rratio_Current = 0;
    (handle->sMultiLSAttr).Bratio_Current = 0;
    (handle->sMultiLSAttr).Rratio_Previous = 0;
    (handle->sMultiLSAttr).Bratio_Previous = 0;
    iVar15 = 0;
    pcVar12 = handle;
    do
    {
        uVar4 = UnitCcm[iVar15];
        (pcVar12->sMultiLSAttr).u2CcmForHigh[0] = (u16)CcmForHigh[iVar15];
        iVar16 = iVar15 + 1;
        (pcVar12->sMultiLSAttr).u2CcmForLow[0] = (u16)CcmForLow[iVar15];
        handle->AwbOutputParameter->nMultiLS_CaliCCM[iVar15] = (u16)uVar4;
        iVar15 = iVar16;
        pcVar12 = (cam_awb_handle_t *)((int)&pcVar12->pAWB_TESTPIN + 2);
    } while (iVar16 != 9);
    handle->AwbOutputParameter->nMultiLS_CaliCCMUpdate = MS_FALSE;
    handle->AwbInputParameter->nColorToGrayFlag = 0;
    handle->AwbInputParameter->nGrayToColorFlag = 0;
    memcpy(handle->AwbWeightWin,AwbWeightWin,0x144);
    pAWB_UpdateRegionWeightBase(handle);
    return 0;
}

static int pAWB_GetAreaOffset(cam_awb_handle_t *handle, int PArea, int PDefault, int PCali, int Ratio)
{
    int iVar1;

    if (PDefault < PArea)
    {
        iVar1 = ((int)((PArea - PDefault) * Ratio) / (int)(100));
        return iVar1 + PCali;
    }
    iVar1 = ((int)((PDefault - PArea) * Ratio) / (int)(100));
    return PCali - iVar1;
}

static int pAWB_CaliLightArea(cam_awb_handle_t *handle, AWB_LIGHT_AREA *pCaliLightArea, int DefaultRG_H, int DefaultBG_H, int CaliRG_H, int CaliBG_H, int X_Ratio, int Y_Ratio)
{
    int iVar1;

    iVar1 = pAWB_GetAreaOffset(handle,pCaliLightArea->P0_X,DefaultRG_H,CaliRG_H,X_Ratio);
    pCaliLightArea->P0_X = iVar1;
    if (1 < iVar1)
    {
        iVar1 = pAWB_GetAreaOffset(handle,pCaliLightArea->P0_Y,DefaultBG_H,CaliBG_H,Y_Ratio);
        pCaliLightArea->P0_Y = iVar1;
        if (1 < iVar1)
        {
            iVar1 = pAWB_GetAreaOffset(handle,pCaliLightArea->P1_X,DefaultRG_H,CaliRG_H,X_Ratio);
            pCaliLightArea->P1_X = iVar1;
            if (1 < iVar1)
            {
                iVar1 = pAWB_GetAreaOffset(handle,pCaliLightArea->P1_Y,DefaultBG_H,CaliBG_H,Y_Ratio);
                pCaliLightArea->P1_Y = iVar1;
                if (1 < iVar1)
                {
                    iVar1 = pAWB_GetAreaOffset(handle,pCaliLightArea->P2_X,DefaultRG_H,CaliRG_H,X_Ratio);
                    pCaliLightArea->P2_X = iVar1;
                    if (1 < iVar1)
                    {
                        iVar1 = pAWB_GetAreaOffset(handle,pCaliLightArea->P2_Y,DefaultBG_H,CaliBG_H,Y_Ratio);
                        pCaliLightArea->P2_Y = iVar1;
                        if (1 < iVar1)
                        {
                            iVar1 = pAWB_GetAreaOffset(handle,pCaliLightArea->P3_X,DefaultRG_H,CaliRG_H,X_Ratio);
                            pCaliLightArea->P3_X = iVar1;
                            if (1 < iVar1)
                            {
                                iVar1 = pAWB_GetAreaOffset(handle,pCaliLightArea->P3_Y,DefaultBG_H,CaliBG_H,Y_Ratio) ;
                                pCaliLightArea->P3_Y = iVar1;
                                if (iVar1 < 2)
                                {
                                    return -1;
                                }
                                return 0;
                            }
                        }
                    }
                }
            }
        }
    }
    return -1;
}

// not found []

static int pAWB_InitCaliParam(cam_awb_handle_t *handle, MS_CAM_BOOL bLock)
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
    MS_U16 MVar9;
    AWB_CT_CURVE *pAVar10;
    MS_U16 MVar11;
    size_t __n;
    AWB_RBGAIN *pAVar13;
    AWB_RBGAIN *pAVar14;
    AWB_LIGHT_AREA *pAVar15;
    MS_U16 MVar16;
    u32 uVar17;
    MS_U16 MVar18;
    MS_U16 MVar19;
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
                pAVar15++;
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
                    pAVar15++;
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

static int pAWB_CalcSumGain(cam_awb_handle_t *handle)
{
    u8 bVar1;
    u8 bVar2;
    u8 bVar3;
    u16 uVar4;
    u16 uVar5;
    ISP_AWB_AVGS *pIVar6;
    u8 *puVar7;
    u32 uVar8;
    u32 uVar9;
    int iVar10;
    u32 uVar11;
    int iVar12;
    u32 uVar13;
    int iVar14;
    bool bVar15;
    u64 uVar16;
    u64 uVar17;
    u64 local_38;
    u32 local_34;
    u64 local_30;
    u32 local_2c;

    uVar4 = handle->u2LumMax;
    iVar10 = 0;
    uVar11 = 0;
    pIVar6 = handle->AwbInputParameter->pAwbStatis->Avgs;
    iVar12 = 0;
    uVar13 = 0;
    iVar14 = 0;
    puVar7 = &pIVar6[0x2d00].uAvgR;
    uVar8 = 0;
    local_38 = 0;
    local_34 = 0;
    local_30 = 0;
    local_2c = 0;
    do
    {
        bVar3 = ((ISP_AWB_AVGS *)&pIVar6->uAvgR)->uAvgR;
        if ((bVar3 < uVar4) && (uVar5 = handle->u2LumMin, uVar5 < bVar3))
        {
            bVar1 = pIVar6->uAvgG;
            if ((bVar1 < uVar4) && (uVar5 < bVar1))
            {
                bVar2 = pIVar6->uAvgB;
                if ((bVar2 < uVar4) && (uVar5 < bVar2))
                {
                    bVar15 = ((u32)(uVar13) + (u32)((u32)bVar3) < (u32)(uVar13));
                    uVar13 += bVar3;
                    iVar14 += (u32)bVar15;
                    bVar15 = ((u32)(uVar11) + (u32)((u32)bVar1) < (u32)(uVar11));
                    uVar11 += bVar1;
                    iVar12 += (u32)bVar15;
                    bVar15 = ((u32)(uVar8) + (u32)((u32)bVar2) < (u32)(uVar8));
                    uVar8 += bVar2;
                    iVar10 += (u32)bVar15;
                }
            }
        }
        pIVar6++;
    } while (pIVar6 != (ISP_AWB_AVGS *)puVar7);
    if (uVar13 == 0 && iVar14 == 0)
    {
        uVar13 = 1;
        iVar14 = 0;
    }
    if (uVar8 == 0 && iVar10 == 0)
    {
        uVar8 = 1;
        iVar10 = 0;
    }
    if (uVar11 == 0 && iVar12 == 0)
    {
        iVar12 = 0;
        uVar11 = 1;
    }
    uVar9 = iVar12 << 10 | uVar11 >> 0x16;
    uVar16 = CamOsMathDivU64((((u64)(u32)(uVar9) << 32) | (u32)(uVar11 << 10)),(((u64)(u32)(iVar14) << 32) | (u32)(uVar13)),&local_38);
    uVar17 = CamOsMathDivU64((((u64)(u32)(uVar9) << 32) | (u32)(uVar11 << 10)),(((u64)(u32)(iVar10) << 32) | (u32)(uVar8)),&local_30);
    (handle->sCurGain).Rgain = (u16)uVar16;
    (handle->sApplyGain).Rgain = (u16)uVar16;
    (handle->sCurGain).Bgain = (u16)uVar17;
    (handle->sApplyGain).Bgain = (u16)uVar17;
    pAWB_ApplyGain(handle);
    return 0;
}

static inline int pAWB_GetLightAera(cam_awb_handle_t *handle, AWB_LIGHT_AREA *plightarea, unsigned int lightnum, int x, int y)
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

static int pAWB_GetLightAreaExt(cam_awb_handle_t *handle, AWB_LIGHT_AREA *plightarea, unsigned int lightnum, int x, int y)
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

static void pAWB_GetLightAreaHighPrecisionCount(cam_awb_handle_t *handle, AWB_LIGHT_AREA *plightarea, unsigned int lightnum, int x, int y, int index)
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

static int pAWB_GetLightAeraUser(cam_awb_handle_t *handle, int x, int y, unsigned char *nLightIdx, MS_CAM_BOOL *bExclude)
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

static inline int pAWB_CheckIRoff(cam_awb_handle_t *handle)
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

static inline int pAWB_GetStatisticsExt(cam_awb_handle_t *handle)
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
                }
                index += handle->u2SubSampleX;
            }
            index += offset_y;
        }
    }
    return 0;
}

static int pAWB_GetWeight(cam_awb_handle_t *handle, short unsigned int *weight_table, unsigned int lv, short unsigned int *weight)
{
    int iVar1;
    u16 uVar2;
    u16 *puVar3;
    u32 uVar4;
    u32 uVar5;
    u32 uVar6;
    u32 uVar7;

    puVar3 = weight_table + -1;
    uVar5 = lv / 10;
    uVar6 = 0;
    do
    {
        puVar3 = puVar3 + 1;
        if (uVar6 < *puVar3)
        {
            uVar6 = (u32)*puVar3;
        }
    } while (puVar3 != weight_table + 0x11);
    if (uVar5 < 0x11)
    {
        uVar4 = lv % 10;
        if (uVar4 != 0)
        {
            uVar7 = (u32)weight_table[uVar5];
            uVar2 = weight_table[uVar5 + 1];
            iVar1 = ((int)(uVar4 * (uVar2 - uVar7)) / (int)(10));
            iVar1 = iVar1 + uVar7;
            if (iVar1 < 0)
            {
                *weight = 0;
            }
            else
            {
                if (iVar1 <= (int)uVar6)
                {
                    *weight = (u16)iVar1;
                    return 0;
                }
                *weight = (u16)uVar6;
            }
            CamOsPrintf("[%s] - pointnum = %03u, weight1 = %03u, weight2 = %03u, final weight= %03u\n", __FUNCTION__,uVar4,uVar7,(u32)uVar2,iVar1);
            return 0;
        }
        uVar2 = weight_table[uVar5];
    }
    else
    {
        uVar2 = weight_table[0x11];
    }
    *weight = uVar2;
    return 0;
}

unsigned int pAWB_Ccm_Inter(unsigned int showMSG, unsigned int doInter, unsigned int xin, unsigned int xinL, unsigned int xinR, unsigned int yinL, unsigned int yinR)
{
    u32 uVar1;
    u32 YinL;

    uVar1 = yinR;
    if (0x1000 < yinR)
    {
        uVar1 = yinR - 0x2000;
    }
    YinL = yinL;
    if (0x1000 < yinL)
    {
        YinL = yinL - 0x2000;
    }
    if ((((doInter == 1) && (yinL != yinR)) && (xin <= xinR)) && (yinR = yinL, xinL <= xin))
    {
        uVar1 = _InterpXBase(xin,xinL,xinR,YinL,uVar1,0x400,0x200);
        return uVar1;
    }
    return yinR;
}

static MS_CAM_BOOL pAWB_MultiLS_PeakCheck(cam_awb_handle_t *handle, unsigned int *LightCountSmooth, unsigned char *PeakCount, unsigned char *PeakFirstInd, unsigned char *PeakSecondInd, short unsigned int *PeakFirstCount, short unsigned int *PeakSecondCount)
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
    u32 uVar3;
    AwbOutput_t *pAVar4;
    u32 xin;
    u32 uVar5;
    int iVar6;
    int iVar7;
    u16 *puVar8;
    u32 UnitCCM[9];

    cVar1 = (handle->sMultiLSAttr).Bratio_Previous;
    UnitCCM[0] = 0x400;
    UnitCCM[1] = 0;
    UnitCCM[2] = 0;
    UnitCCM[3] = 0;
    UnitCCM[4] = 0x400;
    UnitCCM[5] = 0;
    UnitCCM[6] = 0;
    UnitCCM[7] = 0;
    uVar5 = (u32)(handle->sMultiLSAttr).Rratio_Current;
    UnitCCM[8] = 0x400;
    xin = (u32)(handle->sMultiLSAttr).Bratio_Current;
    cVar2 = (handle->sMultiLSAttr).Rratio_Previous;
    handle->AwbOutputParameter->nMultiLS_CaliCCMUpdate = MS_FALSE;
    if (((handle->sMultiLSAttr).bApiCcmUpdate == MS_TRUE) || (uVar5 != (int)cVar2))
    {
        if ((int)uVar5 < 1)
        {
            if (uVar5 == 0)
            {
                handle->AwbOutputParameter->nMultiLS_CaliCCM[0] = 0x400;
                handle->AwbOutputParameter->nMultiLS_CaliCCM[1] = 0;
                handle->AwbOutputParameter->nMultiLS_CaliCCM[2] = 0;
            }
            else
            {
                puVar8 = (u16 *)&(handle->sMultiLSAttr).uSensitive;
                iVar6 = 0;
                do
                {
                    pAVar4 = handle->AwbOutputParameter;
                    puVar8 = puVar8 + 1;
                    uVar3 = pAWB_Ccm_Inter(0,1,-uVar5,0,100,UnitCCM[iVar6],(u32)*puVar8);
                    iVar7 = iVar6 + 1;
                    pAVar4->nMultiLS_CaliCCM[iVar6] = (u16)uVar3;
                    iVar6 = iVar7;
                } while (iVar7 != 3);
            }
        }
        else
        {
            puVar8 = (handle->sMultiLSAttr).u2CcmForLow + 8;
            iVar6 = 0;
            do
            {
                pAVar4 = handle->AwbOutputParameter;
                puVar8 = puVar8 + 1;
                uVar3 = pAWB_Ccm_Inter(0,1,uVar5,0,100,UnitCCM[iVar6],(u32)*puVar8);
                iVar7 = iVar6 + 1;
                pAVar4->nMultiLS_CaliCCM[iVar6] = (u16)uVar3;
                iVar6 = iVar7;
            } while (iVar7 != 3);
        }
        handle->AwbOutputParameter->nMultiLS_CaliCCMUpdate = MS_TRUE;
    }
    if (((handle->sMultiLSAttr).bApiCcmUpdate == MS_TRUE) || (xin != (int)cVar1))
    {
        if ((int)xin < 1)
        {
            if (xin == 0)
            {
                handle->AwbOutputParameter->nMultiLS_CaliCCM[6] = (u16)UnitCCM[6];
                handle->AwbOutputParameter->nMultiLS_CaliCCM[7] = (u16)UnitCCM[7];
                handle->AwbOutputParameter->nMultiLS_CaliCCM[8] = (u16)UnitCCM[8];
            }
            else
            {
                puVar8 = (handle->sMultiLSAttr).u2CcmForLow + 5;
                iVar6 = 6;
                do
                {
                    pAVar4 = handle->AwbOutputParameter;
                    puVar8 = puVar8 + 1;
                    uVar5 = pAWB_Ccm_Inter(0,1,-xin,0,100,UnitCCM[iVar6],(u32)*puVar8);
                    iVar7 = iVar6 + 1;
                    pAVar4->nMultiLS_CaliCCM[iVar6] = (u16)uVar5;
                    iVar6 = iVar7;
                } while (iVar7 != 9);
            }
        }
        else
        {
            puVar8 = (handle->sMultiLSAttr).u2CcmForHigh + 5;
            iVar6 = 6;
            do
            {
                pAVar4 = handle->AwbOutputParameter;
                puVar8 = puVar8 + 1;
                uVar5 = pAWB_Ccm_Inter(0,1,xin,0,100,UnitCCM[iVar6],(u32)*puVar8);
                iVar7 = iVar6 + 1;
                pAVar4->nMultiLS_CaliCCM[iVar6] = (u16)uVar5;
                iVar6 = iVar7;
            } while (iVar7 != 9);
        }
        handle->AwbOutputParameter->nMultiLS_CaliCCMUpdate = MS_TRUE;
    }
    (handle->sMultiLSAttr).bApiCcmUpdate = MS_FALSE;
    return MS_FALSE;
}

static unsigned int pAWB_GetSlowChange(cam_awb_handle_t *handle, unsigned int curr_gain, unsigned int final_gain)
{
    u32 uVar1;
    u32 uVar2;

    uVar1 = (u32)handle->uSpeed;
    uVar2 = final_gain;
    if (((uVar1 < 100) && (uVar2 = (curr_gain * (100 - uVar1) + uVar1 * final_gain) / 100, final_gain != curr_gain)) && (uVar2 == curr_gain))
    {
        if (uVar2 < final_gain)
        {
            uVar2 = uVar2 + 1;
        }
        else
        {
            uVar2 = uVar2 - 1;
        }
        return uVar2;
    }
    return uVar2;
}

static int pAWB_ColorTempToGain(cam_awb_handle_t *handle, short unsigned int nCT, short unsigned int *nCtRgain, short unsigned int *nCtBgain)
{
    u16 uVar1;
    int iVar2;
    u32 uVar3;
    int iVar4;
    u16 uVar5;
    AWB_CT_CURVE *pAVar6;
    int iVar7;
    int b;

    iVar4 = 0;
    do
    {
        if ((int)(u32)handle->uLightNum <= iVar4)
        {
LAB_00083de4:
            uVar3 = 1;
            iVar4 = -1;
            uVar5 = 1;
LAB_00083e34:
            *nCtRgain = uVar5;
            *nCtBgain = (u16)uVar3;
            return iVar4;
        }
        pAVar6 = handle->pCtCurve;
        uVar3 = (u32)pAVar6[iVar4].ColorTemp;
        if (uVar3 <= nCT)
        {
            if (iVar4 == 0)
            {
                uVar5 = pAVar6->Rgain;
                uVar3 = (u32)pAVar6->Bgain;
                iVar4 = 0;
                goto LAB_00083e34;
            }
            b = pAVar6[iVar4 + -1].ColorTemp - uVar3;
            if (0 < b)
            {
                uVar5 = pAVar6[iVar4].Rgain;
                iVar7 = nCT - uVar3;
                iVar2 = ((int)(iVar7 * ((u32)pAVar6[iVar4 + -1].Rgain - (u32)uVar5)) / (int)(b));
                uVar1 = pAVar6[iVar4].Bgain;
                iVar2 = (u32)uVar5 + iVar2;
                if (iVar2 < 1)
                {
                    iVar2 = 1;
                }
                uVar5 = (u16)iVar2;
                iVar4 = ((int)(iVar7 * ((u32)pAVar6[iVar4 + -1].Bgain - (u32)uVar1)) / (int)(b));
                uVar3 = (u32)uVar1 + iVar4;
                iVar4 = 0;
                if ((int)uVar3 < 1)
                {
                    uVar3 = 1;
                }
                goto LAB_00083e34;
            }
            goto LAB_00083de4;
        }
        iVar4 = iVar4 + 1;
    } while( true );
}

static MS_CAM_BOOL pAWB_isConverged(cam_awb_handle_t *handle)
{
    u16 uVar1;
    u32 uVar2;
    u8 uVar3;
    u32 uVar4;
    u32 uVar5;
    MS_CAM_BOOL MVar6;
    u32 uVar7;
    u32 uVar8;

    uVar4 = (u32)(handle->sCurGain).Rgain;
    uVar5 = (u32)(handle->sCurGain).Bgain;
    if (handle->IsStable == 1)
    {
        uVar1 = handle->u2CnvgOutThd;
    }
    else
    {
        uVar1 = handle->u2CnvgThd;
    }
    uVar8 = (u32)uVar1;
    uVar7 = uVar4 + uVar8;
    uVar4 = uVar4 - uVar8;
    uVar2 = uVar5 + uVar8;
    uVar5 = uVar5 - uVar8;
    uVar8 = (u32)handle->asLightGain[9].Rgain;
    if (0x1ffe < uVar7)
    {
        uVar7 = 0x1fff;
    }
    if ((int)uVar4 < 0x100)
    {
        uVar4 = 0x100;
    }
    if (0x1ffe < uVar2)
    {
        uVar2 = 0x1fff;
    }
    if ((int)uVar5 < 0x100)
    {
        uVar5 = 0x100;
    }
    if ((((uVar7 < uVar8) || (uVar8 < uVar4)) || (uVar4 = (u32)handle->asLightGain[9].Bgain, uVar2 < uVar4)) || (uVar4 < uVar5))
    {
        MVar6 = MS_FALSE;
        handle->IsStable = 0;
        uVar3 = handle->UnStableCount + 1;
    }
    else
    {
        MVar6 = MS_TRUE;
        uVar3 = 0;
        handle->IsStable = 1;
    }
    handle->UnStableCount = uVar3;
    return MVar6;
}

static int pAWB_Process(cam_awb_handle_t *handle)
{
    u16 uVar1;
    u8 bVar2;
    u8 bVar3;
    s64 lVar4;
    bool bVar5;
    s8 cVar6;
    u16 uVar7;
    u32 uVar8;
    MS_CAM_BOOL MVar9;
    u8 bVar10;
    u32 uVar11;
    u32 uVar12;
    s8 cVar13;
    int iVar14;
    AWB_isConverged p_Var15;
    s8 cVar16;
    u32 uVar17;
    u16 *puVar18;
    cam_awb_handle_t *pcVar20;
    AWB_ADV_MODE AVar21;
    AWB_CT_CURVE *pAVar22;
    AWB_LIGHT_AREA *pAVar23;
    s8 cVar24;
    u32 uVar25;
    int iVar26;
    u32 uVar27;
    int iVar28;

    u16 (*pauVar29) [10];
    u32 uVar30;
    u32 uVar31;
    AWB_CT_CURVE *pAVar32;
    u32 uVar33;
    cam_awb_handle_t *pcVar34;
    u32 uVar35;
    int iVar36;
    u64 uVar37;
    u64 uVar38;
    u64 uVar39;
    u64 uVar40;
    u8 local_7f;
    u8 PeakFirstInd;
    u8 PeakSecondInd;
    u16 PeakFirstCount;
    u16 PeakSecondCount;
    u32 LightCountSmooth [19];
    (*handle->pAWB_SetDebugParam)(handle);
    if (handle->eAwbAlgMode == AWB_ALG_FOCUS)
    {
        uVar31 = (u32)handle->uLightNum;
        uVar25 = (u32)handle->uLightEnd;
        uVar27 = (u32)handle->uLightStart;
        uVar8 = uVar31;
        for (uVar17 = uVar27; uVar17 <= uVar25; uVar17 = uVar17 + 1 & 0xff)
        {
            uVar11 = handle->sLightCount[uVar17].u4Count;
            if (uVar11 < handle->u2CountThd)
            {
                handle->u4ChkWpWeight[uVar17] = 0;
                uVar30 = uVar8;
            }
            else
            {
                uVar11 = uVar11 * handle->AwbWpWeight[uVar17];
                handle->u4ChkWpWeight[uVar17] = uVar11;
                uVar30 = uVar17;
                if ((uVar8 < uVar31) && (uVar30 = uVar8, handle->u4ChkWpWeight[uVar8] < uVar11))
                {
                    uVar30 = uVar17;
                }
            }
            uVar8 = uVar30;
        }
        if ((uVar8 != uVar31) && (uVar17 = (u32)handle->uRefWPInd, uVar17 != uVar8))
        {
            if (uVar8 < 3)
            {
                uVar11 = 800;
            }
            else
            {
                iVar14 = uVar8 - uVar17;
                if (iVar14 < 0)
                {
                    iVar14 = -iVar14;
                }
                if (iVar14 == 1)
                {
                    uVar11 = 100;
                }
                else
                {
                    uVar11 = 800;
                }
            }
            uVar17 = ((u32)(handle->u4ChkWpWeight[uVar8] * 100) / (u32)(handle->u4ChkWpWeight[uVar17] + 1));
            if (uVar11 < uVar17)
            {
                handle->uRefWPStableCount++;
            }
            if ((10 < handle->uRefWPStableCount) && (uVar11 < uVar17))
            {
                handle->uRefWPInd = (u8)uVar8;
                for (bVar10 = 0; uVar17 = (u32)bVar10, (int)uVar17 <= (int)(uVar31 - 1); bVar10 = bVar10 + 1)
                {
                    if ((uVar17 < uVar27) || (uVar25 < uVar17))
                    {
                        puVar18 = handle->AwbDynamicCTWeight[0] + uVar17 + 8;
LAB_000860c4:
                        puVar18[2] = 10;
                    }
                    else if (uVar17 == uVar8)
                    {
                        handle->AwbDynamicCTWeight[1][uVar8] = 200;
                    }
                    else
                    {
                        iVar14 = uVar17 - uVar8;
                        if (iVar14 < 0)
                        {
                            iVar14 = -iVar14;
                        }
                        puVar18 = handle->AwbDynamicCTWeight[0] + uVar17 + 8;
                        if (iVar14 == 1)
                        {
                            puVar18[2] = 100;
                        }
                        else
                        {
                            if (iVar14 != 2) goto LAB_000860c4;
                            puVar18[2] = 0x14;
                        }
                    }
                }
                handle->uRefWPStableCount = 0;
            }
        }
        memset(LightCountSmooth,0,0x4c);
        local_7f = 0;
        PeakFirstCount = 0;
        PeakSecondCount = 0;
        PeakFirstInd = 19;
        PeakSecondInd = 19;
        if ((handle->sMultiLSAttr).bEnable == MS_TRUE)
        {
            for (uVar17 = (uVar27 & 0x7f) << 1; uVar17 <= uVar25 * 2; uVar17 = uVar17 + 1 & 0xff)
            {
                iVar14 = (int)(short)uVar17;
                if (uVar17 == uVar27 * 2)
                {
                    uVar8 = handle->sLightCountHighPre[uVar27 * 2].u4Count;
                    uVar31 = handle->sLightCountHighPre[uVar17 + 1].u4Count;
LAB_0008615a:
                    LightCountSmooth[iVar14] = ((uVar8 * 9 + uVar31) * 2) / 0x14;
                }
                else
                {
                    if (uVar17 == uVar25 * 2)
                    {
                        uVar8 = handle->sLightCountHighPre[uVar25 * 2].u4Count;
                        uVar31 = handle->sLightCount[uVar17 + 9].u4Count;
                        goto LAB_0008615a;
                    }
                    LightCountSmooth[iVar14] = (handle->sLightCountHighPre[uVar17].u4Count * 0x12 + handle->sLightCountHighPre[uVar17 + 1].u4Count + handle->sLightCount[uVar17 + 9].u4Count) / 0x14;
                }
            }
            pAWB_MultiLS_PeakCheck (handle,LightCountSmooth,&local_7f,&PeakFirstInd,&PeakSecondInd,&PeakFirstCount, &PeakSecondCount);
            if (local_7f < 2) goto LAB_000863b6;
            uVar17 = ((u32)((u32)PeakFirstCount) / (u32)((u32)PeakSecondCount));
            if ((u32)(handle->sMultiLSAttr).uSensitive < (uVar17 & 0xffff))
            {
                cVar6 = 0;
                (handle->sMultiLSAttr).bMultiLSDetected = MS_FALSE;
                cVar24 = 0;
            }
            else
            {
                bVar10 = handle->uLightStart;
                bVar2 = handle->uLightEnd;
                uVar17 = (u32)handle->uRefWPInd;
                pAVar22 = handle->pCtCurve;
                (handle->sMultiLSAttr).bMultiLSDetected = MS_TRUE;
                bVar3 = (handle->sMultiLSAttr).uFisrtLSInd;
                uVar25 = (u32)bVar3;
                uVar27 = (uVar17 << 1 & 0xff) - uVar25;
                iVar14 = (u32)pAVar22[bVar10].Rgain - (u32)pAVar22[bVar2].Rgain;
                iVar26 = (u32)pAVar22[bVar10].Bgain - (u32)pAVar22[bVar2].Bgain;
                bVar10 = (handle->sMultiLSAttr).uSecondLSInd;
                uVar8 = (u32)bVar10;
                if (iVar14 < 0)
                {
                    iVar14 = -iVar14;
                }
                iVar36 = (int)(s8)uVar27;
                if (iVar26 < 0)
                {
                    iVar26 = -iVar26;
                }
                iVar28 = (int)(s8)((s8)(uVar17 << 1) - bVar10);
                if (iVar36 < 0)
                {
                    if (iVar28 < 0)
                    {
                        pAVar32 = pAVar22 + (bVar3 >> 1);
                        pAVar22 += (bVar10 >> 1);
                        uVar8 = (u32)pAVar32->Rgain - (u32)pAVar22->Rgain;
                        uVar17 = (int)uVar8 >> 0x1f;
                        iVar36 = uVar17 - (uVar8 ^ uVar17);
LAB_00086308:
                        iVar36 = ((int)(iVar36 * 100) / (int)(iVar14));
                        uVar8 = (u32)pAVar32->Bgain - (u32)pAVar22->Bgain;
                        uVar17 = (int)uVar8 >> 0x1f;
                        iVar14 = uVar17 - (uVar8 ^ uVar17);
                        goto LAB_000862c0;
                    }
LAB_000862ce:
                    if (iVar36 < 0)
                    {
                        iVar36 = -iVar36;
                    }
                    if (iVar28 < 0)
                    {
                        iVar28 = -iVar28;
                    }
                    if (iVar36 < iVar28)
                    {
                        if (uVar25 < uVar8)
                        {
LAB_000862f8:
                            pAVar32 = pAVar22 + uVar17;
                            pAVar22 += (bVar10 >> 1);
                            uVar8 = (u32)pAVar32->Rgain - (u32)pAVar22->Rgain;
                            uVar17 = (int)uVar8 >> 0x1f;
                            iVar36 = uVar17 - (uVar8 ^ uVar17);
                            goto LAB_00086308;
                        }
                        if (uVar8 < uVar25)
                        {
LAB_00086372:
                            pAVar32 = pAVar22 + uVar17;
                            pAVar22 += (bVar10 >> 1);
                            uVar8 = (u32)pAVar32->Rgain - (u32)pAVar22->Rgain;
                            uVar17 = (int)uVar8 >> 0x1f;
                            iVar36 = (uVar8 ^ uVar17) - uVar17;
                            goto LAB_000862a2;
                        }
                    }
                    else if (iVar28 < iVar36)
                    {
                        bVar10 = bVar3;
                        if (uVar8 < uVar25) goto LAB_000862f8;
                        if (uVar25 < uVar8) goto LAB_00086372;
                    }
                    iVar14 = 0;
                    iVar36 = 0;
                }
                else
                {
                    if (((uVar27 & 0xff) == 0) || (iVar28 < 1)) goto LAB_000862ce;
                    pAVar32 = pAVar22 + (bVar3 >> 1);
                    pAVar22 += (bVar10 >> 1);
                    uVar8 = (u32)pAVar32->Rgain - (u32)pAVar22->Rgain;
                    uVar17 = (int)uVar8 >> 0x1f;
                    iVar36 = (uVar8 ^ uVar17) - uVar17;
LAB_000862a2:
                    iVar36 = ((int)(iVar36 * 100) / (int)(iVar14));
                    uVar8 = (u32)pAVar32->Bgain - (u32)pAVar22->Bgain;
                    uVar17 = (int)uVar8 >> 0x1f;
                    iVar14 = (uVar8 ^ uVar17) - uVar17;
LAB_000862c0:
                    iVar14 = ((int)(iVar14 * 100) / (int)(iVar26));
                }
                uVar17 = (u32)(handle->sMultiLSAttr).uCaliStrength;
                iVar26 = ((int)(uVar17 * iVar36) / (int)(100));
                cVar24 = (s8)iVar26;
                iVar14 = ((int)(uVar17 * iVar14) / (int)(100));
                cVar6 = (s8)iVar14;
            }
            (handle->sMultiLSAttr).Rratio_Target = cVar24;
            (handle->sMultiLSAttr).Bratio_Target = cVar6;
        }
        else
        {
LAB_000863b6:
            (handle->sMultiLSAttr).Rratio_Target = 0;
            (handle->sMultiLSAttr).Bratio_Target = 0;
        }
        cVar6 = (handle->sMultiLSAttr).Rratio_Current;
        cVar13 = (handle->sMultiLSAttr).Rratio_Target;
        iVar36 = (int)cVar13;
        cVar24 = (handle->sMultiLSAttr).Bratio_Current;
        iVar14 = (int)cVar6;
        cVar16 = (handle->sMultiLSAttr).Bratio_Target;
        iVar28 = (int)cVar16;
        (handle->sMultiLSAttr).Rratio_Previous = cVar6;
        iVar26 = (int)cVar24;
        (handle->sMultiLSAttr).Bratio_Previous = cVar24;
        if (iVar36 < iVar14)
        {
            if (2 < iVar14 - iVar36)
            {
                cVar13 = cVar6 + -3;
            }
        }
        else if (2 < iVar36 - iVar14)
        {
            cVar13 = cVar6 + 3;
        }
        if (iVar28 < iVar26)
        {
            if (2 < iVar26 - iVar28)
            {
                cVar16 = cVar24 + -3;
            }
        }
        else if (2 < iVar28 - iVar26)
        {
            cVar16 = cVar24 + 3;
        }
        (handle->sMultiLSAttr).Bratio_Current = cVar16;
        (handle->sMultiLSAttr).Rratio_Current = cVar13;
        pAWB_MultiLS_CaliCcmCalc(handle);
        if (handle->uDbgLevel == 3)
        {
            CamOsPrintf("====[AWB_%04d][%s](S)====\n",handle->u4SyncFrameCnt,"pAWB_MultiLS_Check");
            CamOsPrintf("WPInd = %d\n",(u32)handle->uRefWPInd << 1);
            CamOsPrintf("(PeakFirstInd, PeakFirstCount) = (%d, %d)\n",(u32)PeakFirstInd, (u32)PeakFirstCount);
            CamOsPrintf("(PeakSecondInd, PeakSecondCount) = (%d, %d)\n",(u32)PeakSecondInd, (u32)PeakSecondCount);
            CamOsPrintf("(TarRratio, TarBratio) = (%d, %d)\n",(int)(handle->sMultiLSAttr).Rratio_Target, (int)(handle->sMultiLSAttr).Bratio_Target);
            CamOsPrintf("(CurRratio, CurBratio) = (%d, %d)\n",(int)(handle->sMultiLSAttr).Rratio_Current, (int)(handle->sMultiLSAttr).Bratio_Current);
            CamOsPrintf("====[AWB_%04d][%s](E)====\n",handle->u4SyncFrameCnt,"pAWB_MultiLS_Check");
        }
    }
    pauVar29 = handle->AwbDynamicCTWeight;
    handle->uPreLightFirst = handle->uLightFirst;
    handle->uPreLightSecond = handle->uLightSecond;
    pcVar20 = handle;
    pcVar34 = handle;
    for (uVar17 = 0; uVar8 = (u32)handle->uLightNum, uVar17 < uVar8; uVar17 = uVar17 + 1)
    {
        uVar8 = pcVar20->sLightCount[0].u4SumR;
        if (uVar8 == 0)
        {
            uVar8 = 1;
        }
        pcVar20->sLightCount[0].u4SumR = uVar8;
        uVar8 = pcVar20->sLightCount[0].u4SumG;
        if (uVar8 == 0)
        {
            uVar8 = 1;
        }
        pcVar20->sLightCount[0].u4SumG = uVar8;
        uVar8 = pcVar20->sLightCount[0].u4SumB;
        if (uVar8 == 0)
        {
            uVar8 = 1;
        }
        pcVar20->sLightCount[0].u4SumB = uVar8;
        if (pcVar20->sLightCount[0].u4Count < (u32)handle->u2CountThd)
        {
            uVar8 = 0;
LAB_000865e2:
            pcVar20->sLightCount[0].u4Weight = uVar8;
        }
        else
        {
            uVar8 = 0;
            uVar25 = handle->u4LvValue / 10;
            iVar14 = 0;
            do
            {
                iVar26 = iVar14 + 1;
                uVar27 = (u32)pcVar34->AwbLvWeight[0][iVar14];
                if (uVar8 < uVar27)
                {
                    uVar8 = uVar27;
                }
                iVar14 = iVar26;
            } while (iVar26 != 0x12);
            if (uVar25 < 0x11)
            {
                uVar27 = handle->u4LvValue % 10;
                if (uVar27 == 0)
                {
                    uVar8 = (u32)handle->AwbLvWeight[uVar17][uVar25];
                }
                else
                {
                    uVar11 = (u32)handle->AwbLvWeight[uVar17][uVar25 + 1];
                    uVar31 = (u32)handle->AwbLvWeight[uVar17][uVar25];
                    iVar14 = ((int)(uVar27 * (uVar11 - uVar31)) / (int)(10));
                    uVar25 = iVar14 + uVar31;
                    if ((int)uVar25 < 0)
                    {
                        uVar8 = 0;
                        CamOsPrintf("[%s] - pointnum = %03u, weight1 = %03u, weight2 = %03u, final weight = %03u\n" ,"pAWB_GetLightWeight",uVar27,uVar31,uVar11,uVar25);
                    }
                    else if ((int)uVar8 < (int)uVar25)
                    {
                        CamOsPrintf("[%s] - pointnum = %03u, weight1 = %03u, weight2 = %03u, final weight = %03u\n" ,"pAWB_GetLightWeight",uVar27,uVar31,uVar11,uVar25);
                    }
                    else
                    {
                        uVar8 = uVar25 & 0xffff;
                    }
                }
            }
            else
            {
                uVar8 = (u32)pcVar34->AwbLvWeight[0][0x11];
            }
            if (handle->eAwbAlgMode == AWB_ALG_FOCUS)
            {
                uVar27 = (u32)handle->uSpeed;
                uVar25 = (u32)pauVar29[1][0];
                if (uVar27 < 100)
                {
                    uVar25 = ((int)(uVar27 * uVar25 + (u32)(*pauVar29)[0] * (100 - uVar27)) / (int)(100));
                    uVar25 &= 0xffff;
                }
                (*pauVar29)[0] = (u16)uVar25;
                uVar8 = (((uVar8 * pcVar20->sLightCount[0].u4RegionCount) / 100) * uVar25) / 100;
                goto LAB_000865e2;
            }
            if (handle->eAwbAlgMode != AWB_ALG_BALANCE)
            {
                uVar8 = (uVar8 * pcVar20->sLightCount[0].u4RegionCount) / 100;
                goto LAB_000865e2;
            }
            pcVar20->sLightCount[0].u4Weight = uVar8;
        }
        pcVar20 = (cam_awb_handle_t *)&pcVar20->pAWB_GetAwbAlgMode;
        pauVar29 = (u16 (*) [10])(*pauVar29 + 1);
        pcVar34 = (cam_awb_handle_t *)&pcVar34->pAWB_SetFastMode;
    }
    uVar17 = uVar8;
    for (uVar25 = 0; uVar25 != uVar8; uVar25 = uVar25 + 1)
    {
        uVar31 = handle->sLightCount[uVar25].u4Weight;
        uVar27 = uVar17;
        if (((uVar31 != 0) && (uVar27 = uVar25, uVar17 < uVar8)) && (uVar27 = uVar17, handle->sLightCount[uVar17].u4Weight < uVar31))
        {
            uVar27 = uVar25;
        }
        uVar17 = uVar27;
    }
    uVar25 = uVar8;
    for (uVar27 = 0; uVar27 != uVar8; uVar27 = uVar27 + 1)
    {
        uVar11 = handle->sLightCount[uVar27].u4Weight;
        uVar31 = uVar25;
        if (((uVar11 != 0) && (uVar27 != uVar17)) && ((uVar31 = uVar27, uVar25 < uVar8 && (uVar31 = uVar25, handle->sLightCount[uVar25].u4Weight < uVar11))))
        {
            uVar31 = uVar27;
        }
        uVar25 = uVar31;
    }
    uVar27 = uVar8;
    for (uVar31 = 0; uVar31 != uVar8; uVar31 = uVar31 + 1)
    {
        uVar30 = handle->sLightCount[uVar31].u4Weight;
        uVar11 = uVar27;
        if (((uVar30 != 0) && (uVar31 != uVar17)) && ((uVar31 != uVar25 && ((uVar11 = uVar31, uVar27 < uVar8 && (uVar11 = uVar27, handle->sLightCount[uVar27].u4Weight < uVar30))))))
        {
            uVar11 = uVar31;
        }
        uVar27 = uVar11;
    }
    handle->uLightThird = (u8)uVar27;
    handle->uLightFirst = (u8)uVar17;
    handle->uLightSecond = (u8)uVar25;
    if ((handle->eAwbAdvMode == AWB_ADV_ADVANCE) && (handle->bEnableUserArea != MS_FALSE))
    {
        iVar14 = 0;
        bVar5 = false;
        pcVar20 = handle;
        do
        {
            if (*(int *)((int)&handle->AwbLightUserParam[0].bEnable + iVar14) != 0)
            {
                uVar17 = pcVar20->sUserCount[0].u4SumR;
                if (uVar17 == 0)
                {
                    uVar17 = 1;
                }
                pcVar20->sUserCount[0].u4SumR = uVar17;
                uVar17 = pcVar20->sUserCount[0].u4SumG;
                if (uVar17 == 0)
                {
                    uVar17 = 1;
                }
                pcVar20->sUserCount[0].u4SumG = uVar17;
                uVar17 = pcVar20->sUserCount[0].u4SumB;
                if (uVar17 == 0)
                {
                    uVar17 = 1;
                }
                pcVar20->sUserCount[0].u4SumB = uVar17;
                if (pcVar20->sUserCount[0].u4Count < (u32)handle->u2CountThd)
                {
                    pcVar20->sUserCount[0].u4Weight = 0;
                }
                else
                {
                    bVar5 = true;
                    pcVar20->sUserCount[0].u4Weight = pcVar20->sUserCount[0].u4RegionCount;
                }
            }
            iVar14 += 0xc;
            pcVar20 = (cam_awb_handle_t *)&pcVar20->pAWB_GetAwbAlgMode;
        } while (iVar14 != 0x30);
        if (!bVar5) goto LAB_000866a4;
        uVar25 = 0;
        uVar8 = 4;
        do
        {
            uVar27 = handle->sUserCount[uVar25].u4Weight;
            uVar17 = uVar8;
            if (((uVar27 != 0) && (uVar17 = uVar25 & 0xff, uVar8 != 4)) && (uVar17 = uVar8, handle->sUserCount[uVar8].u4Weight < uVar27))
            {
                uVar17 = uVar25 & 0xff;
            }
            uVar25++;
            uVar8 = uVar17;
        } while (uVar25 != 4);
    }
    else
    {
LAB_000866a4:
        uVar17 = 4;
    }
    handle->uUserLightFirst = (u8)uVar17;
    (*handle->pAWB_GetDebugLevel)(handle);
    uVar7 = handle->pCtCurve[3].Rgain;
    uVar1 = handle->pCtCurve[3].Bgain;
    uVar17 = handle->u4SyncFrameCnt;
    uVar8 = handle->u4InitFrameCnt;
    if (handle->eAwbAlgMode == AWB_ALG_GRAYWORLD)
    {
        LightCountSmooth[0] = 0;
        LightCountSmooth[1] = 0;
        uVar25 = (handle->sTotalCount).u4SumB;
        uVar27 = (handle->sTotalCount).u4Count >> 1;
        uVar31 = (handle->sTotalCount).u4SumG + uVar27;
        uVar11 = uVar31 >> 0x16;
        iVar14 = uVar31 * 0x400;
        uVar37 = CamOsMathDivU64((((u64)(u32)(uVar11) << 32) | (u32)(iVar14)), (u64)((handle->sTotalCount).u4SumR + uVar27),(u64 *)LightCountSmooth);
        uVar31 = (u32)uVar37;
        uVar38 = CamOsMathDivU64((((u64)(u32)(uVar11) << 32) | (u32)(iVar14)),(u64)(uVar27 + uVar25),(u64 *)LightCountSmooth);
        uVar27 = (u32)uVar38;
        handle->asLightGain[6].Rgain = (u16)uVar37;
        handle->asLightGain[6].Bgain = (u16)uVar38;
    }
    else
    {
        uVar25 = (u32)handle->uLightFirst;
        if (uVar25 < handle->uLightNum)
        {
            if (handle->eAwbAlgMode == AWB_ALG_BALANCE)
            {
                bVar10 = handle->uLightStart;
                uVar38 = 0;
                lVar4 = 0;
                uVar37 = 0;
                LightCountSmooth[0] = 0;
                LightCountSmooth[1] = 0;
                for (; uVar25 = (u32)bVar10, uVar25 <= handle->uLightEnd; bVar10 = bVar10 + 1)
                {
                    uVar31 = handle->sLightCount[uVar25].u4Weight;
                    uVar27 = handle->sLightCount[uVar25].u4RegionCount >> 1;
                    uVar37 = (u64)uVar31 * (u64)(handle->sLightCount[uVar25].u4SumR + uVar27) + uVar37;
                    lVar4 = (u64)uVar31 * (u64)(handle->sLightCount[uVar25].u4SumG + uVar27) + lVar4;
                    uVar38 = (u64)uVar31 * (u64)(uVar27 + handle->sLightCount[uVar25].u4SumB) + uVar38;
                }
                uVar37 = CamOsMathDivU64(lVar4 << 10,uVar37,(u64 *)LightCountSmooth);
                uVar25 = (u32)uVar37;
                uVar37 = CamOsMathDivU64(lVar4 << 10,uVar38,(u64 *)LightCountSmooth);
                uVar27 = (u32)uVar37;
            }
            else
            {
                LightCountSmooth[0] = 0;
                LightCountSmooth[1] = 0;
                uVar27 = handle->sLightCount[uVar25].u4SumB;
                uVar31 = handle->sLightCount[uVar25].u4RegionCount >> 1;
                uVar11 = handle->sLightCount[uVar25].u4SumG + uVar31;
                uVar30 = uVar11 >> 0x16;
                iVar14 = uVar11 * 0x400;
                uVar37 = CamOsMathDivU64((((u64)(u32)(uVar30) << 32) | (u32)(iVar14)), (u64)(uVar31 + handle->sLightCount[uVar25].u4SumR), (u64 *)LightCountSmooth);
                uVar38 = CamOsMathDivU64((((u64)(u32)(uVar30) << 32) | (u32)(iVar14)),(u64)(uVar31 + uVar27), (u64 *)LightCountSmooth);
                uVar25 = (u32)handle->uLightSecond;
                handle->asLightGain[0].Rgain = (u16)uVar37;
                bVar10 = handle->uLightNum;
                handle->asLightGain[0].Bgain = (u16)uVar38;
                if (uVar25 < bVar10)
                {
                    uVar27 = handle->sLightCount[uVar25].u4SumB;
                    uVar31 = handle->sLightCount[uVar25].u4RegionCount >> 1;
                    uVar11 = handle->sLightCount[uVar25].u4SumG + uVar31;
                    uVar30 = uVar11 >> 0x16;
                    iVar14 = uVar11 * 0x400;
                    uVar39 = CamOsMathDivU64((((u64)(u32)(uVar30) << 32) | (u32)(iVar14)), (u64)(uVar31 + handle->sLightCount[uVar25].u4SumR), (u64 *)LightCountSmooth);
                    uVar40 = CamOsMathDivU64((((u64)(u32)(uVar30) << 32) | (u32)(iVar14)),(u64)(uVar31 + uVar27), (u64 *)LightCountSmooth);
                    handle->asLightGain[1].Rgain = (u16)uVar39;
                    handle->asLightGain[1].Bgain = (u16)uVar40;
                    iVar14 = (int)uVar40;
                    iVar26 = (int)uVar39;
                }
                else
                {
                    handle->asLightGain[1].Rgain = (u16)uVar37;
                    handle->asLightGain[1].Bgain = (u16)uVar38;
                    iVar14 = (int)uVar38;
                    iVar26 = (int)uVar37;
                }
                uVar31 = (u32)handle->uLightFirst;
                uVar30 = (u32)handle->uLightSecond;
                uVar27 = handle->sLightCount[uVar31].u4Weight;
                uVar11 = handle->sLightCount[uVar30].u4Weight;
                uVar25 = ((u32)(uVar11 * iVar26 + uVar27 * (int)uVar37) / (u32)(uVar11 + uVar27));
                uVar27 = ((u32)(uVar11 * iVar14 + uVar27 * (int)uVar38) / (u32)(uVar11 + uVar27));
                handle->asLightGain[3].Rgain = (u16)uVar25;
                handle->asLightGain[3].Bgain = (u16)uVar27;
                if (((uVar11 != 0) && (uVar31 != 0)) && (bVar10 = handle->uLightNum, (int)uVar31 < (int)(bVar10 - 1)))
                {
                    uVar12 = (u32)handle->uLightThird;
                    if (((uVar12 == uVar31 + 1) && (uVar30 == uVar31 - 1)) || ((uVar12 == uVar31 - 1 && (uVar30 == uVar31 + 1))))
                    {
                        uVar30 = handle->sLightCount[uVar12].u4Weight;
                        uVar31 = ((u32)(uVar30 * 100) / (u32)(uVar11));
                        if (((handle->uMixThirdThd < uVar31) && (uVar12 < bVar10)) && (uVar30 != 0))
                        {
                            uVar11 = handle->sLightCount[uVar12].u4SumB;
                            uVar31 = handle->sLightCount[uVar12].u4Count >> 1;
                            uVar30 = uVar31 + handle->sLightCount[uVar12].u4SumG;
                            uVar33 = uVar30 >> 0x16;
                            iVar14 = uVar30 * 0x400;
                            uVar37 = CamOsMathDivU64((((u64)(u32)(uVar33) << 32) | (u32)(iVar14)), (u64)(uVar31 + handle->sLightCount[uVar12].u4SumR), (u64 *)LightCountSmooth);
                            uVar38 = CamOsMathDivU64((((u64)(u32)(uVar33) << 32) | (u32)(iVar14)),(u64)(uVar31 + uVar11), (u64 *)LightCountSmooth);
                            iVar14 = handle->sLightCount[handle->uLightSecond].u4Weight + handle->sLightCount[handle->uLightFirst].u4Weight;
                            uVar31 = handle->sLightCount[handle->uLightThird].u4Weight;
                            uVar25 = ((u32)((int)uVar37 * uVar31 + iVar14 * uVar25) / (u32)(iVar14 + uVar31));
                            uVar27 = ((u32)((int)uVar38 * uVar31 + iVar14 * uVar27) / (u32)(iVar14 + uVar31));
                        }
                    }
                }
            }
            bVar10 = handle->uLightFirst;
            handle->asLightGain[6].Rgain = (u16)uVar25;
            handle->asLightGain[6].Bgain = (u16)uVar27;
            pAWB_GetWeight(handle,handle->AwbDefaultGainPercent[bVar10],handle->u4LvValue,&PeakSecondCount );
            if ((u32)handle->uLightSecond < (u32)handle->uLightNum)
            {
                pAWB_GetWeight(handle,handle->AwbDefaultGainPercent[handle->uLightSecond],handle->u4LvValue, (u16 *)LightCountSmooth);
            }
            uVar11 = (u32)PeakSecondCount;
            uVar30 = handle->u4LvValue;
            uVar31 = ((100 - uVar11) * uVar25 + uVar11 * uVar7) / 100;
            handle->asLightGain[2].Rgain = (u16)uVar31;
            PeakSecondCount = 0;
            LightCountSmooth[0] &= 0xffff0000;
            uVar27 = ((100 - uVar11) * uVar27 + uVar1 * uVar11) / 100;
            bVar10 = handle->uLightFirst;
            handle->asLightGain[2].Bgain = (u16)uVar27;
            pAWB_GetWeight(handle,handle->AwbPreferenceRGain[bVar10],uVar30,&PeakSecondCount);
            uVar25 = (u32)handle->uLightNum;
            if (handle->uLightSecond < uVar25)
            {
                pAWB_GetWeight(handle,handle->AwbPreferenceRGain[handle->uLightSecond],handle->u4LvValue, (u16 *)LightCountSmooth);
            }
            uVar11 = (u32)PeakSecondCount;
            if (uVar11 != 100)
            {
                uVar25 = (u32)((u64)(uVar31 * uVar11) * 0x51eb851f >> 0x20);
            }
            if (uVar11 != 100)
            {
                uVar31 = uVar25 >> 5;
            }
            pAWB_GetWeight(handle,handle->AwbPreferenceBGain[handle->uLightFirst],handle->u4LvValue, &PeakSecondCount);
            if ((u32)handle->uLightSecond < (u32)handle->uLightNum)
            {
                pAWB_GetWeight(handle,handle->AwbPreferenceBGain[handle->uLightSecond],handle->u4LvValue, (u16 *)LightCountSmooth);
            }
            uVar25 = (u32)PeakSecondCount;
            handle->asLightGain[4].Rgain = (u16)uVar31;
            if (uVar25 != 100)
            {
                uVar27 = uVar25 * uVar27;
            }
            AVar21 = handle->eAwbAdvMode;
            if (uVar25 != 100)
            {
                uVar27 = uVar27 / 100;
            }
            handle->asLightGain[4].Bgain = (u16)uVar27;
            if (((AVar21 == AWB_ADV_ADVANCE) && (handle->bEnableUserArea != MS_FALSE)) && (uVar25 = (u32)handle->uUserLightFirst, uVar25 < 4))
            {
                LightCountSmooth[0] = 0;
                LightCountSmooth[1] = 0;
                uVar11 = handle->sUserCount[uVar25].u4SumR;
                uVar30 = handle->sUserCount[uVar25].u4SumG;
                uVar25 = handle->sUserCount[uVar25].u4SumB;
                if (((uVar11 != 0) && (uVar30 != 0)) && (uVar25 != 0))
                {
                    uVar37 = CamOsMathDivU64((((u64)(u32)(uVar30 >> 0x16) << 32) | (u32)(uVar30 << 10)),(u64)uVar11, (u64 *)LightCountSmooth);
                    uVar38 = CamOsMathDivU64((((u64)(u32)(uVar30 >> 0x16) << 32) | (u32)(uVar30 << 10)),(u64)uVar25, (u64 *)LightCountSmooth);
                    uVar25 = handle->sLightCount[handle->uLightSecond].u4Weight + handle->sLightCount[handle->uLightFirst].u4Weight & 0xffff;
                    uVar30 = (u32)(u16)handle->sUserCount[handle->uUserLightFirst].u4Weight;
                    uVar11 = uVar25 + uVar30;
                    uVar25 = ((u32)(uVar25 * 100) / (u32)(uVar11));
                    uVar11 = ((u32)(uVar30 * 100) / (u32)(uVar11));
                    uVar31 = ((int)uVar37 * uVar11 + uVar25 * uVar31) / 100;
                    uVar27 = ((int)uVar38 * uVar11 + uVar25 * uVar27) / 100;
                    goto LAB_00086d1c;
                }
            }
            else
            {
                handle->asLightGain[5].Rgain = 0x400;
                handle->asLightGain[5].Bgain = 0x400;
            }
        }
        else
        {
            AVar21 = handle->eAwbAdvMode;
            uVar31 = handle->asPreGain[0].Rgain;
            uVar27 = handle->asPreGain[0].Bgain;
            handle->asLightGain[8].Rgain = (u16)uVar31;
            handle->asLightGain[8].Bgain = (u16)uVar27;
            if (((AVar21 == AWB_ADV_ADVANCE) && (handle->bEnableUserArea != MS_FALSE)) && (uVar25 = (u32)handle->uUserLightFirst, uVar25 < 4))
            {
                LightCountSmooth[0] = 0;
                LightCountSmooth[1] = 0;
                handle->asLightGain[5].Rgain = 0x400;
                handle->asLightGain[5].Bgain = 0x400;
                uVar30 = handle->sUserCount[uVar25].u4Count >> 1;
                uVar11 = uVar30 + handle->sUserCount[uVar25].u4SumR;
                if (((uVar11 != 0) && (uVar12 = uVar30 + handle->sUserCount[uVar25].u4SumG, uVar12 != 0)) && (uVar30 = uVar30 + handle->sUserCount[uVar25].u4SumB, uVar30 != 0))
                {
                    uVar37 = CamOsMathDivU64((((u64)(u32)(uVar12 >> 0x16) << 32) | (u32)(uVar12 * 0x400)),(u64)uVar11, (u64 *)LightCountSmooth);
                    uVar31 = (u32)uVar37;
                    uVar37 = CamOsMathDivU64((((u64)(u32)(uVar12 >> 0x16) << 32) | (u32)(uVar12 * 0x400)),(u64)uVar30, (u64 *)LightCountSmooth);
                    uVar27 = (u32)uVar37;
LAB_00086d1c:
                    handle->asLightGain[5].Rgain = (u16)uVar31;
                    handle->asLightGain[5].Bgain = (u16)uVar27;
                }
            }
        }
    }
    uVar25 = (u32)handle->uLightFirst;
    uVar11 = (u32)handle->uLightNum;
    uVar7 = handle->u2ColorTemp;
    if (uVar25 < uVar11)
    {
        uVar12 = handle->sLightCount[uVar25].u4Weight / 100;
        if (uVar12 == 0)
        {
            uVar30 = 0;
        }
        else
        {
            uVar30 = uVar12 * handle->pCtCurve[uVar25].ColorTemp;
        }
    }
    else
    {
        uVar30 = 0;
        uVar12 = 0;
    }
    uVar33 = (u32)handle->uLightSecond;
    if ((uVar33 < uVar11) && (uVar35 = handle->sLightCount[uVar33].u4Weight / 100, uVar35 != 0))
    {
        uVar12 += uVar35;
        uVar30 = uVar35 * handle->pCtCurve[uVar33].ColorTemp + uVar30;
    }
    uVar35 = (u32)handle->uLightThird;
    if ((uVar35 < uVar11) && (uVar11 = handle->sLightCount[uVar35].u4Weight / 100, uVar11 != 0))
    {
        uVar12 += uVar11;
        uVar30 = uVar11 * handle->pCtCurve[uVar35].ColorTemp + uVar30;
    }
    else if (uVar12 == 0) goto LAB_00086dda;
    if (uVar30 != 0)
    {
        uVar11 = ((u32)(uVar30) / (u32)(uVar12));
        uVar7 = (u16)uVar11;
    }
LAB_00086dda:
    uVar30 = (u32)(handle->sCtLimitAttr).u2MaxRgain;
    uVar11 = (u32)(handle->sCtLimitAttr).u2MaxBgain;
    if (uVar30 <= uVar31)
    {
        uVar31 = uVar30;
    }
    uVar30 = (u32)(handle->sCtLimitAttr).u2MinRgain;
    if (uVar31 < uVar30)
    {
        uVar31 = uVar30;
    }
    if (uVar11 <= uVar27)
    {
        uVar27 = uVar11;
    }
    uVar11 = (u32)(handle->sCtLimitAttr).u2MinBgain;
    handle->asLightGain[9].Rgain = (u16)uVar31;
    if (uVar27 < uVar11)
    {
        uVar27 = uVar11;
    }
    handle->asLightGain[9].Bgain = (u16)uVar27;
    for (iVar14 = 7; iVar14 > 0; iVar14--)
        handle->asPreGain[iVar14] = handle->asPreGain[iVar14 - 1];
    handle->asPreGain[0].Rgain = uVar31;
    handle->asPreGain[0].Bgain = uVar27;
    uVar25 = ((u32)((handle->sLightCount[uVar25].u4Count + handle->sLightCount[uVar33].u4Count) * 100) / (u32)(handle->u4EffectTotalCount + 1));
    handle->asPreGain[0].u4FrameCnt = handle->u4SyncFrameCnt;
    p_Var15 = handle->pAWB_isConverged;
    handle->asPreGain[0].u4Confidence = uVar25;
    MVar9 = (*p_Var15)(handle);
    if ((MVar9 == MS_FALSE) || (handle->bForceUpdate == MS_TRUE))
    {
        if ((u32)handle->uDoFastAWBThr < (uVar17 - uVar8 & 0xffff))
        {
            if (handle->UnStableCount != 0)
            {
                uVar17 = pAWB_GetSlowChange(handle,(u32)(handle->sCurGain).Rgain,uVar31);
                (handle->sCurGain).Rgain = (u16)uVar17;
                uVar17 = pAWB_GetSlowChange(handle,(u32)(handle->sCurGain).Bgain,uVar27);
                uVar1 = handle->u2ColorTemp;
                (handle->sCurGain).Bgain = (u16)uVar17;
                uVar17 = pAWB_GetSlowChange(handle,(u32)uVar1,(u32)uVar7);
                handle->u2ColorTemp = (u16)uVar17;
            }
        }
        else
        {
            (handle->sCurGain).Rgain = (u16)uVar31;
            (handle->sCurGain).Bgain = (u16)uVar27;
            handle->u2ColorTemp = uVar7;
        }
        (handle->sCTGain).Rgain = handle->asLightGain[7].Rgain;
        (handle->sCTGain).Ggain = 0x400;
        (handle->sCTGain).Bgain = handle->asLightGain[7].Bgain;
        handle->uGainStableCount = 0;
        handle->bForceUpdate = MS_FALSE;
    }
    else if (handle->uGainStableCount < 3)
    {
        uVar1 = (handle->sCurGain).Rgain;
        handle->uGainStableCount++;
        (handle->sCurGain).Rgain = (u16)(((uVar1 + uVar31) * 0x32) / 100);
        (handle->sCurGain).Bgain = (u16)(((uVar27 + (handle->sCurGain).Bgain) * 0x32) / 100);
        handle->u2ColorTemp = (u16)((((u32)uVar7 + (u32)handle->u2ColorTemp) * 0x32) / 100);
    }
    if (handle->uRGStrength == 0x80)
    {
        uVar7 = (handle->sCurGain).Rgain;
    }
    else
    {
        uVar7 = (u16)((int)((u32)(handle->sCurGain).Rgain * (u32)handle->uRGStrength) >> 7);
    }
    (handle->sApplyGain).Rgain = uVar7;
    if (handle->uBGStrength == 0x80)
    {
        uVar7 = (handle->sCurGain).Bgain;
    }
    else
    {
        uVar7 = (u16)((int)((u32)(handle->sCurGain).Bgain * (u32)handle->uBGStrength) >> 7);
    }
    (handle->sApplyGain).Bgain = uVar7;
    pAWB_ApplyGain(handle);
    if (handle->uDbgLevel == 1)
    {
        CamOsPrintf("[AWB_%04u] ALG = %02d, CurrRg = %05hu, CurrBg = %05hu, ApplyRg = %05hu, ApplyBg = %05hu, TRg = %05hu, TBg = %hu,05 1st = %02d, 2nd = %02d, 3rd = %02d, LV = %u, Stable = %01d, CT = %05hu, WP = %02d," ,handle->u4SyncFrameCnt,handle->eAwbAlgMode,(u32)(handle->sCurGain).Rgain, (u32)(handle->sCurGain).Bgain,(u32)(handle->sApplyGain).Rgain, (u32)(handle->sApplyGain).Bgain,(u32)handle->asLightGain[9].Rgain, (u32)handle->asLightGain[9].Bgain,(u32)handle->uLightFirst, (u32)handle->uLightSecond,(u32)handle->uLightThird,handle->u4LvValue, (u32)handle->IsStable,(u32)handle->u2ColorTemp,(u32)handle->uRefWPInd);
        bVar10 = 0;
        while( true )
        {
            uVar17 = (u32)bVar10;
            if (handle->uLightNum <= uVar17) break;
            CamOsPrintf("LT[%02d] : Counts / RegionCount / Weight = %05u / %05u / %05u,",uVar17, handle->sLightCount[uVar17].u4Count,handle->sLightCount[uVar17].u4RegionCount, handle->sLightCount[uVar17].u4Weight);
            bVar10++;
        }
        bVar10 = 0;
        while( true )
        {
            uVar17 = (u32)bVar10;
            if (handle->uLightNum <= uVar17) break;
            CamOsPrintf("WpWt[%02d] : WpWeight / ChkWpWeight = %03d / %03u,",uVar17, (u32)handle->AwbWpWeight[uVar17],handle->u4ChkWpWeight[uVar17]);
            bVar10++;
        }
        bVar10 = 0;
        while( true )
        {
            uVar17 = (u32)bVar10;
            if (handle->uLightNum <= uVar17) break;
            CamOsPrintf("DynWt[%02d] : Current / Target = %03d / %03d,",uVar17, (u32)handle->AwbDynamicCTWeight[0][uVar17], (u32)handle->AwbDynamicCTWeight[1][uVar17]);
            bVar10++;
        }
        CamOsPrintf("NoFound : %05u, EffectTotal : %05u, Speed : %03hu,",handle->u4NoFoundCount, handle->u4EffectTotalCount,(u32)handle->uSpeed);
        CamOsPrintf("Conv : %03hu, ConvOut : %03hu, ",(u32)handle->u2CnvgThd,(u32)handle->u2CnvgOutThd );
        CamOsPrintf("Rg1 = %05hu, Bg1 = %05hu, Rg2 = %05hu, Bg2 = %05hu, Rg3 = %05hu, Bg3 = %05hu, Rg4 = %05hu, Bg4 = %05hu\n" ,(u32)handle->asLightGain[6].Rgain,(u32)handle->asLightGain[6].Bgain, (u32)handle->asLightGain[7].Rgain,(u32)handle->asLightGain[7].Bgain, (u32)handle->asLightGain[5].Rgain,(u32)handle->asLightGain[5].Bgain, (u32)handle->asLightGain[3].Rgain,(u32)handle->asLightGain[3].Bgain);
    }
    else if (handle->uDbgLevel == 2)
    {
        CamOsPrintf("====GOLEDN LIGHT AREA====\n");
        bVar10 = 0;
        while( true )
        {
            uVar17 = (u32)bVar10;
            if (handle->uLightNum <= uVar17) break;
            CamOsPrintf("Golden[%02d] : %03d, %03d, %03d, %03d\n",uVar17,handle->AwbLightArea[uVar17].P0_X ,handle->AwbLightArea[uVar17].P0_Y,handle->AwbLightArea[uVar17].P2_X, handle->AwbLightArea[uVar17].P2_Y);
            bVar10++;
        }
        CamOsPrintf("====APPLY CALIDATA LIGHT AREA====\n");
        bVar10 = 0;
        while( true )
        {
            uVar17 = (u32)bVar10;
            if (handle->uLightNum <= uVar17) break;
            CamOsPrintf("Cali[%02d] : %03d, %03d, %03d, %03d\n",uVar17, handle->AwbCaliLightArea[uVar17].P0_X,handle->AwbCaliLightArea[uVar17].P0_Y, handle->AwbCaliLightArea[uVar17].P2_X,handle->AwbCaliLightArea[uVar17].P2_Y);
            bVar10++;
        }
        CamOsPrintf("====CURRENT USE LIGHT AREA====\n");
        bVar10 = 0;
        while( true )
        {
            uVar17 = (u32)bVar10;
            if (handle->uLightNum <= uVar17) break;
            pAVar23 = handle->pLightArea;
            CamOsPrintf("Current[%02d] : %03d, %03d, %03d, %03d\n",uVar17,pAVar23[uVar17].P0_X, pAVar23[uVar17].P0_Y,pAVar23[uVar17].P2_X,pAVar23[uVar17].P2_Y);
            bVar10++;
        }
    }
    return 0;
}

static inline void pAWB_ManualGain(cam_awb_handle_t *handle)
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

static inline void pAWB_CTManualGain(cam_awb_handle_t *handle)
{
    handle->pAWB_ColorTempToGain(handle, handle->sCTMwbAttr.strParam.u4CT, &handle->sCTMwbAttr.strInfo.u2Rgain, &handle->sCTMwbAttr.strInfo.u2Bgain);
    handle->sCTMwbAttr.strInfo.u2Grgain = 1024;
    handle->sCTMwbAttr.strInfo.u2Gbgain = 1024;
    handle->sApplyGain.Rgain = handle->sCTMwbAttr.strInfo.u2Rgain;
    handle->sApplyGain.Bgain = handle->sCTMwbAttr.strInfo.u2Bgain;
    handle->u2ColorTemp = handle->sCTMwbAttr.strParam.u4CT;
    pAWB_ApplyGain(handle);
}

static int pAWB_GetAwbAlgMode(cam_awb_handle_t *handle, short unsigned int *eAwbAlgMode)
{
    *eAwbAlgMode = (u16)handle->eAwbAlgMode;
    return 0;
}

static int pAWB_SetAwbAlgMode(cam_awb_handle_t *handle, AWB_ALG_MODE eAwbAlgMode)
{
    int iVar1;

    if (eAwbAlgMode < AWB_ALG_NUM)
    {
        handle->eAwbAlgMode = eAwbAlgMode;
        iVar1 = 0;
    }
    else
    {
        iVar1 = -1;
    }
    return iVar1;
}

static int pAWB_SetApiState(cam_awb_handle_t *handle, AWB_API_STATE state)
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

static int pAWB_GetApiState(cam_awb_handle_t *handle, AWB_API_STATE *state)
{
    *state = handle->eAwbApiState;
    return 0;
}

static inline int pAWB_SetApiMode(cam_awb_handle_t *handle, AWB_API_MODE mode)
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

static int pAWB_GetApiMode(cam_awb_handle_t *handle, AWB_API_MODE *mode)
{
    *mode = handle->eAwbApiMode;
    return 0;
}

static int pAWB_SetMode(cam_awb_handle_t *handle, AWB_MODE mode)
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

static int pAWB_SetScene(cam_awb_handle_t *handle, AWB_SCENE scene)
{
    handle->eAwbSceneMode = scene;
    handle->eAwbState = AWB_SM_MANUAL;
    return 0;
}

static int pAWB_SetFastMode(cam_awb_handle_t *handle, MS_CAM_BOOL enable)
{
    handle->bFastMode = enable;
    handle->uSpeed = 'd';
    return 0;
}

static int pAWB_SetGain(cam_awb_handle_t *handle, AWB_GAIN awb_gain)
{
    int iVar1;
    AWB_GAIN awb_gain_local;

    if (handle->eAwbMode == AWB_MODE_MANUAL)
    {
        awb_gain_local.Rgain = awb_gain.Rgain;
        (handle->sApplyGain).Rgain = awb_gain_local.Rgain;
        (handle->sApplyGain).Bgain = awb_gain.Bgain;
        pAWB_ApplyGain(handle);
        iVar1 = 0;
    }
    else
    {
        iVar1 = -1;
    }
    return iVar1;
}

static int pAWB_SetCheckingIROff(cam_awb_handle_t *handle, MS_CAM_BOOL enable)
{
    handle->bCheckIROff = enable;
    return 0;
}

static int pAWB_GetGain(cam_awb_handle_t *handle, AWB_GAIN *awb_gain)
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

static unsigned char pAWB_IsStable(cam_awb_handle_t *handle)
{
    return handle->IsStable;
}

static int pAWB_Enable(cam_awb_handle_t *handle)
{
    handle->eAwbState = AWB_SM_START;
    return 0;
}

static int pAWB_Disable(cam_awb_handle_t *handle)
{
    handle->eAwbState = AWB_SM_STOP;
    return 0;
}

static int pAWB_GetSMState(cam_awb_handle_t *handle)
{
    return handle->eAwbState;
}

static int pAWB_Pause(cam_awb_handle_t *handle)
{
    handle->eAwbState = AWB_SM_PAUSE;
    return 0;
}

static int pAWB_Resume(cam_awb_handle_t *handle)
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

static int pAWB_GetConvergeSpeed(cam_awb_handle_t *handle, unsigned char *speed)
{
    *speed = handle->uSpeed;
    return 0;
}

static int pAWB_SetConvergeSpeed(cam_awb_handle_t *handle, unsigned char speed)
{
    int iVar1;

    if ((u32)(speed - 1) < 100)
    {
        handle->uSpeed = speed;
        iVar1 = 0;
    }
    else
    {
        iVar1 = -1;
    }
    return iVar1;
}

static int pAWB_GetConvergeThd(cam_awb_handle_t *handle, unsigned char *InThreshold, unsigned char *OutThreshold)
{
    *InThreshold = (u8)handle->u2CnvgThd;
    *OutThreshold = (u8)handle->u2CnvgOutThd;
    return 0;
}

static int pAWB_SetConvergeThd(cam_awb_handle_t *handle, unsigned char InThreshold, unsigned char OutThreshold)
{
    handle->u2CnvgThd = (u16)InThreshold;
    handle->u2CnvgOutThd = (u16)OutThreshold;
    return 0;
}

static int pAWB_GetGainStrength(cam_awb_handle_t *handle, unsigned char *RGstreh, unsigned char *BGstreh)
{
    *RGstreh = handle->uRGStrength;
    *BGstreh = handle->uBGStrength;
    return 0;
}

static int pAWB_SetGainStrength(cam_awb_handle_t *handle, unsigned char RGstreh, unsigned char BGstreh)
{
    handle->uRGStrength = RGstreh;
    handle->uBGStrength = BGstreh;
    return 0;
}

static int pAWB_GetCTMwb(cam_awb_handle_t *handle, AWB_CTMWB_PARAM *pCTMwb)
{
    pCTMwb->u4CT = (handle->sCTMwbAttr).strParam.u4CT;
    return 0;
}

static int pAWB_SetCTMwb(cam_awb_handle_t *handle, AWB_CTMWB_PARAM *sCTMwb)
{
    (handle->sCTMwbAttr).strParam.u4CT = sCTMwb->u4CT;
    if (handle->eAwbApiMode == AWB_API_MODE_CTMANUAL)
    {
        handle->eAwbState = AWB_SM_CTMANUAL;
    }
    return 0;
}

static int pAWB_GetAwbAttr(cam_awb_handle_t *handle, AWB_ATTR_S *pAwbAttr)
{
    (handle->sAwbAttr).uSpeed = handle->uSpeed;
    memcpy(pAwbAttr,&handle->sAwbAttr,0x43e);
    return 0;
}

static int pAWB_SetAwbAttr(cam_awb_handle_t *handle, AWB_ATTR_S *sAwbAttr)
{
    int iVar1;

    memcpy(&handle->sAwbAttr,sAwbAttr,0x43e);
    iVar1 = (*handle->pAWB_SetConvergeSpeed)(handle,sAwbAttr->uSpeed);
    return iVar1;
}

static int pAWB_GetAwbAdvMode(cam_awb_handle_t *handle, short unsigned int *eAwbAdvMode)
{
    *eAwbAdvMode = (u16)handle->eAwbAdvMode;
    return 0;
}

static int pAWB_SetAwbAdvMode(cam_awb_handle_t *handle, short unsigned int eAwbAdvMode)
{
    int iVar1;

    if (eAwbAdvMode < AWB_ADV_NUM)
    {
        handle->eAwbAdvMode = (u32)eAwbAdvMode;
        iVar1 = 0;
    }
    else
    {
        iVar1 = -1;
    }
    return iVar1;
}

static int pAWB_GetMwbAttr(cam_awb_handle_t *handle, MWB_ATTR_S *pMwbAttr)
{
    u16 uVar1;

    uVar1 = (handle->sMwbAttr).u2Grgain;
    pMwbAttr->u2Rgain = (handle->sMwbAttr).u2Rgain;
    pMwbAttr->u2Grgain = uVar1;
    uVar1 = (handle->sMwbAttr).u2Bgain;
    pMwbAttr->u2Gbgain = (handle->sMwbAttr).u2Gbgain;
    pMwbAttr->u2Bgain = uVar1;
    return 0;
}

static int pAWB_SetMwbAttr(cam_awb_handle_t *handle, MWB_ATTR_S *sMwbAttr)
{
    u16 uVar1;

    uVar1 = sMwbAttr->u2Grgain;
    (handle->sMwbAttr).u2Rgain = sMwbAttr->u2Rgain;
    (handle->sMwbAttr).u2Grgain = uVar1;
    uVar1 = sMwbAttr->u2Bgain;
    (handle->sMwbAttr).u2Gbgain = sMwbAttr->u2Gbgain;
    (handle->sMwbAttr).u2Bgain = uVar1;
    return 0;
}

static int pAWB_GetUserExtraArea(cam_awb_handle_t *handle, AWB_EXTRA_LT_S *pExtraAttr)
{
    cam_awb_handle_t *pcVar1;
    AWB_SetApiMode *pp_Var2;

    pExtraAttr->bEnable = handle->bEnableUserArea;
    pcVar1 = handle;
    do
    {
        pp_Var2 = &pcVar1->pAWB_SetApiMode;
        pExtraAttr->pUserArea[0].u2WhiteRgain = pcVar1->sUserArea[0].u2WhiteRgain;
        pExtraAttr->pUserArea[0].u2WhiteBgain = pcVar1->sUserArea[0].u2WhiteBgain;
        pExtraAttr->pUserArea[0].u2LvValue = pcVar1->sUserArea[0].u2LvValue;
        pExtraAttr->pUserArea[0].uAreaSize = pcVar1->sUserArea[0].uAreaSize;
        pExtraAttr = (AWB_EXTRA_LT_S *)&pExtraAttr->pUserArea[0].bExclude;
        *(MS_CAM_BOOL *)pExtraAttr = pcVar1->sUserArea[0].bExclude;
        pcVar1 = (cam_awb_handle_t *)pp_Var2;
    } while (pp_Var2 != (AWB_SetApiMode *)&handle->pAWB_WaitAWBStable);
    return 0;
}

static int pAWB_SetUserExtraArea(cam_awb_handle_t *handle, AWB_EXTRA_LT_S pExtraAttr)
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

static int pAWB_LightAreaShift(cam_awb_handle_t *handle, AWB_LIGHT_AREA *pLightArea, int nShiftX, int nShiftY)
{
    int iVar1;
    int iVar2;
    int iVar3;
    int iVar4;
    int iVar5;
    int iVar6;
    int iVar7;

    iVar6 = pLightArea->P1_X + nShiftX;
    iVar7 = nShiftX + pLightArea->P2_X;
    iVar2 = pLightArea->P0_X + nShiftX;
    iVar1 = nShiftX + pLightArea->P3_X;
    iVar5 = pLightArea->P0_Y + nShiftY;
    pLightArea->P0_X = iVar2;
    if (iVar2 < 1)
    {
        pLightArea->P0_X = 1;
    }
    iVar4 = pLightArea->P1_Y + nShiftY;
    iVar3 = pLightArea->P2_Y + nShiftY;
    pLightArea->P1_X = iVar6;
    iVar2 = nShiftY + pLightArea->P3_Y;
    if (iVar6 < 1)
    {
        pLightArea->P1_X = 1;
    }
    pLightArea->P2_X = iVar7;
    if (iVar7 < 1)
    {
        pLightArea->P2_X = 1;
    }
    pLightArea->P3_X = iVar1;
    if (iVar1 < 1)
    {
        pLightArea->P3_X = 1;
    }
    pLightArea->P0_Y = iVar5;
    if (iVar5 < 1)
    {
        pLightArea->P0_Y = 1;
    }
    pLightArea->P1_Y = iVar4;
    if (iVar4 < 1)
    {
        pLightArea->P1_Y = 1;
    }
    pLightArea->P2_Y = iVar3;
    if (iVar3 < 1)
    {
        pLightArea->P2_Y = 1;
    }
    pLightArea->P3_Y = iVar2;
    if (iVar2 < 1)
    {
        pLightArea->P3_Y = 1;
    }
    return 0;
}

static int pAWB_GetCTCalibParam(cam_awb_handle_t *handle, AWB_CT_CALIB_S *pAwbCalib)
{
    u16 *puVar1;
    u16 uVar2;
    u16 uVar3;
    cam_awb_handle_t *pcVar4;
    AWB_CT_CALIB_S *pAVar5;
    int iVar6;
    int iVar7;
    u16 pStartPx[10];
    u16 pStartPy[10];
    u16 pWidth[10];
    u16 pHeight[10];

    iVar6 = 0;
    pcVar4 = handle;
    do
    {
        uVar2 = (u16)pcVar4->AwbLightArea[0].P0_X;
        uVar3 = (u16)pcVar4->AwbLightArea[0].P0_Y;
        pWidth[iVar6] = (short)pcVar4->AwbLightArea[0].P3_X - uVar2;
        iVar7 = pcVar4->AwbLightArea[0].P1_Y;
        pStartPy[iVar6] = uVar3;
        pStartPx[iVar6] = uVar2;
        pHeight[iVar6] = uVar3 - (short)iVar7;
        iVar6 = iVar6 + 1;
        pcVar4 = (cam_awb_handle_t *)&pcVar4->pAWB_SetScene;
    } while (iVar6 != 10);
    iVar6 = 0;
    pAVar5 = pAwbCalib;
    do
    {
        pAVar5->u2CtParams[0] = pStartPx[iVar6];
        pAVar5->u2CtParams[1] = pStartPy[iVar6];
        ((AWB_CT_CALIB_S *)(pAVar5->u2CtParams + 2))->u2StartIdx = pWidth[iVar6];
        puVar1 = pHeight + iVar6;
        iVar6 = iVar6 + 1;
        pAVar5->u2CtParams[3] = *puVar1;
        pAVar5 = (AWB_CT_CALIB_S *)(pAVar5->u2CtParams + 2);
    } while (iVar6 != 10);
    pAwbCalib->u2StartIdx = (u16)handle->uLightStart;
    pAwbCalib->u2EndIdx = (u16)handle->uLightEnd;
    return 0;
}

static int pAWB_SetCTCalibParam(cam_awb_handle_t *handle, AWB_CT_CALIB_S *pAwbCalib)
{
    u16 uVar1;
    bool bVar2;
    cam_awb_handle_t *pcVar3;
    AWB_LIGHT_AREA *pAVar4;
    AWB_CT_CALIB_S *pAVar5;
    int iVar6;
    int iVar7;
    AWB_CT_CURVE *pAVar8;
    int iVar9;
    u32 uVar10;
    int *piVar11;
    u32 uVar12;
    int iVar13;
    u32 uVar14;
    u16 pStartPx[10];
    u16 pStartPy[10];
    u16 pWidth[10];
    u16 pHeight[10];
    AWB_LIGHT_AREA sLightArea[10];

    iVar6 = 0;
    pAVar5 = pAwbCalib;
    do
    {
        pStartPx[iVar6] = pAVar5->u2CtParams[0];
        pStartPy[iVar6] = pAVar5->u2CtParams[1];
        pWidth[iVar6] = ((AWB_CT_CALIB_S *)(pAVar5->u2CtParams + 2))->u2StartIdx;
        pHeight[iVar6] = pAVar5->u2CtParams[3];
        iVar6 = iVar6 + 1;
        pAVar5 = (AWB_CT_CALIB_S *)(pAVar5->u2CtParams + 2);
    } while (iVar6 != 10);
    iVar9 = 0;
    iVar6 = 1;
    iVar7 = 0;
    do
    {
        if (iVar7 < 5)
        {
            if ((u32)pStartPy[iVar7] < pStartPy[iVar6] + 1)
            {
                iVar9 = -1;
            }
        }
        else if ((int)(pStartPx[iVar6] - 1) < (int)(u32)pStartPx[iVar7])
        {
            iVar9 = -1;
        }
        iVar7 = iVar7 + 1;
        iVar6 = iVar6 + 1;
    } while (iVar7 != 9);
    iVar6 = 0;
    do
    {
        if (pStartPy[iVar6] < pHeight[iVar6])
        {
            iVar9 = -1;
        }
        if (pWidth[iVar6] == 0)
        {
            iVar9 = -1;
        }
        else if (pHeight[iVar6] == 0)
        {
            iVar9 = -1;
        }
        iVar6 = iVar6 + 1;
    } while (iVar6 != 10);
    if (pAwbCalib->u2StartIdx < 10)
    {
        if (9 < pAwbCalib->u2EndIdx)
        {
            iVar9 = -1;
        }
    }
    else
    {
        iVar9 = -1;
    }
    if (pAwbCalib->u2EndIdx < pAwbCalib->u2StartIdx)
    {
        iVar9 = -1;
    }
    else if (iVar9 == 0)
    {
        bVar2 = false;
        iVar6 = 0;
        pcVar3 = handle;
        pAVar4 = sLightArea;
        do
        {
            uVar12 = (u32)pStartPx[iVar6];
            uVar10 = pcVar3->AwbLightArea[0].P0_X;
            uVar14 = (u32)pStartPy[iVar6];
            uVar1 = pWidth[iVar6];
            iVar13 = uVar14 - pHeight[iVar6];
            pAVar4->P0_X = uVar12;
            iVar7 = uVar1 + uVar12;
            pAVar4->P0_Y = uVar14;
            pAVar4->P1_X = uVar12;
            pAVar4->P1_Y = iVar13;
            pAVar4->P2_Y = iVar13;
            pAVar4->P2_X = iVar7;
            pAVar4->P3_X = iVar7;
            pAVar4->P3_Y = uVar14;
            if ((((uVar12 == uVar10) && (uVar14 == pcVar3->AwbLightArea[0].P0_Y)) && (uVar12 == pcVar3->AwbLightArea[0].P1_X)) && (((iVar13 == pcVar3->AwbLightArea[0].P1_Y && (iVar7 == pcVar3->AwbLightArea[0].P2_X)) && ((iVar13 == pcVar3->AwbLightArea[0].P2_Y && (iVar7 == pcVar3->AwbLightArea[0].P3_X))))))
            {
                if (uVar14 != pcVar3->AwbLightArea[0].P3_Y)
                {
                    bVar2 = true;
                }
            }
            else
            {
                bVar2 = true;
            }
            iVar6 = iVar6 + 1;
            pAVar4 = pAVar4 + 1;
            pcVar3 = (cam_awb_handle_t *)&pcVar3->pAWB_SetScene;
        } while (iVar6 != 10);
        if (bVar2)
        {
            memcpy(&handle->sCtCalibAttr,pAwbCalib,0x54);
            iVar7 = sLightArea[4].P0_X - handle->AwbLightArea[4].P0_X;
            iVar6 = sLightArea[4].P0_Y - handle->AwbLightArea[4].P0_Y;
            if ((iVar7 != 0) || (iVar6 != 0))
            {
                if (((1 < handle->AwbSpecialArea[0].P0_X) && ((((1 < handle->AwbSpecialArea[0].P0_Y && (1 < handle->AwbSpecialArea[0].P1_X)) && (1 < handle->AwbSpecialArea[0].P1_Y)) && ((1 < handle->AwbSpecialArea[0].P2_X && (1 < handle->AwbSpecialArea[0].P2_Y)))))) && ((1 < handle->AwbSpecialArea[0].P3_X && (1 < handle->AwbSpecialArea[0].P3_Y))))
                {
                    pAWB_LightAreaShift(handle,handle->AwbSpecialArea,iVar7,iVar6);
                }
                if ((((1 < handle->AwbSpecialArea[1].P0_X) && (1 < handle->AwbSpecialArea[1].P0_Y)) && ((1 < handle->AwbSpecialArea[1].P1_X && (((1 < handle->AwbSpecialArea[1].P1_Y && (1 < handle->AwbSpecialArea[1].P2_X)) && (1 < handle->AwbSpecialArea[1].P2_Y)))))) && ((1 < handle->AwbSpecialArea[1].P3_X && (1 < handle->AwbSpecialArea[1].P3_Y))))
                {
                    pAWB_LightAreaShift(handle,handle->AwbSpecialArea + 1,iVar7,iVar6);
                }
                if ((((1 < handle->AwbSpecialArea[2].P0_X) && (1 < handle->AwbSpecialArea[2].P0_Y)) && ((1 < handle->AwbSpecialArea[2].P1_X && (((1 < handle->AwbSpecialArea[2].P1_Y && (1 < handle->AwbSpecialArea[2].P2_X)) && (1 < handle->AwbSpecialArea[2].P2_Y)))))) && ((1 < handle->AwbSpecialArea[2].P3_X && (1 < handle->AwbSpecialArea[2].P3_Y))))
                {
                    pAWB_LightAreaShift(handle,handle->AwbSpecialArea + 2,iVar7,iVar6);
                }
            }
            iVar6 = sLightArea[7].P0_X - handle->AwbLightArea[7].P0_X;
            iVar7 = sLightArea[7].P0_Y - handle->AwbLightArea[7].P0_Y;
            if ((((iVar6 != 0) || (iVar7 != 0)) && ((1 < handle->AwbSpecialArea[3].P0_X && (((((1 < handle->AwbSpecialArea[3].P0_Y && (1 < handle->AwbSpecialArea[3].P1_X)) && (1 < handle->AwbSpecialArea[3].P1_Y)) && ((1 < handle->AwbSpecialArea[3].P2_X && (1 < handle->AwbSpecialArea[3].P2_Y)))) && (1 < handle->AwbSpecialArea[3].P3_X)))))) && (1 < handle->AwbSpecialArea[3].P3_Y))
            {
                pAWB_LightAreaShift(handle,handle->AwbSpecialArea + 3,iVar6,iVar7);
            }
            iVar6 = sLightArea[1].P0_X - handle->AwbLightArea[1].P0_X;
            iVar7 = sLightArea[1].P0_Y - handle->AwbLightArea[1].P0_Y;
            if (((iVar6 != 0) || (iVar7 != 0)) && ((((1 < handle->AwbSpecialArea[4].P0_X && (((1 < handle->AwbSpecialArea[4].P0_Y && (1 < handle->AwbSpecialArea[4].P1_X)) && (1 < handle->AwbSpecialArea[4].P1_Y)))) && (((1 < handle->AwbSpecialArea[4].P2_X && (1 < handle->AwbSpecialArea[4].P2_Y)) && (1 < handle->AwbSpecialArea[4].P3_X)))) && (1 < handle->AwbSpecialArea[4].P3_Y))))
            {
                pAWB_LightAreaShift(handle,handle->AwbSpecialArea + 4,iVar6,iVar7);
            }
            iVar6 = 0;
            piVar11 = &sLightArea[0].P3_X;
            do
            {
                iVar7 = ((int)(0x32000) / (int)(piVar11[-5] + piVar11[-3]));
                pAVar8 = handle->pCtCurve;
                iVar13 = ((int)(0x32000) / (int)(((AWB_LIGHT_AREA *)(piVar11 + -6))->P0_X + *piVar11));
                *(short *)((int)&pAVar8->Rgain + iVar6) = (short)iVar13;
                iVar13 = iVar6 + 10;
                *(short *)((int)&handle->pCtCurve->Bgain + iVar6) = (short)iVar7;
                iVar6 = iVar13;
                piVar11 = piVar11 + 8;
            } while (iVar13 != 100);
            pAVar4 = memcpy(handle->AwbLightArea,sLightArea,(u32)handle->uLightNum << 5);
            handle->pSpecialArea = handle->AwbSpecialArea;
            handle->pLightArea = pAVar4;
            (*handle->pAWB_InitCaliParam)(handle,MS_TRUE);
            pAWB_UpdateLightAeraHighPrecision(handle);
            pAVar8 = handle->pCtCurve;
            (handle->sCalibGlobalAttr).u2RefColorTemp = pAVar8[3].ColorTemp;
            (handle->sCalibGlobalAttr).Rgain = pAVar8[3].Rgain;
            (handle->sCalibGlobalAttr).Bgain = pAVar8[3].Bgain;
            handle->uAreaScale = 0;
        }
        handle->uLightStart = (u8)pAwbCalib->u2StartIdx;
        handle->uLightEnd = (u8)pAwbCalib->u2EndIdx;
        handle->bForceUpdate = MS_TRUE;
    }
    return iVar9;
}

static int pAWB_GetCurCTCalibParam(cam_awb_handle_t *handle, AWB_CT_PARAMS_S *pAwbCalib)
{
    u16 *puVar1;
    u16 uVar2;
    u16 uVar3;
    u16 *puVar4;
    int iVar5;
    int iVar6;
    u16 pStartPx[10];
    u16 pStartPy[10];
    u16 pWidth[10];
    u16 pHeight[10];

    iVar5 = 0;
    do
    {
        uVar2 = (u16)handle->AwbCaliLightArea[0].P0_X;
        uVar3 = (u16)handle->AwbCaliLightArea[0].P0_Y;
        pWidth[iVar5] = (short)handle->AwbCaliLightArea[0].P3_X - uVar2;
        iVar6 = handle->AwbCaliLightArea[0].P1_Y;
        pStartPy[iVar5] = uVar3;
        pStartPx[iVar5] = uVar2;
        pHeight[iVar5] = uVar3 - (short)iVar6;
        iVar5 = iVar5 + 1;
        handle = (cam_awb_handle_t *)&handle->pAWB_SetScene;
    } while (iVar5 != 10);
    iVar5 = 0;
    puVar4 = pAwbCalib->u2CtParams;
    do
    {
        pAwbCalib->u2CtParams[iVar5 * 4] = pStartPx[iVar5];
        puVar4[1] = pStartPy[iVar5];
        puVar4[2] = pWidth[iVar5];
        puVar1 = pHeight + iVar5;
        iVar5 = iVar5 + 1;
        puVar4[3] = *puVar1;
        puVar4 = puVar4 + 4;
    } while (iVar5 != 10);
    return 0;
}

static int pAWB_GetUnitCalibGain(cam_awb_handle_t *handle, short unsigned int *Rgain, short unsigned int *Bgain)
{
    u8 bVar1;
    u8 bVar2;
    u8 bVar3;
    u16 uVar4;
    u16 uVar5;
    ISP_AWB_AVGS *pIVar6;
    u32 uVar7;
    u32 uVar8;
    int iVar9;
    u32 uVar10;
    int iVar11;
    u8 *puVar12;
    bool bVar13;
    u64 uVar14;
    u64 uVar15;
    u32 local_48;
    int iStack_44;
    u64 local_38;
    u32 local_34;
    u64 local_30;
    u32 local_2c;

    uVar4 = handle->u2LumMax;
    pIVar6 = handle->AwbInputParameter->pAwbStatis->Avgs;
    uVar10 = 0;
    iVar11 = 0;
    uVar7 = 0;
    puVar12 = &pIVar6[0x2d00].uAvgR;
    iVar9 = 0;
    local_38 = 0;
    local_34 = 0;
    local_30 = 0;
    local_2c = 0;
    local_48 = 0;
    iStack_44 = 0;
    do
    {
        bVar3 = ((ISP_AWB_AVGS *)&pIVar6->uAvgR)->uAvgR;
        if ((bVar3 < uVar4) && (uVar5 = handle->u2LumMin, uVar5 < bVar3))
        {
            bVar1 = pIVar6->uAvgG;
            if ((bVar1 < uVar4) && (uVar5 < bVar1))
            {
                bVar2 = pIVar6->uAvgB;
                if ((bVar2 < uVar4) && (uVar5 < bVar2))
                {
                    bVar13 = ((u32)(local_48) + (u32)((u32)bVar3) < (u32)(local_48));
                    local_48 = local_48 + bVar3;
                    iStack_44 = iStack_44 + (u32)bVar13;
                    bVar13 = ((u32)(uVar10) + (u32)((u32)bVar1) < (u32)(uVar10));
                    uVar10 = uVar10 + bVar1;
                    iVar11 = iVar11 + (u32)bVar13;
                    bVar13 = ((u32)(uVar7) + (u32)((u32)bVar2) < (u32)(uVar7));
                    uVar7 = uVar7 + bVar2;
                    iVar9 = iVar9 + (u32)bVar13;
                }
            }
        }
        pIVar6 = pIVar6 + 1;
    } while (pIVar6 != (ISP_AWB_AVGS *)puVar12);
    if (local_48 == 0 && iStack_44 == 0)
    {
        local_48 = 1;
        iStack_44 = 0;
    }
    if (uVar7 == 0 && iVar9 == 0)
    {
        uVar7 = 1;
        iVar9 = 0;
    }
    if (uVar10 == 0 && iVar11 == 0)
    {
        iVar11 = 0;
        uVar10 = 1;
    }
    uVar8 = iVar11 << 10 | uVar10 >> 0x16;
    uVar14 = CamOsMathDivU64((((u64)(u32)(uVar8) << 32) | (u32)(uVar10 << 10)),(((u64)(u32)(iStack_44) << 32) | (u32)(local_48)),&local_38);
    uVar15 = CamOsMathDivU64((((u64)(u32)(uVar8) << 32) | (u32)(uVar10 << 10)),(((u64)(u32)(iVar9) << 32) | (u32)(uVar7)),&local_30);
    *Rgain = (u16)uVar14;
    *Bgain = (u16)uVar15;
    return 0;
}

static int pAWB_VerifyUnitCalibration(cam_awb_handle_t *handle, AWB_UNIT_CALIB_ATTR_S *sCalibData)
{
    MS_S32 nReturn = 0;

    if (sCalibData->u4CaliNum != 2)
        return nReturn;
    if (sCalibData->sGolden.u2HighRg >= sCalibData->sGolden.u2LowRg && sCalibData->sGolden.u2LowBg >= sCalibData->sGolden.u2HighBg && sCalibData->sModule.u2HighRg >= sCalibData->sModule.u2LowRg && sCalibData->sModule.u2LowBg >= sCalibData->sModule.u2HighBg)
        return nReturn;
    return -1;
}

static int pAWB_DoUnitCalibration(cam_awb_handle_t *handle, AWB_UNIT_CALIB_STATE nCalibState, AWB_UNIT_CALIB_ATTR_S *sCalibData)
{
    int iVar1;
    u32 uStack_14;
    AWB_UNIT_CALIB_ATTR_S *pAStack_10;

    uStack_14 = nCalibState;
    pAStack_10 = sCalibData;
    switch(nCalibState)
    {
        case AWB_UNIT_CALIB_GOLDEN_H:
        pAWB_GetUnitCalibGain(handle,(u16 *)&uStack_14,(u16 *)((int)&uStack_14 + 2));
        handle->asCaliGain[0].Rgain = (u16)uStack_14;
        handle->asCaliGain[0].Bgain = *(u16 *)((char *)&uStack_14 + 2);
        (sCalibData->sGolden).u2HighRg = (u16)uStack_14;
        (sCalibData->sGolden).u2HighBg = *(u16 *)((char *)&uStack_14 + 2);
        break;
        case AWB_UNIT_CALIB_GOLDEN_L:
        pAWB_GetUnitCalibGain(handle,(u16 *)&uStack_14,(u16 *)((int)&uStack_14 + 2));
        handle->asCaliGain[2].Rgain = (u16)uStack_14;
        handle->asCaliGain[2].Bgain = *(u16 *)((char *)&uStack_14 + 2);
        (sCalibData->sGolden).u2LowRg = (u16)uStack_14;
        (sCalibData->sGolden).u2LowBg = *(u16 *)((char *)&uStack_14 + 2);
        break;
        case AWB_UNIT_CALIB_H:
        pAWB_GetUnitCalibGain(handle,(u16 *)&uStack_14,(u16 *)((int)&uStack_14 + 2));
        handle->asCaliGain[1].Rgain = (u16)uStack_14;
        handle->asCaliGain[1].Bgain = *(u16 *)((char *)&uStack_14 + 2);
        (sCalibData->sModule).u2HighRg = (u16)uStack_14;
        (sCalibData->sModule).u2HighBg = *(u16 *)((char *)&uStack_14 + 2);
        break;
        case AWB_UNIT_CALIB_L:
        pAWB_GetUnitCalibGain(handle,(u16 *)&uStack_14,(u16 *)((int)&uStack_14 + 2));
        handle->asCaliGain[3].Rgain = (u16)uStack_14;
        handle->asCaliGain[3].Bgain = *(u16 *)((char *)&uStack_14 + 2);
        (sCalibData->sModule).u2LowRg = (u16)uStack_14;
        (sCalibData->sModule).u2LowBg = *(u16 *)((char *)&uStack_14 + 2);
        break;
        case AWB_UNIT_CALIB_VERIFY:
        iVar1 = (*handle->pAWB_VerifyUnitCalibration)(handle,sCalibData);
        return iVar1;
        default:
        return -1;
    }
    return 0;
}

static inline int pAWB_ApplyUnitCalibration(cam_awb_handle_t *handle, AWB_UNIT_CALIB_ATTR_S *sCalibData)
{
    int iVar1;

    iVar1 = pAWB_VerifyUnitCalibration(handle,sCalibData);
    if (iVar1 == 0)
    {
        handle->asCaliGain[0].Rgain = (sCalibData->sGolden).u2HighRg;
        handle->asCaliGain[0].Bgain = (sCalibData->sGolden).u2HighBg;
        handle->asCaliGain[1].Rgain = (sCalibData->sModule).u2HighRg;
        handle->asCaliGain[1].Bgain = (sCalibData->sModule).u2HighBg;
        handle->asCaliGain[2].Rgain = (sCalibData->sGolden).u2LowRg;
        handle->asCaliGain[2].Bgain = (sCalibData->sGolden).u2LowBg;
        handle->asCaliGain[3].Rgain = (sCalibData->sModule).u2LowRg;
        handle->asCaliGain[3].Bgain = (sCalibData->sModule).u2LowBg;
        handle->u2CaliLightNum = (u16)sCalibData->u4CaliNum;
        iVar1 = (*handle->pAWB_InitCaliParam)(handle,MS_TRUE);
    }
    if (iVar1 == -1)
    {
        CamOsPrintf("[%s] - Error : %hu,%hu,%hu,%hu,%hu,%hu,%hu,%hu,%hu\n",__FUNCTION__, (u32)handle->u2CaliLightNum,(u32)(sCalibData->sGolden).u2HighRg, (u32)(sCalibData->sGolden).u2HighBg,(u32)(sCalibData->sGolden).u2LowRg, (u32)(sCalibData->sGolden).u2LowBg,(u32)(sCalibData->sModule).u2HighRg, (u32)(sCalibData->sModule).u2HighBg,(u32)(sCalibData->sModule).u2LowRg, (u32)(sCalibData->sModule).u2LowBg);
    }
    return iVar1;
}

static int pAWB_GetCtLimit(cam_awb_handle_t *handle, AWB_CT_LIMIT_ATTR_S *sCtLimit)
{
    u16 uVar1;

    uVar1 = (handle->sCtLimitAttr).u2MinRgain;
    sCtLimit->u2MaxRgain = (handle->sCtLimitAttr).u2MaxRgain;
    sCtLimit->u2MinRgain = uVar1;
    uVar1 = (handle->sCtLimitAttr).u2MinBgain;
    sCtLimit->u2MaxBgain = (handle->sCtLimitAttr).u2MaxBgain;
    sCtLimit->u2MinBgain = uVar1;
    return 0;
}

static int pAWB_SetCtLimit(cam_awb_handle_t *handle, AWB_CT_LIMIT_ATTR_S sCtLimit)
{
    u32 uVar1;
    int iVar2;
    u32 uVar3;
    u32 uVar4;
    u32 uVar5;
    u32 uVar6;

    uVar4 = *(u32 *)&sCtLimit & 0xffff;
    if (uVar4 < 0x100)
    {
        uVar4 = 0x100;
    }
    else if (0x1ffe < uVar4)
    {
        uVar4 = 0x1fff;
    }
    uVar6 = *(u32 *)&sCtLimit >> 0x10;
    if (uVar6 < 0x100)
    {
        uVar5 = 0x100;
    }
    else
    {
        uVar5 = 0x1fff;
        if (uVar6 < 0x2000)
        {
            uVar5 = uVar6;
        }
    }
    uVar6 = *(u32 *)((char *)&sCtLimit + 4) & 0xffff;
    if (uVar6 < 0x100)
    {
        uVar6 = 0x100;
    }
    else if (0x1ffe < uVar6)
    {
        uVar6 = 0x1fff;
    }
    uVar1 = *(u32 *)((char *)&sCtLimit + 4) >> 0x10;
    if (uVar1 < 0x100)
    {
        uVar3 = 0x100;
    }
    else
    {
        uVar3 = 0x1fff;
        if (uVar1 < 0x2000)
        {
            uVar3 = uVar1;
        }
    }
    if ((uVar4 < uVar5) || (uVar6 < uVar3))
    {
        CamOsPrintf("[%s] Set Ct Limit Error: MaxRG=%hu,MinRG=%hu,MaxBG=%hu,MinBG=%hu\n", __FUNCTION__,uVar4,uVar5,uVar6,uVar3);
        iVar2 = -1;
    }
    else
    {
        (handle->sCtLimitAttr).u2MaxRgain = (u16)uVar4;
        (handle->sCtLimitAttr).u2MinRgain = (u16)uVar5;
        iVar2 = 0;
        (handle->sCtLimitAttr).u2MaxBgain = (u16)uVar6;
        (handle->sCtLimitAttr).u2MinBgain = (u16)uVar3;
    }
    return iVar2;
}

static inline int pAWB_GetCtWeight(cam_awb_handle_t *handle, short unsigned int u2ColorTemp, unsigned char uLvValue, unsigned char *uWeight)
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

static inline int pAWB_SetCtWeight(cam_awb_handle_t *handle, short unsigned int u2ColorTemp, unsigned char uLvValue, unsigned char uWeight)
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

static inline int pAWB_GetLvColorTempWeight(cam_awb_handle_t *handle, short unsigned int uLvIndex, short unsigned int *pWeight)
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

static inline int pAWB_SetLvColorTempWeight(cam_awb_handle_t *handle, short unsigned int uLvIndex, short unsigned int *pWeight)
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

static inline int pAWB_GetPreferRRatio(cam_awb_handle_t *handle, short unsigned int uLvIndex, short unsigned int *pRatio)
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

static inline int pAWB_SetPreferRRatio(cam_awb_handle_t *handle, short unsigned int uLvIndex, short unsigned int *pRatio)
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

static inline int pAWB_GetPreferBRatio(cam_awb_handle_t *handle, short unsigned int uLvIndex, short unsigned int *pRatio)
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

static inline int pAWB_SetPreferBRatio(cam_awb_handle_t *handle, short unsigned int uLvIndex, short unsigned int *pRatio)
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

static int pAWB_GetWpWeight(cam_awb_handle_t *handle, short unsigned int *pWeight)
{
    u16 *puVar1;
    u16 *puVar2;

    if (pWeight != NULL)
    {
        puVar2 = handle->AwbPreferenceBGain[9] + 0x11;
        puVar1 = pWeight + -1;
        do
        {
            puVar2 = puVar2 + 1;
            puVar1 = puVar1 + 1;
            *puVar1 = *puVar2;
        } while (puVar2 != handle->AwbWpWeight + 9);
        return 0;
    }
    return -1;
}

static int pAWB_SetWpWeight(cam_awb_handle_t *handle, short unsigned int *pWeight)
{
    u16 *puVar1;
    u16 *puVar2;

    if (pWeight != NULL)
    {
        puVar1 = pWeight + -1;
        puVar2 = handle->AwbPreferenceBGain[9] + 0x11;
        do
        {
            puVar1 = puVar1 + 1;
            puVar2 = puVar2 + 1;
            *puVar2 = *puVar1;
        } while (puVar2 != handle->AwbWpWeight + 9);
        return 0;
    }
    return -1;
}

static int pAWB_GetWeightWin(cam_awb_handle_t *handle, unsigned int *pWeight)
{
    if (pWeight != NULL)
    {
        memcpy(pWeight,handle->AwbWeightWin,0x144);
        return 0;
    }
    return -1;
}

static int pAWB_SetWeightWin(cam_awb_handle_t *handle, unsigned int *pWeight)
{
    if (pWeight != NULL)
    {
        memcpy(handle->AwbWeightWin,pWeight,0x144);
        pAWB_UpdateRegionWeightBase(handle);
        return 0;
    }
    return -1;
}

static int pAWB_GetWBIspGain(cam_awb_handle_t *handle, AWB_ISP_GAIN *IspGain)
{
    IspGain->Rgain = (handle->sCurIspGain).Rgain;
    IspGain->Grgain = (handle->sCurIspGain).Grgain;
    IspGain->Gbgain = (handle->sCurIspGain).Gbgain;
    IspGain->Bgain = (handle->sCurIspGain).Bgain;
    return 0;
}

static int pAWB_GetColorTemp(cam_awb_handle_t *handle, short unsigned int *ColorTemp)
{
    *ColorTemp = handle->u2ColorTemp;
    return 0;
}

static inline void pAWB_ShowApiParameters(cam_awb_handle_t *handle)
{
    handle->uDbgApi = 0;
}

static inline void pAWB_SetBlockValidSize(cam_awb_handle_t *handle)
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

int DoAwb(AwbHandle _handle, AwbInput_t *input_param, AwbOutput_t *output_param)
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

static int pAWB_SetControlMode(cam_awb_handle_t *handle, short unsigned int mode)
{
    AWB_CONTROL_MODE AVar1;
    AWB_MODE AVar2;
    AWB_Disable p_Var3;
    AWB_SetMode p_Var4;

    AVar1 = (AWB_CONTROL_MODE)mode;
    if (AWB_CONTROL_MANUAL < AVar1)
    {
        CamOsPrintf("[%s] No support mode!!\n",__FUNCTION__);
        return -1;
    }
    if (AVar1 == AWB_CONTROL_OFF)
    {
        p_Var3 = handle->pAWB_Disable;
LAB_00084c64:
        (*p_Var3)(handle);
    }
    else
    {
        if (AVar1 == AWB_CONTROL_AUTO)
        {
            if (handle->eAwbCtrlMode == AWB_CONTROL_OFF)
            {
                p_Var3 = handle->pAWB_Enable;
                goto LAB_00084c64;
            }
            p_Var4 = handle->pAWB_SetMode;
            AVar2 = AWB_MODE_AUTO;
        }
        else
        {
            if (AVar1 == AWB_CONTROL_MANUAL)
            {
                p_Var4 = handle->pAWB_SetMode;
            }
            else
            {
                (*handle->pAWB_SetScene)(handle,AVar1 - AWB_CONTROL_AUTO);
                p_Var4 = handle->pAWB_SetMode;
            }
            AVar2 = AWB_MODE_MANUAL;
        }
        (*p_Var4)(handle,AVar2);
    }
    handle->eAwbCtrlMode = AVar1;
    return 0;
}

static int pAWB_GetControlMode(cam_awb_handle_t *handle, short unsigned int *mode)
{
    *mode = (u16)handle->eAwbCtrlMode;
    return 0;
}

static int pAWB_GetCTStatistics(cam_awb_handle_t *handle, short unsigned int *u2Width, short unsigned int *u2Height, short unsigned int *pStatisX, short unsigned int *pStatisY)
{
    u8 bVar1;
    u8 bVar2;
    u8 bVar3;
    u16 uVar4;
    int iVar5;
    int iVar6;
    int iVar7;
    u16 uVar8;
    IspAwbStatis_t *pIVar9;
    int iVar10;
    u16 local_2c;

    if ((pStatisX == NULL) || (pStatisY == NULL))
    {
        iVar5 = -1;
    }
    else
    {
        iVar5 = ((int)(0x80) / (int)((u32)handle->u2SubSampleX));
        if (iVar5 < 0x41)
        {
            uVar4 = (u16)iVar5;
        }
        else
        {
            uVar4 = 0x40;
        }
        *u2Width = uVar4;
        iVar5 = ((int)(0x5a) / (int)((u32)handle->u2SubSampleY));
        *u2Height = (u16)iVar5;
        iVar5 = 0;
        for (iVar10 = 0; iVar10 < (int)(u32)*u2Height; iVar10 = iVar10 + 1)
        {
            iVar7 = iVar10 << 7;
            for (iVar6 = iVar5; iVar6 - iVar5 < (int)(u32)*u2Width; iVar6 = iVar6 + 1)
            {
                uVar4 = handle->u2LumMax;
                pIVar9 = handle->AwbInputParameter->pAwbStatis;
                bVar3 = pIVar9->Avgs[iVar7].uAvgR;
                if ((bVar3 < uVar4) && (uVar8 = handle->u2LumMin, uVar8 < bVar3))
                {
                    bVar1 = pIVar9->Avgs[iVar7].uAvgG;
                    if ((uVar4 <= bVar1) || (bVar1 <= uVar8)) goto LAB_0008430c;
                    bVar2 = pIVar9->Avgs[iVar7].uAvgB;
                    local_2c = (u16)bVar2;
                    if (((uVar4 <= local_2c) || (local_2c <= uVar8)) || (bVar1 == 0)) goto LAB_0008430c;
                    uVar8 = (u16)(DivGTbl[bVar1] * (u32)bVar3 >> 8);
                    uVar4 = (u16)(DivGTbl[bVar1] * (u32)bVar2 >> 8);
                }
                else
                {
LAB_0008430c:
                    uVar8 = 0;
                    uVar4 = uVar8;
                }
                pStatisX[iVar6] = uVar8;
                pStatisY[iVar6] = uVar4;
                iVar7 = iVar7 + (u32)handle->u2SubSampleX;
            }
            iVar5 = iVar6;
        }
        iVar5 = 0;
    }
    return iVar5;
}

static int pAWB_SetCalibrationData(cam_awb_handle_t *handle, unsigned int *pData, short unsigned int data_length)
{
    return 0;
}

static int pAWB_GetDebugInfo(cam_awb_handle_t *handle, void *pDbgInfo)
{
    return 0;
}

static int pAWB_SetDebugInfoByItem(cam_awb_handle_t *handle, void *pDbgBuf, unsigned int u4Item)
{
    return 0;
}

static int pAWB_GetDebugInfoByItem(cam_awb_handle_t *handle, void *pDbgBuf, unsigned int u4Item)
{
    return 0;
}

static int pAWB_GetParamFromCfg(cam_awb_handle_t *handle)
{
    int iVar1;
    cam_awb_handle_t *pcVar2;
    AWB_SetApiState *pp_Var3;
    u16 *puVar4;
    AWB_CT_CURVE *pAVar5;
    AWB_RBGAIN *pAVar6;
    AWB_RBGAIN *pAVar7;
    int iVar9;
    int iVar10;
    u16 calibArray[9];
    u16 pColorTemp[10];
    AWB_RBGAIN *pAVar8;

    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AWB_CALI_PREGAIN,calibArray);
    handle->u2CaliLightNum = calibArray[0];
    puVar4 = calibArray;
    pcVar2 = handle;
    do
    {
        pp_Var3 = &pcVar2->pAWB_SetApiState;
        pcVar2->asCaliGain[0].Rgain = puVar4[1];
        puVar4 = puVar4 + 2;
        pcVar2->asCaliGain[0].Bgain = *puVar4;
        pcVar2 = (cam_awb_handle_t *)pp_Var3;
    } while ((AWB_GetApiMode *)pp_Var3 != &handle->pAWB_GetApiMode);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AWB_LIGHT_EXTRA,handle->pSpecialArea);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AWB_LIGHT_CT,handle->AwbLightArea);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AWB_COLOR_TEMP,pColorTemp);
    pcVar2 = handle;
    iVar9 = 0;
    do
    {
        iVar10 = iVar9 + 1;
        handle->pCtCurve[iVar9].ColorTemp = pColorTemp[iVar9];
        pAVar5 = handle->pCtCurve;
        iVar1 = ((int)(0x32000) / (int)(pcVar2->AwbLightArea[0].P0_X + pcVar2->AwbLightArea[0].P3_X));
        pAVar5[iVar9].Rgain = (u16)iVar1;
        pAVar5 = handle->pCtCurve;
        iVar1 = ((int)(0x32000) / (int)(pcVar2->AwbLightArea[0].P0_Y + pcVar2->AwbLightArea[0].P1_Y));
        pAVar5[iVar9].Bgain = (u16)iVar1;
        pcVar2 = (cam_awb_handle_t *)&pcVar2->pAWB_SetScene;
        iVar9 = iVar10;
    } while (iVar10 != 10);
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
    {
        handle->u2CnvgOutThd = handle->u2CnvgThd + 0x20;
    }
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AWB_AREA_USER_MAX,&handle->u2AreaSizeMax);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AWB_AREA_SCALE_MAX,&handle->uAreaScaleMax);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AWB_MIX_THIRD_THD,&handle->uMixThirdThd);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AWB_LOW_LUX_THD,&handle->u2LowLuxThd);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AWB_LOW_LUX_BLK_X,&handle->u2StatisBlkValidLowLuxX );
    if (handle->u2StatisBlkValidLowLuxX < 4)
    {
        handle->u2StatisBlkValidLowLuxX = 10;
    }
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle,DBG_AWB_LOW_LUX_BLK_Y,&handle->u2StatisBlkValidLowLuxY );
    if (handle->u2StatisBlkValidLowLuxY < 4)
    {
        handle->u2StatisBlkValidLowLuxY = 8;
    }
    memcpy(handle->AwbCaliLightArea,handle->AwbLightArea,(u32)handle->uLightNum << 5);
    memcpy(handle->AwbCaliSpecialArea,handle->AwbSpecialArea,0x100);
    pAVar6 = handle->AwbCaliLightGain;
    pAVar7 = handle->AwbLightGain;
    do
    {
        pAVar8 = pAVar7 + 1;
        *pAVar6 = *pAVar7;
        pAVar6 = pAVar6 + 1;
        pAVar7 = pAVar8;
    } while (pAVar8 != handle->AwbCaliLightGain);
    handle->bForceUpdate = MS_TRUE;
    return 0;
}

static int pAWB_SetParamToCfg(cam_awb_handle_t *handle)
{
    cam_awb_handle_t *pcVar1;
    AWB_SetApiState *pp_Var2;
    u16 *puVar3;
    u16 calibArray[9];

    cfg_setcfgbyenum(handle->isp_dbg_buf_handle,DBG_AWB_STATISTICS_W,&handle->u2StatisW);
    cfg_setcfgbyenum(handle->isp_dbg_buf_handle,DBG_AWB_STATISTICS_H,&handle->u2StatisH);
    calibArray[0] = handle->u2CaliLightNum;
    pcVar1 = handle;
    puVar3 = calibArray;
    do
    {
        pp_Var2 = &pcVar1->pAWB_SetApiState;
        puVar3[1] = pcVar1->asCaliGain[0].Rgain;
        puVar3 = puVar3 + 2;
        *puVar3 = pcVar1->asCaliGain[0].Bgain;
        pcVar1 = (cam_awb_handle_t *)pp_Var2;
    } while ((AWB_GetApiMode *)pp_Var2 != &handle->pAWB_GetApiMode);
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
    handle->uDbgLevel = (u8)handle->AwbInputParameter->tAWBDebug->AWB_DEBUG_LEVEL;
}

static void pAWB_SetDebugParam(cam_awb_handle_t *handle)
{
    handle->uDbgLevel = (u8)handle->AwbInputParameter->tAWBDebug->AWB_DEBUG_LEVEL;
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
    handle->pAWB_ColorTempToGain = pAWB_ColorTempToGain;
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

    handle = CamOsMemCalloc(1,0x1c5c);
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

int AwbRelease(AwbHandle Handle)
{
    cam_awb_handle_t *awb_handle = (cam_awb_handle_t *)Handle;

    if (awb_handle != NULL)
        CamOsMemRelease(awb_handle);
    return 0;
}
