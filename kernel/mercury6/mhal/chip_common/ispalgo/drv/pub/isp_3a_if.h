#ifndef _CHIP_COMMON_ISPALGO_DRV_PUB_ISP_3A_IF_H_
#define _CHIP_COMMON_ISPALGO_DRV_PUB_ISP_3A_IF_H_

#include "../../../common/mhal_common.h"
#include "../../../isp/common/drv_ms_isp_general.h"
#include "../../../isp/drv/pub/drv_isp_shadow.h"
#include "../../../isp/hal/mercury6/pub/hal_isp_af.h"
#include "../../../ispmid/pub/libcamera_iq_struct.h"
#include "../../hal/mercury6/inc/camalgo/iq_apiset.h"
#include "../common/ispalgo_types.h"
#include "drv_ms_rwcfg.h"

typedef void *IqCfgHandle;

typedef void *AeHandle;

typedef void *AwbHandle;

typedef void *AfHandle;

typedef enum
{
    DEBUG_ENABLE_IQ = 0,
    DEBUG_LEVEL = 1,
    DEBUG_BLKID = 2,
    DEBUG_PARALEV = 3,
    DEBUG_INDSHOW = 4,
    DEBUG_TBLSCAL = 5,
    DEBUG_SETPROPEN = 6,
    DEBUG_ISOFIX = 7,
    DEBUG_ISOIND = 8,
    DEBUG_IQ_TRIGGER = 9,
    DEBUG_IQ_TRIGMOD = 10,
    DEBUG_AUTOIQ = 11,
    DEBUG_SKIPCFGVC = 12,
    DEBUG_APISHOW = 13,
    DEBUG_APIRESET = 14,
    DEBUG_SKIPML = 15,
    DEBUG_FEATURE_LEVEL = 16,
    DEBUG_DEFOG_ENABLE = 17,
    DEBUG_DEFOG_MODE = 18,
    DEBUG_DEFOG_AUTO_LEVEL = 19,
    DEBUG_DEFOG_MANUAL_LEVEL = 20,
    DEBUG_DRC_ENABLE = 21,
    DEBUG_DRC_WHITE_LEVEL = 22,
    DEBUG_DRC_BLACK_LEVEL = 23,
    DEBUG_DRC_ASYMMETRY = 24,
    DEBUG_DRC_BRIGNT_ENHANCE = 25,
    DEBUG_DRC_EMODE = 26,
    DEBUG_DRC_MANUAL_LEVEL = 27,
    DEBUG_DRC_AUTO_LEVEL = 28,
    DEBUG_LOCWDR_TblShow = 29,
    DEBUG_LOCWDR_TblSmooth = 30,
    DEBUG_IRIDX_THRD_0 = 31,
    DEBUG_IRIDX_THRD_1 = 32,
    DEBUG_IRIDX_THRD_2 = 33,
    DEBUG_IRIDX_THRD_3 = 34,
    DEBUG_IRIDX_THRD_4 = 35,
    DEBUG_NLM_MEMALLOC_EN = 36,
    DEBUG_HIST_MEMALLOC_EN = 37,
    DBG_PROP_MAX = 38,
} DBG_PROP;

typedef struct
{
    MS_S32 IQ_DEBUG_ENABLE_IQ;
    MS_S32 IQ_DEBUG_LEVEL;
    MS_S32 IQ_DEBUG_BLKID;
    MS_S32 IQ_DEBUG_PARALEV;
    MS_S32 IQ_DEBUG_INDSHOW;
    MS_S32 IQ_DEBUG_TBLSCAL;
    MS_S32 IQ_DEBUG_SETPROPEN;
    MS_S32 IQ_DEBUG_ISOFIX;
    MS_S32 IQ_DEBUG_ISOIND;
    MS_S32 IQ_DEBUG_IQ_TRIGGER;
    MS_S32 IQ_DEBUG_IQ_TRIGMOD;
    MS_S32 IQ_DEBUG_AUTOIQ;
    MS_S32 IQ_DEBUG_SKIPCFGVC;
    MS_S32 IQ_DEBUG_APISHOW;
    MS_S32 IQ_DEBUG_APIRESET;
    MS_S32 IQ_DEBUG_SKIPML;
    MS_S32 IQ_DEBUG_FEATURE_LEVEL;
    MS_S32 IQ_DEBUG_DEFOG_ENABLE;
    MS_S32 IQ_DEBUG_DEFOG_MODE;
    MS_S32 IQ_DEBUG_DEFOG_AUTO_LEVEL;
    MS_S32 IQ_DEBUG_DEFOG_MANUAL_LEVEL;
    MS_S32 IQ_DEBUG_DRC_ENABLE;
    MS_S32 IQ_DEBUG_DRC_WHITE_LEVEL;
    MS_S32 IQ_DEBUG_DRC_BLACK_LEVEL;
    MS_S32 IQ_DEBUG_DRC_ASYMMETRY;
    MS_S32 IQ_DEBUG_DRC_BRIGNT_ENHANCE;
    MS_S32 IQ_DEBUG_DRC_EMODE;
    MS_S32 IQ_DEBUG_DRC_MANUAL_LEVEL;
    MS_S32 IQ_DEBUG_DRC_AUTO_LEVEL;
    MS_S32 IQ_DEBUG_LOCWDR_TblShow;
    MS_U16 IQ_DEBUG_LOCWDR_TblSmooth;
    MS_S32 IQ_DEBUG_IRIDX_THRD_0;
    MS_S32 IQ_DEBUG_IRIDX_THRD_1;
    MS_S32 IQ_DEBUG_IRIDX_THRD_2;
    MS_S32 IQ_DEBUG_IRIDX_THRD_3;
    MS_S32 IQ_DEBUG_IRIDX_THRD_4;
    MS_S32 IQ_DEBUG_NLM_MEMALLOC_EN;
    MS_S32 IQ_DEBUG_HIST_MEMALLOC_EN;
} IQDEBUG_t;

typedef struct
{
    MS_S32 AE_DEBUG_ENABLE_AE;
    MS_S32 AE_DEBUG_LEVEL;
} AEDEBUG_t;

typedef struct
{
    MS_S32 AWB_DEBUG_AWB_ENABLE;
    MS_S32 AWB_DEBUG_MWB_ENABLE;
    MS_S32 AWB_DEBUG_MWB_RGAIN;
    MS_S32 AWB_DEBUG_MWB_BGAIN;
    MS_S32 AWB_DEBUG_LEVEL;
} AWBDEBUG_t;

typedef struct
{
    MS_S32 AF_DEBUG_ENABLE_AF;
    MS_S32 AF_DEBUG_LEVEL;
} AFDEBUG_t;

typedef struct
{
    MS_U8 r;
    MS_U8 g;
    MS_U8 b;
    MS_U8 y;
} ISPAESample_t;

typedef struct
{
    MS_U16 u2HistY[128];
} ISPHistX_t;

typedef struct
{
    MS_U16 u2IRHist[256];
} ISPHistIR_t;

typedef struct
{
    char sensor_id[32];
    MS_U16 FNx10;
    MS_U16 shutter_min;
    MS_U16 sensor_gain_min;
    MS_U16 shutterHDRShort_min;
    MS_U16 sensor_gainHDRShort_min;
    MS_U32 Size;
    MS_U32 fps;
    MS_U32 shutter;
    MS_U32 shutter_step;
    MS_U32 shutterHDRShort_step;
    MS_U32 sensor_gain;
    MS_U32 isp_gain;
    MS_U32 isp_gain_max;
    MS_U32 shutter_max;
    MS_U32 sensor_gain_max;
    MS_U32 shutterHDRShort_max;
    MS_U32 sensor_gainHDRShort_max;
} AeInitParam_t;

typedef struct
{
    MS_U32 Size;
    ISPHistX_t *hist1;
    ISPHistX_t *hist2;
    ISPHistIR_t *histIR;
    MS_U32 AvgBlkX;
    MS_U32 AvgBlkY;
    ISPAESample_t *avgs;
    ISPAESample_t *avgs1;
    MS_U16 FNx10;
    MS_U32 Shutter;
    MS_U32 SensorGain;
    MS_U32 IspGain;
    MS_U32 ShutterHDR;
    MS_U32 SensorGainHDR;
    MS_U32 IspGainHDR;
    MS_U32 PreCurYx10;
    MS_U32 PreAvgYx10;
    MS_U32 PreCurY1x10;
    MS_U32 PreAvgY1x10;
    MS_U8 HDRMode;
    AEDEBUG_t *tAEDebug;
    MS_U32 CurFPS;
    MS_U32 nDevNum;
    MS_U32 nDevStride;
} AeInput_t;

typedef struct
{
    MS_U32 Size;
    MS_U32 Change;
    MS_U32 Shutter;
    MS_U32 SensorGain;
    MS_U32 IspGain;
    MS_U32 ShutterHDR;
    MS_U32 SensorGainHDR;
    MS_U32 IspGainHDR;
    MS_S32 i4BVx16384;
    MS_U32 CurYx10;
    MS_U32 AvgYx10;
    MS_U32 CurY1x10;
    MS_U32 AvgY1x10;
    MS_U32 SceneTargetx10;
    MS_CAM_BOOL IsStable;
    MS_CAM_BOOL IsReachBoundary;
    MS_U32 AeHdr_Num_BV[17];
    MS_U32 DebandFPS;
    MS_U16 FNx10;
    MS_U8 HistMaxY;
    MS_U8 Reserved;
    MS_U16 GMBlendRatio;
    MS_U16 IRGain;
} AeOutput_t;

AeHandle AeInit(ISP_DBGBUF_HANDLE CfgHandle, AeInitParam_t *init_param, AeInput_t *input_param, AeOutput_t *output_param);

MS_S32 AeRelease(AeHandle Handle);

MS_S32 DoAe(AeHandle _handle, AeInput_t *input_param, AeOutput_t *output_param);

MS_S32 AeInitParamConversion(AeHandle Handle, AeInitParam_t *init_param);

typedef struct
{
    MS_U32 nSize;
    MS_U32 nFrameCount;
    MS_S32 nBV;
    MS_S32 CurYx10;
    MS_U8 nColorToGrayFlag;
    MS_U8 nGrayToColorFlag;
    MS_U8 HDRMode;
    MS_U16 InitRgain;
    MS_U16 InitGgain;
    MS_U16 InitBgain;
    IspCropWin_t tCrop;
    IspAwbWin_t tBlock;
    IspAwbStatis_t *pAwbStatis;
    IspAwbStatis_t *pAwbStatisShort;
    AWBDEBUG_t *tAWBDebug;
    MS_U32 nDevNum;
    MS_U32 nDevStride;
} AwbInput_t;

typedef struct
{
    MS_U32 nSize;
    IspCropWin_t tCrop;
    IspAwbWin_t tBlock;
    IspAwbGain_t tGain;
    MS_U16 nColorTmp;
    MS_CAM_BOOL nMultiLS_CaliCCMUpdate;
    MS_U16 nMultiLS_CaliCCM[9];
} AwbOutput_t;

MS_S32 DoAwb(AwbHandle _handle, AwbInput_t *input_param, AwbOutput_t *output_param);

AwbHandle AwbInit(ISP_DBGBUF_HANDLE CfgHandle, AwbInput_t *pInput, AwbOutput_t *pOutput);

MS_S32 AwbRelease(AwbHandle Handle);

typedef struct
{
    ISP_AF_STATS stParaAPI[16];
} IQ_ISP_AF_INFO_STATS;

typedef struct
{
    MS_U32 MinMotorPos;
    MS_U32 MaxMotorPos;
    MS_U32 MinMotorStep;
    MS_U32 MaxMotorStep;
    MS_U32 InitPos;
    MS_U32 nDev;
    MS_U32 nCh;
} AfInitParam_t;

typedef struct
{
    MS_U32 nCropSizeW;
    MS_U32 nCropSizeH;
    MS_U32 fps;
    IQ_ISP_AF_INFO_STATS *af_stats;
    MS_U32 CurPos;
    AFDEBUG_t *tAFDebug;
} AfInput_t;

typedef struct
{
    MS_U32 Change_Motor;
    MS_U32 FocusPos;
} AfOutput_t;

typedef struct
{
    MS_U16 blkSadMin[12];
    MS_U32 sum_noiseMean[12];
    MS_U16 count_noiseMean[12];
    MS_U32 sum_noiseStd[12];
    MS_U16 count_noiseStd[12];
} IQNoiseEst_sub;

typedef struct
{
    IQNoiseEst_sub r;
    IQNoiseEst_sub g;
    IQNoiseEst_sub b;
    MS_U16 dummy0;
    MS_U16 dummy1;
    MS_U16 dummy2;
    MS_U16 dummy3;
} IQNoiseEst_t;

typedef struct
{
    MS_U32 acc;
    MS_U16 n;
    MS_U32 rstracc;
    MS_U16 rstrn;
} IQWDRDefog_t;

typedef struct
{
    MS_U16 nalignGain[16];
} IQHDREst_t;

typedef enum
{
    IQ_MODE_NORMAL = 0,
    IQ_MODE_HDR = 1,
    IQ_MODE_HDR_EMBED = 2,
    IQ_MODE_RGBIR = 3,
    IQ_MODE_YUV2BAYER = 4,
    IQ_MODE_YUV = 5,
    IQ_MODE_MAX = 6,
} IQMode_e;

typedef enum
{
    IQ_PA_KEEP = 0,
    IQ_PA_ALL = 1,
    IQ_PA_ISO = 2,
    IQ_PA_CCT = 3,
    IQ_PA_SEL = 4,
    IQ_PA_API = 5,
    IQ_PA_INIT = 6,
    IQ_PA_MISS = 7,
    IQ_PA_SKIP = 8,
    IQ_PA_MAX = 9,
} IQ_PARA_CODE;

typedef struct
{
    MS_U32 nSize;
    MS_U32 nFrameCount;
    MS_S32 nBV;
    MS_U32 nIspGain;
    MS_U32 nIspGainHDR;
    MS_U32 nTotalGain;
    MS_U32 nShutter;
    MS_S32 nChipTemp;
    MS_S32 nSensorTemp;
    MS_U32 nColorTemp;
    MS_U32 nAwbRx1024;
    MS_U32 nAwbGx1024;
    MS_U32 nAwbBx1024;
    MS_U32 nWdrRatiox1024;
    MS_U32 nIrindex;
    MS_U32 nCropSizeW;
    MS_U32 nCropSizeH;
    MS_U32 nAvgBlkX;
    MS_U32 nAvgBlkY;
    MS_U16 nDegree;
    MS_U16 nGMBlendRatio;
    IQMode_e nMode;
    ISPAESample_t *tAvgs;
    IQDEBUG_t *tIQDebug;
    ISP_HDR_STATS *pHdrStats;
    MS_CAM_BOOL nMultiLS_CaliCCMUpdate;
    MS_U16 nMultiLS_CaliCCM[9];
    IQNoiseEst_t *pNE0;
    IQWDRDefog_t *pDefog;
    IQHDREst_t *pHDRDyn;
} IqInput_t;

typedef struct
{
    DrvIspShd_t tIsp;
    DrvSclShd_t tScl;
    DrvMloadShd_t tMload;
    MS_U8 nColorToGrayFlag;
    MS_U8 nGrayToColorFlag;
    MS_U16 u16HDRExpRatio;
} __attribute__((aligned(16))) IqOutput_t;

#define IQ_STITCH_DEV_MAX 8

typedef struct
{
    MS_U8 nHoriNum;
    MS_U32 *pWdrStatis[IQ_STITCH_DEV_MAX];
} IqStitchInput_t;

MS_S32 DoIq(IqCfgHandle pHandle, IqInput_t *input_param, IqOutput_t *output_param);

MS_S32 DoIqPerFrame(IqCfgHandle pHandle, IqInput_t *input_param, IqOutput_t *output_param);
MS_S32 DoIqStitchLPF(IqCfgHandle pHandle, IqStitchInput_t *input_param);
MS_BOOL IqIsStitchLPFEnabled(IqCfgHandle pHandle);
MS_BOOL IqGetAwbAlign(IqCfgHandle pHandle, MS_U32 *pGain);

IqCfgHandle IqInit(ISP_DBGBUF_HANDLE pIqDbgBuf, IqInput_t *input_param, IqOutput_t *output_param);

MS_S32 IqRelease(IqCfgHandle pHandle);

typedef struct
{
    AeInput_t ae;
    AwbInput_t awb;
    IqInput_t iq;
} IspAlgoInputHandle;

typedef struct
{
    MS_U16 u2BlkSize_x;
    MS_U16 u2BlkSize_y;
    MS_U16 u2BlkNum_x;
    MS_U16 u2BlkNum_y;
} MS_AE_WIN;

typedef struct
{
    MS_U16 u2BlkSize_x;
    MS_U16 u2BlkSize_y;
    MS_U16 u2BlkNum_x;
    MS_U16 u2BlkNum_y;
} MS_AWB_WIN;

typedef enum
{
    MS_ExposureControlOff = 0,
    MS_ExposureControlAuto = 1,
    MS_ExposureControlNight = 2,
    MS_ExposureControlBackLight = 3,
    MS_ExposureControlSpotLight = 4,
    MS_ExposureControlSports = 5,
    MS_ExposureControlSnow = 6,
    MS_ExposureControlBeach = 7,
    MS_ExposureControlLargeAperture = 8,
    MS_ExposureControlSmallApperture = 9,
    MS_ExposureControlKhronosExtensions = 1862270976,
    MS_ExposureControlVendorStartUnused = 2130706432,
    MS_ExposureControlMax = 2147483647,
} MS_CAM_AE_EXPOSURECONTROLTYPE;

typedef enum
{
    MS_AWB_CONTROL_OFF = 0,
    MS_AWB_CONTROL_AUTO = 1,
    MS_AWB_CONTROL_SUNLIGHT = 2,
    MS_AWB_CONTROL_CLOUDY = 3,
    MS_AWB_CONTROL_SHADE = 4,
    MS_AWB_CONTROL_TUNGSTEN = 5,
    MS_AWB_CONTROL_FLUORESCENT = 6,
    MS_AWB_CONTROL_INCANDESCENT = 7,
    MS_AWB_CONTROL_FLASH = 8,
    MS_AWB_CONTROL_HORIZON = 9,
    MS_AWB_CONTROL_NUM = 10,
} MS_WHITEBALCONTROLTYPE;

struct MS_CAM_WHITEBALCONTROLTYPE
{
    MS_WHITEBALCONTROLTYPE eWhiteBalControl;
};

typedef struct MS_CAM_WHITEBALCONTROLTYPE MS_CAM_WHITEBALCONTROLTYPE;

MS_S32 DrvAlgo_IF_IQ_SetMirrorFlip(IqCfgHandle hIq, MS_CAM_MIRRORFLIPTYPE *MirrorFlip);

MS_S32 DrvAlgo_IF_IQ_ForceTrigIQ(IqCfgHandle hIq, IQ_PARA_CODE mode, int block);

MS_S32 DrvAlgo_IF_ApiSet(MS_U32 nCtlID, AeHandle pAEHandle, AwbHandle pAWBHandle, AfHandle pAFHandle, IqCfgHandle pIQHandle, MS_U32 nSize, const void *pData);

MS_S32 DrvAlgo_IF_ApiGet(MS_U32 nCtlID, AeHandle pAEHandle, AwbHandle pAWBHandle, AfHandle pAFHandle, IqCfgHandle pIQHandle, MS_U32 nSize, const void *pData);

#endif
