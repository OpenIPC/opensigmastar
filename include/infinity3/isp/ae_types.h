#ifndef _AE_TYPES_H_
#define _AE_TYPES_H_

#include "ae_utility.h"
#include "MsTypes.h"

typedef enum
{
    AE_TONE_BRIGHT = 0,
    AE_TONE_DARK = 1,
} AE_TONE;

typedef enum
{
    AE_HIST_OP_ACC_PCENT = 0,
    AE_HIST_OP_ACC_THD = 1,
} AE_HIST_OP;

typedef struct
{
    u32 u4AvgY;
    u32 u4AvgYx4;
    u32 u4MaxPcentY;
    u32 u4MaxPcentx10;
    u32 u4AccPcentx10;
    AE_HIST_OP eHistOp;
    AE_TONE eStartPoint;
    bool bSkip;
    u32 u4TotalPcentx10;
    u32 u4SkipPcentx10;
    u32 u4TotalThd;
    u32 u4SkipThd;
    u32 u4FinalBin;
    u32 u4OutputBins;
    u32 u4InputBins;
    u32 u4TotalPixelCnt;
    u32 *pHist;
} AE_HIST_SPEC;

typedef struct
{
    AE_HIST_OP eHistOp;
    AE_TONE eStartPoint;
    bool bSkip;
    INTP_LUT strTotalPcentByLUT;
    u32 u4SkipPcentx10;
    INTP_LUT strTargetByLUT;
    u32 u4StsPcent;
    u32 u4StsTarget;
    u32 u4CurY;
} AE_HIST_METERING;

typedef struct
{
    INTP_LUT strBrightPcentByLUT;
    u32 u4BTSortBlockYWeighting;
    u32 u4StsBrightPcent;
    u32 u4StsBTY;
    u32 u4StsBTBlockY;
    INTP_LUT strDarkPcentByLUT;
    u32 u4DTSortBlockYWeighting;
    u32 u4StsDarkPcent;
    u32 u4StsDTBlockY;
    u32 u4StsDTY;
    u32 u4DR;
} AE_SCENE_DR;

typedef struct
{
    bool bEnable;
    AE_HIST_METERING strBrightTone;
    INTP_LUT strBTTargetByBV;
    INTP_LUT strBTBYWghtLUT;
    u32 u4BTBlockYWeighting;
    u32 u4Strength;
    u32 u4Sensitivity;
    u32 u4StsBTBlockY;
    u32 u4StsBTWghtY;
    u32 u4StsBTBVProb;
    u32 u4StsBTDRTarget;
    u32 u4StsBTTarget;
    u32 u4StsAPIBTTarget;
    AE_HIST_METERING strMidDarkToneLimit;
    u32 u4StsMTDTTargetUpper;
    AE_HIST_METERING strMidTone;
    u32 u4StsMTTarget;
    AE_HIST_METERING strDarkTone;
    u32 u4StsNotSmoothedDTTarget;
    u32 u4DTBlockYWeighting;
    u32 u4StsDTBlockY;
    u32 u4StsDTDarkWghtY;
    u32 u4StsDTTarget;
    u32 u4StsIRTop;
    u32 u4StsRGBRawTop;
    u32 u4StsFinalTarget;
} AE_TONEBALANCE_TARGET;

typedef struct
{
    u32 u4FgY;
    u32 u4BgY;
    u32 u4FgBgRatio;
} AE_BACKLIGHT_STS;

typedef struct
{
    u32 u4FgY;
    u32 u4BgY;
    u32 u4FgBgRatio;
} AE_CENTEROVEREXP_STS;

typedef struct
{
    u32 u4FgWinRatio;
    bool bBackLightEnable;
    AE_BACKLIGHT_STS strBL[4];
    u32 u4BLHistPcent;
    u32 u4BLHistWeighting;
    INTP_LUT strBackLightProbLUT;
    INTP_LUT strBackLightBVProbLUT;
    u32 u4StsBackLightEVDProb;
    u32 u4StsBackLightBVProb;
    u32 u4StsBackLightFinalProb;
    u32 u4BackLightTarget;
    u32 u4StsMaxBLIdx;
    u32 u4StsMaxBLRatio;
    u32 u4StsBLHistY;
    u32 u4StsBLBlockY;
    u32 u4StsBLTarget;
    bool bCenterOverExpoEnable;
    AE_CENTEROVEREXP_STS strCOE;
    u32 u4COEHistPcent;
    u32 u4COEHistWeighting;
    INTP_LUT strCOEProbLUT;
    u32 u4StsCOEProb;
    u32 u4COETarget;
    u32 u4StsCOEHistY;
    u32 u4StsCOEBlockY;
    u32 u4StsCOETarget;
} AE_FGBGBALANCE_TARGET;

typedef struct
{
    u32 u4Mean;
    u32 u4Std;
    u32 u4PeakY;
    u32 u4PcentUnderPeck;
    u32 u4AvgYUnderPeakx10;
} AE_HIST_WDR_DT_STS;

typedef enum
{
    eWDR_BLND_BRIGHTAREA = 0,
    eWDR_BLND_FIXRATIO = 1,
} WDR_BLENDING_OPT;

typedef struct
{
    bool bEnable;
    INTP_LUT strWDRRefBlkYPcentLUT;
    u32 u4StsRefBlkYPcent;
    INTP_LUT strWDRRefBlkYWghtLUT;
    u32 u4StsRefBlkYWght;
    INTP_LUT strWDRBTSkipPcent;
    u32 u4StsWDRBTSkipP;
    AE_HIST_METERING strWDRBrightTone;
    u32 u4StsWDRBTBlkY;
    u32 u4StsWDRBTUpper;
    u32 u4StsRefBlkYValue;
    u32 u4StsWghtYValue;
    INTP_LUT strWDRTarget;
    INTP_LUT strWDRBTUpper;
    INTP_LUT strWDRBTLower;
    u32 u4StsDefTarget;
    u32 u4StsBTMax;
    u32 u4StsBTMin;
    u32 u4StsWDRBTTarget;
    u32 u4StsBlkTargetUpper;
    bool bDTHit;
    INTP_LUT strWDRDTTarget;
    INTP_LUT strWDRDTUpper;
    INTP_LUT strWDRDTLower;
    INTP_LUT strWDRMTPcent;
    INTP_LUT strWDRMTTarget;
    u32 u4MTStsTarget;
    u32 u4StsWDRDarkHalfAvgYx4;
    u32 u4StsWDRDarkHalfAvgYx4Smooth;
    u32 u4StsWDRDominateCenterQuarterEV;
    u32 u4StsWDRDarkHalfPcentD2;
    u32 u4StsWDRDarkHalfPcentD2AvgY;
    u32 u4StsWDRDarkHalfPcentD2AvgYx4Smooth;
    u32 u4StsWDRDarkHalfPcentD2AvgYTarget;
    u32 u4StsWDRDarkBlockY;
    AE_HIST_WDR_DT_STS strStsWDRDtHist;
    u32 u4StsDTMax;
    u32 u4StsDTMin;
    u32 u4DTStsTarget;
    WDR_BLENDING_OPT eBlendOpt;
    u32 u4MaxDTRatio;
    u32 u4StsBoundedDTTarget;
    INTP_LUT strWDRTargetByFixRatio;
    INTP_LUT strWDRTargetByFlatRatio;
    u32 u4StsFixRatio;
    u32 u4StsFlatRatio;
    u32 u4StsWDRBTFinalTarget;
    u32 u4StsWDRDTFinalTarget;
} AE_WDR_SPEC;

#endif
