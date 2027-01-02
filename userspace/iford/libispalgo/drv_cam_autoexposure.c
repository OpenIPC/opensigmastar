#include "ispalgo_types.h"
#include "drv_ms_rwcfg.h"
#include "dbg_id.h"
#include "sigma_isp_general.h"
#include "mi_isp_ae_datatype.h"
#include "isp_3a_if.h"
#include "iq_utility.h"
#include "drv_cam_autoexposure.h"
#include "cam_os_wrapper.h"
#include "drv_cam_ae_hdr.h"
#include <math.h>

#define AE_HDR_RATIO(h) AE_GetHdrRatio(h)
#define AE_HDR_RATIO_LUT(h) ((h)->strHDRMLDynamicRatio.ExpoRatio)
#define AE_TV_ROUND 0
#define AE_FABS(x) (((x) < 0) ? -(x) : (x))
#define AE_FNX10(h, f) CAM_OS_MIN(CAM_OS_MAX((f), 10), 220)
#define FNX102AVXBASE(FNx10) (log2(CAM_OS_MAX((FNx10), 1) / 10.0) * 16384 * 2 + 0.5)
#define USEC2TVXBASE(Usec) (log2(CAM_OS_MAX((Usec), 1) / 1000000.0) * -16384 + AE_TV_ROUND)
#define GAIN2SVXBASE(Gain) (log2(CAM_OS_MAX((Gain), 1) * 100.0 / 3200) * 16384)
#define TV2USEC(TVxBASE) (pow(2, -((TVxBASE) / 16384.0)) * 1000000 + 0.5)
#define AVXBASE2FNX10(AVxBASE) ((MS_U32)(pow(2, (AVxBASE) / 32768.0) * 10 + 0.5))
#define SV2GAIN(SVxBASE) (pow(2, (SVxBASE) / 16384.0) * 3.125 / 100 * 1024)

MS_S32 LimitMin(MS_S32 inA, MS_S32 inB);
MS_S32 LimitMax(MS_S32 inA, MS_S32 inB);
MS_S32 LimitMin3(MS_S32 inA, MS_S32 inB, MS_S32 inC);
MS_S32 LimitMax3(MS_S32 inA, MS_S32 inB, MS_S32 inC);
MS_S32 LimitMid3(MS_S32 inA, MS_S32 inB, MS_S32 inC);
MS_S32 pAE_SetManualExpoVeryShort(cam_ae_handle_t *handle, MS_U16 u2FNx10, MS_U32 u4SensorGain, MS_U32 u4ISPGain, MS_U32 u4US);
MS_S32 pAE_GetManualExpoVeryShort(cam_ae_handle_t *handle, MS_U16 *u2FNx10, MS_U32 *u4SensorGain, MS_U32 *u4ISPGain, MS_U32 *u4US);
MS_S32 pAE_SetPlainVeryShortExpTbl(cam_ae_handle_t *handle, AE_EXPO_TBL *pPlainVeryShortExpoTbl, MS_CAM_BOOL bForceReCal);
MS_S32 pAE_GetPlainVeryShortExpTbl(cam_ae_handle_t *handle, AE_EXPO_TBL *pPlainVeryShortExpoTbl);
MS_S32 pAE_SetStabilizerExParam(cam_ae_handle_t *handle, AE_STABILIZEREX_PARAM *StrStbExParam);
MS_S32 pAE_GetStabilizerExParam(cam_ae_handle_t *handle, AE_STABILIZEREX_PARAM *StrStbExParam);
static MS_S32 pAE_CalPvExpoVeryShort(cam_ae_handle_t *handle);
MS_S32 pAE_CalIntpApexVeryShort(cam_ae_handle_t *handle, MS_FLOAT f4BVxBASE, MS_U64 u8TargetEnergy);
MS_S32 pAE_CalApexTblIdxVeryShort(cam_ae_handle_t *handle, AE_CAL_EXPO *pExpo);
static MS_U8 pAE_GetExpTblMaxIdxVeryShort(cam_ae_handle_t *handle);
MS_U32 pAE_GetVeryShortHist(cam_ae_handle_t *handle, MS_U32 *pHist128);
MS_S32 pAE_GetCurVeryShortExpo(cam_ae_handle_t *handle, MS_U16 *u2FNx10, MS_U32 *u4SensorGain, MS_U32 *u4ISPGain, MS_U32 *u4US);
MS_S32 pAE_SetLumaWgtWinParam(cam_ae_handle_t *handle, AE_LUMA_WGT_WIN_TYPE_t *strParam);
MS_S32 pAE_GetLumaWgtWinParam(cam_ae_handle_t *handle, AE_LUMA_WGT_WIN_TYPE_t *strParam);
MS_S32 AE_CalApexSVforHDRVeryShort(cam_ae_handle_t *handle, AE_APEX_EXPO *pOutExpoApex, AE_EXPOVAL *pOutExpo);
MS_S32 AE_CalApexTVforHDRVeryShort(cam_ae_handle_t *handle, AE_APEX_EXPO *pOutExpo);
MS_S32 AE_GetHDRTypeState(cam_ae_handle_t *handle);
MS_S32 AE_GetHDRShareTypeMode(cam_ae_handle_t *handle);
MS_S32 FindArrayMin(MS_S32 *inList, MS_S32 count, MS_S32 *outMinValue, MS_S32 *outMinIndex, MS_S32 minCount, MS_CAM_BOOL bFromHigh);
void GetIntersection(Point2f lineFirstStar, Point2f lineFirstEnd, Point2f lineSecondStar, Point2f lineSecondEnd, Point2f *CrossPoint);
AeHandle AeInit(ISP_DBGBUF_HANDLE CfgHandle, AeInitParam_t *init_param, AeInput_t *input_param, AeOutput_t *output_param);
MS_U32 AE_CombineMultiDevice(cam_ae_handle_t *handle);
MS_S32 DoAe(AeHandle _handle, AeInput_t *input_param, AeOutput_t *output_param);
MS_S32 AeRelease(AeHandle Handle);
static MS_S32 pAE_CalLumY(cam_ae_handle_t *handle);
MS_S32 pAE_GetBV(cam_ae_handle_t *handle);
MS_U32 pAE_GetLV(cam_ae_handle_t *handle);
MS_S32 pAE_ProcessAE(cam_ae_handle_t *handle);
static MS_U32 pAE_StrategyEX_GetToneY(cam_ae_handle_t *handle);
static MS_U32 pAE_StrategyEX_GetCntPcntx10(cam_ae_handle_t *handle);
static MS_U32 pAE_StrategyEX_GetGMBlendRatio(cam_ae_handle_t *handle);
static MS_U32 pAE_StrategyEX_GetSceneTarget(cam_ae_handle_t *handle);
static MS_U32 pAE_StrategyEX_GetSceneDR(cam_ae_handle_t *handle);
static MS_U32 pAE_GetStrategyBTDT(cam_ae_handle_t *handle);
static MS_U32 pAE_GetSceneTarget(cam_ae_handle_t *handle);
static MS_S32 pAE_GetSceneDynamicRange(cam_ae_handle_t *handle);
static MS_U32 pAE_GetToneBalanceTarget(cam_ae_handle_t *handle);
MS_S32 pAE_CalHistogram(cam_ae_handle_t *handle, AE_HIST_SPEC *pHistSpec);
static MS_U32 pAE_CalSortYByPcent(cam_ae_handle_t *handle, MS_U8 idx, MS_CAM_BOOL bFromHigh, MS_U32 u4Pcent);
static MS_S32 pAE_CalPvExpo(cam_ae_handle_t *handle);
static MS_S32 pAE_CalPvExpoShort(cam_ae_handle_t *handle);
MS_S32 pAE_CalSmoothExpo(cam_ae_handle_t *handle);
MS_S32 pAE_CalIntpApex(cam_ae_handle_t *handle, MS_FLOAT f4BVxBASE);
MS_S32 pAE_CalIntpApexShort(cam_ae_handle_t *handle, MS_FLOAT f4BVxBASE, MS_U64 u8TargetEnergy);
MS_S32 pAE_CalApexTblIdx(cam_ae_handle_t *handle, AE_CAL_EXPO *pCalExpoApex);
MS_S32 pAE_CalApexTblIdxShort(cam_ae_handle_t *handle, AE_CAL_EXPO *pCalShortExpoApex);
static MS_S32 pAE_CalApexAuto2(cam_ae_handle_t *handle, MS_U8 Lower, MS_U8 Upper, AE_APEX_EXPO *pOutExpoApex, AE_EXPOVAL *pOutExpo);
static MS_S32 pAE_CalApexAV2(cam_ae_handle_t *handle, MS_U8 Lower, MS_U8 Upper, AE_APEX_EXPO *pOutExpo);
static MS_S32 pAE_CalApexSV2(cam_ae_handle_t *handle, MS_U8 Lower, MS_U8 Upper, AE_APEX_EXPO *pOutExpo);
MS_S32 AE_CalApexSVforHDRShort(cam_ae_handle_t *handle, AE_APEX_EXPO *pOutExpoApex, AE_EXPOVAL *pOutExpo);
static MS_S32 pAE_CalApexTV(cam_ae_handle_t *handle, MS_U8 Lower, MS_U8 Upper, AE_APEX_EXPO *pOutExpo);
MS_S32 AE_CalApexTVforHDRShort(cam_ae_handle_t *handle, AE_APEX_EXPO *pOutExpo);
MS_S32 pAE_DoDeBanding(cam_ae_handle_t *handle, AE_APEX_EXPO *pExpo, AE_EXPOVAL *strExpoVal);
static MS_CAM_BOOL pAE_FurtherLimitOnAperture(cam_ae_handle_t *handle);
static MS_S32 pAE_FindClosestAV(cam_ae_handle_t *handle, MS_S32 i4AV, MS_U8 Mode, MS_U8 Nth);
MS_S32 pAE_LimitMinMax(cam_ae_handle_t *handle, AE_APEX_EXPO *pCurExpo, AE_EXPOVAL *pExpoVal);
MS_S32 AE_ConvertNextExpoToExpoVal(cam_ae_handle_t *handle, AE_APEX_EXPO strCurExpo, AE_EXPOVAL *pExpoVal);
static MS_S32 pAE_SetExposure(cam_ae_handle_t *handle, AE_APEX_EXPO *strCurExpo, AE_EXPOVAL *pExpoVal);
MS_S32 AE_CalNewDGainWithIR(cam_ae_handle_t *handle, MS_U32 dgain);
static MS_U8 pAE_GetExpTblMaxIdx(cam_ae_handle_t *handle);
static MS_U8 pAE_GetExpTblMaxIdxShort(cam_ae_handle_t *handle);
static MS_CAM_BOOL pAE_isConverged(cam_ae_handle_t *handle);
static MS_CAM_BOOL pAE_isReachBoundary(cam_ae_handle_t *handle);
static MS_CAM_BOOL pAE_isStable(cam_ae_handle_t *handle);
static MS_S32 pAE_CheckLinearity(cam_ae_handle_t *handle, AE_APEX_EXPO strPreExpo, AE_APEX_EXPO strCurExpo, MS_U32 u4PreYx10, MS_U32 u4CurYx10);
static MS_CAM_BOOL pAE_CheckTimeBuffer(cam_ae_handle_t *handle);
MS_S32 pAE_SetNthWin(cam_ae_handle_t *handle, MS_S32 idx, AE_WIN win);
MS_S32 pAE_SetEVComp(cam_ae_handle_t *handle, MS_S32 i4EV, MS_U32 u4Grad);
MS_S32 pAE_GetEVComp(cam_ae_handle_t *handle, MS_S32 *i4EV, MS_U32 *u4Grad);
MS_S32 pAE_SetExpMode(cam_ae_handle_t *handle, AE_EXP_MODE mode);
MS_S32 pAE_GetExpMode(cam_ae_handle_t *handle, AE_EXP_MODE *mode);
MS_S32 pAE_SetManualExpo(cam_ae_handle_t *handle, MS_U16 u2FNx10, MS_U32 u4SensorGain, MS_U32 u4ISPGain, MS_U32 u4US);
MS_S32 pAE_GetManualExpo(cam_ae_handle_t *handle, MS_U16 *u2FNx10, MS_U32 *u4SensorGain, MS_U32 *u4ISPGain, MS_U32 *u4US);
MS_S32 pAE_SetManualExpoShort(cam_ae_handle_t *handle, MS_U16 u2FNx10, MS_U32 u4SensorGain, MS_U32 u4ISPGain, MS_U32 u4US);
MS_S32 pAE_GetManualExpoShort(cam_ae_handle_t *handle, MS_U16 *u2FNx10, MS_U32 *u4SensorGain, MS_U32 *u4ISPGain, MS_U32 *u4US);
MS_S32 pAE_Pause(cam_ae_handle_t *handle);
MS_S32 pAE_Resume(cam_ae_handle_t *handle);
MS_S32 pAE_GetSMState(cam_ae_handle_t *handle);
MS_S32 pAE_SetTarget(cam_ae_handle_t *handle, INTP_LUT *target);
MS_S32 pAE_GetTarget(cam_ae_handle_t *handle, INTP_LUT *target);
MS_S32 pAE_SetConvergeThd(cam_ae_handle_t *handle, MS_U32 Inthd, MS_U32 Outthd);
MS_S32 pAE_GetConvergeThd(cam_ae_handle_t *handle, MS_U32 *Inthd, MS_U32 *Outthd);
MS_S32 pAE_SetConvergeSpeed(cam_ae_handle_t *handle, MS_U32 *speed_X, MS_U32 *speed_Y);
MS_S32 pAE_GetConvergeSpeed(cam_ae_handle_t *handle, MS_U32 *speed_X, MS_U32 *speed_Y);
MS_S32 pAE_SetMinMaxShutterUS(cam_ae_handle_t *handle, MS_U32 u4MinShutterUS, MS_U32 u4MaxShutterUS);
MS_S32 pAE_GetMinMaxShutterUS(cam_ae_handle_t *handle, MS_U32 *u4MinShutterUS, MS_U32 *u4MaxShutterUS);
MS_S32 pAE_SetMinMaxAperture(cam_ae_handle_t *handle, MS_U16 u2MinAperture, MS_U16 u2MaxAperture);
MS_S32 pAE_GetMinMaxAperture(cam_ae_handle_t *handle, MS_U16 *u2MinAperture, MS_U16 *u2MaxAperture);
MS_S32 pAE_SetMaxGains(cam_ae_handle_t *handle, MS_U32 u4MaxISPGain, MS_U32 u4MaxSensorGain);
MS_S32 pAE_GetMaxGains(cam_ae_handle_t *handle, MS_U32 *u4MaxISPGain, MS_U32 *u4MaxSensorGain);
MS_S32 pAE_SetMinGains(cam_ae_handle_t *handle, MS_U32 u4MinISPGain, MS_U32 u4MinSensorGain);
MS_S32 pAE_GetMinGains(cam_ae_handle_t *handle, MS_U32 *u4MinISPGain, MS_U32 *u4MinSensorGain);
MS_S32 pAE_SetPlainExpTbl(cam_ae_handle_t *handle, AE_EXPO_TBL *pPlainLongExpoTbl, MS_CAM_BOOL bForceReCal);
MS_S32 pAE_SetPlainShortExpTbl(cam_ae_handle_t *handle, AE_EXPO_TBL *pPlainShortExpoTbl, MS_CAM_BOOL bForceReCal);
MS_S32 pAE_GetPlainExpTbl(cam_ae_handle_t *handle, AE_EXPO_TBL *pPlainLongExpoTbl);
MS_S32 pAE_GetPlainShortExpTbl(cam_ae_handle_t *handle, AE_EXPO_TBL *pPlainShortExpoTbl);
MS_S32 pAE_SetAEWinWgtType(cam_ae_handle_t *handle, AE_WIN_WGT wght);
MS_S32 pAE_GetAEWinWgtType(cam_ae_handle_t *handle, AE_WIN_WGT *wght);
MS_S32 pAE_SetAEWinWgtTbl(cam_ae_handle_t *handle, MS_U8 *pAverageWghtTbl, MS_U8 *pCenterWghtTbl, MS_U8 *pSpotWghtTbl);
MS_S32 pAE_GetAEWinWgtTbl(cam_ae_handle_t *handle, MS_U8 *pAverageWghtTbl, MS_U8 *pCenterWghtTbl, MS_U8 *pSpotWghtTbl);
MS_S32 pAE_SetFlicker(cam_ae_handle_t *handle, AE_BANDING bs);
MS_S32 pAE_GetFlicker(cam_ae_handle_t *handle, AE_BANDING *bs);
MS_S32 pAE_SetFlickerMode(cam_ae_handle_t *handle, AE_FLICKER_MODE mode);
MS_S32 pAE_GetFlickerMode(cam_ae_handle_t *handle, AE_FLICKER_MODE *mode);
MS_S32 pAE_SetFlickerModeEX(cam_ae_handle_t *handle, AE_FLICKER_DETECT_TYPE_t *strParam);
MS_S32 pAE_GetFlickerModeEX(cam_ae_handle_t *handle, AE_FLICKER_DETECT_TYPE_t *strParam);
MS_S32 pAE_SetAEStrategy(cam_ae_handle_t *handle, AE_STRATEGY_PARAM *strParam);
MS_S32 pAE_GetAEStrategy(cam_ae_handle_t *handle, AE_STRATEGY_PARAM *strParam);
MS_S32 pAE_SetAEStrategyEX(cam_ae_handle_t *handle, AE_STRATEGYEX_MI_PARAM *strParam);
MS_S32 pAE_SetAEStrategyEX_ADV(cam_ae_handle_t *handle, AE_STRATEGYEX_ADV_MI_PARAM *strParam);
MS_S32 pAE_GetAEStrategyEX(cam_ae_handle_t *handle, AE_STRATEGYEX_MI_PARAM *strParam);
MS_S32 pAE_GetAEStrategyEX_ADV(cam_ae_handle_t *handle, AE_STRATEGYEX_ADV_MI_PARAM *strParam);
MS_S32 pAE_SetRGBIRAE(cam_ae_handle_t *handle, AE_RGBIR_AE *strParam);
MS_S32 pAE_GetRGBIRAE(cam_ae_handle_t *handle, AE_RGBIR_AE *strParam);
MS_S32 pAE_SetAeHdrRatio(cam_ae_handle_t *handle, AE_HDR_TYPE *AeHdr);
MS_S32 pAE_GetAeHdrRatio(cam_ae_handle_t *handle, AE_HDR_TYPE *AeHdr);
MS_U32 pAE_GetLumY(cam_ae_handle_t *handle);
MS_U32 pAE_GetAvgY(cam_ae_handle_t *handle);
MS_U32 pAE_GetHist(cam_ae_handle_t *handle, MS_U32 *pHist128);
MS_U32 pAE_GetShortHist(cam_ae_handle_t *handle, MS_U32 *pHist128);
MS_U32 pAE_GetCurLV(cam_ae_handle_t *handle);
MS_S32 pAE_GetCurBV(cam_ae_handle_t *handle);
MS_S32 pAE_GetCurExpo(cam_ae_handle_t *handle, MS_U16 *u2FNx10, MS_U32 *u4SensorGain, MS_U32 *u4ISPGain, MS_U32 *u4US);
MS_S32 pAE_GetCurShortExpo(cam_ae_handle_t *handle, MS_U16 *u2FNx10, MS_U32 *u4SensorGain, MS_U32 *u4ISPGain, MS_U32 *u4US);
MS_S32 pAE_SetStabilizerParam(cam_ae_handle_t *handle, AE_STABILIZER_PARAM *StrStbParam);
MS_S32 pAE_GetStabilizerParam(cam_ae_handle_t *handle, AE_STABILIZER_PARAM *StrStbParam);
MS_S32 pAE_SetLumaWgtParam(cam_ae_handle_t *handle, AE_LUMA_WGT_TYPE_t *strParam);
MS_S32 pAE_GetLumaWgtParam(cam_ae_handle_t *handle, AE_LUMA_WGT_TYPE_t *strParam);
MS_S32 pAE_SetPowerLineParam(cam_ae_handle_t *handle, AE_POWERLINE_FLICKER_PARAM *StrPLParam);
MS_S32 pAE_GetPowerLineParam(cam_ae_handle_t *handle, AE_POWERLINE_FLICKER_PARAM *StrPLParam);
MS_S32 pAE_GetPowerLineInfo(cam_ae_handle_t *handle, AE_POWERLINE_FLICKER_INFO *StrPLInfo);
MS_S32 pAE_GetVersionInfo(cam_ae_handle_t *handle, AE_VERSION_INFO_TYPE_t *strAeVerInfo);
MS_S32 pAE_SetDayNightDetectionParam(cam_ae_handle_t *handle, AE_DAYNIGHT_DETECTION_PARAM *StrDNDetectParam);
MS_S32 pAE_GetDayNightDetectionParam(cam_ae_handle_t *handle, AE_DAYNIGHT_DETECTION_PARAM *StrDNDetectParam);
MS_S32 AE_FlickerFrequencyDetect_RunTimeMode(cam_ae_handle_t *handle);
void AE_InitFuncPtr(cam_ae_handle_t *handle);
void AE_InitParameters(cam_ae_handle_t *handle);
void AE_InitBV(cam_ae_handle_t *handle);
MS_S32 AE_GetParamFromCfg(cam_ae_handle_t *handle);
MS_S32 AE_Plain2Apex(AE_EV_CONVERSION *pConv);
MS_S32 AE_Apex2Plain(AE_EV_CONV *pConv);
MS_S32 AE_ConversionExpoTbl(AE_APEX_EXPOTBL *pApexTbl, AE_EXPO_TBL *pPlainTbl);
MS_S32 AE_MotionDetection(cam_ae_handle_t *handle);
MS_S32 AE_ProcessAPI(cam_ae_handle_t *handle);
MS_U32 AE_FindHistInfo(cam_ae_handle_t *handle);
MS_U32 AE_FindIRHistInfo(cam_ae_handle_t *handle);
MS_S32 AeInitParamConversion(AeHandle Handle, AeInitParam_t *init_param);
MS_S32 AE_CalRGBIRTargetwithSmooth(cam_ae_handle_t *handle);
MS_S32 AE_FlickerFrequencyDetect(cam_ae_handle_t *handle);

MS_S32 LimitMin(MS_S32 inA, MS_S32 inB)
{
    return (inA < inB) ? inA : inB;
}

MS_S32 LimitMax(MS_S32 inA, MS_S32 inB)
{
    return (inA > inB) ? inA : inB;
}

MS_S32 LimitMin3(MS_S32 inA, MS_S32 inB, MS_S32 inC)
{
    return LimitMin((inA < inB) ? inA : inB, inC);
}

MS_S32 LimitMax3(MS_S32 inA, MS_S32 inB, MS_S32 inC)
{
    return LimitMax((inA > inB) ? inA : inB, inC);
}

MS_S32 LimitMid3(MS_S32 inA, MS_S32 inB, MS_S32 inC)
{
    MS_S32 t;

    if (inA > inB)
    {
        t = inA;
        inA = inB;
        inB = t;
    }
    if (inA < inC)
        inA = inC;
    if (inA >= inB)
        inA = inB;
    return inA;
}

MS_S32 FindArrayMin(MS_S32 *inList, MS_S32 count, MS_S32 *outMinValue, MS_S32 *outMinIndex, MS_S32 minCount, MS_CAM_BOOL bFromHigh)
{
    MS_U8 bMinValid;
    MS_S32 i;
    MS_S32 j;
    MS_S32 k;
    MS_S32 idx;

    for (i = 0; i < minCount; i++)
    {
        outMinValue[i] = 0x7FFF;
        outMinIndex[i] = 0;
    }

    for (i = 0; i < minCount; i++)
    {
        for (j = 0; j < count; j++)
        {
            idx = bFromHigh ? (count - 1 - j) : j;
            if (inList[idx] < outMinValue[i])
            {
                bMinValid = 1;
                for (k = 0; k < minCount; k++)
                {
                    if (inList[idx] == outMinValue[k] && idx == outMinIndex[k])
                    {
                        bMinValid = 0;
                        break;
                    }
                }
                if (bMinValid)
                {
                    outMinValue[i] = inList[idx];
                    outMinIndex[i] = idx;
                }
            }
        }
    }
    return 0;
}

void GetIntersection(Point2f lineFirstStar, Point2f lineFirstEnd, Point2f lineSecondStar, Point2f lineSecondEnd, Point2f *CrossPoint)
{
    float m1 = 0;
    float m2 = 0;
    int state = 0;

    if (lineFirstStar.x != lineFirstEnd.x)
    {
        m1 = (lineFirstEnd.y - lineFirstStar.y) / (lineFirstEnd.x - lineFirstStar.x);
        state |= 1;
    }
    if (lineSecondStar.x != lineSecondEnd.x)
    {
        m2 = (lineSecondEnd.y - lineSecondStar.y) / (lineSecondEnd.x - lineSecondStar.x);
        state |= 2;
    }

    switch (state)
    {
        case 0:
            CrossPoint->x = 0;
            CrossPoint->y = 0;
            break;
        case 1:
            CrossPoint->x = lineSecondStar.x;
            CrossPoint->y = lineFirstStar.y - (lineFirstStar.x - lineSecondStar.x) * m1;
            break;
        case 2:
            CrossPoint->x = lineFirstStar.x;
            CrossPoint->y = lineSecondStar.y - (lineSecondStar.x - lineFirstStar.x) * m2;
            break;
        case 3:
            if (m1 == m2)
            {
                CrossPoint->x = 0;
                CrossPoint->y = 0;
            }
            else
            {
                CrossPoint->x = (m1 * lineFirstStar.x - m2 * lineSecondStar.x - lineFirstStar.y + lineSecondStar.y) / (m1 - m2);
                CrossPoint->y = m1 * (CrossPoint->x - lineFirstStar.x) + lineFirstStar.y;
            }
            break;
    }
}

AeHandle AeInit(ISP_DBGBUF_HANDLE CfgHandle, AeInitParam_t *init_param, AeInput_t *input_param, AeOutput_t *output_param)
{
    MS_U16 i;
    AE_WIN win0, win1;
    cam_ae_handle_t *handle = (cam_ae_handle_t *)CamOsMemCalloc(1, sizeof(cam_ae_handle_t));

    if (handle == NULL)
    {
        CamOsPrintf("[%s] alloc buffer fail!! \n", __FUNCTION__);
        return NULL;
    }

    handle->AeInitParameter = init_param;
    handle->AeInputParameter = input_param;
    handle->AeOutputParameter = output_param;
    handle->isp_dbg_buf_handle = CfgHandle;

    AE_InitFuncPtr(handle);
    AE_InitParameters(handle);

    handle->strPlainLongExpo.u4HWSensorMinUS = handle->AeInitParameter->shutter_min;
    handle->strPlainLongExpo.u4HWSensorMaxUS = handle->AeInitParameter->shutter_max;
    handle->strPlainLongExpo.u4HWSensorMinGain = handle->AeInitParameter->sensor_gain_min;
    handle->strPlainLongExpo.u4HWSensorMaxGain = handle->AeInitParameter->sensor_gain_max;
    handle->strPlainLongExpo.u4HWISPMaxGain = handle->AeInitParameter->isp_gain_max;
    handle->strPlainLongExpo.u4HWSensorShutterStepNS = handle->AeInitParameter->shutter_step;

    handle->strPlainShortExpo.u4HWSensorMinUS = handle->AeInitParameter->shutterHDRShort_min;
    handle->strPlainShortExpo.u4HWSensorMaxUS = handle->AeInitParameter->shutterHDRShort_max;
    handle->strPlainShortExpo.u4HWSensorMinGain = handle->AeInitParameter->sensor_gainHDRShort_min;
    handle->strPlainShortExpo.u4HWSensorMaxGain = handle->AeInitParameter->sensor_gainHDRShort_max;
    handle->strPlainShortExpo.u4HWISPMaxGain = handle->AeInitParameter->isp_gain_max;
    handle->strPlainShortExpo.u4HWSensorShutterStepNS = handle->AeInitParameter->shutterHDRShort_step;

    handle->AeInputParameter->CurFPS = handle->AeInitParameter->fps;
    handle->AeOutputParameter->DebandFPS = handle->AeInitParameter->fps;
    handle->u4CurFPS = handle->AeInitParameter->fps;
    handle->u4DebandFPS = handle->AeInitParameter->fps;

    CamOsPrintf("[%10s] FPS (Init, Input, Output, Cur, Deband) = (%5u,%5u,%5u,%5u,%5u)\n", __FUNCTION__, handle->AeInitParameter->fps, handle->AeInputParameter->CurFPS,
                handle->AeOutputParameter->DebandFPS, handle->u4CurFPS, handle->u4DebandFPS);
    CamOsPrintf("[%10s] HW Sensor Gain = (%4u,%7u,%4u,%7u)\n", __FUNCTION__, handle->strPlainLongExpo.u4HWSensorMinGain, handle->strPlainLongExpo.u4HWSensorMaxGain,
                handle->strPlainShortExpo.u4HWSensorMinGain, handle->strPlainShortExpo.u4HWSensorMaxGain);
    CamOsPrintf("[%10s] HW     Shutter = (%4u,%7u,%4u,%7u)\n", __FUNCTION__, handle->strPlainLongExpo.u4HWSensorMinUS, handle->strPlainLongExpo.u4HWSensorMaxUS,
                handle->strPlainShortExpo.u4HWSensorMinUS, handle->strPlainShortExpo.u4HWSensorMaxUS);
    CamOsPrintf("[%10s]       Use AE Long Histogram =  Enable [Valid]\n", __FUNCTION__);
    CamOsPrintf("[%10s]      Use AE Short Histogram =  Enable [Valid]\n", __FUNCTION__);
    CamOsPrintf("[%10s] Use AE Very Short Histogram = Disable [Invalid]\n", __FUNCTION__);

    win0.u4RatioX = 1024;
    win0.u4RatioY = 1024;
    win0.i4CenterOffsetX = 0;
    win0.i4CenterOffsetY = 0;
    win0.u2NumX = handle->strAEStat.strWins[0].NumX;
    win0.u2NumY = handle->strAEStat.strWins[0].NumY;

    win1.u4RatioX = 409;
    win1.u4RatioY = 409;
    win1.i4CenterOffsetX = 0;
    win1.i4CenterOffsetY = 0;
    win1.u2NumX = handle->strAEStat.strWins[1].NumX;
    win1.u2NumY = handle->strAEStat.strWins[1].NumY;

    for (i = 0; i < 2; i++)
    {
        MS_S32 NumTotal = handle->strAEStat.strWins[i].NumX * handle->strAEStat.strWins[i].NumY;

        if (handle->strAEStat.strWins[i].pBlockCnt)
        {
            CamOsMemRelease(handle->strAEStat.strWins[i].pBlockCnt);
            handle->strAEStat.strWins[i].pBlockCnt = NULL;
        }
        if (handle->strAEStat.strWins[i].pLumYSum)
        {
            CamOsMemRelease(handle->strAEStat.strWins[i].pLumYSum);
            handle->strAEStat.strWins[i].pLumYSum = NULL;
        }
        if (handle->strAEStat.strWins[i].pLumYx10)
        {
            CamOsMemRelease(handle->strAEStat.strWins[i].pLumYx10);
            handle->strAEStat.strWins[i].pLumYx10 = NULL;
        }
        if (handle->strAEStat.strWins[i].pSortedLumYx10)
        {
            CamOsMemRelease(handle->strAEStat.strWins[i].pSortedLumYx10);
            handle->strAEStat.strWins[i].pSortedLumYx10 = NULL;
        }

        handle->strAEStat.strWins[i].pBlockCnt = (MS_U32 *)CamOsMemCalloc(NumTotal, sizeof(MS_U32));
        handle->strAEStat.strWins[i].pLumYSum = (MS_U32 *)CamOsMemCalloc(NumTotal, sizeof(MS_U32));
        handle->strAEStat.strWins[i].pLumYx10 = (MS_U32 *)CamOsMemCalloc(NumTotal, sizeof(MS_U32));
        handle->strAEStat.strWins[i].pSortedLumYx10 = (MS_U32 *)CamOsMemCalloc(NumTotal, sizeof(MS_U32));

        if (!handle->strAEStat.strWins[i].pBlockCnt || !handle->strAEStat.strWins[i].pLumYSum || !handle->strAEStat.strWins[i].pLumYx10 || !handle->strAEStat.strWins[i].pSortedLumYx10)
        {
            CamOsPrintf("[%s] alloc buffer fail!! \n", __FUNCTION__);
            AeRelease(handle);
            return NULL;
        }
    }

    handle->pAE_SetNthWin(handle, 0, win0);
    handle->pAE_SetNthWin(handle, 1, win1);

    handle->strPlainLongExpo.u2Fnx10 = handle->AeInitParameter->FNx10;
    handle->strPlainLongExpo.u4SensorGain = handle->AeInitParameter->sensor_gain;
    handle->strPlainLongExpo.u4ISPGain = handle->AeInitParameter->isp_gain;
    handle->strPlainLongExpo.u4SensorUSec = handle->AeInitParameter->shutter;

    handle->strPlainShortExpo.u2Fnx10 = handle->AeInitParameter->FNx10;
    handle->strPlainShortExpo.u4SensorGain = handle->AeInitParameter->sensor_gain;
    handle->strPlainShortExpo.u4ISPGain = handle->AeInitParameter->isp_gain;
    handle->strPlainShortExpo.u4SensorUSec = handle->AeInitParameter->shutter / 10;

    if (handle->bOneShotCur == MS_FALSE)
        handle->strPlainLongExpo.u2Fnx10 = CAM_OS_MIN(CAM_OS_MAX(handle->strPlainLongExpo.u2Fnx10, handle->strPlainLongExpo.u2HWMinAperture), handle->strPlainLongExpo.u2HWMaxAperture);
    handle->strPlainLongExpo.u4ISPGain = CAM_OS_MIN(CAM_OS_MAX(handle->strPlainLongExpo.u4ISPGain, handle->strPlainLongExpo.u4MinISPGain), handle->strPlainLongExpo.u4HWISPMaxGain);
    handle->strPlainLongExpo.u4SensorGain = CAM_OS_MIN(CAM_OS_MAX(handle->strPlainLongExpo.u4SensorGain, handle->strPlainLongExpo.u4HWSensorMinGain), handle->strPlainLongExpo.u4HWSensorMaxGain);
    handle->strPlainLongExpo.u4SensorUSec = CAM_OS_MIN(CAM_OS_MAX(handle->strPlainLongExpo.u4SensorUSec, handle->strPlainLongExpo.u4HWSensorMinUS), handle->strPlainLongExpo.u4HWSensorMaxUS);

    if (handle->bOneShotCur == MS_FALSE)
        handle->strPlainShortExpo.u2Fnx10 = CAM_OS_MIN(CAM_OS_MAX(handle->strPlainShortExpo.u2Fnx10, handle->strPlainShortExpo.u2HWMinAperture), handle->strPlainShortExpo.u2HWMaxAperture);
    handle->strPlainShortExpo.u4ISPGain = CAM_OS_MIN(CAM_OS_MAX(handle->strPlainShortExpo.u4ISPGain, handle->strPlainShortExpo.u4MinISPGain), handle->strPlainShortExpo.u4HWISPMaxGain);
    handle->strPlainShortExpo.u4SensorGain = CAM_OS_MIN(CAM_OS_MAX(handle->strPlainShortExpo.u4SensorGain, handle->strPlainShortExpo.u4HWSensorMinGain), handle->strPlainShortExpo.u4HWSensorMaxGain);
    handle->strPlainShortExpo.u4SensorUSec = CAM_OS_MIN(CAM_OS_MAX(handle->strPlainShortExpo.u4SensorUSec, handle->strPlainShortExpo.u4HWSensorMinUS), handle->strPlainShortExpo.u4HWSensorMaxUS);

    AE_InitBV(handle);

    handle->AeOutputParameter->Change = 1;
    handle->AeOutputParameter->FNx10 = handle->strPlainLongExpo.u2Fnx10;
    handle->AeOutputParameter->IspGain = handle->strPlainLongExpo.u4ISPGain;
    handle->AeOutputParameter->SensorGain = handle->strPlainLongExpo.u4SensorGain;
    handle->AeOutputParameter->Shutter = handle->strPlainLongExpo.u4SensorUSec;
    handle->AeOutputParameter->IspGainHDR = handle->strPlainShortExpo.u4ISPGain;
    handle->AeOutputParameter->SensorGainHDR = handle->strPlainShortExpo.u4SensorGain;
    handle->AeOutputParameter->ShutterHDR = handle->strPlainShortExpo.u4SensorUSec;
    handle->AeOutputParameter->i4BVx16384 = handle->strApexCurExpo.f4BVxBASE;
    handle->AeOutputParameter->CurYx10 = handle->u4CurYx10[0][handle->uCurYSyncIdx];
    handle->AeOutputParameter->AvgYx10 = handle->u4AvgYx10[0];
    handle->AeOutputParameter->SceneTargetx10 = handle->u4SceneTargetx10;
    handle->AeOutputParameter->IsStable = handle->bStable;
    handle->AeOutputParameter->HistMaxY = handle->uRGBHistMaxY;
    handle->AeOutputParameter->AeHdr_Num_BV[0] = AE_HDR_RATIO_LUT(handle).u2NumOfPoints;
    for (i = 1; i < 17; i++)
    {
        handle->AeOutputParameter->AeHdr_Num_BV[i] = AE_HDR_RATIO_LUT(handle).i4X[i - 1];
    }

    CamOsPrintf("[%-8s] --> Calculation mode = %s\r\n", __FUNCTION__, "FLOAT");
    CamOsPrintf("[%10s] --> Change  : %6u,    CurYx10 : %6u, CurY1x10 : %6u   , Targetx10 : %6u, BVx16384 : %6d, FNx10 : %3hu, DG: %6u, AG: %6u, ST: %6u us, ST Step: %6u ns, Short ==> , DG: %6u, AG: %6u, ST: %6u us, ST Step: %6u ns\n\n",
                __FUNCTION__, handle->AeOutputParameter->Change, handle->AeOutputParameter->CurYx10, handle->AeOutputParameter->CurY1x10,
                handle->AeOutputParameter->SceneTargetx10, handle->AeOutputParameter->i4BVx16384, handle->AeOutputParameter->FNx10,
                handle->AeOutputParameter->IspGain, handle->AeOutputParameter->SensorGain, handle->AeOutputParameter->Shutter,
                handle->strPlainLongExpo.u4HWSensorShutterStepNS, handle->AeOutputParameter->IspGainHDR, handle->AeOutputParameter->SensorGainHDR,
                handle->AeOutputParameter->ShutterHDR, handle->strPlainShortExpo.u4HWSensorShutterStepNS);

    return handle;
}

MS_U32 AE_CombineMultiDevice(cam_ae_handle_t *handle)
{
    AeInput_t *pInput = handle->AeInputParameter;
    MS_U8 uNum = pInput->nTotalStatsNum;
    MS_U8 uBlkX = pInput->AvgBlkX;
    MS_U8 uBlkY = pInput->AvgBlkY;
    MS_U32 u4Offset = pInput->nNextStatsOffset;
    MS_U8 YTbl[256];
    MS_U8 x, y, i;
    MS_U16 u2Idx;
    MS_S32 s4Sum;

    if ((uNum < 2) || (uNum > 8) || (uBlkX * uNum > sizeof(YTbl)))
        return 0;

    for (y = 0, u2Idx = 0; y < uBlkY; y++, u2Idx += uBlkX)
    {
        for (x = 0; x < uBlkX; x++)
        {
            for (i = 0; i < uNum; i++)
                YTbl[i * uBlkX + x] = ((ISPAESample_t *)((MS_U8 *)&pInput->avgs[u2Idx + x] + i * u4Offset))->y;
        }

        for (x = 0; x < uBlkX; x++)
        {
            s4Sum = 0;
            for (i = 0; i < uNum; i++)
                s4Sum += YTbl[x * uNum + i];
            s4Sum /= uNum;
            pInput->avgs[u2Idx + x].y = (s4Sum > 255) ? 255 : s4Sum;
        }
    }

    return 0;
}

static const char *AE_HdrModeName(MS_U32 u4Mode)
{
    static const char *const szNames[] = {"Disable", "Separate Gain & Shutter", "Share Gain, Separate Shutter", "Separate Gain, Share Shutter", "Separate Gain & Shutter for 3 frame"};

    return (u4Mode < 5) ? szNames[u4Mode] : "Unknown";
}

MS_S32 DoAe(AeHandle _handle, AeInput_t *input_param, AeOutput_t *output_param)
{
    AE_WIN win[2];
    MS_S32 rc;
    MS_CAM_BOOL bEnableAE;
    MS_U8 i;
    MS_U64 nRemainder = 0;
    cam_ae_handle_t *handle = (cam_ae_handle_t *)_handle;

    handle->AeInputParameter = input_param;
    handle->AeOutputParameter = output_param;
    handle->eHDRMode = handle->AeInputParameter->HDRMode;
    AE_CombineMultiDevice(handle);

    if (handle->SyncFrameCnt == 0)
        CamOsPrintf("[%10s] Frame Counts = %7d - HDR mode = %s(%hhu)\n", __FUNCTION__, handle->SyncFrameCnt + 1, AE_HdrModeName(handle->eHDRMode), handle->eHDRMode);

    if (handle->AeInputParameter->AvgBlkX != 128 || handle->AeInputParameter->AvgBlkY != 90)
    {
        win[0].u4RatioX = 1024;
        win[0].u4RatioY = 1024;
        win[0].i4CenterOffsetX = 0;
        win[0].i4CenterOffsetY = 0;
        win[0].u2NumX = handle->strAEStat.strWins[0].NumX;
        win[0].u2NumY = handle->strAEStat.strWins[0].NumY;

        win[1].u4RatioX = 409;
        win[1].u4RatioY = 409;
        win[1].i4CenterOffsetX = 0;
        win[1].i4CenterOffsetY = 0;
        win[1].u2NumX = handle->strAEStat.strWins[1].NumX;
        win[1].u2NumY = handle->strAEStat.strWins[1].NumY;

        handle->pAE_SetNthWin(handle, 0, win[0]);
        handle->pAE_SetNthWin(handle, 1, win[1]);
    }

    handle->strPlainLongExpo.u4ISPGain = handle->AeInputParameter->IspGain;
    handle->strPlainLongExpo.u4SensorGain = handle->AeInputParameter->SensorGain;
    handle->strPlainLongExpo.u4SensorUSec = handle->AeInputParameter->Shutter;
    handle->strPlainLongExpo.u2Fnx10 = AE_FNX10(handle, handle->AeInputParameter->FNx10);
    handle->strPlainShortExpo.u4ISPGain = handle->AeInputParameter->IspGainHDR;
    handle->strPlainShortExpo.u4SensorGain = handle->AeInputParameter->SensorGainHDR;
    handle->strPlainShortExpo.u4SensorUSec = handle->AeInputParameter->ShutterHDR;
    handle->strPlainShortExpo.u2Fnx10 = AE_FNX10(handle, handle->AeInputParameter->FNx10);

    handle->strPlainLongExpo.u4PrevSensorGain = handle->AeInputParameter->SensorGain;
    handle->strPlainLongExpo.u4PrevISPGain = handle->AeInputParameter->IspGain;
    handle->strPlainLongExpo.u4PrevSensorUSec = handle->AeInputParameter->Shutter;
    handle->strPlainLongExpo.u2PrevFnx10 = AE_FNX10(handle, handle->AeInputParameter->FNx10);
    handle->strPlainLongExpo.u8PrevTotalEnergy = CamOsMathDivU64((MS_U64)handle->AeInputParameter->SensorGain * handle->AeInputParameter->IspGain
                                                                 * handle->AeInputParameter->Shutter,
                                                                 (MS_U64)AE_FNX10(handle, handle->AeInputParameter->FNx10) * AE_FNX10(handle, handle->AeInputParameter->FNx10),
                                                                 &nRemainder);

    handle->strPlainShortExpo.u4PrevSensorGain = handle->AeInputParameter->SensorGainHDR;
    handle->strPlainShortExpo.u4PrevISPGain = handle->AeInputParameter->IspGainHDR;
    handle->strPlainShortExpo.u4PrevSensorUSec = handle->AeInputParameter->ShutterHDR;
    handle->strPlainShortExpo.u2PrevFnx10 = AE_FNX10(handle, handle->AeInputParameter->FNx10);
    handle->strPlainShortExpo.u8PrevTotalEnergy = CamOsMathDivU64((MS_U64)handle->AeInputParameter->SensorGainHDR * handle->AeInputParameter->IspGainHDR
                                                                  * handle->AeInputParameter->ShutterHDR,
                                                                  (MS_U64)AE_FNX10(handle, handle->AeInputParameter->FNx10) * AE_FNX10(handle, handle->AeInputParameter->FNx10),
                                                                  &nRemainder);

    handle->u4SensorDelayFrame = CAM_OS_MAX(handle->AeInputParameter->u32SensorDelayValidStatsFrame, 1);
    if (handle->SyncFrameCnt == 0)
        CamOsPrintf("[%10s]      Sensor delay frame cnt = %2u\n", __FUNCTION__, handle->u4SensorDelayFrame);

    handle->u4CurFPS = (handle->AeInputParameter->CurFPS >= 3000) ? handle->AeInputParameter->CurFPS
                                                                 : handle->AeInputParameter->CurFPS * 1000;

    if (handle->SyncFrameCnt == 0)
        CamOsPrintf("[%10s] FPS (Input, Output, Cur, Deband) = (%5u,%5u,%5u,%5u)\n", __FUNCTION__, handle->AeInputParameter->CurFPS, handle->AeOutputParameter->DebandFPS,
                    handle->u4CurFPS, handle->u4DebandFPS);

    bEnableAE = handle->AeInputParameter->tAEDebug->AE_DEBUG_ENABLE_AE;
    handle->u2DbgLevel = handle->AeInputParameter->tAEDebug->AE_DEBUG_LEVEL;

    if (handle->SyncFrameCnt == 0)
        AE_InitBV(handle);

    if (handle->bOneShotCtrl == MS_FALSE)
        handle->bOneShotCur = handle->bOneShotPrev;

    AE_ProcessAPI(handle);

    handle->strFlickerEx.bShowMessage = (handle->u2DbgLevel >> 8) & 0x1;
    AE_FlickerFrequencyDetect_RunTimeMode(handle);

    rc = handle->pAE_CalLumY(handle);
    handle->i4CurBV = handle->pAE_GetBV(handle);
    handle->u4Targetx10 = Interp_LUT(handle->strTargetLut, handle->i4CurBV);
    handle->u4CurLVx10 = (handle->i4CurBV * 10 + 8192) / 16384 + 50;

    handle->bStable = handle->pAE_isStable(handle);

    AE_MotionDetection(handle);

    if (rc != 0 && handle->state == AE_SM_CAL && handle->error_cnt < 3)
    {
        handle->error_cnt++;
        CamOsPrintf("[%s] $$$$$$$$ Unreliable stat $$$$$$$$\n", __FUNCTION__);
        return -1;
    }
    handle->error_cnt = 0;

    switch (handle->state)
    {
        case AE_SM_START:
            AE_InitBV(handle);
            handle->bStable = 0;
            handle->bReachBoundary = 0;
            handle->pAE_SetExposure(handle, &handle->strApexCurExpo, &handle->strPlainLongExpo);
            handle->state = AE_SM_CAL;
            break;
        case AE_SM_CAL:
            handle->bAECalDone = MS_FALSE;
            if ((bEnableAE == MS_TRUE) && ((handle->SyncFrameCnt % handle->u4SensorDelayFrame == 0) || (handle->bOneShotCur != MS_TRUE) || (handle->eExpMode == AE_MODE_M)))
            {
                handle->pAE_ProcessAE(handle);
                handle->AeOutputParameter->Change = (handle->pAE_isConverged(handle) == MS_FALSE)
                                                    || ((handle->bForceReCal != MS_FALSE) && (handle->bOneShotCur != MS_TRUE));
                if (handle->bForceReCal == MS_TRUE)
                    handle->bForceReCal = MS_FALSE;
            }
            handle->bAECalDone = MS_TRUE;
            break;
        case AE_SM_RESUME:
            handle->state = AE_SM_CAL;
            break;
        default:
            break;
    }

    handle->SyncFrameCnt++;

    if (handle->eHDRMode == 0)
    {
        handle->strPlainShortExpo.u4ISPGain = handle->strPlainLongExpo.u4ISPGain;
        handle->strPlainShortExpo.u4SensorGain = handle->strPlainLongExpo.u4SensorGain;
        handle->strPlainShortExpo.u4SensorUSec = handle->strPlainLongExpo.u4SensorUSec;
    }

    handle->AeOutputParameter->IspGain = handle->strPlainLongExpo.u4ISPGain;
    handle->AeOutputParameter->SensorGain = handle->strPlainLongExpo.u4SensorGain;
    handle->AeOutputParameter->Shutter = handle->strPlainLongExpo.u4SensorUSec;
    handle->AeOutputParameter->FNx10 = AE_FNX10(handle, handle->strPlainLongExpo.u2Fnx10);
    handle->AeOutputParameter->IspGainHDR = handle->strPlainShortExpo.u4ISPGain;
    handle->AeOutputParameter->SensorGainHDR = handle->strPlainShortExpo.u4SensorGain;
    handle->AeOutputParameter->ShutterHDR = handle->strPlainShortExpo.u4SensorUSec;
    handle->AeOutputParameter->i4BVx16384 = handle->i4CurBV;
    handle->AeOutputParameter->CurYx10 = handle->u4CurYx10[0][handle->uCurYSyncIdx];
    handle->AeOutputParameter->AvgYx10 = handle->u4AvgYx10[0];
    handle->AeOutputParameter->CurY1x10 = handle->u4CurYx10[1][0];
    handle->AeOutputParameter->AvgY1x10 = handle->u4AvgYx10[1];
    handle->AeOutputParameter->SceneTargetx10 = handle->u4SceneTargetx10;
    handle->AeOutputParameter->IsStable = handle->bStable;
    handle->AeOutputParameter->IsReachBoundary = handle->bReachBoundary;
    handle->AeOutputParameter->HistMaxY = handle->uRGBHistMaxY;
    handle->AeOutputParameter->DebandFPS = handle->u4DebandFPS;
    handle->AeOutputParameter->GMBlendRatio = handle->strStrategyEx.strInfo.u2GMBlendRatio + 1;

    handle->AeOutputParameter->AeHdr_Num_BV[0] = AE_HDR_RATIO_LUT(handle).u2NumOfPoints;
    for (i = 1; i < 17; i++)
    {
        handle->AeOutputParameter->AeHdr_Num_BV[i] = AE_HDR_RATIO_LUT(handle).i4X[i - 1];
    }

    AE_OutputHdrRatio(handle);

    if (handle->eHDRMode == 0)
    {
        if (handle->u2DbgLevel & 0x40)
        {
            CamOsPrintf("[%8s] - [%7u] --> Change  : %6u,    CurYx10 : %6u, CurY1x10 : %6u   , Targetx10 : %6u, BVx16384 : %6d, FNx10 : %3hu, IspGain : %6u, SensorGain : %6u, Shutter  : %6u us, Step      : %6u ns\n\n",
                        __FUNCTION__, handle->SyncFrameCnt, handle->AeOutputParameter->Change, handle->AeOutputParameter->CurYx10, handle->AeOutputParameter->CurY1x10,
                        handle->AeOutputParameter->SceneTargetx10, handle->AeOutputParameter->i4BVx16384, handle->AeOutputParameter->FNx10,
                        handle->AeOutputParameter->IspGain, handle->AeOutputParameter->SensorGain, handle->AeOutputParameter->Shutter,
                        handle->strPlainLongExpo.u4HWSensorShutterStepNS);
        }
    }
    else if (handle->eHDRMode != 4)
    {
        if (handle->u2DbgLevel & 0x40)
        {
            CamOsPrintf("[%8s] - [%7u] --> Change      : %6u,    CurYx10     : %6u, CurY1x10    : %6u   , Targetx10 : %6u, BVx16384 : %6d, FNx10 : %3hu, IspGain     : %6u, SensorGain     : %6u, Shutter     : %6u us, Step      : %6u ns, IspGain_HDR : %6u, SensorGain_HDR : %6u, Shutter_HDR : %6u us, Step_HDR  : %6u ns, HDR Ratio : %6u, IsHDRRatioChange : %2u, TriggerCnt : %2u\n\n",
                        __FUNCTION__, handle->SyncFrameCnt, handle->AeOutputParameter->Change, handle->AeOutputParameter->CurYx10, handle->AeOutputParameter->CurY1x10,
                        handle->AeOutputParameter->SceneTargetx10, handle->AeOutputParameter->i4BVx16384, handle->AeOutputParameter->FNx10,
                        handle->AeOutputParameter->IspGain, handle->AeOutputParameter->SensorGain, handle->AeOutputParameter->Shutter,
                        handle->strPlainLongExpo.u4HWSensorShutterStepNS,
                        handle->AeOutputParameter->IspGainHDR, handle->AeOutputParameter->SensorGainHDR, handle->AeOutputParameter->ShutterHDR,
                        handle->strPlainShortExpo.u4HWSensorShutterStepNS, handle->AeOutputParameter->HdrRatio,
                        handle->strHDRDynamicRatioInfo.IsHDRRatioChange[0], handle->u4HDRDynamicRatioTriggerCnt[0]);
        }
    }

    return 0;
}

MS_S32 AeRelease(AeHandle Handle)
{
    MS_U8 i;
    cam_ae_handle_t *ae_handle = (cam_ae_handle_t *)Handle;

    if (ae_handle != NULL)
    {
        for (i = 0; i < 2; i++)
        {
            if (ae_handle->strAEStat.strWins[i].pBlockCnt)
            {
                CamOsMemRelease(ae_handle->strAEStat.strWins[i].pBlockCnt);
                ae_handle->strAEStat.strWins[i].pBlockCnt = NULL;
            }
            if (ae_handle->strAEStat.strWins[i].pLumYSum)
            {
                CamOsMemRelease(ae_handle->strAEStat.strWins[i].pLumYSum);
                ae_handle->strAEStat.strWins[i].pLumYSum = NULL;
            }
            if (ae_handle->strAEStat.strWins[i].pLumYx10)
            {
                CamOsMemRelease(ae_handle->strAEStat.strWins[i].pLumYx10);
                ae_handle->strAEStat.strWins[i].pLumYx10 = NULL;
            }
            if (ae_handle->strAEStat.strWins[i].pSortedLumYx10)
            {
                CamOsMemRelease(ae_handle->strAEStat.strWins[i].pSortedLumYx10);
                ae_handle->strAEStat.strWins[i].pSortedLumYx10 = NULL;
            }
        }
        CamOsMemRelease(ae_handle);
    }

    return 0;
}

static MS_S32 pAE_CalLumY(cam_ae_handle_t *handle)
{
    MS_U8 WinIdx, i, j;
    MS_U16 SW_H, SW_W;

    for (WinIdx = 0; WinIdx < 2; WinIdx++)
    {
        memset(handle->strAEStat.strWins[WinIdx].pBlockCnt, 0, handle->strAEStat.strWins[WinIdx].NumX * handle->strAEStat.strWins[WinIdx].NumY * sizeof(MS_U32));
        memset(handle->strAEStat.strWins[WinIdx].pLumYSum, 0, handle->strAEStat.strWins[WinIdx].NumX * handle->strAEStat.strWins[WinIdx].NumY * sizeof(MS_U32));

        if (handle->AeInputParameter->avgs1 == NULL)
            break;
    }

    memset(handle->strAEStat.u2Hist[1], 0, sizeof(handle->strAEStat.u2Hist[1]));
    if (handle->AeInputParameter->hist1 != NULL)
    {
        for (i = 0; i < 128; i++)
        {
            handle->strAEStat.u2Hist[1][i] = handle->AeInputParameter->hist1->u2HistY[i];
            if (handle->u2DbgLevel & 0x400)
                CamOsPrintf("[%s][Frame = %6u]  Long Hist[%3hhu] = %5hu\n", __FUNCTION__, handle->SyncFrameCnt, i, handle->AeInputParameter->hist1->u2HistY[i]);
        }
        if (handle->u2DbgLevel & 0x400)
            CamOsPrintf("\n");
    }

    memset(handle->strAEStat.u2HistShort[1], 0, sizeof(handle->strAEStat.u2HistShort[1]));
    if (handle->AeInputParameter->hist1_short != NULL)
    {
        for (i = 0; i < 128; i++)
        {
            handle->strAEStat.u2HistShort[1][i] = handle->AeInputParameter->hist1_short->u2HistY[i];
            if (handle->u2DbgLevel & 0x400)
                CamOsPrintf("[%s][Frame = %6u] Short Hist[%3hhu] = %5hu\n", __FUNCTION__, handle->SyncFrameCnt, i, handle->AeInputParameter->hist1_short->u2HistY[i]);
        }
        if (handle->u2DbgLevel & 0x400)
            CamOsPrintf("=========== Short histogram is valid ===========\n");
    }
    else if (handle->AeInputParameter->hist1 != NULL)
    {
        for (i = 0; i < 128; i++)
        {
            handle->strAEStat.u2HistShort[1][i] = handle->AeInputParameter->hist1->u2HistY[i];
            if (handle->u2DbgLevel & 0x400)
                CamOsPrintf("[%s][Frame = %6u] Short Hist[%3hhu] = %5hu\n", __FUNCTION__, handle->SyncFrameCnt, i, handle->AeInputParameter->hist1->u2HistY[i]);
        }
        if (handle->u2DbgLevel & 0x400)
            CamOsPrintf("========== Short histogram is invalid ==========\n");
    }

    AE_FindHistInfo(handle);
    if (handle->eHDRMode != 0)
        AE_UpdateHdrRatio(handle);

    for (WinIdx = 0; WinIdx < 2; WinIdx++)
    {
        MS_U8 StartX, EndX, StartY, EndY, NumX, NumY;
        MS_U16 u2ACCBlockIdx, u2UserWinBlockIdx;

        NumX = handle->strAEStat.strWins[WinIdx].NumX;
        NumY = handle->strAEStat.strWins[WinIdx].NumY;
        for (SW_H = 0; SW_H < NumY; SW_H++)
        {
            for (SW_W = 0; SW_W < NumX; SW_W++)
            {
                u2UserWinBlockIdx = SW_H * NumX + SW_W;
                StartX = handle->strAEStat.strWins[WinIdx].StepX[SW_W];
                EndX = handle->strAEStat.strWins[WinIdx].StepX[SW_W + 1];
                StartY = handle->strAEStat.strWins[WinIdx].StepY[SW_H];
                EndY = handle->strAEStat.strWins[WinIdx].StepY[SW_H + 1];

                for (i = StartY; i < EndY; i++)
                {
                    for (j = StartX; j < EndX; j++)
                    {
                        u2ACCBlockIdx = i * handle->AeInputParameter->AvgBlkX + j;

                        handle->strAEStat.strWins[WinIdx].pBlockCnt[u2UserWinBlockIdx]++;

                        handle->strAEStat.strWins[WinIdx].pLumYSum[u2UserWinBlockIdx] += (WinIdx == 0) ? handle->AeInputParameter->avgs[u2ACCBlockIdx].y
                                                                                                        : handle->AeInputParameter->avgs1[u2ACCBlockIdx].y;
                    }
                }
            }
        }

        if (handle->AeInputParameter->avgs1 == NULL)
            break;
    }

    for (WinIdx = 0; WinIdx < 2; WinIdx++)
    {
        MS_U8 NumX, NumY;
        MS_U8 uWeight;
        MS_U16 u2Yx10, u2BlockCnt, u2UserWinBlockIdx;
        MS_U16 u2SatCntVal, u2BlockTotalNum;
        MS_U32 u4WeiBySatCnt, u4WeiByLuma;
        MS_U64 u8WeightSum, u8WghtYx10Sum;
        MS_U64 nRemainder, nDividend;
        INTP_LUT strLumaWgtBySatCnt;

        u8WeightSum = 0;
        u8WghtYx10Sum = 0;
        u2SatCntVal = 0;
        handle->strAEStat.strWins[WinIdx].u4WghtYx10 = 0;
        handle->strAEStat.strWins[WinIdx].u4AvgYx10 = 0;
        NumX = handle->strAEStat.strWins[WinIdx].NumX;
        NumY = handle->strAEStat.strWins[WinIdx].NumY;
        u2BlockTotalNum = NumX * NumY;
        for (SW_H = 0; SW_H < NumY; SW_H++)
        {
            for (SW_W = 0; SW_W < NumX; SW_W++)
            {
                u2UserWinBlockIdx = SW_H * NumX + SW_W;

                u2BlockCnt = handle->strAEStat.strWins[WinIdx].pBlockCnt[u2UserWinBlockIdx];

                if (u2BlockCnt)
                {
                    if (u2BlockCnt > 1)
                        u2Yx10 = (handle->strAEStat.strWins[WinIdx].pLumYSum[u2UserWinBlockIdx] * 10 + (u2BlockCnt >> 1)) / u2BlockCnt;
                    else
                        u2Yx10 = handle->strAEStat.strWins[WinIdx].pLumYSum[u2UserWinBlockIdx] * 10;

                    handle->strAEStat.strWins[WinIdx].pSortedLumYx10[u2UserWinBlockIdx] = u2Yx10;
                    if ((handle->strLumaWgt.bEnable != MS_FALSE) && (u2Yx10 > handle->strLumaWgt.u2SatCntThd))
                        u2SatCntVal++;
                    handle->strAEStat.strWins[WinIdx].u4AvgYx10 += u2Yx10;
                    handle->strAEStat.strWins[WinIdx].pLumYx10[u2UserWinBlockIdx] = u2Yx10;
                }
            }
        }

        if (handle->strLumaWgt.bEnable != MS_FALSE)
        {
            u2SatCntVal = (u2SatCntVal < 1) ? 1 : ((u2SatCntVal > u2BlockTotalNum - 1) ? (u2BlockTotalNum - 1) : u2SatCntVal);
            u4WeiBySatCnt = Interp_LUT(handle->strLumaWgt.WeightSatCnt, u2SatCntVal);
            strLumaWgtBySatCnt.u2NumOfPoints = handle->strLumaWgt.WeightLuma.u2NumOfPoints;
            for (i = 0; i < strLumaWgtBySatCnt.u2NumOfPoints; i++)
            {
                strLumaWgtBySatCnt.i4X[i] = handle->strLumaWgt.WeightLuma.i4X[i];
                strLumaWgtBySatCnt.i4Y[i] = ((handle->strLumaWgt.WeightLuma.i4Y[i] - 256) * u4WeiBySatCnt + 65536) >> 8;
                strLumaWgtBySatCnt.i4Y[i] = (strLumaWgtBySatCnt.i4Y[i] < 1) ? 1 : ((strLumaWgtBySatCnt.i4Y[i] > 256) ? 256 : strLumaWgtBySatCnt.i4Y[i]);
            }
        }

        for (SW_H = 0; SW_H < NumY; SW_H++)
        {
            for (SW_W = 0; SW_W < NumX; SW_W++)
            {
                u2UserWinBlockIdx = SW_H * NumX + SW_W;

                if (WinIdx == 0)
                    uWeight = handle->uWghts[handle->strAEStat.eWinWght][SW_H * 32 + SW_W];
                else
                    uWeight = 1;

                u4WeiByLuma = 1;
                if (handle->strLumaWgt.bEnable != MS_FALSE)
                {
                    MS_S32 i4Wei = Interp_LUT(strLumaWgtBySatCnt, handle->strAEStat.strWins[WinIdx].pLumYx10[u2UserWinBlockIdx]);

                    if (handle->strLumaWgtWin.bEnable != MS_FALSE)
                        i4Wei += (0x100 - i4Wei) * (0xff - handle->strLumaWgtWin.uWghtsByWin[SW_H * 32 + SW_W]) / 0xff;
                    u4WeiByLuma = i4Wei;
                }
                u8WeightSum += u4WeiByLuma * uWeight;

                u2BlockCnt = handle->strAEStat.strWins[WinIdx].pBlockCnt[u2UserWinBlockIdx];
                if (u2BlockCnt)
                    u8WghtYx10Sum += handle->strAEStat.strWins[WinIdx].pLumYx10[u2UserWinBlockIdx] * u4WeiByLuma * uWeight;
            }
        }

        if (u8WeightSum)
        {
            nRemainder = 0;
            nDividend = u8WghtYx10Sum + (u8WeightSum >> 1);
            handle->strAEStat.strWins[WinIdx].u4WghtYx10 = CAM_OS_MIN(CamOsMathDivU64(nDividend, u8WeightSum, &nRemainder), 2560);
        }

        if (u2BlockTotalNum != 0)
        {
            handle->strAEStat.strWins[WinIdx].u4AvgYx10 =
                (handle->strAEStat.strWins[WinIdx].u4AvgYx10 + (u2BlockTotalNum >> 1)) / u2BlockTotalNum;
        }

        qsort(handle->strAEStat.strWins[WinIdx].pSortedLumYx10, u2BlockTotalNum, sizeof(MS_U32), compare);

        if (handle->AeInputParameter->avgs1 == NULL)
            break;
    }

    handle->uCurYSyncIdx = 0;
    handle->u4CurYx10[0][handle->uCurYSyncIdx] = CAM_OS_MAX(handle->strAEStat.strWins[0].u4WghtYx10, 1);
    handle->u4CurYx10[1][handle->uCurYSyncIdx] = CAM_OS_MAX(handle->strAEStat.strWins[1].u4WghtYx10, 1);
    handle->u4AvgYx10[0] = CAM_OS_MAX(handle->strAEStat.strWins[0].u4AvgYx10, 1);
    handle->u4AvgYx10[1] = CAM_OS_MAX(handle->strAEStat.strWins[1].u4AvgYx10, 1);

    return 0;
}

MS_S32 pAE_GetBV(cam_ae_handle_t *handle)
{
    MS_FLOAT f4StdTV = handle->strApexCurExpo.f4TVxBASE;
    MS_FLOAT f4StdSV = handle->strApexCurExpo.f4SSVxBASE + handle->strApexCurExpo.f4DSVxBASE;
    MS_FLOAT f4StdAV = handle->strApexCurExpo.f4AVxBASE;
    MS_FLOAT f4YEvDiff = log2((handle->u4AvgYx10[0] > 1) ? handle->u4AvgYx10[0] : 1) * 16384 - log2(470) * 16384;
    MS_FLOAT f4StdBVxBASE = f4StdTV + f4StdAV - f4StdSV + f4YEvDiff;

    if (handle->strDNDetection.strParam.bEnable == MS_TRUE)
    {
        if (f4StdBVxBASE < handle->strDNDetection.strParam.s4D2N_BvThd)
            handle->strDNDetection.strInfo.bDay2Night = MS_TRUE;
        else
            handle->strDNDetection.strInfo.bDay2Night = MS_FALSE;
    }
    else
    {
        handle->strDNDetection.strInfo.bDay2Night = MS_FALSE;
    }

    return f4StdBVxBASE;
}

MS_U32 pAE_GetLV(cam_ae_handle_t *handle)
{
    return (((handle->pAE_GetBV(handle) + 0x14000) * 10.0 / 16384 + 0.5) > 200) ? 200
           : ((((handle->pAE_GetBV(handle) + 0x14000) * 10.0 / 16384 + 0.5) < 0) ? 0 : ((handle->pAE_GetBV(handle) + 0x14000) * 10.0 / 16384 + 0.5));
}

MS_S32 pAE_ProcessAE(cam_ae_handle_t *handle)
{
    handle->u4LinearityDeltaEV = handle->pAE_CheckLinearity(handle, handle->strApexPreExpo, handle->strApexCurExpo,
                                                            handle->AeInputParameter->PreCurYx10,
                                                            handle->u4CurYx10[0][handle->uCurYSyncIdx]);

    if (handle->strStrategyEx.strParam.bEnable == MS_TRUE)
    {
        handle->pAE_StrategyEX_GetSceneTarget(handle);
    }
    else
    {
        MS_U32 u4Weight = Interp_LUT(handle->strTargetWeightingByLinearityLut, handle->u4LinearityDeltaEV);

        if (handle->bOneShotCur)
            handle->u4SceneTargetx10 = handle->pAE_GetSceneTarget(handle);
        else
            handle->u4SceneTargetx10 = (u4Weight * handle->pAE_GetSceneTarget(handle) + (1024 - u4Weight) * handle->u4SceneTargetx10 + 512) >> 10;
    }

    handle->pAE_StrategyEX_GetGMBlendRatio(handle);

    handle->u4EVTargetx10 = handle->u4SceneTargetx10;

    if (handle->i4EVComp != 0)
    {
        MS_S32 i4EV = (handle->i4EVComp << 14) / (MS_S32)handle->u4EVCompGrad;
        handle->i4EVCompValue = Interp_LUT(handle->strEvLut, i4EV);
        handle->u4EVTargetx10 = (handle->i4EVCompValue * handle->u4SceneTargetx10 + 50) / 100;
    }

    if (handle->u2DbgLevel & 0x2)
    {
        CamOsPrintf("[%20s][%4d] CheckTimeBuffer = %5s, Converged = %5s, ForceReCal = %5s\r\n", __FUNCTION__, 3273,
                    (handle->pAE_CheckTimeBuffer(handle) == MS_TRUE) ? "TRUE" : "FALSE", (handle->pAE_isConverged(handle) == MS_TRUE) ? "TRUE" : "FALSE",
                    (handle->bForceReCal == MS_TRUE) ? "TRUE" : "FALSE");
    }

    if (handle->pAE_CheckTimeBuffer(handle) == MS_TRUE)
    {
        if (handle->pAE_isConverged(handle) && !handle->bForceReCal)
        {
            if (handle->strPowerLine.strParam.bEnable == MS_FALSE)
            {
                handle->strApexPreExpo = handle->strApexCurExpo;
            }
            else
            {
                handle->pAE_CalPvExpo(handle);
                if (handle->eHDRMode != 0)
                    handle->pAE_CalPvExpoShort(handle);
            }

            handle->strAETimeBuffer.u4StableY = handle->u4CurYx10[0][handle->uCurYSyncIdx];
            handle->strAETimeBuffer.u4UnStableCount = 0;
        }
        else
        {
            if (handle->SyncFrameCnt && (handle->u2DbgLevel & 0x2))
            {
                CamOsPrintf("[%20s][%4d]  Cur : TV/SSV/DSV/AV/BV = %8.2f/%8.2f/%8.2f/%8.2f/%10.2f, ST/SG/DG/AV = %6u/%6u/%6u/%3hu\n",
                            __FUNCTION__, 3369,
                            handle->strApexCurExpo.f4TVxBASE, handle->strApexCurExpo.f4SSVxBASE, handle->strApexCurExpo.f4DSVxBASE,
                            handle->strApexCurExpo.f4AVxBASE, handle->strApexCurExpo.f4BVxBASE,
                            handle->strPlainLongExpo.u4SensorUSec, handle->strPlainLongExpo.u4SensorGain,
                            handle->strPlainLongExpo.u4ISPGain, handle->strPlainLongExpo.u2Fnx10);
            }

            handle->pAE_CalPvExpo(handle);
            handle->pAE_SetExposure(handle, &handle->strNextLongExpo, &handle->strPlainLongExpo);
            if (handle->eHDRMode)
            {
                handle->pAE_CalPvExpoShort(handle);
                if (handle->eExpMode != AE_MODE_M && handle->eHDRMode == 2)
                {
                    handle->strPlainShortExpo.u4SensorGain = handle->strPlainLongExpo.u4SensorGain;
                    handle->strPlainShortExpo.u4ISPGain = handle->strPlainLongExpo.u4ISPGain;
                    handle->strPlainShortExpo.u4SensorUSec = (handle->strPlainLongExpo.u4SensorUSec << 10) /
                                                             AE_HDR_RATIO(handle);
                }
                handle->pAE_SetExposure(handle, &handle->strNextShortExpo, &handle->strPlainShortExpo);
            }

            if (handle->SyncFrameCnt && (handle->u2DbgLevel & 0x2))
            {
                CamOsPrintf("[%20s][%4d]       Long Next : TV / SSV / DSV / AV / BV = %8.2f / %8.2f / %8.2f / %8.2f / %10.2f\n"
                            "%46s ST /  SG /  DG / AV      = %6u / %6u / %6u / %6hu\n",
                            __FUNCTION__, 3480,
                            handle->strNextLongExpo.f4TVxBASE, handle->strNextLongExpo.f4SSVxBASE, handle->strNextLongExpo.f4DSVxBASE,
                            handle->strNextLongExpo.f4AVxBASE, handle->strNextLongExpo.f4BVxBASE, " ",
                            handle->strPlainLongExpo.u4SensorUSec, handle->strPlainLongExpo.u4SensorGain,
                            handle->strPlainLongExpo.u4ISPGain, handle->strPlainLongExpo.u2Fnx10);
                CamOsPrintf("[%20s][%4d]      Short Next : TV / SSV / DSV / AV / BV = %8.2f / %8.2f / %8.2f / %8.2f / %10.2f\n"
                            "%46s ST /  SG /  DG / AV      = %6u / %6u / %6u / %6hu\n",
                            __FUNCTION__, 3493,
                            handle->strNextShortExpo.f4TVxBASE, handle->strNextShortExpo.f4SSVxBASE, handle->strNextShortExpo.f4DSVxBASE,
                            handle->strNextShortExpo.f4AVxBASE, handle->strNextShortExpo.f4BVxBASE, " ",
                            handle->strPlainShortExpo.u4SensorUSec, handle->strPlainShortExpo.u4SensorGain,
                            handle->strPlainShortExpo.u4ISPGain, handle->strPlainShortExpo.u2Fnx10);
            }

            handle->strApexCurExpo = handle->strNextLongExpo;
            handle->bConverged = 0;
        }
    }
    else
    {
        handle->strAETimeBuffer.u4UnStableCount++;
    }

    return 0;
}

static MS_U32 pAE_StrategyEX_GetToneY(cam_ae_handle_t *handle)
{
    AE_HIST_SPEC *strHistSpec = &handle->strHistSpec;

    if ((handle->eHDRMode != 0) && (handle->strAEStat.u4HistShortTotalPixel[1] != 0))
    {
        strHistSpec->pHist = handle->strAEStat.u2HistShort[1];
        strHistSpec->u4TotalPixelCnt = handle->strAEStat.u4HistShortTotalPixel[1];
    }
    else
    {
        strHistSpec->pHist = handle->strAEStat.u2Hist[1];
        strHistSpec->u4TotalPixelCnt = handle->strAEStat.u4HistTotalPixel[1];
    }
    strHistSpec->u4OutputBins = 256;
    strHistSpec->u4InputBins = 128;
    strHistSpec->eHistOp = AE_HIST_OP_ACC_PCENT;
    strHistSpec->eStartPoint = AE_TONE_BRIGHT;
    strHistSpec->bSkip = MS_FALSE;
    strHistSpec->u4TotalPcentx10 = Interp_LUT(handle->strStrategyEx.strParam.strBTPercentx10, handle->i4CurBV);
    handle->pAE_CalHistogram(handle, strHistSpec);
    handle->strStrategyEx.strInfo.u2BTYx10 = strHistSpec->u4AvgYx10;
    handle->strStrategyEx.uCurBTThdY = strHistSpec->u4FinalBin;

    strHistSpec->pHist = handle->strAEStat.u2Hist[1];
    strHistSpec->u4TotalPixelCnt = handle->strAEStat.u4HistTotalPixel[1];
    strHistSpec->u4OutputBins = 256;
    strHistSpec->u4InputBins = 128;
    strHistSpec->eHistOp = AE_HIST_OP_ACC_PCENT;
    strHistSpec->eStartPoint = AE_TONE_DARK;
    strHistSpec->bSkip = MS_FALSE;
    strHistSpec->u4TotalPcentx10 = Interp_LUT(handle->strStrategyEx.strParam.strDTPercentx10, handle->i4CurBV);
    handle->pAE_CalHistogram(handle, strHistSpec);
    handle->strStrategyEx.strInfo.u2DTYx10 = strHistSpec->u4AvgYx10;
    handle->strStrategyEx.uCurDTThdY = strHistSpec->u4FinalBin;

    strHistSpec->pHist = handle->strAEStat.u2Hist[1];
    strHistSpec->u4TotalPixelCnt = handle->strAEStat.u4HistTotalPixel[1];
    strHistSpec->u4OutputBins = 256;
    strHistSpec->u4InputBins = 128;
    strHistSpec->eHistOp = AE_HIST_OP_ACC_PCENT;
    strHistSpec->eStartPoint = AE_TONE_BRIGHT;
    strHistSpec->bSkip = MS_FALSE;
    strHistSpec->u4TotalPcentx10 = 1000;
    handle->pAE_CalHistogram(handle, strHistSpec);
    handle->strAEStat.u4HistAvgY[1] = strHistSpec->u4AvgYx10;

    if ((handle->eHDRMode != 0) && (handle->strAEStat.u4HistShortTotalPixel[1] != 0))
    {
        strHistSpec->pHist = handle->strAEStat.u2HistShort[1];
        strHistSpec->u4TotalPixelCnt = handle->strAEStat.u4HistShortTotalPixel[1];
    }
    else
    {
        strHistSpec->pHist = handle->strAEStat.u2Hist[1];
        strHistSpec->u4TotalPixelCnt = handle->strAEStat.u4HistTotalPixel[1];
    }
    strHistSpec->u4OutputBins = 256;
    strHistSpec->u4InputBins = 128;
    strHistSpec->eHistOp = AE_HIST_OP_ACC_PCENT;
    strHistSpec->eStartPoint = AE_TONE_BRIGHT;
    strHistSpec->bSkip = MS_FALSE;
    strHistSpec->u4TotalPcentx10 = 1000;
    handle->pAE_CalHistogram(handle, strHistSpec);
    handle->strAEStat.u4HistShortAvgY[1] = strHistSpec->u4AvgYx10;

    if (handle->u2DbgLevel & 0x800)
        CamOsPrintf("[%31s] Histogram AvgY (L,S) = (%4u,%4u)/(%5u,%5u)\n", __FUNCTION__, handle->strAEStat.u4HistAvgY[1], handle->strAEStat.u4HistShortAvgY[1],
                    handle->strAEStat.u4HistTotalPixel[1], handle->strAEStat.u4HistShortTotalPixel[1]);
    if (handle->u2DbgLevel & 0x800)
        CamOsPrintf("[%31s] [BV][BTYx10, BTThdY] = [%7d][%4hu, %4hhu]\n", __FUNCTION__, handle->i4CurBV, handle->strStrategyEx.strInfo.u2BTYx10, handle->strStrategyEx.uCurBTThdY);
    if (handle->u2DbgLevel & 0x800)
        CamOsPrintf("[%31s] [BV][DTYx10, DTThdY] = [%7d][%4hu, %4hhu]\n", __FUNCTION__, handle->i4CurBV, handle->strStrategyEx.strInfo.u2DTYx10, handle->strStrategyEx.uCurDTThdY);

    return 0;
}

static MS_U32 pAE_StrategyEX_GetCntPcntx10(cam_ae_handle_t *handle)
{
    MS_S16 idx;
    MS_U16 *pHistL = handle->strAEStat.u2Hist[1];
    MS_U16 *pHistS = ((handle->eHDRMode != 0) && (handle->strAEStat.u4HistShortTotalPixel[1] != 0)) ? handle->strAEStat.u2HistShort[1] : handle->strAEStat.u2Hist[1];
    MS_U16 BTCntPcntx10 = 0;
    MS_U16 DTCntPcntx10 = 0;
    MS_U32 u4TotalPixel;
    MS_U16 u2BTThdY = Interp_LUT(handle->strStrategyEx.strParam.strBTThdY, handle->i4CurBV);
    MS_U16 u2DTThdY = Interp_LUT(handle->strStrategyEx.strParam.strDTThdY, handle->i4CurBV);

    u2BTThdY = u2BTThdY >> 1;
    u2DTThdY = u2DTThdY >> 1;

    for (idx = 127; idx >= u2BTThdY; idx--)
    {
        BTCntPcntx10 += pHistS[idx];
    }
    u4TotalPixel = ((handle->eHDRMode != 0) && (handle->strAEStat.u4HistShortTotalPixel[1] != 0)) ? handle->strAEStat.u4HistShortTotalPixel[1] : handle->strAEStat.u4HistTotalPixel[1];
    handle->strStrategyEx.strInfo.u2BTCntPcntx10 = BTCntPcntx10 * 1000 / CAM_OS_MAX(u4TotalPixel, 1);

    for (idx = 0; (idx < 128) && (idx <= u2DTThdY); idx++)
    {
        DTCntPcntx10 += pHistL[idx];
    }
    handle->strStrategyEx.strInfo.u2DTCntPcntx10 = DTCntPcntx10 * 1000 / CAM_OS_MAX(handle->strAEStat.u4HistTotalPixel[1], 1);

    if (handle->u2DbgLevel & 0x800)
        CamOsPrintf("[%31s] [BV][BTYx10, BTThdY, BTPcent] = [%7d][%4hu, %4hhu, %4d]\n", __FUNCTION__, handle->i4CurBV, handle->strStrategyEx.strInfo.u2BTYx10,
                    handle->strStrategyEx.uCurBTThdY, Interp_LUT(handle->strStrategyEx.strParam.strBTPercentx10, handle->i4CurBV));
    if (handle->u2DbgLevel & 0x800)
        CamOsPrintf("[%31s] [BV][DTYx10, DTThdY, DTPcent] = [%7d][%4hu, %4hhu, %4d]\n", __FUNCTION__, handle->i4CurBV, handle->strStrategyEx.strInfo.u2DTYx10,
                    handle->strStrategyEx.uCurDTThdY, Interp_LUT(handle->strStrategyEx.strParam.strDTPercentx10, handle->i4CurBV));

    return 0;
}

static MS_U32 pAE_StrategyEX_GetGMBlendRatio(cam_ae_handle_t *handle)
{
    MS_S32 i;

    for (i = 3; i > 0; i--)
    {
        handle->u2GMBlendRatioBuffer[i] = handle->u2GMBlendRatioBuffer[i - 1];
    }

    if (handle->strStrategyEx.strParam.bEnable == MS_TRUE)
    {
        if (handle->u4SceneTargetx10 > handle->u4Targetx10)
        {
            handle->u2GMBlendRatioBuffer[0] = 512 + ((handle->u4SceneTargetx10 - handle->u4Targetx10) * 512 + (handle->strStrategyEx.u2MaxOffsetUp >> 1))
                                                    / CAM_OS_MAX(handle->strStrategyEx.u2MaxOffsetUp, 1);
        }
        else if (handle->u4SceneTargetx10 < handle->u4Targetx10)
        {
            handle->u2GMBlendRatioBuffer[0] = 512 - ((handle->u4Targetx10 - handle->u4SceneTargetx10) * 512 + (handle->strStrategyEx.u2MaxOffsetDown >> 1))
                                                    / CAM_OS_MAX(handle->strStrategyEx.u2MaxOffsetDown, 1);
        }
        else
        {
            handle->u2GMBlendRatioBuffer[0] = 512;
        }

        if (handle->u2DbgLevel & 0x800)
        {
            CamOsPrintf("[%31s] [GMRatio, SceneTarget, Target, MaxUp, MaxDown] = [%hu, %u, %u, %hu, %hu]\n", __FUNCTION__,
                        handle->u2GMBlendRatioBuffer[0], handle->u4SceneTargetx10, handle->u4Targetx10,
                        handle->strStrategyEx.u2MaxOffsetUp, handle->strStrategyEx.u2MaxOffsetDown);
        }
    }
    else
    {
        handle->strStrategyEx.strInfo.u2UpperLimitTargetx10 = 0;
        handle->strStrategyEx.strInfo.u2LowerLimitTargetx10 = 0;
        handle->strStrategyEx.strInfo.u2BTCntPcntx10 = 0;
        handle->strStrategyEx.strInfo.u2DTCntPcntx10 = 0;
        handle->strStrategyEx.strInfo.u2BTYx10 = 0;
        handle->strStrategyEx.strInfo.u2DTYx10 = 0;
        handle->u2GMBlendRatioBuffer[0] = 512;
    }

    handle->strStrategyEx.strInfo.u2GMBlendRatio = handle->u2GMBlendRatioBuffer[3];

    return 0;
}

static MS_U32 pAE_StrategyEX_GetSceneTarget(cam_ae_handle_t *handle)
{
    MS_U32 u4SBTL, u4LDTL;
    MS_U32 u4CurBTYx10, u4CurDTYx10;
    MS_S32 u4SBTCostMin, u4SBTCostMax, u4LDTCostMin, u4LDTCostMax;
    MS_U8 uCurBTThdY, uCurDTThdY;
    Point2f ptL1S, ptL1E, ptL2S, ptL2E, ptCross;
    MS_U16 u2BTThdY = Interp_LUT(handle->strStrategyEx.strParam.strBTThdY, handle->i4CurBV);
    MS_U16 u2DTThdY = Interp_LUT(handle->strStrategyEx.strParam.strDTThdY, handle->i4CurBV);
    MS_U16 u2BTTargetx10 = Interp_LUT(handle->strStrategyEx.strParam.strBTTargetx10, handle->i4CurBV);
    MS_U16 u2DTTargetx10 = Interp_LUT(handle->strStrategyEx.strParam.strDTTargetx10, handle->i4CurBV);
    MS_S32 i4OffsetUpper = Interp_LUT(handle->strStrategyEx.strParam.strUpperBound, handle->i4CurBV);
    MS_S32 i4OffsetLower = Interp_LUT(handle->strStrategyEx.strParam.strLowerBound, handle->i4CurBV);

    handle->strStrategyEx.strInfo.u2UpperLimitTargetx10 = ((MS_S32)handle->u4Targetx10 + i4OffsetUpper >= 2550) ? 2550 : (handle->u4Targetx10 + i4OffsetUpper);
    handle->strStrategyEx.strInfo.u2LowerLimitTargetx10 = ((MS_S32)handle->u4Targetx10 - i4OffsetLower < 10) ? 10 : (handle->u4Targetx10 - i4OffsetLower);

    if (handle->u2DbgLevel & 0x800)
        CamOsPrintf("\n==================== Frame Count = %7u ====================\n", handle->SyncFrameCnt);

    handle->pAE_StrategyEX_GetToneY(handle);
    u4CurBTYx10 = (handle->strStrategyEx.strInfo.u2BTYx10 < 10) ? 10 : handle->strStrategyEx.strInfo.u2BTYx10;
    u4CurDTYx10 = (handle->strStrategyEx.strInfo.u2DTYx10 < 10) ? 10 : handle->strStrategyEx.strInfo.u2DTYx10;
    uCurBTThdY = (handle->strStrategyEx.uCurBTThdY < 1) ? 1 : handle->strStrategyEx.uCurBTThdY;
    uCurDTThdY = (handle->strStrategyEx.uCurDTThdY < 1) ? 1 : handle->strStrategyEx.uCurDTThdY;

    handle->pAE_StrategyEX_GetCntPcntx10(handle);

    if (handle->strStrategyEx.strParam.eMode == AE_STGY_MODE_TARGET)
    {
        u4SBTL = (handle->u4CurYx10[0][handle->uCurYSyncIdx] * u2BTTargetx10 + (u4CurBTYx10 >> 1)) / u4CurBTYx10;
        u4LDTL = (handle->u4CurYx10[0][handle->uCurYSyncIdx] * u2DTTargetx10 + (u4CurDTYx10 >> 1)) / u4CurDTYx10;
    }
    else
    {
        u4SBTL = (handle->u4CurYx10[0][handle->uCurYSyncIdx] * u2BTThdY + (uCurBTThdY >> 1)) / uCurBTThdY;
        u4LDTL = (handle->u4CurYx10[0][handle->uCurYSyncIdx] * u2DTThdY + (uCurDTThdY >> 1)) / uCurDTThdY;
    }

    if (handle->strStrategyEx.strParam.ePriority == AE_STGY_PRIORITY_DARKTONE)
    {
        if (u4LDTL < handle->u4Targetx10)
        {
            if (u4SBTL < u4LDTL)
                handle->u4SceneTargetx10 = u4LDTL;
            else
                handle->u4SceneTargetx10 = (u4SBTL > handle->u4Targetx10) ? handle->u4Targetx10 : u4SBTL;
        }
        else
        {
            handle->u4SceneTargetx10 = u4LDTL;
        }

        handle->u4SceneTargetx10 = (handle->u4SceneTargetx10 > handle->strStrategyEx.strInfo.u2UpperLimitTargetx10)
                                       ? handle->strStrategyEx.strInfo.u2UpperLimitTargetx10
                                       : ((handle->u4SceneTargetx10 < handle->strStrategyEx.strInfo.u2LowerLimitTargetx10)
                                              ? handle->strStrategyEx.strInfo.u2LowerLimitTargetx10
                                              : handle->u4SceneTargetx10);

        if (handle->u2DbgLevel & 0x800)
            CamOsPrintf("[FinalTarget, BTtarget, DTtarget] = [%5u, %5u, %5u]\n", handle->u4SceneTargetx10, u4SBTL, u4LDTL);
    }
    else if (handle->strStrategyEx.strParam.ePriority == AE_STGY_PRIORITY_BRIGHTTONE)
    {
        if (u4SBTL > handle->u4Targetx10)
        {
            if (u4SBTL < u4LDTL)
                handle->u4SceneTargetx10 = u4SBTL;
            else
                handle->u4SceneTargetx10 = (u4LDTL < handle->u4Targetx10) ? handle->u4Targetx10 : u4LDTL;
        }
        else
        {
            handle->u4SceneTargetx10 = u4SBTL;
        }

        handle->u4SceneTargetx10 = (handle->u4SceneTargetx10 > handle->strStrategyEx.strInfo.u2UpperLimitTargetx10)
                                       ? handle->strStrategyEx.strInfo.u2UpperLimitTargetx10
                                       : ((handle->u4SceneTargetx10 < handle->strStrategyEx.strInfo.u2LowerLimitTargetx10)
                                              ? handle->strStrategyEx.strInfo.u2LowerLimitTargetx10
                                              : handle->u4SceneTargetx10);

        if (handle->u2DbgLevel & 0x800)
            CamOsPrintf("[FinalTarget, BTtarget, DTtarget] = [%5u, %5u, %5u]\n", handle->u4SceneTargetx10, u4SBTL, u4LDTL);
    }
    else if (handle->strStrategyEx.strParam.ePriority == AE_STGY_PRIORITY_HDRAUTO)
    {
        if ((handle->pAE_isConverged(handle) != MS_FALSE) && (handle->bForceReCal != MS_TRUE))
            return 0;

        if (u4LDTL < u4SBTL)
        {
            u4LDTCostMin = LimitMax(u4LDTL, 0);
            u4LDTCostMax = LimitMax(u4LDTCostMin + handle->strStrategyEx.strParam.u2WeightRatio1 + 512, u4LDTCostMin + 1);
            u4SBTCostMin = LimitMin(u4SBTL, 2560);
            u4SBTCostMax = LimitMin(u4SBTL + handle->strStrategyEx.strParam.u2WeightRatio1 - 1536, u4SBTCostMin - 1);
            ptL1S.x = u4LDTCostMin;
            ptL1S.y = 0;
            ptL1E.x = u4LDTCostMax;
            ptL1E.y = 1024;
            ptL2S.x = u4SBTCostMax;
            ptL2S.y = 1024;
            ptL2E.x = u4SBTCostMin;
            ptL2E.y = 0;
        }
        else
        {
            u4SBTCostMin = LimitMax(u4SBTL, 0);
            u4SBTCostMax = LimitMax(u4SBTCostMin + handle->strStrategyEx.strParam.u2WeightRatio1 + 512, u4SBTCostMin + 1);
            u4LDTCostMin = LimitMin(u4LDTL, 2560);
            u4LDTCostMax = LimitMin(u4LDTL + handle->strStrategyEx.strParam.u2WeightRatio1 - 1536, u4LDTCostMin - 1);
            ptL1S.x = u4SBTCostMin;
            ptL1S.y = 0;
            ptL1E.x = u4SBTCostMax;
            ptL1E.y = 1024;
            ptL2S.x = u4LDTCostMax;
            ptL2S.y = 1024;
            ptL2E.x = u4LDTCostMin;
            ptL2E.y = 0;
        }
        GetIntersection(ptL1S, ptL1E, ptL2S, ptL2E, &ptCross);

        if (handle->u2DbgLevel & 0x800)
            CamOsPrintf("[%31s] Input  - {pt1,pt2,pt3,pt4} = {(%4d,%4d),(%4d,%4d),(%4d,%4d),(%4d,%4d)}\n", __FUNCTION__,
                        ptL1S.x, ptL1S.y, ptL1E.x, ptL1E.y, ptL2S.x, ptL2S.y, ptL2E.x, ptL2E.y);
        if (handle->u2DbgLevel & 0x800)
            CamOsPrintf("[%31s] Output -  Target position  =  (%4d,%4d)\n", __FUNCTION__, ptCross.x, ptCross.y);

        handle->u4SceneTargetx10 = LimitMax(LimitMin((handle->u4Targetx10 * handle->strStrategyEx.strParam.u2WeightRatio2 + (1024 - handle->strStrategyEx.strParam.u2WeightRatio2) * ptCross.x) / 1024, LimitMax3(u4SBTL, u4LDTL, handle->u4Targetx10)), LimitMin3(u4SBTL, u4LDTL, handle->u4Targetx10));

        if (handle->u2DbgLevel & 0x800)
            CamOsPrintf("[%31s]   API  -    Weight1 / 2    =  (%4d/%4d)\n", __FUNCTION__, handle->strStrategyEx.strParam.u2WeightRatio1, handle->strStrategyEx.strParam.u2WeightRatio2);
        if (handle->u2DbgLevel & 0x800)
            CamOsPrintf("[%31s] Final  -  Target position  =  (%4u,%4d)\n", __FUNCTION__, handle->u4SceneTargetx10, ptCross.y);
        if (handle->u2DbgLevel & 0x800)
            CamOsPrintf("[%31s] Final  -     SBT / LDT     =  (%4u,%4u)\n\n", __FUNCTION__, u4SBTL, u4LDTL);

        if (u4SBTL < u4LDTL)
        {
            if (handle->u4Targetx10 >= u4LDTL)
            {
                if (handle->u2DbgLevel & 0x800)
                    CamOsPrintf("Case 1 : [   SBT  <=   LDT  => TARGET ] : %5u <= %5u => %5u = %5u\n", u4SBTL, u4LDTL, handle->u4Targetx10, handle->u4SceneTargetx10);
            }
            else if ((handle->u4Targetx10 > u4SBTL) && (handle->u4Targetx10 < u4LDTL))
            {
                if (handle->u2DbgLevel & 0x800)
                    CamOsPrintf("Case 2 : [   SBT  <= TARGET =>   LDT  ] : %5u <= %5u => %5u= %5u\n", u4SBTL, handle->u4Targetx10, u4LDTL, handle->u4SceneTargetx10);
            }
            else if ((handle->u4Targetx10 <= u4SBTL) && (handle->u4Targetx10 <= u4LDTL))
            {
                if (handle->u2DbgLevel & 0x800)
                    CamOsPrintf("Case 3 : [ TARGET <=   SBT  =>   LDT  ] : %5u <= %5u => %5u = %5u\n", handle->u4Targetx10, u4SBTL, u4LDTL, handle->u4SceneTargetx10);
            }
        }
        else
        {
            if (handle->u4Targetx10 >= u4SBTL)
            {
                if (handle->u2DbgLevel & 0x800)
                    CamOsPrintf("Case 4 : [   LDT  <=   SBT  => TARGET ] : %5u <= %5u => %5u = %5u\n", u4LDTL, u4SBTL, handle->u4Targetx10, handle->u4SceneTargetx10);
            }
            else if ((handle->u4Targetx10 > u4LDTL) && (handle->u4Targetx10 < u4SBTL))
            {
                if (handle->u2DbgLevel & 0x800)
                    CamOsPrintf("Case 5 : [   LDT  <= TARGET =>   SBT  ] : %5u <= %5u => %5u = %5u\n", u4LDTL, handle->u4Targetx10, u4SBTL, handle->u4SceneTargetx10);
            }
            else if ((handle->u4Targetx10 <= u4SBTL) && (handle->u4Targetx10 <= u4LDTL))
            {
                if (handle->u2DbgLevel & 0x800)
                    CamOsPrintf("Case 6 : [ TARGET <=   LDT  =>   SBT  ] : %5u <= %5u => %5u = %5u\n", handle->u4Targetx10, u4LDTL, u4SBTL, handle->u4SceneTargetx10);
            }
        }

        handle->u4SceneTargetx10 = (handle->u4SceneTargetx10 > handle->strStrategyEx.strInfo.u2UpperLimitTargetx10)
                                       ? handle->strStrategyEx.strInfo.u2UpperLimitTargetx10
                                       : ((handle->u4SceneTargetx10 < handle->strStrategyEx.strInfo.u2LowerLimitTargetx10)
                                              ? handle->strStrategyEx.strInfo.u2LowerLimitTargetx10
                                              : handle->u4SceneTargetx10);
    }

    return 0;
}

static MS_U32 pAE_StrategyEX_GetSceneDR(cam_ae_handle_t *handle)
{
    MS_U32 u4BrightWghtY;
    MS_U32 u4DarkWghtY;
    AE_HIST_SPEC *strHistSpec = &handle->strHistSpec;

    strHistSpec->pHist = (handle->u2DbgLevel & 0x1000) ? handle->strAEStat.u2HistShort[1] : handle->strAEStat.u2Hist[1];
    strHistSpec->u4TotalPixelCnt = handle->strAEStat.u4HistTotalPixel[1];
    strHistSpec->u4OutputBins = 256;
    strHistSpec->u4InputBins = 128;
    strHistSpec->eHistOp = AE_HIST_OP_ACC_PCENT;
    strHistSpec->bSkip = MS_FALSE;
    strHistSpec->eStartPoint = AE_TONE_BRIGHT;
    handle->strStrategyEx.strParam.strSceneDR.u4BTPcentx10 = Interp_LUT(handle->strStrategyEx.strParam.strSceneDR.strBTPcentByLUT, handle->i4CurBV);
    strHistSpec->u4TotalPcentx10 = handle->strStrategyEx.strParam.strSceneDR.u4BTPcentx10;
    handle->pAE_CalHistogram(handle, strHistSpec);
    handle->strStrategyEx.strParam.strSceneDR.u4BTYx10 = strHistSpec->u4AvgYx10;
    handle->strStrategyEx.strParam.strSceneDR.u4BTBlockYx10 = handle->pAE_CalSortYByPcent(handle, 0, MS_TRUE, handle->strStrategyEx.strParam.strSceneDR.u4BTPcentx10);
    u4BrightWghtY = (handle->strStrategyEx.strParam.strSceneDR.u4BTSortBlockYWeighting * handle->strStrategyEx.strParam.strSceneDR.u4BTBlockYx10 + (1024 - handle->strStrategyEx.strParam.strSceneDR.u4BTSortBlockYWeighting) * handle->strStrategyEx.strParam.strSceneDR.u4BTYx10 + 512) >> 10;

    strHistSpec->eStartPoint = AE_TONE_DARK;
    handle->strStrategyEx.strParam.strSceneDR.u4DTPcentx10 = Interp_LUT(handle->strStrategyEx.strParam.strSceneDR.strDTPcentByLUT, handle->i4CurBV);
    strHistSpec->u4TotalPcentx10 = handle->strStrategyEx.strParam.strSceneDR.u4DTPcentx10;
    handle->pAE_CalHistogram(handle, strHistSpec);
    handle->strStrategyEx.strParam.strSceneDR.u4DTYx10 = strHistSpec->u4AvgYx10;
    handle->strStrategyEx.strParam.strSceneDR.u4DTBlockYx10 = handle->pAE_CalSortYByPcent(handle, 0, MS_FALSE, handle->strStrategyEx.strParam.strSceneDR.u4DTPcentx10);
    u4DarkWghtY = (handle->strStrategyEx.strParam.strSceneDR.u4DTSortBlockYWeighting * handle->strStrategyEx.strParam.strSceneDR.u4DTBlockYx10 + (1024 - handle->strStrategyEx.strParam.strSceneDR.u4DTSortBlockYWeighting) * handle->strStrategyEx.strParam.strSceneDR.u4DTYx10 + 512) >> 10;
    u4DarkWghtY = CAM_OS_MAX(u4DarkWghtY, 1);

    handle->strStrategyEx.strParam.strSceneDR.u4DR = ((((u4BrightWghtY * Interp_LUT(handle->strAeHdrLut, 1024) + 512) >> 10) + (u4DarkWghtY >> 1)) << 14) / u4DarkWghtY;

    if (handle->u2DbgLevel & 0x800)
        CamOsPrintf("[%31s] BTY:%4u(%4u*%5u), DTY:%4u(%4u), DR = %7u(%7u)\n", __FUNCTION__, ((u4BrightWghtY * Interp_LUT(handle->strAeHdrLut, 1024) + 512) >> 10), handle->strStrategyEx.strParam.strSceneDR.u4BTYx10, Interp_LUT(handle->strAeHdrLut, 1024),
                    u4DarkWghtY, handle->strStrategyEx.strParam.strSceneDR.u4DTYx10, handle->strStrategyEx.strParam.strSceneDR.u4DR, (((((u4BrightWghtY * Interp_LUT(handle->strAeHdrLut, 1024) + 512) >> 10) + (u4DarkWghtY >> 1)) << 14) / u4DarkWghtY) >> 14);

    return 0;
}

static MS_U32 pAE_GetStrategyBTDT(cam_ae_handle_t *handle)
{
    return 0;
}

static MS_U32 pAE_GetSceneTarget(cam_ae_handle_t *handle)
{
    return handle->u4Targetx10;
}

static MS_S32 pAE_GetSceneDynamicRange(cam_ae_handle_t *handle)
{
    return 0;
}

static MS_U32 pAE_GetToneBalanceTarget(cam_ae_handle_t *handle)
{
    return 0;
}

MS_S32 pAE_CalHistogram(cam_ae_handle_t *handle, AE_HIST_SPEC *pHistSpec)
{
    MS_S32 i4BinIdx;
    MS_U16 *pHist = pHistSpec->pHist;
    MS_U32 u4Unit = pHistSpec->u4OutputBins / pHistSpec->u4InputBins;
    MS_U32 u4Weight = 0, u4WghtYx10 = 0, u4SkipWeight = 0, u4SkipWghtYx10 = 0;
    MS_U32 u4TotalCnt = pHistSpec->u4TotalPixelCnt;
    MS_U32 u4Pcent = pHistSpec->u4TotalPcentx10;
    MS_U32 u4TargetCnt;
    MS_U32 u4SkipCnt, u4AccCnt, u4AccSkipCnt;

    pHistSpec->u4MaxPcentY = 0;
    pHistSpec->u4MaxPcentx10 = 0;

    if (pHistSpec->eHistOp == AE_HIST_OP_ACC_PCENT)
    {
        u4TargetCnt = (u4Pcent * u4TotalCnt + 500) / 1000;
        u4SkipCnt = 0;
        if (pHistSpec->bSkip == MS_TRUE)
        {
            u4SkipCnt = (pHistSpec->u4SkipPcentx10 * u4TotalCnt + 500) / 1000;
        }
        if (u4SkipCnt > u4TargetCnt)
            u4SkipCnt = 0;

        if (pHistSpec->eStartPoint == AE_TONE_BRIGHT)
        {
            for (i4BinIdx = pHistSpec->u4InputBins - 1; i4BinIdx >= 0; i4BinIdx--)
            {
                if (pHist[i4BinIdx] > pHistSpec->u4MaxPcentx10)
                {
                    pHistSpec->u4MaxPcentx10 = pHist[i4BinIdx];
                    pHistSpec->u4MaxPcentY = u4Unit * (i4BinIdx + 1) - 1;
                }

                if (u4Weight + pHist[i4BinIdx] >= u4TargetCnt)
                {
                    MS_U32 u4CurBinCnt = u4TargetCnt - u4Weight;

                    u4WghtYx10 += (i4BinIdx + 1) * u4CurBinCnt * 10;
                    pHistSpec->u4FinalBin = u4Unit * i4BinIdx;
                    u4Weight = u4TargetCnt;
                    break;
                }

                u4WghtYx10 += (i4BinIdx + 1) * pHist[i4BinIdx] * 10;

                if (u4SkipWeight < u4SkipCnt && u4SkipCnt < u4SkipWeight + pHist[i4BinIdx])
                {
                    MS_U32 u4CurBinCnt = u4SkipCnt - u4SkipWeight;

                    u4SkipWeight = u4SkipCnt;
                    u4SkipWghtYx10 += (i4BinIdx + 1) * u4CurBinCnt * 10;
                }
                else if (u4SkipWeight + pHist[i4BinIdx] < u4SkipCnt)
                {
                    u4SkipWeight += pHist[i4BinIdx];
                    u4SkipWghtYx10 += (i4BinIdx + 1) * pHist[i4BinIdx] * 10;
                }

                u4Weight += pHist[i4BinIdx];
            }

            u4WghtYx10 = u4WghtYx10 - u4SkipWghtYx10;
            u4Weight = u4Weight - u4SkipWeight;
            pHistSpec->u4AvgYx10 = 470;
            if (u4Weight)
            {
                pHistSpec->u4AvgYx40 = (u4WghtYx10 * u4Unit * 4 + (u4Weight >> 1)) / u4Weight;
                pHistSpec->u4AvgYx10 = (pHistSpec->u4AvgYx40 + 2) >> 2;
            }
            else
            {
                pHistSpec->u4AvgYx40 = 1880;
            }
        }
        else
        {
            for (i4BinIdx = 0; i4BinIdx < pHistSpec->u4InputBins; i4BinIdx++)
            {
                if (pHist[i4BinIdx] > pHistSpec->u4MaxPcentx10)
                {
                    pHistSpec->u4MaxPcentx10 = pHist[i4BinIdx];
                    pHistSpec->u4MaxPcentY = u4Unit * i4BinIdx;
                }

                if (u4Weight + pHist[i4BinIdx] >= u4TargetCnt)
                {
                    MS_U32 u4CurBinCnt = u4TargetCnt - u4Weight;

                    u4WghtYx10 += i4BinIdx * u4CurBinCnt * 10;
                    u4Weight = u4TargetCnt;
                    pHistSpec->u4FinalBin = u4Unit * i4BinIdx;
                    if (handle->SyncFrameCnt)
                    {
                        if (handle->u2DbgLevel & 0x4)
                            CamOsPrintf("[%24s] u4Pcent:%4u, u4TotalCnt:%6u, u4TargetCnt:%6u, i4BinIdx:%2d, pHist[i4BinIdx]:%4u, u4Weight:%5u, u4WghtYx10:%6u\n",
                                        __FUNCTION__, u4Pcent, u4TotalCnt, u4TargetCnt, i4BinIdx, pHist[i4BinIdx], u4Weight, u4WghtYx10);
                    }
                    break;
                }

                u4WghtYx10 += i4BinIdx * 10 * pHist[i4BinIdx];

                if ((i4BinIdx % 10) == 0 && handle->SyncFrameCnt)
                {
                    if (handle->u2DbgLevel & 0x4)
                        CamOsPrintf("[%24s] u4Pcent:%4u, u4TotalCnt:%6u, u4TargetCnt:%6u, i4BinIdx:%2d, 0~5:%4hu/%4hu/%4hu/%4hu/%4hu/%4hu\n",
                                    __FUNCTION__, u4Pcent, u4TotalCnt, u4TargetCnt, i4BinIdx,
                                    pHist[(i4BinIdx < pHistSpec->u4InputBins - 1) ? i4BinIdx : pHistSpec->u4InputBins - 1],
                                    pHist[(i4BinIdx + 1 < pHistSpec->u4InputBins - 1) ? i4BinIdx + 1 : pHistSpec->u4InputBins - 1],
                                    pHist[(i4BinIdx + 2 < pHistSpec->u4InputBins - 1) ? i4BinIdx + 2 : pHistSpec->u4InputBins - 1],
                                    pHist[(i4BinIdx + 3 < pHistSpec->u4InputBins - 1) ? i4BinIdx + 3 : pHistSpec->u4InputBins - 1],
                                    pHist[(i4BinIdx + 4 < pHistSpec->u4InputBins - 1) ? i4BinIdx + 4 : pHistSpec->u4InputBins - 1],
                                    pHist[(i4BinIdx + 5 < pHistSpec->u4InputBins - 1) ? i4BinIdx + 5 : pHistSpec->u4InputBins - 1]);
                }

                if (u4SkipWeight < u4SkipCnt && u4SkipCnt < u4SkipWeight + pHist[i4BinIdx])
                {
                    MS_U32 u4CurBinCnt = u4SkipCnt - u4SkipWeight;

                    u4SkipWeight = u4SkipCnt;
                    u4SkipWghtYx10 += i4BinIdx * u4CurBinCnt * 10;
                }
                else if (u4SkipWeight + pHist[i4BinIdx] < u4SkipCnt)
                {
                    u4SkipWeight += pHist[i4BinIdx];
                    u4SkipWghtYx10 += i4BinIdx * 10 * pHist[i4BinIdx];
                }

                u4Weight += pHist[i4BinIdx];
            }

            u4WghtYx10 = u4WghtYx10 - u4SkipWghtYx10;
            u4Weight = u4Weight - u4SkipWeight;
            pHistSpec->u4AvgYx10 = 470;
            if (u4Weight)
            {
                pHistSpec->u4AvgYx40 = (u4WghtYx10 * u4Unit * 4 + (u4Weight >> 1)) / u4Weight;
                pHistSpec->u4AvgYx10 = (pHistSpec->u4AvgYx40 + 2) >> 2;
            }
            else
            {
                pHistSpec->u4AvgYx40 = 1880;
            }
        }
    }
    else if (pHistSpec->eHistOp == AE_HIST_OP_ACC_THD)
    {
        MS_U32 uTargetThd = (pHistSpec->u4TotalThd + (u4Unit >> 1)) / u4Unit;
        MS_U32 uSkipThd = (pHistSpec->u4SkipThd + (u4Unit >> 1)) / u4Unit;

        pHistSpec->u4AccPcentx10 = 0;
        u4AccCnt = 0;
        u4AccSkipCnt = 0;

        if (pHistSpec->eStartPoint == AE_TONE_BRIGHT)
        {
            if (uTargetThd >= uSkipThd)
                pHistSpec->bSkip = MS_FALSE;

            for (i4BinIdx = pHistSpec->u4InputBins - 1; i4BinIdx > uTargetThd; i4BinIdx--)
            {
                pHistSpec->u4AccPcentx10 += pHist[i4BinIdx];

                if (pHist[i4BinIdx] > pHistSpec->u4MaxPcentx10)
                {
                    pHistSpec->u4MaxPcentx10 = pHist[i4BinIdx];
                    pHistSpec->u4MaxPcentY = u4Unit * (i4BinIdx + 1) - 1;
                }

                u4AccCnt += pHist[i4BinIdx];
                u4WghtYx10 += (i4BinIdx + 1) * pHist[i4BinIdx] * 10;

                if (pHistSpec->bSkip == MS_TRUE && i4BinIdx > uSkipThd)
                {
                    u4AccSkipCnt += pHist[i4BinIdx];
                    u4SkipWghtYx10 += (i4BinIdx + 1) * pHist[i4BinIdx] * 10;
                }
            }

            u4Weight = u4AccCnt - u4AccSkipCnt;
        }
        else
        {
            if (uTargetThd <= uSkipThd)
                pHistSpec->bSkip = MS_FALSE;

            for (i4BinIdx = 0; i4BinIdx < uTargetThd; i4BinIdx++)
            {
                pHistSpec->u4AccPcentx10 += pHist[i4BinIdx];

                if (pHist[i4BinIdx] > pHistSpec->u4MaxPcentx10)
                {
                    pHistSpec->u4MaxPcentx10 = pHist[i4BinIdx];
                    pHistSpec->u4MaxPcentY = u4Unit * i4BinIdx;
                }

                u4AccCnt += pHist[i4BinIdx];
                u4WghtYx10 += i4BinIdx * pHist[i4BinIdx] * 10;

                if (pHistSpec->bSkip == MS_TRUE && i4BinIdx < uSkipThd)
                {
                    u4AccSkipCnt += pHist[i4BinIdx];
                    u4SkipWghtYx10 += i4BinIdx * pHist[i4BinIdx] * 10;
                }
            }

            u4Weight = u4AccCnt - u4AccSkipCnt;
        }

        u4WghtYx10 = u4WghtYx10 - u4SkipWghtYx10;

        pHistSpec->u4AccPcentx10 = (pHistSpec->u4AccPcentx10 * 1000 + (u4TotalCnt >> 1)) / u4TotalCnt;
        pHistSpec->u4AvgYx10 = 470;
        if (u4Weight)
        {
            pHistSpec->u4AvgYx40 = (u4WghtYx10 * u4Unit * 4 + (u4Weight >> 1)) / u4Weight;
            pHistSpec->u4AvgYx10 = (pHistSpec->u4AvgYx40 + 2) >> 2;
        }
        else
        {
            pHistSpec->u4AvgYx40 = 1880;
        }
    }

    return 0;
}

static MS_U32 pAE_CalSortYByPcent(cam_ae_handle_t *handle, MS_U8 idx, MS_CAM_BOOL bFromHigh, MS_U32 u4Pcent)
{
    MS_U16 u2BlockNum = handle->strAEStat.strWins[idx].NumX * handle->strAEStat.strWins[idx].NumY;
    MS_U32 u4UnitP = ((1000 / u2BlockNum) < 1) ? 1 : (1000 / u2BlockNum);
    MS_U16 u2Cnt = (u4Pcent < u4UnitP) ? 1 : u4Pcent / u4UnitP;
    MS_U32 u4Residue = u4Pcent % u4UnitP;
    MS_U32 u4AvgYx10 = 0;
    MS_S16 i;

    if (bFromHigh)
    {
        for (i = u2BlockNum - 1; i >= 0; i--)
        {
            if (u2Cnt == 0)
            {
                u4AvgYx10 += handle->strAEStat.strWins[idx].pSortedLumYx10[i] * u4Residue;
                break;
            }

            u4AvgYx10 += handle->strAEStat.strWins[idx].pSortedLumYx10[i] * u4UnitP;
            u2Cnt--;
        }
    }
    else
    {
        for (i = 0; i < u2BlockNum; i++)
        {
            if (i == u2Cnt)
            {
                u4AvgYx10 += handle->strAEStat.strWins[idx].pSortedLumYx10[i] * u4Residue;
                break;
            }

            u4AvgYx10 += handle->strAEStat.strWins[idx].pSortedLumYx10[i] * u4UnitP;
        }
    }

    u4AvgYx10 = (u4AvgYx10 + (u4Pcent >> 1)) / ((u4Pcent < 1) ? 1 : u4Pcent);

    return u4AvgYx10;
}

static MS_S32 pAE_CalPvExpo(cam_ae_handle_t *handle)
{
    MS_S32 i4TargetBV;
    MS_U64 nRemainder = 0;

    handle->pAE_CalSmoothExpo(handle);

    if (((handle->i4SmoothDeltaEV == 0) || (handle->u4DeltaEnergyRatio == 1024)) && (handle->bForceReCal == MS_FALSE))
    {
        handle->strNextLongExpo = handle->strApexCurExpo;
        return 0;
    }

    if (handle->bAutoFlickerFrequencyDetection == MS_TRUE)
    {
        handle->i4SmoothDeltaEV = 0;
        handle->u4DeltaEnergyRatio = 1024;
    }

    handle->strApexPreExpo = handle->strApexCurExpo;

    i4TargetBV = handle->strApexCurExpo.f4BVxBASE - handle->i4SmoothDeltaEV;
    i4TargetBV = CAM_OS_MIN(i4TargetBV, handle->strApexLongExpoTbl.Points[0].f4BVxBASE);
    i4TargetBV = CAM_OS_MAX(i4TargetBV, handle->strApexLongExpoTbl.Points[handle->pAE_GetExpTblMaxIdx(handle) - 1].f4BVxBASE);

    if ((handle->SyncFrameCnt != 0) && (handle->u2DbgLevel & 0x2))
    {
        CamOsPrintf("[%20s][%4d] TargetBV = %7d, BVxBASE = %10.2f, SmoothedDeltaEv = %6d, EVCompValue = %6d\n", __FUNCTION__, 6089,
                    i4TargetBV, handle->strApexCurExpo.f4BVxBASE, handle->i4SmoothDeltaEV, handle->i4EVCompValue);
    }

    if (handle->u2DbgLevel & 0x10)
    {
        handle->strPlainLongExpo.u8TargetTotalEnergy = CamOsMathDivU64(handle->strPlainLongExpo.u8PrevTotalEnergy * handle->u4DeltaEnergyRatio, 1024, &nRemainder);
        handle->strPlainLongExpo.u8TargetTotalEnergy = CAM_OS_MAX(handle->strPlainLongExpo.u8TargetTotalEnergy, handle->strPlainLongExpoTbl.TotalE[0]);
        handle->strPlainLongExpo.u8TargetTotalEnergy = CAM_OS_MIN(handle->strPlainLongExpoTbl.TotalE[handle->pAE_GetExpTblMaxIdx(handle) - 1], handle->strPlainLongExpo.u8TargetTotalEnergy);

        if ((handle->SyncFrameCnt != 0) && (handle->u2DbgLevel & 0x2))
        {
            CamOsPrintf("[%20s][%4d] TargetTotalEnergy - (Cur/Pre/DeltaRatio)= (%12llu / %12llu / %5u), (Min,Max) = (%12llu,%12llu)\n", __FUNCTION__, 6105,
                        handle->strPlainLongExpo.u8TargetTotalEnergy, handle->strPlainLongExpo.u8PrevTotalEnergy, handle->u4DeltaEnergyRatio,
                        handle->strPlainLongExpoTbl.TotalE[0], handle->strPlainLongExpoTbl.TotalE[handle->pAE_GetExpTblMaxIdx(handle) - 1]);
        }
    }

    handle->pAE_CalIntpApex(handle, i4TargetBV);

    if (handle->SyncFrameCnt != 0)
    {
        if (handle->u2DbgLevel & 0x2)
        {
            CamOsPrintf("[%20s][%4d] NextExpo :    TVxBASE = %8.2f,   SSVxBASE = %8.2f, DSVxBASE = %8.2f, AVxBASE = %8.2f, BVxBASE = %10.2f\n", __FUNCTION__, 6124,
                        handle->strNextLongExpo.f4TVxBASE, handle->strNextLongExpo.f4SSVxBASE, handle->strNextLongExpo.f4DSVxBASE,
                        handle->strNextLongExpo.f4AVxBASE, handle->strNextLongExpo.f4BVxBASE);
        }
        if ((handle->u2DbgLevel & 0x12) == 0x12)
        {
            CamOsPrintf("[%20s][%4d] NextExpo : SensorUSec = %6u, SensorGain = %6u,  ISPGain = %6u,   Fnx10 = %4hu\n", __FUNCTION__, 6134,
                        handle->strPlainLongExpo.u4SensorUSec, handle->strPlainLongExpo.u4SensorGain, handle->strPlainLongExpo.u4ISPGain,
                        handle->strPlainLongExpo.u2Fnx10);
        }
    }

    switch (handle->eExpMode)
    {
        case AE_MODE_A:
            handle->pAE_CalApexAuto2(handle, handle->strCalLongExpo.Lower, handle->strCalLongExpo.Upper, &handle->strNextLongExpo, &handle->strPlainLongExpo);
            if (handle->pAE_FurtherLimitOnAperture(handle))
                AE_ConvertNextExpoToExpoVal(handle, handle->strNextLongExpo, &handle->strPlainLongExpo);
            handle->pAE_LimitMinMax(handle, &handle->strNextLongExpo, &handle->strPlainLongExpo);
            handle->pAE_DoDeBanding(handle, &handle->strNextLongExpo, &handle->strPlainLongExpo);
            break;
        case AE_MODE_AV:
            handle->pAE_CalApexAV2(handle, handle->strCalLongExpo.Lower, handle->strCalLongExpo.Upper, &handle->strNextLongExpo);
            AE_ConvertNextExpoToExpoVal(handle, handle->strNextLongExpo, &handle->strPlainLongExpo);
            handle->pAE_LimitMinMax(handle, &handle->strNextLongExpo, &handle->strPlainLongExpo);
            handle->pAE_DoDeBanding(handle, &handle->strNextLongExpo, &handle->strPlainLongExpo);
            break;
        case AE_MODE_SV:
            handle->pAE_CalApexSV2(handle, handle->strCalLongExpo.Lower, handle->strCalLongExpo.Upper, &handle->strNextLongExpo);
            AE_ConvertNextExpoToExpoVal(handle, handle->strNextLongExpo, &handle->strPlainLongExpo);
            handle->pAE_LimitMinMax(handle, &handle->strNextLongExpo, &handle->strPlainLongExpo);
            handle->pAE_DoDeBanding(handle, &handle->strNextLongExpo, &handle->strPlainLongExpo);
            break;
        case AE_MODE_TV:
            handle->pAE_CalApexTV(handle, handle->strCalLongExpo.Lower, handle->strCalLongExpo.Upper, &handle->strNextLongExpo);
            AE_ConvertNextExpoToExpoVal(handle, handle->strNextLongExpo, &handle->strPlainLongExpo);
            handle->pAE_LimitMinMax(handle, &handle->strNextLongExpo, &handle->strPlainLongExpo);
            break;
        case AE_MODE_M:
            handle->strNextLongExpo.f4AVxBASE = handle->strManualLongExp.f4AVxBASE;
            handle->strNextLongExpo.f4TVxBASE = handle->strManualLongExp.f4TVxBASE;
            handle->strNextLongExpo.f4SSVxBASE = handle->strManualLongExp.f4SSVxBASE;
            handle->strNextLongExpo.f4DSVxBASE = handle->strManualLongExp.f4DSVxBASE;
            handle->strNextLongExpo.f4BVxBASE = handle->strNextLongExpo.f4AVxBASE + handle->strNextLongExpo.f4TVxBASE
                                              - (handle->strNextLongExpo.f4SSVxBASE + handle->strNextLongExpo.f4DSVxBASE);
            AE_ConvertNextExpoToExpoVal(handle, handle->strNextLongExpo, &handle->strPlainLongExpo);
            handle->pAE_LimitMinMax(handle, &handle->strNextLongExpo, &handle->strPlainLongExpo);
            handle->OneShotFrameCnt = handle->SyncFrameCnt + 6;
            break;
        default:
            break;
    }

    if (handle->SyncFrameCnt != 0)
    {
        if (handle->u2DbgLevel & 0x2)
        {
            CamOsPrintf("[%20s][%4d] NextExpo :    TVxBASE = %8.2f,   SSVxBASE = %8.2f, DSVxBASE = %8.2f, AVxBASE = %8.2f, BVxBASE = %10.2f\n", __FUNCTION__, 6202,
                        handle->strNextLongExpo.f4TVxBASE, handle->strNextLongExpo.f4SSVxBASE, handle->strNextLongExpo.f4DSVxBASE,
                        handle->strNextLongExpo.f4AVxBASE, handle->strNextLongExpo.f4BVxBASE);
        }
        if (handle->u2DbgLevel & 0x2)
        {
            CamOsPrintf("[%20s][%4d] NextExpo : SensorUSec = %6u, SensorGain = %6u,  ISPGain = %6u,   Fnx10 = %4hu\n", __FUNCTION__, 6209,
                        handle->strPlainLongExpo.u4SensorUSec, handle->strPlainLongExpo.u4SensorGain, handle->strPlainLongExpo.u4ISPGain,
                        handle->strPlainLongExpo.u2Fnx10);
        }
    }

    return 0;
}

static MS_S32 pAE_CalPvExpoShort(cam_ae_handle_t *handle)
{
    MS_S32 i4TargetBVShort;
    MS_U64 u8TargetTotalEnergyShort;
    MS_U64 nRemainder = 0;

    i4TargetBVShort = (MS_S32)(log2(AE_HDR_RATIO(handle)) * 16384) + handle->strNextLongExpo.f4BVxBASE - 163840;

    u8TargetTotalEnergyShort = CamOsMathDivU64(handle->strPlainLongExpo.u8TargetTotalEnergy << 10,
                                               AE_HDR_RATIO(handle), &nRemainder);

    handle->pAE_CalIntpApexShort(handle, i4TargetBVShort, u8TargetTotalEnergyShort);

    if (handle->SyncFrameCnt != 0)
    {
        if (handle->u2DbgLevel & 0x2)
            CamOsPrintf("[%20s][%4d] TargetBVShort = %6d\n", __FUNCTION__, 6255, i4TargetBVShort);
        if (handle->u2DbgLevel & 0x2)
        {
            CamOsPrintf("[%20s][%4d] NextExpoS :    TVxBASE = %8.2f,   SSVxBASE = %8.2f, DSVxBASE = %8.2f, AVxBASE = %8.2f, BVxBASE = %10.2f\n", __FUNCTION__, 6264,
                        handle->strNextShortExpo.f4TVxBASE, handle->strNextShortExpo.f4SSVxBASE, handle->strNextShortExpo.f4DSVxBASE,
                        handle->strNextShortExpo.f4AVxBASE, handle->strNextShortExpo.f4BVxBASE);
        }
        if ((handle->u2DbgLevel & 0x12) == 0x12)
        {
            CamOsPrintf("[%20s][%4d] NextExpoS : SensorUSec = %6u, SensorGain = %6u,  ISPGain = %6u,   Fnx10 = %4hu\n", __FUNCTION__, 6274,
                        handle->strPlainShortExpo.u4SensorUSec, handle->strPlainShortExpo.u4SensorGain, handle->strPlainShortExpo.u4ISPGain,
                        handle->strPlainShortExpo.u2Fnx10);
        }
    }

    switch (handle->eExpMode)
    {
        case AE_MODE_A:
        case AE_MODE_AV:
            handle->strNextShortExpo.f4BVxBASE = handle->strNextShortExpo.f4AVxBASE + handle->strNextShortExpo.f4TVxBASE
                                               - (handle->strNextShortExpo.f4SSVxBASE + handle->strNextShortExpo.f4DSVxBASE);
            if (handle->eHDRMode == 2)
                AE_CalApexSVforHDRShort(handle, &handle->strNextShortExpo, &handle->strPlainShortExpo);
            handle->pAE_LimitMinMax(handle, &handle->strNextShortExpo, &handle->strPlainShortExpo);
            if ((handle->bAutoFlickerFrequencyDetection == MS_FALSE) && (handle->strPowerLine.strParam.bEnable == MS_FALSE) && (handle->eHDRMode == 3))
                handle->pAE_DoDeBanding(handle, &handle->strNextShortExpo, &handle->strPlainShortExpo);
            break;
        case AE_MODE_SV:
            AE_CalApexSVforHDRShort(handle, &handle->strNextShortExpo, &handle->strPlainShortExpo);
            AE_ConvertNextExpoToExpoVal(handle, handle->strNextShortExpo, &handle->strPlainShortExpo);
            handle->pAE_LimitMinMax(handle, &handle->strNextShortExpo, &handle->strPlainShortExpo);
            if ((handle->bAutoFlickerFrequencyDetection == MS_FALSE) && (handle->strPowerLine.strParam.bEnable == MS_FALSE) && (handle->eHDRMode == 3))
                handle->pAE_DoDeBanding(handle, &handle->strNextShortExpo, &handle->strPlainShortExpo);
            break;
        case AE_MODE_TV:
            AE_CalApexTVforHDRShort(handle, &handle->strNextShortExpo);
            AE_ConvertNextExpoToExpoVal(handle, handle->strNextShortExpo, &handle->strPlainShortExpo);
            handle->pAE_LimitMinMax(handle, &handle->strNextShortExpo, &handle->strPlainShortExpo);
            break;
        case AE_MODE_M:
            handle->strNextShortExpo.f4TVxBASE = handle->strManualShortExp.f4TVxBASE;
            handle->strNextShortExpo.f4SSVxBASE = handle->strManualShortExp.f4SSVxBASE;
            handle->strNextShortExpo.f4DSVxBASE = handle->strManualShortExp.f4DSVxBASE;
            handle->strNextShortExpo.f4AVxBASE = handle->strManualShortExp.f4AVxBASE;
            if (handle->eHDRMode == 2)
            {
                handle->strNextShortExpo.f4SSVxBASE = handle->strNextLongExpo.f4SSVxBASE;
                handle->strNextShortExpo.f4DSVxBASE = handle->strNextLongExpo.f4DSVxBASE;
            }
            handle->strNextShortExpo.f4BVxBASE = handle->strNextShortExpo.f4AVxBASE + handle->strNextShortExpo.f4TVxBASE
                                               - (handle->strNextShortExpo.f4SSVxBASE + handle->strNextShortExpo.f4DSVxBASE);
            AE_ConvertNextExpoToExpoVal(handle, handle->strNextShortExpo, &handle->strPlainShortExpo);
            handle->pAE_LimitMinMax(handle, &handle->strNextShortExpo, &handle->strPlainShortExpo);
            break;
        default:
            break;
    }

    if (handle->SyncFrameCnt != 0)
    {
        if (handle->u2DbgLevel & 0x2)
        {
            CamOsPrintf("[%20s][%4d] NextExpoS :    TVxBASE = %8.2f,   SSVxBASE = %8.2f, DSVxBASE = %8.2f, AVxBASE = %8.2f, BVxBASE = %10.2f\n", __FUNCTION__, 6371,
                        handle->strNextShortExpo.f4TVxBASE, handle->strNextShortExpo.f4SSVxBASE, handle->strNextShortExpo.f4DSVxBASE,
                        handle->strNextShortExpo.f4AVxBASE, handle->strNextShortExpo.f4BVxBASE);
        }
        if (handle->u2DbgLevel & 0x2)
        {
            CamOsPrintf("[%20s][%4d] NextExpoS : SensorUSec = %6u, SensorGain = %6u,  ISPGain = %6u,   Fnx10 = %4hu\n", __FUNCTION__, 6378,
                        handle->strPlainShortExpo.u4SensorUSec, handle->strPlainShortExpo.u4SensorGain, handle->strPlainShortExpo.u4ISPGain,
                        handle->strPlainShortExpo.u2Fnx10);
        }
    }

    return 0;
}

MS_S32 pAE_CalSmoothExpo(cam_ae_handle_t *handle)
{
    MS_S32 i4Diff;
    MS_U32 u4NewTargetx10;
    MS_U32 u4TargetYx10;
    MS_U32 u4CurYx10;
    MS_S32 i4RatioDiff;
    MS_S32 i4Min;
    MS_U16 u2YOffset;

    u4TargetYx10 = CAM_OS_MIN(handle->u4EVTargetx10, 2550);
    u4CurYx10 = handle->u4CurYx10[0][handle->uCurYSyncIdx];

    if (handle->strUserParam.strConvSpeedExParam.bEnable != MS_FALSE)
    {
        MS_U32 u4NormYx10 = u4CurYx10 * CAM_OS_MIN(handle->u4EVTargetx10, handle->u4Targetx10) / CAM_OS_MAX(CAM_OS_MAX(handle->u4EVTargetx10, handle->u4Targetx10), 1);

        handle->u2CnvgRatio = CAM_OS_MAX(Interp_LUT(handle->strConvRatioLut, u4NormYx10), 10);
    }
    else
    {
        handle->strConvRatioLut.i4X[1] = u4TargetYx10;
        handle->strConvRatioLut.i4X[2] = u4TargetYx10;
        handle->u2CnvgRatio = CAM_OS_MAX(Interp_LUT(handle->strConvRatioLut, u4CurYx10), 10);
    }

    i4Min = (handle->u2CnvgRatio * CAM_OS_MAX(handle->u2ConvOutStableThd, handle->u2ConvIntoStableThd)) >> 10;
    i4Min = CAM_OS_MAX(i4Min, 3);

    i4Diff = u4TargetYx10 - u4CurYx10;
    i4RatioDiff = (handle->bOneShotCur == MS_TRUE) ? i4Diff : ((handle->u2CnvgRatio * i4Diff + 512) >> 10);
    if ((abs(i4RatioDiff) < i4Min) && (abs(i4Diff) > 0))
        i4RatioDiff = ((i4Diff > 0) ? 1 : -1) * CAM_OS_MIN(abs(i4Diff), i4Min);

    if (handle->bOneShotCur == MS_TRUE)
    {
        u4NewTargetx10 = u4TargetYx10;
        u2YOffset = 0;
    }
    else
    {
        u4NewTargetx10 = u4CurYx10 + i4RatioDiff;
        u2YOffset = 10;
    }
    handle->u4PredYx10 = u4NewTargetx10;

    handle->u4DeltaEnergyRatio = (CAM_OS_MAX(CAM_OS_MAX(u4CurYx10, u2YOffset) + i4RatioDiff, u4NewTargetx10) << 10) / CAM_OS_MAX(CAM_OS_MAX(u4CurYx10, u2YOffset), 1);
    handle->i4SmoothDeltaEV = log2(CAM_OS_MAX(CAM_OS_MAX(CAM_OS_MAX(u4CurYx10, u2YOffset) + i4RatioDiff, u4NewTargetx10), 1)) * 16384
                            - log2(CAM_OS_MAX(CAM_OS_MAX(u4CurYx10, u2YOffset), 1)) * 16384;

    if ((handle->SyncFrameCnt != 0) && (handle->u2DbgLevel & 0x1))
    {
        CamOsPrintf("[%20s][%4d] NewTarget/Target/CurY = %4u, %4u, %4u, RatioDiff = %4d (%6d), Diff = %4d (%4d), Min = %4d, Ratio = %4hu\n", __FUNCTION__, 6748,
                    u4NewTargetx10, u4TargetYx10, u4CurYx10, i4RatioDiff, handle->i4SmoothDeltaEV, i4Diff, i4Diff, i4Min, handle->u2CnvgRatio);
    }

    return 0;
}

MS_S32 pAE_CalIntpApex(cam_ae_handle_t *handle, MS_FLOAT f4BVxBASE)
{
    MS_S32 i4X1, i4X2;
    MS_S32 i4BVxBASE;
    MS_U64 u8X1, u8X2;
    MS_U64 nRemainder = 0;
    MS_U8 bRunNewWay;
    AE_CAL_EXPO *pCalExpoApex = &handle->strCalLongExpo;
    AE_APEX_EXPO *pOutExpoApex = &handle->strNextLongExpo;
    AE_EXPOVAL *pOutExpoValue = &handle->strPlainLongExpo;

    i4BVxBASE = f4BVxBASE;
    pCalExpoApex->i4TargetBV = i4BVxBASE;
    handle->pAE_CalApexTblIdx(handle, pCalExpoApex);

    i4X1 = handle->strApexLongExpoTbl.Points[pCalExpoApex->Lower].f4BVxBASE;
    i4X2 = handle->strApexLongExpoTbl.Points[pCalExpoApex->Upper].f4BVxBASE;
    pOutExpoApex->f4AVxBASE = Interp(i4X1, i4X2, handle->strApexLongExpoTbl.Points[pCalExpoApex->Lower].f4AVxBASE,
                                     handle->strApexLongExpoTbl.Points[pCalExpoApex->Upper].f4AVxBASE, i4BVxBASE);
    pOutExpoApex->f4TVxBASE = Interp(i4X1, i4X2, handle->strApexLongExpoTbl.Points[pCalExpoApex->Lower].f4TVxBASE,
                                     handle->strApexLongExpoTbl.Points[pCalExpoApex->Upper].f4TVxBASE, i4BVxBASE);
    pOutExpoApex->f4SSVxBASE = Interp(i4X1, i4X2, handle->strApexLongExpoTbl.Points[pCalExpoApex->Lower].f4SSVxBASE,
                                      handle->strApexLongExpoTbl.Points[pCalExpoApex->Upper].f4SSVxBASE, i4BVxBASE);
    pOutExpoApex->f4DSVxBASE = Interp(i4X1, i4X2, handle->strApexLongExpoTbl.Points[pCalExpoApex->Lower].f4DSVxBASE,
                                      handle->strApexLongExpoTbl.Points[pCalExpoApex->Upper].f4DSVxBASE, i4BVxBASE);
    pOutExpoApex->f4BVxBASE = f4BVxBASE;

    bRunNewWay = (handle->u2DbgLevel & 0x10)
              && (handle->strPlainLongExpoTbl.ExpoTbl[pCalExpoApex->Lower].u2FNumx10 == handle->strPlainLongExpoTbl.ExpoTbl[pCalExpoApex->Upper].u2FNumx10)
              && (((handle->strPlainLongExpoTbl.ExpoTbl[pCalExpoApex->Lower].u4USec == handle->strPlainLongExpoTbl.ExpoTbl[pCalExpoApex->Upper].u4USec)
                   && (handle->strPlainLongExpoTbl.ExpoTbl[pCalExpoApex->Lower].u4SensorGain == handle->strPlainLongExpoTbl.ExpoTbl[pCalExpoApex->Upper].u4SensorGain))
                  || ((handle->strPlainLongExpoTbl.ExpoTbl[pCalExpoApex->Lower].u4USec == handle->strPlainLongExpoTbl.ExpoTbl[pCalExpoApex->Upper].u4USec)
                      && (handle->strApexLongExpoTbl.Points[pCalExpoApex->Lower].f4DSVxBASE == handle->strApexLongExpoTbl.Points[pCalExpoApex->Upper].f4DSVxBASE))
                  || ((handle->strPlainLongExpoTbl.ExpoTbl[pCalExpoApex->Lower].u4SensorGain == handle->strPlainLongExpoTbl.ExpoTbl[pCalExpoApex->Upper].u4SensorGain)
                      && (handle->strApexLongExpoTbl.Points[pCalExpoApex->Lower].f4DSVxBASE == handle->strApexLongExpoTbl.Points[pCalExpoApex->Upper].f4DSVxBASE)));

    if (bRunNewWay)
    {
        u8X1 = handle->strPlainLongExpoTbl.TotalE[pCalExpoApex->Lower];
        u8X2 = handle->strPlainLongExpoTbl.TotalE[pCalExpoApex->Upper];

        pOutExpoValue->u2Fnx10 = InterpU64(u8X1, u8X2, handle->strPlainLongExpoTbl.ExpoTbl[pCalExpoApex->Lower].u2FNumx10,
                                           handle->strPlainLongExpoTbl.ExpoTbl[pCalExpoApex->Upper].u2FNumx10, pOutExpoValue->u8TargetTotalEnergy);
        pOutExpoValue->u4SensorUSec = InterpU64(u8X1, u8X2, handle->strPlainLongExpoTbl.ExpoTbl[pCalExpoApex->Lower].u4USec,
                                                handle->strPlainLongExpoTbl.ExpoTbl[pCalExpoApex->Upper].u4USec, pOutExpoValue->u8TargetTotalEnergy);
        pOutExpoValue->u4SensorGain = InterpU64(u8X1, u8X2, handle->strPlainLongExpoTbl.ExpoTbl[pCalExpoApex->Lower].u4SensorGain,
                                                handle->strPlainLongExpoTbl.ExpoTbl[pCalExpoApex->Upper].u4SensorGain, pOutExpoValue->u8TargetTotalEnergy);
        pOutExpoValue->u4ISPGain = CamOsMathDivU64(pOutExpoValue->u8TargetTotalEnergy * ((MS_U64)pOutExpoValue->u2Fnx10 * pOutExpoValue->u2Fnx10)
                                                   + (((MS_U64)pOutExpoValue->u4SensorUSec * pOutExpoValue->u4SensorGain) >> 1),
                                                   (MS_U64)pOutExpoValue->u4SensorUSec * pOutExpoValue->u4SensorGain, &nRemainder);
        pOutExpoValue->u4ISPGain = CAM_OS_MAX(pOutExpoValue->u4ISPGain,
                                              CamOsMathDivU64((MS_U64)handle->strPlainLongExpoTbl.ExpoTbl[pCalExpoApex->Upper].u4TotalGain << 10,
                                                              handle->strPlainLongExpoTbl.ExpoTbl[pCalExpoApex->Upper].u4SensorGain, &nRemainder));
    }
    else
    {
        AE_ConvertNextExpoToExpoVal(handle, *pOutExpoApex, pOutExpoValue);
    }

    return 0;
}

MS_S32 pAE_CalIntpApexShort(cam_ae_handle_t *handle, MS_FLOAT f4BVxBASE, MS_U64 u8TargetEnergy)
{
    MS_S32 i4X1, i4X2;
    MS_S32 i4BVxBASE;
    MS_U64 u8X1 = 0, u8X2 = 0;
    MS_U64 nRemainder = 0;
    MS_U8 bRunNewWay;
    AE_CAL_EXPO *pCalExpoShortApex = &handle->strCalShortExpo;
    AE_APEX_EXPO *pOutExpoShortApex = &handle->strNextShortExpo;
    AE_EXPOVAL *pOutExpoShortValue = &handle->strPlainShortExpo;

    i4BVxBASE = f4BVxBASE;
    pCalExpoShortApex->i4TargetBV = i4BVxBASE;
    handle->pAE_CalApexTblIdxShort(handle, pCalExpoShortApex);

    i4X1 = handle->strApexShortExpoTbl.Points[pCalExpoShortApex->Lower].f4BVxBASE;
    i4X2 = handle->strApexShortExpoTbl.Points[pCalExpoShortApex->Upper].f4BVxBASE;
    if (handle->u2DbgLevel & 0x10)
    {
        u8X1 = handle->strPlainShortExpoTbl.TotalE[pCalExpoShortApex->Lower];
        u8X2 = handle->strPlainShortExpoTbl.TotalE[pCalExpoShortApex->Upper];
    }

    pOutExpoShortApex->f4AVxBASE = Interp(i4X1, i4X2, handle->strApexShortExpoTbl.Points[pCalExpoShortApex->Lower].f4AVxBASE,
                                          handle->strApexShortExpoTbl.Points[pCalExpoShortApex->Upper].f4AVxBASE, i4BVxBASE);
    pOutExpoShortApex->f4TVxBASE = Interp(i4X1, i4X2, handle->strApexShortExpoTbl.Points[pCalExpoShortApex->Lower].f4TVxBASE,
                                          handle->strApexShortExpoTbl.Points[pCalExpoShortApex->Upper].f4TVxBASE, i4BVxBASE);
    pOutExpoShortApex->f4SSVxBASE = Interp(i4X1, i4X2, handle->strApexShortExpoTbl.Points[pCalExpoShortApex->Lower].f4SSVxBASE,
                                           handle->strApexShortExpoTbl.Points[pCalExpoShortApex->Upper].f4SSVxBASE, i4BVxBASE);
    pOutExpoShortApex->f4DSVxBASE = Interp(i4X1, i4X2, handle->strApexShortExpoTbl.Points[pCalExpoShortApex->Lower].f4DSVxBASE,
                                           handle->strApexShortExpoTbl.Points[pCalExpoShortApex->Upper].f4DSVxBASE, i4BVxBASE);
    pOutExpoShortApex->f4BVxBASE = f4BVxBASE;

    bRunNewWay = (handle->u2DbgLevel & 0x10)
              && (handle->strPlainShortExpoTbl.ExpoTbl[pCalExpoShortApex->Lower].u2FNumx10 == handle->strPlainShortExpoTbl.ExpoTbl[pCalExpoShortApex->Upper].u2FNumx10)
              && (((handle->strPlainShortExpoTbl.ExpoTbl[pCalExpoShortApex->Lower].u4USec == handle->strPlainShortExpoTbl.ExpoTbl[pCalExpoShortApex->Upper].u4USec)
                   && (handle->strPlainShortExpoTbl.ExpoTbl[pCalExpoShortApex->Lower].u4SensorGain == handle->strPlainShortExpoTbl.ExpoTbl[pCalExpoShortApex->Upper].u4SensorGain))
                  || ((handle->strPlainShortExpoTbl.ExpoTbl[pCalExpoShortApex->Lower].u4USec == handle->strPlainShortExpoTbl.ExpoTbl[pCalExpoShortApex->Upper].u4USec)
                      && (handle->strApexShortExpoTbl.Points[pCalExpoShortApex->Lower].f4DSVxBASE == handle->strApexShortExpoTbl.Points[pCalExpoShortApex->Upper].f4DSVxBASE))
                  || ((handle->strPlainShortExpoTbl.ExpoTbl[pCalExpoShortApex->Lower].u4SensorGain == handle->strPlainShortExpoTbl.ExpoTbl[pCalExpoShortApex->Upper].u4SensorGain)
                      && (handle->strApexShortExpoTbl.Points[pCalExpoShortApex->Lower].f4DSVxBASE == handle->strApexShortExpoTbl.Points[pCalExpoShortApex->Upper].f4DSVxBASE)));

    if (bRunNewWay)
    {
        pOutExpoShortValue->u2Fnx10 = InterpU64(u8X1, u8X2, handle->strPlainShortExpoTbl.ExpoTbl[pCalExpoShortApex->Lower].u2FNumx10,
                                                handle->strPlainShortExpoTbl.ExpoTbl[pCalExpoShortApex->Upper].u2FNumx10, u8TargetEnergy);
        pOutExpoShortValue->u4SensorUSec = InterpU64(u8X1, u8X2, handle->strPlainShortExpoTbl.ExpoTbl[pCalExpoShortApex->Lower].u4USec,
                                                     handle->strPlainShortExpoTbl.ExpoTbl[pCalExpoShortApex->Upper].u4USec, u8TargetEnergy);
        pOutExpoShortValue->u4SensorGain = InterpU64(u8X1, u8X2, handle->strPlainShortExpoTbl.ExpoTbl[pCalExpoShortApex->Lower].u4SensorGain,
                                                     handle->strPlainShortExpoTbl.ExpoTbl[pCalExpoShortApex->Upper].u4SensorGain, u8TargetEnergy);
        pOutExpoShortValue->u4ISPGain = CamOsMathDivU64(u8TargetEnergy,
                                                        CamOsMathDivU64((MS_U64)pOutExpoShortValue->u4SensorUSec * pOutExpoShortValue->u4SensorGain,
                                                                        pOutExpoShortValue->u2Fnx10 * pOutExpoShortValue->u2Fnx10, &nRemainder),
                                                        &nRemainder);
        pOutExpoShortValue->u4ISPGain = CAM_OS_MAX(pOutExpoShortValue->u4ISPGain,
                                                   CamOsMathDivU64((MS_U64)handle->strPlainShortExpoTbl.ExpoTbl[pCalExpoShortApex->Upper].u4TotalGain << 10,
                                                                   handle->strPlainShortExpoTbl.ExpoTbl[pCalExpoShortApex->Upper].u4SensorGain, &nRemainder));
    }
    else
    {
        AE_ConvertNextExpoToExpoVal(handle, *pOutExpoShortApex, pOutExpoShortValue);
    }

    return 0;
}

MS_S32 pAE_CalApexTblIdx(cam_ae_handle_t *handle, AE_CAL_EXPO *pCalExpoApex)
{
    MS_U8 idx;
    MS_U8 uNumPoints;

    uNumPoints = handle->pAE_GetExpTblMaxIdx(handle);

    if (pCalExpoApex->i4TargetBV >= handle->strApexLongExpoTbl.Points[0].f4BVxBASE)
    {
        pCalExpoApex->Upper = 0;
        pCalExpoApex->Lower = 0;
    }
    else if (pCalExpoApex->i4TargetBV <= handle->strApexLongExpoTbl.Points[uNumPoints - 1].f4BVxBASE)
    {
        pCalExpoApex->Lower = uNumPoints - 1;
        pCalExpoApex->Upper = uNumPoints - 1;
    }
    else
    {
        for (idx = 0; idx < uNumPoints; idx++)
        {
            if ((pCalExpoApex->i4TargetBV < handle->strApexLongExpoTbl.Points[idx].f4BVxBASE)
                && (pCalExpoApex->i4TargetBV >= handle->strApexLongExpoTbl.Points[idx + 1].f4BVxBASE))
            {
                pCalExpoApex->Upper = idx;
                pCalExpoApex->Lower = idx + 1;
                break;
            }
        }
    }

    if ((handle->SyncFrameCnt != 0) && (handle->u2DbgLevel & 0x2))
    {
        CamOsPrintf("[%20s][%4d] : BV = %8d, Total Number = %2hu, Upper = %2d(%10.2f), Lower = %2d(%10.2f)\n", __FUNCTION__, 7417,
                    pCalExpoApex->i4TargetBV, handle->strApexLongExpoTbl.u2NumPoints,
                    pCalExpoApex->Upper, handle->strApexLongExpoTbl.Points[pCalExpoApex->Upper].f4BVxBASE,
                    pCalExpoApex->Lower, handle->strApexLongExpoTbl.Points[pCalExpoApex->Lower].f4BVxBASE);
    }

    return 0;
}

MS_S32 pAE_CalApexTblIdxShort(cam_ae_handle_t *handle, AE_CAL_EXPO *pCalShortExpoApex)
{
    MS_U8 idx;
    MS_U8 uNumPoints;

    uNumPoints = handle->pAE_GetExpTblMaxIdxShort(handle);

    if (pCalShortExpoApex->i4TargetBV >= handle->strApexShortExpoTbl.Points[0].f4BVxBASE)
    {
        pCalShortExpoApex->Upper = 0;
        pCalShortExpoApex->Lower = 0;
    }
    else if (pCalShortExpoApex->i4TargetBV <= handle->strApexShortExpoTbl.Points[uNumPoints - 1].f4BVxBASE)
    {
        pCalShortExpoApex->Lower = uNumPoints - 1;
        pCalShortExpoApex->Upper = uNumPoints - 1;
    }
    else
    {
        for (idx = 0; idx < uNumPoints; idx++)
        {
            if ((pCalShortExpoApex->i4TargetBV < handle->strApexShortExpoTbl.Points[idx].f4BVxBASE)
                && (pCalShortExpoApex->i4TargetBV >= handle->strApexShortExpoTbl.Points[idx + 1].f4BVxBASE))
            {
                pCalShortExpoApex->Upper = idx;
                pCalShortExpoApex->Lower = idx + 1;
                break;
            }
        }
    }

    if ((handle->SyncFrameCnt != 0) && (handle->u2DbgLevel & 0x2))
    {
        CamOsPrintf("[%20s] %4d : BV = %8d, Total Number = %2hu, Upper = %2d(%10.2f), Lower = %2d(%10.2f)\n", __FUNCTION__, 7514,
                    pCalShortExpoApex->i4TargetBV, handle->strApexShortExpoTbl.u2NumPoints,
                    pCalShortExpoApex->Upper, handle->strApexShortExpoTbl.Points[pCalShortExpoApex->Upper].f4BVxBASE,
                    pCalShortExpoApex->Lower, handle->strApexShortExpoTbl.Points[pCalShortExpoApex->Lower].f4BVxBASE);
    }

    return 0;
}

static MS_S32 pAE_CalApexAuto2(cam_ae_handle_t *handle, MS_U8 Lower, MS_U8 Upper, AE_APEX_EXPO *pOutExpoApex, AE_EXPOVAL *pOutExpo)
{
    MS_FLOAT f4AVResL, i4TVResL, i4SSVResL, i4DSVResL;
    MS_FLOAT f4AVResU, i4TVResU, i4SSVResU, i4DSVResU;
    MS_FLOAT f4AVOut = 0, i4TVOut = 0, i4SSVOut = 0, i4DSVOut = 0;
    MS_FLOAT f4Delta = 0;
    MS_U32 u4ApectureResL = 0, u4ApectureResU = 0, u4ShutterResL = 0, u4ShutterResU = 0;
    MS_U32 u4SensorGainResL = 0, u4SensorGainResU = 0, u4ISPGainResL = 0, u4ISPGainResU = 0;
    MS_U32 u4ApectureOut = 0, u4ShutterOut = 0, u4SensorGainOut = 0, u4ISPGainOut = 0;
    MS_U32 u4EnergyRatio = 0;
    MS_U64 nRemainder = 0;

    if (handle->u2DbgLevel & 0x10)
    {
        u4ApectureResL = (handle->strPlainLongExpoTbl.ExpoTbl[Lower].u2FNumx10 * handle->strPlainLongExpoTbl.ExpoTbl[Lower].u2FNumx10 * 1024)
                       / (pOutExpo->u2Fnx10 * pOutExpo->u2Fnx10);
        u4ShutterResL = (handle->strPlainLongExpoTbl.ExpoTbl[Lower].u4USec << 10) / pOutExpo->u4SensorUSec;
        u4SensorGainResL = CamOsMathDivU64((MS_U64)handle->strPlainLongExpoTbl.ExpoTbl[Lower].u4SensorGain << 10, pOutExpo->u4SensorGain, &nRemainder);
        u4ISPGainResL = CamOsMathDivU64((MS_U64)handle->strPlainLongExpoTbl.ExpoTbl[Lower].u4TotalGain << 10,
                                        (MS_U64)handle->strPlainLongExpoTbl.ExpoTbl[Lower].u4SensorGain * pOutExpo->u4ISPGain, &nRemainder);
        u4ApectureResU = (handle->strPlainLongExpoTbl.ExpoTbl[Upper].u2FNumx10 * handle->strPlainLongExpoTbl.ExpoTbl[Upper].u2FNumx10 * 1024)
                       / (pOutExpo->u2Fnx10 * pOutExpo->u2Fnx10);
        u4ShutterResU = (handle->strPlainLongExpoTbl.ExpoTbl[Upper].u4USec << 10) / pOutExpo->u4SensorUSec;
        u4SensorGainResU = CamOsMathDivU64((MS_U64)handle->strPlainLongExpoTbl.ExpoTbl[Upper].u4SensorGain << 10, pOutExpo->u4SensorGain, &nRemainder);
        u4ISPGainResU = CamOsMathDivU64((MS_U64)handle->strPlainLongExpoTbl.ExpoTbl[Upper].u4TotalGain << 10,
                                        (MS_U64)handle->strPlainLongExpoTbl.ExpoTbl[Upper].u4SensorGain * pOutExpo->u4ISPGain, &nRemainder);
    }

    if (handle->pAE_FurtherLimitOnAperture(handle) == MS_FALSE)
    {
        if (handle->strApexLongExpoTbl.Points[Upper].f4AVxBASE != handle->strApexLongExpoTbl.Points[Lower].f4AVxBASE)
        {
            f4AVResL = pOutExpoApex->f4AVxBASE - handle->strApexLongExpoTbl.Points[Lower].f4AVxBASE;
            i4TVResL = pOutExpoApex->f4TVxBASE - handle->strApexLongExpoTbl.Points[Lower].f4TVxBASE;
            i4SSVResL = handle->strApexLongExpoTbl.Points[Lower].f4SSVxBASE - pOutExpoApex->f4SSVxBASE;
            i4DSVResL = handle->strApexLongExpoTbl.Points[Lower].f4DSVxBASE + 0x4000 - pOutExpoApex->f4DSVxBASE;
            f4AVResU = handle->strApexLongExpoTbl.Points[Upper].f4AVxBASE - pOutExpoApex->f4AVxBASE;
            i4TVResU = handle->strApexLongExpoTbl.Points[Upper].f4TVxBASE - pOutExpoApex->f4TVxBASE;
            i4SSVResU = pOutExpoApex->f4SSVxBASE - handle->strApexLongExpoTbl.Points[Upper].f4SSVxBASE;
            i4DSVResU = pOutExpoApex->f4DSVxBASE - handle->strApexLongExpoTbl.Points[Upper].f4DSVxBASE;

            if ((i4TVResL + i4SSVResL + i4DSVResL >= f4AVResU) && (i4SSVResL + i4DSVResL >= 0x2000))
            {
                f4AVOut = f4AVResU;
                f4Delta = -f4AVResU;
                if (handle->u2DbgLevel & 0x10)
                {
                    u4ApectureOut = handle->strPlainLongExpoTbl.ExpoTbl[Upper].u2FNumx10;
                    u4EnergyRatio = u4ApectureResU;
                }

                if (AE_FABS(f4Delta) < i4TVResL)
                {
                    if (i4TVResL > 0)
                    {
                        i4TVOut = f4Delta;
                        f4Delta = 0;
                    }
                }
                else
                {
                    i4TVOut = -i4TVResL;
                    f4Delta += i4TVResL;
                }
                if (handle->u2DbgLevel & 0x10)
                {
                    if (u4ShutterResL > u4EnergyRatio)
                    {
                        if (u4ShutterResL > 1024)
                        {
                            u4ShutterOut = (pOutExpo->u4SensorUSec * u4EnergyRatio) >> 10;
                            u4EnergyRatio = 1024;
                        }
                    }
                    else
                    {
                        u4ShutterOut = handle->strPlainLongExpoTbl.ExpoTbl[Lower].u4USec;
                        u4EnergyRatio = (u4EnergyRatio << 10) / u4ShutterResL;
                    }
                }

                if (AE_FABS(f4Delta) < i4SSVResL)
                {
                    if (i4SSVResL > 0)
                    {
                        i4SSVOut = f4Delta;
                        f4Delta = 0;
                    }
                }
                else
                {
                    i4SSVOut = i4SSVResL;
                    f4Delta -= i4SSVResL;
                }
                if (handle->u2DbgLevel & 0x10)
                {
                    if (u4SensorGainResL > u4EnergyRatio)
                    {
                        if (u4SensorGainResL > 1024)
                        {
                            u4SensorGainOut = (pOutExpo->u4SensorGain * u4EnergyRatio) >> 10;
                            u4EnergyRatio = 1024;
                        }
                    }
                    else
                    {
                        u4SensorGainOut = handle->strPlainLongExpoTbl.ExpoTbl[Lower].u4SensorGain;
                        u4EnergyRatio = (u4EnergyRatio << 10) / u4SensorGainResL;
                    }
                }

                if (AE_FABS(f4Delta) < i4DSVResL)
                {
                    if (i4DSVResL > 0)
                    {
                        i4DSVOut = f4Delta;
                        f4Delta = 0;
                    }
                }
                else
                {
                    i4DSVOut = i4DSVResL;
                    f4Delta -= i4DSVResL;
                }
                if (handle->u2DbgLevel & 0x10)
                {
                    if (u4ISPGainResL > u4EnergyRatio)
                    {
                        if (u4ISPGainResL > 1024)
                            u4ISPGainOut = (pOutExpo->u4ISPGain * u4EnergyRatio) >> 10;
                    }
                    else
                    {
                        u4ISPGainOut = (handle->strPlainLongExpoTbl.ExpoTbl[Lower].u4TotalGain << 10) / handle->strPlainLongExpoTbl.ExpoTbl[Lower].u4SensorGain;
                    }
                }

                pOutExpoApex->f4AVxBASE += f4AVOut;
                pOutExpoApex->f4TVxBASE += i4TVOut;
                pOutExpoApex->f4SSVxBASE += i4SSVOut;
                pOutExpoApex->f4DSVxBASE += i4DSVOut;
                if (handle->u2DbgLevel & 0x10)
                {
                    pOutExpo->u4SensorGain = u4SensorGainOut;
                    pOutExpo->u2Fnx10 = u4ApectureOut;
                    pOutExpo->u4SensorUSec = u4ShutterOut;
                    pOutExpo->u4ISPGain = u4ISPGainOut;
                }
            }
            else if ((i4TVResU + i4SSVResU + i4DSVResU >= f4AVResL) && (i4SSVResU + i4DSVResU >= 0x4000))
            {
                f4AVOut = f4AVResL;
                f4Delta = -f4AVResL;
                if (handle->u2DbgLevel & 0x10)
                {
                    u4ApectureOut = handle->strPlainLongExpoTbl.ExpoTbl[Lower].u2FNumx10;
                    u4EnergyRatio = u4ApectureResL;
                }

                if (AE_FABS(f4Delta) < i4TVResU)
                {
                    if (i4TVResU > 0)
                    {
                        i4TVOut = f4Delta;
                        f4Delta = 0;
                    }
                }
                else
                {
                    i4TVOut = -i4TVResU;
                    f4Delta += i4TVResU;
                }
                if (handle->u2DbgLevel & 0x10)
                {
                    if (u4ShutterResU > u4EnergyRatio)
                    {
                        if (u4ShutterResL > 1024)
                        {
                            u4ShutterOut = (pOutExpo->u4SensorUSec * u4EnergyRatio) >> 10;
                            u4EnergyRatio = 1024;
                        }
                    }
                    else
                    {
                        u4ShutterOut = handle->strPlainLongExpoTbl.ExpoTbl[Upper].u4USec;
                        u4EnergyRatio = (u4EnergyRatio << 10) / u4ShutterResU;
                    }
                }

                if (AE_FABS(f4Delta) < i4SSVResL)
                {
                    if (i4SSVResL > 0)
                    {
                        i4SSVOut = f4Delta;
                        f4Delta = 0;
                    }
                }
                else
                {
                    i4SSVOut = i4SSVResL;
                    f4Delta -= i4SSVResL;
                }
                if (handle->u2DbgLevel & 0x10)
                {
                    if (u4SensorGainResU > u4EnergyRatio)
                    {
                        if (u4SensorGainResU > 1024)
                        {
                            u4SensorGainOut = (pOutExpo->u4SensorGain * u4EnergyRatio) >> 10;
                            u4EnergyRatio = 1024;
                        }
                    }
                    else
                    {
                        u4SensorGainOut = handle->strPlainLongExpoTbl.ExpoTbl[Upper].u4SensorGain;
                        u4EnergyRatio = (u4EnergyRatio << 10) / u4SensorGainResU;
                    }
                }

                if (AE_FABS(f4Delta) < i4DSVResL)
                {
                    if (i4DSVResL > 0)
                    {
                        i4DSVOut = f4Delta;
                        f4Delta = 0;
                    }
                }
                else
                {
                    i4DSVOut = i4DSVResL;
                    f4Delta -= i4DSVResL;
                }
                if (handle->u2DbgLevel & 0x10)
                {
                    if (u4ISPGainResU > u4EnergyRatio)
                    {
                        if (u4ISPGainResU > 1024)
                            u4ISPGainOut = (pOutExpo->u4ISPGain * u4EnergyRatio) >> 10;
                    }
                    else
                    {
                        u4ISPGainOut = (handle->strPlainLongExpoTbl.ExpoTbl[Upper].u4TotalGain << 10) / handle->strPlainLongExpoTbl.ExpoTbl[Upper].u4SensorGain;
                    }
                }

                pOutExpoApex->f4AVxBASE -= f4AVOut;
                pOutExpoApex->f4TVxBASE -= i4TVOut;
                pOutExpoApex->f4SSVxBASE -= i4SSVOut;
                pOutExpoApex->f4DSVxBASE -= i4DSVOut;
                if (handle->u2DbgLevel & 0x10)
                {
                    pOutExpo->u2Fnx10 = u4ApectureOut;
                    pOutExpo->u4SensorUSec = u4ShutterOut;
                    pOutExpo->u4SensorGain = u4SensorGainOut;
                    pOutExpo->u4ISPGain = u4ISPGainOut;
                }
            }
        }
    }
    else
    {
        MS_U8 NumPoints;
        MS_FLOAT f4MaxTV;
        MS_FLOAT f4MinTV;
        MS_FLOAT f4MinSSV;
        MS_FLOAT f4MaxSSV;
        MS_FLOAT f4MinDSV;
        MS_FLOAT f4MaxDSV;
        MS_FLOAT f4MinAV;
        MS_FLOAT f4MaxAV;
        MS_FLOAT f4NewAV;
        MS_FLOAT f4AVDiff;
        MS_FLOAT f4TV;
        MS_FLOAT f4SSV;
        MS_FLOAT f4MinTotalDSV;
        MS_FLOAT f4MaxTotalDSV;
        MS_FLOAT f4DSV;
        AE_APEX_EXPO strInputExpo;

        NumPoints = handle->pAE_GetExpTblMaxIdx(handle);
        f4MaxTV = handle->strApexLongExpoTbl.Points[0].f4TVxBASE;
        f4MinTV = handle->strApexLongExpoTbl.Points[NumPoints - 1].f4TVxBASE;
        f4MinSSV = handle->strApexLongExpoTbl.Points[0].f4SSVxBASE;
        f4MaxSSV = handle->strApexLongExpoTbl.Points[NumPoints - 1].f4SSVxBASE;
        f4MinDSV = handle->strApexLongExpoTbl.Points[0].f4DSVxBASE;
        f4MaxDSV = handle->strApexLongExpoTbl.Points[NumPoints - 1].f4DSVxBASE;
        f4MinAV = handle->strApexLongExpoTbl.Points[0].f4AVxBASE;
        f4MaxAV = handle->strApexLongExpoTbl.Points[NumPoints - 1].f4AVxBASE;

        strInputExpo = *pOutExpoApex;
        f4NewAV = handle->pAE_FindClosestAV(handle, strInputExpo.f4AVxBASE, 2, 0);
        f4AVDiff = f4NewAV - strInputExpo.f4AVxBASE;
        pOutExpoApex->f4AVxBASE = f4NewAV;

        f4TV = strInputExpo.f4TVxBASE - f4AVDiff;
        if (f4TV < f4MinTV)
        {
            f4AVDiff = f4TV - f4MinTV;
            pOutExpoApex->f4TVxBASE = f4MinTV;
        }
        else if (f4TV > f4MaxTV)
        {
            f4AVDiff = f4TV - f4MaxTV;
            pOutExpoApex->f4TVxBASE = f4MaxTV;
        }
        else
        {
            pOutExpoApex->f4TVxBASE = f4TV;
            f4AVDiff = 0;
        }

        f4SSV = strInputExpo.f4SSVxBASE - f4AVDiff;
        if (f4SSV < f4MinSSV)
        {
            f4AVDiff = f4SSV - f4MinSSV;
            pOutExpoApex->f4SSVxBASE = f4MinSSV;
        }
        else if (f4SSV > f4MaxSSV)
        {
            f4AVDiff = f4SSV - f4MaxSSV;
            pOutExpoApex->f4SSVxBASE = f4MaxSSV;
        }
        else
        {
            pOutExpoApex->f4SSVxBASE = f4SSV;
            f4AVDiff = 0;
        }

        f4DSV = f4AVDiff + strInputExpo.f4DSVxBASE;
        f4MinTotalDSV = f4MinDSV;
        f4MaxTotalDSV = f4MaxDSV + 0x4000;
        if (f4DSV < f4MinTotalDSV)
        {
            f4AVDiff = f4DSV - f4MinTotalDSV;
            pOutExpoApex->f4DSVxBASE = f4MinTotalDSV;
        }
        else if (f4DSV > f4MaxTotalDSV)
        {
            f4AVDiff = f4DSV - f4MaxTotalDSV;
            pOutExpoApex->f4DSVxBASE = f4MaxTotalDSV;
        }
        else
        {
            pOutExpoApex->f4DSVxBASE = f4DSV;
            f4AVDiff = 0;
        }

        pOutExpoApex->f4BVxBASE = pOutExpoApex->f4AVxBASE + pOutExpoApex->f4TVxBASE - (pOutExpoApex->f4SSVxBASE + pOutExpoApex->f4DSVxBASE);
        if (f4AVDiff != 0)
        {
            CamOsPrintf("MAV:%8.2f, Max/Min TV:%8.2f,%8.2f, SSV:%8.2f,%8.2f, DSV:%8.2f,%8.2f, AV:%8.2f,%8.2f, AV/TV/SV Input:%8.2f,%8.2f,%8.2f Output:%8.2f,%8.2f,%8.2f\n",
                        handle->strManualLongExp.f4AVxBASE, f4MaxTV, f4MinTV, f4MaxSSV, f4MinSSV, f4MaxDSV, f4MinDSV, f4MaxAV, f4MinAV,
                        strInputExpo.f4AVxBASE, strInputExpo.f4TVxBASE, strInputExpo.f4SSVxBASE + strInputExpo.f4DSVxBASE,
                        pOutExpoApex->f4AVxBASE, pOutExpoApex->f4TVxBASE, pOutExpoApex->f4SSVxBASE + pOutExpoApex->f4DSVxBASE);
            CamOsPrintf("[%s] i4AVDiff:%8.2f\n", __FUNCTION__, f4AVDiff);
        }
    }

    pOutExpoApex->f4BVxBASE = pOutExpoApex->f4AVxBASE + pOutExpoApex->f4TVxBASE - (pOutExpoApex->f4SSVxBASE + pOutExpoApex->f4DSVxBASE);

    if ((handle->SyncFrameCnt != 0) && (handle->u2DbgLevel & 0x2))
    {
        CamOsPrintf("[%20s][%4d] Band = %2d, (PredY/TargetY/CurY)x10 = %4u,%4u,%4u IntpBV = %10.2f, Delta = %8.2f, ResOut = %8.2f,%8.2f,%8.2f,%8.2f\n", __FUNCTION__, 8377,
                    handle->eFlicker, handle->u4PredYx10, handle->u4SceneTargetx10, handle->u4CurYx10[0][handle->uCurYSyncIdx],
                    pOutExpoApex->f4BVxBASE, f4Delta, f4AVOut, i4TVOut, i4SSVOut, i4DSVOut);
    }

    return 0;
}

static MS_S32 pAE_CalApexAV2(cam_ae_handle_t *handle, MS_U8 Lower, MS_U8 Upper, AE_APEX_EXPO *pOutExpo)
{
    MS_U8 NumPoints;
    MS_FLOAT f4MaxTV;
    MS_FLOAT f4MinTV;
    MS_FLOAT f4MinSSV;
    MS_FLOAT f4MaxSSV;
    MS_FLOAT f4MinDSV;
    MS_FLOAT f4MaxDSV;
    MS_FLOAT f4MinAV;
    MS_FLOAT f4MaxAV;
    MS_FLOAT f4AVDiff;
    MS_FLOAT f4NewAV;
    MS_FLOAT f4TV;
    MS_FLOAT f4SSV;
    MS_FLOAT f4MinTotalDSV;
    MS_FLOAT f4MaxTotalDSV;
    MS_FLOAT f4DSV;
    AE_APEX_EXPO strInputExpo;

    NumPoints = handle->pAE_GetExpTblMaxIdx(handle);
    f4MaxTV = handle->strApexLongExpoTbl.Points[0].f4TVxBASE;
    f4MinTV = handle->strApexLongExpoTbl.Points[NumPoints - 1].f4TVxBASE;
    f4MinSSV = handle->strApexLongExpoTbl.Points[0].f4SSVxBASE;
    f4MaxSSV = handle->strApexLongExpoTbl.Points[NumPoints - 1].f4SSVxBASE;
    f4MinDSV = handle->strApexLongExpoTbl.Points[0].f4DSVxBASE;
    f4MaxDSV = handle->strApexLongExpoTbl.Points[NumPoints - 1].f4DSVxBASE;
    f4MinAV = handle->strApexLongExpoTbl.Points[0].f4AVxBASE;
    f4MaxAV = handle->strApexLongExpoTbl.Points[NumPoints - 1].f4AVxBASE;

    if (handle->strManualLongExp.f4AVxBASE > f4MinAV)
        handle->strManualLongExp.f4AVxBASE = f4MinAV;
    else if (handle->strManualLongExp.f4AVxBASE < f4MaxAV)
        handle->strManualLongExp.f4AVxBASE = f4MaxAV;

    strInputExpo = *pOutExpo;
    f4AVDiff = handle->strManualLongExp.f4AVxBASE - strInputExpo.f4AVxBASE;
    f4NewAV = handle->pAE_FindClosestAV(handle, strInputExpo.f4AVxBASE + f4AVDiff, 2, 0);
    f4AVDiff = f4NewAV - strInputExpo.f4AVxBASE;
    pOutExpo->f4AVxBASE = f4NewAV;

    f4TV = strInputExpo.f4TVxBASE - f4AVDiff;
    if (f4TV < f4MinTV)
    {
        f4AVDiff = f4TV - f4MinTV;
        pOutExpo->f4TVxBASE = f4MinTV;
    }
    else if (f4TV > f4MaxTV)
    {
        f4AVDiff = f4TV - f4MaxTV;
        pOutExpo->f4TVxBASE = f4MaxTV;
    }
    else
    {
        pOutExpo->f4TVxBASE = f4TV;
        f4AVDiff = 0;
    }

    f4SSV = strInputExpo.f4SSVxBASE - f4AVDiff;
    if (f4SSV < f4MinSSV)
    {
        f4AVDiff = f4SSV - f4MinSSV;
        pOutExpo->f4SSVxBASE = f4MinSSV;
    }
    else if (f4SSV > f4MaxSSV)
    {
        f4AVDiff = f4SSV - f4MaxSSV;
        pOutExpo->f4SSVxBASE = f4MaxSSV;
    }
    else
    {
        pOutExpo->f4SSVxBASE = f4SSV;
        f4AVDiff = 0;
    }

    f4DSV = f4AVDiff + strInputExpo.f4DSVxBASE;
    f4MinTotalDSV = f4MinDSV;
    f4MaxTotalDSV = f4MaxDSV + 0x4000;
    if (f4DSV < f4MinTotalDSV)
    {
        f4AVDiff = f4DSV - f4MinTotalDSV;
        pOutExpo->f4DSVxBASE = f4MinTotalDSV;
    }
    else if (f4DSV > f4MaxTotalDSV)
    {
        f4AVDiff = f4DSV - f4MaxTotalDSV;
        pOutExpo->f4DSVxBASE = f4MaxTotalDSV;
    }
    else
    {
        pOutExpo->f4DSVxBASE = f4DSV;
        f4AVDiff = 0;
    }

    pOutExpo->f4BVxBASE = pOutExpo->f4AVxBASE + pOutExpo->f4TVxBASE - (pOutExpo->f4SSVxBASE + pOutExpo->f4DSVxBASE);
    if (f4AVDiff != 0)
    {
        CamOsPrintf("MAV:%8.2f, Max/Min TV:%8.2f,%8.2f, SSV:%8.2f,%8.2f, DSV:%8.2f,%8.2f, AV:%8.2f,%8.2f, AV/TV/SV Input:%8.2f,%8.2f,%8.2f Output:%8.2f,%8.2f,%8.2f\n",
                    handle->strManualLongExp.f4AVxBASE, f4MaxTV, f4MinTV, f4MaxSSV, f4MinSSV, f4MaxDSV, f4MinDSV, f4MaxAV, f4MinAV,
                    strInputExpo.f4AVxBASE, strInputExpo.f4TVxBASE, strInputExpo.f4SSVxBASE + strInputExpo.f4DSVxBASE,
                    pOutExpo->f4AVxBASE, pOutExpo->f4TVxBASE, pOutExpo->f4SSVxBASE + pOutExpo->f4DSVxBASE);
        CamOsPrintf("[%s] f4AVDiff:%8.2f\n", __FUNCTION__, f4AVDiff);
    }

    return 0;
}

static MS_S32 pAE_CalApexSV2(cam_ae_handle_t *handle, MS_U8 Lower, MS_U8 Upper, AE_APEX_EXPO *pOutExpo)
{
    MS_U8 NumPoints;
    MS_FLOAT f4MaxTV;
    MS_FLOAT f4MinTV;
    MS_FLOAT f4MinSSV;
    MS_FLOAT f4MaxSSV;
    MS_FLOAT f4MinDSV;
    MS_FLOAT f4MaxDSV;
    MS_FLOAT f4MaxBV;
    MS_FLOAT f4MinBV;
    MS_FLOAT f4NewAV;
    MS_FLOAT f4TV;
    MS_FLOAT f4SVDiff;
    MS_U8 mode;
    AE_APEX_EXPO strInputExpo;

    NumPoints = handle->pAE_GetExpTblMaxIdx(handle);
    f4MaxTV = handle->strApexLongExpoTbl.Points[0].f4TVxBASE;
    f4MinTV = handle->strApexLongExpoTbl.Points[NumPoints - 1].f4TVxBASE;
    f4MinSSV = handle->strApexLongExpoTbl.Points[0].f4SSVxBASE;
    f4MaxSSV = handle->strApexLongExpoTbl.Points[NumPoints - 1].f4SSVxBASE;
    f4MinDSV = handle->strApexLongExpoTbl.Points[0].f4DSVxBASE;
    f4MaxDSV = handle->strApexLongExpoTbl.Points[NumPoints - 1].f4DSVxBASE;
    f4MaxBV = handle->strApexLongExpoTbl.Points[0].f4BVxBASE;
    f4MinBV = handle->strApexLongExpoTbl.Points[NumPoints - 1].f4BVxBASE;
    f4TV = pOutExpo->f4TVxBASE;

    if (handle->strManualLongExp.f4SSVxBASE > f4MaxSSV)
        handle->strManualLongExp.f4SSVxBASE = f4MaxSSV;
    else if (handle->strManualLongExp.f4SSVxBASE < f4MinSSV)
        handle->strManualLongExp.f4SSVxBASE = f4MinSSV;
    if (handle->strManualLongExp.f4DSVxBASE > f4MaxDSV)
        handle->strManualLongExp.f4DSVxBASE = f4MaxDSV;
    else if (handle->strManualLongExp.f4DSVxBASE < f4MinDSV)
        handle->strManualLongExp.f4DSVxBASE = f4MinDSV;

    strInputExpo = *pOutExpo;
    f4SVDiff = handle->strManualLongExp.f4SSVxBASE + handle->strManualLongExp.f4DSVxBASE - (strInputExpo.f4SSVxBASE + strInputExpo.f4DSVxBASE);

    if (handle->strManualLongExp.f4SSVxBASE > f4MaxSSV)
        pOutExpo->f4SSVxBASE = f4MaxSSV;
    else if (handle->strManualLongExp.f4SSVxBASE < f4MinSSV)
        pOutExpo->f4SSVxBASE = f4MinSSV;
    else
        pOutExpo->f4SSVxBASE = handle->strManualLongExp.f4SSVxBASE;
    if (handle->strManualLongExp.f4DSVxBASE > f4MaxDSV)
        pOutExpo->f4DSVxBASE = f4MaxDSV;
    else if (handle->strManualLongExp.f4DSVxBASE < f4MinDSV)
        pOutExpo->f4DSVxBASE = f4MinDSV;
    else
        pOutExpo->f4DSVxBASE = handle->strManualLongExp.f4DSVxBASE;

    if (strInputExpo.f4TVxBASE + strInputExpo.f4AVxBASE + f4SVDiff > f4MaxBV + f4MinSSV + f4MinDSV)
        f4SVDiff = f4MaxBV + f4MinSSV + f4MinDSV - (strInputExpo.f4TVxBASE + strInputExpo.f4AVxBASE);
    if (strInputExpo.f4TVxBASE + strInputExpo.f4AVxBASE + f4SVDiff < f4MinBV + f4MaxSSV + f4MaxDSV)
        f4SVDiff = f4MinBV + f4MaxSSV + f4MaxDSV - (strInputExpo.f4TVxBASE + strInputExpo.f4AVxBASE);

    if ((f4SVDiff + f4TV < f4MinTV) || (f4SVDiff + f4TV > f4MaxTV))
    {
        mode = (f4SVDiff >= 0) ? 1 : 0;
        f4NewAV = handle->pAE_FindClosestAV(handle, f4SVDiff + strInputExpo.f4AVxBASE, mode, 0);
        f4SVDiff = f4NewAV - pOutExpo->f4AVxBASE + f4SVDiff;
        pOutExpo->f4AVxBASE = f4NewAV;
    }
    else
    {
        f4NewAV = handle->pAE_FindClosestAV(handle, strInputExpo.f4AVxBASE, 2, 0);
        f4SVDiff = f4NewAV - pOutExpo->f4AVxBASE + f4SVDiff;
        pOutExpo->f4AVxBASE = f4NewAV;
    }

    f4TV = f4SVDiff + f4TV;
    if (f4TV < f4MinTV)
    {
        f4SVDiff = f4TV - f4MinTV;
        pOutExpo->f4TVxBASE = f4MinTV;
    }
    else if (f4TV > f4MaxTV)
    {
        f4SVDiff = f4TV - f4MaxTV;
        pOutExpo->f4TVxBASE = f4MaxTV;
    }
    else
    {
        pOutExpo->f4TVxBASE = f4TV;
        f4SVDiff = 0;
    }

    pOutExpo->f4BVxBASE = pOutExpo->f4AVxBASE + pOutExpo->f4TVxBASE - (pOutExpo->f4SSVxBASE + pOutExpo->f4DSVxBASE);
    if (f4SVDiff != 0)
    {
        CamOsPrintf("MSV:%8.2f, SVDiff:%8.2f, Max/Min TV:%8.2f,%8.2f, SSV:%8.2f,%8.2f, DSV:%8.2f,%8.2f, AV/TV/SV Input:%8.2f,%8.2f,%8.2f Output:%8.2f,%8.2f,%8.2f \n",
                    handle->strManualLongExp.f4SSVxBASE + handle->strManualLongExp.f4DSVxBASE, f4SVDiff, f4MaxTV, f4MinTV, f4MaxSSV, f4MinSSV,
                    f4MaxDSV, f4MinDSV, strInputExpo.f4AVxBASE, strInputExpo.f4TVxBASE, strInputExpo.f4SSVxBASE + strInputExpo.f4DSVxBASE,
                    pOutExpo->f4AVxBASE, pOutExpo->f4TVxBASE, pOutExpo->f4SSVxBASE + pOutExpo->f4DSVxBASE);
    }

    return 0;
}

MS_S32 AE_CalRGBIRTargetwithSmooth(cam_ae_handle_t *handle)
{
    return 0;
}

MS_S32 AE_CalApexSVforHDRShort(cam_ae_handle_t *handle, AE_APEX_EXPO *pOutExpoApex, AE_EXPOVAL *pOutExpo)
{
    MS_U8 NumPoints;
    MS_FLOAT f4MaxTV;
    MS_FLOAT f4MinTV;
    MS_FLOAT f4MinSSV;
    MS_FLOAT f4MaxSSV;
    MS_FLOAT f4MinDSV;
    MS_FLOAT f4MaxDSV;
    MS_FLOAT f4TV;
    MS_FLOAT f4SVDiff;
    MS_U32 u4SensorGainOri;
    MS_U32 u4ISPGainOri;
    MS_U64 nRemainder = 0;
    MS_U64 nDividend;
    MS_U64 nDivisor;

    NumPoints = handle->pAE_GetExpTblMaxIdxShort(handle);
    f4MaxTV = handle->strApexShortExpoTbl.Points[0].f4TVxBASE;
    f4MinTV = handle->strApexShortExpoTbl.Points[NumPoints - 1].f4TVxBASE;
    f4MinSSV = handle->strApexShortExpoTbl.Points[0].f4SSVxBASE;
    f4MaxSSV = handle->strApexShortExpoTbl.Points[NumPoints - 1].f4SSVxBASE;
    f4MinDSV = handle->strApexShortExpoTbl.Points[0].f4DSVxBASE;
    f4MaxDSV = handle->strApexShortExpoTbl.Points[NumPoints - 1].f4DSVxBASE;
    f4TV = pOutExpoApex->f4TVxBASE;
    u4SensorGainOri = pOutExpo->u4SensorGain;
    u4ISPGainOri = pOutExpo->u4ISPGain;

    if (handle->eHDRMode == 2)
    {
        f4SVDiff = handle->strNextLongExpo.f4SSVxBASE + handle->strNextLongExpo.f4DSVxBASE - (pOutExpoApex->f4SSVxBASE + pOutExpoApex->f4DSVxBASE);
        pOutExpoApex->f4SSVxBASE = handle->strNextLongExpo.f4SSVxBASE;
        pOutExpoApex->f4DSVxBASE = handle->strNextLongExpo.f4DSVxBASE;
        pOutExpo->u4SensorGain = handle->strPlainLongExpo.u4SensorGain;
    }
    else
    {
        if (handle->strManualShortExp.f4SSVxBASE > f4MaxSSV)
            handle->strManualShortExp.f4SSVxBASE = f4MaxSSV;
        else if (handle->strManualShortExp.f4SSVxBASE < f4MinSSV)
            handle->strManualShortExp.f4SSVxBASE = f4MinSSV;
        f4SVDiff = handle->strManualShortExp.f4SSVxBASE + handle->strManualShortExp.f4DSVxBASE - (pOutExpoApex->f4SSVxBASE + pOutExpoApex->f4DSVxBASE);
        pOutExpoApex->f4SSVxBASE = handle->strManualShortExp.f4SSVxBASE;
        if (handle->strNextLongExpo.f4DSVxBASE > f4MaxDSV)
            pOutExpoApex->f4DSVxBASE = f4MaxDSV;
        else if (handle->strNextLongExpo.f4DSVxBASE < f4MinDSV)
            pOutExpoApex->f4DSVxBASE = f4MinDSV;
        else
            pOutExpoApex->f4DSVxBASE = handle->strNextLongExpo.f4DSVxBASE;
        pOutExpo->u4SensorGain = handle->strUserParam.strPlainShortExpo.u4SensorGain;
    }
    pOutExpo->u4ISPGain = handle->strPlainLongExpo.u4ISPGain;

    f4TV = f4SVDiff + f4TV;
    if (f4TV < f4MinTV)
    {
        f4SVDiff = f4TV - f4MinTV;
        pOutExpoApex->f4TVxBASE = f4MinTV;
        pOutExpo->u4SensorUSec = handle->strPlainShortExpoTbl.ExpoTbl[NumPoints - 1].u4USec;
    }
    else if (f4TV > f4MaxTV)
    {
        f4SVDiff = f4TV - f4MaxTV;
        pOutExpoApex->f4TVxBASE = f4MaxTV;
        pOutExpo->u4SensorUSec = handle->strPlainShortExpoTbl.ExpoTbl[0].u4USec;
    }
    else
    {
        pOutExpoApex->f4TVxBASE = f4TV;
        nDividend = (MS_U64)u4SensorGainOri * pOutExpo->u4SensorUSec * u4ISPGainOri;
        nDivisor = (MS_U64)pOutExpo->u4SensorGain * pOutExpo->u4ISPGain;
        nDivisor = CAM_OS_MAX(nDivisor, 1024);
        pOutExpo->u4SensorUSec = CAM_OS_MAX(CamOsMathDivU64(nDividend, nDivisor, &nRemainder), handle->strPlainShortExpoTbl.ExpoTbl[0].u4USec);
        f4SVDiff = 0;
    }

    pOutExpoApex->f4BVxBASE = pOutExpoApex->f4AVxBASE + pOutExpoApex->f4TVxBASE - (pOutExpoApex->f4SSVxBASE + pOutExpoApex->f4DSVxBASE);
    return 0;
}

static MS_S32 pAE_CalApexTV(cam_ae_handle_t *handle, MS_U8 Lower, MS_U8 Upper, AE_APEX_EXPO *pOutExpo)
{
    MS_U8 NumPoints;
    MS_FLOAT f4MinSV;
    MS_FLOAT f4MaxSV;
    MS_FLOAT f4MaxBV;
    MS_FLOAT f4MinBV;
    MS_FLOAT f4MaxTV;
    MS_FLOAT f4MinTV;
    MS_FLOAT f4TVDiff;
    MS_FLOAT f4SV;
    MS_FLOAT f4AVDiff;
    MS_U8 mode;
    MS_FLOAT f4MinTotalSV;
    MS_FLOAT f4MaxTotalSV;
    AE_APEX_EXPO strInputExpo;

    NumPoints = handle->pAE_GetExpTblMaxIdx(handle);
    f4MinSV = handle->strApexLongExpoTbl.Points[0].f4DSVxBASE + handle->strApexLongExpoTbl.Points[0].f4SSVxBASE;
    f4MaxSV = handle->strApexLongExpoTbl.Points[NumPoints - 1].f4DSVxBASE + handle->strApexLongExpoTbl.Points[NumPoints - 1].f4SSVxBASE;
    f4MaxBV = handle->strApexLongExpoTbl.Points[0].f4BVxBASE;
    f4MinBV = handle->strApexLongExpoTbl.Points[NumPoints - 1].f4BVxBASE;
    f4MaxTV = handle->strApexLongExpoTbl.Points[0].f4TVxBASE;
    f4MinTV = handle->strApexLongExpoTbl.Points[NumPoints - 1].f4TVxBASE;

    if (handle->strManualLongExp.f4TVxBASE > f4MaxTV)
        handle->strManualLongExp.f4TVxBASE = f4MaxTV;
    else if (handle->strManualLongExp.f4TVxBASE < f4MinTV)
        handle->strManualLongExp.f4TVxBASE = f4MinTV;

    f4MaxTotalSV = f4MaxBV + f4MinSV;
    f4MinTotalSV = f4MinBV + f4MaxSV;
    strInputExpo = *pOutExpo;
    f4SV = strInputExpo.f4SSVxBASE + strInputExpo.f4DSVxBASE;

    f4TVDiff = handle->strManualLongExp.f4TVxBASE - strInputExpo.f4TVxBASE;
    if (strInputExpo.f4TVxBASE + strInputExpo.f4AVxBASE + f4TVDiff > f4MaxTotalSV)
        f4TVDiff = f4MaxTotalSV - (strInputExpo.f4TVxBASE + strInputExpo.f4AVxBASE);
    if (strInputExpo.f4TVxBASE + strInputExpo.f4AVxBASE + f4TVDiff < f4MinTotalSV)
        f4TVDiff = f4MinTotalSV - (strInputExpo.f4TVxBASE + strInputExpo.f4AVxBASE);
    pOutExpo->f4TVxBASE = strInputExpo.f4TVxBASE + f4TVDiff;

    if ((f4TVDiff + f4SV < f4MinSV) || (f4TVDiff + f4SV > f4MaxSV))
    {
        MS_FLOAT f4NewAV;

        mode = (f4TVDiff <= 0) ? 1 : 0;
        f4NewAV = handle->pAE_FindClosestAV(handle, strInputExpo.f4AVxBASE - f4TVDiff, mode, 0);
        f4AVDiff = f4NewAV - pOutExpo->f4AVxBASE + f4TVDiff;
        pOutExpo->f4AVxBASE = f4NewAV;
    }
    else
    {
        MS_FLOAT f4NewAV;

        f4NewAV = handle->pAE_FindClosestAV(handle, strInputExpo.f4AVxBASE, 2, 0);
        f4AVDiff = f4NewAV - pOutExpo->f4AVxBASE + f4TVDiff;
        pOutExpo->f4AVxBASE = f4NewAV;
    }

    if (f4AVDiff + f4SV < f4MinSV)
    {
        f4TVDiff = f4AVDiff + f4SV - f4MinSV;
        pOutExpo->f4DSVxBASE = handle->strApexLongExpoTbl.Points[0].f4DSVxBASE;
        pOutExpo->f4SSVxBASE = handle->strApexLongExpoTbl.Points[0].f4SSVxBASE;
    }
    else if (f4AVDiff + f4SV > f4MaxSV)
    {
        pOutExpo->f4DSVxBASE = handle->strApexLongExpoTbl.Points[NumPoints - 1].f4DSVxBASE;
        pOutExpo->f4SSVxBASE = handle->strApexLongExpoTbl.Points[NumPoints - 1].f4SSVxBASE;
        f4TVDiff = f4AVDiff + f4SV - f4MaxSV;
    }
    else
    {
        MS_FLOAT f4MinSSV;
        MS_FLOAT f4MaxSSV;
        MS_FLOAT f4SSV;

        f4MinSSV = handle->strApexLongExpoTbl.Points[0].f4SSVxBASE;
        f4MaxSSV = handle->strApexLongExpoTbl.Points[NumPoints - 1].f4SSVxBASE;
        f4SSV = f4AVDiff + pOutExpo->f4SSVxBASE;
        if (f4SSV < f4MinSSV)
        {
            f4AVDiff = f4SSV - f4MinSSV;
            pOutExpo->f4SSVxBASE = f4MinSSV;
        }
        else if (f4SSV > f4MaxSSV)
        {
            f4AVDiff = f4SSV - f4MaxSSV;
            pOutExpo->f4SSVxBASE = f4MaxSSV;
        }
        else
        {
            pOutExpo->f4SSVxBASE = f4SSV;
            f4AVDiff = 0;
        }
        pOutExpo->f4DSVxBASE = f4AVDiff + pOutExpo->f4DSVxBASE;
        f4TVDiff = 0;
    }

    pOutExpo->f4BVxBASE = pOutExpo->f4AVxBASE + pOutExpo->f4TVxBASE - (pOutExpo->f4SSVxBASE + pOutExpo->f4DSVxBASE);
    if (f4TVDiff != 0)
    {
        CamOsPrintf("[%s] MTV: %8.2f, Max/Min SV:%8.2f,%8.2f, AV/TV/SV Input:%8.2f,%8.2f,%8.2f Output:%8.2f,%8.2f,%8.2f\n", __FUNCTION__,
                    handle->strManualLongExp.f4TVxBASE, f4MaxSV, f4MinSV, strInputExpo.f4AVxBASE, strInputExpo.f4TVxBASE, f4SV,
                    pOutExpo->f4AVxBASE, pOutExpo->f4TVxBASE, pOutExpo->f4SSVxBASE + pOutExpo->f4DSVxBASE);
        CamOsPrintf("[%s] TVDiff:%8.2f\n", __FUNCTION__, f4TVDiff);
    }

    return 0;
}

MS_S32 AE_CalApexTVforHDRShort(cam_ae_handle_t *handle, AE_APEX_EXPO *pOutExpo)
{
    MS_U8 NumPoints;
    MS_FLOAT f4MinSV;
    MS_FLOAT f4MaxSV;
    MS_FLOAT f4MaxBV;
    MS_FLOAT f4MinBV;
    MS_FLOAT f4MaxTV;
    MS_FLOAT f4MinTV;
    MS_FLOAT f4MinSSV;
    MS_FLOAT f4MaxSSV;
    MS_FLOAT f4MinDSV;
    MS_FLOAT f4MaxDSV;
    MS_FLOAT f4TVDiff;
    MS_FLOAT f4SV;
    AE_APEX_EXPO strInputExpo;

    NumPoints = handle->pAE_GetExpTblMaxIdxShort(handle);
    f4MinSSV = handle->strApexShortExpoTbl.Points[0].f4SSVxBASE;
    f4MinDSV = handle->strApexShortExpoTbl.Points[0].f4DSVxBASE;
    f4MinSV = f4MinDSV + f4MinSSV;
    f4MaxBV = handle->strApexShortExpoTbl.Points[0].f4BVxBASE;
    f4MinBV = handle->strApexShortExpoTbl.Points[NumPoints - 1].f4BVxBASE;
    f4MaxSSV = handle->strApexShortExpoTbl.Points[NumPoints - 1].f4SSVxBASE;
    f4MaxDSV = handle->strApexShortExpoTbl.Points[NumPoints - 1].f4DSVxBASE;
    f4MaxSV = f4MaxDSV + f4MaxSSV;
    f4MaxTV = handle->strApexShortExpoTbl.Points[0].f4TVxBASE;
    f4MinTV = handle->strApexShortExpoTbl.Points[NumPoints - 1].f4TVxBASE;

    if (handle->strManualShortExp.f4TVxBASE > f4MaxTV)
        handle->strManualShortExp.f4TVxBASE = f4MaxTV;
    else if (handle->strManualShortExp.f4TVxBASE < f4MinTV)
        handle->strManualShortExp.f4TVxBASE = f4MinTV;

    strInputExpo = *pOutExpo;
    f4SV = strInputExpo.f4SSVxBASE + strInputExpo.f4DSVxBASE;

    f4TVDiff = handle->strManualShortExp.f4TVxBASE - strInputExpo.f4TVxBASE;
    if (strInputExpo.f4TVxBASE + strInputExpo.f4AVxBASE + f4TVDiff > f4MaxBV + f4MinSV)
        f4TVDiff = f4MaxBV + f4MinSV - (strInputExpo.f4TVxBASE + strInputExpo.f4AVxBASE);
    if (strInputExpo.f4TVxBASE + strInputExpo.f4AVxBASE + f4TVDiff < f4MinBV + f4MaxSV)
        f4TVDiff = f4MinBV + f4MaxSV - (strInputExpo.f4TVxBASE + strInputExpo.f4AVxBASE);
    pOutExpo->f4TVxBASE = strInputExpo.f4TVxBASE + f4TVDiff;

    if (f4TVDiff + f4SV < f4MinSV)
    {
        f4TVDiff = f4TVDiff + f4SV - f4MinSV;
        pOutExpo->f4SSVxBASE = handle->strApexShortExpoTbl.Points[0].f4SSVxBASE;
    }
    else if (f4TVDiff + f4SV > f4MaxSV)
    {
        f4TVDiff = f4TVDiff + f4SV - f4MaxSV;
        pOutExpo->f4SSVxBASE = handle->strApexShortExpoTbl.Points[NumPoints - 1].f4SSVxBASE;
    }
    else if (strInputExpo.f4SSVxBASE + f4TVDiff < f4MinSSV)
    {
        pOutExpo->f4SSVxBASE = f4MinSSV;
        f4TVDiff = pOutExpo->f4SSVxBASE + f4TVDiff - f4MinSSV;
    }
    else if (strInputExpo.f4SSVxBASE + f4TVDiff > f4MaxSSV)
    {
        pOutExpo->f4SSVxBASE = f4MaxSSV;
        f4TVDiff = pOutExpo->f4SSVxBASE + f4TVDiff - f4MaxSSV;
    }
    else
    {
        pOutExpo->f4SSVxBASE = strInputExpo.f4SSVxBASE + f4TVDiff;
        f4TVDiff = 0;
    }

    if (handle->eHDRMode == 2)
    {
        if (handle->strNextLongExpo.f4SSVxBASE > f4MaxSSV)
            pOutExpo->f4SSVxBASE = f4MaxSSV;
        else if (handle->strNextLongExpo.f4SSVxBASE < f4MinSSV)
            pOutExpo->f4SSVxBASE = f4MinSSV;
        else
            pOutExpo->f4SSVxBASE = handle->strNextLongExpo.f4SSVxBASE;
        if (handle->strNextLongExpo.f4DSVxBASE > f4MaxDSV)
            pOutExpo->f4DSVxBASE = f4MaxDSV;
        else if (handle->strNextLongExpo.f4DSVxBASE < f4MinDSV)
            pOutExpo->f4DSVxBASE = f4MinDSV;
        else
            pOutExpo->f4DSVxBASE = handle->strNextLongExpo.f4DSVxBASE;
    }

    pOutExpo->f4BVxBASE = pOutExpo->f4AVxBASE + pOutExpo->f4TVxBASE - (pOutExpo->f4SSVxBASE + pOutExpo->f4DSVxBASE);
    if (f4TVDiff != 0)
    {
        CamOsPrintf("[%s]MTV: %8.2f, Max/Min SV:%8.2f,%8.2f, AV/TV/SV Input:%8.2f,%8.2f,%8.2f Output:%8.2f,%8.2f,%8.2f\n", __FUNCTION__,
                    handle->strManualLongExp.f4TVxBASE, f4MaxSV, f4MinSV, strInputExpo.f4AVxBASE, strInputExpo.f4TVxBASE, f4SV,
                    pOutExpo->f4AVxBASE, pOutExpo->f4TVxBASE, pOutExpo->f4SSVxBASE + pOutExpo->f4DSVxBASE);
        CamOsPrintf("[%s] TVDiff:%8.2f\n", __FUNCTION__, f4TVDiff);
    }

    return 0;
}

MS_S32 pAE_DoDeBanding(cam_ae_handle_t *handle, AE_APEX_EXPO *pExpo, AE_EXPOVAL *strExpoVal)
{
    MS_FLOAT fSTIn = TV2USEC(pExpo->f4TVxBASE);
    MS_FLOAT fTGIn = SV2GAIN(pExpo->f4SSVxBASE + pExpo->f4DSVxBASE) + 0.5;
    MS_FLOAT fAGIn = SV2GAIN(pExpo->f4SSVxBASE) + 0.5;
    MS_FLOAT fDGIn = fTGIn * 1024 / fAGIn;
    MS_FLOAT fSTOut = fSTIn;
    MS_FLOAT fAGOut;
    MS_FLOAT fDGOut;
    MS_FLOAT fBGain = 1024;
    MS_U32 u4BSUnit = (handle->eFlicker == BANDING_60HZ) ? 8333 : 10000;
    MS_U32 u4STFactor;
    MS_U64 nRemainder = 0;

    handle->bUseDgain2CompBanding = (handle->eExpMode == AE_MODE_SV) ? MS_TRUE : MS_FALSE;

    if ((handle->eFlickerMode == AE_FLICKER_DISABLE) || (handle->eExpMode == AE_MODE_TV) || (handle->eExpMode == AE_MODE_M))
        return 0;

    if (handle->u2DbgLevel & 0x2)
        CamOsPrintf("[%20s][%4d] Before - (DG,AG)=(%5.2f,%5.2f), (STIn,BSUnit)=(%5.2f,%5u), (STOut,BGain)=(%5.2f,%5.2f)\r\n", __FUNCTION__, 10146, fDGIn, fAGIn, fSTIn, u4BSUnit, fSTOut, fBGain);

    if (fSTIn < u4BSUnit)
    {
        if (handle->strPowerLine.strParam.bEnable == MS_TRUE)
        {
            if (handle->strPowerLine.strInfo.s2Direction == 0)
            {
                handle->strPowerLine.strInfo.s2Direction = (handle->strPowerLine.strInfo.u4PreShutter < fSTIn) ? -1 : 1;
                fSTOut = fSTIn;
            }
            else if ((handle->strPowerLine.strInfo.s2Direction == 1)
                     && (handle->u4CurYx10[0][handle->uCurYSyncIdx] < ((handle->u4EVTargetx10 * (handle->strPowerLine.strParam.u2Ratio + 128)) >> 7)))
            {
                handle->strPowerLine.strInfo.u2IsEffective = 1;
                fSTOut = u4BSUnit;
            }
            else
            {
                handle->strPowerLine.strInfo.s2Direction = -1;
                handle->strPowerLine.strInfo.u2IsEffective = 0;
                fSTOut = fSTIn;
            }
        }
        else
        {
            if (fSTIn * 10 > u4BSUnit)
            {
                handle->strPowerLine.strInfo.s2Direction = 0;
                handle->strPowerLine.strInfo.u2IsEffective = 0;
                fSTOut = fSTIn * 10 / u4BSUnit * u4BSUnit / 10;
                fSTOut = CAM_OS_MAX(fSTOut, 1);
                fBGain = fSTIn * 1024 / fSTOut;
            }
            if (handle->bAutoFlickerFrequencyDetection != MS_FALSE)
                fSTOut = u4BSUnit;
        }

        if (handle->u2DbgLevel & 0x80)
            CamOsPrintf("[%s][%4d][%7u] PowerLineFlicker - Enable = %5s, Info : Dir = %d, Effective = %hhu, PreST/CurST/BSST = %5lu/%7.2f/%5lu\n", __FUNCTION__, 10222, handle->SyncFrameCnt,
                        (handle->strPowerLine.strParam.bEnable == MS_TRUE) ? "TRUE" : "FALSE", handle->strPowerLine.strInfo.s2Direction, handle->strPowerLine.strInfo.u2IsEffective,
                        (unsigned long)handle->strPowerLine.strInfo.u4PreShutter, fSTIn, (unsigned long)u4BSUnit);
    }
    else
    {
        u4STFactor = (MS_U32)fSTIn / u4BSUnit;
        if (handle->bAutoFlickerFrequencyDetection != MS_FALSE)
        {
            if (handle->eFlicker == BANDING_60HZ)
            {
                switch (u4STFactor)
                {
                    case 5:
                    case 11:
                        u4STFactor--;
                        break;
                    case 6:
                    case 12:
                        u4STFactor++;
                        break;
                    default:
                        break;
                }
            }
            else
            {
                switch (u4STFactor)
                {
                    case 5:
                    case 10:
                    case 15:
                        u4STFactor--;
                        break;
                    default:
                        break;
                }
            }
        }
        else
        {
            handle->strPowerLine.strInfo.s2Direction = 0;
            handle->strPowerLine.strInfo.u2IsEffective = 0;
        }
        fSTOut = CAM_OS_MAX(u4STFactor * u4BSUnit, 1);
        fBGain = fSTIn * 1024 / fSTOut;
    }
    handle->u4BandingGain = fBGain;
    if (handle->strPowerLine.strParam.bEnable == MS_TRUE)
        handle->strPowerLine.strInfo.u4PreShutter = fSTIn;

    if ((handle->bUseDgain2CompBanding == MS_FALSE) && (fAGIn * fBGain / 1024 < strExpoVal->u4HWSensorMaxGain))
    {
        fAGOut = fAGIn * fBGain / 1024;
        fDGOut = fDGIn;
    }
    else
    {
        fAGOut = fAGIn;
        fDGOut = fDGIn * fBGain / 1024;
    }

    if (handle->u2DbgLevel & 0x2)
        CamOsPrintf("[%20s][%4d]  After - (DG,AG)=(%5.2f,%5.2f), (STIn,BSUnit)=(%5.2f,%5u), (STOut,BGain)=(%5.2f,%5.2f)\r\n", __FUNCTION__, 10276, fDGOut, fAGOut, fSTIn, u4BSUnit, fSTOut, fBGain);

    if (fAGOut * fDGOut > (MS_FLOAT)strExpoVal->u4HWSensorMaxGain * strExpoVal->u4HWISPMaxGain)
    {
        fAGOut = strExpoVal->u4HWSensorMaxGain;
        fDGOut = strExpoVal->u4HWISPMaxGain;
        if (handle->u2DbgLevel & 0x80)
            CamOsPrintf("[%27s] Banding limited to (AGain,DGain) = (%7u,%6u); Input (AGain,DGain) = (%7u,%6u)\n", __FUNCTION__,
                        strExpoVal->u4HWSensorMaxGain, strExpoVal->u4HWISPMaxGain, (MS_U32)fAGOut, (MS_U32)fDGOut);
    }
    else
    {
        if (fAGOut > strExpoVal->u4HWSensorMaxGain)
        {
            fDGOut = fAGOut * fDGOut / strExpoVal->u4HWSensorMaxGain;
            fAGOut = strExpoVal->u4HWSensorMaxGain;
        }
        if (fDGOut > strExpoVal->u4HWISPMaxGain)
        {
            fAGOut = fAGOut * fDGOut / strExpoVal->u4HWISPMaxGain;
            fDGOut = strExpoVal->u4HWISPMaxGain;
        }
    }

    if ((handle->SyncFrameCnt != 0) && (handle->u2DbgLevel & 0x2))
    {
        CamOsPrintf("[%20s][%4d] Before : TV = TV = %8.2f, SSV = %8.2f, SDV = %8.2f, BV = %9.2f(%4d)\n", __FUNCTION__, 10345,
                    pExpo->f4TVxBASE, pExpo->f4SSVxBASE, pExpo->f4DSVxBASE, pExpo->f4BVxBASE,
                    pExpo->f4AVxBASE + pExpo->f4TVxBASE - (pExpo->f4SSVxBASE + pExpo->f4DSVxBASE) - pExpo->f4BVxBASE);
        if (handle->u2DbgLevel & 0x2)
            CamOsPrintf("[%20s][%4d] Before : ST = %6u,  AG = %6u,  DG = %6u\n", __FUNCTION__, 10347, strExpoVal->u4SensorUSec, strExpoVal->u4SensorGain, strExpoVal->u4ISPGain);
    }

    strExpoVal->u4SensorUSec = fSTOut;
    strExpoVal->u4SensorGain = fAGOut;
    strExpoVal->u4ISPGain = fDGOut;
    if (handle->u2DbgLevel & 0x10)
    {
        handle->strPlainLongExpo.u8TargetTotalEnergy = CamOsMathDivU64((MS_U64)strExpoVal->u4SensorGain * strExpoVal->u4ISPGain * strExpoVal->u4SensorUSec,
                                                                       (MS_U64)strExpoVal->u2Fnx10 * strExpoVal->u2Fnx10, &nRemainder);
    }
    if (fSTOut != fSTIn)
        pExpo->f4TVxBASE = USEC2TVXBASE(fSTOut);
    pExpo->f4SSVxBASE = GAIN2SVXBASE(fAGOut);
    pExpo->f4DSVxBASE = GAIN2SVXBASE(fAGOut * fDGOut / 1024) - pExpo->f4SSVxBASE;
    pExpo->f4BVxBASE = pExpo->f4AVxBASE + pExpo->f4TVxBASE - (pExpo->f4SSVxBASE + pExpo->f4DSVxBASE);

    if ((handle->SyncFrameCnt != 0) && (handle->u2DbgLevel & 0x2))
    {
        CamOsPrintf("[%20s][%4d] After  : TV = %8.2f, SSV = %8.2f, SDV = %8.2f, BV = %9.2f(%4d)\n", __FUNCTION__, 10373,
                    pExpo->f4TVxBASE, pExpo->f4SSVxBASE, pExpo->f4DSVxBASE, pExpo->f4BVxBASE,
                    pExpo->f4AVxBASE + pExpo->f4TVxBASE - (pExpo->f4SSVxBASE + pExpo->f4DSVxBASE) - pExpo->f4BVxBASE);
        if (handle->u2DbgLevel & 0x2)
            CamOsPrintf("[%20s][%4d] After  : ST = %6u,  AG = %6u,  DG = %6u\n", __FUNCTION__, 10375, strExpoVal->u4SensorUSec, strExpoVal->u4SensorGain, strExpoVal->u4ISPGain);
    }

    return 0;
}

static MS_CAM_BOOL pAE_FurtherLimitOnAperture(cam_ae_handle_t *handle)
{
    MS_U32 MaxAperture = handle->strPlainLongExpo.u2HWMaxAperture;
    MS_U32 MinAperture = handle->strPlainLongExpo.u2HWMinAperture;
    MS_U8 NumPoints = handle->pAE_GetExpTblMaxIdx(handle);

    if ((handle->strApexLongExpoTbl.Points[0].f4AVxBASE == (MS_FLOAT)FNX102AVXBASE(MinAperture))
        && (handle->strApexLongExpoTbl.Points[NumPoints - 1].f4AVxBASE == (MS_FLOAT)FNX102AVXBASE(MaxAperture)))
        return MS_FALSE;

    return MS_TRUE;
}

static MS_S32 pAE_FindClosestAV(cam_ae_handle_t *handle, MS_S32 i4AV, MS_U8 Mode, MS_U8 Nth)
{
    MS_U8 ThCnt = 0;
    MS_S8 i;
    MS_U8 NumPoints;
    MS_FLOAT DiffMin;
    MS_FLOAT f4AV = i4AV;

    NumPoints = handle->pAE_GetExpTblMaxIdx(handle);

    if (Mode == 1)
    {
        for (i = NumPoints - 1; i >= 0; i--)
        {
            if (handle->strApexLongExpoTbl.Points[i].f4AVxBASE >= f4AV)
            {
                ThCnt++;
                if (ThCnt >= Nth)
                    break;
            }
        }
    }
    else if (Mode == 2)
    {
        DiffMin = handle->strApexLongExpoTbl.Points[0].f4AVxBASE;
        for (i = 0; i < NumPoints; i++)
        {
            if (AE_FABS(handle->strApexLongExpoTbl.Points[i].f4AVxBASE - f4AV) < DiffMin)
            {
                DiffMin = AE_FABS(handle->strApexLongExpoTbl.Points[i].f4AVxBASE - f4AV);
                ThCnt = i;
            }
        }
        i = ThCnt;
    }
    else if (Mode == 0)
    {
        for (i = 0; i < NumPoints; i++)
        {
            if (handle->strApexLongExpoTbl.Points[i].f4AVxBASE <= f4AV)
            {
                ThCnt++;
                if (ThCnt >= Nth)
                    break;
            }
        }
    }
    else
    {
        i = 0;
    }

    if (i > NumPoints - 1)
        i = NumPoints - 1;
    else if (i < 0)
        i = 0;

    return (handle->strApexLongExpoTbl.Points[i].f4AVxBASE > (MS_FLOAT)(MS_U32)FNX102AVXBASE(handle->strPlainLongExpo.u2HWMinAperture))
           ? (MS_FLOAT)(MS_U32)FNX102AVXBASE(handle->strPlainLongExpo.u2HWMinAperture)
           : ((handle->strApexLongExpoTbl.Points[i].f4AVxBASE < (MS_FLOAT)(MS_U32)FNX102AVXBASE(handle->strPlainLongExpo.u2HWMaxAperture))
              ? (MS_FLOAT)(MS_U32)FNX102AVXBASE(handle->strPlainLongExpo.u2HWMaxAperture)
              : handle->strApexLongExpoTbl.Points[i].f4AVxBASE);
}

MS_S32 pAE_LimitMinMax(cam_ae_handle_t *handle, AE_APEX_EXPO *pCurExpo, AE_EXPOVAL *pExpoVal)
{
    MS_FLOAT fOutputISPGain;
    MS_FLOAT fOutputSensorGain;
    MS_FLOAT fOutputShutterUS;

    if (handle->eExpMode == AE_MODE_M)
        return 0;

    MS_FLOAT usec = TV2USEC(pCurExpo->f4TVxBASE);
    MS_FLOAT totalgain = SV2GAIN(pCurExpo->f4SSVxBASE + pCurExpo->f4DSVxBASE) + 0.5;
    MS_FLOAT again = SV2GAIN(pCurExpo->f4SSVxBASE) + 0.5;
    MS_FLOAT dgain = CAM_OS_MAX(totalgain * 1024 / CAM_OS_MAX(again, 1024), 1024);
    MS_FLOAT fTotalEnergy = usec * totalgain * 1024;

    MS_FLOAT fNewSensorGain = CAM_OS_MIN(CAM_OS_MAX(again, pExpoVal->u4MinSensorGain), pExpoVal->u4MaxSensorGain);
    MS_FLOAT fNewISPGain = CAM_OS_MIN(CAM_OS_MAX(dgain, pExpoVal->u4MinISPGain), pExpoVal->u4MaxISPGain);

    switch (handle->eExpMode)
    {
        case AE_MODE_A:
        case AE_MODE_AV:
            fOutputShutterUS = CAM_OS_MIN(CAM_OS_MAX(fTotalEnergy / (fNewSensorGain * fNewISPGain), pExpoVal->u4MinShutter), pExpoVal->u4MaxShutter);
            fOutputSensorGain = CAM_OS_MIN(CAM_OS_MAX(fTotalEnergy / (fNewISPGain * fOutputShutterUS), pExpoVal->u4MinSensorGain), pExpoVal->u4MaxSensorGain);
            fOutputISPGain = CAM_OS_MIN(CAM_OS_MAX(fTotalEnergy / (fOutputShutterUS * fOutputSensorGain), pExpoVal->u4MinISPGain), pExpoVal->u4MaxISPGain);
            break;
        case AE_MODE_SV:
            fOutputShutterUS = CAM_OS_MIN(CAM_OS_MAX(fTotalEnergy / (again * dgain), pExpoVal->u4MinShutter), pExpoVal->u4MaxShutter);
            fOutputSensorGain = again;
            fOutputISPGain = dgain;
            break;
        case AE_MODE_TV:
            fOutputShutterUS = usec;
            fOutputSensorGain = CAM_OS_MIN(CAM_OS_MAX(fTotalEnergy / (usec * fNewISPGain), pExpoVal->u4MinSensorGain), pExpoVal->u4MaxSensorGain);
            fOutputISPGain = CAM_OS_MIN(CAM_OS_MAX(fTotalEnergy / (usec * fOutputSensorGain), pExpoVal->u4MinISPGain), pExpoVal->u4MaxISPGain);
            break;
        default:
            fOutputShutterUS = 0;
            fOutputSensorGain = 0;
            fOutputISPGain = 0;
            break;
    }

    if ((handle->SyncFrameCnt != 0) && (handle->u2DbgLevel & 0x2))
    {
        CamOsPrintf("[%20s][%4d] Before : TV = %8.2f ,SSV = %8.2f, SDV = %8.2f \n", __FUNCTION__, 10708,
                    pCurExpo->f4TVxBASE, pCurExpo->f4SSVxBASE, pCurExpo->f4DSVxBASE);
    }

    if ((pExpoVal->u4MinSensorGain == (MS_U32)fOutputSensorGain) || (pExpoVal->u4MaxSensorGain == (MS_U32)fOutputSensorGain)
        || (pExpoVal->u4MinISPGain == (MS_U32)fOutputISPGain) || (pExpoVal->u4MaxISPGain == (MS_U32)fOutputISPGain)
        || (pExpoVal->u4MinShutter == (MS_U32)fOutputShutterUS) || (pExpoVal->u4MaxShutter == (MS_U32)fOutputShutterUS))
        pExpoVal->bLimited = MS_TRUE;
    else
        pExpoVal->bLimited = MS_FALSE;

    pCurExpo->f4TVxBASE = USEC2TVXBASE(fOutputShutterUS);
    pCurExpo->f4SSVxBASE = GAIN2SVXBASE(fOutputSensorGain);
    pCurExpo->f4DSVxBASE = (MS_FLOAT)GAIN2SVXBASE(fOutputSensorGain * fOutputISPGain / 1024) - pCurExpo->f4SSVxBASE;
    pCurExpo->f4BVxBASE = pCurExpo->f4AVxBASE + pCurExpo->f4TVxBASE - (pCurExpo->f4SSVxBASE + pCurExpo->f4DSVxBASE);

    if (handle->SyncFrameCnt != 0)
    {
        if (handle->u2DbgLevel & 0x2)
        {
            CamOsPrintf("[%20s][%4d] After  : TV = %8.2f ,SSV = %8.2f, SDV = %8.2f, BV = %10.2f \n", __FUNCTION__, 10722,
                        pCurExpo->f4TVxBASE, pCurExpo->f4SSVxBASE, pCurExpo->f4DSVxBASE, pCurExpo->f4BVxBASE);
            if (handle->u2DbgLevel & 0x2)
            {
                CamOsPrintf("[%20s][%4d] Old : %6d/%6d/%6d, New : %6d/%6d/%6d, ISP min/max : %4d/%6d\n", __FUNCTION__, 10723,
                            (MS_S32)usec, (MS_S32)again, (MS_S32)dgain, (MS_S32)fOutputShutterUS, (MS_S32)fOutputSensorGain,
                            (MS_S32)fOutputISPGain, pExpoVal->u4MinISPGain, pExpoVal->u4MaxISPGain);
            }
        }
    }

    return 0;
}

MS_S32 AE_ConvertNextExpoToExpoVal(cam_ae_handle_t *handle, AE_APEX_EXPO strCurExpo, AE_EXPOVAL *pExpoVal)
{
    MS_U16 u2FNx10;
    MS_U32 again, dgain, usec, totalgain;
    MS_U64 nRemainder = 0;
    MS_U64 nDividend;
    MS_U64 nDivisor;

    usec = TV2USEC(strCurExpo.f4TVxBASE);
    u2FNx10 = AVXBASE2FNX10(strCurExpo.f4AVxBASE);
    again = SV2GAIN(strCurExpo.f4SSVxBASE) + 0.5;
    totalgain = SV2GAIN(strCurExpo.f4SSVxBASE + strCurExpo.f4DSVxBASE) + 0.5;
    nDividend = totalgain << 10;
    nDivisor = CAM_OS_MAX(again, 1024);
    dgain = CAM_OS_MAX(CamOsMathDivU64(nDividend, nDivisor, &nRemainder), 1024);

    pExpoVal->u4PrevSensorGain = pExpoVal->u4SensorGain;
    pExpoVal->u4SensorGain = again;
    pExpoVal->u4PrevISPGain = pExpoVal->u4ISPGain;
    pExpoVal->u4ISPGain = dgain;
    pExpoVal->u4PrevSensorUSec = pExpoVal->u4SensorUSec;
    pExpoVal->u2PrevFnx10 = pExpoVal->u2Fnx10;
    pExpoVal->u4SensorUSec = usec;
    pExpoVal->u2Fnx10 = u2FNx10;

    if ((handle->SyncFrameCnt != 0) && (handle->u2DbgLevel & 0x2))
    {
        CamOsPrintf("[%20s][%4d] APEX AV/TV/SSV/DSV: %6d/%6d/%6d/%6d, FNx10/Shutter/AGain/DGain:%4hu/%6u/%6u/%6u\n", __FUNCTION__, 10780,
                    (MS_U32)strCurExpo.f4AVxBASE, (MS_U32)strCurExpo.f4TVxBASE, (MS_U32)strCurExpo.f4SSVxBASE, (MS_U32)strCurExpo.f4DSVxBASE, u2FNx10, usec, again, dgain);
    }

    return 0;
}

static MS_S32 pAE_SetExposure(cam_ae_handle_t *handle, AE_APEX_EXPO *strCurExpo, AE_EXPOVAL *pExpoVal)
{
    MS_U64 again, dgain, usec, totalgain, TmpUSec, TempTotalGain, StepNS, nsec;
    MS_U64 nRemainder = 0;

    StepNS = CAM_OS_MAX(pExpoVal->u4HWSensorShutterStepNS, 1);
    usec = (MS_U32)TV2USEC(strCurExpo->f4TVxBASE);
    totalgain = (MS_U32)(SV2GAIN(strCurExpo->f4SSVxBASE + strCurExpo->f4DSVxBASE) + 0.5);
    again = (MS_U32)(SV2GAIN(strCurExpo->f4SSVxBASE) + 0.5);

    if (handle->u2DbgLevel & 0x2)
    {
        CamOsPrintf("[%20s][%4d] Before - ST/TG/AG - TBL : APEX = (%5u/%6u/%6u) : (%5u/%6u/%6u)\n", __FUNCTION__, 10821,
                    pExpoVal->u4SensorUSec, (pExpoVal->u4ISPGain * pExpoVal->u4SensorGain) >> 10, pExpoVal->u4SensorGain,
                    (MS_U32)TV2USEC(strCurExpo->f4TVxBASE), (MS_U32)(SV2GAIN(strCurExpo->f4SSVxBASE + strCurExpo->f4DSVxBASE) + 0.5),
                    (MS_U32)(SV2GAIN(strCurExpo->f4SSVxBASE) + 0.5));
    }

    nsec = usec * 1000 / StepNS * StepNS;
    TmpUSec = CAM_OS_MAX((nsec + 999) / 1000, 1);
    nsec = CAM_OS_MAX(TmpUSec * 1000 / StepNS, 1) * StepNS;
    pExpoVal->u4ShutterStepGain = CamOsMathDivU64(usec * 1024000, nsec, &nRemainder);

    TempTotalGain = (totalgain * pExpoVal->u4ShutterStepGain + 512) >> 10;
    pExpoVal->u4PrevTotalGain = pExpoVal->u4TotalGain;
    pExpoVal->u4TotalGain = TempTotalGain;

    if ((handle->eShutterCompGain == COMP_BY_SENSOR_GAIN) && (handle->eHDRMode != 2))
    {
        dgain = CAM_OS_MAX(CamOsMathDivU64(totalgain << 10, CAM_OS_MAX(again, 1024), &nRemainder), 1024);
        again = ((TempTotalGain << 10) + (dgain >> 1)) / CAM_OS_MAX(dgain, 1024);
    }
    else
    {
        dgain = ((TempTotalGain << 10) + (again >> 1)) / CAM_OS_MAX(again, 1024);
    }

    if ((handle->bAutoFlickerFrequencyDetection != MS_FALSE) || (again > pExpoVal->u4MaxSensorGain) || (again < pExpoVal->u4MinSensorGain))
    {
        again = (again < pExpoVal->u4MinSensorGain) ? pExpoVal->u4MinSensorGain : ((again > pExpoVal->u4MaxSensorGain) ? pExpoVal->u4MaxSensorGain : again);
        dgain = ((TempTotalGain << 10) + (again >> 1)) / CAM_OS_MAX(again, 1024);
    }

    if ((dgain > pExpoVal->u4HWISPMaxGain) || (dgain < 1024))
    {
        if (handle->u2DbgLevel & 0x1)
        {
            CamOsPrintf("[%20s][%4d] DG(> %4ux or < 1x):%6u, AG:%6u, StepNS:%6u, TempST:%6u, ST:%6u, TempTG:%6u, TG:%6u, StepGain:%6u\n", __FUNCTION__, 10872,
                        pExpoVal->u4HWISPMaxGain >> 10, (MS_U32)dgain, (MS_U32)again, (MS_U32)StepNS, (MS_U32)usec, (MS_U32)TmpUSec, (MS_U32)totalgain, (MS_U32)TempTotalGain,
                        pExpoVal->u4ShutterStepGain);
        }
        dgain = ((totalgain << 10) + (again >> 1)) / CAM_OS_MAX(again, 1024);
        dgain = CAM_OS_MIN(CAM_OS_MAX(dgain, 1024), pExpoVal->u4HWISPMaxGain);
        TmpUSec = usec;
    }

    pExpoVal->u4SensorGain = again;
    pExpoVal->u4ISPGain = dgain;
    pExpoVal->u4SensorUSec = TmpUSec;
    pExpoVal->u4TotalGain = (dgain * again) >> 10;
    if (TmpUSec != usec)
        strCurExpo->f4TVxBASE = USEC2TVXBASE(pExpoVal->u4SensorUSec);
    strCurExpo->f4SSVxBASE = GAIN2SVXBASE(pExpoVal->u4SensorGain);
    strCurExpo->f4DSVxBASE = (MS_FLOAT)GAIN2SVXBASE(pExpoVal->u4TotalGain) - strCurExpo->f4SSVxBASE;
    strCurExpo->f4BVxBASE = strCurExpo->f4AVxBASE + strCurExpo->f4TVxBASE - (strCurExpo->f4SSVxBASE + strCurExpo->f4DSVxBASE);

    if (handle->u2DbgLevel & 0x1)
        CamOsPrintf("[%20s][%4d] FNx10 = %3hu, Sensor Gain = %6llu, ISP Gain = %6llu, Sensor Shutter = %6llu\n\n", __FUNCTION__, 11009, pExpoVal->u2Fnx10, again, dgain, TmpUSec);

    return 0;
}

MS_S32 AE_CalNewDGainWithIR(cam_ae_handle_t *handle, MS_U32 dgain)
{
    return dgain;
}

static MS_U8 pAE_GetExpTblMaxIdx(cam_ae_handle_t *handle)
{
    if ((handle->eScene == AE_SCENE_FIREWORKS) || (handle->eScene == AE_SCENE_NIGHT))
        return handle->strApexLongExpoTbl.u2NumPoints;

    return handle->strApexLongExpoTbl.u2NumPoints - handle->u4NightSceneExtNum;
}

static MS_U8 pAE_GetExpTblMaxIdxShort(cam_ae_handle_t *handle)
{
    if ((handle->eScene == AE_SCENE_FIREWORKS) || (handle->eScene == AE_SCENE_NIGHT))
        return handle->strApexShortExpoTbl.u2NumPoints;

    return handle->strApexShortExpoTbl.u2NumPoints - handle->u4NightSceneExtNum;
}

static MS_CAM_BOOL pAE_isConverged(cam_ae_handle_t *handle)
{
    MS_CAM_BOOL result;
    MS_U16 u4Upper, u4Lower;
    MS_U32 u4Targetx10 = handle->u4EVTargetx10;

    if ((handle->i4CurBV >= 0x20000) && (handle->u4LinearityDeltaEV <= 30))
        handle->uBVStableCnt++;
    else
        handle->uBVStableCnt = 0;

    if (handle->bStable == 1)
    {
        u4Upper = CAM_OS_MIN(u4Targetx10 + handle->u2ConvOutStableThd, 2550);
        u4Lower = (u4Targetx10 > handle->u2ConvOutStableThd) ? CAM_OS_MAX(u4Targetx10 - handle->u2ConvOutStableThd, 10) : 10;
    }
    else
    {
        u4Upper = CAM_OS_MIN(u4Targetx10 + handle->u2ConvIntoStableThd, 2550);
        u4Lower = (u4Targetx10 > handle->u2ConvIntoStableThd) ? CAM_OS_MAX(u4Targetx10 - handle->u2ConvIntoStableThd, 10) : 10;
    }

    if ((handle->u4CurYx10[0][handle->uCurYSyncIdx] <= u4Upper) && (handle->u4CurYx10[0][handle->uCurYSyncIdx] >= u4Lower))
        result = MS_TRUE;
    else if (handle->uBVStableCnt >= 30)
        result = MS_TRUE;
    else
        result = MS_FALSE;

    if ((handle->eHDRMode != 0) && (handle->strHDRDynamicRatioInfo.IsHDRRatioChange[0] != MS_FALSE))
        result = MS_FALSE;

    if (handle->strPowerLine.strParam.bEnable)
        result |= handle->strPowerLine.strInfo.u2IsEffective;

    if ((result != MS_FALSE) && (handle->bOneShotCur == MS_TRUE) && (handle->bOneShotCtrl == MS_FALSE))
        handle->bOneShotPrev = MS_FALSE;

    return result;
}

static MS_CAM_BOOL pAE_isReachBoundary(cam_ae_handle_t *handle)
{
    AE_APEX_EXPO strMinBV;
    AE_APEX_EXPO strMaxBV;
    MS_FLOAT f4PrevAV, f4PrevTV, f4PrevSV;
    MS_FLOAT f4CurAV, f4CurTV, f4CurSV;
    MS_FLOAT f4MaxTV, f4MaxSV;
    MS_FLOAT f4MinTV, f4MinSV;
    MS_FLOAT f4Tolerance;
    MS_CAM_BOOL bPrevCurEqual;

    strMinBV = handle->strApexLongExpoTbl.Points[handle->pAE_GetExpTblMaxIdx(handle) - 1];
    strMaxBV = handle->strApexLongExpoTbl.Points[0];

    f4PrevAV = handle->strApexPreExpo.f4AVxBASE;
    f4PrevTV = handle->strApexPreExpo.f4TVxBASE;
    f4PrevSV = handle->strApexPreExpo.f4SSVxBASE + handle->strApexPreExpo.f4DSVxBASE;
    f4CurAV = handle->strApexCurExpo.f4AVxBASE;
    f4CurTV = handle->strApexCurExpo.f4TVxBASE;
    f4CurSV = handle->strApexCurExpo.f4SSVxBASE + handle->strApexCurExpo.f4DSVxBASE;
    bPrevCurEqual = ((f4PrevAV == f4CurAV) && (f4PrevTV == f4CurTV) && (f4PrevSV == f4CurSV)) ? MS_TRUE : MS_FALSE;
    if (bPrevCurEqual == MS_FALSE)
        return MS_FALSE;

    f4MaxTV = strMaxBV.f4TVxBASE;
    f4MaxSV = strMaxBV.f4SSVxBASE + strMaxBV.f4DSVxBASE;
    f4MinTV = strMinBV.f4TVxBASE;
    f4MinSV = strMinBV.f4SSVxBASE + strMinBV.f4DSVxBASE;

    if ((handle->strCalLongExpo.Upper == 0) && (handle->strCalLongExpo.Lower == 0))
        f4Tolerance = AE_FABS((f4PrevTV + f4PrevSV) - (f4MaxTV + f4MaxSV));
    else if ((handle->strCalLongExpo.Lower == handle->pAE_GetExpTblMaxIdx(handle) - 1) && (handle->strCalLongExpo.Upper == handle->pAE_GetExpTblMaxIdx(handle) - 1))
        f4Tolerance = AE_FABS((f4MinTV + f4MinSV) - (f4PrevTV + f4PrevSV));
    else if (handle->strCalLongExpo.Lower == handle->strCalLongExpo.Upper)
        f4Tolerance = 0;
    else
        f4Tolerance = 16;

    if ((AE_FABS(handle->strApexCurExpo.f4BVxBASE - strMinBV.f4BVxBASE) <= f4Tolerance) || (AE_FABS(handle->strApexCurExpo.f4BVxBASE - strMaxBV.f4BVxBASE) <= f4Tolerance))
    {
        return MS_TRUE;
    }

    return MS_FALSE;
}

static MS_CAM_BOOL pAE_isStable(cam_ae_handle_t *handle)
{
    handle->bReachBoundary = pAE_isReachBoundary(handle);
    if (handle->pAE_isConverged(handle) || handle->bReachBoundary)
        return MS_TRUE;

    return MS_FALSE;
}

static MS_S32 pAE_CheckLinearity(cam_ae_handle_t *handle, AE_APEX_EXPO strPreExpo, AE_APEX_EXPO strCurExpo, MS_U32 u4PreYx10, MS_U32 u4CurYx10)
{
    MS_FLOAT f4PreBV = strPreExpo.f4AVxBASE + strPreExpo.f4TVxBASE - (strPreExpo.f4SSVxBASE + strPreExpo.f4DSVxBASE);
    MS_FLOAT f4CurBV = strCurExpo.f4AVxBASE + strCurExpo.f4TVxBASE - (strCurExpo.f4SSVxBASE + strCurExpo.f4DSVxBASE);
    MS_FLOAT f4DeltaEV = f4PreBV - f4CurBV;
    MS_FLOAT f4YDeltaEV = (MS_FLOAT)(log2(CAM_OS_MAX(u4CurYx10, 1)) * 16384) - (MS_FLOAT)(log2(CAM_OS_MAX(u4PreYx10, 1)) * 16384);
    MS_U32 u4DeltaDiff = AE_FABS(f4YDeltaEV - f4DeltaEV);

    if ((u4DeltaDiff != 0) && (handle->SyncFrameCnt != 0) && (handle->u2DbgLevel & 0x2))
    {
        CamOsPrintf("[%20s][%4d] %5u, Non-linear(PreBV/CurBV):%8.2f,%8.2f, (PreY/PredY/CurY)/(SmoothEV/DeltaEV/YDeltaEV):(%4u,%4u,%4u),(%6d,%8.2f,%8.2f)\n", __FUNCTION__, 11571,
                    u4DeltaDiff, f4PreBV, f4CurBV, u4PreYx10, handle->u4PredYx10, u4CurYx10, handle->i4SmoothDeltaEV, f4DeltaEV, f4YDeltaEV);
    }

    return u4DeltaDiff;
}

static MS_CAM_BOOL pAE_CheckTimeBuffer(cam_ae_handle_t *handle)
{
    MS_CAM_BOOL rc;
    MS_U32 u4DiffThd, u4CountThd;

    if (handle->u4CurYx10[0][handle->uCurYSyncIdx] < handle->strAETimeBuffer.u4StableY)
    {
        u4DiffThd = handle->strAETimeBuffer.u4DarkYDiffThd;
        u4CountThd = handle->strAETimeBuffer.u4UnStableDarkCountThd;
    }
    else
    {
        u4DiffThd = handle->strAETimeBuffer.u4BrightYDiffThd;
        u4CountThd = handle->strAETimeBuffer.u4UnStableBrightCountThd;
    }

    if ((handle->bForceReCal != MS_TRUE) && (handle->strAETimeBuffer.bEnable != MS_FALSE)
        && (abs(handle->u4CurYx10[0][handle->uCurYSyncIdx] - handle->strAETimeBuffer.u4StableY) < u4DiffThd))
    {
        rc = (handle->strAETimeBuffer.u4UnStableCount > u4CountThd) ? MS_TRUE : MS_FALSE;
    }
    else
    {
        handle->strAETimeBuffer.u4UnStableCount = CAM_OS_MAX(handle->strAETimeBuffer.u4UnStableDarkCountThd, handle->strAETimeBuffer.u4UnStableBrightCountThd) + 1;
        rc = MS_TRUE;
    }

    return rc;
}

MS_S32 pAE_SetNthWin(cam_ae_handle_t *handle, MS_S32 idx, AE_WIN win)
{
    MS_U16 i2Width, i2Height, i2Left, i2Right, i2Upper, i2Down;
    MS_S32 u4W, u4H;
    MS_S32 i4Pos;

    win.u4RatioX = (win.u4RatioX < 4) ? 4 : win.u4RatioX;
    win.u4RatioY = (win.u4RatioY < 4) ? 4 : win.u4RatioY;
    i2Width = (handle->AeInputParameter->AvgBlkX * ((win.u4RatioX > 1024) ? 1024 : win.u4RatioX) + 512) >> 10;
    i2Height = (handle->AeInputParameter->AvgBlkY * ((win.u4RatioY > 1024) ? 1024 : win.u4RatioY) + 512) >> 10;
    i2Width = (i2Width > handle->AeInputParameter->AvgBlkX) ? handle->AeInputParameter->AvgBlkX : ((i2Width < win.u2NumX) ? win.u2NumX : i2Width);
    i2Height = (i2Height > handle->AeInputParameter->AvgBlkY) ? handle->AeInputParameter->AvgBlkY : ((i2Height < win.u2NumY) ? win.u2NumY : i2Height);
    i2Left = ((win.i4CenterOffsetX + ((handle->AeInputParameter->AvgBlkX - i2Width) >> 1)) > handle->AeInputParameter->AvgBlkX) ? handle->AeInputParameter->AvgBlkX : (win.i4CenterOffsetX + ((handle->AeInputParameter->AvgBlkX - i2Width) >> 1));
    i2Right = ((i2Left + i2Width) > handle->AeInputParameter->AvgBlkX) ? handle->AeInputParameter->AvgBlkX : (i2Left + i2Width);
    i4Pos = win.i4CenterOffsetY * (MS_S16)handle->AeInputParameter->AvgBlkY / 90 + (MS_S16)((handle->AeInputParameter->AvgBlkY - i2Height) >> 1);
    i2Upper = ((MS_U32)i4Pos > handle->AeInputParameter->AvgBlkY) ? handle->AeInputParameter->AvgBlkY : ((i4Pos < 0) ? 0 : i4Pos);
    i2Down = ((i2Upper + i2Height) > handle->AeInputParameter->AvgBlkY) ? handle->AeInputParameter->AvgBlkY : (i2Upper + i2Height);

    handle->strAEStat.strWins[idx].StartX = i2Left;
    handle->strAEStat.strWins[idx].StartY = i2Upper;
    handle->strAEStat.strWins[idx].EndX = i2Right;
    handle->strAEStat.strWins[idx].EndY = i2Down;
    handle->strAEStat.strWins[idx].NumX = (win.u2NumX > 128) ? 128 : ((win.u2NumX < 1) ? 1 : win.u2NumX);
    handle->strAEStat.strWins[idx].NumY = (win.u2NumY > 90) ? 90 : ((win.u2NumY < 1) ? 1 : win.u2NumY);

    win.u2NumX = CAM_OS_MAX(win.u2NumX, 1);
    win.u2NumY = CAM_OS_MAX(win.u2NumY, 1);

    for (u4W = 0; u4W < handle->strAEStat.strWins[idx].NumX; u4W++)
    {
        handle->strAEStat.strWins[idx].StepX[u4W] = ((handle->strAEStat.strWins[idx].StartX + (MS_S32)(u4W * (handle->strAEStat.strWins[idx].EndX - handle->strAEStat.strWins[idx].StartX) + (win.u2NumX >> 1)) / win.u2NumX) > handle->strAEStat.strWins[idx].EndX) ? handle->strAEStat.strWins[idx].EndX :
            (((handle->strAEStat.strWins[idx].StartX + (MS_S32)(u4W * (handle->strAEStat.strWins[idx].EndX - handle->strAEStat.strWins[idx].StartX) + (win.u2NumX >> 1)) / win.u2NumX) < handle->strAEStat.strWins[idx].StartX) ? handle->strAEStat.strWins[idx].StartX : (handle->strAEStat.strWins[idx].StartX + (MS_S32)(u4W * (handle->strAEStat.strWins[idx].EndX - handle->strAEStat.strWins[idx].StartX) + (win.u2NumX >> 1)) / win.u2NumX));
    }
    handle->strAEStat.strWins[idx].StepX[handle->strAEStat.strWins[idx].NumX] = handle->strAEStat.strWins[idx].EndX;

    for (u4H = 0; u4H < handle->strAEStat.strWins[idx].NumY; u4H++)
    {
        handle->strAEStat.strWins[idx].StepY[u4H] = ((handle->strAEStat.strWins[idx].StartY + (MS_S32)(u4H * (handle->strAEStat.strWins[idx].EndY - handle->strAEStat.strWins[idx].StartY) + (win.u2NumY >> 1)) / win.u2NumY) > handle->strAEStat.strWins[idx].EndY) ? handle->strAEStat.strWins[idx].EndY :
            (((handle->strAEStat.strWins[idx].StartY + (MS_S32)(u4H * (handle->strAEStat.strWins[idx].EndY - handle->strAEStat.strWins[idx].StartY) + (win.u2NumY >> 1)) / win.u2NumY) < handle->strAEStat.strWins[idx].StartY) ? handle->strAEStat.strWins[idx].StartY : (handle->strAEStat.strWins[idx].StartY + (MS_S32)(u4H * (handle->strAEStat.strWins[idx].EndY - handle->strAEStat.strWins[idx].StartY) + (win.u2NumY >> 1)) / win.u2NumY));
    }
    handle->strAEStat.strWins[idx].StepY[handle->strAEStat.strWins[idx].NumY] = handle->strAEStat.strWins[idx].EndY;

    return 0;
}

MS_S32 pAE_SetEVComp(cam_ae_handle_t *handle, MS_S32 i4EV, MS_U32 u4Grad)
{
    handle->strUserParam.i4EVComp = i4EV;
    u4Grad = (u4Grad < 1) ? 1 : u4Grad;
    u4Grad = (u4Grad > 20) ? 20 : u4Grad;
    handle->strUserParam.u4EVCompGrad = u4Grad;
    handle->strUserParam.bIsChanged = MS_TRUE;

    return 0;
}

MS_S32 pAE_GetEVComp(cam_ae_handle_t *handle, MS_S32 *i4EV, MS_U32 *u4Grad)
{
    *i4EV = handle->strUserParam.i4EVComp;
    *u4Grad = handle->strUserParam.u4EVCompGrad;

    return 0;
}

MS_S32 pAE_SetExpMode(cam_ae_handle_t *handle, AE_EXP_MODE mode)
{
    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] mode:%d\n", __FUNCTION__, mode);

    handle->strUserParam.eExpMode = mode;
    handle->strUserParam.bExpModeIsChanged = MS_TRUE;

    return 0;
}

MS_S32 pAE_GetExpMode(cam_ae_handle_t *handle, AE_EXP_MODE *mode)
{
    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] mode:%d\n", __FUNCTION__, handle->eExpMode);

    *mode = handle->strUserParam.eExpMode;

    return 0;
}

MS_S32 pAE_SetManualExpo(cam_ae_handle_t *handle, MS_U16 u2FNx10, MS_U32 u4SensorGain, MS_U32 u4ISPGain, MS_U32 u4US)
{
    if ((u4SensorGain >= handle->strPlainLongExpo.u4HWSensorMinGain) && (u4SensorGain <= handle->strPlainLongExpo.u4HWSensorMaxGain) &&
        (u4US >= handle->strPlainLongExpo.u4HWSensorMinUS) &&
        (u4US <= handle->strPlainLongExpo.u4HWSensorMaxUS))
    {
        MS_U32 u4TotalGain;

        handle->strUserParam.strPlainLongExpo.u2FNx10 = u2FNx10;
        handle->strUserParam.strPlainLongExpo.u4ISPGain = u4ISPGain;
        handle->strUserParam.strPlainLongExpo.u4SensorGain = u4SensorGain;
        handle->strUserParam.strPlainLongExpo.u4USec = u4US;

        handle->strUserParam.strApexLongExpo.f4AVxBASE = FNX102AVXBASE(u2FNx10);
        handle->strUserParam.strApexLongExpo.f4TVxBASE = USEC2TVXBASE(u4US);
        u4TotalGain = (u4ISPGain * u4SensorGain + 512) >> 10;
        handle->strUserParam.strApexLongExpo.f4SSVxBASE = GAIN2SVXBASE(u4SensorGain);
        handle->strUserParam.strApexLongExpo.f4DSVxBASE = (MS_FLOAT)GAIN2SVXBASE(u4TotalGain) - handle->strUserParam.strApexLongExpo.f4SSVxBASE;
        handle->strUserParam.bExpManualIsChanged = MS_TRUE;
    }
    else
    {
        CamOsPrintf("[%s] Gain/Shutter Min-Max: %u/%u, %u/%u, FN:%hu, SG:%u, DG:%u, US:%u\n", __FUNCTION__,
                    handle->strPlainLongExpo.u4HWSensorMinGain, handle->strPlainLongExpo.u4HWSensorMaxGain,
                    handle->strPlainLongExpo.u4HWSensorMinUS, handle->strPlainLongExpo.u4HWSensorMaxUS,
                    u2FNx10, u4SensorGain, u4ISPGain, u4US);
    }

    return 0;
}

MS_S32 pAE_GetManualExpo(cam_ae_handle_t *handle, MS_U16 *u2FNx10, MS_U32 *u4SensorGain, MS_U32 *u4ISPGain, MS_U32 *u4US)
{
    *u2FNx10 = handle->strUserParam.strPlainLongExpo.u2FNx10;
    *u4ISPGain = handle->strUserParam.strPlainLongExpo.u4ISPGain;
    *u4SensorGain = handle->strUserParam.strPlainLongExpo.u4SensorGain;
    *u4US = handle->strUserParam.strPlainLongExpo.u4USec;

    return 0;
}

MS_S32 pAE_SetManualExpoShort(cam_ae_handle_t *handle, MS_U16 u2FNx10, MS_U32 u4SensorGain, MS_U32 u4ISPGain, MS_U32 u4US)
{
    if ((u4SensorGain >= handle->strPlainShortExpo.u4HWSensorMinGain) && (u4SensorGain <= handle->strPlainShortExpo.u4HWSensorMaxGain) &&
        (u4US >= handle->strPlainShortExpo.u4HWSensorMinUS) &&
        (u4US <= handle->strPlainShortExpo.u4HWSensorMaxUS))
    {
        MS_U32 u4TotalGain;

        handle->strUserParam.strPlainShortExpo.u2FNx10 = u2FNx10;
        handle->strUserParam.strPlainShortExpo.u4ISPGain = u4ISPGain;
        handle->strUserParam.strPlainShortExpo.u4SensorGain = u4SensorGain;
        handle->strUserParam.strPlainShortExpo.u4USec = u4US;

        handle->strUserParam.strApexShortExpo.f4AVxBASE = FNX102AVXBASE(u2FNx10);
        handle->strUserParam.strApexShortExpo.f4TVxBASE = USEC2TVXBASE(u4US);
        u4TotalGain = (u4ISPGain * u4SensorGain + 512) >> 10;
        handle->strUserParam.strApexShortExpo.f4SSVxBASE = GAIN2SVXBASE(u4SensorGain);
        handle->strUserParam.strApexShortExpo.f4DSVxBASE = (MS_FLOAT)GAIN2SVXBASE(u4TotalGain) - handle->strUserParam.strApexShortExpo.f4SSVxBASE;
        handle->strUserParam.bExpManualIsChanged = MS_TRUE;
    }
    else
    {
        CamOsPrintf("[%s] Short exposure Gain/Shutter Min-Max: %u/%u, %u/%u, SG:%u, US:%u\n", __FUNCTION__,
                    handle->strPlainShortExpo.u4HWSensorMinGain, handle->strPlainShortExpo.u4HWSensorMaxGain,
                    handle->strPlainShortExpo.u4HWSensorMinUS, handle->strPlainShortExpo.u4HWSensorMaxUS,
                    u4SensorGain, u4US);
    }

    return 0;
}

MS_S32 pAE_GetManualExpoShort(cam_ae_handle_t *handle, MS_U16 *u2FNx10, MS_U32 *u4SensorGain, MS_U32 *u4ISPGain, MS_U32 *u4US)
{
    *u2FNx10 = handle->strUserParam.strPlainShortExpo.u2FNx10;
    *u4ISPGain = handle->strUserParam.strPlainShortExpo.u4ISPGain;
    *u4SensorGain = handle->strUserParam.strPlainShortExpo.u4SensorGain;
    *u4US = handle->strUserParam.strPlainShortExpo.u4USec;

    return 0;
}

MS_S32 pAE_Pause(cam_ae_handle_t *handle)
{
    handle->state = AE_SM_PAUSE;

    return 0;
}

MS_S32 pAE_Resume(cam_ae_handle_t *handle)
{
    if (handle->state == AE_SM_STOP)
        handle->state = AE_SM_START;
    else if (handle->state == AE_SM_PAUSE)
        handle->state = AE_SM_RESUME;

    return 0;
}

MS_S32 pAE_GetSMState(cam_ae_handle_t *handle)
{
    return handle->state;
}

MS_S32 pAE_SetTarget(cam_ae_handle_t *handle, INTP_LUT *target)
{
    if (target == NULL)
    {
        CamOsPrintf("[%s] Null!!\n", __FUNCTION__);
        return -1;
    }

    memcpy(&handle->strTargetLut, target, sizeof(INTP_LUT));
    handle->bForceReCal = MS_TRUE;

    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] Num:%hu, target[0]:%d, target[Num-1]:%d\n", __FUNCTION__, handle->strTargetLut.u2NumOfPoints,
                    handle->strTargetLut.i4Y[0], handle->strTargetLut.i4Y[handle->strTargetLut.u2NumOfPoints - 1]);

    return 0;
}

MS_S32 pAE_GetTarget(cam_ae_handle_t *handle, INTP_LUT *target)
{
    if (target == NULL)
    {
        CamOsPrintf("[%s] Null!!\n", __FUNCTION__);
        return -1;
    }

    memcpy(target, &handle->strTargetLut, sizeof(INTP_LUT));

    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] Num:%hu, target[0]:%d, target[Num-1]:%d\n", __FUNCTION__, handle->strTargetLut.u2NumOfPoints,
                    handle->strTargetLut.i4Y[0], handle->strTargetLut.i4Y[handle->strTargetLut.u2NumOfPoints - 1]);

    return 0;
}

MS_S32 pAE_SetConvergeThd(cam_ae_handle_t *handle, MS_U32 Inthd, MS_U32 Outthd)
{
    Inthd = (Inthd < 1) ? 1 : Inthd;
    Inthd = (Inthd > 255) ? 255 : Inthd;
    Outthd = (Outthd < 1) ? 1 : Outthd;
    Outthd = (Outthd > 255) ? 255 : Outthd;

    handle->strUserParam.u2ConvIntoStableThd = Inthd;
    handle->strUserParam.u2ConvOutStableThd = Outthd;
    handle->strUserParam.bIsChanged = MS_TRUE;

    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] ae conv In/Out thd: %u,%u\n", __FUNCTION__, Inthd, Outthd);

    return 0;
}

MS_S32 pAE_GetConvergeThd(cam_ae_handle_t *handle, MS_U32 *Inthd, MS_U32 *Outthd)
{
    *Inthd = handle->u2ConvIntoStableThd;
    *Outthd = handle->u2ConvOutStableThd;

    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] In/Out: %u/%u\n", __FUNCTION__, *Inthd, *Outthd);

    return 0;
}

MS_S32 pAE_SetConvergeSpeed(cam_ae_handle_t *handle, MS_U32 *speed_X, MS_U32 *speed_Y)
{
    INTP_LUT strConvRatio;

    memset(&strConvRatio, 0, sizeof(INTP_LUT));

    memcpy(strConvRatio.i4Y, speed_Y, sizeof(MS_U32) * 4);
    memcpy(strConvRatio.i4X, speed_X, sizeof(MS_U32) * 4);

    if ((strConvRatio.i4Y[0] == 0) || (strConvRatio.i4Y[3] == 0) || (strConvRatio.i4X[3] == 0))
    {
        CamOsPrintf("[%s] Ratio should no be zero!!\n", __FUNCTION__);
        return -1;
    }

    if ((strConvRatio.i4Y[0] > 1024) || (strConvRatio.i4Y[1] > 1024) || (strConvRatio.i4Y[2] > 1024) ||
        (strConvRatio.i4Y[3] > 1024))
    {
        CamOsPrintf("[%s] Ratio should <= 1024!!\n", __FUNCTION__);
        return -1;
    }

    strConvRatio.u2NumOfPoints = 4;
    memcpy(&handle->strUserParam.strConvRatio, &strConvRatio, sizeof(INTP_LUT));
    handle->strUserParam.bIsChanged = MS_TRUE;

    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] X:%u/%u/%u/%u, Y:%u/%u/%u/%u\n", __FUNCTION__, speed_X[0], speed_X[1], speed_X[2], speed_X[3],
                    speed_Y[0], speed_Y[1], speed_Y[2], speed_Y[3]);

    return 0;
}

MS_S32 pAE_SetManualExpoVeryShort(cam_ae_handle_t *handle, MS_U16 u2FNx10, MS_U32 u4SensorGain, MS_U32 u4ISPGain, MS_U32 u4US)
{
    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] This function has not effect due to it reduce the code size.\r\n", __FUNCTION__);

    return 0;
}

MS_S32 pAE_GetManualExpoVeryShort(cam_ae_handle_t *handle, MS_U16 *u2FNx10, MS_U32 *u4SensorGain, MS_U32 *u4ISPGain, MS_U32 *u4US)
{
    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] This function has not effect due to it reduce the code size.\r\n", __FUNCTION__);

    return 0;
}

MS_S32 pAE_SetPlainVeryShortExpTbl(cam_ae_handle_t *handle, AE_EXPO_TBL *pPlainVeryShortExpoTbl, MS_CAM_BOOL bForceReCal)
{
    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] This function has not effect due to it reduce the code size.\r\n", __FUNCTION__);

    return 0;
}

MS_S32 pAE_GetPlainVeryShortExpTbl(cam_ae_handle_t *handle, AE_EXPO_TBL *pPlainVeryShortExpoTbl)
{
    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] This function has not effect due to it reduce the code size.\r\n", __FUNCTION__);

    return 0;
}

MS_S32 pAE_SetStabilizerExParam(cam_ae_handle_t *handle, AE_STABILIZEREX_PARAM *StrStbExParam)
{
    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] This function has not effect due to it reduce the code size.\r\n", __FUNCTION__);

    return 0;
}

MS_S32 pAE_GetStabilizerExParam(cam_ae_handle_t *handle, AE_STABILIZEREX_PARAM *StrStbExParam)
{
    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] This function has not effect due to it reduce the code size.\r\n", __FUNCTION__);

    return 0;
}

MS_S32 AE_CalApexSVforHDRVeryShort(cam_ae_handle_t *handle, AE_APEX_EXPO *pOutExpoApex, AE_EXPOVAL *pOutExpo)
{
    return 0;
}

MS_S32 AE_CalApexTVforHDRVeryShort(cam_ae_handle_t *handle, AE_APEX_EXPO *pOutExpo)
{
    return 0;
}

MS_S32 AE_GetHDRTypeState(cam_ae_handle_t *handle)
{
    return 0;
}

MS_S32 AE_GetHDRShareTypeMode(cam_ae_handle_t *handle)
{
    return 0;
}

static MS_S32 pAE_CalPvExpoVeryShort(cam_ae_handle_t *handle)
{
    return 0;
}

MS_S32 pAE_CalIntpApexVeryShort(cam_ae_handle_t *handle, MS_FLOAT f4BVxBASE, MS_U64 u8TargetEnergy)
{
    return 0;
}

MS_S32 pAE_CalApexTblIdxVeryShort(cam_ae_handle_t *handle, AE_CAL_EXPO *pExpo)
{
    return 0;
}

static MS_U8 pAE_GetExpTblMaxIdxVeryShort(cam_ae_handle_t *handle)
{
    return 1;
}

MS_U32 pAE_GetVeryShortHist(cam_ae_handle_t *handle, MS_U32 *pHist128)
{
    return 0;
}

MS_S32 pAE_GetCurVeryShortExpo(cam_ae_handle_t *handle, MS_U16 *u2FNx10, MS_U32 *u4SensorGain, MS_U32 *u4ISPGain, MS_U32 *u4US)
{
    return 0;
}

MS_S32 pAE_SetLumaWgtWinParam(cam_ae_handle_t *handle, AE_LUMA_WGT_WIN_TYPE_t *strParam)
{
    memcpy(&handle->strUserParam.strLumaWgtWinParam, strParam, sizeof(AE_LUMA_WGT_WIN_TYPE_t));
    handle->strUserParam.bIsChanged = MS_TRUE;
    handle->bForceReCal = MS_TRUE;

    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] Luma Wgt Win - Enable   = %-5s\n", __FUNCTION__, (strParam->bEnable == MS_TRUE) ? "TRUE" : "FALSE");

    return 0;
}

MS_S32 pAE_GetLumaWgtWinParam(cam_ae_handle_t *handle, AE_LUMA_WGT_WIN_TYPE_t *strParam)
{
    memcpy(strParam, &handle->strUserParam.strLumaWgtWinParam, sizeof(AE_LUMA_WGT_WIN_TYPE_t));

    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] Luma Wgt Win - Enable   = %-5s\n", __FUNCTION__, (strParam->bEnable == MS_TRUE) ? "TRUE" : "FALSE");

    return 0;
}

MS_S32 pAE_SetConvergeSpeedEX(cam_ae_handle_t *handle, MS_CAM_BOOL bEnable, MS_U32 *speed_X, MS_U32 *speed_Y)
{
    AE_CONVSPEEDEX_PARAM *pParam = &handle->strUserParam.strConvSpeedExParam;
    MS_U8 i;

    for (i = 0; i < 16; i++)
    {
        if (speed_Y[i] > 1024)
        {
            CamOsPrintf("[%s] Ratio should <= 1024!!\n", __FUNCTION__);
            return -1;
        }
    }

    pParam->strConvRatio.u2NumOfPoints = 16;
    memcpy(pParam->strConvRatio.i4X, speed_X, sizeof(pParam->strConvRatio.i4X));
    memcpy(pParam->strConvRatio.i4Y, speed_Y, sizeof(pParam->strConvRatio.i4Y));
    pParam->bEnable = bEnable;
    handle->strUserParam.bIsChanged = MS_TRUE;

    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] Enable:%d X:%u/%u/%u/%u/%u/%u/%u/%u%u/%u/%u/%u/%u/%u/%u/%u, Y:%u/%u/%u/%u/%u/%u/%u/%u/%u/%u/%u/%u/%u/%u/%u/%u\n", __FUNCTION__, bEnable,
                    speed_X[0], speed_X[1], speed_X[2], speed_X[3], speed_X[4], speed_X[5], speed_X[6], speed_X[7], speed_X[8], speed_X[9], speed_X[10], speed_X[11], speed_X[12], speed_X[13], speed_X[14], speed_X[15],
                    speed_Y[0], speed_Y[1], speed_Y[2], speed_Y[3], speed_Y[4], speed_Y[5], speed_Y[6], speed_Y[7], speed_Y[8], speed_Y[9], speed_Y[10], speed_Y[11], speed_Y[12], speed_Y[13], speed_Y[14], speed_Y[15]);

    return 0;
}

MS_S32 pAE_GetConvergeSpeedEX(cam_ae_handle_t *handle, MS_CAM_BOOL *pEnable, MS_U32 *speed_X, MS_U32 *speed_Y)
{
    AE_CONVSPEEDEX_PARAM *pParam = &handle->strUserParam.strConvSpeedExParam;

    *pEnable = pParam->bEnable;
    memcpy(speed_X, pParam->strConvRatio.i4X, sizeof(pParam->strConvRatio.i4X));
    memcpy(speed_Y, pParam->strConvRatio.i4Y, sizeof(pParam->strConvRatio.i4Y));

    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] Enable:%d X:%u/%u/%u/%u/%u/%u/%u/%u/%u/%u/%u/%u/%u/%u/%u/%u, Y:%u/%u/%u/%u/%u/%u/%u/%u/%u/%u/%u/%u/%u/%u/%u/%u\n", __FUNCTION__, *pEnable,
                    speed_X[0], speed_X[1], speed_X[2], speed_X[3], speed_X[4], speed_X[5], speed_X[6], speed_X[7], speed_X[8], speed_X[9], speed_X[10], speed_X[11], speed_X[12], speed_X[13], speed_X[14], speed_X[15],
                    speed_Y[0], speed_Y[1], speed_Y[2], speed_Y[3], speed_Y[4], speed_Y[5], speed_Y[6], speed_Y[7], speed_Y[8], speed_Y[9], speed_Y[10], speed_Y[11], speed_Y[12], speed_Y[13], speed_Y[14], speed_Y[15]);

    return 0;
}

static void AE_InitBvAxis(cam_ae_handle_t *handle)
{
    INTP_LUT *pLut[8] = {
        &handle->strStrategyEx.strParam.strBTThdY,
        &handle->strStrategyEx.strParam.strBTPercentx10,
        &handle->strStrategyEx.strParam.strBTTargetx10,
        &handle->strStrategyEx.strParam.strLowerBound,
        &handle->strStrategyEx.strParam.strDTThdY,
        &handle->strStrategyEx.strParam.strDTPercentx10,
        &handle->strStrategyEx.strParam.strDTTargetx10,
        &handle->strStrategyEx.strParam.strUpperBound,
    };
    MS_U8 i, j;

    for (i = 0; i < 8; i++)
    {
        for (j = 0; j < 16; j++)
            pLut[i]->i4X[j] = (j - 5) * 16384;
    }

    for (i = 0; i < 16; i++)
    {
        handle->strAeHdrLut.i4X[i] = (i + 1) * 1024;
        handle->strAeHdrLut.i4Y[i] = 16384;
    }
}

static void AE_InitConvergeSpeedEX(AE_CONVSPEEDEX_PARAM *pParam)
{
    static const MS_S32 i4Luma[16] = {100, 200, 300, 450, 530, 550, 570, 700, 900, 1100, 1400, 1800, 2000, 2400, 2500, 2550};
    static const MS_S32 i4Ratio[16] = {100, 100, 100, 100, 150, 200, 250, 300, 350, 400, 450, 500, 550, 600, 750, 1000};

    pParam->bEnable = MS_FALSE;
    memcpy(pParam->strConvRatio.i4X, i4Luma, sizeof(i4Luma));
    memcpy(pParam->strConvRatio.i4Y, i4Ratio, sizeof(i4Ratio));
}

MS_S32 pAE_GetConvergeSpeed(cam_ae_handle_t *handle, MS_U32 *speed_X, MS_U32 *speed_Y)
{
    memcpy(speed_X, handle->strUserParam.strConvRatio.i4X, sizeof(MS_U32) * 4);
    memcpy(speed_Y, handle->strUserParam.strConvRatio.i4Y, sizeof(MS_U32) * 4);

    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] \n", __FUNCTION__);

    return 0;
}

MS_S32 pAE_SetMinMaxShutterUS(cam_ae_handle_t *handle, MS_U32 u4MinShutterUS, MS_U32 u4MaxShutterUS)
{
    handle->strPlainLongExpo.u4MinShutter = u4MinShutterUS;
    handle->strPlainLongExpo.u4MaxShutter = u4MaxShutterUS;
    handle->bForceReCal = MS_TRUE;

    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] Min/Max:%u,%u\n", __FUNCTION__, u4MinShutterUS, u4MaxShutterUS);

    return 0;
}

MS_S32 pAE_GetMinMaxShutterUS(cam_ae_handle_t *handle, MS_U32 *u4MinShutterUS, MS_U32 *u4MaxShutterUS)
{
    *u4MinShutterUS = handle->strPlainLongExpo.u4MinShutter;
    *u4MaxShutterUS = handle->strPlainLongExpo.u4MaxShutter;

    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] Min/Max:%u,%u\n", __FUNCTION__, *u4MinShutterUS, *u4MaxShutterUS);

    return 0;
}

MS_S32 pAE_SetMinMaxAperture(cam_ae_handle_t *handle, MS_U16 u2MinAperture, MS_U16 u2MaxAperture)
{
    MS_U32 u4NumPoints;

    if (u2MinAperture < 10)
    {
        CamOsPrintf("[%s] Aperture limited to %03u, input : %03hu\n", __FUNCTION__, 10, u2MinAperture);
        u2MinAperture = 10;
    }
    else if (u2MinAperture > 220)
    {
        CamOsPrintf("[%s] Aperture limited to %03u, input : %03hu\n", __FUNCTION__, 220, u2MinAperture);
        u2MinAperture = 220;
    }

    if (u2MaxAperture < 10)
    {
        CamOsPrintf("[%s] Aperture limited to %03u, input : %03hu\n", __FUNCTION__, 10, u2MaxAperture);
        u2MaxAperture = 10;
    }
    else if (u2MaxAperture > 220)
    {
        CamOsPrintf("[%s] Aperture limited to %03u, input : %03hu\n", __FUNCTION__, 220, u2MaxAperture);
        u2MaxAperture = 220;
    }

    u4NumPoints = pAE_GetExpTblMaxIdx(handle);
    u2MinAperture = (u2MinAperture > AVXBASE2FNX10(handle->strApexLongExpoTbl.Points[0].f4AVxBASE)) ? AVXBASE2FNX10(handle->strApexLongExpoTbl.Points[0].f4AVxBASE) :
                    ((u2MinAperture < AVXBASE2FNX10(handle->strApexLongExpoTbl.Points[u4NumPoints - 1].f4AVxBASE)) ? AVXBASE2FNX10(handle->strApexLongExpoTbl.Points[u4NumPoints - 1].f4AVxBASE) : u2MinAperture);
    u2MaxAperture = (u2MaxAperture > AVXBASE2FNX10(handle->strApexLongExpoTbl.Points[0].f4AVxBASE)) ? AVXBASE2FNX10(handle->strApexLongExpoTbl.Points[0].f4AVxBASE) :
                    ((u2MaxAperture < AVXBASE2FNX10(handle->strApexLongExpoTbl.Points[u4NumPoints - 1].f4AVxBASE)) ? AVXBASE2FNX10(handle->strApexLongExpoTbl.Points[u4NumPoints - 1].f4AVxBASE) : u2MaxAperture);

    handle->strPlainLongExpo.u2HWMinAperture = u2MinAperture;
    handle->strPlainLongExpo.u2HWMaxAperture = u2MaxAperture;
    handle->bForceReCal = MS_TRUE;

    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] Aperture Min/Max : %hu / %hu\n", __FUNCTION__, u2MinAperture, u2MaxAperture);

    return 0;
}

MS_S32 pAE_GetMinMaxAperture(cam_ae_handle_t *handle, MS_U16 *u2MinAperture, MS_U16 *u2MaxAperture)
{
    *u2MinAperture = handle->strPlainLongExpo.u2HWMinAperture;
    *u2MaxAperture = handle->strPlainLongExpo.u2HWMaxAperture;

    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] Aperture Min/Max : %hu / %hu\n", __FUNCTION__, *u2MinAperture, *u2MaxAperture);

    return 0;
}

MS_S32 pAE_SetMaxGains(cam_ae_handle_t *handle, MS_U32 u4MaxISPGain, MS_U32 u4MaxSensorGain)
{
    if (u4MaxISPGain < 1024)
    {
        CamOsPrintf("[%s] gain limited to %04u, input : %06u\n", __FUNCTION__, 1024, u4MaxISPGain);
        u4MaxISPGain = 1024;
    }

    if (u4MaxSensorGain < 1024)
    {
        CamOsPrintf("[%s] gain limited to %04u, input : %06u\n", __FUNCTION__, 1024, u4MaxSensorGain);
        u4MaxSensorGain = 1024;
    }

    if (u4MaxISPGain > handle->strPlainLongExpo.u4HWISPMaxGain)
    {
        CamOsPrintf("[%s] u4MaxISPGain > HW : %06u\n", __FUNCTION__, handle->strPlainLongExpo.u4HWISPMaxGain);
        u4MaxISPGain = handle->strPlainLongExpo.u4HWISPMaxGain;
    }

    if (u4MaxSensorGain > handle->strPlainLongExpo.u4HWSensorMaxGain)
    {
        CamOsPrintf("[%s] u4MaxSensorGain > HW : %06u\n", __FUNCTION__, handle->strPlainLongExpo.u4HWSensorMaxGain);
        u4MaxSensorGain = handle->strPlainLongExpo.u4HWSensorMaxGain;
    }

    handle->strPlainLongExpo.u4MaxISPGain = u4MaxISPGain;
    handle->strPlainLongExpo.u4MaxSensorGain = u4MaxSensorGain;
    handle->bForceReCal = MS_TRUE;

    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] Max ISP/Sensor : %u / %u\n", __FUNCTION__, u4MaxISPGain, u4MaxSensorGain);

    return 0;
}

MS_S32 pAE_GetMaxGains(cam_ae_handle_t *handle, MS_U32 *u4MaxISPGain, MS_U32 *u4MaxSensorGain)
{
    *u4MaxISPGain = handle->strPlainLongExpo.u4MaxISPGain;
    *u4MaxSensorGain = handle->strPlainLongExpo.u4MaxSensorGain;

    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] Max ISP/Sensor : %u / %u\n", __FUNCTION__, *u4MaxISPGain, *u4MaxSensorGain);

    return 0;
}

MS_S32 pAE_SetMinGains(cam_ae_handle_t *handle, MS_U32 u4MinISPGain, MS_U32 u4MinSensorGain)
{
    if (u4MinISPGain < 1024)
    {
        CamOsPrintf("[%s] gain limited to %04u, input : %06u\n", __FUNCTION__, 1024, u4MinISPGain);
        u4MinISPGain = 1024;
    }

    if (u4MinSensorGain < 1024)
    {
        CamOsPrintf("[%s] gain limited to %04u, input : %06u\n", __FUNCTION__, 1024, u4MinSensorGain);
        u4MinSensorGain = 1024;
    }

    if (u4MinISPGain > handle->strPlainLongExpo.u4HWISPMaxGain)
    {
        CamOsPrintf("[%s] u4MinISPGain > HW : %06u\n", __FUNCTION__, handle->strPlainLongExpo.u4HWISPMaxGain);
        u4MinISPGain = handle->strPlainLongExpo.u4HWISPMaxGain;
    }

    if (u4MinSensorGain > handle->strPlainLongExpo.u4HWSensorMaxGain)
    {
        CamOsPrintf("[%s] u4MinSensorGain > HW : %06u\n", __FUNCTION__, handle->strPlainLongExpo.u4HWSensorMaxGain);
        u4MinSensorGain = handle->strPlainLongExpo.u4HWSensorMaxGain;
    }

    handle->strPlainLongExpo.u4MinISPGain = u4MinISPGain;
    handle->strPlainLongExpo.u4MinSensorGain = u4MinSensorGain;
    handle->bForceReCal = MS_TRUE;

    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] Max ISP/Sensor : %u / %u\n", __FUNCTION__, u4MinISPGain, u4MinSensorGain);

    return 0;
}

MS_S32 pAE_GetMinGains(cam_ae_handle_t *handle, MS_U32 *u4MinISPGain, MS_U32 *u4MinSensorGain)
{
    *u4MinISPGain = handle->strPlainLongExpo.u4MinISPGain;
    *u4MinSensorGain = handle->strPlainLongExpo.u4MinSensorGain;

    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] Min ISP/Sensor : %u / %u\n", __FUNCTION__, *u4MinISPGain, *u4MinSensorGain);

    return 0;
}

MS_S32 pAE_SetPlainExpTbl(cam_ae_handle_t *handle, AE_EXPO_TBL *pPlainLongExpoTbl, MS_CAM_BOOL bForceReCal)
{
    MS_U32 u4MaxISPGain = 0;
    MS_U32 u4MinISPGain = 0x40000;
    MS_U32 u4MaxSensorGain = 0;
    MS_U32 u4MinSensorGain = 0x40000;
    MS_U32 u4MaxUSec = 0;
    MS_U32 u4MinUSec = 1000000;
    MS_U32 u4TmpISPGain;
    MS_U32 u4MaxAperture = 220;
    MS_U32 u4MinAperture = 10;
    MS_CAM_BOOL bValidTbl;
    MS_S32 i;
    MS_U64 nRemainder = 0;

    if ((pPlainLongExpoTbl == NULL) || (pPlainLongExpoTbl->u2NumPoints == 0) || (pPlainLongExpoTbl->u2NumPoints > 16))
    {
        CamOsPrintf("[%26s] --------------- NULL pointer OR EmptyExpoTbl!!\n", __FUNCTION__);
        return -1;
    }

    for (i = 0; i < pPlainLongExpoTbl->u2NumPoints; i++)
    {
        if (pPlainLongExpoTbl->ExpoTbl[i].u4SensorGain == 0)
        {
            CamOsPrintf("[%26s] ---------------  PlainLongExpoTbl->ExpoTbl[%2d].u4SensorGain = %u(0)!!\n", __FUNCTION__, i, pPlainLongExpoTbl->ExpoTbl[i].u4SensorGain);
            return -1;
        }
        if (pPlainLongExpoTbl->ExpoTbl[i].u2FNumx10 == 0)
        {
            CamOsPrintf("[%26s] --------------- pPlainLongExpoTbl->ExpoTbl[%2d].u2FNumx10 = 0!!\n", __FUNCTION__, i);
            return -1;
        }

        u4TmpISPGain = CamOsMathDivU64((MS_U64)pPlainLongExpoTbl->ExpoTbl[i].u4TotalGain << 10, pPlainLongExpoTbl->ExpoTbl[i].u4SensorGain, &nRemainder);
        if ((MS_S32)u4TmpISPGain < 0)
            u4TmpISPGain = 0x7fffffff;

        if (u4MaxUSec < pPlainLongExpoTbl->ExpoTbl[i].u4USec)
            u4MaxUSec = pPlainLongExpoTbl->ExpoTbl[i].u4USec;

        if (u4MinUSec >= pPlainLongExpoTbl->ExpoTbl[i].u4USec)
            u4MinUSec = pPlainLongExpoTbl->ExpoTbl[i].u4USec;

        if (u4MaxAperture >= pPlainLongExpoTbl->ExpoTbl[i].u2FNumx10)
            u4MaxAperture = pPlainLongExpoTbl->ExpoTbl[i].u2FNumx10;

        if (u4MinAperture < pPlainLongExpoTbl->ExpoTbl[i].u2FNumx10)
            u4MinAperture = pPlainLongExpoTbl->ExpoTbl[i].u2FNumx10;

        if (u4MaxISPGain < u4TmpISPGain)
            u4MaxISPGain = u4TmpISPGain;

        if (u4MinISPGain >= u4TmpISPGain)
            u4MinISPGain = u4TmpISPGain;

        if (u4MaxISPGain > handle->strPlainLongExpo.u4HWISPMaxGain)
        {
            CamOsPrintf("[%26s] Index = %2d, DG Max - TBL > HW = %6u > %6u \n", __FUNCTION__, i, u4MaxISPGain, handle->strPlainLongExpo.u4HWISPMaxGain);
            u4MaxISPGain = handle->strPlainLongExpo.u4HWISPMaxGain;
        }

        if (u4MaxSensorGain < pPlainLongExpoTbl->ExpoTbl[i].u4SensorGain)
            u4MaxSensorGain = pPlainLongExpoTbl->ExpoTbl[i].u4SensorGain;

        if (u4MinSensorGain >= pPlainLongExpoTbl->ExpoTbl[i].u4SensorGain)
            u4MinSensorGain = pPlainLongExpoTbl->ExpoTbl[i].u4SensorGain;

        pPlainLongExpoTbl->TotalE[i] = CamOsMathDivU64((MS_U64)pPlainLongExpoTbl->ExpoTbl[i].u4TotalGain * pPlainLongExpoTbl->ExpoTbl[i].u4USec * 1024,
                                                       (MS_U64)pPlainLongExpoTbl->ExpoTbl[i].u2FNumx10 * pPlainLongExpoTbl->ExpoTbl[i].u2FNumx10, &nRemainder);

        if ((bForceReCal != MS_FALSE) && (handle->u2DbgLevel & 0x20))
            CamOsPrintf("[%24s]--idx:%2d----F#/US/TGain/AGain/TotalE:%3hu/%6u/%6u/%6u/%12llu\n", __FUNCTION__, i,
                        pPlainLongExpoTbl->ExpoTbl[i].u2FNumx10, pPlainLongExpoTbl->ExpoTbl[i].u4USec, pPlainLongExpoTbl->ExpoTbl[i].u4TotalGain,
                        pPlainLongExpoTbl->ExpoTbl[i].u4SensorGain, pPlainLongExpoTbl->TotalE[i]);
    }

    pPlainLongExpoTbl->u4MinISPGain = u4MinISPGain;
    pPlainLongExpoTbl->u4MinSensorGain = u4MinSensorGain;
    pPlainLongExpoTbl->u4MinUSec = u4MinUSec;
    pPlainLongExpoTbl->u4MaxISPGain = u4MaxISPGain;
    pPlainLongExpoTbl->u4MaxSensorGain = u4MaxSensorGain;
    pPlainLongExpoTbl->u4MaxUSec = u4MaxUSec;

    bValidTbl = (handle->strPlainLongExpo.u4HWSensorMinGain <= u4MinSensorGain) && (u4MaxSensorGain <= handle->strPlainLongExpo.u4HWSensorMaxGain) &&
                (handle->strPlainLongExpo.u4HWSensorMinUS <= u4MinUSec) &&
                (u4MaxUSec <= handle->strPlainLongExpo.u4HWSensorMaxUS);

    if (bValidTbl)
    {
        handle->strPlainLongExpo.u4MinISPGain = u4MinISPGain;
        handle->strPlainLongExpo.u4MaxISPGain = u4MaxISPGain;
        handle->strPlainLongExpo.u4MinSensorGain = u4MinSensorGain;
        handle->strPlainLongExpo.u4MaxSensorGain = u4MaxSensorGain;
        handle->strPlainLongExpo.u4MinShutter = u4MinUSec;
        handle->strPlainLongExpo.u4MaxShutter = u4MaxUSec;
        handle->strPlainLongExpo.u2HWMinAperture = u4MinAperture;
        handle->strPlainLongExpo.u2HWMaxAperture = u4MaxAperture;

        if ((bForceReCal != MS_FALSE) && (handle->u2DbgLevel & 0x20))
            CamOsPrintf("[%24s]----Min/Max F#: %hu,%hu, Min/Max Shutter: %u,%u, Min/Max AGain: %u,%u, Min/Max DGain: %u,%u \n", __FUNCTION__,
                        handle->strPlainLongExpo.u2HWMinAperture, handle->strPlainLongExpo.u2HWMaxAperture,
                        handle->strPlainLongExpo.u4MinShutter, handle->strPlainLongExpo.u4MaxShutter,
                        handle->strPlainLongExpo.u4MinSensorGain, handle->strPlainLongExpo.u4MaxSensorGain,
                        handle->strPlainLongExpo.u4MinISPGain, handle->strPlainLongExpo.u4MaxISPGain);

        memcpy(&handle->strPlainLongExpoTbl, pPlainLongExpoTbl, sizeof(AE_EXPO_TBL));
        memcpy(&handle->strUserParam.strPlainLongExpoTbl, pPlainLongExpoTbl, sizeof(AE_EXPO_TBL));

        AE_ConversionExpoTbl(&handle->strApexLongExpoTbl, pPlainLongExpoTbl);

        handle->bForceReCal |= bForceReCal;

        return 0;
    }

    CamOsPrintf("[%26s]-------------HW:%u/%u/%u/%u-----TBL:%u/%u/%u/%u-----Plain Table is not valid!\n", __FUNCTION__,
                handle->strPlainLongExpo.u4HWSensorMinGain, handle->strPlainLongExpo.u4HWSensorMaxGain,
                handle->strPlainLongExpo.u4HWSensorMinUS, handle->strPlainLongExpo.u4HWSensorMaxUS,
                u4MinSensorGain, u4MaxSensorGain, u4MinUSec, u4MaxUSec);

    return -1;
}

MS_S32 pAE_SetPlainShortExpTbl(cam_ae_handle_t *handle, AE_EXPO_TBL *pPlainShortExpoTbl, MS_CAM_BOOL bForceReCal)
{
    MS_U32 u4MaxISPGain = 0;
    MS_U32 u4MinISPGain = 0x40000;
    MS_U32 u4MaxSensorGain = 0;
    MS_U32 u4MinSensorGain = 0x40000;
    MS_U32 u4MaxUSec = 0;
    MS_U32 u4MinUSec = 1000000;
    MS_U32 u4TmpISPGain;
    MS_U16 u2MaxAperture = 220;
    MS_U16 u2MinAperture = 10;
    MS_CAM_BOOL bValidTbl;
    MS_S32 i;
    MS_U64 nRemainder = 0;

    if ((pPlainShortExpoTbl == NULL) || (pPlainShortExpoTbl->u2NumPoints == 0) || (pPlainShortExpoTbl->u2NumPoints > 16))
    {
        CamOsPrintf("[%26s] --------------- NULL pointer OR EmptyExpoTbl !!\n", __FUNCTION__);
        return -1;
    }

    for (i = 0; i < pPlainShortExpoTbl->u2NumPoints; i++)
    {
        if (pPlainShortExpoTbl->ExpoTbl[i].u4SensorGain == 0)
        {
            CamOsPrintf("[%26s] --------------- PlainShortExpoTbl->ExpoTbl[%2d].u4SensorGain = %u(0)!!\n", __FUNCTION__, i, pPlainShortExpoTbl->ExpoTbl[i].u4SensorGain);
            return -1;
        }
        if (pPlainShortExpoTbl->ExpoTbl[i].u2FNumx10 == 0)
        {
            CamOsPrintf("[%26s] --------------- pPlainShortExpoTbl->ExpoTbl[%2d].u2FNumx10 = 0!!\n", __FUNCTION__, i);
            return -1;
        }

        u4TmpISPGain = CamOsMathDivU64((MS_U64)pPlainShortExpoTbl->ExpoTbl[i].u4TotalGain << 10, pPlainShortExpoTbl->ExpoTbl[i].u4SensorGain, &nRemainder);
        if ((MS_S32)u4TmpISPGain < 0)
            u4TmpISPGain = 0x7fffffff;

        if (u4MaxUSec < pPlainShortExpoTbl->ExpoTbl[i].u4USec)
            u4MaxUSec = pPlainShortExpoTbl->ExpoTbl[i].u4USec;

        if (u4MinUSec >= pPlainShortExpoTbl->ExpoTbl[i].u4USec)
            u4MinUSec = pPlainShortExpoTbl->ExpoTbl[i].u4USec;

        if (u2MaxAperture >= pPlainShortExpoTbl->ExpoTbl[i].u2FNumx10)
            u2MaxAperture = pPlainShortExpoTbl->ExpoTbl[i].u2FNumx10;

        if (u2MinAperture < pPlainShortExpoTbl->ExpoTbl[i].u2FNumx10)
            u2MinAperture = pPlainShortExpoTbl->ExpoTbl[i].u2FNumx10;

        if (u4MaxISPGain < u4TmpISPGain)
            u4MaxISPGain = u4TmpISPGain;

        if (u4MinISPGain >= u4TmpISPGain)
            u4MinISPGain = u4TmpISPGain;

        if (u4MaxISPGain > handle->strPlainShortExpo.u4HWISPMaxGain)
        {
            CamOsPrintf("[%26s] Index = %2d, DG Max - TBL > HW = %6u > %6u \n", __FUNCTION__, i, u4MaxISPGain, handle->strPlainLongExpo.u4HWISPMaxGain);
            u4MaxISPGain = handle->strPlainShortExpo.u4HWISPMaxGain;
        }

        if (u4MaxSensorGain < pPlainShortExpoTbl->ExpoTbl[i].u4SensorGain)
            u4MaxSensorGain = pPlainShortExpoTbl->ExpoTbl[i].u4SensorGain;

        if (u4MinSensorGain >= pPlainShortExpoTbl->ExpoTbl[i].u4SensorGain)
            u4MinSensorGain = pPlainShortExpoTbl->ExpoTbl[i].u4SensorGain;

        pPlainShortExpoTbl->TotalE[i] = CamOsMathDivU64((MS_U64)pPlainShortExpoTbl->ExpoTbl[i].u4TotalGain * pPlainShortExpoTbl->ExpoTbl[i].u4USec * 1024,
                                                        (MS_U64)pPlainShortExpoTbl->ExpoTbl[i].u2FNumx10 * pPlainShortExpoTbl->ExpoTbl[i].u2FNumx10, &nRemainder);

        if ((bForceReCal != MS_FALSE) && (handle->u2DbgLevel & 0x20))
            CamOsPrintf("[%24s]--idx:%2d----F#/US/TGain/AGain/TotalE:%3hu/%6u/%6u/%6u/%12llu\n", __FUNCTION__, i,
                        pPlainShortExpoTbl->ExpoTbl[i].u2FNumx10, pPlainShortExpoTbl->ExpoTbl[i].u4USec, pPlainShortExpoTbl->ExpoTbl[i].u4TotalGain,
                        pPlainShortExpoTbl->ExpoTbl[i].u4SensorGain, pPlainShortExpoTbl->TotalE[i]);
    }

    pPlainShortExpoTbl->u4MinISPGain = u4MinISPGain;
    pPlainShortExpoTbl->u4MinSensorGain = u4MinSensorGain;
    pPlainShortExpoTbl->u4MinUSec = u4MinUSec;
    pPlainShortExpoTbl->u4MaxISPGain = u4MaxISPGain;
    pPlainShortExpoTbl->u4MaxSensorGain = u4MaxSensorGain;
    pPlainShortExpoTbl->u4MaxUSec = u4MaxUSec;

    bValidTbl = (handle->strPlainShortExpo.u4HWSensorMinGain <= u4MinSensorGain) && (u4MaxSensorGain <= handle->strPlainShortExpo.u4HWSensorMaxGain) &&
                (handle->strPlainShortExpo.u4HWSensorMinUS <= u4MinUSec) &&
                (u4MaxUSec <= handle->strPlainShortExpo.u4HWSensorMaxUS);

    if (bValidTbl)
    {
        handle->strPlainShortExpo.u4MinISPGain = u4MinISPGain;
        handle->strPlainShortExpo.u4MaxISPGain = u4MaxISPGain;
        handle->strPlainShortExpo.u4MinSensorGain = u4MinSensorGain;
        handle->strPlainShortExpo.u4MaxSensorGain = u4MaxSensorGain;
        handle->strPlainShortExpo.u4MinShutter = u4MinUSec;
        handle->strPlainShortExpo.u4MaxShutter = u4MaxUSec;
        handle->strPlainShortExpo.u2HWMinAperture = u2MinAperture;
        handle->strPlainShortExpo.u2HWMaxAperture = u2MaxAperture;

        if ((bForceReCal != MS_FALSE) && (handle->u2DbgLevel & 0x20))
            CamOsPrintf("[%24s]----Min/Max F#: %hu,%hu, Min/Max Shutter: %u,%u, Min/Max AGain: %u,%u, Min/Max DGain: %u,%u \n", __FUNCTION__,
                        handle->strPlainShortExpo.u2HWMinAperture, handle->strPlainShortExpo.u2HWMaxAperture,
                        handle->strPlainShortExpo.u4MinShutter, handle->strPlainShortExpo.u4MaxShutter,
                        handle->strPlainShortExpo.u4MinSensorGain, handle->strPlainShortExpo.u4MaxSensorGain,
                        handle->strPlainShortExpo.u4MinISPGain, handle->strPlainShortExpo.u4MaxISPGain);

        memcpy(&handle->strPlainShortExpoTbl, pPlainShortExpoTbl, sizeof(AE_EXPO_TBL));
        memcpy(&handle->strUserParam.strPlainShortExpoTbl, pPlainShortExpoTbl, sizeof(AE_EXPO_TBL));

        AE_ConversionExpoTbl(&handle->strApexShortExpoTbl, pPlainShortExpoTbl);

        handle->bForceReCal |= bForceReCal;

        return 0;
    }

    CamOsPrintf("[%26s]-------------HW:%u/%u/%u/%u-----TBL:%u/%u/%u/%u-----Plain Table is not valid!\n", __FUNCTION__,
                handle->strPlainShortExpo.u4HWSensorMinGain, handle->strPlainShortExpo.u4HWSensorMaxGain,
                handle->strPlainShortExpo.u4HWSensorMinUS, handle->strPlainShortExpo.u4HWSensorMaxUS,
                u4MinSensorGain, u4MaxSensorGain, u4MinUSec, u4MaxUSec);

    return -1;
}

MS_S32 pAE_GetPlainExpTbl(cam_ae_handle_t *handle, AE_EXPO_TBL *pPlainLongExpoTbl)
{
    if (pPlainLongExpoTbl != NULL)
        memcpy(pPlainLongExpoTbl, &handle->strUserParam.strPlainLongExpoTbl, sizeof(AE_EXPO_TBL));

    return 0;
}

MS_S32 pAE_GetPlainShortExpTbl(cam_ae_handle_t *handle, AE_EXPO_TBL *pPlainShortExpoTbl)
{
    if (pPlainShortExpoTbl != NULL)
        memcpy(pPlainShortExpoTbl, &handle->strUserParam.strPlainShortExpoTbl, sizeof(AE_EXPO_TBL));

    return 0;
}

MS_S32 pAE_SetAEWinWgtType(cam_ae_handle_t *handle, AE_WIN_WGT wght)
{
    handle->strUserParam.eWinWght = (wght > AE_SPOT) ? AE_SPOT : wght;
    handle->strUserParam.bIsChanged = MS_TRUE;

    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] Type : %7s\n", __FUNCTION__,
                    (wght == AE_AVERAGE) ? "AVERAGE" : ((wght == AE_CENTER_WGHT) ? "CENTER" : ((wght == AE_SPOT) ? "SPOT" : "UNKNOW")));

    return 0;
}

MS_S32 pAE_GetAEWinWgtType(cam_ae_handle_t *handle, AE_WIN_WGT *wght)
{
    *wght = handle->strUserParam.eWinWght;

    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] Type : %7s\n", __FUNCTION__,
                    (*wght == AE_AVERAGE) ? "AVERAGE" : ((*wght == AE_CENTER_WGHT) ? "CENTER" : ((*wght == AE_SPOT) ? "SPOT" : "UNKNOW")));

    return 0;
}

MS_S32 pAE_SetAEWinWgtTbl(cam_ae_handle_t *handle, MS_U8 *pAverageWghtTbl, MS_U8 *pCenterWghtTbl, MS_U8 *pSpotWghtTbl)
{
    memcpy(handle->strUserParam.uWghts[AE_AVERAGE], pAverageWghtTbl, sizeof(handle->strUserParam.uWghts[AE_AVERAGE]));
    memcpy(handle->strUserParam.uWghts[AE_CENTER_WGHT], pCenterWghtTbl, sizeof(handle->strUserParam.uWghts[AE_CENTER_WGHT]));
    memcpy(handle->strUserParam.uWghts[AE_SPOT], pSpotWghtTbl, sizeof(handle->strUserParam.uWghts[AE_SPOT]));

    handle->strUserParam.bIsChanged = MS_TRUE;

    return 0;
}

MS_S32 pAE_GetAEWinWgtTbl(cam_ae_handle_t *handle, MS_U8 *pAverageWghtTbl, MS_U8 *pCenterWghtTbl, MS_U8 *pSpotWghtTbl)
{
    if (pAverageWghtTbl != NULL)
        memcpy(pAverageWghtTbl, handle->uWghts[AE_AVERAGE], sizeof(handle->uWghts[AE_AVERAGE]));

    if (pCenterWghtTbl != NULL)
        memcpy(pCenterWghtTbl, handle->uWghts[AE_CENTER_WGHT], sizeof(handle->uWghts[AE_CENTER_WGHT]));

    if (pSpotWghtTbl != NULL)
        memcpy(pSpotWghtTbl, handle->uWghts[AE_SPOT], sizeof(handle->uWghts[AE_SPOT]));

    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] \n", __FUNCTION__);

    return 0;
}

MS_S32 pAE_SetFlicker(cam_ae_handle_t *handle, AE_BANDING bs)
{
    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] This function has not effect due to it reduce the code size.\r\n", __FUNCTION__);

    return 0;
}

MS_S32 pAE_GetFlicker(cam_ae_handle_t *handle, AE_BANDING *bs)
{
    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] This function has not effect due to it reduce the code size.\r\n", __FUNCTION__);

    return 0;
}

MS_S32 pAE_SetFlickerMode(cam_ae_handle_t *handle, AE_FLICKER_MODE mode)
{
    return 0;
}

MS_S32 pAE_GetFlickerMode(cam_ae_handle_t *handle, AE_FLICKER_MODE *mode)
{
    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] This function has not effect due to it reduce the code size.\r\n", __FUNCTION__);

    return 0;
}

MS_S32 pAE_SetFlickerModeEX(cam_ae_handle_t *handle, AE_FLICKER_DETECT_TYPE_t *strParam)
{
    handle->strUserParam.strFlickerEx.bEnable = (strParam->bEnable > MS_TRUE) ? MS_TRUE : strParam->bEnable;
    handle->strUserParam.strFlickerEx.enOpType = (strParam->enOpType > OP_TYP_MANUAL) ? OP_TYP_MANUAL : strParam->enOpType;
    handle->strUserParam.strFlickerEx.uAmpSensitivity = (strParam->uAmpSensitivity < 1) ? 1 : strParam->uAmpSensitivity;
    handle->strUserParam.strFlickerEx.uAmpSensitivity = (handle->strUserParam.strFlickerEx.uAmpSensitivity > 100) ? 100 : handle->strUserParam.strFlickerEx.uAmpSensitivity;
    handle->strUserParam.strFlickerEx.uScoreThd = (strParam->uScoreThd < 1) ? 1 : strParam->uScoreThd;
    handle->strUserParam.strFlickerEx.uScoreThd = (handle->strUserParam.strFlickerEx.uScoreThd > 100) ? 100 : handle->strUserParam.strFlickerEx.uScoreThd;
    handle->strUserParam.strFlickerEx.uRefreshCycles = (strParam->uRefreshCycles < 1) ? 1 : strParam->uRefreshCycles;
    handle->strUserParam.strFlickerEx.uRefreshCycles = (handle->strUserParam.strFlickerEx.uRefreshCycles > 10) ? 10 : handle->strUserParam.strFlickerEx.uRefreshCycles;
    handle->strUserParam.strFlickerEx.uValidTimesThd = (strParam->uValidTimesThd < 1) ? 1 : strParam->uValidTimesThd;
    handle->strUserParam.strFlickerEx.uValidTimesThd = (handle->strUserParam.strFlickerEx.uValidTimesThd > 10) ? 10 : handle->strUserParam.strFlickerEx.uValidTimesThd;
    handle->strUserParam.strFlickerEx.eFlickerType = (strParam->eFlickerType > AE_FLICKER_DETECT_50HZ) ? AE_FLICKER_DETECT_50HZ : strParam->eFlickerType;
    handle->strUserParam.bIsChanged = MS_TRUE;

    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] Auto = %5s, OpType = %6s, AmpSensitivity = %3hhu, ScoreThd = %3hhu, RefreshCycles = %4hhu, ValidTimes = %3hhu, Flicker Mode = %s\n", __FUNCTION__,
                    (strParam->bEnable != MS_FALSE) ? "TRUE" : "FALSE", (strParam->enOpType == OP_TYP_AUTO) ? "AUTO" : "MANUAL",
                    strParam->uAmpSensitivity, strParam->uScoreThd, strParam->uRefreshCycles, strParam->uValidTimesThd,
                    (strParam->eFlickerType == AE_FLICKER_DETECT_50HZ) ? "50HZ" : "60HZ");

    return 0;
}

MS_S32 pAE_GetFlickerModeEX(cam_ae_handle_t *handle, AE_FLICKER_DETECT_TYPE_t *strParam)
{
    strParam->bEnable = handle->strUserParam.strFlickerEx.bEnable;
    strParam->enOpType = handle->strUserParam.strFlickerEx.enOpType;
    strParam->uAmpSensitivity = handle->strUserParam.strFlickerEx.uAmpSensitivity;
    strParam->uScoreThd = handle->strUserParam.strFlickerEx.uScoreThd;
    strParam->uRefreshCycles = handle->strUserParam.strFlickerEx.uRefreshCycles;
    strParam->uValidTimesThd = handle->strUserParam.strFlickerEx.uValidTimesThd;
    strParam->eFlickerType = handle->strUserParam.strFlickerEx.eFlickerType;

    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] Auto = %5s, OpType = %6s, AmpSensitivity = %3hhu, ScoreThd = %3hhu, RefreshCycles = %4hhu, ValidTimes = %3hhu, Flicker Mode = %s\n", __FUNCTION__,
                    (strParam->bEnable == MS_FALSE) ? "FALSE" : "TRUE", (strParam->enOpType == OP_TYP_AUTO) ? "AUTO" : "MANUAL",
                    strParam->uAmpSensitivity, strParam->uScoreThd, strParam->uRefreshCycles, strParam->uValidTimesThd,
                    (strParam->eFlickerType == AE_FLICKER_DETECT_50HZ) ? "50HZ" : "60HZ");

    return 0;
}

MS_S32 pAE_SetAEStrategy(cam_ae_handle_t *handle, AE_STRATEGY_PARAM *strParam)
{
    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] This function has not effect due to it reduce the code size.\r\n", __FUNCTION__);

    return 0;
}

MS_S32 pAE_GetAEStrategy(cam_ae_handle_t *handle, AE_STRATEGY_PARAM *strParam)
{
    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] This function has not effect due to it reduce the code size.\r\n", __FUNCTION__);

    return 0;
}

MS_S32 pAE_SetAEStrategyEX(cam_ae_handle_t *handle, AE_STRATEGYEX_MI_PARAM *strParam)
{
    MS_U8 i;
    MS_U16 Max = 0;

    handle->strUserParam.strStrategyExParam.bEnable = strParam->bEnable;
    handle->strUserParam.strStrategyExParam.eMode = strParam->eMode;
    handle->strUserParam.strStrategyExParam.ePriority = strParam->ePriority;

    handle->strUserParam.strStrategyExParam.strBTThdY.u2NumOfPoints = strParam->u2BT_NodeNum;
    memcpy(handle->strUserParam.strStrategyExParam.strBTThdY.i4X, strParam->u4BT_NodeBV, sizeof(strParam->u4BT_NodeBV));
    memcpy(handle->strUserParam.strStrategyExParam.strBTThdY.i4Y, strParam->u4BT_ThdY, sizeof(strParam->u4BT_ThdY));

    handle->strUserParam.strStrategyExParam.strBTPercentx10.u2NumOfPoints = strParam->u2BT_NodeNum;
    memcpy(handle->strUserParam.strStrategyExParam.strBTPercentx10.i4X, strParam->u4BT_NodeBV, sizeof(strParam->u4BT_NodeBV));
    memcpy(handle->strUserParam.strStrategyExParam.strBTPercentx10.i4Y, strParam->u4BT_Percentx10, sizeof(strParam->u4BT_Percentx10));

    handle->strUserParam.strStrategyExParam.strBTTargetx10.u2NumOfPoints = strParam->u2BT_NodeNum;
    memcpy(handle->strUserParam.strStrategyExParam.strBTTargetx10.i4X, strParam->u4BT_NodeBV, sizeof(strParam->u4BT_NodeBV));
    memcpy(handle->strUserParam.strStrategyExParam.strBTTargetx10.i4Y, strParam->u4BT_TargetYx10, sizeof(strParam->u4BT_TargetYx10));

    handle->strUserParam.strStrategyExParam.strLowerBound.u2NumOfPoints = strParam->u2BT_NodeNum;
    memcpy(handle->strUserParam.strStrategyExParam.strLowerBound.i4X, strParam->u4BT_NodeBV, sizeof(strParam->u4BT_NodeBV));
    memcpy(handle->strUserParam.strStrategyExParam.strLowerBound.i4Y, strParam->u4BT_MaxOffsetDown, sizeof(strParam->u4BT_MaxOffsetDown));

    handle->strUserParam.strStrategyExParam.strDTThdY.u2NumOfPoints = strParam->u2DT_NodeNum;
    memcpy(handle->strUserParam.strStrategyExParam.strDTThdY.i4X, strParam->u4DT_NodeBV, sizeof(strParam->u4DT_NodeBV));
    memcpy(handle->strUserParam.strStrategyExParam.strDTThdY.i4Y, strParam->u4DT_ThdY, sizeof(strParam->u4DT_ThdY));

    handle->strUserParam.strStrategyExParam.strDTPercentx10.u2NumOfPoints = strParam->u2DT_NodeNum;
    memcpy(handle->strUserParam.strStrategyExParam.strDTPercentx10.i4X, strParam->u4DT_NodeBV, sizeof(strParam->u4DT_NodeBV));
    memcpy(handle->strUserParam.strStrategyExParam.strDTPercentx10.i4Y, strParam->u4DT_Percentx10, sizeof(strParam->u4DT_Percentx10));

    handle->strUserParam.strStrategyExParam.strDTTargetx10.u2NumOfPoints = strParam->u2DT_NodeNum;
    memcpy(handle->strUserParam.strStrategyExParam.strDTTargetx10.i4X, strParam->u4DT_NodeBV, sizeof(strParam->u4DT_NodeBV));
    memcpy(handle->strUserParam.strStrategyExParam.strDTTargetx10.i4Y, strParam->u4DT_TargetYx10, sizeof(strParam->u4DT_TargetYx10));

    handle->strUserParam.strStrategyExParam.strUpperBound.u2NumOfPoints = strParam->u2DT_NodeNum;
    memcpy(handle->strUserParam.strStrategyExParam.strUpperBound.i4X, strParam->u4DT_NodeBV, sizeof(strParam->u4DT_NodeBV));
    memcpy(handle->strUserParam.strStrategyExParam.strUpperBound.i4Y, strParam->u4DT_MaxOffsetUp, sizeof(strParam->u4DT_MaxOffsetUp));

    for (i = 0; i < strParam->u2BT_NodeNum; i++)
    {
        if (strParam->u4BT_MaxOffsetDown[i] > Max)
            Max = strParam->u4BT_MaxOffsetDown[i];
    }
    handle->strStrategyEx.u2MaxOffsetDown = Max;
    Max = 0;
    for (i = 0; i < strParam->u2DT_NodeNum; i++)
    {
        if (strParam->u4DT_MaxOffsetUp[i] > Max)
            Max = strParam->u4DT_MaxOffsetUp[i];
    }
    handle->strStrategyEx.u2MaxOffsetUp = Max;

    handle->strUserParam.bIsChanged = MS_TRUE;

    return 0;
}

MS_S32 pAE_SetAEStrategyEX_ADV(cam_ae_handle_t *handle, AE_STRATEGYEX_ADV_MI_PARAM *strParam)
{
    handle->strUserParam.strStrategyExParam.u2WeightRatio1 = strParam->u2WeightRatio1;
    handle->strUserParam.strStrategyExParam.u2WeightRatio2 = strParam->u2WeightRatio2;

    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] Weight1 (IN,OUT) = (%5d,%5d)\n", __FUNCTION__, strParam->u2WeightRatio1, handle->strUserParam.strStrategyExParam.u2WeightRatio1);
    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] Weight2 (IN,OUT) = (%5d,%5d)\n", __FUNCTION__, strParam->u2WeightRatio2, handle->strUserParam.strStrategyExParam.u2WeightRatio2);

    handle->strUserParam.bIsChanged = MS_TRUE;
    handle->bForceReCal = MS_TRUE;

    return 0;
}

MS_S32 pAE_GetAEStrategyEX(cam_ae_handle_t *handle, AE_STRATEGYEX_MI_PARAM *strParam)
{
    strParam->bEnable = handle->strUserParam.strStrategyExParam.bEnable;
    strParam->ePriority = handle->strUserParam.strStrategyExParam.ePriority;
    strParam->eMode = handle->strUserParam.strStrategyExParam.eMode;

    strParam->u2BT_NodeNum = handle->strUserParam.strStrategyExParam.strBTThdY.u2NumOfPoints;
    memcpy(strParam->u4BT_NodeBV, handle->strUserParam.strStrategyExParam.strBTThdY.i4X, sizeof(handle->strUserParam.strStrategyExParam.strBTThdY.i4X));
    memcpy(strParam->u4BT_ThdY, handle->strUserParam.strStrategyExParam.strBTThdY.i4Y, sizeof(handle->strUserParam.strStrategyExParam.strBTThdY.i4Y));
    memcpy(strParam->u4BT_Percentx10, handle->strUserParam.strStrategyExParam.strBTPercentx10.i4Y, sizeof(handle->strUserParam.strStrategyExParam.strBTPercentx10.i4Y));
    memcpy(strParam->u4BT_TargetYx10, handle->strUserParam.strStrategyExParam.strBTTargetx10.i4Y, sizeof(handle->strUserParam.strStrategyExParam.strBTTargetx10.i4Y));
    memcpy(strParam->u4BT_MaxOffsetDown, handle->strUserParam.strStrategyExParam.strLowerBound.i4Y, sizeof(handle->strUserParam.strStrategyExParam.strLowerBound.i4Y));

    strParam->u2DT_NodeNum = handle->strUserParam.strStrategyExParam.strDTThdY.u2NumOfPoints;
    memcpy(strParam->u4DT_NodeBV, handle->strUserParam.strStrategyExParam.strDTThdY.i4X, sizeof(handle->strUserParam.strStrategyExParam.strDTThdY.i4X));
    memcpy(strParam->u4DT_ThdY, handle->strUserParam.strStrategyExParam.strDTThdY.i4Y, sizeof(handle->strUserParam.strStrategyExParam.strDTThdY.i4Y));
    memcpy(strParam->u4DT_Percentx10, handle->strUserParam.strStrategyExParam.strDTPercentx10.i4Y, sizeof(handle->strUserParam.strStrategyExParam.strDTPercentx10.i4Y));
    memcpy(strParam->u4DT_TargetYx10, handle->strUserParam.strStrategyExParam.strDTTargetx10.i4Y, sizeof(handle->strUserParam.strStrategyExParam.strDTTargetx10.i4Y));
    memcpy(strParam->u4DT_MaxOffsetUp, handle->strUserParam.strStrategyExParam.strUpperBound.i4Y, sizeof(handle->strUserParam.strStrategyExParam.strUpperBound.i4Y));

    return 0;
}

MS_S32 pAE_GetAEStrategyEX_ADV(cam_ae_handle_t *handle, AE_STRATEGYEX_ADV_MI_PARAM *strParam)
{
    strParam->u2WeightRatio1 = handle->strUserParam.strStrategyExParam.u2WeightRatio1;
    strParam->u2WeightRatio2 = handle->strUserParam.strStrategyExParam.u2WeightRatio2;

    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] Weight1 (IN,OUT) = (%5d,%5d)\n", __FUNCTION__, handle->strUserParam.strStrategyExParam.u2WeightRatio1, strParam->u2WeightRatio1);
    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] Weight2 (IN,OUT) = (%5d,%5d)\n", __FUNCTION__, handle->strUserParam.strStrategyExParam.u2WeightRatio2, strParam->u2WeightRatio2);

    return 0;
}

MS_S32 pAE_SetRGBIRAE(cam_ae_handle_t *handle, AE_RGBIR_AE *strParam)
{
    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] This function has not effect due to it reduce the code size.\r\n", __FUNCTION__);

    return 0;
}

MS_S32 pAE_GetRGBIRAE(cam_ae_handle_t *handle, AE_RGBIR_AE *strParam)
{
    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] This function has not effect due to it reduce the code size.\r\n", __FUNCTION__);

    return 0;
}

MS_S32 pAE_SetAeHdrRatio(cam_ae_handle_t *handle, AE_HDR_TYPE *AeHdr)
{
    MS_U8 i;

    handle->strAeHdrLut.u2NumOfPoints = AeHdr->AeHdrRatio.u2NumOfPoints;
    for (i = 0; i < 16; i++)
    {
        handle->strAeHdrLut.i4X[i] = AeHdr->AeHdrRatio.i4X[i];
        handle->strAeHdrLut.i4Y[i] = AeHdr->AeHdrRatio.i4Y[i];
    }

    return 0;
}

MS_S32 pAE_GetAeHdrRatio(cam_ae_handle_t *handle, AE_HDR_TYPE *AeHdr)
{
    MS_U8 i;

    AeHdr->AeHdrRatio.u2NumOfPoints = handle->strAeHdrLut.u2NumOfPoints;
    for (i = 0; i < 16; i++)
    {
        AeHdr->AeHdrRatio.i4X[i] = handle->strAeHdrLut.i4X[i];
        AeHdr->AeHdrRatio.i4Y[i] = handle->strAeHdrLut.i4Y[i];
    }

    return 0;
}

MS_U32 pAE_GetLumY(cam_ae_handle_t *handle)
{
    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] %u\n", __FUNCTION__, handle->u4CurYx10[0][handle->uCurYSyncIdx]);

    return handle->u4CurYx10[0][handle->uCurYSyncIdx];
}

MS_U32 pAE_GetAvgY(cam_ae_handle_t *handle)
{
    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] %u\n", __FUNCTION__, handle->u4AvgYx10[0]);

    return handle->u4AvgYx10[0];
}

MS_U32 pAE_GetHist(cam_ae_handle_t *handle, MS_U32 *pHist128)
{
    MS_S32 i;

    for (i = 0; i < 128; i++)
        pHist128[i] = handle->strAEStat.u2Hist[1][i];

    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] pHist128[0]:%5u, pHist128[16]:%5u, pHist128[32]:%5u, pHist128[64]:%5u\n", __FUNCTION__, pHist128[0], pHist128[16],
                pHist128[32], pHist128[64]);

    return 0;
}

MS_U32 pAE_GetShortHist(cam_ae_handle_t *handle, MS_U32 *pHist128)
{
    MS_S32 i;

    for (i = 0; i < 128; i++)
        pHist128[i] = handle->strAEStat.u2HistShort[1][i];

    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] pHist128[0]:%5u, pHist128[16]:%5u, pHist128[32]:%5u, pHist128[64]:%5u\n", __FUNCTION__, pHist128[0], pHist128[16],
                pHist128[32], pHist128[64]);

    return 0;
}

MS_U32 pAE_GetCurLV(cam_ae_handle_t *handle)
{
    return pAE_GetLV(handle);
}

MS_S32 pAE_GetCurBV(cam_ae_handle_t *handle)
{
    return pAE_GetBV(handle);
}

MS_S32 pAE_GetCurExpo(cam_ae_handle_t *handle, MS_U16 *u2FNx10, MS_U32 *u4SensorGain, MS_U32 *u4ISPGain, MS_U32 *u4US)
{
    *u2FNx10 = handle->strPlainLongExpo.u2Fnx10;
    *u4SensorGain = handle->strPlainLongExpo.u4SensorGain;
    *u4ISPGain = handle->strPlainLongExpo.u4ISPGain;
    *u4US = handle->strPlainLongExpo.u4SensorUSec;

    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s]  Long Exposure - FN:%hu, SG:%u, DG:%u, US:%u\n", __FUNCTION__, *u2FNx10, *u4SensorGain, *u4ISPGain, *u4US);

    return 0;
}

MS_S32 pAE_GetCurShortExpo(cam_ae_handle_t *handle, MS_U16 *u2FNx10, MS_U32 *u4SensorGain, MS_U32 *u4ISPGain, MS_U32 *u4US)
{
    *u2FNx10 = handle->strPlainShortExpo.u2Fnx10;
    *u4SensorGain = handle->strPlainShortExpo.u4SensorGain;
    *u4ISPGain = handle->strPlainShortExpo.u4ISPGain;
    *u4US = handle->strPlainShortExpo.u4SensorUSec;

    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] Short Exposure - FN:%hu, SG:%u, DG:%u, US:%u\n", __FUNCTION__, *u2FNx10, *u4SensorGain, *u4ISPGain, *u4US);

    return 0;
}

MS_S32 pAE_SetStabilizerParam(cam_ae_handle_t *handle, AE_STABILIZER_PARAM *StrStbParam)
{
    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] This function has not effect due to it reduce the code size.\r\n", __FUNCTION__);

    return 0;
}

MS_S32 pAE_GetStabilizerParam(cam_ae_handle_t *handle, AE_STABILIZER_PARAM *StrStbParam)
{
    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] This function has not effect due to it reduce the code size.\r\n", __FUNCTION__);

    return 0;
}

MS_S32 pAE_SetLumaWgtParam(cam_ae_handle_t *handle, AE_LUMA_WGT_TYPE_t *strParam)
{
    MS_U8 i;

    memcpy(&handle->strUserParam.strLumaWgtParam, strParam, sizeof(AE_LUMA_WGT_TYPE_t));
    handle->strUserParam.bIsChanged = MS_TRUE;
    handle->bForceReCal = MS_TRUE;

    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] Luma Wgt - Enable       = %-5s\n", __FUNCTION__, (strParam->bEnable == MS_TRUE) ? "TRUE" : "FALSE");
    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf(" %24s  Sat Count Threshold     = %-4hu\n", "", strParam->u2SatCntThd);
    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf(" %24s  Wei Luma LUT - Number   = %-2hu\n", "", strParam->WeightLuma.u2NumOfPoints);

    for (i = 0; i < strParam->WeightLuma.u2NumOfPoints; i++)
    {
        if (handle->u2DbgLevel & 0x20)
            CamOsPrintf(" %24s   LUT[%2hhu] -  (X,Y) = (%-4d,%-4d)\n", "", i, strParam->WeightLuma.i4X[i], strParam->WeightLuma.i4Y[i]);
    }

    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf(" %24s  Wei SatCnt LUT - Number = %-2hu\n", "", strParam->WeightSatCnt.u2NumOfPoints);

    for (i = 0; i < strParam->WeightSatCnt.u2NumOfPoints; i++)
    {
        if (handle->u2DbgLevel & 0x20)
            CamOsPrintf(" %24s   LUT[%2hhu] -  (X,Y) = (%-4d,%-4d)\n", "", i, strParam->WeightSatCnt.i4X[i], strParam->WeightSatCnt.i4Y[i]);
    }

    return 0;
}

MS_S32 pAE_GetLumaWgtParam(cam_ae_handle_t *handle, AE_LUMA_WGT_TYPE_t *strParam)
{
    MS_U8 i;

    memcpy(strParam, &handle->strUserParam.strLumaWgtParam, sizeof(AE_LUMA_WGT_TYPE_t));

    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] Luma Wgt - Enable       = %-5s\n", __FUNCTION__, (strParam->bEnable == MS_TRUE) ? "TRUE" : "FALSE");
    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf(" %24s  Sat Count Threshold     = %-4hu\n", "", strParam->u2SatCntThd);
    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf(" %24s  Wei Luma LUT - Number   = %-2hu\n", "", strParam->WeightLuma.u2NumOfPoints);

    for (i = 0; i < strParam->WeightLuma.u2NumOfPoints; i++)
    {
        if (handle->u2DbgLevel & 0x20)
            CamOsPrintf(" %24s   LUT[%2hhu] -  (X,Y) = (%-4d,%-4d)\n", "", i, strParam->WeightLuma.i4X[i], strParam->WeightLuma.i4Y[i]);
    }

    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf(" %24s  Wei SatCnt LUT - Number = %-2hu\n", "", strParam->WeightSatCnt.u2NumOfPoints);

    for (i = 0; i < strParam->WeightSatCnt.u2NumOfPoints; i++)
    {
        if (handle->u2DbgLevel & 0x20)
            CamOsPrintf(" %24s   LUT[%2hhu] -  (X,Y) = (%-4d,%-4d)\n", "", i, strParam->WeightSatCnt.i4X[i], strParam->WeightSatCnt.i4Y[i]);
    }

    return 0;
}

MS_S32 pAE_SetPowerLineParam(cam_ae_handle_t *handle, AE_POWERLINE_FLICKER_PARAM *StrPLParam)
{
    memcpy(&handle->strUserParam.strPLParam, StrPLParam, sizeof(AE_POWERLINE_FLICKER_PARAM));

    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] Enable = %s, Ratio = %5lu\n", __FUNCTION__, (StrPLParam->bEnable == MS_TRUE) ? "TRUE" : "FALSE", (unsigned long)StrPLParam->u2Ratio);

    handle->strUserParam.bIsChanged = MS_TRUE;
    handle->bForceReCal = MS_TRUE;

    return 0;
}

MS_S32 pAE_GetPowerLineParam(cam_ae_handle_t *handle, AE_POWERLINE_FLICKER_PARAM *StrPLParam)
{
    memcpy(StrPLParam, &handle->strUserParam.strPLParam, sizeof(AE_POWERLINE_FLICKER_PARAM));

    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] Enable = %s, Ratio = %5lu\n", __FUNCTION__, (StrPLParam->bEnable == MS_TRUE) ? "TRUE" : "FALSE", (unsigned long)StrPLParam->u2Ratio);

    return 0;
}

MS_S32 pAE_GetPowerLineInfo(cam_ae_handle_t *handle, AE_POWERLINE_FLICKER_INFO *StrPLInfo)
{
    memcpy(StrPLInfo, &handle->strPowerLine.strInfo, sizeof(AE_POWERLINE_FLICKER_INFO));

    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] Dir = %d, Effective = %hhu, PreShutter = %5u\n", __FUNCTION__, StrPLInfo->s2Direction, StrPLInfo->u2IsEffective, StrPLInfo->u4PreShutter);

    return 0;
}

MS_S32 pAE_GetVersionInfo(cam_ae_handle_t *handle, AE_VERSION_INFO_TYPE_t *strAeVerInfo)
{
    memcpy(strAeVerInfo, &handle->strAeVerInfo, sizeof(AE_VERSION_INFO_TYPE_t));

    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] Release Date = %lu, ReportID = %lu, Major = %hhu, Minor = %hhu, TestVer = %hhu\r\n", __FUNCTION__, (unsigned long)strAeVerInfo->u4ReleaseDate, (unsigned long)strAeVerInfo->u4ReportID, strAeVerInfo->uMajor, strAeVerInfo->uMinor, strAeVerInfo->uTestVer);

    return 0;
}

MS_S32 pAE_SetDayNightDetectionParam(cam_ae_handle_t *handle, AE_DAYNIGHT_DETECTION_PARAM *StrDNDetectParam)
{
    handle->strUserParam.strDNDetectionParam.bEnable = StrDNDetectParam->bEnable;
    handle->strUserParam.strDNDetectionParam.s4D2N_BvThd = StrDNDetectParam->s4D2N_BvThd;
    handle->strUserParam.strDNDetectionParam.u4N2D_VsbLtScoreThd = StrDNDetectParam->u4N2D_VsbLtScoreThd;

    handle->strUserParam.bIsChanged = MS_TRUE;
    handle->bForceReCal = MS_TRUE;

    return 0;
}

MS_S32 pAE_GetDayNightDetectionParam(cam_ae_handle_t *handle, AE_DAYNIGHT_DETECTION_PARAM *StrDNDetectParam)
{
    StrDNDetectParam->bEnable = handle->strUserParam.strDNDetectionParam.bEnable;
    StrDNDetectParam->s4D2N_BvThd = handle->strUserParam.strDNDetectionParam.s4D2N_BvThd;
    StrDNDetectParam->u4N2D_VsbLtScoreThd = handle->strUserParam.strDNDetectionParam.u4N2D_VsbLtScoreThd;

    return 0;
}

MS_S32 AE_FlickerFrequencyDetect(cam_ae_handle_t *handle)
{
    return 0;
}

MS_S32 AE_FlickerFrequencyDetect_RunTimeMode(cam_ae_handle_t *handle)
{
    MS_U16 x = 0, y = 0, p = 0, k = 0;
    MS_U8 PartNum = 32;
    MS_S32 abs_diff;
    MS_U32 avg[32];

    memset(avg, 0, sizeof(avg));

    if (handle->bStable != MS_TRUE)
    {
        handle->strFlickerEx.bWaitingEffective = MS_FALSE;
        handle->strFlickerEx.bScoreEffective = MS_FALSE;
        handle->strFlickerEx.u4FlickerCnt = 0;
        return 0;
    }

    if (handle->AeInputParameter->CurFPS != handle->strFlickerEx.uPreFps)
    {
        for (p = 1; p <= 30; p++)
        {
            handle->strFlickerEx.uPeriod = p;
            if (handle->eFlicker == BANDING_60HZ)
            {
                if (((handle->strFlickerEx.uPeriod * 100) % CAM_OS_MAX(handle->AeInputParameter->CurFPS, 1)) == 0)
                    break;
            }
            else
            {
                if (((handle->strFlickerEx.uPeriod * 120) % CAM_OS_MAX(handle->AeInputParameter->CurFPS, 1)) == 0)
                    break;
            }
        }

        handle->strFlickerEx.bWaitingEffective = MS_FALSE;
        handle->strFlickerEx.bScoreEffective = MS_FALSE;
        handle->strFlickerEx.u4FlickerCnt = 0;
        handle->strFlickerEx.uPreFps = handle->AeInputParameter->CurFPS;
    }

    if (handle->strFlickerEx.uPeriod == 1)
    {
        handle->strFlickerEx.bScoreEffective = MS_FALSE;
        return 0;
    }

    for (y = 0; y < handle->AeInputParameter->AvgBlkY; y++)
    {
        for (x = 0; x < handle->AeInputParameter->AvgBlkX; x++)
        {
            if ((x & 3) == 0)
            {
                k = x >> 2;
                handle->strAEStat.u4FlickerExACCCur[k][y] = 0;
            }

            handle->strAEStat.u4FlickerExACCCur[k][y] += handle->AeInputParameter->avgs[handle->AeInputParameter->AvgBlkX * y + x].y;
        }

        for (k = 0; k < PartNum; k++)
        {
            abs_diff = handle->strAEStat.u4FlickerExACCCur[k][y] - handle->strAEStat.u4FlickerExACCRef[k][y];
            abs_diff = (abs_diff < 0) ? -abs_diff : abs_diff;
            avg[k] += CAM_OS_MAX(abs_diff, 2) - 2;
        }
    }

    if (handle->strFlickerEx.bWaitingEffective == MS_FALSE)
    {
        handle->strFlickerEx.u4FlickerCnt++;
        if (handle->strFlickerEx.u4FlickerCnt > 2)
        {
            handle->strFlickerEx.bWaitingEffective = MS_TRUE;
            handle->strFlickerEx.bScoreEffective = MS_FALSE;
            handle->strFlickerEx.u4FlickerCnt = 0;
            handle->strFlickerEx.uCycleCnt = 0;
            handle->strFlickerEx.u2DetectedCnt = 0;
            handle->strFlickerEx.u4ValidTimes = 0;
        }
    }
    else
    {
        if (handle->strFlickerEx.u4FlickerCnt == 0)
        {
            for (k = 0; k < PartNum; k++)
            {
                memcpy(handle->strAEStat.u4FlickerExACCRef[k], handle->strAEStat.u4FlickerExACCCur[k], handle->AeInputParameter->AvgBlkY * sizeof(MS_U32));
                handle->strFlickerEx.u4CycleDiffMax[k] = 0;
                handle->strFlickerEx.u4CycleDiffMin[k] = 0x10000;
            }
            handle->strFlickerEx.u4FlickerCnt++;
        }
        else if ((handle->strFlickerEx.u4FlickerCnt % handle->strFlickerEx.uPeriod) == 0)
        {
            handle->strFlickerEx.uCycleCnt++;
            if (handle->strFlickerEx.bShowMessage)
                CamOsPrintf("[%u] ", handle->strFlickerEx.u4FlickerCnt);
            for (k = 0; k < PartNum; k++)
            {
                if ((avg[k] < handle->strFlickerEx.u4CycleDiffMin[k]) &&
                    ((handle->strFlickerEx.u4CycleDiffMax[k] - avg[k]) > handle->strFlickerEx.strParam.uAmpSensitivity))
                    handle->strFlickerEx.u2DetectedCnt++;

                if (handle->strFlickerEx.bShowMessage)
                    CamOsPrintf("%04u,", avg[k]);
            }

            if (handle->strFlickerEx.uCycleCnt == handle->strFlickerEx.strParam.uRefreshCycles)
            {
                if (handle->strFlickerEx.bShowMessage)
                    CamOsPrintf("\n====== DetectedCnt:%hu =======", handle->strFlickerEx.u2DetectedCnt);
                handle->strFlickerEx.bScoreEffective = MS_TRUE;
                handle->strFlickerEx.u2Score = 100 - (handle->strFlickerEx.u2DetectedCnt * 100 / PartNum) / handle->strFlickerEx.uCycleCnt;

                if (handle->strFlickerEx.strParam.enOpType == OP_TYP_AUTO)
                {
                    if (handle->strFlickerEx.u2Score <= handle->strFlickerEx.strParam.uScoreThd)
                    {
                        handle->strFlickerEx.u4ValidTimes++;

                        if (handle->strFlickerEx.u4ValidTimes >= handle->strFlickerEx.strParam.uValidTimesThd)
                        {
                            handle->eFlicker = (handle->strFlickerEx.strParam.eFlickerType == AE_FLICKER_DETECT_50HZ) ? BANDING_60HZ : BANDING_50HZ;
                            handle->strFlickerEx.strParam.eFlickerType = (handle->strFlickerEx.strParam.eFlickerType == AE_FLICKER_DETECT_50HZ) ? AE_FLICKER_DETECT_60HZ : AE_FLICKER_DETECT_50HZ;
                            handle->strFlickerEx.bWaitingEffective = MS_FALSE;
                            handle->strFlickerEx.bScoreEffective = MS_FALSE;
                            handle->strFlickerEx.u2Score = 100;
                            handle->strFlickerEx.u4ValidTimes = 0;
                            handle->strFlickerEx.uPreFps = 0;
                            handle->bForceReCal = MS_TRUE;
                            handle->strUserParam.strFlickerEx.eFlickerType = handle->strFlickerEx.strParam.eFlickerType;
                        }
                    }
                    else
                    {
                        handle->strFlickerEx.u4ValidTimes = 0;
                    }
                }

                handle->strFlickerEx.u2DetectedCnt = 0;
                handle->strFlickerEx.uCycleCnt = 0;
            }
            handle->strFlickerEx.u4FlickerCnt = 0;
        }
        else
        {
            if (handle->strFlickerEx.bShowMessage)
                CamOsPrintf("[%u] ", handle->strFlickerEx.u4FlickerCnt);

            if ((handle->strFlickerEx.uPeriod <= 2) || (handle->strFlickerEx.u4FlickerCnt != 1))
            {
                for (k = 0; k < PartNum; k++)
                {
                    if (handle->strFlickerEx.bShowMessage)
                        CamOsPrintf("%04u,", avg[k]);
                    if (handle->strFlickerEx.u4CycleDiffMax[k] < avg[k])
                        handle->strFlickerEx.u4CycleDiffMax[k] = avg[k];
                    if (handle->strFlickerEx.u4CycleDiffMin[k] > avg[k])
                        handle->strFlickerEx.u4CycleDiffMin[k] = avg[k];
                }
            }
            handle->strFlickerEx.u4FlickerCnt++;
        }
    }

    if (handle->strFlickerEx.bShowMessage)
        CamOsPrintf("\n");

    return 0;
}

void AE_InitFuncPtr(cam_ae_handle_t *handle)
{
    handle->pAE_GetCurShortExpo = pAE_GetCurShortExpo;
    handle->pAE_GetCurVeryShortExpo = pAE_GetCurVeryShortExpo;
    handle->pAE_CalLumY = pAE_CalLumY;
    handle->pAE_GetBV = pAE_GetBV;
    handle->pAE_GetLV = pAE_GetLV;
    handle->pAE_ProcessAE = pAE_ProcessAE;
    handle->pAE_StrategyEX_GetGMBlendRatio = pAE_StrategyEX_GetGMBlendRatio;
    handle->pAE_GetSceneTarget = pAE_GetSceneTarget;
    handle->pAE_GetSceneDynamicRange = pAE_GetSceneDynamicRange;
    handle->pAE_GetToneBalanceTarget = pAE_GetToneBalanceTarget;
    handle->pAE_StrategyEX_GetSceneTarget = pAE_StrategyEX_GetSceneTarget;
    handle->pAE_StrategyEX_GetSceneDR = pAE_StrategyEX_GetSceneDR;
    handle->pAE_StrategyEX_GetToneY = pAE_StrategyEX_GetToneY;
    handle->pAE_StrategyEX_GetCntPcntx10 = pAE_StrategyEX_GetCntPcntx10;
    handle->pAE_GetStrategyBTDT = pAE_GetStrategyBTDT;
    handle->pAE_CalHistogram = pAE_CalHistogram;
    handle->pAE_CalSortYByPcent = pAE_CalSortYByPcent;
    handle->pAE_CalPvExpo = pAE_CalPvExpo;
    handle->pAE_CalPvExpoShort = pAE_CalPvExpoShort;
    handle->pAE_CalPvExpoVeryShort = pAE_CalPvExpoVeryShort;
    handle->pAE_CalSmoothExpo = pAE_CalSmoothExpo;
    handle->pAE_CalIntpApex = pAE_CalIntpApex;
    handle->pAE_CalIntpApexShort = pAE_CalIntpApexShort;
    handle->pAE_CalIntpApexVeryShort = pAE_CalIntpApexVeryShort;
    handle->pAE_CalApexTblIdx = pAE_CalApexTblIdx;
    handle->pAE_CalApexTblIdxShort = pAE_CalApexTblIdxShort;
    handle->pAE_CalApexTblIdxVeryShort = pAE_CalApexTblIdxVeryShort;
    handle->pAE_CalApexAuto2 = pAE_CalApexAuto2;
    handle->pAE_CalApexAV2 = pAE_CalApexAV2;
    handle->pAE_CalApexSV2 = pAE_CalApexSV2;
    handle->pAE_CalApexTV = pAE_CalApexTV;
    handle->pAE_DoDeBanding = pAE_DoDeBanding;
    handle->pAE_FurtherLimitOnAperture = pAE_FurtherLimitOnAperture;
    handle->pAE_FindClosestAV = pAE_FindClosestAV;
    handle->pAE_LimitMinMax = pAE_LimitMinMax;
    handle->pAE_SetExposure = pAE_SetExposure;
    handle->pAE_GetExpTblMaxIdx = pAE_GetExpTblMaxIdx;
    handle->pAE_GetExpTblMaxIdxShort = pAE_GetExpTblMaxIdxShort;
    handle->pAE_GetExpTblMaxIdxVeryShort = pAE_GetExpTblMaxIdxVeryShort;
    handle->pAE_isConverged = pAE_isConverged;
    handle->pAE_isReachBoundary = pAE_isReachBoundary;
    handle->pAE_isStable = pAE_isStable;
    handle->pAE_CheckLinearity = pAE_CheckLinearity;
    handle->pAE_CheckTimeBuffer = pAE_CheckTimeBuffer;
    handle->pAE_SetNthWin = pAE_SetNthWin;
    handle->pAE_SetEVComp = pAE_SetEVComp;
    handle->pAE_GetEVComp = pAE_GetEVComp;
    handle->pAE_SetExpMode = pAE_SetExpMode;
    handle->pAE_GetExpMode = pAE_GetExpMode;
    handle->pAE_SetManualExpo = pAE_SetManualExpo;
    handle->pAE_GetManualExpo = pAE_GetManualExpo;
    handle->pAE_SetManualExpoShort = pAE_SetManualExpoShort;
    handle->pAE_GetManualExpoShort = pAE_GetManualExpoShort;
    handle->pAE_SetManualExpoVeryShort = pAE_SetManualExpoVeryShort;
    handle->pAE_GetManualExpoVeryShort = pAE_GetManualExpoVeryShort;
    handle->pAE_Pause = pAE_Pause;
    handle->pAE_Resume = pAE_Resume;
    handle->pAE_GetSMState = pAE_GetSMState;
    handle->pAE_SetFastMode = pAE_SetFastMode;
    handle->pAE_GetFastMode = pAE_GetFastMode;
    handle->pAE_SetTarget = pAE_SetTarget;
    handle->pAE_GetTarget = pAE_GetTarget;
    handle->pAE_SetConvergeThd = pAE_SetConvergeThd;
    handle->pAE_GetConvergeThd = pAE_GetConvergeThd;
    handle->pAE_SetConvergeSpeed = pAE_SetConvergeSpeed;
    handle->pAE_GetConvergeSpeed = pAE_GetConvergeSpeed;
    handle->pAE_SetConvergeSpeedEX = pAE_SetConvergeSpeedEX;
    handle->pAE_GetConvergeSpeedEX = pAE_GetConvergeSpeedEX;
    handle->pAE_SetMinMaxShutterUS = pAE_SetMinMaxShutterUS;
    handle->pAE_GetMinMaxShutterUS = pAE_GetMinMaxShutterUS;
    handle->pAE_SetMinMaxAperture = pAE_SetMinMaxAperture;
    handle->pAE_GetMinMaxAperture = pAE_GetMinMaxAperture;
    handle->pAE_SetMaxGains = pAE_SetMaxGains;
    handle->pAE_GetMaxGains = pAE_GetMaxGains;
    handle->pAE_SetMinGains = pAE_SetMinGains;
    handle->pAE_GetMinGains = pAE_GetMinGains;
    handle->pAE_SetPlainExpTbl = pAE_SetPlainExpTbl;
    handle->pAE_SetPlainShortExpTbl = pAE_SetPlainShortExpTbl;
    handle->pAE_SetPlainVeryShortExpTbl = pAE_SetPlainVeryShortExpTbl;
    handle->pAE_GetPlainExpTbl = pAE_GetPlainExpTbl;
    handle->pAE_GetPlainShortExpTbl = pAE_GetPlainShortExpTbl;
    handle->pAE_GetPlainVeryShortExpTbl = pAE_GetPlainVeryShortExpTbl;
    handle->pAE_SetAEWinWgtType = pAE_SetAEWinWgtType;
    handle->pAE_GetAEWinWgtType = pAE_GetAEWinWgtType;
    handle->pAE_SetAEWinWgtTbl = pAE_SetAEWinWgtTbl;
    handle->pAE_GetAEWinWgtTbl = pAE_GetAEWinWgtTbl;
    handle->pAE_SetFlicker = pAE_SetFlicker;
    handle->pAE_GetFlicker = pAE_GetFlicker;
    handle->pAE_SetFlickerMode = pAE_SetFlickerMode;
    handle->pAE_GetFlickerMode = pAE_GetFlickerMode;
    handle->pAE_SetFlickerModeEX = pAE_SetFlickerModeEX;
    handle->pAE_GetFlickerModeEX = pAE_GetFlickerModeEX;
    handle->pAE_SetAEStrategy = pAE_SetAEStrategy;
    handle->pAE_GetAEStrategy = pAE_GetAEStrategy;
    handle->pAE_SetAEStrategyEX = pAE_SetAEStrategyEX;
    handle->pAE_GetAEStrategyEX = pAE_GetAEStrategyEX;
    handle->pAE_SetAEStrategyEX_ADV = pAE_SetAEStrategyEX_ADV;
    handle->pAE_GetAEStrategyEX_ADV = pAE_GetAEStrategyEX_ADV;
    handle->pAE_SetRGBIRAE = pAE_SetRGBIRAE;
    handle->pAE_GetRGBIRAE = pAE_GetRGBIRAE;
    handle->pAE_SetAeHdrRatio = pAE_SetAeHdrRatio;
    handle->pAE_GetAeHdrRatio = pAE_GetAeHdrRatio;
    handle->pAE_SetStabilizerParam = pAE_SetStabilizerParam;
    handle->pAE_GetStabilizerParam = pAE_GetStabilizerParam;
    handle->pAE_SetStabilizerExParam = pAE_SetStabilizerExParam;
    handle->pAE_GetStabilizerExParam = pAE_GetStabilizerExParam;
    handle->pAE_SetDayNightDetectionParam = pAE_SetDayNightDetectionParam;
    handle->pAE_GetDayNightDetectionParam = pAE_GetDayNightDetectionParam;
    handle->pAE_SetPowerLineParam = pAE_SetPowerLineParam;
    handle->pAE_GetPowerLineParam = pAE_GetPowerLineParam;
    handle->pAE_SetLumaWgtParam = pAE_SetLumaWgtParam;
    handle->pAE_GetLumaWgtParam = pAE_GetLumaWgtParam;
    handle->pAE_SetLumaWgtWinParam = pAE_SetLumaWgtWinParam;
    handle->pAE_GetLumaWgtWinParam = pAE_GetLumaWgtWinParam;
    handle->pAE_SetHDRMLDynamicRatioParam = pAE_SetHDRMLDynamicRatioParam;
    handle->pAE_GetHDRMLDynamicRatioParam = pAE_GetHDRMLDynamicRatioParam;
    handle->pAE_SetHDRSMDynamicRatioParam = pAE_SetHDRSMDynamicRatioParam;
    handle->pAE_GetHDRSMDynamicRatioParam = pAE_GetHDRSMDynamicRatioParam;
    handle->pAE_SetExpoTableModeParam = pAE_SetExpoTableModeParam;
    handle->pAE_GetExpoTableModeParam = pAE_GetExpoTableModeParam;
    handle->pAE_GetHDRDynamicRatioInfo = pAE_GetHDRDynamicRatioInfo;
    handle->pAE_GetPowerLineInfo = pAE_GetPowerLineInfo;
    handle->pAE_GetLumY = pAE_GetLumY;
    handle->pAE_GetAvgY = pAE_GetAvgY;
    handle->pAE_GetHist = pAE_GetHist;
    handle->pAE_GetShortHist = pAE_GetShortHist;
    handle->pAE_GetVeryShortHist = pAE_GetVeryShortHist;
    handle->pAE_GetCurBV = pAE_GetCurBV;
    handle->pAE_GetCurLV = pAE_GetCurLV;
    handle->pAE_GetCurExpo = pAE_GetCurExpo;
    handle->pAE_GetVersionInfo = pAE_GetVersionInfo;
}

void AE_InitParameters(cam_ae_handle_t *handle)
{
    MS_U16 i;
    AE_EV_CONVERSION *pStrExpoConv = CamOsMemCalloc(1, sizeof(AE_EV_CONVERSION));
    AE_EV_CONVERSION *pStrExpoConvShort = CamOsMemCalloc(1, sizeof(AE_EV_CONVERSION));

    if ((pStrExpoConv == NULL) || (pStrExpoConvShort == NULL))
    {
        CamOsPrintf("[%s] alloc buffer fail!! \n", __FUNCTION__);
        if (pStrExpoConv != NULL)
            CamOsMemRelease(pStrExpoConv);
        if (pStrExpoConvShort != NULL)
            CamOsMemRelease(pStrExpoConvShort);
        return;
    }

    handle->strAeVerInfo.u4ReleaseDate = 20240911;
    handle->strAeVerInfo.uMajor = 1;
    handle->strAeVerInfo.uMinor = 26;
    handle->strAeVerInfo.uTestVer = 0;
    handle->strAeVerInfo.uReserve = 0;
    handle->strAeVerInfo.u4ReportID = 0;

    handle->state = AE_SM_CAL;
    handle->eExpMode = AE_MODE_A;
    handle->eOpMode = AE_OP_NORMAL;
    handle->SyncFrameCnt = 0;
    handle->OneShotFrameCnt = 0;
    handle->bForceReCal = MS_FALSE;
    handle->bAECalDone = MS_FALSE;
    handle->u2DbgLevel = 0;

    handle->strTargetLut.u2NumOfPoints = 5;
    handle->strTargetLut.i4Y[0] = 400;
    handle->strTargetLut.i4Y[1] = 400;
    handle->strTargetLut.i4Y[2] = 400;
    handle->strTargetLut.i4Y[3] = 400;
    handle->strTargetLut.i4Y[4] = 400;
    handle->strTargetLut.i4Y[5] = 0;
    handle->strTargetLut.i4Y[6] = 0;
    handle->strTargetLut.i4Y[7] = 0;
    handle->strTargetLut.i4Y[8] = 0;
    handle->strTargetLut.i4Y[9] = 0;
    handle->strTargetLut.i4Y[10] = 0;
    handle->strTargetLut.i4Y[11] = 0;
    handle->strTargetLut.i4Y[12] = 0;
    handle->strTargetLut.i4Y[13] = 0;
    handle->strTargetLut.i4Y[14] = 0;
    handle->strTargetLut.i4Y[15] = 0;
    handle->strTargetLut.i4X[0] = -98702;
    handle->strTargetLut.i4X[1] = -85810;
    handle->strTargetLut.i4X[2] = -58278;
    handle->strTargetLut.i4X[3] = -20248;
    handle->strTargetLut.i4X[4] = 8333;
    handle->strTargetLut.i4X[5] = 0;
    handle->strTargetLut.i4X[6] = 0;
    handle->strTargetLut.i4X[7] = 0;
    handle->strTargetLut.i4X[8] = 0;
    handle->strTargetLut.i4X[9] = 0;
    handle->strTargetLut.i4X[10] = 0;
    handle->strTargetLut.i4X[11] = 0;
    handle->strTargetLut.i4X[12] = 0;
    handle->strTargetLut.i4X[13] = 0;
    handle->strTargetLut.i4X[14] = 0;
    handle->strTargetLut.i4X[15] = 0;
    handle->u4Targetx10 = 470;
    handle->u4SceneTargetx10 = 470;
    handle->u4UpperTargetx10 = 470;
    handle->u4LowerTargetx10 = 470;

    handle->strEvLut.u2NumOfPoints = 13;
    handle->strEvLut.i4Y[0] = 1;
    handle->strEvLut.i4Y[1] = 3;
    handle->strEvLut.i4Y[2] = 6;
    handle->strEvLut.i4Y[3] = 12;
    handle->strEvLut.i4Y[4] = 25;
    handle->strEvLut.i4Y[5] = 50;
    handle->strEvLut.i4Y[6] = 100;
    handle->strEvLut.i4Y[7] = 135;
    handle->strEvLut.i4Y[8] = 160;
    handle->strEvLut.i4Y[9] = 200;
    handle->strEvLut.i4Y[10] = 232;
    handle->strEvLut.i4Y[11] = 265;
    handle->strEvLut.i4Y[12] = 300;
    handle->strEvLut.i4Y[13] = 0;
    handle->strEvLut.i4Y[14] = 0;
    handle->strEvLut.i4Y[15] = 0;
    handle->strEvLut.i4X[0] = -0x18000;
    handle->strEvLut.i4X[1] = -0x14000;
    handle->strEvLut.i4X[2] = -0x10000;
    handle->strEvLut.i4X[3] = -0xC000;
    handle->strEvLut.i4X[4] = -0x8000;
    handle->strEvLut.i4X[5] = -0x4000;
    handle->strEvLut.i4X[6] = 0;
    handle->strEvLut.i4X[7] = 0x4000;
    handle->strEvLut.i4X[8] = 0x8000;
    handle->strEvLut.i4X[9] = 0xC000;
    handle->strEvLut.i4X[10] = 0x10000;
    handle->strEvLut.i4X[11] = 0x14000;
    handle->strEvLut.i4X[12] = 0x18000;
    handle->strEvLut.i4X[13] = 0;
    handle->strEvLut.i4X[14] = 0;
    handle->strEvLut.i4X[15] = 0;
    handle->u4EVTargetx10 = 470;
    handle->u4EVCompGrad = 3;
    handle->i4EVComp = 0;
    handle->i4EVCompValue = 100;

    handle->strConvRatioLut.u2NumOfPoints = 4;
    handle->strConvRatioLut.i4Y[0] = 200;
    handle->strConvRatioLut.i4Y[1] = 120;
    handle->strConvRatioLut.i4Y[2] = 120;
    handle->strConvRatioLut.i4Y[3] = 200;
    handle->strConvRatioLut.i4Y[4] = 0;
    handle->strConvRatioLut.i4Y[5] = 0;
    handle->strConvRatioLut.i4Y[6] = 0;
    handle->strConvRatioLut.i4Y[7] = 0;
    handle->strConvRatioLut.i4Y[8] = 0;
    handle->strConvRatioLut.i4Y[9] = 0;
    handle->strConvRatioLut.i4Y[10] = 0;
    handle->strConvRatioLut.i4Y[11] = 0;
    handle->strConvRatioLut.i4Y[12] = 0;
    handle->strConvRatioLut.i4Y[13] = 0;
    handle->strConvRatioLut.i4Y[14] = 0;
    handle->strConvRatioLut.i4Y[15] = 0;
    handle->strConvRatioLut.i4X[0] = 100;
    handle->strConvRatioLut.i4X[1] = 470;
    handle->strConvRatioLut.i4X[2] = 470;
    handle->strConvRatioLut.i4X[3] = 2000;
    handle->strConvRatioLut.i4X[4] = 0;
    handle->strConvRatioLut.i4X[5] = 0;
    handle->strConvRatioLut.i4X[6] = 0;
    handle->strConvRatioLut.i4X[7] = 0;
    handle->strConvRatioLut.i4X[8] = 0;
    handle->strConvRatioLut.i4X[9] = 0;
    handle->strConvRatioLut.i4X[10] = 0;
    handle->strConvRatioLut.i4X[11] = 0;
    handle->strConvRatioLut.i4X[12] = 0;
    handle->strConvRatioLut.i4X[13] = 0;
    handle->strConvRatioLut.i4X[14] = 0;
    handle->strConvRatioLut.i4X[15] = 0;

    handle->u2ConvIntoStableThd = 10;
    handle->u2ConvOutStableThd = 20;
    handle->u2CnvgRatio = 80;

    handle->eFlicker = BANDING_60HZ;
    handle->eFlickerMode = AE_FLICKER_MANUAL;
    handle->bAutoFlickerFrequencyDetection = MS_FALSE;

    handle->strFlickerEx.strParam.bEnable = MS_FALSE;
    handle->strFlickerEx.strParam.enOpType = OP_TYP_MANUAL;
    handle->strFlickerEx.strParam.uAmpSensitivity = 30;
    handle->strFlickerEx.strParam.uScoreThd = 50;
    handle->strFlickerEx.strParam.uRefreshCycles = 3;
    handle->strFlickerEx.strParam.uValidTimesThd = 2;
    handle->strFlickerEx.strParam.eFlickerType = AE_FLICKER_DETECT_60HZ;

    handle->strFlickerEx.bWaitingEffective = MS_FALSE;
    handle->strFlickerEx.bScoreEffective = MS_FALSE;
    handle->strFlickerEx.bShowMessage = MS_FALSE;
    handle->strFlickerEx.u2Score = 50;
    handle->strFlickerEx.u4FlickerCnt = 0;
    handle->strFlickerEx.u4SamplingAvg = 0;
    handle->strFlickerEx.u4ValidTimes = 0;
    handle->strFlickerEx.uPeriod = 5;
    handle->strFlickerEx.uCycleCnt = 0;
    handle->strFlickerEx.u2DetectedCnt = 0;
    handle->strFlickerEx.uPreFps = 0;

    pStrExpoConv->strPlainExpo.u2FNumx10 = 16;
    pStrExpoConv->strPlainExpo.u4ExpoUSec = 8333;
    pStrExpoConv->strPlainExpo.u4StdISO = 100;
    pStrExpoConv->strPlainExpo.u4LVx10 = 100;
    AE_Plain2Apex(pStrExpoConv);
    handle->strApexCurExpo = pStrExpoConv->strApexExpo;
    handle->strApexPreExpo = handle->strApexCurExpo;
    pStrExpoConvShort->strPlainExpo.u2FNumx10 = 16;
    pStrExpoConvShort->strPlainExpo.u4ExpoUSec = 833;
    pStrExpoConvShort->strPlainExpo.u4StdISO = 100;
    pStrExpoConvShort->strPlainExpo.u4LVx10 = 100;
    AE_Plain2Apex(pStrExpoConvShort);

    handle->strPlainLongExpo.u4HWSensorMinUS = 1;
    handle->strPlainLongExpo.u4HWSensorMaxUS = 1000000000;
    handle->strPlainLongExpo.u4HWSensorMinGain = 1024;
    handle->strPlainLongExpo.u4HWSensorMaxGain = 1024 * 5000;
    handle->strPlainLongExpo.u4HWISPMaxGain = 0x3FFFF;
    handle->strPlainLongExpo.u4ShutterStepGain = 1024;
    handle->strPlainLongExpo.u4ISPGain = 1024;
    handle->strPlainLongExpo.u4SensorGain = 1024;
    handle->strPlainLongExpo.u4PrevSensorGain = 1024;
    handle->strPlainLongExpo.u4SensorUSec = 33333;
    handle->strPlainLongExpo.u4PrevSensorUSec = 33333;
    handle->strPlainLongExpo.u2Fnx10 = 16;
    handle->strPlainLongExpo.u4MinISPGain = 1024;
    handle->strPlainLongExpo.u4MaxISPGain = 0x3FFF;
    handle->strPlainLongExpo.u4MinSensorGain = 1024;
    handle->strPlainLongExpo.u4MaxSensorGain = 1024 * 1024;
    handle->strPlainLongExpo.u4MinShutter = 1;
    handle->strPlainLongExpo.u4MaxShutter = 250000;
    handle->strPlainLongExpo.u2HWMinAperture = 10;
    handle->strPlainLongExpo.u2HWMaxAperture = 220;
    handle->strPlainLongExpo.bLimited = MS_FALSE;

    handle->strPlainShortExpo.u4HWSensorMinUS = 1;
    handle->strPlainShortExpo.u4HWSensorMaxUS = 1000000000;
    handle->strPlainShortExpo.u4HWSensorMinGain = 1024;
    handle->strPlainShortExpo.u4HWSensorMaxGain = 1024 * 5000;
    handle->strPlainShortExpo.u4HWISPMaxGain = 0x3FFFF;
    handle->strPlainShortExpo.u4ShutterStepGain = 1024;
    handle->strPlainShortExpo.u4ISPGain = 1024;
    handle->strPlainShortExpo.u4SensorGain = 1024;
    handle->strPlainShortExpo.u4PrevSensorGain = 1024;
    handle->strPlainShortExpo.u4SensorUSec = 33333;
    handle->strPlainShortExpo.u4PrevSensorUSec = 33333;
    handle->strPlainShortExpo.u2Fnx10 = 16;
    handle->strPlainShortExpo.u4MinISPGain = 1024;
    handle->strPlainShortExpo.u4MaxISPGain = 0x3FFF;
    handle->strPlainShortExpo.u4MinSensorGain = 1024;
    handle->strPlainShortExpo.u4MaxSensorGain = 1024 * 1024;
    handle->strPlainShortExpo.u4MinShutter = 1;
    handle->strPlainShortExpo.u4MaxShutter = 250000;
    handle->strPlainShortExpo.u2HWMinAperture = 10;
    handle->strPlainShortExpo.u2HWMaxAperture = 220;
    handle->strPlainShortExpo.bLimited = MS_FALSE;

    handle->bStable = MS_FALSE;
    handle->bConverged = MS_FALSE;
    handle->bReachBoundary = MS_FALSE;
    handle->bFDAEStable = 0;
    handle->uCurYSyncIdx = 0;
    handle->uBVStableCnt = 0;
    handle->u4StableCnt = 0;
    handle->i4CurBV = 0x14000;
    handle->u4CurLVx10 = 100;
    memset(handle->u4CurYx10, 0, sizeof(handle->u4CurYx10));
    for (i = 0; i < 2; i++) handle->u4AvgYx10[i] = 0;
    handle->u4PredYx10 = handle->u4Targetx10;

    handle->strAeHdrLut.u2NumOfPoints = 5;
    handle->uRGBHistMaxY = 0;
    handle->uRGBHistShortMaxY = 0;
    handle->uIRHistMaxY = 0;

    memset(handle->uWghts, 0, sizeof(handle->uWghts));

    handle->i4SmoothDeltaEV = 0;
    handle->u4DeltaEnergyRatio = 1024;
    handle->u4InitShutter = 25000;
    handle->u4InitGain = 1024;
    handle->u4InitFNum = 16;
    handle->u4LinearityDeltaEV = 0;

    handle->strTargetWeightingByLinearityLut.u2NumOfPoints = 4;
    handle->strTargetWeightingByLinearityLut.i4Y[0] = 1024;
    handle->strTargetWeightingByLinearityLut.i4Y[1] = 1024;
    handle->strTargetWeightingByLinearityLut.i4Y[2] = 1024;
    handle->strTargetWeightingByLinearityLut.i4Y[3] = 1024;
    handle->strTargetWeightingByLinearityLut.i4X[0] = 0;
    handle->strTargetWeightingByLinearityLut.i4X[1] = 1024;
    handle->strTargetWeightingByLinearityLut.i4X[2] = 2048;
    handle->strTargetWeightingByLinearityLut.i4X[3] = 4096;

    handle->strStrategyEx.strParam.bEnable = 0;
    handle->strStrategyEx.strParam.eMode = 1;
    handle->strStrategyEx.strParam.ePriority = 2;
    handle->strStrategyEx.strParam.strSceneDR.strBTPcentByLUT.u2NumOfPoints = 2;
    handle->strStrategyEx.strParam.strSceneDR.strBTPcentByLUT.i4Y[0] = 10;
    handle->strStrategyEx.strParam.strSceneDR.strBTPcentByLUT.i4Y[1] = 20;
    handle->strStrategyEx.strParam.strSceneDR.strBTPcentByLUT.i4X[0] = 0;
    handle->strStrategyEx.strParam.strSceneDR.strBTPcentByLUT.i4X[1] = 65536;
    handle->strStrategyEx.strParam.strSceneDR.strDTPcentByLUT.u2NumOfPoints = 3;
    handle->strStrategyEx.strParam.strSceneDR.strDTPcentByLUT.i4Y[0] = 30;
    handle->strStrategyEx.strParam.strSceneDR.strDTPcentByLUT.i4Y[1] = 25;
    handle->strStrategyEx.strParam.strSceneDR.strDTPcentByLUT.i4Y[2] = 20;
    handle->strStrategyEx.strParam.strSceneDR.strDTPcentByLUT.i4X[0] = -81920;
    handle->strStrategyEx.strParam.strSceneDR.strDTPcentByLUT.i4X[1] = -16384;
    handle->strStrategyEx.strParam.strSceneDR.strDTPcentByLUT.i4X[2] = 65536;
    handle->strStrategyEx.strParam.strSceneDR.u4BTPcentx10 = 100;
    handle->strStrategyEx.strParam.strSceneDR.u4BTYx10 = 0;
    handle->strStrategyEx.strParam.strSceneDR.u4BTSortBlockYWeighting = 0;
    handle->strStrategyEx.strParam.strSceneDR.u4BTBlockYx10 = 0;
    handle->strStrategyEx.strParam.strSceneDR.u4DTPcentx10 = 250;
    handle->strStrategyEx.strParam.strSceneDR.u4DTYx10 = 0;
    handle->strStrategyEx.strParam.strSceneDR.u4DTSortBlockYWeighting = 0;
    handle->strStrategyEx.strParam.strSceneDR.u4DTBlockYx10 = 0;
    handle->strStrategyEx.strParam.strSceneDR.u4DR = 0;
    handle->strStrategyEx.strParam.strBTThdY.u2NumOfPoints = 16;
    handle->strStrategyEx.strParam.strBTThdY.i4Y[0] = 80;
    handle->strStrategyEx.strParam.strBTThdY.i4Y[1] = 80;
    handle->strStrategyEx.strParam.strBTThdY.i4Y[2] = 90;
    handle->strStrategyEx.strParam.strBTThdY.i4Y[3] = 90;
    handle->strStrategyEx.strParam.strBTThdY.i4Y[4] = 100;
    handle->strStrategyEx.strParam.strBTThdY.i4Y[5] = 100;
    handle->strStrategyEx.strParam.strBTThdY.i4Y[6] = 110;
    handle->strStrategyEx.strParam.strBTThdY.i4Y[7] = 110;
    handle->strStrategyEx.strParam.strBTThdY.i4Y[8] = 120;
    handle->strStrategyEx.strParam.strBTThdY.i4Y[9] = 130;
    handle->strStrategyEx.strParam.strBTThdY.i4Y[10] = 140;
    handle->strStrategyEx.strParam.strBTThdY.i4Y[11] = 150;
    handle->strStrategyEx.strParam.strBTThdY.i4Y[12] = 160;
    handle->strStrategyEx.strParam.strBTThdY.i4Y[13] = 160;
    handle->strStrategyEx.strParam.strBTThdY.i4Y[14] = 160;
    handle->strStrategyEx.strParam.strBTThdY.i4Y[15] = 160;
    handle->strStrategyEx.strParam.strBTThdY.i4X[0] = -81920;
    handle->strStrategyEx.strParam.strBTThdY.i4X[1] = -71768;
    handle->strStrategyEx.strParam.strBTThdY.i4X[2] = -55384;
    handle->strStrategyEx.strParam.strBTThdY.i4X[3] = -39000;
    handle->strStrategyEx.strParam.strBTThdY.i4X[4] = -22616;
    handle->strStrategyEx.strParam.strBTThdY.i4X[5] = -6232;
    handle->strStrategyEx.strParam.strBTThdY.i4X[6] = 10152;
    handle->strStrategyEx.strParam.strBTThdY.i4X[7] = 26536;
    handle->strStrategyEx.strParam.strBTThdY.i4X[8] = 42920;
    handle->strStrategyEx.strParam.strBTThdY.i4X[9] = 59304;
    handle->strStrategyEx.strParam.strBTThdY.i4X[10] = 75688;
    handle->strStrategyEx.strParam.strBTThdY.i4X[11] = 92072;
    handle->strStrategyEx.strParam.strBTThdY.i4X[12] = 108456;
    handle->strStrategyEx.strParam.strBTThdY.i4X[13] = 124840;
    handle->strStrategyEx.strParam.strBTThdY.i4X[14] = 141224;
    handle->strStrategyEx.strParam.strBTThdY.i4X[15] = 157608;
    handle->strStrategyEx.strParam.strBTPercentx10.u2NumOfPoints = 16;
    handle->strStrategyEx.strParam.strBTPercentx10.i4Y[0] = 45;
    handle->strStrategyEx.strParam.strBTPercentx10.i4Y[1] = 60;
    handle->strStrategyEx.strParam.strBTPercentx10.i4Y[2] = 75;
    handle->strStrategyEx.strParam.strBTPercentx10.i4Y[3] = 90;
    handle->strStrategyEx.strParam.strBTPercentx10.i4Y[4] = 105;
    handle->strStrategyEx.strParam.strBTPercentx10.i4Y[5] = 120;
    handle->strStrategyEx.strParam.strBTPercentx10.i4Y[6] = 135;
    handle->strStrategyEx.strParam.strBTPercentx10.i4Y[7] = 150;
    handle->strStrategyEx.strParam.strBTPercentx10.i4Y[8] = 150;
    handle->strStrategyEx.strParam.strBTPercentx10.i4Y[9] = 150;
    handle->strStrategyEx.strParam.strBTPercentx10.i4Y[10] = 150;
    handle->strStrategyEx.strParam.strBTPercentx10.i4Y[11] = 150;
    handle->strStrategyEx.strParam.strBTPercentx10.i4Y[12] = 150;
    handle->strStrategyEx.strParam.strBTPercentx10.i4Y[13] = 150;
    handle->strStrategyEx.strParam.strBTPercentx10.i4Y[14] = 150;
    handle->strStrategyEx.strParam.strBTPercentx10.i4Y[15] = 150;
    handle->strStrategyEx.strParam.strBTPercentx10.i4X[0] = -81920;
    handle->strStrategyEx.strParam.strBTPercentx10.i4X[1] = -71768;
    handle->strStrategyEx.strParam.strBTPercentx10.i4X[2] = -55384;
    handle->strStrategyEx.strParam.strBTPercentx10.i4X[3] = -39000;
    handle->strStrategyEx.strParam.strBTPercentx10.i4X[4] = -22616;
    handle->strStrategyEx.strParam.strBTPercentx10.i4X[5] = -6232;
    handle->strStrategyEx.strParam.strBTPercentx10.i4X[6] = 10152;
    handle->strStrategyEx.strParam.strBTPercentx10.i4X[7] = 26536;
    handle->strStrategyEx.strParam.strBTPercentx10.i4X[8] = 42920;
    handle->strStrategyEx.strParam.strBTPercentx10.i4X[9] = 59304;
    handle->strStrategyEx.strParam.strBTPercentx10.i4X[10] = 75688;
    handle->strStrategyEx.strParam.strBTPercentx10.i4X[11] = 92072;
    handle->strStrategyEx.strParam.strBTPercentx10.i4X[12] = 108456;
    handle->strStrategyEx.strParam.strBTPercentx10.i4X[13] = 124840;
    handle->strStrategyEx.strParam.strBTPercentx10.i4X[14] = 141224;
    handle->strStrategyEx.strParam.strBTPercentx10.i4X[15] = 157608;
    handle->strStrategyEx.strParam.strBTTargetx10.u2NumOfPoints = 16;
    handle->strStrategyEx.strParam.strBTTargetx10.i4Y[0] = 300;
    handle->strStrategyEx.strParam.strBTTargetx10.i4Y[1] = 310;
    handle->strStrategyEx.strParam.strBTTargetx10.i4Y[2] = 320;
    handle->strStrategyEx.strParam.strBTTargetx10.i4Y[3] = 330;
    handle->strStrategyEx.strParam.strBTTargetx10.i4Y[4] = 340;
    handle->strStrategyEx.strParam.strBTTargetx10.i4Y[5] = 340;
    handle->strStrategyEx.strParam.strBTTargetx10.i4Y[6] = 350;
    handle->strStrategyEx.strParam.strBTTargetx10.i4Y[7] = 350;
    handle->strStrategyEx.strParam.strBTTargetx10.i4Y[8] = 360;
    handle->strStrategyEx.strParam.strBTTargetx10.i4Y[9] = 360;
    handle->strStrategyEx.strParam.strBTTargetx10.i4Y[10] = 370;
    handle->strStrategyEx.strParam.strBTTargetx10.i4Y[11] = 380;
    handle->strStrategyEx.strParam.strBTTargetx10.i4Y[12] = 390;
    handle->strStrategyEx.strParam.strBTTargetx10.i4Y[13] = 400;
    handle->strStrategyEx.strParam.strBTTargetx10.i4Y[14] = 400;
    handle->strStrategyEx.strParam.strBTTargetx10.i4Y[15] = 400;
    handle->strStrategyEx.strParam.strBTTargetx10.i4X[0] = -81920;
    handle->strStrategyEx.strParam.strBTTargetx10.i4X[1] = -71768;
    handle->strStrategyEx.strParam.strBTTargetx10.i4X[2] = -55384;
    handle->strStrategyEx.strParam.strBTTargetx10.i4X[3] = -39000;
    handle->strStrategyEx.strParam.strBTTargetx10.i4X[4] = -22616;
    handle->strStrategyEx.strParam.strBTTargetx10.i4X[5] = -6232;
    handle->strStrategyEx.strParam.strBTTargetx10.i4X[6] = 10152;
    handle->strStrategyEx.strParam.strBTTargetx10.i4X[7] = 26536;
    handle->strStrategyEx.strParam.strBTTargetx10.i4X[8] = 42920;
    handle->strStrategyEx.strParam.strBTTargetx10.i4X[9] = 59304;
    handle->strStrategyEx.strParam.strBTTargetx10.i4X[10] = 75688;
    handle->strStrategyEx.strParam.strBTTargetx10.i4X[11] = 92072;
    handle->strStrategyEx.strParam.strBTTargetx10.i4X[12] = 108456;
    handle->strStrategyEx.strParam.strBTTargetx10.i4X[13] = 124840;
    handle->strStrategyEx.strParam.strBTTargetx10.i4X[14] = 141224;
    handle->strStrategyEx.strParam.strBTTargetx10.i4X[15] = 157608;
    handle->strStrategyEx.strParam.strLowerBound.u2NumOfPoints = 16;
    handle->strStrategyEx.strParam.strLowerBound.i4Y[0] = 250;
    handle->strStrategyEx.strParam.strLowerBound.i4Y[1] = 300;
    handle->strStrategyEx.strParam.strLowerBound.i4Y[2] = 350;
    handle->strStrategyEx.strParam.strLowerBound.i4Y[3] = 400;
    handle->strStrategyEx.strParam.strLowerBound.i4Y[4] = 450;
    handle->strStrategyEx.strParam.strLowerBound.i4Y[5] = 450;
    handle->strStrategyEx.strParam.strLowerBound.i4Y[6] = 450;
    handle->strStrategyEx.strParam.strLowerBound.i4Y[7] = 450;
    handle->strStrategyEx.strParam.strLowerBound.i4Y[8] = 450;
    handle->strStrategyEx.strParam.strLowerBound.i4Y[9] = 450;
    handle->strStrategyEx.strParam.strLowerBound.i4Y[10] = 450;
    handle->strStrategyEx.strParam.strLowerBound.i4Y[11] = 450;
    handle->strStrategyEx.strParam.strLowerBound.i4Y[12] = 450;
    handle->strStrategyEx.strParam.strLowerBound.i4Y[13] = 450;
    handle->strStrategyEx.strParam.strLowerBound.i4Y[14] = 450;
    handle->strStrategyEx.strParam.strLowerBound.i4Y[15] = 450;
    handle->strStrategyEx.strParam.strLowerBound.i4X[0] = -81920;
    handle->strStrategyEx.strParam.strLowerBound.i4X[1] = -71768;
    handle->strStrategyEx.strParam.strLowerBound.i4X[2] = -55384;
    handle->strStrategyEx.strParam.strLowerBound.i4X[3] = -39000;
    handle->strStrategyEx.strParam.strLowerBound.i4X[4] = -22616;
    handle->strStrategyEx.strParam.strLowerBound.i4X[5] = -6232;
    handle->strStrategyEx.strParam.strLowerBound.i4X[6] = 10152;
    handle->strStrategyEx.strParam.strLowerBound.i4X[7] = 26536;
    handle->strStrategyEx.strParam.strLowerBound.i4X[8] = 42920;
    handle->strStrategyEx.strParam.strLowerBound.i4X[9] = 59304;
    handle->strStrategyEx.strParam.strLowerBound.i4X[10] = 75688;
    handle->strStrategyEx.strParam.strLowerBound.i4X[11] = 92072;
    handle->strStrategyEx.strParam.strLowerBound.i4X[12] = 108456;
    handle->strStrategyEx.strParam.strLowerBound.i4X[13] = 124840;
    handle->strStrategyEx.strParam.strLowerBound.i4X[14] = 141224;
    handle->strStrategyEx.strParam.strLowerBound.i4X[15] = 157608;
    handle->strStrategyEx.strParam.strDTThdY.u2NumOfPoints = 16;
    handle->strStrategyEx.strParam.strDTThdY.i4Y[0] = 20;
    handle->strStrategyEx.strParam.strDTThdY.i4Y[1] = 20;
    handle->strStrategyEx.strParam.strDTThdY.i4Y[2] = 20;
    handle->strStrategyEx.strParam.strDTThdY.i4Y[3] = 20;
    handle->strStrategyEx.strParam.strDTThdY.i4Y[4] = 22;
    handle->strStrategyEx.strParam.strDTThdY.i4Y[5] = 24;
    handle->strStrategyEx.strParam.strDTThdY.i4Y[6] = 26;
    handle->strStrategyEx.strParam.strDTThdY.i4Y[7] = 27;
    handle->strStrategyEx.strParam.strDTThdY.i4Y[8] = 28;
    handle->strStrategyEx.strParam.strDTThdY.i4Y[9] = 29;
    handle->strStrategyEx.strParam.strDTThdY.i4Y[10] = 30;
    handle->strStrategyEx.strParam.strDTThdY.i4Y[11] = 30;
    handle->strStrategyEx.strParam.strDTThdY.i4Y[12] = 30;
    handle->strStrategyEx.strParam.strDTThdY.i4Y[13] = 30;
    handle->strStrategyEx.strParam.strDTThdY.i4Y[14] = 30;
    handle->strStrategyEx.strParam.strDTThdY.i4Y[15] = 30;
    handle->strStrategyEx.strParam.strDTThdY.i4X[0] = -81920;
    handle->strStrategyEx.strParam.strDTThdY.i4X[1] = -71768;
    handle->strStrategyEx.strParam.strDTThdY.i4X[2] = -55384;
    handle->strStrategyEx.strParam.strDTThdY.i4X[3] = -39000;
    handle->strStrategyEx.strParam.strDTThdY.i4X[4] = -22616;
    handle->strStrategyEx.strParam.strDTThdY.i4X[5] = -6232;
    handle->strStrategyEx.strParam.strDTThdY.i4X[6] = 10152;
    handle->strStrategyEx.strParam.strDTThdY.i4X[7] = 26536;
    handle->strStrategyEx.strParam.strDTThdY.i4X[8] = 42920;
    handle->strStrategyEx.strParam.strDTThdY.i4X[9] = 59304;
    handle->strStrategyEx.strParam.strDTThdY.i4X[10] = 75688;
    handle->strStrategyEx.strParam.strDTThdY.i4X[11] = 92072;
    handle->strStrategyEx.strParam.strDTThdY.i4X[12] = 108456;
    handle->strStrategyEx.strParam.strDTThdY.i4X[13] = 124840;
    handle->strStrategyEx.strParam.strDTThdY.i4X[14] = 141224;
    handle->strStrategyEx.strParam.strDTThdY.i4X[15] = 157608;
    handle->strStrategyEx.strParam.strDTPercentx10.u2NumOfPoints = 16;
    handle->strStrategyEx.strParam.strDTPercentx10.i4Y[0] = 350;
    handle->strStrategyEx.strParam.strDTPercentx10.i4Y[1] = 350;
    handle->strStrategyEx.strParam.strDTPercentx10.i4Y[2] = 325;
    handle->strStrategyEx.strParam.strDTPercentx10.i4Y[3] = 300;
    handle->strStrategyEx.strParam.strDTPercentx10.i4Y[4] = 275;
    handle->strStrategyEx.strParam.strDTPercentx10.i4Y[5] = 275;
    handle->strStrategyEx.strParam.strDTPercentx10.i4Y[6] = 250;
    handle->strStrategyEx.strParam.strDTPercentx10.i4Y[7] = 250;
    handle->strStrategyEx.strParam.strDTPercentx10.i4Y[8] = 225;
    handle->strStrategyEx.strParam.strDTPercentx10.i4Y[9] = 200;
    handle->strStrategyEx.strParam.strDTPercentx10.i4Y[10] = 200;
    handle->strStrategyEx.strParam.strDTPercentx10.i4Y[11] = 200;
    handle->strStrategyEx.strParam.strDTPercentx10.i4Y[12] = 200;
    handle->strStrategyEx.strParam.strDTPercentx10.i4Y[13] = 200;
    handle->strStrategyEx.strParam.strDTPercentx10.i4Y[14] = 200;
    handle->strStrategyEx.strParam.strDTPercentx10.i4Y[15] = 200;
    handle->strStrategyEx.strParam.strDTPercentx10.i4X[0] = -81920;
    handle->strStrategyEx.strParam.strDTPercentx10.i4X[1] = -71768;
    handle->strStrategyEx.strParam.strDTPercentx10.i4X[2] = -55384;
    handle->strStrategyEx.strParam.strDTPercentx10.i4X[3] = -39000;
    handle->strStrategyEx.strParam.strDTPercentx10.i4X[4] = -22616;
    handle->strStrategyEx.strParam.strDTPercentx10.i4X[5] = -6232;
    handle->strStrategyEx.strParam.strDTPercentx10.i4X[6] = 10152;
    handle->strStrategyEx.strParam.strDTPercentx10.i4X[7] = 26536;
    handle->strStrategyEx.strParam.strDTPercentx10.i4X[8] = 42920;
    handle->strStrategyEx.strParam.strDTPercentx10.i4X[9] = 59304;
    handle->strStrategyEx.strParam.strDTPercentx10.i4X[10] = 75688;
    handle->strStrategyEx.strParam.strDTPercentx10.i4X[11] = 92072;
    handle->strStrategyEx.strParam.strDTPercentx10.i4X[12] = 108456;
    handle->strStrategyEx.strParam.strDTPercentx10.i4X[13] = 124840;
    handle->strStrategyEx.strParam.strDTPercentx10.i4X[14] = 141224;
    handle->strStrategyEx.strParam.strDTPercentx10.i4X[15] = 157608;
    handle->strStrategyEx.strParam.strDTTargetx10.u2NumOfPoints = 16;
    handle->strStrategyEx.strParam.strDTTargetx10.i4Y[0] = 100;
    handle->strStrategyEx.strParam.strDTTargetx10.i4Y[1] = 100;
    handle->strStrategyEx.strParam.strDTTargetx10.i4Y[2] = 100;
    handle->strStrategyEx.strParam.strDTTargetx10.i4Y[3] = 100;
    handle->strStrategyEx.strParam.strDTTargetx10.i4Y[4] = 120;
    handle->strStrategyEx.strParam.strDTTargetx10.i4Y[5] = 140;
    handle->strStrategyEx.strParam.strDTTargetx10.i4Y[6] = 160;
    handle->strStrategyEx.strParam.strDTTargetx10.i4Y[7] = 170;
    handle->strStrategyEx.strParam.strDTTargetx10.i4Y[8] = 180;
    handle->strStrategyEx.strParam.strDTTargetx10.i4Y[9] = 190;
    handle->strStrategyEx.strParam.strDTTargetx10.i4Y[10] = 200;
    handle->strStrategyEx.strParam.strDTTargetx10.i4Y[11] = 200;
    handle->strStrategyEx.strParam.strDTTargetx10.i4Y[12] = 200;
    handle->strStrategyEx.strParam.strDTTargetx10.i4Y[13] = 200;
    handle->strStrategyEx.strParam.strDTTargetx10.i4Y[14] = 200;
    handle->strStrategyEx.strParam.strDTTargetx10.i4Y[15] = 200;
    handle->strStrategyEx.strParam.strDTTargetx10.i4X[0] = -81920;
    handle->strStrategyEx.strParam.strDTTargetx10.i4X[1] = -71768;
    handle->strStrategyEx.strParam.strDTTargetx10.i4X[2] = -55384;
    handle->strStrategyEx.strParam.strDTTargetx10.i4X[3] = -39000;
    handle->strStrategyEx.strParam.strDTTargetx10.i4X[4] = -22616;
    handle->strStrategyEx.strParam.strDTTargetx10.i4X[5] = -6232;
    handle->strStrategyEx.strParam.strDTTargetx10.i4X[6] = 10152;
    handle->strStrategyEx.strParam.strDTTargetx10.i4X[7] = 26536;
    handle->strStrategyEx.strParam.strDTTargetx10.i4X[8] = 42920;
    handle->strStrategyEx.strParam.strDTTargetx10.i4X[9] = 59304;
    handle->strStrategyEx.strParam.strDTTargetx10.i4X[10] = 75688;
    handle->strStrategyEx.strParam.strDTTargetx10.i4X[11] = 92072;
    handle->strStrategyEx.strParam.strDTTargetx10.i4X[12] = 108456;
    handle->strStrategyEx.strParam.strDTTargetx10.i4X[13] = 124840;
    handle->strStrategyEx.strParam.strDTTargetx10.i4X[14] = 141224;
    handle->strStrategyEx.strParam.strDTTargetx10.i4X[15] = 157608;
    handle->strStrategyEx.strParam.strUpperBound.u2NumOfPoints = 16;
    handle->strStrategyEx.strParam.strUpperBound.i4Y[0] = 2000;
    handle->strStrategyEx.strParam.strUpperBound.i4Y[1] = 2000;
    handle->strStrategyEx.strParam.strUpperBound.i4Y[2] = 2000;
    handle->strStrategyEx.strParam.strUpperBound.i4Y[3] = 2000;
    handle->strStrategyEx.strParam.strUpperBound.i4Y[4] = 2000;
    handle->strStrategyEx.strParam.strUpperBound.i4Y[5] = 2000;
    handle->strStrategyEx.strParam.strUpperBound.i4Y[6] = 2000;
    handle->strStrategyEx.strParam.strUpperBound.i4Y[7] = 2000;
    handle->strStrategyEx.strParam.strUpperBound.i4Y[8] = 2000;
    handle->strStrategyEx.strParam.strUpperBound.i4Y[9] = 2000;
    handle->strStrategyEx.strParam.strUpperBound.i4Y[10] = 2000;
    handle->strStrategyEx.strParam.strUpperBound.i4Y[11] = 2000;
    handle->strStrategyEx.strParam.strUpperBound.i4Y[12] = 2000;
    handle->strStrategyEx.strParam.strUpperBound.i4Y[13] = 2000;
    handle->strStrategyEx.strParam.strUpperBound.i4Y[14] = 2000;
    handle->strStrategyEx.strParam.strUpperBound.i4Y[15] = 2000;
    handle->strStrategyEx.strParam.strUpperBound.i4X[0] = -81920;
    handle->strStrategyEx.strParam.strUpperBound.i4X[1] = -71768;
    handle->strStrategyEx.strParam.strUpperBound.i4X[2] = -55384;
    handle->strStrategyEx.strParam.strUpperBound.i4X[3] = -39000;
    handle->strStrategyEx.strParam.strUpperBound.i4X[4] = -22616;
    handle->strStrategyEx.strParam.strUpperBound.i4X[5] = -6232;
    handle->strStrategyEx.strParam.strUpperBound.i4X[6] = 10152;
    handle->strStrategyEx.strParam.strUpperBound.i4X[7] = 26536;
    handle->strStrategyEx.strParam.strUpperBound.i4X[8] = 42920;
    handle->strStrategyEx.strParam.strUpperBound.i4X[9] = 59304;
    handle->strStrategyEx.strParam.strUpperBound.i4X[10] = 75688;
    handle->strStrategyEx.strParam.strUpperBound.i4X[11] = 92072;
    handle->strStrategyEx.strParam.strUpperBound.i4X[12] = 108456;
    handle->strStrategyEx.strParam.strUpperBound.i4X[13] = 124840;
    handle->strStrategyEx.strParam.strUpperBound.i4X[14] = 141224;
    handle->strStrategyEx.strParam.strUpperBound.i4X[15] = 157608;
    AE_InitBvAxis(handle);
    handle->strStrategyEx.strParam.u2WeightRatio1 = 512;
    handle->strStrategyEx.strParam.u2WeightRatio2 = 0;
    handle->strStrategyEx.strInfo.u2GMBlendRatio = 512;
    handle->strStrategyEx.strInfo.u2UpperLimitTargetx10 = 0;
    handle->strStrategyEx.strInfo.u2LowerLimitTargetx10 = 0;
    handle->strStrategyEx.strInfo.u2BTCntPcntx10 = 0;
    handle->strStrategyEx.strInfo.u2DTCntPcntx10 = 0;
    handle->strStrategyEx.strInfo.u2BTYx10 = 0;
    handle->strStrategyEx.strInfo.u2DTYx10 = 0;
    handle->strStrategyEx.u2MaxOffsetDown = 0;
    handle->strStrategyEx.u2MaxOffsetUp = 0;

    for (i = 0; i < 4; i++) handle->u2GMBlendRatioBuffer[i] = 512;

    handle->strAETimeBuffer.bEnable = MS_FALSE;
    handle->strAETimeBuffer.u4StableY = 470;
    handle->strAETimeBuffer.u4UnStableCount = 9;
    handle->strAETimeBuffer.u4BrightYDiffThd = 470;
    handle->strAETimeBuffer.u4UnStableBrightCountThd = 6;
    handle->strAETimeBuffer.u4DarkYDiffThd = 470;
    handle->strAETimeBuffer.u4UnStableDarkCountThd = 8;

    handle->error_cnt = 0;

    handle->strAEStat.eWinWght = AE_AVERAGE;
    handle->strAEStat.strWins[0].NumX = 16;
    handle->strAEStat.strWins[0].NumY = 16;
    handle->strAEStat.strWins[1].NumX = 1;
    handle->strAEStat.strWins[1].NumY = 1;
    memset(handle->strAEStat.u2Hist, 0, sizeof(handle->strAEStat.u2Hist));
    memset(handle->strAEStat.u2HistShort, 0, sizeof(handle->strAEStat.u2HistShort));
    for (i = 0; i < 3; i++)
    {
        handle->strAEStat.u4HistTotalPixel[i] = 0;
        handle->strAEStat.u4HistShortTotalPixel[i] = 0;
        handle->strAEStat.u4HistAvgY[i] = 0;
        handle->strAEStat.u4HistShortAvgY[i] = 0;
    }
    memset(handle->strAEStat.u4FlickerDetectACC, 0, sizeof(handle->strAEStat.u4FlickerDetectACC));
    memset(handle->strAEStat.u4FlickerDetectAmp, 0, sizeof(handle->strAEStat.u4FlickerDetectAmp));
    memset(handle->strAEStat.u4FlickerExACCCur, 0, sizeof(handle->strAEStat.u4FlickerExACCCur));
    memset(handle->strAEStat.u4FlickerExACCRef, 0, sizeof(handle->strAEStat.u4FlickerExACCRef));

    handle->eHistType = AE_HIST_RGB;

    handle->bOneShotCur = MS_TRUE;
    handle->bOneShotPrev = MS_TRUE;
    handle->bOneShotCtrl = MS_FALSE;
    handle->eFPSCtrl = eFPS_FIX;
    handle->eShutterCompGain = COMP_BY_ISP_GAIN;
    handle->u4CurFPS = 30000;
    handle->u4DebandFPS = 30000;

    handle->bUseDgain2CompBanding = MS_FALSE;
    handle->u4BandingGain = 1024;

    handle->eSceneMode = SCENE_MODE_OFF;
    handle->eScene = AE_SCENE_NONE;
    handle->u4NightSceneExtNum = 0;

    handle->strCaliData.u4ISO100Gain = 1782;
    handle->strCaliData.u4MinISO = 57;
    handle->strCaliData.i4BVOffset = 13102;
    handle->strCaliData.i4AVOffset = 0;

    handle->strDNDetection.strParam.bEnable = MS_FALSE;
    handle->strDNDetection.strParam.s4D2N_BvThd = -30000;
    handle->strDNDetection.strParam.u4N2D_VsbLtScoreThd = 600;

    handle->strLumaWgt.bEnable = 0;
    handle->strLumaWgt.WeightLuma.u2NumOfPoints = 6;
    handle->strLumaWgt.WeightLuma.i4Y[0] = 256;
    handle->strLumaWgt.WeightLuma.i4Y[1] = 256;
    handle->strLumaWgt.WeightLuma.i4Y[2] = 256;
    handle->strLumaWgt.WeightLuma.i4Y[3] = 256;
    handle->strLumaWgt.WeightLuma.i4Y[4] = 128;
    handle->strLumaWgt.WeightLuma.i4Y[5] = 64;
    handle->strLumaWgt.WeightLuma.i4Y[6] = 0;
    handle->strLumaWgt.WeightLuma.i4Y[7] = 0;
    handle->strLumaWgt.WeightLuma.i4Y[8] = 0;
    handle->strLumaWgt.WeightLuma.i4Y[9] = 0;
    handle->strLumaWgt.WeightLuma.i4Y[10] = 0;
    handle->strLumaWgt.WeightLuma.i4Y[11] = 0;
    handle->strLumaWgt.WeightLuma.i4Y[12] = 0;
    handle->strLumaWgt.WeightLuma.i4Y[13] = 0;
    handle->strLumaWgt.WeightLuma.i4Y[14] = 0;
    handle->strLumaWgt.WeightLuma.i4Y[15] = 0;
    handle->strLumaWgt.WeightLuma.i4X[0] = 0;
    handle->strLumaWgt.WeightLuma.i4X[1] = 640;
    handle->strLumaWgt.WeightLuma.i4X[2] = 1280;
    handle->strLumaWgt.WeightLuma.i4X[3] = 1920;
    handle->strLumaWgt.WeightLuma.i4X[4] = 2240;
    handle->strLumaWgt.WeightLuma.i4X[5] = 2550;
    handle->strLumaWgt.WeightLuma.i4X[6] = 0;
    handle->strLumaWgt.WeightLuma.i4X[7] = 0;
    handle->strLumaWgt.WeightLuma.i4X[8] = 0;
    handle->strLumaWgt.WeightLuma.i4X[9] = 0;
    handle->strLumaWgt.WeightLuma.i4X[10] = 0;
    handle->strLumaWgt.WeightLuma.i4X[11] = 0;
    handle->strLumaWgt.WeightLuma.i4X[12] = 0;
    handle->strLumaWgt.WeightLuma.i4X[13] = 0;
    handle->strLumaWgt.WeightLuma.i4X[14] = 0;
    handle->strLumaWgt.WeightLuma.i4X[15] = 0;
    handle->strLumaWgt.WeightSatCnt.u2NumOfPoints = 4;
    handle->strLumaWgt.WeightSatCnt.i4Y[0] = 0;
    handle->strLumaWgt.WeightSatCnt.i4Y[1] = 0;
    handle->strLumaWgt.WeightSatCnt.i4Y[2] = 256;
    handle->strLumaWgt.WeightSatCnt.i4Y[3] = 256;
    handle->strLumaWgt.WeightSatCnt.i4Y[4] = 0;
    handle->strLumaWgt.WeightSatCnt.i4Y[5] = 0;
    handle->strLumaWgt.WeightSatCnt.i4Y[6] = 0;
    handle->strLumaWgt.WeightSatCnt.i4Y[7] = 0;
    handle->strLumaWgt.WeightSatCnt.i4Y[8] = 0;
    handle->strLumaWgt.WeightSatCnt.i4Y[9] = 0;
    handle->strLumaWgt.WeightSatCnt.i4Y[10] = 0;
    handle->strLumaWgt.WeightSatCnt.i4Y[11] = 0;
    handle->strLumaWgt.WeightSatCnt.i4Y[12] = 0;
    handle->strLumaWgt.WeightSatCnt.i4Y[13] = 0;
    handle->strLumaWgt.WeightSatCnt.i4Y[14] = 0;
    handle->strLumaWgt.WeightSatCnt.i4Y[15] = 0;
    handle->strLumaWgt.WeightSatCnt.i4X[0] = 0;
    handle->strLumaWgt.WeightSatCnt.i4X[1] = 25;
    handle->strLumaWgt.WeightSatCnt.i4X[2] = 205;
    handle->strLumaWgt.WeightSatCnt.i4X[3] = 256;
    handle->strLumaWgt.WeightSatCnt.i4X[4] = 0;
    handle->strLumaWgt.WeightSatCnt.i4X[5] = 0;
    handle->strLumaWgt.WeightSatCnt.i4X[6] = 0;
    handle->strLumaWgt.WeightSatCnt.i4X[7] = 0;
    handle->strLumaWgt.WeightSatCnt.i4X[8] = 0;
    handle->strLumaWgt.WeightSatCnt.i4X[9] = 0;
    handle->strLumaWgt.WeightSatCnt.i4X[10] = 0;
    handle->strLumaWgt.WeightSatCnt.i4X[11] = 0;
    handle->strLumaWgt.WeightSatCnt.i4X[12] = 0;
    handle->strLumaWgt.WeightSatCnt.i4X[13] = 0;
    handle->strLumaWgt.WeightSatCnt.i4X[14] = 0;
    handle->strLumaWgt.WeightSatCnt.i4X[15] = 0;
    handle->strLumaWgt.u2SatCntThd = 2240;

    handle->strDNDetection.strInfo.bDay2Night = MS_FALSE;

    handle->strPowerLine.strParam.bEnable = MS_FALSE;
    handle->strPowerLine.strParam.u2Ratio = 0;
    handle->strPowerLine.strInfo.s2Direction = 0;
    handle->strPowerLine.strInfo.u2IsEffective = 0;
    handle->strPowerLine.strInfo.u4PreShutter = 25000;

    handle->strLumaWgtWin.bEnable = MS_FALSE;
    for (i = 0; i < 32 * 32; i++)
        handle->strLumaWgtWin.uWghtsByWin[i] = (((i % 32) < handle->strAEStat.strWins[0].NumX) && ((i / 32) < handle->strAEStat.strWins[0].NumY)) ? 0xff : 0;

    AE_InitHdrDynamicRatio(handle);

    if (handle->isp_dbg_buf_handle == NULL)
        CamOsPrintf("[Warning] AE Init Parameter - load cfg handle is Null pointer.\r\n");
    else
        AE_GetParamFromCfg(handle);

    handle->strPlainLongExpo.u2Fnx10 = handle->strPlainLongExpo.u2Fnx10;
    handle->strPlainLongExpo.u4SensorGain = handle->strPlainLongExpo.u4MinSensorGain;
    handle->strPlainLongExpo.u4ISPGain = handle->strPlainLongExpo.u4MinISPGain;
    handle->strPlainLongExpo.u4SensorUSec = handle->strPlainLongExpo.u4MaxShutter;
    handle->strPlainShortExpo.u2Fnx10 = handle->strPlainShortExpo.u2Fnx10;
    handle->strPlainShortExpo.u4SensorGain = handle->strPlainShortExpo.u4MinSensorGain;
    handle->strPlainShortExpo.u4ISPGain = handle->strPlainShortExpo.u4MinISPGain;
    handle->strPlainShortExpo.u4SensorUSec = handle->strPlainShortExpo.u4MaxShutter;

    handle->strUserParam.bIsChanged = MS_FALSE;
    handle->strUserParam.bExpModeIsChanged = MS_FALSE;
    handle->strUserParam.bExpManualIsChanged = MS_FALSE;
    handle->strUserParam.u4EVCompGrad = handle->u4EVCompGrad;
    handle->strUserParam.i4EVComp = handle->i4EVComp;
    handle->strUserParam.u2ConvOutStableThd = handle->u2ConvOutStableThd;
    handle->strUserParam.u2ConvIntoStableThd = handle->u2ConvIntoStableThd;
    memcpy(&handle->strUserParam.strConvRatio, &handle->strConvRatioLut, sizeof(INTP_LUT));
    AE_InitConvergeSpeedEX(&handle->strUserParam.strConvSpeedExParam);

    handle->strUserParam.strFlickerEx.bEnable = MS_FALSE;
    handle->strUserParam.strFlickerEx.enOpType = OP_TYP_MANUAL;
    handle->strUserParam.strFlickerEx.uAmpSensitivity = 100 - handle->strFlickerEx.strParam.uAmpSensitivity;
    handle->strUserParam.strFlickerEx.uScoreThd = handle->strFlickerEx.strParam.uScoreThd;
    handle->strUserParam.strFlickerEx.uRefreshCycles = handle->strFlickerEx.strParam.uRefreshCycles;
    handle->strUserParam.strFlickerEx.uValidTimesThd = handle->strFlickerEx.strParam.uValidTimesThd;
    handle->strUserParam.strFlickerEx.eFlickerType = AE_FLICKER_DETECT_60HZ;

    handle->strUserParam.strPlainLongExpo.u2FNx10 = handle->strPlainLongExpo.u2Fnx10;
    handle->strUserParam.strPlainLongExpo.u4SensorGain = handle->strPlainLongExpo.u4SensorGain;
    handle->strUserParam.strPlainLongExpo.u4ISPGain = handle->strPlainLongExpo.u4ISPGain;
    handle->strUserParam.strPlainLongExpo.u4USec = handle->strPlainLongExpo.u4SensorUSec;
    handle->strUserParam.strPlainShortExpo.u2FNx10 = handle->strPlainShortExpo.u2Fnx10;
    handle->strUserParam.strPlainShortExpo.u4SensorGain = handle->strPlainShortExpo.u4SensorGain;
    handle->strUserParam.strPlainShortExpo.u4ISPGain = handle->strPlainShortExpo.u4ISPGain;
    handle->strUserParam.strPlainShortExpo.u4USec = handle->strPlainShortExpo.u4SensorUSec;
    handle->strUserParam.strApexLongExpo = pStrExpoConv->strApexExpo;
    handle->strUserParam.strApexShortExpo = pStrExpoConvShort->strApexExpo;

    AE_InitBV(handle);

    handle->strManualLongExp = handle->strUserParam.strApexLongExpo;
    handle->strManualShortExp = handle->strUserParam.strApexShortExpo;

    handle->strUserParam.eWinWght = handle->strAEStat.eWinWght;

    memcpy(handle->strUserParam.uWghts[AE_AVERAGE], handle->uWghts[AE_AVERAGE], sizeof(handle->uWghts[AE_AVERAGE]));
    memcpy(handle->strUserParam.uWghts[AE_CENTER_WGHT], handle->uWghts[AE_CENTER_WGHT], sizeof(handle->uWghts[AE_CENTER_WGHT]));
    memcpy(handle->strUserParam.uWghts[AE_SPOT], handle->uWghts[AE_SPOT], sizeof(handle->uWghts[AE_SPOT]));

    handle->strUserParam.eExpMode = handle->eExpMode;

    memcpy(&handle->strUserParam.strAeHdr, &handle->strAeHdrLut, sizeof(INTP_LUT));

    handle->strUserParam.strDNDetectionParam.bEnable = handle->strDNDetection.strParam.bEnable;
    handle->strUserParam.strDNDetectionParam.s4D2N_BvThd = handle->strDNDetection.strParam.s4D2N_BvThd;
    handle->strUserParam.strDNDetectionParam.u4N2D_VsbLtScoreThd = handle->strDNDetection.strParam.u4N2D_VsbLtScoreThd;
    handle->strUserParam.strLumaWgtParam.bEnable = handle->strLumaWgt.bEnable;
    memcpy(&handle->strUserParam.strLumaWgtParam.WeightLuma, &handle->strLumaWgt.WeightLuma, sizeof(INTP_LUT));
    memcpy(&handle->strUserParam.strLumaWgtParam.WeightSatCnt, &handle->strLumaWgt.WeightSatCnt, sizeof(INTP_LUT));
    handle->strUserParam.strLumaWgtParam.u2SatCntThd = handle->strLumaWgt.u2SatCntThd;

    handle->strUserParam.strLumaWgtWinParam = handle->strLumaWgtWin;
    handle->strUserParam.strHDRMLDynamicRatioParam = handle->strHDRMLDynamicRatio;
    handle->strUserParam.strHDRSMDynamicRatioParam = handle->strHDRSMDynamicRatio;

    memcpy(&handle->strUserParam.strStrategyExParam, &handle->strStrategyEx, sizeof(AE_STRATEGYEX_PARAM));

    handle->strUserParam.strPLParam.bEnable = MS_FALSE;
    handle->strUserParam.strPLParam.u2Ratio = 0;
    handle->u4SensorDelayFrame = 1;

    handle->eHDRMode = handle->AeInputParameter->HDRMode;

    CamOsMemRelease(pStrExpoConv);
    CamOsMemRelease(pStrExpoConvShort);
}

void AE_InitBV(cam_ae_handle_t *handle)
{
    handle->strPlainLongExpo.u4PrevSensorGain = GAIN2SVXBASE(handle->strPlainLongExpo.u4SensorGain);
    handle->strPlainLongExpo.u4PrevSensorUSec = USEC2TVXBASE(handle->strPlainLongExpo.u4SensorUSec);

    handle->u4CurLVx10 = 0;
    handle->strApexCurExpo.f4AVxBASE = FNX102AVXBASE(handle->strPlainLongExpo.u2Fnx10);
    handle->strApexCurExpo.f4TVxBASE = USEC2TVXBASE(handle->strPlainLongExpo.u4SensorUSec);
    handle->strApexCurExpo.f4SSVxBASE = GAIN2SVXBASE(handle->strPlainLongExpo.u4SensorGain);
    handle->strApexCurExpo.f4DSVxBASE = 0;
    handle->strApexCurExpo.f4BVxBASE = handle->strApexCurExpo.f4AVxBASE + handle->strApexCurExpo.f4TVxBASE - (handle->strApexCurExpo.f4SSVxBASE + handle->strApexCurExpo.f4DSVxBASE);
}
MS_S32 AE_GetParamFromCfg(cam_ae_handle_t *handle)
{
    AE_EXPO_TBL *strCFGPlainTblTemp = CamOsMemCalloc(1, sizeof(AE_EXPO_TBL));

    if (strCFGPlainTblTemp == NULL)
    {
        CamOsPrintf("[%s] alloc buffer fail!! \n", __FUNCTION__);
        return -1;
    }

    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AE_HIST_TYPE, &handle->eHistType);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AE_CALI_AVOFFSET, &handle->strCaliData.i4AVOffset);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AE_CALI_BVOFFSET, &handle->strCaliData.i4BVOffset);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AE_CALI_ISO100GAIN, &handle->strCaliData.u4ISO100Gain);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AE_CALI_MINISO, &handle->strCaliData.u4MinISO);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AE_DEFAULT_TARGET, &handle->u4Targetx10);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AE_TARGET_LUT_NUM, &handle->strTargetLut.u2NumOfPoints);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AE_TARGET_LUT_Y, handle->strTargetLut.i4Y);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AE_TARGET_LUT_X, handle->strTargetLut.i4X);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AE_INIT_SHUTTER, &handle->u4InitShutter);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AE_INIT_GAIN, &handle->u4InitGain);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AE_INIT_FNUM, &handle->u4InitFNum);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AE_MIN_FPS, &handle->u4CurFPS);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AE_SHUTTER_COMP_GAIN, &handle->eShutterCompGain);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AE_METERING_TYPE, &handle->strAEStat.eWinWght);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AE_FLICKER_MODE, &handle->eFlickerMode);
    handle->eFlickerMode = AE_FLICKER_DISABLE;
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AE_FLICKER, &handle->eFlicker);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AE_EVCOMP_GRAD, &handle->u4EVCompGrad);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AE_EVCOMP, &handle->i4EVComp);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AE_CONV_RATIO_NUM, &handle->strConvRatioLut.u2NumOfPoints);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AE_CONV_RATIO_Y, handle->strConvRatioLut.i4Y);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AE_CONV_RATIO_X, handle->strConvRatioLut.i4X);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AE_CONV_INTO_STABLE_THD, &handle->u2ConvIntoStableThd);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AE_CONV_OUT_STABLE_THD, &handle->u2ConvOutStableThd);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AE_WIN_X_NUM, &handle->strAEStat.strWins[0].NumX);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AE_WIN_Y_NUM, &handle->strAEStat.strWins[0].NumY);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AE_EXPO_TBL_NUM, &strCFGPlainTblTemp->u2NumPoints);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AE_EXPO_TBL, strCFGPlainTblTemp->ExpoTbl);
    pAE_SetPlainExpTbl(handle, strCFGPlainTblTemp, MS_TRUE);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AE_HDR_SHORT_EXPO_TBL_NUM, &strCFGPlainTblTemp->u2NumPoints);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AE_HDR_SHORT_EXPO_TBL, strCFGPlainTblTemp->ExpoTbl);
    pAE_SetPlainShortExpTbl(handle, strCFGPlainTblTemp, MS_TRUE);
    pAE_SetPlainVeryShortExpTbl(handle, strCFGPlainTblTemp, MS_TRUE);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AE_WEIGHTING_TBL, handle->uWghts);
    CamOsMemRelease(strCFGPlainTblTemp);

    handle->bForceReCal = MS_TRUE;

    return 0;
}

MS_S32 AE_Plain2Apex(AE_EV_CONVERSION *pConv)
{
    MS_U32 FNum = pConv->strPlainExpo.u2FNumx10;
    MS_U32 Usec = pConv->strPlainExpo.u4ExpoUSec;
    MS_U32 ISO = pConv->strPlainExpo.u4StdISO;
    MS_U32 LV = pConv->strPlainExpo.u4LVx10;

    double fFNum = FNum;
    double fUsec = ((Usec > 1) ? Usec : 1) / 1000000.0;
    double fISO = ((ISO > 1) ? ISO : 1) / 3.125;
    double fLV = LV;

    MS_FLOAT f4AVxBASE;
    MS_FLOAT f4TVxBASE = -log2(fUsec) * 16384 + AE_TV_ROUND;
    MS_FLOAT f4SVxBASE = log2(fISO) * 16384;
    MS_FLOAT f4BVxBASE = (fLV * 16384 + 5) / 10 - 0x14000;

       fFNum = ((FNum > 1) ? fFNum : 1) / 10.0;
    f4AVxBASE = log2(fFNum) * 16384 * 2 + 0.5;

    pConv->strApexExpo.f4AVxBASE = f4AVxBASE;
    pConv->strApexExpo.f4TVxBASE = f4TVxBASE;
    pConv->strApexExpo.f4SSVxBASE = f4SVxBASE;
    pConv->strApexExpo.f4DSVxBASE = 0;
    pConv->strApexExpo.f4BVxBASE = f4BVxBASE;

    return 0;
}

MS_S32 AE_Apex2Plain(AE_EV_CONV *pConv)
{
    MS_FLOAT fAVxBASE = pConv->strApexExpo.f4AVxBASE;
    MS_FLOAT fTVxBASE = pConv->strApexExpo.f4TVxBASE;
    MS_FLOAT fSVxBASE = pConv->strApexExpo.f4SSVxBASE;
    MS_FLOAT fBVxBASE = pConv->strApexExpo.f4BVxBASE;

       pConv->strPlainExpo.u2FNumx10 = pow(2, fAVxBASE / 32768.0) * 10 + 0.5;
    pConv->strPlainExpo.u4ExpoUSec = pow(2, -(fTVxBASE / 16384.0)) * 1000000 + 0.5;
    pConv->strPlainExpo.u4StdISO = pow(2, fSVxBASE / 16384.0) * 3.125;
    pConv->strPlainExpo.u4LVx10 = (fBVxBASE + 0x14000) * 10 / 16384 + 0.5f;

    return 0;
}

MS_S32 AE_ConversionExpoTbl(AE_APEX_EXPOTBL *pApexTbl, AE_EXPO_TBL *pPlainTbl)
{
    MS_U8 i;

    if ((pApexTbl == NULL) || (pPlainTbl == NULL) || (pPlainTbl->u2NumPoints == 0))
    {
        CamOsPrintf("[%s] NULL pointer: Apex = 0x%08x, Cus = 0x%08x, u2NumPoints = %hu\n", __FUNCTION__, pApexTbl, pPlainTbl, pPlainTbl ? pPlainTbl->u2NumPoints : 0);
        return -1;
    }

    pApexTbl->u2NumPoints = pPlainTbl->u2NumPoints;

    for (i = 0; i < pPlainTbl->u2NumPoints; i++)
    {
        pApexTbl->Points[i].f4AVxBASE = FNX102AVXBASE(pPlainTbl->ExpoTbl[i].u2FNumx10);
        pApexTbl->Points[i].f4TVxBASE = USEC2TVXBASE(pPlainTbl->ExpoTbl[i].u4USec);
        pApexTbl->Points[i].f4SSVxBASE = GAIN2SVXBASE(pPlainTbl->ExpoTbl[i].u4SensorGain);
        pApexTbl->Points[i].f4DSVxBASE = (MS_FLOAT)GAIN2SVXBASE(pPlainTbl->ExpoTbl[i].u4TotalGain) - pApexTbl->Points[i].f4SSVxBASE;
        pApexTbl->Points[i].f4BVxBASE = pApexTbl->Points[i].f4AVxBASE + pApexTbl->Points[i].f4TVxBASE - (pApexTbl->Points[i].f4SSVxBASE + pApexTbl->Points[i].f4DSVxBASE);
    }

    pApexTbl->MinBV = pApexTbl->Points[pApexTbl->u2NumPoints - 1];
    pApexTbl->MaxBV = pApexTbl->Points[0];

    return 0;
}

MS_S32 AE_MotionDetection(cam_ae_handle_t *handle)
{
    return 0;
}

MS_S32 AE_ProcessAPI(cam_ae_handle_t *handle)
{
    AE_USER_SETTING *pUser = &handle->strUserParam;

    if (pUser->bIsChanged == MS_TRUE)
    {
        handle->u4EVCompGrad = pUser->u4EVCompGrad;
        handle->i4EVComp = pUser->i4EVComp;
        handle->strConvRatioLut = (pUser->strConvSpeedExParam.bEnable == MS_TRUE) ? pUser->strConvSpeedExParam.strConvRatio : pUser->strConvRatio;
        handle->u2ConvIntoStableThd = pUser->u2ConvIntoStableThd;
        handle->u2ConvOutStableThd = pUser->u2ConvOutStableThd;

        handle->strFlickerEx.strParam = pUser->strFlickerEx;
        handle->strFlickerEx.strParam.uAmpSensitivity = 100 - pUser->strFlickerEx.uAmpSensitivity;
        if (pUser->strFlickerEx.bEnable == MS_TRUE)
        {
            handle->eFlicker = (handle->strFlickerEx.strParam.eFlickerType == AE_FLICKER_DETECT_50HZ) ? BANDING_50HZ : BANDING_60HZ;
            handle->eFlickerMode = AE_FLICKER_MANUAL;
            handle->strFlickerEx.bWaitingEffective = MS_FALSE;
            handle->strFlickerEx.uPreFps = 0;
        }
        else
        {
            handle->eFlickerMode = AE_FLICKER_DISABLE;
        }

        memcpy(&handle->strStrategyEx, &pUser->strStrategyExParam, sizeof(AE_STRATEGYEX_PARAM));

        handle->strAEStat.eWinWght = pUser->eWinWght;
        memcpy(handle->uWghts[AE_AVERAGE], pUser->uWghts[AE_AVERAGE], sizeof(handle->uWghts[AE_AVERAGE]));
        memcpy(handle->uWghts[AE_CENTER_WGHT], pUser->uWghts[AE_CENTER_WGHT], sizeof(handle->uWghts[AE_CENTER_WGHT]));
        memcpy(handle->uWghts[AE_SPOT], pUser->uWghts[AE_SPOT], sizeof(handle->uWghts[AE_SPOT]));

        handle->strDNDetection.strParam.bEnable = pUser->strDNDetectionParam.bEnable;
        handle->strDNDetection.strParam.s4D2N_BvThd = pUser->strDNDetectionParam.s4D2N_BvThd;
        handle->strPowerLine.strParam.bEnable = pUser->strPLParam.bEnable;
        handle->strPowerLine.strParam.u2Ratio = pUser->strPLParam.u2Ratio;
        memcpy(&handle->strLumaWgt, &pUser->strLumaWgtParam, sizeof(AE_LUMA_WGT_TYPE_t));
        handle->strLumaWgtWin = pUser->strLumaWgtWinParam;
        handle->strHDRMLDynamicRatio = pUser->strHDRMLDynamicRatioParam;
        handle->strHDRSMDynamicRatio = pUser->strHDRSMDynamicRatioParam;

        pUser->bIsChanged = MS_FALSE;
        handle->bForceReCal = MS_TRUE;
    }

    if (pUser->bExpModeIsChanged == MS_TRUE)
    {
        handle->eExpMode = pUser->eExpMode;
        if (handle->eExpMode == AE_MODE_M)
            pUser->bExpManualIsChanged = MS_TRUE;

        pUser->bExpModeIsChanged = MS_FALSE;
        if ((handle->SyncFrameCnt > 3) && (handle->bOneShotCur == MS_FALSE))
            handle->bForceReCal = MS_TRUE;
    }

    if (pUser->bExpManualIsChanged == MS_TRUE)
    {
        handle->strManualLongExp = pUser->strApexLongExpo;
        handle->strManualShortExp = pUser->strApexShortExpo;
        pUser->bExpManualIsChanged = MS_FALSE;
    }

    return 0;
}

MS_U32 AE_FindHistInfo(cam_ae_handle_t *handle)
{
    MS_U32 u4TotalCnt;
    MS_U8 uMaxY;
    MS_CAM_BOOL bMaxY;
    MS_S16 BinIndex;

    for (BinIndex = 127, u4TotalCnt = 0, uMaxY = 0, bMaxY = MS_FALSE; BinIndex >= 0; BinIndex--)
    {
        u4TotalCnt += handle->strAEStat.u2Hist[1][BinIndex];

        if ((bMaxY == MS_FALSE) && (handle->strAEStat.u2Hist[1][BinIndex] != 0))
        {
            uMaxY = (BinIndex << 1) + 1;
            bMaxY = MS_TRUE;
        }
    }

    handle->uRGBHistMaxY = uMaxY;
    if (u4TotalCnt == 0)
    {
        handle->strAEStat.u4HistTotalPixel[1] = 1;
        CamOsPrintf("[%s][Error] Long Histogram - Total Counts = %5u\n", __FUNCTION__, u4TotalCnt);
    }
    else
    {
        handle->strAEStat.u4HistTotalPixel[1] = u4TotalCnt;
    }

    if (handle->eHDRMode == 0)
    {
        handle->uRGBHistShortMaxY = 0;
        handle->strAEStat.u4HistShortTotalPixel[1] = 1;
        return 0;
    }

    for (BinIndex = 127, u4TotalCnt = 0, uMaxY = 0, bMaxY = MS_FALSE; BinIndex >= 0; BinIndex--)
    {
        u4TotalCnt += handle->strAEStat.u2HistShort[1][BinIndex];

        if ((bMaxY == MS_FALSE) && (handle->strAEStat.u2HistShort[1][BinIndex] != 0))
        {
            uMaxY = (BinIndex << 1) + 1;
            bMaxY = MS_TRUE;
        }
    }

    handle->uRGBHistShortMaxY = uMaxY;
    if (u4TotalCnt == 0)
    {
        handle->strAEStat.u4HistShortTotalPixel[1] = 1;
        CamOsPrintf("[%s][Error] Short Histogram - Total Counts = %5u\n", __FUNCTION__, u4TotalCnt);
    }
    else
    {
        handle->strAEStat.u4HistShortTotalPixel[1] = u4TotalCnt;
    }

    return 0;
}

MS_U32 AE_FindIRHistInfo(cam_ae_handle_t *handle)
{
    return 0;
}

MS_S32 AeInitParamConversion(AeHandle Handle, AeInitParam_t *init_param)
{
    cam_ae_handle_t *ae_handle = (cam_ae_handle_t *)Handle;

    ae_handle->strPlainLongExpo.u4HWSensorMinUS = init_param->shutter_min;
    ae_handle->strPlainLongExpo.u4HWSensorMaxUS = init_param->shutter_max;
    ae_handle->strPlainLongExpo.u4HWSensorMinGain = init_param->sensor_gain_min;
    ae_handle->strPlainLongExpo.u4HWSensorMaxGain = init_param->sensor_gain_max;
    ae_handle->strPlainLongExpo.u4HWISPMaxGain = init_param->isp_gain_max;
    ae_handle->strPlainLongExpo.u4HWSensorShutterStepNS = init_param->shutter_step;

    ae_handle->strPlainShortExpo.u4HWSensorMinUS = init_param->shutterHDRShort_min;
    ae_handle->strPlainShortExpo.u4HWSensorMaxUS = init_param->shutterHDRShort_max;
    ae_handle->strPlainShortExpo.u4HWSensorMinGain = init_param->sensor_gainHDRShort_min;
    ae_handle->strPlainShortExpo.u4HWSensorMaxGain = init_param->sensor_gainHDRShort_max;
    ae_handle->strPlainShortExpo.u4HWISPMaxGain = init_param->isp_gain_max;
    ae_handle->strPlainShortExpo.u4HWSensorShutterStepNS = init_param->shutterHDRShort_step;

    return 0;
}
