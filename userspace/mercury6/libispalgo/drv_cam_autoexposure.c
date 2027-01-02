#include "ispalgo_types.h"
#include "drv_ms_rwcfg.h"
#include "dbg_id.h"
#include "sigma_isp_general.h"
#include "mi_isp_3a_datatype.h"
#include "isp_3a_if.h"
#include "iq_utility.h"
#include "drv_cam_autoexposure.h"
#include "cam_os_wrapper.h"
#include <math.h>
#include <stdio.h>

#define AE_SOFT_START_PARAM "/sys/module/mhal/parameters/drv_cam_autoexposure.ae_soft_start"

static unsigned int ae_soft_start;

#define FNX102AVXBASE(FNx10) (log2(CAM_OS_MAX((FNx10), 1) / 10.0) * 16384 * 2 + 0.5)
#define USEC2TVXBASE(Usec) (log2(CAM_OS_MAX((Usec), 1) / 1000000.0) * -16384 + 0.5)
#define GAIN2SVXBASE(Gain) (log2(CAM_OS_MAX((Gain), 1) * 100.0 / 3200) * 16384)
#define TV2USEC(TVxBASE) (pow(2, -((TVxBASE) / 16384.0)) * 1000000 + 0.5)
#define AVXBASE2FNX10(AVxBASE) ((MS_U32)(pow(2, (AVxBASE) / 32768.0) * 10 + 0.5))
#define SV2GAIN(SVxBASE) (pow(2, (SVxBASE) / 16384.0) * 3.125 / 100 * 1024)

AeHandle AeInit(ISP_DBGBUF_HANDLE CfgHandle, AeInitParam_t *init_param, AeInput_t *input_param, AeOutput_t *output_param);
MS_S32 DoAe(AeHandle _handle, AeInput_t *input_param, AeOutput_t *output_param);
MS_S32 AeRelease(AeHandle Handle);
static MS_S32 pAE_CalLumY(cam_ae_handle_t *handle);
MS_S32 pAE_GetBV(cam_ae_handle_t *handle);
inline MS_U32 pAE_GetLV(cam_ae_handle_t *handle);
MS_S32 pAE_ProcessAE(cam_ae_handle_t *handle);
static MS_U32 pAE_StrategyEX_GetToneY(cam_ae_handle_t *handle);
static MS_U32 pAE_StrategyEX_GetCntPcntx10(cam_ae_handle_t *handle);
static MS_U32 pAE_StrategyEX_GetGMBlendRatio(cam_ae_handle_t *handle);
static MS_U32 pAE_StrategyEX_GetSceneTarget(cam_ae_handle_t *handle);
static MS_U32 pAE_GetSceneTarget(cam_ae_handle_t *handle);
static MS_S32 pAE_GetSceneDynamicRange(cam_ae_handle_t *handle);
static MS_U32 pAE_GetToneBalanceTarget(cam_ae_handle_t *handle);
static MS_U32 pAE_GetStrategyBTDT(cam_ae_handle_t *handle);
MS_S32 pAE_CalHistogram(cam_ae_handle_t *handle, AE_HIST_SPEC *pHistSpec);
static MS_U32 pAE_CalSortYByPcent(cam_ae_handle_t *handle, MS_U8 idx, MS_CAM_BOOL bFromHigh, MS_U32 u4Pcent);
static MS_S32 pAE_CalPvExpo(cam_ae_handle_t *handle);
static MS_S32 pAE_CalPvExpoShort(cam_ae_handle_t *handle);
MS_S32 pAE_CalSmoothExpo(cam_ae_handle_t *handle);
MS_S32 AE_CalRGBIRTargetwithSmooth(cam_ae_handle_t *handle);
MS_S32 pAE_CalIntpApex(cam_ae_handle_t *handle, MS_S32 i4BVxBASE);
MS_S32 pAE_CalIntpApexShort(cam_ae_handle_t *handle, MS_S32 i4BVxBASE, MS_U64 u8TargetEnergy);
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
inline MS_S32 pAE_SetManualExpo(cam_ae_handle_t *handle, MS_U16 u2FNx10, MS_U32 u4SensorGain, MS_U32 u4ISPGain, MS_U32 u4US);
MS_S32 pAE_GetManualExpo(cam_ae_handle_t *handle, MS_U16 *u2FNx10, MS_U32 *u4SensorGain, MS_U32 *u4ISPGain, MS_U32 *u4US);
inline MS_S32 pAE_SetManualExpoShort(cam_ae_handle_t *handle, MS_U16 u2FNx10, MS_U32 u4SensorGain, MS_U32 u4ISPGain, MS_U32 u4US);
MS_S32 pAE_GetManualExpoShort(cam_ae_handle_t *handle, MS_U16 *u2FNx10, MS_U32 *u4SensorGain, MS_U32 *u4ISPGain, MS_U32 *u4US);
MS_S32 pAE_Pause(cam_ae_handle_t *handle);
MS_S32 pAE_Resume(cam_ae_handle_t *handle);
MS_S32 pAE_GetSMState(cam_ae_handle_t *handle);
inline MS_S32 pAE_SetTarget(cam_ae_handle_t *handle, INTP_LUT *target);
inline MS_S32 pAE_GetTarget(cam_ae_handle_t *handle, INTP_LUT *target);
MS_S32 pAE_SetConvergeThd(cam_ae_handle_t *handle, MS_U32 Inthd, MS_U32 Outthd);
MS_S32 pAE_GetConvergeThd(cam_ae_handle_t *handle, MS_U32 *Inthd, MS_U32 *Outthd);
MS_S32 pAE_SetConvergeSpeed(cam_ae_handle_t *handle, MS_U32 *speed_X, MS_U32 *speed_Y);
inline MS_S32 pAE_GetConvergeSpeed(cam_ae_handle_t *handle, MS_U32 *speed_X, MS_U32 *speed_Y);
inline MS_S32 pAE_SetMinMaxShutterUS(cam_ae_handle_t *handle, MS_U16 u2MinShutterUS, MS_U32 u4MaxShutterUS);
MS_S32 pAE_GetMinMaxShutterUS(cam_ae_handle_t *handle, MS_U16 *u2MinShutterUS, MS_U32 *u4MaxShutterUS);
MS_S32 pAE_SetMinMaxAperture(cam_ae_handle_t *handle, MS_U16 u2MinAperture, MS_U16 u2MaxAperture);
MS_S32 pAE_GetMinMaxAperture(cam_ae_handle_t *handle, MS_U16 *u2MinAperture, MS_U16 *u2MaxAperture);
MS_S32 pAE_SetMaxGains(cam_ae_handle_t *handle, MS_U32 u4MaxISPGain, MS_U32 u4MaxSensorGain);
MS_S32 pAE_GetMaxGains(cam_ae_handle_t *handle, MS_U32 *u4MaxISPGain, MS_U32 *u4MaxSensorGain);
MS_S32 pAE_SetMinGains(cam_ae_handle_t *handle, MS_U16 u2MinISPGain, MS_U16 u2MinSensorGain);
MS_S32 pAE_GetMinGains(cam_ae_handle_t *handle, MS_U16 *u2MinISPGain, MS_U16 *u2MinSensorGain);
MS_S32 pAE_SetPlainExpTbl(cam_ae_handle_t *handle, AE_EXPO_TBL *pPlainLongExpoTbl);
MS_S32 pAE_SetPlainShortExpTbl(cam_ae_handle_t *handle, AE_EXPO_TBL *pPlainShortExpoTbl);
MS_S32 pAE_GetPlainExpTbl(cam_ae_handle_t *handle, AE_EXPO_TBL *pPlainLongExpoTbl);
MS_S32 pAE_GetPlainShortExpTbl(cam_ae_handle_t *handle, AE_EXPO_TBL *pPlainShortExpoTbl);
inline MS_S32 pAE_SetAEWinWgtType(cam_ae_handle_t *handle, AE_WIN_WGT wght);
MS_S32 pAE_GetAEWinWgtType(cam_ae_handle_t *handle, AE_WIN_WGT *wght);
MS_S32 pAE_SetAEWinWgtTbl(cam_ae_handle_t *handle, MS_U8 *pAverageWghtTbl, MS_U8 *pCenterWghtTbl, MS_U8 *pSpotWghtTbl);
inline MS_S32 pAE_GetAEWinWgtTbl(cam_ae_handle_t *handle, MS_U8 *pAverageWghtTbl, MS_U8 *pCenterWghtTbl, MS_U8 *pSpotWghtTbl);
inline MS_S32 pAE_SetFlicker(cam_ae_handle_t *handle, AE_BANDING bs);
MS_S32 pAE_GetFlicker(cam_ae_handle_t *handle, AE_BANDING *bs);
inline MS_S32 pAE_SetFlickerMode(cam_ae_handle_t *handle, AE_FLICKER_MODE mode);
MS_S32 pAE_GetFlickerMode(cam_ae_handle_t *handle, AE_FLICKER_MODE *mode);
inline MS_S32 pAE_SetFlickerModeEX(cam_ae_handle_t *handle, AE_FLICKER_DETECT_TYPE_t *strParam);
MS_S32 pAE_GetFlickerModeEX(cam_ae_handle_t *handle, AE_FLICKER_DETECT_TYPE_t *strParam);
inline MS_S32 pAE_SetAEStrategy(cam_ae_handle_t *handle, AE_STRATEGY_PARAM *strParam);
inline MS_S32 pAE_GetAEStrategy(cam_ae_handle_t *handle, AE_STRATEGY_PARAM *strParam);
MS_S32 pAE_SetAEStrategyEX(cam_ae_handle_t *handle, AE_STRATEGYEX_MI_PARAM *strParam);
MS_S32 pAE_GetAEStrategyEX(cam_ae_handle_t *handle, AE_STRATEGYEX_MI_PARAM *strParam);
MS_S32 pAE_SetRGBIRAE(cam_ae_handle_t *handle, AE_RGBIR_AE *strParam);
MS_S32 pAE_GetRGBIRAE(cam_ae_handle_t *handle, AE_RGBIR_AE *strParam);
MS_S32 pAE_SetAeHdrRatio(cam_ae_handle_t *handle, AE_HDR_TYPE *AeHdr);
MS_S32 pAE_GetAeHdrRatio(cam_ae_handle_t *handle, AE_HDR_TYPE *AeHdr);
MS_U32 pAE_GetLumY(cam_ae_handle_t *handle);
MS_U32 pAE_GetAvgY(cam_ae_handle_t *handle);
inline MS_U32 pAE_GetHist(cam_ae_handle_t *handle, MS_U32 *pHist128);
MS_U32 pAE_GetCurLV(cam_ae_handle_t *handle);
MS_S32 pAE_GetCurBV(cam_ae_handle_t *handle);
MS_S32 pAE_GetCurExpo(cam_ae_handle_t *handle, MS_U16 *u2FNx10, MS_U32 *u4SensorGain, MS_U32 *u4ISPGain, MS_U32 *u4US);
MS_S32 pAE_GetCurShortExpo(cam_ae_handle_t *handle, MS_U16 *u2FNx10, MS_U32 *u4SensorGain, MS_U32 *u4ISPGain, MS_U32 *u4US);
MS_S32 pAE_SetStabilizerParam(cam_ae_handle_t *handle, AE_STABILIZER_PARAM *StrStbParam);
MS_S32 pAE_GetStabilizerParam(cam_ae_handle_t *handle, AE_STABILIZER_PARAM *StrStbParam);
MS_S32 pAE_SetLumaWgtParam(cam_ae_handle_t *handle, AE_LUMA_WGT_PARAM *pstrLumaWgtParam);
MS_S32 pAE_GetLumaWgtParam(cam_ae_handle_t *handle, AE_LUMA_WGT_PARAM *pstrLumaWgtParam);
MS_S32 pAE_SetDayNightDetectionParam(cam_ae_handle_t *handle, AE_DAYNIGHT_DETECTION_PARAM *StrDNDetectParam);
MS_S32 pAE_GetDayNightDetectionParam(cam_ae_handle_t *handle, AE_DAYNIGHT_DETECTION_PARAM *StrDNDetectParam);
MS_S32 AE_FlickerFrequencyDetect(cam_ae_handle_t *handle);
MS_S32 AE_FlickerFrequencyDetect_RunTimeMode(cam_ae_handle_t *handle);
void AE_InitFuncPtr(cam_ae_handle_t *handle);
void AE_InitParameters(cam_ae_handle_t *handle);
void AE_InitBV(cam_ae_handle_t *handle);
MS_S32 AE_GetParamFromCfg(cam_ae_handle_t *handle);
MS_S32 AE_Plain2Apex(AE_EV_CONVERSION *pConv);
MS_S32 AE_Apex2Plain(AE_EV_CONV *pConv);
MS_S32 AE_ConversionExpoTbl(AE_APEX_EXPOTBL *pApexTbl, AE_EXPO_TBL *pPlainTbl);
inline MS_S32 AE_MotionDetection(cam_ae_handle_t *handle);
inline MS_S32 AE_ProcessAPI(cam_ae_handle_t *handle);
MS_U32 AE_FindHistInfo(cam_ae_handle_t *handle);
MS_U32 AE_FindIRHistInfo(cam_ae_handle_t *handle);
MS_S32 AeInitParamConversion(AeHandle Handle, AeInitParam_t *init_param);

static unsigned int AE_ReadSoftStart(void)
{
    unsigned int uVal = 0;
    FILE *fp = fopen(AE_SOFT_START_PARAM, "r");

    if (fp == NULL)
        return 0;
    if (fscanf(fp, "%u", &uVal) != 1)
        uVal = 0;
    fclose(fp);

    return uVal;
}

AeHandle AeInit(ISP_DBGBUF_HANDLE CfgHandle, AeInitParam_t *init_param, AeInput_t *input_param, AeOutput_t *output_param)
{
    MS_U16 i;
    AE_WIN win0, win1;
    cam_ae_handle_t *ae_handle = (cam_ae_handle_t *)CamOsMemCalloc(1, sizeof(cam_ae_handle_t));

    if (ae_handle == NULL)
        return NULL;

    ae_handle->AeInitParameter = init_param;
    ae_handle->AeInputParameter = input_param;
    ae_handle->AeOutputParameter = output_param;
    ae_handle->isp_dbg_buf_handle = CfgHandle;

    ae_soft_start = AE_ReadSoftStart();
    AE_InitFuncPtr(ae_handle);
    AE_InitParameters(ae_handle);

    ae_handle->strPlainLongExpo.u2HWSensorMinUS = ae_handle->AeInitParameter->shutter_min;
    ae_handle->strPlainLongExpo.u4HWSensorMaxUS = ae_handle->AeInitParameter->shutter_max;
    ae_handle->strPlainLongExpo.u2HWSensorMinGain = ae_handle->AeInitParameter->sensor_gain_min;
    ae_handle->strPlainLongExpo.u4HWSensorMaxGain = ae_handle->AeInitParameter->sensor_gain_max;
    ae_handle->strPlainLongExpo.u4HWISPMaxGain = ae_handle->AeInitParameter->isp_gain_max;
    ae_handle->strPlainLongExpo.u4HWSensorShutterStepNS = ae_handle->AeInitParameter->shutter_step;

    ae_handle->strPlainShortExpo.u2HWSensorMinUS = ae_handle->AeInitParameter->shutterHDRShort_min;
    ae_handle->strPlainShortExpo.u4HWSensorMaxUS = ae_handle->AeInitParameter->shutterHDRShort_max;
    ae_handle->strPlainShortExpo.u2HWSensorMinGain = ae_handle->AeInitParameter->sensor_gainHDRShort_min;
    ae_handle->strPlainShortExpo.u4HWSensorMaxGain = ae_handle->AeInitParameter->sensor_gainHDRShort_max;
    ae_handle->strPlainShortExpo.u4HWISPMaxGain = ae_handle->AeInitParameter->isp_gain_max;
    ae_handle->strPlainShortExpo.u4HWSensorShutterStepNS = ae_handle->AeInitParameter->shutterHDRShort_step;

    ae_handle->AeInputParameter->CurFPS = ae_handle->AeInitParameter->fps;
    ae_handle->u4CurFPS = ae_handle->AeInitParameter->fps;

    win0.u4RatioX = 1024;
    win0.u4RatioY = 1024;
    win0.i4CenterOffsetX = 0;
    win0.i4CenterOffsetY = 0;
    win0.u2NumX = ae_handle->strAEStat.strWins[0].NumX;
    win0.u2NumY = ae_handle->strAEStat.strWins[0].NumY;

    win1.u4RatioX = 409;
    win1.u4RatioY = 409;
    win1.i4CenterOffsetX = 0;
    win1.i4CenterOffsetY = 0;
    win1.u2NumX = ae_handle->strAEStat.strWins[1].NumX;
    win1.u2NumY = ae_handle->strAEStat.strWins[1].NumY;

    for (i = 0; i < 2; i++)
    {
        u16 NumTotal = ae_handle->strAEStat.strWins[i].NumX * ae_handle->strAEStat.strWins[i].NumY;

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

        ae_handle->strAEStat.strWins[i].pBlockCnt = (MS_U32 *)CamOsMemCalloc(NumTotal, sizeof(MS_U32));
        ae_handle->strAEStat.strWins[i].pLumYSum = (MS_U32 *)CamOsMemCalloc(NumTotal, sizeof(MS_U32));
        ae_handle->strAEStat.strWins[i].pLumYx10 = (MS_U32 *)CamOsMemCalloc(NumTotal, sizeof(MS_U32));
        ae_handle->strAEStat.strWins[i].pSortedLumYx10 = (MS_U32 *)CamOsMemCalloc(NumTotal, sizeof(MS_U32));
    }

    ae_handle->pAE_SetNthWin(ae_handle, 0, win0);
    ae_handle->pAE_SetNthWin(ae_handle, 1, win1);

    ae_handle->strPlainLongExpo.u4ISPGain =
        ((((ae_handle->strPlainLongExpo.u2MinISPGain > 1024) ? ae_handle->strPlainLongExpo.u2MinISPGain : 1024) >
          ae_handle->strPlainLongExpo.u4HWISPMaxGain) ?
         ae_handle->strPlainLongExpo.u4HWISPMaxGain :
         ((ae_handle->strPlainLongExpo.u2MinISPGain > 1024) ? ae_handle->strPlainLongExpo.u2MinISPGain : 1024));

    ae_handle->strPlainLongExpo.u4SensorGain =
        ((((ae_handle->strPlainLongExpo.u2HWSensorMinGain > 1024) ? ae_handle->strPlainLongExpo.u2HWSensorMinGain : 1024) >
          ae_handle->strPlainLongExpo.u4HWSensorMaxGain) ?
         ae_handle->strPlainLongExpo.u4HWSensorMaxGain :
         ((ae_handle->strPlainLongExpo.u2HWSensorMinGain > 1024) ? ae_handle->strPlainLongExpo.u2HWSensorMinGain : 1024));

    ae_handle->strPlainLongExpo.u4SensorUSec =
        ((((ae_handle->strPlainLongExpo.u2HWSensorMinUS > 300) ? ae_handle->strPlainLongExpo.u2HWSensorMinUS : 300) >
          ae_handle->strPlainLongExpo.u4HWSensorMaxUS) ?
         ae_handle->strPlainLongExpo.u4HWSensorMaxUS :
         ((ae_handle->strPlainLongExpo.u2HWSensorMinUS > 300) ? ae_handle->strPlainLongExpo.u2HWSensorMinUS : 300));

    ae_handle->strPlainShortExpo.u4ISPGain =
        ((((ae_handle->strPlainShortExpo.u2MinISPGain > 1024) ? ae_handle->strPlainShortExpo.u2MinISPGain : 1024) >
          ae_handle->strPlainShortExpo.u4HWISPMaxGain) ?
         ae_handle->strPlainShortExpo.u4HWISPMaxGain :
         ((ae_handle->strPlainShortExpo.u2MinISPGain > 1024) ? ae_handle->strPlainShortExpo.u2MinISPGain : 1024));

    ae_handle->strPlainShortExpo.u4SensorGain =
        ((((ae_handle->strPlainShortExpo.u2HWSensorMinGain > 1024) ? ae_handle->strPlainShortExpo.u2HWSensorMinGain : 1024) >
          ae_handle->strPlainShortExpo.u4HWSensorMaxGain) ?
         ae_handle->strPlainShortExpo.u4HWSensorMaxGain :
         ((ae_handle->strPlainShortExpo.u2HWSensorMinGain > 1024) ? ae_handle->strPlainShortExpo.u2HWSensorMinGain : 1024));

    ae_handle->strPlainShortExpo.u4SensorUSec =
        ((((ae_handle->strPlainShortExpo.u2HWSensorMinUS > 30) ? ae_handle->strPlainShortExpo.u2HWSensorMinUS : 30) >
          ae_handle->strPlainShortExpo.u4HWSensorMaxUS) ?
         ae_handle->strPlainShortExpo.u4HWSensorMaxUS :
         ((ae_handle->strPlainShortExpo.u2HWSensorMinUS > 30) ? ae_handle->strPlainShortExpo.u2HWSensorMinUS : 30));

    ae_handle->AeOutputParameter->Change = 1;
    ae_handle->AeOutputParameter->IspGain = ae_handle->strPlainLongExpo.u4ISPGain;
    ae_handle->AeOutputParameter->SensorGain = ae_handle->strPlainLongExpo.u4SensorGain;
    ae_handle->AeOutputParameter->Shutter = ae_handle->strPlainLongExpo.u4SensorUSec;
    ae_handle->AeOutputParameter->IspGainHDR = ae_handle->strPlainShortExpo.u4ISPGain;
    ae_handle->AeOutputParameter->SensorGainHDR = ae_handle->strPlainShortExpo.u4SensorGain;
    ae_handle->AeOutputParameter->ShutterHDR = ae_handle->strPlainShortExpo.u4SensorUSec;
    ae_handle->AeOutputParameter->i4BVx16384 = ae_handle->i4CurBV;
    ae_handle->AeOutputParameter->CurYx10 = ae_handle->u4CurYx10[0][ae_handle->uCurYSyncIdx];
    ae_handle->AeOutputParameter->AvgYx10 = ae_handle->u4AvgYx10[0];
    ae_handle->AeOutputParameter->SceneTargetx10 = ae_handle->u4SceneTargetx10;
    ae_handle->AeOutputParameter->IsStable = ae_handle->bStable;
    ae_handle->AeOutputParameter->HistMaxY = ae_handle->uRGBHistMaxY;
    ae_handle->AeOutputParameter->AeHdr_Num_BV[0] = ae_handle->strAeHdrLut.u2NumOfPoints;
    for (i = 1; i < 17; i++)
    {
        ae_handle->AeOutputParameter->AeHdr_Num_BV[i] = ae_handle->strAeHdrLut.i4X[i - 1];
    }

    return ae_handle;
}

MS_S32 AE_CombineMultiDevice(cam_ae_handle_t *handle)
{
    AeInput_t *pInput = handle->AeInputParameter;
    MS_U32 u4Num, x, y, i, u4Sum, u4Col;
    MS_U8 uRow[8 * 32];

    if (pInput->Size < sizeof(AeInput_t))
        return 0;

    u4Num = pInput->nDevNum;
    if ((u4Num < 2) || (u4Num > 8) || !pInput->avgs || (pInput->AvgBlkX > 32))
        return 0;

    for (y = 0; y < pInput->AvgBlkY; y++)
    {
        for (x = 0; x < pInput->AvgBlkX * u4Num; x++)
        {
            u4Col = y * pInput->AvgBlkX + x % pInput->AvgBlkX;
            uRow[x] = ((ISPAESample_t *)((MS_U8 *)&pInput->avgs[u4Col] + x / pInput->AvgBlkX * pInput->nDevStride))->y;
        }

        for (x = 0; x < pInput->AvgBlkX; x++)
        {
            for (i = 0, u4Sum = 0; i < u4Num; i++)
                u4Sum += uRow[x * u4Num + i];
            pInput->avgs[y * pInput->AvgBlkX + x].y = u4Sum / u4Num;
        }
    }

    return 0;
}

MS_S32 DoAe(AeHandle _handle, AeInput_t *input_param, AeOutput_t *output_param)
{
    AE_WIN win[2];
    MS_S32 rc;
    MS_CAM_BOOL bEnableAE;
    MS_U8 i;
    MS_U32 u4IRGain;
    MS_U64 nRemainder = 0;
    cam_ae_handle_t *handle = (cam_ae_handle_t *)_handle;

    handle->AeInputParameter = input_param;
    handle->AeOutputParameter = output_param;
    AE_CombineMultiDevice(handle);

    if (handle->strRgbirParam.bEnable && (handle->eExpMode != AE_MODE_M))
    {
        input_param->IspGain = CAM_OS_MAX((input_param->IspGain * handle->strRgbirParam.u2IRFeedBakckRatio + 5000) / 10000, 1024);
        input_param->IspGainHDR = CAM_OS_MAX((input_param->IspGainHDR * handle->strRgbirParam.u2IRFeedBakckRatio + 5000) / 10000, 1024);
    }

    if (input_param->AvgBlkX != 32 || input_param->AvgBlkY != 32)
    {
        win[0].u4RatioX = 1024;
        win[0].u4RatioY = 1024;
        win[0].i4CenterOffsetX = 0;
        win[0].i4CenterOffsetY = 0;
        win[0].u2NumX = handle->strAEStat.strWins[0].NumX;
        win[0].u2NumY = handle->strAEStat.strWins[0].NumY;

        if (handle->strRgbirParam.bEnable)
        {
            win[1].u4RatioX = 1024;
            win[1].u4RatioY = 1024;
            win[1].i4CenterOffsetX = 0;
            win[1].i4CenterOffsetY = 0;
            win[1].u2NumX = handle->strAEStat.strWins[0].NumX;
            win[1].u2NumY = handle->strAEStat.strWins[0].NumY;
        }
        else
        {
            win[1].u4RatioX = 409;
            win[1].u4RatioY = 409;
            win[1].i4CenterOffsetX = 0;
            win[1].i4CenterOffsetY = 0;
            win[1].u2NumX = handle->strAEStat.strWins[1].NumX;
            win[1].u2NumY = handle->strAEStat.strWins[1].NumY;
        }

        handle->pAE_SetNthWin(handle, 0, win[0]);
        handle->pAE_SetNthWin(handle, 1, win[1]);
    }

    handle->strPlainLongExpo.u4ISPGain = handle->AeInputParameter->IspGain;
    handle->strPlainLongExpo.u4SensorGain = handle->AeInputParameter->SensorGain;
    handle->strPlainLongExpo.u4SensorUSec = handle->AeInputParameter->Shutter;
    handle->strPlainLongExpo.u2Fnx10 = handle->AeInputParameter->FNx10;
    handle->strPlainShortExpo.u4ISPGain = handle->AeInputParameter->IspGainHDR;
    handle->strPlainShortExpo.u4SensorGain = handle->AeInputParameter->SensorGainHDR;
    handle->strPlainShortExpo.u4SensorUSec = handle->AeInputParameter->ShutterHDR;
    handle->strPlainShortExpo.u2Fnx10 = handle->AeInputParameter->FNx10;

    handle->strPlainLongExpo.u4PrevSensorGain = handle->AeInputParameter->SensorGain;
    handle->strPlainLongExpo.u4PrevISPGain = handle->AeInputParameter->IspGain;
    handle->strPlainLongExpo.u4PrevSensorUSec = handle->AeInputParameter->Shutter;
    handle->strPlainLongExpo.u2PrevFnx10 = (handle->AeInputParameter->FNx10 < 10) ? 10 : handle->AeInputParameter->FNx10;
    handle->strPlainLongExpo.u8PrevTotalEnergy = CamOsMathDivU64((MS_U64)handle->AeInputParameter->SensorGain * handle->AeInputParameter->IspGain
                                                                 * handle->AeInputParameter->Shutter,
                                                                 (MS_U64)handle->AeInputParameter->FNx10 * handle->AeInputParameter->FNx10,
                                                                 &nRemainder);

    handle->strPlainShortExpo.u4PrevSensorGain = handle->AeInputParameter->SensorGainHDR;
    handle->strPlainShortExpo.u4PrevISPGain = handle->AeInputParameter->IspGainHDR;
    handle->strPlainShortExpo.u4PrevSensorUSec = handle->AeInputParameter->ShutterHDR;
    handle->strPlainShortExpo.u2PrevFnx10 = (handle->AeInputParameter->FNx10 < 10) ? 10 : handle->AeInputParameter->FNx10;
    handle->strPlainShortExpo.u8PrevTotalEnergy = CamOsMathDivU64((MS_U64)handle->AeInputParameter->SensorGainHDR * handle->AeInputParameter->IspGainHDR
                                                                  * handle->AeInputParameter->ShutterHDR,
                                                                  (MS_U64)handle->AeInputParameter->FNx10 * handle->AeInputParameter->FNx10,
                                                                  &nRemainder);

    handle->u4CurFPS = (handle->AeInputParameter->CurFPS >= 3000) ? handle->AeInputParameter->CurFPS
                                                                 : handle->AeInputParameter->CurFPS * 1000;

    bEnableAE = handle->AeInputParameter->tAEDebug->AE_DEBUG_ENABLE_AE;
    handle->u2DbgLevel = handle->AeInputParameter->tAEDebug->AE_DEBUG_LEVEL;

    if (ae_soft_start && (handle->SyncFrameCnt == 0))
        AE_InitBV(handle);

    AE_ProcessAPI(handle);

    if (handle->strFlickerEx.strParam.bEnable == MS_FALSE)
    {
        if (handle->eFlickerMode == AE_FLICKER_AUTO)
            handle->bAutoFlickerFrequencyDetection = MS_TRUE;

        if (handle->bAutoFlickerFrequencyDetection)
        {
            if (handle->u4DebandFPS == 0)
            {
                CamOsPrintf("[%s] Frame Counts = %6d, FPS - (Current,Deband) = (%6d,%6d)\n", __FUNCTION__, handle->SyncFrameCnt, handle->u4CurFPS, handle->u4DebandFPS);
                if (handle->u4CurFPS > 55000)
                    handle->u4DebandFPS = 55000;
                else if (handle->u4CurFPS > 27500)
                    handle->u4DebandFPS = 27500;
                else if (handle->u4CurFPS > 13750)
                    handle->u4DebandFPS = 13750;
            }
            handle->bOneShot = MS_TRUE;
            AE_FlickerFrequencyDetect(handle);
        }

        handle->strFlickerEx.bScoreEffective = 0;
        handle->strFlickerEx.u2Score = 50;
    }
    else
    {
        handle->strFlickerEx.bShowMessage = (handle->u2DbgLevel >> 8) & 0x1;
        AE_FlickerFrequencyDetect_RunTimeMode(handle);
    }

    if ((handle->strFlickerEx.strParam.bEnable != MS_FALSE) || (handle->bAutoFlickerFrequencyDetection == MS_FALSE))
    {
        if (!ae_soft_start)
            handle->bOneShot = MS_FALSE;
        handle->u4DebandFPS = 0;
    }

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
            if (bEnableAE == MS_TRUE)
                handle->pAE_ProcessAE(handle);
            handle->bAECalDone = MS_TRUE;
            break;
        case AE_SM_RESUME:
            handle->state = AE_SM_CAL;
            break;
        default:
            break;
    }

    handle->SyncFrameCnt++;

    if (handle->AeInputParameter->HDRMode == 0)
    {
        handle->strPlainShortExpo.u4ISPGain = handle->strPlainLongExpo.u4ISPGain;
        handle->strPlainShortExpo.u4SensorGain = handle->strPlainLongExpo.u4SensorGain;
        handle->strPlainShortExpo.u4SensorUSec = handle->strPlainLongExpo.u4SensorUSec;
    }

    handle->AeOutputParameter->Change = (handle->pAE_isConverged(handle) == MS_FALSE) ? 1 : (handle->bForceReCal != MS_FALSE);
    handle->AeOutputParameter->IspGain = handle->strPlainLongExpo.u4ISPGain;
    handle->AeOutputParameter->SensorGain = handle->strPlainLongExpo.u4SensorGain;
    handle->AeOutputParameter->Shutter = handle->strPlainLongExpo.u4SensorUSec;
    handle->AeOutputParameter->FNx10 = handle->strPlainLongExpo.u2Fnx10;
    handle->AeOutputParameter->IspGainHDR = handle->strPlainShortExpo.u4ISPGain;
    handle->AeOutputParameter->SensorGainHDR = handle->strPlainShortExpo.u4SensorGain;
    handle->AeOutputParameter->ShutterHDR = handle->strPlainShortExpo.u4SensorUSec;
    if (handle->strRgbirParam.bEnable && (handle->eExpMode != AE_MODE_M))
    {
        u4IRGain = AE_CalNewDGainWithIR(handle, 1024);
        handle->AeOutputParameter->IspGain = (handle->AeOutputParameter->IspGain * u4IRGain + 512) >> 10;
        handle->AeOutputParameter->IspGainHDR = (handle->AeOutputParameter->IspGainHDR * u4IRGain + 512) >> 10;
    }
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

    handle->AeOutputParameter->AeHdr_Num_BV[0] = handle->strAeHdrLut.u2NumOfPoints;
    for (i = 1; i < 17; i++)
    {
        handle->AeOutputParameter->AeHdr_Num_BV[i] = handle->strAeHdrLut.i4X[i - 1];
    }

    if (handle->AeInputParameter->HDRMode == 0)
    {
        if (handle->u2DbgLevel & 0x40)
        {
            CamOsPrintf("DoAE --> Change  : %6u,    CurYx10 : %6u, CurY1x10 : %6u   , Targetx10 : %6u, u4BVx16384 : %6d\n"
                        "         IspGain : %6u, SensorGain : %6u, Shutter  : %6u us, Step      : %6u ns\n\n",
                        handle->AeOutputParameter->Change, handle->AeOutputParameter->CurYx10, handle->AeOutputParameter->CurY1x10,
                        handle->AeOutputParameter->SceneTargetx10, handle->AeOutputParameter->i4BVx16384,
                        handle->AeOutputParameter->IspGain, handle->AeOutputParameter->SensorGain, handle->AeOutputParameter->Shutter,
                        handle->strPlainLongExpo.u4HWSensorShutterStepNS);
        }
    }
    else
    {
        if (handle->u2DbgLevel & 0x40)
        {
            CamOsPrintf("DoAE --> Change      : %6u,    CurYx10     : %6u, CurY1x10    : %6u   , Targetx10 : %6u, u4BVx16384 : %6d\n"
                        "         IspGain     : %6u, SensorGain     : %6u, Shutter     : %6u us, Step      : %6u ns\n"
                        "         IspGain_HDR : %6u, SensorGain_HDR : %6u, Shutter_HDR : %6u us, Step_HDR  : %6u ns\n\n",
                        handle->AeOutputParameter->Change, handle->AeOutputParameter->CurYx10, handle->AeOutputParameter->CurY1x10,
                        handle->AeOutputParameter->SceneTargetx10, handle->AeOutputParameter->i4BVx16384,
                        handle->AeOutputParameter->IspGain, handle->AeOutputParameter->SensorGain, handle->AeOutputParameter->Shutter,
                        handle->strPlainLongExpo.u4HWSensorShutterStepNS,
                        handle->AeOutputParameter->IspGainHDR, handle->AeOutputParameter->SensorGainHDR, handle->AeOutputParameter->ShutterHDR,
                        handle->strPlainShortExpo.u4HWSensorShutterStepNS);
        }
    }

    handle->bForceReCal = MS_FALSE;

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

static void AE_GetLumaWgtLut(AE_LUMA_WGT_PARAM *pParam, MS_U16 u2SatCnt, MS_U16 u2BlockNum, INTP_LUT *pstrLut)
{
    MS_S32 i4Strength, i4Weight;
    MS_U16 i;

    if (u2SatCnt == 0)
        u2SatCnt = 1;
    else if (u2SatCnt > u2BlockNum - 1)
        u2SatCnt = u2BlockNum - 1;

    i4Strength = Interp_LUT(pParam->strWeightSatCnt, u2SatCnt);

    *pstrLut = pParam->strWeightLuma;
    for (i = 0; i < pstrLut->u2NumOfPoints; i++)
    {
        i4Weight = (i4Strength * (pstrLut->i4Y[i] - 256) + 65536) >> 8;
        pstrLut->i4Y[i] = (i4Weight < 1) ? 1 : ((i4Weight > 256) ? 256 : i4Weight);
    }
}

static MS_S32 pAE_CalLumY(cam_ae_handle_t *handle)
{
    MS_U8 WinIdx, i, j;
    MS_U16 SW_H, SW_W, idx;
    AE_HIST_SPEC strHistSpec;

    memset(&strHistSpec, 0, sizeof(AE_HIST_SPEC));

    for (WinIdx = 0; WinIdx < 2; WinIdx++)
    {
        memset(handle->strAEStat.strWins[WinIdx].pBlockCnt, 0, handle->strAEStat.strWins[WinIdx].NumX * handle->strAEStat.strWins[WinIdx].NumY * sizeof(MS_U32));
        memset(handle->strAEStat.strWins[WinIdx].pLumYSum, 0, handle->strAEStat.strWins[WinIdx].NumX * handle->strAEStat.strWins[WinIdx].NumY * sizeof(MS_U32));

        if (handle->AeInputParameter->avgs1 == NULL)
            break;
    }

    memset(handle->strAEStat.u2Hist[1], 0, sizeof(handle->strAEStat.u2Hist[1]));
    for (i = 0; i < 128; i++)
    {
        handle->strAEStat.u2Hist[1][i] = handle->AeInputParameter->hist1->u2HistY[i];
    }

    if (handle->AeInputParameter->histIR != NULL)
    {
        for (idx = 0; idx < 256; idx++)
        {
            handle->strAEStat.u2IRHist[idx] = handle->AeInputParameter->histIR->u2IRHist[idx];
            if (handle->u2DbgLevel & 0x400)
                CamOsPrintf("[%s] IR Hist[%3d] = %5d\n", __FUNCTION__, idx, handle->AeInputParameter->histIR->u2IRHist[idx]);
        }
    }
    else
    {
        memset(handle->strAEStat.u2IRHist, 0, sizeof(handle->strAEStat.u2IRHist));
    }

    AE_FindHistInfo(handle);
    if (handle->strRgbirParam.bEnable)
    {
        AE_FindIRHistInfo(handle);
    }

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
        MS_U16 u2LumaWgt, u2SatCnt;
        MS_U64 u8WeightSum, u8LumaSum;
        INTP_LUT strWeightLuma;

        u8WeightSum = 0;
        u8LumaSum = 0;
        u2SatCnt = 0;
        handle->strAEStat.strWins[WinIdx].u4WghtYx10 = 0;
        handle->strAEStat.strWins[WinIdx].u4AvgYx10 = 0;
        NumX = handle->strAEStat.strWins[WinIdx].NumX;
        NumY = handle->strAEStat.strWins[WinIdx].NumY;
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
                    if (u2Yx10 > handle->strLumaWgt.u2SatCntThd)
                        u2SatCnt++;
                    handle->strAEStat.strWins[WinIdx].u4AvgYx10 += u2Yx10;
                    handle->strAEStat.strWins[WinIdx].pLumYx10[u2UserWinBlockIdx] = u2Yx10;
                }
            }
        }

        if (handle->strLumaWgt.bEnable)
            AE_GetLumaWgtLut(&handle->strLumaWgt, u2SatCnt, NumX * NumY, &strWeightLuma);

        for (SW_H = 0; SW_H < NumY; SW_H++)
        {
            for (SW_W = 0; SW_W < NumX; SW_W++)
            {
                u2UserWinBlockIdx = SW_H * NumX + SW_W;

                if (WinIdx == 0)
                    uWeight = handle->uWghts[handle->strAEStat.eWinWght][SW_H * 32 + SW_W];
                else
                    uWeight = 1;

                u2Yx10 = handle->strAEStat.strWins[WinIdx].pLumYx10[u2UserWinBlockIdx];
                u2LumaWgt = handle->strLumaWgt.bEnable ? Interp_LUT(strWeightLuma, u2Yx10) : 1;
                u8WeightSum += (MS_U32)u2LumaWgt * uWeight;

                if (handle->strAEStat.strWins[WinIdx].pBlockCnt[u2UserWinBlockIdx])
                    u8LumaSum += (MS_U32)u2LumaWgt * uWeight * u2Yx10;
            }
        }

        if (u8WeightSum)
            handle->strAEStat.strWins[WinIdx].u4WghtYx10 = (MS_U32)((u8LumaSum + (u8WeightSum >> 1)) / u8WeightSum);

        if ((NumX * NumY) != 0)
        {
            handle->strAEStat.strWins[WinIdx].u4AvgYx10 =
                (handle->strAEStat.strWins[WinIdx].u4AvgYx10 + ((NumX * NumY) >> 1)) / (NumX * NumY);
        }

        qsort(handle->strAEStat.strWins[WinIdx].pSortedLumYx10, NumX * NumY, sizeof(MS_U32), compare);

        if (handle->AeInputParameter->avgs1 == NULL)
            break;
    }

    handle->uCurYSyncIdx = 0;
    handle->u4CurYx10[0][handle->uCurYSyncIdx] = handle->strAEStat.strWins[0].u4WghtYx10;
    handle->u4AvgYx10[0] = handle->strAEStat.strWins[0].u4AvgYx10;
    handle->u4CurYx10[1][handle->uCurYSyncIdx] = handle->strAEStat.strWins[1].u4WghtYx10;
    handle->u4AvgYx10[1] = handle->strAEStat.strWins[1].u4AvgYx10;

    if (handle->strRgbirParam.bEnable)
    {
        strHistSpec.pHist = handle->strAEStat.u2IRHist;
        strHistSpec.u4TotalPixelCnt = handle->strAEStat.u4IRHistTotalPixel;
        strHistSpec.u4OutputBins = 256;
        strHistSpec.u4InputBins = 256;
        strHistSpec.eHistOp = AE_HIST_OP_ACC_PCENT;
        strHistSpec.eStartPoint = AE_TONE_BRIGHT;
        strHistSpec.bSkip = MS_FALSE;
        strHistSpec.u4TotalPcentx10 = 1000;
        handle->pAE_CalHistogram(handle, &strHistSpec);
        handle->strRgbirParam.u2IRAvg = strHistSpec.u4AvgYx10;
        handle->strRgbirParam.u2IRIdx = ((handle->strRgbirParam.u2IRAvg * 10000 - handle->strRgbirParam.i4K1_Of_IR_Index_x10000) < 0
                                             ? -(handle->strRgbirParam.u2IRAvg * 10000 - handle->strRgbirParam.i4K1_Of_IR_Index_x10000)
                                             : (handle->strRgbirParam.u2IRAvg * 10000 - handle->strRgbirParam.i4K1_Of_IR_Index_x10000)) /
                                        handle->strRgbirParam.u2IRFeedBakckRatio;

        strHistSpec.u4TotalPcentx10 = 10;
        handle->pAE_CalHistogram(handle, &strHistSpec);
        handle->strRgbirParam.u2HistIRTop = strHistSpec.u4AvgYx10;

        strHistSpec.pHist = handle->strAEStat.u2Hist[1];
        strHistSpec.u4TotalPixelCnt = handle->strAEStat.u4HistTotalPixel[1];
        strHistSpec.u4OutputBins = 256;
        strHistSpec.u4InputBins = 128;
        strHistSpec.eHistOp = AE_HIST_OP_ACC_PCENT;
        strHistSpec.eStartPoint = AE_TONE_BRIGHT;
        strHistSpec.bSkip = MS_FALSE;
        strHistSpec.u4TotalPcentx10 = 10;
        handle->pAE_CalHistogram(handle, &strHistSpec);
        handle->strRgbirParam.u2HistYTop = (strHistSpec.u4AvgYx10 << 10) / handle->strPlainLongExpo.u4ISPGain;
    }
    else
    {
        handle->strRgbirParam.u2IRIdx = 0;
        handle->strRgbirParam.u2IRAvg = 0;
        handle->strRgbirParam.u2HistIRTop = 0;
        handle->strRgbirParam.u2HistYTop = 0;
    }

    return 0;
}

MS_S32 pAE_GetBV(cam_ae_handle_t *handle)
{
    MS_S32 i4StdTV = handle->strApexCurExpo.i4TVxBASE;
    MS_S32 i4StdSV = handle->strApexCurExpo.i4SSVxBASE + handle->strApexCurExpo.i4DSVxBASE;
    MS_S32 i4StdAV = handle->strApexCurExpo.i4AVxBASE;

    MS_S32 i4YEvDiff = (MS_S32)(log2((handle->u4AvgYx10[0] > 1) ? handle->u4AvgYx10[0] : 1) * 16384 - log2(470) * 16384);

    MS_S32 i4AVDiff;

    MS_S32 i4StdBVxBASE = i4StdTV + i4StdAV - i4StdSV + i4YEvDiff;

    if (handle->strDNDetection.strParam.bEnable == MS_TRUE)
    {
        if (i4StdBVxBASE < handle->strDNDetection.strParam.s4D2N_BvThd)
            handle->strDNDetection.strInfo.bDay2Night = MS_TRUE;
        else
            handle->strDNDetection.strInfo.bDay2Night = MS_FALSE;
    }
    else
    {
        handle->strDNDetection.strInfo.bDay2Night = MS_FALSE;
    }

    return i4StdBVxBASE;
}

inline MS_U32 pAE_GetLV(cam_ae_handle_t *handle)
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

        if (handle->bOneShot)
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

    if (handle->pAE_CheckTimeBuffer(handle) == MS_TRUE)
    {
        if (handle->pAE_isConverged(handle) && !handle->bForceReCal)
        {
            handle->strApexPreExpo = handle->strApexCurExpo;

            handle->strAETimeBuffer.u4StableY = handle->u4CurYx10[0][handle->uCurYSyncIdx];
            handle->strAETimeBuffer.u4UnStableCount = 0;

            if (handle->bConverged == 0)
            {
                handle->bConverged = MS_TRUE;
                handle->u4StableCnt = 0;
            }
            else
            {
                if ((handle->u4StableCnt % handle->strStabilizer.strInfo.u2LocalCntThr) == 2)
                {
                    memcpy(handle->strStabilizer.strInfo.strRefAEStatis, handle->AeInputParameter->avgs,
                           handle->AeInputParameter->AvgBlkX * handle->AeInputParameter->AvgBlkY * sizeof(ISP_AE_AVGS));
                }
                handle->u4StableCnt++;
            }
            handle->bOneShot = MS_FALSE;
        }
        else
        {
            if (handle->SyncFrameCnt && (handle->u2DbgLevel & 0x2))
            {
                CamOsPrintf("[%20s][%4d]  Cur : TV/SSV/DSV/AV/BV = %6d/%6d/%6d/%6d/%7d, ST/SG/DG/AV = %6d/%6d/%6d/%3d\n",
                            __FUNCTION__, 1541,
                            handle->strApexCurExpo.i4TVxBASE, handle->strApexCurExpo.i4SSVxBASE, handle->strApexCurExpo.i4DSVxBASE,
                            handle->strApexCurExpo.i4AVxBASE, handle->strApexCurExpo.i4BVxBASE,
                            handle->strPlainLongExpo.u4SensorUSec, handle->strPlainLongExpo.u4SensorGain,
                            handle->strPlainLongExpo.u4ISPGain, handle->strPlainLongExpo.u2Fnx10);
            }

            handle->pAE_CalPvExpo(handle);
            handle->pAE_SetExposure(handle, &handle->strNextLongExpo, &handle->strPlainLongExpo);
            if (handle->AeInputParameter->HDRMode)
            {
                handle->pAE_CalPvExpoShort(handle);
                if (handle->eExpMode != AE_MODE_M && handle->AeInputParameter->HDRMode == 2)
                {
                    handle->strPlainShortExpo.u4SensorGain = handle->strPlainLongExpo.u4SensorGain;
                    handle->strPlainShortExpo.u4ISPGain = handle->strPlainLongExpo.u4ISPGain;
                    handle->strPlainShortExpo.u4SensorUSec = (handle->strPlainLongExpo.u4SensorUSec << 10) /
                                                             Interp_LUT(handle->strAeHdrLut, handle->strPlainLongExpo.u4TotalGain);
                }
                handle->pAE_SetExposure(handle, &handle->strNextShortExpo, &handle->strPlainShortExpo);
            }

            if (handle->SyncFrameCnt && (handle->u2DbgLevel & 0x2))
            {
                CamOsPrintf("[%20s][%4d] Next : TV / SSV / DSV / AV / BV = %6d / %6d / %6d / %6d / %8d\n"
                            "%35s ST /  SG /  DG / AV      = %6d / %6d / %6d / %6d\n\n",
                            __FUNCTION__, 1570,
                            handle->strNextLongExpo.i4TVxBASE, handle->strNextLongExpo.i4SSVxBASE, handle->strNextLongExpo.i4DSVxBASE,
                            handle->strNextLongExpo.i4AVxBASE, handle->strNextLongExpo.i4BVxBASE, " ",
                            handle->strPlainLongExpo.u4SensorUSec, handle->strPlainLongExpo.u4SensorGain,
                            handle->strPlainLongExpo.u4ISPGain, handle->strPlainLongExpo.u2Fnx10);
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

    strHistSpec->pHist = handle->strAEStat.u2Hist[1];
    strHistSpec->u4TotalPixelCnt = handle->strAEStat.u4HistTotalPixel[1];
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
    strHistSpec->u4InputBins = 128;
    strHistSpec->u4OutputBins = 256;
    strHistSpec->eHistOp = AE_HIST_OP_ACC_PCENT;
    strHistSpec->eStartPoint = AE_TONE_DARK;
    strHistSpec->bSkip = MS_FALSE;
    strHistSpec->u4TotalPcentx10 = Interp_LUT(handle->strStrategyEx.strParam.strDTPercentx10, handle->i4CurBV);

    handle->pAE_CalHistogram(handle, strHistSpec);
    handle->strStrategyEx.strInfo.u2DTYx10 = strHistSpec->u4AvgYx10;
    handle->strStrategyEx.uCurDTThdY = strHistSpec->u4FinalBin;

    return 0;
}

static MS_U32 pAE_StrategyEX_GetCntPcntx10(cam_ae_handle_t *handle)
{
    MS_U16 *pHist = handle->strHistSpec.pHist;
    MS_U32 BTCntPcntx10 = 0, DTCntPcntx10 = 0;
    MS_U32 u4TotalCnt = CAM_OS_MAX(handle->strAEStat.u4HistTotalPixel[1], 1);
    MS_U64 nRemainder = 0;
    MS_S16 i;
    MS_U16 u2BTThdY = Interp_LUT(handle->strStrategyEx.strParam.strBTThdY, handle->i4CurBV);
    MS_U16 u2DTThdY = Interp_LUT(handle->strStrategyEx.strParam.strDTThdY, handle->i4CurBV);

    u2BTThdY = u2BTThdY >> 1;
    u2DTThdY = u2DTThdY >> 1;

    for (i = 127; i >= u2BTThdY; i--)
    {
        BTCntPcntx10 += pHist[i];
    }
    handle->strStrategyEx.strInfo.u2BTCntPcntx10 = CamOsMathDivU64((MS_U64)BTCntPcntx10 * 1000, u4TotalCnt, &nRemainder);

    for (i = 0; i <= u2DTThdY; i++)
    {
        DTCntPcntx10 += pHist[i];
    }
    handle->strStrategyEx.strInfo.u2DTCntPcntx10 = CamOsMathDivU64((MS_U64)DTCntPcntx10 * 1000, u4TotalCnt, &nRemainder);

    if (handle->u2DbgLevel & 0x800)
    {
        CamOsPrintf("[BTThdY, BTCntPcntx10, DTThdY, DTCntPcntx10] = [%lu, %lu, %lu, %lu]\n",
                    u2BTThdY, handle->strStrategyEx.strInfo.u2BTCntPcntx10, u2DTThdY, handle->strStrategyEx.strInfo.u2DTCntPcntx10);
    }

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
            CamOsPrintf("[GMRatio, SceneTarget, Target, MaxUp, MaxDown] = [%lu, %lu, %lu, %lu, %lu]\n",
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
    MS_U32 u4BTSceneTargetx10, u4DTSceneTargetx10;
    MS_U32 u4CurBTYx10, u4CurDTYx10, uCurBTThdY, uCurDTThdY;
    MS_U16 u2BTThdY = Interp_LUT(handle->strStrategyEx.strParam.strBTThdY, handle->i4CurBV);
    MS_U16 u2DTThdY = Interp_LUT(handle->strStrategyEx.strParam.strDTThdY, handle->i4CurBV);
    MS_U16 u2BTTargetx10 = Interp_LUT(handle->strStrategyEx.strParam.strBTTargetx10, handle->i4CurBV);
    MS_U16 u2DTTargetx10 = Interp_LUT(handle->strStrategyEx.strParam.strDTTargetx10, handle->i4CurBV);
    MS_S32 i4OffsetUpper = Interp_LUT(handle->strStrategyEx.strParam.strUpperBound, handle->i4CurBV);
    MS_S32 i4OffsetLower = Interp_LUT(handle->strStrategyEx.strParam.strLowerBound, handle->i4CurBV);

    handle->strStrategyEx.strInfo.u2UpperLimitTargetx10 = ((MS_S32)handle->u4Targetx10 + i4OffsetUpper >= 2550) ? 2550 : (handle->u4Targetx10 + i4OffsetUpper);
    handle->strStrategyEx.strInfo.u2LowerLimitTargetx10 = ((MS_S32)handle->u4Targetx10 - i4OffsetLower < 10) ? 10 : (handle->u4Targetx10 - i4OffsetLower);

    handle->pAE_StrategyEX_GetToneY(handle);
    u4CurBTYx10 = (handle->strStrategyEx.strInfo.u2BTYx10 < 10) ? 10 : handle->strStrategyEx.strInfo.u2BTYx10;
    u4CurDTYx10 = (handle->strStrategyEx.strInfo.u2DTYx10 < 10) ? 10 : handle->strStrategyEx.strInfo.u2DTYx10;
    uCurBTThdY = (handle->strStrategyEx.uCurBTThdY < 1) ? 1 : handle->strStrategyEx.uCurBTThdY;
    uCurDTThdY = (handle->strStrategyEx.uCurDTThdY < 1) ? 1 : handle->strStrategyEx.uCurDTThdY;

    handle->pAE_StrategyEX_GetCntPcntx10(handle);

    if (handle->strStrategyEx.strParam.eMode == AE_STGY_MODE_TARGET)
    {
        u4BTSceneTargetx10 = (handle->u4CurYx10[0][handle->uCurYSyncIdx] * u2BTTargetx10 + (u4CurBTYx10 >> 1)) / u4CurBTYx10;
        u4DTSceneTargetx10 = (handle->u4CurYx10[0][handle->uCurYSyncIdx] * u2DTTargetx10 + (u4CurDTYx10 >> 1)) / u4CurDTYx10;
    }
    else
    {
        u4BTSceneTargetx10 = (handle->u4CurYx10[0][handle->uCurYSyncIdx] * u2BTThdY + (uCurBTThdY >> 1)) / uCurBTThdY;
        u4DTSceneTargetx10 = (handle->u4CurYx10[0][handle->uCurYSyncIdx] * u2DTThdY + (uCurDTThdY >> 1)) / uCurDTThdY;
    }

    if (handle->strStrategyEx.strParam.ePriority == AE_STGY_PRIORITY_DARKTONE)
    {
        if (u4DTSceneTargetx10 < handle->u4Targetx10)
        {
            if (u4BTSceneTargetx10 < u4DTSceneTargetx10)
                handle->u4SceneTargetx10 = u4DTSceneTargetx10;
            else
                handle->u4SceneTargetx10 = (u4BTSceneTargetx10 > handle->u4Targetx10) ? handle->u4Targetx10 : u4BTSceneTargetx10;
        }
        else
        {
            handle->u4SceneTargetx10 = u4DTSceneTargetx10;
        }
    }
    else
    {
        if (u4BTSceneTargetx10 > handle->u4Targetx10)
        {
            if (u4BTSceneTargetx10 < u4DTSceneTargetx10)
                handle->u4SceneTargetx10 = u4BTSceneTargetx10;
            else
                handle->u4SceneTargetx10 = (u4DTSceneTargetx10 < handle->u4Targetx10) ? handle->u4Targetx10 : u4DTSceneTargetx10;
        }
        else
        {
            handle->u4SceneTargetx10 = u4BTSceneTargetx10;
        }
    }

    handle->u4SceneTargetx10 = (handle->u4SceneTargetx10 > handle->strStrategyEx.strInfo.u2UpperLimitTargetx10)
                                   ? handle->strStrategyEx.strInfo.u2UpperLimitTargetx10
                                   : ((handle->u4SceneTargetx10 < handle->strStrategyEx.strInfo.u2LowerLimitTargetx10)
                                          ? handle->strStrategyEx.strInfo.u2LowerLimitTargetx10
                                          : handle->u4SceneTargetx10);

    if (handle->u2DbgLevel & 0x800)
    {
        CamOsPrintf("[FinalTarget, BTtarget, DTtarget] = [%lu, %lu, %lu]\n", handle->u4SceneTargetx10, u4BTSceneTargetx10, u4DTSceneTargetx10);
    }

    return 0;
}

static MS_U32 pAE_GetSceneTarget(cam_ae_handle_t *handle)
{
    MS_U32 u4SceneTargetx10 = handle->u4Targetx10;

    handle->pAE_GetSceneDynamicRange(handle);

    if (handle->strStrategyParam.eStrategy == AE_STGY_AUTO)
    {
        if (handle->strToneBalance.bEnable == MS_TRUE)
        {
            handle->pAE_GetToneBalanceTarget(handle);
            u4SceneTargetx10 = handle->strToneBalance.u4StsFinalTarget;
            if (handle->SyncFrameCnt)
            {
                if (handle->u2DbgLevel & 0x4)
                    CamOsPrintf("================s=================================================================================\n");
                if (handle->u2DbgLevel & 0x4)
                    CamOsPrintf("[%24s] AEMode:%6s, Scene:%d, Stgy:%10s, AvgYx10/CurYx10/SceneTargetx10/Lnty, %4u,%4u,%4u,%4u\n"
                                "%26s BV(LVx10):%6u(%2u), DR:%6u(%5u) %4u(P:%4u)(BlkY:%4u),%4u(P:%4u)(BlkY:%4u)\n"
                                "%26s HistType:%d, Final:%2u\n"
                                "%26s Strength:%4u, Sensitivity:%4u\n",
                                __FUNCTION__,
                                (handle->eExpMode == AE_MODE_A) ? "AUTO" : (handle->eExpMode == AE_MODE_AV) ? "AV" : (handle->eExpMode == AE_MODE_SV) ? "SV" : (handle->eExpMode == AE_MODE_TV) ? "TV" : "MANUAL",
                                handle->eScene,
                                (handle->strStrategyParam.eStrategy == AE_STGY_BRIGHTTONE) ? "BRIGHTTONE" : (handle->strStrategyParam.eStrategy == AE_STGY_DARKTONE) ? "DARKTONE" : "AUTO",
                                handle->u4AvgYx10[0], handle->u4CurYx10[0][handle->uCurYSyncIdx], u4SceneTargetx10, handle->u4LinearityDeltaEV,
                                "", handle->i4CurBV, handle->u4CurLVx10, handle->strSceneDR.u4DR, (handle->strSceneDR.u4DR * 1000) >> 14,
                                handle->strSceneDR.u4StsBTYx10, handle->strSceneDR.u4StsBrightPcent, handle->strSceneDR.u4StsBTBlockYx10,
                                handle->strSceneDR.u4StsDTYx10, handle->strSceneDR.u4StsDarkPcent, handle->strSceneDR.u4StsDTBlockYx10,
                                "", handle->eHistType, handle->strToneBalance.u4StsFinalTarget,
                                "", handle->strToneBalance.u4Strength, handle->strToneBalance.u4Sensitivity);
                if (handle->u2DbgLevel & 0x4)
                    CamOsPrintf("%26s BT, P:%u, BVProb:%u, [BlkWght:%u,BlkY:%u,HistY:%u, WghtY:%u],Tg:%u, Final:%u\n"
                                "%26s MT, HistY:%u,Tg:%u,Final:%u \n"
                                "%26s DT, P:%u,[Wght:%u/BlkY:%u/HistY:%u/WghtY:%u],Tg:%u,Final:%u\n",
                                "", handle->strToneBalance.strBrightTone.u4StsPcent, handle->strToneBalance.u4StsBTBVProb,
                                handle->strToneBalance.u4BTBlockYWeighting, handle->strToneBalance.u4StsBTBlockYx10,
                                handle->strToneBalance.strBrightTone.u4CurYx10, handle->strToneBalance.u4StsBTWghtYx10,
                                handle->strToneBalance.strBrightTone.u4StsTargetx10, handle->strToneBalance.u4StsBTTargetx10,
                                "", handle->strToneBalance.strMidTone.u4CurYx10, handle->strToneBalance.strMidTone.u4StsTargetx10,
                                handle->strToneBalance.u4StsMTTargetx10,
                                "", handle->strToneBalance.strDarkTone.u4StsPcent, handle->strToneBalance.u4DTBlockYWeighting,
                                handle->strToneBalance.u4StsDTBlockYx10, handle->strToneBalance.strDarkTone.u4CurYx10,
                                (handle->strToneBalance.u4StsDTDarkWghtYx10 + 2) >> 2, handle->strToneBalance.strDarkTone.u4StsTargetx10,
                                handle->strToneBalance.u4StsDTTargetx10);
                if (handle->u2DbgLevel & 0x4)
                    CamOsPrintf("%26s DefaulTarget/MTDTUpper/Upper/Lower:%u/%u/%u/%u\n", "", handle->u4Targetx10,
                                handle->strToneBalance.u4StsMTDTTargetUpperx10, handle->u4UpperTargetx10, handle->u4LowerTargetx10);
                if (handle->u2DbgLevel & 0x4)
                    CamOsPrintf("================e=================================================================================\n");
                if (handle->u2DbgLevel & 0x4)
                    CamOsPrintf("[%24s] --e-- %u\n\n", __FUNCTION__, handle->u4SceneTargetx10);
            }
        }
    }
    else
    {
        u4SceneTargetx10 = handle->pAE_GetStrategyBTDT(handle);
        if (handle->SyncFrameCnt)
        {
            if (handle->u2DbgLevel & 0x4)
                CamOsPrintf("================s=================================================================================\n");
            if (handle->u2DbgLevel & 0x4)
                CamOsPrintf("[%24s] AEMode:%6s, Scene:%d, Stgy:%10s, AvgYx10/CurYx10/SceneTargetx10/Lnty, %u,%u,%u,%u\n"
                            "%26s BV(LVx10):%6u(%2u), HistType:%d, Final:%4u,\n",
                            __FUNCTION__,
                            (handle->eExpMode == AE_MODE_A) ? "AUTO" : (handle->eExpMode == AE_MODE_AV) ? "AV" : (handle->eExpMode == AE_MODE_SV) ? "SV" : (handle->eExpMode == AE_MODE_TV) ? "TV" : "MANUAL",
                            handle->eScene,
                            (handle->strStrategyParam.eStrategy == AE_STGY_BRIGHTTONE) ? "BRIGHTTONE" : (handle->strStrategyParam.eStrategy == AE_STGY_DARKTONE) ? "DARKTONE" : "AUTO",
                            handle->u4AvgYx10[0], handle->u4CurYx10[0][handle->uCurYSyncIdx], u4SceneTargetx10, handle->u4LinearityDeltaEV,
                            "", handle->i4CurBV, handle->u4CurLVx10, handle->eHistType, handle->strStrategyBTDT.u4StsFinalTarget);

            if (handle->strStrategyParam.eStrategy == AE_STGY_BRIGHTTONE)
            {
                if (handle->u2DbgLevel & 0x4)
                    CamOsPrintf("%26s Strength:%4u, Sensitivity:%4u, Weighting:%4u\n"
                                "%26s P:%4u, TgY:%4u, HistY:%4u, BT Tg:%4u, Final:%4u\n",
                                "", handle->strStrategyBTDT.u4BTStrength, handle->strStrategyBTDT.u4BTSensitivity, handle->strStrategyParam.u4Weighting,
                                "", handle->strStrategyBTDT.strBrightTone.u4StsPcent, handle->strStrategyBTDT.strBrightTone.u4StsTargetx10,
                                handle->strStrategyBTDT.strBrightTone.u4CurYx10, handle->strStrategyBTDT.u4BTFinalTarget,
                                handle->strStrategyBTDT.u4StsFinalTarget);
            }
            else if (handle->strStrategyParam.eStrategy == AE_STGY_DARKTONE)
            {
                if (handle->u2DbgLevel & 0x4)
                    CamOsPrintf("%26s Strength:%4u, Sensitivity:%4u, Weighting:%4u\n"
                                "%26s P:%4u, TgY:%4u, HistY:%4u, Tg:%4u, Final:%4u\n",
                                "", handle->strStrategyBTDT.u4DTStrength, handle->strStrategyBTDT.u4DTSensitivity, handle->strStrategyParam.u4Weighting,
                                "", handle->strStrategyBTDT.strDarkTone.u4StsPcent, handle->strStrategyBTDT.strDarkTone.u4StsTargetx10,
                                handle->strStrategyBTDT.strDarkTone.u4CurYx10, handle->strStrategyBTDT.u4DTFinalTarget,
                                handle->strStrategyBTDT.u4StsFinalTarget);
            }

            if (handle->u2DbgLevel & 0x4)
                CamOsPrintf("%26s DefaulTarget/Upper/Lower:%4u/%4u/%4u\n", "", handle->u4Targetx10, handle->u4UpperTargetx10, handle->u4LowerTargetx10);
            if (handle->u2DbgLevel & 0x4)
                CamOsPrintf("================e=================================================================================\n");
            if (handle->u2DbgLevel & 0x4)
                CamOsPrintf("[%24s] --e-- %u\n\n", __FUNCTION__, handle->u4SceneTargetx10);
        }
    }

    return u4SceneTargetx10;
}

static MS_S32 pAE_GetSceneDynamicRange(cam_ae_handle_t *handle)
{
    MS_U32 u4BrightWghtY, u4DarkWghtY;
    AE_HIST_SPEC *strHistSpec = &handle->strHistSpec;

    strHistSpec->pHist = handle->strAEStat.u2Hist[1];
    strHistSpec->u4TotalPixelCnt = handle->strAEStat.u4HistTotalPixel[1];
    strHistSpec->u4OutputBins = 256;
    strHistSpec->u4InputBins = 128;
    strHistSpec->eHistOp = AE_HIST_OP_ACC_PCENT;
    strHistSpec->eStartPoint = AE_TONE_BRIGHT;
    strHistSpec->bSkip = MS_FALSE;

    handle->strSceneDR.u4StsBrightPcent = Interp_LUT(handle->strSceneDR.strBrightPcentByLUT, handle->i4CurBV);
    strHistSpec->u4TotalPcentx10 = handle->strSceneDR.u4StsBrightPcent;
    handle->pAE_CalHistogram(handle, strHistSpec);
    handle->strSceneDR.u4StsBTYx10 = strHistSpec->u4AvgYx10;
    handle->strSceneDR.u4StsBTBlockYx10 = handle->pAE_CalSortYByPcent(handle, 0, MS_TRUE, handle->strSceneDR.u4StsBrightPcent);
    u4BrightWghtY = (handle->strSceneDR.u4BTSortBlockYWeighting * handle->strSceneDR.u4StsBTBlockYx10
                     + (1024 - handle->strSceneDR.u4BTSortBlockYWeighting) * handle->strSceneDR.u4StsBTYx10 + 512) >> 10;

    strHistSpec->eStartPoint = AE_TONE_DARK;
    handle->strSceneDR.u4StsDarkPcent = Interp_LUT(handle->strSceneDR.strDarkPcentByLUT, handle->i4CurBV);
    strHistSpec->u4TotalPcentx10 = handle->strSceneDR.u4StsDarkPcent;
    handle->pAE_CalHistogram(handle, strHistSpec);
    handle->strSceneDR.u4StsDTYx10 = strHistSpec->u4AvgYx10;
    handle->strSceneDR.u4StsDTBlockYx10 = handle->pAE_CalSortYByPcent(handle, 0, MS_FALSE, handle->strSceneDR.u4StsDarkPcent);
    u4DarkWghtY = (handle->strSceneDR.u4DTSortBlockYWeighting * handle->strSceneDR.u4StsDTBlockYx10
                   + (1024 - handle->strSceneDR.u4DTSortBlockYWeighting) * handle->strSceneDR.u4StsDTYx10 + 512) >> 10;
    if (u4DarkWghtY == 0)
        u4DarkWghtY = 1;

    handle->strSceneDR.u4DR = (u4BrightWghtY << 14) / u4DarkWghtY;

    if (handle->SyncFrameCnt)
    {
        if (handle->u2DbgLevel & 0x4)
            CamOsPrintf("[%24s] u4BrightWghtY:%u, u4DarkWghtY:%u\n", __FUNCTION__, u4BrightWghtY, u4DarkWghtY);
    }

    return 0;
}

static MS_U32 pAE_GetToneBalanceTarget(cam_ae_handle_t *handle)
{
    AE_HIST_SPEC *strHistSpec = &handle->strHistSpec;
    MS_S32 i;

    MS_U32 u4MinBTPcent = 10;
    MS_U32 u4MinBTTarget = handle->u4Targetx10;
    MS_U32 u4ModifyMaxBTTargetByBV;
    MS_U32 u4ModGain;
    MS_U32 u4StsBTDRTargetx10;
    INTP_LUT strModifiedBTPcent;

    MS_U32 u4MaxMTPcent = 900;
    MS_U32 u4MinMTTarget = 40;
    INTP_LUT strModifiedMTPcent;
    INTP_LUT strModifiedMTTarget;

    MS_U32 u4MaxDTPcent = 900;
    MS_U32 u4MinDTTarget = 40;
    INTP_LUT strModifiedDTPcent;
    INTP_LUT strModifiedDTTarget;

    MS_U32 u4DTTarget;
    MS_U32 u4MTTarget;
    MS_U32 u4Min;
    MS_U32 u4Max;
    MS_S32 i4OffsetLower;
    MS_S32 i4OffsetUpper;

    strHistSpec->pHist = handle->strAEStat.u2Hist[1];
    strHistSpec->u4TotalPixelCnt = handle->strAEStat.u4HistTotalPixel[1];
    strHistSpec->u4OutputBins = 256;
    strHistSpec->u4InputBins = 128;
    strHistSpec->eHistOp = handle->strToneBalance.strBrightTone.eHistOp;
    strHistSpec->eStartPoint = handle->strToneBalance.strBrightTone.eStartPoint;
    strHistSpec->bSkip = handle->strToneBalance.strBrightTone.bSkip;

    memcpy(&strModifiedBTPcent, &handle->strToneBalance.strBrightTone.strTotalPcentByLUT, sizeof(INTP_LUT));
    for (i = 0; i < strModifiedBTPcent.u2NumOfPoints; i++)
    {
        strModifiedBTPcent.i4Y[i] = Interp(0, 1024, strModifiedBTPcent.i4Y[i], u4MinBTPcent, handle->strToneBalance.u4Sensitivity);
    }

    handle->strToneBalance.strBrightTone.u4StsPcent = Interp_LUT(strModifiedBTPcent, handle->i4CurBV);
    strHistSpec->u4TotalPcentx10 = handle->strToneBalance.strBrightTone.u4StsPcent;
    handle->pAE_CalHistogram(handle, strHistSpec);

    handle->strToneBalance.u4StsBTBVProb = Interp_LUT(handle->strToneBalance.strBTTargetByBV, handle->i4CurBV);

    u4ModifyMaxBTTargetByBV = Interp(0, 1024,
                                     handle->strToneBalance.strBrightTone.strTargetByLUT.i4Y[handle->strToneBalance.strBrightTone.strTargetByLUT.u2NumOfPoints - 1],
                                     handle->strToneBalance.strBrightTone.strTargetByLUT.i4Y[0],
                                     handle->strToneBalance.u4StsBTBVProb);

    u4ModGain = (u4ModifyMaxBTTargetByBV << 10) /
                ((handle->strToneBalance.strBrightTone.strTargetByLUT.i4Y[handle->strToneBalance.strBrightTone.strTargetByLUT.u2NumOfPoints - 1] < 1)
                     ? 1
                     : handle->strToneBalance.strBrightTone.strTargetByLUT.i4Y[handle->strToneBalance.strBrightTone.strTargetByLUT.u2NumOfPoints - 1]);
    if (u4ModGain > 1024)
        u4ModGain = 1024;

    u4StsBTDRTargetx10 = Interp_LUT(handle->strToneBalance.strBrightTone.strTargetByLUT, handle->strSceneDR.u4DR);
    u4StsBTDRTargetx10 = (u4StsBTDRTargetx10 * u4ModGain + 512) >> 10;
    if (u4StsBTDRTargetx10 < u4MinBTTarget)
        u4StsBTDRTargetx10 = u4MinBTTarget;
    handle->strToneBalance.u4StsBTDRTargetx10 = Interp(0, 1024, u4StsBTDRTargetx10, u4MinBTTarget, handle->strToneBalance.u4Strength);

    handle->strToneBalance.strBrightTone.u4StsTargetx10 = handle->strToneBalance.u4StsBTDRTargetx10;

    handle->strToneBalance.u4StsBTBlockYx10 = handle->pAE_CalSortYByPcent(handle, 0, MS_TRUE, handle->strToneBalance.strBrightTone.u4StsPcent);
    handle->strToneBalance.u4BTBlockYWeighting = Interp_LUT(handle->strToneBalance.strBTBYWghtLUT, handle->i4CurBV);

    handle->strToneBalance.u4StsBTWghtYx10 = (handle->strToneBalance.u4BTBlockYWeighting * handle->strToneBalance.u4StsBTBlockYx10
                                              + (1024 - handle->strToneBalance.u4BTBlockYWeighting) * strHistSpec->u4AvgYx10 + 512) >> 10;
    if (handle->strToneBalance.u4StsBTWghtYx10 < 1)
        handle->strToneBalance.u4StsBTWghtYx10 = 1;
    handle->strToneBalance.strBrightTone.u4CurYx10 = strHistSpec->u4AvgYx10;
    handle->strToneBalance.u4StsBTTargetx10 = (handle->strToneBalance.strBrightTone.u4StsTargetx10 * handle->u4CurYx10[0][handle->uCurYSyncIdx]
                                               + (handle->strToneBalance.u4StsBTWghtYx10 >> 1)) / handle->strToneBalance.u4StsBTWghtYx10;

    strHistSpec->pHist = handle->strAEStat.u2Hist[1];
    strHistSpec->u4TotalPixelCnt = handle->strAEStat.u4HistTotalPixel[1];
    strHistSpec->u4OutputBins = 256;
    strHistSpec->u4InputBins = 128;
    strHistSpec->eHistOp = handle->strToneBalance.strMidTone.eHistOp;
    strHistSpec->eStartPoint = handle->strToneBalance.strMidTone.eStartPoint;
    strHistSpec->bSkip = handle->strToneBalance.strMidTone.bSkip;

    memcpy(&strModifiedMTPcent, &handle->strToneBalance.strMidTone.strTotalPcentByLUT, sizeof(INTP_LUT));
    for (i = 0; i < strModifiedMTPcent.u2NumOfPoints; i++)
    {
        strModifiedMTPcent.i4Y[i] = Interp(0, 1024, strModifiedMTPcent.i4Y[i], u4MaxMTPcent, handle->strToneBalance.u4Sensitivity);
    }
    handle->strToneBalance.strMidTone.u4StsPcent = Interp_LUT(strModifiedMTPcent, handle->i4CurBV);
    strHistSpec->u4TotalPcentx10 = handle->strToneBalance.strMidTone.u4StsPcent;
    strHistSpec->u4SkipPcentx10 = (1000 - handle->strToneBalance.strMidTone.u4StsPcent) >> 1;

    memcpy(&strModifiedMTTarget, &handle->strToneBalance.strMidTone.strTargetByLUT, sizeof(INTP_LUT));
    for (i = 0; i < strModifiedMTTarget.u2NumOfPoints; i++)
    {
        strModifiedMTTarget.i4Y[i] = Interp(0, 1024, strModifiedMTTarget.i4Y[i], u4MinMTTarget, handle->strToneBalance.u4Strength);
    }
    handle->strToneBalance.strMidTone.u4StsTargetx10 = Interp_LUT(strModifiedMTTarget, handle->i4CurBV);

    handle->pAE_CalHistogram(handle, strHistSpec);
    if (strHistSpec->u4AvgYx10 < 1)
        strHistSpec->u4AvgYx10 = 1;
    handle->strToneBalance.strMidTone.u4SkipPcentx10 = strHistSpec->u4SkipPcentx10;
    handle->strToneBalance.strMidTone.u4CurYx10 = strHistSpec->u4AvgYx10;
    handle->strToneBalance.u4StsMTTargetx10 = (handle->strToneBalance.strMidTone.u4StsTargetx10 * handle->u4CurYx10[0][handle->uCurYSyncIdx]
                                               + (strHistSpec->u4AvgYx10 >> 1)) / strHistSpec->u4AvgYx10;

    strHistSpec->pHist = handle->strAEStat.u2Hist[1];
    strHistSpec->u4TotalPixelCnt = handle->strAEStat.u4HistTotalPixel[1];
    strHistSpec->u4OutputBins = 256;
    strHistSpec->u4InputBins = 128;
    strHistSpec->eHistOp = handle->strToneBalance.strDarkTone.eHistOp;
    strHistSpec->eStartPoint = handle->strToneBalance.strDarkTone.eStartPoint;
    strHistSpec->bSkip = handle->strToneBalance.strDarkTone.bSkip;

    memcpy(&strModifiedDTPcent, &handle->strToneBalance.strDarkTone.strTotalPcentByLUT, sizeof(INTP_LUT));
    for (i = 0; i < strModifiedDTPcent.u2NumOfPoints; i++)
    {
        strModifiedDTPcent.i4Y[i] = Interp(0, 1024, strModifiedDTPcent.i4Y[i], u4MaxDTPcent, handle->strToneBalance.u4Sensitivity);
    }
    handle->strToneBalance.strDarkTone.u4StsPcent = Interp_LUT(strModifiedDTPcent, handle->i4CurBV);
    strHistSpec->u4TotalPcentx10 = handle->strToneBalance.strDarkTone.u4StsPcent;

    memcpy(&strModifiedDTTarget, &handle->strToneBalance.strDarkTone.strTargetByLUT, sizeof(INTP_LUT));
    for (i = 0; i < strModifiedDTTarget.u2NumOfPoints; i++)
    {
        strModifiedDTTarget.i4Y[i] = Interp(0, 1024, strModifiedDTTarget.i4Y[i], u4MinDTTarget, handle->strToneBalance.u4Strength);
    }
    handle->strToneBalance.strDarkTone.u4StsTargetx10 = Interp_LUT(strModifiedDTTarget, handle->i4CurBV);

    handle->pAE_CalHistogram(handle, strHistSpec);

    handle->strToneBalance.u4StsDTBlockYx10 = handle->pAE_CalSortYByPcent(handle, 0, MS_FALSE, handle->strToneBalance.strDarkTone.u4StsPcent);
    handle->strToneBalance.u4StsDTDarkWghtYx10 = (handle->strToneBalance.u4DTBlockYWeighting * handle->strToneBalance.u4StsDTBlockYx10 * 4
                                                  + (1024 - handle->strToneBalance.u4DTBlockYWeighting) * strHistSpec->u4AvgYx40 + 512) >> 10;
    if (handle->strToneBalance.u4StsDTDarkWghtYx10 < 1)
        handle->strToneBalance.u4StsDTDarkWghtYx10 = 1;

    handle->strToneBalance.strDarkTone.u4CurYx10 = strHistSpec->u4AvgYx10;

    if (handle->bOneShot == MS_FALSE)
    {
        handle->strToneBalance.u4StsNotSmoothedDTTargetx10 =
            ((handle->u4CurYx10[0][handle->uCurYSyncIdx] * handle->strToneBalance.strDarkTone.u4StsTargetx10 * 4 + (handle->strToneBalance.u4StsDTDarkWghtYx10 >> 1))
                 / handle->strToneBalance.u4StsDTDarkWghtYx10 > 2550)
                ? 2550
                : (handle->u4CurYx10[0][handle->uCurYSyncIdx] * handle->strToneBalance.strDarkTone.u4StsTargetx10 * 4 + (handle->strToneBalance.u4StsDTDarkWghtYx10 >> 1))
                      / handle->strToneBalance.u4StsDTDarkWghtYx10;

        handle->strToneBalance.u4StsDTTargetx10 = (handle->strToneBalance.u4StsDTTargetx10 * 3 + 2 + handle->strToneBalance.u4StsNotSmoothedDTTargetx10) >> 2;
    }
    else
    {
        handle->strToneBalance.u4StsDTTargetx10 =
            ((handle->u4CurYx10[0][handle->uCurYSyncIdx] * handle->strToneBalance.strDarkTone.u4StsTargetx10 * 4 + (handle->strToneBalance.u4StsDTDarkWghtYx10 >> 1))
                 / handle->strToneBalance.u4StsDTDarkWghtYx10 > 2550)
                ? 2550
                : (handle->u4CurYx10[0][handle->uCurYSyncIdx] * handle->strToneBalance.strDarkTone.u4StsTargetx10 * 4 + (handle->strToneBalance.u4StsDTDarkWghtYx10 >> 1))
                      / handle->strToneBalance.u4StsDTDarkWghtYx10;
        handle->strToneBalance.u4StsNotSmoothedDTTargetx10 = handle->strToneBalance.u4StsDTTargetx10;
    }

    handle->strToneBalance.strMidDarkToneLimit.u4StsPcent = Interp_LUT(handle->strToneBalance.strMidDarkToneLimit.strTotalPcentByLUT, handle->i4CurBV);
    handle->strToneBalance.strMidDarkToneLimit.u4StsTargetx10 = Interp_LUT(handle->strToneBalance.strMidDarkToneLimit.strTargetByLUT, handle->i4CurBV);

    strHistSpec->pHist = handle->strAEStat.u2Hist[1];
    strHistSpec->u4TotalPixelCnt = handle->strAEStat.u4HistTotalPixel[1];
    strHistSpec->u4OutputBins = 256;
    strHistSpec->u4InputBins = 128;
    strHistSpec->eHistOp = handle->strToneBalance.strMidDarkToneLimit.eHistOp;
    strHistSpec->eStartPoint = handle->strToneBalance.strMidDarkToneLimit.eStartPoint;
    strHistSpec->bSkip = handle->strToneBalance.strMidDarkToneLimit.bSkip;
    strHistSpec->u4TotalPcentx10 = handle->strToneBalance.strMidDarkToneLimit.u4StsPcent;

    handle->pAE_CalHistogram(handle, strHistSpec);
    handle->strToneBalance.strMidDarkToneLimit.u4CurYx10 = strHistSpec->u4AvgYx10;

    if (strHistSpec->u4AvgYx10 == 0)
    {
        u4Max = handle->u4Targetx10;
    }
    else
    {
        u4Max = (handle->strToneBalance.strMidDarkToneLimit.u4StsTargetx10 * handle->u4CurYx10[0][handle->uCurYSyncIdx]
                 + (strHistSpec->u4AvgYx10 >> 1)) / strHistSpec->u4AvgYx10;
    }

    handle->strToneBalance.u4StsMTDTTargetUpperx10 = (u4Max < 100) ? 100 : ((u4Max > 2000) ? 2000 : u4Max);

    u4DTTarget = handle->strToneBalance.strDarkTone.u4StsTargetx10;
    u4MTTarget = (handle->strToneBalance.u4StsDTTargetx10 > handle->strToneBalance.u4StsMTTargetx10) ? handle->strToneBalance.u4StsDTTargetx10
                                                                                                      : handle->strToneBalance.u4StsMTTargetx10;
    u4MTTarget = (u4MTTarget > u4DTTarget) ? u4MTTarget : u4DTTarget;
    u4Min = (handle->strToneBalance.u4StsMTDTTargetUpperx10 > u4MTTarget) ? u4MTTarget : handle->strToneBalance.u4StsMTDTTargetUpperx10;

    handle->strToneBalance.u4StsFinalTarget = (u4Min > handle->strToneBalance.u4StsBTTargetx10) ? u4Min : handle->strToneBalance.u4StsBTTargetx10;

    i4OffsetUpper = Interp_LUT(handle->strStrategyParam.strUpperBound, handle->i4CurBV);
    i4OffsetLower = Interp_LUT(handle->strStrategyParam.strLowerBound, handle->i4CurBV);
    u4Max = ((MS_S32)handle->u4Targetx10 + i4OffsetUpper >= 2550) ? 2550 : (handle->u4Targetx10 + i4OffsetUpper);
    u4Min = ((MS_S32)handle->u4Targetx10 - i4OffsetLower < 10) ? 10 : (handle->u4Targetx10 - i4OffsetLower);

    handle->u4UpperTargetx10 = u4Max;
    handle->u4LowerTargetx10 = u4Min;
    handle->strToneBalance.u4StsFinalTarget = (handle->strToneBalance.u4StsFinalTarget > u4Max)
                                                  ? u4Max
                                                  : ((handle->strToneBalance.u4StsFinalTarget < u4Min) ? u4Min : handle->strToneBalance.u4StsFinalTarget);

    if (handle->SyncFrameCnt)
    {
        if (handle->u2DbgLevel & 0x4)
            CamOsPrintf("[%24s] Offset Upper/Lower:%4d/%4d, Max/Min:%4u/%4u \n", __FUNCTION__, i4OffsetUpper, i4OffsetLower, u4Max, u4Min);
    }

    return 0;
}

static MS_U32 pAE_GetStrategyBTDT(cam_ae_handle_t *handle)
{
    AE_HIST_SPEC *strHistSpec = &handle->strHistSpec;
    INTP_LUT strPcent, strTarget;
    MS_U32 u4MinBTPcent = 10;
    MS_U32 u4MinBTTarget = handle->u4Targetx10;
    MS_U32 u4MaxDTPcent = 900;
    MS_U32 u4MinDTTarget = 40;
    MS_U32 u4Min;
    MS_U32 u4Max;
    MS_S32 i4OffsetLower;
    MS_S32 i4OffsetUpper;

    if (handle->strStrategyParam.eStrategy == AE_STGY_BRIGHTTONE)
    {
        memcpy(&strPcent, &handle->strStrategyBTDT.strBrightTone.strTotalPcentByLUT, sizeof(INTP_LUT));
        memcpy(&strTarget, &handle->strStrategyBTDT.strBrightTone.strTargetByLUT, sizeof(INTP_LUT));

        strHistSpec->pHist = handle->strAEStat.u2Hist[1];
        strHistSpec->u4TotalPixelCnt = handle->strAEStat.u4HistTotalPixel[1];
        strHistSpec->u4OutputBins = 256;
        strHistSpec->u4InputBins = 128;
        strHistSpec->eHistOp = handle->strStrategyBTDT.strBrightTone.eHistOp;
        strHistSpec->eStartPoint = handle->strStrategyBTDT.strBrightTone.eStartPoint;
        strHistSpec->bSkip = handle->strStrategyBTDT.strBrightTone.bSkip;

        handle->strStrategyBTDT.strBrightTone.u4StsPcent = Interp_LUT(strPcent, handle->i4CurBV);
        handle->strStrategyBTDT.strBrightTone.u4StsPcent = Interp(0, 1024, handle->strStrategyBTDT.strBrightTone.u4StsPcent, u4MinBTPcent,
                                                                  handle->strStrategyBTDT.u4BTSensitivity);
        handle->strStrategyBTDT.strBrightTone.u4StsTargetx10 = Interp_LUT(strTarget, handle->strSceneDR.u4DR);
        handle->strStrategyBTDT.strBrightTone.u4StsTargetx10 = Interp(0, 1024, handle->strStrategyBTDT.strBrightTone.u4StsTargetx10, u4MinBTTarget,
                                                                      handle->strStrategyBTDT.u4BTStrength);
        strHistSpec->u4TotalPcentx10 = handle->strStrategyBTDT.strBrightTone.u4StsPcent;

        handle->pAE_CalHistogram(handle, strHistSpec);
        handle->strStrategyBTDT.strBrightTone.u4CurYx10 = strHistSpec->u4AvgYx10;
        handle->strStrategyBTDT.u4BTFinalTarget = (handle->strStrategyBTDT.strBrightTone.u4StsTargetx10 * handle->u4CurYx10[0][handle->uCurYSyncIdx]
                                                   + (strHistSpec->u4AvgYx10 >> 1))
                                                  / ((strHistSpec->u4AvgYx10 < 1) ? 1 : strHistSpec->u4AvgYx10);

        if (handle->strStrategyBTDT.u4BTFinalTarget < handle->u4Targetx10)
        {
            handle->strStrategyBTDT.u4StsFinalTarget = (handle->strStrategyParam.u4Weighting * handle->strStrategyBTDT.u4BTFinalTarget
                                                        + (1024 - handle->strStrategyParam.u4Weighting) * handle->u4Targetx10 + 512) >> 10;
        }
        else
        {
            handle->strStrategyBTDT.u4StsFinalTarget = handle->u4Targetx10;
        }
    }
    else if (handle->strStrategyParam.eStrategy == AE_STGY_DARKTONE)
    {
        memcpy(&strPcent, &handle->strStrategyBTDT.strDarkTone.strTotalPcentByLUT, sizeof(INTP_LUT));
        memcpy(&strTarget, &handle->strStrategyBTDT.strDarkTone.strTargetByLUT, sizeof(INTP_LUT));

        strHistSpec->pHist = handle->strAEStat.u2Hist[1];
        strHistSpec->u4TotalPixelCnt = handle->strAEStat.u4HistTotalPixel[1];
        strHistSpec->u4OutputBins = 256;
        strHistSpec->u4InputBins = 128;
        strHistSpec->eHistOp = handle->strStrategyBTDT.strDarkTone.eHistOp;
        strHistSpec->eStartPoint = handle->strStrategyBTDT.strDarkTone.eStartPoint;
        strHistSpec->bSkip = handle->strStrategyBTDT.strDarkTone.bSkip;

        handle->strStrategyBTDT.strDarkTone.u4StsPcent = Interp_LUT(strPcent, handle->i4CurBV);
        handle->strStrategyBTDT.strDarkTone.u4StsPcent = Interp(0, 1024, handle->strStrategyBTDT.strDarkTone.u4StsPcent, u4MaxDTPcent,
                                                                handle->strStrategyBTDT.u4DTSensitivity);
        handle->strStrategyBTDT.strDarkTone.u4StsTargetx10 = Interp_LUT(strTarget, handle->i4CurBV);
        handle->strStrategyBTDT.strDarkTone.u4StsTargetx10 = Interp(0, 1024, handle->strStrategyBTDT.strDarkTone.u4StsTargetx10, u4MinDTTarget,
                                                                    handle->strStrategyBTDT.u4DTStrength);
        strHistSpec->u4TotalPcentx10 = handle->strStrategyBTDT.strDarkTone.u4StsPcent;

        handle->pAE_CalHistogram(handle, strHistSpec);
        handle->strStrategyBTDT.strDarkTone.u4CurYx10 = strHistSpec->u4AvgYx10;
        handle->strStrategyBTDT.u4DTFinalTarget = (handle->strStrategyBTDT.strDarkTone.u4StsTargetx10 * handle->u4CurYx10[0][handle->uCurYSyncIdx] * 4
                                                   + (strHistSpec->u4AvgYx40 >> 1))
                                                  / ((strHistSpec->u4AvgYx40 < 1) ? 1 : strHistSpec->u4AvgYx40);

        if (handle->strStrategyBTDT.u4DTFinalTarget > handle->u4Targetx10)
        {
            handle->strStrategyBTDT.u4StsFinalTarget = (handle->strStrategyParam.u4Weighting * handle->strStrategyBTDT.u4DTFinalTarget
                                                        + (1024 - handle->strStrategyParam.u4Weighting) * handle->u4Targetx10 + 512) >> 10;
        }
        else
        {
            handle->strStrategyBTDT.u4StsFinalTarget = handle->u4Targetx10;
        }
    }

    i4OffsetUpper = Interp_LUT(handle->strStrategyParam.strUpperBound, handle->i4CurBV);
    i4OffsetLower = Interp_LUT(handle->strStrategyParam.strLowerBound, handle->i4CurBV);
    u4Max = ((MS_S32)handle->u4Targetx10 + i4OffsetUpper >= 2550) ? 2550 : (handle->u4Targetx10 + i4OffsetUpper);
    u4Min = ((MS_S32)handle->u4Targetx10 - i4OffsetLower < 10) ? 10 : (handle->u4Targetx10 - i4OffsetLower);

    handle->u4UpperTargetx10 = u4Max;
    handle->u4LowerTargetx10 = u4Min;
    handle->strStrategyBTDT.u4StsFinalTarget = (handle->strStrategyBTDT.u4StsFinalTarget > u4Max)
                                                   ? u4Max
                                                   : ((handle->strStrategyBTDT.u4StsFinalTarget < u4Min) ? u4Min : handle->strStrategyBTDT.u4StsFinalTarget);

    if (handle->SyncFrameCnt)
    {
        if (handle->u2DbgLevel & 0x4)
            CamOsPrintf("[%24s] Wght:%u, u4Targetx10:%u, i4OffsetUpper:%d, i4OffsetLower:%d, Max/Min:%u/%u, Final:%u\n", __FUNCTION__,
                        handle->strStrategyParam.u4Weighting, handle->u4Targetx10, i4OffsetUpper, i4OffsetLower, u4Max, u4Min,
                        handle->strStrategyBTDT.u4StsFinalTarget);
    }

    return handle->strStrategyBTDT.u4StsFinalTarget;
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
                        CamOsPrintf("[%24s] u4Pcent:%4u, u4TotalCnt:%6u, u4TargetCnt:%6u, i4BinIdx:%2d, 0~5:%4u/%4u/%4u/%4u/%4u/%4u\n",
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

    if (handle->strRgbirParam.bEnable)
    {
        AE_CalRGBIRTargetwithSmooth(handle);
    }
    else
    {
        handle->pAE_CalSmoothExpo(handle);
    }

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

    i4TargetBV = handle->strApexCurExpo.i4BVxBASE - handle->i4SmoothDeltaEV;
    i4TargetBV = CAM_OS_MIN(i4TargetBV, handle->strApexLongExpoTbl.Points[0].i4BVxBASE);
    i4TargetBV = CAM_OS_MAX(i4TargetBV, handle->strApexLongExpoTbl.Points[handle->pAE_GetExpTblMaxIdx(handle) - 1].i4BVxBASE);

    if ((handle->SyncFrameCnt != 0) && (handle->u2DbgLevel & 0x2))
    {
        CamOsPrintf("[%20s][%4d] TargetBV = %7d, BVxBASE = %7d, SmoothedDeltaEv = %6d, EVCompValue = %6d\n", __FUNCTION__, 2845,
                    i4TargetBV, handle->strApexCurExpo.i4BVxBASE, handle->i4SmoothDeltaEV, handle->i4EVCompValue);
    }

    if (handle->u2DbgLevel & 0x10)
    {
        handle->strPlainLongExpo.u8TargetTotalEnergy = CamOsMathDivU64(handle->strPlainLongExpo.u8PrevTotalEnergy * handle->u4DeltaEnergyRatio, 1024, &nRemainder);
        handle->strPlainLongExpo.u8TargetTotalEnergy = CAM_OS_MAX(handle->strPlainLongExpo.u8TargetTotalEnergy, handle->strPlainLongExpoTbl.TotalE[0]);
        handle->strPlainLongExpo.u8TargetTotalEnergy = CAM_OS_MIN(handle->strPlainLongExpoTbl.TotalE[handle->pAE_GetExpTblMaxIdx(handle) - 1], handle->strPlainLongExpo.u8TargetTotalEnergy);

        if ((handle->SyncFrameCnt != 0) && (handle->u2DbgLevel & 0x2))
        {
            CamOsPrintf("[%20s][%4d] TargetTotalEnergy - (Cur/Pre/DeltaRatio)= (%12llu / %12llu / %5lu), (Min,Max) = (%12llu,%12llu)\n", __FUNCTION__, 2860,
                        handle->strPlainLongExpo.u8TargetTotalEnergy, handle->strPlainLongExpo.u8PrevTotalEnergy, handle->u4DeltaEnergyRatio,
                        handle->strPlainLongExpoTbl.TotalE[0], handle->strPlainLongExpoTbl.TotalE[handle->pAE_GetExpTblMaxIdx(handle) - 1]);
        }
    }

    handle->pAE_CalIntpApex(handle, i4TargetBV);

    if (handle->SyncFrameCnt != 0)
    {
        if (handle->u2DbgLevel & 0x2)
        {
            CamOsPrintf("[%20s][%4d] NextExpo :    TVxBASE = %6d,   SSVxBASE = %6d, DSVxBASE = %6d, AVxBASE = %6d, BVxBASE = %6d\n", __FUNCTION__, 2871,
                        handle->strNextLongExpo.i4TVxBASE, handle->strNextLongExpo.i4SSVxBASE, handle->strNextLongExpo.i4DSVxBASE,
                        handle->strNextLongExpo.i4AVxBASE, handle->strNextLongExpo.i4BVxBASE);
        }
        if ((handle->u2DbgLevel & 0x12) == 0x12)
        {
            CamOsPrintf("[%20s][%4d] NextExpo : SensorUSec = %6u, SensorGain = %6u,  ISPGain = %6u,   Fnx10 = %4u\n", __FUNCTION__, 2880,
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
            handle->strNextLongExpo.i4AVxBASE = handle->strManualLongExp.i4AVxBASE;
            handle->strNextLongExpo.i4TVxBASE = handle->strManualLongExp.i4TVxBASE;
            handle->strNextLongExpo.i4SSVxBASE = handle->strManualLongExp.i4SSVxBASE;
            handle->strNextLongExpo.i4DSVxBASE = handle->strManualLongExp.i4DSVxBASE;
            handle->strNextLongExpo.i4BVxBASE = handle->strNextLongExpo.i4AVxBASE + handle->strNextLongExpo.i4TVxBASE
                                              - handle->strNextLongExpo.i4SSVxBASE - handle->strNextLongExpo.i4DSVxBASE;
            AE_ConvertNextExpoToExpoVal(handle, handle->strNextLongExpo, &handle->strPlainLongExpo);
            handle->pAE_LimitMinMax(handle, &handle->strNextLongExpo, &handle->strPlainLongExpo);
            break;
        default:
            break;
    }

    if (handle->SyncFrameCnt != 0)
    {
        if (handle->u2DbgLevel & 0x2)
        {
            CamOsPrintf("[%20s][%4d] NextExpo :    TVxBASE = %6d,   SSVxBASE = %6d, DSVxBASE = %6d, AVxBASE = %6d, BVxBASE = %6d\n", __FUNCTION__, 2931,
                        handle->strNextLongExpo.i4TVxBASE, handle->strNextLongExpo.i4SSVxBASE, handle->strNextLongExpo.i4DSVxBASE,
                        handle->strNextLongExpo.i4AVxBASE, handle->strNextLongExpo.i4BVxBASE);
        }
        if (handle->u2DbgLevel & 0x2)
        {
            CamOsPrintf("[%20s][%4d] NextExpo : SensorUSec = %6u, SensorGain = %6u,  ISPGain = %6u,   Fnx10 = %4u\n", __FUNCTION__, 2937,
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

    i4TargetBVShort = handle->strNextLongExpo.i4BVxBASE
                    + (MS_S32)(log2(CAM_OS_MAX(Interp_LUT(handle->strAeHdrLut, handle->strPlainLongExpo.u4TotalGain) / 1024, 1)) * 16384);

    u8TargetTotalEnergyShort = CamOsMathDivU64(handle->strPlainLongExpo.u8TargetTotalEnergy << 10,
                                               Interp_LUT(handle->strAeHdrLut, handle->strPlainLongExpo.u4TotalGain), &nRemainder);

    handle->pAE_CalIntpApexShort(handle, i4TargetBVShort, u8TargetTotalEnergyShort);

    if (handle->SyncFrameCnt != 0)
    {
        if (handle->u2DbgLevel & 0x2)
            CamOsPrintf("[%20s][%4d] TargetBVShort = %6d\n", __FUNCTION__, 2969, i4TargetBVShort);
        if (handle->u2DbgLevel & 0x2)
        {
            CamOsPrintf("[%20s][%4d] NextExpoS :    TVxBASE = %6d,   SSVxBASE = %6d, DSVxBASE = %6d, AVxBASE = %6d, BVxBASE = %6d\n", __FUNCTION__, 2970,
                        handle->strNextShortExpo.i4TVxBASE, handle->strNextShortExpo.i4SSVxBASE, handle->strNextShortExpo.i4DSVxBASE,
                        handle->strNextShortExpo.i4AVxBASE, handle->strNextShortExpo.i4BVxBASE);
        }
        if ((handle->u2DbgLevel & 0x12) == 0x12)
        {
            CamOsPrintf("[%20s][%4d] NextExpoS : SensorUSec = %6u, SensorGain = %6u,  ISPGain = %6u,   Fnx10 = %4u\n", __FUNCTION__, 2979,
                        handle->strPlainShortExpo.u4SensorUSec, handle->strPlainShortExpo.u4SensorGain, handle->strPlainShortExpo.u4ISPGain,
                        handle->strPlainShortExpo.u2Fnx10);
        }
    }

    switch (handle->eExpMode)
    {
        case AE_MODE_A:
        case AE_MODE_AV:
            handle->strNextShortExpo.i4BVxBASE = handle->strNextShortExpo.i4AVxBASE + handle->strNextShortExpo.i4TVxBASE
                                               - handle->strNextShortExpo.i4SSVxBASE - handle->strNextShortExpo.i4DSVxBASE;
            if (handle->AeInputParameter->HDRMode == 2)
                AE_CalApexSVforHDRShort(handle, &handle->strNextShortExpo, &handle->strPlainShortExpo);
            handle->pAE_LimitMinMax(handle, &handle->strNextShortExpo, &handle->strPlainShortExpo);
            if (handle->bAutoFlickerFrequencyDetection == MS_FALSE)
                handle->pAE_DoDeBanding(handle, &handle->strNextShortExpo, &handle->strPlainShortExpo);
            break;
        case AE_MODE_SV:
            AE_CalApexSVforHDRShort(handle, &handle->strNextShortExpo, &handle->strPlainShortExpo);
            AE_ConvertNextExpoToExpoVal(handle, handle->strNextShortExpo, &handle->strPlainShortExpo);
            handle->pAE_LimitMinMax(handle, &handle->strNextShortExpo, &handle->strPlainShortExpo);
            if (handle->bAutoFlickerFrequencyDetection == MS_FALSE)
                handle->pAE_DoDeBanding(handle, &handle->strNextShortExpo, &handle->strPlainShortExpo);
            break;
        case AE_MODE_TV:
            AE_CalApexTVforHDRShort(handle, &handle->strNextShortExpo);
            AE_ConvertNextExpoToExpoVal(handle, handle->strNextShortExpo, &handle->strPlainShortExpo);
            handle->pAE_LimitMinMax(handle, &handle->strNextShortExpo, &handle->strPlainShortExpo);
            break;
        case AE_MODE_M:
            handle->strNextShortExpo.i4TVxBASE = handle->strManualShortExp.i4TVxBASE;
            handle->strNextShortExpo.i4SSVxBASE = handle->strManualShortExp.i4SSVxBASE;
            handle->strNextShortExpo.i4DSVxBASE = handle->strManualShortExp.i4DSVxBASE;
            handle->strNextShortExpo.i4AVxBASE = handle->strManualShortExp.i4AVxBASE;
            if (handle->AeInputParameter->HDRMode == 2)
            {
                handle->strNextShortExpo.i4SSVxBASE = handle->strNextLongExpo.i4SSVxBASE;
                handle->strNextShortExpo.i4DSVxBASE = handle->strNextLongExpo.i4DSVxBASE;
            }
            handle->strNextShortExpo.i4BVxBASE = handle->strNextShortExpo.i4AVxBASE + handle->strNextShortExpo.i4TVxBASE
                                               - handle->strNextShortExpo.i4SSVxBASE - handle->strNextShortExpo.i4DSVxBASE;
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
            CamOsPrintf("[%20s][%4d] NextExpoS :    TVxBASE = %6d,   SSVxBASE = %6d, DSVxBASE = %6d, AVxBASE = %6d, BVxBASE = %6d\n", __FUNCTION__, 3031,
                        handle->strNextShortExpo.i4TVxBASE, handle->strNextShortExpo.i4SSVxBASE, handle->strNextShortExpo.i4DSVxBASE,
                        handle->strNextShortExpo.i4AVxBASE, handle->strNextShortExpo.i4BVxBASE);
        }
        if (handle->u2DbgLevel & 0x2)
        {
            CamOsPrintf("[%20s][%4d] NextExpoS : SensorUSec = %6u, SensorGain = %6u,  ISPGain = %6u,   Fnx10 = %4u\n", __FUNCTION__, 3037,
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

    handle->strConvRatioLut.i4X[1] = u4TargetYx10;
    handle->strConvRatioLut.i4X[2] = u4TargetYx10;
    handle->u2CnvgRatio = CAM_OS_MAX(Interp_LUT(handle->strConvRatioLut, u4CurYx10), 10);

    i4Min = (handle->u2CnvgRatio * CAM_OS_MAX(handle->u2ConvOutStableThd, handle->u2ConvIntoStableThd)) >> 10;
    i4Min = CAM_OS_MAX(i4Min, 3);

    i4Diff = u4TargetYx10 - u4CurYx10;
    i4RatioDiff = (handle->u2CnvgRatio * i4Diff + 512) >> 10;
    if ((abs(i4RatioDiff) < i4Min) && (abs(i4Diff) > 0))
        i4RatioDiff = ((i4Diff > 0) ? 1 : -1) * CAM_OS_MIN(abs(i4Diff), i4Min);

    if ((handle->bOneShot == MS_TRUE) && ae_soft_start)
    {
        u4NewTargetx10 = u4CurYx10 + i4RatioDiff;
        if (u4NewTargetx10 > u4CurYx10 * 1300 / 1000)
            i4RatioDiff = ((u4CurYx10 > 10) && (u4CurYx10 * 300 >= 4000)) ? (u4CurYx10 * 300 / 1000) : 3;
        else if (u4NewTargetx10 > u4CurYx10 * 1150 / 1000)
            i4RatioDiff = u4CurYx10 * 100 / 1000;
        else if (u4NewTargetx10 > u4CurYx10 * 1075 / 1000)
            i4RatioDiff = u4CurYx10 * 75 / 1000;
        u4NewTargetx10 = u4CurYx10 + i4RatioDiff;
        u2YOffset = 0;
    }
    else if (handle->bOneShot == MS_TRUE)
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
        CamOsPrintf("[%20s][%4d] NewTarget/Target/CurY = %4u, %4u, %4u, RatioDiff = %4d (%6d), Diff = %4d (%4d), Min = %4d, Ratio = %4hu\n", __FUNCTION__, 3111,
                    u4NewTargetx10, u4TargetYx10, u4CurYx10, i4RatioDiff, handle->i4SmoothDeltaEV, i4Diff, i4Diff, i4Min, handle->u2CnvgRatio);
    }

    return 0;
}

MS_S32 AE_CalRGBIRTargetwithSmooth(cam_ae_handle_t *handle)
{
    AE_RGBIR_SETTING *pRgbirParam = &handle->strRgbirParam;
    MS_S32 i4Min;
    MS_S32 i4Diff;
    MS_S32 i4RatioDiff;
    MS_U32 u4CurYx10;
    MS_U32 u4CurTarYx10;
    MS_U32 u4NewTarYx10;
    MS_U32 u4RatioToIRMax;
    MS_U32 u4VriationRatio_Ori;
    MS_U32 u4NewTargetIRConsidered;
    MS_U32 u4VriationRatio_IRConsidered;
    MS_U64 u8Remainder = 0;
    MS_U16 u2YOffset;

    u4CurYx10 = handle->u4CurYx10[0][handle->uCurYSyncIdx];
    u4CurTarYx10 = CAM_OS_MIN(handle->u4EVTargetx10, 2550);

    if (handle->u2DbgLevel & 0x200)
        CamOsPrintf("\n======================================== [%27s] - Start ========================================\n", __FUNCTION__);

    u4VriationRatio_Ori = (u4CurTarYx10 * 10000) / CAM_OS_MAX(u4CurYx10, 1);
    u4RatioToIRMax = CAM_OS_MAX((pRgbirParam->u2IRMaxLimit * 10000) / CAM_OS_MAX(pRgbirParam->u2HistIRTop, 1),
                                (pRgbirParam->u2TotalMaxLimit * 10000) / CAM_OS_MAX(pRgbirParam->u2HistIRTop + pRgbirParam->u2HistYTop, 1));
    u4VriationRatio_IRConsidered = CAM_OS_MIN(CamOsMathDivU64((MS_U64)u4VriationRatio_Ori * 10000, pRgbirParam->u2IRFeedBakckRatioPre, &u8Remainder), u4RatioToIRMax);

    pRgbirParam->u2IRFeedBakckRatio = CAM_OS_MIN(10000, CAM_OS_MAX(pRgbirParam->u2IRFeedBakckRatioMinLimit,
                                                                   (CamOsMathDivU64((MS_U64)u4VriationRatio_IRConsidered * 10000, u4VriationRatio_Ori, &u8Remainder)
                                                                    * pRgbirParam->u2IRFeedBakckRatioPre) / 10000));

    if (handle->u2DbgLevel & 0x200)
    {
        CamOsPrintf("[%27s] RatioToIRMax = %5u, VriationRatio (Ori/IR_Consider) = (%5u / %5u)\n %27s  FeedBakckRatio (Pre/Cur) = (%5hu / %5hu)\n", __FUNCTION__,
                    u4RatioToIRMax, u4VriationRatio_Ori, u4VriationRatio_IRConsidered, " ", pRgbirParam->u2IRFeedBakckRatioPre, pRgbirParam->u2IRFeedBakckRatio);
    }

    u4VriationRatio_IRConsidered = CamOsMathDivU64((MS_U64)pRgbirParam->u2IRFeedBakckRatio * u4VriationRatio_Ori, pRgbirParam->u2IRFeedBakckRatioPre, &u8Remainder);
    u4NewTargetIRConsidered = (u4VriationRatio_IRConsidered * CAM_OS_MAX(u4CurYx10, 1)) / 10000;

    handle->strConvRatioLut.i4X[1] = u4NewTargetIRConsidered;
    handle->strConvRatioLut.i4X[2] = u4NewTargetIRConsidered;
    handle->u2CnvgRatio = CAM_OS_MAX(Interp_LUT(handle->strConvRatioLut, u4CurYx10), 10);

    i4Min = (handle->u2CnvgRatio * CAM_OS_MAX(handle->u2ConvOutStableThd, handle->u2ConvIntoStableThd) + 512) >> 10;
    i4Min = CAM_OS_MAX(i4Min, 3);

    i4Diff = u4NewTargetIRConsidered - u4CurYx10;
    i4RatioDiff = (i4Diff * handle->u2CnvgRatio + 512) >> 10;
    if ((abs(i4RatioDiff) < i4Min) && (abs(i4Diff) > 0))
        i4RatioDiff = ((i4Diff > 0) ? 1 : -1) * CAM_OS_MIN(abs(i4Diff), i4Min);

    if (handle->bOneShot == MS_TRUE)
    {
        u4NewTarYx10 = u4NewTargetIRConsidered;
        u2YOffset = 0;
    }
    else
    {
        u4NewTarYx10 = u4CurYx10 + i4RatioDiff;
        u2YOffset = 10;
    }

    pRgbirParam->u2IRFeedBakckRatio = CAM_OS_MIN(CAM_OS_MAX((u4NewTarYx10 * pRgbirParam->u2IRFeedBakckRatio) / u4NewTargetIRConsidered, 1), 10000);
    pRgbirParam->u2IRFeedBakckRatio = CAM_OS_MAX(pRgbirParam->u2IRFeedBakckRatio, pRgbirParam->u2IRFeedBakckRatioMinLimit);

    handle->u4DeltaEnergyRatio = (CAM_OS_MAX(CAM_OS_MAX(u4CurYx10, u2YOffset) + i4RatioDiff, u4NewTarYx10) << 10)
                               / CAM_OS_MAX(CAM_OS_MAX(u4CurYx10, u2YOffset), 1);

    if (handle->u2DbgLevel & 0x200)
    {
        CamOsPrintf("[%27s] RGBIR enable = %4d, IR_Total_Max_Limit = %4hu, minFeedBackRatio = %4hu\n %27s  IR AvgY = %4hu, IR MaxY = %4hu, IR Top = %4hu, Y Top = %4hu\n %27s  RatioToIRMax = %5u, VriationRatio (Ori/IR_Consider) = (%5u / %5u)\n %27s  FeedBakckRatio (Pre/Cur) = (%5hu / %5hu)\n %27s  TargetYx10 (New/Cur/CurY/PreY/IR Consider)= (%4u / %4u / %4u / %4u / %4u)\n %27s  RatioDiff = %4d (%6d), Diff = %4d, Min = %4d, Ratio = %4hu\n",
                    __FUNCTION__, pRgbirParam->bEnable, pRgbirParam->u2TotalMaxLimit, pRgbirParam->u2IRFeedBakckRatioMinLimit,
                    " ", pRgbirParam->u2IRAvg, handle->uIRHistMaxY, pRgbirParam->u2HistIRTop, pRgbirParam->u2HistYTop,
                    " ", u4RatioToIRMax, u4VriationRatio_Ori, u4VriationRatio_IRConsidered,
                    " ", pRgbirParam->u2IRFeedBakckRatioPre, pRgbirParam->u2IRFeedBakckRatio,
                    " ", u4NewTarYx10, u4CurTarYx10, u4CurYx10, handle->u4PredYx10, u4NewTargetIRConsidered,
                    " ", i4RatioDiff,
                    log2(CAM_OS_MAX(CAM_OS_MAX(CAM_OS_MAX(u4CurYx10, u2YOffset) + i4RatioDiff, u4NewTarYx10), 1)) * 16384
                    - log2(CAM_OS_MAX(CAM_OS_MAX(u4CurYx10, u2YOffset), 1)) * 16384,
                    i4Diff, i4Min, handle->u2CnvgRatio);
    }

    handle->u4PredYx10 = u4NewTarYx10;
    handle->i4SmoothDeltaEV = log2(CAM_OS_MAX(CAM_OS_MAX(CAM_OS_MAX(u4CurYx10, u2YOffset) + i4RatioDiff, u4NewTarYx10), 1)) * 16384
                    - log2(CAM_OS_MAX(CAM_OS_MAX(u4CurYx10, u2YOffset), 1)) * 16384;

    if (handle->u2DbgLevel & 0x200)
        CamOsPrintf("======================================== [%27s] -  End  ========================================\n", __FUNCTION__);

    return 0;
}

MS_S32 pAE_CalIntpApex(cam_ae_handle_t *handle, MS_S32 i4BVxBASE)
{
    MS_S32 i4X1, i4X2;
    MS_U64 u8X1, u8X2;
    MS_U64 nRemainder = 0;
    MS_U8 bRunNewWay;
    AE_CAL_EXPO *pCalExpoApex = &handle->strCalLongExpo;
    AE_APEX_EXPO *pOutExpoApex = &handle->strNextLongExpo;
    AE_EXPOVAL *pOutExpoValue = &handle->strPlainLongExpo;

    pCalExpoApex->i4TargetBV = i4BVxBASE;
    handle->pAE_CalApexTblIdx(handle, pCalExpoApex);

    i4X1 = handle->strApexLongExpoTbl.Points[pCalExpoApex->Lower].i4BVxBASE;
    i4X2 = handle->strApexLongExpoTbl.Points[pCalExpoApex->Upper].i4BVxBASE;
    pOutExpoApex->i4AVxBASE = Interp(i4X1, i4X2, handle->strApexLongExpoTbl.Points[pCalExpoApex->Lower].i4AVxBASE,
                                     handle->strApexLongExpoTbl.Points[pCalExpoApex->Upper].i4AVxBASE, i4BVxBASE);
    pOutExpoApex->i4TVxBASE = Interp(i4X1, i4X2, handle->strApexLongExpoTbl.Points[pCalExpoApex->Lower].i4TVxBASE,
                                     handle->strApexLongExpoTbl.Points[pCalExpoApex->Upper].i4TVxBASE, i4BVxBASE);
    pOutExpoApex->i4SSVxBASE = Interp(i4X1, i4X2, handle->strApexLongExpoTbl.Points[pCalExpoApex->Lower].i4SSVxBASE,
                                      handle->strApexLongExpoTbl.Points[pCalExpoApex->Upper].i4SSVxBASE, i4BVxBASE);
    pOutExpoApex->i4DSVxBASE = Interp(i4X1, i4X2, handle->strApexLongExpoTbl.Points[pCalExpoApex->Lower].i4DSVxBASE,
                                      handle->strApexLongExpoTbl.Points[pCalExpoApex->Upper].i4DSVxBASE, i4BVxBASE);
    pOutExpoApex->i4BVxBASE = i4BVxBASE;

    bRunNewWay = (handle->u2DbgLevel & 0x10)
              && (handle->strPlainLongExpoTbl.ExpoTbl[pCalExpoApex->Lower].u2FNumx10 == handle->strPlainLongExpoTbl.ExpoTbl[pCalExpoApex->Upper].u2FNumx10)
              && (((handle->strPlainLongExpoTbl.ExpoTbl[pCalExpoApex->Lower].u4USec == handle->strPlainLongExpoTbl.ExpoTbl[pCalExpoApex->Upper].u4USec)
                   && (handle->strPlainLongExpoTbl.ExpoTbl[pCalExpoApex->Lower].u4SensorGain == handle->strPlainLongExpoTbl.ExpoTbl[pCalExpoApex->Upper].u4SensorGain))
                  || ((handle->strPlainLongExpoTbl.ExpoTbl[pCalExpoApex->Lower].u4USec == handle->strPlainLongExpoTbl.ExpoTbl[pCalExpoApex->Upper].u4USec)
                      && (handle->strApexLongExpoTbl.Points[pCalExpoApex->Lower].i4DSVxBASE == handle->strApexLongExpoTbl.Points[pCalExpoApex->Upper].i4DSVxBASE))
                  || ((handle->strPlainLongExpoTbl.ExpoTbl[pCalExpoApex->Lower].u4SensorGain == handle->strPlainLongExpoTbl.ExpoTbl[pCalExpoApex->Upper].u4SensorGain)
                      && (handle->strApexLongExpoTbl.Points[pCalExpoApex->Lower].i4DSVxBASE == handle->strApexLongExpoTbl.Points[pCalExpoApex->Upper].i4DSVxBASE)));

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

        if (handle->u2DbgLevel & 0x1000)
        {
            CamOsPrintf("[%20s] FN : Min/Current/Max = %10hu / %10lu / %10lu\n", __FUNCTION__,
                        pOutExpoValue->u2HWMinAperture, pOutExpoValue->u2Fnx10, pOutExpoValue->u2HWMaxAperture);
        }
        if (handle->u2DbgLevel & 0x1000)
        {
            CamOsPrintf("[%20s] ST : Min/Current/Max = %10hu / %10lu / %10lu\n", "          ",
                        pOutExpoValue->u2MinShutter, pOutExpoValue->u4SensorUSec, pOutExpoValue->u4MaxShutter);
        }
        if (handle->u2DbgLevel & 0x1000)
        {
            CamOsPrintf("[%20s] SG : Min/Current/Max = %10hu / %10lu / %10lu\n", "          ",
                        pOutExpoValue->u2MinSensorGain, pOutExpoValue->u4SensorGain, pOutExpoValue->u4MaxSensorGain);
        }
        if (handle->u2DbgLevel & 0x1000)
        {
            CamOsPrintf("[%20s] DG : Min/Current/Max = %10hu / %10lu / %10lu\n", "          ",
                        pOutExpoValue->u2MinISPGain, pOutExpoValue->u4ISPGain, pOutExpoValue->u4MaxISPGain);
        }
        if (handle->u2DbgLevel & 0x1000)
        {
            CamOsPrintf("[%20s] TE : Min/Current/Max = %10llu / %10llu / %10llu\n", "          ",
                        u8X2, pOutExpoValue->u8TargetTotalEnergy, u8X1);
        }
        if (handle->u2DbgLevel & 0x1000)
        {
            AE_EXPOVAL TempExpoValue = {1024, 1024, 1024, 1024, 1024, 1024, 33333, 33333, 18, 18, 1024, 1024, 29660, MS_FALSE,
                                        10, 22, 1024, 1024, 60, 262144, 65536, 100000, 60, 1024, 100000, 65536, 29660, 262144};

            AE_ConvertNextExpoToExpoVal(handle, *pOutExpoApex, &TempExpoValue);
            if (handle->u2DbgLevel & 0x1000)
            {
                CamOsPrintf("[%20s] FN/ST/SG/DG : New - Old = %2hu/%6lu/%6lu/%6lu - %2hu/%6lu/%6lu/%6lu = %2d/%6d/%6d/%6d\n\n", "          ",
                            pOutExpoValue->u2Fnx10, pOutExpoValue->u4SensorUSec, pOutExpoValue->u4SensorGain, pOutExpoValue->u4ISPGain,
                            TempExpoValue.u2Fnx10, TempExpoValue.u4SensorUSec, TempExpoValue.u4SensorGain, TempExpoValue.u4ISPGain,
                            (MS_S16)pOutExpoValue->u2Fnx10 - (MS_S16)TempExpoValue.u2Fnx10, pOutExpoValue->u4SensorUSec - TempExpoValue.u4SensorUSec,
                            pOutExpoValue->u4SensorGain - TempExpoValue.u4SensorGain, pOutExpoValue->u4ISPGain - TempExpoValue.u4ISPGain);
            }
        }
    }
    else
    {
        AE_ConvertNextExpoToExpoVal(handle, *pOutExpoApex, pOutExpoValue);
    }

    return 0;
}

MS_S32 pAE_CalIntpApexShort(cam_ae_handle_t *handle, MS_S32 i4BVxBASE, MS_U64 u8TargetEnergy)
{
    MS_S32 i4X1, i4X2;
    MS_U64 u8X1 = 0, u8X2 = 0;
    MS_U64 nRemainder = 0;
    MS_U8 bRunNewWay;
    AE_CAL_EXPO *pCalExpoShortApex = &handle->strCalShortExpo;
    AE_APEX_EXPO *pOutExpoShortApex = &handle->strNextShortExpo;
    AE_EXPOVAL *pOutExpoShortValue = &handle->strPlainShortExpo;

    pCalExpoShortApex->i4TargetBV = i4BVxBASE;
    handle->pAE_CalApexTblIdxShort(handle, pCalExpoShortApex);

    i4X1 = handle->strApexShortExpoTbl.Points[pCalExpoShortApex->Lower].i4BVxBASE;
    i4X2 = handle->strApexShortExpoTbl.Points[pCalExpoShortApex->Upper].i4BVxBASE;
    if (handle->u2DbgLevel & 0x10)
    {
        u8X1 = handle->strPlainShortExpoTbl.TotalE[pCalExpoShortApex->Lower];
        u8X2 = handle->strPlainShortExpoTbl.TotalE[pCalExpoShortApex->Upper];
    }

    pOutExpoShortApex->i4AVxBASE = Interp(i4X1, i4X2, handle->strApexShortExpoTbl.Points[pCalExpoShortApex->Lower].i4AVxBASE,
                                          handle->strApexShortExpoTbl.Points[pCalExpoShortApex->Upper].i4AVxBASE, i4BVxBASE);
    pOutExpoShortApex->i4TVxBASE = Interp(i4X1, i4X2, handle->strApexShortExpoTbl.Points[pCalExpoShortApex->Lower].i4TVxBASE,
                                          handle->strApexShortExpoTbl.Points[pCalExpoShortApex->Upper].i4TVxBASE, i4BVxBASE);
    pOutExpoShortApex->i4SSVxBASE = Interp(i4X1, i4X2, handle->strApexShortExpoTbl.Points[pCalExpoShortApex->Lower].i4SSVxBASE,
                                           handle->strApexShortExpoTbl.Points[pCalExpoShortApex->Upper].i4SSVxBASE, i4BVxBASE);
    pOutExpoShortApex->i4DSVxBASE = Interp(i4X1, i4X2, handle->strApexShortExpoTbl.Points[pCalExpoShortApex->Lower].i4DSVxBASE,
                                           handle->strApexShortExpoTbl.Points[pCalExpoShortApex->Upper].i4DSVxBASE, i4BVxBASE);
    pOutExpoShortApex->i4BVxBASE = i4BVxBASE;

    bRunNewWay = (handle->u2DbgLevel & 0x10)
              && (handle->strPlainShortExpoTbl.ExpoTbl[pCalExpoShortApex->Lower].u2FNumx10 == handle->strPlainShortExpoTbl.ExpoTbl[pCalExpoShortApex->Upper].u2FNumx10)
              && (((handle->strPlainShortExpoTbl.ExpoTbl[pCalExpoShortApex->Lower].u4USec == handle->strPlainShortExpoTbl.ExpoTbl[pCalExpoShortApex->Upper].u4USec)
                   && (handle->strPlainShortExpoTbl.ExpoTbl[pCalExpoShortApex->Lower].u4SensorGain == handle->strPlainShortExpoTbl.ExpoTbl[pCalExpoShortApex->Upper].u4SensorGain))
                  || ((handle->strPlainShortExpoTbl.ExpoTbl[pCalExpoShortApex->Lower].u4USec == handle->strPlainShortExpoTbl.ExpoTbl[pCalExpoShortApex->Upper].u4USec)
                      && (handle->strApexShortExpoTbl.Points[pCalExpoShortApex->Lower].i4DSVxBASE == handle->strApexShortExpoTbl.Points[pCalExpoShortApex->Upper].i4DSVxBASE))
                  || ((handle->strPlainShortExpoTbl.ExpoTbl[pCalExpoShortApex->Lower].u4SensorGain == handle->strPlainShortExpoTbl.ExpoTbl[pCalExpoShortApex->Upper].u4SensorGain)
                      && (handle->strApexShortExpoTbl.Points[pCalExpoShortApex->Lower].i4DSVxBASE == handle->strApexShortExpoTbl.Points[pCalExpoShortApex->Upper].i4DSVxBASE)));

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

    if (pCalExpoApex->i4TargetBV >= handle->strApexLongExpoTbl.Points[0].i4BVxBASE)
    {
        pCalExpoApex->Upper = 0;
        pCalExpoApex->Lower = 0;
    }
    else if (pCalExpoApex->i4TargetBV <= handle->strApexLongExpoTbl.Points[uNumPoints - 1].i4BVxBASE)
    {
        pCalExpoApex->Lower = uNumPoints - 1;
        pCalExpoApex->Upper = uNumPoints - 1;
    }
    else
    {
        for (idx = 0; idx < uNumPoints; idx++)
        {
            if ((pCalExpoApex->i4TargetBV < handle->strApexLongExpoTbl.Points[idx].i4BVxBASE)
                && (pCalExpoApex->i4TargetBV >= handle->strApexLongExpoTbl.Points[idx + 1].i4BVxBASE))
            {
                pCalExpoApex->Upper = idx;
                pCalExpoApex->Lower = idx + 1;
                break;
            }
        }
    }

    if ((handle->SyncFrameCnt != 0) && (handle->u2DbgLevel & 0x2))
    {
        CamOsPrintf("[%20s][%4d] : BV = %7d, Total Number = %2hu, Upper = %2d(%7d), Lower = %2d(%7d)\n", __FUNCTION__, 3511,
                    pCalExpoApex->i4TargetBV, handle->strApexLongExpoTbl.u2NumPoints,
                    pCalExpoApex->Upper, handle->strApexLongExpoTbl.Points[pCalExpoApex->Upper].i4BVxBASE,
                    pCalExpoApex->Lower, handle->strApexLongExpoTbl.Points[pCalExpoApex->Lower].i4BVxBASE);
    }

    return 0;
}

MS_S32 pAE_CalApexTblIdxShort(cam_ae_handle_t *handle, AE_CAL_EXPO *pCalShortExpoApex)
{
    MS_U8 idx;
    MS_U8 uNumPoints;

    uNumPoints = handle->pAE_GetExpTblMaxIdxShort(handle);

    if (pCalShortExpoApex->i4TargetBV >= handle->strApexShortExpoTbl.Points[0].i4BVxBASE)
    {
        pCalShortExpoApex->Upper = 0;
        pCalShortExpoApex->Lower = 0;
    }
    else if (pCalShortExpoApex->i4TargetBV <= handle->strApexShortExpoTbl.Points[uNumPoints - 1].i4BVxBASE)
    {
        pCalShortExpoApex->Lower = uNumPoints - 1;
        pCalShortExpoApex->Upper = uNumPoints - 1;
    }
    else
    {
        for (idx = 0; idx < uNumPoints; idx++)
        {
            if ((pCalShortExpoApex->i4TargetBV < handle->strApexShortExpoTbl.Points[idx].i4BVxBASE)
                && (pCalShortExpoApex->i4TargetBV >= handle->strApexShortExpoTbl.Points[idx + 1].i4BVxBASE))
            {
                pCalShortExpoApex->Upper = idx;
                pCalShortExpoApex->Lower = idx + 1;
                break;
            }
        }
    }

    if ((handle->SyncFrameCnt != 0) && (handle->u2DbgLevel & 0x2))
    {
        CamOsPrintf("[%20s] %4d : BV = %7d, Total Number = %2hu, Upper = %2d(%7d), Lower = %2d(%7d)\n", __FUNCTION__, 3586,
                    pCalShortExpoApex->i4TargetBV, handle->strApexShortExpoTbl.u2NumPoints,
                    pCalShortExpoApex->Upper, handle->strApexShortExpoTbl.Points[pCalShortExpoApex->Upper].i4BVxBASE,
                    pCalShortExpoApex->Lower, handle->strApexShortExpoTbl.Points[pCalShortExpoApex->Lower].i4BVxBASE);
    }

    return 0;
}

static MS_S32 pAE_CalApexAuto2(cam_ae_handle_t *handle, MS_U8 Lower, MS_U8 Upper, AE_APEX_EXPO *pOutExpoApex, AE_EXPOVAL *pOutExpo)
{
    MS_S32 i4AVResL, i4TVResL, i4SSVResL, i4DSVResL;
    MS_S32 i4AVResU, i4TVResU, i4SSVResU, i4DSVResU;
    MS_S32 i4AVOut = 0, i4TVOut = 0, i4SSVOut = 0, i4DSVOut = 0;
    MS_S32 i4Delta = 0;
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
        if (handle->strApexLongExpoTbl.Points[Upper].i4AVxBASE != handle->strApexLongExpoTbl.Points[Lower].i4AVxBASE)
        {
            i4AVResL = pOutExpoApex->i4AVxBASE - handle->strApexLongExpoTbl.Points[Lower].i4AVxBASE;
            i4TVResL = pOutExpoApex->i4TVxBASE - handle->strApexLongExpoTbl.Points[Lower].i4TVxBASE;
            i4SSVResL = handle->strApexLongExpoTbl.Points[Lower].i4SSVxBASE - pOutExpoApex->i4SSVxBASE;
            i4DSVResL = handle->strApexLongExpoTbl.Points[Lower].i4DSVxBASE + 0x4000 - pOutExpoApex->i4DSVxBASE;
            i4AVResU = handle->strApexLongExpoTbl.Points[Upper].i4AVxBASE - pOutExpoApex->i4AVxBASE;
            i4TVResU = handle->strApexLongExpoTbl.Points[Upper].i4TVxBASE - pOutExpoApex->i4TVxBASE;
            i4SSVResU = pOutExpoApex->i4SSVxBASE - handle->strApexLongExpoTbl.Points[Upper].i4SSVxBASE;
            i4DSVResU = pOutExpoApex->i4DSVxBASE - handle->strApexLongExpoTbl.Points[Upper].i4DSVxBASE;

            if ((i4TVResL + i4SSVResL + i4DSVResL >= i4AVResU) && (i4SSVResL + i4DSVResL >= 0x2000))
            {
                i4AVOut = i4AVResU;
                i4Delta = -i4AVResU;
                if (handle->u2DbgLevel & 0x10)
                {
                    u4ApectureOut = handle->strPlainLongExpoTbl.ExpoTbl[Upper].u2FNumx10;
                    u4EnergyRatio = u4ApectureResU;
                }

                if (abs(i4Delta) < i4TVResL)
                {
                    if (i4TVResL > 0)
                    {
                        i4TVOut = i4Delta;
                        i4Delta = 0;
                    }
                }
                else
                {
                    i4TVOut = -i4TVResL;
                    i4Delta += i4TVResL;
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

                if (abs(i4Delta) < i4SSVResL)
                {
                    if (i4SSVResL > 0)
                    {
                        i4SSVOut = i4Delta;
                        i4Delta = 0;
                    }
                }
                else
                {
                    i4SSVOut = i4SSVResL;
                    i4Delta -= i4SSVResL;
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

                if (abs(i4Delta) < i4DSVResL)
                {
                    if (i4DSVResL > 0)
                    {
                        i4DSVOut = i4Delta;
                        i4Delta = 0;
                    }
                }
                else
                {
                    i4DSVOut = i4DSVResL;
                    i4Delta -= i4DSVResL;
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

                pOutExpoApex->i4AVxBASE += i4AVOut;
                pOutExpoApex->i4TVxBASE += i4TVOut;
                pOutExpoApex->i4SSVxBASE += i4SSVOut;
                pOutExpoApex->i4DSVxBASE += i4DSVOut;
                if (handle->u2DbgLevel & 0x10)
                {
                    pOutExpo->u4SensorGain = u4SensorGainOut;
                    pOutExpo->u2Fnx10 = u4ApectureOut;
                    pOutExpo->u4SensorUSec = u4ShutterOut;
                    pOutExpo->u4ISPGain = u4ISPGainOut;
                }
            }
            else if ((i4TVResU + i4SSVResU + i4DSVResU >= i4AVResL) && (i4SSVResU + i4DSVResU >= 0x4000))
            {
                i4AVOut = i4AVResL;
                i4Delta = -i4AVResL;
                if (handle->u2DbgLevel & 0x10)
                {
                    u4ApectureOut = handle->strPlainLongExpoTbl.ExpoTbl[Lower].u2FNumx10;
                    u4EnergyRatio = u4ApectureResL;
                }

                if (abs(i4Delta) < i4TVResU)
                {
                    if (i4TVResU > 0)
                    {
                        i4TVOut = i4Delta;
                        i4Delta = 0;
                    }
                }
                else
                {
                    i4TVOut = -i4TVResU;
                    i4Delta += i4TVResU;
                }
                if (handle->u2DbgLevel & 0x10)
                {
                    if (u4ShutterResU > u4EnergyRatio)
                    {
                        if (u4ShutterResU > 1024)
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

                if (abs(i4Delta) < i4SSVResU)
                {
                    if (i4SSVResU > 0)
                    {
                        i4SSVOut = i4Delta;
                        i4Delta = 0;
                    }
                }
                else
                {
                    i4SSVOut = i4SSVResU;
                    i4Delta -= i4SSVResU;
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

                if (abs(i4Delta) < i4DSVResU)
                {
                    if (i4DSVResU > 0)
                    {
                        i4DSVOut = i4Delta;
                        i4Delta = 0;
                    }
                }
                else
                {
                    i4DSVOut = i4DSVResU;
                    i4Delta -= i4DSVResU;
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

                pOutExpoApex->i4AVxBASE -= i4AVOut;
                pOutExpoApex->i4TVxBASE -= i4TVOut;
                pOutExpoApex->i4SSVxBASE -= i4SSVOut;
                pOutExpoApex->i4DSVxBASE -= i4DSVOut;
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
        MS_S32 i4MaxTV;
        MS_S32 i4MinTV;
        MS_S32 i4MinSSV;
        MS_S32 i4MaxSSV;
        MS_S32 i4MinDSV;
        MS_S32 i4MaxDSV;
        MS_S32 i4MinAV;
        MS_S32 i4MaxAV;
        MS_S32 i4NewAV;
        MS_S32 i4AVDiff;
        MS_S32 i4TV;
        MS_S32 i4SSV;
        MS_S32 i4MinTotalDSV;
        MS_S32 i4MaxTotalDSV;
        MS_S32 i4DSV;
        AE_APEX_EXPO strInputExpo;

        NumPoints = handle->pAE_GetExpTblMaxIdx(handle);
        i4MaxTV = handle->strApexLongExpoTbl.Points[0].i4TVxBASE;
        i4MinTV = handle->strApexLongExpoTbl.Points[NumPoints - 1].i4TVxBASE;
        i4MinSSV = handle->strApexLongExpoTbl.Points[0].i4SSVxBASE;
        i4MaxSSV = handle->strApexLongExpoTbl.Points[NumPoints - 1].i4SSVxBASE;
        i4MinDSV = handle->strApexLongExpoTbl.Points[0].i4DSVxBASE;
        i4MaxDSV = handle->strApexLongExpoTbl.Points[NumPoints - 1].i4DSVxBASE;
        i4MinAV = handle->strApexLongExpoTbl.Points[0].i4AVxBASE;
        i4MaxAV = handle->strApexLongExpoTbl.Points[NumPoints - 1].i4AVxBASE;

        i4NewAV = handle->pAE_FindClosestAV(handle, pOutExpoApex->i4AVxBASE, 2, 0);
        strInputExpo = *pOutExpoApex;
        pOutExpoApex->i4AVxBASE = i4NewAV;

        i4TV = strInputExpo.i4AVxBASE + strInputExpo.i4TVxBASE - i4NewAV;
        if (i4TV < i4MinTV)
        {
            i4AVDiff = i4TV - i4MinTV;
            pOutExpoApex->i4TVxBASE = i4MinTV;
        }
        else if (i4TV > i4MaxTV)
        {
            i4AVDiff = i4TV - i4MaxTV;
            pOutExpoApex->i4TVxBASE = i4MaxTV;
        }
        else
        {
            pOutExpoApex->i4TVxBASE = i4TV;
            i4AVDiff = 0;
        }

        i4SSV = strInputExpo.i4SSVxBASE - i4AVDiff;
        if (i4SSV < i4MinSSV)
        {
            i4AVDiff = i4SSV - i4MinSSV;
            pOutExpoApex->i4SSVxBASE = i4MinSSV;
        }
        else if (i4SSV > i4MaxSSV)
        {
            i4AVDiff = i4SSV - i4MaxSSV;
            pOutExpoApex->i4SSVxBASE = i4MaxSSV;
        }
        else
        {
            pOutExpoApex->i4SSVxBASE = i4SSV;
            i4AVDiff = 0;
        }

        i4DSV = i4AVDiff + strInputExpo.i4DSVxBASE;
        i4MinTotalDSV = i4MinDSV;
        i4MaxTotalDSV = i4MaxDSV + 0x4000;
        if (i4DSV < i4MinTotalDSV)
        {
            i4AVDiff = i4DSV - i4MinTotalDSV;
            pOutExpoApex->i4DSVxBASE = i4MinTotalDSV;
        }
        else if (i4DSV > i4MaxTotalDSV)
        {
            i4AVDiff = i4DSV - i4MaxTotalDSV;
            pOutExpoApex->i4DSVxBASE = i4MaxTotalDSV;
        }
        else
        {
            pOutExpoApex->i4DSVxBASE = i4DSV;
            i4AVDiff = 0;
        }

        pOutExpoApex->i4BVxBASE = pOutExpoApex->i4AVxBASE + pOutExpoApex->i4TVxBASE - (pOutExpoApex->i4SSVxBASE + pOutExpoApex->i4DSVxBASE);
        if (i4AVDiff != 0)
        {
            CamOsPrintf("MAV:%u, Max/Min TV:%u,%u, SSV:%u,%u, DSV:%u,%u, AV:%u,%u, AV/TV/SV Input:%u,%u,%u Output:%u,%u,%u\n",
                        handle->strManualLongExp.i4AVxBASE, i4MaxTV, i4MinTV, i4MaxSSV, i4MinSSV, i4MaxDSV, i4MinDSV, i4MaxAV, i4MinAV,
                        strInputExpo.i4AVxBASE, strInputExpo.i4TVxBASE, strInputExpo.i4SSVxBASE + strInputExpo.i4DSVxBASE,
                        pOutExpoApex->i4AVxBASE, pOutExpoApex->i4TVxBASE, pOutExpoApex->i4SSVxBASE + pOutExpoApex->i4DSVxBASE);
            CamOsPrintf("[%s] i4AVDiff:%u\n", __FUNCTION__, i4AVDiff);
        }
    }

    pOutExpoApex->i4BVxBASE = pOutExpoApex->i4AVxBASE + pOutExpoApex->i4TVxBASE - pOutExpoApex->i4SSVxBASE - pOutExpoApex->i4DSVxBASE;

    if ((handle->SyncFrameCnt != 0) && (handle->u2DbgLevel & 0x2))
    {
        CamOsPrintf("[%20s][%4d] Band = %2d, (PredY/TargetY/CurY)x10 = %4u,%4u,%4u IntpBV = %6d, Delta = %6d, ResOut = %4d,%4d,%4d,%4d\n", __FUNCTION__, 3988,
                    handle->eFlicker, handle->u4PredYx10, handle->u4SceneTargetx10, handle->u4CurYx10[0][handle->uCurYSyncIdx],
                    pOutExpoApex->i4BVxBASE, i4Delta, i4AVOut, i4TVOut, i4SSVOut, i4DSVOut);
    }

    return 0;
}

static MS_S32 pAE_CalApexAV2(cam_ae_handle_t *handle, MS_U8 Lower, MS_U8 Upper, AE_APEX_EXPO *pOutExpo)
{
    MS_U8 NumPoints;
    MS_S32 i4MaxTV;
    MS_S32 i4MinTV;
    MS_S32 i4MinSSV;
    MS_S32 i4MaxSSV;
    MS_S32 i4MinDSV;
    MS_S32 i4MaxDSV;
    MS_S32 i4MinAV;
    MS_S32 i4MaxAV;
    MS_S32 i4AVDiff;
    MS_S32 i4NewAV;
    MS_S32 i4TV;
    MS_S32 i4SSV;
    MS_S32 i4MinTotalDSV;
    MS_S32 i4MaxTotalDSV;
    MS_S32 i4DSV;
    AE_APEX_EXPO strInputExpo;

    NumPoints = handle->pAE_GetExpTblMaxIdx(handle);
    i4MaxTV = handle->strApexLongExpoTbl.Points[0].i4TVxBASE;
    i4MinTV = handle->strApexLongExpoTbl.Points[NumPoints - 1].i4TVxBASE;
    i4MinSSV = handle->strApexLongExpoTbl.Points[0].i4SSVxBASE;
    i4MaxSSV = handle->strApexLongExpoTbl.Points[NumPoints - 1].i4SSVxBASE;
    i4MinDSV = handle->strApexLongExpoTbl.Points[0].i4DSVxBASE;
    i4MaxDSV = handle->strApexLongExpoTbl.Points[NumPoints - 1].i4DSVxBASE;
    i4MinAV = handle->strApexLongExpoTbl.Points[0].i4AVxBASE;
    i4MaxAV = handle->strApexLongExpoTbl.Points[NumPoints - 1].i4AVxBASE;

    if (handle->strManualLongExp.i4AVxBASE > i4MinAV)
        handle->strManualLongExp.i4AVxBASE = i4MinAV;
    else if (handle->strManualLongExp.i4AVxBASE < i4MaxAV)
        handle->strManualLongExp.i4AVxBASE = i4MaxAV;

    i4NewAV = handle->pAE_FindClosestAV(handle, handle->strManualLongExp.i4AVxBASE, 2, 0);
    strInputExpo = *pOutExpo;
    pOutExpo->i4AVxBASE = i4NewAV;

    i4TV = strInputExpo.i4TVxBASE + strInputExpo.i4AVxBASE - i4NewAV;
    if (i4TV < i4MinTV)
    {
        i4AVDiff = i4TV - i4MinTV;
        pOutExpo->i4TVxBASE = i4MinTV;
    }
    else if (i4TV > i4MaxTV)
    {
        i4AVDiff = i4TV - i4MaxTV;
        pOutExpo->i4TVxBASE = i4MaxTV;
    }
    else
    {
        pOutExpo->i4TVxBASE = i4TV;
        i4AVDiff = 0;
    }

    i4SSV = strInputExpo.i4SSVxBASE - i4AVDiff;
    if (i4SSV < i4MinSSV)
    {
        i4AVDiff = i4SSV - i4MinSSV;
        pOutExpo->i4SSVxBASE = i4MinSSV;
    }
    else if (i4SSV > i4MaxSSV)
    {
        i4AVDiff = i4SSV - i4MaxSSV;
        pOutExpo->i4SSVxBASE = i4MaxSSV;
    }
    else
    {
        pOutExpo->i4SSVxBASE = i4SSV;
        i4AVDiff = 0;
    }

    i4DSV = i4AVDiff + strInputExpo.i4DSVxBASE;
    i4MinTotalDSV = i4MinDSV;
    i4MaxTotalDSV = i4MaxDSV + 0x4000;
    if (i4DSV < i4MinTotalDSV)
    {
        i4AVDiff = i4DSV - i4MinTotalDSV;
        pOutExpo->i4DSVxBASE = i4MinTotalDSV;
    }
    else if (i4DSV > i4MaxTotalDSV)
    {
        i4AVDiff = i4DSV - i4MaxTotalDSV;
        pOutExpo->i4DSVxBASE = i4MaxTotalDSV;
    }
    else
    {
        pOutExpo->i4DSVxBASE = i4DSV;
        i4AVDiff = 0;
    }

    pOutExpo->i4BVxBASE = pOutExpo->i4AVxBASE + pOutExpo->i4TVxBASE - (pOutExpo->i4SSVxBASE + pOutExpo->i4DSVxBASE);
    if (i4AVDiff != 0)
    {
        CamOsPrintf("MAV:%u, Max/Min TV:%u,%u, SSV:%u,%u, DSV:%u,%u, AV:%u,%u, AV/TV/SV Input:%u,%u,%u Output:%u,%u,%u\n",
                    handle->strManualLongExp.i4AVxBASE, i4MaxTV, i4MinTV, i4MaxSSV, i4MinSSV, i4MaxDSV, i4MinDSV, i4MaxAV, i4MinAV,
                    strInputExpo.i4AVxBASE, strInputExpo.i4TVxBASE, strInputExpo.i4SSVxBASE + strInputExpo.i4DSVxBASE,
                    pOutExpo->i4AVxBASE, pOutExpo->i4TVxBASE, pOutExpo->i4SSVxBASE + pOutExpo->i4DSVxBASE);
        CamOsPrintf("[%s] i4AVDiff:%u\n", __FUNCTION__, i4AVDiff);
    }

    return 0;
}

static MS_S32 pAE_CalApexSV2(cam_ae_handle_t *handle, MS_U8 Lower, MS_U8 Upper, AE_APEX_EXPO *pOutExpo)
{
    MS_U8 NumPoints;
    MS_S32 i4MaxTV;
    MS_S32 i4MinTV;
    MS_S32 i4MinSSV;
    MS_S32 i4MaxSSV;
    MS_S32 i4MinDSV;
    MS_S32 i4MaxDSV;
    MS_S32 i4MaxBV;
    MS_S32 i4MinBV;
    MS_S32 i4NewAV;
    MS_S32 i4TV;
    MS_S32 i4SVDiff;
    MS_U8 mode;
    AE_APEX_EXPO strInputExpo;

    NumPoints = handle->pAE_GetExpTblMaxIdx(handle);
    i4MaxTV = handle->strApexLongExpoTbl.Points[0].i4TVxBASE;
    i4MinTV = handle->strApexLongExpoTbl.Points[NumPoints - 1].i4TVxBASE;
    i4MinSSV = handle->strApexLongExpoTbl.Points[0].i4SSVxBASE;
    i4MaxSSV = handle->strApexLongExpoTbl.Points[NumPoints - 1].i4SSVxBASE;
    i4MinDSV = handle->strApexLongExpoTbl.Points[0].i4DSVxBASE;
    i4MaxDSV = handle->strApexLongExpoTbl.Points[NumPoints - 1].i4DSVxBASE;
    i4MaxBV = handle->strApexLongExpoTbl.Points[0].i4BVxBASE;
    i4MinBV = handle->strApexLongExpoTbl.Points[NumPoints - 1].i4BVxBASE;
    i4TV = pOutExpo->i4TVxBASE;

    if (handle->strManualLongExp.i4SSVxBASE > i4MaxSSV)
        handle->strManualLongExp.i4SSVxBASE = i4MaxSSV;
    else if (handle->strManualLongExp.i4SSVxBASE < i4MinSSV)
        handle->strManualLongExp.i4SSVxBASE = i4MinSSV;
    if (handle->strManualLongExp.i4DSVxBASE > i4MaxDSV)
        handle->strManualLongExp.i4DSVxBASE = i4MaxDSV;
    else if (handle->strManualLongExp.i4DSVxBASE < i4MinDSV)
        handle->strManualLongExp.i4DSVxBASE = i4MinDSV;

    strInputExpo = *pOutExpo;
    i4SVDiff = handle->strManualLongExp.i4SSVxBASE + handle->strManualLongExp.i4DSVxBASE - (strInputExpo.i4SSVxBASE + strInputExpo.i4DSVxBASE);

    if (handle->strManualLongExp.i4SSVxBASE > i4MaxSSV)
        pOutExpo->i4SSVxBASE = i4MaxSSV;
    else if (handle->strManualLongExp.i4SSVxBASE < i4MinSSV)
        pOutExpo->i4SSVxBASE = i4MinSSV;
    else
        pOutExpo->i4SSVxBASE = handle->strManualLongExp.i4SSVxBASE;
    if (handle->strManualLongExp.i4DSVxBASE > i4MaxDSV)
        pOutExpo->i4DSVxBASE = i4MaxDSV;
    else if (handle->strManualLongExp.i4DSVxBASE < i4MinDSV)
        pOutExpo->i4DSVxBASE = i4MinDSV;
    else
        pOutExpo->i4DSVxBASE = handle->strManualLongExp.i4DSVxBASE;

    if (strInputExpo.i4TVxBASE + strInputExpo.i4AVxBASE + i4SVDiff > i4MaxBV + i4MinSSV + i4MinDSV)
        i4SVDiff = i4MaxBV + i4MinSSV + i4MinDSV - (strInputExpo.i4TVxBASE + strInputExpo.i4AVxBASE);
    if (strInputExpo.i4TVxBASE + strInputExpo.i4AVxBASE + i4SVDiff < i4MinBV + i4MaxSSV + i4MaxDSV)
        i4SVDiff = i4MinBV + i4MaxSSV + i4MaxDSV - (strInputExpo.i4TVxBASE + strInputExpo.i4AVxBASE);

    i4NewAV = strInputExpo.i4AVxBASE;
    mode = 2;
    if ((i4TV + i4SVDiff < i4MinTV) || (i4TV + i4SVDiff > i4MaxTV))
    {
        i4NewAV += i4SVDiff;
        mode = (i4SVDiff >= 0) ? 1 : 0;
    }
    i4NewAV = handle->pAE_FindClosestAV(handle, i4NewAV, mode, 0);

    i4TV = i4TV + i4SVDiff + i4NewAV - pOutExpo->i4AVxBASE;
    pOutExpo->i4AVxBASE = i4NewAV;
    if (i4TV < i4MinTV)
    {
        i4SVDiff = i4TV - i4MinTV;
        pOutExpo->i4TVxBASE = i4MinTV;
    }
    else if (i4TV > i4MaxTV)
    {
        i4SVDiff = i4TV - i4MaxTV;
        pOutExpo->i4TVxBASE = i4MaxTV;
    }
    else
    {
        pOutExpo->i4TVxBASE = i4TV;
        i4SVDiff = 0;
    }

    pOutExpo->i4BVxBASE = pOutExpo->i4AVxBASE + pOutExpo->i4TVxBASE - (pOutExpo->i4SSVxBASE + pOutExpo->i4DSVxBASE);
    CamOsPrintf("MSV:%d, i4SVDiff:%d Max/Min TV:%d,%d, SSV:%d,%d, DSV:%d,%d, AV/TV/SV Input:%d,%d,%d Output:%d,%d,%d \n",
                handle->strManualLongExp.i4SSVxBASE + handle->strManualLongExp.i4DSVxBASE, i4SVDiff, i4MaxTV, i4MinTV, i4MaxSSV, i4MinSSV,
                i4MaxDSV, i4MinDSV, strInputExpo.i4AVxBASE, strInputExpo.i4TVxBASE, strInputExpo.i4SSVxBASE + strInputExpo.i4DSVxBASE,
                pOutExpo->i4AVxBASE, pOutExpo->i4TVxBASE, pOutExpo->i4SSVxBASE + pOutExpo->i4DSVxBASE);

    return 0;
}

MS_S32 AE_CalApexSVforHDRShort(cam_ae_handle_t *handle, AE_APEX_EXPO *pOutExpoApex, AE_EXPOVAL *pOutExpo)
{
    MS_U8 NumPoints;
    MS_S32 i4MaxTV;
    MS_S32 i4MinTV;
    MS_S32 i4MinSSV;
    MS_S32 i4MaxSSV;
    MS_S32 i4MinDSV;
    MS_S32 i4MaxDSV;
    MS_S32 i4TV;
    MS_S32 i4SVDiff;
    MS_U32 u4SensorGainOri;
    MS_U32 u4ISPGainOri;
    MS_U64 nRemainder = 0;
    MS_U64 nDividend;
    MS_U64 nDivisor;

    NumPoints = handle->pAE_GetExpTblMaxIdxShort(handle);
    i4MaxTV = handle->strApexShortExpoTbl.Points[0].i4TVxBASE;
    i4MinTV = handle->strApexShortExpoTbl.Points[NumPoints - 1].i4TVxBASE;
    i4MinSSV = handle->strApexShortExpoTbl.Points[0].i4SSVxBASE;
    i4MaxSSV = handle->strApexShortExpoTbl.Points[NumPoints - 1].i4SSVxBASE;
    i4MinDSV = handle->strApexShortExpoTbl.Points[0].i4DSVxBASE;
    i4MaxDSV = handle->strApexShortExpoTbl.Points[NumPoints - 1].i4DSVxBASE;
    i4TV = pOutExpoApex->i4TVxBASE;
    u4SensorGainOri = pOutExpo->u4SensorGain;
    u4ISPGainOri = pOutExpo->u4ISPGain;

    if (handle->AeInputParameter->HDRMode == 2)
    {
        i4SVDiff = handle->strNextLongExpo.i4SSVxBASE + handle->strNextLongExpo.i4DSVxBASE - pOutExpoApex->i4SSVxBASE - pOutExpoApex->i4DSVxBASE;
        pOutExpoApex->i4SSVxBASE = handle->strNextLongExpo.i4SSVxBASE;
        pOutExpoApex->i4DSVxBASE = handle->strNextLongExpo.i4DSVxBASE;
        pOutExpo->u4SensorGain = handle->strPlainLongExpo.u4SensorGain;
    }
    else
    {
        if (handle->strManualShortExp.i4SSVxBASE > i4MaxSSV)
            handle->strManualShortExp.i4SSVxBASE = i4MaxSSV;
        else if (handle->strManualShortExp.i4SSVxBASE < i4MinSSV)
            handle->strManualShortExp.i4SSVxBASE = i4MinSSV;
        i4SVDiff = pOutExpoApex->i4SSVxBASE + pOutExpoApex->i4DSVxBASE;
        pOutExpoApex->i4SSVxBASE = handle->strManualShortExp.i4SSVxBASE;
        if (handle->strNextLongExpo.i4DSVxBASE > i4MaxDSV)
            pOutExpoApex->i4DSVxBASE = i4MaxDSV;
        else if (handle->strNextLongExpo.i4DSVxBASE < i4MinDSV)
            pOutExpoApex->i4DSVxBASE = i4MinDSV;
        else
            pOutExpoApex->i4DSVxBASE = handle->strNextLongExpo.i4DSVxBASE;
        i4SVDiff = pOutExpoApex->i4SSVxBASE + pOutExpoApex->i4DSVxBASE - i4SVDiff;
        pOutExpo->u4SensorGain = handle->strUserParam.strPlainShortExpo.u4SensorGain;
    }
    pOutExpo->u4ISPGain = handle->strPlainLongExpo.u4ISPGain;

    if (pOutExpoApex->i4TVxBASE + i4SVDiff < i4MinTV)
    {
        pOutExpoApex->i4TVxBASE = i4MinTV;
        pOutExpo->u4SensorUSec = handle->strPlainShortExpoTbl.ExpoTbl[NumPoints - 1].u4USec;
    }
    else if (i4TV + i4SVDiff > i4MaxTV)
    {
        pOutExpoApex->i4TVxBASE = i4MaxTV;
        pOutExpo->u4SensorUSec = handle->strPlainShortExpoTbl.ExpoTbl[0].u4USec;
    }
    else
    {
        pOutExpoApex->i4TVxBASE = i4TV + i4SVDiff;
        nDividend = (MS_U64)u4SensorGainOri * pOutExpo->u4SensorUSec * u4ISPGainOri;
        nDivisor = (MS_U64)pOutExpo->u4SensorGain * pOutExpo->u4ISPGain;
        nDivisor = CAM_OS_MAX(nDivisor, 1024);
        pOutExpo->u4SensorUSec = CAM_OS_MAX(CamOsMathDivU64(nDividend, nDivisor, &nRemainder), handle->strPlainShortExpoTbl.ExpoTbl[0].u4USec);
    }

    pOutExpoApex->i4BVxBASE = pOutExpoApex->i4AVxBASE + pOutExpoApex->i4TVxBASE - pOutExpoApex->i4SSVxBASE - pOutExpoApex->i4DSVxBASE;

    return 0;
}

static MS_S32 pAE_CalApexTV(cam_ae_handle_t *handle, MS_U8 Lower, MS_U8 Upper, AE_APEX_EXPO *pOutExpo)
{
    MS_U8 NumPoints;
    MS_S32 i4MinSV;
    MS_S32 i4MaxSV;
    MS_S32 i4MaxBV;
    MS_S32 i4MinBV;
    MS_S32 i4MaxTV;
    MS_S32 i4MinTV;
    MS_S32 i4TVDiff;
    MS_S32 i4SV;
    MS_S32 i4AVDiff;
    MS_U8 mode;
    MS_S32 i4MinTotalSV;
    MS_S32 i4MaxTotalSV;
    AE_APEX_EXPO strInputExpo;

    NumPoints = handle->pAE_GetExpTblMaxIdx(handle);
    i4MinSV = handle->strApexLongExpoTbl.Points[0].i4DSVxBASE + handle->strApexLongExpoTbl.Points[0].i4SSVxBASE;
    i4MaxSV = handle->strApexLongExpoTbl.Points[NumPoints - 1].i4DSVxBASE + handle->strApexLongExpoTbl.Points[NumPoints - 1].i4SSVxBASE;
    i4MaxBV = handle->strApexLongExpoTbl.Points[0].i4BVxBASE;
    i4MinBV = handle->strApexLongExpoTbl.Points[NumPoints - 1].i4BVxBASE;
    i4MaxTV = handle->strApexLongExpoTbl.Points[0].i4TVxBASE;
    i4MinTV = handle->strApexLongExpoTbl.Points[NumPoints - 1].i4TVxBASE;

    if (handle->strManualLongExp.i4TVxBASE > i4MaxTV)
        handle->strManualLongExp.i4TVxBASE = i4MaxTV;
    else if (handle->strManualLongExp.i4TVxBASE < i4MinTV)
        handle->strManualLongExp.i4TVxBASE = i4MinTV;

    i4MaxTotalSV = i4MaxBV + i4MinSV;
    i4MinTotalSV = i4MinBV + i4MaxSV;
    strInputExpo = *pOutExpo;
    i4SV = strInputExpo.i4SSVxBASE + strInputExpo.i4DSVxBASE;

    if (handle->strManualLongExp.i4TVxBASE + strInputExpo.i4AVxBASE > i4MaxTotalSV)
        i4TVDiff = i4MaxTotalSV - (strInputExpo.i4TVxBASE + strInputExpo.i4AVxBASE);
    else
        i4TVDiff = handle->strManualLongExp.i4TVxBASE - strInputExpo.i4TVxBASE;
    if (strInputExpo.i4TVxBASE + strInputExpo.i4AVxBASE + i4TVDiff < i4MinTotalSV)
        i4TVDiff = i4MinTotalSV - (strInputExpo.i4TVxBASE + strInputExpo.i4AVxBASE);
    pOutExpo->i4TVxBASE = strInputExpo.i4TVxBASE + i4TVDiff;

    if ((i4TVDiff + i4SV < i4MinSV) || (i4TVDiff + i4SV > i4MaxSV))
    {
        MS_S32 i4NewAV;

        mode = (i4TVDiff <= 0) ? 1 : 0;
        i4NewAV = handle->pAE_FindClosestAV(handle, strInputExpo.i4AVxBASE - i4TVDiff, mode, 0);
        i4AVDiff = i4TVDiff - pOutExpo->i4AVxBASE + i4NewAV;
        pOutExpo->i4AVxBASE = i4NewAV;
    }
    else
    {
        MS_S32 i4NewAV;

        i4NewAV = handle->pAE_FindClosestAV(handle, strInputExpo.i4AVxBASE, 2, 0);
        i4AVDiff = i4TVDiff - pOutExpo->i4AVxBASE + i4NewAV;
        pOutExpo->i4AVxBASE = i4NewAV;
    }

    if (i4AVDiff + i4SV < i4MinSV)
    {
        i4TVDiff = i4AVDiff + i4SV - i4MinSV;
        pOutExpo->i4DSVxBASE = handle->strApexLongExpoTbl.Points[0].i4DSVxBASE;
        pOutExpo->i4SSVxBASE = handle->strApexLongExpoTbl.Points[0].i4SSVxBASE;
    }
    else if (i4AVDiff + i4SV > i4MaxSV)
    {
        pOutExpo->i4DSVxBASE = handle->strApexLongExpoTbl.Points[NumPoints - 1].i4DSVxBASE;
        pOutExpo->i4SSVxBASE = handle->strApexLongExpoTbl.Points[NumPoints - 1].i4SSVxBASE;
        i4TVDiff = i4AVDiff + i4SV - i4MaxSV;
    }
    else
    {
        MS_S32 i4MinSSV;
        MS_S32 i4MaxSSV;
        MS_S32 i4SSV;

        i4MinSSV = handle->strApexLongExpoTbl.Points[0].i4SSVxBASE;
        i4MaxSSV = handle->strApexLongExpoTbl.Points[NumPoints - 1].i4SSVxBASE;
        i4SSV = i4AVDiff + pOutExpo->i4SSVxBASE;
        if (i4SSV < i4MinSSV)
        {
            i4AVDiff = i4SSV - i4MinSSV;
            pOutExpo->i4SSVxBASE = i4MinSSV;
        }
        else if (i4SSV > i4MaxSSV)
        {
            i4AVDiff = i4SSV - i4MaxSSV;
            pOutExpo->i4SSVxBASE = i4MaxSSV;
        }
        else
        {
            pOutExpo->i4SSVxBASE = i4SSV;
            i4AVDiff = 0;
        }
        pOutExpo->i4DSVxBASE = i4AVDiff + pOutExpo->i4DSVxBASE;
        i4TVDiff = 0;
    }

    pOutExpo->i4BVxBASE = pOutExpo->i4AVxBASE + pOutExpo->i4TVxBASE - (pOutExpo->i4SSVxBASE + pOutExpo->i4DSVxBASE);
    if (i4TVDiff != 0)
    {
        CamOsPrintf("[%s]MTV: %d, Max/Min SV:%d,%d, AV/TV/SV Input:%d,%d,%d Output:%d,%d,%d\n", __FUNCTION__,
                    handle->strManualLongExp.i4TVxBASE, i4MaxSV, i4MinSV, strInputExpo.i4AVxBASE, strInputExpo.i4TVxBASE, i4SV,
                    pOutExpo->i4AVxBASE, pOutExpo->i4TVxBASE, pOutExpo->i4SSVxBASE + pOutExpo->i4DSVxBASE);
        CamOsPrintf("[%s] i4TVDiff:%d\n", __FUNCTION__, i4TVDiff);
    }

    return 0;
}

MS_S32 AE_CalApexTVforHDRShort(cam_ae_handle_t *handle, AE_APEX_EXPO *pOutExpo)
{
    MS_U8 NumPoints;
    MS_S32 i4MinSV;
    MS_S32 i4MaxSV;
    MS_S32 i4MaxBV;
    MS_S32 i4MinBV;
    MS_S32 i4MaxTV;
    MS_S32 i4MinTV;
    MS_S32 i4MinSSV;
    MS_S32 i4MaxSSV;
    MS_S32 i4MinDSV;
    MS_S32 i4MaxDSV;
    MS_S32 i4TVDiff;
    MS_S32 i4SV;
    AE_APEX_EXPO strInputExpo;

    NumPoints = handle->pAE_GetExpTblMaxIdxShort(handle);
    i4MinSSV = handle->strApexShortExpoTbl.Points[0].i4SSVxBASE;
    i4MinDSV = handle->strApexShortExpoTbl.Points[0].i4DSVxBASE;
    i4MinSV = i4MinDSV + i4MinSSV;
    i4MaxBV = handle->strApexShortExpoTbl.Points[0].i4BVxBASE;
    i4MinBV = handle->strApexShortExpoTbl.Points[NumPoints - 1].i4BVxBASE;
    i4MaxSSV = handle->strApexShortExpoTbl.Points[NumPoints - 1].i4SSVxBASE;
    i4MaxDSV = handle->strApexShortExpoTbl.Points[NumPoints - 1].i4DSVxBASE;
    i4MaxSV = i4MaxDSV + i4MaxSSV;
    i4MaxTV = handle->strApexShortExpoTbl.Points[0].i4TVxBASE;
    i4MinTV = handle->strApexShortExpoTbl.Points[NumPoints - 1].i4TVxBASE;

    if (handle->strManualShortExp.i4TVxBASE > i4MaxTV)
        handle->strManualShortExp.i4TVxBASE = i4MaxTV;
    else if (handle->strManualShortExp.i4TVxBASE < i4MinTV)
        handle->strManualShortExp.i4TVxBASE = i4MinTV;

    strInputExpo = *pOutExpo;
    i4SV = strInputExpo.i4SSVxBASE + strInputExpo.i4DSVxBASE;

    if (handle->strManualShortExp.i4TVxBASE + strInputExpo.i4AVxBASE > i4MaxBV + i4MinSV)
        i4TVDiff = i4MaxBV + i4MinSV - (strInputExpo.i4TVxBASE + strInputExpo.i4AVxBASE);
    else
        i4TVDiff = handle->strManualShortExp.i4TVxBASE - strInputExpo.i4TVxBASE;
    if (strInputExpo.i4TVxBASE + strInputExpo.i4AVxBASE + i4TVDiff < i4MinBV + i4MaxSV)
        i4TVDiff = i4MinBV + i4MaxSV - (strInputExpo.i4TVxBASE + strInputExpo.i4AVxBASE);
    pOutExpo->i4TVxBASE = strInputExpo.i4TVxBASE + i4TVDiff;

    if (i4TVDiff + i4SV < i4MinSV)
    {
        i4TVDiff = i4TVDiff + i4SV - i4MinSV;
        pOutExpo->i4SSVxBASE = handle->strApexShortExpoTbl.Points[0].i4SSVxBASE;
    }
    else if (i4TVDiff + i4SV > i4MaxSV)
    {
        i4TVDiff = i4TVDiff + i4SV - i4MaxSV;
        pOutExpo->i4SSVxBASE = handle->strApexShortExpoTbl.Points[NumPoints - 1].i4SSVxBASE;
    }
    else if (strInputExpo.i4SSVxBASE + i4TVDiff < i4MinSSV)
    {
        pOutExpo->i4SSVxBASE = i4MinSSV;
        pOutExpo->i4DSVxBASE = strInputExpo.i4DSVxBASE + strInputExpo.i4SSVxBASE + i4TVDiff - i4MinSSV;
        i4TVDiff = 0;
    }
    else if (strInputExpo.i4SSVxBASE + i4TVDiff > i4MaxSSV)
    {
        pOutExpo->i4SSVxBASE = i4MaxSSV;
        pOutExpo->i4DSVxBASE = strInputExpo.i4DSVxBASE + strInputExpo.i4SSVxBASE + i4TVDiff - i4MaxSSV;
        i4TVDiff = 0;
    }
    else
    {
        pOutExpo->i4SSVxBASE = strInputExpo.i4SSVxBASE + i4TVDiff;
        i4TVDiff = 0;
    }

    if (handle->AeInputParameter->HDRMode == 2)
    {
        if (handle->strNextLongExpo.i4SSVxBASE > i4MaxSSV)
            pOutExpo->i4SSVxBASE = i4MaxSSV;
        else if (handle->strNextLongExpo.i4SSVxBASE < i4MinSSV)
            pOutExpo->i4SSVxBASE = i4MinSSV;
        else
            pOutExpo->i4SSVxBASE = handle->strNextLongExpo.i4SSVxBASE;
        if (handle->strNextLongExpo.i4DSVxBASE > i4MaxDSV)
            pOutExpo->i4DSVxBASE = i4MaxDSV;
        else if (handle->strNextLongExpo.i4DSVxBASE < i4MinDSV)
            pOutExpo->i4DSVxBASE = i4MinDSV;
        else
            pOutExpo->i4DSVxBASE = handle->strNextLongExpo.i4DSVxBASE;
    }

    pOutExpo->i4BVxBASE = pOutExpo->i4AVxBASE + pOutExpo->i4TVxBASE - (pOutExpo->i4SSVxBASE + pOutExpo->i4DSVxBASE);
    if (i4TVDiff != 0)
    {
        CamOsPrintf("[%s]MTV: %d, Max/Min SV:%d,%d, AV/TV/SV Input:%d,%d,%d Output:%d,%d,%d\n", __FUNCTION__,
                    handle->strManualLongExp.i4TVxBASE, i4MaxSV, i4MinSV, strInputExpo.i4AVxBASE, strInputExpo.i4TVxBASE, i4SV,
                    pOutExpo->i4AVxBASE, pOutExpo->i4TVxBASE, pOutExpo->i4SSVxBASE + pOutExpo->i4DSVxBASE);
        CamOsPrintf("[%s] i4TVDiff:%d\n", __FUNCTION__, i4TVDiff);
    }

    return 0;
}

MS_S32 pAE_DoDeBanding(cam_ae_handle_t *handle, AE_APEX_EXPO *pExpo, AE_EXPOVAL *strExpoVal)
{
    MS_U32 u4STIn = TV2USEC(pExpo->i4TVxBASE);
    MS_FLOAT fTGIn = SV2GAIN(pExpo->i4SSVxBASE + pExpo->i4DSVxBASE);
    MS_FLOAT fAGIn = SV2GAIN(pExpo->i4SSVxBASE);
    MS_FLOAT fDGIn = fTGIn * 1024 / fAGIn;

    MS_U32 u4STOut;
    MS_FLOAT fAGOut;
    MS_FLOAT fDGOut;

    MS_U32 u4BGain;
    MS_U32 u4BSUnit = (handle->eFlicker == BANDING_60HZ) ? 8333 : 10000;
    MS_U32 u4STFactor;
    MS_U64 nRemainder = 0;

    handle->bUseDgain2CompBanding = (handle->eExpMode == AE_MODE_SV) ? MS_TRUE : MS_FALSE;

    if ((handle->eFlickerMode != AE_FLICKER_DISABLE) && (handle->eExpMode != AE_MODE_TV) && (handle->eExpMode != AE_MODE_M))
    {
        if (u4STIn < u4BSUnit)
        {
            u4STOut = (handle->bAutoFlickerFrequencyDetection != MS_FALSE) ? u4BSUnit : u4STIn;
            u4BGain = 1024;
        }
        else
        {
            u4STFactor = u4STIn / u4BSUnit;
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
            u4STOut = u4STFactor * u4BSUnit;
            if (u4STOut == 0)
                u4STOut = 1;
            u4BGain = (u4STIn << 10) / u4STOut;
        }
        handle->u4BandingGain = u4BGain;

        if ((handle->bUseDgain2CompBanding == MS_FALSE) && (fAGIn * u4BGain / 1024 < strExpoVal->u4HWSensorMaxGain))
        {
            fAGOut = fAGIn * u4BGain / 1024;
            fDGOut = fDGIn;
        }
        else
        {
            fAGOut = fAGIn;
            fDGOut = fDGIn * u4BGain / 1024;
        }

        if (fAGOut * fDGOut <= (MS_FLOAT)strExpoVal->u4HWSensorMaxGain * strExpoVal->u4HWISPMaxGain)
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
        else
        {
            fAGOut = strExpoVal->u4HWSensorMaxGain;
            fDGOut = strExpoVal->u4HWISPMaxGain;
            if (handle->u2DbgLevel & 0x80)
            {
                CamOsPrintf("[%27s] Banding limited to (AGain,DGain) = (%7lu,%6lu); Input (AGain,DGain) = (%7lu,%6lu)\n", __FUNCTION__,
                            strExpoVal->u4HWSensorMaxGain, strExpoVal->u4HWISPMaxGain, (MS_U32)fAGOut, (MS_U32)fDGOut);
            }
        }

        if ((handle->SyncFrameCnt != 0) && (handle->u2DbgLevel & 0x2))
        {
            CamOsPrintf("[%20s][%4d] Before : TV = %6d, SSV = %6d, SDV = %6d, BV = %7d(%4d)\n", __FUNCTION__, 4863,
                        pExpo->i4TVxBASE, pExpo->i4SSVxBASE, pExpo->i4DSVxBASE, pExpo->i4BVxBASE,
                        pExpo->i4AVxBASE + pExpo->i4TVxBASE - pExpo->i4SSVxBASE - pExpo->i4DSVxBASE - pExpo->i4BVxBASE);
            if (handle->u2DbgLevel & 0x2)
            {
                CamOsPrintf("[%20s][%4d] Before : ST = %6lu,  AG = %6lu,  DG = %6lu\n", __FUNCTION__, 4865,
                            strExpoVal->u4SensorUSec, strExpoVal->u4SensorGain, strExpoVal->u4ISPGain);
            }
        }

        strExpoVal->u4SensorUSec = u4STOut;
        strExpoVal->u4SensorGain = fAGOut;
        strExpoVal->u4ISPGain = fDGOut;
        if (handle->u2DbgLevel & 0x10)
        {
            handle->strPlainLongExpo.u8TargetTotalEnergy = CamOsMathDivU64((MS_U64)strExpoVal->u4SensorGain * strExpoVal->u4ISPGain * u4STOut,
                                                                           (MS_U64)strExpoVal->u2Fnx10 * strExpoVal->u2Fnx10, &nRemainder);
        }
        if (u4STOut != u4STIn)
            pExpo->i4TVxBASE = USEC2TVXBASE(u4STOut);
        pExpo->i4SSVxBASE = GAIN2SVXBASE((MS_S32)fAGOut);
        pExpo->i4DSVxBASE = (MS_S32)GAIN2SVXBASE((MS_S32)(fAGOut * fDGOut / 1024)) - pExpo->i4SSVxBASE;
        pExpo->i4BVxBASE = pExpo->i4AVxBASE + pExpo->i4TVxBASE - pExpo->i4SSVxBASE - pExpo->i4DSVxBASE;

        if ((handle->SyncFrameCnt != 0) && (handle->u2DbgLevel & 0x2))
        {
            CamOsPrintf("[%20s][%4d] After  : TV = %6d, SSV = %6d, SDV = %6d, BV = %7d(%4d)\n", __FUNCTION__, 4891,
                        pExpo->i4TVxBASE, pExpo->i4SSVxBASE, pExpo->i4DSVxBASE, pExpo->i4BVxBASE,
                        pExpo->i4AVxBASE + pExpo->i4TVxBASE - pExpo->i4SSVxBASE - pExpo->i4DSVxBASE - pExpo->i4BVxBASE);
            if (handle->u2DbgLevel & 0x2)
            {
                CamOsPrintf("[%20s][%4d] After  : ST = %6lu,  AG = %6lu,  DG = %6lu\n", __FUNCTION__, 4893,
                            strExpoVal->u4SensorUSec, strExpoVal->u4SensorGain, strExpoVal->u4ISPGain);
            }
        }
    }

    return 0;
}

static MS_CAM_BOOL pAE_FurtherLimitOnAperture(cam_ae_handle_t *handle)
{
    MS_U32 MaxAperture = handle->strPlainLongExpo.u2HWMaxAperture;
    MS_U32 MinAperture = handle->strPlainLongExpo.u2HWMinAperture;
    MS_U8 NumPoints = handle->pAE_GetExpTblMaxIdx(handle);

    if ((handle->strApexLongExpoTbl.Points[0].i4AVxBASE == (MS_S32)FNX102AVXBASE(MinAperture))
        && (handle->strApexLongExpoTbl.Points[NumPoints - 1].i4AVxBASE == (MS_S32)FNX102AVXBASE(MaxAperture)))
        return MS_FALSE;

    return MS_TRUE;
}

static MS_S32 pAE_FindClosestAV(cam_ae_handle_t *handle, MS_S32 i4AV, MS_U8 Mode, MS_U8 Nth)
{
    MS_U8 ThCnt = 0;
    MS_S8 i;
    MS_U8 NumPoints;
    MS_U32 DiffMin;

    NumPoints = handle->pAE_GetExpTblMaxIdx(handle);

    if (Mode == 1)
    {
        for (i = NumPoints - 1; i >= 0; i--)
        {
            if (handle->strApexLongExpoTbl.Points[i].i4AVxBASE >= i4AV)
            {
                ThCnt++;
                if (ThCnt >= Nth)
                    break;
            }
        }
    }
    else if (Mode == 2)
    {
        DiffMin = 0xFFFFFFFF;
        for (i = 0; i < NumPoints; i++)
        {
            if (abs(handle->strApexLongExpoTbl.Points[i].i4AVxBASE - i4AV) < DiffMin)
            {
                DiffMin = abs(handle->strApexLongExpoTbl.Points[i].i4AVxBASE - i4AV);
                ThCnt = i;
            }
        }
        i = ThCnt;
    }
    else if (Mode == 0)
    {
        for (i = 0; i < NumPoints; i++)
        {
            if (handle->strApexLongExpoTbl.Points[i].i4AVxBASE <= i4AV)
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

    return ((MS_U32)handle->strApexLongExpoTbl.Points[i].i4AVxBASE > (MS_U32)FNX102AVXBASE(handle->strPlainLongExpo.u2HWMinAperture))
           ? (MS_U32)FNX102AVXBASE(handle->strPlainLongExpo.u2HWMinAperture)
           : (((MS_U32)handle->strApexLongExpoTbl.Points[i].i4AVxBASE < (MS_U32)FNX102AVXBASE(handle->strPlainLongExpo.u2HWMaxAperture))
              ? (MS_U32)FNX102AVXBASE(handle->strPlainLongExpo.u2HWMaxAperture)
              : (MS_U32)handle->strApexLongExpoTbl.Points[i].i4AVxBASE);
}

MS_S32 pAE_LimitMinMax(cam_ae_handle_t *handle, AE_APEX_EXPO *pCurExpo, AE_EXPOVAL *pExpoVal)
{
    MS_FLOAT fOutputISPGain;
    MS_FLOAT fOutputSensorGain;
    MS_FLOAT fOutputShutterUS;

    if (handle->eExpMode == AE_MODE_M)
        return 0;

    MS_FLOAT usec = TV2USEC(pCurExpo->i4TVxBASE) - 0.5;
    MS_FLOAT totalgain = SV2GAIN(pCurExpo->i4SSVxBASE + pCurExpo->i4DSVxBASE);
    MS_FLOAT again = SV2GAIN(pCurExpo->i4SSVxBASE);
    MS_FLOAT dgain = CAM_OS_MAX(totalgain * 1024 / CAM_OS_MAX(again, 1024), 1024);
    MS_FLOAT fTotalEnergy = usec * totalgain * 1024;

    MS_FLOAT fNewSensorGain = CAM_OS_MIN(CAM_OS_MAX(again, pExpoVal->u2MinSensorGain), pExpoVal->u4MaxSensorGain);
    MS_FLOAT fNewISPGain = CAM_OS_MIN(CAM_OS_MAX(dgain, pExpoVal->u2MinISPGain), pExpoVal->u4MaxISPGain);

    switch (handle->eExpMode)
    {
        case AE_MODE_A:
        case AE_MODE_AV:
            fOutputShutterUS = CAM_OS_MIN(CAM_OS_MAX(fTotalEnergy / (fNewSensorGain * fNewISPGain), pExpoVal->u2MinShutter), pExpoVal->u4MaxShutter);
            fOutputSensorGain = CAM_OS_MIN(CAM_OS_MAX(fTotalEnergy / (fNewISPGain * fOutputShutterUS), pExpoVal->u2MinSensorGain), pExpoVal->u4MaxSensorGain);
            fOutputISPGain = CAM_OS_MIN(CAM_OS_MAX(fTotalEnergy / (fOutputShutterUS * fOutputSensorGain), pExpoVal->u2MinISPGain), pExpoVal->u4MaxISPGain);
            break;
        case AE_MODE_SV:
            fOutputShutterUS = CAM_OS_MIN(CAM_OS_MAX(fTotalEnergy / (again * dgain), pExpoVal->u2MinShutter), pExpoVal->u4MaxShutter);
            fOutputSensorGain = again;
            fOutputISPGain = dgain;
            break;
        case AE_MODE_TV:
            fOutputShutterUS = usec;
            fOutputSensorGain = CAM_OS_MIN(CAM_OS_MAX(fTotalEnergy / (usec * fNewISPGain), pExpoVal->u2MinSensorGain), pExpoVal->u4MaxSensorGain);
            fOutputISPGain = CAM_OS_MIN(CAM_OS_MAX(fTotalEnergy / (usec * fOutputSensorGain), pExpoVal->u2MinISPGain), pExpoVal->u4MaxISPGain);
            break;
        default:
            fOutputShutterUS = 0;
            fOutputSensorGain = 0;
            fOutputISPGain = 0;
            break;
    }

    if ((handle->SyncFrameCnt != 0) && (handle->u2DbgLevel & 0x2))
    {
        CamOsPrintf("[%20s][%4d] Before : TV = %6d ,SSV = %6d, SDV = %6d \n", __FUNCTION__, 5180,
                    pCurExpo->i4TVxBASE, pCurExpo->i4SSVxBASE, pCurExpo->i4DSVxBASE);
    }

    if ((pExpoVal->u2MinSensorGain == (MS_U32)fOutputSensorGain) || (pExpoVal->u4MaxSensorGain == (MS_U32)fOutputSensorGain)
        || (pExpoVal->u2MinISPGain == (MS_U32)fOutputISPGain) || (pExpoVal->u4MaxISPGain == (MS_U32)fOutputISPGain)
        || (pExpoVal->u2MinShutter == (MS_U32)fOutputShutterUS) || (pExpoVal->u4MaxShutter == (MS_U32)fOutputShutterUS))
        pExpoVal->bLimited = MS_TRUE;
    else
        pExpoVal->bLimited = MS_FALSE;

    pCurExpo->i4TVxBASE = USEC2TVXBASE(fOutputShutterUS);
    pCurExpo->i4SSVxBASE = GAIN2SVXBASE(fOutputSensorGain);
    pCurExpo->i4DSVxBASE = (MS_S32)GAIN2SVXBASE(fOutputSensorGain * fOutputISPGain / 1024) - pCurExpo->i4SSVxBASE;
    pCurExpo->i4BVxBASE = pCurExpo->i4AVxBASE + pCurExpo->i4TVxBASE - pCurExpo->i4SSVxBASE - pCurExpo->i4DSVxBASE;

    if (handle->SyncFrameCnt != 0)
    {
        if (handle->u2DbgLevel & 0x2)
        {
            CamOsPrintf("[%20s][%4d] After  : TV = %6d ,SSV = %6d, SDV = %6d, BV = %7d \n", __FUNCTION__, 5194,
                        pCurExpo->i4TVxBASE, pCurExpo->i4SSVxBASE, pCurExpo->i4DSVxBASE, pCurExpo->i4BVxBASE);
            if (handle->u2DbgLevel & 0x2)
            {
                CamOsPrintf("[%20s][%4d] Old : %6d/%6d/%6d, New : %6d/%6d/%6d, ISP min/max : %4d/%6d\n", __FUNCTION__, 5195,
                            (MS_S32)(usec + 0.5), (MS_S32)again, (MS_S32)dgain, (MS_S32)fOutputShutterUS, (MS_S32)fOutputSensorGain,
                            (MS_S32)fOutputISPGain, pExpoVal->u2MinISPGain, pExpoVal->u4MaxISPGain);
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

    usec = TV2USEC(strCurExpo.i4TVxBASE);
    u2FNx10 = AVXBASE2FNX10(strCurExpo.i4AVxBASE);
    again = SV2GAIN(strCurExpo.i4SSVxBASE);
    totalgain = SV2GAIN(strCurExpo.i4SSVxBASE + strCurExpo.i4DSVxBASE);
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
        CamOsPrintf("[%20s][%4d] APEX AV/TV/SSV/DSV: %6lu/%6lu/%6lu/%6lu, FNx10/Shutter/AGain/DGain:%4lu/%6lu/%6lu/%6lu\n", __FUNCTION__, 5236,
                    strCurExpo.i4AVxBASE, strCurExpo.i4TVxBASE, strCurExpo.i4SSVxBASE, strCurExpo.i4DSVxBASE, u2FNx10, usec, again, dgain);
    }

    return 0;
}

static MS_S32 pAE_SetExposure(cam_ae_handle_t *handle, AE_APEX_EXPO *strCurExpo, AE_EXPOVAL *pExpoVal)
{
    MS_U32 again, dgain, usec, totalgain, TmpUSec, TempTotalGain, StepNS, nsec;
    MS_U64 nRemainder = 0;
    MS_U64 nDividend;
    MS_U64 nDivisor;

    StepNS = pExpoVal->u4HWSensorShutterStepNS;
    if (StepNS == 0)
        StepNS = 1;
    usec = TV2USEC(strCurExpo->i4TVxBASE);
    totalgain = SV2GAIN(strCurExpo->i4SSVxBASE + strCurExpo->i4DSVxBASE);
    again = SV2GAIN(strCurExpo->i4SSVxBASE);

    if (handle->u2DbgLevel & 0x2)
    {
        CamOsPrintf("[%20s][%4d] ST/TG/AG - TBL : APEX = (%5lu/%6lu/%6lu) : (%5lu/%6lu/%6lu)\n", __FUNCTION__, 5271,
                    pExpoVal->u4SensorUSec, (pExpoVal->u4ISPGain * pExpoVal->u4SensorGain) >> 10, pExpoVal->u4SensorGain,
                    (MS_U32)TV2USEC(strCurExpo->i4TVxBASE), (MS_U32)SV2GAIN(strCurExpo->i4SSVxBASE + strCurExpo->i4DSVxBASE),
                    (MS_U32)SV2GAIN(strCurExpo->i4SSVxBASE));
    }

    nsec = CamOsMathDivU64((MS_U64)usec * 1000, StepNS, &nRemainder);
    TmpUSec = CamOsMathDivU64((MS_U64)StepNS * nsec + 999, 1000, &nRemainder);
    if (TmpUSec == 0)
        TmpUSec = 1;
    nsec = CamOsMathDivU64((MS_U64)TmpUSec * 1000, StepNS, &nRemainder);
    if (nsec == 0)
        nsec = 1;
    pExpoVal->u4ShutterStepGain = CamOsMathDivU64((MS_U64)usec * 1024000, (MS_U64)nsec * StepNS, &nRemainder);

    TempTotalGain = ((MS_U64)totalgain * pExpoVal->u4ShutterStepGain + 512) >> 10;
    pExpoVal->u4PrevTotalGain = pExpoVal->u4TotalGain;
    pExpoVal->u4TotalGain = TempTotalGain;

    if ((handle->eShutterCompGain == COMP_BY_SENSOR_GAIN) && (handle->AeInputParameter->HDRMode != 2))
    {
        nDividend = (MS_U64)totalgain << 10;
        nDivisor = CAM_OS_MAX(again, 1024);
        dgain = CAM_OS_MAX(CamOsMathDivU64(nDividend, nDivisor, &nRemainder), 1024);
        again = CamOsMathDivU64(((MS_U64)TempTotalGain << 10) + (dgain >> 1), CAM_OS_MAX(dgain, 1024), &nRemainder);
    }
    else
    {
        dgain = CamOsMathDivU64(((MS_U64)TempTotalGain << 10) + (again >> 1), CAM_OS_MAX(again, 1024), &nRemainder);
    }

    if ((handle->bAutoFlickerFrequencyDetection != MS_FALSE) || (again > pExpoVal->u4MaxSensorGain) || (again < pExpoVal->u2MinSensorGain))
    {
        if (again < pExpoVal->u2MinSensorGain)
            again = pExpoVal->u2MinSensorGain;
        else if (again > pExpoVal->u4MaxSensorGain)
            again = pExpoVal->u4MaxSensorGain;
        dgain = CamOsMathDivU64(((MS_U64)TempTotalGain << 10) + (again >> 1), CAM_OS_MAX(again, 1024), &nRemainder);
    }

    if ((dgain > pExpoVal->u4HWISPMaxGain) || (dgain < 1024))
    {
        if (handle->u2DbgLevel & 0x1)
        {
            CamOsPrintf("[%20s][%4d] DG(> %4dx or < 1x):%6lu, AG:%6lu, StepNS:%6lu, TempST:%6lu, ST:%6lu, TempTG:%6lu, TG:%6lu, StepGain:%6lu\n", __FUNCTION__, 5315,
                        pExpoVal->u4HWISPMaxGain >> 10, dgain, again, StepNS, usec, TmpUSec, totalgain, TempTotalGain, pExpoVal->u4ShutterStepGain);
        }
        dgain = CamOsMathDivU64(((MS_U64)totalgain << 10) + (again >> 1), CAM_OS_MAX(again, 1024), &nRemainder);
        dgain = CAM_OS_MIN(CAM_OS_MAX(dgain, 1024), pExpoVal->u4HWISPMaxGain);
        TmpUSec = usec;
    }

    if (handle->u2DbgLevel & 0x200)
    {
        CamOsPrintf("[%27s] Start : (AV/TV/SSV/DSV) = (%6lu/%6lu/%6lu/%6lu), FNx10/Shutter/AGain/DGain = (%4lu/%6lu/%6lu/%6lu)\n", __FUNCTION__,
                    handle->strNextLongExpo.i4AVxBASE, handle->strNextLongExpo.i4TVxBASE, handle->strNextLongExpo.i4SSVxBASE, handle->strNextLongExpo.i4DSVxBASE,
                    pExpoVal->u2Fnx10, pExpoVal->u4SensorUSec, pExpoVal->u4SensorGain, pExpoVal->u4ISPGain);
    }

    pExpoVal->u4SensorGain = again;
    pExpoVal->u4ISPGain = dgain;
    pExpoVal->u4SensorUSec = TmpUSec;
    pExpoVal->u4TotalGain = ((MS_U64)dgain * again) >> 10;
    if (TmpUSec != usec)
        strCurExpo->i4TVxBASE = USEC2TVXBASE(TmpUSec);
    strCurExpo->i4SSVxBASE = GAIN2SVXBASE(pExpoVal->u4SensorGain);
    strCurExpo->i4DSVxBASE = (MS_S32)GAIN2SVXBASE(pExpoVal->u4TotalGain) - strCurExpo->i4SSVxBASE;
    strCurExpo->i4BVxBASE = strCurExpo->i4AVxBASE + strCurExpo->i4TVxBASE - strCurExpo->i4SSVxBASE - strCurExpo->i4DSVxBASE;

    if (handle->strRgbirParam.bEnable)
        handle->strRgbirParam.u2IRFeedBakckRatioPre = handle->strRgbirParam.u2IRFeedBakckRatio;

    if (handle->u2DbgLevel & 0x200)
    {
        CamOsPrintf("[%27s]  End  : (AV/TV/SSV/DSV) = (%6lu/%6lu/%6lu/%6lu), FNx10/Shutter/AGain/DGain = (%4lu/%6lu/%6lu/%6lu)\n", __FUNCTION__,
                    handle->strNextLongExpo.i4AVxBASE, handle->strNextLongExpo.i4TVxBASE, handle->strNextLongExpo.i4SSVxBASE, handle->strNextLongExpo.i4DSVxBASE,
                    pExpoVal->u2Fnx10, pExpoVal->u4SensorUSec, pExpoVal->u4SensorGain, pExpoVal->u4ISPGain);
    }
    if (handle->u2DbgLevel & 0x1)
        CamOsPrintf("[%20s][%4d] Sensor Gain = %6lu, ISP Gain = %6lu, Sensor Shutter = %6lu\n\n", __FUNCTION__, 5406, again, dgain, TmpUSec);

    return 0;
}

MS_S32 AE_CalNewDGainWithIR(cam_ae_handle_t *handle, MS_U32 dgain)
{
    if ((dgain * 10000) / handle->strRgbirParam.u2IRFeedBakckRatio > handle->strPlainLongExpo.u4HWISPMaxGain)
    {
        handle->strRgbirParam.u2IRFeedBakckRatio = (dgain * 10000) / handle->strPlainLongExpo.u4HWISPMaxGain;
        return handle->strPlainLongExpo.u4HWISPMaxGain;
    }
    if ((dgain * 10000) / handle->strRgbirParam.u2IRFeedBakckRatio < handle->strPlainLongExpo.u2MinISPGain)
    {
        handle->strRgbirParam.u2IRFeedBakckRatio = (dgain * 10000) / handle->strPlainLongExpo.u2MinISPGain;
        return handle->strPlainLongExpo.u2MinISPGain;
    }

    return (dgain * 10000) / handle->strRgbirParam.u2IRFeedBakckRatio;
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
    MS_U16 i4SSThd;
    MS_U32 u4Targetx10 = handle->u4EVTargetx10;
    MS_CAM_BOOL resultA, resultB, resultC;
    MS_U16 RGBIRIntoStableThd = 50;
    MS_U16 RGBIROutStableThd = 100;

    if ((handle->i4CurBV >= 0x20000) && (handle->u4LinearityDeltaEV <= 30))
        handle->uBVStableCnt++;
    else
        handle->uBVStableCnt = 0;

    if (handle->bStable == 1)
        i4SSThd = handle->u2ConvOutStableThd;
    else
        i4SSThd = handle->u2ConvIntoStableThd;
    u4Upper = CAM_OS_MIN(u4Targetx10 + i4SSThd, 2550);
    u4Lower = (u4Targetx10 > i4SSThd) ? CAM_OS_MAX(u4Targetx10 - i4SSThd, 10) : 10;

    if ((handle->u4CurYx10[0][handle->uCurYSyncIdx] <= u4Upper) && (handle->u4CurYx10[0][handle->uCurYSyncIdx] >= u4Lower))
        result = MS_TRUE;
    else if ((handle->bStable == 1) && (handle->strStabilizer.strParam.bEnable == MS_TRUE) && (handle->strStabilizer.strInfo.eMDState == eMD_LOCAL_MOTION))
        result = MS_TRUE;
    else if (handle->uBVStableCnt >= 30)
        result = MS_TRUE;
    else
        result = MS_FALSE;

    if (handle->strRgbirParam.bEnable)
    {
        if (handle->bStable == 1)
            i4SSThd = RGBIROutStableThd;
        else
            i4SSThd = RGBIRIntoStableThd;

        if (handle->strRgbirParam.u2HistIRTop > handle->strRgbirParam.u2IRMaxLimit + i4SSThd)
            resultA = MS_FALSE;
        else if (handle->strRgbirParam.u2HistIRTop >= handle->strRgbirParam.u2IRMaxLimit - i4SSThd)
            resultA = MS_TRUE;
        else
            resultA = (handle->strRgbirParam.u2IRFeedBakckRatio >= 9500) ? MS_TRUE : MS_FALSE;

        if (handle->strRgbirParam.u2HistIRTop + handle->strRgbirParam.u2HistYTop > handle->strRgbirParam.u2TotalMaxLimit + i4SSThd)
            resultB = MS_FALSE;
        else if (handle->strRgbirParam.u2HistIRTop + handle->strRgbirParam.u2HistYTop >= handle->strRgbirParam.u2TotalMaxLimit - i4SSThd)
            resultB = MS_TRUE;
        else
            resultB = (handle->strRgbirParam.u2IRFeedBakckRatio >= 9500) ? MS_TRUE : MS_FALSE;

        resultC = ((handle->strRgbirParam.u2IRFeedBakckRatioPre != handle->strRgbirParam.u2IRFeedBakckRatio)
                   || (handle->strRgbirParam.u2IRFeedBakckRatioMinLimit != handle->strRgbirParam.u2IRFeedBakckRatio)) ? MS_TRUE : MS_FALSE;

        if ((resultC == MS_TRUE) && (resultA == MS_FALSE) && (resultB == MS_FALSE))
            result = MS_FALSE;
    }

    return result;
}

static MS_CAM_BOOL pAE_isReachBoundary(cam_ae_handle_t *handle)
{
    AE_APEX_EXPO strMinBV;
    AE_APEX_EXPO strMaxBV;
    MS_S32 i4PrevAV, i4PrevTV, i4PrevSV;
    MS_S32 i4CurAV, i4CurTV, i4CurSV;
    MS_S32 i4MaxTV, i4MaxSV;
    MS_S32 i4MinTV, i4MinSV;
    MS_S32 i4Tolerance;
    MS_CAM_BOOL bPrevCurEqual;

    strMinBV = handle->strApexLongExpoTbl.Points[handle->pAE_GetExpTblMaxIdx(handle) - 1];
    strMaxBV = handle->strApexLongExpoTbl.Points[0];

    i4PrevAV = handle->strApexPreExpo.i4AVxBASE;
    i4PrevTV = handle->strApexPreExpo.i4TVxBASE;
    i4PrevSV = handle->strApexPreExpo.i4SSVxBASE + handle->strApexPreExpo.i4DSVxBASE;
    i4CurAV = handle->strApexCurExpo.i4AVxBASE;
    i4CurTV = handle->strApexCurExpo.i4TVxBASE;
    i4CurSV = handle->strApexCurExpo.i4SSVxBASE + handle->strApexCurExpo.i4DSVxBASE;
    bPrevCurEqual = ((i4PrevAV == i4CurAV) && (i4PrevTV == i4CurTV) && (i4PrevSV == i4CurSV)) ? MS_TRUE : MS_FALSE;
    if (bPrevCurEqual == MS_FALSE)
        return MS_FALSE;

    i4MaxTV = strMaxBV.i4TVxBASE;
    i4MaxSV = strMaxBV.i4SSVxBASE + strMaxBV.i4DSVxBASE;
    i4MinTV = strMinBV.i4TVxBASE;
    i4MinSV = strMinBV.i4SSVxBASE + strMinBV.i4DSVxBASE;

    if ((handle->strCalLongExpo.Upper == 0) && (handle->strCalLongExpo.Lower == 0))
        i4Tolerance = abs((i4PrevTV + i4PrevSV) - (i4MaxTV + i4MaxSV));
    else if ((handle->strCalLongExpo.Lower == handle->pAE_GetExpTblMaxIdx(handle) - 1) && (handle->strCalLongExpo.Upper == handle->pAE_GetExpTblMaxIdx(handle) - 1))
        i4Tolerance = abs((i4MinTV + i4MinSV) - (i4PrevTV + i4PrevSV));
    else if (handle->strCalLongExpo.Lower == handle->strCalLongExpo.Upper)
        i4Tolerance = 0;
    else
        i4Tolerance = 16;

    if ((abs(handle->strApexCurExpo.i4BVxBASE - strMinBV.i4BVxBASE) <= i4Tolerance) || (abs(handle->strApexCurExpo.i4BVxBASE - strMaxBV.i4BVxBASE) <= i4Tolerance))
        return MS_TRUE;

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
    MS_S32 i4PreBV = strPreExpo.i4AVxBASE + strPreExpo.i4TVxBASE - strPreExpo.i4SSVxBASE - strPreExpo.i4DSVxBASE;
    MS_S32 i4CurBV = strCurExpo.i4AVxBASE + strCurExpo.i4TVxBASE - (strCurExpo.i4SSVxBASE + strCurExpo.i4DSVxBASE);
    MS_S32 i4DeltaEV = i4PreBV - i4CurBV;
    MS_S32 i4YDeltaEV = log2(CAM_OS_MAX(u4CurYx10, 1)) * 16384 - log2(CAM_OS_MAX(u4PreYx10, 1)) * 16384;
    MS_U32 u4DeltaDiff = abs(i4YDeltaEV - i4DeltaEV);

    if ((u4DeltaDiff != 0) && (handle->SyncFrameCnt != 0) && (handle->u2DbgLevel & 0x2))
    {
        CamOsPrintf("[%20s][%4d] %5u, Non-linear(PreBV/CurBV):%5d,%5d, (PreY/PredY/CurY)/(SmoothEV/DeltaEV/YDeltaEV):(%4u,%4u,%4u),(%6d,%6d,%6d)\n", __FUNCTION__, 5682,
                    u4DeltaDiff, i4PreBV, i4CurBV, u4PreYx10, handle->u4PredYx10, u4CurYx10, handle->i4SmoothDeltaEV, i4DeltaEV, i4YDeltaEV);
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
    i4Pos = win.i4CenterOffsetX + (MS_S32)((handle->AeInputParameter->AvgBlkX - i2Width) >> 1);
    i2Left = (i4Pos > (MS_S32)handle->AeInputParameter->AvgBlkX) ? handle->AeInputParameter->AvgBlkX : ((i4Pos < 0) ? 0 : i4Pos);
    i2Right = ((i2Left + i2Width) > handle->AeInputParameter->AvgBlkX) ? handle->AeInputParameter->AvgBlkX : (i2Left + i2Width);
    i4Pos = win.i4CenterOffsetY * (MS_S16)handle->AeInputParameter->AvgBlkY / 90 + (MS_S16)((handle->AeInputParameter->AvgBlkY - i2Height) >> 1);
    i2Upper = (i4Pos > (MS_S32)handle->AeInputParameter->AvgBlkY) ? handle->AeInputParameter->AvgBlkY : ((i4Pos < 0) ? 0 : i4Pos);
    i2Down = ((i2Upper + i2Height) > handle->AeInputParameter->AvgBlkY) ? handle->AeInputParameter->AvgBlkY : (i2Upper + i2Height);

    handle->strAEStat.strWins[idx].StartX = i2Left;
    handle->strAEStat.strWins[idx].StartY = i2Upper;
    handle->strAEStat.strWins[idx].EndX = i2Right;
    handle->strAEStat.strWins[idx].EndY = i2Down;
    handle->strAEStat.strWins[idx].NumX = (win.u2NumX > 32) ? 32 : ((win.u2NumX < 1) ? 1 : win.u2NumX);
    handle->strAEStat.strWins[idx].NumY = (win.u2NumY > 32) ? 32 : ((win.u2NumY < 1) ? 1 : win.u2NumY);

    for (u4W = 0; u4W < handle->strAEStat.strWins[idx].NumX; u4W++)
    {
        handle->strAEStat.strWins[idx].StepX[u4W] = ((handle->strAEStat.strWins[idx].StartX + (MS_S32)(u4W * (handle->strAEStat.strWins[idx].EndX - handle->strAEStat.strWins[idx].StartX) + (handle->strAEStat.strWins[idx].NumX >> 1)) / handle->strAEStat.strWins[idx].NumX) > handle->strAEStat.strWins[idx].EndX) ? handle->strAEStat.strWins[idx].EndX :
            (((handle->strAEStat.strWins[idx].StartX + (MS_S32)(u4W * (handle->strAEStat.strWins[idx].EndX - handle->strAEStat.strWins[idx].StartX) + (handle->strAEStat.strWins[idx].NumX >> 1)) / handle->strAEStat.strWins[idx].NumX) < handle->strAEStat.strWins[idx].StartX) ? handle->strAEStat.strWins[idx].StartX :
            (handle->strAEStat.strWins[idx].StartX + (MS_S32)(u4W * (handle->strAEStat.strWins[idx].EndX - handle->strAEStat.strWins[idx].StartX) + (handle->strAEStat.strWins[idx].NumX >> 1)) / handle->strAEStat.strWins[idx].NumX));
    }
    handle->strAEStat.strWins[idx].StepX[handle->strAEStat.strWins[idx].NumX] = handle->strAEStat.strWins[idx].EndX;

    for (u4H = 0; u4H < handle->strAEStat.strWins[idx].NumY; u4H++)
    {
        handle->strAEStat.strWins[idx].StepY[u4H] = ((handle->strAEStat.strWins[idx].StartY + (MS_S32)(u4H * (handle->strAEStat.strWins[idx].EndY - handle->strAEStat.strWins[idx].StartY) + (handle->strAEStat.strWins[idx].NumY >> 1)) / handle->strAEStat.strWins[idx].NumY) > handle->strAEStat.strWins[idx].EndY) ? handle->strAEStat.strWins[idx].EndY :
            (((handle->strAEStat.strWins[idx].StartY + (MS_S32)(u4H * (handle->strAEStat.strWins[idx].EndY - handle->strAEStat.strWins[idx].StartY) + (handle->strAEStat.strWins[idx].NumY >> 1)) / handle->strAEStat.strWins[idx].NumY) < handle->strAEStat.strWins[idx].StartY) ? handle->strAEStat.strWins[idx].StartY :
            (handle->strAEStat.strWins[idx].StartY + (MS_S32)(u4H * (handle->strAEStat.strWins[idx].EndY - handle->strAEStat.strWins[idx].StartY) + (handle->strAEStat.strWins[idx].NumY >> 1)) / handle->strAEStat.strWins[idx].NumY));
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
    handle->strUserParam.bIsChanged = MS_TRUE;
    handle->bForceReCal = MS_TRUE;

    return 0;
}

MS_S32 pAE_GetExpMode(cam_ae_handle_t *handle, AE_EXP_MODE *mode)
{
    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] mode:%d\n", __FUNCTION__, handle->eExpMode);

    *mode = handle->strUserParam.eExpMode;

    return 0;
}

inline MS_S32 pAE_SetManualExpo(cam_ae_handle_t *handle, MS_U16 u2FNx10, MS_U32 u4SensorGain, MS_U32 u4ISPGain, MS_U32 u4US)
{
    if ((u4SensorGain >= handle->strPlainLongExpo.u2HWSensorMinGain) && (u4SensorGain <= handle->strPlainLongExpo.u4HWSensorMaxGain) &&
        (u4US >= handle->strPlainLongExpo.u2HWSensorMinUS) &&
        (u4US <= handle->strPlainLongExpo.u4HWSensorMaxUS))
    {
        MS_U32 u4TotalGain;

        handle->strUserParam.strPlainLongExpo.u2FNx10 = u2FNx10;
        handle->strUserParam.strPlainLongExpo.u4ISPGain = u4ISPGain;
        handle->strUserParam.strPlainLongExpo.u4SensorGain = u4SensorGain;
        handle->strUserParam.strPlainLongExpo.u4USec = u4US;

        handle->strUserParam.strApexLongExpo.i4AVxBASE = FNX102AVXBASE(u2FNx10);
        handle->strUserParam.strApexLongExpo.i4TVxBASE = USEC2TVXBASE(u4US);
        u4TotalGain = (u4ISPGain * u4SensorGain + 512) >> 10;
        handle->strUserParam.strApexLongExpo.i4SSVxBASE = GAIN2SVXBASE(u4SensorGain);
        handle->strUserParam.strApexLongExpo.i4DSVxBASE = (MS_S32)GAIN2SVXBASE(u4TotalGain) - handle->strUserParam.strApexLongExpo.i4SSVxBASE;
        handle->strUserParam.bIsChanged = MS_TRUE;
    }
    else
    {
        CamOsPrintf("[%s] Gain/Shutter Min-Max: %hu/%u, %hu/%u, FN:%hu, SG:%u, DG:%u, US:%u\n", __FUNCTION__,
                    handle->strPlainLongExpo.u2HWSensorMinGain, handle->strPlainLongExpo.u4HWSensorMaxGain,
                    handle->strPlainLongExpo.u2HWSensorMinUS, handle->strPlainLongExpo.u4HWSensorMaxUS,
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

inline MS_S32 pAE_SetManualExpoShort(cam_ae_handle_t *handle, MS_U16 u2FNx10, MS_U32 u4SensorGain, MS_U32 u4ISPGain, MS_U32 u4US)
{
    if ((u4SensorGain >= handle->strPlainShortExpo.u2HWSensorMinGain) && (u4SensorGain <= handle->strPlainShortExpo.u4HWSensorMaxGain) &&
        (u4US >= handle->strPlainShortExpo.u2HWSensorMinUS) &&
        (u4US <= handle->strPlainShortExpo.u4HWSensorMaxUS))
    {
        MS_U32 u4TotalGain;

        handle->strUserParam.strPlainShortExpo.u2FNx10 = u2FNx10;
        handle->strUserParam.strPlainShortExpo.u4ISPGain = u4ISPGain;
        handle->strUserParam.strPlainShortExpo.u4SensorGain = u4SensorGain;
        handle->strUserParam.strPlainShortExpo.u4USec = u4US;

        handle->strUserParam.strApexShortExpo.i4AVxBASE = FNX102AVXBASE(u2FNx10);
        handle->strUserParam.strApexShortExpo.i4TVxBASE = USEC2TVXBASE(u4US);
        u4TotalGain = (u4ISPGain * u4SensorGain + 512) >> 10;
        handle->strUserParam.strApexShortExpo.i4SSVxBASE = GAIN2SVXBASE(u4SensorGain);
        handle->strUserParam.strApexShortExpo.i4DSVxBASE = (MS_S32)GAIN2SVXBASE(u4TotalGain) - handle->strUserParam.strApexShortExpo.i4SSVxBASE;
        handle->strUserParam.bIsChanged = MS_TRUE;
    }
    else
    {
        CamOsPrintf("[%s] Short exposure Gain/Shutter Min-Max: %hu/%u, %hu/%u, SG:%u, US:%u\n", __FUNCTION__,
                    handle->strPlainShortExpo.u2HWSensorMinGain, handle->strPlainShortExpo.u4HWSensorMaxGain,
                    handle->strPlainShortExpo.u2HWSensorMinUS, handle->strPlainShortExpo.u4HWSensorMaxUS,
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

inline MS_S32 pAE_SetTarget(cam_ae_handle_t *handle, INTP_LUT *target)
{
    if (target == NULL)
    {
        CamOsPrintf("[%s] Null!!\n", __FUNCTION__);
        return -1;
    }

    memcpy(&handle->strTargetLut, target, sizeof(INTP_LUT));
    handle->bForceReCal = MS_TRUE;

    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] Num:%d, target[0]:%d, target[Num-1]:%d\n", __FUNCTION__, handle->strTargetLut.u2NumOfPoints,
                    handle->strTargetLut.i4Y[0], handle->strTargetLut.i4Y[handle->strTargetLut.u2NumOfPoints - 1]);

    return 0;
}

inline MS_S32 pAE_GetTarget(cam_ae_handle_t *handle, INTP_LUT *target)
{
    if (target == NULL)
    {
        CamOsPrintf("[%s] Null!!\n", __FUNCTION__);
        return -1;
    }

    memcpy(target, &handle->strTargetLut, sizeof(INTP_LUT));

    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] Num:%d, target[0]:%d, target[Num-1]:%d\n", __FUNCTION__, handle->strTargetLut.u2NumOfPoints,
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

inline MS_S32 pAE_GetConvergeSpeed(cam_ae_handle_t *handle, MS_U32 *speed_X, MS_U32 *speed_Y)
{
    memcpy(speed_X, handle->strUserParam.strConvRatio.i4X, sizeof(MS_U32) * 4);
    memcpy(speed_Y, handle->strUserParam.strConvRatio.i4Y, sizeof(MS_U32) * 4);

    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] \n", __FUNCTION__);

    return 0;
}

inline MS_S32 pAE_SetMinMaxShutterUS(cam_ae_handle_t *handle, MS_U16 u2MinShutterUS, MS_U32 u4MaxShutterUS)
{
    handle->strPlainLongExpo.u2MinShutter = u2MinShutterUS;
    handle->strPlainLongExpo.u4MaxShutter = u4MaxShutterUS;
    handle->bForceReCal = MS_TRUE;

    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] Min/Max:%hu,%u\n", __FUNCTION__, u2MinShutterUS, u4MaxShutterUS);

    return 0;
}

MS_S32 pAE_GetMinMaxShutterUS(cam_ae_handle_t *handle, MS_U16 *u2MinShutterUS, MS_U32 *u4MaxShutterUS)
{
    *u2MinShutterUS = handle->strPlainLongExpo.u2MinShutter;
    *u4MaxShutterUS = handle->strPlainLongExpo.u4MaxShutter;

    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] Min/Max:%hu,%u\n", __FUNCTION__, *u2MinShutterUS, *u4MaxShutterUS);

    return 0;
}

MS_S32 pAE_SetMinMaxAperture(cam_ae_handle_t *handle, MS_U16 u2MinAperture, MS_U16 u2MaxAperture)
{
    MS_U32 u4NumPoints;

    if (u2MinAperture < 10)
    {
        CamOsPrintf("[%s] Aperture limited to %03d, input : %03d\n", __FUNCTION__, 10, u2MinAperture);
        u2MinAperture = 10;
    }
    else if (u2MinAperture > 220)
    {
        CamOsPrintf("[%s] Aperture limited to %03d, input : %03d\n", __FUNCTION__, 220, u2MinAperture);
        u2MinAperture = 220;
    }

    if (u2MaxAperture < 10)
    {
        CamOsPrintf("[%s] Aperture limited to %03d, input : %03d\n", __FUNCTION__, 10, u2MaxAperture);
        u2MaxAperture = 10;
    }
    else if (u2MaxAperture > 220)
    {
        CamOsPrintf("[%s] Aperture limited to %03d, input : %03d\n", __FUNCTION__, 220, u2MaxAperture);
        u2MaxAperture = 220;
    }

    u4NumPoints = pAE_GetExpTblMaxIdx(handle);
    u2MinAperture = (u2MinAperture > AVXBASE2FNX10(handle->strApexLongExpoTbl.Points[0].i4AVxBASE)) ? AVXBASE2FNX10(handle->strApexLongExpoTbl.Points[0].i4AVxBASE) :
                    ((u2MinAperture < AVXBASE2FNX10(handle->strApexLongExpoTbl.Points[u4NumPoints - 1].i4AVxBASE)) ? AVXBASE2FNX10(handle->strApexLongExpoTbl.Points[u4NumPoints - 1].i4AVxBASE) : u2MinAperture);
    u2MaxAperture = (u2MaxAperture > AVXBASE2FNX10(handle->strApexLongExpoTbl.Points[0].i4AVxBASE)) ? AVXBASE2FNX10(handle->strApexLongExpoTbl.Points[0].i4AVxBASE) :
                    ((u2MaxAperture < AVXBASE2FNX10(handle->strApexLongExpoTbl.Points[u4NumPoints - 1].i4AVxBASE)) ? AVXBASE2FNX10(handle->strApexLongExpoTbl.Points[u4NumPoints - 1].i4AVxBASE) : u2MaxAperture);

    handle->strPlainLongExpo.u2HWMinAperture = u2MinAperture;
    handle->strPlainLongExpo.u2HWMaxAperture = u2MaxAperture;
    handle->bForceReCal = MS_TRUE;

    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] Aperture Min/Max : %u / %u\n", __FUNCTION__, u2MinAperture, u2MaxAperture);

    return 0;
}

MS_S32 pAE_GetMinMaxAperture(cam_ae_handle_t *handle, MS_U16 *u2MinAperture, MS_U16 *u2MaxAperture)
{
    *u2MinAperture = handle->strPlainLongExpo.u2HWMinAperture;
    *u2MaxAperture = handle->strPlainLongExpo.u2HWMaxAperture;

    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] Aperture Min/Max : %u / %u\n", __FUNCTION__, *u2MinAperture, *u2MaxAperture);

    return 0;
}

MS_S32 pAE_SetMaxGains(cam_ae_handle_t *handle, MS_U32 u4MaxISPGain, MS_U32 u4MaxSensorGain)
{
    if (u4MaxISPGain < 1024)
    {
        CamOsPrintf("[%s] gain limited to %04d, input : %06d\n", __FUNCTION__, 1024, u4MaxISPGain);
        u4MaxISPGain = 1024;
    }

    if (u4MaxSensorGain < 1024)
    {
        CamOsPrintf("[%s] gain limited to %04d, input : %06d\n", __FUNCTION__, 1024, u4MaxSensorGain);
        u4MaxSensorGain = 1024;
    }

    if (u4MaxISPGain > handle->strPlainLongExpo.u4HWISPMaxGain)
    {
        CamOsPrintf("[%s] u4MaxISPGain > HW : %06d\n", __FUNCTION__, handle->strPlainLongExpo.u4HWISPMaxGain);
        u4MaxISPGain = handle->strPlainLongExpo.u4HWISPMaxGain;
    }

    if (u4MaxSensorGain > handle->strPlainLongExpo.u4HWSensorMaxGain)
    {
        CamOsPrintf("[%s] u4MaxSensorGain > HW : %06d\n", __FUNCTION__, handle->strPlainLongExpo.u4HWSensorMaxGain);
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

MS_S32 pAE_SetMinGains(cam_ae_handle_t *handle, MS_U16 u2MinISPGain, MS_U16 u2MinSensorGain)
{
    if (u2MinISPGain < 1024)
    {
        CamOsPrintf("[%s] gain limited to %04d, input : %06d\n", __FUNCTION__, 1024, u2MinISPGain);
        u2MinISPGain = 1024;
    }

    if (u2MinSensorGain < 1024)
    {
        CamOsPrintf("[%s] gain limited to %04d, input : %06d\n", __FUNCTION__, 1024, u2MinSensorGain);
        u2MinSensorGain = 1024;
    }

    if (u2MinISPGain > handle->strPlainLongExpo.u4HWISPMaxGain)
    {
        CamOsPrintf("[%s] u4MinISPGain > HW : %06d\n", __FUNCTION__, handle->strPlainLongExpo.u4HWISPMaxGain);
        u2MinISPGain = handle->strPlainLongExpo.u4HWISPMaxGain;
    }

    if (u2MinSensorGain > handle->strPlainLongExpo.u4HWSensorMaxGain)
    {
        CamOsPrintf("[%s] u4MinSensorGain > HW : %06d\n", __FUNCTION__, handle->strPlainLongExpo.u4HWSensorMaxGain);
        u2MinSensorGain = handle->strPlainLongExpo.u4HWSensorMaxGain;
    }

    handle->strPlainLongExpo.u2MinISPGain = u2MinISPGain;
    handle->strPlainLongExpo.u2MinSensorGain = u2MinSensorGain;
    handle->bForceReCal = MS_TRUE;

    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] Max ISP/Sensor : %hu / %hu\n", __FUNCTION__, u2MinISPGain, u2MinSensorGain);

    return 0;
}

MS_S32 pAE_GetMinGains(cam_ae_handle_t *handle, MS_U16 *u2MinISPGain, MS_U16 *u2MinSensorGain)
{
    *u2MinISPGain = handle->strPlainLongExpo.u2MinISPGain;
    *u2MinSensorGain = handle->strPlainLongExpo.u2MinSensorGain;

    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] Min ISP/Sensor : %hu / %hu\n", __FUNCTION__, *u2MinISPGain, *u2MinSensorGain);

    return 0;
}

MS_S32 pAE_SetPlainExpTbl(cam_ae_handle_t *handle, AE_EXPO_TBL *pPlainLongExpoTbl)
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

    if ((pPlainLongExpoTbl == NULL) || (pPlainLongExpoTbl->u2NumPoints == 0))
    {
        CamOsPrintf("[%26s] --------------- NULL pointer OR EmptyExpoTbl:%hu !!\n", __FUNCTION__, pPlainLongExpoTbl ? pPlainLongExpoTbl->u2NumPoints : 0);
        return -1;
    }

    for (i = 0; i < pPlainLongExpoTbl->u2NumPoints; i++)
    {
        if (pPlainLongExpoTbl->ExpoTbl[i].u4SensorGain == 0)
        {
            CamOsPrintf("[%26s] ---------------  PlainLongExpoTbl->ExpoTbl[%2d].u4SensorGain = %lu(0)!!\n", __FUNCTION__, i, pPlainLongExpoTbl->ExpoTbl[i].u4SensorGain);
            return -1;
        }
        if (pPlainLongExpoTbl->ExpoTbl[i].u2FNumx10 == 0)
        {
            CamOsPrintf("[%26s] --------------- pPlainLongExpoTbl->ExpoTbl[%2d].u2FNumx10 = 0!!\n", __FUNCTION__, i);
            return -1;
        }

        u4TmpISPGain = (pPlainLongExpoTbl->ExpoTbl[i].u4TotalGain << 10) / pPlainLongExpoTbl->ExpoTbl[i].u4SensorGain;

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
            CamOsPrintf("[%26s] Index = %2d, DG Max - TBL > HW = %6d > %6d \n", __FUNCTION__, i, u4MaxISPGain, handle->strPlainLongExpo.u4HWISPMaxGain);
            u4MaxISPGain = handle->strPlainLongExpo.u4HWISPMaxGain;
        }

        if (u4MaxSensorGain < pPlainLongExpoTbl->ExpoTbl[i].u4SensorGain)
            u4MaxSensorGain = pPlainLongExpoTbl->ExpoTbl[i].u4SensorGain;

        if (u4MinSensorGain >= pPlainLongExpoTbl->ExpoTbl[i].u4SensorGain)
            u4MinSensorGain = pPlainLongExpoTbl->ExpoTbl[i].u4SensorGain;

        pPlainLongExpoTbl->TotalE[i] = CamOsMathDivU64((MS_U64)pPlainLongExpoTbl->ExpoTbl[i].u4TotalGain * pPlainLongExpoTbl->ExpoTbl[i].u4USec * 1024,
                                                       (MS_U64)pPlainLongExpoTbl->ExpoTbl[i].u2FNumx10 * pPlainLongExpoTbl->ExpoTbl[i].u2FNumx10, &nRemainder);

        if (handle->u2DbgLevel & 0x20)
            CamOsPrintf("[%24s]--idx:%2d----F#/US/TGain/AGain/TotalE:%3hu/%6lu/%6lu/%6lu/%12llu\n", __FUNCTION__, i,
                        pPlainLongExpoTbl->ExpoTbl[i].u2FNumx10, pPlainLongExpoTbl->ExpoTbl[i].u4USec, pPlainLongExpoTbl->ExpoTbl[i].u4TotalGain,
                        pPlainLongExpoTbl->ExpoTbl[i].u4SensorGain, pPlainLongExpoTbl->TotalE[i]);
    }

    if (handle->u4CurFPS > 30000)
        u4MaxUSec = 1000000000 / handle->u4CurFPS;

    pPlainLongExpoTbl->u2MinISPGain = u4MinISPGain;
    pPlainLongExpoTbl->u2MinSensorGain = u4MinSensorGain;
    pPlainLongExpoTbl->u2MinUSec = u4MinUSec;
    pPlainLongExpoTbl->u4MaxISPGain = u4MaxISPGain;
    pPlainLongExpoTbl->u4MaxSensorGain = u4MaxSensorGain;
    pPlainLongExpoTbl->u4MaxUSec = u4MaxUSec;

    bValidTbl = (handle->strPlainLongExpo.u2HWSensorMinGain <= u4MinSensorGain) && (u4MaxSensorGain <= handle->strPlainLongExpo.u4HWSensorMaxGain) &&
                (handle->strPlainLongExpo.u2HWSensorMinUS <= u4MinUSec) &&
                (u4MaxUSec <= handle->strPlainLongExpo.u4HWSensorMaxUS);

    if (bValidTbl)
    {
        handle->strPlainLongExpo.u2MinISPGain = u4MinISPGain;
        handle->strPlainLongExpo.u4MaxISPGain = u4MaxISPGain;
        handle->strPlainLongExpo.u2MinSensorGain = u4MinSensorGain;
        handle->strPlainLongExpo.u4MaxSensorGain = u4MaxSensorGain;
        handle->strPlainLongExpo.u2MinShutter = u4MinUSec;
        handle->strPlainLongExpo.u4MaxShutter = u4MaxUSec;
        handle->strPlainLongExpo.u2HWMinAperture = u4MinAperture;
        handle->strPlainLongExpo.u2HWMaxAperture = u4MaxAperture;

        if (handle->u2DbgLevel & 0x20)
            CamOsPrintf("[%24s]----Min/Max F#: %hu,%hu, Min/Max Shutter: %hu,%lu, Min/Max AGain: %hu,%lu, Min/Max DGain: %hu,%lu \n", __FUNCTION__,
                        handle->strPlainLongExpo.u2HWMinAperture, handle->strPlainLongExpo.u2HWMaxAperture,
                        handle->strPlainLongExpo.u2MinShutter, handle->strPlainLongExpo.u4MaxShutter,
                        handle->strPlainLongExpo.u2MinSensorGain, handle->strPlainLongExpo.u4MaxSensorGain,
                        handle->strPlainLongExpo.u2MinISPGain, handle->strPlainLongExpo.u4MaxISPGain);

        memcpy(&handle->strPlainLongExpoTbl, pPlainLongExpoTbl, sizeof(AE_EXPO_TBL));
        memcpy(&handle->strUserParam.strPlainLongExpoTbl, pPlainLongExpoTbl, sizeof(AE_EXPO_TBL));

        AE_ConversionExpoTbl(&handle->strApexLongExpoTbl, pPlainLongExpoTbl);

        handle->bForceReCal = MS_TRUE;

        return 0;
    }

    CamOsPrintf("[%26s]-------------HW:%hu/%lu/%hu/%lu-----TBL:%lu/%lu/%lu/%lu-----Plain Table is not valid!\n", __FUNCTION__,
                handle->strPlainLongExpo.u2HWSensorMinGain, handle->strPlainLongExpo.u4HWSensorMaxGain,
                handle->strPlainLongExpo.u2HWSensorMinUS, handle->strPlainLongExpo.u4HWSensorMaxUS,
                u4MinSensorGain, u4MaxSensorGain, u4MinUSec, u4MaxUSec);

    return -1;
}

MS_S32 pAE_SetPlainShortExpTbl(cam_ae_handle_t *handle, AE_EXPO_TBL *pPlainShortExpoTbl)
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

    if ((pPlainShortExpoTbl == NULL) || (pPlainShortExpoTbl->u2NumPoints == 0))
    {
        CamOsPrintf("[%26s] --------------- NULL pointer OR EmptyExpoTbl:%hu !!\n", __FUNCTION__, pPlainShortExpoTbl ? pPlainShortExpoTbl->u2NumPoints : 0);
        return -1;
    }

    for (i = 0; i < pPlainShortExpoTbl->u2NumPoints; i++)
    {
        if (pPlainShortExpoTbl->ExpoTbl[i].u4SensorGain == 0)
        {
            CamOsPrintf("[%26s] --------------- PlainShortExpoTbl->ExpoTbl[%2d].u4SensorGain = %lu(0)!!\n", __FUNCTION__, i, pPlainShortExpoTbl->ExpoTbl[i].u4SensorGain);
            return -1;
        }
        if (pPlainShortExpoTbl->ExpoTbl[i].u2FNumx10 == 0)
        {
            CamOsPrintf("[%26s] --------------- pPlainShortExpoTbl->ExpoTbl[%2d].u2FNumx10 = 0!!\n", __FUNCTION__, i);
            return -1;
        }

        u4TmpISPGain = (pPlainShortExpoTbl->ExpoTbl[i].u4TotalGain << 10) / pPlainShortExpoTbl->ExpoTbl[i].u4SensorGain;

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
            CamOsPrintf("[%26s] Index = %2d, DG Max - TBL > HW = %6d > %6d \n", __FUNCTION__, i, u4MaxISPGain, handle->strPlainLongExpo.u4HWISPMaxGain);
            u4MaxISPGain = handle->strPlainShortExpo.u4HWISPMaxGain;
        }

        if (u4MaxSensorGain < pPlainShortExpoTbl->ExpoTbl[i].u4SensorGain)
            u4MaxSensorGain = pPlainShortExpoTbl->ExpoTbl[i].u4SensorGain;

        if (u4MinSensorGain >= pPlainShortExpoTbl->ExpoTbl[i].u4SensorGain)
            u4MinSensorGain = pPlainShortExpoTbl->ExpoTbl[i].u4SensorGain;

        pPlainShortExpoTbl->TotalE[i] = CamOsMathDivU64((MS_U64)pPlainShortExpoTbl->ExpoTbl[i].u4TotalGain * pPlainShortExpoTbl->ExpoTbl[i].u4USec * 1024,
                                                        (MS_U64)pPlainShortExpoTbl->ExpoTbl[i].u2FNumx10 * pPlainShortExpoTbl->ExpoTbl[i].u2FNumx10, &nRemainder);

        if (handle->u2DbgLevel & 0x20)
            CamOsPrintf("[%24s]--idx:%2d----F#/US/TGain/AGain/TotalE:%3hu/%6lu/%6lu/%6lu/%12llu\n", __FUNCTION__, i,
                        pPlainShortExpoTbl->ExpoTbl[i].u2FNumx10, pPlainShortExpoTbl->ExpoTbl[i].u4USec, pPlainShortExpoTbl->ExpoTbl[i].u4TotalGain,
                        pPlainShortExpoTbl->ExpoTbl[i].u4SensorGain, pPlainShortExpoTbl->TotalE[i]);
    }

    if (handle->u4CurFPS > 30000)
        u4MaxUSec = 1000000000 / handle->u4CurFPS;

    pPlainShortExpoTbl->u2MinISPGain = u4MinISPGain;
    pPlainShortExpoTbl->u2MinSensorGain = u4MinSensorGain;
    pPlainShortExpoTbl->u2MinUSec = u4MinUSec;
    pPlainShortExpoTbl->u4MaxISPGain = u4MaxISPGain;
    pPlainShortExpoTbl->u4MaxSensorGain = u4MaxSensorGain;
    pPlainShortExpoTbl->u4MaxUSec = u4MaxUSec;

    bValidTbl = (handle->strPlainShortExpo.u2HWSensorMinGain <= u4MinSensorGain) && (u4MaxSensorGain <= handle->strPlainShortExpo.u4HWSensorMaxGain) &&
                (handle->strPlainShortExpo.u2HWSensorMinUS <= u4MinUSec) &&
                (u4MaxUSec <= handle->strPlainShortExpo.u4HWSensorMaxUS);

    if (bValidTbl)
    {
        handle->strPlainShortExpo.u2MinISPGain = u4MinISPGain;
        handle->strPlainShortExpo.u4MaxISPGain = u4MaxISPGain;
        handle->strPlainShortExpo.u2MinSensorGain = u4MinSensorGain;
        handle->strPlainShortExpo.u4MaxSensorGain = u4MaxSensorGain;
        handle->strPlainShortExpo.u2MinShutter = u4MinUSec;
        handle->strPlainShortExpo.u4MaxShutter = u4MaxUSec;
        handle->strPlainShortExpo.u2HWMinAperture = u2MinAperture;
        handle->strPlainShortExpo.u2HWMaxAperture = u2MaxAperture;

        if (handle->u2DbgLevel & 0x20)
            CamOsPrintf("[%24s]----Min/Max F#: %hu,%hu, Min/Max Shutter: %hu,%lu, Min/Max AGain: %hu,%lu, Min/Max DGain: %hu,%lu \n", __FUNCTION__,
                        handle->strPlainShortExpo.u2HWMinAperture, handle->strPlainShortExpo.u2HWMaxAperture,
                        handle->strPlainShortExpo.u2MinShutter, handle->strPlainShortExpo.u4MaxShutter,
                        handle->strPlainShortExpo.u2MinSensorGain, handle->strPlainShortExpo.u4MaxSensorGain,
                        handle->strPlainShortExpo.u2MinISPGain, handle->strPlainShortExpo.u4MaxISPGain);

        memcpy(&handle->strPlainShortExpoTbl, pPlainShortExpoTbl, sizeof(AE_EXPO_TBL));
        memcpy(&handle->strUserParam.strPlainShortExpoTbl, pPlainShortExpoTbl, sizeof(AE_EXPO_TBL));

        AE_ConversionExpoTbl(&handle->strApexShortExpoTbl, pPlainShortExpoTbl);

        handle->bForceReCal = MS_TRUE;

        return 0;
    }

    CamOsPrintf("[%26s]-------------HW:%hu/%lu/%hu/%lu-----TBL:%lu/%lu/%lu/%lu-----Plain Table is not valid!\n", __FUNCTION__,
                handle->strPlainShortExpo.u2HWSensorMinGain, handle->strPlainShortExpo.u4HWSensorMaxGain,
                handle->strPlainShortExpo.u2HWSensorMinUS, handle->strPlainShortExpo.u4HWSensorMaxUS,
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

inline MS_S32 pAE_SetAEWinWgtType(cam_ae_handle_t *handle, AE_WIN_WGT wght)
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

inline MS_S32 pAE_GetAEWinWgtTbl(cam_ae_handle_t *handle, MS_U8 *pAverageWghtTbl, MS_U8 *pCenterWghtTbl, MS_U8 *pSpotWghtTbl)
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

inline MS_S32 pAE_SetFlicker(cam_ae_handle_t *handle, AE_BANDING bs)
{
    handle->strUserParam.eFlicker = bs;
    handle->strUserParam.bIsChanged = MS_TRUE;

    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] BS : %s\n", __FUNCTION__, (bs == BANDING_50HZ) ? "50Hz" : "60Hz");

    return 0;
}

MS_S32 pAE_GetFlicker(cam_ae_handle_t *handle, AE_BANDING *bs)
{
    *bs = handle->strUserParam.eFlicker;

    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] BS : %s\n", __FUNCTION__, (*bs == BANDING_50HZ) ? "50Hz" : "60Hz");

    return 0;
}

inline MS_S32 pAE_SetFlickerMode(cam_ae_handle_t *handle, AE_FLICKER_MODE mode)
{
    handle->strUserParam.eFlickerMode = (mode > AE_FLICKER_MANUAL) ? AE_FLICKER_MANUAL : mode;
    handle->strUserParam.bIsChanged = MS_TRUE;

    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] mode : %7s\n", __FUNCTION__,
                    (mode == AE_FLICKER_AUTO) ? "AUTO" : ((mode == AE_FLICKER_MANUAL) ? "MANUAL" : ((mode == AE_FLICKER_DISABLE) ? "DISABLE" : "UNKNOW")));

    return 0;
}

MS_S32 pAE_GetFlickerMode(cam_ae_handle_t *handle, AE_FLICKER_MODE *mode)
{
    *mode = handle->strUserParam.eFlickerMode;

    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] mode : %7s\n", __FUNCTION__,
                    (*mode == AE_FLICKER_AUTO) ? "AUTO" : ((*mode == AE_FLICKER_MANUAL) ? "MANUAL" : ((*mode == AE_FLICKER_DISABLE) ? "DISABLE" : "UNKNOW")));

    return 0;
}

inline MS_S32 pAE_SetFlickerModeEX(cam_ae_handle_t *handle, AE_FLICKER_DETECT_TYPE_t *strParam)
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
        CamOsPrintf("[%24s] Auto = %5s, OpType = %6s, AmpSensitivity = %3u, ScoreThd = %3u, RefreshCycles = %4u, ValidTimes = %3u, Flicker Mode = %s\n", __FUNCTION__,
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
        CamOsPrintf("[%24s] Auto = %5s, OpType = %6s, AmpSensitivity = %3u, ScoreThd = %3u, RefreshCycles = %4u, ValidTimes = %3u, Flicker Mode = %s\n", __FUNCTION__,
                    (strParam->bEnable != MS_FALSE) ? "TRUE" : "FALSE", (strParam->enOpType == OP_TYP_AUTO) ? "AUTO" : "MANUAL",
                    strParam->uAmpSensitivity, strParam->uScoreThd, strParam->uRefreshCycles, strParam->uValidTimesThd,
                    (strParam->eFlickerType == AE_FLICKER_DETECT_50HZ) ? "50HZ" : "60HZ");

    return 0;
}

inline MS_S32 pAE_SetAEStrategy(cam_ae_handle_t *handle, AE_STRATEGY_PARAM *strParam)
{
    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] %d/%lu/%hu/%hu upper[0]:%d/%d, lower[0]:%d/%d\n", __FUNCTION__, strParam->eStrategy, strParam->u4Weighting,
                    strParam->strLowerBound.u2NumOfPoints, strParam->strUpperBound.u2NumOfPoints,
                    strParam->strUpperBound.i4X[0], strParam->strUpperBound.i4Y[0], strParam->strLowerBound.i4X[0], strParam->strLowerBound.i4Y[0]);

    if ((strParam->strLowerBound.u2NumOfPoints == 0) || (strParam->strUpperBound.u2NumOfPoints == 0))
    {
        CamOsPrintf("[%s] At least one value for Upper/Lower bound\n", __FUNCTION__);
        return -1;
    }

    memcpy(&handle->strUserParam.strStrategyParam, strParam, sizeof(AE_STRATEGY_PARAM));
    handle->strUserParam.bIsChanged = MS_TRUE;

    return 0;
}

inline MS_S32 pAE_GetAEStrategy(cam_ae_handle_t *handle, AE_STRATEGY_PARAM *strParam)
{
    memcpy(strParam, &handle->strStrategyParam, sizeof(AE_STRATEGY_PARAM));

    strParam->u4AutoStrength = handle->strToneBalance.u4Strength;
    strParam->u4AutoSensitivity = handle->strToneBalance.u4Sensitivity;
    strParam->u4BrightToneStrength = handle->strStrategyBTDT.u4BTStrength;
    strParam->u4BrightToneSensitivity = handle->strStrategyBTDT.u4BTSensitivity;
    strParam->u4DarkToneStrength = handle->strStrategyBTDT.u4DTStrength;
    strParam->u4DarkToneSensitivity = handle->strStrategyBTDT.u4DTSensitivity;

    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] Stgy:%d, Weight:%lu, Up Y:%d,%d,%d,%d, Down Y:%d,%d,%d,%d\n", __FUNCTION__,
                    handle->strUserParam.strStrategyParam.eStrategy, handle->strUserParam.strStrategyParam.u4Weighting,
                    handle->strUserParam.strStrategyParam.strUpperBound.i4Y[0], handle->strUserParam.strStrategyParam.strUpperBound.i4Y[1],
                    handle->strUserParam.strStrategyParam.strUpperBound.i4Y[2], handle->strUserParam.strStrategyParam.strUpperBound.i4Y[3],
                    handle->strUserParam.strStrategyParam.strLowerBound.i4Y[0], handle->strUserParam.strStrategyParam.strLowerBound.i4Y[1],
                    handle->strUserParam.strStrategyParam.strLowerBound.i4Y[2], handle->strUserParam.strStrategyParam.strLowerBound.i4Y[3]);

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

MS_S32 pAE_SetRGBIRAE(cam_ae_handle_t *handle, AE_RGBIR_AE *strParam)
{
    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] enable:%d, MaxYWithIR:%u, MinISPGainCompRatio:%u\n", __FUNCTION__, strParam->bEnable,
                    strParam->u16MaxYWithIR, strParam->u16MinISPGainCompRatio);

    handle->strUserParam.strRGBIRAE = *strParam;
    handle->strUserParam.bIsChanged = MS_TRUE;

    return 0;
}

MS_S32 pAE_GetRGBIRAE(cam_ae_handle_t *handle, AE_RGBIR_AE *strParam)
{
    strParam->bEnable = handle->strRgbirParam.bEnable;
    strParam->u16MaxYWithIR = handle->strRgbirParam.u2TotalMaxLimit;
    strParam->u16MinISPGainCompRatio = handle->strRgbirParam.u2IRFeedBakckRatioMinLimit;

    if (handle->u2DbgLevel & 0x20)
        CamOsPrintf("[%24s] Enable:%d, IR_Total_Max_Limit:%hu, MinISPGainCompRatio:%hu\n", __FUNCTION__, handle->strRgbirParam.bEnable,
                    handle->strRgbirParam.u2TotalMaxLimit, handle->strRgbirParam.u2IRFeedBakckRatioMinLimit);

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

inline MS_U32 pAE_GetHist(cam_ae_handle_t *handle, MS_U32 *pHist128)
{
    if (handle->strAEStat.u2Hist[1] != NULL)
    {
        MS_S32 i;

        for (i = 0; i < 128; i++)
            pHist128[i] = handle->strAEStat.u2Hist[1][i];

        if (handle->u2DbgLevel & 0x20)
            CamOsPrintf("[%24s] pHist128[0]:%u, pHist128[16]:%u, pHist128[32]:%u, pHist128[64]:%u\n", __FUNCTION__, pHist128[0], pHist128[16],
                        pHist128[32], pHist128[64]);
    }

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
    handle->strUserParam.strStbParam = *StrStbParam;
    handle->strUserParam.strStbParam.bEnable = (handle->strUserParam.strStbParam.bEnable > MS_TRUE) ? MS_TRUE : handle->strUserParam.strStbParam.bEnable;
    handle->strUserParam.strStbParam.u2DiffThd = (handle->strUserParam.strStbParam.u2DiffThd > 20) ? 20 : handle->strUserParam.strStbParam.u2DiffThd;
    handle->strUserParam.strStbParam.u2Percent = (handle->strUserParam.strStbParam.u2Percent > 100) ? 100 : handle->strUserParam.strStbParam.u2Percent;

    handle->strUserParam.bIsChanged = MS_TRUE;
    handle->bForceReCal = MS_TRUE;

    return 0;
}

MS_S32 pAE_GetStabilizerParam(cam_ae_handle_t *handle, AE_STABILIZER_PARAM *StrStbParam)
{
    *StrStbParam = handle->strUserParam.strStbParam;

    return 0;
}

MS_S32 pAE_SetLumaWgtParam(cam_ae_handle_t *handle, AE_LUMA_WGT_PARAM *pstrLumaWgtParam)
{
    AE_LUMA_WGT_PARAM *pParam = &handle->strUserParam.strLumaWgtParam;

    *pParam = *pstrLumaWgtParam;
    pParam->bEnable = (pParam->bEnable > MS_TRUE) ? MS_TRUE : pParam->bEnable;
    pParam->strWeightLuma.u2NumOfPoints = (pParam->strWeightLuma.u2NumOfPoints > 16) ? 16 : pParam->strWeightLuma.u2NumOfPoints;
    pParam->strWeightSatCnt.u2NumOfPoints = (pParam->strWeightSatCnt.u2NumOfPoints > 16) ? 16 : pParam->strWeightSatCnt.u2NumOfPoints;
    if (!pParam->strWeightLuma.u2NumOfPoints || !pParam->strWeightSatCnt.u2NumOfPoints)
        pParam->bEnable = MS_FALSE;

    handle->strUserParam.bIsChanged = MS_TRUE;
    handle->bForceReCal = MS_TRUE;

    return 0;
}

MS_S32 pAE_GetLumaWgtParam(cam_ae_handle_t *handle, AE_LUMA_WGT_PARAM *pstrLumaWgtParam)
{
    *pstrLumaWgtParam = handle->strUserParam.strLumaWgtParam;

    return 0;
}

MS_S32 pAE_SetDayNightDetectionParam(cam_ae_handle_t *handle, AE_DAYNIGHT_DETECTION_PARAM *StrDNDetectParam)
{
    handle->strUserParam.strDNDetectionParam = *StrDNDetectParam;

    handle->strUserParam.bIsChanged = MS_TRUE;
    handle->bForceReCal = MS_TRUE;

    return 0;
}

MS_S32 pAE_GetDayNightDetectionParam(cam_ae_handle_t *handle, AE_DAYNIGHT_DETECTION_PARAM *StrDNDetectParam)
{
    *StrDNDetectParam = handle->strUserParam.strDNDetectionParam;

    return 0;
}

MS_S32 AE_FlickerFrequencyDetect(cam_ae_handle_t *handle)
{
    MS_U32 i, j, k;
    MS_S32 diff;
    MS_U32 AbsoluteDiff;

    MS_U32 binNum = handle->AeInputParameter->AvgBlkY;
    MS_U32 binStep;
    MS_U32 amp_width = binNum >> 1;

    MS_U32 bound;
    MS_U32 avg = 0;
    MS_U8 u50TriggerFrameCount = 7;
    MS_U8 u60TriggerFrameCount = 5;

    AE_FLICKER_DETECT_STATE *pState = &handle->strFlickerDetect;

    CamOsPrintf("[%s] Frame Counts (Current/Delay) = (%2d,%2d), FPS - (Current,Deband) = (%6d,%6d)\n", __FUNCTION__, pState->u4RefreshCnt, pState->u4DelayCnt,
                handle->u4CurFPS, handle->u4DebandFPS);

    if (pState->u4DelayCnt < 10)
    {
        pState->u4DelayCnt++;
        return 0;
    }

    if (pState->u4RefreshCnt == 1)
    {
        handle->eFlicker = BANDING_60HZ;
        handle->bForceReCal = MS_TRUE;
        pState->u4RefreshCnt = 2;
        CamOsPrintf("[%s] Get Acc - frame counts (60Hz/50Hz) = (%2d,%2d)\n", __FUNCTION__, u60TriggerFrameCount, u50TriggerFrameCount);
        return 0;
    }
    else if (pState->u4RefreshCnt == 2)
    {
        pState->u4RefreshCnt = 3;
        return 0;
    }
    else if (pState->u4RefreshCnt == 3)
    {
        handle->eFlicker = BANDING_50HZ;
        handle->bForceReCal = MS_TRUE;
        pState->u4RefreshCnt = 4;
        return 0;
    }

    if (handle->u2DbgLevel & 0x4000)
        CamOsPrintf("[%s] FlickerDetectACC[0] = \n", __FUNCTION__);
    for (i = 0; i < handle->AeInputParameter->AvgBlkY; i++)
    {
        handle->strAEStat.u4FlickerDetectACC[0][i] = 0;
        for (j = 0; j < handle->AeInputParameter->AvgBlkX; j++)
        {
            handle->strAEStat.u4FlickerDetectACC[0][i] += handle->AeInputParameter->avgs[i * handle->AeInputParameter->AvgBlkX + j].y;
        }
        if (handle->u2DbgLevel & 0x4000)
            CamOsPrintf(" %lu,", handle->strAEStat.u4FlickerDetectACC[0][i]);
    }
    if (handle->u2DbgLevel & 0x4000)
        CamOsPrintf("\n");

    for (k = 0; k < amp_width; k++)
        handle->strAEStat.u4FlickerDetectAmp[k] = 0;

    if (handle->u2DbgLevel & 0x4000)
        CamOsPrintf("[%s] FlickerDetectAmp diff mode = \n", __FUNCTION__);
    for (i = 0; i < binNum; i++)
    {
        diff = handle->strAEStat.u4FlickerDetectACC[0][i] - handle->strAEStat.u4FlickerDetectACC[1][i];
        if (handle->u2DbgLevel & 0x4000)
            CamOsPrintf("diff[%02d] = %-6d\n", i, diff);
        for (k = 0; k < amp_width; k++)
        {
            binStep = k + 1;
            bound = (binNum / (binStep * 2)) * (binStep * 2);
            if (i >= bound)
            {
                if (pState->u4RefreshCnt == 3)
                    if (handle->u2DbgLevel & 0x8000)
                        CamOsPrintf(" %s,", "x");
            }
            else if (((i / binStep) & 1) == 0)
            {
                handle->strAEStat.u4FlickerDetectAmp[k] += diff;
                if (pState->u4RefreshCnt == 3)
                    if (handle->u2DbgLevel & 0x8000)
                        CamOsPrintf(" %s,", "+");
            }
            else
            {
                handle->strAEStat.u4FlickerDetectAmp[k] -= diff;
                if (pState->u4RefreshCnt == 3)
                    if (handle->u2DbgLevel & 0x8000)
                        CamOsPrintf(" %s,", "-");
            }
        }
    }
    if (handle->u2DbgLevel & 0x4000)
        CamOsPrintf("\n");

    if (handle->u2DbgLevel & 0x4000)
        CamOsPrintf("[%s] FlickerDetectAmp = \n", __FUNCTION__);
    for (k = 0; k < amp_width; k++)
    {
        AbsoluteDiff = (handle->strAEStat.u4FlickerDetectAmp[k] < 0) ? -handle->strAEStat.u4FlickerDetectAmp[k] : handle->strAEStat.u4FlickerDetectAmp[k];
        avg += AbsoluteDiff;
        if (handle->u2DbgLevel & 0x4000)
            CamOsPrintf(" %lu,", AbsoluteDiff);
    }
    if (handle->u2DbgLevel & 0x4000)
        CamOsPrintf("\n");

    if (pState->u4RefreshCnt == u60TriggerFrameCount)
    {
        if (handle->u2DbgLevel & 0x2000)
        {
            if (avg == 0)
            {
                pState->u4Avg60 = 99999;
                pState->u4RefreshCnt = 1;
                return 0;
            }
        }

        if (pState->u4Avg60 > avg)
            pState->u4Avg60 = avg;
    }
    else if (pState->u4RefreshCnt == u50TriggerFrameCount)
    {
        if (handle->u2DbgLevel & 0x2000)
        {
            if (avg == 0)
            {
                pState->u4Avg50 = 99999;
                pState->u4RefreshCnt = 3;
                return 0;
            }
        }

        if (pState->u4Avg50 > avg)
            pState->u4Avg50 = avg;
    }

    if (handle->u2DbgLevel & 0x4000)
        CamOsPrintf("[%s] FlickerDetectACC[1] = \n", __FUNCTION__);
    for (i = 0; i < binNum; i++)
    {
        handle->strAEStat.u4FlickerDetectACC[1][i] = handle->strAEStat.u4FlickerDetectACC[0][i];
        if (handle->u2DbgLevel & 0x4000)
            CamOsPrintf(" %lu,", handle->strAEStat.u4FlickerDetectACC[1][i]);
    }
    if (handle->u2DbgLevel & 0x4000)
        CamOsPrintf("\n");

    CamOsPrintf("\n[%s] avg = %u, avg60 = %u, avg50 = %u, RegreshCnt = %u\n", __FUNCTION__, avg, pState->u4Avg60, pState->u4Avg50, pState->u4RefreshCnt);

    if (pState->u4RefreshCnt == u50TriggerFrameCount)
    {
        if (pState->u4Avg60 < pState->u4Avg50)
        {
            handle->eFlickerMode = AE_FLICKER_MANUAL;
            handle->eFlicker = BANDING_60HZ;
            handle->strUserParam.eFlickerMode = AE_FLICKER_MANUAL;
            handle->strUserParam.eFlicker = BANDING_60HZ;
            handle->bForceReCal = MS_TRUE;
        }
        else
        {
            handle->eFlickerMode = AE_FLICKER_MANUAL;
            handle->eFlicker = BANDING_50HZ;
            handle->strUserParam.eFlickerMode = AE_FLICKER_MANUAL;
            handle->strUserParam.eFlicker = BANDING_50HZ;
            handle->bForceReCal = MS_TRUE;
        }
        CamOsPrintf("[%s] HZ = %d\n", __FUNCTION__, (handle->eFlicker == BANDING_60HZ) ? 60 : 50);
        handle->bAutoFlickerFrequencyDetection = MS_FALSE;

        pState->u4RefreshCnt = 1;
        pState->u4Avg60 = 99999;
        pState->u4Avg50 = 99999;
    }
    else
    {
        pState->u4RefreshCnt++;
    }

    return 0;
}

MS_S32 AE_FlickerFrequencyDetect_RunTimeMode(cam_ae_handle_t *handle)
{
    MS_U16 x = 0, y = 0, p = 0, k = 0;
    MS_U8 PartNum = 8;
    MS_S32 abs_diff;
    MS_U32 avg[8];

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
                if (((handle->strFlickerEx.uPeriod * 100) % handle->AeInputParameter->CurFPS) == 0)
                    break;
            }
            else
            {
                if (((handle->strFlickerEx.uPeriod * 120) % handle->AeInputParameter->CurFPS) == 0)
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
            abs_diff = ((abs_diff < 0) ? -abs_diff : abs_diff) - 2;
            avg[k] += (abs_diff >= 0) ? abs_diff : 0;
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
                CamOsPrintf("[%lu] ", handle->strFlickerEx.u4FlickerCnt);
            for (k = 0; k < PartNum; k++)
            {
                if ((avg[k] < handle->strFlickerEx.u4CycleDiffMin[k]) &&
                    ((handle->strFlickerEx.u4CycleDiffMax[k] - avg[k]) > handle->strFlickerEx.strParam.uAmpSensitivity))
                    handle->strFlickerEx.u2DetectedCnt++;

                if (handle->strFlickerEx.bShowMessage)
                    CamOsPrintf("%04lu,", avg[k]);
            }

            if (handle->strFlickerEx.uCycleCnt == handle->strFlickerEx.strParam.uRefreshCycles)
            {
                if (handle->strFlickerEx.bShowMessage)
                    CamOsPrintf("\n====== DetectedCnt:%u =======", handle->strFlickerEx.u2DetectedCnt);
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
                CamOsPrintf("[%lu] ", handle->strFlickerEx.u4FlickerCnt);

            if ((handle->strFlickerEx.uPeriod <= 2) || (handle->strFlickerEx.u4FlickerCnt != 1))
            {
                for (k = 0; k < PartNum; k++)
                {
                    if (handle->strFlickerEx.bShowMessage)
                        CamOsPrintf("%04lu,", avg[k]);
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
    handle->pAE_CalLumY = pAE_CalLumY;
    handle->pAE_GetBV = pAE_GetBV;
    handle->pAE_GetLV = pAE_GetLV;
    handle->pAE_ProcessAE = pAE_ProcessAE;
    handle->pAE_StrategyEX_GetSceneTarget = pAE_StrategyEX_GetSceneTarget;
    handle->pAE_StrategyEX_GetToneY = pAE_StrategyEX_GetToneY;
    handle->pAE_StrategyEX_GetCntPcntx10 = pAE_StrategyEX_GetCntPcntx10;
    handle->pAE_StrategyEX_GetGMBlendRatio = pAE_StrategyEX_GetGMBlendRatio;
    handle->pAE_GetSceneTarget = pAE_GetSceneTarget;
    handle->pAE_GetSceneDynamicRange = pAE_GetSceneDynamicRange;
    handle->pAE_GetToneBalanceTarget = pAE_GetToneBalanceTarget;
    handle->pAE_GetStrategyBTDT = pAE_GetStrategyBTDT;
    handle->pAE_CalHistogram = pAE_CalHistogram;
    handle->pAE_CalSortYByPcent = pAE_CalSortYByPcent;
    handle->pAE_CalPvExpo = pAE_CalPvExpo;
    handle->pAE_CalPvExpoShort = pAE_CalPvExpoShort;
    handle->pAE_CalSmoothExpo = pAE_CalSmoothExpo;
    handle->pAE_CalIntpApex = pAE_CalIntpApex;
    handle->pAE_CalIntpApexShort = pAE_CalIntpApexShort;
    handle->pAE_CalApexTblIdx = pAE_CalApexTblIdx;
    handle->pAE_CalApexTblIdxShort = pAE_CalApexTblIdxShort;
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
    handle->pAE_isConverged = pAE_isConverged;
    handle->pAE_isReachBoundary = pAE_isReachBoundary;
    handle->pAE_isStable = pAE_isStable;
    handle->pAE_CheckLinearity = pAE_CheckLinearity;
    handle->pAE_CheckTimeBuffer = pAE_CheckTimeBuffer;
    handle->pAE_SetNthWin = pAE_SetNthWin;
    handle->pAE_SetEVComp = pAE_SetEVComp;
    handle->pAE_GetEVComp = pAE_GetEVComp;
    handle->pAE_GetExpMode = pAE_GetExpMode;
    handle->pAE_SetExpMode = pAE_SetExpMode;
    handle->pAE_GetManualExpo = pAE_GetManualExpo;
    handle->pAE_SetManualExpo = pAE_SetManualExpo;
    handle->pAE_GetManualExpoShort = pAE_GetManualExpoShort;
    handle->pAE_SetManualExpoShort = pAE_SetManualExpoShort;
    handle->pAE_Pause = pAE_Pause;
    handle->pAE_Resume = pAE_Resume;
    handle->pAE_GetSMState = pAE_GetSMState;
    handle->pAE_SetTarget = pAE_SetTarget;
    handle->pAE_GetTarget = pAE_GetTarget;
    handle->pAE_SetConvergeThd = pAE_SetConvergeThd;
    handle->pAE_GetConvergeThd = pAE_GetConvergeThd;
    handle->pAE_SetConvergeSpeed = pAE_SetConvergeSpeed;
    handle->pAE_GetConvergeSpeed = pAE_GetConvergeSpeed;
    handle->pAE_SetMinMaxShutterUS = pAE_SetMinMaxShutterUS;
    handle->pAE_GetMinMaxShutterUS = pAE_GetMinMaxShutterUS;
    handle->pAE_SetMinMaxAperture = pAE_SetMinMaxAperture;
    handle->pAE_GetMinMaxAperture = pAE_GetMinMaxAperture;
    handle->pAE_SetMaxGains = pAE_SetMaxGains;
    handle->pAE_GetMaxGains = pAE_GetMaxGains;
    handle->pAE_SetMinGains = pAE_SetMinGains;
    handle->pAE_GetMinGains = pAE_GetMinGains;
    handle->pAE_SetPlainExpTbl = pAE_SetPlainExpTbl;
    handle->pAE_GetPlainExpTbl = pAE_GetPlainExpTbl;
    handle->pAE_SetPlainShortExpTbl = pAE_SetPlainShortExpTbl;
    handle->pAE_GetPlainShortExpTbl = pAE_GetPlainShortExpTbl;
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
    handle->pAE_SetRGBIRAE = pAE_SetRGBIRAE;
    handle->pAE_GetRGBIRAE = pAE_GetRGBIRAE;
    handle->pAE_SetAeHdrRatio = pAE_SetAeHdrRatio;
    handle->pAE_GetAeHdrRatio = pAE_GetAeHdrRatio;
    handle->pAE_GetLumY = pAE_GetLumY;
    handle->pAE_GetAvgY = pAE_GetAvgY;
    handle->pAE_GetHist = pAE_GetHist;
    handle->pAE_GetCurLV = pAE_GetCurLV;
    handle->pAE_GetCurBV = pAE_GetCurBV;
    handle->pAE_GetCurExpo = pAE_GetCurExpo;
    handle->pAE_GetCurShortExpo = pAE_GetCurShortExpo;
    handle->pAE_SetStabilizerParam = pAE_SetStabilizerParam;
    handle->pAE_GetStabilizerParam = pAE_GetStabilizerParam;
    handle->pAE_SetLumaWgtParam = pAE_SetLumaWgtParam;
    handle->pAE_GetLumaWgtParam = pAE_GetLumaWgtParam;
    handle->pAE_SetDayNightDetectionParam = pAE_SetDayNightDetectionParam;
    handle->pAE_GetDayNightDetectionParam = pAE_GetDayNightDetectionParam;
}
void AE_InitParameters(cam_ae_handle_t *handle)
{
    MS_U16 i;
    AE_EV_CONVERSION *pStrExpoConv = CamOsMemCalloc(1, sizeof(AE_EV_CONVERSION));
    AE_EV_CONVERSION *pStrExpoConvShort = CamOsMemCalloc(1, sizeof(AE_EV_CONVERSION));

    handle->state = ae_soft_start ? AE_SM_CAL : AE_SM_START;
    handle->eExpMode = AE_MODE_A;
    handle->eOpMode = AE_OP_NORMAL;
    handle->SyncFrameCnt = 0;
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

    handle->strPlainLongExpo.u2HWSensorMinUS = 1;
    handle->strPlainLongExpo.u4HWSensorMaxUS = 1000000000;
    handle->strPlainLongExpo.u2HWSensorMinGain = 1024;
    handle->strPlainLongExpo.u4HWSensorMaxGain = 1024 * 5000;
    handle->strPlainLongExpo.u4HWISPMaxGain = 0x3FFFF;
    handle->strPlainLongExpo.u4ShutterStepGain = 1024;
    handle->strPlainLongExpo.u4ISPGain = 1024;
    handle->strPlainLongExpo.u4SensorGain = 1024;
    handle->strPlainLongExpo.u4PrevSensorGain = 1024;
    handle->strPlainLongExpo.u4SensorUSec = 33333;
    handle->strPlainLongExpo.u4PrevSensorUSec = 33333;
    handle->strPlainLongExpo.u2Fnx10 = 16;
    handle->strPlainLongExpo.u2MinISPGain = 1024;
    handle->strPlainLongExpo.u4MaxISPGain = 0x3FFF;
    handle->strPlainLongExpo.u2MinSensorGain = 1024;
    handle->strPlainLongExpo.u4MaxSensorGain = 1024 * 1024;
    handle->strPlainLongExpo.u2MinShutter = 1;
    handle->strPlainLongExpo.u4MaxShutter = 250000;
    handle->strPlainLongExpo.u2HWMinAperture = 16;
    handle->strPlainLongExpo.u2HWMaxAperture = 16;
    handle->strPlainLongExpo.bLimited = MS_FALSE;

    handle->strPlainShortExpo.u2HWSensorMinUS = 1;
    handle->strPlainShortExpo.u4HWSensorMaxUS = 1000000000;
    handle->strPlainShortExpo.u2HWSensorMinGain = 1024;
    handle->strPlainShortExpo.u4HWSensorMaxGain = 1024 * 5000;
    handle->strPlainShortExpo.u4HWISPMaxGain = 0x3FFFF;
    handle->strPlainShortExpo.u4ShutterStepGain = 1024;
    handle->strPlainShortExpo.u4ISPGain = 1024;
    handle->strPlainShortExpo.u4SensorGain = 1024;
    handle->strPlainShortExpo.u4PrevSensorGain = 1024;
    handle->strPlainShortExpo.u4SensorUSec = 33333;
    handle->strPlainShortExpo.u4PrevSensorUSec = 33333;
    handle->strPlainShortExpo.u2Fnx10 = 16;
    handle->strPlainShortExpo.u2MinISPGain = 1024;
    handle->strPlainShortExpo.u4MaxISPGain = 0x3FFF;
    handle->strPlainShortExpo.u2MinSensorGain = 1024;
    handle->strPlainShortExpo.u4MaxSensorGain = 1024 * 1024;
    handle->strPlainShortExpo.u2MinShutter = 1;
    handle->strPlainShortExpo.u4MaxShutter = 250000;
    handle->strPlainShortExpo.u2HWMinAperture = 16;
    handle->strPlainShortExpo.u2HWMaxAperture = 16;
    handle->strPlainShortExpo.bLimited = MS_FALSE;

    handle->bStable = MS_FALSE;
    handle->bConverged = MS_FALSE;
    handle->bReachBoundary = MS_FALSE;
    handle->uCurYSyncIdx = 0;
    handle->uBVStableCnt = 0;
    handle->u4StableCnt = 0;
    handle->i4CurBV = 0x14000;
    handle->u4CurLVx10 = 100;
    memset(handle->u4CurYx10, 0, sizeof(handle->u4CurYx10));
    for (i = 0; i < 2; i++) handle->u4AvgYx10[i] = 0;
    handle->u4PredYx10 = handle->u4Targetx10;

    handle->strAeHdrLut.u2NumOfPoints = 5;
    handle->strAeHdrLut.i4Y[0] = 0x2800;
    handle->strAeHdrLut.i4Y[1] = 0x2800;
    handle->strAeHdrLut.i4Y[2] = 0x2800;
    handle->strAeHdrLut.i4Y[3] = 0x2800;
    handle->strAeHdrLut.i4Y[4] = 0x2800;
    handle->strAeHdrLut.i4Y[5] = 0;
    handle->strAeHdrLut.i4Y[6] = 0;
    handle->strAeHdrLut.i4Y[7] = 0;
    handle->strAeHdrLut.i4Y[8] = 0;
    handle->strAeHdrLut.i4Y[9] = 0;
    handle->strAeHdrLut.i4Y[10] = 0;
    handle->strAeHdrLut.i4Y[11] = 0;
    handle->strAeHdrLut.i4Y[12] = 0;
    handle->strAeHdrLut.i4Y[13] = 0;
    handle->strAeHdrLut.i4Y[14] = 0;
    handle->strAeHdrLut.i4Y[15] = 0;
    handle->strAeHdrLut.i4X[0] = 0x400;
    handle->strAeHdrLut.i4X[1] = 0x800;
    handle->strAeHdrLut.i4X[2] = 0x1000;
    handle->strAeHdrLut.i4X[3] = 0x2000;
    handle->strAeHdrLut.i4X[4] = 0x4000;
    handle->strAeHdrLut.i4X[5] = 0;
    handle->strAeHdrLut.i4X[6] = 0;
    handle->strAeHdrLut.i4X[7] = 0;
    handle->strAeHdrLut.i4X[8] = 0;
    handle->strAeHdrLut.i4X[9] = 0;
    handle->strAeHdrLut.i4X[10] = 0;
    handle->strAeHdrLut.i4X[11] = 0;
    handle->strAeHdrLut.i4X[12] = 0;
    handle->strAeHdrLut.i4X[13] = 0;
    handle->strAeHdrLut.i4X[14] = 0;
    handle->strAeHdrLut.i4X[15] = 0;
    handle->uRGBHistMaxY = 0;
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

    handle->strStrategyEx.strParam.bEnable = MS_FALSE;
    handle->strStrategyEx.strParam.eMode = AE_STGY_MODE_TARGET;
    handle->strStrategyEx.strParam.ePriority = AE_STGY_PRIORITY_BRIGHTTONE;
    handle->strStrategyEx.strParam.strBTThdY.u2NumOfPoints = 1;
    handle->strStrategyEx.strParam.strBTThdY.i4X[0] = 0;
    handle->strStrategyEx.strParam.strBTThdY.i4Y[0] = 140;
    handle->strStrategyEx.strParam.strBTPercentx10.u2NumOfPoints = 1;
    handle->strStrategyEx.strParam.strBTPercentx10.i4X[0] = 0;
    handle->strStrategyEx.strParam.strBTPercentx10.i4Y[0] = 70;
    handle->strStrategyEx.strParam.strBTTargetx10.u2NumOfPoints = 1;
    handle->strStrategyEx.strParam.strBTTargetx10.i4X[0] = 0;
    handle->strStrategyEx.strParam.strBTTargetx10.i4Y[0] = 1600;
    handle->strStrategyEx.strParam.strLowerBound.u2NumOfPoints = 1;
    handle->strStrategyEx.strParam.strLowerBound.i4X[0] = 0;
    handle->strStrategyEx.strParam.strLowerBound.i4Y[0] = 0;
    handle->strStrategyEx.strParam.strDTThdY.u2NumOfPoints = 1;
    handle->strStrategyEx.strParam.strDTThdY.i4X[0] = 0;
    handle->strStrategyEx.strParam.strDTThdY.i4Y[0] = 5;
    handle->strStrategyEx.strParam.strDTPercentx10.u2NumOfPoints = 1;
    handle->strStrategyEx.strParam.strDTPercentx10.i4X[0] = 0;
    handle->strStrategyEx.strParam.strDTPercentx10.i4Y[0] = 50;
    handle->strStrategyEx.strParam.strDTTargetx10.u2NumOfPoints = 1;
    handle->strStrategyEx.strParam.strDTTargetx10.i4X[0] = 0;
    handle->strStrategyEx.strParam.strDTTargetx10.i4Y[0] = 10;
    handle->strStrategyEx.strParam.strUpperBound.u2NumOfPoints = 1;
    handle->strStrategyEx.strParam.strUpperBound.i4X[0] = 0;
    handle->strStrategyEx.strParam.strUpperBound.i4Y[0] = 0;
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

    handle->strStrategyParam.u4BrightToneStrength = 0;
    handle->strStrategyParam.u4BrightToneSensitivity = 0;
    handle->strStrategyParam.u4DarkToneStrength = 0;
    handle->strStrategyParam.u4DarkToneSensitivity = 0;
    handle->strStrategyParam.u4AutoStrength = 0;
    handle->strStrategyParam.u4AutoSensitivity = 0;

    handle->strStrategyBTDT.strBrightTone.eHistOp = AE_HIST_OP_ACC_PCENT;
    handle->strStrategyBTDT.strBrightTone.eStartPoint = AE_TONE_BRIGHT;
    handle->strStrategyBTDT.strBrightTone.bSkip = MS_FALSE;
    handle->strStrategyBTDT.strBrightTone.u4SkipPcentx10 = 0;
    handle->strStrategyBTDT.u4BTStrength = 0;
    handle->strStrategyBTDT.u4BTSensitivity = 0;
    handle->strStrategyBTDT.strDarkTone.eHistOp = AE_HIST_OP_ACC_PCENT;
    handle->strStrategyBTDT.strDarkTone.eStartPoint = AE_TONE_DARK;
    handle->strStrategyBTDT.strDarkTone.bSkip = MS_FALSE;
    handle->strStrategyBTDT.strDarkTone.u4SkipPcentx10 = 0;
    handle->strStrategyBTDT.u4DTStrength = 0;
    handle->strStrategyBTDT.u4DTSensitivity = 0;

    handle->strSceneDR.strBrightPcentByLUT.u2NumOfPoints = 2;
    handle->strSceneDR.strBrightPcentByLUT.i4Y[0] = 100;
    handle->strSceneDR.strBrightPcentByLUT.i4Y[1] = 120;
    handle->strSceneDR.strBrightPcentByLUT.i4X[0] = 0;
    handle->strSceneDR.strBrightPcentByLUT.i4X[1] = 0x10000;
    handle->strSceneDR.strDarkPcentByLUT.u2NumOfPoints = 3;
    handle->strSceneDR.strDarkPcentByLUT.i4Y[0] = 250;
    handle->strSceneDR.strDarkPcentByLUT.i4Y[1] = 200;
    handle->strSceneDR.strDarkPcentByLUT.i4Y[2] = 150;
    handle->strSceneDR.strDarkPcentByLUT.i4X[0] = -0x14000;
    handle->strSceneDR.strDarkPcentByLUT.i4X[1] = -0x4000;
    handle->strSceneDR.strDarkPcentByLUT.i4X[2] = 0x10000;
    handle->strSceneDR.u4BTSortBlockYWeighting = 384;
    handle->strSceneDR.u4DTSortBlockYWeighting = 512;

    handle->strToneBalance.strBrightTone.eHistOp = AE_HIST_OP_ACC_PCENT;
    handle->strToneBalance.strBrightTone.eStartPoint = AE_TONE_BRIGHT;
    handle->strToneBalance.strBrightTone.bSkip = MS_FALSE;
    handle->strToneBalance.strBrightTone.u4SkipPcentx10 = 0;

    handle->strToneBalance.strMidDarkToneLimit.eHistOp = AE_HIST_OP_ACC_PCENT;
    handle->strToneBalance.strMidDarkToneLimit.eStartPoint = AE_TONE_BRIGHT;
    handle->strToneBalance.strMidDarkToneLimit.bSkip = MS_FALSE;
    handle->strToneBalance.strMidDarkToneLimit.strTotalPcentByLUT.u2NumOfPoints = 3;
    handle->strToneBalance.strMidDarkToneLimit.strTotalPcentByLUT.i4Y[0] = 500;
    handle->strToneBalance.strMidDarkToneLimit.strTotalPcentByLUT.i4Y[1] = 500;
    handle->strToneBalance.strMidDarkToneLimit.strTotalPcentByLUT.i4Y[2] = 500;
    handle->strToneBalance.strMidDarkToneLimit.strTotalPcentByLUT.i4X[0] = -0x8000;
    handle->strToneBalance.strMidDarkToneLimit.strTotalPcentByLUT.i4X[1] = 0x10000;
    handle->strToneBalance.strMidDarkToneLimit.strTotalPcentByLUT.i4X[2] = 0x1C000;
    handle->strToneBalance.strMidDarkToneLimit.strTargetByLUT.u2NumOfPoints = 3;
    handle->strToneBalance.strMidDarkToneLimit.strTargetByLUT.i4Y[0] = 1440;
    handle->strToneBalance.strMidDarkToneLimit.strTargetByLUT.i4Y[1] = 1500;
    handle->strToneBalance.strMidDarkToneLimit.strTargetByLUT.i4Y[2] = 1550;
    handle->strToneBalance.strMidDarkToneLimit.strTargetByLUT.i4X[0] = -0x8000;
    handle->strToneBalance.strMidDarkToneLimit.strTargetByLUT.i4X[1] = 0x10000;
    handle->strToneBalance.strMidDarkToneLimit.strTargetByLUT.i4X[2] = 0x20000;
    handle->strToneBalance.strMidDarkToneLimit.u4SkipPcentx10 = 0;
    handle->strToneBalance.strMidTone.eHistOp = AE_HIST_OP_ACC_PCENT;
    handle->strToneBalance.strMidTone.eStartPoint = AE_TONE_BRIGHT;
    handle->strToneBalance.strMidTone.bSkip = MS_TRUE;
    handle->strToneBalance.strMidTone.u4SkipPcentx10 = 0;
    handle->strToneBalance.strDarkTone.eHistOp = AE_HIST_OP_ACC_PCENT;
    handle->strToneBalance.strDarkTone.eStartPoint = AE_TONE_DARK;
    handle->strToneBalance.strDarkTone.bSkip = MS_FALSE;
    handle->strToneBalance.strDarkTone.u4SkipPcentx10 = 0;

    handle->error_cnt = 0;

    handle->strAEStat.eWinWght = AE_AVERAGE;
    handle->strAEStat.strWins[0].NumX = 16;
    handle->strAEStat.strWins[0].NumY = 16;
    handle->strAEStat.strWins[1].NumX = 1;
    handle->strAEStat.strWins[1].NumY = 1;
    memset(handle->strAEStat.u2Hist, 0, sizeof(handle->strAEStat.u2Hist));
    memset(handle->strAEStat.u2IRHist, 0, sizeof(handle->strAEStat.u2IRHist));
    for (i = 0; i < 3; i++) handle->strAEStat.u4HistTotalPixel[i] = 0;
    handle->strAEStat.u4IRHistTotalPixel = 0;
    memset(handle->strAEStat.u4FlickerDetectACC, 0, sizeof(handle->strAEStat.u4FlickerDetectACC));
    memset(handle->strAEStat.u4FlickerDetectAmp, 0, sizeof(handle->strAEStat.u4FlickerDetectAmp));
    memset(handle->strAEStat.u4FlickerExACCCur, 0, sizeof(handle->strAEStat.u4FlickerExACCCur));
    memset(handle->strAEStat.u4FlickerExACCRef, 0, sizeof(handle->strAEStat.u4FlickerExACCRef));

    handle->eHistType = AE_HIST_RGB;

    handle->bOneShot = ae_soft_start ? MS_TRUE : MS_FALSE;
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

    handle->strRgbirParam.bEnable = MS_FALSE;
    handle->strRgbirParam.bIsValid = MS_FALSE;
    handle->strRgbirParam.uInvalidCount = 0;
    handle->strRgbirParam.u2IRFeedBakckRatio = 10000;
    handle->strRgbirParam.u2IRFeedBakckRatioPre = 10000;
    handle->strRgbirParam.u2IRFeedBakckRatioMinLimit = 2500;
    handle->strRgbirParam.u2IRMaxLimit = 1800;
    handle->strRgbirParam.u2TotalMaxLimit = 2400;
    handle->strRgbirParam.u2IRIdx = 0;
    handle->strRgbirParam.u2IRAvg = 0;
    handle->strRgbirParam.u2HistIRTop = 2550;
    handle->strRgbirParam.u2HistYTop = 2550;
    handle->strRgbirParam.i4K1_Of_IR_Index_x10000 = -208930;

    handle->strStabilizer.strParam.bEnable = MS_FALSE;
    handle->strStabilizer.strParam.u2DiffThd = 2;
    handle->strStabilizer.strParam.u2Percent = 25;
    handle->strStabilizer.strInfo.eMDState = eMD_FORCE_MOTION;
    handle->strStabilizer.strInfo.u2TriggerCnt = 1024;
    handle->strStabilizer.strInfo.u2LocalCntThr = 300;
    for (i = 0; i < 1024; i++) handle->strStabilizer.strInfo.strRefAEStatis[i].uAvgY = 0;

    handle->strDNDetection.strParam.bEnable = MS_FALSE;
    handle->strDNDetection.strParam.s4D2N_BvThd = -30000;
    handle->strDNDetection.strParam.u4N2D_VsbLtScoreThd = 600;

    {
        static const MS_S32 i4LumaX[6] = {0, 640, 1280, 1920, 2240, 2550};
        static const MS_S32 i4LumaY[6] = {256, 256, 256, 256, 128, 64};
        static const MS_S32 i4SatCntX[4] = {0, 25, 205, 256};
        static const MS_S32 i4SatCntY[4] = {0, 0, 256, 256};

        memset(&handle->strLumaWgt, 0, sizeof(handle->strLumaWgt));
        handle->strLumaWgt.bEnable = MS_FALSE;
        handle->strLumaWgt.u2SatCntThd = 2240;
        handle->strLumaWgt.strWeightLuma.u2NumOfPoints = 6;
        memcpy(handle->strLumaWgt.strWeightLuma.i4X, i4LumaX, sizeof(i4LumaX));
        memcpy(handle->strLumaWgt.strWeightLuma.i4Y, i4LumaY, sizeof(i4LumaY));
        handle->strLumaWgt.strWeightSatCnt.u2NumOfPoints = 4;
        memcpy(handle->strLumaWgt.strWeightSatCnt.i4X, i4SatCntX, sizeof(i4SatCntX));
        memcpy(handle->strLumaWgt.strWeightSatCnt.i4Y, i4SatCntY, sizeof(i4SatCntY));
    }

    handle->strFlickerDetect.u4Avg60 = 99999;
    handle->strFlickerDetect.u4Avg50 = 99999;
    handle->strFlickerDetect.u4RefreshCnt = 1;
    handle->strFlickerDetect.u4DelayCnt = 1;
    handle->strDNDetection.strInfo.bDay2Night = MS_FALSE;

    AE_GetParamFromCfg(handle);

    handle->strPlainLongExpo.u2Fnx10 = handle->strPlainLongExpo.u2Fnx10;
    handle->strPlainLongExpo.u4SensorGain = handle->strPlainLongExpo.u2MinSensorGain;
    handle->strPlainLongExpo.u4ISPGain = handle->strPlainLongExpo.u2MinISPGain;
    handle->strPlainLongExpo.u4SensorUSec = handle->strPlainLongExpo.u4MaxShutter;
    handle->strPlainShortExpo.u2Fnx10 = handle->strPlainShortExpo.u2Fnx10;
    handle->strPlainShortExpo.u4SensorGain = handle->strPlainShortExpo.u2MinSensorGain;
    handle->strPlainShortExpo.u4ISPGain = handle->strPlainShortExpo.u2MinISPGain;
    handle->strPlainShortExpo.u4SensorUSec = handle->strPlainShortExpo.u4MaxShutter;

    handle->strUserParam.bIsChanged = MS_FALSE;
    handle->strUserParam.u4EVCompGrad = handle->u4EVCompGrad;
    handle->strUserParam.i4EVComp = handle->i4EVComp;
    handle->strUserParam.u2ConvOutStableThd = handle->u2ConvOutStableThd;
    handle->strUserParam.u2ConvIntoStableThd = handle->u2ConvIntoStableThd;
    memcpy(&handle->strUserParam.strConvRatio, &handle->strConvRatioLut, sizeof(INTP_LUT));

    memcpy(&handle->strUserParam.strStrategyParam, &handle->strStrategyParam, sizeof(AE_STRATEGY_PARAM));
    handle->strUserParam.eFlicker = handle->eFlicker;
    handle->strUserParam.eFlickerMode = handle->eFlickerMode;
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

    handle->strUserParam.strRGBIRAE.bEnable = MS_FALSE;
    handle->strUserParam.strRGBIRAE.u16MaxYWithIR = handle->strRgbirParam.u2TotalMaxLimit;
    handle->strUserParam.strRGBIRAE.u16MinISPGainCompRatio = handle->strRgbirParam.u2IRFeedBakckRatioMinLimit;
    memcpy(&handle->strUserParam.strAeHdr, &handle->strAeHdrLut, sizeof(INTP_LUT));

    handle->strUserParam.strStbParam.bEnable = handle->strStabilizer.strParam.bEnable;
    handle->strUserParam.strStbParam.u2DiffThd = handle->strStabilizer.strParam.u2DiffThd;
    handle->strUserParam.strStbParam.u2Percent = handle->strStabilizer.strParam.u2Percent;

    handle->strUserParam.strDNDetectionParam.bEnable = handle->strDNDetection.strParam.bEnable;
    handle->strUserParam.strDNDetectionParam.s4D2N_BvThd = handle->strDNDetection.strParam.s4D2N_BvThd;
    handle->strUserParam.strDNDetectionParam.u4N2D_VsbLtScoreThd = handle->strDNDetection.strParam.u4N2D_VsbLtScoreThd;
    handle->strUserParam.strLumaWgtParam = handle->strLumaWgt;

    memcpy(&handle->strUserParam.strStrategyExParam, &handle->strStrategyEx, sizeof(AE_STRATEGYEX_PARAM));

    if (pStrExpoConv != NULL)
        CamOsMemRelease(pStrExpoConv);

    if (pStrExpoConvShort != NULL)
        CamOsMemRelease(pStrExpoConvShort);
}

void AE_InitBV(cam_ae_handle_t *handle)
{
    MS_S32 i4SSV = GAIN2SVXBASE(handle->strPlainLongExpo.u4SensorGain);
    MS_S32 i4TV = USEC2TVXBASE(handle->strPlainLongExpo.u4SensorUSec);

    handle->u4CurLVx10 = 0;
    handle->strApexCurExpo.i4AVxBASE = FNX102AVXBASE(handle->strPlainLongExpo.u2Fnx10);
    handle->strApexCurExpo.i4TVxBASE = i4TV;
    handle->strApexCurExpo.i4SSVxBASE = i4SSV;
    handle->strApexCurExpo.i4DSVxBASE = 0;

    handle->strApexCurExpo.i4BVxBASE = handle->strApexCurExpo.i4AVxBASE + handle->strApexCurExpo.i4TVxBASE - handle->strApexCurExpo.i4SSVxBASE - handle->strApexCurExpo.i4DSVxBASE;
}
MS_S32 AE_GetParamFromCfg(cam_ae_handle_t *handle)
{
    AE_EXPO_TBL *strCFGPlainTblTemp = CamOsMemCalloc(1, sizeof(AE_EXPO_TBL));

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
    pAE_SetPlainExpTbl(handle, strCFGPlainTblTemp);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AE_HDR_SHORT_EXPO_TBL_NUM, &strCFGPlainTblTemp->u2NumPoints);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AE_HDR_SHORT_EXPO_TBL, strCFGPlainTblTemp->ExpoTbl);
    pAE_SetPlainShortExpTbl(handle, strCFGPlainTblTemp);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AE_WEIGHTING_TBL, handle->uWghts);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AE_DR_BT_NUM, &handle->strSceneDR.strBrightPcentByLUT.u2NumOfPoints);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AE_DR_BT_PCENT_Y, handle->strSceneDR.strBrightPcentByLUT.i4Y);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AE_DR_BT_PCENT_X, handle->strSceneDR.strBrightPcentByLUT.i4X);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AE_DR_DT_NUM, &handle->strSceneDR.strDarkPcentByLUT.u2NumOfPoints);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AE_DR_DT_PCENT_Y, handle->strSceneDR.strDarkPcentByLUT.i4Y);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AE_DR_DT_PCENT_X, handle->strSceneDR.strDarkPcentByLUT.i4X);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AE_DR_BT_SORTY_WT, &handle->strSceneDR.u4BTSortBlockYWeighting);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AE_DR_DT_SORTY_WT, &handle->strSceneDR.u4DTSortBlockYWeighting);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AE_STRATEGY, &handle->strStrategyParam.eStrategy);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AE_STRATEGY_WEIGHTING, &handle->strStrategyParam.u4Weighting);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AE_STRATEGY_UPPER_NUM, &handle->strStrategyParam.strUpperBound.u2NumOfPoints);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AE_STRATEGY_UPPER_Y, handle->strStrategyParam.strUpperBound.i4Y);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AE_STRATEGY_UPPER_X, handle->strStrategyParam.strUpperBound.i4X);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AE_STRATEGY_LOWER_NUM, &handle->strStrategyParam.strLowerBound.u2NumOfPoints);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AE_STRATEGY_LOWER_Y, handle->strStrategyParam.strLowerBound.i4Y);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AE_STRATEGY_LOWER_X, handle->strStrategyParam.strLowerBound.i4X);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AE_ENABLE_STRETCH, &handle->strToneBalance.bEnable);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AE_STGY_BT_PCENT_NUM, &handle->strStrategyBTDT.strBrightTone.strTotalPcentByLUT.u2NumOfPoints);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AE_STGY_BT_PCENT_Y, handle->strStrategyBTDT.strBrightTone.strTotalPcentByLUT.i4Y);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AE_STGY_BT_PCENT_X, handle->strStrategyBTDT.strBrightTone.strTotalPcentByLUT.i4X);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AE_STGY_BT_TARGET_NUM, &handle->strStrategyBTDT.strBrightTone.strTargetByLUT.u2NumOfPoints);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AE_STGY_BT_TARGET_Y, handle->strStrategyBTDT.strBrightTone.strTargetByLUT.i4Y);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AE_STGY_BT_TARGET_X, handle->strStrategyBTDT.strBrightTone.strTargetByLUT.i4X);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AE_MAIN_BT_PCENT_NUM, &handle->strToneBalance.strBrightTone.strTotalPcentByLUT.u2NumOfPoints);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AE_MAIN_BT_PCENT_Y, handle->strToneBalance.strBrightTone.strTotalPcentByLUT.i4Y);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AE_MAIN_BT_PCENT_X, handle->strToneBalance.strBrightTone.strTotalPcentByLUT.i4X);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AE_MAIN_BT_TARGET_NUM, &handle->strToneBalance.strBrightTone.strTargetByLUT.u2NumOfPoints);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AE_MAIN_BT_TARGET_Y, handle->strToneBalance.strBrightTone.strTargetByLUT.i4Y);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AE_MAIN_BT_TARGET_X, handle->strToneBalance.strBrightTone.strTargetByLUT.i4X);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AE_MAIN_BT_TARGETBYBV_NUM, &handle->strToneBalance.strBTTargetByBV.u2NumOfPoints);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AE_MAIN_BT_TARGETBYBV_Y, handle->strToneBalance.strBTTargetByBV.i4Y);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AE_MAIN_BT_TARGETBYBV_X, handle->strToneBalance.strBTTargetByBV.i4X);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AE_MAIN_BT_BLKYWGHT_NUM, &handle->strToneBalance.strBTBYWghtLUT.u2NumOfPoints);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AE_MAIN_BT_BLKYWGHT_Y, handle->strToneBalance.strBTBYWghtLUT.i4Y);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AE_MAIN_BT_BLKYWGHT_X, handle->strToneBalance.strBTBYWghtLUT.i4X);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AE_MAIN_BT_SORTY_WT, &handle->strToneBalance.u4BTBlockYWeighting);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AE_MAIN_MT_PCENT_NUM, &handle->strToneBalance.strMidTone.strTotalPcentByLUT.u2NumOfPoints);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AE_MAIN_MT_PCENT_Y, handle->strToneBalance.strMidTone.strTotalPcentByLUT.i4Y);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AE_MAIN_MT_PCENT_X, handle->strToneBalance.strMidTone.strTotalPcentByLUT.i4X);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AE_MAIN_MT_TARGET_NUM, &handle->strToneBalance.strMidTone.strTargetByLUT.u2NumOfPoints);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AE_MAIN_MT_TARGET_Y, handle->strToneBalance.strMidTone.strTargetByLUT.i4Y);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AE_MAIN_MT_TARGET_X, handle->strToneBalance.strMidTone.strTargetByLUT.i4X);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AE_STGY_DT_PCENT_NUM, &handle->strStrategyBTDT.strDarkTone.strTotalPcentByLUT.u2NumOfPoints);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AE_STGY_DT_PCENT_Y, handle->strStrategyBTDT.strDarkTone.strTotalPcentByLUT.i4Y);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AE_STGY_DT_PCENT_X, handle->strStrategyBTDT.strDarkTone.strTotalPcentByLUT.i4X);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AE_STGY_DT_TARGET_NUM, &handle->strStrategyBTDT.strDarkTone.strTargetByLUT.u2NumOfPoints);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AE_STGY_DT_TARGET_Y, handle->strStrategyBTDT.strDarkTone.strTargetByLUT.i4Y);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AE_STGY_DT_TARGET_X, handle->strStrategyBTDT.strDarkTone.strTargetByLUT.i4X);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AE_MAIN_DT_PCENT_NUM, &handle->strToneBalance.strDarkTone.strTotalPcentByLUT.u2NumOfPoints);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AE_MAIN_DT_PCENT_Y, handle->strToneBalance.strDarkTone.strTotalPcentByLUT.i4Y);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AE_MAIN_DT_PCENT_X, handle->strToneBalance.strDarkTone.strTotalPcentByLUT.i4X);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AE_MAIN_DT_TARGET_NUM, &handle->strToneBalance.strDarkTone.strTargetByLUT.u2NumOfPoints);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AE_MAIN_DT_TARGET_Y, handle->strToneBalance.strDarkTone.strTargetByLUT.i4Y);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AE_MAIN_DT_TARGET_X, handle->strToneBalance.strDarkTone.strTargetByLUT.i4X);
    cfg_getcfgbyenum(handle->isp_dbg_buf_handle, DBG_AE_MAIN_DT_SORTY_WT, &handle->strToneBalance.u4DTBlockYWeighting);

    if (strCFGPlainTblTemp != NULL)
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

    double fFNum = ((FNum > 1) ? FNum : 1) / 10.0;
    double fUsec = ((Usec > 1) ? Usec : 1) / 1000000.0;
    double fISO = ((ISO > 1) ? ISO : 1) / 3.125;
    double fLV = LV;

    MS_S32 i4AVxBASE = (MS_S32)(log2(fFNum) * 16384 * 2 + 0.5);
    MS_S32 i4TVxBASE = (MS_S32)(-log2(fUsec) * 16384 + 0.5);
    MS_S32 i4SVxBASE = (MS_S32)(log2(fISO) * 16384);
    MS_S32 i4BVxBASE = (MS_S32)((fLV * 16384 + 5) / 10 - 0x14000);

    pConv->strApexExpo.i4AVxBASE = i4AVxBASE;
    pConv->strApexExpo.i4TVxBASE = i4TVxBASE;
    pConv->strApexExpo.i4SSVxBASE = i4SVxBASE;
    pConv->strApexExpo.i4DSVxBASE = 0;
    pConv->strApexExpo.i4BVxBASE = i4BVxBASE;

    return 0;
}

MS_S32 AE_Apex2Plain(AE_EV_CONV *pConv)
{
    double fAVxBASE = (double)pConv->strApexExpo.i4AVxBASE / 32768;
    double fTVxBASE = pConv->strApexExpo.i4TVxBASE;
    double fSVxBASE = pConv->strApexExpo.i4SSVxBASE;
    double fBVxBASE = pConv->strApexExpo.i4BVxBASE;

    pConv->strPlainExpo.u2FNumx10 = pow(2, fAVxBASE) * 10 + 0.5;
    pConv->strPlainExpo.u4ExpoUSec = pow(2, -fTVxBASE / 16384) * 1000000 + 0.5;
    pConv->strPlainExpo.u4StdISO = pow(2, fSVxBASE / 16384) * 3.125;
    pConv->strPlainExpo.u4LVx10 = (fBVxBASE + 0x14000) * 10 / 16384 + 0.5;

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
        pApexTbl->Points[i].i4AVxBASE = FNX102AVXBASE(pPlainTbl->ExpoTbl[i].u2FNumx10);
        pApexTbl->Points[i].i4TVxBASE = USEC2TVXBASE(pPlainTbl->ExpoTbl[i].u4USec);
        pApexTbl->Points[i].i4SSVxBASE = GAIN2SVXBASE(pPlainTbl->ExpoTbl[i].u4SensorGain);
        pApexTbl->Points[i].i4DSVxBASE = (MS_S32)GAIN2SVXBASE(pPlainTbl->ExpoTbl[i].u4TotalGain) - pApexTbl->Points[i].i4SSVxBASE;
        pApexTbl->Points[i].i4BVxBASE = pApexTbl->Points[i].i4AVxBASE + pApexTbl->Points[i].i4TVxBASE - pApexTbl->Points[i].i4SSVxBASE - pApexTbl->Points[i].i4DSVxBASE;
    }

    pApexTbl->MinBV = pApexTbl->Points[pApexTbl->u2NumPoints - 1];
    pApexTbl->MaxBV = pApexTbl->Points[0];

    return 0;
}

inline MS_S32 AE_MotionDetection(cam_ae_handle_t *handle)
{
    if (handle->strStabilizer.strParam.bEnable == MS_TRUE)
    {
        MS_U16 i, diff;

        handle->strStabilizer.strInfo.u2TriggerCnt = 0;

        for (i = 0; i < 1024; i++)
        {
            diff = abs(handle->AeInputParameter->avgs[i].y - handle->strStabilizer.strInfo.strRefAEStatis[i].uAvgY);
            if (diff > handle->strStabilizer.strParam.u2DiffThd)
                handle->strStabilizer.strInfo.u2TriggerCnt++;
        }

        if (handle->strStabilizer.strInfo.u2TriggerCnt > (handle->strStabilizer.strParam.u2Percent * 1024 / 100))
        {
            handle->strStabilizer.strInfo.eMDState = eMD_GLOBAL_MOTION;
        }
        else if ((handle->u4StableCnt % handle->strStabilizer.strInfo.u2LocalCntThr) == 0)
        {
            MS_U16 u4Upper = ((handle->u4EVTargetx10 + handle->u2ConvOutStableThd) > 2550) ? 2550 : (handle->u4EVTargetx10 + handle->u2ConvOutStableThd);
            MS_U16 u4Lower = (handle->u4EVTargetx10 < (handle->u2ConvOutStableThd + 10)) ? 10 : (handle->u4EVTargetx10 - handle->u2ConvOutStableThd);

            if ((handle->u4CurYx10[0][handle->uCurYSyncIdx] > u4Upper) || (handle->u4CurYx10[0][handle->uCurYSyncIdx] < u4Lower))
                handle->strStabilizer.strInfo.eMDState = eMD_FORCE_MOTION;
            else
                handle->strStabilizer.strInfo.eMDState = eMD_LOCAL_MOTION;
        }
        else
        {
            handle->strStabilizer.strInfo.eMDState = eMD_LOCAL_MOTION;
        }
    }

    return 0;
}

inline MS_S32 AE_ProcessAPI(cam_ae_handle_t *handle)
{
    if (handle->strUserParam.bIsChanged == MS_TRUE)
    {
        handle->u4EVCompGrad = handle->strUserParam.u4EVCompGrad;
        handle->i4EVComp = handle->strUserParam.i4EVComp;
        handle->eExpMode = handle->strUserParam.eExpMode;
        memcpy(&handle->strConvRatioLut, &handle->strUserParam.strConvRatio, sizeof(INTP_LUT));
        handle->u2ConvIntoStableThd = handle->strUserParam.u2ConvIntoStableThd;
        handle->u2ConvOutStableThd = handle->strUserParam.u2ConvOutStableThd;

        handle->strFlickerEx.strParam = handle->strUserParam.strFlickerEx;
        handle->strFlickerEx.strParam.uAmpSensitivity = 100 - handle->strUserParam.strFlickerEx.uAmpSensitivity;
        if (handle->strUserParam.strFlickerEx.bEnable == MS_TRUE)
        {
            handle->eFlicker = (handle->strFlickerEx.strParam.eFlickerType == AE_FLICKER_DETECT_50HZ) ? BANDING_50HZ : BANDING_60HZ;
            handle->eFlickerMode = AE_FLICKER_MANUAL;
            handle->strFlickerEx.bWaitingEffective = MS_FALSE;
            handle->strFlickerEx.uPreFps = 0;
        }
        else
        {
            handle->eFlicker = handle->strUserParam.eFlicker;
            handle->eFlickerMode = handle->strUserParam.eFlickerMode;
        }

        handle->strManualLongExp = handle->strUserParam.strApexLongExpo;
        handle->strManualShortExp = handle->strUserParam.strApexShortExpo;
        memcpy(&handle->strStrategyParam, &handle->strUserParam.strStrategyParam, sizeof(AE_STRATEGY_PARAM));

        handle->strToneBalance.u4Strength = handle->strStrategyParam.u4AutoStrength;
        handle->strToneBalance.u4Sensitivity = handle->strStrategyParam.u4AutoSensitivity;
        handle->strStrategyBTDT.u4BTStrength = handle->strStrategyParam.u4BrightToneStrength;
        handle->strStrategyBTDT.u4BTSensitivity = handle->strStrategyParam.u4BrightToneSensitivity;
        handle->strStrategyBTDT.u4DTStrength = handle->strStrategyParam.u4DarkToneStrength;
        handle->strStrategyBTDT.u4DTSensitivity = handle->strStrategyParam.u4DarkToneSensitivity;

        memcpy(&handle->strStrategyEx, &handle->strUserParam.strStrategyExParam, sizeof(AE_STRATEGYEX_PARAM));

        handle->strAEStat.eWinWght = handle->strUserParam.eWinWght;
        memcpy(handle->uWghts[AE_AVERAGE], handle->strUserParam.uWghts[AE_AVERAGE], sizeof(handle->uWghts[AE_AVERAGE]));
        memcpy(handle->uWghts[AE_CENTER_WGHT], handle->strUserParam.uWghts[AE_CENTER_WGHT], sizeof(handle->uWghts[AE_CENTER_WGHT]));
        memcpy(handle->uWghts[AE_SPOT], handle->strUserParam.uWghts[AE_SPOT], sizeof(handle->uWghts[AE_SPOT]));

        handle->strRgbirParam.bEnable = handle->strUserParam.strRGBIRAE.bEnable;
        handle->strRgbirParam.bIsValid = handle->strRgbirParam.bEnable;
        if (handle->strRgbirParam.bEnable)
        {
            handle->strRgbirParam.uInvalidCount = 0;
        }
        handle->strRgbirParam.u2TotalMaxLimit = handle->strUserParam.strRGBIRAE.u16MaxYWithIR;
        handle->strRgbirParam.u2IRFeedBakckRatioMinLimit = handle->strUserParam.strRGBIRAE.u16MinISPGainCompRatio;

        handle->strStabilizer.strParam.bEnable = handle->strUserParam.strStbParam.bEnable;
        handle->strStabilizer.strParam.u2DiffThd = handle->strUserParam.strStbParam.u2DiffThd;
        handle->strStabilizer.strParam.u2Percent = handle->strUserParam.strStbParam.u2Percent;
        if (handle->strStabilizer.strParam.bEnable == MS_TRUE)
        {
            handle->strStabilizer.strInfo.eMDState = eMD_FORCE_MOTION;
            handle->strStabilizer.strInfo.u2TriggerCnt = 0;
        }

        handle->strDNDetection.strParam.bEnable = handle->strUserParam.strDNDetectionParam.bEnable;
        handle->strDNDetection.strParam.s4D2N_BvThd = handle->strUserParam.strDNDetectionParam.s4D2N_BvThd;
        handle->strDNDetection.strParam.u4N2D_VsbLtScoreThd = handle->strUserParam.strDNDetectionParam.u4N2D_VsbLtScoreThd;
        handle->strLumaWgt = handle->strUserParam.strLumaWgtParam;

        handle->strUserParam.bIsChanged = MS_FALSE;
        handle->bForceReCal = MS_TRUE;
    }

    return 0;
}

MS_U32 AE_FindHistInfo(cam_ae_handle_t *handle)
{
    MS_U16 *pHist = handle->strAEStat.u2Hist[1];
    MS_U32 u4TotalCnt = 0;
    MS_U8 uMaxY = 0;
    MS_CAM_BOOL bMaxY = MS_FALSE;
    MS_S16 BinIndex;

    for (BinIndex = 127; BinIndex >= 0; BinIndex--)
    {
        u4TotalCnt += pHist[BinIndex];

        if ((bMaxY == MS_FALSE) && (pHist[BinIndex] != 0))
        {
            uMaxY = (BinIndex << 1) + 1;
            bMaxY = MS_TRUE;
        }
    }

    handle->strAEStat.u4HistTotalPixel[1] = u4TotalCnt;
    handle->uRGBHistMaxY = uMaxY;

    return 0;
}

MS_U32 AE_FindIRHistInfo(cam_ae_handle_t *handle)
{
    MS_U16 *pHist = handle->strAEStat.u2IRHist;
    MS_U32 u4TotalCnt = 0;
    MS_U8 uMaxY = 0;
    MS_CAM_BOOL bMaxY = MS_FALSE;
    MS_S16 BinIndex;

    for (BinIndex = 255; BinIndex >= 0; BinIndex--)
    {
        u4TotalCnt += pHist[BinIndex];

        if ((bMaxY == MS_FALSE) && (pHist[BinIndex] != 0))
        {
            uMaxY = BinIndex;
            bMaxY = MS_TRUE;
        }
    }

    handle->strAEStat.u4IRHistTotalPixel = u4TotalCnt;
    handle->uIRHistMaxY = uMaxY;

    return 0;
}

MS_S32 AeInitParamConversion(AeHandle Handle, AeInitParam_t *init_param)
{
    cam_ae_handle_t *ae_handle = (cam_ae_handle_t *)Handle;

    ae_handle->strPlainLongExpo.u2HWSensorMinUS = init_param->shutter_min;
    ae_handle->strPlainLongExpo.u4HWSensorMaxUS = init_param->shutter_max;
    ae_handle->strPlainLongExpo.u2HWSensorMinGain = init_param->sensor_gain_min;
    ae_handle->strPlainLongExpo.u4HWSensorMaxGain = init_param->sensor_gain_max;
    ae_handle->strPlainLongExpo.u4HWISPMaxGain = init_param->isp_gain_max;
    ae_handle->strPlainLongExpo.u4HWSensorShutterStepNS = init_param->shutter_step;

    ae_handle->strPlainShortExpo.u2HWSensorMinUS = init_param->shutterHDRShort_min;
    ae_handle->strPlainShortExpo.u4HWSensorMaxUS = init_param->shutterHDRShort_max;
    ae_handle->strPlainShortExpo.u2HWSensorMinGain = init_param->sensor_gainHDRShort_min;
    ae_handle->strPlainShortExpo.u4HWSensorMaxGain = init_param->sensor_gainHDRShort_max;
    ae_handle->strPlainShortExpo.u4HWISPMaxGain = init_param->isp_gain_max;
    ae_handle->strPlainShortExpo.u4HWSensorShutterStepNS = init_param->shutterHDRShort_step;

    return 0;
}
