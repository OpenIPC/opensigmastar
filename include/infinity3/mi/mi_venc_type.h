#ifndef __MI_VENC_TYPE_H__
#define __MI_VENC_TYPE_H__

#include "mi_video_type.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum _VideoControlRateType
{
    Video_ControlRateDisable,
    Video_ControlRateVariable,
    Video_ControlRateConstant,
    Video_ControlRateConstantQP,
} VideoControlRateType;

typedef struct _VencH264BitrateControl
{
    VideoControlRateType controlRate;
    U32 targetBitrate;
    U32 refQp;
    S32 reserve[1];
} VencH264BitrateControl_t;

typedef struct _VencH265BitrateControl
{
    VideoControlRateType controlRate;
    U32 targetBitrate;
    U32 refQp;
    S32 reserve[1];
} VencH265BitrateControl_t;

typedef struct _VencRcParam_t
{
    union
{
        VencH264BitrateControl_t attrH264RC;
        VencH265BitrateControl_t attrH265RC;
    };

    S32 reserve[1];
} VencRcParam_t;

typedef struct _VencParamCbr_t
{
    U32 gop;
    U32 statTime;
    U32 bitrate;
    U32 fluctuateLevel;
    U32 maxIQp;
    U32 minIQp;
    S32 IPQPDelta;
    U32 reserve[4];
} VencParamCbr_t;

typedef struct _VencParamVbr_t
{
    U32 gop;
    U32 statTime;
    U32 maxBitrate;
    U32 maxIQp;
    U32 minIQp;
    U32 maxPQp;
    U32 minPQp;
    S32 IPQPDelta;
    S32 changePos;
} VencParamVbr_t;

typedef struct _VencParamFixQp
{
    U32 gop;
    U32 IQp;
    U32 PQp;
} VencParamFixQp;

typedef struct _VencRcParamEx_t
{
    VideoControlRateType controlRate;
    union
{
        VencParamCbr_t h264Cbr;
        VencParamVbr_t h264Vbr;
        VencParamFixQp h264FixQp;
        VencParamCbr_t h265Cbr;
        VencParamVbr_t h265Vbr;
        VencParamFixQp h265FixQp;
    } type;
    U32 rowQpDelta;
    VOID *rcParam;
    U32 rcVersion;
} VencRcParamEx_t;

typedef enum _VideoPlayLoadType_e
{
    VIDEO_PLAYLOAD_H264,
    VIDEO_PLAYLOAD_H265,
    VIDEO_PLAYLOAD_MJPEG,
    VIDEO_PLAYLOAD_JPEG,
    VIDEO_PLAYLOAD_MAX = 0x7FFFFFFF,
} VideoPlayLoadType_e;

typedef enum
{
    PROFILE_BASELINE = 0,
    PROFILE_MAIN = 1,
    PROFILE_HIGH = 2,
} VencProfile_e;

typedef struct _VencAttrH264_t
{
    VencProfile_e profile;
    S32 reserve[1];
} VencAttrH264_t;

typedef struct _VencAttrH265_t
{
    VencProfile_e profile;
    S32 reserve[1];
} VencAttrH265_t;

typedef struct _VencAttrMjpeg_t
{
    U32 qfactor;
    BOOL bSnap;
} VencAttrMjpeg_t;

typedef struct _VencAttrJpeg_t
{
    U32 qfactor;
    S32 reserve[1];
} VencAttrJpeg_t;

typedef struct _VencAttr_t
{
    VideoPlayLoadType_e enType;
    union
{
        VencAttrH264_t attrH264;
        VencAttrH265_t attrH265;
        VencAttrMjpeg_t attrMjpeg;
        VencAttrJpeg_t attrJpeg;
    };

    U32 sourceWidth;
    U32 sourceHeight;
    PixelFormat_e srcPixFormat;
    U32 dstFrmRate;
    ChannelMode_e mode;
    S32 reserve[1];
} VencAttr_t;

typedef struct _VencChnAttr_t
{
    VencAttr_t veAttr;
    VencRcParamEx_t rcAttr;
} VencChnAttr_t;

typedef enum _H264FrameType_e
{
    H264_FRAME_TYPE_P,
    H264_FRAME_TYPE_B,
    H264_FRAME_TYPE_I,
    H264_FRAME_TYPE_LTR_P,
} H264FrameType_e;

typedef enum _H265FrameType_e
{
    H265_FRAME_TYPE_P,
    H265_FRAME_TYPE_B,
    H265_FRAME_TYPE_I,
    H265_FRAME_TYPE_LTR_P,
} H265FrameType_e;

typedef struct _VencPack_t
{
    U8 *addr;
    U32 len;
    U64 pts;
    union
{
        H264FrameType_e h264FrameType;
        H265FrameType_e h265FrameType;
    };
    U32 offset;
} VencPack_t;

typedef struct _VencStream_t
{
    VencPack_t pack;
    U32 data1;
    U32 data2;
    U32 disposeFlag;

    VideoPlayLoadType_e enType;
} VencStream_t;

typedef struct _VencRoi_t
{
    U32 idx;

    BOOL enable;
    S32 dqp;

    U32 mbX;
    U32 mbY;
    U32 mbW;
    U32 mbH;
} VencRoi_t;

typedef struct _VencFramerate_t
{
    U32 dstFrmRate;
    U32 srcFrmRate;
    S32 reserve[1];
} VencFramerate_t;

typedef struct _VencH264Dblk_t
{
    BOOL deblockFiterControl;
    U32 disableDeblockingFilterIdc;

    S32 sliceAlphaC0Offset;
    S32 sliceBetaOffset;
} VencH264Dblk_t;

typedef struct _VencH264Entropy_t
{
    BOOL entropyCodingCabac;
} VencH264Entropy_t;

typedef enum _VideoMotionVectorType
{
    Video_MotionVectorPixel,
    Video_MotionVectorHalfPel,
    Video_MotionVectorQuarterPel,
    Video_MotionVectorEighthPel,
} VideoMotionVectorType;

typedef struct _VencH264InterPred_t
{
    U32 dmvX;
    U32 dmvY;
    VideoMotionVectorType subpel;
    BOOL inter4x4PredEn;
    BOOL inter8x4PredEn;
    BOOL inter4x8PredEn;
    BOOL inter8x8PredEn;
    BOOL inter16x8PredEn;
    BOOL inter8x16PredEn;
    BOOL inter16x16PredEn;
    BOOL interSKIPPredEn;
} VencH264InterPred_t;

typedef struct _VencH264IntraPred_t
{
    BOOL constIpred;
} VencH264IntraPred_t;

typedef struct _VencH264SliceSplit_t
{
    U32 rows;
    U32 bits;
} VencH264SliceSplit_t;

typedef struct _VencH264Poc_t
{
    U32 pocType;
} VencH264Poc_t;

typedef struct _VencDisposable_t
{
    BOOL disposable;
} VencDisposable_t;

typedef struct _VencH265Dblk_t
{
    BOOL deblockingOverrideEnable;
    BOOL sliceDeblockingFilterDisabledFlag;
    S32 sliceTcOffsetDiv2;
    S32 sliceBetaOffsetDiv2;
} VencH265Dblk_t;

typedef struct _VencH265Sao_t
{
    BOOL saoEnable;
} VencH265Sao_t;

typedef struct _VencH265SliceSplit_t
{
    U32 rows;
    U32 bits;
} VencH265SliceSplit_t;

typedef struct _VencH265PredUnit_t
{
    U32 constrainedIntraPredFlag;
    U32 strongIntraSmoothingEnabledFlag;
} VencH265PredUnit_t;

typedef struct _VencH265Trans_t
{
    S32 cQpOffset;
} VencH265Trans_t;

typedef struct _VencH265Entropy_t
{
    U32 cabacInitFlag;
} VencH265Entropy_t;

typedef struct _VencGop_t
{
    U32 nPFrames;
} VencGop_t;

typedef struct _VencParamJpeg_t
{
    U32 qfactor;
    U8 YQt[64];
    U8 CQt[64];
    S32 reserve[1];
} VencParamJpeg_t;

typedef struct _VencColor2Grey_t
{
    BOOL color2Grey;
} VencColor2Grey_t;

typedef struct _VencVui_t
{
    BOOL vuiPresentFlag;
    U8 videoFormat;
    BOOL videoFullRangeFlag;
    BOOL timingInfoPresFlag;
} VencVui_t;

typedef struct _VencParamRefEx_t
{
    U32 base;
    U32 enhance;
    BOOL enablePred;
    BOOL virtualIEnable;
    U32 virtualIInterval;
    S32 virtualIQpDelta;
} VencParamRefEx_t;

typedef struct _VencParamRef_t
{
    U32 base;
    U32 enhance;
    U32 virtualIInterval;
    S32 virtualIQpDelta;
} VencParamRef_t;

typedef struct _VencParamLtr_t
{
    U32 base;
    U32 enhance;
    BOOL enablePred;
    BOOL virtualIEnable;
    U32 virtualIInterval;
    S32 virtualIQpDelta;
    S32 reserve[3];
} VencParamLtr_t;

typedef enum
{
    MI_JPE_BYPASS_MODE_DISABLE = 0,
    MI_JPE_BYPASS_MODE_ENABLE = 1,
    MI_JPE_BYPASS_MODE_SNAPSHOT = 2
} MI_JPE_BYPASS_MODE;

#ifdef __cplusplus
}
#endif

#endif
