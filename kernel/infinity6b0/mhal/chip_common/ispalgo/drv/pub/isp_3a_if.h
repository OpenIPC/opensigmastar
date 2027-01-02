#ifndef _MHAL_CHIP_COMMON_ISPALGO_DRV_PUB_ISP_3A_IF_H_
#define _MHAL_CHIP_COMMON_ISPALGO_DRV_PUB_ISP_3A_IF_H_

#include "../../../isp/common/drv_ms_isp_general.h"
#include "../../../isp/drv/pub/drv_isp_shadow.h"
#include "../../../ispmid/pub/libcamera_iq_struct.h"
#include "../../hal/infinity6b0/inc/camalgo/iq_apiset.h"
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
    int IQ_DEBUG_ENABLE_IQ;
    int IQ_DEBUG_LEVEL;
    int IQ_DEBUG_BLKID;
    int IQ_DEBUG_PARALEV;
    int IQ_DEBUG_INDSHOW;
    int IQ_DEBUG_TBLSCAL;
    int IQ_DEBUG_SETPROPEN;
    int IQ_DEBUG_ISOFIX;
    int IQ_DEBUG_ISOIND;
    int IQ_DEBUG_IQ_TRIGGER;
    int IQ_DEBUG_IQ_TRIGMOD;
    int IQ_DEBUG_AUTOIQ;
    int IQ_DEBUG_SKIPCFGVC;
    int IQ_DEBUG_APISHOW;
    int IQ_DEBUG_APIRESET;
    int IQ_DEBUG_SKIPML;
    int IQ_DEBUG_FEATURE_LEVEL;
    int IQ_DEBUG_DEFOG_ENABLE;
    int IQ_DEBUG_DEFOG_MODE;
    int IQ_DEBUG_DEFOG_AUTO_LEVEL;
    int IQ_DEBUG_DEFOG_MANUAL_LEVEL;
    int IQ_DEBUG_DRC_ENABLE;
    int IQ_DEBUG_DRC_WHITE_LEVEL;
    int IQ_DEBUG_DRC_BLACK_LEVEL;
    int IQ_DEBUG_DRC_ASYMMETRY;
    int IQ_DEBUG_DRC_BRIGNT_ENHANCE;
    int IQ_DEBUG_DRC_EMODE;
    int IQ_DEBUG_DRC_MANUAL_LEVEL;
    int IQ_DEBUG_DRC_AUTO_LEVEL;
    int IQ_DEBUG_LOCWDR_TblShow;
    short unsigned int IQ_DEBUG_LOCWDR_TblSmooth;
    int IQ_DEBUG_IRIDX_THRD_0;
    int IQ_DEBUG_IRIDX_THRD_1;
    int IQ_DEBUG_IRIDX_THRD_2;
    int IQ_DEBUG_IRIDX_THRD_3;
    int IQ_DEBUG_IRIDX_THRD_4;
    int IQ_DEBUG_NLM_MEMALLOC_EN;
    int IQ_DEBUG_HIST_MEMALLOC_EN;
} IQDEBUG_t;

typedef struct
{
    int AE_DEBUG_ENABLE_AE;
    int AE_DEBUG_LEVEL;
} AEDEBUG_t;

typedef struct
{
    int AWB_DEBUG_AWB_ENABLE;
    int AWB_DEBUG_MWB_ENABLE;
    int AWB_DEBUG_MWB_RGAIN;
    int AWB_DEBUG_MWB_BGAIN;
    int AWB_DEBUG_LEVEL;
} AWBDEBUG_t;

typedef struct
{
    unsigned char r;
    unsigned char g;
    unsigned char b;
    unsigned char y;
} ISPAESample_t;

typedef struct
{
    short unsigned int u2HistY[128];
} ISPHistX_t;

typedef struct
{
    short unsigned int u2IRHist[256];
} ISPHistIR_t;

typedef struct
{
    char sensor_id[32];
    short unsigned int FNx10;
    short unsigned int shutter_min;
    short unsigned int sensor_gain_min;
    short unsigned int shutterHDRShort_min;
    short unsigned int sensor_gainHDRShort_min;
    unsigned int Size;
    unsigned int fps;
    unsigned int shutter;
    unsigned int shutter_step;
    unsigned int shutterHDRShort_step;
    unsigned int sensor_gain;
    unsigned int isp_gain;
    unsigned int isp_gain_max;
    unsigned int shutter_max;
    unsigned int sensor_gain_max;
    unsigned int shutterHDRShort_max;
    unsigned int sensor_gainHDRShort_max;
} AeInitParam_t;

typedef struct
{
    unsigned int Size;
    ISPHistX_t *hist1;
    ISPHistX_t *hist2;
    ISPHistIR_t *histIR;
    unsigned int AvgBlkX;
    unsigned int AvgBlkY;
    ISPAESample_t *avgs;
    ISPAESample_t *avgs1;
    short unsigned int FNx10;
    unsigned int Shutter;
    unsigned int SensorGain;
    unsigned int IspGain;
    unsigned int ShutterHDR;
    unsigned int SensorGainHDR;
    unsigned int IspGainHDR;
    unsigned int PreCurYx10;
    unsigned int PreAvgYx10;
    unsigned int PreCurY1x10;
    unsigned int PreAvgY1x10;
    unsigned char HDRMode;
    AEDEBUG_t *tAEDebug;
    unsigned int CurFPS;
} AeInput_t;

typedef struct
{
    unsigned int Size;
    unsigned int Change;
    unsigned int Shutter;
    unsigned int SensorGain;
    unsigned int IspGain;
    unsigned int ShutterHDR;
    unsigned int SensorGainHDR;
    unsigned int IspGainHDR;
    int i4BVx16384;
    unsigned int CurYx10;
    unsigned int AvgYx10;
    unsigned int CurY1x10;
    unsigned int AvgY1x10;
    unsigned int SceneTargetx10;
    MS_CAM_BOOL IsStable;
    MS_CAM_BOOL IsReachBoundary;
    unsigned int AeHdr_Num_BV[17];
    unsigned int DebandFPS;
    short unsigned int FNx10;
    unsigned char HistMaxY;
    unsigned char Reserved;
    short unsigned int GMBlendRatio;
} AeOutput_t;

AeHandle AeInit(ISP_DBGBUF_HANDLE CfgHandle, AeInitParam_t *init_param, AeInput_t *input_param, AeOutput_t *output_param);

int AeRelease(AeHandle Handle);

int DoAe(AeHandle _handle, AeInput_t *input_param, AeOutput_t *output_param);

int AeInitParamConversion(AeHandle Handle, AeInitParam_t *init_param);

typedef struct
{
    unsigned int nSize;
    unsigned int nFrameCount;
    int nBV;
    int CurYx10;
    unsigned char nColorToGrayFlag;
    unsigned char nGrayToColorFlag;
    unsigned char HDRMode;
    short unsigned int InitRgain;
    short unsigned int InitGgain;
    short unsigned int InitBgain;
    IspCropWin_t tCrop;
    IspAwbWin_t tBlock;
    IspAwbStatis_t *pAwbStatis;
    IspAwbStatis_t *pAwbStatisShort;
    AWBDEBUG_t *tAWBDebug;
} AwbInput_t;

typedef struct
{
    unsigned int nSize;
    IspCropWin_t tCrop;
    IspAwbWin_t tBlock;
    IspAwbGain_t tGain;
    short unsigned int nColorTmp;
    MS_CAM_BOOL nMultiLS_CaliCCMUpdate;
    short unsigned int nMultiLS_CaliCCM[9];
} AwbOutput_t;

int DoAwb(AwbHandle _handle, AwbInput_t *input_param, AwbOutput_t *output_param);

AwbHandle AwbInit(ISP_DBGBUF_HANDLE CfgHandle, AwbInput_t *pInput, AwbOutput_t *pOutput);

int AwbRelease(AwbHandle Handle);

typedef struct
{
    short unsigned int dummy0;
    short unsigned int dummy1;
    short unsigned int dummy2;
    short unsigned int dummy3;
} IQNoiseEst_t;

typedef struct
{
    unsigned int acc;
    short unsigned int n;
    unsigned int rstracc;
    short unsigned int rstrn;
} IQWDRDefog_t;

typedef struct
{
    short unsigned int nalignGain[16];
} IQHDREst_t;

typedef enum
{
    IQ_MODE_NORMAL = 0,
    IQ_MODE_HDR = 1,
    IQ_MODE_HDR_EMBED = 2,
    IQ_MODE_RGBIR = 3,
    IQ_MODE_MAX = 4,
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
    unsigned int nSize;
    unsigned int nFrameCount;
    int nBV;
    unsigned int nIspGain;
    unsigned int nIspGainHDR;
    unsigned int nTotalGain;
    int nChipTemp;
    int nSensorTemp;
    unsigned int nColorTemp;
    unsigned int nAwbRx1024;
    unsigned int nAwbGx1024;
    unsigned int nAwbBx1024;
    unsigned int nWdrRatiox1024;
    unsigned int nIrindex;
    unsigned int nCropSizeW;
    unsigned int nCropSizeH;
    unsigned int nAvgBlkX;
    unsigned int nAvgBlkY;
    short unsigned int nDegree;
    short unsigned int nGMBlendRatio;
    IQMode_e nMode;
    ISPAESample_t *tAvgs;
    IQDEBUG_t *tIQDebug;
    ISP_HDR_STATS *pHdrStats;
    MS_CAM_BOOL nMultiLS_CaliCCMUpdate;
    short unsigned int nMultiLS_CaliCCM[9];
    IQNoiseEst_t *pNE0;
    IQWDRDefog_t *pDefog;
    IQHDREst_t *pHDRDyn;
} IqInput_t;

typedef struct
{
    DrvIspShd_t tIsp;
    DrvSclShd_t tScl;
    unsigned int : 32;
    unsigned int : 32;
    DrvMloadShd_t tMload;
    unsigned char nColorToGrayFlag;
    unsigned char nGrayToColorFlag;
    short unsigned int u16HDRExpRatio;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
} IqOutput_t;

int DoIq(IqCfgHandle pHandle, IqInput_t *input_param, IqOutput_t *output_param);

int DoIqPerFrame(IqCfgHandle pHandle, IqInput_t *input_param, IqOutput_t *output_param);

IqCfgHandle IqInit(ISP_DBGBUF_HANDLE pIqDbgBuf, IqInput_t *input_param, IqOutput_t *output_param);

int IqRelease(IqCfgHandle pHandle);

typedef struct
{
    AeInput_t ae;
    AwbInput_t awb;
    IqInput_t iq;
} IspAlgoInputHandle;

typedef struct
{
    short unsigned int u2BlkSize_x;
    short unsigned int u2BlkSize_y;
    short unsigned int u2BlkNum_x;
    short unsigned int u2BlkNum_y;
} MS_AE_WIN;

typedef struct
{
    short unsigned int u2BlkSize_x;
    short unsigned int u2BlkSize_y;
    short unsigned int u2BlkNum_x;
    short unsigned int u2BlkNum_y;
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

int DrvAlgo_IF_IQ_SetMirrorFlip(IqCfgHandle hIq, MS_CAM_MIRRORFLIPTYPE *MirrorFlip);

int DrvAlgo_IF_IQ_ForceTrigIQ(IqCfgHandle hIq, IQ_PARA_CODE mode, int block);

int DrvAlgo_IF_ApiSet(unsigned int nCtlID, AeHandle pAEHandle, AwbHandle pAWBHandle, AfHandle pAFHandle, IqCfgHandle pIQHandle, unsigned int nSize, const void *pData);

int DrvAlgo_IF_ApiGet(unsigned int nCtlID, AeHandle pAEHandle, AwbHandle pAWBHandle, AfHandle pAFHandle, IqCfgHandle pIQHandle, unsigned int nSize, const void *pData);

#endif
