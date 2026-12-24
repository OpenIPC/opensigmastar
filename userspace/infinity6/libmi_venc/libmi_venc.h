/*
 * Types, prototypes and globals of libmi_venc.so. Names and types are from a later
 * SigmaStar build of the library with debug information, corrected to this one.
 */
#ifndef LIBMI_VENC_H
#define LIBMI_VENC_H
#define HIDDEN __attribute__((visibility("hidden")))
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>
#include <pthread.h>
#include <time.h>
#include <dlfcn.h>
#include <stdbool.h>
#include <stdarg.h>
#include <sys/ioctl.h>
#include <sys/select.h>

struct MI_VENC_ChnAttr_s;
struct MI_VENC_CropCfg_s;
struct MI_VENC_ParamFrameLost_s;
struct MI_VENC_ParamH264Dblk_s;
struct MI_VENC_ParamH264Entropy_s;
struct MI_VENC_H264IdrPicIdCfg_s;
struct MI_VENC_ParamH264InterPred_s;
struct MI_VENC_ParamH264IntraPred_s;
struct MI_VENC_ParamH264SliceSplit_s;
struct MI_VENC_ParamH264Trans_s;
struct MI_VENC_ParamH264Vui_s;
struct MI_VENC_ParamH265Dblk_s;
struct MI_VENC_ParamH265InterPred_s;
struct MI_VENC_ParamH265IntraPred_s;
struct MI_VENC_ParamH265SliceSplit_s;
struct MI_VENC_ParamH265Trans_s;
struct MI_VENC_ParamH265Vui_s;
struct MI_VENC_ParamJpeg_s;
struct MI_VENC_ModParam_s;
struct MI_VENC_RcParam_s;
struct MI_VENC_ParamRef_s;
struct MI_VENC_RoiBgFrameRate_s;
struct MI_VENC_RoiCfg_s;
struct MI_VENC_Stream_s;
struct MI_VENC_SuperFrameCfg_s;
struct MI_VENC_ChnStat_s;
struct MI_VENC_RecvPicParam_s;
struct _MI_VENC_UsrChnInfo_s;
struct _MI_VENC_RingPoolInfo_s;
struct MI_VENC_CreateChn_s;
struct MI_VENC_Attr_s;
struct MI_VENC_AttrH264_s;
struct MI_VENC_AttrJpeg_s;
struct MI_VENC_AttrH265_s;
struct MI_VENC_RcAttr_s;
struct MI_VENC_AttrH264Cbr_s;
struct MI_VENC_AttrH264Vbr_s;
struct MI_VENC_AttrH264FixQp_s;
struct MI_VENC_AttrH264Abr_s;
struct MI_VENC_AttrH264Avbr_s;
struct MI_VENC_AttrMjpegCbr_s;
struct MI_VENC_AttrMjpegFixQp_s;
struct MI_VENC_AttrH265Cbr_s;
struct MI_VENC_AttrH265Vbr_s;
struct MI_VENC_AttrH265FixQp_s;
struct MI_VENC_AttrH265Avbr_s;
struct MI_VENC_EnableIdr_s;
struct MI_VENC_GetChnAttr_s;
struct MI_VENC_GetChnDevid_s;
struct MI_VENC_GetCrop_s;
struct MI_VENC_Rect_s;
struct MI_SYS_ChnPort_s;
struct MI_VENC_GetPollData_s;
struct MI_VENC_GetFrameLostStrategy_s;
struct MI_VENC_GetH264Dblk_s;
struct MI_VENC_GetH264Entropy_s;
struct MI_VENC_GetH264IdrPicId_s;
struct MI_VENC_GetH264InterPred_s;
struct MI_VENC_GetH264IntraPred_s;
struct MI_VENC_GetH264SliceSplit_s;
struct MI_VENC_GetH264Trans_s;
struct MI_VENC_GetH264Vui_s;
struct MI_VENC_ParamH264VuiAspectRatio_s;
struct MI_VENC_ParamH264VuiTimeInfo_s;
struct MI_VENC_ParamH264VuiVideoSignal_s;
struct MI_VENC_GetH265Dblk_s;
struct MI_VENC_GetH265InterPred_s;
struct MI_VENC_GetH265IntraPred_s;
struct MI_VENC_GetH265SliceSplit_s;
struct MI_VENC_GetH265Trans_s;
struct MI_VENC_GetH265Vui_s;
struct MI_VENC_ParamH265VuiAspectRatio_s;
struct MI_VENC_ParamH265VuiTimeInfo_s;
struct MI_VENC_ParamH265VuiVideoSignal_s;
struct MI_VENC_GetJpegParam_s;
struct MI_VENC_GetMaxStreamCnt_s;
struct MI_VENC_ParamModH265e_s;
struct MI_VENC_ParamModJpege_s;
struct MI_VENC_GetRcParam_s;
struct MI_VENC_ParamH264Cbr_s;
struct MI_VENC_ParamH264Vbr_s;
struct MI_VENC_ParamH264Avbr_s;
struct MI_VENC_ParamMjpegCbr_s;
struct MI_VENC_ParamH265Cbr_s;
struct MI_VENC_ParamH265Vbr_s;
struct MI_VENC_ParamH265Avbr_s;
struct MI_VENC_GetRcPriority_s;
struct MI_VENC_GetRefParam_s;
struct MI_VENC_GetRoiBgFrameRate_s;
struct MI_VENC_GetRoiCfg_s;
struct MI_VENC_RingPoolGetHeadRecord_s;
struct MI_VENC_GetStream_s;
struct MI_VENC_Pack_s;
struct MI_VENC_StreamInfoH264_s;
struct MI_VENC_StreamInfoJpeg_s;
struct MI_VENC_StreamInfoH265_s;
struct MI_VENC_ReleaseStream_s;
struct MI_VENC_RingPoolGetInfo_s;
struct MI_VENC_RingPoolGetHandle_s;
struct MI_VENC_GetSuperFrameCfg_s;
struct MI_VENC_InsertUserData_s;
struct MI_VENC_Query_s;
struct MI_VENC_RequestIdr_s;
struct MI_VENC_SetChnAttr_s;
struct MI_VENC_SetCrop_s;
struct MI_VENC_SetFrameLostStrategy_s;
struct MI_VENC_SetH264Dblk_s;
struct MI_VENC_SetH264Entropy_s;
struct MI_VENC_SetH264IdrPicId_s;
struct MI_VENC_SetH264InterPred_s;
struct MI_VENC_SetH264IntraPred_s;
struct MI_VENC_SetH264SliceSplit_s;
struct MI_VENC_SetH264Trans_s;
struct MI_VENC_SetH264Vui_s;
struct MI_VENC_SetH265Dblk_s;
struct MI_VENC_SetH265InterPred_s;
struct MI_VENC_SetH265IntraPred_s;
struct MI_VENC_SetH265SliceSplit_s;
struct MI_VENC_SetH265Trans_s;
struct MI_VENC_SetH265Vui_s;
struct MI_VENC_SetJpegParam_s;
struct MI_VENC_SetMaxStreamCnt_s;
struct MI_VENC_SetRcParam_s;
struct MI_VENC_SetRcPriority_s;
struct MI_VENC_SetRefParam_s;
struct MI_VENC_SetRoiBgFrameRate_s;
struct MI_VENC_SetRoiCfg_s;
struct MI_VENC_SetSuperFrameCfg_s;
struct MI_VENC_StartRecvPicEx_s;
union MI_VENC_DataType_s;
struct MI_VENC_PackInfo_s;

typedef int MI_S32;
typedef MI_S32 MI_VENC_CHN;
typedef struct MI_VENC_ChnAttr_s MI_VENC_ChnAttr_t;
typedef unsigned char MI_BOOL;
typedef unsigned int MI_U32;
typedef struct MI_VENC_CropCfg_s MI_VENC_CropCfg_t;
typedef struct MI_VENC_ParamFrameLost_s MI_VENC_ParamFrameLost_t;
typedef struct MI_VENC_ParamH264Dblk_s MI_VENC_ParamH264Dblk_t;
typedef struct MI_VENC_ParamH264Entropy_s MI_VENC_ParamH264Entropy_t;
typedef struct MI_VENC_H264IdrPicIdCfg_s MI_VENC_H264IdrPicIdCfg_t;
typedef struct MI_VENC_ParamH264InterPred_s MI_VENC_ParamH264InterPred_t;
typedef struct MI_VENC_ParamH264IntraPred_s MI_VENC_ParamH264IntraPred_t;
typedef struct MI_VENC_ParamH264SliceSplit_s MI_VENC_ParamH264SliceSplit_t;
typedef struct MI_VENC_ParamH264Trans_s MI_VENC_ParamH264Trans_t;
typedef struct MI_VENC_ParamH264Vui_s MI_VENC_ParamH264Vui_t;
typedef struct MI_VENC_ParamH265Dblk_s MI_VENC_ParamH265Dblk_t;
typedef struct MI_VENC_ParamH265InterPred_s MI_VENC_ParamH265InterPred_t;
typedef struct MI_VENC_ParamH265IntraPred_s MI_VENC_ParamH265IntraPred_t;
typedef struct MI_VENC_ParamH265SliceSplit_s MI_VENC_ParamH265SliceSplit_t;
typedef struct MI_VENC_ParamH265Trans_s MI_VENC_ParamH265Trans_t;
typedef struct MI_VENC_ParamH265Vui_s MI_VENC_ParamH265Vui_t;
typedef struct MI_VENC_ParamJpeg_s MI_VENC_ParamJpeg_t;
typedef struct MI_VENC_ModParam_s MI_VENC_ModParam_t;
typedef struct MI_VENC_RcParam_s MI_VENC_RcParam_t;
typedef enum {
	E_MI_VENC_RC_PRIORITY_BITRATE_FIRST = 1,
	E_MI_VENC_RC_PRIORITY_FRAMEBITS_FIRST = 2,
	E_MI_VENC_RC_PRIORITY_MAX = 3,
} MI_VENC_RcPriority_e;
typedef struct MI_VENC_ParamRef_s MI_VENC_ParamRef_t;
typedef struct MI_VENC_RoiBgFrameRate_s MI_VENC_RoiBgFrameRate_t;
typedef struct MI_VENC_RoiCfg_s MI_VENC_RoiCfg_t;
typedef struct MI_VENC_Stream_s MI_VENC_Stream_t;
typedef struct MI_VENC_SuperFrameCfg_s MI_VENC_SuperFrameCfg_t;
typedef unsigned char MI_U8;
typedef struct MI_VENC_ChnStat_s MI_VENC_ChnStat_t;
typedef struct MI_VENC_RecvPicParam_s MI_VENC_RecvPicParam_t;
typedef enum {
	E_MI_VENC_MODTYPE_VENC = 1,
	E_MI_VENC_MODTYPE_H264E = 2,
	E_MI_VENC_MODTYPE_H265E = 3,
	E_MI_VENC_MODTYPE_JPEGE = 4,
	E_MI_VENC_MODTYPE_MAX = 5,
} MI_VENC_ModType_e;
typedef unsigned long long MI_PHY;
typedef enum {
	MI_DBG_NONE = 0,
	MI_DBG_ERR = 1,
	MI_DBG_WRN = 2,
	MI_DBG_API = 3,
	MI_DBG_KMSG = 4,
	MI_DBG_INFO = 5,
	MI_DBG_DEBUG = 6,
	MI_DBG_TRACE = 7,
	MI_DBG_ALL = 8,
} MI_DBG_LEVEL_e;
typedef struct _MI_VENC_UsrChnInfo_s _MI_VENC_UsrChnInfo_t;
typedef struct _MI_VENC_RingPoolInfo_s _MI_VENC_RingPoolInfo_t;
typedef MI_S32 MI_HANDLE;
struct _MI_VENC_RingPoolInfo_s {
	MI_HANDLE hHandle;
	MI_S32 s32Fd;
	MI_PHY PA;
	void *VA;
	MI_U32 u32Size;
};
typedef unsigned int u32;
typedef struct {
	u32 nPriv[11];
} CamOsMutex_t;
_Static_assert(sizeof(CamOsMutex_t) == 44, "CamOsMutex_t");
struct _MI_VENC_UsrChnInfo_s {
	_MI_VENC_RingPoolInfo_t stRingPoolInfo;
	pthread_mutex_t stMutex;
};
typedef struct MI_VENC_CreateChn_s MI_VENC_CreateChn_t;
typedef struct MI_VENC_Attr_s MI_VENC_Attr_t;
typedef struct MI_VENC_AttrH264_s MI_VENC_AttrH264_t;
struct MI_VENC_AttrH264_s {
	MI_U32 u32MaxPicWidth;
	MI_U32 u32MaxPicHeight;
	MI_U32 u32BufSize;
	MI_U32 u32Profile;
	MI_BOOL bByFrame;
	MI_U32 u32PicWidth;
	MI_U32 u32PicHeight;
	MI_U32 u32BFrameNum;
	MI_U32 u32RefNum;
};
typedef struct MI_VENC_AttrJpeg_s MI_VENC_AttrJpeg_t;
struct MI_VENC_AttrJpeg_s {
	MI_U32 u32MaxPicWidth;
	MI_U32 u32MaxPicHeight;
	MI_U32 u32BufSize;
	MI_BOOL bByFrame;
	MI_U32 u32PicWidth;
	MI_U32 u32PicHeight;
	MI_BOOL bSupportDCF;
	MI_U32 u32RestartMakerPerRowCnt;
};
typedef struct MI_VENC_AttrH265_s MI_VENC_AttrH265_t;
struct MI_VENC_AttrH265_s {
	MI_U32 u32MaxPicWidth;
	MI_U32 u32MaxPicHeight;
	MI_U32 u32BufSize;
	MI_U32 u32Profile;
	MI_BOOL bByFrame;
	MI_U32 u32PicWidth;
	MI_U32 u32PicHeight;
	MI_U32 u32BFrameNum;
	MI_U32 u32RefNum;
};
struct MI_VENC_Attr_s {
	MI_VENC_ModType_e eType;
	union {
		MI_VENC_AttrH264_t stAttrH264e;
		MI_VENC_AttrJpeg_t stAttrJpeg;
		MI_VENC_AttrH265_t stAttrH265e;
	};
};
typedef struct MI_VENC_RcAttr_s MI_VENC_RcAttr_t;
typedef enum {
	E_MI_VENC_RC_MODE_H264CBR = 1,
	E_MI_VENC_RC_MODE_H264VBR = 2,
	E_MI_VENC_RC_MODE_H264ABR = 3,
	E_MI_VENC_RC_MODE_H264FIXQP = 4,
	E_MI_VENC_RC_MODE_H264AVBR = 5,
	E_MI_VENC_RC_MODE_MJPEGCBR = 6,
	E_MI_VENC_RC_MODE_MJPEGFIXQP = 7,
	E_MI_VENC_RC_MODE_H265CBR = 8,
	E_MI_VENC_RC_MODE_H265VBR = 9,
	E_MI_VENC_RC_MODE_H265FIXQP = 10,
	E_MI_VENC_RC_MODE_H265AVBR = 11,
	E_MI_VENC_RC_MODE_MAX = 12,
} MI_VENC_RcMode_e;
typedef struct MI_VENC_AttrH264Cbr_s MI_VENC_AttrH264Cbr_t;
struct MI_VENC_AttrH264Cbr_s {
	MI_U32 u32Gop;
	MI_U32 u32StatTime;
	MI_U32 u32SrcFrmRateNum;
	MI_U32 u32SrcFrmRateDen;
	MI_U32 u32BitRate;
	MI_U32 u32FluctuateLevel;
};
typedef struct MI_VENC_AttrH264Vbr_s MI_VENC_AttrH264Vbr_t;
struct MI_VENC_AttrH264Vbr_s {
	MI_U32 u32Gop;
	MI_U32 u32StatTime;
	MI_U32 u32SrcFrmRateNum;
	MI_U32 u32SrcFrmRateDen;
	MI_U32 u32MaxBitRate;
	MI_U32 u32MaxQp;
	MI_U32 u32MinQp;
};
typedef struct MI_VENC_AttrH264FixQp_s MI_VENC_AttrH264FixQp_t;
struct MI_VENC_AttrH264FixQp_s {
	MI_U32 u32Gop;
	MI_U32 u32SrcFrmRateNum;
	MI_U32 u32SrcFrmRateDen;
	MI_U32 u32IQp;
	MI_U32 u32PQp;
};
typedef struct MI_VENC_AttrH264Abr_s MI_VENC_AttrH264Abr_t;
struct MI_VENC_AttrH264Abr_s {
	MI_U32 u32Gop;
	MI_U32 u32StatTime;
	MI_U32 u32SrcFrmRateNum;
	MI_U32 u32SrcFrmRateDen;
	MI_U32 u32AvgBitRate;
	MI_U32 u32MaxBitRate;
};
typedef struct MI_VENC_AttrH264Avbr_s MI_VENC_AttrH264Avbr_t;
struct MI_VENC_AttrH264Avbr_s {
	MI_U32 u32Gop;
	MI_U32 u32StatTime;
	MI_U32 u32SrcFrmRateNum;
	MI_U32 u32SrcFrmRateDen;
	MI_U32 u32MaxBitRate;
	MI_U32 u32MaxQp;
	MI_U32 u32MinQp;
};
typedef struct MI_VENC_AttrMjpegCbr_s MI_VENC_AttrMjpegCbr_t;
struct MI_VENC_AttrMjpegCbr_s {
	MI_U32 u32BitRate;
	MI_U32 u32SrcFrmRateNum;
	MI_U32 u32SrcFrmRateDen;
};
typedef struct MI_VENC_AttrMjpegFixQp_s MI_VENC_AttrMjpegFixQp_t;
struct MI_VENC_AttrMjpegFixQp_s {
	MI_U32 u32SrcFrmRateNum;
	MI_U32 u32SrcFrmRateDen;
	MI_U32 u32Qfactor;
};
typedef struct MI_VENC_AttrH265Cbr_s MI_VENC_AttrH265Cbr_t;
struct MI_VENC_AttrH265Cbr_s {
	MI_U32 u32Gop;
	MI_U32 u32StatTime;
	MI_U32 u32SrcFrmRateNum;
	MI_U32 u32SrcFrmRateDen;
	MI_U32 u32BitRate;
	MI_U32 u32FluctuateLevel;
};
typedef struct MI_VENC_AttrH265Vbr_s MI_VENC_AttrH265Vbr_t;
struct MI_VENC_AttrH265Vbr_s {
	MI_U32 u32Gop;
	MI_U32 u32StatTime;
	MI_U32 u32SrcFrmRateNum;
	MI_U32 u32SrcFrmRateDen;
	MI_U32 u32MaxBitRate;
	MI_U32 u32MaxQp;
	MI_U32 u32MinQp;
};
typedef struct MI_VENC_AttrH265FixQp_s MI_VENC_AttrH265FixQp_t;
struct MI_VENC_AttrH265FixQp_s {
	MI_U32 u32Gop;
	MI_U32 u32SrcFrmRateNum;
	MI_U32 u32SrcFrmRateDen;
	MI_U32 u32IQp;
	MI_U32 u32PQp;
};
typedef struct MI_VENC_AttrH265Avbr_s MI_VENC_AttrH265Avbr_t;
struct MI_VENC_AttrH265Avbr_s {
	MI_U32 u32Gop;
	MI_U32 u32StatTime;
	MI_U32 u32SrcFrmRateNum;
	MI_U32 u32SrcFrmRateDen;
	MI_U32 u32MaxBitRate;
	MI_U32 u32MaxQp;
	MI_U32 u32MinQp;
};
struct MI_VENC_RcAttr_s {
	MI_VENC_RcMode_e eRcMode;
	union {
		MI_VENC_AttrH264Cbr_t stAttrH264Cbr;
		MI_VENC_AttrH264Vbr_t stAttrH264Vbr;
		MI_VENC_AttrH264FixQp_t stAttrH264FixQp;
		MI_VENC_AttrH264Abr_t stAttrH264Abr;
		MI_VENC_AttrH264Avbr_t stAttrH264Avbr;
		MI_VENC_AttrMjpegCbr_t stAttrMjpegCbr;
		MI_VENC_AttrMjpegFixQp_t stAttrMjpegFixQp;
		MI_VENC_AttrH265Cbr_t stAttrH265Cbr;
		MI_VENC_AttrH265Vbr_t stAttrH265Vbr;
		MI_VENC_AttrH265FixQp_t stAttrH265FixQp;
		MI_VENC_AttrH265Avbr_t stAttrH265Avbr;
	};
	void *pRcAttr;
};
struct MI_VENC_ChnAttr_s {
	MI_VENC_Attr_t stVeAttr;
	MI_VENC_RcAttr_t stRcAttr;
};
struct MI_VENC_CreateChn_s {
	MI_VENC_CHN VeChn;
	MI_VENC_ChnAttr_t stAttr;
};
typedef struct MI_VENC_EnableIdr_s MI_VENC_EnableIdr_t;
struct MI_VENC_EnableIdr_s {
	MI_VENC_CHN VeChn;
	MI_BOOL bEnableIdr;
};
typedef struct MI_VENC_GetChnAttr_s MI_VENC_GetChnAttr_t;
struct MI_VENC_GetChnAttr_s {
	MI_VENC_CHN VeChn;
	MI_VENC_ChnAttr_t stAttr;
};
typedef struct MI_VENC_GetChnDevid_s MI_VENC_GetChnDevid_t;
struct MI_VENC_GetChnDevid_s {
	MI_VENC_CHN VeChn;
	MI_U32 u32DevId;
};
typedef struct MI_VENC_GetCrop_s MI_VENC_GetCrop_t;
typedef struct MI_VENC_Rect_s MI_VENC_Rect_t;
struct MI_VENC_Rect_s {
	MI_U32 u32Left;
	MI_U32 u32Top;
	MI_U32 u32Width;
	MI_U32 u32Height;
};
struct MI_VENC_CropCfg_s {
	MI_BOOL bEnable;
	MI_VENC_Rect_t stRect;
};
struct MI_VENC_GetCrop_s {
	MI_VENC_CHN VeChn;
	MI_VENC_CropCfg_t stCropCfg;
};
typedef struct MI_SYS_ChnPort_s MI_SYS_ChnPort_t;
typedef enum {
	E_MI_MODULE_ID_IVE = 0,
	E_MI_MODULE_ID_VDF = 1,
	E_MI_MODULE_ID_VENC = 2,
	E_MI_MODULE_ID_RGN = 3,
	E_MI_MODULE_ID_AI = 4,
	E_MI_MODULE_ID_AO = 5,
	E_MI_MODULE_ID_VIF = 6,
	E_MI_MODULE_ID_VPE = 7,
	E_MI_MODULE_ID_VDEC = 8,
	E_MI_MODULE_ID_SYS = 9,
	E_MI_MODULE_ID_FB = 10,
	E_MI_MODULE_ID_HDMI = 11,
	E_MI_MODULE_ID_DIVP = 12,
	E_MI_MODULE_ID_GFX = 13,
	E_MI_MODULE_ID_VDISP = 14,
	E_MI_MODULE_ID_DISP = 15,
	E_MI_MODULE_ID_OS = 16,
	E_MI_MODULE_ID_IAE = 17,
	E_MI_MODULE_ID_MD = 18,
	E_MI_MODULE_ID_OD = 19,
	E_MI_MODULE_ID_SHADOW = 20,
	E_MI_MODULE_ID_WARP = 21,
	E_MI_MODULE_ID_UAC = 22,
	E_MI_MODULE_ID_LDC = 23,
	E_MI_MODULE_ID_SD = 24,
	E_MI_MODULE_ID_PANEL = 25,
	E_MI_MODULE_ID_CIPHER = 26,
	E_MI_MODULE_ID_SNR = 27,
	E_MI_MODULE_ID_WLAN = 28,
	E_MI_MODULE_ID_IPU = 29,
	E_MI_MODULE_ID_MIPITX = 30,
	E_MI_MODULE_ID_GYRO = 31,
	E_MI_MODULE_ID_MAX = 32,
} MI_ModuleId_e;
struct MI_SYS_ChnPort_s {
	MI_ModuleId_e eModId;
	MI_U32 u32DevId;
	MI_U32 u32ChnId;
	MI_U32 u32PortId;
};
typedef struct MI_VENC_GetPollData_s MI_VENC_GetPollData_t;
struct MI_VENC_GetPollData_s {
	MI_VENC_CHN VeChn;
	void *pPrivateData;
};
typedef struct MI_VENC_GetFrameLostStrategy_s MI_VENC_GetFrameLostStrategy_t;
typedef enum {
	E_MI_VENC_FRMLOST_NORMAL = 0,
	E_MI_VENC_FRMLOST_PSKIP = 1,
	E_MI_VENC_FRMLOST_MAX = 2,
} MI_VENC_FrameLostMode_e;
struct MI_VENC_ParamFrameLost_s {
	MI_BOOL bFrmLostOpen;
	MI_U32 u32FrmLostBpsThr;
	MI_VENC_FrameLostMode_e eFrmLostMode;
	MI_U32 u32EncFrmGaps;
};
struct MI_VENC_GetFrameLostStrategy_s {
	MI_VENC_CHN VeChn;
	MI_VENC_ParamFrameLost_t stFrmLostParam;
};
typedef struct MI_VENC_GetH264Dblk_s MI_VENC_GetH264Dblk_t;
struct MI_VENC_ParamH264Dblk_s {
	MI_U32 disable_deblocking_filter_idc;
	MI_S32 slice_alpha_c0_offset_div2;
	MI_S32 slice_beta_offset_div2;
};
struct MI_VENC_GetH264Dblk_s {
	MI_VENC_CHN VeChn;
	MI_VENC_ParamH264Dblk_t stH264Dblk;
};
typedef struct MI_VENC_GetH264Entropy_s MI_VENC_GetH264Entropy_t;
struct MI_VENC_ParamH264Entropy_s {
	MI_U32 u32EntropyEncModeI;
	MI_U32 u32EntropyEncModeP;
};
struct MI_VENC_GetH264Entropy_s {
	MI_VENC_CHN VeChn;
	MI_VENC_ParamH264Entropy_t stH264EntropyEnc;
};
typedef struct MI_VENC_GetH264IdrPicId_s MI_VENC_GetH264IdrPicId_t;
typedef enum {
	E_MI_VENC_H264E_IDR_PIC_ID_MODE_USR = 0,
} MI_VENC_H264eIdrPicIdMode_e;
struct MI_VENC_H264IdrPicIdCfg_s {
	MI_VENC_H264eIdrPicIdMode_e eH264eIdrPicIdMode;
	MI_U32 u32H264eIdrPicId;
};
struct MI_VENC_GetH264IdrPicId_s {
	MI_VENC_CHN VeChn;
	MI_VENC_H264IdrPicIdCfg_t stH264eIdrPicIdCfg;
};
typedef struct MI_VENC_GetH264InterPred_s MI_VENC_GetH264InterPred_t;
struct MI_VENC_ParamH264InterPred_s {
	MI_U32 u32HWSize;
	MI_U32 u32VWSize;
	MI_BOOL bInter16x16PredEn;
	MI_BOOL bInter16x8PredEn;
	MI_BOOL bInter8x16PredEn;
	MI_BOOL bInter8x8PredEn;
	MI_BOOL bInter8x4PredEn;
	MI_BOOL bInter4x8PredEn;
	MI_BOOL bInter4x4PredEn;
	MI_BOOL bExtedgeEn;
};
struct MI_VENC_GetH264InterPred_s {
	MI_VENC_CHN VeChn;
	MI_VENC_ParamH264InterPred_t stH264InterPred;
};
typedef struct MI_VENC_GetH264IntraPred_s MI_VENC_GetH264IntraPred_t;
struct MI_VENC_ParamH264IntraPred_s {
	MI_BOOL bIntra16x16PredEn;
	MI_BOOL bIntraNxNPredEn;
	MI_BOOL bConstrainedIntraPredFlag;
	MI_BOOL bIpcmEn;
	MI_U32 u32Intra16x16Penalty;
	MI_U32 u32Intra4x4Penalty;
	MI_BOOL bIntraPlanarPenalty;
};
struct MI_VENC_GetH264IntraPred_s {
	MI_VENC_CHN VeChn;
	MI_VENC_ParamH264IntraPred_t stH264IntraPred;
};
typedef struct MI_VENC_GetH264SliceSplit_s MI_VENC_GetH264SliceSplit_t;
struct MI_VENC_ParamH264SliceSplit_s {
	MI_BOOL bSplitEnable;
	MI_U32 u32SliceRowCount;
};
struct MI_VENC_GetH264SliceSplit_s {
	MI_VENC_CHN VeChn;
	MI_VENC_ParamH264SliceSplit_t stSliceSplit;
};
typedef struct MI_VENC_GetH264Trans_s MI_VENC_GetH264Trans_t;
struct MI_VENC_ParamH264Trans_s {
	MI_U32 u32IntraTransMode;
	MI_U32 u32InterTransMode;
	MI_S32 s32ChromaQpIndexOffset;
};
struct MI_VENC_GetH264Trans_s {
	MI_VENC_CHN VeChn;
	MI_VENC_ParamH264Trans_t stH264Trans;
};
typedef struct MI_VENC_GetH264Vui_s MI_VENC_GetH264Vui_t;
typedef struct MI_VENC_ParamH264VuiAspectRatio_s MI_VENC_ParamH264VuiAspectRatio_t;
typedef unsigned short MI_U16;
struct MI_VENC_ParamH264VuiAspectRatio_s {
	MI_U8 u8AspectRatioInfoPresentFlag;
	MI_U8 u8AspectRatioIdc;
	MI_U8 u8OverscanInfoPresentFlag;
	MI_U8 u8OverscanAppropriateFlag;
	MI_U16 u16SarWidth;
	MI_U16 u16SarHeight;
};
typedef struct MI_VENC_ParamH264VuiTimeInfo_s MI_VENC_ParamH264VuiTimeInfo_t;
struct MI_VENC_ParamH264VuiTimeInfo_s {
	MI_U8 u8TimingInfoPresentFlag;
	MI_U8 u8FixedFrameRateFlag;
	MI_U32 u32NumUnitsInTick;
	MI_U32 u32TimeScale;
};
typedef struct MI_VENC_ParamH264VuiVideoSignal_s MI_VENC_ParamH264VuiVideoSignal_t;
struct MI_VENC_ParamH264VuiVideoSignal_s {
	MI_U8 u8VideoSignalTypePresentFlag;
	MI_U8 u8VideoFormat;
	MI_U8 u8VideoFullRangeFlag;
	MI_U8 u8ColourDescriptionPresentFlag;
	MI_U8 u8ColourPrimaries;
	MI_U8 u8TransferCharacteristics;
	MI_U8 u8MatrixCoefficients;
};
struct MI_VENC_ParamH264Vui_s {
	MI_VENC_ParamH264VuiAspectRatio_t stVuiAspectRatio;
	MI_VENC_ParamH264VuiTimeInfo_t stVuiTimeInfo;
	MI_VENC_ParamH264VuiVideoSignal_t stVuiVideoSignal;
};
struct MI_VENC_GetH264Vui_s {
	MI_VENC_CHN VeChn;
	MI_VENC_ParamH264Vui_t stH264Vui;
};
typedef struct MI_VENC_GetH265Dblk_s MI_VENC_GetH265Dblk_t;
struct MI_VENC_ParamH265Dblk_s {
	MI_U32 disable_deblocking_filter_idc;
	MI_S32 slice_tc_offset_div2;
	MI_S32 slice_beta_offset_div2;
};
struct MI_VENC_GetH265Dblk_s {
	MI_VENC_CHN VeChn;
	MI_VENC_ParamH265Dblk_t stH265Dblk;
};
typedef struct MI_VENC_GetH265InterPred_s MI_VENC_GetH265InterPred_t;
struct MI_VENC_ParamH265InterPred_s {
	MI_U32 u32HWSize;
	MI_U32 u32VWSize;
	MI_BOOL bInter16x16PredEn;
	MI_BOOL bInter16x8PredEn;
	MI_BOOL bInter8x16PredEn;
	MI_BOOL bInter8x8PredEn;
	MI_BOOL bInter8x4PredEn;
	MI_BOOL bInter4x8PredEn;
	MI_BOOL bInter4x4PredEn;
	MI_U32 u32Inter32x32Penalty;
	MI_U32 u32Inter16x16Penalty;
	MI_U32 u32Inter8x8Penalty;
	MI_BOOL bExtedgeEn;
};
struct MI_VENC_GetH265InterPred_s {
	MI_VENC_CHN VeChn;
	MI_VENC_ParamH265InterPred_t stH265InterPred;
};
typedef struct MI_VENC_GetH265IntraPred_s MI_VENC_GetH265IntraPred_t;
struct MI_VENC_ParamH265IntraPred_s {
	MI_BOOL bIntra32x32PredEn;
	MI_BOOL bIntra16x16PredEn;
	MI_BOOL bIntra8x8PredEn;
	MI_BOOL bConstrainedIntraPredFlag;
	MI_U32 u32Intra32x32Penalty;
	MI_U32 u32Intra16x16Penalty;
	MI_U32 u32Intra8x8Penalty;
};
struct MI_VENC_GetH265IntraPred_s {
	MI_VENC_CHN VeChn;
	MI_VENC_ParamH265IntraPred_t stH265IntraPred;
};
typedef struct MI_VENC_GetH265SliceSplit_s MI_VENC_GetH265SliceSplit_t;
struct MI_VENC_ParamH265SliceSplit_s {
	MI_BOOL bSplitEnable;
	MI_U32 u32SliceRowCount;
};
struct MI_VENC_GetH265SliceSplit_s {
	MI_VENC_CHN VeChn;
	MI_VENC_ParamH265SliceSplit_t stSliceSplit;
};
typedef struct MI_VENC_GetH265Trans_s MI_VENC_GetH265Trans_t;
struct MI_VENC_ParamH265Trans_s {
	MI_U32 u32IntraTransMode;
	MI_U32 u32InterTransMode;
	MI_S32 s32ChromaQpIndexOffset;
};
struct MI_VENC_GetH265Trans_s {
	MI_VENC_CHN VeChn;
	MI_VENC_ParamH265Trans_t stH265Trans;
};
typedef struct MI_VENC_GetH265Vui_s MI_VENC_GetH265Vui_t;
typedef struct MI_VENC_ParamH265VuiAspectRatio_s MI_VENC_ParamH265VuiAspectRatio_t;
struct MI_VENC_ParamH265VuiAspectRatio_s {
	MI_U8 u8AspectRatioInfoPresentFlag;
	MI_U8 u8AspectRatioIdc;
	MI_U8 u8OverscanInfoPresentFlag;
	MI_U8 u8OverscanAppropriateFlag;
	MI_U16 u16SarWidth;
	MI_U16 u16SarHeight;
};
typedef struct MI_VENC_ParamH265VuiTimeInfo_s MI_VENC_ParamH265VuiTimeInfo_t;
struct MI_VENC_ParamH265VuiTimeInfo_s {
	MI_U8 u8TimingInfoPresentFlag;
	MI_U32 u32NumUnitsInTick;
	MI_U32 u32TimeScale;
};
typedef struct MI_VENC_ParamH265VuiVideoSignal_s MI_VENC_ParamH265VuiVideoSignal_t;
struct MI_VENC_ParamH265VuiVideoSignal_s {
	MI_U8 u8VideoSignalTypePresentFlag;
	MI_U8 u8VideoFormat;
	MI_U8 u8VideoFullRangeFlag;
	MI_U8 u8ColourDescriptionPresentFlag;
	MI_U8 u8ColourPrimaries;
	MI_U8 u8TransferCharacteristics;
	MI_U8 u8MatrixCoefficients;
};
struct MI_VENC_ParamH265Vui_s {
	MI_VENC_ParamH265VuiAspectRatio_t stVuiAspectRatio;
	MI_VENC_ParamH265VuiTimeInfo_t stVuiTimeInfo;
	MI_VENC_ParamH265VuiVideoSignal_t stVuiVideoSignal;
};
struct MI_VENC_GetH265Vui_s {
	MI_VENC_CHN VeChn;
	MI_VENC_ParamH265Vui_t stH265Vui;
};
typedef struct MI_VENC_GetJpegParam_s MI_VENC_GetJpegParam_t;
struct MI_VENC_ParamJpeg_s {
	MI_U32 u32Qfactor;
	MI_U8 au8YQt[64];
	MI_U8 au8CbCrQt[64];
	MI_U32 u32McuPerEcs;
};
struct MI_VENC_GetJpegParam_s {
	MI_VENC_CHN VeChn;
	MI_VENC_ParamJpeg_t stParamJpeg;
};
typedef struct MI_VENC_GetMaxStreamCnt_s MI_VENC_GetMaxStreamCnt_t;
struct MI_VENC_GetMaxStreamCnt_s {
	MI_VENC_CHN VeChn;
	MI_U32 u32MaxStrmCnt;
};
typedef struct MI_VENC_ParamModH265e_s MI_VENC_ParamModH265e_t;
struct MI_VENC_ParamModH265e_s {
	MI_U32 u32OneStreamBuffer;
	MI_U32 u32H265eMiniBufMode;
};
typedef struct MI_VENC_ParamModJpege_s MI_VENC_ParamModJpege_t;
struct MI_VENC_ParamModJpege_s {
	MI_U32 u32OneStreamBuffer;
	MI_U32 u32JpegeMiniBufMode;
};
struct MI_VENC_ModParam_s {
	MI_VENC_ModType_e eVencModType;
	union {
		MI_VENC_ParamModH265e_t stH265eModParam;
		MI_VENC_ParamModJpege_t stJpegeModParam;
	};
};
typedef struct MI_VENC_GetRcParam_s MI_VENC_GetRcParam_t;
typedef struct MI_VENC_ParamH264Cbr_s MI_VENC_ParamH264Cbr_t;
struct MI_VENC_ParamH264Cbr_s {
	MI_U32 u32MaxQp;
	MI_U32 u32MinQp;
	MI_S32 s32IPQPDelta;
	MI_U32 u32MaxIQp;
	MI_U32 u32MinIQp;
	MI_U32 u32MaxIPProp;
};
typedef struct MI_VENC_ParamH264Vbr_s MI_VENC_ParamH264Vbr_t;
struct MI_VENC_ParamH264Vbr_s {
	MI_S32 s32IPQPDelta;
	MI_S32 s32ChangePos;
	MI_U32 u32MaxIQp;
	MI_U32 u32MinIQp;
	MI_U32 u32MaxIPProp;
};
typedef struct MI_VENC_ParamH264Avbr_s MI_VENC_ParamH264Avbr_t;
struct MI_VENC_ParamH264Avbr_s {
	MI_S32 s32IPQPDelta;
	MI_S32 s32ChangePos;
	MI_U32 u32MinIQp;
	MI_U32 u32MaxIPProp;
	MI_U32 u32MaxIQp;
	MI_U32 u32MaxISize;
	MI_U32 u32MaxPSize;
	MI_U32 u32MinStillPercent;
	MI_U32 u32MaxStillQp;
	MI_U32 u32MotionSensitivity;
};
typedef struct MI_VENC_ParamMjpegCbr_s MI_VENC_ParamMjpegCbr_t;
struct MI_VENC_ParamMjpegCbr_s {
	MI_U32 u32MaxQfactor;
	MI_U32 u32MinQfactor;
};
typedef struct MI_VENC_ParamH265Cbr_s MI_VENC_ParamH265Cbr_t;
struct MI_VENC_ParamH265Cbr_s {
	MI_U32 u32MaxQp;
	MI_U32 u32MinQp;
	MI_S32 s32IPQPDelta;
	MI_U32 u32MaxIQp;
	MI_U32 u32MinIQp;
	MI_U32 u32MaxIPProp;
};
typedef struct MI_VENC_ParamH265Vbr_s MI_VENC_ParamH265Vbr_t;
struct MI_VENC_ParamH265Vbr_s {
	MI_S32 s32IPQPDelta;
	MI_S32 s32ChangePos;
	MI_U32 u32MaxIQp;
	MI_U32 u32MinIQp;
	MI_U32 u32MaxIPProp;
};
typedef struct MI_VENC_ParamH265Avbr_s MI_VENC_ParamH265Avbr_t;
struct MI_VENC_ParamH265Avbr_s {
	MI_S32 s32IPQPDelta;
	MI_S32 s32ChangePos;
	MI_U32 u32MinIQp;
	MI_U32 u32MaxIPProp;
	MI_U32 u32MaxIQp;
	MI_U32 u32MaxISize;
	MI_U32 u32MaxPSize;
	MI_U32 u32MinStillPercent;
	MI_U32 u32MaxStillQp;
	MI_U32 u32MotionSensitivity;
};
struct MI_VENC_RcParam_s {
	MI_U32 au32ThrdI[1];
	MI_U32 au32ThrdP[1];
	MI_U32 u32RowQpDelta;
	union {
		MI_VENC_ParamH264Cbr_t stParamH264Cbr;
		MI_VENC_ParamH264Vbr_t stParamH264VBR;
		MI_VENC_ParamMjpegCbr_t stParamMjpegCbr;
		MI_VENC_ParamH265Cbr_t stParamH265Cbr;
		MI_VENC_ParamH265Vbr_t stParamH265Vbr;
	};
	void *pRcParam;
};
struct MI_VENC_GetRcParam_s {
	MI_VENC_CHN VeChn;
	MI_VENC_RcParam_t stRcParam;
};
typedef struct MI_VENC_GetRcPriority_s MI_VENC_GetRcPriority_t;
struct MI_VENC_GetRcPriority_s {
	MI_VENC_CHN VeChn;
	MI_VENC_RcPriority_e eRcPriority;
};
typedef struct MI_VENC_GetRefParam_s MI_VENC_GetRefParam_t;
struct MI_VENC_ParamRef_s {
	MI_U32 u32Base;
	MI_U32 u32Enhance;
	MI_BOOL bEnablePred;
};
struct MI_VENC_GetRefParam_s {
	MI_VENC_CHN VeChn;
	MI_VENC_ParamRef_t stRefParam;
};
typedef struct MI_VENC_GetRoiBgFrameRate_s MI_VENC_GetRoiBgFrameRate_t;
struct MI_VENC_RoiBgFrameRate_s {
	MI_S32 s32SrcFrmRate;
	MI_S32 s32DstFrmRate;
};
struct MI_VENC_GetRoiBgFrameRate_s {
	MI_VENC_CHN VeChn;
	MI_VENC_RoiBgFrameRate_t stRoiBgFrmRate;
};
typedef struct MI_VENC_GetRoiCfg_s MI_VENC_GetRoiCfg_t;
struct MI_VENC_RoiCfg_s {
	MI_U32 u32Index;
	MI_BOOL bEnable;
	MI_BOOL bAbsQp;
	MI_S32 s32Qp;
	MI_VENC_Rect_t stRect;
};
struct MI_VENC_GetRoiCfg_s {
	MI_VENC_CHN VeChn;
	MI_U32 u32Index;
	MI_VENC_RoiCfg_t stVencRoiCfg;
};
typedef struct MI_VENC_RingPoolGetHeadRecord_s MI_VENC_RingPoolGetHeadRecord_t;
typedef unsigned long long MI_U64;
struct MI_VENC_RingPoolGetHeadRecord_s {
	MI_HANDLE hHandle;
	MI_U64 u64ExtFlags;
	MI_U64 u64Pts;
	MI_U64 u64SeqNum;
	MI_U64 bEndOfStream;
	MI_U64 PA;
	MI_U32 u32Length;
	MI_U32 u32MaxMsToWait;
};
typedef struct MI_VENC_GetStream_s MI_VENC_GetStream_t;
typedef struct MI_VENC_Pack_s MI_VENC_Pack_t;
typedef MI_S32 MI_SYS_BUF_HANDLE;
typedef struct MI_VENC_StreamInfoH264_s MI_VENC_StreamInfoH264_t;
typedef enum {
	E_MI_VENC_H264E_REFSLICE_FOR_1X = 1,
	E_MI_VENC_H264E_REFSLICE_FOR_2X = 2,
	E_MI_VENC_H264E_REFSLICE_FOR_4X = 3,
	E_MI_VENC_H264E_REFSLICE_FOR_MAX = 5,
} MI_VENC_H264eRefSliceType_e;
typedef enum {
	E_MI_VENC_BASE_IDR = 0,
	E_MI_VENC_BASE_P_REFTOIDR = 1,
	E_MI_VENC_BASE_P_REFBYBASE = 2,
	E_MI_VENC_BASE_P_REFBYENHANCE = 3,
	E_MI_VENC_ENHANCE_P_REFBYENHANCE = 4,
	E_MI_VENC_ENHANCE_P_NOTFORREF = 5,
	E_MI_VENC_REF_TYPE_MAX = 6,
} MI_VENC_H264eRefType_e;
struct MI_VENC_StreamInfoH264_s {
	MI_U32 u32PicBytesNum;
	MI_U32 u32PSkipMbNum;
	MI_U32 u32IpcmMbNum;
	MI_U32 u32Inter16x8MbNum;
	MI_U32 u32Inter16x16MbNum;
	MI_U32 u32Inter8x16MbNum;
	MI_U32 u32Inter8x8MbNum;
	MI_U32 u32Intra16MbNum;
	MI_U32 u32Intra8MbNum;
	MI_U32 u32Intra4MbNum;
	MI_VENC_H264eRefSliceType_e eRefSliceType;
	MI_VENC_H264eRefType_e eRefType;
	MI_U32 u32UpdateAttrCnt;
	MI_U32 u32StartQp;
};
typedef struct MI_VENC_StreamInfoJpeg_s MI_VENC_StreamInfoJpeg_t;
struct MI_VENC_StreamInfoJpeg_s {
	MI_U32 u32PicBytesNum;
	MI_U32 u32UpdateAttrCnt;
	MI_U32 u32Qfactor;
};
typedef struct MI_VENC_StreamInfoH265_s MI_VENC_StreamInfoH265_t;
typedef MI_VENC_H264eRefType_e MI_VENC_H265eRefType_e;
struct MI_VENC_StreamInfoH265_s {
	MI_U32 u32PicBytesNum;
	MI_U32 u32Inter64x64CuNum;
	MI_U32 u32Inter32x32CuNum;
	MI_U32 u32Inter16x16CuNum;
	MI_U32 u32Inter8x8CuNum;
	MI_U32 u32Intra32x32CuNum;
	MI_U32 u32Intra16x16CuNum;
	MI_U32 u32Intra8x8CuNum;
	MI_U32 u32Intra4x4CuNum;
	MI_VENC_H265eRefType_e eRefType;
	MI_U32 u32UpdateAttrCnt;
	MI_U32 u32StartQp;
};
struct MI_VENC_Stream_s {
	MI_VENC_Pack_t *pstPack;
	MI_U32 u32PackCount;
	MI_U32 u32Seq;
	MI_SYS_BUF_HANDLE hMiSys;
	union {
		MI_VENC_StreamInfoH264_t stH264Info;
		MI_VENC_StreamInfoJpeg_t stJpegInfo;
		MI_VENC_StreamInfoH265_t stH265Info;
	};
};
struct MI_VENC_GetStream_s {
	MI_VENC_CHN VeChn;
	MI_VENC_Stream_t stStream;
	MI_S32 s32MilliSec;
};
typedef struct MI_VENC_ReleaseStream_s MI_VENC_ReleaseStream_t;
struct MI_VENC_ReleaseStream_s {
	MI_VENC_CHN VeChn;
	MI_VENC_Stream_t stStream;
};
typedef struct MI_VENC_RingPoolGetInfo_s MI_VENC_RingPoolGetInfo_t;
struct MI_VENC_RingPoolGetInfo_s {
	MI_HANDLE hHandle;
	MI_U64 PA;
	MI_U32 u32Length;
};
typedef struct MI_VENC_RingPoolGetHandle_s MI_VENC_RingPoolGetHandle_t;
struct MI_VENC_RingPoolGetHandle_s {
	MI_U32 u32ChnId;
	MI_HANDLE hHandle;
};
typedef struct MI_VENC_GetSuperFrameCfg_s MI_VENC_GetSuperFrameCfg_t;
typedef enum {
	E_MI_VENC_SUPERFRM_NONE = 0,
	E_MI_VENC_SUPERFRM_DISCARD = 1,
	E_MI_VENC_SUPERFRM_REENCODE = 2,
	E_MI_VENC_SUPERFRM_MAX = 3,
} MI_VENC_SuperFrmMode_e;
struct MI_VENC_SuperFrameCfg_s {
	MI_VENC_SuperFrmMode_e eSuperFrmMode;
	MI_U32 u32SuperIFrmBitsThr;
	MI_U32 u32SuperPFrmBitsThr;
	MI_U32 u32SuperBFrmBitsThr;
};
struct MI_VENC_GetSuperFrameCfg_s {
	MI_VENC_CHN VeChn;
	MI_VENC_SuperFrameCfg_t stSuperFrmParam;
};
typedef struct MI_VENC_InsertUserData_s MI_VENC_InsertUserData_t;
struct MI_VENC_InsertUserData_s {
	MI_VENC_CHN VeChn;
	MI_U8 *u8Data;
	MI_U32 u32Len;
};
typedef struct MI_VENC_Query_s MI_VENC_Query_t;
struct MI_VENC_ChnStat_s {
	MI_U32 u32LeftPics;
	MI_U32 u32LeftStreamBytes;
	MI_U32 u32LeftStreamFrames;
	MI_U32 u32LeftStreamMillisec;
	MI_U32 u32CurPacks;
	MI_U32 u32LeftRecvPics;
	MI_U32 u32LeftEncPics;
	MI_U32 u32FrmRateNum;
	MI_U32 u32FrmRateDen;
	MI_U32 u32BitRate;
};
struct MI_VENC_Query_s {
	MI_VENC_CHN VeChn;
	MI_VENC_ChnStat_t stStat;
};
typedef struct MI_VENC_RequestIdr_s MI_VENC_RequestIdr_t;
struct MI_VENC_RequestIdr_s {
	MI_VENC_CHN VeChn;
	MI_BOOL bInstant;
};
typedef struct MI_VENC_SetChnAttr_s MI_VENC_SetChnAttr_t;
struct MI_VENC_SetChnAttr_s {
	MI_VENC_CHN VeChn;
	MI_VENC_ChnAttr_t stAttr;
};
typedef struct MI_VENC_SetCrop_s MI_VENC_SetCrop_t;
struct MI_VENC_SetCrop_s {
	MI_VENC_CHN VeChn;
	MI_VENC_CropCfg_t stCropCfg;
};
typedef struct MI_VENC_SetFrameLostStrategy_s MI_VENC_SetFrameLostStrategy_t;
struct MI_VENC_SetFrameLostStrategy_s {
	MI_VENC_CHN VeChn;
	MI_VENC_ParamFrameLost_t stFrmLostParam;
};
typedef struct MI_VENC_SetH264Dblk_s MI_VENC_SetH264Dblk_t;
struct MI_VENC_SetH264Dblk_s {
	MI_VENC_CHN VeChn;
	MI_VENC_ParamH264Dblk_t stH264Dblk;
};
typedef struct MI_VENC_SetH264Entropy_s MI_VENC_SetH264Entropy_t;
struct MI_VENC_SetH264Entropy_s {
	MI_VENC_CHN VeChn;
	MI_VENC_ParamH264Entropy_t stH264EntropyEnc;
};
typedef struct MI_VENC_SetH264IdrPicId_s MI_VENC_SetH264IdrPicId_t;
struct MI_VENC_SetH264IdrPicId_s {
	MI_VENC_CHN VeChn;
	MI_VENC_H264IdrPicIdCfg_t stH264eIdrPicIdCfg;
};
typedef struct MI_VENC_SetH264InterPred_s MI_VENC_SetH264InterPred_t;
struct MI_VENC_SetH264InterPred_s {
	MI_VENC_CHN VeChn;
	MI_VENC_ParamH264InterPred_t stH264InterPred;
};
typedef struct MI_VENC_SetH264IntraPred_s MI_VENC_SetH264IntraPred_t;
struct MI_VENC_SetH264IntraPred_s {
	MI_VENC_CHN VeChn;
	MI_VENC_ParamH264IntraPred_t stH264IntraPred;
};
typedef struct MI_VENC_SetH264SliceSplit_s MI_VENC_SetH264SliceSplit_t;
struct MI_VENC_SetH264SliceSplit_s {
	MI_VENC_CHN VeChn;
	MI_VENC_ParamH264SliceSplit_t stSliceSplit;
};
typedef struct MI_VENC_SetH264Trans_s MI_VENC_SetH264Trans_t;
struct MI_VENC_SetH264Trans_s {
	MI_VENC_CHN VeChn;
	MI_VENC_ParamH264Trans_t stH264Trans;
};
typedef struct MI_VENC_SetH264Vui_s MI_VENC_SetH264Vui_t;
struct MI_VENC_SetH264Vui_s {
	MI_VENC_CHN VeChn;
	MI_VENC_ParamH264Vui_t stH264Vui;
};
typedef struct MI_VENC_SetH265Dblk_s MI_VENC_SetH265Dblk_t;
struct MI_VENC_SetH265Dblk_s {
	MI_VENC_CHN VeChn;
	MI_VENC_ParamH265Dblk_t stH265Dblk;
};
typedef struct MI_VENC_SetH265InterPred_s MI_VENC_SetH265InterPred_t;
struct MI_VENC_SetH265InterPred_s {
	MI_VENC_CHN VeChn;
	MI_VENC_ParamH265InterPred_t stH265InterPred;
};
typedef struct MI_VENC_SetH265IntraPred_s MI_VENC_SetH265IntraPred_t;
struct MI_VENC_SetH265IntraPred_s {
	MI_VENC_CHN VeChn;
	MI_VENC_ParamH265IntraPred_t stH265IntraPred;
};
typedef struct MI_VENC_SetH265SliceSplit_s MI_VENC_SetH265SliceSplit_t;
struct MI_VENC_SetH265SliceSplit_s {
	MI_VENC_CHN VeChn;
	MI_VENC_ParamH265SliceSplit_t stSliceSplit;
};
typedef struct MI_VENC_SetH265Trans_s MI_VENC_SetH265Trans_t;
struct MI_VENC_SetH265Trans_s {
	MI_VENC_CHN VeChn;
	MI_VENC_ParamH265Trans_t stH265Trans;
};
typedef struct MI_VENC_SetH265Vui_s MI_VENC_SetH265Vui_t;
struct MI_VENC_SetH265Vui_s {
	MI_VENC_CHN VeChn;
	MI_VENC_ParamH265Vui_t stH265Vui;
};
typedef struct MI_VENC_SetJpegParam_s MI_VENC_SetJpegParam_t;
struct MI_VENC_SetJpegParam_s {
	MI_VENC_CHN VeChn;
	MI_VENC_ParamJpeg_t stParamJpeg;
};
typedef struct MI_VENC_SetMaxStreamCnt_s MI_VENC_SetMaxStreamCnt_t;
struct MI_VENC_SetMaxStreamCnt_s {
	MI_VENC_CHN VeChn;
	MI_U32 u32MaxStrmCnt;
};
typedef struct MI_VENC_SetRcParam_s MI_VENC_SetRcParam_t;
struct MI_VENC_SetRcParam_s {
	MI_VENC_CHN VeChn;
	MI_VENC_RcParam_t stRcParam;
};
typedef struct MI_VENC_SetRcPriority_s MI_VENC_SetRcPriority_t;
struct MI_VENC_SetRcPriority_s {
	MI_VENC_CHN VeChn;
	MI_VENC_RcPriority_e eRcPriority;
};
typedef struct MI_VENC_SetRefParam_s MI_VENC_SetRefParam_t;
struct MI_VENC_SetRefParam_s {
	MI_VENC_CHN VeChn;
	MI_VENC_ParamRef_t stRefParam;
};
typedef struct MI_VENC_SetRoiBgFrameRate_s MI_VENC_SetRoiBgFrameRate_t;
struct MI_VENC_SetRoiBgFrameRate_s {
	MI_VENC_CHN VeChn;
	MI_VENC_RoiBgFrameRate_t pstRoiBgFrmRate;
};
typedef struct MI_VENC_SetRoiCfg_s MI_VENC_SetRoiCfg_t;
struct MI_VENC_SetRoiCfg_s {
	MI_VENC_CHN VeChn;
	MI_VENC_RoiCfg_t stVencRoiCfg;
};
typedef struct MI_VENC_SetSuperFrameCfg_s MI_VENC_SetSuperFrameCfg_t;
struct MI_VENC_SetSuperFrameCfg_s {
	MI_VENC_CHN VeChn;
	MI_VENC_SuperFrameCfg_t stSuperFrmParam;
};
typedef struct MI_VENC_StartRecvPicEx_s MI_VENC_StartRecvPicEx_t;
struct MI_VENC_RecvPicParam_s {
	MI_S32 s32RecvPicNum;
};
struct MI_VENC_StartRecvPicEx_s {
	MI_VENC_CHN VeChn;
	MI_VENC_RecvPicParam_t stRecvParam;
};
typedef union MI_VENC_DataType_s MI_VENC_DataType_t;
typedef enum {
	E_MI_VENC_H264E_NALU_PSLICE = 1,
	E_MI_VENC_H264E_NALU_ISLICE = 5,
	E_MI_VENC_H264E_NALU_SEI = 6,
	E_MI_VENC_H264E_NALU_SPS = 7,
	E_MI_VENC_H264E_NALU_PPS = 8,
	E_MI_VENC_H264E_NALU_IPSLICE = 9,
	E_MI_VENC_H264E_NALU_PREFIX = 14,
	E_MI_VENC_H264E_NALU_MAX = 15,
} MI_VENC_H264eNaluType_e;
typedef enum {
	E_MI_VENC_JPEGE_PACK_ECS = 5,
	E_MI_VENC_JPEGE_PACK_APP = 6,
	E_MI_VENC_JPEGE_PACK_VDO = 7,
	E_MI_VENC_JPEGE_PACK_PIC = 8,
	E_MI_VENC_JPEGE_PACK_MAX = 9,
} MI_VENC_JpegePackType_e;
typedef enum {
	E_MI_VENC_H265E_NALU_PSLICE = 1,
	E_MI_VENC_H265E_NALU_ISLICE = 19,
	E_MI_VENC_H265E_NALU_VPS = 32,
	E_MI_VENC_H265E_NALU_SPS = 33,
	E_MI_VENC_H265E_NALU_PPS = 34,
	E_MI_VENC_H265E_NALU_SEI = 39,
	E_MI_VENC_H265E_NALU_MAX = 40,
} MI_VENC_H265eNaulType_e;
union MI_VENC_DataType_s {
	MI_VENC_H264eNaluType_e eH264EType;
	MI_VENC_JpegePackType_e eJPEGEType;
	MI_VENC_H265eNaulType_e eH265EType;
};
typedef struct MI_VENC_PackInfo_s MI_VENC_PackInfo_t;
struct MI_VENC_PackInfo_s {
	MI_VENC_DataType_t stPackType;
	MI_U32 u32PackOffset;
	MI_U32 u32PackLength;
};
struct MI_VENC_Pack_s {
	MI_PHY phyAddr;
	MI_U8 *pu8Addr;
	MI_U32 u32Len;
	MI_U64 u64PTS;
	MI_BOOL bFrameEnd;
	MI_VENC_DataType_t stDataType;
	MI_U32 u32Offset;
	MI_U32 u32DataNum;
	MI_VENC_PackInfo_t asackInfo[8];
};

extern MI_S32 MI_VENC_CloseFd(MI_VENC_CHN VeChn);
extern MI_S32 MI_VENC_CreateChn(MI_VENC_CHN VeChn, MI_VENC_ChnAttr_t *pstAttr);
extern MI_S32 MI_VENC_DestroyChn(MI_VENC_CHN VeChn);
extern MI_S32 MI_VENC_EnableIdr(MI_VENC_CHN VeChn, MI_BOOL bEnableIdr);
extern MI_S32 MI_VENC_GetChnAttr(MI_VENC_CHN VeChn, MI_VENC_ChnAttr_t *pstAttr);
extern MI_S32 MI_VENC_GetChnDevid(MI_VENC_CHN VeChn, MI_U32 *pu32Devid);
extern MI_S32 MI_VENC_GetCrop(MI_VENC_CHN VeChn, MI_VENC_CropCfg_t *pstCropCfg);
extern MI_S32 MI_VENC_GetFd(MI_VENC_CHN VeChn);
extern MI_S32 MI_VENC_GetFrameLostStrategy(MI_VENC_CHN VeChn, MI_VENC_ParamFrameLost_t *pstFrmLostParam);
extern MI_S32 MI_VENC_GetH264Dblk(MI_VENC_CHN VeChn, MI_VENC_ParamH264Dblk_t *pstH264Dblk);
extern MI_S32 MI_VENC_GetH264Entropy(MI_VENC_CHN VeChn, MI_VENC_ParamH264Entropy_t *pstH264EntropyEnc);
extern MI_S32 MI_VENC_GetH264IdrPicId(MI_VENC_CHN VeChn, MI_VENC_H264IdrPicIdCfg_t *pstH264eIdrPicIdCfg);
extern MI_S32 MI_VENC_GetH264InterPred(MI_VENC_CHN VeChn, MI_VENC_ParamH264InterPred_t *pstH264InterPred);
extern MI_S32 MI_VENC_GetH264IntraPred(MI_VENC_CHN VeChn, MI_VENC_ParamH264IntraPred_t *pstH264IntraPred);
extern MI_S32 MI_VENC_GetH264SliceSplit(MI_VENC_CHN VeChn, MI_VENC_ParamH264SliceSplit_t *pstSliceSplit);
extern MI_S32 MI_VENC_GetH264Trans(MI_VENC_CHN VeChn, MI_VENC_ParamH264Trans_t *pstH264Trans);
extern MI_S32 MI_VENC_GetH264Vui(MI_VENC_CHN VeChn, MI_VENC_ParamH264Vui_t *pstH264Vui);
extern MI_S32 MI_VENC_GetH265Dblk(MI_VENC_CHN VeChn, MI_VENC_ParamH265Dblk_t *pstH265Dblk);
extern MI_S32 MI_VENC_GetH265InterPred(MI_VENC_CHN VeChn, MI_VENC_ParamH265InterPred_t *pstH265InterPred);
extern MI_S32 MI_VENC_GetH265IntraPred(MI_VENC_CHN VeChn, MI_VENC_ParamH265IntraPred_t *pstH265IntraPred);
extern MI_S32 MI_VENC_GetH265SliceSplit(MI_VENC_CHN VeChn, MI_VENC_ParamH265SliceSplit_t *pstSliceSplit);
extern MI_S32 MI_VENC_GetH265Trans(MI_VENC_CHN VeChn, MI_VENC_ParamH265Trans_t *pstH265Trans);
extern MI_S32 MI_VENC_GetH265Vui(MI_VENC_CHN VeChn, MI_VENC_ParamH265Vui_t *pstH265Vui);
extern MI_S32 MI_VENC_GetJpegParam(MI_VENC_CHN VeChn, MI_VENC_ParamJpeg_t *pstJpegParam);
extern MI_S32 MI_VENC_GetMaxStreamCnt(MI_VENC_CHN VeChn, MI_U32 *pu32MaxStrmCnt);
extern MI_S32 MI_VENC_GetModParam(MI_VENC_ModParam_t *pstModParam);
extern MI_S32 MI_VENC_GetRcParam(MI_VENC_CHN VeChn, MI_VENC_RcParam_t *pstRcParam);
extern MI_S32 MI_VENC_GetRcPriority(MI_VENC_CHN VeChn, MI_VENC_RcPriority_e *peRcPriority);
extern MI_S32 MI_VENC_GetRefParam(MI_VENC_CHN VeChn, MI_VENC_ParamRef_t *pstRefParam);
extern MI_S32 MI_VENC_GetRoiBgFrameRate(MI_VENC_CHN VeChn, MI_VENC_RoiBgFrameRate_t *pstRoiBgFrmRate);
extern MI_S32 MI_VENC_GetRoiCfg(MI_VENC_CHN VeChn, MI_U32 u32Index, MI_VENC_RoiCfg_t *pstVencRoiCfg);
extern MI_S32 MI_VENC_GetStream(MI_VENC_CHN VeChn, MI_VENC_Stream_t *pstStream, MI_S32 s32MilliSec);
extern MI_S32 MI_VENC_GetSuperFrameCfg(MI_VENC_CHN VeChn, MI_VENC_SuperFrameCfg_t *pstSuperFrmParam);
extern MI_S32 MI_VENC_InsertUserData(MI_VENC_CHN VeChn, MI_U8 *pu8Data, MI_U32 u32Len);
extern MI_S32 MI_VENC_Query(MI_VENC_CHN VeChn, MI_VENC_ChnStat_t *pstStat);
extern MI_S32 MI_VENC_ReleaseStream(MI_VENC_CHN VeChn, MI_VENC_Stream_t *pstStream);
extern MI_S32 MI_VENC_RequestIdr(MI_VENC_CHN VeChn, MI_BOOL bInstant);
extern MI_S32 MI_VENC_ResetChn(MI_VENC_CHN VeChn);
extern MI_S32 MI_VENC_SetChnAttr(MI_VENC_CHN VeChn, MI_VENC_ChnAttr_t *pstAttr);
extern MI_S32 MI_VENC_SetCrop(MI_VENC_CHN VeChn, MI_VENC_CropCfg_t *pstCropCfg);
extern MI_S32 MI_VENC_SetFrameLostStrategy(MI_VENC_CHN VeChn, MI_VENC_ParamFrameLost_t *pstFrmLostParam);
extern MI_S32 MI_VENC_SetH264Dblk(MI_VENC_CHN VeChn, MI_VENC_ParamH264Dblk_t *pstH264Dblk);
extern MI_S32 MI_VENC_SetH264Entropy(MI_VENC_CHN VeChn, MI_VENC_ParamH264Entropy_t *pstH264EntropyEnc);
extern MI_S32 MI_VENC_SetH264IdrPicId(MI_VENC_CHN VeChn, MI_VENC_H264IdrPicIdCfg_t *pstH264eIdrPicIdCfg);
extern MI_S32 MI_VENC_SetH264InterPred(MI_VENC_CHN VeChn, MI_VENC_ParamH264InterPred_t *pstH264InterPred);
extern MI_S32 MI_VENC_SetH264IntraPred(MI_VENC_CHN VeChn, MI_VENC_ParamH264IntraPred_t *pstH264IntraPred);
extern MI_S32 MI_VENC_SetH264SliceSplit(MI_VENC_CHN VeChn, MI_VENC_ParamH264SliceSplit_t *pstSliceSplit);
extern MI_S32 MI_VENC_SetH264Trans(MI_VENC_CHN VeChn, MI_VENC_ParamH264Trans_t *pstH264Trans);
extern MI_S32 MI_VENC_SetH264Vui(MI_VENC_CHN VeChn, MI_VENC_ParamH264Vui_t *pstH264Vui);
extern MI_S32 MI_VENC_SetH265Dblk(MI_VENC_CHN VeChn, MI_VENC_ParamH265Dblk_t *pstH265Dblk);
extern MI_S32 MI_VENC_SetH265InterPred(MI_VENC_CHN VeChn, MI_VENC_ParamH265InterPred_t *pstH265InterPred);
extern MI_S32 MI_VENC_SetH265IntraPred(MI_VENC_CHN VeChn, MI_VENC_ParamH265IntraPred_t *pstH265IntraPred);
extern MI_S32 MI_VENC_SetH265SliceSplit(MI_VENC_CHN VeChn, MI_VENC_ParamH265SliceSplit_t *pstSliceSplit);
extern MI_S32 MI_VENC_SetH265Trans(MI_VENC_CHN VeChn, MI_VENC_ParamH265Trans_t *pstH265Trans);
extern MI_S32 MI_VENC_SetH265Vui(MI_VENC_CHN VeChn, MI_VENC_ParamH265Vui_t *pstH265Vui);
extern MI_S32 MI_VENC_SetJpegParam(MI_VENC_CHN VeChn, MI_VENC_ParamJpeg_t *pstJpegParam);
extern MI_S32 MI_VENC_SetMaxStreamCnt(MI_VENC_CHN VeChn, MI_U32 u32MaxStrmCnt);
extern MI_S32 MI_VENC_SetModParam(MI_VENC_ModParam_t *pstModParam);
extern MI_S32 MI_VENC_SetRcParam(MI_VENC_CHN VeChn, MI_VENC_RcParam_t *pstRcParam);
extern MI_S32 MI_VENC_SetRcPriority(MI_VENC_CHN VeChn, MI_VENC_RcPriority_e *peRcPriority);
extern MI_S32 MI_VENC_SetRefParam(MI_VENC_CHN VeChn, MI_VENC_ParamRef_t *pstRefParam);
extern MI_S32 MI_VENC_SetRoiBgFrameRate(MI_VENC_CHN VeChn, MI_VENC_RoiBgFrameRate_t *pstRoiBgFrmRate);
extern MI_S32 MI_VENC_SetRoiCfg(MI_VENC_CHN VeChn, MI_VENC_RoiCfg_t *pstVencRoiCfg);
extern MI_S32 MI_VENC_SetSuperFrameCfg(MI_VENC_CHN VeChn, MI_VENC_SuperFrameCfg_t *pstSuperFrmParam);
extern MI_S32 MI_VENC_StartRecvPic(MI_VENC_CHN VeChn);
extern MI_S32 MI_VENC_StartRecvPicEx(MI_VENC_CHN VeChn, MI_VENC_RecvPicParam_t *pstRecvParam);
extern MI_S32 MI_VENC_StopRecvPic(MI_VENC_CHN VeChn);
extern MI_S32 _MI_VENC_ParseNalu(MI_VENC_Stream_t *pstStream, MI_U8 *pData);
__attribute__((visibility("hidden"))) int _MI_WRAPPER_DEVICE_Open(void);
extern MI_S32 MI_SYS_Mmap(MI_PHY phyAddr, MI_U32 u32Size, void **ppVirtualAddress, MI_BOOL bCache);
extern MI_S32 MI_SYS_Munmap(void *pVirtualAddress, MI_U32 u32Size);
extern MI_DBG_LEVEL_e _MI_PRINT_GetDebugLevel(const char *name);

extern __attribute__((visibility("hidden"))) int midev_fd;
extern __attribute__((visibility("hidden"))) _MI_VENC_UsrChnInfo_t _astUsrChnInfo[16];
#endif
