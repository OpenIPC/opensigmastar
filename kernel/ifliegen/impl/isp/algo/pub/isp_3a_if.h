#ifndef _ISP_3A_IF_H_
#define _ISP_3A_IF_H_

typedef struct IqStitchLpfParam_s IqStitchLpfParam_t;
typedef struct IqStitchLpfType_s IqStitchLpfType_t;

#include "drv_isp_shadow.h"
#include "isp_sys_datatype.h"
#include "ispalgo_types.h"
#include "mhal_common.h"
#include "mi_isp_hw_dep_datatype.h"
#include "sgs_isp_general.h"

typedef long long unsigned int MS_PHY;

typedef void *IqCfgHandle;

typedef void *StitchBufHandle;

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
    IspCropWin_t process;
    IspCropWin_t valid;
} ISPSplitBlk_t;

typedef struct
{
    MS_BOOL enable;
    MS_U8 rows;
    MS_U8 cols;
    MS_U32 originWidth;
    MS_U32 originHeight;
    ISPSplitBlk_t *blks;
} ISPSplitInfo_t;

typedef struct
{
    MS_U16 blkSadMin[12];
    MS_U32 sumNoiseMean[12];
    MS_U16 countNoiseMean[12];
    MS_U32 sumNoiseStd[12];
    MS_U16 countNoiseStd[12];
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
    MS_U16 nalignGain[32];
    MS_U16 dyn_ratio[32];
} IQHDREst_t;

typedef enum
{
    IQ_MODE_NORMAL = 0,
    IQ_MODE_HDR = 1,
    IQ_MODE_HDR_EMBED = 2,
    IQ_MODE_RGBIR = 3,
    IQ_MODE_YUV2BAYER = 4,
    IQ_MODE_YUV = 5,
    IQ_MODE_THERMAL_IR = 6,
    IQ_MODE_AIHDR = 7,
    IQ_MODE_MAX = 8,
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
    MS_U32 nAwbAvgBlkX;
    MS_U32 nAwbAvgBlkY;
    MS_U16 nDegree;
    MS_U16 nGMBlendRatio;
    MS_CAM_BOOL bIsUpdateHDRRatio;
    MS_U32 nPreHDRRatio[2];
    MS_U32 nCurHDRRatio[2];
    MS_CAM_BOOL n1stFrame;
    MS_CAM_BOOL nBayerIIREn;
    IQMode_e nMode;
    MI_ISP_AE_AVGS *tAvgs;
    MI_ISP_AWB_AVGS *pAwbStatis;
    ISPHistX_t *tHistStatis;
    MS_PHY phyDFTable;
    IQDEBUG_t *tIQDebug;
    ISP_HDR_STATS *pHdrStats;
    MS_CAM_BOOL nMultiLS_CaliCCMUpdate;
    MS_U16 nMultiLS_CaliCCM[9];
    IQNoiseEst_t *pNE0;
    IQWDRDefog_t *pDefog;
    IQHDREst_t *pHDRDyn;
    MS_U8 nInit;
    MS_S32 nAibnrMode;
    MS_U32 swap2Idx : 1;
    MS_BOOL bHdrDcgVsMode;
    MS_BOOL bHdrOnlyLongMode;
    MS_U8 sensorBit;
    MS_U16 eis_ofsx;
    MS_U16 eis_ofsy;
    MS_U16 aibnrOB;
    ISPSplitInfo_t splitInfo;
} IqInput_t;

typedef struct
{
    DrvIspShd_t tIsp __attribute__((aligned(4)));
    DrvSclShd_t tScl;
    DrvMloadShd_t tMload __attribute__((aligned(64)));
    MS_U8 nColorToGrayFlag;
    MS_U8 nGrayToColorFlag;
    MS_U32 u32HDRExpRatio[2];
    MS_U8 nISPPosition;
} __attribute__((aligned(64))) IqOutput_t;

typedef struct
{
    void *pBuf0;
    void *pBuf1;
} IqWdrStatisBuf_t;

typedef struct
{
    MS_U8 uTotalFrameNum;
    MS_U8 uFrameCntHori;
    MS_U8 uFrameCntVert;
    IqWdrStatisBuf_t stWdrBuf[16];
    StitchBufHandle pStitchHnd[16];
} IqStitchInput_t;

struct IqStitchLpfParam_s
{
    MS_U16 u16Coeff[4];
    MS_U8 u8EnCycleStitch;
    MS_U8 u8Reserved0[3];
    MS_U8 u8EnLPFBufMsg;
    MS_U8 u8EnInBufMsg;
    MS_U8 u8EnOutBufMsg;
    MS_U8 u8EnRefreshBuf0[16];
    MS_U8 u8EnRefreshBuf1[16];
    MS_U8 u8Reserved1[1];
};

typedef struct IqStitchLpfParam_s IqStitchLpfParam_t;

struct IqStitchLpfType_s
{
    MS_CAM_BOOL bEnable;
    IqStitchLpfParam_t stParam;
};

typedef struct IqStitchLpfType_s IqStitchLpfType_t;

MS_S32 DoIq(IqCfgHandle pHandle, IqInput_t *input_param, IqOutput_t *output_param);

MS_S32 DoIqPerFrame(IqCfgHandle pHandle, IqInput_t *input_param, IqOutput_t *output_param);

IqCfgHandle IqInit(ISP_CFG_BUF_HANDLE pIqDbgBuf, IqInput_t *input_param, IqOutput_t *output_param);

MS_S32 IqRelease(IqCfgHandle pHandle);

int IspAlgoReadIqBinH(void *pIqBuf, int nIqSize);

MS_S32 ISP_IQ_IF_SetMirrorFlip(IqCfgHandle hIq, ISP_RotType_e MirrorFlip);

MS_S32 ISP_IQ_IF_ForceTrigIQ(IqCfgHandle hIq, IQ_PARA_CODE mode, int block);

MS_S32 ISP_IQ_IF_ApiSet(MS_U32 nCtlID, IqCfgHandle pIQHandle, MS_U32 nSize, const void *pData);

MS_S32 ISP_IQ_IF_ApiGet(MS_U32 nCtlID, IqCfgHandle pIQHandle, MS_U32 nSize, const void *pData);

#endif
