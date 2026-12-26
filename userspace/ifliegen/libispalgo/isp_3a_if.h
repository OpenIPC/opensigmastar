#ifndef _ISP_3A_IF_H_
#define _ISP_3A_IF_H_


#include "ispalgo_types.h"
#include "sgs_isp_general.h"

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
    MS_U16 u2IRHist[256];
} __attribute__((packed)) ISPHistIR_t;

typedef struct
{
    MS_U32 Size;
    char sensor_id[32];
    MS_U16 FNx10;
    MS_U16 shutter_min[3];
    MS_U16 sensor_gain_min[3];
    MS_U32 fps;
    MS_U32 shutter;
    MS_U32 shutter_step[3];
    MS_U32 sensor_gain;
    MS_U32 isp_gain;
    MS_U32 isp_gain_max;
    MS_U32 shutter_max[3];
    MS_U32 sensor_gain_max[3];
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
    MS_U32 Shutter[3];
    MS_U32 SensorGain[3];
    MS_U32 IspGain[3];
    MS_U32 PreCurYx10;
    MS_U32 PreAvgYx10;
    MS_U32 PreCurY1x10;
    MS_U32 PreAvgY1x10;
    MS_U32 HDRMode;
    MS_U32 hdrCfgType;
    AEDEBUG_t *tAEDebug;
    MS_U32 CurFPS;
    ISPHistX_t *hist1_short;
    ISPHistX_t *hist2_short;
    MS_U32 nTotalStatsNum;
    MS_U32 nNextStatsOffset;
    MS_U32 u32SensorDelayValidStatsFrame;
    MS_U32 nDev;
    MS_U32 nCh;
} AeInput_t;

typedef struct
{
    MS_U32 Size;
    MS_U32 Change;
    MS_U32 Shutter[3];
    MS_U32 SensorGain[3];
    MS_U32 IspGain[3];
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
    MS_U32 HdrRatio[2] __attribute__((packed));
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
    MS_U32 nDev;
    MS_U32 nCh;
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
    MS_U32 nDev;
    MS_U32 nCh;
    AFDEBUG_t *tAFDebug;
} AfInput_t;

typedef struct
{
    MS_U32 Change_Motor;
    MS_U32 FocusPos;
} AfOutput_t;

typedef struct
{
    MS_U32 u4Ch0Shared : 4;
    MS_U32 u4Ch1Shared : 4;
    MS_U32 u4Ch2Shared : 4;
    MS_U32 u4Reseverd : 4;
} __attribute__((packed, aligned(2))) MS_SENSOR_SHARED_MAP_PARAM_t;

typedef struct
{
    MS_SENSOR_SHARED_MAP_PARAM_t strShutterSharedMap;
    MS_SENSOR_SHARED_MAP_PARAM_t strGainSharedMap;
} MS_SENSOR_SHARE_MODE_TYPE_t;

AeHandle AeInit(ISP_CFG_BUF_HANDLE CfgHandle, AeInitParam_t *init_param, AeInput_t *pInput, AeOutput_t *pOutput);
MS_S32 AeRelease(AeHandle Handle);
MS_S32 DoAe(AeHandle Handle, AeInput_t *pInput, AeOutput_t *pOutput);
MS_S32 AeInitParamConversion(AeHandle Handle, AeInitParam_t *init_param);
AwbHandle AwbInit(ISP_CFG_BUF_HANDLE CfgHandle, AwbInput_t *pInput, AwbOutput_t *pOutput);
MS_S32 AwbRelease(AwbHandle Handle);
MS_S32 DoAwb(AwbHandle Handle, AwbInput_t *pInput, AwbOutput_t *pOutput);
AfHandle AfInit(ISP_CFG_BUF_HANDLE CfgHandle, AfInitParam_t *init_param, AfInput_t *pInput, AfOutput_t *pOutput);
MS_S32 AfRelease(AfHandle Handle);
MS_S32 DoAf(AfHandle Handle, AfInput_t *pInput, AfOutput_t *pOutput);
MS_S32 ISP_3A_IF_ApiSet(MS_U32 nCtlID, AeHandle pAEHandle, AwbHandle pAWBHandle, AfHandle pAFHandle, MS_U32 size,
                        const void *pData);
MS_S32 ISP_3A_IF_ApiGet(MS_U32 nCtlID, AeHandle pAEHandle, AwbHandle pAWBHandle, AfHandle pAFHandle, MS_U32 size,
                        const void *pData);
int IQ_LOADER_IspLoadIqCfg(ISP_CFG_BUF_HANDLE *pHandle, void *pCfg, unsigned int Len);
void IQ_LOADER_IspFreeIqCfg(ISP_CFG_BUF_HANDLE *pHandle);

#endif
