#ifndef _ISP_3A_IF_H_
#define _ISP_3A_IF_H_

#include "sigma_isp_general.h"

typedef void *IqCfgHandle;

typedef void *AeHandle;

typedef void *AwbHandle;

typedef void *AfHandle;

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
} __attribute__((packed)) ISPHistX_t;

typedef struct
{
    MS_U16 u2IRHist[256];
} __attribute__((packed)) ISPHistIR_t;

typedef struct
{
    MS_U32 Size;
    char sensor_id[32];
    MS_U16 FNx10;
    MS_U16 shutter_min;
    MS_U16 sensor_gain_min;
    MS_U16 shutterHDRShort_min;
    MS_U16 sensor_gainHDRShort_min;
    MS_U16 shutterHDRMedium_min;
    MS_U16 sensor_gainHDRMedium_min;
    MS_U32 fps;
    MS_U32 shutter;
    MS_U32 shutter_step;
    MS_U32 shutterHDRShort_step;
    MS_U32 shutterHDRMedium_step;
    MS_U32 sensor_gain;
    MS_U32 isp_gain;
    MS_U32 isp_gain_max;
    MS_U32 shutter_max;
    MS_U32 sensor_gain_max;
    MS_U32 shutterHDRShort_max;
    MS_U32 sensor_gainHDRShort_max;
    MS_U32 shutterHDRMedium_max;
    MS_U32 sensor_gainHDRMedium_max;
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
    MS_U32 ShutterHDRMedium;
    MS_U32 SensorGainHDRMedium;
    MS_U32 IspGainHDRMedium;
    MS_U32 PreCurYx10;
    MS_U32 PreAvgYx10;
    MS_U32 PreCurY1x10;
    MS_U32 PreAvgY1x10;
    MS_U8 HDRMode;
    AEDEBUG_t *tAEDebug;
    MS_U32 CurFPS;
    ISPHistX_t *hist1_short;
    ISPHistX_t *hist2_short;
    MS_U32 nTotalStatsNum;
    MS_U32 nNextStatsOffset;
    MS_U32 u32SensorDelayValidStatsFrame;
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
    MS_U32 ShutterHDRMedium;
    MS_U32 SensorGainHDRMedium;
    MS_U32 IspGainHDRMedium;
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
    MS_U32 HdrRatio __attribute__((packed));
    MS_U32 HdrRatio1 __attribute__((packed));
} AeOutput_t;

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
    MS_U16 CurRgain;
    MS_U16 CurGgain;
    MS_U16 CurBgain;
    IspCropWin_t tCrop;
    IspAwbWin_t tBlock;
    IspAwbStatis_t *pAwbStatis;
    IspAwbStatis_t *pAwbStatisShort;
    AWBDEBUG_t *tAWBDebug;
    MS_U32 nTotalStatsNum;
    MS_U32 nNextStatsOffset;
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
    MS_U32 Change;
} AwbOutput_t;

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

AeHandle AeInit(ISP_DBGBUF_HANDLE CfgHandle, AeInitParam_t *init_param, AeInput_t *pInput, AeOutput_t *pOutput);
MS_S32 AeRelease(AeHandle Handle);
MS_S32 DoAe(AeHandle Handle, AeInput_t *pInput, AeOutput_t *pOutput);
MS_S32 AeInitParamConversion(AeHandle Handle, AeInitParam_t *init_param);
AwbHandle AwbInit(ISP_DBGBUF_HANDLE CfgHandle, AwbInput_t *pInput, AwbOutput_t *pOutput);
MS_S32 AwbRelease(AwbHandle Handle);
MS_S32 DoAwb(AwbHandle Handle, AwbInput_t *pInput, AwbOutput_t *pOutput);
AfHandle AfInit(ISP_DBGBUF_HANDLE CfgHandle, AfInitParam_t *init_param, AfInput_t *pInput, AfOutput_t *pOutput);
MS_S32 AfRelease(AfHandle Handle);
MS_S32 DoAf(AfHandle Handle, AfInput_t *pInput, AfOutput_t *pOutput);
MS_S32 DrvAlgo_IF_ApiSet(MS_U32 nCtlID, AeHandle pAEHandle, AwbHandle pAWBHandle, AfHandle pAFHandle,
                         IqCfgHandle pIQHandle, MS_U32 size, const void *pData);
MS_S32 DrvAlgo_IF_ApiGet(MS_U32 nCtlID, AeHandle pAEHandle, AwbHandle pAWBHandle, AfHandle pAFHandle,
                         IqCfgHandle pIQHandle, MS_U32 size, const void *pData);
int IspLoadIqCfg(ISP_DBGBUF_HANDLE *pHandle, void *pCfg, unsigned int Len);
void IspFreeIqCfg(ISP_DBGBUF_HANDLE *pHandle);

#endif
