#ifndef _MI_ISP_TYPE_H_
#define _MI_ISP_TYPE_H_

#include "mi_common.h"

typedef int (*MI_APERTURE_CB)(int, void *);
typedef enum {
	Bypass_OFF = 0,
	Bypass_ON = 1,
} BypassMode_e;

typedef enum {
	OP_TYPE_AUTO = 0,
	OP_TYPE_MANUAL = 1,
	OP_TYPE_MODMAX = 2,
} OPTYPE_e;

typedef enum {
	ISP_STATE_NORMAL = 0,
	ISP_STATE_PAUSE = 1,
} IspSmState_e;

typedef enum {
	ExposureControlOff = 0,
	ExposureControlAuto = 1,
	ExposureControlNight = 2,
	ExposureControlBackLight = 3,
	ExposureControlSpotLight = 4,
	ExposureControlSports = 5,
	ExposureControlSnow = 6,
	ExposureControlBeach = 7,
	ExposureControlLargeAperture = 8,
	ExposureControlSmallApperture = 9,
	ExposureControlKhronosExtensions = 0x6f000000,
	ExposureControlVendorStartUnused = 0x7f000000,
	ExposureControlMax = 0x7fffffff,
} ExposureControlType_e;

typedef enum {
	MirrorNone = 0,
	MirrorVertical = 1,
	MirrorHorizontal = 2,
	MirrorBoth = 3,
	MirrorKhronosExtensions = 0x6f000000,
	MirrorVendorStartUnused = 0x7f000000,
	MirrorMax = 0x7fffffff,
} MirrorType_e;

typedef enum {
	WhiteBalControlOff = 0,
	WhiteBalControlAuto = 1,
	WhiteBalControlSunLight = 2,
	WhiteBalControlCloudy = 3,
	WhiteBalControlShade = 4,
	WhiteBalControlTungsten = 5,
	WhiteBalControlFluorescent = 6,
	WhiteBalControlIncandescent = 7,
	WhiteBalControlFlash = 8,
	WhiteBalControlHorizon = 9,
	WhiteBalControlKhronosExtensions = 0x6f000000,
	WhiteBalControlVendorStartUnused = 0x7f000000,
	WhiteBalControlMax = 0x7fffffff,
} WhiteBalControlType_e;

typedef union {
	struct {
		U8 nVersionMajor;
		U8 nVersionMinor;
		U8 nRevision;
		U8 nStep;
	} s;
	U32 nVersion;
} VersionType_t;

typedef struct {
	U32 nSize;
	VersionType_t nVersion;
	U32 nCommand;
	void *pvCmdBuffer;
	U32 *pu32Length;
	S32 nCmdError;
} CameraTuningCmd_t;

typedef struct {
	U32 nCommand;
	void *pCmdBuffer;
	U32 *pCmdLength;
	S32 nCmdError;
} CameraTuningCmdType_t;

typedef enum {
	AWB_ALG_DEFAULT = 0,
	AWB_ALG_ADVANCE = 1,
} AwbAlgoType_e;

typedef struct {
	BOOL bEnable;
	OPTYPE_e eOpType;
	U16 u2HighRgLimit;
	U16 u2HighBgLimit;
	U16 u2LowRgLimit;
	U16 u2LowBgLimit;
} AwbCtLimit_t;

typedef struct {
	U16 pWeight[10];
} AwbCtWeight_t;

typedef struct {
	U16 pRatio[10];
} AwbCtRatio_t;

typedef struct {
	U16 u2Speed;
	U8 uTolerance;
	U16 u2RefColorTemp;
	U16 u2RefRgain;
	U16 u2RefBgain;
	U16 u2ZoneSel;
	AwbAlgoType_e eAlgType;
	U8 uRGStrength;
	U8 uBGStrength;
	U16 u2HighColorTemp;
	U16 u2LowColorTemp;
	AwbCtLimit_t sCTLimit;
	AwbCtWeight_t u2LvWeight[18];
	AwbCtRatio_t u2PreferRRatio[18];
	AwbCtRatio_t u2PreferBRatio[18];
	BOOL bWpWeightEnable;
	U16 u2WpWeight[10];
} AwbAttr_t;

typedef struct {
	U16 u2Rgain;
	U16 u2Grgain;
	U16 u2Gbgain;
	U16 u2Bgain;
} MwbAttr_t;

typedef struct {
	IspSmState_e eState;
	OPTYPE_e eMode;
	MwbAttr_t Manual;
	AwbAttr_t Auto;
} WBAttr_t;

typedef struct {
	U16 u2WhiteRgain;
	U16 u2WhiteBgain;
	U8 uAreaSize;
	BOOL bExclude;
} AwbExtraLightsource_t;

typedef struct {
	U8 uAreaScale;
	BOOL bExtraLightEn;
	AwbExtraLightsource_t sLightInfo[4];
} WBAttrEX_t;

typedef struct {
	U16 u2Rgain;
	U16 u2Grgain;
	U16 u2Gbgain;
	U16 u2Bgain;
	U16 u2ColorTemp;
} AwbInfo_t;

typedef enum {
	AE_MODE_A = 0,
	AE_MODE_AV = 1,
	AE_MODE_SV = 2,
	AE_MODE_TV = 3,
	AE_MODE_M = 4,
} AeModeType_e;

typedef enum {
	FLICKER_TYPE_DISABLE = 0,
	FLICKER_TYPE_60HZ = 1,
	FLICKER_TYPE_50HZ = 2,
} FlickerType_e;

typedef struct {
	FlickerType_e eFlickertype;
} Flicker_t;

typedef struct {
	U32 u4FNx10;
	U32 u4SensorGain;
	U32 u4ISPGain;
	U32 u4US;
} ExpGaintype_t;

typedef struct {
	AeModeType_e ePriorityType;
	ExpGaintype_t sExpGain;
} MeAttr_t;

typedef struct {
	U32 u4MinShutterUS;
	U32 u4MaxShutterUS;
} MinMaxShutterType_t;

typedef struct {
	U32 u4MaxSensorGain;
	U32 u4MaxISPGain;
} MaxGaintype;

typedef struct {
	U32 u4MinSensorGain;
	U32 u4MinISPGain;
} MinGaintype;

typedef struct {
	U32 nSpeedX[4];
	U32 nSpeedY[4];
} ConvSpeedType_t;

typedef struct {
	U32 nInThd;
	U32 nOutThd;
} ConvThdType_t;

typedef struct {
	U16 u2NumOfPoints;
	S32 i4Y[8];
	S32 i4X[8];
} IntpLut_t;

typedef struct {
	IntpLut_t strTarget;
	U32 nGrad;
	S32 nComp;
} AeTargetType_t;

typedef enum {
	AE_AVERAGE = 0,
	AE_CENTER_WGHT = 1,
	AE_SPOT = 2,
	AE_WGT_END = 3,
} AeWinWgtType_e;

typedef struct {
	AeWinWgtType_e eID;
	U32 nWghtTbl[1024];
} AeWinWgt_t;

typedef struct {
	U32 u4FNumx10;
	U32 u4USec;
	U32 u4TotalGain;
	U32 u4SensorGain;
} AeExpoPoint_t;

typedef struct {
	U32 u4NumPoints;
	AeExpoPoint_t ExpoTbl[16];
} AeExpoTblType_t;

typedef enum {
	AE_STGY_BRIGHTTONE = 0,
	AE_STGY_DARKTONE = 1,
	AE_STGY_AUTO = 2,
} AeStrategy_e;

typedef struct {
	AeStrategy_e eAEStrategyMode;
	U32 u4Weighting;
	IntpLut_t u4UpperOffset;
	IntpLut_t u4LowerOffset;
} AeStrategy_t;

typedef struct {
	U32 u4MinFNx10;
	U32 u4MaxFNx10;
} MinMaxAperture_t;

typedef struct {
	MinMaxShutterType_t sMinMaxShutter;
	MaxGaintype sMaxGain;
	MinGaintype sMinGain;
	MinMaxAperture_t sMinMaxAperture;
	U32 u4SlowShutterLVx10Thd;
	ConvSpeedType_t sConvSpeed;
	ConvThdType_t sConvThd;
	AeTargetType_t sAeTarget;
	AeStrategy_t sAEStragety;
	FlickerType_e eFlicker;
	AeWinWgt_t sWinWeight;
	AeExpoTblType_t sExpTable;
} AeAttr_t;

/*
 * MI_ISP_SetExposureAttr takes this by value. For aligned(8) alone GCC 4.8,
 * SigmaStar's compiler, starts it at r2 and newer ones at r1; the empty
 * member makes all of them start at r2.
 */
typedef struct {
	long long align[0];
	IspSmState_e eState;
	OPTYPE_e eMode;
	MeAttr_t sManual;
	AeAttr_t sAuto;
} __attribute__((aligned(8))) ExpoAttr_t;

typedef struct {
	U16 u2IRMaxLimit;
	U16 u2RGBIRMaxLimit;
	U16 u2FeedBackRatioMinLimit;
	S32 i4K1OfIRIndex_x10000;
} RGBIRExpoAttr_t;

typedef enum {
	AE_16x24 = 0,
	AE_32x24 = 1,
	AE_64x48 = 2,
	AE_64x45 = 3,
	AE_128x80 = 4,
	AE_128x90 = 5,
} AeWinBlockNum_e;

typedef struct {
	U16 u2Stawin_x_offset;
	U16 u2Stawin_x_size;
	U16 u2Stawin_y_offset;
	U16 u2Stawin_y_size;
} HistWin_t;

typedef struct {
	U32 nLumY;
	U32 nAvgY;
	U32 nHist[128];
} AeHistWght_t;

typedef struct {
	BOOL bIsStable;
	BOOL bIsReachBoundary;
	ExpGaintype_t sExpValue;
	AeHistWght_t sHist_Wght_Y;
	U32 u4LVx10;
	S32 u4BV_Value;
	U32 u4SceneTarget;
} ExpoInfo_t;

typedef struct {
	U8 bEnable;
	U32 u32WhiteLevel;
	U32 u32BlackLevel;
	U32 u32Asymmetry;
	U32 u32BrigntEnhance;
	OPTYPE_e eMode;
	U32 u32ManualLevel;
	U32 u32AutoLevel;
} DRCAttr_t;

typedef struct {
	U32 nSensor_id;
	U8 strSensor_id[32];
} SensorId_t;

typedef enum {
	BAYER_RG = 0,
	BAYER_GR = 1,
	BAYER_BG = 2,
	BAYER_GB = 3,
} SensorBayer_e;

typedef enum {
	DATAPRECISION_8 = 0,
	DATAPRECISION_10 = 1,
	DATAPRECISION_12 = 2,
	DATAPRECISION_16 = 3,
} Dataprecision_e;

typedef struct {
	U32 Width;
	U32 Height;
	SensorBayer_e BayerID;
	Dataprecision_e Precision;
} SensorInfo_t;

typedef enum {
	IQ_MODE_NORMAL = 0,
	IQ_MODE_NIGHT = 1,
	IQ_MODE_MAX = 2,
} IQMode_e;

typedef struct {
	U32 enable;
	U16 table_r[4210];
	U16 table_g[4210];
	U16 table_b[4210];
} LscAttr_t;

typedef struct {
	U8 pAeBuffer[46832];
} AEHWStats_t;

typedef struct {
	U8 pAwbBuffer[34560];
} AWBHWStats_t;

typedef struct {
	U16 StartIdx;
	U16 EndIdx;
	U16 CtParams[40];
} AWBCTCaliAttr_t;

typedef struct {
	U16 u2Width;
	U16 u2Height;
	U16 pStatisX[5760];
	U16 pStatisY[5760];
} AWBCTStats_t;

typedef struct {
	U8 r;
	U8 g;
	U8 b;
} ISPAWBSample_t;

typedef struct {
	U32 AvgBlkX;
	U32 AvgBlkY;
	ISPAWBSample_t *avgs;
} ISPAWBInfo_t;

typedef struct {
	U32 Size;
	U32 Change;
	U32 R_gain;
	U32 G_gain;
	U32 B_gain;
	U32 ColorTmp;
} ISPAWBResult_t;

typedef struct {
	U8 r;
	U8 g;
	U8 b;
	U8 y;
} ISPAESample_t;

typedef struct {
	U16 u2HistY[128];
} ISPHistX_t;

typedef struct {
	U32 Size;
	ISPHistX_t *hist1;
	ISPHistX_t *hist2;
	U32 AvgBlkX;
	U32 AvgBlkY;
	ISPAESample_t *avgs;
	U32 Shutter;
	U32 SensorGain;
	U32 IspGain;
} ISPAEInfo_t;

typedef struct {
	U32 Size;
	U32 Change;
	U32 Shutter;
	U32 SensorGain;
	U32 IspGain;
	U32 u4BVx16384;
	U32 AvgY;
} ISPAEResult_t;

typedef struct {
	U32 Size;
	char sensor_id[32];
	U32 shutter;
	U32 shutter_step;
	U32 shutter_min;
	U32 shutter_max;
	U32 sensor_gain;
	U32 sensor_gain_max;
	U32 isp_gain;
	U32 isp_gain_max;
	U32 FNx10;
	U32 fps;
} ISPAEInitParam_t;

typedef enum {
	Isp_AE_FPS_SET = 0,
} IspAeCtrlCmd_e;

typedef struct {
	void *pdata;
	int (*init)(void *, ISPAEInitParam_t *);
	void (*release)(void *);
	void (*run)(void *, const ISPAEInfo_t *, ISPAEResult_t *);
	int (*ctrl)(void *, IspAeCtrlCmd_e, void *);
} ISPAEInterface_t;

typedef enum {
	Isp_AWB_MODE_SET = 0,
} IspAwbCtrlCmd_e;

typedef struct {
	void *pdata;
	int (*init)(void *);
	void (*release)(void *);
	void (*run)(void *, const ISPAWBInfo_t *, const ISPAEInfo_t *, ISPAWBResult_t *);
	int (*ctrl)(void *, IspAwbCtrlCmd_e, void *);
} ISPAWBInterface_t;

typedef struct {
	U32 start_x;
	U32 start_y;
	U32 end_x;
	U32 end_y;
} Window_t;

typedef struct {
	int win_id;
	Window_t win;
} AFWin_t;

typedef struct {
	U32 iir_1[10];
	unsigned int : 32;
	unsigned int : 32;
	U32 iir_2[10];
	unsigned int : 32;
	unsigned int : 32;
	U32 luma[10];
	unsigned int : 32;
	unsigned int : 32;
	U32 FIR_v[10];
	unsigned int : 32;
	unsigned int : 32;
	U32 FIR_h[10];
	unsigned int : 32;
	unsigned int : 32;
} AFStats_t;

typedef struct {
	U32 Size;
	Window_t af_stats_win[10];
} AFInit_t;

typedef struct {
	AFStats_t af_stats;
} AFInfo_t;

typedef struct {
	U32 Size;
	AFStats_t af_stats;
} AFRegInfo_t;

typedef struct {
	U32 Change;
	U32 Focal_pos;
} AFResult_t;

typedef enum {
	AF_CMD_MAX = 0,
} AF_CTRL_CMD;

typedef struct {
	void *pdata;
	int (*init)(void *, AFInit_t *);
	void (*release)(void *);
	void (*run)(void *, const AFRegInfo_t *, AFResult_t *);
	int (*ctrl)(void *, AF_CTRL_CMD, void *);
} ISPAFInterface_t;

typedef struct {
	U16 nOBC4Ch[4];
} OBC4Ch_t;

typedef struct {
	U32 nlev;
} Level_t;

typedef struct {
	Level_t paraAPI;
} Contrast_Manual_t;

typedef struct {
	Level_t paraAPI[16];
} Contrast_Auto_t;

typedef struct {
	BOOL bEnable;
	OPTYPE_e enOpType;
	Contrast_Auto_t stAuto;
	Contrast_Manual_t stManual;
} ContrastAttr_t;

typedef struct {
	Level_t paraAPI;
} Brightness_Manual_t;

typedef struct {
	Level_t paraAPI[16];
} Brightness_Auto_t;

typedef struct {
	BOOL bEnable;
	OPTYPE_e enOpType;
	Brightness_Auto_t stAuto;
	Brightness_Manual_t stManual;
} BrightnessAttr_t;

typedef struct {
	U16 nLutR[256];
	U16 nLutG[256];
	U16 nLutB[256];
} GammaLut_t;

typedef struct {
	GammaLut_t paraAPI;
} Gamma_Manual_t;

typedef struct {
	GammaLut_t paraAPI[16];
} Gamma_Auto_t;

typedef struct {
	BOOL bEnable;
	OPTYPE_e enOpType;
	Gamma_Auto_t stAuto;
	Gamma_Manual_t stManual;
} GammaAttr_t;

typedef struct {
	BOOL nEn;
} ColorToGray_t;

typedef struct {
	ColorToGray_t paraAPI;
} ColorToGray_Manual_t;

typedef struct {
	ColorToGray_t paraAPI[16];
} ColorToGray_Auto_t;

typedef struct {
	BOOL bEnable;
	BOOL bWBCtrlEnable;
	OPTYPE_e enOpType;
	ColorToGray_Auto_t stAuto;
	ColorToGray_Manual_t stManual;
} ColorToGrayAttr_t;

typedef struct {
	U8 nSatAllStr;
	U8 nSatByYthr;
	U8 nSatKillByYstr;
	U8 nSatBySthr;
	U8 nSatKillBySstr;
	U8 nSatByYSFTAdv[5];
	U8 nSatByYLUTAdv[6];
	U8 nSatBySSFTAdv[5];
	U8 nSatBySLUTAdv[6];
} Saturation_t;

typedef struct {
	Saturation_t paraAPI;
} Saturation_Manual_t;

typedef struct {
	Saturation_t paraAPI[16];
} Saturation_Auto_t;

typedef struct {
	BOOL bEnable;
	BOOL stAdvance;
	OPTYPE_e enOpType;
	Saturation_Auto_t stAuto;
	Saturation_Manual_t stManual;
} SaturationAttr_t;

typedef struct {
	Level_t paraAPI;
} Lightness_Manual_t;

typedef struct {
	Level_t paraAPI[16];
} Lightness_Auto_t;

typedef struct {
	BOOL bEnable;
	OPTYPE_e enOpType;
	Lightness_Auto_t stAuto;
	Lightness_Manual_t stManual;
} LightnessAttr_t;

typedef struct {
	U16 u16ShootGain;
	U8 u16ShootGainLevel;
	U16 u8OverShootLimit;
	U16 u8UnderShootLimit;
	U8 u8NoiseThd;
} Sharpness_Local_t;

typedef struct {
	Sharpness_Local_t nEdgeCtrl;
	Sharpness_Local_t nTextureCtrl;
	U16 u16ShootGain;
	U8 u8NoiseThd;
	U8 u8NoiseThdLevel;
	U8 u8ShootGainLut[16];
	BOOL bEnLuma;
	U16 u16LumaBypassThd;
	U8 u8LumaGain;
	U8 u8LumaGainLut[8];
} Sharpness_t;

typedef struct {
	Sharpness_t paraAPI;
} Sharpness_Manual_t;

typedef struct {
	Sharpness_t paraAPI[16];
} Sharpness_Auto_t;

typedef struct {
	BOOL bEnable;
	OPTYPE_e enOpType;
	Sharpness_Auto_t stAuto;
	Sharpness_Manual_t stManual;
} SharpnessAttr_t;

typedef struct {
	U8 nEnable;
	OPTYPE_e nMode;
	U16 uManualLevel;
	U16 nAutoLevel;
} DefogAttr_t;

typedef struct {
	U16 u16CCTthr;
	U16 au16CCM[9];
	S16 s16HsvHue[24];
	U16 u16HsvSat[24];
} RGBMatrix_t;

typedef struct {
	U16 au16CCM[9];
	S16 s16HsvHue[24];
	U16 u16HsvSat[24];
} RGBMatrix_Manual_t;

typedef struct {
	BOOL bISOActEn;
	RGBMatrix_t paraAPI[16];
} RGBMatrix_Auto_t;

typedef struct {
	BOOL bEnable;
	OPTYPE_e enOpType;
	RGBMatrix_Auto_t stAuto;
	RGBMatrix_Manual_t stManual;
} RGBMatrixAttr_t;

typedef struct {
	U16 u16CCTthr;
	U16 au16CCM[9];
	U8 u8CCMSat;
} RGBMatrix2_t;

typedef struct {
	U16 au16CCM[9];
	U8 u8CCMSat;
} RGBMatrix2_Manual_t;

typedef struct {
	BOOL bISOActEn;
	RGBMatrix2_t paraAPI[16];
} RGBMatrix2_Auto_t;

typedef struct {
	BOOL bEnable;
	OPTYPE_e enOpType;
	RGBMatrix2_Auto_t stAuto;
	RGBMatrix2_Manual_t stManual;
} RGBMatrixAttrEX_t;

typedef struct {
	U8 u8Strength;
} FalseColor_t;

typedef struct {
	FalseColor_t paraAPI;
} FalseColor_Manual_t;

typedef struct {
	FalseColor_t paraAPI[16];
} FalseColor_Auto_t;

typedef struct {
	BOOL bEnable;
	OPTYPE_e enOpType;
	FalseColor_Auto_t stAuto;
	FalseColor_Manual_t stManual;
} FalseColorAttr_t;

typedef struct {
	BOOL bEnable;
	OPTYPE_e enOpType;
	FalseColor_Auto_t stAuto;
	FalseColor_Manual_t stManual;
} FalseColorAttrEX_t;

typedef struct {
	U8 nC_SF_STR;
	U8 nC_TF_STR;
	U8 nC_TF_STR_BY_LY;
	U8 nC_TF_STR_SMOOTH;
	U8 nY_SF_STR;
	U8 nY_SF_ADAP_STR;
	U8 nY_TF_STR;
	U8 nY_TF_STR_BY_LY;
	U8 nY_TF_STR_SMOOTH;
	U8 nY_BLEND_MOTION_TH;
	U8 nY_BLEND_STILL_TH;
	U8 nY_BLEND_MOTION_WEI;
	U8 nY_BLEND_OTHER_WEI;
	U8 nY_BLEND_STILL_WEI;
	U8 nY_PK_MOTION_TH;
	U8 nY_PK_STILL_TH;
	U8 nY_PK_MOTION_WEI;
	U8 nY_PK_OTHER_WEI;
	U8 nY_PK_STILL_WEI;
	U8 nY_TF_STR_Adv;
	U8 nY_TF_LUT_Adv[16];
	U8 nY_TF_STR_BY_LY_Adv[8];
	U8 nC_TF_STR_Adv;
	U8 nC_TF_LUT_Adv[16];
	U8 nC_TF_STR_BY_LY_Adv[8];
	U8 nY_BLEND_LUT_Adv[16];
	U16 nY_PK_LUT_Adv[16];
} NR3DLutAttr_t;

typedef struct {
	NR3DLutAttr_t paraAPI;
} NR3D_Manual_t;

typedef struct {
	NR3DLutAttr_t paraAPI[16];
} NR3D_Auto_t;

typedef struct {
	BOOL bEnable;
	BOOL bAdvance;
	OPTYPE_e enOpType;
	NR3D_Auto_t stAuto;
	NR3D_Manual_t stManual;
} NR3DAttr_t;

typedef struct {
	U16 u16ThresholdR;
	U16 u16ThresholdG;
	U16 u16ThresholdB;
	U8 u8NRStrengthR;
	U8 u8NRStrengthG;
	U8 u8NRStrengthB;
	U8 u8NRSlopeR;
	U8 u8NRSlopeG;
	U8 u8NRSlopeB;
} NRBayer_t;

typedef struct {
	NRBayer_t paraAPI;
} NRBayer_Manual_t;

typedef struct {
	NRBayer_t paraAPI[16];
} NRBayer_Auto_t;

typedef struct {
	BOOL bEnable;
	OPTYPE_e enOpType;
	NRBayer_Auto_t stAuto;
	NRBayer_Manual_t stManual;
} NRBayerAttr_t;

typedef struct {
	U8 DNR_Gain;
	U8 DNR_TBL_Y[16];
	U8 DNR_TBL_Luma[8];
} BDNR_t;

typedef struct {
	BDNR_t paraAPI;
} BDNR_Manual_t;

typedef struct {
	BDNR_t paraAPI[16];
} BDNR_Auto_t;

typedef struct {
	BOOL bEnable;
	OPTYPE_e enOpType;
	BDNR_Auto_t stAuto;
	BDNR_Manual_t stManual;
} BDNRAttr_t;

typedef struct {
	U8 u8BlendRatio;
	U8 u8StrengthCenterNeighbor;
	U8 u8StrengthMeanStd;
	U8 u8StrengthCornerCross;
	U8 u8DiffGainMeanStd;
	U16 u16DiffGainCenterNeighbor;
	U16 u16DiffThdCornerCross;
} NRDeSpike_t;

typedef struct {
	NRDeSpike_t paraAPI;
} NRDeSpike_Manual_t;

typedef struct {
	NRDeSpike_t paraAPI[16];
} NRDeSpike_Auto_t;

typedef struct {
	BOOL bEnable;
	OPTYPE_e enOpType;
	NRDeSpike_Auto_t stAuto;
	NRDeSpike_Manual_t stManual;
} NRDeSpikeAttr_t;

typedef struct {
	U8 u8BlendRatio;
	BOOL bEnLumaCtrl;
	BOOL bEnLscReference;
} NRLuma_t;

typedef struct {
	NRLuma_t paraAPI;
} NRLuma_Manual_t;

typedef struct {
	NRLuma_t paraAPI[16];
} NRLuma_Auto_t;

typedef struct {
	U8 u8FilterLevel;
	U8 u8StrengthByY[16];
} NRLuma2_t;

typedef struct {
	NRLuma2_t paraAPI;
} NRLuma_Manual2_t;

typedef struct {
	NRLuma2_t paraAPI[16];
} NRLuma_Auto2_t;

typedef struct {
	BOOL bEnable;
	OPTYPE_e enOpType;
	NRLuma_Auto_t stAuto;
	NRLuma_Manual_t stManual;
	NRLuma_Auto2_t stAuto2;
	NRLuma_Manual2_t stManual2;
} NRLumaAttr_t;

typedef struct {
	U8 u8StrengthLow;
	U16 u16ThresholdLow;
	U8 u8StrengthHigh;
	U16 u16ThresholdHigh;
	U8 u8StrengthV2;
	U16 u16ThresholdV2;
} Crosstalk_t;

typedef struct {
	Crosstalk_t paraAPI;
} Crosstalk_Manual_t;

typedef struct {
	Crosstalk_t paraAPI[16];
} Crosstalk_Auto_t;

typedef struct {
	BOOL bEnable;
	OPTYPE_e enOpType;
	BOOL enV2;
	Crosstalk_Auto_t stAuto;
	Crosstalk_Manual_t stManual;
} CrosstalkAttr_t;

typedef struct {
	U16 u16ValR;
	U16 u16ValGr;
	U16 u16ValGb;
	U16 u16ValB;
} OBC_t;

typedef struct {
	OBC_t paraAPI;
} OBC_Manual_t;

typedef struct {
	OBC_t paraAPI[16];
} OBC_Auto_t;

typedef struct {
	BOOL bEnable;
	OPTYPE_e enOpType;
	OBC_Auto_t stAuto;
	OBC_Manual_t stManual;
} OBCAttr_t;

typedef enum {
	CSA_MOD_BLUE = 0,
	CSA_MOD_GREEN = 1,
	CSA_MOD_BG = 2,
	CSA_MOD_SKIN = 3,
	CSA_MOD_VIVID = 4,
	CSA_MOD_MANUAL = 5,
	CSA_MODEMAX = 6,
} ACMMode_e;

typedef struct {
	ACMMode_e CSAmode;
	U32 u32GainLuma;
	U32 u32GainHue;
	U32 u32GainSat;
	U32 u32LumaLut[16];
	U32 u32HueLut[16];
	U32 u32SatLut[16];
} ACM_t;

typedef struct {
	ACM_t paraAPI;
} ACM_Manual_t;

typedef struct {
	ACM_t paraAPI[16];
} ACM_Auto_t;

typedef struct {
	BOOL bEnable;
	OPTYPE_e enOpType;
	ACM_Auto_t stAuto;
	ACM_Manual_t stManual;
} ACMAttr_t;

typedef struct {
	U16 nLutY[256];
	U16 nLutU[128];
	U16 nLutV[128];
} YUVGammaLut_t;

typedef struct {
	YUVGammaLut_t paraAPI;
} YUVGammaLut_Manual_t;

typedef struct {
	YUVGammaLut_t paraAPI[16];
} YUVGammaLut_Auto_t;

typedef struct {
	BOOL bEnable;
	OPTYPE_e enOpType;
	YUVGammaLut_Auto_t stAuto;
	YUVGammaLut_Manual_t stManual;
} YUVGammaLutAttr_t;

typedef struct {
	U8 nDarkGainLmtY;
	U8 nDarkGainLmtC;
	U8 nBrightGainLmtY;
	U8 nBrightGainLmtC;
	U8 nGlobalGainLmtY;
	U16 u16Strength;
} Wdr_t;

typedef struct {
	Wdr_t paraAPI;
} Wdr_Manual_t;

typedef struct {
	Wdr_t paraAPI[16];
} Wdr_Auto_t;

typedef struct {
	BOOL bEnable;
	OPTYPE_e enOpType;
	Wdr_Auto_t stAuto;
	Wdr_Manual_t stManual;
} WdrAttr_t;

typedef struct {
	S16 HueAngleShiftLut[24];
	U16 SatGainLut[24];
} HSV_t;

typedef struct {
	HSV_t paraAPI;
} HSV_Manual_t;

typedef struct {
	HSV_t paraAPI[16];
} HSV_Auto_t;

typedef struct {
	BOOL bEnable;
	OPTYPE_e enOpType;
	HSV_Auto_t stAuto;
	HSV_Manual_t stManual;
} HSVAttr_t;

typedef struct {
	S16 HueLut[24];
	U16 SatLut[24];
	S16 HueLut_byISO[24];
	U16 SatLut_byISO[24];
	U8 GlobalSat;
} HSV2_t;

typedef struct {
	HSV2_t paraAPI;
} HSV2_Manual_t;

typedef struct {
	HSV2_t paraAPI[16];
} HSV2_Auto_t;

typedef struct {
	S16 HueLut[24];
	U16 SatLut[24];
} HSV2_UnitCCM_t;

typedef struct {
	BOOL bEnable;
	OPTYPE_e enOpType;
	HSV2_Auto_t stAuto;
	HSV2_Manual_t stManual;
	HSV2_UnitCCM_t stAuto_UnitCCM[16];
	HSV2_UnitCCM_t stManual_UnitCCM;
} HSVAttrEX_t;

typedef struct {
	U8 u8IrPosType;
	BOOL bRemovelEn;
	U16 Ratio_R[6];
	U16 Ratio_G[6];
	U16 Ratio_B[6];
} RGBIR_t;

typedef struct {
	RGBIR_t paraAPI;
} RGBIR_Manual_t;

typedef struct {
	RGBIR_t paraAPI[16];
} RGBIR_Auto_t;

typedef struct {
	BOOL bEnable;
	OPTYPE_e enOpType;
	RGBIR_Auto_t stAuto;
	RGBIR_Manual_t stManual;
	U16 u2IRindexThrd[16];
	BOOL bAutoDayNightSwitch;
	S32 s4BV_Thrd;
	S32 s4AWB_ref_Thrd;
	U16 u2BVStable;
	U16 u2CountStable;
} RGBIRAttr_t;

typedef struct {
	U8 u8OverShootGain;
	U8 u8UnderShootGain;
	U8 u8CorLUT[6];
	U8 u8SclLUT[6];
} SharpnessEX_Local_t;

typedef struct {
	SharpnessEX_Local_t nEdgeCtrl;
	SharpnessEX_Local_t nTextureCtrl;
	U8 u8EdgeKillLUT[6];
	U8 u8CornerReduce;
	BOOL bDirEn;
	U16 u16SharpnessUD;
	U16 u16SharpnessD;
} SharpnessEX_t;

typedef struct {
	SharpnessEX_t paraAPI;
} SharpnessEX_Manual_t;

typedef struct {
	SharpnessEX_t paraAPI[16];
} SharpnessEX_Auto_t;

typedef struct {
	BOOL bEnable;
	OPTYPE_e enOpType;
	SharpnessEX_Auto_t stAuto;
	SharpnessEX_Manual_t stManual;
} SharpnessAttrEX_t;

typedef struct {
	BOOL u8HotPixEn;
	U16 u16HotPixCompSlpoe;
	BOOL u8DarkPixEn;
	U16 u16DakrPixCompSlpoe;
	U16 u16DPCTH;
} DynamicDP_t;

typedef struct {
	DynamicDP_t paraAPI;
} DynamicDP_Manual_t;

typedef struct {
	DynamicDP_t paraAPI[16];
} DynamicDP_Auto_t;

typedef struct {
	BOOL bEnable;
	OPTYPE_e enOpType;
	DynamicDP_Auto_t stAuto;
	DynamicDP_Manual_t stManual;
} DynamicDPAttr_t;

typedef struct {
	U16 Start_X;
	U16 Start_Y;
	U16 Width;
	U8 Height;
	U16 Pre_Offset;
	U8 Pre_Offset_Sign;
	U16 Diff_TH;
	U16 Cmp_Ratio;
	U8 Frame_Num;
	U8 SW_Offset_En;
	U16 SW_Cmp_Ratio;
} Fpn_t;

typedef struct {
	Fpn_t paraAPI;
} FPN_Manual_t;

typedef struct {
	Fpn_t paraAPI[16];
} FPN_Auto_t;

typedef struct {
	BOOL bEnable;
	OPTYPE_e enOpType;
	FPN_Auto_t stAuto;
	FPN_Manual_t stManual;
} FpnAttr_t;

typedef struct {
	U16 iir1_a0;
	U16 iir1_a1;
	U16 iir1_a2;
	U16 iir1_b1;
	U16 iir1_b2;
	U16 iir1_1st_low_clip;
	U16 iir1_1st_high_clip;
	U16 iir1_2nd_low_clip;
	U16 iir1_2nd_high_clip;
	U16 iir2_a0;
	U16 iir2_a1;
	U16 iir2_a2;
	U16 iir2_b1;
	U16 iir2_b2;
	U16 iir2_1st_low_clip;
	U16 iir2_1st_high_clip;
	U16 iir2_2nd_low_clip;
	U16 iir2_2nd_high_clip;
} AFFilterAttr_t;

typedef enum {
	AUTO = 0,
	FPN = 1,
	NR_BAYER = 2,
	CCM = 3,
	SAT = 4,
	OBC = 5,
	FCOLOR = 6,
	FCOLOR2 = 7,
	CR = 8,
	NR_DeSpike = 9,
	SHP = 10,
	SHP2 = 11,
	NR_3D = 12,
	BRI = 13,
	LIG = 14,
	CST = 15,
	GMA = 16,
	CTG = 17,
	CSA = 18,
	NR_NLM = 19,
	DEFOG = 20,
	DRC = 21,
	DPC = 22,
	HSV = 23,
	WDR_LOC = 24,
	RGBIR = 25,
	YUVGMA = 26,
	BDNR = 27,
	HDR16to12 = 28,
	COLORTRANS = 29,
	MAX = 30,
} APIID_e;

typedef struct {
	U16 R_OFST;
	U16 G_OFST;
	U16 B_OFST;
	U16 STR;
} Hdr16to12_t;

typedef struct {
	Hdr16to12_t paraAPI;
} Hdr16to12_Manual_t;

typedef struct {
	Hdr16to12_t paraAPI[16];
} Hdr16to12_Auto_t;

typedef struct {
	BOOL bEnable;
	OPTYPE_e enOpType;
	Hdr16to12_Auto_t stAuto;
	Hdr16to12_Manual_t stManual;
} Hdr16to12Attr_t;

typedef struct {
	U16 Y_OFST;
	U16 U_OFST;
	U16 V_OFST;
	U16 Matrix[9];
} Colortrans_t;

typedef struct {
	Colortrans_t paraAPI;
} Colortrans_Manual_t;

typedef struct {
	BOOL bEnable;
	Colortrans_Manual_t stManual;
} ColortransAttr_t;

typedef struct {
	U16 histo[256];
} YUVHistoAttr_t;

typedef enum {
	eAE_CALI_BV = 0,
	eAE_CALI_AV = 1,
} AeCaliCtrlItem_e;

typedef enum {
	eAE_CALI_OK = 0,
	eAE_CALI_NG = 1,
} AeCaliError_e;

typedef struct {
	AeCaliError_e Ret;
	AeCaliCtrlItem_e Item;
	U32 u4LVx10;
	U32 u4FNumx10;
	U32 u4AvIdx;
} AeCaliCtrl_t;

typedef enum {
	eAWB_CALI_UNIT_GOLDEN_H = 0,
	eAWB_CALI_UNIT_GOLDEN_L = 1,
	eAWB_CALI_UNIT_H = 2,
	eAWB_CALI_UNIT_L = 3,
	eAWB_CALI_UNIT_VERIFY = 4,
	eAWB_CALI_UNIT_NUM = 5,
} AwbCaliUnitState_e;

typedef enum {
	eAWB_CALI_OK = 0,
	eAWB_CALI_NG = 1,
} AwbCaliError_e;

typedef struct {
	AwbCaliError_e Ret;
	AwbCaliUnitState_e CaliState;
	U32 u4HighCT;
	U32 u4LowCT;
	U32 u4CaliNum;
	U16 u2GoldenHighRg;
	U16 u2GoldenHighBg;
	U16 u2GoldenLowRg;
	U16 u2GoldenLowBg;
} AwbCaliCtrl_t;

typedef struct {
	U32 in_init_shutter;
	U16 in_gain_base;
	U8 in_gain_interval;
} MinGainCaliCtrl_t;

typedef struct {
	U32 in_shutter_step[16];
} ShutterLinearityCaliCtrl_t;

typedef struct {
	U32 in_init_shutter;
	U32 in_gain_step[16];
	U16 in_linearity_thd;
	U16 in_max_y;
} GainLinearityCaliCtrl_t;

typedef enum {
	eALSC_CALI_OK = 0,
	eALSC_CALI_NG = 1,
} AlscCaliError_e;

typedef struct {
	AlscCaliError_e eRet;
	U8 uTid;
	U32 u4Target;
	U8 uRatioTbl[32];
	U16 u2OB;
} AlscCaliCtrl_t;

typedef enum {
	eOB_CALI_OK = 0,
	eOB_CALI_NG = 1,
} ObCaliError_e;

typedef struct {
	ObCaliError_e eRet;
	U16 in_Target;
	U16 in_weight[9];
	U32 in_CaliGain;
	BOOL in_FullAuto;
} ObCaliCtrl_t;

typedef enum {
	eDPC_CALI_WHITE = 0,
	eDPC_CALI_BLACK = 1,
	eDPC_CALI_MIXER = 2,
} DpcCaliCtrlItem_e;

typedef enum {
	eDPC_CALI_OK = 0,
	eDPC_CALI_NO_SUPPORT_WHITL_AND_BLOCK_AT_THE_SAME_TIME = 1,
	eDPC_CALI_SET_PARA_NG = 2,
	eDPC_CALI_GET_PARA_NG = 3,
	eDPC_CALI_CALC_DPC_NG = 4,
	eDPC_CALI_CALC_DPC_GET_RAW_HIST_STATIST_NG = 5,
	eDPC_CALI_CALC_DPC_GET_RAW_ADAP_THRESHOLD_NG = 6,
	eDPC_CALI_CALC_DPC_GET_RAW_CALI_AMOUNTS_NG = 7,
	eDPC_CALI_CALC_DPC_GET_RAW_CALI_CALLOC_EMORY_NG = 8,
	DPC_CALI_CALC_DPC_FIND_CLUSTER_POSITION_NG = 9,
	eDPC_CALI_CALC_DPC_FIND_CLUSTER_CURRENT_WINDOW_NG = 10,
	eDPC_CALI_CALC_DPC_FIND_CLUSTER_CURRENT_WINDOW_AVERAGE_NG = 11,
	eDPC_CALI_CALC_DPC_CHECK_CURRENT_WINDOW_IS_CLUSTER_NG = 12,
	eDPC_CALI_CALC_DPC_DATA_SORTING_INIT_NG = 13,
	eDPC_CALI_CALC_DPC_DATA_SORTING_FIRST_NG = 14,
	eDPC_CALI_CALC_DPC_DATA_SORTING_SECOND_NG = 15,
	eDPC_CALI_GET_DPC_RESULT_NG = 16,
	eDPC_CALI_SET_DPC_DATA_EQUAL_NULL = 17,
	eDPC_CALI_SET_DPC_DATA_FROM_DRAM_TO_SRAM_NG = 18,
} DpcCaliError_e;

typedef struct {
	DpcCaliError_e Ret;
	DpcCaliCtrlItem_e Item;
	U8 uMixerRatio;
	U8 uCaliImgNum[2];
	U8 uInvalidRatio[2];
	U32 u4CaliFlag[2];
	U16 u2ValidValue[2];
	U32 u4TotalAmount[2];
	U32 u4ClusterAmount[2];
} DpcCaliCtrl_t;

typedef enum {
	FPN_CALI_OK = 0,
	FPN_CALI_NG = 1,
} FpnCaliError_e;

typedef struct {
	FpnCaliError_e eRet;
	U32 caliNum;
	U32 caliGain;
	U32 strX;
	U32 strY;
	U32 winWidth;
	U32 winHeight;
	U32 diffThd;
	U32 stdThd;
} FpnCaliCtrl_t;

#endif
