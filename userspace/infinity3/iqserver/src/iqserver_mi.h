#ifndef _IQSERVER_MI_H_
#define _IQSERVER_MI_H_

/* The part of libmi.so (MI_VI, MI_VENC, MI_SYS) that iqserver uses. */

#include "mi_common.h"

typedef enum _PixelFormat_e {
	COLOR_FormatUnused = 0,
	COLOR_FormatYCbYCr = 1,
	COLOR_FormatMstarSensor16bitRaw = 2,
	COLOR_FormatMstarSensor16bitYC = 3,
	COLOR_FormatMstarSensor16bitSTS = 4,
	COLOR_FormatYUV420SemiPlanar = 5,
	COLOR_FormatYUV420Planar = 6,
	COLOR_Format16bitBGR565 = 7,
	COLOR_Format16bitARGB4444 = 8,
	COLOR_Format16bitARGB1555 = 9,
	COLOR_Format24bitRGB888 = 10,
	COLOR_Format32bitABGR8888 = 11,
	COLOR_FormatL8 = 12,
	COLOR_FormatMax = 13,
} PixelFormat_e;

typedef struct _VideoFrame_t {
	U8 *bufAddr;
	U32 bufLen;
	U64 pts;
	U32 data1;
	U32 data2;
	S32 reserve[1];
} VideoFrame_t;

typedef struct _VideoFrameInfo_t {
	VideoFrame_t vFrame;
	S32 reserve[1];
} VideoFrameInfo_t;

typedef struct _ViChnAttr_t {
	Size_t destSize;
	PixelFormat_e pixFormat;
	ChannelMode_e mode;
	void *privateData;
	S32 reserve[1];
} ViChnAttr_t;

typedef enum _VideoControlRateType {
	Video_ControlRateDisable = 0,
	Video_ControlRateVariable = 1,
	Video_ControlRateConstant = 2,
	Video_ControlRateConstantQP = 3,
} VideoControlRateType;

typedef struct _VencParamCbr_t {
	U32 gop;
	U32 statTime;
	U32 bitrate;
	U32 fluctuateLevel;
	U32 maxIQp;
	U32 minIQp;
	S32 IPQPDelta;
	U32 reserve[4];
} VencParamCbr_t;

typedef struct _VencParamVbr_t {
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

typedef struct _VencParamFixQp {
	U32 gop;
	U32 IQp;
	U32 PQp;
} VencParamFixQp;

typedef struct _VencRcParamEx_t {
	VideoControlRateType controlRate;
	union {
		VencParamCbr_t h264Cbr;
		VencParamVbr_t h264Vbr;
		VencParamFixQp h264FixQp;
		VencParamCbr_t h265Cbr;
		VencParamVbr_t h265Vbr;
		VencParamFixQp h265FixQp;
	} type;
	U32 rowQpDelta;
	void *rcParam;
	U32 rcVersion;
} VencRcParamEx_t;

typedef enum _VideoPlayLoadType_e {
	VIDEO_PLAYLOAD_H264 = 0,
	VIDEO_PLAYLOAD_H265 = 1,
	VIDEO_PLAYLOAD_MJPEG = 2,
	VIDEO_PLAYLOAD_JPEG = 3,
	VIDEO_PLAYLOAD_MAX = 0x7fffffff,
} VideoPlayLoadType_e;

typedef enum {
	PROFILE_BASELINE = 0,
	PROFILE_MAIN = 1,
	PROFILE_HIGH = 2,
} VencProfile_e;

typedef struct _VencAttrH264_t {
	VencProfile_e profile;
	S32 reserve[1];
} VencAttrH264_t;

typedef struct _VencAttrH265_t {
	VencProfile_e profile;
	S32 reserve[1];
} VencAttrH265_t;

typedef struct _VencAttrMjpeg_t {
	U32 qfactor;
	BOOL bSnap;
} VencAttrMjpeg_t;

typedef struct _VencAttrJpeg_t {
	U32 qfactor;
	S32 reserve[1];
} VencAttrJpeg_t;

typedef struct _VencAttr_t {
	VideoPlayLoadType_e enType;
	union {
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

typedef struct _VencChnAttr_t {
	VencAttr_t veAttr;
	VencRcParamEx_t rcAttr;
} VencChnAttr_t;

typedef enum _H264FrameType_e {
	H264_FRAME_TYPE_P = 0,
	H264_FRAME_TYPE_B = 1,
	H264_FRAME_TYPE_I = 2,
	H264_FRAME_TYPE_LTR_P = 3,
} H264FrameType_e;

typedef enum _H265FrameType_e {
	H265_FRAME_TYPE_P = 0,
	H265_FRAME_TYPE_B = 1,
	H265_FRAME_TYPE_I = 2,
	H265_FRAME_TYPE_LTR_P = 3,
} H265FrameType_e;

typedef struct _VencPack_t {
	U8 *addr;
	U32 len;
	U64 pts;
	union {
		H264FrameType_e h264FrameType;
		H265FrameType_e h265FrameType;
	};
	U32 offset;
} VencPack_t;

typedef struct _VencStream_t {
	VencPack_t pack;
	U32 data1;
	U32 data2;
	U32 disposeFlag;
	VideoPlayLoadType_e enType;
} VencStream_t;

typedef struct _VencFramerate_t {
	U32 dstFrmRate;
	U32 srcFrmRate;
	S32 reserve[1];
} VencFramerate_t;

typedef struct _VencParamJpeg_t {
	U32 qfactor;
	U8 YQt[64];
	U8 CQt[64];
	S32 reserve[1];
} VencParamJpeg_t;

MI_RET MI_VI_SetChnAttr(S32 chn, const ViChnAttr_t *pAttr);
MI_RET MI_VI_EnableChn(S32 chn);
MI_RET MI_VI_DisableChn(S32 chn);
MI_RET MI_VI_GetFrame(S32 chn, VideoFrameInfo_t *pFrame);
MI_RET MI_VI_ReleaseFrame(S32 chn, VideoFrameInfo_t *pFrame);
MI_RET MI_VI_SetSensorFrameRate(F32 fps);
MI_RET MI_VI_GetSensorFrameRate(F32 *pFps);
MI_RET MI_VI_SetDropFrameCount(U32 count);

MI_RET MI_VENC_CreateChn(S32 chn, const VencChnAttr_t *pAttr);
MI_RET MI_VENC_DestroyChn(S32 chn);
MI_RET MI_VENC_StartRecvPic(S32 chn);
MI_RET MI_VENC_StopRecvPic(S32 chn);
MI_RET MI_VENC_GetStream(S32 chn, VencStream_t *pStream, BOOL bBlock);
MI_RET MI_VENC_ReleaseStream(S32 chn, VencStream_t *pStream);
MI_RET MI_VENC_SetFrameRate(S32 chn, const VencFramerate_t *pParam);
MI_RET MI_VENC_GetFrameRate(S32 chn, VencFramerate_t *pParam);
MI_RET MI_VENC_SetResolution(S32 chn, const Size_t *pParam);
MI_RET MI_VENC_GetResolution(S32 chn, Size_t *pParam);
MI_RET MI_VENC_SetRcParamEx(S32 chn, const VencRcParamEx_t *pParam);
MI_RET MI_VENC_GetRcParamEx(S32 chn, VencRcParamEx_t *pParam);
MI_RET MI_VENC_SetJpegParam(S32 chn, const VencParamJpeg_t *pParam);
MI_RET MI_VENC_SetISPDebugInfo(S32 chn);

MI_RET MI_SYS_Bind(Chn_t *pSrc, Chn_t *pDest);
MI_RET MI_SYS_UnBind(Chn_t *pSrc, Chn_t *pDest);

#endif
